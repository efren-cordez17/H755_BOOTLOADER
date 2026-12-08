/*
 * board.h
 *
 *  Created on: Dec 1, 2026
 *      Author: REIINN Intern
 */

#ifndef INC_BOARD_H_
#define INC_BOARD_H_
#include "main.h"

#define STATUS_LED_PORT   M7_STAT_GPIO_Port
#define STATUS_LED_PIN    M7_STAT_Pin
#define BLINK_FAST_MS     50U         //waiting nothing to run
#define BLINK_SLOW_MS     200U		  //update failed

static inline void Toggle_Status_Led(void)
{
	HAL_GPIO_TogglePin(STATUS_LED_PORT, STATUS_LED_PIN);
}
#endif /* INC_BOARD_H_ */
