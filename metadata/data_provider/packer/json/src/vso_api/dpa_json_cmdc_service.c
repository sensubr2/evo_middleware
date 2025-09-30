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
*  Author              : Nitin Soni
*  Originated          : 23-Jun-2014
*
*  Description         : This file handles CMDC/Services request and provide
*                        response in JSON format.
*
******************************************************************************/
#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "sqlite3.h"
#include "metadata_types.h"
#include "vws_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)
#define DIAG_LOG_ERROR(x, y)

#else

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
#include "sqlite3.h"
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "istorage.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vws_json.h"
#include "vwss_transcoder.h"

#include "dp_common.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"

/* Inter module includes */
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "dp_internal.h"
#include "dpa_json_internal.h"

#endif /* METADATA_SIMULATOR */

/***************Static Macros*****************************************/

#define CHECK_ERROR(status, error_param, err_msg)     \
    {\
        if (status == DP_API_STATUS_INTERNAL_SERVER_ERROR) \
        { \
            DIAG_LOG_ERROR(g_dp_diag_segment_id, err_msg); \
            strncpy(error_param,INTERNAL_ERROR_SOURCE,INTERNAL_ERROR_SOURCE_LEN); \
            error_param[INTERNAL_ERROR_SOURCE_LEN] = '\0'; \
            break; \
        } \
        else if (status != DP_API_STATUS_OK) \
        { \
            DIAG_LOG_ERROR(g_dp_diag_segment_id, err_msg); \
            strncpy(error_param,param_name,param_name_len); \
            error_param[param_name_len] = '\0'; \
            break; \
        } \
    }

#define COPY_ERROR(buff, buff_len, err_str, err_len) \
    { \
        if (err_len >= buff_len) \
        { \
            strncpy(buff, err_str, (buff_len -1)); \
            buff[buff_len -1]='\0'; \
        } \
        else \
        { \
            strncpy(buff,err_str, strlen(err_str));\
            buff[err_len] = '\0';\
        }\
}

#define VWS_JSON_BUFFER_HEADROOM   1024u

#define JSON_RESP_FLUSH(json, len)   if (json->offset + len > json->bufSize - VWS_JSON_BUFFER_HEADROOM) \
                                        VWS_JSON_Flush_Buffer(json, false)

/***************Enumerations***************************************/

#define MAX_TEMP_BUFFER_LENGTH          512
#define PREPARE_STMT_INDEX_MASK         (0x000000FF)
#define SRV_FILTER_TYPE_MASK            (0x00FFFF00)
#define MAX_PREPARED_STATMENT           (6)

typedef enum _CMDC_REQ_TYPE_T_
{
    CMDC_REQ_TYPE_SRV               =   0x01000000,
    CMDC_REQ_TYPE_SRV_ALL           =   0x01000100,
    CMDC_REQ_TYPE_SRV_GENRE         =   0x01000201,
    CMDC_REQ_TYPE_SRV_TYPE          =   0x01000402,

    CMDC_REQ_TYPE_SRV_GENRE_TYPE    =   0x01000603,
    CMDC_REQ_TYPE_SRV_THIRD_PARTY   =   0x01000804,
    CMDC_REQ_TYPE_SRV_SERVICE_ID    =   0x01001005,

    CMDC_REQ_TYPE_SRV_MIXED         =   0x01002006,

    CMDC_REQ_TYPE_SRV_SCH           =   0x02000000,
    CMDC_REQ_TYPE_CONT              =   0x04000000,

    CMDC_REQ_TYPE_SRV_LAST
} CMDC_REQ_TYPE;

/***************Static Constants***************************************/

typedef void (*DPA_JSON_CMDC_Init)(void *ptr);
typedef void (*DPA_JSON_CMDC_RespInit)(void *ptr);
typedef void (*DPA_JSON_CMDC_ParseQuery)(void *ptr);
typedef void (*DPA_JSON_CMDC_PrepareSQL)(void *ptr);
typedef void (*DPA_JSON_CMDC_ExecSQL)(void *ptr);
typedef void (*DPA_JSON_CMDC_RespComplete)(void *ptr);
typedef void (*DPA_JSON_CMDC_CleanUp)(void *ptr);


/***************Static Structures**************************************/

/* Bit Mask taken from service_db_cfg.h, please sync with it in case of any change */
typedef struct system_flag_t
{
    UBYTE eit_enabled                   :1;
    UBYTE sch_available                 :1;
    UBYTE pf_available                  :1;
    UBYTE running_status                :3;
    UBYTE free_ca_mode                  :1;
    UBYTE sch_load_status               :1;
    UBYTE bat_service                   :1;
    UBYTE ip_service                    :1;
    UBYTE third_party_service           :1;
    UBYTE third_party_scan              :1;
    UBYTE third_party_stored_service    :1;
    UBYTE is_drm_protected              :1;
    UBYTE is_hidden                     :1;
    UBYTE record_ctrl                   :2;
    UBYTE catch_up_available            :1;
    UBYTE restart_available             :1;
    UBYTE eit_table1_loaded             :1;
    UBYTE eit_table2_loaded             :1;
    UBYTE replay_ctrl                   :2;
    UBYTE cdvr_available                :1;
    UBYTE is_adult                      :1;
    UBYTE store_available               :1;
    UBYTE is_playable                   :1;
    UBYTE related_recommendations_available :1;
    UBYTE reserve                       :4;
} SYSTEM_FLAG;

typedef struct _RECORD_RANGE_
{
    SHORT start;
    SHORT total;
} RECORD_RANGE;

typedef struct _CMDC_JSON_RESPONSE_
{
    unsigned long long service_triplet;
    ULONG event_id;
    SHORT lcn;
    SHORT skip_index;
    SHORT locator_index;
    SHORT count;
} CMDC_JSON_RESPONSE;

typedef struct _DPA_CLASS_T_
{
    DPA_JSON_CMDC_Init          InitClass;
    DPA_JSON_CMDC_RespInit      RespInit;
    DPA_JSON_CMDC_PrepareSQL    PrepareSQL;
    DPA_JSON_CMDC_ExecSQL       ExecSQL;
    DPA_JSON_CMDC_RespComplete  RespComplete;
    DPA_JSON_CMDC_CleanUp       CleanUp;
} DPA_CLASS;

typedef struct _DPA_SERVICE_CONTEXT_T_
{
    DPA_JSON_REQUEST_PARAMS *request_params;
    CMDC_REQUEST            cmdc_req;
    RECORD_RANGE            range[2];

    UBYTE                   *sql_stmt;
    UBYTE                   *sql_cond_stmt;
    sqlite3_stmt            *prepared_stmt;

    VWS_JSON_Context_t      json_resp;
    CMDC_JSON_RESPONSE      cmdc_json_resp;

    BOOLEAN                 cond_flag;
    USHORT                  serv_query_cnt;
    CMDC_REQ_TYPE           req_type;
    DPA_CLASS               dpa_class;

    SYSTEM_STATUS           status;
    UBYTE                   range_idx;
    UBYTE                   error_param[MAX_ERROR_LENGTH];

    SHORT                   handle_index;
    SERVICE_PREP_STMT_HANDLES *service_prep_stmt_handle;

} DPA_SERVICE_CONTEXT;

/***************Static Variables***************************************/

static UBYTE *f_record_control[] =
{
    "AvOnly ",
    "bookingOnly ",
    "all ",
    "noRecording "
};

static UBYTE *f_replay_control[] =
{
    "startBoth ",
    "AvFirst ",
    "iTVfirst ",
};

static UBYTE f_buffer[MAX_TEMP_BUFFER_LENGTH] = {0};

static char *sql_queries_for_total_count[] = {
    "SELECT COUNT(DISTINCT service.s_lcn) FROM service WHERE (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)"",

    "SELECT COUNT(*) FROM (SELECT DISTINCT service.s_lcn FROM service INNER JOIN genre ON service.s_lcn=genre.s_lcn \
            WHERE s_genre = %d AND (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")",

    "SELECT COUNT(DISTINCT service.s_lcn) FROM service WHERE s_Type = %d AND (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)"",

    "SELECT COUNT(*) FROM (SELECT DISTINCT service.s_lcn FROM service INNER JOIN genre ON service.s_lcn=genre.s_lcn \
        WHERE s_genre = %d AND s_Type = %d AND (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")",

    "SELECT COUNT(DISTINCT service.s_lcn) FROM service WHERE (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_SERVICE)")) = %d \
        AND (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" ",

};


/***************Extern functions Declarations*****************************/


/***************Static functions Declarations*****************************/

static void CMDCService_ParseQuery(DPA_SERVICE_CONTEXT *ctx);
static void CMDCService_CalcRecCountAndUpdateRange(DPA_SERVICE_CONTEXT *ctx);
static int CMDCService_GetTotalCountClbk(void *pArg, int argc, char **argv,
    char **azColName);

static void CMDCService_InitClass(void *ptr);
static void CMDCService_CleanUpClass(void *ptr);

static void ServiceCommonSQL_RespInit(void *ptr);
static void ServiceCommonSQL_PrepareSQL(void *ptr);
static void ServiceCommonSQL_ExecSQL(void *ptr);
static void ServiceCommonSQL_RespComplete(void *ptr);

static void ServiceQueryForAll_RespInit(void *ptr);
static void ServiceQueryForAll_PrepareSQL(void *ptr);
static void ServiceQueryForAll_ExecSQL(void *ptr);
static void ServiceQueryForAll_RespComplete(void *ptr);

static void ServiceQueryForGenre_PrepareSQL(void *ptr);
static void ServiceQueryForType_PrepareSQL(void *ptr);
static void ServiceQueryForGenreType_PrepareSQL(void *ptr);
static void ServiceQueryForServiceId_PrepareSQL(void *ptr);
static void ServiceQueryForThirdPartyServices_PrepareSQL(void *ptr);

static SYSTEM_STATUS CMDCService_StartJsonResponse(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS CMDCService_EndJsonResponse(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS CMDCService_ComposeAndSendJsonError(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS CMDCService_AddServiceRecToJSON(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS GetScheduleJsonResponse( DPA_SERVICE_CONTEXT *ctx, UBYTE *service_id);

static void GetPrepareStatementFromContext(void *ptr);
#if defined (ENABLE_SYNC_AND_GO) && defined (ENABLE_LIVE_STREAMING)
static SYSTEM_STATUS GetLiveURIForService(VWSS_TRANSCODER_CONFIG *transcoder_config,
                                                UBYTE *profile_name, unsigned long long service_triplet, UBYTE *live_uri);
#endif

/***************Global Functions Definitions*****************************************/

/*****************************************************************************
 *  Function Name : DPA_JSON_GetServiceList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetServiceList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    DPA_SERVICE_CONTEXT ctx = { request_params, {0}, {0}, NULL, NULL, NULL,
                                {0}, {0}, FALSE, 0, CMDC_REQ_TYPE_SRV_ALL,
                                {CMDCService_InitClass, 0}, DP_API_STATUS_OK,
                                0, {0}, INVALID_HANDLE, NULL};
    DPA_CLASS   *dpa_class    = &ctx.dpa_class;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetServiceList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("IsValidRequest failed"));
        ctx.status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    CMDCService_ParseQuery(&ctx);
    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseCMDCQuery Failed. status: %x", ctx.status));
        goto Exit;
    }

    if (ctx.req_type == CMDC_REQ_TYPE_SRV_MIXED)
        goto Exit_MixedFilter;

    dpa_class->InitClass((DPA_SERVICE_CONTEXT *)&ctx);
    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("InitClass Failed. status: %x", ctx.status));
        goto Exit;
    }

    dpa_class->RespInit((DPA_SERVICE_CONTEXT *)&ctx);
    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Init_Resp Failed. status: %x", ctx.status));
        goto Exit;
    }

    ctx.range_idx = 0;
    while (ctx.range_idx < 2 && ctx.range[ctx.range_idx].total)
    {
        dpa_class->PrepareSQL((DPA_SERVICE_CONTEXT *)&ctx);
        if (!SYSTEM_STATUS_IS_OK(ctx.status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("PrepareSQL Failed. status: %x", ctx.status));
            break;
        }

        dpa_class->ExecSQL((DPA_SERVICE_CONTEXT *)&ctx);
        if (!SYSTEM_STATUS_IS_OK(ctx.status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ExecSQL Failed. status: %x", ctx.status));
            break;
        }

        ctx.range_idx++;
    }

Exit:
    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        /* Need NULL check since initialization will not be done if function fails in query validation or parsing */
        if (dpa_class->CleanUp)
        {
            dpa_class->CleanUp((DPA_SERVICE_CONTEXT *)&ctx);
        }
        CMDCService_ComposeAndSendJsonError(&ctx);
    }
    else
    {
        dpa_class->RespComplete((DPA_SERVICE_CONTEXT *)&ctx);
        dpa_class->CleanUp((DPA_SERVICE_CONTEXT *)&ctx);
    }

Exit_MixedFilter:
    FreeAllocatedMemoryForParsing(&ctx.cmdc_req);
    if (ctx.req_type == CMDC_REQ_TYPE_SRV_MIXED)
    {
        ctx.status = DPA_JSON_GetCMDCServiceList(request_params);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx.status);
    return ctx.status;
}

SYSTEM_STATUS DPA_JSON_GetServiceIdFromQuery(CMDC_REQUEST *cmdc_req)
{
    UBYTE *temp_buff = NULL;
    USHORT serv_id_array_index = 0;
	USHORT src_index=0;
	USHORT str_index=0;
    UBYTE temp_str[32] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetServiceIdFromQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!cmdc_req)
    {
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }
    DIAG_LOG_INFO(g_dp_diag_segment_id,("DPA_JSON_GetServiceIdFromQuery Parse -> Service List [%s] \n",
        cmdc_req->service_id_list));

    temp_buff = cmdc_req->service_id_list;

    while (src_index = DPA_JSON_UTIL_GetWordFromPath(temp_buff+str_index, temp_str, COMMA_DELIMITER))
    {
        strcpy(cmdc_req->service_ids[serv_id_array_index], temp_str);
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_GetServiceIdFromQuery: Srv-ID %s \n",
            cmdc_req->service_ids[serv_id_array_index]));
        serv_id_array_index++; str_index += src_index;
    }

    Exit:
        DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
        return status;
}


SYSTEM_STATUS DPA_JSON_GetDeliveryParamsForService(VWS_JSON_Context_t *json, unsigned long long service_triplet)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE_STATUS sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *pstmt = NULL;
    USHORT  idx = 0;
    const BYTE *buff = 0;
    UBYTE del_type = SERVICE_DELIVERY_TYPE_NONE;
    SHORT handle_index = INVALID_HANDLE;
    SERVICE_COMMON_PREP_STMT_HANDLES *common_prep_stmt_handle = NULL;
#if defined (ENABLE_SYNC_AND_GO) && defined (ENABLE_LIVE_STREAMING)
    VWSS_TRANSCODER_CONFIG   *transcoder_config = NULL;
    USHORT                  transcode_profile_count = 0;
    UBYTE                   live_uri[MAX_TEMP_BUFFER_LENGTH] = {0};
#endif

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetDeliveryParamsForService"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!json || !service_triplet)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetDeliveryParamsForService: Invalid Input Parameter"));
        goto Exit;
    }

    if (!json->firstItem)
    {
        json->buffer[json->offset++] = ',';
    }
    json->offset += sprintf(&json->buffer[json->offset], "\"%s\":[", JSON_FIELD_SERVICEDELIVERIES);

    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        SERVICE_COMMON_DB_HANDLE, (void **)&common_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed in DPA_JSON_LockAndGetFreeDBHandle [%d]", handle_index));
    }

    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        pstmt = DPA_JSON_PrepareNewCommonQuery(GET_SERV_DELIVERY_FROM_SERV_TRIPLET);
    }
    else
    {
        pstmt =
            common_prep_stmt_handle[handle_index].comm_prep_stmt[GET_SERV_DELIVERY_FROM_SERV_TRIPLET];
    }

    if (!pstmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prep stmt is NULL."));
        goto Exit;
    }

    sqlite3_bind_int64(pstmt, 1, service_triplet);
    sqlite_status = sqlite3_step(pstmt);

    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_GetDeliveryParamsForService: No data Available"));
            status = DP_API_STATUS_OK;
            break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            del_type = DBS_GET_DELIVERY_TYPE_FROM_DB_VALUE(sqlite3_column_int(pstmt, 1));
            if ((SERVICE_DELIVERY_TYPE_SAT == del_type) || (SERVICE_DELIVERY_TYPE_IP_EX == del_type))
            {
                if (SERVICE_DELIVERY_TYPE_SAT == del_type)
                {
                    json->offset += sprintf(&json->buffer[json->offset], "{\"type\":\"satellite\"}");
                    idx++;
                }
                else if (SERVICE_DELIVERY_TYPE_IP_EX == del_type)
                {
                    buff = sqlite3_column_text(pstmt, 0);
                    JSON_RESP_FLUSH(json, strlen(buff));
                    json->offset += sprintf(&json->buffer[json->offset], "%s", buff);
                    idx++;
                }
            }
            else
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("DPA_JSON_GetDeliveryParamsForService:  Service Delivery:%d Not Supported",
                    del_type));
            }
            status = DP_API_STATUS_OK;
            sqlite_status = sqlite3_step(pstmt);
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_GetDeliveryParamsForService: Exec Failed "));
            break;
        }
    } while (sqlite_status != SQLITE_DONE);

    DP_SQLITE3_RESET(pstmt);
    DP_SQLITE3_CLEAR_BINDINGS(pstmt);

    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        DPA_JSON_ReleasePreparedQuery(pstmt);
    }
    else
    {
        if (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(SERVICE_COMMON_DB_HANDLE, handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
        }
    }
#if defined (ENABLE_SYNC_AND_GO) && defined (ENABLE_LIVE_STREAMING)
    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();
    if((transcoder_config != NULL) && (transcoder_config->num_profiles > 0))
    {
        for(transcode_profile_count = 0; transcode_profile_count < transcoder_config->num_profiles; transcode_profile_count++)
        {
            if(GetLiveURIForService(transcoder_config,
                transcoder_config->profiles[transcode_profile_count].profile_name, service_triplet, live_uri) == DP_API_STATUS_OK)
            {
                if (idx || transcode_profile_count)
                {
                    json->offset += sprintf(&json->buffer[json->offset], ",");
                }
                json->offset += sprintf(&json->buffer[json->offset], "{\"type\":\"ts\",");
                json->offset += sprintf(&json->buffer[json->offset], "\"%s\":", JSON_FIELD_TRANSCODE_TRANSCODE_PROFILE);
                JSON_RESP_FLUSH(json, strlen(transcoder_config->profiles[transcode_profile_count].profile_name));
                json->offset += sprintf(&json->buffer[json->offset], "\"%s\",", transcoder_config->profiles[transcode_profile_count].profile_name);
                json->offset += sprintf(&json->buffer[json->offset], "\"%s\":", JSON_FIELD_LIVE_URI);
                JSON_RESP_FLUSH(json, strlen(live_uri));
                json->offset += sprintf(&json->buffer[json->offset], "\"%s\"}", live_uri);
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch LiveURI info for profile[%s] !!!",
                    transcoder_config->profiles[transcode_profile_count].profile_name));
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch transcoder config information !!!"));
    }
#endif
        json->offset += sprintf(&json->buffer[json->offset],"]");
Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#if defined (ENABLE_SYNC_AND_GO) && defined (ENABLE_LIVE_STREAMING)
static SYSTEM_STATUS GetLiveURIForService(VWSS_TRANSCODER_CONFIG *transcoder_config, UBYTE *profile_name, unsigned long long service_triplet, UBYTE *live_uri)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    IP_VERSION version = 0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};

    DIAG_DECLARE_FUNCTION(("GetLiveURIForService"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version)== OK)
    {
        if (version == IP_VERSION_IPV4)
        {
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
            sprintf((char *)live_uri,
                         VWSS_LIVE_STREAMING_URL_SCHEME"%s:%u/%s/CHAN:%x.%x.%x:%s.ts",
                         ip_address,
                         (unsigned int)transcoder_config->content_live_streaming.port_no,
                         transcoder_config->content_live_streaming.uri_prefix,
                         EXTRACT_CHANNEL_URI(service_triplet),
                         profile_name);
            status = DP_API_STATUS_OK;
        }
        else
        {
            /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                            starts supporting IPV6 */
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("IPv6 IP address not supported for now !!!"));
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch IP information !!!"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

static void CMDCService_ParseQuery(DPA_SERVICE_CONTEXT *ctx)
{
    USHORT  param_name_len  = 0;
    USHORT  param_value_len = 0;
    USHORT  query_offset = 0;
    USHORT  query_length = 0;
    UBYTE   *query = NULL;
    UBYTE   locator[MAX_LOCATOR_STRING_LENGTH] = {0};
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;

    DIAG_DECLARE_FUNCTION(("CMDCService_ParseQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Setting some default values */
    memset((void *)&ctx->cmdc_req, 0, sizeof(ctx->cmdc_req));
    ctx->cmdc_req.direction = CMDC_SORT_DIR_ASC;
    ctx->cmdc_req.sort_order.sort_dir = CMDC_SORT_DIR_ASC;
    ctx->cmdc_req.sort_order.sort_type = (ctx->req_type & CMDC_REQ_TYPE_CONT)?
        CMDC_SORT_BY_NAME : CMDC_SORT_BY_CH_NUM;
    ctx->cmdc_req.is_genre = FALSE;
    ctx->cmdc_json_resp.locator_index = 0;

    /* Consider Descending order as default for Recommedation APIs */
    if(STRNCMP(ctx->request_params->path,
        DPA_JSON_REQUEST_PATH_RECOMMEND,
            DPA_JSON_REQUEST_PATH_RECOMMEND_LEN))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("DECENDING Order for Recommend API "));
        ctx->cmdc_req.direction = CMDC_SORT_DIR_DEC;
    }

    if (!ctx->request_params->query || !ctx->request_params->query_length)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CMDCService_ParseQuery: Invalid Request Query :("));
        ctx->status = DP_API_STATUS_INVALID_PARAMETER;
        COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, "Invalid HTTP CMDC Service Request",
            strlen("Invalid HTTP CMDC Service Request"));
        goto Exit;
    }

    if (!(query = UnescapeString(ctx->request_params->query, &ctx->request_params->query_length)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CMDCService_ParseQuery: UnescapeString Failed "));
        ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

        COPY_ERROR (ctx->error_param, MAX_ERROR_LENGTH, INTERNAL_ERROR_SOURCE,
            strlen(INTERNAL_ERROR_SOURCE));
        goto Exit;
    }
    query_length = ctx->request_params->query_length;

    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(query, query_length, &query_offset, &param_name,
            &param_name_len, &param_value, &param_value_len);

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("CMDCService_ParseQuery: Process parameter : len=%u name=\"%s\" \n"
            "value_len=%u value=\"%s\" \n", param_name_len, param_name, param_value_len, param_value));

        if (!param_name)
        {
            ctx->status = DP_API_STATUS_INVALID_PARAMETER;
            param_name = ""; /* Below macro uses param_name */
            CHECK_ERROR(ctx->status, ctx->error_param, ("Unsupported parameter len=%d, name=\"NULL\"",
                param_name_len));
            /* CHECK_ERROR will break from here. */
        }

        if (!param_value  || !param_value_len)
        {
            /* parameter - isplayable */
            if (IS_PARAM_PRESENT(param_name, PARAM_IS_PLAYABLE, param_name_len))
            {
                ctx->cmdc_req.is_playable = TRUE;
                ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
            }
            else
            {
                /*Unsupported param - try to run query in degraded mode ignoring this param*/
                ctx->status = DP_API_STATUS_OK;
                DIAG_LOG_INFO(g_dp_diag_segment_id,("CMDCService_ParseQuery: Unsupported parameter len=%d, name=\"%s\" \n",
                    param_name_len, param_name));
            }
            continue;
        }

        /* parameter - locator */
        if (IS_PARAM_PRESENT(param_name, PARAM_LOCATOR, param_name_len))
        {
            strncpy(locator, param_value, param_value_len);
            if (sscanf(locator, "%hd/%hd/%llu", &(ctx->cmdc_json_resp.locator_index),
                &(ctx->cmdc_json_resp.count), &(ctx->cmdc_json_resp.service_triplet)) != 3)
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
            }
            if (sscanf(locator, "%hd/%hd/%llu", &ctx->cmdc_req.loc.start_idx,
                &ctx->cmdc_req.loc.total_count, &ctx->cmdc_req.loc.service_triplet) != 3)
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
            }
            ctx->cmdc_req.locator_uri = (ULONG)ctx->cmdc_json_resp.locator_index;
            CHECK_ERROR(ctx->status, ctx->error_param, ("ParseCMDCQuery: Parse Locator Failed "));
        }
        else if(IS_PARAM_PRESENT(param_name,PARAM_CAROUSEL,param_name_len))
        {
            if(STRNCMP(param_value,"true",param_value_len))
            {
                ctx->cmdc_req.is_carousel = TRUE;
            }
        }
        /* parameter - skipIndex */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SKIP_INDEX, param_name_len))
        {
            if (!GET_SHORT_INT_PARAMVALUE(param_value, &ctx->cmdc_req.offset))
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("ParseCMDCQuery: Parse SkipIndex Failed "));
            }
            ctx->cmdc_json_resp.skip_index = (SHORT)ctx->cmdc_req.offset;
        }
        /* parameter - count */
        else if (IS_PARAM_PRESENT(param_name, PARAM_COUNT, param_name_len))
        {
            if (!GET_SHORT_INT_PARAMVALUE(param_value, &ctx->cmdc_req.count))
            {
                ctx->status = DP_API_STATUS_INVALID_PARAMETER;
                CHECK_ERROR(ctx->status, ctx->error_param, ("ParseCMDCQuery: Parse Count Failed "));
            }
        }
        /* parameter - sort */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SORT, param_name_len))
        {
            ctx->status = ParseSortType(param_value, param_value_len, &ctx->cmdc_req.sort_order);
            ctx->req_type = (ctx->cmdc_req.sort_order.sort_type == CMDC_SORT_BY_CH_NUM) ? ctx->req_type : CMDC_REQ_TYPE_SRV_MIXED;
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse Sort Failed "));
        }
        /* parameter - direction */
        else if (IS_PARAM_PRESENT(param_name, PARAM_DIRECTION, param_name_len))
        {
            ctx->status = ParseDirectionParam(param_value, param_value_len, &ctx->cmdc_req.direction);
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse Direction Failed "));
        }
        /* parameter - serviceDeliveryType */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SERVICE_DELIVERY_TYPE, param_name_len))
        {
            ctx->status = ParseServiceDeliveryType(param_value, param_value_len,
                &(ctx->cmdc_req.service_delivery_type));
            ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse ServiceDeliveryType Failed "));
        }
        /* parameter - search criteria */
        else if ((IS_PARAM_PRESENT(param_name, PARAM_SEARCH_Q, param_name_len)) ||
            (IS_PARAM_PRESENT(param_name, PARAM_SEARCH_QS, param_name_len)) ||
            (IS_PARAM_PRESENT(param_name, PARAM_SEARCH_CRITERION, param_name_len)))
        {
            strncpy(ctx->cmdc_req.search_criteria.search_type, param_name, param_name_len);
            ctx->cmdc_req.search_criteria.search_type[param_name_len]= '\0';

            ctx->status = ParseSearchCriteriaParameter(ctx->request_params->path, param_value, param_value_len,
                &(ctx->cmdc_req.search_criteria));
            ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse Search Failed "));
        }
        /* parameter - filter */
        else if (IS_PARAM_PRESENT(param_name, PARAM_FILTER, param_name_len))
        {
            ctx->status = ParseRequestFilterParameters(param_value, param_value_len, &ctx->cmdc_req, NULL);
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse Filter Failed "));
        }
        /* parameter - region */
        else if (IS_PARAM_PRESENT(param_name, PARAM_REGION, param_name_len))
        {
            ctx->status = ParseRegionParam(param_value, param_value_len,&(ctx->cmdc_req.region));
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse Region Failed "));
        }
        /* parameter - serviceList */
        else if (IS_PARAM_PRESENT(param_name, PARAM_SERVICE_LIST, param_name_len))
        {
            ctx->status  = ParseServiceListToQuery(param_value, param_value_len,
                &(ctx->cmdc_req.service_id_list));
            CHECK_ERROR(ctx->status, ctx->error_param, ("CMDCService_ParseQuery: Parse Service List Failed "));
        }
        /* parameter - lang */
        else if (IS_PARAM_PRESENT(param_name, PARAM_LANG, param_name_len))
        {
            /* Nothing to do for NOW*/
            ctx->status  = DP_API_STATUS_OK;
        }
#if 0   /*Not yet implementated */
        /* parameter - clientId */
        else if (IS_PARAM_PRESENT(param_name, PARAM_CLIENT_ID, param_name_len))
        {
        }
        /* parameter - Catalogue */
        else if (IS_PARAM_PRESENT(param_name, PARAM_CATALOGUE_ID, param_name_len))
        {
        }
        /* parameter - locale */
        else if (IS_PARAM_PRESENT(param_name, PARAM_LOCALE, param_name_len))
        {
        }
        /* parameter - Currency */
        else if (IS_PARAM_PRESENT(param_name, PARAM_CURRENCY, param_name_len))
        {
        }
#endif
        else
        {
            /*Unsupported param - try to run query in degraded mode ignoring this param*/
            ctx->status = DP_API_STATUS_OK;
            DIAG_LOG_INFO(g_dp_diag_segment_id,("CMDCService_ParseQuery: Unsupported parameter with values len=%d, name=\"%s\" \n",
                param_name_len, param_name));
        }
   } while (query_offset+1 < query_length);

    if(ctx->status == DP_API_STATUS_OK )
    {
        /* Check for mandatory parameters */
        if (ctx->cmdc_req.region == NULL)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseCMDCQuery: Region Param Missing "));
            strcpy(ctx->error_param, "region");
            ctx->status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        }
    /* Pre-Prepared SQL Query is supported only for Filter Genre and Filter Type */
        else if (ctx->req_type == CMDC_REQ_TYPE_SRV_ALL && ctx->cmdc_req.filter_count)
        {
            int idx;

            ctx->req_type = 0;
            for (idx = 0; idx < ctx->cmdc_req.filter_count; idx++)
            {
                if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_SERVICE_GENRE)
                {
                    if ((ctx->req_type & SRV_FILTER_TYPE_MASK) & CMDC_REQ_TYPE_SRV_GENRE ||
                        ctx->cmdc_req.filters[idx].filter.genre_list_type.genre_type_count > 1)
                    {
                        ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
                        break;
                    }
                    else
                    {
                        ctx->req_type |= CMDC_REQ_TYPE_SRV_GENRE;
                    }
                }
                else if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_SERVICE_TYPE)
                {
                    if ((ctx->req_type & SRV_FILTER_TYPE_MASK) & CMDC_REQ_TYPE_SRV_TYPE ||
                        ctx->cmdc_req.filters[idx].filter.service_type_info.service_type_count > 1)
                    {
                        ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
                        break;
                    }
                    else
                    {
                        ctx->req_type |= CMDC_REQ_TYPE_SRV_TYPE;
                    }
                }
                else if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_THIRD_PARTY_SERVICE_FLAG)
                {
                    if ((ctx->req_type & SRV_FILTER_TYPE_MASK) & CMDC_REQ_TYPE_SRV_THIRD_PARTY ||
                        ctx->cmdc_req.filter_count > 1)
                    {
                        ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
                        break;
                    }
                    else
                    {
                        ctx->req_type |= CMDC_REQ_TYPE_SRV_THIRD_PARTY;
                    }
                }
                else
                {
                    ctx->req_type = CMDC_REQ_TYPE_SRV_MIXED;
                    break;
                }
            }
        }
        else if(ctx->req_type == CMDC_REQ_TYPE_SRV_ALL && ctx->cmdc_req.service_id_list)
        {
            ctx->req_type = CMDC_REQ_TYPE_SRV_SERVICE_ID;
            DIAG_LOG_INFO(g_dp_diag_segment_id,("CMDC Service Parse -> Service List [%s] \n",
                ctx->cmdc_req.service_id_list));
        }
    }
    else
    {
        /* If error occurs after setting req type as MIXED Query,
            we have to prevent it from Calling DPA_JSON_GetCMDCServiceList() */
        ctx->req_type = 0;
    }

Exit:

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static int CMDCService_GetTotalCountClbk(void *pArg, int argc, char **argv, char **azColName)
{
    USHORT *count = (USHORT *)pArg;

    DIAG_DECLARE_FUNCTION("CMDCService_GetTotalCountClbk");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (argv[0])
    {
        *count = atoi(argv[0]);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, SQLITE_OK);
    return SQLITE_OK;
}

static void CMDCService_CalcRecCountAndUpdateRange(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG   sqlite_status   = SQLITE_ERROR;
    USHORT  total_count     = 0;
    USHORT  loc_total_count = ctx->cmdc_req.loc.total_count;
    USHORT  req_count       = ctx->cmdc_req.count;
    USHORT  resp_count      = 0;
    USHORT  start_idx       = 0;
    USHORT third_party_query_val = 0;
    UBYTE   total_count_stmt[256] = {0};
    CMDC_SORT_DIRECTION dir = CMDC_SORT_DIR_ASC;
    USHORT bind_index = 0;
    USHORT serv_trip_bind_idx = 0;
    USHORT serv_id_bind_idx = 0;
    LOCATOR locator = {0};
    unsigned long long triplet = 0;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("CMDCService_CalcRecCountAndUpdateRange");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch (ctx->req_type)
    {
    case CMDC_REQ_TYPE_SRV_ALL:
        strcpy((char *)total_count_stmt,
            (char *)sql_queries_for_total_count[CMDC_REQ_TYPE_SRV_ALL & PREPARE_STMT_INDEX_MASK]);
        break;

    case CMDC_REQ_TYPE_SRV_GENRE:
        sprintf(total_count_stmt, sql_queries_for_total_count[CMDC_REQ_TYPE_SRV_GENRE & PREPARE_STMT_INDEX_MASK],
            ctx->cmdc_req.filters[0].filter.genre_list_type.genre_list[0]);
        break;

    case CMDC_REQ_TYPE_SRV_TYPE:
        sprintf(total_count_stmt, sql_queries_for_total_count[CMDC_REQ_TYPE_SRV_TYPE & PREPARE_STMT_INDEX_MASK],
            ctx->cmdc_req.filters[0].filter.service_type_info.service_type[0]);
        break;

    case CMDC_REQ_TYPE_SRV_GENRE_TYPE:
        {
            USHORT idx = 0, type = 0, genre = 0;
            for (idx = 0; idx < ctx->cmdc_req.filter_count; idx++)
            {
                if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_SERVICE_GENRE)
                {
                    genre = ctx->cmdc_req.filters[idx].filter.genre_list_type.genre_list[0];
                    break;
                }
            }
            for (idx = 0; idx < ctx->cmdc_req.filter_count; idx++)
            {
                if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_SERVICE_TYPE)
                {
                    type = ctx->cmdc_req.filters[idx].filter.service_type_info.service_type[0];
                    break;
                }
            }
            sprintf(total_count_stmt, sql_queries_for_total_count[CMDC_REQ_TYPE_SRV_GENRE_TYPE & PREPARE_STMT_INDEX_MASK],
                genre, type);
        }
        break;

    case CMDC_REQ_TYPE_SRV_SERVICE_ID:
        DIAG_LOG_INFO(g_dp_diag_segment_id,(" Service List - > [%s] ",ctx->cmdc_req.service_id_list));

        ctx->status = DPA_JSON_GetServiceIdFromQuery(&ctx->cmdc_req);
        if (ctx->status != DP_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Failed to get service ID List"));
            goto Exit;
        }
        /* Creating prepared statement for total count,
        if handle_index == -1(means no free sql statements) */
        if(IS_HANDLE_NOT_VALID(ctx->handle_index))
        {
            ctx->prepared_stmt =
                DPA_JSON_PrepareNewServiceQuery(SERVICE_QUERY_COUNT, GET_TOTAL_COUNT_FROM_SERV_ID);
        }
        else
        {
            ctx->prepared_stmt =
            ctx->service_prep_stmt_handle[ctx->handle_index].serv_prep_stmt_cnt[GET_TOTAL_COUNT_FROM_SERV_ID];
        }

        if (!ctx->prepared_stmt)
        {
            SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
                JSON_ERROR_DESC_GENERAL_ERROR);
            goto Exit;
        }

        /* Both the values should be in sync with Query indexes */
        serv_trip_bind_idx = SERVICE_TRIP_BIND_INDEX;
        serv_id_bind_idx = SERVICE_ID_BIND_INDEX;
        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

        for (bind_index=0;(bind_index < MAX_SERVICE_ID_SUPPORTED
            && ctx->cmdc_req.service_ids[bind_index][0]);bind_index++)
        {
            if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetLocatorFromDVBUrl(
                    ctx->cmdc_req.service_ids[bind_index], &locator)))
            {
                triplet = FORM_TRIPLET(locator.loc.srv_ref.original_network_id,
                                    locator.loc.srv_ref.transport_stream_id,
                                    locator.loc.srv_ref.service_id);
                if(SQLITE_OK != (sqlite_status = sqlite3_bind_int64( ctx->prepared_stmt,
                    serv_trip_bind_idx, triplet)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                        "Bind Failed for serv_trip_bind_idx[%d] \n",serv_trip_bind_idx));
                    break;
                }
                serv_trip_bind_idx++;
            }
            else
        {
            if(SQLITE_OK != (sqlite_status = sqlite3_bind_text( ctx->prepared_stmt,
                    serv_id_bind_idx, ctx->cmdc_req.service_ids[bind_index],
                    strlen(ctx->cmdc_req.service_ids[bind_index]),SQLITE_TRANSIENT)))
            {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                        "Bind Failed for serv_id_bind_idx[%d] \n",serv_id_bind_idx));
                break;
            }
                serv_id_bind_idx++;
            }
        }
        break;

    case CMDC_REQ_TYPE_SRV_THIRD_PARTY:
        /* Check if 3rd flag is SET if not default value [0] is already assigned to third_paty_query_val*/
        if(ctx->cmdc_req.filters[0].filter.third_party_service_filter == TRUE)
        {
            third_party_query_val = BIT_IN_3RD_PARTY_SERVICE;
        }

        sprintf(total_count_stmt, sql_queries_for_total_count[CMDC_REQ_TYPE_SRV_THIRD_PARTY & PREPARE_STMT_INDEX_MASK],
            third_party_query_val);

        break;

    default:
        break;
    }

    if (ctx->req_type == CMDC_REQ_TYPE_SRV_SERVICE_ID)
    {
        sqlite_status = sqlite3_step( ctx->prepared_stmt);
        if (sqlite_status == SQLITE_ROW)
        {
            total_count = sqlite3_column_int(ctx->prepared_stmt, 0);
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Service Total count [%d]",total_count));

            DP_SQLITE3_RESET(ctx->prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(ctx->prepared_stmt);
        }
        else if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" NO DATA : Total count [%d]",total_count));
            SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_NO_DATA, ctx->error_param,
                JSON_ERROR_DESC_DATA_UNAVAILABLE);
            goto Exit;
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Step Failed ERROR "));
            SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
                INTERNAL_ERROR_SOURCE);
            goto Exit;
        }

        if (IS_HANDLE_NOT_VALID(ctx->handle_index))
        {
            DPA_JSON_ReleasePreparedQuery(ctx->prepared_stmt);
        }
    }
    else
    {
        status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in CMDCService_CalcRecCountAndUpdateRange DBC_AcquireDBAccess..."));
        }
        else
        {
            sqlite_status = sqlite3_exec(db_handle, (const char *)total_count_stmt,
                CMDCService_GetTotalCountClbk, (void *)&total_count, NULL);
            if (sqlite_status != SQLITE_OK)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CMDCService_CalcRecCountAndUpdateRange: Error while"
                    " executing Total Count query : [%s]", sqlite3_errmsg(db_handle)));
                SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
                    INTERNAL_ERROR_SOURCE);
                goto Exit;
            }
        }
    }

    ctx->cmdc_json_resp.count = total_count;
    if (!total_count)
    {
        /* Total Count == 0, return "data not available error"*/
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CMDCService_CalcRecCountAndUpdateRange: "
            "No records found.. [%d][%d]", loc_total_count, total_count));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_NO_DATA, ctx->error_param,
            JSON_ERROR_DESC_DATA_UNAVAILABLE);
        goto Exit;
    }
    else if (loc_total_count && loc_total_count != total_count)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CMDCService_CalcRecCountAndUpdateRange: Invalid Locator..."));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INVALID_PARAMETER, ctx->error_param,
            "Locator");
        goto Exit;
    }
    else
    {
        resp_count = (req_count) ? ((req_count > total_count) ? total_count : req_count) :
            ((DEFAULT_COUNT > total_count) ? total_count : DEFAULT_COUNT);
    }

    /* Effective direction is backward direction.
            If ((Sort = BW && Dir = FW) || (Sort = FW && Dir == BW))
       Effective direction is Forward direction.
            If((Sort = FW && Dir = FW) || (Sort = BW && Dir == BW)) */
    dir = (ctx->cmdc_req.sort_order.sort_dir == ctx->cmdc_req.direction) ?
        CMDC_SORT_DIR_ASC : CMDC_SORT_DIR_DEC ;

    if (dir == CMDC_SORT_DIR_ASC)
        start_idx = (SHORT)ctx->cmdc_json_resp.locator_index + ctx->cmdc_json_resp.skip_index;
    else
    {
        ctx->cmdc_json_resp.locator_index = (!loc_total_count)? (total_count - 1) : ctx->cmdc_json_resp.locator_index;
        start_idx = (total_count-1) - ((SHORT)ctx->cmdc_json_resp.locator_index - ctx->cmdc_json_resp.skip_index);
    }

    /* Take mode because start index 10 of 10 records is effectively 0, similarly 1 or 11 are same. */
    start_idx = start_idx%total_count;

    /*
        (start_index + count) resides in boundary then single query is enough.
        e.g., (1(start_index) + 10(count) <= 50(no of records)
    */
    if ((SHORT)start_idx + resp_count <= total_count)
    {
        ctx->range[0].start = start_idx;
        ctx->range[0].total = resp_count;
    }
    /*
        (start_index + count) is partially out of boundary then two queries has to be run
        e.g., (25(locator) + 10(skipindex)) + 20(count) > 50(no of records) or
              (45(start_index) + 10(count) > 50(no of records)
    */
    else
    {
        ctx->range[0].start = start_idx;
        ctx->range[0].total = total_count - start_idx;
        /* Carousel support is not required for Service/Schedule...*/
    }

    ctx->cmdc_json_resp.locator_index = (dir == CMDC_SORT_DIR_ASC) ? ctx->range[0].start :
        ((total_count - 1) - ctx->range[0].start);

Exit:
    if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in CMDCService_CalcRecCountAndUpdateRange DBC_ReleaseDBAccess..."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
    return;
}

static void CMDCService_InitClass(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("CMDCService_InitClass");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    ctx->status                 = DP_API_STATUS_OK;
    ctx->dpa_class.RespInit     = ServiceQueryForAll_RespInit;
    ctx->dpa_class.ExecSQL      = ServiceQueryForAll_ExecSQL;
    ctx->dpa_class.RespComplete = ServiceQueryForAll_RespComplete;
    ctx->dpa_class.CleanUp      = CMDCService_CleanUpClass;

    switch (ctx->req_type)
    {
    case CMDC_REQ_TYPE_SRV_ALL:
        ctx->dpa_class.PrepareSQL   = ServiceQueryForAll_PrepareSQL;
        break;

    case CMDC_REQ_TYPE_SRV_GENRE:
        ctx->dpa_class.PrepareSQL   = ServiceQueryForGenre_PrepareSQL;
        break;

    case CMDC_REQ_TYPE_SRV_TYPE:
        ctx->dpa_class.PrepareSQL   = ServiceQueryForType_PrepareSQL;
        break;

    case CMDC_REQ_TYPE_SRV_GENRE_TYPE:
        ctx->dpa_class.PrepareSQL   = ServiceQueryForGenreType_PrepareSQL;
        break;

    case CMDC_REQ_TYPE_SRV_SERVICE_ID:
        ctx->dpa_class.PrepareSQL   = ServiceQueryForServiceId_PrepareSQL;
        break;

    case CMDC_REQ_TYPE_SRV_THIRD_PARTY:
        ctx->dpa_class.PrepareSQL   = ServiceQueryForThirdPartyServices_PrepareSQL;
        break;

    case CMDC_REQ_TYPE_SRV_MIXED:
    default:
        ctx->dpa_class.PrepareSQL   = ServiceCommonSQL_PrepareSQL;
        ctx->dpa_class.RespInit     = ServiceCommonSQL_RespInit;
        ctx->dpa_class.ExecSQL      = ServiceCommonSQL_ExecSQL;
        ctx->dpa_class.RespComplete = ServiceCommonSQL_RespComplete;
        break;
    }

    /* Get the free handle of service DB */
    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        SERVICE_DB_HANDLE, (void **)&ctx->service_prep_stmt_handle,
       &ctx->handle_index))
   {
       DIAG_LOG_ERROR(g_dp_diag_segment_id,
        ("Failed to get the DPA_JSON_LockAndGetFreeDBHandle INDEX[%d]", ctx->handle_index));
   }
    CMDCService_CalcRecCountAndUpdateRange(ctx);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void CMDCService_CleanUpClass(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("CMDCService_CleanUpClass");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (ctx->prepared_stmt)
    {
       DP_SQLITE3_RESET(ctx->prepared_stmt);
       DP_SQLITE3_CLEAR_BINDINGS(ctx->prepared_stmt);
    }

    if(IS_HANDLE_NOT_VALID(ctx->handle_index))
    {
        DPA_JSON_ReleasePreparedQuery(ctx->prepared_stmt);
    }
    else
    {
        /* Release the free Service DB handle */
        if (DP_API_STATUS_OK !=
            DPA_JSON_ReleaseLockedDBHandle(SERVICE_DB_HANDLE, ctx->handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
        }
    }

    /* Status is not recorded as its it will over-write previous error status */
    if(DP_API_STATUS_OK != TermJSONResponse(&ctx->json_resp, ctx->sql_cond_stmt, ctx->sql_stmt))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("TermJSONResponse Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceCommonSQL_RespInit(void *ptr)
{
    DIAG_DECLARE_FUNCTION("ServiceCommonSQL_RespInit");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    //TODO

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static void ServiceCommonSQL_PrepareSQL(void *ptr)
{
    DIAG_DECLARE_FUNCTION("ServiceCommonSQL_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    //TODO

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static void ServiceCommonSQL_ExecSQL(void *ptr)
{
    DIAG_DECLARE_FUNCTION("ServiceCommonSQL_ExecSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    //TODO

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static void ServiceCommonSQL_RespComplete(void *ptr)
{
    DIAG_DECLARE_FUNCTION("ServiceCommonSQL_RespComplete");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    //TODO

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static void ServiceQueryForAll_RespInit(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("ServiceQueryForAll_RespInit");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!SYSTEM_STATUS_IS_OK(ctx->status = InitJSONResponse(&ctx->json_resp, ctx->request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ServiceQueryForAll_RespInit: InitJSONResponse Failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx->status = CMDCService_StartJsonResponse(ctx)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ServiceQueryForAll_RespInit: CMDCService_StartJsonResponse Failed "));
    }
}

static void ServiceQueryForAll_PrepareSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    LONG     sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION("ServiceQueryForAll_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((ctx->req_type & PREPARE_STMT_INDEX_MASK) < MAX_PREPARED_STATMENT)
    {
        GetPrepareStatementFromContext(ctx);
        if (!ctx->prepared_stmt)
        {
            ctx->status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            sqlite_status = sqlite3_bind_int(ctx->prepared_stmt, 1, ctx->range[ctx->range_idx].start);
            sqlite_status = sqlite3_bind_int(ctx->prepared_stmt, 2, ctx->range[ctx->range_idx].total);
        }
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForAll_PrepareSQL: Bind Failed."));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForAll_ExecSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    LONG            sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION("ServiceQueryForAll_ExecSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    sqlite_status = sqlite3_step(ctx->prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_ROW)
        {
            CMDCService_AddServiceRecToJSON(ctx);
            if(ctx->status != DP_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForAll_ExecSQL: Context status:%d ",
                            ctx->status));
                break;
            }
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForAll_ExecSQL: sqlite_status:%d ",
                sqlite_status));
            SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
                INTERNAL_ERROR_SOURCE);
            break;
        }

        sqlite_status = sqlite3_step(ctx->prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    /* Try resetting & clearing bindings, ignore any errors */
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(ctx->prepared_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_reset: Failed: status:%d",
            sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }
    /* Clear bindings if any */
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(ctx->prepared_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_clear_bindings: Failed: status:%d",
            sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForAll_RespComplete(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("ServiceQueryForAll_RespComplete");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* There is an error found during query parsing or fetching data */
    if (!SYSTEM_STATUS_IS_OK(ctx->status))
    {
        CMDCService_ComposeAndSendJsonError(ctx);
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(ctx->status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_EndArray: VWSS_JSON_EndArray Failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(ctx->status = CMDCService_EndJsonResponse(ctx)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CMDCService_EndJsonResponse Failed :status [0X%x]",
                ctx->status));
        }

        if (!SYSTEM_STATUS_IS_OK(ctx->status))
        {
            /* In case there is an error while finalizing response */
            CMDCService_ComposeAndSendJsonError(ctx);
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("\n CMDC JSON RESPONSE:\n %s \n\n",
        ctx->json_resp.buffer? ctx->json_resp.buffer: "NULL Response"));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForGenre_PrepareSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    LONG sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION("ServiceQueryForGenre_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((ctx->req_type & PREPARE_STMT_INDEX_MASK) < MAX_PREPARED_STATMENT)
    {
        GetPrepareStatementFromContext(ctx);
        if (!ctx->prepared_stmt)
        {
            ctx->status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            sqlite_status  = sqlite3_bind_int(ctx->prepared_stmt, 1,
                ctx->cmdc_req.filters[0].filter.genre_list_type.genre_list[0]);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 2,
                ctx->range[ctx->range_idx].start);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 3,
                ctx->range[ctx->range_idx].total);
        }
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForGenreType_PrepareSQL: Failed to "
            "Bind. Sql Status:%d", sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ServiceQueryForGenre_PrepareSQL: Total Record Count:%d",
            ctx->cmdc_req.count));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForType_PrepareSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    LONG sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION("ServiceQueryForType_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((ctx->req_type & PREPARE_STMT_INDEX_MASK) < MAX_PREPARED_STATMENT)
    {
        GetPrepareStatementFromContext(ctx);
        if (!ctx->prepared_stmt)
        {
            ctx->status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            sqlite_status  = sqlite3_bind_int(ctx->prepared_stmt, 1,
                ctx->cmdc_req.filters[0].filter.service_type_info.service_type[0]);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 2,
                ctx->range[ctx->range_idx].start);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 3,
                ctx->range[ctx->range_idx].total);
        }
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForType_PrepareSQL: Failed to "
            "Bind. Sql Status:%d", sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ServiceQueryForType_PrepareSQL: Total Record Count:%d",
            ctx->cmdc_req.count));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForGenreType_PrepareSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    ULONG sqlite_status = SQLITE_ERROR;
    USHORT idx;

    DIAG_DECLARE_FUNCTION("ServiceQueryForGenreType_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((ctx->req_type & PREPARE_STMT_INDEX_MASK) < MAX_PREPARED_STATMENT)
    {
        GetPrepareStatementFromContext(ctx);
        if (!ctx->prepared_stmt)
        {
            ctx->status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            for (idx = 0; idx < ctx->cmdc_req.filter_count; idx++)
            {
                if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_SERVICE_GENRE)
                {
                    sqlite_status  = sqlite3_bind_int(ctx->prepared_stmt, 1,
                        ctx->cmdc_req.filters[idx].filter.genre_list_type.genre_list[0]);
                    break;
                }
            }

            for (idx = 0; idx < ctx->cmdc_req.filter_count; idx++)
            {
                if (ctx->cmdc_req.filters[idx].tag == CMDC_REQUEST_FILTER_SERVICE_TYPE)
                {
                    sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 2,
                        ctx->cmdc_req.filters[idx].filter.service_type_info.service_type[0]);
                    break;
                }
            }
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 3, ctx->range[ctx->range_idx].start);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 4, ctx->range[ctx->range_idx].total);
        }
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForGenreType_PrepareSQL: Failed to "
            "Bind. Sql Status:%d", sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ServiceQueryForGenreType_PrepareSQL: Total Record Count:%d",
            ctx->cmdc_req.count));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForServiceId_PrepareSQL(void *ptr)
{
    ULONG sqlite_status = SQLITE_ERROR;
    UBYTE bind_index = 1;
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    unsigned long long triplet = 0;
    USHORT serv_trip_bind_idx = 0;
    USHORT serv_id_bind_idx = 0;
    LOCATOR locator = {0};

    DIAG_DECLARE_FUNCTION("ServiceQueryForServiceId_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((ctx->req_type & PREPARE_STMT_INDEX_MASK) < MAX_PREPARED_STATMENT)
    {
        GetPrepareStatementFromContext(ctx);
        if (!ctx->prepared_stmt)
        {
            ctx->status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            serv_trip_bind_idx = SERVICE_TRIP_BIND_INDEX;
            serv_id_bind_idx = SERVICE_ID_BIND_INDEX;
            locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

            for (bind_index=0;(bind_index < MAX_SERVICE_ID_SUPPORTED
                && ctx->cmdc_req.service_ids[bind_index][0]);bind_index++)
            {
                if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetLocatorFromDVBUrl(
                        ctx->cmdc_req.service_ids[bind_index], &locator)))
                {
                    triplet = FORM_TRIPLET(locator.loc.srv_ref.original_network_id,
                                           locator.loc.srv_ref.transport_stream_id,
                                           locator.loc.srv_ref.service_id);

                    if(SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                        ctx->prepared_stmt, serv_trip_bind_idx, triplet)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                            "Bind Failed for serv_trip_bind_idx[%d] \n",serv_trip_bind_idx));
                        break;
                    }
                    serv_trip_bind_idx++;
                }
                else
            {
                    if(SQLITE_OK != (sqlite_status = sqlite3_bind_text( ctx->prepared_stmt,
                        serv_id_bind_idx, ctx->cmdc_req.service_ids[bind_index],
                        strlen(ctx->cmdc_req.service_ids[bind_index]),SQLITE_TRANSIENT)))
                {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                            "Bind Failed for serv_id_bind_idx[%d] \n",serv_id_bind_idx));
                    break;
                }
                    serv_id_bind_idx++;
                }
            }

            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 41, ctx->range[ctx->range_idx].start);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 42, ctx->range[ctx->range_idx].total);
        }
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForServiceId_PrepareSQL: Failed to "
            "Bind. Sql Status:%d", sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ServiceQueryForServiceId_PrepareSQL: Total Record Count:%d",
            ctx->cmdc_req.count));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForThirdPartyServices_PrepareSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    LONG sqlite_status = SQLITE_ERROR;
    USHORT third_party_query_val = 0;

    DIAG_DECLARE_FUNCTION("ServiceQueryForThirdPartyServices_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((ctx->req_type & PREPARE_STMT_INDEX_MASK) < MAX_PREPARED_STATMENT)
    {
        GetPrepareStatementFromContext(ctx);
        if (!ctx->prepared_stmt)
        {
            ctx->status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            /* Check if 3rd flag is SET if not default value [0] is already assigned to third_paty_query_val*/
            if(ctx->cmdc_req.filters[0].filter.third_party_service_filter == TRUE)
            {
                third_party_query_val = BIT_IN_3RD_PARTY_SERVICE;
            }

            sqlite_status  = sqlite3_bind_int(ctx->prepared_stmt, 1,
                third_party_query_val);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 2,
                ctx->range[ctx->range_idx].start);
            sqlite_status |= sqlite3_bind_int(ctx->prepared_stmt, 3,
                ctx->range[ctx->range_idx].total);
        }
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForType_PrepareSQL: Failed to "
            "Bind. Sql Status:%d", sqlite_status));
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR, ctx->error_param,
            INTERNAL_ERROR_SOURCE);
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ServiceQueryForType_PrepareSQL: Total Record Count:%d",
            ctx->cmdc_req.count));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}



/*****************************************************************************
 *  Function Name : CMDCService_StartJsonResponse
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
static SYSTEM_STATUS CMDCService_StartJsonResponse(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("CMDCService_StartJsonResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_StartJsonResponse: VWS_JSON_StartObject Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_ITEM_CMDC)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_StartJsonResponse: VWS_JSON_AddItem Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_StartJsonResponse: VWS_JSON_StartArray Failed "));
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_StartJsonResponse: 0x:%x", status));
        status = ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        strcpy(ctx->error_param, INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS CMDCService_EndJsonResponse(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t *json_resp = &ctx->json_resp;

    DIAG_DECLARE_FUNCTION(("CMDCService_EndJsonResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Check if data is found, else send EDataUnavailable as JSON error */
    if (ctx->cmdc_json_resp.count)
    {
        if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_Common_Header_To_JSON(json_resp,
                        ctx->cmdc_json_resp.count)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_EndJsonResponse: VWS_Format_Common_Header_To_JSON Failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_CMDC_Error_To_JSON(json_resp, NULL, NULL)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_EndJsonResponse: VWS_Format_CMDC_Error_To_JSON Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("CMDCService_EndJsonResponse: VWS_JSON_EndObject Failed "));
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_SUCCESS);

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp, TRUE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Flush_Buffer Failed "));
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            status = ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy(ctx->error_param, INTERNAL_ERROR_SOURCE);
        }
    }
    else
    {
        status = ctx->status = DP_API_STATUS_NO_DATA;
        strcpy(ctx->error_param, INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS CMDCService_ComposeAndSendJsonError(DPA_SERVICE_CONTEXT *ctx)
{
    DIAG_DECLARE_FUNCTION("CMDCService_ComposeAndSendJsonError");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    /* Check if buffer is filled, if yes clear the json buffer */
    if(ctx->json_resp.buffer)
    {
        status = VWS_JSON_Clear_Buffer(&ctx->json_resp);
    }
    else
    {
        /* Create and Init context for composing error response */
        status = InitJSONResponse(&ctx->json_resp, ctx->request_params);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (ctx->error_param[0] == '\0')
        {
            /* An Error has found but not the description, hence update it properly */
            ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy(ctx->error_param, INTERNAL_ERROR_SOURCE);
        }
        ctx->status = DPA_JSON_CMDC_ComposeJsonError(&ctx->json_resp, ctx->status, ctx->error_param);
        ctx->status |= VWS_JSON_Context_Term(&ctx->json_resp);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS CMDCService_AddServiceRecToJSON(DPA_SERVICE_CONTEXT *ctx)
{
    USHORT  idx = 0;
    BYTE    *token = 0;
    SHORT   len = 0;
    SHORT   value = 0;

    ULONG   utf8_str_len = 0;
    BYTE    *bool_str[] = {"false", "true"};
    ULONG   flag = 0;
    SYSTEM_FLAG sys_flag = {0};
    unsigned long long triplet = 0;
    VWS_JSON_Context_t *json = &ctx->json_resp;
    const BYTE    *utf8_str = NULL;
    const BYTE    *buff = 0;
    UBYTE service_id[32] = {0};

    DIAG_DECLARE_FUNCTION("CMDCService_AddServiceRecToJSON");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return DP_API_STATUS_NOT_OK;
    }

    ctx->status = DP_API_STATUS_OK;
    if (!json->firstItem)
    {
        json->buffer[json->offset++] = ',';
        json->buffer[json->offset++] = '\n';
    }
    else
    {
        json->buffer[json->offset++] = '\n';
    }
    json->firstItem = false;

    /* ULive01955835 :
       The service "Name, Description and Provider" is always in DVB string format
       when metadata is received from broadcast HE (in current DB schema).
       This needs to be converted to UTF8 before giving it to application

       TODO: After DB config for UTF8 or DVB string is defined,
       then a check need to be added here before converting to UTF8
    */

    /* json->buffer has 1024+ space left, hence Service ID, LCN, */
    /* Service ID. */


    /* Service LCN */
    value = sqlite3_column_int(ctx->prepared_stmt, 1);
    json->offset += sprintf(&json->buffer[json->offset], "{\"logicalChannelNumber\": %d", value);

    /* Service id */
    /*  ServiceID is mandatory field for JSON but we may have NULL in Database in
        this case we will frame from triplet this is done at index 5,
        once we get the triplet.
    */
    buff = sqlite3_column_text(ctx->prepared_stmt, 0);
    if (buff)
    {
        json->offset += sprintf(&json->buffer[json->offset], ",\"id\": \"%s\"", buff);
        strcpy(service_id, buff);
    }

    /* Service Name */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, 2)))
    {
        JSON_RESP_FLUSH(json, len);
        buff = sqlite3_column_text(ctx->prepared_stmt, 2);
        if (buff &&
            (OK == ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)buff, &utf8_str, &utf8_str_len))
                 && utf8_str)
        {
            json->offset += sprintf(&json->buffer[json->offset], ",\"name\": \"%s\"", utf8_str);
    }
    }

    /* Service Description */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, 3)))
    {
        JSON_RESP_FLUSH(json, len);
        buff = sqlite3_column_text(ctx->prepared_stmt, 3);
        if (buff &&
            (OK == ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)buff, &utf8_str, &utf8_str_len))
                && utf8_str)
        {
            json->offset += sprintf(&json->buffer[json->offset], ",\"description\": \"%s\"", utf8_str);
    }
    }

    /* Service Provider */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, 4)))
    {
        JSON_RESP_FLUSH(json, len);
        buff = sqlite3_column_text(ctx->prepared_stmt, 4);
        if (buff &&
            (OK == ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)buff, &utf8_str, &utf8_str_len))
                && utf8_str)
        {
            json->offset += sprintf(&json->buffer[json->offset], ",\"provider\": \"%s\"", utf8_str);
    }
    }

    /* Service Locator and Service Channel */
    JSON_RESP_FLUSH(json, MAX_TEMP_BUFFER_LENGTH); /* Locator and Channel will not use more than 512 bytes */
    buff = sqlite3_column_text(ctx->prepared_stmt, 5);
    if (buff)
    {
    triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)buff);
    ctx->cmdc_json_resp.service_triplet = triplet;
    sprintf(f_buffer, "%hd/%hd/%lld", ctx->cmdc_json_resp.locator_index,
        ctx->cmdc_json_resp.count, triplet);
    json->offset += sprintf(&json->buffer[json->offset], ",\"locator\": \"%s\"", f_buffer);
    sprintf(f_buffer, "dvb://%x.%x.%x", EXTRACT_CHANNEL_URI(triplet));

    /* If Service ID is not found in Database, we are framing explicitly
       and adding to JSON
       i.e., In DVB we wont get ServiceID. So service ID field is null.
    */
    if (!service_id[0])
    {
        json->offset += sprintf(&json->buffer[json->offset], ",\"id\": \"%s\"", f_buffer);
        strncpy_s(service_id,sizeof(service_id), f_buffer, 32);
    }

    json->offset += sprintf(&json->buffer[json->offset], ",\"channel\": \"%s\"", f_buffer);
    }
    /* Update Locator Index for next time */
    if (ctx->cmdc_req.sort_order.sort_dir != ctx->cmdc_req.direction)
    {
        ctx->cmdc_json_resp.locator_index = (ctx->cmdc_json_resp.locator_index <= 0) ?
            ctx->cmdc_json_resp.count - 1 :  ctx->cmdc_json_resp.locator_index - 1;
    }
    else
    {
        ctx->cmdc_json_resp.locator_index++;
        if (ctx->cmdc_json_resp.locator_index >= ctx->cmdc_json_resp.count)
        {
            ctx->cmdc_json_resp.locator_index = 0;
        }
    }

    /* System Flag */
    flag = sqlite3_column_int(ctx->prepared_stmt, 6);
    memcpy((void *)&sys_flag , (const void *)&flag, sizeof(sys_flag));
    json->offset += sprintf(&json->buffer[json->offset], ",\"runningStatus\": %s",
        sys_flag.running_status? "true" : "false");
    json->offset += sprintf(&json->buffer[json->offset], ",\"drmProtected\": %s",
        bool_str[sys_flag.is_drm_protected]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"scheduleAvailable\": %s",
        bool_str[sys_flag.sch_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"nowNextAvailable\": %s",
        bool_str[sys_flag.pf_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"hidden\": %s",
        bool_str[sys_flag.is_hidden]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"recordControl\": \"%s\"",
        f_record_control[sys_flag.record_ctrl]);

    if (sys_flag.replay_ctrl < (sizeof(f_replay_control)/sizeof(f_replay_control[0])))
    {
    json->offset += sprintf(&json->buffer[json->offset], ",\"replayControl\": \"%s\"",
        f_replay_control[sys_flag.replay_ctrl]);
    }

    json->offset += sprintf(&json->buffer[json->offset], ",\"restartAvailable\": %s",
        bool_str[sys_flag.restart_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"catchupAvailable\": %s",
        bool_str[sys_flag.catch_up_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"cdvrAvailable\": %s",
        bool_str[sys_flag.cdvr_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"adult\": %s",
        bool_str[sys_flag.is_adult]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"storeAvailable\": %s",
        bool_str[sys_flag.store_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"isPlayable\": %s",
        bool_str[sys_flag.is_playable]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"relatedRecommendationsAvailable\": %s",
        bool_str[sys_flag.related_recommendations_available]);
    json->offset += sprintf(&json->buffer[json->offset], ",\"thirdPartyServices\": %s",
        bool_str[sys_flag.third_party_service]);

    /* Service Type */
    value = sqlite3_column_int(ctx->prepared_stmt, 7);
    json->offset += sprintf(&json->buffer[json->offset], ",\"type\": \"%d\"", value);

    /* Service Media */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, 8)))
    {
        JSON_RESP_FLUSH(json, len);
        buff = sqlite3_column_text(ctx->prepared_stmt, 8);
        json->offset += sprintf(&json->buffer[json->offset], ",\"media\": %s", buff);
    }

    /* Service Genre */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, 9)))
    {
        buff = sqlite3_column_text(ctx->prepared_stmt, 9);

        /* Make JSON Array of Genre List */
        idx = 0;
        memset((void *)f_buffer, 0, MAX_TEMP_BUFFER_LENGTH);
        token = strtok((char *)buff, ",");
        while( token != NULL )
        {
            if (!idx)
            {
                strcat(f_buffer, "[{");
                idx += 2;
            }
            else
            {
                strcat(f_buffer, "},{");
                idx += 3;
            }

            idx += sprintf(f_buffer+idx, "\"id\": %s", token);
            token = strtok(NULL, ",");
        }
        if (idx)
            strcat(f_buffer, "}]");

        JSON_RESP_FLUSH(json, idx);
        json->offset += sprintf(&json->buffer[json->offset], ",\"genre\": %s", f_buffer);
    }

    /* DRM Attributes  */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, 11)))
    {
        JSON_RESP_FLUSH(json, len);
        buff = sqlite3_column_text(ctx->prepared_stmt, 11);
        json->offset += sprintf(&json->buffer[json->offset], ",\"serviceNdsDrmAttributes\": %s", buff);
    }

    /* Service Deliveries */
    ctx->status = DPA_JSON_GetDeliveryParamsForService(json,ctx->cmdc_json_resp.service_triplet);

    if(STRNCMP(ctx->request_params->path, DPA_JSON_REQUEST_PATH_EVENT,
                                DPA_JSON_REQUEST_PATH_EVENT_LEN))

    {
        ctx->status = GetScheduleJsonResponse(ctx, service_id);
    }
    else
    {
    /* Close Service JSON Object */
    json->offset += sprintf(&json->buffer[json->offset], "}%s", "");
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS GetScheduleJsonResponse( DPA_SERVICE_CONTEXT *ctx, UBYTE *service_id)
{
    CMDC_JSON_RESPONSE_CBK cmdc_json_cbk = {0};
    UBYTE err_param[MAX_ERROR_LENGTH] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SERVICE_ID_AND_TRIPLET_INFO triplet_srv_id_map = {0};

    DIAG_DECLARE_FUNCTION("GetScheduleJsonResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    cmdc_json_cbk.service_triplet = ctx->cmdc_json_resp.service_triplet;
    cmdc_json_cbk.json_resp_cbk.json_response = &(ctx->json_resp);
    cmdc_json_cbk.triplet_srv_id_ptr = &triplet_srv_id_map;
    cmdc_json_cbk.direction = CMDC_SORT_DIR_ASC;
    strncpy(cmdc_json_cbk.service_id, service_id, strlen(service_id));

    status = GetScheduleParametersForEventRequest(ctx->request_params, &cmdc_json_cbk, err_param);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Start[%llu] End[%llu]",cmdc_json_cbk.event_time.window_start_time,
            cmdc_json_cbk.event_time.window_end_time));
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetScheduleList(&cmdc_json_cbk)))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,("DPA_JSON_GetScheduleList Failed"));
                SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                                    ctx->error_param, INTERNAL_ERROR_SOURCE);
            }
        }
    else
    {
        SET_ERROR_MESSAGE(ctx->status, DP_API_STATUS_INVALID_MANDATORY_PARAMETER,
                            ctx->error_param, "Event Start and End Time");
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static void GetPrepareStatementFromContext(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("ServiceQueryForServiceId_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (IS_HANDLE_NOT_VALID(ctx->handle_index))
    {
        if (ctx->cmdc_req.sort_order.sort_dir == ctx->cmdc_req.direction)
          ctx->prepared_stmt = DPA_JSON_PrepareNewServiceQuery
          (SERVICE_QUERY_ASCENDING, (ctx->req_type & PREPARE_STMT_INDEX_MASK));
        else
          ctx->prepared_stmt =
          DPA_JSON_PrepareNewServiceQuery
          (SERVICE_QUERY_DESCENDING, (ctx->req_type & PREPARE_STMT_INDEX_MASK));
    }
    else
    {
        if (ctx->cmdc_req.sort_order.sort_dir == ctx->cmdc_req.direction)
        {
            ctx->prepared_stmt =
            ctx->service_prep_stmt_handle[ctx->handle_index].serv_prep_stmt_asc[ctx->req_type & PREPARE_STMT_INDEX_MASK];
        }
        else
        {
            ctx->prepared_stmt =
            ctx->service_prep_stmt_handle[ctx->handle_index].serv_prep_stmt_desc[ctx->req_type & PREPARE_STMT_INDEX_MASK];
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);

}

