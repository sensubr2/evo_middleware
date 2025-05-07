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
#ifndef _FFV_IPC_H_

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


#define _FFV_IPC_H_

SYSTEM_STATUS FFVIPCClient_Init(void);
SYSTEM_STATUS FFVIPCServer_Init(void);
SYSTEM_STATUS FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE msg_type, IPCUtil_Message *msg);
SYSTEM_STATUS FFVIPCServer_SendMsgToClient(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type);

#endif /*_FFV_IPC_H_*/

