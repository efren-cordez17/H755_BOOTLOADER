/*
 * ota_update_storage.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <string.h>
#include "app_header.h"
#include "app_validation.h"
#include "crc32.h"
#include "firmware_version.h"
#include "flash_layout.h"
#include "ota_update.h"

static uint32_t read_offset = 0U;
static uint32_t total_size_bytes = sizeof(ota_image_prefix_t);

static void Announce_Total_Size(uint32_t total)
{
	total_size_bytes = total;
}

static bool Read_Exact(uint8_t *buffer, uint32_t size_bytes)
{
	bool fits_declared_size = read_offset + size_bytes <= total_size_bytes;
	bool fits_storage = read_offset + size_bytes <= OTA_STORAGE_SIZE_BYTES;
	if(!fits_declared_size || !fits_storage)
		return false;

	memcpy(buffer, (const void *)(OTA_STORAGE_ADDRESS + read_offset), size_bytes);  //flash is memory mapped
	read_offset += size_bytes;
	return true;
}

/* Every check that can be made before the running app is touched. A bad
 * image then costs nothing: no backup, no erase, no restore. */
bool Is_Staged_Image_Valid(void)
{
	const ota_image_prefix_t *prefix = (const ota_image_prefix_t *)OTA_STORAGE_ADDRESS;
	uint32_t payload_address = OTA_STORAGE_ADDRESS + sizeof *prefix;

	if (prefix->magic_number != APP_MAGIC_NUMBER || !Is_Fw_Version_Set(prefix->version))
		return false;
	if (prefix->payload_size_bytes == 0U || prefix->payload_size_bytes > OTA_STORAGE_SIZE_BYTES - sizeof *prefix)
		return false;

	/* Catches an app linked for the wrong address, e.g. 0x08000000 */
	uint32_t reset_handler = *(const volatile uint32_t *)(payload_address + VECTOR_TABLE_RESET_HANDLER_OFFSET);
	if (!Is_Inside_App_Region(reset_handler))
		return false;

	return Update_Crc32(CRC32_INITIAL_VALUE, (const void *)payload_address, prefix->payload_size_bytes)
	       == prefix->payload_crc32;
}

uint32_t Get_Staged_Version(void)
{
	return ((const ota_image_prefix_t *)OTA_STORAGE_ADDRESS)->version;
}

const ota_source_t ota_source_storage = {
	.Read_Exact = Read_Exact,
	.Announce_Total_Size = Announce_Total_Size,
};


