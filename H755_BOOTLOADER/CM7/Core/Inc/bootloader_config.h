/*
 * bootloader_config.h
 *
 *  Created on: Dec 3, 2026
 *      Author: jefje
 */

#ifndef INC_BOOTLOADER_CONFIG_H_
#define INC_BOOTLOADER_CONFIG_H_

#define ENABLE_ROLLBACK 1 /* 1 = backup before updating, restore on failure; 0 = Part 5 behavior */
#define MAX_INSTALL_ATTEMPTS  3U  /* a power cut may interrupt an install this many times */
#define MAX_TRIAL_BOOTS       3U  /* launches a new app gets to confirm itself before rollback */

#endif /* INC_BOOTLOADER_CONFIG_H_ */
