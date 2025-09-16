/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "msm_ipc.h"
#include "ipc_server.h"  /* required for IPC_ConnectionHandle */

#ifndef MSM_IPC_INT_H_
#define MSM_IPC_INT_H_

#define MAX_PLAY_CONTEXTS			     	(2)
#define MAX_RECORD_CONTEXTS					(4)
#define MSMIPCSER_INVALID_MSG_HANDLE		(0x00000000U)
#define MSMIPCSER_BASE_HANDLE	     		(0x40000000U)

#define MAX_MSG_CONTEXTS		((MAX_RECORD_CONTEXTS + MAX_PLAY_CONTEXTS) * 2)

typedef uint32_t	MSMIPCSER_MSG_HANDLE;

typedef struct  
{
	MSMIPCSER_MSG_HANDLE		msgHandle;
	MSM_MessageTag			acceptedMessageTag;
	uint8_t				   *pPayload;
}MSMIPCSER_MSG_CONTEXT;

typedef struct _MSM_DISPATCHER_MSG_CONN_CREATED
{
    IPC_ConnectionHandle	ipcConnectionHandle;
} MSM_DISPATCHER_MSG_CONN_CREATED;

typedef struct _MSM_IPC_MSG
{
    IPC_ConnectionHandle	 ipcConnectionHandle;
    IPC_MessageId		 ipcMsgId;
    uint16_t			 messageLen;
    uint8_t			*pMessage;
} MSM_IPC_MSG;


void* getMsIpcSem(void);
void* getImportIpcSem(void);
void* getGloabalSem(void);
/* Record contexts are needed in order to support the callbacks from the msm_rasp */
void MsmIpcCheckMaxIpcThreadClients(void);

SYSTEM_STATUS msm_ipc_module_init(unsigned long	MSMDispatcherTaskHandle);

SYSTEM_STATUS MsmIpcAllocMsgContextByMsgHandle(MSMIPCSER_MSG_HANDLE	  msgHandle,MSMIPCSER_MSG_CONTEXT   **ppMsgContext);
SYSTEM_STATUS MsmHandleIpcMsg(const  MSM_IPC_MSG	 *pIpcMsg);
SYSTEM_STATUS MSM_IPC_startIPCServer(void);
SYSTEM_STATUS MSM_IPC_shutdownIPCServer(void);
SYSTEM_STATUS MSMhandleConCreatedMsg(const     MSM_DISPATCHER_MSG_CONN_CREATED *pConnCreatedMsg);
MSMIPCSER_MSG_HANDLE getmsmNextMsgHandle(void);
SYSTEM_STATUS handleMsmRangeMsg(
						const  MSM_IPC_MSG	 *pIpcMsg);
IPC_ConnectionHandle getMsmIpcConnectionHandle(void);
#endif
