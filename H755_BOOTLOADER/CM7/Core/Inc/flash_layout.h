/*
 * flash_layout.h
 *
 *  Created on: 16-Dec-2025
 *      Author: controllerstech
 */

#ifndef INC_FLASH_LAYOUT_H_
#define INC_FLASH_LAYOUT_H_

/* F411RE: 512 KB = sectors 0-3 (16 KB), 4 (64 KB), 5-7 (128 KB) */

/* H755: two banks of 1 MB, each eight sectors of 128 KB.
 * Bank 1 starts at 0x08000000, bank 2 at 0x08100000. */
#define FLASH_SECTOR_BYTES (128u * 1024u)

/* ---- Bank 1 ---- */
#define BL_START_ADDR       0x08000000u  // B1 S0    : 128 KB bootloader
#define APP_HEADER_ADDR     0x08020000u  // B1 S1    : 32 B (16 B app header + 16 B OTA flag)
#define APP_START_ADDR      0x08040000u  // B1 S2-S3 : 256 KB running application
/* B1 S4-S5 (0x08080000) spare. B1 S6 (0x080C0000) spare.
 * B1 S7 (0x080E0000) ArQ configuration: never erase. */

/* ---- Bank 2 ---- */
/* B2 S0-S3 (0x08100000, 512 KB): CM4 area, not used by OTA. */
#define BACKUP_START_ADDR   0x08180000u  // B2 S4-S5 : 256 KB backup image (16 B header + app)
#define RX_START_ADDR       0x081C0000u  // B2 S6-S7 : 256 KB receive area (16 B header + app)

/* ---- Sizes ---- */
#define APP_AREA_SIZE       (2u * FLASH_SECTOR_BYTES)           // 256 KB, app binary only
#define BACKUP_AREA_SIZE    (2u * FLASH_SECTOR_BYTES)           // 256 KB, header + prev app binary
#define RX_AREA_SIZE        (2u * FLASH_SECTOR_BYTES)           // 256 KB, header + downloaded update app binary
#define IMG_HDR_SIZE        16u                                // = sizeof(ota_image_hdr_t), checked in app_header.h
#define APP_MAX_SIZE        (RX_AREA_SIZE - IMG_HDR_SIZE)  // header + app must fit in one area

/* ---- Sector numbers for HAL_FLASHEx_Erase(): 0-7 inside each bank ---- */
#define APP_HEADER_SECTOR   FLASH_SECTOR_1   // bank 1
#define APP_FIRST_SECTOR    FLASH_SECTOR_2   // bank 1
#define APP_SECTOR_COUNT    2
#define BACKUP_FIRST_SECTOR FLASH_SECTOR_4   // bank 2
#define BACKUP_SECTOR_COUNT 2
#define RX_FIRST_SECTOR     FLASH_SECTOR_6   // bank 2
#define RX_SECTOR_COUNT     2

#define FLASH_WORD_BYTES    32           // H7 programs 256 bits at a time
//#define FLASH_WORD_BYTES    (FLASH_NB_32BITWORD_IN_FLASHWORD * 4U)

#endif /* INC_FLASH_LAYOUT_H_ */
