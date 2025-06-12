
extern "C"
{
#include "diag_log.h"
#include "abrdiagnostics.h"
}
#include "abr_wrapper_dm.hpp"
#include "system_stream_types.h"
#include "avcu_api.h"
#include "avcu_common.h"
#include "stdlib.h"

using namespace AbrWrapper;
extern "C"{
extern AVCU_ABR_DIAGNOSTICS  g_avcu_diagnostics;
}

/*
 * Why its 800 ms, Minimum segment durion can be atleast 1secs.
 * Issue : We faced an audio loss issue in 4K VOD, Its dueto SPT of Video is lesser(100msec) than Audio. Because of this only
 * video delivered from AVCU for the entire segment. When start delivering audio, already its equivalent video frame was presented.
 * This resulted in 1-2 secs of audio loss for each audio segment.
 * To resolve this issue we are adding this offset now.
 * More details refer this Jira: IPDTH-44849
 *
 * Update: Jun-2024, For IPDTH-55160
 * The additional margin resulted in an inappropriate prioritization on a VOD DAI asset.
 * The impact of the original issue (IPDTH-44849) is reduced due to SPT interpolation in this change so using
 * 0 instead of 800. Retaining these comments easy access to history.
 */
#define SPT_OFFSET_TO_DELIVER_AUDIO_SUBS_BEFORE_VIDEO 0

#define PTS_DISCONTINUITY_DISTANCE 900000 /* 10 seconds */
#define PTS_MODULO      (1LL << 33)
#define PTS_HALF_MODULO (PTS_MODULO >> 1)

/* We will receive end_of_chunk for audio and video only.ABR_STREAM_AUDIO = 0 & ABR_STREAM_VIDEO = 1
 Each bit represents one Stream_type. If both the bits are set, we can consider audio and video Last packets are received.*/
#define AUDIO_VIDEO_LAST_PACKET_RECEIVED 0x3

static int64_t ptsDistance(ABR_PTS_90_KHZ from, ABR_PTS_90_KHZ to);

/*
 *         from    0    to                             to     0   from
 *            \ _,.:.._/                                 \ _,.:.._/
 *            ,'.---->/`.                                ,'.<----/`.
 *          .'   \   /   `.                            .'   \   /   `.
 *  PTSmax  |     `./     |(PTSmax)*1/4        PTSmax  |     `./     |(PTSmax)*1/4
 *  * (3/4) |  Positive   |                    * (3/4) |   Negative  |
 *          \  distance   /                            \   distance  /
 *           `.         ,'                              `.         ,'
 *             `--.:.--'                                  `--.:.--'
 *            (half modulo)                              (half modulo)
 */
static int64_t ptsDistance(ABR_PTS_90_KHZ from, ABR_PTS_90_KHZ to) {
    DIAG_DECLARE_FUNCTION("ptsDistance");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if ((from >= PTS_MODULO) || (to >= PTS_MODULO)) {
        DIAG_LOG_MIL(gAvcuSegmentId, ("PTS > (33bits), bets are off, returning non-modulo distance from = %u, to = %u", from, to));
        return (static_cast<int64_t>(to) - static_cast<int64_t>(from));
    }

    int64_t modDistance = 0;
    if (from <= to) {
        modDistance = (static_cast<int64_t>(to) - static_cast<int64_t>(from));
    } else {
        modDistance = (static_cast<int64_t>(to) + PTS_MODULO) - static_cast<int64_t>(from);
    }

    if (modDistance > PTS_HALF_MODULO) {
        modDistance = -1 * (PTS_MODULO - modDistance);
    }

    return modDistance;
}

DataManager::DataManager(uint32_t            avcu_session,
                                     StreamMapper       *p_stream_mapper,
                                     PlaybackController *p_playback_controller,
                                     uint32_t            cm_region_size,
                                     uint8_t            *p_cm_region,
                                     HttpMapper         *p_http_mapper,
                                     WorkerController   *p_worker_controller)
    :
        m_avcu_session(avcu_session),
        m_avcu_requested_id(0),
        m_avcu_requested_samples(0),
        m_avcu_sample_segment_offset(0),
        m_avcu_sample_segment_length(0),
        m_avcu_metadata_segment_offset(0),
        m_avcu_metadata_entry_length(0),
        m_stream_mapper(p_stream_mapper),
        m_playback_controller(p_playback_controller),
        m_http_mapper(p_http_mapper),
        m_cm_region_size(cm_region_size),
        m_cm_region(p_cm_region),
        m_samples_delivery_start_time(0),
        m_time_diff_ms(0),
        m_first_delivered_pts(0),
        m_last_delivered_pts(ABR_PTS_90_KHZ_UNDEFINED),
        m_last_displayed_pts(0),
        m_cache_last_displayed_pts(0),
        m_skipped_streams(0),
        m_token(0),
        m_eof(false),
        m_playback_ready(false),
        m_iframe_ready(false),
        m_delivery_ready(false),
        m_start_chunk_received(0),
        m_decoderChunkBitrate(0),
        m_observedBitrate(0),
        m_stats_listener(NULL),
        m_get_last_displayed_pts_cb(NULL),
        m_worker_controller(p_worker_controller),
        m_prev_audio_chunk_completed(0),
        m_prev_video_chunk_completed(0),
        m_asset_info_listener(NULL),
        m_download_eof_listener(NULL)
{
    DIAG_DECLARE_FUNCTION("DataManager");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    memset(&m_asset_info, 0, sizeof(ABR_ASSET_INFO));
    m_last_period_id_length = 0;
    m_period_changed = false;

    for (int i=0; i< ABR_STREAM_TYPE_MAX; i++) {
        m_period_length[i]           = 0;
        m_last_chunk_of_period[i]    = false;
        m_segmentPresentationTime[i] = INVALID_PRESENTATION_TIME;
        m_segmentFirstPTS[i]         = 0;
        m_segmentStartTime[i]        = static_cast<uint64_t>(-1);
        m_stream_bitrate[i]          = 0;
        m_stream_width[i]            = 0;
        m_stream_height[i]           = 0;
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("m_cm_region_size: %u", m_cm_region_size));

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

DataManager::~DataManager()
{
    DIAG_DECLARE_FUNCTION("~DataManager");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);


    porting::vector<AdPeriods>::const_iterator it;
    for(it = m_adPeriods.begin();it<m_adPeriods.end();++it){
        if (it->m_period_id != NULL){
            delete[] it->m_period_id;
        }
    }
    m_adPeriods.clear();

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::DataManager::register_statistics_listener(AVCU_ABR_WRAPPER_API_StatisticsListener listener)
{
    m_stats_listener = listener;
}

void AbrWrapper::DataManager::register_get_last_displayed_pts_cb(AVCU_ABR_WRAPPER_API_GetLastDisplayedPts callback)
{
    m_get_last_displayed_pts_cb = callback;
}

void AbrWrapper::DataManager::handle_streaming_ready()
{
    DIAG_DECLARE_FUNCTION("handle_streaming_ready");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

    if (!m_playback_ready)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("m_playback_ready: %d", m_playback_ready));

        if(!SYSTEM_STATUS_IS_OK(m_worker_controller->handle_streaming_ready(this)))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("handle_streaming_ready failed"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::DataManager::handle_playback_ready()
{
    enum ABR_SEEK_BOUNDARY_CLIPPING clipping;

    DIAG_DECLARE_FUNCTION("handle_playback_ready");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);
    (void) m_playback_controller->get_last_seek_position(&clipping);

    m_playback_ready = true;
    m_playback_controller->start();

    DIAG_LOG_INFO(gAvcuSegmentId, ("m_playback_ready: %d", m_playback_ready));

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::handle_end_of_chunk()
{
    DIAG_DECLARE_FUNCTION("handle_end_of_chunk");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

    // If we're x1 playback and we've not seen an end of chunk yet, we
    // will set an flag to indicate this status and post a conditional
    // to wake up any thread waiting on that flag.
    if ((!m_delivery_ready) && (!m_playback_controller->is_trick_mode_active()))
    {
        if(!SYSTEM_STATUS_IS_OK(m_worker_controller->handle_end_of_chunk(this)))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("handle_streaming_ready failed"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::handle_delivery_ready()
{
    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

    m_delivery_ready = true;
}

void DataManager::start_of_chunk(const ABR_CHUNK_INFO* const chunk_info)
{
    DIAG_DECLARE_FUNCTION("start_of_chunk");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    char abr_streams[ABR_STREAM_TYPE_MAX][10] = {"audio", "video", "subtitle"};

    if (chunk_info == NULL)
    {
        /* Comments from ABR team:

           startOfChunk is called with NULL argument when the chunk is considered
           "missing".  A "missing" chunk is one that failed to download for some
           reason, and is important when ABR is pacing delivery because an underflow
           is likely and synchronisation between ABR and the MW was needed to recover.
           With the unpaced delivery to AVCU it is less important, but still indicates
           a gap is about to appear. */
        // In DASH DOWNLOAD sessions we expect to receive MISSING chunks because the ABR
        // library will be throwing away data rather than delivering it, so there's no
        // need to log a warning in this case.
        if (m_http_mapper->get_http_manager(ABR_STREAM_VIDEO)->get_job_type() != HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD)
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("chunk_info == NULL"));
        }
        m_token = 0;
    }
    else
    {
        m_token = chunk_info->_token;

        /* For HLS-TS, the pmt information will be valid
         * The PMT data is parsed for the stream information for the first chunk received from ABR
         * and the stream details are populated in m_stream_mapper
         */
        DIAG_LOG_INFO(gAvcuSegmentId, ("chunk_info->_token: %d chunk_info->_pmtLength %d chunk_info->_pmtLength %d m_start_chunk_received %d",chunk_info->_token, chunk_info->_pmt,chunk_info->_pmtLength,m_start_chunk_received));
        if((chunk_info->_pmt != NULL) && (!m_start_chunk_received))
        {
            /* if content type is HLS-TS then store that info to "AVCU_ABR_DIAGNOSTICS" structure. */
            if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_HLS)
            {
                AVCU_LockDiagnosticsMutex();
                g_avcu_diagnostics.hls_type = AVCU_API_HLS_TYPE_TS;
                AVCU_UnlockDiagnosticsMutex();

                /* In case of HLS-TS, set the flag to allow the PES data to be be copied to heap
                 * from the circular buffer as soon as the data is delivered by ABR via handle_pes
                 * This is to initiate faster delivery of data to MS
                 */
                 m_delivery_ready = true;
            }

            m_start_chunk_received = true;

            AVCU_PMT_DATA pmt_data = {0};
            Utils::parse_pmt(chunk_info->_pmt, static_cast<uint32_t>(chunk_info->_pmtLength), &pmt_data);

            m_stream_mapper->populate_stream_info_from_pmt(pmt_data);
        }
        else if((g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_HLS) && (g_avcu_diagnostics.hls_type == AVCU_API_HLS_TYPE_NONE))
        {
            AVCU_LockDiagnosticsMutex();
            g_avcu_diagnostics.hls_type = AVCU_API_HLS_TYPE_FMP4;
            AVCU_UnlockDiagnosticsMutex();
        }
        else
        {
            if((g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_DASH) && (!m_start_chunk_received))
            {
                /* Store period ID in m_stream_selector via m_stream_mapper from here only for first time.
                   From next time onwards whenever period change will be happened, period ID will
                   be stored from "copy_samples_to_cm_device()" function.
                 */
                m_stream_mapper->store_period_id(chunk_info->periodId,chunk_info->periodIdLength);
                m_start_chunk_received = true;
            }
        }

        if(chunk_info->_streamType>=ABR_STREAM_AUDIO && chunk_info->_streamType<ABR_STREAM_TYPE_MAX)
        {
            /* Update bitrate, width and height */
            m_stream_bitrate[chunk_info->_streamType] = (uint64_t) chunk_info->_bitrate;
            m_stream_width[chunk_info->_streamType] = (uint32_t) chunk_info->_horizontalRes;
            m_stream_height[chunk_info->_streamType] = (uint32_t) chunk_info->_verticalRes;
            m_segmentFirstPTS[chunk_info->_streamType] = chunk_info->_firstPTS;

            AVCU_LockDiagnosticsMutex();

            /* Update segment start time */
            g_avcu_diagnostics.segment_start_time[chunk_info->_streamType] = \
                m_segmentStartTime[chunk_info->_streamType] = chunk_info->_segmentStartTime;

            /* Update segment presentation time */
            g_avcu_diagnostics.segment_presentation_time[chunk_info->_streamType] = \
                m_segmentPresentationTime[chunk_info->_streamType] = chunk_info->_segmentPresentationTime;

            /* Update segment index */
            g_avcu_diagnostics.segment_index[chunk_info->_streamType] = \
                static_cast<uint32_t>(chunk_info->_segmentIndex);

            /* Update segment first PTS */
            g_avcu_diagnostics.segment_first_position[chunk_info->_streamType] = \
                static_cast<uint32_t>(chunk_info->_firstPTS/90ULL);

            if(chunk_info->_streamType == ABR_STREAM_VIDEO ){
                g_avcu_diagnostics.video_resolution.horizontal_res = (uint32_t) chunk_info->_horizontalRes;
                g_avcu_diagnostics.video_resolution.vertical_res = (uint32_t) chunk_info->_verticalRes;
                DIAG_LOG_MIL2(gAvcuSegmentId,("h_res = %u v_res = %u", g_avcu_diagnostics.video_resolution.horizontal_res ,
                                              g_avcu_diagnostics.video_resolution.vertical_res));
            }
            AVCU_UnlockDiagnosticsMutex();

            if(m_last_period_id_length!=0)
            {
                /* To detect the period changed or not.
                 * By comparing last received chunk's period_id and newly arrieved chunk's period_id.
                 */
                if( (m_last_period_id_length != chunk_info->periodIdLength)|| (0!=memcmp(m_last_period_id,chunk_info->periodId,chunk_info->periodIdLength)))
                {
                    m_period_changed = true;
                }
                else
                {
                    m_period_changed = false;
                }
            }

#if defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF)
            /*START debugging purpose */
            bool period_change_status_per_stream_type = false;
            if(m_period_length[chunk_info->_streamType]!=0)
            {
                if( (m_period_length[chunk_info->_streamType] != chunk_info->periodIdLength)|| (0!=memcmp(m_period_id[chunk_info->_streamType],chunk_info->periodId,chunk_info->periodIdLength)))
                {
                    /* Changed */
                    DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: stream_type=%d presentation_time=%llu segment_time=%llu period_length=%u peirod_id=%.*s (changed, prev='%.*s')\n",
                                                   chunk_info->_streamType, chunk_info->_segmentPresentationTime, chunk_info->_segmentStartTime, chunk_info->periodIdLength, 
                                                   (int)(chunk_info->periodIdLength), chunk_info->periodId,
                                                   m_period_length[chunk_info->_streamType], m_period_id[chunk_info->_streamType]));
                    period_change_status_per_stream_type= true;
                }
                else
                {
                    period_change_status_per_stream_type = false;
                }
            }
            else
            {
                DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: stream_type=%d presentation_time=%llu segment_time=%llu period_length=%u peirod_id=%.*s\n",
                                               chunk_info->_streamType, chunk_info->_segmentPresentationTime, chunk_info->_segmentStartTime, chunk_info->periodIdLength, 
                                               (int)(chunk_info->periodIdLength), chunk_info->periodId));
            }
            /*END debugging purpose */
#endif

            DIAG_LOG_MIL2(gAvcuSegmentId, ("streamtype=%s token: %d pcpst=%u ispc=%u pts=%lld pos=%lld spt=%llu sDu=%lu sStim=%llu length[n=%u l=%u] nPeriodID[%.*s] periodlen[v:%u a:%u s:%u] is_tmode=%u"
            ,(chunk_info->_streamType>=ABR_STREAM_AUDIO&&chunk_info->_streamType<=ABR_STREAM_SUBTITLE)?abr_streams[chunk_info->_streamType]:"invalid_streamtype",chunk_info->_token,period_change_status_per_stream_type,m_period_changed
            ,chunk_info->_firstPTS,chunk_info->_firstPTS/90ULL
            ,chunk_info->_segmentPresentationTime,chunk_info->_segmentDuration
            ,chunk_info->_segmentStartTime,chunk_info->periodIdLength,m_last_period_id_length,chunk_info->periodIdLength,chunk_info->periodId
            ,m_period_length[ABR_STREAM_VIDEO],m_period_length[ABR_STREAM_AUDIO],m_period_length[ABR_STREAM_SUBTITLE]
            ,m_playback_controller->is_trick_mode_active()));

            DIAG_LOG_MIL2(gAvcuSegmentId,("segmentIndex=%llu",chunk_info->_segmentIndex));

            if(chunk_info->periodIdLength > 0)
            {
                memset(m_last_period_id, 0, AVCU_DASH_PERIOD_ID_SIZE);
                memcpy(m_last_period_id,chunk_info->periodId,chunk_info->periodIdLength);
                m_last_period_id_length = chunk_info->periodIdLength;
            }
            memset(m_period_id[chunk_info->_streamType], 0, AVCU_DASH_PERIOD_ID_SIZE);
            memcpy(m_period_id[chunk_info->_streamType],chunk_info->periodId,chunk_info->periodIdLength);
            m_period_length[chunk_info->_streamType] = chunk_info->periodIdLength;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::render_data(const enum ABR_RENDER_TYPE renderType)
{
    DIAG_DECLARE_FUNCTION("render_data");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (renderType == ABR_RENDER_TYPE_STEP)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("renderType: %d", renderType));

        Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

        // If there is already a 'ready' I-frame in the video list, remove it
        // and discard it.

        if (!m_pes_lists[ABR_STREAM_VIDEO].empty())
        {
            porting::list<PesData>::iterator first_pes_data = m_pes_lists[ABR_STREAM_VIDEO].begin();

            if (first_pes_data->m_iframe_ready)
            {
                // Need to free all the PesPortions in the PesData
                for (porting::vector<PesPortion>::const_iterator portion_iterator = first_pes_data->m_data.begin(); portion_iterator != first_pes_data->m_data.end() ; ++portion_iterator)
                {
                    del_reference(first_pes_data->m_streamType, portion_iterator->m_data, portion_iterator->m_size);
                }

                m_pes_lists[ABR_STREAM_VIDEO].pop_front();

            }
        }

        // This callback should only be called by the ABR library if there is
        // at least one PesData object on the video list, so the below check
        // *should* be unnecessary.  As we have no control over when the ABR
        // library actually calls render_data though, it seems prudent to keep
        // this check here.
        if (m_pes_lists[ABR_STREAM_VIDEO].empty())
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("m_pes_lists[ABR_STREAM_VIDEO] is empty"));
        }
        else
        {
            m_pes_lists[ABR_STREAM_VIDEO].begin()->m_iframe_ready = true;
            if(!SYSTEM_STATUS_IS_OK(m_worker_controller->handle_render_data(this)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("handle_render_data failed"));
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Unexpected renderType: %d", renderType));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void AbrWrapper::DataManager::handle_iframe_ready()
{
    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);
    m_iframe_ready = true;
}

void DataManager::handle_iframe_notready()
{
    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);
    m_iframe_ready = false;
}

bool DataManager::is_abr_pes_empty(const ABR_PES* const pes)
{
    bool is_empty = true;
    uint32_t i;

    for (i = 0u; i < pes->_dataCount; i++)
    {
        if (pes->_data[i]._dataLength > 0)
        {
            is_empty = false;
            break;
        }
    }
    return is_empty;
}

HttpManager* DataManager::find_http_manager(uint32_t stream_id)
{
    ABR_STREAM_TYPE stream_type;
    // Type of the stream
    (void)m_stream_mapper->find_stream_type(stream_id, &stream_type);
    return m_http_mapper->get_http_manager(stream_type);
}

void DataManager::add_reference(const ABR_PES* const pes)
{
    uint32_t stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    stream_id = get_ABR_to_MW_StreamId(pes->_id);
    HttpManager* p_http_manager = find_http_manager(stream_id);

    for (unsigned long i = 0 ; i < pes->_dataCount ; ++i) {
        p_http_manager->add_reference(pes->_data[i]._data, pes->_data[i]._dataLength);
    }
}

void DataManager::add_reference(const ABR_PES* const pes,ABR_STREAM_TYPE stream_type)
{
    HttpManager* p_http_manager = m_http_mapper->get_http_manager(stream_type);
    for (unsigned long i = 0 ; i < pes->_dataCount ; ++i) {
        p_http_manager->add_reference(pes->_data[i]._data, pes->_data[i]._dataLength);
    }
}

void DataManager::del_reference(uint32_t stream_id, const unsigned char * data, size_t range)
{
    HttpManager* p_http_manager = find_http_manager(stream_id);
    p_http_manager->del_reference(data, range);
}

void DataManager::del_reference(ABR_STREAM_TYPE stream_type, const unsigned char * data, size_t range)
{
    HttpManager* p_http_manager = m_http_mapper->get_http_manager(stream_type);
    p_http_manager->del_reference(data, range);
}

bool DataManager::is_within_buffer_scope(uint32_t stream_id, const uint8_t* const addr)
{
    HttpManager* p_http_manager = find_http_manager(stream_id);
    return p_http_manager->is_within_buffer_scope(addr);
}

bool DataManager::is_within_buffer_scope(ABR_STREAM_TYPE stream_type, const uint8_t* const addr){
    HttpManager* p_http_manager = m_http_mapper->get_http_manager(stream_type);
    return p_http_manager->is_within_buffer_scope(addr);
}

#if (DIAG_DEBUG_LEVEL >= 3) || defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF) // MIL
#define LEADING_PES_LIST(a,b,c,d,e,f) leading_pes_list(a,b,c,d,e,f)
#define ON_MIL2(x) x
#else
#define LEADING_PES_LIST(a,b,c,d,e,f) leading_pes_list(a,b,c,d)
#define ON_MIL2(x)
#endif

/**
 * This picks a pes list from two provided by using PTS and SPT as needed. This is used
 * by get_pes_list_by_pts().
 */
porting::list<DataManager::PesData> *DataManager::leading_pes_list(porting::list<PesData> *lhs,
                                                                   porting::list<PesData> *rhs,
                                                                   int64_t lhs_margin,
                                                                   int64_t rhs_margin
#if (DIAG_DEBUG_LEVEL >= 3) || defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF) // MIL
                                                                   ,
                                                                   const porting::string& lhs_id,
                                                                   const porting::string& rhs_id
#endif
                                                                   )
{
    porting::list<DataManager::PesData> *leading_list = rhs;
    ABR_PTS_90_KHZ ptsLhs = lhs->front().m_pts;
    ABR_PTS_90_KHZ ptsRhs = rhs->front().m_pts;
    int64_t sptLhs = static_cast<int64_t>(lhs->front().m_presentationTime);
    int64_t sptRhs = static_cast<int64_t>(rhs->front().m_presentationTime);
    /* Distances are positive when rhs has a 'later' position */
    int64_t pts_distance = ptsDistance(ptsLhs, ptsRhs);
    int64_t spt_distance = (sptRhs + rhs_margin) - sptLhs; /* lhs_margin unused */
    bool usePts = false;

    ON_MIL2(std::ostringstream os);
    ON_MIL2(os << "leading_pes_list: (PTS=" << ptsLhs << ", SPT=" << sptLhs << ") " << lhs_id
            << " <=> " << rhs_id << " (PTS=" << ptsRhs << ", SPT=" << sptRhs
            << "), pts_distance=" << pts_distance << ", spt_distance=" << spt_distance);

    usePts = ((sptLhs == INVALID_PRESENTATION_TIME) || (sptRhs == INVALID_PRESENTATION_TIME)) /* SPT not available. */
        /* SPT Unreliable and PTS reliable.
         * See:
         * - IPDTH-51907 (spt ordered differently and separated by 1ms) 
         * - IPDTH-54769 (false positive for pts rollover) */
        || ((llabs(spt_distance) <= 1)
            && (labs(pts_distance) <= PTS_DISCONTINUITY_DISTANCE)
            && (pts_distance != 0));

    ON_MIL2(os << ", Using " << (usePts ? "pts" : "spt"));
    if (usePts) {
        if (pts_distance > 0) {
            leading_list = lhs;
            ON_MIL2(os << ", schedule " << lhs_id);
        } else {
            ON_MIL2(os << ", retain schedule " << rhs_id);
        }
    } else {
        if (spt_distance > 0) {
            leading_list = lhs;
            ON_MIL2(os << ", schedule " << lhs_id);
        } else {
            ON_MIL2(os << ", retain schedule " << rhs_id);
        }
    }

    DIAG_LOG_MIL2(gAvcuSegmentId, (os.str().c_str()));
    return leading_list;
}

/**
 * @brief Gets a pointer to the PES list whose first element has the lowest PTS value.
 *
 * This methods compares the elements at the front of each of the audio, video and
 * subtitle PES lists.  A pointer to the list whose front element has the lowest PTS
 * is assigned to pes_list.
 *
 * @return AVCU_API_STATUS_FAILURE if an invalid argument is passed to this method or
 *         if all PES lists are empty.
 *         AVCU_API_STATUS_OK otherwise.
 */
SYSTEM_STATUS DataManager::get_pes_list_by_pts(porting::list<PesData>** pes_list)
{
    DIAG_DECLARE_FUNCTION("get_pes_list_by_pts");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    if (pes_list != NULL)
    {
        *pes_list = NULL;

        /* Start with video list */
        if (!m_pes_lists[ABR_STREAM_VIDEO].empty())
        {
            *pes_list = &m_pes_lists[ABR_STREAM_VIDEO];

            /* Reset the video chunk completed flag if this is the start of the Video chunk */
            if((m_prev_video_chunk_completed ) && (m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags & ABR_STREAM_INFO_AT_START_OF_CHUNK))
            {
                m_prev_video_chunk_completed = 0;
            }
            DIAG_LOG_MIL2(gAvcuSegmentId, ("ABR_STREAM_VIDEO pes->_pts: %llu stream_flag 0x%X presentation_time: %llu m_prev_video_chunk_completed %d",
                                           m_pes_lists[ABR_STREAM_VIDEO].front().m_pts,
                                           m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags,
                                           m_pes_lists[ABR_STREAM_VIDEO].front().m_presentationTime,
                                           m_prev_video_chunk_completed));
        }

        /* Check if audio has to be prioritized */
        if (!m_pes_lists[ABR_STREAM_AUDIO].empty())
        {
            DIAG_LOG_MIL2(gAvcuSegmentId, ("ABR_STREAM_AUDIO pes->_pts: %llu stream_flag 0x%X presentation_time: %llu m_prev_audio_chunk_completed %d",
                                            m_pes_lists[ABR_STREAM_AUDIO].front().m_pts,
                                            m_pes_lists[ABR_STREAM_AUDIO].front().m_stream_flags,
                                            m_pes_lists[ABR_STREAM_AUDIO].front().m_presentationTime,
                                            m_prev_audio_chunk_completed));
            if (*pes_list == NULL )
            {
                *pes_list = &m_pes_lists[ABR_STREAM_AUDIO];
                /* Set the audio chunk completed flag if this is the last audio chunk delivered */
                if(m_pes_lists[ABR_STREAM_AUDIO].front().m_stream_flags & ABR_STREAM_INFO_AT_END_OF_CHUNK)
                {
                    m_prev_audio_chunk_completed = 1;
                }
                DIAG_LOG_MIL2(gAvcuSegmentId, ("ABR_STREAM_AUDIO No Video available Allow Audio"));
            }
            else
            {
                /* Only DASH assets are likely to have valid presentation time, it defaults to INVALID (-1).
                 * SPT independent logic applies if any current (video) and audio have invalid SPT. */
                if((m_pes_lists[ABR_STREAM_AUDIO].front().m_presentationTime == INVALID_PRESENTATION_TIME) ||
                   (*pes_list)->front().m_presentationTime == INVALID_PRESENTATION_TIME)
                {
                    /* check if - audio pts is smaller than video */
                    if(m_pes_lists[ABR_STREAM_AUDIO].front() < (*pes_list)->front())
                    {
                        /* check if all the previous audio chunks are delivered */
                        if(m_prev_audio_chunk_completed)
                        {
                            /* If all the audio data to previous chunk is delivered and the current video
                             * data is marked as ABR_STREAM_INFO_AT_END_OF_CHUNK , deliver the video chunk and
                             * Set the video chunk completed flag as this is the last video chunk delivered
                             */
                            if(m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags & ABR_STREAM_INFO_AT_END_OF_CHUNK)
                            {
                                /* mark video chunk completed */
                                m_prev_video_chunk_completed = 1;
                                DIAG_LOG_MIL2(gAvcuSegmentId, ("Allow video last chunk pes->_pts: %llu stream_flag 0x%X m_prev_video_chunk_completed %d", m_pes_lists[ABR_STREAM_VIDEO].front().m_pts,m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags,m_prev_video_chunk_completed));
                            }
                            else
                            {
                                /* If the current video data is marked as ABR_STREAM_INFO_AT_START_OF_CHUNK
                                 * then deliver the audio data as this marks the new segment delivery
                                 * Reset the audio chunk completed flag
                                 */
                                if(m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags & ABR_STREAM_INFO_AT_START_OF_CHUNK)
                                {
                                    *pes_list = &m_pes_lists[ABR_STREAM_AUDIO];
                                    m_prev_audio_chunk_completed = 0;
                                }
                                DIAG_LOG_MIL2(gAvcuSegmentId, ("Allow video chunk pes->_pts: %llu stream_flag 0x%X m_prev_video_chunk_completed %d", m_pes_lists[ABR_STREAM_VIDEO].front().m_pts,m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags,m_prev_video_chunk_completed));

                                /* If there is any Video data pertaining to previous chunk, deliver it till end of chunk is marked */
                            }
                        }
                        else
                        {
                            /* since the audio PTS is less than the video for the same chunk, deliver the audio data */
                            *pes_list = &m_pes_lists[ABR_STREAM_AUDIO];
                            if(m_pes_lists[ABR_STREAM_AUDIO].front().m_stream_flags & ABR_STREAM_INFO_AT_END_OF_CHUNK)
                            {
                                /* Set the audio chunk completed flag as this is the last audio chunk is getting delivered */
                                m_prev_audio_chunk_completed = 1;
                            }
                            DIAG_LOG_MIL2(gAvcuSegmentId, ("Allow audio chunk pes->_pts: %llu stream_flag 0x%X m_prev_audio_chunk_completed %d", m_pes_lists[ABR_STREAM_AUDIO].front().m_pts,m_pes_lists[ABR_STREAM_AUDIO].front().m_stream_flags,m_prev_audio_chunk_completed));
                        }
                    }
                    else
                    {
                        /* Deliver Audio:
                         * 1. if both audio and video PTS are same.
                         * 2. If the audio of previous chunk is not delivered and the video is the first chunk after discontinuity
                         */
                        if((m_pes_lists[ABR_STREAM_AUDIO].front().m_pts == (*pes_list)->front().m_pts)  || // or both are soc
                            ((m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags & ABR_STREAM_INFO_AT_START_OF_CHUNK) &&
                            (m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags & ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) &&
                            (m_prev_audio_chunk_completed == 0)))
                        {
                            m_prev_audio_chunk_completed = 0;

                            *pes_list = &m_pes_lists[ABR_STREAM_AUDIO];

                             /* if its the last audio chunk , mark the flag as completed and deliver audio data */
                            if(m_pes_lists[ABR_STREAM_AUDIO].front().m_stream_flags & ABR_STREAM_INFO_AT_END_OF_CHUNK)
                            {
                                m_prev_audio_chunk_completed = 1;
                            }
                            DIAG_LOG_MIL2(gAvcuSegmentId, ("Allow audio chunk pes->_pts: %llu stream_flag 0x%X m_prev_audio_chunk_completed %d", m_pes_lists[ABR_STREAM_AUDIO].front().m_pts,m_pes_lists[ABR_STREAM_AUDIO].front().m_stream_flags,m_prev_audio_chunk_completed));
                        }
                        else
                        {
                            m_prev_audio_chunk_completed = 0;
                            /* Deliver the video data */
                            if(m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags & ABR_STREAM_INFO_AT_END_OF_CHUNK)
                            {
                                /* Set the video chunk completed flag as this is the last chunk to be delivered */
                                m_prev_video_chunk_completed = 1;
                            }
                            DIAG_LOG_MIL2(gAvcuSegmentId, ("Allow video chunk pes->_pts: %llu stream_flag 0x%X m_prev_video_chunk_completed %d", m_pes_lists[ABR_STREAM_VIDEO].front().m_pts,m_pes_lists[ABR_STREAM_VIDEO].front().m_stream_flags,m_prev_video_chunk_completed));
                        }
                    }
                }
                else /* Valid SPT for current (video) and audio samples */
                {
                    *pes_list = LEADING_PES_LIST(&m_pes_lists[ABR_STREAM_AUDIO], *pes_list,
                                                 0, SPT_OFFSET_TO_DELIVER_AUDIO_SUBS_BEFORE_VIDEO,
                                                 "audio", "video");
                }
           }
        }

        /* Check if subtitle has to be prioritized */
        if (!m_pes_lists[ABR_STREAM_SUBTITLE].empty())
        {
            DIAG_LOG_MIL2(gAvcuSegmentId, ("ABR_STREAM_SUBTITLE pes->pts: %llu stream_flag 0x%X presentation_time: %llu ",
                                                m_pes_lists[ABR_STREAM_SUBTITLE].front().m_pts,
                                                m_pes_lists[ABR_STREAM_SUBTITLE].front().m_stream_flags,
                                                m_pes_lists[ABR_STREAM_SUBTITLE].front().m_presentationTime));
            if (*pes_list == NULL )
            {
                *pes_list = &m_pes_lists[ABR_STREAM_SUBTITLE];
                DIAG_LOG_MIL2(gAvcuSegmentId, ("ABR_STREAM_SUBTITLE No Audio/Video data available allow subtitle"));
            }
            else
            {
                *pes_list = LEADING_PES_LIST(&m_pes_lists[ABR_STREAM_SUBTITLE], *pes_list,
                                             0, SPT_OFFSET_TO_DELIVER_AUDIO_SUBS_BEFORE_VIDEO,
                                             "subtitle", getAbrStreamTypeToStream((*pes_list)->front().m_streamType));
            }
        }

        if (*pes_list != NULL)
        {
            status = AVCU_API_STATUS_OK;
            DIAG_LOG_MIL2(gAvcuSegmentId,("found stream_type = %s",getAbrStreamTypeToStream((*pes_list)->front().m_streamType)));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}


bool DataManager::should_skip(ABR_PTS_90_KHZ pts,ABR_STREAM_TYPE stream_type)
{
    bool should_skip = false;

    DIAG_DECLARE_FUNCTION("should_skip");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);


    if(m_cache_last_displayed_pts)
    {
#if 0
        /* Trick to resume also position at begin of segment
         * Keep it around to tune and use later
         */
        if( (m_playback_controller->get_speed() == 1000) &&
                !(m_skipped_streams&(1<<stream_type)) )
        {
            if(pts < m_cache_last_displayed_pts)
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("skipping pts:0x%llx cache:0x%llx",pts , m_cache_last_displayed_pts));
                printf("skipping pts:0x%llx cache:0x%llx \n",pts , m_cache_last_displayed_pts);
                should_skip = true;
            }
            else
            {
                m_skipped_streams|=(1<<stream_type);
                if((m_skipped_streams & 0x11)==0x11)
                    m_cache_last_displayed_pts=0;
            }
        }
        else
#endif
        if(m_playback_controller->get_speed() > 1000)
        {
            if((pts < m_cache_last_displayed_pts) &&                /* Discard frames with older PTS */
               ((m_cache_last_displayed_pts-pts)<MAX_SEG_IN_PTS))   /* PTS rollover case, newer frames PTS will also be lesser.
                                                                     * Diff. beyond 10secs(max seg size) shall not be skipped.
                                                                     */
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("skipping pts:0x%llx cache:0x%llx",pts , m_cache_last_displayed_pts));
                should_skip = true;
            }
            else
            {
                /* Reset as skip to seek point is done */
                m_cache_last_displayed_pts=0;
            }
        }
    }
    return should_skip;
}

#ifdef ABR_USE_STREAM_FLAGS
void DataManager::handle_pes(const ABR_PES* const pes, const unsigned int streamFlags)
#else
void DataManager::handle_pes(const ABR_PES* const pes)
#endif
{
    DIAG_DECLARE_FUNCTION("handle_pes");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    DIAG_LOG_MIL2(gAvcuSegmentId, ("pes->_streamType: %d, pes->_id: 0x%04x, pes->_pts: %llu, pes->_dataCount: 0x%08x, pes->_data->_dataLength: %u", pes->_streamType,pes->_id, pes->_pts, pes->_dataCount, pes->_data->_dataLength));
    char abr_streams[ABR_STREAM_TYPE_MAX][10] = {"audio", "video", "subtitle"};
    uint32_t stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    stream_id = get_ABR_to_MW_StreamId(pes->_id);
    if (is_abr_pes_empty(pes))
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Ignoring empty PES packet, pes->_id: 0x%04x pts=%llu pos=%llu", stream_id,pes->_pts,pes->_pts/90ULL));
    }
    else
    {
        Utils::Lock::ScopedLock lock(m_avcu_request_mutex);
        ABR_STREAM_TYPE stream_type = pes->_streamType;

        if(stream_type < ABR_STREAM_AUDIO || stream_type > ABR_STREAM_SUBTITLE)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid_streamtype stream_id: %u pts=%llu pos=%llu token=%d", stream_id,pes->_pts,pes->_pts/90ULL,m_token));
        }
        else
        {
            if(stream_type == ABR_STREAM_VIDEO)
            {
                AVCU_LockDiagnosticsMutex();
                g_avcu_diagnostics.last_position_delivered_by_abr = static_cast<uint32_t>(pes->_pts/90ULL);
                AVCU_UnlockDiagnosticsMutex();
            }

            /* In case of trickmodes, avoid giving the PES data which was already delivered prior to the trickmodes */
            if(!should_skip(pes->_pts,stream_type))
            {
                uint64_t sptInterpolated = m_segmentPresentationTime[stream_type]; /* Default to segment start time. */
                if (m_segmentPresentationTime[stream_type] != -1) {
                    sptInterpolated = m_segmentPresentationTime[stream_type] + ((pes->_pts - m_segmentFirstPTS[stream_type])/90);
                }
#ifdef ABR_USE_STREAM_FLAGS
                if((streamFlags&ABR_STREAM_INFO_LAST_OF_A_PERIOD)&&(streamFlags&ABR_STREAM_INFO_AT_END_OF_CHUNK))
                {
                    m_last_chunk_of_period[stream_type] = true;
                    DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: last packet of the period stream_type=%d stream_id=%d pts=%lld pos=%lld pst=%llu psti=%llu sst=%llu last=%u",stream_type,stream_id,pes->_pts,pes->_pts/90,m_segmentPresentationTime[stream_type],sptInterpolated,m_segmentStartTime[stream_type],m_last_chunk_of_period[stream_type]));
                }
                m_pes_lists[stream_type].push_back(PesData(m_token, stream_id, pes->_pts, pes->_data, pes->_dataCount,   \
                                                            pes->_cencCount,pes->_cenc, \
                                                            m_segmentStartTime[stream_type],    \
                                                            m_stream_bitrate[stream_type], m_stream_width[stream_type], m_stream_height[stream_type],   \
                                                            sptInterpolated,    \
                                                            m_period_id[stream_type],m_period_length[stream_type],m_period_changed,m_last_chunk_of_period[stream_type],\
                                                            streamFlags,\
                                                            this,\
                                                            stream_type));
#else
                m_pes_lists[stream_type].push_back(PesData(m_token, stream_id, pes->_pts, pes->_data, pes->_dataCount,   \
                                                            pes->_cencCount,pes->_cenc, \
                                                            m_segmentStartTime[stream_type],    \
                                                            m_stream_bitrate[stream_type], m_stream_width[stream_type], m_stream_height[stream_type],   \
                                                            sptInterpolated,    \
                                                            m_period_id[stream_type],m_period_length[stream_type],m_period_changed,m_last_chunk_of_period[stream_type],\
                                                            this,
                                                            stream_type));
#endif
                m_last_chunk_of_period[stream_type] = false;

                if(m_period_changed == true)
                {
                    DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: New period[%s] Pes packets detected.PesID=%d pts=%lld pos=%lld pst=%llu sst=%llu plen=%u Period_Id =[%.*s] last=%u"
                    ,(stream_type>=ABR_STREAM_AUDIO&&stream_type<=ABR_STREAM_SUBTITLE)?abr_streams[stream_type]:"invalid_streamtype"
                    ,pes->_id,pes->_pts,pes->_pts/90,m_segmentPresentationTime[stream_type],m_segmentStartTime[stream_type],m_period_length[stream_type],m_period_length[stream_type],m_period_id[stream_type],m_last_chunk_of_period[stream_type]));
                    m_period_changed = false;
                }
                // Add references to the data so we don't accidentally free it before it
                // is delivered to AVCU
                add_reference(pes,stream_type);
            }

            if (!m_playback_controller->is_trick_mode_active() && has_enough_samples())
            {
                AVCU_API_STREAM_STATUS avcu_status = AVCU_API_STREAM_STATUS_FAILURE;
                uint32_t samples_copied = static_cast<uint32_t>(copy_samples_to_cm_device(m_avcu_requested_samples, &avcu_status));

                if(!SYSTEM_STATUS_IS_OK(m_worker_controller->sendSamplesToAVCU(m_avcu_session,
                                                                               samples_copied,
                                                                               m_avcu_requested_id,
                                                                               avcu_status,
                                                                               this)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("sendSamplesToAVCU failed"));
                }

                m_avcu_requested_samples = 0u;
            }
        }

        DIAG_LOG_MIL2(gAvcuSegmentId, ("m_audio_pes_list.size: %u, m_video_pes_list.size: %u, m_subtitle_pes_list.size: %u",
                    m_pes_lists[ABR_STREAM_AUDIO].size(),
                    m_pes_lists[ABR_STREAM_VIDEO].size(),
                    m_pes_lists[ABR_STREAM_SUBTITLE].size()));

    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::handle_pes_for_download(const ABR_PES* const pes)
{
    DIAG_DECLARE_FUNCTION("handle_pes_for_download");
    // If this PES packet is for the video stream then we will set the
    // last deliverd PTS value to whatever PTS value the packet contains
    // so long as it is greater than the value we currently have (to account
    // for delivery out of display order)
    ABR_STREAM_TYPE stream_type;
    SYSTEM_STATUS find_stream_status = m_stream_mapper->find_stream_type(pes->_id, &stream_type);

    if (!SYSTEM_STATUS_IS_OK(find_stream_status ))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid stream_id: %u", pes->_id));
    }
    else
    {
        if (ABR_STREAM_VIDEO == stream_type)
        {
            set_last_delivered_pts(pes->_pts);
        }
    }
}

void DataManager::flush_chunk_tokens(ABR_STREAM_TYPE type, ABR_CHUNK_TOKEN_ENTRY *tokens, int tokenCount)
{
    porting::list<PesData>::iterator pes_iterator;
    porting::vector<PesPortion>::const_iterator portion_iterator;

    // With the capabilities that are being advertised to ABR Lib we probably don't need that but it is best to keep it in for now
    if (0 == tokenCount) {
        for(pes_iterator = m_pes_lists[type].begin() ; pes_iterator != m_pes_lists[type].end() ; ++pes_iterator) {
            for(portion_iterator = pes_iterator->m_data.begin(); portion_iterator != pes_iterator->m_data.end() ; ++portion_iterator) {
                /* Delete the cenc data */
                if(pes_iterator->m_cencCount && !pes_iterator->m_cenc_data.empty())
                {
                    for(porting::vector<PesCencPortion>::const_iterator cenc_iter = pes_iterator->m_cenc_data.begin(); cenc_iter != pes_iterator->m_cenc_data.end(); ++cenc_iter)
                    {
                        delete cenc_iter->m_cenc_data->_iv;
                        delete cenc_iter->m_cenc_data->subsamples;
                        delete cenc_iter->m_cenc_data;
                    }
                    pes_iterator->m_cenc_data.clear();
                    pes_iterator->m_cenc_subsample.clear();
                }
                del_reference(type, portion_iterator->m_data, portion_iterator->m_size);
            }
        }
        m_pes_lists[type].clear();
    }
    else {
        for (int i = 0 ; i < tokenCount ; ++i) {
            pes_iterator = m_pes_lists[type].begin();
            while (pes_iterator != m_pes_lists[type].end()) {

                if (pes_iterator->m_token == tokens[i].value) {
                    for(portion_iterator = pes_iterator->m_data.begin(); portion_iterator != pes_iterator->m_data.end() ; ++portion_iterator) {
                        del_reference(type, portion_iterator->m_data, portion_iterator->m_size);
                    }
                    // If we erase the element we need to ensure pes_iterator is still
                    // a valid iterator
                    pes_iterator = m_pes_lists[type].erase(pes_iterator);
                    // Shortcut should be good enough
                    tokens[i].flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
                }
                else
                {
                    pes_iterator++;
                }
            }
        }
    }
}

void DataManager::flush_chunk_tokens(ABR_CHUNK_TOKEN_ENTRY *tokens, int tokenCount)
{
    DIAG_DECLARE_FUNCTION("flush_chunk_tokens");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

    // Set result to not valid before we attempt to find the token on
    // each of the pes lists
    for (int i = 0 ; i < tokenCount ; ++i) {
        tokens[i].flushResult = ABR_CHUNK_TOKEN_ENTRY::NotValid;
    }

    flush_chunk_tokens(ABR_STREAM_AUDIO, tokens, tokenCount);
    flush_chunk_tokens(ABR_STREAM_VIDEO, tokens, tokenCount);
    flush_chunk_tokens(ABR_STREAM_SUBTITLE, tokens, tokenCount);

    m_iframe_ready = false;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::handle_eof()
{
    uint32_t samples_copied;
    AVCU_API_STREAM_STATUS status = AVCU_API_STREAM_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("handle_eof");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL2(gAvcuSegmentId, ("Setting m_eof = true"));

    m_eof = true;

    // For DASH DOWNLOAD sessions we expect there will be a listener registered for the
    // EOF notification, so in that case we will call that listener back here
    if (m_download_eof_listener)
    {
        m_download_eof_listener(m_avcu_session);
    }
    else
    {
        Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

        if (has_enough_samples())
        {
            /* More samples on the list than AVCU requested. */
            samples_copied = static_cast<uint32_t>(copy_samples_to_cm_device(m_avcu_requested_samples, &status));

            if(!SYSTEM_STATUS_IS_OK(m_worker_controller->sendSamplesToAVCU(m_avcu_session,
                            samples_copied,
                            m_avcu_requested_id,
                            status,
                            this)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("sendSamplesToAVCU failed"));
            }

            m_avcu_requested_samples = 0u;
        }
        else
        {
            /* If trick mode is active then handle_data_callback() needs a poke as it
               will be waiting for an I-frame before indicating an EOF condition. */
            if (m_playback_controller->is_trick_mode_active())
            {
                if(!SYSTEM_STATUS_IS_OK(m_worker_controller->handle_render_data(this)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("handle_render_data failed"));
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

static AVCU_API_ABR_ASSET_TYPE convert_abr_asset_type_to_avcu_api_abr_asset_type(ABR_ASSET_TYPE abr_asset_type)
{
    DIAG_DECLARE_FUNCTION("convert_abr_asset_type_to_avcu_api_abr_asset_type");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    AVCU_API_ABR_ASSET_TYPE avcu_api_abr_asset_type = AVCU_API_ABR_ASSET_TYPE_UNDEFINED;

    switch (abr_asset_type)
    {
        case ABR_ASSET_TYPE_LIVE:
            avcu_api_abr_asset_type = AVCU_API_ABR_ASSET_TYPE_LIVE;
            break;

        case ABR_ASSET_TYPE_VOD:
            avcu_api_abr_asset_type = AVCU_API_ABR_ASSET_TYPE_VOD;
            break;

        case ABR_ASSET_TYPE_GROWING_VOD:
            avcu_api_abr_asset_type = AVCU_API_ABR_ASSET_TYPE_GROWING_VOD;
            break;

        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Unknown ABR_ASSET_TYPE: %d", abr_asset_type));
            break;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, avcu_api_abr_asset_type);
    return avcu_api_abr_asset_type;
}

void DataManager::handle_statistics(const ABR_FEEDBACK_DETAIL  *const feedback)
{
    DIAG_DECLARE_FUNCTION("handle_statistics");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    m_decoderChunkBitrate = static_cast<uint32_t>(feedback->_decoderChunkBitrate);
    m_observedBitrate = static_cast<uint32_t>(feedback->_observedBitrate);

    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_bufferLevelBytes: %u", feedback->_bufferLevelBytes));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_bufferDuration: %u", feedback->_bufferDuration));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_bufferFullnessPercentage: %u", feedback->_bufferFullnessPercentage));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_observedBitrate: %u", feedback->_observedBitrate));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_downloadedChunkNo: %u", feedback->_downloadedChunkNo));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_decoderChunkNo: %u", feedback->_decoderChunkNo));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_downloadedChunkSize: %u", feedback->_downloadedChunkSize));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_decoderChunkSize: %u", feedback->_decoderChunkSize));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_downloadedChunkBitrate: %u", feedback->_downloadedChunkBitrate));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_decoderChunkBitrate: %u", feedback->_decoderChunkBitrate));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_downloadedChunkObservedBitrate: %u", feedback->_downloadedChunkObservedBitrate));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_decoderChunkObservedBitrate: %u", feedback->_decoderChunkObservedBitrate));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_initialBufferingAmountMs: %u", feedback->_initialBufferingAmountMs));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_acquiredByteCount: %u", feedback->_acquiredByteCount));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_attainedPlaybackSpeed: %d", feedback->_attainedPlaybackSpeed));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_assetType: %d", feedback->_playlistStats._assetType));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_playlistElapsedTime: %d", feedback->_playlistStats._downloadElapsedTime));
    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_playlistPublishTime: %llu", feedback->_playlistStats._attrib._dash._publishTime));

    for(int streamType = 0 ; streamType < ABR_STREAM_TYPE_MAX ; streamType++)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_downloadElapsedTime: %d", feedback->_downloadElapsedTime[streamType]));
        DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->_segmentRanges: [ start:%lu- end:%lu ]", feedback->_segmentRanges[streamType]._start,feedback->_segmentRanges[streamType]._end));
    }

    if (m_stats_listener != NULL)
    {
        AVCU_API_ABR_STATISTICS statistics;
        uint32_t n_uris = 0u;

        memset (&statistics, 0, sizeof(AVCU_API_ABR_STATISTICS));

        statistics.bufferLevelBytes = static_cast<uint32_t>(feedback->_bufferLevelBytes);
        statistics.bufferDuration = static_cast<uint32_t>(feedback->_bufferDuration);
        statistics.bufferFullnessPercentage = static_cast<uint32_t>(feedback->_bufferFullnessPercentage);
        statistics.observedBitrate = static_cast<uint32_t>(feedback->_observedBitrate);
        statistics.downloadedChunkNo = static_cast<uint32_t>(feedback->_downloadedChunkNo);
        statistics.decoderChunkNo = static_cast<uint32_t>(feedback->_decoderChunkNo);
        statistics.downloadedChunkSize = static_cast<uint32_t>(feedback->_downloadedChunkSize);
        statistics.decoderChunkSize = static_cast<uint32_t>(feedback->_decoderChunkSize);
        statistics.downloadedChunkBitrate = static_cast<uint32_t>(feedback->_downloadedChunkBitrate);
        statistics.decoderChunkBitrate = static_cast<uint32_t>(feedback->_decoderChunkBitrate);
        statistics.downloadedChunkObservedBitrate = static_cast<uint32_t>(feedback->_downloadedChunkObservedBitrate);
        statistics.decoderChunkObservedBitrate = static_cast<uint32_t>(feedback->_decoderChunkObservedBitrate);
        statistics.initialBufferingAmountMs = static_cast<uint32_t>(feedback->_initialBufferingAmountMs);
        statistics.acquiredByteCount = static_cast<uint32_t>(feedback->_acquiredByteCount);
        statistics.activeUriList = NULL;
        statistics.activeUriListLength = 0u;
        if ((ABR_PTS_90_KHZ_UNDEFINED != get_last_display_pts()) && (m_asset_info._assetDurationMs > 0))
        {
            statistics.downloadProgressPercentage = (uint32_t)((ABR_PTS_90_KHZ)10 * get_last_display_pts() / ((ABR_PTS_90_KHZ)m_asset_info._assetDurationMs * (ABR_PTS_90_KHZ)9));
        }
        statistics.playlistStats.assetType = convert_abr_asset_type_to_avcu_api_abr_asset_type(feedback->_playlistStats._assetType);
        statistics.playlistStats.downloadElapsedTime = feedback->_playlistStats._downloadElapsedTime;
        statistics.playlistStats.attrib.dash.publishTime = feedback->_playlistStats._attrib._dash._publishTime;

        for(int streamType = 0 ; streamType < ABR_STREAM_TYPE_MAX ; streamType++){
            statistics.downloadElapsedTime[streamType] = static_cast<uint32_t>(feedback->_downloadElapsedTime[streamType]);
            statistics.segmentRanges[streamType].start = static_cast<uint32_t>(feedback->_segmentRanges[streamType]._start);
            statistics.segmentRanges[streamType].end = static_cast<uint32_t>(feedback->_segmentRanges[streamType]._end);
            statistics.segmentRanges[streamType].valid = static_cast<uint32_t>(feedback->_segmentRanges[streamType]._valid);
        }

        /* Copy list of URIs. */
        ABR_FEEDBACK_URI *abr_list_node = feedback->_activePlaylistUriList;
        while (abr_list_node != NULL)
        {
            n_uris++;

            abr_list_node = abr_list_node->nextUriSource;
        }

        if (n_uris > 0u)
        {
            if (NULL != (statistics.activeUriList = new AVCU_API_ABR_URI [n_uris])) {

                abr_list_node = feedback->_activePlaylistUriList;

                for (uint32_t i = 0; i < n_uris; i++)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->uri: %s, feedback->streamID = %u", abr_list_node->uri, abr_list_node->streamID));

                    statistics.activeUriList[i].streamID = abr_list_node->streamID;
                    statistics.activeUriList[i].uri = abr_list_node->uri;

                    abr_list_node = abr_list_node->nextUriSource;
                }

                statistics.activeUriListLength = n_uris;
            }
            else
            {
                statistics.activeUriList = NULL;
            }
        }

        /* Copy list of subchannels. */
        porting::vector<Subchannel> subchannels = m_stream_mapper->get_subchannels();

        uint32_t n_schannels = static_cast<uint32_t>(subchannels.size());

        if (n_schannels > 0u)
        {
            if (NULL != (statistics.subChannelList = new AVCU_API_ABR_SUBCHANNEL [n_schannels])) {

                for (uint32_t i = 0u; i < n_schannels; i++)
                {
                    statistics.subChannelList[i].bitrateKbps = subchannels[i].bitrateKbps;
                    statistics.subChannelList[i].name = subchannels[i].name.c_str();

                    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->subchannel: %s", subchannels[i].name.c_str()));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("feedback->bitrate: %u",    subchannels[i].bitrateKbps));
                }

                statistics.subChannelListLength = n_schannels;
            }
            else
            {
                statistics.subChannelListLength = 0u;
                statistics.subChannelList = NULL;
            }
        }

        m_stats_listener(m_avcu_session, &statistics);

        if (statistics.activeUriList != NULL)
        {
            delete[] statistics.activeUriList;
        }

        if (statistics.subChannelList != NULL)
        {
            delete[] statistics.subChannelList;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::register_asset_info_listener(AVCU_ABR_WRAPPER_API_AssetInfoListener listener)
{
    m_asset_info_listener = listener;
}

void DataManager::register_download_eof_listener(AVCU_ABR_WRAPPER_API_DownloadEofListener listener)
{
    m_download_eof_listener = listener;
}

void DataManager::free_avcu_eventstream(AVCU_API_EVENTSTREAM_INFO* eventStreamInfo)
{
    unsigned long i = 0;
    uint64_t j = 0;

    if(NULL != eventStreamInfo)
    {
        if(NULL != eventStreamInfo->dateRangeInfo)
        {
            for(i = 0; i < eventStreamInfo->dateRangeCount; i++)
            {
                if(NULL != eventStreamInfo->dateRangeInfo[i].classId)
                {
                    free(eventStreamInfo->dateRangeInfo[i].classId);
                    eventStreamInfo->dateRangeInfo[i].classId = NULL;
                }

                if(NULL != eventStreamInfo->dateRangeInfo[i].id)
                {
                    free(eventStreamInfo->dateRangeInfo[i].id);
                    eventStreamInfo->dateRangeInfo[i].id = NULL;
                }

                if(NULL != eventStreamInfo->dateRangeInfo[i].classIdValue)
                {
                    free(eventStreamInfo->dateRangeInfo[i].classIdValue);
                    eventStreamInfo->dateRangeInfo[i].classIdValue = NULL;
                }

                if(NULL != eventStreamInfo->dateRangeInfo[i].dateRangeParams)
                {
                    for(j = 0; j < (eventStreamInfo->dateRangeInfo[i].dateRangeParamsCount); j++)
                    {
                        if(NULL != eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId)
                        {
                            free(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId);
                            eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId = NULL;
                        }

                        if(NULL != eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue)
                        {
                            free(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue);
                            eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue = NULL;
                        }
                    }

                    free(eventStreamInfo->dateRangeInfo[i].dateRangeParams);
                    eventStreamInfo->dateRangeInfo[i].dateRangeParams = NULL;
                }
            }

            free(eventStreamInfo->dateRangeInfo);
            eventStreamInfo->dateRangeInfo = NULL;
        }
    }
}

/* START: format of EventStream information present in the mpd.

   <EventStream value="com.synamedia.dai.tracking" timescale="1000" schemeIdUri="urn:scte:scte35:2014:xml+binary">
      <Event presentationTime="0" duration="1" id="0">
        <scte35:Binary>base64 encode binary data</scte35:Binary>
      </Event>
      <Event presentationTime="15000" duration="1" id="2">
        <scte35:Binary>base64 encode binary data</scte35:Binary>
      </Event>
    </EventStream>
    <EventStream value="com.synamedia.dai.adbreak" timescale="1000" schemeIdUri="urn:scte:scte35:2014:xml+binary">
      <Event presentationTime="0" duration="32000" id="100">
        <scte35:Binary>YWRicmVhaw==</scte35:Binary>
      </Event>
    </EventStream>

END : format of EventStream information present in the mpd.
*/
void AbrWrapper::DataManager::copy_abr_daterange_info(const ABR_DATE_RANGE_INFO *dateRangeInfo, unsigned long dateRangeCount, unsigned long msFromStart, AVCU_API_EVENTSTREAM_INFO *eventStreamInfo)
{
    unsigned long i = 0;
    uint64_t j = 0;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("copy_abr_daterange_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    DIAG_LOG_MIL2(gAvcuSegmentId, ("dateRangeCount: %u",dateRangeCount));

    if( (dateRangeCount > 0) && (dateRangeInfo != NULL) && (NULL != eventStreamInfo) )
    {
        eventStreamInfo->dateRangeInfo = (AVCU_DATE_RANGE_INFO *)malloc(dateRangeCount * sizeof(AVCU_DATE_RANGE_INFO) );
        if(NULL != eventStreamInfo->dateRangeInfo)
        {
            eventStreamInfo->dateRangeCount = (uint32_t) dateRangeCount;
            eventStreamInfo->segmentStartTime = (uint64_t) msFromStart;

            memset(eventStreamInfo->dateRangeInfo, 0, (dateRangeCount * sizeof(AVCU_DATE_RANGE_INFO)));
            m_adPeriods.clear();

            for(i = 0; i < dateRangeCount; i++)
            {
                /* Copy classId */
                if( (dateRangeInfo[i]._classIdLength > 0) && (NULL != dateRangeInfo[i]._classId) )
                {
                    eventStreamInfo->dateRangeInfo[i].classId = (unsigned char *)malloc(sizeof(unsigned char) * dateRangeInfo[i]._classIdLength);
                    if(NULL != eventStreamInfo->dateRangeInfo[i].classId)
                    {
                        memset(eventStreamInfo->dateRangeInfo[i].classId, 0, (sizeof(unsigned char) * dateRangeInfo[i]._classIdLength));
                        memcpy(eventStreamInfo->dateRangeInfo[i].classId, dateRangeInfo[i]._classId, (sizeof(unsigned char) * dateRangeInfo[i]._classIdLength) );
                        eventStreamInfo->dateRangeInfo[i].classIdLength = (uint32_t) dateRangeInfo[i]._classIdLength;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for eventStreamInfo->dateRangeInfo[i].classId. i = %lu", i));
                        status = AVCU_API_STATUS_FAILURE;
                        break;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("dateRangeInfo[i]._classIdLength <= 0 OR dateRangeInfo[i]._classId is NULL. i = %lu", i));
                }

                /* Copy id */
                if( (dateRangeInfo[i]._idLength > 0) && (NULL != dateRangeInfo[i]._id) )
                {
                    eventStreamInfo->dateRangeInfo[i].id = (unsigned char *)malloc(sizeof(unsigned char) * dateRangeInfo[i]._idLength);
                    if(NULL != eventStreamInfo->dateRangeInfo[i].id)
                    {
                        memset(eventStreamInfo->dateRangeInfo[i].id, 0, (sizeof(unsigned char) * dateRangeInfo[i]._idLength) );
                        memcpy(eventStreamInfo->dateRangeInfo[i].id, dateRangeInfo[i]._id, (sizeof(unsigned char) * dateRangeInfo[i]._idLength) );
                        eventStreamInfo->dateRangeInfo[i].idLength = (uint32_t) dateRangeInfo[i]._idLength;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for eventStreamInfo->dateRangeInfo[i].id. i = %lu", i));
                        status = AVCU_API_STATUS_FAILURE;
                        break;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("dateRangeInfo[i]._idLength <= 0 OR dateRangeInfo[i]._id is NULL. i = %lu", i));
                }

                /* Copy classIdValue */
                if( (dateRangeInfo[i]._classIdValueLength > 0) && (NULL != dateRangeInfo[i]._classIdValue) )
                {
                    eventStreamInfo->dateRangeInfo[i].classIdValue = (unsigned char *)malloc(sizeof(unsigned char) * dateRangeInfo[i]._classIdValueLength);
                    if(NULL != eventStreamInfo->dateRangeInfo[i].classIdValue)
                    {
                        memset(eventStreamInfo->dateRangeInfo[i].classIdValue, 0, (sizeof(unsigned char) * dateRangeInfo[i]._classIdValueLength) );
                        memcpy(eventStreamInfo->dateRangeInfo[i].classIdValue,  dateRangeInfo[i]._classIdValue, (sizeof(unsigned char) * dateRangeInfo[i]._classIdValueLength) );
                        eventStreamInfo->dateRangeInfo[i].classIdValueLength = (uint32_t) dateRangeInfo[i]._classIdValueLength;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for eventStreamInfo->dateRangeInfo[i].classIdValue. i = %lu", i));
                        status = AVCU_API_STATUS_FAILURE;
                        break;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("dateRangeInfo[i]._classIdValueLength <= 0 OR dateRangeInfo[i]._classIdValue is NULL. i = %lu", i));
                }

                //TBD Remove below milli sec to seconds converion once position stored in int64.
                /*live position is in utc format which does not fit in int(32 bit) so conversion done from
                // milisec to seconds while storing event stream data and it will be match with play position
                // which is also on seconds due to avove mentioned limitation.
                */
                if(get_asset_type() == ABR_ASSET_TYPE_LIVE)
                {
                    eventStreamInfo->dateRangeInfo[i].startOffset = dateRangeInfo[i]._startOffset/1000;
                    eventStreamInfo->dateRangeInfo[i].endOffset = dateRangeInfo[i]._endOffset/1000;
                }
                else
                {
                    eventStreamInfo->dateRangeInfo[i].startOffset = dateRangeInfo[i]._startOffset;
                    eventStreamInfo->dateRangeInfo[i].endOffset = dateRangeInfo[i]._endOffset;
                }

                eventStreamInfo->dateRangeInfo[i].dateRangeParamsCount = (uint32_t) dateRangeInfo[i]._dateRangeParamsCount;

                eventStreamInfo->dateRangeInfo[i].dateRangeParams = (AVCU_DATE_RANGE_INSTANCE_PARAMS_INFO *)malloc(eventStreamInfo->dateRangeInfo[i].dateRangeParamsCount * sizeof(AVCU_DATE_RANGE_INSTANCE_PARAMS_INFO));
                if(NULL != eventStreamInfo->dateRangeInfo[i].dateRangeParams)
                {
                    memset(eventStreamInfo->dateRangeInfo[i].dateRangeParams, 0, (eventStreamInfo->dateRangeInfo[i].dateRangeParamsCount * sizeof(AVCU_DATE_RANGE_INSTANCE_PARAMS_INFO)) );

                    /* Copy dateRangeParams */
                    for(j = 0; j < (eventStreamInfo->dateRangeInfo[i].dateRangeParamsCount); j++)
                    {
                        if( (dateRangeInfo[i]._dateRangeParams[j]._attrIdLength > 0) && (NULL != dateRangeInfo[i]._dateRangeParams[j]._attrId) )
                        {
                            eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId = (unsigned char *)malloc(dateRangeInfo[i]._dateRangeParams[j]._attrIdLength);
                            if(NULL != eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId)
                            {
                                memset(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId, 0, dateRangeInfo[i]._dateRangeParams[j]._attrIdLength);
                                memcpy(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId, dateRangeInfo[i]._dateRangeParams[j]._attrId, dateRangeInfo[i]._dateRangeParams[j]._attrIdLength);
                                eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength = (uint32_t) dateRangeInfo[i]._dateRangeParams[j]._attrIdLength;
                            }
                            else
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId. i = %lu, j = %lu", i, j));
                                status = AVCU_API_STATUS_FAILURE;
                                break;
                            }
                        }
                        else
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("dateRangeInfo[i]._dateRangeParams[j]._attrIdLength <= 0 OR dateRangeInfo[i]._dateRangeParams[j]._attrId is NULL. i = %lu, j = %lu", i, j));
                        }

                        if( (dateRangeInfo[i]._dateRangeParams[j]._attrValueLength > 0) && (NULL != dateRangeInfo[i]._dateRangeParams[j]._attrValue) )
                        {
                            eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue = (unsigned char *)malloc(dateRangeInfo[i]._dateRangeParams[j]._attrValueLength);

                            if(NULL != eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue)
                            {
                                memset(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue, 0, dateRangeInfo[i]._dateRangeParams[j]._attrValueLength);
                                memcpy(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue, dateRangeInfo[i]._dateRangeParams[j]._attrValue, dateRangeInfo[i]._dateRangeParams[j]._attrValueLength);
                                eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength = (uint32_t) dateRangeInfo[i]._dateRangeParams[j]._attrValueLength;
                            }
                            else
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue. i = %lu, j = %lu", i, j));
                                status = AVCU_API_STATUS_FAILURE;
                                break;
                            }
                        }
                        else
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("dateRangeInfo[i]._dateRangeParams[j]._attrValueLength <= 0 OR dateRangeInfo[i]._dateRangeParams[j]._attrValue is NULL. i = %lu, j = %lu", i, j));
                        }

                        // Store only "__ABR_DRI_attr_PeriodID" tag
                        if(0 == memcmp(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId, ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID,strlen(ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID))){
                            copy_period_id_data(eventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue, static_cast<unsigned int>(dateRangeInfo[i]._dateRangeParams[j]._attrValueLength));
                        }
                    } /* End of inner for loop */

                    if(status != AVCU_API_STATUS_OK)
                    {
                        break;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for dateRangeParams, i = %lu", i ));
                    status = AVCU_API_STATUS_FAILURE;
                    break;
                }
            } /* End of outer for loop */

            /* If any memeory error happend while copying the date range info, free the eventstream. */
            if(status != AVCU_API_STATUS_OK)
            {
                free_avcu_eventstream(eventStreamInfo);
            }

            //print stored periods
            porting::vector<AdPeriods>::const_iterator it;
            for(it = m_adPeriods.begin();it<m_adPeriods.end();++it){
                DIAG_LOG_MIL(gAvcuSegmentId, ("list of stored ad Period : %.*s",it->m_length,it->m_period_id));
            }
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not allocate memory for dateRangeInfo"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
void DataManager::free_avcu_iframe_segment_info(AVCU_API_IFRAME_INFO* iframeInfo)
{
    uint32_t i = 0;

    if(NULL != iframeInfo)
    {
        if(NULL != iframeInfo->iframeSegmentList)
        {
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("freeing iframeInfo->iframeSegmentList"));

            AVCU_MEM_free(iframeInfo->iframeSegmentList);
            iframeInfo->iframeSegmentList = NULL;
        }

        if(NULL != iframeInfo->iframeSegmentInitList)
        {
            for(i = 0; i < iframeInfo->iframeSegmentInitCount; i++)
            {
                if(NULL != iframeInfo->iframeSegmentInitList[i].uri)
                {
                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("freeing iframeInfo->iframeSegmentInitList[i].uri. i = %u", i));

                    AVCU_MEM_free((void *)iframeInfo->iframeSegmentInitList[i].uri);
                    iframeInfo->iframeSegmentInitList[i].uri = NULL;
                }
            }

            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("freeing iframeInfo->iframeSegmentList"));

            AVCU_MEM_free(iframeInfo->iframeSegmentInitList);
            iframeInfo->iframeSegmentInitList = NULL;
        }
    }
}

void AbrWrapper::DataManager::copy_abr_iframe_segment_info(const ABR_ASSET_INFO *asset_info, AVCU_API_IFRAME_INFO *iframeInfo)
{
    uint32_t i = 0;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("copy_abr_iframe_segment_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if( (NULL != asset_info) && (NULL != iframeInfo) )
    {
        if( (asset_info->_iframeSegmentCount > 0) && (asset_info->_iframeSegmentList != NULL) && (asset_info->_iframeSegmentInitCount > 0) && (asset_info->_iframeSegmentInitList != NULL) )
        {
            iframeInfo->iframeSegmentList = (AVCU_IFRAME_SEGMENT_INFO *)AVCU_MEM_malloc(static_cast<unsigned int>(asset_info->_iframeSegmentCount * sizeof(AVCU_IFRAME_SEGMENT_INFO)));
            if(NULL != iframeInfo->iframeSegmentList)
            {
                iframeInfo->iframeSegmentListCount = (uint32_t) asset_info->_iframeSegmentCount;

                memset(iframeInfo->iframeSegmentList, 0, (iframeInfo->iframeSegmentListCount * sizeof(AVCU_IFRAME_SEGMENT_INFO)));

                for(i = 0; i < iframeInfo->iframeSegmentListCount; i++)
                {
                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("i=%u, asset_info->_iframeSegmentList[i]._targetOffset = %lu, asset_info->_iframeSegmentList[i]._segmentId = %lu, asset_info->_iframeSegmentList[i]._timeUntilSegment = %lu", i, asset_info->_iframeSegmentList[i]._targetOffset, asset_info->_iframeSegmentList[i]._segmentId, asset_info->_iframeSegmentList[i]._timeUntilSegment));

                    /* Copy .targetOffset, .segmentId, and .timeUntilSegment */
                    iframeInfo->iframeSegmentList[i].targetOffset = (uint64_t) asset_info->_iframeSegmentList[i]._targetOffset;
                    iframeInfo->iframeSegmentList[i].segmentId = (uint64_t) asset_info->_iframeSegmentList[i]._segmentId;
                    iframeInfo->iframeSegmentList[i].timeUntilSegment = (uint64_t) asset_info->_iframeSegmentList[i]._timeUntilSegment;
                } /* End of for loop 1*/

                iframeInfo->iframeSegmentInitList = (AVCU_IFRAME_SEGMENT_INIT_INFO*)AVCU_MEM_malloc(static_cast<unsigned int>(asset_info->_iframeSegmentInitCount * sizeof(AVCU_IFRAME_SEGMENT_INIT_INFO)));
                if(NULL != iframeInfo->iframeSegmentInitList)
                {
                    iframeInfo->iframeSegmentInitCount = (uint32_t) asset_info->_iframeSegmentInitCount;

                    memset(iframeInfo->iframeSegmentInitList, 0, (iframeInfo->iframeSegmentInitCount * sizeof(AVCU_IFRAME_SEGMENT_INIT_INFO)));

                    for(i = 0; i < iframeInfo->iframeSegmentInitCount; i++)
                    {
                        iframeInfo->iframeSegmentInitList[i].segmentListStartIndex = (uint32_t) asset_info->_iframeSegmentInitList[i]._startIndex;
                        iframeInfo->iframeSegmentInitList[i].segmentListCount = (uint32_t) asset_info->_iframeSegmentInitList[i]._count;
                        iframeInfo->iframeSegmentInitList[i].duration = (uint64_t) asset_info->_iframeSegmentInitList[i]._duration;

                        if(NULL != asset_info->_iframeSegmentInitList[i]._initUri._uri)
                        {
                            iframeInfo->iframeSegmentInitList[i].uriLength = (uint32_t) asset_info->_iframeSegmentInitList[i]._initUri._uriLength;
                            iframeInfo->iframeSegmentInitList[i].segmentId = (uint64_t) asset_info->_iframeSegmentInitList[i]._initUri._segmentId;

                            iframeInfo->iframeSegmentInitList[i].uri = (unsigned char *) AVCU_MEM_malloc(sizeof(unsigned char) * iframeInfo->iframeSegmentInitList[i].uriLength);
                            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("asset_info->_iframeSegmentInitList[i]._initUri._uriLength = %lu, iframeInfo->iframeSegmentInitList[i].uriLength = %u", asset_info->_iframeSegmentInitList[i]._initUri._uriLength, iframeInfo->iframeSegmentInitList[i].uriLength));

                            if(NULL != iframeInfo->iframeSegmentInitList[i].uri)
                            {
                                memcpy(iframeInfo->iframeSegmentInitList[i].uri, asset_info->_iframeSegmentInitList[i]._initUri._uri, iframeInfo->iframeSegmentInitList[i].uriLength);
                            }
                            else
                            {
                                DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Could not allocate memory for initUri, i = %u", i ));
                                status = AVCU_API_STATUS_FAILURE;
                                break;
                            }
                        }
                        else
                        {
                            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("asset_info->_iframeSegmentInitList[i]._initUri._uri is NULL. i = %u", i));
                        }
                    } /* End of for loop */
                }
                else
                {
                    DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Could not allocate memory for iframeInfo->iframeSegmentInitList!"));
                    status = AVCU_API_STATUS_FAILURE;
                }

                /* If any memory error happend while copying the iframe segment or init list, free the iframeinfo. */
                if(status != AVCU_API_STATUS_OK)
                {
                    free_avcu_iframe_segment_info(iframeInfo);
                }
            }
            else
            {
                DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Could not allocate memory for iframeInfo->iframeSegmentList"));
                status = AVCU_API_STATUS_FAILURE;
            }
        }
        else
        {
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("_iframeSegmentCount or _iframeSegmentInitCount <=0 OR NULL _iframeSegmentList/_iframeSegmentInitList"));
            status = AVCU_API_STATUS_FAILURE;
        }
    }
    else
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Input to function is NULL!"));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}
#endif

void DataManager::handle_asset_info(const ABR_ASSET_INFO *asset_info)
{
    DIAG_DECLARE_FUNCTION("handle_asset_info");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (asset_info != NULL)
    {
        Utils::Lock::ScopedLock lock(m_asset_info_mutex);

        m_asset_info = *asset_info;

        if (m_asset_info_listener != NULL)
        {
            AVCU_API_ABR_ASSET_INFO avcu_api_abr_asset_info;

            avcu_api_abr_asset_info.assetType = convert_abr_asset_type_to_avcu_api_abr_asset_type(m_asset_info._assetType);
            avcu_api_abr_asset_info.assetDurationMs = m_asset_info._assetDurationMs;
            avcu_api_abr_asset_info.trickModeAvailable = m_asset_info._trickModeAvailable;
            memset(&(avcu_api_abr_asset_info.eventStreamInfo), 0, sizeof(AVCU_API_EVENTSTREAM_INFO));
            memset(&(avcu_api_abr_asset_info.iframeInfo), 0, sizeof(AVCU_API_IFRAME_INFO));

            if( (asset_info->_dateRangeCount > 0) && (asset_info->_dateRangeInfo != NULL) )
            {
                copy_abr_daterange_info(asset_info->_dateRangeInfo, asset_info->_dateRangeCount, 0, &(avcu_api_abr_asset_info.eventStreamInfo) );
            }

#ifdef ENABLE_THUMBNAIL_SCRUBBING
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("asset_info->_iframeSegmentCount = %lu, asset_info->_iframeSegmentInitCount = %lu", asset_info->_iframeSegmentCount, asset_info->_iframeSegmentInitCount));

            if( (asset_info->_iframeSegmentCount > 0) && (asset_info->_iframeSegmentList != NULL) && (asset_info->_iframeSegmentInitCount > 0) && (asset_info->_iframeSegmentInitList != NULL) )
            {
                copy_abr_iframe_segment_info(asset_info, &(avcu_api_abr_asset_info.iframeInfo) );
            }

             DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("DataManager::calling m_asset_info_listener(): avcu_api_abr_asset_info.iframeInfo.iframeSegmentListCount = %u", avcu_api_abr_asset_info.iframeInfo.iframeSegmentListCount));
#endif

            DIAG_LOG_MIL2(gAvcuSegmentId, ("ABRAssetInfo Received"));
            m_asset_info_listener(m_avcu_session, &avcu_api_abr_asset_info);

            free_avcu_eventstream(&(avcu_api_abr_asset_info.eventStreamInfo));

#ifdef ENABLE_THUMBNAIL_SCRUBBING
            free_avcu_iframe_segment_info(&(avcu_api_abr_asset_info.iframeInfo));
#endif

            m_stream_mapper->abr_asset_info_received();
        }
    }


    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

int DataManager::copy_samples_to_cm_device(uint32_t nSamplesToCopy, AVCU_API_STREAM_STATUS *status)
{
    uint8_t *start_of_samples  = m_cm_region + m_avcu_sample_segment_offset;
    uint32_t horizontal_res;
    uint32_t vertical_res;
    uint32_t stream_type;
    ABR_STREAM_TYPE abr_stream_type;
    char abr_streams[ABR_STREAM_TYPE_MAX][10] = {"audio", "video", "subtitle"};
    uint32_t samples_copied;
    uint32_t total_length = 0U;
    uint32_t keyIdOffset;                    /* Offset to the location of the Key Id */
    uint32_t key_id_size;
    uint32_t keyIdLen;                       /* Length of Key Id */
    uint32_t initVectorOffset;               /* Offset to the location of the initialization vector */
    uint32_t initVectorLen;                  /* Length of initialization vector */
    uint32_t subSampleInfoOffset;            /* Offset to the location of the sub sample info table */
    uint32_t subSampleInfoLen = 0;           /* Length of sub-sample Info table */
    uint32_t offset = 0;
    uint32_t num_of_samples = 0;
    uint32_t clear_byte_count = 0;
    uint8_t is_last_packet_of_period = 0;
    AVCU_API_ENCRYPTION_SCHEME scheme_type;
    DIAG_DECLARE_FUNCTION("copy_samples_to_cm_device");

    DIAG_LOG_MIL2(gAvcuSegmentId, ("Copying %u samples to the contiguous memory device", nSamplesToCopy));

    if (!SYSTEM_STATUS_IS_OK(m_stream_mapper->find_subchannel_resolution(m_decoderChunkBitrate,
                                                         &horizontal_res,
                                                         &vertical_res)))
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("m_stream_mapper->find_subchannel_resolution failed"));
    }

    for (samples_copied = 0; samples_copied < nSamplesToCopy && !pes_lists_are_empty(); samples_copied++)
    {
        porting::list<PesData> * pes_list;
        SYSTEM_STATUS list_status = get_pes_list_by_pts(&pes_list);

        if (!SYSTEM_STATUS_IS_OK(list_status))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get PES list. We should not get this print, if any of the following peslist empty status FALSE. Pes list empty status[A=%u V=%u S=%u] ItsSize[A=%u V=%u S=%u]"
            ,m_pes_lists[ABR_STREAM_AUDIO].empty(),m_pes_lists[ABR_STREAM_VIDEO].empty(),m_pes_lists[ABR_STREAM_SUBTITLE].empty()
            ,m_pes_lists[ABR_STREAM_AUDIO].size(),m_pes_lists[ABR_STREAM_VIDEO].size(),m_pes_lists[ABR_STREAM_SUBTITLE].size()));
            break;
        }

        if (1 == is_last_packet_of_period)
        {
             DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: Last PES packet of one stream Received. So breaking the copy_samples."));
             break;
        }

        uint8_t *start_of_metadata = m_cm_region + m_avcu_metadata_segment_offset + (samples_copied * m_avcu_metadata_entry_length);
        uint32_t length = 0;

        PesData& pes_data = pes_list->front();

        // Check there is space to make the copy
        for(porting::vector<PesPortion>::const_iterator iter = pes_data.m_data.begin(); iter != pes_data.m_data.end(); ++iter)
        {
            total_length += iter->m_size;
        }

        if (total_length > m_avcu_sample_segment_length)
        {
            break;
        }

        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, segmentOffset = %u at start_of_metadata %d start_of_samples %d", samples_copied, m_avcu_sample_segment_offset,start_of_metadata,start_of_samples));

        /* Write the offset of the first byte of the sample in the buffer */
        porting::memcpy(start_of_metadata, &m_avcu_sample_segment_offset, sizeof(uint32_t));
        start_of_metadata += sizeof(uint32_t);

        /* Calculate the length of the sample we are writing */
        for(porting::vector<PesPortion>::const_iterator iter = pes_data.m_data.begin(); iter != pes_data.m_data.end(); ++iter)
        {
            porting::memcpy(start_of_samples, iter->m_data, iter->m_size);
            start_of_samples += iter->m_size;
            length += iter->m_size;

            // Decrement reference on the data now that it is delivered to CM
            del_reference(pes_data.m_streamType, iter->m_data, iter->m_size);
        }

        m_avcu_sample_segment_offset += length;

        /* Stick the length value into the CM region */
        porting::memcpy(start_of_metadata,  &length, sizeof(uint32_t));
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, length = %u start_of_metadata %d start_of_samples %d", samples_copied, length, start_of_metadata,start_of_samples));

        start_of_metadata += sizeof(uint32_t);

        // Time
        uint32_t time_of_frame = static_cast<uint32_t>(pes_data.m_pts/90);
        porting::memcpy(start_of_metadata, &time_of_frame, sizeof(uint32_t));
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, time_of_frame = %u start_of_metadata %d", samples_copied, time_of_frame, start_of_metadata));
        start_of_metadata += sizeof(uint32_t);

        // Time accuracy (0 if not)
        porting::memset(start_of_metadata, 1, sizeof(uint32_t));
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, accuracy = %u start_of_metadata %d", samples_copied, time_of_frame, start_of_metadata));
        start_of_metadata += sizeof(uint32_t);

        // Id of the stream
        porting::memcpy(start_of_metadata, &pes_data.m_stream_id, sizeof(uint32_t));
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, m_stream_id = %u start_of_metadata %d", samples_copied, pes_data.m_stream_id, start_of_metadata));
        start_of_metadata += sizeof(uint32_t);

        abr_stream_type = pes_data.m_streamType;
        switch(pes_data.m_streamType)
        {
            case ABR_STREAM_AUDIO:
                stream_type   = AVCU_API_STREAM_TYPE_AUDIO;
                break;
            case ABR_STREAM_VIDEO:
                stream_type = AVCU_API_STREAM_TYPE_VIDEO;
                break;
            case ABR_STREAM_SUBTITLE:
                stream_type = AVCU_API_STREAM_TYPE_SUBTITLE;
                break;
            default:
                stream_type = AVCU_API_STREAM_TYPE_UNDEF;
                break;
        }

        porting::memcpy(start_of_metadata, &stream_type, sizeof(uint32_t));
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, stream_type %d start_of_metadata %d", samples_copied,stream_type, start_of_metadata));
        start_of_metadata += sizeof(uint32_t);

        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, dummy duration start_of_metadata %d", samples_copied,start_of_metadata));
       //duration
        start_of_metadata += sizeof(uint32_t);

        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, dummy lang start_of_metadata %d", samples_copied, start_of_metadata));

        //Language
        start_of_metadata += (sizeof(uint8_t) * 4);
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u,start_of_metadata %d", samples_copied, start_of_metadata));

        //extra_data_dize
        porting::memset(start_of_metadata, 0, sizeof(uint32_t));

        /* 8byte uint64_t */
        if(pes_data.m_segmentStartTime != ABR_PTS_90_KHZ_UNDEFINED)
        {
            *(uint32_t *)start_of_metadata = sizeof(uint64_t);
        }

        start_of_metadata += sizeof(uint32_t);
        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, dummy extra data start_of_metadata %d", samples_copied, start_of_metadata));

        //num of samples
        if(pes_data.m_cencCount && !pes_data.m_cenc_data.empty()){
            num_of_samples = static_cast<uint32_t>(pes_data.m_cencCount);
            porting::memcpy(start_of_metadata, &num_of_samples, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);
            DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, num_of_samples %d start_of_metadata %d", samples_copied,num_of_samples, start_of_metadata));
        }else{
            //clear content
            DIAG_LOG_INFO(gAvcuSegmentId, ("ClearContent so set num_of_samples to 0"));
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);
        }

        //extra_data
        /* 8byte uint64_t */
        if(pes_data.m_segmentStartTime != ABR_PTS_90_KHZ_UNDEFINED)
        {
            porting::memcpy(start_of_metadata, &pes_data.m_segmentStartTime, sizeof(uint64_t));
        }
        start_of_metadata += (sizeof(uint8_t)*32);

        /* This added for debugging purpose.It will print only one time for every copy_sample call. */
        if((samples_copied == 0) || (nSamplesToCopy-1 == samples_copied))
        {
            DIAG_LOG_MIL2(gAvcuSegmentId, ("sample_id=%u samplelen=%u lastchunk=%u reqid=%u sid=%d st=%d abr_st=%s token=%d position=%u pts=%llu spt=%llu first_delivered_pts=%llu pos=%llu last_delivered_pts=%llu pos=%llu segstarttime=%llu cenc=%d num_of_samples=%d [periodLen = %u periodId = %.*s]" \
            ,samples_copied,length,pes_data.m_last_chunk_of_period,m_avcu_requested_id,pes_data.m_stream_id,stream_type,(abr_stream_type>=ABR_STREAM_AUDIO&&abr_stream_type<=ABR_STREAM_SUBTITLE)?abr_streams[abr_stream_type]:"invalid_streamtype"
            ,pes_data.m_token,time_of_frame,pes_data.m_pts,pes_data.m_presentationTime,m_first_delivered_pts
            ,m_first_delivered_pts/90ULL,m_last_delivered_pts,m_last_delivered_pts/90ULL
            ,pes_data.m_segmentStartTime,pes_data.m_cencCount,num_of_samples,pes_data.m_period_length,pes_data.m_period_length,pes_data.m_period_id));
        }

        switch(abr_stream_type)
        {
            case ABR_STREAM_VIDEO:
                {
                    porting::memcpy(start_of_metadata, &pes_data.m_stream_width, sizeof(uint32_t));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, horizontal_res %d data start_of_metadata %d", samples_copied, pes_data.m_stream_width, start_of_metadata));
                    start_of_metadata += sizeof(uint32_t);

                    porting::memcpy(start_of_metadata, &pes_data.m_stream_height, sizeof(uint32_t));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, vertical_res %d start_of_metadata %d", samples_copied, pes_data.m_stream_height, start_of_metadata));
                    start_of_metadata += sizeof(uint32_t);

                    porting::memcpy(start_of_metadata, &pes_data.m_stream_bitrate, sizeof(uint64_t));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, bitrate %d start_of_metadata %d", samples_copied, pes_data.m_stream_bitrate, start_of_metadata));

                    start_of_metadata += sizeof(uint64_t);
                }
                break;

            case ABR_STREAM_AUDIO:
                porting::memset(start_of_metadata, 0, sizeof(uint32_t) *2);
                start_of_metadata += (sizeof(uint32_t) * 2);
                porting::memset(start_of_metadata, 0, sizeof(uint64_t));
                start_of_metadata += (sizeof(uint64_t));
                break;

            case ABR_STREAM_SUBTITLE:
                porting::memset(start_of_metadata, 0, sizeof(uint32_t) *2);
                start_of_metadata += (sizeof(uint32_t) * 2);
                porting::memset(start_of_metadata, 0, sizeof(uint64_t));
                start_of_metadata += (sizeof(uint64_t));
                break;

            default:
                porting::memset(start_of_metadata, 0, sizeof(uint32_t) *2);
                start_of_metadata += (sizeof(uint32_t) * 2);
                porting::memset(start_of_metadata, 0, sizeof(uint64_t));
                start_of_metadata += (sizeof(uint64_t));
                break;
        }

        //period_id and period_length for dash playback
        if((pes_data.m_period_length > 0) && (pes_data.m_period_length <= AVCU_DASH_PERIOD_ID_SIZE))
        {
            porting::memcpy(start_of_metadata, &pes_data.m_period_id, pes_data.m_period_length);
            start_of_metadata += (sizeof(uint8_t)*AVCU_DASH_PERIOD_ID_SIZE);
            porting::memcpy(start_of_metadata, &pes_data.m_period_length, sizeof(uint32_t));
            DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, length = %u periodId=%.*s start_of_metadata %d", samples_copied, pes_data.m_period_length,pes_data.m_period_length,pes_data.m_period_id, start_of_metadata));
        }
        else
        {
            porting::memset(start_of_metadata, 0, AVCU_DASH_PERIOD_ID_SIZE);
            start_of_metadata += (sizeof(uint8_t)*AVCU_DASH_PERIOD_ID_SIZE);
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            DIAG_LOG_MIL2(gAvcuSegmentId, ("Copying sample_id = %u, PeriodLength is invalid : %d periodId=%.*s", samples_copied,pes_data.m_period_length,pes_data.m_period_length,pes_data.m_period_id));
        }
        start_of_metadata += sizeof(uint32_t);

        /*
        *   Some time ABR is not able to provide ABR_STREAM_INFO_LAST_OF_A_PERIOD flag for linear manifest,
        *   Due to this AVCU read does not break at last packet of period and MS gets mixed data from 2 periods.
        *   To overcome this read is getting break at every last packet of segment for linear.
        */
        if((pes_data.m_last_chunk_of_period == true) || ((get_asset_type() == ABR_ASSET_TYPE_LIVE) && (pes_data.m_stream_flags & ABR_STREAM_INFO_AT_END_OF_CHUNK)))
        {
            is_last_packet_of_period = 1;
            DIAG_LOG_MIL2(gAvcuSegmentId, ("Last %s PES packet received sid=%d ",(abr_stream_type>=ABR_STREAM_AUDIO&&abr_stream_type<=ABR_STREAM_SUBTITLE)?abr_streams[abr_stream_type]:"invalid_streamtype",pes_data.m_stream_id));
        }
        else
        {
            is_last_packet_of_period = 0;
        }

        porting::memcpy(start_of_metadata, &is_last_packet_of_period, sizeof(uint8_t));
        start_of_metadata += sizeof(uint8_t);
        start_of_metadata += sizeof(uint8_t); //unused variable.64bit Word aligned purpose we added this.
        start_of_metadata += sizeof(uint8_t); //unused variable.64bit Word aligned purpose we added this.
        start_of_metadata += sizeof(uint8_t); //unused variable.64bit Word aligned purpose we added this.

        porting::memset(start_of_metadata, 0, sizeof(AVCU_SecureSampleCMRegion*));
        start_of_metadata += (sizeof(AVCU_SecureSampleCMRegion*));

        porting::memset(start_of_metadata, 0, sizeof(AVCU_API_ENCRYPTION_SCHEME));

        DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, pes_data.m_cencCount %d",samples_copied, pes_data.m_cencCount));

        /* Number of samples in one PES data */
        if(pes_data.m_cencCount && !pes_data.m_cenc_data.empty())
        {
            if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_DASH)
            {
                scheme_type = AVCU_API_ENCRYPTION_SCHEME_AES_CTR;
            }
            else
            {
                scheme_type = AVCU_API_ENCRYPTION_SCHEME_NONE;
            }
            porting::memcpy(start_of_metadata, &scheme_type, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);
            DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, scheme_type %d",samples_copied, scheme_type));

            for(porting::vector<PesCencPortion>::const_iterator cenc_iter = pes_data.m_cenc_data.begin(); cenc_iter != pes_data.m_cenc_data.end(); ++cenc_iter)
            {
                //keyIdOffset
                keyIdOffset = m_avcu_sample_segment_offset + offset;
                porting::memcpy(start_of_metadata, &keyIdOffset, sizeof(uint32_t));

                /* key Id */
                key_id_size = 16;
                porting::memcpy(start_of_samples, cenc_iter->m_cenc_data->_keyId,key_id_size);
                start_of_samples += key_id_size;

                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, keyIdOffset %d start_of_metadata %d start_of_samples %d", samples_copied, keyIdOffset,start_of_metadata,start_of_samples));
                start_of_metadata += sizeof(uint32_t);

                // keyIdLen
                keyIdLen = key_id_size;
                porting::memcpy(start_of_metadata, &keyIdLen, sizeof(uint32_t));
                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, keyIdLen %d start_of_metadata %d", samples_copied, keyIdLen,start_of_metadata));
                start_of_metadata += sizeof(uint32_t);
                offset += key_id_size;

                //initVectorOffset
                initVectorOffset = m_avcu_sample_segment_offset + offset;
                porting::memcpy(start_of_metadata, &initVectorOffset, sizeof(uint32_t));
                /* copy the initVector */
                porting::memcpy(start_of_samples, cenc_iter->m_cenc_data->_iv,cenc_iter->m_cenc_data->_ivSize);
                 start_of_samples += cenc_iter->m_cenc_data->_ivSize;
                delete (cenc_iter->m_cenc_data->_iv);

                offset += cenc_iter->m_cenc_data->_ivSize;
                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, initVectorOffset %d start_of_metadata %d start_of_samples %d", samples_copied, initVectorOffset,start_of_metadata,start_of_samples));
                start_of_metadata += sizeof(uint32_t);
                // initVectorLen
                initVectorLen = cenc_iter->m_cenc_data->_ivSize;
                porting::memcpy(start_of_metadata, &initVectorLen, sizeof(uint32_t));
                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, initVectorLen %d start_of_metadata %d", samples_copied, initVectorLen,start_of_metadata));
                start_of_metadata += sizeof(uint32_t);

                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, _subsampleCount %d", samples_copied,cenc_iter->m_cenc_data->_subsampleCount));
                subSampleInfoOffset = m_avcu_sample_segment_offset + offset;
                subSampleInfoLen = 0;

                for(uint32_t iSubsampleNum= 0; iSubsampleNum< cenc_iter->m_cenc_data->_subsampleCount; iSubsampleNum++)
                {
                    clear_byte_count = (uint32_t)cenc_iter->m_cenc_data->subsamples[iSubsampleNum]._clearByteCount;
                    porting::memcpy(start_of_samples, &clear_byte_count,sizeof(uint32_t));
                    start_of_samples += sizeof(uint32_t);

                    DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, _clearByteCount %d start_of_samples %d", samples_copied, cenc_iter->m_cenc_data->subsamples[iSubsampleNum]._clearByteCount,start_of_samples));

                    porting::memcpy(start_of_samples, &cenc_iter->m_cenc_data->subsamples[iSubsampleNum]._encryptedByteCount,sizeof(uint32_t));
                    start_of_samples += sizeof(uint32_t);

                    DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, _encryptedByteCount %d start_of_samples %d", samples_copied, cenc_iter->m_cenc_data->subsamples[iSubsampleNum]._encryptedByteCount,start_of_samples));

                    subSampleInfoLen += sizeof(uint32_t) + sizeof(uint32_t);
                }
                delete (cenc_iter->m_cenc_data->subsamples);
                offset += subSampleInfoLen;

                porting::memcpy(start_of_metadata, &subSampleInfoOffset, sizeof(uint32_t));
                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, subSampleInfoOffset %d start_of_metadata %d start_of_samples %d", samples_copied, subSampleInfoOffset,start_of_metadata,start_of_samples));
                start_of_metadata += sizeof(uint32_t);

                /* copy the subSampleInfoLen */
                porting::memcpy(start_of_metadata, &subSampleInfoLen,sizeof(uint32_t));

                DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, subSampleInfoLen %d start_of_metadata %d", samples_copied, subSampleInfoLen,start_of_metadata));
                start_of_metadata += sizeof(uint32_t);

                delete (cenc_iter->m_cenc_data);
            }
        }
        else   /* Clear sample */
        {
            scheme_type = AVCU_API_ENCRYPTION_SCHEME_NONE;
            porting::memcpy(start_of_metadata, &scheme_type, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);
            DIAG_LOG_INFO(gAvcuSegmentId, ("Copying sample_id = %u, scheme_type %d",samples_copied, scheme_type));

            //KeyIdOffset
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);

            //keyIdLen
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);

            //initVectorOffset
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);

            //initVectorLen
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);

            //subSampleInfoOffset
            porting::memset(start_of_metadata, 0, sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);

            subSampleInfoLen = 0;
            porting::memcpy(start_of_metadata, &subSampleInfoLen,sizeof(uint32_t));
            start_of_metadata += sizeof(uint32_t);
         }

        // Update the last displayed PTS to the sample that has been delivered to AVCU
        // This may need to be made more intelligent to account for GOP ordering of
        // frames and AV sync
        set_last_delivered_pts(pes_data.m_pts);

        // This needs only for sync based new period stream selection
        if(pes_data.m_period_changed == true)
        {
            DIAG_LOG_MIL2(gAvcuSegmentId, ("multiperiod_dbg: Period_changed PesData Received here.[sid=%d token=%d pts=%llu position=%u pst=%llu segstarttime=%llu periodLen=%u,periodId=%.*s]"
            ,pes_data.m_stream_id,pes_data.m_token,pes_data.m_pts,pes_data.m_pts/90
            ,pes_data.m_presentationTime,pes_data.m_segmentStartTime,pes_data.m_period_length,pes_data.m_period_length,pes_data.m_period_id));

            /* Store new period ID in m_stream_selector via m_stream_mapper once period change happens */
            m_stream_mapper->store_period_id(pes_data.m_period_id,pes_data.m_period_length);

            m_stream_mapper->new_period_received();
        }
        pes_list->pop_front();
    }

    if (pes_lists_are_empty() && m_eof) {
        *status = AVCU_API_STREAM_STATUS_EOS;
    } else {
        *status = AVCU_API_STREAM_STATUS_OK;
    }

    DIAG_LOG_MIL2(gAvcuSegmentId, ("status=%d reqid=%u samples_copied=%u st=%d abr_st=%s m_eof=%u cm_region_size=%u start_cm_region=#%x start_sample=#%x s_offset=#%x smd_offset=#%x sample_len=%u md_len=%u req_sam=%u req_id=%u last_packet_of_period=%u first_delivered_pts=%llu pos=%llu last_delivered_pts=%llu pos=%llu num_of_samples=%d is_tmode=%u Pes list empty status [A=%u V=%u S=%u] Size[A=%u V=%u S=%u]" \
    ,*status,m_avcu_requested_id,samples_copied,stream_type,(abr_stream_type>=ABR_STREAM_AUDIO&&abr_stream_type<=ABR_STREAM_SUBTITLE)?abr_streams[abr_stream_type]:"invalid_streamtype"
    ,m_eof,m_cm_region_size,m_cm_region,start_of_samples,m_avcu_sample_segment_offset,m_avcu_metadata_segment_offset
    ,m_avcu_sample_segment_length,m_avcu_metadata_entry_length
    ,m_avcu_requested_samples,m_avcu_requested_id
    ,is_last_packet_of_period,m_first_delivered_pts,m_first_delivered_pts/90ULL
    ,m_last_delivered_pts,m_last_delivered_pts/90ULL,num_of_samples,m_playback_controller->is_trick_mode_active()
    ,m_pes_lists[ABR_STREAM_AUDIO].empty(),m_pes_lists[ABR_STREAM_VIDEO].empty(),m_pes_lists[ABR_STREAM_SUBTITLE].empty()
    ,m_pes_lists[ABR_STREAM_AUDIO].size(),m_pes_lists[ABR_STREAM_VIDEO].size(),m_pes_lists[ABR_STREAM_SUBTITLE].size()));
    return static_cast<int>(samples_copied);
}

#define N_NANOSECONDS_IN_MILLISECOND 1000000u
#define N_MILLISECONDS_IN_SECOND 1000u

void DataManager::set_last_delivered_pts(ABR_PTS_90_KHZ pts)
{
    SYSTEMUTIL_SYNC_timespec ts;

    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("set_last_delivered_pts");

    if (m_samples_delivery_start_time == 0)
    {
        if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_SYNC_GetTime(&ts)))
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("SYSTEMUTIL_SYNC_GetTime failed, status = 0x%08x", status));
        }
        else
        {
            m_samples_delivery_start_time = (ts.tv_sec * N_MILLISECONDS_IN_SECOND) + (ts.tv_nsec / N_NANOSECONDS_IN_MILLISECOND);
        }

        m_first_delivered_pts = pts;
    }

    //in case of trickmode (reverse and forward) pts value should be reported to calculate position from ABR
    if ((m_last_delivered_pts == ABR_PTS_90_KHZ_UNDEFINED) || m_playback_controller->is_trick_mode_active() == true)
    {
        m_last_delivered_pts = pts;
    }
}

enum ABR_ASSET_TYPE DataManager::get_asset_type(){
    DIAG_DECLARE_FUNCTION("get_asset_type");
    return m_asset_info._assetType;
}

ABR_PTS_90_KHZ DataManager::get_last_display_pts()
{
    SYSTEMUTIL_SYNC_timespec ts;
    uint32_t time_ms;
    ABR_PTS_90_KHZ pts;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("get_last_display_pts");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (m_http_mapper->get_http_manager(ABR_STREAM_VIDEO)->get_job_type() == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD)
    {
        // Convert position (ms) to PTS (90kHz ticks) by multiplying by 90
        m_last_displayed_pts = 90 * m_http_mapper->get_http_manager(ABR_STREAM_VIDEO)->get_last_request_segment_position();
    }
    else
    {
        if ((m_playback_controller->is_trick_mode_active() == false) && (m_get_last_displayed_pts_cb != NULL))
        {
            xint64_t pts_as_xint64 = i64zero;

            status = m_get_last_displayed_pts_cb(m_avcu_session, &pts_as_xint64);
            if (status != AVCU_API_STATUS_OK)
            {
                if (status != AVCU_API_STATUS_PTS_UNDEFINED)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Get last displayed PTS callback failed, status = 0x%08x", status));
                }

                m_last_displayed_pts = ABR_PTS_90_KHZ_UNDEFINED;
            }
            else
            {
                m_last_displayed_pts = static_cast<ABR_PTS_90_KHZ>(AVCU_COMMON_XINT64_TO_INT64(pts_as_xint64));
            }
        }
        else
        {
            if (m_playback_controller->is_trick_mode_active() || pes_lists_are_empty() )
            {
                /* PTS interpolation should be disabled when trick mode is enabled
                 * or when there is no data left in the PES Lists.
                 */
                m_last_displayed_pts = m_last_delivered_pts;
            }
            else if (m_samples_delivery_start_time == 0)
            {
                /* Ether nothing has been delivered yet or the system failed to store time during first sample delivery.
                 *
                 * All we can do is to return last delivered PTS, as last displayed PTS.
                 */
                m_last_displayed_pts = m_last_delivered_pts;
            }
            else
            {
                if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_SYNC_GetTime(&ts)))
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("SYSTEMUTIL_SYNC_GetTime failed, status = 0x%08x", status));

                    /* Failed to get current time. It is imposible to interpolate current PTS value, so restart PTS interpolation.
                    */
                    reset_pts_interpolation();
                }
                else
                {
                    time_ms = (ts.tv_sec * N_MILLISECONDS_IN_SECOND) + (ts.tv_nsec / N_NANOSECONDS_IN_MILLISECOND);

                    if ((m_samples_delivery_start_time > time_ms) ||
                            (time_ms - m_samples_delivery_start_time < m_time_diff_ms))
                    {
                        /* Clock has been moved backwards. It is imposible to interpolate PTS, so restart PTS interpolation.
                        */
                        reset_pts_interpolation();
                    }
                    else
                    {
                        m_time_diff_ms = time_ms - m_samples_delivery_start_time;

                        pts = m_first_delivered_pts + (static_cast<ABR_PTS_90_KHZ>(m_time_diff_ms) * 90);

                        if ((m_last_displayed_pts == ABR_PTS_90_KHZ_UNDEFINED) || (pts >= m_last_displayed_pts))
                        {
                            if (pts > m_last_delivered_pts)
                            {
                                // Restart PTS interpolation, in case more data comes in (we don't want
                                // to end up jumping our PTS in this case).
                                reset_pts_interpolation();
                            }
                            else
                            {
                                m_last_displayed_pts = pts;
                            }
                        }
                        else
                        {
                            // Last displayed PTS is greater than interpolated value, probably
                            // due to pes lists emptying.
                            // Reset interpolation so that we start afresh with good data.
                            reset_pts_interpolation();
                        }
                    }
                }
            }
        }
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
    return m_last_displayed_pts;
}

bool DataManager::pes_lists_are_empty()
{
    DIAG_DECLARE_FUNCTION("pes_lists_are_empty");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    bool are_empty;

    if (m_playback_controller->is_trick_mode_active())
    {
        are_empty = m_pes_lists[ABR_STREAM_VIDEO].empty();
    }
    else
    {
        are_empty = m_pes_lists[ABR_STREAM_AUDIO].empty() &&
                    m_pes_lists[ABR_STREAM_VIDEO].empty() &&
                    m_pes_lists[ABR_STREAM_SUBTITLE].empty();
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, are_empty);
    return are_empty;
}

bool DataManager::has_enough_samples()
{
    DIAG_DECLARE_FUNCTION("has_enough_samples");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    bool has_enough = false;

    if (m_avcu_requested_samples > 0)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("m_eof %u trickmode_or_ready with data %u ",
                          m_eof, ((m_playback_controller->is_trick_mode_active() || m_delivery_ready) && !pes_lists_are_empty())));
        if (m_eof ||
           ((m_playback_controller->is_trick_mode_active() || m_delivery_ready) && !pes_lists_are_empty()) )
        {
            has_enough = true;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, has_enough);
    return has_enough;
}

void DataManager::handle_cancel_request_callback(AVCU_API_SESSION_EVENT event)
{
    DIAG_DECLARE_FUNCTION("handle_cancel_request_callback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_INFO(gAvcuSegmentId, ("event: 0x%x, requestId: %u", event.eventType, event.payload.requestSamples.requestId));
    if (event.eventType == AVCU_API_SESSION_EVENT_TYPE_CANCEL_SAMPLES_REQUEST)
    {
        Utils::Lock::ScopedLock lock(m_avcu_request_mutex);
        m_worker_controller->handle_cancel_request(event);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::reset_multiperiod_metadata(void)
{
    DIAG_DECLARE_FUNCTION("reset_multiperiod_metadata");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_MIL(gAvcuSegmentId, ("resetting Period metadata : m_period_changed %d",m_period_changed));
    m_period_length[ABR_STREAM_VIDEO] = 0;
    m_period_length[ABR_STREAM_AUDIO] = 0;
    m_period_length[ABR_STREAM_SUBTITLE] = 0;
    m_last_period_id_length = 0;
    m_period_changed = false;

    m_last_chunk_of_period[ABR_STREAM_VIDEO] = false;
    m_last_chunk_of_period[ABR_STREAM_AUDIO] = false;
    m_last_chunk_of_period[ABR_STREAM_SUBTITLE] = false;

    memset(m_last_period_id, 0, AVCU_DASH_PERIOD_ID_SIZE);
    memset(m_period_id[ABR_STREAM_VIDEO], 0, AVCU_DASH_PERIOD_ID_SIZE);
    memset(m_period_id[ABR_STREAM_AUDIO], 0, AVCU_DASH_PERIOD_ID_SIZE);
    memset(m_period_id[ABR_STREAM_SUBTITLE], 0, AVCU_DASH_PERIOD_ID_SIZE);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::handle_data_callback(AVCU_API_SESSION_EVENT event)
{
    DIAG_DECLARE_FUNCTION("handle_data_callback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_INFO(gAvcuSegmentId, ("event: 0x%x, requestId: %u", event.eventType, event.payload.requestSamples.requestId));
    if (event.eventType == AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES)
    {
        Utils::Lock::ScopedLock lock(m_avcu_request_mutex);

        // If playback is not ready we ask the stream mapper to set the
        // URL and post our data request to the worker thread.
        if (false == m_playback_ready)
        {
            m_worker_controller->handle_pending_data_request(event);
        }
        // If playback is ready but we've either not seen an I-frame (in trick modes)
        // or we've not seen the end of the first chunk (in x1) then we post our
        // data request to the worker thread
        else if ( (m_playback_controller->is_trick_mode_active() && !m_iframe_ready) ||
                  (!m_playback_controller->is_trick_mode_active() && !m_delivery_ready) )
        {
            m_worker_controller->handle_pending_data_request(event);
        }
        else
        {
            if (m_playback_controller->is_trick_mode_active())
            {
                m_avcu_requested_samples = 1;
            }
            else
            {
                m_avcu_requested_samples = event.payload.requestSamples.numSamples;
            }

            m_avcu_sample_segment_offset   = event.payload.requestSamples.payload.V1.sampleSegmentOffset;
            m_avcu_sample_segment_length   = event.payload.requestSamples.payload.V1.sampleSegmentLength;
            m_avcu_metadata_segment_offset = event.payload.requestSamples.payload.V1.metadataSegmentOffset;
            m_avcu_metadata_entry_length   = event.payload.requestSamples.payload.V1.metadataEntryLength;
            m_avcu_requested_id            = event.payload.requestSamples.requestId;

            if (has_enough_samples())
            {
                AVCU_API_STREAM_STATUS status = AVCU_API_STREAM_STATUS_FAILURE;
                uint32_t samples_copied = static_cast<uint32_t>(copy_samples_to_cm_device(m_avcu_requested_samples, &status));

                if(!SYSTEM_STATUS_IS_OK(m_worker_controller->sendSamplesToAVCU(m_avcu_session,
                                samples_copied,
                                m_avcu_requested_id,
                                status,
                                this)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("sendSamplesToAVCU failed"));
                }

                m_avcu_requested_samples = 0u;
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::reset_pts_interpolation()
{
    m_samples_delivery_start_time = 0u;

    m_first_delivered_pts = 0;
    m_last_delivered_pts  = ABR_PTS_90_KHZ_UNDEFINED;
    m_last_displayed_pts  = ABR_PTS_90_KHZ_UNDEFINED;
    m_time_diff_ms = 0;
}

void DataManager::handle_seek()
{
    DIAG_DECLARE_FUNCTION("handle_seek");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    /* Clear any end of stream flags on a seek.
     */
    m_eof = false;

    /* ABR doesn't seek to middle of segment.
     * So let's cache last video to skip
     */
    if(m_last_displayed_pts != ABR_PTS_90_KHZ_UNDEFINED)
    {
        m_cache_last_displayed_pts = m_last_displayed_pts;
    }

    /* Reset bitmap to none skipped */
    m_skipped_streams = 0;
    /* Restart last displayed PTS interpolation.
     */
    reset_pts_interpolation();

    if(g_avcu_diagnostics.hls_type == AVCU_API_HLS_TYPE_TS)
    {
        /* In case of HLS-TS, set the flag to allow the PES data to be be copied to heap
         * from the circular buffer as soon as the data is delivered by ABR via handle_pes
         * after seek is completed .This is to initiate faster delivery of data to MS
         */
        m_delivery_ready = true;
    }
    else
    {
        // Reset the delivery ready flag, so that we wait for
        m_delivery_ready = false;
    }


    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::update_speed(int32_t speed)
{
    /* Reset bitmap to none skipped
     * Ideally mark to skip in seek should suffice.
     * Just in case if frames get delivered b/w seek and speed
     */
    m_skipped_streams = 0;

    /* Restart last displayed PTS interpolation.
     */
    reset_pts_interpolation();
    // Reset the delivery ready flag, so that we wait for
    // sufficient data after the speed change
    m_delivery_ready = false;
}

uint32_t DataManager::get_asset_duration_ms()
{
    Utils::Lock::ScopedLock lock(m_asset_info_mutex);
    return m_asset_info._assetDurationMs;
}

void DataManager::get_period_type(ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo, bool &is_content)
{
    DIAG_DECLARE_FUNCTION("get_period_type");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if(periodTransitionInfo != NULL && periodTransitionInfo->_periodId != NULL && periodTransitionInfo->_periodIdLength > 0 )
    {
        DIAG_LOG_MIL(gAvcuSegmentId, (" Period_Id to check: '%.*s' ", (int) periodTransitionInfo->_periodIdLength, periodTransitionInfo->_periodId));
    }
    else{
        DIAG_LOG_MIL(gAvcuSegmentId, (" Period_Id is null or Length is 0"));
        return;
    }

    porting::vector<AdPeriods>::const_iterator it;
    for(it = m_adPeriods.begin(); it<m_adPeriods.end(); ++it){
        if( 0 == memcmp(it->m_period_id,periodTransitionInfo->_periodId,periodTransitionInfo->_periodIdLength))
        {
            is_content = false;
            break;
        }
        DIAG_LOG_MIL(gAvcuSegmentId, (" Ad Period ID from list : '%.*s'", (int) it->m_length, it->m_period_id));
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::handle_period_transition_for_trickmode(ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo){
    DIAG_DECLARE_FUNCTION("handle_period_transition_for_trickmode");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    //default values
    bool is_content = true;
    periodTransitionInfo->_periodHandling = ABR_PERIOD_TRANSITION_CONTINUE;

    //skip required only in case of trick play forward/rewind
    if(m_playback_controller->get_speed()!= 1000 && m_playback_controller->get_speed()!= 0){
        get_period_type(periodTransitionInfo,is_content);

        DIAG_LOG_MIL(gAvcuSegmentId, ("get_period_type is_content = %s", (is_content ? "True" : "False" )));

        if (is_content == false) {
            periodTransitionInfo->_periodHandling = ABR_PERIOD_TRANSITION_SKIP;
            DIAG_LOG_MIL(gAvcuSegmentId, ("Skip Ad period during Trickplay"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

void DataManager::copy_period_id_data(unsigned char *periodId,unsigned int periodIdLength){
    DIAG_DECLARE_FUNCTION("copy_period_id_data");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    porting::vector<AdPeriods>::const_iterator it;
    bool is_saved = false;

    // if period id is unique and not already stored then store it
    for(it = m_adPeriods.begin(); it<m_adPeriods.end(); ++it){
        if( 0 == memcmp(it->m_period_id,periodId,periodIdLength)){
            is_saved = true;
            break;
        }
    }

    // use constructor for allocation but allocated memory need to be freed from data_manager destructor.
    if(!is_saved){
        m_adPeriods.push_back(AdPeriods(periodId, static_cast<int>(periodIdLength)));
    }
}
