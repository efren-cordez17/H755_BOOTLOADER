/*
 * app_header.h
 *
 *
 *
 */

#ifndef INC_APP_HEADER_H_
#define INC_APP_HEADER_H_

#include <stdint.h>
#include <stdbool.h>
#include "flash_driver.h"
#include "flash_layout.h"

#define APP_MAGIC_NUMBER 0xABCDEFABu /*Marker that means an image is installed*/
#define OTA_REQUEST_NONE 0u
#define OTA_REQUEST_PENDING 1u

typedef struct
{
	uint32_t ota_request_flag;
    uint32_t magic_number;
    uint32_t size_bytes;      // application size in bytes
    uint32_t crc32;           // CRC32 of application
    uint32_t version;		  // FW_VERSION_PACK(major, minor, patch), see firmware_version.h
} app_header_t;

typedef struct
{
    uint32_t magic;        // OTA image magic_number
    uint32_t image_size;   // Application binary size ONLY
    uint32_t crc;          // CRC32 of application binary ONLY
    uint32_t version;      // Firmware version
} ota_image_hdr_t;

bool Is_Ota_Requested(void);
flash_status_t Erase_App_Header(void);
flash_status_t Write_App_Header(const app_header_t *header);  /* sector must already be erased before write*/
flash_status_t Save_App_Header(const app_header_t *header);   /* erase + write, for field changes */
flash_status_t Set_Ota_Request(bool requested);



/* Compile-time checks: the build stops if a header changes size_bytes. */
_Static_assert(sizeof(app_header_t) == 20u, "header layout changed: update tools too");

static inline const app_header_t *Get_App_Header(void)
{
	return (const app_header_t *)APP_HEADER_ADDRESS; //read straight from flash
}


#endif /* INC_APP_HEADER_H_ */
