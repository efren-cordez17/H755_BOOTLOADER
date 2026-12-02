/*
 * crc32.c
 *
 *  Created on: Dec 13, 2025
 *
 */

#include <stdbool.h>
#include "crc32.h"

#define CRC32_REFLECTED_POLYNOMIAL 0xEDB88320
#define BITS_PER_BYTE 8U

static uint32_t Process_Crc32_Byte(uint32_t crc, uint8_t byte)
{
	crc ^= byte;
	for (uint32_t bit = 0U; bit < BITS_PER_BYTE; bit++)
	{
		bool lowest_bit_set = (crc & 1u) != 0u;
		crc >>= 1;
		if(lowest_bit_set)
			crc ^= CRC32_REFLECTED_POLYNOMIAL;
	}
	return crc;
}

uint32_t Update_Crc32(uint32_t crc, const void *data, uint32_t size_bytes)
{
	const uint8_t *bytes = (const uint8_t *)data;

	crc = ~crc;
	for (uint32_t i = 0U; i < size_bytes; i++)
		crc = Process_Crc32_Byte(crc, bytes[i]);
	return ~crc;
}


