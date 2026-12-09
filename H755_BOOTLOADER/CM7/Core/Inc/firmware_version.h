/*
 * firmware_version.h
 *
 *
 *      Author: jefje
 */

#ifndef INC_FIRMWARE_VERSION_H_
#define INC_FIRMWARE_VERSION_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Packed layout shared with the PC script: 0xMMmmPPPP.
 * The highest field sits in the highest bits, so comparing two packed
 * words as plain integers gives the same order as comparing versions. */
#define FW_VERSION_MAJOR_SHIFT  24U
#define FW_VERSION_MINOR_SHIFT  16U
#define FW_VERSION_MAJOR_MASK   0xFFU
#define FW_VERSION_MINOR_MASK   0xFFU
#define FW_VERSION_PATCH_MASK   0xFFFFU
#define FW_VERSION_UNSET        0xFFFFFFFFu  /* erased flash; never a real release */
#define FW_VERSION_TEXT_SIZE    16U          /* "255.255.65535" + '\0' = 14 chars */

/* For the app build: FW_VERSION_PACK(7, 2, 0) == 0x07020000 */
#define FW_VERSION_PACK(major, minor, patch) \
	((((uint32_t)(major) & FW_VERSION_MAJOR_MASK) << FW_VERSION_MAJOR_SHIFT) | \
	 (((uint32_t)(minor) & FW_VERSION_MINOR_MASK) << FW_VERSION_MINOR_SHIFT) | \
	  ((uint32_t)(patch) & FW_VERSION_PATCH_MASK))

typedef struct
{
	uint8_t  major;
	uint8_t  minor;
	uint16_t patch;
} fw_version_t;

bool         Is_Fw_Version_Set(uint32_t packed_version);
fw_version_t Unpack_Fw_Version(uint32_t packed_version);
void         Format_Fw_Version(uint32_t packed_version, char *text, size_t text_size);


#endif /* INC_FIRMWARE_VERSION_H_ */
