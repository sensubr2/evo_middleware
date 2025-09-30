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
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : enc_task.c
*  Author              : Satish Ambati
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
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
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <dirent.h>

#include "type.h"
#include "device.h"

#include "xtvtypes.h"
#include "x37_common.h"
#include "xi64api.h"
#include "sam.h"
/* System common headers */
#include "xtv1_037.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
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

#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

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

#include "apimdm.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_log.h"
#include "mdm_utils.h"
#include "mdm_storage.h"
#include "mdm_api_common.h"
#include "enc_internal.h"
#include "enc_toc_sqlite.h"
#include "enc_service_logo_toc.h"
#include "enc_task.h"

#ifdef DEBUG_BUILD
#undef MDM_LOG_ERROR
#define MDM_LOG_ERROR(params)   printf params; printf("\n");
#undef MDM_LOG_FATAL
#define MDM_LOG_FATAL(params)   printf params; printf("\n");
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(params)   printf params; printf("\n");
#endif

#define COMMIT_TIME_INTERVAL 18000 /* 3 minute interval to commit the poster insertions in TOC*/
#define NUM_COLUMNS_READ_FROM_INDEX_DB              (1)

extern STATUS Ofs_ConvertHDDtoOFSErr(LONG hdd_err);

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* ******** Global Variable Declarations **************/
SYSTEMUTIL_CTX_Context   g_enc_sysutil_context; //need to check "exten"

static SYSTEMITC_API_QUEUE      f_enc_ev_queue;
static SYSTEMUTIL_THR_Thread_t  f_enc_thread = SYSTEMUTIL_THR_INITIALIZER;
static uint32_t *               f_enc_stack_addr;
#ifdef ENABLE_ENC_XTVFS_SUPPORT
static uint32_t                 f_enc_current_sub_folder = 0xFFFFFF;
static char                     f_enc_current_file_name[ENC_MAX_FILE_PATH_LENGTH];
#else
/* cache the flash posters size in bytes, to avoid repeated folder size calculation.*/
static uint32_t                 f_enc_flash_posters_size = 0;
#endif

DBENGINE_API_DbContext * f_enc_task_sql_db_context;
DBENGINE_API_Stmt *      f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_LAST];
extern uint32_t g_enc_cleanup_quota_percentage;
extern uint32_t g_delete_tnl_cache_folder_flag;

/* ******** static Function Declarations **************/
static void* ENC_Task(void *pdata);
static void *MDM_ENC_Malloc(uint32_t size);
static MDM_ENC_STATUS MDM_ENC_Free(void *ptr);
static void ENC_PosterStoreHandler(void* payload, uint32_t  payload_length);
/* Temporary Function to create the recursive directories from the given file path */
#ifndef ENABLE_ENC_XTVFS_SUPPORT
static MDM_ENC_STATUS ENC_MakeBaseURLPath(char* enc_path, char* base_path);
static uint32_t ENC_GetFolderSize(char *folder_path);
static MDM_ENC_STATUS ENC_CleanUpOnFlashStorageQuotaReached(void);
static void ENC_UpdateFlashPosterSize(int32_t new_poster_size);
#else
static MDM_ENC_STATUS ENC_GetLastRecordInTOC(ENC_TOC_RECORD_DATA *enc_toc_record);
static MDM_ENC_STATUS ENC_FindXTVFSNewFilePath(void);
static MDM_ENC_STATUS MDM_ENC_ReCreateXTVFSDirectory(BYTE* new_dir_path, ULONG num_sub_directories);
#endif
static MDM_ENC_STATUS ENC_TOC_DB_Shutdown(void);
/* SQL Callback for ENC_INDEX select quires matching the expired rows */
static int ParseTOCExpiredRowClbk(void*          p_arg,
                                  int32_t        argc,
                                  const char**   str_val,
                                  const int32_t* str_len,
                                  const int32_t* int_val,
                                  void*          result);
void DelDirClbkFromSAM(SAM_STATUS status, SAMRmDirPL* payload);

/* ******** END Function Declarations **************/

/******************************************************************************
 *  Function Name : ENC_TaskInit
 *****************************************************************************/
 /*!
 *  \brief          This interface will initialise the ENC task
 *
 *  \return         Returns the status of the request as MDM_ENC_STATUS.
 *                  possible values are
 *                  MDM_ENC_STATUS_OK - Request executed successfully.
 *                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_ENC_STATUS ENC_TaskInit(void)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS   sys_status = MEMMAN_API_STATUS_FAILURE;

    MDM_DECLARE_FUNCTION("ENC_TaskInit");
    MDM_LOG_FN_ENTRY();

    do
    {
        sys_status  = SYSTEMUTIL_CTX_ContextCreate(&g_enc_sysutil_context,
                                                       MDM_ENC_Malloc,
                                                       MDM_ENC_Free,
                                                       NULL,
                                                       NULL);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            ret_status = MDM_ENC_STATUS_NOT_OK;
            MDM_LOG_FATAL(("SYSTEMUTIL_CTX_ContextCreate failed return status 0x%x",
                 ret_status));
            break;
        }

        /* Create ENC Queue */
        ret_status = ENC_CreateQueue();
        if(MDM_ENC_STATUS_OK != ret_status)
        {
            MDM_LOG_FATAL(("ENC_CreateQueue failed return status 0x%x",
                 ret_status));
            break;
        }

        /* Start ENC Task */
        ret_status = ENC_CreateTask();
        if(MDM_ENC_STATUS_OK != ret_status)
        {
            MDM_LOG_FATAL(("ENC_CreateTask failed return status 0x%x",
                 ret_status));
            break;
        }
#ifdef FEATURE_IBSI_RMD
#ifndef DISABLE_ENC_HOUSE_KEEPING_SUPPORT

        /* Create ENC Job for Housekeeping to clean the expired posters */
        ret_status = ENC_HousekeepingInit();
        if(MDM_ENC_STATUS_OK != ret_status)
        {
            MDM_LOG_FATAL(("ENC_HousekeepingInit failed return status 0x%x",
                 ret_status));
            break;
        }
#endif
#endif
    } while(FALSE);

    MDM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}


/*******************************************************************************
 *  Function Name : ENC_CreateQueue
 ******************************************************************************/
 /*!
 *  \brief          This function tries to create ENC Queue
 *
 *  \param[in]      void
 *
 *  \return         Returns the status of the request as MDM_ENC_STATUS.
 *                  Possible values are
 *                  MDM_ENC_STATUS_OK - Request executed successfully.
 *                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MDM_ENC_STATUS ENC_CreateQueue(void)
{
    SYSTEM_STATUS   sys_status = SYSTEMITC_NOT_OK;
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ENC_CreateQueue");
    MDM_LOG_FN_ENTRY();

    sys_status = SYSTEMITC_API_Init();

    if (SYSTEMITC_OK != sys_status )
    {
        MDM_LOG_ERROR(("SYSTEMITC_Init failed satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_CreateEventQueue(&f_enc_ev_queue)))
    {
        MDM_LOG_ERROR(("Queue creation Failed with sys_status = 0x%x", sys_status));
    }
    else
    {
        MDM_LOG_INFO1(("ENC_CreateQueue Success"));
        ret_status = MDM_ENC_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *  Function Name : ENC_CreateTask
 ******************************************************************************/
 /*!
 *  \brief          This function tries to create ENC Task
 *
 *  \param[in]      void
 *
 *  \return         Returns the status of the request as MDM_ENC_STATUS.
 *                  Possible values are
 *                  MDM_ENC_STATUS_OK - Request executed successfully.
 *                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MDM_ENC_STATUS ENC_CreateTask(void)
{
    MDM_INT_STATUS  mdm_ret_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS   sys_status = SYSTEMUTIL_STATUS_FAILED;
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;

    MDM_DECLARE_FUNCTION("ENC_CreateTask");
    MDM_LOG_FN_ENTRY();

    do
    {
        sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                                        &f_enc_thread,
                                        ENC_CONFIG_FILE,
                                        "ENC_TASK");

        if (SYSTEMUTIL_STATUS_OK != sys_status)
        {
            MDM_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed sys_status 0x%x", sys_status));
            ret_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        /* enc stack size from mdm pool */
        mdm_ret_status = MDM_CTRL_AllocateMemory(f_enc_thread.stacksize, (void **)&f_enc_stack_addr);

        if (MDM_INT_STATUS_OK != mdm_ret_status)
         {
             MDM_LOG_FATAL(("MDM allocatememory() for stack size failed return status %d", mdm_ret_status));
             ret_status = MDM_ENC_STATUS_NOT_OK;
             break;
         }
        if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_SetStack(&f_enc_thread,
                                                                           f_enc_thread.stacksize,
                                                                           f_enc_stack_addr)))
        {
            MDM_LOG_ERROR(("Failed to Set stack sys_status 0x%x", sys_status));
            ret_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_Create(&f_enc_thread,
                                                                        "ENC_TASK",
                                                                         ENC_Task,
                                                                         NULL,
                                                                         g_enc_sysutil_context)))
        {
            MDM_LOG_ERROR(("Failed to create task sys_status 0x%x", sys_status));
            ret_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        MDM_LOG_INFO1(("ENC_CreateTask Success"));
    }while(0);

    MDM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : ENC_PostEventToEncTask
 *****************************************************************************/
 /*!
 *  \brief          This function does the job of posting events to ENC task.
 *
 *  \param[in]      event - Message event.
 *  \param[in]      payload - Payload of the event.
 *  \param[in]      payload_size - Size of the payload in bytes.
 *
 *  \return         Returns the status of the request as MDM_ENC_STATUS.
 *                  possible values are
 *                  MDM_ENC_STATUS_OK - Request executed successfully.
 *                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            ENC task was created successfully..
 *
 *****************************************************************************/
MDM_ENC_STATUS ENC_PostEventToEncTask(uint32_t     event,
                                     const void*  payload,
                                     uint32_t     payload_length)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS   sys_status = SYSTEMITC_NOT_OK;

    MDM_DECLARE_FUNCTION(("ENC_PostEventToEncTask"));
    MDM_LOG_FN_ENTRY();

    sys_status = SYSTEMITC_API_PostEvent(&f_enc_ev_queue,
                        event, payload, payload_length);

    if (SYSTEMITC_OK == sys_status)
    {
        MDM_LOG_INFO1(("Posting event event[0X%08x] is success payload_length[%d]",
            event, payload_length));
    }
    else
    {
        MDM_LOG_ERROR(("Posting event Failed with sys_status:%d", sys_status));
        ret_status = MDM_ENC_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*
*  Function Name : ENC_Task
*  Description   : ENC Task.
*
*  Parameters    : void *pdata
*  Changes       :
*  Returns       : None.
*
******************************************************************************/
static void* ENC_Task(void *pdata)
{
    SYSTEM_STATUS   sys_status = SYSTEMITC_NOT_OK;
    uint8_t         event_payload[ENC_MAX_PAYLOAD_SIZE];
    size_t          payload_size;
    uintptr_t       event = 0U;
    uint8_t         task_flag = 1U;

    MDM_DECLARE_FUNCTION(("ENC_Task"));
    MDM_LOG_FN_ENTRY();

    /* To Remove warnings */
    (void) pdata;

#ifdef SHIM_CPU_TASK_AFFINITY_MODEL
    OSThreadSetAffinity(UCOS_AUTO_AFFINITY);
#endif /* SHIM_CPU_TASK_AFFINITY_MODEL */

#ifndef ENABLE_ENC_XTVFS_SUPPORT
    (void)ENC_CleanUpOnFlashStorageQuotaReached();
#endif

    while (task_flag)
    {
        do
        {
            sys_status = SYSTEMITC_API_PendEvent(&f_enc_ev_queue,
                                                 SYSTEMITC_API_PEND_FOREVER);
            if (SYSTEMITC_OK != sys_status)
            {
                MDM_LOG_FATAL(("Pending on Event Failed. sys_status = 0x%X", sys_status ));
                break;
            }

            payload_size = ENC_MAX_PAYLOAD_SIZE;

            sys_status = SYSTEMITC_API_ReadEvent(&f_enc_ev_queue,
                                                 &event,
                                                 &event_payload,
                                                 &payload_size);
            if (SYSTEMITC_OK != sys_status)
            {
                MDM_LOG_FATAL(("SYSTEMITC_API_ReadEvent Failed %d",
                    sys_status));
                break;
            }
            MDM_LOG_INFO1(("sys_status[0X%08x] event[0X%08x] payload_size[%d]",
                sys_status, event, payload_size));

            switch (event)
            {
                case ENC_EVENT_POSTER_NOTIFY:
                    ENC_PosterStoreHandler((void *)event_payload, payload_size);
                break;

#ifdef FEATURE_IBSI_RMD
#ifndef DISABLE_ENC_HOUSE_KEEPING_SUPPORT
                case ENC_EVENT_HOUSEKEEPING_WAKEUP:
                    ENC_HousekeepingHandler((void *)event_payload, payload_size);
                break;
#endif
#endif
                case ENC_EVENT_RELEASE_DISK_ACCESS:
                    ENC_ReleaseDiskAccessHandler((void *)event_payload, payload_size);
                break;
                default:
                    break;
            }

        }while(0);
    }
    return (void*)NULL;
}

/*******************************************************************************
 *  Function Name : ENC_PosterStoreHandler
 ******************************************************************************/
 /*!
 *  \brief          This function handles the poster notification from MDM
 *

 *  \param[in]      payload - ENC_PL_EVENT_POSTER_NOTIFY payload of the event.
 *  \param[in]      payload_length - Size of the payload in bytes.
 *
 *  \return         void
 ******************************************************************************/
#ifdef ENABLE_ENC_XTVFS_SUPPORT
static void ENC_PosterStoreHandler(void* payload,
                                   uint32_t  payload_length)
{
    ENC_TOC_RECORD_DATA         enc_toc_record = {0};
    static ENC_STORAGE_INFO     storage_info; /* Made as static to avoid stack usage */
    ENC_PL_EVENT_POSTER_NOTIFY *poster_payload = (ENC_PL_EVENT_POSTER_NOTIFY *) payload;
    static  char                src_path[ENC_MAX_FILE_PATH_LENGTH] = {0};/* Made as static to avoid stack usage */
    static  char                trgt[ENC_MAX_FILE_PATH_LENGTH] = {0};/* Made as static to avoid stack usage */
    static  char                module_name[ENC_MAX_FILE_PATH_LENGTH] = {0};/* Made as static to avoid stack usage */
    char                        res[ENC_MAX_FILE_PATH_LENGTH]={0};
    char                        res1[ENC_MAX_FILE_PATH_LENGTH]={0};
    XI64                         file_size = {{0,0}};
    XI64                         limit={{0,0}};
    XI64                         limit_percentage ={{0,0}};
    XI64                         quota_size = {{0}};
    XI64                         enc_cleanup_quota_percentage = {{0}};
    XI64                         percentage = {{0}};
    XI64                         used_quota_size = {{0}};
    LONG                        hdd_handle = SAM_INVALID_FILE_HANDLE;
    SAM_STATUS                  hdd_err = SAM_ERROR;
    STATUS                      status = OK;
    MDM_ENC_STATUS      toc_insertion_status = MDM_ENC_STATUS_OK;
    int                         bytes_written = 0;
    int                         total_bytes_written = 0;
    bool                        write_success = false;
    FILE                        *fp = NULL;
    static char                 buffer[KILOBYTE]={0};/* Made as static to avoid stack usage */
    ULONG                       bytes_read=0;
    int                         temp_bytes_read=0;
    ULONG                       temp_size = 0;
    char                        *dot_ext;
    DBENGINE_API_Stmt*  pStmt = f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY];

    MDM_DECLARE_FUNCTION(("ENC_PosterStoreHandler"));
    MDM_LOG_FN_ENTRY();

    if(ENC_IsFileExist( poster_payload->media_url, strlen(poster_payload->media_url), poster_payload->asset_type,
                f_enc_task_sql_db_context, pStmt))
    {
        MDM_LOG_INFO1(("ENC_PosterStoreHandler: Already Stored= [%s]", poster_payload->media_url));
        return;
    }
    memset(&storage_info , 0 , sizeof(ENC_STORAGE_INFO) );
    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

    memset(module_name, 0 , ENC_MAX_FILE_PATH_LENGTH);
    memset(src_path, 0 , ENC_MAX_FILE_PATH_LENGTH);
    memset(trgt, 0 , ENC_MAX_FILE_PATH_LENGTH);

    /* Module Name for storage is extracted from absolute media url by replacing '/' with '_' */
    ENC_ExtractModuleName(poster_payload->media_url, module_name);

    sprintf(src_path,"%s%d/%s", storage_info.info[0].path, poster_payload->slot_indx, module_name);

    /* Target path is now based on absolute path.
     * Need to revisit for evenly distribution of posters in n no: of directories as well as multiple storage support */
    ENC_FindXTVFSNewFilePath();
    sprintf(trgt, "%s\\%d\\%s", storage_info.info[1].path, f_enc_current_sub_folder, f_enc_current_file_name);

    MDM_LOG_INFO1(("ENC_PosterStoreHandler: Trgt path = [%s]", trgt));

    fp = fopen(src_path, "rb");

    hdd_err = SAM_Open(MDM_SAM_ENC_CLIENT_ID, (BYTE *)trgt, SAM_MODE_DFS|SAM_MODE_CREATE|SAM_MODE_RDWR, &file_size, &hdd_handle);
    status =  Ofs_ConvertHDDtoOFSErr(hdd_err);

    if(status == ERR_OFS_SAM_ALREADY_EXIST)
    {
        MDM_LOG_ERROR(("[%s] Already exists. Since TOC entry is missing delete it", trgt));
        SAM_Delete(MDM_SAM_ENC_CLIENT_ID, (BYTE *)trgt);
        hdd_err = SAM_Open(MDM_SAM_ENC_CLIENT_ID, (BYTE *)trgt, SAM_MODE_DFS|SAM_MODE_CREATE|SAM_MODE_RDWR, &file_size, &hdd_handle);
        status =  Ofs_ConvertHDDtoOFSErr(hdd_err);
    }
    if (fp != NULL && status == OK)
    {
        fseek(fp, 0, SEEK_END);
        temp_size = ftell(fp);
        fseek(fp, 0, SEEK_SET);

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
            temp_bytes_read = fread(buffer, 1, bytes_read, fp);
            temp_size -= temp_bytes_read;

            hdd_err =   SAM_Write(MDM_SAM_ENC_CLIENT_ID, (LONG)hdd_handle, (BYTE *)buffer,
                                           (LONG)temp_bytes_read,
                                           (LONG *)&bytes_written);
            status =  Ofs_ConvertHDDtoOFSErr(hdd_err);

            if(OK != status)
            {
                MDM_LOG_ERROR(("Failed to Write Data status:%d \n",status));
                break;
            }
            else
            {
                total_bytes_written += bytes_written;
            }

        }

        if(OK == status)
            write_success = true;

        hdd_err = SAM_Close(MDM_SAM_ENC_CLIENT_ID,hdd_handle);
        status =  Ofs_ConvertHDDtoOFSErr(hdd_err);

        if(OK == status)
        {
            hdd_handle = SAM_INVALID_FILE_HANDLE;
        }
        else
        {
            MDM_LOG_ERROR(("Failed to Close. status:%d ",status));

        }

        fclose(fp);
        fp = NULL;
    }
    else
    {
        MDM_LOG_ERROR(("Poster - File open Failed  "));
    }

    if (write_success)
    {
        /* Insert Record in Enc index table*/
        enc_toc_record.media_url = poster_payload->media_url;
        enc_toc_record.media_url_length = strlen(poster_payload->media_url);
        strncpy(enc_toc_record.storage_path ,trgt, strlen(trgt));
        enc_toc_record.storage_path_length = strlen(trgt);
        enc_toc_record.asset_size = total_bytes_written;
        enc_toc_record.asset_type = poster_payload->asset_type;
        enc_toc_record.status = MDM_ENC_STORAGE_STATUS_DOWNLOADED;
        enc_toc_record.pid = poster_payload->pid;

        /* current local system date/time (time zone and daylight saving offsets applied). */
        SYSTEMTIME_GetLocalTime(&enc_toc_record.download_time);
        toc_insertion_status = ENC_InsertRecordInTOC(&enc_toc_record);

    }


    if(hdd_handle != SAM_INVALID_FILE_HANDLE)
    {
        hdd_err = SAM_Close(MDM_SAM_ENC_CLIENT_ID, hdd_handle);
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

    /*  Make sure files are closed properly even in failure cases also */
    if (fp != NULL)
    {
        fclose(fp);
        fp = NULL;
    }

    /* The file from cache path is to be deleted */
    remove(src_path);

    if( toc_insertion_status == MDM_ENC_STATUS_OK)
    {
         if (write_success)
        {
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

                    if(XI64GE(&used_quota_size, &limit_percentage))
                    {
                        MDM_LOG_INFO1(("quota_size:[%d,%d] used_quota_size:[%d,%d]  limit_percentage:[%d,%d]  ",quota_size.DontUseIt[0], quota_size.DontUseIt[1],
                            used_quota_size.DontUseIt[0],used_quota_size.DontUseIt[1],limit_percentage.DontUseIt[0],limit_percentage.DontUseIt[1]));
#ifdef FEATURE_IBSI_RMD
#ifndef DISABLE_ENC_HOUSE_KEEPING_SUPPORT
                        ENC_Initiate_HouseKeeping();
#endif
#endif
                    }
                }
            }
             else
            {
                MDM_LOG_ERROR(("Failed to get quota. status:%d ",status));
            }
        }
        else
        {
            /* If write keep on fails due to disk malfunctioning need to revisit the hosuekeeping  activity */
            MDM_LOG_ERROR(("Failed to Store Poster \n"));
#ifdef FEATURE_IBSI_RMD
#ifndef DISABLE_ENC_HOUSE_KEEPING_SUPPORT
            ENC_Initiate_HouseKeeping();
#endif
#endif
        }
    }
    else
    {

        MDM_LOG_ERROR(("ENC TOC insertion Failed "));
         if(SAM_Delete(MDM_SAM_ENC_CLIENT_ID, (BYTE *)(trgt) ) != SAM_OK)
        {
            MDM_LOG_FATAL(("Deletion of trgt:%s Failed ",trgt));
                            printf("Deletion of trgt:%s Failed \n",trgt);
        }
        f_enc_current_sub_folder--;
        strncpy(res, f_enc_current_file_name, sizeof(f_enc_current_file_name));
        dot_ext = strchr(res,'.');
        strncpy(res1, res, strlen(res) -strlen(dot_ext));
        memset(f_enc_current_file_name, 0x00, sizeof(f_enc_current_file_name));
        sprintf(f_enc_current_file_name, "%d.wbp", (strtol(res1, NULL,10)-1));

    }
    MDM_LOG_FN_EXIT(0);
    return;
}

#else
static void ENC_PosterStoreHandler(void* payload,
                                   uint32_t  payload_length)
{
    ENC_TOC_RECORD_DATA         enc_toc_record = {0};
    static ENC_STORAGE_INFO     storage_info; /* Made as static to avoid stack usage */
    ENC_PL_EVENT_POSTER_NOTIFY *poster_payload = (ENC_PL_EVENT_POSTER_NOTIFY *) payload;
    struct stat                 Stat = {0};
    static  char                src_path[ENC_MAX_FILE_PATH_LENGTH] = {0};/* Made as static to avoid stack usage */
    static  char                trgt[ENC_MAX_FILE_PATH_LENGTH] = {0};/* Made as static to avoid stack usage */
    static  char                module_name[ENC_MAX_FILE_PATH_LENGTH] = {0};/* Made as static to avoid stack usage */
    int                         fd_from = INVALID_FD;
    int                         fd_to = INVALID_FD;
    int                         bytes_written = 0;
    char *                      ret_mem = NULL;
    bool                        write_success = false;
    MDM_ENC_STATUS              status = MDM_ENC_STATUS_OK;

    MDM_DECLARE_FUNCTION(("ENC_PosterStoreHandler"));
    MDM_LOG_FN_ENTRY();

    memset(&storage_info , 0 , sizeof(ENC_STORAGE_INFO) );
    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

    memset(module_name, 0 , ENC_MAX_FILE_PATH_LENGTH);
    memset(src_path, 0 , ENC_MAX_FILE_PATH_LENGTH);
    memset(trgt, 0 , ENC_MAX_FILE_PATH_LENGTH);

    /* Module Name for storage is extracted from absolute media url by replacing '/' with '_' */
    ENC_ExtractModuleName(poster_payload->media_url, module_name);

    sprintf(src_path,"%s%d/%s", storage_info.info[0].path, poster_payload->slot_indx, module_name);

    /* Target path is now based on absolute path.
     * Need to revisit for evenly distribution of posters in n no: of directories as well as multiple storage support */
    ENC_MakeBaseURLPath(poster_payload->media_url, (char *)storage_info.info[1].path);

    if (poster_payload->media_url[0] == '/')
    {
        sprintf(trgt, "%s%s", storage_info.info[1].path, (poster_payload->media_url)+1);
    }
    else
    {
        sprintf(trgt, "%s%s", storage_info.info[1].path, poster_payload->media_url);
    }

    MDM_LOG_INFO1(("ENC_PosterStoreHandler: Trgt path = [%s]", trgt));

    status = ENC_CleanUpOnFlashStorageQuotaReached();

    if (status == MDM_ENC_STATUS_OK)
    {
        fd_from = open(src_path, O_RDONLY);
        fd_to = open(trgt, O_RDWR | O_CREAT | O_EXCL, ENC_CHMOD_PERMISSIONS);
    }

    if (fd_from  >= 0 && fd_to >= 0)
    {
        if (fstat(fd_from, &Stat) >= 0)
        {
            do
            {
                ret_mem = mmap(0, Stat.st_size, PROT_READ , MAP_SHARED, fd_from, 0);

                if (ret_mem == MAP_FAILED)
                {
                    MDM_LOG_ERROR(("ERROR1 in MAP size %d & ret_mem= %p \n", Stat.st_size, ret_mem));
                    break;
                }
                else
                {
                    bytes_written = write(fd_to, ret_mem, Stat.st_size);
                    write_success = true;
                    /* As the file gets stored into flash, keep adding its size. */
                    ENC_UpdateFlashPosterSize(bytes_written);
                    if (bytes_written <= 0)
                    {
                        MDM_LOG_ERROR(("ENC_PosterStoreHandler: Failed to write!!! bytes_written[%d] errno[%d]", bytes_written, errno));
                        write_success = false; // Allow for recollect and rewrite on next operation
                    }
                }

                close(fd_to);
                close(fd_from);

                fd_to	= INVALID_FD;
                fd_from	= INVALID_FD;

                if (munmap(ret_mem, Stat.st_size) == -1)
                {
                    MDM_LOG_ERROR(("Error while unmap \n "));
                    break;
                }
            }while(0);
        }
    }
    else
    {
        MDM_LOG_ERROR(("Poster - File open Failed fd_from=%d fd_to=%d err %s", fd_from, fd_to, strerror(errno)));
        /* This case might have ended up due to TOC corruption. Then need to update new TOC properly */
        if((fd_from != INVALID_FD) && (fd_to != INVALID_FD) && (errno == EEXIST))
        {
            if (fstat(fd_from, &Stat) >= 0)
            {
                bytes_written = Stat.st_size;
                write_success = true;
            }
        }
    }

    if (write_success)
    {
        /* Insert Record in Enc index table*/
        enc_toc_record.media_url = poster_payload->media_url;
        enc_toc_record.media_url_length = strlen(poster_payload->media_url);
        strncpy(enc_toc_record.storage_path ,trgt, strlen(trgt));
        enc_toc_record.storage_path_length = strlen(trgt);
        enc_toc_record.asset_size = bytes_written;
        enc_toc_record.asset_type = poster_payload->asset_type;
        enc_toc_record.status = MDM_ENC_STORAGE_STATUS_DOWNLOADED;
        enc_toc_record.pid = poster_payload->pid;

        /* current local system date/time (time zone and daylight saving offsets applied). */
        SYSTEMTIME_GetLocalTime(&enc_toc_record.download_time);

        status = ENC_InsertRecordInTOC(&enc_toc_record);

        if (status != MDM_ENC_STATUS_OK)
        {
            /*Remove the new logo file stored as immediate cleanup */
            MDM_LOG_INFO1(("ENC TOC insert failed, remove the new logo %s", trgt));
            if (remove(trgt) == -1)
            {
                MDM_LOG_FATAL(("ENC TOC insert failed, Failed to remove the new logo %s",
                        strerror(errno)));
            }
        }

        /* Remove the old logo after storing new logo */
        if (poster_payload->existing_file_name[0] != '\0')
        {
            snprintf(trgt,
                    ENC_MAX_FILE_PATH_LENGTH,
                    "%s%s",
                    storage_info.info[1].path,
                    (poster_payload->existing_file_name[0] == '/') ?
                        ((poster_payload->existing_file_name) + 1) : poster_payload->existing_file_name);
            if (remove(trgt) == -1)
            {
                MDM_LOG_FATAL(("Failed to remove the old logo %s",
                        strerror(errno)));
            }
            MDM_LOG_INFO1(("old logo %s removed", trgt));
        }
    }
    else
    {
        /* If write keep on fails due to disk malfunctioning need to revisit the hosuekeeping activity */
        MDM_LOG_ERROR(("Failed to Store Poster, Source path = [%s]", src_path));
    }

    /*  Make sure files are closed properly even in failure cases also */
    if (fd_from  >= 0)
        close(fd_from);

    if (fd_to  >= 0)
        close(fd_to);

    /* The file from cache path is to be deleted */
    remove(src_path);

    MDM_LOG_FN_EXIT(0);
    return;
}

static MDM_ENC_STATUS ENC_CleanUpOnFlashStorageQuotaReached(void)
{
    ENC_STORAGE_INFO    storage_info;
    MDM_ENC_STATUS      status = MDM_ENC_STATUS_OK;

    MDM_DECLARE_FUNCTION("ENC_CleanUpOnFlashStorageQuotaReached");
#ifdef SAFEC_LIB_SUPPORT
    memset_s(&storage_info, sizeof(ENC_STORAGE_INFO), 0, sizeof(ENC_STORAGE_INFO));
#else
    memset(&storage_info, 0, sizeof(ENC_STORAGE_INFO));
#endif /* SAFEC_LIB_SUPPORT */
    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

    if(storage_info.info[1].validate_size == false)
    {
        MDM_LOG_WARN(("storage size validation disabled from config"));
        return status;
    }

    if (f_enc_flash_posters_size == 0)
    {
        /* calculate all the existing file sizes only once (per bootup) and new files size
           will be incremented on the fly */
        f_enc_flash_posters_size = ENC_GetFolderSize(storage_info.info[1].path);
    }

    if (f_enc_flash_posters_size >= storage_info.info[1].size)
    {
        MDM_LOG_INFO1(("No space to write, reached Quota size[%d], start complete cleanup", storage_info.info[1].size));
        /* stop collecting posters in MDM_Task context, untill cleanup is completed */
        MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE_SUSPEND);
        f_enc_flash_posters_size = 0;
        if(MDM_ENC_STATUS_OK != (status = ENC_TOC_DB_Shutdown()))
        {
            MDM_LOG_ERROR(("ENC_TOC_DB_ShutDown() fails with status = %d",status));
        }
        else if(MDM_ENC_STATUS_OK != (status = MDM_ENC_Store_TOC_DB_Shutdown()))
        {
            MDM_LOG_ERROR(("MDM_ENC_Store_TOC_DB_Shutdown() fails with status = %d",status));
        }
        else if (MDM_ENC_STATUS_OK != (status = ENC_TOC_RemoveFiles((char *)storage_info.info[1].path, false)))
        {
            MDM_LOG_FATAL(("ENC_TOC_RemoveFiles fails with status = %d err: %s", status, strerror(errno)));
        }
        else if (MDM_ENC_STATUS_OK != (status = ENC_HandleCreateTOC()))
        {
            MDM_LOG_FATAL(("ENC_HandleCreateTOC fails with status 0x%x",
                 status));
        }
        else
        {
            MDM_LOG_INFO1(("Removed all the posters and created empty enc db success"));
        }
        /* Resume collecting posters */
        MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE_ON);

    }
    MDM_LOG_INFO1(("status: %d folder_path: %s folder_size: %d(bytes) ",status, storage_info.info[1].path, f_enc_flash_posters_size));
    return status;
}

/* Add the new poster file size, whenever it get stored into flash, so that repeated
   folder level size calculation can be avoided.
   Note: enc_db file will also keep growing for every new poster stored, and that size
   will get accounted on the next bootup automatically */
static void ENC_UpdateFlashPosterSize(int32_t new_poster_size)
{
    f_enc_flash_posters_size += new_poster_size;
}

static uint32_t ENC_GetFolderSize(char *folder_path)
{
    DIR             *root_dir = NULL;
    struct dirent   *dirent_root = NULL;
    struct stat     file_stat;
    char            file_path[ENC_MAX_FILE_PATH_LENGTH] = {0,};
    size_t          folder_len = 0;
    uint32_t        folder_size = 0;
#ifdef SAFEC_LIB_SUPPORT
    int str_op_ret_status = 0;
#endif

    MDM_DECLARE_FUNCTION("ENC_GetFolderSize");

    /* Open the folder and add all the file size one by one */
    if ((NULL != folder_path) &&
#ifdef SAFEC_LIB_SUPPORT
        (0 != (folder_len = strnlen_s(folder_path, ENC_MAX_FILE_PATH_LENGTH))) &&
#else
        (0 != (folder_len = strnlen(folder_path, ENC_MAX_FILE_PATH_LENGTH))) &&
#endif /* SAFEC_LIB_SUPPORT */
        (root_dir = opendir(folder_path)) != NULL)
    {
        while ((dirent_root = readdir(root_dir)) != NULL)
        {
            /* Skip the names "." and ".." as we don't want to recurse on them. */
#ifdef SAFEC_LIB_SUPPORT
            if (((EOK == strcmp_s(dirent_root->d_name, sizeof(dirent_root->d_name), ".", &str_op_ret_status)) && (0 == str_op_ret_status)) ||
                ((EOK == strcmp_s(dirent_root->d_name, sizeof(dirent_root->d_name), "..", &str_op_ret_status)) && (0 == str_op_ret_status)))
#else
            if (!strcmp(dirent_root->d_name, ".") || !strcmp(dirent_root->d_name, ".."))
#endif /* SAFEC_LIB_SUPPORT */
            {
                MDM_LOG_WARN(("skipping '.' or '..' dirs"));
                continue;
            }
            snprintf((char *)file_path,
                (size_t)(ENC_MAX_FILE_PATH_LENGTH - 1), "%s%s%s",
                folder_path,
                ('/' != folder_path[folder_len - 1]) ? "/" : "", dirent_root->d_name);

            if (stat(file_path, &file_stat) == 0)
            {
                if (S_ISREG(file_stat.st_mode))
                {
                    folder_size += file_stat.st_size;
                }
                else if (S_ISDIR(file_stat.st_mode))
                {
                    folder_size += ENC_GetFolderSize(file_path);
                }
                else
                {
                    MDM_LOG_ERROR(("Invalid st_mode:%d", file_stat.st_mode));
                }
            }
        }

        closedir(root_dir);
    }
    return folder_size;
}

#endif
/*****************************************************************************
 *  Function Name : ENC_ReleaseDiskAccessHandler
 *****************************************************************************/
/*!
 *  \brief          This function releases the disk access when we get disk
 *                  suspend or disk disconnect notification
 *
 *  \param[in]      payload containing the mdm_storage_state
 *  \param[in]      payload_length
 *
 *  \return         SYSTEM_STATUS ->
 *                              OK if success
 *                              NOT_OK if failure
 *****************************************************************************/

MDM_ENC_STATUS ENC_ReleaseDiskAccessHandler(void* payload,
                                       uint32_t  payload_length)
{
    ENC_PL_EVENT_RELEASE_DISK_ACCESS *release_disk_access_payload = (ENC_PL_EVENT_RELEASE_DISK_ACCESS *) payload;
    MDM_ENC_STATUS enc_status = MDM_ENC_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ENC_ReleaseDiskAccessHandler");
    MDM_LOG_FN_ENTRY();

    if(MDM_ENC_STATUS_OK != (enc_status = ENC_TOC_DB_Shutdown()))
    {
        MDM_LOG_ERROR(("ENC_TOC_DB_ShutDown() fails with enc_status = %d",enc_status));
    }
    else if(MDM_ENC_STATUS_OK != (enc_status = MDM_ENC_Store_TOC_DB_Shutdown()))
    {
        MDM_LOG_ERROR(("MDM_ENC_Store_TOC_DB_Shutdown() fails with enc_status = %d",enc_status));
    }
    else
    {
        mdm_status = MDM_SE_AcknowledgeStorage((uint8_t *)ENC_STORAGE_TYPE_HDD,
                                    (MDM_STORAGE_STATE)release_disk_access_payload->mdm_storage_state);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_ERROR(("MDM_SE_AcknowledgeStorage() fails with mdm_status = %d",mdm_status));
        }
    }

    MDM_LOG_FN_EXIT(enc_status);
    return enc_status;
}

/*****************************************************************************
 *  Function Name : ENC_TOC_DB_Shutdown
 *****************************************************************************/
/*!
 *  \brief          This function finalizes the prepared statements and
 *                  closes ENC TOC DB
 *
 *
 *  \return         MDM_ENC_STATUS ->
 *                              OK if success
 *                              NOT_OK if failure
 *****************************************************************************/

static MDM_ENC_STATUS ENC_TOC_DB_Shutdown()
{
    MDM_ENC_STATUS enc_status = MDM_ENC_STATUS_NOT_OK;
    USHORT indx = 0;

    MDM_DECLARE_FUNCTION("ENC_TOC_DB_Shutdown");
    MDM_LOG_FN_ENTRY();

    if(f_enc_task_sql_db_context)
    {
        if(MDM_ENC_STATUS_OK != (enc_status = ENC_TOC_FinaliseEventStmt(f_enc_task_sql_db_context,f_enc_task_prep_stmt_handle_list,ENC_TOC_QUERY_TYPE_LAST)))
        {
            MDM_LOG_ERROR(("ENC_TOC_FinaliseEventStmt() fails with enc_status = %d",enc_status));
        }
        else if(MDM_ENC_STATUS_OK != (enc_status = ENC_TOC_CloseDB(f_enc_task_sql_db_context)))
        {
            MDM_LOG_ERROR(("ENC_TOC_CloseDB() fails with enc_status = %d",enc_status));
        }
        else
        {
            f_enc_task_sql_db_context = NULL;
            for(indx = 0;indx < ENC_TOC_QUERY_TYPE_LAST;indx++)
            {
                f_enc_task_prep_stmt_handle_list[indx] = NULL;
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
/*****************************************************************************
 *  Function Name : MDM_ENC_Free
 *****************************************************************************/
/*!
 *  \brief          This function will be used to free the memory
 *
 *  \param[in]      ptr  -> memory ptr to be freed
 *
 *  \return         SYSTEM_STATUS ->
 *                              OK if success
 *                              NOT_OK if failure
 *****************************************************************************/
static SYSTEM_STATUS MDM_ENC_Free(void *ptr)
{
    SYSTEM_STATUS sys_status = NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_ENC_Free");
    MDM_LOG_FN_ENTRY();

    if(MDM_INT_STATUS_OK == MDM_CTRL_FreeMemory(ptr))
    {
        sys_status = OK;
    }

    MDM_LOG_FN_EXIT(sys_status);
    return (sys_status);
}

/*****************************************************************************
 *  Function Name : MDM_ENC_Malloc
 *****************************************************************************/
/*!
 *  \brief          This function will be used to allocate memory for ENC
 *
 *  \param[in]      size  -> size
 *
 *  \return         void * -> allocated memory buffer will be returned
 *****************************************************************************/
static void *MDM_ENC_Malloc(uint32_t size)
{
    void*   mdm_alloc_ptr = NULL;

    MDM_DECLARE_FUNCTION("MDM_ENC_Malloc");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_AllocateMemory(size, (void**)&mdm_alloc_ptr);

    MDM_LOG_FN_EXIT(MDM_ENC_STATUS_OK);

    return (mdm_alloc_ptr);
}
#ifdef ENABLE_ENC_XTVFS_SUPPORT
static MDM_ENC_STATUS MDM_ENC_ReCreateXTVFSDirectory(BYTE* new_dir_path, ULONG num_sub_directories)
{
    MDM_ENC_STATUS  status = MDM_ENC_STATUS_OK;
    SAM_STATUS      sam_status = SAM_ERROR;
    BYTE            sub_dir_path[ENC_MAX_FILE_PATH_LENGTH];
    USHORT          loop = 0 ;

    MDM_DECLARE_FUNCTION("MDM_ENC_ReCreateXTVFSDirectory");
    MDM_LOG_FN_ENTRY();

    sam_status = SAM_MkDir(MDM_SAM_ENC_CLIENT_ID, (BYTE *)new_dir_path);
    if((SAM_OK == sam_status))
    {
        for(loop = 0; loop < num_sub_directories; ++loop)
         {
            memset(sub_dir_path, 0x0, ENC_MAX_FILE_PATH_LENGTH);
            sprintf((char *)sub_dir_path,"%s\\%d", new_dir_path, loop);

            sam_status = SAM_MkDir(MDM_SAM_ENC_CLIENT_ID, sub_dir_path);
            if(SAM_OK != sam_status)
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
    return(status);
}
#endif

/*****************************************************************************
 *  Function Name : ENC_HandleCreateTOC
 *****************************************************************************/
/*!
 *  \brief          Create ENC_TOC DB if not exists & create ENC_TOC DB view
 *
 *  \param[in]      none
 *
*   \return         Returns the status of the request as MDM_ENC_STATUS.
*                  Possible values are
*                  MDM_ENC_STATUS_OK - Request executed successfully.
*                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*****************************************************************************/
 MDM_ENC_STATUS ENC_HandleCreateTOC(void)
{
    MDM_ENC_STATUS  return_status = MDM_ENC_STATUS_OK;
    ENC_STORAGE_INFO    storage_info;
    SAM_STATUS          sam_status = SAM_ERROR;

    MDM_DECLARE_FUNCTION("ENC_HandleCreateTOC");
    MDM_LOG_FN_ENTRY();

    do
    {

        MDM_LOG_INFO1(("MDMTNL directory delete_tnl_cache_folder_flag:%d", g_delete_tnl_cache_folder_flag));
        if(g_delete_tnl_cache_folder_flag)
        {
            MDM_LOG_INFO1(("MDMTNL directory deletion request path:%s", MDM_TNL_COMMON_DIRECTORY_NAME));
#ifdef SAM_USED
            sam_status = SAM_RmDirAsync(MDM_TNL_SAM_CLIENT_ID,(BYTE *)MDM_TNL_COMMON_DIRECTORY_NAME, DelDirClbkFromSAM, NULL);
#endif /* SAM_USED */
            MDM_LOG_INFO1(("MDMTNL directory deletion completed with sam_status:%d", sam_status));
        }

        return_status = ENC_TOC_OpenDB(&f_enc_task_sql_db_context, ENC_TOC_DB_NAME);
        /** IPDTH-56230 [Astro]Integrity check for the DB for ENC_TOC
          * Added Integrity check for enc_toc.db. ENC_TOC_CheckDBIntegrity will return
          * error if db file is corrupted. On corruption identified we were deleting
          * the poster contents by calling ENC_TOC_RemoveFiles
          */
        if (MDM_ENC_STATUS_OK == return_status)
        {
            return_status = ENC_TOC_CheckDBIntegrity(f_enc_task_sql_db_context);
        }
        if (MDM_ENC_STATUS_OK != return_status)
        {
            MDM_LOG_FATAL(("enc_toc.db file got corrupted and starting recovery"));
            if(f_enc_task_sql_db_context)
            {
                ENC_TOC_CloseDB(f_enc_task_sql_db_context);
                f_enc_task_sql_db_context = NULL;
            }

           memset(&storage_info , 0 , sizeof(ENC_STORAGE_INFO) );
          (void)ENC_RetrieveStorageConfigDetails(&storage_info);

#ifndef ENABLE_ENC_XTVFS_SUPPORT
            if (MDM_ENC_STATUS_OK != ENC_TOC_RemoveFiles((char *)storage_info.info[1].path, false))
            {
                MDM_LOG_FATAL(("Deletion of corrupted TOC DB and poster contents Failed %s", strerror(errno)));
                break;
            }
#else
            if(SAM_RmDir(MDM_SAM_ENC_CLIENT_ID, (BYTE *)storage_info.info[1].path) != SAM_OK)
            {
                MDM_LOG_FATAL(("Deletion of corrupted TOC DB Failed "));
                break;
            }
            else
            {
                MDM_LOG_FATAL(("Deletion of corrupted TOC Success "));
                if(MDM_ENC_STATUS_OK !=MDM_ENC_ReCreateXTVFSDirectory((BYTE *)(storage_info.info[1].path), storage_info.max_num_of_directories))
                {
                    MDM_LOG_FATAL(("MDM_ENC_ReCreateXTVFSDirectory is failed for path:%s",storage_info.info[1].path));
                    break;
                }
            }
#endif
            return_status = ENC_TOC_OpenDB(&f_enc_task_sql_db_context, ENC_TOC_DB_NAME);
            if (MDM_ENC_STATUS_OK != return_status)
            {
                MDM_LOG_FATAL(("ENC_TOC_OpenDB Failed for replacing corrupted TOC"));
                return_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }
        }
        return_status = ENC_TOC_CreateTable(f_enc_task_sql_db_context);
        if(MDM_ENC_STATUS_OK != return_status)
        {
            MDM_LOG_FATAL(("ENC_TOC_CreateTable Failed"));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        return_status = ENC_TOC_PrepEventStmt(f_enc_task_sql_db_context,f_enc_task_prep_stmt_handle_list);
        if(MDM_ENC_STATUS_OK != return_status)
        {
            MDM_LOG_FATAL(("ENC_TOC_PrepEventStmt Failed"));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        return_status = SERVICELOGO_TOC_OpenDb();
        if (MDM_ENC_STATUS_OK != return_status)
        {
            MDM_LOG_FATAL(("SERVICELOGO_TOC_OpenDb Failed, return_status[%d]", return_status));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
    }while(FALSE);

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*****************************************************************************
 *  Function Name : ENC_HandleCreateTOC
 *****************************************************************************/
/*!
 *  \brief          Insert a record into the ENC TOC Database.
 *
 *  \param[in]      Record data to be inserted
 *
*   \return         Returns the status of the request as MDM_ENC_STATUS.
*                  Possible values are
*                  MDM_ENC_STATUS_OK - Request executed successfully.
*                  MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*****************************************************************************/
MDM_ENC_STATUS ENC_InsertRecordInTOC(ENC_TOC_RECORD_DATA *enc_toc_record)
{
    ENC_TOC_BIND        toc_binds[ENC_TOC_INSERT_MAX_BIND_VALUES] = {{0}};
    SYSTEM_STATUS       db_status = DBENGINE_API_STATUS_ERROR;
    MDM_ENC_STATUS      status = MDM_ENC_STATUS_NOT_OK;
    DBENGINE_API_Stmt*  pStmt = f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_INSERT_ROW];

    MDM_DECLARE_FUNCTION("ENC_InsertRecordInTOC");
    MDM_LOG_FN_ENTRY();

    toc_binds[0].type = ENC_TOC_BIND_TYPE_STRING;
    toc_binds[0].value.string  = enc_toc_record->media_url;
    toc_binds[0].length  = enc_toc_record->media_url_length;

    toc_binds[1].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[1].value.integer  = MDM_UtilsGetHash(enc_toc_record->media_url);

    toc_binds[2].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[2].value.integer  = enc_toc_record->asset_size;

    toc_binds[3].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[3].value.integer  = enc_toc_record->storage_type;

    toc_binds[4].type = ENC_TOC_BIND_TYPE_STRING;
    toc_binds[4].value.string  = enc_toc_record->storage_path;
    toc_binds[4].length  = enc_toc_record->storage_path_length;

    toc_binds[5].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[5].value.integer  = enc_toc_record->download_time;

    toc_binds[6].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[6].value.integer  = enc_toc_record->asset_type;

    toc_binds[7].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[7].value.integer  = enc_toc_record->status;

    toc_binds[8].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[8].value.integer  = enc_toc_record->pid;

    status = ENC_TOC_BindValues(f_enc_task_sql_db_context, pStmt,
                        ENC_TOC_INSERT_MAX_BIND_VALUES, toc_binds);

    if (MDM_ENC_STATUS_OK != status)
    {
        MDM_LOG_ERROR(("Bind values Failed"));
        (void)DBENGINE_API_Reset(pStmt);
    }
    else
    {
        db_status = DBENGINE_API_Step(pStmt);
        if (db_status == DBENGINE_API_STATUS_DONE)
        {
            status = MDM_ENC_STATUS_OK;
            (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
            MDM_LOG_INFO1(("TOC Insert record success"));
        }
        else
        {

            status = MDM_ENC_STATUS_NOT_OK;
            (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
            MDM_LOG_ERROR(("TOC Insert record Failed with db_status 0x%08X [%s]",
                db_status, ENC_TOC_DBErrorMsg(f_enc_task_sql_db_context)));
        }
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}
MDM_ENC_STATUS ENC_TOC_Last_Record_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result)
{
    MDM_ENC_STATUS          ret_status = MDM_ENC_STATUS_OK;
    ENC_TOC_RECORD_DATA *   enc_toc_record = result;
    uint32_t                col_index;
    uint32_t                str_length;

    MDM_DECLARE_FUNCTION("ENC_TOC_Last_Record_Callback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    str_val = str_val;
    result = result;
    str_len = str_len;
    argc = argc;

    if(NULL != p_arg)
    {
        for(col_index = 0; col_index < (uint32_t)argc; col_index++)
        {
            switch(col_index)
            {
                case ENC_RESULT_ELEMENT_0: /* row id */
                {
                    enc_toc_record->rowid = (uint32_t)int_val[col_index];
                }
                break;

                case ENC_RESULT_ELEMENT_1: /* media url */
                {
                    str_length = (uint32_t)str_len[col_index];
                    if(str_length != 0 && enc_toc_record->media_url != NULL)
                    {
                        enc_toc_record->media_url_length = str_length;
                        memcpy(enc_toc_record->media_url, str_val[col_index],str_length);
                        enc_toc_record->media_url[str_length] = '\0';
                    }
                }
                break;

                case ENC_RESULT_ELEMENT_2: /* hash key */
                {
                    enc_toc_record->hash_key = (uint32_t)int_val[col_index];

                    MDM_LOG_INFO1(("Doing enc_toc_record->hash_key=%u", enc_toc_record->hash_key));
                }
                break;

                case ENC_RESULT_ELEMENT_3: /* asset size */
                {
                    enc_toc_record->asset_size = (uint32_t)int_val[col_index];;
                }
                break;

                case ENC_RESULT_ELEMENT_4:  /* storage_type */
                {
                    enc_toc_record->storage_type = (uint32_t)int_val[col_index];
                }
                break;

                case ENC_RESULT_ELEMENT_5: /* storage path */
                {
                    str_length = (uint32_t)str_len[col_index];
                    if(str_length != 0 && enc_toc_record->storage_path != NULL)
                    {
                        enc_toc_record->storage_path_length = str_length;
                        memcpy(enc_toc_record->storage_path, str_val[col_index], str_length);
                        enc_toc_record->storage_path[str_length] = '\0';
                    }
                }
                break;

                case ENC_RESULT_ELEMENT_6: /* Download time */
                {
                    enc_toc_record->download_time = (uint32_t)int_val[col_index];
                }
                break;

                case ENC_RESULT_ELEMENT_7:  /* Asset type */
                {
                    enc_toc_record->asset_type = (uint32_t)int_val[col_index];
                }
                break;

                default:
                {
                }
                break;
                }
            }
        }
    else
    {
        MDM_LOG_FATAL(("One of the Input parameter is NULL"));
        ret_status = MDM_ENC_STATUS_INVALID_PARAMETERS;
    }

    MDM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}


/*****************************************************************************
 *  Function Name : ENC_ExtractModuleName
 *****************************************************************************/
/*!
 *  \brief          Module Name for storage is extracted from absolute media url
 *                  by replacing '/' with '_'
 *
 *  \param[in]      media_url, unique url for each poster
 *
 *  \param[out]     module_name extracted from media url to have unique
 *                  poster name.
 *
 *   \return        none
*****************************************************************************/
void ENC_ExtractModuleName(char * media_url,
                            char * module_name)
{
    char *p = NULL;

    p = strrchr (media_url, '/');
    if(p != NULL)
    {
        p++;
    }
    else
    {
        p = media_url; /* if '/' is not present, take mediaurl = modulename */
    }
    memcpy(module_name, p, strlen(p));

/* This is currently not required */
#if 0
     while(module_name[i] !='\0')
     {
           if(module_name[i]=='/')
           {
               module_name[i]='_';
           }
           i++;
     }
#endif
}

#ifndef ENABLE_ENC_XTVFS_SUPPORT
/* Temporary Function to create the recursive directories from the given file path */
static MDM_ENC_STATUS ENC_MakeBaseURLPath(char* enc_path, char* base_path)
{
    char* p;
    char temp_path[ENC_MAX_FILE_PATH_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("ENC_MakeBaseURLPath");
    MDM_LOG_FN_ENTRY();

    memcpy(temp_path, base_path, strlen(base_path)-1);
    for (p=strchr(enc_path+1, '/'); p; p=strchr(p+1, '/'))
    {
        *p='\0';
        sprintf(temp_path+strlen(base_path)-1, "%s", enc_path);
        if (mkdir(temp_path, 0777) == -1)
        {
            if (errno != EEXIST)
            {
                *p='/';
                MDM_LOG_ERROR((" ERROR in dir creation [%s] \n ", temp_path));
                return MDM_ENC_STATUS_NOT_OK;
            }
        }
        *p='/';
     }
    return MDM_ENC_STATUS_OK;
}
#else
static MDM_ENC_STATUS ENC_FindXTVFSNewFilePath(void)
{
    MDM_ENC_STATUS              enc_status = MDM_ENC_STATUS_NOT_OK;
    ENC_TOC_RECORD_DATA         enc_toc_last_record = {0};
    char                        res[ENC_MAX_FILE_PATH_LENGTH]={0};
    char                        res1[ENC_MAX_FILE_PATH_LENGTH]={0};
    char                        *first_slash;
    char                        *dot_ext;
    char                        *last_slash;

    MDM_DECLARE_FUNCTION("ENC_MakeXTVFSBaseURLPath");
    MDM_LOG_FN_ENTRY();

    if(f_enc_current_sub_folder == 0xFFFFFF)
    {
        memset(f_enc_current_file_name, 0x00, sizeof(f_enc_current_file_name));
        enc_status = ENC_GetLastRecordInTOC(&enc_toc_last_record);
        if(MDM_ENC_STATUS_OK == enc_status)
        {
            MDM_LOG_INFO1(("ENC_GetLastRecordInTOC success storage_path:%s ",  enc_toc_last_record.storage_path));
            first_slash = strchr(enc_toc_last_record.storage_path,'\\');
            last_slash= strrchr(enc_toc_last_record.storage_path,'\\');
            strncpy(res, first_slash, strlen(first_slash) - strlen(last_slash));
            f_enc_current_sub_folder = strtol(res + 1, NULL,10)+1;
            dot_ext = strchr(last_slash, '.');
            strncpy(res1, last_slash, strlen(last_slash) -strlen(dot_ext));
            sprintf(f_enc_current_file_name, "%d.wbp", (strtol(res1 +1, NULL,10)+1));

        }
        else
        {
            f_enc_current_sub_folder = 0;
            strncpy(f_enc_current_file_name, "1.wbp", 5);
        }
    }
    else
    {
        f_enc_current_sub_folder++;
        strncpy(res, f_enc_current_file_name, sizeof(f_enc_current_file_name));
        dot_ext = strchr(res,'.');
        strncpy(res1, res, strlen(res) -strlen(dot_ext));
        memset(f_enc_current_file_name, 0x00, sizeof(f_enc_current_file_name));
        sprintf(f_enc_current_file_name, "%d.wbp", (strtol(res1, NULL,10)+1));
    }
    if(f_enc_current_sub_folder == 128)
    {
        f_enc_current_sub_folder = 0;
    }

    MDM_LOG_INFO1(("f_enc_current_sub_folder=%d f_enc_current_file_name:%s ", f_enc_current_sub_folder, f_enc_current_file_name));
    MDM_LOG_FN_EXIT(0);

    return(MDM_ENC_STATUS_OK);

}
static MDM_ENC_STATUS ENC_GetLastRecordInTOC(ENC_TOC_RECORD_DATA *enc_toc_record)
{
    MDM_ENC_STATUS      status = MDM_ENC_STATUS_NOT_OK;
    SYSTEM_STATUS       sqlite_status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_Stmt*  pStmt = f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW];

    MDM_DECLARE_FUNCTION("ENC_GetLastRecordInTOC");
    MDM_LOG_FN_ENTRY();

    sqlite_status = ENC_TOC_ExecPrepStmt(pStmt, (void *)enc_toc_record,(void *)enc_toc_record,
       (ENC_TOC_PrepStmtCallBack) ENC_TOC_Last_Record_Callback, false);
    if (sqlite_status == DBENGINE_API_STATUS_ROW)
    {
        status = MDM_ENC_STATUS_OK;
        (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
        MDM_LOG_INFO1(("TOC Fetch record success"));
    }
    else
    {
        status = MDM_ENC_STATUS_NOT_OK;
        MDM_LOG_ERROR(("No record matching"));
    }

    MDM_LOG_FN_EXIT(0);
    return status;
}

#endif


void DelDirClbkFromSAM(SAM_STATUS status, SAMRmDirPL* payload)
{
    MDM_DECLARE_FUNCTION("DelDirClbkFromSAM");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("SAM directory deletion completed with status:%d", status));

    if(SAM_OK != status)
    {
        MDM_LOG_FATAL(("!!! SAM directory deletion failed with status:%d",status));
    }

    MDM_LOG_FN_EXIT(MDM_ENC_STATUS_OK);
}

MDM_ENC_STATUS ENC_TOC_DeletePosters(MDM_ENC_STORAGE_STATUS storage_status, MDM_ENC_ASSET_TYPE asset_type)
{
    MDM_ENC_STATUS  ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS   sqlite_status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_Stmt*  pStmt = f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY];
    ENC_TOC_BIND toc_binds[ENC_TOC_SELECT_BY_STATUS_MAX_BIND_VALUES] = {{0}};

    MDM_DECLARE_FUNCTION("ENC_TOC_DeletePosters");
    MDM_LOG_FN_ENTRY();

    toc_binds[0].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[0].value.integer  = storage_status;

    toc_binds[1].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[1].value.integer  = asset_type;

    ret_status = ENC_TOC_BindValues(f_enc_task_sql_db_context, pStmt,
                ENC_TOC_DELETE_MAX_BIND_VALUES, toc_binds);

    sqlite_status = ENC_TOC_ExecPrepStmt(pStmt, NULL, NULL,
       (ENC_TOC_PrepStmtCallBack) ParseTOCExpiredRowClbk, true);
    if (sqlite_status == DBENGINE_API_STATUS_DONE)
    {
        ret_status = MDM_ENC_STATUS_OK;
        MDM_LOG_INFO1(("Delete of posters from storage path is success"));
    }
    else
    {
        ret_status = MDM_ENC_STATUS_ERROR;
        MDM_LOG_ERROR(("Delete of posters from storage path is failed"));
    }

    MDM_LOG_FN_EXIT(0);
    return ret_status;
}

MDM_ENC_STATUS ENC_TOC_DeleteRowsInIndexDB(MDM_ENC_STORAGE_STATUS storage_status, MDM_ENC_ASSET_TYPE asset_type)
{
    MDM_ENC_STATUS      ret_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS       sqlite_status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_Stmt*  pStmt = f_enc_task_prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_DELETE_QUERY];
    ENC_TOC_BIND toc_binds[ENC_TOC_DELETE_MAX_BIND_VALUES] = {{0}};

    MDM_DECLARE_FUNCTION("ENC_TOC_DeleteRowsInIndexDB");
    MDM_LOG_FN_ENTRY();

    toc_binds[0].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[0].value.integer  = storage_status;

    toc_binds[1].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[1].value.integer  = asset_type;

    ret_status = ENC_TOC_BindValues(f_enc_task_sql_db_context, pStmt,
                ENC_TOC_DELETE_MAX_BIND_VALUES, toc_binds);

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
                sqlite_status, ENC_TOC_DBErrorMsg(f_enc_task_sql_db_context)));
            (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
            ret_status = MDM_ENC_STATUS_ERROR;
        }
    }

    MDM_LOG_FN_EXIT(0);
    return ret_status;
}

/* SQL Callback for ENC_INDEX select quires matching the expired rows */
static int ParseTOCExpiredRowClbk(void*          p_arg,
                                  int32_t        argc,
                                  const char**   str_val,
                                  const int32_t* str_len,
                                  const int32_t* int_val,
                                  void*          result)
{
    char output_path[ENC_MAX_FILE_PATH_LENGTH] = {0};
    int  system_call_status = 0;
    uint32_t                str_length;
#ifdef ENABLE_ENC_XTVFS_SUPPORT
        SAM_STATUS                  hdd_err = SAM_ERROR;
        STATUS                      status = OK;
#endif

    MDM_DECLARE_FUNCTION("ParseTOCExpiredRowClbk");
    MDM_LOG_FN_ENTRY();

    if (argc == NUM_COLUMNS_READ_FROM_INDEX_DB)
    {
        str_length = (uint32_t)str_len[0];
        if(str_length != 0x00)
        {
            memcpy(output_path, str_val[0],str_length);
        }
        /* Delete the poster from the storage path */

#ifndef ENABLE_ENC_XTVFS_SUPPORT        
        system_call_status = remove(output_path);
        if(system_call_status != 0)
        {
            MDM_LOG_ERROR(("Deletion of the poster failed"));
        }
#else     
        hdd_err = SAM_Delete(MDM_SAM_ENC_CLIENT_ID, (BYTE *)output_path );       
        status =  Ofs_ConvertHDDtoOFSErr(hdd_err);  
        if(OK != status)
        {
            MDM_LOG_ERROR(("Failed to delete posterstatus:%d \n",status));
        }
#endif
        MDM_LOG_INFO1(("ParseTOCExpiredRowClbk: Deleting file system_call_status=%d & output_path:[%s]",
            system_call_status, output_path));
    }
    else
    {
        MDM_LOG_FATAL(("Something wrong between query & callback"));
    }

    MDM_LOG_FN_EXIT(0);
    return MDM_ENC_STATUS_OK;
}

