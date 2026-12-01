/*
 * debug_log.c
 *
 *  Created on: Dec 1, 2026
 *      Author: REIINN Intern
 */
#include <string.h>
#include "usart.h"
#include "debug_log.h"

#define LOG_TIMEOUT_MS 100U

static void Send_Uart_Text(const char *text)
{
	HAL_UART_Transmit(&huart3, (uint8_t *)text, (uint16_t)strlen(text), LOG_TIMEOUT_MS);
}

void Write_Log_Line(const char *message)
{
	Send_Uart_Text(message);
	Send_Uart_Text("\r\n");
}

