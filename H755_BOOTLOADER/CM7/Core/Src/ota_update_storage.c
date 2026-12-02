/*
 * ota_update_storage.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <string.h>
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

const ota_source_t ota_source_storage = {
	.Read_Exact = Read_Exact,
	.Announce_Total_Size = Announce_Total_Size,
};


