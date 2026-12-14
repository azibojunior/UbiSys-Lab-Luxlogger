/* Storage.c - saving lux data to a USB stick (part B)
 *
 * Layers (bottom to top):
 *   USB module + interrupt  ->  lib/mla_usb  usb_host.c         (enumeration, transfers)
 *                            ->  lib/mla_usb  usb_host_msd*.c    (mass storage, SCSI)
 *                            ->  lib/mla_fileio fileio.c         (FAT12/16/32)
 *                            ->  this file                       (logger logic)
 *                                LuxFile.c                       (write and read day files)
 *                                LuxCsv.c                        (file names, line format)
 *
 * State machine in Storage_Tasks():
 *   NO_STICK --(stick enumerated + media ready)--> mount --ok--> READY
 *                                                       \--fail--> ERROR
 *   READY --(stick full / STORAGE_MAX_FILE_ERRORS failed writes)--> ERROR
 *   READY / ERROR --(stick removed)--> NO_STICK
 * A failed mount is not retried while the same stick stays plugged in, so a
 * broken stick does not trigger endless mount attempts.
 */
#include <xc.h>
#include <stddef.h>
#include <string.h>
#include "Storage.h"
#include "Clock.h"
#include "LuxFile.h"
#include "usb_config.h"
#include "usb.h"
#include "usb_host_msd.h"
#include "usb_host_msd_scsi.h"
#include "fileio.h"

#define STORAGE_DRIVE_ID            'A'

// Function table that connects FILEIO to the USB mass storage driver.
// The casts are needed because the SCSI functions take "uint8_t *address"
// and return uint8_t, while FILEIO expects "void *" and bool. Both use the
// same registers on the PIC24, and the SCSI functions only return 0/1 here
// (this is also how the Microchip demos connect the two libraries).
// Note: USBHostMSDSCSIWriteProtectState() always reports "not protected", so
// a write-protected stick only shows up as a failed write.
static const FILEIO_DRIVE_CONFIG usbDrive =
{
    (FILEIO_DRIVER_IOInitialize)NULL,
    (FILEIO_DRIVER_MediaDetect)USBHostMSDSCSIMediaDetect,
    (FILEIO_DRIVER_MediaInitialize)USBHostMSDSCSIMediaInitialize,
    (FILEIO_DRIVER_MediaDeinitialize)USBHostMSDSCSIMediaDeinitialize,
    (FILEIO_DRIVER_SectorRead)USBHostMSDSCSISectorRead,
    (FILEIO_DRIVER_SectorWrite)USBHostMSDSCSISectorWrite,
    (FILEIO_DRIVER_WriteProtectStateGet)USBHostMSDSCSIWriteProtectState
};

// USB address of the attached stick, 0 = none. Set and cleared by the USB
// event handler; its address is passed to FILEIO as "media parameters".
static volatile uint8_t usbDeviceAddress = 0;

static StorageState state = STORAGE_NO_STICK;
static bool         mounted = false;
static uint8_t      consecutiveFileErrors = 0;
static StorageInfo  info;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static void SetError(StorageError error, uint8_t fileioError)
{
    info.lastError   = error;
    info.fileioError = fileioError;
}

// True while the enumerated stick answers as a working mass storage device.
static bool StickPresent(void)
{
    uint8_t address = usbDeviceAddress;
    return (address != 0) && USBHostMSDSCSIMediaDetect(&address);
}

// FILEIO asks for the current time when it creates or changes a file.
static void Storage_TimestampGet(FILEIO_TIMESTAMP *timestamp)
{
    DateTime now;
    Clock_Now(&now);

    uint16_t year = now.date.year;
    if (year < 1980u) year = 1980u;     // FAT dates start in 1980
    if (year > 2107u) year = 2107u;     // and end in 2107

    timestamp->date.bitfield.year        = year - 1980u;
    timestamp->date.bitfield.month       = now.date.month;
    timestamp->date.bitfield.day         = now.date.day;
    timestamp->time.bitfield.hours       = now.hour;
    timestamp->time.bitfield.minutes     = now.minute;
    timestamp->time.bitfield.secondsDiv2 = now.second / 2u;
    timestamp->timeMs                    = (uint8_t)((now.second % 2u) * 100u); // 10 ms units
}

// Records why a file operation failed and decides whether the stick is
// still usable.
static void HandleFileError(FILEIO_ERROR_TYPE error)
{
    if (error == FILEIO_ERROR_DRIVE_FULL || error == FILEIO_ERROR_DIR_FULL) {
        // Retrying cannot help: the user has to free space or change the stick.
        SetError(STORAGE_ERR_STICK_FULL, (uint8_t)error);
        state = STORAGE_ERROR;
        return;
    }

    SetError(STORAGE_ERR_FILE, (uint8_t)error);
    if (++consecutiveFileErrors >= STORAGE_MAX_FILE_ERRORS) {
        state = STORAGE_ERROR;
    }
}

// ---------------------------------------------------------------------------
// Mounting
// ---------------------------------------------------------------------------
static void TryMount(void)
{
    FILEIO_ERROR_TYPE result = FILEIO_DriveMount(STORAGE_DRIVE_ID, &usbDrive,
                                                 (void *)&usbDeviceAddress);
    if (result != FILEIO_ERROR_NONE) {
        SetError(STORAGE_ERR_MOUNT, (uint8_t)result);
        state = STORAGE_ERROR;
        return;
    }

    mounted = true;
    consecutiveFileErrors = 0;
    info.mountCount++;
    SetError(STORAGE_ERR_NONE, 0);

    switch (FILEIO_FileSystemTypeGet(STORAGE_DRIVE_ID)) {
        case FILEIO_FILE_SYSTEM_TYPE_FAT12: info.fatType = 12; break;
        case FILEIO_FILE_SYSTEM_TYPE_FAT16: info.fatType = 16; break;
        case FILEIO_FILE_SYSTEM_TYPE_FAT32: info.fatType = 32; break;
        default:                            info.fatType = 0;  break;
    }
    state = STORAGE_READY;
}

static void Unmount(void)
{
    if (mounted) {
        // Nothing is cached at this point (every file is closed right after
        // use), so this only releases the drive slot inside FILEIO.
        FILEIO_DriveUnmount(STORAGE_DRIVE_ID);
        mounted = false;
    }
    info.fatType = 0;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------
void Storage_Init(void)
{
    memset(&info, 0, sizeof(info));
    info.state = STORAGE_NO_STICK;
    state   = STORAGE_NO_STICK;
    mounted = false;
    consecutiveFileErrors = 0;
    usbDeviceAddress = 0;

    FILEIO_Initialize();
    FILEIO_RegisterTimestampGet(Storage_TimestampGet);
    USBHostInit(0);             // switches on VBUS and waits for a device
}

void Storage_Tasks(void)
{
    USBTasks();

    switch (state) {
        case STORAGE_NO_STICK:
            if (StickPresent()) {
                TryMount();
            }
            break;

        case STORAGE_READY:
        case STORAGE_ERROR:
            if (!StickPresent()) {
                Unmount();
                state = STORAGE_NO_STICK;
                // lastError is kept so the UI can still show why it failed.
            }
            break;
    }
    info.state = state;
}

StorageState Storage_GetState(void)
{
    return state;
}

void Storage_GetInfo(StorageInfo *out)
{
    if (out != NULL) {
        *out = info;
        out->state = state;
    }
}

bool Storage_Append(const LuxSample *s)
{
    if (s == NULL || !LuxCsv_IsValidSample(s)) {
        // A caller bug, not a stick problem: the state stays as it is.
        SetError(STORAGE_ERR_INVALID_SAMPLE, 0);
        info.samplesMissed++;
        return false;
    }
    if (state != STORAGE_READY) {
        info.samplesMissed++;       // not kept anywhere yet (no RAM buffer)
        return false;
    }

    // A new day automatically gets a new file: the name comes from the date
    // of the sample (see LuxFile.c).
    FILEIO_ERROR_TYPE error = LuxFile_Append(STORAGE_DRIVE_ID, s);
    if (error != FILEIO_ERROR_NONE) {
        HandleFileError(error);
        info.samplesMissed++;
        return false;
    }

    consecutiveFileErrors = 0;
    info.samplesSaved++;
    LuxCsv_FileName(&s->date, info.lastFile);
    SetError(STORAGE_ERR_NONE, 0);
    return true;
}

// --- Reading the saved days ---------------------------------------------------
// Reading is allowed whenever a stick is mounted, also in STORAGE_ERROR: a
// full stick cannot be written any more, but its days can still be shown.

// Common end of the read functions: a missing file is a normal answer, every
// other error counts like a failed write (see HandleFileError()).
static bool FinishRead(FILEIO_ERROR_TYPE error)
{
    if (error == FILEIO_ERROR_NONE) {
        consecutiveFileErrors = 0;
        return true;
    }
    if (!LuxFile_IsNotFound(error)) {
        HandleFileError(error);
    }
    return false;
}

uint8_t Storage_ListDays(Date *days, uint8_t max)
{
    uint8_t count = 0;
    if (days == NULL || !mounted) {
        return 0;
    }
    FinishRead(LuxFile_ListDays(STORAGE_DRIVE_ID, days, max, &count, NULL));
    return count;       // on an error: the days found before it happened
}

bool Storage_ReadDay(Date d, StorageSampleHandler handler, void *context, uint16_t *samples)
{
    if (samples != NULL) *samples = 0;
    if (!mounted || !LuxCsv_IsValidDate(&d)) {
        return false;
    }
    return FinishRead(LuxFile_ReadDay(STORAGE_DRIVE_ID, &d, handler, context, samples));
}

bool Storage_LoadDay(Date d, uint16_t lux[MINUTES_PER_DAY])
{
    if (!mounted || !LuxCsv_IsValidDate(&d)) {
        for (uint16_t i = 0; i < MINUTES_PER_DAY; i++) {
            lux[i] = LUX_NONE;
        }
        return false;
    }
    return FinishRead(LuxFile_LoadDay(STORAGE_DRIVE_ID, &d, lux, NULL));
}

// ---------------------------------------------------------------------------
// USB stack callbacks
// ---------------------------------------------------------------------------

// The host stack only provides USB_HostInterruptHandler(); the interrupt
// vector itself has to be defined by the application.
void __attribute__((interrupt, auto_psv)) _USB1Interrupt(void)
{
    USB_HostInterruptHandler();
}

// Called by the host stack for application-level events (see usb_config.h).
// The return value matters: e.g. "false" for EVENT_VBUS_REQUEST_POWER would
// reject the stick, "true" for EVENT_HOLD_BEFORE_CONFIGURATION would stop
// the enumeration. Unknown events therefore return false (= stack default).
bool USB_ApplicationEventHandler(uint8_t address, USB_EVENT event, void *data, uint32_t size)
{
    (void)data;
    (void)size;

    switch ((int)event) {
        case EVENT_VBUS_REQUEST_POWER:
            // The board supplies VBUS directly and cannot limit the current,
            // so every request is accepted.
            return true;

        case EVENT_VBUS_RELEASE_POWER:
            // Sent when the attached device is removed.
            usbDeviceAddress = 0;
            return true;

        case EVENT_MSD_ATTACH:
            // A mass storage device finished enumeration; data = LUN index.
            usbDeviceAddress = address;
            return true;

        case EVENT_HUB_ATTACH:
            SetError(STORAGE_ERR_HUB, 0);
            return true;

        case EVENT_UNSUPPORTED_DEVICE:
            SetError(STORAGE_ERR_UNSUPPORTED_DEVICE, 0);
            return true;

        case EVENT_CANNOT_ENUMERATE:
            SetError(STORAGE_ERR_CANNOT_ENUMERATE, 0);
            return true;

        case EVENT_CLIENT_INIT_ERROR:
            SetError(STORAGE_ERR_CLIENT_INIT, 0);
            return true;

        case EVENT_OUT_OF_MEMORY:
            SetError(STORAGE_ERR_OUT_OF_MEMORY, 0);
            return true;

        case EVENT_UNSPECIFIED_ERROR:
            SetError(STORAGE_ERR_USB_OTHER, 0);
            return true;

        default:
            break;
    }
    return false;
}
