
/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 
\*****************************************************************************/


#ifndef _ATM_TEST_H
#define _ATM_TEST_H

#ifdef __cplusplus
extern "C" {
#endif


#include <stdint.h>
/* system include files */
#include "system_common.h"
#include "atm_internal.h"
#include "atmlib_mpl_ca_data.h"
#include "atm_internal.h"
#include "atmlib_mpl_disk_man.h"

SYSTEM_STATUS ATM_TEST_CallbackHandling(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);

SYSTEM_STATUS ATM_TEST_SendMessage(uint16_t msg_class,uint16_t type);

SYSTEM_STATUS ATM_TEST_RunLevelRequestTrigger(void);

void ATM_TEST_SetCurrentRunLevelState(ATM_RUN_LEVEL_REQUEST_STATE ATM_RunLevelState,ATM_RUN_LEVEL_REQUEST_STATE ATM_RunLevelRequestStateLast);

void ATM_TEST_SendClientsNotifications(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);

void ATM_TEST_ATMLib_CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);

void ATM_TEST_ATMLib_CallbackDiskState(ATMLIB_MPL_DISK_MAN_STATE disk_state);

void ATM_TEST_DPE_Manager_CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);

#ifdef __cplusplus
}
#endif
#endif      /* _ATM_TEST_H */


