/*
 * flash_driver.c
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */


#include <stdbool.h>
#include <string.h>
#include "main.h"
#include "flash_layout.h"
#include "flash_driver.h"
#include "util.h"

#define FLASH_WORD_SIZE_BYTES 32U    //STM32H7 flash size
#define FLASH_WORD_COUNT      (FLASH_WORD_SIZE_BYTES/ sizeof(uint32_t))
#define FLASH_ERASED_BYTE     0xFFu
#define CACHE_LINE_SIZE_BYTES 32U

static bool Is_In_Bank2(uint32_t address)
{
	return address >= FLASH_BANK2_BASE;
}

static uint32_t Get_Bank(uint32_t address)
{
	return Is_In_Bank2(address) ? FLASH_BANK_2 : FLASH_BANK_1;
}

static uint32_t Get_Sector_Index(uint32_t address)
{
	uint32_t bank_base = Is_In_Bank2(address) ? FLASH_BANK2_BASE : FLASH_BANK1_BASE;
	return (address - bank_base) / FLASH_SECTOR_SIZE_BYTES;
}

/* Flash is read through the D-cache: drop stale lines after every erase or write */
static void Invalidate_Data_Cache(uint32_t address, uint32_t size_bytes)
{
	if ((SCB->CCR & SCB_CCR_DC_Msk) == 0U)
		return;				/* Cache is off, no function */

	uint32_t rounded = (size_bytes + CACHE_LINE_SIZE_BYTES - 1U) & ~(CACHE_LINE_SIZE_BYTES - 1U);
	SCB_InvalidateDCache_by_Addr((uint32_t *)address, (int32_t)rounded);
}

static void Clear_Prev_FlashError(uint32_t bank)
{
    if (bank == FLASH_BANK_2)
        __HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_ALL_ERRORS_BANK2);
    else
        __HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_ALL_ERRORS_BANK1);
}

static const flash_region_t PROTECTED_REGIONS[] = PROTECTED_FLASH_REGIONS_INIT;
#define PROTECTED_REGION_COUNT (sizeof PROTECTED_REGIONS / sizeof PROTECTED_REGIONS[0])

/* Half-open ranges [base, base + size): no arithmetic to get wrong */
static bool Ranges_Overlap(uint32_t a_base, uint32_t a_size, uint32_t b_base, uint32_t b_size)
{
    return (a_base < b_base + b_size) && (b_base < a_base + a_size);
}

static bool Is_Range_Inside_Flash(uint32_t address, uint32_t size_bytes)
{
    uint32_t last_address = address + size_bytes - 1U;

    if (last_address < address)          /* wrapped past 0xFFFFFFFF */
        return false;
    return address >= FLASH_BANK1_BASE && last_address <= FLASH_END;
}

static bool Overlaps_Protected_Region(uint32_t address, uint32_t size_bytes)
{
    for (uint32_t i = 0U; i < PROTECTED_REGION_COUNT; i++)
    {
        if (Ranges_Overlap(address, size_bytes,
                           PROTECTED_REGIONS[i].base, PROTECTED_REGIONS[i].size_bytes))
            return true;
    }
    return false;
}

/* Single policy check for every erase and write: callers cannot bypass it */
static bool Is_Range_Allowed(uint32_t address, uint32_t size_bytes)
{
    return Is_Range_Inside_Flash(address, size_bytes)
        && !Overlaps_Protected_Region(address, size_bytes);
}


/* bank  = FLASH_BANK_1 or FLASH_BANK_2
 * first = sector number inside that bank (0-7) */
flash_status_t Erase_Flash(uint32_t address, uint32_t size_bytes)
{
	//Guard clauses: no size, outside flash or protected, crosses a bank
	if (size_bytes == 0U)
		return FLASH_STATUS_ERASE_FAILED;
	if (!Is_Range_Allowed(address, size_bytes))
		return FLASH_STATUS_REGION_REJECTED;

	uint32_t last_address = address + size_bytes - 1U;
	if (Get_Bank(address) != Get_Bank(last_address))
		return FLASH_STATUS_ERASE_FAILED;      /* Only erases 1 bank per call */

    uint32_t first_sector = Get_Sector_Index(address);
	uint32_t sector_count = Get_Sector_Index(last_address) - first_sector + 1U;
    uint32_t first_failed_sector = 0U;

    //Clear previous errors
    Clear_Prev_FlashError(Get_Bank(address));


	FLASH_EraseInitTypeDef erase = {
		.TypeErase    = FLASH_TYPEERASE_SECTORS,
		.Banks        = Get_Bank(address),
		.Sector       = first_sector,
		.NbSectors    = sector_count,
		.VoltageRange = FLASH_VOLTAGE_RANGE_3    //2.7 V to 3.6 V
	};

	HAL_FLASH_Unlock();
	HAL_StatusTypeDef result = HAL_FLASHEx_Erase(&erase, &first_failed_sector);
	HAL_FLASH_Lock();

	Invalidate_Data_Cache(address, size_bytes);
	return (result == HAL_OK) ? FLASH_STATUS_OK : FLASH_STATUS_ERASE_FAILED;
}

static bool Is_Flash_Word_Aligned(uint32_t address)
{
	return (address % FLASH_WORD_SIZE_BYTES) == 0U;
}

/* Always program whole flash words; Partly programmed gives ECC error */
static void Build_Padded_Flash_Word(uint32_t word[FLASH_WORD_COUNT], const uint8_t *source, uint32_t bytes_left)
{
	uint32_t count = (bytes_left < FLASH_WORD_SIZE_BYTES) ? bytes_left : FLASH_WORD_SIZE_BYTES;
	memset(word, FLASH_ERASED_BYTE, FLASH_WORD_SIZE_BYTES);
	memcpy(word, source, count);
}

flash_status_t Write_Flash(uint32_t address, const void *data, uint32_t size_bytes)
{
	const uint8_t *bytes = (const uint8_t *)data;
	flash_status_t status = FLASH_STATUS_OK;

	if(!Is_Flash_Word_Aligned(address))
		return FLASH_STATUS_WRITE_FAILED;

	HAL_FLASH_Unlock();

	for (uint32_t offset = 0U; offset < size_bytes && status == FLASH_STATUS_OK;
		 offset += FLASH_WORD_SIZE_BYTES)
	{
		uint32_t word[FLASH_WORD_COUNT];
		Build_Padded_Flash_Word(word, &bytes[offset], size_bytes - offset);
		if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, address + offset, (uint32_t)word) != HAL_OK)
			status = FLASH_STATUS_WRITE_FAILED;
	}

	HAL_FLASH_Lock();
	Invalidate_Data_Cache(address, size_bytes);
	return status;
}

static void Clear_Ecc_Error(uint32_t bank)
{
	if (bank == FLASH_BANK_2)
		__HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_DBECCERR_BANK2);
	else
		__HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_DBECCERR_BANK1);
}

static bool Has_Ecc_Error(uint32_t bank)
{
	return (bank == FLASH_BANK_2) ? __HAL_FLASH_GET_FLAG_BANK2(FLASH_FLAG_DBECCERR_BANK2)
	                              : __HAL_FLASH_GET_FLAG_BANK1(FLASH_FLAG_DBECCERR_BANK1);
}

/* A flash word whose write was cut by a power loss can hold data that ECC
 * (error-correcting code) cannot repair. Reading it raises a BusFault, and a
 * BusFault on every boot would brick the board. So: ignore the fault for
 * this short copy, then ask the flash controller whether the data was good. */

bool Read_Flash_Guarded(uint32_t address, void *destination, uint32_t size_bytes)
{
	const volatile uint32_t *source = (const volatile uint32_t *)address;
	uint32_t *words = (uint32_t *)destination;
	uint32_t bank = Get_Bank(address);
	uint32_t saved_faultmask = __get_FAULTMASK();
	uint32_t saved_ccr = SCB->CCR;

	Clear_Ecc_Error(bank);
	__set_FAULTMASK(1U);                             /* BFHFNMIGN works only at this priority */
	SCB->CCR = saved_ccr | SCB_CCR_BFHFNMIGN_Msk;
	__DSB();
	__ISB();

	for (uint32_t i = 0U; i < size_bytes / sizeof(uint32_t); i++)
		words[i] = source[i];
	__DSB();

	SCB->CCR = saved_ccr;
	__DSB();
	__ISB();
	__set_FAULTMASK(saved_faultmask);

	bool is_good = !Has_Ecc_Error(bank);
	Clear_Ecc_Error(bank);
	return is_good;
}
