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
*  Project Name        :ENC
*  Task/Module Name    :Core
*  File Name           :enc_store.c
*
*  Description         :This file will handle all the internal functions of data storage to RAM / Disk
*
******************************************************************************/

#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "type.h"
#include <nds/xstd.h>

#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include <errno.h>
#include <string.h>

/* API includes */
#include "apitype.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "xtvtypes.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "apiofs.h"
#include "x37_common.h"
#include "sam.h"
#include "diag_log.h"

#include "apimdm.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_storage.h"
#include "mdm_api_common.h"
#include "enc_internal.h"
#include "enc_service_logo_toc.h"
#include "enc_task.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_utils.h"
#include "mdm_log.h"
#include "enc_toc_sqlite.h"

#ifdef DEBUG_BUILD
#undef MDM_LOG_ERROR
#define MDM_LOG_ERROR(params)   printf params; printf("\n");
#undef MDM_LOG_FATAL
#define MDM_LOG_FATAL(params)   printf params; printf("\n");
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(params)   printf params; printf("\n");
#endif

#ifdef DEBUG_STAT_POSTER_COLLECT
#define MDM_LOG_POSTER_STAT(params)   printf params;
#else
#define MDM_LOG_POSTER_STAT(params)
#endif /* DEBUG_STAT_POSTER_COLLECT */

#define     INVALID_MHC_SECTION_NUMBER      (65536)
#define     INVALID_MHC_MODULE_NUMBER       (65536)
#define     INVALID_MHC_PID                 (0)
#define     INVALID_SLOT_INDEX              (0xFF)
#define     ENC_DIRECTORY_PERMISSIONS       (0x0FFFU)

#define     OFFSET_OF_DATA_FROM_SECTION_NUM_IN_BYTES            (6)
#define     SIZE_OF_SYNTAX_IN_BYTES                             (1)     /* Will be added -once the headend is ready */
#define     SIZE_OF_MODULE_NAME_LENGTH_IN_BYTES                 (1)
#define     SIZE_OF_MODULE_IN_BYTES                             (4)
#define     SIZE_OF_MODULE_AND_LENGTH_IN_BYTES                  (SIZE_OF_MODULE_IN_BYTES + SIZE_OF_MODULE_NAME_LENGTH_IN_BYTES)  /* Syntax also will be added -once the headend is ready */
#define     SIZE_OF_MHC_SECTION_HEADER_IN_BYTES                 (16)

#define     BYTE_OFFSET         (256)
#define     SHORT_OFFSET        (65536)
#define     LONG_OFFSET         (16777216)

#define     ENC_TMPFS_SCHEMA     "linuxfs:"

typedef struct _ENC_STORE_SLOT_
{
    char moduleName[ENC_MAX_FILE_PATH_LENGTH];
    char cache_file_path[ENC_MAX_FILE_PATH_LENGTH];
    char existing_file_name[ENC_SERVICE_LOGO_TOC_MAX_URL_LEN];
    FILE *fp_cache;
    uint32_t buffer_offset;
    uint32_t currModuleId;
    uint32_t currSectionNumber;
    uint32_t  pid;
    uint32_t  asset_type;
    BOOLEAN in_use;
#ifdef DEBUG_STAT_POSTER_COLLECT
    uint32_t sec_count;
#endif /* DEBUG_STAT_POSTER_COLLECT */
}ENC_STORE_SLOT;

typedef struct _ENC_POSTER_INFO_
{
    API_MDM_POSTER_INFO poster_acq_info;    /*This field is given by client via MDM*/
    char* module_name;                      /*This field is populated by ENC after poster is acquired*/
    uint16_t module_name_length;            /*This field is populated by ENC after poster is acquired*/
    uint16_t download_request_count;        /* This field represents the no: of requests made by clients to the same poster */
}ENC_POSTER_INFO;

extern ENC_SESSION_INFO f_enc_session_info[MAX_ENC_SESSIONS];
static ENC_STORE_SLOT f_enc_store_slot[MAX_ENC_SESSIONS];

static DBENGINE_API_DbContext   *f_enc_store_sql_db_context;
static DBENGINE_API_DbContext   *f_enc_store_service_loggo_toc_db_context;
static DBENGINE_API_Stmt        *f_enc_store_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_LAST];
static MDM_STORAGE_STATE        f_enc_storage_state;
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
/* Poster Filtering information set by the clients */
static ENC_POSTER_INFO          f_enc_poster_db[ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD];
#endif

/* ******** static Function Declarations **************/
static void  MDM_ENC_StorageCallbkHandler(
                                    MDM_STORAGE_TYPE storage_type,
                                    MDM_STORAGE_STATE storage_state,
                                    MDM_STORAGE_EVENT storage_event);
#ifdef ENABLE_ENC_XTVFS_SUPPORT
static MDM_ENC_STATUS MDM_ENC_HandleMigrationOfTOC(BYTE* new_dir_path);
static MDM_ENC_STATUS MDM_ENC_CreateNewXTVFSDirectory(BYTE* new_dir_path, ULONG num_sub_directories);
#endif
static MDM_ENC_STATUS MDM_ENC_CreateNewDirectory(const char* new_dir_path);

static void ResetDataCollection(UBYTE slot_indx);
static void NotifyToStoreInTarget(UBYTE slot_indx);
static void FindEncSessionInfoFromHandle(MHC_API_HANDLE session_handle, uint32_t *pid, uint32_t *asset_type);
static void FindEncStoreSlot(uint32_t pid, uint32_t asset_type, UBYTE *slot_indx);
static MDM_ENC_STATUS ENC_OpenTOCView(void);
static MDM_ENC_STATUS ENC_OpenServiceLogoTOCView(void);

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
static MDM_ENC_STATUS ENC_DeleteFileFromTOC(char* module_name, uint16_t module_name_length, uint32_t asset_type);
static bool ENC_IsSamePosterLocator(API_MDM_POSTER_INFO *info1, API_MDM_POSTER_INFO *info2);
static bool ENC_IsMatchingModuleInfo(API_MDM_POSTER_INFO *curr_info, API_MDM_POSTER_INFO *stored_info);
static bool ENC_IsPosterInFilterList(ENC_POSTER_INFO *poster_info);
static void ENC_ConstructStoragePathFromMediaUrl(char * media_url, char *storage_path);
static BOOLEAN IsFileExistsInStoragePath(uint8_t *src_file_name);
#endif

/* ******** END Function Declarations **************/

MDM_ENC_STATUS MDM_ENC_Storage_Init()
{
    STATUS status = NOT_OK;
    MDM_ENC_STATUS enc_status = MDM_ENC_STATUS_OK;
    ENC_STORAGE_INFO storage_info;
    STORAGE_PARTITIONS_INFO partition_info;
    FS_MOUNT_OPTIONS_INFO mount_data;
    UBYTE poster_path[ENC_MAX_FILE_PATH_LENGTH] = {0};
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;
    USHORT indx = 0;
    USHORT folder_indx = 0;
    uint32_t size = 0;
    BOOLEAN hdd_init_required = FALSE;

    MDM_DECLARE_FUNCTION("MDM_ENC_Storage_Init");
    MDM_LOG_FN_ENTRY();

    memset(&storage_info, 0, sizeof(ENC_STORAGE_INFO));
    enc_status = ENC_RetrieveStorageConfigDetails(&storage_info);

    for(indx= 0U; indx < storage_info.num_info; indx++)
    {                
        /* Initialising all the local variables */
        memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
        memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));
        memset(&poster_path, 0, ENC_MAX_FILE_PATH_LENGTH);
        size = 0;

        switch(storage_info.info[indx].file_system)
        {
            case MDM_ENC_STORAGE_TYPE_RAM:
            {
                partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
                mount_flag = FS_MOUNT_READ_WRITE;             /* Read and write flag for mount */

                /* size should be given in Mega Bytes */
                size = ((storage_info.info[indx].size/KILOBYTE)/KILOBYTE);
                sprintf((char*)mount_data.size, "size=%dm", size);
                mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;    /* As we are setting only size as option, so setting flag to mem size */

                status = APIMountStoragePartition(storage_info.info[indx].path, &partition_info, mount_flag, &mount_data);
                if(OK == status)
                {
                    for(folder_indx = 0; folder_indx < 6; folder_indx++ )
                    {
                        memset(&poster_path, 0, ENC_MAX_FILE_PATH_LENGTH);
                        sprintf((char*)&poster_path, "%s/%d", storage_info.info[indx].path, folder_indx);

                        if (MDM_ENC_STATUS_OK != (enc_status = MDM_ENC_CreateNewDirectory((const char *)&poster_path)))
                        {
                            MDM_LOG_ERROR(("MDM_ENC_CreateNewDirectory is failed with 0x%x",status));
                        }
                    }

                    ENC_EnableStoragePathCreation(indx);
                }
                else
                {
                    MDM_LOG_ERROR(("APIMountStoragePartition is failed with 0x%x",status));
                }

                MDM_LOG_INFO1(("Mount path = [%s] : memory size = [%dm]", storage_info.info[indx].path, size));
            }
            break;

            case MDM_ENC_STORAGE_TYPE_HDD:
            {
                hdd_init_required = TRUE;
                if(MDM_INT_STATUS_OK !=  MDM_SE_Initialize(MDM_STORAGE_TYPE_HDD))
                {
                    MDM_LOG_ERROR(("MDM_SE_Initialize fails"));
                }
                else if(MDM_INT_STATUS_OK != MDM_SE_Register(MDM_STORAGE_TYPE_HDD, MDM_ENC_StorageCallbkHandler))
                {
                    MDM_LOG_ERROR(("MDM_SE_Register fails"));
                }
            }
            break;

            case MDM_ENC_STORAGE_TYPE_FLASH:
            {
                if (MDM_ENC_STATUS_OK == (enc_status = MDM_ENC_CreateNewDirectory((const char *)storage_info.info[indx].path)))
                {
                    ENC_EnableStoragePathCreation(indx);
                }
                else
                {
                   MDM_LOG_ERROR(("MDM_ENC_CreateNewDirectory is failed with 0x%x for path:%s",enc_status,storage_info.info[indx].path));
                }
            }
            break;

            default:
            break;

        }
    }
    /* Only for HDD storage path PVR notification is required to create TOC  */
    if(!hdd_init_required)
    {
        MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE_ON);

        enc_status = ENC_HandleCreateTOC();
        if(MDM_ENC_STATUS_OK != enc_status)
        {
            MDM_LOG_FATAL(("ENC_HandleCreateTOC failed return status 0x%x",
                 enc_status));
        }
    }

    MDM_LOG_FN_EXIT(enc_status);

    return (enc_status);
}

/* Callback function registered with MDM to get HDD state notification */
static void  MDM_ENC_StorageCallbkHandler(
                                    MDM_STORAGE_TYPE storage_type,
                                    MDM_STORAGE_STATE storage_state,
                                    MDM_STORAGE_EVENT storage_event)
{

    uint32_t                msg_event;
    MDM_PL_STORAGE_STATUS   pl_storage;

    MDM_DECLARE_FUNCTION("MDM_ENC_StorageCallbkHandler");
    MDM_LOG_FN_ENTRY();

    if(storage_type == MDM_STORAGE_TYPE_HDD)
    {
        switch (storage_state)
        {
            case MDM_STORAGE_STATE_PVR: /* hdd is connected */
            {
                msg_event   = MDM_INT_EV_ENC_HDD_INIT;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_ENC);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);
                MDM_PostEventToMDM(msg_event, NULL, 0);
            }
            break;

            case MDM_STORAGE_STATE_ABOUT_TO_TURN_OFF: /* HDD is about to turn off */
            case MDM_STORAGE_STATE_DISCONNECT: /* hdd is removed */
            case MDM_STORAGE_STATE_SUSPEND:
            case MDM_STORAGE_STATE_OFF:
            {
                msg_event   = MDM_INT_EV_STORAGE_STATUS;

                pl_storage.storage_status   = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
                pl_storage.sub_storage_state = storage_state;
                pl_storage.storage_type = MDM_STORAGE_TYPE_HDD;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_ENC);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);
                MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(MDM_PL_STORAGE_STATUS));
            }
            break;
            case MDM_STORAGE_STATE_ON:
            {
                msg_event = MDM_INT_EV_STORAGE_STATUS;

                pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_ACTIVE;
                pl_storage.sub_storage_state = MDM_STORAGE_STATE_UNDEF;
                pl_storage.storage_type = MDM_STORAGE_TYPE_HDD;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_ENC);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);
                MDM_PostEventToMDM(msg_event, &pl_storage,sizeof(MDM_PL_STORAGE_STATUS));
            }
            break;
            default:
            {
                MDM_LOG_ERROR(("Unknown storage state event is received"));
            }
            break;
        }
    }
}

void MDM_ENC_HDD_Init(void)
{
    MDM_ENC_STATUS enc_status = MDM_ENC_STATUS_NOT_OK;
    ENC_STORAGE_INFO storage_info;
    USHORT indx = 0;

    MDM_DECLARE_FUNCTION("MDM_ENC_HDD_Init");
    MDM_LOG_FN_ENTRY();

    enc_status = ENC_RetrieveStorageConfigDetails(&storage_info);
    for(indx= 0U; indx < storage_info.num_info; indx++)
    {
        if(storage_info.info[indx].file_system == MDM_ENC_STORAGE_TYPE_HDD) /* HDD */
        {
            MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE_ON);
#ifdef ENABLE_ENC_XTVFS_SUPPORT
            if (MDM_ENC_STATUS_OK != (enc_status = MDM_ENC_CreateNewXTVFSDirectory((BYTE *)(storage_info.info[indx].path), storage_info.max_num_of_directories)))
#else
            if (MDM_ENC_STATUS_OK != (enc_status = MDM_ENC_CreateNewDirectory((const char *)storage_info.info[indx].path)))
#endif
            {
                MDM_LOG_FATAL(("MDM_ENC_CreateNewDirectory is failed with 0x%x for path:%s",enc_status,storage_info.info[indx].path));
            }
            else
            {
                 /* Create ENC_TOC DB if not exists & create ENC_TOC DB view */
                enc_status = ENC_HandleCreateTOC();
                if(MDM_ENC_STATUS_OK != enc_status)
                {
                    MDM_LOG_FATAL(("ENC_HandleCreateTOC failed return status 0x%x",
                         enc_status));
                }
                else
                {
                    ENC_EnableStoragePathCreation(indx);
                }
            }
            break;
        }
    }
}
#ifdef ENABLE_ENC_XTVFS_SUPPORT
/* This function is to handle the migartion of TOC.DB from MDM_SAM_CLIENT_ID_SQL to MDM_SAM_ENC_CLIENT_ID*/
static MDM_ENC_STATUS MDM_ENC_HandleMigrationOfTOC(BYTE* new_dir_path)
{
    MDM_ENC_STATUS  status = MDM_ENC_STATUS_OK;
    SAM_STATUS      sam_status = SAM_ERROR;
    XLONG           hdd_handle = SAM_INVALID_FILE_HANDLE;

    MDM_DECLARE_FUNCTION("MDM_ENC_HandleMigrationOfTOC");
    MDM_LOG_FN_ENTRY();

    sam_status = SAM_Open(MDM_SAM_CLIENT_ID_SQL, (BYTE *)(ENC_TOC_DB_NAME), SAM_MODE_READ, 0, &hdd_handle);
    if(hdd_handle   != SAM_INVALID_FILE_HANDLE)
    {
        sam_status = SAM_RmDir(MDM_SAM_ENC_CLIENT_ID, (BYTE *)new_dir_path);
        if(SAM_OK == sam_status)
        {
            if(SAM_Delete(MDM_SAM_CLIENT_ID_SQL, (BYTE *)(ENC_TOC_DB_NAME) ) != SAM_OK)
            {
                MDM_LOG_FATAL(("Deletion of OLD TOC DB Failed "));
                status = MDM_ENC_STATUS_NOT_OK;
            }
        }
        else
        {
            MDM_LOG_FATAL(("Poster Directory removal failed "));
            status = MDM_ENC_STATUS_NOT_OK;
        }
    }
    return(status);
}

static MDM_ENC_STATUS MDM_ENC_CreateNewXTVFSDirectory(BYTE* new_dir_path, ULONG num_sub_directories)
{
    MDM_ENC_STATUS  status = MDM_ENC_STATUS_OK;
    SAM_STATUS      sam_status = SAM_ERROR;
    BYTE            sub_dir_path[ENC_MAX_FILE_PATH_LENGTH];
    USHORT          loop = 0 ;

    MDM_DECLARE_FUNCTION("MDM_ENC_CreateNewXTVFSDirectory");
    MDM_LOG_FN_ENTRY();

    /* Below code is to make sure that DB and Posters got deleted id DB is present in SAM client 10. 
     * The reason to migarte is DB corruption */
    status = MDM_ENC_HandleMigrationOfTOC(new_dir_path);
    if(status = MDM_ENC_STATUS_OK)
    {
        sam_status = SAM_MkDir(MDM_SAM_ENC_CLIENT_ID, (BYTE *)new_dir_path);
        if((SAM_OK == sam_status) || (SAM_ALREADY_EXIST == sam_status))
        {
            for(loop = 0; loop < num_sub_directories; ++loop)
            {
                memset(sub_dir_path, 0x0, ENC_MAX_FILE_PATH_LENGTH);
                sprintf((char *)sub_dir_path,"%s\\%d", new_dir_path, loop);

                sam_status = SAM_MkDir(MDM_SAM_ENC_CLIENT_ID, sub_dir_path);
                if((SAM_OK != sam_status) && (SAM_ALREADY_EXIST != sam_status))
                {
                    status = MDM_ENC_STATUS_NOT_OK;
                    MDM_LOG_FATAL(("Failed to create SUB directory, loop %d, status 0x%X", loop, sam_status));
                    break;
                }
            }
        }
        else
        {
            MDM_LOG_FATAL(("Failed to create directory, status 0x%X", sam_status));
            status = MDM_ENC_STATUS_NOT_OK;
        }
    }
    return(status);
}
#endif
static MDM_ENC_STATUS MDM_ENC_CreateNewDirectory(const char* new_dir_path)
{
    MDM_ENC_STATUS status = MDM_ENC_STATUS_NOT_OK;
    int fd = -1;

    MDM_DECLARE_FUNCTION("MDM_ENC_CreateNewDirectory");
    MDM_LOG_FN_ENTRY();

    if(-1 == mkdir(new_dir_path, ENC_DIRECTORY_PERMISSIONS) &&  errno != EEXIST)
    {
        MDM_LOG_ERROR(("mkdir FAILED for %s (%s)", new_dir_path, strerror(errno)));
    }
    else
    {
        fd = open(new_dir_path, O_RDONLY);
        if (-1 == fd)
        {
            MDM_LOG_ERROR(("open FAILED for %s (%s)", new_dir_path, strerror(errno)));

        }
        else if(-1 == fchmod(fd, ENC_CHMOD_PERMISSIONS))
        {
            MDM_LOG_ERROR(("fchmod FAILED for %s (%s)", new_dir_path, strerror(errno)));
            /* Bypassing the error status here as writing to the disk has to take care of it*/
            status = MDM_ENC_STATUS_OK;
        }
        else
        {
            status = MDM_ENC_STATUS_OK;
        }

        if(-1 != fd)
        {
            (void)close(fd);
        }
    }
    return(status);
}
static void FindEncSessionInfoFromHandle(MHC_API_HANDLE session_handle, uint32_t *pid, uint32_t *asset_type)
{
   UBYTE indx;

    *pid = INVALID_MHC_PID;

    for(indx = 0; indx < MAX_ENC_SESSIONS; indx++)
    {
        if(f_enc_session_info[indx].session_handle == session_handle)
        {
            *pid = f_enc_session_info[indx].cfg_info.app_pid;
            *asset_type = f_enc_session_info[indx].cfg_info.asset_type;
        }
    }
}

static void FindEncStoreSlot(uint32_t pid, uint32_t asset_type, UBYTE *slot_indx)
{
   UBYTE indx;

    *slot_indx = INVALID_SLOT_INDEX;

    for(indx=0; indx < MAX_ENC_SESSIONS; indx++)
    {
        if(f_enc_store_slot[indx].pid == pid)
        {
           *slot_indx = indx;
#ifdef DEBUG_STAT_POSTER_COLLECT
           f_enc_store_slot[indx].sec_count++;
#endif /* DEBUG_STAT_POSTER_COLLECT */
            break;
        }
    }

   /* This for_loop executes only once for first_time allotment */
    if(*slot_indx == INVALID_SLOT_INDEX)
    {
        for(indx=0; indx < MAX_ENC_SESSIONS; indx++)
        {
            if(f_enc_store_slot[indx].in_use == FALSE)
            {
                f_enc_store_slot[indx].in_use = TRUE;
                f_enc_store_slot[indx].pid = pid;
                f_enc_store_slot[indx].asset_type = asset_type;
                f_enc_store_slot[indx].currModuleId = INVALID_MHC_MODULE_NUMBER;
                f_enc_store_slot[indx].currSectionNumber = INVALID_MHC_SECTION_NUMBER;
#ifdef DEBUG_STAT_POSTER_COLLECT
                f_enc_store_slot[indx].sec_count++;
#endif /* DEBUG_STAT_POSTER_COLLECT */
                *slot_indx = indx;
                break;
            }
        }
    }
}

MDM_ENC_STATUS MDM_ENC_Store_TOC_DB_Shutdown()
{
    USHORT indx = 0;
    MDM_ENC_STATUS enc_status = MDM_ENC_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_ENC_Store_TOC_DB_Shutdown");
    MDM_LOG_FN_ENTRY();

    if(f_enc_store_sql_db_context)
    {
        if(MDM_ENC_STATUS_OK != (enc_status = ENC_TOC_FinaliseEventStmt(f_enc_store_sql_db_context,f_enc_store_prep_stmt_handle_list,ENC_TOC_QUERY_TYPE_LAST)))
        {
            MDM_LOG_ERROR(("ENC_TOC_FinaliseEventStmt() fails with enc_status = %d",enc_status));
        }
        else if(MDM_ENC_STATUS_OK != (enc_status = ENC_TOC_CloseDB(f_enc_store_sql_db_context)))
        {
            MDM_LOG_ERROR(("ENC_TOC_CloseDB() fails with enc_status = %d",enc_status));
        }
        else
        {
            f_enc_store_sql_db_context = NULL;
            for(indx = 0;indx < ENC_TOC_QUERY_TYPE_LAST;indx++)
            {
                f_enc_store_prep_stmt_handle_list[indx] = NULL;
            }
        }
    }
    else
    {
        enc_status = MDM_ENC_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(enc_status);
    return enc_status;
}

void MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE mdm_storage_state)
{
    MDM_DECLARE_FUNCTION("MDM_ENC_Set_Storage_State");
    MDM_LOG_FN_ENTRY();
    MDM_LOG_INFO1(("\nChanging storage state from %d to %d ",f_enc_storage_state,mdm_storage_state));
    f_enc_storage_state = mdm_storage_state;
    MDM_LOG_FN_EXIT(MDM_ENC_STATUS_OK);
}

void MDM_ENC_Get_Storage_State(MDM_STORAGE_STATE *mdm_storage_state)
{
    MDM_DECLARE_FUNCTION("MDM_ENC_Get_Storage_State");
    MDM_LOG_FN_ENTRY();
    *mdm_storage_state = f_enc_storage_state;
    MDM_LOG_FN_EXIT(MDM_ENC_STATUS_OK);
}

MDM_ENC_STATUS MDM_ENC_Handle_Section_Acquired(MHC_API_HANDLE session_handle, MHC_API_TAG section_data)
{
    
    /*
    * 1. Parse section
    * 2. Store section
    * 3. Free section buffer
    */
    ENC_STORAGE_INFO storage_info;
    MDM_ENC_STATUS ret_status = MDM_ENC_STATUS_OK;
    USHORT      section_length = 0;
    uint32_t section_num =0xFFFFFFFF;
    uint32_t last_section_num =0xFFFFFFFF;
    uint32_t section_num_ext = 0xFFFFFFFF;
    uint32_t module_id = 0;
    ULONG module_size = 0;
    ULONG max_module_size = 0;
    uint32_t pid;
    uint32_t asset_type = 0;
    USHORT indx =0;
    UBYTE *                 mhc_section_data;
    USHORT media_url_len = 0;
    UBYTE slot_indx;
    uint32_t *currModuleId;
    uint32_t *currSectionNumber;
    char *media_url;
    char module_name[ENC_MAX_FILE_PATH_LENGTH];
    char *cache_path;
    FILE * fp_cache;
    uint32_t  *buffer_offset = 0;
    char target_path[ENC_MAX_FILE_PATH_LENGTH];
    MDM_STORAGE_STATE mdm_storage_state;
    DBENGINE_API_Stmt*  pStmt = f_enc_store_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY];
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
    ENC_POSTER_INFO curr_poster_info;
#endif

    MDM_DECLARE_FUNCTION("MDM_ENC_Handle_Section_Acquired");
    MDM_LOG_FN_ENTRY();

    DBG_UPDATE_SECT_CONSUMED_COUNT();
    do
    {
        MDM_ENC_Get_Storage_State(&mdm_storage_state);
        if(MDM_STORAGE_STATE_SUSPEND == mdm_storage_state)
        {
            MDM_LOG_INFO1(("Not collecting the posters since HDD is in suspended state\n"));
            ret_status = MDM_ENC_STATUS_OK;
            break;
        }

        memset(&storage_info, 0, sizeof(ENC_STORAGE_INFO));
        ret_status = ENC_RetrieveStorageConfigDetails(&storage_info);
        for(indx= 0U; indx < storage_info.num_info; indx++)
        {
            if(storage_info.info[indx].path_created == false)
            {
                MDM_LOG_ERROR(("\nStorage Path %s not yet created !!",storage_info.info[indx].path));
                ret_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }
        }
        if(ret_status != MDM_ENC_STATUS_OK)
        {
            /* No need to process the section until all storage paths are created */
            break;
        }

        FindEncSessionInfoFromHandle(session_handle, &pid, &asset_type);
        if(pid == INVALID_MHC_PID)
        {
           MDM_LOG_FATAL(("\nSession not found!!"));
           ret_status = MDM_ENC_STATUS_NOT_OK;
           break;
        }

        if(f_enc_store_sql_db_context == NULL)
        {
           MDM_LOG_INFO1(("Open and prepare stmt for TOC"));
           ret_status = ENC_OpenTOCView();
           if(MDM_ENC_STATUS_OK != ret_status)
           {
                MDM_LOG_FATAL((" ENC_OpenTOCView FAILED!!"));
                break;
           }
        }

        if (SERVICELOGO_TOC_IsSupported() &&
            (f_enc_store_service_loggo_toc_db_context == NULL))
        {
            MDM_LOG_INFO1(("Open and prepare stmt for TOC"));
            ret_status = ENC_OpenServiceLogoTOCView();
            if(MDM_ENC_STATUS_OK != ret_status)
            {
                MDM_LOG_FATAL((" ENC_OpenServiceLogoTOCView FAILED!!"));
                break;
            }
        }

        FindEncStoreSlot(pid, asset_type, &slot_indx);

        if(slot_indx == INVALID_SLOT_INDEX)
        {
           MDM_LOG_FATAL(("\nSlot not found!!"));
           ret_status = MDM_ENC_STATUS_NOT_OK;
           break;
        }

        mhc_section_data   = (UBYTE *)(section_data); /* section_handle is the same as section_data as data is already filled in by mw.*/

        /*extract the section length*/
        section_length = ((mhc_section_data[1] & 0x0F) << 8) + mhc_section_data[2];
        section_length = section_length + 3;  /*include the header length*/

        module_id = (USHORT)((mhc_section_data[3] * 256)
                            + mhc_section_data[4]);

        mhc_section_data = mhc_section_data + 6;

        /* Extract Header Details*/
        section_num =  mhc_section_data[0];
        last_section_num = mhc_section_data[1];
        section_num_ext = (USHORT)((mhc_section_data[4] * 256) + mhc_section_data[5]);


        MDM_LOG_INFO1((" m_id:%d sn:%d l_sn:%d pid=%d ", module_id , section_num,last_section_num, pid));

        media_url = f_enc_store_slot[slot_indx].moduleName;
        currSectionNumber =    &f_enc_store_slot[slot_indx].currSectionNumber;
        currModuleId  = &f_enc_store_slot[slot_indx].currModuleId;
        cache_path = f_enc_store_slot[slot_indx].cache_file_path;
        buffer_offset = &f_enc_store_slot[slot_indx].buffer_offset;
        fp_cache = f_enc_store_slot[slot_indx].fp_cache;

        /* Poster modules more than 255 sections are not yet handled */
        if (module_id != 0 && section_num_ext == 0)
        {
            if (0 == section_num)
            {
                if(*currSectionNumber != INVALID_MHC_SECTION_NUMBER)
                {
                    MDM_LOG_ERROR(("Sec-0: Deleting file [%s] as there is section drop prevSection[%d] currSection[%d] last_sectn_num[%d] prevmodule[%d] currmodule[%d] pid[%d] ",
                                cache_path, *currSectionNumber,section_num, last_section_num, *currModuleId, module_id, pid));
                    ResetDataCollection(slot_indx);
                    remove(cache_path); /* Remove the incomplete file as well */
                }

               module_size = (ULONG)((mhc_section_data[7] * LONG_OFFSET)
                               + (mhc_section_data[8] * SHORT_OFFSET)
                               + (mhc_section_data[9] * BYTE_OFFSET)
                               + (mhc_section_data[10]));
               
                memset(media_url, 0, ENC_MAX_FILE_PATH_LENGTH);
                media_url_len = (USHORT)mhc_section_data[11];
                memcpy(media_url, &mhc_section_data[12], media_url_len);

                max_module_size = ENC_GetMaxPosterSize();
                if(module_size > max_module_size)
                {
                    MDM_LOG_ERROR(("\n Poster size CROSSED the limit m_id:%d sn:%d l_sn:%d pid=%d media_url:%s module_size:%d max_module_size:%d ", 
                        module_id , section_num,last_section_num, pid, media_url, module_size, max_module_size));
                    ResetDataCollection(slot_indx);
                    break;
                }

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
                curr_poster_info.poster_acq_info.locator_type = asset_type;
                curr_poster_info.poster_acq_info.type.module_id = module_id;
                curr_poster_info.module_name = media_url;
                curr_poster_info.module_name_length = media_url_len;
                if (!ENC_IsPosterInFilterList(&curr_poster_info))
                {
                    MDM_LOG_INFO1((" No need to download m_id:%d is not in the list.", module_id));
                    ResetDataCollection(slot_indx);
                    break;
                }
#endif

                memset(cache_path, 0, ENC_MAX_FILE_PATH_LENGTH);
                memset(target_path, 0, ENC_MAX_FILE_PATH_LENGTH);

                /* Second condition will be always true for EvoProject/Service Logo Toc disabled */
                if ((!ENC_IsFileExist(media_url, media_url_len, asset_type,f_enc_store_sql_db_context,pStmt)) &&
                    (!SERVICELOGO_TOC_IsMhcLogoExist(media_url, media_url_len,
                        f_enc_store_slot[slot_indx].existing_file_name, f_enc_store_service_loggo_toc_db_context)))
                {
                    memset(module_name, 0 , ENC_MAX_FILE_PATH_LENGTH);
                    ENC_ExtractModuleName(media_url, module_name);
                    sprintf(cache_path,"%s%d/%s", storage_info.info[0].path, slot_indx, module_name);

                    DBG_UPDATE_NEW_POSTER_RECEIVED_COUNT();

                    fp_cache = f_enc_store_slot[slot_indx].fp_cache = fopen(cache_path,"wb");
                    if((fp_cache != NULL) && (-1 != fchmod(fileno(fp_cache), ENC_CHMOD_PERMISSIONS)))
                    {
                        *currModuleId = module_id;
                        *currSectionNumber = 0;

                        fwrite(mhc_section_data + OFFSET_OF_DATA_FROM_SECTION_NUM_IN_BYTES + SIZE_OF_SYNTAX_IN_BYTES + SIZE_OF_MODULE_AND_LENGTH_IN_BYTES + media_url_len, 1, section_length-SIZE_OF_MHC_SECTION_HEADER_IN_BYTES-SIZE_OF_SYNTAX_IN_BYTES-SIZE_OF_MODULE_AND_LENGTH_IN_BYTES-media_url_len, fp_cache);
                        *buffer_offset = *buffer_offset + section_length-SIZE_OF_MHC_SECTION_HEADER_IN_BYTES-SIZE_OF_MODULE_AND_LENGTH_IN_BYTES-media_url_len;

                        if(last_section_num == section_num)
                        {
                            NotifyToStoreInTarget(slot_indx);
                        }
                    }
                    else
                    {
                        MDM_LOG_FATAL(("Write failed for %s err[%s]!!\n", cache_path, strerror(errno)));
                        ResetDataCollection(slot_indx);
                    }
                }
                else
                {
                    DBG_UPDATE_DUP_POSTER_RECEIVED_COUNT();
                    MDM_LOG_INFO1(("File Already exists for media_url=[%s] !!", media_url));
                    ResetDataCollection(slot_indx);
                }
            }
            else if ((*currModuleId == module_id) && (fp_cache != NULL))
            {
                if ((*currSectionNumber) + 1 == section_num)
                {
                    fwrite(mhc_section_data + OFFSET_OF_DATA_FROM_SECTION_NUM_IN_BYTES, 1, section_length-SIZE_OF_MHC_SECTION_HEADER_IN_BYTES, fp_cache);
                    *buffer_offset = (*buffer_offset) + section_length-SIZE_OF_MHC_SECTION_HEADER_IN_BYTES;

                    (*currSectionNumber)++;
                    if(last_section_num == section_num)
                    {
                        NotifyToStoreInTarget(slot_indx);
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("Deleting file [%s] as there is section drop prevSection[%d] currSection[%d] pid[%d]",
                                cache_path, *currSectionNumber,section_num, pid));
                    ResetDataCollection(slot_indx);
                    remove(cache_path);
                }
            }
        }
        else
        {       
            MDM_LOG_ERROR(("Not acceptable poster module!!! module_id:%d section_num_ext:%d ", module_id, section_num_ext));
        }
    }while(0);

    MDM_LOG_INFO1(("\n MDM_ENC_Handle_Section_Acquired End **** \n"));

    /*
      * Free section memory here.
    */
    MHC_API_FreeSectionMemory(section_data);

    return(ret_status);
}

static void ResetDataCollection(UBYTE slot_indx)
{
    if(NULL != f_enc_store_slot[slot_indx].fp_cache)
    {
        fclose(f_enc_store_slot[slot_indx].fp_cache);
        f_enc_store_slot[slot_indx].fp_cache = NULL;
    }
    f_enc_store_slot[slot_indx].currSectionNumber = INVALID_MHC_SECTION_NUMBER;
    f_enc_store_slot[slot_indx].currModuleId = INVALID_MHC_MODULE_NUMBER;
    f_enc_store_slot[slot_indx].buffer_offset = 0;
    memset(f_enc_store_slot[slot_indx].existing_file_name,
           0,
           ENC_SERVICE_LOGO_TOC_MAX_URL_LEN);
}

static void NotifyToStoreInTarget(UBYTE slot_indx)
{
    ENC_PL_EVENT_POSTER_NOTIFY   poster_notify_pl;

    memset(&poster_notify_pl, 0, sizeof(poster_notify_pl));
    memcpy(poster_notify_pl.media_url, f_enc_store_slot[slot_indx].moduleName,
        strlen(f_enc_store_slot[slot_indx].moduleName));
    poster_notify_pl.slot_indx = slot_indx;
    poster_notify_pl.pid = f_enc_store_slot[slot_indx].pid;
    poster_notify_pl.asset_type = f_enc_store_slot[slot_indx].asset_type;
    memcpy(poster_notify_pl.existing_file_name,
        f_enc_store_slot[slot_indx].existing_file_name,
        ENC_SERVICE_LOGO_TOC_MAX_URL_LEN);

    ResetDataCollection(slot_indx);

    (void)ENC_PostEventToEncTask(ENC_EVENT_POSTER_NOTIFY,
        &poster_notify_pl, sizeof(poster_notify_pl));
}

static MDM_ENC_STATUS ENC_OpenTOCView(void)
{
    MDM_ENC_STATUS  return_status = MDM_ENC_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ENC_OpenTOCView");
    MDM_LOG_FN_ENTRY();

    return_status = ENC_TOC_OpenDB(&f_enc_store_sql_db_context, ENC_TOC_DB_NAME);

    if (MDM_ENC_STATUS_OK == return_status)
    {
        return_status = ENC_TOC_PrepEventStmt(f_enc_store_sql_db_context,
            f_enc_store_prep_stmt_handle_list);
    }

    if (MDM_ENC_STATUS_OK != return_status)
    {
        MDM_LOG_FATAL(("ENC_OpenTOCView -> Create TOC Failed"));
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

static MDM_ENC_STATUS ENC_OpenServiceLogoTOCView(void)
{
    MDM_ENC_STATUS  return_status = MDM_ENC_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ENC_OpenServiceLogoTOCView");
    MDM_LOG_FN_ENTRY();

    return_status = ENC_TOC_OpenDB(&f_enc_store_service_loggo_toc_db_context,
                        ENC_SERVICE_LOGO_TOC_DB_NAME);
    if (MDM_ENC_STATUS_OK != return_status)
    {
        MDM_LOG_FATAL(("ENC_OpenServiceLogoTOCView -> Create TOC Failed"));
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
void MDM_ENC_Handle_Set_Poster_Acq_Info(ENC_PL_POSTER_INFO *poster_info_pl)
{
    uint32_t pl_poster_index =0;
    uint32_t db_poster_index =0;
    uint32_t empty_slot_index =0;
    BOOLEAN empty_slot_found = FALSE;
    BOOLEAN same_poster_found = FALSE;

    MDM_DECLARE_FUNCTION("MDM_ENC_Handle_Set_Poster_Acq_Info");
    MDM_LOG_FN_ENTRY();

    /*STEP 1: Construct/Update local db of posters to be collected by ENC*/
    for (pl_poster_index =0; pl_poster_index < poster_info_pl->num_posters; pl_poster_index++)
    {
        MDM_LOG_INFO1(("MDM_ENC_Handle_Set_Poster_Acq_Info : loc_type = %d m_id = %d",
            poster_info_pl->poster_info_array[pl_poster_index].locator_type, poster_info_pl->poster_info_array[pl_poster_index].type.service_ref.service_id));
        empty_slot_found=FALSE;
        same_poster_found = FALSE;
        for (db_poster_index = 0; db_poster_index < ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD; db_poster_index++)
        {
            if ((empty_slot_found == FALSE) && (f_enc_poster_db[db_poster_index].poster_acq_info.locator_type == API_MDM_POSTER_LOC_TYPE_START))
            {
                empty_slot_index = db_poster_index;
                empty_slot_found = TRUE;
            }
            /*If same poster is already in db, ignore this poster*/
            if ((poster_info_pl->poster_info_array[pl_poster_index].locator_type == f_enc_poster_db[db_poster_index].poster_acq_info.locator_type)
                && (ENC_IsSamePosterLocator(&poster_info_pl->poster_info_array[pl_poster_index],&f_enc_poster_db[db_poster_index].poster_acq_info)))
            {
                same_poster_found = TRUE;
                f_enc_poster_db[db_poster_index].download_request_count++;
                MDM_LOG_INFO1(("Same poster already requested: increment the request count <db_poster_index : %d>",db_poster_index));
                break;
            }
        }
        MDM_LOG_INFO1(("MDM_ENC_Handle_Set_Poster_Acq_Info :empty_slot_found = %d same_poster_found = %d", empty_slot_found, same_poster_found));
        /*If poster is not already in db AND empty slot found in db, update it*/
        if((same_poster_found == FALSE) && (empty_slot_found == TRUE))
        {
            memcpy(&f_enc_poster_db[empty_slot_index].poster_acq_info, &poster_info_pl->poster_info_array[pl_poster_index],
                sizeof(API_MDM_POSTER_INFO));
            f_enc_poster_db[empty_slot_index].download_request_count = 1;
        }
    }

    /* STEP 2 : Release cached memory */
    MDM_CTRL_FreeMemory(poster_info_pl->poster_info_array);
    poster_info_pl->poster_info_array = NULL;

#ifdef ENC_POSTER_FILTERING_DEBUG
    ENC_Print_EncPosterDb();
#endif
    /* STEP 3: Inform ENC Core about the filter acquisition update */
    MDM_ENC_StartAcquisition();

    MDM_LOG_FN_EXIT();
    return;
}

void MDM_ENC_Handle_Delete_Poster(ENC_PL_POSTER_INFO *del_poster_pl)
{
    ENC_STORAGE_INFO        storage_info                    =   {0};
    MDM_ENC_STATUS          status                          =   MDM_ENC_STATUS_ERROR;
    BOOLEAN                 match_found                     =   FALSE;
    int                     system_call_status              =   0;
    uint32_t                db_poster_index                 =   0;
    char                    path[ENC_MAX_FILE_PATH_LENGTH]  =   {0};

    MDM_DECLARE_FUNCTION("MDM_ENC_Handle_Delete_Poster");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(del_poster_pl == NULL)
        {
            status = MDM_ENC_STATUS_INVALID_PARAMETERS;
            break;
        }

        MDM_LOG_INFO1(("MDM_ENC_Handle_Delete_Poster, loc_type = %d , m_id = %d",
            del_poster_pl->poster_info_array[0].locator_type, del_poster_pl->poster_info_array[0].type.service_ref.service_id));
        /* FIRST: locate the entry from enc poster db i.e. f_enc_poster_db, */
        for (db_poster_index = 0; db_poster_index < ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD; db_poster_index++)
        {
            if ((f_enc_poster_db[db_poster_index].poster_acq_info.locator_type != API_MDM_POSTER_LOC_TYPE_START) && 
                (ENC_IsSamePosterLocator(&del_poster_pl->poster_info_array[0],&f_enc_poster_db[db_poster_index].poster_acq_info)))
            {
                match_found = TRUE;
                MDM_LOG_INFO1(("same_poster_found decrement the request count"));
                if (f_enc_poster_db[db_poster_index].download_request_count > 0)
                {
                    f_enc_poster_db[db_poster_index].download_request_count--;
                }
                break;
            }
        }

        MDM_LOG_INFO1(("Poster %s found in enc poster db", (match_found == TRUE)?"IS":"IS NOT"));

        if (match_found && (f_enc_poster_db[db_poster_index].download_request_count == 0))
        {

            /* SECOND Case: Poster Not Acquired, so Clear the 'f_enc_poster_db' entry & Exit */
            if (f_enc_poster_db[db_poster_index].module_name_length == 0)
            {
                MDM_LOG_INFO1((" module is not dowloaded yet and added in DB"));
                memset(&f_enc_poster_db[db_poster_index].poster_acq_info, 0, sizeof(API_MDM_POSTER_INFO));
                break;
            }

            /* THIRD: - delete from storage */
            ENC_ConstructStoragePathFromMediaUrl(f_enc_poster_db[db_poster_index].module_name, path);
            system_call_status = remove(path);
            MDM_LOG_INFO1(("remove system call status = %d", system_call_status));

            /* FOURTH: Delete the entry from TOC db and enc poster db */
            status = ENC_DeleteFileFromTOC(f_enc_poster_db[db_poster_index].module_name,
                        f_enc_poster_db[db_poster_index].module_name_length, MDM_ENC_ASSET_TYPE_SERVICE_POSTER);

            /* FIFTH: clear out the entry from db so that it is not acquired here on*/
            MDM_LOG_INFO1(("ENC_DeleteFileFromTOC return status %d",status));
            memset(&f_enc_poster_db[db_poster_index].poster_acq_info,0,sizeof(API_MDM_POSTER_INFO));
            MDM_CTRL_FreeMemory(f_enc_poster_db[db_poster_index].module_name);
            f_enc_poster_db[db_poster_index].module_name = NULL;
            f_enc_poster_db[db_poster_index].module_name_length = 0;
        }
    } while(0);

#ifdef ENC_POSTER_FILTERING_DEBUG
        ENC_Print_EncPosterDb();
#endif

    MDM_LOG_FN_EXIT();
    return;
}

API_MDM_STATUS MDM_ENC_GetPosterStoragePath(API_MDM_POSTER_INFO *poster_info, uint8_t *storage_path)
{
    MDM_ENC_STATUS          enc_status          = MDM_ENC_STATUS_OK;
    API_MDM_STATUS          ret_status          = MDM_STATUS_NOT_OK;
    BOOLEAN                 match_found         = FALSE;
    ENC_TOC_RECORD_DATA     enc_toc_record      = {0};
    uint32_t                db_poster_index     = 0;

    MDM_DECLARE_FUNCTION("MDM_ENC_GetPosterStoragePath");
    MDM_LOG_FN_ENTRY();

    do
    {
        if ((poster_info == NULL) || (storage_path == NULL))
        {
            ret_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        /*FIRST locate the entry from enc poster db i.e. f_enc_poster_db, */
        for (db_poster_index = 0; db_poster_index < ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD; db_poster_index++)
        {
            if ((f_enc_poster_db[db_poster_index].poster_acq_info.locator_type != API_MDM_POSTER_LOC_TYPE_START) && 
                (ENC_IsSamePosterLocator(poster_info, &f_enc_poster_db[db_poster_index].poster_acq_info)))
            {
                match_found = TRUE;
                break;
            }
        }

        MDM_LOG_INFO1(("Poster %s found in enc poster db", (match_found == TRUE) ? "IS":"IS NOT"));

        if (match_found && f_enc_poster_db[db_poster_index].module_name_length != 0)
        {
            /*SECOND - construct storage path */
            ENC_ConstructStoragePathFromMediaUrl(f_enc_poster_db[db_poster_index].module_name, storage_path);

            /*THIRD - File is completly downloaded */
            if (TRUE == IsFileExistsInStoragePath(storage_path + sizeof(ENC_TMPFS_SCHEMA) - 1))
            {
                ret_status = MDM_STATUS_OK;
            }
            else
            {
                MDM_LOG_INFO1(("Poster %s is not completly downloaded", (storage_path + sizeof(ENC_TMPFS_SCHEMA) - 1 )));                
            }
        }

    }while(0);

    if(API_MDM_STATUS_INVALID_PARAMETER != ret_status)
        MDM_LOG_INFO1(("Poster storage path for loc_type %d m_id %d is %s ret_status %d", poster_info->locator_type,
        poster_info->type.service_ref.service_id, storage_path, ret_status));

    MDM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

static BOOLEAN IsFileExistsInStoragePath(uint8_t *src_file_name)
{
    BOOLEAN                 file_downloaded     = FALSE;
    ENC_STORAGE_INFO        storage_info        =   {0};
    int src_fd = -1;

    if (MDM_ENC_STATUS_OK == ENC_RetrieveStorageConfigDetails(&storage_info))
    {
        if (storage_info.info[1].file_system == MDM_ENC_STORAGE_TYPE_RAM)
        {
            src_fd = open((char *)src_file_name, O_RDONLY);
            if (src_fd != -1)
            {
                file_downloaded = TRUE;
                (void)close(src_fd);
            }
        }
    }

    return(file_downloaded);
}

static MDM_ENC_STATUS ENC_DeleteFileFromTOC(char* module_name, uint16_t module_name_length, uint32_t asset_type)
{
    ENC_TOC_BIND        toc_binds[ENC_TOC_SELECT_MAX_BIND_VALUES]   = {{0}};
    SYSTEM_STATUS       sqlite_status                               = DBENGINE_API_STATUS_ERROR;
    MDM_ENC_STATUS      status                                      = MDM_ENC_STATUS_NOT_OK;
    MDM_ENC_STATUS      ret_status                                  = MDM_ENC_STATUS_OK;
    DBENGINE_API_Stmt*  pStmt                                       = f_enc_store_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY];

    MDM_DECLARE_FUNCTION("ENC_DeleteFileFromTOC");
    MDM_LOG_FN_ENTRY();


    toc_binds[0].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[0].value.integer  = MDM_UtilsGetHash(module_name);

    toc_binds[1].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[1].value.integer  = asset_type;

    toc_binds[2].type = ENC_TOC_BIND_TYPE_STRING;
    toc_binds[2].value.string  = module_name;
    toc_binds[2].length  = module_name_length;

    status = ENC_TOC_BindValues(f_enc_store_sql_db_context, pStmt,
                ENC_TOC_SELECT_MAX_BIND_VALUES, toc_binds);

    if (MDM_ENC_STATUS_OK != ret_status)
    {
        MDM_LOG_ERROR(("Bind values Failed"));
        (void)DBENGINE_API_Reset(pStmt);
    }
    else
    {
        sqlite_status = DBENGINE_API_Step(pStmt);
        if ((DBENGINE_API_STATUS_OK == sqlite_status) || (DBENGINE_API_STATUS_DONE == sqlite_status))
        {
            MDM_LOG_INFO1(("Delete Rows success"));
            (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
            ret_status = MDM_ENC_STATUS_OK;
        }
        else
        {
            MDM_LOG_ERROR(("DBENGINE_API_Step failed with 0x%08X [%s]",
                sqlite_status, ENC_TOC_DBErrorMsg(f_enc_store_sql_db_context)));
            (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
            ret_status = MDM_ENC_STATUS_ERROR;
        }
    }

    MDM_LOG_FN_EXIT();
    return ret_status;
}

static bool ENC_IsSamePosterLocator(API_MDM_POSTER_INFO *info1, API_MDM_POSTER_INFO *info2)
{
    bool is_same = false;

    if ( (info1->locator_type == info2->locator_type) &&
            (((info1->locator_type == API_MDM_POSTER_LOC_TYPE_SERVICE_REF) &&
            (info1->type.service_ref.service_id == info2->type.service_ref.service_id) &&
            (info1->type.service_ref.transport_stream_id == info2->type.service_ref.transport_stream_id) &&
            (info1->type.service_ref.original_network_id == info2->type.service_ref.original_network_id)) ||
            ((info1->locator_type == API_MDM_POSTER_LOC_TYPE_MODULE_ID) &&
            (info1->type.module_id == info2->type.module_id))))
    {
        is_same = true;
    }
    else
    {
        is_same = false;
    }

    return is_same;
}

static bool ENC_IsMatchingModuleInfo(API_MDM_POSTER_INFO *curr_info, API_MDM_POSTER_INFO *stored_info)
{
    bool is_same = false;

    if ( (stored_info->locator_type == curr_info->locator_type) &&
         (stored_info->type.module_id == curr_info->type.module_id) )
    {
        is_same = true;
    }
    else
    {
        is_same = false;
    }

    return is_same;
}

/* Functions returns the poster to be collected or not */
static bool ENC_IsPosterInFilterList(ENC_POSTER_INFO *poster_info)
{
    uint8_t db_poster_index;
    bool poster_found = FALSE;

    MDM_LOG_INFO1(("\nCheck for Module ID  %d mod_url %s mod_length %d",
        poster_info->poster_acq_info.type.module_id, poster_info->module_name,poster_info->module_name_length));
    for (db_poster_index = 0; db_poster_index < ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD; db_poster_index++)
    {
#ifdef ENC_POSTER_FILTERING_DEBUG
        if (f_enc_poster_db[db_poster_index].poster_acq_info.locator_type == API_MDM_POSTER_LOC_TYPE_MODULE_ID)
        {
            MDM_LOG_INFO1(("Current iteration Module ID  <%d>",f_enc_poster_db[db_poster_index].poster_acq_info.type.module_id));
        }
        else if (f_enc_poster_db[db_poster_index].poster_acq_info.locator_type == API_MDM_POSTER_LOC_TYPE_SERVICE_REF)
        {
            MDM_LOG_INFO1(("Current iteration  Service Triplets <%d %d %d> ",
                f_enc_poster_db[db_poster_index].poster_acq_info.type.service_ref.service_id,
                f_enc_poster_db[db_poster_index].poster_acq_info.type.service_ref.transport_stream_id,
                f_enc_poster_db[db_poster_index].poster_acq_info.type.service_ref.original_network_id));
        }
#endif
        if ((API_MDM_POSTER_LOC_TYPE_START != f_enc_poster_db[db_poster_index].poster_acq_info.locator_type)
            && (ENC_IsMatchingModuleInfo(&poster_info->poster_acq_info,&f_enc_poster_db[db_poster_index].poster_acq_info)))
        {
            if ( (f_enc_poster_db[db_poster_index].module_name == NULL) ||
                 (f_enc_poster_db[db_poster_index].module_name_length != poster_info->module_name_length) ||
                 (memcmp(f_enc_poster_db[db_poster_index].module_name, poster_info->module_name, poster_info->module_name_length) != 0) )
            {
                MDM_LOG_INFO1(("Poster found matching"));

                if (f_enc_poster_db[db_poster_index].module_name != NULL)
                {
                    MDM_CTRL_FreeMemory(f_enc_poster_db[db_poster_index].module_name);
                    f_enc_poster_db[db_poster_index].module_name = NULL;
                    f_enc_poster_db[db_poster_index].module_name_length = 0;
                }

                if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                           poster_info->module_name_length + 1,
                                           (void **)&f_enc_poster_db[db_poster_index].module_name))
                {
                    MDM_LOG_FATAL(("Failed to store the poster name "));
                }
                else
                {
                    poster_found = TRUE;
                    f_enc_poster_db[db_poster_index].module_name_length = poster_info->module_name_length;
                    memcpy(f_enc_poster_db[db_poster_index].module_name, poster_info->module_name, poster_info->module_name_length);
                    f_enc_poster_db[db_poster_index].module_name[poster_info->module_name_length] = '\0';
                    MDM_LOG_INFO1((" Poster name stored : %s mod_length %d ",
                        f_enc_poster_db[db_poster_index].module_name,f_enc_poster_db[db_poster_index].module_name_length));
                }
            }
            else
            {
                poster_found = TRUE;
                MDM_LOG_INFO1(("Already collected Module ID  <%d> ",
                    f_enc_poster_db[db_poster_index].poster_acq_info.type.module_id));
            }
            break;
        }
    }

    MDM_LOG_INFO1((" poster_found = %d", poster_found));
    return poster_found;
}

static void ENC_ConstructStoragePathFromMediaUrl(char * module_name, char *storage_path)
{
    ENC_STORAGE_INFO        storage_info        =   {0};

    memset(storage_path, 0 , ENC_MAX_FILE_PATH_LENGTH);

    if(MDM_ENC_STATUS_OK == ENC_RetrieveStorageConfigDetails(&storage_info))
    {
        if (module_name[0] == '/')
        {
            /* Skip '/' from Module name */
            snprintf(storage_path, ENC_MAX_FILE_PATH_LENGTH, "%s%s%s",
                ENC_TMPFS_SCHEMA, storage_info.info[1].path, (module_name + 1));
        }
        else
        {
            snprintf(storage_path, ENC_MAX_FILE_PATH_LENGTH, "%s%s%s",
                ENC_TMPFS_SCHEMA, storage_info.info[1].path, module_name);
        }
    }
    MDM_LOG_INFO1(("ENC_ConstructStoragePathFromMediaUrl: Trgt storage_path = [%s]", storage_path));

    return;
}

#ifdef ENC_POSTER_FILTERING_DEBUG

void ENC_Print_EncPosterDb (void)
{
    int i =0;
    printf("\n\n*******************************DB Snapshot**********************************\n");
    for (i = 0; i < ENC_MAX_NUM_OF_POSTERS_TO_DOWNLOAD; i++)
    {
        if(f_enc_poster_db[i].poster_acq_info.locator_type == API_MDM_POSTER_LOC_TYPE_SERVICE_REF)
            printf("INDEX = %d type = %d service_ref = {%d, %d, %d}", i, f_enc_poster_db[i].poster_acq_info.locator_type, 
                f_enc_poster_db[i].poster_acq_info.type.service_ref.service_id, 
                f_enc_poster_db[i].poster_acq_info.type.service_ref.transport_stream_id,
                f_enc_poster_db[i].poster_acq_info.type.service_ref.original_network_id);
        else if (f_enc_poster_db[i].poster_acq_info.locator_type == API_MDM_POSTER_LOC_TYPE_MODULE_ID)
            printf("INDEX = %d type = %d module_id = {%d} ", i, f_enc_poster_db[i].poster_acq_info.locator_type, 
                f_enc_poster_db[i].poster_acq_info.type.module_id);
        if(f_enc_poster_db[i].module_name !=NULL)
        printf("module_name = %s ", f_enc_poster_db[i].module_name);
        else
            printf("module name is NULL ");
        printf("module_length = %d\n", f_enc_poster_db[i].module_name_length);

    }
    printf("*******************************DB Snapshot end**********************************\n");
}

#endif

#endif /*#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT*/


#ifdef DEBUG_STAT_POSTER_COLLECT
static uint32_t acquire_wall_cnt = 0;
static uint32_t post_failure_cnt = 0;
static uint32_t new_files_collected = 0;
static uint32_t existing_files_received = 0;

/* update new poster file received count */
void ENC_POSTER_STAT_NewPosterReceived (void )
{
    new_files_collected++;
}

/* update existing poster file received count */
void ENC_POSTER_STAT_ExistingPosterReceived (void )
{
    existing_files_received++;
}

/* increment the mhc section acquired wall count */
void ENC_POSTER_STAT_SectionAcquired (void )
{
    OSEnterCritical();
    acquire_wall_cnt++;
    OSExitCritical();
}

/* decrement the mhc section acquired wall count */
void ENC_POSTER_STAT_SectionConsumed (void )
{
    OSEnterCritical();
    acquire_wall_cnt--;
    OSExitCritical();
}

/* increment the mdm queue post failure count */
void ENC_POSTER_STAT_UpdatePostFailureCount (void )
{
    post_failure_cnt++;
}

/* show the poster collections statistics */
void MDM_ENC_DumpPosterStat(void)
{
    UBYTE indx;

    MDM_LOG_POSTER_STAT(("+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n"));
    MDM_LOG_POSTER_STAT((" free sec_memory = %u, acquire_wall_cnt = %u, post_failure_cnt = %u\n", GetFreeSectionMemoryStat(), acquire_wall_cnt,post_failure_cnt));
    MDM_LOG_POSTER_STAT((" new_files_collected = %u & existing_files_received = %u\n", new_files_collected, existing_files_received));
    MDM_LOG_POSTER_STAT(("+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n"));
    for(indx=0; indx < MAX_ENC_SESSIONS; indx++)
    {
        if(f_enc_store_slot[indx].in_use == TRUE)
        {
            MDM_LOG_POSTER_STAT(("\t DumpPosterStat : index = %d, sec_count = %d, pid = %d\n", 
                indx,f_enc_store_slot[indx].sec_count,f_enc_store_slot[indx].pid ));
        }
    }
    MDM_LOG_POSTER_STAT(("+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n"));
}
#endif /* DEBUG_STAT_POSTER_COLLECT */

