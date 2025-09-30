/******************************************************************************
*           Copyright (c) 2006       : CISCO
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Utitlity Module for Planner DB access               *
*  File Name           :  pvrquery.c
*  Author              :
*  Originated          :                                                      *
*                                                                             *
*  Description         :   Interface to provide Utitlity for DB access         *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "sam.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "dp_mdm.h"

#include "apimdm.h"

/* Internal Includes */
#include "dp_internal.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"
#include "db_client_internal.h"

#include "transportstream.h"
#include "appbase.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "blocked.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "service_api.h"
#include "dbutil.h"
#include "db_util.h"

#ifdef FEATURE_IP_PDL
/*without this define basictypes.h is redefining ULONG, UBYTE, etc., which results in error*/
#ifndef MW_CORE
#define MW_CORE
#endif
#include "mspif.h"
#endif

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "pvrwrap_ctlg.h"
#include "pvr_util.h"
#include "pvrnvctlg.h"
#include "dvrctlg.h"
#include "pvr_prepared_query.h"
#include "dp_db_util.h"

#define DP_SIZEOF_AUDIO_COUNT_HOLDER            (2)
#define DP_SIZEOF_SUBTITLE_COUNT_HOLDER         (2)
#define DP_SIZEOF_KEYWORD_COUNT_HOLDER          (2)
#define DP_SIZEOF_AWARD_COUNT_HOLDER            (2)
#define DP_SIZEOF_CRITIC_REVIEWS_COUNT_HOLDER   (2)
#define DP_SIZEOF_CREDIT_COUNT_HOLDER           (2)
#define DP_SIZEOF_MEDIA_COUNT_HOLDER            (2)

#define BIT_OFFSET_8    (8)
#define BIT_OFFSET_16   (16)
#define BIT_OFFSET_24   (24)

#define NUM_OF_UPDATE_CONTENTS_01               (1)
#define NUM_OF_UPDATE_PROPERTIES                (2)

#define DYNAMIC_PROP_ILLEAGAL                   (0xFFFFFFFF)
#define FILTER_PARAMS_TO_TEMP_RECORDS           (2)
#define GET_DYNAMIC_MAP_SRC_TYPE(INDX)          f_dynamic_prop_map[INDX].type
#define GET_DYNAMIC_MAP_DATA_TYPE(INDX)         f_dynamic_prop_map[INDX].data_type
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
static UBYTE stripped_encoded_chars_in_search_str[MAX_DB_STRING_LENGTH] = {0};
#endif

#ifdef ENABLE_LP64_SUPPORT
#include<stdint.h>
#endif

/*!
 *   XTV date types Refer:E_XPROP_TYPE_
 */
typedef enum _pvrquery_prop_datatype_
{
    PVRQUERY_PROP_DATATYPE_INVALID,
    PVRQUERY_PROP_DATATYPE_LONG,
    PVRQUERY_PROP_DATATYPE_BOOL,
    PVRQUERY_PROP_DATATYPE_CHAR,
    PVRQUERY_PROP_DATATYPE_STRING,
    PVRQUERY_PROP_DATATYPE_DATA,
    PVRQUERY_PROP_DATATYPE_XI64
} PVRQUERY_PROP_DATATYPE;

typedef struct _dynamic_prop_map_
{
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE  type;
    ULONG                             prop;
    PVRQUERY_PROP_DATATYPE            data_type;
} DYNAMIC_PROP_MAP;

static DYNAMIC_PROP_MAP f_dynamic_prop_map[] = {
    {EMD_PLANNER_PROP_DYNAMIC_START,            DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID}, /* NONE - INVALID */
    /* XCATALOG Group */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,     DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - XCatalog Group Start */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,     DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - XCatalog Group End */

    /* MSP Group */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,     DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - MSP Group Start */
#ifdef FEATURE_IP_PDL
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP,      E_SESSION_PROP_SIZE_XFERRED, PVRQUERY_PROP_DATATYPE_LONG},   /*EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFERRED*/
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP,      E_SESSION_PROP_CURR_XFER_RATE, PVRQUERY_PROP_DATATYPE_LONG}, /*EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFER_RATE*/
#else
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP,      DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},   /*EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFERRED*/
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP,      DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},   /*EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFER_RATE*/
#endif /* FEATURE_IP_PDL */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,     DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - MSP Group End */

    /* SI Group */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,     DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - SI Group Start */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,     DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - SI Group End */

    /* PVR LOW LEVEL Group */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,          DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - PVR Low Level Group Start */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_PVR_LOW_LEVEL, DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_XI64},    /*EMD_PLANNER_PROP_DYNAMIC_DOWNLOADED_SIZE_BYTES*/
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_PVR_LOW_LEVEL, DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_LONG},    /*EMD_PLANNER_PROP_DYNAMIC_ESTIMATED_SIZE_KB*/
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,          DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID},/* NONE - INVALID - PVR Low Level Group End */
    {DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE,          DYNAMIC_PROP_ILLEAGAL, PVRQUERY_PROP_DATATYPE_INVALID} /* NONE - EMD_PLANNER_PROP_DYNAMIC_END */
};


typedef struct _CLIENT_PLANNER_MONITORED_PROPERTIES_
{
    DBC_CLIENT_HANDLE   handle;     /* Client handle, this shall be filled by DP. */
    uint32_t num_props;
    EMD_PLANNER_PROP*  interested_planner_props;
}CLIENT_PLANNER_MONITORED_PROPERTIES;

static CLIENT_PLANNER_MONITORED_PROPERTIES f_dbc_planner_client_prop[DBC_MAX_NUMBER_OF_CLIENT] = {{0}};

/*** Static function declaration ***/
static void PVRClient_NotifyDBUpdateOnRegisteredProperties(
                         _in_ DBP_CONTENT_ELEMENT content_element,
                         DBP_NOTIFY_PL* pl);

static BOOLEAN PlannerHandlePrivateSqlData(ULONG db_type, ULONG prop,
                    DBP_CONTENT_RES_PROP_VALUE *content_res_props, char *arg);
static ULONG PPVRGenericCallback(DP_SQL_EXEC_PARAM *params,
                                    int argc,
                                    char** argv,
                                    char** azColName);
static ULONG FormatPPVRQuerySelectProperties(
                                    _in_ ULONG db_type,
                                    _in_ DBP_CONTENT_REQ_PROP *select_props,
                                    _out_ UBYTE *sql_query);
static SYSTEM_STATUS AddContentToDB(_in_ DBP_CONTENT_ELEMENT    *content_element,
                                    _in_ ULONG                  *p_prog_id,
                                    _in_ ULONG                  num_of_contents,
                                    _in_ BOOLEAN                is_generate_prog_id);
static SYSTEM_STATUS AddContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                _in_ ULONG num_of_contents,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _out_ ULONG *out_prog_ids);

static void NotifyClient(_in_ ULONG reason, _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                         _in_ DBP_CONTENT_ELEMENT *content_element,_in_ ULONG num_of_programs,
                         _in_ BOOLEAN is_prg_id_available, ULONG *prog_id);

static BOOLEAN IsDynamicProperty(ULONG prop, ULONG *dynamic_map_indx);

static SYSTEM_STATUS GetStatusOfDynamicProgram(_in_ UBYTE *filter_str,
                    _in_ UBYTE *sql_query,
                    _out_ ULONG *prog_id,
                    _out_ BOOLEAN *is_dynamic,
                    _out_ ULONG *booking_status);

static SYSTEM_STATUS GetXcatalogDynamicProperties(_in_ ULONG prog_id,
                _in_ EMD_PLANNER_PROP prop,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props);

#ifdef FEATURE_IP_PDL
static SYSTEM_STATUS GetMSPDynamicProperties(_in_ ULONG prog_id,
                _in_ EMD_PLANNER_PROP prop,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props);
#endif /* FEATURE_IP_PDL */

static SYSTEM_STATUS HandleGetDynamicProperties(
                _in_ DBP_DYNAMIC_PROPERTY_SOURCE_TYPE src_type,
                _in_ ULONG prog_id,
                _in_ EMD_PLANNER_PROP prop,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props);

static SYSTEM_STATUS GetDynamicProperties(_in_ DBP_CONTENT_REQUEST *content_request,
                            _in_ UBYTE *sql_query,
                            _out_ DBP_CONTENT_RESULT *content_result);

static SYSTEM_STATUS UpdateBooleanProp(DBP_CONTENT_ELEMENT *content_element,
                                    EMD_PLANNER_PROP prop,
                                    uint32_t flag_value);

static SYSTEM_STATUS SetPlannerShowProp(DBP_CONTENT_ELEMENT *content_element,
                                    uint32_t show);

static void DoVacuum(void);

static SYSTEM_STATUS AddRBItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *content_element,
                                             _in_ ULONG num_of_contents, _in_ ULONG *program_id);

static SYSTEM_STATUS DeleteLocalCatalogItem(_in_out_ DP_DEL_CONTENT *program_content);

static SYSTEM_STATUS CatalogCommitDeleteItem(void *p_data);

#if ((defined ENABLE_IBSI_SUPPORT) && (defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM))
static void PreprocessBeforeDeletion(ULONG program_id);
static SYSTEM_STATUS InsertDeletedContentPoster(_in_ DBP_CONTENT_ELEMENT *content_element);
static STATUS DeletePoster(ULONG program_id );
#endif

/*** Extern functions ***/
extern void PVRCLIENT_NotifyClients(ULONG event, void *payload);
extern void PVRCLIENT_NotifyClient(DBC_CLIENT_HANDLE  handle, ULONG event, void *payload);


void DBP_RegisterClientMonitoredProperties(
                        DBC_CLIENT_HANDLE client_handle,
                        uint8_t num_props,
                        uint32_t*  interested_props);


#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
static void stripEncodingPrefix(sqlite3_context *context, int argc, sqlite3_value **argv);
#endif

/***************************************/
/* static function definitions - start */
/***************************************/

static BOOLEAN PlannerHandlePrivateSqlData(ULONG db_type, ULONG prop,
                    DBP_CONTENT_RES_PROP_VALUE *content_res_props, char *arg)
{
    BOOLEAN is_handled = TRUE;

    if (PVRDB_DB_TYPE_PLANNER != db_type)
        return FALSE;

    switch(prop)
    {
        /* Private values - start */
        case EMD_PLANNER_PROP_EVENT_REF:
        {
            DVB_EVENT_REF *event_ref = (DVB_EVENT_REF *)content_res_props->priv_value.priv_value;
            sqlite3_int64 event_triplet = (sqlite3_int64)DB_UTIL_Atoll((UBYTE *)arg);
            DP_GET_EVENT_REF(event_triplet, event_ref);
            break;
        }
        /* private values - end */

        default:
        {
            is_handled = FALSE;
            break;
        }
    }

    return is_handled;
}


static ULONG PPVRGenericCallback(DP_SQL_EXEC_PARAM *params,
                                    int argc,
                                    char** argv,
                                    char** azColName)
{
    USHORT  indx = 0;
    USHORT  argv_indx = 0;
    USHORT  result_offset = 0;
    ULONG   col_indx = EMD_PLANNER_PROP_MAX;
    ULONG   max_col_indx = EMD_PLANNER_PROP_MAX;
    DP_CONTENT_REQUEST_RESULT  *req_res = (DBP_CONTENT_REQUEST_RESULT *)params->buffer;
    PVRDB_SQL_DATATYPE type;

    PVR_DECLARE_FUNCTION("PPVRGenericCallback");
    PVR_LOG_INFO1(("PPVRGenericCallback : Collected idx[%d] max[%d] argc[%d]", (params->index + 1), params->max, argc));

    max_col_indx = DP_DB_GetSchemaPropCount(req_res->request->db_type);

    /* Increment this per callback hence total available results are known */
    req_res->result->total_available_results++;
    if (params->index < params->max)
    {
        /*
            Compute result_offset like below, since when number of rows of result are more than one,
            column index should be added with row offset. Since each row would contain fixed number of
            columns, it is enough to multiply params->index with number of columns to find offset
        */
        result_offset = params->index * req_res->request->content_req_prop.num_props;
        params->index++;
        for (indx = 0; indx < req_res->request->content_req_prop.num_props; indx++)
        {
            col_indx = req_res->request->content_req_prop.prop_id_list[indx];

            /*
             * PVR_LOG_INFO1(("PPVRGenericCallback : indx[%u] argv_indx[%u] col_indx[%u] argv[%p]",
             * indx, argv_indx, col_indx, argv[argv_indx]));
             */
            if (col_indx < max_col_indx)
            {
               type = DP_DB_GetSQLDataType(req_res->request->db_type, col_indx);
               if (NULL != argv[argv_indx])
               {
                   if (FALSE == PlannerHandlePrivateSqlData(req_res->request->db_type, col_indx,
                                    &(req_res->result->content_res_props[result_offset + indx]), argv[argv_indx]))
                   {
                           if (FALSE == HandleCommonSqlData(col_indx, type,
                                     &(req_res->result->content_res_props[result_offset + indx]), argv[argv_indx]))
                           {
                               PVR_LOG_INFO1(("PPVRGenericCallback: !!!! UNSUPPORTED property"));
                           }
                   }
               }
            }
            else if ((col_indx > EMD_PLANNER_PROP_VIRTUAL_START) && (col_indx < EMD_PLANNER_PROP_VIRTUAL_END))
            {
                /*  for managing virtual property callback */
                 if (req_res->result->resultCB)
                 {
                     req_res->result->resultCB (&(req_res->result->content_res_props[result_offset + indx]),
                     col_indx,argv[argv_indx],azColName);
                 }
            }
                argv_indx++;
        }
    }

    return 0;
}

static ULONG FormatPPVRQuerySelectProperties(
                                    _in_ ULONG db_type,
                                    _in_ DBP_CONTENT_REQ_PROP *select_props,
                                    _out_ UBYTE *sql_query)
{
    ULONG       indx = 0;
    USHORT      query_length = 0;

    PVR_DECLARE_FUNCTION("FormatPPVRQuerySelectProperties");
    PVR_LOG_INFO1(("FormatPPVRQuerySelectProperties"));

    query_length += sprintf((char *)(sql_query + query_length), SQL_SELECT);

    /* When number of requested props are 0, which means select everything */
    if (0 == select_props->num_props)
    {
        query_length += sprintf((char *)(sql_query + query_length), SQL_STAR);
    }

    for (indx = 0; indx < select_props->num_props; indx++)
    {
        query_length += sprintf((char *)(sql_query + query_length), "%s%s",
                            ((0 != indx) ? "," : ""),
                            DP_DB_GetPropertyName(db_type, select_props->prop_id_list[indx]));
    }

    PVR_LOG_INFO1(("FormatPPVRQuerySelectProperties: sql_query[%s]", sql_query));

    query_length += sprintf((char *)(sql_query + query_length), SQL_FROM " %s ", DP_DB_GetTableName(db_type));
    return query_length;
}

USHORT PVRQUERY_FormatContentQuery(_in_ ULONG db_type,
                                 _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                 _in_ UBYTE *sql_query,
                                 _in_ UBYTE *m_operator,
                                 _in_ UBYTE *conjunction,
                                 _in_ FORMAT_CONTENT_TYPE type)
{
    ULONG           indx = 0;
    USHORT          query_length = 0;
    BOOLEAN         is_update_field_added = TRUE;
    BOOLEAN         add_sync_update_flag = FALSE;
    PVRDB_SQL_DATATYPE prop_type = SQL_DATATYPE_NONE;
#ifndef FEATURE_VWS_SUPPORT
    UBYTE*      string = NULL;
    UBYTE*      local_string = NULL;
    USHORT      actual_string_len = 0;
    USHORT      max_string_len = 0;
#endif

    PVR_DECLARE_FUNCTION("FormatContentQuery");
    PVR_LOG(("FormatContentQuery"));

    /* Add property strings */
    for (indx = 0; indx < update_content_element->num_of_properties; indx++)
    {
        /* Add property values */
        prop_type = DP_DB_GetSQLDataType(db_type,
                        update_content_element->content_property[indx].pvr_property_id);

        /* Updating 'synchronisation with XDB' flag as 'FALSE' if the property going to set with XDB.
         * Once all the properties written to disk then XTV will set it to 'TRUE'.
         */
        if ((PVRDB_DB_TYPE_PLANNER == db_type) &&
            (FALSE == add_sync_update_flag) &&
            (FORMAT_CONTENT_TYPE_UPDATE == type) &&
            (TRUE == DP_DB_IsXTVProperty(db_type,
                            update_content_element->content_property[indx].pvr_property_id)))
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s%s%ld",
                PVRDB_GetPropertyName(EMD_PLANNER_PROP_IS_SYNC_WITH_XDB),
                (UBYTE *)"=",
                (ULONG)FALSE);

            query_length += sprintf((char *)(sql_query + query_length), ",");
            add_sync_update_flag = TRUE;
        }

        PVR_LOG(("FormatContentQuery: pvr_property_id [0x%x] prop_type[%d]",
            update_content_element->content_property[indx].pvr_property_id, prop_type));

        is_update_field_added = TRUE;
        switch(prop_type)
        {
            case SQL_DATATYPE_INTEGER:
            case SQL_DATATYPE_INT:
            case SQL_DATATYPE_CHAR:
            {
/*                PVR_LOG_INFO1(("FormatContentQuery: sql_query[%s] prop_name[%s] prop_value[%lu]",
                    sql_query, PVRDB_PROPERTY_NAME(update_content_element->content_property[indx].pvr_property_id),
                    update_content_element->content_property[indx].property_value.integer_value)); */
                query_length += sprintf((char *)(sql_query + query_length), "%s%s%ld",
                    DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id),
                    m_operator,
                    update_content_element->content_property[indx].property_value.integer_value);
            }
            break;

            case SQL_DATATYPE_VARCHAR:
            {
                /*
                 * (length+1) is needed because of prototype necessities of snprintf, ref man pages for help
                 * 1:NULL, 3:''= and strlen
                 */
#ifndef FEATURE_VWS_SUPPORT
                string = update_content_element->content_property[indx].property_value.char_value.char_value;
                max_string_len = update_content_element->content_property[indx].property_value.char_value.length;
                actual_string_len = max_string_len;

                if((PVRDB_DB_TYPE_PLANNER == db_type)
                    && (string != NULL)
                    && ((update_content_element->content_property[indx].pvr_property_id == EMD_PLANNER_PROP_TITLE)
                    || (update_content_element->content_property[indx].pvr_property_id == EMD_PLANNER_PROP_SYNOPSIS)
                    || (update_content_element->content_property[indx].pvr_property_id == EMD_PLANNER_PROP_DEFAULT_TITLE_NAME)))
                {
                    // Additional byte has been allocated for adding string format.
                    max_string_len+=2;
                    local_string = (UBYTE*)DP_Malloc(max_string_len);
                    if (local_string != NULL)
                    {
                        memset(local_string, 0x00, max_string_len);
                        if (FORMAT_CONTENT_TYPE_WHERE == type)
                        {
                            sprintf((char *)local_string,"%%%s",string);
                            actual_string_len++;
                        }
                        else
                        {
                            DPUTIL_ConvertToDVBString(string,local_string,&actual_string_len,max_string_len);
                        }
                        sqlite3_snprintf(
                            (actual_string_len + 1) + strlen((const char *)m_operator) + 2/*QUOTES*/ +
                            strlen((char *)DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id)),
                            (char *)(sql_query + query_length), "%s%s'%q'",
                            DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id),
                            m_operator,
                            local_string);

                        DP_Free(local_string);
                    }
                }
                else
#endif
                {
                    sqlite3_snprintf(
                        ( 2 + strlen((const char *)m_operator) + strlen((char *)DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id))),
                        (char *)(sql_query + query_length), "%s%s'",
                        DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id),
                        m_operator);

                    sqlite3_snprintf(
                        (update_content_element->content_property[indx].property_value.char_value.length + 1),
                        (char *)(sql_query + strlen((char *)sql_query)), "%q",
                        update_content_element->content_property[indx].property_value.char_value.char_value);

                    sprintf((char *)sql_query + strlen((char *)sql_query), "%c", '\'');
                }

                query_length = strlen((char *)(sql_query ));
            }
            break;

            case SQL_DATATYPE_INT64:
            {
                if ((PVRDB_DB_TYPE_PLANNER == db_type) &&
                    (EMD_PLANNER_PROP_EVENT_REF == update_content_element->content_property[indx].pvr_property_id))
                {
                    DVB_EVENT_REF *event_ref = (DVB_EVENT_REF *)update_content_element->content_property[indx].property_value.priv_value.priv_value;
                    sqlite3_int64 val = 0ULL;

                    val = DP_CREATE_EVENT_LOCATOR(event_ref->original_network_id, \
                            event_ref->transport_stream_id, \
                            event_ref->service_id, \
                            event_ref->event_id);

                    query_length += sprintf((char *)(sql_query + query_length), "%s%s%lld",
                        DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id),
                        m_operator,
                        val);
                }
                /* The properties which is 64 bit field in schema but not in its client like xcatalog, then it
                    will become a special member. Hence those fields had to be handled like the above event_ref.
                    Hence add all special properties above this and leave the only 64 bit fields to flow to else */
                else
                {
                    sqlite3_int64 val = 0ULL;

                    val = update_content_element->content_property[indx].property_value.dbp_xi64.val[1];
#ifdef ENABLE_LP64_SUPPORT
                    val = val << 32L;
#else
                    val = val << 32;
#endif
                    val |= update_content_element->content_property[indx].property_value.dbp_xi64.val[0];
                    query_length += sprintf((char *)(sql_query + query_length), "%s%s%lld",
                        DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id),
                        m_operator,
                        val);
                }
            }
            break;

            case SQL_DATATYPE_BLOB:
            {
                // try to convert this entire program to use prepare, bind and step
                UBYTE   *data = (UBYTE *)update_content_element->content_property[indx].property_value.priv_value.priv_value;
                ULONG   size = update_content_element->content_property[indx].property_value.priv_value.size;
                ULONG   full_size = 0;
                char    *temp_str = NULL;

                full_size = size + sizeof(ULONG) + 1; /* 4 bytes for length field, 1 for adding a NULL safely at end */
                temp_str = (char *)DP_Malloc(full_size);
                if (NULL != temp_str)
                {
                    temp_str[0] = (UBYTE)((size & 0x000000FF));
                    temp_str[1] = (UBYTE)((size & 0x0000FF00) >> BIT_OFFSET_8);
                    temp_str[2] = (UBYTE)((size & 0x00FF0000) >> BIT_OFFSET_16);
                    temp_str[3] = (UBYTE)((size & 0xFF000000) >> BIT_OFFSET_24);
                    memcpy(&temp_str[4], data, size);
                    temp_str[full_size - 1] = 0; /* For safety setting size + 1th byte as zero */
                    query_length += sprintf((char *)(sql_query + query_length), "%s%s'%s'",
                        DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id),
                        m_operator,
                        temp_str);
#if (PVR_DEBUG_LEVEL > 0)
                    if (size != strlen(data))
                    {
                        PVR_LOG_WARN(("SUSPICIOUS !!! : private blob is updated via exec, where in which blob contains null in data"));
                    }
#endif
                    DP_Free(temp_str);
                }
            }
            break;

            default:
                is_update_field_added = FALSE;
                PVR_LOG_INFO1(("FormatContentQuery : SQL_DATATYPE_NONE query[%s] Length [%d]",
                    sql_query, strlen((char *)sql_query)));
                break;
        }

        if ((FORMAT_CONTENT_TYPE_UPDATE == type)
            && (TRUE == is_update_field_added))
        {
            query_length += sprintf((char *)(sql_query + query_length), ",");
        }
        else if (NULL != conjunction)
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s", conjunction);
        }
    }

    /* To remove the last comma */
    if (TRUE == DPUTIL_RemoveLastStr((char *)sql_query, ","))
    {
        query_length--;
    }
    else if (NULL != conjunction)
    {
        if (TRUE == DPUTIL_RemoveLastStr((char *)sql_query, (char *)conjunction))
        {
            query_length -= strlen((const char *)conjunction);
        }
    }

    PVR_LOG_INFO1(("FormatContentQuery : query[%s] Length [%d]", sql_query, strlen((char *)sql_query)));
    return query_length;
}

#if ((defined ENABLE_IBSI_SUPPORT) && (defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM))
static void PreprocessBeforeDeletion(ULONG program_id)
{
    /* As of now preprocessing is done only for deleting the poster*/
    DeletePoster(program_id);
}
static STATUS DeletePoster(ULONG program_id)
{
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[EMD_POSTER_PROP_MAX] = INITIALIZE_DBP_CONTENT_PROPERTY;

    content_element.content_property = &update_prop[0];
    DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_POSTER_PROP_PROGRAMID, program_id, content_element.num_of_properties);

    return InsertDeletedContentPoster(&content_element);
}

static SYSTEM_STATUS InsertDeletedContentPoster(_in_ DBP_CONTENT_ELEMENT *content_element)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    ULONG           *p_prog_id = NULL;
    int             sql_step_status = SQLITE_OK;

    PVR_DECLARE_FUNCTION("InsertDeletedContentPoster");

    do
    {
        if(NULL == content_element)
        {
            PVR_LOG_FATAL(("No properties"));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_POSTER,content_element,
                        EMD_POSTER_PROP_PROGRAMID, (void **)&p_prog_id);

        if(status != DP_API_STATUS_OK)
        {
            PVR_LOG_FATAL(("PVRQUERY_GetContentPropValue failed with [0x%x]", status));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(DP_API_STATUS_OK != (status = PVRPREPAREDQUERY_InsertProps(PVRDB_DB_TYPE_POSTER,
            *p_prog_id,content_element, &sql_step_status)))
        {
            PVR_LOG_FATAL(("PVRPREPAREDQUERY_InsertProps failed with 0x%x", status));
            break;
        }
    } while (FALSE);

    return status;
}
#endif /* ENABLE_IBSI_SUPPORT */


/***************************************/
/* static function definitions - end   */
/***************************************/

/***************************************/
/* Global API definitions - start      */
/***************************************/

/* Utility to convert blob data into dec string  */
void ConvertDataToDecString(UBYTE *src, ULONG length, char *dest)
{
    ULONG indx = 0;

    for (indx = 0; indx < length; indx++)
    {
        dest[indx] = (char)((char)src[indx] + '0');
    }

    dest[indx] = 0;
}

/* Utility to convert dec string into blob data */
void ConvertDecStringToData(char *src, ULONG length, UBYTE *dest)
{
    ULONG indx = 0;

    for (indx = 0; indx < length; indx++)
    {
        dest[indx] = (UBYTE)((char)src[indx] - '0');
    }
}

int GetTableCount(ULONG *num_of_elements,
                         int argc,
                         char** argv,
                         char** azColName)
{
    char    *endptr = NULL;

    PVR_DECLARE_FUNCTION("GetTableCount");
    if (argv[0])
    {
        *num_of_elements = strtoul(argv[0], &endptr, 0);
    }
    PVR_LOG_INFO1(("GetTableCount: num_of_elements %lu", *num_of_elements));
    return OK;
}

BOOLEAN HandleCommonSqlData(EMD_PLANNER_PROP prop, PVRDB_SQL_DATATYPE type,
                                DBP_CONTENT_RES_PROP_VALUE *content_res_props, char *arg)
{
    BOOLEAN is_handled = TRUE;
    char    *endptr = NULL;

    PVR_DECLARE_FUNCTION("HandleCommonSqlData");
    PVR_LOG_FN_ENTRY();

    prop = prop; /* This prop is required only for debugging purpose, hence avoiding error */
    if (SQL_DATATYPE_INTEGER == type)
    {
        *(content_res_props->integer_value) = strtoul(arg, &endptr, 0);
        /*PVR_LOG_INFO1(("HandleCommonSqlData : Prop[%d], Integer value[%lu]",
            col_indx, *(content_res_props->integer_value)));*/
    }
    else if (SQL_DATATYPE_INT64 == type)
    {
        sqlite3_int64 val = (sqlite3_int64)DB_UTIL_Atoll((UBYTE *)arg);
#ifdef ENABLE_LP64_SUPPORT
        content_res_props->dbp_xi64->val[0] = (int)(val & 0x00000000FFFFFFFFLL);
        content_res_props->dbp_xi64->val[1] = (int)((val & 0xFFFFFFFF00000000LL) >> 32L);
#else
        content_res_props->dbp_xi64->val[0] = (ULONG)(val & 0x00000000FFFFFFFFLL);
        content_res_props->dbp_xi64->val[1] = (ULONG)((val & 0xFFFFFFFF00000000LL) >> 32);

#endif
        /*PVR_LOG_INFO1(("HandleCommonSqlData : Prop[%d], high val[%lu] low val[%lu]",
            col_indx, content_res_props->dbp_xi64->val[1], content_res_props->dbp_xi64->val[0]));*/
    }
    else if (SQL_DATATYPE_CHAR == type)
    {
        *(content_res_props->integer_value) = (UBYTE)strtoul(arg, &endptr, 0);
        /*PVR_LOG_INFO1(("HandleCommonSqlData : Prop[%d], Char value[%c]",
            col_indx, (UBYTE)(*(content_res_props->integer_value))));*/
    }
    else if (SQL_DATATYPE_VARCHAR == type)
    {
        UBYTE   *data = content_res_props->char_value.char_value;
        USHORT  length = 0;

        if (arg)
        {
            /* Unicode is not supported */
            APIStrLen((const UBYTE *)arg, &length);

            if (content_res_props->char_value.length < (ULONG)length)
            {
                length = (USHORT)content_res_props->char_value.length;
            }

            APIStrnCpy(data, (const UBYTE *)arg, length);

            /*  PVR_LOG_INFO1(("HandleCommonSqlData : Prop[%d], Byte array[%s]",
                    col_indx, data));*/
        }
    }
    else if (SQL_DATATYPE_BLOB == type)
    {
        UBYTE   *temp_arg = (UBYTE *)arg;
        UBYTE   *data = (UBYTE *)content_res_props->priv_value.priv_value;
        /*For fixing the Coverity Warning - Unintended sign extension */
        #ifdef ENABLE_LP64_SUPPORT
        uint32_t length = 0;
        #else
        ULONG   length = 0;
        #endif
        length = (temp_arg[0]);
        length |= (temp_arg[1] << BIT_OFFSET_8);
        length |= (temp_arg[2] << BIT_OFFSET_16);
        length |= (temp_arg[3] << BIT_OFFSET_24);

        if (content_res_props->priv_value.size < length)
        {
            length = content_res_props->priv_value.size;
        }
        else
        {
            content_res_props->priv_value.size = length;
        }

        memcpy(data, &temp_arg[sizeof(ULONG)], length);
    }
    else
    {
        is_handled = FALSE;
    }

    PVR_LOG_FN_EXIT (is_handled);
    return is_handled;
}

/* Retrieve the content list with the content properties both EMD_property and virtual- requested by the client
*   client will pass the complete sql query instead of filter.
* this api to be called only in planner collapsed use case at this moment,
*/
SYSTEM_STATUS DBP_GetContentBySqlQuery(_in_ DBP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_GetContentBySqlQuery");
    PVR_LOG_FN_ENTRY();
    status = PVRQUERY_GetContentBySqlQuery(content_request, content_result);

    if (DP_API_STATUS_OK == status)
    {
        /* this api has to be supported/modified for reminder properties, currently for planner collapsing
        *   this is not required, hence reminder properties is not handled.
        */
        /*PVR_WRAP_CTLG_GetContentByProp(content_request, content_result);*/
    }

    PVR_LOG_INFO1(("DBP_GetContentBySqlQuery: status[0x%x]", status));
    PVR_LOG_FN_EXIT (status);
    return status;
}


SYSTEM_STATUS PVRQUERY_GetContentBySqlQuery(_in_ DBP_CONTENT_REQUEST *content_request,
                                  _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS status    = DP_API_STATUS_OK;
    int sql_status          = SQLITE_OK;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    UBYTE       *err_msg    = 0;
    DP_SQL_EXEC_PARAM param = {0};
    DBP_CONTENT_REQUEST_RESULT req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;

    PVR_DECLARE_FUNCTION("PVRQUERY_GetContentBySqlQuery");
    PVR_LOG_INFO1(("PVRQUERY_GetContentBySqlQuery"));

    do
    {

        if (NULL == content_request->sql_str)
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        req_res.request = content_request;
        req_res.result = content_result;
        param.max = content_request->num_of_req_results;
        param.buffer = (void *)&req_res;
        PVR_LOG_INFO1(("PVRQUERY_GetContentBySqlQuery: sqlite3_exec: sql_query[%s] ", content_request->sql_str));

        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER,
                                                DBP_GetCurrentSystemMode());

        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("PVR DB Read handle is unavailable"));
            break;
        }
        sql_status = sqlite3_exec(
                            pvrdb_sql_handle->db_read_handle,
                            (char *)content_request->sql_str,
                            (void *)PPVRGenericCallback,
                            &param,
                            (char **)&err_msg);
        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);

        if (sql_status == SQLITE_OK)
        {
            /* content_result->total_available_results, should be changed based on how many results
                available (but filled less, due to memory) */
            content_result->total_available_results = param.index;
            content_result->num_of_results_filled = param.index;
        }

        status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
        PVR_LOG_INFO1(("PVRQUERY_GetContentBySqlQuery: sqlite3_exec: sql_status[%d] num results[%u] Err[%s]",
            sql_status, param.index, err_msg));
        if (err_msg != NULL)
        {
            sqlite3_free(err_msg);
        }

    } while (FALSE);

    return status;
}

/* Retrieve the content list with the content properties - requested by the client */
SYSTEM_STATUS DBP_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_GetContent");
    PVR_LOG_FN_ENTRY();

    switch (content_request->db_type)
    {
        /* Transcode GetContent going through */
        case PVRDB_DB_TYPE_TRANSCODE:
            status = PVRQUERY_GetContent(content_request, content_result);
            break;

        case PVRDB_DB_TYPE_SIGNUP:
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        case PVRDB_DB_TYPE_TRANS_SIGNUP:
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#ifdef PPVR_SERIES_SUPPORTED
            status = SIGNUPQUERY_GetContent(content_request, content_result);
#endif
            break;

        case PVRDB_DB_TYPE_PLANNER:
        default:
            status = PVRQUERY_GetContent(content_request, content_result);

            if (DP_API_STATUS_OK == status)
            {
                PVR_WRAP_CTLG_GetContentByProp(content_request, content_result);
            }
            break;
    }

    PVR_LOG_INFO1(("DBP_GetContent: status[0x%x]", status));
    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS PVRQUERY_GetContent(_in_ DP_CONTENT_REQUEST *content_request,
                                  _out_ DP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS status    = DP_API_STATUS_OK;
    int sql_status          = SQLITE_OK;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    USHORT      query_length= 0;
    UBYTE       *err_msg    = 0;
    UBYTE       *sql_query  = NULL;
    DP_SQL_EXEC_PARAM param = {0};
    DBP_CONTENT_REQUEST_RESULT req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    ULONG   cnt = 0;
    ULONG   dynamic_map_indx = 0;
    BOOLEAN is_regular_prop_queried = FALSE;
    BOOLEAN is_dynamic_prop_queried = FALSE;

    PVR_DECLARE_FUNCTION("PVRQUERY_GetContent");
    PVR_LOG_INFO1(("PVRQUERY_GetContent"));

    do
    {

        if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
        {
            status = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        for (cnt = 0; cnt < content_request->content_req_prop.num_props; cnt++)
        {
            if (TRUE == IsDynamicProperty(content_request->content_req_prop.prop_id_list[cnt], &dynamic_map_indx))
            {
                /* To see if we need to query for a dynamic property */
                is_dynamic_prop_queried = TRUE;
            }
            else
            {
                is_regular_prop_queried = TRUE;
            }
        }

        if (TRUE == is_regular_prop_queried)
        {
            query_length += FormatPPVRQuerySelectProperties(content_request->db_type,
                                            &(content_request->content_req_prop),
                                            (sql_query + query_length));
            query_length += sprintf((char *)(sql_query + query_length), SQL_WHERE);

            if (content_request->filter_str)
            {
                query_length += sprintf((char *)(sql_query + query_length), "%s",
                                            content_request->filter_str);
            }
            else
            {
                query_length += PVRQUERY_FormatContentQuery(content_request->db_type,
                                            &content_request->filter_content,
                                            (sql_query + query_length), (UBYTE *)SQL_EQUALS,(UBYTE *)SQL_AND,
                                            FORMAT_CONTENT_TYPE_WHERE);

                /* in order to fetch data based on start index */
                query_length += sprintf((char *)(sql_query + query_length),
                    " LIMIT %lu, %lu ", content_request->start_index,
                    content_request->num_of_req_results);
            }

            req_res.request = content_request;
            req_res.result = content_result;
            param.max = content_request->num_of_req_results;
            param.buffer = (void *)&req_res;
            PVR_LOG_INFO1(("DBP_GetContent: sqlite3_exec: sql_query[%s] ", sql_query));
            pvrdb_sql_handle = DP_DB_AcquireReadHandle(content_request->db_type, DBP_GetCurrentSystemMode());

            if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                PVR_LOG_FATAL(("PVR DB Read handle is unavailable"));
                break;
            }
            sql_status = sqlite3_exec(
                                pvrdb_sql_handle->db_read_handle,
                                (char *)sql_query,
                                (void *)PPVRGenericCallback,
                                &param,
                                (char **)&err_msg);
            DP_DB_ReleaseReadHandle(content_request->db_type, pvrdb_sql_handle);

            if (sql_status == SQLITE_OK)
            {
                /* content_result->total_available_results, should be changed based on how many results
                    available (but filled less, due to memory) */
                content_result->total_available_results = param.index;
                content_result->num_of_results_filled = param.index;
            }

            status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
            PVR_LOG_INFO1(("DBP_GetContent: sqlite3_exec: sql_status[%d] num results[%u] Err[%s]",
                sql_status, param.index, err_msg));
            if (err_msg != NULL)
            {
                sqlite3_free(err_msg);
            }
        }

        if (TRUE == is_dynamic_prop_queried)
        {
            memset(sql_query, 0, PVR_QUERY_SIZE);
            status |= GetDynamicProperties(content_request,
                                            sql_query,
                                            content_result);
            PVR_LOG_INFO1(("DBP_GetContent: dynamic updates status [0x%x]", status));
        }
    } while (FALSE);

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    return status;
}

static BOOLEAN IsDynamicProperty(ULONG prop, ULONG *dynamic_map_indx)
{
    BOOLEAN is_dynamic = FALSE;

    if ((prop > EMD_PLANNER_PROP_DYNAMIC_START) &&
        (prop < EMD_PLANNER_PROP_DYNAMIC_END))
    {
        is_dynamic = TRUE;
        *dynamic_map_indx = prop - EMD_PLANNER_PROP_DYNAMIC_START;
    }

    return is_dynamic;
}

static SYSTEM_STATUS GetStatusOfDynamicProgram(_in_ UBYTE *filter_str,
                    _in_ UBYTE *sql_query,
                    _out_ ULONG *prog_id,
                    _out_ BOOLEAN *is_dynamic,
                    _out_ ULONG *booking_status)
{
    #define DYNAMIC_PROGRAM_PROPERTY_COUNT  4
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    prop_id_list[DYNAMIC_PROGRAM_PROPERTY_COUNT];
    DBP_CONTENT_RES_PROP_VALUE  content_res_props[DYNAMIC_PROGRAM_PROPERTY_COUNT];
    DP_SQL_EXEC_PARAM   param = {0};
    DBP_CONTENT_REQUEST_RESULT  req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    BOOLEAN is_download = FALSE;
    DBP_MEDIA_SESSION_STATE state = DBP_SESSION_STATE_UNDEF;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    int     sql_status = SQLITE_OK;
    USHORT  query_length = 0;
    UBYTE   *err_msg = 0;
    PVR_DECLARE_FUNCTION("GetStatusOfDynamicProgram");

    prop_id_list[0] = EMD_PLANNER_PROP_PROGRAMID;
    prop_id_list[1] = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
    prop_id_list[2] = EMD_PLANNER_PROP_MSP_SESSION_STATE;
    prop_id_list[3] = EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS;
    content_request.filter_str = filter_str;
    content_request.content_req_prop.num_props = DYNAMIC_PROGRAM_PROPERTY_COUNT;
    content_request.content_req_prop.prop_id_list = (ULONG *)&prop_id_list[0];
    content_request.num_of_req_results = 1;

    content_result.content_res_props = &content_res_props[0];
    content_res_props[0].integer_value = prog_id;
    content_res_props[1].integer_value = (ULONG *)&is_download;
    content_res_props[2].integer_value = (ULONG *)&state;
    content_res_props[3].integer_value = (ULONG *)booking_status;

    query_length += FormatPPVRQuerySelectProperties(PVRDB_DB_TYPE_PLANNER,
                                    &(content_request.content_req_prop),
                                    (sql_query + query_length));
    query_length += sprintf((char *)(sql_query + query_length), SQL_WHERE);
    query_length += sprintf((char *)(sql_query + query_length), "%s",
                        content_request.filter_str);

    req_res.request = &content_request;
    req_res.result = &content_result;
    param.max = content_request.num_of_req_results;
    param.buffer = (void *)&req_res;
    PVR_LOG_INFO1(("GetStatusOfDynamicProgram: sqlite3_exec: sql_query[%s] ", sql_query));

    pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER,
                                            DBP_GetCurrentSystemMode());

    if(NULL != pvrdb_sql_handle && NULL != pvrdb_sql_handle->db_read_handle)
    {
        sql_status = sqlite3_exec(
                        pvrdb_sql_handle->db_read_handle,
                        (char *)sql_query,
                        (void *)PPVRGenericCallback,
                        &param,
                        (char **)&err_msg);
        if (err_msg != NULL)
        {
            sqlite3_free(err_msg);
        }

        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);
    }

    if (sql_status == SQLITE_OK)
    {
        content_result.num_of_results_filled = param.index;

        /* This logic can be extended regular recording in later sprints.
            To fetch recorded (for an ongoing recording content) duration */
        if ((is_download == TRUE) && (state != DBP_SESSION_STATE_COMPLETED))
        {
            *is_dynamic = TRUE;
        }
    }

    status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

    return status;
}

static SYSTEM_STATUS GetXcatalogDynamicProperties(_in_ ULONG prog_id,
                _in_ EMD_PLANNER_PROP prop,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_RESULT_PROPERTY property;

    property.pvr_property_id = prop;
    property.property_value = content_res_props;
    status = PVR_WRAP_CTLG_GetContent(prog_id, &property);
    return status;
}

#ifdef FEATURE_IP_PDL
static SYSTEM_STATUS GetMSPDynamicProperties(_in_ ULONG prog_id,
                _in_ EMD_PLANNER_PROP prop,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    ULONG           property_value;
    SESSION_PROPERTY            property = f_dynamic_prop_map[prop - EMD_PLANNER_PROP_DYNAMIC_START].prop;
    MEDIA_SESSION_HANDLE        session_handle;
    MEDIA_SESSION_QUERY_INFO    media_session_query = {0};
    PVR_DECLARE_FUNCTION("GetMSPDynamicProperties");

    if (DYNAMIC_PROP_ILLEAGAL != property)
    {
        media_session_query.query_type = E_QUERY_BY_XPROGRAM_ID;
        media_session_query.type.prog_id = prog_id;
        MSP_FindSession(media_session_query, &session_handle);
        status = MSP_GetMediaSessionProperty(session_handle,
                                            property,
                                            &property_value);
        if (MSP_STATUS_OK == status)
        {
            *(content_res_props->integer_value) = property_value;
            sstatus = DP_API_STATUS_OK;
        }
    }

    PVR_LOG_INFO1(("GetMSPDynamicProperties: sstatus[0x%x] "
        "property[%d] emd prop[%d] property_value[0x%x]\n",
        sstatus, property, prop, property_value));
    return sstatus;
}
#endif /* FEATURE_IP_PDL*/

static SYSTEM_STATUS HandleGetDynamicProperties(
                _in_ DBP_DYNAMIC_PROPERTY_SOURCE_TYPE src_type,
                _in_ ULONG prog_id,
                _in_ EMD_PLANNER_PROP prop,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    PVR_DECLARE_FUNCTION("HandleGetDynamicProperties");

    if ((DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_XCATALOG == src_type) ||
        (DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_PVR_LOW_LEVEL == src_type))
    {
        PVR_LOG_INFO1(("HandleGetDynamicProperties: XCATALOG OR PVR LOW LEVEL src_type %u\n", src_type));
        status = GetXcatalogDynamicProperties(prog_id, prop, content_res_props);
    }
#ifdef FEATURE_IP_PDL
    else if (DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP == src_type)
    {
        PVR_LOG_INFO1(("HandleGetDynamicProperties: DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP\n"));
        status = GetMSPDynamicProperties(prog_id, prop, content_res_props);
    }
#endif /* FEATURE_IP_PDL */
    else
    {
        PVR_LOG_INFO1(("HandleGetDynamicProperties: UNSUPPORTED SOURCE TYPE\n"));
    }

    PVR_LOG_INFO1(("HandleGetDynamicProperties: status[0x%x]\n", status));

    return status;
}

static SYSTEM_STATUS GetDynamicProperties(_in_ DBP_CONTENT_REQUEST *content_request,
                            _in_ UBYTE *sql_query,
                            _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    ULONG   prog_id = DBP_INVALID_PROGRAM_ID;
    BOOLEAN is_dynamic = FALSE;
    ULONG   booking_status = 0;
    UBYTE   filter_str[PVR_QUERY_SIZE_128] = {0};
    UBYTE   *p_filter_str = NULL;
    ULONG   cnt = 0;
    ULONG   dynamic_map_indx = 0;

    PVR_DECLARE_FUNCTION("GetDynamicProperties");

    do
    {
        if (content_request->filter_str)
        {
            p_filter_str = content_request->filter_str;
        }
        else
        {
            p_filter_str = filter_str;
            PVRQUERY_FormatContentQuery(PVRDB_DB_TYPE_PLANNER,
                                      &content_request->filter_content,
                                      p_filter_str,
                                      (UBYTE *)SQL_EQUALS,
                                      (UBYTE *)SQL_AND,
                                      FORMAT_CONTENT_TYPE_WHERE);
        }

        status = GetStatusOfDynamicProgram(p_filter_str,
                            sql_query,
                            &prog_id,
                            &is_dynamic,
                            &booking_status);
        if ((status != DP_API_STATUS_OK)
            || (is_dynamic == FALSE)
            || (prog_id == DBP_INVALID_PROGRAM_ID))
        {
            /* Wrong! query came for a dynamic property but content
                is not a dynamic content */
            PVR_LOG_INFO1(("MIGHT BE WRONG!!! query came for "\
                "a dynamic property but content is not a dynamic content\n",
                status, is_dynamic, prog_id));
            break;
        }

        PVR_LOG_INFO1(("GetDynamicProperties: status[0x%x] is_dynamic[%d] prog_id[%d]\n",
            status, is_dynamic, prog_id));
        for (cnt = 0; cnt < content_request->content_req_prop.num_props; cnt++)
        {
            if (TRUE == IsDynamicProperty(content_request->content_req_prop.prop_id_list[cnt], &dynamic_map_indx))
            {
                status = HandleGetDynamicProperties(
                                GET_DYNAMIC_MAP_SRC_TYPE(dynamic_map_indx),
                                prog_id,
                                content_request->content_req_prop.prop_id_list[cnt],
                                &(content_result->content_res_props[cnt]));
                if (DP_API_STATUS_OK == status)
                {
                    /* content_result->total_available_results, should be changed based on how many results
                        available (but filled less, due to memory) */
                    content_result->num_of_results_filled++;
                    content_result->total_available_results++;
                }

                PVR_LOG_INFO1(("GetDynamicProperties: a dynamic property[%d]"
                    "int_val[0x%x]\n",
                    content_request->content_req_prop.prop_id_list[cnt],
                    *(content_result->content_res_props[cnt].integer_value)));
            }
        }
    } while (FALSE);

    return status;
}

static SYSTEM_STATUS AddContentToDB(_in_ DBP_CONTENT_ELEMENT    *content_element,
                                    _in_ ULONG                  *p_prog_id,
                                    _in_ ULONG                  num_of_contents,
                                    _in_ BOOLEAN                is_generate_prog_id)
{
    SYSTEM_STATUS   sstatus         = DP_API_STATUS_OK;
    ULONG           prog_id         = DBP_INVALID_PROGRAM_ID;
    ULONG           count           = 0;
    BOOLEAN         db_access       = FALSE;
    int             sql_step_status = SQLITE_OK;

    PVR_DECLARE_FUNCTION("AddContentToDB");
    PVR_LOG_INFO1(("AddContentToDB"));

    do
    {
        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE))
        {
            PVR_LOG_FATAL(("Write DB Lock failed"));
            sstatus = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        db_access = TRUE;
        for (count = 0; count < num_of_contents; count++)
        {
            if (TRUE == is_generate_prog_id)
            {
                if (XSTATUS_OK != DBP_GetPlannerProgramID((XULONG *)p_prog_id))
                {
                    sstatus = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    prog_id = *p_prog_id;
                }
            }
            else
            {
                prog_id = *p_prog_id;
            }

            if (DBP_INVALID_PROGRAM_ID != prog_id)
            {
                sstatus = PVRPREPAREDQUERY_InsertProps(PVRDB_DB_TYPE_PLANNER, prog_id, content_element, &sql_step_status);
            }
        }
    } while (FALSE);

    if (TRUE == db_access)
    {
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }

    PVRQUERY_VacuumIfRequired(sql_step_status);

    PVR_LOG_INFO1(("status[0x%x]", sstatus));
    return sstatus;
}

void PVRQUERY_VacuumIfRequired(int sql_step_status)
{
    PVR_DECLARE_FUNCTION("PVRQUERY_VacuumIfRequired");

    if (SQLITE_FULL == sql_step_status)
    {
        DoVacuum();
    }

    PVR_LOG_FN_EXIT (0U);
    return;
}

static void DoVacuum(void)
{
    SYSTEM_STATUS status = OK;
    sqlite3 *db_handle = NULL;
    int sqlite_status = SQLITE_OK;
    char *err_msg = NULL;

    PVR_DECLARE_FUNCTION("DoVacuum");

    if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM))
    {
        PVR_LOG_FATAL(("DoVacuum : vacuum Lock failed"));
        status = ERROR;
    }
    else
    {
        if (DP_API_STATUS_OK != DBC_NotifyClient(DP_API_INVALID_HANDLE, EVENT_DBP_DB_CLOSED, NULL))
        {
            PVR_LOG_ERROR(("DoVacuum: DBC_NotifyClient Failed"));
            status = ERROR;
        }

        if(ERROR != status)
        {
            db_handle = PVRDB_GetDBHandle(DBP_GetCurrentSystemMode());
            if (NULL != db_handle)
            {
                sqlite_status = sqlite3_exec(db_handle,
                                             "VACUUM;",
                                             NULL,
                                             NULL,
                                             NULL);
                if (SQLITE_OK != sqlite_status)
                {
                    err_msg = (char *)sqlite3_errmsg(db_handle);
                    PVR_LOG_ERROR(("sqlite3_exec failed for VACCUM, sqlite_status = %d, "
                                        "err_msg = %s", sqlite_status, err_msg));
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }

            if (DP_API_STATUS_OK != DBC_NotifyClient(DP_API_INVALID_HANDLE, EVENT_DBP_DB_CREATED, NULL))
            {
                PVR_LOG_ERROR(("DoVacuum: DBC_NotifyClient Failed"));
                status = ERROR;
            }
        }

        if (DP_API_STATUS_OK != PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM))
        {
            PVR_LOG_FATAL(("DoVacuum : vacuum release lock failed"));
        }
    }
    PVR_LOG_FN_EXIT (0U);
    return;
}

static void NotifyClient(_in_ ULONG reason, _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                         _in_ DBP_CONTENT_ELEMENT *content_element,_in_ ULONG num_of_programs,
                         _in_ BOOLEAN is_prg_id_available, ULONG *prog_id)
{
    SYSTEM_STATUS status= DP_API_STATUS_NOT_OK;
    DBP_NOTIFY_PL pl    = {0};
    USHORT count        = 0;
    USHORT notify_count = 0;
    BOOLEAN is_already_notify = FALSE;
    DBP_CONTENT_ELEMENT     result = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    EMD_PLANNER_PROP property_to_monitor[] = { EMD_PLANNER_PROP_IS_REVIEW_BUFFER,
                                    EMD_PLANNER_PROP_SAVE_FROM_RB,
                                    EMD_PLANNER_PROP_KEEP_FLAG,
                                    EMD_PLANNER_PROP_BOOKING_TYPE,
                                    EMD_PLANNER_PROP_XTV_EVENT_STATUS,
                                    EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS,
                                    EMD_PLANNER_PROP_IS_CA_VIEWED,
                                    EMD_PLANNER_PROP_PURCHASE_PACKET
                                    };

    PVR_DECLARE_FUNCTION("NotifyClient");
    pl.db_type = PVRDB_DB_TYPE_PLANNER;
    pl.reason = reason;

    for (count = 0; count < num_of_programs; count++)
    {
        if (TRUE == is_prg_id_available)
        {

            status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&filter_content_element[count], EMD_PLANNER_PROP_PROGRAMID, (void **)&prog_id);

            if (DP_API_STATUS_OK == status)
            {
                pl.identifier = *prog_id;
            }
            else
            {
                PVR_LOG_FATAL(("Illegal argument, expected for Prog Id"));
                break;
            }
        }
        else
        {
            pl.identifier = prog_id[count];
        }

        result.content_property = &content_property;
        content_property.pvr_property_id = EMD_PLANNER_PROP_TEMP_BOOKED;
        content_property.property_value.integer_value = FALSE;
        status = DBP_GetContentProperties(pl.identifier, &result);

        if (TRUE == content_property.property_value.integer_value)
        {
            PVR_LOG_INFO1(("prog_id[%d] NOT NOTIFYING AS IT IS TEMP !!!!", pl.identifier));
            continue;
        }

        /* Current scope for only KEEP and Save from RB flags */
        if (E_XCATALOG_NOTIFY_PROGRAM_UPDATED == reason)
        {
            notify_count = 0;
            while (notify_count < (sizeof(property_to_monitor) / sizeof(EMD_PLANNER_PROP)))
            {
                if (TRUE == PVRQUERY_IsUpdateRequested(&content_element[count], property_to_monitor[notify_count]))
                {
                    pl.result.unsigned_val = property_to_monitor[notify_count];

                    if (content_element != NULL)
                        pl.content_element = &content_element[count];

                    is_already_notify = TRUE;

                    PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
                }
                notify_count++;
            }

            if ((content_element != NULL) && (FALSE == is_already_notify))
            {
                pl.content_element = &content_element[count];
            }

            PVRClient_NotifyDBUpdateOnRegisteredProperties(content_element[count], &pl);
        }

     /* Currently we are sending EMD_PLANNER_PROP notifications to all the registered clients.
        Sending VALID Notifications to the registered clients would be handled as a separate User Story
        which would be taken up in the future. Tech-Debt */
        if(!is_already_notify)
        {
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }
    }
    return;
}

static SYSTEM_STATUS AddContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                _in_ ULONG num_of_contents,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _out_ ULONG *out_prog_ids)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    UBYTE   *err = 0;
    ULONG   prog_id = DBP_INVALID_PROGRAM_ID;
    ULONG   *p_prog_id = NULL;
    ULONG   *prog_id_mem = NULL;
    ULONG   count = 0;
    BOOLEAN is_prg_id_available = FALSE;
    BOOLEAN is_rb = FALSE;
    BOOLEAN is_generate_prog_id = FALSE;
    BOOLEAN is_insert_new = TRUE;
    ULONG   *catalogue_id = 0;
    ULONG   *programme_id = 0;
    ULONG   *group_programme_id = 0;
    ULONG   *evt_time = NULL;
    ULONG   *is_remind = NULL;
    DBP_PROGRAM_STRATEGY    strategy = DBP_PROGRAM_STRATEGY_RECORD;
    DVB_EVENT_REF       *event_ref = NULL;
#ifdef FEATURE_VOD_DLD_SUPPORT
    ULONG *is_download_event = NULL;
    UBYTE  *content_instance_id = NULL;
#endif

    PVR_DECLARE_FUNCTION("AddContent");
    PVR_LOG_INFO1(("AddContent"));

    do
    {
        /* This is possible only when XTV tries to add single/list of programs
            or review buffer recording comes from LPS */
        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&p_prog_id);

        if (DP_API_STATUS_OK == status)
        {
            PVR_LOG_INFO1(("AddContent: prog_id[%u]", *p_prog_id));
            is_prg_id_available = TRUE;
        }
        else
        {
            status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                        EMD_PLANNER_PROP_STRATEGY_REMIND, (void **)&is_remind);
            if ((DP_API_STATUS_OK == status) &&
                (NULL != is_remind) && (*is_remind > 0))
            {
                strategy = DBP_PROGRAM_STRATEGY_REMIND;
            }

            /* No need to OR the above status, since it is not impacting booking directly */
            status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                        EMD_PLANNER_PROP_EVENT_REF, (void **)&event_ref);
            status |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                        EMD_PLANNER_PROP_EVENT_START_TIME, (void **)&evt_time);
            if (DP_API_STATUS_OK == status)
            {
                PVR_LOG_INFO1(("AddContent: event_ref[%d,%d,%d,%d] evt_time[%u]",
                    event_ref->event_id,
                    event_ref->service_id,
                    event_ref->transport_stream_id,
                    event_ref->original_network_id,
                    *evt_time));

                /* This function should be removed and rather DBP_GetContent to be used */
                if ((DP_API_STATUS_OK == DBP_GetProgramIDFromEventRef(event_ref, *evt_time, TRUE, &prog_id, &is_rb))
                    && (DBP_INVALID_PROGRAM_ID != prog_id))
                {
                    /* When there is a RB event exist for the given event_ref and start time pair, usually
                                        we use that for recording. But for reminder we should not, because if user don't want
                                        to commit the change, and rather do roll back at the end, we can't properly convert the
                                        reminder to RB, since RB would've stopped earlier. Thus always add reminder as a new
                                        entry */
                    if ((strategy == DBP_PROGRAM_STRATEGY_REMIND) && (is_rb == TRUE))
                    {
                        is_insert_new = TRUE;
                        PVR_LOG_INFO1(("AddContent: prog_id already exists[%u] but that is RB, so insert reminder as new entry",
                            prog_id));
                    }
                    else
                    {
                        /* When XTV is adding program IDs, it should insert newly in database.
                                                But for an existing program id, when add is coming(for RB to recording)
                                                it should not insert as a new element, rather it should use
                                                program id as filter */
                        is_insert_new = FALSE;
                        p_prog_id = &prog_id;
                        PVR_LOG_INFO1(("AddContent: prog_id already exists[%u]",
                            prog_id));
                    }
                }
            }
            else /* Check if it is in IP program list */
            {
                status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                            EMD_PLANNER_PROP_CATALOGUE_ID, (void **)&catalogue_id);
                status |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                            EMD_PLANNER_PROP_IP_PROGRAM_ID, (void **)&programme_id);
                status |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                            EMD_PLANNER_PROP_GROUP_PROGRAMME_ID, (void **)&group_programme_id);

                if (DP_API_STATUS_OK == status)
                {
                    PVR_LOG_INFO1(("AddContent: XLOCATOR_IP_PROGRAM_ID[%d,%d,%d]",
                        *catalogue_id,
                        *programme_id,
                        *group_programme_id));

#ifdef FEATURE_VOD_DLD_SUPPORT
                    if ((status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                                 EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, (void **)&is_download_event)) != DP_API_STATUS_OK)
                    {
                        PVR_LOG_INFO1(("AddContent: is_download_event query failed....!!"));
                    }
                    else if (*is_download_event == TRUE)
                    {
                        if ((status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,content_element,
                                     EMD_PLANNER_PROP_INSTANCE_ID, (void **)&content_instance_id)) != DP_API_STATUS_OK)
                        {
                            PVR_LOG_INFO1(("AddContent: Content Instance Id query failed...!!"));
                        }
                        else
                        {
                            PVR_LOG_INFO1(("AddContent: Content Instance Id [%s]", content_instance_id));
                            /* SQL Get ProgId from content instance Id */
                            if ((DP_API_STATUS_OK == PVRQUERY_Util_GetProgramIDFromContentInstanceId(content_instance_id, &prog_id)) &&
                                        (DBP_INVALID_PROGRAM_ID != prog_id))
                            {
                                is_insert_new = FALSE;
                                p_prog_id = &prog_id;
                                PVR_LOG_INFO1(("AddContent: IP prog_id already exists[%u]", prog_id));
                            }
                        }
                    }
                    else
                    {
                        if ((DP_API_STATUS_OK == PVRQUERY_Util_GetProgramIDFromIPProgramID(*catalogue_id,
                                                        *programme_id, *group_programme_id, &prog_id)) && (DBP_INVALID_PROGRAM_ID != prog_id))
                        {
                            is_insert_new = FALSE;
                            p_prog_id = &prog_id;
                            PVR_LOG_INFO1(("AddContent: IP prog_id already exists[%u]", prog_id));
                        }
                    }
#else
                    if ((DP_API_STATUS_OK == PVRQUERY_Util_GetProgramIDFromIPProgramID(*catalogue_id,
                                                    *programme_id,
                                                    *group_programme_id,
                                                    &prog_id))
                        && (DBP_INVALID_PROGRAM_ID != prog_id))
                    {
                        is_insert_new = FALSE;
                        p_prog_id = &prog_id;
                        PVR_LOG_INFO1(("AddContent: IP prog_id already exists[%u]",
                            prog_id));
                    }
#endif
                }
            }

            if (DP_API_STATUS_OK != status)
            {
                PVR_LOG_FATAL(("!!!! AddContent is called neither with program id nor with DVB_EVENT_REF and Time"));
                PVR_LOG_FATAL(("!!!! AddContent cannot add event. Failed !!!!!!!!!!!!!!!!!"));
                /* Knowingly crashing, to identify the wrong usage of data provider, if any.
                    Need to be removed in later sprints once stabilized */
                *err = 1;
                break;
            }
        }

        if (TRUE == is_insert_new)
        {
            if (FALSE == is_prg_id_available)
            {
                if (NULL == (prog_id_mem = (ULONG *)DP_Malloc(num_of_contents * sizeof(ULONG))))
                {
                    PVR_LOG_FATAL(("Memory unavailable to create query"));
                    break;
                }
                else
                {
                    memset(prog_id_mem, 0, (num_of_contents * sizeof(ULONG)));
                }

                p_prog_id = prog_id_mem;
                is_generate_prog_id = TRUE;
            }

            status = AddContentToDB(content_element, p_prog_id, num_of_contents,
                        is_generate_prog_id);
        }
        else
        {
            /* This is the case where RB is converted into a recording, where
                client thinks for adding new entry, but row is already present */
            /* Fill Filter properties */
            for (count = 0; count < num_of_contents; count++)
            {
                DP_DB_CreateFilterForProgID(PVRDB_DB_TYPE_PLANNER, &filter_content_element[count],
                    filter_content_element[count].content_property, p_prog_id[count]);
            }

            /* Update the content with the list of properties */
            status = PVRQUERY_UpdateContent(filter_content_element, content_element, num_of_contents);
            PVR_LOG_INFO1(("AddContent: Not added, only updated PVRQUERY_UpdateContent: status[%u]", status));
            /* Will be enabled in next sprint :: More than one asset booking
            if(DP_API_STATUS_OK == status)
            {
                status = DP_API_STATUS_PROGRAM_ALREADY_EXIST;
            }*/
        }

        if (NULL != out_prog_ids)
            memcpy(out_prog_ids, p_prog_id, (num_of_contents * sizeof(ULONG)));

    } while (FALSE);

    if (NULL != prog_id_mem)
    {
        DP_Free(prog_id_mem);
    }

    return status;
}

SYSTEM_STATUS PVRQUERY_AddContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                  _in_ ULONG num_of_contents)
{
    ULONG *prog_id = NULL;
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRQUERY_AddContent");
    PVR_LOG_FN_ENTRY();

    do {
        if ((NULL == content_element) || (0 == num_of_contents))
        {
            sys_status =  DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (NULL == (prog_id = (ULONG *)DP_Malloc(num_of_contents * sizeof(ULONG))))
        {
            PVR_LOG_FATAL(("PVRQUERY_AddContent : Memory unavailable "));
            sys_status = DP_API_STATUS_NO_MEMORY;
            break;
        }
        else
        {
            memset(prog_id, 0, (num_of_contents * sizeof(ULONG)));
        }

        sys_status = DBP_InsertDVRContent(content_element, num_of_contents, prog_id);

        if (DP_API_STATUS_OK == sys_status)
        {
            NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_ADDED, NULL, content_element,
                num_of_contents, FALSE, prog_id);
        }
    } while (FALSE);

    if (NULL != prog_id)
    {
        DP_Free(prog_id);
    }

    PVR_LOG_INFO1(("PVRQUERY_AddContent: status[%u]", sys_status));
    PVR_LOG_FN_EXIT (sys_status);
    return sys_status;
}

/* Temp : API to convert Request Result to content element */
static SYSTEM_STATUS ConvertReqResToContentElement(_in_ DP_CONTENT_REQUEST_RESULT *req_res, _in_ DP_CONTENT_ELEMENT *result)
{
    USHORT count = 0;
    PVRDB_SQL_DATATYPE prop_type = SQL_DATATYPE_NONE;
    DP_CONTENT_REQUEST *request = req_res->request;

    for (count = 0; count < request->content_req_prop.num_props; count++)
    {
        result->content_property[count].pvr_property_id = request->content_req_prop.prop_id_list[count];

        /* Add property values */
        prop_type = DP_DB_GetSQLDataType(req_res->request->db_type, req_res->request->content_req_prop.prop_id_list[count]);

        switch(prop_type)
        {
            case SQL_DATATYPE_VARCHAR:
            {
                if (NULL != req_res->result->content_res_props[count].char_value.char_value)
                {
                    result->content_property[count].property_value.char_value.char_value =
                        req_res->result->content_res_props[count].char_value.char_value;
                    result->content_property[count].property_value.char_value.length =
                        req_res->result->content_res_props[count].char_value.length;

                }
            }
            break;

            case SQL_DATATYPE_BLOB:
            {
                if (NULL != req_res->result->content_res_props[count].priv_value.priv_value)
                {
                    result->content_property[count].property_value.priv_value.priv_value =
                        req_res->result->content_res_props[count].priv_value.priv_value;
                    result->content_property[count].property_value.priv_value.size =
                        req_res->result->content_res_props[count].priv_value.size;
                }
            }
            break;

            case SQL_DATATYPE_INT64:
            {
                if ((PVRDB_DB_TYPE_PLANNER == request->db_type) &&
                    (EMD_PLANNER_PROP_EVENT_REF == result->content_property[count].pvr_property_id))
                {
                    result->content_property[count].property_value.priv_value.priv_value =
                        req_res->result->content_res_props[count].priv_value.priv_value;
                }
            }
            break;

            default:
            break;
        }
    }
    return DP_API_STATUS_OK;
}

/* Temp : API to convert Request Result to content element */
static SYSTEM_STATUS ConvertContentElementToReqRes(_in_out_ DP_CONTENT_REQUEST_RESULT *req_res,
    _in_ DP_CONTENT_PROPERTY *content_property)
{
    PVRDB_SQL_DATATYPE prop_type = SQL_DATATYPE_NONE;
    DP_CONTENT_RESULT *result = req_res->result;
    ULONG count = 0;
    ULONG length = 0;

    for (count = 0; count < req_res->request->content_req_prop.num_props; count++)
    {
        /* Add property values */
        prop_type = DP_DB_GetSQLDataType(req_res->request->db_type, req_res->request->content_req_prop.prop_id_list[count]);

        switch(prop_type)
        {
            case SQL_DATATYPE_INTEGER:
            case SQL_DATATYPE_CHAR:
            case SQL_DATATYPE_INT:
            {
                *(result->content_res_props[count].integer_value) =
                    content_property[count].property_value.integer_value;
            }
            break;

#if 0
            case SQL_DATATYPE_VARCHAR:
            {
                if (NULL != content_property[count].property_value.char_value.char_value)
                {
                    length = result->content_res_props[count].char_value.length;
                    if (length > (content_property[count].property_value.char_value.length - 1))
                    {
                        length = content_property[count].property_value.char_value.length - 1;
                    }

                    memcpy(result->content_res_props[count].char_value.char_value,
                        content_property[count].property_value.char_value.char_value,
                        length);
                    result->content_res_props[count].char_value.char_value[length] = 0;
                    result->content_res_props[count].char_value.length = length;
                    PVR_LOG_INFO3(("prop[%d] str[%s]",
                        content_property[count].pvr_property_id,
                        result->content_res_props[count].char_value.char_value));
                }
            }
            break;

            case SQL_DATATYPE_BLOB:
            {
                if (NULL != content_property[count].property_value.priv_value.priv_value)
                {
                    /* For DATA properties we are expecting equal to or more than the
                        expected result size, since trunction may result into problems
                        as DATA can be of some structures */
                    if (content_property[count].property_value.priv_value.size <=
                        result->content_res_props[count].priv_value.size)
                    {
                        memcpy(result->content_res_props[count].priv_value.priv_value,
                            content_property[count].property_value.priv_value.priv_value,
                            content_property[count].property_value.priv_value.size);
                        result->content_res_props[count].priv_value.size =
                            content_property[count].property_value.priv_value.size;
                        PVR_LOG_INFO3(("prop[%d] blob size[%d]",
                            content_property[count].pvr_property_id,
                            content_property[count].property_value.priv_value.size));
                    }

                }
            }
            break;
#endif

            default:
            break;
        }
    }

    return DP_API_STATUS_OK;
}

/* Add the content into PVR - which is provided by the Client */
SYSTEM_STATUS DBP_InsertDVRContent(_in_ DBP_CONTENT_ELEMENT *content_element, _in_ ULONG num_of_contents,
    _out_ ULONG *prog_ids)
{
    SYSTEM_STATUS   status= DP_API_STATUS_NOT_OK;
    ULONG           cnt = 0;
    DBP_CONTENT_PROPERTY    *filter_property = NULL;
    DBP_CONTENT_ELEMENT     *filter_content_element = NULL;

    PVR_DECLARE_FUNCTION("DBP_InsertDVRContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == content_element) || (0 == num_of_contents))
        {
            PVR_LOG_FATAL(("No properties"));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        if (NULL == (filter_property = (DBP_CONTENT_PROPERTY *)DP_Malloc(num_of_contents * sizeof(DBP_CONTENT_PROPERTY))))
        {
            PVR_LOG_FATAL(("Memory unavailable to create DBP_CONTENT_PROPERTY"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }
        else
        {
            memset(filter_property, 0, (num_of_contents * sizeof(DBP_CONTENT_PROPERTY)));
        }

        if (NULL == (filter_content_element = (DBP_CONTENT_ELEMENT *)DP_Malloc(num_of_contents * sizeof(DBP_CONTENT_ELEMENT))))
        {
            PVR_LOG_FATAL(("Memory unavailable to create filter_content_element"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }
        else
        {
            memset(filter_content_element, 0, (num_of_contents * sizeof(DBP_CONTENT_ELEMENT)));
        }

        for (cnt = 0; cnt < num_of_contents; cnt++)
        {
            filter_content_element[cnt].content_property = &filter_property[cnt];
        }

        status = AddContent(content_element, num_of_contents, filter_content_element, prog_ids);

    } while (FALSE);

    if (NULL != filter_property)
    {
        DP_Free(filter_property);
    }

    if (NULL != filter_content_element)
    {
        DP_Free(filter_content_element);
    }

    PVR_LOG_INFO1(("DBP_InsertDVRContent: status[%u]", status));
    PVR_LOG_FN_EXIT (status);
    return status;
}


/* Add the content into Local XTV/Psclite - which is provided by the Client */
SYSTEM_STATUS DBP_AddItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *content_element,
    _in_ ULONG num_of_contents, _in_ ULONG *program_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_AddItemToLocalCatalog");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == content_element) || (0 == num_of_contents) || (NULL == program_id))
        {
            status =  DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        PVR_LOG_INFO1(("DBP_AddItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent called"));
        /* Update new prog Id in XTV */
        status = PVR_WRAP_CTLG_AddEvent(content_element,
                                        num_of_contents,
                                        program_id,
                                        (CATALOG_SOURCE_CATALOG | CATALOG_SOURCE_NVRAM));


/*         if (DP_API_STATUS_OK == status) */
/*         { */
/*             NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_ADDED, NULL, content_element, */
/*                 num_of_contents, FALSE, program_id); */
/*         } */
        PVR_LOG_INFO1(("DBP_AddItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent: status[%u]", status));
    } while (FALSE);

    PVR_LOG_FN_EXIT (status);
    return status;
}

/* Add the content into Local XTV/Psclite - which is provided by the Client */
static SYSTEM_STATUS AddRBItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *content_element,
                                             _in_ ULONG num_of_contents, _in_ ULONG *program_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_AddItemToLocalCatalog");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == content_element) || (0 == num_of_contents) || (NULL == program_id))
        {
            status =  DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        PVR_LOG_INFO1(("DBP_AddItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent called"));
        /* Update new prog Id in XTV */
        status = PVR_WRAP_CTLG_AddRBEvent(content_element,
                                          num_of_contents,
                                          program_id);

        PVR_LOG_INFO1(("DBP_AddItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent: status[%u]", status));
    } while (FALSE);

    PVR_LOG_FN_EXIT (status);
    return status;
}

/* Add the content into Local XTV/Psclite - which is provided by the Client */
SYSTEM_STATUS DBP_AddIPItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *content_element,_in_ ULONG program_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_AddIPItemToLocalCatalog");
    PVR_LOG_FN_ENTRY();

#ifdef FEATURE_IP_PDL
    do
    {
        if (NULL == content_element)
        {
            status =  DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        PVR_LOG_INFO1(("DBP_AddIPItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent called"));
        /* Update new prog Id in XTV */
        status = PVR_WRAP_CTLG_AddIpProgramItem(content_element, program_id);

/*   Dont notify added here as it will be notified after finish Change process.
      This is to avoid multiple added notification during PDL event bookings.
        if (DP_API_STATUS_OK == status)
        {
            NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_ADDED, NULL, content_element,
                            NUM_OF_UPDATE_CONTENTS_01, FALSE, &program_id);
        }
*/
        PVR_LOG_INFO1(("DBP_AddIPItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent: status[%u]", status));
    } while (FALSE);
#else
    status = DP_API_STATUS_NOT_SUPPORTED;
    PVR_LOG_FATAL(("DBP_AddIPItemToLocalCatalog failed, as FEATURE_IP_PDL is not enabled"));
#endif

    PVR_LOG_FN_EXIT (status);
    return status;
}

static SYSTEM_STATUS UpdateBooleanProp(DBP_CONTENT_ELEMENT *content_element,
                                    EMD_PLANNER_PROP prop,
                                    uint32_t flag_value)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY update_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT update_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    update_element.content_property = &update_property;
    DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property, prop,
                                flag_value, update_element.num_of_properties);

    /* Update DB entry */
    sstatus =
        DBP_UpdateDVRContent(content_element, &update_element,
                             content_element->num_of_properties);

    return sstatus;
}

static SYSTEM_STATUS SetPlannerShowProp(DBP_CONTENT_ELEMENT *content_element,
                                    uint32_t show)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;

    /* Update DB entry */
    sstatus =
        UpdateBooleanProp(content_element, EMD_PLANNER_PROP_IS_SHOW, show);

    return sstatus;
}

/* Adding content in Planner DB and Local/LocalIP catalog */
SYSTEM_STATUS DBP_AddContent(_in_ DBP_CONTENT_ELEMENT *update_content_element, _in_ ULONG num_of_programs,
    _out_ ULONG *xtv_prog_id)
{
    DBP_CONTENT_ELEMENT filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    ULONG *p_is_download_event = NULL;
    ULONG *p_is_review_buffer = NULL;

    PVR_DECLARE_FUNCTION("DBP_AddContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == update_content_element) || (0 == num_of_programs) || (NULL == xtv_prog_id))
        {
            PVR_LOG_FATAL(("DBP_AddContent: Invalid params"));
            sys_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* 2. Checking whether event is Review buffer event */
        sys_status = PVRQUERY_GetContentPropValue(
                            PVRDB_DB_TYPE_PLANNER,
                            update_content_element,
                            EMD_PLANNER_PROP_IS_REVIEW_BUFFER,
                            (void **)(&p_is_review_buffer));

        if ((DP_API_STATUS_OK == sys_status) && (p_is_review_buffer != NULL) && (TRUE == *p_is_review_buffer))
        {
            filter_content_element.content_property = &filter_prop;
            DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                            EMD_PLANNER_PROP_PROGRAMID, *xtv_prog_id,
                            filter_content_element.num_of_properties);

            sys_status = DBP_UpdatePVRContent(&filter_content_element, update_content_element, 1);
            if (DP_API_STATUS_OK != sys_status)
            {
                PVR_LOG_FATAL(("Failed to Update Planner DB for RB event addition"));
                break;
            }

            sys_status = AddRBItemToLocalCatalog(update_content_element, 1, xtv_prog_id);
            if (DP_API_STATUS_OK != sys_status)
            {
                PVR_LOG_FATAL(("Failed to add RB event"));
                break;
            }
            /* For RB event booking, we only have to call finish process when xtv add is
               being successful */
            sys_status = DBP_FinishChangeProcess(*xtv_prog_id, TRUE);
        }
        else
        {
            if (DP_API_STATUS_OK != (sys_status = PVR_WRAP_CTLG_Lock()))
            {
                PVR_LOG_FATAL(("Failed to Lock Catalog"));
                break;
            }

            /* 1. Inserting content in Planner DB */
            if (!SYSTEM_STATUS_IS_OK(sys_status = DBP_InsertDVRContent(update_content_element, 1, xtv_prog_id)))
            {
                PVR_LOG_FATAL(("DBP_AddContent: Failed to add local content to SQL DB"));
                PVR_WRAP_CTLG_Unlock();
                break;
            }

            /* 2. Checking whether event is download event/schedule event */
            sys_status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,update_content_element, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                   (void **)(&p_is_download_event));

            if ((DP_API_STATUS_OK == sys_status) && (p_is_download_event != NULL) && (TRUE == *p_is_download_event))
            {
                /* 3.1 if event is IP event adding into IP catalog */
                PVR_LOG_INFO1(("DBP_AddContent: Adding PDL content to XTV CAT"));
                sys_status = DBP_AddIPItemToLocalCatalog(update_content_element, *xtv_prog_id);
            }
            else
            {
                /* 3.2 if event is schedule event adding into IP catalog */
                PVR_LOG_INFO1(("DBP_AddContent: Adding local content to XTV CAT"));
                sys_status = DBP_AddItemToLocalCatalog(update_content_element, 1, xtv_prog_id);
            }
            /* 4. If any failure when adding entry into Local catalog then removing from Planner DB as well */
            if (DP_API_STATUS_OK != sys_status)
            {
                PVR_LOG_FATAL(("DBP_AddContent: Failed to add local content in CAT"));

                /* Fill Filter properties */
                filter_content_element.content_property = &filter_prop;
                DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                    EMD_PLANNER_PROP_PROGRAMID, *xtv_prog_id,
                    filter_content_element.num_of_properties);

                DBP_DeleteDVRContent(&filter_content_element, NULL);
            }
            PVR_WRAP_CTLG_Unlock();
        }
    } while(FALSE);

    PVR_LOG_FN_EXIT (sys_status);
    return sys_status;
}

SYSTEM_STATUS DP_DB_DeleteContent(_in_ DP_DEL_CONTENT *del_content)
{
    DBP_NOTIFY_PL pl = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    DBP_CONTENT_ELEMENT dbp_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY dbp_content_property[NUM_OF_UPDATE_PROPERTIES] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PVR_DECLARE_FUNCTION("DP_DB_DeleteContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(del_content->db_type == PVRDB_DB_TYPE_PLANNER)
        {
            dbp_content_element.content_property = &dbp_content_property[0];
            DBP_UPDATE_INT_CONTENT_PROP(dbp_content_element.content_property,
                                        EMD_PLANNER_PROP_PROGRAMID,
                                        del_content->content.prog_id,
                                        dbp_content_element.num_of_properties);

            pl.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
            pl.identifier = del_content->content.prog_id;

        }
#ifdef ENABLE_SYNC_AND_GO
        else if(del_content->db_type == PVRDB_DB_TYPE_TRANSCODE)
        {
            dbp_content_element.content_property = &dbp_content_property[0];
            if(del_content->content.transcode_id != DBP_INVALID_TRANS_ID)
            {
                DBP_UPDATE_INT_CONTENT_PROP(dbp_content_element.content_property,
                                            EMD_TRANSCODE_PROP_TRANSCODEID,
                                            del_content->content.transcode_id,
                                            dbp_content_element.num_of_properties);

                pl.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
                pl.identifier = del_content->content.transcode_id;
            }
        }
#endif
        pl.db_type = del_content->db_type;

        /* Notify before deletion */
        pl.result.unsigned_val = FALSE;
        PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);

        if (DP_API_STATUS_OK != (sstatus = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }

        sstatus = DeleteLocalCatalogItem(del_content);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            if(del_content->db_type == PVRDB_DB_TYPE_PLANNER)
            {
                DBP_DeleteDVRContent(&dbp_content_element, NULL);
            }
#ifdef ENABLE_SYNC_AND_GO
            else if(del_content->db_type == PVRDB_DB_TYPE_TRANSCODE)
            {
                DBP_DeleteTranscodeContent(&dbp_content_element, NULL);
            }
#endif
        }

        PVR_WRAP_CTLG_Unlock();

        /* Notify after deletion */
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            pl.result.unsigned_val = TRUE;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }
    } while(FALSE);

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_DeleteContent(_in_ ULONG program_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    DP_DEL_CONTENT del_content = {{0}};

    PVR_DECLARE_FUNCTION("DBP_DeleteContent");
    PVR_LOG_FN_ENTRY();

    if( !program_id )
    {
        PVR_LOG_ERROR(("DBP_DeleteContent Invalid Prog ID "));
        sstatus = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if( program_id < DBP_TRANSCODE_PROGRAM_ID_OFFSET )
    {
        del_content.db_type = PVRDB_DB_TYPE_PLANNER;
        del_content.content.prog_id = program_id;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if( program_id > DBP_TRANSCODE_PROGRAM_ID_OFFSET)
    {
        del_content.db_type = PVRDB_DB_TYPE_TRANSCODE;
        del_content.content.transcode_id = program_id; /* Transcode Prog Id */
    }
#endif
    else
    {
        /* Do Nothing, just to avoid warning */
    }

    if(sstatus == DP_API_STATUS_OK)
    {
        sstatus = DP_DB_DeleteContent(&del_content);
        PVR_LOG_INFO1(("DP_DB_DeleteContent status[0x%x] db_type[%d] progId[0x%x] ",
            sstatus, del_content.db_type, program_id));
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_DeleteContentByFilter (_in_ DBP_DELETE_REQUEST *delete_request, _in_ ULONG user_ctx)
{
   SYSTEM_STATUS sstatus                        = DP_API_STATUS_NOT_OK;
   ULONG *prog_ids                              = NULL;
   XULONG total_grp_events                      = 0;
   ULONG event_index                            = 0;
   DBP_CONTENT_REQUEST content_request          = INITIALIZE_DBP_CONTENT_REQUEST;
   DBP_CONTENT_RESULT content_result            = INITIALIZE_DBP_CONTENT_RESULT;
   EMD_PLANNER_PROP pvr_prop_id[1]              = {EMD_PLANNER_PROP_PROGRAMID};
   DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop = NULL;
   DBP_NOTIFY_PL pl                             = {0};

   PVR_DECLARE_FUNCTION("DBP_DeleteContentByFilter");
   PVR_LOG_FN_ENTRY();

   do
   {
        /* Obtian the Filter stmt */
        if ((delete_request == NULL) || (delete_request->filter_str == NULL))
        {
            PVR_LOG_FATAL(("Invalid agrument"));
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Get the total no of item form group contert using filter */
        sstatus = DBP_GetContentCountByFilter(delete_request->filter_str, &total_grp_events);
        if ((sstatus != DP_API_STATUS_OK) || (total_grp_events == 0))
        {
            PVR_LOG_INFO1(("DBP_AddIPItemToLocalCatalog: PVR_WRAP_CTLG_AddEvent: sstatus[0x%x] total_grp_events:%ld", sstatus, total_grp_events));
            break;
        }

        /* Get the memopry for prog ids and result prop */
        prog_ids = (ULONG *)DP_Malloc(total_grp_events * sizeof(ULONG));
        ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *)DP_Malloc(total_grp_events * sizeof(DBP_CONTENT_RES_PROP_VALUE));
        if ((NULL == prog_ids) || (NULL == ppvr_result_prop))
        {
            PVR_LOG_FATAL(("Memory unavailable to get prog ids from group content"));
            sstatus = DP_API_STATUS_NO_MEMORY;
            break;
        }

        memset(ppvr_result_prop, 0, (total_grp_events * sizeof(DBP_CONTENT_RES_PROP_VALUE)));

        /* Initialize the request properties */
        pvr_prop_id[0]                                  = EMD_PLANNER_PROP_PROGRAMID;
        content_request.content_req_prop.num_props      = sizeof(pvr_prop_id)/sizeof(pvr_prop_id[0]);
        content_request.content_req_prop.prop_id_list   = (ULONG *)&pvr_prop_id[0];
        content_request.filter_str                      = delete_request->filter_str;
        content_request.num_of_req_results              = total_grp_events;

        /* Initialize the result properties */
        for (event_index = 0; event_index < total_grp_events; event_index++)
        {
           prog_ids[event_index] = DBP_INVALID_PROGRAM_ID;
           ppvr_result_prop[event_index].integer_value = (ULONG *)&prog_ids[event_index];
        }
        content_result.content_res_props = &ppvr_result_prop[0];
        /* Retrieve the content list with the content properties */
        sstatus = DBP_GetContent(&content_request, &content_result);
        if (sstatus != DP_API_STATUS_OK)
        {
            PVR_LOG_INFO1(("DBP_DeleteContentByFilter: Failed to retrive the DB content sstatus[%d] ",sstatus ));
            break;
        }

        /* Delete each Prog-ID */
        for (event_index = 0; event_index < content_result.total_available_results; event_index++)
        {
            if (prog_ids[event_index] != DBP_INVALID_PROGRAM_ID)
            {
                sstatus = DBP_DeleteContent(prog_ids[event_index]);
                if (sstatus != DP_API_STATUS_OK )
                {
                    PVR_LOG_WARN(("DBP_DeleteContentByFilter: Failed to delete prog id[%ld] sstatus[%d] ",prog_ids[event_index],sstatus));
                }
            }
        }

        /* Send Sign-up notification depends on client needs */
        if ((delete_request->type & EMD_DELETION_TYPE_PDL_GROUP)== EMD_DELETION_TYPE_PDL_GROUP)
        {
            pl.db_type = PVRDB_DB_TYPE_SIGNUP;
            pl.reason = E_XPUSH_NOTIFY_SIGNUP_UPDATED;
            pl.identifier = prog_ids[0]; // Giving a dummy prog id as the clients are
            pl.result.unsigned_val = (ULONG)user_ctx;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }

        sstatus = DP_API_STATUS_OK;
   }while(0);

    if (prog_ids != NULL)
    {
        DP_Free(prog_ids);
    }
    if (ppvr_result_prop != NULL)
    {
        DP_Free(ppvr_result_prop);
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_DeleteDVRContent(_in_ DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str)
{
    UBYTE           sql_query[PVR_QUERY_SIZE_128]   = {0};
    SYSTEM_STATUS   status                          = DP_API_STATUS_NOT_OK;
    int             sql_status                      = SQLITE_OK;
    sqlite3         *db_handle                      = NULL;
    UBYTE           *err                            = 0;
    USHORT          query_length                    = 0;
    BOOLEAN         db_access                       = FALSE;
    DVR_SYSTEM_MODE mode                            = DVR_SYSTEM_MODE_NONE;
    ULONG           cnt                             = 0;
#if ((defined ENABLE_IBSI_SUPPORT) && (defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM))
    UBYTE           prop_number                     = 0;
#endif

    PVR_DECLARE_FUNCTION("DBP_DeleteDVRContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == content_element) || (0 == content_element->num_of_properties))
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_FATAL(("DBP_DeleteDVRContent:No Programs"));
            break;
        }

        /* Form query */
        query_length += sprintf((char *)(sql_query + query_length), SQL_DELETE SQL_FROM TABLE_PLANNER SQL_WHERE);

        if (filter_str)
            query_length += sprintf((char *)(sql_query + query_length), "%s", filter_str);
        else
            query_length += PVRQUERY_FormatContentQuery(PVRDB_DB_TYPE_PLANNER, content_element,
                                (sql_query + query_length), (UBYTE *)SQL_EQUALS, (UBYTE *)SQL_AND, FORMAT_CONTENT_TYPE_WHERE);

        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("DBP_DeleteDVRContent:Delete DB Lock failed"));
            break;
        }

        db_access = TRUE;

        mode = DBP_GetCurrentSystemMode();

#if ((defined ENABLE_IBSI_SUPPORT) && (defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM))
        /* Call for preprocessing if any handling/cleanup needed before deleting the content. */
        for(;prop_number < content_element->num_of_properties; prop_number++)
        {
            if((content_element->content_property[prop_number].pvr_property_id == EMD_PLANNER_PROP_PROGRAMID)&&
                (content_element->content_property[prop_number].property_value.integer_value != 0))
            {
                PreprocessBeforeDeletion((ULONG)content_element->content_property[prop_number].property_value.integer_value);
                break;
            }
        }
#endif
        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if ((PVRDB_INDEX_BACKUP == cnt) && (DVR_SYSTEM_MODE_LIVE == mode))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            db_handle = DP_DB_GetDBHandle(PVRDB_DB_TYPE_PLANNER, mode, cnt);
            if (NULL == db_handle)
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                PVR_LOG_FATAL(("DB file handle is unavailable"));
                break;
            }

            sql_status = sqlite3_exec(db_handle, (char *)sql_query, (void *)NULL, NULL, (char **)&err);
            status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

            PVR_LOG_INFO1(("sqlite3_exec: sql_status[%d] status[%u]"
                    "sql_query[%s] Err[%s]", sql_status, status, sql_query, ((err)?err:"NULL") ));
            if (err != NULL)
            {
                sqlite3_free(err);
            }
        }

        status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
    } while (FALSE);

    if (TRUE == db_access)
    {
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE);
    }

    PVR_LOG_FN_EXIT (status);
    return status;
}

/* Delete the content in Local XTV/Psclite */
SYSTEM_STATUS DBP_DeleteLocalCatalog(_in_out_ DP_DEL_CONTENT *program_content, _in_ USHORT num_of_contents)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    UBYTE           count = 0;
    DBP_NOTIFY_PL   pl = {0};

    PVR_DECLARE_FUNCTION("DBP_DeleteLocalCatalog");
    PVR_LOG_FN_ENTRY();

    if ((NULL == program_content) || (0 == num_of_contents))
    {
        sstatus =  DP_API_STATUS_INVALID_PARAMETER;
        PVR_LOG_INFO1(("No valid prog info"));
    }
    else
    {
        for (; count < num_of_contents; count++)
        {
            pl.db_type = program_content[count].db_type;
            pl.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
            pl.identifier = program_content[count].content.prog_id;

            /* Notify before deletion */
            pl.result.unsigned_val = FALSE;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
            sstatus |= DeleteLocalCatalogItem(&program_content[count]);
            /* Notify after deletion */
            if (SYSTEM_STATUS_IS_OK(program_content[count].sstatus))
            {
                pl.result.unsigned_val = TRUE;
                PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
            }
        }
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/* This API deprecated, once booking completely reliazed throuth PPM to EvoDB, it will be removed*/
SYSTEM_STATUS DBP_UpdateContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG *prog_id = NULL;

    PVR_DECLARE_FUNCTION("DBP_UpdateContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (DP_API_STATUS_OK != (status = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }
        status = DBP_UpdateDVRContent(filter_content_element, update_content_element, num_of_contents);

        if (DP_API_STATUS_OK == status)
        {
            status = PVR_WRAP_CTLG_UpdateContent(PVRDB_DB_TYPE_PLANNER,filter_content_element, update_content_element);
        }
        PVR_WRAP_CTLG_Unlock();

        /*Check for temp entry before update, to avoid update for temp entry*/
          PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,filter_content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&prog_id);

        /* Notify clients */
        if (DP_API_STATUS_OK == status)
        {
            NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_UPDATED, filter_content_element,
                            update_content_element, NUM_OF_UPDATE_CONTENTS_01, TRUE, prog_id);
        }
    } while(FALSE);
    PVR_LOG_FN_EXIT (status);
    return status;
}

/* This API to be deprecated, after DVRCTLG_HandlePropertyUpdate can differtiate between
    reminder updates and PVR updates. So that it can ignore PVR updates to be updated
    into NVRAM*/
SYSTEM_STATUS DBP_UpdatePVRContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG *prog_id = NULL;

    PVR_DECLARE_FUNCTION("DBP_UpdatePVRContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (DP_API_STATUS_OK != (status = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }
        status = DBP_UpdateDVRContent(filter_content_element, update_content_element, num_of_contents);

        if (DP_API_STATUS_OK == status)
        {
            status = PVR_WRAP_CTLG_UpdateContent(PVRDB_DB_TYPE_PLANNER,filter_content_element,update_content_element);
        }
        PVR_WRAP_CTLG_Unlock();
        /* Notify clients */
        if (DP_API_STATUS_OK == status)
        {
            NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_UPDATED, filter_content_element,
                            update_content_element, NUM_OF_UPDATE_CONTENTS_01, TRUE, prog_id);
        }
    } while(FALSE);
    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS DBP_UpdateDVRContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS           status              = DP_API_STATUS_NOT_OK;
    int                     sql_step_status     = SQLITE_OK;
    UBYTE                   *err                = 0;
    ULONG                   *prog_id            = NULL;
    DBP_CONTENT_ELEMENT     filter              = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property    = INITIALIZE_DBP_CONTENT_PROPERTY;

    PVR_DECLARE_FUNCTION("DBP_UpdateDVRContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (num_of_contents > 1)
        {
            printf("UpdateDVRContent : Knowingly crashing here as multiple row update is not yet handled\n");
            /* Knowingly crashing, this will be removed in future sprints where
                this function is capable of handle multiple rows update */
            *err = 1;
        }

        if (0 == update_content_element->num_of_properties)
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_FATAL(("Num. of program is zero"));
            break;
        }

        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,filter_content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&prog_id);
        if ((1 == filter_content_element->num_of_properties) && (NULL != prog_id))
        {
            /* if filter is only program id, then use the prepared statement to update the properties */
            filter.num_of_properties = 1;
            filter.content_property = &content_property;
            content_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
            content_property.property_value.integer_value = *prog_id;
            /* Update the content with the list of properties */
            status = PVRPREPAREDQUERY_UpdateProps(PVRDB_DB_TYPE_PLANNER,
                                                    &filter,
                                                    update_content_element,
                                                    &sql_step_status);
        }
        /* if filter either not only program id or no program id at all use exec as of now */
        else
        {
            /* Check if sql_step_status can be used here */
            status = PVRQUERY_UpdateDVRContentExec(filter_content_element,
                                        update_content_element,
                                                   PVRDB_DB_TYPE_PLANNER);
        }
    } while (FALSE);

    PVRQUERY_VacuumIfRequired(sql_step_status);
    PVR_LOG_FN_EXIT (status);

    return status;
}
SYSTEM_STATUS PVRQUERY_UpdateDVRContentExec(
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           *err = 0;
    UBYTE           *sql_query = NULL;
    USHORT          query_length = 0;
    int             sql_status = SQLITE_OK;
    BOOLEAN         db_access = FALSE;
    ULONG           cnt = 0;
    DVR_SYSTEM_MODE mode = DBP_GetCurrentSystemMode();

    PVR_DECLARE_FUNCTION("UpdateDVRContentExec");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == filter_content_element) || (NULL == update_content_element))
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_FATAL(("No Programs"));
            break;
        }

        if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
        {
            status = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        query_length += sprintf((char *)(sql_query + query_length), "UPDATE %s SET ", DP_DB_GetTableName(db_type));
        query_length += PVRQUERY_FormatContentQuery(db_type, update_content_element,
                                            sql_query + query_length,
                                            (UBYTE *)SQL_EQUALS,                      //Defaults to =
                                            NULL,
                            FORMAT_CONTENT_TYPE_UPDATE);

        query_length += sprintf((char *)(sql_query + query_length), SQL_WHERE);
        query_length += PVRQUERY_FormatContentQuery(db_type, filter_content_element,
                                            sql_query + query_length,
                                            (UBYTE *)SQL_EQUALS,                      //Defaults to =
                                            (UBYTE *)SQL_AND,                         //Defaults to AND
                            FORMAT_CONTENT_TYPE_WHERE);

        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(db_type, DBC_DB_ACCESS_TYPE_UPDATE))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("Delete DB Lock failed"));
            break;
        }

        db_access = TRUE;

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if ((PVRDB_INDEX_BACKUP == cnt) && (DVR_SYSTEM_MODE_LIVE == mode))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            db_handle = DP_DB_GetDBHandle(db_type, mode, cnt);
            if (NULL == db_handle)
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                PVR_LOG_FATAL(("DB file handle is unavailable"));
                break;
            }

            sql_status = sqlite3_exec(db_handle, (char *)sql_query, (void *)NULL, NULL, (char **)&err);
            status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

            PVR_LOG_INFO1(("sqlite3_exec: sql_status[%d] status[%u]"
                    "sql_query[%s] Err[%s]", sql_status, status, sql_query, ((err)?err:"NULL") ));
            if (err != NULL)
            {
                sqlite3_free(err);
            }
        }
    } while (FALSE);

    if (TRUE == db_access)
    {
        DP_DB_ReleaseDBAccess(db_type,DBC_DB_ACCESS_TYPE_UPDATE);
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS DBP_UpdateContentToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
    _in_ DBP_CONTENT_ELEMENT *update_content_element)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG *prog_id = NULL;

    PVR_DECLARE_FUNCTION("DBP_UpdateContentToLocalCatalog");
    PVR_LOG_FN_ENTRY();

    status = PVR_WRAP_CTLG_UpdateContent(PVRDB_DB_TYPE_PLANNER,filter_content_element, update_content_element);
    /* Notify clients */
    if (DP_API_STATUS_OK == status)
    {
        NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_UPDATED, filter_content_element,
                        update_content_element, NUM_OF_UPDATE_CONTENTS_01, TRUE, prog_id);
    }

    PVR_LOG_FN_EXIT (status);
    return status;
}

ULONG DBP_FormatContentQuery(_in_ DBP_CONTENT_ELEMENT *where_props,
                             _out_ UBYTE *sql_query)
{
    USHORT  query_length = 0;

    PVR_DECLARE_FUNCTION("DBP_FormatContentQuery");
    PVR_LOG_FN_ENTRY();

    query_length = PVRQUERY_FormatContentQuery(PVRDB_DB_TYPE_PLANNER,
                              where_props,
                              sql_query,
                              (UBYTE *)"=",                      //Defaults to =
                              (UBYTE *)SQL_AND,         //Defaults to AND
                              FORMAT_CONTENT_TYPE_WHERE);
    PVR_LOG_FN_EXIT (query_length);
    return query_length;
}

ULONG DBP_FormatWhereQueryUsingSingleConjunction(_in_ DBP_CONTENT_ELEMENT *where_props,
                            _in_ UBYTE *conjunction,
                            _out_ UBYTE *sql_query)
{
    USHORT  query_length = 0;

    PVR_DECLARE_FUNCTION("DBP_FormatWhereQueryUsingSingleConjunction");
    PVR_LOG_FN_ENTRY();

    query_length = PVRQUERY_FormatContentQuery(PVRDB_DB_TYPE_PLANNER, where_props, sql_query,
                            (UBYTE *)"=",                      //Defaults to =
                            conjunction,
                            FORMAT_CONTENT_TYPE_WHERE);

    PVR_LOG_FN_EXIT (query_length);
    return query_length;
}

ULONG DBP_FormatContentQueryEx(_in_ DBP_DB_TYPE db_type,
                            _in_ DBP_CONTENT_ELEMENT *where_props,
                            _in_ UBYTE *m_operator,
                            _in_ UBYTE *conjunction,
                            _out_ UBYTE *sql_query)
{
    USHORT  query_length = 0;

    PVR_DECLARE_FUNCTION("DBP_FormatContentQueryEx");
    PVR_LOG_FN_ENTRY();

    query_length = PVRQUERY_FormatContentQuery(db_type,
                              where_props,
                              sql_query,
                              m_operator,
                              conjunction,
                              FORMAT_CONTENT_TYPE_WHERE);

    PVR_LOG_FN_EXIT (query_length);
    return query_length;
}

SYSTEM_STATUS DBP_GetContentCountEx(_in_ DBP_CONTENT_REQUEST_RESULT *req_res)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    int     sql_status = SQLITE_OK;
    USHORT  query_length = 0;
    UBYTE   *err_msg = NULL;
    UBYTE   *sql_query = NULL;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    DP_CONTENT_REQUEST *req = NULL;

    PVR_DECLARE_FUNCTION("DBP_GetContentCountEx");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == req_res) || (NULL == req_res->request) || (NULL == req_res->result))
        {
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            PVR_LOG_FATAL(("Invalid Memory"));
            break;
        }

        if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        req = req_res->request;

        /* Start : Form query */
        query_length += sprintf((char *)(sql_query + query_length),
                            SQL_SELECT SQL_COUNT "(" SQL_STAR ")" SQL_FROM " %s " SQL_WHERE, DP_DB_GetTableName(req->db_type));

        if (req->filter_str)
        {
            /* User defined */
            query_length += sprintf((char *)(sql_query + query_length), "%s", req->filter_str);
        }
        else if (req->filter_content.num_of_properties)
        {
            /* Default format is AND */
            query_length += PVRQUERY_FormatContentQuery(req->db_type, &req->filter_content, sql_query + query_length, (UBYTE *)SQL_EQUALS,
                            (UBYTE *)SQL_AND, FORMAT_CONTENT_TYPE_WHERE);
        }
        else
        {
            /* Get total count of DB */
            DPUTIL_RemoveLastStr((char *)sql_query, SQL_WHERE);
        }
        /* End */

        pvrdb_sql_handle = DP_DB_AcquireReadHandle(req->db_type, DBP_GetCurrentSystemMode());

        if (NULL == pvrdb_sql_handle || NULL == pvrdb_sql_handle->db_read_handle)
        {
            sstatus = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("DB file handle is unavailable"));
            break;
        }
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
        sqlite3_create_function(pvrdb_sql_handle->db_read_handle, "stripEncodingPrefix",
                                1, SQLITE_ANY, NULL, stripEncodingPrefix, NULL, NULL);
#endif
        sql_status = sqlite3_exec(pvrdb_sql_handle->db_read_handle,
                                (char *)sql_query,
                                (void *)GetTableCount,
                                &req_res->result->total_available_results,
                                (char **)&err_msg);

        DP_DB_ReleaseReadHandle(req->db_type, pvrdb_sql_handle);

        sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

        PVR_LOG_INFO1(("DBP_GetContentCountEx: sqlite3_exec: status[%d] sql_query[%s] Err[%s]"
            "num_results[%lu]", sstatus, sql_query, err_msg, req_res->result->total_available_results));

        if (err_msg != NULL)
        {
            sqlite3_free(err_msg);
        }

    } while (FALSE);

    if(NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/* Retrieve the content list with the content properties - requested by the client */
SYSTEM_STATUS DBP_GetContentCount(_in_ DBP_CONTENT_ELEMENT *filter_content,
                             _out_ ULONG *result_count)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int     sql_status = SQLITE_OK;
    USHORT  query_length = 0;
    UBYTE   *err_msg = NULL;
    UBYTE   *sql_query = NULL;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;

    PVR_DECLARE_FUNCTION("DBP_GetContentCount");
    PVR_LOG_FN_ENTRY();

    do
    {

        if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
        {
            status = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        query_length += sprintf((char *)(sql_query + query_length),
                                    SQL_SELECT SQL_COUNT "(" SQL_STAR ")" SQL_FROM TABLE_PLANNER);

        if(filter_content)
        {
            query_length += sprintf((char *)(sql_query + query_length),SQL_WHERE);

            query_length += PVRQUERY_FormatContentQuery(PVRDB_DB_TYPE_PLANNER, filter_content,
                                                sql_query + query_length, (UBYTE *)"=", (UBYTE *)SQL_AND,
                                                FORMAT_CONTENT_TYPE_WHERE);
        }
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER,
                                                DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || NULL == pvrdb_sql_handle->db_read_handle)
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("DB file handle is unavailable"));
            break;
        }
        sql_status = sqlite3_exec(pvrdb_sql_handle->db_read_handle,
                                (char *)sql_query,
                                (void *)GetTableCount,
                                result_count,
                                (char **)&err_msg);

        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);
        status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

        PVR_LOG_INFO1(("DBP_GetContentCount: sqlite3_exec: status[%d] "
                "sql_query[%s] Err[%s] num_results[%lu]", status, sql_query, err_msg,*result_count));
        if (err_msg != NULL)
        {
            sqlite3_free(err_msg);
        }

    } while (FALSE);

    if(NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT (status);
    return status;
}

/* Retrieve the content list with the content properties - requested by the client */
SYSTEM_STATUS DBP_GetContentCountByFilter(_in_ UBYTE *filter,
                             _out_ ULONG *result_count)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int     sql_status = SQLITE_OK;
    USHORT  query_length = 0;
    UBYTE   *err_msg = NULL;
    UBYTE   *sql_query = NULL;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;

    PVR_DECLARE_FUNCTION("DBP_GetContentCountByFilter");
    PVR_LOG_FN_ENTRY();

    do
    {

        if(NULL == filter)
        {
            status = DP_API_STATUS_NOT_OK;
            PVR_LOG_FATAL(("filter is null"));
            break;
        }

        if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
        {
            status = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        query_length += sprintf((char *)(sql_query + query_length),
                                    SQL_SELECT SQL_COUNT "(" SQL_STAR ")" SQL_FROM TABLE_PLANNER);

        query_length += sprintf((char *)(sql_query + query_length),SQL_WHERE"%s", filter);
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER,
                                                DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || NULL == pvrdb_sql_handle->db_read_handle)
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("DB file handle is unavailable"));
            break;
        }
        sql_status = sqlite3_exec(pvrdb_sql_handle->db_read_handle,
                                (char *)sql_query,
                                (void *)GetTableCount,
                                result_count,
                                (char **)&err_msg);

        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);
        status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

        PVR_LOG_INFO1(("DBP_GetContentCount: sqlite3_exec: status[%d] "
                "sql_query[%s] Err[%s] num_results[%lu]", status, sql_query, err_msg,*result_count));
        if (err_msg != NULL)
        {
            sqlite3_free(err_msg);
        }

    } while (FALSE);

    if(NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS PVRQUERY_BindValue(DBP_DB_TYPE db_type, sqlite3_stmt *sql_stmt,
                                ULONG col_index,
                                DBP_CONTENT_PROPERTY *content_property)
{
    SYSTEM_STATUS       sstatus = DP_API_STATUS_OK;
    PVRDB_SQL_DATATYPE  prop_type = SQL_DATATYPE_NONE;
    sqlite3_int64       val = 0ULL;
    UBYTE*  string = NULL;
    UBYTE*  local_string = NULL;
    USHORT  actual_string_len = 0;
    USHORT  max_string_len = 0;

    PVR_DECLARE_FUNCTION("PVRQUERY_BindValue");
    PVR_LOG_FN_ENTRY();

    /* Add property values */
    prop_type = DP_DB_GetSQLDataType(db_type, content_property->pvr_property_id);
    switch(prop_type)
    {
        case SQL_DATATYPE_INTEGER:
        case SQL_DATATYPE_INT:
        {
            if (SQLITE_OK != sqlite3_bind_int(sql_stmt, col_index,
                                    content_property->property_value.integer_value))
            {
                PVR_LOG_FATAL(("Bind int Failed"));
                sstatus = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                PVR_LOG_INFO1(("Integer: Prop[%u] val[%u]",
                    content_property->pvr_property_id,
                    content_property->property_value.integer_value));
            }
        }
        break;

        case SQL_DATATYPE_CHAR:
        case SQL_DATATYPE_VARCHAR:
        {
            string = content_property->property_value.char_value.char_value;
            max_string_len = content_property->property_value.char_value.length;
            actual_string_len = max_string_len;

            if( string != NULL
                && ((content_property->pvr_property_id== EMD_PLANNER_PROP_TITLE)
                    || (content_property->pvr_property_id== EMD_PLANNER_PROP_SYNOPSIS)
                    || (content_property->pvr_property_id == EMD_PLANNER_PROP_CHANNEL_NAME)
                    || (content_property->pvr_property_id == EMD_PLANNER_PROP_GRP_TITLE)
                    || (content_property->pvr_property_id == EMD_PLANNER_PROP_DEFAULT_TITLE_NAME)))
            {
#ifndef FEATURE_VWS_SUPPORT
                /* Additional byte has been allocated for adding string format
                 * and NULL terminator.
                 */
                max_string_len+=2;
                local_string = (UBYTE*)DP_Malloc(max_string_len);
                if (local_string != NULL)
                {
                    memset(local_string, 0x00, max_string_len);
                    DPUTIL_ConvertToDVBString(string,
                                              local_string,
                                              &actual_string_len,
                                              max_string_len);

                    if (SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
                                        (char*)local_string,
                                        actual_string_len, SQLITE_TRANSIENT))
                    {
                        PVR_LOG_FATAL(("Bind text Failed"));
                        sstatus = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        PVR_LOG_INFO1(("Varchar: Prop[%u] val[%s]",
                            content_property->pvr_property_id,
                            local_string));
                    }
                    DP_Free(local_string);
                }
#else
                if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                {
                    /*  [CTR-5228]: Previous logic returned TRUE for some non-utf8 strings as utf8,
                        resulting in invalid string stored in planner.db without conversion. Hence having this new logic
                        for importing data from XCTLG to planner.db. */
                    if (TRUE == APPBASE_FindUTF8StringPresent(string, &actual_string_len))
                    {
                        if ( SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
                                (char *)string,
                                actual_string_len,
                                SQLITE_TRANSIENT))
                        {
                            PVR_LOG_FATAL(("Bind text Failed for utf 8 string"));
                            sstatus = DP_API_STATUS_NOT_OK;
                        }
                    }
                    else if (OK == ENGAPICmcUtilGetUtf8StringFromDvbString(string,
                                   &local_string, &max_string_len))
                    {
                        if ( SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
                                    (char *)local_string,
                                    max_string_len,
                                    SQLITE_TRANSIENT))
                        {
                            PVR_LOG_FATAL(("Bind text Failed for converted dvb string"));
                            sstatus = DP_API_STATUS_NOT_OK;
                        }
                        APIFree(local_string);
                    }
                    else
                    {
                        PVR_LOG_ERROR(("invalid string not in utf8/dvb Bind CHAR db_type[%d] prop[%d], \
                                        val[%s], len[%ld], col_index[%d]",db_type,
                                        content_property->pvr_property_id,
                                        (char *)string,
                                        actual_string_len, col_index));
                    }
                }
                else
                {
                    if ( SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
                                    (char *)string,
                                    max_string_len,
                                    SQLITE_TRANSIENT))
                    {
                        PVR_LOG_FATAL(("Bind text Failed for non utf 8 string.."));
                        sstatus = DP_API_STATUS_NOT_OK;
                    }
                }
#endif
            }
            else
            {
                if (SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
                                    (char*)content_property->property_value.char_value.char_value,
                                    content_property->property_value.char_value.length,
                                    SQLITE_TRANSIENT))
                {
                    PVR_LOG_FATAL(("Bind text Failed"));
                    sstatus = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PVR_LOG_INFO1(("Varchar: Prop[%u] val[%s]",
                        content_property->pvr_property_id,
                        (char*)content_property->property_value.char_value.char_value));
                }
            }
        }
        break;

        case SQL_DATATYPE_INT64:
        {
            if (EMD_PLANNER_PROP_EVENT_REF == content_property->pvr_property_id)
            {
                DVB_EVENT_REF *event_ref = (DVB_EVENT_REF *)content_property->property_value.priv_value.priv_value;
                PVR_LOG_INFO1(( "event_ref[%u,%u,%u,%u]",
                                event_ref->event_id,
                                event_ref->service_id,
                                event_ref->transport_stream_id,
                                event_ref->original_network_id) );

                val = DP_CREATE_EVENT_LOCATOR( event_ref->original_network_id, \
                                               event_ref->transport_stream_id, \
                                               event_ref->service_id, \
                                               event_ref->event_id );

                PVR_LOG_INFO1(("Prop[%u] event ref val[%lld]",
                    content_property->pvr_property_id,
                    val));
                if (SQLITE_OK != sqlite3_bind_int64(sql_stmt, col_index, val))
                {
                    PVR_LOG_FATAL(("Bind Int64 (event_red) Failed"));
                    sstatus = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
            /* The properties which is 64 bit field in schema but not in its client like xcatalog, then it
                will become a special member. Hence those fields had to be handled like the above event_ref.
                Hence add all special properties above this and leave the only 64 bit fields to flow to else */
            else
            {
                DBP_XI64 *dbp_xi64 = &(content_property->property_value.dbp_xi64);

                val = (sqlite3_int64)dbp_xi64->val[1];
                val = (val << 32);
                val |= dbp_xi64->val[0];

                PVR_LOG_INFO1(("Prop[%u] val[%lld]",
                    content_property->pvr_property_id, val));
                if (SQLITE_OK != sqlite3_bind_int64(sql_stmt, col_index, val))
                {
                    PVR_LOG_FATAL(("Bind Int64 (event_red) Failed"));
                    sstatus = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
        }
        break;

        case SQL_DATATYPE_BLOB:
        {
            UBYTE   *data = (UBYTE *)content_property->property_value.priv_value.priv_value;
            ULONG   size = content_property->property_value.priv_value.size;
            ULONG   full_size = 0;
            char    *temp_str = NULL;

            full_size = size + sizeof(ULONG); /* 4 bytes for length field */
            temp_str = (char *)DP_Malloc(full_size);
            if (NULL != temp_str)
            {
                temp_str[0] = (UBYTE)((size & 0x000000FF));
                temp_str[1] = (UBYTE)((size & 0x0000FF00) >> BIT_OFFSET_8);
                temp_str[2] = (UBYTE)((size & 0x00FF0000) >> BIT_OFFSET_16);
                temp_str[3] = (UBYTE)((size & 0xFF000000) >> BIT_OFFSET_24);
                memcpy(&temp_str[4], data, size);
                if(SQLITE_OK != sqlite3_bind_blob(sql_stmt,
                                                  col_index,
                                                  (char *)temp_str,
                                                  full_size,
                                                  SQLITE_TRANSIENT))
                {
                    PVR_LOG_FATAL(("Bind blob Failed"));
                    sstatus = DP_API_STATUS_NOT_OK;
                }

                DP_Free(temp_str);
            }
        }
        break;

        default:
        {
            PVR_LOG_FATAL(("SQL_DATATYPE_NONE  prop_type[%u]", prop_type));
        }
        break;
    }

    return sstatus;
}

SYSTEM_STATUS PVRQUERY_CheckRequestEventType(_in_ DBP_CHECK_REQUEST *dbp_check_request,
                                _in_out_ DBP_CHECK_REQUEST_RESULT *dbp_check_request_result,
                                _in_out_ ULONG *num_items)
{
    #define CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT 3
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_REQUEST *p_content_request = NULL;
    DBP_CONTENT_ELEMENT *p_content_element = NULL;
    EMD_PLANNER_PROP    pvr_prop_id_list[CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT] = {EMD_PLANNER_PROP_MAX};
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  *p_content_res_props = NULL;

    UBYTE   *sql_query  = NULL;
    ULONG   query_length = 0;
    int     sql_status = SQLITE_OK;
    UBYTE   *err_msg = NULL;
    UBYTE   *p_filter_str = NULL;
    ULONG   *p_dbp_check_request_cb_args = NULL;
    ULONG   cnt = 0;
    ULONG   offset = 0;
    PVRDB_SQL_HANDLE    *pvrdb_sql_handle = NULL;
    DP_SQL_EXEC_PARAM   param = {0};
    DBP_CONTENT_ELEMENT     filter_content = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_REQUEST_RESULT req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;

    PVR_DECLARE_FUNCTION("PVRQUERY_CheckRequestEventType");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (dbp_check_request == NULL)
        {
            PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: dbp_check_request is NULL"));
            break;
        }

        p_content_res_props = (DBP_CONTENT_RES_PROP_VALUE *) DP_Malloc(
                                sizeof (DBP_CONTENT_RES_PROP_VALUE) *
                                (*num_items) * CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT);
        p_dbp_check_request_cb_args = (ULONG *)DP_Malloc(
                                        sizeof (ULONG) * (*num_items) *
                                        CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT);
        sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE);
        if ((NULL == p_content_res_props)
            || (NULL == p_dbp_check_request_cb_args)
            || (NULL == sql_query))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("PVRQUERY_CheckRequestEventType: Memory unavailable to create query"));
            break;
        }

        pvr_prop_id_list[0] = EMD_PLANNER_PROP_PROGRAMID;
        pvr_prop_id_list[1] = EMD_PLANNER_PROP_STRATEGY_REMIND;
        pvr_prop_id_list[2] = EMD_PLANNER_PROP_NVRAM_SLOT_NUM;
        content_request.content_req_prop.num_props = CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id_list[0];
        content_request.num_of_req_results = (*num_items);

        PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: type[%u]",
            dbp_check_request->type));
        if (dbp_check_request->type == DBP_CHECK_REQUEST_TYPE_PROG_ID)
        {
            content_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
            content_property.property_value.integer_value = dbp_check_request->data.prog_id;
            filter_content.num_of_properties = 1;
            filter_content.content_property = &content_property;
            p_content_element = &filter_content;
        }
        else if (dbp_check_request->type == DBP_CHECK_REQUEST_TYPE_CONTENT_ELEMENT)
        {
            p_content_element = dbp_check_request->data.content_element;
        }
        else if (dbp_check_request->type == DBP_CHECK_REQUEST_TYPE_CONTENT_REQUEST)
        {
            p_content_request = dbp_check_request->data.content_request;

            if (p_content_request == NULL)
            {
                PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: p_content_request is NULL"));
                break;
            }

            if (p_content_request->filter_str != NULL)
            {
                p_filter_str = p_content_request->filter_str;
            }
            else
            {
                p_content_element = &(p_content_request->filter_content);
            }
        }

        query_length += FormatPPVRQuerySelectProperties(PVRDB_DB_TYPE_PLANNER,
                                        &(content_request.content_req_prop),
                                        (sql_query + query_length));
        query_length += sprintf((char *)(sql_query + query_length), SQL_WHERE);
        if (NULL != p_content_element)
        {
            query_length += DBP_FormatContentQuery(p_content_element,
                                        (sql_query + query_length));
        }
        else if (NULL != p_filter_str)
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s", p_filter_str);
        }
        else
        {
            PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: p_content_element and p_filter_str are NULL"));
            break;
        }

        content_result.content_res_props = p_content_res_props;
        for (cnt = 0; (cnt < (*num_items)) &&
            (offset < (*num_items * CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT)); cnt++)
        {
            /* Initialize the output value of program id field */
            p_dbp_check_request_cb_args[offset] = DBP_INVALID_PROGRAM_ID;
            p_content_res_props[offset].integer_value = &(p_dbp_check_request_cb_args[offset]);
            offset++;

            /* Initialize the output value of strategy remind field */
            p_dbp_check_request_cb_args[offset] = FALSE;
            p_content_res_props[offset].integer_value = &(p_dbp_check_request_cb_args[offset]);
            offset++;

            /* Initialize the output value of strategy remind field */
            p_dbp_check_request_cb_args[offset] = DBP_ILLEGAL_NVRAM_SLOT;
            p_content_res_props[offset].integer_value = &(p_dbp_check_request_cb_args[offset]);
            offset++;
        }

        req_res.request = &content_request;
        req_res.result = &content_result;
        param.max = content_request.num_of_req_results;
        param.buffer = (void *)&req_res;

        PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: sqlite3_exec: sql_query[%s] ", sql_query));

        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER,
                                                DBP_GetCurrentSystemMode());

        if(NULL != pvrdb_sql_handle && NULL != pvrdb_sql_handle->db_read_handle)
        {
            sql_status = sqlite3_exec(
                            pvrdb_sql_handle->db_read_handle,
                            (char *)sql_query,
                            (void *)PPVRGenericCallback,
                            &param,
                            (char **)&err_msg);
            DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);
            if (err_msg != NULL)
            {
                PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: sqlite3_exec: sql_status[%d] num results[%u] Err[%s]",
                    sql_status, param.index, err_msg));
                sqlite3_free(err_msg);
            }
        }

        if (sql_status == SQLITE_OK)
        {
            sstatus = DP_API_STATUS_OK;
            *num_items = content_result.num_of_results_filled = param.index;

            if (content_result.num_of_results_filled != (*num_items))
            {
                PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: tot[%u] filled[%d] asked[%d]",
                    content_result.total_available_results,
                    content_result.num_of_results_filled,
                    (*num_items)));
            }

            for (cnt = 0, offset = 0; (cnt < (*num_items)) &&
                    (offset < (*num_items * CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT));
                    cnt++, (offset+=CHECK_REQUEST_EVENT_TYPE_PROP_ID_LIST_CNT))
            {
                if ((DBP_INVALID_PROGRAM_ID != p_dbp_check_request_cb_args[offset])
                    && (p_dbp_check_request_cb_args[offset+1] == TRUE))
                {
                    dbp_check_request_result[cnt].prog_id = p_dbp_check_request_cb_args[offset];
                    dbp_check_request_result[cnt].is_reminder = (ULONG)TRUE;
#if IS_ZAPPER_OR_DVRLITE
                    dbp_check_request_result[cnt].is_reminder_in_ram = TRUE;
                    dbp_check_request_result[cnt].nvram_slot = p_dbp_check_request_cb_args[offset + 2];
#endif
                    PVR_LOG_INFO1(("PVRQUERY_CheckRequestEventType: cnt[%d] offset[%d] prog_id[%u] is_reminder[%d] is_reminder_in_ram[%u]",
                        cnt, offset, dbp_check_request_result[cnt].prog_id,
                        dbp_check_request_result[cnt].is_reminder,
                        dbp_check_request_result[cnt].is_reminder_in_ram));
                }
                else
                {
                    dbp_check_request_result[cnt].prog_id = DBP_INVALID_PROGRAM_ID;
                    dbp_check_request_result[cnt].is_reminder = FALSE;
                    dbp_check_request_result[cnt].is_reminder_in_ram = FALSE;
                    dbp_check_request_result[cnt].nvram_slot = DBP_ILLEGAL_NVRAM_SLOT;
                }
            }
        }
    } while (FALSE);

    if (NULL != p_content_res_props)
    {
        DP_Free(p_content_res_props);
    }

    if (NULL != p_dbp_check_request_cb_args)
    {
        DP_Free(p_dbp_check_request_cb_args);
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}


static void PVRClient_NotifyDBUpdateOnRegisteredProperties(
                         _in_ DBP_CONTENT_ELEMENT content_element,
                         DBP_NOTIFY_PL* pl)
{
    uint32_t  client_index;
    uint32_t client_prop_index;
    uint32_t prop_index;
    BOOLEAN is_client_notify = FALSE;
    uint32_t num_changed_props = 0;
    DBP_NOTIFY_REGISTERED_PROP_UPDATE_PL update_prop_pl = {0};

    PVR_DECLARE_FUNCTION("PVRClient_NotifyDBUpdateOnRegisteredProperties");

    for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
    {
        /*perform for all clients who have registered interest in spcific properties */
        is_client_notify = FALSE;
        num_changed_props = 0;
        memset(&update_prop_pl, 0x00, sizeof(DBP_NOTIFY_REGISTERED_PROP_UPDATE_PL));

        for (client_prop_index = 0; client_prop_index < f_dbc_planner_client_prop[client_index].num_props; client_prop_index++)
        {
            for (prop_index = 0; prop_index < content_element.num_of_properties; prop_index++)
            {
                /*even if a single property in the list of monitored properties is matched in the batch of properties,
                notify client with the group of properties which have been updated*/

                if (f_dbc_planner_client_prop[client_index].interested_planner_props[client_prop_index]
                    == content_element.content_property[prop_index].pvr_property_id)
                {
                    if(num_changed_props < DP_DB_PLANNER_MAX_UPDATED_PROPERTIES)
                    {
                        update_prop_pl.updated_props[num_changed_props].pvr_property_id = content_element.content_property[prop_index].pvr_property_id;

                        num_changed_props++;
                    }
                    else
                    {
                        PVR_LOG_INFO1(("WARNING number of properties updated is more than DP_DB_PLANNER_MAX_UPDATED_PROPERTIES"));
                    }
                    is_client_notify = TRUE;
                }
            }
        }

        if(is_client_notify == TRUE)
        {
            update_prop_pl.identifier = pl->identifier;
            update_prop_pl.num_of_properties = num_changed_props;

            PVR_LOG_INFO1(("number of properties updated is [%d]", num_changed_props));

            PVRCLIENT_NotifyClient(f_dbc_planner_client_prop[client_index].handle,
                                EVENT_DBP_REGISTERED_PROPERTY_UPDATED,
                                (void*)&update_prop_pl);
        }
    }
}


BOOLEAN PVRQUERY_IsUpdateRequested(DBP_CONTENT_ELEMENT *update_content_element,
                                   EMD_PLANNER_PROP property_id)
{
    BOOLEAN is_update_requested = FALSE;
    ULONG indx = 0;

    PVR_DECLARE_FUNCTION("PVRQUERY_IsUpdateRequested");
    PVR_LOG_FN_ENTRY();

    /* Add property strings */
    for (indx = 0; indx < update_content_element->num_of_properties; indx++)
    {
        if (property_id == update_content_element->content_property[indx].pvr_property_id)
        {
            is_update_requested = TRUE;
            break;
        }
    }

    PVR_LOG_INFO1(("PVRQUERY_IsUpdateRequested : property_id[%d] is_update_requested[%d]",
        property_id, is_update_requested));

    PVR_LOG_FN_EXIT (is_update_requested);
    return is_update_requested;
}

SYSTEM_STATUS PVRQUERY_GetContentPropValue(DBP_DB_TYPE db_type,
                                            DBP_CONTENT_ELEMENT *update_content_element,
                                            ULONG property_id,
                                            void **data)
{
    ULONG indx = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    PVRDB_SQL_DATATYPE prop_type = SQL_DATATYPE_NONE;

    PVR_DECLARE_FUNCTION("PVRQUERY_GetContentPropValue");
    PVR_LOG_FN_ENTRY();

    /* Add property strings */
    PVR_LOG_INFO1(("PVRQUERY_GetContentPropValue : update_content_element->num_of_properties[%u]",
        update_content_element->num_of_properties));

    for (indx = 0; indx < update_content_element->num_of_properties; indx++)
    {

        if (property_id == update_content_element->content_property[indx].pvr_property_id)
        {
            /* Add property values */
            prop_type = DP_DB_GetSQLDataType(db_type,
                            update_content_element->content_property[indx].pvr_property_id);
            switch(prop_type)
            {
                case SQL_DATATYPE_INTEGER:
                case SQL_DATATYPE_INT:
                {
                    *((ULONG **)data) = (ULONG *)&(update_content_element->content_property[indx].property_value.integer_value);
                    status = DP_API_STATUS_OK;
                    PVR_LOG_INFO1(("PVRQUERY_GetContentPropValue : integer_value[%lu]",
                        update_content_element->content_property[indx].property_value.integer_value));
                }
                break;

                case SQL_DATATYPE_CHAR:
                case SQL_DATATYPE_VARCHAR:
                {
                    *data = update_content_element->content_property[indx].property_value.char_value.char_value;
                    status = DP_API_STATUS_OK;
                    PVR_LOG_INFO1(("PVRQUERY_GetContentPropValue : char_value[%p]",
                        update_content_element->content_property[indx].property_value.char_value.char_value));
                }
                break;

                case SQL_DATATYPE_INT64:
                {
                    if ((db_type == PVRDB_DB_TYPE_PLANNER) && (property_id == EMD_PLANNER_PROP_EVENT_REF))
                    {
                        *data = update_content_element->content_property[indx].property_value.priv_value.priv_value;
                        status = DP_API_STATUS_OK;
                        PVR_LOG_INFO1(("PVRQUERY_GetContentPropValue : private_value[%p]",
                            update_content_element->content_property[indx].property_value.priv_value.priv_value));
                    }
                    else
                    {
                        *((DBP_XI64 **)data) = (DBP_XI64 *)&(update_content_element->content_property[indx].property_value.dbp_xi64);
                        status = DP_API_STATUS_OK;
                        PVR_LOG_INFO1(("PVRQUERY_GetContentPropValue : high val[%d] low val[%d]",
                            update_content_element->content_property[indx].property_value.dbp_xi64.val[1],
                            update_content_element->content_property[indx].property_value.dbp_xi64.val[0]));
                    }
                }
                break;

                default:
                    break;
            }

            break;
        }
    }

    PVR_LOG_INFO1(("PVRQUERY_GetContentPropValue : property_id[%d] status[0x%x]", property_id, status));
    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS PVRQUERY_DeleteProgIds(_in_ ULONG num_of_programs,
                                     _in_ ULONG *program_id,
                                     _in_ PVR_UPDATE_TYPE update_type)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DP_DELETE_CONTENT_REQ_PARAM del_req_param = INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM;
    DBP_NOTIFY_PL pl = {0};

    PVR_DECLARE_FUNCTION("PVRQUERY_DeleteProgIds");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRQUERY_DeleteProgIds: delete program_id[0x%x]", *program_id));
    do
    {
        content_element.content_property = &content_property;
        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                    EMD_PLANNER_PROP_PROGRAMID,
                                    *program_id,
                                    content_element.num_of_properties);

        SetPlannerShowProp(&content_element, FALSE);
        del_req_param.db_type = PVRDB_DB_TYPE_PLANNER;
        del_req_param.dp_content_element = &content_element;
        sstatus = PVR_WRAP_CTLG_DeleteEvent(&del_req_param,
                                        CATALOG_SOURCE_NVRAM);
        PVR_LOG_INFO1(("PVRQUERY_DeleteProgIds: NVRAM delete sstatus[0x%x]", sstatus));

        pl.db_type = del_req_param.db_type;
        pl.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        pl.identifier = *program_id;

        /* Notifying before deleting an event */
        pl.result.unsigned_val = FALSE;
        PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);

        sstatus = DBP_DeleteDVRContent(&content_element, NULL);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_INFO1(("PVRQUERY_DeleteProgIds: Failed to delete local content"));
            SetPlannerShowProp(&content_element, TRUE);
            sstatus = DP_API_STATUS_NOT_OK;
        }
        else
        {
            /* Notifying deleted event after successfully deleted */
            pl.result.unsigned_val = TRUE;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }

    } while(FALSE);

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/* his function called internally whenever XTV updates content in MasterDB*/
SYSTEM_STATUS PVRQUERY_UpdateContent(
                                    _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                     _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                     _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG *prog_id = NULL;

    PVR_DECLARE_FUNCTION("PVRQUERY_UpdateContent");
    PVR_LOG_FN_ENTRY();

    PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER, filter_content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&prog_id);

    status = DBP_UpdateDVRContent(filter_content_element,
                                update_content_element,
                                num_of_contents);

    /* Notify clients about property updates */
    if (DP_API_STATUS_OK == status)
    {
        NotifyClient(E_XCATALOG_NOTIFY_PROGRAM_UPDATED, filter_content_element,
                        update_content_element, NUM_OF_UPDATE_CONTENTS_01, TRUE, prog_id);
    }
    else
    {
        PVR_LOG_INFO1(("PVRQUERY_UpdateContent :: Not notifying Update bcz of temp entry"));
    }

    PVR_LOG_FN_EXIT (status);
    return status;
}



/***************************************/
/* Global API definitions - end        */
/***************************************/

/*****************************************************************************
*
* Function Name :   DBP_RegisterClientMonitoredProperties
* Description   :   Register the client interest into specific property changes.
*
* Parameters    :   _in_ client_handle - handle of the content
*                   _in_ num_props- number of properties in the list of properties
*                   _in_ interested_props - array of properties client is interested in.
* Returns       :   none
*
*****************************************************************************/
void DBP_RegisterClientMonitoredProperties(
                        DBC_CLIENT_HANDLE client_handle,
                        uint8_t num_props,
                        uint32_t*  interested_props)
{
    uint32_t  client_index;
    uint32_t prop_index;

    PVR_DECLARE_FUNCTION("DBP_RegisterClientMonitoredProperties");

    for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
    {
        if((DBC_CLIENT_HANDLE)NULL == f_dbc_planner_client_prop[client_index].handle)
        {
            f_dbc_planner_client_prop[client_index].handle = client_handle;
            f_dbc_planner_client_prop[client_index].num_props = num_props;
            f_dbc_planner_client_prop[client_index].interested_planner_props =
                                          DP_Malloc(num_props * sizeof(uint32_t));
            if(f_dbc_planner_client_prop[client_index].interested_planner_props != NULL)
            {
                for (prop_index = 0; prop_index < DBC_MAX_NUMBER_OF_CLIENT; prop_index++)
                {
                    f_dbc_planner_client_prop[client_index].interested_planner_props[prop_index] = interested_props[prop_index];
                }
            }
            else
            {
                PVR_LOG_INFO1(("DBP_RegisterClientMonitoredProperties:unable to allocate memory for interested props"));
            }
            break;
        }
    }
}


/*Get properties of a single content from PLANNER based on Program ID */
SYSTEM_STATUS DBP_GetContentProperties(_in_ ULONG prog_id, _in_out_ DBP_CONTENT_ELEMENT * result)
{
    SYSTEM_STATUS           status      = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property[2] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PVR_DECLARE_FUNCTION("DBP_GetContentProperties");
    PVR_LOG_INFO1(("prog_id[%d]", prog_id));

    /* Initialize the filter properties */
    filter.content_property = &ppvr_property[0];

    DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                                EMD_PLANNER_PROP_PROGRAMID,
                                prog_id,
                                filter.num_of_properties);

    DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                                EMD_PLANNER_PROP_IS_SHOW,
                                1,
                                filter.num_of_properties);

    status =
        PVRDB_Prepared_Stmt_Execute(PVRDB_DB_TYPE_PLANNER,
                                    PVRDB_SQL_PREPARE_STMT_GET_CONTENT,
                                    &filter,
                                    result);

    PVR_LOG_INFO1(("ContentProperties fetch status[0x%x]", status));
    PVR_LOG_INFO1(("status[0x%x]", status));
    return status;
}

/* Get properties of a single content from PLANNER based on Program ID */
SYSTEM_STATUS DBP_GetContentPropertiesEx(_in_out_ DP_CONTENT_REQUEST_RESULT *req_res)
{
    SYSTEM_STATUS           sstatus     = DP_API_STATUS_NOT_OK;
    DP_CONTENT_ELEMENT      result      = INITIALIZE_DBP_CONTENT_ELEMENT;

    PVR_DECLARE_FUNCTION("DBP_GetContentPropertiesEx");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == req_res) || (NULL == req_res->request) || (NULL == req_res->result))
        {
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        result.num_of_properties = req_res->request->content_req_prop.num_props;
        result.content_property =
            (DP_CONTENT_PROPERTY *)DP_Malloc(
                sizeof(DP_CONTENT_PROPERTY) * result.num_of_properties);

        /* Freeing up resources if memory allocation failed */
        if (NULL == result.content_property)
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            break;
        }

        memset(result.content_property, 0x0, sizeof(DP_CONTENT_PROPERTY) * result.num_of_properties);

        /* Change to executable format */
        ConvertReqResToContentElement(req_res, &result);

        sstatus =
            PVRDB_Prepared_Stmt_Execute(req_res->request->db_type,
                req_res->request->prep_stmt_idx,
                    &(req_res->request->filter_content), &result);

        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            /* Change to return format */
            ConvertContentElementToReqRes(req_res, result.content_property);
        }

        DP_Free(result.content_property);

    } while (FALSE);

    PVR_LOG_INFO1(("ContentProperties fetch status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/*Get properties of a single content from PLANNER based on Program ID */
SYSTEM_STATUS DBP_GetCDSProperties(_in_ ULONG prog_id, _in_ void *res_hndl, _in_out_ DBP_CONTENT_ELEMENT * res_data)
{
    DBP_CONTENT_RES_PROP_VALUE          res_prop_value = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    SYSTEM_STATUS                       status      = DP_API_STATUS_NOT_OK;
    ULONG                               cnt = 0;
    ULONG                               dyn_map_idx = 0;

    PVR_DECLARE_FUNCTION("DBP_GetCDSProperties");

    /* Read any req. prop for prepared ProgId */
    status = PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_PLANNER, res_hndl,res_data);
    if (DP_API_STATUS_OK != status)
    {
        PVR_LOG_INFO1(("PVRDB_Prepared_Stmt_GetResult : status = %lu, ReadHandle %p",
            status, (void *)res_hndl));
    }

    /* Fetch dynamic properties. */
    for (cnt = 0; cnt < res_data->num_of_properties; cnt++)
    {
        if (TRUE == IsDynamicProperty(res_data->content_property[cnt].pvr_property_id, &dyn_map_idx))
        {
            switch (GET_DYNAMIC_MAP_DATA_TYPE(dyn_map_idx))
            {
                case PVRQUERY_PROP_DATATYPE_LONG:
                case PVRQUERY_PROP_DATATYPE_BOOL:
                    res_prop_value.integer_value = &(res_data->content_property[cnt].property_value.integer_value);
                    break;

                case PVRQUERY_PROP_DATATYPE_XI64:
                    res_prop_value.dbp_xi64 = &(res_data->content_property[cnt].property_value.dbp_xi64);
                    break;

                default:
                    PVR_LOG_WARN(("Invalid Data type %u",GET_DYNAMIC_MAP_DATA_TYPE(dyn_map_idx)));
                    break;
            }

            status = HandleGetDynamicProperties(GET_DYNAMIC_MAP_SRC_TYPE(dyn_map_idx),
                                                prog_id,
                                                res_data->content_property[cnt].pvr_property_id,
                                                &res_prop_value);

            if (DP_API_STATUS_OK != status)
            {
                PVR_LOG_INFO1(("HandleGetDynamicProperties : status = %lu",
                    status));
                break;
            }
        }
    }

     /* Some props might not be in DB when in Zapper mode.
           * Hence read from SI
           */
     status = PVR_WRAP_CTLG_GetContentResult(prog_id, res_data);
     if (DP_API_STATUS_OK != status)
     {
         PVR_LOG_INFO1(("DBP_GetCDSProperties : status = %lu, ReadHandle %p",
             status, (void *)res_hndl));
     }

    return status;
}

SYSTEM_STATUS DBP_StartChangeProcess(_in_ ULONG prog_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DBP_StartChangeProcess");
    PVR_LOG_FN_ENTRY();

    if (DBP_INVALID_PROGRAM_ID != prog_id)
    {
        sstatus = PVR_WRAP_CTLG_StartProcess(prog_id);
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit)
{
    SYSTEM_STATUS           sstatus                 = DP_API_STATUS_OK;
    DBP_NOTIFY_PL           pl                      = {0};
    DBP_CONTENT_ELEMENT     content_element         = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property        = INITIALIZE_DBP_CONTENT_PROPERTY;

    DBP_CONTENT_ELEMENT     filter_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1]             = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[10]         = {INITIALIZE_DBP_CONTENT_PROPERTY};
    int                     prop_index              = 0;

    PVR_DECLARE_FUNCTION("DBP_FinishChangeProcess");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("prog_id[%d] commit[%d]", prog_id, commit));

    do
    {
        if (DP_API_STATUS_OK != (sstatus = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }
        sstatus = PVR_WRAP_CTLG_FinishProcess(prog_id, commit);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_WRAP_CTLG_Unlock();
            break;
        }

        if (commit == TRUE)
        {
            /* Make the entry as committed, by resetting the temporary property.
                This is not required if it is in PVR mode as catalog will
                reset this property once after successfull catalog finish process */
            /* Fill Filter properties */
            DP_DB_CreateFilterForProgID(PVRDB_DB_TYPE_PLANNER, &filter_content_element, &filter_prop[0], prog_id);

            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TEMP_BOOKED, 0, prop_index);
            update_content_element.content_property = &update_prop[0];
            update_content_element.num_of_properties = prop_index;

            sstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
            PVR_WRAP_CTLG_Unlock();

            PVR_LOG_INFO1(("Sending E_XCATALOG_NOTIFY_PROGRAM_ADDED for prog_id[%d]", prog_id));
            pl.db_type = PVRDB_DB_TYPE_PLANNER;
            pl.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
            pl.identifier = prog_id;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }

        /* For PVR mode catalog will take care of updating db
            both w.r.t commit true/false. In case of true it
            will update temp entry as false and in caes of
            false it will delete the entry from db */
        else if ((FALSE == commit)
            && (DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode()))
        {
            PVR_WRAP_CTLG_Unlock();
            /* Notify before deletion */
            pl.db_type = PVRDB_DB_TYPE_PLANNER;
            pl.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
            pl.identifier = prog_id;

            /* Notify before deletion */
            pl.result.unsigned_val = FALSE;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);

            content_element.content_property = &content_property;
            content_element.num_of_properties = 0;

            DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                    EMD_PLANNER_PROP_PROGRAMID, prog_id, content_element.num_of_properties);

            if (DP_API_STATUS_OK != (sstatus = PVR_WRAP_CTLG_Lock()))
            {
                break;
            }
            SetPlannerShowProp(&content_element, FALSE);
            DBP_DeleteDVRContent(&content_element, NULL);
            PVR_WRAP_CTLG_Unlock();
            /* Ignoring the return status as already nvram entry is deleted successfully */
            /* Notify before deletion */
            pl.result.unsigned_val = TRUE;
           PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }
        else
        {
            PVR_WRAP_CTLG_Unlock();
        }
    } while(FALSE);

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

#ifdef ENABLE_PPVR_DEBUG
void PrintPPVRDB(DBP_DB_TYPE db_type)
{
    ULONG               num_of_elements = 0;
    int32_t             sqlite_status = SQLITE_ERROR;
    char                *sqlite_message = NULL;
    PVRDB_SQL_HANDLE    *pvrdb_sql_handle = NULL;

    PVR_DECLARE_FUNCTION("PrintPPVRDB");
    PVR_LOG_INFO1(("PrintPPVRDB"));

    if(db_type == PVRDB_DB_TYPE_SIGNUP)
    {
    //Debug print count
        sqlite_status = sqlite3_exec(g_signup_db_info.db_handle[PVRDB_INDEX_PRIMARY],
                        "SELECT count(*) FROM " TABLE_SIGNUP,
                        (void *)GetTableCount, &num_of_elements,
                        &sqlite_message);
        if (sqlite_message != NULL)
        {
            sqlite3_free(sqlite_message);
        }
    }
    else if(db_type == PVRDB_DB_TYPE_PLANNER)
    {
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER,
                                                DBP_GetCurrentSystemMode());
        if (NULL != pvrdb_sql_handle && NULL != pvrdb_sql_handle->db_read_handle)
        {
            sqlite_status = sqlite3_exec(pvrdb_sql_handle->db_read_handle,
                    "SELECT count(*) FROM " TABLE_PLANNER,
                    (void *)GetTableCount, &num_of_elements,
                    &sqlite_message);
            if (sqlite_message)
            {
                sqlite3_free(sqlite_message);
                sqlite_message = NULL;
            }

            DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);
        }
    }

    PVR_LOG_INFO1(("\nPrintPPVRDB : COUNT in PLANNER_DB status[%d], num_of_elements[%lu]\n",
        sqlite_status, num_of_elements));
}
#endif /* ENABLE_PPVR_DEBUG */

static SYSTEM_STATUS DeleteDbContent(_in_ DP_CONTENT_REQUEST *req)
{
    UBYTE           *sql_query                      = NULL;
    SYSTEM_STATUS   sstatus                         = DP_API_STATUS_OK;
    int             sql_status                      = SQLITE_ERROR;
    sqlite3         *db_handle                      = NULL;
    UBYTE           *err                            = 0;
    ULONG           query_length                    = 0;
    ULONG           cnt                             = 0;
    ULONG           session_cnt                     = 0;
    ULONG           max_loop_cnt                    = 500;
    BOOLEAN         do_session_loop                 = FALSE;
    BOOLEAN         db_access                       = FALSE;
    ULONG           prop_index                      = DBP_ILLEGAL_LONG_VALUE;
    DVR_SYSTEM_MODE mode                            = DVR_SYSTEM_MODE_NONE;

    PVR_DECLARE_FUNCTION("DeleteDbContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (NULL == req)
        {
            sstatus = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_FATAL(("No Programs"));
            break;
        }

        /* worst case 4k allocation */
        sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE_6K);
        if (NULL == sql_query)
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        mode = DBP_GetCurrentSystemMode();
        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(req->db_type, DBC_DB_ACCESS_TYPE_DELETE))
        {
            sstatus = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("Delete DB Lock failed"));
            break;
        }

        db_access = TRUE;

        do
        {
            /* Very rarely number of Prog IDs are going beyond 500 which couldn't
                fit in the given buffer, if prog IDs are larger. Thus looping
                this logic if num of prog IDs are more than 500 */
            memset(sql_query, 0x00, PVR_QUERY_SIZE_6K);
            do_session_loop = FALSE;
            query_length = 0;
            /* Form query */
            query_length += sprintf((char *)sql_query, SQL_DELETE SQL_FROM " %s " SQL_WHERE, DP_DB_GetTableName(req->db_type));

            if (req->filter_str)
            {
                query_length += sprintf((char *)(sql_query + query_length), "%s", req->filter_str);     /* User defined */
            }
            else if (req->filter_content.num_of_properties)
            {

                sstatus = DP_DB_GetPrimaryPropIDFromTableType(req->db_type,DBP_PROG_ID_PLANNER_OFFSET,&prop_index);
                if(DP_API_STATUS_OK != sstatus)
                {
                    PVR_LOG_FATAL(("Invalid parameters for DP_DB_GetPrimaryPropIDFromTableType()"));
                    break;
                }
                /*
                 * For primary key, unique handling is done to avoid forming large query
                 * Most commonly used program ID
                 */
                if (prop_index == req->filter_content.content_property[cnt].pvr_property_id)
                {
                    /* Form query */
                    query_length += sprintf((char *)(sql_query + query_length), " %s IN (", DP_DB_GetPropertyName(
                                            req->db_type, (ULONG)req->filter_content.content_property[cnt].pvr_property_id));

                    for (cnt = session_cnt * max_loop_cnt;
                        (cnt < req->filter_content.num_of_properties &&
                        (cnt - (session_cnt * max_loop_cnt) < max_loop_cnt));
                        cnt++)
                    {
                        query_length += sprintf((char *)(sql_query + query_length), "%s%ld", ((0 != (cnt != (session_cnt * max_loop_cnt))) ? "," : ""),
                                            req->filter_content.content_property[cnt].property_value.integer_value);
                    }

                    query_length += sprintf((char *)(sql_query + query_length), ")");
                    session_cnt++;
                    if (cnt < req->filter_content.num_of_properties)
                    {
                        do_session_loop = TRUE;
                    }
                }
                else
                {
                    /* Default format is OR */
                    query_length += PVRQUERY_FormatContentQuery(req->db_type, &req->filter_content, sql_query + query_length, (UBYTE *)SQL_EQUALS,
                                    (UBYTE *)SQL_OR, FORMAT_CONTENT_TYPE_WHERE);
                }
            }
            else
            {
                DPUTIL_RemoveLastStr((char *)sql_query, SQL_WHERE);     /* Delete All */
            }

            for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
            {
                if ((PVRDB_INDEX_BACKUP == cnt) && (DVR_SYSTEM_MODE_LIVE == mode))
                {
                    PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                    break;
                }

                db_handle = DP_DB_GetDBHandle(req->db_type, mode, cnt);
                if (NULL == db_handle)
                {
                    sstatus = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    PVR_LOG_FATAL(("DB file handle is unavailable"));
                    break;
                }

                sql_status = sqlite3_exec(db_handle, (char *)sql_query, (void *)NULL, NULL, (char **)&err);
                sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

                PVR_LOG_INFO1(("sqlite3_exec: sql_status[%d] status[%u]"
                        "sql_query[%s] Err[%s]", sql_status, sstatus, sql_query, ((err)?err:"NULL") ));
                if (err != NULL)
                {
                    sqlite3_free(err);
                }
            }

            sstatus |= SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
        } while (TRUE == do_session_loop);
    } while (FALSE);

    if (TRUE == db_access)
    {
        DP_DB_ReleaseDBAccess(req->db_type, DBC_DB_ACCESS_TYPE_DELETE);
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/* Delete the content in Local XTV/Psclite and DO NOT NOTIFY CLIENTS */
static SYSTEM_STATUS DeleteLocalCatalogItem(_in_out_ DP_DEL_CONTENT *program_content)
{
    DP_DELETE_CONTENT_REQ_PARAM del_req_param = INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM;
    DBP_CONTENT_ELEMENT         dbp_filter_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY        dbp_filter_prop[NUM_OF_UPDATE_PROPERTIES]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    SYSTEM_STATUS               sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DeleteLocalCatalogItem");
    PVR_LOG_FN_ENTRY();

    if(program_content->db_type == PVRDB_DB_TYPE_PLANNER)
    {
        dbp_filter_element.content_property = &dbp_filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(dbp_filter_element.content_property,
                                    EMD_PLANNER_PROP_PROGRAMID,
                                    program_content->content.prog_id,
                                    dbp_filter_element.num_of_properties);
        del_req_param.db_type = PVRDB_DB_TYPE_PLANNER;
        del_req_param.dp_content_element = &dbp_filter_element;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if(program_content->db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        dbp_filter_element.content_property = &dbp_filter_prop[0];
        if(program_content->content.transcode_id != DBP_INVALID_TRANS_ID)
        {
            DBP_UPDATE_INT_CONTENT_PROP(dbp_filter_element.content_property,
                                        EMD_TRANSCODE_PROP_TRANSCODEID,
                                        program_content->content.transcode_id,
                                        dbp_filter_element.num_of_properties);
        }
        del_req_param.db_type = PVRDB_DB_TYPE_TRANSCODE;
        del_req_param.dp_content_element = &dbp_filter_element;
    }
#endif
    /* Status is not checked since XTV flow use same path to del */
    sstatus = program_content->sstatus = PVR_WRAP_CTLG_DeleteEvent(&del_req_param,
                                        (CATALOG_SOURCE_NVRAM | CATALOG_SOURCE_CATALOG));

    PVR_LOG_INFO1(("prog_id[%u] status[%d] ",
        program_content->content.prog_id,
        program_content->sstatus));

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_DeleteContentEx(_in_ DBP_CONTENT_REQUEST *req)
{
    DBP_NOTIFY_PL pl = {0};
    ULONG sources = CATALOG_SOURCE_PLANNER; /* Default is planner */
    DP_DELETE_CONTENT_REQ_PARAM del_req_param = INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM;
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    XUSHORT count;

    PVR_DECLARE_FUNCTION("DBP_DeleteContentEx");
    PVR_LOG_FN_ENTRY();
    if (req->source)
    {
        sources = req->source;
    }

    /* Notifying before deleting group events */
    pl.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
    pl.result.unsigned_val = FALSE;
    pl.db_type = req->db_type;
    for(count =0; count < req->filter_content.num_of_properties; count++)
    {
        pl.identifier = req->filter_content.content_property[count].property_value.integer_value;
        /* Notify before deletion */
        PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
    }

    /* Delete NVRAM since it refers slot index from db */
    if ((CATALOG_SOURCE_NVRAM | CATALOG_SOURCE_CATALOG) & sources)
    {
         /* zapper profile */
        del_req_param.db_type = req->db_type;
        del_req_param.dp_content_element = &req->filter_content;
        sstatus = PVR_WRAP_CTLG_DeleteEvent(&del_req_param, sources);
        PVR_LOG_INFO1(("PVR_WRAP_CTLG_DeleteEvent sstatus[%d]", sstatus));
    }

    if ((CATALOG_SOURCE_PLANNER & sources) && SYSTEM_STATUS_IS_OK(sstatus))
    {
        sstatus = DeleteDbContent(req);
        PVR_LOG_INFO1(("DeleteDbContent sstatus[0x%x]", sstatus));
    }

    if (SYSTEM_STATUS_IS_OK(sstatus))
    {
        pl.result.unsigned_val = TRUE;
        for(count = 0; count < req->filter_content.num_of_properties;count++)
        {
            /* Notify after deletion */
            pl.identifier = req->filter_content.content_property[count].property_value.integer_value;
            PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
        }
    }

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/* This is to delete only from xcatalog. Because few deletions may be
    asynchronous and XCATALOG may ask corresponding component like MSP to free up
    from its dependencies and later continue with deletion.
   During that deletion part we are expecting XCATALOG to delete that item
    from planner as well. If we had called XCATALOG_CommitDeleteItemEx(), that
    will not delete it from planner later. Hence use this API where async
    deltion via XCATALOG is expected */
static SYSTEM_STATUS CatalogCommitDeleteItem(void *p_data)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    ULONG           prog_id = (ULONG)p_data;
    PVR_DECLARE_FUNCTION("CatalogCommitDeleteItem");

    PVR_LOG_FN_ENTRY();

    sstatus = PVR_WRAP_CTLG_DeleteItem(prog_id);

    PVR_LOG_INFO1(("prog_id[%u] status[%d]", prog_id, sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

/*
 * WARNING!!! CAUTION!!!
 * Usage of this API is very much restricted! Use the following rules strictly!
 * 1. Any interface should you need in data_provider planner/signup which doesn't
 *      have any role to play in data_provider at all, rather it is acting like a
 *      simple by-pass to some other component. Then this is the place to implement
 *      that action (get/set/combined). This will avoid piling up of interfaces in
 *      data_provider for simple by-passes.
 * 2. This function shall only contain a switch case which is calling functions,
 *      so strictly no code under case except for calling a function and break;
 * 3. No type-casting of p_data is necessary in this function, rather pass as it
 *      is to the called function and let that function type-cast to appropriate
 *      data structures.
 * 4. It is good that each of the called function return SYSTEM_STATUS.
 */
SYSTEM_STATUS DBP_MiscAction(DBP_MISC_ACTION action, void *p_data)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    PVR_DECLARE_FUNCTION("DBP_MiscAction");

    PVR_LOG_FN_ENTRY();

    switch (action)
    {
        case DBP_MISC_ACTION_XCATALOG_DELETE_ITEM:
            sstatus = CatalogCommitDeleteItem(p_data);
            break;

        /* TODO : Move the implementation of dynamic properties and real-duration
            queries and all to this place */
        default:
            sstatus = DP_API_STATUS_NOT_OK;
            break;
    }

    PVR_LOG_INFO1(("action[%d] p_data[%p] status[%d]", action, p_data, sstatus));
    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
/* To remove the language prefix from DVB string before applying search/sort */
static void stripEncodingPrefix(sqlite3_context *context, int argc, sqlite3_value **argv)
{
    char *string_val = NULL;
    USHORT buffer_len = (MAX_DB_STRING_LENGTH - 2);

    if (argc != 1)
       return;

    memset(&stripped_encoded_chars_in_search_str, 0, MAX_DB_STRING_LENGTH);
    string_val = sqlite3_value_text(argv[0]);

    if ((NULL != string_val) && ('\0' != string_val[0]))
    {
        DPUTIL_RemoveDvbCharacter(string_val, stripped_encoded_chars_in_search_str, &buffer_len);
        /* Exposing result as a string to SQL query if 'removeDvbPref' used */
        sqlite3_result_text(context, stripped_encoded_chars_in_search_str, -1, SQLITE_TRANSIENT);
    }
    else
    {
        (void)sqlite3_result_null(context);
    }

    return;
}
#endif

SYSTEM_STATUS DBP_UpdateSeriesEpisodeItem(uint32_t series_id)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *prepare_statement = NULL;
    ULONG           sql_status  = SQLITE_ERROR;
    USHORT           cnt = 0;
    BOOLEAN         db_access = FALSE;
    DVR_SYSTEM_MODE mode = DBP_GetCurrentSystemMode();

    PVR_DECLARE_FUNCTION("DBP_UpdateSeriesEpisodeItem");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(0 == series_id)
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_ERROR(("series_id is zero"));
            break;
        }

        if(DP_API_STATUS_OK != DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_PLANNER, DBC_DB_ACCESS_TYPE_UPDATE))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_ERROR(("acquire planner Lock failed"));
            break;
        }

        PVR_LOG_INFO1(("update series episode called for series_id:%u", series_id));

        db_access = TRUE;

        for(cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if((PVRDB_INDEX_BACKUP == cnt) && (DVR_SYSTEM_MODE_LIVE == mode))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            prepare_statement = NULL;
            status = PVRPREPAREDQUERY_GetSeriesPrepareStmt(PVRDB_DB_TYPE_PLANNER, mode, cnt, &prepare_statement);

            if(NULL == prepare_statement)
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                PVR_LOG_ERROR(("prepare_statement is NULL"));
                break;
            }

            /* bind should start from index 1 */
            sqlite3_bind_int(prepare_statement, 1, DBP_BOOKING_STATUS_STARTING);
            sqlite3_bind_int(prepare_statement, 2, DBP_BOOKING_STATUS_ENDED);
            sqlite3_bind_int(prepare_statement, 3, series_id);

            sql_status = sqlite3_step(prepare_statement);
            if(sql_status != SQLITE_DONE)
            {
                status = DP_API_STATUS_NOT_OK;
                PVR_LOG_WARN(("Update Series episode is FAILED !!!! sql_status:%u db index:%u", sql_status, cnt));
            }
            else
            {
                PVR_LOG_INFO1(("Update Series episode is SUCCESS"));
                status = DP_API_STATUS_OK;
            }

            DP_SQLITE3_RESET(prepare_statement);
            DP_SQLITE3_CLEAR_BINDINGS(prepare_statement);
        }
    } while(FALSE);

    if(TRUE == db_access)
    {
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_PLANNER, DBC_DB_ACCESS_TYPE_UPDATE);
    }

    PVR_LOG_FN_EXIT(status);

    return status;
}

