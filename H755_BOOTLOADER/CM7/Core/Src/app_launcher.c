/*
 * app_launcher.c
 *
 *  Created on: Dec 1, 2026
 *      Author: REIINN Intern
 */

#include <stdbool.h>
#include <stddef.h>
#include "main.h"
#include "flash_layout.h"
#include "app_launcher.h"

#define NVIC_REGISTER_COUNT   8U /* 8 x 32 = 256 interrupt lines */
#define ALL_BITS_SET          0xFFFFFFFFUL


typedef struct{
	uint32_t base;
	uint32_t end;				/* first address after region */
} memory_region_t;


/* Regions an application stack may start in */
static const memory_region_t STACK_REGIONS[] = {
		{DTCM_BASE_ADDRESS, DTCM_END_ADDRESS},
		{AXI_SRAM_BASE_ADDRESS, AXI_SRAM_END_ADDRESS},
};



static uint32_t Read_Word(uint32_t address)
{
	return *(const volatile uint32_t *)address;
}


static bool Is_Stack_Pointer_Valid(uint32_t stack_pointer)
{
	for (size_t i = 0U; i < sizeof STACK_REGIONS / sizeof STACK_REGIONS[0]; i++)
	{
		/*Stack grows downwards, initial SP may equal region end*/
		if((stack_pointer > STACK_REGIONS[i].base) && (stack_pointer <= STACK_REGIONS[i].end))
			return true;
	}
	return false;
}


static void Release_Bootloader_Resources(void)
{
	HAL_UART_DeInit(&huart8);
	HAL_UART_DeInit(&huart3);   //SMCU Bootloader UART Log
	HAL_RCC_DeInit();           //Back to reset clock, app sets up own
    HAL_DeInit();               //Reset HAL peripherals

}


static void Silence_Interrupts(void)
{
    __disable_irq();
	SysTick->CTRL = 0;			//Sets PRIMASK
	SysTick->LOAD = 0;
	SysTick->VAL  = 0;
	SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;

	//Switch off and clear interrupt lines
	for (uint32_t i = 0U; i < NVIC_REGISTER_COUNT; i++)
	{
		NVIC->ICER[i] = ALL_BITS_SET;
		NVIC->ICPR[i] = ALL_BITS_SET;
	}

	__DSB();
	__ISB();
}


/*Assembly set stack and branch*/
static void __attribute__((noreturn)) Set_Stack_And_Branch(uint32_t stack_pointer, uint32_t entry_address)
{
	__asm volatile ("msr msp, %0 \n bx %1 \n" : : "r" (stack_pointer), "r" (entry_address) : "memory");
	__builtin_unreachable();
}


void Launch_App(void)
{
	//Read app stack pointer and reset handler
	uint32_t initial_sp    = Read_Word(APP_ADDRESS + VECTOR_TABLE_INITIAL_SP_OFFSET);
	uint32_t reset_handler = Read_Word(APP_ADDRESS + VECTOR_TABLE_RESET_HANDLER_OFFSET);

	if(!Is_Stack_Pointer_Valid(initial_sp))
		return;									/* EMPTY OR FOREIGN FLASH*/

	Release_Bootloader_Resources();
	Silence_Interrupts();

	if (SCB->CCR & SCB_CCR_DC_Msk)      /* clean only a cache that is on */
	    SCB_DisableDCache();
	if (SCB->CCR & SCB_CCR_IC_Msk)
	    SCB_DisableICache();
	HAL_MPU_Disable();


	SCB->VTOR = APP_ADDRESS;            /* safety net for images that don't set it */
	__DSB();
	__ISB();


	Set_Stack_And_Branch(initial_sp, reset_handler);
}


