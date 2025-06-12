#include "diag_log.h"
#include "tnl_api.h"
#include "ucos.h"
#include "tnl_downloader.h"
#include "tnl_config.h"
#include "tnl_common.h"
#include "tnl_worker.h"

#include "http_api.h"
#include "http_api_async.h"
#include <unistd.h>//for time print

#define OD_RESPONSE_WAIT_TIME 1000  // in msec
#define CANCEL_WAIT_TIME      1000   // in msec.

typedef struct _TNL_OD_HTTP_REQUEST_DETAILS
{
    bool                    is_init_segment;
    uint32_t                initSegmentIndex;
    uint32_t                segmentNum;
    HTTP_API_Handle_t       *od_http_request;
    bool                    is_request_in_use;
    TNL_HTTP_TRANSFER_STATE active_request_state;
    uint8_t                 *buffer;
} TNL_OD_HTTP_REQUEST_DETAILS;


uint32_t m_max_parallel_requests_allowed = 0;
bool m_is_termination_in_progress = false;
HTTP_API_ASYNC_Handle_t *m_queue_handle_on_demand = NULL;

TNL_OD_HTTP_REQUEST_DETAILS *m_od_requestdetails_list = NULL;
uint32_t m_od_response_count = 0;
uint32_t m_od_request_count = 0;
uint32_t m_od_cancel_request_count = 0;
uint32_t m_od_cancelled_count = 0;
SYSTEMUTIL_SYNC_Cond_t m_od_dnl_cond;
SYSTEMUTIL_THR_Mutex_t m_od_dnl_mutex;


#ifdef IP_SECURE_SOCKETS
#define IS_STR_EQ(str1,str2)       (!strncmp( str1, str2, strlen(str2) ))
#define HTTPS_PREFIX_LOWER_CASE    "https:"
#define HTTPS_PREFIX_UPPER_CASE    "HTTPS:"
#endif

uint32_t    m_request_size;
HTTP_API_ASYNC_Handle_t *m_queue_handle = NULL;
HTTP_API_Handle_t *m_request = NULL;
TNL_HTTP_TRANSFER_STATE m_active_request_state = TNL_HTTP_TRANSFER_UNDEF;
uint8_t *m_buffer = NULL;
SYSTEMUTIL_THR_Mutex_t dwnldMutex;
SYSTEMUTIL_SYNC_Cond_t dwnldCond;

//typedef size_t(*HEADER_CALLBACK) (const char * ptr, size_t size, size_t nmemb, void * stream);

static SYSTEM_STATUS tnl_downloader_create_http_request(void      *user_data,
                                     /*HEADER_CALLBACK           header_callback,*/
                                     HTTP_API_WriteCallback_t  write_callback,
                                     HTTP_API_Handle_t **      p_request,
                                     uint8_t **                p_buffer,
                                     size_t                    buffer_size,
                                     uint8_t                   request_timeout);

static SYSTEM_STATUS tnl_downloader_schedule_request(HTTP_API_ASYNC_Handle_t **p_queue_handle,
                                     HTTP_API_Handle_t                **p_request,
                                     HTTP_API_ASYNC_NotificationCB_t  callback,
                                     void                             *user_data);

static SYSTEM_STATUS tnl_downloader_cancel_request(HTTP_API_ASYNC_Handle_t **p_queue_handle,
                                                   HTTP_API_Handle_t       **p_request);
static SYSTEM_STATUS tnl_downloader_cancel_active_od_requests_and_create_dummy_segment();
static SYSTEM_STATUS tnl_downloader_cancel_od_downloads();
static SYSTEM_STATUS tnl_downloader_destroy_http_request();
static SYSTEM_STATUS tnl_downloader_destroy_od_http_requests();

static SYSTEM_STATUS tnl_write_segment(char* p_data,size_t bytes,TNL_HTTP_REQUEST_DETAILS *reqDetails);

SYSTEM_STATUS tnl_write_segment(char* p_data,size_t bytes,TNL_HTTP_REQUEST_DETAILS *reqDetails)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if(NULL != reqDetails)
    {
        FILE *fp = NULL;
        char *iframe_download_dir_path = NULL;
        char file_name[TNL_FILE_NAME_WITH_PATH_LENGTH];
        int res = 0;

        memset(file_name, 0, TNL_FILE_NAME_WITH_PATH_LENGTH);

        status = TNL_CONFIG_GetIframeDownloadDirPath(&iframe_download_dir_path);
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_CONFIG_GetIframeDownloadDirPath() status = %d, iframe_download_dir_path = %s", status, iframe_download_dir_path));

        if(status == SYSTEM_STATUS_OK)
        {
            if(reqDetails->is_init_segment)
            {
                sprintf(file_name, "%s%s%d%s", iframe_download_dir_path,"/init_", reqDetails->initSegmentIndex, ".mp4");
            }
            else
            {
                sprintf(file_name, "%s%s%d%s", iframe_download_dir_path,"/segment_",reqDetails->segmentNum, ".m4s");
            }

            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("file_name = %s", file_name));
            fp = fopen(file_name, "w+");
            if(NULL != fp)
            {
                if((p_data!=NULL)&&(bytes!=0))
                {
                    res = fwrite(p_data, 1, bytes, fp);
                }
                else
                {
                    res = ftruncate(fileno(fp),bytes);
                }
                fclose(fp);
                fp =NULL;

                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("W CB iframe segment written to %s, size written = %d", file_name, res));
                status = SYSTEM_STATUS_OK;
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("W CB unable to open file = %s", file_name));
            }
        }
        /* Any comment to be added ? */
    }
    return status;
}

static size_t tnl_write_callback(char* p_data, size_t size, size_t nmemb, void* userData)
{
    TNL_HTTP_REQUEST_DETAILS *reqDetails = NULL;
    size_t bytes_used = size * nmemb;

    SYSTEM_STATUS http_status = SYSTEM_STATUS_NOT_OK;
    int http_response_code = 0;


    DIAG_DECLARE_FUNCTION("tnl_write_callback");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("size = %d, nmemb = %d", size, nmemb));

    /* If the transfer has been cancelled we will return 0 to the HTTP library,
    which will cause it to cancel the transfer for us. */
    if (m_active_request_state == TNL_HTTP_TRANSFER_IN_PROGRESS)
    {
        if(NULL != userData)
        {
            reqDetails = (TNL_HTTP_REQUEST_DETAILS*)userData;
            http_status = HTTP_API_GetInfo(m_request, HTTP_API_INFO_RESPONSE_CODE, &http_response_code);
            if (HTTP_API_E_OK == http_status)
            {
                /* TODO:: Other error codes like 206 (Partial content) needs different handling like, same file has
                 * to be appended. But given the small size of iframe segment, we can safely ignore. There are also
                 * others like FOLLOW/REDIRECTION codes.
                 * All above cases also need to be handled in future as they occur (As of now ignored).
                 */
                if(http_response_code == 200)
                {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Write segment for [reqDetails:0x%x, isInitSeg:%u, segNum:%u]", reqDetails, reqDetails->is_init_segment, reqDetails->segmentNum));
                    tnl_write_segment(p_data, bytes_used, reqDetails);
                }
                else
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Write dummy segment for [reqDetails:0x%x, isInitSeg:%u, segNum:%u, bytes received = %d] as http_stat_code %u", reqDetails, reqDetails->is_init_segment, reqDetails->segmentNum, bytes_used, http_response_code));
                    TNL_DOWNLOADER_WriteDummySegment(reqDetails);
                }
            }
        }
        else
        {
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("write callback received, but userdata is NULL!! Should not happen. Unable to store the data"));
            bytes_used = 0;
        }
    }
    else
    {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("write callback received for a request which is alreayd cancelled. So not storing the content."));
        bytes_used = 0;
    }

    DIAG_LOG_FN_EXIT(gTnlSegmentId, bytes_used);
    return bytes_used;
}

static size_t tnl_header_callback(const char *ptr, size_t size, size_t nmemb, void *userData)
{
    DIAG_DECLARE_FUNCTION("tnl_header_callback");
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("size = %d, nmemb = %d ", size, nmemb));
    return (size * nmemb);
}

static void tnl_http_async_notification_callback(HTTP_API_Handle_t *sessionHandle,
                                                                      HTTP_API_ASYNC_Event_t event,
                                                                      SYSTEM_STATUS status,
                                                                      void *userData)
{
    TNL_ASYNC_RESULT response = TNL_ASYNC_RESULT_NETWORK_UNAVAILABLE;

    DIAG_DECLARE_FUNCTION("tnl_http_async_notification_callback");
    sessionHandle = NULL;

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("event = %d, status = %d ", event, status));

    switch(event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED"));
#if 0
            statuscode = m_active_request->get_http_status_code();
            if(AVCU_HTTP_ERROR_CODE_502==statuscode)
            {
                response = TNL_ASYNC_RESULT_NETWORK_UNAVAILABLE;
            }
            else
            {
                response = TNL_ASYNC_RESULT_CANCELLED;
            }
#endif
            response = TNL_ASYNC_RESULT_CANCELLED;
            if(m_active_request_state != TNL_HTTP_TRANSFER_CANCELLED)
            {
                m_active_request_state = TNL_HTTP_TRANSFER_CANCELLED;
            }

            break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            response = TNL_ASYNC_RESULT_COMPLETE;
            m_active_request_state = TNL_HTTP_TRANSFER_UNDEF;
            break;

        case HTTP_API_ASYNC_EVENT_ERROR:
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("HTTP_API_ASYNC_EVENT_ERROR: http error 0x%x", status));
            m_active_request_state = TNL_HTTP_TRANSFER_UNDEF;
            switch(status)
            {

                case HTTP_API_E_COULDNT_RESOLVE_PROXY:
                    response = TNL_ASYNC_RESULT_PROXY_UNREACHABLE;
                    break;

                case HTTP_API_E_COULDNT_RESOLVE_HOST:
                    response = TNL_ASYNC_RESULT_DNS_LOOKUP_FAILED;
                    break;

                case HTTP_API_E_GOT_NOTHING:
                    response = TNL_ASYNC_RESULT_GOT_NOTHING;
                case HTTP_API_E_COULDNT_CONNECT:
                    response = TNL_ASYNC_RESULT_SERVER_UNREACHABLE;
                    break;
                case HTTP_API_E_OPERATION_TIMEOUTED:
                    response = TNL_ASYNC_RESULT_TIMEOUTED;
                    break;

                default:
                    response = TNL_ASYNC_RESULT_NETWORK_UNAVAILABLE;
                    break;
            }
            break;

        case HTTP_API_ASYNC_EVENT_UNDEF:
        case HTTP_API_ASYNC_EVENT_LAST_VALUE:
        case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
        default:
            response = TNL_ASYNC_RESULT_CANCELLED;
            m_active_request_state = TNL_HTTP_TRANSFER_UNDEF;
            break;
    }

    if(NULL != userData)
    {
        TNL_HTTP_REQUEST_DETAILS *reqDetails = (TNL_HTTP_REQUEST_DETAILS*)userData;
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Before SendDownloadStatus addr of reqDetails 0x%x", reqDetails));

        /* send status to worker, to take next action */
        TNL_WORKER_SendDownloadStatus(reqDetails, response);

        /* TERM will request CANCEL and wait. Signal them that CANCEL is done */
        if(response == TNL_ASYNC_RESULT_CANCELLED)
        {
            status = TNL_COMMON_MutexLock(&dwnldMutex);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex status=%#x",  status));
            (void)TNL_COMMON_CondSignal(&dwnldCond);
            TNL_COMMON_MutexUnlock(&dwnldMutex);
        }
    }

    EXCEPTION_HANDLER;

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit"));
}

static SYSTEM_STATUS tnl_set_secure_socket_opts(HTTP_API_Handle_t **p_request, char* objectUrl)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    char *ssl_cainfo = NULL;
    char *ssl_cipher_list  = NULL;

#ifdef IP_SECURE_SOCKETS
            if((NULL != strstr(objectUrl ,HTTPS_PREFIX_LOWER_CASE)) || (NULL != strstr(objectUrl, HTTPS_PREFIX_UPPER_CASE)))
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Setting Secure socket options"));

                /* Update the maximum SSL version supported */
                status = HTTP_API_Setopt(*p_request, HTTP_API_OPT_SSLVERSION,HTTP_API_SSLVERSION_TLSv1_2);

                if ( status == HTTP_API_E_OK )
                {
                    (void)TNL_CONFIG_GetSSLCaInfo(&ssl_cainfo);
                    if(ssl_cainfo != NULL)
                    {
                        status = HTTP_API_Setopt(*p_request, HTTP_API_OPT_CAINFO, ssl_cainfo);
                    }
                }
                if ( status == HTTP_API_E_OK )
                {
                    (void)TNL_CONFIG_GetSSLCipherList(&ssl_cipher_list);
                    if(ssl_cipher_list != NULL)
                    {
                        status = HTTP_API_Setopt(*p_request, HTTP_API_OPT_SSL_CIPHER_LIST,ssl_cipher_list);
                    }
                }
                if ( status == HTTP_API_E_OK )
                {
                    status = HTTP_API_Setopt(*p_request, HTTP_API_OPT_SSL_VERIFYHOST, 0);
                }
                if ( status == HTTP_API_E_OK )
                {
                    status = HTTP_API_Setopt(*p_request, HTTP_API_OPT_SSL_VERIFYPEER, 0);
                }
            }
#endif

    return status;

}


SYSTEM_STATUS TNL_DOWNLOADER_Init()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint32_t httplib_thread_prio     = 14U;
    typedef enum _THROW_REASON {
        FAILED_SYNC_MUTEX_INIT = 0,
        FAILED_SYNC_COND_INIT,
        FAILED_GET_THR_PRIO,
        FAILED_HTTP_INIT,
        FAILED_HTTP_ASYNC_INIT,
        FAILED_CREATE_QUEUE,
        FAILED_SETOPT,
        FAILED_CREATE_QUEUE_OD,
        FAILED_SETOPT_OD,
        FAILED_OD_MUTEX_INIT,
        FAILED_OD_COND_INIT,
        NO_FAILURE
    }THROW_REASON;
    THROW_REASON err = NO_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_Init");
    m_is_termination_in_progress = false;


    if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexInit(&dwnldMutex))) {
        err = FAILED_SYNC_MUTEX_INIT;
    } else {
        if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_CondInit(&dwnldCond))) {
            err = FAILED_SYNC_COND_INIT;
        } else {
            if (!SYSTEM_STATUS_IS_OK(TNL_CONFIG_GetHTTPThreadPriority(&httplib_thread_prio))) {
                err = FAILED_GET_THR_PRIO;
            } else {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL HTTP Thread Priority: %u", httplib_thread_prio));

                if (!SYSTEM_STATUS_IS_OK(HTTP_API_Init())) {
                    err = FAILED_HTTP_INIT;
                } else {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Initialised HTTP library"));

                    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Init())) {
                        err = FAILED_HTTP_ASYNC_INIT;
                    } else {
                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Initialised HTTP Asynchronous library"));

                        m_queue_handle = HTTP_API_ASYNC_CreateQueue(httplib_thread_prio, NULL);
                        if (NULL == m_queue_handle) {
                            err = FAILED_CREATE_QUEUE;
                        } else {
                            if(!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Setopt(m_queue_handle, HTTP_API_ASYNC_OPT_SEPARATE_THREAD, HTTP_API_ASYNC_QUEUE_MODE_SEPARATE))) {
                                err = FAILED_SETOPT;
                            } else {
                                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Set HTTP_API_ASYNC_OPT_SEPARATE_THREAD"));

                                //Thread/queue handle is created. Create the on demand Thread and Queue Now.
                                m_queue_handle_on_demand = HTTP_API_ASYNC_CreateQueue(httplib_thread_prio, &m_max_parallel_requests_allowed);
                                if (NULL == m_queue_handle_on_demand) {
                                    err = FAILED_CREATE_QUEUE_OD;
                                }
                                else
                                {
                                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("m_max_parallel_requests_allowed = %u; calling HTTP_API_ASYNC_Setopt HTTP_API_ASYNC_OPT_SEPARATE_THREAD HTTP_API_ASYNC_QUEUE_MODE_SEPARATE", m_max_parallel_requests_allowed));

                                    if(!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Setopt(m_queue_handle_on_demand, HTTP_API_ASYNC_OPT_SEPARATE_THREAD, HTTP_API_ASYNC_QUEUE_MODE_SEPARATE)))
                                    {
                                        err = FAILED_SETOPT_OD;
                                    }
                                    else
                                    {
                                        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Set HTTP_API_ASYNC_OPT_SEPARATE_THREAD for the on demand queue"));

                                        //on demand Thread/queue handle is created Create the mutex and cond.
                                        if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexInit(&m_od_dnl_mutex))) {
                                            err = FAILED_OD_MUTEX_INIT;
                                        }
                                        else
                                        {
                                            if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_CondInit(&m_od_dnl_cond)))
                                            {
                                                err = FAILED_OD_COND_INIT;
                                            }
                                        }
                                    }
                                }

                            }
                        }
                    } //End of HTTP_API_ASYNC_Init() success case
                } //End of HTTP_API_Init() success case.
            }
        }
    }

    switch (err) {
        case FAILED_OD_COND_INIT :
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Ctor handling failure od CondInit"));
                if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexDestroy(&m_od_dnl_mutex))) {
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy odDnldMutex"));
                } else {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed odDnldMutex"));
                }
            }
        case FAILED_OD_MUTEX_INIT : // Intentional fallthrough
        case FAILED_SETOPT_OD :
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Ctor handling failure OD SETOPT"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(m_queue_handle_on_demand))) {
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy od Asynchronous HTTP Queue"));
                } else {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Destroyed od Asynchronous HTTP Queue"));
                }
            }

        case FAILED_CREATE_QUEUE_OD :
        case FAILED_SETOPT : // Intentional fallthrough
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Ctor handling failure SETOPT"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(m_queue_handle))) {
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy Asynchronous HTTP Queue"));
                } else {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Destroyed Asynchronous HTTP Queue"));
                }
            }
        case FAILED_CREATE_QUEUE : // Intentional fallthrough
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Ctor handling failure CREATE_QUEUE"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Term())) {
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to terminate Asynchronous HTTP library"));
                } else {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Terminated Asynchronous HTTP library"));
                }
            }
        case FAILED_HTTP_ASYNC_INIT : // Intentional fallthrough
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Ctor handling failure HTTP_ASYNC_INIT"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_Term())) {
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to terminate HTTP library"));
                } else {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Terminated HTTP library"));
                }
            }
        case FAILED_HTTP_INIT :
        case FAILED_GET_THR_PRIO :
            if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_CondDestroy(&dwnldCond))) {
                DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy cond"));
            } else {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed cond"));
            }
        case FAILED_SYNC_COND_INIT :
            if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexDestroy(&dwnldMutex))) {
                DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy mutex"));
            } else {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed mutex"));
            }
        case FAILED_SYNC_MUTEX_INIT :
        case NO_FAILURE :
        default :
            break;
    }

    if(err == NO_FAILURE)
    {
        status = SYSTEM_STATUS_OK;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_DOWNLOADER_Term()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_Term");
    m_is_termination_in_progress = true;

    tnl_downloader_cancel_od_downloads();

    /* Cancel active background downloads if any */
    TNL_DOWNLOADER_CancelDownloadSync();

    /* Free http request resources */
    tnl_downloader_destroy_http_request();


    tnl_downloader_destroy_od_http_requests();

    // Make sure there is nothing stuck in the queue (although all downloads
    // get cancelled in the Term flow anyway...
    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_ResetQueue(m_queue_handle))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to reset Asynchronous HTTP Queue"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Reset Asynchronous HTTP Queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(m_queue_handle))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy Asynchronous HTTP Queue"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Destroyed Asynchronous HTTP Queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_ResetQueue(m_queue_handle_on_demand))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to reset ondemand Asynchronous HTTP Queue"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Reset Asynchronous HTTP Queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(m_queue_handle_on_demand))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy ondemand Asynchronous HTTP Queue"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Destroyed Asynchronous HTTP Queue"));
    }


    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Term())) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to terminate Asynchronous HTTP library"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Terminated Asynchronous HTTP library"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_Term())) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to terminate HTTP library"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL Terminated HTTP library"));
    }

    if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexDestroy(&dwnldMutex))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy mutex"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed mutex"));
    }

    if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_CondDestroy(&dwnldCond))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy cond"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed cond"));
    }

    if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexDestroy(&m_od_dnl_mutex))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy m_od_dnl_mutex"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed m_od_dnl_mutex"));
    }

    if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_CondDestroy(&m_od_dnl_cond))) {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to destroy m_od_dnl_cond"));
        status = SYSTEM_STATUS_NOT_OK;
    } else {
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL destroyed m_od_dnl_cond"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}


uint32_t TNL_DOWNLOADER_GetMaxParallelDownloadCount()
{
    return m_max_parallel_requests_allowed;
}

static size_t tnl_write_callback_od(char* p_data, size_t size, size_t nmemb, void* outstream)
{
    TNL_OD_HTTP_REQUEST_DETAILS *odReqDetails = NULL;
    size_t bytes_used = size * nmemb;

    SYSTEM_STATUS http_status = SYSTEM_STATUS_NOT_OK;
    int http_response_code = 0;


    DIAG_DECLARE_FUNCTION("tnl_write_callback_od");
    DIAG_LOG_FN_ENTRY(gTnlSegmentId);

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("size = %d, nmemb = %d", size, nmemb));

    if(NULL != outstream)
    {
        odReqDetails = (TNL_OD_HTTP_REQUEST_DETAILS*)outstream;
    }
    else
    {
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("write callback received, but userdata is NULL!! Should not happen. Unable to store the data"));
            bytes_used = 0;
    }

    /* If the transfer has been cancelled we will return 0 to the HTTP library,
    which will cause it to cancel the transfer for us. */
    if ( (NULL != odReqDetails) && (odReqDetails->active_request_state == TNL_HTTP_TRANSFER_IN_PROGRESS) )
    {
            TNL_HTTP_REQUEST_DETAILS reqDetails = {0};

            reqDetails.is_init_segment = odReqDetails->is_init_segment;

            if(reqDetails.is_init_segment)
            {
                reqDetails.initSegmentIndex = odReqDetails->initSegmentIndex;
            }
            else
            {
                reqDetails.segmentNum = odReqDetails->segmentNum;
            }

            http_status = HTTP_API_GetInfo(odReqDetails->od_http_request, HTTP_API_INFO_RESPONSE_CODE, &http_response_code);
            if (HTTP_API_E_OK == http_status)
            {
                /* TODO:: Other error codes like 206 (Partial content) needs different handling like, same file has
                 * to be appended. But given the small size of iframe segment, we can safely ignore. There are also
                 * others like FOLLOW/REDIRECTION codes.
                 * All above cases also need to be handled in future as they occur (As of now ignored).
                 */
                if(http_response_code == 200)
                {
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Write segment for [odReqDetails:0x%x, isInitSeg:%u, segNum:%u]", odReqDetails, odReqDetails->is_init_segment, odReqDetails->segmentNum));
                    tnl_write_segment(p_data, bytes_used, &reqDetails);
                }
                else
                {
                    DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Write dummy segment for [odReqDetails:0x%x, isInitSeg:%u, segNum:%u, bytes received = %d] as http_stat_code %u", odReqDetails, odReqDetails->is_init_segment, odReqDetails->segmentNum, bytes_used, http_response_code));
                    TNL_DOWNLOADER_WriteDummySegment(&reqDetails);
                }
            }
    }
    else
    {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("write callback received for a request which is alreayd cancelled. So not storing the content."));
        bytes_used = 0;
    }

    DIAG_LOG_FN_EXIT(gTnlSegmentId, bytes_used);
    return bytes_used;
}

static void tnl_http_async_notification_callback_od(HTTP_API_Handle_t *sessionHandle,
                                                                      HTTP_API_ASYNC_Event_t event,
                                                                      SYSTEM_STATUS status,
                                                                      void *userData)
{
    sessionHandle = NULL;
    TNL_OD_HTTP_REQUEST_DETAILS *odReqDetails = NULL;
    SYSTEM_STATUS http_status = SYSTEM_STATUS_NOT_OK;
    int status_code = 0, i = 0;
    bool isValidResponse = false;

    DIAG_DECLARE_FUNCTION("tnl_http_async_notification_callback_od");
    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("event = %d, status = %d : userData = %p", event, status, userData));

    if(NULL != userData)
    {
        TNL_HTTP_REQUEST_DETAILS reqDetails = {0};

        odReqDetails = (TNL_OD_HTTP_REQUEST_DETAILS*)userData;
        for (i = 0; i < m_od_request_count; i++)
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("[0x%x ==> %u] :: [0x%x of %d ==> %u]", odReqDetails, odReqDetails->segmentNum, &(m_od_requestdetails_list[i]), i, m_od_requestdetails_list[i].segmentNum));
            if(odReqDetails->segmentNum == m_od_requestdetails_list[i].segmentNum)
            {
                isValidResponse = true;
                break;
            }
        }

        if(isValidResponse)
        {
            reqDetails.is_init_segment = odReqDetails->is_init_segment;

            if(reqDetails.is_init_segment)
            {
                reqDetails.initSegmentIndex = odReqDetails->initSegmentIndex;
            }
            else
            {
                reqDetails.segmentNum = odReqDetails->segmentNum;
            }

            http_status = HTTP_API_GetInfo(odReqDetails->od_http_request, HTTP_API_INFO_RESPONSE_CODE, &status_code);
            if (HTTP_API_E_OK == http_status)
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("http status_code = %d for req segment = %u", status_code,reqDetails.segmentNum));
            }

            switch(event)
            {
                case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED"));
                    m_od_cancelled_count ++;
                    break;

                case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
                    break;

                case HTTP_API_ASYNC_EVENT_ERROR:
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("HTTP_API_ASYNC_EVENT_ERROR: http error 0x%x", status));
                case HTTP_API_ASYNC_EVENT_UNDEF:
                case HTTP_API_ASYNC_EVENT_LAST_VALUE:
                case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
                default:
                    TNL_DOWNLOADER_WriteDummySegment(&reqDetails);
                    break;
            }

            TNL_COMMON_MutexLock(&m_od_dnl_mutex);

            /* Mark the request as completed. */
            odReqDetails->active_request_state = m_od_requestdetails_list[i].active_request_state = TNL_HTTP_TRANSFER_UNDEF;
            m_od_response_count++;
            DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("m_od_response_count = %u, m_od_cancelled_count = %u", m_od_response_count, m_od_cancelled_count));

            /* Once response for all requests arrives wake up RequestSync */
            if(m_od_response_count == m_od_request_count)
            {
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Signalling m_od_dnl_cond from async notification callback."));
                TNL_COMMON_CondSignal(&m_od_dnl_cond);
            }

            TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);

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
            printf("\nDownload completed for SegmentNumber = %u, TIME(milli) = %lu, m_od_response_count = %u, m_od_request_count = %u\n", odReqDetails->segmentNum, start_time, m_od_response_count, m_od_request_count);
            fflush(stdout);
            }
#endif
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Stray response 0x%x as the segment %u is beyond current request list", odReqDetails, odReqDetails->segmentNum));
        }

        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Free memory 0x%x", odReqDetails));
        TNL_MEM_free(userData);
        userData = NULL;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit"));
}

SYSTEM_STATUS TNL_DOWNLOADER_DownloadSync(TNL_OD_REQUEST_INFO *od_request_info)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint32_t i = 0;
    uint32_t actual_request_count = 0;

    TNL_OD_HTTP_REQUEST_DETAILS *od_request_details = NULL;


    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_DownloadSync");

    if( (NULL != od_request_info) &&(NULL != od_request_info->segment_list) && (!m_is_termination_in_progress) )
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("isInitSegment = %d, initSegmentIndex = %u, startSegment = %u, segmentCount = %u, first url[0] = %s", od_request_info->segment_list[0].isInitSegment, od_request_info->segment_list[0].initSegmentIndex, od_request_info->segment_list[0].segmentNum, od_request_info->total_count, od_request_info->segment_list[0].url));

        /* If we don't have an active request (first time of use) then create one now. */
        if (!m_od_requestdetails_list)
        {
            uint32_t request_timeout;
            uint32_t request_size;

            m_od_requestdetails_list = (TNL_OD_HTTP_REQUEST_DETAILS *) TNL_MEM_malloc(sizeof(TNL_OD_HTTP_REQUEST_DETAILS) * m_max_parallel_requests_allowed);
            if(NULL != m_od_requestdetails_list)
            {
                memset(m_od_requestdetails_list, 0, (sizeof(TNL_OD_HTTP_REQUEST_DETAILS) * m_max_parallel_requests_allowed) );

                TNL_CONFIG_GetHTTPStreamingRequestTimeout(&request_timeout);
                TNL_CONFIG_GetHTTPIframeRequestBufferSize(&request_size);//set m_request_size = 512K for the time being

                for (i = 0; i < m_max_parallel_requests_allowed; i++)
                {
                    status = tnl_downloader_create_http_request(&(m_od_requestdetails_list[i]), /*tnl_header_callback,*/ tnl_write_callback_od, &(m_od_requestdetails_list[i].od_http_request), &(m_od_requestdetails_list[i].buffer), request_size, (uint8_t)request_timeout);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("failed to create od http request(), status : %d, i = %u", status, i));
                        break;
                    }
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("status after tnl_downloader_create_http_request_od(): %d", status));
                }
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("failed to alloc mem for m_od_requestdetails_list"));
            }
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            uint32_t requests_to_be_scheduled = od_request_info->total_count;
            uint32_t req_index = 0;
            m_od_response_count = 0;
            m_od_cancel_request_count = 0;
            m_od_cancelled_count = 0;

            do
            {
                m_od_response_count = 0;
                m_od_cancel_request_count = 0;
                m_od_cancelled_count = 0;
                actual_request_count = 0;

                if(requests_to_be_scheduled >= m_max_parallel_requests_allowed)
                {
                    m_od_request_count = m_max_parallel_requests_allowed;
                    requests_to_be_scheduled = requests_to_be_scheduled - m_od_request_count;
                }
                else
                {
                    m_od_request_count = requests_to_be_scheduled;
                    requests_to_be_scheduled = 0;
                }

                /* Schedule all request one by one */
                for (i = 0; i < m_od_request_count; i++)
                {
                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("OD url = %s", od_request_info->segment_list[req_index].url ));

                    status = HTTP_API_Setopt(m_od_requestdetails_list[i].od_http_request, HTTP_API_OPT_URL, od_request_info->segment_list[req_index].url);

                    status = tnl_set_secure_socket_opts(&m_od_requestdetails_list[i].od_http_request, od_request_info->segment_list[req_index].url);

                    m_od_requestdetails_list[i].is_init_segment = od_request_info->segment_list[req_index].isInitSegment;
                    if(!(od_request_info->segment_list[req_index].isInitSegment))
                    {
                        m_od_requestdetails_list[i].segmentNum = od_request_info->segment_list[req_index].segmentNum;
                    }
                    else
                    {
                        m_od_requestdetails_list[i].initSegmentIndex = od_request_info->segment_list[req_index].initSegmentIndex;;
                    }
                    m_od_requestdetails_list[i].is_request_in_use = true;
                    m_od_requestdetails_list[i].active_request_state = TNL_HTTP_TRANSFER_IN_PROGRESS;

                    od_request_details = (TNL_OD_HTTP_REQUEST_DETAILS *) TNL_MEM_malloc(sizeof(TNL_OD_HTTP_REQUEST_DETAILS));
                    memset(od_request_details, 0, sizeof(TNL_OD_HTTP_REQUEST_DETAILS));
                    memcpy(od_request_details, &(m_od_requestdetails_list[i]), sizeof(TNL_OD_HTTP_REQUEST_DETAILS));
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Allocate memory 0x%x", od_request_details));
                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("%d ==> 0x%x :: 0x%x for segNum %u", i, &(m_od_requestdetails_list[i]), od_request_details, od_request_details->segmentNum));

                    status = tnl_downloader_schedule_request(&m_queue_handle_on_demand, &(od_request_details->od_http_request), tnl_http_async_notification_callback_od, od_request_details);

                    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("after tnl_downloader_schedule_request_od(), status = %d", status));

                    if(SYSTEM_STATUS_OK == status)
                    {
                        actual_request_count++;
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("http request scheduled for segment Num:  %u", m_od_requestdetails_list[i].segmentNum));
                    }
                    else
                    {
                        m_od_requestdetails_list[i].active_request_state = TNL_HTTP_TRANSFER_UNDEF;
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("failed to schedule request for segmentNum = %u. Should not happen! Skipping this segment.", m_od_requestdetails_list[i].segmentNum));
                       /* Should we create a dummy segment ?*/
                    }
                    req_index++;
                }//end of for

                /* Wait for response/timeout */
                if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexLock(&m_od_dnl_mutex)))
                {
                    DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to LOCK m_od_dnl_mutex"));
                    status = SYSTEM_STATUS_NOT_OK;
                }
                else
                {
                    m_od_request_count = actual_request_count;
                    if( (m_od_request_count > 0) && (m_od_response_count < m_od_request_count) )
                    {
                        //cond wait
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Entering Conditional wait to finish od dnl : req_index = %u, actual_request_count = %u, m_od_request_count = %u", req_index, actual_request_count, m_od_request_count));

                        status = TNL_COMMON_CondTimedWait(&m_od_dnl_cond, &m_od_dnl_mutex, OD_RESPONSE_WAIT_TIME);
                        DIAG_LOG_TNL_MIL(gTnlSegmentId, ("After Conditional wait to finish od dnl : req_index = %u, actual_request_count = %u, m_od_request_count = %u", req_index, actual_request_count, m_od_request_count));

                        TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);

                        if ((status != SYSTEMUTIL_STATUS_OK) && !m_is_termination_in_progress)
                        {
                            if(status == SYSTEMUTIL_STATUS_TIMEDOUT)
                            {
                                /* Response is not received for some segments within expected time.
                                 * if not cancelled, next request schedule using the same request handle will fail.
                                 */
                                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Conditional wait timedout!!! Download did not finish within expected time!!"));
                            }
                            else
                            {
                                /* Failed to conditional wait. */
                                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Conditional wait failed!!! cancel active downloads!!"));
                            }
                            DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Cancel active od requests with m_od_request_count = %u", m_od_request_count));
                            tnl_downloader_cancel_active_od_requests_and_create_dummy_segment();
                        }
                        else if(m_is_termination_in_progress)
                        {
                            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("CondTimedWait Signalled, but termination_in_progress. So Exiting!!"));
                            break;
                        }
                    }
                    else
                    {
                        TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);
                        DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("Either no requests are scheduled, or Response already received for all the requested segments. No need of cond wait"));
                    }
                } /* End of else Mutex locked*/
            } while (requests_to_be_scheduled > 0 );//outer loop
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("tnl_downloader_create_http_request() failed for od request index : %u", i));
        }
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("od_request_info or od_request_info->segment_list is NULL!! OR termination in progress"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static SYSTEM_STATUS tnl_downloader_cancel_active_od_requests_and_create_dummy_segment()
{
    int32_t i = 0;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    TNL_HTTP_REQUEST_DETAILS reqDetails = {0};

    DIAG_DECLARE_FUNCTION("tnl_downloader_cancel_active_od_requests_and_create_dummy_segment");

    TNL_COMMON_MutexLock(&m_od_dnl_mutex);
    for(i = 0; i <m_od_request_count; i++)
    {
        if(m_od_requestdetails_list[i].active_request_state == TNL_HTTP_TRANSFER_IN_PROGRESS)
        {
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("cancelling request for segNum = %u, initSegmentIndex = %u, is_init_segment = %d as response is not yet received after %d ms.", m_od_requestdetails_list[i].segmentNum, m_od_requestdetails_list[i].initSegmentIndex, m_od_requestdetails_list[i].is_init_segment, OD_RESPONSE_WAIT_TIME));

            m_od_requestdetails_list[i].active_request_state = TNL_HTTP_TRANSFER_CANCELLED;

            /* Unlock before making any HTTP calls */
            TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);
            status = tnl_downloader_cancel_request(&m_queue_handle_on_demand, &(m_od_requestdetails_list[i].od_http_request));
            TNL_COMMON_MutexLock(&m_od_dnl_mutex);

            if (!SYSTEM_STATUS_IS_OK(status)) {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Failed to cancel od asynchronous HTTP request"));
            } else {
                status = SYSTEM_STATUS_OK;
                m_od_cancel_request_count ++;
                reqDetails.is_init_segment = m_od_requestdetails_list[i].is_init_segment;

                if(reqDetails.is_init_segment)
                {
                    reqDetails.initSegmentIndex = m_od_requestdetails_list[i].initSegmentIndex;
                }
                else
                {
                    reqDetails.segmentNum = m_od_requestdetails_list[i].segmentNum;
                }
                TNL_DOWNLOADER_WriteDummySegment(&reqDetails);
            }
        }
    }

    /* Cond wait for cancelled. */
    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Entering Conditional wait to finish cancellation of od dnl : cancel_requested = %u", m_od_cancel_request_count));

    status = TNL_COMMON_CondTimedWait(&m_od_dnl_cond, &m_od_dnl_mutex, CANCEL_WAIT_TIME);
    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("After Conditional wait to finish cancellation of od dnl : cancel_requested = %u     cancelled = %u", m_od_cancel_request_count, m_od_cancelled_count));

    TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);

    if (status != SYSTEMUTIL_STATUS_OK)
    {
        if(status == SYSTEMUTIL_STATUS_TIMEDOUT)
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Conditional wait timedout!!! OD Download cancel did not finish within expected time!!"));
        }
        else
        {
            /* Failed to conditional wait. */
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Conditional wait after tnl_downloader_cancel_request() failed!!!"));
        }
    }
    else if(m_is_termination_in_progress)
    {
        DIAG_LOG_TNL_WARN(gTnlSegmentId, ("CondTimedWait Signalled, but termination_in_progress. So Exiting!!"));
    }
    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_DOWNLOADER_Download(TNL_HTTP_REQUEST_DETAILS *requestDetails)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_Download");

    if(!m_is_termination_in_progress)
    {
        DIAG_LOG_TNL_MIL2(gTnlSegmentId, ("going to download : url = %s, segmentNum=%u", requestDetails->objectUrl, requestDetails->segmentNum));

        if (!m_request)
        {
            uint32_t request_timeout;
            // If we don't have an active request (first time of use) then
            // create one now.

            TNL_CONFIG_GetHTTPStreamingRequestTimeout(&request_timeout);
            TNL_CONFIG_GetHTTPIframeRequestBufferSize(&m_request_size);

            status = tnl_downloader_create_http_request(requestDetails, /*tnl_header_callback,*/ tnl_write_callback, &m_request, &m_buffer, m_request_size, (uint8_t)request_timeout);
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
#ifdef SIMULATE_FAILURE
            if(requestDetails->segmentNum==10)
            //if(requestDetails->is_init_segment)
            //if((requestDetails->segmentNum > 0) && ((requestDetails->segmentNum % 10) == 0))
            {
                memset(requestDetails->objectUrl,0,TNL_CONFIG_HTTP_MAX_URL_LENGTH);
                strcpy(requestDetails->objectUrl,"http://xyz.dhina.com");
                //strcpy(requestDetails->objectUrl,"http://cdn-media.ivpdth.in");
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, (">>DK Failing segment %d url:%s\n", requestDetails->segmentNum,requestDetails->objectUrl));
            }
#endif
              status = HTTP_API_Setopt(m_request, HTTP_API_OPT_URL,requestDetails->objectUrl);

              status = tnl_set_secure_socket_opts(&m_request, requestDetails->objectUrl);

    //TODO: check if any other setopt is needed

            m_active_request_state = TNL_HTTP_TRANSFER_IN_PROGRESS;
            status = tnl_downloader_schedule_request(&m_queue_handle, &m_request, tnl_http_async_notification_callback, requestDetails);
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            m_active_request_state = TNL_HTTP_TRANSFER_UNDEF;
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Termination in progress. So exiting. "));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

TNL_HTTP_TRANSFER_STATE TNL_DOWNLOADER_GetDownloadStatus()
{
    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_GetDownloadStatus");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("download status : 0x%x", m_active_request_state));

    return m_active_request_state;
}

SYSTEM_STATUS TNL_DOWNLOADER_CancelDownload()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_CancelDownload");

    if(m_active_request_state == TNL_HTTP_TRANSFER_IN_PROGRESS)
    {
        m_active_request_state = TNL_HTTP_TRANSFER_CANCELLED;
        status = tnl_downloader_cancel_request(&m_queue_handle, &m_request);
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_DOWNLOADER_CancelDownloadSync()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_CancelDownloadSync");

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("m_active_request_state = %d", m_active_request_state));

    if(m_active_request_state == TNL_HTTP_TRANSFER_IN_PROGRESS)
    {
        m_active_request_state = TNL_HTTP_TRANSFER_CANCELLED;
        status = tnl_downloader_cancel_request(&m_queue_handle, &m_request);
        if (status == SYSTEM_STATUS_OK)
        {
            if (!SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexLock(&dwnldMutex)))
            {
                DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to LOCK dwnldMutex"));
                status = SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                /* Wait till cancelled notifcations */
                TNL_COMMON_CondTimedWait(&dwnldCond,&dwnldMutex,CANCEL_WAIT_TIME);
                /* No need to check if timeout/wakeup as we are in TERM */
                TNL_COMMON_MutexUnlock(&dwnldMutex);
            }
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_DOWNLOADER_WriteDummySegment(TNL_HTTP_REQUEST_DETAILS *reqDetails)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("TNL_DOWNLOADER_WriteSegment");

    status = tnl_write_segment(NULL,0,reqDetails);

    return status;
}

static SYSTEM_STATUS tnl_downloader_schedule_request(HTTP_API_ASYNC_Handle_t **p_queue_handle,
                                             HTTP_API_Handle_t                **p_request,
                                             HTTP_API_ASYNC_NotificationCB_t  callback,
                                             void                             *user_data
                                             )
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("tnl_downloader_schedule_request");

    if ( (NULL == p_request) || (NULL == p_queue_handle) ) {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("p_request == NULL or p_queue_handle == NULL"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_WRITEDATA, user_data))) {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_WRITEDATA) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Perform(*p_queue_handle, *p_request, callback, user_data))) {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Failed to trigger asynchronous HTTP request"));
    } else {
        status = SYSTEM_STATUS_OK;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static SYSTEM_STATUS tnl_downloader_cancel_od_downloads()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("tnl_downloader_cancel_od_downloads");

    if (m_od_requestdetails_list)
    {
        int32_t i = 0;

        if (SYSTEM_STATUS_IS_OK(TNL_COMMON_MutexLock(&m_od_dnl_mutex)))
        {
            for(i = 0; i < m_max_parallel_requests_allowed; i++)
            {
                DIAG_LOG_TNL_INFO(gTnlSegmentId, ("m_od_requestdetails_list[i].active_request_state = %d", m_od_requestdetails_list[i].active_request_state));
                if(m_od_requestdetails_list[i].active_request_state == TNL_HTTP_TRANSFER_IN_PROGRESS)
                {
                    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("cancelling request for segNum = %u", m_od_requestdetails_list[i].segmentNum));

                    m_od_requestdetails_list[i].active_request_state = TNL_HTTP_TRANSFER_CANCELLED;

                    /* Unlock around any HTTP calls */
                    TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);
                    status = tnl_downloader_cancel_request(&m_queue_handle_on_demand, &(m_od_requestdetails_list[i].od_http_request));
                    TNL_COMMON_MutexLock(&m_od_dnl_mutex);

                    if (!SYSTEM_STATUS_IS_OK(status)) {
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Failed to cancel od asynchronous HTTP request"));
                    } else {
                        status = SYSTEM_STATUS_OK;
                        m_od_cancel_request_count ++;
                    }
                }
            }

            /* Wait for cancelled notification of segments that are cancelled now or through
             * tnl_downloader_cancel_active_od_requests_and_create_dummy_segment. */
            if((m_od_cancel_request_count > 0) && (m_od_cancel_request_count < m_od_cancelled_count))
            {
                /* Cond wait for cancelled. */
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("Entering Conditional wait to finish cancellation of od dnl : cancel_requested = %u", m_od_cancel_request_count));

                status = TNL_COMMON_CondTimedWait(&m_od_dnl_cond, &m_od_dnl_mutex, CANCEL_WAIT_TIME);
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("After Conditional wait to finish cancellation of od dnl : cancel_requested = %u   cancelled = %u", m_od_cancel_request_count, m_od_cancelled_count));

                TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);

                if (status != SYSTEMUTIL_STATUS_OK)
                {
                    if(status == SYSTEMUTIL_STATUS_TIMEDOUT)
                    {
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Conditional wait timedout!!! OD Download cancel did not finish within expected time!!"));
                    }
                    else
                    {
                        /* Failed to conditional wait. */
                        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Conditional wait after tnl_downloader_cancel_request() failed!!!"));
                    }
                }
            }
            else
            {
                TNL_COMMON_MutexUnlock(&m_od_dnl_mutex);
            }
        }
        else
        {
            DIAG_LOG_TNL_WARN(gTnlSegmentId, ("TNL FAILED to LOCK m_od_dnl_mutex"));
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static SYSTEM_STATUS tnl_downloader_cancel_request(HTTP_API_ASYNC_Handle_t **p_queue_handle,
                                                   HTTP_API_Handle_t       **p_request)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("tnl_downloader_cancel_request");

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_CancelDownload(*p_queue_handle, *p_request))) {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL Failed to cancel asynchronous HTTP request"));
    } else {
        status = SYSTEM_STATUS_OK;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static SYSTEM_STATUS tnl_downloader_create_http_request(void      *user_data,
                                     /*HEADER_CALLBACK           header_callback,*/
                                     HTTP_API_WriteCallback_t  write_callback,
                                     HTTP_API_Handle_t **      p_request,
                                     uint8_t **                p_buffer,
                                     size_t                    buffer_size,
                                     uint8_t                   request_timeout)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("tnl_downloader_create_http_request");

    if( (NULL != p_request) && (NULL != p_buffer) )
    {
        *p_request = HTTP_API_SessionCreate();
        //create buffer
        *p_buffer = (uint8_t*)TNL_MEM_malloc(sizeof(uint8_t) * buffer_size);

        if (!(*p_request) ) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_SessionCreate() FAILED"));
        } else if (!(*p_buffer) ) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" memory allocation of the buffer FAILED"));
        } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_DOWNLOAD_BUFFER, *p_buffer))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_DOWNLOAD_BUFFER) FAILED"));
        } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, /*m_*/buffer_size))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_DOWNLOAD_BUFFERSIZE) FAILED"));
        } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_WRITEFUNCTION, write_callback))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_WRITEFUNCTION) FAILED"));
        /*} else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_WRITEDATA, user_data))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_WRITEDATA) FAILED"));
        } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_HEADERFUNCTION, header_callback))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_HEADERFUNCTION) FAILED"));
        } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_WRITEHEADER, user_data))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_HEADERFUNCTION) FAILED"));*/
        } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(*p_request, HTTP_API_OPT_TIMEOUT, request_timeout))) {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_TIMEOUT) FAILED"));
        }else {
            status = SYSTEM_STATUS_OK;
        }

        if (SYSTEM_STATUS_OK != status) {
            if (*p_buffer) {
                TNL_MEM_free(*p_buffer);
                *p_buffer = NULL;
            }
            if (*p_request) {
                HTTP_API_SessionDestroy(*p_request);
                *p_request = NULL;
            }
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static SYSTEM_STATUS tnl_downloader_destroy_http_request()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if (m_buffer) {
        TNL_MEM_free(m_buffer);
        m_buffer = NULL;
    }
    if (m_request) {
        HTTP_API_SessionDestroy(m_request);
        m_request = NULL;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

static SYSTEM_STATUS tnl_downloader_destroy_od_http_requests()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if (m_od_requestdetails_list)
    {
        int32_t i = 0;
        for(i = 0; i < m_max_parallel_requests_allowed; i++)
        {
            //delete the requests and buffer
            if(m_od_requestdetails_list[i].buffer)
            {
                TNL_MEM_free(m_od_requestdetails_list[i].buffer);
                m_od_requestdetails_list[i].buffer = NULL;
            }
            if(m_od_requestdetails_list[i].od_http_request)
            {
                HTTP_API_SessionDestroy(m_od_requestdetails_list[i].od_http_request);
                m_od_requestdetails_list[i].od_http_request = NULL;
            }
        }

        TNL_MEM_free(m_od_requestdetails_list);
        m_od_requestdetails_list = NULL;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

