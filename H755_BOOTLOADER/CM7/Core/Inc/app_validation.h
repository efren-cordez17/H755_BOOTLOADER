/*
 * app_validation.h
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#ifndef INC_APP_VALIDATION_H_
#define INC_APP_VALIDATION_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
	APP_VALID = 0,
	APP_INVALID_MAGIC,
	APP_INVALID_RESET_HANDLER,
	APP_INVALID_SIZE,
	APP_INVALID_CRC,

} app_status_t;

app_status_t Validate_App(void);
bool Is_Inside_App_Region(uint32_t address);
const char *Get_App_Status_Text(app_status_t status);


#endif /* INC_APP_VALIDATION_H_ */
