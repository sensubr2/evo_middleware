
#ifndef __ENC_INTERNAL__
#define __ENC_INTERNAL__

#include<sys/stat.h>

#include "svmenc.h"

#define MAX_CLIENT_NAME_LEN                     (32)
#define ENC_CFG_STORAGE_KEY_SIZE                (32)
#define ENC_CONFIG_FILE                         ("enc.cfg")
#define MDM_ENC_CLIENT_NAME                     ("MDM_ENC_CLIENT_NAME")
#define MDM_ENC_SUBFEATURE_CONFIG               ("MDM_ENC_SUBFEATURE_CONFIG")
#define MDM_ENC_MAX_RULES_ENABLED               ("MDM_ENC_MAX_RULES_ENABLED")
#define MDM_ENC_MAX_POSTER_SIZE                 ("MDM_ENC_MAX_POSTER_SIZE")
#define MDM_ENC_POSTER_CLEANUP_TIME_INTERVAL    ("MDM_ENC_POSTER_CLEANUP_TIME_INTERVAL")
#define MDM_ENC_POSTER_CLEANUP_QUOTA_PERCENTAGE    ("MDM_ENC_POSTER_CLEANUP_QUOTA_PERCENTAGE")
#define MDM_ENC_APP_PID                         ("MDM_ENC_APP_PID")
#define MDM_ENC_APP_ID                          ("MDM_ENC_APP_ID")
#define MDM_ENC_APP_TYPE                        ("MDM_ENC_APP_TYPE")
#define MDM_ENC_STORAGE_CONFIG                  ("MDM_ENC_STORAGE_CONFIG")
#define NUMBER_OF_ENC_SCHEDULE_STORAGE_INFO     ("NUMBER_OF_SCHEDULE_STORAGE_INFO")
#define ENC_MAX_NO_OF_DIRECTORIES               ("ENC_MAX_NO_OF_DIRECTORIES")
#define ENC_STORAGE_FILE_SYSTEM                 ("ENC_STORAGE_FILE_SYSTEM")
#define ENC_STORAGE_SIZE_VALIDATION             ("ENC_STORAGE_SIZE_VALIDATION")
#define ENC_STORAGE_SIZE                        ("ENC_STORAGE_SIZE")
#define ENC_STORAGE_PATH                        ("ENC_STORAGE_PATH")
#define ENC_STORAGE_TYPE_HDD                    ("hdd")
#define TNL_DELETE_CACHE_ENABLED                ("TNL_DELETE_CACHE_ENABLED")

#define MAX_ENC_SESSIONS                        (7)
#define MAX_PARAM_BUFFER_LENGTH                 (32)
/*! @brief Maximum number of storage configuration supported */
#define ENC_MAX_NUM_SCHEDULE_STORAGE_CONFIG     (3)
#define ENC_MAX_FILE_PATH_LENGTH                (256)
#define KILOBYTE                                (1024)
#define TEMP_BUFFER_SIZE                        (102400)

#define ENC_CHMOD_PERMISSIONS   ((mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |(uint32_t)S_IROTH | (uint32_t)S_IXOTH ))


#define MDM_TNL_COMMON_DIRECTORY_NAME               ("MDMTNL")
#define MDM_TNL_SAM_CLIENT_ID                       7
#define MDM_TNL_MAX_DIRECTORY_PATH_LENGTH           (30)

/*This is the macro which defines the maximum number of posters that will be downloaded
  by ENC.This is overridden by defining this macro as project config. If it is not defined
  as project config, this will be considered as 20 by default*/
#ifndef ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD
#define ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD      (20u)
#endif


typedef enum _MDM_ENC_STATUS_
{
    MDM_ENC_STATUS_START,
    MDM_ENC_STATUS_OK,
    MDM_ENC_STATUS_NOT_OK,
    MDM_ENC_STATUS_INVALID_PARAMETERS,
    MDM_ENC_STATUS_ERROR,
    MDM_ENC_STATUS_INIT_FAILED,
    MDM_ENC_STATUS_END
} MDM_ENC_STATUS;

typedef enum _MDM_ENC_STATE_
{
    MDM_ENC_STATE_NONE = 0,
    MDM_ENC_STATE_NOT_INITIALISED = 1,
    MDM_ENC_STATE_INITIALISED = 2,
    MDM_ENC_STATE_CLIENT_CREATED = 3,
    MDM_ENC_STATE_SESSION_CREATED = 4,
    MDM_ENC_STATE_SESSION_SUSPEND_IN_PROGRESS = 5,
    MDM_ENC_STATE_SESSION_SUSPENDED = 6,
    MDM_ENC_STATE_SESSION_RESUME_IN_PROGRESS = 7,
    MDM_ENC_STATE_AC_ACQUIRED = 8,
    MDM_ENC_STATE_SESSION_RUNNING = 9,
    MDM_ENC_STATE_OPEN_MODULE_REQUESTED = 10,
    MDM_ENC_STATE_END
} MDM_ENC_STATE;

typedef enum _MDM_ENC_STORAGE_TYPE_
{
    MDM_ENC_STORAGE_TYPE_START,
    MDM_ENC_STORAGE_TYPE_RAM,
    MDM_ENC_STORAGE_TYPE_HDD,
    MDM_ENC_STORAGE_TYPE_FLASH,

    MDM_ENC_STORAGE_TYPE_END
} MDM_ENC_STORAGE_TYPE;

typedef enum _MDM_ENC_ASSET_TYPE_
{
    MDM_ENC_ASSET_TYPE_NONE,
    MDM_ENC_ASSET_TYPE_EVENT_POSTER,
    MDM_ENC_ASSET_TYPE_SERVICE_POSTER,

    MDM_ENC_ASSET_TYPE_END
} MDM_ENC_ASSET_TYPE;

typedef enum _MDM_ENC_STORAGE_STATUS_
{
    MDM_ENC_STORAGE_STATUS_START,
    MDM_ENC_STORAGE_STATUS_DOWNLOADED,
    MDM_ENC_STORAGE_STATUS_TO_BE_DELETED,

    MDM_ENC_STORAGE_STATUS_END
} MDM_ENC_STORAGE_STATUS;

typedef struct _ENC_INDIVIDUAL_RULE_CFG_
{
    uint32_t    app_pid;
    uint32_t    app_id;
    uint32_t    asset_type;
    uint32_t    max_open_files;
} ENC_RULE_CFG;

typedef struct _ENC_SESSION_INFO_
{
    ENC_RULE_CFG             cfg_info;
    MHC_API_HANDLE          session_handle;
    MDM_ENC_STATE           state;
    bool                    is_resume_req;
} ENC_SESSION_INFO;

typedef struct _ENC_STORAGE_DETAILED_INFO_
{
    uint32_t file_system;       /* This says the storage file system */
    uint32_t size;                                  /* Size In KB */
    uint8_t  path[ENC_MAX_FILE_PATH_LENGTH];       /* The storage path */
    bool     validate_size; /* Enables removing all contents in path, if configured memory size is reached */
    BOOLEAN  path_created;   /* Above storage path is created or not */
}ENC_STORAGE_DETAILED_INFO;

typedef struct _ENC_STORAGE_INFO_
{
    uint32_t max_num_of_directories;
    uint32_t num_info;
    ENC_STORAGE_DETAILED_INFO info[ENC_MAX_NUM_SCHEDULE_STORAGE_CONFIG];
} ENC_STORAGE_INFO;

typedef struct _ENC_TOC_RECORD_DATA_
{
    uint32_t    rowid;
    char * media_url;
    uint16_t    media_url_length;
    char  storage_path[ENC_MAX_FILE_PATH_LENGTH];
    uint16_t    storage_path_length;
    uint32_t    asset_size; /* in bytes */
    MDM_ENC_STORAGE_TYPE storage_type;
    uint32_t    hash_key;
    uint32_t    download_time;
    MDM_ENC_ASSET_TYPE asset_type;
    MDM_ENC_STORAGE_STATUS    status;
    uint32_t    pid;
} ENC_TOC_RECORD_DATA;

/* Function Declarations */
void HandleClientEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload);
void HandleSessionEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload);
void HandleModuleEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload);
void HandleSectionEvents(MHC_API_HANDLE handle, MHC_API_EVENT event, MHC_API_TAG payload);
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
void MDM_ENC_Handle_Set_Poster_Acq_Info(ENC_PL_POSTER_INFO *poster_info_pl);
void MDM_ENC_Handle_Delete_Poster(ENC_PL_POSTER_INFO *del_poster_pl);
#endif
MDM_ENC_STATUS MDM_ENC_Storage_Init(void);
MDM_ENC_STATUS MDM_ENC_Handle_Section_Acquired(MHC_API_HANDLE session_handle, MHC_API_TAG section_data);
MDM_ENC_STATUS  ENC_RetrieveStorageConfigDetails(ENC_STORAGE_INFO * storage_info);
void  ENC_EnableStoragePathCreation(USHORT info_indx);
uint32_t ENC_GetMaxPosterSize(void);
bool ENC_IsFileExist(char* module_name, uint16_t module_name_length, uint32_t asset_type, DBENGINE_API_DbContext *db_handle, DBENGINE_API_Stmt*  pStmt);

MDM_ENC_STATUS ENC_InsertRecordInTOC(ENC_TOC_RECORD_DATA *enc_toc_record);
MDM_ENC_STATUS ENC_GetRecordFromTOC(ENC_TOC_RECORD_DATA *enc_toc_record, DBENGINE_API_DbContext *db_handle, DBENGINE_API_Stmt*  pStmt);
MDM_ENC_STATUS ENC_TOC_Select_Record_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result);
MDM_ENC_STATUS ENC_TOC_Last_Record_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result);
/* Functions related to enc_housekeeping.c */
MDM_ENC_STATUS ENC_HousekeepingInit(void);
void ENC_Initiate_HouseKeeping(void);
MDM_ENC_STATUS ENC_HousekeepingHandler(void* payload,
                                       uint32_t  payload_length);
MDM_ENC_STATUS ENC_ReleaseDiskAccessHandler(void* payload,
                                       uint32_t  payload_length);
void MDM_ENC_HDD_Init(void);
void ENC_ResumeSession(uint8_t session_index);
MHC_API_STATUS MDM_ENC_GetIndxFromSessionHandle (MHC_API_HANDLE session_handle, uint8_t *session_index);

void MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE mdm_storage_state);
void MDM_ENC_Get_Storage_State(MDM_STORAGE_STATE *mdm_storage_state);
MDM_ENC_STATUS MDM_ENC_Store_TOC_DB_Shutdown(void);

MDM_ENC_STATUS ENC_TOC_DeletePosters(MDM_ENC_STORAGE_STATUS storage_status, MDM_ENC_ASSET_TYPE asset_type);
MDM_ENC_STATUS ENC_TOC_DeleteRowsInIndexDB(MDM_ENC_STORAGE_STATUS storage_status, MDM_ENC_ASSET_TYPE asset_type);

//#define DEBUG_STAT_POSTER_COLLECT

#ifdef DEBUG_STAT_POSTER_COLLECT
#define DBG_UPDATE_SECT_POST_FAILURE_COUNT()   ENC_POSTER_STAT_UpdatePostFailureCount();
#define DBG_UPDATE_SECT_RECEIVED_COUNT()       ENC_POSTER_STAT_SectionAcquired();
#define DBG_UPDATE_SECT_CONSUMED_COUNT()       ENC_POSTER_STAT_SectionConsumed();
#define DBG_UPDATE_NEW_POSTER_RECEIVED_COUNT() ENC_POSTER_STAT_NewPosterReceived();
#define DBG_UPDATE_DUP_POSTER_RECEIVED_COUNT() ENC_POSTER_STAT_ExistingPosterReceived();
#else
#define DBG_UPDATE_SECT_POST_FAILURE_COUNT()
#define DBG_UPDATE_SECT_RECEIVED_COUNT()
#define DBG_UPDATE_SECT_CONSUMED_COUNT()
#define DBG_UPDATE_NEW_POSTER_RECEIVED_COUNT()
#define DBG_UPDATE_DUP_POSTER_RECEIVED_COUNT()
#endif

#endif

