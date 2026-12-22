/*
 * flash_driver.h
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#ifndef INC_FLASH_DRIVER_H_
#define INC_FLASH_DRIVER_H_
#include <stdint.h>
#include <stdbool.h>

typedef enum
{
	FLASH_STATUS_OK = 0,
	FLASH_STATUS_ERASE_FAILED,
	FLASH_STATUS_WRITE_FAILED,
	FLASH_STATUS_REGION_REJECTED
}flash_status_t;

flash_status_t Erase_Flash(uint32_t address, uint32_t size_bytes);  //Erase sector
flash_status_t Write_Flash(uint32_t address, const void *data, uint32_t size_bytes);
bool Read_Flash_Guarded(uint32_t address, void *destination, uint32_t size_bytes);  //false if ECC finds damaged data

#endif /* INC_FLASH_DRIVER_H_ */
