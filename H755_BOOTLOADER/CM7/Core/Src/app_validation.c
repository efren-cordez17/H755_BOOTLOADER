/*
 * app_validation.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <stdbool.h>
#include "app_header.h"
#include "app_validation.h"

static bool Is_Inside_App_Region(uint32_t address)
{
	return address >= APP_ADDRESS && address < APP_ADDRESS + APP_MAX_SIZE_BYTES;
}


static uint32_t Read_Reset_Handler_Address(void)
{
	return *(const volatile uint32_t *)(APP_ADDRESS + VECTOR_TABLE_RESET_HANDLER_OFFSET);
}


app_status_t Validate_App(void)
{
	if(Get_App_Header()->magic_number != APP_MAGIC_NUMBER)
		return APP_INVALID_MAGIC;

	if(!Is_Inside_App_Region(Read_Reset_Handler_Address()))
		return APP_INVALID_RESET_HANDLER;

	return APP_VALID;
}


const char *Get_App_Status_Text(app_status_t status)
{
	switch(status)
	{
	case APP_VALID:                 return "application valid";
	case APP_INVALID_MAGIC:         return "no application header";
	case APP_INVALID_RESET_HANDLER: return "reset handler outside application";
	case APP_INVALID_SIZE:          return "bad application size";
	case APP_INVALID_CRC:           return "application CRC mismatch";
	}
	return "unknown status";
}
