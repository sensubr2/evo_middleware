/*
Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef PAN_CMD_REBOOT_FactoryReset_H
#define PAN_CMD_REBOOT_FactoryReset_H

#include <stdint.h>
#include <stdbool.h>
#include "panmw.h"

/* Format disk Flag */
#define PAN_CMD_RESET_FLAG_DISK_FORMAT 		( 0x1U ) 

/* Factory reset flags local - only the local storage, remote - reset also remote storage setting */
#define PAN_CMD_RESET_FLAG_LOCAL_SETTINGS 	( 0x2U )
#define PAN_CMD_RESET_FLAG_REMOTE_SETTINGS 	( 0x4U )

typedef struct PAN_CMD_ResetOptions_Tag{
	uint32_t flags;
} PAN_CMD_ResetOptions;

typedef PANMW_STAT (*PAN_CMD_Reboot)(void);
typedef PANMW_STAT (*PAN_CMD_Reset)(const PAN_CMD_ResetOptions* resetOptions);

void PAN_CMD_UnRegisterRebootFunc(void);

void PAN_CMD_RegisterResetFunc(PAN_CMD_Reset resetFunc);
void PAN_CMD_UnRegisterResetFunc(void);

#endif /* ifndef PAN_CMD_REBOOT_FactoryReset_H */
