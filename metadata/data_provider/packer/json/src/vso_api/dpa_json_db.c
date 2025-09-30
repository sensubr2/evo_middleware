/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           : dpa_json_db.c
*  Author              : muralim
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "sqlite3.h"
#include "metadata_types.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("CMDC: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("CMDC: "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("CMDC: ERROR "); printf y; printf("\n")

#else

/* includes */
#include "system_common.h"
#include "sqlite3.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "vwss_api.h"
#include "dp_api.h"

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "locator.h"
#include "vws_json.h"

#include "pvr_db.h"

#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps.h"
#include "dpa_json_upm.h"

#include "dp_internal.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif


#ifdef ENABLE_RCE_SUPPORT
#include "bookmark_db.h"
#include "dp_db_bookmark.h"
#endif

#include "db_client_api.h"
#include "dpa_json_internal.h"

#endif /* METADATA_SIMULATOR */

/************************internal variables**********************************/

#ifdef DPA_PCCOMPILE_TEST
#define DP_DB_FOLDER_PATH       EVENT_DB_DB_FILE_SYSTEM_IDENTIFIER
#endif

#ifdef ENABLE_RCE_SUPPORT
static sqlite3 *f_bookmark_db_handle_read = NULL;
#endif

extern SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle);

static DBC_CLIENT_HANDLE f_db_client_handle = DP_API_INVALID_HANDLE;
static CONTENT_PREP_STMT_HANDLES content_prep_stmt_handles[MAX_PREPARE_STATEMENT_SETS] = {0};
static SERVICE_PREP_STMT_HANDLES service_prep_stmt_handles[MAX_PREPARE_STATEMENT_SETS] = {0};
static SERVICE_COMMON_PREP_STMT_HANDLES common_prep_stmt_handles[MAX_PREPARE_STATEMENT_SETS] = {0};

/* Content Queries */
char* cont_prep_sql_queries[] = {

    "SELECT COUNT(*) FROM EVENT_TABLE_%d WHERE ( MY_ROWID >= (:A) OR \
        (:B) < (MY_ROWID + (e_duration/60)) ) AND MY_ROWID <=(:C) ;",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d \
        WHERE ( MY_ROWID >= (:A) OR (:B) < (MY_ROWID + (e_duration/60)) ) \
        AND MY_ROWID <=(:C) ORDER BY MY_ROWID ASC LIMIT (:D),(:E);",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d \
        WHERE ( MY_ROWID >= (:A) OR (:B) < (MY_ROWID + (e_duration/60)) ) \
        AND MY_ROWID <=(:C) ORDER BY MY_ROWID DESC LIMIT (:D),(:E);",

    "SELECT COUNT(*) FROM EVENT_TABLE_%d WHERE \
        (:A) <= ((MY_ROWID&65535) + (e_Duration/60)) AND (:B) > (MY_ROWID&65535) \
        AND (MY_ROWID>>16) IN (:C, :D, :E, :F, :G, :H, :I, :J);",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d WHERE \
        (:A) <= ((MY_ROWID&65535) + (e_Duration/60)) AND (:B) > (MY_ROWID&65535) \
        AND (MY_ROWID>>16) IN (:C, :D, :E, :F, :G, :H, :I, :J) \
        ORDER BY (MY_ROWID&65535) ASC LIMIT (:K),(:L);",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d WHERE \
        (:A) <= ((MY_ROWID&65535) + (e_Duration/60)) AND (:B) > (MY_ROWID&65535) \
        AND (MY_ROWID>>16) IN (:C, :D, :E, :F, :G, :H, :I, :J) \
        ORDER BY (MY_ROWID&65535) DESC LIMIT (:K),(:L);",

    "SELECT COUNT(*) FROM EVENT_TABLE_%d WHERE \
        (MY_ROWID>>16) IN (:A, :B, :C, :D, :E, :F, :I, :J) ;",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d \
        WHERE (MY_ROWID>>16) IN (:A, :B, :C, :D, :E, :F, :I, :J) \
        ORDER BY (MY_ROWID&65535) ASC LIMIT (:K),(:L);",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d \
        WHERE (MY_ROWID>>16) IN (:A, :B, :C, :D, :E, :F, :I, :J) \
        ORDER BY (MY_ROWID&65535) DESC LIMIT (:K),(:L);",

    "SELECT "CONTENT_FIELDS" FROM EVENT_TABLE_%d \
        WHERE ( MY_ROWID >= (:A) OR (:B) < (MY_ROWID + (e_duration/60)) ) \
        AND MY_ROWID <=(:C) ORDER BY MY_ROWID ASC ;",

};

/* Service Queries */
static char *serv_prep_sql_queries_asc[] =
{
    /* For CMDC Services:
       Condition 1: No Filter.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" \
    GROUP BY service.s_lcn ORDER BY SORT_ORDER ASC LIMIT :A, :B",

    /* For CMDC Services:
       Condition 1: One Genre can be specified.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    INNER JOIN \
        (SELECT s_lcn AS g_lcn, s_genre \
        FROM GENRE \
        WHERE s_lcn IN \
            (SELECT s_lcn \
            FROM GENRE \
            WHERE s_genre=:A)) ON service.s_lcn=g_lcn WHERE (s_SystemFlags & \
            ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
            "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" \
    GROUP BY service.s_lcn ORDER BY SORT_ORDER ASC LIMIT :B, :C",

    /* For CMDC Services:
       Condition 1: One Service Type can be specified.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)"  AND s_Type=:A \
    GROUP BY service.s_lcn ORDER BY SORT_ORDER ASC LIMIT :B, :C",

    /* For CMDC Services:
       Condition 1: One Genre and One Service Type can be specified.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    INNER JOIN \
        (SELECT \
            s_lcn AS g_lcn, \
                s_genre \
        FROM GENRE \
        WHERE s_lcn IN \
            (SELECT \
                s_lcn \
            FROM GENRE \
            WHERE s_genre=:A)) ON service.s_lcn=g_lcn WHERE (s_SystemFlags & \
            ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
            "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND (s_Type = :B) \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER ASC LIMIT :C, :D",

    /* For CMDC Services:
       Condition 1: FTA Filter Query
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE \
    (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
    (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_SERVICE)")) = :1 \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER ASC LIMIT :2, :3",

    /* For CMDC Services:
       Condition 1: Service Id (1-40)
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
             s_ServiceID IN (:1,:2,:3,:4,:5,:6,:7,:8,:9,:10, \
                        :11,:12,:13,:14,:15,:16,:17,:18,:19,:20) \
             OR \
             s_ServiceTriplet IN (:21,:22,:23,:24,:25,:26,:27,:28,:29,:30, \
                         :31,:32,:33,:34,:35,:36,:37,:38,:39,:40) \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER ASC LIMIT :41, :42",

};

static char *serv_prep_sql_queries_desc[] =
{
    /* For CMDC Services:
       Condition 1: No Filter.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should not be same.
                    Effectively LCN should be in Decending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER DESC LIMIT :A, :B",

    /* For CMDC Services:
       Condition 1: One Genre can be specified.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should not be same.
                    Effectively LCN should be in Decending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    INNER JOIN \
        (SELECT s_lcn AS g_lcn, \
                s_genre \
        FROM GENRE \
        WHERE s_lcn IN \
            (SELECT s_lcn \
            FROM GENRE \
            WHERE s_genre=:A)) ON service.s_lcn=g_lcn WHERE (s_SystemFlags & \
            ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
            "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER DESC LIMIT :B, :C",

    /* For CMDC Services:
       Condition 1: One Service Type can be specified.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should not be same.
                    Effectively LCN should be in Decending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND s_Type=:A \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER DESC LIMIT :B, :C",

    /* For CMDC Services:
       Condition 1: One Genre and One Service Type can be specified.
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should not be same.
                    Effectively LCN should be in Decending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    INNER JOIN \
        (SELECT \
            s_lcn AS g_lcn, \
                s_genre \
        FROM GENRE \
        WHERE s_lcn IN \
            (SELECT \
                s_lcn \
            FROM GENRE \
            WHERE s_genre=:A)) ON service.s_lcn=g_lcn WHERE (s_SystemFlags & \
            ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
            "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND (s_Type = :B) \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER DESC LIMIT :C, :D",

    /* For CMDC Services:
       Condition 1: FTA Filter Query
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Ascending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE \
    (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
    (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_SERVICE)")) = :1 \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER DESC LIMIT :2, :3",

    /* For CMDC Services:
       Condition 1: Service Id (1-40)
       Condition 2: Sort-Type can only be LCN
       Condition 3: Direction and Sort-Direction should be same.
                    Effectively LCN should be in Decending order
    */
    "SELECT "SERVICE_DB_FIELDS" FROM SERVICE \
    LEFT JOIN GENRE ON Service.s_lcn = genre.s_lcn WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
             s_ServiceID IN (:1,:2,:3,:4,:5,:6,:7,:8,:9,:10, \
               :11,:12,:13,:14,:15,:16,:17,:18,:19,:20) \
    OR \
    s_ServiceTriplet IN (:21,:22,:23,:24,:25,:26,:27,:28,:29,:30, \
                :31,:32,:33,:34,:35,:36,:37,:38,:39,:40) \
    GROUP BY service.s_lcn \
    ORDER BY SORT_ORDER DESC LIMIT :41, :42",

};

/* Service Coubnt SQL Queries */
char* serv_prep_cnt_sql_queries[] = {

"SELECT COUNT(DISTINCT service.s_lcn) FROM SERVICE WHERE (s_SystemFlags & ( \
    "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" \
    AND s_ServiceID IN (:1,:2,:3,:4,:5,:6,:7,:8,:9,:10, \
               :11,:12,:13,:14,:15,:16,:17,:18,:19,:20) \
    OR \
    s_ServiceTriplet IN (:21,:22,:23,:24,:25,:26,:27,:28,:29,:30, \
                :31,:32,:33,:34,:35,:36,:37,:38,:39,:40)"
};

/* Common Queries */
char* comm_prep_sql_queries[] = {

    /* Static Service Query to get Service Triplet of maximum 8 services */
    " SELECT s_ServiceTriplet, s_ServiceID FROM SERVICE WHERE \
        (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
        "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" \
        AND s_ServiceID IN (:A, :B, :C, :D, :E, :F, :G, :H) ",

    /* Get serviceID from service triplet */
    "SELECT s_serviceID FROM SERVICE WHERE s_servicetriplet = :A AND \
        (s_SystemFlags & ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
        "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)"",

    /* Static Query to get Service Delivery*/
    "SELECT s_Delivery, s_Type FROM DELIVERY WHERE s_ServiceTriplet=:A"
};

/************************internal functions declarations **********************************/

static void ProcessDBClientCallback(DBC_CLIENT_HANDLE handle,
                            ULONG event, void *payload);

/*****************************************************************************
* Function Name : DPA_JSON_DB_Init
* Description   : Initialises the database.
* Parameters    : void
* Changes       :
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_DB_Init(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_DB_Init");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*This routine was used for opening DBs. not needed anymore as db handle is acquired
    through DBClient. Let this routine be there for future.*/
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_DB_Term
* Description   : Closes the opened database connections
* Parameters    : void
* Changes       :
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_DB_Term( void )
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_DB_Term");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#ifdef ENABLE_RCE_SUPPORT
    if (f_bookmark_db_handle_read)
    {
        DPUTIL_SQLITE3_CLOSE_V2(f_bookmark_db_handle_read);
        f_bookmark_db_handle_read = NULL;
    }
#endif

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_RegisterWithEMD
* Description   : Register with EMD
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_RegisterWithEMD(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    DIAG_DECLARE_FUNCTION("DPA_JSON_RegisterWithEMD");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    client_info.callback = (DBC_CallbackFunction)ProcessDBClientCallback;
    client_info.db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK;
    strcpy(client_info.name, (const UBYTE*) DPA_COMP_NAME);
    if (DP_API_STATUS_NOT_OK == (status =
            DBC_RegisterClient(&client_info, &f_db_client_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_RegisterWithEMD: DBC_RegisterClient Failed.."));
    }
    else
    {
        status = DBP_RegisterClientHandle(f_db_client_handle);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_DeRegisterWithEMD
* Description   : De- register with EMD
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_DeRegisterWithEMD(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_RegisterWithEMD");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_NOT_OK ==
        (status = DBC_DeRegisterClient(f_db_client_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_DeRegisterWithEMD: DBC_DeRegisterClient Failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_GetDBClientHandle
* Description   : Returns the Client DB Handle
* Parameters    : void
* Returns       : Client handle
*****************************************************************************/
DBC_CLIENT_HANDLE DPA_JSON_GetDBClientHandle(void)
{
    return f_db_client_handle;
}

#ifdef ENABLE_RCE_SUPPORT
/*****************************************************************************
* Function Name : DPA_JSON_DB_GetBookmarkDBHandle
* Description   : Returns the Bookmark DB Handle
* Parameters    : void
* Returns       : bookmark handle
*****************************************************************************/
sqlite3 * DPA_JSON_DB_GetBookmarkDBHandle( void )
{
    return f_bookmark_db_handle_read;
}
#endif

/************************internal functions definitions **********************************/

/*****************************************************************************
* Function Name : DPA_JSON_DB_GetServiceDBHandle
* Description   : Returns the Service DB Handle
* Parameters    : void
* Returns       : Service handle
*****************************************************************************/
static void ProcessDBClientCallback(DBC_CLIENT_HANDLE handle,
        ULONG event, void *payload)
{
#ifdef ENABLE_RCE_SUPPORT
    USHORT         db_ret_status = 0;
#endif
#ifdef ENABLE_IBSI_SUPPORT
    DBC_NOTIFY_PL *l_payload = payload;
    DBC_IBSI_INFO *ibsi_info  = {0};
    DBC_INFO dbc_info = {0};
#endif

    DIAG_DECLARE_FUNCTION("ProcessDBClientCallback");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(event)
    {
        case EVENT_DBE_DB_OPENED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBE_OPENED NOTIFICATION"));
            break;

        case EVENT_DBE_DB_CLOSED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBE_DB_CLOSED NOTIFICATION"));
            DPA_JSON_ReleaseContentQueries();
            break;

#ifdef ENABLE_RCE_SUPPORT
        case EVENT_DBB_DB_CREATED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBB_DB_CREATED NOTIFICAION"));

            db_ret_status = DP_SQLITE3_SQLITE3_OPEN_V2(DP_BOOKMARK_DB_FILE_NAME, &f_bookmark_db_handle_read, SQLITE_OPEN_READONLY,DP_BOOKMARK_DB_VFS_TYPE);

            if( SQLITE_OK != db_ret_status )
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to open the database : status [%d] reason [%s] ",
                                db_ret_status, sqlite3_errmsg(f_bookmark_db_handle_read)));

            }
            break;

        case EVENT_DBB_DB_CLOSED:
            /* need to handle 'close' notification similar to what will be
                implemented for pvr_db*/
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBB_DB_CLOSED NOTIFICATION"));
            break;
#endif
#ifdef ENABLE_IBSI_SUPPORT
        case EVENT_IBSI_DB_OPENED:
            ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
            DBC_IBSI_DB_OpenAcknowledgement(handle, ibsi_info);
            break;
        case EVENT_IBSI_DB_CLOSED:
            ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;

            dbc_info.source_db = DBC_SOURCE_DB_EVENT;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(&(dbc_info.data),sizeof(DBC_IBSI_INFO),ibsi_info,sizeof(DBC_IBSI_INFO));
#else
            memcpy(&(dbc_info.data),ibsi_info, sizeof(DBC_IBSI_INFO));
#endif
            DBC_CleanUpDBHandles(handle, &dbc_info);
            break;
#endif
        default:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("OTHER NOTIFICATION : [%lu]", event));
            break;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

SYSTEM_STATUS DPA_JSON_PrepareCommonQueries(void)
{
    USHORT stmt_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE  *sql_buffer = NULL;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_PrepareCommonQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else
    {
        /* Preparing Common Service SQL Queries */
        for(stmt_index; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
        {
            if (IS_DB_STMTS_PREPARED(common_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("Common DB stmts already prepared."));
                continue;
            }

            if(!common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_TRIPLET_FROM_SERV_ID])
            {
                sql_buffer = comm_prep_sql_queries[GET_SERV_TRIPLET_FROM_SERV_ID];
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2( db_handle,
                    (const char *)sql_buffer, strlen(sql_buffer),
                    &common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_TRIPLET_FROM_SERV_ID],
                    NULL))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while Preparing GET_SERV_TRIPLET_FROM_SERV_ID OF INDEX[%d] : [%s]\n",
                        stmt_index, sqlite3_errmsg(db_handle)));
                    status = DP_API_STATUS_NOT_OK;
                }
            }

            if(!common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_ID_FROM_SERV_TRIPLET])
            {
                sql_buffer = comm_prep_sql_queries[GET_SERV_ID_FROM_SERV_TRIPLET];
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2( db_handle,
                    (const char *) sql_buffer,  strlen(sql_buffer),
                    &common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_ID_FROM_SERV_TRIPLET],
                    NULL))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while Preparing GET_SERV_ID_FROM_SERV_TRIPLET OF INDEX[%d] : [%s]\n",
                        stmt_index, sqlite3_errmsg(db_handle)));
                    status = DP_API_STATUS_NOT_OK;
                }
            }

            if(!common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_DELIVERY_FROM_SERV_TRIPLET])
            {
                sql_buffer = comm_prep_sql_queries[GET_SERV_DELIVERY_FROM_SERV_TRIPLET];
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2( db_handle,
                    (const char *) sql_buffer,  strlen(sql_buffer),
                    &common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_DELIVERY_FROM_SERV_TRIPLET],
                    NULL))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while Preparing GET_SERV_DELIVERY_FROM_SERV_TRIPLET OF INDEX[%d] : [%s]\n",
                        stmt_index, sqlite3_errmsg(db_handle)));
                    status = DP_API_STATUS_NOT_OK;
                }
            }

            if (status == DP_API_STATUS_OK)
            {
                  DB_STMTS_PREPARED(common_prep_stmt_handles[stmt_index]);
            }
        }
    }

    if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_PrepareCommonQueries DBC_ReleaseDBAccess..."));
    }

    if (status != DP_API_STATUS_OK)
    {
        DPA_JSON_ReleaseCommonQueries();
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_ReleaseCommonQueries(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT stmt_index = 0;

    DIAG_DECLARE_FUNCTION("DPA_JSON_ReleaseCommonQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(stmt_index; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
    {
        if (!IS_DB_STMTS_PREPARED(common_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        if (common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_TRIPLET_FROM_SERV_ID])
        {
            if (SQLITE_OK != DP_SQLITE3_FINALIZE(
                common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_TRIPLET_FROM_SERV_ID]))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error while freeeing GET_SERV_TRIPLET_FROM_SERV_ID of INDEX[%d]", stmt_index));
                status = DP_API_STATUS_NOT_OK;
                break;
            }
            common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_TRIPLET_FROM_SERV_ID] = NULL;
        }

        if (common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_ID_FROM_SERV_TRIPLET])
        {
            if (SQLITE_OK != DP_SQLITE3_FINALIZE(
                common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_ID_FROM_SERV_TRIPLET]))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error while freeeing GET_SERV_TRIPLET_FROM_SERV_ID of INDEX[%d]", stmt_index));
                status = DP_API_STATUS_NOT_OK;
                break;
            }
            common_prep_stmt_handles[stmt_index].comm_prep_stmt[GET_SERV_ID_FROM_SERV_TRIPLET] = NULL;
        }

        if (status == DP_API_STATUS_OK)
        {
            DB_STMTS_RELEASED(common_prep_stmt_handles[stmt_index]);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_PrepareContentQueries(void)
{
    SHORT  idx = 0;
    USHORT sql_stmt_idx = 0;
    USHORT prep_stmt_idx = 0;
    USHORT stmt_index = 0;
    UBYTE  *sql_buff = NULL;
    ULONG  sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();
    sqlite3 *event_db_handle = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_PrepareContentQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                                DBC_DB_ACCESS_TYPE_READ, &event_db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else if (NULL == (sql_buff = DPA_JSON_Malloc(MAX_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        for(stmt_index; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
        {
            if (IS_DB_STMTS_PREPARED(content_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("Common DB stmts already prepared."));
                continue;
            }

            for (idx = 0; idx < MAX_NUM_DB_DAYS ; idx++)
            {
                for (sql_stmt_idx = 0; sql_stmt_idx < MAX_SQL_QUERY; sql_stmt_idx++)
                {
                    memset(sql_buff, 0, MAX_PREP_QUERY_LEN);

                    sprintf(sql_buff, cont_prep_sql_queries[sql_stmt_idx], idx);

                    switch (sql_stmt_idx)
                    {
                        case VALIDATE_LOC_FOR_SINGLE_SRVID_N_TIME:
                            prep_stmt_idx = STMT_INDEX_VALIDATE_LOC_FOR_SINGLE_SRVID_TIME + idx;
                            break;
                        case GET_CONTENT_FOR_SINGLE_SRVID_N_TIME_ASC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_SINGLE_SRVID_TIME_ASC + idx;
                            break;
                        case GET_CONTENT_FOR_SINGLE_SRVID_N_TIME_DESC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_SINGLE_SRVID_TIME_DESC + idx;
                            break;
                        case VALIDATE_LOC_FOR_MULTI_SRVID_N_TIME:
                            prep_stmt_idx = STMT_INDEX_VALIDATE_LOC_FOR_MULTI_SRVID_TIME + idx;
                            break;
                        case GET_CONTENT_FOR_MULTI_SRVID_N_TIME_ASC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_TIME_ASC + idx;
                            break;
                        case GET_CONTENT_FOR_MULTI_SRVID_N_TIME_DESC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_TIME_DESC + idx;
                            break;
                        case VALIDATE_LOC_FOR_MULTI_SRVID:
                            prep_stmt_idx = STMT_INDEX_VALIDATE_LOC_FOR_MULTI_SRVID + idx;
                            break;
                        case GET_CONTENT_FOR_MULTI_SRVID_ASC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_ASC + idx;
                            break;
                        case GET_CONTENT_FOR_MULTI_SRVID_DESC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_DESC + idx;
                            break;
                        case GET_CONTENT_FOR_SCHEDULE_ASC:
                            prep_stmt_idx = STMT_INDEX_GET_CONTENT_FOR_SCHEDULE_ASC + idx;
                            break;
                        default:
                            break;
                    }

                    DIAG_LOG_INFO(g_dp_diag_segment_id,("SQL QUERY INDEX[%d] [%d -- %d]:\n%s\n",
                        prep_stmt_idx, sql_stmt_idx, idx, sql_buff));

                    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(event_db_handle,
                        (const char *)sql_buff, strlen(sql_buff),
                        &content_prep_stmt_handles[stmt_index].cont_prep_stmt_list[prep_stmt_idx],
                        NULL)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                            "Error while Preparing content Query INDEX[%d]:ERROR[%s]\n [%s]",
                            prep_stmt_idx, sqlite3_errmsg(event_db_handle), sql_buff));
                        status = DP_API_STATUS_NOT_OK;
                        break;
                    }
                }
            }

            if (status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE)
            {
                  DB_STMTS_PREPARED(content_prep_stmt_handles[stmt_index]);
                  status = DP_API_STATUS_OK;
            }
            else
            {
                DPA_JSON_ReleaseContentQueries();
            }
        }
    }

    if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(client_handle,
                            DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to release DB access"));
    }

    DPA_JSON_Free(sql_buff);
    sql_buff = NULL;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_ReleaseContentQueries(void)
{
    USHORT prep_stmt_index = 0;
    USHORT stmt_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_ReleaseContentQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(stmt_index; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
    {
        if (!IS_DB_STMTS_PREPARED(content_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        prep_stmt_index = 0;
        while (prep_stmt_index < MAX_CONTENT_SQL_QUERY)
        {
            if (content_prep_stmt_handles[stmt_index].cont_prep_stmt_list[prep_stmt_index])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    content_prep_stmt_handles[stmt_index].cont_prep_stmt_list[prep_stmt_index]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                content_prep_stmt_handles[stmt_index].cont_prep_stmt_list[prep_stmt_index] = NULL;
            }
            prep_stmt_index++;
        }

        if (status == DP_API_STATUS_OK)
        {
            DB_STMTS_RELEASED(content_prep_stmt_handles[stmt_index]);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_PrepareServiceQueries(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT stmt_index = 0;
    SHORT idx = 0;
    UBYTE *sql_buff = 0;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_PrepareServiceQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_PrepareServiceQueries DBC_AcquireDBAccess..."));
    }
    else
    {
        /* Preparing Common Service SQL Queries */
        for(stmt_index; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
        {
            if (IS_DB_STMTS_PREPARED(service_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("Service DB stmts already prepared."));
                continue;
            }

            for (idx = 0; idx < MAX_SERVICE_SQL_QUERY && status == DP_API_STATUS_OK; idx++)
            {
                sql_buff = serv_prep_sql_queries_asc[idx];
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(db_handle,
                    (const char *)sql_buff, strlen(sql_buff),
                    &service_prep_stmt_handles[stmt_index].serv_prep_stmt_asc[idx],NULL))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while Preparing Service Query [ASC]: [%s]\n",
                        sqlite3_errmsg(db_handle)));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }

                sql_buff = serv_prep_sql_queries_desc[idx];
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(db_handle,
                    (const char *)sql_buff, strlen(sql_buff),
                     &service_prep_stmt_handles[stmt_index].serv_prep_stmt_desc[idx], NULL))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while Preparing Service Query [DESC]: [%s]\n",
                        sqlite3_errmsg(db_handle)));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }

            if(status == DP_API_STATUS_OK)
            {
                sql_buff = serv_prep_cnt_sql_queries[GET_TOTAL_COUNT_FROM_SERV_ID];
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(db_handle,
                        (const char *)sql_buff, strlen(sql_buff),
                        &service_prep_stmt_handles[stmt_index].serv_prep_stmt_cnt[GET_TOTAL_COUNT_FROM_SERV_ID],
                        NULL))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while Preparing Service Locator Query : [%s]\n",
                        sqlite3_errmsg(db_handle)));
                    status = DP_API_STATUS_NOT_OK;
                }
            }

            if (status == DP_API_STATUS_OK)
            {
                  DB_STMTS_PREPARED(service_prep_stmt_handles[stmt_index]);
            }
        }
    }

    if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_PrepareServiceQueries DBC_ReleaseDBAccess..."));
    }


    if (status != DP_API_STATUS_OK)
    {
        DPA_JSON_ReleaseServiceQueries();
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}


SYSTEM_STATUS DPA_JSON_ReleaseServiceQueries(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT prep_stmt_index = 0;
    USHORT stmt_index = 0;
    SHORT idx = 0;

    DIAG_DECLARE_FUNCTION("DPA_JSON_ReleaseServiceQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(stmt_index; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
    {
        if (!IS_DB_STMTS_PREPARED(service_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        for (idx = 0; idx < MAX_SERVICE_SQL_QUERY && status == DP_API_STATUS_OK; idx++)
        {
            if (service_prep_stmt_handles[stmt_index].serv_prep_stmt_asc[idx])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    service_prep_stmt_handles[stmt_index].serv_prep_stmt_asc[idx]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                service_prep_stmt_handles[stmt_index].serv_prep_stmt_asc[idx] = NULL;
            }

            if (service_prep_stmt_handles[stmt_index].serv_prep_stmt_desc[idx])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    service_prep_stmt_handles[stmt_index].serv_prep_stmt_desc[idx]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                service_prep_stmt_handles[stmt_index].serv_prep_stmt_desc[idx] = NULL;
            }
        }

        if (service_prep_stmt_handles[stmt_index].serv_prep_stmt_cnt[GET_TOTAL_COUNT_FROM_SERV_ID])
        {
            if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                service_prep_stmt_handles[stmt_index].serv_prep_stmt_cnt[GET_TOTAL_COUNT_FROM_SERV_ID]))
            {
                status = DP_API_STATUS_NOT_OK;
                break;
            }
            service_prep_stmt_handles[stmt_index].serv_prep_stmt_cnt[GET_TOTAL_COUNT_FROM_SERV_ID] = NULL;
        }

        if (status == DP_API_STATUS_OK)
        {
            DB_STMTS_RELEASED(service_prep_stmt_handles[stmt_index]);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

SYSTEM_STATUS DPA_JSON_LockAndGetFreeDBHandle(DB_HANDLE_TYPE type,
                                           void **stmt_handle, SHORT *handle_index)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT stmt_index = 0;

    DIAG_DECLARE_FUNCTION("DPA_JSON_LockAndGetFreeDBHandle");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(stmt_index = 0; stmt_index < dpa_config_params.max_prepare_statement_sets; stmt_index++)
    {
        switch(type)
        {
        case CONTENT_DB_HANDLE:
            if (!IS_DB_STMTS_PREPARED(content_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_PrepareContentQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing from service DPA_JSON_PrepareContentQueries"));
                    break;
                }
            }

            if (!IS_DB_HANDLE_USED(content_prep_stmt_handles[stmt_index]))
            {
               LOCK_FREE_HANDLE(content_prep_stmt_handles[stmt_index]);
               *stmt_handle = content_prep_stmt_handles;
               status = DP_API_STATUS_OK;
            }
            break;

        case SERVICE_DB_HANDLE:
            if (!IS_DB_STMTS_PREPARED(service_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_PrepareServiceQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing from service DPA_JSON_PrepareServiceQueries"));
                    break;
                }
            }
            if (!IS_DB_HANDLE_USED(service_prep_stmt_handles[stmt_index]))
            {
               LOCK_FREE_HANDLE(service_prep_stmt_handles[stmt_index]);
               *stmt_handle = service_prep_stmt_handles;
               status = DP_API_STATUS_OK;
            }
            break;

        case SERVICE_COMMON_DB_HANDLE:
            if (!IS_DB_STMTS_PREPARED(common_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_PrepareCommonQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing from service DPA_JSON_PrepareCommonQueries"));
                    break;
                }
            }

            if (!IS_DB_HANDLE_USED(common_prep_stmt_handles[stmt_index]))
            {
               LOCK_FREE_HANDLE(common_prep_stmt_handles[stmt_index]);
               *stmt_handle = common_prep_stmt_handles;
               status = DP_API_STATUS_OK;
            }
            break;

         default:
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid DB Handle"));
            break;
        }

        if (status == DP_API_STATUS_OK)
        {
            *handle_index = stmt_index;
            break;
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, (" LOCK : HANDLE_REQ_TYPE[%d] HANDLE_INDEX[%d]\n", type, *handle_index));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_ReleaseLockedDBHandle(DB_HANDLE_TYPE type, SHORT handle_index)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT stmt_index = 0;

    DIAG_DECLARE_FUNCTION("DPA_JSON_ReleaseLockedDBHandle");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("RELEASE : HANDLE TYPE[%d] INDEX[%d]\n", type, handle_index));

    switch(type)
    {
    case CONTENT_DB_HANDLE:
        RELASE_LOCKED_HANDLE(content_prep_stmt_handles[handle_index]);
        break;
    case SERVICE_DB_HANDLE:
        RELASE_LOCKED_HANDLE(service_prep_stmt_handles[handle_index]);
        break;
    case SERVICE_COMMON_DB_HANDLE:
        RELASE_LOCKED_HANDLE(common_prep_stmt_handles[handle_index]);
        break;
    default:
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Handle"));
        status = DP_API_STATUS_NOT_OK;
        break;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

sqlite3_stmt *DPA_JSON_PrepareNewServiceQuery(
        PREPARE_SERVICE_QUERY_CATEGORY query_type, USHORT handle_index)

{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    sqlite3_stmt *sql_stmt = NULL;
    UBYTE *sql_buff = NULL;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_PrepareNewServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(query_type)
    {
    case SERVICE_QUERY_ASCENDING:
        if (handle_index < MAX_SERVICE_SQL_QUERY)
            sql_buff = serv_prep_sql_queries_asc[handle_index];
        break;
    case SERVICE_QUERY_DESCENDING:
        if (handle_index < MAX_SERVICE_SQL_QUERY)
            sql_buff = serv_prep_sql_queries_desc[handle_index];
        break;
    case SERVICE_QUERY_COUNT:
        if (handle_index < MAX_TOTAL_COUNT_QUERIES)
            sql_buff = serv_prep_cnt_sql_queries[handle_index];
        break;
    default:
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Invalid Service Query type[%d]", query_type));
        break;
    }

    if (sql_buff)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Preparing Service SQL Query : \n[%s]\n", sql_buff));
        status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
        }
        else if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(db_handle,
            (const char *)sql_buff, strlen(sql_buff), &sql_stmt, NULL))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Query Preparation failed INDEX[%d] QUERY_CATEGORY[%d]: [%s]\n",
                handle_index, query_type, sqlite3_errmsg(db_handle)));
            sql_stmt = NULL;
        }
        if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_PrepareNewServiceQuery DBC_ReleaseDBAccess..."));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return sql_stmt;

}

sqlite3_stmt *DPA_JSON_PrepareNewCommonQuery(USHORT handle_index)

{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *sql_stmt = NULL;
    UBYTE *sql_buffer = NULL;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();


    DIAG_DECLARE_FUNCTION("DPA_JSON_PrepareNewCommonQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (handle_index < MAX_COMMON_SQL_QUERY)
    {
        sql_buffer = comm_prep_sql_queries[handle_index];
        status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle);

        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Preparing Common SQL Query :\n[%s]\n", sql_buffer));

        if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
        }
        else if (SQLITE_OK != DP_SQLITE3_PREPARE_V2( db_handle,
            (const char *)sql_buffer, strlen(sql_buffer), &sql_stmt, NULL))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error while Preparing Service Common Query OF INDEX[%d] : [%s]\n",
                handle_index, sqlite3_errmsg(db_handle)));
            sql_stmt = NULL;
        }

        if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_PrepareNewCommonQuery DBC_ReleaseDBAccess..."));
        }

    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return sql_stmt;
}

sqlite3_stmt *DPA_JSON_PrepareNewContentQuery(USHORT query_index, USHORT db_index)
{
    sqlite3_stmt *sql_stmt = NULL;
    UBYTE *sql_buff = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();
    sqlite3 *event_db_handle = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_PrepareNewContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                                DBC_DB_ACCESS_TYPE_READ, &event_db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DB ACCESS STATUS[0x%x] QUERY_INDEX[%d] DB_INDEX[%d]\n", status, query_index, db_index));

        if (NULL == (sql_buff = DPA_JSON_Malloc(MAX_PREP_QUERY_LEN)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Malloc failed during Prepare Static Query "));
            status = DP_API_STATUS_NOT_OK;
        }
        else if (query_index < MAX_SQL_QUERY)
        {
            sprintf(sql_buff, cont_prep_sql_queries[query_index], db_index);

            if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(event_db_handle, sql_buff,
                strlen(sql_buff), &sql_stmt, NULL))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                    "Error while Preparing content Query INDEX[%d]:ERROR[%s]\n [%s]",
                    query_index, sqlite3_errmsg(event_db_handle), sql_buff));
            }
        }

        DPA_JSON_Free(sql_buff);
        sql_buff = NULL;

        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(client_handle,
                                DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to release DB access"));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return sql_stmt;

}

void DPA_JSON_ReleasePreparedQuery(sqlite3_stmt *sql_stmt)

{
    DIAG_DECLARE_FUNCTION("DPA_JSON_ReleasePreparedQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!sql_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Sql stmt"));
    }
    else if (SQLITE_OK != DP_SQLITE3_FINALIZE(sql_stmt))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("failed to release Sql stmt"));
    }
    else
    {
        sql_stmt = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return;

}

