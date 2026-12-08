/*
 * app_header.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include "app_header.h"

#define ERASED_FLASH_WORD 0xFFFFFFFFUL

bool Is_Ota_Requested(void)
{
	return Get_App_Header()->ota_request_flag == OTA_REQUEST_PENDING;
}


/* An H7 flash word can be programmed only once after an erase; writing over
 * a programmed word gives an error or bad ECC. Check before writing. */
static bool Is_Header_Area_Erased(void)
{
	const uint32_t *word = (const uint32_t *)APP_HEADER_ADDRESS;
	for (uint32_t i = 0U; i < sizeof(app_header_t) / sizeof(uint32_t); i++)
	{
		if (word[i] != ERASED_FLASH_WORD)
			return false;
	}
	return true;
}

/* Erasing the header invalidates the installed image: done first in every
 * install and restore, so a power cut leaves "no app", never a half image. */
flash_status_t Erase_App_Header(void)
{
	return Erase_Flash(APP_HEADER_ADDRESS, APP_HEADER_SIZE_BYTES);
}

/* Commit step: the image counts as installed only once this succeeds */
flash_status_t Write_App_Header(const app_header_t *header)
{
	if (!Is_Header_Area_Erased())
		return FLASH_STATUS_WRITE_FAILED;
	return Write_Flash(APP_HEADER_ADDRESS, header, sizeof *header);
}

/* Flash cannot change a single word in place: erase the sector then write it all back */
flash_status_t Save_App_Header(const app_header_t *header)
{
	flash_status_t status = Erase_App_Header();
	if (status != FLASH_STATUS_OK)
		return status;
	return Write_App_Header(header);
}

flash_status_t Set_Ota_Request(bool requested)
{
	app_header_t updated = *Get_App_Header();  //Copy current header to RAM first
	updated.ota_request_flag = requested ? OTA_REQUEST_PENDING : OTA_REQUEST_NONE;
	return Save_App_Header(&updated);
}
