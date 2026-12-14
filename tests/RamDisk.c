/* RamDisk.c - a tiny FAT12 drive in RAM for the tests, see RamDisk.h */
#include <string.h>
#include "RamDisk.h"

static uint8_t disk[RAMDISK_SECTORS][RAMDISK_SECTOR_SIZE];
static FILEIO_MEDIA_INFORMATION mediaInfo;

bool     ramDiskFailReads = false;
bool     ramDiskFailWrites = false;
uint16_t ramDiskReads = 0;
uint16_t ramDiskWrites = 0;
uint16_t ramDiskStoredButFailedWrite = 0;

FILEIO_MEDIA_INFORMATION *RamDisk_MediaInitialize(void)
{
    mediaInfo.errorCode = MEDIA_NO_ERROR;
    mediaInfo.validityFlags.value = 0;
    mediaInfo.validityFlags.bits.sectorSize = 1;
    mediaInfo.sectorSize = RAMDISK_SECTOR_SIZE;
    mediaInfo.maxLUN = 0;
    return &mediaInfo;
}

bool RamDisk_Read(uint32_t sector, uint8_t *buffer)
{
    ramDiskReads++;
    if (ramDiskFailReads || sector >= RAMDISK_SECTORS) return false;
    memcpy(buffer, disk[sector], RAMDISK_SECTOR_SIZE);
    return true;
}

bool RamDisk_Write(uint32_t sector, const uint8_t *buffer, bool allowWriteToZero)
{
    ramDiskWrites++;
    if (ramDiskFailWrites || sector >= RAMDISK_SECTORS || (sector == 0 && !allowWriteToZero)) return false;
    memcpy(disk[sector], buffer, RAMDISK_SECTOR_SIZE);
    return ramDiskWrites != ramDiskStoredButFailedWrite;
}

// --- FILEIO driver functions ------------------------------------------------------
static bool RamDetect(void *p) { (void)p; return true; }
static bool RamDeinit(void *p) { (void)p; return true; }
static bool RamWriteProtect(void *p) { (void)p; return false; }
static FILEIO_MEDIA_INFORMATION *RamInit(void *p) { (void)p; return RamDisk_MediaInitialize(); }
static bool RamRead(void *p, uint32_t sector, uint8_t *buffer) { (void)p; return RamDisk_Read(sector, buffer); }

static uint8_t RamWrite(void *p, uint32_t sector, uint8_t *buffer, bool allowWriteToZero)
{
    (void)p;
    return RamDisk_Write(sector, buffer, allowWriteToZero);
}

const FILEIO_DRIVE_CONFIG ramDrive =
{
    NULL, RamDetect, RamInit, RamDeinit, RamRead, RamWrite, RamWriteProtect
};

// --- formatting -------------------------------------------------------------------
void RamDisk_Erase(void)
{
    memset(disk, 0, sizeof(disk));
}

// Writes an empty FAT12 file system without partition table ("superfloppy").
void RamDisk_Format(void)
{
    RamDisk_Erase();
    uint8_t *b = disk[0];
    b[0] = 0xEB; b[1] = 0x3C; b[2] = 0x90;      // jump instruction
    memcpy(&b[3], "MSDOS5.0", 8);
    b[11] = 0x00; b[12] = 0x02;                 // 512 bytes per sector
    b[13] = 1;                                  // 1 sector per cluster
    b[14] = 1;                                  // 1 reserved sector (this one)
    b[16] = 2;                                  // 2 FAT copies
    b[17] = 16;                                 // 16 root entries = 1 sector
    b[19] = RAMDISK_SECTORS;                    // total sectors (16 bit)
    b[21] = 0xF8;                               // media type
    b[22] = 1;                                  // 1 sector per FAT
    b[24] = 1; b[26] = 1;                       // sectors per track, heads
    b[36] = 0x80;                               // drive number
    b[38] = 0x29;                               // extended boot signature
    b[39] = 0x12; b[40] = 0x34; b[41] = 0x56; b[42] = 0x78;
    memcpy(&b[43], "NO NAME    ", 11);
    memcpy(&b[54], "FAT12   ", 8);
    b[510] = 0x55; b[511] = 0xAA;
    for (uint8_t fat = 1; fat <= 2; fat++) {
        disk[fat][0] = 0xF8; disk[fat][1] = 0xFF; disk[fat][2] = 0xFF;
    }
}
