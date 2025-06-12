#ifndef ABR_WRAPPER_SESSION_H_
#define ABR_WRAPPER_SESSION_H_
#include "abr_wrapper_circular_buffer.hpp"
#include "abr_wrapper_http_request_scheduler.hpp"
#include "abr_wrapper_http_manager.hpp"
#include "abr_wrapper_dm.hpp"
#include "abr_wrapper_playback_controller.hpp"
#include "abr_wrapper_stream_selector.hpp"
#include "abr_wrapper_pre_processor.hpp"
#include "abr_wrapper_EVPDecrypter_worker.hpp"
#include "abr_wrapper_cache_manager.hpp"
#include CACHE_FILE_SYSTEM_IMPL_H

#include "ABR.h"


// (Maximum bitrate 30Mbits/sec)*(4 seconds chunk size)*3(number of chunks recommended by ABR_client team) = 45MB so say 60MB to have some margin.
#ifndef VIDEO_CIRCULAR_BUFFER_SIZE
#define VIDEO_CIRCULAR_BUFFER_SIZE      (62951424u) /* 60 MB buffer modified to align with 4K and 188 bytes(for HLS-TS) */
#endif

#ifndef AUDIO_CIRCULAR_BUFFER_SIZE
#define AUDIO_CIRCULAR_BUFFER_SIZE      (2117632u)  /* 2 MB buffer modified to align with 4K and 188 bytes(for HLS-TS) */
#endif

#ifndef SUBTITLE_CIRCULAR_BUFFER_SIZE
#define SUBTITLE_CIRCULAR_BUFFER_SIZE   (1155072u)  /* 1 MB buffer modified to align with 4K and 188 bytes(for HLS-TS) */
#endif


#define DL_ALIGNMENT         (4U * 1024U) // 4k Alignment required
#define DL_VIDEO_BUFFER_SIZE (500 * DL_ALIGNMENT) // 2MB buffer for video download
#define DL_AUDIO_BUFFER_SIZE (187 * DL_ALIGNMENT) // 0.75MB for audio download
#define DL_SUBS_BUFFER_SIZE  (62 * DL_ALIGNMENT) // 0.25MB subtitles download

#define DASH_URL_EXTN ".mpd"
#define HLS_URL_EXTN ".m3u8"


#include "avcu_api.h"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"


using namespace avcu;


typedef struct {
    char *    p_cache_folder;
    uint8_t * dl_video_buffer;
    uint32_t  dl_video_size;
    uint8_t * dl_audio_buffer;
    uint32_t  dl_audio_size;
    uint8_t * dl_subs_buffer;
    uint32_t  dl_subs_size;
    uint32_t  dl_alignment;
} DOWNLOAD_SESSION_PARAMETERS;


namespace AbrWrapper {
    class Session : public SessionInterface, public HttpMapper {
        public:
            Session(uint32_t           avcu_session,
                    uint32_t           cmd_region_size,
                    uint8_t           *p_cmd_region,
                    const char* const  p_manifest_uri,
                    AVCU_API_ABR_ASSET_TYPE abr_asset_type,
                    const AVCU_ABR_WRAPPER_API_DecryptionParams * decryption_params,
                    const char* const  p_cache_folder,
                    uint32_t           tnl_preferred_seek_interval_in_ms,
                    AVCU_API_VIDEO_SELECTION_CAP videoSelectionCap
                    );

            Session(uint32_t avcu_session,
                    const char* const p_manifest_uri,
                    AVCU_API_ABR_ASSET_TYPE abr_asset_type,
                    DOWNLOAD_SESSION_PARAMETERS &session_params);

            ~Session();
            void update_manifest_uri(const char* const p_manifest_uri) { m_stream_selector.update_manifest_uri(p_manifest_uri); }

            DataManager*        get_data_manager() { return &m_data_manager; }
            StreamSelector*     get_stream_selector() { return &m_stream_selector; }
            PlaybackController* get_playback_controller() { return &m_playback_controller; }
            CircularBuffer*     get_circular_buffer(MemoryPoolType type);
            HttpManager*        get_http_manager(MemoryPoolType type);
            HttpManager*        get_http_manager(ABR_STREAM_TYPE type);
            PreProcessor*       get_pre_processor() { return &m_pre_processor; }
            void                disk_failure_notify(uint32_t error_code);

            void create_abr_session();
            void destroy_abr_session();

            ABR_SERIALISE_SESSION_RETURNS abr_serialise_session(char* p_buffer,
                                                                int*  p_buffer_length) const;
            ABR_SERIALISE_SESSION_RETURNS abr_restore_session(char* p_buffer,
                                                              int* p_buffer_length) const;
            void handle_ready(void);

            void register_content_retrieval_error_listener_ex(AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx listener);

            void register_content_retrieval_error_listener(AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener listener);

            enum RETRIEVAL_ERROR_ACTION handle_content_retrieval_error(const enum ABR_STATUS status_code, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo);


            void register_disk_failure_listener(AVCU_ABR_WRAPPER_API_DiskFailureListener listener);

            void register_playback_progress_info_listener(AVCU_ABR_WRAPPER_API_PlaybackProgresssMetadataListener listener);

            void stash_session_allocation(char * allocation) {
                m_session_allocation = allocation;
            }

            char * get_session_allocation(void) {
                return m_session_allocation;
            }

            void set_initial_position(uint32_t initial_position,ABR_POSITION_TYPE position_type) {
                m_initial_position = initial_position;
                m_stream_selector.set_initial_seek_position(initial_position, position_type);
            }

            void get_initial_position( uint32_t* initial_position)
            {
                *initial_position = m_initial_position;
            }

            void set_initial_positioning_flag(bool initial_position_flag) {
                m_initial_positioning_done = initial_position_flag;
            }

            bool get_initial_positioning_flag(void) {
                return m_initial_positioning_done;
            }

            void set_dash_dynamicAds_available_flag(bool ads_available) {
                m_dash_dynamicAds_available = ads_available;
            }

            bool get_dash_dynamicAds_available_flag(void) {
                return m_dash_dynamicAds_available;
            }

            typedef void(*AVCU_RegisterPlaybackMetadataListener) (ABR_SESSION session, AVCU_API_PLAYBACK_PROGRESS_METADATA playback_progress_metadata);

            void set_playback_progress_callback(AVCU_RegisterPlaybackMetadataListener listener) {
                            m_video_stream_managers.m_httpManager->set_buffer_progress_callback(listener);
            }

            uint8_t * get_assigned_buffer(ABR_STREAM_TYPE streamType)
            {
                uint8_t * buffer = NULL;

                switch (streamType)
                {
                    case ABR_STREAM_VIDEO:
                        buffer = m_video_stream_managers.m_assignedBuffer;
                        break;
                    case ABR_STREAM_AUDIO:
                        buffer = m_audio_stream_managers.m_assignedBuffer;
                        break;
                    case ABR_STREAM_SUBTITLE:
                        buffer = m_subtitle_stream_managers.m_assignedBuffer;
                        break;
                    default:
                        break;
                }

                return buffer;
            }

            // Lock access to API to a single thread at a time
            Utils::Lock             m_api_lock;

            typedef enum {
                STREAMING_SESSION,
                DOWNLOAD_SESSION
            } SESSION_TYPE;

            typedef enum {
                SESSION_FORMAT_DASH,
                SESSION_FORMAT_HLS
            } SESSION_FORMAT;

            SESSION_FORMAT m_session_format;

            SESSION_TYPE get_session_type() { return m_session_type; }

            SESSION_FORMAT get_session_format() { return m_session_format; }

            AVCU_API_ABR_ASSET_TYPE get_asset_type() { return m_abr_asset_type; }

            bool destroy_in_progress() { return m_destroy_in_progress; }

            uint32_t    get_avcu_session() { return m_avcu_session; }

            AVCU_ABR_WRAPPER_API_PlaybackProgresssMetadataListener  m_playback_progress_listener;

        private:
            struct StreamManagers : public AVCUAllocation
            {
                StreamManagers(uint8_t * assignedBuffer
                        , size_t bufferSize
                        , HTTP_MANAGER_JOB_TYPE jobType
                        , ABR_STREAM_TYPE streamType
                        , porting::string & cacheFolder
                        , CacheFileSystemAccessor* fsAccessor
                        , WorkerController * workerController
                        , SessionInterface *session_interface = NULL
                        );

                ~StreamManagers();

                uint8_t * m_assignedBuffer;
                CircularBuffer * m_circularBuffer;
                HttpManager * m_httpManager;
                CacheManager * m_cacheManager;
                SessionInterface *m_session_iface;
            };


            uint32_t                              m_avcu_session;
            ABR_SESSION                           m_abr_session;
            WorkerController                      m_worker_controller;
            EVPDecrypter                          m_EVPDecrypter_worker; // Pointer to EVP worker thread, to delegate clearcase decrypt
            StreamSelector                        m_stream_selector;
            PlaybackController                    m_playback_controller;
            DataManager                           m_data_manager;
            PreProcessor                          m_pre_processor;
            AVCU_ABR_WRAPPER_API_DecryptionParams m_decryption_params;
            char                                 *m_session_allocation;
            AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener m_content_retrieval_error_listener;
            AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx m_content_retrieval_error_listener_ex;
            AVCU_ABR_WRAPPER_API_DiskFailureListener m_disk_failure_listener;

            porting::string                       m_cache_folder;
            CacheFileSystemAccessorImpl           m_fs_accessor;
            StreamManagers                        m_video_stream_managers;
            StreamManagers                        m_audio_stream_managers;
            StreamManagers                        m_subtitle_stream_managers;

            SESSION_TYPE m_session_type;
            AVCU_API_ABR_ASSET_TYPE m_abr_asset_type;
            bool m_destroy_in_progress;
            bool m_initial_positioning_done;
            bool m_dash_dynamicAds_available; //dai eventstream availability
            uint32_t                              m_tnl_preferred_seek_interval_in_ms;
            AVCU_API_VIDEO_SELECTION_CAP m_video_selection_cap;
            uint32_t   m_initial_position;
    };
};

#endif
