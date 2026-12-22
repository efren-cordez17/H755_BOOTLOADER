/*
 * app_backup.h
 *
 *  Created on: Dec 3, 2026
 *      Author: jefje
 */

#ifndef INC_APP_BACKUP_H_
#define INC_APP_BACKUP_H_
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
	BACKUP_OK = 1,
	BACKUP_NO_VALID_APP,	/*no valid image worth backup*/
	BACKUP_NOT_AVAILABLE,   /*no valid backup to restore*/
	BACKUP_ERASE_FAILED,
	BACKUP_COPY_FAILED,
	BACKUP_HEADER_FAILED,
	BACKUP_VERIFY_FAILED
} backup_status_t;

bool Is_Backup_Valid(void);
uint32_t Get_Backup_Version(void);
backup_status_t Backup_Current_App(void);		/*bank 1 app -> bank 2 S4-S5*/
backup_status_t Restore_App_Backup(void);		/*bank 2 S4-S5 -> bank 1 app*/

#endif /* INC_APP_BACKUP_H_ */
