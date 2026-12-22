/*
 * ota_update.h
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#ifndef INC_OTA_UPDATE_H_
#define INC_OTA_UPDATE_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
	uint32_t magic_number;
	uint32_t payload_size_bytes;	/* firmware bytes size */
	uint32_t payload_crc32;
	uint32_t version;		/* FW_VERSION_PACK(major, minor, patch); copied into the app header */
	uint32_t padding[4];	/* fills the prefix to one 32-byte flash word */
} ota_image_prefix_t;

_Static_assert(sizeof(ota_image_prefix_t) == 32U, "prefix must be exactly one flash word");

/* Image source: BANK2 Flash Sector */
typedef struct
{
	bool (*Read_Exact)(uint8_t *buffer, uint32_t size_bytes);  //Return true if success
	void (*Announce_Total_Size)(uint32_t total_size_bytes);    //Can be NULL
} ota_source_t;

typedef enum
{
	OTA_OK = 0,
	OTA_SOURCE_READ_FAILED,
	OTA_BAD_IMAGE_MAGIC,
	OTA_BAD_IMAGE_SIZE,
	OTA_BAD_IMAGE_VERSION,
	OTA_ERASE_FAILED,
	OTA_WRITE_FAILED,
	OTA_CRC_MISMATCH,
	OTA_HEADER_WRITE_FAILED
} ota_status_t;

ota_status_t Install_Ota_Update(const ota_source_t *source);
bool         Is_Staged_Image_Valid(void);   /* checks only: erases nothing */
uint32_t     Get_Staged_Version(void);

#endif /* INC_OTA_UPDATE_H_ */
