/******************************************************************************
*           Copyright (c) 2006       : CISCO
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PVR XTV Interface
*  Task/Module Name    :  Utility Module for X37 catalog update
*  File Name           :  pvr_xtvutil.c
*  Author              :
*  Originated          :
*
*  Description         :  Interfaces for Property and Program updates between XTV/Recorder
                          and PVR DB

 - Create the session( 1 session shall have N programs, 1 programs shall have N properties)
 - Update Session will allocate memory for PVR_MAX_XTV_PROG_ID programs and PVR_MAX_XTV_PROPERTY
   properties for each program in ReAllocateContentElement().
   i.e.,(PVR_MAX_XTV_PROG_ID * PVR_MAX_XTV_PROPERTY)
 - DeAllocateContentElement() will free the allocated memory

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
#include "locator.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "signup_util.h"
#include "dp_db_util.h"

#ifdef PPVR_SERIES_SUPPORTED

extern PVR_SESSION_INFO g_pvr_session_info[PVR_MAX_SESSIONS];

/***************************************/
/* static function decleration-start   */
/***************************************/
static BOOLEAN GetPropertyFromSignupContentElement(_in_ DBP_SIGNUP_CONTENT_ELEMENT *content_element,
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _out_ XUCHAR *indx);
static void ExtractSessionSignupGetContentEx(_in_ DBP_DB_TYPE db_type,
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_SIGNUP_CONTENT_PROPERTY *content_property);
static void ExtractSessionSignupGetContent(_in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_SIGNUP_CONTENT_PROPERTY *content_property);
static void PrepareSessionSignupGetContentFromDB(_in_ DBP_DB_TYPE db_type,
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props);
static void PrepareGetContentFromSignupDB(
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static void ExtractSessionTransSignupGetContent(_in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_SIGNUP_CONTENT_PROPERTY *content_property);
static void PrepareGetContentFromTransSignupDB(
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

/***************************************/
/* static function decleration-end     */
/***************************************/

/***************************************/
/* static function definition-start    */
/***************************************/

static BOOLEAN GetPropertyFromSignupContentElement(_in_ DBP_SIGNUP_CONTENT_ELEMENT *content_element,
                                                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                                                _out_ XUCHAR *indx)
{
    BOOLEAN found = FALSE;
    XUCHAR  dp_count = 0;

    for (dp_count = 0; dp_count < content_element->num_of_properties; dp_count++)
    {
        /* If already added overwrite values in existing memory */
        if (content_element->content_property[dp_count].pvr_property_id == dbp_prop_id)
        {
            *indx = dp_count;
            found = TRUE;
            break;
        }
    }

    return found;
}

static void ExtractSessionSignupGetContentEx(_in_ DBP_DB_TYPE db_type,
                    _in_ EMD_SIGNUP_PROP dbp_prop_id,
                    _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                    _out_ DBP_SIGNUP_CONTENT_PROPERTY *content_property)
{
    PVR_DECLARE_FUNCTION("ExtractSessionSignupGetContentEx");

    if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        ExtractSessionSignupGetContent(dbp_prop_id, prop_list, content_property);
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        ExtractSessionTransSignupGetContent(dbp_prop_id, prop_list, content_property);
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

    return ;
}

static void ExtractSessionSignupGetContent(_in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_SIGNUP_CONTENT_PROPERTY *content_property)
{
    PVR_DECLARE_FUNCTION("ExtractSessionSignupGetContent");

    switch (PVRDB_SIGNUP_XTV_PROP_TYPE(dbp_prop_id))
    {
        case XTV_DATATYPE_LONG:
        case XTV_DATATYPE_NUMBER:
        case XTV_DATATYPE_SHORT:
        case XTV_DATATYPE_BOOL:
            prop_list->property_value.integer_value =
                content_property->property_value.integer_value;
            break;

        /* for char, string, data, XTV should allocate memory under private_value only
            as char_value doesnt have length field */
        case XTV_DATATYPE_CHAR:
        case XTV_DATATYPE_STRING:
            memcpy(prop_list->property_value.priv_value.priv_value,
                content_property->property_value.char_value.char_value,
                content_property->property_value.char_value.length);
            break;

        case XTV_DATATYPE_DATA:
            memcpy(prop_list->property_value.priv_value.priv_value,
                content_property->property_value.priv_value.priv_value,
                content_property->property_value.priv_value.size);
            prop_list->property_value.priv_value.size =
                content_property->property_value.priv_value.size;
            break;

        case XTV_DATATYPE_XI64:
        default:
            PVR_LOG_INFO1(("ExtractSessionSignupGetContent: not supported one"));
            break;
    }
}

static void PrepareSessionSignupGetContentFromDB(_in_ DBP_DB_TYPE db_type,
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props)
{
    PVR_DECLARE_FUNCTION("PrepareSessionSignupGetContentFromDB");

    if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        PrepareGetContentFromSignupDB(dbp_prop_id, prop_list, content_res_props);
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        PrepareGetContentFromTransSignupDB(dbp_prop_id, prop_list, content_res_props);
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

    return ;
}

static void PrepareGetContentFromSignupDB(
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props)
{
    PVR_DECLARE_FUNCTION("PrepareGetContentFromSignupDB");

    switch (PVRDB_SIGNUP_XTV_PROP_TYPE(dbp_prop_id))
    {
        case XTV_DATATYPE_LONG:
        case XTV_DATATYPE_NUMBER:
        case XTV_DATATYPE_SHORT:
        case XTV_DATATYPE_BOOL:
            content_res_props->integer_value =
                &(prop_list->property_value.integer_value);
            break;

        /* for char, string, data, XTV should allocate memory under private_value only
            as char_value doesnt have length field */
        case XTV_DATATYPE_CHAR:
        case XTV_DATATYPE_STRING:
            content_res_props->char_value.char_value =
                prop_list->property_value.priv_value.priv_value;
            content_res_props->char_value.length =
                prop_list->property_value.priv_value.size;
            break;

        case XTV_DATATYPE_DATA:
            content_res_props->priv_value.priv_value =
                prop_list->property_value.priv_value.priv_value;
            content_res_props->priv_value.size =
                prop_list->property_value.priv_value.size;
            break;

        case XTV_DATATYPE_XI64:
        default:
            PVR_LOG_INFO1(("PrepareGetContentFromSignupDB: not supported one"));
            break;
    }
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static void ExtractSessionTransSignupGetContent(_in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_SIGNUP_CONTENT_PROPERTY *content_property)
{
    PVR_DECLARE_FUNCTION("ExtractSessionTransSignupGetContent");

    switch (PVRDB_TRANS_SIGNUP_SQL_PROP_TYPE(dbp_prop_id))
    {
        case SQL_DATATYPE_INTEGER:
        case SQL_DATATYPE_INT:
        case SQL_DATATYPE_BIGINT:
        case SQL_DATATYPE_BOOLEAN:
            prop_list->property_value.integer_value =
                content_property->property_value.integer_value;
            break;

        /* for char, string, data, XTV should allocate memory under private_value only
            as char_value doesnt have length field */
        case SQL_DATATYPE_CHAR:
        case SQL_DATATYPE_VARCHAR:
            memcpy(prop_list->property_value.priv_value.priv_value,
                content_property->property_value.char_value.char_value,
                content_property->property_value.char_value.length);
            break;

        case SQL_DATATYPE_BLOB:
            memcpy(prop_list->property_value.priv_value.priv_value,
                content_property->property_value.priv_value.priv_value,
                content_property->property_value.priv_value.size);
            prop_list->property_value.priv_value.size =
                content_property->property_value.priv_value.size;
            break;

        case SQL_DATATYPE_INT64:
        default:
            PVR_LOG_INFO1(("ExtractSessionTransSignupGetContent: not supported one"));
            break;
    }
}

static void PrepareGetContentFromTransSignupDB(
                _in_ EMD_SIGNUP_PROP dbp_prop_id,
                _in_ DBP_XTV_CONTENT_PROPERTY *prop_list,
                _out_ DBP_CONTENT_RES_PROP_VALUE *content_res_props)
{
    PVR_DECLARE_FUNCTION("PrepareGetContentFromTransSignupDB");

    switch (PVRDB_TRANS_SIGNUP_SQL_PROP_TYPE(dbp_prop_id))
    {
        case SQL_DATATYPE_INTEGER:
        case SQL_DATATYPE_INT:
        case SQL_DATATYPE_BIGINT:
        case SQL_DATATYPE_BOOLEAN:
            content_res_props->integer_value =
                &(prop_list->property_value.integer_value);
            break;

        /* for char, string, data, XTV should allocate memory under private_value only
            as char_value doesnt have length field */
        case SQL_DATATYPE_CHAR:
        case SQL_DATATYPE_VARCHAR:
            content_res_props->char_value.char_value =
                prop_list->property_value.priv_value.priv_value;
            content_res_props->char_value.length =
                prop_list->property_value.priv_value.size;
            break;

        case SQL_DATATYPE_BLOB:
            content_res_props->priv_value.priv_value =
                prop_list->property_value.priv_value.priv_value;
            content_res_props->priv_value.size =
                prop_list->property_value.priv_value.size;
            break;

        case SQL_DATATYPE_INT64:
        default:
            PVR_LOG_INFO1(("PrepareGetContentFromTransSignupDB: not supported one"));
            break;
    }
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

/***************************************/
/* static function definition-end      */
/***************************************/

/***************************************/
/* external function definition-start  */
/***************************************/

XSTATUS DBP_SessionSignupGetContent(_in_ XULONG session_handle,
                                            _in_ XULONG signup_id,
                                            _in_ XUCHAR *filter,
                                            _in_out_ XULONG *num_of_content_element,
                                            _in_out_ DBP_XTV_CONTENT_ELEMENT *content_element)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   cnt = 0;
    ULONG   cnt1 = 0;
    UBYTE   slot = PVR_MAX_SESSIONS;
    XUCHAR  indx = 0;
    BOOLEAN acquire_from_db = FALSE;
    DBP_DB_TYPE     db_type = PVRDB_DB_TYPE_SIGNUP;
    EMD_SIGNUP_PROP dbp_prop_id = EMD_SIGNUP_PROP_MAX;
    DBP_SIGNUP_CONTENT_REQUEST content_request = INITIALIZE_DBP_SIGNUP_CONTENT_REQUEST;
    EMD_SIGNUP_PROP  prop_id_list[PVR_MAX_XTV_PROPERTY] = {0};
    DBP_CONTENT_RESULT content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  *content_res_props = NULL;
    PROG_CONTENT_ELEMENT        *prg_content_element = NULL;
    ULONG prop_id_list_cnt = 0;
    DP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;

    PVR_DECLARE_FUNCTION("DBP_SessionSignupGetContent");

    PVR_LOG_INFO1(("DBP_SessionSignupGetContent: ENTRY"));
    do
    {
        if ((DBP_INVALID_SESSION_HANDLE != session_handle) && (DBP_INVALID_SIGNUP_ID != signup_id))
        {
            slot = DBP_GET_SLOT_INDEX_FROM_SESSION_HANDLE(session_handle);
            db_type = g_pvr_session_info[slot].db_type;
            PVR_LOG_INFO1(("DBP_SessionSignupGetContent: slot[%d] db_type[%d] signup_id[%d] no_of_ids[%d]",
                slot, db_type, signup_id, g_pvr_session_info[slot].no_of_ids));
            for (cnt = 0; cnt < g_pvr_session_info[slot].no_of_ids; cnt++)
            {
                if (g_pvr_session_info[slot].prg_content_element[cnt].prog_id == signup_id)
                {
                    PVR_LOG_INFO1(("DBP_SessionSignupGetContent: signup_id[%d]",
                        g_pvr_session_info[slot].prg_content_element[cnt].prog_id));
                    prg_content_element = &(g_pvr_session_info[slot].prg_content_element[cnt]);
                    break;
                }
            }
        }

        if (filter)
        {
            /* As prop id list is same irrespective of number of available result rows. Hence
                populate this only once and which will be used for all result rows */
            for (prop_id_list_cnt = 0; prop_id_list_cnt < content_element[0].num_of_properties; prop_id_list_cnt++)
            {
                prop_id_list[prop_id_list_cnt] = DP_DB_GetPropertyID(db_type,
                    content_element->content_property[prop_id_list_cnt].pvr_property_id);
            }

            if (NULL == (content_res_props = (DBP_CONTENT_RES_PROP_VALUE *)DP_Malloc(
                            prop_id_list_cnt * (*num_of_content_element) * sizeof(DBP_CONTENT_RES_PROP_VALUE))))
            {
                status = DP_API_STATUS_NO_MEMORY;
                PVR_LOG_FATAL(("DBP_SessionSignupGetContent: Memory unavailable to create result array"));
                break;
            }
            else
            {
                memset(content_res_props, 0x00,
                    (prop_id_list_cnt * (*num_of_content_element) * sizeof(DBP_CONTENT_RES_PROP_VALUE)));
            }

            for (cnt1 = 0; cnt1 < *num_of_content_element; cnt1++)
            {
                for (cnt = 0; cnt < content_element[cnt1].num_of_properties; cnt++)
                {
                    /* content_res_props[] is offset using the below math, because
                        of content_res_props[] is a linear array for all the available
                        number of result rows' properties */
                    PrepareSessionSignupGetContentFromDB(db_type, prop_id_list[cnt],
                                    &(content_element[cnt1].content_property[cnt]),
                                    &(content_res_props[(prop_id_list_cnt * cnt1) + cnt]));
                }
            }

            acquire_from_db = TRUE;
        }
        else
        {
            PVR_LOG_INFO1(("DBP_SessionSignupGetContent: numprops[%d]", content_element[0].num_of_properties));
            if (NULL == (content_res_props = (DBP_CONTENT_RES_PROP_VALUE *)DP_Malloc(
                            PVR_MAX_XTV_PROPERTY * sizeof(DBP_CONTENT_RES_PROP_VALUE))))
            {
                status = DP_API_STATUS_NO_MEMORY;
                PVR_LOG_FATAL(("DBP_SessionSignupGetContent: 1 Memory unavailable to create result array"));
                break;
            }
            else
            {
                memset(content_res_props, 0x00,
                    (PVR_MAX_XTV_PROPERTY * sizeof(DBP_CONTENT_RES_PROP_VALUE)));
            }

            for (cnt = 0; cnt < content_element[0].num_of_properties; cnt++)
            {
                PVR_LOG_INFO1(("DBP_SessionSignupGetContent: 1 no_of_ids[%d]",
                    g_pvr_session_info[slot].no_of_ids));
                dbp_prop_id = DP_DB_GetPropertyID(db_type,
                    content_element[0].content_property[cnt].pvr_property_id);
                if ((DBP_INVALID_SESSION_HANDLE != session_handle)
                        && (g_pvr_session_info[slot].no_of_ids !=0)
                        && (NULL != prg_content_element)
                        && (TRUE == GetPropertyFromSignupContentElement(
                                &(prg_content_element->content_element),
                                dbp_prop_id, &indx)))
                {
                    PVR_LOG_INFO1(("DBP_SessionSignupGetContent: 2"));

                    ExtractSessionSignupGetContentEx(db_type, dbp_prop_id,
                                    &(content_element[0].content_property[cnt]),
                                    &(prg_content_element->content_element.content_property[indx]));
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    PVR_LOG_INFO1(("DBP_SessionSignupGetContent: 3"));
                    acquire_from_db = TRUE;
                    prop_id_list[prop_id_list_cnt] = dbp_prop_id;
                    PrepareSessionSignupGetContentFromDB(db_type, dbp_prop_id,
                                    &(content_element[0].content_property[cnt]),
                                    &(content_res_props[prop_id_list_cnt]));
                    prop_id_list_cnt++;
                }
            }
        }

        if (TRUE == acquire_from_db)
        {
            PVR_LOG_INFO1(("DBP_SessionSignupGetContent: 4"));
            if (NULL != filter)
            {
                content_request.filter_str = (UBYTE *)filter;
            }
            else /* This will be removed once xtv adds metadata along with signup id insertion */
            {
                content_request.filter_str = NULL;
                content_request.filter_content.num_of_properties = 1;
                content_request.filter_content.content_property = &content_property;

                status = DP_DB_GetPrimaryPropIDFromTableType(db_type,signup_id,&(content_property.pvr_property_id));
                if(status != DP_API_STATUS_OK)
                {
                    PVR_LOG_FATAL(("Invalid params"));
                    break;
                }

                content_property.property_value.integer_value = signup_id;
            }

            content_request.db_type = db_type;
            content_request.num_of_req_results = *num_of_content_element;
            content_request.content_req_prop.prop_id_list = (ULONG *)prop_id_list;
            content_request.content_req_prop.num_props = prop_id_list_cnt;
            content_result.content_res_props = content_res_props;
            PVR_LOG_INFO1(("DBP_SessionSignupGetContent: may be a prob if it is null[%p]",
            content_res_props[0].integer_value));
            status = DBP_GetContent(&content_request, &content_result);
            *num_of_content_element = content_result.total_available_results;
            xstatus = SYSTEM_STATUS_TO_XSTATUS(status);
            PVR_LOG_INFO1(("DBP_SessionSignupGetContent: acquire_from_db is TRUE results[%d]", *num_of_content_element));
        }
    } while (FALSE);

    if (NULL != content_res_props)
    {
        DP_Free(content_res_props);
    }

    PVR_LOG_INFO1(("DBP_SessionSignupGetContent: xstatus[%d] status[0x%x]", xstatus, status));
    return xstatus;
}

XUCHAR *DBP_GetSignupPropertyName(XULONG property_id)
{
    UBYTE *name = NULL;
    EMD_SIGNUP_PROP dbp_prop_id = EMD_SIGNUP_PROP_MAX;
    PVR_DECLARE_FUNCTION("DBP_GetSignupPropertyName");

    PVR_LOG_INFO1(("DBP_GetSignupPropertyName: property_id[%d]", property_id));
    dbp_prop_id = SIGNUPDB_GetSignupPvrPropertyID(property_id);
    PVR_LOG_INFO1(("DBP_GetSignupPropertyName: dbp_prop_id[%d]", dbp_prop_id));
    if (dbp_prop_id != EMD_SIGNUP_PROP_MAX)
    {
        name = PVRDB_SIGNUP_PROPERTY_NAME(dbp_prop_id);
    }

    PVR_LOG_INFO1(("DBP_GetSignupPropertyName: name[%s]", ((name == NULL)? "NULL" : name)));
    return (XUCHAR *)name;
}

XULONG DBP_SignupFormatWhereQuery(_in_ DBP_XTV_WHERE_PROP *where_prop, _out_ XUCHAR *query)
{
    DBP_SIGNUP_CONTENT_ELEMENT  filter_content_element;
    DBP_SIGNUP_CONTENT_PROPERTY content_property;
    PVRDB_SQL_DATATYPE  prop_type = SQL_DATATYPE_NONE;
    XULONG  length = 0;
    PVR_DECLARE_FUNCTION("DBP_SignupFormatWhereQuery");

    PVR_LOG_INFO1(("DBP_SignupFormatWhereQuery: ENTRY"));
    if (NULL != where_prop)
    {
        filter_content_element.num_of_properties = 1;
        filter_content_element.content_property = &content_property;
        content_property.pvr_property_id = SIGNUPDB_GetSignupPvrPropertyID(where_prop->property_id);
        prop_type = PVRDB_SIGNUP_SQL_PROP_TYPE(content_property.pvr_property_id);
        switch(prop_type)
        {
            case SQL_DATATYPE_INTEGER:
            case SQL_DATATYPE_INT:
            case SQL_DATATYPE_CHAR:
            {
                content_property.property_value.integer_value = where_prop->data.integer_value;
            }
            break;

            case SQL_DATATYPE_VARCHAR:
            {
                content_property.property_value.char_value.char_value = (UBYTE *)where_prop->data.char_value;
                content_property.property_value.char_value.length = strlen((char *)(where_prop->data.char_value));
            }
            break;

            default:
                PVR_LOG_INFO1(("DBP_SignupFormatWhereQuery : NOT SUPPORTED !!!!"));
                break;
        }

        length = PVRQUERY_FormatContentQuery(PVRDB_DB_TYPE_SIGNUP, &filter_content_element,
                (UBYTE *)(query + length),
                (UBYTE *)SQL_EQUALS,                      //Defaults to =
                (UBYTE *)SQL_AND,                         //Defaults to AND
                FORMAT_CONTENT_TYPE_WHERE);
        PVR_LOG_INFO1(("DBP_SignupFormatWhereQuery: length[%d] query[%s]",
            length, query));
    }

    return length;
}

/***************************************/
/* external function definition-end    */
/***************************************/

#else /* Stubs for signup */
XSTATUS DBP_SessionSignupGetContent(_in_ XULONG session_handle,
                                            _in_ XULONG signup_id,
                                            _in_ XUCHAR *filter,
                                            _in_out_ XULONG *num_of_content_element,
                                            _in_out_ DBP_XTV_CONTENT_ELEMENT *content_element)
{
    return XSTATUS_ERROR;
}
XUCHAR *DBP_GetSignupPropertyName(XULONG property_id)
{
    return XSTATUS_ERROR;
}
XULONG DBP_SignupFormatWhereQuery(_in_ DBP_XTV_WHERE_PROP *where_prop, _out_ XUCHAR *query)
{
    return XSTATUS_ERROR;
}

#endif /* PPVR_SERIES_SUPPORTED */

