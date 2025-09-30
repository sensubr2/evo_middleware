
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
*****************************************************************************
*
*  Project Name        :  MPF
*  Task/Module Name    :  Verifierprocess
*  File Name           :  verifierproc.h
*  Author              :  Sivakumar Arumugam
*  Originated          :  01/09/2014
*
*  Description         :  Header file for the API functions related to
*                      :  Verifier IPC Server and Verifier IPC Client.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _VERIFIER_PROC_IPC_H_
#define _VERIFIER_PROC_IPC_H_

#include "ipc_client.h"
#include "ipc_server.h"
#include "verifier_common.h"


/***********************Defines********************/


/**************************************ENUMS**********************************/






/**************************************Structures**********************************/

typedef struct VERIFIER_CONNECTED_CLIENT_THREAD_
{
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
} VERIFIER_CONNECTED_CLIENT_THREAD;


typedef struct _tag_VERIFIER_IPC_CONNECTED_CLIENT_
{
    IPC_ConnectionHandle                        conn_handle;     /*!<@brief Connected client handle. */
    uint8_t                                               interface_name[64]; /*!<@brief Connected interface Name. */
    IPC_ComponentVersion                      version;            /*!<@brief Connected client's version. */
    uint8_t                                              server_idx;
    uint8_t                                              client_idx;    
    uint8_t                                              intf_idx;        

    uint8_t                                               thread_count;
    VERIFIER_CONNECTED_CLIENT_THREAD      threads[VERIFIER_MAX_IPC_CLIENT_ENTITIES];
    
} VERIFIER_COMM_IPC_CONNECTED_CLIENT;


typedef struct _VERIFIER_COMM_INTERFACE_INFO_
{
    VERIFIER_COMM_IPC_COMPONENT_ID          verifier_comp_id;
    uint8_t                                                          intf_name[VERIFIER_MAX_IPC_NAME_LENGTH];
    uint8_t                                                          client_count;
    VERIFIER_COMM_IPC_CONNECTED_CLIENT    client_list[VERIFIER_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED];
    
    IPC_SERVER_InterfaceListener interfacelistener;
/*
    IPCINTF_ClientHandle    client_handler;
    IPCUTIL_RequestHandler  req_handler;
    IPCUTIL_EventListener   event_listener; */
} VERIFIER_COMM_INTERFACE_INFO;

typedef struct  _VERIFIER_INTERFACE_NODE_
{
    VERIFIER_COMM_INTERFACE_INFO          verifier_intf_info;
} VERIFIER_COMM_INTERFACE_NODE;


typedef struct _tag_VERIFIER_SERVER_INFO_HANDLE_
{
   IPC_SERVER_Address                address;
   IPC_SERVER_Handle                 serverHandle;      
   uint8_t                           intf_count;
   VERIFIER_COMM_INTERFACE_NODE      *intf_list;

} VERIFIER_COMM_SERVER_INFO_HANDLE;


/**************************************APIS**********************************/
#ifdef FEATURE_VGC_SESSION_SUPPORT
SYSTEM_STATUS VerifierIPC_CreateVerifierControlServer(void);

SYSTEM_STATUS Verifier_Server_IPCSendVGInitComplete(void);

int32_t Verifier_Server_GetDeviceModelIdentifier(uint32_t *p_model_id);


#ifdef ENABLE_LP64_SUPPORT
SYSTEM_STATUS Verifier_Server_IPCSendVGStandByComplete(void);
SYSTEM_STATUS Verifier_Server_IPCSendVGTermComplete(void);

#endif /* ENABLE_LP64_SUPPORT */
#endif /*FEATURE_VGC_SESSION_SUPPORT*/
#endif /*_VERIFIER_PROC_IPC_H_*/
