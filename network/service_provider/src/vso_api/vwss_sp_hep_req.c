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
*  Description         : This file provides the interfaces to interact
*                        with the MW to handle HEP requests
*
******************************************************************************/

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemconfig_private.h"
#include "systemutil_json.h"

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
#include "vws_common.h"
#include "vwss_common.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"
#include "vwss_sp_hep.h"

/*********************************static functions******************************/
static SYSTEM_STATUS HEPProcessRequest(VWSS_SP_REQUEST_PARAMS*   request_params,
                                       VWS_JSON_Context_t*      json_resp,
                                       UBYTE*                   err_msg);

static SYSTEM_STATUS GetPurchaseOptionList(SYSTEMUTIL_JSON_Item     json_item,
                                           VWS_JSON_Context_t*      json_resp,
                                           UBYTE*                   err_msg);

static SYSTEM_STATUS ExtractPurchaseListReqParams(SYSTEMUTIL_JSON_Item json_item,
                                                  UBYTE* content_identifier,
                                                  PURCHASE_OPTION_FILTER *filter,
                                                  UBYTE* err_msg);

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t*          json_resp,
                              VWSS_SP_REQUEST_PARAMS*       request_params);

static void FormHEPErrorStatus (VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS status, UBYTE* err_msg);

static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t*      json,
                                          const UBYTE*              code,
                                          const UBYTE*              error_msg);

static SYSTEM_STATUS MakePurchaseTransaction(SYSTEMUTIL_JSON_Item   json_item,
                                             VWS_JSON_Context_t*   json_resp,
                                             UBYTE*                 err_msg);

static SYSTEM_STATUS ExtractPurchaseTransactionReqParams(SYSTEMUTIL_JSON_Item json_item,
                                                         UBYTE* content_identifier,
                                                         UBYTE* entitlement_status,
                                                         UBYTE* option_tag,
                                                         UBYTE* err_msg);

/*******************************************************************************/

SYSTEM_STATUS VWSS_SP_HEP_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    UBYTE err_msg[MAX_JSON_ERROR_MSG_LEN] = "";

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_FATAL(("Invalid Parameters"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        strcpy((char *) &err_msg, "All or some of the request params are NULL");
        return status;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]\n  \
                    QueryLength[%d] Query[%s]\n \
                    PayloadLength[%d]Payload[%s]",
                    request_params->path_length, request_params->path,
                    request_params->query_length, request_params->query,
                    request_params->payload_length, request_params->payload));

    if(!SYSTEM_STATUS_IS_OK(status =
                InitJson(&json_resp, request_params)))
    {
        /* Internal Server Error - Json Initialisation Failed */
        VWSS_LOG_FATAL(("InitJson failed !!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
                HEPProcessRequest(request_params, &json_resp, (UBYTE*) &err_msg)))
    {
        VWSS_LOG_FATAL(("HEPProcessRequest Failed. status[%d]\n", status));
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        FormHEPErrorStatus(&json_resp, status, err_msg);
    }

    VWS_JSON_Context_Term(&json_resp);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void FormHEPErrorStatus (VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS status, UBYTE* err_msg)
{

    switch(status)
    {
        case VWSS_API_STATUS_INVALID_PARAMETER:
             AddErrorMessageToJsonResponse(json_resp,
                    "JSON_ERRCODE_HEP_400_100",
                    err_msg);
             break;

        case VWSS_API_STATUS_MANDATORY_PARAM_MISSING:
             AddErrorMessageToJsonResponse(json_resp,
                    "JSON_ERRCODE_HEP_400_137",
                    err_msg);
             break;

        case VWSS_API_STATUS_INTERNAL_SERVER_ERROR:
            AddErrorMessageToJsonResponse(json_resp,
                    "JSON_ERRCODE_HEP_500",
                    "Internal Server Error");
            break;
        case VWSS_API_STATUS_UNKNOWN_ERROR:
            AddErrorMessageToJsonResponse(json_resp,
                   "JSON_ERRCODE_HEP_500_10",
                   "Undefined Error");
            break;
    }
}

static SYSTEM_STATUS HEPProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params,
                                       VWS_JSON_Context_t *json_resp, UBYTE* err_msg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    UBYTE keyword[MAX_STRING_LENG] = {0};
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    USHORT count = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status =
            VWS_ctxGet(&sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (!(json_item = SYSTEMUTIL_JSON_Parse(request_params->payload, sysutil_ctx)))
    {
        VWSS_LOG_WARN(("SYSTEMUTIL_JSON_Parse, payload=%s, Contxt: %p", request_params->payload, sysutil_ctx));
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    do
    {
        /* skip 'hep' keyword to get the HEP command */
        count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                                                SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("HEP Request Keyword:%s", keyword));

        if (STRCMP(keyword, HEP_REQ_OPTIONLIST))
        {
            status = GetPurchaseOptionList(json_item, json_resp, err_msg);
        }
        else if (STRCMP(keyword, HEP_REQ_MAKEPURCHASE))
        {
            status =  MakePurchaseTransaction(json_item, json_resp, err_msg);
        }
        else if(STRCMP(keyword, "hep") || STRCMP(keyword, ""))
        {
            /*Do Nothing*/
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid Request"));
            strcpy(err_msg, "HEP Request Keyword is missing");
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    }while(count < (request_params->path_length - 1));

    if (json_item != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        json_item = NULL;
    }

    VWS_ctxRelease();
    VWSS_LOG_FN_EXIT( status);
    return status;
}

static SYSTEM_STATUS MakePurchaseTransaction(SYSTEMUTIL_JSON_Item json_item,
                                           VWS_JSON_Context_t *json_resp,
                                           UBYTE* err_msg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    UBYTE entitlement_status[ENTITLEMENT_SIZE] = "";
    PURCHASE_OPTION purchase_option = {0};
    PURCHASE_AUXILIARY_DATA aux_data = {0};
    UBYTE option_tag[TAG_SIZE] = "";

    VWSS_DECLARE_FN();
    /* get content id,entitlement_status and option tag from JSON request body */
    if (!SYSTEM_STATUS_IS_OK(status =
            ExtractPurchaseTransactionReqParams(json_item,
                                                (UBYTE*) &content_identifier,
                                                (UBYTE*) &entitlement_status,
                                                (UBYTE*) &option_tag,
                                                err_msg)))
    {
        VWSS_LOG_ERROR(("Failed to extract request params"));
    }
    else
    {
        aux_data.action_type = PURCHASE_ACTION_TYPE_PPV;
        aux_data.entity_type = 0; /* PPV */
        aux_data.offer_id = 0; /* Invalid */
        aux_data.purchase_type = 0; /* Domain */

        purchase_option.entitlement_status = atoi(entitlement_status);
        purchase_option.option_tag = (TAG) atoi(option_tag);

        purchase_option.event_locator.loc_type = LOCATOR_TYPE_DVB_EVENT;

        /*Extract event locator and call engine API*/
        CU_GetContentReference((UBYTE*) &content_identifier,CU_GET_REF_TYPE_EVENT_REF,
                               &(purchase_option.event_locator.loc.evt_ref),
                               sizeof(DVB_EVENT_REF));

        if(OK != ENGAPIPurchaseMakeEventPurchaseEx(PURCHASE_FROM_SUBSCRIBER_ACCOUNT,
                                                   &purchase_option,
                                                   &aux_data,
                                                   TRUE))
        {
            VWSS_LOG_ERROR(("Error in ENGAPIPurchaseMakeEventPurchaseEx"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            SP_JSON_HEP_PurchaseTransaction(OK, json_resp, err_msg);
        }
    }
    return status;
}

static SYSTEM_STATUS GetPurchaseOptionList(SYSTEMUTIL_JSON_Item json_item,
                                           VWS_JSON_Context_t *json_resp,
                                           UBYTE* err_msg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    PURCHASE_OPTION_FILTER filter = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    PURCHASE_OPTION_LIST option_list = {0};
    LOCATOR event_locator = {0};

    VWSS_DECLARE_FN();
    /* get content identifier and purchase filter from JSON request body */
    if (!SYSTEM_STATUS_IS_OK(status =
            ExtractPurchaseListReqParams(json_item, (UBYTE*) &content_identifier,
                                         &filter, err_msg)))
    {
        VWSS_LOG_ERROR(("Failed to extract request params"));
    }
    else
    {

        event_locator.loc_type    = LOCATOR_TYPE_DVB_EVENT;
        /* retrieve DVB EVENT REF from content identifer for
            ENGAPIPurchaseGetPurchaseOptionList*/
        status = CU_GetContentReference((UBYTE *)content_identifier,
                                        CU_GET_REF_TYPE_EVENT_REF,
                                        &(event_locator.loc.evt_ref),
                                        sizeof(DVB_EVENT_REF));

        if (OK != ENGAPIPurchaseGetPurchaseOptionList(&event_locator,
                                                      &filter,
                                                      &option_list))
        {
            VWSS_LOG_ERROR(("Error in ENGAPIPurchaseGetPurchaseOptionList"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if ((SYSTEM_STATUS_IS_OK(status)) && (option_list.size != 0))
    {
        status = SP_JSON_HEP_PurchaseOption(event_locator, option_list,
                                            json_resp, content_identifier,
                                            err_msg);
    }
    return status;
}

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                              VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_LOG_FN_ENTRY();

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_Context_Init(json_resp)))
    {
        VWSS_LOG_ERROR(("InitJson failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb = request_params->response_callback;
        json_resp->userData = request_params->user_data;
        status = VWS_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*REQUEST BODY :
                {
                    "getPurchaseOptions": {
                                    "contentId":"id",
                                    "bestOption":"true",
                                    "optionType":"All"
                    }
                }*/
static SYSTEM_STATUS ExtractPurchaseListReqParams(SYSTEMUTIL_JSON_Item json_item,
                                                  UBYTE* content_identifier,
                                                  PURCHASE_OPTION_FILTER *filter,
                                                  UBYTE* err_msg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_obj = NULL;
    UBYTE best_option[OPTION_SIZE] = "";
    UBYTE option_type[OPTION_TYPE] = "";

    VWSS_DECLARE_FN();
    status = VWSS_UTIL_GetItemValueFromJSON(json_item,"getPurchaseOptions",
                        &json_obj);

    if(json_obj == NULL)
    {
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
            VWSS_UTIL_GetItemValueFromJSON(json_obj,"contentId",
                content_identifier)))
    {
        VWSS_LOG_ERROR(("Failed to extract contentId"));
        strcpy(err_msg, "Expected parameter [contentId] was missing and could not be inferred");
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_GetItemValueFromJSON(json_obj, "bestOption",
                    &best_option)))
    {
        VWSS_LOG_ERROR(("Failed to extract bestOption"));
        strcpy(err_msg, "Expected parameter [bestOption] was missing and could not be inferred");
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_GetItemValueFromJSON(json_obj, "optionType",
                &option_type)))
    {
        VWSS_LOG_ERROR(("Failed to extract option type"));
        strcpy(err_msg, "Expected parameter [optionType] was missing and could not be inferred");
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        filter->best_option = (STRCMP(best_option, "true"))? TRUE : FALSE;

        if(STRCMP(option_type, "All"))
        {
            filter->type= OPTION_TYPE_ALL;
        }
        else if(STRCMP(option_type, "Record"))
        {
            filter->type= OPTION_TYPE_RECORD;
        }
        else if(STRCMP(option_type, "Remind"))
        {
            filter->type= OPTION_TYPE_REMIND;
        }
        else if(STRCMP(option_type, "Remind & Record"))
        {
            filter->type= OPTION_TYPE_REMIND | OPTION_TYPE_RECORD;
        }
    }

    return status;
}

/*REQUEST BODY :
                {
                    "purchaseTransaction": {
                        "contentId": "id",
                        "entitlement_status": "status",
                        "option_tag": "tag"
                    }
                }*/
static SYSTEM_STATUS ExtractPurchaseTransactionReqParams(SYSTEMUTIL_JSON_Item json_item,
                                                         UBYTE* content_identifier,
                                                         UBYTE* entitlement_status,
                                                         UBYTE* option_tag,
                                                         UBYTE* err_msg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_obj = NULL;

    VWSS_DECLARE_FN();
    status = VWSS_UTIL_GetItemValueFromJSON(json_item,"purchaseTransaction",
                    &json_obj);

    if(json_obj == NULL)
    {
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
            VWSS_UTIL_GetItemValueFromJSON(json_obj, "contentId",
                                           content_identifier)))
    {
        VWSS_LOG_ERROR(("Failed to extract contentId"));
        sprintf(err_msg, "Expected parameter [%s] was missing and could not be inferred", "contentId");
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_GetItemValueFromJSON(json_obj, "entitlement_status",
                                               entitlement_status)))
    {
        VWSS_LOG_ERROR(("Failed to extract entitlement_status"));
        sprintf(err_msg, "Expected parameter [%s] was missing and could not be inferred", "entitlement_status");
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_GetItemValueFromJSON(json_obj, "option_tag",
                                               option_tag)))
    {
        VWSS_LOG_ERROR(("Failed to extract option_tag"));
        sprintf(err_msg, "Expected parameter [%s] was missing and could not be inferred", "option_tag");
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    return status;
}

static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t *json,
                                          const UBYTE *code,
                                          const UBYTE *error_msg)
{
    VWSS_LOG_FN_ENTRY();

    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartObject(json);

    VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, code);

    VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_MESSAGE, error_msg);

    VWS_JSON_EndObject(json);
    VWSS_LOG_FN_EXIT(0);
}

