/*
 * ota_update.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#include "stddef.h"
#include "app_header.h"
#include "crc32.h"
#include "flash_driver.h"
#include "flash_layout.h"
#include "ota_update.h"
#include "util.h"
#include "firmware_version.h"

#define OTA_CHUNK_SIZE_BYTES 256U 	//flash write unit multiple

/* The prefix shares the staging area with the payload, so the payload
 * gets what is left after the prefix: 256 KB - 32 B = 262,112 B. */
#define OTA_MAX_PAYLOAD_SIZE_BYTES (OTA_STORAGE_SIZE_BYTES - sizeof(ota_image_prefix_t))

_Static_assert(OTA_MAX_PAYLOAD_SIZE_BYTES <= APP_MAX_SIZE_BYTES,
               "staged payload must fit the application area");

static ota_status_t Read_And_Check_Prefix(const ota_source_t *source, ota_image_prefix_t *prefix)
{
	if(!source->Read_Exact((uint8_t *)prefix, sizeof *prefix))
		return OTA_SOURCE_READ_FAILED;
	if(prefix->magic_number != APP_MAGIC_NUMBER)
		return OTA_BAD_IMAGE_MAGIC;
	if(prefix->payload_size_bytes == 0U || prefix->payload_size_bytes > APP_MAX_SIZE_BYTES)
		return OTA_BAD_IMAGE_SIZE;
	if(!Is_Fw_Version_Set(prefix->version))
		return OTA_BAD_IMAGE_VERSION;
	return OTA_OK;
}

/*Check header: a power cut mid-update leaves "no valid application",
 * never a half-written image that still looks valid. */

static ota_status_t Erase_Installed_App(void)
{
	if(Erase_App_Header() != FLASH_STATUS_OK)        /* invalidate first */
		return OTA_ERASE_FAILED;
	if(Erase_Flash(APP_ADDRESS, APP_MAX_SIZE_BYTES) != FLASH_STATUS_OK)
		return OTA_ERASE_FAILED;
	return OTA_OK;
}


static ota_status_t Copy_Payload_To_Flash(const ota_source_t *source, uint32_t payload_size_bytes, uint32_t *crc32_of_written_bytes)
{
	uint8_t chunk[OTA_CHUNK_SIZE_BYTES];
	uint32_t crc32 = CRC32_INITIAL_VALUE;

	for(uint32_t offset = 0U; offset < payload_size_bytes; offset += OTA_CHUNK_SIZE_BYTES)
	{
		uint32_t chunk_size = Get_Min_U32(OTA_CHUNK_SIZE_BYTES, payload_size_bytes - offset);

		if(!source->Read_Exact(chunk, chunk_size))
			return OTA_SOURCE_READ_FAILED;
		if(Write_Flash(APP_ADDRESS + offset, chunk, chunk_size) != FLASH_STATUS_OK)
			return OTA_WRITE_FAILED;

		crc32 = Update_Crc32(crc32, chunk, chunk_size);
	}

	*crc32_of_written_bytes = crc32;
	return OTA_OK;
}


/* New image is installed and final only after writing the header.
 * The header sector was erased by Erase_Installed_App: write only. */
static ota_status_t Commit_Header(const ota_image_prefix_t *prefix)
{
	const app_header_t header = {
			.ota_request_flag = OTA_REQUEST_NONE,
			.magic_number     = prefix->magic_number,
			.size_bytes       = prefix->payload_size_bytes,
			.crc32            = prefix->payload_crc32,
			.version          = prefix->version,
	};

	return (Write_App_Header(&header) == FLASH_STATUS_OK) ? OTA_OK : OTA_HEADER_WRITE_FAILED;
}

ota_status_t Install_Ota_Update(const ota_source_t *source)
{
	ota_image_prefix_t prefix;
	uint32_t written_crc32 = CRC32_INITIAL_VALUE;

	ota_status_t status = Read_And_Check_Prefix(source, &prefix);
	if(status != OTA_OK)
		return status;

	if(source->Announce_Total_Size != NULL)
		source->Announce_Total_Size(sizeof prefix + prefix.payload_size_bytes);

	status = Erase_Installed_App();
	if(status != OTA_OK)
		return status;

	status = Copy_Payload_To_Flash(source, prefix.payload_size_bytes, &written_crc32);
	if(status != OTA_OK)
		return status;

	if(written_crc32 != prefix.payload_crc32)
		return OTA_CRC_MISMATCH;

	return Commit_Header(&prefix);
}

