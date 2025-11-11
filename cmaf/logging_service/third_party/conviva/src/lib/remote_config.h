#ifndef REMOTECONFIG_H
#define REMOTECONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"

extern ccl_platform_t *gPlatformIf;

/* mutex for eco enable */
extern void *gCatRcLock;


// Remote Configuration Keys
#define CAT_RC_KEY_NAMESPACE            "namespace"
#define CAT_RC_KEY_CFG_VERSION          "configurationVersion"
#define CAT_RC_KEY_CRI                  "cri"
#define CAT_RC_VAL_NAMESPACE            "CAT"

#define CAT_RC_KEY_CFG_BUNDLE           "configurationBundle"
#define CAT_RC_KEY_TRACKER_CONF         "trackerConfiguration"

#define CAT_RC_KEY_APP_CTX              "applicationContext"
#define CAT_RC_KEY_PLATFORM_CTX         "platformContext"
#define CAT_RC_KEY_SCREEN_CTX           "screenContext"
#define CAT_RC_KEY_DEEPLINK_CTX         "deepLinkContext"
#define CAT_RC_KEY_SCREEN_VIEW          "screenViewAutotracking"
#define CAT_RC_KEY_LIFECYCLE            "lifecycleAutotracking"
#define CAT_RC_KEY_INSTALL              "installAutotracking"
#define CAT_RC_KEY_EXCEPTION            "exceptionAutotracking"
#define CAT_RC_KEY_DIAGNOSTIC           "diagnosticAutotracking"
#define CAT_RC_KEY_CLICK                "userClickAutotracking"
#define CAT_RC_KEY_DEEPLINK             "deepLinkAutotracking"
#define CAT_RC_KEY_PERIODIC_HEARTBEAT   "enablePeriodicHeartbeat"
#define CAT_RC_KEY_PH_INTERVAL          "periodicHeartbeatInterval"
#define CAT_RC_KEY_PH_DELAY             "periodicHeartbeatDelay"
#define CAT_RC_KEY_ANR                  "anrTracking"


#define CAT_RC_KEY_NW_CONFIG            "networkConfiguration"
#define CAT_RC_KEY_NW_ENDPOINT          "endpoint"
#define CAT_RC_KEY_NW_METHOD            "method"
#define CAT_RC_KEY_NW_MEND              "mend"
#define CAT_RC_KEY_NW_ENC               "enc"

#define CAT_RC_KEY_EVENT_CONFIG         "customEventTrackingConfiguration"

#define CAT_RC_KEY_BLOCKLIST            "blocklist"
#define CAT_RC_KEY_ENABLED              "enabled"
#define CAT_RC_KEY_TGT_URL              "targetUrl"
#define CAT_RC_KEY_PREF                 "pref"

#define CAT_RC_KEY_NW_TRACK_CONFIG      "networkRequestTrackingConfiguration"
#define CAT_RC_KEY_NWT_COLLECTATTR      "collectattr"
#define CAT_RC_KEY_NWT_CONDITION        "conditions"
#define CAT_RC_KEY_NWT_STATUS_CODE      "responseStatusCode"
#define CAT_RC_KEY_NWT_RQH              "rqh"
#define CAT_RC_KEY_NWT_RQB              "rqb"
#define CAT_RC_KEY_NWT_RSH              "rsh"
#define CAT_RC_KEY_NWT_RSB              "rsb"

#define CAT_RC_KEY_TRACEPARENT_CONFIG   "traceparentconfig"

#define CAT_DEFAULT_CRI_IN_MN               30
#define CAT_DEFAULT_PHB_INTERVAL_S          40
#define CAT_DEFAULT_PHB_DELAY_S             2
#define CAT_DEFAULT_RC_FETCH_DELAY_IN_M     30


#define CAT_APP_RC_FETCH_BASE       "https://rc.conviva.com"
#define CAT_APP_RC_PLATFORM         "c"
#define CAT_MAX_RC_URL_LENGTH       256

typedef struct cat_rc_tracker_config {
    int application_context;
    int platform_context;
    int screen_context;
    int deep_link_context;
    int screen_view_enable;
    int lifecycle_enable;
    int install_enable;
    int exception_enable;
    int user_click_enable;
    int enable_periodic_heartbeat;
    int periodic_heartbeat_interval; // in seconds
    int periodic_heartbeat_delay; // in seconds
    int anr_tracking;
    int deep_link_enable;
    int diagnostic_enable;
}cat_rc_tracker_config_t;

typedef struct cat_rc_nw_config{
    char* endpoint;
    int merge_endpoint;
    char* encoding;
}cat_rc_nw_config_t;

typedef struct cat_rc_ce_config{
    char** blocklist;
    int blocklist_size;
}cat_rc_ce_config_t;

typedef struct cat_rc_nw_req_config {
    int enable;
    char** blocklist;
    int blocklist_size;
    //cat_rc_nw_req_attr_conf_t collect_attr[];
}cat_rc_nw_req_config_t;

// typedef struct cat_rc_nw_req_attr_conf {
//     cat_rc_collect_attr_t attr_obj[];
// }cat_rc_nw_req_attr_conf_t;

// typedef struct cat_rc_collect_attr {
//     cat_rc_conditions_t conditions[];
//     // response header
//     char* rsh[];
//     // responce body
//     char* rsb[];
//     // response header
//     char* rqh[];
//     // response body
//     char* rqb[];
// }cat_rc_collect_attr_t;


// typedef struct cat_rc_conditions {
//     char* target_url[];
//     cat_rc_response_code_t resp_code[];
// }cat_rc_conditions_t;

// typedef struct cat_rc_response_code {
//     int code;
//     char* filter_cond;
// }cat_rc_response_code_t;


// char* get_default_network_block_list(){

//     // Default network blocklist
//     let network_req_blocklist[][]= [
//     "pings.conviva.com".to_string(),
//     "/wsg".to_string(),
//     "/ctp".to_string(),
//     //"conviva.com".to_string(),
//     ".m3u8".to_string(),
//     ".mpd".to_string(),
//     ".ism".to_string(),
//     ".m4".to_string(),
//     ".mp4".to_string(),
//     ".ts".to_string(),
//     ".jpeg".to_string(),
//     ".jpg".to_string(),
//     ".png".to_string(),
//     ".bmp".to_string(),
//     "google-analytics.com".to_string(),
//     "googlesyndication.com".to_string(),
//     "googleapis".to_string(),
//     "stats.g.doubleclick".to_string(),
//     "chartbeat.com".to_string(),
//     "omtrdc.net".to_string(),
//     "app-measurement.com".to_string(),
//     "firebase".to_string(),
//     "newrelic".to_string(),
//     "bitmovin.com/impression".to_string(),
//     "bitmovin.com/analytics".to_string(),
//     "api.segment.io".to_string(),
//     "youbora".to_string(),
//     "hotjar".to_string(),
//     "mixpanel.com".to_string(),
//     "nr-data.net".to_string(),
//     "clevertap".to_string(),
//     "auryc".to_string(),
//     ".aac".to_string(),
//     ".vtt".to_string(),
//     ".googlevideo".to_string(),
//     "webp".to_string(),
//     "appsflyer".to_string(),
//     "facebook".to_string(),
//     "dynatrace".to_string(),
//     "mparticle".to_string(),
//     "npaw".to_string(),
//     "doubleclick".to_string(),
//     ".pdf".to_string(),
//     "bookkeeper".to_string(),
//     "kochava".to_string(),
//     "mp3".to_string(),
//     "marketingcloudapis".to_string(),
//     "demdex".to_string(),
//     "scorecardresearch".to_string(),
//     "lura.live".to_string(),
//     "perimeterx.net".to_string(),
//     "permutive.app".to_string(),
//     "segment.com".to_string(),
//     "vaicore.site".to_string(),
//     "boomtrain".to_string(),
//     "ketchcdn".to_string(),
//     "qualtrics".to_string(),
//     ".svg".to_string(),
//     "amplitude".to_string(),
//     "datadoghq".to_string(),
//     "branch.io".to_string(),
//     "hotjar".to_string(),
//     "splunkcloud".to_string(),
//     "heap.io".to_string(),
//     ];

//     return network_req_blocklist;
// }

typedef struct cat_remote_config {
    // remote configuration version
    int rc_version;
    // cache refresh interval in minutes
    int cri;
    // tracker configuration
    cat_rc_tracker_config_t tracker_config;
    // Network Congfiguration
    cat_rc_nw_config_t nw_config;
    // custom event config
    cat_rc_ce_config_t ce_config;
    // network traking request configuration
    cat_rc_nw_req_config_t nw_req_config;
    // // Trace parent configuration
    // cat_rc_tp_config_t trace_parent_config;
}cat_remote_config_t;

extern cat_remote_config_t* gRemoteConfig;

extern uint64_t gRcLastEpoch;

extern char* gJsonRemoteConfig;

int cat_parse_remote_config(ccl_dictionary_t* new_conf, cat_remote_config_t *curr_conf);
int cat_check_rc_update(char* new_conf, int cur_version);


#endif