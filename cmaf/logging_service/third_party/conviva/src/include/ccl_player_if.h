//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl_player_if.h
/// @author Ali Lakhia <lakhia@conviva.com>
/// @author Alban Nicolas <anicolas@conviva.com>
/// @date July 2014

/// @defgroup PlayerInterface ccl_player_if
/// @{
/// @brief Poll interface from Conviva to the video player.

/// The implementation of these functions must use video player APIs to gather video playback data.<br>
/// Conviva will call these functions when needed.

#ifndef CCLPLAYERIF_H
#define CCLPLAYERIF_H

/// @brief Structure of function pointers for poll updates to Conviva.
typedef struct {

    /// @brief Notification that Conviva will start monitoring this ccl_player_t.
    ///
    /// This function is called when ccl_player_t is attached to a monitoring session via ccl_session_player_attach().<br>
    /// player_data is the player context passed to ccl_session_player_attach().<br>
    /// References to notifier and notifier_context should be stored and used for push notifications.
    /// @see stop_monitoring()
    ///
    /// @param player_data Context/data for the video player to be monitored.
    /// @param notifier ccl_notifier_t to use for push notifications for this video player.
    /// @param notifier_context Context to pass along when pushing notifications to notifier.
    void (*start_monitoring) (void *player_data, ccl_notifier_t *notifier, ccl_notifier_context_t *notifier_context);

    /// @brief Notification that Conviva stopped monitoring this ccl_player_t.
    ///
    /// This function is called when ccl_player_t is detached from a monitoring session via ccl_session_player_detach().<br>
    /// Prior references to notifier and notifier_context should be NULL'ed.
    /// @see start_monitoring()
    ///
    /// @param player_data Context/data for the video player to stop monitoring for.
    void (*stop_monitoring) (void *player_data);

    /// @brief Retrieves the current position of the play head, in milliseconds.
    ///
    /// The current position within the video content measures how far along into the video we are, relative the start of the content.
    ///
    /// @param player_data Context/data for the video player to query information from.
    /// @return Current position in milliseconds. -1 if not available.
    int (*get_playhead_time) (void *player_data);

    /// @brief Retrieves the number of milliseconds worth of data present in the video buffer.
    ///
    /// This function retrieves the number of milliseconds of video can still be played without more data being downloaded.
    ///
    /// @param player_data Context/data for the video player to query information from.
    /// @return Current buffer length in milliseconds. -1 if not available.
    int (*get_buffer_length) (void *player_data);

    /// @brief Retrieves the current rendered frame rate, in frames per second.
    ///
    /// A moving average over the last couple seconds is recommended.<br>
    /// Rendered frame rate of 0 indicates no video frames have been rendered during the last sampling window.
    ///
    /// @param player_data Context/data for the video player to query information from.
    /// @return Current rendered frame rate, in frames per second. -1.0 if not available.
    double (*get_rendered_framerate) (void *player_data);

    /// @brief Retrieves the minimum buffer length threshold (in milliseconds) for the video to keep playing.
    ///
    /// Or phrased differently, the exact buffer length which will cause the video player to transition from playing to buffering.
    ///
    /// @param player_data Context/data for the video player to query information from.
    /// @return  Minimum buffer length in milliseconds. -1 if not available.
    int (*get_min_buffer_length) (void *player_data);

    /// @brief Retrieves the type of the video player being monitored.
    ///
    /// @param player_data Context/data for the video player to query information from.
    /// @return Video player type. NULL if not available.
    const char * (*get_player_type) (void *player_data);

    /// @brief Retrieves the version of the video player being monitored.
    ///
    /// @param player_data Context/data for the video player to query information from.
    /// @return Video player version. NULL if not available.
    const char * (*get_player_version) (void *player_data);

} ccl_player_t;

#endif /* CCLPLAYERIF_H */

/// @}
