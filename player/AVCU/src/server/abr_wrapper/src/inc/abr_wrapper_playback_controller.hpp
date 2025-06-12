#ifndef ABR_WRAPPER_PLAYBACK_CONTROLLER_H_
#define ABR_WRAPPER_PLAYBACK_CONTROLLER_H_ 1
#include "ABR.h"
#include "abr_wrapper_utils.hpp"
#include "avcu_mem.h"

#include "abr_wrapper_api.h"
#include "abr_wrapper_stream_mapper.hpp"

/** @brief playback control state. */
typedef enum AVCU_PLAYBACK_CONTROL_STATE_tag {
    AVCU_PLAYBACK_CONTROL_STATE_NOT_STARTED   = 0,  /*!< @brief In this state, except start and speed set, other playback operation are not allowed */
    AVCU_PLAYBACK_CONTROL_STATE_STARTED,            /*!< @brief In this state, except start and speed set, other playback operation are allowed */
    AVCU_PLAYBACK_CONTROL_STATE_STOPPED,            /*!< @brief In this state, except stop, pause and resume, other playback operation are allowed */
} AVCU_PLAYBACK_CONTROL_STATE;

namespace AbrWrapper {

    class PlaybackController : public AVCUAllocation {
        public:
            PlaybackController(StreamMapper       *p_stream_mapper);

            ~PlaybackController();

            // Notification that the delivery mode has changed
            void handle_delivery_mode_change(
                    const enum ABR_DELIVERY_MODE oldDeliveryMode,
                    const enum ABR_DELIVERY_MODE newDeliveryMode);

            // Notification from the ABR library that 'data is ready'.  This
            // is expected to be called after calling AbrSetTrickSpeed().
            void handle_streaming_ready();

            void start();
            void stop();
            void pause();
            void resume();
            void seek(int seekPosition, const enum ABR_POSITION_TYPE position_mode);
            int get_last_seek_position(enum ABR_SEEK_BOUNDARY_CLIPPING *const boundary_clipping);
            int get_current_position(const enum ABR_POSITION_TYPE position_mode);
#ifdef ENABLE_THUMBNAIL_SCRUBBING
            void handle_segment_uri_details(const ABR_URI_LIST* uriList);
            SYSTEM_STATUS get_iframe_details(AVCU_API_TNL_IFRAME_DETAILS_REQUEST *iframe_details_request);
#endif

            bool is_started() const { return ( m_current_playback_state == AVCU_PLAYBACK_CONTROL_STATE_STARTED );}
            bool is_paused() const { return m_paused;}
            void set_abr_session(ABR_SESSION session) { m_abr_session = session; }

            // Trick Mode support
            SYSTEM_STATUS set_speed(const int speed);
            int get_speed();
            bool is_trick_mode_active() { return m_is_trick_mode_active; }

        private:
            ABR_SESSION m_abr_session;
            StreamMapper              *m_stream_mapper;
            Utils::Lock       m_lock;
            Utils::Condition  m_cond_abr_ready;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
            Utils::Lock       m_iframe_details_lock;       //!< Lock used with conditional lock m_cond_iframe_seg_details
            Utils::Condition  m_cond_iframe_seg_details;  //!< Conditional wait is done till _handleSegmentUriDetails callback is received as response to AbrGetIFrameDetails call.
            AVCU_API_TNL_IFRAME_DETAILS_REQUEST *m_iframe_details_request_ptr;
            bool              m_pending_on_iframe_details_callback;
#endif
            AVCU_PLAYBACK_CONTROL_STATE m_current_playback_state;
            bool        m_paused;
            int         m_speed;
            bool        m_is_trick_mode_active;
            bool        m_wait_for_ready_notification;
            enum ABR_DELIVERY_MODE m_current_delivery_mode;
    };
};

#endif

