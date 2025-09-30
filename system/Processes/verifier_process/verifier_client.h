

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
*  File Name           :  verifier_client.h
*  Author              :  Sivakumar Arumugam
*  Originated          :  02/05/2014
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
#ifndef _VERIFIERCLIENT_VERIFIER_H
#define _VERIFIERCLIENT_VERIFIER_H

#include "verifier_common.h"
#include "ipc_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "ipc_client.h"

#ifdef VERIFIER_AS_SEPARATE_PROCESS

/*************************************DEFINES******************************/
#define VERIFIER_SERVER_RESPONSE    0x01
#define VERIFIER_SERVER_EXIT           0x02

/*************************************ENUMS********************************/
#ifdef FEATURE_VGC_SESSION_SUPPORT
typedef enum _VERIFIER_CLIENT_TREAD_EVENT
{
    VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_INIT_COMPLETE = 0x01U,
    VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_ACTIVE_COMPLETE = 0x02U,
    VERIFIER_CLIENT_TREAD_EVENT_VG_STAGE_RUN_COMPLETE = 0x03U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_INIT = 0x04U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_NW_STATUS = 0x05U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY = 0x06U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY_COMPLETE = 0x07U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT = 0x08U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT_COMPLETE = 0x09U,
    VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_NEXUS_PARSER_BAND = 0x0AU
}VERIFIER_CLIENT_TREAD_EVENT;
#endif/*FEATURE_VGC_SESSION_SUPPORT*/
/*************************************STRUCTURES***************************/

typedef struct VERIFIER_INTERNAL_CLIENT_INFO_
{
    IPC_CLIENT_Listener    req_handler;
    IPC_ClientVersion       version;
    IPC_ConnectionHandle    conn_handle;
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
    
    VERIFIER_COMM_IPC_COMPONENT_ID  comp_id;
    
} VERIFIER_INTERNAL_CLIENT_INFO;

#ifdef FEATURE_VGC_SESSION_SUPPORT
typedef struct
{
    VERIFIER_CLIENT_TREAD_EVENT   event;
    ULONG data;
} VR_CLIENT_THREAD_HANDLE_MSG_Q;
#endif/*FEATURE_VGC_SESSION_SUPPORT*/

/*************************************APIS***************************/
#ifdef FEATURE_VGC_SESSION_SUPPORT
void Verifier_Client_PostMsgToThread ( VR_CLIENT_THREAD_HANDLE_MSG_Q *msg, int msgsize);

#ifdef ENABLE_LP64_SUPPORT
void Verifier_ClientCreateMessageQueue(void);
void *Verifier_ClientThreadHandler( void *arg );
SYSTEM_STATUS Verifier_Client_ThreadCreateForVGV(void);


#endif /* ENABLE_LP64_SUPPORT */

#endif/*FEATURE_VGC_SESSION_SUPPORT*/

#endif /* VERIFIER_AS_SEPARATE_PROCESS */


#endif/*_VERIFIERCLIENT_VERIFIER_H*/



