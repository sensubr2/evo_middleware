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
*  Project Name        : Data Provider Service Query
*  Task/Module Name    : DP service query
*  File Name           : dpa_json_cmdc_service.c
*  Author              : Naveen Nagendra
*  Originated          : 5-May-2015
*
*  Description         : This file handles CMDC/Services request and provide
*                        response in JSON format.
*
******************************************************************************/

#include "type.h"
#include "vws_json.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisienq.h"
#include "apisvm.h"

#include "sdbm_util.h"
#include "sdbm.h"

/* Inter module includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"

#include "locator.h"
#include "enqutils.h"

extern ULONG SDBMHELPERS_ServTypeMaskFromServType (SERVICE_TYPE service_type);

/***************Static Macros*****************************************/

#define CHECK_ERROR(status, error_param, err_msg)     \
    {\
        if (status == DP_API_STATUS_INTERNAL_SERVER_ERROR) \
        { \
            DP_LOG_ERROR(err_msg) \
            strncpy((char *)error_param, (const char*)INTERNAL_ERROR_SOURCE, INTERNAL_ERROR_SOURCE_LEN); \
            error_param[INTERNAL_ERROR_SOURCE_LEN] = '\0'; \
            break; \
        } \
        else if (status != DP_API_STATUS_OK) \
        { \
            DP_LOG_ERROR(err_msg) \
            strncpy((char *)error_param, (const char*)param_name, ((param_name_len<MAX_ERROR_LENGTH)?param_name_len:(MAX_ERROR_LENGTH-1))); \
            error_param[((param_name_len<MAX_ERROR_LENGTH)?param_name_len:(MAX_ERROR_LENGTH-1))] = '\0'; \
            break; \
        } \
    }

#define COPY_ERROR(buff, buff_len, err_str, err_len) \
    { \
        if (err_len >= buff_len) \
        { \
            strncpy((char *)buff, (const char*)err_str, (buff_len -1)); \
            buff[buff_len -1]='\0'; \
        } \
        else \
        { \
            strncpy((char *)buff, (const char*)err_str, strlen(err_str));\
            buff[err_len] = '\0';\
        }\
}


/***************Static functions Declarations*****************************/

static void CMDC_SRV_ParseQuery(DPA_SERVICE_CONTEXT *ctx);
static void CMDC_SRV_Resp(void *ptr);
static void CMDC_SRV_initJson(void *ptr);
static SYSTEM_STATUS CMDC_SRV_StartJsonResponse(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS CMDC_SRV_EndJsonResponse(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS CMDC_SRV_AddServiceRecToJSON(DPA_SERVICE_CONTEXT *ctx, SDBM_CLIENT_HANDLE* handle, SDBM_DB_TYPE* dbType, USHORT index);
static SYSTEM_STATUS CMDC_SRV_ComposeAndSendJsonError(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS CMDC_SRV_ListFromServiceID(DPA_SERVICE_CONTEXT *ctx, SDBM_CLIENT_HANDLE* handle, SDBM_DB_TYPE* dbType, UBYTE *service_list_count);
static SYSTEM_STATUS CMDC_SRV_ParseServiceID(USHORT* nw_id, USHORT* ts_id, USHORT* srv_id, UBYTE* locatorString);
static SYSTEM_STATUS CMDC_SRV_CleanupOnError(DPA_SERVICE_CONTEXT *ctx, SDBM_FILTERED_LIST *filtered_list);
static void CMDC_SRV_AddFilterParams(DPA_SERVICE_CONTEXT *ctx, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria);

/***************Global Functions Definitions*****************************************/

SYSTEM_STATUS DPA_JSON_GetServiceList(DPA_JSON_REQUEST_PARAMS *request_params)
{

    SDBM_DB_TYPE db_type = SDBM_BATDB;
    USHORT num_of_services = 0;
    SDBM_FILTERED_LIST filtered_list = {0};
    EPG_SERVICE_LIST_FILTER filter = {0};
    LIST_SORT_CRITERIA sort_criteria = {LIST_SORT_TYPE_CHANNEL_NUMBER, LIST_SORT_ORDER_ASCENDING};
    CMDC_EVENT_TIME_PERIOD window_time = {0};
    LOCATOR service_loc = {0};
    UBYTE servicelist_count = 0;

    /* SDBM Handle */
    SDBM_CLIENT_HANDLE sdbm_handle = NULL;

    SYSTEM_STATUS status = DP_API_STATUS_OK;
    STATUS sdbm_status = OK;

    UBYTE bouquetID[MAX_REGION_LENGTH] = {};

    DPA_SERVICE_CONTEXT ctx = {{0}};

    DP_DECLARE_FUNCTION("DPA_JSON_GetServiceList");
    DP_LOG_FN_ENTRY()

    ctx.request_params = request_params;
    ctx.status = DP_API_STATUS_OK;

    if (!IsValidRequest(request_params))
    {
        DP_LOG_ERROR(("IsValidRequest failed"))
        status = DP_API_STATUS_NOT_OK;
        return status;
    }

    do
    {
        /* For Schedule : Check Schedule window param*/
        if(STRNCMP(ctx.request_params->path, DPA_JSON_REQUEST_PATH_EVENT,DPA_JSON_REQUEST_PATH_EVENT_LEN))
        {
            if(!SYSTEM_STATUS_IS_OK(CMDC_SCH_GetWindow(ctx.request_params->path,&window_time)))
            {
                 ctx.status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                 COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, "Incorrect Mandatory Schedule Window",strlen("Incorrect Mandatory Schedule Window"));
                 DP_LOG_ERROR(("Schedule window Failed. status: %x", ctx.status));
                 break;
            }
        }

        /* Parse Query. */
        CMDC_SRV_ParseQuery(&ctx);
        if (!SYSTEM_STATUS_IS_OK(ctx.status))
        {
            DP_LOG_ERROR(("ParseCMDCQuery Failed. status: %x", ctx.status));
            break;
        }

        /* Determine Region/Bouquet ID */
        sprintf((char*)bouquetID,"%hu",DBM_GetBouquetId());
        DP_LOG_INFO1(("Region ID: %s", bouquetID));

        /* Validate Region ID. */
        if(!(STRCMP(bouquetID, ctx.cmdc_req.region)))
        {
            DP_LOG_INFO1(("Invalid Region ID: %s", ctx.cmdc_req.region))
            ctx.status = DP_API_STATUS_INVALID_PARAMETER;
            COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, "Incorrect Region ID",strlen("Incorrect Region ID"));
            break;
        }

        /* Acquire SDBM handle. */
        sdbm_handle = DPA_JSON_SDB_GetHandle();
        if(sdbm_handle == NULL)
        {
            DP_LOG_ERROR(("Invalid SDBM handle\n"))
            ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        else
        {
            sdbm_status = SDBM_API_GetNumOfServices(sdbm_handle, &num_of_services, db_type);
            if(sdbm_status != OK)
            {
                DP_LOG_ERROR(("SDBM_API_GetNumOfServices: status[0x%x] handle[0x%x] failed\n", sdbm_status, sdbm_handle))
                ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else if(num_of_services != 0)
            {

                DP_LOG_INFO1(("SDBM_API_GetEPGServiceInfoByIndex: No Of Services[%d] \n", num_of_services))

                filtered_list.cache_index = (USHORT*)DPA_Malloc(sizeof(USHORT) * num_of_services);

                if(filtered_list.cache_index == NULL)
                {
                    ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
                else
                {
                    filter.serv_type_mask = SERV_TYPE_MASK_UNKNOWN;
                    filter.filter_mask = DVB_SERVICE_FILTER_MASK_NONE;
                    filtered_list.num_services = num_of_services;
                }
            }
            else
            {
                DP_LOG_ERROR(("SDBM_API_GetEPGServiceInfoByIndex: No Of Services[%d]\n", num_of_services))
                ctx.status = DP_API_STATUS_NO_DATA;
                COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, "data unavailable",strlen("data unavailable"));
                break;
            }
        }

        /* Init JSON response. */
        CMDC_SRV_initJson((void *)&ctx);

    }while(0);

    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        DP_LOG_FN_EXIT(ctx.status);
        CMDC_SRV_CleanupOnError(&ctx,&filtered_list);
        return ctx.status;
    }

    /* Search based on Service ID's */
    if(ctx.cmdc_req.service_id_count > 0)
    {
        DP_LOG_INFO1(("Service List being generated based on service ID's"))
        status = CMDC_SRV_ListFromServiceID(&ctx, &sdbm_handle, &db_type, &servicelist_count);
        if(status != DP_API_STATUS_OK)
        {
            DP_LOG_ERROR(("CMDC_SRV_ListFromServiceID Failed Status[0x%x]\n",status))
        }
        /*No condition check to fix CQ 2400753  : Service info is not shown at the time of SI acquisition for CMDC schedule query*/
            ctx.cmdc_json_resp.count = servicelist_count;
    }
    else
    {
        /* skipIndex */
        USHORT i = ctx.cmdc_req.offset;
        USHORT range = 0;
        USHORT count = dp_legacy_generic_config.default_service_res_count;
        /* Add filter params to get filtered service list. */
        CMDC_SRV_AddFilterParams(&ctx, &filter, &sort_criteria);

        /* Get filtered service list. */
        sdbm_status = SDBM_API_CreateFilteredList(sdbm_handle, &filtered_list, &filter, &sort_criteria, db_type);
        if(sdbm_status != OK)
        {
            DP_LOG_ERROR(("SDBM_API_CreateFilteredList: status[0x%x] failed", sdbm_status))
            status = ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, INTERNAL_ERROR_SOURCE,strlen(INTERNAL_ERROR_SOURCE));
            goto end_response;
        }

        DP_LOG_INFO1(("SDBM_API_CreateFilteredList count: %hu Total No of services: %hu",filtered_list.num_services, num_of_services))

        ctx.cmdc_json_resp.count = filtered_list.num_services;

        /* Locator */
        if(ctx.cmdc_req.is_locator == TRUE)
        {
            USHORT original_network_id = 0;
            USHORT transport_stream_id = 0;
            USHORT service_id= 0;

            LOCATOR loc_temp = {0};
            USHORT filter_Index = 0;

            if (!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_ParseServiceID(&original_network_id, &transport_stream_id, &service_id, ctx.cmdc_req.locator)))
            {
                status = ctx.status = DP_API_STATUS_INVALID_PARAMETER;
                COPY_ERROR (ctx.error_param, MAX_ERROR_LENGTH,"locator",strlen("locator"));
                goto end_response;
            }
            else
            {
                loc_temp.loc.srv_ref.original_network_id = original_network_id;
                loc_temp.loc.srv_ref.transport_stream_id = transport_stream_id;
                loc_temp.loc.srv_ref.service_id = service_id;

                DP_LOG_INFO1(("Service ID[%X.%X.%X]",
                              loc_temp.loc.srv_ref.original_network_id,
                              loc_temp.loc.srv_ref.transport_stream_id,
                              loc_temp.loc.srv_ref.service_id))

                for(;filter_Index < filtered_list.num_services; filter_Index++)
                {
                    LOCATOR filter_loc = {0};
                    sdbm_status = SDBM_API_GetLocatorByIndex(sdbm_handle,
                                                             &filter_loc,
                                                             filtered_list.cache_index[filter_Index],
                                                             db_type);
                    if(sdbm_status != OK)
                    {
                        DP_LOG_ERROR(("SDBM_API_GetLocatorByIndex: status[0x%x] failed", sdbm_status))
                        status = ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, INTERNAL_ERROR_SOURCE,strlen(INTERNAL_ERROR_SOURCE));
                        goto end_response;
                    }
                    else
                    {
                        if((loc_temp.loc.srv_ref.original_network_id == filter_loc.loc.srv_ref.original_network_id) &&
                           (loc_temp.loc.srv_ref.transport_stream_id == filter_loc.loc.srv_ref.transport_stream_id) &&
                           (loc_temp.loc.srv_ref.service_id == filter_loc.loc.srv_ref.service_id))
                        {
                            i = i + filter_Index; /*located service should be included in response*/
                            break;
                        }
                    }
                }

                if(filter_Index == filtered_list.num_services)
                {
                   /*No data if passed locator not in filtered list*/
                   status = ctx.status = DP_API_STATUS_NO_DATA;
                   COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, JSON_ERROR_DESC_DATA_UNAVAILABLE,strlen(JSON_ERROR_DESC_DATA_UNAVAILABLE));
                   goto end_response;
                }
            }
        }

        if(ctx.cmdc_req.count == 0)
        {
            range = i + count;
            if(range > filtered_list.num_services)
            {
                range = filtered_list.num_services ;
            }
        }
        else
        {
            range = i + ctx.cmdc_req.count;

            if(range > filtered_list.num_services)
            {
                range = filtered_list.num_services ;
            }
        }

        for(; i < range; i++)
        {
            status = CMDC_SRV_AddServiceRecToJSON(&ctx, &sdbm_handle, &db_type, filtered_list.cache_index[i]);

            /*For Schedule : get the content for each service*/
            if(STRNCMP(ctx.request_params->path, DPA_JSON_REQUEST_PATH_EVENT,DPA_JSON_REQUEST_PATH_EVENT_LEN) && status == DP_API_STATUS_OK)
            {
                sdbm_status = SDBM_API_GetLocatorByIndex(sdbm_handle,
                                                         &service_loc,
                                                         filtered_list.cache_index[i],
                                                         db_type);
                if(sdbm_status != OK)
                {
                   DP_LOG_ERROR(("SDBM_API_GetLocatorByIndex: status[0x%x] failed", sdbm_status))
                   status = ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                   COPY_ERROR(ctx.error_param, MAX_ERROR_LENGTH, INTERNAL_ERROR_SOURCE,strlen(INTERNAL_ERROR_SOURCE));
                   goto end_response;
                }
                else
                {
                    status = CMDC_SCH_GetContent(&ctx,service_loc.loc.srv_ref);
                }
            }


            if(status != DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("CMDC_SRV_AddServiceRecToJSON Failed Status[0x%x]\n",status))
            }
        }
    }

end_response:

    CMDC_SRV_Resp((void *)&ctx);

    FreeAllocatedMemoryForParsing(&ctx.cmdc_req);
    ctx.status = TermJSONResponse(&ctx.json_resp);

    /* Delete the cache index. */
    DPA_Free(filtered_list.cache_index);

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_SRV_ParseServiceID(USHORT* nw_id, USHORT* ts_id, USHORT* srv_id, UBYTE* locatorString)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE temp_str[MAX_DEF_STRING_LENGTH] = {0};
    UBYTE src_index = 0;
    UBYTE str_index = 0;

    DP_DECLARE_FUNCTION("CMDC_SRV_ParseServiceID");
    DP_LOG_FN_ENTRY()

    if ( (nw_id == NULL) || (ts_id == NULL) || (srv_id == NULL) || (locatorString == NULL) )
    {
        status = DP_API_STATUS_NOT_OK;

        DP_LOG_ERROR(("Invalid Parameters."))

        DP_LOG_FN_EXIT(status)
        return status;
    }

    DP_LOG_INFO1(("Locator: %s", locatorString))

    if(STRNCMP(locatorString, DVB_SERVICE, strlen(DVB_SERVICE)))
    {
        str_index = strlen(DVB_SERVICE);

        /* Original Network ID. */
        src_index = DPA_JSON_UTIL_GetWordFromPath(locatorString + str_index,
                                      temp_str, DOT_DELIMITER);
        str_index += src_index;

        sscanf((const char*)temp_str,"%hx",nw_id);

        /* Transport stream ID. */
        src_index = DPA_JSON_UTIL_GetWordFromPath(locatorString + str_index,
                                      temp_str, DOT_DELIMITER);
        str_index += src_index;

        sscanf((const char*)temp_str,"%hx",ts_id);

        /* Service ID. */
        src_index = DPA_JSON_UTIL_GetWordFromPath(locatorString + str_index,
                                      temp_str, DOT_DELIMITER);
        str_index += src_index;

        sscanf((const char*)temp_str,"%hx",srv_id);

        DP_LOG_INFO1(("NW ID: %hu TS ID: %hu SRV ID: %hu", *nw_id, *ts_id, *srv_id))
    }
    else
    {
        status = DP_API_STATUS_NOT_OK;
    }

    DP_LOG_FN_EXIT(status)
    return status;
}

SYSTEM_STATUS CMDC_SRV_ListFromServiceID(DPA_SERVICE_CONTEXT *ctx, SDBM_CLIENT_HANDLE* handle, SDBM_DB_TYPE* dbType, UBYTE *service_list_count)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    STATUS sdbm_status = ERROR;
    UBYTE srv_index = 0;
    USHORT offset = 0; /* skipIndex is not supported for serviceList so not considering ctx.cmdc_req.offset */
    USHORT range = 0;
    USHORT count = dp_legacy_generic_config.default_service_res_count;

    DP_DECLARE_FUNCTION("CMDC_SRV_ListFromServiceID");
    DP_LOG_FN_ENTRY()

    *service_list_count = 0;

    if(ctx->cmdc_req.count == 0)
    {
        range = offset + count;
    }
    else
    {
        range = offset + ctx->cmdc_req.count;
    }

    if(range > ctx->cmdc_req.service_id_count)
    {
        range = ctx->cmdc_req.service_id_count;
    }

    for(;srv_index < ctx->cmdc_req.service_id_count; srv_index++)
    {
        USHORT original_network_id = 0;
        USHORT transport_stream_id = 0;
        USHORT service_id = 0;
        BOOLEAN ch_found = FALSE;
        USHORT rec_index = 0;
        LOCATOR loc_temp = {0};

        DP_LOG_INFO1(("Srv-ID[%u] %s \n", srv_index, ctx->cmdc_req.service_ids[srv_index]))

        if (!SYSTEM_STATUS_IS_OK(CMDC_SRV_ParseServiceID(&original_network_id, &transport_stream_id, &service_id, ctx->cmdc_req.service_ids[srv_index])))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            ctx->status = DP_API_STATUS_INVALID_PARAMETER;
            COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH,"serviceList",strlen("serviceList"));
            break;
        }
        else
        {
            loc_temp.loc.srv_ref.original_network_id = original_network_id;
            loc_temp.loc.srv_ref.transport_stream_id = transport_stream_id;
            loc_temp.loc.srv_ref.service_id = service_id;

            DP_LOG_INFO1(("Service ID[%X.%X.%X]",
                          loc_temp.loc.srv_ref.original_network_id,
                          loc_temp.loc.srv_ref.transport_stream_id,
                          loc_temp.loc.srv_ref.service_id))

            sdbm_status = SDBM_API_IsServiceRefIsInDb(*handle, &loc_temp, &ch_found, &rec_index, *dbType);
            if((ch_found == TRUE) && (sdbm_status == OK))
            {
                *service_list_count += 1;
                if(*service_list_count <= range)
                {
                    status = CMDC_SRV_AddServiceRecToJSON(ctx, handle, dbType, rec_index);
                    /*For Schedule : get the content for each service*/
                    if(STRNCMP(ctx->request_params->path, DPA_JSON_REQUEST_PATH_EVENT,DPA_JSON_REQUEST_PATH_EVENT_LEN) && status == DP_API_STATUS_OK)
                    {
                        status = CMDC_SCH_GetContent(ctx,loc_temp.loc.srv_ref);
                    }
                    if(status != DP_API_STATUS_OK)
                    {
                        DP_LOG_ERROR(("CMDC_SRV_AddServiceRecToJSON Failed Status[0x%x]\n",status))
                    }
                }
            }
            else
            {
                if(sdbm_status != OK)
                {
                    DP_LOG_ERROR(("SDBM_API_IsServiceRefIsInDb Failed Status[0x%x]\n",sdbm_status))
                }
                else if(ch_found == FALSE)
                {
                    DP_LOG_INFO1(("Service not found"))
                }
            }
        }
    }

    if (*service_list_count == 0 && SYSTEM_STATUS_IS_OK(ctx->status))
    {
        status = ctx->status = DP_API_STATUS_NO_DATA;
        strcpy((char *)ctx->error_param, (const char*)INTERNAL_ERROR_SOURCE);
    }

    DP_LOG_FN_EXIT(status)
    return status;
}

SYSTEM_STATUS DPA_JSON_GetServiceIdFromQuery(CMDC_REQUEST *cmdc_req)
{
    UBYTE *temp_buff = NULL;
    USHORT serv_id_array_index = 0, src_index = 0, str_index = 0;
    UBYTE temp_str[MAX_DEF_STRING_LENGTH] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("DPA_JSON_GetServiceIdFromQuery");
    DP_LOG_FN_ENTRY()

    if (cmdc_req == NULL)
    {
        status = DP_API_STATUS_NOT_OK;
        DP_LOG_ERROR(("DPA_JSON_GetServiceIdFromQuery Failed Status[0x%x]\n",status))
    }
    else
    {
        DP_LOG_INFO1(("DPA_JSON_GetServiceIdFromQuery Parse -> Service List [%s] \n",
            cmdc_req->service_id_list))

        temp_buff = cmdc_req->service_id_list;

        while ((src_index = DPA_JSON_UTIL_GetWordFromPath(temp_buff+str_index, temp_str, COMMA_DELIMITER)))
        {
            strcpy((char *)cmdc_req->service_ids[serv_id_array_index], (const char*)temp_str);
            DP_LOG_INFO1(("DPA_JSON_GetServiceIdFromQuery: Srv-ID[%u] %s \n", serv_id_array_index, cmdc_req->service_ids[serv_id_array_index]))

            serv_id_array_index++;
            str_index += src_index;
            cmdc_req->service_id_count++;
            if(cmdc_req->service_id_count == MAX_SERVICE_IDS_IN_SERVICELIST)
                break;
        }
    }

    DP_LOG_FN_EXIT(status)
    return status;
}

static void CMDC_SRV_ParseQuery(DPA_SERVICE_CONTEXT *ctx)
{
    USHORT  param_name_len  = 0;
    USHORT  param_value_len = 0;
    USHORT  query_offset = 0;
    USHORT  query_length = 0;
    const UBYTE *param_name = NULL;
    const UBYTE *req_param_value = NULL;
    UBYTE *param_value = NULL;

    CMDC_REST_QUERY_PARAM_TYPE param_type = CMDC_REST_QUERY_PARAM_UNDEF;

    DP_DECLARE_FUNCTION("CMDC_SRV_ParseQuery");
    DP_LOG_FN_ENTRY()

    if(ctx == NULL)
    {
        DP_LOG_ERROR(("CMDC_SRV_ParseQuery: No Request Query :("))
        DP_LOG_FN_EXIT(DP_API_STATUS_NOT_OK);
        return;
    }

    /* Setting some default values */
    memset((void *)&ctx->cmdc_req, 0, sizeof(ctx->cmdc_req));
    ctx->cmdc_req.direction = CMDC_SORT_DIR_ASC;
    ctx->cmdc_req.sort_order.sort_dir = CMDC_SORT_DIR_ASC;
    ctx->cmdc_req.is_genre = FALSE;

    if (!ctx->request_params->query || !ctx->request_params->query_length)
    {
        DP_LOG_ERROR(("CMDC_SRV_ParseQuery: Invalid Request Query :("))
        ctx->status = DP_API_STATUS_INVALID_PARAMETER;
        COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, "Invalid HTTP CMDC Service Request",
                    strlen("Invalid HTTP CMDC Service Request"));
        DP_LOG_FN_EXIT(ctx->status);
        return;
    }

    query_length = ctx->request_params->query_length;

    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, query_length, &query_offset, &param_name,
            &param_name_len, &req_param_value, &param_value_len);

        DP_LOG_INFO1(("CMDC_SRV_ParseQuery: Process parameter : len=%u name=\"%s\" \n"
            "value_len=%u value=\"%s\" \n", param_name_len, param_name, param_value_len, req_param_value))

        if ((!param_name) || (!req_param_value) || !(param_value_len) || !(param_name_len))
        {
            ctx->status = DP_API_STATUS_INVALID_PARAMETER;
            CHECK_ERROR(ctx->status, ctx->error_param, ("Unsupported parameter len=%d, name=\"NULL\"",
                param_name_len));
            /* CHECK_ERROR will break from here. */
        }

        param_value = (UBYTE *)DPA_Malloc(param_value_len);

        if(param_value == NULL)
        {
            DP_LOG_ERROR(("CMDC_SRV_ParseQuery: DPA_Malloc Failed "))
            ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, INTERNAL_ERROR_SOURCE, strlen(INTERNAL_ERROR_SOURCE));
            DP_LOG_FN_EXIT(ctx->status);
            return;
        }

        strncpy((char*)(param_value), (const char*)req_param_value,param_value_len);

        if (!(param_value = UnescapeString(param_value, &param_value_len)))
        {
            DP_LOG_ERROR(("CMDC_SRV_ParseQuery: UnescapeString Failed "))
            ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

            COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, INTERNAL_ERROR_SOURCE,
                    strlen(INTERNAL_ERROR_SOURCE));
            DP_LOG_FN_EXIT(ctx->status);
            return;
        }

        DP_LOG_INFO1(("CMDC_SRV_ParseQuery: Process parameter after UnescapeString: len=%u name=\"%s\" \n"
            "value_len=%u value=\"%s\" \n", param_name_len, param_name, param_value_len, param_value))

        /* parameter - locator */
        if (IS_PARAM_PRESENT(param_name, PARAM_LOCATOR, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR);
                if(param_value_len > MAX_DEF_STRING_LENGTH)
                {
                    ctx->cmdc_req.is_locator = FALSE;
                    ctx->status = DP_API_STATUS_MAX_LIMIT_REACHED;
                    CHECK_ERROR(ctx->status, ctx->error_param, ("ParseCMDCQuery: Parse Locator Failed "));
                }
                else
                {
                    strncpy((char *)ctx->cmdc_req.locator, (const char*)param_value, param_value_len);
                    ctx->cmdc_req.is_locator = TRUE;
                    DP_LOG_INFO1(("Locator: %s",ctx->cmdc_req.locator))
                }
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: locator parameter being repeated. "));
            }
        }

        /* parameter - skipIndex */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SKIP_INDEX, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX);

                if (DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(param_value,param_value_len, &ctx->cmdc_req.offset) != DP_API_STATUS_OK)
                {
                    ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                    CHECK_ERROR(ctx->status, ctx->error_param, ("ParseCMDCQuery: Parse SkipIndex Failed "));
                }
                ctx->cmdc_json_resp.skip_index = (SHORT)ctx->cmdc_req.offset;
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: skipIndex parameter being repeated. "));
            }
        }

        /* parameter - count */
        else if (IS_PARAM_PRESENT(param_name, PARAM_COUNT, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_COUNT))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_COUNT);

                if (DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(param_value,param_value_len, &ctx->cmdc_req.count) != DP_API_STATUS_OK)
                {
                    ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                    CHECK_ERROR(ctx->status, ctx->error_param, ("ParseCMDCQuery: Parse Count Failed "));
                }
                ctx->cmdc_req.count = (ctx->cmdc_req.count>dp_legacy_generic_config.default_service_res_count)?
                                                dp_legacy_generic_config.default_service_res_count:ctx->cmdc_req.count;
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: count parameter being repeated. "));
            }
        }
        /* parameter - sort */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SORT, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SORT))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SORT);
                ctx->status = ParseSortType(param_value, param_value_len, &ctx->cmdc_req.sort_order);
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Parse Sort Failed "));
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: sort parameter being repeated. "));
            }
        }
        /* parameter - direction */
        else if (IS_PARAM_PRESENT(param_name, PARAM_DIRECTION, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_DIRECTION))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_DIRECTION);
                ctx->status = ParseDirectionParam(param_value, param_value_len, &ctx->cmdc_req.direction);
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Parse Direction Failed "));
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: direction parameter being repeated. "));
            }
        }
        /* parameter - search criteria */
        else if ((IS_PARAM_PRESENT(param_name, PARAM_SEARCH_Q, param_name_len)) ||
                 (IS_PARAM_PRESENT(param_name, PARAM_SEARCH_CRITERION, param_name_len)))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SEARCH_CRITERION))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SEARCH_CRITERION);
                strncpy((char *)ctx->cmdc_req.search_criteria.search_type, (const char*)param_name, param_name_len);
                ctx->cmdc_req.search_criteria.search_type[param_name_len]= '\0';

                ctx->status = ParseSearchCriteriaParameter(ctx->request_params->path, param_value, param_value_len,
                    &(ctx->cmdc_req.search_criteria));
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Parse Search Failed "));
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: searchCriterion parameter being repeated. "));
            }
        }
        /* parameter - filter */
        else if (IS_PARAM_PRESENT(param_name, PARAM_FILTER, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_FILTER))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_FILTER);
            }
            ctx->status = ParseRequestFilterParameters(param_value, param_value_len, &ctx->cmdc_req);
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Parse Filter Failed "));
        }
        /* parameter - region */
        else if (IS_PARAM_PRESENT(param_name, PARAM_REGION, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION);
                ctx->status = ParseRegionParam(param_value, param_value_len,&(ctx->cmdc_req.region));
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Parse Region Failed "));
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Region parameter being repeated. "));
            }
        }
        /* parameter - serviceList */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SERVICE_LIST, param_name_len))
        {
            if(!IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST))
            {
                SET_QUERY_PARAM(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST);
                ctx->status  = ParseServiceListToQuery(param_value, param_value_len,
                    &(ctx->cmdc_req.service_id_list));

                if(ctx->status == DP_API_STATUS_OK )
                {
                    DPA_JSON_GetServiceIdFromQuery(&ctx->cmdc_req);
                }
                CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Parse Service List Failed "));
            }
            else
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                    CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: serviceList parameter being repeated. "));
            }
        }
        else
        {
            ctx->status = DP_API_STATUS_INVALID_PARAMETER;
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDC_SRV_ParseQuery: Unsupported"
                "parameter with values len=%d, name=\"%s\"", param_name_len, param_name));
        }
        DPA_Free(param_value);
   } while (query_offset+1 < query_length);


    if (param_type == CMDC_REST_QUERY_PARAM_UNDEF)
    {
        ctx->status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, "no parameters inputted",strlen("no parameters inputted"));
    }
    else if(ctx->status == DP_API_STATUS_OK )
    {
        /* Check for mandatory parameters */
        if (ctx->cmdc_req.region == NULL)
        {
            DP_LOG_ERROR(("ParseCMDCQuery: Region Param Missing "))
            strcpy((char *)ctx->error_param, (const char *)PARAM_REGION);
            ctx->status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        }
        else if((IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST))&&
                (IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR) ||
                 IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX) ||
                 IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SEARCH_CRITERION) ||
                 IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_FILTER) ||
                 IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_DIRECTION)||
                 IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SORT)))
        {
                /* Throwing error for serviceList combination other than count*/
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, "serviceList with unsupported params",strlen("serviceList with unsupported params"));
        }
        else if(IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX) && !IS_QUERY_PARAM_SET(param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
        {
            /* Throwing error for skipIndex without locator*/
            ctx->status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, "mandatory locator parameter missing",strlen("mandatory locator parameter missing"));
        }
    }

    DP_LOG_FN_EXIT(ctx->status);
}


static void CMDC_SRV_initJson(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DP_DECLARE_FUNCTION("CMDC_SRV_initJson");
    DP_LOG_FN_ENTRY()

    if (!SYSTEM_STATUS_IS_OK(ctx->status = InitJSONResponse(&ctx->json_resp, ctx->request_params)))
    {
        DP_LOG_ERROR(("CMDC_SRV_initJson: InitJSONResponse Failed "))
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx->status = CMDC_SRV_StartJsonResponse(ctx)))
    {
        DP_LOG_ERROR(("CMDC_SRV_initJson: CMDC_SRV_StartJsonResponse Failed "))
    }
}


static void CMDC_SRV_Resp(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DP_DECLARE_FUNCTION("CMDC_SRV_Resp");
    DP_LOG_FN_ENTRY()

    /* There is an error found during query parsing or fetching data */
    if (!SYSTEM_STATUS_IS_OK(ctx->status))
    {
        DP_LOG_INFO1(("Error found during query parsing or fetching data"))
        CMDC_SRV_ComposeAndSendJsonError(ctx);
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(ctx->status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndArray: VWSS_JSON_EndArray Failed"))
        }
        else if (!SYSTEM_STATUS_IS_OK(ctx->status = CMDC_SRV_EndJsonResponse(ctx)))
        {
            DP_LOG_ERROR(("CMDC_SRV_EndJsonResponse Failed :status [0X%x]",
                ctx->status))
        }

        if (!SYSTEM_STATUS_IS_OK(ctx->status))
        {
            /* In case there is an error while finalizing response */
            DP_LOG_INFO1(("Error found during while finalizing response"))
            CMDC_SRV_ComposeAndSendJsonError(ctx);
        }
    }

    DP_LOG_INFO1(("\n CMDC JSON RESPONSE:\n %s \n\n",
        ctx->json_resp.buffer? ctx->json_resp.buffer: "NULL Response"))

    DP_LOG_FN_EXIT(ctx->status)
}


static SYSTEM_STATUS CMDC_SRV_StartJsonResponse(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("CMDC_SRV_StartJsonResponse");
    DP_LOG_FN_ENTRY()

    if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_StartObject(&ctx->json_resp))))
    {
        DP_LOG_ERROR(("CMDC_SRV_StartJsonResponse: VWS_JSON_StartObject Failed "))
    }
    else if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_ITEM_CMDC))))
    {
        DP_LOG_ERROR(("CMDC_SRV_StartJsonResponse: VWS_JSON_AddItem Failed "))
    }
    else if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_StartArray(&ctx->json_resp))))
    {
        DP_LOG_ERROR(("CMDC_SRV_StartJsonResponse: VWS_JSON_StartArray Failed "))
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DP_LOG_ERROR(("CMDC_SRV_StartJsonResponse: 0x:%x", status))
        status = ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        strcpy((char *)ctx->error_param, (const char*)INTERNAL_ERROR_SOURCE);
    }

    DP_LOG_FN_EXIT(status)
    return status;
}

static SYSTEM_STATUS CMDC_SRV_EndJsonResponse(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t *json_resp = &ctx->json_resp;

    DP_DECLARE_FUNCTION("CMDC_SRV_EndJsonResponse");
    DP_LOG_FN_ENTRY()

    /* Check if data is found, else send EDataUnavailable as JSON error */
    if (ctx->cmdc_json_resp.count)
    {
        if (!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_Format_Common_Header_To_JSON(json_resp,
                        ctx->cmdc_json_resp.count))))
        {
            DP_LOG_ERROR(("CMDC_SRV_EndJsonResponse: VWS_Format_Common_Header_To_JSON Failed "))
        }
        else if (!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_Format_CMDC_Error_To_JSON(json_resp, NULL, NULL))))
        {
            DP_LOG_ERROR(("CMDC_SRV_EndJsonResponse: VWS_Format_CMDC_Error_To_JSON Failed "))
        }
        else if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_EndObject(json_resp))))
        {
            DP_LOG_ERROR(("CMDC_SRV_EndJsonResponse: VWS_JSON_EndObject Failed "))
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_SUCCESS);

            if(!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_CheckJSONError(VWS_JSON_Flush_Buffer(json_resp, TRUE))))
            {
                DP_LOG_ERROR(("VWS_JSON_Flush_Buffer Failed "))
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            status = ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy((char *)ctx->error_param, (const char*)INTERNAL_ERROR_SOURCE);
        }
    }
    else
    {
        status = ctx->status = DP_API_STATUS_NO_DATA;
        strcpy((char *)ctx->error_param, (const char*)INTERNAL_ERROR_SOURCE);
    }

    DP_LOG_FN_EXIT(status)
    return status;
}

static SYSTEM_STATUS CMDC_SRV_ComposeAndSendJsonError(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("CMDC_SRV_ComposeAndSendJsonError");
    DP_LOG_FN_ENTRY()

    /* Check if buffer is filled, if yes clear the json buffer */
    if(ctx->json_resp.buffer)
    {
        status = CMDC_SRV_CheckJSONError(VWS_JSON_Clear_Buffer(&ctx->json_resp));
    }
    else
    {
        DP_LOG_INFO1(("InitJSONResponse for CMDC_SRV_ComposeAndSendJsonError"))
        /* Create and Init context for composing error response */
        status = InitJSONResponse(&ctx->json_resp, ctx->request_params);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (ctx->error_param[0] == '\0')
        {
            /* An Error has found but not the description, hence update it properly */
            ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy((char *)ctx->error_param, (const char*)INTERNAL_ERROR_SOURCE);
        }
        status = CMDC_SRV_CheckJSONError(DPA_JSON_CMDC_ComposeJsonError(&ctx->json_resp, ctx->status, ctx->error_param));
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_Context_Term(&ctx->json_resp));
    }

    DP_LOG_FN_EXIT(ctx->status)
    return status;
}

static SYSTEM_STATUS CMDC_SRV_AddServiceRecToJSON(DPA_SERVICE_CONTEXT *ctx, SDBM_CLIENT_HANDLE* handle, SDBM_DB_TYPE* dbType, USHORT rec_index)
{
    VWS_JSON_Context_t *json = &ctx->json_resp;

    SYSTEM_STATUS status = DP_API_STATUS_OK;

    EPG_SERVICE_INFO epg_serv_info;
    DVB_SERVICE_INFO dvb_serv_info;
    EXTENDED_DVB_SERVICE_INFO ext_serv_info;

    UBYTE text[MAX_DEF_STRING_LENGTH];
    ext_serv_info.provider = NULL;
    ext_serv_info.title = text;
    ext_serv_info.title_length = MAX_DEF_STRING_LENGTH;

    char buffer[MAX_LOCATOR_STRING_LENGTH];

    DP_DECLARE_FUNCTION("CMDC_SRV_AddServiceRecToJSON");
    DP_LOG_FN_ENTRY();

    /* Get EPG Service Info. */
    if(SDBM_API_GetEPGServiceInfoByIndex(*handle, &epg_serv_info, rec_index, *dbType) != OK)
    {
        DP_LOG_ERROR(("SDBM_API_GetEPGServiceInfoByIndex failed."))
        ctx->status = status = DP_API_STATUS_NOT_OK;
        return status;
    }

    /* Get DVB Service Info. */
    if(SDBM_API_GetDvbServiceInfoByIndex(&dvb_serv_info, rec_index, *dbType) != OK)
    {
        DP_LOG_ERROR(("SDBM_API_GetDvbServiceInfoByIndex failed."))
        ctx->status = status = DP_API_STATUS_NOT_OK;
        return status;
    }

    /* Get DVB Extended Info. */
    if(SDBM_API_GetDVBServiceExtendedInfoByLocator(*handle, &ext_serv_info, &epg_serv_info.serv_locator, *dbType) != OK)
    {
        DP_LOG_ERROR(("SDBM_API_GetDVBServiceExtendedInfoByLocator failed."))
        ctx->status = status = DP_API_STATUS_NOT_OK;
        return status;
    }

    /* If the object is not the first item add a delimiter. */
    if(!json->firstItem)
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddDelimiter(json));

    /* Start Object */
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_StartObject(json));

    /* ID */
    if(epg_serv_info.serv_locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)
    {
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_ID));

        sprintf(buffer,"%s%04X.%04X.%04X",
                       DVB_SERVICE,
                       epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                       epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                       epg_serv_info.serv_locator.loc.srv_ref.service_id);
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, buffer));
    }


    /* Name */
    status |= CMDC_SRV_CheckJSONError(VWS_Handle_Conversions(json, JSON_FIELD_NAME, (const char*)ext_serv_info.title,CONVERSION_TYPE_DVB_STRING_TO_JSON));

    /* Logical channel number */
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_LOGICALCHANNELNUMBER));
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddUint32(json, epg_serv_info.actual_channel_num));

    /* Channel DVB Triplet */
    if(epg_serv_info.serv_locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)
    {
        sprintf(buffer,"%s%04X.%04X.%04X",
                       DVB_SERVICE,
                       epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                       epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                       epg_serv_info.serv_locator.loc.srv_ref.service_id);
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_CHANNEL));
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, buffer));
    }

    /* Running status */
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_RUNNINGSTATUS));

    if(SDBM_API_GetServiceStatusByIndex(rec_index, *dbType))
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddBool(json, true));
    else
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddBool(json, false));

    /* scheduleAvailable */
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_SCHEDULEAVAILABLE));
    if(epg_serv_info.serv_info.eitsc_flag == TRUE)
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddBool(json, true));
    else
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddBool(json, false));

    /* Now next available */
    status = CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_NOWNEXTAVAILABLE));
    if(epg_serv_info.serv_info.eitpf_flag == TRUE)
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddBool(json, true));
    else
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddBool(json, false));

    /* Locator */
    if(epg_serv_info.serv_locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)
    {
        sprintf(buffer,"%s%04X.%04X.%04X",
                       DVB_SERVICE,
                       epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                       epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                       epg_serv_info.serv_locator.loc.srv_ref.service_id);
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_LOCATOR));
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, buffer));
    }

    /* Service type */
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_TYPE));
    sprintf(buffer, "%u", epg_serv_info.serv_type);
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, buffer));

    /* Genre Array */
    if(epg_serv_info.service_genre.genre_list_size > 0)
    {
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_GENRES));
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_StartArray(json));

        USHORT i = 0;
        for(; i < epg_serv_info.service_genre.genre_list_size; i++)
        {
            if(!json->firstItem)
            {
                status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddDelimiter(json));
            }

            status |= CMDC_SRV_CheckJSONError(VWS_JSON_StartObject(json));
                /* Genre ID */
                status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_ID));
                status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddUint32(json, epg_serv_info.service_genre.genre_list[i]));

            status |= CMDC_SRV_CheckJSONError(VWS_JSON_EndObject(json));
        }

        status |= CMDC_SRV_CheckJSONError(VWS_JSON_EndArray(json));
    }
    /* Genre Array */


    /* serviceDeliveries */
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, "serviceDeliveries"));
    status |= CMDC_SRV_CheckJSONError(VWS_JSON_StartObject(json));

        /* serviceDelivery type */
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(json, JSON_FIELD_TYPE));
        if(epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_NONE)
            status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, ""));
        else if(epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_SAT)
            status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, "satellite"));
        else if(epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_CABLE)
            status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, "cable"));
        else if(epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP)
            status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddString(json, "abr"));

    status |= CMDC_SRV_CheckJSONError(VWS_JSON_EndObject(json));
    /* serviceDeliveries */
    /*For Schedule : do not put end object*/
    if (!STRNCMP(ctx->request_params->path, DPA_JSON_REQUEST_PATH_EVENT,DPA_JSON_REQUEST_PATH_EVENT_LEN))
    {
        /* End Object for services*/
        status |= CMDC_SRV_CheckJSONError(VWS_JSON_EndObject(json));
    }

    ctx->status = status;

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_SRV_CleanupOnError(DPA_SERVICE_CONTEXT *ctx, SDBM_FILTERED_LIST *filtered_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("CMDC_SRV_CleanupOnError");
    DP_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = CMDC_SRV_ComposeAndSendJsonError(ctx)))
    {
         DP_LOG_ERROR(("CMDC_SRV_ComposeAndSendJsonError Failed. ststus 0x%x", status))
         return_status |= status;
    }

    if (!SYSTEM_STATUS_IS_OK(status = TermJSONResponse(&ctx->json_resp)))
    {
         DP_LOG_ERROR(("TermJSONResponse Failed."))
         return_status |= status;
    }

    if (!SYSTEM_STATUS_IS_OK(status = FreeAllocatedMemoryForParsing(&ctx->cmdc_req)))
    {
        DP_LOG_ERROR(("FreeAllocatedMemoryForParsing Failed."))
        return_status |= status;
    }

    if (filtered_list->cache_index)
    {
       DPA_Free(filtered_list->cache_index);
    }

    DP_LOG_FN_EXIT(return_status);
    return return_status;

}


static void CMDC_SRV_AddFilterParams(DPA_SERVICE_CONTEXT *ctx, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria)
{

    USHORT filter_index = 0;
    CMDC_SERVICE_GENRE_INFO_ID_LIST* genreList = NULL;
    CMDC_SERVICE_TYPE_INFO_LIST* typeList = NULL;
    USHORT genre_index = 0;
    USHORT type_index = 0;

    DP_DECLARE_FUNCTION("CMDC_SRV_AddFilterParam");
    DP_LOG_FN_ENTRY();

    if(ctx->cmdc_req.filter_count > 0)
    {
        DP_LOG_INFO1(("Service list search based on filter Count: %hu",ctx->cmdc_req.filter_count))

        for(; filter_index < ctx->cmdc_req.filter_count; filter_index++)
        {
            if(ctx->cmdc_req.filters[filter_index].tag == CMDC_REQUEST_FILTER_SERVICE_GENRE)
            {
                genreList = &ctx->cmdc_req.filters[filter_index].filter.genre_list_type;

                DP_LOG_INFO1(("Service list search based on genre count: %hu",genreList->genre_type_count))

                for(;genre_index < genreList->genre_type_count; genre_index++)
                {
                    filter->service_genre_info.genre_list[genre_index] = genreList->genre_list[genre_index];
                }

                filter->service_genre_info.genre_list_size = genreList->genre_type_count;
                filter->filter_mask |= DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY;
            }
            else if(ctx->cmdc_req.filters[filter_index].tag == CMDC_REQUEST_FILTER_SERVICE_TYPE)
            {
                typeList = &ctx->cmdc_req.filters[filter_index].filter.service_type_info;
                DP_LOG_INFO1(("Service list search based on type count: %hu",typeList->service_type_count))

                for(;type_index < typeList->service_type_count; type_index++)
                {
                    filter->serv_type_mask |= SDBMHELPERS_ServTypeMaskFromServType((SERVICE_TYPE)typeList->service_type[type_index]);
                }

                filter->filter_mask |= DVB_SERVICE_FILTER_MASK_SERVICE_TYPE;
            }
        }
    }

    /* SearchCriterion */
    if(ctx->cmdc_req.search_criteria.parameter_value!= NULL)
    {
        DP_LOG_INFO1(("Service list search based on Seacrh criterion"))
        strcpy((char*)filter->search_string, (const char*)ctx->cmdc_req.search_criteria.parameter_value);
        filter->filter_mask |= DVB_SERVICE_FILTER_MASK_STRING_TYPE;
        filter->string_search_criteria = (USHORT)START_WITH;
    }

    /* Direction */
    if(ctx->cmdc_req.sort_order.sort_dir != CMDC_SORT_DIR_UNDEF)
    {
        if((ctx->cmdc_req.sort_order.sort_dir == CMDC_SORT_DIR_ASC) ||
           (ctx->cmdc_req.sort_order.sort_dir == CMDC_SORT_DIR_DEC) ||
           (ctx->cmdc_req.sort_order.sort_dir == CMDC_SORT_DIR_LASTVALUE))
        {
            /* Default sort order is forward or ascending. */
            sort_criteria->order = LIST_SORT_ORDER_ASCENDING;

            DP_LOG_INFO1(("Setting sort order or direction to ascending or forward."))
        }
    }
    else
    {
        /* Default sort direction if forward or ascending. */
        sort_criteria->order = LIST_SORT_ORDER_ASCENDING;
        DP_LOG_INFO1(("Default sort order or direction is ascending or forward."))
    }
}


