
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

#ifndef _MWCLIENT_VERIFIER_H
#define _MWCLIENT_VERIFIER_H
#include "ipc_client.h"


#ifdef VERIFIER_AS_SEPARATE_PROCESS

/*************************************DEFINES******************************/
#define MW_SERVER_RESPONSE    0x01
#define MW_SERVER_EXIT           0x02

/*************************************ENUMS********************************/


/*************************************STRUCTURES***************************/

typedef struct MW_INTERNAL_CLIENT_INFO_
{
    IPC_CLIENT_Listener    req_handler;
    IPC_ClientVersion       version;
    IPC_ConnectionHandle    conn_handle;
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
    
    MW_COMM_IPC_COMPONENT_ID  comp_id;
    
} MW_INTERNAL_CLIENT_INFO;

#ifdef FEATURE_VGC_SESSION_SUPPORT
/*Please make sure the enum variables has same value in the server and client*/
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


void APIMW_VerifierControlServerClientCreate(void);

SYSTEM_STATUS APIMW_SendVGVInitRequestToVerifierProcess(void);

void MWClient_NotifyShutDownComplete(void);
void MWClient_NotifyStandByComplete(void);
STATUS MWClient_GetDeviceModelIdentifier(uint32_t *model_id );

SYSTEM_STATUS APIMW_SendVGVStandbyRequestToVerifierProcess(ULONG stage);
SYSTEM_STATUS APIMW_SendVGVShutDownRequestToVerifierProcess();

#ifdef NSK2_NEXUS /*This code will be removed once VGV approach to pass parser band is finalized*/
SYSTEM_STATUS APIMW_SendVGVNexusParserBandHandleToVerifierProcess(ULONG nexus_parser_band);
#endif

#endif /*FEATURE_VGC_SESSION_SUPPORT*/
#endif /* VERIFIER_AS_SEPARATE_PROCESS */

/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
SYSTEM_STATUS APIMW_SendVGVStandByRequestToVerifierProcess(ULONG stage);
SYSTEM_STATUS APIMW_SendNWStatusToVerifierControlServer(SHORT nw_status);
#endif

#endif/*_MWCLIENT_VERIFIER_H*/


