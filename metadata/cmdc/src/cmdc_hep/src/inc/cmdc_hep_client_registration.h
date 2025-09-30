#ifndef _CMDC_HEP_CLIENT_REGISTRATION_H_
#define _CMDC_HEP_CLIENT_REGISTRATION_H_

#include "cmdc_hep_api.h"
#include <system_common.h>
#include <systemutil_thread.h>

typedef struct
{
    uint8_t                 *componentName;
    SYSTEMUTIL_HDL_Handle_t clientHandle;
}CMDC_HEP_RegisteredClient_t;

SYSTEM_STATUS CMDC_HEP_ClientHandleInit(void);
SYSTEM_STATUS CMDC_HEP_ClientHandleTerm(void);
SYSTEM_STATUS CMDC_HEP_ClientListCreate(void);
SYSTEM_STATUS CMDC_HEP_ClientListDestroy(void);
SYSTEM_STATUS CMDC_HEP_AddClient(uint8_t *component_name, CMDC_HEP_API_ClientHandle_t *clientHandle);
SYSTEM_STATUS CMDC_HEP_RemoveClient(CMDC_HEP_API_ClientHandle_t clientHdl);
bool CMDC_HEP_IsClientRegistered(CMDC_HEP_API_ClientHandle_t clientHdl);

#endif
