/*
 * ota_source_memory.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#include <string.h>
#include "ota_image.h"
#include "ota_update.h"

static uint32_t read_offset = 0U;
static uint32_t total_size_bytes = sizeof(ota_image_prefix_t);

static void Announce_Total_Size(uint32_t total)
{
	total_size_bytes = total;
}

static bool Read_Exact(uint8_t *buffer, uint32_t size_bytes)
{
	bool fits_announced_size = read_offset + size_bytes <= total_size_bytes;
	bool fits_array = read_offset + size_bytes <= ota_image_bin_len;
	if(!fits_announced_size || !fits_array)
		return false;

	memcpy(buffer, &ota_image_bin[read_offset], size_bytes);
	read_offset += size_bytes;
	return true;
}

const ota_source_t ota_source_memory = {
	.Read_Exact = Read_Exact,
	.Announce_Total_Size = Announce_Total_Size
};
