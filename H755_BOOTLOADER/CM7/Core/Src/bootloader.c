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
#include "firmware_version.h"
#include "ota_update.h"

#define LOG_LINE_SIZE_BYTES 64U   /* longest: faulty label (22) + reason (32) + CR LF + '\0' = 57 */

extern const ota_source_t ota_source_storage;

static void __attribute((noreturn)) Blink_Forever(uint32_t half_period_ms)
{
	for(;;)
	{
		Toggle_Status_Led();
		HAL_Delay(half_period_ms);
	}
}

/* One Write_Log_Line call per line, so the "^^" marker stays at the line end. */
static void Log_Labeled_Text(const char *label, const char *text)
{
	char line[LOG_LINE_SIZE_BYTES] = "";

	strncat(line, label, sizeof line - 1U);
	strncat(line, text, sizeof line - 1U - strlen(line));
	strncat(line, "\r\n", sizeof line - 1U - strlen(line));
	Write_Log_Line(line);
}

static void Log_App_Version(const char *label, uint32_t packed_version)
{
	char version_text[FW_VERSION_TEXT_SIZE];

	Format_Fw_Version(packed_version, version_text, sizeof version_text);
	Log_Labeled_Text(label, version_text);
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

/* From here on neither the app nor the bootloader takes this version again. */
static void Refuse_Version(uint32_t version, const char *reason)
{
	Log_Labeled_Text("Update marked faulty: ", reason);
	if (Mark_Version_Faulty(version) != FLASH_STATUS_OK)
		Write_Log_Line("Faulty flag not saved\r\n");
}

/* Returns NULL if the new app is installed, otherwise the reason it is not. */
static const char *Back_Up_And_Install(void)
{
	Write_Log_Line("Backing up application\r\n");
	backup_status_t backup = Backup_Current_App();
	if (backup != BACKUP_OK && backup != BACKUP_NO_VALID_APP)
		return "backup failed";

	Write_Log_Line("Installing update\r\n");
	if (Install_Ota_Update(&ota_source_storage) != OTA_OK || Validate_App() != APP_VALID)
		return "install failed";
	return NULL;
}

static void Run_Requested_Install(uint32_t attempts_made)
{
	uint32_t version = Get_Staged_Version();

	if (attempts_made >= MAX_INSTALL_ATTEMPTS)
	{
		Refuse_Version(version, "power lost during install");
		return;
	}
	if (!Is_Staged_Image_Valid())
	{
		Refuse_Version(version, "bad image");
		return;
	}

	const char *failure = Back_Up_And_Install();
	if (failure != NULL)
	{
		Refuse_Version(version, failure);         /* Run_Bootloader restores the backup */
		return;
	}
	Log_App_Version("Trial boot of version ", version);
}

/* Still in trial at boot: the last launch ended without a confirmation. */
static void Continue_Trial(const app_header_t *header)
{
	if (header->trial_count >= MAX_TRIAL_BOOTS || Validate_App() != APP_VALID)
	{
		Refuse_Version(header->version, "new version did not run properly");
		return;
	}
	if (Count_Trial_Launch() != FLASH_STATUS_OK)
		Write_Log_Line("Trial boot not counted\r\n");
	Log_App_Version("Trial boot of version ", header->version);
}

/* The new app is in bank 1 and has been launched, but has not confirmed. */
static bool Is_On_Trial(const app_header_t *header)
{
	return header->install_flag == INSTALL_FLAG_REQUESTED
	    && header->size_bytes != 0U && header->trial_count != 0U;
}

static void Process_Install_Flag(void)
{
	const app_header_t header = Read_App_Header();

	if (Is_On_Trial(&header))
		Continue_Trial(&header);
	else if (header.install_flag == INSTALL_FLAG_REQUESTED)
		Run_Requested_Install(header.trial_count);
	else if (header.install_flag == INSTALL_FLAG_FAULTY)
		Log_App_Version("Faulty version, not installed: ", header.faulty_version);
}

/* Runs on every boot, not only after a failure: if power is cut between the
 * faulty mark and the restore, the next boot still finishes the rollback. */
static void Replace_Faulty_App(void)
{
	const app_header_t header = Read_App_Header();

	if (!Is_Fw_Version_Set(header.version) || header.version != header.faulty_version)
		return;
	if (!Is_Backup_Valid() || Get_Backup_Version() == header.version)
	{
		Write_Log_Line("Faulty app kept: no older backup\r\n");
		return;
	}

	Write_Log_Line("Faulty app: rolling back\r\n");
	if (Restore_App_Backup() != BACKUP_OK)
		Write_Log_Line("Rollback failed\r\n");     /* Validate_App below decides what is next */
}

/* Launch_App returns only if it refused the stack pointer. In a trial there is
 * an older app to go back to: mark the new one and let the next boot restore. */
static void Handle_Refused_Launch(void)
{
	const app_header_t header = Read_App_Header();

	if (Is_On_Trial(&header) && Mark_Version_Faulty(header.version) == FLASH_STATUS_OK)
		NVIC_SystemReset();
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

	if (Repair_App_Header() != FLASH_STATUS_OK)
		Write_Log_Line("Header repair failed\r\n");
	Process_Install_Flag();
	Replace_Faulty_App();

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

	Handle_Refused_Launch();
	Write_Log_Line("No valid application\r\n");
	Blink_Forever(BLINK_FAST_MS);

}
