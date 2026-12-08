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
#include "flash_driver.h"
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
		Write_Log_Line("Update_failed\r\n");
		Blink_Forever(BLINK_SLOW_MS);
	}
	Write_Log_Line("Update installed\r\n");
}

static void Apply_Requested_Update(void)
{
	/* Clear the flag before touching the app: if power fails mid-update,
	 * the next boot must not start the same update again in a loop. */
	if (Set_Ota_Request(false) != FLASH_STATUS_OK)
	{
		/* Without a cleared flag we cannot promise one attempt per request,
		 * and a half-written header has already lost the backup's source.
		 * Skip; Run_Bootloader re-validates and recovers if needed. */
		Write_Log_Line("OTA flag clear failed: update skipped\r\n");
		return;
	}

#if ENABLE_ROLLBACK

	Write_Log_Line("Backing up application\r\n");
	backup_status_t backup = Backup_Current_App();
	if (backup != BACKUP_OK && backup != BACKUP_NO_VALID_APP)
	{
		Write_Log_Line("Backup failed: update cancelled\r\n");
		return;
	}

	Write_Log_Line("Installing update\r\n");
	if (Install_Ota_Update(&ota_source_storage) == OTA_OK && Validate_App() == APP_VALID)
	{
		Write_Log_Line("Update installed\r\n");
		return;
	}

	Write_Log_Line("Update failed: Rolling back\r\n");
	if(Restore_App_Backup() != BACKUP_OK)
	{
		Write_Log_Line("Rollback Failed\r\n");
		Blink_Forever(BLINK_SLOW_MS);
	}

	Write_Log_Line("Previous application restored\r\n");

#else
	Install_Update_Or_Halt();

#endif
}

static void Recover_Missing_App(void)
{
#if ENABLE_ROLLBACK
	if (Restore_App_Backup() == BACKUP_OK)
	{
		Write_Log_Line("Backup restored\r\n");
		return;
	}
	Write_Log_Line("No usable backup\r\n");
#endif
	Install_Update_Or_Halt();
}

void Run_Bootloader(void)
{
	Write_Log_Line("Bootloader started\r\n");

	if (Is_Ota_Requested())
		Apply_Requested_Update();

	/* Validate after the update step: a skipped or failed update
	 * may have changed what is installed. */
	app_status_t status = Validate_App();
	if (status != APP_VALID)
	{
		Write_Log_Line(Get_App_Status_Text(status)); /*Name checks that failed*/
		Recover_Missing_App();
	}

	Launch_App();

	Write_Log_Line("No valid application\r\n");
	Blink_Forever(BLINK_FAST_MS);
}
