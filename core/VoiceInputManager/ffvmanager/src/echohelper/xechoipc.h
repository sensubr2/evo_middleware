/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef _XECHO_IPC_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"


#define _XECHO_IPC_H_

/* start the enum value from 0x100 as 0-0x100 is to be used by Audio helper */
typedef enum _XECHO_CLIENT_TO_SERVER_IPC_EVENT
{
    XECHO_CTS_IPC_INIT_ECHO_HELPER           = 0x00000100,
    XECHO_CTS_IPC_START_REF_AUDIO_CAPTURE    = 0x00000101,
    XECHO_CTS_IPC_STOP_REF_AUDIO_CAPTURE     = 0x00000102,
}XECHO_CLIENT_TO_SERVER_IPC_EVENT;

int XECHO_ClientInit(void);
int XECHO_ClientStartCapture(void);
int XECHO_ClientStopCapture(void);
SYSTEM_STATUS XECHO_ServerReceiveClientRequest(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
SYSTEM_STATUS XECHO_ClientReceiveServerEvent(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz);

#endif /*_XECHO_IPC_H_*/

