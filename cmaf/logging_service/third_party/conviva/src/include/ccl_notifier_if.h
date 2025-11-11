//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl_notifier_if.h
/// @author Ali Lakhia <lakhia@conviva.com>
/// @author Alban Nicolas <anicolas@conviva.com>
/// @date July 2014

/// @defgroup ccl_notifier_if ccl_notifier_if
/// @{
/// @brief Push interface from the video player to Conviva.

/// When video playback data is collected from a particular video player, use its ccl_notifier_t
/// and ccl_notifier_context_t references to push video playback data to Conviva.

#ifndef CCLNOTIFIER_H
#define CCLNOTIFIER_H

typedef struct ccl_monitor ccl_notifier_context_t;

/// Constants for the valid playing states
typedef enum {

    /// The player is idle.
    CCL_PLAYER_STATE_STOPPED          = 1,

    /// The player is actually playing content (new frames are rendered, position inside the content changes).
    CCL_PLAYER_STATE_PLAYING          = 3,

    /// The player is not playing for lack of data.
    CCL_PLAYER_STATE_BUFFERING        = 6,

    /// The player is paused by user request.
    CCL_PLAYER_STATE_PAUSED           = 12,

    /// Internal. Do not use.
    CCL_PLAYER_STATE_NOTMONITORED     = 98,

    /// Use this as a default if the current player state does not fit the aforementioned states.
    CCL_PLAYER_STATE_UNKNOWN          = 100
} ccl_player_state_t;

/// Constants for the seek actions
typedef enum {
    /// player start seek event
    CCL_PLAYER_SEEK_START       = 1,
    /// player end seek event
    CCL_PLAYER_SEEK_END         = 2,
    /// user button down the position bar
    CCL_USER_BUTTON_DOWN        = 3,
    /// user button up the position bar
    CCL_USER_BUTTON_UP          = 4,
} ccl_seek_action_t;

/// Constants for the language change events
typedef enum{
	/// Audio
	CCL_EVENT_AUDIO_LANGUAGE= 0,
	/// Subtitle
	CCL_EVENT_SUBTITLES_LANGUAGE = 1,
    /// Closed Caption
	CCL_EVENT_CLOSED_CAPTIONS_LANGUAGE = 2
}ccl_langauge_event_type_t;

/// @brief ccl_notifier_t is used to push video playback data notifications to the Conviva library.
/// @note notifier_context is supplied by ccl_player_t::start_monitoring() during ccl_session_player_attach().
typedef struct {

    /// @brief Logs a message related to video player monitoring through Conviva's logging system.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param message Message to be logged.
    void (*log) (ccl_notifier_context_t *notifier_context, const char *message);

    /// @brief Notify Conviva of a change in player state.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param new_state The new player state.
    /// @see ccl_player_state_t
    void (*set_state) (ccl_notifier_context_t *notifier_context, ccl_player_state_t new_state);

    /// @brief Notify Conviva of a change in the peak bitrate, CDN or resource.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param bitrate_kbps New peak bitrate currently used by the video player.
    /// @param cdn New CDN used to serve video streams.
    /// @param resource New resource used to serve video streams.
    /// @note Use -1 / NULL to keep maintain previous values.
    void (*set_stream) (ccl_notifier_context_t *notifier_context, int bitrate_kbps, const char *cdn, const char *resource);

    /// @brief Notify Conviva of a video player error.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param error_message Error message.
    /// @param is_fatal Whether the error could prevent video playback altogether. When in doubt, set to true.
    void (*set_error) (ccl_notifier_context_t *notifier_context, const char *error_message, int is_fatal);

    /// @brief Notify Conviva of the duration (length) of the current video content in seconds.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param duration Duration of the video context in seconds.
    void (*set_duration) (ccl_notifier_context_t *notifier_context, int duration);

    /// @brief Notify Conviva of the encoded framerate of the current video content. In frames per second.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param framerate Encoded frame rate of the video content in frames per second.
    void (*set_encoded_framerate) (ccl_notifier_context_t *notifier_context, int framerate);

    /// @brief Notify Conviva of the video size of the current video content.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param video Resoluion (Width & Height) of the video content.
    void (*set_video_size) (ccl_notifier_context_t *notifier_context, int width, int height);

    /// @brief Notify Conviva of the seek event
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param action Seek action
    /// @param seektoposition seek to position
    void (*set_seek) (ccl_notifier_context_t *notifier_context, ccl_seek_action_t action, int seektoposition);

    /// @brief Notify Conviva of a change in the CDN Server IP.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param CDNServerIP New CDN Edge Server IP used to serve video stream.
    void (*set_CDNServerIP) (ccl_notifier_context_t *notifier_context, const char *CDNServerIP);

    /// @brief Notify Conviva of the cumulative dropped video frames since stream start.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param dropped_frame_total Dropped video frame total since stream start.
    void (*set_dropped_frame_total) (ccl_notifier_context_t *notifier_context, int dropped_frame_total);

    /// @brief Notify Conviva of the cumulative dropped video frames since stream start.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param dropped_frame_count Dropped video frame count since last reported.
    void (*set_dropped_frame_count) (ccl_notifier_context_t *notifier_context, int dropped_frame_count);

    /// @brief Notify Conviva of a change in average bitrate currently used by the video player.
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param avg_bitrate_kbps New average bitrate in Kbps..
    void (*set_average_bitrate) (ccl_notifier_context_t *notifier_context, int avg_bitrate_kbps);

    /// @brief Notify Conviva of a langauge change in audio/subtitle/closed caption
    ///
    /// @param notifier_context Notifier context for the notification.
    /// @param language_event Type of the language change event
    /// @param language_name  Name of the langauge
    void (*report_langauge_event) (ccl_notifier_context_t *notifier_context, ccl_langauge_event_type_t language_event, const char* language_name);

    /// @brief Notify Conviva of the app is foregrounded (from previously backgrouned).
    ///
    /// @param notifier_context Notifier context for the notification.
    void (*reportAppForegrounded) (ccl_notifier_context_t *notifier_context);

    /// @brief Notify Conviva of the app is backgrounded.
    ///
    /// @param notifier_context Notifier context for the notification.
    void (*reportAppBackgrounded) (ccl_notifier_context_t *notifier_context);

} ccl_notifier_t;

#endif /* CCLNOTIFIER_H */

/// @}
