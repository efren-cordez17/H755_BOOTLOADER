/*
 * flash_operations.h
 *
 *  Created on: 03-Jan-2026
 *      Author: arunrawat
 */

#ifndef INC_FLASH_OPERATIONS_H_
#define INC_FLASH_OPERATIONS_H_

#define FLASH_ERASE_OK   0xFFFFFFFFu   // what the erase functions return on success

uint32_t flash_read_ota_flag(void);
uint32_t flash_erase_header(void);    // bank 1 S1
uint32_t flash_erase_app(void);       // bank 1 S2-S3
uint32_t flash_erase_backup(void);    // bank 2 S4-S5
uint32_t flash_erase_rx(void);        // bank 2 S6-S7
int flash_write_flashword(uint32_t addr, const uint8_t *data32);
int flash_write_bytes(uint32_t addr, const uint8_t *buf, uint32_t len);

#endif /* INC_FLASH_OPERATIONS_H_ */
