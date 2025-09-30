#ifndef _CMDC_CLIENT_REGISTRATION_H_
#define _CMDC_CLIENT_REGISTRATION_H_

#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include <system_common.h>
#include <systemutil_thread.h>
#include <systemalarm.h>

typedef struct
{
    uint8_t                         *componentName;
    SYSTEMUTIL_THR_Mutex_t          cmdcMutex;
    SYSTEMUTIL_DLIST_List_t         requestList;
    SYSTEMUTIL_DLIST_List_t         delayedRequestList;
    SYSTEMUTIL_HDL_Handle_t         clientHandle;
    uint32_t                        userTag;
    CMDC_API_AvailabilityChangeCb   availabilityStatusNotifyCb;
    SYSTEMALARM_ALARM_HANDLE        timerDelayedRequest;
    uint32_t                        minRandomPeriod;
    uint32_t                        maxRandomPeriod;
}CMDC_RegisteredClient_t;

SYSTEM_STATUS Cmdc_ClientHandleInit(void);
SYSTEM_STATUS Cmdc_ClientHandleTerm(void);
SYSTEM_STATUS Cmdc_ClientListCreate(void);
SYSTEM_STATUS Cmdc_ClientListDestroy(void);
SYSTEM_STATUS Cmdc_AddClient(uint8_t *component_name, CMDC_ClientRegister_Handle *clientHandle, uint32_t client_handle_shared);
SYSTEM_STATUS Cmdc_RemoveClient(CMDC_ClientRegister_Handle clientHdl);
SYSTEM_STATUS Cmdc_GetClient(CMDC_ClientRegister_Handle clientHdl, CMDC_RegisteredClient_t *registerClient);
#if 0
SYSTEM_STATUS Cmdc_SetClient(CMDC_ClientRegister_Handle clientHdl, CMDC_RegisteredClient_t *registerClient);
#endif
bool Cmdc_IsClientRegistered(CMDC_ClientRegister_Handle clientHdl);
SYSTEM_STATUS CMDC_Notify_Clients(CMDC_API_AvailabilityStatus_t availableStatus);
SYSTEM_STATUS Cmdc_UpdateAvailabilityCallback(CMDC_ClientRegister_Handle clientHdl, CMDC_API_AvailabilityChangeCb availStatusNotifyCb, uint32_t userTag);
#if CMDC_REQ_RESP_DBG

uint8_t * Cmdc_GetClientName(CMDC_ClientRegister_Handle clientHdl);

#endif

#endif
