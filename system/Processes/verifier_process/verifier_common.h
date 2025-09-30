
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
#ifndef _VERIFIER_COMMON_H
#define _VERIFIER_COMMON_H

#include "ipc_common.h"

/*MAX_IPC_NAME_LENGTH from ipcutil.h is 32 and so using the same*/
#ifdef ENABLE_LP64_SUPPORT
#define VERIFIER_MAX_IPC_NAME_LENGTH    32
#else
#define VERIFIER_MAX_IPC_NAME_LENGTH    60
#endif /*ENABLE_LP64_SUPPORT*/

#define  MAX_IPC_NAME_LENGTH VERIFIER_MAX_IPC_NAME_LENGTH
#define VERIFIER_MAX_IPC_CLIENT_CONNECTIONS 50 

#define VERIFIER_MAX_IPC_CLIENT_ENTITIES  50

/*MAX_IPC_NAME_LENGTH from ipcutil.h is 32 and so using the same*/
#ifdef ENABLE_LP64_SUPPORT
#define VERIFIER_MAX_COMP_NAME_LENGTH     32
#else
#define VERIFIER_MAX_COMP_NAME_LENGTH     60
#endif /*ENABLE_LP64_SUPPORT*/

#define VERIFIER_CLIENT_REQUEST    0x01
#define VERIFIER_CLIENT_EXIT           0x02


#define VERIFIER_MAX_IPC_SERVER_SUPPORTED                    2
#define VERIFIER_MAX_IPC_INTERFACE_SUPPORTED                 50 
#define VERIFIER_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED      15
#define VERIFIER_MAX_IPC_CLIENTS                             (VERIFIER_MAX_IPC_SERVER_SUPPORTED * \
                                                    VERIFIER_MAX_IPC_INTERFACE_SUPPORTED * \
                                                    VERIFIER_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED)


typedef enum _tag_IPC_Verifier_PROCESS_COMM
{
   VERIFIER_PROC_EVENT_INIT_SUCCESS,
   VERIFIER_PROC_EVENT_RUN_SUCCESS   
}IPC_VERIFIER_STARTUP_PROC_COMM;

/*Please make sure the enum variables has same value in the server and client*/
typedef enum _tag_IPC_PROC_EVENT_
{
    IPC_PROC_EVENT_INIT        = 0x00000001,
    IPC_PROC_EVENT_RUN         = 0x00000002,
    IPC_PROC_EVENT_STOP        = 0x00000003    
    
}IPC_PROC_EVENT;    

/*Please make sure the enum variables has same value in the server and client*/
#ifdef FEATURE_VGC_SESSION_SUPPORT
typedef enum _VR_CONTROL_SERVER_IPC_EVENT
{
    VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT        = 0x00000010,
    VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT_COMPLETE    = 0x00000020,
    VR_CONTROL_SERVER_IPC_EVENT_NW_STATUS = 0x00000040,
    VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY = 0x00000050,
    VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY_COMPLETE = 0x00000060,
    VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT = 0x00000070,
    VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT_COMPLETE = 0x00000080,
    VR_CONTROL_SERVER_IPC_EVENT_VGV_NEXUS_PARSER_BAND = 0x00000090,
    VR_CONTROL_SERVER_IPC_EVENT_DEVICE_MODEL_IDENTIFIER = 0x000000A0
}VR_CONTROL_SERVER_IPC_EVENT;
#endif/*FEATURE_VGC_SESSION_SUPPORT*/

typedef enum _tag_Verifier_COMM_IPC_COMPONENT_ID
{
    /*Can add MW_COMPONENT_ID 's here in furture*/
    VERIFIER_CASM_T002_COMPONENT =0x1,
    VERIFIER_CASM_T008_COMPONENT,
    VERIFIER_CASM_T009_COMPONENT,
    VERIFIER_CASM_T044_COMPONENT,
    VERIFIER_CASM_T060_COMPONENT,
    VERIFIER_MDI_XT058_COMPONENT,
    VERIFIER_RECTL_COMPONENT,
    VERIFIER_IENGINE_T309_COMPONENT,
    VERIFIER_OFS_COMPONENT,
    VERIFIER_AMS_COMPONENT,
#ifdef FEATURE_MASTER_SLAVE
    VERIFIER_DRV_T582_COMPONENT,
#endif
    VERIFIER_STARTUP_COMPONENT
}VERIFIER_COMM_IPC_COMPONENT_ID;


typedef struct VERIFIER_IPC_Conn_Message_t
{
    IPC_MessageId msgId;
    uint8_t                 *msg_buff;
    uint32_t                msg_length;
    SYSTEMUTIL_CTX_Context  context;
} VERIFIER_IPC_Conn_Message;
                                                    

#endif /*_VERIFIER_COMMON_H*/
