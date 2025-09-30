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
*  File Name           :    hepc_purchase.h
*  Author              :    Vasundhara Kamat
*  Originated          :    26 September 2013
*
*  Description         :    Implements the purchase request response 
*                           functionality for HEP purchase type
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Sep 26 2013 15:39:58  $
*
******************************************************************************/

#ifndef HEPC_PURCHASE
#define HEPC_PURCHASE

/**************
*   Defines   *
**************/

#define MAX_PURCHASEID_LENGTH                 (255)
#define HEPC_PAYMENT_TYPE_INVALID             (0xFF)


/**************
*  Typedefs   *
**************/

typedef enum hepc_device_id_type
{
    HEPC_DEV_ID_TYPE_INVALID,
    HEPC_DEV_ID_TYPE_DEVICE_INFO,
    HEPC_DEV_ID_TYPE_HOUSEHOLD_ID,
    HEPC_DEV_ID_TYPE_MAX
}HEPC_DEVICE_ID_TYPE;

typedef struct hepc_purchase_request
{
    HEPC_DEVICE_ID_TYPE             dev_id_type;
    union
    {
        TAG                         household_id;
        PURCHASE_DEVICE_INFO        device_info;
    }dev_id;
    PURCHASE_OFFER_ID               offer_id;
    TAG                             product_name_tag;
    TAG                             product_price_tag;
    PURCHASE_PAYMENT_TYPE           payment_type;
}HEPC_PURCHASE_REQUEST;

typedef struct ca_hep_purchase_request_pl
{
    ULONG                                       req_id;
    HEPC_PURCHASE_REQUEST                       req_param;
    CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER    call_back;
}CA_HEP_PURCHASE_REQUEST_PL;

typedef struct hepc_purchase_metadata
{
    TAG asset_title;
}HEPC_PURCHASE_METADATA;

typedef struct hepc_viewed_request
{
    HEPC_DEVICE_ID_TYPE             dev_id_type;
    union
    {
        TAG                         household_id;
        PURCHASE_DEVICE_INFO        device_info;
    }dev_id;
    union
    {
        PURCHASE_OFFER_ID               offer_id;
        PURCHASE_ID                     purchase_id;
    }content;
    HEPC_PURCHASE_METADATA          purchase_metadata;
}HEPC_VIEWED_REQUEST;

typedef struct ca_hep_contet_viewed_request_pl
{
    ULONG                                       req_id;
    HEPC_VIEWED_REQUEST                         req_param;
    CASM_API_VIEWED_REPORT_RESPONSE_LISTENER    call_back;
}CA_HEP_CONTENT_VIEWED_REQUEST_PL;

/**************
* Prototypes  *
**************/

GCA_STATUS HepcPurchaseRequest(HEPC_REQUEST_CLASS *this_request, HEPC_PURCHASE_REQUEST *req_param);
void CAHepcPurchaseResponseCb(CMDC_HEP_API_NotifyResponse_t *response);
void CAHepcViewReportResponseCb(CMDC_HEP_API_NotifyResponse_t *response);

void HepcRetrievePurchaseStatus(HEPC_RESPONSE_OBJECT *current_response,
                                CASM_PURCHASE_RESPONSE *response_data,
                                HANDLE *purchaseID_tag);

GCA_STATUS HepcViewedEventRequest(HEPC_REQUEST_CLASS *this_request, HEPC_VIEWED_REQUEST *req_param);

void HepcViewedEventResponse(HEPC_RESPONSE_OBJECT *current_response,
                                CASM_VIEW_REPORT_RESPONSE *response_data);

#endif /* HEPC_PURCHASE */

