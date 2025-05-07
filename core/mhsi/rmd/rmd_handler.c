/*****************************************************************************
*  Copyright (c) 2017       : Synamedia Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :RMD
*  File Name           :rmd_handler.c
*
*  Description         :This file will handle all the events notified related to RMD
*
******************************************************************************/
#ifdef MHSI_FS_POSIX_USED
#include<dirent.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<errno.h>
#endif

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apimhsi.h"
#include "apimhc.h"


/* CMCF Header Files  */
#include "system_common.h"
#include "systemutil_thread.h"
#include "dbengine_api.h"
#include "zlib_util.h"
#ifdef ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
#include "xz_util.h"
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "diag_log.h"
#include "mhsi_log.h"

#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "ibsi.h"
#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
#include "mhsi_extended.h"
#endif
#include "rmd_interface.h"
#include "rmd_internal.h"
#ifdef ENABLE_EMD_SUPPORT
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_db_service.h"
#include "db_init.h"
#endif

#if 0
#define DEBUG__
#define MHSI_DECLARE_FUNCTION(function) printf(function); printf("\n");
#define MHSI_LOG_PARAMS(message)  printf message; printf("\n");
#define MHSI_LOG_FN_ENTRY() printf("%s %d %d\n", __FILE__,__LINE__, OSGetTaskID());
#define MHSI_LOG_FN_EXIT(status) printf ("%s %d %d\n", __FILE__,__LINE__,status);
#define MHSI_LOG_EVENT(message)  printf message; printf("\n");
#define MHSI_LOG_INFO3(message) printf message; printf("\n");
#define MHSI_LOG_INFO2(message) printf message; printf("\n");
#define MHSI_LOG_INFO1(message) printf message; printf("\n");
#define MHSI_LOG_WARN(message) printf message; printf("\n");
#define MHSI_LOG_ERROR(message) printf message; printf("\n");
#define MHSI_LOG_MIL(message) printf message; printf("\n");
#define MHSI_LOG_FATAL(message) printf message; printf("\n");
#endif

#define INCREMENT_COUNTER(a) a++;   \
                             if ( a == 0 )   \
                             {       \
                                 a++;    \
                             }

#define RMD_ENC_DIRECTORY_NAME      "rmd_enc_directory.db"
#define RMD_ENC_DIRECTORY_NAME_WITHOUT_EXTENSION "rmd_enc_directory"
#define RMD_ENC_DIRECTORY_EXTENSION ".db"
#define IBSI_SEGMENT_NAME   "-segment"
#define IBSI_SEGMENT_NAME_LEN (8)
#define IBSI_INVALID_SEGMENT_NUM (0xFFFFFFFF)

#define DIRECTORY_DB_SELECT_FILENAME_QUERY "SELECT d_filename, d_size FROM Directory "
#define DIRECTORY_DB_SELECT_QUERY "SELECT d_filename, d_start_date_time, d_end_date_time, d_usage, d_size, d_compressed_size, d_version, d_lang FROM Directory "
#define DIRECTORY_DB_RESULTS_ORDER_ON_ASCENDING   "ORDER BY d_start_date_time ASC;"
#define WHERE_CLAUSE_FOR_DIRECTORY_UPDATE               "WHERE d_filename NOT IN (SELECT d_filename FROM old.Directory) "
#define WHERE_CLAUSE_FOR_DIRECTORY_OLD_VERSION    "WHERE d_filename NOT IN (SELECT d_filename FROM new.Directory);"
#define DIRECTORY_DB_SELECT_SHUTDOWN_QUERY "SELECT d_filename, d_size FROM Directory;"

#define IS_TIME_FIELD_VALID_FOR_THIS_FIELD_TYPE(a)   \
                ((( a == IBSI_RMD_ENC_FILE_TYPE_GROUP_DB) || \
                   (a == IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB) || \
                   (a==IBSI_RMD_ENC_FILE_TYPE_SERVICE_DB) ) ? 0: 1)

#define IS_LANGUAGE_FIELD_VALID_FOR_THIS_FIELD_TYPE(a)   \
                (( ( a == IBSI_RMD_ENC_FILE_TYPE_RMD_STRINGS_DB) || (a == IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB) ) ? 1: 0)

#define INCREMENTAL_ACQUISITION_REQUEST_SIZE (1)

static MHC_API_HANDLE f_rmd_db_module_handle = 0;
static RMD_DB_INFO_NODE complete_rmd_dir_db_info[MAX_RMD_DB_ENTRIES];
static char f_curr_db_name[MAX_STORAGE_PATH_LENGTH];
static RMD_DB_INFO_NODE *list_of_files_to_request_to_mhc = NULL;
static IBSI_RMD_FILE_ACQUISITION_STATE f_file_acq_state = IBSI_RMD_FILE_ACQUISITION_STATE_IDLE;
static int32_t f_curr_memory_used = 0;
static RMD_DB_MIN_SEGMENT_NODE_INFO f_min_segment_db_info[MAX_RMD_DB_ENTRIES];
#ifdef FEATURE_MEDIA_GATEWAY
static RMD_DB_CURRENT_FILE_LIST_INFO f_current_file_list_db_info[MAX_RMD_DB_ENTRIES];
#endif
static uint32_t total_required_min_db_nodes = 0;
static bool is_notified = false;
static bool is_preferred_lang_available = false;
static bool is_retry = false;


#define RMD_GET_FILE_ACQUISITION_STATE() f_file_acq_state

#define RMD_SET_FILE_ACQUISITION_STATE(a) f_file_acq_state = a

/* Static Function Declarations */
static int ParseRMDDirectory_CB(void *pContext, int num_line, char** parameter_array, char** param);
static MHSI_INT_STATUS GetPreviousRMDDirectoryDBName(char* previous_dir_name, char* curr_db_name, bool full_path);
static void ParseDirectoryDBAndGenerateUpdatedFileList(char* db_name);
static int SuspendMHCFileForOldVersion_CB( void *pContext, int num_line, char** column_results, char** column_names);
static void SuspendMHCFileForOldVersion(char* db_name, char* old_dir_name);
static void ResetAllDirectoryRecordNodes(void);
static RMD_DB_INFO_NODE* FindFileInAcquireList(char* filename);
static void ResetDirectoryRecordNode(RMD_DB_INFO_NODE* node );
static void InsertFreeNode(RMD_DB_INFO_NODE* free_node);
static void RemoveFromList(RMD_DB_INFO_NODE* free_node);
static void DecideFilesToAcquireBasedOnAvailableMemory(void);
static void RMD_ProcessCloseDirectoryDB(char *file_name, char* attach_db_name);
static void NotifyOldDirectoryDBClose(void);
static bool IsFileDownloadPendingForMemory(void);
static void RMD_UpdateMemoryUsage(int32_t used_memory, int32_t freed_memory);
static int32_t RMD_GetCurrentUsedUpMemory(void);
static void RMD_Shutdown_And_Restart(char* file_name);
static void DecideLanguageToBeRquested(char * current_req_lang);
static void DecideFilesToAcquireBasedOnLanguage(void);
static void MarkFilestoUpdateMinSegmentDBs(void);
static bool IsMinSegmentAcquired(char *file_name);
static void ResetAllMinDBNodes(void);
static uint32_t GetDBSegmentNumber(char *filename);
static void RetryModuleAcquisition(MHC_API_HANDLE module_handle, MHC_API_EVENT event);
static MHSI_INT_STATUS UncompressFile(char  *input_file,char  *output_file, MHSI_INT_DECOMPRESSION_MANAGER_TYPE file_format, int src_file_size, int dcmp_file_size);
#ifdef FEATURE_MEDIA_GATEWAY
static void ResetAllCurrentListDBNodes(void);
static RMD_DB_CURRENT_FILE_LIST_INFO* GetFreeNodeToStoreAllDBInfo(void );
static void UpdateFileCollectionStatusInCurrentList(RMD_DB_INFO_NODE* node );
#endif
static void CheckAndDeleteOldModule(void);
static MHSI_INT_STATUS GetActiveDirectoryDbName(char *active_dir_name);
static MHSI_INT_STATUS GetDirectoryDbVersion(char *directory_db_name, int *dir_ver);

/**** Function Definitions ****/
static void print_record_list(void)
{
#ifdef DEBUG__
    RMD_DB_INFO_NODE *linked_list_node = list_of_files_to_request_to_mhc;

    MHSI_LOG_INFO3(("======   list_of_files_to_request_to_mhc START ======="));

    while (linked_list_node != NULL)
    {
        MHSI_LOG_INFO3(("%s %d %d %d %d %d %d %c%c%c",
                    linked_list_node->filename,
                    linked_list_node->start_date_time,
                    linked_list_node->end_date_time,
                    linked_list_node->file_type,
                    linked_list_node->actual_size,
                    linked_list_node->compresed_size,
                    linked_list_node->version,
                    linked_list_node->language[0],
                    linked_list_node->language[1],
                    linked_list_node->language[2]));

        linked_list_node = linked_list_node->next;
    }

    MHSI_LOG_INFO3(("======   list_of_files_to_request_to_mhc END ======="));
#endif
}

void RMD_NotifyNewDB(char* filename, IBSI_DB_STATUS status)
{
    MHSI_DECLARE_FUNCTION("RMD_NotifyNewDB");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_EVENT(("RMD_NotifyNewDB called for %s with status %d", filename, status));
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    IBSI_NotifyDBStatusUpdate(filename, status, IBSI_DIR_DB_RMD);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    MHSI_NotifyDBStatusUpdate(filename, status, MHSI_DIR_DB_RMD);
#endif

    MHSI_LOG_FN_EXIT(0);
}

void RMD_HandleModuleEvents(MHC_API_HANDLE module_handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    MHSI_DECLARE_FUNCTION("RMD_HandleModuleEvents");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("event:0x%X handle:0x%X", event,module_handle));

    switch(event)
    {
        case MHC_API_EVENT_MODULE_OPENED:
            if (f_rmd_db_module_handle == module_handle)
            {
                MHSI_LOG_INFO1(("MHC_API_EVENT_MODULE_OPENED arrived for rmd_enc_directory.db"));
                MHSI_LOG_EVENT(("MHC_API_EVENT_MODULE_OPENED arrived for rmd_enc_directory.db"));
                ProcessDirectoryDBArrival();
            }
            else
            {
                ProcessModuleArrival(module_handle);
            }
            break;

        case MHC_API_EVENT_MODULE_TIMED_OUT:
            {
                MHSI_LOG_INFO1(("MHC_API_EVENT_MODULE_TIMED_OUT arrived for module_handle=0X%08X"));
                MHSI_LOG_EVENT(("MHC_API_EVENT_MODULE_TIMED_OUT arrived for module_handle=0X%08X"));
                MHSI_LOG_INFO1(("MHC has NOT yet implemented MHC_API_EVENT_MODULE_TIMED_OUT ?? "));
                RetryModuleAcquisition(module_handle, event);

            }
            break;
        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
            {
                MHSI_LOG_INFO1(("MHC_API_EVENT_MODULE_ACQUISITION_FAILED arrived for module_handle=0X%08X"));
                MHSI_LOG_EVENT(("MHC_API_EVENT_MODULE_ACQUISITION_FAILED arrived for module_handle=0X%08X"));
                RetryModuleAcquisition(module_handle, event);
            }
            break;

        default:
            break;
    }

    MHSI_LOG_FN_EXIT(0);
}

static void RetryModuleAcquisition(MHC_API_HANDLE module_handle, MHC_API_EVENT event)
{
    char file_path[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    bool is_module_found = false;
    uint32_t db_segment_num = IBSI_INVALID_SEGMENT_NUM;
    int32_t num_of_files_cancelled = 0;
    MHSI_INT_STATUS int_status;
    uint32_t min_segment_num = 0;

    MHSI_DECLARE_FUNCTION("RetryModuleAcquisition");
    MHSI_LOG_FN_ENTRY();

    /* Unused as of now */
    event = event;

    min_segment_num = RMD_GetMinPrioritySegmentNum();

    if (f_rmd_db_module_handle == module_handle)
    {
        MHSI_LOG_INFO1(("Retrying for rmd_enc_directory.db"));
        is_retry = true;
        RMD_AcquireDirectoryDB(RMD_GetSessionHandle());
    }
    else
    {
        while (record_list_node)
        {
            if (record_list_node->module_handle == module_handle)
            {
                record_list_node->module_handle = MHC_API_INVALID_HANDLE;
                is_module_found = true;
                db_segment_num = GetDBSegmentNumber(record_list_node->filename);
                num_of_files_cancelled++; /* This module is cancelled and deleted by MHC. */
                break;
            }
            record_list_node = record_list_node->next;
        }

        MHSI_LOG_INFO1(("is_module_found=%d db_segment_num=%d min_segment_num=%d", is_module_found, db_segment_num, min_segment_num));

        if(is_module_found == true)
        {
            /* Try cancelling low priority segments - if low priority segment is still acquiring */
            if(db_segment_num < min_segment_num)
            {
                record_list_node = list_of_files_to_request_to_mhc;

                while (record_list_node)
                {
                    if ((record_list_node->is_used == true) &&
                        (record_list_node->module_handle != MHC_API_INVALID_HANDLE))
                    {
                        db_segment_num = IBSI_INVALID_SEGMENT_NUM;

                        db_segment_num = GetDBSegmentNumber(record_list_node->filename);

                        if( (db_segment_num != IBSI_INVALID_SEGMENT_NUM) && (db_segment_num >= min_segment_num))
                        {
                            num_of_files_cancelled ++;

                            status = MHC_API_MODULE_DeleteModule(record_list_node->module_handle);

                            MHSI_LOG_INFO1(("MHC_API_MODULE_DeleteModule() for module_handle=0X%08X returns=0X%08X", record_list_node->module_handle, status));

                            record_list_node->module_handle = MHC_API_INVALID_HANDLE;

                            RMD_GetStoragePath(file_path);
                            sprintf(file_path,"%s%s",file_path,record_list_node->filename);
                            int_status = MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,file_path);

                            MHSI_LOG_INFO1(("In progress file delete 0x%x & 0x%x for %s", int_status, status, file_path));
                        }
                    }

                    record_list_node = record_list_node->next;
                }

                if(num_of_files_cancelled > (RMD_GetMaxFilesOpen())) /* Ideally this should not be */
                {
                    num_of_files_cancelled = RMD_GetMaxFilesOpen();
                }

            }
            else
            {
                MHSI_LOG_INFO1(("Cancelled segment_num is NOT within minimum_segment_num.. Retrying.."));
            }
            MHSI_LOG_INFO1(("Starting the retry with num_of_files_cancelled=%d", num_of_files_cancelled));
            RMD_SendRequestToMHC(num_of_files_cancelled);
        }
        else
        {
            MHSI_LOG_INFO1(("No active file to retry!!"));
        }
    }
    MHSI_LOG_FN_EXIT(0);
}

void RMD_HandleSessionEvents(MHC_API_HANDLE session_handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    char old_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};

    MHSI_DECLARE_FUNCTION("RMD_HandleSessionEvents");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("event:0x%X for session_handle:0x%X", event, session_handle));

    switch (event)
    {
        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
            break;

        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            if (((MHC_API_STATUS)payload == MHC_API_STATUS_OK) ||
                ((MHC_API_STATUS)payload == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE))
            {
                RMD_SetSessionState(IBSI_RMD_STATE_SESSION_SUSPENDED);
                RMD_ResumeSession(true);
            }
            else
            {
                MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS payload:0x%X", (MHC_API_STATUS)payload));
            }
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            MHSI_LOG_INFO1(("Status:0x%X", payload));
            if ((MHC_API_STATUS)payload == MHC_API_STATUS_OK)
            {
                RMD_SetSessionState(IBSI_RMD_STATE_SESSION_RUNNING);
            }
            else
            {
                RMD_SetSessionState(IBSI_RMD_STATE_SESSION_SUSPENDED);
            }
            break;

        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            {
                MHSI_LOG_INFO1(("session_handle:0x%X", session_handle));
                MHSI_LOG_EVENT(("MHC_API_EVENT_SESSION_AC_ACQUIRED for session_handle:0x%X", session_handle));

                RMD_SetSessionState(IBSI_RMD_STATE_AC_ACQUIRED);
                RMD_SET_FILE_ACQUISITION_STATE(IBSI_RMD_FILE_INITIAL_ACQUISITION_STATE_IN_PROGRESS);
                ResetAllDirectoryRecordNodes();
#ifdef FEATURE_MEDIA_GATEWAY
                ResetAllCurrentListDBNodes();
#endif
                RMD_AcquireDirectoryDB(session_handle);
            }
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            break;

        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
            if (RMD_GET_FILE_ACQUISITION_STATE() != IBSI_RMD_FILE_ACQUISITION_STATE_RESTART_IN_PROGRESS )
            {
                if (RMD_GET_FILE_ACQUISITION_STATE() != IBSI_RMD_FILE_ACQUISITION_STATE_COMPLETE )
                {   /* Update even before we have finished the previous version update */
                    MHSI_LOG_INFO1(("Update before the previous version acquisition is complete"));

                    /* Delete the existing module if directory db collection not completed */
                    CheckAndDeleteOldModule();

                    /* Close old DB only if the previous directory db collected and available */
                    if ((GetPreviousRMDDirectoryDBName(old_dir_name, f_curr_db_name, true) == MHSI_API_STATUS_OK) &&
                        (MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, (uint8_t *)old_dir_name) == MHSI_INT_STATUS_OK))
                    {
                        GetPreviousRMDDirectoryDBName(old_dir_name, f_curr_db_name, false);
                        MHSI_LOG_INFO1(("Suspend & Notify for %s", old_dir_name));
                        RMD_StopAll(old_dir_name);
                    }
                }

                RMD_SET_FILE_ACQUISITION_STATE(IBSI_RMD_FILE_UPDATE_ACQUISITION_STATE_IN_PROGRESS);
                RMD_AcquireDirectoryDB(session_handle);
            }
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
                RMD_SetSessionState(IBSI_RMD_STATE_SESSION_SUSPENDED);
                RMD_ResumeSession(true);
            break;

        default:
            break;
    }

    MHSI_LOG_FN_EXIT(0);
}

void RMD_HandleClientEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload)
{
    MHSI_DECLARE_FUNCTION("RMD_HandleClientEvents");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("event:0x%X", event));

    switch (event)
    {
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
            break;
        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
            break;
        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
            break;
        default:
            break;

    }

    MHSI_LOG_FN_EXIT(0);
}

void RMD_AcquireDirectoryDB(MHC_API_HANDLE session_handle)
{
    char file_path[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    MHC_API_HANDLE module_handle;
    MHC_API_NM_MODULE_INFO module_info;
    MHC_API_STATUS status;
    static int version_no_counter = 0;

    MHSI_DECLARE_FUNCTION("RMD_AcquireDirectoryDB");
    MHSI_LOG_FN_ENTRY();

    if(is_retry == false)
    {
        sprintf(f_curr_db_name,"%s_%d%s",RMD_ENC_DIRECTORY_NAME_WITHOUT_EXTENSION,version_no_counter,RMD_ENC_DIRECTORY_EXTENSION);
        INCREMENT_COUNTER(version_no_counter);
    }
    else
    {
        /* If its a retry, no need to increment the counter*/
        is_retry =false;
    }

    memset(&module_info, 0, sizeof(MHC_API_NM_MODULE_INFO));
    strcpy((char*)module_info.name,(char*)RMD_ENC_DIRECTORY_NAME);

    RMD_GetStoragePath(file_path);
    sprintf(file_path,"%s%s", file_path,f_curr_db_name);

    status = MHC_API_ACNM_OpenModuleByName(session_handle, &module_handle, module_info.name,
                MHC_API_MODULE_STORAGE_TYPE_POSIX, file_path);

    MHSI_LOG_INFO1(("MHC_API_ACNM_OpenModuleByName returns:0x%X stored in %s", status, file_path));

    if (status == MHC_API_STATUS_OK )
    {
        //IBSI_RMD_STATE_DIRECTORY_DB_REQUESTED;
        f_rmd_db_module_handle = module_handle;
    }
    else
    {
        MHSI_LOG_ERROR(("MHC_API_ACNM_OpenModuleByName returns:0x%X", status));
    }

    MHSI_LOG_FN_EXIT(0);
}


void ProcessDirectoryDBArrival(void)
{
    char src_file[MAX_STORAGE_PATH_LENGTH] = {0};
    char dest_file[MAX_STORAGE_PATH_LENGTH] = {0};
    char* new_db_name = NULL;
    char* prev_db_name = NULL;
    DBENGINE_API_DbContext* db_hdl = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    MHSI_DECLARE_FUNCTION("ProcessDirectoryDBArrival");
    MHSI_LOG_FN_ENTRY();

    print_record_list();

    RMD_GetStoragePath(src_file);
    sprintf(src_file, "%s%s", src_file, f_curr_db_name);

    RMD_GetAccessPath(dest_file);
    sprintf(dest_file, "%s%s", dest_file,f_curr_db_name);

    MHSI_LOG_INFO1(("Copy File: %s to %s; state:%d", src_file, dest_file, RMD_GET_FILE_ACQUISITION_STATE() ));

    if (MHSI_CC_FM_CopyFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
                                                  (uint8_t*)src_file,(uint8_t*)dest_file,
                                                  MHSI_CC_FILE_SIZE_NOT_AVAILABLE) == MHSI_INT_STATUS_OK)
    {
        if ( MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,src_file) != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_FATAL(("MHSI_CC_FM_DeleteFile fails for %s", src_file));
        }

        if (DBENGINE_API_STATUS_OK != (status = DBENGINE_API_Open(dest_file, &db_hdl)))
        {
            MHSI_LOG_INFO1(("ProcessDirectoryDBArrival: DBENGINE_API_Open() failed with 0x%X",status));
        }
        else
        {
            DBENGINE_API_Close(db_hdl);
        }

        RMD_NotifyNewDB(f_curr_db_name, IBSI_DB_OPEN);

        /* If we find "_0" in the filename, it suggests first time acquisition, else its a new version */
        if ( RMD_GET_FILE_ACQUISITION_STATE() == IBSI_RMD_FILE_UPDATE_ACQUISITION_STATE_IN_PROGRESS )
        {
            MHSI_LOG_INFO1(("New Directory DB Arrived"));
            /* Use the same array to save memory, so use pointers with valid names */
            new_db_name = dest_file;
            prev_db_name = src_file;
            if ( GetPreviousRMDDirectoryDBName( prev_db_name, new_db_name, true ) == MHSI_API_STATUS_OK)
            {
                /* Check for previous directory db presence before db opening */
                if (MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, (uint8_t *)prev_db_name) == MHSI_INT_STATUS_OK)
                {
                    SuspendMHCFileForOldVersion(new_db_name, prev_db_name);
                }
#ifdef FEATURE_MEDIA_GATEWAY
                ResetAllCurrentListDBNodes();
#endif
                ParseDirectoryDBAndGenerateUpdatedFileList(new_db_name);
            }
            else
            {
                MHSI_LOG_FATAL(("GetPreviousRMDDirectoryDBName returns ERROR"));
            }
        }
        else
        {
            MHSI_LOG_INFO1(("First Directory DB Arrived After bootup"));
            MHSI_LOG_EVENT(("First Directory DB Arrived After bootup"));
#ifdef FEATURE_MEDIA_GATEWAY
            ResetAllCurrentListDBNodes();
#endif
            ParseDirectoryDBAndGenerateFileList(dest_file);
        }

    }
    else
    {
        MHSI_LOG_FATAL(("MHSI_CC_FM_CopyFile fails for %s", src_file));
    }

    if (MHC_API_STATUS_OK != MHC_API_MODULE_DeleteModule(f_rmd_db_module_handle))
    {
        MHSI_LOG_FATAL(("MHC_API_MODULE_DeleteModule fails for %s", src_file));
    }

    print_record_list();


    MHSI_LOG_FN_EXIT(0);
}

void ParseDirectoryDBAndGenerateFileList(char* db_name)
{
    DBENGINE_API_DbContext* db_hdl = NULL;
    static char query_string[MAX_QUERY_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    int32_t least_time = 0;

    MHSI_DECLARE_FUNCTION("ParseDirectoryDBAndGenerateFileList");
    MHSI_LOG_FN_ENTRY();

    is_preferred_lang_available = false;

    if (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(db_name, &db_hdl)))
    {
        memset(query_string, 0, MAX_QUERY_LENGTH);

        /* Any change in the SELECT order below will have a direct impact on ParseRMDDirectory_CB. */
        sprintf(query_string, "%s%s", DIRECTORY_DB_SELECT_QUERY, DIRECTORY_DB_RESULTS_ORDER_ON_ASCENDING);
        MHSI_LOG_INFO1(("Query String:%s", query_string));
        DBENGINE_API_Exec(db_hdl, query_string, ParseRMDDirectory_CB, &least_time, NULL );
        DBENGINE_API_Close(db_hdl);

#ifndef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        DecideFilesToAcquireBasedOnLanguage();
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/
        DecideFilesToAcquireBasedOnAvailableMemory();
        if (IsFileDownloadPendingForMemory() == true)
        {
            NotifyOldDirectoryDBClose();
        }
        else
        {
            RMD_SendRequestToMHC(RMD_GetMaxFilesOpen());
        }
    }
    else
    {
        MHSI_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
    }

    MHSI_LOG_FN_EXIT(0);
}

static MHSI_INT_STATUS GetAttachDirectoryDBName(char* attach_db_name, char* curr_db_name)
{
    char *ptr_underscore = NULL;
    uint32_t ver_no = 0;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("GetAttachDirectoryDBName");
    MHSI_LOG_FN_ENTRY();

    ptr_underscore = strrchr(curr_db_name, '_');

    if (ptr_underscore)
    {
        ver_no = strtol(ptr_underscore+1, NULL, 10);
        ver_no++;

        RMD_GetAccessPath(attach_db_name);
        sprintf(attach_db_name,"%s%s%s%d%s",attach_db_name,RMD_ENC_DIRECTORY_NAME_WITHOUT_EXTENSION,"_",ver_no,".db");
        status = MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, (uint8_t *)attach_db_name);
    }

    MHSI_LOG_INFO1(("File Names: curr_db_name:%s & previous_dir_name:%s; ver_no:%d", curr_db_name, attach_db_name, ver_no));

    MHSI_LOG_FN_EXIT(status);
    return status;
}


static MHSI_INT_STATUS GetPreviousRMDDirectoryDBName(char* previous_dir_name, char* curr_db_name, bool full_path)
{
    char *ptr_underscore = NULL;
    int ver_no = 0xFF;
    MHSI_INT_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("GetPreviousRMDDirectoryDBName");
    MHSI_LOG_FN_ENTRY();

    ptr_underscore = strrchr(curr_db_name, '_');

    if (ptr_underscore)
    {
        ver_no = strtol(ptr_underscore+1, NULL, 10);

        if (ver_no > 0)
        {
            ver_no--;
            if (full_path)
            {
                RMD_GetAccessPath(previous_dir_name);
                sprintf(previous_dir_name,"%s%s%s%d%s",previous_dir_name,RMD_ENC_DIRECTORY_NAME_WITHOUT_EXTENSION,"_",ver_no,".db");
            }
            else
            {
                sprintf(previous_dir_name,"%s%s%d%s",RMD_ENC_DIRECTORY_NAME_WITHOUT_EXTENSION,"_",ver_no,".db");
            }

            status = MHSI_API_STATUS_OK;
        }
    }

    MHSI_LOG_INFO1(("File Names: curr_db_name:%s & previous_dir_name:%s; ver_no:%d", curr_db_name, previous_dir_name, ver_no));

    MHSI_LOG_FN_EXIT(status);
    return status;
}

static int SuspendMHCFileForOldVersion_CB( void *pContext,
                                                                    int num_line,
                                                                    char** column_results,
                                                                    char** column_names)
{
    char old_filename[MAX_STORAGE_PATH_LENGTH] = {0};
    RMD_DB_INFO_NODE* file_node = NULL;
    MHC_API_STATUS status;
    MHSI_INT_STATUS int_status;
    char src_file[MAX_STORAGE_PATH_LENGTH] = {0};
    bool *reset_node =(bool*)pContext;

    MHSI_DECLARE_FUNCTION("SuspendMHCFileForOldVersion_CB");
    MHSI_LOG_FN_ENTRY();

    strcpy(old_filename, column_results[0]);

    file_node=FindFileInAcquireList(old_filename);

    if (file_node != NULL)
    {
        if (file_node->module_handle != MHC_API_INVALID_HANDLE)
        {
            status = MHC_API_MODULE_DeleteModule(file_node->module_handle);

            RMD_GetStoragePath(src_file);
            sprintf(src_file,"%s%s",src_file,file_node->filename);
            int_status = MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,src_file);

            MHSI_LOG_EVENT(("In progress file delete 0x%x & 0x%x for %s", int_status, status, old_filename));
        }

        if (*reset_node == true)
        {
            ResetDirectoryRecordNode(file_node);
        }
    }
    else
    {
        MHSI_LOG_INFO1(("File %s is already acquired, no need to suspend", old_filename));
    }

    /* To remove compiler warning:
      * 1. variable 'status' set but not used
      * 2. variable 'int_status' set but not used
      */
    status = status;
    int_status = int_status;

    MHSI_LOG_FN_EXIT(0);

    return 0;
}

static void SuspendMHCFileForOldVersion(char* db_name, char* old_dir_name)
{
    DBENGINE_API_DbContext* db_hdl = NULL;
    static char query_string[MAX_QUERY_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    bool reset_node = true;

    MHSI_DECLARE_FUNCTION("SuspendMHCFileForOldVersion");
    MHSI_LOG_FN_ENTRY();

    if (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(old_dir_name, &db_hdl)))
    {
        memset(query_string, 0, MAX_QUERY_LENGTH);
        sprintf(query_string, "%s", DIRECTORY_DB_SELECT_FILENAME_QUERY);
        MHSI_LOG_INFO1(("query_string:%s", query_string));
        DBENGINE_API_Exec(db_hdl, query_string, SuspendMHCFileForOldVersion_CB, &reset_node, NULL);
        DBENGINE_API_Close(db_hdl);
    }
    else
    {
        MHSI_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
    }

    MHSI_LOG_FN_EXIT(0);
}

static void ParseDirectoryDBAndGenerateUpdatedFileList(char* db_name)
{
    DBENGINE_API_DbContext* db_hdl = NULL;
    static char query_string[MAX_QUERY_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    uint32_t least_time = 0;

    MHSI_DECLARE_FUNCTION("ParseDirectoryDBAndGenerateUpdatedFileList");
    MHSI_LOG_FN_ENTRY();

    is_preferred_lang_available = false;

    if (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(db_name, &db_hdl)))
    {
        memset(query_string, 0, MAX_QUERY_LENGTH);

        MHSI_LOG_INFO1(("DBENGINE_API_Open success for:%s", db_name));

        /* Any change in the SELECT order below will have a direct impact on ParseRMDDirectory_CB. */
        sprintf(query_string, "%s%s", DIRECTORY_DB_SELECT_QUERY, DIRECTORY_DB_RESULTS_ORDER_ON_ASCENDING);
        MHSI_LOG_INFO1(("Query String:%s", query_string));
        DBENGINE_API_Exec(db_hdl, query_string, ParseRMDDirectory_CB, &least_time, NULL );

        /* Nothing to collect. Dummy update if list_of_files_to_request_to_mhc = NULL!! */
        if(NULL != list_of_files_to_request_to_mhc)
        {
#ifndef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
            DecideFilesToAcquireBasedOnLanguage();
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

            DecideFilesToAcquireBasedOnAvailableMemory();

            /* Mark ONLY the changed files - so that it will be acquired and notified to clients */
            MarkFilestoUpdateMinSegmentDBs();

            if ( IsFileDownloadPendingForMemory() == true)
            {
                NotifyOldDirectoryDBClose();
            }
            else
            {
                RMD_SendRequestToMHC(RMD_GetMaxFilesOpen());
            }
        }
        /* Handling dummy updates as well as updates for other languages than the preferred lang. */
        if(NULL == list_of_files_to_request_to_mhc)
        {
            RMD_SET_FILE_ACQUISITION_STATE(IBSI_RMD_FILE_ACQUISITION_STATE_COMPLETE);
            NotifyOldDirectoryDBClose();
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
            IBSI_NotifyDBScheduleStatusUpdate(IBSI_DB_SCHEDULE_COMPLETED, IBSI_DIR_DB_RMD);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
            MHSI_NotifyDBScheduleStatusUpdate(MHSI_DB_SCHEDULE_COMPLETED, MHSI_DIR_DB_RMD);
#endif
            MHSI_LOG_INFO1(("Setting ACQUISITION COMPLETE for dummy update"));
        }

        DBENGINE_API_Close(db_hdl);
    }
    else
    {
        MHSI_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
    }

    MHSI_LOG_FN_EXIT(0);
}

static void ResetDirectoryRecordNode(RMD_DB_INFO_NODE* node )
{
    MHSI_DECLARE_FUNCTION("ResetDirectoryRecordNode");
    MHSI_LOG_FN_ENTRY();

    if ( node != NULL)
    {
        RemoveFromList(node);
        node->actual_size = 0;
        node->file_type = IBSI_RMD_ENC_FILE_TYPE_INVALID;
        node->module_handle = MHC_API_INVALID_HANDLE;
        node->is_used = false;
        node->fits_in_available_memory = false;
        memset(node->filename,0,MAX_STORAGE_PATH_LENGTH);
        memset(node->language, 0x00, sizeof(node->language));
    }

    MHSI_LOG_FN_EXIT(0);
}

static void ResetAllDirectoryRecordNodes(void)
{
    int idx = 0;

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
        ResetDirectoryRecordNode(&complete_rmd_dir_db_info[idx]);
    }
}

static RMD_DB_INFO_NODE* FindFileInAcquireList(char* filename)
{
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;

    MHSI_DECLARE_FUNCTION("FindFileInAcquireList");
    MHSI_LOG_FN_ENTRY();

    while (record_list_node != NULL)
    {
        if (strcmp(record_list_node->filename,filename) == 0)
        {
            return (record_list_node);
        }

        record_list_node = record_list_node->next;
    }

    MHSI_LOG_INFO1(("%s", filename));

    MHSI_LOG_FN_EXIT(0);

    return (NULL);
}

static RMD_DB_INFO_NODE* GetFreeNodeToStoreDirectoryRecord(void )
{
    int idx = 0;

    MHSI_DECLARE_FUNCTION("GetFreeNodeToStoreDirectoryRecord");
    MHSI_LOG_FN_ENTRY();

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
        if (complete_rmd_dir_db_info[idx].is_used == false)
        {
            complete_rmd_dir_db_info[idx].is_used = true;
            return (&complete_rmd_dir_db_info[idx]);
        }
    }

    MHSI_LOG_FN_EXIT(0);
    return (NULL);
}

static RMD_DB_MIN_SEGMENT_NODE_INFO* GetFreeNodeToStoreMinDBInfo(void )
{
    int idx = 0;

    MHSI_DECLARE_FUNCTION("GetFreeNodeToStoreDirectoryRecord");
    MHSI_LOG_FN_ENTRY();

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
        if (f_min_segment_db_info[idx].is_used == false)
        {
            f_min_segment_db_info[idx].is_used = true;
            return (&f_min_segment_db_info[idx]);
        }
    }

    MHSI_LOG_FN_EXIT(0);
    return (NULL);
}

static int ParseRMDDirectory_CB(void *pContext,
                        int num_line,
                        char** column_results,
                        char** column_names)
{
    RMD_DB_INFO_NODE* free_node = NULL;
    int32_t start_date_time = 0, end_date_time = 0;
    int32_t schedule_depth_in_hours = 0;
    char file_lang[3];
    int32_t *lowest_file_time = (int32_t*)pContext;
    uint32_t file_type;
    char old_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};
    char preffered_lang[3] = {0,0,0};
#ifdef FEATURE_MEDIA_GATEWAY
    RMD_DB_CURRENT_FILE_LIST_INFO *current_db_node = NULL;
#endif

    MHSI_DECLARE_FUNCTION("ParseRMDDirectory_CB");
    MHSI_LOG_FN_ENTRY();

    RMD_GetPreferredSiLang(preffered_lang);

    MHSI_LOG_INFO1(("File:%s",column_results[0]));
    if (num_line == NUM_COLUMNS_READ_FROM_DIRECTORY)
    {
        schedule_depth_in_hours = RMD_GetMaxScheduleDepth();

        schedule_depth_in_hours = schedule_depth_in_hours * 60 * 60;

        file_type  = atoi(column_results[3]);

        if IS_TIME_FIELD_VALID_FOR_THIS_FIELD_TYPE(file_type)
        {
            start_date_time = atoi(column_results[1]);
            end_date_time = atoi(column_results[2]);
        }

        if ((*lowest_file_time == 0) && (start_date_time != 0))
        {
           *lowest_file_time = start_date_time;
        }

        if ( start_date_time >= (schedule_depth_in_hours + *lowest_file_time) )
        {
            MHSI_LOG_ERROR(("Ignoring as it is beyond schedule depth"));
            MHSI_LOG_INFO1(("start_date_time:%d, schedule_depth_in_hours:%d; lowest_file_time:%d",
                                            start_date_time, schedule_depth_in_hours, *lowest_file_time));
            return 0;
        }

        if IS_LANGUAGE_FIELD_VALID_FOR_THIS_FIELD_TYPE(file_type)
        {
            strncpy(file_lang,column_results[7], 3);
        }
        else
        {
            memset(file_lang, 0x00, sizeof(file_lang));
        }

        /* Mark preferred language is available in the new directory db */
        if(0 == memcmp((const char *)preffered_lang, (const char *)file_lang, 3))
        {
            is_preferred_lang_available = true;
        }


        RMD_GetAccessPath(old_dir_name);

        sprintf(old_dir_name,"%s%s",old_dir_name,column_results[0]);

#ifdef FEATURE_MEDIA_GATEWAY
        if((current_db_node = GetFreeNodeToStoreAllDBInfo()) != NULL)
        {
            current_db_node->is_used= true;
            current_db_node->is_acquired = false;
            current_db_node->file_type = file_type;

            memcpy_s(current_db_node->language, MAX_LANGUAGE_CODE_LENGTH, file_lang, 3);
            current_db_node->language[3] = '\0';

            strcpy_s(current_db_node->filename, MAX_STORAGE_PATH_LENGTH, column_results[0]);
        }
#endif

        /* If files is already acquired, no need to process anything */
        if (MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,(uint8_t*)old_dir_name) == MHSI_INT_STATUS_OK)
        {
#ifdef FEATURE_MEDIA_GATEWAY
            if (current_db_node)
            {
                current_db_node->is_acquired = true;
            }
#endif
            MHSI_LOG_INFO1(("file %s is already acquired", old_dir_name));
        }
        else
        {
            MHSI_LOG_INFO1(("file %s is added to acquire", old_dir_name));

            if ( (free_node = GetFreeNodeToStoreDirectoryRecord()) != NULL)
            {
              /* The array indices of column_results[] are directly correlated to the query in ParseDirectoryDBAndGenerateFileList(). */
                free_node->file_type             = file_type;
                free_node->actual_size         = atoi(column_results[4]);
                free_node->compresed_size = atoi(column_results[5]);
                free_node->version               = atoi(column_results[6]);
                free_node->start_date_time  = start_date_time;
                free_node->end_date_time    = end_date_time;

                strcpy(free_node->filename, column_results[0]);
                memcpy(free_node->language,file_lang, 3);

                InsertFreeNode(free_node);
            }
            else
            {
                MHSI_LOG_FATAL(("RMD Directory has more entries than MAX_RMD_DB_ENTRIES" ));
            }
        }
    }
    else
    {
        MHSI_LOG_FATAL(("Something wrong between query & callback"));
    }

    MHSI_LOG_FN_EXIT(0);

    return 0;
}

static void RemoveFromList(RMD_DB_INFO_NODE* free_node)
{
    RMD_DB_INFO_NODE* prev_db_node = NULL;
    RMD_DB_INFO_NODE* curr_db_node = list_of_files_to_request_to_mhc;

    MHSI_DECLARE_FUNCTION("RemoveFromList");
    MHSI_LOG_FN_ENTRY();

    while (curr_db_node != NULL)
    {
        if (curr_db_node == free_node)
        {
            if ( prev_db_node != NULL )
            {
                prev_db_node->next = free_node->next;
            }
            else
            {
                list_of_files_to_request_to_mhc = free_node->next;
            }

            free_node->next = NULL;
            break;
        }

        prev_db_node = curr_db_node;
        curr_db_node = curr_db_node->next;
    }

    MHSI_LOG_FN_EXIT(0);
}

static void InsertFreeNode(RMD_DB_INFO_NODE* free_node)
{
    RMD_DB_INFO_NODE *prev_node = NULL;
    RMD_DB_INFO_NODE *curr_node = list_of_files_to_request_to_mhc;

    MHSI_DECLARE_FUNCTION("InsertFreeNode");
    MHSI_LOG_FN_ENTRY();

    free_node->next = NULL;

    if (list_of_files_to_request_to_mhc == NULL)
    {
        list_of_files_to_request_to_mhc = free_node;
    }
    else
    {
        while (curr_node != NULL)
        {
            prev_node = curr_node;
            curr_node  = curr_node->next;
        }

        prev_node->next = free_node;
    }

    MHSI_LOG_FN_EXIT(0);
}

void RMD_SendRequestToMHC(int32_t max_requests)
{
    int32_t idx = 0, failed_requests = 0, curr_requests_open = 0;
    char file_path[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("RMD_SendRequestToMHC");
    MHSI_LOG_FN_ENTRY();


    while (record_list_node && (idx<max_requests))
    {
        if ((record_list_node->module_handle == MHC_API_INVALID_HANDLE) &&
            (record_list_node->fits_in_available_memory == true))
        {
            RMD_GetStoragePath(file_path);
            sprintf(file_path,"%s%s", file_path,record_list_node->filename);

            status = MHC_API_ACNM_OpenModuleByName(RMD_GetSessionHandle(),
                                                                                    &(record_list_node->module_handle),
                                                                                    (uint8_t*)record_list_node->filename,
                                                                                    MHC_API_MODULE_STORAGE_TYPE_POSIX,
                                                                                    file_path );

            MHSI_LOG_INFO1(("MHC_API_ACNM_OpenModuleByName returns 0X%x for %s with handle:0X%x",
                                            status, record_list_node->filename, record_list_node->module_handle));

            if ( status == MHC_API_STATUS_OK)
            {
                idx++;
                curr_requests_open++;
            }
            else
            {
                failed_requests++;
                curr_requests_open++;
            }
        }
        else if (record_list_node->module_handle != MHC_API_INVALID_HANDLE)
        {
            curr_requests_open++;
        }
        record_list_node = record_list_node->next;
    }

    MHSI_LOG_EVENT(("idx:%d; failed_requests:%d, curr_requests_open:%d",
                                    idx, failed_requests, curr_requests_open));

    /* We hit a timing issue where we got a new version of AC and while waiting for new DB we reached
     * here and set the state to IBSI_RMD_FILE_ACQUISITION_STATE_COMPLETE from
     * IBSI_RMD_FILE_UPDATE_ACQUISITION_STATE_IN_PROGRESS and there by on new DB arrival
     * couldn't find it as an update  */
    if ((curr_requests_open == 0) &&
        (RMD_GET_FILE_ACQUISITION_STATE() != IBSI_RMD_FILE_UPDATE_ACQUISITION_STATE_IN_PROGRESS))
    {
        /* There is no more requests to MHC in pipeline, meaning all the files as per
         * the availalble directory.db has been acquired successfully. */
        RMD_SET_FILE_ACQUISITION_STATE(IBSI_RMD_FILE_ACQUISITION_STATE_COMPLETE);
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        IBSI_NotifyDBScheduleStatusUpdate(IBSI_DB_SCHEDULE_COMPLETED, IBSI_DIR_DB_RMD);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        MHSI_NotifyDBScheduleStatusUpdate(MHSI_DB_SCHEDULE_COMPLETED, MHSI_DIR_DB_RMD);
#endif
        MHSI_LOG_INFO1(("ACQUISITION COMPLETE: All Files are successfully downloaded"));
    }

    MHSI_LOG_FN_EXIT(0);
}

static void NotifyOldDirectoryDBClose(void)
{
    char file_path[MHSI_MAX_FILE_NAME_LENGTH] = {0};

    MHSI_DECLARE_FUNCTION("NotifyOldDirectoryDBClose");
    MHSI_LOG_FN_ENTRY();

    if ( (GetPreviousRMDDirectoryDBName(file_path, f_curr_db_name, true) == MHSI_API_STATUS_OK) &&
         ((MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,(uint8_t*)file_path) == MHSI_INT_STATUS_OK)))
    {
        memset(file_path,0,MHSI_MAX_FILE_NAME_LENGTH);
        if(GetPreviousRMDDirectoryDBName(file_path, f_curr_db_name, false) == MHSI_API_STATUS_OK)
        {
            MHSI_LOG_EVENT(("Send Close to old db:%s", file_path));
            RMD_NotifyNewDB(file_path,IBSI_DB_CLOSE);
        }
    }

    MHSI_LOG_FN_EXIT(0);
}

void ProcessModuleArrival(MHC_API_HANDLE module_handle)
{
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;
    char db_filename[MAX_STORAGE_PATH_LENGTH] = {0};
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#ifdef ENABLE_EMD_SUPPORT
    DP_PL_RMD_SERVICE_LOGO_DB_UPDATED payload;
#endif

    MHSI_DECLARE_FUNCTION("ProcessModuleArrival");
    MHSI_LOG_FN_ENTRY();

    print_record_list();

    MHSI_LOG_INFO1(("module_handle:0X%x", module_handle));

    while (record_list_node)
    {
        if ((record_list_node->is_used == true) &&
            (record_list_node->module_handle == module_handle))
        {
            MHSI_LOG_INFO1(("File_Acquired %s acquired successfully", record_list_node->filename));
            MHSI_LOG_EVENT(("File_Acquired %s acquired successfully", record_list_node->filename));

            memset(db_filename, 0, MAX_STORAGE_PATH_LENGTH);
            /* to know min segment dbs */
            strcpy(db_filename, record_list_node->filename);

            status = ProcessIndividualSegmentArrival(record_list_node);

            if (MHSI_INT_STATUS_OK == status)
            {
#ifdef FEATURE_MEDIA_GATEWAY
                UpdateFileCollectionStatusInCurrentList(record_list_node);
#endif
                RMD_UpdateMemoryUsage(record_list_node->actual_size,0);

#ifdef ENABLE_EMD_SUPPORT
                if(record_list_node->file_type == IBSI_RMD_ENC_FILE_TYPE_SERVICE_DB)
                {
                    RMD_GetAccessPath(payload.db_file_path);
                    strcpy(payload.db_file_name, record_list_node->filename);
                    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, DP_EV_RMD_SERVICE_LOGO_DB_UPDATED, (void*)&payload, sizeof(payload));
                }
#endif
            }

            ResetDirectoryRecordNode(record_list_node);
            break;
        }
        record_list_node = record_list_node->next;
    }


    /* Insufficient memory, notify client */
    if ( IsFileDownloadPendingForMemory() == true)
    {
        NotifyOldDirectoryDBClose();
    }
    else
    {
        /* Min depth of segments are acquired, notify client */
        if(IsMinSegmentAcquired(db_filename) == true)
        {
            NotifyOldDirectoryDBClose();
        }

        /* Continue to acquire sections */
        RMD_SendRequestToMHC(INCREMENTAL_ACQUISITION_REQUEST_SIZE);
    }

    print_record_list();
    MHSI_LOG_FN_EXIT(0);
}

static bool IsFileDownloadPendingForMemory(void)
{
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;
    bool ret_value = false;

    MHSI_DECLARE_FUNCTION("IsFileDownloadPendingForMemory");
    MHSI_LOG_FN_ENTRY();

    if (record_list_node == NULL)
    {
        return false;
    }

    while (record_list_node != NULL)
    {

        if (record_list_node->module_handle == MHC_API_INVALID_HANDLE)
        {
            if (record_list_node->fits_in_available_memory == true)
            {
                MHSI_LOG_INFO1(("There is memory to download this file"));
                ret_value = false;
                break;
            }
            else if (record_list_node->fits_in_available_memory == false)
            {
                MHSI_LOG_INFO1(("Memory has to be freed up"));
                ret_value = true;
                break;
            }
        }
        record_list_node = record_list_node->next;
    }

    MHSI_LOG_FN_EXIT(0);

    return (ret_value);
}

static MHSI_INT_STATUS UncompressFile(char  *input_file,
                     char  *output_file, MHSI_INT_DECOMPRESSION_MANAGER_TYPE file_format, int src_file_size, int dcmp_file_size)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS decomp_status = SYSTEM_STATUS_NOT_OK;
    char dcmp_path_name[FULL_PATH_LENGTH] = {0};
    char dcmp_file_name[FULL_PATH_LENGTH] = {0};
#ifdef MHSI_FS_POSIX_USED
    struct stat   src_st = {0};
    struct stat   des_st = {0};
    int           ret = 0;
#endif

    MHSI_DECLARE_FUNCTION("UncompressFile");
    MHSI_LOG_FN_ENTRY();

    /*While file being decompressed, dCTAP may attach the file and cause node/dCTAP crash,
    so decompress with temporary file name (dcmp_filename) and rename to destination file name once decompression completed */
    RMD_GetAccessPath(dcmp_path_name);
    snprintf(dcmp_file_name, FULL_PATH_LENGTH, "%s%s%s", dcmp_path_name, TEMP_DECOMPRESSION_PREFIX,
            (output_file + strnlen_s(dcmp_path_name, FULL_PATH_LENGTH)));
    MHSI_LOG_INFO1(("dcmp_file_name %s output_file %s", dcmp_file_name, output_file));

    switch(file_format)
    {
        case MHSI_INT_DECOMPRESSION_MANAGER_TYPE_ZLIB:
        {
            decomp_status = ZLIB_API_UncompressFile((uint8_t*)input_file, (uint8_t*) dcmp_file_name );
            if (ZLIB_STATUS_OK == decomp_status)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_ERROR(("ZLIB decompression Failed status 0x%X %s", decomp_status, input_file));
            }
        }
        break;
#ifdef ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
        case MHSI_INT_DECOMPRESSION_MANAGER_TYPE_XZ:
        {
            decomp_status = XZ_API_UncompressFile((uint8_t*)input_file, (uint8_t*) dcmp_file_name );
            if ( XZ_STATUS_OK == decomp_status)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_ERROR(("XZ decompression Failed status 0x%X %s", decomp_status, input_file));
            }
        }
        break;
#endif
        default:
        {
            MHSI_LOG_FATAL(("File type unsupported!"));
        }
        break;
    }

#ifdef MHSI_FS_POSIX_USED
    if (status == MHSI_INT_STATUS_OK)
    {
        if ((0 != stat(input_file, &src_st)) || (0 != stat(dcmp_file_name, &des_st)) ||
                      (src_file_size != src_st.st_size) || (dcmp_file_size != des_st.st_size))
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_LOG_ERROR(("Source and destination file size mismatch %d %d %d %d", src_file_size, src_st.st_size, dcmp_file_size, des_st.st_size));
        }
    }
#endif

    if (MHSI_INT_STATUS_OK == status &&
            MHSI_INT_STATUS_OK != MHSI_CC_FM_RenameFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, dcmp_file_name, output_file))
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_LOG_ERROR(("Renaming decompressed file to destination file failed"));
    }

    if (MHSI_INT_STATUS_NOT_OK == status)
    {
        MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, dcmp_file_name);
    }

    MHSI_LOG_FN_EXIT(0);
    return status;
}

MHSI_INT_STATUS ProcessIndividualSegmentArrival(RMD_DB_INFO_NODE* file_node)
{
    char input_file[FULL_PATH_LENGTH] = {0};
    char output_file[FULL_PATH_LENGTH] = {0};
    DBENGINE_API_DbContext* db_hdl = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_DECOMPRESSION_MANAGER_TYPE file_type ;

    MHSI_DECLARE_FUNCTION("ProcessIndividualSegmentArrival");
    MHSI_LOG_FN_ENTRY();

    RMD_GetStoragePath(input_file);
    sprintf(input_file, "%s%s", input_file, file_node->filename);

    RMD_GetAccessPath(output_file);
    sprintf(output_file, "%s%s", output_file,file_node->filename);

    file_type = RMD_GetFileFormat();

    if (MHSI_INT_DECOMPRESSION_MANAGER_TYPE_NONE != file_type)
    {
        if ( MHSI_INT_STATUS_OK != UncompressFile(input_file, output_file, file_type,file_node->compresed_size, file_node->actual_size ))
        {
            MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, output_file);
            MHSI_LOG_FATAL(("Uncompression Failed"));
        }
        else
        {
            MHSI_LOG_INFO1(("Uncompress OK"));
            if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open(output_file, &db_hdl)))
            {
                MHSI_LOG_INFO1(("ProcessIndividualSegmentArrival: DBENGINE_API_Open() failed with 0x%X",db_status));
            }
            else
            {
                DBENGINE_API_Close(db_hdl);
            }
            status = MHSI_INT_STATUS_OK;
            RMD_NotifyNewDB(file_node->filename, IBSI_DB_OPEN);
        }
    }
    else
    {
        if (MHSI_CC_FM_CopyFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
                                                      (uint8_t*)input_file,(uint8_t*)output_file,
                                                      file_node->actual_size) == MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_INFO1(("MHSI_CC_FM_CopyFile success; notify %s", input_file));
            RMD_NotifyNewDB(file_node->filename, IBSI_DB_OPEN);
            status = MHSI_INT_STATUS_OK;
        }
        else
        {
            MHSI_LOG_FATAL(("MHSI_CC_FM_CopyFile fails for %s", input_file));
        }
    }

    if ( MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,input_file) != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_FATAL(("MHSI_CC_FM_DeleteFile fails for %s", input_file));
    }

    if (MHC_API_STATUS_OK != MHC_API_MODULE_DeleteModule(file_node->module_handle))
    {
        MHSI_LOG_FATAL(("MHC_API_MODULE_DeleteModule fails for %s", input_file));
    }

    MHSI_LOG_FN_EXIT(0);

    return status;
}

static int CloseAndDeleteOldVersion_CB(void *pContext, int num_line, char** column_results, char** column_names)
{
    char old_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};

    MHSI_DECLARE_FUNCTION("CloseAndDeleteOldVersion_CB");
    MHSI_LOG_FN_ENTRY();

    RMD_GetAccessPath(old_dir_name);

    sprintf(old_dir_name,"%s%s",old_dir_name,column_results[0]);

    if (MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,(uint8_t*)old_dir_name) == MHSI_INT_STATUS_OK)
    {
        (void)MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,old_dir_name);

        RMD_UpdateMemoryUsage(0,atoi(column_results[1]));

        MHSI_LOG_INFO1(("%s deleted", old_dir_name));
    }

    MHSI_LOG_FN_EXIT(0);

    return(0);

}

void RMD_ProcessOpenAck(char *new_dir_name)
{

    MHSI_DECLARE_FUNCTION("RMD_ProcessOpenAck");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("%s", new_dir_name));

    MHSI_LOG_EVENT(("RMD_ProcessOpenAck called for %s", new_dir_name));

    /* We dont need to take any action for this as per current design/requirement */

    MHSI_LOG_FN_EXIT(0);
}

void RMD_ProcessCloseAck(char *file_name)
{
    MHSI_RMD_CLIENT_ACKNOWLEDGEMENT payload;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("RMD_ProcessCloseAck");
    MHSI_LOG_FN_ENTRY();

    memset(payload.filename, 0x0, MAX_FILENAME_LENGTH);
    memcpy(payload.filename,file_name,strlen(file_name));

    status = MHSI_PostEventToMhsiTask(MHSI_RMD_EV_CLIENT_ACKNOWLEDGEMENT, &payload, sizeof(payload));

    if ( status == MHSI_INT_STATUS_OK )
    {
        MHSI_LOG_INFO1(("MHSI_RMD_EV_CLIENT_ACKNOWLEDGEMENT post successful"));
    }

    MHSI_LOG_FN_EXIT(0);

    return;
}

/* Do the below on directory DB closed acknowledgment callback.
 * - Shutdown all the databases and restart acquition in case of language change or
 *      active DB getting closed due to error in acquition or low memory.
 * - Remove only old files by attaching with the active directory DB. If active directory
 *      still getting acquired then attach with the next directory DB closure to
 *      old directory version and remove only old files.
 */
void Action_RMD_ProcessCloseAcknowledgement(int8_t *payload)
{
    MHSI_RMD_CLIENT_ACKNOWLEDGEMENT* pld = (MHSI_RMD_CLIENT_ACKNOWLEDGEMENT*)payload;
    char attach_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};
    char active_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};
    int old_dir_ver = 0;
    int active_dir_ver = 0;

    MHSI_DECLARE_FUNCTION("Action_RMD_ProcessCloseAcknowledgement");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_EVENT(("state:%d old_dir:%s", RMD_GET_FILE_ACQUISITION_STATE(), pld->filename));

    // Do shutdown and restart for : Restart/language change usecase or active DB getting closed usecase
    if ((RMD_GET_FILE_ACQUISITION_STATE() == IBSI_RMD_FILE_ACQUISITION_STATE_RESTART_IN_PROGRESS) ||
        ((MHSI_INT_STATUS_OK == GetDirectoryDbVersion(pld->filename, &old_dir_ver)) &&
         (MHSI_INT_STATUS_OK == GetDirectoryDbVersion(f_curr_db_name, &active_dir_ver)) &&
         (active_dir_ver == old_dir_ver)))
    {
        MHSI_LOG_INFO1(("old_dir_ver:%d active_dir_ver:%d", old_dir_ver, active_dir_ver));
        RMD_Shutdown_And_Restart(pld->filename);
    }
    else
    {
        /* Attach with the active directory DB and close the old files */
        if (MHSI_INT_STATUS_OK == GetActiveDirectoryDbName(active_dir_name))
        {
            RMD_ProcessCloseDirectoryDB(pld->filename, active_dir_name);
        }
        /* Get next dirctory name from the old directory to be closed */
        else if (MHSI_API_STATUS_OK == GetAttachDirectoryDBName(attach_dir_name, pld->filename))
        {
            RMD_ProcessCloseDirectoryDB(pld->filename, attach_dir_name);
        }
        else
        {
            MHSI_LOG_WARN(("No active rmd directory DB present"));
        }

        DecideFilesToAcquireBasedOnAvailableMemory();

        if (IsFileDownloadPendingForMemory() == true)
        {
            MHSI_LOG_INFO1(("Old DB Closed due to lack of memory"));
            RMD_SendRequestToMHC(INCREMENTAL_ACQUISITION_REQUEST_SIZE);
        }
    }
    MHSI_LOG_FN_EXIT(0);
}

static void RMD_ProcessCloseDirectoryDB(char *file_name, char *attach_db_name)
{
    DBENGINE_API_DbContext* db_hdl = NULL;
    static char query_string[MAX_QUERY_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    char old_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};

    MHSI_DECLARE_FUNCTION("RMD_ProcessCloseDirectoryDB");
    MHSI_LOG_FN_ENTRY();

    RMD_GetAccessPath(old_dir_name);
    sprintf(old_dir_name,"%s%s", old_dir_name, file_name);

    MHSI_LOG_INFO1(("old_dir_name: %s attach_db_name: %s", old_dir_name, attach_db_name));

    if (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(old_dir_name, &db_hdl)))
    {
        memset(query_string, 0, MAX_QUERY_LENGTH);

        MHSI_LOG_INFO1(("DBENGINE_API_Open success for:%s", old_dir_name));

        sprintf(query_string, "ATTACH DATABASE '%s' AS 'new';", attach_db_name);
        MHSI_LOG_INFO1(("query_string:%s", query_string));

        if ( ( status = DBENGINE_API_Exec( db_hdl, query_string, NULL, NULL, NULL)) == DBENGINE_API_STATUS_OK)
        {
            sprintf(query_string, "%s%s", DIRECTORY_DB_SELECT_FILENAME_QUERY, WHERE_CLAUSE_FOR_DIRECTORY_OLD_VERSION);
            MHSI_LOG_INFO1(("query_string:%s", query_string));
            DBENGINE_API_Exec(db_hdl, query_string, CloseAndDeleteOldVersion_CB, NULL, NULL);
        }
        else
        {
            MHSI_LOG_FATAL(("DBENGINE_API_Exec returns:0x%X for query:%s", status, query_string));
        }

        DBENGINE_API_Close(db_hdl);

        if ( MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,old_dir_name) != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_FATAL(("MHSI_CC_FM_DeleteFile fails for %s", old_dir_name));
        }
        else
        {
            MHSI_LOG_INFO1(("MHSI_CC_FM_DeleteFile success for %s", old_dir_name));
        }
    }
    else
    {
        MHSI_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
    }

    MHSI_LOG_FN_EXIT(0);

}

void RMD_GetCurrentDirectoryDBName(char* current_rmd_dir_name)
{
    MHSI_DECLARE_FUNCTION("RMD_GetCurrentDirectoryDBName");
    MHSI_LOG_FN_ENTRY();

    if ((f_curr_db_name[0] != '\0') && (current_rmd_dir_name != NULL))
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(current_rmd_dir_name, (rsize_t)MHSI_MAX_FILE_NAME_LENGTH, f_curr_db_name,
                                    (rsize_t)MHSI_MAX_FILE_NAME_LENGTH);
#else
        memcpy(current_rmd_dir_name, f_curr_db_name, MHSI_MAX_FILE_NAME_LENGTH);
#endif
    }

    MHSI_LOG_INFO1(("RMD_GetCurrentDirectoryDBName = [%s]", current_rmd_dir_name));

    MHSI_LOG_FN_EXIT(0);
    return;
}

static void DecideFilesToAcquireBasedOnAvailableMemory(void)
{
    int32_t memory_reqd = 0, free_memory_available = 0;
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;

    MHSI_DECLARE_FUNCTION("DecideFilesToAcquireBasedOnAvailableMemory");
    MHSI_LOG_FN_ENTRY();

    free_memory_available = RMD_GetTotalMemoryAllocated() - RMD_GetCurrentUsedUpMemory();

    MHSI_LOG_INFO1(("f_curr_memory_used:0x%x;free_memory_available:0x%x; Allocated memory:0x%x ",
                                    RMD_GetCurrentUsedUpMemory(), free_memory_available, RMD_GetTotalMemoryAllocated() ));

    while (record_list_node)
    {
        MHSI_LOG_INFO1(("file:%s; size:%d\n", record_list_node->filename, record_list_node->actual_size));
        memory_reqd += record_list_node->actual_size;

        if (memory_reqd > free_memory_available)
        {
            break;
        }
        record_list_node->fits_in_available_memory = true;
        record_list_node = record_list_node->next;
    }

   /* We need to decide how the to delete the old files & then re-start the acquisition.
     if (memory_free_up_reqd = true)
    {
        ClearMemoryForNewFiles();
    }*/

    MHSI_LOG_FN_EXIT(0);
}

void RMD_StopAll(char* file_name)
{
    DBENGINE_API_DbContext* db_hdl = NULL;
    static char query_string[MAX_QUERY_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    char full_path_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};
    bool reset_node = false;
    char* db_name =  NULL;

    MHSI_DECLARE_FUNCTION("RMD_StopAll");
    MHSI_LOG_FN_ENTRY();

    if ( file_name == NULL)
    {
        /* Close if any old directory exists */
        NotifyOldDirectoryDBClose();
        db_name = f_curr_db_name;
    }
    else
    {
        db_name = file_name;
    }
    RMD_GetAccessPath(full_path_dir_name);
    sprintf(full_path_dir_name,"%s%s", full_path_dir_name, db_name);

    /* Open the file only if available */
    if ((MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, (uint8_t *)full_path_dir_name) == MHSI_INT_STATUS_OK) &&
        (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(full_path_dir_name, &db_hdl))))
    {
        memset(query_string, 0, MAX_QUERY_LENGTH);

        MHSI_LOG_INFO1(("DBENGINE_API_Open success for:%s", full_path_dir_name));

        sprintf(query_string, "%s", DIRECTORY_DB_SELECT_SHUTDOWN_QUERY);
        MHSI_LOG_INFO1(("query_string:%s", query_string));
        DBENGINE_API_Exec(db_hdl, query_string, SuspendMHCFileForOldVersion_CB, &reset_node, NULL);

        DBENGINE_API_Close(db_hdl);
    }
    else
    {
        MHSI_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
    }

    /* Reset minimum segment nodes */
    ResetAllMinDBNodes();

    RMD_NotifyNewDB(db_name, IBSI_DB_CLOSE);

    MHSI_LOG_FN_EXIT(0);
}

static void RMD_Shutdown_And_Restart(char* file_name)
{
    DBENGINE_API_DbContext* db_hdl = NULL;
    static char query_string[MAX_QUERY_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    char old_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};
    int payload = 0;

    MHSI_DECLARE_FUNCTION("RMD_Shutdown_And_Restart");
    MHSI_LOG_FN_ENTRY();

     RMD_GetAccessPath(old_dir_name);
     sprintf(old_dir_name,"%s%s", old_dir_name, file_name);

    /* Open the file only if available */
    if ((MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, (uint8_t *)old_dir_name) == MHSI_INT_STATUS_OK) &&
        (DBENGINE_API_STATUS_OK == (status = DBENGINE_API_Open(old_dir_name, &db_hdl))))
    {
        memset(query_string, 0, MAX_QUERY_LENGTH);

        MHSI_LOG_INFO1(("DBENGINE_API_Open success for:%s", old_dir_name));

        sprintf(query_string, "%s", DIRECTORY_DB_SELECT_SHUTDOWN_QUERY);
        MHSI_LOG_INFO1(("query_string:%s", query_string));
        DBENGINE_API_Exec(db_hdl, query_string, CloseAndDeleteOldVersion_CB, NULL, NULL);

        DBENGINE_API_Close(db_hdl);

        if ( MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,old_dir_name) != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_FATAL(("MHSI_CC_FM_DeleteFile fails for %s", old_dir_name));
        }
        else
        {
            MHSI_LOG_INFO1(("MHSI_CC_FM_DeleteFile success for %s", old_dir_name));
        }

        /* This is as good as restart, so send MHC_API_EVENT_SESSION_AC_ACQUIRED event itself */
        RMD_HandleSessionEvents(RMD_GetSessionHandle(), MHC_API_EVENT_SESSION_AC_ACQUIRED, &payload);
    }
    else
    {
        MHSI_LOG_FATAL(("DBENGINE_API_Open returns:0x%X", status));
    }

    MHSI_LOG_FN_EXIT(0);

}

static void RMD_UpdateMemoryUsage(int32_t used_memory, int32_t freed_memory)
{
    f_curr_memory_used -= used_memory;
    f_curr_memory_used += freed_memory;
}

static int32_t RMD_GetCurrentUsedUpMemory(void)
{
    return f_curr_memory_used;
}

static void DecideFilesToAcquireBasedOnLanguage(void)
{
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;
    RMD_DB_INFO_NODE *node_to_delete = NULL;
    char current_req_lang[3] = {0, 0, 0};

    MHSI_DECLARE_FUNCTION("DecideFilesToAcquireBasedOnLanguage");
    MHSI_LOG_FN_ENTRY();

    if(is_preferred_lang_available == true)
    {
        RMD_GetPreferredSiLang(current_req_lang);
    }
    else
    {
        RMD_GetDefaultSiLang(current_req_lang);
    }

    while (record_list_node)
    {
        if IS_LANGUAGE_FIELD_VALID_FOR_THIS_FIELD_TYPE(record_list_node->file_type)
        {
            if(0 != memcmp((const char *)current_req_lang, (const char *)record_list_node->language, 3))
            {
                node_to_delete = record_list_node;
            }
        }
        record_list_node = record_list_node->next;

        if ( node_to_delete != NULL )
        {
            MHSI_LOG_INFO1(("Removing %s", node_to_delete->filename));
            ResetDirectoryRecordNode(node_to_delete);
            node_to_delete = NULL;
        }
    }

    MHSI_LOG_FN_EXIT(0);
}

static uint32_t GetDBSegmentNumber(char *filename)
{
    uint32_t db_segment_num = IBSI_INVALID_SEGMENT_NUM;
    char segment_num[2] = {0};
    char *s_num;

    MHSI_DECLARE_FUNCTION("GetDBSegmentNumber");
    MHSI_LOG_FN_ENTRY();

    s_num = NULL;

    if ( (s_num = strstr(filename, IBSI_SEGMENT_NAME)) != NULL)
    {
        s_num += IBSI_SEGMENT_NAME_LEN;
        segment_num[0] = *s_num;
        db_segment_num = atoi(segment_num);

        MHSI_LOG_INFO1(("segment_num:%s %d", segment_num, db_segment_num));
    }

    MHSI_LOG_FN_EXIT(0);

    return db_segment_num;
}

static void MarkFilestoUpdateMinSegmentDBs(void)
{
    uint32_t min_segment_num = 0;
    uint32_t db_segment_num = IBSI_INVALID_SEGMENT_NUM;
    RMD_DB_INFO_NODE *record_list_node = list_of_files_to_request_to_mhc;
    RMD_DB_MIN_SEGMENT_NODE_INFO *min_db_node = NULL;

    MHSI_DECLARE_FUNCTION("MarkFilestoUpdateMinSegmentDBs");
    MHSI_LOG_FN_ENTRY();

    total_required_min_db_nodes = 0;
    is_notified = false;
    min_segment_num = RMD_GetMinPrioritySegmentNum();

    while (record_list_node)
    {
       /* Init */
        min_db_node = NULL;
        db_segment_num = IBSI_INVALID_SEGMENT_NUM;

        db_segment_num = GetDBSegmentNumber(record_list_node->filename);

        if( (db_segment_num != IBSI_INVALID_SEGMENT_NUM) && (db_segment_num < min_segment_num))
        {
            if((min_db_node = GetFreeNodeToStoreMinDBInfo()) != NULL)
            {
                min_db_node->is_acquired = false;
                strcpy(min_db_node->filename, record_list_node->filename);
                total_required_min_db_nodes ++;
            }
        }
        record_list_node = record_list_node->next;
    }
    MHSI_LOG_INFO1(("total_required_min_db_nodes=%d", total_required_min_db_nodes));
    MHSI_LOG_FN_EXIT(0);

}


static bool IsMinSegmentAcquired(char *file_name)
{
    bool is_acquired = false;
    uint32_t idx=0;

    MHSI_DECLARE_FUNCTION("IsMinSegmentAcquired");
    MHSI_LOG_FN_ENTRY();

    /* All are already acquired */
    if(total_required_min_db_nodes == 0)
    {
        /* Notify only once - because new rmd_enc_dir.db is arrived */
        if(is_notified == false)
        {
            is_notified = true;
            is_acquired = true;
        }
        /* else nothing to notify */
        return is_acquired;
    }
    else
    {
        is_acquired = true;
    }

    for(idx = 0; idx < MAX_RMD_DB_ENTRIES; idx++)
    {
       if(f_min_segment_db_info[idx].is_used == false)
       {
         break;
       }
       else if(strcmp(file_name, f_min_segment_db_info[idx].filename) == 0)
       {
         f_min_segment_db_info[idx].is_acquired = true;
         total_required_min_db_nodes --;
         break;
       }
    }

    for(idx = 0; idx < MAX_RMD_DB_ENTRIES; idx++)
    {
       if(f_min_segment_db_info[idx].is_used == false)
       {
         break;
       }
       else if(f_min_segment_db_info[idx].is_acquired == false)
       {
         is_acquired = false;
         break;
       }
    }

    MHSI_LOG_INFO1(("total_required_min_db_nodes=%d is_acquired=%d", total_required_min_db_nodes, is_acquired));

    if(is_acquired == true)
    {
        is_notified = true;
        MHSI_LOG_INFO1(("Resetting all nodes" ));
        ResetAllMinDBNodes();
    }
    MHSI_LOG_FN_EXIT(0);

    return is_acquired;
}

static void ResetAllMinDBNodes(void)
{
    int idx = 0;

    total_required_min_db_nodes = 0;

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
       f_min_segment_db_info[idx].is_used = false;
       f_min_segment_db_info[idx].is_acquired = false;
       memset(f_min_segment_db_info[idx].filename, 0, MAX_STORAGE_PATH_LENGTH);
    }

}

void RMD_Set_AcquisitionState(IBSI_RMD_FILE_ACQUISITION_STATE state)
{
    RMD_SET_FILE_ACQUISITION_STATE(state);
}

#ifdef FEATURE_MEDIA_GATEWAY
static RMD_DB_CURRENT_FILE_LIST_INFO* GetFreeNodeToStoreAllDBInfo(void)
{
    int idx = 0;
    RMD_DB_CURRENT_FILE_LIST_INFO *free_node= NULL;
    MHSI_DECLARE_FUNCTION("GetFreeNodeToStoreAllDBInfo");
    MHSI_LOG_FN_ENTRY();

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
        if (f_current_file_list_db_info[idx].is_used == false)
        {
            f_current_file_list_db_info[idx].is_used = true;
            free_node = &f_current_file_list_db_info[idx];
            break;
        }
    }

    MHSI_LOG_FN_EXIT(0);
    return free_node;
}

static void UpdateFileCollectionStatusInCurrentList(RMD_DB_INFO_NODE* node)
{
    uint32_t idx=0;
    int str_operation_ret_status = EOK;

    MHSI_DECLARE_FUNCTION("UpdateFileCollectionStatusInCurrentList");
    MHSI_LOG_FN_ENTRY();

    for(idx = 0; idx < MAX_RMD_DB_ENTRIES; idx++)
    {
        if(f_current_file_list_db_info[idx].is_used == true)
        {
            if(ERR_IS_OK(strcmp_s((char*)node->filename, MAX_STORAGE_PATH_LENGTH,
                    f_current_file_list_db_info[idx].filename, &str_operation_ret_status)) && \
                    (!str_operation_ret_status))
            {
                f_current_file_list_db_info[idx].is_acquired = true;
                break;
            }
        }
    }

    MHSI_LOG_FN_EXIT(0);
}


static void ResetAllCurrentListDBNodes(void)
{
    int idx = 0;

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
        f_current_file_list_db_info[idx].is_used = false;
        f_current_file_list_db_info[idx].is_acquired = false;
        f_current_file_list_db_info[idx].file_type = IBSI_RMD_ENC_FILE_TYPE_INVALID;
        memset_s(f_current_file_list_db_info[idx].language, MAX_LANGUAGE_CODE_LENGTH, 0x00,
                        MAX_LANGUAGE_CODE_LENGTH);
        memset_s(f_current_file_list_db_info[idx].filename, MAX_STORAGE_PATH_LENGTH,0x00,
                                MAX_STORAGE_PATH_LENGTH);
    }

}
void RMD_GetCurrentFileListInfo(void *list_info, unsigned int *number_of_db_infos_copied,
                                                                                unsigned char* pref_language)
{
    int idx = 0;
    int str_operation_ret_status = EOK;

    MHSI_DECLARE_FUNCTION("RMD_GetCurrentFileListInfo");
    MHSI_LOG_FN_ENTRY();

    if ((list_info == NULL) || (number_of_db_infos_copied== NULL) || (pref_language == NULL))
    {
        MHSI_LOG_FATAL(("RMD_GetCurrentFileListInfo Invalid argument"));
        return;
    }
    *number_of_db_infos_copied = 0;

    for (idx=0;idx<MAX_RMD_DB_ENTRIES; idx++)
    {
        if (f_current_file_list_db_info[idx].is_used == true)
        {
            /* If rmd db file type is either IBSI_RMD_ENC_FILE_TYPE_RMD_STRINGS_DB
             * OR IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB
             * AND rmd db file language is not same as pref_language
             * THEN ignore the current entry and move to next.
            */
            if (((f_current_file_list_db_info[idx].file_type == IBSI_RMD_ENC_FILE_TYPE_RMD_STRINGS_DB) || \
                (f_current_file_list_db_info[idx].file_type == IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB)) && \
                (ERR_IS_OK(strcmp_s((char*)f_current_file_list_db_info[idx].language, \
                (MAX_LANGUAGE_CODE_LENGTH - 1U) ,(const char *)pref_language, &str_operation_ret_status))) && \
                (str_operation_ret_status))
            {
                MHSI_LOG_INFO1(("RMD_GetCurrentFileListInfo Filename %s is not of pref_language type",\
                               f_current_file_list_db_info[idx].filename));
                continue;
            }
            strcpy_s(((MHSI_API_CURRENT_FILE_LIST_INFO*)list_info)[*number_of_db_infos_copied].filename,
                                MHSI_MAX_FILE_NAME_LENGTH,
                                f_current_file_list_db_info[idx].filename);
            if (f_current_file_list_db_info[idx].is_acquired)
            {
                ((MHSI_API_CURRENT_FILE_LIST_INFO*)list_info)[*number_of_db_infos_copied].file_collection_status =
                                            MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            }
            else
            {
                ((MHSI_API_CURRENT_FILE_LIST_INFO*)list_info)[*number_of_db_infos_copied].file_collection_status =
                                            MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START;
            }
            MHSI_LOG_INFO1(("RMD_GetCurrentFileListInfo Name %s status 0x%x",
                           f_current_file_list_db_info[idx].filename,
                           f_current_file_list_db_info[idx].is_acquired));

            *number_of_db_infos_copied +=1;
        }
    }
    MHSI_LOG_FN_EXIT(0);

    return;
}

void RMD_NotifyDBStatusUpdate(char* box_language)
{
    int idx = 0;
    int str_operation_ret_status = EOK;

    MHSI_DECLARE_FUNCTION("RMD_NotifyDBStatusUpdate");
    MHSI_LOG_FN_ENTRY();

    if (box_language == NULL)
    {
        MHSI_LOG_FATAL(("RMD_NotifyDBStatusUpdate Invalid argument"));
        return;
    }

    for (idx=0; idx < MAX_RMD_DB_ENTRIES; idx++)
    {
        if (f_current_file_list_db_info[idx].is_used == true)
        {
            /* If rmd db file type is either IBSI_RMD_ENC_FILE_TYPE_RMD_STRINGS_DB
             * OR IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB
             * AND rmd db file language is same as box lang
             * AND rmd db file is_acquired
             * THEN notify DB status update to clients.
            */
            if (((f_current_file_list_db_info[idx].file_type
                    == IBSI_RMD_ENC_FILE_TYPE_RMD_STRINGS_DB) || \
                    (f_current_file_list_db_info[idx].file_type
                    == IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB)) && \
                (ERR_IS_OK(strcmp_s((char*)f_current_file_list_db_info[idx].language, \
                    (MAX_LANGUAGE_CODE_LENGTH - 1U) ,(const char *)box_language,
                    &str_operation_ret_status))) && \
                (!str_operation_ret_status) && \
                (f_current_file_list_db_info[idx].is_acquired))
            {
                MHSI_LOG_INFO1(("RMD_NotifyDBStatusUpdate Filename %s",\
                                    f_current_file_list_db_info[idx].filename));

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
                IBSI_NotifyDBStatusUpdate(f_current_file_list_db_info[idx].filename, \
                                                IBSI_DB_OPEN, IBSI_DIR_DB_RMD);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                MHSI_NotifyDBStatusUpdate(f_current_file_list_db_info[idx].filename, \
                                                MHSI_DB_OPEN, MHSI_DIR_DB_RMD);
#endif
            }
        }
    }

    MHSI_LOG_FN_EXIT(0);

    return;
}

#endif

static void CheckAndDeleteOldModule(void)
{
    MHC_API_STATUS  status = MHC_API_STATUS_NOT_OK;
    char            current_dir_name[MAX_STORAGE_PATH_LENGTH] = {0};
    char            src_file[MAX_STORAGE_PATH_LENGTH] = {0};

    /* Check and delete the module if not collected  */
    if (MHSI_INT_STATUS_OK != GetActiveDirectoryDbName(current_dir_name))
    {
        status = MHC_API_MODULE_DeleteModuleSync(f_rmd_db_module_handle);
        MHSI_LOG_INFO1(("Delete module: status: 0x%X handle:%X current_dir_name:%s",
            status, f_rmd_db_module_handle, current_dir_name));

        f_rmd_db_module_handle = 0;

        RMD_GetStoragePath(src_file);
        snprintf(current_dir_name, MAX_STORAGE_PATH_LENGTH, "%s%s", src_file, f_curr_db_name);

        MHSI_LOG_INFO1(("Incomplete directory file: %s", current_dir_name));

        /* Delete the incomplete DB file collected */
        if (MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, current_dir_name) != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_FATAL(("MHSI_CC_FM_DeleteFile fails for %s", current_dir_name));
        }
    }
}

static MHSI_INT_STATUS GetDirectoryDbVersion(char *directory_db_name, int *dir_ver)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    char            *ptr_underscore = NULL;

    ptr_underscore = strrchr(directory_db_name, '_');
    if (ptr_underscore)
    {
        *dir_ver = strtol(ptr_underscore + 1, NULL, 10);
        status = MHSI_INT_STATUS_OK;
    }
    return status;
}

/* This function returns MHSI_INT_STATUS_OK when active directory db collected */
static MHSI_INT_STATUS GetActiveDirectoryDbName(char *active_dir_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    char            dcmp_path_name[MAX_STORAGE_PATH_LENGTH] = {0};

    /* Get current active directory */
    RMD_GetAccessPath(dcmp_path_name);
    snprintf(active_dir_name, MAX_STORAGE_PATH_LENGTH, "%s%s", dcmp_path_name, f_curr_db_name);

    status = MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, (uint8_t *)active_dir_name);
    MHSI_LOG_INFO1(("status: %d active_dir_name:%s", status, active_dir_name));

    return status;
}

