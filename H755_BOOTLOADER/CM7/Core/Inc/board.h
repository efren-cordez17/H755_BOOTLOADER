/*
 * board.h
 *
 *  Created on: Dec 1, 2026
 *      Author: REIINN Intern
 */

#ifndef INC_BOARD_H_
#define INC_BOARD_H_
#include "main.h"

#define STATUS_LED_PORT   GPIOC
#define STATUS_LED_PIN    GPIO_PIN_13 //LED SMCU
#define BLINK_FAST_MS     100U        //waiting nothing to run
#define BLINK_SLOW_MS     500U		  //update failed

static inline void Toggle_Status_Led(void)
{
	HAL_GPIO_TogglePin(STATUS_LED_PIN, STATUS_LED_PORT);
}
#endif /* INC_BOARD_H_ */
