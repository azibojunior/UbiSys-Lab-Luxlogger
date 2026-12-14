/* RamDisk.h - a tiny FAT12 drive in RAM for the tests
 *
 * Not part of the MPLAB X project. Used by tests/test_luxfile.c (through
 * ramDrive) and tests/test_storage.c (through the fake USB stick).
 * 22 sectors of 512 bytes = 11 KB: 1 boot sector, 2 FATs, 1 root directory
 * sector (16 entries) and 18 data sectors of one cluster each.
 * Reads and writes can be made to fail, to test the error handling.
 */
#ifndef RAMDISK_H
#define RAMDISK_H

#include <stdint.h>
#include <stdbool.h>
#include "fileio.h"

#define RAMDISK_SECTOR_SIZE     512
#define RAMDISK_SECTORS         22

extern bool     ramDiskFailReads;       // true: every sector read fails
extern bool     ramDiskFailWrites;      // true: every sector write fails
extern uint16_t ramDiskReads;           // sector reads tried so far (also failed ones)
extern uint16_t ramDiskWrites;          // sector writes tried so far (also failed ones)
// The write with this number (value of ramDiskWrites after it) is stored but
// reported as failed, like a stick pulled out after the data arrived but
// before it answered. 0 = never.
extern uint16_t ramDiskStoredButFailedWrite;

// FILEIO driver functions for FILEIO_DriveMount(); media parameters unused.
extern const FILEIO_DRIVE_CONFIG ramDrive;

void RamDisk_Format(void);  // empty FAT12 file system without partition table
void RamDisk_Erase(void);   // all bytes 0: no file system, mounting must fail

FILEIO_MEDIA_INFORMATION *RamDisk_MediaInitialize(void);
bool RamDisk_Read(uint32_t sector, uint8_t *buffer);
bool RamDisk_Write(uint32_t sector, const uint8_t *buffer, bool allowWriteToZero);

#endif // RAMDISK_H
