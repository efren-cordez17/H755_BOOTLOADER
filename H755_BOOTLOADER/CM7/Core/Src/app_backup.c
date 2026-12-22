/*
 * app_backup.c
 *
 *  Created on: Dec 3, 2026
 *      Author: jefje
 */


#include "app_backup.h"
#include "app_header.h"
#include "app_validation.h"
#include "crc32.h"
#include "flash_driver.h"
#include "flash_layout.h"
#include "util.h"

#define COPY_CHUNK_SIZE_BYTES 256U

static const app_header_t *Get_Backup_Header(void)
{
	return (const app_header_t *)BACKUP_HEADER_ADDRESS;
}

static bool Is_Backup_Header_Valid(const app_header_t *header)
{
	return header->magic_number == APP_MAGIC_NUMBER && header->size_bytes != 0U && header->size_bytes <= APP_MAX_SIZE_BYTES;
}

bool Is_Backup_Valid(void)
{
	const app_header_t *header = Get_Backup_Header();
	if (!Is_Backup_Header_Valid(header))
		return false;
	return Update_Crc32(CRC32_INITIAL_VALUE, (const void *)BACKUP_START_ADDR, header->size_bytes) == header->crc32;
}

uint32_t Get_Backup_Version(void)
{
	return Get_Backup_Header()->version;
}

static flash_status_t Copy_Flash(uint32_t source, uint32_t destination, uint32_t size_bytes)
{
	for(uint32_t offset = 0U; offset < size_bytes; offset += COPY_CHUNK_SIZE_BYTES)
	{
		uint32_t chunk_size = Get_Min_U32(COPY_CHUNK_SIZE_BYTES, size_bytes - offset);
		flash_status_t status = Write_Flash(destination + offset, (const void *)(source + offset), (chunk_size));
		if (status != FLASH_STATUS_OK)
			return status;
	}

	return FLASH_STATUS_OK;
}

/* Header first, then img sectors*/
static flash_status_t Erase_Header_And_Image(uint32_t header_address, uint32_t image_address, uint32_t image_size_bytes)
{
	flash_status_t status = Erase_Flash(header_address, FLASH_SECTOR_SIZE_BYTES);
	if(status != FLASH_STATUS_OK)
		return status;

	return Erase_Flash(image_address, Align_Up_U32(image_size_bytes, FLASH_SECTOR_SIZE_BYTES));
}

backup_status_t Backup_Current_App(void)
{
	if(Validate_App() != APP_VALID)
		return BACKUP_NO_VALID_APP;

	app_header_t record = *Get_App_Header();  /* RAM copy of current header*/
	record.install_flag = INSTALL_FLAG_NONE;

	if(Erase_Header_And_Image(BACKUP_HEADER_ADDRESS, BACKUP_START_ADDR, record.size_bytes) != FLASH_STATUS_OK)
		return BACKUP_ERASE_FAILED;
	if(Copy_Flash(APP_ADDRESS, BACKUP_START_ADDR, record.size_bytes) != FLASH_STATUS_OK)
		return BACKUP_COPY_FAILED;
	if(Write_Flash(BACKUP_HEADER_ADDRESS, &record, sizeof record) != FLASH_STATUS_OK)
		return BACKUP_HEADER_FAILED;

	return Is_Backup_Valid() ? BACKUP_OK : BACKUP_VERIFY_FAILED;
}

backup_status_t Restore_App_Backup(void)
{
	if(!Is_Backup_Valid())
		return BACKUP_NOT_AVAILABLE;

	const app_header_t record = *Get_Backup_Header();

	/* The header stays in flash with size 0, so the faulty version is not lost */
	if(Invalidate_Installed_App() != FLASH_STATUS_OK)
		return BACKUP_ERASE_FAILED;
	if(Erase_Flash(APP_ADDRESS, Align_Up_U32(record.size_bytes, FLASH_SECTOR_SIZE_BYTES)) != FLASH_STATUS_OK)
		return BACKUP_ERASE_FAILED;
	if(Copy_Flash(BACKUP_START_ADDR, APP_ADDRESS, record.size_bytes) != FLASH_STATUS_OK)
		return BACKUP_COPY_FAILED;
	if(Commit_Installed_App(record.size_bytes, record.crc32, record.version) != FLASH_STATUS_OK)
		return BACKUP_HEADER_FAILED;

	return (Validate_App() == APP_VALID) ? BACKUP_OK : BACKUP_VERIFY_FAILED;
}
