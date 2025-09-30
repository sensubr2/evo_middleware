/*****************************************************************************
*  Copyright (c) Synamedia Limited
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Data Provider Packer Service
*  File Name           : dpp_service_api.c
*  Author              : Mazahir Andaleeb
*  Creation Date       : 04-Aug-2015
*
*  Description         : This module is resposible for exposing service db APIs to be used by other middleware components.
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"

/* CMCF Includes */
#include "system_common.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Intramodule includes */
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_log.h"
#include "pkr_db.h"
#include "dpp_service_api.h"
#include "dp_internal.h"
#include "dp_common.h"

/*AppEngine includes*/
#include "service_internal.h"
#include "appbase.h"

#define DVB_PREFIX_STRING "dvb://"

#define SQL_STMT_SERV_GET_TRIPLET_FROM_SERVICE_KEY "SELECT s_Servicetriplet \
                                    FROM SERVICE WHERE s_ServiceKey = %lu "

#define EXTRACT_CHANNEL_URI(params) (ULONG)(params&0xFFFFL),\
                                (ULONG)((params>>16)&0xFFFFL),\
                                (ULONG)((params>>32)&0xFFFFL)

typedef struct _DPP_SQL_LCN_LIST_
{
    USHORT count;
    BOOLEAN error;
    USHORT *lcn_list;
}DPP_SQL_LCN_LIST;

static int GetLCNAsClbk(void *pArg, int argc, char **argv, char **azColName);
static int GetServiceIDFromLCNAsClbk(void *pArg, int argc, char **argv, char **azColName);
static int GetServiceTripletAsServiceIDFromLCNAsClbk(void *pArg, int argc, char **argv, char **azColName);
static unsigned long long ConvertStringToUnsignedLongLongInt(char *str);
static int GetDVBRefFromServiceClbk(void *pArg, int argc, char **argv,
                                                        char **azColName);

SYSTEM_STATUS DPPService_API_GetLCNListFromServiceTripletStringList(_in_ UBYTE **dvb_service_list,
                                                                    _in_ USHORT service_list_count,
                                                                    _out_ USHORT * lcn_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *sql_stmt = NULL;
    UBYTE *service_triplet_sql_stmt = NULL;
    USHORT array_index = 0;
    sqlite3 *service_db_handle = NULL;
    DPP_SQL_LCN_LIST list = {0};
    ULONG network_id = 0;
    ULONG ts_id = 0;
    ULONG svc_id = 0;
    USHORT service_triplet_query_cnt = 0;
    DP_DECLARE_FUNCTION("DPPService_API_GetLCNListFromServiceTripletStringList");
    DP_LOG_FN_ENTRY();

    if( (dvb_service_list != NULL) && (lcn_list != NULL) )
    {
        sql_stmt = (UBYTE*)DP_Malloc(MAX_SQL_QUERY_SIZE);
        service_triplet_sql_stmt = (UBYTE*)DP_Malloc(MAX_SQL_QUERY_SIZE);
        if( (sql_stmt == NULL) || (service_triplet_sql_stmt == NULL) )
        {
           DP_LOG_ERROR(("DP_Malloc failed !! size[%d]", MAX_SQL_QUERY_SIZE));
           status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            for(array_index = 0; array_index < service_list_count; array_index++)
            {
                if(dvb_service_list[array_index] != NULL)
                {
                    if( sscanf((const char *)dvb_service_list[array_index], "dvb://%x.%x.%x",
                                    (unsigned int *)&(network_id), (unsigned int *)&(ts_id), (unsigned int *)&(svc_id)) != 3)
                    {
                        DP_LOG_ERROR(("DVB URL not in expected format !!!!! "));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    else
                    {
                        if(array_index)
                            service_triplet_query_cnt += sprintf((char *)service_triplet_sql_stmt+service_triplet_query_cnt,",");
                        service_triplet_query_cnt += sprintf((char *)service_triplet_sql_stmt+service_triplet_query_cnt, " %llu ",
                                DP_GET_SERVICE_TRIPLET(network_id, ts_id, svc_id));
                    }
                }
                else
                {
                    DP_LOG_ERROR(("DVB URL NULL at index [%d] !!!!! ", array_index));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            if(status == DP_API_STATUS_OK)
            {
                sprintf((char *)sql_stmt, (const char *)DPP_GET_LCN_FROM_DVB_TRIPLET_STATEMENT, (char*)service_triplet_sql_stmt);
                DP_LOG_INFO1(("SQL Statement [%s]", sql_stmt));
                status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE,
                                            DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
                if ((status == DP_API_STATUS_OK) || (status == DP_API_STATUS_NEW_DB_HANDLE))
                {
                     list.count = 0;
                     list.error = FALSE;
                     list.lcn_list = lcn_list;
                     if (SQLITE_OK != sqlite3_exec(service_db_handle,
                                                               (const char *)sql_stmt,
                                                               GetLCNAsClbk,
                                                               (void *)&list,
                                                               NULL))
                    {
                        DP_LOG_ERROR(("sqlite3_exec failed %s ", sqlite3_errmsg(service_db_handle)));
                        status = DP_API_STATUS_NOT_OK;
                    }
                    else if(list.error == TRUE)
                    {
                        DP_LOG_ERROR(("Failed in DB !!"));
                        status = DP_API_STATUS_NOT_OK;
                    }
                    if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                                                DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
                    {
                        DP_LOG_ERROR(("Failed to release DB access"));
                        status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        status = DP_API_STATUS_OK;
                        DP_LOG_INFO1(("Released dbaccess successfully!!!!\n"));
                    }
                }
                else
                {
                    DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
                    status = DP_API_STATUS_NOT_OK;
                }
            }
            DP_Free(service_triplet_sql_stmt);
            service_triplet_sql_stmt = NULL;
            DP_Free(sql_stmt);
            sql_stmt = NULL;
        }
    }
    else
    {
        DP_LOG_ERROR(("Invalid params !!!!!!!"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetLCNByServiceID(char* service_id,
                                               USHORT *pseudo_ch)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    UBYTE *sql_stmt = NULL;
    DPP_SQL_LCN_LIST lcn_list = {0};
    UBYTE *service_id_list[1] = {0};

    DP_DECLARE_FUNCTION("DPPService_API_GetLCNByServiceID");
    DP_LOG_FN_ENTRY();

    do
    {
        if (NULL == pseudo_ch || NULL == service_id)
        {
            DP_LOG_ERROR(("NULL params"));
            break;
        }

        if (0 == strncmp(service_id, DVB_PREFIX_STRING, strlen(DVB_PREFIX_STRING)))
        {
            service_id_list[0] = (UBYTE *)service_id;
            status = DPPService_API_GetLCNListFromServiceTripletStringList(service_id_list, 1, pseudo_ch);
            break;
        }
        /* TODO DBC_IBSI should be added latter*/
        status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE,
                                DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
        if ((status != DP_API_STATUS_OK) && (status != DP_API_STATUS_NEW_DB_HANDLE))
        {
            DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
            break;
        }

        if (NULL != (sql_stmt = (UBYTE*)DP_Malloc(MAX_SQL_QUERY_SIZE)))
        {
            memset(sql_stmt, 0, MAX_SQL_QUERY_SIZE);
            snprintf((char *)sql_stmt, MAX_SQL_QUERY_SIZE, (const char *)DPP_GET_LCN_FROM_SERVICE_ID_STATEMENT, (char*)service_id);

            lcn_list.count = 0;
            lcn_list.error = FALSE;
            lcn_list.lcn_list = pseudo_ch;

            if (SQLITE_OK == sqlite3_exec(service_db_handle,
                                                                       (const char *)sql_stmt,
                                                                       GetLCNAsClbk,
                                                                       (void *)&lcn_list,
                                                                       NULL))
            {
                if ((lcn_list.error == FALSE && lcn_list.count > 0))
                {
                    status = DP_API_STATUS_OK;
                }
            }
            DP_Free(sql_stmt);
            sql_stmt = NULL;
        }

        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
    }while (0);

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetLCNByServiceKey(char* service_id,
                                               USHORT *pseudo_ch)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    UBYTE *sql_stmt = NULL;
    DPP_SQL_LCN_LIST lcn_list = {0};
    UBYTE *service_id_list[1] = {0};

    DP_DECLARE_FUNCTION("DPPService_API_GetLCNByServiceKey");
    DP_LOG_FN_ENTRY();

    do
    {
        if (NULL == pseudo_ch || NULL == service_id)
        {
            DP_LOG_ERROR(("NULL params"));
            break;
        }

#ifdef ENABLE_IBSI_SUPPORT
        status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#else
        status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#endif
        if ((status != DP_API_STATUS_OK) && (status != DP_API_STATUS_NEW_DB_HANDLE))
        {
            DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
            break;
        }

        if (NULL != (sql_stmt = (UBYTE*)DP_Malloc(MAX_SQL_QUERY_SIZE)))
        {
            memset(sql_stmt, 0, MAX_SQL_QUERY_SIZE);
            snprintf((char *)sql_stmt, MAX_SQL_QUERY_SIZE, (const char *)DPP_GET_LCN_FROM_SERVICE_KEY_STATEMENT, (char*)service_id);

            lcn_list.count = 0;
            lcn_list.error = FALSE;
            lcn_list.lcn_list = pseudo_ch;

            if (SQLITE_OK != sqlite3_exec(service_db_handle,
                                         (const char *)sql_stmt,
                                         GetLCNAsClbk,
                                         (void *)&lcn_list,
                                         NULL))
            {
                DP_LOG_ERROR(("sqlite3_exec failed %s ", sqlite3_errmsg(service_db_handle)));
                status = DP_API_STATUS_NOT_OK;
            }
            else if (lcn_list.count == 0)
            {
                DP_LOG_ERROR(("no record found for pseudo_ch [%lu]", pseudo_ch));
                status = DP_API_STATUS_NO_DATA;
            }
            else
            {
                status = DP_API_STATUS_OK;
            }

            DP_Free(sql_stmt);
            sql_stmt = NULL;
        }

#ifdef ENABLE_IBSI_SUPPORT
        if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
#else
        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
#endif
    }while (0);

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetServiceIDByLCN(USHORT pseudo_ch,
                                               char* service_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    UBYTE *sql_stmt = NULL;

    DP_DECLARE_FUNCTION("DPPService_API_GetServiceIDByLCN");
    DP_LOG_FN_ENTRY();

    do
    {
        if (NULL == service_id)
        {
            break;
        }

        sql_stmt = (UBYTE*)DP_Malloc(MAX_SQL_QUERY_SIZE);
        if (NULL == sql_stmt)
        {
            DP_LOG_ERROR(("DP_Malloc failed !! size[%d]", MAX_SQL_QUERY_SIZE));
            break;
        }

#ifdef ENABLE_IBSI_SUPPORT
        status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#else
        status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#endif
        if ((status != DP_API_STATUS_OK) && (status != DP_API_STATUS_NEW_DB_HANDLE))
        {
            DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
            break;
        }

        memset(sql_stmt, 0, MAX_SQL_QUERY_SIZE);
        snprintf((char *)sql_stmt, MAX_SQL_QUERY_SIZE, (const char *)DPP_GET_SERVICE_ID_FROM_LCN_STATEMENT, pseudo_ch);

        if (SQLITE_OK == sqlite3_exec(service_db_handle,
                                                                   (const char *)sql_stmt,
                                                                   GetServiceIDFromLCNAsClbk,
                                                                   (void *)service_id,
                                                                   NULL))
        {
            if (service_id[0] == 0)
            {
                memset(sql_stmt, 0, MAX_SQL_QUERY_SIZE);
                snprintf((char *)sql_stmt, MAX_SQL_QUERY_SIZE, (const char *)DPP_GET_DVB_TRIPLET_FROM_LCN_STATEMENT, pseudo_ch);

                if (SQLITE_OK == sqlite3_exec(service_db_handle,
                                                                           (const char *)sql_stmt,
                                                                           GetServiceTripletAsServiceIDFromLCNAsClbk,
                                                                           (void *)service_id,
                                                                           NULL))
                {
                    status = DP_API_STATUS_OK;
                }
            }
            else
            {
                status = DP_API_STATUS_OK;
            }
        }
#ifdef ENABLE_IBSI_SUPPORT
        if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
#else
        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
#endif
    } while (0);

    if (NULL != sql_stmt)
    {
        DP_Free(sql_stmt);
        sql_stmt = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetDVBRefByLCN(USHORT pseudo_ch,
                                               DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    UBYTE *sql_stmt = NULL;

    DP_DECLARE_FUNCTION("DPPService_API_GetServiceIDByLCN");
    DP_LOG_FN_ENTRY();

    do
    {
        if (NULL == event_ref)
        {
            break;
        }

        sql_stmt = (UBYTE*)DP_Malloc(MAX_SQL_QUERY_SIZE);
        if (NULL == sql_stmt)
        {
            DP_LOG_ERROR(("DP_Malloc failed !! size[%d]", MAX_SQL_QUERY_SIZE));
            break;
        }

        event_ref->original_network_id = 0;
        event_ref->transport_stream_id = 0;
        event_ref->service_id = 0;

#ifdef ENABLE_IBSI_SUPPORT
        status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#else
        status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#endif
        if ((status != DP_API_STATUS_OK) && (status != DP_API_STATUS_NEW_DB_HANDLE))
        {
            DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
            break;
        }

        memset_s((void*)sql_stmt, MAX_SQL_QUERY_SIZE, 0, MAX_SQL_QUERY_SIZE);
        snprintf((char *)sql_stmt, MAX_SQL_QUERY_SIZE, (const char *)DPP_GET_DVB_TRIPLET_FROM_LCN_STATEMENT, pseudo_ch);

        if (SQLITE_OK != sqlite3_exec(service_db_handle,
                                                   (const char *)sql_stmt,
                                                   GetDVBRefFromServiceClbk,
                                                   (void *)event_ref,
                                                   NULL))
        {
            DP_LOG_ERROR(("sqlite3_exec failed %s ", sqlite3_errmsg(service_db_handle)));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            status = DP_API_STATUS_OK;
        }

#ifdef ENABLE_IBSI_SUPPORT
        if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
#else
        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
#endif
    } while (0);

    if (NULL != sql_stmt)
    {
        DP_Free(sql_stmt);
        sql_stmt = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetDVBRefBySerivceKey( ULONG service_key,
                                                    DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    int32_t sqlite_status = SQLITE_ERROR;
    UBYTE sql_stmt[MAX_SQL_QUERY_SIZE] = "";

    DP_DECLARE_FUNCTION("DPPService_API_GetDVBREFBySerivceKey");
    DP_LOG_FN_ENTRY();

    if (!event_ref)
    {
        DP_LOG_ERROR(("DPPService_API_GetDVBREFBySerivceKey invalid params.."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    event_ref->original_network_id = 0;
    event_ref->transport_stream_id = 0;
    event_ref->service_id = 0;

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#else
    status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#endif
    if ((status != DP_API_STATUS_OK) &&
        (status != DP_API_STATUS_NEW_DB_HANDLE))
    {
        DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
    }
    else
    {
        status = DP_API_STATUS_NOT_OK;
        snprintf((char *)sql_stmt, MAX_SQL_QUERY_SIZE,
        (const char *)SQL_STMT_SERV_GET_TRIPLET_FROM_SERVICE_KEY, service_key);

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(service_db_handle,
                                       (const char *)sql_stmt,
                                       GetDVBRefFromServiceClbk,
                                       (void *)event_ref,
                                       NULL)))
        {
            DP_LOG_ERROR(("sqlite3_exec failed sqlite status[%d]...", sqlite_status));
        }
        else if (event_ref->service_id == 0)
        {
            DP_LOG_ERROR(("no record found for service_key[%lu]", service_key));
        }
        else
        {
            status = DP_API_STATUS_OK;
        }

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
#else
        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
#endif
        {
            DP_LOG_ERROR(("Failed to release DB access"));
            status = DP_API_STATUS_NOT_OK;
        }
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetServiceKeyByLCN( USHORT lcn,
                                                   char *service_key)
{
    const char* sql_stmt =  "SELECT s_LCN,s_ServiceKey from SERVICE WHERE (:1 == s_LCN) ";
    const int16_t lcn_bind_index = 1;
    const int16_t skey_column_index = 1;

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *sql_prep_stmt = NULL;
    int32_t skey = 0;

    DP_DECLARE_FUNCTION("DPPService_API_GetServiceKeyByLCN");
    DP_LOG_FN_ENTRY();

    if (!service_key || 0U == lcn)
    {
        DP_LOG_ERROR(("invalid params.."));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    if (DP_API_STATUS_OK != (status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
            && DP_API_STATUS_NEW_DB_HANDLE != status)
#else
    if (DP_API_STATUS_OK != (status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
        && DP_API_STATUS_NEW_DB_HANDLE != status)
#endif
    {
        DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(service_db_handle, sql_stmt,
            strnlen_s(sql_stmt,MAX_SQL_QUERY_SIZE), &sql_prep_stmt, NULL))
    {
        status = DP_API_STATUS_NOT_OK;
        DP_LOG_ERROR(("Error while preparing query :ERROR[%s]\n sql_stmt[%s]",
            sqlite3_errmsg(service_db_handle),sql_stmt));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_prep_stmt, lcn_bind_index, lcn)))
    {
        DP_LOG_ERROR(("sqlite3_bind_int64(stmt handle: 0x%08X failed with 0x%08X",
                sql_prep_stmt,
                sqlite_status));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_prep_stmt)))
    {
        skey = sqlite3_column_int(sql_prep_stmt, skey_column_index);
        DP_LOG_INFO1(("event_id [%d]",skey));

        /*skey can be 0 if service logo db update has not yet arrived.*/
        status = (0 == skey ? DP_API_STATUS_NOT_INITIALIZED : DP_API_STATUS_OK);
        APPBASE_Itoa(skey, (UBYTE *)service_key, DECIMAL_BASE);
    }
    else if (SQLITE_DONE == sqlite_status)
    {
        /*
         *SERVICE table is empty or we are trying to look
         *for an invalid LCN.
         *To know exact reason, calling module should listen to the following
         * db client notifications :
         * EVENT_DBS_NIT_UPDATED and EVENT_DBS_BAT_UPDATED
         *
         * Alternatively, the caller can check if SERVICE table is filled
         * completely with 'DPPService_API_GetLCNCount'API call. Please see its
         * documentation to interpret result correctly.
        */
        status = DP_API_STATUS_NO_DATA;
        DP_LOG_INFO1(("LCN [%d] not found",lcn));
    }
    else
    {
        /* Aborted due to other SQLite errors. */
        DP_LOG_ERROR(("ExecSQL: Exec failed with %d  [%s]",sqlite_status,sqlite3_errmsg(service_db_handle)));
        status = DP_API_STATUS_NOT_OK;
    }

    if (sql_prep_stmt != NULL)
    {
       /* finalize the sq statement */
       sqlite_status = sqlite3_finalize(sql_prep_stmt);
    }

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    if (service_db_handle && DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
#else
    if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
#endif
    {
        DP_LOG_ERROR(("Failed to release DB access"));
        status = DP_API_STATUS_NOT_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPService_API_GetServiceKeyByDVBRef(_in_ DVB_EVENT_REF *event_ref,
                                                   _out_ char *service_key)
{
    const char* sql_stmt =  "SELECT s_ServiceKey from SERVICE WHERE (:1 == s_ServiceTriplet)";
    const int16_t bind_index = 1;
    const int16_t skey_column_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *sql_prep_stmt = NULL;
    int32_t skey = 0;
    sqlite_int64    serv_triplet = 0;

    DP_DECLARE_FUNCTION("DPPService_API_GetServiceKeyByDVBRef");
    DP_LOG_FN_ENTRY();

    if((NULL == event_ref) || (NULL == service_key))
    {
        DP_LOG_ERROR(("invalid params..event_ref:0x%x service_key:0x%x",event_ref, service_key));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if((serv_triplet = DP_GET_SERVICE_TRIPLET(
                                event_ref->original_network_id,
                                event_ref->transport_stream_id,
                                event_ref->service_id)) == 0U)
    {
        DP_LOG_ERROR(("invalid service triplet..onid:0x%x TSID:0x%x SID:0x%x",
                                                            event_ref->original_network_id,
                                                            event_ref->transport_stream_id,
                                                            event_ref->service_id));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    if(DP_API_STATUS_OK != (status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
        && (DP_API_STATUS_NEW_DB_HANDLE != status))
#else
    if (DP_API_STATUS_OK != (status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
        && DP_API_STATUS_NEW_DB_HANDLE != status)
#endif
    {
        DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
        status = DP_API_STATUS_NOT_OK;
    }
    else if(SQLITE_OK != DP_SQLITE3_PREPARE_V2(service_db_handle, sql_stmt,
                                        strnlen_s(sql_stmt,MAX_SQL_QUERY_SIZE), &sql_prep_stmt, NULL))
    {
        status = DP_API_STATUS_NOT_OK;
        DP_LOG_ERROR(("Error while preparing query :ERROR[%s]\n sql_stmt[%s]",
                                         sqlite3_errmsg(service_db_handle),sql_stmt));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_prep_stmt, bind_index, serv_triplet)))
    {
        DP_LOG_ERROR(("sqlite3_bind_int64(stmt handle: 0x%08X failed with 0x%08X serv_triplet:%llu",
                                                                    sql_prep_stmt,
                                                                    sqlite_status,
                                                                    serv_triplet));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_prep_stmt)))
    {
        DP_LOG_INFO1(("bind serv_triplet:%llu to get skey onid:0x%x TSID:0x%x SID:0x%x ",
                                            serv_triplet,
                                            event_ref->original_network_id,
                                            event_ref->transport_stream_id,
                                            event_ref->service_id));

        skey = sqlite3_column_int(sql_prep_stmt, skey_column_index);

        DP_LOG_INFO1(("result ...skey [%d] for serv_triplet:%llu",skey,serv_triplet));

        /*skey can be 0 if service logo db update has not yet arrived.*/
        status = (0 == skey ? DP_API_STATUS_NOT_INITIALIZED : DP_API_STATUS_OK);
        APPBASE_Itoa(skey, (UBYTE *)service_key, DECIMAL_BASE);
    }
    else if (SQLITE_DONE == sqlite_status)
    {
        /* SERVICE table is empty or we are trying to with invalid service triplelt.*/
        status = DP_API_STATUS_NO_DATA;
        DP_LOG_INFO1(("Service key not found for Triplet ONID:0x%x TSID:0x%x SID:0x%x serv_triplet:%llu",
                                                            event_ref->original_network_id,
                                                            event_ref->transport_stream_id,
                                                            event_ref->service_id,
                                                            serv_triplet));
    }
    else
    {
        /* Aborted due to other SQLite errors. */
        DP_LOG_ERROR(("ExecSQL: Exec failed with %d  [%s]",sqlite_status,sqlite3_errmsg(service_db_handle)));
        status = DP_API_STATUS_NOT_OK;
    }

    if (sql_prep_stmt != NULL)
    {
       /* finalize the sql statement to avoid resource leaks issue */
       sqlite_status = sqlite3_finalize(sql_prep_stmt);
       sql_prep_stmt = NULL;
    }

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    if (service_db_handle && DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_DB_ACCESS_TYPE_READ, &service_db_handle))
#else
    if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
#endif
    {
        DP_LOG_ERROR(("Failed to release DB access"));
        status = DP_API_STATUS_NOT_OK;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

/*Please refer the header for correct interpretation of the returned 'count'*/
SYSTEM_STATUS DPPService_API_GetLCNCount(int32_t* count)
{
    /*'s_LCN' is indexed, so this call should have a fast runtime.*/
    const char *sql_stmt = "SELECT COUNT(s_LCN) from SERVICE ";
    const int16_t count_col_index = 0;

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *service_db_handle = NULL;
    sqlite3_stmt *sql_prep_stmt = NULL;
    int32_t sqlite_status = SQLITE_ERROR;

    DP_DECLARE_FUNCTION("DPPService_API_GetLCNCount");
    DP_LOG_FN_ENTRY();

    if (!count)
    {
        DP_LOG_ERROR(("invalid param."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

#ifdef ENABLE_IBSI_SUPPORT
    status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(),
                                      DBC_SOURCE_DB_SERVICE,
                                      DBC_DB_ACCESS_TYPE_READ,
                                      &service_db_handle);
#else
    status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(),
                                 DBC_SOURCE_DB_SERVICE,
                                 DBC_DB_ACCESS_TYPE_READ,
                                 &service_db_handle);
#endif

    if ((status != DP_API_STATUS_OK) &&
        (status != DP_API_STATUS_NEW_DB_HANDLE))
    {
        DP_LOG_ERROR(("Failed in Acquiring DB Handle !!"));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(service_db_handle, sql_stmt,
            strnlen_s(sql_stmt,MAX_SQL_QUERY_SIZE), &sql_prep_stmt, NULL))
    {
        status = DP_API_STATUS_NOT_OK;
        DP_LOG_ERROR(("Error while preparing query :ERROR[%s]\n statement[%s]",
            sqlite3_errmsg(service_db_handle),sql_stmt));
    }
    else if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_prep_stmt)))
    {
        *count = sqlite3_column_int(sql_prep_stmt, count_col_index);
        DP_LOG_INFO1(("lcn count [%d]",*count));

        status = DP_API_STATUS_OK;
    }
    else
    {
        /* Aborted due to other SQLite errors. */
        DP_LOG_ERROR(("ExecSQL: Exec failed with %d  [%s]",sqlite_status,sqlite3_errmsg(service_db_handle)));
        status = DP_API_STATUS_NOT_OK;
    }

    if (sql_prep_stmt != NULL)
    {
        sqlite_status = sqlite3_finalize(sql_prep_stmt);
    }

#ifdef ENABLE_IBSI_SUPPORT
    if (service_db_handle && DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                                                                          DBC_DB_ACCESS_TYPE_READ,
                                                                          &service_db_handle))
#else
    if (service_db_handle && DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                                                                     DBC_SOURCE_DB_SERVICE,
                                                                     DBC_DB_ACCESS_TYPE_READ))
#endif
    {
        DP_LOG_ERROR(("Failed to release DB access"));
        status = DP_API_STATUS_NOT_OK;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

static int GetDVBRefFromServiceClbk(void *pArg, int argc, char **argv,
                                                        char **azColName)
{
    unsigned long long triplet = 0ULL;
    DVB_EVENT_REF *event_ref = (DVB_EVENT_REF *)pArg;

    DP_DECLARE_FUNCTION("GetDVBRefFromServiceClbk");
    DP_LOG_FN_ENTRY();

    if(NULL != argv)
    {
        triplet = ConvertStringToUnsignedLongLongInt(argv[0]);
        event_ref->original_network_id = (triplet&0xFFFF);
        event_ref->transport_stream_id = ((triplet>>16)&0xFFFF);
        event_ref->service_id = ((triplet>>32)&0xFFFF);

        DP_LOG_INFO1(("GetDVBRefFromServiceClbk ONID[%hu] TSID[%hu] SID[%hu] ",
                                    event_ref->original_network_id,
                                    event_ref->transport_stream_id,
                                    event_ref->service_id));
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static int GetLCNAsClbk(void *pArg, int argc, char **argv, char **azColName)
{
    DPP_SQL_LCN_LIST *list = (DPP_SQL_LCN_LIST *)pArg;

    DP_DECLARE_FUNCTION("GetLCNAsClbk");
    DP_LOG_FN_ENTRY();
    if(argv != NULL)
    {
        list->lcn_list[list->count] = atoi(argv[0]);

        DP_LOG_INFO1(("list->lcn_list[%d] %d ",list->count, list->lcn_list[list->count]));
        list->count++;
    }
    else
    {
        list->error = TRUE;
        DP_LOG_ERROR(("list->error "));
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static int GetServiceIDFromLCNAsClbk(void *pArg, int argc, char **argv, char **azColName)
{
    char *service_id = (char *)pArg;
    service_id[0] = 0;

    DP_DECLARE_FUNCTION("GetServiceIDFromLCNAsClbk");
    DP_LOG_FN_ENTRY();

    if(NULL != argv && NULL != argv[0])
    {
        strcpy(service_id, argv[0]);
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static int GetServiceTripletAsServiceIDFromLCNAsClbk(void *pArg, int argc, char **argv, char **azColName)
{
    unsigned long long triplet = 0ULL;
    char *service_id = (char *)pArg;

    DP_DECLARE_FUNCTION("GetServiceTripletAsServiceIDFromLCNAsClbk");
    DP_LOG_FN_ENTRY();

    if(NULL != argv)
    {
        triplet = ConvertStringToUnsignedLongLongInt(argv[0]);
        sprintf(service_id, "dvb://%lx.%lx.%lx",
                                               EXTRACT_CHANNEL_URI(triplet));
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static unsigned long long ConvertStringToUnsignedLongLongInt(char *str)
{
    unsigned long long triplet = 0ULL;
    unsigned long long place_val = 1;
    int len = strlen((const char *)str);

    while (len)
    {
        triplet = triplet + ((str[len-1]-'0') * place_val);
        place_val *= 10;
        len--;
    }
    return triplet;
}

