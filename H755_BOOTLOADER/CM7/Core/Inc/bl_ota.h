/*
 * bl_ota.h
 *
 *  Created on: 03-Jan-2026
 *      Author: arunrawat
 */

#ifndef INC_BL_OTA_H_
#define INC_BL_OTA_H_

#include "app_header.h"

int check_ota_request (void);

typedef struct
{
    uint32_t write_addr;       /* Current flash write address */
    uint32_t total_received;   /* Bytes written so far */
    uint32_t image_size;       /* Expected firmware size */
    uint32_t expected_crc;     /* Expected final CRC */
    uint32_t running_crc;      /* CRC accumulator */
} bl_ota_ctx_t;

/*
typedef struct
{
    uint32_t magic;        // OTA image magic
    uint32_t image_size;   // Application binary size ONLY
    uint32_t crc;          // CRC32 of application binary ONLY
    uint32_t version;      // Firmware version
} ota_image_hdr_t;
*/


typedef struct
{
    int  (*read)(uint8_t *buf, uint32_t len);
    void (*set_total_size)(uint32_t total_size);
} ota_stream_t;

int bl_ota_run(bl_ota_ctx_t *ctx, ota_stream_t *stream);
int bl_ota_check_slot(void);   /* 0 = complete image in the slot; -2 magic, -3 size, -7 CRC */
void bl_flash_write_app_header(uint32_t magic, uint32_t size, uint32_t crc, uint32_t version);


/* Dual-bank additions (bl_ota.c) */
int      bl_image_verify(uint32_t area);
int      bl_backup_app(void);
void     bl_clear_ota_flag(void);
uint32_t bl_erase_rx(void);

#endif /* INC_BL_OTA_H_ */
