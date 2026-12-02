/*
 * app_header.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include "app_header.h"

__attribute__((section(".header"), used))

const app_header_t app_header =
{
	.ota_request_flag = OTA_REQUEST_NONE,
	.magic_number = APP_MAGIC_NUMBER,
	.size_bytes  = 0U,
	.crc32 = 0U,
	.version = 1U,
};

bool Is_Ota_Requested(void)
{
	return Get_App_Header()->ota_request_flag == OTA_REQUEST_PENDING;
}

/* Flash cannot change a single word in place: erase the page then write it all back */
flash_status_t Save_App_Header(const app_header_t *header)
{
	flash_status_t status =  Erase_Flash(APP_HEADER_ADDRESS, APP_HEADER_SIZE_BYTES);
	if (status != FLASH_STATUS_OK)
		return status;
	return Write_Flash(APP_HEADER_ADDRESS, header, sizeof *header);
}

flash_status_t Set_Ota_Request(bool requested)
{
	app_header_t updated = *Get_App_Header();  //Copy current header to RAM first
	updated.ota_request_flag = requested ? OTA_REQUEST_PENDING : OTA_REQUEST_NONE;
	return Save_App_Header(&updated);
}
