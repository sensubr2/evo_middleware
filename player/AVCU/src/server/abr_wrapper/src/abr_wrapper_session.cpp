
extern "C"
{
#include "diag_log.h"
#include "abrdiagnostics.h"
}
#include "abr_wrapper_session.hpp"
#include "abr_wrapper_api.h"
#include "avcu_common.h" // Required for DIAG segment id
#include "ABR.h"
#include <time.h>

#define MS_PER_SEC (1000U)
#define NS_PER_MS  (1000000U)

using namespace AbrWrapper;

extern "C"
{
extern AVCU_ABR_DIAGNOSTICS g_avcu_diagnostics;
}

extern void MS_RegisterGetResponseHeaderFn(ABR_HEADER_PARSE_STATUS (*fn)(ABR_HTTP_HANDLE handle, const char *const responseHeader, const char **const responseValue));

static void AVCU_RegisterPlaybackMetadataListener(ABR_SESSION session,AVCU_API_PLAYBACK_PROGRESS_METADATA progress_metadata)
{
    static_cast<Session*>(AbrGetUserData(session))->m_playback_progress_listener((static_cast<Session*>(AbrGetUserData(session))->get_avcu_session()),progress_metadata);
}

static void abr_wrapper_cb_handle_ready(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig)
{
    static_cast<Session*>(AbrGetUserData(session))->handle_ready();
}

static ABR_PTS_90_KHZ abr_wrapper_cb_get_last_display_pts(ABR_SESSION session)
{
    return static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->get_last_display_pts();
}

static void abr_wrapper_cb_start_of_chunk(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->start_of_chunk(chunkInfo);
}

static void abr_wrapper_cb_end_of_chunk(ABR_SESSION session)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_end_of_chunk();
}

static void abr_wrapper_cb_render_data(ABR_SESSION session, const enum ABR_RENDER_TYPE renderType)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->render_data(renderType);
}

static void abr_wrapper_cb_flush_chunk_tokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->flush_chunk_tokens(tokens, tokenCount);
}

static void abr_wrapper_cb_handle_tick(ABR_SESSION, const ABR_PTS_90_KHZ tick)
{

}

#ifdef ABR_USE_STREAM_FLAGS
static void abr_wrapper_cb_handle_pes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_pes(pes, streamFlags);
}
static void abr_wrapper_cb_handle_pes_for_download(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_pes_for_download(pes);
}
#else
static void abr_wrapper_cb_handle_pes(ABR_SESSION session, const ABR_PES* const pes)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_pes(pes);
}
static void abr_wrapper_cb_handle_pes_for_download(ABR_SESSION session, const ABR_PES* const pes)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_pes_for_download(pes);
}
#endif

static void abr_wrapper_cb_handle_refresh_sub_channels(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans,const unsigned long chunkDurationMs)
{
    static_cast<Session*>(AbrGetUserData(session))->get_stream_selector()->handle_refresh_sub_channels(subchannels, noOfSubchans,chunkDurationMs);
}

static void abr_wrapper_cb_handle_handle_refresh_streams(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams)
{
    static_cast<Session*>(AbrGetUserData(session))->get_stream_selector()->handle_refresh_streams(streams, noOfStreams);
}

static void abr_wrapper_cb_handle_handle_eof(ABR_SESSION session)
{
    Session * p_session = static_cast<Session*>(AbrGetUserData(session));
    if (!p_session->destroy_in_progress()) {
        p_session->get_data_manager()->handle_eof();
        p_session->get_stream_selector()->handle_eof();
    }
}
static void abr_wrapper_cb_handle_period_transition(ABR_SESSION session,ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo)
{
    Session * p_session = static_cast<Session*>(AbrGetUserData(session));
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_period_transition_for_trickmode(periodTransitionInfo);
}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
static void abr_wrapper_cb_handle_segment_uri_details(ABR_SESSION session, const ABR_URI_LIST *uriList)
{
    static_cast<Session*>(AbrGetUserData(session))->get_playback_controller()->handle_segment_uri_details(uriList);
}
#endif

static void abr_wrapper_cb_handle_handle_eof_for_download(ABR_SESSION session)
{
    Session * p_session = static_cast<Session*>(AbrGetUserData(session));
    if (!p_session->destroy_in_progress()) {
        // For download session EOF notification is expected to be send to upper layers after license has been acquired. Therefore
        // we order pre-processor to acquire license first and then EOF gets handles as usual.
        p_session->get_pre_processor()->handle_eof_for_download(abr_wrapper_cb_handle_handle_eof);
    }
}

static void abr_wrapper_cb_handle_handle_statistics(ABR_SESSION session, const ABR_FEEDBACK_DETAIL *const feedback)
{
    static_cast<Session*>(AbrGetUserData(session))->get_data_manager()->handle_statistics(feedback);
}

static void abr_wrapper_cb_handle_status_catcher(ABR_SESSION session, const enum ABR_STATUS status_code)
{
    DIAG_LOG_MIL2(gAvcuSegmentId, ("status_code: %s",abr_wrapper_get_abr_status_to_string(status_code)));
}
static enum RETRIEVAL_ERROR_ACTION abr_wrapper_cb_handle_index_error_ex(ABR_SESSION session, const enum ABR_STATUS status_code, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo)
{
    return static_cast<Session*>(AbrGetUserData(session))->get_stream_selector()->handle_index_error(status_code, downloadStatusInfo);
}

static enum RETRIEVAL_ERROR_ACTION abr_wrapper_cb_handle_index_error(ABR_SESSION session, const enum ABR_STATUS status_code)
{
    return static_cast<Session*>(AbrGetUserData(session))->get_stream_selector()->handle_index_error(status_code, NULL);
}

static enum RETRIEVAL_ERROR_ACTION abr_wrapper_cb_handle_content_error_ex(ABR_SESSION session, const enum ABR_STATUS status_code, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo)
{
    return static_cast<Session*>(AbrGetUserData(session))->handle_content_retrieval_error(status_code, downloadStatusInfo);
}


static enum RETRIEVAL_ERROR_ACTION abr_wrapper_cb_handle_content_error(ABR_SESSION session, const enum ABR_STATUS status_code)
{
    return static_cast<Session*>(AbrGetUserData(session))->handle_content_retrieval_error(status_code, NULL);
}

static void abr_wrapper_cb_handle_asset_info(ABR_SESSION session, const ABR_ASSET_INFO *asset_info)
{
    Session * wrapperSession = static_cast<Session*>(AbrGetUserData(session));
    wrapperSession->get_data_manager()->handle_asset_info(asset_info);

    // We've parsed the MPD file, so in a download session this would be a good opportunity to call AbrStart
    // which we do through the session's "handle_ready" method
    if (Session::DOWNLOAD_SESSION == wrapperSession->get_session_type())
    {
        wrapperSession->handle_ready();
    }

    // Update dai_event_stream_availability, if dateRangeCount more than 0.
    if ((asset_info->_dateRangeCount > 0) && (asset_info->_dateRangeInfo != NULL))
    {
        wrapperSession->set_dash_dynamicAds_available_flag(true);
    }

}

static ABR_LICENSE_ACQUISITION_STATUS abr_wrapper_cb_handle_license_acquistion(ABR_SESSION session, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo)
{
    return static_cast<Session*>(AbrGetUserData(session))->get_pre_processor()->handle_license_acquistion(
            session,
            preProcessInfo,
            numberOfPreProcessInfo);
}

static ABR_LICENSE_ACQUISITION_STATUS abr_wrapper_cb_handle_license_acquistion_for_download(ABR_SESSION session, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo)
{
    return static_cast<Session*>(AbrGetUserData(session))->get_pre_processor()->handle_license_acquistion_for_download(
            session,
            preProcessInfo,
            numberOfPreProcessInfo);
}

static void abr_wrapper_cb_logger_ex(ABR_SESSION session,
                                     const char  *threadName,
                                     const char  *file,
                                     const int   line,
                                     const int   logLevel,
                                     const char  *logEntry)
{
    DIAG_DECLARE_FUNCTION("abr_wrapper_cb_logger_ex");


    struct timespec ts;

    // use CLOCK_MONOTONIC if it's available
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == -1)
    {
        // otherwise use CLOCK_REALTIME
        if (errno == EINVAL) {
            clock_gettime(CLOCK_REALTIME, &ts);
        }
    }

    unsigned long t = static_cast<unsigned long>(((uint64_t)ts.tv_sec * MS_PER_SEC) + ts.tv_nsec / NS_PER_MS);
    static unsigned long startTime = t;

    int level = AbrLoggerExtractLogLevel(logLevel);
    int priority = AbrLoggerExtractPriority(logLevel);
    const char* levels[] = {"Error", "Warning","Milestone","Message","Trace"};


    switch(logLevel) {
        case ABR_LOG_ERROR:
            if ((threadName != NULL) && (threadName [0] != '\0')){
                DIAG_LOG_ABR_ERROR(gAvcuSegmentId, ("ABR: [%lu] [%p] {%s} %s: (%s:%d) %s", t - startTime, session, threadName, levels[level], file, line, logEntry));
            }
            else{
                DIAG_LOG_ABR_ERROR(gAvcuSegmentId, ("ABR: [%lu] [%p] %s: (%s:%d) %s", t - startTime, session, levels[level], file, line, logEntry));
            }
            break;
        case ABR_LOG_WARNING:
            if ((threadName != NULL) && (threadName [0] != '\0')){
                DIAG_LOG_ABR_WARN(gAvcuSegmentId, ("ABR: [%lu] [%p] {%s} %s: (%s:%d) %s", t - startTime, session, threadName, levels[level], file, line, logEntry));
            }
            else{
                DIAG_LOG_ABR_WARN(gAvcuSegmentId, ("ABR: [%lu] [%p] %s: (%s:%d) %s", t - startTime, session, levels[level], file, line, logEntry));
            }
            break;
        case ABR_LOG_MILESTONE:
            if ((threadName != NULL) && (threadName [0] != '\0')){
                DIAG_LOG_ABR_MIL(gAvcuSegmentId, ("ABR: [%lu] [%p] {%s} %s: (%s:%d) %s", t - startTime, session, threadName, levels[level], file, line, logEntry));
            }
            else{
                DIAG_LOG_ABR_MIL(gAvcuSegmentId, ("ABR: [%lu] [%p] %s: (%s:%d) %s", t - startTime, session, levels[level], file, line, logEntry));
            }
            break;
        case ABR_LOG_MESSAGE:
            if ((threadName != NULL) && (threadName [0] != '\0')){
                DIAG_LOG_ABR_MIL2(gAvcuSegmentId, ("ABR: [%lu] [%p] {%s} %s: (%s:%d) %s", t - startTime, session, threadName, levels[level], file, line, logEntry));
            }
            else{
                DIAG_LOG_ABR_MIL2(gAvcuSegmentId, ("ABR: [%lu] [%p] %s: (%s:%d) %s", t - startTime, session, levels[level], file, line, logEntry));
            }
            break;
        case ABR_LOG_TRACE:
            if ((threadName != NULL) && (threadName [0] != '\0')){
                DIAG_LOG_ABR_INFO(gAvcuSegmentId, ("ABR: [%lu] [%p] {%s} %s: (%s:%d) %s", t - startTime, session, threadName, levels[level], file, line, logEntry));
            }
            else{
                DIAG_LOG_ABR_INFO(gAvcuSegmentId, ("ABR: [%lu] [%p] %s: (%s:%d) %s", t - startTime, session, levels[level], file, line, logEntry));
            }
            break;
        default:
            break;
    }
}

static void abr_wrapper_cb_handle_delivery_mode_change(
        ABR_SESSION session,
        const enum ABR_DELIVERY_MODE oldDeliveryMode,
        const enum ABR_DELIVERY_MODE newDeliveryMode)
{

    static_cast<Session*>(AbrGetUserData(session))->get_playback_controller()->handle_delivery_mode_change(
            oldDeliveryMode,
            newDeliveryMode);
}


static int abr_wrapper_cb_async_preprocess(ABR_SESSION session,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        const unsigned char *const sourceData,
        unsigned char *const intermediateBuffer,
        unsigned char *const destinationBuffer,
        const unsigned long dataLength,
        ABR_PREPROCESS_RESULT *const result)
{
    return static_cast<Session*>(AbrGetUserData(session))->get_pre_processor()->handle_pre_process(
            session,
            preProcessInfo,
            sourceData,
            intermediateBuffer,
            destinationBuffer,
            dataLength,
            result);
}


static void abr_wrapper_cb_async_handleKeyUriChange(ABR_SESSION session, const char *const uri)
{
    static_cast<Session*>(AbrGetUserData(session))->get_pre_processor()->handle_key_uri_change_abr_cb(session, uri);
}


Session::StreamManagers::StreamManagers(uint8_t * assignedBuffer
        , size_t bufferSize
        , HTTP_MANAGER_JOB_TYPE jobType
        , ABR_STREAM_TYPE streamType
        , porting::string & cacheFolder
        , CacheFileSystemAccessor* fsAccessor
        , WorkerController* workerController
        , SessionInterface *session_iface
        )
    : m_assignedBuffer(assignedBuffer)
    , m_circularBuffer(NULL)
    , m_httpManager(NULL)
    , m_cacheManager(NULL)
    , m_session_iface(session_iface)
{
    DIAG_DECLARE_FUNCTION("Session::StreamManagers::StreamManagers");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (m_assignedBuffer == NULL)
    {
        if (bufferSize != 0u)
        {
            char *circBuffMemory = static_cast<char *>(AVCU_MEM_malloc(sizeof(CircularBuffer)));
            if (NULL != circBuffMemory)
            {
                m_circularBuffer = new (circBuffMemory) CircularBuffer(bufferSize);
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for CircularBuffer instance"));
            }
        }
    }
    else
    {
        char *circBuffMemory = static_cast<char *>(AVCU_MEM_malloc(sizeof(CircularBuffer)));
        if (NULL != circBuffMemory)
        {
            m_circularBuffer = new (circBuffMemory) CircularBuffer(m_assignedBuffer, bufferSize);
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for CircularBuffer instance"));
        }
    }

    if (m_circularBuffer != NULL)
    {
        // If we're creating an HttpMananger instance for a DOWNLOAD job type then we will
        // need to create a CacheManager instance as well and pass that to the HttpManager.
        // Similarly, if we are doing a DASH playback job and have been passed a cache folder
        // to use then we will create a cache manager instance.
        if ((HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD == jobType) ||
                ((HTTP_MANAGER_JOB_TYPE_DASH == jobType) &&
                 cacheFolder.size() != 0))
        {
            if (!workerController)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("No WorkerController instance - unable to create CacheManager instance"));
            }
            else
            {
                char * cacheMgrMemory = static_cast<char *>(AVCU_MEM_malloc(sizeof(CacheManager)));
                if (NULL != cacheMgrMemory) {
                    m_cacheManager = new (cacheMgrMemory) CacheManager(cacheFolder, m_circularBuffer, workerController, streamType, fsAccessor, (jobType == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) );
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for CachManager instance"));
                }
            }
        }

        char* httpMgrMemory = static_cast<char *>(AVCU_MEM_malloc(sizeof(HttpManager)));
        if (NULL != httpMgrMemory)
        {
            m_httpManager = new (httpMgrMemory) HttpManager(m_circularBuffer,jobType,m_cacheManager, m_session_iface);
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for HttpManager instance"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

Session::StreamManagers::~StreamManagers()
{
    if (NULL != m_httpManager)
    {
        delete m_httpManager;
    }
    if (NULL != m_cacheManager)
    {
        delete m_cacheManager;
    }
    if (NULL != m_circularBuffer)
    {
        delete m_circularBuffer;
    }
}


Session::Session(uint32_t           avcu_session,
        uint32_t           cmd_region_size,
        uint8_t           *p_cmd_region,
        const char* const  p_manifest_uri,
        AVCU_API_ABR_ASSET_TYPE abr_asset_type,
        const AVCU_ABR_WRAPPER_API_DecryptionParams * decryption_params,
        const char* const  p_cache_folder,
        uint32_t           tnl_preferred_seek_interval_in_ms,
        AVCU_API_VIDEO_SELECTION_CAP video_selection_cap
        )
    :
        m_avcu_session(avcu_session),
        m_stream_selector(avcu_session,p_manifest_uri),
        m_playback_controller(&m_stream_selector),
        m_data_manager(avcu_session, &m_stream_selector, &m_playback_controller, cmd_region_size, p_cmd_region, this, &m_worker_controller),
        m_pre_processor(avcu_session, &m_worker_controller,&m_EVPDecrypter_worker),
        m_session_allocation(NULL),
        m_content_retrieval_error_listener(NULL),
        m_content_retrieval_error_listener_ex(NULL),
        m_disk_failure_listener(NULL),
        m_cache_folder(p_cache_folder == NULL ? "" : p_cache_folder),
        m_fs_accessor(m_cache_folder),
        m_video_stream_managers(
                NULL,
                VIDEO_CIRCULAR_BUFFER_SIZE,
                p_cache_folder == NULL ? HTTP_MANAGER_JOB_TYPE_UNDEF : HTTP_MANAGER_JOB_TYPE_DASH,
                ABR_STREAM_VIDEO,
                m_cache_folder,
                &m_fs_accessor,
                &m_worker_controller),
        m_audio_stream_managers(
                NULL,
                AUDIO_CIRCULAR_BUFFER_SIZE,
                p_cache_folder == NULL ? HTTP_MANAGER_JOB_TYPE_UNDEF : HTTP_MANAGER_JOB_TYPE_DASH,
                ABR_STREAM_AUDIO,
                m_cache_folder,
                &m_fs_accessor,
                &m_worker_controller),
        m_subtitle_stream_managers(
                NULL,
                SUBTITLE_CIRCULAR_BUFFER_SIZE,
                p_cache_folder == NULL ? HTTP_MANAGER_JOB_TYPE_UNDEF : HTTP_MANAGER_JOB_TYPE_DASH,
                ABR_STREAM_SUBTITLE,
                m_cache_folder,
                &m_fs_accessor,
                &m_worker_controller),
        m_session_type(STREAMING_SESSION),
        m_abr_asset_type(abr_asset_type),
        m_destroy_in_progress(false),
        m_video_selection_cap(video_selection_cap)
{
    memset(&m_decryption_params, 0, sizeof(AVCU_ABR_WRAPPER_API_DecryptionParams));
    if (decryption_params != NULL)
    {
        m_decryption_params = *decryption_params;
    }

    m_tnl_preferred_seek_interval_in_ms = tnl_preferred_seek_interval_in_ms;

    AVCU_LockDiagnosticsMutex();
    g_avcu_diagnostics.last_position_delivered_by_abr = 0;
    g_avcu_diagnostics.last_position_delivered_to_ms = 0;
    g_avcu_diagnostics.license_fetch_time_avg = 0;
    g_avcu_diagnostics.license_fetch_last_error = 0;
    g_avcu_diagnostics.license_fetch_num_failures = 0;
    g_avcu_diagnostics.decryption_time_average = 0.0;
    g_avcu_diagnostics.content_type = AVCU_API_CONTENT_TYPE_UNDEFINED;
    g_avcu_diagnostics.drm_type = AVCU_API_DRM_TYPE_NONE;
    g_avcu_diagnostics.hls_type = AVCU_API_HLS_TYPE_NONE;
    g_avcu_diagnostics.max_video_segment_size = 0U;
    memset(g_avcu_diagnostics.segment_first_position, ILLEGAL_SEGMENT_POSITION, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_index, ILLEGAL_STREAM_ID, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_start_time, ILLEGAL_SEGMENT_TIME, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_presentation_time, ILLEGAL_SEGMENT_TIME, CORE_MAX_ABR_STREAM_TYPE);
    m_stream_selector.reset_adaptation_set_info();
    if(strstr(p_manifest_uri, DASH_URL_EXTN) != NULL)
    {
        m_session_format = SESSION_FORMAT_DASH;
        g_avcu_diagnostics.content_type = AVCU_API_CONTENT_TYPE_DASH;
        m_stream_selector.set_session_type(AbrWrapper::StreamSelector::STREAM_SESSION_FORMAT_DASH);
    }
    else if(strstr(p_manifest_uri, HLS_URL_EXTN) != NULL)
    {
        m_session_format = SESSION_FORMAT_HLS;
        g_avcu_diagnostics.content_type = AVCU_API_CONTENT_TYPE_HLS;
        m_stream_selector.set_session_type(AbrWrapper::StreamSelector::STREAM_SESSION_FORMAT_HLS);
        //create EVP thread only for HLS, its required for CLEARKEY Decryption
        m_EVPDecrypter_worker.start();
    }
    AVCU_UnlockDiagnosticsMutex();

    DIAG_LOG_MIL(gAvcuSegmentId, ("m_session_format = %d",m_session_format));

    // -1 Corresponds to default ABR log Max line length of 300
    AbrSetLoggerEx(&abr_wrapper_cb_logger_ex, -1);
    AbrSetHttpApiType(ABR_HTTP_ASYNC_TYPE);
    m_worker_controller.start();
    create_abr_session();

    m_playback_controller.set_abr_session(m_abr_session);
    m_stream_selector.set_abr_session(m_abr_session);
    m_pre_processor.set_abr_session(m_abr_session);

    if (p_cache_folder != NULL) {
        m_stream_selector.set_subchannel_restriction(AbrWrapper::StreamSelector::VIDEO_HIGHEST_BITRATE_ONLY);
    }

    if (( -1 != m_video_selection_cap.video_h_res ) && ( -1 != m_video_selection_cap.video_v_res )) {
        m_stream_selector.set_subchannel_restriction(AbrWrapper::StreamSelector::VIDEO_PARAM_CAPPED);
        m_stream_selector.set_preferred_video_param(m_video_selection_cap);
    }
}

Session::Session(uint32_t avcu_session,
        const char* const p_manifest_uri,
        AVCU_API_ABR_ASSET_TYPE abr_asset_type,
        DOWNLOAD_SESSION_PARAMETERS &session_params)
    :
        m_avcu_session(avcu_session),
        m_stream_selector(avcu_session,p_manifest_uri),
        m_playback_controller(&m_stream_selector),
        m_data_manager(avcu_session, &m_stream_selector, &m_playback_controller, 0, NULL, this, &m_worker_controller),
        m_pre_processor(avcu_session, &m_worker_controller,&m_EVPDecrypter_worker),
        m_session_allocation(NULL),
        m_content_retrieval_error_listener(NULL),
        m_content_retrieval_error_listener_ex(NULL),
        m_disk_failure_listener(NULL),
        m_cache_folder(session_params.p_cache_folder == NULL ? "" : session_params.p_cache_folder),
        m_fs_accessor(m_cache_folder),
        m_video_stream_managers(session_params.dl_video_buffer, session_params.dl_video_size, HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD, ABR_STREAM_VIDEO, m_cache_folder, &m_fs_accessor, &m_worker_controller, this),
        m_audio_stream_managers(session_params.dl_audio_buffer, session_params.dl_audio_size, HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD, ABR_STREAM_AUDIO, m_cache_folder, &m_fs_accessor, &m_worker_controller, this),
        m_subtitle_stream_managers(session_params.dl_subs_buffer, session_params.dl_subs_size, HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD, ABR_STREAM_SUBTITLE, m_cache_folder, &m_fs_accessor, &m_worker_controller, this),
        m_session_type(DOWNLOAD_SESSION),
        m_abr_asset_type(abr_asset_type),
        m_destroy_in_progress(false)
{
    memset(&m_decryption_params, 0, sizeof(AVCU_ABR_WRAPPER_API_DecryptionParams));

    // -1 Corresponds to default ABR log Max line length of 300
    AbrSetLoggerEx(&abr_wrapper_cb_logger_ex, -1);
    AbrSetHttpApiType(ABR_HTTP_ASYNC_TYPE);
    m_worker_controller.start();
    if(strstr(p_manifest_uri, HLS_URL_EXTN) != NULL){
        //create EVP thread only for HLS, its required for CLEARKEY Decryption
         m_EVPDecrypter_worker.start();
     }
    create_abr_session();

    m_playback_controller.set_abr_session(m_abr_session);
    m_stream_selector.set_abr_session(m_abr_session);
    m_stream_selector.set_subchannel_restriction(StreamSelector::VIDEO_HIGHEST_BITRATE_ONLY);
    m_stream_selector.select_all_streams(true);
    m_pre_processor.set_abr_session(m_abr_session);

    // Set the quantum size on the circular buffers to be 4k for alignment
    // with the XTVFS file system.
    size_t object_quantum_size = DL_ALIGNMENT;
    CircularBuffer* buffer = get_circular_buffer(VideoMemoryPool);
    if(NULL != buffer)
    {
        buffer->set_object_quantum_size(object_quantum_size);
    }

    buffer = get_circular_buffer(AudioMemoryPool);
    if(NULL != buffer)
    {
        buffer->set_object_quantum_size(object_quantum_size);
    }

    buffer = get_circular_buffer(SubtitleMemoryPool);
    if(NULL != buffer)
    {
        buffer->set_object_quantum_size(object_quantum_size);
    }

    m_stream_selector.begin_streaming();
}


Session::~Session()
{
    DIAG_DECLARE_FUNCTION("~Session");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    m_playback_controller.stop();
    m_playback_controller.set_abr_session(NULL);
    m_stream_selector.set_abr_session(NULL);
    destroy_abr_session();

    AVCU_LockDiagnosticsMutex();
    g_avcu_diagnostics.last_position_delivered_by_abr = 0;
    g_avcu_diagnostics.last_position_delivered_to_ms = 0;
    g_avcu_diagnostics.drm_provision_complete = 0;
    g_avcu_diagnostics.license_fetch_time_avg = 0;
    g_avcu_diagnostics.license_fetch_last_error = 0;
    g_avcu_diagnostics.license_fetch_num_failures = 0;
    g_avcu_diagnostics.decryption_time_average = 0.0;
    g_avcu_diagnostics.content_type = AVCU_API_CONTENT_TYPE_UNDEFINED;
    g_avcu_diagnostics.drm_type = AVCU_API_DRM_TYPE_NONE;
    g_avcu_diagnostics.hls_type = AVCU_API_HLS_TYPE_NONE;
    g_avcu_diagnostics.max_video_segment_size = 0U;
    memset(g_avcu_diagnostics.segment_first_position, ILLEGAL_SEGMENT_POSITION, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_index, ILLEGAL_STREAM_ID, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_start_time, ILLEGAL_SEGMENT_TIME, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_presentation_time, ILLEGAL_SEGMENT_TIME, CORE_MAX_ABR_STREAM_TYPE);
    m_stream_selector.reset_adaptation_set_info();
    AVCU_UnlockDiagnosticsMutex();

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void Session::create_abr_session()
{
    ABR_CALLBACKS abr_session_callbacks;
    ABR_SESSION_CONFIG abr_session_config;
    AVCU_CONFIG_ABR_SESSION_CONFIG avcu_abr_session_config;
    SYSTEM_STATUS stat;

    DIAG_DECLARE_FUNCTION("Session::create_abr_session");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    porting::memset(&abr_session_callbacks, 0, sizeof(ABR_CALLBACKS));
    porting::memset(&abr_session_config, 0, sizeof(ABR_SESSION_CONFIG));
    porting::memset(&avcu_abr_session_config, 0, sizeof(AVCU_CONFIG_ABR_SESSION_CONFIG));

    abr_session_callbacks._demux._handleTick        = abr_wrapper_cb_handle_tick;
    abr_session_callbacks._startOfChunk             = abr_wrapper_cb_start_of_chunk;
    abr_session_callbacks._endOfChunk               = abr_wrapper_cb_end_of_chunk;
    abr_session_callbacks._renderData               = abr_wrapper_cb_render_data;
    abr_session_callbacks._demux._handleReady       = abr_wrapper_cb_handle_ready;

    abr_session_callbacks._getLastDisplayPts        = abr_wrapper_cb_get_last_display_pts;
    abr_session_callbacks._refreshSubchannels       = abr_wrapper_cb_handle_refresh_sub_channels;
    abr_session_callbacks._refreshStreams           = abr_wrapper_cb_handle_handle_refresh_streams;
    abr_session_callbacks._flushChunkTokens         = abr_wrapper_cb_flush_chunk_tokens;
    abr_session_callbacks._handleStatistics         = abr_wrapper_cb_handle_handle_statistics;
    abr_session_callbacks._statusCatcher            = abr_wrapper_cb_handle_status_catcher;
    abr_session_callbacks._handleDeliveryModeChangeCompleteNotification = abr_wrapper_cb_handle_delivery_mode_change;

    abr_session_callbacks._network._startOfAssetDownload     = abr_wrapper_cb_handle_asset_info;
    abr_session_callbacks._network._handleAssetDetailChange  = abr_wrapper_cb_handle_asset_info;

    if(m_session_format == SESSION_FORMAT_HLS)
    {
        abr_session_callbacks._network._handleKeyUriChange       = abr_wrapper_cb_async_handleKeyUriChange;
        abr_session_callbacks._network._preProcessAsync          = abr_wrapper_cb_async_preprocess;
        /* _payloadThresholdPercentage = 50 means, Any segment payload whose size is above 50% of the size of circular buffer
        will not be downloaded and one variant lower will be requested.*/
        abr_session_config._payloadThresholdPercentage = 50;
    }
    else if(m_session_format == SESSION_FORMAT_DASH)
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        /* For DASH, decryption is done as part of End of Chunk notification from ABR. */
        abr_session_callbacks._network._preProcessAsync          = NULL;
#else
        abr_session_callbacks._network._preProcessAsync          = abr_wrapper_cb_async_preprocess;
#endif
    }

    if (m_session_type == DOWNLOAD_SESSION)
    {
        abr_session_config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;
        abr_session_callbacks._demux._handleAllPes = abr_wrapper_cb_handle_pes_for_download;
        abr_session_callbacks._licenseAcquisition = abr_wrapper_cb_handle_license_acquistion_for_download;
        abr_session_callbacks._network._endOfAssetDownload = abr_wrapper_cb_handle_handle_eof_for_download;
        abr_session_callbacks._handleContentRetrievalErrorEx  = abr_wrapper_cb_handle_content_error_ex;
        abr_session_callbacks._handleIndexingRetrievalErrorEx  = abr_wrapper_cb_handle_index_error_ex;
    }
    else
    {
        abr_session_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        abr_session_callbacks._handleContentRetrievalErrorEx  = abr_wrapper_cb_handle_content_error_ex;
        abr_session_callbacks._handleIndexingRetrievalErrorEx  = abr_wrapper_cb_handle_index_error_ex;
        abr_session_callbacks._demux._handleAllPes = abr_wrapper_cb_handle_pes;
        abr_session_callbacks._licenseAcquisition = abr_wrapper_cb_handle_license_acquistion;
        abr_session_callbacks._endOfContent = abr_wrapper_cb_handle_handle_eof;
    }
    abr_session_callbacks._handlePeriodTransition = abr_wrapper_cb_handle_period_transition;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
    abr_session_callbacks._handleSegmentUriDetails = abr_wrapper_cb_handle_segment_uri_details;

    abr_session_config._thumbnailPreferredIntervalMs = m_tnl_preferred_seek_interval_in_ms;
#endif

    abr_session_config._protocolType = ABR_PROTOCOL_TYPE_NDS;
    abr_session_config._maximumMemoryPoolSize = VIDEO_CIRCULAR_BUFFER_SIZE;
    abr_session_config._maximumAudioMemoryPoolSize = AUDIO_CIRCULAR_BUFFER_SIZE;
    abr_session_config._maximumSubtitleMemoryPoolSize = SUBTITLE_CIRCULAR_BUFFER_SIZE;
    abr_session_config._userData = this;
    abr_session_config._strategyType = ABR_STRATEGY_COOPERATIVE;
    abr_session_config._flushCapabilities = ABR_SESSION_CONFIG::FlushPartialMedia;


    abr_session_config._decrypt._blockSizeMax = m_decryption_params.block_size_max;
    abr_session_config._decrypt._blockSizeMin = m_decryption_params.block_size_min;
    abr_session_config._decrypt._blockSizeStep = m_decryption_params.block_size_step;
    abr_session_config._decrypt._blockAddressAlignment = m_decryption_params.block_address_alignment;
    abr_session_config._decrypt._destBuff = NULL;
    abr_session_config._decrypt._inPlace = 1;
    abr_session_config._decrypt._drm_decrypt_buffer = m_decryption_params.p_cmd_region;
    abr_session_config._decrypt._drm_decrypt_buffer_len = m_decryption_params.cmd_region_size;
    /*_enableVirtualLivePoint set as 1 to support the live pause scenario */
    abr_session_config._enableVirtualLivePoint = 1;

    stat = AVCU_CONFIG_GetABRSessionConfiguration(&avcu_abr_session_config);
    if(stat == AVCU_API_STATUS_OK)
    {
        abr_session_config._cappedIframeToDeliver = avcu_abr_session_config.iframe_trick_delivery_cap;
        /* Providing _afterChangeTuneTimeMs is crucial for session restore functionality.
         *
         * When it is missing ABR will ignore bitrate value restored with AbrRestoreSession() when making initial bitrate selections.
         */
        abr_session_config._afterChangeTuneTimeMs = avcu_abr_session_config.tune_deadline_ms;
        abr_session_config._selection._tune._lowerBoundBps = avcu_abr_session_config.tune_bps;
        abr_session_config._selection._tune._minContentBufferedMs = avcu_abr_session_config.tune_buffered_ms;
        abr_session_config._selection._tune._targetDeadlineMs = avcu_abr_session_config.tune_deadline_ms ;

        abr_session_config._selection._seek._lowerBoundBps = avcu_abr_session_config.seek_bps;
        abr_session_config._selection._seek._minContentBufferedMs = avcu_abr_session_config.seek_buffered_ms;
        abr_session_config._selection._seek._targetDeadlineMs = avcu_abr_session_config.seek_deadline_ms ;

        abr_session_config._selection._underflow._lowerBoundBps= avcu_abr_session_config.underflow_bps ;
        abr_session_config._selection._underflow._minContentBufferedMs = avcu_abr_session_config.underflow_buffered_ms;
        abr_session_config._selection._underflow._targetDeadlineMs = avcu_abr_session_config.underflow_deadline_ms ;

        abr_session_config._cappedBufferLevelMs = avcu_abr_session_config.transition_buffered_ms;
        abr_session_config._selection._transitionPoints._maxBufferMs = avcu_abr_session_config.transition_buffered_ms;

        abr_session_config._numConsecutiveLowBitratesToClearAvgBitrate = avcu_abr_session_config.bitrate_reset;
        abr_session_config._minimumGapBetweenRateUpdatesMs = avcu_abr_session_config.rate_updates_gap;

        abr_session_config._abrDashTrickModeType = avcu_abr_session_config.trick_mode_type;

    }
    else
    {
        abr_session_config._cappedIframeToDeliver = 4U;
        /* Providing _afterChangeTuneTimeMs is crucial for session restore functionality.
         *
         * When it is missing ABR will ignore bitrate value restored with AbrRestoreSession() when making initial bitrate selections.
         */
        abr_session_config._afterChangeTuneTimeMs = 2500;
        abr_session_config._selection._tune._lowerBoundBps = 0;
        abr_session_config._selection._tune._minContentBufferedMs = 1;
        abr_session_config._selection._tune._targetDeadlineMs = 2500;

        abr_session_config._selection._seek._lowerBoundBps = 0;
        abr_session_config._selection._seek._minContentBufferedMs = 1;
        abr_session_config._selection._seek._targetDeadlineMs = 2500;

        abr_session_config._selection._underflow._lowerBoundBps= 0;
        abr_session_config._selection._underflow._minContentBufferedMs = 1;
        abr_session_config._selection._underflow._targetDeadlineMs = 2500;

        abr_session_config._cappedBufferLevelMs = 30000U;
        abr_session_config._selection._transitionPoints._maxBufferMs = 30000;

        abr_session_config._numConsecutiveLowBitratesToClearAvgBitrate = 2;
        abr_session_config._minimumGapBetweenRateUpdatesMs =6000;

        abr_session_config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS;

    }
    switch(m_abr_asset_type)
    {
        case AVCU_API_ABR_ASSET_TYPE_LIVE:
        abr_session_config._assetTypeHint = ABR_ASSET_TYPE_LIVE;
        break;
        default:
        abr_session_config._assetTypeHint = ABR_ASSET_TYPE_VOD;
        break;
    }

    /* Threshold expressed in milliseconds to the segment to snap in case of live content playback */
    abr_session_config._quirks._quirkDashInitialAudioSelectionSnapThresholdMs = 50;


    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._cappedIframeToDeliver = %d",abr_session_config._cappedIframeToDeliver));

    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._afterChangeTuneTimeMs = %d", abr_session_config._afterChangeTuneTimeMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._tune._lowerBoundBps = %d", abr_session_config._selection._tune._lowerBoundBps));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._tune._minContentBufferedMs = %d", abr_session_config._selection._tune._minContentBufferedMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._tune._targetDeadlineMs = %d", abr_session_config._selection._tune._targetDeadlineMs));

    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._seek._lowerBoundBps = %d", abr_session_config._selection._seek._lowerBoundBps));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._seek._minContentBufferedMs = %d", abr_session_config._selection._seek._minContentBufferedMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._seek._targetDeadlineMs = %d", abr_session_config._selection._seek._targetDeadlineMs));

    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._underflow._lowerBoundBps = %d", abr_session_config._selection._underflow._lowerBoundBps));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._underflow._minContentBufferedMs = %d", abr_session_config._selection._underflow._minContentBufferedMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._underflow._targetDeadlineMs = %d", abr_session_config._selection._underflow._targetDeadlineMs));

    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._cappedBufferLevelMs = %d", abr_session_config._cappedBufferLevelMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._selection._transitionPoints._maxBufferMs = %d", abr_session_config._selection._transitionPoints._maxBufferMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._numConsecutiveLowBitratesToClearAvgBitrate = %d", abr_session_config._numConsecutiveLowBitratesToClearAvgBitrate));

    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._minimumGapBetweenRateUpdatesMs = %d", abr_session_config._minimumGapBetweenRateUpdatesMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("abr_session_config._abrDashTrickModeType = %d", abr_session_config._abrDashTrickModeType));

    m_abr_session = AbrCreateSession(abr_session_callbacks, abr_session_config);

    DIAG_LOG_INFO(gAvcuSegmentId, ("Session::create_abr_session"));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);

}


void Session::destroy_abr_session()
{
    get_playback_controller()->stop();
    m_destroy_in_progress = true;
    AbrDestroySession(m_abr_session);
}

void Session::handle_ready(void)
{
    if (! m_playback_controller.is_started())
    {
        m_data_manager.handle_streaming_ready();
    }

    m_playback_controller.handle_streaming_ready();
}

CircularBuffer* Session::get_circular_buffer(MemoryPoolType type)
{
    CircularBuffer* buffer = NULL;

    DIAG_DECLARE_FUNCTION("Session::get_circular_buffer");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    switch (type)
    {
        case VideoMemoryPool:
            buffer = m_video_stream_managers.m_circularBuffer;
            break;
        case AudioMemoryPool:
            buffer = m_audio_stream_managers.m_circularBuffer;
            break;
        case SubtitleMemoryPool:
            buffer = m_subtitle_stream_managers.m_circularBuffer;
            break;
        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Unknown memory pool type: MemoryPoolType(%d)", type));
            buffer = m_video_stream_managers.m_circularBuffer;
            break;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("Session::get_circular_buffer() Buffer=0x%x", buffer));
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
    return buffer;
}

HttpManager* Session::get_http_manager(MemoryPoolType type)
{
    HttpManager* manager = NULL;
    DIAG_DECLARE_FUNCTION("Session::get_http_manager");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    switch (type)
    {
        case VideoMemoryPool:
            manager = m_video_stream_managers.m_httpManager;
            break;
        case AudioMemoryPool:
            manager = m_audio_stream_managers.m_httpManager;
            break;
        case SubtitleMemoryPool:
            manager = m_subtitle_stream_managers.m_httpManager;
            break;

        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Unknown memory pool type: MemoryPoolType(%u)", type));
            manager = m_video_stream_managers.m_httpManager;
            break;
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
    return manager;
}

void Session::disk_failure_notify(uint32_t error_code)
{
    if (m_disk_failure_listener) {
        m_disk_failure_listener(m_avcu_session, error_code);
    }
}

HttpManager* Session::get_http_manager(ABR_STREAM_TYPE type)
{
    HttpManager* manager = NULL;
    DIAG_DECLARE_FUNCTION("Session::get_http_manager");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    switch (type)
    {
        case ABR_STREAM_VIDEO:
            manager = m_video_stream_managers.m_httpManager;
            break;
        case ABR_STREAM_AUDIO:
            manager = m_audio_stream_managers.m_httpManager;
            break;
        case ABR_STREAM_SUBTITLE:
            manager = m_subtitle_stream_managers.m_httpManager;
            break;

        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Unknown memory pool type: ABR_STREAM_TYPE(%u)", type));
            manager = m_video_stream_managers.m_httpManager;
            break;
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
    return manager;
}


ABR_SERIALISE_SESSION_RETURNS Session::abr_serialise_session(char* p_buffer,
                                                                         int*  p_buffer_length) const
{
    ABR_SERIALISE_SESSION_RETURNS abr_status;

    abr_status = AbrSerialiseSession(m_abr_session,
                                     p_buffer,
                                     p_buffer_length);
    return abr_status;
}

ABR_SERIALISE_SESSION_RETURNS Session::abr_restore_session(char* p_buffer,
                                                                       int * p_buffer_length) const
{
    ABR_SERIALISE_SESSION_RETURNS abr_status;
    abr_status = AbrRestoreSession(m_abr_session,
                                   p_buffer,
                                   p_buffer_length);
    return abr_status;
}

void Session::register_content_retrieval_error_listener(AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener listener)
{
    m_content_retrieval_error_listener = listener;
}

void Session::register_content_retrieval_error_listener_ex(AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx listener)
{
    m_content_retrieval_error_listener_ex = listener;
}


void Session::register_disk_failure_listener(AVCU_ABR_WRAPPER_API_DiskFailureListener listener)
{
    m_disk_failure_listener = listener;
}

void Session::register_playback_progress_info_listener(AVCU_ABR_WRAPPER_API_PlaybackProgresssMetadataListener listener)
{
    m_playback_progress_listener = listener;
}

enum RETRIEVAL_ERROR_ACTION Session::handle_content_retrieval_error(const enum ABR_STATUS status_code, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo)
{
    RETRIEVAL_ERROR_ACTION action = ABR_RETRY;
    SYSTEM_STATUS avcu_error_status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("handle_content_retrieval_error");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if ((NULL == m_content_retrieval_error_listener) && (NULL == m_content_retrieval_error_listener_ex))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Content retrieval error received but no listener registered status_code:%s",abr_wrapper_get_abr_status_to_string(status_code)));
    }
    else
    {
        bool notify_listener = true;

        switch(status_code)
        {
            case ABR_STATUS_MALFORMED_URI:
                avcu_error_status = AVCU_API_STATUS_INVALID_URL;
            break;

            case ABR_STATUS_POINTER_FILE_CORRUPT:
            case ABR_STATUS_OBJECT_NOT_AVAILABLE:
                avcu_error_status = AVCU_API_STATUS_CONTENT_NOT_FOUND;
            break;

            case ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED:
            case ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED:
                avcu_error_status = AVCU_API_STATUS_ACCESS_FORBIDDEN;
            break;

            case ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY:
                avcu_error_status = AVCU_API_STATUS_NO_AVAIL_MEM;
            break;

            case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
            case ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE:
            case ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT:
            case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:
                avcu_error_status = AVCU_API_STATUS_IP_NETWORK_DOWN;
                if (m_session_type == DOWNLOAD_SESSION) {
                    // For download sessions we will not raise these errors to the listener because we
                    // want the ABR client to keep retrying to fetch the content in this case, rather than
                    // the listener stopping the session when it gets the error notification.
                    notify_listener = false;
                }
            break;
            case ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE :
                avcu_error_status = AVCU_API_STATUS_NO_STREAM_SELECTED;
                action = ABR_DONT_RETRY;
                break;

            default:
                 avcu_error_status = AVCU_API_STATUS_CONNECTION_ERROR;
             break;
        }

        if (notify_listener) {
            if (m_content_retrieval_error_listener != NULL) {
                m_content_retrieval_error_listener(m_avcu_session, (m_session_type == DOWNLOAD_SESSION) ? status_code : avcu_error_status);
            } else if ((m_content_retrieval_error_listener_ex != NULL) && (downloadStatusInfo != NULL)) {
                AVCU_API_ERROR_STATUS error_status;
                error_status.status = avcu_error_status;
                error_status.error_code = downloadStatusInfo->_statusCode; // http status code
                DIAG_LOG_MIL2(gAvcuSegmentId, (" http_error_code = %d avcu_error_status = %d",error_status.error_code, error_status.status));
                m_content_retrieval_error_listener_ex(m_avcu_session, &error_status);
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, action);
    return action;
}

// Implementation of the public API of AVCU ABR WRAPPER
extern "C" {

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_CreateSession(AVCU_ABR_WRAPPER_Handle * p_handle,
                                                 AVCU_ABR_WRAPPER_API_StreamingSessionParams * session_params)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_CreateSession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    enum ABR_POSITION_TYPE position_type = ABR_POSITION_INVALID;

    char* sessionMemory = new char[sizeof(Session)];

    if (NULL != sessionMemory) {
        Session* p_session = new (sessionMemory) Session(session_params->avcu_session,
                session_params->cmd_region_size,
                session_params->p_cmd_region,
                reinterpret_cast<char*>(session_params->p_manifest_uri),
                session_params->abr_asset_type,
                session_params->decryption_params,
                reinterpret_cast<const char*>(session_params->p_cache_folder),
                session_params->preferred_tnl_seek_interval_in_ms,
                session_params->video_selection_cap
                );

        /* Store the initial postion with the session */
        if(session_params->abr_asset_type == AVCU_API_ABR_ASSET_TYPE_LIVE)
        {
            position_type = ABR_POSITION_START_POINT;
        }
        else
        {
            position_type = ABR_POSITION_REVIEW_BUFFER_START;
        }
        p_session->set_initial_position(session_params->initial_position,position_type);
        DIAG_LOG_MIL2(gAvcuSegmentId, ("CreateSession InitialPosition: %u type: %s",session_params->initial_position,abr_wrapper_get_abr_position_to_string(position_type)));

        /* Reset the initial positioning flag for each session */
        p_session->set_initial_positioning_flag(false);
        p_session->set_dash_dynamicAds_available_flag(false);
        p_session->set_playback_progress_callback(AVCU_RegisterPlaybackMetadataListener);

        p_session->stash_session_allocation(sessionMemory);
        *p_handle = p_session;
        status = AVCU_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_CreateDownloadSession(AVCU_ABR_WRAPPER_Handle * p_handle,
        uint32_t avcu_session,
        uint8_t * p_manifest_uri,
        AVCU_API_ABR_ASSET_TYPE abr_asset_type,
        uint8_t * p_cache_folder)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_CreateDownloadSession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DOWNLOAD_SESSION_PARAMETERS session_params;

    // Set up the download session parameters
    session_params.p_cache_folder = reinterpret_cast<char*>(p_cache_folder);
    session_params.dl_alignment = DL_ALIGNMENT;
    session_params.dl_video_size = DL_VIDEO_BUFFER_SIZE;
    session_params.dl_audio_size = DL_AUDIO_BUFFER_SIZE;
    session_params.dl_subs_size = DL_SUBS_BUFFER_SIZE;

    // Allocate aligned memory for circular buffers for download
    if(NULL == (session_params.dl_video_buffer = static_cast<uint8_t *>(AVCU_MEM_mallocAligned(session_params.dl_video_size,
                        session_params.dl_alignment))))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate aligned memory for video"));
    }
    else if (NULL == (session_params.dl_audio_buffer = static_cast<uint8_t *>(AVCU_MEM_mallocAligned(session_params.dl_audio_size,
                        session_params.dl_alignment))))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate aligned memory for audio"));
    }
    else if (NULL == (session_params.dl_subs_buffer = static_cast<uint8_t *>(AVCU_MEM_mallocAligned(session_params.dl_subs_size,
                        session_params.dl_alignment))))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate aligned memory for subs"));
    }
    else
    {
        char* sessionMemory = new char[sizeof(Session)];

        if (NULL != sessionMemory) {
            Session* p_session = new (sessionMemory) Session(avcu_session,
                    reinterpret_cast<char*>(p_manifest_uri),
                    abr_asset_type,
                    session_params);

            p_session->stash_session_allocation(sessionMemory);
            *p_handle = p_session;
            status = AVCU_API_STATUS_OK;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (NULL != session_params.dl_video_buffer)
        {
            AVCU_MEM_free(session_params.dl_video_buffer);
        }
        if (NULL != session_params.dl_audio_buffer)
        {
            AVCU_MEM_free(session_params.dl_audio_buffer);
        }
        if (NULL != session_params.dl_subs_buffer)
        {
            AVCU_MEM_free(session_params.dl_subs_buffer);
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}


void AVCU_ABR_WRAPPER_API_RegisterGetLastDisplayedPtsCallback(AVCU_ABR_WRAPPER_Handle                  handle,
                                                              AVCU_ABR_WRAPPER_API_GetLastDisplayedPts callback)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterGetLastDisplayedPtsCallback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_data_manager()->register_get_last_displayed_pts_cb(callback);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterNewPeriodSyncStreamSelectionCallback(AVCU_ABR_WRAPPER_Handle handle,
                                                              AVCU_ABR_WRAPPER_API_NewPeriodSyncStreamSelection callback)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterNewPeriodSyncStreamSelectionCallback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: NewPeriodSyncStreamSelection Callback Registered"));
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);
    static_cast<Session*>(handle)->get_stream_selector()->register_new_period_sync_stream_select_cb(callback);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterNewPeriodAsyncStreamSelectionCallback(AVCU_ABR_WRAPPER_Handle handle,
                                                              AVCU_ABR_WRAPPER_API_NewPeriodAsyncStreamSelection callback)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterNewPeriodAsyncStreamSelectionCallback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: NewPeriodAsyncStreamSelection Callback Registered"));
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);
    static_cast<Session*>(handle)->get_stream_selector()->register_new_period_async_stream_select_cb(callback);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}


void AVCU_ABR_WRAPPER_API_RegisterNewPeriodStreamUpdateCallback(AVCU_ABR_WRAPPER_Handle handle,
                                                              AVCU_ABR_WRAPPER_API_NewPeriodStreamUpdate callback)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterNewPeriodStreamUpdateCallback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: NewPeriodStreamUpdate Callback Registered"));
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);
    static_cast<Session*>(handle)->get_stream_selector()->register_new_period_stream_update_cb(callback);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterStatisticsListener(AVCU_ABR_WRAPPER_Handle handle, AVCU_ABR_WRAPPER_API_StatisticsListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterStatisticsListener");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_data_manager()->register_statistics_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterIndexErrorListenerEx(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_IndexErrorListenerEx listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterIndexErrorListenerEx");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);
    static_cast<Session*>(handle)->get_stream_selector()->register_index_error_listener_ex(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterIndexErrorListener(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_IndexErrorListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterIndexErrorListener");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_stream_selector()->register_index_error_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}


void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->register_content_retrieval_error_listener_ex(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterPlaybackProgressMetadataNotify(
                                                    AVCU_ABR_WRAPPER_Handle handle,
                                                    AVCU_ABR_WRAPPER_API_PlaybackProgresssMetadataListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterPlaybackProgressMetadataNotify");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->register_playback_progress_info_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->register_content_retrieval_error_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener(AVCU_ABR_WRAPPER_Handle handle, AVCU_ABR_WRAPPER_API_AssetInfoListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_data_manager()->register_asset_info_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterDiskFailureListener(AVCU_ABR_WRAPPER_Handle handle, AVCU_ABR_WRAPPER_API_DiskFailureListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterDiskFailureListener");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->register_disk_failure_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterEndOfFileListener(AVCU_ABR_WRAPPER_Handle handle, AVCU_ABR_WRAPPER_API_DownloadEofListener listener)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RegisterEndOfFileListener");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_data_manager()->register_download_eof_listener(listener);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AVCU_ABR_WRAPPER_API_RegisterDecryptHandler(AVCU_ABR_WRAPPER_Handle handle,
                                                 AVCU_ABR_WRAPPER_API_DecryptHandler decryptHandler)
{
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_pre_processor()->register_decrypt_handler(decryptHandler);
}

void AVCU_ABR_WRAPPER_API_RegisterLicenseHandler(
                                                AVCU_ABR_WRAPPER_Handle                            handle,
                                                AVCU_ABR_WRAPPER_API_LicenseHandler license_handler)
{
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    static_cast<Session*>(handle)->get_pre_processor()->register_license_handler(license_handler);
}


void AVCU_ABR_WRAPPER_API_RegisterKeyDownloadHandler(
                                                AVCU_ABR_WRAPPER_Handle                            handle,
                                                AVCU_ABR_WRAPPER_API_KeyDownloadHandler key_download_handler)
{
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);
    static_cast<Session*>(handle)->get_pre_processor()->register_key_download_handler(key_download_handler);
}


SYSTEM_STATUS AVCU_ABR_WRAPPER_API_DestroySession(AVCU_ABR_WRAPPER_Handle handle)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_DestroySession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    {
        Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);
        static_cast<Session*>(handle)->get_data_manager()->clear_samples_requests();
    }

    static_cast<Session*>(handle)->set_dash_dynamicAds_available_flag(false);
    static_cast<Session*>(handle)->set_initial_positioning_flag(false);

    // m_api_lock must be released before destroying the session as it is
    // destroyed as part of session destruction.
    char * sessionMemory = (static_cast<Session*>(handle))->get_session_allocation();
    uint8_t * assignedVideoBuffer = (static_cast<Session*>(handle))->get_assigned_buffer(ABR_STREAM_VIDEO);
    uint8_t * assignedAudioBuffer = (static_cast<Session*>(handle))->get_assigned_buffer(ABR_STREAM_AUDIO);
    uint8_t * assignedSubtitleBuffer = (static_cast<Session*>(handle))->get_assigned_buffer(ABR_STREAM_SUBTITLE);

    (static_cast<Session*>(handle))->~Session();

    delete[] sessionMemory;
    if (NULL != assignedVideoBuffer)
    {
        AVCU_MEM_free(assignedVideoBuffer);
    }
    if (NULL != assignedAudioBuffer)
    {
        AVCU_MEM_free(assignedAudioBuffer);
    }
    if (NULL != assignedSubtitleBuffer)
    {
        AVCU_MEM_free(assignedSubtitleBuffer);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}


SYSTEM_STATUS AVCU_ABR_WRAPPER_API_UpdateManifestUri(AVCU_ABR_WRAPPER_Handle handle, const char *p_manifest_uri)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_UpdateManifestUri");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    static_cast<Session*>(handle)->update_manifest_uri(p_manifest_uri);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_GetStreamInfo(AVCU_ABR_WRAPPER_Handle handle, AVCU_API_STREAM_INFO* p_stream_info)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_GetStreamInfo");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS status = static_cast<Session*>(handle)->get_stream_selector()->get_stream_info(p_stream_info);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_ReadStreamInfo(AVCU_ABR_WRAPPER_Handle handle, AVCU_API_STREAM_INFO* p_stream_info)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_ReadStreamInfo");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS status = static_cast<Session*>(handle)->get_stream_selector()->read_stream_info(p_stream_info);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_Stall(AVCU_ABR_WRAPPER_Handle handle, bool enables)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_Stall");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    if (enables)
    {
        static_cast<Session*>(handle)->get_playback_controller()->pause();
    }
    else
    {
        static_cast<Session*>(handle)->get_playback_controller()->resume();
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_TriggerStreamRefresh(AVCU_ABR_WRAPPER_Handle handle, const AVCU_API_SELECTED_STREAM *p_selected_streams)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_TriggerStreamRefresh");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);


    /* Avoid/Ignore trigger refresh stream if the Audio pid is set for invalidation
     * MS logic :
     * 1. During start of the playback, there is only one call to set all the valid pids
     * 2. On audio language change, MS first sets the pids : Video = Valid , Audio = -1, S= Valid
     *    and then sets the valid audio pid. This change is to avoid the unnecessary call to ABR
     *    and reset all the period related metadata
     */
    if(p_selected_streams->audioStreamId == AVCU_API_STREAM_ID_ILLEGAL)
    {
        static_cast<Session*>(handle)->get_stream_selector()->reset_multiperiod_metadata();
        static_cast<Session*>(handle)->get_data_manager()->reset_multiperiod_metadata();
    }
    if(p_selected_streams->audioStreamId != AVCU_API_STREAM_ID_ILLEGAL)
    {
        status = static_cast<Session*>(handle)->get_stream_selector()->trigger_stream_refresh(p_selected_streams);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_StoreNewPeriodSelectedStreams(AVCU_ABR_WRAPPER_Handle handle, const AVCU_API_SELECTED_STREAM *p_selected_streams)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_StoreNewPeriodSelectedStreams");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: video = %d audio = %d subtitle = %d",p_selected_streams->videoStreamId,p_selected_streams->audioStreamId,p_selected_streams->subtitleStreamId));
    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS status = static_cast<Session*>(handle)->get_stream_selector()->store_new_period_selected_streams(p_selected_streams);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AVCU_ABR_WRAPPER_API_SessionCb(AVCU_ABR_WRAPPER_Handle handle, AVCU_API_SESSION_EVENT event)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_SessionCb");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    if(event.eventType == AVCU_API_SESSION_EVENT_TYPE_CANCEL_SAMPLES_REQUEST)
    {
        static_cast<Session*>(handle)->get_data_manager()->handle_cancel_request_callback(event);
    }
    else
    {
        static_cast<Session*>(handle)->get_data_manager()->handle_data_callback(event);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_SerialiseSession(AVCU_ABR_WRAPPER_Handle handle,
                                                    char*                   p_buffer,
                                                    int*                    p_buffer_length)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_SerialiseSession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS                 avcu_status = AVCU_API_STATUS_FAILURE;
    ABR_SERIALISE_SESSION_RETURNS abr_status;

    abr_status = static_cast<Session*>(handle)->abr_serialise_session(p_buffer, p_buffer_length);
    if (abr_status == ABR_SERIALISE_SESSION_SUCCESS)
    {
        avcu_status = AVCU_API_STATUS_OK;
    }
    else if(abr_status == ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE)
    {
        avcu_status = AVCU_API_STATUS_NO_AVAIL_MEM;
    }
    else
    {
        avcu_status = AVCU_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, avcu_status);
    return avcu_status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_RestoreSession(AVCU_ABR_WRAPPER_Handle handle,
                                                  char * buffer,
                                                  int * bufferLength)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_RestoreSession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS                 avcu_status = AVCU_API_STATUS_FAILURE;
    ABR_SERIALISE_SESSION_RETURNS abr_status;

    abr_status = static_cast<Session*>(handle)->abr_restore_session(buffer, bufferLength);
    if (abr_status == ABR_SERIALISE_SESSION_SUCCESS)
    {
        avcu_status = AVCU_API_STATUS_OK;
    }
    else if(abr_status == ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE)
    {
        avcu_status = AVCU_API_STATUS_NO_AVAIL_MEM;
    }
    else
    {
        avcu_status = AVCU_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, avcu_status);
    return avcu_status;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_Seek(AVCU_ABR_WRAPPER_Handle handle,
                                        AVCU_API_TIME_STAMP position,
                                        AVCU_API_SEEK_DIRECTION direction)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_Seek");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_API_TIME_STAMP initial_position = 0;

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    // For DOWNLOAD sessions we will not allow a seek operation.
    if (Session::DOWNLOAD_SESSION == static_cast<Session*>(handle)->get_session_type())
    {
        status = AVCU_API_STATUS_FAILURE;
        DIAG_LOG_WARN(gAvcuSegmentId, ("Seek is not possible in a DOWNLOAD session type"));
    }
    else
    {
        if ( static_cast<Session*>(handle)->get_stream_selector()->is_streaming() )
        {
            /* For DASH_DAI resume usecase, Exact resume position will be calculated after receiving
            abr_asset_info only. So DAI resume usecase, we have to allow initial_seek.
            Rest all DASH_NONDAI, HLS we should not allow initial_seek request, because resume
            position will applied through AbrSetSourceUri. This additional initial_seek request
            unnecessarily Cancelling the segments in ABR. So presenting firstFrame will take time.*/

            static_cast<Session*>(handle)->get_initial_position(&initial_position);
           DIAG_LOG_MIL2(gAvcuSegmentId, ("Seeking to position %u initial pos %u get_dash_dynamicAds_available_flag %d",
                                position,initial_position,static_cast<Session*>(handle)->get_dash_dynamicAds_available_flag()));

            /* Allowing the MW to set the position if the initial position is not same as the new one in the case of VOD DAI */
            if((position != initial_position) && 
                static_cast<Session*>(handle)->get_dash_dynamicAds_available_flag() == true)
            {
                static_cast<Session*>(handle)->set_initial_positioning_flag(true);
            }

            DIAG_LOG_MIL2(gAvcuSegmentId, ("Seeking to position =%u get_initial_positioning_flag %d",position,static_cast<Session*>(handle)->get_initial_positioning_flag()));

            if(static_cast<Session*>(handle)->get_initial_positioning_flag() == false)
            {
                DIAG_LOG_MIL2(gAvcuSegmentId, ("Seeking to Position not needed - Position set as part of Create Session position=%u",position));
                static_cast<Session*>(handle)->set_initial_positioning_flag(true);
            }
            else
            {
                /* SEEK in DASH LINEAR has to be avoided, else below seek makes ABR to position stream away from LIVE point.
                * Cases where DASH LINEAR SEEK is avoided.
                * Initial positioning => avoided by above initial_positioning_flag() check
                * Stream change       => avoided by below asset_type() check
                * Speed change        => avoided by below asset_type() check
                */
                if(static_cast<Session*>(handle)->get_asset_type()==AVCU_API_ABR_ASSET_TYPE_LIVE)
                {
                    DIAG_LOG_ABR_WARN(gAvcuSegmentId, ("AbrSeek is prevented in DASH LINEAR "));
                }
                else
                {
                    static_cast<Session*>(handle)->get_data_manager()->handle_seek();

                    static_cast<Session*>(handle)->get_playback_controller()->seek(position, ABR_POSITION_REVIEW_BUFFER_START);
                    if(Session::SESSION_FORMAT_HLS != static_cast<Session*>(handle)->get_session_format())
                    {
                        /* NOTE:: This trigger stream refresh will be removed for DASH playback also after thorough testing in future.
                        As of now under it is removed only for HLS. */
                        static_cast<Session*>(handle)->get_stream_selector()->handle_seek();
                    }
                }
            }
        }
        else
        {
            /* SEEK in DASH LINEAR has to be avoided, else below seek makes ABR to position stream away from LIVE point.
            * Cases where DASH LINEAR SEEK is avoided.
            * Initial positioning => avoided by below asset_type() check
            */
            if(static_cast<Session*>(handle)->get_asset_type()==AVCU_API_ABR_ASSET_TYPE_LIVE)
            {
               DIAG_LOG_ABR_WARN(gAvcuSegmentId, ("AbrSeek is prevented in DASH LINEAR "));
            }
            else
            {
               static_cast<Session*>(handle)->get_stream_selector()->set_initial_seek_position(position, ABR_POSITION_REVIEW_BUFFER_START);
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

uint32_t AVCU_ABR_WRAPPER_API_GetDuration(AVCU_ABR_WRAPPER_Handle handle)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_GetDuration");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    uint32_t duration = static_cast<Session*>(handle)->get_data_manager()->get_asset_duration_ms();

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, duration);
    return duration;
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_SetSpeed(AVCU_ABR_WRAPPER_Handle handle,
                                            AVCU_API_SPEED speed)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_SetSpeed");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    // For DOWNLOAD sessions we will only allow a speed of AVCU_API_SPEED_PLAY to be set.
    if ((Session::DOWNLOAD_SESSION == static_cast<Session*>(handle)->get_session_type()) &&
            (speed != AVCU_API_SPEED_PLAY))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Setting speed to %d is not possible in a DOWNLOAD session type", speed));
    }
    else
    {
        if (speed != static_cast<Session*>(handle)->get_playback_controller()->get_speed())
        {
            /* Stop/start Playback only once the playback is already started, otherwise
             * only set the speed with ABR
             */
            if(static_cast<Session*>(handle)->get_playback_controller()->is_started())
            {
                if (speed == AVCU_API_SPEED_PAUSE)
                {
                    static_cast<Session*>(handle)->get_playback_controller()->pause();
                    status = AVCU_API_STATUS_OK;
                }
                else if (speed == AVCU_API_SPEED_PLAY)
                {
                    // Request for normal speed - exiting trick mode?
                    static_cast<Session*>(handle)->get_playback_controller()->pause();
                    // The following call will block on the m_action_completed semaphore
                    // until the ABR library calls the _handleStreamingReady callback.
                    static_cast<Session*>(handle)->get_playback_controller()->resume();
                    static_cast<Session*>(handle)->get_playback_controller()->start();
                    status = AVCU_API_STATUS_OK;
                }
                else
                {
                    static_cast<Session*>(handle)->get_playback_controller()->stop();
                    // The following call will block on the m_action_completed semaphore
                    // until the ABR library calls the _handleStreamingReady callback.
#ifdef EIGHTX_AS_TWELVEX
                   if(speed == 8000){
                        speed = 12000;
                    }
                    else if (speed == -8000){
                        speed = -12000;
                    }
#endif
                    status = static_cast<Session*>(handle)->get_playback_controller()->set_speed(speed);
                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        static_cast<Session*>(handle)->get_playback_controller()->start();
                    }
                }
            }
            else
            {
                // The following call will wait for a STREAMING_READY callback from ABR.  Will this
                // occur if we're not streaming yet?
#ifdef EIGHTX_AS_TWELVEX
                   if(speed == 8000){
                        speed = 12000;
                    }
                    else if (speed == -8000){
                        speed = -12000;
                    }
#endif
                status = static_cast<Session*>(handle)->get_playback_controller()->set_speed(speed);
            }
            // Update the data manager so it knows to restart PTS interpolation following the
            // speed change.
            static_cast<Session*>(handle)->get_data_manager()->update_speed(speed);
        }
        else
        {
            status = AVCU_API_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AVCU_ABR_WRAPPER_API_GetPosition(AVCU_ABR_WRAPPER_Handle handle,
                                                            AVCU_API_POSITION_TYPE position_type,
                                                            int *position)
{
    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_GetPosition");
    ABR_POSITION_TYPE position_mode;
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    switch(position_type)
    {
        case AVCU_API_POSITION_START_POINT:
        {
            position_mode = ABR_POSITION_START_POINT;
        }
        break;

        case AVCU_API_POSITION_END_POINT:
        {
            position_mode = ABR_POSITION_END_POINT;
        }
        break;

        case AVCU_API_POSITION_RELATIVE:
        {
            position_mode = ABR_POSITION_RELATIVE;
        }
        break;
        case AVCU_API_POSITION_REVIEW_BUFFER_START:
        {
            position_mode = ABR_POSITION_REVIEW_BUFFER_START;
        }
        break;
        case AVCU_API_POSITION_RESTART:
        {
            position_mode = ABR_POSITION_RESTART;
        }
        break;

        default:
        break;
    }

    if ( static_cast<Session*>(handle)->get_data_manager()->get_asset_type()== ABR_ASSET_TYPE_LIVE
            && AVCU_API_POSITION_START_POINT == position_type){
        *position = static_cast<Session*>(handle)->get_playback_controller()->get_current_position(ABR_POSITION_EPOCH);
    } else {
        *position = static_cast<Session*>(handle)->get_playback_controller()->get_current_position(position_mode);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_GetPlayStatusInfo(AVCU_ABR_WRAPPER_Handle handle,AVCU_API_PLAY_STATUS_INFO *play_status_info)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_GetPlayStatusInfo");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    HTTP_MANAGER_STREAM_METADATA video_stream_metadata = {0}, audio_stream_metadata = {0}, subt_stream_metadata = {0};
    uint32_t total_segments = 0, video_segment_response_time = 0, total_segment_response_time = 0;

    Utils::Lock::ScopedLock lock(static_cast<Session*>(handle)->m_api_lock);

    video_stream_metadata = static_cast<Session*>(handle)->get_http_manager(ABR_STREAM_VIDEO)->get_stream_metadata();
    audio_stream_metadata = static_cast<Session*>(handle)->get_http_manager(ABR_STREAM_AUDIO)->get_stream_metadata();
    subt_stream_metadata = static_cast<Session*>(handle)->get_http_manager(ABR_STREAM_SUBTITLE)->get_stream_metadata();

    total_segments = video_stream_metadata.total_segments + audio_stream_metadata.total_segments + subt_stream_metadata.total_segments;
    video_segment_response_time = video_stream_metadata.segment_response_time;
    total_segment_response_time = video_stream_metadata.segment_response_time + audio_stream_metadata.segment_response_time + subt_stream_metadata.segment_response_time;

    play_status_info->total_segment_size = video_stream_metadata.total_segment_size + audio_stream_metadata.total_segment_size + subt_stream_metadata.total_segment_size;
    play_status_info->average_segment_size = (double)((double)(play_status_info->total_segment_size)/(total_segments * 1.0f));
    play_status_info->average_segment_time = (double)((double)(total_segment_response_time)/((double)total_segments * 1.0f));
    play_status_info->average_segment_response_time = (double)((double)(video_segment_response_time)/((double)video_stream_metadata.total_segments * 1.0f));
    play_status_info->total_segment_response_time = total_segment_response_time;
    play_status_info->playback_bandwidth = static_cast<Session*>(handle)->get_data_manager()->get_observed_bitrate();
    play_status_info->is_drm_content = ((g_avcu_diagnostics.drm_type == AVCU_API_DRM_TYPE_NONE) ? false : true);

    static_cast<Session*>(handle)->get_http_manager(ABR_STREAM_VIDEO)->reset_stream_metadata();
    static_cast<Session*>(handle)->get_http_manager(ABR_STREAM_AUDIO)->reset_stream_metadata();
    static_cast<Session*>(handle)->get_http_manager(ABR_STREAM_SUBTITLE)->reset_stream_metadata();


    DIAG_LOG_FN_EXIT(gAvcuSegmentId,status);
    return status;
}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_GetIframeDetails(AVCU_ABR_WRAPPER_Handle handle, AVCU_API_TNL_IFRAME_DETAILS_REQUEST *iframe_details_request)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ABR_WRAPPER_API_GetIframeDetails");

    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = static_cast<Session*>(handle)->get_playback_controller()->get_iframe_details(iframe_details_request);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId,status);

    return status;
}
#endif//end of ENABLE_THUMBNAIL_SCRUBBING

}
