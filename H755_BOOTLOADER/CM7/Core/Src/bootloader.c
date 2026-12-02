/*
 * bootloader.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <stdbool.h>
#include "app_header.h"
#include "app_launcher.h"
#include "app_validation.h"
#include "board.h"
#include "debug_log.h"
#include "ota_update.h"
#include "bootloader.h"


extern const ota_source_t ota_source_memory;

static void __attribute((noreturn)) Blink_Forever(uint32_t half_period_ms)
{
	for(;;)
	{
		Toggle_Status_Led();
		HAL_Delay(half_period_ms);
	}
}

static bool Is_Update_Needed(void)
{
	return Is_Ota_Requested() || Validate_App() != APP_VALID;
}

static void Install_Update_Or_Halt(void)
{
	if (Is_Ota_Requested())
		Set_Ota_Request(false); //clear first, must not loop on reset mid-update

	if (Install_Ota_Update(&ota_source_memory) != OTA_OK)
	{
		Write_Log_Line("Update_failed");
		Blink_Forever(BLINK_SLOW_MS);
	}
	Write_Log_Line("Update installed");
}

void Run_Bootloader(void)
{
	Write_Log_Line("Bootloader started");

	if (Is_Update_Needed())
		Install_Update_Or_Halt();

	if (Validate_App() == APP_VALID)
		Launch_App();

	Write_Log_Line("No valid application");
	Blink_Forever(BLINK_FAST_MS);
}
