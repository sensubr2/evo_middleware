/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    CASM
*  File Name           :    hepc_common.h
*  Author              :    Vasundhara Kamat
*  Originated          :    26 September 2013
*
*  Description         :     Implements the purchase functionality for HEP purchase type
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Sep 26 2013 15:39:58  $
*
******************************************************************************/
#ifndef HEPC_COMMON
#define HEPC_COMMON

/**************
*   Defines   *
**************/

#define HEP_MAX_SERVER_URL_LEN  (255)
#define COMPONENT_NAME          "CASM"
#define TICKS_PER_FOUR_SECONDS	(200)

/**************
*  Typedefs   *
**************/

typedef struct hepc_request_class
{
    CMDC_HEP_API_ClientHandle_t         client_handle;
    CMDC_HEP_API_RequestHandle_t        request_handle;
    CMDC_HEP_API_UserTag_t              user_tag;
    CMDC_HEP_API_ResponseListenerCb     callback;
}HEPC_REQUEST_CLASS;

typedef struct hepc_Response_Object
{
    CMDC_HEP_API_ObjectHandle_t    response_handle;
    CMDC_HEP_API_ObjectHandle_t    object_handle;
}HEPC_RESPONSE_OBJECT;

#ifdef PULL_EMM

typedef enum hepc_PullEmm_type
{
    HEPC_PULL_EMM_TYPE_INVALID = 0,
    HEPC_PULL_EMM_AFTER_PURCHASE,
    HEPC_PULL_EMM_FROM_APP
}HEPC_PULLEMM_TYPE;

/* Structure holding required purchase response data for PULL EMM support*/
typedef struct hepc_pullemm_data
{
    TAG                                         purchase_id_tag;
    TAG                                         pullEMM_timer;
    BOOLEAN                                     responseInUse;
    HEPC_PULLEMM_TYPE                           pullemm_type;

    union {
    CASM_PURCHASE_RESPONSE                      purchase_response;
    CASM_PULLEMM_RESPONSE                       pullemm_response;
    }response;

    union {
    CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER    response_pur_cb;
    CASM_API_PULLEMM_RESPONSE_LISTENER          pullemm_response_cb;
    }listener_callback;
}HEPC_PULLEMM_DATA;

#endif

/**************
* Prototypes  *
**************/

GCA_STATUS HepcInit(void);
GCA_STATUS HepcRegisterClient(void);
GCA_STATUS HepcSetServer_location(const UBYTE * hep_server_url);
GCA_STATUS HepcUpdateServer_location(void * payload);
void ActionHepcAuthorizationRequest(void *payload);
void ActionHepcAuthorizationResponse(void *payload);
void ActionHepcPurchaseRequest(void *payload);
void ActionHepcPurchaseResponse(void *payload);
void ActionHepcDestroyAuthorizationStatus(void *payload);
GCA_STATUS ValidateHepcResponseHandle(CA_HEPC_SESSION **session, CMDC_HEP_API_NotifyResponse_t *payload);
GCA_STATUS ConvertHEPCtoGCAError(SYSTEM_STATUS hepc_status);
GCA_STATUS CasmCreateSystemString(const UBYTE *string, UBYTE string_len, SYSTEMSTRING_Handle *handle);
GCA_STATUS CasmSystemStringGetBytes(SYSTEMSTRING_Handle handle, UBYTE *buffer, ULONG buffer_len, ULONG *actual_len);
ULONG CasmGetSystemStringByteLength(SYSTEMSTRING_Handle handle);
GCA_STATUS CaHepcSessionfree(CA_HEPC_SESSION *ca_hepc_session);
CASM_AUTHORIZATION_REPONSE_STATUS GetAuthorizationResponseStatus(GCA_STATUS gca_status);
void ActionHepcContentViewedRequest(void *payload);
void ActionHepcContentViewedResponse(void *payload);
#ifdef PULL_EMM
void HepcGetPurchaseResponse(CASM_PURCHASE_RESPONSE *response_data,CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER *callback,TAG *purchase_id_tag);
void HepcSetPullEMMdataInUse(BOOLEAN cacheInUse);
void HepcGetPullEmmResponse(CASM_PULLEMM_RESPONSE *response_data,CASM_API_PULLEMM_RESPONSE_LISTENER *callback);
ULONG HepcGetPullEmmOfferId(void);
HEPC_PULLEMM_TYPE HepcGetPullEmmType(void);
void HepcPullEmmReportErrorToApp(void);
void ActionHepcRequestPullEmm(void* payload);
void ActionHepcPullEMMTimerExpired(void* payload);

#endif

#endif /*HEPC_COMMON*/
