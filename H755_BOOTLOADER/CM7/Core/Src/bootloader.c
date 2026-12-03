/*
 * bootloader.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <stdbool.h>
#include "app_backup.h"
#include "app_header.h"
#include "app_launcher.h"
#include "app_validation.h"
#include "board.h"
#include "bootloader.h"
#include "bootloader_config.h"
#include "debug_log.h"
#include "ota_update.h"



extern const ota_source_t ota_source_storage;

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
	if (Install_Ota_Update(&ota_source_storage) != OTA_OK)
	{
		Write_Log_Line("Update_failed");
		Blink_Forever(BLINK_SLOW_MS);
	}
	Write_Log_Line("Update installed");
}

static void Apply_Requested_Update(void)
{
	Set_Ota_Request(false);   /* Clear flag first; Must not loop on reset mid-update */

#if ENABLE_ROLLBACK
	backup_status_t backup = Backup_Current_App();
	if (backup != BACKUP_OK && backup != BACKUP_NO_VALID_APP)
	{
		Write_Log_Line("Backup failed: update cancelled");
		return;
	}

	if (Install_Ota_Update(&ota_source_storage) == OTA_OK && Validate_App() == APP_VALID)
	{
		Write_Log_Line("Update installed");
		return;
	}

	Write_Log_Line("Update failed: Rolling back");
	if(Restore_App_Backup() != BACKUP_OK)
	{
		Write_Log_Line("Rollback Failed");
		Blink_Forever(BLINK_SLOW_MS);
	}

	Write_Log_Line("Previous application restored");

#else
	Install_Update_Or_Halt();

#endif
}

static void Recover_Missing_App(void)
{
#if ENABLE_ROLLBACK
	if (Restore_App_Backup() == BACKUP_OK)
	{
		Write_Log_Line("Backup restored");
		return;
	}
	Write_Log_Line("No usable backup");
#endif
	Install_Update_Or_Halt();
}

void Run_Bootloader(void)
{
	Write_Log_Line("Bootloader started");

	if (Is_Ota_Requested())
		Apply_Requested_Update();
	else if (Validate_App() != APP_VALID)
		Recover_Missing_App();

	if (Validate_App() == APP_VALID)
		Launch_App();

	Write_Log_Line("No valid application");
	Blink_Forever(BLINK_FAST_MS);
}
