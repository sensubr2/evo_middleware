/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : CORE
*  Task/Module Name     : RAL
*  File Name            : ref_client_registration.h
*  Author               : Logeshkumar D
*  Originated           : 07/02/2017
*
*  Description          : 
*
******************************************************************************/

#ifndef _REF_CLIENT_REGISTRATION_H_
#define _REF_CLIENT_REGISTRATION_H_

typedef struct
{
    uint8_t                         *componentName;
    SYSTEMUTIL_THR_Mutex_t          refMutex;
    SYSTEMUTIL_DLIST_List_t         requestList;
    SYSTEMUTIL_DLIST_List_t         delayedRequestList;
    SYSTEMUTIL_HDL_Handle_t         clientHandle;
    uint32_t                        userTag;
    SYSTEMALARM_ALARM_HANDLE        timerDelayedRequest;
}REF_RegisteredClient_t;

SYSTEM_STATUS REF_ClientHandleInit(void);
SYSTEM_STATUS REF_ClientHandleTerm(void);
SYSTEM_STATUS REF_ClientListCreate(void);
SYSTEM_STATUS REF_ClientListDestroy(void);
SYSTEM_STATUS REF_AddClient(uint8_t *component_name, REF_ClientRegister_Handle *clientHandle, uint32_t client_handle_shared);
SYSTEM_STATUS REF_RemoveClient(REF_ClientRegister_Handle clientHdl);
SYSTEM_STATUS REF_GetClient(REF_ClientRegister_Handle clientHdl, REF_RegisteredClient_t *registerClient);
bool REF_IsClientRegistered(REF_ClientRegister_Handle clientHdl);
uint8_t * REF_GetClientName(REF_ClientRegister_Handle clientHdl);

#endif /* _REF_CLIENT_REGISTRATION_H_ */

