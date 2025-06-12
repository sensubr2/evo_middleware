#ifndef ABR_WRAPPER_DM_H__
#define ABR_WRAPPER_DM_H__ 1



#include "ABR.h"
#include "avcu_api.h"
#include "avcu_mem.h"
#include "abr_wrapper_api.h"

#include "abr_wrapper_stream_mapper.hpp"
#include "abr_wrapper_playback_controller.hpp"
#include "abr_wrapper_worker_controller.hpp"
#include "abr_wrapper_http_mapper.hpp"
#include "abr_wrapper_utils.hpp"

#include "avcu_common_porting_stl.h"
#include "list"

/* constant definition */
#define MAX_KEY_ID_LENGTH       (16)

/* max segment length (10sec) * secs_in_milli(1000) * pts_in_milli(90) */
#define MAX_SEG_IN_PTS      900000

/* maximum timeshift size in seconds */
#define TIME_SHIFT_SIZE_IN_SEC  (300)

/* invalid presentation time */
#define INVALID_PRESENTATION_TIME  static_cast<uint64_t>(-1)

using namespace avcu;

namespace AbrWrapper
{
    class DataManager : public AVCUAllocation {
        public:
            DataManager(uint32_t            avcu_session,
                        StreamMapper       *p_stream_mapper,
                        PlaybackController *p_playback_controller,
                        uint32_t            cm_region_size,
                        uint8_t            *p_cm_region,
                        HttpMapper         *p_http_mapper,
                        WorkerController   *p_worker_controller);

            ~DataManager();

            // ABR Session callbacks
            ABR_PTS_90_KHZ  get_last_display_pts();
            uint64_t        get_program_date_time();
            int        get_offset_within_chunk_in_ms();
            void            set_last_delivered_pts(ABR_PTS_90_KHZ pts);
            void            start_of_chunk(const ABR_CHUNK_INFO* const chunkInfo);
            void            flush_chunk_tokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);
            bool            should_skip(ABR_PTS_90_KHZ pts,ABR_STREAM_TYPE stream_type);

            #ifdef ABR_USE_STREAM_FLAGS
            void            handle_pes(const ABR_PES* const pes, const unsigned int streamFlags);
            #else
            void            handle_pes(const ABR_PES* const pes);
            #endif
            void            handle_streaming_ready();
            void            handle_eof();
            void            handle_statistics(const ABR_FEEDBACK_DETAIL  *const feedback);
            int             copy_samples_to_cm_device(uint32_t nSamplesToCopy, AVCU_API_STREAM_STATUS *status);
            bool            is_abr_pes_empty(const ABR_PES* const pes);
            bool            has_enough_samples();
            bool            is_within_buffer_scope(uint32_t stream_id, const uint8_t* const addr);
            bool            is_within_buffer_scope(ABR_STREAM_TYPE stream_type, const uint8_t* const addr);

            HttpManager*    find_http_manager(uint32_t stream_id);
            void            add_reference(const ABR_PES* const pes);
            void            add_reference(const ABR_PES* const pes,ABR_STREAM_TYPE stream_type);
            void            del_reference(uint32_t stream_id, const unsigned char * data, size_t range);
            void            del_reference(ABR_STREAM_TYPE stream_type, const unsigned char * data, size_t range);

            void            register_statistics_listener(AVCU_ABR_WRAPPER_API_StatisticsListener listener);
            void            register_get_last_displayed_pts_cb(AVCU_ABR_WRAPPER_API_GetLastDisplayedPts callback);

            // AVCU Session callback
            void            handle_data_callback(AVCU_API_SESSION_EVENT event);

            // AVCU Session callback to cancel the request
            void            handle_cancel_request_callback(AVCU_API_SESSION_EVENT event);

            // Reset multi period data
            void reset_multiperiod_metadata(void);

            // RenderData callback - called by the ABR library during trick-mode
            // when it is time to render the next frame.
            void            render_data(const enum ABR_RENDER_TYPE renderType);

            void clear_samples_requests(void) {
                Utils::Lock::ScopedLock lock(m_avcu_request_mutex);
                m_avcu_requested_samples = 0;
            }

            void copy_abr_daterange_info(const ABR_DATE_RANGE_INFO *dateRangeInfo, unsigned long dateRangeCount, unsigned long msFromStart, AVCU_API_EVENTSTREAM_INFO *eventStreamInfo);
            void free_avcu_eventstream(AVCU_API_EVENTSTREAM_INFO* eventStream);
#ifdef ENABLE_THUMBNAIL_SCRUBBING
            void free_avcu_iframe_segment_info(AVCU_API_IFRAME_INFO* iframeInfo);
            void copy_abr_iframe_segment_info(const ABR_ASSET_INFO *asset_info, AVCU_API_IFRAME_INFO *iframeInfo);
#endif

            /**
             * @brief Register a callback function to receive asset info when
             *        updated by the ABR library.
             */
            void            register_asset_info_listener(AVCU_ABR_WRAPPER_API_AssetInfoListener listener);

            /**
             * @brief Store ABR_ASSET_INFO received from ABR library and forward to
             *        any registered listener.
             */
            void            handle_asset_info(const ABR_ASSET_INFO *asset_info);

            /**
             * @brief Return the length of the current asset in milliseconds.
             */
            uint32_t        get_asset_duration_ms();

            /**
             * @brief Returns the current observed bandwidth
             */
            uint32_t get_observed_bitrate() { return (m_observedBitrate); }

            /* Based in period id value return period is advertisement or actual content
            * (in) periodTransitionInfo - period id and length of the same
            * (out) is_content - [true/false] based in period id info
            */
            void get_period_type(ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo,bool &is_content);

            /* Store period id recieved for advertisement period
            *  (in) periodId and periodIdLength
            */
            void copy_period_id_data(unsigned char *periodId,unsigned int periodIdLength);

            /* Based on period type adv or content decide if ABR to skip download of the period.
            * In case of trickmode skip adv period download by updating ABR.
            * (in/out)-periodTransitionInfo
            */
            void handle_period_transition_for_trickmode(ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo);

            /**
             * @brief Handle seek.
             */
            void            handle_seek();

            /**
             * @brief Notification from worker thread that playback is ready to start.
             */
            void            handle_playback_ready();

            /**
             * @brief Notification from worker thread that an I-frame is ready for display
             */
            void            handle_iframe_ready();

            /**
             * @brief Notification from worker thread that an I-frame is NOT ready for display
             */
            void            handle_iframe_notready();

            /**
             * @brief Notification from ABR that the end of a chunk has been delivered
             *
             * Used to gate starting delivery of data to AVCU
             */
            void            handle_end_of_chunk();

            /**
             * @brief Notification from worker thread that delivery is ready to start
             */
            void            handle_delivery_ready();

            /**
             * @brief Handle a change of playback speed.
             */
            void            update_speed(int32_t speed);

            /**
             * @brief Register a callback function to receive end of asset info notification
             * when notified by the ABR library.
             */
            void            register_download_eof_listener(AVCU_ABR_WRAPPER_API_DownloadEofListener listener);

            /**
             * @brief Handle notification of PES data from the ABR client when the wrapper
             * session is in "Download" mode - this will mean that the PES data is ignored
             * by the DataManager, with only the last delivered PTS value being stored
             * for return whrn last displayed PTS is queried.
             */
            void            handle_pes_for_download(const ABR_PES* const pes);

            enum ABR_ASSET_TYPE get_asset_type();

        private:

            struct PesPortion {
                    const unsigned char *m_data;
                    unsigned int m_size;
                    bool m_free_needed;
                    PesPortion (ABR_TS_PACKET_PAYLOAD_PORTION portion, bool deep_copy) : m_data(portion._data), m_size(portion._dataLength), m_free_needed(false) {
                        if (deep_copy) {
                            unsigned char *buffer;
                            if (NULL != (buffer = new unsigned char [m_size])) {
                                (void) memcpy(buffer, portion._data, m_size);
                                m_data = buffer;
                            }
                            else {
                                m_data = NULL;
                                m_size = 0u;
                            }
                            m_free_needed = (m_data != NULL) ? true : false;
                        }
                    }

                     PesPortion(const PesPortion& object) : m_data(object.m_data),  m_size(object.m_size), m_free_needed(false) {
                         if (object.m_free_needed) {
                             unsigned char *buffer;
                             if (NULL != (buffer = new unsigned char [m_size])) {
                                 (void) memcpy(buffer, object.m_data, m_size);
                                 m_data = buffer;
                             }
                             else {
                                 m_data = NULL;
                                 m_size = 0u;
                             }
                             m_free_needed = (m_data != NULL) ? true : false;
                         }
                     }

                    ~PesPortion() {
                        if (m_free_needed) {
                            delete[] m_data;
                        }
                    }
            };

            struct PesCencPortion {
                     ABR_CENC *m_cenc_data;
                     unsigned int m_cenc_size;
                     bool m_free_needed;
                      PesCencPortion (ABR_CENC object) :m_cenc_data(&object) , m_cenc_size(( sizeof(ABR_CENC))), m_free_needed(false) {
                            uint32_t i;
                            uint32_t subsample_count;
                            if (NULL != (m_cenc_data = new ABR_CENC [1])) {
                                m_cenc_data->_flags = object._flags;
                                memcpy((unsigned char*)m_cenc_data->_keyId,(char*)object._keyId,MAX_KEY_ID_LENGTH);
                                m_cenc_data->_ivSize = object._ivSize;
                                if(NULL != (m_cenc_data->_iv = new unsigned char [( sizeof(unsigned char)) * (object._ivSize)]))
                                {
                                    memcpy((char*)m_cenc_data->_iv,(char*)object._iv,object._ivSize);
                                }
                                subsample_count = object._subsampleCount;
                                m_cenc_data->_subsampleCount = object._subsampleCount;
                                if (NULL != (m_cenc_data->subsamples = new ABR_CENC::SubSample [(subsample_count)])) {
                                    for(i = 0; i < object._subsampleCount; i++)
                                    {
                                        m_cenc_data->subsamples[i]._clearByteCount = object.subsamples[i]._clearByteCount;
                                        m_cenc_data->subsamples[i]._encryptedByteCount = object.subsamples[i]._encryptedByteCount;
                                    }
                                }
                            }
                      }
                     ~PesCencPortion() {
                }
             };

            struct PesData {
#ifdef ABR_USE_STREAM_FLAGS
                PesData(ABR_CHUNK_TOKEN                token,
                        uint32_t                       stream_id,
                        ABR_PTS_90_KHZ                 pts,
                        const ABR_TS_PACKET_PAYLOAD_PORTION * const p_data,
                        unsigned long                  data_count,
                        unsigned long cencCount,
                        ABR_CENC* cenc,
                        uint64_t                       segmentStartTime,
                        uint64_t                       stream_bitrate,
                        uint32_t                       stream_width,
                        uint32_t                       stream_height,
                        uint64_t                       segmentPresTime,
                        uint8_t                        *period_id,
                        uint32_t                       period_length,
                        bool                           period_changed,
                        bool                           last_chunk_of_period,
                        unsigned int                   streamFlags,
                        DataManager                    *parent,
                        ABR_STREAM_TYPE streamType) :
                        m_token(token), m_stream_id(stream_id), m_pts(pts),m_cencCount(cencCount), m_segmentStartTime(segmentStartTime), m_stream_bitrate(stream_bitrate), m_stream_width(stream_width), m_stream_height(stream_height),m_presentationTime(segmentPresTime),m_period_length(period_length),m_period_changed(period_changed),m_last_chunk_of_period(last_chunk_of_period),m_stream_flags(streamFlags),m_streamType(streamType)
#else
                PesData(ABR_CHUNK_TOKEN                token,
                        uint32_t                       stream_id,
                        ABR_PTS_90_KHZ                 pts,
                        const ABR_TS_PACKET_PAYLOAD_PORTION * const p_data,
                        unsigned long                  data_count,
                        unsigned long cencCount,
                        ABR_CENC* cenc,
                        uint64_t                       segmentStartTime,
                        uint64_t                       stream_bitrate,
                        uint32_t                       stream_width,
                        uint32_t                       stream_height,
                        uint64_t                       segmentPresTime,
                        uint8_t                        *period_id,
                        uint32_t                       period_length,
                        bool                           period_changed,
                        bool                           last_chunk_of_period,
                        DataManager                    *parent,
                        ABR_STREAM_TYPE streamType) :
                        m_token(token), m_stream_id(stream_id), m_pts(pts),m_cencCount(cencCount), m_segmentStartTime(segmentStartTime), m_stream_bitrate(stream_bitrate), m_stream_width(stream_width), m_stream_height(stream_height),m_presentationTime(segmentPresTime),m_period_length(period_length),m_period_changed(period_changed),m_last_chunk_of_period(last_chunk_of_period),m_streamType(streamType)
#endif
                {
                    bool is_clone_needed;
                    unsigned char null_keyId[MAX_KEY_ID_LENGTH];

                    memset(null_keyId,0,MAX_KEY_ID_LENGTH);
                    memset(m_period_id,0,AVCU_DASH_PERIOD_ID_SIZE );
                    memcpy(m_period_id,period_id,period_length);
                    for (uint32_t i = 0; i < data_count; i++)
                    {
                        is_clone_needed = ! parent->is_within_buffer_scope(streamType, p_data[i]._data);

                        m_data.push_back(PesPortion(p_data[i], is_clone_needed));
                    }
                    /* For Clear samples no need to add the CENC data */
                    for (uint32_t indx = 0; indx < cencCount; indx++)
                    {
                        if(memcmp((const char*)cenc[indx]._keyId,(const char*)null_keyId,MAX_KEY_ID_LENGTH) != 0U)
                        {
                            m_cenc_data.push_back(PesCencPortion(cenc[indx]));
                        }
                    }
                    m_iframe_ready = false;
                }
                ~PesData() {
                     m_data.clear();
                     m_cenc_subsample.clear();
                     m_cenc_data.clear();
                }

                ABR_CHUNK_TOKEN         m_token;
                uint32_t                m_stream_id;
                ABR_PTS_90_KHZ          m_pts;
                uint64_t                m_segmentStartTime;
                uint64_t                m_stream_bitrate;
                uint32_t                m_stream_width;
                uint32_t                m_stream_height;
                uint64_t                m_presentationTime;
                uint8_t                 m_period_id[AVCU_DASH_PERIOD_ID_SIZE];
                uint32_t                m_period_length;
                porting::vector<PesPortion> m_data;
                unsigned long m_cencCount;
                porting::vector<ABR_CENC::SubSample> m_cenc_subsample;
                porting::vector<PesCencPortion> m_cenc_data;
                /** Set to true when the ABR library indicates that it is time
                 *  to render the I-frame in this PesData instance.  This member
                 *  is only valid when I-frame trick mode is active.
                 */
                bool                    m_iframe_ready;
                bool                    m_last_chunk_of_period;
                bool                    m_period_changed;
                unsigned int            m_stream_flags; /* stream flags associated with every chunk */
                ABR_STREAM_TYPE         m_streamType;
                inline bool operator <(const PesData& other) const
                {
                    return (m_pts < other.m_pts);
                }
            };

            struct AdPeriods{
                unsigned char* m_period_id;
                int m_length ;

                AdPeriods(unsigned char* period_id, int length):m_period_id(period_id),m_length(length)
                {
                    m_period_id = new unsigned char [m_length];
                    if(m_period_id != NULL){
                         (void) memcpy(m_period_id, period_id, m_length);
                    }
                    else {
                        m_period_id = NULL;
                        m_length = 0;
                    }
                }
                ~AdPeriods(){
                    DIAG_LOG_MIL(gAvcuSegmentId, ("destructor"));
                    //Cant free memory until connection is running it will be done from ~DataManager();
                }
            };

            porting::vector<AdPeriods> m_adPeriods;

            /**
             * @brief Checks if all of the video, audio and subtitle PES lists are empty.
             */
            bool                       pes_lists_are_empty();

            /**
             * @brief Get a pointer to the PES list whose front element has the lowest PTS.
             */
             porting::list<DataManager::PesData>* leading_pes_list(porting::list<PesData> *lhs,
                                                                   porting::list<PesData> *rhs,
                                                                   int64_t lhs_margin,
                                                                   int64_t rhs_margin
#if (DIAG_DEBUG_LEVEL >= 3) || defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF) // MIL
                                                                   ,
                                                                   const porting::string& lhs_id,
                                                                   const porting::string& rhs_id
#endif
                                                                   );

            /**
             * @brief Get a pointer to the PES list whose front element has the lowest PTS.
             */
            SYSTEM_STATUS              get_pes_list_by_pts(porting::list<PesData>** pes_list);

            /**
             * @brief Flush all chunks with a particular token value.
             *
             * Called by ABR library on change of speed or position to clear the queue
             * of delivered data.
             */
            void                       flush_chunk_tokens(ABR_STREAM_TYPE type, ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);

            /**
             * @brief Reset the tracking and interpolation of the delivered pts value.
             *
             * Called when the speed or position is changed so that we keep giving an
             * accurate(ish) pts value back to ABR library.
             */
            void                       reset_pts_interpolation();

            uint32_t                   m_avcu_session;
            uint32_t                   m_avcu_requested_id;
            uint32_t                   m_avcu_requested_samples;
            uint32_t                   m_avcu_sample_segment_offset;
            uint32_t                   m_avcu_sample_segment_length;
            uint32_t                   m_avcu_metadata_segment_offset;
            uint32_t                   m_avcu_metadata_entry_length;
            StreamMapper              *m_stream_mapper;
            PlaybackController        *m_playback_controller;
            HttpMapper                *m_http_mapper;

            //Contiguous memory region
            uint32_t                   m_cm_region_size;
            uint8_t                   *m_cm_region;
            uint32_t                   m_samples_delivery_start_time;
            uint32_t                   m_time_diff_ms;
            ABR_PTS_90_KHZ             m_first_delivered_pts;
            ABR_PTS_90_KHZ             m_last_delivered_pts;
            ABR_PTS_90_KHZ             m_last_displayed_pts;
            ABR_PTS_90_KHZ             m_cache_last_displayed_pts;
            uint32_t                   m_skipped_streams;
            ABR_CHUNK_TOKEN            m_token;
            bool                       m_eof;
            bool                       m_playback_ready;
            bool                       m_iframe_ready;
            bool                       m_delivery_ready;
            bool                       m_last_chunk_of_period[ABR_STREAM_TYPE_MAX];
            bool                       m_period_changed;
            bool                       m_start_chunk_received;
            uint32_t                   m_decoderChunkBitrate;
            uint64_t                   m_segmentStartTime[ABR_STREAM_TYPE_MAX];
            uint64_t                   m_stream_bitrate[ABR_STREAM_TYPE_MAX];
            uint32_t                   m_stream_width[ABR_STREAM_TYPE_MAX];
            uint32_t                   m_stream_height[ABR_STREAM_TYPE_MAX];
            uint64_t                   m_segmentPresentationTime[ABR_STREAM_TYPE_MAX];
            uint64_t                   m_segmentFirstPTS[ABR_STREAM_TYPE_MAX];
            uint8_t                    m_period_id[ABR_STREAM_TYPE_MAX][AVCU_DASH_PERIOD_ID_SIZE];
            uint32_t                   m_period_length[ABR_STREAM_TYPE_MAX];
            uint8_t                    m_last_period_id[AVCU_DASH_PERIOD_ID_SIZE];
            uint32_t                   m_last_period_id_length;
            uint32_t                   m_observedBitrate;
            AVCU_ABR_WRAPPER_API_StatisticsListener m_stats_listener;
            AVCU_ABR_WRAPPER_API_GetLastDisplayedPts  m_get_last_displayed_pts_cb;

            WorkerController          *m_worker_controller;
            porting::map<ABR_STREAM_TYPE, porting::list<PesData> > m_pes_lists;
            Utils::Lock               m_avcu_request_mutex;
            bool m_prev_audio_chunk_completed;      /* Flag to monitor the audio chunk completed notification */
            bool m_prev_video_chunk_completed;      /* Flag to monitor the video chunk completed notification */

            /* Asset Info */
            Utils::Lock                            m_asset_info_mutex;    /* Mutex to protect access to m_asset_info */
            ABR_ASSET_INFO                         m_asset_info;          /* Copy of the latest asset info received from the ABR library */
            AVCU_ABR_WRAPPER_API_AssetInfoListener m_asset_info_listener; /* Callback function to receive updates to asset info */

            AVCU_ABR_WRAPPER_API_DownloadEofListener m_download_eof_listener; /* Callback function to receive notification of EOF for DASH DOWNLOAD sessions */
    };

};
#endif
