/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    : SP HEP
*  File Name           : vwss_sp_hep_req.c
*  Author              : Pravallika Choudhary T
*  Originated          : 20-JAN-2014
*
*  Description         : This file provides the interfaces to frame json
*                        response for HEP requests
*
******************************************************************************/

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* CMCF Includes */
#include "diag_log.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"

/*NVRAM Includes*/
#include "psclite_nvram.h"
#include "storage_api.h"

/* VWS includes */
#include "vws_json.h"

/* Inter module includes */
#include "sqlite3.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "client_cfg.h"
#include "purchase.h"
#include "content_util.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vwss_sp_hep.h"
#include "vwss_common.h"
#include "vwss_api_types.h"
#include "vwss_sp_hep.h"

/*******************************************************************************/

/*RESPONSE BODY :
                {
                    "makePurchaseTransactionResponse": {
                     "status": 0 or any error code
                     }
                }*/
void SP_JSON_HEP_PurchaseTransaction (SYSTEM_STATUS json_status,
                                               VWS_JSON_Context_t* json_resp,
                                               UBYTE* err_msg)
{
    JSON_RESPONSE_CB json_cb = {0};

    json_cb.json_response = json_resp;
    json_cb.count = 0;

    VWS_JSON_StartObject(json_cb.json_response);/*start object*/
    VWS_JSON_AddItem(json_cb.json_response, JSON_FIELD_PURCHASE_TRANSACTION_RESPONSE);

    VWS_JSON_StartObject(json_cb.json_response);/*start object for makePurchaseTransactionResponse*/

    VWS_Format_Uint32_Property_To_JSON(json_cb.json_response, JSON_FIELD_STATUS, json_status);

    VWS_JSON_EndObject(json_cb.json_response);/*end object for makePurchaseTransactionResponse*/

    VWS_JSON_EndObject(json_cb.json_response);/*end object*/

}

/*RESPONSE BODY :
                {
                    "getPurchaseOptionResponse": {
                         "purchaseInfo": {
                             "content_Id": "id",
                            "purchaseOption": [
                             {
                                 "entitlementStatus": "status",
                                "optionTag": "tag"
                             }
                              ]
                        }
                     }
                }*/
SYSTEM_STATUS SP_JSON_HEP_PurchaseOption(LOCATOR event_locator,
                                         PURCHASE_OPTION_LIST option_list,
                                         VWS_JSON_Context_t *json_resp,
                                         UBYTE* content_identifier,
                                         UBYTE* err_msg)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    PURCHASE_OPTION purchase_option  = {0};
    JSON_RESPONSE_CB json_cb = {0};
    UBYTE entitlement_status[ENTITLEMENT_SIZE] = "";
    UBYTE option_tag[TAG_SIZE] = "";
    USHORT purchase_index = 0;

    VWSS_DECLARE_FN();

    json_cb.json_response = json_resp;
    json_cb.count = 0;

    VWS_JSON_StartObject(json_cb.json_response);/*start object */
    VWS_JSON_AddItem(json_cb.json_response, JSON_FIELD_GET_PURCHASE_OPTION_RESPONSE);
    VWS_JSON_StartObject(json_cb.json_response);/*start object for getPurchaseOptionResponse*/

    VWS_JSON_AddItem(json_cb.json_response, JSON_FIELD_PURCHASE_INFO);
    VWS_JSON_StartObject(json_cb.json_response);/*start object for purchaseInfo*/
    VWS_Format_String_Property_To_JSON(json_cb.json_response, JSON_FIELD_CONTENT_ID, content_identifier);
    VWS_JSON_AddItem(json_cb.json_response, JSON_FIELD_PURCHASE_OPTION);

    VWS_JSON_StartArray(json_cb.json_response);/*start array for purchaseOption*/
    purchase_option.event_locator = event_locator;

    for (purchase_index = 0; purchase_index < option_list.size; purchase_index++)
    {
        purchase_option.index  = option_list.index_list[purchase_index];

        VWS_JSON_StartObject(json_cb.json_response);/*start object for each purchaseOption*/
        if ( OK != ENGAPIPurchaseGetPurchaseOption(&purchase_option))
        {
            VWSS_LOG_ERROR(("Error in ENGAPIPurchaseGetPurchaseOption"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }

        sprintf(entitlement_status,"%X",purchase_option.entitlement_status);
        sprintf(option_tag,"%d",purchase_option.option_tag);

        VWS_Format_String_Property_To_JSON(json_cb.json_response, JSON_FIELD_ENTITLEMENT_STATUS, (const char*)&entitlement_status);

        VWS_Format_String_Property_To_JSON(json_cb.json_response, JSON_FIELD_OPTION_TAG, (const char*)&option_tag);
        VWS_JSON_EndObject(json_cb.json_response);/*end object for each purchaseOption*/
    }
    VWS_JSON_EndArray(json_cb.json_response);/*end array for purchaseOption*/

    VWS_JSON_EndObject(json_cb.json_response);/*end object for purchaseInfo*/
    VWS_JSON_EndObject(json_cb.json_response);/*end object for getPurchaseOptionResponse*/

    VWS_JSON_EndObject(json_cb.json_response);/*end object*/

    return status;
}

