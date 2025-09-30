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
*  Description         :  Interface to provide Utitlity for DB access         *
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

/* Internal Includes */
#include "dp_internal.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "db_util.h"
#include "pvr_internal.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "signup_util.h"
#include "dp_db_util.h"
#include "pvr_prepared_query.h"

#ifdef PPVR_SERIES_SUPPORTED
static USHORT SignupFormatContentValues(_in_ DBP_DB_TYPE db_type,
                    _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element,
                                _in_ UBYTE *sql_query);
static USHORT SignupFormatContentColumns(_in_ DBP_DB_TYPE db_type,
                    _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element,
                    _in_ UBYTE *sql_query);

static SYSTEM_STATUS SignupGetContentPrepared(_in_ ULONG auto_id,
                                        _in_ DBP_SIGNUP_CONTENT_REQUEST *content_request,
                                        _out_ DBP_CONTENT_RESULT *content_result);
static SYSTEM_STATUS HandleXTVDatatypeProperty( PVRDB_XTV_DATATYPE type,
                                DBP_CONTENT_RES_PROP_VALUE *content_res_props,
                                DP_CONTENT_PROPERTY_VALUE *property_value);

static USHORT SignupFormatContentColumns(_in_ DBP_DB_TYPE db_type,
                            _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element,
                            _in_ UBYTE *sql_query)
{
    ULONG   indx = 0;
    USHORT  query_length = 0;
    PVR_DECLARE_FUNCTION("SignupFormatContentColumns");

    /* Add property strings */
    for (indx = 0; indx < update_content_element->num_of_properties; indx++)
    {
        /* Add property name */
        query_length += sprintf((char *)(sql_query + query_length), "%s,",
            DP_DB_GetPropertyName(db_type, update_content_element->content_property[indx].pvr_property_id));
    }

    PVR_LOG_INFO3(("SignupFormatContentColumns : query[%s] Length [%d]", sql_query, strlen((char *)sql_query)));
    /* To remove the last comma */
    query_length--;
    sql_query[query_length] = '\0';

    return query_length;
}

static USHORT SignupFormatContentValues(_in_ DBP_DB_TYPE db_type,
                                _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element,
                    _in_ UBYTE *sql_query)
{
    ULONG       indx = 0;
    USHORT      query_length = 0;
    PVRDB_SQL_DATATYPE prop_type = SQL_DATATYPE_NONE;

    PVR_DECLARE_FUNCTION("SignupFormatContentValues");

    /* Add property strings */
    for (indx = 0; indx < update_content_element->num_of_properties; indx++)
    {
        /* Add property values */
        prop_type = DP_DB_GetSQLDataType(db_type,
                        update_content_element->content_property[indx].pvr_property_id);

        switch(prop_type)
        {
            case SQL_DATATYPE_INTEGER:
            case SQL_DATATYPE_INT:
            case SQL_DATATYPE_CHAR:
            {
                query_length += sprintf((char *)(sql_query + query_length), "%lu,",
                    update_content_element->content_property[indx].property_value.integer_value);
            }
            break;

            case SQL_DATATYPE_VARCHAR:
            {
                /*
                 * (length+1) is needed because of prototype necessities of snprintf, ref man pages for help
                 * 1:NULL, 3:,'' and strlen
                 */
                sqlite3_snprintf(
                    /* (length+1) is needed because of prototype necessities of snprintf, ref man pages for help */
                    (update_content_element->content_property[indx].property_value.char_value.length + 1) + 3,
                    (char *)(sql_query + query_length), "'%q',",
                    update_content_element->content_property[indx].property_value.char_value.char_value);

                query_length += strlen((char *)(sql_query + query_length));
            }
            break;

            case SQL_DATATYPE_INT64:
            default:
                PVR_LOG_FATAL(("SignupFormatContentValues : SQL_DATATYPE_NONE  prop_type[%u] query[%s] Length [%d]",
                    prop_type, sql_query, strlen((char *)sql_query)));
                break;
        }
    }

    PVR_LOG_INFO1(("SignupFormatContentValues : query[%s] Length [%d]", sql_query, strlen((char *)sql_query)));

    /* To remove the last comma */
    query_length--;
    sql_query[query_length] = '\0';

    return query_length;
}

static SYSTEM_STATUS SignupGetContentPrepared(_in_ ULONG auto_id,
                                        _in_ DBP_SIGNUP_CONTENT_REQUEST *content_request,
                                        _out_ DBP_CONTENT_RESULT *content_result)
{
    #define FILTER_PARAMS_FOR_SYNC  1
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    ULONG           cnt = 0;
    void            *res_hndl = NULL;
    EMD_PLANNER_PROP                prog_id_index = INITIALIZE_EMD_PLANNER_PROP;
    PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx = 0;
    DBP_CONTENT_ELEMENT     filter_content = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[FILTER_PARAMS_FOR_SYNC]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    *content_property = NULL;
    PVRDB_XTV_DATATYPE xtv_datatype = XTV_DATATYPE_INVALID;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    PVRDB_SQL_DATATYPE sql_datatype = SQL_DATATYPE_NONE;
#endif

    PVR_DECLARE_FUNCTION("SignupGetContentPrepared");

#ifdef PPVR_SERIES_SUPPORTED
    if (PVRDB_DB_TYPE_SIGNUP == content_request->db_type)
    {
        stmt_idx = SIGNUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_BY_AUTO_ID;
        prog_id_index = EMD_SIGNUP_PROP_AUTO_ID;
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == content_request->db_type)
    {
        stmt_idx = TRANS_SIGNUPDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID;
        prog_id_index = EMD_TRANS_SIGNUP_PROP_TRANS_ID;
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif /* PPVR_SERIES_SUPPORTED */

    do
    {
        sstatus = PVRDB_Prepared_Stmt_GetHandle(
                        content_request->db_type,
                        stmt_idx,
                        &res_hndl);

        if ((DP_API_STATUS_OK != sstatus) || (NULL == res_hndl))
        {
            PVR_LOG_ERROR(("failed to get stmt, system_status[%lu]", sstatus));
            break;
        }

        filter_content.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop,
                                    prog_id_index,
                                    auto_id,
                                    filter_content.num_of_properties);
        sstatus = PVRDB_Prepared_Stmt_Bind(
                                            content_request->db_type,
                                            &filter_content,
                                            res_hndl);
        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_ERROR(("Failed to bind status[%lu]", sstatus));
            break;
        }

        content_property = (DBP_CONTENT_PROPERTY *)DP_Malloc(
                                sizeof(DBP_CONTENT_PROPERTY) *
                                content_request->content_req_prop.num_props);
        /*
         * Freeing up resources if memory allocation failed.
         */
        if (NULL == content_property)
        {
            PVR_LOG_ERROR(("Failed to allocate mem for content_property size[%d]",
                (sizeof(DBP_CONTENT_PROPERTY) *
                                content_request->content_req_prop.num_props)));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        res_data.content_property = content_property;
        res_data.num_of_properties = content_request->content_req_prop.num_props;
        for (cnt = 0; cnt < res_data.num_of_properties; cnt++)
        {
            content_property[cnt].pvr_property_id =
                content_request->content_req_prop.prop_id_list[cnt];
        }

        if (DP_API_STATUS_CONTINUE != PVRDB_Prepared_Stmt_Step(content_request->db_type, res_hndl))
        {
            PVR_LOG_INFO1(("SignupGetContentPrepared: step didnt fetch results"));
            sstatus = DP_API_STATUS_OK;
            break;
        }

        if (DP_API_STATUS_OK != PVRDB_Prepared_Stmt_GetResult(content_request->db_type,
                                                                res_hndl,
                                                                &res_data))
        {
            PVR_LOG_ERROR(("SignupGetContentPrepared: get result failed"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        for (cnt = 0; cnt < res_data.num_of_properties; cnt++)
        {
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            if (PVRDB_DB_TYPE_TRANS_SIGNUP == content_request->db_type)
            {
                sql_datatype = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_TRANS_SIGNUP,
                        content_property[cnt].pvr_property_id);

               if(DP_API_STATUS_OK != (sstatus = DP_DB_ConvertSqlToXtvDataType(
                    sql_datatype, &xtv_datatype)))
                {
                    PVR_LOG_ERROR(("DP_DB_ConvertSqlToXtvDataType : \
                            type[%d] not supported",sql_datatype));
                    break;
                }
            }
            else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
            {
                xtv_datatype = DP_DB_GetXTVDataType(PVRDB_DB_TYPE_SIGNUP,
                        content_property[cnt].pvr_property_id);
            }
            sstatus = HandleXTVDatatypeProperty( xtv_datatype,
                                    &content_result->content_res_props[cnt],
                                    &content_property[cnt].property_value);
        }
    } while (FALSE);

    if (NULL != res_hndl)
    {
        PVRDB_Prepared_Stmt_DestroyResultHndl(content_request->db_type, res_hndl);
    }

    if (NULL != content_property)
    {
        DP_FREE(content_property);
    }

    return sstatus;
}

SYSTEM_STATUS SIGNUPQUERY_GetContent(_in_ DBP_SIGNUP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    ULONG           *auto_id = NULL;
    EMD_PLANNER_PROP  pvr_property_id = INITIALIZE_EMD_PLANNER_PROP;

    PVR_DECLARE_FUNCTION("DBP_SignupGetContent");

    do
    {
        if((content_request == NULL) || (content_result == NULL))
        {
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            PVR_LOG_ERROR(("DBP_SignupGetContent: Invalid parameter[0x%x]", sstatus));
            break;
        }

        sstatus = DP_DB_GetPrimaryPropIDFromTableType(content_request->db_type,
            DBP_PROG_ID_PLANNER_OFFSET,(ULONG *)&pvr_property_id);

        PVR_LOG_INFO1(("DP_DB_GetPrimaryPropIDFromTableType with db_type[%d] returned sstatus = 0x%x",content_request->db_type,sstatus));
        if(sstatus == DP_API_STATUS_OK)
        {
            sstatus = PVRQUERY_GetContentPropValue(content_request->db_type,
                                            &(content_request->filter_content),
                                                pvr_property_id,
                                            (void **)&auto_id);

        if ((1 == content_request->filter_content.num_of_properties) && (NULL != auto_id))
        {
            PVR_LOG_INFO1(("DBP_SignupGetContent: auto_id[%d]", *auto_id));
            sstatus = SignupGetContentPrepared(*auto_id,
                                                content_request,
                                                content_result);
        }
        else
        {
                sstatus = PVRQUERY_GetContent(content_request, content_result);
            }
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

SYSTEM_STATUS PVRQUERY_SignupAddContent(_in_ DBP_DB_TYPE db_type,
                                    _in_ DBP_SIGNUP_CONTENT_ELEMENT *content_element)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    sqlite3         *db_handle = NULL;
    UBYTE   *err = 0;
    UBYTE   *sql_query = 0;
    int     sql_status = SQLITE_OK;
    USHORT  query_length = 0;
    BOOLEAN is_access_acquired = FALSE;
    ULONG           cnt = 0;
    DVR_SYSTEM_MODE mode = DBP_GetCurrentSystemMode();

    PVR_DECLARE_FUNCTION("PVRQUERY_SignupAddContent");

    do
    {
        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(db_type, DBC_DB_ACCESS_TYPE_WRITE))
        {
            PVR_LOG_FATAL(("PVRQUERY_SignupAddContent : Write DB Lock failed"));
            break;
        }

        is_access_acquired = TRUE;
        if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
        {
            PVR_LOG_FATAL(("Memory unavailable to create query"));
            break;
        }

        query_length += sprintf((char *)(sql_query + query_length), "INSERT INTO %s ", DP_DB_GetTableName(db_type));

        /* Form Query */
        /* Get first program info and update cols only once */
        query_length += sprintf((char *)(sql_query + query_length), "(");
        query_length += SignupFormatContentColumns(db_type, content_element, sql_query + query_length);
        query_length += sprintf((char *)(sql_query + query_length), ") VALUES ");

        query_length += sprintf((char *)(sql_query + query_length), "(");
        query_length += SignupFormatContentValues(db_type, content_element, sql_query + query_length);
        query_length += sprintf((char *)(sql_query + query_length), ");");

        /* Execute Query */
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

    if (is_access_acquired == TRUE)
    {
        DP_DB_ReleaseDBAccess(db_type, DBC_DB_ACCESS_TYPE_WRITE);
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    return status;
}

SYSTEM_STATUS PVRQUERY_RestoreLastSignupIdFromDB(DBP_DB_TYPE db_type)
{
    int     status = SQLITE_ERROR;
    sqlite3 *db_handle = PVRDB_SIGNUP_HNDL;
    UBYTE   *err_msg = 0;
    ULONG   last_signup_id = DBP_INVALID_PROGRAM_ID;
    UBYTE   sql_query[PVR_QUERY_SIZE_128] = {0};
    ULONG prop_id = 0;
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRQUERY_RestoreLastSignupIdFromDB");

    sstatus = DP_DB_GetPrimaryPropIDFromTableType(db_type,DBP_PROG_ID_PLANNER_OFFSET,&prop_id);
    if ((db_handle) && (sstatus == DP_API_STATUS_OK))
    {
        PVR_LOG_INFO1(("db_handle[%p]", db_handle));

        sprintf((char *)&sql_query, SQL_SELECT SQL_MAX "(%s)" SQL_FROM "%s" ,
                                    DP_DB_GetPropertyName(db_type, prop_id),
                                    DP_DB_GetTableName(db_type));

        status = sqlite3_exec(db_handle, (char *)&sql_query, (void *)GetTableCount,
                                &last_signup_id, (char **)&err_msg);

        if(status == SQLITE_OK)
        {
            if(db_type == PVRDB_DB_TYPE_SIGNUP)
            {
                SIGNUPUTIL_SetLastSignupId(last_signup_id);
            }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            else if(db_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
            {
                if(last_signup_id == DBP_INVALID_PROGRAM_ID)
                {
                    last_signup_id = DBP_TRANS_ID_TRANSCODE_OFFSET;
                }
                SIGNUPUTIL_SetLastTransSignupId(last_signup_id);
            }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        }

        PVR_LOG_INFO1(("PVRQUERY_RestoreLastSignupIdFromDB: sqlite3_exec: status[%d] "
            "sql_query[%s] Err[%s] last_signup_id[%lu]", status, (char *)&sql_query, err_msg, last_signup_id));
        if (err_msg)
        {
            sqlite3_free(err_msg);
        }

        sstatus = SQL_STATUS_TO_SYSTEM_STATUS(status);
    }
    else
    {
        PVR_LOG_FATAL(("DB file handle is unavailable"));
    }

    return sstatus;
}

SYSTEM_STATUS PVRQUERY_DeleteSignup(_in_ ULONG signup_id)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int     sql_status = SQLITE_OK;
    sqlite3 *db_handle = PVRDB_SIGNUP_HNDL;
    UBYTE   *err = 0;
    UBYTE   sql_query[PVR_QUERY_SIZE_128] = {0};
    USHORT  query_length = 0;
    BOOLEAN is_access_acquired = FALSE;

    PVR_DECLARE_FUNCTION("PVRQUERY_DeleteSignup");

    do
    {
        if (NULL == db_handle)
        {
            PVR_LOG_FATAL(("PVRQUERY_DeleteSignup:DB file handle is unavailable"));
            break;
        }

        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_SIGNUP, DBC_DB_ACCESS_TYPE_DELETE))
        {
            PVR_LOG_FATAL(("PVRQUERY_DeleteSignup:Delete DB Lock failed"));
            break;
        }

        is_access_acquired = TRUE;
        /* Form query */
        query_length += sprintf((char *)(sql_query + query_length), "DELETE FROM " TABLE_SIGNUP SQL_WHERE);
        query_length += sprintf((char *)(sql_query + query_length),
                                    (char *)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_AUTO_ID));
        query_length += sprintf((char *)(sql_query + query_length), " IN (");
        query_length += sprintf((char *)(sql_query + query_length), "%lu", signup_id);
        query_length += sprintf((char *)(sql_query + query_length), ")");

        /* Exe query */
        sql_status = sqlite3_exec(db_handle, (char *)&sql_query, (void *)NULL, NULL, (char **)&err);
        if (err)
        {
            sqlite3_free(err);
            err = NULL;
        }

        db_handle = SIGNUPDB_GetBackupDBHandle();
        if (NULL == db_handle)
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("Backup DB file handle is unavailable"));
            break;
        }

        /* Exec query */
        sql_status |= sqlite3_exec(db_handle, (char *)&sql_query, (void *)NULL, NULL, (char **)&err);
        PVR_LOG_INFO1(("Backup DB sqlite3_exec: status[%d] Err[%s]", status, err));
        if (err != NULL)
        {
            sqlite3_free(err);
            err = NULL;
        }

        status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

        PVR_LOG_INFO1(("PVRQUERY_DeleteSignup: sqlite3_exec: status[%d] "
                "sql_query[%s] Err[%s]", status, sql_query, err));
    } while (FALSE);

    if (is_access_acquired == TRUE)
    {
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_SIGNUP, DBC_DB_ACCESS_TYPE_DELETE);
    }

    PVR_LOG_INFO1(("PVRQUERY_DeleteSignup: status[%d] ", status));

    return status;
}

SYSTEM_STATUS PVRQUERY_SignupUpdateContent(_in_ DBP_DB_TYPE db_type,
                         _in_ DBP_SIGNUP_CONTENT_ELEMENT *filter_content_element,
                         _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    int      sql_step_status = SQLITE_OK;
    ULONG    *auto_id = NULL;
    DBP_CONTENT_ELEMENT     filter = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    ULONG prop_id = DBP_INVALID_PROGRAM_ID;

    PVR_DECLARE_FUNCTION("PVRQUERY_SignupUpdateContent");

    do
    {
        if (0 == update_content_element->num_of_properties)
        {
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        sstatus = DP_DB_GetPrimaryPropIDFromTableType(db_type,DBP_PROG_ID_PLANNER_OFFSET,&prop_id);
        if(sstatus != DP_API_STATUS_OK)
        {
            PVR_LOG_FATAL(("Invalid params"));
            break;
        }

        sstatus = PVRQUERY_GetContentPropValue(db_type,
                                            filter_content_element,
                                            prop_id,
                                            (void **)&auto_id);

        if ((1 == filter_content_element->num_of_properties) && (NULL != auto_id))
        {
            /* if filter is only program id, then use the prepared statement to update the properties */
            filter.num_of_properties = 1;
            filter.content_property = &content_property;
            content_property.pvr_property_id = prop_id;
            content_property.property_value.integer_value = *auto_id;
            /* Update the content with the list of properties */
            sstatus = PVRPREPAREDQUERY_UpdateProps(db_type,
                                                    &filter,
                                                    update_content_element,
                                                    &sql_step_status);
            PVR_LOG_INFO1(("sqlite3_exec: sstatus[%d] sql_step_status[%d]",
                                            sstatus, sql_step_status));
        }
        /* if filter either not only program id or no program id at all use exec as of now */
        else
        {
            /* Check if sql_step_status can be used here */
            sstatus = PVRQUERY_UpdateDVRContentExec(filter_content_element,
                                                    update_content_element,
                                                    db_type);
        }

    } while (FALSE);

    PVR_LOG_INFO1(("sqlite3_exec: status[%d] ", sstatus));
    return sstatus;
}

static SYSTEM_STATUS HandleXTVDatatypeProperty( PVRDB_XTV_DATATYPE type,
                                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props,
                                _in_ DP_CONTENT_PROPERTY_VALUE *property_value)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    unsigned long length = 0;

    PVR_DECLARE_FUNCTION("HandleXTVDatatypeProperty");
    PVR_LOG_FN_ENTRY();

    switch(type)
    {
        case XTV_DATATYPE_LONG:
        case XTV_DATATYPE_NUMBER:
        case XTV_DATATYPE_SHORT:
        case XTV_DATATYPE_BOOL:
        case XTV_DATATYPE_CHAR:
        {
            *(content_res_props->integer_value) =
                    property_value->integer_value;
            sstatus = DP_API_STATUS_OK;
            break;
        }
        case XTV_DATATYPE_STRING:
        {
            if (NULL != property_value->char_value.char_value)
            {
                length = property_value->char_value.length;
                if (length >
                    (content_res_props->char_value.length - 1))
                {
                    length = content_res_props->char_value.length - 1;
                }

                memcpy((void *)content_res_props->char_value.char_value,
                    property_value->char_value.char_value,
                    length);
                content_res_props->char_value.char_value[length] = 0;
                content_res_props->char_value.length = length;
            }
            sstatus = DP_API_STATUS_OK;
            break;
        }
        case XTV_DATATYPE_DATA:
        {
            if (NULL != property_value->priv_value.priv_value)
            {
                /* For DATA properties we are expecting equal to or more than the
                    expected result size, since trunction may result into problems
                    as DATA can be of some structures */
                if (property_value->priv_value.size <=
                    content_res_props->priv_value.size)
                {
                    memcpy((void *)content_res_props->priv_value.priv_value,
                        property_value->priv_value.priv_value,
                        property_value->priv_value.size);
                    content_res_props->priv_value.size = property_value->priv_value.size;
                }
            }
            sstatus = DP_API_STATUS_OK;
            break;
        }
        default:
        {
            PVR_LOG_INFO1(("HandleXTVDatatypeProperty : type[%d] not supported",type));
            break;
        }
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

#else
SYSTEM_STATUS PVRQUERY_DeleteSignup(_in_ ULONG signup_id)
{
    return DP_API_STATUS_NOT_OK;
}
#endif /* PPVR_SERIES_SUPPORTED */

