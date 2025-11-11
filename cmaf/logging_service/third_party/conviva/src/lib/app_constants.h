#ifndef APPCONSTANTS_H
#define APPCONSTANTS_H

#include <stdint.h>

#include "dictionary.h"
#include "cJSON.h"

#define CAT_APP_GATEWAY_REQ                 "/ctp"
#define CAT_DEFAULT_APP_GATEWAY_URL         "https://appgw.conviva.com"
#define CAT_DEFAULT_APP_GW_WITHOUT_BASE     "appgw.conviva.com"

#define CAT_EVENT_BUFSIZE                   2048

typedef enum cat_event_type {

// Internal SDK Events
    CAT_INT_EVT_APP_INIT,
    CAT_INT_EVT_PHB,
    CAT_INT_EVT_RC_UPDATE,
    CAT_INT_EVT_VIDEO_TO_APP,

// Custom SDK Events
    CAT_EXT_EVT_CUSTOM,
    CAT_EXT_EVT_SCREEN_VIEW,
    CAT_EXT_EVT_NW_REQ,
    CAT_EXT_EVT_APP_INSTALL,
    CAT_EXT_EVT_ANR,
    CAT_EXT_SET_TAG,
    CAT_EXT_UNSET_TAG,
    CAT_EXT_CLEAR_TAG,
    CAT_EXT_EVT_APP_ERROR,
    CAT_EXT_SET_UID
}cat_event_type_t;



/// Use to set the internal event details
typedef struct {
    /** type of the events */
    cat_event_type_t evt_type;
    /** Device Timestamp */
    uint64_t        evt_occur_time;
    /** data related to specific events */
    void            *evt_data;
}cat_event_info_t;

/// Use to set the custom event details
typedef struct {
    /** name of the custom event */
    char *name;
    /** data of the event */
    cJSON *data;
}cat_custom_event_info_t;


// Constants for the schema fields
#define KEY_SC   "sc"
#define KEY_DT     "dt"

#define KEY_CUSTOM_DATA    "data"

#define KEY_SCREEN_VIEW_TITLE   "name"
#define KEY_SCREEN_VIEW_ID   "id"
#define KEY_SCREEN_VIEW_TYPE   "type"
#define KEY_SCREEN_VIEW_previousName   "previousName"
#define KEY_SCREEN_VIEW_previousId   "previousId"
#define KEY_SCREEN_VIEW_previousType   "previousType"
#define KEY_SCREEN_VIEW_transitionType   "transitionType"


#define KEY_TRACKER_VERSION         "tv"
#define KEY_EVENT_TYPE              "e"
#define KEY_PLATFORM                "p"
#define KEY_EVENT_TYPE              "e"
#define KEY_APP_ID                  "aid"
#define KEY_EVENT_ID                "eid"
#define KEY_TNA                     "tna"
#define KEY_UID                     "uid"
#define KEY_STM                     "stm"
#define KEY_DTM                     "dtm"
#define KEY_CONTEXT                 "co"
#define KEY_UE_PR                   "ue_pr"

#define KEY_CLID                    "clid"
#define KEY_CUSTOMER_KEY            "ck"
#define KEY_IID                     "iid"
#define KEY_EVENT_INDEX             "eventIndex"


#define EVENT_TYPE_VALUE            "ue"
#define TNA_VALUE                   "CAT"


#define APP_INIT_EVENT_NAME         "conviva_app_init"
#define KEY_NAME                    "name"
#define KEY_APP_NAME                "app_name"

#define KEY_NW_REQ_URL              "targetUrl"
#define KEY_NW_REQ_METHOD           "method"
#define KEY_NW_REQ_RESP_CODE        "responseStatusCode"
#define KEY_NW_REQ_DURATION         "duration"

#define KEY_ANR_START              "st"
#define KEY_ANR_REASON             "reason"


#define PAYLOAD_SCHEMA                  "sp/pd/1-0-4"
// Schemas for Events
#define UE_EVENT_SCHEMA                 "sp/ue/1-0-0"
#define RAW_EVENT_SCHEMA                "cv/re/1-0-1"
#define PERIODIC_HB_SCHEMA              "cv/phb/1-0-0"
#define APP_INSTALL_EVENT_SCHEMA        "spm/ai/1-0-0"
#define VIDEO_EVENTS_SCHEMA             "cv/ve/1-0-5"
#define SCREEN_VIEW_EVENT_SCHEMA        "spm/sv/1-0-0"
#define NW_REQUEST_EVENT_SCHEMA         "cv/nr/1-0-4"

#define APPLICATION_ERROR_EVENT_SCHEMA  "sp/ae/1-0-2"
// #define DIAGNOSTIC_ERROR_EVENT_SCHEMA   "sp/de/1-0-0"
// #define APPLICATION_FG_EVENT_SCHEMA     "sp/afg/1-0-0"
// #define APPLICATION_BG_EVENT_SCHEMA     "sp/abg/1-0-0"

#define ANR_START_EVENT_SCHEMA          "cv/ans/1-0-0"
// #define BUTTON_CLICK_EVENT_SCHEMA       "cv/bc/1-0-0"
// #define DEEP_LINK_EVENT_SCHEMA          "spm/dlr/1-0-0"


// Schemas for Contexts
#define APP_CONTEXTS_SCHEMA             "sp/ctx/1-0-1"
#define CLID_SCHEMA                     "cv/clid/1-0-2"
#define PLATFORM_CONTEXT_SCHEMA         "sp/mcx/1-0-2"
#define SCREEN_CONTEXT_SCHEMA           "spm/sc/1-0-0"
#define PLATFORM_METADATA_CONTEXT_SCHEMA    "iglu:com.conviva/pm/jsonschema/1-0-2"

#define APPLICATION_CONTEXT_SCHEMA      "spm/app/1-0-0"
#define APP_LOAD_CONTEXT_SCHEMA         "iglu:com.conviva/alt/jsonschema/1-0-0"
// #define DEVICE_PERFORMANCE_CONTEXT_SCHEMA "cv/dpcx/1-0-0"
#define CUSTOM_TAG_CONTEXT_SCHEMA       "cv/ct/1-0-0"
#define SCREEN_LOAD_TIME_CONTEXT_SCHEMA "iglu:com.conviva/slt/jsonschema/1-0-0"
// #define LIFE_CYCLE_CONTEXT_SCHEMA       "spm/al/1-0-0"
// #define DEEP_LINK_CONTEXT_SCHEMA        "spm/dl/1-0-0"


// Application Config keys
// Traceparent Generation 
// #define APP_CFG_TP_GENERATION           "traceparentGeneration"

#endif /* APPCONSTANTS_H*/

/// @}
