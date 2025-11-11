#ifndef CCLSESSION_H
#define CCLSESSION_H

#include "ccl.h"
#include "queue.h"
#include "ccl_bidid.h"


#define CCL_EVENT_TYPE_MAX_LENGTH  3

#define CCL_V2E_VIDEO_ATTEMPT           "c3.video.attempt"
#define CCL_V2E_VIDEO_ERROR             "c3.video.error"
#define CCL_V2E_VIDEO_PLAY              "c3.video.play"
#define CCL_V2E_VIDEO_PAUSE             "c3.video.pause"
#define CCL_V2E_VIDEO_END               "c3.video.end"
#define CCL_V2E_VIDEO_BUFFERING         "c3.video.buffering"
#define CCL_V2E_VIDEO_BR_SWITCH         "c3.video.bitrate_switch"
#define CCL_V2E_VIDEO_CONTENT_INFO      "c3.video.set_content_info"
#define CCL_V2E_VIDEO_CUSTOM_EVENT      "c3.video.custom_event"
#define CCL_V2E_AD_START                "c3.ad.ad_break_start"
#define CCL_V2E_AD_END                  "c3.ad.ad_break_end"
#define CCL_V2E_SDK_CUSTOM_EVENT        "c3.sdk.custom_event"


/**
 * Session Type
 */
typedef enum ccl_session_type {

    CCL_SESSION_VIDEO   = 101,
    CCL_SESSION_AD,
    CCL_SESSION_GLOBAL,
    CCL_SESSION_GLOBAL_IPV4,
    CCL_SESSION_GLOBAL_IPV6
}ccl_session_type_t;

/**
 * Input to create session.
 */
typedef struct ccl_session_info {

     unsigned int         associate_session_id;
     ccl_session_type_t   session_type;
     //TODO:
}ccl_session_info_t;

/**
 * Session structure, a main object of this library, which keeps the
 * state of the client.
 */
struct ccl_session {
    /** Session id, sequentially assigned */
    unsigned int          session_id;
    /** Hearbeat sequntial number */
    unsigned int          heartbeat_number;
    /** Event sequntial number */
    unsigned int          event_number;
    /** A boolean flag indicating send logs */
    int                   send_logs;
    /** Session Type */
    ccl_session_type_t    session_type;
    /** True on a global session */
    //int                   is_global;
    /** True if the session includes live content, and false otherwise. */
    int                   is_live;
    /** Monitor object */
    ccl_notifier_context_t *monitor;
    /** Heartbeat timer */
    void                 *timer;
    /** Queue to store events */
    ccl_queue_t          *event_queue;
    /** Queue to store logs */
    ccl_queue_t          *log_queue;
    /** A unique identifier for the content, preferably human-readable. */
    char                 *asset_name;
    /** A string identifying the viewer - ip address, internal ID etc. Optional. */
    char                 *viewer_id;
    /** A string identifying the player in use, preferably human-readable. */
    char                 *player_name;
    /** Url string for the stream */
    char                 *stream_url;
    /** Client's customized data */
    ccl_dictionary_t     *tags;
    /** DCK value **/
    char                 dck_value[CCL_BIDID_MAX_SIZE];
    /** Timestamp when the session is started */
    uint64_t              starttime;
    /** Content length in millisecond */
    int                   content_length;
    /** Encoded framerate */
    int                   encoded_fps;
    /** Width of video dimension */
    int                   video_width;
    /** Height of video dimension */
    int                   video_height;
    /** Associate Session id */
    unsigned int          associate_sid;
    /** Max HB Infos */
    int                   max_hbinfos;
    /** HB Infos */
    ccl_queue_t           *hbinfos_queue;

    /** Audio Language */
    char                  *audio_lang;
     /** Subtitle Language */
    char                  *subtitle_lang;
     /** Caption Language */
    char                  *caption_lang;

    /*Ignore Play state*/
    int                   ignore_player_state;

    /*Ignore Bitrate and resource */
    int                   ignore_bitrate_and_resource;
    /*Ignore Framerate and duration */
    int                   ignore_framerate_and_duration;
    
    /*Ignore Error */
    int                   ignore_error;
    /* Lock for monitor */
    void                  *monitor_lock;
};

typedef struct ccl_app_event {
    /**  Event Type */
    char                  event_type[CCL_EVENT_TYPE_MAX_LENGTH];
    /** Heartbeat timer */
    void                 *timer;
    /** Queue to store events */
    ccl_queue_t          *payload_queue;
    /** Queue to store logs */
    ccl_queue_t          *contexts_queue;

    /** Device Timestamp */
    uint64_t       event_occur_time;

}ccl_app_event_t;


struct ccl_global_metadata {
    /** ssid string */
    char                 *wifi_ssid;
    /** link encryption */
    char                 *wifi_link_encryption;
    /** type of the network connectivity */
    char                 *network_connection_type;
    /** detected signal strength RSSI */
    double                network_signal_strength;
};

typedef struct ccl_video_to_app_events {
    char *name;
    char *custom_event_name;
    char *custom_event_data;
    char *error;
    int fatal;
    char *old_state;
    char *new_state;
}ccl_video_to_app_events_t;


typedef struct ccl_global_metadata ccl_global_metadata_t;

extern ccl_global_metadata_t *pGlobalMetadata;

/**
 * Initializes the session component.
 */
extern int ccl_session_init(void);

/*
 * Deinitializes the session component.
 */
extern void ccl_session_done(void);

/**
 * Returns all sessions currently available.  The caller must free a
 * returned pointer to an array.
 * @param size a pointer to the size of the sessions to return
 * @return an array of the sessions
 */
extern ccl_session_t **ccl_session_get_sessions(int *size);

/**
 * Returns a session object by the session id.
 * @param session_id a session id
 * @return a session pointer for the session id.
 */
extern ccl_session_t *ccl_session_get(unsigned int session_id);

/**
 * Creates a session.  If this is a global session, the content info
 * will not be set.  If this is not a global session, the content info
 * must be set.
 *
 * @param session_info a pointer to the session info structure
 * @param info a pointer to the content info structure
 * @return a new session object
 */
extern ccl_session_t *ccl_session_allocate(ccl_session_info_t *session_info, ccl_content_info_t *info);

/**
 * Frees the session.
 * @param session a session object
 */
extern void ccl_session_free(ccl_session_t *session);

/**
 * Starts the session timer for heartbeat.
 * @param session a session object
 */
extern int ccl_session_start(ccl_session_t *session);

/**
 * Stops the session timer for heartbeat.
 * @param session a session object
 */
extern int ccl_session_stop(ccl_session_t *session);

/**
 * Attaches the client implementatio of the Player interface to the session.
 *
 * @param session the session object
 * @param player_interface the client implementatio of the Multimedia interface
 * @param player_data the client data
 */
extern int ccl_session_attach_streamer(ccl_session_t *session, const ccl_player_t *player_interface, void *player_data);

/**
 * Detaches a streamer from the session.
 * @param session the session object
 */
extern int ccl_session_detach_streamer(ccl_session_t *session);

/**
 * Sends a true pauseJoin message to the server via monitor.
 * @param session the session object
 */
extern int ccl_session_ad_start(ccl_session_t *session);

/**
 * Sends a false pauseJoin message to the server via monitor.
 * @param session the session object
 */
extern int ccl_session_ad_end(ccl_session_t *session);

/**
 * Sets the Conviva Bid Id.
 * @param session the session object
 * @param dck_value DCK va;ue to updated.
 */
extern void ccl_session_set_bidid(ccl_session_t *session, const char *dck_value);

/**
 * Sends a log message to the server.
 * @param session the session object
 * @param flag a flag string indicating what type of the messsage, ERROR or not.
 * @param message a log message string
 */
extern void ccl_session_log(ccl_session_t *session, const char *flag, const char* message);

/**
 * Sends the client data to the server.
 * @param session the session object
 * @param name an event name
 * @param event an event as a Dictionary
 * @return 0 on success, -1 on failure.
 */
extern int ccl_session_send_event_internal(ccl_session_t *session, const char *name, ccl_dictionary_t *event);

/**
 * Updates the heartbeat interval of the all sessions.
 * @param millisecond a new heartbeat interval in milliseconds
 */
extern void ccl_session_change_heartbeat_interval(unsigned int millisecond);

/**
 * Sends a heartbeat synchronously.
 * @param session the session object
 */
extern void ccl_session_send_heartbeat(ccl_session_t *session);

/**
 * Retrieves all the events in the event queue and flushes the event queue.
 * @param session the session object
 * @return a pointer to the Dictionary which contains a list of the events in the Queue
 */
extern ccl_dictionary_t **ccl_session_flush_event_queue(ccl_session_t *session);

/**
 * Retrieves all the log messages in the event queue and flushes the log queue.
 * @param session the session object
 * @return a pointer to the string array which contains a list of the log strings in the queue
 */
extern char **ccl_session_flush_log_queue(ccl_session_t *session);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param new_state a new state
 * @param old_state an old state
 */
extern void ccl_session_playstate_change_event(ccl_session_t *session, ccl_player_state_t new_state, ccl_player_state_t old_state);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newbitrate a new bitrate
 * @param oldbitrate an old bitrate
 */
extern void ccl_session_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newstate boolean value, 1 for TRUE, 0 for FALSE
 * @param oldstate boolean value, 1 for TRUE, 0 for FALSE
 */
extern void ccl_session_pausejoin_change_event(ccl_session_t *session, int newstate, int oldstate);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newresource a string of a new resource name
 * @param oldresource a string of an old resource name
 */
extern void ccl_session_resource_change_event(ccl_session_t *session, const char *newresource, const char *oldresource);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newcdn a string of a new cdn name
 * @param oldcdn a string of an old cdn name
 */
extern void ccl_session_cdn_name_change_event(ccl_session_t *session, const char *newcdn, const char *oldcdn);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newname a string of a new asset name
 * @param oldname a string of an old asset name
 */
extern void ccl_session_asset_name_change_event(ccl_session_t *session, const char *newname, const char *oldname);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newtags a Dictionary which contains new tags
 * @param oldtags a Dictionary which contains old tags
 */
extern void ccl_session_tags_change_event(ccl_session_t *session, ccl_dictionary_t *newtags, ccl_dictionary_t *oldtags);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newbitrate a new bitrate
 * @param oldbitrate an old bitrate
 */
extern void ccl_session_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param error an error message
 * @param is_fatal a boolean flag indicating whether the error is a fatal message or not
 */
extern void ccl_session_error_event(ccl_session_t *session, const char *error, int is_fatal);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param name a name of the event
 * @param event a Dictionary which contains the event
 */
extern void ccl_session_custom_event(ccl_session_t *session, const char *name, ccl_dictionary_t *event);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 */
extern void ccl_session_end_event(ccl_session_t *session);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newwidth new width
 * @param oldwidth old width
 */
extern void ccl_session_video_width_change_event(ccl_session_t *session, int newwidth, int oldwidth);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newheight new height
 * @param oldheight old height
 */
extern void ccl_session_video_height_change_event(ccl_session_t *session, int newheight, int oldheight);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newtype new type
 * @param oldtype old type
 */
extern void ccl_session_network_connection_type_change_event(ccl_session_t *session, const char *newtype, const char *oldtype);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newname new name
 * @param oldname old name
 */
extern void ccl_session_wifi_link_encryption_change_event(ccl_session_t *session, const char *newname, const char *oldname);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newid new id
 * @param oldid old id
 */
extern void ccl_session_wifi_ssid_change_event(ccl_session_t *session, const char *newid, const char *oldid);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param actiontype action type
 * @param seektoposition seek to position
 */
extern void ccl_session_seek_event(ccl_session_t *session, int actiontype, int seektoposition);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 */
extern void ccl_session_datasamples_event(ccl_session_t *session);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newid new id
 * @param oldid old id
 */
extern void ccl_session_viewer_id_change_event(ccl_session_t *session, const char *newid, const char *oldid);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newname new name
 * @param oldname old name
 */
extern void ccl_session_player_name_change_event(ccl_session_t *session, const char *newname, const char *oldname);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newurl new url
 * @param oldurl old url
 */
extern void ccl_session_stream_url_change_event(ccl_session_t *session, const char *newurl, const char *oldurl);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newvalue new value
 * @param oldvalue old value
 */
extern void ccl_session_islive_change_event(ccl_session_t *session, int newvalue, int oldvalue);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newvalue new value
 * @param oldvalue old value
 */
extern void ccl_session_content_length_change_event(ccl_session_t *session, int newvalue, int oldvalue);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newbitrate a new bitrate
 * @param oldbitrate an old bitrate
 */
extern void ccl_session_average_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newCDNServerIP a new CDN Server IP
 * @param oldCDNServerIP an old CDN Server IP
 */
extern void ccl_session_CDNServerIP_change_event(ccl_session_t *session, const char *newCDNServerIP, const char *oldCDNServerIP);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newefps a new ecoded frame rate
 * @param oldefps an old encoded frame rate
 */
extern void ccl_session_efps_change_event(ccl_session_t *session, int newefps, int oldefps);

/**
 * Creates and stores a new metadata changes in the session's event queue.
 * @param session the session object
 * @param newMetaData a new Metadata dictionary.
 * @param oldMetaData an old Metadata dictionary.
 */
extern int ccl_session_meta_data_change_event(ccl_session_t *session, ccl_dictionary_t *newMetaData, ccl_dictionary_t *oldMetaData);
/**
 * Creates and stores a new data changes for subtitle audio and cc in the session's event queue.
 * @param session the session object
 * @param newstate new language
 * @param oldstate old language
 */
extern int ccl_session_cal_sl_al_change_event(ccl_session_t *session, const char* key, void *newstate, void *oldstate);

/**
 * Creates and stores a new dropped frames total changes in the session's event queue.
 * @param session the session object
 * @param newvalue dropped frames total value.
 * @param oldvalue dropped frames total value.
 */
extern void ccl_session_dropped_frame_total_change_event(ccl_session_t *session, int newvalue, int oldvalue);

/**
 * Creates and stores a new dropped frames count changes in the session's event queue.
 * @param session the session object
 * @param newvalue dropped frames count value.
 * @param oldvalue dropped frames count value.
 */
extern void ccl_session_dropped_frame_count_change_event(ccl_session_t *session, int newvalue, int oldvalue);

/**
 * Update HB Infos with the heartbeat response received.
 * @param sessionId the session ID
 * @param seq_num HB response sequence number.
 * @param error HB response error.
 * @param time HB response time.
 */
extern void ccl_session_update_hbinfos_with_response(unsigned int sessionId, int seq_num, const char *error, unsigned int time);

/**
 * Informs if the session is a global / hinted global session or Video / AD session
 *
 * @param session the session object
 * @return 1 if global session else 0
 */
extern int ccl_session_is_global(ccl_session_t *session);

/**
 * Creates and stores a new event in the session's event queue.
 * @param session the session object
 * @param newDCKValue a new DCK value
 * @param oldDCKValue an old DCK value
 */
extern void ccl_session_dck_change_event(ccl_session_t *session, const char *newDCKValue, const char *oldDCKValue);
extern int ccl_session_ad_break_started(ccl_session_t *session, ad_player_t ad_player, ad_type_t ad_type, ad_pod_info_t *pod_info);
extern int ccl_session_ad_break_ended(ccl_session_t *session, ad_player_t ad_player, ad_type_t ad_type, ad_pod_info_t *pod_info);

#endif /* CCLSESSION_H */
