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
*  Project Name        : REF_API
*  Task/Module Name    : DB functionalities
*  File Name           : dpa_json_ref_db.c
*  Author              : REFUsers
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
/* includes */
#include "system_common.h"
#include "sqlite3.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "vwss_api.h"
#include "dp_api.h"
#include "type.h"

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "vws_json.h"

/* LPS includes */
#include "lpsapi_common.h"

#include "dp_internal.h"
#include "pvr_db.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"

#include "dpa_json_util.h"
#include "dpa_json_pps.h"

#include "dpa_json_ref_common.h"
#include "dpa_json_ref_internal.h"


#include "db_client_api.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"
#include "service_db_cfg.h"
#include "dp_db_util.h"
/* Threadpool Includes */
#include "threadpool_api.h"

#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_ref_ibsi_qc_task.h"
#endif

#include <unistd.h>
#include <pthread.h>

#define DIRECTORY_STR       "directory_"
#define DIRECTORY_STR_LEN   (10)

/************************internal variables**********************************/

extern SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle);

static DBC_CLIENT_HANDLE f_ref_db_client_handle = DP_API_INVALID_HANDLE;
static REF_CONTENT_PREP_STMT_HANDLES f_ref_content_prep_stmt_handles[REF_MAX_PREPARE_STATEMENT_SETS] = {{0}};
static REF_SERVICE_PREP_STMT_HANDLES f_ref_service_prep_stmt_handles[REF_MAX_PREPARE_STATEMENT_SETS] = {{0}};
#ifdef PPVR_SERIES_SUPPORTED
static REF_PVR_SIGNUP_PREP_STMT_HANDLES f_ref_pvr_signup_prep_stmt_handles[REF_MAX_PREPARE_STATEMENT_SETS] = {{0}};
#endif /* PPVR_SERIES_SUPPORTED */
static REF_REMINDER_PREP_STMT_HANDLES f_ref_reminder_prep_stmt_handles[REF_MAX_PREPARE_STATEMENT_SETS] = {{0}};

static pthread_mutex_t f_ref_content_access_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t f_ref_service_access_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t f_ref_pvr_signup_access_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t f_ref_reminder_access_lock = PTHREAD_MUTEX_INITIALIZER;

/* Content Queries */
char* ref_cont_prep_sql_queries[] = {
    "SELECT MY_ROWID, E_EVENT_ID, E_DURATION, E_FLAGS,"
#ifdef OPPV_IDENTIFIER
    "E_OPPV,"
#endif
#ifdef SERIES_LINK
    "E_GROUP_ID, E_UPID,"
#endif
    "E_PARENTALRATING, E_GENRE, E_SUBGENRE, E_NAME, E_SYNOPSIS "
    "FROM EVENT_TABLE_%d \
     WHERE (MY_ROWID>>16) = (:A) AND E_EVENT_ID = (:B) " ,

    /* Ref GRID query */
    "SELECT MY_ROWID, E_EVENT_ID, E_DURATION, E_FLAGS,"
#ifdef OPPV_IDENTIFIER
    "E_OPPV,"
#endif
#ifdef SERIES_LINK
    "E_GROUP_ID, E_UPID,"
#endif
    "E_PARENTALRATING, E_GENRE, E_SUBGENRE, E_NAME, E_SYNOPSIS "
    "FROM EVENT_TABLE_%d \
    WHERE (MY_ROWID >= :A OR :A < (MY_ROWID + (e_Duration / 60))) AND MY_ROWID <= :B    \
    GROUP BY MY_ROWID"
};

/* Service Queries */
/* NOTE: Bind parameters should be in sync
with enum REF_SERVICE_QUERY_BIND_INDEX */
const char* ref_serv_prep_sql_queries[] = {
/* SQL Query for Channels count */
    "SELECT count(*) FROM \
    (SELECT * FROM SERVICE \
        LEFT JOIN GENRE ON SERVICE.S_LCN = GENRE.S_LCN \
        LEFT JOIN BLOCKED ON SERVICE.S_LCN = BLOCKED.S_LCN \
        LEFT JOIN FAVORITE ON SERVICE.S_LCN = FAVORITE.S_LCN \
            and FAVORITE.S_USERID = IFNULL(:1,FAVORITE.S_USERID) \
    WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
     "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
     S_SERVICETRIPLET = IFNULL(:2, S_SERVICETRIPLET) AND \
     (CASE :3 WHEN 65535 THEN S_GENRE = S_GENRE OR S_GENRE IS NULL \
        ELSE S_GENRE IN ( IFNULL(:4, 0), IFNULL(:5, 0), IFNULL(:6, 0), \
        IFNULL(:7, 0), IFNULL(:8, 0), IFNULL(:9, 0), IFNULL(:10, 0), \
        IFNULL(:11, 0), IFNULL(:12, 0), IFNULL(:13, 0)) END) \
      AND \
     (CASE :14 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
        ELSE S_TYPE IN ( IFNULL(:15, 0), IFNULL(:16, 0), IFNULL(:17, 0), \
        IFNULL(:18, 0), IFNULL(:19, 0), IFNULL(:20, 0)) END) GROUP BY SERVICE.S_LCN )",
/* SQL Query for Channels info */
    "SELECT S_SERVICETRIPLET, S_TYPE, S_NAME, SERVICE.S_LCN, \
    GROUP_CONCAT(S_GENRE), s_SystemFlags, \
    case WHEN BLOCKED.S_LCN = SERVICE.S_LCN then 1 else 0 end, \
    case WHEN FAVORITE.S_LCN = SERVICE.S_LCN then 1 else 0 end, \
    S_MEDIA FROM SERVICE \
        LEFT JOIN GENRE ON SERVICE.S_LCN = GENRE.S_LCN \
        LEFT JOIN BLOCKED ON SERVICE.S_LCN = BLOCKED.S_LCN \
        LEFT JOIN FAVORITE ON SERVICE.S_LCN = FAVORITE.S_LCN \
            and FAVORITE.S_USERID = IFNULL(:1,FAVORITE.S_USERID) \
    WHERE (s_SystemFlags & \
    ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
     "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
     S_SERVICETRIPLET = IFNULL(:2, S_SERVICETRIPLET) AND \
     (CASE :3 WHEN 65535 THEN S_GENRE = S_GENRE OR S_GENRE IS NULL \
        ELSE S_GENRE IN ( IFNULL(:4, 0), IFNULL(:5, 0), IFNULL(:6, 0), \
        IFNULL(:7, 0), IFNULL(:8, 0), IFNULL(:9, 0), IFNULL(:10, 0), \
        IFNULL(:11, 0), IFNULL(:12, 0), IFNULL(:13, 0)) END) \
     AND \
     (CASE :14 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
        ELSE S_TYPE IN ( IFNULL(:15, 0), IFNULL(:16, 0), IFNULL(:17, 0), \
        IFNULL(:18, 0), IFNULL(:19, 0), IFNULL(:20, 0)) END) GROUP BY SERVICE.S_LCN \
     LIMIT IFNULL(:21,0),\
         IFNULL(:22,"GET_STRING_FROM_INTEGER(REF_CHANNELS_MAX_LIMIT_DEFAULT_VALUE)") ",
/* SQL Query for favorite status */
    "SELECT s_LCN From Favorite WHERE s_LCN = :A LIMIT 1",
/* SQL Query for Blocked status */
    "SELECT s_LCN From Blocked WHERE s_LCN = :A LIMIT 1",
};

/* WARNING : Bind index in these queries should be in snyc with
    DPA_REF_PLANNER_SIGNUP_QUERY_INDEX enum */
/* PVR Signup Queries */
char* ref_pvr_signup_prep_sql_queries[] = {
/* 0. Query to get/validate item info from planner db(used for internal purpose for validation) */
/* TODO: this select fields should be moved to function. we should not directly use column names */
    "SELECT RcBoSt,StgRec,ManRec,Downld,StgRem,DdBoSt,EIBits,\
        IFNULL(SgnHdl,0) AS SgnHdl,IFNULL(ESTime,0) as ESTime,Dur,Failed, srsid,RvwBuf,SHWITM FROM PLANNER WHERE \
        SHWITM = IFNULL(:1, SHWITM) AND DELETD = IFNULL(:2, DELETD) \
        AND (INSID like IFNULL(:3, '-1') OR PRGID = IFNULL(:4, 0)) ORDER BY btype asc LIMIT 1",

/* 1. Query to get booking info from planner db */
/*  Adding LIMIT 1 to get only first row data for TBR recurrence daily/Mon_to_Fri */
    "SELECT %s FROM PLANNER WHERE   \
    SHWITM = IFNULL(:1, SHWITM) AND DELETD = IFNULL(:2, DELETD) \
    AND (INSID like IFNULL(:3,'') OR PRGID = IFNULL(:4, 0) OR SGNHDL = IFNULL(:5, -1))  LIMIT 1",

/* 2. Query to get signup date for validation during bookings */
    "SELECT AUTOID FROM SIGNUP \
        WHERE (ProDel = 0) AND AUTOID = ifnull(:1, AUTOID) \
        AND CRID LIKE ifnull(:2, CRID) ",

/* 3. Query to get count from planner and signup dbs for input filters (mainly used in planner API) */
/* BTYPE value = 4, is mapped to [F_XBOOKING_TYPE_PUSH{Content is pushed}] */
/* BTYPE value = 6, is mapped to [F_XBOOKING_TYPE_RECURRING{Whether the booking is recurring or single} + F_XBOOKING_TYPE_PUSH] */
    "SELECT COUNT(*) FROM ( \
    SELECT 1 FROM PLANNER \
    WHERE (SHWITM = 1) AND (BTYPE NOT IN (4,6))\
    AND (DELETD = 0) \
        AND ((((:1 = 1 AND PLANNER.MANREC = 1 AND (FAILED = ifnull(:2,FAILED) OR (FAILED=:3 AND RCBOST \
            in ( ifnull(:4,RCBOST), ifnull(:5,-1), ifnull(:6,-1), ifnull(:7,-1), ifnull(:8,-1), ifnull(:9,-1)))) \
            AND PLANNER.CPST in ( ifnull(:10,PLANNER.CPST), ifnull(:11,-1), ifnull(:12,-1))) \
        OR \
        (:13 = 1 AND PLANNER.MANREC != 1 AND DOWNLD != 1 AND (FAILED = ifnull(:14,FAILED) OR (FAILED = :15 \
            AND RCBOST in ( ifnull(:16,RCBOST), ifnull(:17,-1), ifnull(:18,-1), ifnull(:19,-1), ifnull(:20,-1), \
            ifnull(:21,-1)))) AND PLANNER.CPST in ( ifnull(:22,PLANNER.CPST), ifnull(:23,-1), ifnull(:24,-1)) \
            AND BTYPE in ( ifnull(:25,BTYPE), ifnull(:26,0), ifnull(:27,0)) AND (SRSID is ifnull(:28,SRSID) OR \
            SRSID is ifnull(:29,-1) OR SRSID is ifnull(:30,-1) OR SRSID is ifnull(:31,-1))  \
            AND (CASE :32   \
                WHEN 1 THEN \
                    (CASE WHEN SRSID IS NULL THEN PLANNER.PRGID \
                      ELSE (SRSID NOT IN (SELECT cast(ltrim(CRID, \""DP_CRID_SERIES_START"\") as int) \
                        From SIGNUP WHERE ProDel = 0)) \
                      END)  \
                WHEN 2 THEN SRSID NOT NULL AND SRSID != 0 \
                ELSE EVTREF  \
                END)) \
        OR \
        (:33 = 1 AND DOWNLD = 1 AND (FAILED = ifnull(:34,FAILED) OR (FAILED = :35 AND DDBOST in \
            ( ifnull(:36,DDBOST), ifnull(:37,0), ifnull(:38,0), ifnull(:39,0), ifnull(:40,0), ifnull(:41,0)))) \
            AND PLANNER.CPST in ( ifnull(:42,PLANNER.CPST), ifnull(:43,-1), ifnull(:44,-1)))) "
#ifdef ENABLE_SYNC_AND_GO
       "AND (CASE :45 \
            WHEN 1 THEN (PLANNER.PRGID IN (SELECT PRGID FROM TRANSCODE where ((CASE :46 WHEN 1 THEN TRNERR != 0 \
                ELSE TRNERR != TRNERR END) OR (TRNERR = :47 AND TRSTAT in ( ifnull(:48,TRSTAT), ifnull(:49,0), \
                ifnull(:50, 0), ifnull(:51,0), ifnull(:52,0), ifnull(:53,0)))) AND TRANSCODE.CPST in \
                (ifnull( :54,TRANSCODE.CPST), ifnull(:55,-1), ifnull(:56,-1)) GROUP BY TRANSCODE.PRGID)) \
            ELSE PLANNER.PRGID = PLANNER.PRGID END)"
#endif /* ENABLE_SYNC_AND_GO */
        ") OR \
        (:57 = 1 AND STGREM = 1 AND REMSHN = ifnull(:58,REMSHN)))\
        AND (VIEWED = ifnull(:59, VIEWED)) \
        AND (TITLE LIKE ifnull(:60, TITLE) ESCAPE \""DP_QSEARCH_ESCAPE_SEQUENCE"\") \
        AND PLANNER.PRGID=ifnull(:61, PLANNER.PRGID) \
        AND PLANNER.ISKEEP=ifnull(:62, PLANNER.ISKEEP) "
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
        "AND (CASE :63 WHEN 1 THEN BTYPE >= 32768 ELSE BTYPE < 32768 END)"
#endif /* ENABLE_REMOTE_OPERATOR_BOOKING */
        "GROUP BY CASE :32 WHEN 1 then (CASE WHEN SRSID IS NULL THEN PLANNER.PRGID ELSE SRSID END)   \
                          WHEN 2 THEN SRSID \
                          ELSE PLANNER.PRGID END    \
        HAVING MAX(ESTIME)  \
    UNION ALL \
    SELECT 1 FROM SIGNUP \
        WHERE (ProDel = 0) \
        AND (AUTOID = ifnull(:64, AUTOID)) \
        AND (SHNME LIKE ifnull(:65,SHNME)) \
        AND (TYPE in ( ifnull(:66,TYPE), ifnull(:67,0), ifnull(:68,0))) \
        AND (CRID LIKE ifnull(:69,CRID) OR CRID LIKE ifnull(:70,0) OR CRID LIKE ifnull(:71,0) OR CRID LIKE ifnull(:72,0))) ",

/* 4. Query to get data from planner and signup dbs for input filters (mainly used in planner API) */
/* WARNING : Bind index in these queries should be in snyc with DPA_REF_PLANNER_SIGNUP_QUERY_INDEX enum */
/* BTYPE value = 4, is mapped to [F_XBOOKING_TYPE_PUSH{Content is pushed}] */
/* BTYPE value = 6, is mapped to [F_XBOOKING_TYPE_RECURRING{Whether the booking is recurring or single} + F_XBOOKING_TYPE_PUSH] */
/* Applied having condition for grouping with recent items */

    "SELECT * FROM ( \
    SELECT %s FROM PLANNER \
    WHERE (SHWITM = 1) AND (BTYPE NOT IN (4,6))\
    AND (DELETD = 0) \
        AND ((((:1 = 1 AND PLANNER.MANREC = 1 AND (FAILED = ifnull(:2,FAILED) OR (FAILED=:3 AND RCBOST \
            in ( ifnull(:4,RCBOST), ifnull(:5,-1), ifnull(:6,-1), ifnull(:7,-1), ifnull(:8,-1), ifnull(:9,-1)))) \
            AND PLANNER.CPST in ( ifnull(:10,PLANNER.CPST), ifnull(:11,-1), ifnull(:12,-1))) \
        OR \
        (:13 = 1 AND PLANNER.MANREC != 1 AND DOWNLD != 1 AND (FAILED = ifnull(:14,FAILED) OR (FAILED = :15 \
            AND RCBOST in ( ifnull(:16,RCBOST), ifnull(:17,-1), ifnull(:18,-1), ifnull(:19,-1), ifnull(:20,-1), \
            ifnull(:21,-1)))) AND PLANNER.CPST in ( ifnull(:22,PLANNER.CPST), ifnull(:23,-1), ifnull(:24,-1)) \
            AND BTYPE in ( ifnull(:25,BTYPE), ifnull(:26,0), ifnull(:27,0)) AND (SRSID is ifnull(:28,SRSID) OR \
            SRSID is ifnull(:29,-1) OR SRSID is ifnull(:30,-1) OR SRSID is ifnull(:31,-1))  \
            AND (CASE :32   \
                WHEN 1 THEN \
                    (CASE WHEN SRSID IS NULL THEN PLANNER.PRGID \
                      ELSE (SRSID NOT IN (SELECT cast(ltrim(CRID, \""DP_CRID_SERIES_START"\") as int) \
                        From SIGNUP WHERE ProDel = 0)) \
                      END)  \
                WHEN 2 THEN SRSID NOT NULL AND SRSID != 0 \
                ELSE EVTREF  \
                END)) \
        OR \
        (:33 = 1 AND DOWNLD = 1 AND (FAILED = ifnull(:34,FAILED) OR (FAILED = :35 AND DDBOST in \
            ( ifnull(:36,DDBOST), ifnull(:37,0), ifnull(:38,0), ifnull(:39,0), ifnull(:40,0), ifnull(:41,0)))) \
            AND PLANNER.CPST in ( ifnull(:42,PLANNER.CPST), ifnull(:43,-1), ifnull(:44,-1)))) "
#ifdef ENABLE_SYNC_AND_GO
       "AND (CASE :45 \
                WHEN 1 THEN (PLANNER.PRGID IN (SELECT PRGID FROM TRANSCODE where ((CASE :46 WHEN 1 THEN TRNERR != 0 \
                    ELSE TRNERR != TRNERR END) OR (TRNERR = :47 AND TRSTAT in ( ifnull(:48,TRSTAT), ifnull(:49,0), \
                    ifnull(:50, 0), ifnull(:51,0), ifnull(:52,0), ifnull(:53,0)))) AND TRANSCODE.CPST in \
                    (ifnull( :54,TRANSCODE.CPST), ifnull(:55,-1), ifnull(:56,-1)) GROUP BY TRANSCODE.PRGID)) \
                ELSE PLANNER.PRGID = PLANNER.PRGID END)"
#endif /* ENABLE_SYNC_AND_GO */
        ") OR \
        (:57 = 1 AND STGREM = 1 AND REMSHN = ifnull(:58,REMSHN)))\
        AND (VIEWED = ifnull(:59, VIEWED)) \
        AND (TITLE LIKE ifnull(:60, TITLE) ESCAPE \""DP_QSEARCH_ESCAPE_SEQUENCE"\") \
        AND PLANNER.PRGID=ifnull(:61, PLANNER.PRGID) \
        AND PLANNER.ISKEEP=ifnull(:62, PLANNER.ISKEEP) "
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
        "AND (CASE :63 WHEN 1 THEN BTYPE >= 32768 ELSE BTYPE < 32768 END)"
#endif /* ENABLE_REMOTE_OPERATOR_BOOKING */
        "GROUP BY CASE :32 WHEN 1 then (CASE WHEN SRSID IS NULL THEN PLANNER.PRGID ELSE SRSID END)   \
                          WHEN 2 THEN SRSID \
                          ELSE PLANNER.PRGID END    \
        HAVING MAX(ESTIME)  \
    UNION ALL \
    SELECT %s FROM SIGNUP \
        WHERE (ProDel = 0) \
        AND (AUTOID = ifnull(:64, AUTOID)) \
        AND (SHNME LIKE ifnull(:65,SHNME)) \
        AND (TYPE in ( ifnull(:66,TYPE), ifnull(:67,0), ifnull(:68,0))) \
        AND (CRID LIKE ifnull(:69,CRID) OR CRID LIKE ifnull(:70,0) OR CRID LIKE ifnull(:71,0) OR CRID LIKE ifnull(:72,0))) \
    ORDER BY \
    CASE :73 WHEN 1 THEN sort_by_title WHEN 2 THEN sort_by_date WHEN 3 THEN sort_by_type END ASC, \
    CASE :74 WHEN 1 THEN sort_by_title WHEN 2 THEN sort_by_date WHEN 3 THEN sort_by_type END DESC, \
    CASE :75 WHEN 1 THEN sort_by_title WHEN 2 THEN sort_by_date WHEN 3 THEN sort_by_type END ASC, \
    CASE :76 WHEN 1 THEN sort_by_title WHEN 2 THEN sort_by_date WHEN 3 THEN sort_by_type END DESC \
    LIMIT :77, :78 ",

/* 5. Query to get count from planner table with provided filters
 * WARNING : Bind index of this query should be in snyc with
 *            DPA_JSON_REF_GET_COUNT_QRY_BIND_INDEX enum */
    "SELECT COUNT(PRGID) FROM PLANNER \
    WHERE SHWITM = 1 AND BTYPE NOT IN (4,6) AND DELETD = 0  \
    AND SRSID = IFNULL(:1, SRSID)   \
    AND FAILED = IFNULL(:2, FAILED) \
    AND RCBOST in ( ifnull(:3,RCBOST), ifnull(:4,-1), ifnull(:5,-1), ifnull(:6,-1), ifnull(:7,-1), ifnull(:8,-1))"

#ifdef ENABLE_SYNC_AND_GO
/* 6. Query to get data from transcode table for input transcode filters (mainly used in planner API with transcode filters) */
/* WARNING : Bind index in these queries should be in snyc with DPA_REF_TRANSCODE_QUERY_INDEX enum */
    ,"SELECT %s FROM TRANSCODE \
    WHERE ((CASE :1 WHEN 1 THEN TRNERR != 0 WHEN -1 THEN TRNERR != TRNERR ELSE TRNERR = TRNERR END) OR \
        (TRNERR = :2 AND TRSTAT in ( ifnull(:3,TRSTAT), ifnull(:4,0), ifnull(:5, 0), ifnull(:6,0), ifnull(:7,0),\
        ifnull(:8,0)))) AND TRANSCODE.CPST in (ifnull(:9,TRANSCODE.CPST), ifnull(:10,-1), ifnull(:11,-1)) \
        AND TRANSCODE.PRGID in (ifnull(:12,TRANSCODE.PRGID)) "
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    ,"SELECT %s FROM SIGNUP INNER JOIN TRANS_SIGNUP ON SIGNUP.AUTOID = TRANS_SIGNUP.AUTOID \
        WHERE (SIGNUP.AUTOID = ifnull(:1, SIGNUP.AUTOID)) AND (TRANS_SIGNUP.TRFLAG & ifnull(:2, 0) == 0)"
#endif
#endif /* ENABLE_SYNC_AND_GO */
#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
    /* 8. Query to get count  from planner table for input search string filters which matches to TITLE and SYNOPSIS */
    /* WARNING : Bind index in these queries should be in snyc with DPA_REF_PLANNER_ENHANCED_SEARCH_COUNT_QUERY_INDEX enum */
    ,"SELECT COUNT(*) FROM ( SELECT * FROM PLANNER \
    WHERE (SHWITM = 1) AND (BTYPE NOT IN (4,6)) \
    AND (DELETD = 0) \
    AND( (TITLE GLOB ifnull(:1, TITLE) ) \
     OR (SYNPS GLOB ifnull(:1, SYNPS) )))",

/* 9. Query to get data  from planner table for input search string which matches to TITLE and SYNOPSIS */
/* WARNING : Bind index in these queries should be in snyc with DPA_REF_PLANNER_ENHANCED_SEARCH_DATA_QUERY_INDEX enum */
    " SELECT * FROM ( SELECT %s, 2 as SortOrder FROM PLANNER    \
    WHERE (SHWITM = 1) AND (BTYPE NOT IN (4,6))\
    AND (DELETD = 0) \
    AND (SYNPS GLOB ifnull(:1, SYNPS)) \
    UNION  \
    SELECT %s, 1 as SortOrder FROM PLANNER \
    WHERE (SHWITM = 1) AND (BTYPE NOT IN (4,6)) \
    AND (DELETD = 0) \
    AND (TITLE GLOB ifnull(:1, TITLE))) \
    GROUP BY PRGID  \
    ORDER BY \
    CASE :2 WHEN 1 THEN SortOrder WHEN 2 THEN sort_by_date END ASC, \
    CASE :3 WHEN 1 THEN SortOrder WHEN 2 THEN sort_by_date END DESC \
    LIMIT :4, :5 "
#endif /* FEATURE_ENHANCED_PLANNER_SEARCH */
};
char* ref_reminder_prep_sql_queries[] = {

    /* 0. Query to get the rows count from reminder db*/
    "SELECT count(*) FROM PLANNER",

    /* 1. Query to get reminder booking info from reminder db */
    "SELECT %s FROM PLANNER WHERE (INSID like IFNULL(:1,'') OR PRGID = IFNULL(:2, 0))  LIMIT 1",

    /* 2. Query to get all reminder booking info from reminder db*/
    "SELECT %s FROM PLANNER"
};

/************************internal functions declarations **********************************/

static void ProcessDBClientCallback(DBC_CLIENT_HANDLE handle,
                            ULONG event, void *payload);

static SYSTEM_STATUS PlannerBookingInfoSelectFields(UBYTE *sql_stmt);
static SYSTEM_STATUS ReminderBookingInfoSelectFields(UBYTE *sql_stmt);


/*****************************************************************************
* Function Name : DPA_JSON_RegisterWithEMD
* Description   : Register with EMD
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_RegisterWithEMD(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_RegisterWithEMD");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    client_info.callback = (DBC_CallbackFunction)ProcessDBClientCallback;
    client_info.db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK | DBC_DB_PLANNER_MASK;
    strcpy_s((char*)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, (const char*) DPA_REF_COMP_NAME);
    if (DP_API_STATUS_NOT_OK == (status =
            DBC_RegisterClient(&client_info, &f_ref_db_client_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_RegisterWithEMD: DBC_RegisterClient Failed.."));
    }
    else
    {
        status = DBP_RegisterClientHandle(f_ref_db_client_handle);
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
SYSTEM_STATUS DPA_JSON_REF_DeRegisterWithEMD(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_DeRegisterWithEMD");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_NOT_OK ==
        (status = DBC_DeRegisterClient(f_ref_db_client_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_DeRegisterWithEMD: DBC_DeRegisterClient Failed.."));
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
DBC_CLIENT_HANDLE DPA_JSON_REF_GetDBClientHandle(void)
{
    return f_ref_db_client_handle;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareStaticQueries
* Description   : Prepares all static Queries
* Parameters    : void
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_PrepareStaticQueries(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PrepareStaticQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_PrepareContentQueries()))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_PrepareContentQueries STATUS[0x%x]", status));
    }
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_PrepareServiceQueries()))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_PrepareServiceQueries STATUS[0x%x]", status));
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_PreparePVRSignUpQueries()))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_PreparePVRSignUpQueries STATUS[0x%x]", status));
    }
#endif /* PPVR_SERIES_SUPPORTED */
    else
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_PrepareServiceQueries(void)
{
    USHORT sql_stmt_idx = 0;
    USHORT stmt_index = 0;
    UBYTE  *sql_buff = NULL;
    ULONG  sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_REF_GetDBClientHandle();
    sqlite3 *service_db_handle = NULL;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();


    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PrepareServiceQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                                DBC_DB_ACCESS_TYPE_READ, &service_db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else
    {
        /* MAX prepare statements should be less than REF_MAX_PREPARE_STATEMENT_SETS */
        for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
        {
            if (REF_IS_DB_STMTS_PREPARED(f_ref_service_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("Service DB stmts set [%d] already prepared.", stmt_index));
                continue;
            }

            for (sql_stmt_idx = 0; sql_stmt_idx < REF_PREP_STMT_MAX_SERVICE_QUERY; sql_stmt_idx++)
            {
                sql_buff = (UBYTE *)ref_serv_prep_sql_queries[sql_stmt_idx];

                DIAG_LOG_INFO(g_dp_diag_segment_id,("REF SERV SQL QUERY INDEX[%d] :\n%s\n",
                    sql_stmt_idx, sql_buff));

                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(service_db_handle,
                    (const char *)sql_buff, strnlen_s((const char*)sql_buff, REF_MAX_PREP_QUERY_LEN),
                    &f_ref_service_prep_stmt_handles[stmt_index].ref_serv_prep_stmt_list[sql_stmt_idx],
                    NULL)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                        "Error while Preparing service Query INDEX[%d]:ERROR[%s]\n [%s]",
                        sql_stmt_idx, sqlite3_errmsg(service_db_handle), sql_buff));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }

            if (status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE)
            {
                  REF_DB_STMTS_PREPARED(f_ref_service_prep_stmt_handles[stmt_index]);
                  status = DP_API_STATUS_OK;
            }
            else
            {
                DPA_JSON_REF_ReleaseServiceQueries();
            }
        }
    }

    if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(client_handle,
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to release DB access"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_ReleaseServiceQueries(void)
{
    USHORT prep_stmt_index = 0;
    USHORT stmt_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ReleaseServiceQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

	pthread_mutex_lock(&f_ref_service_access_lock);

    for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
    {
        if (!REF_IS_DB_STMTS_PREPARED(f_ref_service_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        for(prep_stmt_index = 0;
        prep_stmt_index < REF_PREP_STMT_MAX_SERVICE_QUERY; prep_stmt_index++)
        {
            if (f_ref_service_prep_stmt_handles[stmt_index].
                            ref_serv_prep_stmt_list[prep_stmt_index])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    f_ref_service_prep_stmt_handles[stmt_index].
                            ref_serv_prep_stmt_list[prep_stmt_index]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                f_ref_service_prep_stmt_handles[stmt_index].
                    ref_serv_prep_stmt_list[prep_stmt_index] = NULL;
            }
        }

        if (status == DP_API_STATUS_OK)
        {
            REF_DB_STMTS_RELEASED(f_ref_service_prep_stmt_handles[stmt_index]);
        }

    }

	pthread_mutex_unlock(&f_ref_service_access_lock);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef PPVR_SERIES_SUPPORTED
SYSTEM_STATUS DPA_JSON_REF_PreparePVRSignUpQueries(void)
{
    USHORT sql_stmt_idx = 0;
    USHORT stmt_index = 0;
    UBYTE *sql_buff = NULL;
    UBYTE *planner_select_buff = NULL, *signup_select_buff = NULL;
#ifdef ENABLE_SYNC_AND_GO
    UBYTE *transcode_select_buff = NULL;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    UBYTE *transcode_signup_select_buff = NULL;
#endif
#endif /* ENABLE_SYNC_AND_GO */
    ULONG  sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PreparePVRSignUpQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!(sql_buff = DPA_JSON_Malloc(REF_MAX_PLANNER_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Actual Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (!(planner_select_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Actual Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (!(signup_select_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Actual Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DP_API_STATUS_OK;

        /* MAX prepare statements should be less than REF_MAX_PREPARE_STATEMENT_SETS */
        for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
        {

            status = DP_DB_AcquirePvrSignupReadHandle(&(f_ref_pvr_signup_prep_stmt_handles[stmt_index].pvr_signup_db_handle));
            if (!SYSTEM_STATUS_IS_OK(status) ||
                NULL == f_ref_pvr_signup_prep_stmt_handles[stmt_index].pvr_signup_db_handle ||
                (NULL == f_ref_pvr_signup_prep_stmt_handles[stmt_index].pvr_signup_db_handle->db_read_handle))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Planner/signUp db handle is not available [0x%x]",status));
                continue;
            }

            if (REF_IS_DB_STMTS_PREPARED(f_ref_pvr_signup_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("PVR Signup DB stmts set [%d] already prepared.", stmt_index));
                continue;
            }

            for (sql_stmt_idx = 0; sql_stmt_idx < REF_PREP_STMT_MAX_PVR_SIGNUP_QUERY; sql_stmt_idx++)
            {
                memset_s((char *)sql_buff, REF_MAX_PLANNER_PREP_QUERY_LEN, 0, REF_MAX_PLANNER_PREP_QUERY_LEN);

                switch (sql_stmt_idx)
                {
                    case REF_PREP_STMT_IDX_GET_BOOKING_INFO_FROM_ID:
                        if (SYSTEM_STATUS_IS_OK(status =
                            PlannerBookingInfoSelectFields(planner_select_buff)))
                        {
                            sprintf((char *)sql_buff, ref_pvr_signup_prep_sql_queries[sql_stmt_idx],
                            (char *)planner_select_buff);
                        }
                        break;

                    case REF_PREP_STMT_IDX_GET_PLANNER_SIGNUP_ITEMS_DATA:
                        /* Getting Planner & SignUp select fields*/
                        if (SYSTEM_STATUS_IS_OK(status =
                            DPA_JSON_REF_GetPVRPreparedQuerySelectFields(
                                planner_select_buff, signup_select_buff)))
                        {
                            /* Combining select fields with data prepared query */
                            sprintf((char *)sql_buff,
                                ref_pvr_signup_prep_sql_queries[sql_stmt_idx],
                                (char *)planner_select_buff,
                                (char *)signup_select_buff);
                        }
                        break;

#ifdef ENABLE_SYNC_AND_GO
                    case REF_PREP_STMT_IDX_GET_PLANNER_TRANSCODE_ITEMS_DATA:
                        if(transcode_select_buff == NULL)
                        {
                            /* Getting Transcode select fields*/
                            status = DPA_JSON_REF_GetTranscodePreparedQuerySelectFields(
                                &transcode_select_buff);
                        }
                        if(SYSTEM_STATUS_IS_OK(status))
                        {
                            /* Combining select fields with data prepared query */
                            sprintf((char *)sql_buff, ref_pvr_signup_prep_sql_queries[sql_stmt_idx],
                                (char *)transcode_select_buff);
                        }
                        break;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                    case REF_PREP_STMT_IDX_GET_PLANNER_TRANS_SIGNUP_ITEMS_DATA:
                        if(transcode_signup_select_buff == NULL)
                        {
                            /* Getting Transcode select fields*/
                            status = DPA_JSON_REF_GetTranscodeSignupPreparedQuerySelectFields(
                                &transcode_signup_select_buff);
                        }
                        if(SYSTEM_STATUS_IS_OK(status))
                        {
                            /* Combining select fields with data prepared query */
                            sprintf((char *)sql_buff, ref_pvr_signup_prep_sql_queries[sql_stmt_idx],
                                (char *)transcode_signup_select_buff);
                        }
                        break;
#endif
#endif /* ENABLE_SYNC_AND_GO */
#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
                    case REF_PREP_STMT_IDX_GET_PLANNER_ENHANCED_SEARCH_ITEMS_DATA:
                        /* Getting Planner select fields*/
                        if (SYSTEM_STATUS_IS_OK(status =
                            DPA_JSON_REF_Get_PlannerPreparedQuerySelectFields(planner_select_buff)))
                        {
                            /* Combining select fields with data prepared query */
                            sprintf((char *)sql_buff,
                                ref_pvr_signup_prep_sql_queries[sql_stmt_idx],
                                (char *)planner_select_buff, (char *)planner_select_buff);
                        }
                        break;
#endif /* FEATURE_ENHANCED_PLANNER_SEARCH */

                    default:
                        sprintf((char *)sql_buff, ref_pvr_signup_prep_sql_queries[sql_stmt_idx]);
                        break;
                }

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_INFO(g_dp_diag_segment_id,(
                        "Not preparing stamtents because some error occured STATUS[0x%x]", status));
                    break;
                }

                DIAG_LOG_INFO(g_dp_diag_segment_id,("REF PLANNER SIGNUP TRANSCODE SQL QUERY INDEX[%d] :\n%s\n",
                    sql_stmt_idx, sql_buff));

                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                    f_ref_pvr_signup_prep_stmt_handles[stmt_index].pvr_signup_db_handle->db_read_handle,
                    (const char *)sql_buff, strnlen_s((const char*)sql_buff, REF_MAX_PLANNER_PREP_QUERY_LEN),
                    &f_ref_pvr_signup_prep_stmt_handles[stmt_index].ref_pvr_signup_prep_stmt_list[sql_stmt_idx],
                    NULL)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                        "Error while Preparing PVR Signup Query TRANSCODE INDEX[%d]:ERROR[%s]\n [%s]", sql_stmt_idx,
                        sqlite3_errmsg(
                        f_ref_pvr_signup_prep_stmt_handles[stmt_index].pvr_signup_db_handle->db_read_handle),
                        sql_buff));

                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }

            if (status == DP_API_STATUS_OK)

            {
                REF_DB_STMTS_PREPARED(f_ref_pvr_signup_prep_stmt_handles[stmt_index]);
                status = DP_API_STATUS_OK;
            }
            else
            {
                DPA_JSON_REF_ReleasePVRSignUpQueries();
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                    "Releasing the prepared queries and exiting the loop "));
                break;
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(sql_buff)))
    {
        sql_buff = NULL;
    }

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(planner_select_buff)))
    {
        planner_select_buff = NULL;
    }

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(signup_select_buff)))
    {
        signup_select_buff = NULL;
    }

#ifdef ENABLE_SYNC_AND_GO
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(transcode_select_buff)))
    {
        transcode_select_buff = NULL;
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(transcode_signup_select_buff)))
    {
        transcode_signup_select_buff = NULL;
    }
#endif
#endif /* ENABLE_SYNC_AND_GO */

    if(sql_buff || planner_select_buff || signup_select_buff
#ifdef ENABLE_SYNC_AND_GO
        || transcode_select_buff
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        || transcode_signup_select_buff
#endif
#endif /* ENABLE_SYNC_AND_GO */
    )
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_ReleasePVRSignUpQueries(void)
{
    USHORT prep_stmt_index = 0;
    USHORT stmt_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ReleasePVRSignUpQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

	pthread_mutex_lock(&f_ref_pvr_signup_access_lock);

    for(stmt_index = 0; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
    {
        if (!REF_IS_DB_STMTS_PREPARED(f_ref_pvr_signup_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        for(prep_stmt_index = 0;
        prep_stmt_index < REF_PREP_STMT_MAX_PVR_SIGNUP_QUERY; prep_stmt_index++)
        {
            if (f_ref_pvr_signup_prep_stmt_handles[stmt_index].
                            ref_pvr_signup_prep_stmt_list[prep_stmt_index])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    f_ref_pvr_signup_prep_stmt_handles[stmt_index].
                            ref_pvr_signup_prep_stmt_list[prep_stmt_index]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                f_ref_pvr_signup_prep_stmt_handles[stmt_index].
                    ref_pvr_signup_prep_stmt_list[prep_stmt_index] = NULL;
            }
        }

        if (status == DP_API_STATUS_OK)
        {
            REF_DB_STMTS_RELEASED(f_ref_pvr_signup_prep_stmt_handles[stmt_index]);
            DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER,
                f_ref_pvr_signup_prep_stmt_handles[stmt_index].pvr_signup_db_handle);
        }

    }

	pthread_mutex_unlock(&f_ref_pvr_signup_access_lock);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

SYSTEM_STATUS DPA_JSON_REF_PrepareContentQueries(void)
{
    SHORT  idx = 0;
    USHORT sql_stmt_idx = 0;
    USHORT prep_stmt_idx = 0;
    USHORT stmt_index = 0;
    UBYTE  *sql_buff = NULL;
    ULONG  sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_REF_GetDBClientHandle();
    sqlite3 *event_db_handle = NULL;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PrepareContentQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    #ifdef ENABLE_IBSI_SUPPORT
    status = DBC_IBSI_AcquireDBAccess(client_handle,
            DBC_IBSI_SOURCE_DB_EVENT,
            DBC_DB_ACCESS_TYPE_READ,
            &event_db_handle);
    #else
    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                                DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    #endif

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else if (NULL == (sql_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        /* MAX prepare statements should be less than REF_MAX_PREPARE_STATEMENT_SETS */
        for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
        {
            if (REF_IS_DB_STMTS_PREPARED(f_ref_content_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("Common DB stmts already prepared."));
                continue;
            }

            for (idx = 0; idx < REF_MAX_NUM_DB_DAYS ; idx++)
            {
                for (sql_stmt_idx = 0; sql_stmt_idx < REF_QUERY_INDEX_MAX_QUERIES; sql_stmt_idx++)
                {
                    memset_s((char *)sql_buff, REF_MAX_PREP_QUERY_LEN, 0, REF_MAX_PREP_QUERY_LEN);

                    sprintf((char *)sql_buff, ref_cont_prep_sql_queries[sql_stmt_idx], idx);

                    switch (sql_stmt_idx)
                    {
                        case REF_QUERY_INDEX_GET_CONTENT_FOR_CONTENT_INSTANCE:
                            prep_stmt_idx = REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_INSTANCE + idx;
                            break;

                        case REF_QUERY_INDEX_GET_CONTENT_FOR_CONTENT_SCHEDULE:
                            prep_stmt_idx = REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_SCHEDULE+ idx;
                            break;

                        default:
                            break;
                    }

                    DIAG_LOG_INFO(g_dp_diag_segment_id,("REF SQL QUERY INDEX[%d] [%d -- %d]:\n%s\n",
                        prep_stmt_idx, sql_stmt_idx, idx, sql_buff));

                    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(event_db_handle,
                        (const char *)sql_buff, strnlen_s((const char*)sql_buff, REF_MAX_PREP_QUERY_LEN),
                        &f_ref_content_prep_stmt_handles[stmt_index].ref_cont_prep_stmt_list[prep_stmt_idx],
                        NULL)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                            "Error while Preparing content Query INDEX[%d]:ERROR[%s]\n [%s]",
                            prep_stmt_idx, sqlite3_errmsg(event_db_handle), sql_buff));
                        status = DP_API_STATUS_NOT_OK;
                        f_ref_content_prep_stmt_handles[stmt_index].ref_cont_prep_stmt_list[prep_stmt_idx] = NULL;
                        break;
                    }
                }
            }

            if (status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE)
            {
                  REF_DB_STMTS_PREPARED(f_ref_content_prep_stmt_handles[stmt_index]);
                  status = DP_API_STATUS_OK;
            }
            else
            {
                DPA_JSON_REF_ReleaseContentQueries();
            }
        }
    }

    #ifdef ENABLE_IBSI_SUPPORT
    if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(client_handle,
                    DBC_DB_ACCESS_TYPE_READ, &event_db_handle))
    #else
    if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(client_handle,
                    DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ))
    #endif
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to release DB access"));
    }

    DPA_JSON_Free(sql_buff);
    sql_buff = NULL;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_ReleaseContentQueries(void)
{
    USHORT prep_stmt_index = 0;
    USHORT stmt_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ReleaseContentQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

	pthread_mutex_lock(&f_ref_content_access_lock);

    for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
    {
        if (!REF_IS_DB_STMTS_PREPARED(f_ref_content_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        prep_stmt_index = 0;
        while (prep_stmt_index < REF_PREP_STMT_MAX_CONTENT_QUERY)
        {
            if (f_ref_content_prep_stmt_handles[stmt_index].ref_cont_prep_stmt_list[prep_stmt_index])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    f_ref_content_prep_stmt_handles[stmt_index].ref_cont_prep_stmt_list[prep_stmt_index]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                f_ref_content_prep_stmt_handles[stmt_index].ref_cont_prep_stmt_list[prep_stmt_index] = NULL;
            }
            prep_stmt_index++;
        }

        if (status == DP_API_STATUS_OK)
        {
            REF_DB_STMTS_RELEASED(f_ref_content_prep_stmt_handles[stmt_index]);
        }

    }

	pthread_mutex_unlock(&f_ref_content_access_lock);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_LockAndGetFreeDBHandle(REF_DB_HANDLE_TYPE type,
                                           void **stmt_handle, SHORT *handle_index)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT stmt_index = 0;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_LockAndGetFreeDBHandle");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

        switch(type)
        {
        case REF_CONTENT_DB_HANDLE:
			pthread_mutex_lock(&f_ref_content_access_lock);
			for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
    		{
            if (!REF_IS_DB_STMTS_PREPARED(f_ref_content_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_REF_PrepareContentQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing from service DPA_JSON_REF_PrepareContentQueries"));
                    break;
                }
            }

            if (!REF_IS_DB_HANDLE_USED(f_ref_content_prep_stmt_handles[stmt_index]))
            {
               REF_LOCK_FREE_HANDLE(f_ref_content_prep_stmt_handles[stmt_index]);
               *stmt_handle = f_ref_content_prep_stmt_handles;
				   *handle_index = stmt_index;
               status = DP_API_STATUS_OK;
				   break;
            }

			}
			pthread_mutex_unlock(&f_ref_content_access_lock);
            break;

        case REF_SERVICE_DB_HANDLE:
			pthread_mutex_lock(&f_ref_service_access_lock);
			for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
            {
            if (!REF_IS_DB_STMTS_PREPARED(f_ref_service_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_REF_PrepareServiceQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing service queries [0x%x]", status));
                    break;
                }
            }

            if (!REF_IS_DB_HANDLE_USED(f_ref_service_prep_stmt_handles[stmt_index]))
            {
               REF_LOCK_FREE_HANDLE(f_ref_service_prep_stmt_handles[stmt_index]);
               *stmt_handle = f_ref_service_prep_stmt_handles;
				   *handle_index = stmt_index;
               status = DP_API_STATUS_OK;
				   break;
	            }

            }
			pthread_mutex_unlock(&f_ref_service_access_lock);
            break;

#ifdef PPVR_SERIES_SUPPORTED
        case REF_PVR_SIGNUP_DB_HANDLE:
            /*
             * planner DB and signup DB are only available in
             * 'DVR_SYSTEM_MODE_PVR' mode.
             */
            if (DVR_SYSTEM_MODE_PVR != DBP_GetCurrentSystemMode())
            {
                status = DP_API_STATUS_RESOURCE_DOES_NOT_EXIST;
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("System not in PVR mode, cannot proceed."));
                break;
            }
            pthread_mutex_lock(&f_ref_pvr_signup_access_lock);
            for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
            {
            if (!REF_IS_DB_STMTS_PREPARED(f_ref_pvr_signup_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_REF_PreparePVRSignUpQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing pvr signup queries [0x%x]", status));
                    break;
                }
            }

            if (!REF_IS_DB_HANDLE_USED(f_ref_pvr_signup_prep_stmt_handles[stmt_index]))
            {
               REF_LOCK_FREE_HANDLE(f_ref_pvr_signup_prep_stmt_handles[stmt_index]);
               *stmt_handle = f_ref_pvr_signup_prep_stmt_handles;
				   *handle_index = stmt_index;
               status = DP_API_STATUS_OK;
				   break;
	            }

            }
			pthread_mutex_unlock(&f_ref_pvr_signup_access_lock);
            break;
#endif /* PPVR_SERIES_SUPPORTED */

        case REF_REMINDER_DB_HANDLE:
			pthread_mutex_lock(&f_ref_reminder_access_lock);
			for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
            {
            if (!REF_IS_DB_STMTS_PREPARED(f_ref_reminder_prep_stmt_handles[stmt_index]))
            {
                if (DP_API_STATUS_OK != DPA_JSON_REF_PrepareReminderQueries())
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error while preparing pvr signup queries [0x%x]", status));
                    break;
                }
            }

            if (!REF_IS_DB_HANDLE_USED(f_ref_reminder_prep_stmt_handles[stmt_index]))
            {
               REF_LOCK_FREE_HANDLE(f_ref_reminder_prep_stmt_handles[stmt_index]);
               *stmt_handle = f_ref_reminder_prep_stmt_handles;
				   *handle_index = stmt_index;
               status = DP_API_STATUS_OK;
				   break;
	            }

            }
			pthread_mutex_unlock(&f_ref_reminder_access_lock);
            break;

            default:
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid DB Handle"));
            break;

    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, (" LOCK : HANDLE_REQ_TYPE[%d] HANDLE_INDEX[%d]\n", type, *handle_index));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

SYSTEM_STATUS DPA_JSON_REF_ReleaseLockedDBHandle(REF_DB_HANDLE_TYPE type, SHORT handle_index)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ReleaseLockedDBHandle");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("RELEASE : HANDLE TYPE[%d] INDEX[%d]\n", type, handle_index));

    switch(type)
    {
    case REF_CONTENT_DB_HANDLE:
			pthread_mutex_lock(&f_ref_content_access_lock);
        REF_RELASE_LOCKED_HANDLE(f_ref_content_prep_stmt_handles[handle_index]);
			pthread_mutex_unlock(&f_ref_content_access_lock);
        break;
    case REF_SERVICE_DB_HANDLE:
			pthread_mutex_lock(&f_ref_service_access_lock);
        REF_RELASE_LOCKED_HANDLE(f_ref_service_prep_stmt_handles[handle_index]);
			pthread_mutex_unlock(&f_ref_service_access_lock);
        break;
#ifdef PPVR_SERIES_SUPPORTED
    case REF_PVR_SIGNUP_DB_HANDLE:
			pthread_mutex_lock(&f_ref_pvr_signup_access_lock);
        REF_RELASE_LOCKED_HANDLE(f_ref_pvr_signup_prep_stmt_handles[handle_index]);
			pthread_mutex_unlock(&f_ref_pvr_signup_access_lock);
        break;
#endif /* #ifdef PPVR_SERIES_SUPPORTED */
    case REF_REMINDER_DB_HANDLE:
			pthread_mutex_lock(&f_ref_reminder_access_lock);
        REF_RELASE_LOCKED_HANDLE(f_ref_reminder_prep_stmt_handles[handle_index]);
			pthread_mutex_unlock(&f_ref_reminder_access_lock);
        break;
    default:
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Handle"));
        status = DP_API_STATUS_NOT_OK;
        break;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

sqlite3_stmt *DPA_JSON_REF_PrepareNewServiceQuery(
        REF_SERVICE_PREP_STMT_INDEX stmt_index)

{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    sqlite3_stmt *sql_stmt = NULL;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_REF_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PrepareNewServiceQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (stmt_index >= REF_PREP_STMT_MAX_SERVICE_QUERY)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid stmt index[%d] MAX index[%d]",
            stmt_index, REF_PREP_STMT_MAX_SERVICE_QUERY));
        return NULL;
    }

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(db_handle,
                        ref_serv_prep_sql_queries[stmt_index],
                        strnlen_s(ref_serv_prep_sql_queries[stmt_index],
                        REF_MAX_PREP_QUERY_LEN),
                        &sql_stmt, NULL))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("service query preparation failed. for index[%d] STATUS[%s]\n",
            stmt_index, sqlite3_errmsg(db_handle)));
        sql_stmt = NULL;
    }

    if(db_handle && (!SYSTEM_STATUS_IS_OK(DBC_ReleaseDBAccess(client_handle,
        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed in DPA_JSON_REF_PrepareNewServiceQuery DBC_ReleaseDBAccess..."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return sql_stmt;

}


sqlite3_stmt *DPA_JSON_REF_PrepareNewContentQuery(
               REF_CONTENT_PREP_STMT_INDEX stmt_index, USHORT db_index)
{
    sqlite3_stmt *sql_stmt = NULL;
    UBYTE *sql_buff = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_REF_GetDBClientHandle();
    sqlite3 *event_db_handle = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PrepareNewContentQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (stmt_index >= REF_PREP_STMT_MAX_CONTENT_QUERY)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid stmt index[%d] MAX index[%d]",
            stmt_index, REF_PREP_STMT_MAX_CONTENT_QUERY));
        return NULL;
    }

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                                DBC_DB_ACCESS_TYPE_READ, &event_db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else
    {
        if (NULL == (sql_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Malloc failed during Prepare Static Query "));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            sprintf((char *)sql_buff, ref_cont_prep_sql_queries[stmt_index], db_index);

            if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(event_db_handle,
                (const char *)sql_buff, strnlen_s((const char *)sql_buff,
                REF_MAX_PREP_QUERY_LEN), &sql_stmt, NULL))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                    "Error while Preparing content Query INDEX[%d]:ERROR[%s]\n [%s]",
                    stmt_index, sqlite3_errmsg(event_db_handle), sql_buff));
            }

            DPA_JSON_Free(sql_buff);
            sql_buff = NULL;
        }

        if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(client_handle,
                                DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to release DB access"));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return sql_stmt;
}

void DPA_JSON_REF_ReleasePreparedQuery(sqlite3_stmt *sql_stmt)

{
    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ReleasePreparedQuery");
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

/************************internal functions definitions **********************************/

/*****************************************************************************
* Function Name : ProcessDBClientCallback
* Description   : handling call backs from emd
* Parameters    : DBC_CLIENT_HANDLE, event, payload
* Returns       : void
*****************************************************************************/
static void ProcessDBClientCallback(DBC_CLIENT_HANDLE handle,
        ULONG event, void *payload)
{

#ifdef ENABLE_IBSI_SUPPORT
    DBC_IBSI_INFO *ibsi_info  = {0};
    DBC_NOTIFY_PL *l_payload = (DBC_NOTIFY_PL *)payload;
    char *sub_str = NULL;
#endif

    DIAG_DECLARE_FUNCTION("ProcessDBClientCallback");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(event)
    {
#ifndef ENABLE_IBSI_SUPPORT
        case EVENT_DBE_DB_OPENED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBE_OPENED NOTIFICATION"));
            DPA_JSON_REF_PrepareContentQueries();
            break;

        case EVENT_DBE_DB_CLOSED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBE_DB_CLOSED NOTIFICATION"));
            DPA_JSON_REF_ReleaseContentQueries();
            break;
#else
        case EVENT_IBSI_DB_OPENED:
        case EVENT_IBSI_DB_CLOSED:
        case EVENT_IBSI_DB_LANG_CHANGE:
            DIAG_LOG_INFO(g_dp_diag_segment_id,(
                "Got IBSI notification event : [%lu].", event));

            ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;

            if (EOK != strstr_s((char*)ibsi_info->file_name, IBSI_MAX_FILE_NAME_LENGTH,
                    DIRECTORY_STR, DIRECTORY_STR_LEN, &sub_str))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                "ignoring notification(not directory db)[%s] ", ibsi_info->file_name));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(DP_IBSI_PostEventToDPTask( event,
                                        ibsi_info, sizeof(DBC_IBSI_INFO))))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                "not able to post event to DP_IBSI_task"));
            }
            break;
#endif

        case EVENT_DBP_DB_CREATED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBP_DB_CREATED NOTIFICATION"));
            break;

        case EVENT_DBP_DB_CLOSED:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("EVENT_DBP_DB_CLOSED NOTIFICATION"));
#ifdef PPVR_SERIES_SUPPORTED
            DPA_JSON_REF_ReleasePVRSignUpQueries();
            DP_DB_CloseAllPvrSignupReadHandles();
            DBP_ConfirmStopDeviceActivity();
#endif /* PPVR_SERIES_SUPPORTED */
            break;

        default:
            DIAG_LOG_INFO(g_dp_diag_segment_id,("OTHER NOTIFICATION : [%lu]", event));
            break;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static SYSTEM_STATUS PlannerBookingInfoSelectFields(UBYTE *sql_stmt)
{
    int32_t query_count = 0;

    query_count += sprintf((char*)(sql_stmt + query_count), "%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SIGNUP_HDL_ID));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_INSTANCE_ID));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_REASON));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_START_TIME));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_STATUS));

    /* These below two fields are added for reminders */
    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_REMINDER_SHOWN));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_MANUAL_RECORD));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));

    return DP_API_STATUS_OK;
}
static SYSTEM_STATUS ReminderBookingInfoSelectFields(UBYTE *sql_stmt)
{
    int32_t query_count = 0;

	query_count += sprintf((char*)(sql_stmt + query_count), "%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_INSTANCE_ID));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
    (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));

	return DP_API_STATUS_OK;
}
SYSTEM_STATUS DPA_JSON_REF_PrepareReminderQueries(void)
{
    USHORT sql_stmt_idx = 0;
    USHORT stmt_index = 0;
    UBYTE *sql_buff = NULL , *reminder_select_buff = NULL;
    ULONG  sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    PVRDB_SQL_HANDLE *reminder_db_handle = NULL;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_PrepareReminderQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


#ifndef ENABLE_MEDIA_GATEWAY
    status = DP_DB_AcquireReminderReadHandle(&reminder_db_handle);

    if (!SYSTEM_STATUS_IS_OK(status) || (NULL == reminder_db_handle ) || (NULL == reminder_db_handle->db_read_handle))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Reminder db handle is not available [0x%x]",status));
        return status;
    }
#endif

    if (!(sql_buff = DPA_JSON_Malloc(REF_MAX_PLANNER_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Actual Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }

    else if (!(reminder_select_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Malloc failed during Actual Prepare Static Query "));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DP_API_STATUS_OK;

        /* MAX prepare statements should be less than REF_MAX_PREPARE_STATEMENT_SETS */
        for(; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
        {

#ifdef ENABLE_MEDIA_GATEWAY
			reminder_db_handle = NULL;
			status = DP_DB_AcquireReminderReadHandle(&reminder_db_handle);

			if (!SYSTEM_STATUS_IS_OK(status) || (NULL == reminder_db_handle ) || (NULL == reminder_db_handle->db_read_handle))
			{
				DIAG_LOG_ERROR(g_dp_diag_segment_id,
					("Reminder db handle is not available [0x%x]",status));
				continue;
			}
#endif

            if (REF_IS_DB_STMTS_PREPARED(f_ref_reminder_prep_stmt_handles[stmt_index]))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("Reminder DB stmts set [%d] already prepared.", stmt_index));
                continue;
            }
            for (sql_stmt_idx = 0; sql_stmt_idx < REF_PREP_STMT_MAX_REMINDER_QUERY; sql_stmt_idx++)
            {
                memset_s((char *)sql_buff, REF_MAX_PLANNER_PREP_QUERY_LEN, 0, REF_MAX_PLANNER_PREP_QUERY_LEN);

                switch (sql_stmt_idx)
                {
                    case REF_PREP_STMT_IDX_GET_REMINDER_ITEM_COUNT:
                        {
                            sprintf((char *)sql_buff, ref_reminder_prep_sql_queries[sql_stmt_idx]);
                        }
                        break;

                    case REF_PREP_STMT_IDX_GET_REMINDER_INFO_FROM_ID:
                        if (SYSTEM_STATUS_IS_OK(status =
                            ReminderBookingInfoSelectFields(reminder_select_buff)))
                        {
                            sprintf((char *)sql_buff, ref_reminder_prep_sql_queries[sql_stmt_idx],
                            (char *)reminder_select_buff);
                        }
                        break;

                     default:
                        sprintf((char *)sql_buff, ref_reminder_prep_sql_queries[sql_stmt_idx]);
                        break;
                }
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_INFO(g_dp_diag_segment_id,(
                        "Not preparing stamtents because some error occured STATUS[0x%x]", status));
                    break;
                }

                DIAG_LOG_INFO(g_dp_diag_segment_id,("REF Reminder SQL QUERY INDEX[%d] :\n%s\n",
                    sql_stmt_idx, sql_buff));

                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(reminder_db_handle->db_read_handle,
                    (const char *)sql_buff, strnlen_s((const char*)sql_buff, REF_MAX_PLANNER_PREP_QUERY_LEN),
                    &f_ref_reminder_prep_stmt_handles[stmt_index].ref_reminder_prep_stmt_list[sql_stmt_idx],
                    NULL)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                        "Error while Preparing Reminder Query INDEX[%d]:ERROR[%s]\n [%s]",
                        sql_stmt_idx, sqlite3_errmsg(reminder_db_handle->db_read_handle), sql_buff));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
            if (status == DP_API_STATUS_OK)
            {
                REF_DB_STMTS_PREPARED(f_ref_reminder_prep_stmt_handles[stmt_index]);
                status = DP_API_STATUS_OK;
            }
            else
            {
                DPA_JSON_REF_ReleaseReminderQueries();
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                    "Releasing the prepared queries and exiting the loop "));
                break;
            }
        }
    }

#ifndef ENABLE_MEDIA_GATEWAY
    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, reminder_db_handle);
#endif

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(sql_buff)))
    {
        sql_buff = NULL;
    }

	if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(reminder_select_buff)))
    {
        reminder_select_buff = NULL;
    }

    if(sql_buff || reminder_select_buff)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_ReleaseReminderQueries(void)
{
    USHORT prep_stmt_index = 0;
    USHORT stmt_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ReleaseReminderQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

	pthread_mutex_lock(&f_ref_reminder_access_lock);

    for(stmt_index = 0; stmt_index < ref_dpa_config_params->ref_max_prepare_statement_sets; stmt_index++)
    {
        if (!REF_IS_DB_STMTS_PREPARED(f_ref_reminder_prep_stmt_handles[stmt_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Already Released/Not prepared"));
            continue;
        }

        for(prep_stmt_index = 0;
        prep_stmt_index < REF_PREP_STMT_MAX_REMINDER_QUERY; prep_stmt_index++)
        {
            if (f_ref_reminder_prep_stmt_handles[stmt_index].
                            ref_reminder_prep_stmt_list[prep_stmt_index])
            {
                if (SQLITE_OK!= DP_SQLITE3_FINALIZE(
                    f_ref_reminder_prep_stmt_handles[stmt_index].
                            ref_reminder_prep_stmt_list[prep_stmt_index]))
                {
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                f_ref_reminder_prep_stmt_handles[stmt_index].
                    ref_reminder_prep_stmt_list[prep_stmt_index] = NULL;
            }
        }

        if (status == DP_API_STATUS_OK)
        {
            REF_DB_STMTS_RELEASED(f_ref_reminder_prep_stmt_handles[stmt_index]);
        }

    }

	pthread_mutex_unlock(&f_ref_reminder_access_lock);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}



