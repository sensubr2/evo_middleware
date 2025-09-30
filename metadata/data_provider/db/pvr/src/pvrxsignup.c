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
#include "pvr_prepared_query.h"
#include "dp_db_util.h"
#include "signup_db.h"
#include "xsignup.h"
#include "memcfg.h"
#include "pvrxsignup.h"

 /* XTV Catalog name's */
#define XTV_CATALOG_GENERAL_NAME                "DP_GENERAL"
#define XTV_FILE_STREAM_STR_EXTENSION_STRING    "\\stream.str"
#define MAX_XTVFS_FILE_NAME_SIZE                (256)
#define FILTER_PARAMS_TO_TEMP_RECORDS           (2)
#define DP_SIGNUP_LIST_HANDLE_NAME              "DP_SIGNUP_LIST_HNDL"
#define FILTER_PARAMS_FOR_SYNC 1
#define SIGNUP_XLOCATOR_SIZE    (260)   /* Duplicated from xpushcommon_common.h, need to export this define from xtv */

typedef struct _signup_import_info_
{
    sqlite3_stmt        *sql_stmt;
    XSIGNUP_LIST_HANDLE signup_list_handle;
    ULONG               num_xsignup_items;
} SIGNUP_IMPORT_INFO;

typedef struct _signup_prog_data_
{
    XSIGNUP_HANDLE      signup_handle;
    EMD_SIGNUP_PROP     prop;
    ULONG               col_index;
    UBYTE               *str_val;
    ULONG               max_str_val_length;
} SIGNUP_PROG_DATA;

typedef union _signup_prop_val_
{
    DBP_XI64        dbp_xi64;
    ULONG           int_val;
    BOOLEAN         bool_val;
    USHORT          short_val;
    UBYTE           byte_val;
} SIGNUP_PROP_VAL;

static XSIGNUP_LIST_HANDLE g_signup_list_handle = XSIGNUP_LIST_ILLEGAL;

static SYSTEM_STATUS BindValue(sqlite3_stmt *sql_stmt,
                                ULONG col_index,
                                DBP_CONTENT_PROPERTY *content_property);
static SYSTEM_STATUS ImportMakeBindProp(SIGNUP_PROG_DATA *prog_data,
                                        DBP_CONTENT_RES_PROP_VALUE *res_prop_value,
                                        DBP_CONTENT_PROPERTY *content_property);
static XSTATUS GetXTVProperty(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                              _in_ XSIGNUP_HANDLE signup_handle,
                              _in_out_ DBP_CONTENT_RESULT_PROPERTY *property);
static SYSTEM_STATUS GetXsignupProperty(_in_ SIGNUP_IMPORT_INFO *import_info,
                                        _in_ SIGNUP_PROG_DATA *prog_data,
                                        _in_out_ DBP_CONTENT_RESULT_PROPERTY *property,
                                        _out_ BOOLEAN *is_acquired);
static SYSTEM_STATUS HandleBlobPropertiesForImport(SIGNUP_PROG_DATA *prog_data,
    DBP_CONTENT_RES_PROP_VALUE *res_prop_value);
static SYSTEM_STATUS ImportGetPropFromXSignup(SIGNUP_IMPORT_INFO *import_info,
                                                SIGNUP_PROG_DATA *prog_data,
                                                SIGNUP_PROP_VAL *prop_val,
                                                DBP_CONTENT_RESULT_PROPERTY *res_prop,
                                                BOOLEAN *is_acquired);
static BOOLEAN IsFeatureSpecificXTVProperty(EMD_SIGNUP_PROP prop);
static SYSTEM_STATUS ImportProperty(SIGNUP_IMPORT_INFO *import_info, SIGNUP_PROG_DATA *prog_data);
static SYSTEM_STATUS ImportProperties(SIGNUP_IMPORT_INFO *import_info, SIGNUP_PROG_DATA *prog_data);
static SYSTEM_STATUS ImportProgram(SIGNUP_IMPORT_INFO *import_info, SIGNUP_PROG_DATA *prog_data);
static SYSTEM_STATUS ImportPrograms(SIGNUP_IMPORT_INFO *import_info);
static ULONG PrepareImportSqlQuery(UBYTE *sql_query);
static sqlite3_stmt* PrepareImportStmt(void);

static XSTATUS UpdateXSignupProperty(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle,
                                 _in_ DBP_CONTENT_PROPERTY *property);

static BOOLEAN IsSignupExistInDP(_in_ ULONG signup_id
                                 , _in_ ULONG signup_id_count
                                 , _in_ ULONG *signup_ids);

static XSTATUS GetSignupHandle(_in_ XSIGNUP_LIST_HANDLE signup_list_handle
                                ,_in_ DBP_CONTENT_ELEMENT *filter_content
                                ,_out_ XSIGNUP_HANDLE *signup_handle);

static void ResetAndAssignPropertyId(EMD_SIGNUP_PROP *prop_list,
    DBP_CONTENT_PROPERTY *content_property, ULONG list_size);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS DeleteIfSeriesTranscodeExistsForSignUp
                                (_in_ ULONG signup_id);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

/*
 * Description:
    Method to delete entries which are mismatching from signup and xsignup.
 */

SYSTEM_STATUS PVRXSIGNUP_RemoveInvalidSignupEntries(void)
{
    SYSTEM_STATUS   system_status;
    ULONG           valid_signup_id_count = 0;
    ULONG           signup_ids_to_compare[EPGE_MAX_NUM_COLLECTION_SIGNUP] = {DBP_INVALID_SIGNUP_ID};

    PVR_DECLARE_FUNCTION("PVRXSIGNUP_RemoveInvalidSignupEntries");
    PVR_LOG_FN_ENTRY();

    /*
     * Delete signup entries from DP, which are not present in xsignup.
     */
    system_status = PVRXSIGNUP_DeleteInvalidDPSignupEntries(&signup_ids_to_compare[0],&valid_signup_id_count);

    if (DP_API_STATUS_OK != system_status)
    {
        PVR_LOG_ERROR(("Failed to delete DP entries status[%d] DP_API_STATUS_OK?[%d]", system_status));
    }
    /*
     * Delete xsignup entries which are not present in dp_signup.
     */
    system_status = PVRXSIGNUP_DeleteInvalidXSignupEntries(&signup_ids_to_compare[0],valid_signup_id_count);
    if (DP_API_STATUS_OK != system_status)
    {
        PVR_LOG_ERROR(("Failed to delete xsignup entries status[%lu]", system_status));
    }

    PVR_LOG_FN_EXIT (system_status);

    return system_status;
}

/*
 * Description:
 *   Method to delete DP signup entries which are not present in xsignup
 */

SYSTEM_STATUS PVRXSIGNUP_DeleteInvalidDPSignupEntries(_out_ ULONG *signup_ids_to_compare
                                                   ,_out_ ULONG *valid_signup_id_count)
{
    SYSTEM_STATUS        system_status;
    XSTATUS              xstatus;
    DBP_CONTENT_ELEMENT  res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    void                 *res_hndl = NULL;
    BOOLEAN              is_signup_exist;
    ULONG                signup_id;

    PVR_DECLARE_FUNCTION("XSIGNUP_DeleteInvalidDPSignupEntries");
    PVR_LOG_FN_ENTRY();
    do
    {
        /*
         * Get prepared stmt handle to get all signup contents.
         */
        system_status = PVRDB_Prepared_Stmt_GetHandle(
                                                    PVRDB_DB_TYPE_SIGNUP,
                                                    SIGNUPDB_SQL_PREPARE_STMT_GET_ALL_SIGNUP_CONTENT,
                                                    &res_hndl);

        if ((DP_API_STATUS_OK != system_status) || (NULL == res_hndl))
        {
            PVR_LOG_ERROR(("Failed to get prepared stmt hndl status[%lu]"
                , system_status));
            break;
        }

        /*
         * Here bind is not used, since there is no filter content is used to
         * get all signup content statemnt.
         */
        content_property[0].pvr_property_id = EMD_SIGNUP_PROP_AUTO_ID;
        content_property[0].property_value.integer_value = DBP_INVALID_SIGNUP_ID;

        res_data.content_property = &content_property[0];
        res_data.num_of_properties = 1;

        /*
         * Delete signup entries from DP, which are not present in xsignup.
         */
        while(DP_API_STATUS_CONTINUE == PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_SIGNUP, res_hndl))
        {
            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_SIGNUP,
                                                                    res_hndl, &res_data))
            {
                signup_id = (ULONG)content_property[0].property_value.integer_value;
                if (DBP_INVALID_SIGNUP_ID != signup_id)
                {
                    is_signup_exist = PVRXSIGNUP_IsEntryExistInXSignup(signup_id);
                    if (!is_signup_exist)
                    {
                        /* */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                        /* Delete Series Transcode Items if exists for this signup entry */
                        if (DP_API_STATUS_OK != (DeleteIfSeriesTranscodeExistsForSignUp(signup_id)))
                        {
                            PVR_LOG_ERROR(("DeleteIfSeriesTranscodeExistsForSignUp failed for signup[%d]",signup_id));
                        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

                        // If not exist in xsignup, delete the entry.
                        xstatus = DBP_DeleteProgram(PVRDB_DB_TYPE_SIGNUP,1,&signup_id);
                        if(XSTATUS_ERROR == xstatus)
                        {
                            PVR_LOG_ERROR(("Failed to delete!"));
                        }
                    }
                    else if(*valid_signup_id_count < EPGE_MAX_NUM_COLLECTION_SIGNUP)
                    {
                        signup_ids_to_compare[*valid_signup_id_count] = signup_id;
                        (*valid_signup_id_count)++;
                    }
                    else
                    {
                        PVR_LOG_INFO1(("PVRXSIGNUP_DeleteInvalidDPSignupEntries: is_signup_exist[%d] "  \
                            "*valid_signup_id_count[%d], EPGE_MAX_NUM_COLLECTION_SIGNUP[%d]",
                            is_signup_exist, *valid_signup_id_count, EPGE_MAX_NUM_COLLECTION_SIGNUP));
                    }
                }
                /*
                 * Resetting back again for next query
                 */
                content_property[0].pvr_property_id                 = EMD_SIGNUP_PROP_AUTO_ID;
                content_property[0].property_value.integer_value    = DBP_INVALID_SIGNUP_ID;
            }
            else
            {
                PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_GetResult failed"));
            }
        }
        /*
         * Release resources.
         */
        system_status = PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_SIGNUP, res_hndl);
        if (DP_API_STATUS_OK != system_status)
        {
            PVR_LOG_ERROR(("Failed to destroy result handle status[%lu]"
                , system_status));
        }

        system_status = PVRDB_Prepared_FinalizeStmt(PVRDB_DB_TYPE_SIGNUP,
                                    SIGNUPDB_SQL_PREPARE_STMT_GET_ALL_SIGNUP_CONTENT);
    } while (FALSE);

    PVR_LOG_INFO1(("XSIGNUP_DeleteInvalidDPSignupEntries system_status[%d]"
                    , system_status));

    PVR_LOG_FN_EXIT (system_status);
    return system_status;
}

/*
 * Description:
 *   synchronize dp signup properties with xsignup.
 */

SYSTEM_STATUS PVRXSIGNUP_SynchronizeSignupWithXSignup(void)
{
    SYSTEM_STATUS           system_status = SYSTEM_STATUS_OK;
    DBP_CONTENT_ELEMENT     res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    *content_property = NULL;

    DBP_CONTENT_ELEMENT     filter_content      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[FILTER_PARAMS_FOR_SYNC]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    EMD_SIGNUP_PROP        *prop_list = NULL;
    ULONG                   prop_list_size = 0;
    void                    *res_hndl = NULL;
    ULONG                   *signup_id = NULL;

    PVR_DECLARE_FUNCTION("PVRXSIGNUP_SynchronizeSignupPropertiesWithXSignup");
    PVR_LOG_FN_ENTRY();
    do
    {
        /*
         * Getting the property list which needs to be synchronized between
         * XSignup and DP Signup.
         */
        prop_list_size = SIGNUPDB_GetCommonSignupProperties(&prop_list);
        if ((NULL == prop_list) || (0 >= prop_list_size))
        {
            PVR_LOG_ERROR(("failed to get proprty list, size[%lu]", prop_list_size));
            system_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        /*
         * Get statement handle. Currently all signup property is queried, so
         * GET_ALL_SIGNUP_CONTENT statement type has been used.
         */
        system_status = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_SIGNUP
                                                ,SIGNUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_TO_SYNC,
                                                &res_hndl);

        if ((DP_API_STATUS_OK != system_status) || (NULL == res_hndl))
        {
            PVR_LOG_ERROR(("failed to get stmt, system_status[%lu]", system_status));
            break;
        }

        filter_content.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB, FALSE,
                                                            filter_content.num_of_properties);
        system_status = PVRDB_Prepared_Stmt_Bind(
                                                PVRDB_DB_TYPE_SIGNUP,
                                                &filter_content,
                                                res_hndl);
        if (DP_API_STATUS_OK != system_status)
        {
            PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_SIGNUP, res_hndl);
            PVR_LOG_ERROR(("Failed to bind status[%lu]", system_status));
            break;
        }

        content_property = (DBP_CONTENT_PROPERTY *)DP_Malloc(sizeof(DBP_CONTENT_PROPERTY) * prop_list_size);
        /*
         * Freeing up resources if memory allocation failed.
         */
        if (NULL == content_property)
        {
            PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_SIGNUP, res_hndl);
            break;
        }

        res_data.content_property       = content_property;
        res_data.num_of_properties      = prop_list_size;

        /*
         * Assign signup properties and allocate element.
         */
        ResetAndAssignPropertyId(prop_list, content_property, prop_list_size);

        /*
         * Read signup data and update with xsignup.
         */
        while(DP_API_STATUS_CONTINUE == PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_SIGNUP, res_hndl))
        {
            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_SIGNUP,
                                                                    res_hndl, &res_data))
            {
                system_status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_SIGNUP,&res_data, EMD_SIGNUP_PROP_AUTO_ID, (void **)&signup_id);
                if(system_status == DP_API_STATUS_OK && *signup_id != DBP_INVALID_SIGNUP_ID)
                {
                    PVRXSIGNUP_SyncSignupPropsWithXSignupProps(*signup_id, &res_data);
                }
            }
            else
            {
                PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_GetResult failed"));
            }
            ResetAndAssignPropertyId(prop_list, content_property, prop_list_size);
        }

        /*
         * Freeing up the resources
         */
        PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_SIGNUP, res_hndl);
        PVRDB_Prepared_FinalizeStmt(PVRDB_DB_TYPE_SIGNUP,
                                    SIGNUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_TO_SYNC);
    } while (FALSE);

    if(NULL != content_property)
    {
        DP_Free(content_property);
    }

    PVR_LOG_FN_EXIT (system_status);
    return system_status;
}

/* Description :
 *      Synchronize signup properties with XSignup.
 */

SYSTEM_STATUS PVRXSIGNUP_SyncSignupPropsWithXSignupProps(_in_ ULONG signup_id
                                                         , _in_ DBP_CONTENT_ELEMENT *res_data)
{
    SYSTEM_STATUS system_status;
    DBP_CONTENT_PROPERTY filter_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT filter_content = INITIALIZE_DBP_CONTENT_ELEMENT;

    PVR_DECLARE_FUNCTION("PVRXSIGNUP_SyncSignupPropsWithXSignupProps");
    PVR_LOG_FN_ENTRY();
    /*
     *  Update signup id as filter value for updating other properties with XTV.
     */
    DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_SIGNUP_PROP_AUTO_ID,
                                    signup_id, filter_content.num_of_properties);
    filter_content.content_property = &filter_property[0];

    /*
     * Update dp signup properties with xsignup properties.
     */
    system_status = PVRXSIGNUP_UpdateXSignupProperty(&filter_content, res_data);

    PVR_LOG_FN_EXIT (system_status);
    return system_status;
}

/*
 * Description:
    Funtion to check whether the given signup-id is present in xsignup
    catalog or not. Returns true if exist, false otherwise.
 */

BOOLEAN PVRXSIGNUP_IsEntryExistInXSignup(_in_ ULONG signup_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_exist = FALSE;
    XSIGNUP_HANDLE signup_handle = {0};

    PVR_DECLARE_FUNCTION("PVRXSIGNUP_IsEventExistInXSignup");
    PVR_LOG_FN_ENTRY();

    xstatus = XSIGNUP_FindById(g_signup_list_handle,&signup_handle,(XSIGNUP_ID)signup_id);
    is_exist =((XSTATUS_OK == xstatus) && (signup_handle.id == signup_id));

    PVR_LOG_FN_EXIT (is_exist);
    return is_exist;
}

/*
 * Description:
    Iterate XSignup entries and delete which are present only in xsignup database.
    valid DP signup ids and count will be passed to check against.
 */
SYSTEM_STATUS PVRXSIGNUP_DeleteInvalidXSignupEntries(_in_ ULONG *signup_ids
                                                    ,_in_ ULONG signup_id_count)
{
    XSTATUS        xstatus;
    SYSTEM_STATUS  system_status = DP_API_STATUS_NOT_OK;
    XSIGNUP_HANDLE signup_handle = {0};

    PVR_DECLARE_FUNCTION("PVRXSIGNUP_DeleteInvalidXSignupEntries");
    PVR_LOG_FN_ENTRY();

    xstatus = XSIGNUP_FindFirst(g_signup_list_handle,&signup_handle);
    while(W_XSIGNUP_NO_ITEM != xstatus && signup_handle.id != DBP_INVALID_SIGNUP_ID)
    {
        if( !(IsSignupExistInDP(signup_handle.id,signup_id_count,signup_ids)))
        {
            xstatus = XSIGNUP_LockDB(g_signup_list_handle);
            if (XSTATUS_OK == xstatus)
            {
                 xstatus = XSIGNUP_CommitDeleteItem(g_signup_list_handle, signup_handle);
                XSIGNUP_UnlockDB(g_signup_list_handle);
            }
        }
        xstatus = XSIGNUP_FindNext(g_signup_list_handle,signup_handle,&signup_handle);
    }
    // Dont use status conversion api, since it may assigned with W_XSIGNUP_NO_ITEM.
    if(XSTATUS_ERROR != xstatus)
    {
        system_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(system_status);
    return system_status;
}

/*
 * Description:
    Interface to update dp signup properties to xsignup.
 */

SYSTEM_STATUS PVRXSIGNUP_UpdateXSignupProperty(_in_ DBP_CONTENT_ELEMENT *filter_content
                                                ,_in_ DBP_CONTENT_ELEMENT *update_content)
{
    XSTATUS         xstatus;
    XSIGNUP_HANDLE  signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    ULONG           indx = 0;

    PVR_LOG_FN_ENTRY();

    do
    {
        xstatus = XSIGNUP_LockDB(g_signup_list_handle);
        if(XSTATUS_OK != xstatus)
        {
            PVR_LOG_ERROR(("Failed to lock signup db status[0x%x]", xstatus));
            break;
        }

        /*
         * Get xsignup handle to update dp property.
         */
        xstatus = GetSignupHandle(g_signup_list_handle, filter_content, &signup_handle);

        if ((XSTATUS_OK != xstatus) || (XSIGNUP_ILLEGAL_ID == signup_handle.id))
        {
            xstatus = XSIGNUP_UnlockDB(g_signup_list_handle);
            PVR_LOG_ERROR(("Failed to get signup status[0x%x]", xstatus));
            break;
        }

        /*
         * Update properties to XTV.
         */
        for (indx = 0; indx < update_content->num_of_properties; indx++)
        {
            if (DP_DB_IsXTVProperty(PVRDB_DB_TYPE_SIGNUP,
                        update_content->content_property[indx].pvr_property_id))
            {
                xstatus = UpdateXSignupProperty(g_signup_list_handle
                                                ,signup_handle
                                                ,&update_content->content_property[indx]);
                if(xstatus == XSTATUS_ERROR)
                {
                    PVR_LOG_ERROR(("Failed to update XSignup, proceed to update next prop.. prop_id[0x%x]"
                       , update_content->content_property[indx].pvr_property_id));
                }
            }
        }
        xstatus = XSIGNUP_UnlockDB(g_signup_list_handle);

    }while (FALSE);

    PVR_LOG_FN_EXIT (xstatus);
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

/*
 * Description:
 *  Retrieve signup handle for the given signup-id if exist.
 * return NULL otherwise.
 */

static XSTATUS GetSignupHandle(_in_ XSIGNUP_LIST_HANDLE signup_list_handle
                                ,_in_ DBP_CONTENT_ELEMENT *filter_content
                                ,_out_ XSIGNUP_HANDLE *signup_handle)
{
    ULONG *signup_id = NULL;
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS system_status;
    PVR_DECLARE_FUNCTION("GetSignupHandle");
    PVR_LOG_FN_ENTRY();

    system_status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_SIGNUP,filter_content, EMD_SIGNUP_PROP_AUTO_ID, (void **)&signup_id);

    if (( DP_API_STATUS_OK == system_status) && (NULL != signup_id)
         && (DBP_INVALID_SIGNUP_ID != *signup_id))
    {
        xstatus = XSIGNUP_FindById(signup_list_handle, signup_handle,((XSIGNUP_ID)*signup_id));
        PVR_LOG_INFO3(("GetSignupHandle id: %d, xstatus: %d, signup_handle->id: %d ",*signup_id, xstatus, signup_handle->id));
    }

    PVR_LOG_FN_EXIT (xstatus);
    return xstatus;
}

/*
 * Description:
    Util to check the given signup id is exist in the given list.
    Return TRUE if exist, FALSE otherwise.
 */
static BOOLEAN IsSignupExistInDP(_in_ ULONG signup_id, _in_ ULONG signup_id_count, _in_ ULONG *signup_ids)
{
    BOOLEAN is_exist = FALSE;
    ULONG count = 0;
    PVR_DECLARE_FUNCTION("DPUTIL_IsSignupExistInDP");
    PVR_LOG_FN_ENTRY();

    for(count = 0; count < signup_id_count; count++)
    {
        if(signup_ids[count] == signup_id)
        {
            is_exist = TRUE;
            break;
        }
    }

    PVR_LOG_FN_EXIT (is_exist);
    return is_exist;
}
/*
 * Description:
    Util to fill the property id.
 */

static void ResetAndAssignPropertyId(EMD_SIGNUP_PROP *prop_list,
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

/*
 * Description:
    Interface to update XSignup property.
 */

static XSTATUS UpdateXSignupProperty(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle,
                                 _in_ DBP_CONTENT_PROPERTY *property)
{
    XSTATUS             xstatus     = XSTATUS_OK;
    int                 signup_prop_id;
    PVRDB_XTV_DATATYPE  prop_type;
    XDATA              xtv_data    = {0};

    PVR_DECLARE_FUNCTION("UpdateXSignupProperty");
    PVR_LOG_FN_ENTRY();

    signup_prop_id = PVRDB_SIGNUP_XTV_PROP_ID(property->pvr_property_id);
    prop_type = PVRDB_SIGNUP_XTV_PROP_TYPE(property->pvr_property_id);

    if (E_XSIGNUP_PACK_PROP_LAST > signup_prop_id)
    {
        switch (prop_type)
        {
            case XTV_DATATYPE_NUMBER:
                xstatus = XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, signup_prop_id,
                                                (XULONG)property->property_value.integer_value);
                PVR_LOG_INFO3(("id[%d]number [val: %d]",
                    property->pvr_property_id,(XULONG)property->property_value.integer_value));
                break;
            case XTV_DATATYPE_BOOL:
                xstatus = XSIGNUP_SetPropBool(signup_list_handle, signup_handle, signup_prop_id,
                                                (XUCHAR)property->property_value.integer_value);

                PVR_LOG_INFO3(("id[%d]bool[val: %d]",
                    property->pvr_property_id,(XULONG)property->property_value.integer_value));
                break;
            case XTV_DATATYPE_STRING:
                if (NULL != (property->property_value.char_value.char_value))
                {
                    xstatus = XSIGNUP_SetPropString(signup_list_handle, signup_handle, signup_prop_id,
                                              (XUCHAR *)property->property_value.char_value.char_value);
                }
                PVR_LOG_INFO3(("id[%d]string [val: %s]",
                    property->pvr_property_id,(property->property_value.char_value.char_value != NULL)?
                    property->property_value.char_value.char_value:"NULL"));
                break;

            case XTV_DATATYPE_DATA:
                if ((0 < property->property_value.priv_value.size) &&
                    (NULL != property->property_value.priv_value.priv_value))
                {
                    xtv_data.data = property->property_value.priv_value.priv_value;
                    xtv_data.length = property->property_value.priv_value.size;
                    xstatus = XSIGNUP_SetPropData(signup_list_handle, signup_handle, signup_prop_id
                        , &xtv_data);
                }
                PVR_LOG_INFO3(("id[%d]data [val: %x]",
                    property->pvr_property_id,(property->property_value.priv_value.priv_value != NULL)?
                    property->property_value.priv_value.priv_value:"NULL"));
                break;
            default:
                xstatus = XSTATUS_ERROR;
                PVR_LOG_ERROR(("Not matchind prop type prop_type[0x%x]"
                       , prop_type));
                break;
        }
    }
    PVR_LOG_INFO1(("UpdateXSignupProperty: xstatus[0x%x] prop_type[0x%x] xtv_prop_id[0x%x]," \
                    "property->pvr_property_id[0x%x]"
                    , xstatus, prop_type, signup_prop_id,property->pvr_property_id));

    PVR_LOG_FN_EXIT (xstatus);
    return xstatus;
}

/*
 * Wrapper to set bootup synchronization in-progress state.
 */
void PVRXSIGNUP_SetDPSyncInProgress(BOOLEAN sync_in_progress)
{
    XSIGNUP_SetDPSyncInProgress(sync_in_progress);
}

/*
 * Description:
    Method to open xsignup and get a valid signup list handle.
 */
SYSTEM_STATUS PVRXSIGNUP_OpenXSignup(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PVR_DECLARE_FUNCTION("PVRXSIGNUP_OpenXSignup");
    PVR_LOG_FN_ENTRY();
    xstatus = XSIGNUP_Open(&g_signup_list_handle,(XSTRING)DP_SIGNUP_LIST_HANDLE_NAME);
    PVR_LOG_INFO3(("PVRXSIGNUP_OpenXSignup xstatus[%d]g_signup_list_handle[%x]\n"
                                                    ,xstatus,g_signup_list_handle));
    PVR_LOG_FN_EXIT (xstatus);
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

/*
 * Description:
    Method to close xsignup handle and free any resources it uses.
 */

SYSTEM_STATUS PVRXSIGNUP_CloseXSignup(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PVR_DECLARE_FUNCTION("PVRXSIGNUP_CloseXSignup");
    PVR_LOG_FN_ENTRY();

    if(XSIGNUP_LIST_ILLEGAL != g_signup_list_handle)
    {
        PVR_LOG_ERROR(("PVRXSIGNUP_CloseXSignup:Invalid handle"));
        return XSTATUS_TO_SYSTEM_STATUS(xstatus);
    }

    xstatus = XSIGNUP_LockDB(g_signup_list_handle);
    if(XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_Close(g_signup_list_handle);
        if(XSTATUS_OK != xstatus)
        {
            PVR_LOG_ERROR(("PVRXSIGNUP_CloseXSignup:Failed to close hndl[0x%x]",g_signup_list_handle));
        }
        xstatus = XSIGNUP_UnlockDB(g_signup_list_handle);
    }
    else
    {
        PVR_LOG_ERROR(("PVRXSIGNUP_CloseXSignup:Failed to get lock"));
    }

    PVR_LOG_FN_EXIT (xstatus);
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

SYSTEM_STATUS PVRXSIGNUP_ImportPrograms(void)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    XSTATUS         xstatus = XSTATUS_ERROR;
    BOOLEAN         is_unlock_xsignup = TRUE;
    SIGNUP_IMPORT_INFO  import_info = {0};
    PVR_DECLARE_FUNCTION("PVRXCTLG_ImportPrograms");

    PVR_LOG_FN_ENTRY();
    do
    {
        import_info.signup_list_handle = g_signup_list_handle;
        /* Take the lock once and finish all jobs and release it */
        xstatus = XSIGNUP_LockDB(import_info.signup_list_handle);
        if(XSTATUS_OK != xstatus)
        {
            is_unlock_xsignup = FALSE;
            PVR_LOG_FATAL(("Failed to Lock the catalog view"));
            break;
        }

        /* Get to know how many items are there in catalog first */
        xstatus = XSIGNUP_GetNumItems (import_info.signup_list_handle,
                    (XULONG *)&(import_info.num_xsignup_items));
        PVR_LOG_INFO1(("num_xsignup_items[%d]", import_info.num_xsignup_items));
        if (import_info.num_xsignup_items == 0)
        {
            PVR_LOG_INFO1(("No items to sync, hence breaking"));
            break;
        }

        /* Prepare imported item's insert statement */
        import_info.sql_stmt = PrepareImportStmt();
        if(NULL == import_info.sql_stmt)
        {
            PVR_LOG_FATAL(("Failed to Lock the catalog view"));
            break;
        }

        PVRXSIGNUP_SetDPSyncInProgress(TRUE);
        sstatus = ImportPrograms(&import_info);
        PVRXSIGNUP_SetDPSyncInProgress(FALSE);
    } while (FALSE);

    if (TRUE == is_unlock_xsignup)
    {
        xstatus = XSIGNUP_UnlockDB(g_signup_list_handle);
    }

    /* Finalize the Statement */
    DP_SQLITE3_FINALIZE(import_info.sql_stmt);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

static SYSTEM_STATUS BindValue(sqlite3_stmt *sql_stmt,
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

    PVR_DECLARE_FUNCTION("BindValue");
    PVR_LOG_FN_ENTRY();
    /* Add property values */
    prop_type = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_SIGNUP, content_property->pvr_property_id);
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
                &&((content_property->pvr_property_id== EMD_SIGNUP_PROP_SHORT_NAME)
                ||(content_property->pvr_property_id== EMD_SIGNUP_PROP_LONG_NAME)))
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
                    if (TRUE == APPBASE_FindUTF8StringPresent(string, &actual_string_len))
                    {
                        if (SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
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
                        if (SQLITE_OK != sqlite3_bind_text(sql_stmt, col_index,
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
                        PVR_LOG_ERROR(("  invalid string not in utf8/dvb Bind CHAR prop[%d], \
                                        val[%s], len[%ld], bind_indx[%d] ",content_property->pvr_property_id,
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
            /* The properties which is 64 bit field in schema but not in its client like xsignup, then it
                will become a special member. Hence those fields had to be handled like the above event_ref.
                Hence add all special properties above this and leave the only 64 bit fields to flow to else */
            DBP_XI64 *dbp_xi64 = &(content_property->property_value.dbp_xi64);

            val = (sqlite3_int64)dbp_xi64->val[1];
#ifdef ENABLE_LP64_SUPPORT
            val = (val << 32L);
#else
            val = (val << 32);
#endif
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

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

static SYSTEM_STATUS ImportMakeBindProp(SIGNUP_PROG_DATA *prog_data,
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
        switch (PVRDB_SIGNUP_SQL_PROP_TYPE(prog_data->prop))
        {
            case SQL_DATATYPE_INTEGER:
            case SQL_DATATYPE_INT:
            case SQL_DATATYPE_CHAR:
            case SQL_DATATYPE_BOOLEAN:
            {
                content_property->property_value.integer_value = *(res_prop_value->integer_value);
            }
            break;

            case SQL_DATATYPE_INT64:
            {
                content_property->property_value.dbp_xi64 = *(res_prop_value->dbp_xi64);
            }
            break;

            case SQL_DATATYPE_VARCHAR:
            {
                content_property->property_value.char_value.char_value = res_prop_value->char_value.char_value;
                APIStrLen(res_prop_value->char_value.char_value, &str_len);
                str_len++; /* 1 for NULL termination */
                PVR_LOG_INFO1(("VARCHAR: signup prop[%d] str_len[%d] max_str_val_length[%d]", prog_data->prop,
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
                PVR_LOG_INFO1(("BLOB: signup prop[%d] size[%d]", prog_data->prop, res_prop_value->priv_value.size));
                if (res_prop_value->priv_value.size >= prog_data->max_str_val_length)
                {
                    sstatus = DP_API_STATUS_NOT_OK;
                    PVR_LOG_WARN(("signup prop[%d] Suspicious size returned from catalog. Find the root cause", prog_data->prop));
                    break;
                }
            }
            break;

            default :
                PVR_LOG_WARN(("Unsupported sql signup data type!!! for signup prop[%d]", prog_data->prop));
                sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
    } while (FALSE);

    return sstatus;
}

static XSTATUS GetXTVProperty(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                              _in_ XSIGNUP_HANDLE signup_handle,
                              _in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    XSTATUS             xstatus = XSTATUS_ERROR;
    E_XSIGNUP_PROP      prop_id = E_XSIGNUP_PACK_PROP_LAST;
    PVRDB_XTV_DATATYPE  prop_type = XTV_DATATYPE_INVALID;
    XDATA               xtv_data = {0};
    XULONG              c_val = 0UL;
    XULONG              us_val = 0UL;

    PVR_DECLARE_FUNCTION("GetXTVProperty");

    if (property->pvr_property_id <= EMD_SIGNUP_PROP_MAX)
    {
        prop_type = PVRDB_SIGNUP_XTV_PROP_TYPE(property->pvr_property_id);
        prop_id = PVRDB_SIGNUP_XTV_PROP_ID(property->pvr_property_id);
        if (E_XSIGNUP_PACK_PROP_LAST != prop_id)
        {
            switch (prop_type)
            {
                case XTV_DATATYPE_NUMBER:
                    xstatus = XSIGNUP_GetPropNumber(
                                    signup_list_handle,
                                    signup_handle,
                                    prop_id,
                                    (XULONG *)property->property_value->integer_value);
                    PVR_LOG_INFO1(("Number: xstatus[0x%x] integer_value[0x%x] prop_id[%d]\n",
                        xstatus, *(property->property_value->integer_value), prop_id));
                    break;

                case XTV_DATATYPE_CHAR:
                    xstatus = XSIGNUP_GetPropNumber(
                                    signup_list_handle,
                                    signup_handle,
                                    prop_id,
                                    &c_val);
                    *(UBYTE *)(property->property_value->integer_value) = c_val;
                    PVR_LOG_INFO1(("Number: xstatus[0x%x] integer_value[0x%x] prop_id[%d]\n",
                        xstatus, *(property->property_value->integer_value), prop_id));
                    break;

                case XTV_DATATYPE_SHORT:
                    xstatus = XSIGNUP_GetPropNumber(
                                    signup_list_handle,
                                    signup_handle,
                                    prop_id,
                                    &us_val);
                    *(USHORT *)(property->property_value->integer_value) = us_val;
                    PVR_LOG_INFO1(("Number: xstatus[0x%x] integer_value[0x%x] prop_id[%d]\n",
                        xstatus, *(property->property_value->integer_value), prop_id));
                    break;

                case XTV_DATATYPE_BOOL:
                    xstatus = XSIGNUP_GetPropBool(
                                    signup_list_handle,
                                    signup_handle,
                                    prop_id,
                                    (XBOOL *)property->property_value->integer_value);
                    PVR_LOG_INFO1(("BOOL: prop_id[%d] integer_value[0x%x]",
                        prop_id, *(property->property_value->integer_value)));
                    break;

                case XTV_DATATYPE_STRING:
                    xstatus = XSIGNUP_GetPropString(
                                    signup_list_handle,
                                    signup_handle,
                                    prop_id,
                                    (XUCHAR *)property->property_value->char_value.char_value);
                    break;

                case XTV_DATATYPE_DATA:
                    xtv_data.data = property->property_value->priv_value.priv_value;
                    xtv_data.length = property->property_value->priv_value.size;
                    xstatus = XSIGNUP_GetPropData(
                                signup_list_handle,
                                signup_handle,
                                prop_id,
                                &xtv_data);
                    property->property_value->priv_value.size = xtv_data.length;
                    break;

                case XTV_DATATYPE_XI64:
                default:
                    break;
            }
        }
    }

    PVR_LOG_INFO1(("prop_id[%d] prop_type[%d] pvr_property_id[%d]",
        prop_id,
        prop_type,
        property->pvr_property_id));

    PVR_LOG_INFO1(("xstatus[0x%x] prop_type[0x%x] prop_id[%d]", xstatus, prop_type, prop_id));

    return xstatus;
}

static SYSTEM_STATUS GetXsignupProperty(_in_ SIGNUP_IMPORT_INFO *import_info,
                                        _in_ SIGNUP_PROG_DATA *prog_data,
                                        _in_out_ DBP_CONTENT_RESULT_PROPERTY *property,
                                        _out_ BOOLEAN *is_acquired)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("GetXsignupProperty");
    if (property != NULL)
    {
        *is_acquired = FALSE;
        xstatus = GetXTVProperty(import_info->signup_list_handle,
                                    prog_data->signup_handle, property);
        if (XSTATUS_OK == xstatus)
        {
            *is_acquired = TRUE;
        }
        else if (XSTATUS_NOT_INITIALIZED == xstatus)
        {
            xstatus = XSTATUS_OK;
        }

        PVR_LOG_INFO1(("xstatus[0x%x]", xstatus));
    }

    PVR_LOG_FN_EXIT(xstatus);
    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

static SYSTEM_STATUS HandleBlobPropertiesForImport(SIGNUP_PROG_DATA *prog_data,
                                        DBP_CONTENT_RES_PROP_VALUE *res_prop_value)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    PVR_DECLARE_FUNCTION("HandleBlobPropertiesForImport");

    /* Data properties have to be handled specially to allocate output structure/blob item */
    memset(prog_data->str_val, 0, prog_data->max_str_val_length);
    switch(prog_data->prop)
    {
        case EMD_SIGNUP_PROP_PRIV_DATA_RAM:
        {
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XSIGNUP_PRIV_RAM_SIZE;
        }
        break;

        case EMD_SIGNUP_PROP_PRIV_DATA_DISK:
        {
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = XSIGNUP_PRIV_DISK_SIZE;
        }
        break;

        case EMD_SIGNUP_PROP_MANREC_LOCATOR:
        {
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = SIGNUP_XLOCATOR_SIZE;
        }
        break;

        case EMD_SIGNUP_PROP_MANREC_REOCCUR:
        {
            res_prop_value->priv_value.priv_value = prog_data->str_val;
            res_prop_value->priv_value.size = 4; /* In XTV it is hardcoded, possibly expose one const from xtv and use it here */
        }
        break;

        default:
            sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_WARN(("Data blob is not properly mapped for this signup prop[%d]!!!",
                prog_data->prop));
        break;
    }

    return sstatus;
}

static SYSTEM_STATUS ImportGetPropFromXSignup(SIGNUP_IMPORT_INFO *import_info,
                                                SIGNUP_PROG_DATA *prog_data,
                                                SIGNUP_PROP_VAL *prop_val,
                                                DBP_CONTENT_RESULT_PROPERTY *res_prop,
                                                BOOLEAN *is_acquired)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_OK;
    PVRDB_XTV_DATATYPE          prop_type = XTV_DATATYPE_INVALID;
    DBP_CONTENT_RES_PROP_VALUE  *res_prop_value = NULL;

    PVR_DECLARE_FUNCTION("ImportGetPropFromXSignup");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* Read from xsignup and fill the value here */
        prop_type = PVRDB_SIGNUP_XTV_PROP_TYPE(prog_data->prop);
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
            sstatus = HandleBlobPropertiesForImport(prog_data, res_prop_value);
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_INFO1(("Unsupported XTV prop for this signup prop[%d]", prog_data->prop));
            break;
        }

        if (DP_API_STATUS_OK == sstatus)
        {
            sstatus = GetXsignupProperty(import_info, prog_data, res_prop, is_acquired);
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/* Checking whether the property is feature specific and that feature is not supported by the project.
 * Returns TRUE - if property belongs to particular feature and it is not supported by project
 & Returns FALSE - if properties are generic and belongs to particular feature supported by project
 */
static BOOLEAN IsFeatureSpecificXTVProperty(EMD_SIGNUP_PROP prop)
{
    BOOLEAN is_feature_specific = FALSE;

    switch(prop)
    {
        /* Check whether some props are feature specific in signup and if means add it here
            under appropriate FDs, make sure to expose that FD via data_provider makefile
            also */
#ifndef ENABLE_SYNC_AND_GO
        case EMD_SIGNUP_PROP_IS_TRANSCODE:
        case EMD_SIGNUP_PROP_TRANSCODE_PROFILES:
        case EMD_SIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD:
        case EMD_SIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL:
            is_feature_specific = TRUE;
            break;
#endif

        default:
            break;
    }

    return is_feature_specific;
}

static SYSTEM_STATUS ImportProperty(SIGNUP_IMPORT_INFO *import_info, SIGNUP_PROG_DATA *prog_data)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_OK;
    DBP_CONTENT_RES_PROP_VALUE  res_prop_value = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_RESULT_PROPERTY res_prop = INITIALIZE_DBP_CONTENT_RESULT_PROPERTY;
    DBP_CONTENT_PROPERTY        content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    PVRDB_XTV_DATATYPE          prop_type = XTV_DATATYPE_INVALID;
    E_XSIGNUP_PROP              xtv_prop = E_XSIGNUP_PACK_PROP_LAST;
    SIGNUP_PROP_VAL             prop_val;
    BOOLEAN                     is_acquired = FALSE;

    PVR_DECLARE_FUNCTION("ImportProperty");
    PVR_LOG_FN_ENTRY();

    do
    {
        memset(&prop_val, 0, sizeof(SIGNUP_PROP_VAL));
        res_prop.pvr_property_id = prog_data->prop;
        res_prop.property_value = &res_prop_value;

        prop_type = PVRDB_SIGNUP_XTV_PROP_TYPE(prog_data->prop);
        xtv_prop = PVRDB_SIGNUP_XTV_PROP_ID(prog_data->prop);

        /* Sync with XDB is non xtv property to be populated */
        if (EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB == prog_data->prop)
        {
            prop_val.int_val = TRUE;
            res_prop.property_value->integer_value = &prop_val.int_val;
        }
        /* Ignore rest of non xtv properties*/
        else if ((XCATALOG_PROP_ILLEGAL == xtv_prop)|| (E_XSIGNUP_PACK_PROP_LAST == xtv_prop) ||
                 (XTV_DATATYPE_INVALID == prop_type))
        {
            PVR_LOG_INFO3(("Ignoring non catalog property - %lu xtv_prop:0x%x", prog_data->prop,xtv_prop));
            break;
        }
        else /* Importing xtv property */
        {
            /* Checks whether property is feature-specific and that feature not supported by project */
            if (TRUE == IsFeatureSpecificXTVProperty(res_prop.pvr_property_id))
            {
                PVR_LOG_INFO1(("signup prop[%d] is not supported by project, so import from XTV not required",
                    prog_data->prop));
                break;
            }

            sstatus = ImportGetPropFromXSignup(import_info, prog_data, &prop_val, &res_prop, &is_acquired);
        }

        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_WARN(("BindValues abandoned, reason getting xtv prop failed - prop %lu", prog_data->prop));
            break;
        }
        else if (FALSE == is_acquired)
        {
            PVR_LOG_WARN(("BindValues abandoned, reason xtv don't have any value in it - prop %lu", prog_data->prop));
            break;
        }

        sstatus = ImportMakeBindProp(prog_data, res_prop.property_value, &content_property);

        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_WARN(("BindValues abandoned, reason binding prop failed"));
            break;
        }

        sstatus = BindValue(import_info->sql_stmt, prog_data->col_index, &content_property);

        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("BindValues Failed sstatus[0x%x]", sstatus));
            break;
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}


static SYSTEM_STATUS ImportProperties(SIGNUP_IMPORT_INFO *import_info, SIGNUP_PROG_DATA *prog_data)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    ULONG           max_props = (ULONG)EMD_SIGNUP_PROP_MAX;
    ULONG           prop = 0;
    PVR_DECLARE_FUNCTION("ImportProperties");

    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("max_props[%d]", max_props));
    prog_data->col_index = 0;
    /* Loop through all the properties of signup */
    for (prop = 0 ; prop < max_props; prop++)
    {
        /* col_index should always start from 1 in sqlite */
        prog_data->col_index++;
        prog_data->prop = (EMD_SIGNUP_PROP)prop;
        sstatus |= ImportProperty(import_info, prog_data);
    }

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

static SYSTEM_STATUS ImportProgram(SIGNUP_IMPORT_INFO *import_info, SIGNUP_PROG_DATA *prog_data)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    PVR_DECLARE_FUNCTION("ImportProgram");

    PVR_LOG_FN_ENTRY();
    do
    {
        PVR_LOG_INFO1(("id[%d] row[%d]", prog_data->signup_handle.id,
            prog_data->signup_handle.row));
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

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

static SYSTEM_STATUS ImportPrograms(SIGNUP_IMPORT_INFO *import_info)
{
    SYSTEM_STATUS       sstatus = DP_API_STATUS_OK;
    XSTATUS             xstatus = XSTATUS_OK;
    ULONG               prog_index = 0;
    SIGNUP_PROG_DATA    prog_data = {{0, 0}, 0, 0, NULL, 0};
    PVR_DECLARE_FUNCTION("ImportPrograms");

    PVR_LOG_FN_ENTRY();
    do
    {
        prog_data.max_str_val_length = PVR_QUERY_SIZE_1024;
        /* This memory is commonly used for both string and data properties. */
        if (NULL == (prog_data.str_val = (UBYTE *)DP_Malloc(prog_data.max_str_val_length)))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("Memory unavailable to create string output"));
            break;
        }

        /* Loop through one by one programs from catalog */
        xstatus = XSIGNUP_FindFirst(g_signup_list_handle,
                    &prog_data.signup_handle);
        while ((prog_index < import_info->num_xsignup_items)
            && (xstatus == XSTATUS_OK))
        {
            sstatus = ImportProgram(import_info, &prog_data);
            xstatus = XSIGNUP_FindNext(g_signup_list_handle,
                        prog_data.signup_handle, &prog_data.signup_handle);
            prog_index++;
        }

        if (NULL != prog_data.str_val)
        {
            DP_Free(prog_data.str_val);
        }
    } while(FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/* Prepare the insert statement string for importing */
static ULONG PrepareImportSqlQuery(UBYTE *sql_query)
{
    ULONG   query_length = 0;
    ULONG   indx = 0;
    ULONG   num_props = 0;
    UBYTE*  columnName = NULL;
    PVR_DECLARE_FUNCTION("PrepareImportSqlQuery");

    PVR_LOG_FN_ENTRY();
    /* Form Query */
    query_length += sprintf((char *)(sql_query + query_length), SQL_INSERT_INTO TABLE_SIGNUP);
    query_length += sprintf((char *)(sql_query + query_length), SQL_OPEN_PARENTHESIS);
    /* Get the total number of columns in signup */
    num_props = (ULONG)EMD_SIGNUP_PROP_MAX;

    /* Add property strings */
    for (indx = 0; indx < num_props; indx++)
    {
        columnName = DP_DB_GetPropertyName(PVRDB_DB_TYPE_SIGNUP, indx);
        if(NULL != columnName)
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s,",columnName);
        }
    }

    /* To remove the last comma */
    query_length--;
    sql_query[query_length] = '\0';

    query_length += sprintf((char *)(sql_query + query_length), SQL_CLOSE_PARENTHESIS " VALUES ");
    query_length += sprintf((char *)(sql_query + query_length), SQL_OPEN_PARENTHESIS);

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
static sqlite3_stmt* PrepareImportStmt(void)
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
        db_handle = SIGNUPDB_GetDBHandle();
        if (NULL == db_handle)
        {
            PVR_LOG_FATAL(("PVRDB_GetDBHandle failed for mode DVR_SYSTEM_MODE_PVR"));
            break;
        }

        /* Prepares the statement string */
        query_length = PrepareImportSqlQuery(sql_query);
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

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS DeleteIfSeriesTranscodeExistsForSignUp(
                                                _in_ ULONG signup_id)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP            pvr_property_id = EMD_SIGNUP_PROP_IS_TRANSCODE;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    USHORT is_transcode = 0;
    DBP_CONTENT_REQUEST req = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_PROPERTY dbp_content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG prop_id = 0;

    PVR_DECLARE_FUNCTION("HandleXTVDatatypeProperty");
    PVR_LOG_FN_ENTRY();

    do
    {
        content_request.db_type = PVRDB_DB_TYPE_SIGNUP;
        content_request.content_req_prop.num_props = 1U;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id;
        content_request.num_of_req_results = 1U;

        filter_content_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_SIGNUP_PROP_AUTO_ID,
            signup_id, filter_content_element.num_of_properties);

        ppvr_result_prop.integer_value = (unsigned long *)&is_transcode;
        content_result.content_res_props = &ppvr_result_prop;

        if (DP_API_STATUS_OK != (status = SIGNUPQUERY_GetContent(
                                        &content_request,&content_result)))
        {
            PVR_LOG_FATAL(("SignupGetContentPrepared failed"));
            break;
        }

        if (is_transcode)
        {
            req.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
            req.source = CATALOG_SOURCE_PLANNER;
            req.filter_content.content_property = &dbp_content_property[0];
            status = DP_DB_GetPrimaryPropIDFromTableType(
                PVRDB_DB_TYPE_TRANS_SIGNUP, signup_id,&prop_id);
            if(status == DP_API_STATUS_OK)
            {
                DBP_UPDATE_INT_CONTENT_PROP(req.filter_content.content_property,
                                            prop_id,
                                            signup_id,
                                            req.filter_content.num_of_properties);

                PVR_LOG_INFO1(("DBP_DeleteProgram: calling DBP_DeleteTranscodeContent id[0x%x]", signup_id));
                status = DBP_DeleteContentEx(&req);
            }
            if(status != DP_API_STATUS_OK)
            {
                PVR_LOG_ERROR(("PVRQUERY_DeleteSignup failed for Trans SignUp[0x%x]",status));
                break;
            }
        }
    }while(FALSE);

    PVR_LOG_FN_EXIT (status);
    return status;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

