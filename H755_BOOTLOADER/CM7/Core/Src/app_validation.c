/*
 * app_validation.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <stdbool.h>
#include "app_header.h"
#include "app_validation.h"
#include "crc32.h"

static bool Is_Inside_App_Region(uint32_t address)
{
	return address >= APP_ADDRESS && address < APP_ADDRESS + APP_MAX_SIZE_BYTES;
}

static bool Is_Size_Valid(uint32_t size_bytes)
{
	return size_bytes != 0U && size_bytes <= APP_MAX_SIZE_BYTES;
}

static uint32_t Compute_Installed_App_Crc32(uint32_t size_bytes)
{
	return Update_Crc32(CRC32_INITIAL_VALUE, (const void *)APP_ADDRESS, size_bytes);
}

static uint32_t Read_Reset_Handler_Address(void)
{
	return *(const volatile uint32_t *)(APP_ADDRESS + VECTOR_TABLE_RESET_HANDLER_OFFSET);
}





app_status_t Validate_App(void)
{
	const app_header_t *header = Get_App_Header();

	if(header->magic_number != APP_MAGIC_NUMBER)
		return APP_INVALID_MAGIC;

	if(!Is_Inside_App_Region(Read_Reset_Handler_Address()))
		return APP_INVALID_RESET_HANDLER;

	if(!Is_Size_Valid(header->size_bytes))
		return APP_INVALID_SIZE;

	if(Compute_Installed_App_Crc32(header->size_bytes) != header->crc32)
		return APP_INVALID_CRC;

	return APP_VALID;
}


const char *Get_App_Status_Text(app_status_t status)
{
	switch(status)
	{
	case APP_VALID:                 return "application valid\r\n";
	case APP_INVALID_MAGIC:         return "no application header\r\n";
	case APP_INVALID_RESET_HANDLER: return "reset handler outside application\r\n";
	case APP_INVALID_SIZE:          return "bad application size\r\n";
	case APP_INVALID_CRC:           return "application CRC mismatch\r\n";
	}
	return "unknown status";
}
