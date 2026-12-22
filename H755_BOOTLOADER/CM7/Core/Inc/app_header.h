/*
 * app_header.h
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 *
 * The SAME app_header.h and app_header.c are built in the bootloader and in
 * the app: change one, copy it to the other.
 */

#ifndef INC_APP_HEADER_H_
#define INC_APP_HEADER_H_

#include <stdint.h>
#include <stdbool.h>
#include "flash_driver.h"
#include "flash_layout.h"

#define APP_MAGIC_NUMBER 0xABCDEFABu /*Marker that means an image is installed*/

/* Values of install_flag */
#define INSTALL_FLAG_NONE       0u   /* nothing to do */
#define INSTALL_FLAG_REQUESTED  1u   /* user answered Y: install, then try the new version */
#define INSTALL_FLAG_FAULTY     2u   /* an update failed, see faulty_version; back to 0 after the SMS */

/* Every value has one fixed place, like the settings in config.c. The whole
 * header is one 32-byte flash word, so it is written in a single step. */
typedef struct
{
	uint32_t install_flag;      /* 0x08020000 */
	uint32_t magic_number;      /* 0x08020004 */
	uint32_t size_bytes;        /* 0x08020008: application size in bytes, 0 = no app installed */
	uint32_t crc32;             /* 0x0802000C: CRC32 of application */
	uint32_t version;           /* 0x08020010: FW_VERSION_PACK(major, minor, patch), see firmware_version.h */
	uint32_t faulty_version;    /* 0x08020014: never download or install it again */
	uint32_t declined_version;  /* 0x08020018: user answered N, do not offer it again */
	uint32_t trial_count;       /* 0x0802001C: install attempts, then launches of the new app */
} app_header_t;

/* Compile-time check: the build stops if the header is not one flash word. */
_Static_assert(sizeof(app_header_t) == 32u, "header must be exactly one flash word");

app_header_t   Read_App_Header(void);
flash_status_t Save_App_Header(const app_header_t *header);
flash_status_t Repair_App_Header(void);

/* App: each changes its own place and leaves the others as they are */
flash_status_t Request_Install(void);
flash_status_t Confirm_Installed_App(void);
flash_status_t Mark_Version_Declined(uint32_t version);
flash_status_t Clear_Install_Flag(void);

/* Both */
flash_status_t Mark_Version_Faulty(uint32_t version);

/* Bootloader */
flash_status_t Count_Trial_Launch(void);
flash_status_t Invalidate_Installed_App(void);
flash_status_t Commit_Installed_App(uint32_t size_bytes, uint32_t crc32, uint32_t version);

static inline const app_header_t *Get_App_Header(void)
{
	return (const app_header_t *)APP_HEADER_ADDRESS; //read straight from flash
}


#endif /* INC_APP_HEADER_H_ */
