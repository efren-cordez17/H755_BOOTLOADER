/*
 * bootloader.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <stdbool.h>
#include <string.h>
#include "app_backup.h"
#include "app_header.h"
#include "app_launcher.h"
#include "app_validation.h"
#include "board.h"
#include "bootloader.h"
#include "bootloader_config.h"
#include "debug_log.h"
#include "flash_driver.h"
#include "firmware_version.h"
#include "ota_update.h"

#define LOG_LINE_SIZE_BYTES 64U   /* longest label (31) + version (13) + CR LF + '\0' = 47, with room */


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

/* One Write_Log_Line call per line, so the "^^" marker stays at the line end. */
static void Log_App_Version(const char *label, uint32_t packed_version)
{
	char version_text[FW_VERSION_TEXT_SIZE];
	char line[LOG_LINE_SIZE_BYTES] = "";

	Format_Fw_Version(packed_version, version_text, sizeof version_text);
	strncat(line, label, sizeof line - 1U);
	strncat(line, version_text, sizeof line - 1U - strlen(line));
	strncat(line, "\r\n", sizeof line - 1U - strlen(line));
	Write_Log_Line(line);
}

static void Install_Update_Or_Halt(void)
{
	if (Install_Ota_Update(&ota_source_storage) != OTA_OK)
	{
		Write_Log_Line("Update_failed\r\n");
		Blink_Forever(BLINK_SLOW_MS);
	}
	Log_App_Version("Update installed, version ", Get_App_Header()->version);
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

	ota_status_t ota_status = Install_Ota_Update(&ota_source_storage);
	app_status_t validate_status = Validate_App();

	if (ota_status == OTA_OK && validate_status == APP_VALID)
	{
		Log_App_Version("Update installed, version ", Get_App_Header()->version);
		return;
	}

	Write_Log_Line(Get_App_Status_Text(validate_status));
	Write_Log_Line("Update failed: Rolling back\r\n");
	if(Restore_App_Backup() != BACKUP_OK)
	{
		Write_Log_Line("Rollback Failed\r\n");
		Blink_Forever(BLINK_SLOW_MS);
	}

	Log_App_Version("Previous app restored, version ", Get_App_Header()->version);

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
	//Log_App_Version("Current App Version", Get_App_Header()->version);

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

	Log_App_Version("Launching app version ", Get_App_Header()->version);
	Launch_App();

	Write_Log_Line("No valid application\r\n");
	Blink_Forever(BLINK_FAST_MS);
}
