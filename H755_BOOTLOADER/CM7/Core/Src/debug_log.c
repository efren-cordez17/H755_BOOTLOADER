/*
 * debug_log.c
 *
 *  Created on: Dec 1, 2026
 *      Author: REIINN Intern
 */
#include <string.h>
#include "main.h"
#include "debug_log.h"

#define LOG_TIMEOUT_MS 200U

static void Send_Uart_Text(const char *text)
{
	HAL_UART_Transmit(&huart8, (uint8_t *)text, (uint16_t)strlen(text), LOG_TIMEOUT_MS);
	HAL_UART_Transmit(&huart3, (uint8_t *)text, (uint16_t)strlen(text), LOG_TIMEOUT_MS);
}

void Write_Log_Line(const char *message)
{
	Send_Uart_Text(message);
	HAL_UART_Transmit(&huart3, (uint8_t *)"^^", 2, 50);
	//Send_Uart_Text("^^");
}

