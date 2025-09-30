/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE/common
*  File Name           :  rf4ceapp_utils.h
*  Author              :  apradiph
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef _RF4CEAPP_UTILS_H_
#define _RF4CEAPP_UTILS_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "systemalarm.h"

#define RF4CEAPP_ALARM_HANDLE_ILLEGAL  (0xFFFFFFFFU)
#define RF4CEAPP_TIMER_DELAY           (5000) /* 5 secs */
#define RF4CEAPP_WAKEUP_TIMER_DELAY    (2000) /* 2 secs */

RF4CEAPP_STATUS RF4CEAPPUtil_GetOtaFilename(char *absolutePath, char *filePath);

uint32_t Rf4ceAppSetTimer(uint32_t delay,
                          uint32_t user_data,
                          SYSTEMALARM_Callback callback);

void Rf4ceAppCancelTimer(uint32_t alarm_handle);

void* RF4CEAPP_Allocate(size_t size);
void RF4CEAPP_Free(void *ptr);
#ifdef __cplusplus
}
#endif

#endif /*_RF4CEAPP_UTILS_H_*/
