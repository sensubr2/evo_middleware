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
*  File Name           :    hepc_authorize.h
*  Author              :    Vasundhara Kamat
*  Originated          :    26 September 2013
*
*  Description         :     Implements the authorization request response 
*                         functionality for HEP purchase type
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Sep 26 2013 15:39:58  $
*
******************************************************************************/

#ifndef HEPC_AUTHORIZE
#define HEPC_AUTHORIZE

/**************
*   Defines   *
**************/

#define MAX_AUTH_ID                 (40)
/* Max offer ID size can be 10 digits(for ULONG) + 1 for null terminator */
#define HEP_OFFER_ID_MAX_SIZE       (11)
/* Max device ID size can be 10 digits(for ULONG) + 1 for null terminator */
#define HEP_DEVICE_ID_MAX_SIZE      (11)
#define HEP_MAX_DEV_INFO_PARAMS     (2)
/* Max offer ID size can be 10 digits(for ULONG) + 1 for null terminator */
#define HEP_PAYMENT_TYPE_MAX_SIZE   (11)

/**************
*  Typedefs   *
**************/

typedef enum hepc_id_type
{
    HEPC_ID_TYPE_INVALID,
    HEPC_ID_TYPE_OFFERID,
    HEPC_ID_TYPE_ASSETID,
    HEPC_ID_TYPE_MAX
}HEPC_ID_TYPE;

typedef struct hepc_authorization_request
{
    HEPC_ID_TYPE                id_type;
    ULONG                       num_of_ids;
    PURCHASE_DEVICE_INFO        device_info;
    union
    {
        PURCHASE_OFFER_ID       offerid_list[MAX_AUTH_ID];
        PURCHASE_ASSET_ID       assetid_list[MAX_AUTH_ID];
    }id;
}HEPC_AUTHORIZATION_REQUEST;

typedef struct ca_hep_authorization_request_pl
{
    ULONG                                       req_id;
    HEPC_AUTHORIZATION_REQUEST                  req_param;
    CASM_API_AUTHORIZATION_RESPONSE_LISTENER    call_back;
}CA_HEP_AUTHORIZATION_REQUEST_PL;

typedef GCA_STATUS (*AUTHORIZATION_REQUESTOR_CHAIN)(HEPC_REQUEST_CLASS *this_request);
typedef void (*AUTHORIZATION_RESPONSE_CHAIN)(CASM_AUTHORIZE_STATUS_DATA *auth_status, HEPC_RESPONSE_OBJECT *currentResponse);

/**************
* Prototypes  *
**************/

GCA_STATUS HepcCheckAuthorizationRequest(HEPC_REQUEST_CLASS *this_request, HEPC_AUTHORIZATION_REQUEST *req_param);
ULONG HepcGetAuthorizationResponseCount(HEPC_RESPONSE_OBJECT *current_response);
GCA_STATUS HepcGetAuthorizationResponse(HEPC_RESPONSE_OBJECT *current_response, ULONG *num_results,
                                        CASM_PURCHASE_AUTHORIZE_STATUS_PARAM *param);
void CAHepcAuthorizationResponseCb(CMDC_HEP_API_NotifyResponse_t *response);

#endif /* HEPC_AUTHORIZE */

