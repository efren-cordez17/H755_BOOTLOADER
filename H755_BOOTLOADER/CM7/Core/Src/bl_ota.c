/*
 * bl_ota.c
 *
 *  Created on: 03-Jan-2026
 *      Author: arunrawat
 */


#include "flash_layout.h"
#include "main.h"
#include "flash_operations.h"
#include "bl_ota.h"
#include "app_header.h"
#include "string.h"
#include "crc32.h"



#define OTA_FLAG_START		1

#define CRC32_POLY 0xEDB88320

void bl_crc_init(uint32_t *crc)
{
	*crc = 0xFFFFFFFF;
}

void bl_crc_update(uint32_t *crc, uint8_t *data, uint32_t len)
{
	for (uint32_t i = 0; i < len; i++)
	{
		*crc ^= data[i];
		for (uint32_t j = 0; j < 8; j++)
		{
			if (*crc & 1)
				*crc = (*crc >> 1) ^ CRC32_POLY;
			else
				*crc >>= 1;
		}
	}
}

uint32_t bl_crc_finalize(uint32_t crc)
{
	return crc ^ 0xFFFFFFFF;
}

int check_ota_request (void)
{
	if (flash_read_ota_flag() == OTA_FLAG_START) return 0;
	return 1;
}

/* Fix A: check the whole OTA slot in place, before anything is erased.
   0 = complete image; -2 bad magic; -3 bad size; -7 CRC does not match. */
int bl_ota_check_slot(void)
{
    const ota_image_hdr_t *slot = (const ota_image_hdr_t *)OTA_STORE_ADDRESS;

    if (slot->magic != APP_MAGIC_NUMBER)
        return -2;

    if (slot->image_size == 0 || slot->image_size > APP_MAX_SIZE)
        return -3;

    if (crc32((const uint8_t *)(OTA_STORE_ADDRESS + sizeof(ota_image_hdr_t)),
              slot->image_size) != slot->crc)
        return -7;

    return 0;
}

uint32_t bl_flash_erase_app (void)
{
	HAL_FLASH_Unlock();
	uint32_t error = flash_erase_app();
	HAL_FLASH_Lock();
	return error;
}


int bl_ota_begin(bl_ota_ctx_t *ctx, uint32_t image_size, uint32_t expected_crc)
{
    if (bl_flash_erase_app() != FLASH_ERASE_OK)
        return -1;                       /* app area not erased: writing would corrupt it */
    ctx->write_addr     = APP_START_ADDR;
    ctx->total_received = 0;
    ctx->image_size     = image_size;
    ctx->expected_crc   = expected_crc;
    bl_crc_init(&ctx->running_crc);
    return 0;
}


void bl_flash_write_app_header(uint32_t magic, uint32_t size, uint32_t crc, uint32_t version)
{
	app_header_t hdr;

	hdr.ota_flag = 0;  // clear OTA FLAG
	hdr.magic   = APP_MAGIC_NUMBER;
	hdr.size    = size;
	hdr.crc     = crc;
	hdr.version = version;


	HAL_FLASH_Unlock();
	/* Erase header page ONLY */
	flash_erase_header();

	/* Write header word by word */
//	uint32_t *p = (uint32_t *)&hdr;
//	uint32_t addr = APP_HEADER_ADDR;

	memset(hdr.reserved, 0xFF, sizeof(hdr.reserved));
	flash_write_flashword(APP_HEADER_ADDR, (const uint8_t *)&hdr);
	HAL_FLASH_Lock();
}

int bl_ota_write_chunk(bl_ota_ctx_t *ctx, uint8_t *data, uint32_t len)
{
	if ((ctx->total_received + len) > ctx->image_size)
		return -1;

	/* Update CRC ONLY on real data bytes */
	bl_crc_update(&ctx->running_crc, data, len);

	/* Write data to flash, handling last unaligned word safely */
	HAL_FLASH_Unlock();
	//uint32_t i = 0;

	if (flash_write_bytes(ctx->write_addr, data, len) != 0)
	    {
	        HAL_FLASH_Lock();
	        return -1;
	    }

	ctx->write_addr += (len + FLASH_WORD_BYTES - 1) & ~(FLASH_WORD_BYTES - 1);

	HAL_FLASH_Lock();
	ctx->total_received += len;
	return 0;
}

int bl_ota_finalize(bl_ota_ctx_t *ctx, ota_image_hdr_t *hdr)
{
	if (ctx->total_received != ctx->image_size)
		return -1;

	uint32_t final_crc = bl_crc_finalize(ctx->running_crc);

	if (final_crc != ctx->expected_crc)
	{
		/* OTA failed → stay in bootloader */
		return -2;
	}

	/* Commit application */
	bl_flash_write_app_header(hdr->magic, ctx->image_size, final_crc, hdr->version);
	return 0;
}

int bl_ota_run(bl_ota_ctx_t *ctx, ota_stream_t *stream)
{
    ota_image_hdr_t hdr;

    /* Read OTA header */
    if (stream->read((uint8_t *)&hdr, sizeof(hdr)) != 0)
        return -1;

    /* Validate header */
    if (hdr.magic != APP_MAGIC_NUMBER)
        return -2;

    if (hdr.image_size == 0 || hdr.image_size > APP_MAX_SIZE)
        return -3;

    /* The whole slot must be good before bl_ota_begin() erases the application */
    int slot_err = bl_ota_check_slot();
    if (slot_err != 0)
        return slot_err;

    /* Calculate total OTA image size */
    uint32_t total_size =
        sizeof(ota_image_hdr_t) + hdr.image_size;

    /* Inform stream about bounds */
    if (stream->set_total_size)
        stream->set_total_size(total_size);

    /* Start OTA: erase the application area */
    if (bl_ota_begin(ctx, hdr.image_size, hdr.crc) != 0)
        return -7;

    /* Receive firmware payload */
    uint32_t remaining = hdr.image_size;
    uint8_t buf[256];

    while (remaining)
    {
        uint32_t len = (remaining > sizeof(buf)) ? sizeof(buf) : remaining;

        if (stream->read(buf, len) != 0)
            return -4;

        if (bl_ota_write_chunk(ctx, buf, len) != 0)
            return -5;

        remaining -= len;
    }

    /* Finalize OTA */
    if (bl_ota_finalize(ctx, &hdr) != 0)
        return -6;

    return 0;
}


/* ---------------- Dual-bank additions ---------------- */

/* Checks an image (16 B header + app) stored at 'area'.
 * Returns 0 = valid, 1 = no magic (empty or not an image),
 *         3 = size out of range, 4 = CRC mismatch.
 * Same codes as bootloader_is_app_valid(). */
int bl_image_verify(uint32_t area)
{
    const ota_image_hdr_t *hdr = (const ota_image_hdr_t *)area;

    if (hdr->magic != APP_MAGIC_NUMBER)
        return 1;
    if (hdr->image_size == 0 || hdr->image_size > APP_MAX_SIZE)
        return 3;
    if (crc32((const uint8_t *)(area + IMG_HDR_SIZE), hdr->image_size) != hdr->crc)
        return 4;
    return 0;
}

/* Copies the running app into bank 2 S4-S5 as an image
 * (16 B header + app), then verifies the copy.
 * Call only when bootloader_is_app_valid() == 0. Returns 0 on success. */
int bl_backup_app(void)
{
    const app_header_t *cur = (const app_header_t *)APP_HEADER_ADDR;
    const uint8_t *app = (const uint8_t *)APP_START_ADDR;
    ota_image_hdr_t hdr;
    uint8_t buf[256];
    uint32_t total, pos, n, i;
    int err = 0;

    hdr.magic      = APP_MAGIC_NUMBER;                 /* image header built from the sector 1 header */
    hdr.image_size = cur->size;
    hdr.crc        = cur->crc;
    hdr.version    = cur->version;
    total = IMG_HDR_SIZE + hdr.image_size;

    HAL_FLASH_Unlock();
    if (flash_erase_backup() != FLASH_ERASE_OK)
        err = -1;

    for (pos = 0; err == 0 && pos < total; pos += n)
    {
        n = (total - pos > sizeof(buf)) ? sizeof(buf) : (total - pos);
        for (i = 0; i < n; i++)                 /* image byte pos+i: header first, then app */
        {
            uint32_t p = pos + i;
            buf[i] = (p < IMG_HDR_SIZE) ? ((const uint8_t *)&hdr)[p]
                                            : app[p - IMG_HDR_SIZE];
        }
        if (flash_write_bytes(BACKUP_START_ADDR + pos, buf, n) != 0)
            err = -2;
    }
    HAL_FLASH_Lock();

    if (err == 0 && bl_image_verify(BACKUP_START_ADDR) != 0)    /* step 4 */
        err = -3;
    return err;
}

/* Rewrites the sector 1 header with the same values and ota_flag = 0.
 * Used when an update is refused, so the request is not retried forever. */
void bl_clear_ota_flag(void)
{
    const app_header_t *cur = (const app_header_t *)APP_HEADER_ADDR;
    uint32_t size = cur->size, crc = cur->crc, version = cur->version;  /* copied before sector 1 is erased */

    bl_flash_write_app_header(APP_MAGIC_NUMBER, size, crc, version);
}

/* Erases bank 2 S6-S7 after the installed app passed its CRC check. */
uint32_t bl_erase_rx(void)
{
    HAL_FLASH_Unlock();
    uint32_t error = flash_erase_rx();
    HAL_FLASH_Lock();
    return error;
}
