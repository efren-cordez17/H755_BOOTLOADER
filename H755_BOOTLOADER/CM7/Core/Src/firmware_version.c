/*
 * firmware_version.c
 *
 *
 *      Author: jefje
 */

#include <string.h>
#include "firmware_version.h"

#define DECIMAL_BASE        10U
#define MAX_FIELD_DIGITS    5U        /* 65535, the widest field */
#define UNSET_VERSION_TEXT  "unset"

/* Writes value in decimal at cursor; returns the position after the last digit. */
static char *Append_Decimal(char *cursor, uint32_t value)
{
	char reversed[MAX_FIELD_DIGITS];
	uint32_t count = 0U;

	do
	{
		reversed[count++] = (char)('0' + (value % DECIMAL_BASE));
		value /= DECIMAL_BASE;
	} while (value != 0U && count < MAX_FIELD_DIGITS);

	while (count > 0U)
		*cursor++ = reversed[--count];
	return cursor;
}

bool Is_Fw_Version_Set(uint32_t packed_version)
{
	return packed_version != FW_VERSION_UNSET;
}

fw_version_t Unpack_Fw_Version(uint32_t packed_version)
{
	const fw_version_t version = {
		.major = (uint8_t)((packed_version >> FW_VERSION_MAJOR_SHIFT) & FW_VERSION_MAJOR_MASK),
		.minor = (uint8_t)((packed_version >> FW_VERSION_MINOR_SHIFT) & FW_VERSION_MINOR_MASK),
		.patch = (uint16_t)(packed_version & FW_VERSION_PATCH_MASK),
	};
	return version;
}

/* Hand-written instead of snprintf: keeps the printf formatter out of the bootloader. */
void Format_Fw_Version(uint32_t packed_version, char *text, size_t text_size)
{
	if (text_size < FW_VERSION_TEXT_SIZE)
	{
		if (text_size > 0U)
			text[0] = '\0';
		return;
	}

	if (!Is_Fw_Version_Set(packed_version))
	{
		strcpy(text, UNSET_VERSION_TEXT);
		return;
	}

	const fw_version_t version = Unpack_Fw_Version(packed_version);
	char *cursor = text;

	cursor = Append_Decimal(cursor, version.major);
	*cursor++ = '.';
	cursor = Append_Decimal(cursor, version.minor);
	*cursor++ = '.';
	cursor = Append_Decimal(cursor, version.patch);
	*cursor = '\0';
}
