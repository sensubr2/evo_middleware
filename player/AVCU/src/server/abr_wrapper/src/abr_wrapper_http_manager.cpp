extern "C"
{
#include "diag_log.h"
#include "avcu_api.h"
#include "avcu_ipc_common.h"
#include "ucos.h"
#include "abrdiagnostics.h"
}
#include "abr_wrapper_http_manager.hpp"
#include "HttpAsyncContentDownload.h"
#include "abr_wrapper_session.hpp"
#include "abr_wrapper_session_interface.hpp"
#ifdef IP_SECURE_SOCKETS
#include "avcu_config.h"
#endif
#include "avcu_common.h"

#ifdef IP_SECURE_SOCKETS
#define IS_STR_EQ(str1,str2)       (!strncmp( str1, str2, strlen(str2) ))
#define HTTPS_PREFIX_LOWER_CASE    "https:"
#define HTTPS_PREFIX_UPPER_CASE    "HTTPS:"
#endif

extern "C"{
extern AVCU_ABR_DIAGNOSTICS  g_avcu_diagnostics;
}


#define MAX_PERCENTAGE_VALUE    (100)

static size_t abr_wrapper_http_manager_write_callback(char* data, size_t size, size_t nmemb, void* outstream)
{
    return static_cast<AbrWrapper::HttpManager*>(outstream)->http_async_write_callback(reinterpret_cast<unsigned char*>(data), size, nmemb);
}

static size_t abr_wrapper_http_manager_header_callback(const char *ptr, size_t size, size_t nmemb, void *outstream)
{
    return static_cast<AbrWrapper::HttpManager*>(outstream)->http_async_header_callback(ptr, size, nmemb);
}

static void abr_wrapper_http_manager_http_async_notification_callback(HTTP_API_Handle_t *sessionHandle,
                                                                      HTTP_API_ASYNC_Event_t event,
                                                                      SYSTEM_STATUS status,
                                                                      void *userData)
{
    sessionHandle = NULL;
    static_cast<AbrWrapper::HttpManager*>(userData)->http_async_notification_callback(event, status);
}

static size_t abr_wrapper_http_manager_http_async_progress_callback(void *clientp,
                                                                        double dltotal,
                                                                        double dlnow,
                                                                        double ultotal,
                                                                        double ulnow)
{
    return static_cast<AbrWrapper::HttpManager*>(clientp)->http_async_progress_callback(dltotal,dlnow,ultotal,ulnow);
}

namespace AbrWrapper {

HttpManager::HttpManager(CircularBuffer *buffer, HTTP_MANAGER_JOB_TYPE job_type, CacheManager * cache_manager, SessionInterface *session_interface)
    : m_buffer(buffer)
    , m_abr_session(NULL)
    , m_active_request(0)
    , m_abr_coupled(false)
    , m_active_request_state(HTTP_TRANSFER_UNDEF)
    , m_active_request_object_type(INTERMEDIATE_BUFFER)
    , m_request_memory(NULL)
    , m_job_type(job_type)
    , m_arbiter(Arbiter::getInstance()) // Enable by default.
    , m_cache_manager(cache_manager)
    , m_content_needs_alignment(false)
    , m_content_alignment_done(false)
    , m_current_requested_segment_position(0U)
    , m_session_interface(session_interface)
    , m_num_of_header_params(0)
    , m_header_info(NULL)
    , m_http_header_list(NULL)
    ,m_http_manager_plbk_progress_listener(NULL)
    ,m_video_segment_size(0U)
{
    AVCU_API_HTTP_REQUEST_HEADERS_PARAMS request_header_params = {0};

    AVCU_CONFIG_GetHTTPStreamingRequestBufferSize(&m_request_size);

    AVCU_CONFIG_GetBufferProgressConfiguration(&m_buffer_configuration_enabled);

    /* retrieve the stored http headers from the current AVCU session */
    AVCU_GetRequestHeaderParams(&request_header_params);
    if(request_header_params.num_of_header_info > 0)
    {
        m_num_of_header_params = request_header_params.num_of_header_info;
        m_header_info = (HTTP_REQUEST_HEADER_INFO*)request_header_params.http_header_info;
    }

    m_scheduler.set_arbiter(m_arbiter);


    // Ensure we don't exceed the circular buffer size
    if (m_request_size > m_buffer->size() / 2)
    {
        m_request_size = m_buffer->size() / 2;
    }

    /* Based on the buffer size, the stream type is updated */
    if(m_buffer->size() == VIDEO_CIRCULAR_BUFFER_SIZE)
    {
        m_stream_type = HTTP_MANAGER_STREAM_TYPE_VIDEO;
    }
    else if(m_buffer->size() == AUDIO_CIRCULAR_BUFFER_SIZE)
    {
        m_stream_type = HTTP_MANAGER_STREAM_TYPE_AUDIO;
    }
    else if(m_buffer->size() == SUBTITLE_CIRCULAR_BUFFER_SIZE)
    {
        m_stream_type = HTTP_MANAGER_STREAM_TYPE_SUBTITLE;
    }
    /* Reset the play parameters */
    memset(&m_stream_metadata,0,sizeof(HTTP_MANAGER_STREAM_METADATA));
    m_segment_response_time = 0;
    m_total_segments = 0;
    m_segment_size = 0;

    // Register HTTP callbacks with CacheManager instance if one has been supplied
    if (m_cache_manager)
    {
        CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

        cacheCallbacks.userData = this;
        cacheCallbacks.notificationCallback = abr_wrapper_http_manager_http_async_notification_callback;
        cacheCallbacks.headerCallback = abr_wrapper_http_manager_header_callback;
        cacheCallbacks.writeCallback = abr_wrapper_http_manager_write_callback;

        m_cache_manager->RegisterHttpCallbacks(&cacheCallbacks);

        if (m_cache_manager->fsAccessorDiskError() && m_session_interface)
        {
            m_session_interface->disk_failure_notify(m_cache_manager->fsAccessorDiskError());
        }
    }

}

HttpManager::~HttpManager()
{
    DIAG_DECLARE_FUNCTION("HttpManager::~HttpManager");

    if (ABR_ASYNC_ACTION_PENDING == cancel_http_request()) {
        m_sem_cancel_request.wait();
    }

    if (m_active_request) {
        if (m_active_request->is_in_use()) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Active request still in use when destroying HttpManager class - may cause a crash"));
        }

        m_num_of_header_params = 0;
        m_header_info = NULL;
        if(NULL != m_http_header_list)
        {
            /* Free the http header list memory */
            HTTP_API_SlistFreeAll(m_http_header_list);
            m_http_header_list = NULL;
        }
        m_stream_type = HTTP_MANAGER_STREAM_TYPE_UNDEF;
        m_active_request->~HttpRequest();
        delete[] m_request_memory;
        m_active_request = 0;
    }

    m_arbiter->releaseInstance();
}

void HttpManager::set_abr_session(ABR_SESSION session) {
    m_abr_session = session;
    m_abr_coupled = true;
}

void HttpManager::remove_abr_session() {
    m_abr_coupled = false;
}

void HttpManager::set_buffer_progress_callback(AVCU_RegisterPlaybackMetadataListener listener) {
    m_http_manager_plbk_progress_listener = listener;
}

uint32_t HttpManager::http_manager_calculate_priority()
{
    uint32_t rv = 0;

    switch(m_job_type)
    {
        case HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD:
            rv = AVCU_CONFIG_ArbiterGetPriority(AVCU_CONFIG_ARBITER_PRIORITY_DOWNLOAD);
            break;

        default:
            rv = AVCU_CONFIG_ArbiterGetPriority(AVCU_CONFIG_ARBITER_PRIORITY_STREAMING);
            break;
    }

    return rv;
}



ABR_ASYNC_ACTION_RESULT HttpManager::issue_http_request(OBJECT_TYPE type,
                                                        const DOWNLOAD_REQUEST_DETAIL *const requestDetails)
{
    DIAG_DECLARE_FUNCTION("HttpManager::issue_http_request");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    SYSTEM_STATUS status;
#ifdef IP_SECURE_SOCKETS
    char *ssl_cainfo  = NULL;
    char *ssl_cipher_list  = NULL;
#endif
    uint32_t header_count = 0;
    char *user_agent  = NULL;
    uint32_t transfer_inactive_timeout = 0;
    uint32_t transfer_inactive_speed = 0;
    PROGRESS_CALLBACK progress_callback = NULL;

    m_active_request_object_type = type;

    // Locking access to m_active_request
    Utils::Lock::ScopedLock lock(m_lock);

    if (!m_active_request)
    {
        // If we don't have an active request (first time of use) then
        // create one now.
        m_request_memory = new char[sizeof(HttpRequest)];

        if (NULL != m_request_memory )
        {
            uint32_t request_timeout;

            if(m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD)
            {
                AVCU_CONFIG_GetHTTPDownloadStreamingRequestTimeout(&request_timeout);
            }
            else
            {
                AVCU_CONFIG_GetHTTPStreamingRequestTimeout(&request_timeout);
            }

            if(m_buffer_configuration_enabled)
            {
                progress_callback = abr_wrapper_http_manager_http_async_progress_callback;
            }
            else
            {
                progress_callback = NULL;
            }
            m_active_request = new (m_request_memory) HttpRequest(this,
                    abr_wrapper_http_manager_header_callback,
                    abr_wrapper_http_manager_write_callback,
                    progress_callback,
                    m_request_size, (uint8_t)request_timeout);
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for HttpRequest"));
            return ABR_ASYNC_ACTION_INVALID_HANDLE;
        }
    }

    if (m_active_request->is_in_use())
    {
        // Should really never happen or invalid API usage by ABR Lib
        DIAG_LOG_ERROR(gAvcuSegmentId, ("HttpRequest already in progress"));
        return ABR_ASYNC_ACTION_INVALID_HANDLE;
    }

    {
        m_active_request->set_user_data(requestDetails->context);

        /* Check if there are any headers to be applied */
        if(m_num_of_header_params > 0)
        {
            /* Create the header list for the first request and for subsequesnt requests re-use the header list */
            if(m_http_header_list == NULL)
            {
                for(header_count = 0; header_count < m_num_of_header_params; header_count++)
                {
                    if(m_header_info[header_count].header != NULL)
                    {
                        m_http_header_list = HTTP_API_SlistAppend(m_http_header_list,(const char *)m_header_info[header_count].header) ;
                    }
                }
            }
            if(m_http_header_list != NULL)
            {
                status = m_active_request->setopt(HTTP_API_OPT_HTTPHEADER,m_http_header_list);
            }
        }

        status = m_active_request->setopt(HTTP_API_OPT_URL, requestDetails->objectUrl);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            switch(requestDetails->contentEncoding)
            {
                case HttpCompressionIdentity:
                    status = m_active_request->setopt(HTTP_API_OPT_ENCODING, "identity");
                    break;

                case HttpCompressionGzip:
                    status = m_active_request->setopt(HTTP_API_OPT_ENCODING, "gzip");
                    //QUESTION: Should HTTP_API_OPT_HTTP_CONTENT_DECODING this be set too?
                    break;
                default:
                    break;
            }
        }

#ifdef IP_SECURE_SOCKETS
        if ( (IS_STR_EQ(requestDetails->objectUrl, HTTPS_PREFIX_LOWER_CASE)) ||
                (IS_STR_EQ(requestDetails->objectUrl, HTTPS_PREFIX_UPPER_CASE)))
        {
            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* Update the maximum SSL version supported */
                status = m_active_request->setopt(HTTP_API_OPT_SSLVERSION,HTTP_API_SSLVERSION_TLSv1_2);
            }
            if (SYSTEM_STATUS_IS_OK(status))
            {
                AVCU_CONFIG_GetSSLCaInfo(&ssl_cainfo);
                if(ssl_cainfo != NULL)
                {
                    /* Changing from HTTP_API_OPT_CAPATH to HTTP_API_OPT_CAINFO,
                     * as it doesn't work in few platforms.
                     */
                    status =m_active_request->setopt( HTTP_API_OPT_CAINFO, ssl_cainfo);
                }
            }
            if (SYSTEM_STATUS_IS_OK(status))
            {
                AVCU_CONFIG_GetSSLCipherList(&ssl_cipher_list);
                if(ssl_cipher_list != NULL)
                {
                    status =m_active_request->setopt( HTTP_API_OPT_SSL_CIPHER_LIST,ssl_cipher_list);
                }
            }
            if (SYSTEM_STATUS_IS_OK(status))
            {
                status =m_active_request->setopt( HTTP_API_OPT_SSL_VERIFYHOST, 0);
            }
            if (SYSTEM_STATUS_IS_OK(status))
            {
                status =m_active_request->setopt( HTTP_API_OPT_SSL_VERIFYPEER, 0);
            }
        }
#endif
        if (SYSTEM_STATUS_IS_OK(status))
        {
            AVCU_CONFIG_GetHTTPUserAgent(&user_agent);
            if(user_agent != NULL)
            {
                status =m_active_request->setopt( HTTP_API_OPT_USERAGENT,user_agent);
            }
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status =m_active_request->setopt( HTTP_API_OPT_FOLLOWLOCATION, 1);
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status =m_active_request->setopt( HTTP_API_OPT_AUTOREFERER, 1);
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status =m_active_request->setopt( HTTP_API_OPT_MAXREDIRS, -1);
        }

        AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveTimeout(&transfer_inactive_timeout);
        AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveSpeed(&transfer_inactive_speed);

        if( (transfer_inactive_timeout > 0) && (transfer_inactive_speed > 0) )
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("setopt AVCU_CURL_TRANSFER_INACTIVE_TIMEOUT: %dSec, AVCU_CURL_TRANSFER_INACTIVE_SPEED:%d", transfer_inactive_timeout, transfer_inactive_speed));
            m_active_request->setopt( HTTP_API_OPT_LOW_SPEED_TIME, transfer_inactive_timeout);
            m_active_request->setopt( HTTP_API_OPT_LOW_SPEED_LIMIT, transfer_inactive_speed);
        }

        /* The buffer progress setopt should be set only if
         * 1. The configuration is enabled
         * 2. The Video buffers are empty - which will be
         *      During start of the playback
         *      Seek
         *      Underflow
         * As soon as the buffers are filled, the setopt will be disabled
         */
        if(m_buffer_configuration_enabled)
        {
            if(((m_buffer->size()) == (m_buffer->available_capacity())) &&
                (requestDetails->requestType == ABR_DOWNLOAD_MEDIA_SEGMENT) &&
                (m_stream_type == HTTP_MANAGER_STREAM_TYPE_VIDEO))
            {
                m_active_request->setopt( HTTP_API_OPT_NOPROGRESS, 0);
            }
            else
            {
                m_active_request->setopt( HTTP_API_OPT_NOPROGRESS, 1);
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (requestDetails->requestSize)
            {
                // Ensure we don't try and download more data than will fit in the circular buffer, as this
                // will cause things to lock up - indicative of an issue in the ABR client...
                if (requestDetails->requestSize > m_buffer->total_capacity())
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Request for %lld byte range too large for buffer size (%lld) - FAILED",
                                requestDetails->requestSize,
                                m_buffer->total_capacity()));
                    // Doesn't really matter what error status we set, so long as we fail.
                    status = AVCU_API_STATUS_NO_AVAIL_MEM;
                }
                else
                {
                    porting::stringstream range_string;
                    range_string << requestDetails->startPosition << "-" << (requestDetails->startPosition + requestDetails->requestSize - 1u);
                    status = m_active_request->setopt(HTTP_API_OPT_RANGE, range_string.str().c_str());
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("HTTP_API_Setopt(HTTP_API_OPT_RANGE, %s) FAILED",
                                    range_string.str().c_str()));
                    }
                }
            }
            else
            {
                /* Since we reuse same HttpRequest object, should reset RANGE if not required */
                status = m_active_request->setopt(HTTP_API_OPT_RANGE, (char*)NULL);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("HTTP_API_Setopt(HTTP_API_OPT_RANGE, NULL) FAILED"));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            void *req_handle;

            //QUESTION: What to do with initialPadding?
            //ANSWER: If affects TS content for packet alignment - for DASH we don't care

            porting::string request_ref;
            if (requestDetails->referenceId)
            {
                request_ref.assign(requestDetails->referenceId);

                // We can also parse off the segmentPosition value (ms) from the referenceId string and
                // use that to give a progress estimate for the download (for when MISSING_DATA gets
                // delivered if the fragment processing is disabled).
                if (porting::string::npos != request_ref.find(" ")) {
                    m_current_requested_segment_position = static_cast<uint32_t>(atoi(request_ref.substr(0, request_ref.find(" ")).c_str()));
                }
            }
            else
            {
                request_ref.assign(requestDetails->objectUrl);
            }

            m_active_request->set_is_from_cache(false);

            // Set request state before starting transfer to try and cater for context switches while
            // making the call to start the transfer
            flag_request_in_use(true);
            m_active_request_state = HTTP_TRANSFER_IN_PROGRESS;

            // If there is a CacheManager instance associated with this HttpManager instance then we will
            // check if requested transfer can be satisfied from the cache.
            if (m_cache_manager)
            {
                // For DASH_DOWNLOAD sessions we don't check the cache for MPD files, preferring instead to
                // always fetch them fresh from the server.
                if ((MEMORY_POOL == m_active_request_object_type) ||
                        (m_job_type != HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD))
                {
                    // Set the request as being from cache here in case the worker thread calls back
                    // with data before this call completes
                    m_active_request->set_is_from_cache(true);
                    if (m_cache_manager->CacheRead(request_ref, requestDetails->startPosition, requestDetails->requestSize))
                    {
                        DIAG_LOG_MIL(gAvcuSegmentId, ("HTTP request cache hit for %s", requestDetails->objectUrl));
                    }
                    else
                    {
                        if (m_job_type != HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("HTTP request cache MISS for %s", requestDetails->objectUrl));
                            status = AVCU_API_STATUS_FAILURE;
                        }
                        else {
                            m_active_request->set_is_from_cache(false);
                        }
                    }
                }
            }

            if (!m_active_request->is_from_cache())
            {
                // If we're about to schedule a request and we're doing a DASH DOWNLOAD
                // we'll inform the CacheManager instance that a transfer is starting.
                if (m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD)
                {
                    m_cache_manager->StartCacheWrite(request_ref, requestDetails->startPosition);
                    // If this is the first request we're scheduling for the download we will
                    // ensure the content is aligned - this is to account for switching from
                    // cache read to http transfer where the content read from disk is not
                    // necessarily an integer multiple of the circular buffer quantum
                    if (!m_content_alignment_done && (MEMORY_POOL == m_active_request_object_type)) {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("Alignment needed for download to cache of  %s for ABR session 0x%08x", requestDetails->objectUrl, (intptr_t)m_abr_session));
                        m_content_needs_alignment = true;
                        m_content_alignment_done = true;
                    }
                }

                status = m_scheduler.schedule_request(m_active_request,
                        abr_wrapper_http_manager_http_async_notification_callback,
                        this,
                        http_manager_calculate_priority(),
                        &req_handle);

                porting::string loggingUrl(requestDetails->objectUrl);
                if (requestDetails->requestSize)
                {
                    porting::stringstream range_string;
                    range_string << requestDetails->startPosition << "-" << (requestDetails->startPosition + requestDetails->requestSize - 1u);
                    loggingUrl.append(" " + range_string.str());
                }

                /* Store the segment request time per stream */
                AVCU_LockPlayStatusInfoMutex();
                m_segment_start_time = (OSTimeGet() * 10);
                AVCU_UnlockPlayStatusInfoMutex();

                DIAG_LOG_MIL(gAvcuSegmentId, ("HTTP request 0x%08x scheduled for %s %s for ABR session 0x%08x", (intptr_t)req_handle, requestDetails->objectUrl, loggingUrl.c_str(), (intptr_t)m_abr_session));
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            m_active_request->~HttpRequest();
            delete[] m_request_memory;
            m_active_request = 0;
            m_active_request_state = HTTP_TRANSFER_UNDEF;
            return ABR_ASYNC_ACTION_INVALID_HANDLE;
        }
        else
        {
            //QUESTION: What to do with error case and ABR?
            return ABR_ASYNC_ACTION_PENDING;
        }
    }
}

ABR_ASYNC_ACTION_RESULT HttpManager::cancel_http_request()
{
    DIAG_DECLARE_FUNCTION("HttpManager::cancel_http_request");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    ABR_ASYNC_ACTION_RESULT status = ABR_ASYNC_ACTION_INVALID_HANDLE;

    // Locking access to m_active_request
    Utils::Lock::ScopedLock lock(m_lock);

    /* Reset the segment start time on cancelling the segment */
    m_segment_start_time = 0;
    if (m_active_request && m_active_request->is_in_use())
    {

        if (m_active_request_state == HTTP_TRANSFER_PENDING_SPACE)
        {
            m_active_request_state = HTTP_TRANSFER_CANCELLED;
            m_condition.signal();
            status = ABR_ASYNC_ACTION_PENDING;
        }
        else if(m_active_request_state == HTTP_TRANSFER_CANCELLED)
        {
            /* Do not issue a cancel request for a context which is already in process of cancellation */
            status = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }
        else
        {
            m_active_request_state = HTTP_TRANSFER_CANCELLED;
            // Ensure the request stays valid while the cancel request
            // is made, as we need to unlock the lock to avoid a potential
            // deadlock between this call and the transfer complete call
            // from the HTTP client.
            flag_request_in_use(true);
            m_lock.unlock();
            // Requests from the cache should not be cancelled in the scheduler
            if (!m_active_request->is_from_cache())
            {
                (void)m_scheduler.cancel_request(m_active_request);
            }
            else
            {
                m_cache_manager->CancelRead();
            }
            m_lock.lock();
            flag_request_in_use(false);
            status = ABR_ASYNC_ACTION_PENDING;
        }
    }


    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

ABR_HEADER_PARSE_STATUS HttpManager::get_response_header(const char *const  headerField,
                                                         const char **const responseValue)
{
    ABR_HEADER_PARSE_STATUS status = ABR_HEADER_MISSING;
    const char *const p_response = m_active_request_headers.get_value(headerField);
    if (NULL != p_response)
    {
        *responseValue = p_response;
        status = ABR_HEADER_PRESENT;
    }
    else
    {
        *responseValue = NULL;
    }


    return status;
}

ABR_ASYNC_ACTION_RESULT HttpManager::force_data_update_notification()
{
    ABR_ASYNC_ACTION_RESULT ret_val = ABR_ASYNC_ACTION_INVALID_HANDLE;
    SYSTEM_STATUS status;

    // Locking access to m_active_request
    Utils::Lock::ScopedLock lock(m_lock);
    if (NULL != m_active_request)
    {
        flag_request_in_use(true);
        m_lock.unlock();
        status = m_active_request->trigger_write_callback();
        m_lock.lock();
        flag_request_in_use(false);
        if (HTTP_API_E_OK == status)
        {
           ret_val = ABR_ASYNC_ACTION_PENDING;
        }
    }
    return ret_val;
}

ABR_ASYNC_ACTION_RESULT HttpManager::free_objects(const OBJECT_TYPE              type,
                                                              const ABR_HTTP_TRANSFER_PIECE *objectData,
                                                              size_t                         objectCount)
{
    ABR_ASYNC_ACTION_RESULT status = ABR_ASYNC_ACTION_INVALID_HANDLE;
    // Nothing to do for other object type
    if (type == MEMORY_POOL)
    {
        bool error = false;
        for (size_t i = 0 ; i < objectCount ; ++i)
        {
            if (! m_buffer->release_content(objectData[i].data, objectData[i].dataByteCount))
            {
                error = true;
            }
        }

        if (! error)
        {
            status = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }
    }
    else
    {
        status = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
    }
    return status;
}

void HttpManager::http_async_notification_callback(HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status)
{
    DIAG_DECLARE_FUNCTION("HttpManager::http_async_notification_callback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    int statuscode;
    ABR_ASYNC_RESULT response = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;

    switch(event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            statuscode = m_active_request->get_http_status_code();
            if(AVCU_HTTP_ERROR_CODE_502==statuscode)
            {
                response = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
            }
            else
            {
                response = ABR_ASYNC_RESULT_CANCELLED;
            }
            break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            response = ABR_ASYNC_RESULT_COMPLETE;

            if(m_stream_type == HTTP_MANAGER_STREAM_TYPE_VIDEO)
            {
                if(m_video_segment_size > g_avcu_diagnostics.max_video_segment_size)
                {
                    AVCU_LockDiagnosticsMutex();
                    g_avcu_diagnostics.max_video_segment_size = m_video_segment_size;
                    AVCU_UnlockDiagnosticsMutex();
                }

                // Reset "m_video_segment_size"
                m_video_segment_size = 0U;
            }

            /* Store the play status info once the download for the stream is succeess */
            AVCU_LockPlayStatusInfoMutex();

            /* Segment response time : (Current Time - Segment Request Time) */
            m_segment_response_time += (((OSTimeGet() * 10)) - m_segment_start_time);
            /* Total number of segments per stream */
            m_total_segments++;
            AVCU_UnlockPlayStatusInfoMutex();

            break;

        case HTTP_API_ASYNC_EVENT_ERROR:
            DIAG_LOG_WARN(gAvcuSegmentId, ("ABR session=0x%x, http error 0x%x", (intptr_t)m_abr_session, status));
            switch(status)
            {

                case HTTP_API_E_COULDNT_RESOLVE_PROXY:
                    response = ABR_ASYNC_RESULT_PROXY_UNREACHABLE;
                    break;

                case HTTP_API_E_COULDNT_RESOLVE_HOST:
                    response = ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED;
                    break;

                case HTTP_API_E_GOT_NOTHING:
                case HTTP_API_E_COULDNT_CONNECT:
                    response = ABR_ASYNC_RESULT_SERVER_UNREACHABLE;
                    break;

                case HTTP_API_E_WRITE_ERROR:
                    {
                        Utils::Lock::ScopedLock lock(m_lock);
                        if (m_active_request_state == HTTP_TRANSFER_CANCELLED)
                        {
                            response = ABR_ASYNC_RESULT_CANCELLED;
                        }
                        if (m_cache_manager && m_cache_manager->fsAccessorDiskError() && m_session_interface)
                        {
                            /* report disk error via session interface */
                            m_session_interface->disk_failure_notify(m_cache_manager->fsAccessorDiskError());
                        }
                    } break;

                case HTTP_API_E_OPERATION_TIMEOUTED:
                    response = ABR_ASYNC_RESULT_SERVER_UNREACHABLE;
                    break;

                default:
                    response = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
                    break;
            }
            break;

        case HTTP_API_ASYNC_EVENT_UNDEF:
        case HTTP_API_ASYNC_EVENT_LAST_VALUE:
        case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
        default:
            response = ABR_ASYNC_RESULT_CANCELLED;
            break;
    }

    void * user_data = m_active_request->get_user_data();
    bool is_from_cache = m_active_request->is_from_cache();
    {
        Utils::Lock::ScopedLock lock(m_lock);
        m_active_request_state = HTTP_TRANSFER_UNDEF;
        m_active_request_headers.clear();
        flag_request_in_use(false);
    }

    // If we're doing a DASH DOWNLOAD we'll inform the CacheManager instance that
    // the transfer has ended.
    if ((m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) &&
            (!is_from_cache ))
    {
        m_cache_manager->EndCacheWrite(response == ABR_ASYNC_RESULT_COMPLETE ?
                CacheManager::WRITE_COMPLETE :
                CacheManager::WRITE_CANCELLED);
        if (m_cache_manager->fsAccessorDiskError() && m_session_interface)
        {
            /* report disk error via session interface */
            m_session_interface->disk_failure_notify(m_cache_manager->fsAccessorDiskError());
        }
    }

    if (m_abr_coupled)
    {
#ifdef ENABLE_MPEG_DASH
        if ((m_arbiter) && !is_from_cache)
        {
            Utils::Lock::ScopedLock lock(m_lock);
            m_arbiter->request_complete(m_active_request);
        }

        // If the manager dtor is called and a transfer is still pending
        // we don't want to call back the ABR library if it has already destroyed
        // the session
        AbrAsyncTransferComplete(m_abr_session, this, user_data, response);
#endif
    }
    else
    {
        m_sem_cancel_request.post();
    }
}

size_t HttpManager::http_async_progress_callback(double dltotal,double dlnow,double ultotal,double ulnow)
{
    static double last_downloaded_segment_size = 0.0;
    static uint32_t last_segment_download_in_percent = 0;
    AVCU_API_PLAYBACK_PROGRESS_METADATA progress_metadata;

    /* Used in case of Data Upload - Not relevant for download case */
    (void)ultotal;
    (void)ulnow;

    /* Inform the Client only if the data downloaded is non zero and not same as the previous one */
    if((dlnow != last_downloaded_segment_size) && (dlnow != 0.0) && (dltotal != 0.0) && (m_http_manager_plbk_progress_listener))
    {
        last_downloaded_segment_size = dlnow;
        memset(&progress_metadata,0,sizeof(AVCU_API_PLAYBACK_PROGRESS_METADATA));
        progress_metadata.playback_progress_type = AVCU_API_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD;
        progress_metadata.metadata_payload.segment_download_metadata.segment_type = AVCU_API_DOWNLOAD_SEGMENT_TYPE_MEDIA;
        progress_metadata.metadata_payload.segment_download_metadata.segment_download_in_percent = ((dlnow * 100)/(dltotal));

        /* Avoid sending duplicate values to MW - the callback returns value in float and the value sent to MW is in integer
         * For e.g. dltotal = 1397216.000000  dlnow = 308720.000000  %value = 22.09
         *                                    dlnow = 314373.600000  %value = 22.50
         *                                    dlnow = 317866.640000  %value = 22.75
         */
        if(last_segment_download_in_percent < progress_metadata.metadata_payload.segment_download_metadata.segment_download_in_percent)
        {
            /*Reset the value once the download percentage reaches to max value */
            if(progress_metadata.metadata_payload.segment_download_metadata.segment_download_in_percent == MAX_PERCENTAGE_VALUE)
            {
                last_segment_download_in_percent = 0;
            }
            else
            {
                last_segment_download_in_percent = progress_metadata.metadata_payload.segment_download_metadata.segment_download_in_percent;
            }
            m_http_manager_plbk_progress_listener(m_abr_session,progress_metadata);
        }
    }
    return 0;
}

size_t HttpManager::http_async_header_callback(const char* p_header_data, size_t data_size, size_t nitems)
{
    size_t res = 0;
    if ((m_arbiter) && !m_active_request->is_from_cache())
    {
        Utils::Lock::ScopedLock lock(m_lock);
        if (m_arbiter->wait_on_request(m_active_request, &m_condition))
        {
            m_condition.wait(lock);
        }
    }

    if (0 == strcmp(p_header_data, "\r\n"))
    {
        if (m_abr_coupled)
        {
#ifdef ENABLE_MPEG_DASH
            if (!AbrAsyncHttpResponseReceived(m_abr_session, this, m_active_request->get_user_data(), m_active_request->get_http_status_code()))
            {
                cancel_http_request();
            }
#endif
        }
        res = data_size * nitems;
    }
    else
    {
        res = m_active_request_headers.parse_header(p_header_data, data_size *nitems);
    }
    return res;
}

size_t HttpManager::http_async_write_callback(unsigned char* p_data, size_t data_size, size_t nitems)
{
    DIAG_DECLARE_FUNCTION("HttpManager::http_async_write_callback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    ABR_HTTP_TRANSFER_PIECE object_data;
    CircularBuffer::Allocation allocations[2];
    size_t bytes_used = data_size * nitems;

    if (m_abr_coupled) {
#ifdef ENABLE_MPEG_DASH
        if (MEMORY_POOL == m_active_request_object_type) {

            // If the available capacity is not yet available this is going to block
            // Supply the conditional to the circular fer here so that
            // it can signal it when there is space.
            {
                Utils::Lock::ScopedLock lock(m_lock);
                // If the transfer has been cancelled we will return 0 to the HTTP library,
                // which will cause it to cancel the transfer for us.
                if (m_active_request_state == HTTP_TRANSFER_IN_PROGRESS)
                {
                    if ((m_arbiter) && !m_active_request->is_from_cache())
                    {
                        m_arbiter->bytes_received(m_active_request, data_size*nitems);
                        if (m_arbiter->wait_on_request(m_active_request, &m_condition))
                        {
                            m_condition.wait(lock);
                        }
                    }


                    // For DASH download we will need to flush the circular buffer contents to disk if there
                    // is not sufficient space for the next transfer, as there is no other mechanism to
                    // remove content from the circular buffer in a download job.
                    size_t l_available_capacity = m_buffer->available_capacity();

                    if ((m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) &&
                            (!m_active_request->is_from_cache()) &&
                            (l_available_capacity < data_size * nitems))
                    {
                        if (m_cache_manager->FlushToDisk())
                        {
                            bytes_used = 0;
                            m_active_request_state = HTTP_TRANSFER_CANCELLED;
                        }
                    }

                    if ((bytes_used) &&
                        (!m_buffer->signal_availability(data_size * nitems, &m_condition, &m_lock))) {
                        m_active_request_state = HTTP_TRANSFER_PENDING_SPACE;
                        AbrAsyncHttpDataReceived(m_abr_session, this, m_active_request->get_user_data(), NULL, ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE);
                        m_condition.wait(lock);

                        // If the transfer has been cancelled while we were waiting for space
                        // we will return 0 to the HTTP library, which will cause it to cancel
                        // the transfer for us.
                        if (m_active_request_state == HTTP_TRANSFER_CANCELLED) {
                            bytes_used = 0;
                        } else {
                            m_active_request_state = HTTP_TRANSFER_IN_PROGRESS;
                            // Signal to the ABR library that downloading has resumed.  This
                            // allows the ABR library to correctly calculate the available bit
                            // rate.
                            AbrAsyncHttpDataReceived(m_abr_session, this, m_active_request->get_user_data(), NULL, ABR_ASYNC_PROGRESS_IO_PENDING);
                        }
                    }
                }
                else
                {
                    bytes_used = 0;
                }
            }

            if (bytes_used) {
                (void)memset_s(allocations, sizeof(allocations), 0, sizeof(allocations));

                if (m_content_needs_alignment) {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Aligning transfer to buffer quantum"));
                }
                if (!m_buffer->store_content(p_data, data_size * nitems, allocations, m_content_needs_alignment))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to store %d bytes to circular buffer - fail transfer"));
                    bytes_used = 0;
                    m_active_request_state = HTTP_TRANSFER_CANCELLED;
                }
                else
                {

                    if (m_content_needs_alignment && ((intptr_t)allocations[0].m_data % 4096 != 0)) {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Allocation was not aligned to 4K boundary (%p)", allocations[0].m_data));
                    }

                    object_data.data = allocations[0].m_data;
                    object_data.dataByteCount = allocations[0].m_data_size;
                    if (allocations[1].m_data)
                    {
                        if ((m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) &&
                                (!m_active_request->is_from_cache()))
                        {
                            m_cache_manager->AddCacheEntry(allocations[0]);
                            m_cache_manager->AddCacheEntry(allocations[1]);
                        }

                        AVCU_LockPlayStatusInfoMutex();
                        m_segment_size += (data_size * nitems);
                        AVCU_UnlockPlayStatusInfoMutex();
                        AbrAsyncHttpDataReceived(m_abr_session, this, m_active_request->get_user_data(), &object_data, ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME);
                        object_data.data = allocations[1].m_data;
                        object_data.dataByteCount = allocations[1].m_data_size;
                        AbrAsyncHttpDataReceived(m_abr_session, this, m_active_request->get_user_data(), &object_data, ABR_ASYNC_PROGRESS_IO_PENDING);
                    }
                    else
                    {
                        if ((m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) &&
                                (!m_active_request->is_from_cache()))
                        {
                            /* no need to check for disk write failure here since a disk write in ->AddcacheEntry()
                             * is only possible when writing an entry into an MPD file which in all cases will be of
                             * an INTERMEDIATE_BUFFER object storage type */
                            m_cache_manager->AddCacheEntry(allocations[0]);
                        }
                        AbrAsyncHttpDataReceived(m_abr_session, this, m_active_request->get_user_data(), &object_data, ABR_ASYNC_PROGRESS_IO_PENDING);
                    }
                }

                m_content_needs_alignment = false;
            }
        }
        else {
            Utils::Lock::ScopedLock lock(m_lock);

            if (m_active_request_state == HTTP_TRANSFER_IN_PROGRESS) {
                if ((m_arbiter) && !m_active_request->is_from_cache())
                {
                    m_arbiter->bytes_received(m_active_request, data_size*nitems);
                }

                if ((m_job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) &&
                        (!m_active_request->is_from_cache()))
                {
                    allocations[0].m_data = p_data;
                    allocations[0].m_data_size = data_size * nitems;
                    if (m_cache_manager->AddCacheEntry(allocations[0]))
                    {
                        bytes_used = 0;
                        m_active_request_state = HTTP_TRANSFER_CANCELLED;
                    }
                }
                if (m_active_request_state != HTTP_TRANSFER_CANCELLED)
                {
                    object_data.data = p_data;
                    object_data.dataByteCount = data_size * nitems;
                    AbrAsyncHttpDataReceived(m_abr_session, this, m_active_request->get_user_data(), &object_data, ABR_ASYNC_PROGRESS_IO_PENDING);
                }
            } else {
                // If the transfer has been cancelled we will return 0 to the HTTP library
                // which will cause it to cancel the transfer for us.
                bytes_used = 0;
            }
        }
#endif
    }

    if(m_stream_type == HTTP_MANAGER_STREAM_TYPE_VIDEO)
    {
        m_video_segment_size += bytes_used;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, bytes_used);
    return bytes_used;
}

void HttpManager::flag_request_in_use(bool in_use)
{
    if (in_use) {
        // Ensure the request stays valid
        m_active_request->set_in_use(true);
    } else {
        m_active_request->set_in_use(false);
    }
}
HTTP_MANAGER_STREAM_METADATA HttpManager::get_stream_metadata(void)
{
    AVCU_LockPlayStatusInfoMutex();

    m_stream_metadata.segment_response_time = m_segment_response_time;
    m_stream_metadata.total_segment_size = m_segment_size;
    m_stream_metadata.total_segments = m_total_segments;
    AVCU_UnlockPlayStatusInfoMutex();

    return m_stream_metadata;
}
void HttpManager::reset_stream_metadata(void)
{
    AVCU_LockPlayStatusInfoMutex();

    memset(&m_stream_metadata,0,sizeof(HTTP_MANAGER_STREAM_METADATA));
    m_segment_response_time = 0;
    m_total_segments = 0;
    m_segment_size = 0;

    AVCU_UnlockPlayStatusInfoMutex();
}


} // namespace AbrWrapper
#ifdef ENABLE_MPEG_DASH
extern "C" {

ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const headerField, const char ** const responseValue)
{
    return static_cast<AbrWrapper::HttpManager*>(downloadHandle)->get_response_header(headerField, responseValue);
}
ABR_HTTP_HANDLE AbrAsyncCreateHttpContentDownload(const ABR_SESSION session,
                                                  const unsigned long maximumMemoryPoolSize,
                                                  const MemoryPoolType memoryPoolType,
                                                  int* supportedUsage)
{
    ABR_HTTP_HANDLE          result = ABR_INVALID_HTTP_HANDLE;
    AbrWrapper::HttpManager *manager = static_cast<AbrWrapper::Session*>(AbrGetUserData(session))->get_http_manager(memoryPoolType);
    if (manager)
    {
        manager->set_abr_session(session);

        result          = manager;
        *supportedUsage = ABR_HTTP_POOL_IS_CIRCULAR;
    }
    return result;
}

ABR_ASYNC_ACTION_RESULT AbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle)
{
    AbrWrapper::HttpManager *manager = static_cast<AbrWrapper::HttpManager*>(downloadHandle);
    manager->remove_abr_session();
    return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
}


ABR_ASYNC_ACTION_RESULT AbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails)
{
    return static_cast<AbrWrapper::HttpManager*>(handle)->issue_http_request(type, requestDetails);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle)
{
    return static_cast<AbrWrapper::HttpManager*>(handle)->cancel_http_request();
}

ABR_ASYNC_ACTION_RESULT AbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle)
{
    return static_cast<AbrWrapper::HttpManager*>(handle)->force_data_update_notification();
}


ABR_ASYNC_ACTION_RESULT AbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount)
{
    return static_cast<AbrWrapper::HttpManager*>(handle)->free_objects(type, objectData, objectCount);
}

}
#endif



