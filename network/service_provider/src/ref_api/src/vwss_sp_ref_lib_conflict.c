/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Conflict Handling in VWS
*  Task/Module Name    : SP
*  File Name           : vwss_sp_ref_lib_conflict.c
*  Author              : Ashwin N
*  Originated          : 22-Nov-2016
*
*  Description         : This file provides the Ref library interfaces required to
*                              handling the conflict scenario through URCM
*
******************************************************************************/

/* standard library includes */
#include "time.h"
#include "sqlite3.h"
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "stdlib.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_event_property.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"
#include "urcm.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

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
#include "systemutil_json.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* Inter module includes */
#include "apippm.h"
#include "content_util.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* App engine */
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"

/* VWSS includes */
#include "vws_json.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_util.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_common.h"
#include "vwss_sp_ref_lib.h"
#include "vws_ref_error.h"
#include "vwss_sp_common.h"

#include "dp_db_planner.h"
#include "dpa_json_ref.h"

/**** Static variables definitions ***/

/* struct used as param bag for Resolve Conflict API as its async */
typedef struct _URCM_RESOLVE_CONFLICT_INFO_ {
    URCM_CONFLICTED_SET     *conflict_set;
    URCM_CONFLICT_INITIATOR *conflict_initiator;
    VWSS_SP_REQUEST_PARAMS  *request_params;
    URCM_STATUS             urcm_req_status;
    URCM_CONFLICT_STATUS    urcm_conflict_status;
    BOOLEAN                 is_requested_to_be_commited;
    URCM_CONFLICT_MASK      conflict_mask;
    URCM_REQUEST_TYPE       conflict_booking_strategy;
} URCM_RESOLVE_CONFLICT_INFO;

/**** Static functions declarations ***/
static BOOLEAN IsContentRequiredInConflictList(uint8_t *content_id);
static URCM_REQUEST_TYPE GetURCMRequestTypeFromPPMREFRequestType(
                                        SP_PPM_REF_REQUEST_TYPE request_type);
static URCM_STATUS URCMConflictItemsCallBack(URCM_RESPONSE *response,
                       URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items);
static SYSTEM_STATUS ConflictItemsHandler(void *params);
static void CopyConflictInfo(REF_URCM_CONFLICT_INFO **conflict_info,
                        URCM_CONFLICTED_ITEM *conflict_items,
                        USHORT no_of_items);
static SYSTEM_STATUS FrameConflictJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FrameConflictJSONRespContent(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ParseConflictQuery(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS ParseConflictPayload(VWSS_SP_REQUEST_PARAMS *request_params,
                    URCM_RESOLVE_CONFLICT_INFO *conflict_info);
static SYSTEM_STATUS ParseInitiatorInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                    SYSTEMUTIL_JSON_Item  json_root, URCM_RESOLVE_CONFLICT_INFO *conflict_info);
static SYSTEM_STATUS ParseCancelItemsInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                    SYSTEMUTIL_JSON_Item  json_root, URCM_RESOLVE_CONFLICT_INFO *conflict_info);
static SYSTEM_STATUS ParseConflictInfo(VWSS_SP_REQUEST_PARAMS *request_params,
            SYSTEMUTIL_JSON_Item  json_root, URCM_RESOLVE_CONFLICT_INFO *conflict_info);

static void FreeConflictInfo( URCM_RESOLVE_CONFLICT_INFO *conflict_info, BOOLEAN delete_request_params);
static URCM_STATUS URCMResolveConflictsItemsCallBack(URCM_RESPONSE *response,
                    URCM_CONFLICT_STATUS conflict_status);
static SYSTEM_STATUS ResolveConflictItemsHandler(void *resp_params);
static void SendProperHttpCodeAndResponse(VWSS_SP_REQUEST_PARAMS *request_params,
                     SYSTEM_STATUS operation_status);

/************************* Global functions definitions **********************/

/******************************************************************************
 *  Function Name : VWSS_SP_REF_ResolveConflict_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to resolve booking conflicting items from URCM
 *
 *  \param[IN]      request_params - the Service provider PPM response strucutre
 *                      SP_REF_PPM_RESPONSE
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            URCM should be initialized.
 *
 *  \post           SUCCESS : Empty JSON with http-code[200]
 *                  FAILURE : Conflicting items as JSON with http-code[409]
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_ResolveConflict_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    URCM_RESOLVE_CONFLICT_INFO *conflict_info = NULL;
    URCM_TARGET *urcm_target = NULL;
    URCM_STATUS urcm_status = URCM_STATUS_OK;
    int str_operation_ret_status = 0;

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("DP request_params is NULL"));
        return status;
    }

    VWSS_LOG_INFO((" PARAMS PathLength[%d] Path[%s] \n  \
                 QueryLength[%d] Query[%s] \
                 PayloadLength[%d] Payload[%s] ",
                 request_params->path_length, request_params->path,
                 request_params->query_length, request_params->query,
                 request_params->payload_length, request_params->payload));
    if(ERR_IS_NOTOK(strcmp_s((char *)request_params->method, VWS_TEMP_STRING_LENGTH_16B, (const char *)HTTP_REQ_PUT,
        &str_operation_ret_status)) || (str_operation_ret_status))
    {
        VWSS_LOG_ERROR(("Request method is not supported"));
        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ParseConflictQuery(request_params)))
    {
        VWSS_LOG_ERROR(("Invalid parameters in querys params"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (conflict_info = (URCM_RESOLVE_CONFLICT_INFO *)VWS_calloc(1, sizeof(URCM_RESOLVE_CONFLICT_INFO))))
    {
        VWSS_LOG_ERROR(("calloc failed for URCM_RESOLVE_CONFLICT_INFO sys_status[0x%x] ",status));
    }
    else if (NULL == (conflict_info->conflict_set = (URCM_CONFLICTED_SET *)VWS_calloc(1, sizeof(URCM_CONFLICTED_SET))))
    {
        VWSS_LOG_ERROR(("calloc failed for URCM_CONFLICTED_SET sys_status[0x%x] ",status));
    }
    else if (NULL == (urcm_target = (URCM_TARGET *)VWS_calloc(1, sizeof(URCM_TARGET))))
    {
        VWSS_LOG_ERROR(("calloc failed for URCM_CONFLICTED_SET sys_status[0x%x] ",status));
    }
    else
    {
        urcm_target->target_type = URCM_TARGET_TYPE_LOCAL_PVR;
        conflict_info->conflict_set->target = urcm_target;
        conflict_info->request_params = request_params;

        if (!SYSTEM_STATUS_IS_OK(status = ParseConflictPayload(request_params, conflict_info)))
        {
            VWSS_LOG_ERROR(("ParseConflictPayload failed status[0x%x]",status));
        }
        else
        {
        /* For booking conflict, URCM_ResolveConflict() would be called with commit as FALSE,
           if callback is SUCCESS then again URCM_ResolveConflict() would be called with commit as TRUE.
           In case of tuner immediate conflict, user resolution is commited by the first time without testing. */
            if(URCM_STATUS_OK != (urcm_status = URCM_ResolveConflict(conflict_info->conflict_initiator,
                                conflict_info->conflict_mask,
                                conflict_info->conflict_set,
                                conflict_info->is_requested_to_be_commited,
                                URCMResolveConflictsItemsCallBack,
                                conflict_info)))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("URCM_ResolveConflict[FALSE] failed status[0x%x] urcm_status[0x%x] ", status, urcm_status));
            }
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        SendProperHttpCodeAndResponse(request_params, status);
        FreeConflictInfo(conflict_info, TRUE);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_REF_Conflict_ProcessRequest(SP_REF_PPM_RESPONSE *ref_ppm_resp)
{
    URCM_CONFLICT_INITIATOR conflict_initiator = {0};
    URCM_TARGET urcm_target = {0};
    URCM_STATUS urcm_status = URCM_STATUS_ERROR;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (NULL == ref_ppm_resp || NULL == ref_ppm_resp->resp_clbk_prms)
        {
            VWSS_LOG_ERROR(("NULL params"));
            break;
        }
        if (NULL == ref_ppm_resp->resp_clbk_prms->content_identifier)
        {
            VWSS_LOG_ERROR(("NULL conflict initiator"));
            break;
        }

        conflict_initiator.request_type =
        GetURCMRequestTypeFromPPMREFRequestType(ref_ppm_resp->resp_clbk_prms->request_type);

        /* Fill TBR info to get conflict items while TBR booking conflict */
        if (conflict_initiator.request_type == URCM_REQUEST_TYPE_TBR)
        {
            conflict_initiator.request_info.tbr_info.start_time=ref_ppm_resp->resp_clbk_prms->tbr_info->start_date_time;
            conflict_initiator.request_info.tbr_info.duration=ref_ppm_resp->resp_clbk_prms->tbr_info->duration;
        }
        conflict_initiator.content_identifier = ref_ppm_resp->resp_clbk_prms->content_identifier;
        conflict_initiator.content_identifier_len =
                            strnlen_s((const char *)ref_ppm_resp->resp_clbk_prms->content_identifier,
                                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        urcm_target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
        conflict_initiator.target = &urcm_target;

        VWSS_LOG_INFO(("Conflict initiator : %s \n", conflict_initiator.content_identifier));
        VWSS_LOG_INFO(("Conflict_initiator Mask[%lu] request_type[%d] \n",
            *((uint32_t *)ref_ppm_resp->extra_info_item), conflict_initiator.request_type));

        urcm_status = URCM_GetConflictItems(&conflict_initiator,
                        *((uint32_t *)ref_ppm_resp->extra_info_item),
                        URCMConflictItemsCallBack, (void *)ref_ppm_resp);
    } while(0);

    if (URCM_STATUS_OK == urcm_status)
    {
        sys_status = SYSTEM_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/************************* Static functions definitions **********************/

static SYSTEM_STATUS ParseConflictQuery(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    const char *param_name = NULL;
    const char *param_value = NULL;
    size_t param_name_len = 0;
    size_t param_value_len = 0;
    size_t query_offset = 0;

    VWSS_LOG_FN_ENTRY();

    if(request_params->query != NULL && (request_params->query_length > 1))
    {
        do
        {
            VWSS_Parse_Restful_Query_String((const char *)request_params->query, request_params->query_length,
                                                    &query_offset,
                                                    &param_name, &param_name_len,
                                                    &param_value, &param_value_len);

            if( param_value && param_value_len && param_name && param_name_len )
            {
                VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                        " value_len=%u, value=\"%s\"",
                                        param_name_len, param_name,
                                        param_value_len, param_value));

                if ((IS_PARAM_PRESENT(param_name, REF_FIELD_TARGETDEVICES, param_name_len))
                    && (IS_PARAM_PRESENT(param_value, "PVR", param_value_len)))
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }while(query_offset + 1 < request_params->query_length);
    }
    else
    {
        VWSS_LOG_ERROR(("ParseConflictQuery failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseConflictPayload(VWSS_SP_REQUEST_PARAMS *request_params,
                                            URCM_RESOLVE_CONFLICT_INFO *conflict_info)
{
    SYSTEM_STATUS             status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context    sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item      json_root = NULL;
    SYSTEMUTIL_JSON_Item      json_item = NULL;

    VWSS_LOG_FN_ENTRY();

    if (NULL == (json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                           (const char *)request_params->payload)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Payload is empty.."));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    if (NULL == (json_item = SYSTEMUTIL_JSON_Object_GetItem(json_root, REF_FIELD_CONFLICT_INFO)))
    {
        VWSS_LOG_ERROR(("invalid payload as conflictInfo not found"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    /* Get ConflictType from Conflict Info to decide whether the request is for RTC or Booking conflict*/
    else if(!SYSTEM_STATUS_IS_OK(status = ParseConflictInfo(request_params, json_item, conflict_info)))
    {
        VWSS_LOG_INFO(("ParseConflictInfo returned sys_status[0x%x] \n",status));
    }
    else if (NULL == (json_item = SYSTEMUTIL_JSON_Object_GetItem(json_root, REF_FIELD_INITIATOR)))
    {
        VWSS_LOG_ERROR(("invalid payload as initiator not found"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    /* Initiator is the one which user wants to book, and it has triggered conflicts */
    else if(!SYSTEM_STATUS_IS_OK(status = ParseInitiatorInfo(request_params, json_item, conflict_info)))
    {
        VWSS_LOG_INFO(("ParseInitiatorInfo returned sys_status[0x%x] \n",status));
    }
    else if (NULL == (json_item = SYSTEMUTIL_JSON_Object_GetItem(json_root, REF_FIELD_CANCEL_ITEMS)))
    {
        VWSS_LOG_ERROR(("invalid payload as cancelItems not found"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    /* CancelItems are the one which user cancelled in order to resolve conflict and book Initiator */
    else if(!SYSTEM_STATUS_IS_OK(status = ParseCancelItemsInfo(request_params, json_item, conflict_info)))
    {
        VWSS_LOG_INFO(("ParseCancelItemsInfo returned sys_status[0x%x] \n",status));
    }
    else
    {
        VWSS_LOG_INFO(("ParseConflictPayload returned success[0x%x] \n",status));
    }

    if (json_root != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        json_root = NULL;
    }

    if (sysutil_ctx != NULL)
    {
        VWS_ctxRelease();
        sysutil_ctx = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseInitiatorInfo(VWSS_SP_REQUEST_PARAMS *request_params,
            SYSTEMUTIL_JSON_Item  json_root, URCM_RESOLVE_CONFLICT_INFO *conflict_info)
{
    SYSTEM_STATUS             sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    SYSTEMUTIL_JSON_Item_Type get_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    UBYTE src_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    if(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT != (get_type = SYSTEMUTIL_JSON_Item_GetType(json_root)))
    {
        VWSS_LOG_ERROR(("invalid payload as initiator is not object"));
        sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(
            json_root, REF_FIELD_CONTENT_INSTANCE_ID, (void *)src_str)))
    {
        VWSS_LOG_ERROR(("PARAM \"contentInstanceId\" is not passed sys_status[0x%x] ",sys_status));
    }
    else if (NULL == (conflict_info->conflict_initiator
        = (URCM_CONFLICT_INITIATOR *)VWS_calloc(1, sizeof(URCM_CONFLICT_INITIATOR))))
    {
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("calloc failed for conflict_initiator sys_status[0x%x] ",sys_status));
    }
    else if (NULL == (conflict_info->conflict_initiator->content_identifier
        = (UBYTE *)VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("calloc failed for content_identifier sys_status[0x%x] ",sys_status));
    }
    else
    {
        memset_s((void *)conflict_info->conflict_initiator->content_identifier,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0 , MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        conflict_info->conflict_initiator->request_type = conflict_info->conflict_booking_strategy;
        conflict_info->conflict_initiator->target = conflict_info->conflict_set->target;
        if ((conflict_info->conflict_mask == URCM_CONFLICT_MASK_TUNER_PREDICTED) ||
            (conflict_info->conflict_mask == URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME))
        {
            if (VWSS_API_STATUS_OK != VWSS_UTIL_GetEventContentIdentifer((const uint8_t *)src_str,
                conflict_info->conflict_initiator->content_identifier))
            {
                VWSS_LOG_ERROR(("Failed to GetEventContentIdentifer"));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                conflict_info->conflict_initiator->content_identifier_len =
                    strnlen_s((const char *)conflict_info->conflict_initiator->content_identifier,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                VWSS_LOG_INFO(("ParseInitiatorInfo : [i/p]content_identifier[%s] [o/p]content_identifier[%s] ",
                    src_str, conflict_info->conflict_initiator->content_identifier));
                sys_status = VWSS_API_STATUS_OK;
            }
        }
        else if(conflict_info->conflict_mask == URCM_CONFLICT_MASK_TUNER_IMMEDIATE)
        {
            strncpy((char *)conflict_info->conflict_initiator->content_identifier, (char *)src_str, strlen((const char *)src_str));
            conflict_info->conflict_initiator->content_identifier_len =
                strnlen_s((const char *)conflict_info->conflict_initiator->content_identifier,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            VWSS_LOG_INFO(("ParseInitiatorInfo : [i/p]content_identifier[%s] [o/p]content_identifier[%s] ",
                src_str, conflict_info->conflict_initiator->content_identifier));
            VWSS_LOG_INFO(("Setting req type = URCM_CONFLICT_MASK_TUNER_IMMEDIATE and req type = %d\n", conflict_info->conflict_booking_strategy));
            sys_status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid conflict type"));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseCancelItemsInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                SYSTEMUTIL_JSON_Item  json_root, URCM_RESOLVE_CONFLICT_INFO *conflict_info)
{
    UBYTE                     src_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    SYSTEM_STATUS             sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    SYSTEMUTIL_JSON_Item      json_array = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    URCM_CONFLICTED_ITEM      *conflict_items = NULL;
    uint16_t arr_idx = 0;
    uint16_t count = 0;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY != (get_type = SYSTEMUTIL_JSON_Item_GetType(json_root)))
    {
        sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Failed as cancelItems is not array sys_status[0x%x] ",sys_status));
    }
    else if (0 == (count = SYSTEMUTIL_JSON_Array_GetSize(json_root)))
    {
        sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed as cancelItems is ZERO sys_status[0x%x] ",sys_status));
    }
    else
    {
        VWSS_LOG_INFO(("count in cancel items array [%d] ",count));

        if (NULL == (conflict_items =
                (URCM_CONFLICTED_ITEM *)VWS_calloc(count, sizeof(URCM_CONFLICTED_ITEM))))
        {
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("calloc failed for conflict_items sys_status[0x%x] ",sys_status));
        }
        else
        {
            memset_s((void *)conflict_items, count * sizeof(URCM_CONFLICTED_ITEM),
                0 , count * sizeof(URCM_CONFLICTED_ITEM));

            /* type is set as sufficient as passed items are enough to test conflict resolve */
            conflict_info->conflict_set->type = URCM_CONFLICT_SET_TYPE_SUFFICIENT;
            conflict_info->conflict_set->no_of_items = count;

            for (arr_idx=0 ; arr_idx < count; arr_idx++)
            {
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;

                memset_s((void *)src_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0 , MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                if (NULL == (json_array = SYSTEMUTIL_JSON_Array_GetItem(json_root, arr_idx)))
                {
                    VWSS_LOG_ERROR(("payload array item parse fail status[0x%x]", sys_status));
                    break;
                }

                else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(
                        json_array, REF_FIELD_CONTENT_IDENTIFIER_ID, (void *)src_str)))
                {
                    VWSS_LOG_ERROR(("PARAM \"contentInstanceId\" is not passed for index[%d] sys_status[0x%x] ",
                        arr_idx, sys_status));
                    break;
                }
                else if (NULL == (conflict_items[arr_idx].content_identifier
                    = (UBYTE *)VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
                {
                    sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    VWSS_LOG_ERROR(("calloc failed for content_identifier idx[%d] sys_status[0x%x] ", arr_idx, sys_status));
                    break;
                }
                else
                {
                    memset_s((void *)conflict_items[arr_idx].content_identifier,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0 , MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    conflict_items[arr_idx].item_type = conflict_info->conflict_booking_strategy;
                    conflict_items[arr_idx].conflicting_type = URCM_CONFLICT_ITEM_TYPE_AFFECTING;
                    conflict_items[arr_idx].content_identifier_len =
                        strnlen_s((const char *)src_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    if (EOK != strcpy_s((char *)(conflict_items[arr_idx].content_identifier),
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (const char *)src_str))
                    {
                        VWSS_LOG_ERROR(("strcpy_s failed for conflict_info->conflict_items->content_identifier"));
                        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        break;
                    }
                    else
                    {
                        conflict_info->conflict_set->conflict_items = conflict_items;

                        VWSS_LOG_INFO(("ParseCancelItemsInfo : content_identifier[%s] for indx[%d] item_type[%d]",
                            conflict_info->conflict_set->conflict_items[arr_idx].content_identifier, arr_idx, conflict_items[arr_idx].item_type));
                        sys_status = VWSS_API_STATUS_OK;
                    }
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseConflictInfo(VWSS_SP_REQUEST_PARAMS *request_params,
            SYSTEMUTIL_JSON_Item  json_root, URCM_RESOLVE_CONFLICT_INFO *conflict_info)
{
    SYSTEM_STATUS             sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    SYSTEMUTIL_JSON_Item_Type get_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    UBYTE src_str[16] = {0};
    UBYTE booking_strategy_str[16] = {0};
    int str_operation_ret_status = EOK;

    if(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT != (get_type = SYSTEMUTIL_JSON_Item_GetType(json_root)))
    {
        VWSS_LOG_ERROR(("invalid payload as conflictInfo is not object"));
        sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(
            json_root, REF_FIELD_CONFLICT_TYPE, (void *)src_str)))
    {
        VWSS_LOG_ERROR(("PARAM \"confType\" is not passed sys_status[0x%x] ",sys_status));
    }
    else
    {
        if(ERR_IS_OK(strcmp_s((char *)src_str,RESOLVE_CONFLICT_TYPE_BOOKING_LENGTH ,
                (const char *)RESOLVE_CONFLICT_TYPE_BOOKING, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            conflict_info->is_requested_to_be_commited = FALSE;
            conflict_info->conflict_mask = URCM_CONFLICT_MASK_TUNER_PREDICTED;
            sys_status = VWSS_API_STATUS_OK;
        }
        else if(ERR_IS_OK(strcmp_s((char *)src_str,RESOLVE_CONFLICT_TYPE_RECORDING_LENGTH ,
                (const char *)RESOLVE_CONFLICT_TYPE_RECORDING, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            conflict_info->is_requested_to_be_commited = TRUE;
            conflict_info->conflict_mask = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
            sys_status = VWSS_API_STATUS_OK;
        }
    }

    /*Parse booking strategy if passed, by default RECORD will be used*/
    conflict_info->conflict_booking_strategy = URCM_REQUEST_TYPE_RECORD;
    if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(
                json_root, REF_FIELD_BOOKING_STRATEGY, (void *)booking_strategy_str)))
    {
        if(ERR_IS_OK(strcmp_s((char *)booking_strategy_str, RESOLVE_CONFLICT_BOOKING_STRATEGY_REMINDER_LENGTH,
                (const char *)RESOLVE_CONFLICT_BOOKING_STRATEGY_REMINDER, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            conflict_info->conflict_booking_strategy = URCM_REQUEST_TYPE_REMIND;
            /* conflict_mask was initially updated with URCM_CONFLICT_MASK_TUNER_PREDICTED based on
             * RESOLVE_CONFLICT_TYPE_BOOKING. Update conflict_mask to URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME
             * for reminders to check based on start time
             */
            conflict_info->conflict_mask = URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("PARAM \"bookingStrategy\" is not passed but optional"));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static URCM_STATUS URCMResolveConflictsItemsCallBack(URCM_RESPONSE *response,
    URCM_CONFLICT_STATUS conflict_status)
{
    THREADPOOL_API_JOB_HANDLE job_handle;
    URCM_RESOLVE_CONFLICT_INFO *conflict_info = NULL;

    VWSS_LOG_FN_ENTRY();

    if (NULL != response && NULL != response->user_tag)
    {
        conflict_info = (URCM_RESOLVE_CONFLICT_INFO *)response->user_tag;
        conflict_info->urcm_conflict_status = conflict_status;
        conflict_info->urcm_req_status = response->req_status;

        VWSS_LOG_INFO(("Conflict response status[%u] conflict_status[%u] is_requested_to_be_commited[%d] ",
            response->req_status, conflict_status, conflict_info->is_requested_to_be_commited));

#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)ResolveConflictItemsHandler,
                                       (void *) response->user_tag,
                                       NULL,
                                       &job_handle);
#else
        ResolveConflictItemsHandler((void *)response->user_tag);
#endif /* THREAD_POOL_ENABLE */
    }

    VWSS_LOG_FN_EXIT(URCM_STATUS_OK);
    return URCM_STATUS_OK;
};

static SYSTEM_STATUS ResolveConflictItemsHandler(void *resp_params)
{
    URCM_RESOLVE_CONFLICT_INFO *conflict_info = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    URCM_STATUS urcm_status = URCM_STATUS_OK;
    SP_REF_PPM_RESPONSE *ppm_resp = NULL;
    REF_LIB_RESP_CLBK_PARAMS *ppm_resp_clbk = NULL;

    VWSS_LOG_FN_ENTRY();

    if(resp_params == NULL)
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ResolveConflictItemsHandler failed status[0x%x] ", status));
    }
    else
    {
        conflict_info = (URCM_RESOLVE_CONFLICT_INFO *)resp_params;

        /* For tuner immediate conflict, no need to verify resolved status. Return Success anyway.
           Another conflict cycle for same conf handle will be internally triggered by URCM. */
        if(conflict_info->is_requested_to_be_commited && conflict_info->conflict_mask == URCM_CONFLICT_MASK_TUNER_IMMEDIATE){
            VWSS_LOG_INFO(("URCM_ResolveConflict[Send 200 SUCCESS] status[0x%x] urcm_status[0x%x] ", status, urcm_status));
            VWS_JSON_SendHttpResponse(&(conflict_info->request_params->response_callback),
                    conflict_info->request_params->user_data,
                    HTTP_STATUS_CODE_200, "", NULL);
            FreeConflictInfo(conflict_info, TRUE);
        }
        /* As conflict is still not resolved, set of conflict items would be returned to EPG*/
        else if (conflict_info->urcm_conflict_status == URCM_CONFLICT_STATUS_NOT_RESOLVED)
        {
            if(NULL == (ppm_resp = VWS_calloc(1, sizeof(SP_REF_PPM_RESPONSE))))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("calloc failed for SP_REF_PPM_RESPONSE status[0x%x] ", status));
            }
            else if(NULL == (ppm_resp_clbk = VWS_calloc(1, sizeof(REF_LIB_RESP_CLBK_PARAMS))))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("calloc failed for REF_LIB_RESP_CLBK_PARAMS status[0x%x] ", status));
            }
            else
            {

                ppm_resp_clbk->conflict_response_type = SP_REF_CONFLICT_RESPONSE_TYPE_CONTENT;
                ppm_resp_clbk->request_params = conflict_info->request_params;
                ppm_resp->resp_clbk_prms = ppm_resp_clbk;

                /* In order to get conflicting items, URCM_GetConflictItems is called */
                VWSS_LOG_INFO(("URCM_GetConflictItems is triggered status[0x%x] conflict_mask[%d]",
                                status, conflict_info->conflict_mask));
                if(URCM_STATUS_OK != (urcm_status = URCM_GetConflictItems(conflict_info->conflict_initiator,
                            conflict_info->conflict_mask,
                            URCMConflictItemsCallBack, (void *)ppm_resp)))
                {
                    status = VWSS_API_STATUS_ERROR;
                    VWSS_LOG_ERROR(("URCM_GetConflictItems failed status[0x%x] urcm_status[0x%x] ", status, urcm_status));
                }
            }
        }
        else if(conflict_info->urcm_conflict_status == URCM_CONFLICT_STATUS_RESOLVED ||
               conflict_info->urcm_conflict_status == URCM_CONFLICT_STATUS_ALREADY_RESOLVED)
        {
            if(!conflict_info->is_requested_to_be_commited)
            {
                /* Control would land here when URCM_ResolveConflict is SUCCESS with commit as FALSE */
                conflict_info->is_requested_to_be_commited = TRUE;
                /* URCM_ResolveConflict would be called again with commit as TRUE */
                VWSS_LOG_INFO((" Calling URCM_ResolveConflict [commit:TRUE] conflict_mask:%d",
                                conflict_info->conflict_mask));
                if(URCM_STATUS_OK != (urcm_status = URCM_ResolveConflict(conflict_info->conflict_initiator,
                                    conflict_info->conflict_mask,
                                    conflict_info->conflict_set,
                                    conflict_info->is_requested_to_be_commited,
                                    URCMResolveConflictsItemsCallBack,
                                    conflict_info)))
                {
                    status = VWSS_API_STATUS_ERROR;
                    VWSS_LOG_ERROR(("URCM_ResolveConflict[TRUE] failed status[0x%x] urcm_status[0x%x] ", status, urcm_status));
                }
            }
            else
            {
                /* Control would land here when URCM_ResolveConflict is SUCCESS with commit as TRUE*/
                VWSS_LOG_INFO(("URCM_ResolveConflict[Send 200 SUCCESS] status[0x%x] urcm_status[0x%x] ", status, urcm_status));
                VWS_JSON_SendHttpResponse(&(conflict_info->request_params->response_callback),
                        conflict_info->request_params->user_data,
                        HTTP_STATUS_CODE_200, "", NULL);
                FreeConflictInfo(conflict_info, TRUE);
            }
        }
        else
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("ResolveConflictItemsHandler failed status[0x%x] urcm_conflict_status[0x%x] urcm_req_status[0x%x]",
                status, conflict_info->urcm_conflict_status, conflict_info->urcm_req_status));
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_INFO(("URCM_ResolveConflict[Send 500] status[0x%x] urcm_status[0x%x] ", status, urcm_status));
        SendProperHttpCodeAndResponse(conflict_info->request_params, status);
        VWSS_SP_REF_FreeREFPPMResponse(ppm_resp);
        FreeConflictInfo(conflict_info, TRUE);
    }
    else if(conflict_info->urcm_conflict_status == URCM_CONFLICT_STATUS_NOT_RESOLVED)
    {
        FreeConflictInfo(conflict_info, FALSE);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void FreeConflictInfo( URCM_RESOLVE_CONFLICT_INFO *conflict_info, BOOLEAN delete_request_params)
{
    USHORT indx =0;

    VWSS_LOG_FN_ENTRY();

    if(conflict_info)
    {
        if (conflict_info->conflict_initiator)
        {
            VWS_free(conflict_info->conflict_initiator->content_identifier);
            conflict_info->conflict_initiator->content_identifier = NULL;

            if(conflict_info->conflict_initiator->target)
            {
                VWS_free(conflict_info->conflict_initiator->target);
                conflict_info->conflict_initiator->target = NULL;
            }

            VWS_free(conflict_info->conflict_initiator);
            conflict_info->conflict_initiator = NULL;
        }

        if (conflict_info->conflict_set)
        {
            if(conflict_info->conflict_set->conflict_items)
            {
                for(indx = 0; indx < conflict_info->conflict_set->no_of_items; indx++)
                {
                    VWS_free(conflict_info->conflict_set->conflict_items[indx].content_identifier);
                    conflict_info->conflict_set->conflict_items[indx].content_identifier = NULL;
                }
                VWS_free(conflict_info->conflict_set->conflict_items);
                conflict_info->conflict_set->conflict_items = NULL;
            }
            VWS_free(conflict_info->conflict_set);
            conflict_info->conflict_set = NULL;
        }

        if(delete_request_params && conflict_info->request_params)
        {
            VWS_free(conflict_info->request_params);
            conflict_info->request_params = NULL;
        }

        VWS_free(conflict_info);
        conflict_info = NULL;
    }

    VWSS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return ;
}

static void SendProperHttpCodeAndResponse(VWSS_SP_REQUEST_PARAMS *request_params,
                    SYSTEM_STATUS operation_status)
{
    VWS_JSON_Context_t json_resp = {};
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_Context_Init failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_UTIL_FormRefErrorJson(&json_resp, operation_status)))
    {
        VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
    }
    else
    {
        VWSS_LOG_INFO((" Response Data http-code[%d] response[%s] ",json_resp.http_status, json_resp.buffer));
        json_resp.respCb   = request_params->response_callback;
        json_resp.userData = request_params->user_data;
        sys_status = VWSS_API_STATUS_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        VWS_JSON_SendHttpResponse(&(request_params->response_callback), request_params->user_data,
            HTTP_STATUS_CODE_500, HTTP_500_ERROR_JSON_RESP, NULL);
    }

    if (!SYSTEM_STATUS_IS_OK (VWS_JSON_Context_Term(&json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_Context_Term Failed...."));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return;
}

static URCM_REQUEST_TYPE GetURCMRequestTypeFromPPMREFRequestType(
                                        SP_PPM_REF_REQUEST_TYPE request_type)
{
    URCM_REQUEST_TYPE urcm_request_type = URCM_REQUEST_TYPE_START;

    switch (request_type)
    {
        case SP_PPM_REF_REQ_TYPE_BOOKING:
        case SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD:
            urcm_request_type = URCM_REQUEST_TYPE_RECORD;
            break;
        case SP_PPM_REF_REQ_TYPE_TBR_BOOKING:
            urcm_request_type = URCM_REQUEST_TYPE_TBR;
            break;
        case SP_PPM_REF_REQ_TYPE_REMINDER:
        case SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND:
            urcm_request_type = URCM_REQUEST_TYPE_REMIND;
            break;
        default:
            break;
    }

    return urcm_request_type;
}

static URCM_STATUS URCMConflictItemsCallBack(URCM_RESPONSE *response,
                         URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items)
{
    THREADPOOL_API_JOB_HANDLE job_handle;
    SP_REF_PPM_RESPONSE *sp_ref_ppm_response = NULL;

    VWSS_LOG_FN_ENTRY();
    if (NULL != response && NULL != response->user_tag)
    {
        VWSS_LOG_INFO(("Conflict response status : %u", response->req_status));
        if (URCM_STATUS_OK == response->req_status && NULL != conflict_items &&
            no_of_items != 0)
        {
            sp_ref_ppm_response = (SP_REF_PPM_RESPONSE*)response->user_tag;
            CopyConflictInfo(&sp_ref_ppm_response->urcm_conflict_info, conflict_items, no_of_items);
        }
#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)ConflictItemsHandler,
                                       (void *) response->user_tag,
                                       NULL,
                                       &job_handle);
#else
        ConflictItemsHandler((void *)response->user_tag);
#endif /* THREAD_POOL_ENABLE */
    }

    VWSS_LOG_FN_EXIT(URCM_STATUS_OK);
    return URCM_STATUS_OK;
};

static void CopyConflictInfo(REF_URCM_CONFLICT_INFO **conflict_info, URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items)
{
    UBYTE src_idx = 0;
    REF_URCM_CONFLICT_INFO *c_info = NULL;
    USHORT pvr_items = 0;
    UBYTE dst_idx = 0;

    VWSS_LOG_FN_ENTRY();
    do
    {
        pvr_items = no_of_items - 1;
        c_info = (REF_URCM_CONFLICT_INFO *)VWS_calloc(1, sizeof(REF_URCM_CONFLICT_INFO));
        if (NULL == c_info)
        {
            VWSS_LOG_ERROR(("VWS_calloc failed for REF_URCM_CONFLICT_INFO"));
            break;
        }
        c_info->conflicted_items = (uint8_t *)VWS_calloc(pvr_items, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if (NULL == c_info->conflicted_items)
        {
            VWSS_LOG_ERROR(("VWS_calloc failed for conflicted_items"));
            VWS_free(c_info);
            c_info = NULL;
            break;
        }
        c_info->no_of_items = pvr_items;
        VWSS_LOG_INFO(("Number of conflicting items : %d",no_of_items));

        for (src_idx = 0, dst_idx = 0; src_idx < no_of_items && dst_idx < pvr_items; src_idx++)
        {
            VWSS_LOG_INFO((" [getConflictInfo] src_idx[%d] content_identifier[%s] conflicting_type[%d] item_type[%d] \n",
                src_idx, conflict_items[src_idx].content_identifier,
                conflict_items[src_idx].conflicting_type, conflict_items[src_idx].item_type));

            if (!IsContentRequiredInConflictList(conflict_items[src_idx].content_identifier))
            {
                continue;
            }
            if (EOK != strcpy_s((char *)&(c_info->conflicted_items[dst_idx * MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]),
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (const char *)conflict_items[src_idx].content_identifier))
            {
                VWSS_LOG_ERROR(("strcpy_s failed for conflicted_items"));
                VWS_free(c_info->conflicted_items);
                c_info->conflicted_items = NULL;
                VWS_free(c_info);
                c_info = NULL;
                break;
            }
            dst_idx++;
        }
        *conflict_info = c_info;
    } while (0);

    VWSS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
}

static BOOLEAN IsContentRequiredInConflictList(uint8_t *content_id)
{
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    BOOLEAN content_required = FALSE;

    if (SYSTEM_STATUS_IS_OK(CU_GetContentType((UBYTE *) content_id, &content_type))
                                && (content_type == CU_CONTENT_TYPE_PVR))
    {
        content_required = TRUE;
    }
    return content_required;
}

static SYSTEM_STATUS ConflictItemsHandler(void *resp_params)
{
    SP_REF_PPM_RESPONSE *ppm_resp = (SP_REF_PPM_RESPONSE *)resp_params;
    VWS_JSON_Context_t json_resp = {};
    VWSS_SP_REQUEST_PARAMS *params = NULL;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    VWSS_LOG_FN_ENTRY();
    if (NULL != ppm_resp)
    {
        if (NULL == ppm_resp->resp_clbk_prms ||
                NULL == (params = ppm_resp->resp_clbk_prms->request_params))
        {
            VWSS_LOG_ERROR(("NULL params, can't send response"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)) ||
            NULL == ppm_resp->urcm_conflict_info ||
            NULL == ppm_resp->urcm_conflict_info->conflicted_items ||
            0 == ppm_resp->urcm_conflict_info->no_of_items)
        {
            VWS_JSON_SendHttpResponse(&(params->response_callback), params->user_data,
                                    HTTP_STATUS_CODE_500,HTTP_500_ERROR_JSON_RESP, NULL);
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = FrameConflictJSONResp(ppm_resp, &json_resp)))
        {
            if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_UTIL_FormRefErrorJson(&json_resp, sys_status)))
            {
                VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
            }
        }

        sys_status = VWSS_SP_REF_FreeREFPPMResponse(ppm_resp);
        VWSS_LOG_INFO(("VWSS_SP_REF_FreeREFPPMResponse status : %x", sys_status));
        if(!SYSTEM_STATUS_IS_OK (VWS_JSON_Context_Term(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_Context_Term Failed...."));
        }
    }
    VWSS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

static SYSTEM_STATUS FrameConflictJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("FrameConflictJSONResp conflict response type : %d ",
                                ppm_resp->resp_clbk_prms->conflict_response_type));

    json_resp->respCb   = ppm_resp->resp_clbk_prms->request_params->response_callback;
    json_resp->userData = ppm_resp->resp_clbk_prms->request_params->user_data;

    switch (ppm_resp->resp_clbk_prms->conflict_response_type)
    {
        case SP_REF_CONFLICT_RESPONSE_TYPE_CONTENT:
            sys_status = FrameConflictJSONRespContent(ppm_resp, json_resp);
            break;
        case SP_REF_CONFLICT_RESPONSE_TYPE_DEFAULT:
        case SP_REF_CONFLICT_RESPONSE_TYPE_BOOKINGS:
        default:
            VWSS_LOG_ERROR(("FrameConflictJSONResp invalid conflict response type"));
            break;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS FrameConflictJSONRespContent(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp)
{
    REF_CONTENT_INSTANCE_REQ_PARAMS ci_req_params = {0};
    UBYTE idx = 0;
    USHORT no_items = 0;
    uint8_t *conflicted_items = NULL;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("FrameConflictJSONResp VWS_JSON_StartObject failed : %x ", sys_status));
            break;
        }
        VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_409);
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp, REF_FIELD_CONFLICTS)))
        {
            VWSS_LOG_ERROR(("FrameConflictJSONResp VWS_JSON_AddItem failed : %x ", sys_status));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("FrameConflictJSONResp VWS_JSON_StartArray failed : %x ", sys_status));
            break;
        }
        conflicted_items = ppm_resp->urcm_conflict_info->conflicted_items;
        no_items = ppm_resp->urcm_conflict_info->no_of_items;
        for (idx = 0; idx < no_items; idx++)
        {
            if (0 != idx)
            {
                if (!SYSTEM_STATUS_IS_OK(sys_status=VWS_JSON_AddItem(json_resp, NULL)))
                {
                    break;
                }
            }
            ci_req_params.json_resp = json_resp;
            ci_req_params.content_instance_identifier =
                    &conflicted_items[idx * MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
            if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_GetContentInstancesEx(&ci_req_params)))
            {
                VWSS_LOG_ERROR(("FrameConflictJSONResp DPA_JSON_REF_GetContentInstancesEx failed"));
                sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
        if (idx != no_items)
        {
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray failed : %x ", sys_status));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed : %x ", sys_status));
            break;
        }
    } while (0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

