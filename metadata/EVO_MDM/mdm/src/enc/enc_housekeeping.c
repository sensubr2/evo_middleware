/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : EVO MDM
*  Task/Module Name    : ENC
*  File Name           : enc_housekeeping.c
*  Author              : Satish Ambati
*  Originated          :
*
*  Description         : Implementation of Event/Service poster cleanup under enc Task.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <nds/xstd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <errno.h>

#include "type.h"
#include "device.h"

#include "xtvtypes.h"
/* System common headers */
#include "xtv1_037.h"
#include "ucos.h"
#include "x37_common.h"
#include "xi64api.h"
#include "sam.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apimhc.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apisvm.h"

/* cmcf includes */
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "dbengine_api.h"

/* Internal Includes */
#include "rtc.h"
#include "apimdm.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_log.h"
#include "mdm_utils.h"
#include "ibsi.h"
#include "mdm_storage.h"
#include "enc_internal.h"
#include "enc_service_logo_toc.h"
#include "enc_task.h"
#include "enc_toc_sqlite.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#if DEBUG_BUILD
#undef MDM_LOG_ERROR
#define MDM_LOG_ERROR(params)   printf params; printf("\n");
#undef MDM_LOG_FATAL
#define MDM_LOG_FATAL(params)   printf params; printf("\n");
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(params)   printf params; printf("\n");
#endif

#define MINUTES_TO_MILLISECONDS                     (60 * 1000)
#ifndef MAX_RMD_ENC_DB_ENTRIES
#define MAX_RMD_ENC_DB_ENTRIES                      (10)
#endif
#define NUM_COLUMNS_READ_FROM_RMD_DIRECTORY         (1)
#define PREPARE_SQL_STATEMENT_MAX_LENGTH            (MAX_RMD_ENC_DB_ENTRIES * 512)
#define MIN_NUM_OF_ENC_SEGMENTS                     (2)
#define INITIAL_ENC_POSTER_CLEANUP_INTERVAL         (20) /*Initial HK timer for 20 mins */

/* Defines the overall Housekeeping job status */
typedef enum _MDM_ENC_HK_STATUS_
{
    MDM_ENC_HK_STATUS_START,
    MDM_ENC_HK_STATUS_TIMER_RUNNING,
    MDM_ENC_HK_STATUS_IN_PROGRESS,
    MDM_ENC_HK_STATUS_FINISHED,
    MDM_ENC_HK_STATUS_END
} MDM_ENC_HK_STATUS;

/* Defines the execution state when in progress */
typedef enum _MDM_ENC_HK_STATE_
{
    MDM_ENC_HK_STATE_START,
    MDM_ENC_HK_STATE_SUCCESS,
    MDM_ENC_HK_STATE_RMD_LIST_ERROR,
    MDM_ENC_HK_STATE_ATTACH_ERROR,
    MDM_ENC_HK_STATE_UPDATE_ERROR,
    MDM_ENC_HK_STATE_DETACH_ERROR,
    MDM_ENC_HK_STATE_DELETE_ERROR,
    MDM_ENC_HK_STATE_END
} MDM_ENC_HK_STATE;

typedef struct _ENC_RMD_ENC_DATABASE_INFO_
{
    uint32_t total_enc_files_available;
    uint32_t total_enc_files_downloaded;
    uint8_t  rmd_enc_db_names[MAX_RMD_ENC_DB_ENTRIES][MAX_PARAM_BUFFER_LENGTH];
}ENC_RMD_ENC_DATABASE_INFO;

typedef struct _ENC_HOUSEKEEPING_INFO_
{
    MDM_ENC_HK_STATUS enc_hk_status;
    SYSTEMALARM_ALARM_HANDLE enc_hk_alarm_handle;
    char query_buffer[PREPARE_SQL_STATEMENT_MAX_LENGTH];
    ENC_RMD_ENC_DATABASE_INFO rmd_db_info;
} ENC_HOUSEKEEPING_INFO;

/* ******** Global Variable Declarations **************/
/* House keeping information includes current state, alaram handle & RMD ENC Database info */
static ENC_HOUSEKEEPING_INFO        f_enc_hk_info;

/* Enc Task index database SQL view */
extern DBENGINE_API_DbContext * f_enc_task_sql_db_context;
extern DBENGINE_API_Stmt *      f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_LAST];
extern uint32_t g_enc_cleanup_time_interval;
extern uint32_t g_enc_cleanup_quota_percentage;

extern STATUS Ofs_ConvertHDDtoOFSErr(LONG hdd_err);

/* ******** static Function Declarations **************/
static MDM_ENC_STATUS ENC_StartHousekeepingAlarm(bool is_high_priority);
static MDM_INT_STATUS ENC_HousekeepingAlarmCallback(SYSTEMALARM_ALARM_HANDLE    handle,
                                                    uint32_t                    user_data_handle );

static MDM_ENC_STATUS ENC_GetRMDDatabaseList(void);
static MDM_ENC_STATUS ENC_AttachENCDatabaseToIndexDB(void);
static MDM_ENC_STATUS ENC_ExecuteUpdateOnIndexDB(void);
static MDM_ENC_STATUS ENC_DetachENCDatabaseFromIndexDB(void);
static ULONG PrintCurrentTime(void);

/* SQL Callback for RMD ENC Entries */
static int ParseRMDDirectoryClbk(void *pContext,
                                int num_line,
                                char** column_results,
                                char** column_names);

/* ******** END Function Declarations **************/


/******************************************************************************
 *  Function Name : ENC_HousekeepingInit
 *****************************************************************************/
 /*!
 *  \brief          This interface will initialise the ENC Housekeeping
 *
 *  \return         Returns the status of the request as MDM_ENC_STATUS.
 *                  possible values are
 *                  MDM_ENC_STATUS_OK - Request executed successfully.
 *                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_ENC_STATUS ENC_HousekeepingInit(void)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ENC_HousekeepingInit");
    MDM_LOG_FN_ENTRY();

    ret_status = ENC_StartHousekeepingAlarm(true);

    MDM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

/******************************************************************************
 *  Function Name : ENC_HousekeepingHandler
 *****************************************************************************/
 /*!
 *  \brief          This interface will handle the House keeping activity under
 *                  which the poster cleanup is done.
 *          Step1:  Check if all the RMD of ENC database are all downloaded.
 *          Step2:  Attach all the ENC database to the ENC_TOC database.
 *          Step3:  Update the URL's in index which are expired to be deleted.
 *          Step4:  Detach the ENC DB's from the ENC_TOC.
 *          Step5:  Now delete the posters which are expired & update the ENC_TOC.
 *          Step6:  Delete the Expired Rows
 *
 *  \return         MDM_ENC_STATUS.
 *
 *****************************************************************************/
MDM_ENC_STATUS ENC_HousekeepingHandler(void* payload,
                                       uint32_t  payload_length)
{
    MDM_ENC_STATUS      status = MDM_ENC_STATUS_OK;
    MDM_ENC_HK_STATE    hk_state = MDM_ENC_HK_STATE_START;
    ENC_PL_EVENT_HOUSEKEEPING   *hk_notify_pl = (ENC_PL_EVENT_HOUSEKEEPING   *) payload;
     XI64                         limit={{0,0}};     
    XI64                         limit_percentage ={{0,0}};
    XI64                         quota_size = {{0}};    
    XI64                         enc_cleanup_quota_percentage = {{0}};    
    XI64                         percentage = {{0}};
    XI64                         used_quota_size = {{0}};
    SAM_STATUS                  hdd_err = SAM_ERROR;
        

    MDM_DECLARE_FUNCTION("ENC_HousekeepingHandler");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(hk_notify_pl != NULL && hk_notify_pl->quota_reached == true)
        {
            /* If Housekeeping initated due to quota limit then cancel the running timer  */
            if(f_enc_hk_info.enc_hk_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                SYSTEMALARM_Cancel(f_enc_hk_info.enc_hk_alarm_handle);
            }
            
            hdd_err = SAM_GetQuota(MDM_SAM_ENC_CLIENT_ID,&quota_size);
            status =  Ofs_ConvertHDDtoOFSErr(hdd_err);

            if(OK == status)
            {
                hdd_err =  SAM_GetUsedSize(MDM_SAM_ENC_CLIENT_ID, &used_quota_size);
                
                status =  Ofs_ConvertHDDtoOFSErr(hdd_err);
                if(OK == status)
                {
                    XI64SetLong(&enc_cleanup_quota_percentage, 0, g_enc_cleanup_quota_percentage);
                    XI64SetLong(&percentage, 0, 100);
                    XI64Mul(&limit, &quota_size,  &enc_cleanup_quota_percentage );
                    XI64Div(&limit_percentage, &limit, &percentage);
                    
                    if(!(XI64GR(&used_quota_size, &limit_percentage)))
                    {   
                        
                        MDM_LOG_ERROR(("Quota already cleaned up"));
                        break;                    
                    }                                
                }
            }             
        }
        f_enc_hk_info.enc_hk_status = MDM_ENC_HK_STATUS_IN_PROGRESS;

        /* Step1: Check if all the RMD of ENC database are all downloaded*/
        status = ENC_GetRMDDatabaseList();
        if (status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_FATAL(("Get RMD ENC database list went wrong"));
            hk_state = MDM_ENC_HK_STATE_RMD_LIST_ERROR;
            break;
        }

        /* Step2: Attach this RMD ENC database to Index DB */
        status = ENC_AttachENCDatabaseToIndexDB();
        if (status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_FATAL(("Attach DB failed"));
            hk_state = MDM_ENC_HK_STATE_ATTACH_ERROR;
            break;
        }

        /* Step3: Run Update Query */
        status = ENC_ExecuteUpdateOnIndexDB();
        if (status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_FATAL(("Update DB failed"));
            hk_state = MDM_ENC_HK_STATE_UPDATE_ERROR;
            break;
        }

        /* Step4: Detach the ENC DB's from the ENC_TOC */
        status = ENC_DetachENCDatabaseFromIndexDB();
        if (status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_ERROR(("Detach DB failed"));
            hk_state = MDM_ENC_HK_STATE_DETACH_ERROR;
        }

        /* Step5: Cleanup the posters from storage path */
        status = ENC_TOC_DeletePosters(MDM_ENC_STORAGE_STATUS_TO_BE_DELETED, MDM_ENC_ASSET_TYPE_EVENT_POSTER);
        if (status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_FATAL(("Delete Posters from storage failed"));
            hk_state = MDM_ENC_HK_STATE_DELETE_ERROR;
            break;
        }

        /* Step6: Delete the Expired Rows */
        status = ENC_TOC_DeleteRowsInIndexDB(MDM_ENC_STORAGE_STATUS_TO_BE_DELETED, MDM_ENC_ASSET_TYPE_EVENT_POSTER);
        if (status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_FATAL(("Delete rows in DB failed"));
            hk_state = MDM_ENC_HK_STATE_DELETE_ERROR;
            break;
        }

        f_enc_hk_info.enc_hk_status = MDM_ENC_HK_STATUS_FINISHED;
        hk_state = MDM_ENC_HK_STATE_SUCCESS;
        MDM_LOG_INFO1(("ENC_HousekeepingHandler Poster cleanup is SUCCESS!! at time[%u]",
            PrintCurrentTime()));
    } while(FALSE);

    if (status != MDM_ENC_STATUS_OK)
    {
        MDM_LOG_INFO1(("ENC_HousekeepingHandler: Failed with hk_state=%d & enc_hk_status=%d at time[%u]",
            hk_state, f_enc_hk_info.enc_hk_status, PrintCurrentTime()));
        if ((hk_state == MDM_ENC_HK_STATE_UPDATE_ERROR) || (hk_state == MDM_ENC_HK_STATE_ATTACH_ERROR))
        {
            /* Only step4 is dependent on step2.
            In this case attach DB's is done & update query is failed.
            so need to detach the DB's */
            ENC_DetachENCDatabaseFromIndexDB();
        }
    }

    /* Irrespective of the current Housekeeping status,
    timer will be started again for next housekeeping activity */
    if(MDM_ENC_HK_STATE_SUCCESS == hk_state)
    {
        status = ENC_StartHousekeepingAlarm(false); /* false means regular configured interval */
    }
    else
    {
        status = ENC_StartHousekeepingAlarm(true); /* true means urgent 20 minutes interval */
    }

    MDM_LOG_FN_EXIT(0);
    return status;
}

static MDM_ENC_STATUS ENC_AttachENCDatabaseToIndexDB(void)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS   sqlite_status = DBENGINE_API_STATUS_ERROR;
    uint32_t        db_index = 0;
    char            output_path[ENC_MAX_FILE_PATH_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("ENC_AttachENCDatabaseToIndexDB");
    MDM_LOG_FN_ENTRY();

    RMD_GetAccessPath(output_path);

    memset(f_enc_hk_info.query_buffer, '\0', PREPARE_SQL_STATEMENT_MAX_LENGTH);

    for (db_index = 0U; db_index < f_enc_hk_info.rmd_db_info.total_enc_files_downloaded; db_index++)
    {
#ifndef ENABLE_ENC_XTVFS_SUPPORT
        /* ATTACH all ENC DBs */
        snprintf(f_enc_hk_info.query_buffer,
                PREPARE_SQL_STATEMENT_MAX_LENGTH,
                "ATTACH DATABASE '%s%s' AS 'E%d';",
                output_path,
                f_enc_hk_info.rmd_db_info.rmd_enc_db_names[db_index],
                db_index);
#else
        /* ATTACH all ENC DBs with diff names as XTVFS supoort only 8.3 filename */
        snprintf(f_enc_hk_info.query_buffer,
                PREPARE_SQL_STATEMENT_MAX_LENGTH,
                "ATTACH DATABASE 'enc_seg%d.db' AS 'E%d';",
                db_index,
                db_index);
#endif
        f_enc_hk_info.query_buffer[PREPARE_SQL_STATEMENT_MAX_LENGTH -1] = 0;

        if (DBENGINE_API_STATUS_OK != (sqlite_status = DBENGINE_API_Exec(
                                                f_enc_task_sql_db_context,
                                                (char *)f_enc_hk_info.query_buffer,
                                                NULL,
                                                NULL,
                                                NULL)))
        {
            MDM_LOG_ERROR(("DBENGINE_API_Exec(query: [%s]) failed with 0x%08X [%s]",
                f_enc_hk_info.query_buffer, sqlite_status, ENC_TOC_DBErrorMsg(f_enc_task_sql_db_context)));

            ret_status = MDM_ENC_STATUS_ERROR;
            break;
        }
        else
        {
            MDM_LOG_INFO1(("Attach query_buffer_%d=[%s]", db_index, f_enc_hk_info.query_buffer));
            ret_status = MDM_ENC_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(0);
    return ret_status;
}

static MDM_ENC_STATUS ENC_DetachENCDatabaseFromIndexDB(void)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS   sqlite_status = DBENGINE_API_STATUS_ERROR;
    uint32_t        db_index = 0;
#ifdef ENABLE_ENC_XTVFS_SUPPORT
    char            enc_db_name[ENC_MAX_FILE_PATH_LENGTH] = {0};
    SAM_STATUS                  hdd_err = SAM_ERROR;
    STATUS                      status = OK;
#endif

    MDM_DECLARE_FUNCTION("ENC_DetachENCDatabaseFromIndexDB");
    MDM_LOG_FN_ENTRY();

    memset(f_enc_hk_info.query_buffer, '\0', PREPARE_SQL_STATEMENT_MAX_LENGTH);

    for (db_index = 0U; db_index < f_enc_hk_info.rmd_db_info.total_enc_files_downloaded; db_index++)
    {
        /* DETACH all ENC DBs */
        snprintf(f_enc_hk_info.query_buffer,
                PREPARE_SQL_STATEMENT_MAX_LENGTH,
                "DETACH DATABASE 'E%d';",
                db_index);

        if (DBENGINE_API_STATUS_OK != (sqlite_status = DBENGINE_API_Exec(
                                                f_enc_task_sql_db_context,
                                                (char *)f_enc_hk_info.query_buffer,
                                                NULL,
                                                NULL,
                                                NULL)))
        {
            MDM_LOG_ERROR(("DBENGINE_API_Exec(query: [%s]) failed with 0x%08X [%s]",
                f_enc_hk_info.query_buffer, sqlite_status, ENC_TOC_DBErrorMsg(f_enc_task_sql_db_context)));

            ret_status = MDM_ENC_STATUS_ERROR;
        }
        else
        {
            MDM_LOG_INFO1(("Detach query_buffer_%d=[%s]", db_index, f_enc_hk_info.query_buffer));
            ret_status = MDM_ENC_STATUS_OK;
        }
/* Need to delete the temporary enc bs copied to disk from ram */        
#ifdef ENABLE_ENC_XTVFS_SUPPORT       
        sprintf(enc_db_name, "%s%d.db", "enc_seg",db_index);
        hdd_err = SAM_Delete(MDM_SAM_CLIENT_ID_SQL, (BYTE *)enc_db_name);
        status =  Ofs_ConvertHDDtoOFSErr(hdd_err);
        if(OK != status)
        {
            MDM_LOG_ERROR(("Failed to open status:%d \n",status));                                    
        }
#endif        
        
    }

    MDM_LOG_FN_EXIT(0);
    return ret_status;
}

static MDM_ENC_STATUS ENC_ExecuteUpdateOnIndexDB(void)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS   sqlite_status = DBENGINE_API_STATUS_ERROR;
    uint32_t        db_index = 0;
    uint32_t        db_table_index = 0;
    int             bytes_printed = 0;
    int             q_bytes_remaining = PREPARE_SQL_STATEMENT_MAX_LENGTH;
    char*           q_buffer  = f_enc_hk_info.query_buffer;

    MDM_DECLARE_FUNCTION("ENC_ExecuteUpdateOnIndexDB");
    MDM_LOG_FN_ENTRY();

    if (f_enc_hk_info.rmd_db_info.total_enc_files_downloaded <= MAX_RMD_ENC_DB_ENTRIES)
    {
        memset(f_enc_hk_info.query_buffer, 0, PREPARE_SQL_STATEMENT_MAX_LENGTH);

        /* Prepare the Update SQL Query */
        bytes_printed = snprintf(q_buffer,
                                q_bytes_remaining,
                                "UPDATE enc_index SET poster_status=%d where asset_type=%d AND enc_index.media_url NOT in (",
                                MDM_ENC_STORAGE_STATUS_TO_BE_DELETED,
                                MDM_ENC_ASSET_TYPE_EVENT_POSTER);

        q_buffer += bytes_printed;
        q_bytes_remaining -= bytes_printed;

        for (db_index = 0U; ((db_index < f_enc_hk_info.rmd_db_info.total_enc_files_downloaded)
                                            && ((q_bytes_remaining > 0 && bytes_printed > 0))); db_index++)
        {
            if (db_index != 0)
            {
                bytes_printed = snprintf(q_buffer,
                                        q_bytes_remaining,
                                        " union");
                q_buffer += bytes_printed;
                q_bytes_remaining -= bytes_printed;
            }

            bytes_printed = snprintf(q_buffer,
                                    q_bytes_remaining,
                                    " select (T%d.e_base_media_url || T%d.e_partial_url ) from E%d.Enc T%d, "
                                    "E%d.Enc_base_Url T%d where T%d.e_base_media_url_index = T%d.e_base_media_url_index",
                                    db_table_index+1, db_table_index, db_index, db_table_index, db_index, db_table_index+1,
                                    db_table_index, db_table_index+1);

            q_buffer += bytes_printed;
            q_bytes_remaining -= bytes_printed;

            db_table_index = db_table_index + 2; /* As there are 2 Tables in ENC Database */

        } /* End for loop */

        if(q_bytes_remaining > 0)
        {
            bytes_printed = snprintf(q_buffer,q_bytes_remaining, ");");
        }

        if (DBENGINE_API_STATUS_OK != (sqlite_status = DBENGINE_API_Exec(
                                                f_enc_task_sql_db_context,
                                                (char *)f_enc_hk_info.query_buffer,
                                                NULL,
                                                NULL,
                                                NULL)))
        {
            MDM_LOG_ERROR(("DBENGINE_API_Exec(query: [%s]) failed with 0x%08X [%s]",
                f_enc_hk_info.query_buffer, sqlite_status, ENC_TOC_DBErrorMsg(f_enc_task_sql_db_context)));

            ret_status = MDM_ENC_STATUS_ERROR;
        }
        else
        {
            MDM_LOG_INFO1(("Update query_buffer=[%s]", f_enc_hk_info.query_buffer));
            ret_status = MDM_ENC_STATUS_OK;
        }
    }
    else
    {
        MDM_LOG_ERROR(("total enc files %d is more than max files %d", f_enc_hk_info.rmd_db_info.total_enc_files_downloaded, MAX_RMD_ENC_DB_ENTRIES));
    }

    MDM_LOG_FN_EXIT(0);
    return ret_status;
}

/******************************************************************************
 *  Function Name : ENC_GetRMDDatabaseList
 *****************************************************************************/
 /*!
 *  \brief          This function will do RMD database fetch for ENC & do validation.
 *          Step1:  Get the RMD Directory DB path.
 *          Step2:  Open and read the ENC database Entries.
 *          Step3:  Now verify all these files are downloaded also.
 *
 *  \return         MDM_ENC_STATUS.
 *
 *****************************************************************************/
static MDM_ENC_STATUS ENC_GetRMDDatabaseList(void)
{    

    DBENGINE_API_DbContext*     db_hdl = NULL;
    SYSTEM_STATUS               status = DBENGINE_API_STATUS_ERROR;
    char                        output_path[ENC_MAX_FILE_PATH_LENGTH] = {0};
    char                        output_file_path[ENC_MAX_FILE_PATH_LENGTH] = {0};    
    char                        rmd_db_name[ENC_MAX_FILE_PATH_LENGTH] = {0};
    MDM_ENC_STATUS              ret_status = MDM_ENC_STATUS_OK;
    FILE *                      fp_cache = NULL;
    uint32_t                    index_db = 0;  
#ifdef ENABLE_ENC_XTVFS_SUPPORT
    XI64                        file_size = {{0,0}};
    char                        enc_db_name[ENC_MAX_FILE_PATH_LENGTH] = {0};
    LONG                        hdd_handle = SAM_INVALID_FILE_HANDLE;
    SAM_STATUS                  hdd_err = SAM_ERROR;
    ULONG                       temp_size = 0;    
    LONG                        bytes_written = 0;
  static  char                  buffer[TEMP_BUFFER_SIZE] = {0};  
    ULONG                       bytes_read=0;   
    int                         temp_bytes_read=0;
    int                         total_bytes_written = 0;   
#endif

    MDM_DECLARE_FUNCTION("ENC_GetRMDDatabaseList");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* RMD_GetActiveDirectory has dependency on all enc and rmd segments to be collected. so removed */
        RMD_GetAccessPath(output_path);
        RMD_GetCurrentDirectoryDBName(rmd_db_name);
        sprintf(output_file_path, "%s%s", output_path, rmd_db_name); 
        
        MDM_LOG_INFO1(("Current Directory: output_file_path %s", output_file_path));

        if (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(output_file_path, &db_hdl)))
        {
            /* Reset the data in Global strucutre data */
            f_enc_hk_info.rmd_db_info.total_enc_files_available = 0;
            f_enc_hk_info.rmd_db_info.total_enc_files_downloaded = 0;
            memset(f_enc_hk_info.rmd_db_info.rmd_enc_db_names, 0, sizeof(f_enc_hk_info.rmd_db_info.rmd_enc_db_names));
            memset(f_enc_hk_info.query_buffer, 0, sizeof(f_enc_hk_info.query_buffer));

            snprintf(f_enc_hk_info.query_buffer,
                    ENC_MAX_FILE_PATH_LENGTH,
                    "SELECT d_filename from Directory WHERE d_usage = %d ORDER BY d_start_date_time ASC;",
                    IBSI_RMD_ENC_FILE_TYPE_ENC_DB);

            status = DBENGINE_API_Exec(db_hdl, f_enc_hk_info.query_buffer, ParseRMDDirectoryClbk, NULL, NULL );
            status |= DBENGINE_API_Close(db_hdl);
            
            if ((DBENGINE_API_STATUS_OK != status) || (f_enc_hk_info.rmd_db_info.total_enc_files_available == 0))
            {
                ret_status = MDM_ENC_STATUS_ERROR;
                MDM_LOG_ERROR(("ENC File fetch failed"));
                break;
            }            
            
            /* Now verify all these files are downloaded also */
            for (index_db = 0; index_db < f_enc_hk_info.rmd_db_info.total_enc_files_available; index_db++)
            {
                memset(output_file_path, 0, sizeof(output_file_path));
                sprintf(output_file_path, "%s%s", output_path,f_enc_hk_info.rmd_db_info.rmd_enc_db_names[index_db]);
                MDM_LOG_INFO1(("ENC_GetRMDDatabaseList: verify output_file_path [%s]", output_file_path));
                fp_cache = fopen(output_file_path, "r+");
                if (fp_cache == NULL)
                {
                    ret_status = MDM_ENC_STATUS_ERROR;
                    MDM_LOG_ERROR(("ENC File not availalbe, so exiting"));
                    break;
                } 
                /* Need to copy enc DB to XTVFS to attach to TOC.DB in xtvfs */
#ifdef ENABLE_ENC_XTVFS_SUPPORT               
                sprintf(enc_db_name, "%s%d.db", "enc_seg",index_db);
                hdd_err = SAM_Open(MDM_SAM_CLIENT_ID_SQL, (BYTE *)enc_db_name, XFS_MODE_DFS|XFS_MODE_CREATE|XFS_MODE_RDWR|XFS_MODE_EXCLUSIVE, &file_size, &hdd_handle);
                status =  Ofs_ConvertHDDtoOFSErr(hdd_err);
                if(OK != status)
                {
                    MDM_LOG_ERROR(("Failed to open status:%d \n",status));                                    
                }
                if(status == ERR_OFS_SAM_ALREADY_EXIST)
                {
                    MDM_LOG_ERROR(("[%s] Already exists. So delete it", f_enc_hk_info.rmd_db_info.rmd_enc_db_names[index_db]));
                    hdd_err = SAM_Delete(MDM_SAM_CLIENT_ID_SQL, (BYTE *)enc_db_name);
                    status =  Ofs_ConvertHDDtoOFSErr(hdd_err);  
                    if(OK != status)
                    {
                        MDM_LOG_ERROR(("Failed to delete status:%d \n",status));
                    }
                    hdd_err = SAM_Open(MDM_SAM_CLIENT_ID_SQL, (BYTE *)enc_db_name, XFS_MODE_DFS|XFS_MODE_CREATE|XFS_MODE_RDWR, &file_size, &hdd_handle);
                    status =  Ofs_ConvertHDDtoOFSErr(hdd_err);  
                    if(OK != status)
                    {
                        MDM_LOG_ERROR(("Failed to open status:%d \n",status));
                    }
                }
                if (fp_cache != NULL && status == OK)
                { 
                    fseek(fp_cache, 0, SEEK_END);
                    temp_size = ftell(fp_cache);                    
                    fseek(fp_cache, 0, SEEK_SET);
                    while( temp_size > 0)
                    {
                        if(temp_size < sizeof(buffer))
                        {
                            bytes_read  = temp_size;
                        }
                        else
                        {
                            bytes_read  = sizeof(buffer);
                        }     
                        temp_bytes_read = 0;
                        memset(buffer, 0x0, sizeof(buffer));
                        temp_bytes_read = fread(buffer, 1, bytes_read, fp_cache);
                        temp_size -= temp_bytes_read;
                        
                        hdd_err =   SAM_Write(MDM_SAM_CLIENT_ID_SQL, (LONG)hdd_handle, (BYTE *)buffer,
                                                       (LONG)temp_bytes_read,
                                                       (LONG *)&bytes_written);
                        status =  Ofs_ConvertHDDtoOFSErr(hdd_err);
                
                        if(OK != status)
                        {
                            MDM_LOG_ERROR(("Failed to Write Data status:%d \n",status));                            
                            ret_status = MDM_ENC_STATUS_ERROR;
                            break;
                        }
                        else
                        {
                            total_bytes_written += bytes_written;
                        }
                    }
                    hdd_err = SAM_Close(MDM_SAM_CLIENT_ID_SQL,hdd_handle);
                    status =  Ofs_ConvertHDDtoOFSErr(hdd_err);
                    if(OK == status)
                    {
                        hdd_handle = SAM_INVALID_FILE_HANDLE;
                    }
                    else
                    {
                        MDM_LOG_ERROR(("Failed to Close. status:%d ",status));
                    }
                }
#endif         
                if (fp_cache != NULL)
                {
                    fclose(fp_cache);
                }
                f_enc_hk_info.rmd_db_info.total_enc_files_downloaded++;
            }
            /* Minimum first 2 enc segments has to be acquired to initiate housekeeping.
             * Changed the logic to increase the priority of HK even though there is a possibilty
             * of recollecting the posters required for other segments */
            if(f_enc_hk_info.rmd_db_info.total_enc_files_downloaded >= MIN_NUM_OF_ENC_SEGMENTS)
            {                
                ret_status = MDM_ENC_STATUS_OK;
            }
        }
        else
        {
            ret_status = MDM_ENC_STATUS_ERROR;
            MDM_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
        }
    } while(FALSE);

    MDM_LOG_FN_EXIT(0);
    return ret_status;
}

/* SQL Callback for RMD ENC Entries */
static int ParseRMDDirectoryClbk(void *pContext,
                                int num_line,
                                char** column_results,
                                char** column_names)
{
    MDM_DECLARE_FUNCTION("ParseRMDDirectoryClbk");
    MDM_LOG_FN_ENTRY();

    if ((num_line == NUM_COLUMNS_READ_FROM_RMD_DIRECTORY) &&
        (f_enc_hk_info.rmd_db_info.total_enc_files_available < MAX_RMD_ENC_DB_ENTRIES))
    {
        strcpy((char *)f_enc_hk_info.rmd_db_info.rmd_enc_db_names[f_enc_hk_info.rmd_db_info.total_enc_files_available],(const char *)column_results[0]);
        MDM_LOG_INFO1(("ParseRMDDirectoryClbk: name:%s",
            f_enc_hk_info.rmd_db_info.rmd_enc_db_names[f_enc_hk_info.rmd_db_info.total_enc_files_available]));
        f_enc_hk_info.rmd_db_info.total_enc_files_available++;
    }
    else
    {
        MDM_LOG_FATAL(("Something wrong between query & callback"));
    }

    MDM_LOG_FN_EXIT(0);
    return 0;
}

static MDM_ENC_STATUS ENC_StartHousekeepingAlarm(bool is_high_priority)
{
    MDM_ENC_STATUS              ret_status = MDM_ENC_STATUS_NOT_OK;
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    uint32_t                    time_interval = 0;
        
    MDM_DECLARE_FUNCTION("ENC_StartHousekeepingAlarm");
    MDM_LOG_FN_ENTRY();

    if(is_high_priority)
    {
        time_interval = INITIAL_ENC_POSTER_CLEANUP_INTERVAL;
    }
    else
    {
        time_interval = g_enc_cleanup_time_interval;    
    }
    /* Start timer for Configured time of idle time. once the timer fired, the
    * housekeeping activity will be started */
    mdm_status = MDM_Alarmset(time_interval * MINUTES_TO_MILLISECONDS,
                            0,
                            &f_enc_hk_info.enc_hk_alarm_handle,
                            (SYSTEMALARM_Callback)ENC_HousekeepingAlarmCallback);

    if (mdm_status != MDM_INT_STATUS_OK)
    {
        MDM_LOG_ERROR(("Error in setting Alarm returns:0x%X", mdm_status));
    }
    else
    {
        ret_status = MDM_ENC_STATUS_OK;
        f_enc_hk_info.enc_hk_status = MDM_ENC_HK_STATUS_TIMER_RUNNING;
        MDM_LOG_INFO1(("ENC_StartHousekeepingAlarm Starting the timer with handle=%u",
            f_enc_hk_info.enc_hk_alarm_handle));
    }

    MDM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

static MDM_INT_STATUS ENC_HousekeepingAlarmCallback(SYSTEMALARM_ALARM_HANDLE    handle,
                                                    uint32_t                    user_data_handle )
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    ENC_PL_EVENT_HOUSEKEEPING   hk_notify_pl = {0};
    MDM_STORAGE_STATE  mdm_storage_state;

    MDM_DECLARE_FUNCTION("ENC_HousekeepingAlarmCallback");
    MDM_LOG_FN_ENTRY();


    MDM_ENC_Get_Storage_State(&mdm_storage_state);
    
    MDM_LOG_INFO1(("ENC_HousekeepingAlarmCallback mdm_storage_state:%d\n",mdm_storage_state));        
    if(MDM_STORAGE_STATE_SUSPEND == mdm_storage_state)
    {
        MDM_LOG_INFO1(("Not initiating House Keeping since HDD is in suspended state\n"));        
        mdm_status = ENC_StartHousekeepingAlarm(false);       
    }
    else
    {
        MDM_LOG_INFO1(("ENC_HousekeepingAlarmCallback: Posting ENC_EVENT_HOUSEKEEPING_WAKEUP"));
        mdm_status = ENC_PostEventToEncTask(ENC_EVENT_HOUSEKEEPING_WAKEUP,
            &hk_notify_pl, sizeof(hk_notify_pl));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

void ENC_Initiate_HouseKeeping(void)
{    
    ENC_PL_EVENT_HOUSEKEEPING   hk_notify_pl = {0};
    
    MDM_DECLARE_FUNCTION("ENC_Initiate_HouseKeeping");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("ENC_Initiate_HouseKeeping: Posting ENC_EVENT_HOUSEKEEPING_WAKEUP"));
    hk_notify_pl.quota_reached = true;
    
    (void) ENC_PostEventToEncTask(ENC_EVENT_HOUSEKEEPING_WAKEUP,
        &hk_notify_pl, sizeof(hk_notify_pl));
}

/* Print the UTC Current time */
static ULONG PrintCurrentTime(void)
{
    ULONG ansi_time_t = 0;
#if DEBUG_BUILD
    NDS_TIME nds_time = {0};
    STATUS status = ERROR;

    status = GetUtcNdsCurrentTime(&nds_time);
    if (status == OK)
    {
        ansi_time_t = ConvertNdsTimeToTimeStamp((const NDS_TIME *)&nds_time);
    }
#endif
    return ansi_time_t;
}



