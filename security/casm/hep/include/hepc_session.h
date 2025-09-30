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
*  File Name           :    hepc_session.h
*  Author              :    Vasundhara Kamat
*  Originated          :    26 September 2013
*
*  Description         :     Implements the session related functionality for HEP purchase 
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Sep 26 2013 15:39:58  $
*
******************************************************************************/

#ifndef HEPC_SESSION_H
#define HEPC_SESSION_H

/**************
*   Defines   *
**************/
#ifndef CA_HEPC_MAX_NUM_REQUESTS
#define CA_HEPC_MAX_NUM_REQUESTS           (10)
#endif

#define CA_HEPC_INVALID_HANDLE             (0xFFFFFFFFU)

/**************
*  Typedefs   *
**************/

/* CA request types */
typedef enum ca_hepc_request_type
{
    CA_HEPC_REQUEST_TYPE_INVALID,
    CA_HEPC_REQUEST_TYPE_AUTHORIZATION,
    CA_HEPC_REQUEST_TYPE_PURCHASE,
    CA_HEPC_REQUEST_TYPE_VIEWED,
    CA_HEPC_REQUEST_TYPE_LAST
}CA_HEPC_REQUEST_TYPE;

typedef struct ca_request_callback
{
    union
    {
        CASM_API_AUTHORIZATION_RESPONSE_LISTENER     auth_cb;
        CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER     pur_cb;
        CASM_API_VIEWED_REPORT_RESPONSE_LISTENER     viewed_cb;
    }cb;
}CA_REQUEST_CALLBACK;

typedef struct ca_hepc_session
{ 
    BOOLEAN                         in_use;
    CA_HEPC_REQUEST_TYPE            request_type;
    ULONG                           request_id;
    CMDC_HEP_API_RequestHandle_t    request_handle;
    CMDC_HEP_API_ObjectHandle_t     response_handle;
    ULONG                           status; /* For future use */
    CA_REQUEST_CALLBACK             callback;
}CA_HEPC_SESSION;

/**************
* Prototypes  *
**************/

void InitCaHepcSession(void);
GCA_STATUS RequestCaHepcSessionObj(CA_HEPC_SESSION **session_obj, CA_HEPC_REQUEST_TYPE request_type);
GCA_STATUS GetCaHepcSessionObjByReqId(ULONG req_id, CA_HEPC_SESSION **session_obj);
void ReleaseCaHepcSessionObj(CA_HEPC_SESSION *session_obj);
GCA_STATUS ReleaseCaHepcSessionObjByReqId(ULONG req_id);


#endif /*HEPC_SESSION_H*/

