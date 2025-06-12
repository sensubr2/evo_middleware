#ifndef ABR_WRAPPER_STREAM_SELECTOR_H_
#define ABR_WRAPPER_STREAM_SELECTOR_H_
#include "ABR.h"
#include "avcu_api.h"
#include "abr_wrapper_api.h"
#include "abr_wrapper_stream_mapper.hpp"
#include "abr_wrapper_utils.hpp"
#include "systemutil_sync.h"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"
#define LANG_SIZE 4
#define CODEC_NAME_SIZE 64

#define MAX_NUM_VIDEO_STREAMS     (2)
#define MAX_NUM_AUDIO_STREAMS     (5)
#define MAX_NUM_SUBTITLE_STREAMS  (5)
#define MAX_TOTAL_STREAMS   (MAX_NUM_VIDEO_STREAMS + MAX_NUM_AUDIO_STREAMS + MAX_NUM_SUBTITLE_STREAMS)

typedef struct _AVCU_STREAM_DETAIL{
    int _isSelected;            // Flag indicating whether the stream is selected.
    abr_uint16_t _id;           // Unique identifier of the stream.
    ABR_STREAM_TYPE _type;
    abr_uint32_t _audioCodec;   // Contains audio tag value for audio stream types. 0 otherwise.
    char _videoCodec[4];        // Contains FourCC value for video stream types (not NULL terminated). NULL otherwise.
    char _lang[4] ;             // language of the stream in ISO 639-3 format, null terminated. If too small, byte 0 will be null terminated and _extendedLang will be used.

    int _selectionProperties;   ///A bitmask representing the selection properties as advertised in the ABR metadata, should used ABR_MEDIA_SELECTION_FLAGS (@see abr_selection_bits).

    const char *_parentGroup;   ///An identifier indicating to which group the media belongs. Typically, only one type from each group should ever be selected but this is the responsibility of the host to enforce. This member shall be NULL if no group is specified.
    const char *_friendlyName;  //The friendly name of the media type (NULL if not specified in playlists)
    const char *_extendedLang;  // Pointer to a string containg the language name if it cannot fit into _lang (more than 3 chars).
    char _fullCodecName[CODEC_NAME_SIZE]; // Pointer to a sting containing the full codec name that can be found in the media playlist.
} AVCU_STREAM_DETAIL;

typedef struct _avcu_video_stream_change_details
{
    uint32_t     streamId;
    char         codecName[CODEC_NAME_SIZE];
}AVCU_VIDEO_STREAM_CHANGE_DETAILS;

typedef struct _avcu_audio_stream_change_details
{
    uint32_t     streamId;
    char         codecName[CODEC_NAME_SIZE];
    char         language[LANG_SIZE];
}AVCU_AUDIO_STREAM_CHANGE_DETAILS;

typedef struct _avcu_subttile_stream_change_details
{
    uint32_t     streamId;
    char         language[LANG_SIZE];
}AVCU_SUBTITLE_STREAM_CHANGE_DETAILS;

typedef struct _avcu_stream_change_info
{
    AVCU_VIDEO_STREAM_CHANGE_DETAILS     videoChangeInfo[MAX_NUM_VIDEO_STREAMS];
    AVCU_AUDIO_STREAM_CHANGE_DETAILS     audioChangeInfo[MAX_NUM_AUDIO_STREAMS];
    AVCU_SUBTITLE_STREAM_CHANGE_DETAILS  subtChangeInfo[MAX_NUM_SUBTITLE_STREAMS];
}AVCU_STREAM_CHANGE_INFO;


using namespace avcu;

// AC3
static const uint32_t CODEC_AUDIO_AC3_1             = 0x2000U;
static const uint32_t CODEC_AUDIO_AC3_2             = 0x2001U;
static const uint32_t CODEC_AUDIO_AC3_3             = 0x8192U;

// MPEG
static const uint32_t CODEC_AUDIO_MPEG1_LAYER2      = 0x0080U;
static const uint32_t CODEC_AUDIO_MPEG1_LAYER3_1    = 0x0055U;
static const uint32_t CODEC_AUDIO_MPEG1_LAYER3_2    = 0x0085U;

/*
 * Maximum FOUR secondary new period stream details we can store.
 * |-p1-|-p2-|-p3-|-p4-| - its duration |60s |10s |10s|90s
 * p is representing period it can be content or ad.
 * This use case is possible if period duration is really small eg: 5s, 10s, 15s.
 * Then AVCU to store all period data received from Abr.
 * This will be used only dash multiperiod adaptation set order changed use cases with sync
 * based stream details notify approach.
**/
#define MAX_NEW_PERIOD_SECONDARY_STREAMS  4

/* For adaptation set change always we consider maximum of 2 periods.
    a. Last received period
    b. Newly received period
 */
#define MAX_PERIOD_TO_CHECK_STREAM_CHANGES   2


namespace AbrWrapper {

    class StreamSelector : public StreamMapper {
        public:
            StreamSelector(uint32_t avcu_session,const char* const p_manifest_uri);
            virtual ~StreamSelector();

            void update_manifest_uri(const char* const p_manifest_uri);

            SYSTEM_STATUS get_stream_info(AVCU_API_STREAM_INFO *p_stream_info);
            SYSTEM_STATUS read_stream_info(AVCU_API_STREAM_INFO *p_stream_info);
            SYSTEM_STATUS trigger_stream_refresh(const AVCU_API_SELECTED_STREAM *p_selected_stream);
            SYSTEM_STATUS store_new_period_selected_streams(const AVCU_API_SELECTED_STREAM *p_selected_streams);
            SYSTEM_STATUS trigger_stream_refresh_new_period(void);
            void reset_multiperiod_metadata(void);

            void handle_refresh_sub_channels(ABR_SUBCHANNEL_DETAIL *p_subchannels,
                                             const int              subchannels_count,
                                             const unsigned long    chunk_duration_ms);

            void handle_refresh_streams(ABR_STREAM_DETAIL  *p_streams,
                                        const int           streams_count);
            void handle_refresh_streams_new(ABR_STREAM_DETAIL *p_streams,
            const int		  streams_count);

           void register_index_error_listener(AVCU_ABR_WRAPPER_API_IndexErrorListener listener);

           void register_index_error_listener_ex(AVCU_ABR_WRAPPER_API_IndexErrorListenerEx listener);

           void register_new_period_async_stream_select_cb(AVCU_ABR_WRAPPER_API_NewPeriodAsyncStreamSelection callback);

           void register_new_period_sync_stream_select_cb(AVCU_ABR_WRAPPER_API_NewPeriodSyncStreamSelection callback);

           void register_new_period_stream_update_cb(AVCU_ABR_WRAPPER_API_NewPeriodStreamUpdate callback);

            enum RETRIEVAL_ERROR_ACTION handle_index_error(const enum ABR_STATUS status_code,
                                                              const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo);

            SYSTEM_STATUS find_subchannel_resolution(uint32_t  bitrate,
                                                     uint32_t *p_vertical_res,
                                                     uint32_t *p_horizontal_res) const;

            SYSTEM_STATUS find_stream_type(uint32_t stream_id, uint32_t *p_stream_type) const;
            SYSTEM_STATUS find_stream_type(uint32_t stream_id, ABR_STREAM_TYPE *p_stream_type) const;
            porting::vector<Subchannel> get_subchannels(void) const;
            bool get_stream_change_status(void);
            void new_period_received(void);
            void abr_asset_info_received(void);

            /* For HLS-TS, if the EXT_MEDIA tag is not signalled in manifest ABR has no means to send the 
             * stream details via refresh stream callback, in this case AVCU needs to rely on PMT information
             * signalled in start_chunk.
             */
            void populate_stream_info_from_pmt(AVCU_PMT_DATA pmt_stream_info);

            void begin_streaming(void);

            void set_abr_session(ABR_SESSION session) { m_abr_session = session; }
            void set_initial_seek_position(int32_t position, enum ABR_POSITION_TYPE position_type)
            {
                m_initial_position = position;
                m_initial_position_type = position_type;
            }
            bool is_streaming() { return m_is_streaming; }

            bool is_stream_info_complete() { return m_stream_info_complete;}

            void handle_eof();
            void handle_seek();

            typedef enum {
                NO_RESTRICTION,
                VIDEO_NOT_UHD,
                VIDEO_HIGHEST_BITRATE_ONLY,
                VIDEO_PARAM_CAPPED
            } SUBCHANNEL_RESTRICTION;

            typedef enum {
                          STREAM_SESSION_FORMAT_DASH,
                          STREAM_SESSION_FORMAT_HLS
                       } STREAM_SESSION_FORMAT;

            void set_subchannel_restriction(SUBCHANNEL_RESTRICTION subchannel_restriction);

            void set_preferred_video_param(AVCU_API_VIDEO_SELECTION_CAP videoSelectionCap);

            void select_all_streams(bool all_streams);
            bool is_stream_details_changed(ABR_STREAM_DETAIL *p_streams,
                                                            const int          streams_count);
            bool is_stream_details_changed(porting::vector<AVCU_STREAM_DETAIL> *psrc_streams,ABR_STREAM_DETAIL *prec_streams,
                                                            const int          streams_count);
            void set_session_type(STREAM_SESSION_FORMAT stream_session_format);

            /*used to Store the newly arrived handle_refresh_stream details to secondary struct.
            This will be called only when adaptation set order change use cases with sync based stream details
            notify approach.
            add_new_period_streams_to_secondary_struct - adding new period stream details to
            secondary struct. It can store upto MAX_NEW_PERIOD_SECONDARY_STREAMS this many
            streams we can store. Addition will be done always at the last index.
            remove_new_period_streams_from_secondary_struct - removal will be done in first index.
            The item removed and it will be stored in primary(m_stream_details) struct.
            */
            bool add_new_period_streams_to_secondary_struct(ABR_STREAM_DETAIL *p_streams,
                                                            const int          streams_count,AVCU_API_SELECTED_STREAM  *p_selectstreams);
            void remove_new_period_streams_from_secondary_struct();

            /* NOTE::: All below functions are used for capturing adaptation set change details between last
               received period and newly received period and will be shown on player diagnostics screen under
               "AdaptationSet Change Details" section.

               Function Name:
                   1. store_period_id
                   2. store_adaptation_set_info
                   3. reset_adaptation_set_info
                   4. copy_src_stream_adaptation_set_info
                   5. copy_dest_stream_adaptation_set_info
             */
            void store_period_id(uint8_t *period_id, uint32_t period_id_len);
            void store_adaptation_set_info();
            void reset_adaptation_set_info();
            void copy_src_stream_adaptation_set_info();
            void copy_dest_stream_adaptation_set_info(porting::vector<AVCU_STREAM_DETAIL> dest_stream_details);

            void apply_stream_selection(ABR_STREAM_DETAIL *p_streams,
                                                            const int streams_count,AVCU_API_SELECTED_STREAM  *p_selectstreams);

        private:
            uint32_t                             m_avcu_session;
            ABR_SESSION                          m_abr_session;                 //!< Handle of the ABR session.
            porting::string                      m_manifest_uri;                //!< Strore the URI of the manifest for when read_stream_info is first called.
            AVCU_API_STREAM_INFO                *m_stream_info;                 //!< Used to share transient information with handle_stream_refresh().
            AVCU_API_SELECTED_STREAM             m_selected_streams;            //!< Used to share information with handle_stream_refresh().
            AVCU_API_SELECTED_STREAM             m_new_period_selected;            //!< Used to share information with handle_stream_refresh().
            bool                                 m_is_streaming;                //!< Flag to indicate that streaming is in process.
            Utils::Lock                          m_lock;                        //!< Lock used with conditional lock m_cond_stream_refresh
            Utils::Condition                     m_cond_stream_refresh;         //!< Handle blocking call against asynchronous call to trigger a stream refresh.
            /*m_lock_refresh_stream_cb, m_cond_block_refresh_stream_cb are added to Block the
            refreshStreams of abr call till first trigger_stream_refresh.
            Note: This will be used only very first handle_refresh_streams callback */
            Utils::Lock                          m_lock_refresh_stream_cb;     //!< Lock used with conditional lock m_cond_block_refresh_stream_cb
            Utils::Condition                     m_cond_block_refresh_stream_cb;//!< Block the refreshStreams of abr call till first trigger_stream_refresh.
            porting::vector<AVCU_STREAM_DETAIL>   m_stream_details;              //!< Store metadata about information about available streams.
            /* This will be used only for adaptation set order change usecase, sync based
            stream details notify approach.
            m_new_selected_streams,m_new_stream_details,m_new_period_count*/
            AVCU_API_SELECTED_STREAM             m_new_selected_streams[MAX_NEW_PERIOD_SECONDARY_STREAMS];    //!< Used to share information with handle_stream_refresh()
            porting::vector<AVCU_STREAM_DETAIL>   m_new_stream_details[MAX_NEW_PERIOD_SECONDARY_STREAMS];    //!< This is secondary struct used to store metadata information about new period streams.
            int32_t                              m_new_period_count;            //!<used to track, how many secondary struct stream details available.
            uint8_t                              m_current_period_id[AVCU_DASH_PERIOD_ID_SIZE];   //!< Store current period ID. For 1st period, this will be 0.
            uint8_t                              m_new_period_id[AVCU_DASH_PERIOD_ID_SIZE];       //!< Store new period ID.
            uint32_t                             m_last_period_len;             //!< Used to track previous period ID length.
            bool                                 m_is_first_period_received;    //!< Flag to indicate whether 1st period got received or not.
            porting::vector<Subchannel>          m_subchannels;                 //!< Store metadata about bitrates available.
            int32_t                              m_initial_position;            //!< Initial seek position when starting playback.
            enum ABR_POSITION_TYPE               m_initial_position_type;       //!< Initial seek position mode when starting playback.
            bool                                 m_can_trigger_stream_refresh;  //!< Flag to indicate that stream selection is possible.
            bool                                 m_trigger_stream_refresh_on_seek;
            bool                                 m_pending_on_stream_refresh;
            /*m_block_refresh_stream_abr flag used to block the refreshStrems callback of abr only for
            first time Blocking will be applicable only for DASH and HLS_fMP4. HLS_TS it wont be used.*/
            bool                                 m_block_refresh_stream_cb;
//Its added because from copy_samples, trigger_refresh_new_period triggered for multiple times. So added this condition.
            bool                                 m_new_period_refresh_triggered;
            bool                                 m_stream_change_status;
            bool                                 m_select_all_streams;		    //!< Flag to indicate requirement to download all audio and subtitle streams
            SUBCHANNEL_RESTRICTION               m_subchannel_restriction;      //!< Control of which subchannels are allowed for selection
            AVCU_API_VIDEO_SELECTION_CAP         m_video_selection_cap;         //!< preferred video resolution/bitrate cap
            Utils::Lock                          m_quey_uri_mutex;              //!< Lock used with conditional lock m_cond_abr_query_uri
            Utils::Condition                     m_cond_abr_query_uri;          //!< Conditional variable to wait for completion of all abr operationes related to AbrQuerySourceUri() before calling AbrSetSourceUri().
            STREAM_SESSION_FORMAT                m_stream_session_format;
            bool                                 m_stream_info_complete;
            AVCU_ABR_WRAPPER_API_IndexErrorListener m_index_error_listener;
            AVCU_ABR_WRAPPER_API_IndexErrorListenerEx m_index_error_listener_ex;
            AVCU_ABR_WRAPPER_API_NewPeriodSyncStreamSelection  m_new_period_sync_stream_select_cb;
            AVCU_ABR_WRAPPER_API_NewPeriodAsyncStreamSelection  m_new_period_async_stream_select_cb; //!< Callback to notify new stream_info for the selection. (Will be called only when a multiperiod mpd has different adaptation set order across periods)
            AVCU_ABR_WRAPPER_API_NewPeriodStreamUpdate       m_new_period_stream_update_cb;//!< Callback to notify new stream_info for the update. (Will be called only when ongoing period all data consumption completed. Note : adaptation set order change cases only will be called.)
    };
};
#endif
