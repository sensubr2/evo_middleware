#ifndef CCLPROTOCOL_H
#define CCLPROTOCOL_H

#include "session.h"

typedef struct ccl_protocol ccl_protocol_t;

#define DEFAULT_MAX_HEARTBEAT_INFOS 2
#define BACKEND_RESPONSE_PENDING "pending"

/**
 * Capabilities of the multimedia player
 */
typedef enum {

    /**
     * For global sessions
     */
    CCL_CAPABILITY_GLOBAL           = 0x0000,

    /**
     * Multimedia player provides reporting on video content.
     */
    CCL_CAPABILITY_VIDEO            = 0x0001,

    /**
     * Multimedia player provides reporting on video content quality.
     */
    CCL_CAPABILITY_QUALITY_METRICS  = 0x0002,

    /**
     * Multimedia player provides reporting on video content bitrate.
     */
    CCL_CAPABILITY_BITRATE_METRICS  = 0x0004

} ccl_capability_t;

/**
 * Protocol interface which allows the different version of CWS.
 */
struct ccl_protocol {

    /**
     * Protocol version.
     */
    const char *version;

    /**
     * Platform metadata.
     */
    ccl_platform_metadata_t *platform_metadata;

#ifndef BUILD_APP_ONLY
    /**
     * Creates a Heartbeat from the session and returns a JSON string
     * which is transmittable to the Conviva server over HTTP.
     * @param session a session object
     * @return a pointer to string
     */
    char * (*compose_request) (ccl_session_t *session);

    /**
     * Parses a response string from the Conviva server.  The response
     * contains data which will change the behaviour of the library.
     * @param session a session object
     * @param response a string from the server
     * @param response_length size of response string
     * @return 0 on success, -1 on failure
     */
    int (*parse_response) (const char *response, unsigned int response_length);

    /**
     * Creates a Heartbeat object for a playstate change event.
     * @param session a session object
     * @param new_state a new state
     * @param old_state an old state
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_playstate_change_event) (ccl_session_t *session, ccl_player_state_t new_state, ccl_player_state_t old_state);

    /**
     * Creates a Heartbeat object for a bitrate change event.
     * @param session a session object
     * @param newbitrate a new bitrate
     * @param oldbitrate an old bitrate
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_bitrate_change_event) (ccl_session_t *session, int newbitrate, int oldbitrate);

    /**
     * Creates a Heartbeat object for a pause join event.
     * @param session a session object
     * @param newstate boolean value, 1 for TRUE, 0 for FALSE
     * @param oldsate boolean value, 1 for TRUE, 0 for FALSE
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_pausejoin_change_event) (ccl_session_t *session, int newstate, int oldstate);

    /**
     * Creates a Heartbeat object for a resource change event.
     * @param session a session object
     * @param newresource a string of a new resource name
     * @param oldresource a string of an old resource name
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_resource_change_event) (ccl_session_t *session, const char *newresource, const char *oldresource);

    /**
     * Creates a Heartbeat object for a CDN name change event.
     * @param session a session object
     * @param newcdn a string of a new cdn name
     * @param oldcdn a string of an old cdn name
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_cdn_name_change_event) (ccl_session_t *session, const char *newcdn, const char *oldcdn);

    /**
     * Creates a Heartbeat object for an asset name change event.
     * @param session a session object
     * @param newname a string of a new asset name
     * @param oldname a string of an old asset name
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_asset_name_change_event) (ccl_session_t *session, const char *newname, const char *oldname);

    /**
     * Creates a Heartbeat object for a tag change event.
     * @param session a session object
     * @param newtags a Dictionary which contains new tags
     * @param oldtags a Dictionary which contains old tags
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_tags_change_event) (ccl_session_t *session, ccl_dictionary_t *newtags, ccl_dictionary_t *oldtags);

    /**
     * Creates a Heartbeat object for an error message event.
     * @param session a session object
     * @param error an error message
     * @param is_fatal a boolean integer, 1 for fatal, 0 for not fatal
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_error_event) (ccl_session_t *session, const char *error, int is_fatal);

    /**
     * Creates a Heartbeat object for a custom event.
     * @param session a session object
     * @param name a name of the event
     * @param event a Dictionary which contains the event
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_custom_event) (ccl_session_t *session, const char *name, ccl_dictionary_t *event);

    /**
     * Creates a Heartbeat object for a session end event.
     * @param session a session object
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_session_end_event) (ccl_session_t *session);

    /**
     * Formats a log message for CWS.
     * @param session a session object
     * @param flag a flag string, ERROR is currently defined
     * @param message a log message
     * @return a formatted log string
     */
    char * (*compose_log_message) (ccl_session_t *session, const char *flag, const char *message);

    /**
     * Returns a platform metadata in the dictionary format.  The memory
     * of this returned dictionary will be consumed by the caller
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_platform_metadata) (void);

    /**
     * Creates a seek event
     * @param session a session object
     * @param actiontype one of the action types defined in ccl_notifier
     * @param seektoposition seek to position
     * @return Dictionary on success, NULL on failure
     * @note cws 2.2
     */
    ccl_dictionary_t * (*compose_seek_event) (ccl_session_t *session, int actiontype, int seektoposition);

    /**
     * Creates a data samples
     * @param session a session object
     * @return Dictionary on success, NULL on failure
     * @note cws 2.2
     */
    ccl_dictionary_t * (*compose_datasamples_event) (ccl_session_t *session);

    /**
     * Creates a viewer id change event
     * @param session a session object
     * @param newid new id
     * @param oldid old id
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_viewer_id_change_event) (ccl_session_t *session, const char *newid, const char *oldid);

    /**
     * Creates a player name change event
     * @param session a session object
     * @param newname new name
     * @param oldname old name
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_player_name_change_event) (ccl_session_t *session, const char *newname, const char *oldname);

    /**
     * Creates a stream url change event
     * @param session a session object
     * @param newurl new url
     * @param oldurl old url
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_stream_url_change_event) (ccl_session_t *session, const char *newurl, const char *oldurl);

    /**
     * Creates a video width change event
     * @param session a session object
     * @param newwidth new width
     * @param oldwidth old width
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_video_width_change_event) (ccl_session_t *session, int newwidth, int oldwidth);

    /**
     * Creates a video height change event
     * @param session a session object
     * @param newheight new height
     * @param oldheight old height
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_video_height_change_event) (ccl_session_t *session, int newheight, int oldheight);

    /**
     * Creates a network connection type change event
     * @param session a session object
     * @param newtype new connection type
     * @param oldtype old connection type
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_network_connection_type_change_event) (ccl_session_t *session, const char *newtype, const char *oldtype);

    /**
     * Creates a WiFi link encryption change event
     * @param session a session object
     * @param newname new name
     * @param oldname old name
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_wifi_link_encryption_change_event) (ccl_session_t *session, const char *newname, const char *oldname);

    /**
     * Creates a WiFi ssid change event
     * @param session a session object
     * @param newid new ssid
     * @param oldid old ssid
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4
     */
    ccl_dictionary_t * (*compose_wifi_ssid_change_event) (ccl_session_t *session, const char *newid, const char *oldid);

    /**
     * Creates an islive change event
     * @param session a session object
     * @param newvalue new value
     * @param oldvalue old value
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4 for mutable metadata update
     */
    ccl_dictionary_t * (*compose_islive_change_event) (ccl_session_t *session, int newvalue, int oldvalue);

    /**
     * Creates a content length change event
     * @param session a session object
     * @param newvalue new value
     * @param oldvalue old value
     * @return Dictionary on success, NULL on failure
     * @note cws 2.4 for mutable metadata update
     */
    ccl_dictionary_t * (*compose_content_length_change_event) (ccl_session_t *session, int newvalue, int oldvalue);

    /**
     * Creates a Heartbeat object for an average bitrate change event.
     * @param session a session object
     * @param newbitrate a new bitrate
     * @param oldbitrate an old bitrate
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_average_bitrate_change_event) (ccl_session_t *session, int newbitrate, int oldbitrate);


    /**
     * Creates a Heartbeat object for metadata change event.
     * @param session a session object
     * @param new Metadata dictionary.
     * @param old Metadata dictionary.
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_state_change_event_meta_data) (ccl_session_t *session, ccl_dictionary_t *newData, ccl_dictionary_t *oldData);

    /**
     * Creates a Heartbeat object for a CDN Server IP change event.
     * @param session a session object
     * @param newCDNServerIP a string of a new CDN Server IP
     * @param oldCDNServerIP a string of an old CDN Server IP
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_CDNServerIP_change_event) (ccl_session_t *session, const char *newCDNServerIP, const char *oldCDNServerIP);

    /**
     * Creates a Heartbeat object for an encoded framerate change event.
     * @param session a session object
     * @param newbitrate a new encoded framerate
     * @param oldbitrate an old encoded framerate
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_efps_change_event) (ccl_session_t *session, int newefps, int oldefps);

    /**
     * Creates a Heartbeat object for an dropped frame total change event.
     * @param session a session object
     * @param newDropFrameTotal a new dropped frame total value
     * @param oldDropFrameTotal an old dropped frame total value
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_dropped_frame_total_change_event) (ccl_session_t *session, int newDropFrameTotal, int oldDropFrameTotal);

    /**
     * Creates a Heartbeat object for an dropped frame count change event.
     * @param session a session object
     * @param newDropFrameTotal a new dropped frame count value
     * @param oldDropFrameTotal an old dropped frame count value
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_dropped_frame_count_change_event) (ccl_session_t *session, int newDropFrameCount, int oldDropFrameCount);

    /**
     * Creates a Heartbeat object for subtitle and audio language change event.
     * @param session a session object
     * @param key langauge tpe
     * @param newstate new language .
     * @param oldstate old language.
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_cal_sl_al_change_event) (ccl_session_t *session, const char* key, void *newstate, void *oldstate);


    /**
     * Creates a Heartbeat object for dck value change event.
     * @param session a session object
     * @param newDckvalue a string of a new DCK value
     * @param oldDckvalue a string of an old DCK value
     * @return Dictionary on success, NULL on failure
     */
    ccl_dictionary_t * (*compose_dck_change_event) (ccl_session_t *session, const char *newDckvalue, const char *oldDckvalue);
#endif /*!BUILD_APP_ONLY*/


};

extern const char * device_type_to_string(ccl_device_type_t device_type);
extern const char * device_category_to_string(ccl_device_category_t device_category);


/**
 * A pointer to the global protocol object.
 */
extern ccl_protocol_t *gProtocol;

#endif /* CCLPROTOCOL_H */
