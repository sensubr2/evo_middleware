/*****************************************************************************
*  Copyright (c) 2017       : Cisco (CVTIPL)
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :RMD
*  File Name           :rmd_internal.h
*
*  Description         :This file will handle all header definitions related IBSI RMD.
*
******************************************************************************/
#ifndef RMD_INTERNAL_H
#define RMD_INTERNAL_H

#include "svmrmd.h"

  
#define MAX_CLIENT_NAME_LENGTH          (256)
#define FULL_PATH_LENGTH    MAX_CLIENT_NAME_LENGTH+MAX_STORAGE_PATH_LENGTH
#define MAX_RMD_DB_ENTRIES          (60)
#define NUM_COLUMNS_READ_FROM_DIRECTORY      (8)
#define MAX_QUERY_LENGTH  (512)
#ifdef FEATURE_MEDIA_GATEWAY
#define MAX_LANGUAGE_CODE_LENGTH (4) /*Including null termination*/
#endif

#define IBSI_RMD_CONFIG_FILE            ("rmd.cfg")
#define IBSI_RMD_SUBFEATURE_CONFIG      ("IBSI_RMD_SUBFEATURE_CONFIG")
#define IBSI_RMD_CLIENT_NAME            ("IBSI_RMD_CLIENT_NAME")
#define IBSI_RMD_APP_PID                ("IBSI_RMD_APP_PID")
#define IBSI_RMD_APP_ID                 ("IBSI_RMD_APP_ID")
#define IBSI_RMD_APP_BLOCK_SIZE         ("IBSI_RMD_APP_BLOCK_SIZE")
#define IBSI_RMD_MAX_OPEN_FILES         ("IBSI_RMD_MAX_OPEN_FILES")
#define IBSI_RMD_STORAGE_PATH           ("IBSI_RMD_STORAGE_PATH")
#define IBSI_RMD_ACCESS_PATH        ("IBSI_RMD_ACCESS_PATH")
#define IBSI_RMD_ALLOCATED_MEMORY ("IBSI_RMD_ALLOCATED_MEMORY")
#define IBSI_MAX_SCHEDULE_DEPTH_IN_HOURS ("IBSI_MAX_SCHEDULE_DEPTH_IN_HOURS")
#define IBSI_RMD_MIN_PRIORITY_SEGMENT_NUM ("IBSI_RMD_MIN_PRIORITY_SEGMENT_NUM")

#define MAX_PARAM_BUFFER_LENGTH         (32)



typedef enum _IBSI_RMD_STATE_
{
    IBSI_RMD_STATE_NONE = 0,
    IBSI_RMD_STATE_NOT_INITIALISED = 1,
    IBSI_RMD_STATE_INITIALISED = 2,
    IBSI_RMD_STATE_CLIENT_CREATED = 3,
    IBSI_RMD_STATE_SESSION_CREATED = 4,    
    IBSI_RMD_STATE_SESSION_SUSPEND_IN_PROGRESS = 5,
    IBSI_RMD_STATE_SESSION_SUSPENDED = 6,
    IBSI_RMD_STATE_SESSION_RESUME_IN_PROGRESS = 7,
    IBSI_RMD_STATE_AC_ACQUIRED = 8,
    IBSI_RMD_STATE_SESSION_RUNNING = 9,
    IBSI_RMD_STATE_OPEN_MODULE_REQUESTED = 10,
    IBSI_RMD_STATE_END
} IBSI_RMD_STATE;

typedef enum _IBSI_RMD_FILE_ACQUISITION_STATE_
{
    IBSI_RMD_FILE_ACQUISITION_STATE_START = 0,
    IBSI_RMD_FILE_ACQUISITION_STATE_IDLE = 1,
    IBSI_RMD_FILE_INITIAL_ACQUISITION_STATE_IN_PROGRESS = 2,
    IBSI_RMD_FILE_UPDATE_ACQUISITION_STATE_IN_PROGRESS = 3,
    IBSI_RMD_FILE_ACQUISITION_STATE_COMPLETE = 4,
    IBSI_RMD_FILE_ACQUISITION_STATE_RESTART_IN_PROGRESS = 5,
    IBSI_RMD_FILE_ACQUISITION_STATE_END
} IBSI_RMD_FILE_ACQUISITION_STATE;

typedef struct _CURRENT_CONNECTION_STATE_
{
    uint32_t                xconn;
    SVM_RMD_SIGNAL_STATUS   signal_status;
} CURRENT_CONNECTION_STATE;

typedef struct _IBSI_RMD_SESSION_
{
    MHC_API_HANDLE  session_handle;
    IBSI_RMD_STATE  state;
} IBSI_RMD_SESSION;

typedef struct _IBSI_RMD_CFG_
{
    char        storage_path[MAX_STORAGE_PATH_LENGTH];
    char        dcmp_path[MAX_STORAGE_PATH_LENGTH];
    MHSI_INT_DECOMPRESSION_MANAGER_TYPE file_type;
    uint32_t    app_pid;
    uint32_t    app_id;
    uint32_t    max_open_files;
    uint32_t    max_memory_allocated;
    uint32_t    max_schedule_depth; /* in hours */
    uint32_t    app_block_size;
    uint32_t    min_priority_segment_num; /* if the value is 2, All_Segment_dbs(0,1)  will be acquired 
                and then Close(old_db) notified to clients*/

} IBSI_RMD_CFG;

typedef struct _IBSI_RMD_CLIENT_
{
    char        client_name[MAX_CLIENT_NAME_LENGTH];
    uint32_t    client_handle;
} IBSI_RMD_CLIENT;

typedef struct _ENC_INDIVIDUAL_RULE_TOTAL_INFO_
{
   IBSI_RMD_CFG         cfg_info;
   IBSI_RMD_SESSION     session_info;
   IBSI_RMD_CLIENT      client_info;
   IBSI_RMD_STATE       state;
   uint32_t             curr_connection_value;
} IBSI_RMD_CLIENT_INFO;

typedef struct _RMD_DB_INFO_NODE_
{
    struct _RMD_DB_INFO_NODE_ *next;
    bool is_used;
    MHC_API_HANDLE module_handle;
    uint32_t start_date_time;
    uint32_t end_date_time;
    IBSI_RMD_ENC_FILE_TYPE file_type;
    uint32_t actual_size; /* In bytes, as sent in directory.db */
    uint32_t compresed_size; /* In bytes, as sent in directory.db */
    uint8_t version;
    char language[3];
    char filename[MAX_STORAGE_PATH_LENGTH];
    bool fits_in_available_memory;
} RMD_DB_INFO_NODE;

typedef struct RMD_DB_MIN_SEGMENT_NODE_INFO_
{
    char filename[MAX_STORAGE_PATH_LENGTH];
    bool is_acquired;
    bool is_used;
}RMD_DB_MIN_SEGMENT_NODE_INFO;

#ifdef FEATURE_MEDIA_GATEWAY
typedef struct RMD_DB_CURRENT_FILE_LIST_INFO_
{
    char filename[MAX_STORAGE_PATH_LENGTH];
    char language[MAX_LANGUAGE_CODE_LENGTH];
    IBSI_RMD_ENC_FILE_TYPE file_type;
    bool is_acquired;
    bool is_used;
}RMD_DB_CURRENT_FILE_LIST_INFO;
#endif

typedef struct _IBSI_LANGUAGE_INFO_
{
    char preferred_lang[3];
    char default_lang[3];
    bool is_preferred_lang_set;
    bool is_default_lang_set;
} IBSI_LANGUAGE_INFO;

/* Function Declarations */
IBSI_RMD_STATUS IBSI_RMD_API_Init(void);
void RMD_GetStoragePath(char* path);
void RMD_SetSessionState(IBSI_RMD_STATE state);
void RMD_ResumeSession(bool is_new_connection);
void RMD_NotifyNewDB(char* filename, IBSI_DB_STATUS status);
void RMD_HandleModuleEvents(MHC_API_HANDLE module_handle, MHC_API_EVENT event, MHC_API_TAG payload);
void RMD_HandleSessionEvents(MHC_API_HANDLE session_handle, MHC_API_EVENT event, MHC_API_TAG payload);
void RMD_HandleClientEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload);
void RMD_AcquireDirectoryDB(MHC_API_HANDLE session_handle);
void RMD_RequestModules(MHC_API_HANDLE session_handle, uint32_t start_indx, uint32_t total);
MHC_API_HANDLE RMD_GetSessionHandle(void);
int32_t RMD_GetMaxFilesOpen(void);
void ProcessDirectoryDBArrival(void);
MHSI_INT_STATUS ProcessIndividualSegmentArrival(RMD_DB_INFO_NODE* file_node);
void ProcessModuleArrival(MHC_API_HANDLE module_handle);
void ParseDirectoryDBAndGenerateFileList(char* db_name);
void RMD_SendRequestToMHC(int32_t max_requests);
uint32_t RMD_GetTotalMemoryAllocated(void);
uint32_t RMD_GetMaxScheduleDepth(void);
void RMD_StopAll(char* file_name);
void RMD_GetDefaultSiLang(char *lang);
void RMD_GetPreferredSiLang(char *lang);
void RMD_Set_AcquisitionState(IBSI_RMD_FILE_ACQUISITION_STATE state);
uint32_t RMD_GetMinPrioritySegmentNum(void);
MHSI_INT_DECOMPRESSION_MANAGER_TYPE RMD_GetFileFormat(void);
#endif /* RMD_INTERNAL_H */

