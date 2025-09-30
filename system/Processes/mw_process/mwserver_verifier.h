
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
*  Task/Module Name    : mw process
*  File Name           :  mwserver_verifier.h
*  Author              :  Sivakumar Arumugam
*  Originated          :  01/23/2014
*
*  Description         :  Header file for the API functions related to
*                      :  MW IPC Server .
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _MWSERVER_VERIFIER_H
#define _MWSERVER_VERIFIER_H

#include "ipc_server.h"
#include "ipc_common.h"

#ifdef VERIFIER_AS_SEPARATE_PROCESS
/*************************************DEFINES**********************************/


/**************************************ENUMS**********************************/



/**************************************Structures**********************************/

typedef struct MWCONNECTED_CLIENT_THREAD_
{
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
} MW_CONNECTED_CLIENT_THREAD;


typedef struct _tag_MW_IPC_CONNECTED_CLIENT_
{
    IPC_ConnectionHandle                        conn_handle;     /*!<@brief Connected client handle. */
    uint8_t                                               interface_name[64]; /*!<@brief Connected interface Name. */
    IPC_ComponentVersion                      version;            /*!<@brief Connected client's version. */
    uint8_t                                              server_idx;
    uint8_t                                              client_idx;    
    uint8_t                                              intf_idx;        
    

    uint8_t                                               thread_count;
    MW_CONNECTED_CLIENT_THREAD      threads[MW_MAX_IPC_CLIENT_ENTITIES];
    
} MW_COMM_IPC_CONNECTED_CLIENT;


typedef struct _MW_COMM_INTERFACE_INFO_
{
    MW_COMM_IPC_COMPONENT_ID         mw_comp_id;
    uint8_t                 intf_name[MW_MAX_IPC_NAME_LENGTH];
    uint8_t                                                          client_count;
    MW_COMM_IPC_CONNECTED_CLIENT    client_list[MW_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED];
    
    IPC_SERVER_InterfaceListener interfacelistener;
    
/*
    IPCINTF_ClientHandle    client_handler;
    IPCUTIL_RequestHandler  req_handler;
    IPCUTIL_EventListener   event_listener; */
} MW_COMM_INTERFACE_INFO;

typedef struct  _MW_INTERFACE_NODE_
{
    MW_COMM_INTERFACE_INFO          mw_intf_info;
} MW_COMM_INTERFACE_NODE;


typedef struct _tag_MW_SERVER_INFO_HANDLE_
{
   IPC_SERVER_Address                  address;
   IPC_SERVER_Handle                    serverHandle;   
   
    
    uint8_t                                       intf_count;
    MW_COMM_INTERFACE_NODE      intf_list[MW_MAX_IPC_INTERFACE_SUPPORTED];

} MW_COMM_SERVER_INFO_HANDLE;

typedef struct MWIPC_Conn_Message_t
{
    IPC_MessageId       msgId;
    uint8_t                 *msg_buff;
    uint32_t                msg_length;
    SYSTEMUTIL_CTX_Context  context;
} MWIPC_Conn_Message;

#endif /* VERIFIER_AS_SEPARATE_PROCESS */

#endif /*_MWSERVER_VERIFIER_H*/

