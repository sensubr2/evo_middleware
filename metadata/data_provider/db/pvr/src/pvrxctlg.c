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
*  Project Name        :  DBP
*  Task/Module Name    :  Utility Module for X37 catalog access
*  File Name           :  pvr_xctlg.c
*  Author              :
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Utitlity for x37 access        *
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
#include "xsignup.h"

/* API includes */
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "xinfo.h"
#include "xtvfsapi.h"
#include "xi64api.h"
#include "ctlg.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apitype.h"
#include "sqlite3.h"
#include "locator.h"
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
#include "tdate.h"
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"

#include "locator.h"
#include "pseudo_tv_core.h"
#include "lpsapi_corestubs.h"

/* Internal Includes */
#include "dp_db_planner.h"
#include "dp_internal.h"
#include "dp_api.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"

#include "pvr_log.h"
#include "pvr_db.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "signup_util.h"
#include "dp_mdm.h"
#include "content_util.h"
#include "pvr_util.h"
#include "pvr_prepared_query.h"
#include "dp_db_util.h"

/* XTV Catalog name's */
#define XTV_CATALOG_GENERAL_NAME                "DP_GENERAL"
#define XTV_CATALOG_TRANS_NAME                  "DP_TRANS"
#define XTV_FILE_STREAM_STR_EXTENSION_STRING    "\\stream.str"
#define MAX_XTVFS_FILE_NAME_SIZE                (256)

#define FILTER_PARAMS_TO_TEMP_RECORDS           (2)

typedef struct _import_info_
{
    sqlite3_stmt    *sql_stmt;
    XCATHANDLE      cat_handle;
    ULONG           num_catalog_items;
    DBP_DB_TYPE     db_type;
} IMPORT_INFO;

typedef struct _prog_data_
{
    ULONG               prog_index;
    XPROGRAM_ID         prog_id;
    ULONG               prop;
    ULONG               col_index;
    UBYTE               *str_val;
    ULONG               max_str_val_length;
    DBP_DB_TYPE         db_type;
} PROG_DATA;

typedef union _prop_val_
{
    DVB_EVENT_REF   evt_ref;
    DBP_XI64        dbp_xi64;
    ULONG           int_val;
    BOOLEAN         bool_val;
    USHORT          short_val;
    UBYTE           byte_val;
} PROP_VAL;

static ULONG PrepareImportSqlQuery(UBYTE *sql_query, DBP_DB_TYPE db_type);
static sqlite3_stmt* PrepareImportStmt(DBP_DB_TYPE db_type);
static SYSTEM_STATUS ImportGetPropFromCatalog(PROG_DATA *prog_data,
                        PROP_VAL *prop_val, DBP_CONTENT_RESULT_PROPERTY *res_prop);
static SYSTEM_STATUS ImportMakeBindProp(PROG_DATA *prog_data,
                        DBP_CONTENT_RES_PROP_VALUE *res_prop_value, DBP_CONTENT_PROPERTY *content_property);
static SYSTEM_STATUS ImportProperty(IMPORT_INFO *import_info, PROG_DATA *prog_data);
static SYSTEM_STATUS ImportProperties(IMPORT_INFO *import_info, PROG_DATA *prog_data);
static SYSTEM_STATUS ImportProgram(IMPORT_INFO *import_info, PROG_DATA *prog_data);
static SYSTEM_STATUS ImportPrograms(IMPORT_INFO *import_info);
static SYSTEM_STATUS HandleBlobPropertiesForImport(PROG_DATA *prog_data,
    DBP_CONTENT_RES_PROP_VALUE *res_prop_value);

static SYSTEM_STATUS GetXTVTransProperty(ULONG program_id,
                            DBP_CONTENT_RESULT_PROPERTY *property);

/* XTV catalog handler for retrieve the items from General XTV Scheduler view */
static XCATHANDLE f_xtv_general_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items from XTV Trans Db Scheduler view */
static XCATHANDLE f_xtv_trans_cat_handle = XCATHANDLE_ILLEGAL;

extern PVR_SESSION_INFO g_pvr_session_info[PVR_MAX_SESSIONS];

static XCATHANDLE GetXTVGeneralCatalogHandle(void);

static XCATHANDLE GetXTVTransCatalogHandle(void);

static XSTATUS LockXTVCatalog(_in_ XCATHANDLE catlog_handle);

static XSTATUS UnLockXTVCatalog(_in_ XCATHANDLE catlog_handle);

static XSTATUS UpdateXTVProperty(_in_ DBP_DB_TYPE db_type,
                                 _in_ XCATHANDLE catalog_handle,
                                 _in_ XPROGHANDLE program_handle,
                                 _in_ DBP_CONTENT_PROPERTY *property);

static XSTATUS GetXTVProperty(_in_ XCATHANDLE catalog_handle,
                              _in_ XPROGHANDLE program_handle,
                              _in_out_ DBP_CONTENT_RESULT_PROPERTY *property);

static XPROGHANDLE GetProgramHandle(_in_ XCATHANDLE catalog_handle,
                                    _in_ DBP_CONTENT_ELEMENT *filter_content_element);

#ifdef ENABLE_SYNC_AND_GO
static XSTATUS GetProgramHandlesForTranscode(_in_ XCATHANDLE catalog_handle,
                                                        _in_ DBP_CONTENT_ELEMENT *content_element,
                                                        _out_ XULONG *num_items_found,
                                                        _out_ XPROGHANDLE *pProg_handle);

static SYSTEM_STATUS OpenTransCatalog(void);

static SYSTEM_STATUS CloseTransCatalog(void);
#endif

static XSTATUS OpenXTVCatalog(_in_out_ XCATHANDLE *catalog_handle,
    _in_ XCLIENT_ID catalog_client_id, _in_ XUCHAR *catalog_name,
    _in_ XFILTER_FUNC_TYPE catalog_filter, _in_ XSORT_FUNC_TYPE catalog_sort);

static SYSTEM_STATUS OpenGeneralCatalog(void);

static XSTATUS CloseXTVCatalog(_in_out_ XCATHANDLE *catalog_handle);

static SYSTEM_STATUS CloseGeneralCatalog(void);

static BOOLEAN IsFeatureSpecificXTVProperty(EMD_PLANNER_PROP prop);

static XSTATUS GetPVRLowLevelProperty(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_out_ DBP_CONTENT_RESULT_PROPERTY *property);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static XSTATUS ProcessSeriesTranscodeDeleteRequest(
                                       _in_ DP_CONTENT_ELEMENT *dp_content_element);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

static SYSTEM_STATUS SetPropsWithXDB(DBP_DB_TYPE db_type, ULONG prog_id,
                                     DBP_CONTENT_ELEMENT *res_data);

static SYSTEM_STATUS SetPropertiestoXCatalog(PROG_DATA *prog_data,
                                             DBP_CONTENT_RESULT_PROPERTY *res_prop);

/***************************************/
/* external function definitions-start */
/***************************************/
SYSTEM_STATUS PVRXCTLG_OpenXTVCatalogs(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;

    /* As of now only general catalog is opened and that handle is stored in DP */
    sys_status = OpenGeneralCatalog();
#ifdef ENABLE_SYNC_AND_GO
    if(sys_status == DP_API_STATUS_OK)
    {
        sys_status = OpenTransCatalog();
    }
#endif

    return sys_status;
}

SYSTEM_STATUS PVRXCTLG_CloseXTVCatalogs(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;

    /* As of now only general catalog is opened and closed */
    sys_status = CloseGeneralCatalog();
#ifdef ENABLE_SYNC_AND_GO
    sys_status |= CloseTransCatalog();
#endif

    return sys_status;
}

SYSTEM_STATUS PVRXCTLG_AddEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                         _in_ ULONG num_of_program_ids,
                                         _in_ ULONG *program_id,
                                         _in_ ULONG sources)
{
    DBP_CONTENT_ELEMENT filter_content_element = {0};
    DBP_CONTENT_PROPERTY filter_property = {0};
    XSTATUS         xstatus             = XSTATUS_ERROR;
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    ULONG           count = 0;
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT      xtv_event_locator   = {0};
    DVB_EVENT_REF       *event_ref          = NULL;
    XLONG               *integer_value      = NULL;
    XTIME               xtv_event_start_time= {0};
    XDURATION           *xtv_event_duration = NULL;
    XBOOKING_STRATEGY   xbooking_type = F_XBOOKING_STRATEGY_NONE;

    PVR_DECLARE_FUNCTION("PVRXCTLG_AddEventToCatalog");

    do
    {
        if (!(sources & CATALOG_SOURCE_CATALOG))
        {
            PVR_LOG_ERROR(("PVRXCTLG_AddEventToCatalog invoked for invalid source 0x%x", sources));
            break;
        }

        catalog_handle = GetXTVGeneralCatalogHandle();

        xstatus = LockXTVCatalog(catalog_handle);
        if (xstatus != XSTATUS_OK)
        {
            PVR_LOG_FATAL(("PVRXCTLG_AddEventToCatalog : Lock Failed[0x%x]", xstatus));
            break;
        }

        /* Fill Filter properties */
        filter_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        filter_content_element.content_property = &filter_property;
        filter_content_element.num_of_properties = 1;

        for (count = 0; count < num_of_program_ids; count++)
        {
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_STRATEGY_REMIND,
                        (void **)&integer_value);
            if (( DP_API_STATUS_OK == sstatus ) && ( integer_value != NULL ) && ( *integer_value == TRUE ))
            {
                xbooking_type = F_XBOOKING_STRATEGY_REMIND;
                PVR_LOG_INFO1(("PVRXCTLG_AddEventToCatalog : update required is for remind booking xbooking_type[0x%x]", xbooking_type));
            }
            else
            {
                sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_STRATEGY_RECORD,
                            (void **)&integer_value);
                if (( DP_API_STATUS_OK == sstatus ) && ( integer_value != NULL ) && ( *integer_value == TRUE ))
                {
                    xbooking_type = F_XBOOKING_STRATEGY_RECORD;
                    PVR_LOG_INFO1(("PVRXCTLG_AddEventToCatalog : update required is for record booking xbooking_type[0x%x]", xbooking_type));
                }
            }

            if (F_XBOOKING_STRATEGY_NONE != xbooking_type)
            {
                sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_EVENT_START_TIME,
                            (void **)&integer_value);
                sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_DURATION,
                            (void **)&xtv_event_duration);
                sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_EVENT_REF,
                            (void **)&event_ref);

                if ((DP_API_STATUS_OK != sstatus) ||
                    (NULL == event_ref) ||
                    (NULL == xtv_event_duration) ||
                    (NULL == integer_value))
                {
                    xstatus = XSTATUS_ERROR;
                    break;
                }

                xtv_event_start_time.time = *integer_value;

                APIXLocatorEventMake(XTRUE, event_ref, &xtv_event_locator);

                PVR_LOG_INFO1(("PVRXCTLG_AddEventToCatalog : catalog_handle[0x%x] status[%d], duration[0x%x], time[0x%x]",
                    catalog_handle, xstatus, *xtv_event_duration, xtv_event_start_time.time));

                if (PVRQUERY_IsUpdateRequested(&update_content[count], EMD_PLANNER_PROP_IS_MANUAL_RECORD))
                {
                    xstatus = XCATALOG_AddManualItemEx(catalog_handle,program_id[count],
                                                          &program_handle,
                                                          &xtv_event_locator,
                                                          &xtv_event_start_time,
                                                          *xtv_event_duration,
                                                          xbooking_type, E_XRECORD_MAN_FREQUENCY_ONCE);
                }
                else
                {
                    xstatus = XCATALOG_AddItemEx(catalog_handle, program_id[count],
                                                    &program_handle,
                                                    &xtv_event_locator,
                                                    &xtv_event_start_time,
                                                    *xtv_event_duration,
                                                    xbooking_type);
                }

                PVR_LOG_INFO1(("After PVRXCTLG_AddEventToCatalog : xstatus[0x%x] prog_id[0x%x]",
                    xstatus, program_id[count]));

                if (XSTATUS_OK == xstatus)
                {
                    filter_property.property_value.integer_value = program_id[count];
                    PVRXCTLG_HandleXTVPropertyUpdate(PVRDB_DB_TYPE_PLANNER, &filter_content_element, &update_content[count]);
                }
            }
        }

        UnLockXTVCatalog(catalog_handle);
    } while(XFALSE);

    PVR_LOG_INFO1(("PVRXCTLG_AddEventToCatalog : status[0x%x]", xstatus));

    return DP_DB_MapXStatusToSystemStatus(xstatus);
}

SYSTEM_STATUS PVRXCTLG_AddRBEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                           _in_ ULONG num_of_program_ids,
                                           _in_ ULONG *program_id)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    XCATHANDLE    xcat_hndl = XCATHANDLE_ILLEGAL;
    XSTATUS       xstatus = XSTATUS_ERROR;
    XPROGHANDLE   prog_hndl = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE   new_prog_hndl = XPROGHANDLE_ILLEGAL;
    ULONG         content_count = 0;

    PVR_DECLARE_FUNCTION("PVRXCTLG_AddRBEventToCatalog");

    xcat_hndl = GetXTVGeneralCatalogHandle();
    xstatus = LockXTVCatalog(xcat_hndl);

    if(xstatus == XSTATUS_OK)
    {
        for (content_count = 0; content_count < num_of_program_ids; content_count++)
        {
            prog_hndl = XPROGHANDLE_ILLEGAL;
            sys_status = DP_API_STATUS_NOT_OK;

            xstatus = XCATALOG_FindById(xcat_hndl, &prog_hndl,
                                        program_id[content_count]);

            if ((XSTATUS_OK != xstatus) || (XPROGHANDLE_ILLEGAL == prog_hndl))
            {
                PVR_LOG_FATAL(("PVRXCTLG_AddRBEventToCatalog : failed to Find program xstatus -0x%x", xstatus));
                break;
            }

            xstatus = XCATALOG_AddItemFromRB(xcat_hndl, prog_hndl, &new_prog_hndl);

            if (XSTATUS_OK != xstatus)
            {
                PVR_LOG_FATAL(("PVRXCTLG_AddRBEventToCatalog : failed to add RB item xstatus -0x%x", xstatus));
                break;
            }
            sys_status = DP_API_STATUS_OK;
        }

        (void)UnLockXTVCatalog(xcat_hndl);
    }

    PVR_LOG_INFO1(("PVRXCTLG_AddRBEventToCatalog : sys_status[0x%x]", sys_status));
    return sys_status;
}

/* PVR_WRAP_CTLG_DeleteItem intention is to delete only from xcatalog and other
    layers are not needed to take any action.
   This function will be only called for xcatalog item deletion */
SYSTEM_STATUS PVRXCTLG_DeleteItemFromCatalog(_in_ ULONG prog_id)
{
    XSTATUS     xstatus = XSTATUS_OK;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE  catalog_handle = XCATHANDLE_ILLEGAL;
    SYSTEM_STATUS  sys_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRXCTLG_DeleteItemFromCatalog");

    /* Need to replace this code once LPS's XTV related Initialize is moved to DataProvider */
    if(prog_id == DBP_INVALID_PROGRAM_ID)
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else if(prog_id < DBP_TRANSCODE_PROGRAM_ID_OFFSET)
    {
        catalog_handle = GetXTVGeneralCatalogHandle();
    }
#ifdef ENABLE_SYNC_AND_GO
    else
    {
        catalog_handle = GetXTVTransCatalogHandle();
    }
#endif

    if(xstatus == XSTATUS_OK);
    {
        xstatus = LockXTVCatalog(catalog_handle);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = XCATALOG_FindById(catalog_handle, &program_handle, prog_id);
            if (XPROGHANDLE_ILLEGAL != program_handle)
            {
                xstatus = XCATALOG_CommitDeleteItem(catalog_handle, program_handle);
            }

            UnLockXTVCatalog(catalog_handle);
        }
    }

    sys_status = DP_DB_MapXStatusToSystemStatus((ULONG)xstatus);
    PVR_LOG_INFO1(("PVRXCTLG_DeleteItemFromCatalog : xtatus[0x%x]", xstatus));
    return sys_status;
}

SYSTEM_STATUS PVRXCTLG_DeleteEventFromCatalog(_in_ DP_DELETE_CONTENT_REQ_PARAM *req_param,
                                              _in_ ULONG sources)
{
    XSTATUS         xstatus = XSTATUS_OK;
    XPROGHANDLE     program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE      catalog_handle = XCATHANDLE_ILLEGAL;
    XULONG          loop_index = 0;
#ifdef ENABLE_SYNC_AND_GO
    XULONG          num_prog_hndl = 0;
    XPROGHANDLE     transcode_handles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {XPROGHANDLE_ILLEGAL};
#endif
    SYSTEM_STATUS  sys_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRXCTLG_DeleteEventFromCatalog");

    if (sources & CATALOG_SOURCE_CATALOG)
    {
        if(req_param->db_type == PVRDB_DB_TYPE_PLANNER)
        {
            /* Need to replace this code once LPS's XTV related Initialize is moved to DataProvider */
            catalog_handle = GetXTVGeneralCatalogHandle();
            xstatus = LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
                for (loop_index = 0; loop_index < req_param->dp_content_element->num_of_properties; loop_index++)
                {
                    program_handle = XPROGHANDLE_ILLEGAL;
                    xstatus = XCATALOG_FindById(catalog_handle,
                        &program_handle,
                        (XPROGRAM_ID)req_param->dp_content_element->content_property[loop_index].property_value.integer_value);
                    if ((XSTATUS_OK == xstatus) && (XPROGHANDLE_ILLEGAL != program_handle))
                    {
                        xstatus = XCATALOG_CommitDeleteItemEx(catalog_handle, program_handle);
                    }
                }

                UnLockXTVCatalog(catalog_handle);
            }
        }
#ifdef ENABLE_SYNC_AND_GO
        else if(req_param->db_type == PVRDB_DB_TYPE_TRANSCODE)
        {
            catalog_handle = GetXTVTransCatalogHandle();
            xstatus = LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = GetProgramHandlesForTranscode(catalog_handle,
                                                        (DBP_CONTENT_ELEMENT *)req_param->dp_content_element,
                                                        &num_prog_hndl,
                                                        transcode_handles);
                if(xstatus == XSTATUS_OK)
                {
                    if(num_prog_hndl > 0)
                    {
                        for(loop_index = 0; loop_index < num_prog_hndl; loop_index++)
                        {
                            xstatus |= XCATALOG_CommitDeleteItemEx(catalog_handle, transcode_handles[loop_index]);
                        }
                    }
                }
                UnLockXTVCatalog(catalog_handle);
            }
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if(req_param->db_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
        {
            xstatus = ProcessSeriesTranscodeDeleteRequest(req_param->dp_content_element);
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif
    }

    sys_status = DP_DB_MapXStatusToSystemStatus((ULONG)xstatus);
    PVR_LOG_INFO1(("PVRXCTLG_DeleteEventFromCatalog : xstatus[0x%x] sys_status[0x%x] ", xstatus, sys_status));
    return sys_status;
}

SYSTEM_STATUS PVRXCTLG_AddIPEventToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG program_id)
{
#ifdef FEATURE_IP_PDL
    DBP_CONTENT_ELEMENT filter_content_element = {0};
    DBP_CONTENT_PROPERTY filter_property = {0};
    XSTATUS         xstatus             = XSTATUS_ERROR;
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL;

    IP_EVENT_LOC        ip_locator = {0};
    XLOCATOR_IP_PROGRAM ip_program_locator  = {0};
    XIP_PROGRAM_BOOKING_PARAMS  booking_params      = {0};
    ULONG   *catalogue_id = NULL;
    ULONG   *ip_programme_id = NULL;
    ULONG   *group_programme_id = NULL;
    PVR_DECLARE_FUNCTION("PVRXCTLG_AddIPEventToCatalog");

    PVR_LOG_INFO1(("PVRXCTLG_AddIPEventToCatalog program_id[%d]\n",program_id));
    catalog_handle = GetXTVGeneralCatalogHandle();
    do
    {
        /* Fill Filter properties */
        filter_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        filter_content_element.content_property = &filter_property;
        filter_content_element.num_of_properties = 1;

        sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,update_content, EMD_PLANNER_PROP_CATALOGUE_ID, (void **)&catalogue_id);
        sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,update_content, EMD_PLANNER_PROP_IP_PROGRAM_ID, (void **)&ip_programme_id);
        sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,update_content, EMD_PLANNER_PROP_GROUP_PROGRAMME_ID,
                    (void **)&group_programme_id);

        if (DP_API_STATUS_OK == sstatus)
        {
            ip_locator.catalogue_id         = *catalogue_id;
            ip_locator.programme_id         = *ip_programme_id;
            ip_locator.group_programme_id   = *group_programme_id;
            xstatus = APIXLocatorIPEventMake(ip_locator, &ip_program_locator);
        }
        else
        {
            PVR_LOG_FATAL(("PVRXCTLG_AddIPEventToCatalog : wrong param for booking ip event. Failed[0x%x]", sstatus));
            break;
        }

        booking_params.version = E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_VERSION1;
        booking_params.strategy = (XBOOKING_STRATEGY) F_XBOOKING_STRATEGY_CIMP;
        xstatus = LockXTVCatalog(catalog_handle);

        if (xstatus != XSTATUS_OK)
        {
            PVR_LOG_FATAL(("PVRXCTLG_AddIPEventToCatalog : Lock Failed[0x%x]", xstatus));
            break;
        }
        xstatus = XCATALOG_AddIpProgramItemEx (catalog_handle,
                                                program_id,
                                               &program_handle,
                                               &ip_program_locator,
                                               &booking_params);
        UnLockXTVCatalog(catalog_handle);
        if (XSTATUS_OK == xstatus)
        {
            filter_property.property_value.integer_value = program_id;
            PVRXCTLG_HandleXTVPropertyUpdate(PVRDB_DB_TYPE_PLANNER, &filter_content_element, update_content);
        }
    } while(XFALSE);

    PVR_LOG_INFO1(("PVRXCTLG_AddIPEventToCatalog : status[0x%x]", xstatus));
    return DP_DB_MapXStatusToSystemStatus(xstatus);
#else
    return DP_API_STATUS_NOT_SUPPORTED;
#endif
}

#ifdef ENABLE_SYNC_AND_GO
/* open a catalog view for Trans Db */
static SYSTEM_STATUS OpenTransCatalog(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID xtv_client_id = XCLIENT_ILLEGAL_ID;

    xtv_client_id = PVRXTVUTIL_GetXTVClientID();
    if(XCLIENT_ILLEGAL_ID != xtv_client_id)
    {
        xstatus = OpenXTVCatalog(&f_xtv_trans_cat_handle, xtv_client_id,
                    (XUCHAR *)XTV_CATALOG_TRANS_NAME, E_XFILTER_TRANSCODE, E_XSORT_TIME);
    }

    if (XSTATUS_OK == xstatus)
    {
        sys_status = DP_API_STATUS_OK;
    }

    return sys_status;
}

/* Close the filtered trans catalog view */
static SYSTEM_STATUS CloseTransCatalog(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_xtv_trans_cat_handle);

    if (XSTATUS_OK == xstatus)
    {
        sys_status = DP_API_STATUS_OK;
    }

    return sys_status;
}

static SYSTEM_STATUS GetXTVTransProperty(ULONG program_id,
                            DBP_CONTENT_RESULT_PROPERTY *property)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;

    PVR_DECLARE_FUNCTION("GetXTVTransProperty");
    if (property != NULL)
    {
        catalog_handle = GetXTVTransCatalogHandle();

        xstatus = LockXTVCatalog(catalog_handle);
        PVR_LOG_INFO1(("GetXTVTransProperty:LockXTVCatalog() status[0x%x]", xstatus));

        if (xstatus == XSTATUS_OK)
        {
            xstatus = XCATALOG_FindById(catalog_handle, &program_handle, program_id);
            xstatus = GetXTVProperty(catalog_handle, program_handle, property);
            PVR_LOG_INFO1(("GetXTVTransProperty: xstatus[0x%x]", xstatus));
            UnLockXTVCatalog(catalog_handle);
        }
    }
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

BOOLEAN PVRXCTLG_IsEventAvailableInTransDB(_in_ ULONG prog_id)
{
    XPROGHANDLE     prog_handle     = XPROGHANDLE_ILLEGAL;
    BOOLEAN         is_avail        = FALSE;
    XSTATUS         xstatus         = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("PVRXCTLG_IsEventAvailableInTransDB");

    if (XSTATUS_OK == (xstatus = LockXTVCatalog(GetXTVTransCatalogHandle())))
    {
        if ((XSTATUS_OK == (xstatus = XCATALOG_FindById(GetXTVTransCatalogHandle(),
            &prog_handle, (XPROGRAM_ID) prog_id))) &&
            (XPROGHANDLE_ILLEGAL != prog_handle))
        {
            is_avail = TRUE;
        }

        UnLockXTVCatalog(GetXTVTransCatalogHandle());
    }

    return is_avail;
}

SYSTEM_STATUS PVRXCTLG_AddTranscodeToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG src_prog_id,
                    _in_out_ ULONG *trans_prog_id)
{
    XSTATUS xstatus                             = XSTATUS_ERROR;
    SYSTEM_STATUS sstatus                       = DP_API_STATUS_NOT_OK;
    XCATHANDLE catalog_handle                   = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle                  = XPROGHANDLE_ILLEGAL;
    ULONG *transcode_profile_id                 = NULL;
    UBYTE *audio_lang                           = NULL;
    UBYTE *subt_lang                            = NULL;
    XCATALOG_TRANSCODE_EVENT_PROPERTIES trans_event_prop  = {0};
    DBP_CONTENT_RESULT_PROPERTY property        = {0};
    DBP_CONTENT_RES_PROP_VALUE content_res_props= {0};

    PVR_DECLARE_FUNCTION("PVRXCTLG_AddTranscodeToCatalog");

    PVR_LOG_INFO1(("PVRXCTLG_AddTranscodeToCatalog program_id[%lu]\n",src_prog_id));
    catalog_handle = GetXTVGeneralCatalogHandle();
    do
    {
        if (DP_API_STATUS_OK != (sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, update_content,
                                            EMD_TRANSCODE_PROP_TRANSCODE_PROFILE,
                                            (void **)&transcode_profile_id)))
        {
            PVR_LOG_FATAL(("PVRQUERY_GetContentPropValue: Failed[0x%x] for EMD_TRANSCODE_PROP_TRANSCODE_PROFILE", sstatus));
            break;
        }

        xstatus = LockXTVCatalog(catalog_handle);

        if (xstatus != XSTATUS_OK)
        {
            PVR_LOG_FATAL(("PVRXCTLG_AddTranscodeToCatalog : Lock Failed[0x%x]", xstatus));
            break;
        }

        /* Option data */
        PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE,update_content,
            EMD_TRANSCODE_PROP_AUDIO_LANGUAGE, (void **)&(audio_lang));
        PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE,update_content,
            EMD_TRANSCODE_PROP_SUBTITLE_LANGUAGE, (void **)&(subt_lang));

        trans_event_prop.source_progid= src_prog_id;
        trans_event_prop.trans_progid = *trans_prog_id;
        trans_event_prop.transcode_props.transcode_profile_id = *transcode_profile_id;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s((void *)trans_event_prop.transcode_props.audio, MAX_LANG_NAME_LENGTH,
            (const void *)audio_lang, MAX_LANG_NAME_LENGTH);
        memcpy_s((void *)trans_event_prop.transcode_props.subtitle,MAX_LANG_NAME_LENGTH,
            (const void *)subt_lang, MAX_LANG_NAME_LENGTH);
#else
        memcpy((void *)trans_event_prop.transcode_props.audio,
            (const void *)audio_lang, MAX_LANG_NAME_LENGTH);
        memcpy((void *)trans_event_prop.transcode_props.subtitle,
            (const void *)subt_lang, MAX_LANG_NAME_LENGTH);
#endif

        xstatus = XCATALOG_AddTranscodeItemEx(catalog_handle,
                                            trans_event_prop,
                                            &program_handle);

        if (XCATALOG_WARN_PROGRAM_ALREADY_EXIST == xstatus)
        {
            property.pvr_property_id = E_XCATALOG_PROP_PROGRAM_ID;
            property.property_value = &content_res_props;
            content_res_props.integer_value = trans_prog_id;
            GetXTVProperty(catalog_handle, program_handle, &property);
        }
        PVR_LOG_INFO1(("PVRXCTLG_AddTranscodeToCatalog : trands_id[0x%x]", *trans_prog_id));

        UnLockXTVCatalog(catalog_handle);
    } while(XFALSE);

    PVR_LOG_INFO1(("PVRXCTLG_AddTranscodeToCatalog : status[0x%x]", xstatus));
    return DP_DB_MapXStatusToSystemStatus(xstatus);
}

static XSTATUS GetProgramHandlesForTranscode(_in_ XCATHANDLE catalog_handle,
                                             _in_ DBP_CONTENT_ELEMENT *content_element,
                                             _out_ XULONG *num_items_found,
                                             _out_ XPROGHANDLE *pProg_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG *trans_id = NULL;
    ULONG *program_id = NULL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    /*Try fetching transcode_id from content_element first*/
    if( DP_API_STATUS_OK == PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE,
                                content_element, EMD_TRANSCODE_PROP_TRANSCODEID, (void **)&trans_id) )
    {
        xstatus = XCATALOG_FindById(catalog_handle, &program_handle, *trans_id);
        *num_items_found = 1;
        pProg_handle[0] = program_handle;
    }
    else
    {
        /*If fetching trancode_id fails, try fetching source program id*/
        if( DP_API_STATUS_OK == PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE,
                                    content_element, EMD_TRANSCODE_PROP_PROGRAMID, (void **)&program_id) )
        {
            /*Fetch programhandle for this source program id*/
            xstatus = XCATALOG_FindById(catalog_handle, &program_handle, *program_id);
            if(xstatus == XSTATUS_OK)
            {
                /*Fetch all transcodes for this source progran handle*/
                xstatus = XCATALOG_FindAllTranscodeBookings(catalog_handle,
                                                            program_handle,
                                                            (int *)num_items_found,
                                                            pProg_handle);
            }
            else
            {
                PVR_LOG_INFO1(("GetProgramHandlesForTranscode : Fetch program handle for prgram id failed!!!"));
            }
        }
        else
        {
            PVR_LOG_INFO1(("GetProgramHandlesForTranscode : Fetch prgram id and transcode id from content_element failed!!!!"));
        }
    }

    return xstatus;
}

#endif
SYSTEM_STATUS PVRXCTLG_HandleXTVPropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                               _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                               _in_ DBP_CONTENT_ELEMENT *update_content_element)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    XPROGHANDLE     program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE      catalog_handle = XCATHANDLE_ILLEGAL;
    ULONG           indx = 0;
    XBOOL           xtv_prop_exists = FALSE;
#ifdef ENABLE_SYNC_AND_GO
    XULONG          num_items_found = 0;
    XPROGHANDLE     pProg_handle[1] = {0};
#endif

    PVR_DECLARE_FUNCTION("PVRXCTLG_HandleXTVPropertyUpdate");

    do
    {
        /*
         * This logic has to be enhanced to address multiple program handles,
         * since filter could match multiple prog ids
         */
        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
            catalog_handle = GetXTVGeneralCatalogHandle();
            xstatus = LockXTVCatalog(catalog_handle);
            program_handle = GetProgramHandle(catalog_handle, filter_content_element);
        }
#ifdef ENABLE_SYNC_AND_GO
        else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
        {
            catalog_handle = GetXTVTransCatalogHandle();
            xstatus = LockXTVCatalog(catalog_handle);
            xstatus = GetProgramHandlesForTranscode(catalog_handle,
                            filter_content_element, &num_items_found, pProg_handle);
            program_handle = pProg_handle[0];
        }
#endif
        PVR_LOG_INFO1(("PVRXCTLG_HandleXTVPropertyUpdate:LockXTVCatalog() status[0x%x]", xstatus));
        if ((XPROGHANDLE_ILLEGAL == program_handle) || (xstatus != XSTATUS_OK))
        {
            UnLockXTVCatalog(catalog_handle);
            break;
        }

        /*
         * - Adding an item in XTV will start process internally(without finising)
         * - PPVR will finish process if change in record/remainder/resume/Delete
         * - PPVR will start process in case of Delete/Resume/Change strategy/Review buffer add from LPS
         * - Return value is not captured since already started case will return NON OK value
         */
        if ((PVRDB_DB_TYPE_PLANNER == db_type) && (XFALSE == xtv_prop_exists) &&
           ((PVRQUERY_IsUpdateRequested(update_content_element, EMD_PLANNER_PROP_STRATEGY_REMIND)) ||
            (PVRQUERY_IsUpdateRequested(update_content_element, EMD_PLANNER_PROP_STRATEGY_RECORD)) ||
            (PVRQUERY_IsUpdateRequested(update_content_element, EMD_PLANNER_PROP_RECORD_RESUME))))
        {
            /* xstatus = XCATALOG_StartProcess(catalog_handle, program_handle); */
            xtv_prop_exists = XTRUE;
            PVR_LOG_INFO1(("PVRXCTLG_HandleXTVPropertyUpdate:XCATALOG_StartProcess()-> status[0x%x]", xstatus));
        }

        for (indx = 0; indx < update_content_element->num_of_properties; indx++)
        {
            PVR_LOG_INFO1(("PVRXCTLG_HandleXTVPropertyUpdate: EMD PROP[%u]",
                update_content_element->content_property[indx].pvr_property_id));

            if (DP_DB_IsXTVProperty(db_type,
                        update_content_element->content_property[indx].pvr_property_id))
            {
                xstatus = UpdateXTVProperty(db_type, catalog_handle, program_handle, &update_content_element->content_property[indx]);
                PVR_LOG_INFO1(("PVRXCTLG_HandleXTVPropertyUpdate:UpdateXTVProperty()-> status[0x%x]", xstatus));
            }
        }

        /* Commenting start process and finish process calls for property updates */
        /* Retaining commented code for now(need to check for strategy changes) */
        /* if (TRUE == xtv_prop_exists) */
        /* { */
        /* XCATALOG_FinishProcess(catalog_handle, program_handle, XTRUE); */
        /* } */

        UnLockXTVCatalog(catalog_handle);

    }while (XFALSE);

    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

SYSTEM_STATUS PVRXCTLG_StartChangeProcess(_in_ ULONG prog_id)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    XPROGHANDLE     program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE      catalog_handle = XCATHANDLE_ILLEGAL;

    catalog_handle = GetXTVGeneralCatalogHandle();
    xstatus = LockXTVCatalog(catalog_handle);

    if ((catalog_handle!= XCATHANDLE_ILLEGAL) && (xstatus == XSTATUS_OK))
    {
        xstatus = XCATALOG_FindById(catalog_handle, &program_handle, prog_id);
        if ((program_handle!= XPROGHANDLE_ILLEGAL) && (xstatus == XSTATUS_OK))
        {
            xstatus = XCATALOG_StartProcess(catalog_handle, program_handle);
        }

        UnLockXTVCatalog(catalog_handle);
    }

    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

SYSTEM_STATUS PVRXCTLG_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    XPROGHANDLE     program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE      catalog_handle = XCATHANDLE_ILLEGAL;

    PVR_DECLARE_FUNCTION("PVRXCTLG_FinishChangeProcess");

    catalog_handle = GetXTVGeneralCatalogHandle();
    xstatus = LockXTVCatalog(catalog_handle);

    PVR_LOG_INFO1(("prog_id[%d] commit[%d]", prog_id, commit));
    if ((catalog_handle!= XCATHANDLE_ILLEGAL) && (xstatus == XSTATUS_OK))
    {
        xstatus = XCATALOG_FindById(catalog_handle, &program_handle, prog_id);
        if ((program_handle!= XPROGHANDLE_ILLEGAL) && (xstatus == XSTATUS_OK))
        {
            xstatus = XCATALOG_FinishProcess(catalog_handle, program_handle, commit);
        }

        UnLockXTVCatalog(catalog_handle);
    }

    PVR_LOG_INFO1(("status[0x%x]", XSTATUS_TO_SYSTEM_STATUS(xstatus)));
    return DP_DB_MapXStatusToSystemStatus(xstatus);
}

SYSTEM_STATUS PVRXCTLG_GetXTVProperty(_in_ ULONG program_id,_in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;

    PVR_DECLARE_FUNCTION("PVRXCTLG_GetXTVProperty");
    if (property != NULL)
    {
        catalog_handle = GetXTVGeneralCatalogHandle();

        xstatus = LockXTVCatalog(catalog_handle);
        PVR_LOG_INFO1(("DBP_GetXTVProperty:LockXTVCatalog() status[0x%x]", xstatus));

        if (xstatus == XSTATUS_OK)
        {
            xstatus = XCATALOG_FindById(catalog_handle, &program_handle, program_id);
            xstatus = GetXTVProperty(catalog_handle, program_handle, property);
            PVR_LOG_INFO1(("PVRXCTLG_GetXTVProperty: xstatus[0x%x]", xstatus));
            UnLockXTVCatalog(catalog_handle);
        }
    }
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

SYSTEM_STATUS PVRXCTLG_GetContentProperty(
                                            _in_ DBP_CONTENT_REQUEST *content_request,
                                            _out_ DBP_CONTENT_RESULT *content_result)
{
    PVR_DECLARE_FUNCTION("PVRXCTLG_GetContentProperty");
    PVR_LOG_INFO1(("PVRXCTLG_GetContentProperty: xstatus_OK"));
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_GetContentResult(_in_ ULONG prog_id,
                                            _in_out_ DBP_CONTENT_ELEMENT * result)
{
    PVR_DECLARE_FUNCTION("PVRXCTLG_GetContentResult");
    PVR_LOG_INFO1(("PVRXCTLG_GetContentResult: xstatus_OK"));
    return DP_API_STATUS_OK;
}

void PVRXCTLG_Synchronize(void *pl)
{
    PVR_DECLARE_FUNCTION("PVRXCTLG_Synchronize");
    PVR_LOG_INFO1(("PVRXCTLG_Synchronize: Compatability"));
}

void PVRXCTLG_Init(void)
{
    XUCHAR count = 0;

    PVR_DECLARE_FUNCTION("PVRXCTLG_Init");
    for (count = 0; count < PVR_MAX_SESSIONS; count++)
    {
        g_pvr_session_info[count].session_handle = DBP_INVALID_SESSION_HANDLE;
    }

#ifdef PPVR_SERIES_SUPPORTED
    SignupInit();
#endif

    PVR_LOG_INFO1(("PVRXCTLG_Init: Init"));
}

SYSTEM_STATUS PVRXCTLG_Lock(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVRXCTLG_Lock");

    if (XSTATUS_OK != XCATALOG_Lock(XCATHANDLE_ILLEGAL))
    {
        sys_status = DP_API_STATUS_NOT_OK;
    }

    return sys_status;
}

SYSTEM_STATUS PVRXCTLG_Unlock(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVRXCTLG_Unlock");

    if (XSTATUS_OK != XCATALOG_Unlock(XCATHANDLE_ILLEGAL))
    {
        sys_status = DP_API_STATUS_NOT_OK;
    }

    return sys_status;
}

BOOLEAN PVRXCTLG_IsEventAvailable(_in_ ULONG prog_id)
{
    XPROGHANDLE     prog_handle     = XPROGHANDLE_ILLEGAL;
    BOOLEAN         is_avail        = FALSE;
    XSTATUS         xstatus         = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("PVRXCTLG_IsEventAvailable");

    if (XSTATUS_OK == (xstatus = LockXTVCatalog(GetXTVGeneralCatalogHandle())))
    {
        if ((XSTATUS_OK == (xstatus = XCATALOG_FindById(GetXTVGeneralCatalogHandle(),
            &prog_handle, (XPROGRAM_ID) prog_id))) &&
            (XPROGHANDLE_ILLEGAL != prog_handle))
        {
            is_avail = TRUE;
        }

        UnLockXTVCatalog(GetXTVGeneralCatalogHandle());
    }

    return is_avail;
}

static XCATHANDLE GetXTVGeneralCatalogHandle(void)
{
    return f_xtv_general_cat_handle;
}

static XCATHANDLE GetXTVTransCatalogHandle(void)
{
    return f_xtv_trans_cat_handle;
}

static XSTATUS LockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    return XCATALOG_Lock(catlog_handle);
}

static XSTATUS UnLockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    return XCATALOG_Unlock(catlog_handle);
}

static XSTATUS UpdateXTVProperty(_in_ DBP_DB_TYPE db_type,
                                 _in_ XCATHANDLE catalog_handle,
                                 _in_ XPROGHANDLE program_handle,
                                 _in_ DBP_CONTENT_PROPERTY *property)
{
    XSTATUS             xstatus     = XSTATUS_ERROR;
    int                 xtv_prop_id = XCATALOG_PROP_ILLEGAL;
    PVRDB_XTV_DATATYPE  prop_type   = XTV_DATATYPE_INVALID;
    XCDATA              xtv_data    = {0};

    PVR_DECLARE_FUNCTION("UpdateXTVProperty");

    prop_type = DP_DB_GetXTVDataType(db_type, property->pvr_property_id);
    xtv_prop_id = DP_DB_GetXTVPropertyID(db_type, property->pvr_property_id);

    if (XCATALOG_PROP_ILLEGAL != xtv_prop_id)
    {
        switch (prop_type)
        {
            case XTV_DATATYPE_LONG:
                xstatus = XCATALOG_SetPropLong(catalog_handle, program_handle, xtv_prop_id,
                                                (XULONG)property->property_value.integer_value);
                break;

            case XTV_DATATYPE_NUMBER:
                xstatus = XCATALOG_SetPropNumber(catalog_handle, program_handle, xtv_prop_id,
                                                (XULONG)property->property_value.integer_value);
                break;

            case XTV_DATATYPE_SHORT:
                xstatus = XCATALOG_SetPropShort(catalog_handle, program_handle, xtv_prop_id,
                                                (XUSHORT)property->property_value.integer_value);
                break;

            case XTV_DATATYPE_BOOL:
                xstatus = XCATALOG_SetPropBool(catalog_handle, program_handle, xtv_prop_id,
                                                (XBOOL)property->property_value.integer_value);
                break;

            case XTV_DATATYPE_CHAR:
                xstatus = XCATALOG_SetPropChar(catalog_handle, program_handle, xtv_prop_id,
                                                (XUCHAR)property->property_value.integer_value);
                break;

            case XTV_DATATYPE_STRING:
                if (NULL != (property->property_value.char_value.char_value))
                {
                    xstatus = XCATALOG_SetPropString(catalog_handle, program_handle, xtv_prop_id,
                                                        (XUCHAR *)property->property_value.char_value.char_value);
                }
                break;

            case XTV_DATATYPE_DATA:
                if ((0 < property->property_value.priv_value.size) &&
                    (NULL != property->property_value.priv_value.priv_value))
                {
                    xtv_data.data = property->property_value.priv_value.priv_value;
                    xtv_data.length = property->property_value.priv_value.size;
                    xstatus = XCATALOG_SetPropData(catalog_handle, program_handle, xtv_prop_id, &xtv_data);
                }
                break;

#ifdef NEVER
            case XTV_DATATYPE_XI64:
                xstatus = XCATALOG_SetPropXI64(catalog_handle, program_handle, // need to add x64 type in our value struct
                                                     xtv_prop_id, (XI64 *)property->property_value err);
                break;
#endif /* NEVER */

            default:
                break;
        }
    }

    PVR_LOG_INFO1(("UpdateXTVProperty: xstatus[0x%x] prop_type[0x%x] xtv_prop_id[0x%x]," \
        "property->pvr_property_id[0x%x]", xstatus, prop_type, xtv_prop_id,property->pvr_property_id));

    return xstatus;
}

static XSTATUS GetXTVProperty(_in_ XCATHANDLE catalog_handle,
                              _in_ XPROGHANDLE program_handle,
                              _in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    XSTATUS             xstatus = XSTATUS_ERROR;
    int                 xtv_prop_id = XCATALOG_PROP_ILLEGAL;
    PVRDB_XTV_DATATYPE  prop_type = XTV_DATATYPE_INVALID;
    XDATA               xtv_data = {0};
    XBOOL               is_valid = XTRUE;
    XLOCATOR_EVENT      xlocator_event;
    DVB_EVENT_REF       *evt_ref = NULL;
    UBYTE               c_val = 0;
    USHORT              us_val = 0;
    USHORT              max_db_prop_list = 0;

    PVR_DECLARE_FUNCTION("GetXTVProperty");

    /* Determining Db_type by program_handle */
#ifdef ENABLE_SYNC_AND_GO
    if ( program_handle & TRANSCODE_PROGRAM_HANDLE_IDENTIFIER )
    {
        /* For Db-Type : PVRDB_DB_TYPE_TRANSCODE */
        max_db_prop_list = EMD_TRANSCODE_PROP_MAX;
        prop_type = PVRDB_TRANSCODE_XTV_PROP_TYPE(property->pvr_property_id);
        xtv_prop_id = PVRDB_TRANSCODE_XTV_PROP_ID(property->pvr_property_id);
    }
    else
#endif
    {
        /* For Db-Type : PVRDB_DB_TYPE_PLANNER */
        max_db_prop_list = EMD_PLANNER_PROP_MAX;
        prop_type = PVRDB_XTV_PROP_TYPE(property->pvr_property_id);
        xtv_prop_id = PVRDB_XTV_PROP_ID(property->pvr_property_id);
    }

    if ( property->pvr_property_id <= max_db_prop_list )
    {
        if (XCATALOG_PROP_ILLEGAL != xtv_prop_id)
        {
            switch (prop_type)
            {
                case XTV_DATATYPE_NUMBER:
                    xstatus = XCATALOG_GetPropNumber(catalog_handle, program_handle, xtv_prop_id,
                                                     (XULONG *)property->property_value->integer_value);
                    PVR_LOG_INFO1(("GetXTVProperty: Number: xstatus[0x%x] integer_value[0x%x] xtv_prop_id[%d]\n",
                        xstatus, *(property->property_value->integer_value), xtv_prop_id));
                    break;

                case XTV_DATATYPE_XI64:
                    xstatus = XCATALOG_GetPropXI64(catalog_handle, program_handle, xtv_prop_id,
                                                    (XI64 *)property->property_value->dbp_xi64);
                    PVR_LOG_INFO1(("GetXTVProperty: high val[0x%x] low val[0x%x]",
                        property->property_value->dbp_xi64->val[0],
                        property->property_value->dbp_xi64->val[1]));
                    break;

                case XTV_DATATYPE_CHAR:
                    xstatus = XCATALOG_GetPropChar(catalog_handle, program_handle, xtv_prop_id,
                                                    (XUCHAR *)&c_val);
                    *(UBYTE *)(property->property_value->integer_value) = c_val;
                    PVR_LOG_INFO1(("GetXTVProperty: UCHAR: xstatus[0x%x] integer_value[0x%x] xtv_prop_id[%d]\n",
                        xstatus, *(property->property_value->integer_value), xtv_prop_id));
                    break;

                case XTV_DATATYPE_SHORT:
                    xstatus = XCATALOG_GetPropShort(catalog_handle, program_handle, xtv_prop_id,
                                                    (XUSHORT *)&us_val);
                    *(USHORT *)(property->property_value->integer_value) = us_val;
                    PVR_LOG_INFO1(("GetXTVProperty: USHORT: xstatus[0x%x] integer_value[0x%x] xtv_prop_id[%d]\n",
                        xstatus, *(property->property_value->integer_value), xtv_prop_id));
                    break;

                case XTV_DATATYPE_BOOL:
                    xstatus = XCATALOG_GetPropBool(catalog_handle, program_handle,
                                                         xtv_prop_id, (XBOOL *)property->property_value->integer_value);
                    PVR_LOG_INFO1(("GetXTVProperty: BOOL: xtv_prop_id[%d] integer_value[0x%x]",
                        xtv_prop_id, *(property->property_value->integer_value)));
                    break;

                case XTV_DATATYPE_STRING:
                    xstatus = XCATALOG_GetPropString(catalog_handle, program_handle,
                                                         xtv_prop_id, (XUCHAR *)property->property_value->char_value.char_value);
                    break;

                case XTV_DATATYPE_DATA:
                    if (property->pvr_property_id == EMD_PLANNER_PROP_EVENT_REF)
                    {
                        xtv_data.data = (XUCHAR *)&xlocator_event;
                        xtv_data.length = sizeof(XLOCATOR_EVENT);
                        xstatus = XCATALOG_GetPropData(catalog_handle, program_handle, xtv_prop_id, &xtv_data);
                        evt_ref = property->property_value->priv_value.priv_value;
                        if ((xstatus == XSTATUS_OK) &&
                            (NULL != evt_ref) && (property->property_value->priv_value.size == sizeof(DVB_EVENT_REF)))
                        {
                            xstatus = APIXLocatorEventRead(&xlocator_event, &is_valid, evt_ref);
                        }
                        else
                        {
                            PVR_LOG_FATAL(("FATAL !!! event ref is queried with wrong output data xstatus[0x%x]", xstatus));
                        }
                    }
                    else
                    {
                        xtv_data.data = property->property_value->priv_value.priv_value;
                        xtv_data.length = property->property_value->priv_value.size;
                        xstatus = XCATALOG_GetPropData(catalog_handle, program_handle, xtv_prop_id, &xtv_data);
                        property->property_value->priv_value.size = xtv_data.length;
                    }
                    break;

                default:
                    break;
            }
        }
    }
    else if ((property->pvr_property_id > EMD_PLANNER_PROP_DYNAMIC_PVR_LOW_LEVEL_GROUP_START) &&
             (property->pvr_property_id < EMD_PLANNER_PROP_DYNAMIC_PVR_LOW_LEVEL_GROUP_END))
    {
        xstatus = GetPVRLowLevelProperty(catalog_handle, program_handle, property);
    }

    PVR_LOG_INFO1(("GetXTVProperty: xtv_prop_id[%d] prop_type[%d] pvr_property_id[%d]",
        xtv_prop_id,
        prop_type,
        property->pvr_property_id));

    PVR_LOG_INFO1(("GetXTVProperty: xstatus[0x%x] prop_type[0x%x] xtv_prop_id[%d]", xstatus, prop_type, xtv_prop_id));

    return xstatus;
}

static XPROGHANDLE GetProgramHandle(_in_ XCATHANDLE catalog_handle,
                                    _in_ DBP_CONTENT_ELEMENT *filter_content_element)
{
    ULONG *program_id = NULL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,filter_content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&program_id);

    if ((xstatus == XSTATUS_OK) && (NULL != program_id) && (DBP_INVALID_PROGRAM_ID != *program_id))
    {
        xstatus = XCATALOG_FindById(catalog_handle, &program_handle, *program_id);
    }
    else
    {
        /* When program ID is not given in filter then it is caller responsibility to
            frame WHERE string and pass it on to DBP_UpdateContent.
            Hence if we need to address this requirement, then
            DBP_UpdateContent signature should be modified and caller as well */
    }

    return program_handle;
}

/* Open a catalog view based on given filter and sort type for the client */
static XSTATUS OpenXTVCatalog(_in_out_ XCATHANDLE *catalog_handle,
    _in_ XCLIENT_ID catalog_client_id, _in_ XUCHAR *catalog_name,
    _in_ XFILTER_FUNC_TYPE catalog_filter, _in_ XSORT_FUNC_TYPE catalog_sort)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("OpenXTVCatalog");

    if((catalog_handle != NULL) && (*catalog_handle == XCATHANDLE_ILLEGAL))
    {
        if(XSTATUS_OK == LockXTVCatalog(XCATHANDLE_ILLEGAL))
        {
            xstatus = XCATALOG_Open(catalog_handle, catalog_name);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XCATALOG_SetClient(*catalog_handle, catalog_client_id);
                xstatus |= XCATALOG_FilterSortType(*catalog_handle, catalog_filter,
                                                      catalog_sort);
            }
            UnLockXTVCatalog(XCATHANDLE_ILLEGAL);
        }
        else
        {
            PVR_LOG_FATAL(("OpenXTVCatalog :Failed to Lock the catalog view"));
        }
    }

    return xstatus;
}

/* open a catalog view */
static SYSTEM_STATUS OpenGeneralCatalog(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID xtv_client_id = XCLIENT_ILLEGAL_ID;

    xtv_client_id = PVRXTVUTIL_GetXTVClientID();
    if(XCLIENT_ILLEGAL_ID != xtv_client_id)
    {
        xstatus = OpenXTVCatalog(&f_xtv_general_cat_handle, xtv_client_id,
                    (XUCHAR *)XTV_CATALOG_GENERAL_NAME, E_XFILTER_JOPA_NONE, E_XSORT_TIME);
    }

    if (XSTATUS_OK == xstatus)
    {
        sys_status = DP_API_STATUS_OK;
    }

    return sys_status;
}

/* Close a opened catalog view of the client */
static XSTATUS CloseXTVCatalog(_in_out_ XCATHANDLE *catalog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("CloseXTVCatalog");

    if((catalog_handle != NULL) && (*catalog_handle != XCATHANDLE_ILLEGAL))
    {
        if(XSTATUS_OK == LockXTVCatalog(XCATHANDLE_ILLEGAL))
        {
            xstatus = XCATALOG_Close(*catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                *catalog_handle = XCATHANDLE_ILLEGAL;
            }
            UnLockXTVCatalog(XCATHANDLE_ILLEGAL);
        }
        else
        {
            PVR_LOG_FATAL(("CloseXTVCatalog :Failed to Lock the catalog view"));
        }
    }

    return xstatus;
}

/* Close the unfiltered general catalog view */
static SYSTEM_STATUS CloseGeneralCatalog(void)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_xtv_general_cat_handle);

    if (XSTATUS_OK == xstatus)
    {
        sys_status = DP_API_STATUS_OK;
    }

    return sys_status;
}

/* Prepare the insert statement string for importing */
static ULONG PrepareImportSqlQuery(UBYTE *sql_query, DBP_DB_TYPE db_type)
{
    ULONG   query_length = 0;
    ULONG   indx = 0;
    ULONG   num_props = 0;
    UBYTE*  columnName = NULL;
    PVR_DECLARE_FUNCTION("PrepareImportSqlQuery");

    PVR_LOG_FN_ENTRY();
    /* Form Query */
    query_length += sprintf((char *)sql_query, SQL_INSERT_INTO " %s %s",
                DP_DB_GetTableName(db_type), SQL_OPEN_PARENTHESIS);

    /* Get the total number of columns in planner */
    num_props = DP_DB_GetSchemaPropCount(db_type);

    /* Add property strings */
    for (indx = 0; indx < num_props; indx++)
    {
        columnName = DP_DB_GetPropertyName(db_type, indx);
        if(NULL != columnName)
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s,",columnName);
        }
    }

    /* To remove the last comma */
    query_length--;
    sql_query[query_length] = '\0';

    query_length += sprintf((char *)(sql_query + query_length), " %s VALUES %s", SQL_CLOSE_PARENTHESIS, SQL_OPEN_PARENTHESIS);

    for (indx = 0; indx < num_props; indx++)
    {
        query_length += sprintf((char *)(sql_query + query_length), "?,");
    }

    /* To remove the last comma */
    query_length--;
    query_length += sprintf((char *)(sql_query + query_length), SQL_CLOSE_PARENTHESIS);
    sql_query[query_length] = '\0';
    PVR_LOG_INFO1(("sql_query[%s]\n", sql_query));

    return query_length;
}

/* Prepares the insert statement for import */
static sqlite3_stmt* PrepareImportStmt(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_NOT_OK;
    int32_t         sql_status = SQLITE_ERROR;
    UBYTE           *sql_query = NULL;
    ULONG           max_query_length = 0;
    ULONG           query_length = 0;
    sqlite3         *db_handle = NULL;
    sqlite3_stmt    *sql_stmt = NULL;
    PVR_DECLARE_FUNCTION("PrepareImportStmt");

    PVR_LOG_FN_ENTRY();
    do
    {
        max_query_length = PVR_QUERY_SIZE * 2;
        if (NULL == (sql_query = (UBYTE *)DP_Malloc(max_query_length)))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        /* Mode is hard coded here as it is only required for PVR mode and
            to avoid the problems in future if setting system mode logic
            is changed around */
        db_handle = PVRDB_GetDBHandle(DVR_SYSTEM_MODE_PVR);
        if (NULL == db_handle)
        {
            PVR_LOG_FATAL(("PVRDB_GetDBHandle failed for mode DVR_SYSTEM_MODE_PVR"));
            break;
        }

        /* Prepares the statement string */
        query_length = PrepareImportSqlQuery(sql_query, db_type);
        /* Prepare The Statement */
        if (SQLITE_OK !=
            (sql_status = DP_SQLITE3_PREPARE_V2(db_handle,
                                             (char *)sql_query, strnlen((char *)sql_query, max_query_length),
                                             &sql_stmt,
                                             0)))
        {
            PVR_LOG_FATAL(("sqlite3_prepare_v2 failed with 0x%08X for stmt[%s]",
                           sql_status, sql_query));
        }

        sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
    } while (FALSE);

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    return sql_stmt;
}

static SYSTEM_STATUS HandleBlobPropertiesForImport(PROG_DATA *prog_data,
    DBP_CONTENT_RES_PROP_VALUE *res_prop_value)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    PVR_DECLARE_FUNCTION("HandleBlobPropertiesForImport");

    /* Data properties have to be handled specially to allocate output structure/blob item */
    switch(prog_data->prop)
    {
        case EMD_PLANNER_PROP_INSTANCE_ID:
        case EMD_PLANNER_PROP_CONTENTID:
        {
            memset(prog_data->str_val, 0, XCATALOG_CONTENT_ID_MAX_LEN);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCATALOG_CONTENT_ID_MAX_LEN;
        }
        break;

        case EMD_PLANNER_PROP_OPPV_OPCODE:
        {

            memset(prog_data->str_val, 0, XCATALOG_OPPV_CODE_DATA_MAX_LEN);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCATALOG_OPPV_CODE_DATA_MAX_LEN;
        }
        break;

        case EMD_PLANNER_PROP_PDL_GROUP_ID:
        {
            memset(prog_data->str_val, 0, prog_data->max_str_val_length);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = prog_data->max_str_val_length;
        }
        break;

        case EMD_PLANNER_PROP_PURCHASE_PACKET:
        {
            memset(prog_data->str_val, 0, MW_MAX_PURCHASE_DATA_SIZE);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = MW_MAX_PURCHASE_DATA_SIZE;
        }
        break;
        case EMD_PLANNER_PROP_XTV_S_ASSET_ID:
        {
            memset(prog_data->str_val, 0, XCATALOG_XTV_S_ASSET_ID_LEN);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCATALOG_XTV_S_ASSET_ID_LEN;
        }
        break;
        case EMD_PLANNER_PROP_CA_SERV_DATA:
        {
            memset(prog_data->str_val, 0, XCA_SERV_DATA_MAX_LEN);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCA_SERV_DATA_MAX_LEN;
        }
        break;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        case EMD_PLANNER_PROP_AUDIO_LANGUAGE:
        {
            memset(prog_data->str_val, 0, XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE;
        }
        break;

        case EMD_PLANNER_PROP_SUBTITLE_LANGUAGE:
        {
            memset(prog_data->str_val, 0, XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE;
        }
        break;
#endif
        case EMD_PLANNER_PROP_EPG_INFO_BITS:
        case EMD_PLANNER_PROP_EPG_PRIVATE_DATA:
        {
            memset(prog_data->str_val, 0, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XCATALOG_EPG_PRIVATE_DATA_MAX_LEN;
        }
        break;
        case EMD_PLANNER_PROP_AUDIO_INFORMATION:
        {
            memset(prog_data->str_val, 0, XCATALOG_AUDIO_INFO_SIZE);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size =XCATALOG_AUDIO_INFO_SIZE;
        }
        break;
        case EMD_PLANNER_PROP_VIEWED_REPORTED:
        {
            memset(prog_data->str_val, 0, XCATALOG_MAX_VIEWD_STATUS_LEN);
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size =XCATALOG_MAX_VIEWD_STATUS_LEN;
        }
        break;

        default:
           sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_WARN(("Data blob is not properly mapped for this planner prop[%d]!!!",
                prog_data->prop));
        break;
    }

   return sstatus;
}

static SYSTEM_STATUS ImportGetPropFromCatalog(PROG_DATA *prog_data,
                                                PROP_VAL *prop_val,
                                                DBP_CONTENT_RESULT_PROPERTY *res_prop)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_OK;
    PVRDB_XTV_DATATYPE          prop_type = XTV_DATATYPE_INVALID;
    DBP_CONTENT_RES_PROP_VALUE  *res_prop_value = NULL;

    PVR_DECLARE_FUNCTION("ImportGetPropFromCatalog");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* Read from xcatalog and fill the value here */
        if(prog_data->db_type == PVRDB_DB_TYPE_PLANNER)
        {
            prop_type = PVRDB_XTV_PROP_TYPE(prog_data->prop);
        }
#ifdef ENABLE_SYNC_AND_GO
        else if(prog_data->db_type == PVRDB_DB_TYPE_TRANSCODE)
        {
            prop_type = PVRDB_TRANSCODE_XTV_PROP_TYPE(prog_data->prop);
        }
#endif

        res_prop_value = res_prop->property_value;
        sstatus = DP_API_STATUS_OK;

        if ((XTV_DATATYPE_NUMBER == prop_type)
            || (XTV_DATATYPE_LONG == prop_type))
        {
            res_prop_value->integer_value = &(prop_val->int_val);
        }
        else if (XTV_DATATYPE_BOOL == prop_type)
        {
            res_prop_value->integer_value = (ULONG *)&(prop_val->bool_val);
        }
        else if (XTV_DATATYPE_SHORT == prop_type)
        {
            res_prop_value->integer_value = (ULONG *)&(prop_val->short_val);
        }
        else if (XTV_DATATYPE_CHAR == prop_type)
        {
            res_prop_value->integer_value = (ULONG *)&(prop_val->byte_val);
        }
        else if (XTV_DATATYPE_XI64 == prop_type)
        {
            res_prop_value->dbp_xi64 = &(prop_val->dbp_xi64);
        }
        else if (XTV_DATATYPE_STRING == prop_type)
        {
            memset(prog_data->str_val, 0, prog_data->max_str_val_length);
            res_prop_value->char_value.char_value = prog_data->str_val;
            res_prop_value->char_value.length = prog_data->max_str_val_length;
        }
        else if (XTV_DATATYPE_DATA == prop_type)
        {
            if (prog_data->prop == EMD_PLANNER_PROP_EVENT_REF)
            {
                res_prop_value->priv_value.priv_value = &(prop_val->evt_ref);
                res_prop_value->priv_value.size = sizeof(DVB_EVENT_REF);
            }
            else
            {
                sstatus = HandleBlobPropertiesForImport(prog_data, res_prop_value);
            }
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_INFO1(("Unsupported XTV prop for this planner prop[%d]", prog_data->prop));
            break;
        }

        if (DP_API_STATUS_OK == sstatus)
        {
            if(prog_data->db_type == PVRDB_DB_TYPE_PLANNER)
            {
                sstatus = PVRXCTLG_GetXTVProperty(prog_data->prog_id, res_prop);

                if (DP_API_STATUS_OK != SetPropertiestoXCatalog(prog_data, res_prop))
                {
                    PVR_LOG_INFO1(("failed to set properties to xcatalog"));
                }
            }
#ifdef ENABLE_SYNC_AND_GO
            else if(prog_data->db_type == PVRDB_DB_TYPE_TRANSCODE)
            {
                sstatus = GetXTVTransProperty(prog_data->prog_id, res_prop);
            }
#endif
        }
    } while (FALSE);

    return sstatus;
}

static SYSTEM_STATUS SetPropertiestoXCatalog(PROG_DATA *prog_data,
                                             DBP_CONTENT_RESULT_PROPERTY *res_prop)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG ep_number = 0;
    DBP_CONTENT_ELEMENT res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    DP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;

    PVR_DECLARE_FUNCTION("SetPropertiestoXCatalog");
    PVR_LOG_FN_ENTRY();

    if (!strncmp((char *)g_db_migration_config.forceful_db_migration,
                PVR_DB_DO_FORCEFUL_MIGRATION,MIGRATION_FLAG_LENGTH - 1))
    {
        if (E_XCATALOG_PROP_EVENT_NAME == PVRDB_XTV_PROP_ID(prog_data->prop))
        {
            ep_number = DBP_UTIL_GetEpisodeNumberFromEventTitle(
                              res_prop->property_value->char_value.char_value,
                              res_prop->property_value->char_value.length);
            if (0 != ep_number)
            {
                res_data.content_property = &content_property;
                res_data.num_of_properties = 1;
                res_data.content_property->pvr_property_id = EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER;
                res_data.content_property->property_value.integer_value = ep_number;

                if (DP_API_STATUS_OK != (status =
                    SetPropsWithXDB(prog_data->db_type, prog_data->prog_id, &res_data)))                {
                    PVR_LOG_ERROR(("Not able to set property EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER[%d] with int value[%d]",
                        EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER, res_data.content_property->property_value.integer_value));
                }
            }
        }
    }

    return status;
}
static SYSTEM_STATUS ImportMakeBindProp(PROG_DATA *prog_data,
                                        DBP_CONTENT_RES_PROP_VALUE *res_prop_value,
                                        DBP_CONTENT_PROPERTY *content_property)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    USHORT          str_len = 0;

    PVR_DECLARE_FUNCTION("ImportMakeBindProp");
    PVR_LOG_FN_ENTRY();

    do
    {
        content_property->pvr_property_id = prog_data->prop;
        sstatus = DP_API_STATUS_OK;
        switch (DP_DB_GetSQLDataType(prog_data->db_type, prog_data->prop))
        {
            case SQL_DATATYPE_INTEGER:
            case SQL_DATATYPE_INT:
            case SQL_DATATYPE_CHAR:
            case SQL_DATATYPE_BOOLEAN:
            {
                /* One byte value with first nibble as genre and last nibble as subgenre in catalog
                 * and in planner both are 2 diff fields */
                if (prog_data->prop == EMD_PLANNER_PROP_GENRE)
                {
                    content_property->property_value.integer_value = ((*(res_prop_value->integer_value) >> 4) & 0x0F);
                }
                else if (prog_data->prop == EMD_PLANNER_PROP_SUBGENRE)
                {
                    content_property->property_value.integer_value = (*(res_prop_value->integer_value) & 0x0F);
                }
                else
                {
                    content_property->property_value.integer_value = *(res_prop_value->integer_value);
                }
            }
            break;

            case SQL_DATATYPE_INT64:
            {
                /* Event ref alone has a special care in planner db when compared to xcatalog */
                if (prog_data->prop == EMD_PLANNER_PROP_EVENT_REF)
                {
                    content_property->property_value.priv_value.priv_value = res_prop_value->priv_value.priv_value;
                    content_property->property_value.priv_value.size = res_prop_value->priv_value.size;
                }
                else
                {
                    content_property->property_value.dbp_xi64 = *(res_prop_value->dbp_xi64);
                }
            }
            break;

            case SQL_DATATYPE_VARCHAR:
            {
                content_property->property_value.char_value.char_value = res_prop_value->char_value.char_value;
                APIStrLen(res_prop_value->char_value.char_value, &str_len);
                str_len++; /* 1 for NULL termination */
                PVR_LOG_INFO1(("VARCHAR: planner prop[%d] str_len[%d] max_str_val_length[%d]", prog_data->prop,
                    str_len, prog_data->max_str_val_length));
                if ((ULONG)str_len >= prog_data->max_str_val_length)
                {
                    str_len = (USHORT)(prog_data->max_str_val_length - 1);
                    content_property->property_value.char_value.char_value[str_len] = 0;
                }

                content_property->property_value.char_value.length =  (ULONG)str_len;
            }
            break;

            case SQL_DATATYPE_BLOB:
            {
                content_property->property_value.priv_value.priv_value = res_prop_value->priv_value.priv_value;
                content_property->property_value.priv_value.size = res_prop_value->priv_value.size;
                PVR_LOG_INFO1(("BLOB: planner prop[%d] size[%d]", prog_data->prop, res_prop_value->priv_value.size));
                if (res_prop_value->priv_value.size >= prog_data->max_str_val_length)
                {
                    sstatus = DP_API_STATUS_NOT_OK;
                    PVR_LOG_WARN(("planner prop[%d] Suspicious size returned from catalog. Find the root cause", prog_data->prop));
                    break;
                }
            }
            break;

            default :
                PVR_LOG_WARN(("Unsupported sql planner data type!!! for planner prop[%d]", prog_data->prop));
                sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
    } while (FALSE);

    return sstatus;
}

/* Checking whether the property is feature specific and that feature is not supported by the project.
 * Returns TRUE - if property belongs to particular feature and it is not supported by project
 & Returns FALSE - if properties are generic and belongs to particular feature supported by project
 */
static BOOLEAN IsFeatureSpecificXTVProperty(EMD_PLANNER_PROP prop)
{
    BOOLEAN is_feature_specific = FALSE;

    switch(prop)
    {
#ifndef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        case EMD_PLANNER_PROP_AUDIO_LANGUAGE:
        case EMD_PLANNER_PROP_SUBTITLE_LANGUAGE:
        case EMD_PLANNER_PROP_EPISODE_NUMBER:
        case EMD_PLANNER_PROP_SEASON_NUMBER:
        case EMD_PLANNER_PROP_ASPECT_RATIO:
        case EMD_PLANNER_PROP_STAR_RATING:
        case EMD_PLANNER_PROP_YEAROFRELEASE:
        case EMD_PLANNER_PROP_COUNTRYOFPRODUCTION:
            is_feature_specific = TRUE;
            break;
#endif

#ifndef RECORD_EXTENSIONS
        case EMD_PLANNER_PROP_EXTENSION_START_DURATION:
            is_feature_specific = TRUE;
            break;
#endif

        default:
            break;
    }

    return is_feature_specific;
}

static SYSTEM_STATUS ImportProperty(IMPORT_INFO *import_info, PROG_DATA *prog_data)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_OK;
    DBP_CONTENT_RES_PROP_VALUE  res_prop_value = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_RESULT_PROPERTY res_prop = INITIALIZE_DBP_CONTENT_RESULT_PROPERTY;
    DBP_CONTENT_PROPERTY        content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    PVRDB_XTV_DATATYPE          prop_type = XTV_DATATYPE_INVALID;
    XCATALOG_PROP               xtv_prop = XCATALOG_PROP_ILLEGAL;
    PROP_VAL                    prop_val;

    PVR_DECLARE_FUNCTION("ImportProperty");
    PVR_LOG_FN_ENTRY();

    do
    {
        memset(&prop_val, 0, sizeof(PROP_VAL));
        res_prop.pvr_property_id = prog_data->prop;
        res_prop.property_value = &res_prop_value;

        if(prog_data->db_type == PVRDB_DB_TYPE_PLANNER)
        {
            prop_type = PVRDB_XTV_PROP_TYPE(prog_data->prop);
            xtv_prop = PVRDB_XTV_PROP_ID(prog_data->prop);
        }
#ifdef ENABLE_SYNC_AND_GO
        else if(prog_data->db_type == PVRDB_DB_TYPE_TRANSCODE)
        {
            prop_type = PVRDB_TRANSCODE_XTV_PROP_TYPE(prog_data->prop);
            xtv_prop = PVRDB_TRANSCODE_XTV_PROP_ID(prog_data->prop);
        }
#endif

        /* Content origin type is non xtv property to be populated */
        if (EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE == prog_data->prop)
        {
            prop_val.int_val = CU_CONTENT_SOURCE_LOCAL;
            res_prop.property_value->integer_value = &prop_val.int_val;
        }
        /* Sync with XDB is non xtv property to be populated */
        else if (EMD_PLANNER_PROP_IS_SYNC_WITH_XDB == prog_data->prop)
        {
            prop_val.int_val = TRUE;
            res_prop.property_value->integer_value = &prop_val.int_val;
        }
        /* Ignore rest of non xtv properties*/
        else if ((XCATALOG_PROP_ILLEGAL == xtv_prop) || (XTV_DATATYPE_INVALID == prop_type))
        {
            PVR_LOG_INFO3(("Ignoring non catalog property - %lu", prog_data->prop));
            break;
        }
        else /* Importing xtv property */
        {
            /* Checks whether property is feature-specific and that feature not supported by project */
            if (TRUE == IsFeatureSpecificXTVProperty(res_prop.pvr_property_id))
            {
                PVR_LOG_INFO1(("planner prop[%d] is not supported by project, so import from XTV not required",
                    prog_data->prop));
                break;
            }

            sstatus = ImportGetPropFromCatalog(prog_data, &prop_val, &res_prop);
        }

        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_WARN(("BindValues abandoned, reason getting xtv prop failed - prop %lu", prog_data->prop));
            break;
        }

        sstatus = ImportMakeBindProp(prog_data, res_prop.property_value, &content_property);

        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_WARN(("BindValues abandoned, reason binding prop failed"));
            break;
        }

        sstatus = PVRQUERY_BindValue(prog_data->db_type, import_info->sql_stmt, prog_data->col_index, &content_property);

        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("BindValues Failed sstatus[0x%x]", sstatus));
            break;
        }
    } while (FALSE);

    return sstatus;
}


static SYSTEM_STATUS ImportProperties(IMPORT_INFO *import_info, PROG_DATA *prog_data)
{
    SYSTEM_STATUS       sstatus = DP_API_STATUS_OK;
    ULONG   max_props = 0;
    ULONG   prop = 0;

    PVR_DECLARE_FUNCTION("ImportProperties");
    PVR_LOG_FN_ENTRY();

    max_props = DP_DB_GetSchemaPropCount(prog_data->db_type);

    PVR_LOG_INFO1(("max_props[%d]", max_props));
    prog_data->col_index = 0;
    /* Loop through all the properties of planner */
    for (prop = 0 ; prop < max_props; prop++)
    {
        /* col_index should always start from 1 in sqlite */
        prog_data->col_index++;
        prog_data->prop = (ULONG)prop;
        sstatus |= ImportProperty(import_info, prog_data);
    }

    return sstatus;
}

static SYSTEM_STATUS ImportProgram(IMPORT_INFO *import_info, PROG_DATA *prog_data)

{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    XSTATUS         xstatus = XSTATUS_ERROR;
    XPROGHANDLE     program_handle = XPROGHANDLE_ILLEGAL;
/*    XPROGHANDLE     next_program_handle = XPROGHANDLE_ILLEGAL;
*/
    PVR_DECLARE_FUNCTION("ImportProgram");

    PVR_LOG_FN_ENTRY();
    do
    {
        prog_data->prog_id = DBP_INVALID_PROGRAM_ID;
        /*          TODO :
            // Try using these two in a way to get sorted program ID order.
            xstatus = XWRAP_CATALOG_FindFirstType(catalog_handle, event_list_sort_type,
                        program_handle);
            xstatus = XWRAP_CATALOG_FindNextType(catlog_handle, E_XSORT_NONE,
                current_program_handle, next_program_handle);
        */

        xstatus = XCATALOG_GetItem(import_info->cat_handle, &program_handle, prog_data->prog_index);
        PVR_LOG_INFO1(("program_handle[%d]", program_handle));
        if (XSTATUS_OK != xstatus)
        {
            sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_INFO1(("Failed to get the item for index[%d]", prog_data->prog_index));
            break;
        }

        xstatus = XCATALOG_GetProgramId (import_info->cat_handle, program_handle, &(prog_data->prog_id));
        if (XSTATUS_OK != xstatus)
        {
            sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_INFO1(("Failed to get the program id for index[%d]", prog_data->prog_index));
            break;
        }
        PVR_LOG_INFO1(("prog_id[%d]", prog_data->prog_id));
        sstatus = ImportProperties(import_info, prog_data);

        /* Execute Statement  */
        if (sqlite3_step(import_info->sql_stmt) != SQLITE_DONE)
        {
            PVR_LOG_FATAL(("Could Not Step (Execute) Stmt"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        /* clear bindings of the Statement  */
        if (DP_SQLITE3_CLEAR_BINDINGS(import_info->sql_stmt) != SQLITE_OK)
        {
            PVR_LOG_FATAL(("AddContentToDB::Could Not Reset (Execute) Stmt"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        /* Reset Statement  */
        if (DP_SQLITE3_RESET(import_info->sql_stmt) != SQLITE_OK)
        {
            PVR_LOG_FATAL(("AddContentToDB::Could Not Reset (Execute) Stmt"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
    } while(FALSE);

    return sstatus;
}

static SYSTEM_STATUS ImportPrograms(IMPORT_INFO *import_info)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    ULONG       prog_index = 0;
    PROG_DATA   prog_data = {0};

    PVR_DECLARE_FUNCTION("ImportPrograms");

    PVR_LOG_FN_ENTRY();
    do
    {
        prog_data.max_str_val_length = PVR_QUERY_SIZE << 1;
        prog_data.db_type = import_info->db_type;
        /* This memory is commonly used for both string and data properties. */
        if (NULL == (prog_data.str_val = (UBYTE *)DP_Malloc(prog_data.max_str_val_length)))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create string output"));
            break;
        }

        /* Loop through one by one programs from catalog */
        for (prog_index = 0; prog_index < import_info->num_catalog_items; prog_index++)
        {
            prog_data.prog_index = prog_index;
            sstatus = ImportProgram(import_info, &prog_data);
        }

        if (NULL != prog_data.str_val)
        {
            DP_Free(prog_data.str_val);
        }
    } while(FALSE);

	return sstatus;
}

/*****************************************************************************
 *  Function Name : PVRXCTLG_ImportProgramsFromCatalog
 *****************************************************************************/
 /*!
 *  \brief          This interface to be called whenever planner database is
 *                  freshly created in disk. This will import existing entries
 *                  from the storage device's xcatalog.
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
  
SYSTEM_STATUS PVRXCTLG_ImportProgramsFromCatalog(DBP_DB_TYPE db_type)

{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    XSTATUS         xstatus = XSTATUS_ERROR;
    BOOLEAN         is_unlock_xcatalog = TRUE;
    IMPORT_INFO     import_info = {0};
    PVR_DECLARE_FUNCTION("PVRXCTLG_ImportProgramsFromCatalog");

    PVR_LOG_FN_ENTRY();
    do
    {
        switch( db_type )
        {
            case PVRDB_DB_TYPE_PLANNER :
            {
                import_info.cat_handle = GetXTVGeneralCatalogHandle();
                break;
            }
#ifdef ENABLE_SYNC_AND_GO
            case PVRDB_DB_TYPE_TRANSCODE :
            {
                import_info.cat_handle = GetXTVTransCatalogHandle();
                break;
            }
#endif
            case PVRDB_DB_TYPE_SIGNUP :
            {
                /* Dont do anything for now */
                break;
            }
            default :
                PVR_LOG_FATAL(("Invalid Db Type db_type[%d] ",db_type));
                sstatus = DP_API_STATUS_NOT_OK;
                break;
        }

        /* Take the lock once and finish all jobs and release it */
        xstatus = LockXTVCatalog(import_info.cat_handle);
        if(XSTATUS_OK != xstatus)
        {
            is_unlock_xcatalog = FALSE;
            PVR_LOG_FATAL(("Failed to Lock the catalog view"));
            break;
        }

        /* Get to know how many items are there in catalog first */
        xstatus = XCATALOG_GetNumItems(import_info.cat_handle, (XULONG *)&(import_info.num_catalog_items));
        PVR_LOG_INFO1(("num_catalog_items[%d]", import_info.num_catalog_items));
        if (import_info.num_catalog_items == 0)
        {
            PVR_LOG_INFO1(("No items to sync, hence breaking"));
            break;
        }

        /* Prepare imported item's insert statement */
        import_info.sql_stmt = PrepareImportStmt(db_type);
        import_info.db_type = db_type;
        if(NULL == import_info.sql_stmt)
        {
            PVR_LOG_FATAL(("Failed to Lock the catalog view"));
            break;
        }

        CATALOG_SetDPSyncInProgress(TRUE);
        sstatus = ImportPrograms(&import_info);
        CATALOG_SetDPSyncInProgress(FALSE);
    } while (FALSE);

    if (TRUE == is_unlock_xcatalog)
    {
        UnLockXTVCatalog(import_info.cat_handle);
    }

    /* Finalize the Statement */
    DP_SQLITE3_FINALIZE(import_info.sql_stmt);

    return sstatus;
}

static XSTATUS GetPVRLowLevelProperty(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    XTVFSFileStatus     file_info;
    XUCHAR              file_path[MAX_XTVFS_FILE_NAME_SIZE+1] = {'\0'};
    XUCHAR              file_name[MAX_XTVFS_FILE_NAME_SIZE+1] = {'\0'};
    XSTATUS             xstatus = XSTATUS_ERROR;
    int                 xtv_prop_id = XCATALOG_PROP_ILLEGAL;
    int                 num_sprintf_bytes = 0;
    XTVFSSTATUS         fs_status = XTVFS_ERROR;
    XULONG              est_size = 0;

    PVR_DECLARE_FUNCTION("GetPVRLowLevelProperty");

    switch (property->pvr_property_id)
    {
        case EMD_PLANNER_PROP_DYNAMIC_DOWNLOADED_SIZE_BYTES:
        {
            XI64SetLong((XI64 *)property->property_value->dbp_xi64,0,0);
#ifdef FEATURE_USB_XTVLITE
            /* External disk requires full file path */
            xtv_prop_id = E_XCATALOG_PROP_FULL_FILE_PATH;
#else
            xtv_prop_id = E_XCATALOG_PROP_FILE_NAME;
#endif
            xstatus = XCATALOG_GetPropString(catalog_handle, program_handle,
                                             xtv_prop_id, (XUCHAR *)file_path);
            if ((XSTATUS_OK == xstatus) &&
                ('\0' != file_path[0]))
            {
                num_sprintf_bytes = snprintf((char *)file_name, MAX_XTVFS_FILE_NAME_SIZE, "%s%s",
                                                (char *)file_path, XTV_FILE_STREAM_STR_EXTENSION_STRING);

                if (num_sprintf_bytes > 0)
                {
                    memset((void *)&file_info, 0x00, sizeof(XTVFSFileStatus));
                    fs_status = XTVFS_stat((char*)file_name, &file_info);

                    if (XTVFS_SUCCEED == fs_status)
                    {
                        XI64Set((XI64 *)property->property_value->dbp_xi64, &(file_info.st_size));
                        PVR_LOG_INFO1(("GetPVRLowLevelProperty: high val[0x%x] low val[0x%x]",
                                            property->property_value->dbp_xi64->val[0],
                                            property->property_value->dbp_xi64->val[1]));
                    }
                }
            }
        }
        break;

        case EMD_PLANNER_PROP_DYNAMIC_ESTIMATED_SIZE_KB:
        {
            xstatus = XCATALOG_GetProgramSize (catalog_handle, program_handle,&est_size);
            if (XSTATUS_OK == xstatus)
            {
                *(property->property_value->integer_value) = (ULONG)est_size;
                PVR_LOG_INFO1(("GetPVRLowLevelProperty: EstSize [%d]",
                                    *(property->property_value->integer_value)));
            }
        }
        break;

        default:
        break;
    }

    PVR_LOG_INFO1(("GetPVRLowLevelProperty: xtv_prop_id[%d] pvr_property_id[%d]",
                                xtv_prop_id,
                                property->pvr_property_id));

    PVR_LOG_FN_EXIT(xstatus);
    return xstatus;
}

SYSTEM_STATUS PVRXCTLG_GetXcatalogNumProgs(_in_ DBP_DB_TYPE db_type, ULONG *num_items)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;

    PVR_DECLARE_FUNCTION("PVRXCTLG_GetXcatalogNumProgs");

    if(db_type == PVRDB_DB_TYPE_PLANNER)
    {
        catalog_handle = GetXTVGeneralCatalogHandle();
    }
#ifdef ENABLE_SYNC_AND_GO
    else if(db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        catalog_handle = GetXTVTransCatalogHandle();
    }
#endif

    xstatus = XCATALOG_GetNumItems(catalog_handle, num_items);
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

SYSTEM_STATUS PVRXCTLG_GetXcatalogProgList(_in_ DBP_DB_TYPE db_type, _in_out_ ULONG *num_items,
                                            _out_ CAT_PROGRAM_DETAILS *prog_list)
{
    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_OK;
    XSTATUS         xstatus = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle = XCATHANDLE_ILLEGAL;
    XULONG          num_entries = *num_items;
    ULONG           list_index = 0;

    PVR_DECLARE_FUNCTION("PVRXCTLG_GetXcatalogProgList");

    if(db_type == PVRDB_DB_TYPE_PLANNER)
    {
        catalog_handle = GetXTVGeneralCatalogHandle();
    }
#ifdef ENABLE_SYNC_AND_GO
    else if(db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        catalog_handle = GetXTVTransCatalogHandle();
    }
#endif

    xstatus = XCATALOG_FindFirstType(catalog_handle, E_XSORT_NONE,
                            &(prog_list[list_index].prog_handle));
    sstatus = XSTATUS_TO_SYSTEM_STATUS(xstatus);
    while ((list_index < num_entries) && (XSTATUS_OK == xstatus))
    {
        xstatus = XCATALOG_GetProgramId(catalog_handle,
                                            prog_list[list_index].prog_handle,
                                            &(prog_list[list_index].prog_id));
        sstatus |= XSTATUS_TO_SYSTEM_STATUS(xstatus);
        if ((list_index + 1) < num_entries)
        {
            /* Get Program handle of the next event in XCATALOG */
            xstatus |= XCATALOG_FindNextType(catalog_handle, E_XSORT_NONE,
                                    prog_list[list_index].prog_handle,
                                    &(prog_list[list_index + 1].prog_handle));
        }

        list_index++;
    }

    *num_items = list_index;
    return sstatus;
}

SYSTEM_STATUS PVRXCTLG_DeleteProgramByProgHandle(XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("PVRXCTLG_DeleteProgramByProgHandle");

    xstatus = XCATALOG_CommitDeleteItemEx(GetXTVGeneralCatalogHandle(), prog_handle);
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

static void ResetResultElement(EMD_PLANNER_PROP *prop_list,
    DBP_CONTENT_PROPERTY *content_property, ULONG list_size)
{
    ULONG idx = 0;

    memset(content_property, 0x0, sizeof(DBP_CONTENT_PROPERTY) * list_size);
    for (idx = 0; idx < list_size; idx++)
    {
        content_property[idx].pvr_property_id = prop_list[idx];
    }

    return;
}

static SYSTEM_STATUS SetPropsWithXDB(DBP_DB_TYPE db_type, ULONG prog_id, DBP_CONTENT_ELEMENT *res_data)
{
    DBP_CONTENT_PROPERTY filter_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG prop_list_size = 0;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    UBYTE prog_id_index = 0;

    PVR_DECLARE_FUNCTION("SetPropsWithXDB");

    DBP_CONTENT_ELEMENT filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY *content_property = NULL;

    content_property = res_data->content_property;
    prop_list_size = res_data->num_of_properties;

    if(db_type == PVRDB_DB_TYPE_PLANNER)
    {
        prog_id_index = EMD_PLANNER_PROP_PROGRAMID;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if(db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        prog_id_index = EMD_TRANSCODE_PROP_TRANSCODEID;
    }
#endif

    do
    {
        /* 2. Updating program id as filter value for updating other properties with XTV */
        DBP_UPDATE_INT_CONTENT_PROP(filter_property, prog_id_index,
            prog_id, filter_content_element.num_of_properties);

        filter_content_element.content_property = &filter_property[0];

        /* 4. Updating the properties in XDB */
        sstatus = PVRXCTLG_HandleXTVPropertyUpdate(db_type, &filter_content_element, res_data);

        /* 5. Sync falg will be set as TRUE by XDB once the update done */
    } while(0);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/* This function being called when system mode changes from LIVE/PVR to PVR/LIVE */
SYSTEM_STATUS PVRDB_SyncXDBProps(DBP_DB_TYPE db_type, ULONG num_items, CAT_PROGRAM_DETAILS *prog_list)
{
    void                    *res_hndl = NULL;
    SYSTEM_STATUS           sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    *content_property = NULL;
    ULONG                   *prop_list = NULL;
    ULONG                   prop_list_size = 0;
    ULONG                   idx = 0;
    ULONG                   prog_id = DBP_INVALID_PROGRAM_ID;
    BOOLEAN                 is_synced = FALSE;
    DP_CONTENT_REQUEST      del_content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DP_CONTENT_PROPERTY     *del_content_property = NULL;
    ULONG                   del_cnt = 0;
    ULONG                   prog_id_index = 0;
    ULONG                   db_sync_index = 0;
    USHORT                  max_db_records = 0;
    PVRDB_SQL_PREPARE_STMT_IDX stmt_idx = 0;

    PVR_DECLARE_FUNCTION("PVRDB_SyncXDBProps");
    PVR_LOG_INFO1(("PVRDB_SyncXDBProps"));

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        stmt_idx = PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID;
        prog_id_index = EMD_PLANNER_PROP_PROGRAMID;
        db_sync_index = EMD_PLANNER_PROP_IS_SYNC_WITH_XDB;
        max_db_records = XCATALOG_MAX_SIZE;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        stmt_idx = TRANSDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID;
        prog_id_index = EMD_TRANSCODE_PROP_TRANSCODEID;
        db_sync_index = EMD_TRANSCODE_PROP_IS_SYNC_WITH_XDB;
        max_db_records = TRANSCODE_DB_MAX_RECORDS;
    }
#endif

    do
    {
        del_content_property = (DP_CONTENT_PROPERTY *)DP_Malloc(
            max_db_records * sizeof (DP_CONTENT_PROPERTY));
        if (!del_content_property)
        {
            PVR_LOG_ERROR(("Memory allocation failed for size[%d]",
                max_db_records * sizeof (DP_CONTENT_PROPERTY)));
            break;
        }
        else
        {
            memset(del_content_property, 0x00, max_db_records * sizeof (DP_CONTENT_PROPERTY));
            del_content_request.filter_content.content_property = del_content_property;
        }

        /* 1. Getting the property list which needs to be synchronized between planner DB and XDB */
        prop_list_size = DP_DB_GetCommonDbProperties(db_type, &prop_list);
        if ((NULL == prop_list) || (0 >= prop_list_size))
        {
            PVR_LOG_ERROR(("DP_DB_GetCommonDbProperties proprty list size[%lu]", prop_list_size));
            break;
        }

        /* 2. Preparing statement for getting unsynchronised records from Planner DB */
        sstatus = PVRDB_Prepared_Stmt_GetHandle(db_type, stmt_idx, &res_hndl);

        if ((DP_API_STATUS_OK != sstatus) || (res_hndl == NULL))
        {
            PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_GetHandle Failed status[%lu]", sstatus));
            break;
        }

        content_property = (DBP_CONTENT_PROPERTY *)DP_Malloc(sizeof(DBP_CONTENT_PROPERTY) * prop_list_size);
        /* Freeing up resources if memory allocation failed */
        if (NULL == content_property)
        {
            PVRDB_Prepared_Stmt_DestroyResultHndl(db_type, res_hndl);
            break;
        }

        res_data.content_property       = content_property;
        res_data.num_of_properties      = prop_list_size;

        /* 3. Step/getting the result from Planner DB.
           if the return status other than (DP_API_STATUS_CONTINUE) will not have result data */
        while(DP_API_STATUS_CONTINUE == PVRDB_Prepared_Stmt_Step(db_type, res_hndl))
        {
            /* Assign the XDB common properties for the result element */
            ResetResultElement(prop_list, content_property, prop_list_size);
            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(db_type,
                                                                    res_hndl, &res_data))
            {
                /* 3.1 Parsing program id from SQL results */
                for (idx = 0; idx < res_data.num_of_properties; idx++)
                {
                    if (prog_id_index == res_data.content_property[idx].pvr_property_id)
                    {
                        /* prog_id result from SQLIte code is sign extended.
                           Avoiding sign extension and retriving actual value using explicit type conversion */
                        prog_id = (unsigned int)res_data.content_property[idx].property_value.integer_value;
                        break;
                    }
                }

                if (DBP_INVALID_PROGRAM_ID == prog_id)
                {
                    PVR_LOG_FATAL(("ERR:: Invalid Prog id from the result"));
                    break;
                }

                /* 3.2 Parsing EMD_PLANNER_PROP_IS_SYNC_WITH_XDB from SQL results */
                for (idx = 0; idx < res_data.num_of_properties; idx++)
                {
                    if (db_sync_index == res_data.content_property[idx].pvr_property_id)
                    {
                        is_synced = (BOOLEAN)res_data.content_property[idx].property_value.integer_value;
                        break;
                    }
                }

                /* 3.3 Finding the program id in XDB */
                if (FALSE == DP_DB_IsEventAvailableInXDB(db_type, prog_id))
                {
                    del_content_property[del_cnt].pvr_property_id = prog_id_index;
                    del_content_property[del_cnt++].property_value.integer_value = prog_id;
                    PVR_LOG_WARN(("WARN:: some records are missed in XDB prog_id[%d]",
                        prog_id));

                    /* Very rarely number of Prog IDs are going beyond XCATALOG_MAX_SIZE[for catalog db] /
                                      TRANSCODE_DB_MAX_RECORDS [for transcode db] which couldn't fit in the given buffer,
                                      if prog IDs are larger. Thus looping this logic if num of prog IDs are more than
                                      XCATALOG_MAX_SIZE[for catalog db] /TRANSCODE_DB_MAX_RECORDS [for transcode db] */
                    if (del_cnt >= max_db_records)
                    {
                        del_content_request.filter_content.num_of_properties = del_cnt;
                        del_content_request.source = CATALOG_SOURCE_PLANNER;
                        del_content_request.db_type = db_type;
                        sstatus = DBP_DeleteContentEx(&del_content_request);
                        PVR_LOG_INFO1(("DBP_DeleteContentEx for del_cnt[%d] returned sstatus[0x%x]",
                            del_cnt, sstatus));
                        memset(del_content_property, 0x00, max_db_records * sizeof (DP_CONTENT_PROPERTY));
                        del_cnt = 0;
                    }
                }
                else
                {
                    /* 3.4 Reset the program handle which were successfully found
                        in catalog, hence later the remaining entries can be
                        deleted from catalog as those weren't available in
                        planner at all */
                    for (idx = 0; idx < num_items; idx++)
                    {
                        if (prog_list[idx].prog_id == prog_id)
                        {
                            prog_list[idx].prog_handle = XPROGHANDLE_ILLEGAL;
                            prog_list[idx].prog_id = XPROGRAM_ID_ILLEGAL;
                        }
                    }
                }

                if (FALSE == is_synced)
                {
                    /* 3.5. Setting properties with XDB and continuing Step 3 */
                    SetPropsWithXDB(db_type, prog_id, &res_data);
                }
            }
            else
            {
                PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_GetResult failed"));
            }
        }

        if (del_cnt)
        {
            del_content_request.filter_content.num_of_properties = del_cnt;
            del_content_request.source = CATALOG_SOURCE_PLANNER;
            del_content_request.db_type = db_type;
            sstatus = DBP_DeleteContentEx(&del_content_request);
            PVR_LOG_INFO1(("DBP_DeleteContentEx for del_cnt[%d] returned sstatus[0x%x]",
                del_cnt, sstatus));
        }

        for (idx = 0; idx < num_items; idx++)
        {
            /* 4. Delete catalog entries here since they weren't available in planner at all */
            if (XPROGHANDLE_ILLEGAL != prog_list[idx].prog_handle)
            {
                sstatus |= PVRXCTLG_DeleteProgramByProgHandle(prog_list[idx].prog_handle);
                PVR_LOG_WARN(("WARN:: some records are missed in Planner prog_id[%d] sstatus[0x%x]",
                    prog_list[idx].prog_id, sstatus));
            }
        }

        /* 5. Freeing up the resources */
        PVRDB_Prepared_Stmt_DestroyResultHndl(db_type, res_hndl);
        /* 6. finalize for prepared statement as this stmt will not be required hereafter */
        PVRDB_Prepared_FinalizeStmt(db_type, stmt_idx);
    } while (0);

    if (content_property)
        DP_Free(content_property);

    if (del_content_property)
        DP_Free(del_content_property);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/* This function being called when system mode changes from LIVE/PVR to PVR/LIVE */
SYSTEM_STATUS PVRDB_RemoveTempRecords(void)
{
    DBP_CONTENT_ELEMENT     filter_content      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[FILTER_PARAMS_TO_TEMP_RECORDS]
                                                = {INITIALIZE_DBP_CONTENT_PROPERTY, INITIALIZE_DBP_CONTENT_PROPERTY};

    void                    *res_hndl           = NULL;
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     res_data            = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DP_DELETE_CONTENT_REQ_PARAM dp_db_del_req_param = INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM;

    PVR_DECLARE_FUNCTION("PVRDB_RemoveTempRecords");
    do
    {
        /* Link the properties */
        filter_content.content_property = &filter_prop[0];

        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_IS_DELETED, TRUE,
            filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_TEMP_BOOKED, TRUE,
            filter_content.num_of_properties);

        /* 1. Preparing statement for getting unsynchronised records from Planner DB */
        sstatus = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_PLANNER,
            PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_TEMP_FLAG, &res_hndl);

        if ((DP_API_STATUS_OK != sstatus) || (res_hndl == NULL))
        {
            PVR_LOG_ERROR(("PVRDB_RemoveTempRecords :: PVRDB_Prepared_Stmt_GetHandle Failed status[%lu]", sstatus));
            break;
        }

        /* 2. Binding filter values into prepared statement */
        if ((DP_API_STATUS_OK != (sstatus = PVRDB_Prepared_Stmt_Bind(
                                                PVRDB_DB_TYPE_PLANNER,
                                                &filter_content,
                                                res_hndl))))
        {
            PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, res_hndl);
            PVR_LOG_ERROR(("PVRDB_RemoveTempRecords :: PVRDB_Prepared_Stmt_Bind Failed status[%lu]", sstatus));
            break;
        }

        content_property[0].pvr_property_id                 = EMD_PLANNER_PROP_PROGRAMID;
        content_property[0].property_value.integer_value    = DBP_INVALID_PROGRAM_ID;

        res_data.content_property           = &content_property[0];
        res_data.num_of_properties          = 1; /* Getting only program id */

        /*
         * 3. Step/getting the result from Planner DB.
         *    if the return status other than (DP_API_STATUS_CONTINUE) will not have result data
         */
        while(DP_API_STATUS_CONTINUE == PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_PLANNER, res_hndl))
        {
            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_PLANNER,
                                                                    res_hndl, &res_data))
            {
                /* 4. Finding the program id in XDB */
                if (DBP_INVALID_PROGRAM_ID != content_property[0].property_value.integer_value)
                {
                    if (TRUE == PVRXCTLG_IsEventAvailable(content_property[0].property_value.integer_value))
                    {
                        dp_db_del_req_param.db_type = PVRDB_DB_TYPE_PLANNER;
                        dp_db_del_req_param.dp_content_element = &res_data;
                        /* 5.1 Deleting content from XCatalog */
                        /* TODO:: Needs to check for purchase rollback */
                        PVRXCTLG_DeleteEventFromCatalog(&dp_db_del_req_param, CATALOG_SOURCE_CATALOG);
                    }

                    /* 5.2 In case of the entry not there in XCATALOG, it needs to be deleted from planner DB also */
                    /* TODO:: Needs to check for purchase rollback */
                    DBP_DeleteDVRContent(&res_data, NULL);
                }

                /* Resetting back again for next query */
                content_property[0].pvr_property_id                 = EMD_PLANNER_PROP_PROGRAMID;
                content_property[0].property_value.integer_value    = DBP_INVALID_PROGRAM_ID;
            }
            else
            {
                PVR_LOG_ERROR(("PVRDB_RemoveTempRecords :: PVRDB_Prepared_Stmt_GetResult failed"));
            }
        }

        /* 6. Freeing up the resources */
        PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, res_hndl);
        /* 7. finalize for prepared statement as this stmt will not be required hereafter */
        PVRDB_Prepared_FinalizeStmt(PVRDB_DB_TYPE_PLANNER,
                                    PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_TEMP_FLAG);
    } while (0);

    return sstatus;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static XSTATUS ProcessSeriesTranscodeDeleteRequest(DP_CONTENT_ELEMENT *dp_content_element)
{
    XSTATUS              xstatus         = XSTATUS_ERROR;
    SYSTEM_STATUS        sstatus         = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST  content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT   content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property   = INITIALIZE_DBP_CONTENT_PROPERTY;
    EMD_PLANNER_PROP     pvr_property_id[] = { EMD_TRANS_SIGNUP_PROP_SRC_ID };
    DP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[] = { INITIALIZE_DBP_CONTENT_RES_PROP_VALUE };
    ULONG *prog_id = NULL;
    ULONG src_signup_id = 0;

    PVR_DECLARE_FUNCTION("ProcessSeriesTranscodeDeleteRequest");

    content_request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
    content_request.filter_content.content_property = &ppvr_property;
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id[0];
    content_request.num_of_req_results = 1U;
    content_result.content_res_props = &ppvr_result_prop[0];

    sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANS_SIGNUP, dp_content_element,
        EMD_TRANS_SIGNUP_PROP_TRANS_ID, (void **)&prog_id);
    if ((sstatus == DP_API_STATUS_OK) && (NULL != prog_id) && (DBP_INVALID_PROGRAM_ID != *prog_id))
    {
        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
             EMD_TRANS_SIGNUP_PROP_TRANS_ID,
            *prog_id, content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            (ULONG *)&src_signup_id, content_request.content_req_prop.num_props);

        if (DP_API_STATUS_OK != (sstatus = DBP_GetContent(&content_request,&content_result)))
        {
            xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);
            PVR_LOG_ERROR(("DBP_GetContent failed for Src Signup Id sstatus[%lu] xstatus[%lu] ",
                sstatus, xstatus));
        }
        else
        {
            xstatus = XSIGNUP_PostMsgForTranscodeSignup(&src_signup_id,
                prog_id, E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE);
            PVR_LOG_ERROR(("XSIGNUP_PostMsgForTranscodeSignup SignupId[0x%x] ProgId[0x%x] xstatus[%lu] ",
                src_signup_id, *prog_id, xstatus));
        }
    }

    PVR_LOG_FN_EXIT(xstatus);
    return xstatus;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

