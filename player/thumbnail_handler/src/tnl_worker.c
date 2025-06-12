/* Standard Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include "systemutil_thread.h"
#include "tnl_worker.h"
#include "tnl_api.h"
#include "avcu_api.h"
#include "tnl_downloader.h"
#include <sys/time.h>

#define TNL_NUM_IFRAME_SEGMENT_DEATILS_TO_BE_REQUESTED 20
#define WAIT_TIME_IN_MS_BEFORE_RETRY_IN_NETWORK_DISCONNECTION (100 * 1000)
#define WAIT_TIME_IN_MS_BEFORE_URL_READ_RETRY (100 * 1000)

typedef struct _TNL_WORKER_IFRAME_SEG_Info
{
    int32_t segmentStart;
    int32_t segmentEnd;
    uint32_t segmentUrlListCount;
    uint32_t sizeAllocatedForSingleUrl;
    char * segmentUrlList;
} TNL_WORKER_IFRAME_SEG_Info;

typedef struct _TNL_WORKER_Init_Urllist
{
    uint32_t initSegIndex;
    char initUrl[TNL_CONFIG_HTTP_MAX_URL_LENGTH];
} TNL_WORKER_Init_Urllist;


typedef struct _TNL_Download_window
{
    int start;
    int end;
} TNL_Download_window;

typedef struct _TNL_WORKER_Info
{
    uint32_t avcuSessionHandle;
    TNL_API_SessionCallback avcuSessionCallback;
    char init_segment_filename_prefix_with_path[TNL_DIR_PATH_NAME_LENGTH+TNL_FILE_NAME_PREFIX_LENGTH];
    char init_segment_filename_suffix[TNL_FILE_NAME_SUFFIX_LENGTH];
    char segment_filename_prefix_with_path[TNL_DIR_PATH_NAME_LENGTH+TNL_FILE_NAME_PREFIX_LENGTH];
    char segment_filename_suffix[TNL_FILE_NAME_SUFFIX_LENGTH];
    char decoded_iframe_storage_filename_prefix_with_path[TNL_DIR_PATH_NAME_LENGTH+TNL_FILE_NAME_PREFIX_LENGTH];
    char decoded_iframe_storage_filename_suffix[TNL_FILE_NAME_SUFFIX_LENGTH];
    bool assetInfoReceived;
    uint32_t numIframes;
    uint32_t numIframeInitSegments;
    uint64_t totalIframeDurationInMs;
    TNL_ASSET_INFO assetInfo;
    TNL_WORKER_IFRAME_SEG_Info iframe_segment_info;
    TNL_HTTP_REQUEST_DETAILS reqDetails;
    /* Backup of locally created requestDetails object */
    TNL_HTTP_REQUEST_DETAILS *bgUserDataHandle;
    bool isInitSegRequested;
    int32_t lastDownloadedSegmentNum;
    TNL_Download_window actualWindow;
    TNL_Download_window desiredWindow;
    uint32_t            dldWindowSize;
    uint32_t            dldWindowSeekInterval;
    SYSTEMALARM_ALARM_HANDLE actWindowRefreshTimer;
    bool                isScrubbingMode;
    bool                isTerminationInProgress;
    uint64_t            position;
    uint32_t lastDecodeRequestMid;
} TNL_WORKER_Info;

TNL_WORKER_Info gTnlWorkerInfo;

/* Used ONLY for TNL diagnostics purpose */
typedef struct _TNL_WORKER_Diagnostics_Info
{
    int32_t decodeWindowStart;
    int32_t decodeWindowEnd;
    int32_t lastDecodeRequestStartIndex;
    uint32_t lastDecodeRequestSegCount;
} TNL_WORKER_Diagnostics_Info;

TNL_WORKER_Diagnostics_Info  gTnlWorkerDiagnosticsInfo;


#define THREAD_NAME "TNL_WORKER_THREAD"
#define MAX_URL_LEN 256
//download window
#define SECS                    (1 * 1000)
#define MINS                    (60 * SECS)
#define HOURS                   (60 * MINS)

SYSTEMITC_API_QUEUE m_itc_queue;
SYSTEMUTIL_THR_Thread_t m_thread;
bool m_thread_running;
bool m_queue_created;
ThreadPrivateData m_thread_private_data;

static SYSTEMUTIL_THR_Mutex_t f_tnl_diag_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/* Static functions prototypes. */
static SYSTEM_STATUS tnl_thread_create(void);
static void thread_destroy(void);
static SYSTEM_STATUS tnl_itc_queue_create(void);
static void itc_queue_destroy(void);
static void destroy_resources();
static SYSTEM_STATUS tnl_create_directories();
static SYSTEM_STATUS tnl_create_dir(const char *directory_name, mode_t access_mode);
static SYSTEM_STATUS makeDir(const char *path, mode_t mode);
static int tnl_remove_dir(const char *path);
static SYSTEM_STATUS tnl_delete_directories();
static void *TNL_WORKER_Thread(void *data);
static void handle_tnl_assetinfo(ITC_AssetInfoPayload *payload);
static void handle_tnl_downloadstatus(ITC_DownloadStatusPayload *payload);
static void handle_tnl_decode_and_cleanup_request(ITC_DecodeRequestPayload *payload);
static void tnl_download_and_decode(ITC_DecodeRequestPayload *payload);
static SYSTEM_STATUS tnl_get_segment_url_range(uint32_t start_segment_num, uint32_t segment_count, char* urlList, uint32_t* actual_url_count);
static void download_next(TNL_HTTP_REQUEST_DETAILS *reqDetails);
static void download_segment(TNL_HTTP_REQUEST_DETAILS *reqDetails);
static void tnl_cleanup(ITC_DecodeRequestPayload *payload);
static void tnl_decode(ITC_DecodeRequestPayload *payload);
static void tnl_free_iframe_segmentInfo(TNL_IFRAME_INFO *iframeInfo);
static void frame_decode_response(TNL_DCANDCL_REQ *tnl_dcandcl_req, TNL_DECODE_RESP *tnl_decode_resp);
static void schedule_dldwindow_timer(uint32_t reqDetails,int delay);
static void dldwindow_timer_callback(SYSTEMALARM_ALARM_HANDLE handle, uint32_t aCallbackData);
static void update_desired_window(uint32_t mid,uint32_t window_width);
static TNL_Download_window align_actual_window(void);
static void delete_dld_segment(int start,int end);
static void updateWindow_downloadNext_or_wait(TNL_HTTP_REQUEST_DETAILS *reqDetails);
static void handle_tnl_position_change(ITC_PositionChangePayload *payload);
static void handle_tnl_update_actualWindow(ITC_UpdateActWindowPayload *payload);

/* Prototype of below 4 functions which are used ONLY for TNL Diagnostics purpose
     1. del_tnl_diag_decode_window
     2. tnl_update_diag_data
     3. tnl_lock_diagnostics_mutex
     4. tnl_unlock_diagnostics_mutex
 */
static bool del_tnl_diag_decode_window(int32_t startDecodeWindow, int32_t endDecodeWindow, int32_t delStartSegment, int32_t delSegmentCount);
static void tnl_update_diag_data(TNL_DCANDCL_REQ *tnl_dcandcl_req);
static void tnl_lock_diagnostics_mutex(void);
static void tnl_unlock_diagnostics_mutex(void);

SYSTEM_STATUS TNL_WORKER_Init(uint32_t sessionHandle,  TNL_API_SessionCallback callback, uint32_t prefSeekInterval)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    memset(&m_thread, 0, sizeof(m_thread));
    memset(&m_itc_queue, 0, sizeof(m_itc_queue));
    memset(&m_thread_private_data, 0, sizeof(m_thread_private_data));
    memset(&gTnlWorkerInfo, 0, sizeof(gTnlWorkerInfo));
    gTnlWorkerInfo.lastDownloadedSegmentNum = -1;
    gTnlWorkerInfo.actualWindow.start = -1;
    gTnlWorkerInfo.actualWindow.end = -1;
    gTnlWorkerInfo.desiredWindow.start = -1;
    gTnlWorkerInfo.desiredWindow.end = -1;
    gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;
    gTnlWorkerInfo.isScrubbingMode = false;
    gTnlWorkerInfo.isTerminationInProgress = false;
    gTnlWorkerInfo.bgUserDataHandle = NULL;

    /* create queues */
    status = tnl_itc_queue_create();
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* create thread */
         status = tnl_thread_create();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("tnl_thread_create() failed, status = 0x%x", status));
            itc_queue_destroy();
        }
        else
        {
            /* Create thumbnail download and decode directories. */
            status = tnl_create_directories();
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("tnl_create_directories() status = 0x%x", status));

            if (SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL_WORKER_Init() is successful. Saving avcu session handle and session cb"));
                gTnlWorkerInfo.avcuSessionHandle = sessionHandle;
                gTnlWorkerInfo.avcuSessionCallback = callback;
                gTnlWorkerInfo.dldWindowSeekInterval = prefSeekInterval;
                TNL_CONFIG_GetDownloadWindowSize(&gTnlWorkerInfo.dldWindowSize);
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("tnl_create_directories() failed, status = 0x%x", status));
                thread_destroy();
                itc_queue_destroy();
            }
        }

        gTnlWorkerInfo.iframe_segment_info.segmentStart = -1;
        gTnlWorkerInfo.iframe_segment_info.segmentEnd = -1;
        gTnlWorkerInfo.iframe_segment_info.segmentUrlListCount = TNL_NUM_IFRAME_SEGMENT_DEATILS_TO_BE_REQUESTED;
        gTnlWorkerInfo.iframe_segment_info.sizeAllocatedForSingleUrl = TNL_CONFIG_HTTP_MAX_URL_LENGTH;

        gTnlWorkerInfo.iframe_segment_info.segmentUrlList = TNL_MEM_malloc(gTnlWorkerInfo.iframe_segment_info.segmentUrlListCount * gTnlWorkerInfo.iframe_segment_info.sizeAllocatedForSingleUrl * sizeof(char));
        if(NULL != gTnlWorkerInfo.iframe_segment_info.segmentUrlList)
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL_WORKER_Init() : allocated mem for gTnlWorkerInfo.iframe_segment_info.segmentUrlList"));
        }
#if 0
        else
        {
            /* Initialize the thumbnail downloader */
            status = tnl_initialize_downloader();
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("tnl_initialize_downloader() failed, status = 0x%x", status));
                thread_destroy();
                itc_queue_destroy();
            }
            else
            {
                isInitialized = 1U;
            }
        }
#endif
        if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexInit(&f_tnl_diag_mutex)))
        {
            DIAG_LOG_TNL_ERROR(gAvcuSegmentId, ("TNL_WORKER_Init() : f_tnl_diag_mutex Init failed"));
        }

        // Reset TNL Worker Diag structure.
        tnl_lock_diagnostics_mutex();

        gTnlWorkerDiagnosticsInfo.lastDecodeRequestStartIndex = -1;
        gTnlWorkerDiagnosticsInfo.lastDecodeRequestSegCount = 0U;
        gTnlWorkerDiagnosticsInfo.decodeWindowStart = -1;
        gTnlWorkerDiagnosticsInfo.decodeWindowEnd = -1;

        tnl_unlock_diagnostics_mutex();
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_WORKER_SendAssetInfo(TNL_ASSET_INFO* assetInfo)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;
    ITC_Payload payload;
#ifdef ANALYZE_TNL_TIMING
    {
        struct  timespec ts;
        unsigned long start_time=0;

        if(clock_gettime( CLOCK_MONOTONIC, &ts) != -1)
        {
            start_time = ( ts.tv_sec * 1000 ) + ( ts.tv_nsec / 1000000L);
        }
        else
        {
            printf("\n%s:%s:%d: time info NA  \n", __FILE__, __FUNCTION__, __LINE__);
        }
        printf("\nIN: TNL_WORKER_SendAssetInfo: Asset info received at TIME(milli) = %lu\n", start_time);
fflush(stdout);
}
#endif

    memcpy(&(payload.assetinfo_payload.assetInfo), assetInfo, sizeof(TNL_ASSET_INFO));

    DIAG_DECLARE_FUNCTION("TNL_WORKER_SendAssetInfo");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("ABR asset info received in tnl worker."));

    status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_TNL_ASSET_INFO, &payload, sizeof(payload));
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_TNL_ASSET_INFO, ...) failed, status = 0x%x", status));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_WORKER_NotifyPositionChange(uint64_t position)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;
    ITC_Payload payload;

    DIAG_DECLARE_FUNCTION("TNL_WORKER_NotifyPositionChange");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Pos Change received in tnl worker."));

    payload.position_payload.position = position;

    status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_TNL_POSITION_CHANGE,  &payload, sizeof(payload));
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_TNL_POSITION_CHANGE, ...) failed, status = 0x%x", status));
    }
    else
    {
        status = TNL_API_STATUS_OK;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_WORKER_SendDownloadStatus(TNL_HTTP_REQUEST_DETAILS *reqDetails, TNL_ASYNC_RESULT downloadStatus)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;
    ITC_Payload payload;

    DIAG_DECLARE_FUNCTION("TNL_WORKER_SendDownloadStatus");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("download status received in tnl worker. reqDetails ptr = 0x%x", reqDetails));

    if(NULL != reqDetails)
    {
        payload.downloadstatus_payload.reqDetails = reqDetails;
        payload.downloadstatus_payload.response = downloadStatus;


        status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_TNL_DOWNLOAD_STATUS, &payload, sizeof(payload));
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_TNL_DOWNLOAD_STATUS, ...) failed, status = 0x%x", status));
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static void frame_decode_response(TNL_DCANDCL_REQ *tnl_dcandcl_req, TNL_DECODE_RESP *tnl_decode_resp)
{
    uint32_t indx = 0;

    /* Frame response only for requests with decode */
    if((tnl_dcandcl_req->segment_count > 0) && (tnl_decode_resp != NULL))
    {
        for(indx = 0;indx < tnl_dcandcl_req->segment_count;indx++)
        {
            tnl_decode_resp[indx].frame_indx = tnl_dcandcl_req->start_segment+indx;

            if( (tnl_dcandcl_req->start_segment+indx) < (gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount) )
            {
                tnl_decode_resp[indx].frame_pos = (uint32_t)gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[tnl_dcandcl_req->start_segment+indx].timeUntilSegment;
            }
            else
            {
                /* The index requested by application is > the num segments available.*/
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Decode index requested by app is  > the num segments available. index = %u, iframeSegmentListCount = %u", tnl_dcandcl_req->start_segment+indx, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount));
            }

            GET_SEG_DECODE_FILE_PATH_WITH_PREFIX(tnl_decode_resp[indx].frame_url, (tnl_dcandcl_req->start_segment+indx));
        }
    }
}

SYSTEM_STATUS TNL_WORKER_SendDecodeAndCleanupRequest(uint32_t avcuSessionHandle, TNL_DCANDCL_REQ *tnl_dcandcl_req, TNL_DECODE_RESP *tnl_decode_resp)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS ret_status = TNL_API_STATUS_OK;
    ITC_Payload payload;

#ifdef ANALYZE_TNL_TIMING
    {
        struct  timespec ts;
        unsigned long start_time=0;

        if(clock_gettime( CLOCK_MONOTONIC, &ts) != -1)
        {
            start_time = ( ts.tv_sec * 1000 ) + ( ts.tv_nsec / 1000000L);
        }
        else
        {
            printf("\n%s:%s:%d: time info NA  \n", __FILE__, __FUNCTION__, __LINE__);
        }
        printf("\nIN: TNL_WORKER_SendDecodeRequest: Decode request for startSegment = %d, segmentCount = %d, frameLimit = %d, received at TIME(milli) = %lu\n", \
                tnl_dcandcl_req->start_segment, tnl_dcandcl_req->segment_count, tnl_dcandcl_req->frame_limit, start_time);
        fflush(stdout);
    }
#endif

    DIAG_DECLARE_FUNCTION("TNL_WORKER_SendDcdAndClRequest");

    if(gTnlWorkerInfo.numIframes > 0)
    {
        payload.decode_request_payload.avcuSessionHandle = avcuSessionHandle;
        payload.decode_request_payload.startSegment = tnl_dcandcl_req->start_segment;
        payload.decode_request_payload.segmentCount = tnl_dcandcl_req->segment_count;
        payload.decode_request_payload.frameLimit= tnl_dcandcl_req->frame_limit;
        payload.decode_request_payload.delStartSegment = tnl_dcandcl_req->del_start_segment;
        payload.decode_request_payload.delSegmentCount = tnl_dcandcl_req->del_segment_count;

        tnl_lock_diagnostics_mutex();

        /* Update lastDecodeRequest and decodeWindow in diagnostics data */
        tnl_update_diag_data(tnl_dcandcl_req);

        tnl_unlock_diagnostics_mutex();


        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("decode/cleanup request received in tnl worker."));

        status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_TNL_DECODE_AND_CLEANUP_REQUEST, &payload, sizeof(payload));
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_TNL_DECODE_AND_CLEANUP_REQUEST, ...) failed, status = 0x%x", status));
           ret_status = TNL_API_STATUS_FAILURE;
        }
        else
        {
            //Populate response object
            frame_decode_response(tnl_dcandcl_req,tnl_decode_resp);
        }
    }
    else
    {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, \
            ("Asset Info callback is not yet received or No Iframes segments are available in this asset OR application passes incorrect segmentCount or frameLimit. gTnlWorkerInfo.assetInfoReceived = %d, gTnlWorkerInfo.numIframes = %u, segmentCount = %u, frameLimit = %u. Returning ERROR!", \
            gTnlWorkerInfo.assetInfoReceived, gTnlWorkerInfo.numIframes, tnl_dcandcl_req->segment_count, tnl_dcandcl_req->frame_limit));
        ret_status = TNL_API_STATUS_FAILURE;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", ret_status));

    return ret_status;
}

void TNL_WORKER_SetTerminationStatus(bool terminationStatus)
{
    DIAG_DECLARE_FUNCTION("TNL_WORKER_SetTerminationStatus");

    gTnlWorkerInfo.isTerminationInProgress = terminationStatus;

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("worker termination status set to %d", gTnlWorkerInfo.isTerminationInProgress));
}

SYSTEM_STATUS TNL_WORKER_Term()
{

    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if(gTnlWorkerInfo.actWindowRefreshTimer != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        SYSTEMALARM_Cancel(gTnlWorkerInfo.actWindowRefreshTimer);
        gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    destroy_resources();

    if(NULL != gTnlWorkerInfo.iframe_segment_info.segmentUrlList)
    {
        TNL_MEM_free(gTnlWorkerInfo.iframe_segment_info.segmentUrlList);
        gTnlWorkerInfo.iframe_segment_info.segmentUrlList = NULL;
    }

    if(NULL != gTnlWorkerInfo.bgUserDataHandle)
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Free memory for reqDetails 0x%x", gTnlWorkerInfo.bgUserDataHandle));
        TNL_MEM_free(gTnlWorkerInfo.bgUserDataHandle);
        gTnlWorkerInfo.bgUserDataHandle = NULL;
    }

    tnl_free_iframe_segmentInfo(&(gTnlWorkerInfo.assetInfo.iframeInfo));

    memset(&gTnlWorkerInfo, 0, sizeof(gTnlWorkerInfo));

    if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexDestroy(&f_tnl_diag_mutex)))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL_WORKER_Term() : f_tnl_diag_mutex Destroy failed."));
    }

    memset(&gTnlWorkerDiagnosticsInfo, 0 , sizeof(gTnlWorkerDiagnosticsInfo));

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : tnl_free_iframe_segmentInfo
 *  Description   : This function is to free TNL_IFRAME_INFO.
 *
 *  Parameters    : Input  : TNL_IFRAME_INFO *iframeInfo
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void tnl_free_iframe_segmentInfo(TNL_IFRAME_INFO *iframeInfo)
{
    uint32_t i = 0;

    if(NULL != iframeInfo)
    {
        if(NULL != iframeInfo->iframeSegmentList)
        {
            TNL_API_FreeMemory(iframeInfo->iframeSegmentList);
            iframeInfo->iframeSegmentList = NULL;
        }

        if(NULL != iframeInfo->iframeSegmentInitList)
        {
            for(i = 0; i < iframeInfo->iframeSegmentInitCount; i++)
            {
                if(NULL != iframeInfo->iframeSegmentInitList[i].uri)
                {
                    TNL_API_FreeMemory(iframeInfo->iframeSegmentInitList[i].uri);
                    iframeInfo->iframeSegmentInitList[i].uri = NULL;
                }
            }

            TNL_API_FreeMemory(iframeInfo->iframeSegmentInitList);
            iframeInfo->iframeSegmentInitList = NULL;
        }
    }

}

static void destroy_resources()
{

    /* Destroy the downloader */

    if (m_thread_running) {
        thread_destroy();
    }

    if (m_queue_created) {
        itc_queue_destroy();
    }

    //delete the stored downloaded and decoded iframes or delete the thumbnail directory itself.
    tnl_delete_directories();

}

static SYSTEM_STATUS tnl_initialize_downloader()
{
    TNL_DOWNLOADER_Init();
}

static SYSTEM_STATUS makeDir(const char *path, mode_t mode)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    struct stat stat_info;

    DIAG_DECLARE_FUNCTION("makeDir");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    memset(&stat_info, 0, sizeof(stat_info));

    if (NULL == path)
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("NULL Directory Path"));
    }
    else if(stat(path, &stat_info) != 0)
    {
        /* Directory does not exist. EEXIST for race condition */
        if (mkdir(path, mode) != 0 && errno != EEXIST)
        {
            status = SYSTEM_STATUS_NOT_OK;
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Failed to create Directory[%s], errno{%d}", path, errno));
        }
    }
    else if(!S_ISDIR(stat_info.st_mode))
    {
        errno = ENOTDIR;
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("[%s] is not a Valid Directory Path, errno{%d}", path, errno));
        status = SYSTEM_STATUS_NOT_OK;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return status;
}


static SYSTEM_STATUS tnl_create_dir(const char *directory_name, mode_t access_mode)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS call_status = SYSTEM_STATUS_OK;
    char p_temp_tnl_dir[TNL_DIR_PATH_NAME_LENGTH + 1];
    char *p_temp_path = NULL;
    size_t tnl_dir_len = 0;

    DIAG_DECLARE_FUNCTION("tnl_create_dir");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    if(NULL == directory_name)
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Invalid Directory Path"));
    }
    else
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Request to create TNL Directory Path [%s]", directory_name));

        tnl_dir_len = strlen(directory_name);

        if((TNL_DIR_PATH_NAME_MIN_LEN > tnl_dir_len) ||
           (TNL_DIR_PATH_NAME_LENGTH < tnl_dir_len) ||
           (directory_name[0] != '/'))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Invalid Directory Path [%s]", directory_name));
        }
        else if(memcpy(p_temp_tnl_dir, directory_name, (tnl_dir_len + 1)) == NULL)
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Copy Directory Path Failed"));
        }
        else
        {

            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Request to create TNL Directory Path of length [%d] and Access [0x%x]",
                                    tnl_dir_len, access_mode));

            /* If the path ends with /, truncate the same */
            if(p_temp_tnl_dir[tnl_dir_len - 1] == '/')
            {
                p_temp_tnl_dir[tnl_dir_len - 1] = 0;
            }

            /* Create Directory from one level above Root level till last but one */
            for(p_temp_path = p_temp_tnl_dir + 1;
                (*p_temp_path && call_status == SYSTEM_STATUS_OK);
                p_temp_path++)
            {
                if(*p_temp_path == '/')
                {
                    *p_temp_path = 0;
                    call_status = makeDir(p_temp_tnl_dir, access_mode);
                    *p_temp_path = '/';
                }
            }

            /* Create Directory last level */
            if(call_status == SYSTEM_STATUS_OK)
            {
                call_status = makeDir(p_temp_tnl_dir, access_mode);
            }

            if(call_status == SYSTEM_STATUS_OK)
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Successfully created TNL Directory Path [%s]", directory_name));
                status = SYSTEM_STATUS_OK;
            }
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return status;
}

static SYSTEM_STATUS tnl_create_directories()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    int rv = -1;
    char *iframe_download_dir_path = NULL;
    char *iframe_decode_dir_path = NULL;

    DIAG_DECLARE_FUNCTION("tnl_create_directories");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    status = TNL_CONFIG_GetIframeDownloadDirPath(&iframe_download_dir_path);
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_CONFIG_GetIframeDownloadDirPath() status = %d, iframe_download_dir_path = %s", status, iframe_download_dir_path));

    if(status == SYSTEM_STATUS_OK)
    {
        status = tnl_create_dir(iframe_download_dir_path, S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH );
        //status = tnl_create_dir(iframe_download_dir_path, S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP );

    }

    status = TNL_CONFIG_GetIframeDecodeDirPath(&iframe_decode_dir_path);
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_CONFIG_GetIframeDecodeDirPath() status = %d, iframe_decode_dir_path = %s", status, iframe_decode_dir_path));

    if(status == SYSTEM_STATUS_OK)
    {
        status = tnl_create_dir(iframe_decode_dir_path, S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH );
    }

    /* Download and decode directories are created. store the required path/filename prefix/suffix in global info. */
    sprintf(gTnlWorkerInfo.init_segment_filename_prefix_with_path, "%s%s", iframe_download_dir_path, TNL_INIT_SEGMENT_STORAGE_NAME_PREFIX);
    sprintf(gTnlWorkerInfo.init_segment_filename_suffix, "%s", TNL_INIT_SEGMENT_STORAGE_NAME_SUFFIX);
    sprintf(gTnlWorkerInfo.segment_filename_prefix_with_path, "%s%s", iframe_download_dir_path, TNL_SEGMENT_FILE_STORAGE_NAME_PREFIX);
    sprintf(gTnlWorkerInfo.segment_filename_suffix, "%s", TNL_SEGMENT_FILE_STORAGE_NAME_SUFFIX);
    sprintf(gTnlWorkerInfo.decoded_iframe_storage_filename_prefix_with_path, "%s%s", iframe_decode_dir_path, TNL_DECODED_IFRAME_FILE_STORAGE_NAME_PREFIX);
    sprintf(gTnlWorkerInfo.decoded_iframe_storage_filename_suffix, "%s", TNL_DECODED_IFRAME_FILE_STORAGE_NAME_SUFFIX);

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Required directories are created and stored required path/names. gTnlWorkerInfo.init_segment_filename_prefix_with_path = %s, init_segment_filename_suffix = %s, gTnlWorkerInfo.segment_filename_prefix_with_path = %s, gTnlWorkerInfo.segment_filename_suffix=%s", gTnlWorkerInfo.init_segment_filename_prefix_with_path, gTnlWorkerInfo.init_segment_filename_suffix, gTnlWorkerInfo.segment_filename_prefix_with_path,gTnlWorkerInfo.segment_filename_suffix));

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return status;

}

static int tnl_remove_dir(const char *path)
{
  int r = -1;

  DIAG_DECLARE_FUNCTION("tnl_remove_dir");
  DIAG_LOG_FN_ENTRY(gTnlSegmentId);

  if(NULL != path)
  {
    DIR *d = opendir(path);
    size_t path_len = strlen(path);

    if (d)
    {
        struct dirent *p;

        r = 0;
        while (!r && (p=readdir(d)))
        {
            int r2 = -1;
            char *buf = NULL;
            size_t len = 0;

            /* Skip the names "." and ".." as we don't want to recurse on them. */
            if (!strcmp(p->d_name, ".") || !strcmp(p->d_name, ".."))
               continue;

            len = path_len + strlen(p->d_name) + 2;
            buf = TNL_MEM_malloc(len);

            if (buf)
            {
                struct stat statbuf;

                memset(buf, 0, len);
                snprintf(buf, len, "%s/%s", path, p->d_name);

                if (!stat(buf, &statbuf))
                {
                    if (S_ISDIR(statbuf.st_mode))
                    {
                        /* No directories are expected inside /tmp/thumbnails/download Or tmp/thumbnails/decoded folders. */
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("!!! Found DIR(%s) inside : %s, Unexpected! Trying recursively deletion!!", buf, path));
                        r2 = tnl_remove_dir(buf);
                    }
                    else
                    {
                        //DIAG_LOG_TNL_INFO(gTnlSegmentId, (" removing file: %s", buf));
                        r2 = unlink(buf);
                    }
                }

                TNL_MEM_free(buf);
            }

            r = r2;
        }

        closedir(d);
    }

    if (!r)
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, (" Removing Directory : %s ", path) );
        r = rmdir(path);
        DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("rmdir(%s) status = %d, errono = [%s]",  path, r, strerror(errno)));
    }
  }

    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return r;
}

static SYSTEM_STATUS tnl_delete_directories()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    int rv = -1;
    char *iframe_download_dir_path = NULL;
    char *iframe_decode_dir_path = NULL;
    char cmd[TNL_DIR_PATH_NAME_LENGTH +5] = { 0 };

    DIAG_DECLARE_FUNCTION("tnl_delete_directories");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    status = TNL_CONFIG_GetIframeDownloadDirPath(&iframe_download_dir_path);
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_CONFIG_GetIframeDownloadDirPath() status = %d, iframe_download_dir_path = %s", status, iframe_download_dir_path));

    if(status == SYSTEM_STATUS_OK)
    {
        DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("going to delete dir : %s ",  iframe_download_dir_path));
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Actual Download Window start : %d end : %d; Decode Window start : %d end : %d ", gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end, gTnlWorkerDiagnosticsInfo.decodeWindowStart, gTnlWorkerDiagnosticsInfo.decodeWindowEnd));

        /* Only empty directory can be deleted with rmdir */
        rv = tnl_remove_dir((const char *) iframe_download_dir_path);

        if(0 == rv)
        {
            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("Successfully deleted tnl download dir %s", iframe_download_dir_path) );
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("ERROR while deleting tnl download dir!!! status=%d, errono = [%s]",  rv, strerror(errno)));
        }
    }

    status = TNL_CONFIG_GetIframeDecodeDirPath(&iframe_decode_dir_path);
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_CONFIG_GetIframeDecodeDirPath() status = %d, iframe_decode_dir_path = %s", status, iframe_decode_dir_path));

    if(status == SYSTEM_STATUS_OK)
    {
        DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("going to delete dir : %s ",  iframe_decode_dir_path));

        rv = tnl_remove_dir((const char *) iframe_decode_dir_path);
        if(0 == rv)
        {
            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("Successfully deleted tnl decode dir %s.", iframe_decode_dir_path) );
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("ERROR while deleting tnl decode dir!!! status=%d, errono = [%s]",  rv, strerror(errno)));
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return status;

}

static SYSTEM_STATUS tnl_itc_queue_create(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("tnl_itc_queue_create");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    status = SYSTEMITC_API_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_Init() failed, status = 0x%x", status));
    }
    else
    {
        status = SYSTEMITC_API_CreateEventQueue(&m_itc_queue);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_CreateEventQueue() failed, status = 0x%x", status));

            (void) SYSTEMITC_API_Term();
        }
        else
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("ITC queue %p created successfully", &m_itc_queue));
            m_queue_created = true;
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return status;
}

static void itc_queue_destroy(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("itc_queue_destroy");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    status = SYSTEMITC_API_DeleteEventQueue(&m_itc_queue);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_DeleteEventQueue() failed, status = 0x%x", status));
    }
    else
    {
        m_queue_created = false;
    }

    status = SYSTEMITC_API_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_Term() failed, status = 0x%x", status));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return;
}

static SYSTEM_STATUS tnl_thread_create(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("tnl_thread_create");

    status = SYSTEMUTIL_THR_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMUTIL_THR_Init() failed, status = 0x%x", status));
    }
    else
    {
        status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&m_thread, TNL_CONFIG_FILE_NAME, THREAD_NAME);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile(..., %s, %s) failed, status = 0x%x",
                                                TNL_CONFIG_FILE_NAME, THREAD_NAME, status));
        }
        else
        {
            m_thread_private_data.p_itc_queue = &m_itc_queue;

            status = SYSTEMUTIL_THR_Create(&m_thread, THREAD_NAME, TNL_WORKER_Thread, &m_thread_private_data, NULL);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Couldn't create TNL_WORKER_Thread. SYSTEMUTIL_THR_Create() failed, status = 0x%x", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("%s created successfully", THREAD_NAME));
            m_thread_running = true;
        }
        else
        {
            (void) SYSTEMUTIL_THR_Term();
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
    return status;
}

static void thread_destroy(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("thread_destroy");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Posting ITC_MSG_ID_TNL_EXIT_THREAD event to worker thread."));
    status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_TNL_EXIT_THREAD, NULL, 0);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_TNL_EXIT_THREAD, ...) failed, status = 0x%x", status));
    }
    else
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Waiting to exit from worker thread...."));
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(&m_thread, NULL)))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Failed to join %s thread", THREAD_NAME));
        }
        else
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Thread join success %s", THREAD_NAME));
            m_thread_running = false;
        }
    }

    status = SYSTEMUTIL_THR_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMUTIL_THR_Term() failed, status = 0x%x", status));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    DIAG_LOG_FN_EXIT(gTnlSegmentId, status);
}

static void *TNL_WORKER_Thread(void *data)
{
    ITC_Payload payload;
#ifdef ENABLE_LP64_SUPPORT
    size_t payload_size = sizeof(ITC_Payload);
    uintptr_t event = 0U;
#else
    uint32_t payload_size = sizeof(ITC_Payload);
    uint32_t event = 0U;
#endif
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    SYSTEMITC_API_QUEUE *itc_queue = ((ThreadPrivateData *)data)->p_itc_queue;

    DIAG_DECLARE_FUNCTION("TNL_WORKER_Thread");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("thread started with arg %p", data));

    do {
        status = SYSTEMITC_API_PendEvent(itc_queue, SYSTEMITC_API_PEND_FOREVER);
        if (!SYSTEM_STATUS_IS_OK(status))
        {

        }
        else
        {
            status = SYSTEMITC_API_ReadEvent(itc_queue, &event, &payload, &payload_size);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_ReadEvent() failed, status = 0x%x", status));
            }
            else
            {
                switch (event) {
                    case ITC_MSG_ID_TNL_EXIT_THREAD :
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("received message ITC_MSG_ID_TNL_EXIT_THREAD"));
                        break;
                    case ITC_MSG_ID_TNL_ASSET_INFO :
                        {
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("received message ITC_MSG_ID_TNL_ASSET_INFO"));
                            handle_tnl_assetinfo(&payload.assetinfo_payload);
                        } break;
                    case ITC_MSG_ID_TNL_DOWNLOAD_STATUS :
                        {
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("received message ITC_MSG_ID_TNL_DOWNLOAD_STATUS"));
                            handle_tnl_downloadstatus(&payload.downloadstatus_payload);
                        } break;
                    case ITC_MSG_ID_TNL_DECODE_AND_CLEANUP_REQUEST :
                        {
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("received message ITC_MSG_ID_TNL_DECODE_AND_CLEANUP_REQUEST"));
                            handle_tnl_decode_and_cleanup_request(&payload.decode_request_payload);
                        } break;
                    case ITC_MSG_ID_TNL_POSITION_CHANGE :
                         {
                             DIAG_LOG_TNL_MIL(gTnlSegmentId, ("received message ITC_MSG_ID_TNL_POSITION_CHANGE"));
                             handle_tnl_position_change(&payload.position_payload);
                         } break;
                    case ITC_MSG_ID_TNL_UPDATE_ACT_WINDOW :
                         {
                             DIAG_LOG_TNL_MIL(gTnlSegmentId, ("received message ITC_MSG_ID_TNL_UPDATE_ACT_WINDOW"));
                             handle_tnl_update_actualWindow(&payload.update_actWindow_payload);
                         } break;
                    default :
                        {
                            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("Received unknown event: %u", event));
                        } break;
                }
            }
        }
    } while(SYSTEM_STATUS_IS_OK(status) && (event != ITC_MSG_ID_TNL_EXIT_THREAD));

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("thread is exiting"));

    SYSTEMUTIL_THR_Exit(NULL);
    return NULL;
}

static void delete_dld_segment(int start,int end)
{
    char out_file[MAX_TNL_URL_LEN] = {0};
    int ret,file_idx = 0;

    DIAG_DECLARE_FUNCTION("delete_dld_segment");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("delStartSegment = %u, delEndsegment = %u", start, end));

    for (file_idx=start;file_idx<=end;file_idx++)
    {
        if((file_idx >= 0) && (file_idx < gTnlWorkerInfo.numIframes))
        {
            GET_SEG_DOWNLOAD_FILE_PATH(out_file,file_idx);

            ret = unlink(out_file);
            if(ret)
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Delete failed for %s reason:%d", out_file,ret));
            }
        }
    }
}

static TNL_Download_window align_actual_window(void)
{
    TNL_Download_window to_download = {-1,-1};

    DIAG_DECLARE_FUNCTION("align_actual_window");
    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("OLD ActualWindow start : %d end : %d",gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end));

    if(gTnlWorkerInfo.actualWindow.end < gTnlWorkerInfo.desiredWindow.start)
    {
        /* Actual window is beyond left of Desired window */
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Actual window is beyond left of Desired window"));
        delete_dld_segment(gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end);
        /* What we have already */
        gTnlWorkerInfo.actualWindow.start = gTnlWorkerInfo.actualWindow.end = -1;
        /* What we need to download */
        to_download.start = gTnlWorkerInfo.desiredWindow.start;
        to_download.end = gTnlWorkerInfo.desiredWindow.end;
    }
	else if((gTnlWorkerInfo.actualWindow.start <= gTnlWorkerInfo.desiredWindow.start)
         && (gTnlWorkerInfo.actualWindow.end < gTnlWorkerInfo.desiredWindow.end))
    {
        /* Actual window is to left of Desired window */
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Actual window is to left of Desired window"));
        if(gTnlWorkerInfo.actualWindow.start < gTnlWorkerInfo.desiredWindow.start)
        {
            delete_dld_segment(gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.desiredWindow.start-1);
        }
        /* What we have already */
        gTnlWorkerInfo.actualWindow.start = gTnlWorkerInfo.desiredWindow.start;
        /* What we need to download */
        to_download.start = gTnlWorkerInfo.actualWindow.end+1;
        to_download.end = gTnlWorkerInfo.desiredWindow.end;
    }
	else if((gTnlWorkerInfo.actualWindow.start > gTnlWorkerInfo.desiredWindow.start)
        && (gTnlWorkerInfo.actualWindow.end < gTnlWorkerInfo.desiredWindow.end))
    {
        /* Actual window is middle of Desired window */
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Actual window is in middle of Desired window"));
        /* Spl case, let's download trailing end */
        to_download.start = gTnlWorkerInfo.actualWindow.end+1;
        to_download.end = gTnlWorkerInfo.desiredWindow.end;
    }
    else if(gTnlWorkerInfo.actualWindow.start > gTnlWorkerInfo.desiredWindow.end)
    {
        /* Actual window is beyond right of Desired window */
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Actual window is beyond right of Desired window "));
        delete_dld_segment(gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end);
        /* What we have already */
        gTnlWorkerInfo.actualWindow.start = gTnlWorkerInfo.actualWindow.end = -1;
        /* What we need to download */
        to_download.start = gTnlWorkerInfo.desiredWindow.start;
        to_download.end = gTnlWorkerInfo.desiredWindow.end;
    }
    else if((gTnlWorkerInfo.actualWindow.start > gTnlWorkerInfo.desiredWindow.start)
        && (gTnlWorkerInfo.actualWindow.end >= gTnlWorkerInfo.desiredWindow.end))
    {
        /* Actual window is to right of Desired window */
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Actual window is to right of Desired window"));
        if(gTnlWorkerInfo.actualWindow.end > gTnlWorkerInfo.desiredWindow.end)
        {
            delete_dld_segment(gTnlWorkerInfo.desiredWindow.end+1,gTnlWorkerInfo.actualWindow.end);
        }
        /* What we have already */
        gTnlWorkerInfo.actualWindow.end = gTnlWorkerInfo.desiredWindow.end;
        /* Spl case we download in reverse */
        to_download.end = gTnlWorkerInfo.desiredWindow.start;
        to_download.start = gTnlWorkerInfo.actualWindow.start-1;
    }
	else
    {
        /* windows match */
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("windows match "));
    }

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("NEW ActualWindow start : %d end : %d",gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end));
    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("ToDownloadWindow start : %d end : %d",to_download.start,to_download.end));

    return to_download;
}

static void update_desired_window(uint32_t mid,uint32_t window_width)
{
    uint32_t threshold = window_width/2;

    DIAG_DECLARE_FUNCTION("update_desired_window");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Update DesiredWindow mid:%d ",mid));

    /* Define either side of window */
    gTnlWorkerInfo.desiredWindow.start = ((int)(mid - threshold) < 0) ? 0:(mid - threshold);
    /* As window counts from 0, end is 1 less than width */
    gTnlWorkerInfo.desiredWindow.end = ((mid + threshold) > (gTnlWorkerInfo.numIframes-1)) ? (gTnlWorkerInfo.numIframes-1) : ((mid + threshold)-1);

    /* Carry-forward unused capacity to other side of window */
    if((int)(mid - threshold) < 0)
    {
        gTnlWorkerInfo.desiredWindow.end += (threshold - mid);
        /* Trim invalid after carry-forward */
        if(gTnlWorkerInfo.desiredWindow.end > (gTnlWorkerInfo.numIframes-1))
        {
            gTnlWorkerInfo.desiredWindow.end = (gTnlWorkerInfo.numIframes-1);
        }
    }
    else if((mid + threshold) > (gTnlWorkerInfo.numIframes-1))
    {
        gTnlWorkerInfo.desiredWindow.start -= (mid + threshold) - (gTnlWorkerInfo.numIframes-1);
        /* Trim invalid after carry-forward */
        if(gTnlWorkerInfo.desiredWindow.start < 0)
        {
            gTnlWorkerInfo.desiredWindow.start = 0;
        }
    }

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Updated DesiredWindow start:%d end:%d",gTnlWorkerInfo.desiredWindow.start,gTnlWorkerInfo.desiredWindow.end));
}

static SYSTEM_STATUS tnl_get_current_position(AVCU_API_TNL_POSITION_REQUEST *pos_request)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = gTnlWorkerInfo.avcuSessionCallback(gTnlWorkerInfo.avcuSessionHandle, TNL_EVENT_TYPE_REQUEST_POSITION_PARAM, pos_request);
    if(status == AVCU_API_STATUS_OK)
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("position successfully read from abr"));
        status = SYSTEM_STATUS_OK;
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("unable to get positio from AVCU status:%x.", status));
    }

    return status;
}

static SYSTEM_STATUS tnl_get_segment_url(uint32_t segment_num, char* url)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    AVCU_API_TNL_IFRAME_DETAILS_REQUEST iframeDetailsRequest;
    uint32_t count = 0;
    uint32_t max_retries = 0;

    if( (NULL != url) && (segment_num < gTnlWorkerInfo.numIframes) )
    {
        if(NULL != gTnlWorkerInfo.iframe_segment_info.segmentUrlList)
        {
            if(!( ( ((int32_t)segment_num) >= gTnlWorkerInfo.iframe_segment_info.segmentStart) && ( ((int32_t)segment_num) <= gTnlWorkerInfo.iframe_segment_info.segmentEnd) ) )
            {
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Requested segment(%u) url is not available in thumbnail handler. Get it from abr. tnl handler has urls from start=%d, end=%d", segment_num, gTnlWorkerInfo.iframe_segment_info.segmentStart, gTnlWorkerInfo.iframe_segment_info.segmentEnd));

                /* requested segment url is not available in thumbnail handler. */
                iframeDetailsRequest.requestType = AVCU_ABR_URI_RANGE_REQUEST;
                iframeDetailsRequest.startSegmentId = (unsigned long) gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[segment_num].segmentId;
                iframeDetailsRequest.count = (uint32_t) TNL_NUM_IFRAME_SEGMENT_DEATILS_TO_BE_REQUESTED;
                iframeDetailsRequest.requestId = segment_num;
                iframeDetailsRequest.segmentUrlListCount = TNL_NUM_IFRAME_SEGMENT_DEATILS_TO_BE_REQUESTED;
                iframeDetailsRequest.segmentUrlFilledCount = 0;;
                iframeDetailsRequest.sizeAllocatedForSingleUrl = TNL_CONFIG_HTTP_MAX_URL_LENGTH;
                iframeDetailsRequest.segmentUrlList = gTnlWorkerInfo.iframe_segment_info.segmentUrlList;

                TNL_CONFIG_GetIframeSegmentUrlReadRetries(&max_retries);

                do
                {
                    if(count >= 1)
                    {
                        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("sleep for 100 ms before url retry"));
                        usleep(WAIT_TIME_IN_MS_BEFORE_URL_READ_RETRY);
                    }

                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("attempt = %d, max_retries = %u, tnl_get_segment_url(): calling TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS: startSegmentId = %lu, count = %u", count, max_retries, iframeDetailsRequest.startSegmentId, iframeDetailsRequest.count));
                    status = gTnlWorkerInfo.avcuSessionCallback(gTnlWorkerInfo.avcuSessionHandle, TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS, &iframeDetailsRequest);
                    count++;

                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("AFTER tnl_get_segment_url():TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS: status = %d, count = %d, iframeDetailsRequest.segmentUrlFilledCount = %d", status, count, iframeDetailsRequest.segmentUrlFilledCount));

                } while ((status != AVCU_API_STATUS_OK) && (!gTnlWorkerInfo.isTerminationInProgress) && (count <= (max_retries + 1)) );

                if( (status == AVCU_API_STATUS_OK) && (iframeDetailsRequest.segmentUrlFilledCount > 0) )
                {
                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Segment url is successfully read from abr"));

                    gTnlWorkerInfo.iframe_segment_info.segmentStart = (int32_t) segment_num;
                    gTnlWorkerInfo.iframe_segment_info.segmentEnd = gTnlWorkerInfo.iframe_segment_info.segmentStart + ((int32_t)iframeDetailsRequest.segmentUrlFilledCount)-1;
                    status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("unable to get the segment URL from AVCU for startSegmentId = %lu, startIndex = %u, count = %u, Can't proceed with further downloads.", iframeDetailsRequest.startSegmentId, segment_num, iframeDetailsRequest.count));

                    status = SYSTEM_STATUS_NOT_OK;
                }
            }

            if(status == SYSTEM_STATUS_OK)
            {
                uint32_t index = (uint32_t)( (int32_t)segment_num - gTnlWorkerInfo.iframe_segment_info.segmentStart);

                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("index = %u, gTnlWorkerInfo.iframe_segment_info.segmentStart = %d", index, gTnlWorkerInfo.iframe_segment_info.segmentStart));
                /* requested segment url is now available in thumbnail handler. */
                sprintf(url,"%s", (gTnlWorkerInfo.iframe_segment_info.segmentUrlList + (index*gTnlWorkerInfo.iframe_segment_info.sizeAllocatedForSingleUrl) ));
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Segment%u url = %s.", segment_num, url));
            }
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("gTnlWorkerInfo.iframe_segment_info.segmentUrlList is NULL. Should not happen!!!"));
            status = SYSTEM_STATUS_NOT_OK;
        }
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("input to function(url) is NULL or Requested segmet index is > gTnlWorkerInfo.numIframes. Should not happen!!!"));
        status = SYSTEM_STATUS_NOT_OK;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status = 0x%x", status));
    return status;
}

static void download_next(TNL_HTTP_REQUEST_DETAILS *reqDetails)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint32_t init_seg_index_of_new_segment = 0;
    bool is_init_seg_download_needed = false;
    TNL_HTTP_REQUEST_DETAILS  *loc_request_details = NULL;

    DIAG_DECLARE_FUNCTION("download_next");

    if(reqDetails->segmentNum <= reqDetails->lastSegmentNumToBeDownloaded)
    {
        init_seg_index_of_new_segment = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[reqDetails->segmentNum].initSegIndex;

        if(init_seg_index_of_new_segment < gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount)
        {
            if(gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index_of_new_segment].is_downloaded == false)
            {
                is_init_seg_download_needed = true;
            }
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Index of the next init segmet to be downloaded is > iframeSegmentInitCount!. ERROR!! init_seg_index_of_new_segment = %u, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount = %u", init_seg_index_of_new_segment, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount));
        }
    }

    if(!is_init_seg_download_needed)
    {
        /* download next segment */
        download_segment(reqDetails);
    }
    else
    {
        /* download next init segment */
        reqDetails->is_init_segment = true;
        reqDetails->initSegmentIndex = init_seg_index_of_new_segment;
        memset(reqDetails->objectUrl, 0, sizeof(reqDetails->objectUrl));
        memcpy(reqDetails->objectUrl, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index_of_new_segment].uri, (size_t)gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index_of_new_segment].uriLength);

        if(!gTnlWorkerInfo.isTerminationInProgress)
        {
            // Copy to local struct and pass it through tnl_dwlder_dwld()
            loc_request_details = (TNL_HTTP_REQUEST_DETAILS *) TNL_MEM_malloc(sizeof(TNL_HTTP_REQUEST_DETAILS));
            if(loc_request_details != NULL)
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Allocate memory 0x%x for init_seg %u", loc_request_details, reqDetails->initSegmentIndex));
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("0x%x :: 0x%x", reqDetails, loc_request_details));

                memset(loc_request_details, 0, sizeof(TNL_HTTP_REQUEST_DETAILS));
                memcpy(loc_request_details, reqDetails, sizeof(TNL_HTTP_REQUEST_DETAILS));
                gTnlWorkerInfo.bgUserDataHandle = loc_request_details;

                status = TNL_DOWNLOADER_Download(loc_request_details);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    /* Free allocated memory and stored object here if tnl_dwlder_dwld() fails
                     * otherwise free allocated mem and stored object when tnl_download_status()
                     * will be processed.
                     */
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("Free allocated memory 0x%x as tnl download gets failed.", loc_request_details));
                    TNL_MEM_free(loc_request_details);
                    loc_request_details = NULL;
                    gTnlWorkerInfo.bgUserDataHandle = NULL;
                }
                else
                {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_WORKER issues download request for init_seg=%u", loc_request_details->initSegmentIndex));
                }
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Failed to allocate memory for init_seg:%u", reqDetails->initSegmentIndex));
            }
        }
        else
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("No need for further download as worker term is started, so exiting."));
        }
   }
}

static void download_segment(TNL_HTTP_REQUEST_DETAILS *reqDetails)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;
    TNL_HTTP_REQUEST_DETAILS  *loc_request_details = NULL;

    DIAG_DECLARE_FUNCTION("download_segment");

    if(reqDetails->segmentNum <= reqDetails->lastSegmentNumToBeDownloaded)
    {
        memset(reqDetails->objectUrl, 0, sizeof(reqDetails->objectUrl));

        status = tnl_get_segment_url(reqDetails->segmentNum, &(reqDetails->objectUrl[0]) );
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("After tnl_get_segment_url for segment%u, url:%s, status = 0x%x", reqDetails->segmentNum, reqDetails->objectUrl, status));

        if (status == SYSTEM_STATUS_OK)
        {
            if(!gTnlWorkerInfo.isTerminationInProgress)
            {
                // Copy to local struct and pass it through tnl_dwlder_dwld()
                loc_request_details = (TNL_HTTP_REQUEST_DETAILS *) TNL_MEM_malloc(sizeof(TNL_HTTP_REQUEST_DETAILS));
                if(loc_request_details != NULL)
                {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Allocate memory 0x%x for segmentNum %u", loc_request_details, reqDetails->segmentNum));
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("0x%x :: 0x%x", reqDetails, loc_request_details));

                    memset(loc_request_details, 0, sizeof(TNL_HTTP_REQUEST_DETAILS));
                    memcpy(loc_request_details, reqDetails, sizeof(TNL_HTTP_REQUEST_DETAILS));
                    gTnlWorkerInfo.bgUserDataHandle = loc_request_details;

                    status = TNL_DOWNLOADER_Download(loc_request_details);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        /* Free allocated memory and stored object here if tnl_dwlder_dwld() fails
                         * otherwise free allocated mem and stored object when tnl_download_status()
                         * will be processed.
                         */
                        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("Free allocated memory 0x%x as tnl download gets failed.", loc_request_details));
                        TNL_MEM_free(loc_request_details);
                        loc_request_details = NULL;
                        gTnlWorkerInfo.bgUserDataHandle = NULL;
                    }
                    else
                    {
                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_WORKER issues download request for segment=%d", loc_request_details->segmentNum));
                    }
                }
                else
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Failed to allocate memory for segmentNum %u", reqDetails->segmentNum));
                }
            }
            else
            {
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("No need for further download as worker term is started, so exiting."));
            }
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("unable to get the segment URL from AVCU for segment=%d, Can't proceed with further downloads.", reqDetails->segmentNum));
        }
    }
    else
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL_ASYNC_RESULT_COMPLETE for last segment_number = %d. Completed all I-Frame downloads", reqDetails->segmentNum));
        DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("============ Last segment(segment_number = %d) Downloaded successfully.============ ", reqDetails->segmentNum));
    }
}

static void schedule_dldwindow_timer(uint32_t reqDetails,int delay)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMALARM_ALARM_INFO  alarm_info;

    DIAG_DECLARE_FUNCTION("schedule_dldwindow_timer");

    if(gTnlWorkerInfo.actWindowRefreshTimer != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        SYSTEMALARM_Cancel(gTnlWorkerInfo.actWindowRefreshTimer);
        gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;
    }
    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.user_data = reqDetails;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.alarm_data.rel_info.callback = dldwindow_timer_callback;
    alarm_info.alarm_data.rel_info.timeout = delay;

    if(!gTnlWorkerInfo.isTerminationInProgress)
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Scheduling timer with delay:%d and reqDetails ptr 0x%x",delay, reqDetails));
        status = SYSTEMALARM_Set(&alarm_info,&gTnlWorkerInfo.actWindowRefreshTimer);
        if (!(SYSTEM_STATUS_IS_OK (status)))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Scheduling timer failed :%x", status));
        }
    }
}

void dldwindow_timer_callback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;
    ITC_Payload payload;
    TNL_HTTP_REQUEST_DETAILS * reqDetails = (TNL_HTTP_REQUEST_DETAILS *)aCallbackData;

    DIAG_DECLARE_FUNCTION("dldwindow_timer_callback");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("In callback. reqDetails ptr = 0x%x", reqDetails));

    if(handle == gTnlWorkerInfo.actWindowRefreshTimer)
    {
        /* Reset as this instance is over. Next will be scheduled in below event */
        gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;

        if(NULL != reqDetails)
        {
            payload.update_actWindow_payload.reqDetails = reqDetails;

            status = SYSTEMITC_API_PostEvent(&m_itc_queue, ITC_MSG_ID_TNL_UPDATE_ACT_WINDOW, &payload, sizeof(payload));
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("SYSTEMITC_API_PostEvent(ITC_MSG_ID_TNL_UPDATE_ACT_WINDOW, ...) failed, status = 0x%x", status));
            }
        }
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Timer handle mismatch! Skip this event"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
}

static void handle_tnl_update_actualWindow(ITC_UpdateActWindowPayload *payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    AVCU_API_TNL_POSITION_REQUEST pos_request;
    TNL_Download_window to_download = {-1,-1};
    TNL_HTTP_REQUEST_DETAILS * reqDetails = payload->reqDetails;
    uint32_t mid = 0;

    DIAG_DECLARE_FUNCTION("handle_tnl_update_actualWindow");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("IN: handle_tnl_update_actualWindow()"));

    if(!gTnlWorkerInfo.isTerminationInProgress)
    {
        if( (gTnlWorkerInfo.actWindowRefreshTimer != SYSTEMALARM_HANDLE_ILLEGAL) ||
            ((gTnlWorkerInfo.isScrubbingMode == true)) ||
            (TNL_DOWNLOADER_GetDownloadStatus() == TNL_HTTP_TRANSFER_IN_PROGRESS)
           )
        {
            /* Stale event */
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Stale event! Not handling."));
            return;
        }

        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("handle_tnl_update_actualWindow(): calling tnl_get_current_position()\n"));
        status = tnl_get_current_position(&pos_request);
        if(status == SYSTEM_STATUS_OK)
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("position successfully read from avcu pos:%d(%02d:%02d:%02d) mid:%d",  \
                                                pos_request.position,
                                                pos_request.position/HOURS,
                                                ((pos_request.position%HOURS)>=MINS)?((pos_request.position%HOURS)/MINS):0,
                                                (pos_request.position%MINS)/SECS,
                                                (pos_request.position/gTnlWorkerInfo.dldWindowSeekInterval)));
            mid = (pos_request.position / gTnlWorkerInfo.dldWindowSeekInterval);

            update_desired_window(mid,gTnlWorkerInfo.dldWindowSize);

            to_download = align_actual_window();
            if((to_download.start >= 0) && (to_download.end >= 0))
            {
                reqDetails->segmentNum = to_download.start;
                reqDetails->retryCount = 0;
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling download_next with reqDetails ptr 0x%x", reqDetails));
                download_next(reqDetails);
            }
            else
            {
                if(!gTnlWorkerInfo.isScrubbingMode)
                {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Scheduling timer, AFTER nothing left to download with reqDetails ptr 0x%x", reqDetails));
                    schedule_dldwindow_timer((uint32_t)reqDetails,gTnlWorkerInfo.dldWindowSeekInterval);
                }
                else
                {
                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("In scrubbing mode. Not Scheduling timer as nothing to download."));
                }
            }
        }
        else
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Unable to determine mid for desired. so Scheduling timer to try later with reqDet ptr 0x%x", reqDetails));
            schedule_dldwindow_timer((uint32_t)reqDetails,gTnlWorkerInfo.dldWindowSeekInterval);
        }
    }
    else
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("tnl worker is terminated, so exiting."));
    }

    return;
}

static void handle_tnl_assetinfo(ITC_AssetInfoPayload *payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t seg_list_start_index = 0;
    bool is_init_seg_index_update_needed = false;
    uint32_t total_segments_count_in_initlist = 0;
    TNL_Download_window to_download = {-1,-1};
    TNL_HTTP_REQUEST_DETAILS  *loc_request_details = NULL;

    DIAG_DECLARE_FUNCTION("handle_tnl_assetinfo");

    if(!gTnlWorkerInfo.isTerminationInProgress)
    {
        /* In case of VOD, asset Info will be received only once. We can trigger
        init segment download from here and normal segment downloads can be triggered
        once the init segment is successfully downloaded. */

        /* Save the asset info to handle segment downloads.*/
        if( (!(gTnlWorkerInfo.assetInfoReceived) ) || ( (NULL == gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList) && (NULL == gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList)) )
        {
            memcpy(&(gTnlWorkerInfo.assetInfo), &(payload->assetInfo), sizeof(TNL_ASSET_INFO));

            gTnlWorkerInfo.assetInfoReceived = true;

            if( (NULL != payload->assetInfo.iframeInfo.iframeSegmentList) && (payload->assetInfo.iframeInfo.iframeSegmentListCount > 0) && (payload->assetInfo.iframeInfo.iframeSegmentInitCount > 0) && (NULL != payload->assetInfo.iframeInfo.iframeSegmentInitList) )
            {
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("assetInfo.iframeInfo.iframeSegmentListCount = %u, assetInfo.iframeInfo.iframeSegmentInitCount = %u", payload->assetInfo.iframeInfo.iframeSegmentListCount, payload->assetInfo.iframeInfo.iframeSegmentInitCount));

                gTnlWorkerInfo.numIframes = payload->assetInfo.iframeInfo.iframeSegmentListCount;

                for(i = 0; i < payload->assetInfo.iframeInfo.iframeSegmentInitCount; i++)
                {
                    /* iframeSegmentInitCount will be equal to the number of periods in the asset. For a multi period content, each entry in assetInfo.iframeInfo.iframeSegmentInitList with a non null uri contains iframe adaptation sets. */
                     DIAG_LOG_TNL_MIL(gTnlSegmentId, ("i = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex = %u, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].uri = %s", i, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uri));

                    if( (0 != payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength) && (NULL != payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uri) )
                    {
                        gTnlWorkerInfo.numIframeInitSegments++;
                        gTnlWorkerInfo.totalIframeDurationInMs += payload->assetInfo.iframeInfo.iframeSegmentInitList[i].duration;
                        total_segments_count_in_initlist += payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount;

                        for(j = payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex; j < (payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex + payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount); j++)
                        {
                            /* j must be < payload->assetInfo.iframeInfo.iframeSegmentListCount. */
                            if(j < payload->assetInfo.iframeInfo.iframeSegmentListCount)
                            {
                                gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[j].initSegIndex = i;
                                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[%u].initSegIndex = %u", j, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[j].initSegIndex));
                            }
                            else
                            {
                                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("segment index pointed by iframeSegmentInitList[%u] is >= assetInfo.iframeInfo.iframeSegmentListCount(%u), j = %u. Should not happen!!", i, payload->assetInfo.iframeInfo.iframeSegmentListCount, j));
                            }
                        }
                    }
                }

                /* gTnlWorkerInfo.numIframes should be equal to the sum of all counts inside gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[i]._count */
                if(total_segments_count_in_initlist != gTnlWorkerInfo.numIframes)
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("total count of iframe segments in the initList is not matching with the total segments count in the segmentList. ERROR!!! gTnlWorkerInfo.numIframes = %u, total_segments_count_in_initlist = %u", gTnlWorkerInfo.numIframes, total_segments_count_in_initlist));
                }

                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("gTnlWorkerInfo.numIframes = %u, gTnlWorkerInfo.numIframeInitSegments = %u, total_segments_count_in_initlist = %u", gTnlWorkerInfo.numIframes, gTnlWorkerInfo.numIframeInitSegments, total_segments_count_in_initlist));

                if( (gTnlWorkerInfo.numIframeInitSegments > 0) && (gTnlWorkerInfo.numIframes > 0) )
                {
                    gTnlWorkerInfo.reqDetails.lastSegmentNumToBeDownloaded = gTnlWorkerInfo.numIframes - 1;

                    /* Now align desiredWindow around the latest position notification. */
                    update_desired_window((uint32_t)(gTnlWorkerInfo.position/(uint64_t)gTnlWorkerInfo.dldWindowSeekInterval),gTnlWorkerInfo.dldWindowSize) ;

                    /* Align actual window w.r.t desried window */
                    to_download = align_actual_window();

                    DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("After align_actual_window(): to_download.start = %u, to_download.end = %u, gTnlWorkerInfo.numIframes = %u", to_download.start, to_download.end, gTnlWorkerInfo.numIframes));

                    if( (to_download.start >= 0) && (to_download.start < gTnlWorkerInfo.numIframes) &&
                        (to_download.end >= 0) && (to_download.end < gTnlWorkerInfo.numIframes)
                        )
                    {
                        /* Segment num to be downloaded after INIT */
                        gTnlWorkerInfo.reqDetails.segmentNum = to_download.start;
                        gTnlWorkerInfo.reqDetails.retryCount = 0;

                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Calling download_next() from the very first asset info callback. Init segment download should start now."));
                        download_next(&(gTnlWorkerInfo.reqDetails));
                    }
                    else
                    {
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("No downloads are initiated as to_download.start and to_download.end are not within the desired limits. Should not happen!!"));
                    }
                }
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("NULL iframeSegmentList/iframeSegmentInitList OR iframeSegmentListCount/.iframeSegmentInitCount <= 0. Unable to proceed with tnl downloads."));
            }
        }
        else
        {
            /* We will receive asset info more than once for restart services. We have to add the newly reported
             * segments to the map with each callback, and trigger new segment downloads if required. */
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("ASSET INFO - MULTIPLE: payload->assetInfo.iframeInfo.iframeSegmentListCount = %u", payload->assetInfo.iframeInfo.iframeSegmentListCount));

            for(i = 0; i < payload->assetInfo.iframeInfo.iframeSegmentInitCount; i++)
            {
                /* iframeSegmentInitCount will be equal to the number of periods in the asset. For a multi period content, each entry in assetInfo.iframeInfo.iframeSegmentInitList with a non null uri contains iframe adaptation sets. */
                 DIAG_LOG_TNL_MIL(gTnlSegmentId, ("ASSET INFO - MULTIPLE: i = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex = %u, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].uri = %s", i, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uri));

                if( (0 != payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength) && (NULL != payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uri) )
                {
                    total_segments_count_in_initlist += payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount;
                }
            }

            /* This case is expected only for restart services.
             * Store the new segments and free the unwanted mem allocations. */
            if( (payload->assetInfo.iframeInfo.iframeSegmentListCount > gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount) && (NULL != payload->assetInfo.iframeInfo.iframeSegmentList) && (payload->assetInfo.iframeInfo.iframeSegmentListCount > 0) && (payload->assetInfo.iframeInfo.iframeSegmentInitCount > 0) && (NULL != payload->assetInfo.iframeInfo.iframeSegmentInitList) )
            {
                DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("ASSET INFO received again with more number of iframe segments. received assetInfo.iframeInfo.iframeSegmentListCount = %u, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount = %u, received assetInfo.iframeInfo.iframeSegmentInitCount = %u, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount = %u", payload->assetInfo.iframeInfo.iframeSegmentListCount, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount, payload->assetInfo.iframeInfo.iframeSegmentInitCount, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount));

                gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList = (TNL_SEGMENT_INFO *)TNL_MEM_realloc(gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList, payload->assetInfo.iframeInfo.iframeSegmentListCount * sizeof(TNL_SEGMENT_INFO));
                if( ( NULL != gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList) && (NULL != gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList) )
                {
                    /* Store the new segments. */
                    memcpy(&(gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount]), &(payload->assetInfo.iframeInfo.iframeSegmentList[gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount]), (sizeof(TNL_SEGMENT_INFO) * (payload->assetInfo.iframeInfo.iframeSegmentListCount - gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount)));

                    /* update the new segments init segment indexes inside the segment info map */
                    for(i = (gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount-1); i < payload->assetInfo.iframeInfo.iframeSegmentInitCount; i++)
                    {
                        /* iframeSegmentInitCount will be equal to the number of periods in the asset. For a multi period content, each entry in assetInfo.iframeInfo.iframeSegmentInitList with a non null uri contains iframe adaptation sets. */
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("i = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex = %u, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength = %u, assetInfo.iframeInfo.iframeSegmentInitList[i].uri = %s", i, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength, payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uri));

                        if( (0 != payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uriLength) && (NULL != payload->assetInfo.iframeInfo.iframeSegmentInitList[i].uri) )
                        {
                            if(i < gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount)
                            {
                                if(payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount > gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount)
                                {
                                    // This means new segments got added which belongs to this init segment.
                                    // We need to store this init segmnet index to the newly added segments.
                                    seg_list_start_index = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex + gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount;
                                    is_init_seg_index_update_needed = true;
                                    gTnlWorkerInfo.totalIframeDurationInMs += (payload->assetInfo.iframeInfo.iframeSegmentInitList[i].duration - gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].duration);
                                }
                            }
                            else
                            {
                                gTnlWorkerInfo.numIframeInitSegments++;
                                gTnlWorkerInfo.totalIframeDurationInMs += payload->assetInfo.iframeInfo.iframeSegmentInitList[i].duration;
                                seg_list_start_index = payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex;
                                is_init_seg_index_update_needed = true;
                            }

                            if(is_init_seg_index_update_needed)
                            {
                                for(j = seg_list_start_index; j < (payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListStartIndex + payload->assetInfo.iframeInfo.iframeSegmentInitList[i].segmentListCount); j++)
                                {
                                    /* j must be < payload->assetInfo.iframeInfo.iframeSegmentListCount. */
                                    if(j < payload->assetInfo.iframeInfo.iframeSegmentListCount)
                                   {
                                        gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[j].initSegIndex = i;
                                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("ASSET_INFO:MULTIPLE: gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[%u].initSegIndex = %u", j, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[j].initSegIndex));
                                    }
                                    else
                                    {
                                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("ASSET_INFO:MULTIPLE: segment index pointed by iframeSegmentInitList[%u] is >= assetInfo.iframeInfo.iframeSegmentListCount(%u), j = %u. Should not happen!!", i, payload->assetInfo.iframeInfo.iframeSegmentListCount, j));
                                    }
                                }
                            }
                        }
                    }

                    /* Update the iframeSegmentListCount in gTnlWorkerInfo */
                    gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount = payload->assetInfo.iframeInfo.iframeSegmentListCount;

                    gTnlWorkerInfo.numIframes = payload->assetInfo.iframeInfo.iframeSegmentListCount;
                    gTnlWorkerInfo.reqDetails.lastSegmentNumToBeDownloaded = gTnlWorkerInfo.numIframes - 1;

                    if(total_segments_count_in_initlist != gTnlWorkerInfo.numIframes)
                    {
                        /* gTnlWorkerInfo.numIframes should be equal to the sum of all counts inside
                           gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[i]._count */
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("ASSET_INFO:MULTIPLE: total count of iframe segments in the initList is not matching with the total segments count in the segmentList. ERROR!!! gTnlWorkerInfo.numIframes = %u, total_segments_count_in_initlist = %u", gTnlWorkerInfo.numIframes, total_segments_count_in_initlist));
                    }

                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("ASSET_INFO:MULTIPLE: gTnlWorkerInfo.numIframes = %u, gTnlWorkerInfo.numIframeInitSegments = %u, total_segments_count_in_initlist = %u", gTnlWorkerInfo.numIframes, gTnlWorkerInfo.numIframeInitSegments, total_segments_count_in_initlist));

                    for(i = 0; i < gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount; i++)
                    {
                        /* Copy the download status of the existing init segments. */
                        payload->assetInfo.iframeInfo.iframeSegmentInitList[i].is_downloaded = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].is_downloaded;
                        if(NULL != gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].uri)
                        {
                            //free unwanted init uri mem
                            TNL_API_FreeMemory(gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[i].uri);
                        }
                    }

                    /* Now, free the old iframeInitInfo and store the new one in gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList */
                    TNL_API_FreeMemory((void *)(gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList));
                    gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList = payload->assetInfo.iframeInfo.iframeSegmentInitList;
                    gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount = payload->assetInfo.iframeInfo.iframeSegmentInitCount;

                    /* Free the memory allocated by httpplyr for iframeSegmentList. iframeSegmentInitList and init uris are stored in gTnlWorkerInfo.assetInfo.iframeInfo.*/
                    TNL_API_FreeMemory((payload->assetInfo.iframeInfo.iframeSegmentList));


                    if(NULL == gTnlWorkerInfo.bgUserDataHandle)
                    {
                        TNL_HTTP_REQUEST_DETAILS *reqDetails = &(gTnlWorkerInfo.reqDetails);

                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("MULTIPLE ASSET INFO: NO BG download in progress. Need to set timer/reset existing timer for triggering new segment downloads at the earliest."));

                        if(gTnlWorkerInfo.actWindowRefreshTimer != SYSTEMALARM_HANDLE_ILLEGAL)
                        {
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("MULTIPLE ASSET INFO: NO BG download in progress and TIMER is active. Reset timer for triggering further downloads at the earliest"));
                            SYSTEMALARM_Cancel(gTnlWorkerInfo.actWindowRefreshTimer);
                            gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;
                        }
                        else
                        {
                            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("MULTIPLE ASSET INFO: NO BG download in progress and NO TIMER is active. Why ? May be all the available segments were already downloaded/timer might have expired just before reaching here? Anyway new segments are available. Set Timer or Trigger the download of new segments from here."));
                        }

                        if (gTnlWorkerInfo.isScrubbingMode == true)
                        {
                            /* Timer event while in scrubbing mode. */
                            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("MULTIPLE ASSET INFO: In scrubbing mode. Triggering new downloads based on last decode request mid. gTnlWorkerInfo.lastDecodeRequestMid = %u", gTnlWorkerInfo.lastDecodeRequestMid));

                            /* Now align desiredWindow around scrubbing request mid */
                            update_desired_window(gTnlWorkerInfo.lastDecodeRequestMid, gTnlWorkerInfo.dldWindowSize);

                            to_download = align_actual_window();

                            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("MULTIPLE ASSET INFO: After align_actual_window: to_download.start = %d, to_download.end = %d", to_download.start, to_download.end));
                            if((to_download.start >= 0) && (to_download.end >= 0))
                            {
                                reqDetails->segmentNum = to_download.start;
                                reqDetails->retryCount=0;
                                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("MULTIPLE ASSET INFO: Calling download_next with reqDetails ptr 0x%x", reqDetails));
                                download_next(reqDetails);
                            }
                        }
                        else
                        {
                            /* Set timer with a delay of 10milli sec to trigger download of newly reported Segments. */
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("MULTIPLE ASSET INFO: Not in Scrubbing mode, Scheduling timer with delay of 10 milli sec and reqDet ptr 0x%x", reqDetails));
                            schedule_dldwindow_timer((uint32_t)reqDetails, 10);//Schedule time for 10 milli sec to trigger download.
                        }
                    }
                    else
                    {
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("MULTIPLE ASSET INFO: BG download in progress. New Segment downloads will be automatically taken care in the BG response callback. Exiting from Asset info callback."));
                    }
                }
                else
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("MULTIPLE ASSET INFO: global iframeSegmentList OR frameSegmentInitList is NULL!! "));
                    tnl_free_iframe_segmentInfo(&(payload->assetInfo.iframeInfo));
                }
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("MULTIPLE ASSET INFO: No change in iframeSegmentListCount in the new assetinfo callback or NULL iframeSegmentList/iframeSegmentInitList OR iframeSegmentListCount/.iframeSegmentInitCount <= 0. Not storing new segments."));
                /* free the memory allocated by httpplayer. */
                tnl_free_iframe_segmentInfo(&(payload->assetInfo.iframeInfo));
                return;
            }

        }
    }
    else
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("worker termination is in progress. So exiting."));
    }
}

static void updateWindow_downloadNext_or_wait(TNL_HTTP_REQUEST_DETAILS *reqDetails)
{
    bool cont_download = false;
    int32_t next_or_prev = -1;

    DIAG_DECLARE_FUNCTION("updateWindow_downloadNext_or_wait");

    if(reqDetails->is_init_segment)
    {
        /* After an init segment download, this function gets called only if the init segment download is successful.
         So we can directly set corresponding initSegment.is_downloaded = true. */
        gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[reqDetails->initSegmentIndex].is_downloaded = true;
        reqDetails->is_init_segment = false;
        cont_download = true;
    }
    else
    {
        /* Case where act_window is Initial and beyond left/right */
        if( (gTnlWorkerInfo.actualWindow.start == -1) &&
            (gTnlWorkerInfo.actualWindow.end == -1)
            )
        {
            gTnlWorkerInfo.lastDownloadedSegmentNum = (int32_t)reqDetails->segmentNum;
            gTnlWorkerInfo.actualWindow.start = gTnlWorkerInfo.actualWindow.end = (int32_t)reqDetails->segmentNum;
            /* download next */
            next_or_prev = gTnlWorkerInfo.actualWindow.end+1;
            if( (gTnlWorkerInfo.actualWindow.end < gTnlWorkerInfo.desiredWindow.end) &&
                (next_or_prev < gTnlWorkerInfo.numIframes) )
            {
                reqDetails->segmentNum = (uint32_t) next_or_prev;
                reqDetails->retryCount=0;
                cont_download = true;
            }
        }
        /* Case where act_window is to left */
        else if(gTnlWorkerInfo.actualWindow.end < gTnlWorkerInfo.desiredWindow.end)
        {
            gTnlWorkerInfo.lastDownloadedSegmentNum = (int32_t)reqDetails->segmentNum;
            gTnlWorkerInfo.actualWindow.end = (int32_t)reqDetails->segmentNum;
            /* download next */
            next_or_prev = gTnlWorkerInfo.actualWindow.end+1;
            if( (gTnlWorkerInfo.actualWindow.end < gTnlWorkerInfo.desiredWindow.end) &&
                (next_or_prev < gTnlWorkerInfo.numIframes) )
            {
                reqDetails->segmentNum = (uint32_t) next_or_prev;
                reqDetails->retryCount=0;
                cont_download = true;
            }
        }
        /* Case where act_window is to right */
        else if (gTnlWorkerInfo.desiredWindow.start < gTnlWorkerInfo.actualWindow.start)
        {
            gTnlWorkerInfo.lastDownloadedSegmentNum = (int32_t)reqDetails->segmentNum;
            gTnlWorkerInfo.actualWindow.start = (int32_t)reqDetails->segmentNum;
            /* download previous */
            next_or_prev = gTnlWorkerInfo.actualWindow.start-1;
            if( (gTnlWorkerInfo.desiredWindow.start < gTnlWorkerInfo.actualWindow.start) &&
                (next_or_prev >= 0) )
            {
                reqDetails->segmentNum = next_or_prev;
                reqDetails->retryCount=0;
                cont_download = true;
            }
        }
        else
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("ERROR!!! should not come here"));
        }
    }

    if(cont_download)
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling download_next with reqDetails ptr 0x%x   is_init_seg %u   segNum %u", reqDetails, reqDetails->is_init_segment, reqDetails->segmentNum));
        download_next(reqDetails);
    }
    else
    {
        if(!gTnlWorkerInfo.isScrubbingMode)
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Scheduling timer AFTER last segmt with reqDetails ptr 0x%x", reqDetails));
            schedule_dldwindow_timer((uint32_t)reqDetails,gTnlWorkerInfo.dldWindowSeekInterval);
        }
        else
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("In scrubbing mode. Not Scheduling timer AFTER last segmt."));
        }
    }
}

static void handle_tnl_downloadstatus(ITC_DownloadStatusPayload *payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    int max_retries = 0;
    bool  is_valid_response = false;
    bool  is_retry_needed = false;

#ifdef ANALYZE_TNL_TIMING
    {
        struct  timespec ts;
        unsigned long start_time=0;

        if(clock_gettime( CLOCK_MONOTONIC, &ts) != -1)
        {
            start_time = ( ts.tv_sec * 1000 ) + ( ts.tv_nsec / 1000000L);
        }
        else
        {
            printf("\n%s:%s:%d: time info NA  \n", __FILE__, __FUNCTION__, __LINE__);
        }
        printf("\nIN: handle_tnl_downloadstatus: response received at TIME(milli) = %lu, for segment = %u\n", start_time, payload->reqDetails->segmentNum);
        fflush(stdout);
}
#endif

    DIAG_DECLARE_FUNCTION("handle_tnl_downloadstatus");

    //Check valid response based on userData pointer in callback vs handle.
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("0x%x ::: 0x%x", gTnlWorkerInfo.bgUserDataHandle, payload->reqDetails));
    if(gTnlWorkerInfo.bgUserDataHandle == payload->reqDetails)
    {
        is_valid_response = true;
    }

    // If valid, then proceed with below 3 use cases (1. SUCCESS, 2. CANCEL, 3. ERROR)
    if(is_valid_response)
    {
        if(payload->response == TNL_ASYNC_RESULT_COMPLETE)
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("[TNL_ASYNC_RESULT_COMPLETE] for : is_init_segment = %d, segment_number = %d. Free memory of reqDetails 0x%x", payload->reqDetails->is_init_segment, payload->reqDetails->segmentNum, payload->reqDetails));

            // Free local memory and stored object here
            TNL_MEM_free(payload->reqDetails);
            payload->reqDetails = NULL;
            gTnlWorkerInfo.bgUserDataHandle = NULL;

            /* move on to Next segment */
            updateWindow_downloadNext_or_wait(&(gTnlWorkerInfo.reqDetails));
        }
        else if(payload->response == TNL_ASYNC_RESULT_CANCELLED)
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("[TNL_ASYNC_RESULT_CANCELLED] for : is_init_segment = %d, segment_number = %d. Free memory of reqDetails 0x%x", payload->reqDetails->is_init_segment, payload->reqDetails->segmentNum, payload->reqDetails));
            /* Request is cancelled. things are halted at this point */

            // Free local memory and stored object here
            TNL_MEM_free(payload->reqDetails);
            payload->reqDetails = NULL;
            gTnlWorkerInfo.bgUserDataHandle = NULL;
        }
        else
        {
            /* Error */
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_ASYNC_RESULT_<ERR> for : is_init_segment = %d, segment_number = %d", payload->reqDetails->is_init_segment, payload->reqDetails->segmentNum));

            TNL_CONFIG_GetHTTPConnectionRetries(&max_retries);

            if( (payload->response == TNL_ASYNC_RESULT_DNS_LOOKUP_FAILED) || (payload->response == TNL_ASYNC_RESULT_SERVER_UNREACHABLE) || (payload->response == TNL_ASYNC_RESULT_PROXY_UNREACHABLE) )
            {
                 DIAG_LOG_TNL_WARN(gTnlSegmentId, ("ERROR RESPONSE: response = %d,  segment_num = %u. wait for 100ms before retry.", payload->response, gTnlWorkerInfo.reqDetails.segmentNum));
                /* Wait for 100ms before retry */
                usleep(WAIT_TIME_IN_MS_BEFORE_RETRY_IN_NETWORK_DISCONNECTION);
                is_retry_needed = true;
            }
            else if(gTnlWorkerInfo.reqDetails.retryCount < max_retries)
            {
                is_retry_needed = true;
            }

            if(is_retry_needed)
            {
                /* Retry */
                payload->reqDetails->retryCount++;
                gTnlWorkerInfo.reqDetails.retryCount++;

                if(!gTnlWorkerInfo.isTerminationInProgress)
                {
                    status = TNL_DOWNLOADER_Download(payload->reqDetails);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        // Free allocated memory and stored object here if tnl_dwlder_dwld() fails.
                        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("Free allocated memory 0x%x as tnl download gets failed.", payload->reqDetails));
                        TNL_MEM_free(payload->reqDetails);
                        payload->reqDetails = NULL;
                        gTnlWorkerInfo.bgUserDataHandle = NULL;
                    }
                    else
                    {
                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_WORKER issues download RETRY:%d request for segment=%d",
                            payload->reqDetails->retryCount, payload->reqDetails->segmentNum));
                    }
                }
                else
                {
                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("No need of retry download as worker is terminated. So exiting."));
                }
            }
            else
            {
                /* Retry exhausted. Move on to next segment in case of non-init segments. */
                if(!payload->reqDetails->is_init_segment)
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Download failed! create dummy segment=%d", payload->reqDetails->segmentNum));
                    /* write dummy segment */
                    TNL_DOWNLOADER_WriteDummySegment(&(gTnlWorkerInfo.reqDetails));
                    /* move on to Next segment  */
                    updateWindow_downloadNext_or_wait(&(gTnlWorkerInfo.reqDetails));
                }
                else
                {
                    /* INIT segment failed. Don't trigger rest */
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Couldn't download init segment at index:%u (for segmentNum:%u) even after %u retries. Stopping the downloads here.", payload->reqDetails->initSegmentIndex, payload->reqDetails->segmentNum, payload->reqDetails->retryCount));
                }

                // Free local memory and stored object here
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("[Download failed with retry exhausted] Free memory for reqDetails 0x%x", payload->reqDetails));
                TNL_MEM_free(payload->reqDetails);
                payload->reqDetails = NULL;
                gTnlWorkerInfo.bgUserDataHandle = NULL;
            }
        }
    }
    else
    {
        // Stray response, so free the memory.
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("[Stray response] with is_init_segment = %d, segNum %u. So free the memory of reqDet 0x%x", payload->reqDetails->is_init_segment, payload->reqDetails->segmentNum, payload->reqDetails));
        TNL_MEM_free(payload->reqDetails);
        payload->reqDetails = NULL;
    }
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit"));
}

static void tnl_download_and_decode(ITC_DecodeRequestPayload *payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint32_t actual_url_count = 0;
    uint32_t startSegment = 0;
    char *urlList = NULL;
    uint32_t segmentCount = 0;
    uint32_t max_parallel_dnls_possible = 0;
    ITC_DecodeRequestPayload payload_od = {0};

    payload_od.avcuSessionHandle = payload->avcuSessionHandle;
    payload_od.startSegment = payload->startSegment;

    if(!gTnlWorkerInfo.isTerminationInProgress)
    {
        if( (payload->startSegment >= gTnlWorkerInfo.actualWindow.start) &&
            (payload->startSegment <= gTnlWorkerInfo.actualWindow.end) &&
            ((payload->startSegment+payload->segmentCount-1) > gTnlWorkerInfo.actualWindow.end) )
        {
            /* OD window is to right of Actual window */
            startSegment = gTnlWorkerInfo.actualWindow.end+1;
            segmentCount = payload->segmentCount - (startSegment - payload->startSegment);
            //Can decode the available segments first
            payload_od.startSegment = payload->startSegment;
            payload_od.segmentCount = payload->segmentCount - segmentCount;
            payload_od.frameLimit = payload_od.segmentCount;
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("decoding first %u segments", payload_od.segmentCount));
            tnl_decode(&payload_od);
        }
        else if(((payload->startSegment+payload->segmentCount-1) >= gTnlWorkerInfo.actualWindow.start) &&
                ((payload->startSegment+payload->segmentCount-1) <= gTnlWorkerInfo.actualWindow.end) &&
                (payload->startSegment < gTnlWorkerInfo.actualWindow.start) )
        {
            /* OD window is to left of Actual window */
            startSegment = payload->startSegment;
            segmentCount = gTnlWorkerInfo.actualWindow.start - payload->startSegment;
            //Can decode the available segments first
            payload_od.startSegment = gTnlWorkerInfo.actualWindow.start;
            payload_od.segmentCount = payload->segmentCount - segmentCount;
            payload_od.frameLimit = payload_od.segmentCount;
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("decoding first %u segments", payload_od.segmentCount));
            tnl_decode(&payload_od);
        }
        else if((payload->startSegment > gTnlWorkerInfo.actualWindow.end) ||
            ((payload->startSegment+payload->segmentCount-1) < gTnlWorkerInfo.actualWindow.start) )
        {
            /* OD window beyond actual window. shouldn't happen */
            startSegment = payload->startSegment;
            segmentCount = payload->segmentCount;
        }

        urlList = TNL_MEM_malloc(TNL_CONFIG_HTTP_MAX_URL_LENGTH * segmentCount);
        if(NULL != urlList)
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("startSegment = %u, segmentCount = %u", startSegment, segmentCount));

            status = tnl_get_segment_url_range(startSegment, segmentCount, urlList, &actual_url_count);

            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("actual_url_count = %u", actual_url_count));

            if(status == SYSTEM_STATUS_OK)
            {
                uint32_t num_segments_requested = 0;
                uint32_t count_to_be_requested = 0;
                uint32_t pending_seg_count = actual_url_count;
                uint32_t total_seg_count = actual_url_count;
                TNL_OD_REQUEST_INFO od_request_info = {0};
                uint32_t init_seg_index = 0;
                int32_t init_seg_count_to_download = 0;
                TNL_WORKER_Init_Urllist *init_url_list = NULL;
                TNL_OD_SEGMENT_INFO *od_dnl_segment_list = NULL;
                uint32_t start_segment = 0;
                uint32_t end_segment = 0;
                uint32_t i = 0;
                uint32_t j = 0;

                max_parallel_dnls_possible = TNL_DOWNLOADER_GetMaxParallelDownloadCount();

                /* Max number of init segments to be downloaded will be <= segmentCount */
                init_url_list = (TNL_WORKER_Init_Urllist *) TNL_MEM_malloc(sizeof(TNL_WORKER_Init_Urllist) * pending_seg_count);
                od_dnl_segment_list = (TNL_OD_SEGMENT_INFO*) TNL_MEM_malloc(2 * pending_seg_count * sizeof(TNL_OD_SEGMENT_INFO) );

                if( (NULL != init_url_list) && (NULL != od_dnl_segment_list) )
                {
                    uint32_t current_seg_num = 0;

                    memset(init_url_list, 0, (sizeof(TNL_WORKER_Init_Urllist) * pending_seg_count));
                    memset(od_dnl_segment_list, 0, (sizeof(TNL_OD_SEGMENT_INFO) * pending_seg_count * 2));

                    for(i = 0; i < pending_seg_count; i++)
                    {
                        current_seg_num = i + startSegment;

                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("current_seg_num = %u, iframeSegmentListCount = %u", current_seg_num, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount));

                        if((current_seg_num) < gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount)
                        {
                            /* init segment index of current segment */
                            init_seg_index = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[current_seg_num].initSegIndex;

                            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("current_seg_num = %u, iframeSegmentListCount = %u, init_seg_index = %u, iframeSegmentInitCount = %u", current_seg_num, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount, init_seg_index, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount));
                            if(( init_seg_index < gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount) && (!(gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index].is_downloaded)) )
                            {
                                if( (init_seg_count_to_download == 0) || ( (init_seg_count_to_download > 0) &&(init_seg_index != init_url_list[init_seg_count_to_download].initSegIndex) ) )
                                {
                                    init_url_list[init_seg_count_to_download].initSegIndex= init_seg_index;
                                    memcpy(init_url_list[init_seg_count_to_download].initUrl, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index].uri, (size_t)gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index].uriLength);
                                    init_url_list[init_seg_count_to_download].initUrl[gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[init_seg_index].uriLength] = '\0';
                                    /* set this segment details in od_dnl_segment_list structure */
                                    od_dnl_segment_list[j].isInitSegment = true;
                                    od_dnl_segment_list[j].initSegmentIndex = init_seg_index;
                                    od_dnl_segment_list[j].url = &(init_url_list[init_seg_count_to_download].initUrl);

                                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("j = %u, od_dnl_segment_list[j].isInitSegment = %d, od_dnl_segment_list[j].initSegmentIndex = %u, od_dnl_segment_list[j].url = %s", j, od_dnl_segment_list[j].isInitSegment, od_dnl_segment_list[j].initSegmentIndex, od_dnl_segment_list[j].url));

                                    j++;

                                    /* Increament init_seg_count_to_download*/
                                    init_seg_count_to_download++;
                                }
                            }

                            /* set this segment info in od_request_info.od_dnl_segment_list */
                            od_dnl_segment_list[j].isInitSegment = false;
                            od_dnl_segment_list[j].segmentNum = current_seg_num;
                            od_dnl_segment_list[j].url = &(urlList[i * TNL_CONFIG_HTTP_MAX_URL_LENGTH]);

                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("j = %u, od_dnl_segment_list[j].isInitSegment = %d, od_dnl_segment_list[j].segmentNum = %u, od_dnl_segment_list[j].url = %s", j, od_dnl_segment_list[j].isInitSegment, od_dnl_segment_list[j].segmentNum, od_dnl_segment_list[j].url));

                            j++;
                        }
                    }

                    total_seg_count += init_seg_count_to_download;
                    pending_seg_count = total_seg_count;

                    /* below do while loop will download the segments and then perform decode. */
                    do
                    {
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("do while loop for triggering parallel dnl and then decode. num_segments_requested = %u, pending_seg_count = %u", num_segments_requested, pending_seg_count));

                        if(pending_seg_count > max_parallel_dnls_possible)
                        {
                            count_to_be_requested = max_parallel_dnls_possible;
                            pending_seg_count = pending_seg_count - count_to_be_requested;
                        }
                        else
                        {
                            count_to_be_requested = pending_seg_count;
                        }

                        /* assign the seg/init info for each */
                        od_request_info.total_count = count_to_be_requested;
                        od_request_info.segment_list = &(od_dnl_segment_list[num_segments_requested]);

                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling TNL_DOWNLOADER_DownloadSync(), start = %u, count = %u", startSegment+num_segments_requested, count_to_be_requested));
                        status = TNL_DOWNLOADER_DownloadSync(&od_request_info);
                        if(!gTnlWorkerInfo.isTerminationInProgress)
                        {
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL_DOWNLOADER_DownloadSync() status = %d, Download completed from start = %u, count = %d. Decode now", status, startSegment+num_segments_requested, count_to_be_requested));

                            //decode now:
                            /* One segment will have maximum one init seg. So if the very first segment in od_request_info.segment_list is init seg, next will be definitely segment. */
                            if(!(od_request_info.segment_list[0].isInitSegment))
                            {
                                start_segment = od_request_info.segment_list[0].segmentNum;
                            }
                            else
                            {
                                /* count_to_be_requested will be atleat 1 and when it is 1, it will definitely a segment
                                 and start_segment will be updated in the if case itself. So it is safe to use index 1 here. */
                                start_segment = od_request_info.segment_list[1].segmentNum;
                            }

                            if(!(od_request_info.segment_list[count_to_be_requested - 1].isInitSegment))
                            {
                                end_segment = od_request_info.segment_list[count_to_be_requested - 1].segmentNum;
                            }
                            else
                            {
                                /* count_to_be_requested will be atleat 1 and when it is 1, it will definitely a segment
                                 and end_segment will be updated in the if case itself. So it is safe to use index -2 here. */
                                end_segment = od_request_info.segment_list[count_to_be_requested - 2].segmentNum;
                            }

                            payload_od.startSegment = start_segment;
                            payload_od.segmentCount = (end_segment - start_segment) + 1;
                            payload_od.frameLimit = payload_od.segmentCount;

                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("calling tnl_decode with payload_od.startSegment = %u, payload_od.segmentCount = %u", payload_od.startSegment, payload_od.segmentCount));
                            tnl_decode(&payload_od);

                            num_segments_requested = num_segments_requested + count_to_be_requested;
                        }
                        else
                        {
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Download completed from start = %u, count = %d with status = %d. But NO NEED TO DECODE and CONTINUE further as Term is in progress.", startSegment+num_segments_requested, count_to_be_requested, status));
                        }
                    } while((num_segments_requested < total_seg_count) && !gTnlWorkerInfo.isTerminationInProgress);

                    TNL_MEM_free(init_url_list);
                    init_url_list = NULL;
                    TNL_MEM_free(od_dnl_segment_list);
                    od_dnl_segment_list = NULL;
                }
                else
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL_MEM_malloc() for init_url_list or od_dnl_segment_list. Can't proceed!!"));
                }

            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Reading segment urls from AVCU returned ERROR status: status = %x. Unable to proceed with OD downloads.", status));
            }

            TNL_MEM_free(urlList);
            urlList = NULL;
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL_MEM_malloc() for urlList failed. Cant proceed!!"));
        }
    }
}

static SYSTEM_STATUS tnl_get_segment_url_range(uint32_t start_segment_num, uint32_t segment_count, char* urlList, uint32_t* actual_url_count)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    AVCU_API_TNL_IFRAME_DETAILS_REQUEST iframeDetailsRequest;
    uint32_t count = 0;
    uint32_t max_retries = 0;

    /* Caller should allocate urlList of size TNL_CONFIG_HTTP_MAX_URL_LENGTH * segment_count */
    if( (NULL != urlList) && ( start_segment_num < gTnlWorkerInfo.numIframes) && (segment_count <= gTnlWorkerInfo.numIframes) )
    {
        if( (start_segment_num + segment_count) > gTnlWorkerInfo.numIframes)
        {
            // reduce the count, so that start_segment_num + segment_count = gTnlWorkerInfo.numIframes;
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("start_segment_num(%u) + segment_count(%u) is > gTnlWorkerInfo.numIframes(%d). Reducing the count to keep the sum = gTnlWorkerInfo.numIframes", start_segment_num, segment_count, gTnlWorkerInfo.numIframes));

            segment_count -= ((start_segment_num + segment_count) - gTnlWorkerInfo.numIframes);
        }

        iframeDetailsRequest.requestType = AVCU_ABR_URI_RANGE_REQUEST;
        iframeDetailsRequest.startSegmentId = (unsigned long) gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[start_segment_num].segmentId;
        iframeDetailsRequest.count = segment_count;
        iframeDetailsRequest.requestId = start_segment_num;
        iframeDetailsRequest.segmentUrlListCount = segment_count;
        iframeDetailsRequest.segmentUrlFilledCount = 0;;
        iframeDetailsRequest.sizeAllocatedForSingleUrl = TNL_CONFIG_HTTP_MAX_URL_LENGTH;
        iframeDetailsRequest.segmentUrlList = urlList;

        TNL_CONFIG_GetIframeSegmentUrlReadRetries(&max_retries);

        do
        {
            if(count >= 1)
            {
                DIAG_LOG_TNL_WARN(gTnlSegmentId, ("sleep for 100 ms before url retry"));
                usleep(WAIT_TIME_IN_MS_BEFORE_URL_READ_RETRY);
            }

            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("attempt_num = %d, max_retries = %u; calling TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS: startSegmentId = %lu, count = %u", count, max_retries, iframeDetailsRequest.startSegmentId, iframeDetailsRequest.count));

            status = gTnlWorkerInfo.avcuSessionCallback(gTnlWorkerInfo.avcuSessionHandle, TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS, &iframeDetailsRequest);
            count++;

            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("AFTER tnl_get_segment_url():TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS: status = %d, count = %d, iframeDetailsRequest.segmentUrlFilledCount = %d", status, count, iframeDetailsRequest.segmentUrlFilledCount));

        } while ((status != AVCU_API_STATUS_OK) && (!gTnlWorkerInfo.isTerminationInProgress) && (count <= (max_retries +1)) );

        if( (status == AVCU_API_STATUS_OK) && (iframeDetailsRequest.segmentUrlFilledCount > 0) )
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Segment urls are successfully read from abr"));
            *actual_url_count = iframeDetailsRequest.segmentUrlFilledCount;
            status = SYSTEM_STATUS_OK;
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("unable to get the segment URL from AVCU for startSegmentId = %lu, count = %u, start_segment_num = %u, iframeDetailsRequest.segmentUrlFilledCount = %u. Can't proceed with further downloads.", iframeDetailsRequest.startSegmentId, iframeDetailsRequest.count, start_segment_num, iframeDetailsRequest.segmentUrlFilledCount));

            status = SYSTEM_STATUS_NOT_OK;

        }
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("input to function(url) is NULL or url is requested for invalid indexes. Should not happen!!!"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status = 0x%x", status));
    return status;
}

static void tnl_decode(ITC_DecodeRequestPayload *payload)
{
    DIAG_DECLARE_FUNCTION("tnl_decode");

    if(NULL != gTnlWorkerInfo.avcuSessionCallback)
    {
        struct stat _stat;
        char filePath[TNL_FILE_NAME_WITH_PATH_LENGTH] = {0};
        int i =0;
        int num_files_existing = 0;
        AVCU_API_TNL_DECODE_REQUEST decodeRequest;
        char init_segment_path[TNL_FILE_NAME_WITH_PATH_LENGTH] = {0};

        for(i = 0; i < payload->segmentCount; i++)
        {
            GET_SEG_DECODE_FILE_PATH(filePath,(payload->startSegment + i));

            if (stat(filePath, &_stat) == -1)
            {
                DIAG_LOG_TNL_INFO(gAvcuSegmentId, ("%s does not exist. Need to decode", filePath));
                break;
            }
            else
            {
                DIAG_LOG_TNL_INFO(gAvcuSegmentId, ("%s exists. No need to decode again", filePath));
                num_files_existing++;
            }
        }

        if(num_files_existing < payload->segmentCount)
        {
            int32_t num_files_to_decode = payload->segmentCount - num_files_existing;
            int32_t start_segment_num = payload->startSegment + num_files_existing;
            int32_t seg_count = num_files_to_decode;
            bool stop_decoding = false;

            decodeRequest.startSegmentNumber = payload->startSegment + num_files_existing;
            decodeRequest.segmentCount = payload->segmentCount - num_files_existing;
            decodeRequest.frameLimit = payload->frameLimit - num_files_existing;

            DIAG_LOG_TNL_INFO(gAvcuSegmentId, ("num_files_existing = %d, Actual decoding will happen for startSegmentNum=%u, segmentCount=%u, frameLimit=%u", num_files_existing, decodeRequest.startSegmentNumber, decodeRequest.segmentCount, decodeRequest.frameLimit));

            /* If all these segments have same init segment decode them together. else split the decoding. */

            decodeRequest.initSegmentPath = &init_segment_path;
            decodeRequest.segmentFileNamePrefixWithPath = &gTnlWorkerInfo.segment_filename_prefix_with_path;
            decodeRequest.segmentFileNameSuffix = &gTnlWorkerInfo.segment_filename_suffix;
            decodeRequest.decodedIframeFileNamePrefixWithPath = &gTnlWorkerInfo.decoded_iframe_storage_filename_prefix_with_path;
            decodeRequest.decodedIframeFileNameSuffix = &gTnlWorkerInfo.decoded_iframe_storage_filename_suffix;
            decodeRequest.width = 288;
            decodeRequest.height = 162;//TODO:configure

            do
            {
                for(i = start_segment_num; i < (start_segment_num + num_files_to_decode); i++)
                {
                    if((i + 1) < (gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount) )
                    {
                        if( gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[i].initSegIndex != gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[i+1].initSegIndex)
                        {
                            /* current and next segments have different init segments. So, decode upto current segment. */
                            seg_count =  i - start_segment_num + 1;
                            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("Current(%d) and next(%d) segments have different init segments. So splitting the decode here", i, i+1));
                            break;
                        }
                    }
                    else
                    {
                        /* Decode upto this. No need to decode further as they are invalid segments. */
                        seg_count =  i - start_segment_num + 1;
                        stop_decoding = true;

                        DIAG_LOG_TNL_WARN(gTnlSegmentId, (" Decoding will be done up to segment : %d. No further decoding as last valid segment number is : %d", i, i));
                        break;
                    }
                }

                memset(init_segment_path, 0, TNL_FILE_NAME_WITH_PATH_LENGTH);
                sprintf(init_segment_path, "%s%d%s", gTnlWorkerInfo.init_segment_filename_prefix_with_path, gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentList[start_segment_num].initSegIndex, gTnlWorkerInfo.init_segment_filename_suffix);

                decodeRequest.startSegmentNumber = start_segment_num;
                decodeRequest.segmentCount = seg_count;
                decodeRequest.frameLimit = decodeRequest.segmentCount;

                DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("Going to call AVCU session cb for decode. decodeRequest.startSegmentNumber = %u, segmentCount = %u, frameLimit = %u, initSegmentPath = %s, segmentFileNamePrefixWithPath = %s, segmentFileNameSuffix=%s", decodeRequest.startSegmentNumber, decodeRequest.segmentCount,  decodeRequest.frameLimit, decodeRequest.initSegmentPath, decodeRequest.segmentFileNamePrefixWithPath, decodeRequest.segmentFileNameSuffix));

                gTnlWorkerInfo.avcuSessionCallback(gTnlWorkerInfo.avcuSessionHandle, TNL_EVENT_TYPE_REQUEST_DECODE, &decodeRequest);

                DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("Decode completed for decodeRequest.startSegmentNumber = %u, segmentCount = %u", decodeRequest.startSegmentNumber, decodeRequest.segmentCount));

                start_segment_num += seg_count;
                num_files_to_decode -= seg_count;
                seg_count = num_files_to_decode;

            } while ( ((num_files_to_decode > 0) && (stop_decoding == false)) && !gTnlWorkerInfo.isTerminationInProgress );
        }
        else
        {
            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("All segments requested to decode exists. not decoding again"));
        }

        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Decode completed for decodeRequest.startSegmentNumber = %u, segmentCount = %u", decodeRequest.startSegmentNumber, decodeRequest.segmentCount));

#ifdef ANALYZE_TNL_TIMING
        {
            struct  timespec ts;
            unsigned long start_time=0;

            if(clock_gettime( CLOCK_MONOTONIC, &ts) != -1)
            {
                start_time = ( ts.tv_sec * 1000 ) + ( ts.tv_nsec / 1000000L);
            }
            else
            {
                printf("\n%s:%s:%d: time info NA  \n", __FILE__, __FUNCTION__, __LINE__);
            }
            printf("\nDecode completed for decodeRequest.startSegmentNumber = %u, segmentCount = %u: TIME(milli) = %lu\n", decodeRequest.startSegmentNumber, decodeRequest.segmentCount, start_time);
            fflush(stdout);
        }
#endif
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("avcu callback is NULL. Can't proceed"));
    }
}

static void tnl_cleanup(ITC_DecodeRequestPayload *payload)
{
    char out_file[MAX_TNL_URL_LEN] = {0};
    int ret,file_idx = 0;

    DIAG_DECLARE_FUNCTION("tnl_cleanup");

    if(NULL != payload)
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("CleanUp request for delstartSegment = %u, delsegmentCount = %u", payload->delStartSegment, payload->delSegmentCount));

        for (file_idx=0;file_idx<payload->delSegmentCount;file_idx++)
        {
            GET_SEG_DECODE_FILE_PATH(out_file,(payload->delStartSegment + file_idx));

            ret = unlink(out_file);
            if(ret)
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Decoded file Delete failed %s", out_file));
            }
        }
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("ERROR! NULL payload inside tnl_clear."));
    }

}

static void handle_tnl_decode_and_cleanup_request(ITC_DecodeRequestPayload *payload)
{
    TNL_HTTP_REQUEST_DETAILS *reqDetails = &(gTnlWorkerInfo.reqDetails);
    TNL_Download_window to_download = {-1,-1};
    SYSTEM_STATUS   status;
    AVCU_API_TNL_POSITION_REQUEST pos_request = {0};

    DIAG_DECLARE_FUNCTION("handle_tnl_decode_and_cleanup_request");

    if(!gTnlWorkerInfo.isTerminationInProgress && (NULL != payload))
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, \
            ("Decode/Cleanup req for startSegment = %d, segmentCount = %d, delStart:%d delCount:%d", \
            payload->startSegment, payload->segmentCount, payload->delStartSegment,payload->delSegmentCount));

        /* This request is made when entering and exiting scrubbing mode.
         * Desired window is about to be aligned as per this request.
         * So Cancel Timer & Downloads if any, as they may errand window
         */
        if(gTnlWorkerInfo.actWindowRefreshTimer != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            SYSTEMALARM_Cancel(gTnlWorkerInfo.actWindowRefreshTimer);
            gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;
        }
        TNL_DOWNLOADER_CancelDownloadSync();

        if(!gTnlWorkerInfo.isTerminationInProgress)
        {
            /* Execute cleanup request */
            if(payload->delSegmentCount > 0)
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling tnl_cleanup."));
                tnl_cleanup(payload);

                /* Update actual window */
                if(payload->segmentCount > 0)
                {
                    /* This is DC & CL request. Actual window updated in DC part below */
                }
                else
                {
                    /* Cleanup only request means user exited scrubbing mode */
                    gTnlWorkerInfo.isScrubbingMode = false;

                    /* Get Position and allign windows around that */
                    status = tnl_get_current_position(&pos_request);
                    if(status == SYSTEM_STATUS_OK)
                    {
                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("position successfully read from avcu pos:%d(%02d:%02d:%02d) mid:%d",  \
                                                            pos_request.position,
                                                            pos_request.position/HOURS,
                                                            ((pos_request.position%HOURS)>=MINS)?((pos_request.position%HOURS)/MINS):0,
                                                            (pos_request.position%MINS)/SECS,
                                                            (pos_request.position/gTnlWorkerInfo.dldWindowSeekInterval)));

                        update_desired_window((pos_request.position / gTnlWorkerInfo.dldWindowSeekInterval), gTnlWorkerInfo.dldWindowSize);

                        to_download = align_actual_window();
                        if((to_download.start >= 0) && (to_download.end >= 0))
                        {
                            reqDetails->segmentNum = to_download.start;
                            reqDetails->retryCount = 0;
                            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling download_next with reqDetails ptr 0x%x", reqDetails));
                            download_next(reqDetails);
                        }
                        else
                        {
                            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Scheduling timer, AFTER nothing left to download with reqDet ptr 0x%x", reqDetails));
                            schedule_dldwindow_timer((uint32_t)reqDetails,gTnlWorkerInfo.dldWindowSeekInterval);
                        }
                    }
                    else
                    {
                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Unable to determine mid for desried. so Scheduling timer to try later with reqDet ptr 0x%x", reqDetails));
                        schedule_dldwindow_timer((uint32_t)reqDetails,gTnlWorkerInfo.dldWindowSeekInterval);
                    }

                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("cleanup req. scrub mode exit."));
                }
            }

            /* Execute decode request */
            if(payload->segmentCount > 0)
            {
                /* Decode request means user entered scrubbing mode */
                gTnlWorkerInfo.isScrubbingMode = true;

                if((payload->startSegment >= gTnlWorkerInfo.actualWindow.start) &&
                   ((payload->startSegment + payload->segmentCount - 1 ) <= gTnlWorkerInfo.actualWindow.end))
                {
                    /* Decode Request for segments within actual window. */
                    tnl_decode(payload);
                }
                else
                {
                    /* Decode Request for segments that are not yet downloaded. Download and then decode. */
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Decode request received for segments that are not downloaded yet. startSegment = %u, segmentCount = %u. Proceed with download and decode.", payload->startSegment, payload->segmentCount));
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling tnl_download_and_decode."));

                    tnl_download_and_decode(payload);

                    /* Append OD requests to actualWindow, if they form continous range */
                    if( (payload->startSegment >= gTnlWorkerInfo.actualWindow.start) &&
                        ((payload->startSegment <= gTnlWorkerInfo.actualWindow.end) ||     /* OD starts on/b4 actual end */
                        (gTnlWorkerInfo.actualWindow.end+1 == payload->startSegment)) &&   /* OD start rigt after actual end */
                        ((payload->startSegment+payload->segmentCount-1) > gTnlWorkerInfo.actualWindow.end) )
                    {
                        /* OD window is to right of Actual window */
                        gTnlWorkerInfo.actualWindow.end = ((payload->startSegment + payload->segmentCount) > (gTnlWorkerInfo.numIframes)) ? (gTnlWorkerInfo.numIframes - 1) : ((payload->startSegment + payload->segmentCount - 1));
                    }
                    else if((((payload->startSegment+payload->segmentCount-1) >= gTnlWorkerInfo.actualWindow.start) ||         /* OD ends on/after actual start */
                            ((payload->startSegment+payload->segmentCount-1) == (gTnlWorkerInfo.actualWindow.start-1)))  &&    /* OD ends just one b4 actual start */
                            ((payload->startSegment+payload->segmentCount-1) <= gTnlWorkerInfo.actualWindow.end) &&
                            (payload->startSegment < gTnlWorkerInfo.actualWindow.start) )
                    {
                        /* OD window is to left of Actual window */
                        gTnlWorkerInfo.actualWindow.start = payload->startSegment;
                    }
                    else if((payload->startSegment > gTnlWorkerInfo.actualWindow.end) ||
                        ((payload->startSegment+payload->segmentCount-1) < gTnlWorkerInfo.actualWindow.start) )
                    {
                        /* OD window beyond actual window.
                         * Discard old actual window,as there will be gaps in middle */
                        delete_dld_segment(gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end);
                        gTnlWorkerInfo.actualWindow.start = payload->startSegment;
                        gTnlWorkerInfo.actualWindow.end = ((payload->startSegment + payload->segmentCount) > (gTnlWorkerInfo.numIframes)) ? (gTnlWorkerInfo.numIframes - 1) : ((payload->startSegment + payload->segmentCount - 1));
                    }

                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("After OD append ActualWindow start:%d end:%d",gTnlWorkerInfo.actualWindow.start,gTnlWorkerInfo.actualWindow.end));
                }

                /* Now align desiredWindow around scrubbing request mid */
                update_desired_window((payload->startSegment + (payload->segmentCount/2)),gTnlWorkerInfo.dldWindowSize) ;

                /* Store the last decode request Mid. */
                gTnlWorkerInfo.lastDecodeRequestMid = (payload->startSegment + (payload->segmentCount/2));

                to_download = align_actual_window();
                if((to_download.start >= 0) && (to_download.end >= 0))
                {
                    reqDetails->segmentNum = to_download.start;
                    reqDetails->retryCount=0;
                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Calling download_next with reqDetails ptr 0x%x", reqDetails));
                    download_next(reqDetails);
                }
            }
        }
        else
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("tnl worker is terminated, So exiting."));
        }
    }
    else
    {
        if(gTnlWorkerInfo.isTerminationInProgress)
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Termination is already started so exiting."));
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("ERROR! NULL payload inside handle_tnl_decode_and_cleanup_request"));
        }
    }
}

static void handle_tnl_position_change(ITC_PositionChangePayload *payload)
{
    TNL_HTTP_REQUEST_DETAILS *reqDetails = &(gTnlWorkerInfo.reqDetails);

    DIAG_DECLARE_FUNCTION("handle_tnl_position_change");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Position from httpplyr:%llu",payload->position));

    if(gTnlWorkerInfo.isTerminationInProgress)
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Termination is started. So exiting."));
    }
    else if(!gTnlWorkerInfo.assetInfoReceived)
    {
        /* Save the initial position for updating the desired window after receiving the asset info callback. */
        gTnlWorkerInfo.position = payload->position;
    }
    else if(gTnlWorkerInfo.isScrubbingMode)
    {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("Scrub & Select case. Nothing to handle"));
    }
    else
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Position changed by banner Play_From_Start. Reposition actual window."));

        if(gTnlWorkerInfo.actWindowRefreshTimer != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            SYSTEMALARM_Cancel(gTnlWorkerInfo.actWindowRefreshTimer);
            gTnlWorkerInfo.actWindowRefreshTimer = SYSTEMALARM_HANDLE_ILLEGAL;
        }
        TNL_DOWNLOADER_CancelDownloadSync();
        if(!gTnlWorkerInfo.isTerminationInProgress)
        {
            /* Reposition windows around new position received */
            TNL_Download_window to_download = {-1,-1};
            /* Now align desiredWindow around scrubbing request mid */
            update_desired_window((uint32_t)(payload->position/(uint64_t)gTnlWorkerInfo.dldWindowSeekInterval),gTnlWorkerInfo.dldWindowSize) ;

            to_download = align_actual_window();

            if((to_download.start >= 0) && (to_download.end >= 0))
            {
                reqDetails->segmentNum = to_download.start;
                reqDetails->retryCount=0;
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Calling download_next with reqDetails ptr 0x%x", reqDetails));
                download_next(reqDetails);
            }
            else
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Nothing to download. so Scheduling timer with reqDet ptr 0x%x", reqDetails));
                schedule_dldwindow_timer((uint32_t)reqDetails,gTnlWorkerInfo.dldWindowSeekInterval);
            }
        }
        else
        {
            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("tnl worker is terminated, so exiting."));
        }
    }
}


/* Below 6 functions are used  ONLY  for thumbnail trickmode diagnostics :
     1. del_tnl_diag_decode_window
     2. tnl_update_diag_data
     3. tnl_lock_diagnostics_mutex
     4. tnl_unlock_diagnostics_mutex
     5. TNL_WORKER_GetIframeInitCount
     6. TNL_WORKER_GetDiagnosticsInfo
 */

/* Below function to check whether decode window should be deleted completely or NOT. */
static bool del_tnl_diag_decode_window(int32_t startDecodeWindow,
                                                     int32_t endDecodeWindow,
                                                     int32_t delStartSegment,
                                                     int32_t delSegmentCount)
{
    bool has_to_del_window = false;

    if ((startDecodeWindow == delStartSegment) && (endDecodeWindow == (delStartSegment+delSegmentCount)-1))
    {
        has_to_del_window = true;
    }

    return has_to_del_window;
}

static void tnl_update_diag_data(TNL_DCANDCL_REQ *tnl_dcandcl_req)
{
    if (((tnl_dcandcl_req->segment_count > 0) && (tnl_dcandcl_req->del_segment_count == 0)) /* Decode */ ||
        ((tnl_dcandcl_req->segment_count > 0) && (tnl_dcandcl_req->del_segment_count > 0)) /* Decode & Cleanup */)
    {
        /* ==== Last Decode Request Update ==== */
        gTnlWorkerDiagnosticsInfo.lastDecodeRequestStartIndex = tnl_dcandcl_req->start_segment;
        gTnlWorkerDiagnosticsInfo.lastDecodeRequestSegCount = tnl_dcandcl_req->segment_count;

        /* ==== Decode Window Update ==== */
        /*
         * NOTE: By using [requestSegmentRange] OR [requestSegmentRange + delSegmentRange] update decode window
         * in diagnostics for below use cases::
         *
         * < USECASE_1 > :: NO decode segments window available.
         * < USECASE_2 > :: RequestSegmentRange < decodeSegmentWindow.
         * < USECASE_3 > :: RequestSegmentRange overlaps of decodeSegmentWindow by Reverse scrubbing.
         * < USECASE_4 > :: RequestSegmentRange > decodeSegmentWindow.
         * < USECASE_5 > :: RequestSegmentRange overlaps of decodeSegmentWindow by Forward scrubbing.
         * < USECASE_6 > :: RequestSegmentRange in between of decodeSegmentWindow.
         */
        if ((gTnlWorkerDiagnosticsInfo.decodeWindowStart == -1) && (gTnlWorkerDiagnosticsInfo.decodeWindowEnd == -1) /* USECASE_1 */)
        {
            gTnlWorkerDiagnosticsInfo.decodeWindowStart = tnl_dcandcl_req->start_segment;
            gTnlWorkerDiagnosticsInfo.decodeWindowEnd = (tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count) - 1;
        }
        else if (((tnl_dcandcl_req->start_segment < gTnlWorkerDiagnosticsInfo.decodeWindowStart) &&
                    (((tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count)-1) < gTnlWorkerDiagnosticsInfo.decodeWindowStart)  /* USECASE_2 */ )   ||
                 ((tnl_dcandcl_req->start_segment < gTnlWorkerDiagnosticsInfo.decodeWindowStart) &&
                    ((((tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count) -1) > gTnlWorkerDiagnosticsInfo.decodeWindowStart) && (((tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count) -1) < gTnlWorkerDiagnosticsInfo.decodeWindowEnd))  /* USECASE_3 */ ))
        {
            if(tnl_dcandcl_req->del_segment_count > 0)
            {
                if(del_tnl_diag_decode_window(gTnlWorkerDiagnosticsInfo.decodeWindowStart,
                                                gTnlWorkerDiagnosticsInfo.decodeWindowEnd,
                                                tnl_dcandcl_req->del_start_segment,
                                                tnl_dcandcl_req->del_segment_count) == true)
                {
                    gTnlWorkerDiagnosticsInfo.decodeWindowEnd = (tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count)-1;
                }
                else
                {
                    gTnlWorkerDiagnosticsInfo.decodeWindowEnd -= tnl_dcandcl_req->del_segment_count;
                }
            }
            gTnlWorkerDiagnosticsInfo.decodeWindowStart = tnl_dcandcl_req->start_segment;
        }
        else if (((tnl_dcandcl_req->start_segment > gTnlWorkerDiagnosticsInfo.decodeWindowEnd) &&
                    (((tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count)-1) > gTnlWorkerDiagnosticsInfo.decodeWindowEnd)  /* USECASE_4 */ )   ||
                  (((tnl_dcandcl_req->start_segment > gTnlWorkerDiagnosticsInfo.decodeWindowStart) && (tnl_dcandcl_req->start_segment < gTnlWorkerDiagnosticsInfo.decodeWindowEnd)) &&
                    (((tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count)-1) > gTnlWorkerDiagnosticsInfo.decodeWindowEnd)  /* USECASE_5 */))
        {
            if(tnl_dcandcl_req->del_segment_count > 0)
            {
                if(del_tnl_diag_decode_window(gTnlWorkerDiagnosticsInfo.decodeWindowStart,
                                                gTnlWorkerDiagnosticsInfo.decodeWindowEnd,
                                                tnl_dcandcl_req->del_start_segment,
                                                tnl_dcandcl_req->del_segment_count) == true)
                {
                    gTnlWorkerDiagnosticsInfo.decodeWindowStart = tnl_dcandcl_req->start_segment;
                }
                else
                {
                    gTnlWorkerDiagnosticsInfo.decodeWindowStart = tnl_dcandcl_req->del_start_segment + tnl_dcandcl_req->del_segment_count;
                }
            }
            gTnlWorkerDiagnosticsInfo.decodeWindowEnd = (tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count) - 1;
        }
        else if((tnl_dcandcl_req->start_segment >= gTnlWorkerDiagnosticsInfo.decodeWindowStart) &&
                  (((tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count) - 1) <= gTnlWorkerDiagnosticsInfo.decodeWindowEnd)   /* USECASE_6 */ )
        {
            if(tnl_dcandcl_req->del_segment_count > 0)
            {
                gTnlWorkerDiagnosticsInfo.decodeWindowStart = tnl_dcandcl_req->start_segment;
                gTnlWorkerDiagnosticsInfo.decodeWindowEnd = (tnl_dcandcl_req->start_segment + tnl_dcandcl_req->segment_count) - 1;
            }
            else
            {
                // NOTE: No need to modify "decSegmentWindow" if delSegCount == 0.
            }
        }
    }
    else if ((tnl_dcandcl_req->segment_count == 0) && (tnl_dcandcl_req->del_segment_count > 0) /* Cleanup */)
    {
        /* ==== Last Decode Request Update ==== */
        gTnlWorkerDiagnosticsInfo.lastDecodeRequestStartIndex = -1;
        gTnlWorkerDiagnosticsInfo.lastDecodeRequestSegCount = 0U;

        /* ==== Decode Window Update ==== */
        gTnlWorkerDiagnosticsInfo.decodeWindowStart = -1;
        gTnlWorkerDiagnosticsInfo.decodeWindowEnd = -1;
    }
}

static void tnl_lock_diagnostics_mutex()
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    status = TNL_COMMON_MutexLock(&f_tnl_diag_mutex);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gAvcuSegmentId, ("tnl_lock_diagnostics_mutex failed"));
    }
}

static void tnl_unlock_diagnostics_mutex()
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    status = TNL_COMMON_MutexUnlock(&f_tnl_diag_mutex);

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_TNL_ERROR(gAvcuSegmentId, ("tnl_unlock_diagnostics_mutex failed"));
    }
}

uint32_t TNL_WORKER_GetIframeInitCount()
{
    DIAG_DECLARE_FUNCTION("TNL_WORKER_GetIframeInitCount");

    return (gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount > 0U) ? gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount : 0U;
}

SYSTEM_STATUS TNL_WORKER_GetDiagnosticsInfo(TNL_DIAGNOSTICS *tnl_diag_info)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;
    uint32_t iframeInitIndex = 0U;

    DIAG_DECLARE_FUNCTION("TNL_WORKER_GetDiagnosticsInfo");

    if(tnl_diag_info != NULL)
    {
        tnl_lock_diagnostics_mutex();

        tnl_diag_info->total_num_of_iframes = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentListCount;

        if(tnl_diag_info->iframe_info_per_period != NULL)
        {
            for(; iframeInitIndex < gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitCount; iframeInitIndex++)
            {
                tnl_diag_info->iframe_info_per_period[iframeInitIndex].period_duration = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[iframeInitIndex].duration;
                tnl_diag_info->iframe_info_per_period[iframeInitIndex].segment_count = gTnlWorkerInfo.assetInfo.iframeInfo.iframeSegmentInitList[iframeInitIndex].segmentListCount;
            }
        }
        tnl_diag_info->actual_segment_window.start_index = gTnlWorkerInfo.actualWindow.start;
        tnl_diag_info->actual_segment_window.end_index = gTnlWorkerInfo.actualWindow.end;
        tnl_diag_info->desired_segment_window.start_index = gTnlWorkerInfo.desiredWindow.start;
        tnl_diag_info->desired_segment_window.end_index = gTnlWorkerInfo.desiredWindow.end;
        tnl_diag_info->decode_segment_window.start_index = gTnlWorkerDiagnosticsInfo.decodeWindowStart;
        tnl_diag_info->decode_segment_window.end_index = gTnlWorkerDiagnosticsInfo.decodeWindowEnd;
        tnl_diag_info->last_decode_request_from_app.start_index = gTnlWorkerDiagnosticsInfo.lastDecodeRequestStartIndex;
        tnl_diag_info->last_decode_request_from_app.segment_count = gTnlWorkerDiagnosticsInfo.lastDecodeRequestSegCount;

        tnl_unlock_diagnostics_mutex();

        status = TNL_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gAvcuSegmentId, ("ERROR!!! tnl_diag_info should not be NULL."));
    }
}

