/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : META DATA
*  Task/Module Name    : PVR
*  File Name           : pvr_task.c
*  Author              : Nitin Soni
*  Originated
*
*  Description         :PVR Task
*
******************************************************************************/
/* Std includes */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include<dirent.h>
#include<sys/types.h>
#include<string.h>
#include<errno.h>

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_json.h"
#include "systemconfig.h"

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "device.h"

/* API includes */
#include "sam.h"
#include "apitype.h"
#include "apiofs.h"
#include "locator.h"
#include "memman_api.h"
#include "systemconfig_common.h"
#include "apimdm.h"
#ifdef ENABLE_CDVR_CACHE_SUPPORT
#include "ppsc_api.h"
#endif /* ENABLE_CDVR_CACHE_SUPPORT */
#include "apisienq.h"

/* Service includes */
#include "dbengine_api.h"
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

#include "pvr_init.h"
#include "pvr_internal.h"
#include "pvr_log.h"
#include "pvr_cfg.h"
#ifdef ENABLE_CDVR_CACHE_SUPPORT
#include "cdvr_cache.h"
#endif /* ENABLE_CDVR_CACHE_SUPPORT */

#include "pvr_db.h"
#include "pvr_prepared_query.h"

#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#include "ibsi.h"
#endif

#ifdef ENABLE_FEATURE_ENC
#include "enc.h"
#endif

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#if defined (FEATURE_VOD_DLD_SUPPORT) && defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)
#include "pvr_vod_poster_dld.h"
#endif

#define PVR_MAX_PAYLOAD_SIZE            (255)

#define SQL_FILTER_STMT_STR_LEN         64

#define MEDIA_OBJECT_STATUS_DOWNOAD_REQUESTED           1
#define MEDIA_OBJECT_STATUS_DOWNOAD_COMPLETED           2   /* Either Succeeded or Failed*/

#define NUMBER_OF_MILLISECONDS_PER_SEC      (1000)
#define TIMER_VALUE_ONE_MIN_IN_MS           (1*60*NUMBER_OF_MILLISECONDS_PER_SEC)
#define TIMER_VALUE_TWO_MINS_IN_MS          (2*60*NUMBER_OF_MILLISECONDS_PER_SEC)
#define TIMER_VALUE_THREE_MINS_IN_MS        (3*60*NUMBER_OF_MILLISECONDS_PER_SEC)

typedef enum _MEDIA_TYPE_ {
    MEDIA_TYPE_EVENT_POSTER    = 1,
    MEDIA_TYPE_SERVICE_POSTER  = 2
}MEDIA_TYPE;

typedef struct _PVR_POSTER_CONTEXT_
{
    uint32_t                    prog_id;
    char                        *url;
    char                        *file_name;
    MEDIA_TYPE                  type;
} PVR_POSTER_CONTEXT;

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
#define SYNOPSIS_MAX_SIZE                       (255)
typedef struct _PVR_PLANNER_FIELDS_TO_UPDATE_
{
    UBYTE *channel_name;
    UBYTE *synopsis;
    UBYTE *default_title;
} PVR_PLANNER_FIELDS_TO_UPDATE;

static SYSTEM_STATUS UpdatePlannerDBOnNotification (void);
static SYSTEM_STATUS UpdateFieldsInPlannerDB(ULONG prog_id, PVR_PLANNER_FIELDS_TO_UPDATE *fields_to_update);

static void *f_res_hndl_by_reminder = NULL;
#endif /* ENABLE_EXTENDED_MHSI_SUPPORT */

#define PVR_TASK_NAME           "PVR_TASK"
#define SYSTEMUTIL_THREAD       "SYSTEMUTIL_THREAD"
#define PVR_TASK_STACKSIZE      "PVR_TASK_STACKSIZE"
#define PVR_TASK_PRIO           "PVR_TASK_PRIO"

typedef enum {
    BOOKED_EVENT_TIMER_ID,
    DELETED_EVENT_TIMER_ID,
    MAX_PVR_TASK_TIMERS
} PVR_TASK_TIMER_IDS;

static SYSTEMITC_API_QUEUE      f_pvr_ev_queue;
static SYSTEMUTIL_THR_Thread_t  f_pvr_task_handle = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMUTIL_CTX_Context   f_pvr_sysutil_context;

#if ((defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) && (defined ENABLE_IBSI_SUPPORT))
static void *f_res_hndl = NULL;
static SYSTEMALARM_ALARM_HANDLE f_alarm_handle[MAX_PVR_TASK_TIMERS] = {SYSTEMALARM_HANDLE_ILLEGAL};
#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
DBENGINE_API_DbContext * f_dp_pvr_sql_db_context;
static DBENGINE_API_Stmt *      f_dp_pvr_select_by_hash_stmt;

/*statement to select the asset from enc_toc.db */
static char f_dp_pvr_select_by_hash[] = " SELECT asset_size, storage_path from enc_index "
                                                  " where hash_key=:A AND media_url=:B;";


static bool pvr_enc_toc_configured = FALSE;
#else
#define PVR_CHMOD_PERMISSIONS   ((mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |(uint32_t)S_IROTH | (uint32_t)S_IXOTH ))
#define PVR_DIRECTORY_PERMISSIONS       (0x0FFFU)
#endif
#endif /* ((defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) && (defined ENABLE_IBSI_SUPPORT)) */

static void ClearSystemAlarm(uint32_t timer_id);
static void SetSystemTimer(uint32_t timeout, uint32_t user_data, uint32_t timer_id);

static SYSTEM_STATUS    PVR_SysUtilFree(void *ptr);
static int              PVRPrintMsg(char *msg);
static int              PVRPrintError(char *msg);
static void*            PVRTask(void *pdata);

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM

static void  CheckAndFreeContext(PVR_POSTER_CONTEXT **ctx);

#ifndef ENABLE_POSTER_STORAGE_IN_XTVFS
static SYSTEM_STATUS SavePosterInDiskAndUpdatePVRDB(PVR_POSTER_CONTEXT *ctx);
static STATUS PVR_CreateNewDirectory(UBYTE* new_dir_path);
static STATUS PVR_PosterStoreHandler(UBYTE *src_path, UBYTE *dest_path);
#else
static SYSTEM_STATUS SavePosterInDiskAndUpdatePVRDB(PVR_POSTER_CONTEXT *ctx, ULONG object_size, UBYTE *obj_ptr);
static SYSTEM_STATUS FetchContentPosterFromOFS(PVR_POSTER_CONTEXT *ctx);
SYSTEM_STATUS DP_PVR_PrepareStatementOnTOCDB(void);
extern STATUS Ofs_ConvertHDDtoOFSErr(LONG hdd_err);
#endif


static XSTATUS UpdateRBInstanceIDInPlannerDB(uint8_t *event_payload, uint32_t payload_size);

#ifdef ENABLE_IBSI_SUPPORT
static SYSTEM_STATUS DownloadAndUpdateMediaObjectByEncUrl(uint8_t *event_payload, uint32_t payload_size);
#ifdef CHANNEL_LOGO_IN_PVRDB
static SYSTEM_STATUS DownloadAndUpdateServiceLogo(uint8_t *event_payload, uint32_t payload_size);
#endif
static SYSTEM_STATUS UpdateTertiaryPropertiesInPVBDB(uint32_t prog_id, DP_TERTIARY_METADATA *tertiary_metadata);
static SYSTEM_STATUS FetchAndUpdateRMD(uint8_t *event_payload, uint32_t payload_size);

static void AlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data);
static void ClearAlarm(void);
static void SetTimer(uint32_t timeout, uint32_t user_data);
static void FetchContentsWithMissingPosterAndDownload(void);
static void HandlePVRModeChangeNotification(uint8_t *event_payload, uint32_t payload_size);
static void FetchMissingRMDAndUpdatePVRDB(uint32_t event, void *payload);

#else
static void  DownloadAndUpdateMediaObject(uint8_t *event_payload,
                                    uint32_t payload_size);
static SYSTEM_STATUS    ConfigureHttpServerForImagePoster(void);
static SYSTEM_STATUS    ResetHttpServerForImagePoster(void);
#ifdef ENABLE_LP64_SUPPORT
static void             SavePosterInHDDAndUpdatePVRDB(uintptr_t user_context,
                                                      API_MDM_HANDLE req_handle,
                                                      API_MDM_EVENT event,
                                                      void *payload);
#else
static void             SavePosterInHDDAndUpdatePVRDB(uint32_t user_context,
                                                      API_MDM_HANDLE req_handle,
                                                      API_MDM_EVENT event,
                                                      void *payload);

#endif
static SYSTEM_STATUS    FetchContentPoster(PVR_POSTER_CONTEXT *ctx);
#endif
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */

#ifdef ENABLE_CDVR_CACHE_SUPPORT
static void             ProcessCDVRCachePPSResponse(uint8_t *event_payload,
                                                    uint32_t payload_size);
static void             TimerTimeoutCDVRCaching(uint8_t *event_payload,
                                                uint32_t payload_size);
static void             ConnectivityStatusUpdateForCDVRCaching(uint8_t *event_payload,
                                                               uint32_t payload_size);
#endif /* ENABLE_CDVR_CACHE_SUPPORT */
static STATUS DeletePosterFolder(ULONG program_id, BOOLEAN is_final_del);
static void DeleteMedia();
static void DeletePosterDbEntries(void);

/******************************************************************************
*  Function Name : PVR_CreateQueue
******************************************************************************/
/*!
*  \brief         This function will create PVR Queue.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_CreateQueue(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    PVR_DECLARE_FUNCTION(("PVR_CreateQueue"));
    PVR_LOG_FN_ENTRY();

    sys_status = SYSTEMITC_API_Init();

    if (SYSTEMITC_OK != sys_status )
    {
        PVR_LOG_ERROR(("SYSTEMITC_Init failed satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_CreateEventQueue(&f_pvr_ev_queue)))
    {
        PVR_LOG_ERROR(("Queue creation Failed with sys_status = 0x%x", sys_status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
*  Function Name : PVR_DestroyQueue
******************************************************************************/
/*!
*  \brief         This function will destroy PVR Queue.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_DestroyQueue(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    PVR_DECLARE_FUNCTION(("PVR_DestroyQueue"));
    PVR_LOG_FN_ENTRY();

    sys_status = SYSTEMITC_API_DeleteEventQueue(&f_pvr_ev_queue);

    if (SYSTEMITC_OK != sys_status )
    {
        PVR_LOG_ERROR(("Failed to delete Queue satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_Term()))
    {
        PVR_LOG_ERROR(("SYSTEMITC_API_Term Failed sys_status = 0xs%x", sys_status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
*  Function Name : PVR_CreateTask
******************************************************************************/
/*!
*  \brief         This function will create PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_CreateTask(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    PVR_DECLARE_FUNCTION(("PVR_CreateTask"));
    PVR_LOG_FN_ENTRY();

    SYSTEMALARM_Init();

    sys_status  = SYSTEMUTIL_CTX_ContextCreate(&f_pvr_sysutil_context, PVRMalloc,
                                               PVR_SysUtilFree, PVRPrintMsg, PVRPrintError);

    if (sys_status != SYSTEMUTIL_STATUS_OK)
    {
        PVR_LOG_ERROR(("Failed to create Sys Util Ctx sys_status 0x%X", sys_status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_pvr_task_handle, PVR_CONFIG_FILE, PVR_TASK_NAME)))
    {
        PVR_LOG_ERROR(("Failed to read task configuratons sys_status 0x%x", sys_status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_Create(&f_pvr_task_handle,
        PVR_TASK_NAME, PVRTask, NULL, NULL)))
    {
        PVR_LOG_ERROR(("Failed to create task sys_status 0x%x", sys_status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
*  Function Name : PVR_DestroyTask
******************************************************************************/
/*!
*  \brief         This function will destroy PVR task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_DestroyTask(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    SYSTEMALARM_Term();

    return status;
}

/******************************************************************************
*  Function Name : PVR_PostEventToPVRTask
******************************************************************************/
/*!
*  \brief         This function will post event to PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_PostEventToPVRTask( uint32_t event, const void *payload,
    uint32_t payload_length)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;
    static uint8_t is_mdm_init_done = FALSE;

    PVR_DECLARE_FUNCTION(("PVR_PostEventToPVRTask"));
    PVR_LOG_FN_ENTRY();

    if (is_mdm_init_done == FALSE)
    {
        /* TODO: Move this to Task Init. */
        if (APIMdmInitialize() != API_MDM_STATUS_OK)
        {
            PVR_LOG_ERROR(("Failed to Initialize MDM. status:0x%x", status));
            return status;
        }
    }

    PVR_LOG_PARAMS(("event 0x%X, payload_length = %d, payload 0x%p",
        event, payload_length, payload));

#ifdef ENABLE_LP64_SUPPORT
    sys_status = SYSTEMITC_API_PostEvent(&f_pvr_ev_queue, (uintptr_t)event, payload,
        (size_t)payload_length);
#else
    sys_status = SYSTEMITC_API_PostEvent(&f_pvr_ev_queue, event, payload,
        payload_length);
#endif

    if (SYSTEMITC_OK == sys_status)
    {
        status = DP_API_STATUS_OK;
    }
    else
    {
        PVR_LOG_ERROR(("Posting event Failed with sys_status = %d", sys_status));
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : PVRTask
******************************************************************************/
/*!
*  \brief         This function will create PVR task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static void* PVRTask(void *pdata)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event = 0U;
    size_t payload_size;
#else
    uint32_t event = 0U;
    uint32_t payload_size;
#endif
    uint8_t event_payload[PVR_MAX_PAYLOAD_SIZE];
#if defined (FEATURE_VOD_DLD_SUPPORT) && defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)
    bool is_poster_dld_req_sent = false;
#endif


    PVR_DECLARE_FUNCTION(("PVR_Task"));
    PVR_LOG_FN_ENTRY();

    /* To Remove warnings */
    (void) pdata;
    status = status;

#if defined (FEATURE_VOD_DLD_SUPPORT) && defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)
    PVR_VOD_PosterDownloadInit();
#endif

    do
    {
        sys_status = SYSTEMITC_API_PendEvent(&f_pvr_ev_queue, SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != sys_status)
        {
            PVR_LOG_ERROR(("Pending on Event Failed. sys_status = 0x%X", sys_status));

            (void)sleep(2U);
            continue;
        }

        PVR_LOG_INFO1(("GOT some EVENT processing it ......"));

        payload_size = PVR_MAX_PAYLOAD_SIZE;
        sys_status = SYSTEMITC_API_ReadEvent(&f_pvr_ev_queue, &event, &event_payload,
            &payload_size);

        if (SYSTEMITC_OK == sys_status)
        {
            switch (event)
            {
#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (FEATURE_UPDATE_RB_INSTANCE_ID_IN_PLANNER_DB)
                case EMD_PLANNER_EVENT_BOOKED_PROGRAM:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_BOOKED_PROGRAM"));
#ifdef FEATURE_VOD_DLD_SUPPORT /* This should not get enabled for non IVP CA _PDL */
                    if (PVR_VOD_CheckAndRequestPosterDownload(event_payload, payload_size, &is_poster_dld_req_sent))
                    {
                        PVR_LOG_INFO1(("Vod poster dld request satus %d", is_poster_dld_req_sent));
                    }
                    else
#endif /* FEATURE_VOD_DLD_SUPPORT */
                    {
#ifdef ENABLE_IBSI_SUPPORT
                    if(DP_API_STATUS_OK != DownloadAndUpdateMediaObjectByEncUrl(event_payload, payload_size))
                    {
                        ClearAlarm();
                        SetTimer(TIMER_VALUE_TWO_MINS_IN_MS, EMD_PLANNER_EVENT_ALARM_FIRED);
                    }
#ifdef CHANNEL_LOGO_IN_PVRDB
                    if(DP_API_STATUS_OK != DownloadAndUpdateServiceLogo(event_payload, payload_size))
                    {
                        ClearAlarm();
                        SetTimer(TIMER_VALUE_TWO_MINS_IN_MS, EMD_PLANNER_EVENT_ALARM_FIRED);
                    }
#endif
                     if(DP_API_STATUS_OK != FetchAndUpdateRMD(event_payload, payload_size))
                    {
                        PVR_LOG_ERROR(("Not able to fetch rich meta data at booking time"));
                    }
#else
                        PVR_LOG_INFO1(("PVRTask: Calling DownloadAndUpdateMediaObject"));
                        DownloadAndUpdateMediaObject(event_payload, payload_size);
#endif

                    /* update the InsId property for the RB entry in planner database */
		    UpdateRBInstanceIDInPlannerDB(event_payload, payload_size);

                    }
                    status = DP_API_STATUS_OK;
                    break;

                case EMD_PLANNER_EVENT_DELETION_ALARM_FIRED:
#if defined (ENABLE_IBSI_SUPPORT)
                    DeleteMedia();
                    ClearSystemAlarm(DELETED_EVENT_TIMER_ID);
                    SetSystemTimer(TIMER_VALUE_TWO_MINS_IN_MS, EMD_PLANNER_EVENT_DELETION_ALARM_FIRED, DELETED_EVENT_TIMER_ID);
#endif /* ENABLE_IBSI_SUPPORT */
                    status = DP_API_STATUS_OK;
                    break;

                case EMD_PLANNER_EVENT_MODE_CHANGED:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_MODE_CHANGED"));
#if defined (ENABLE_IBSI_SUPPORT)
                    HandlePVRModeChangeNotification(event_payload, payload_size);
#endif
#ifdef FEATURE_VOD_DLD_SUPPORT
                    PVR_VOD_HandlePVRModeChangeNotification(event_payload, payload_size);
#endif
                    status = DP_API_STATUS_OK;
                    break;

#ifdef ENABLE_IBSI_SUPPORT
                case EMD_PLANNER_EVENT_ALARM_FIRED:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_ALARM_FIRED"));
                    FetchContentsWithMissingPosterAndDownload();
                    status = DP_API_STATUS_OK;
                    break;
                case EMD_PLANNER_EVENT_DB_COMPLETE_NOTIFICATION:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_DB_COMPLETE_NOTIFICATION"));
                        FetchMissingRMDAndUpdatePVRDB(event, event_payload);
                    break;
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                case EMD_PLANNER_EVENT_DB_COMPLETE_NOTIFICATION:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_DB event[%d]", event));

                    PVRDB_HandleDBNotification(event, event_payload);
                    status = DP_API_STATUS_OK;
                    break;
#endif /* ENABLE_IBSI_SUPPORT */
                case EMD_PLANNER_EVENT_DB_OPEN_NOTIFICATION:
                case EMD_PLANNER_EVENT_DB_CLOSE_NOTIFICATION:
                    PVRDB_HandleDBNotification(event, event_payload);
                    break;
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */

#ifdef ENABLE_CDVR_CACHE_SUPPORT
                case EMD_PLANNER_EVENT_PROCESS_CDVR_CACHE_PPS_RESPONSE:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_PROCESS_CDVR_CACHE_PPS_RESPONSE"));
                    ProcessCDVRCachePPSResponse(event_payload, payload_size);
                    status = DP_API_STATUS_OK;
                    break;

                case EMD_PLANNER_EVENT_CDVR_CACHING_TIMER_TIMEOUT:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_CDVR_CACHING_TIMER_TIMEOUT"));
                    TimerTimeoutCDVRCaching(event_payload, payload_size);
                    status = DP_API_STATUS_OK;
                    break;

                case EMD_PLANNER_EVENT_CDVR_CACHE_CONNECTIVITY_STATUS:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_CDVR_CACHE_CONNECTIVITY_STATUS"));
                    ConnectivityStatusUpdateForCDVRCaching(event_payload, payload_size);
                    status = DP_API_STATUS_OK;
                    break;
#endif /* ENABLE_CDVR_CACHE_SUPPORT */

#if defined  (FEATURE_VOD_DLD_SUPPORT) && defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)
                case EMD_PLANNER_EVENT_VOD_POSTER_DLD_COMPLETE:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_VOD_POSTER_DLD_COMPLETE"));
                    PVR_VOD_HandlePosterDldComplete(event_payload, payload_size);
                    status = DP_API_STATUS_OK;
                break;
                case EMD_PLANNER_EVENT_VOD_POSTER_DLD_WRITE:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_VOD_POSTER_DLD_WRITE"));
                    PVR_VOD_HandlePosterData(event_payload, payload_size);
                    status = DP_API_STATUS_OK;
                break;
                case EMD_PLANNER_EVENT_CONNECTIVITY_STATUS:
                    PVR_LOG_INFO1(("Got Event EMD_PLANNER_EVENT_CONNECTIVITY_STATUS"));
                    PVR_VOD_HandleConnectivityStatusNotification(event_payload, payload_size);
                    status = DP_API_STATUS_OK;
                break;
#endif
                default:
                    PVR_LOG_ERROR(("No Handler for event 0x%X", event));
                    break;
            }
        }
        else
        {
            PVR_LOG_ERROR(("Failed to read event sys_status = 0x%X", sys_status));
        }
    } while (1);

    PVR_LOG_FN_EXIT(status);
    return (void*)NULL;
}

/* TODO: Move to CMCF Memory Manager */
void* PVRMalloc(uint32_t size)
{
    return DP_Malloc(size);
}

/* TODO: Move to CMCF Memory Manager */
void PVRFree(void *ptr)
{
    if (ptr)
    DP_Free(ptr);
}

static SYSTEM_STATUS PVR_SysUtilFree(void *ptr)
{
    PVRFree(ptr);
    return(DP_API_STATUS_OK);
}

static int PVRPrintMsg(char *msg)
{
    PVR_DECLARE_FUNCTION(("PVR_PrintMsg"));
    PVR_LOG_INFO1(("%s", msg));
    return 0;
}

static int PVRPrintError(char *msg)
{
    PVR_DECLARE_FUNCTION(("PVR_PrintError"));
    PVR_LOG_ERROR(("%s", msg));
    return 0;
}

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
static SYSTEM_STATUS UpdateFieldsInPlannerDB(ULONG prog_id, PVR_PLANNER_FIELDS_TO_UPDATE *fields_to_update)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element;
    DBP_CONTENT_ELEMENT     update_content_element;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG                   prop_index = 0;

    PVR_DECLARE_FUNCTION(("UpdateFieldsInPlannerDB"));
    PVR_LOG_FN_ENTRY();

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    if ((fields_to_update->synopsis) && strnlen_s(fields_to_update->synopsis, SYNOPSIS_MAX_SIZE))
    {
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SYNOPSIS,
            fields_to_update->synopsis, strnlen_s(fields_to_update->synopsis, SYNOPSIS_MAX_SIZE), prop_index);
    }

    if ((fields_to_update->channel_name) && strnlen_s(fields_to_update->channel_name, MAX_DVB_TITLE))
    {
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CHANNEL_NAME,
            fields_to_update->channel_name, strnlen_s(fields_to_update->channel_name, MAX_DVB_TITLE), prop_index);
    }

    if ((fields_to_update->default_title) && strnlen_s(fields_to_update->default_title, MAX_DVB_TITLE))
    {
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_DEFAULT_TITLE_NAME,
            fields_to_update->default_title, strnlen_s(fields_to_update->default_title, MAX_DVB_TITLE), prop_index);
    }

    update_content_element.content_property = &update_prop;
    update_content_element.num_of_properties = prop_index;

    /* Update the db with channel name AND/OR synopsis by providing Program Id */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, (ULONG) 1);

    PVR_LOG_INFO1(("prog_id[%d] ChannelName[%s] synopsis[%s] default_title[%s] status[0x%X]",
                prog_id,
                fields_to_update->channel_name,
                fields_to_update->synopsis,
                fields_to_update->default_title,
                status));

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS UpdatePlannerDBOnNotification(void)
{
    SYSTEM_STATUS           status = DP_API_STATUS_OK;
    DBP_CONTENT_ELEMENT     filter_content      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    content_property[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    ULONG prog_id = DBP_INVALID_PROGRAM_ID;
    DVB_EVENT_REF   event_ref = {0};
    USHORT service_name_length = MAX_DVB_TITLE;
    UBYTE service_name[MAX_DVB_TITLE + 1] = {0};
    UBYTE evt_desc[SYNOPSIS_MAX_SIZE + 1];
    USHORT evt_desc_size = SYNOPSIS_MAX_SIZE;
    LOCATOR locator = {0};
    DVB_EVENT_REF *event_ref_ptr = NULL;
    PVR_PLANNER_FIELDS_TO_UPDATE planner_fields = {0};
    UBYTE default_title[MAX_DVB_TITLE + 1] = {0};
    EXTENDED_EVENT_INFO sch_event_extended_info = {0};

    PVR_DECLARE_FUNCTION(("UpdatePlannerDBOnNotification"));
    PVR_LOG_FN_ENTRY();

    do
    {
        /* If statements were not prepared previously, prepare and cache the statement handle
           for further usage.
        */
        if (f_res_hndl_by_reminder == NULL)
        {
            status = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_PLANNER,
                PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_STRATERGY_REMINDER, &f_res_hndl_by_reminder);
        }

        if ((DP_API_STATUS_OK != status) || (f_res_hndl_by_reminder == NULL))
        {
            PVR_LOG_ERROR(("Failed status[%lu]", status));
            break;
        }

        filter_content.content_property = &filter_prop[0];

        /* Fetch only Reminders */
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, 1,
            filter_content.num_of_properties);

         /* Binding filter values into prepared statement */
        if ((DP_API_STATUS_OK != (status = PVRDB_Prepared_Stmt_Bind(
                                                PVRDB_DB_TYPE_PLANNER,
                                                &filter_content,
                                                f_res_hndl_by_reminder))))
        {
            PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, f_res_hndl_by_reminder);
            f_res_hndl_by_reminder = NULL;
            PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_Bind Failed status[%lu]", status));
            break;
        }


        res_data.content_property = &content_property[0];
        content_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;

        content_property[1].pvr_property_id = EMD_PLANNER_PROP_CHANNEL_NUMBER;
        content_property[2].pvr_property_id = EMD_PLANNER_PROP_EVENT_REF;

        content_property[2].property_value.priv_value.priv_value = &event_ref;
        content_property[2].property_value.priv_value.size = sizeof(DVB_EVENT_REF);
        res_data.num_of_properties = 3;

        /* 3. Step/getting the result from Planner DB.
                      if the return status other than (DP_API_STATUS_CONTINUE) will not have result data */
        while(DP_API_STATUS_CONTINUE == (status = PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_PLANNER, f_res_hndl_by_reminder)))
        {
            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_PLANNER,
                                                                    f_res_hndl_by_reminder, &res_data))
            {
                prog_id = res_data.content_property[0].property_value.integer_value;
                event_ref_ptr = (DVB_EVENT_REF *) res_data.content_property[2].property_value.priv_value.priv_value;

                if (DBP_INVALID_PROGRAM_ID == prog_id)
                {
                    PVR_LOG_FATAL(("ERR:: Invalid Prog id from the result"));
                    continue;
                }

                /* Fetch service name from DB */
                locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                locator.loc.srv_ref.service_id = event_ref_ptr->service_id;
                locator.loc.srv_ref.transport_stream_id = event_ref_ptr->transport_stream_id;
                locator.loc.srv_ref.original_network_id = event_ref_ptr->original_network_id;

                status = LPSSERVICE_GetServiceName(&locator, &service_name, &service_name_length);

                PVR_LOG_INFO1(("LPSSERVICE_GetServiceName: status[0x%x] prog_id[%d] service_name[%s] service_name_length[%d]",
                        status, prog_id, service_name, service_name_length));

                /* Fetch synopsis from DB */
                locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
                locator.loc.evt_ref.event_id = event_ref_ptr->event_id;
                locator.loc.evt_ref.original_network_id = event_ref_ptr->original_network_id;
                locator.loc.evt_ref.service_id = event_ref_ptr->service_id;
                locator.loc.evt_ref.transport_stream_id = event_ref_ptr->transport_stream_id;

                status = DvbEimGetEventDescription(&locator, evt_desc, &evt_desc_size);
                PVR_LOG_INFO1(("DvbEimGetEventDescription: status[0x%x] prog_id[%d] evt_desc[%s] evt_desc_size[%d]",
                        status, prog_id, evt_desc, evt_desc_size));

                status = DVBEIM_GetExtendedEventInfo(&locator, &sch_event_extended_info);

                if (sch_event_extended_info.default_event_title_length > 0)
                {
                    APIStrnCpy(default_title, sch_event_extended_info.default_event_title, MAX_DVB_TITLE + 1);
                    planner_fields.default_title = default_title;
                }
                PVR_LOG_INFO1(("DVBEIM_GetExtendedEventInfo: status[0x%x] prog_id[%d] default_title[%s] default_title_length[%d]",
                        status, prog_id, default_title, sch_event_extended_info.default_event_title_length));

                planner_fields.channel_name = service_name;
                planner_fields.synopsis = evt_desc;

                UpdateFieldsInPlannerDB(prog_id, &planner_fields);

                /* Reset the data for the next step execution */
                service_name_length = MAX_DVB_TITLE;
                memset_s(service_name, MAX_DVB_TITLE, 0, MAX_DVB_TITLE);

                evt_desc_size = SYNOPSIS_MAX_SIZE;
                memset_s(evt_desc, SYNOPSIS_MAX_SIZE, 0, SYNOPSIS_MAX_SIZE);

                sch_event_extended_info.default_event_title_length = MAX_DVB_TITLE;
                memset_s(default_title, MAX_DVB_TITLE, 0, MAX_DVB_TITLE);
            }
            else
            {
                PVR_LOG_ERROR(("Failed to fetch the result!!!!"));
            }
        }

        PVRDB_Prepared_Stmt_Reset(PVRDB_DB_TYPE_PLANNER, f_res_hndl_by_reminder);
    } while(0);

    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS PVRDB_HandleDBNotification (uint32_t event, void *payload)
{
    DBC_MHSI_INFO *mhsi_info  = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION(("PVRDB_HandleDBNotification"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("event [%d]", event));

    switch (event)
    {
        case EMD_PLANNER_EVENT_DB_OPEN_NOTIFICATION:
        case EMD_PLANNER_EVENT_DB_COMPLETE_NOTIFICATION:
        {
            mhsi_info = (DBC_MHSI_INFO *) payload;

            if (mhsi_info != NULL)
            {
                status = UpdatePlannerDBOnNotification();
            }
        }
        break;

        default:
            PVR_LOG_INFO1(("Unhandled Event Notification event[%d]", event));
        break;
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}
#endif /*ENABLE_EXTENDED_MHSI_SUPPORT*/

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM

/******************************************************************************
*  Function Name : CheckAndFreeContext
******************************************************************************/
/*!
*  \brief         This function is used to Free header memory if all request has
*                 beed servered.
*  \param[in]     PVR_POSTER_CONTEXT: Context contains info about booked program
*                 and url and media object
*  \param[out]    None
*  \return        void
******************************************************************************/
static void CheckAndFreeContext(PVR_POSTER_CONTEXT **ctx)
{
    if (*ctx)
    {
        if ((*ctx)->url)
        {
            PVR_LOG_INFO2(("Freeing URL"));
            PVRFree((*ctx)->url);
        }

        PVR_LOG_INFO2(("Freeing Context"));
        PVRFree(*ctx);
        *ctx = NULL;
    }
}

#ifdef ENABLE_IBSI_SUPPORT
#ifndef ENABLE_POSTER_STORAGE_IN_XTVFS
int remove_directory(const char *path)
{
   DIR *d = opendir(path);
   size_t path_len = strlen(path);
   int r = -1;

   if (d)
   {
      struct dirent *p;

      r = 0;

      while (!r && (p=readdir(d)))
      {
          int r2 = -1;
          char *buf;
          size_t len;

          /* Skip the names "." and ".." as we don't want to recurse on them. */
          if (!strcmp(p->d_name, ".") || !strcmp(p->d_name, ".."))
          {
             continue;
          }

          len = path_len + strlen(p->d_name) + 2;
          buf = PVRMalloc(len);

          if (buf)
          {
             struct stat statbuf;

             snprintf(buf, len, "%s/%s", path, p->d_name);

             if (!stat(buf, &statbuf))
             {
                if (S_ISDIR(statbuf.st_mode))
                {
                   r2 = remove_directory(buf);
                }
                else
                {
                   r2 = unlink(buf);
                }
             }

             PVRFree(buf);
          }

          r = r2;
      }

      closedir(d);
   }

   if (!r)
   {
      r = rmdir(path);
   }

   return r;
}

/******************************************************************************
*  Function Name : UpdatePosterURLinPlannerDB
******************************************************************************/
/*!
*  \brief         This function is used to update URL of Media object in PVR DB.
*
*  \param[in]     PVR_POSTER_CONTEXT: Context contains info about booked program
*                 and url and media object
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static SYSTEM_STATUS UpdatePosterURLinPlannerDB(PVR_POSTER_CONTEXT *ctx)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element;
    DBP_CONTENT_ELEMENT     update_content_element;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop = {0};
    UBYTE                   *url_path = 0;
    LONG                    url_path_len = 0;

    PVR_DECLARE_FUNCTION(("UpdatePosterURLinPlannerDB"));
    PVR_LOG_FN_ENTRY();

    url_path_len = strlen(ctx->url) + 64; /* Extra for folder name */
    url_path = PVRMalloc(url_path_len);

    if (!url_path)
    {
        PVR_LOG_ERROR(("Failed to Allocate Memory for url_path"));
        goto Exit;
    }

    memset (url_path, 0, url_path_len);

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = ctx->prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    /* Initialize the update properties */
    if(ctx->type == MEDIA_TYPE_EVENT_POSTER){
        snprintf((char *)url_path, url_path_len, PVR_EVENT_POSTER_URL, ctx->prog_id, DEFAULT_EVENT_POSTER_FILE_NAME);
        update_prop.pvr_property_id = EMD_PLANNER_PROP_EVENT_MEDIA;
    }
    else if(ctx->type == MEDIA_TYPE_SERVICE_POSTER){
        snprintf((char *)url_path, url_path_len, PVR_EVENT_POSTER_URL, ctx->prog_id, DEFAULT_SERV_POSTER_FILE_NAME);
        update_prop.pvr_property_id = EMD_PLANNER_PROP_SERVICE_MEDIA;
    }
    update_prop.property_value.char_value.char_value = url_path;
    update_prop.property_value.char_value.length = strlen((char *)url_path);
    update_content_element.content_property = &update_prop;
    update_content_element.num_of_properties = 1;

    /* Update the Event Media by providing Program Id */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

Exit:
    PVR_LOG_INFO1(("UpdatePosterURLinPlannerDB: status:0x%x", status));
    if (url_path)
        PVRFree((void *)url_path);

    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
-*  Function Name : SavePosterInDiskAndUpdatePVRDB
-******************************************************************************/
/*!
-*  \brief         Callback function called by MDM once image is downloaded.
-*                 This function stores image in HDD and update URL
-*  \param[in]     user_context: Context passed to MDM.
-*  \param[in]     req_handle: MDM req handle.
-*  \param[in]     event: MDM.
-*  \param[in]     payload: image data and size passed by MDM.
-*  \param[out]    None
-*
-*  \return        None
-******************************************************************************/
static SYSTEM_STATUS SavePosterInDiskAndUpdatePVRDB(PVR_POSTER_CONTEXT *ctx)
{
    STATUS                  ret = ERROR;
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    UBYTE                   file_path[POSTER_FILE_PATH_LEN] = {0};
    uint32_t                prog_id;
    UBYTE                   media[POSTER_FILE_PATH_LEN] = {0};

    PVR_DECLARE_FUNCTION(("SavePosterInDiskAndUpdatePVRDB"));
    PVR_LOG_FN_ENTRY();

    if (ctx == NULL)
    {
        PVR_LOG_ERROR(("NULL ctx!!!"));
        goto Exit;
    }

    ret = PVR_CreateNewDirectory((UBYTE *)POSTER_DIR_PATH_POSTER);

    /* Create Directory where to store the posters for requested booking. */
    prog_id = ctx->prog_id;
    sprintf((char *)file_path, POSTER_DIR_PATH_FORMAT, prog_id);

    ret = PVR_CreateNewDirectory((UBYTE *)file_path);
    if (ret != OK)
    {
        PVR_LOG_ERROR(("Failed to create directory. Dir:%s. Status:%d", file_path, ret));
    }

    sprintf((char *) media, "%s%s", g_dp_configurations.enc_poster_prefix_path, ctx->url);
    PVR_LOG_INFO1(("Absolute Media URL: %s", media));

    /* Open the file in Write mode to copy the data. */
    if(ctx->type == MEDIA_TYPE_EVENT_POSTER){
        sprintf((char *)file_path, POSTER_FILE_PATH_FORMAT, prog_id, DEFAULT_EVENT_POSTER_FILE_NAME);
    }
    else if(ctx->type == MEDIA_TYPE_SERVICE_POSTER){
        sprintf((char *)file_path, POSTER_FILE_PATH_FORMAT, prog_id, DEFAULT_SERV_POSTER_FILE_NAME);
    }

    if (OK == PVR_PosterStoreHandler(media, file_path))
    {
        status = UpdatePosterURLinPlannerDB(ctx);
    }

    Exit:
    PVR_LOG_FN_EXIT(status);

    return status;
}

static STATUS PVR_PosterStoreHandler(UBYTE *src_path, UBYTE *dest_path)
{
    STATUS                      ret = ERROR;
    int                         fd_from = INVALID_FD;
    int                         fd_to = INVALID_FD;
    struct stat                 Stat = {0};
    int                         bytes_written = 0;
    char *                      ret_mem = NULL;

    PVR_DECLARE_FUNCTION(("PVR_PosterStoreHandler"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVR_PosterStoreHandler: source path = [%s], Dest path = [%s]", src_path, dest_path));

    fd_from = open(src_path, O_RDONLY);

    if (fd_from  >= 0 )
    {
        fd_to = open(dest_path, O_RDWR | O_CREAT | O_EXCL, PVR_CHMOD_PERMISSIONS);
        if(fd_to >= 0)
        {
            if (fstat(fd_from, &Stat) >= 0)
            {
                do
                {
                    ret_mem = mmap(0, Stat.st_size, PROT_READ , MAP_SHARED, fd_from, 0);

                    if (ret_mem == MAP_FAILED)
                    {
                        PVR_LOG_ERROR(("ERROR1 in MAP size %d & ret_mem= %p \n", Stat.st_size, ret_mem));
                        break;
                    }
                    else
                    {
                        bytes_written = write(fd_to, ret_mem, Stat.st_size);
                        ret = OK;
                    }
                    fsync(fd_to);

                    if (munmap(ret_mem, Stat.st_size) == -1)
                    {
                        PVR_LOG_ERROR(("Error while unmap \n "));
                        break;
                    }
                }while(0);
            }

            close(fd_to);
        }
        else
        {
            PVR_LOG_ERROR(("Poster - File open Failed fd_to=%d err %s", fd_to, strerror(errno)));
        }

        close(fd_from);
    }
    else
    {
        PVR_LOG_ERROR(("Poster - File open Failed fd_from=%d  err %s", fd_from, strerror(errno)));
    }

   return ret;
}

static STATUS PVR_CreateNewDirectory(UBYTE* new_dir_path)
{
    STATUS                  stat = ERROR;
    int fd = -1;

    PVR_DECLARE_FUNCTION("PVR_CreateNewDirectory");
    PVR_LOG_FN_ENTRY();

    if(-1 == mkdir((const char *)new_dir_path,PVR_DIRECTORY_PERMISSIONS) &&  errno != EEXIST)
    {
        PVR_LOG_ERROR(("mkdir FAILED for %s (%s)", new_dir_path, strerror(errno)));
    }
    else
    {
        fd = open(new_dir_path, O_RDONLY);
        if (-1 == fd)
        {
            PVR_LOG_ERROR(("open FAILED for %s (%s)", new_dir_path, strerror(errno)));
        }
        else if(-1 == fchmod(fd, PVR_CHMOD_PERMISSIONS))
        {
            PVR_LOG_ERROR(("fchmod FAILED for %s (%s)", new_dir_path, strerror(errno)));
        }
        else
        {
            stat = OK;
        }

        if(-1 != fd)
        {
            (void)close(fd);
        }
    }
    return(stat);
}
#else
static SYSTEM_STATUS DP_PVR_FetchFileParameters(char* media_url, char* storage_path, int* poster_url_len, int32_t* poster_size)
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;
    char* poster_ptr = NULL;

    PVR_DECLARE_FUNCTION("DP_PVR_FetchFileParameters");
    PVR_LOG_FN_ENTRY();

    do
    {
        db_status = DBENGINE_API_BindInt(
                    f_dp_pvr_select_by_hash_stmt,
                    1,
                    (int)DP_UtilsGetHash(media_url));

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            PVR_LOG_ERROR(("Binding integer %u at index %d failed. ",
                           DP_UtilsGetHash(media_url),
                           1));

            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }
        db_status = DBENGINE_API_BindText(
                        f_dp_pvr_select_by_hash_stmt,
                        2,
                        (char *)media_url,
                        (int)strlen(media_url));

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            PVR_LOG_ERROR(("Binding string %s  failed. ",
                                media_url));

            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Step(f_dp_pvr_select_by_hash_stmt);

        if (db_status == DBENGINE_API_STATUS_ROW)
        {
            (void)DBENGINE_API_ColumnInt(f_dp_pvr_select_by_hash_stmt, 0, poster_size);
            (void)DBENGINE_API_ColumnText(f_dp_pvr_select_by_hash_stmt, 1, (char **)&poster_ptr);
            (void)DBENGINE_API_ColumnBytes(f_dp_pvr_select_by_hash_stmt, 1, (int*)poster_url_len);

            memcpy(storage_path, poster_ptr, *poster_url_len);

            storage_path[*poster_url_len]= '\0';

            PVR_LOG_INFO1(("Poster URL real path:[%s], len[%d], size[%d]",
                                storage_path,
                               *poster_url_len,
                                *poster_size));
        }
        else
        {
            PVR_LOG_ERROR(("Matching row not found"));
            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        (void)DBENGINE_API_Reset(f_dp_pvr_select_by_hash_stmt); /*reset don't finalise*/

    }while(0);


    if (DP_API_STATUS_OK != ret_status)
    {
        PVR_LOG_ERROR(("Bind values Failed or matching rw not found"));
        (void)DBENGINE_API_Reset(f_dp_pvr_select_by_hash_stmt);
    }

    return ret_status;
}

/*****************************************************************************
*  Function Name : DP_ConfigureTOCDB
*****************************************************************************/
/*!
*  \brief         Opens ENC_TOC.DB and prepares statement on it.
*
*  \param[in]     sqlite_db_context
*
*  \return        Returns the status of the request.
*                 possible values are
*                 DP_API_STATUS_OK - Request executed successfully.
*                 DP_API_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
static SYSTEM_STATUS DP_PVR_ConfigureTOCDB(DBENGINE_API_DbContext ** sqlite_db_context)
{
    SYSTEM_STATUS      return_status = DP_API_STATUS_OK;
    SYSTEM_STATUS       db_status;
    char               db_file_name[IBSI_MAX_FILE_NAME_LENGTH] = {0};

    PVR_DECLARE_FUNCTION("DP_ConfigureTOCDB");
    PVR_LOG_FN_ENTRY();

   sprintf(
                (char *)db_file_name,
                "sam://%d//%s%s%s",
                MDM_SAM_ENC_CLIENT_ID,
                g_dp_configurations.enc_poster_prefix_path,
                "\\",
                ENC_TOC_DB_NAME);

    do
    {
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open (
                                                            (const char*)db_file_name,
                                                            sqlite_db_context)))
        {
            PVR_LOG_ERROR(("Open DB failed for filename: %s, dbstatus :0x%X",
                            db_file_name, db_status));

            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA journal_mode=OFF;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            PVR_LOG_ERROR(("DBENGINE_API_Exec PRAGMA failed with db error: 0x%X", db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA cache_size=100;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            PVR_LOG_ERROR(("PRAGMA cache_size set failed with db error: 0x%X", db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA synchronous=NORMAL;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            PVR_LOG_ERROR(("PRAGMA synchronous=NORMAL set failed with db error: 0x%X", db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            "PRAGMA read_uncommitted=true;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            PVR_LOG_ERROR(("PRAGMA read_uncommitted=true set failed with db error: 0x%X",db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                                    *sqlite_db_context,
                                                                    "PRAGMA locking_mode=EXCLUSIVE;",
                                                                    NULL,
                                                                    NULL,
                                                                    NULL)))
        {
            PVR_LOG_ERROR(("PRAGMA locking_mode=EXCLUSIVE set failed with db error: 0x%X",db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DP_API_STATUS_OK != (db_status = DP_PVR_PrepareStatementOnTOCDB()))
        {
            PVR_LOG_ERROR(("Prepare statement failed with db error: 0x%X",db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

    } while(false);

    return (return_status);
}

/*****************************************************************************
*  Function Name : DP_PrepareStatementOnTOCDB
*****************************************************************************/
/*!
*  \brief         Prepares the select statement on ENC_TOC.DB to be executed later.
*
*  \param[in]
*
*  \return        Returns the status of the request.
*                 possible values are
*                 DP_API_STATUS_OK - Request executed successfully.
*                 DP_API_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
SYSTEM_STATUS DP_PVR_PrepareStatementOnTOCDB(void)
{
    SYSTEM_STATUS       db_status = DP_API_STATUS_OK;
    SYSTEM_STATUS       ret_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION(("DP_PrepareStatementOnTOCDB"));

    db_status = DBENGINE_API_Prepare(
                    f_dp_pvr_sql_db_context,
                    f_dp_pvr_select_by_hash,
                    -1,
                    &f_dp_pvr_select_by_hash_stmt,
                    NULL);

    PVR_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                    f_dp_pvr_select_by_hash,
                    f_dp_pvr_select_by_hash_stmt));

    if (DBENGINE_API_STATUS_OK != db_status)
    {
       PVR_LOG_ERROR(("Preparing statement failed [%d] ",
                    db_status));

        ret_status = DP_API_STATUS_NOT_OK;
    }

    return ret_status;
}


static SYSTEM_STATUS FetchContentPosterFromOFS(PVR_POSTER_CONTEXT *ctx)
{
    SYSTEM_STATUS       sys_status = DP_API_STATUS_NOT_OK;
    int32_t             bytes_read = 0;
    XLONG               src_file_handle = SAM_INVALID_FILE_HANDLE;
    SAM_STATUS          sam_status = SAM_ERROR;
    char                storage_path[POSTER_FILE_PATH_LEN] ={0};
    int32_t             poster_url_len = 0;
    int32_t             poster_size = 0;
    UBYTE                *read_data = NULL;

    if(pvr_enc_toc_configured == FALSE)
    {
        if(DP_API_STATUS_OK != (DP_PVR_ConfigureTOCDB(&f_dp_pvr_sql_db_context)))
        {
            PVR_LOG_ERROR(("DP_PVR_ConfigureTOCDB failed"));
        }
        else
        {

            PVR_LOG_INFO1(("DP_PVR_ConfigureTOCDB Success"));
            pvr_enc_toc_configured = TRUE;
        }
    }
    if(TRUE == pvr_enc_toc_configured)
    {
        if(DP_API_STATUS_OK == DP_PVR_FetchFileParameters(ctx->url, storage_path, &poster_url_len, &poster_size))
        {
                sam_status = SAM_Open(MDM_SAM_ENC_CLIENT_ID, (XCHAR*)storage_path, SAM_MODE_READ, 0, &src_file_handle);

                if(src_file_handle != SAM_INVALID_FILE_HANDLE)
                {
                    PVR_LOG_INFO1(("FIle(%s) opened successfully",ctx->url));

                    read_data = DP_Malloc(poster_size);

                    if(read_data)
                    {
                        sam_status = SAM_Read(MDM_SAM_ENC_CLIENT_ID, src_file_handle, (XCHAR*)read_data, poster_size, (XLONG*)&bytes_read);
                    }

                    if(sam_status == SAM_OK && (bytes_read == poster_size))
                    {
                        PVR_LOG_INFO1(("FIle(%s) read successfully; number of bytes[%d]",ctx->url, bytes_read));
                        sys_status = SavePosterInDiskAndUpdatePVRDB(ctx, bytes_read, read_data);
                    }
                    if(read_data)
                    {
                        DP_Free(read_data);
                    }
                    SAM_Close(MDM_SAM_ENC_CLIENT_ID, src_file_handle);
                }
                else
                {
                    PVR_LOG_INFO1(("File opened failed"));
                }
            }
    }
    PVR_LOG_FN_EXIT(sys_status);
    return (sys_status) ;
}

/******************************************************************************
*  Function Name : UpdatePosterURLinPlannerDB
******************************************************************************/
/*!
*  \brief         This function is used to update URL of Media object in PVR DB.
*
*  \param[in]     PVR_POSTER_CONTEXT: Context contains info about booked program
*                 and url and media object
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static SYSTEM_STATUS UpdatePosterURLinPlannerDB(PVR_POSTER_CONTEXT *ctx)
{
    ULONG                   file_name_length = 0;
    UBYTE                   file_name[POSTER_FILE_PATH_LEN] = {0};
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element;
    DBP_CONTENT_ELEMENT     update_content_element;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop = {0};
    LONG                    url_path_len = 0;
    char                    *dot_ext;
    char                   * url_path = 0;

    PVR_DECLARE_FUNCTION(("UpdatePosterURLinPlannerDB"));
    PVR_LOG_FN_ENTRY();

    url_path_len = strlen(ctx->url) + 64; /* Extra for folder name */
    url_path = PVRMalloc(url_path_len);
    if (!url_path)
    {
        PVR_LOG_ERROR(("Failed to Allocate Memory for url_path"));
        goto Exit;
    }

    memset (url_path, 0, url_path_len);
    dot_ext = strchr(ctx->file_name, '.');
    file_name_length = strlen(ctx->file_name) - strlen(dot_ext);
    if(file_name_length > 8)
    {
        file_name_length = 8;
    }
    strncpy(file_name, ctx->file_name, file_name_length);

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = ctx->prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    /* Initialize the update properties */
    if(ctx->type == MEDIA_TYPE_EVENT_POSTER){
        sprintf(url_path, PVR_EVENT_POSTER_URL, PVR_EVENT_POSTER_FOLDER, ctx->prog_id, DEFAULT_EVENT_POSTER_FILE_NAME);
        update_prop.pvr_property_id = EMD_PLANNER_PROP_EVENT_MEDIA;
    }
    else if(ctx->type == MEDIA_TYPE_SERVICE_POSTER){
        sprintf(url_path, PVR_EVENT_POSTER_URL, PVR_EVENT_POSTER_FOLDER, ctx->prog_id, DEFAULT_SERV_POSTER_FILE_NAME);
        update_prop.pvr_property_id = EMD_PLANNER_PROP_SERVICE_MEDIA;
    }

    update_prop.property_value.char_value.char_value = url_path;
    update_prop.property_value.char_value.length = strlen(url_path);
    update_content_element.content_property = &update_prop;
    update_content_element.num_of_properties = 1;

    /* Update the Event Media by providing Program Id */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

Exit:
    PVR_LOG_INFO1(("UpdatePosterURLinPlannerDB: status:0x%x", status));
    if (url_path)
        PVRFree((void *)url_path);

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SavePosterInDiskAndUpdatePVRDB(PVR_POSTER_CONTEXT *ctx, ULONG object_size, UBYTE *obj_ptr)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    SAM_STATUS              sam_status = SAM_ERROR;
    char                    file_path[POSTER_FILE_PATH_LEN] = {0};
    XI64                    file_size = {{0,0}};
    LONG                    hdd_handle = SAM_INVALID_FILE_HANDLE;
    int                     bytes_written = 0;

    //create folder for recorded contents based on prog id
    // store the data
    PVR_DECLARE_FUNCTION(("SavePosterInDiskAndUpdatePVRDB"));
    PVR_LOG_FN_ENTRY();

    do
    {
        if (ctx == NULL || obj_ptr == NULL)
        {
            PVR_LOG_ERROR(("NULL ctx!!!"));
            break;
        }

        sam_status = SAM_MkDir(MDM_SAM_ENC_CLIENT_ID, (BYTE *)PVR_EVENT_POSTER_FOLDER);
        if((SAM_OK != sam_status) && (SAM_ALREADY_EXIST != sam_status))
        {
            PVR_LOG_ERROR(("SAM_MkDir failed"));
            break;
        }
        sprintf((char *)file_path,"%s\\%d", PVR_EVENT_POSTER_FOLDER, ctx->prog_id);
        sam_status = SAM_MkDir(MDM_SAM_ENC_CLIENT_ID, (BYTE *)file_path);

        if((SAM_OK != sam_status) && ( SAM_ALREADY_EXIST != sam_status))
        {
            PVR_LOG_ERROR(("SAM_MkDir failed for progid:%d ",ctx->prog_id));
            break;
        }

        if(ctx->type == MEDIA_TYPE_EVENT_POSTER){
            sprintf(file_path,"%s\\%d\\%s", PVR_EVENT_POSTER_FOLDER, ctx->prog_id,DEFAULT_EVENT_POSTER_FILE_NAME);
        }
        else if(ctx->type == MEDIA_TYPE_SERVICE_POSTER){
            sprintf(file_path,"%s\\%d\\%s", PVR_EVENT_POSTER_FOLDER, ctx->prog_id,DEFAULT_SERV_POSTER_FILE_NAME);
        }

        sam_status = SAM_Open(MDM_SAM_ENC_CLIENT_ID, (BYTE *)file_path, SAM_MODE_DFS|SAM_MODE_CREATE|SAM_MODE_RDWR, &file_size, &hdd_handle);
        if (SAM_INVALID_FILE_HANDLE == hdd_handle)
        {
            PVR_LOG_ERROR(("SAM_Open failed for %s with ofs_status:%d",file_path, Ofs_ConvertHDDtoOFSErr(sam_status)));
            break;
        }

        sam_status =   SAM_Write(MDM_SAM_ENC_CLIENT_ID, (LONG)hdd_handle, (BYTE *)obj_ptr,
                                           (LONG)object_size,
                                           (LONG *)&bytes_written);
        if(OK != sam_status)
        {
            PVR_LOG_ERROR(("Failed to Write Data status:%d \n", Ofs_ConvertHDDtoOFSErr(sam_status)));
            MDM_ENC_API_Initiate_HouseKeeping();
            break;
        }
        sam_status = SAM_Close(MDM_SAM_ENC_CLIENT_ID,hdd_handle);

        if(OK != sam_status)
        {
            PVR_LOG_ERROR(("Failed to Close"));
            break;

        }

        status = UpdatePosterURLinPlannerDB(ctx);

    }while(FALSE);

    PVR_LOG_FN_EXIT(status);

    return status;
}
#endif /* ENABLE_POSTER_STORAGE_IN_XTVFS */
#endif /* ENABLE_IBSI_SUPPORT */

static XSTATUS setInstanceIDProperty(uint32_t prog_id, LOCATOR *event_loc)
{
    XSTATUS xstatus = XSTATUS_OK;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop[1];
    USHORT instanceID_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
    UBYTE instanceID[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    PVR_DECLARE_FUNCTION(("setContentInstanceIDProperty"));
    PVR_LOG_FN_ENTRY();

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    /* Initialize the update properties */
    instanceID_len = sprintf((char *)instanceID, "dvb://%hu.%hu.%hu;%hu", (event_loc->loc.evt_ref.original_network_id),
                                 (event_loc->loc.evt_ref.transport_stream_id),
                                 (event_loc->loc.evt_ref.service_id),
                                 (event_loc->loc.evt_ref.event_id));
    instanceID_len +=1;
    PVR_LOG_INFO1(("Instance ID [%s] to be updated",instanceID));

    DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_INSTANCE_ID,
            instanceID, instanceID_len, update_content_element.num_of_properties );
    update_content_element.content_property = &update_prop[0];

    /* Update the Instance id by providing Program Id */
    xstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

    PVR_LOG_INFO1(("setContentInstanceIDProperty: status:0x%x", xstatus));

    return xstatus;
}

static XSTATUS UpdateRBInstanceIDInPlannerDB(uint8_t *event_payload, uint32_t payload_size)
{
    XSTATUS                     xstatus = XSTATUS_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[2] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    ULONG                       offset = 0;
    LOCATOR                     event_loc = {0};
    uint32_t                    prog_id = 0;
    ULONG                       is_review_buffer = (ULONG)XFALSE;

    PVR_DECLARE_FUNCTION(("UpdateRBInstanceIDInPlannerDB"));
    PVR_LOG_FN_ENTRY();

    prog_id = *((uint32_t *)event_payload);
    PVR_LOG_INFO1(("Program_Id: %d", prog_id));

    do
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the result properties */
        content_result.content_res_props = &ppvr_result_prop[0];

        /* Initialize the filter properties */
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);
        content_request.filter_content.content_property = &ppvr_property[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Fetch scheduled Event's Quadruplet. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_EVENT_REF, content_request.content_req_prop.num_props);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(content_result.content_res_props,
            &event_loc.loc.evt_ref, sizeof(DVB_EVENT_REF), offset);

        /* Fetch Review buffer prop. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_IS_REVIEW_BUFFER, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &is_review_buffer, offset);

        if (DP_API_STATUS_OK != DBP_GetContent(&content_request, &content_result))
        {
            PVR_LOG_ERROR(("Failed to get booked content details."));
            xstatus = XSTATUS_ERROR;
            break;
        }

        PVR_LOG_INFO1(("Content details for the give prog-id: Event ref [NW_ID %d: TS_ID %d: SER_ID %d: EVT_ID %d] & IsRB [%d] ",
                       event_loc.loc.evt_ref.original_network_id,
                       event_loc.loc.evt_ref.transport_stream_id,
                       event_loc.loc.evt_ref.service_id,
                       event_loc.loc.evt_ref.event_id,
                       is_review_buffer));

        /* update InsID from event locator for RB*/
        if (is_review_buffer == XTRUE )
        {
            xstatus = setInstanceIDProperty (prog_id, &event_loc);
        }
    } while (0);

    PVR_LOG_INFO1(("UpdateRBInstanceIDInPlannerDB: status:0x%x", xstatus));

    PVR_LOG_FN_EXIT(status);
    return xstatus;
}

#ifdef ENABLE_IBSI_SUPPORT
static void AlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data)
{
    PVR_DECLARE_FUNCTION(("AlarmCallback"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("Callback recieved for alarm with userdata: [%x]\n", user_data));
    PVR_PostEventToPVRTask(user_data, &user_data, sizeof(user_data));
}

static void ClearSystemAlarm(uint32_t timer_id)
{
    SYSTEM_STATUS sysalarm_status = SYSTEMALARM_STATUS_FAILED;

    PVR_DECLARE_FUNCTION(("ClearAlarm"));
    PVR_LOG_FN_ENTRY();

    if (f_alarm_handle[timer_id] != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        PVR_LOG_INFO1(("Clearing alarm"));
        sysalarm_status = SYSTEMALARM_Cancel(f_alarm_handle[timer_id]);
        PVR_LOG_INFO1(("Return status: [%x]", sysalarm_status));
        f_alarm_handle[timer_id] = SYSTEMALARM_HANDLE_ILLEGAL;
    }
}

static void ClearAlarm()
{
    ClearSystemAlarm(BOOKED_EVENT_TIMER_ID);
}

static void SetSystemTimer(uint32_t timeout, uint32_t user_data, uint32_t timer_id)
{
    SYSTEMALARM_ALARM_INFO alarm_info = {{{0,0,0, NULL}},0};
    SYSTEMALARM_ALARM_HANDLE alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    SYSTEM_STATUS sysalarm_status = SYSTEMALARM_STATUS_FAILED;

    PVR_DECLARE_FUNCTION(("SetTimer"));
    PVR_LOG_FN_ENTRY();

    if (0 != timeout && (timer_id < MAX_PVR_TASK_TIMERS))
    {
        alarm_info.is_absolute = (bool)FALSE;
        alarm_info.alarm_data.rel_info.is_repeating = (bool)FALSE;
        alarm_info.alarm_data.rel_info.timeout = timeout;
        alarm_info.alarm_data.rel_info.user_data = user_data;
        alarm_info.alarm_data.rel_info.callback = AlarmCallback;

        sysalarm_status = SYSTEMALARM_Set(&alarm_info, &alarm_handle);
        if (SYSTEMALARM_STATUS_OK == sysalarm_status)
        {
            PVR_LOG_INFO1(("Alarm successful started for [%u] millisecs", timeout));
            PVR_LOG_INFO1(("SetTimer: Alarm successful started for [%u] millisecs \n", timeout));
            f_alarm_handle[timer_id] = alarm_handle;
        }
        else
        {
            PVR_LOG_ERROR(("Setting alarm failed with reason: [%x]", sysalarm_status));
            f_alarm_handle[timer_id] = SYSTEMALARM_HANDLE_ILLEGAL;
        }
    }
}

static void SetTimer(uint32_t timeout, uint32_t user_data)
{
    SetSystemTimer(timeout, user_data, BOOKED_EVENT_TIMER_ID);
}

static void DeletePosterDbEntries(void)
{
    const char *del_query = "DELETE FROM POSTER";

    DVR_SYSTEM_MODE mode                            = DVR_SYSTEM_MODE_NONE;
    ULONG           cnt                             = 0;
    sqlite3         *db_handle                      = NULL;
    UBYTE           *err                            = 0;

    PVR_DECLARE_FUNCTION("DeletePosterDbEntries");
    if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE))
    {
        PVR_LOG_FATAL(("DeletePosterDbEntries:Delete DB Lock failed"));
    }
    else
    {
        mode = DBP_GetCurrentSystemMode();
        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if ((PVRDB_INDEX_BACKUP == cnt) && (DVR_SYSTEM_MODE_LIVE == mode))
            {
                PVR_LOG_INFO1(("In LIVE mode. Backup db is ignored"));
                break;
            }

            db_handle = DP_DB_GetDBHandle(PVRDB_DB_TYPE_PLANNER, mode, cnt);
            if (NULL == db_handle)
            {
                PVR_LOG_FATAL(("DB file handle is unavailable"));
                break;
            }

            sqlite3_exec(db_handle, (char *)del_query, (void *)NULL, NULL, (char **)&err);
            PVR_LOG_INFO1(("sqlite3_exec: sql_query[%s] Err[%s]", del_query, ((err)?err:"NULL")));

            if (err != NULL)
            {
                sqlite3_free(err);
            }
        }

        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE);
    }
    return;
}

static void DeleteMedia()
{
    const char *select_query = "SELECT * FROM POSTER";
    PVRDB_SQL_HANDLE *pvrdb_sql_handle = NULL;
    sqlite3_stmt *stmt = NULL;
    int sqlite3_ret = 0;
    ULONG prog_id = 0, first_prog_id = 0, row_count = 0;

    do {
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_POSTER,
                                                DBP_GetCurrentSystemMode());

        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
           return;
        }

        sqlite3_ret = DP_SQLITE3_PREPARE_V2(pvrdb_sql_handle->db_read_handle, select_query, -1, &stmt, NULL);
        if (sqlite3_ret != SQLITE_OK) {
            break;
        }

        while ((sqlite3_ret = sqlite3_step(stmt)) == SQLITE_ROW) {

            prog_id = sqlite3_column_int (stmt, 0);
            /* To remove 1st row directory at last with directory enumeration functionality */
            if (row_count == 0)
            {
                first_prog_id = prog_id;
                row_count++;
            }
            else
            {
                /* Removing directory without enumeration */
                DeletePosterFolder(prog_id, FALSE);
            }
        }

        if (row_count > 0)
        {
            /* Removing directory with enumeration operation */
            DeletePosterFolder(first_prog_id, TRUE);
        }
        sqlite3_finalize(stmt);
    } while(0);

    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_POSTER, pvrdb_sql_handle);
    DeletePosterDbEntries();
}

static STATUS DeletePosterFolder(ULONG program_id, BOOLEAN is_final_del)
{
    char mstring[PVR_DB_MEDIA_OBJECT_LEN]  = {0} ;

    STATUS ofs_status = ERROR;
#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
    SAM_STATUS              sam_status = SAM_ERROR;
#endif

    PVR_DECLARE_FUNCTION("DeletePosterFolder");

    do
    {
#ifndef ENABLE_POSTER_STORAGE_IN_XTVFS
        sprintf((char *)mstring, POSTER_DIR_PATH_FORMAT, program_id);

        if(0 == remove_directory((const char *)mstring))
        {
            PVR_LOG_INFO2(("Planner posters:%s removed ",mstring));
        }
        else
        {
            PVR_LOG_ERROR(("Failed to remove the planner posters:%s ",mstring));
        }
#else
        sprintf((char *)mstring, "%s\\%u", PVR_EVENT_POSTER_FOLDER, program_id);

        if (is_final_del)
        {
            sam_status = SAM_RmDir(MDM_SAM_ENC_CLIENT_ID ,(BYTE *)mstring);
        }
        else
        {
            sam_status = SAM_RmDirOnly(MDM_SAM_ENC_CLIENT_ID ,(BYTE *)mstring);
        }
        ofs_status = Ofs_ConvertHDDtoOFSErr(sam_status);

#endif

    }while(0);

    return ofs_status;
}
static void FetchMissingRMDAndUpdatePVRDB(uint32_t event, void *payload)
{
    DBC_IBSI_INFO *ibsi_info  = {0};
    SYSTEM_STATUS           status = DP_API_STATUS_OK;
    DBP_CONTENT_ELEMENT     filter_content      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    ULONG prog_id = DBP_INVALID_PROGRAM_ID;
    uint32_t start_date_time = 0;
    uint32_t end_date_time = 0;
    XBOOL is_hdd_active = XFALSE;

    PVR_DECLARE_FUNCTION(("FetchMissingRMDAndUpdatePVRDB"));
    PVR_LOG_FN_ENTRY();

    do
    {
        ibsi_info = (DBC_IBSI_INFO *)payload;

        if (ibsi_info->dir_db_type !=  IBSI_DIR_DB_RMD)
        {
            PVR_LOG_INFO1(("Not an RMD schedule complete notification"));
            break;
        }
        /* Check if hard disk is active */
        DBP_GetStorageState(&is_hdd_active);

        if (!is_hdd_active)
        {
            PVR_LOG_INFO1(("HDD is not active"));
            break;
        }

        /* If statements were not prepared previously, prepare and cache the statement handle
           for further usage.
         */
        if (f_res_hndl == NULL)
        {
            status = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_PLANNER,
                PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_NO_MEDIA_INFO_STORED, &f_res_hndl);
        }

        if ((DP_API_STATUS_OK != status) || (f_res_hndl == NULL))
        {
            PVR_LOG_ERROR(("Failed status[%lu]", status));
            break;
        }
        if(DP_API_STATUS_OK == DB_DIR_GetDateTimeUsingSegmentNumber(DIRECTORY_DB_USAGE_TYPE_RMD_DB, 0,&start_date_time, &end_date_time))
        {

            PVR_LOG_INFO1(("ENC Segment starttime:%d end_date_time:%d",start_date_time,end_date_time));
           /* Link the properties */
           filter_content.content_property = &filter_prop[0];

           DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_EVENT_START_TIME, start_date_time,
               filter_content.num_of_properties);


            /* Binding filter values into prepared statement */
           if ((DP_API_STATUS_OK != (status = PVRDB_Prepared_Stmt_Bind(
                                                   PVRDB_DB_TYPE_PLANNER,
                                                   &filter_content,
                                                   f_res_hndl))))
           {
               PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, f_res_hndl);
               f_res_hndl = NULL;
               PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_Bind Failed status[%lu]", status));
               break;
           }
        }
        else
        {
            /* Without RMD Directory DB no need to proceed further */
           PVR_LOG_ERROR(("DB_DIR_GetDateTimeUsingSegmentNumber Failed "));
           break;
        }

        res_data.content_property       = &content_property[0];
        content_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;

        res_data.num_of_properties      = 1;

        /* 3. Step/getting the result from Planner DB.
                      if the return status other than (DP_API_STATUS_CONTINUE) will not have result data */
        while(DP_API_STATUS_CONTINUE == (status = PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_PLANNER, f_res_hndl)))
        {

            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_PLANNER,
                                                                    f_res_hndl, &res_data))
            {
                prog_id = res_data.content_property[0].property_value.integer_value;
                 if (DBP_INVALID_PROGRAM_ID == prog_id)
                {
                    PVR_LOG_FATAL(("ERR:: Invalid Prog id from the result"));
                    break;
                }

                if( DP_API_STATUS_OK != FetchAndUpdateRMD((uint8_t *)&prog_id, sizeof(prog_id)))
                {
                    PVR_LOG_INFO1(("RMD strings not copied for  prog_id: [%d]  \n", prog_id));
                }

                /* Resetting back again for next query */
                content_property[0].pvr_property_id                 = EMD_PLANNER_PROP_PROGRAMID;
                content_property[0].property_value.integer_value    = DBP_INVALID_PROGRAM_ID;

            }
            else
            {
                PVR_LOG_ERROR(("Failed to fetch the result!!!!"));
            }
        }
        PVRDB_Prepared_Stmt_Reset(PVRDB_DB_TYPE_PLANNER, f_res_hndl);
    } while(0);

}


static void FetchContentsWithMissingPosterAndDownload()
{
    SYSTEM_STATUS           status = DP_API_STATUS_OK;
    XBOOL                   set_alarm = XFALSE;
    DBP_CONTENT_ELEMENT     filter_content      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    content_property[5] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     res_data = INITIALIZE_DBP_CONTENT_ELEMENT;
    ULONG prog_id = DBP_INVALID_PROGRAM_ID;
    ULONG evt_start_time = 0;
    ULONG earliest_end_time = DBP_ILLEGAL_LONG_VALUE;
    ULONG next_alarm_interval = 0;
    ULONG calculated_interval = 0;
    uint32_t start_date_time = 0;
    uint32_t end_date_time = 0;
    SYSTEMTIME_TIMEDATE current_time = 0;
    XBOOL poster_copy_failed = XFALSE;
    ULONG duration = 0;
    XBOOL is_hdd_active = XFALSE;
    unsigned char *poster_url = NULL;
#ifdef CHANNEL_LOGO_IN_PVRDB
    unsigned char *logo_url = NULL;
#endif

    PVR_DECLARE_FUNCTION(("FetchContentsWithMissingPosterAndDownload"));
    PVR_LOG_FN_ENTRY();

    do
    {
        /* Clear the timer before starting any operation. */
        ClearAlarm();

        /* Check if hard disk is active */
        DBP_GetStorageState(&is_hdd_active);

        if (!is_hdd_active)
        {
            PVR_LOG_INFO2(("HDD is not active"));
            set_alarm = XTRUE;
            break;
        }

        /* If statements were not prepared previously, prepare and cache the statement handle
           for further usage.
         */
        if (f_res_hndl == NULL)
        {
            status = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_PLANNER,
                PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_NO_MEDIA_INFO_STORED, &f_res_hndl);
        }

        if ((DP_API_STATUS_OK != status) || (f_res_hndl == NULL))
        {
            PVR_LOG_ERROR(("Failed status[%lu]", status));
            set_alarm = XTRUE;
            break;
        }
        if(DP_API_STATUS_OK == DB_DIR_GetDateTimeUsingSegmentNumber(DIRECTORY_DB_USAGE_TYPE_ENC, 0,&start_date_time, &end_date_time))
        {
            PVR_LOG_INFO2(("ENC Segment starttime:%d end_date_time:%d ", start_date_time, end_date_time));

            /* Link the properties */
            filter_content.content_property = &filter_prop[0];

            DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_EVENT_START_TIME, start_date_time,
                filter_content.num_of_properties);

             /* Binding filter values into prepared statement */
            if ((DP_API_STATUS_OK != (status = PVRDB_Prepared_Stmt_Bind(
                                                    PVRDB_DB_TYPE_PLANNER,
                                                    &filter_content,
                                                    f_res_hndl))))
            {
                PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, f_res_hndl);
                f_res_hndl = NULL;
                PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_Bind Failed status[%lu]", status));
                set_alarm = XTRUE;
                break;
            }
        }
        else
        {
            /* Without RMD Directory DB no need to proceed further */
           PVR_LOG_ERROR(("DB_DIR_GetDateTimeUsingSegmentNumber Failed "));
           break;
        }
        res_data.content_property       = &content_property[0];

        content_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        content_property[1].pvr_property_id = EMD_PLANNER_PROP_EVENT_START_TIME;
        content_property[2].pvr_property_id = EMD_PLANNER_PROP_DURATION;
        content_property[3].pvr_property_id = EMD_PLANNER_PROP_EVENT_MEDIA;
        content_property[4].pvr_property_id = EMD_PLANNER_PROP_SERVICE_MEDIA;

        res_data.num_of_properties      = 5;

        /* 3. Step/getting the result from Planner DB.
                      if the return status other than (DP_API_STATUS_CONTINUE) will not have result data */
        while(DP_API_STATUS_CONTINUE == (status = PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_PLANNER, f_res_hndl)))
        {
            poster_url = (unsigned char *)PVRMalloc(PVR_DB_MEDIA_OBJECT_LEN);
            if (!poster_url)
            {
                PVR_LOG_ERROR(("Failed to Allocate Memory to get Poster url."));
                break;
            }
#ifdef CHANNEL_LOGO_IN_PVRDB
            logo_url = (unsigned char *)PVRMalloc(PVR_DB_MEDIA_OBJECT_LEN);
            if (!logo_url)
            {
                if (poster_url)
                {
                    PVRFree(poster_url);
                }
                PVR_LOG_ERROR(("Failed to Allocate Memory to get Service Logo url."));
                break;
            }
#endif
            res_data.content_property[3].property_value.char_value.char_value = poster_url;
            res_data.content_property[3].property_value.char_value.length = PVR_DB_MEDIA_OBJECT_LEN;
#ifdef CHANNEL_LOGO_IN_PVRDB
            res_data.content_property[4].property_value.char_value.char_value = logo_url;
            res_data.content_property[4].property_value.char_value.length = PVR_DB_MEDIA_OBJECT_LEN;
#endif
            if (DP_API_STATUS_OK == PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_PLANNER,
                                                                    f_res_hndl, &res_data))
            {
                prog_id = res_data.content_property[0].property_value.integer_value;

                if (DBP_INVALID_PROGRAM_ID == prog_id)
                {
                    PVR_LOG_FATAL(("ERR:: Invalid Prog id from the result"));
                    set_alarm = XTRUE;
                    break;
                }
                if(strlen(poster_url) == 0)
                {
                    if( DP_API_STATUS_OK != DownloadAndUpdateMediaObjectByEncUrl((uint8_t *)&prog_id, sizeof(prog_id)))
                    {
                        set_alarm = XTRUE;
                    }
                    else
                    {
                        PVR_LOG_INFO1((" Poster copied for  prog_id: [%d]  \n", prog_id));
                    }
                }
#ifdef CHANNEL_LOGO_IN_PVRDB
                if(strlen(logo_url) == NULL)
                {
                    if( DP_API_STATUS_OK != DownloadAndUpdateServiceLogo((uint8_t *)&prog_id, sizeof(prog_id)))
                    {
                        set_alarm = XTRUE;
                    }
                    else
                    {
                        PVR_LOG_INFO1((" Service Logo copied for  prog_id: [%d]  \n", prog_id));
                    }
                }
#endif
                if (set_alarm == XTRUE)
                {
                    /* store the end time of the first failed event for reference to calculate next trigger time */
                    if( DBP_ILLEGAL_LONG_VALUE == earliest_end_time )
                    {
                        evt_start_time = res_data.content_property[1].property_value.integer_value;
                        duration = res_data.content_property[2].property_value.integer_value;
                        duration /= NUMBER_OF_MILLISECONDS_PER_SEC;

                        earliest_end_time = evt_start_time + duration;
                    }

                    PVR_LOG_INFO1((" Fetch failed for prog_id: [%d] start_time: [%u] duration in sec [%d]  \n", prog_id, evt_start_time, duration));
                    PVR_LOG_INFO1((" Calculated eaerliest end time [%lu] \n", earliest_end_time));
                }

                /* Resetting back again for next query */
                content_property[0].pvr_property_id                 = EMD_PLANNER_PROP_PROGRAMID;
                content_property[0].property_value.integer_value    = DBP_INVALID_PROGRAM_ID;

                content_property[1].pvr_property_id                 = EMD_PLANNER_PROP_EVENT_START_TIME;
                content_property[1].property_value.integer_value    = 0;

                content_property[2].pvr_property_id                 = EMD_PLANNER_PROP_DURATION;
                content_property[2].property_value.integer_value    = 0;
            }
            else
            {
                PVR_LOG_ERROR(("Failed to fetch the result!!!!"));
                set_alarm = XTRUE;
            }

            content_property[3].pvr_property_id                         = EMD_PLANNER_PROP_EVENT_MEDIA;
            content_property[3].property_value.char_value.char_value    = NULL;

            content_property[4].pvr_property_id                         = EMD_PLANNER_PROP_SERVICE_MEDIA;
            content_property[4].property_value.char_value.char_value    = NULL;

            if (poster_url)
            {
                PVRFree(poster_url);
            }
#ifdef CHANNEL_LOGO_IN_PVRDB
            if (logo_url)
            {
                PVRFree(logo_url);
            }
#endif
        }

        /* To handle if PVRDB_Prepared_Stmt_Step returned an error */
        if((DP_API_STATUS_OK != status))
        {
            set_alarm = XTRUE;
        }

        PVRDB_Prepared_Stmt_Reset(PVRDB_DB_TYPE_PLANNER, f_res_hndl);
    } while(0);

    if ( XTRUE == set_alarm )
    {
        status = SYSTEMTIME_GetTime(&current_time);

        if((SYSTEMTIME_STATUS_OK == status) && (DBP_ILLEGAL_LONG_VALUE != earliest_end_time))
        {
            PVR_LOG_INFO1(("Current time fetched: [%lu] ", current_time));
            /* Logic for re-starting the timer should be kept here. */
            /* next_alarm_interval = lesser value between (time_for_first_event_to_end / 2) AND TIMER_VALUE_TWO_MINS_IN_MS. */
            /* Lower limit TIMER_VALUE_THREE_MINS_IN_MS maintained to avoid hogging CPU in case of posters not available for long time.*/
            calculated_interval = ((earliest_end_time - current_time) / 2) * NUMBER_OF_MILLISECONDS_PER_SEC;
            next_alarm_interval = ( calculated_interval < TIMER_VALUE_TWO_MINS_IN_MS )?
                (calculated_interval > TIMER_VALUE_ONE_MIN_IN_MS ? calculated_interval : TIMER_VALUE_TWO_MINS_IN_MS) : TIMER_VALUE_TWO_MINS_IN_MS;
        }
        else
        {
            /* fetching system time failed. Hence can't use any logic.*/
            next_alarm_interval = TIMER_VALUE_TWO_MINS_IN_MS;
        }
        SetTimer(next_alarm_interval, EMD_PLANNER_EVENT_ALARM_FIRED);
    }
}

static void HandlePVRModeChangeNotification(uint8_t *event_payload, uint32_t payload_size)
{
    DVR_SYSTEM_MODE new_mode = DVR_SYSTEM_MODE_NONE;

    PVR_DECLARE_FUNCTION(("HandlePVRModeChangeNotification"));
    PVR_LOG_FN_ENTRY();

    if (event_payload != NULL)
    {
        new_mode = *((DVR_SYSTEM_MODE *)event_payload);
    }

    PVR_LOG_INFO1(("HandlePVRModeChangeNotification: new_mode: [%d]", new_mode));

    if (new_mode == DVR_SYSTEM_MODE_PVR)
    {
        PVR_LOG_INFO1(("System Moved to PVR Mode!!!"));

        /* Start back ground routine to fetch & copy posters for planner events missing media info.
            done for US54789: Store event poster for booked content (When ENC db not available at booking time.)*/
        SetTimer(TIMER_VALUE_TWO_MINS_IN_MS, EMD_PLANNER_EVENT_ALARM_FIRED);
        SetSystemTimer(TIMER_VALUE_THREE_MINS_IN_MS, EMD_PLANNER_EVENT_DELETION_ALARM_FIRED, DELETED_EVENT_TIMER_ID);
    }
    else
    {
        PVR_LOG_INFO1(("System Moved to Zapper Mode!!!"));
        ClearAlarm();

        /* Destroy the result handle. */
        if (f_res_hndl != NULL)
        {
            PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, f_res_hndl);
            f_res_hndl = NULL;
        }
    }
}

static SYSTEM_STATUS UpdateTertiaryPropertiesInPVBDB(uint32_t prog_id, DP_TERTIARY_METADATA *tertiary_metadata)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG           prop_index = 0;

    PVR_DECLARE_FUNCTION(("UpdateTertiaryPropertiesInPVBDB"));
    PVR_LOG_FN_ENTRY();

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    /* Initialize the update properties */
    if (tertiary_metadata->production_year)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_YEAROFRELEASE, tertiary_metadata->production_year,prop_index);
    }
    if (tertiary_metadata->episode_number)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_EPISODE_NUMBER, tertiary_metadata->episode_number,prop_index);
    }
    if (tertiary_metadata->season_number)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_SEASON_NUMBER, tertiary_metadata->season_number,prop_index);
    }

    update_content_element.content_property = &update_prop;
    update_content_element.num_of_properties = prop_index;

    /* Update the Event Media by providing Program Id */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

    PVR_LOG_INFO1(("UpdateTertiaryPropertiesInPVBDB: status:0x%x", status));

    PVR_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS FetchAndUpdateRMD(uint8_t *event_payload, uint32_t payload_size)
{
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[3] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[3] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_PROPERTY    update_prop[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DP_RICH_METADATA_STRING rich_metadata = {0};
    SYSTEM_STATUS      sys_status = DP_API_STATUS_NOT_OK;
    ULONG              offset = 0;
    ULONG              evt_start_time = 0;
    ULONG              evt_duration = 0;
    ULONG              evt_end_time = 0;
    ULONG              content_id = 0;
    ULONG               prog_id = 0;
    ULONG               prop_index = 0;

    PVR_DECLARE_FUNCTION(("FetchAndUpdateRMD"));
    PVR_LOG_FN_ENTRY();

    prog_id = *((uint32_t *)event_payload);
    PVR_LOG_INFO1(("Program_Id: %d", prog_id));

    do
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the result properties */
        content_result.content_res_props = &ppvr_result_prop[0];

        /* Initialize the filter properties */
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);
        content_request.filter_content.content_property = &ppvr_property[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Fetch Event's schedule start time. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_EVENT_START_TIME, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &evt_start_time, offset);

        /* Fetch Event's duration. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_DURATION, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &evt_duration, offset);

        /* Fetch scheduled Event's content_id. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_RMD_CONTENT_ID, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &content_id, offset);

        sys_status = DBP_GetContent(&content_request, &content_result);

        if (DP_API_STATUS_OK != sys_status)
        {
            PVR_LOG_ERROR(("Failed to get booked content details."));
            break;
        }

        PVR_LOG_INFO1(("Fetched content id:  %d ", content_id ));


        evt_duration /= NUMBER_OF_MILLISECONDS_PER_SEC;
        PVR_LOG_INFO1(("Fetched content details: event start time: [%lu] evt_duration: [%lu] ", evt_start_time, evt_duration));

        evt_end_time = evt_start_time + evt_duration;

        /* Fetch the Rich meta data. */
        sys_status = PVRDB_GetRichMetadata(content_id, evt_start_time,evt_end_time, &rich_metadata);

        if (sys_status != DP_API_STATUS_OK)
        {
            PVR_LOG_ERROR(("Failed to get booked content's rich meta data."));

            sys_status = DP_API_STATUS_NOT_OK;
            break;
        }


        filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        filter_prop.property_value.integer_value = prog_id;
        filter_content_element.num_of_properties = 1;
        filter_content_element.content_property = &filter_prop;

        if(strlen(rich_metadata.long_synopsis))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_LONG_SYNOPSIS,
                rich_metadata.long_synopsis, strlen(rich_metadata.long_synopsis), prop_index);
        }
        if((rich_metadata.cast_name) && strlen(rich_metadata.cast_name))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_ACTORS,
                rich_metadata.cast_name, strlen(rich_metadata.cast_name), prop_index);
        }
        if((rich_metadata.director_name) && strlen(rich_metadata.director_name))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_DIRECTORS,
                rich_metadata.director_name, strlen(rich_metadata.director_name), prop_index);
        }
        update_content_element.content_property = &update_prop;
        update_content_element.num_of_properties = prop_index;

        sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

        if (!(strlen(rich_metadata.long_synopsis)) || !(rich_metadata.cast_name)
           || !(rich_metadata.director_name) || (sys_status != DP_API_STATUS_OK))
        {
            PVR_LOG_ERROR(("Failed to get booked content's all meta data info"));
            sys_status = DP_API_STATUS_NOT_OK;
        }

        if(rich_metadata.cast_name)
        {
            PVRFree(rich_metadata.cast_name);
        }
        if(rich_metadata.director_name)
        {
            PVRFree(rich_metadata.director_name);
        }
    }  while(0);

    return sys_status;
}

#ifdef CHANNEL_LOGO_IN_PVRDB
static SYSTEM_STATUS DownloadAndUpdateServiceLogo(uint8_t *event_payload, uint32_t payload_size)
{
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[3] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[3] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    UBYTE              media[PVR_DB_MEDIA_OBJECT_LEN] = {0};
    USHORT             media_len = PVR_DB_MEDIA_OBJECT_LEN;
    SYSTEM_STATUS      sys_status = DP_API_STATUS_NOT_OK;
    ULONG              offset = 0;
    LOCATOR            event_loc = {0};
    uint32_t           prog_id = 0;
    PVR_POSTER_CONTEXT   *ctx = NULL;

    PVR_DECLARE_FUNCTION(("DownloadAndUpdateServiceLogo"));
    PVR_LOG_FN_ENTRY();

    prog_id = *((uint32_t *)event_payload);
    PVR_LOG_INFO1(("Program_Id: %d", prog_id));

    do
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the result properties */
        content_result.content_res_props = &ppvr_result_prop[0];

        /* Initialize the filter properties */
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);
        content_request.filter_content.content_property = &ppvr_property[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Fetch scheduled Event's Quadruplet. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_EVENT_REF, content_request.content_req_prop.num_props);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(content_result.content_res_props,
            &event_loc.loc.evt_ref, sizeof(DVB_EVENT_REF), offset);

        sys_status = DBP_GetContent(&content_request, &content_result);

        if (DP_API_STATUS_OK != sys_status)
        {
            PVR_LOG_ERROR(("Failed to get booked content details."));
            break;
        }

        PVR_LOG_INFO1(("Fetched content details: Event ref [NW_ID %d: TS_ID %d: SER_ID %d: EVT_ID %d] ",
                       event_loc.loc.evt_ref.original_network_id,
                       event_loc.loc.evt_ref.transport_stream_id,
                       event_loc.loc.evt_ref.service_id,
                       event_loc.loc.evt_ref.event_id));

        event_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;

        /* Fetch the Media Info also. */
        sys_status = PVRDB_GetServiceLogoEx(media, &media_len, &event_loc);

        if (!media_len || (sys_status != DP_API_STATUS_OK))
        {
            PVR_LOG_ERROR(("Failed to get booked content's media info."));
            sys_status = DP_API_STATUS_NOT_OK;
            break;
        }

        PVR_LOG_INFO1(("event_media : %s, length : %d", media, media_len));

        /* Allocate context and store the relevent params required for media download. */
        ctx = (PVR_POSTER_CONTEXT *)PVRMalloc(sizeof(PVR_POSTER_CONTEXT));
        if (!ctx)
        {
            PVR_LOG_ERROR(("Failed to Allocate Memory for PVR_POSTER_CONTEXT"));
            break;
        }

        memset(ctx, 0, sizeof(PVR_POSTER_CONTEXT));

        ctx->url = PVRMalloc(media_len + 1);
        if (!ctx->url)
        {
            CheckAndFreeContext(&ctx);
            PVR_LOG_ERROR(("Failed to Allocate Memory for PVR_POSTER_CONTEXT url"));
            break;
        }
        strcpy_s(ctx->url, media_len + 1, (const char *)media);

        ctx->file_name = strrchr((char *)ctx->url, '/');
        if (!ctx->file_name)
        {
            PVR_LOG_ERROR(("Failed to get the file name."));
            /* Succeeded or failed but got the response. */
            CheckAndFreeContext(&ctx);
            break;
        }

        ctx->file_name++;
        PVR_LOG_INFO1(("ctx url : %s, fiilename : %s \n", ctx->url, ctx->file_name));

        ctx->prog_id = prog_id;
        ctx->type    = MEDIA_TYPE_SERVICE_POSTER;

        /* Send request to MDM to fetch poster */
#ifndef ENABLE_POSTER_STORAGE_IN_XTVFS
        sys_status = SavePosterInDiskAndUpdatePVRDB(ctx);
#else
        sys_status = FetchContentPosterFromOFS(ctx);
#endif
        CheckAndFreeContext(&ctx);

    }  while(0);

    return sys_status;
}
#endif
static SYSTEM_STATUS DownloadAndUpdateMediaObjectByEncUrl(uint8_t *event_payload, uint32_t payload_size)
{
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[3] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[3] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    ULONG              evt_start_time = 0;
    ULONG              evt_duration = 0;
    ULONG              evt_end_time = 0;
    SYSTEM_STATUS      sys_status = DP_API_STATUS_NOT_OK;
    ULONG              offset = 0;
    UBYTE              media[PVR_DB_MEDIA_OBJECT_LEN] = {0};
    USHORT             media_len = PVR_DB_MEDIA_OBJECT_LEN;
    ULONG              content_id = 0;
    uint32_t           prog_id = 0;
    PVR_POSTER_CONTEXT   *ctx = NULL;
    DP_TERTIARY_METADATA tertiary_metadata = {0};

    PVR_DECLARE_FUNCTION(("DownloadAndUpdateMediaObjectByEncUrl"));
    PVR_LOG_FN_ENTRY();

    prog_id = *((uint32_t *)event_payload);
    PVR_LOG_INFO1(("Program_Id: %d", prog_id));

    do
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the result properties */
        content_result.content_res_props = &ppvr_result_prop[0];

        /* Initialize the filter properties */
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);
        content_request.filter_content.content_property = &ppvr_property[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Fetch Event's schedule start time. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_EVENT_START_TIME, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &evt_start_time, offset);

        /* Fetch Event's duration. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_DURATION, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &evt_duration, offset);

        /* Fetch scheduled Event's content_id. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_RMD_CONTENT_ID, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &content_id, offset);

        sys_status = DBP_GetContent(&content_request, &content_result);

        if (DP_API_STATUS_OK != sys_status)
        {
            PVR_LOG_ERROR(("Failed to get booked content details."));
            break;
        }

        PVR_LOG_INFO1(("Fetched content id:  %d ", content_id ));

        evt_duration /= NUMBER_OF_MILLISECONDS_PER_SEC;
        PVR_LOG_INFO1(("Fetched content details: event start time: [%lu] evt_duration: [%lu] ", evt_start_time, evt_duration));

        evt_end_time = evt_start_time + evt_duration;

        /* Fetch Tertiary Properties. */
        if (DP_API_STATUS_OK ==
            PVRDB_GetTertiaryMetadata(content_id, evt_start_time, evt_end_time, &tertiary_metadata))
        {
            PVR_LOG_INFO1(("Episode Number: %lu, Season Number: %lu",tertiary_metadata.episode_number, tertiary_metadata.season_number));
            if ((tertiary_metadata.production_year) || (tertiary_metadata.episode_number) || (tertiary_metadata.season_number))
            {
                UpdateTertiaryPropertiesInPVBDB(prog_id, &tertiary_metadata);
            }
        }

        /* Fetch the Media Info also. */
        sys_status = PVRDB_GetMediaObjectEx(media, &media_len,content_id, evt_start_time, evt_end_time);

        if (!media_len || (sys_status != DP_API_STATUS_OK))
        {
            PVR_LOG_ERROR(("Failed to get booked content's media info."));
            sys_status = DP_API_STATUS_NOT_OK;
            break;
        }

        PVR_LOG_INFO1(("event_media : %s, length : %d", media, media_len));

        /* Allocate context and store the relevent params required for media download. */
        ctx = (PVR_POSTER_CONTEXT *)PVRMalloc(sizeof(PVR_POSTER_CONTEXT));
        if (!ctx)
        {
            PVR_LOG_ERROR(("Failed to Allocate Memory for PVR_POSTER_CONTEXT"));
            break;
        }

        memset(ctx, 0, sizeof(PVR_POSTER_CONTEXT));

        ctx->url = PVRMalloc(media_len + 1);
        if (!ctx->url)
        {
            CheckAndFreeContext(&ctx);
            PVR_LOG_ERROR(("Failed to Allocate Memory for PVR_POSTER_CONTEXT url"));
            break;
        }

        strcpy_s(ctx->url, media_len + 1, (const char *)media);

        ctx->file_name = strrchr((char *)ctx->url, '/');
        if (!ctx->file_name)
        {
            PVR_LOG_ERROR(("Failed to get the file name."));
            /* Succeeded or failed but got the response. */
            CheckAndFreeContext(&ctx);
            break;
        }

        ctx->file_name++;
        PVR_LOG_INFO1(("ctx url : %s, filename : %s \n", ctx->url, ctx->file_name));

        ctx->prog_id = prog_id;
        ctx->type    = MEDIA_TYPE_EVENT_POSTER;
        /* Send request to MDM to fetch poster */
#ifndef ENABLE_POSTER_STORAGE_IN_XTVFS
        sys_status = SavePosterInDiskAndUpdatePVRDB(ctx);
#else
        sys_status = FetchContentPosterFromOFS(ctx);
#endif
        CheckAndFreeContext(&ctx);

    } while (0);

    return sys_status;
}

#else
/******************************************************************************
*  Function Name : DownloadAndUpdateMediaObject
******************************************************************************/
/*!
*  \brief         This function will download the posters from url maintioned in
*                 PVR db for newly recorded program.
*
*  \param[in]     event_payload: client will send prog_id of newly added program
*                 in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static void DownloadAndUpdateMediaObject(uint8_t *event_payload, uint32_t payload_size)
{
    SYSTEM_STATUS               status          = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = {{0}};
    DBP_CONTENT_RESULT          content_result  = {0};
    EMD_PLANNER_PROP            pvr_prop_id     = {0};
    DBP_CONTENT_PROPERTY        ppvr_property   = {0};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop= {0};
    UBYTE                       *media = 0;
    UBYTE                       filter_stmt[SQL_FILTER_STMT_STR_LEN] = {0};
    DBP_CONTENT_ELEMENT         filter_content_element;
    PVR_POSTER_CONTEXT          *ctx = NULL;
    uint32_t                    prog_id;

    PVR_DECLARE_FUNCTION(("DownloadAndUpdateMediaObject"));
    PVR_LOG_FN_ENTRY();

    prog_id = *((uint32_t *)event_payload);
    PVR_LOG_INFO1(("Program_Id:%d", prog_id));

    do
    {
        media = PVRMalloc(PVR_DB_MEDIA_OBJECT_LEN);
        if (!media)
        {
            PVR_LOG_ERROR(("Failed to Allocate Memory"));
            break;
        }
        memset(media, 0, PVR_DB_MEDIA_OBJECT_LEN);

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        pvr_prop_id = EMD_PLANNER_PROP_EVENT_MEDIA;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */
        ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        ppvr_property.property_value.integer_value = prog_id;
        filter_content_element.num_of_properties = 1;
        filter_content_element.content_property = &ppvr_property;

        DBP_FormatContentQuery(&filter_content_element, &filter_stmt[0]);
        content_request.filter_str = &filter_stmt[0];
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.char_value.char_value = &media[0];
        ppvr_result_prop.char_value.length  = PVR_DB_MEDIA_OBJECT_LEN;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Event Media by providing Program Id */
        status = DBP_GetContent(&content_request, &content_result);
        if (status != DP_API_STATUS_OK || (strlen((const char *)media) == 0))
        {
            PVR_LOG_INFO1(("Failed to get Media Object or No Media Available"));
            break;
        }

        PVR_LOG_INFO2(("Media:%s", media));

        ctx = (PVR_POSTER_CONTEXT *)PVRMalloc(sizeof(PVR_POSTER_CONTEXT));
        memset(ctx, 0, sizeof(PVR_POSTER_CONTEXT));
        if (!ctx)
        {
            PVR_LOG_ERROR(("Failed to Allocate Memory for PVR_POSTER_CONTEXT"));
            break;
        }

        ctx->url = PVRMalloc(PVR_DB_MEDIA_OBJECT_LEN);
        if (!ctx->url)
        {
            CheckAndFreeContext(&ctx);
            PVR_LOG_ERROR(("Failed to Allocate Memory for PVR_POSTER_CONTEXT url"));
            break;
        }
        strcpy(ctx->url, (const char *)media);

        ctx->file_name = strrchr((char *)media, '/');
        if (!ctx->file_name)
        {
            /* Succeeded or failed but got the response. */
            CheckAndFreeContext(&ctx);
            break;
        }
        ctx->file_name++;

        ctx->prog_id = prog_id;

        /* Send request to MDM to fetch poster */
        status = FetchContentPoster(ctx);
        if (status != DP_API_STATUS_OK)
        {
            /* Succeeded or failed but got the response. */
            CheckAndFreeContext(&ctx);
        }
    }while (0);

    if (media)
        PVRFree(media);

    PVR_LOG_FN_EXIT(status);
    return;
}

/******************************************************************************
*  Function Name : UpdatePosterURLinPVRDB
******************************************************************************/
/*!
*  \brief         This function is used to update URL of Media object to STB IP.
*
*  \param[in]     PVR_POSTER_CONTEXT: Context contains info about booked program
*                 and url and media object
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static SYSTEM_STATUS UpdatePosterURLinPVRDB(PVR_POSTER_CONTEXT *ctx)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element;
    DBP_CONTENT_ELEMENT     update_content_element;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop = {0};
    UBYTE                   *url_path = 0;
    LONG                    url_path_len = 0;

    PVR_DECLARE_FUNCTION(("UpdatePosterURLinPVRDB"));
    PVR_LOG_FN_ENTRY();

    url_path_len = strlen(ctx->url) + 32; /* Extra for folder name */
    url_path = PVRMalloc(url_path_len);
    if (!url_path)
    {
        PVR_LOG_ERROR(("Failed to Allocate Memory for url_path"));
        goto Exit;
    }

    memset (url_path, 0, url_path_len);

    if (g_dp_configurations.http_server_config.valid)
    {
        snprintf((char *)url_path,
                    url_path_len,
                    "http://%s:%lu%s/Poster/%lu/%s",
                    g_dp_configurations.http_server_config.ip_address,
                    g_dp_configurations.http_server_config.port_number,
                    g_dp_configurations.http_server_config.alias,
                    ctx->prog_id,
                    ctx->file_name);
    }
    else
    {
        snprintf((char *)url_path, url_path_len, LOCAL_POSTER_URL, ctx->prog_id, ctx->file_name);
    }

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = ctx->prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    /* Initialize the update properties */
    update_prop.pvr_property_id = EMD_PLANNER_PROP_EVENT_MEDIA;
    update_prop.property_value.char_value.char_value = url_path;
    update_prop.property_value.char_value.length = strlen((char *)url_path);
    update_content_element.content_property = &update_prop;
    update_content_element.num_of_properties = 1;

    /* Update the Event Media by providing Program Id */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

Exit:
    PVR_LOG_INFO1(("UpdatePosterURLinPVRDB: status:0x%x", status));
    if (url_path)
        PVRFree((void *)url_path);

    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : SavePosterInHDDAndUpdatePVRDB
******************************************************************************/
/*!
*  \brief         Callback function called by MDM once image is downloaded.
*                 This function stores image in HDD and update URL
*  \param[in]     user_context: Context passed to MDM.
*  \param[in]     req_handle: MDM req handle.
*  \param[in]     event: MDM.
*  \param[in]     payload: image data and size passed by MDM.
*  \param[out]    None
*
*  \return        None
******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static void SavePosterInHDDAndUpdatePVRDB(uintptr_t user_context, API_MDM_HANDLE req_handle,
    API_MDM_EVENT event, void *payload)
#else
static void SavePosterInHDDAndUpdatePVRDB(uint32_t user_context, API_MDM_HANDLE req_handle,
    API_MDM_EVENT event, void *payload)

#endif
{
    SYSTEM_STATUS           ret = DP_API_STATUS_NOT_OK;
    OBJ_TAG                 file_id = 0;
    ULONG                   bytes_written = 0;
    UBYTE                   file_path[POSTER_FILE_PATH_LEN] = {0};
    OFS_DIRECTORY_PARAMS    param;
    uint32_t                prog_id;

    PVR_POSTER_CONTEXT          *ctx = (PVR_POSTER_CONTEXT *)user_context;
    API_MDM_PL_DATA_ACQUIRED    *data = (API_MDM_PL_DATA_ACQUIRED *)payload;

    PVR_DECLARE_FUNCTION(("SavePosterInHDDAndUpdatePVRDB"));
    PVR_LOG_FN_ENTRY();

    if (event != API_MDM_EVENT_DATA_AVAILABLE)
    {
        PVR_LOG_ERROR(("Failed: MDM could not get image poster."));
        goto Exit;
    }

    param.create_dir.pdir_create_path = POSTER_DIR_PATH_POSTER;
    ret = APIOfsDirectoryAction(CREATE_DIRECTORY, param);
    if (ret != OK && ret != ERR_OFS_SAM_ALREADY_EXIST)
    {
        PVR_LOG_ERROR(("Failed to create directory. Dir:%s. Status:%d", POSTER_DIR_PATH_POSTER, ret));
        goto Exit;
    }

    prog_id = ctx->prog_id;
    sprintf((char *)file_path, POSTER_DIR_PATH_FORMAT, prog_id);
    param.create_dir.pdir_create_path = file_path;
    ret = APIOfsDirectoryAction(CREATE_DIRECTORY, param);
    if (ret != OK && ret != ERR_OFS_SAM_ALREADY_EXIST)
    {
        PVR_LOG_ERROR(("Failed to create directory. Dir:%s. Status:%d", file_path, ret));
        goto Exit;
    }

    sprintf((char *)file_path, POSTER_FILE_PATH_FORMAT, prog_id, ctx->file_name);
    ret = APIOfsObjectOpen(file_path, (UBYTE *)"w+", data->data_info->size, &file_id);
    if (ret != OK)
    {
        PVR_LOG_ERROR(("Failed to Open File. File:%s", file_path));
        goto Exit;
    }

    PVR_LOG_INFO1(("APIOfsObjectOpen: file_id:[%ul] File_Size:[%d] File:[%s]",
        file_id, data->data_info->size, file_path));
    ret = APIOfsObjectWriteData(file_id, data->data_info->data, data->data_info->size,
        TRUE, &bytes_written);
    if ((ret != OK) || (bytes_written != data->data_info->size))
    {
        PVR_LOG_ERROR(("Failed to Write Data in File. Size:%d, File:%s",
            data->data_info->size, file_path));
        goto Exit;
    }

    UpdatePosterURLinPVRDB(ctx);

Exit:
    if (file_id != 0)
        APIOfsObjectClose(file_id);
    APIMdmDestroyData(req_handle, data->data_info->data);

    /* Succeeded or failed but got the response. */
    CheckAndFreeContext(&ctx);
    PVR_LOG_FN_EXIT(ret);
}

static SYSTEM_STATUS FetchContentPoster(PVR_POSTER_CONTEXT *ctx)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_NOT_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle = 0;
    API_MDM_ASSET_LOCATOR           locator_details = {{0}};
    SYSTEMSTRING_Handle             str_handle = 0;
    SYSTEMLANG_ISO639 def_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER('e', 'n', 'g');

    PVR_DECLARE_FUNCTION(("FetchPosterListenerClbk"));
    PVR_LOG_FN_ENTRY();

    data_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((uint8_t *)ctx->url, strlen(ctx->url), SYSTEMSTRING_ENCODING_UTF8,
        def_lang, 1, &str_handle))
    {
        PVR_LOG_ERROR(("Failed to create System String"));
        goto Exit;
    }

    /* locator (type and content) is not used. Only image_uri is used. */
    locator_details.locator.locator_type = API_MDM_LOC_TYPE_START;
    strcpy((char *)locator_details.locator.type.content.content_id, "");
    locator_details.image_uri = str_handle;

    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_32;
    data_info.acqusition_mask = API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;
    data_info.num_locator = 1;
    data_info.locator_details = &locator_details;
#ifdef ENABLE_LP64_SUPPORT
    data_info.user_context = (uintptr_t)ctx;
#else
    data_info.user_context = (uint32_t)ctx;
#endif
    status = APIMdmRequestMetaData(&data_config, &data_info, SavePosterInHDDAndUpdatePVRDB,
        &req_handle);
    if (status != API_MDM_STATUS_OK)
    {
        PVR_LOG_ERROR(("Failed to Post Req to MDM. status:0x%x", status));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

Exit:
    if (str_handle)
        SYSTEMSTRING_Destroy(str_handle);

    PVR_LOG_FN_EXIT(status);
    return status;
}
#endif /* ENABLE_IBSI_SUPPORT */

#ifdef FEATURE_VOD_DLD_SUPPORT
/******************************************************************************
*  Function Name : PVR_StorePosterToHDD
******************************************************************************/
SYSTEM_STATUS PVR_StorePosterToHDD(uint32_t prog_id, char* poster_url, char *poster_file_buffer, uint32_t poster_size)
{
    SYSTEM_STATUS db_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PVR_POSTER_CONTEXT *ctx = NULL;

    PVR_DECLARE_FUNCTION(("PVR_StorePosterToHDD"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("ctx url : %s, \n", poster_url));

    if ((ctx = (PVR_POSTER_CONTEXT*)PVRMalloc(sizeof(PVR_POSTER_CONTEXT))) == NULL)
    {
        PVR_LOG_INFO1(("Memory allocation for PVR POSTER CONTEXT failed...!!"));
    }
    else if ((ctx->url = (char*)PVRMalloc(VOD_POSTER_URL_SIZE)) == NULL)
    {
        PVR_LOG_INFO1(("Memory allocation for URL failed...!!"));
    }
    else if ((ctx->file_name = strrchr((char *)poster_url, '/')) == NULL)
    {
        PVR_LOG_ERROR(("Failed to get the file name."));
    }
    else
    {
        ctx->prog_id = prog_id;
        ctx->file_name++; /* skip '/' character */

        memcpy_s((void *) &ctx->url[0], VOD_POSTER_URL_SIZE, (const void *)&poster_url[0], strlen(poster_url));

        PVR_LOG_INFO1(("ctx url : %s, fiilename : %s \n", ctx->url, ctx->file_name));

#ifdef ENABLE_IBSI_SUPPORT
#ifndef ENABLE_POSTER_STORAGE_IN_XTVFS
        if ((db_status = SavePosterInDiskAndUpdatePVRDB(ctx)) != DP_API_STATUS_OK)
#else
        if ((db_status = SavePosterInDiskAndUpdatePVRDB(ctx, poster_size, (UBYTE*)poster_file_buffer)) != DP_API_STATUS_OK)
#endif
        {
            PVR_LOG_ERROR(("PVR_StorePosterToHDD: failed...!!"));
        }
        else
        {
            status = SYSTEM_STATUS_OK;
        }
#endif /* ENABLE_IBSI_SUPPORT */
    }

    CheckAndFreeContext(&ctx);

    PVR_LOG_FN_EXIT(status);

    return (status);
}
#endif

#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */

SYSTEM_STATUS DBP_IsValidMediaURL(_in_ UBYTE *media_string, _in_ USHORT string_length)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
    int indicator = 0;
    UBYTE url_path[POSTER_FILE_PATH_LEN];
    USHORT url_path_len = POSTER_FILE_PATH_LEN;

    if (g_dp_configurations.http_server_config.valid)
    {
        url_path_len = snprintf((char *)url_path,
                                url_path_len,
                                "http://%s:%lu%s/Poster",
                                g_dp_configurations.http_server_config.ip_address,
                                g_dp_configurations.http_server_config.port_number,
                                g_dp_configurations.http_server_config.alias);
    }
    else
    {
        url_path_len = snprintf((char *)url_path, url_path_len, LOCAL_POSTER_URL_PREFIX);
    }

    if (EOK != strncmp_s((char *)media_string, string_length,
                         url_path, url_path_len,
                         &indicator)
                || indicator != 0)
    {
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */
    return status;
}


#ifdef ENABLE_CDVR_CACHE_SUPPORT
/******************************************************************************
*  Function Name : ProcessCDVRCachePPSResponse
******************************************************************************/
/*!
*  \brief         This function will process PPS response of Query planner request
*                 and update CDVR cache.
*
*  \param[in]     event_payload: client will send mask of CDVR caching trigger
*                 mandates in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]    None
*
*  \return        None
******************************************************************************/
static void ProcessCDVRCachePPSResponse(uint8_t *event_payload, uint32_t payload_size)
{
    SYSTEM_STATUS  int_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("ProcessCDVRCachePPSResponse"));
    PVR_LOG_FN_ENTRY();

    int_status = CDVRCache_ProcessPPSResponse((PPSC_API_RESPONSE *)event_payload);

    PVR_LOG_FN_EXIT(int_status);
    return;
}

/******************************************************************************
*  Function Name : TimerTimeoutCDVRCaching
******************************************************************************/
/*!
*  \brief         This function will handle CDVR Caching timer timeout.
*
*  \param[in]     event_payload: client will send timer id and user data
*                 mandates in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]    None
*
*  \return        None
******************************************************************************/
static void TimerTimeoutCDVRCaching(uint8_t *event_payload, uint32_t payload_size)
{
    SYSTEM_STATUS  int_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("TimerTimeoutCDVRCaching"));
    PVR_LOG_FN_ENTRY();

    int_status = CDVRCache_TimerTimeout((CDVR_CACHE_TIMER_TIMEOUT_PAYLOAD *)event_payload);

    PVR_LOG_FN_EXIT(int_status);
    return;
}

/******************************************************************************
*  Function Name : ConnectivityStatusUpdateForCDVRCaching
******************************************************************************/
/*!
*  \brief         This function will handle Network Connectivity Status update
*                 event for CDVR Caching.
*
*  \param[in]     event_payload: client will send status of update as
*                 mandates in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]    None
*
*  \return        None
******************************************************************************/
static void ConnectivityStatusUpdateForCDVRCaching(uint8_t *event_payload, uint32_t payload_size)
{
    SYSTEM_STATUS  int_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("ConnectivityStatusUpdateForCDVRCaching"));
    PVR_LOG_FN_ENTRY();

    int_status = CDVRCache_ConnectivityStatusUpdate(*(SYSTEM_STATUS *)event_payload);

    PVR_LOG_FN_EXIT(int_status);
    return;
}

#endif /* ENABLE_CDVR_CACHE_SUPPORT */

