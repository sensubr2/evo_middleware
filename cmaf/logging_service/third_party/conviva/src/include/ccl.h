//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl.h
/// @author Ali Lakhia <lakhia@conviva.com>
/// @author Alban Nicolas <anicolas@conviva.com>
/// @date July 2014


/// @defgroup ccl ccl
/// @{
/// @brief Top-level module for the Conviva Client Library.
///
/// The application should call ccl_init() to initialize the library before making any other calls.<br>
/// To monitor each viewing experience, a Conviva monitoring session should be created via ccl_session_create() upon playback request
/// by the viewer.<br>
/// Each monitoring session can be dynamically tied to a video player via ccl_session_player_attach(). Used with
/// ccl_player_t and ccl_notifier_t, video playback data can then be reporting for that monitoring session.<br>
/// When a video player is no longer relevant for the monitoring session, the link can be severed using ccl_session_player_detach().<br>
/// When playback for that piece of content ends/fails/is cancelled, the session should be destroyed using ccl_session_destroy().<br>
/// The application should call ccl_cleanup() to release the library when it is no longer needed.

#ifndef CCL_H
#define CCL_H

#include "ccl_dictionary.h"
#include "ccl_content_info.h"
#include "ccl_notifier_if.h"
#include "ccl_player_if.h"
#include "ccl_platform_if.h"
#include "app_tracker.h"

#define CCL_SUCCESS  0
#define CCL_ERROR   -1

/// @brief Log level
///
typedef enum {
    /// No logging.
    CCL_LOG_LEVEL_NONE  = 0,
    /// Display only error logs.
    CCL_LOG_LEVEL_ERROR = 1,
    /// Display only error and warning logs.
    CCL_LOG_LEVEL_WARN  = 2,
    /// Display all logs except debug logs.
    CCL_LOG_LEVEL_INFO  = 3,
    /// Display all logs.
    CCL_LOG_LEVEL_DEBUG = 4
} ccl_log_level_t;

#define CCL_MAX_URL_LENGTH 256
#define CCL_MAX_APP_NAME_LENGTH 64
#define CCL_MAX_USER_ID_LENGTH 64

#define CCL_APP_MAX_SCREEN_NAME_LEN 1024
#define CCL_APP_MAX_SCREEN_ID_LEN 38

#define CCL_MAX_CLIENT_ID_LEN_EXT 49

typedef enum {
    // Ads and content are played using the same video player instance.
    CONTENT = 0,
    // Ads and content  are played using separate video player instances.
    SEPARATE = 1,
    // The ad player is unknown.
    Unknown = 2
} ad_player_t;

typedef enum {
    // Client Side.
    CLIENT_SIDE,
    // Server Side.
    SERVER_SIDE,
    //Unknown
    AD_TYPE_UNKNOWN
} ad_type_t;

typedef enum {
    // The ad is a bumper
    BUMPER = 0,
    // The ad is a preroll, kicking in before content.
    PREROLL,
    // The ad is a midroll, kicking in during content.
    MIDROLL,
    // The ad is a postroll, kicking in after content.
    POSTROLL,
    // The ad player is unknown.
    POD_POSITION_Unknown = 99
}ad_position_t;

typedef struct  {

    // Pod index
    int pod_index;
    // Pod position
    ad_position_t pod_position;
    // Pod duration
    int pod_duration;
} ad_pod_info_t;

/// @brief Conviva Client Library settings
///
/// Use to modify internal library settings.
typedef struct {

    /// URL to Conviva servers.<br>
    /// Use the default for production.<br>
    /// For development/testing, retrieve your custom URL via https://touchstone.conviva.com.
    char gateway_url[CCL_MAX_URL_LENGTH];

    /// Heartbeat timer interval, in milliseconds.<br>
    /// Default value is 20000 milliseconds.<br>
    /// Using the default value is recommended unless Conviva suggests otherwise.
    unsigned int heartbeat_interval;

    /// How often Conviva will poll ccl_player_t for updated data.<br>
    /// Default is 200ms.<br>
    /// Using the default value is recommended unless Conviva suggests otherwise.
    unsigned int player_poll_interval;

    /// The level of logging used by the library.<br>
    /// Default value is CCL_LOG_LEVEL_WARN, displaying only warnings and errors.<br>
    ccl_log_level_t log_level;

    /// Enable or disable Conviva player state adjustments.<br>
    /// Default value is false.<br>
    /// Using the default value is recommended unless Conviva suggests otherwise.
    int enable_player_state_inference;

    /// Client ID  <br>
    /// Optional value when customer wanted to set specific client id
    char client_id[CCL_MAX_CLIENT_ID_LEN_EXT];

} ccl_settings_t;

/// @brief Create a new ccl_settings_t.
/// @note All fields are set to their default values.
/// @note When setting the gateway_url, free the existing string and set a newly allocated string.
/// @param settings instance to ccl_settings_t structure which will be set to default values
extern void ccl_settings_create (ccl_settings_t *settings);

/// @brief Destroy an existing ccl_settings_t.
/// @param settings instance to ccl_settings_t structure which needs to be destroyed
extern void ccl_settings_destroy (ccl_settings_t * settings);


/// @brief Conviva monitoring session
typedef struct ccl_session ccl_session_t;

/// @brief Initializes the library
///
/// One-time synchronous call required to initialize the library.
///
/// @param customer_key The Conviva customer key associated with your Conviva account.
/// @param platform_interface Your implementation of ccl_platform_t for your device.
/// @param settings Optional. Custom settings for the library.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
/// @warning All other API calls will fail until the library is properly initialized with a call to ccl_init.
/// @note Calling ccl_init() when the library is already initialized will have no effect.
extern int ccl_init (const char *customer_key, const ccl_platform_t *platform_interface, const ccl_settings_t *settings);

/// @brief Releases the library and all tied up memory/resources.
///
/// @note This will terminate all active monitoring sessions as well.
extern void ccl_cleanup (void);

/// @brief Create a new monitoring session.
///
/// A new monitoring session should be created for each piece of video content, at the time playback is requested by the viewer.
///
/// @param content_info Metadata associated with the content to be monitored.
/// @returns
/// - A pointer of ccl_session_t on success.
/// - NULL otherwise.
extern ccl_session_t *ccl_session_create (ccl_content_info_t *content_info);

/// @brief Create a new AD monitoring session.
///
/// A new monitoring session should be created for each piece of Ad content.
///
/// @param content_session instance of video content 
/// @param ad_content_info Metadata associated with the ad content to be monitored.
/// @returns
/// - A pointer of ccl_session_t on success.
/// - NULL otherwise.
extern ccl_session_t *ccl_ad_session_create(ccl_session_t *content_session, ccl_content_info_t *ad_content_info);

/// @brief Destroy an existing monitoring session.
///
/// An existing monitoring session should be destroyed when video playback for the content ends, fails or is cancelled by the viewer.
///
/// @param session Pointer to the ccl_session_t to destroy.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int ccl_session_destroy (ccl_session_t *session);


/// @brief Link a video player to a monitoring session.
///
/// Attach a video player to a monitoring session.<br>
/// Generally used right after ccl_session_create.<br>
/// To properly handle midroll advertisement, it is sometimes necessary to use this method after a midroll ad.<br>
/// If you are using multiple video players over the course of a single monitoring session,
/// you may have to call this multiple times as well.
///
/// @param session Pointer to a ccl_session_t.
/// @param player Interface to the video player.
/// @param player_data Context data for the video player.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int ccl_session_player_attach (ccl_session_t *session, const ccl_player_t *player, void *player_data);

/// @brief Unlink current video player from a monitoring session.
///
/// Detaches the current video player from a monitoring session.<br>
/// Generally used right before calling ccl_session_destroy.<br>
/// To properly handle midroll advertisement, it is sometimes necessary to use this method before a midroll ad.<br>
/// If you are using multiple video players over the course of a single monitoring session,
/// you may have to call this multiple times as well.
///
/// @param session Pointer to a ccl_session_t.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int ccl_session_player_detach (ccl_session_t *session);

/// @brief Notify Conviva that preroll advertisement has started.
///
/// Use right before playing preroll advertisement.
///
/// @param session Pointer to a ccl_session_t.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int ccl_session_ad_start (ccl_session_t *session);

/// @brief Notify Conviva that a preroll ad has ended.
///
/// Use right after playing preroll advertisement.
///
/// @param session Pointer to a ccl_session_t.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int ccl_session_ad_end (ccl_session_t *session);

/// @brief Notify Conviva that an error has occurred.
///
/// To report errors from the video player, use set_error instead.
///
/// @param session Pointer to a ccl_session_t.
/// @param error_message A message describing the error.
/// @param is_fatal Whether the error can prevent playback altogether. When in doubt, set to true.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
/// @warning We strongly recommend sticking to static error messages like error codes.<br>
/// Including dynamic variables like user ID or memory addresses makes spotting error patterns much harder.
extern int ccl_session_report_error (ccl_session_t *session, const char *error_message, int is_fatal);

/// @brief Report a custom event to Conviva.
///
/// Part of the Conviva Player Insight feature.<br>
/// Each event has a name and a list of key-value pair attributes.
///
/// @param name Name of the event.
/// @param attributes Optional. Attributes associated with the event.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
/// @note This method can be used without an active monitoring session.
extern int ccl_send_event (const char *name, ccl_dictionary_t *attributes);

/// @brief Report a custom event to Conviva.
///
/// Part of the Conviva Player Insight feature.<br>
/// Each event has a name and a list of key-value pair attributes.
///
/// @param name Name of the event.
/// @param attributes Optional. Attributes associated with the event.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
/// @note This method can be used only with an active monitoring session.
extern int ccl_session_send_event(ccl_session_t *session, const char *name, ccl_dictionary_t *attributes);

/// @brief Update metadata content for the session.
///
/// NOTE: Only those metadata values that were not previously set are updated.
///
/// @param session Pointer to a ccl_session_t.
/// @param content_info Metadata associated with the content to be monitored.
extern void ccl_session_update_content_info(ccl_session_t *session, const ccl_content_info_t *content_info);

/// @brief Notify a change of network connection type.
///
/// The type of network connection can be "3G", "4G", "WiFi", "LTE",
/// and etc.  When the type is unknown, set "Other".
///
/// @param type network connection type
extern void ccl_notify_network_connection_type(const char *type);

/// @brief Notify a change of network wireless signal strength.
///
/// @param value Signal strength.
extern void ccl_notify_network_signal_strength(double value);

/// @brief Notify a change of WiFi SSID.
///
/// @param ssid WiFi SSID.
//extern void ccl_notify_network_wifi_ssid(const char *ssid);

/// @brief Notify a change of WiFi Link Encryption.
///
/// Example values are "WEP", "WEP2", "WPA", "WPA2".
///
/// @param name Link encryption.
extern void ccl_notify_network_wifi_link_encryption(const char *name);

/// @brief Notify Conviva of a video resolution change.
///
/// @param session Pointer to a ccl_session_t.
/// @param width Width of video resolution.
/// @param height Height of video resolution.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int ccl_session_set_video_size(ccl_session_t *session, int width, int height);

/// @brief Gets the Conviva session ID for a session.
///
/// @param session Pointer to a ccl_session_t.
/// @return 
/// - Session Id of CCL session
/// @note This API shall be called after session create and before session destroy
extern unsigned int ccl_session_get_session_id(ccl_session_t *session);

/// @brief Gets the Conviva Client ID.
///
/// @return 
/// - Returns pointer to a string which represents client Id
/// @note This API shall be called after ccl_init only
extern char* ccl_get_client_id(void);

/// @brief Informs content session that the ad break has started
///
/// @param ad_type specifies type of the ad (server side / client side);
/// @param ad_player informs Conviva SDK which player is used to play the ads - the same as main video content or separate instance.
/// @param pod_info (optional) pod information can be passed
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int report_ad_break_started(ccl_session_t *session, ad_player_t ad_player, ad_type_t ad_type, ad_pod_info_t *pod_info);

/// @brief Informs content session that the ad break has ended
///
/// @param ad_type specifies type of the ad (server side / client side);
/// @param ad_player informs Conviva SDK which player is used to play the ads - the same as main video content or separate instance.
/// @param pod_info (optional) pod information can be passed
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int report_ad_break_ended(ccl_session_t *session, ad_player_t ad_player, ad_type_t ad_type, ad_pod_info_t *pod_info);

/// @brief creates tracker for eco
///
/// @param app_name specifies name of the application ;
/// @param user_id  (optional) specifies the current user of the application.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int cat_start_tracker(char* app_name, char* user_id);

/// @brief stop the app tracker
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
extern int cat_stop_tracker(void);

#endif /* CCL_H */

/// @}
