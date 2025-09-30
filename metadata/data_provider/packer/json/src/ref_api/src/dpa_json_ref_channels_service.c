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
*  File Name           : dpa_json_ref_channels_service.c
*  Author              :
*  Originated          :
*
*  Description         : This file handles /channels request and provide
*                        response in JSON format.
*
******************************************************************************/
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

#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_xml.h"
#include "cmc_util.h"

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
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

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

/* LPS includes */
#include "lpsapi_common.h"

/* Inter module includes */
#include "dp_api.h"
#include "dpa_json.h"
#include "dp_query.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "dpp_service_api.h"
#include "dp_db_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_util.h"
#include "dp_internal.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_internal.h"
#include "dpa_json_ref_channels.h"

/***************Static Macros*****************************************/

#define EXTRACT_CHANNEL_FROM_URI(params) (int)(params&0xFFFFL),\
                                (int)((params>>16)&0xFFFFL),\
                                (int)((params>>32)&0xFFFFL)

#define VWS_JSON_BUFFER_HEADROOM   1024u

#define JSON_RESP_FLUSH(json, len)   if (json->offset + len > json->bufSize - VWS_JSON_BUFFER_HEADROOM) \
                                        VWS_JSON_Flush_Buffer(json, false)

#define FORM_CHANNELS_ID_URL(href, channel_id) sprintf((char *)href, "/channels/%s", (const char*)channel_id)
#define FORM_SERVICE_REQUEST_URL(href, request) sprintf((char *)href, "%s", (const char*)request)
#define FORM_FAVOTITE_URL(href, user_id, channel_id) sprintf((char *)href, "/userProfiles/%d/settings/favoriteChannels/%s", user_id, (const char*)channel_id)


/***************Enumerations***************************************/

#define MAX_TEMP_BUFFER_LENGTH          512
#define PREPARE_STMT_INDEX_MASK         (0x000000FF)
#define SRV_FILTER_TYPE_MASK            (0x00FFFF00)
#define MAX_PREPARED_STATMENT           (6)

/***************Static Constants***************************************/

typedef void (*DPA_JSON_CHANNELS_Init)(void *ptr);
typedef void (*DPA_JSON_CHANNELS_RespInit)(void *ptr);
typedef void (*DPA_JSON_CHANNELS_PrepareSQL)(void *ptr);
typedef void (*DPA_JSON_CHANNELS_ExecSQL)(void *ptr);
typedef void (*DPA_JSON_CHANNELS_RespComplete)(void *ptr);
typedef void (*DPA_JSON_CHANNELS_CleanUp)(void *ptr);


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

typedef struct _CHANNELS_JSON_RESPONSE_
{
    unsigned long long service_triplet;
    ULONG event_id;
    SHORT lcn;
    SHORT skip_index;
    SHORT locator_index;
    SHORT count;
} CHANNELS_JSON_RESPONSE;

typedef struct _DPA_CLASS_T_
{
    DPA_JSON_CHANNELS_Init          InitClass;
    DPA_JSON_CHANNELS_RespInit      RespInit;
    DPA_JSON_CHANNELS_PrepareSQL    PrepareSQL;
    DPA_JSON_CHANNELS_ExecSQL       ExecSQL;
    DPA_JSON_CHANNELS_RespComplete  RespComplete;
    DPA_JSON_CHANNELS_CleanUp       CleanUp;
} DPA_CLASS;

typedef struct _DPA_SERVICE_CONTEXT_T_
{
    DPA_JSON_REQUEST_PARAMS         *request_params;
    CHANNELS_REQUEST                channel_req;
    RECORD_RANGE                    range[2];
    UBYTE                           *sql_stmt;
    UBYTE                           *sql_cond_stmt;
    sqlite3_stmt                    *prepared_stmt;
    VWS_JSON_Context_t              json_resp;
    CHANNELS_JSON_RESPONSE          serv_json_resp;
    BOOLEAN                         cond_flag;
    USHORT                          serv_query_cnt;
    REF_SERVICE_PREP_STMT_INDEX     prep_stmt_index;
    DPA_CLASS                       dpa_class;
    SYSTEM_STATUS                   status;
    UBYTE                           range_idx;
    SHORT                           handle_index;
    REF_SERVICE_PREP_STMT_HANDLES   *service_prep_stmt_handle;
    UBYTE user_id;
} DPA_SERVICE_CONTEXT;

/***************Static Variables***************************************/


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

static void Channels_ParseQuery(DPA_SERVICE_CONTEXT *ctx);
static void CalcRecCountAndUpdateRange(DPA_SERVICE_CONTEXT *ctx);
static int GetTotalCountClbk(void *pArg, int argc, char **argv,
    char **azColName);

static void InitClass(void *ptr);
static void CleanUpClass(void *ptr);

static void ServiceQueryForAll_RespInit(void *ptr);
static void ServiceQueryForAll_PrepareSQL(void *ptr);
static void ServiceQueryForAll_ExecSQL(void *ptr);
static void ServiceQueryForAll_RespComplete(void *ptr);


static SYSTEM_STATUS StartJsonResponse(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS EndJsonResponse(DPA_SERVICE_CONTEXT *ctx);
static SYSTEM_STATUS AddServiceRecToJSON(DPA_SERVICE_CONTEXT *ctx);

static void GetPrepareStatementFromContext(void *ptr);
static void AddLinksToResponse(DPA_SERVICE_CONTEXT *ctx,UBYTE* service_id,bool selfLink, bool is_favorite);

/***************Global Functions Definitions*****************************************/

/*****************************************************************************
 *  Function Name : DPA_JSON_REF_GetChannelsList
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

SYSTEM_STATUS DPA_JSON_REF_GetChannelsList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    DPA_SERVICE_CONTEXT ctx = {
                                .request_params           = request_params,
                                .channel_req              = {{{0}}},
                                .range                    = {{0}},
                                .sql_stmt                 = NULL,
                                .sql_cond_stmt            = NULL,
                                .prepared_stmt            = NULL,
                                .json_resp                = {0},
                                .serv_json_resp           = {0},
                                .cond_flag                = FALSE,
                                .serv_query_cnt           = 0,
                                .prep_stmt_index          = REF_PREP_STMT_IDX_GET_SERVICE_INFO,
                                .dpa_class                = {InitClass, 0},
                                .status                   = DP_API_STATUS_OK,
                                .range_idx                = 0,
                                .handle_index             = INVALID_HANDLE,
                                .service_prep_stmt_handle = NULL,
                                .user_id = ILLEGAL_USER_ID
                                };
    DPA_CLASS   *dpa_class    = &ctx.dpa_class;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetServiceList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!DPA_JSON_REF_IsValidChannelRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_IsValidChannelRequest failed"));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    do
    {
        Channels_ParseQuery(&ctx);

        if (!SYSTEM_STATUS_IS_OK(ctx.status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseCMDCQuery Failed. status: %x", ctx.status));
            break;
        }

        dpa_class->InitClass((DPA_SERVICE_CONTEXT *)&ctx);
        if (!SYSTEM_STATUS_IS_OK(ctx.status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("InitClass Failed. status: %x", ctx.status));
            break;
        }

        dpa_class->RespInit((DPA_SERVICE_CONTEXT *)&ctx);
        if (!SYSTEM_STATUS_IS_OK(ctx.status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Init_Resp Failed. status: %x", ctx.status));
            break;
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
    }while(0);

    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        /* Need NULL check since initialization may not be completed*/
        if (!ctx.json_resp.buffer)
        {
            if (SYSTEM_STATUS_IS_OK(DPA_JSON_REF_InitJSONResponse(&ctx.json_resp, ctx.request_params)))
            {
                DPA_JSON_REF_FormErrorJson(&ctx.json_resp, ctx.status);
                VWS_JSON_Context_Term(&ctx.json_resp);
            }
            else
            {
                ctx.status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            DPA_JSON_REF_FormErrorJson(&ctx.json_resp, ctx.status);
        }
        /* Need NULL check since initialization may not be completed*/
        if (dpa_class->CleanUp)
        {
            dpa_class->CleanUp((DPA_SERVICE_CONTEXT *)&ctx);
        }
    }
    else
    {
        dpa_class->RespComplete((DPA_SERVICE_CONTEXT *)&ctx);
        dpa_class->CleanUp((DPA_SERVICE_CONTEXT *)&ctx);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx.status);
    return ctx.status;
}


static void Channels_ParseQuery(DPA_SERVICE_CONTEXT *ctx)
{

    DIAG_DECLARE_FUNCTION(("Channels_ParseQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Setting some default values */
    memset((void *)&ctx->channel_req, 0, sizeof(ctx->channel_req));
    ctx->channel_req.direction = CHANNELS_SORT_DIR_ASC;
    ctx->channel_req.sort_order.sort_dir = CHANNELS_SORT_DIR_ASC;
    ctx->channel_req.sort_order.sort_type = CHANNELS_SORT_BY_CH_NUM;
    ctx->channel_req.is_genre = FALSE;
    ctx->serv_json_resp.locator_index = 0;


    if (!ctx->request_params->query || !ctx->request_params->query_length)
    {
        ctx->status = DP_API_STATUS_OK;
        goto Exit;
    }

Exit:

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static int GetTotalCountClbk(void *pArg, int argc, char **argv, char **azColName)
{
    USHORT *count = (USHORT *)pArg;

    DIAG_DECLARE_FUNCTION("GetTotalCountClbk");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (argv[0])
    {
        *count = atoi(argv[0]);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, SQLITE_OK);
    return SQLITE_OK;
}

static void CalcRecCountAndUpdateRange(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS           status = DP_API_STATUS_OK;
    ULONG                   sqlite_status = SQLITE_ERROR;
    USHORT                  total_count = 0;
    USHORT                  loc_total_count = ctx->channel_req.loc.total_count;
    /* USHORT  req_count       = ctx->channel_req.count; */
    USHORT                  resp_count = 0;
    USHORT                  start_idx = 0;
    UBYTE                   total_count_stmt[DPA_TEMP_STRING_LENGTH_256B] = {0};
    CHANNELS_SORT_DIRECTION dir = CHANNELS_SORT_DIR_ASC;
    sqlite3                 *db_handle = NULL;
    DBC_CLIENT_HANDLE       client_handle = DPA_JSON_REF_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("CalcRecCountAndUpdateRange");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch (ctx->prep_stmt_index)
    {
        case REF_PREP_STMT_IDX_GET_SERVICE_INFO:
            strcpy_s((char*)total_count_stmt,DPA_TEMP_STRING_LENGTH_256B,(char *)sql_queries_for_total_count[REF_PREP_STMT_IDX_GET_SERVICE_INFO]);
            break;
        default:
            break;
    }

    {
        #ifdef ENABLE_IBSI_SUPPORT
        status = DBC_IBSI_AcquireDBAccess(client_handle, DBC_IBSI_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle);
        #else
        status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle);
        #endif
        if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in CalcRecCountAndUpdateRange DBC_IBSI_AcquireDBAccess/DBC_AcquireDBAccess..."));
        }
        else
        {
            sqlite_status = sqlite3_exec(db_handle, (const char *)total_count_stmt,
                GetTotalCountClbk, (void *)&total_count, NULL);
            if (sqlite_status != SQLITE_OK)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CalcRecCountAndUpdateRange: Error while"
                    " executing Total Count query : [%s]", sqlite3_errmsg(db_handle)));
                ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                goto Exit;
            }
        }
    }

    ctx->serv_json_resp.count = total_count;
    if (!total_count)
    {
        /* Total Count == 0, return "data not available error"*/
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CalcRecCountAndUpdateRange: "
            "No records found.. [%d][%d]", loc_total_count, total_count));
        ctx->status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }
    else if (loc_total_count && loc_total_count != total_count)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CalcRecCountAndUpdateRange: Invalid Locator..."));
        ctx->status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }
    else
    {
        /* Pagination not handled now */
        resp_count = total_count;
        /* resp_count = (req_count) ? ((req_count > total_count) ? total_count : req_count) : */
        /*     ((DEFAULT_COUNT > total_count) ? total_count : DEFAULT_COUNT); */
    }

    /* Effective direction is backward direction.
            If ((Sort = BW && Dir = FW) || (Sort = FW && Dir == BW))
       Effective direction is Forward direction.
            If((Sort = FW && Dir = FW) || (Sort = BW && Dir == BW)) */
    dir = (ctx->channel_req.sort_order.sort_dir == ctx->channel_req.direction) ?
        CHANNELS_SORT_DIR_ASC : CHANNELS_SORT_DIR_DEC ;

    if (dir == CHANNELS_SORT_DIR_ASC)
        start_idx = (SHORT)ctx->serv_json_resp.locator_index + ctx->serv_json_resp.skip_index;
    else
    {
        ctx->serv_json_resp.locator_index = (!loc_total_count)? (total_count - 1) : ctx->serv_json_resp.locator_index;
        start_idx = (total_count-1) - ((SHORT)ctx->serv_json_resp.locator_index - ctx->serv_json_resp.skip_index);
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

    ctx->serv_json_resp.locator_index = (dir == CHANNELS_SORT_DIR_ASC) ? ctx->range[0].start :
        ((total_count - 1) - ctx->range[0].start);

Exit:
    if(db_handle)
    {
        #ifdef ENABLE_IBSI_SUPPORT
        if (!SYSTEM_STATUS_IS_OK(DBC_IBSI_ReleaseDBAccess(client_handle,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in CalcRecCountAndUpdateRange DBC_IBSI_ReleaseDBAccess..."));
        }
        #else
        if (!SYSTEM_STATUS_IS_OK(DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in CalcRecCountAndUpdateRange DBC_ReleaseDBAccess..."));
        }
        #endif
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
    return;
}

static void InitClass(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    NVRAM_ACTIVE_USER active_user = {0};

    DIAG_DECLARE_FUNCTION("InitClass");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    ctx->status                 = DP_API_STATUS_OK;
    ctx->dpa_class.RespInit     = ServiceQueryForAll_RespInit;
    ctx->dpa_class.ExecSQL      = ServiceQueryForAll_ExecSQL;
    ctx->dpa_class.RespComplete = ServiceQueryForAll_RespComplete;
    ctx->dpa_class.CleanUp      = CleanUpClass;

    if (CLIENT_IsUserProfileEnabled() == TRUE)
    {
        if (STORAGE_API_GetActiveUser(&active_user) == OK)
        {
            ctx->user_id = active_user.user_id;
        }
    }

    switch (ctx->prep_stmt_index)
    {
        case REF_PREP_STMT_IDX_GET_SERVICE_INFO:
            ctx->dpa_class.PrepareSQL   = ServiceQueryForAll_PrepareSQL;
            break;

        default:
            break;

    }

    /* Get the free handle of service DB */
   if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(REF_SERVICE_DB_HANDLE,
                                (void **)&ctx->service_prep_stmt_handle, &ctx->handle_index))
   {
       DIAG_LOG_ERROR(g_dp_diag_segment_id,
        ("Failed to get the DPA_JSON_LockAndGetFreeDBHandle INDEX[%d]", ctx->handle_index));
   }
    CalcRecCountAndUpdateRange(ctx);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void CleanUpClass(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("CleanUpClass");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (ctx->prepared_stmt)
    {
       DP_SQLITE3_RESET(ctx->prepared_stmt);
       DP_SQLITE3_CLEAR_BINDINGS(ctx->prepared_stmt);
    }

    if(IS_HANDLE_NOT_VALID(ctx->handle_index))
    {
        DPA_JSON_REF_ReleasePreparedQuery(ctx->prepared_stmt);
    }
    else
    {
        /* Release the free Service DB handle */
        if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(REF_SERVICE_DB_HANDLE, ctx->handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
        }
    }

    /* Status is not recorded as its it will over-write previous error status */
    if(DP_API_STATUS_OK != DPA_JSON_REF_ChannelsTermJSONResponse(&ctx->json_resp, ctx->sql_cond_stmt, ctx->sql_stmt))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_ChannelsTermJSONResponse Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void ServiceQueryForAll_RespInit(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("ServiceQueryForAll_RespInit");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!SYSTEM_STATUS_IS_OK(ctx->status = DPA_JSON_REF_InitJSONResponse(&ctx->json_resp, ctx->request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ServiceQueryForAll_RespInit: DPA_JSON_REF_InitJSONResponse Failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx->status = StartJsonResponse(ctx)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ServiceQueryForAll_RespInit: StartJsonResponse Failed "));
    }
}

static void ServiceQueryForAll_PrepareSQL(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;
    LONG     sqlite_status = SQLITE_OK;

    DIAG_DECLARE_FUNCTION("ServiceQueryForAll_PrepareSQL");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    GetPrepareStatementFromContext(ctx);
    if (!ctx->prepared_stmt)
    {
        ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        /*If the multi user fav is enabled and active user is set
         then user id is set as the filter on favorite.
         Other wise the query by default checks the service is favorite
        */
        if(ctx->user_id != ILLEGAL_USER_ID)
        {
            sqlite_status = sqlite3_bind_int64(ctx->prepared_stmt, 1, ctx->user_id);
        }
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(ctx->prepared_stmt,
             SERVICE_QUERY_BIND_IDX_NON_GENRE , REF_DEFAULT_GENRE_VALUE)))
        {
             DIAG_LOG_ERROR(g_dp_diag_segment_id,
                 ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sqlite_status));
        }
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(ctx->prepared_stmt,
             SERVICE_QUERY_BIND_IDX_NON_CHANNELTYPE, REF_DEFAULT_CHANNELTYPE_VALUE)))
        {
             DIAG_LOG_ERROR(g_dp_diag_segment_id,
                 ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sqlite_status));
        }

        /*TODO : Need to add followings for pagination
        sqlite_status = sqlite3_bind_int(ctx->prepared_stmt, 1, ctx->range[ctx->range_idx].start);
        sqlite_status = sqlite3_bind_int(ctx->prepared_stmt, 2, ctx->range[ctx->range_idx].total);
        */
    }

    if (sqlite_status != SQLITE_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ServiceQueryForAll_PrepareSQL: Bind Failed."));
        ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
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
            AddServiceRecToJSON(ctx);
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
            ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        sqlite_status = sqlite3_step(ctx->prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    /* Try resetting & clearing bindings, ignore any errors */
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(ctx->prepared_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_reset: Failed: status:%d",
            sqlite_status));
        ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    /* Clear bindings if any */
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(ctx->prepared_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_clear_bindings: Failed: status:%d",
            sqlite_status));
        ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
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
        DPA_JSON_REF_FormErrorJson(&ctx->json_resp, ctx->status);
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(ctx->status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_EndArray: VWSS_JSON_EndArray Failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(ctx->status = EndJsonResponse(ctx)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("EndJsonResponse Failed :status [0X%x]",
                ctx->status));
        }

        if (!SYSTEM_STATUS_IS_OK(ctx->status))
        {
            /* In case there is an error while finalizing response */
            DPA_JSON_REF_FormErrorJson(&ctx->json_resp, ctx->status);
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("\n  JSON RESPONSE:\n %s \n\n",
        ctx->json_resp.buffer? ctx->json_resp.buffer: "NULL Response"));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}


/*****************************************************************************
 *  Function Name : StartJsonResponse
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
static SYSTEM_STATUS StartJsonResponse(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("StartJsonResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartJsonResponse: VWS_JSON_StartObject Failed "));
    }

    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
             JSON_FIELD_ITEM_TOTAL_CHANNELS,ctx->serv_json_resp.count)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartJsonResponse: VWS_JSON_AddItem Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_ITEM_CHANNELS)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartJsonResponse: VWS_JSON_AddItem Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartJsonResponse: VWS_JSON_StartArray Failed "));
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartJsonResponse: 0x:%x", status));
        status = ctx->status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS EndJsonResponse(DPA_SERVICE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t *json_resp = &ctx->json_resp;

    DIAG_DECLARE_FUNCTION(("EndJsonResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Check if data is found, else send EDataUnavailable as JSON error */
    if (ctx->serv_json_resp.count)
    {

        /* Add links for the service list */
        /* Pass the selfLink parameter as false */
        AddLinksToResponse(ctx,ctx->request_params->path,false,false);

        if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndJsonResponse: VWS_JSON_EndObject Failed "));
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
        }
    }
    else
    {
        status = ctx->status = DP_API_STATUS_SUCCESS_NO_DATA;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS AddServiceRecToJSON(DPA_SERVICE_CONTEXT *ctx)
{
    SHORT               len = 0;
    SHORT               value = 0;
    ULONG               flag = 0, fav_flag = 0;
    SYSTEM_FLAG         sys_flag = {0};
    unsigned long long  triplet = 0;
    VWS_JSON_Context_t  *json = &ctx->json_resp;
    UBYTE               *buff = 0;
    UBYTE               service_id[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE               temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    USHORT              service_type = 0;


    DIAG_DECLARE_FUNCTION("AddServiceRecToJSON");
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

    VWS_JSON_StartObject(json);
    /* Service LCN */
    value = sqlite3_column_int(ctx->prepared_stmt, SERVICE_COL_IDX_S_LCN);
    sprintf((char*)temp_str,"%d",value);
    VWS_Format_String_Property_To_JSON(json, JSON_REF_FLD_CHANNEL_NUMBER, (const char*)temp_str);

    /* Service Name */
    if ((len = sqlite3_column_bytes(ctx->prepared_stmt, SERVICE_COL_IDX_S_NAME)))
    {
        buff = (UBYTE *) sqlite3_column_text(ctx->prepared_stmt, SERVICE_COL_IDX_S_NAME);

        if (buff)
        {
            VWS_Handle_Conversions(json, JSON_REF_FLD_CHANNEL_NAME, (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON);
        }
    }


    /* Service Locator and Service Channel */
    buff = (UBYTE *) sqlite3_column_text(ctx->prepared_stmt, SERVICE_COL_IDX_S_SERVICETRIPLET);
    if (buff)
    {
        memset_s((void*)temp_str,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
        triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)buff);
        sprintf((char*)temp_str, "dvb://%x.%x.%x", EXTRACT_CHANNEL_FROM_URI(triplet));
        VWS_Format_String_Property_To_JSON(json, JSON_REF_FLD_ID, (const char *)temp_str);
        strcpy_s((char*)service_id,DPA_TEMP_STRING_LENGTH_256B,(char*)temp_str);
    }

    /* Update Locator Index for next time */
    if (ctx->channel_req.sort_order.sort_dir != ctx->channel_req.direction)
    {
        ctx->serv_json_resp.locator_index = (ctx->serv_json_resp.locator_index <= 0) ?
            ctx->serv_json_resp.count - 1 :  ctx->serv_json_resp.locator_index - 1;
    }
    else
    {
        ctx->serv_json_resp.locator_index++;
        if (ctx->serv_json_resp.locator_index >= ctx->serv_json_resp.count)
        {
            ctx->serv_json_resp.locator_index = 0;
        }
    }

    /* System Flag */
    flag = sqlite3_column_int(ctx->prepared_stmt, SERVICE_COL_IDX_S_SYSTEMFLAGS);
    memcpy_s((void *)&sys_flag,sizeof(ULONG),(const void *)&flag,sizeof(ULONG));
    VWS_Format_Bool_Property_To_JSON(json, JSON_REF_FLD_PLAYABLE, sys_flag.is_playable);

    /* Service lock */
    flag = sqlite3_column_int(ctx->prepared_stmt, SERVICE_COL_IDX_S_BLOCKED);
    VWS_Format_Bool_Property_To_JSON(json, JSON_REF_FLD_BLOCKED, flag);

    /* Service Favorite*/
    fav_flag = sqlite3_column_int(ctx->prepared_stmt, SERVICE_COL_IDX_S_FAVORITE);
    VWS_Format_Bool_Property_To_JSON(json, JSON_REF_FLD_FAVORITE, fav_flag);

    /* Service Type */
    service_type = sqlite3_column_int(ctx->prepared_stmt, SERVICE_COL_IDX_S_TYPE);
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
    if (SYSTEM_STATUS_IS_OK(DPA_DB_GetChannelTypeValues(service_type, (char *)temp_str)))
    {
        VWS_Format_String_Property_To_JSON(json, JSON_REF_FLD_CHANNEL_TYPE, (const char *)temp_str);
    }

    /* video format*/
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
    if (SYSTEM_STATUS_IS_OK(DPA_JSON_REF_GetVideoFormat(service_type, 0, temp_str)))
    {
        VWS_Format_String_Property_To_JSON(json, JSON_REF_FLD_VIDEO_FORMAT, (const char*)temp_str);
    }

    /* Add genre information */
    buff = NULL;
    if((buff = (UBYTE *)sqlite3_column_text(ctx->prepared_stmt, SERVICE_COL_IDX_S_GENRE)))
    {
        DPA_JSON_REF_AddGenreToJson(json, buff);
    }

    /* Create the _links field per instance*/
    AddLinksToResponse(ctx,service_id,true,fav_flag);

    VWS_JSON_EndObject(json);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
    return DP_API_STATUS_OK;
}


static void GetPrepareStatementFromContext(void *ptr)
{
    DPA_SERVICE_CONTEXT *ctx = (DPA_SERVICE_CONTEXT *)ptr;

    DIAG_DECLARE_FUNCTION("GetPrepareStatementFromContext");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (IS_HANDLE_NOT_VALID(ctx->handle_index))
    {
        ctx->prepared_stmt = DPA_JSON_REF_PrepareNewServiceQuery(ctx->prep_stmt_index);
    }
    else
    {
        ctx->prepared_stmt = ctx->service_prep_stmt_handle[ctx->handle_index].ref_serv_prep_stmt_list[ctx->prep_stmt_index];
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ctx->status);
}

static void AddLinksToResponse(DPA_SERVICE_CONTEXT *ctx,UBYTE* service_id,bool selfLink, bool is_favorite)
{

    UBYTE               href [VWS_MAX_URI_LEN] = {0};
    VWS_JSON_Context_t  *json = &ctx->json_resp;
    UBYTE               encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    VWS_JSON_AddItem(json, (const char*)JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json);

    if (selfLink == true) {
        /*Update the individual self link*/
        VWS_JSON_URI_Encode((char*)service_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str);
        FORM_CHANNELS_ID_URL(href, encoded_str);

        /* Include favorite link*/
        memset_s((void*)href, VWS_MAX_URI_LEN, 0, VWS_MAX_URI_LEN);
        FORM_FAVOTITE_URL(href, (ctx->user_id == ILLEGAL_USER_ID ? 0 : ctx->user_id), encoded_str);
        if (is_favorite)
        {
            VWS_Format_Link_To_JSON (json,(const char *)"favorites_remove",
                                      (const char*) href, (const char *)HTTP_REQ_DELETE, false);
        }
        else
        {
            VWS_Format_Link_To_JSON (json,(const char *)"favorites_add",
                                      (const char*) href, (const char *)HTTP_REQ_POST, false);
        }
    }
    else
    {
        /*Update the service link*/
        FORM_SERVICE_REQUEST_URL(href,ctx->request_params->path);
    }

    VWS_Format_Link_To_JSON (json,(const char *)JSON_FIELD_LINK_SELF,
                 (const char*) href, (const char *)HTTP_REQ_GET, false);

    VWS_JSON_EndObject(json);

}
