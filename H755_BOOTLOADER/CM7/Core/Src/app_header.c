/*
 * app_header.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#include <string.h>
#include "app_header.h"
#include "crc32.h"
#include "firmware_version.h"

#define ERASED_FLASH_WORD 0xFFFFFFFFUL

/* The copy has its own CRC: a half-written copy must never be restored. */
typedef struct
{
	app_header_t header;
	uint32_t     header_crc32;
	uint32_t     padding[7];      /* fills the second flash word */
} header_copy_t;

_Static_assert(sizeof(header_copy_t) == 64U, "copy must be exactly two flash words");

static uint32_t Compute_Header_Crc32(const app_header_t *header)
{
	return Update_Crc32(CRC32_INITIAL_VALUE, header, sizeof *header);
}

static bool Is_Header_Readable(app_header_t *header)
{
	return Read_Flash_Guarded(APP_HEADER_ADDRESS, header, sizeof *header)
	    && header->magic_number == APP_MAGIC_NUMBER;
}

static bool Is_Header_Copy_Valid(header_copy_t *copy)
{
	return Read_Flash_Guarded(HEADER_COPY_ADDRESS, copy, sizeof *copy)
	    && copy->header.magic_number == APP_MAGIC_NUMBER
	    && copy->header_crc32 == Compute_Header_Crc32(&copy->header);
}

static flash_status_t Write_Header_Copy(const app_header_t *header)
{
	header_copy_t copy = { .header = *header, .header_crc32 = Compute_Header_Crc32(header) };
	header_copy_t stored;

	flash_status_t status = Erase_Flash(HEADER_COPY_ADDRESS, FLASH_SECTOR_SIZE_BYTES);
	if (status != FLASH_STATUS_OK)
		return status;
	status = Write_Flash(HEADER_COPY_ADDRESS, &copy, sizeof copy);
	if (status != FLASH_STATUS_OK)
		return status;
	return Is_Header_Copy_Valid(&stored) ? FLASH_STATUS_OK : FLASH_STATUS_WRITE_FAILED;
}

/* The CPU stops during this erase: the code runs from the same bank. */
static flash_status_t Rewrite_Header_Sector(const app_header_t *header)
{
	app_header_t stored;

	flash_status_t status = Erase_Flash(APP_HEADER_ADDRESS, APP_HEADER_SIZE_BYTES);
	if (status != FLASH_STATUS_OK)
		return status;
	status = Write_Flash(APP_HEADER_ADDRESS, header, sizeof *header);
	if (status != FLASH_STATUS_OK)
		return status;

	/* Read back, as Save_Flash_Config does */
	bool is_stored = Is_Header_Readable(&stored) && memcmp(&stored, header, sizeof stored) == 0;
	return is_stored ? FLASH_STATUS_OK : FLASH_STATUS_WRITE_FAILED;
}

/* RAM copy of the header, or an empty header on a new board. */
app_header_t Read_App_Header(void)
{
	app_header_t header;

	if (!Is_Header_Readable(&header))
	{
		header = (app_header_t){
			.install_flag     = INSTALL_FLAG_NONE,
			.magic_number     = APP_MAGIC_NUMBER,
			.version          = FW_VERSION_UNSET,
			.faulty_version   = FW_VERSION_UNSET,
			.declined_version = FW_VERSION_UNSET,
		};
	}

	/* A header flashed by the old 20-byte tools leaves this place erased */
	if (header.trial_count == ERASED_FLASH_WORD)
		header.trial_count = 0U;
	return header;
}

/* Copy first, sector 1 second: one of the two is complete at any moment. */
flash_status_t Save_App_Header(const app_header_t *header)
{
	app_header_t current;

	/* Erasing wears the sector: skip the write when nothing changed */
	if (Is_Header_Readable(&current) && memcmp(&current, header, sizeof current) == 0)
		return FLASH_STATUS_OK;

	flash_status_t status = Write_Header_Copy(header);
	if (status != FLASH_STATUS_OK)
		return status;               /* sector 1 is untouched */
	return Rewrite_Header_Sector(header);
}

/* First step of every boot. No readable header, but a good copy: power was
 * lost while the header was being saved. Finish that save. */
flash_status_t Repair_App_Header(void)
{
	app_header_t header;
	header_copy_t copy;

	if (Is_Header_Readable(&header) || !Is_Header_Copy_Valid(&copy))
		return FLASH_STATUS_OK;
	return Rewrite_Header_Sector(&copy.header);
}

/* User answered Y. This is the only thing that makes the bootloader install. */
flash_status_t Request_Install(void)
{
	app_header_t header = Read_App_Header();
	header.install_flag = INSTALL_FLAG_REQUESTED;
	header.trial_count = 0U;
	return Save_App_Header(&header);
}

flash_status_t Confirm_Installed_App(void)
{
	app_header_t header = Read_App_Header();
	header.install_flag = INSTALL_FLAG_NONE;
	header.trial_count = 0U;
	return Save_App_Header(&header);
}

flash_status_t Mark_Version_Declined(uint32_t version)
{
	app_header_t header = Read_App_Header();
	header.declined_version = version;
	return Save_App_Header(&header);
}

flash_status_t Clear_Install_Flag(void)
{
	app_header_t header = Read_App_Header();
	header.install_flag = INSTALL_FLAG_NONE;
	return Save_App_Header(&header);
}

flash_status_t Mark_Version_Faulty(uint32_t version)
{
	app_header_t header = Read_App_Header();
	header.install_flag = INSTALL_FLAG_FAULTY;
	header.faulty_version = version;
	header.trial_count = 0U;
	return Save_App_Header(&header);
}

/* Counted in flash before the launch: a crash cannot skip the count. */
flash_status_t Count_Trial_Launch(void)
{
	app_header_t header = Read_App_Header();
	header.trial_count++;
	return Save_App_Header(&header);
}

/* Done before the app sectors are erased: size 0 means "no app", so a power
 * cut never leaves a half image that is read or launched. */
flash_status_t Invalidate_Installed_App(void)
{
	app_header_t header = Read_App_Header();
	header.size_bytes = 0U;
	header.crc32 = 0U;
	header.version = FW_VERSION_UNSET;
	if (header.install_flag == INSTALL_FLAG_REQUESTED)
		header.trial_count++;        /* this install attempt */
	return Save_App_Header(&header);
}

/* Commit step: the image counts as installed only once this succeeds */
flash_status_t Commit_Installed_App(uint32_t size_bytes, uint32_t crc32, uint32_t version)
{
	app_header_t header = Read_App_Header();
	header.size_bytes = size_bytes;
	header.crc32 = crc32;
	header.version = version;
	header.trial_count = (header.install_flag == INSTALL_FLAG_REQUESTED) ? 1U : 0U;   /* 1 = first launch */
	return Save_App_Header(&header);
}
