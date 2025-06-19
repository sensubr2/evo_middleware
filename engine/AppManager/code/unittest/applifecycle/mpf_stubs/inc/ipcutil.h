/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************/

#ifndef _IPC_UTIL_H_
#define _IPC_UTIL_H_

#include "system_common.h"
#include "ipc_common.h"
#include "systemutil_ctx.h"

#define MAX_IPC_NAME_LENGTH    32

/** Handle of IPC Server. */
typedef uint32_t IPCUTIL_SERVER_HANDLE;

/** Handle of IPC Server. */
typedef uint32_t IPCUTIL_CLIENT_HANDLE;

struct _IPC_CLIENT_INFO_;
struct _IPC_CONNECTED_CLIENT_;


typedef SYSTEM_STATUS (*IPCUTIL_RequestHandler)(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

typedef SYSTEM_STATUS (*IPCUTIL_EventListener) (uint32_t event_id, uint8_t *pl, uint32_t pl_sz);


typedef struct _IPC_CLIENT_INFO_
{
    uint8_t                 process_name[MAX_IPC_NAME_LENGTH];           /*!<@brief IPC Client Process Name. */
    uint8_t                 server_process_name[MAX_IPC_NAME_LENGTH];    /*!<@brief IPC Server Process Name. */
    uint8_t                 interface_name[MAX_IPC_NAME_LENGTH];         /*!<@brief IPC Server Interface Name. */
    IPC_ComponentVersion    version;                                      /*!<@brief Version of IPC Client. */
    IPCUTIL_RequestHandler  req_handler;                                   /*!<@brief Callback function to handle Server request [SYNC]. */
    IPCUTIL_EventListener   event_handle;                               /*!<@brief Callback function to handle Server event [ASYNC]. */
} IPC_CLIENT_INFO;

typedef struct _IPC_CONNECTED_CLIENT_
{
    void                    *client_handle;     /*!<@brief Connected client handle. */
    uint8_t                 interface_name[64]; /*!<@brief Connected interface Name. */
    IPC_ComponentVersion    version;            /*!<@brief Connected client's version. */
} IPC_CONNECTED_CLIENT;


IPCUTIL_CLIENT_HANDLE IPCClient_Create(IPC_CLIENT_INFO *ipc_client_info);

SYSTEM_STATUS IPCClient_SendSyncMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *msg);

SYSTEM_STATUS IPCClient_SendMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *msg);

SYSTEM_STATUS IPCClient_Term(IPCUTIL_CLIENT_HANDLE h);

#endif /* _IPC_UTIL_H_ */

