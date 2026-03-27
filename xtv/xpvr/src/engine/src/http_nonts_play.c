#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "content_util.h"
#include "apiplay.h"
#include "apievent.h"
#ifdef FEATURE_MULTIDRM_SUPPORT
#include "mdrm_api.h"
#endif
#include "pvr_common.h"
#include "fsm.h"
#include "event.h"
#include "xca.h"
#include "pscca.h"
#include "pvr.h"
#include "rcm.h"
#include "tv_core.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "xtvser_common.h"
#include "http_nonts_play.h"
#include "pscser_common.h"
#include "http_api.h"
#ifdef FEATURE_OPEN_APP_SUPPORT
#include "http_api_async.h"
#endif
#include "system_common.h"
#ifdef FEATURE_ANALYTICS_LOGGER
#include "device.h"
#include "apitype.h"
#include "apierror.h"
#include "apisienq.h"
#include "apisvm.h"
#include "locator.h"
#include "service_common.h"
#include "nwm.h"
#include "mediaplayer.h"
#include "event_logger.h"
#endif
#ifdef FEATURE_VOD_DLD_SUPPORT
/* data provider */
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"
#include "db_client_internal.h"
#include "content_util.h"
#endif
#ifdef FEATURE_OPEN_APP_SUPPORT
#include "common_utils.h"
#endif
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

XDEBUG_DEFINE_FILE("HTTP_NONTS_PLAY", PVR)
#define LOCAL_HOST "http://127.0.0.1"
#define AD_REPORT_EVENT_SEARCH_STRING "event="
#define AD_REPORT_TRACKING_SEARCH_STRING "tracking="
#define AD_REPORT_IMPRESSION_STRING "impression"
#define AD_REPORT_SEARCH_SEPARATOR '&'
#define AD_REPORT_EVENT_SEARCH_STRING_LENGTH 6
#define AD_REPORT_TRACKING_SEARCH_STRING_LENGTH 9
#define AD_REPORT_IMPRESSION_STRING_LENGTH 10
//0..9 number of ads period reported before removing ad period adbreck and adtracking event from master list.
#define AD_PERIOD_REPORTED_BEFORE_REMOVAL_COUNT 9
//Number of ad period events to be removed from from master list.
#define MAX_AD_PERIODS_REMOVAL_COUNT 5 //0..4
#if 0
/* logging to file */
/*
#define LOG_FILE(msg, ...)        do {\
                                        FILE *fp = NULL; \
                                        fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                        if(fp!=NULL){ \
                                            fprintf( \
                                                fp, \
                                                "XPVR: %lu %s %s %d>" msg "\n", \
                                                 OSTimeGet()*10, \
                                                __FILE__, \
                                                __FUNCTION__, \
                                                __LINE__, \
                                                ##__VA_ARGS__);\
                                                fclose(fp);\
                                            } \
                                        } while (0);
*/
ULONG     OSTimeGet(void);
/* Log to stdout */
#define LOG_FILE(msg, ...)        do {\
                                            printf(\
                                                "XPVR: [%lu] %s:%d, %s: " msg "\n", \
                                                 OSTimeGet()*10, \
                                                 __FILE__, \
                                                 __LINE__, \
                                                 __FUNCTION__, \
                                                 ##__VA_ARGS__);\
                                            fflush(stdout);\
                                  } while (0);

#undef XDEBUG_LOW_REPORT_0
#undef XDEBUG_LOW_REPORT_1
#undef XDEBUG_LOW_REPORT_2
#undef XDEBUG_LOW_REPORT_3
#undef XDEBUG_LOW_REPORT_4
#undef XDEBUG_LOW_REPORT_5
#undef XDEBUG_LOW_REPORT_6
#undef XDEBUG_LOW_REPORT_7
#undef XDEBUG_LOW_REPORT_8

#undef XDEBUG_ERROR_0
#undef XDEBUG_ERROR_1
#undef XDEBUG_ERROR_2

#define XDEBUG_LOW_REPORT_0(a, b) LOG_FILE(b)
#define XDEBUG_LOW_REPORT_1(a,b,c) LOG_FILE(b,c)
#define XDEBUG_LOW_REPORT_2(a,b,c,d) LOG_FILE(b,c,d)
#define XDEBUG_LOW_REPORT_3(a,b,c,d,e) LOG_FILE(b,c,d,e)
#define XDEBUG_LOW_REPORT_4(a,b,c,d,e,f) LOG_FILE(b,c,d,e,f)
#define XDEBUG_LOW_REPORT_5(a,b,c,d,e,f,g) LOG_FILE(b,c,d,e,f,g)
#define XDEBUG_LOW_REPORT_6(a,b,c,d,e,f,g,h) LOG_FILE(b,c,d,e,f,g,h)
#define XDEBUG_LOW_REPORT_7(a,b,c,d,e,f,g,h,i) LOG_FILE(b,c,d,e,f,g,h,i)
#define XDEBUG_LOW_REPORT_8(a,b,c,d,e,f,g,h,i,j) LOG_FILE(b,c,d,e,f,g,h,i,j)

#define XDEBUG_ERROR_0(a,b) LOG_FILE(b)
#define XDEBUG_ERROR_1(a,b,c) LOG_FILE(b,c)
#define XDEBUG_ERROR_2(a,b,c,d) LOG_FILE(b,c,d)
#endif

/* Error code for MDRM API failure during Service Certificate/Provisioning/License request. */
#define MDRM_INTERNAL_FAILURE_ERR   (65533)

/* This value is driven based on get play position call interval. The value is in milliseconds */
#define END_DURATION_OFFSET 1000U

/* In case of License error response, the error code will be prefixed by "error:" and hence the ERROR_STR_LEN is defined to be 6 + 1(null terminated) */
#define ERROR_STR_LEN   (7)
#ifndef MAX_SERVICE_CERT_RETRIES
#define MAX_SERVICE_CERT_RETRIES 3
#endif

#ifndef SERVICE_CERT_REQ_RETRY_TIMEOUT
#define SERVICE_CERT_REQ_RETRY_TIMEOUT (1000) /*Time in milli seconds*/
#endif
#define INVALID_TIMER_ID (0xFFFFFFFF)

#define CLASS_ID_VAL_ADBREAK "com.synamedia.dai.adbreak.v2"
#define CLASS_ID_VAL_TRACKING "com.synamedia.dai.tracking"
#define STRING_XMLDATA "xmlData"
#define STRING_MESSAGEDATA "messageData"
#define STRING_CLASSID_VARIANT1 "urn:scte:scte35:2014:xml+bin"
#define STRING_CLASSID_VARIANT2 "urn:scte:scte35:2014:xml+binary"
#define STRING_CLASSID_VARIANT3 "urn:synamedia:dai:2023:measurement"
#define BEGINNING_STRING_TO_REMOVE "<scte35:Binary>"
#define END_STRING_TO_REMOVE "</scte35:Binary>"
#define QUERY_PARAMETER_IDENTIFIER  "?"
#define FRAGMENT_IDENTIFIER         "&"


#ifdef FEATURE_VOD_DLD_SUPPORT
typedef struct planner_prop_value_
{
    EMD_PLANNER_PROP type;
    union
    {
        int32_t int_val;
    } val;
} PLANNER_PROP_VALUE;
#endif

typedef struct _HTTP_NONTS_PLYR_DRMINFO
{
#ifdef FEATURE_MULTIDRM_SUPPORT
    MDRM_API_REQUEST_HANDLE mdrm_request_handle;
    uint8_t no_of_serv_cert_retries;
    XULONG timer_id;
#endif
    char *auth_tokenID;
    char *assetID;
    char *tp_cp_blob;
    int auth_tokenID_length;
    int assetID_length;
    int content_type;
    int error_reason;
    int tp_cp_blob_len;
    PLAYER_DRM_CONTENT_SOURCE_TYPE content_source;
}HTTP_NONTS_PLYR_DRMINFO;

/* Dash Asset details from ABR */
typedef struct _HTTP_NONTS_PLYR_ASSET_DETAILS
{
    PLAYER_ASSET_TYPE assetType;
    unsigned int assetDurationMs;
    unsigned int trickModeAvailable;
    PLAYER_AD_EVENT_LIST adbreaksList;       /*!< List of adbreak events in this asset */
    PLAYER_AD_EVENT_LIST adtrackingList;       /*!< List of tracking events in this asset */
    /* Only once AbrAssetInfo should notify to upper layer.This variable used to control that. */
    XBOOL  isAssetInfoNotified;
    PLAYER_IFRAME_INFO  playerIframeInfo;  /*!< Iframe information only for VOD(DAI/NON-DAI) and cDVR/Restart assets. >*/
}HTTP_NONTS_PLYR_ASSET_DETAILS;

typedef struct _HTTP_NONTS_PLAYER_VIDEO_RESOLUTION_TYPE{
    int  video_h_res;
    int  video_v_res;
    ULONG   bitrate_cap;
}HTTP_NONTS_PLAYER_VIDEO_SELECTION_CAP;

typedef struct _HTTP_NON_TS_PLAYER_DATA_ {
  XULONG   uplayer_id;
  XULONG   player_handle;
  XUSHORT  session_handle;
  XBOOL    in_use;
  XHANDLE  fsm; /* Handle of the state machine that manages playback */
  XULONG   content_url_length;
  XULONG   start_pos;
  XULONG   stop_pos;
  XSHORT   speed_num;
  XUSHORT  speed_den;
  XUCHAR   content_url[MAX_CONTENT_URL_STRING_SIZE];
  XUCHAR   abr_vod_download_dir[MAX_DLD_DIR_PATH_LENGTH + 1]; /* asset directory for playback of vod downloaded content from disk. */
  UBYTE    cont_id[MAX_CONENTID_STRING_SIZE];
  XLONG    last_play_position; // More like 'latest' play position.
  HTTP_NONTS_PLYR_DRMINFO  http_nts_drm_info;
  HTTP_NONTS_PLYR_ASSET_DETAILS http_nts_asset_details;
  XULONG   thumbnail_seek_interval;
  HTTP_NONTS_PLAYER_VIDEO_SELECTION_CAP video_selection_cap; /*maximum capped resolution/bitrate for this session*/
}HTTP_NON_TS_PLAYER_DATA;

/* Possible state machine inputs */
typedef enum E_HTTP_NON_TS_PLAY_INP_ {
  E_HTTP_NON_TS_PLAY_INP_NEW_REQUEST,
  E_HTTP_NON_TS_PLAY_INP_ERROR,
  E_HTTP_NON_TS_PLAY_INP_RUNNING,
  E_HTTP_NON_TS_PLAY_INP_STOPPED,
  E_HTTP_NON_TS_PLAY_INP_STOP_REQUEST,
  E_HTTP_NON_TS_PLAY_INP_DESTROY_SESSION
} E_HTTP_NON_TS_PLAY_INPUT;

typedef enum E_HTTP_NON_TS_PLAY_INT_ST_ {
  E_HTTP_NON_TS_PLAY_INT_ST_NONE,
  E_HTTP_NON_TS_PLAY_INT_ST_STARTING,
  E_HTTP_NON_TS_PLAY_INT_ST_RUNNING,
  E_HTTP_NON_TS_PLAY_INT_ST_STOPPING,
  E_HTTP_NON_TS_PLAY_INT_ST_RELEASING,
} E_HTTP_NON_TS_PLAY_INT_STATES;

typedef enum _HTTP_NON_TS_MSG_TYPE {
  E_HTTP_NON_TS_MSG_TYPE_SESSION_CREATE_SUCCESS = E_PSC_NOTIFY_INTERNAL_HTTP_NON_TS_PLAY_MODULE_RANGE_START,
  E_HTTP_NON_TS_MSG_TYPE_SESSION_DESTROY_SUCCESS,
  E_HTTP_NON_TS_MSG_TYPE_PLAY_SUCCESS,
  E_HTTP_NON_TS_MSG_TYPE_STOP_SUCCESS,
  E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_SUCCESS,
  E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_FAILURE,
  E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_SUCCESS,
  E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_FAILURE,
  E_HTTP_NON_TS_MSG_TYPE_STREAM_STATUS_CHANGE,
  E_HTTP_NON_TS_MSG_TYPE_FAILURE,
  E_HTTP_NON_TS_MSG_TYPE_PLAY_FAILURE,
  E_HTTP_NON_TS_MSG_TYPE_LICENSE_REQUEST,
  E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_REQUEST,
  E_HTTP_NON_TS_MSG_TYPE_LICENSE_RESPONSE,
  E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_RESPONSE,
  E_HTTP_NON_TS_MSG_TYPE_BUFFER_STATUS,
  E_HTTP_NON_TS_MSG_TYPE_COMPONENT_STATUS,
  E_HTTP_NON_TS_MSG_TYPE_NETWORK_STATUS,
  E_HTTP_NON_TS_MSG_TYPE_DISK_STATUS,
  E_HTTP_NON_TS_MSG_TYPE_EVENTSTREAM_INFO,
  E_HTTP_NON_TS_MSG_TYPE_ABR_ASSET_INFO,
  E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST,
  E_HTTP_NON_TS_MSG_TYPE_AD_STARTED,
  E_HTTP_NON_TS_MSG_TYPE_VIDEO_PROFILE_CHANGE,
  E_HTTP_NON_TS_MSG_TYPE_INDEX_RETRIEVAL,
  E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_REQUEST,
  E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_RESPONSE,
  E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_REQUEST,
  E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_RESPONSE,
  E_HTTP_NON_TS_MSG_TYPE_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE,
  E_HTTP_NON_TS_MSG_TYPE_BUFFER_PROGRESS_METADATA
  /* For any new enum parameter , the limit for E_PSC_NOTIFY_INTERNAL_HTTP_NON_TS_PLAY_MODULE_RANGE_END
   * should be increased inc\pscser_common.h and and the new enum should have start with a new range of values
   * Otherwise playback issues we will face it. 
   * Note : Better to test all NONTS basic playback before any change in this enum.
   */
} HTTP_NON_TS_MSG_TYPE;

/* TODO : Refactor ad-reporting */
#ifdef FEATURE_OPEN_APP_SUPPORT

/**
 * @brief Used for relating HTTP status callback to player session and bit more.
 */
typedef struct {
    int playing_index;
    int event_index;
    ULONG position;
    PLAYER_EVENTSTREAM_EVENT_TYPE event_type;
} AD_REPORTING_HTTP_CBContext;

/**
 * @brief Payload for specific sub-tasks to be done on the PSC message
 * #E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST
 */
typedef struct {
    enum {
        REPORT_TRACKING, /**< Report tracking event */
        REPORT_STATUS,   /**< Handle reporting status */
    } type; /**< Sub event type */

    int playing_index; /**< Nonts player session index */

    union {
        struct {
            ULONG position;          /**< Newest position update */
            ULONG previous_position; /**< Saved position prior to newest update */
            ULONG ad_break_start;    /**< Start of Ad break timespan */
            ULONG ad_break_end;      /**< End of Ad break timespan */
        } tracking; /**< Tracking event payload */

        struct {
            int ad_event_type;                            /**< Mostly 'TRACKING' event */
            int ad_event_index;                           /**< Index into adEvent[] related to the callback being notified about. */
            int http_status;                              /**< http status code as reported by http client */
            HTTP_API_Handle_t *http_session_handle;       /**< Handle to http client session used for callback */
            HTTP_API_ASYNC_Event_t http_event;            /**< Top level notification event form HTTP client */
            SYSTEM_STATUS http_api_status;                /**< One of HTTP_API_E_xxx */
            AD_REPORTING_HTTP_CBContext *http_cb_context; /**< Payload used to correlate tracking event and http session. */
        } status; /**< HTTP Callback status payload */
    } v;
} AD_REPORTING_MSG;

#endif

PL_PLAYER_ABR_ASSET_INFO   f_pl_plyr_abr_asset_info = {0};

/* Note:
 * As of now the following states are not yet implemented
 * These notifications are planned to be propagated from AVCU - CORE - XPVR
 * E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED
 * E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_SEGMENT_DOWNLOADED
 * E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_LICENSE_UPDATED
 * E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_ABR_PES_SAMPLE_DELIVERED
 * E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_AVCU_PES_SAMPLE_DELIVERED
 */

/*
+---------------+-----------------+----------------+---------------+--------------------------+
|                               |    HLS Clear       |  HLS Encrypted   |  DASH Widevine      |
+---------------+-----------------+----------------+---------------+--------------------------+
| StartHttpPlay                 |       10           |      10          |           10        |
+---------------------------------------------------------------------------------------------+
| Manifest Download             |       20           |      20          |           20        |
----------------------------------------------------------------------------------------------+
| Segment Download              |       70           |      60          |           60        |
----------------------------------------------------------------------------------------------+
| License                       |       -           |       70          |           70        |
----------------------------------------------------------------------------------------------+
| A/V Samples : ABR to AVCU     |       80           |      80          |           80        |
----------------------------------------------------------------------------------------------+
| A/V Samples :  AVCU to MS     |       90           |      90          |           90        |
----------------------------------------------------------------------------------------------+
| First Frame Presented         |       100          |      100         |           100       |
----------------------------------------------------------------------------------------------+
*/
/* Player buffer progress state machine */
typedef enum _HTTP_NON_TS_BUFFER_PROGRESS_STATE {
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_INITIAL                    = 10,   /* Initial State */
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED        = 20,   /* Manifest Downloaded successfully */
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_SEGMENT_DOWNLOADED         = 60,   /* First segment download notification during start ofthe playback/after underflow recovery */
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_LICENSE_UPDATED            = 70,   /* License Downloaded - applicable only in the case of encrypted content */
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_ABR_PES_SAMPLE_DELIVERED   = 80,   /* First ABR PES sample delivery during start ofthe playback/after underflow recovery */
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_AVCU_PES_SAMPLE_DELIVERED  = 90,   /* First AVCU-MS PES sample delivery during start ofthe playback/after underflow recovery */
  E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_FRAME_PRESENTED            = 100   /* Frame presented during the start ofthe playback/after underflow recovery */
}HTTP_NON_TS_BUFFER_PROGRESS_STATE;

static HTTP_NON_TS_BUFFER_PROGRESS_STATE f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_INITIAL;

PRVFUNC XSTATUS HTTPNonTsPlayUnlock(void);
PRVFUNC XSTATUS HTTPNonTsPlayLock(void);

PRVFUNC void HTTPNonTsStartPlay(HTTP_NON_TS_PLAYER_DATA* session_data);
PRVFUNC void HTTPNonTsHandleRunning(HTTP_NON_TS_PLAYER_DATA* session_data);
PRVFUNC void HTTPNonTsHandleStopping(HTTP_NON_TS_PLAYER_DATA* session_data);
PRVFUNC void HTTPNonTsHandleReleasing(HTTP_NON_TS_PLAYER_DATA* session_data);
PRVFUNC void HTTPNonTsHandleSessionDestroy(HTTP_NON_TS_PLAYER_DATA* session_data);
#ifdef FEATURE_OPEN_APP_SUPPORT
PRVFUNC void HttpAsyncNotificationCBForAdReporting( HTTP_API_Handle_t *session_handle,HTTP_API_ASYNC_Event_t event,
                                                    SYSTEM_STATUS status, void *userData );
PRVFUNC SYSTEM_STATUS performAdReporting(int playing_index, PLAYER_EVENTSTREAM_EVENT_TYPE event_type, int event_index, HTTP_API_Handle_t **http_handle);
static size_t HttpAsyncWriteCBForAdReporting(void *data, size_t data_size, size_t nmemb, void *outstream);
PRVFUNC void HttpHandleReportingStatusMsg(int playing_index, AD_REPORTING_MSG msg);
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
PRVFUNC void UpdatePlannerProptery(uint32_t prog_id, PLANNER_PROP_VALUE *planner_prop_value);
#endif

static FSM_ENTRY HTTP_NON_TS_PLAY_ENTRIES[] = {
    E (E_HTTP_NON_TS_PLAY_INT_ST_NONE,              /* state */
       E_HTTP_NON_TS_PLAY_INP_NEW_REQUEST,          /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_STARTING,          /* new_state */
      (FSM_ACTION) HTTPNonTsStartPlay),             /* action */

    E (E_HTTP_NON_TS_PLAY_INT_ST_NONE,               /* state */
       E_HTTP_NON_TS_PLAY_INP_ERROR,                 /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_NONE,               /* new_state */
      (FSM_ACTION) HTTPNonTsHandleReleasing),        /* action */

    E (E_HTTP_NON_TS_PLAY_INT_ST_STARTING,          /* state */
       E_HTTP_NON_TS_PLAY_INP_RUNNING,              /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_RUNNING,           /* new_state */
      (FSM_ACTION) HTTPNonTsHandleRunning),         /* action */

    E (E_HTTP_NON_TS_PLAY_INT_ST_STARTING,           /* state */
       E_HTTP_NON_TS_PLAY_INP_STOP_REQUEST,          /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_STOPPING,           /* new_state */
      (FSM_ACTION) HTTPNonTsHandleStopping),         /* action */

    E (E_HTTP_NON_TS_PLAY_INT_ST_RUNNING,           /* state */
       E_HTTP_NON_TS_PLAY_INP_STOP_REQUEST,         /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_STOPPING,          /* new_state */
      (FSM_ACTION) HTTPNonTsHandleStopping),        /* action */

    E (E_HTTP_NON_TS_PLAY_INT_ST_STOPPING,          /* state */
       E_HTTP_NON_TS_PLAY_INP_DESTROY_SESSION,      /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_RELEASING,         /* new_state */
      (FSM_ACTION) HTTPNonTsHandleSessionDestroy),  /* action */

    E (E_HTTP_NON_TS_PLAY_INT_ST_RELEASING,         /* state */
       E_HTTP_NON_TS_PLAY_INP_STOPPED,              /* input */
       E_HTTP_NON_TS_PLAY_INT_ST_NONE,              /* new_state */
      (FSM_ACTION) HTTPNonTsHandleReleasing),       /* action */
};

static XBOOL is_play_initialised = XFALSE; /*introduced during MRDVR transfer. */

static HTTP_NON_TS_PLAYER_DATA player_data[HTTP_NON_TS_PLAY_MAX_HANDLES_NUM];
static XPVR_AD_REPORTING_DIAGNOSTICS_LIST ad_reporting_info_list;

static PLAYER_PLUGIN_PARAMS function_table = { XNULL };

static void ConvertIPErrorsToPlayerHTTPErrors(ULONG ip_errors, PLAYER_ERROR_REASON* player_http_errors);
static XSTATUS ConvertIPErrorsToPlayerDRMErrors(ULONG ip_errors, PLAYER_ERROR_REASON* player_drm_errors);


PRVFUNC XBOOL IsLocalHostObject(XCHAR *object_name);
PRVFUNC XSTATUS IsValidNotification(XULONG player_handle, unsigned int* index);
PRVFUNC XSTATUS GetSessionIndexForActivePlayer(XULONG player_handle, int* index);
PRVFUNC XSTATUS CreatePlayerSession(PLUGIN_SESSION_START_PARAM* pl_start_param, XULONG* mw_player_handle, int index);
PRVFUNC XSTATUS ConvertFractionalSpeedToIntegerSpeed(SHORT numerator, USHORT denominator, LONG *p_speed);
PRVFUNC XSTATUS ConvertIntegerSpeedToFractionalSpeed(XSHORT *p_numerator, XUSHORT *p_denominator, LONG speed);
PRVFUNC void HandleCoreHTTPEvents(ULONG event, PL_GENERIC_EVENT_PAYLOAD* payload);
PRVFUNC XSTATUS HTTPNonTsUpdatePlayerData(PLUGIN_SESSION_START_PARAM* pl_start_param,XULONG* mw_player_handle, int index,XULONG mw_player_session_handle);

static const char Base64[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static const char Pad64 = '=';
PUBFUNC XSTATUS CopyRemainingEventStreamData(PLAYER_AD_EVENT_LIST *ad_eventlist,uint32_t Total_AdEventCount,uint32_t removal_count);
PRVFUNC void FreeAdEventList(PLAYER_AD_EVENT_LIST *ad_eventlist);
PRVFUNC void ClearAdEventLists(HTTP_NONTS_PLYR_ASSET_DETAILS *http_nts_asset_details);
PRVFUNC void FreeAdReportingDiagnosticsInfoList(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *ad_reporting_info_list);
PRVFUNC void FreeEventStream(PLAYER_EVENTSTREAM *eventstream);
PRVFUNC int Base64Decode(char const *src, unsigned char *target, size_t targsize);
PRVFUNC uint32_t CalculateBase64DecodeLength(const char* b64data, uint32_t b64data_len);
PRVFUNC XSTATUS Base64decodeEventMessage(const char* b64data, uint32_t b64data_len, unsigned char** base64decoded_data, uint32_t *base64decode_length);
PRVFUNC XSTATUS CopyAdbreakV2XmlAttrValueToAdEventMessage(unsigned char *attrValue, uint32_t attrValueLength,unsigned char **ad_message, uint32_t *messageLength);
PRVFUNC XSTATUS ParseAdEventMessage(PLAYER_DATE_RANGE_INFO *daterange_info, PLAYER_AD_EVENT_INFO *ad_event);
PRVFUNC bool nonDelimitedStrEqual(const char* lhs, uint32_t lhs_size, const char* rhs, uint32_t rhs_size);
PRVFUNC bool nonDelimitedStrEqualWithCase(const char* lhs, uint32_t lhs_size, const char* rhs, uint32_t rhs_size);
PRVFUNC void PopulateAdEventList(PLAYER_EVENTSTREAM *ad_eventstream, HTTP_NONTS_PLYR_ASSET_DETAILS *asset_details, PLAYER_EVENTSTREAM_EVENT_TYPE event_type);
PRVFUNC void ParseEventStream(PLAYER_EVENTSTREAM *ad_eventstream, HTTP_NONTS_PLYR_ASSET_DETAILS *asset_details);
PRVFUNC XBOOL StoreAssetDetails(PL_PLAYER_ASSET_DETAILS *pl_asset_details);
PRVFUNC void StoreAdEventStreamInfo(PL_PLAYER_EVENTSTREAM *ad_eventstream);
PRVFUNC uint32_t ComputeAdResumeDuration(uint32_t resume_pos_in_ms,PLAYER_AD_EVENT_LIST *adbreaksList);
PRVFUNC void StoreBufferProgressMetadata(PL_PLAYER_BUFFER_PROGRESS_METADATA buffer_progress_metadata);
/*List of AD Reporting Diag API's START*/
PRVFUNC void FillAdReportingDiagInfo(HTTP_NONTS_PLYR_ASSET_DETAILS *asset_details,PLAYER_AD_EVENT_LIST *ad_event_list);
PRVFUNC void UpdateAdReportingHttpResponseInfo(uint32_t position,int session_handle,uint32_t http_status_code, int event_index);
PRVFUNC void UpdateAdReportingHttpRequestInfo(XPVR_AD_REPORTING_DATA *ad_reporting_diag, int http_handle, SYSTEM_STATUS sys_status);
PRVFUNC void RemoveAdReportingDiagInfo(uint32_t Total_AdEventCount,uint32_t removal_count);
/*List of AD Reporting Diag API's END*/

#ifdef FEATURE_MULTIDRM_SUPPORT
PRVFUNC XSTATUS GetSessionIndexForActiveMDRMRequest(MDRM_API_REQUEST_HANDLE request_handle, int* index);
PRVFUNC XSTATUS HandleServiceCertificateResponse(MDRM_API_REQUEST_HANDLE requestHandle,PLAYER_PARAMETER *playParam);
PRVFUNC void performServiceCertificateRequest(UBYTE playing_index);
PRVFUNC void performProvisioningRequest(UBYTE playing_index, UBYTE* provision_req_data,
                                                        USHORT prov_re_data_len);
PRVFUNC void performLicenseRequest(UBYTE playing_index, UBYTE* license_req_data,
                                                USHORT license_req_data_len);
PRVFUNC MDRM_API_STATUS ServiceCertificateResponseCallback(MDRM_API_RESPONSE *client_response);
PRVFUNC MDRM_API_STATUS ProvisioningResponseCallback(MDRM_API_RESPONSE *client_response);
PRVFUNC MDRM_API_STATUS LicenseResponseCallback(MDRM_API_RESPONSE *client_response);
static void HandleServCertRetryCallback(_in_ ULONG timer_id, _in_ TAG user_data);
PRVFUNC void performKeyDownload(UBYTE playing_index, UBYTE* keyUri, USHORT KeyUriLength);
static STATUS SendLicenseRequest(UBYTE playing_index,MDRM_API_REQUEST_PARAMETERS *request_params,MDRM_API_RESPONSE_CALLBACK response_callback);
static STATUS PerformLicenseRequestForSynamedia(UBYTE playing_index, UBYTE* license_req_data, USHORT license_req_data_len);
static STATUS PerformLicenseRequestForThirdParty(UBYTE playing_index, UBYTE* license_req_data, USHORT license_req_data_len);

#endif
PRVFUNC XBOOL GetVideoPipelineSecureStatus(void);
PRVFUNC XBOOL GetPlayPreRollADOnResumeStatus(void);
PRVFUNC bool isSpecialChar(char ch);
PRVFUNC void EncodeToken(char* token, uint32_t token_len , char* encoded_token);
PRVFUNC void EncodeEventMessage(unsigned char** base64decoded_data, uint32_t* base64decode_length);


#ifdef FEATURE_OPEN_APP_SUPPORT
#define IS_STR_EQ(str1,str2)        (!strncmp( str1, str2, strlen(str2) ))
#define HTTPS_PREFIX_LOWER_CASE "https:"
#define HTTPS_PREFIX_UPPER_CASE "HTTPS:"
static HTTP_API_ASYNC_Handle_t *g_http_async_queue_hdl = NULL;

static BOOLEAN f_is_user_agent_updated = FALSE;
static char f_user_agent_with_stb_identity[MAX_HTTP_USER_AGENT_LENGTH + 1U] = {0};
#endif

PUBFUNC XSTATUS HTTPNonTSPlay_Init(void)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_Init")

  XSTATUS stat = X_OK;
  unsigned int index = 0;
  FSM_INIT init; /* FSM initialization structure */
#ifdef FEATURE_MULTIDRM_SUPPORT
  MDRM_API_STATUS         mdrm_stat;
#endif

  XDEBUG_HIGH_REPORT_0(0u,": Start");

  if (is_play_initialised == XFALSE) {
    memset(&player_data, 0, sizeof(HTTP_NON_TS_PLAYER_DATA) * HTTP_NON_TS_PLAY_MAX_HANDLES_NUM);
    memset(&init, 0, sizeof(FSM_INIT));

    init.num_entries  = XELEMENTS(HTTP_NON_TS_PLAY_ENTRIES);
    init.entries      = HTTP_NON_TS_PLAY_ENTRIES;
    init.data         = (void *)(&(player_data[index]));
    strcpy((char *)init.name, "HTTP_NONTS_PLAY");

    /* For each potential Play Session create   */
    /* an associated finite state machine.     */

    for (index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++) {
      init.data = (void *)(&player_data[index]);
      player_data[index].fsm = FSM_Init(&init);
#ifdef FEATURE_MULTIDRM_SUPPORT
      player_data[index].http_nts_drm_info.timer_id = INVALID_TIMER_ID;
#endif
    }

 #ifdef FEATURE_MULTIDRM_SUPPORT
       mdrm_stat = MDRM_API_Init();
       XDEBUG_LOW_REPORT_1(0u,"MDRM_API_Init mdrm_stat : [%d]\n", mdrm_stat);
       if(mdrm_stat != MDRM_API_STATUS_OK)
       {
           stat = XSTATUS_ERROR;
           XDEBUG_ERROR_1(0u,"PRM API Init failed with error: %d", mdrm_stat);
       }
#endif

    function_table.fp_player_start = HTTPNonTSPlay_Start;
    function_table.fp_player_stop = HTTPNonTSPlay_Stop;
    function_table.fp_player_setspeed = HTTPNonTSPlay_SetSpeed;
    function_table.fp_player_setposition = HTTPNonTSPlay_SetPosition;
    function_table.fp_player_setconfig  = NULL;
    function_table.fp_player_getspeed = HTTPNonTSPlay_GetSpeed;
    function_table.fp_player_getposition = HTTPNonTSPlay_GetPosition;
    function_table.fp_player_getconfig   =  HTTPNonTSPlay_GetConfig;
    function_table.fp_player_getduration = HTTPNonTSPlay_GetDuration;
    function_table.fp_player_getadlist = HTTPNonTSPlay_GetAdlist;
    function_table.fp_player_getplaystatusinfo = HTTPNonTSPlay_GetPlayStatusInfo;
    function_table.fp_player_getmetadata = HTTPNonTSPlay_GetPlayerMetaData;
    function_table.fp_player_getbufferprogressmetadata = HTTPNonTSPlay_GetBufferProgressMetadata;

    stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_NON_TS_HTTP,
                                 &function_table);
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEM_STATUS http_status = HTTP_API_E_OK;
    uint32_t max_parallel_requests = 0;
    http_status = HTTP_API_Init();
    if(http_status == HTTP_API_E_OK)
    {
        /*Initialize HTTP for async transfer*/
        http_status = HTTP_API_ASYNC_Init();
        if(http_status == HTTP_API_E_OK)
        {
            /* Create queue and worker thread */
            g_http_async_queue_hdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, &max_parallel_requests);
            stat = (g_http_async_queue_hdl != NULL)? X_OK : XSTATUS_ERROR;
            if(stat == XSTATUS_ERROR)
            {
                XDEBUG_ERROR_0(0u,"HTTP_API_ASYNC_CreateQueue failed");
                HTTP_API_ASYNC_Term();
                HTTP_API_Term();
            }
        }else
        {
            XDEBUG_ERROR_0(0u,"HTTP_API_ASYNC_Init failed");
            stat = XSTATUS_ERROR;
            HTTP_API_Term();
        }
    }
    else
    {
        XDEBUG_ERROR_0(0u,"HTTP_API_Init failed");
        stat = XSTATUS_ERROR;
    }
#endif
    if (stat == X_OK) {
      is_play_initialised = XTRUE;
    }

    XDEBUG_LOW_REPORT_2(0u, "ModuleInitialized : %d stat : %d", is_play_initialised, stat);
  } else {
    XDEBUG_ERROR_0(0u, "httpNonTsPlay module is already initialized");
    stat = X_OK;
  }

  XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_Term(_in_ XBOOL term_fsm)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_Term")

  XULONG ticks_per_tenth_sec = 0;
  XSTATUS stat = X_OK;
  unsigned int index = 0;
  ULONG errorcode = 0;
  XULONG num_handles = 0;
  XBOOL pending_stop = XTRUE;

  if (is_play_initialised == XTRUE) {
    ticks_per_tenth_sec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

    while (pending_stop == XTRUE) {
      pending_stop = XFALSE;
      stat = HTTPNonTSPlay_GetNumberOfActiveHandes(&num_handles);
      if (stat == X_OK) {
        pending_stop = (num_handles > 0) ? XTRUE : XFALSE;

        for (index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++) {
          /* Check if session is in use and we calling stop first time */
          if (player_data[index].in_use == XTRUE) {
            stat = HTTPNonTSPlay_Stop(player_data[index].player_handle,
                                      PLAYER_STOP_MODE_DEFAULT,
                                      errorcode);
            stat = X_OK;
          }
        }
      }
      X_NDS_OS_Time_Delay(ticks_per_tenth_sec);
    }

    if (term_fsm == XTRUE) {
       /* Clear finite state machines for all Play sessions. */
      for(index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++) {
          if(player_data[index].fsm != 0) {
            FSM_Term(player_data[index].fsm);
            player_data[index].fsm = 0;
          }
      }
    }
#ifdef FEATURE_OPEN_APP_SUPPORT
    HTTP_API_ASYNC_DestroyQueue(g_http_async_queue_hdl);
    HTTP_API_ASYNC_Term();
    HTTP_API_Term();
#endif
    if(stat == X_OK) {
      stat = PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_NON_TS_HTTP);
      is_play_initialised = XFALSE;
    }
  } else {
    XDEBUG_ERROR_0(0u,"HTTPNonTSPlay module is already terminated");
    stat = X_OK;
  }

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_DebugDisplay(void)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_DebugDisplay")

  XSTATUS stat  = XSTATUS_OK;
  unsigned int index = 0;
  XUSHORT tc_state;

  HTTPNonTsPlayLock();

  XDEBUG_LOW_REPORT_0(0u,"========== HTTP NONTS sessions =========\n");
  XDEBUG_LOW_REPORT_0(0u,"======================================\n");

  for (index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++) {
    if (player_data[index].in_use == XTRUE) {
      stat = FSM_GetState(player_data[index].fsm, (XUSHORT*)&tc_state);
      XDEBUG_LOW_REPORT_4 (0u, "%d. handle[%d] state [%d] content_url:[%s]\n",
          index, &player_data[index], tc_state, player_data[index].content_url);
    }
  }

  XDEBUG_LOW_REPORT_0(0u,"======================================\n");

  HTTPNonTsPlayUnlock();

  return stat;
}

PRVFUNC void StoreBufferProgressMetadata(PL_PLAYER_BUFFER_PROGRESS_METADATA buffer_progress_metadata)
{
    double buffer_progress_percent = 0.0f;

    XDEBUG_DEFINE_FUNC("StoreBufferProgressMetadata");

    HTTPNonTsPlayLock();

    if(buffer_progress_metadata.playback_progress_metadata.playback_progress_type == PLAYER_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD)
    {
        if((f_current_buffer_progress_state == E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED) ||
        (f_current_buffer_progress_state < E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_SEGMENT_DOWNLOADED))
        {
            /* The buffer percentage will be incremental depending on the progress of the segment download
             * The incremental values will range fro 20% to 60 %
             * For e.g. 
             * Segment Size in bytes    |   Download data in bytes  |   % dwld      |   Incremental with base of 20 |   Final Value in Spinner
             *----------------------------------------------------------------------------------------------------------------------------------
             *                          |           7240            |        8      |            3                  |       23
             *                          |           23624           |       28      |           11                  |       31
             *            82908         |           40008           |       48      |           19                  |       39
             *                          |           56392           |       68      |           27                  |       47
             *                          |           72776           |       87      |           34                  |       54
             *                          |           82908           |      100      |           20                  |       60
             */
            buffer_progress_percent = (double)(((buffer_progress_metadata.playback_progress_metadata.metadata_payload.segment_download_metadata.segment_download_in_percent  * 1.0f)/100)*40);
            f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED + (int)buffer_progress_percent;
        }
    }
    else if(buffer_progress_metadata.playback_progress_metadata.playback_progress_type == PLAYER_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY)
    {
        f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_AVCU_PES_SAMPLE_DELIVERED;
    }

    HTTPNonTsPlayUnlock();
    XDEBUG_LOW_REPORT_1(0u,"StoreBufferProgressMetadata:: f_current_buffer_progress_state : %d",f_current_buffer_progress_state);
}

PRVFUNC void HandleCoreHTTPEvents(ULONG event, PL_GENERIC_EVENT_PAYLOAD* payload)
{
  XDEBUG_DEFINE_FUNC("HandleCoreHTTPEvents")

  unsigned int index = 0;

  if (payload) {

    switch (event) {

      case EV_PLAYER_SESSION_CREATE_SUCCESS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SESSION_CREATE_SUCCESS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_session_create_success.player_handle,
                                &index) == X_OK) {
          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_NEW_REQUEST);

          /* Initialise the buffer progress state */
          f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_INITIAL;
        }
        break;

      case EV_PLAYER_SESSION_CREATE_FAILURE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SESSION_CREATE_FAILURE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_session_create_failure.player_handle,
                                &index) == X_OK) {
          // Send the error message first to uplayer and then cleanup the resources
          // with Core.
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_FAILURE;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);

          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_ERROR);
        }
        break;

      case EV_PLAYER_PLAY_SUCCESS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PLAY_SUCCESS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_play_success.player_handle,
                                &index) == X_OK) {
          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_RUNNING);
        }
        break;

      case EV_PLAYER_PLAY_FAILURE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PLAY_FAILURE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_play_failure.player_handle,
                                &index) == X_OK) {
          // Send the error message first to uplayer.
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_PLAY_FAILURE;
          msg.info.vfp[0] = &player_data[index];
          msg.info.vfp[1] = (void*)(XULONG)(payload->httpplyr_play_failure.error_code);
          player_data[index].http_nts_drm_info.error_reason = payload->httpplyr_play_failure.error_reason;
          XDEBUG_LOW_REPORT_2(0u,"player_data[index].http_nts_drm_info.error_reason [%d] payload->httpplyr_play_failure.error_code[%d]",
                player_data[index].http_nts_drm_info.error_reason,payload->httpplyr_play_failure.error_code);
          XTV_SendMessage(&msg);
        }
        break;

      case EV_PLAYER_STOP_SUCCESS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_STOP_SUCCESS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_stop_success.player_handle,
                                &index) == X_OK) {
          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_DESTROY_SESSION);
        }
        break;

      case EV_PLAYER_STOP_FAILURE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_STOP_FAILURE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_stop_success.player_handle,
                                &index) == X_OK) {
          // Send the error message first to uplayer and then cleanup the resources
          // with Core.
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_FAILURE;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);

          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_DESTROY_SESSION);
        }
        break;

      case EV_PLAYER_SESSION_DESTROY_SUCCESS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SESSION_DESTROY_SUCCESS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_session_destroy_success.player_handle,
                                &index) == X_OK) {
          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_STOPPED);
        }
        break;

      case EV_PLAYER_SESSION_DESTROY_FAILURE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SESSION_DESTROY_FAILURE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_session_destroy_success.player_handle,
                                &index) == X_OK) {
          // Send the error message first to uplayer and then cleanup the resources
          // with Core.
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_FAILURE;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);

          FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_STOPPED);
        }
        break;

      case EV_PLAYER_SET_SPEED_SUCCESS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SET_SPEED_SUCCESS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_set_speed_success.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_SUCCESS;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);
        }
        break;

      case EV_PLAYER_SET_SPEED_FAILURE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SET_SPEED_FAILURE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_set_speed_success.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_FAILURE;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);
        }
        break;

      case EV_PLAYER_COMPONENT_STATUS_CHANGED:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_COMPONENT_STATUS_CHANGED Notification Recieved");
        if (IsValidNotification(payload->httpplyr_component_status.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_COMPONENT_STATUS;
          msg.info.vfp[0] = &player_data[index];
          msg.info.l[1] = payload->httpplyr_component_status.component_type;
          XTV_SendMessage(&msg);
        }
        break;


      case EV_PLAYER_BUFFER_STATUS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_BUFFER_STATUS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_buffer_status.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_BUFFER_STATUS;
          msg.info.vfp[0] = &player_data[index];
          msg.info.l[1] = payload->httpplyr_buffer_status.buffer_status;
          XTV_SendMessage(&msg);
        }
        break;

      case EV_PLAYER_SET_POSITION_SUCCESS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SET_POSITION_SUCCESS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_set_pos_success.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_SUCCESS;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);
        }
        break;

      case EV_PLAYER_SET_POSITION_FAILURE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SET_POSITION_FAILURE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_set_speed_success.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_FAILURE;
          msg.info.vfp[0] = &player_data[index];
          XTV_SendMessage(&msg);
        }
        break;

      case EV_PLAYER_STREAM_STATUS_CHANGE:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_STREAM_STATUS_CHANGE Notification Recieved");
        if (IsValidNotification(payload->httpplyr_stream_status_change.player_handle,
                                &index) == X_OK) {
          if (payload->httpplyr_stream_status_change.stream_status == STREAM_ERROR) {
            FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_STOP_REQUEST);
          } else {
            XMSG msg;
            PL_GENERIC_EVENT_PAYLOAD* event_payload =
              (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
            if (event_payload) {
              event_payload->httpplyr_stream_status_change.stream_status = payload->httpplyr_stream_status_change.stream_status;
              msg.msg_class = PSC_MSG_CLASS;
              msg.type = E_HTTP_NON_TS_MSG_TYPE_STREAM_STATUS_CHANGE;
              msg.info.vfp[0] = &player_data[index];
              msg.info.vfp[1] = event_payload;

              XTV_SendMessage(&msg);
            }
          }
        }
        break;
#ifdef FEATURE_MULTIDRM_SUPPORT
        case EV_PLAYER_SERVICE_CERTIFICATE_REQUEST:
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_SERVICE_CERTIFICATE_REQUEST Notification Recieved");
            if (IsValidNotification(payload->httpplyr_service_cert.player_handle,
                                            &index) == X_OK)
            {
                if (payload->httpplyr_service_cert.status == PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS)
                {
                      XMSG msg;
                      msg.msg_class = PSC_MSG_CLASS;
                      msg.type = E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_REQUEST;
                      msg.info.vfp[0] = payload->httpplyr_buffer_status.player_handle;
                      XTV_SendMessage(&msg);
                }
            }
            break;
        case EV_PLAYER_LICENSE_REQUESTED:
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_LICENSE_REQUESTED Notification Recieved");
            if (IsValidNotification(payload->httpplyr_license_request.player_handle,
                                 &index) == X_OK) {
                if (payload->httpplyr_license_request.status == PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS)
                {
                    XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_LICENSE_REQUESTED Notification Recieved player handle valid");
                    XMSG msg;
                    PL_GENERIC_EVENT_PAYLOAD* event_payload =
                    (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
                    if (event_payload)
                    {
                       event_payload->httpplyr_license_request.status = payload->httpplyr_license_request.status;
                       memset(event_payload->httpplyr_license_request.licenseResponseData,0,REQUEST_BUFFER_MAX);
                       strncpy(event_payload->httpplyr_license_request.licenseResponseData,payload->httpplyr_license_request.licenseResponseData,payload->httpplyr_license_request.responseDataLen);
                       event_payload->httpplyr_license_request.responseDataLen = payload->httpplyr_license_request.responseDataLen;
                       XDEBUG_LOW_REPORT_1(0u,"EV_PLAYER_LICENSE_REQUESTED Notification license req data [%s]", event_payload->httpplyr_license_request.licenseResponseData);
                                          msg.msg_class = PSC_MSG_CLASS;
                       msg.type = E_HTTP_NON_TS_MSG_TYPE_LICENSE_REQUEST;
                       msg.info.vfp[0] = &player_data[index];
                       msg.info.vfp[1] = event_payload;
                       XTV_SendMessage(&msg);
                    }
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u,"EV_PLAYER_LICENSE_REQUESTED status is not success [%d]", payload->httpplyr_license_request.status);
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_LICENSE_REQUESTED Notification Recieved player handle invalid");
            }
         break;
         case EV_PLAYER_PROVISIONING_REQUESTED:
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PROVISIONING_REQUESTED Notification Recieved");
             if (IsValidNotification(payload->httpplyr_license_request.player_handle,
                                     &index) == X_OK) {
               XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PROVISIONING_REQUESTED Notification Recieved player handle valid");
               if (payload->httpplyr_provision_request.status == PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS) {
                {
                 XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PROVISIONING_REQUESTED Notification Recieved status LICENSE_SUCESS");
                 XMSG msg;
                 PL_GENERIC_EVENT_PAYLOAD* event_payload =
                   (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
                 if (event_payload) {
                   event_payload->httpplyr_provision_request.status = payload->httpplyr_license_request.status;
                   strncpy(event_payload->httpplyr_provision_request.provisionResponseData,payload->httpplyr_provision_request.provisionResponseData,payload->httpplyr_provision_request.responseDataLen);
                   event_payload->httpplyr_provision_request.responseDataLen = payload->httpplyr_provision_request.responseDataLen;
                   XDEBUG_LOW_REPORT_1(0u,"EV_PLAYER_PROVISIONING_REQUESTED Notification provision req data [%s]", event_payload->httpplyr_provision_request.provisionResponseData);
                   msg.msg_class = PSC_MSG_CLASS;
                   msg.type = E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_REQUEST;
                   msg.info.vfp[0] = &player_data[index];
                   msg.info.vfp[1] = event_payload;
                   XTV_SendMessage(&msg);
                 }
               }
             }
             else
             {
                XDEBUG_LOW_REPORT_1(0u,"EV_PLAYER_PROVISIONING_REQUESTED Notification Recieved status[%d]", payload->httpplyr_license_request.status);
             }
         }
         else
         {
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PROVISIONING_REQUESTED Notification Recieved player handle invalid");
         }
         break;
#endif

    case EV_PLAYER_NETWORK_ERROR_STATUS:
      XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_NETWORK_ERROR_STATUS Notification Recieved");
      if (IsValidNotification(payload->httpplyr_network_status.player_handle,
                              &index) == X_OK) {
        XMSG msg;
        msg.msg_class = PSC_MSG_CLASS;
        msg.type = E_HTTP_NON_TS_MSG_TYPE_NETWORK_STATUS;
        msg.info.vfp[0] = &player_data[index];
        msg.info.l[1] = payload->httpplyr_network_status.status;
        XTV_SendMessage(&msg);
      }
      break;

    case EV_PLAYER_DISK_ERROR_STATUS:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_DISK_ERROR_STATUS Notification Recieved");
        if (IsValidNotification(payload->httpplyr_buffer_status.player_handle,
                                &index) == X_OK) {
          XMSG msg;
          msg.msg_class = PSC_MSG_CLASS;
          msg.type = E_HTTP_NON_TS_MSG_TYPE_DISK_STATUS;
          msg.info.vfp[0] = payload->httpplyr_buffer_status.player_handle;
          msg.info.l[1] = payload->httpplyr_disk_status.status;
          XTV_SendMessage(&msg);
        }
        break;

        case EV_PLAYER_INDEX_RETRIEVAL_ERROR_STATUS:
          XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_INDEX_RETRIEVAL_ERROR_STATUS Notification Recieved");
          if (IsValidNotification(payload->httpplyr_index_reterival_status.player_handle,
                                  &index) == X_OK) {
            XMSG msg;
            msg.msg_class = PSC_MSG_CLASS;
            msg.type = E_HTTP_NON_TS_MSG_TYPE_INDEX_RETRIEVAL;
            msg.info.vfp[0] = &player_data[index];
            msg.info.l[1] = payload->httpplyr_index_reterival_status.status;
            XTV_SendMessage(&msg);
          }
          break;

        case EV_PLAYER_EVENTSTREAM_INFO:
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_EVENTSTREAM_INFO Notification Recieved");
            if (IsValidNotification(payload->httpplyr_eventstream.player_handle,
                                 &index) == X_OK) {
                XMSG msg;
                PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;

                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_EVENTSTREAM_INFO Notification Recieved. player handle valid");

                event_payload = (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
                if (event_payload)
                {
                    memset(event_payload, 0, sizeof(PL_GENERIC_EVENT_PAYLOAD));

                    /* memory for adeventStream/adEvents & the the reportURL for each event is dynamically allocated form nttpplyr.c.
                    Reuse the same dynamic memory now, and free it after processing below event - E_HTTP_NON_TS_MSG_TYPE_EVENTSTREAM_INFO. */
                    memcpy(&(event_payload->httpplyr_eventstream), &(payload->httpplyr_eventstream), sizeof(PL_PLAYER_EVENTSTREAM));

                    msg.msg_class = PSC_MSG_CLASS;
                    msg.type = E_HTTP_NON_TS_MSG_TYPE_EVENTSTREAM_INFO;
                    msg.info.vfp[0] = &player_data[index];
                    msg.info.vfp[1] = event_payload;
                    XTV_SendMessage(&msg);
                }
                else
                {
                    XDEBUG_ERROR_0(0u,"Unable to allocate memory for generic event_payload to process ad eventstream info");

                    /* Free the memory allocated for Ad EventStream */
                    FreeEventStream(&(payload->httpplyr_eventstream.eventStream));
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_EVENTSTREAM_INFO Notification Recieved player handle invalid");
            }
         break;

        case EV_PLAYER_ABR_ASSET_INFO:
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_ASSET_DETAILS Notification Recieved");
            if (IsValidNotification(payload->httpplyr_asset_details.player_handle,
                                 &index) == X_OK) {
                XMSG msg;
                PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;

               XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_ASSET_DETAILS Notification Recieved. player handle valid");

                event_payload = (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
                if (event_payload)
                {
                    memset(event_payload, 0, sizeof(PL_GENERIC_EVENT_PAYLOAD));

                    /* memory for adeventStream/adEvents & the the reportURL for each event is dynamically allocated form nttpplyr.c.
                    Reuse the same dynamic memory now, and free it after processing below event - E_HTTP_NON_TS_MSG_TYPE_ABR_ASSET_INFO */
                    memcpy(&(event_payload->httpplyr_asset_details), &(payload->httpplyr_asset_details), sizeof(PL_PLAYER_ASSET_DETAILS));

                    msg.msg_class = PSC_MSG_CLASS;
                    msg.type = E_HTTP_NON_TS_MSG_TYPE_ABR_ASSET_INFO;
                    msg.info.vfp[0] = &player_data[index];
                    msg.info.vfp[1] = event_payload;
                    XTV_SendMessage(&msg);
                }
                else
                {
                    XDEBUG_ERROR_0(0u,"Unable to allocate memory for generic event_payload to process abr asset info");

                    /* Free the memory allocated for Ad EventStream */
                    FreeEventStream(&(payload->httpplyr_asset_details.assetDetails.eventStream));

                    /* Free the memory allocated for Ad IframeInitList */
                    if(NULL != payload->httpplyr_asset_details.assetDetails.plyrIframeInfo.iframeInitList)
                    {
                        APIFree(payload->httpplyr_asset_details.assetDetails.plyrIframeInfo.iframeInitList);
                        payload->httpplyr_asset_details.assetDetails.plyrIframeInfo.iframeInitList = NULL;
                    }
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_ASSET_DETAILS Notification Recieved player handle invalid");
            }
        break;

        case EV_PLAYER_ALLOC_MEM:
            XDEBUG_HIGH_REPORT_0(0u,"EV_PLAYER_ALLOC_MEM Notification Recieved");
            if (IsValidNotification(payload->httpplyr_mem_info.player_handle,
                                 &index) == X_OK) {
                payload->httpplyr_mem_info.mem_ptr = APIMalloc(payload->httpplyr_mem_info.size);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_ALLOC_MEM Notification Recieved player handle invalid");
            }
        break;

        case EV_PLAYER_FREE_MEM:
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_FREE_MEM Notification Recieved");
            if (IsValidNotification(payload->httpplyr_mem_info.player_handle,
                                 &index) == X_OK) {
                if(NULL != payload->httpplyr_mem_info.mem_ptr)
                {
                    APIFree(payload->httpplyr_mem_info.mem_ptr);
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_FREE_MEM Notification Recieved player handle invalid");
            }
        break;

      case EV_PLAYER_VIDEO_PROFILE_CHANGED:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_VIDEO_PROFILE_CHANGED Notification Recieved");
        if (IsValidNotification(payload->httpplyr_new_video_profile.player_handle,
                                 &index) == X_OK) {
            XMSG msg;
            PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;

            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_VIDEO_PROFILE_CHANGED Notification Recieved. player handle valid");

            event_payload = (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
            if (event_payload)
            {
                memset(event_payload, 0, sizeof(PL_GENERIC_EVENT_PAYLOAD));

                memcpy(&(event_payload->httpplyr_new_video_profile), &(payload->httpplyr_new_video_profile), sizeof(PL_PLAYER_VIDEO_PROFILE_CHANGE));

                msg.msg_class = PSC_MSG_CLASS;
                msg.type = E_HTTP_NON_TS_MSG_TYPE_VIDEO_PROFILE_CHANGE;
                msg.info.vfp[0] = &player_data[index];
                msg.info.vfp[1] = event_payload;
                XTV_SendMessage(&msg);
            }
            else
            {
                XDEBUG_ERROR_0(0u,"Unable to allocate memory for generic event_payload to process video profile change notification");
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_VIDEO_PROFILE_CHANGED Notification Recieved player handle invalid!");
        }
        break;

      case EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED Notification Recieved");
        if (IsValidNotification(payload->httpplyr_playback_bandwidth_change.player_handle,
                                 &index) == X_OK) {
            XMSG msg;
            PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;

            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED Notification Recieved. player handle valid");

            event_payload = (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
            if (event_payload)
            {
#ifdef SAFEC_LIB_SUPPORT
                memzero_s(event_payload, sizeof(PL_GENERIC_EVENT_PAYLOAD));
                memcpy_s(&(event_payload->httpplyr_playback_bandwidth_change), sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE), &(payload->httpplyr_playback_bandwidth_change), sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE));
#else
                memset(event_payload, 0, sizeof(PL_GENERIC_EVENT_PAYLOAD));
                memcpy(&(event_payload->httpplyr_playback_bandwidth_change), &(payload->httpplyr_playback_bandwidth_change), sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE));
#endif
                msg.msg_class = PSC_MSG_CLASS;
                msg.type = E_HTTP_NON_TS_MSG_TYPE_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE;
                msg.info.vfp[0] = &player_data[index];
                msg.info.vfp[1] = event_payload;
                XTV_SendMessage(&msg);
            }
            else
            {
                XDEBUG_ERROR_0(0u,"Unable to allocate memory for generic event_payload to process playback bandwidth change notification");
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED Notification Recieved player handle invalid!");
        }
        break;

      case EV_PLAYER_DOWNLOAD_KEY:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_DOWNLOAD_KEY Notification Recieved");
            if (IsValidNotification(payload->httpplyr_key_download_request.player_handle,
                                 &index) == X_OK)
            {
                XMSG msg;
                PL_GENERIC_EVENT_PAYLOAD* event_payload =
                (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
                if (event_payload)
                {
                   memset(event_payload->httpplyr_key_download_request.keyUri,0,REQUEST_BUFFER_MAX);
                   strncpy(event_payload->httpplyr_key_download_request.keyUri,payload->httpplyr_key_download_request.keyUri,payload->httpplyr_key_download_request.keyUriLength);
                   event_payload->httpplyr_key_download_request.keyUriLength= payload->httpplyr_key_download_request.keyUriLength;
                   msg.msg_class = PSC_MSG_CLASS;
                   msg.type = E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_REQUEST;
                   msg.info.vfp[0] = &player_data[index];
                   msg.info.vfp[1] = event_payload;
                   XTV_SendMessage(&msg);
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_DOWNLOAD_KEY Notification Recieved player handle invalid");
            }
        break;

      case EV_PLAYER_BUFFER_PROGRESS_METADATA:
        XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_BUFFER_PROGRESS_METADATA Notification Recieved");
        if (IsValidNotification(payload->httpplyr_asset_details.player_handle,&index) == X_OK)
        {
            XMSG msg;
            PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;
            event_payload = (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
            if (event_payload)
            {
                memset(event_payload, 0, sizeof(PL_GENERIC_EVENT_PAYLOAD));
                memcpy(&(event_payload->httpplyr_buffer_progress_metadata), &(payload->httpplyr_buffer_progress_metadata), sizeof(PL_PLAYER_BUFFER_PROGRESS_METADATA));
                msg.msg_class = PSC_MSG_CLASS;
                msg.type = E_HTTP_NON_TS_MSG_TYPE_BUFFER_PROGRESS_METADATA;
                msg.info.vfp[0] = &player_data[index];
                msg.info.vfp[1] = event_payload;
                XTV_SendMessage(&msg);
            }
            else
            {
                XDEBUG_ERROR_0(0u,"Unable to allocate memory for generic event_payload to process EV_PLAYER_BUFFER_PROGRESS_METADATA");
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"EV_PLAYER_BUFFER_PROGRESS_METADATA Notification Recieved player handle invalid");
        }
      break;

      default :
        break;
    }
  } else {
    XDEBUG_ERROR_0(0u, "--- Recieved payload is NULL ---" );
  }
}

PRVFUNC XSTATUS IsValidNotification(XULONG player_handle, unsigned int* index)
{
  XDEBUG_DEFINE_FUNC("IsValidNotification")

  unsigned int i = 0;
  XSTATUS stat = X_ERROR;

  for (i = 0; i < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; i++) {
    if (player_data[i].player_handle == player_handle &&
        player_data[i].in_use == XTRUE) {
      stat = X_OK;
      *index = i;
      break;
    }
  }

  return stat;
}

PRVFUNC XSTATUS GetSessionIndexForActivePlayer(XULONG player_handle, int* index)
{
  XDEBUG_DEFINE_FUNC("GetSessionIndexForActivePlayer")

  XSTATUS stat = X_ERROR;
  unsigned int i;

  for (i = 0; i < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; i++) {
    if (player_data[i].player_handle == player_handle &&
        player_data[i].in_use == XTRUE) {
      *index = i;
      stat = X_OK;
      break;
    }
  }

  return stat;
}
#ifdef FEATURE_MULTIDRM_SUPPORT
PRVFUNC XSTATUS GetSessionIndexForActiveLicenseRequest(MDRM_API_REQUEST_HANDLE request_handle, int* index)
{
  XDEBUG_DEFINE_FUNC("GetSessionIndexForActiveRequest")

  XSTATUS stat = X_ERROR;
  unsigned int i;

  for (i = 0; i < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; i++) {
        if (player_data[i].http_nts_drm_info.mdrm_request_handle == request_handle &&
        player_data[i].in_use == XTRUE) {
      *index = i;
      stat = X_OK;
      break;
    }
  }
  return stat;
}

PRVFUNC XSTATUS GetSessionIndexForActiveProvisionRequest(MDRM_API_REQUEST_HANDLE request_handle, int* index)
{
  XDEBUG_DEFINE_FUNC("GetSessionIndexForActiveRequest")

  XSTATUS stat = X_ERROR;
  unsigned int i;

  for (i = 0; i < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; i++) {
    if (player_data[i].http_nts_drm_info.mdrm_request_handle == request_handle &&
        player_data[i].in_use == XTRUE) {
      *index = i;
      stat = X_OK;
      break;
    }
  }
  return stat;
}
#endif

/* Convert speed from fractional forms to integer forms */
PRVFUNC XSTATUS ConvertFractionalSpeedToIntegerSpeed(SHORT numerator, USHORT denominator, LONG* p_speed)
{
  XDEBUG_DEFINE_FUNC("ConvertFractionalSpeedToIntegerSpeed")

  XSTATUS status = X_OK;

  do {
    if (p_speed == NULL || (denominator == 0)) {
        status = NOT_OK;
        break;
    }

    if (numerator == 0 ) {
        /* Special case */
        *p_speed = 0;
    } else if (numerator == 1 || numerator == -1) {
        /* [-1000, 1]&[1,1000] */
        *p_speed = ( 1000 / denominator ) * numerator;
    } else if (denominator == 1) {
        /* [-inf, -1001]&[1001, +inf] */
        *p_speed = 1000 * numerator;
    } else {
        /* Not supported format */
        status = X_ERROR;
    }
    XDEBUG_LOW_REPORT_3(0u, "ConvertFractionalSpeedToIntegerSpeed: numerator [%d], denominator [%d], "
      "speed [%ld] ", numerator, denominator, *p_speed);
  } while(0);

  return status;
}

/* Convert speed from integer form to fractional form */
PRVFUNC XSTATUS ConvertIntegerSpeedToFractionalSpeed(XSHORT *p_numerator, XUSHORT *p_denominator, LONG speed)
{
  XDEBUG_DEFINE_FUNC("ConvertIntegerSpeedToFractionalSpeed")

  XSTATUS status = X_ERROR;

  do {
    if (p_numerator == NULL || p_denominator == NULL) {
        break;
    }

    if (speed == 0) {
        /* numerator equals to 0, denominator equals to 0 */
        *p_denominator = 1;
        *p_numerator = 0;
    } else if ( abs( speed ) <= 1000 ) {
        /* numerator equals to 1, denominator greater than 1 */
        *p_denominator = (USHORT)( 1000 / abs( speed )     );
        *p_numerator = ( speed > 0 )?( 1 ):( -1 );
    } else {
        /* numerator greater than 1, denominator equals to 1 */
        *p_denominator = 1;
        *p_numerator = ( SHORT )( speed / 1000 );
    }
    status = X_OK;
    XDEBUG_LOW_REPORT_3(0u, "ConvertIntegerSpeedToFractionalSpeed: speed [%ld], "
        "numerator [%d], denominator [%d]", speed, *p_numerator, *p_denominator);
  } while(0);

  return status;
}

#ifdef FEATURE_MULTIDRM_SUPPORT

PRVFUNC XSTATUS GetSessionIndexForActiveMDRMRequest(MDRM_API_REQUEST_HANDLE request_handle, int* index)
{
  XDEBUG_DEFINE_FUNC("GetSessionIndexForActiveMDRMRequest")

  XSTATUS stat = X_ERROR;
  unsigned int i;
  for (i = 0; i < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; i++) {
        if (player_data[i].http_nts_drm_info.mdrm_request_handle== request_handle &&
        player_data[i].in_use == XTRUE) {
      *index = i;
      stat = X_OK;
      break;
    }
  }
  return stat;
}
static void HandleServCertRetryCallback(_in_ ULONG timer_id, _in_ TAG user_data)
{
    XDEBUG_DEFINE_FUNC("HandleServCertRetryCallback")
    int index =0;
    if(GetSessionIndexForActivePlayer((XULONG)user_data, &index) == X_OK)
    {
        XDEBUG_LOW_REPORT_0(0u,"Sending Message Type as E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_REQUEST ..!!");
        XMSG msg;
        msg.msg_class = PSC_MSG_CLASS;
        msg.type = E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_REQUEST;
        msg.info.vfp[0] = user_data;
        XTV_SendMessage(&msg);
    }
}

PRVFUNC XSTATUS HandleServiceCertificateResponse(MDRM_API_REQUEST_HANDLE requestHandle,PLAYER_PARAMETER *playParam)
{
    int index =0;
    XSTATUS stat = X_OK;
    HTTP_NON_TS_PLAYER_DATA* session_data = NULL;
    XDEBUG_DEFINE_FUNC("HandleServiceCertificateResponse")

    (void)MDRM_API_DestroyRequest((MDRM_API_REQUEST_HANDLE)requestHandle);

    stat = GetSessionIndexForActiveMDRMRequest(requestHandle, &index);
    if ((stat == X_OK) && (playParam != NULL))
    {
        session_data = &player_data[index];
        XDEBUG_LOW_REPORT_0(0u,"Updating Service Certificate Response...!!");
        /* Update Service Certificate Response */
        switch(playParam->dash_wv_service_cert_response.httpStatus)
        {
            case MDRM_HTTP_STATUS_INTERAL_SERVER_ERROR:
            case MDRM_HTTP_STATUS_SERVER_TIMEOUT:
            case MDRM_HTTP_CODE_SERVER_BUSY:
            if(session_data->http_nts_drm_info.no_of_serv_cert_retries < MAX_SERVICE_CERT_RETRIES)
            {
                stat = APIClearTimerCallback(session_data->http_nts_drm_info.timer_id);
                session_data->http_nts_drm_info.timer_id = INVALID_TIMER_ID;
                stat = APISetTimerCallback(SERVICE_CERT_REQ_RETRY_TIMEOUT,
                                         (TAG)(player_data[index].player_handle),
                                         HandleServCertRetryCallback,
                                         &session_data->http_nts_drm_info.timer_id);
                if (stat == X_OK)
                {
                    session_data->http_nts_drm_info.no_of_serv_cert_retries++;
                    /*APISetPlayerSessionParameter should not to be called*/
                    stat = X_ERROR;
                }
                else
                {
                   /*APISetPlayerSessionParameter needs to be called*/
                   stat = X_OK;
                }
            }
          break;

          default:
          break;
        }

        if(stat == X_OK)
        {
            APISetPlayerSessionParameter(session_data->player_handle,
                                         session_data->session_handle,
                                         PLAYER_PARAMETER_TYPE_SERVICE_CERTIFICATE_RESPONSE,
                                         playParam);
        }
        /* free the memory allocated for service certificate */
        if (NULL != playParam->dash_wv_service_cert_response.response_data)
        {
            APIFree((void*)playParam->dash_wv_service_cert_response.response_data);
            playParam->dash_wv_service_cert_response.response_data = NULL;
            playParam->dash_wv_service_cert_response.response_length = 0;
        }
        /* Free the memory allocated for player_param */
        APIFree((void*)playParam);
        playParam = NULL;
        session_data->http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
    }
}
PRVFUNC MDRM_API_STATUS ServiceCertificateResponseCallback(MDRM_API_RESPONSE *client_response)
{
    XDEBUG_DEFINE_FUNC("ServiceCertificateResponseCallback")
    int index = 0;
    XSTATUS stat = X_OK;
    PLAYER_PARAMETER *play_param = NULL;
    XMSG msg;
#ifdef TEST_SERVICE_CERTIFICATE_EXPIRY
/*Memcpy the test certificate to test the expired sevice certificate and invalid scenario*/
  /*Expire Service Cert*/uint8_t servCertExpiretest[]="0abf020803121028703454c008f63618ade7443db6c4c8188be7f99005228e023082010a0282010100b52112b8d05d023fcc5d95e2c251c1c649b4177cd8d2beef355bb06743de661e3d2abc3182b79946d55fdc08dfe95407815e9a6274b322a2c7f5e067bb5f0ac07a89d45aea94b2516f075b66ef811d0d26e1b9a6b894f2b9857962aa171c4f66630d3e4c602718897f5e1ef9b6aaf5ad4dba2a7e14176df134a1d3185b5a218ac05a4c41f081efff80a3a040c50b09bbc740eedcd8f14d675a91980f92ca7ddc646a06adad5101f74a0e498cc01f00532bac217850bd905e90923656b7dfefef42486767f33ef6283d4f4254ab72589390bee55808f1d668080d45d893c2bca2f74d60a0c0d0a0993cef01604703334c3638139486bc9daf24fd67a07f9ad94302030100013a1273746167696e672e676f6f676c652e636f6d128003983e30352675f40ba715fc249bdae5d4ac7249a2666521e43655739529721ff880e0aaefc5e27bc980daeadabf3fc386d084a02c82537848cc753ff497b011a7da97788a00e2aa6b84cd7d71c07a48ebf61602cca5a3f32030a7295c30da915b91dc18b9bc9593b8de8bb50f0dedc12938b8e9e039cdde18fa82e81bb032630fe955d85a566ce154300bf6d4c1bd126966356b287d657b18ce63d0efd45fc5269e97eab11cb563e55643b26ff49f109c2101afcaf35b832f288f0d9d45960e259e85fb5d24dbd2cf82764c5dd9bf727efbe9c861f869321f6ade18905f4d92f9a6da6536db8475871d168e870bb2303cf70c6e9784c93d2de845ad8262be7e0d4e2e4a0759cef82d109d2592c72429f8c01742bae2b3decadbc33c3e5f4baf5e16ecb74eadbafcb7c6705f7a9e3b6f3940383f9c5116d202a20c9229ee969c2519718303b50d0130c3352e06b014d838540f8a0c227c0011e0f5b38e4e298ed2cb301eb4564965f55c5d79757a250a4eb9c84ab3e6539f6b6fdf56899ea29914";
/*Invalid Certificate*/uint8_t servCertInvalidtest[]= "0ab9020803121051434fe2a44c763bcc2c826a2d6ef9a718f7d793d005228e023082010a02820101009e27088659dbd9126bc6ed594caf652b0eaab82abb9862ada1ee6d2cb5247e94b28973fef5a3e11b57d0b0872c930f351b5694354a8c77ed4ee69834d2630372b5331c5710f38bdbb1ec3024cfadb2a8ac94d977d391b7d87c20c5c046e9801a9bffaf49a36a9ee6c5163eff5cdb63bfc750cf4a218618984e485e23a10f08587ec5d990e9ab0de71460dfc334925f3fb9b55761c61e288398c387a0925b6e4dcaa1b36228d9feff7e789ba6e5ef6cf3d97e6ae05525db38f826e829e9b8764c9e2c44530efe6943df4e048c3c5900ca2042c5235dc80d443789e734bf8e59a55804030061ed48e7d139b521fbf35524b3000b3e2f6de0001f5eeb99e9ec635f02030100013a0c7769646576696e652e636f6d128003322c2f3fedc47f8b7ba88a135a355466e378ed56a6fc29ce21f0cafc7fb253b073c55bed253d8650735417aad02afaefbe8d5687902b56a164490d83d59094751568860e7200994d322b5de07f82ef98204348a6c2c9619092340eb87df26f63bf56c191dc069b80119eb3060d771afaaeb2d30b9da399ef8a41d16f45fd121e09a0c5144da8f8eb46652c727225537ad65e2a6a55799909bbfb5f45b5775a1d1eac4e06116c57adfa9ce0672f19b70b876f88e8b9fbc4f96ccc500c676cfb173cb6f52601573e2e45af1d9d2a17ef1487348c05cfc6d638ec2cae3fadb655e9431330a75d2ceeaa54803e371425111e20248b334a3a50c8eca683c448b8ac402c76e6f76e2751fbefb669f05703cec8c64cf7a62908d5fb870375eb0cc96c508e26e0c050f3fd3ebe68cef9903ef6405b25fc6e31f93559fcff05657662b3653a8598ed5751b38694419242a875d9e00d5a5832933024b934859ec8be78adccbb1ec7127ae9afeef9c5cd2e15bd3048e8ce652f7d8c5d595a0323238c598a281234";
#endif
    XDEBUG_LOW_REPORT_0(0u,"ServiceCertificateResponseCallback recieved");

    if (client_response != NULL )
    {
        play_param = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));

        if (NULL != play_param)
        {
            memset(play_param,0,sizeof(PLAYER_PARAMETER));
            play_param->dash_wv_service_cert_response.httpStatus = MDRM_API_MapMDRMResponseCodeToHTTPCode(client_response->status);
            if (client_response->status == MDRM_API_STATUS_OK)
            {
                play_param->dash_wv_service_cert_response.response_length = client_response->response.service_certificate_params->params->payload_length;
                XDEBUG_LOW_REPORT_2(0u,"ServiceCertificateResponseCallback :: response length [%d] client_response->response.license_response->params->param.serviceCertificateData [%s]", play_param->dash_wv_service_cert_response.response_length,client_response->response.license_response->params->param.serviceCertificateData );
                play_param->dash_wv_service_cert_response.response_data = APIMalloc(play_param->dash_wv_service_cert_response.response_length);
                if (NULL != play_param->dash_wv_service_cert_response.response_data)
                {
                    memset((void*)play_param->dash_wv_service_cert_response.response_data, 0, play_param->dash_wv_service_cert_response.response_length);
                    memcpy((void*)play_param->dash_wv_service_cert_response.response_data, (const void*)client_response->response.service_certificate_params->params->param.serviceCertificateData, play_param->dash_wv_service_cert_response.response_length);
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"ServiceCertificateResponseCallback Updating ERROR response");
                play_param->dash_wv_license_response.response_length = 0;
                play_param->dash_wv_license_response.response_data = NULL;
            }
        }
        else
        {
            stat = X_ERROR;
            XDEBUG_LOW_REPORT_0(0u,"ServiceCertificateResponseCallback:: Memory allocation failed for PLAYER_PARAMETER...!!");
        }

        if (X_OK == stat)
        {
            msg.msg_class = PSC_MSG_CLASS;
            msg.type = E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_RESPONSE;
            msg.info.l[0] = client_response->request_handle;
            msg.info.vfp[1] = play_param;
            XTV_SendMessage(&msg);
        }
    }
}

/*===========================================================================*/
/* call back function registered with prmc for request call back */
/*===========================================================================*/
PRVFUNC MDRM_API_STATUS KeyDownloadResponseCallback(MDRM_API_RESPONSE *client_response)
{
    XDEBUG_DEFINE_FUNC("KeyDownloadResponseCallback")

    XSTATUS stat = X_OK;
    PLAYER_PARAMETER *play_param = NULL;
    XMSG msg;
    MDRM_API_HTTP_STATUS mdrm_api_http_code;
    bool free_play_params = false;

    XDEBUG_LOW_REPORT_0(0u,"KeyDownloadResponseCallback received");

    if (client_response != NULL)
    {
        play_param = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));
        if (NULL != play_param)
        {
            if (client_response->status == MDRM_API_STATUS_OK)
            {
                play_param->clearkey_key_response.response_length = client_response->response.key_download_params->params->payload_length;

                XDEBUG_LOW_REPORT_1(0u,"KeyDownloadResponseCallback:: Key response length : %d", play_param->clearkey_key_response.response_length);
                play_param->clearkey_key_response.response_data = APIMalloc(play_param->clearkey_key_response.response_length +1);
                if (NULL != play_param->clearkey_key_response.response_data)
                {
                    memcpy((void*)play_param->clearkey_key_response.response_data, (const void*)client_response->response.key_download_params->params->param.keyResponse, play_param->clearkey_key_response.response_length);
                    play_param->clearkey_key_response.response_data[play_param->clearkey_key_response.response_length] = '\0';
                }
                else
                {
                    free_play_params = true;
                    XDEBUG_LOW_REPORT_0(0u,"KeyDownloadResponseCallback:: Memory allocation for provisioning response failed...!!");
                }
            }
            else
            {
                mdrm_api_http_code = MDRM_API_MapMDRMResponseCodeToHTTPCode(client_response->status);
                play_param->clearkey_key_response.response_length = MAX_ERROR_STR_LEN;
                play_param->clearkey_key_response.response_data = APIMalloc(play_param->clearkey_key_response.response_length);
                if (NULL != play_param->clearkey_key_response.response_data)
                {
                    sprintf(play_param->clearkey_key_response.response_data,"%s%d","error:",mdrm_api_http_code);
                    play_param->clearkey_key_response.response_data[MAX_ERROR_STR_LEN - 1] = '\0';
                }
                else
                {
                    free_play_params = true;
                }
            }
            if(free_play_params)
            {
                APIFree((void*)play_param);
                play_param = NULL;
                stat = X_ERROR;
            }
        }
        else
        {
            stat = X_ERROR;
            XDEBUG_LOW_REPORT_0(0u,"KeyDownloadResponseCallback:: Memory allocation for PLAYER_PARAMETER failed...!!");
        }

        if (X_OK == stat)
        {
            msg.msg_class = PSC_MSG_CLASS;
            msg.type = E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_RESPONSE;
            msg.info.l[0] = client_response->request_handle;
            msg.info.vfp[1] = play_param;
            XTV_SendMessage(&msg);
        }
    }
}

PRVFUNC MDRM_API_STATUS ProvisioningResponseCallback(MDRM_API_RESPONSE *client_response)
{
    XDEBUG_DEFINE_FUNC("ProvisioningResponseCallback")

    int index = 0;
    XSTATUS stat = X_OK;
    PLAYER_PARAMETER *play_param = NULL;
    XMSG msg;
    MDRM_API_HTTP_STATUS mdrm_api_http_code;
    bool free_play_params = false;

    XDEBUG_LOW_REPORT_0(0u,"ProvisioningResponseCallback recieved");

    if (client_response != NULL)
    {
        play_param = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));

        if (NULL != play_param)
        {
            if (client_response->status == MDRM_API_STATUS_OK)
            {
                play_param->dash_wv_prov_response.response_length = strlen(client_response->response.provisionin_params->params->param.provisionResponseData);

                XDEBUG_LOW_REPORT_1(0u,"ProvisioningResponseCallback:: Provision response length : %d", play_param->dash_wv_prov_response.response_length);

                play_param->dash_wv_prov_response.response_data = APIMalloc(play_param->dash_wv_prov_response.response_length +1);

                if (NULL != play_param->dash_wv_prov_response.response_data)
                {
                    memcpy((void*)play_param->dash_wv_prov_response.response_data, (const void*)client_response->response.provisionin_params->params->param.provisionResponseData, play_param->dash_wv_prov_response.response_length);
                    play_param->dash_wv_prov_response.response_data[play_param->dash_wv_prov_response.response_length] = '\0';
                }
                else
                {
                    free_play_params = true;
                    XDEBUG_LOW_REPORT_0(0u,"ProvisioningResponseCallback:: Memory allocation for provisioning response failed...!!");
                }
            }
            else
            {
                mdrm_api_http_code = MDRM_API_MapMDRMResponseCodeToHTTPCode(client_response->status);
                play_param->dash_wv_prov_response.response_length = MAX_ERROR_STR_LEN;
                play_param->dash_wv_prov_response.response_data = APIMalloc(play_param->dash_wv_prov_response.response_length);
                if (NULL != play_param->dash_wv_prov_response.response_data)
                {
                    sprintf(play_param->dash_wv_prov_response.response_data,"%s%d","error:",mdrm_api_http_code);
                    play_param->dash_wv_prov_response.response_data[MAX_ERROR_STR_LEN - 1] = '\0';
                }
                else
                {
                    free_play_params = true;
                    XDEBUG_LOW_REPORT_0(0u,"ProvisioningResponseCallback:: Memory allocation for provisioning error response failed...!!");
                }
            }
            if(free_play_params)
            {
                APIFree((void*)play_param);
                play_param = NULL;
                stat = X_ERROR;
            }
        }
        else
        {
            stat = X_ERROR;
            XDEBUG_LOW_REPORT_0(0u,"ProvisioningResponseCallback:: Memory allocation for PLAYER_PARAMETER failed...!!");
        }

        if (X_OK == stat)
        {
            msg.msg_class = PSC_MSG_CLASS;
            msg.type = E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_RESPONSE;
            msg.info.l[0] = client_response->request_handle;
            msg.info.vfp[1] = play_param;
            XTV_SendMessage(&msg);
        }
    }
}

/*===========================================================================*/
/* call back function registered with prmc for request call back */
/*===========================================================================*/
PRVFUNC MDRM_API_STATUS LicenseResponseCallback(MDRM_API_RESPONSE *client_response)
{
    XDEBUG_DEFINE_FUNC("LicenseResponseCallback")

    int index = 0;
    XSTATUS stat = X_OK;
    PLAYER_PARAMETER *play_param = NULL;
    XMSG msg;
    MDRM_API_HTTP_STATUS mdrm_api_http_code;
    bool free_play_params = false;

    XDEBUG_LOW_REPORT_0(0u,"LicenseResponseCallback recieved");

    if (client_response != NULL )
    {
        play_param = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));

        if (NULL != play_param)
        {
            if (client_response->status == MDRM_API_STATUS_OK)
            {
                play_param->dash_wv_license_response.response_length = strlen(client_response->response.license_response->params->param.licenseData);

                XDEBUG_LOW_REPORT_1(0u,"LicenseResponseCallback :: License response length %d", play_param->dash_wv_license_response.response_length);

                play_param->dash_wv_license_response.response_data = APIMalloc(play_param->dash_wv_license_response.response_length + 1);

                if (NULL != play_param->dash_wv_license_response.response_data)
                {
                    memcpy((void*)play_param->dash_wv_license_response.response_data, (const void*)client_response->response.provisionin_params->params->param.licenseData, play_param->dash_wv_license_response.response_length);
                    play_param->dash_wv_license_response.response_data[play_param->dash_wv_license_response.response_length] = '\0';
                }
                else
                {
                    free_play_params = true;
                    XDEBUG_LOW_REPORT_0(0u,"LicenseResponseCallback:: Memory allocation failed for license respone...!!");
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"LicenseResponseCallback Updating ERROR response");
                if(client_response->response.license_response != NULL)
                {
                    play_param->dash_wv_license_response.response_length = strlen(client_response->response.license_response->params->param.error_text) + ERROR_STR_LEN;
                    play_param->dash_wv_license_response.response_data = APIMalloc(play_param->dash_wv_license_response.response_length);
                    if (NULL != play_param->dash_wv_license_response.response_data)
                    {
                        sprintf(play_param->dash_wv_license_response.response_data,"%s%s","error:",client_response->response.license_response->params->param.error_text);
                        play_param->dash_wv_license_response.response_data[play_param->dash_wv_license_response.response_length - 1] = '\0';
                    }
                    else
                    {
                        free_play_params = true;
                        XDEBUG_LOW_REPORT_0(0u,"LicenseResponseCallback:: Memory allocation failed for license error respone...!!");
                    }
                }
                else /* In case of timeout, there will be mo error text generated by MDRM */
                {
                    mdrm_api_http_code = MDRM_API_MapMDRMResponseCodeToHTTPCode(client_response->status);
                    play_param->dash_wv_license_response.response_length = MAX_ERROR_STR_LEN;
                    play_param->dash_wv_license_response.response_data = APIMalloc(play_param->dash_wv_license_response.response_length);
                    if (NULL != play_param->dash_wv_prov_response.response_data)
                    {
                        sprintf(play_param->dash_wv_license_response.response_data,"%s%d","error:",mdrm_api_http_code);
                        play_param->dash_wv_license_response.response_data[MAX_ERROR_STR_LEN-1] = '\0';
                    }
                    else
                    {
                        free_play_params = true;
                        XDEBUG_LOW_REPORT_0(0u,"LicenseResponseCallback:: Memory allocation for license error response failed...!!");
                    }
                }
            }

            if(free_play_params)
            {
                APIFree((void*)play_param);
                play_param = NULL;
                stat = X_ERROR;
            }
        }
        else
        {
            stat = X_ERROR;
            XDEBUG_LOW_REPORT_0(0u,"LicenseResponseCallback:: Memory allocation failed for PLAYER_PARAMETER...!!");
        }

        if (X_OK == stat)
        {
            msg.msg_class = PSC_MSG_CLASS;
            msg.type = E_HTTP_NON_TS_MSG_TYPE_LICENSE_RESPONSE;
            msg.info.l[0] = client_response->request_handle;
            msg.info.vfp[1] = play_param;
            XTV_SendMessage(&msg);
        }
    }
}

PRVFUNC void performServiceCertificateRequest(UBYTE playing_index)
{
    XDEBUG_DEFINE_FUNC("performServiceCertificateRequest")

    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    MDRM_API_REQUEST_PARAMETERS  request_params = {0};
    PLAYER_PARAMETER *play_params = NULL;

    XDEBUG_LOW_REPORT_0(0u, "performServiceCertificateRequest" );

    request_params.request_type = MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE;
    player_data[playing_index].http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
    mdrm_status = MDRM_API_PerformRequest(&request_params, (MDRM_API_USER_TAG)XNULL, ServiceCertificateResponseCallback, &(player_data[playing_index].http_nts_drm_info.mdrm_request_handle));
    if(mdrm_status == MDRM_API_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_1(0u, "performServiceCertificateRequest:MDRM_API_PerformRequest sucess mdrm_request_handle [%d]" ,player_data[playing_index].http_nts_drm_info.mdrm_request_handle);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u, "performServiceCertificateRequest:Updating MDRM_API_PerformRequest failure." );

        play_params = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));
        if(play_params != NULL)
        {
            memset(play_params,0,sizeof(PLAYER_PARAMETER));
            play_params->dash_wv_license_response.response_length = 0;
            play_params->dash_wv_license_response.response_data = NULL;
            play_params->dash_wv_service_cert_response.httpStatus = MDRM_INTERNAL_FAILURE_ERR;
            APISetPlayerSessionParameter(player_data[playing_index].player_handle,
                                         player_data[playing_index].session_handle,
                                         PLAYER_PARAMETER_TYPE_SERVICE_CERTIFICATE_RESPONSE,
                                         play_params);
            APIFree((void*)play_params);
            play_params = NULL;
        }
        XDEBUG_LOW_REPORT_0(0u, "performServiceCertificateRequest:MDRM_API_PerformRequest failed" );
    }
}

PRVFUNC void performProvisioningRequest(UBYTE playing_index, UBYTE* provision_req_data, USHORT prov_re_data_len)
{
    XDEBUG_DEFINE_FUNC("performProvisioningRequest")

    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    MDRM_API_REQUEST_PARAMETERS request_params = {0};
    MDRM_API_REQ_RESP_PARAM_TYPE provisioningRequest[] = {
                                                       MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA,
                                                      };
    UBYTE  num_of_params = 0;
    STATUS status = X_ERROR;
    UBYTE loop_count  = 0;
    UBYTE provisioningData[REQUEST_BUFFER_MAX]={0};
    PLAYER_PARAMETER *play_params = NULL;

    XDEBUG_LOW_REPORT_0(0u, "performProvisioningRequest" );
    num_of_params = sizeof(provisioningRequest)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);

    request_params.request.provisionin_params =
        (MDRM_API_PROVISIONING_PARAMS*)APIMalloc(sizeof(MDRM_API_PROVISIONING_PARAMS));

    if(NULL != request_params.request.provisionin_params)
    {
        request_params.request.provisionin_params->params  =
                    (MDRM_API_REQ_RESP_PARAM*)APIMalloc(sizeof(MDRM_API_REQ_RESP_PARAM) * num_of_params);
        if( NULL != request_params.request.provisionin_params->params)
        {
           request_params.request_type = MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST;
           request_params.request.provisionin_params->number_of_params = num_of_params;
           status = X_OK;

           for(; ((loop_count < num_of_params) && (status == X_OK)); loop_count++)
           {
               request_params.request.provisionin_params->params[loop_count].param_type = provisioningRequest[loop_count];
               switch(provisioningRequest[loop_count])
               {
               case MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA:
                    strncpy(provisioningData,provision_req_data,prov_re_data_len);
                    request_params.request.provisionin_params->params[loop_count].param.provisioningRequestData= (char *)provisioningData;
                break;
                   default:
                        break;
               }
           }
           if(loop_count == num_of_params)
           {
                XDEBUG_LOW_REPORT_0(0u, "performProvisioningRequest :MDRM_API_PerformRequest" );
                player_data[playing_index].http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
                mdrm_status = MDRM_API_PerformRequest(&request_params, (MDRM_API_USER_TAG)XNULL, ProvisioningResponseCallback, &(player_data[playing_index].http_nts_drm_info.mdrm_request_handle));
                if(mdrm_status == MDRM_API_STATUS_OK)
                {
                    status = X_OK;
                    XDEBUG_LOW_REPORT_0(0u, "performProvisioningRequest:MDRM_API_PerformRequest sucess" );
                }
                else
                {
                    status  = X_ERROR;
                    XDEBUG_LOW_REPORT_0(0u, "performProvisioningRequest:Updating MDRM_API_PerformRequest failure." );
                    play_params = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));
                    if(play_params != NULL)
                    {
                        memset(play_params,0,sizeof(PLAYER_PARAMETER));

                        play_params->dash_wv_prov_response.response_length = MAX_ERROR_STR_LEN;
                        play_params->dash_wv_prov_response.response_data = APIMalloc(play_params->dash_wv_prov_response.response_length);
                        if(NULL != play_params->dash_wv_prov_response.response_data)
                        {
                            sprintf(play_params->dash_wv_prov_response.response_data,"%s%d","error:",MDRM_INTERNAL_FAILURE_ERR);
                            play_params->dash_wv_prov_response.response_data[MAX_ERROR_STR_LEN-1] = '\0';
                            APISetPlayerSessionParameter(player_data[playing_index].player_handle,
                                                         player_data[playing_index].session_handle,
                                                         PLAYER_PARAMETER_TYPE_PROVISION_REPONSE,
                                                         play_params);
                            APIFree((void*)play_params->dash_wv_prov_response.response_data);
                            play_params->dash_wv_prov_response.response_data = NULL;
                        }
                        APIFree((void*)play_params);
                        play_params = NULL;
                    }
                }
           }
        }
    }
    if ( NULL != request_params.request.provisionin_params->params)
    {
        APIFree(request_params.request.provisionin_params->params);
    }
    if(NULL != request_params.request.provisionin_params)
    {
        APIFree(request_params.request.provisionin_params);
    }
}

PRVFUNC void performKeyDownload(UBYTE playing_index, UBYTE* keyUri, USHORT KeyUriLength)
{
    XDEBUG_DEFINE_FUNC("performKeyDownload")

    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    MDRM_API_REQUEST_PARAMETERS request_params = {0};
    MDRM_API_REQ_RESP_PARAM_TYPE keyDownload[] = {
                                MDRM_API_PARAM_TYPE_S_KEY_DOWNLOAD
                             };
    UBYTE  num_of_params = 0;
    STATUS status = X_ERROR;
    UBYTE loop_count  = 0;
    UBYTE reqKeyUri[REQUEST_BUFFER_MAX]={0};
    PLAYER_PARAMETER *play_params = NULL;

    XDEBUG_LOW_REPORT_1(0u, "performKeyDownload Incoming keyUri [%s]", keyUri);
    num_of_params = sizeof(keyDownload)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
    request_params.request.keyDownload_params=
    (MDRM_API_KEY_DOWNLOAD_PARAMS*)APIMalloc(sizeof(MDRM_API_KEY_DOWNLOAD_PARAMS));

    if(NULL != request_params.request.keyDownload_params)
    {
        request_params.request.keyDownload_params->params  = (MDRM_API_REQ_RESP_PARAM*)APIMalloc(sizeof(MDRM_API_REQ_RESP_PARAM) * num_of_params);
        if( NULL != request_params.request.keyDownload_params->params)
        {
            request_params.request_type = MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD;
            request_params.request.keyDownload_params->number_of_params = num_of_params;
            status = X_OK;
            for(; ((loop_count < num_of_params) && (status == X_OK)); loop_count++)
            {
                request_params.request.keyDownload_params->params[loop_count].param_type = keyDownload[loop_count];
                switch(keyDownload[loop_count])
                {
                    case MDRM_API_PARAM_TYPE_S_KEY_DOWNLOAD:
                        strncpy(reqKeyUri,keyUri,KeyUriLength);
                        request_params.request.keyDownload_params->params[loop_count].param.keyUri = (char *)reqKeyUri;
                        break;
                    default:
                        break;
                }
            }

            if(loop_count == num_of_params)
            {
                player_data[playing_index].http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
                mdrm_status = MDRM_API_PerformRequest(&request_params, (MDRM_API_USER_TAG)XNULL, KeyDownloadResponseCallback, &(player_data[playing_index].http_nts_drm_info.mdrm_request_handle));
                if(mdrm_status == MDRM_API_STATUS_OK)
                {
                    status = X_OK;
                }
                else
                {
                    status  = X_ERROR;
                    XDEBUG_LOW_REPORT_0(0u, "performKeyDownload:Updating MDRM_API_PerformRequest failure." );
                    play_params = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));
                    if(play_params != NULL)
                    {
                        memset(play_params,0,sizeof(PLAYER_PARAMETER));

                        play_params->clearkey_key_response.response_length = MAX_ERROR_STR_LEN;
                        play_params->clearkey_key_response.response_data = APIMalloc(play_params->clearkey_key_response.response_length);
                        if(NULL != play_params->clearkey_key_response.response_data)
                        {
                            sprintf(play_params->clearkey_key_response.response_data,"%s%d","error:",MDRM_INTERNAL_FAILURE_ERR);
                            play_params->clearkey_key_response.response_data[MAX_ERROR_STR_LEN-1] = '\0';
                            APISetPlayerSessionParameter(player_data[playing_index].player_handle,
                                                         player_data[playing_index].session_handle,
                                                         PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE,
                                                         play_params);
                            APIFree((void*)play_params->clearkey_key_response.response_data);
                            play_params->clearkey_key_response.response_data = NULL;
                        }
                        APIFree((void*)play_params);
                        play_params = NULL;
                    }
                }
            }
        }
    }
    if ( NULL != request_params.request.keyDownload_params->params)
    {
    APIFree(request_params.request.keyDownload_params->params);
    }
    if(NULL != request_params.request.keyDownload_params)
    {
    APIFree(request_params.request.keyDownload_params);
    }
}

/*
* Wrapper to send license request to MDRM module and update error to player can be used by synamedia or thrid party provider
*/
static STATUS SendLicenseRequest(UBYTE playing_index,MDRM_API_REQUEST_PARAMETERS *request_params,MDRM_API_RESPONSE_CALLBACK response_callback)
{
    XDEBUG_DEFINE_FUNC("SendLicenseRequest");
    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    STATUS status = X_ERROR;
    PLAYER_PARAMETER *play_params = NULL;

    XDEBUG_LOW_REPORT_1(0u, "SendLicenseRequest tp cp blob len %d",request_params->request.third_party_licence_param->tp_cp_blob_len);
    XDEBUG_LOW_REPORT_1(0u, "SendLicenseRequest license_req_data_len %d",request_params->request.third_party_licence_param->license_challenge_len);

    player_data[playing_index].http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
    mdrm_status = MDRM_API_PerformRequest(request_params, (MDRM_API_USER_TAG)XNULL,response_callback, &(player_data[playing_index].http_nts_drm_info.mdrm_request_handle));

    if(mdrm_status == MDRM_API_STATUS_OK)
    {
        status = X_OK;
        XDEBUG_LOW_REPORT_0(0u, "SendLicenseRequest:MDRM_API_PerformRequest sucess" );
    }
    else
    {
        status  = X_ERROR;
        XDEBUG_ERROR_0(0u, "SendLicenseRequest:Updating MDRM_API_PerformRequest failure." );
        play_params = (PLAYER_PARAMETER*)APIMalloc(sizeof(PLAYER_PARAMETER));
        if(play_params != NULL)
        {
            memset(play_params,0,sizeof(PLAYER_PARAMETER));

            play_params->dash_wv_license_response.response_length = MAX_ERROR_STR_LEN;
            play_params->dash_wv_license_response.response_data = APIMalloc(play_params->dash_wv_license_response.response_length);
            if(NULL != play_params->dash_wv_license_response.response_data)
            {
                sprintf(play_params->dash_wv_license_response.response_data,"%s%d","error:",MDRM_INTERNAL_FAILURE_ERR);
                play_params->dash_wv_license_response.response_data[MAX_ERROR_STR_LEN-1] = '\0';
                APISetPlayerSessionParameter(player_data[playing_index].player_handle,
                                             player_data[playing_index].session_handle,
                                             PLAYER_PARAMETER_TYPE_LICENSE_REPONSE,
                                             play_params);
                APIFree((void*)play_params->dash_wv_license_response.response_data);
                play_params->dash_wv_license_response.response_data = NULL;
            }
            APIFree((void*)play_params);
            play_params = NULL;
        }
    }
    return status;
}

PRVFUNC void performLicenseRequest(UBYTE playing_index, UBYTE* license_req_data, USHORT license_req_data_len)
{
        XDEBUG_DEFINE_FUNC("performLicenseRequest");
        STATUS status = X_ERROR;

        //Different utils for different drm provider
        XDEBUG_LOW_REPORT_1(0u, "performLicenseRequest: content source[%d]",player_data[playing_index].http_nts_drm_info.content_source);
        if(player_data[playing_index].http_nts_drm_info.content_source == PLAYER_DRM_CONTENT_SOURCE_SYNAMEDIA)
        {
            status = PerformLicenseRequestForSynamedia(playing_index,license_req_data,license_req_data_len);
        }
        else if(player_data[playing_index].http_nts_drm_info.content_source ==PLAYER_DRM_CONTENT_SOURCE_THIRD_PARTY)
        {
            status = PerformLicenseRequestForThirdParty(playing_index,license_req_data,license_req_data_len);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "performLicenseRequest:Invalid drm source");
        }
        if(status != X_OK)
        {
            XDEBUG_ERROR_1(0u,"performLicenseRequest error [%d]",status);
        }
}

/*
*Util function for handling license for third party
*Input playing_index - playing_index player instace
*      license_req_data -license challenge
*      license_req_data_len -licence challenge len
*/

static STATUS PerformLicenseRequestForThirdParty(UBYTE playing_index,UBYTE * license_req_data,USHORT license_req_data_len)
{
    XDEBUG_DEFINE_FUNC("PerformLicenseRequestForThirdParty");
    STATUS status = X_ERROR;
    MDRM_API_REQUEST_PARAMETERS  request_params = {0};
    MDRM_API_LICENSE_THIRD_PARTY_LICENSE_PARAMS third_party_licence_param;

    XDEBUG_LOW_REPORT_1(0u, "PerformLicenseRequestForThirdParty tp cp blob len %d",player_data[playing_index].http_nts_drm_info.tp_cp_blob_len);
    XDEBUG_LOW_REPORT_1(0u, "PerformLicenseRequestForThirdParty license_req_data_len %d",license_req_data_len);

    request_params.request_type = MDRM_API_REQUEST_TYPE_LICENSE_REQUEST;
    request_params.content_source = MRDRM_API_DRM_CONTENT_SOURCE_THIRD_PARTY;
    third_party_licence_param.tp_cp_blob = player_data[playing_index].http_nts_drm_info.tp_cp_blob;
    third_party_licence_param.tp_cp_blob_len = player_data[playing_index].http_nts_drm_info.tp_cp_blob_len;
    third_party_licence_param.license_challenge = license_req_data;
    third_party_licence_param.license_challenge_len = license_req_data_len;
    request_params.request.third_party_licence_param = &third_party_licence_param;

    status = SendLicenseRequest(playing_index,&request_params,LicenseResponseCallback);

    if(status != X_OK)
    {
        XDEBUG_ERROR_1(0u, "PerformLicenseRequestForThirdParty SendLicenseRequest() Thrown error = [%d]",status);
    }
    return status;
}


static STATUS PerformLicenseRequestForSynamedia(UBYTE playing_index, UBYTE* license_req_data, USHORT license_req_data_len)
{
    XDEBUG_DEFINE_FUNC("PerformLicenseRequestForSynamedia")

    MDRM_API_REQUEST_PARAMETERS  request_params = {0};
    UBYTE num_of_params = 0;
    STATUS status = X_ERROR;
    UBYTE loop_count  = 0;
    UBYTE contentType = 1;
    UBYTE licenseChallenge[REQUEST_BUFFER_MAX] = {0};
    int i = 0, j = 0;
    MDRM_API_REQ_RESP_PARAM_TYPE licenseRequest[] = {
    MDRM_API_PARAM_TYPE_S_CONTENT_ID,
    MDRM_API_PARAM_TYPE_I_CONTENT_TYPE,
    MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN,
    MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE
    };
    XDEBUG_LOW_REPORT_0(0u, "PerformLicenseRequestForSynamedia" );
    num_of_params = sizeof(licenseRequest)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
    request_params.request.license_params=
    (MDRM_API_LICENSE_PARAMS*)APIMalloc(sizeof(MDRM_API_LICENSE_PARAMS));
    if(NULL != request_params.request.license_params)
    {
        request_params.request.license_params->params  =
        (MDRM_API_REQ_RESP_PARAM*)APIMalloc(sizeof(MDRM_API_REQ_RESP_PARAM) * num_of_params);
        if( NULL != request_params.request.license_params->params)
        {
           request_params.request_type = MDRM_API_REQUEST_TYPE_LICENSE_REQUEST;
           request_params.content_source = MRDRM_API_DRM_SOURCE_SYNAMEDIA;
           request_params.request.license_params->number_of_params = num_of_params;
           status = X_OK;
           for(; ((loop_count < num_of_params) && (status == X_OK)); loop_count++)
           {
               request_params.request.license_params->params[loop_count].param_type = licenseRequest[loop_count];
               switch(licenseRequest[loop_count])
               {
                   case MDRM_API_PARAM_TYPE_S_CONTENT_ID:
                        request_params.request.license_params->params[loop_count].param.content_id= player_data[playing_index].http_nts_drm_info.assetID;
                        break;

                   case MDRM_API_PARAM_TYPE_I_CONTENT_TYPE:
                        request_params.request.license_params->params[loop_count].param.License_content_type = player_data[playing_index].http_nts_drm_info.content_type;
                        break;

                   case MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN:
                        request_params.request.license_params->params[loop_count].param.authorizationToken= player_data[playing_index].http_nts_drm_info.auth_tokenID;
                        break;

                   case MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE:
                        strncpy(licenseChallenge,license_req_data, license_req_data_len);
                        request_params.request.license_params->params[loop_count].param.licenseChallenge= (char *)licenseChallenge;
                        break;

                   default:
                        break;
               }
            }
            if(loop_count == num_of_params)
            {
                status = SendLicenseRequest(playing_index,&request_params,LicenseResponseCallback);
                if(status != X_OK)
                {
                    XDEBUG_ERROR_1(0u, "PerformLicenseRequestForSynamedia SendLicenseRequest() Thrown error = [%d]",status);
                }
            }
          }
    }
    if ( NULL != request_params.request.license_params->params)
    {
        APIFree(request_params.request.license_params->params);
    }
    if(NULL != request_params.request.license_params)
    {
        APIFree(request_params.request.license_params);
    }
    return status;
}
#endif

static void ConvertIPErrorsToPlayerHTTPErrors(ULONG ip_errors, PLAYER_ERROR_REASON* player_http_errors)
{
    switch(ip_errors)
    {
        case IP_PLAYER_HTTP_INVALID_URL:
            *player_http_errors = PLAYER_ERROR_REASON_IP_INVALID_URL;
        break;

        case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
            *player_http_errors = PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND;
        break;

        case IP_PLAYER_HTTP_ACCESS_FORBIDDEN:
            *player_http_errors = PLAYER_ERROR_REASON_IP_ACCESS_DENIED;
        break;

        case IP_PLAYER_HTTP_NETWORK_DOWN:
            *player_http_errors = PLAYER_ERROR_REASON_IP_NETWORK_DOWN;
        break;

        case IP_PLAYER_HTTP_ERROR_UNKNOWN:
            *player_http_errors = PLAYER_ERROR_REASON_CONNECTION_ERROR;
            break;
    }
}

static XSTATUS ConvertIPErrorsToPlayerDRMErrors(ULONG ip_errors, PLAYER_ERROR_REASON* player_drm_errors)
{
    XSTATUS stat = X_OK;

    switch(ip_errors)
    {
        case IP_PLAYER_DRM_PROVISIONING_FAILED:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DRM_PROVISIONING_FETCH_ERROR;
        }
        break;
        case IP_PLAYER_DRM_LICENSE_FAILED:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DRM_LICENSE_FETCH_ERROR;
        }
        break;
        case IP_PLAYER_DRM_PROVISIONING_UPDATE_FAILED:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DRM_PROVISIONING_UPDATE_ERROR;
        }
        break;
        case IP_PLAYER_DECRYPTION_FAILURE:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DRM_LICENSE_UPDATE_ERROR;
        }
        break;
        case IP_PLAYER_DRM_CONTENT_DECRYPTION_FAILED:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DRM_DECRYPTION_ERROR;
        }
        break;
        case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND;
        }
        break;
        case IP_PLAYER_DRM_SERVICE_CERT_ERROR:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DRM_SERVICE_CERT_ERROR;
        }
        break;
        case IP_PLAYER_DISK_ERROR:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_DISK_ERROR;
        }
        break;
        case IP_PLAYER_INTERNAL_API_FAILURE:
        {
            *player_drm_errors = PLAYER_ERROR_REASON_INTERNAL_API_FAILURE;
        }
        break;
        default:
            stat = X_ERROR;
        break;
    }
    return stat;
}

PRVFUNC void FreeAdEventList(PLAYER_AD_EVENT_LIST * ad_eventlist)
{
    uint32_t i = 0;

    if(NULL != ad_eventlist)
    {
        if(ad_eventlist->adEvent != NULL)
        {
            for(i = 0; i < ad_eventlist->adEventCount; i++ )
            {
                if( NULL != ad_eventlist->adEvent[i].id )
                {
                    APIFree( ad_eventlist->adEvent[i].id );
                    ad_eventlist->adEvent[i].id = NULL;
                    ad_eventlist->adEvent[i].idLength = 0;
                }

                if( NULL != ad_eventlist->adEvent[i].message )
                {
                    APIFree( ad_eventlist->adEvent[i].message );
                    ad_eventlist->adEvent[i].message = NULL;
                    ad_eventlist->adEvent[i].messageLength = 0;
                }
            }

            APIFree(ad_eventlist->adEvent);
            ad_eventlist->adEvent = NULL;
            ad_eventlist->adEventCount = 0;
        }
    }
}

PRVFUNC void ClearAdEventLists(HTTP_NONTS_PLYR_ASSET_DETAILS *http_nts_asset_details)
{
    if(NULL != http_nts_asset_details)
    {
        http_nts_asset_details->isAssetInfoNotified = XFALSE;
        FreeAdEventList( &(http_nts_asset_details->adtrackingList) );
        FreeAdEventList( &(http_nts_asset_details->adbreaksList) );
        FreeAdReportingDiagnosticsInfoList(&ad_reporting_info_list);
    }
}

PRVFUNC void FreeAdReportingDiagnosticsInfoList(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *ad_reporting_info_list)
{
    if(NULL != ad_reporting_info_list->ad_reporting_diag)
    {
        APIFree(ad_reporting_info_list->ad_reporting_diag);
        ad_reporting_info_list->ad_reporting_diag = NULL;
    }
    ad_reporting_info_list->ad_report_event_count = 0;
}

PRVFUNC void FreeEventStream(PLAYER_EVENTSTREAM *eventstream)
{
    uint32_t i = 0, j = 0;
    if(NULL != eventstream)
    {
        if(NULL != eventstream->dateRangeInfo && eventstream->dateRangeCount > 0)
        {
            for(i = 0; i < eventstream->dateRangeCount; i++)
            {
                if(NULL != eventstream->dateRangeInfo[i].classId)
                {
                    APIFree(eventstream->dateRangeInfo[i].classId);
                    eventstream->dateRangeInfo[i].classId = NULL;
                }

                if(NULL != eventstream->dateRangeInfo[i].id)
                {
                    APIFree(eventstream->dateRangeInfo[i].id);
                    eventstream->dateRangeInfo[i].id = NULL;
                }

                if(NULL != eventstream->dateRangeInfo[i].classIdValue)
                {
                    APIFree(eventstream->dateRangeInfo[i].classIdValue);
                    eventstream->dateRangeInfo[i].classIdValue = NULL;
                }

                if(NULL != eventstream->dateRangeInfo[i].dateRangeParams)
                {
                    for(j = 0; j < (eventstream->dateRangeInfo[i].dateRangeParamsCount); j++)
                    {
                        if(NULL != eventstream->dateRangeInfo[i].dateRangeParams[j].attrId)
                        {
                            APIFree(eventstream->dateRangeInfo[i].dateRangeParams[j].attrId);
                            eventstream->dateRangeInfo[i].dateRangeParams[j].attrId = NULL;
                        }

                        if(NULL != eventstream->dateRangeInfo[i].dateRangeParams[j].attrValue)
                        {
                            APIFree(eventstream->dateRangeInfo[i].dateRangeParams[j].attrValue);
                            eventstream->dateRangeInfo[i].dateRangeParams[j].attrValue = NULL;
                        }
                    }

                    APIFree(eventstream->dateRangeInfo[i].dateRangeParams);
                    eventstream->dateRangeInfo[i].dateRangeParams = NULL;
                }
            }

            APIFree(eventstream->dateRangeInfo);
            eventstream->dateRangeInfo = NULL;
        }
    }

}

/* skips all whitespace anywhere.
   converts characters, four at a time, starting at (or after)
   src from base - 64 numbers into three 8 bit bytes in the target area.
   it returns the number of data bytes stored at the target, or -1 on error.
 */
PRVFUNC int Base64Decode(const char *src, unsigned char *target, size_t targsize)
{
        int tarindex, state, ch;
        unsigned char nextbyte;
        char *pos;

        state = 0;
        tarindex = 0;

        while ((ch = *src++) != '\0') {
                if (isspace((unsigned char)ch))        /* Skip whitespace anywhere. */
                        continue;

                if (ch == Pad64)
                        break;

                pos = strchr(Base64, ch);
                if (pos == NULL)                /* A non-base64 character. */
                        return (-1);

                switch (state) {
                case 0:
                        if (target) {
                                if ((size_t)tarindex >= targsize)
                                        return (-1);
                                target[tarindex] = (pos - Base64) << 2;
                        }
                        state = 1;
                        break;
                case 1:
                        if (target) {
                                if ((size_t)tarindex >= targsize)
                                        return (-1);
                                target[tarindex]   |=  (pos - Base64) >> 4;
                                nextbyte = ((pos - Base64) & 0x0f) << 4;
                                if ((size_t)tarindex + 1 < targsize)
                                        target[tarindex + 1] = nextbyte;
                                else if (nextbyte)
                                        return (-1);
                        }
                        tarindex++;
                        state = 2;
                        break;
                case 2:
                        if (target) {
                                if ((size_t)tarindex >= targsize)
                                        return (-1);
                                target[tarindex]   |=  (pos - Base64) >> 2;
                                nextbyte = ((pos - Base64) & 0x03) << 6;
                                if ((size_t)tarindex + 1 < targsize)
                                        target[tarindex + 1] = nextbyte;
                                else if (nextbyte)
                                        return (-1);
                        }
                        tarindex++;
                        state = 3;
                        break;
                case 3:
                        if (target) {
                                if ((size_t)tarindex >= targsize)
                                        return (-1);
                                target[tarindex] |= (pos - Base64);
                        }
                        tarindex++;
                        state = 0;
                        break;
                default:
        /*
         * As no default case will happen, this is commented for the MISRA KW warning since as per MISRA.STDLIB.ABORT
         * for safety purpose return -1 is included
         */
#if 0
                        abort();
#else
            return (-1);
#endif
            break;
                }
        }

        /*
         * We are done decoding Base-64 chars.  Let's see if we ended
         * on a byte boundary, and/or with erroneous trailing characters.
         */

        if (ch == Pad64) {              /* We got a pad char. */
                ch = *src++;            /* Skip it, get next. */
                switch (state) {
                case 0:         /* Invalid = in first position */
                case 1:         /* Invalid = in second position */
                        return (-1);

                case 2:         /* Valid, means one byte of info */
                        /* Skip any number of spaces. */
                        for ((void)NULL; ch != '\0'; ch = *src++)
                                if (!isspace((unsigned char)ch))
                                        break;
                        /* Make sure there is another trailing = sign. */
                        if (ch != Pad64)
                                return (-1);
                        ch = *src++;            /* Skip the = */
                        /* Fall through to "single trailing =" case. */
                        /* FALLTHROUGH */

                case 3:         /* Valid, means two bytes of info */
                        /*
                         * We know this char is an =.  Is there anything but
                         * whitespace after it?
                         */
                        for ((void)NULL; ch != '\0'; ch = *src++)
                                if (!isspace((unsigned char)ch))
                                        return (-1);

                        /*
                         * Now make sure for cases 2 and 3 that the "extra"
                         * bits that slopped past the last full byte were
                         * zeros.  If we don't check them, they become a
                         * subliminal channel.
                         */
                        if (target && (size_t)tarindex < targsize &&
                            target[tarindex] != 0)
                                return (-1);
                }
        } else {
                /*
                 * We ended by seeing the end of the string.  Make sure we
                 * have no partial bytes lying around.
                 */
                if (state != 0)
                        return (-1);
        }

        return (tarindex);
}


PRVFUNC uint32_t CalculateBase64DecodeLength(const char* b64data, uint32_t b64data_len)
{
  uint32_t b64Length = 0;
  uint32_t endCharLen = 0;

  if(b64data_len <=0)
  {
    b64Length = strlen(b64data);
  }
  else
  {
    b64Length = b64data_len;
  }


  if (b64data[b64Length-1] == '=' && b64data[b64Length-2] == '=')
  {
      endCharLen = 2;
  }
  else if (b64data[b64Length-1] == '=')
  {
      endCharLen = 1;
  }
  else
  {
    /*MISRA*/
  }

  return (((int)b64Length * 3) / 4) - endCharLen;
}

/* Allowed characters in the URL as per
 * "https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/encodeURI"
 */
PRVFUNC bool isSpecialChar(char ch)
{
    bool ret_value = false;

    switch (ch)
    {
        case '-':
        case '_':
        case '.':
        case '!':
        case '~':
        case '*':
        case '\'':
        case '(':
        case ')':
        case ';':
        case '/':
        case '?':
        case ':':
        case '@':
        case '&':
        case '=':
        case '+':
        case '$':
        case ',':
        case '#':
            ret_value = true;
        break;
    }

    return ret_value;
}

PRVFUNC void EncodeToken(char* token, uint32_t token_len , char* encoded_token)
{
    const char *dec2hex = "0123456789abcdef";
    unsigned char *pSrc = NULL;
    unsigned char *str_end = NULL;

    pSrc = token;
    str_end = pSrc + token_len;

    if((token != NULL) && (encoded_token != NULL))
    {
        for (; pSrc < str_end; ++pSrc)
        {
            if(isalnum(*pSrc) || (isSpecialChar(*pSrc)))
            {
                *encoded_token++ = *pSrc;
            }
            else
            {
                *encoded_token++ = '%';
                *encoded_token++ = dec2hex[*pSrc >> 4];
                *encoded_token++ = dec2hex[*pSrc & 15];
            }
        }
    }
}

PRVFUNC void EncodeEventMessage(unsigned char** base64decoded_data, uint32_t* base64decode_length)
{
    char *encodedText = NULL,
         *base64decoded_data_copy = NULL,
         *encoded_token = NULL,
         *query_url = NULL,
         *token = NULL;
    uint32_t post_url_len = 0,
             query_url_len = 0,
             token_len = 0,
             enc_token_len = 0,
             encoded_url_len = 0;

    XDEBUG_DEFINE_FUNC("EncodeEventMessage")

    /* Query URL parsing will lead to modifying the original data, so make a copy */
    base64decoded_data_copy = (char *)APIMalloc(sizeof(char)*(*base64decode_length+1));
    if(base64decoded_data_copy != NULL)
    {
        memset(base64decoded_data_copy, '\0', *base64decode_length + 1);
        strncpy((void*)base64decoded_data_copy, (void*)*base64decoded_data, *base64decode_length);
        base64decoded_data_copy[*base64decode_length]='\0';

        /* Parse the string to retrieve query url to apply encoding */
        query_url = strstr(base64decoded_data_copy, QUERY_PARAMETER_IDENTIFIER);
        if(query_url != NULL)
        {
            query_url_len = strlen(query_url);
            post_url_len = *base64decode_length - query_url_len;

            /* The encoding notation replaces the desired character with three characters:
             * a percent sign and two hexadecimal digits that correspond to the position of the character in the ASCII character set.
             */
            encoded_url_len = post_url_len + (query_url_len)*3 + 1;
            encodedText = (char *)APIMalloc(sizeof(char) * encoded_url_len);
            if(encodedText != NULL)
            {
                /* encodedText memory will be freed by the caller */
                memset(encodedText, '\0', encoded_url_len);
                strncpy((void*)encodedText, (void*)base64decoded_data_copy, post_url_len);
                encodedText[post_url_len]='\0';

                /* Retrieve the fragment token to be encoded*/
                token = strtok(query_url+1, FRAGMENT_IDENTIFIER);
                while (token != NULL)
                {
                    token_len = strlen(token);
                    enc_token_len = token_len*3 + 1;
                    encoded_token = (char *)APIMalloc(sizeof(char) * enc_token_len);
                    if(encoded_token != NULL)
                    {
                        memset(encoded_token,'\0',enc_token_len);
                        EncodeToken(token, token_len, encoded_token);
                        strncat(encodedText, encoded_token, enc_token_len);
                        APIFree(encoded_token);
                        encoded_token = NULL;
                        token = strtok(NULL, FRAGMENT_IDENTIFIER);
                        if(token != NULL)
                        {
                            strncat(encodedText, FRAGMENT_IDENTIFIER, 1);
                        }
                    }
                    else
                    {
                        XDEBUG_ERROR_0(0u, "ERROR: Unable to allocate memory for encoded token!" );
                        APIFree(encodedText);
                        encodedText = NULL;
                        break;
                    }
                }
                if(encodedText != NULL)
                {
                    encoded_url_len = strlen(encodedText) + 1;
                    if(*base64decode_length != encoded_url_len)
                    {
                        APIFree(*base64decoded_data);
                        encodedText[encoded_url_len] = '\0';
                        *base64decode_length =  encoded_url_len;
                        *base64decoded_data = encodedText;
                    }
                    else
                    {
                        XDEBUG_ERROR_0(0u, "ERROR: No special characters to be encoded in the URL!" );
                        APIFree(encodedText);
                        encodedText = NULL;
                    }
                }
            }
            else
            {
                XDEBUG_ERROR_0(0u, "ERROR: Unable to allocate memory for encodedText!" );
            }
        }
        else
        {
            XDEBUG_ERROR_0(0u, "ERROR: Unable to extract query url!" );
        }

        APIFree(base64decoded_data_copy);
        base64decoded_data_copy = NULL;
    }
    else
    {
        XDEBUG_ERROR_0(0u, "ERROR: Unable to allocate memory for base64decoded_data_copy!" );
    }
}

PRVFUNC XSTATUS Base64decodeEventMessage(const char* b64data, uint32_t b64data_len, unsigned char** base64decoded_data, uint32_t *base64decode_length)
{
  uint32_t decodeLength = 0;
  int convertedLength = 0;
  XSTATUS status = X_OK;
  unsigned char* base64decoded_message = NULL;

  XDEBUG_DEFINE_FUNC("Base64decodeEventMessage")

  if( (NULL != b64data) && (b64data_len > 0) )
  {
    decodeLength = CalculateBase64DecodeLength(b64data, b64data_len);

    base64decoded_message = (unsigned char*) APIMalloc(decodeLength + 1);

    if(NULL != base64decoded_message)
    {
      memset(base64decoded_message, 0, decodeLength + 1);

      convertedLength = Base64Decode(b64data, base64decoded_message, decodeLength);

      if(convertedLength == -1)
      {
        /* Base64 decoding has failed. Free the allocated memory */
        APIFree(base64decoded_message);
        base64decoded_message = NULL;
        base64decode_length = 0;
        status = X_ERROR;
      }
      else
      {
        base64decoded_message[decodeLength]='\0';
        *base64decode_length = decodeLength + 1;
        *base64decoded_data = base64decoded_message;
      }
    }
    else
    {
        XDEBUG_ERROR_0(0u, "ERROR: Unable to allocate memory for base64 decoded data!" );
        status = X_ERROR;
    }
  }

  return status;
}

/* Helper function to copy adbreak.v2 xmlData attrValue to ad event message */
PRVFUNC XSTATUS CopyAdbreakV2XmlAttrValueToAdEventMessage(unsigned char *attrValue, uint32_t attrValueLength,
                                                         unsigned char **ad_message, uint32_t *messageLength)
{
#ifdef SAFEC_LIB_SUPPORT
    errno_t err_status = EOK;
#endif

    if ((NULL == attrValue) || (NULL == ad_message) || (NULL == messageLength))
    {
        XDEBUG_ERROR_0(0u, "ERROR: Invalid parameters to ProcessAdbreakV2Message");
        return X_ERROR;
    }

    /* Initialize messageLength */
    *messageLength = 0 ;

    /* Allocate and copy message */
    *ad_message = (unsigned char*) APIMalloc(attrValueLength + 1);
    if (NULL == *ad_message)
    {
        XDEBUG_ERROR_0(0u, "ERROR: Unable to allocate memory for adbreak.v2 event message!");
        return X_ERROR;
    }

#ifdef SAFEC_LIB_SUPPORT
    err_status = memset_s(*ad_message, attrValueLength + 1, 0, attrValueLength + 1);
    if (err_status != EOK)
    {
        XDEBUG_ERROR_1(0u, "ERROR: memset_s failed for adbreak.v2 event message! err=%d", err_status);
        APIFree(*ad_message);
        *ad_message = NULL;
        return X_ERROR;
    }

    err_status = memcpy_s(*ad_message, attrValueLength + 1, attrValue, attrValueLength);
    if (err_status != EOK)
    {
        XDEBUG_ERROR_1(0u, "ERROR: memcpy_s failed for adbreak.v2 event message! err=%d", err_status);
        APIFree(*ad_message);
        *ad_message = NULL;
        return X_ERROR;
    }
#else
    memset(*ad_message, 0, attrValueLength + 1);
    memcpy(*ad_message, attrValue, attrValueLength);
#endif

    (*ad_message)[attrValueLength] = '\0';
    *messageLength = attrValueLength + 1;

    return X_OK;
}

PRVFUNC XSTATUS ParseAdEventMessage(PLAYER_DATE_RANGE_INFO *daterange_info, PLAYER_AD_EVENT_INFO *ad_event)
{
  XSTATUS status = X_OK;
#ifdef SAFEC_LIB_SUPPORT
  int indicator = 0;
#endif

  XDEBUG_DEFINE_FUNC("ParseAdEventMessage")

  if( (NULL != daterange_info) && (NULL != ad_event) )
  {
    if(daterange_info->dateRangeParamsCount >= 1)
    {
      if( (NULL != daterange_info->dateRangeParams[0].attrId) && (NULL != daterange_info->dateRangeParams[0].attrValue) )
      {
        /* As of now we are expecting only one attribute in dateRangeParams*/
        if(daterange_info->dateRangeParamsCount > 1)
        {
          XDEBUG_ERROR_0(0u, "WARNING: dateRangeParams count is more than One. Only the first entry will be parsed." );
        }

        /* Parse the event stream and get the URL and urlLength */
        if( (daterange_info->dateRangeParams[0].attrIdLength == (sizeof(STRING_MESSAGEDATA) -1)) && (strncasecmp((const char*)daterange_info->dateRangeParams[0].attrId, (const char*)STRING_MESSAGEDATA, daterange_info->dateRangeParams[0].attrIdLength) == 0) )
        {

          /* Do base64 decoding of the attrValue to get the event data. */
          status = Base64decodeEventMessage(daterange_info->dateRangeParams[0].attrValue, (uint32_t)(daterange_info->dateRangeParams[0].attrValueLength), &(ad_event->message), &(ad_event->messageLength));

          /* Since this code cannot be tested, url encoding is not considered */
        }
        else if( (daterange_info->dateRangeParams[0].attrIdLength == (sizeof(STRING_XMLDATA) -1) ) && (strncasecmp((const char*)daterange_info->dateRangeParams[0].attrId, (const char*)STRING_XMLDATA, daterange_info->dateRangeParams[0].attrIdLength) == 0) )
        {
          if( (daterange_info->classIdLength == (sizeof(STRING_CLASSID_VARIANT1) -1) ) && (strncasecmp((const char*)daterange_info->classId, STRING_CLASSID_VARIANT1, daterange_info->classIdLength) == 0)
            ||(daterange_info->classIdLength == (sizeof(STRING_CLASSID_VARIANT2) -1) ) && (strncasecmp((const char*)daterange_info->classId, STRING_CLASSID_VARIANT2, daterange_info->classIdLength) == 0))
          {
            /* For urn:scte:scte35:2014:xml+binary schema, Remove <scte35:Binary> from the beginning of the attrValue
             and </scte35:Binary> from the end of the attrValue to extract the base64 encoded event message. */
            if(strncasecmp(daterange_info->dateRangeParams[0].attrValue, BEGINNING_STRING_TO_REMOVE, sizeof(BEGINNING_STRING_TO_REMOVE)-1 ) == 0)
            {
              /* Remove <scte35:Binary> from the beginning. */
              memmove(daterange_info->dateRangeParams[0].attrValue, (daterange_info->dateRangeParams[0].attrValue + sizeof(BEGINNING_STRING_TO_REMOVE)-1), (daterange_info->dateRangeParams[0].attrValueLength - (sizeof(BEGINNING_STRING_TO_REMOVE)-1)) );

              daterange_info->dateRangeParams[0].attrValueLength = daterange_info->dateRangeParams[0].attrValueLength - (sizeof(BEGINNING_STRING_TO_REMOVE)-1);

              /* Now remove </scte35:Binary> from the end of the attrValue */
              /* Abr should fill correct length of attrValue string in attrValueLength field. */
              if(strncasecmp((daterange_info->dateRangeParams[0].attrValue + (daterange_info->dateRangeParams[0].attrValueLength - (sizeof(END_STRING_TO_REMOVE) - 1) ) ), END_STRING_TO_REMOVE, sizeof(END_STRING_TO_REMOVE)-1 ) == 0)
              {
                daterange_info->dateRangeParams[0].attrValueLength = daterange_info->dateRangeParams[0].attrValueLength - (sizeof(END_STRING_TO_REMOVE) - 1);
                daterange_info->dateRangeParams[0].attrValue[daterange_info->dateRangeParams[0].attrValueLength] = '\0';

                /* Now do base64 decoding */
                status = Base64decodeEventMessage(daterange_info->dateRangeParams[0].attrValue, (uint32_t)(daterange_info->dateRangeParams[0].attrValueLength), &(ad_event->message), &(ad_event->messageLength));
                if((status == X_OK) && (daterange_info->classIdValueLength != 0))
                {
                    /* Perform URL encoding for tracking/impression  url's as per
                     * "https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/encodeURI"
                     */
                    if(strncasecmp((const char*) daterange_info->classIdValue, CLASS_ID_VAL_TRACKING, daterange_info->classIdValueLength) == 0)
                    {
                        EncodeEventMessage(&ad_event->message, &ad_event->messageLength);
                    }
                }
              }
              else
              {
                XDEBUG_ERROR_0(0u, "ERROR: xml+binary data in the eventstream is not in expected format! </scte35:Binary> is not found at the end." );
                status = X_ERROR;
              }
            }
            else
            {
              XDEBUG_ERROR_0(0u, "ERROR: xml+binary data in the eventstream is not in expected format!. <scte35:Binary> is not found in the beginning." );
              status = X_ERROR;
            }
        }
        else if(((daterange_info->classIdLength == (sizeof(STRING_CLASSID_VARIANT3) -1) )
#ifdef SAFEC_LIB_SUPPORT
            && (EOK == strncasecmp_s((const char*)daterange_info->classId, (sizeof(STRING_CLASSID_VARIANT3) -1), STRING_CLASSID_VARIANT3, (sizeof(STRING_CLASSID_VARIANT3) -1), &indicator) && indicator == 0))
#else
            && (0 == strncasecmp((const char*)daterange_info->classId, STRING_CLASSID_VARIANT3, sizeof(STRING_CLASSID_VARIANT3) -1)))
#endif
            && ((daterange_info->classIdValueLength == (sizeof(CLASS_ID_VAL_ADBREAK) -1) )
#ifdef SAFEC_LIB_SUPPORT
            && (EOK == strncasecmp_s((const char*)daterange_info->classIdValue, (sizeof(CLASS_ID_VAL_ADBREAK) -1), CLASS_ID_VAL_ADBREAK, (sizeof(CLASS_ID_VAL_ADBREAK) -1), &indicator) && indicator == 0)))
#else
            && (0 == strncasecmp((const char*)daterange_info->classIdValue, CLASS_ID_VAL_ADBREAK, sizeof(CLASS_ID_VAL_ADBREAK) -1))))
#endif
        {
            if(daterange_info->dateRangeParams[0].attrValueLength > 0)
            {
                status = CopyAdbreakV2XmlAttrValueToAdEventMessage(daterange_info->dateRangeParams[0].attrValue,
                                                                    daterange_info->dateRangeParams[0].attrValueLength,
                                                                    &(ad_event->message),
                                                                    &(ad_event->messageLength));
            }
            else
            {
                XDEBUG_ERROR_0(0u, "ERROR: adbreak.v2 xmlData in eventstream is not in expected format!" );
                status = X_ERROR;
            }
          }
        }
        else
        {
          XDEBUG_ERROR_0(0u, "ERROR: This event type is not handled!!!" );
        }
      }
      else
      {
        XDEBUG_ERROR_0(0u, "ParseAdEventMessage(): ERROR! daterange_info->dateRangeParams[0].attrId and/or daterange_info->dateRangeParams[0].attrValue is NULL." );
      }
    }
    else
    {
      XDEBUG_ERROR_0(0u, "ERROR: dateRangeParams count is less than One. Nothing to process." );
    }
  }
  else
  {
    XDEBUG_ERROR_0(0u, "ParseAdEventMessage(): ERROR! Input to function is NULL." );
  }

  return status;
}

PRVFUNC bool nonDelimitedStrEqual(const char* lhs, uint32_t lhs_size, const char* rhs, uint32_t rhs_size)
{
    if ((lhs == NULL) || (rhs == NULL)) {
        return false; // null pointers considered non-equal
    }
    if (lhs_size != rhs_size) {
        return false; // Precheck size for exact match only
    }
    if (lhs_size == 0) {
        return false; // Empty strings considered non-equal
    }
    return (0 == strncasecmp(lhs, rhs, lhs_size));
}

PRVFUNC bool nonDelimitedStrEqualWithCase(const char* lhs, uint32_t lhs_size, const char* rhs, uint32_t rhs_size)
{
    if ((lhs == NULL) || (rhs == NULL)) {
        return false; // null pointers considered non-equal
    }
    if (lhs_size != rhs_size) {
        return false; // Precheck size for exact match only
    }
    if (lhs_size == 0) {
        return false; // Empty strings considered non-equal
    }
    return (0 == strncmp(lhs, rhs, lhs_size));
}

PRVFUNC void PopulateAdEventList(PLAYER_EVENTSTREAM *ad_eventstream, HTTP_NONTS_PLYR_ASSET_DETAILS *asset_details, PLAYER_EVENTSTREAM_EVENT_TYPE event_type)
{
  uint32_t i= 0;// To traverse in input AdEventStreams(ad_eventstream) received from core.
  uint32_t xpvrAdEventListIndex = 0;// To traverse in HTTP_NONTS_PLYR_ASSET_DETAILS that stored in XPVR. We can use this to traverse in break_events or reporting_events struct.
  uint32_t numEvents = 0;
  uint32_t newEvents = 0;
  uint32_t totalEventsInList = 0;
  uint32_t currentEventCount = 0;
  PLAYER_AD_EVENT_LIST *adEventListPtr = NULL;
  XSTATUS status = X_ERROR;
  struct t_nonDelimitedClassId { char value[40]; uint32_t len; } classId[2] = {
      { CLASS_ID_VAL_ADBREAK,  sizeof(CLASS_ID_VAL_ADBREAK)  -1 },
      { CLASS_ID_VAL_TRACKING, sizeof(CLASS_ID_VAL_TRACKING) -1 }
  };
  struct t_nonDelimitedClassId *eventClassId = &classId[0];

  XDEBUG_DEFINE_FUNC("PopulateAdEventList");

  if(event_type == PLAYER_ADBREAK_EVENT)
  {
    asset_details->isAssetInfoNotified = XFALSE;
  }

  if( (NULL != ad_eventstream) && (NULL != asset_details) )
  {
    if( (NULL != ad_eventstream->dateRangeInfo) &&(ad_eventstream->dateRangeCount > 0) )
    {
        switch (event_type) {
          case PLAYER_ADBREAK_EVENT:
              eventClassId = &classId[0];
              adEventListPtr = &(asset_details->adbreaksList);
              break;
          case PLAYER_AD_TRACKING_EVENT:
              eventClassId = &classId[1];
              adEventListPtr = &(asset_details->adtrackingList);
              break;
          default:
              XDEBUG_ERROR_1(0u, "Bad event_type param (event_type=%d)", event_type);
              return;
        }

        /* Loop Through dateRange structure and tags the ones to be added (isQualified) */
        for(i = 0; i < ad_eventstream->dateRangeCount; i++)
        {
            PLAYER_DATE_RANGE_INFO *dateRangeInfo = &(ad_eventstream->dateRangeInfo[i]);
            if (nonDelimitedStrEqual((const char*)dateRangeInfo->classIdValue, dateRangeInfo->classIdValueLength, eventClassId->value, eventClassId->len)
                && (NULL != ad_eventstream->dateRangeInfo[i].id))
            {
              if(adEventListPtr->adEventCount == 0)
              {
                 numEvents++;
                 dateRangeInfo->isQualified = true;
              }
              else
              {
                for(xpvrAdEventListIndex = 0; xpvrAdEventListIndex < adEventListPtr->adEventCount; xpvrAdEventListIndex++)
                {
                    PLAYER_AD_EVENT_INFO *adEvent = &(adEventListPtr->adEvent[xpvrAdEventListIndex]);
                    /* Event ids are unique for VOD but Dai linear keep reloading manifest and ids may not be unique
                     * so also check for event start time, if same ids are seen on diff start time means they are diff events so store them
                     */
                    if (nonDelimitedStrEqualWithCase((const char*)adEvent->id,       adEvent->idLength,
                                                     (const char*)dateRangeInfo->id, dateRangeInfo->idLength)
                        && (adEvent->startPosition >= dateRangeInfo->startOffset))
                    {
                        XDEBUG_ERROR_2(0u, " Event with id = %s and start time <= %llu is already available in the list. So not adding again",
                                       dateRangeInfo->id, adEvent->startPosition);
                        break;
                    }
                } /* end of for xpvrAdEventListIndex */

                if (xpvrAdEventListIndex >= adEventListPtr->adEventCount) /* Scanned completely, likely new. */
                {
                    newEvents++;
                    dateRangeInfo->isQualified = true;
                }
              } /* end of else (i.e. adEventCount != 0) */
            } /* if classid 'matches' */
        } /* end of for loop that tags. */

        /* Fresh list OR additions:
         * If numEvents > 0 ==> We need to create new list. if newEvents > 0, we need to append new events to the existing list. */
        if(numEvents > 0)
        {
          totalEventsInList = numEvents;
        }
        else
        {
          currentEventCount = adEventListPtr->adEventCount;
          totalEventsInList = adEventListPtr->adEventCount + newEvents;
        }

        XDEBUG_LOW_REPORT_4(0u,"numEvents = %d, newEvents = %d, currentEventCount = %d, totalEventsInList = %d\n", numEvents, newEvents, currentEventCount, totalEventsInList);

        if( (totalEventsInList == 0) || (totalEventsInList == currentEventCount) )
        {
          /* if totalEventsInList == 0 OR currentEventCount == totalEventsInList, nothing new to add. Simply return for here. */
          XDEBUG_LOW_REPORT_0(0u,"totalEventsInList == 0 OR totalEventsInList == currentEventCount. Nothing new to add. Returning");

          /*Adlist status already notified to application. Because nonts session has already adbreakevents list*/
          if(event_type == PLAYER_ADBREAK_EVENT)
          {
            asset_details->isAssetInfoNotified = XTRUE;
          }

          return;
        }

        {
            PLAYER_AD_EVENT_INFO *extendedList = APIRealloc(adEventListPtr->adEvent, totalEventsInList * sizeof(PLAYER_AD_EVENT_INFO));
            if (extendedList) {
                adEventListPtr->adEvent = extendedList;
                adEventListPtr->adEventCount = totalEventsInList;
            } /* Update adEvent only if realloc is OK */
        }

        if( NULL != adEventListPtr->adEvent)
        {
          xpvrAdEventListIndex = currentEventCount;

          /* make sure that we are initializing only the memory area for new events and the memory area for existing events are untouched. */
          memset(&(adEventListPtr->adEvent[currentEventCount]), 0, (totalEventsInList - currentEventCount) * sizeof(PLAYER_AD_EVENT_INFO));

          for(i = 0; i < ad_eventstream->dateRangeCount; i++)
          {
            if (ad_eventstream->dateRangeInfo[i].isQualified
                && nonDelimitedStrEqual((const char*) ad_eventstream->dateRangeInfo[i].classIdValue, ad_eventstream->dateRangeInfo[i].classIdValueLength,
                                        (const char*) eventClassId->value, eventClassId->len))
            {
                adEventListPtr->adEvent[xpvrAdEventListIndex].eventType = event_type;

                /* Store event Id */
                /* isQualified == true means valid id is there. No need for NULL check again. */
                adEventListPtr->adEvent[xpvrAdEventListIndex].id = (unsigned char *) APIMalloc(sizeof(char) * (ad_eventstream->dateRangeInfo[i].idLength + 1));
                if(NULL != adEventListPtr->adEvent[xpvrAdEventListIndex].id)
                {
                  memset(adEventListPtr->adEvent[xpvrAdEventListIndex].id, 0, (sizeof(char) * ad_eventstream->dateRangeInfo[i].idLength + 1) );
                  memcpy(adEventListPtr->adEvent[xpvrAdEventListIndex].id, ad_eventstream->dateRangeInfo[i].id, (sizeof(char) * ad_eventstream->dateRangeInfo[i].idLength) );
                  adEventListPtr->adEvent[xpvrAdEventListIndex].id[ad_eventstream->dateRangeInfo[i].idLength] = '\0';

                  adEventListPtr->adEvent[xpvrAdEventListIndex].idLength = ad_eventstream->dateRangeInfo[i].idLength;
                }

                /* Store startPosition and endPosition of the event */
                adEventListPtr->adEvent[xpvrAdEventListIndex].startPosition = (uint64_t) (ad_eventstream->dateRangeInfo[i].startOffset);
                adEventListPtr->adEvent[xpvrAdEventListIndex].endPosition = (uint64_t) (ad_eventstream->dateRangeInfo[i].endOffset);
                adEventListPtr->adEvent[xpvrAdEventListIndex].hasAdStarted = XFALSE;
                adEventListPtr->adEvent[xpvrAdEventListIndex].hasReported = XFALSE;

#if 0
/* TODO: Need this if we are processing the events from segments. */
                  /* ad_eventstream->segmentStartTime will be set to 0 when eventstream is passed from assetInfo callback
                  and it will be set to the proper segment start time when eventstream is passes from start_of_chunk.
                  So adding ad_eventstream->segmentStartTime will no cause any problem. */
                  adEventListPtr->adEvent[xpvrAdEventListIndex].startPosition = (uint64_t) (ad_eventstream->segmentStartTime + ad_eventstream->dateRangeInfo[i].startOffset);
                  adEventListPtr->adEvent[xpvrAdEventListIndex].endPosition = (uint64_t) (ad_eventstream->segmentStartTime + ad_eventstream->dateRangeInfo[i].endOffset);
#endif
                /* Store event message */
                status = ParseAdEventMessage(&(ad_eventstream->dateRangeInfo[i]), &(adEventListPtr->adEvent[xpvrAdEventListIndex]) );
                if(status != X_OK)
                {
                  XDEBUG_ERROR_2(0u, "ParseAdEventMessage(failed. i = %d, xpvrAdEventListIndex = %d", i, xpvrAdEventListIndex );
                  FreeAdEventList(adEventListPtr);
                  return;
                }

                xpvrAdEventListIndex++;
            }
            else
            {
              XDEBUG_LOW_REPORT_2(0u, "Mostly its not same type of event so not adding to player adevent list. i = %d, xpvrAdEventListIndex = %d", i, xpvrAdEventListIndex );
              continue;
            }
          }//end of for

          if(event_type == PLAYER_AD_TRACKING_EVENT && adEventListPtr->adEventCount > 0)
          {
              FillAdReportingDiagInfo(asset_details,adEventListPtr);
          }

            /* content_start_position(By adding all available pre-roll Ads duration content_start_position
            will be calculated) updated here. It needs to be updated only for AD_BREAK_EVENT list.*/
            if(event_type == PLAYER_ADBREAK_EVENT && adEventListPtr->adEventCount > 0)
            {
                uint64_t last_ad_position = 0;
                uint64_t content_start_position = 0;
                bool content_start_position_set = false;
                PLAYER_AD_EVENT_INFO *adEvent = NULL;

                for(i = 0; i < adEventListPtr->adEventCount; i++)
                {
                    adEvent = &adEventListPtr->adEvent[i];
                    if(!content_start_position_set)
                    {
                        if((i == 0 ) && (adEvent->startPosition != 0))
                        {
                            /* No pre-roll ADS */
                            content_start_position = 0;
                            content_start_position_set = true;
                        }
                        else if (adEvent->startPosition == 0)
                        {
                            content_start_position = adEvent->endPosition;
                            /* only one AD - pre -roll ad */
                            if(adEventListPtr->adEventCount == 1)
                            {
                                content_start_position_set = true;
                            }
                        }
                        /* Difference between current and previous ads should be 0ms. Then previous ad endposition will be assigned as content_start_position */
                        else if ((adEvent->startPosition - last_ad_position) == 0)
                        {
                            content_start_position = last_ad_position;
                        }
                        else
                        {
                            XDEBUG_WARNING_1(0u, "Previous and current AD is not continiuous. Time difference between AD is %lu ms",(adEvent->startPosition - last_ad_position) );
                            break;
                        }
                    }
                    else
                    {
                        break;
                    }
                    last_ad_position = adEvent->endPosition;
                }

                /* This is to update when only multiple pre-roll cases */
                if(!content_start_position_set && adEventListPtr->adEventCount > 1)
                {
                    content_start_position = last_ad_position ;
                }
                //updating content start postion here.
                adEventListPtr->contentInfo.startPosition = content_start_position;
                XDEBUG_LOW_REPORT_2(0u,"content_start_position=%llu content_start_position_set:%u",content_start_position,content_start_position_set);
            }
        }
        else
        {
          XDEBUG_ERROR_0(0u, "Couldn't allocate memory for asset_details->adbreaksList.adEvent and/or asset_details->adtrackingList.adEvent" );
          FreeAdEventList(adEventListPtr);
        }
    } /* if daterange items valid and have 1 or more items. */
    else
    {
      XDEBUG_ERROR_1(0u, " ad_eventstream->dateRangeInfo is NULL or ad_eventstream->dateRangeCount is <=0. ad_eventstream->dateRangeCount = %d", ad_eventstream->dateRangeCount);
    }

  } /* if params not null. */
  else
  {
    XDEBUG_ERROR_0(0u, " Input to function(ad_eventstream OR asset_details) is NULL" );
  }
}

PRVFUNC void UpdateAdReportingHttpRequestInfo(XPVR_AD_REPORTING_DATA *ad_reporting_diag, int http_handle, SYSTEM_STATUS sys_status)
{
    if(NULL == ad_reporting_diag)
    {
        return;
    }

    HTTPNonTsPlayLock();
    ad_reporting_diag->http_handle_id = http_handle;
    if(sys_status == HTTP_API_E_OK)
    {
        strcpy_s(ad_reporting_diag->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,"ok");
    }
    else
    {
        strcpy_s(ad_reporting_diag->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,"failed");
    }
    HTTPNonTsPlayUnlock();
}

PRVFUNC void UpdateAdReportingHttpResponseInfo(uint32_t position, int session_handle, uint32_t http_status_code, int event_index)
{
    int ad_reporting_index = 0;
    XPVR_AD_REPORTING_DIAGNOSTICS_LIST *ad_report_diag_list = NULL;
    XPVR_AD_REPORTING_DATA *ad_report_iterator = NULL;
    bool updated = false;
    HTTPNonTsPlayLock();

    ad_report_diag_list = &ad_reporting_info_list;
    ad_report_iterator = ad_report_diag_list->ad_reporting_diag;

    for (ad_reporting_index = 0;ad_reporting_index < ad_report_diag_list->ad_report_event_count;ad_reporting_index++)
    {
        /*
         * The event_index *might* be arriving for some old callback and could not be corresponding to any entry.
         * The saving grace is that for VOD it wont list wont change and for live the start times are absolute and wont
         * match for sun-set event streams in case a callback arrives for one of those. This 'loseness' makes accessing
         * the ad_reporting_info_list->ad_reporting_diag[] directly a bit risky and its safer to do a scan like this.
         */
        if (ad_report_iterator->http_handle_id == session_handle
            && ad_report_iterator->ad_event_report_position == position
            && (event_index == ad_reporting_index))
        {
            ad_report_iterator->http_response_status = (int) http_status_code;
            updated = true;
            break;
        }
        ad_report_iterator = ad_report_iterator + 1;
    }
    XDEBUG_LOW_REPORT_4(0u, "AdDiag updated for handle=%p, position=%d, status code=%d, updated=%s", session_handle, position, http_status_code, updated ? "true" : "false");

    HTTPNonTsPlayUnlock();
}

/* TODO: Have proper forward declaration */
STATUS XPVR_API_ReadReportingDiagnostics(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *xpvr_ad_reporting_diag, XCONNECTION *xconn)
{
    STATUS status = OK;
    int ad_reporting_index = 0;
    XPVR_AD_REPORTING_DATA *ad_report_iterator_dest = NULL;
    XPVR_AD_REPORTING_DATA *ad_report_iterator_src = ad_reporting_info_list.ad_reporting_diag;

    HTTPNonTsPlayLock();

    if(xpvr_ad_reporting_diag->ad_reporting_diag == NULL)
    {
        //Requested for ad count alone
        xpvr_ad_reporting_diag->ad_report_event_count = ad_reporting_info_list.ad_report_event_count;
        HTTPNonTsPlayUnlock();
        return status;
    }

    ad_report_iterator_dest = xpvr_ad_reporting_diag->ad_reporting_diag;

    for(ad_reporting_index = 0;ad_reporting_index < xpvr_ad_reporting_diag->ad_report_event_count;ad_reporting_index++)
    {
        ad_report_iterator_dest->ad_start_position = ad_report_iterator_src->ad_start_position;
        strcpy_s(ad_report_iterator_dest->event_type,AD_REPORTING_EVENT_STRING_LENGTH,ad_report_iterator_src->event_type);
        strcpy_s(ad_report_iterator_dest->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,ad_report_iterator_src->http_request_status);
        ad_report_iterator_dest->http_response_status = ad_report_iterator_src->http_response_status;
        ad_report_iterator_dest->ad_event_report_position = ad_report_iterator_src->ad_event_report_position;
        ad_report_iterator_dest  = ad_report_iterator_dest + 1;
        ad_report_iterator_src = ad_report_iterator_src + 1;
    }

    HTTPNonTsPlayUnlock();

    return status;
}

PRVFUNC void RemoveAdReportingDiagInfo(uint32_t Total_AdEventCount,uint32_t removal_count)
{
    XPVR_AD_REPORTING_DIAGNOSTICS_LIST *ad_report_diag_list = &ad_reporting_info_list;
    XPVR_AD_REPORTING_DATA *ad_report_iterator = NULL;
    XPVR_AD_REPORTING_DATA *ad_report_diag_info = NULL;
    //To store previous ad_report_diag_list information, when all moved to new primary(ad_reporting_info_list)
    // struct. All previous diag_list memory will be freed.
    XPVR_AD_REPORTING_DATA *temp_ad_report_info = NULL;
    XPVR_AD_REPORTING_DATA *temp_ad_report_iterator = NULL;
    int temp_ads_reporting_event_count = 0;
    int temp_ad_report_index = 0;
    int new_ad_report_count = Total_AdEventCount - removal_count;

    ad_report_diag_info = APIMalloc(new_ad_report_count * sizeof(XPVR_AD_REPORTING_DATA));

    if(NULL == ad_report_diag_list->ad_reporting_diag)
    {
        return;
    }
    else //Store previous ad_list_info, if its present
    {
        temp_ad_report_info = ad_report_diag_list->ad_reporting_diag;
        temp_ads_reporting_event_count = ad_report_diag_list->ad_report_event_count;
    }

    if(NULL != ad_report_diag_info)
    {
        //New memory Allocation moved to original global diag struct.
        memset_s(ad_report_diag_info,new_ad_report_count * sizeof(XPVR_AD_REPORTING_DATA), 0, new_ad_report_count * sizeof(XPVR_AD_REPORTING_DATA));
        ad_report_diag_list->ad_report_event_count = new_ad_report_count;
        ad_report_diag_list->ad_reporting_diag = ad_report_diag_info;
    }

    ad_report_iterator = ad_report_diag_list->ad_reporting_diag;
    temp_ad_report_iterator = temp_ad_report_info + removal_count;

    for(temp_ad_report_index = 0 ; temp_ad_report_index < new_ad_report_count ; temp_ad_report_index++)
    {
        ad_report_iterator->ad_start_position = temp_ad_report_iterator->ad_start_position;
        ad_report_iterator->ad_event_report_position = temp_ad_report_iterator->ad_event_report_position;
        ad_report_iterator->http_handle_id = temp_ad_report_iterator->http_handle_id;
        ad_report_iterator->http_response_status = temp_ad_report_iterator->http_response_status;
        strcpy_s(ad_report_iterator->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,temp_ad_report_iterator->http_request_status);
        strcpy_s(ad_report_iterator->event_type,AD_REPORTING_EVENT_STRING_LENGTH,temp_ad_report_iterator->event_type);
        ad_report_iterator = ad_report_iterator + 1;
        temp_ad_report_iterator = temp_ad_report_iterator + 1;
    }

    //Free the previous ad_report_diag_list struct
    if(NULL != temp_ad_report_info)
    {
        APIFree(temp_ad_report_info);
    }
}

PRVFUNC void FillAdReportingDiagInfo(HTTP_NONTS_PLYR_ASSET_DETAILS *asset_details,PLAYER_AD_EVENT_LIST *ad_event_list)
{
    XPVR_AD_REPORTING_DIAGNOSTICS_LIST *ad_report_diag_list = &ad_reporting_info_list;
    PLAYER_AD_EVENT_LIST *ad_breaks_list = &asset_details->adbreaksList;       /*!< List of adbreak events in this asset */
    PLAYER_AD_EVENT_INFO *ad_break_iterator = NULL;
    XPVR_AD_REPORTING_DATA *ad_report_iterator = NULL;
    XPVR_AD_REPORTING_DATA *ad_report_diag_info = NULL;
    int ad_reporting_index = 0;
    PLAYER_AD_EVENT_INFO *ad_event_info = NULL;
    char search_string[AD_REPORTING_EVENT_STRING_LENGTH];
    int search_str_length = 0, search_index = 0;
    char *temp_string = NULL, *temp_string2 = NULL;
    //To store previous ad_report_diag_list information, when all moved to new primary(ad_reporting_info_list)
    // struct. All previous diag_list memory will be freed.
    XPVR_AD_REPORTING_DATA *temp_ad_report_info = NULL;
    XPVR_AD_REPORTING_DATA *temp_ad_report_iterator = NULL;
    int temp_ads_reporting_event_count = 0;

    HTTPNonTsPlayLock();

    ad_report_diag_info = APIMalloc(ad_event_list->adEventCount * sizeof(XPVR_AD_REPORTING_DATA));

    //Store previous ad_list_info, if its present
    if(NULL != ad_report_diag_list->ad_reporting_diag)
    {
        temp_ad_report_info = ad_report_diag_list->ad_reporting_diag;
        temp_ads_reporting_event_count = ad_report_diag_list->ad_report_event_count;
    }

    if(NULL != ad_report_diag_info)
    {
        //New memory Allocation moved to original global diag struct.
        memset_s(ad_report_diag_info,ad_event_list->adEventCount * sizeof(XPVR_AD_REPORTING_DATA), 0, ad_event_list->adEventCount * sizeof(XPVR_AD_REPORTING_DATA));
        ad_report_diag_list->ad_report_event_count = ad_event_list->adEventCount;
        ad_report_diag_list->ad_reporting_diag = ad_report_diag_info;

        ad_event_info = &ad_event_list->adEvent[0];
        //Update event_type Search string, length and search indexes. We will search event_type string in the very first 
        //ad_event_list.
        strstr_s((uint8_t *)ad_event_info->message,ad_event_info->messageLength,AD_REPORT_TRACKING_SEARCH_STRING,AD_REPORT_TRACKING_SEARCH_STRING_LENGTH,(char**)&temp_string);
        memset_s(search_string, AD_REPORTING_EVENT_STRING_LENGTH, '\0',AD_REPORTING_EVENT_STRING_LENGTH);
        if(NULL != temp_string)
        {
            strcpy_s(search_string,AD_REPORTING_EVENT_STRING_LENGTH,AD_REPORT_TRACKING_SEARCH_STRING);
            search_str_length = search_index = AD_REPORT_TRACKING_SEARCH_STRING_LENGTH;
        }
        else //always assign this("event=") as default search_string.
        {
            strcpy_s(search_string,AD_REPORTING_EVENT_STRING_LENGTH,AD_REPORT_EVENT_SEARCH_STRING);
            search_str_length = search_index = AD_REPORT_EVENT_SEARCH_STRING_LENGTH;
        }
    }
    else
    {
        ad_report_diag_list->ad_report_event_count = 0;
        ad_report_diag_list->ad_reporting_diag = NULL;
        HTTPNonTsPlayUnlock();
        return;
    }

    ad_report_iterator = ad_report_diag_list->ad_reporting_diag;

    for(ad_reporting_index = 0;ad_reporting_index < ad_event_list->adEventCount;ad_reporting_index++)
    {
        int temp_ad_report_index = 0;
        bool is_found = false;
        int index_to_start = 0; /* from where next search has to start in temp_ad_report_info */
        int32_t ret_strcmp = 0; /* Safec strcmp_s return value */
        int event_index = 0, ad_break_index = 0;
        ad_event_info = &ad_event_list->adEvent[ad_reporting_index];
        ad_break_iterator = ad_breaks_list->adEvent;
        for(ad_break_index = 0;ad_break_index < ad_breaks_list->adEventCount;ad_break_index++)
        {
            if(ad_break_iterator->startPosition <= ad_event_info->startPosition && ad_break_iterator->endPosition > ad_event_info->startPosition)
            {
                ad_report_iterator->ad_start_position = ad_break_iterator->startPosition;
                break;
            }
            ad_break_iterator = ad_break_iterator + 1;
        }

        strstr_s((uint8_t *)ad_event_info->message,ad_event_info->messageLength,search_string,search_str_length,(char**)&temp_string);

        for(temp_ad_report_index = index_to_start; temp_ad_report_index < temp_ads_reporting_event_count;temp_ad_report_index++)
        {
            temp_ad_report_iterator = temp_ad_report_info + temp_ad_report_index;
            if((ad_event_info->startPosition == temp_ad_report_iterator->ad_event_report_position) && (temp_string!=NULL))
            {
                char event_string[32]={'\0'}; // event=firstQuartile or tracking=50
                strcpy(event_string,search_string);
                strcpy(event_string,temp_ad_report_iterator->event_type);
                strstr_s((uint8_t *)ad_event_info->message,ad_event_info->messageLength,event_string,sizeof(event_string),(char**)&temp_string2);
                if(NULL != temp_string2)
                {
                    is_found = true;
                    break;
                }
            }
            else if(ad_event_info->startPosition == temp_ad_report_iterator->ad_event_report_position)
            {
                strcmp_s(AD_REPORT_IMPRESSION_STRING,AD_REPORT_IMPRESSION_STRING_LENGTH,temp_ad_report_iterator->event_type,ret_strcmp);
                if(!ret_strcmp)
                {
                    is_found = true;
                    break;
                }
                strcmp_s("invalid",strlen("invalid")+1,temp_ad_report_iterator->event_type,ret_strcmp);
                if(!ret_strcmp)
                {
                    is_found = true;
                    break;
                }
            }
        }

        if(is_found == true)
        {
            index_to_start = temp_ad_report_index + 1;
            ad_report_iterator->http_handle_id = temp_ad_report_iterator->http_handle_id;
            ad_report_iterator->http_response_status = temp_ad_report_iterator->http_response_status;
            strcpy_s(ad_report_iterator->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,temp_ad_report_iterator->http_request_status);
            ad_report_iterator->ad_event_report_position = temp_ad_report_iterator->ad_event_report_position;
            if(NULL != temp_string)
            {
                strcpy_s(ad_report_iterator->event_type,AD_REPORTING_EVENT_STRING_LENGTH,temp_ad_report_iterator->event_type);
            }
        }
        else
        {
        ad_report_iterator->http_handle_id = -1;
        ad_report_iterator->http_response_status = -1;
        strcpy_s(ad_report_iterator->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,"invalid");
        ad_report_iterator->ad_event_report_position = ad_event_info->startPosition;
            if(NULL != temp_string)
            {
                while((temp_string[search_index] != AD_REPORT_SEARCH_SEPARATOR) && (temp_string[search_index] != '\0'))
                {
                    ad_report_iterator->event_type[event_index] = temp_string[search_index];
                    search_index++;
                    event_index++;
                }
                ad_report_iterator->event_type[event_index] = '\0';
                search_index = search_str_length;
            }
        }
        //if event not identified, assign invalid string on DIAG eventType field.
        if(NULL == temp_string)
        {
            strstr_s((uint8_t *)ad_event_info->message,ad_event_info->messageLength,AD_REPORT_IMPRESSION_STRING,AD_REPORT_IMPRESSION_STRING_LENGTH,(char**)&temp_string);
            if(NULL != temp_string)
            {
                strcpy_s(ad_report_iterator->event_type,AD_REPORTING_EVENT_STRING_LENGTH,AD_REPORT_IMPRESSION_STRING);
            }
            else{
                strcpy_s(ad_report_iterator->event_type,AD_REPORTING_EVENT_STRING_LENGTH,"invalid");
            }
        }
        ad_report_iterator = ad_report_iterator + 1;
    }

    //Free the previous ad_report_diag_list struct
    if(NULL != temp_ad_report_info)
    {
        APIFree(temp_ad_report_info);
    }

    HTTPNonTsPlayUnlock();

}

PRVFUNC void ParseEventStream(PLAYER_EVENTSTREAM *ad_eventstream, HTTP_NONTS_PLYR_ASSET_DETAILS *asset_details)
{
  uint32_t i = 0;
  uint32_t numTrackingEvents = 0;
  uint32_t numAdbreakEvents = 0;

  XDEBUG_DEFINE_FUNC("ParseEventStream")

  if( (NULL != ad_eventstream) && (NULL != asset_details) )
  {
    if( (NULL != ad_eventstream->dateRangeInfo) &&(ad_eventstream->dateRangeCount > 0) )
    {
      for(i = 0; i < ad_eventstream->dateRangeCount; i++)
      {
        if( (ad_eventstream->dateRangeInfo[i].classIdValueLength > 0) && (NULL != ad_eventstream->dateRangeInfo[i].classIdValue) )
        {
          if( (ad_eventstream->dateRangeInfo[i].classIdValueLength == (sizeof(CLASS_ID_VAL_ADBREAK) - 1)) && (strncasecmp((const char*) ad_eventstream->dateRangeInfo[i].classIdValue, (const char*) CLASS_ID_VAL_ADBREAK, ad_eventstream->dateRangeInfo[i].classIdValueLength) ) == 0)
          {
            numAdbreakEvents++;
          }
          else if( (ad_eventstream->dateRangeInfo[i].classIdValueLength == (sizeof(CLASS_ID_VAL_TRACKING) - 1)) && (strncasecmp((const char*) ad_eventstream->dateRangeInfo[i].classIdValue, (const char*) CLASS_ID_VAL_TRACKING, ad_eventstream->dateRangeInfo[i].classIdValueLength) ) == 0)
          {
            numTrackingEvents++;
          }
          else
          {
            XDEBUG_ERROR_0(0u, "Unknown Event! Not com.synamedia.dai.adbreak.v2 OR com.synamedia.dai.tracking." );
          }
        }
        else
        {
          XDEBUG_ERROR_1(0u, "ERROR: classIdValueLength <= 0 OR classIdValue is NULL. i = %u", i );
        }
      }

      if(numAdbreakEvents > 0)
      {
        /* Parse ad eventstream and fill player adbreak list*/
        PopulateAdEventList(ad_eventstream, asset_details, PLAYER_ADBREAK_EVENT);
      }

      if(numTrackingEvents > 0)
      {
        /* Parse ad eventstream and fill player tracking event list*/
        PopulateAdEventList(ad_eventstream, asset_details, PLAYER_AD_TRACKING_EVENT);
      }
    }
    else
    {
      XDEBUG_ERROR_1(0u, "ParseEventStream(): eventstream->dateRangeInfo is NULL or eventstream->dateRangeCount is <=0. eventstream->dateRangeCount = %d", ad_eventstream->dateRangeCount);
    }
  }
  else
  {
    XDEBUG_ERROR_0(0u, "ParseEventStream(): Input to function (ad_eventstream OR asset_details) is NULL" );
  }
}

PRVFUNC XBOOL StoreAssetDetails(PL_PLAYER_ASSET_DETAILS *pl_asset_details)
{
  unsigned int index = 0;
  XBOOL should_notify = XFALSE;

  XDEBUG_DEFINE_FUNC("StoreAssetDetails")

  if( (NULL != pl_asset_details) )
  {
    if (IsValidNotification(pl_asset_details->player_handle, &index) == X_OK)
    {
        player_data[index].http_nts_asset_details.assetType = pl_asset_details->assetDetails.assetType;
        player_data[index].http_nts_asset_details.assetDurationMs = pl_asset_details->assetDetails.assetDurationMs;
        player_data[index].http_nts_asset_details.trickModeAvailable = pl_asset_details->assetDetails.trickModeAvailable;

        /* Parse ad eventstream and fill player adbreak event list*/
        ParseEventStream(&(pl_asset_details->assetDetails.eventStream), &(player_data[index].http_nts_asset_details));

        /* First time or Ad list change */
        if(player_data[index].http_nts_asset_details.isAssetInfoNotified == XFALSE)
        {
            should_notify = XTRUE;
            f_pl_plyr_abr_asset_info.is_ad_list_changed = TRUE;
            player_data[index].http_nts_asset_details.isAssetInfoNotified = XTRUE;

            XDEBUG_LOW_REPORT_1(0u, "StoreAssetDetails(): adListChange=%x",f_pl_plyr_abr_asset_info.is_ad_list_changed);
        }
        else
        {
            f_pl_plyr_abr_asset_info.is_ad_list_changed = FALSE;
        }

        /* iFrame info change */
        if( (f_pl_plyr_abr_asset_info.total_iframe_duration != pl_asset_details->assetDetails.plyrIframeInfo.totalIframeDuration) || (f_pl_plyr_abr_asset_info.available_iframe_count != pl_asset_details->assetDetails.plyrIframeInfo.availableIframeCount) )
        {
            should_notify = XTRUE;
            f_pl_plyr_abr_asset_info.total_iframe_duration = pl_asset_details->assetDetails.plyrIframeInfo.totalIframeDuration;
            f_pl_plyr_abr_asset_info.available_iframe_count = pl_asset_details->assetDetails.plyrIframeInfo.availableIframeCount;
            XDEBUG_LOW_REPORT_2(0u, "StoreAssetDetails(): total_iframe_duration=%llu, available_iframe_count = %u", f_pl_plyr_abr_asset_info.total_iframe_duration, f_pl_plyr_abr_asset_info.available_iframe_count);

            /* Copy Iframe info from player structure to nonts structure which is accessible from GetADList. */
            player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitListCount = pl_asset_details->assetDetails.plyrIframeInfo.iframeInitListCount;

            if(NULL != player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList)
            {
                APIFree(player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList);
            }
            player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList = pl_asset_details->assetDetails.plyrIframeInfo.iframeInitList;
        }

        XDEBUG_LOW_REPORT_1(0u, "StoreAssetDetails(): should_notify=%u",should_notify);
    }
    else
    {
        XDEBUG_ERROR_0(0u, "StoreAssetDetails(): Invalid asset details Notification. Ingoring" );
    }
  }
  else
  {
    XDEBUG_ERROR_0(0u, "StoreAssetDetails(): ERROR! Input to function is NULL." );
  }
  return should_notify;
}

PRVFUNC void StoreAdEventStreamInfo(PL_PLAYER_EVENTSTREAM *pl_ad_eventstream)
{
  XDEBUG_DEFINE_FUNC("StoreAdEventStreamInfo")

 if(NULL != pl_ad_eventstream)
  {
    unsigned int index = 0;
    if (IsValidNotification(pl_ad_eventstream->player_handle, &index) == X_OK)
    {
        XDEBUG_LOW_REPORT_0(0u,"StoreAdEventStreamInfo(): ad event stream within segment is received. This is not required to be stored as of now. Ignoring.");
#if 0
        /* We may have to enable below code for supporting ads in growing VOD. */
        /* Parse ad eventstream and fill player tracking event list*/
        PopulateAdEventList(&(pl_asset_details->assetDetails.eventStream), &(player_data[index].http_nts_asset_details), PLAYER_AD_TRACKING_EVENT);
#endif
    }
    else
    {
        XDEBUG_ERROR_0(0u, "StoreAdEventStreamInfo(): Invalid ad eventstream Notification. Ingoring" );
    }
  }
  else
  {
    XDEBUG_ERROR_0(0u, "StoreAdEventStreamInfo(): ERROR! Input to function is NULL." );
  }
}

PRVFUNC uint32_t ComputeAdResumeDuration(uint32_t resume_pos_in_ms,PLAYER_AD_EVENT_LIST *adbreaksList)
{
    uint32_t adCounter = 0,sum_Of_AdDuration = 0;
    uint32_t resume_pos_with_ads, respective_Period_Time;
    PLAYER_AD_EVENT_INFO *adEvent = NULL;
    bool pre_roll_ad_present = false;

    XDEBUG_DEFINE_FUNC("ComputeAdResumeDuration");
    resume_pos_with_ads = respective_Period_Time = resume_pos_in_ms;

    if(!adbreaksList)
    {
        XDEBUG_LOW_REPORT_0(0u,"Ad list empty");
        return resume_pos_with_ads;
    }

    adEvent = adbreaksList->adEvent;

    if(adEvent)
    {
        XDEBUG_LOW_REPORT_1(0u,"Ad Start pos=%u",adEvent->startPosition);
        /* Retreive the configuration for allowing the pre-roll AD to be played on Resume is enabled or not 
         * If there is a Pre-Roll AD present, the Resume position will be ignored and the 
         * Pre-roll Ad will be played by setting the position to 0
         */
        if(XTRUE == GetPlayPreRollADOnResumeStatus())
        {
            if(adEvent->startPosition == 0)
            {
                XDEBUG_LOW_REPORT_1(0u,"startPosition =%u !! break!!",adEvent->startPosition);
                pre_roll_ad_present = true;
                resume_pos_with_ads = 0;
            }
        }

        if(!pre_roll_ad_present)
        {
            while( (adCounter < adbreaksList->adEventCount) && (adEvent) )
            {
                /* Ads are assumed to be in ascending order of start time */
                if(adEvent->startPosition < respective_Period_Time)
                {
                    respective_Period_Time += (adEvent->endPosition) - (adEvent->startPosition);
                    sum_Of_AdDuration += (adEvent->endPosition) - (adEvent->startPosition);
                }
                else
                {
                    break;
                }
                adCounter++;
                adEvent++;
            }
            resume_pos_with_ads += sum_Of_AdDuration;
        }
    }

    XDEBUG_LOW_REPORT_3(0u,"ContentResumePos=%u ResumePosWithAds=%u SumOfAdDuration=%u",resume_pos_in_ms,resume_pos_with_ads,sum_Of_AdDuration);

    return resume_pos_with_ads;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
/* Handle completion status from http client piped in through event from AsyncCB. */
PRVFUNC void HttpHandleReportingStatusMsg(int playing_index, AD_REPORTING_MSG msg) {
    XDEBUG_DEFINE_FUNC("HttpHandleReportingStatusMsg");
    ULONG position = msg.v.status.http_cb_context ? msg.v.status.http_cb_context->position : 0;
    XBOOL retry = false;
    uint32_t event_count = 0;

    HTTPNonTsPlayLock();
    event_count = player_data[playing_index].http_nts_asset_details.adtrackingList.adEventCount;
    HTTPNonTsPlayUnlock();

    /* TODO: Update the position types */
    UpdateAdReportingHttpResponseInfo((uint32_t) position, (int) msg.v.status.http_session_handle,
                                      (uint32_t) msg.v.status.http_status, msg.v.status.ad_event_index);

    /* Deal with error */
    if (msg.v.status.http_status > 399) {
        switch (msg.v.status.http_status) {
         /* case 429:*/ /* Too many requests: Its not decent to retry when the server says stop. */
            case 500: /* Internal server error */
            case 502: /* CDN->Origin, Bad gateway */
            case 503: /* Service Unavailable */
            case 504: /* Gateway timeout */
                retry = true;
                break;
            default:
                break;
        }
    } else if (msg.v.status.http_api_status != HTTP_API_E_OK) {
        switch (msg.v.status.http_api_status) {
            case HTTP_API_E_OPERATION_TIMEOUTED:
                retry = true;
                break;
            default:
                break;
        }
    }

    HTTPNonTsPlayLock();
    if ((msg.v.status.ad_event_index >= 0)
        && (msg.v.status.ad_event_index < player_data[playing_index].http_nts_asset_details.adtrackingList.adEventCount))
    {
        player_data[playing_index].http_nts_asset_details
            .adtrackingList
            .adEvent[msg.v.status.ad_event_index].hasReported = (! retry);
        /* Diagnostic update */
        if (ad_reporting_info_list.ad_reporting_diag && retry) {
            strcpy_s(ad_reporting_info_list.ad_reporting_diag[msg.v.status.ad_event_index].http_request_status,
                     AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH, "retrying");
        }
    } else {
        XDEBUG_WARNING_3(0u, "ad_event_index (%d) out of range [0, %d) for playing_index %d.",
                         msg.v.status.ad_event_index,
                         player_data[playing_index].http_nts_asset_details.adtrackingList.adEventCount,
                         playing_index);
    }
    HTTPNonTsPlayUnlock();

    XDEBUG_LOW_REPORT_6(0u, "(http_handle=%p), "
                        "on playing index = %d, event index = %d, "
                        "HTTP status = %d, HTTPc API status = 0x%08x, retry = %s\n",
                        msg.v.status.http_session_handle,
                        playing_index, msg.v.status.ad_event_index,
                        msg.v.status.http_status, msg.v.status.http_api_status,
                        retry ? "true" : "false");

    if (msg.v.status.http_session_handle != NULL) {
        HTTP_API_SessionDestroy(msg.v.status.http_session_handle);
    }

    if (msg.v.status.http_cb_context) {
        APIFree(msg.v.status.http_cb_context);
    }
}

/**
 * @brief Decider of whether position matches a tracking event.
 * @param position Latest position value in #timescale units persecond.
 * @param prevPosition position from previous update (or initial value).
 * @param eventStart Time of ad event start.
 * @param eventEnd Time of ad event end.
 * @param adStart Time of ad start.
 * @param adEnd Time of ad end.
 * @param timescale Units per second of the position values and time values.
 * @param endOffset slack to be considered while checking for match (in timescale units).
 * @returns true of the position matches.
 */
PRVFUNC bool positionMatchesTrackingEvent(LONG position,   LONG prevPosition,
                                          LONG eventStart, LONG eventEnd,
                                          LONG adStart,    LONG adEnd,
                                          LONG timescale,  LONG endOffset)
{
    LONG eventSpan = labs(eventEnd - eventStart);

    if ((timescale >= 1000) && (eventSpan <= 1)) {
        /* Point event: The event's span is so small that the playposition sample might not fall inside it.
         * Often the point event acts as a marker for playback reaching it (not falling in it).
         * We use the position updates as the time span and the event as check point.
         *          prev pos       pos
         *            :_ _ _ . _ _ _:
         *            |      :      |
         *                   `--- Ad tracking event ('point' event, i.e. tiny span).
         */
        /* Previous position should be recent enough - Used 'signed' values for this to work with
         * pre-roll events (start = 0) */
        if (prevPosition >= (adStart-endOffset)) {
            /* Position past event start and past event end by max of eventOffset */
            if ((position >= eventStart) && (position <= (eventEnd + endOffset))) {
                XDEBUG_LOW_REPORT_8(0u, "match=true (P): pos: %d -> %d, ad [%d, %d], ev = [%d, %d], ts = %d, offs = %d",
                                    prevPosition, position, adStart, adEnd, eventStart, eventEnd, timescale, endOffset);
                return true;
            }
        }
    } else {
        /*
         * Span event. The check is simpler. If the position lands in the span (+ an offset at end), its event is
         * considered 'matching'.
         *           tracking       tracking
         *           start          end
         *            |- - - * - - - |  (Event is a 'span' event with largenough span).
         *                   :
         *                   `--- Position.
         */
        if ((position >= eventStart) && (position <= (eventEnd + endOffset))) {
            XDEBUG_LOW_REPORT_8(0u, "match=true (S): pos: %d -> %d, ad [%d, %d], ev = [%d, %d], ts = %d, offs = %d",
                                prevPosition, position, adStart, adEnd, eventStart, eventEnd, timescale, endOffset);
            return true;
        }
    }

    XDEBUG_LOW_REPORT_8(0u, "match=false   : pos: %d -> %d, ad [%d, %d], ev = [%d, %d], ts = %d, offs = %d",
                        prevPosition, position, adStart, adEnd, eventStart, eventEnd, timescale, endOffset);
    return false;
}
#endif


PUBFUNC XSTATUS HTTPNonTSPlay_ReceiveMsg(_in_ XMSG* msg)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_ReceiveMsg")

  XSTATUS stat = X_ERROR;
  GENERIC_EVENT_REF ev_ref = {0};
  int playing_index = 0;
  SHORT speed_num = 0;
  USHORT speed_den = 0;
  LONG speed = 0;
  ULONG position = 0;
  USHORT stream_status = 0;
  PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;
  PLAYER_PARAMETER play_param;
  PLAYER_ERROR_REASON reason=PLAYER_ERROR_REASON_UNKNOWN;
  PLAY_PARAMS params;
  PLAY_PARAMS *play_params = NULL;
  XSTATUS lock_stat = X_ERROR;
  LONG param1 = 0;
  LONG param2 = 0;

#ifdef FEATURE_MULTIDRM_SUPPORT
  PLAYER_PARAMETER *payload = NULL;
  int index = 0;
#endif

  HTTP_NON_TS_PLAYER_DATA* session_data = NULL;
  XULONG   player_handle;
    switch (msg->type) {

    case E_HTTP_NON_TS_MSG_TYPE_SESSION_CREATE_SUCCESS:

      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SESSION_CREATE_SUCCESS Notification Recieved");
      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          /* Initialize the global f_pl_plyr_abr_asset_info */
          memset(&f_pl_plyr_abr_asset_info, 0, sizeof(f_pl_plyr_abr_asset_info) );

          if (session_data->content_url_length > 0)
          {
              /* if the url is of a m3u8 file, then set the content_format to CONTENT_FORMAT_TYPE_HLS */
              if (strstr((const char*)&session_data->content_url,".m3u8") != NULL)
              {
                play_param.content_format.format = CONTENT_FORMAT_TYPE_HLS;
                APISetPlayerSessionParameter(session_data->player_handle,session_data->session_handle,PLAYER_PARAM_TYPE_CONTENT_FORMAT,&play_param);
              }
              /* if the url is of a TS file, then set the content_format to CONTENT_FORMAT_TYPE_MPEG2_TS */
              else if (strstr((const char*)&session_data->content_url,".ts") != NULL)
              {
                  play_param.content_format.format = CONTENT_FORMAT_TYPE_MPEG2_TS;
                  APISetPlayerSessionParameter(session_data->player_handle,session_data->session_handle,PLAYER_PARAM_TYPE_CONTENT_FORMAT,&play_param);
              }
              /* if the url is of a MPD file, then set the content_format to CONTENT_FORMAT_TYPE_MPEGDASH */
              else if (strstr((const char*)&session_data->content_url,".mpd") != NULL)
              {
                  if(XTRUE == GetVideoPipelineSecureStatus())
                  {
                      play_param.content_format.format = CONTENT_FORMAT_TYPE_MPEGDASH_SECURE;
                  }
                  else
                  {
                      play_param.content_format.format = CONTENT_FORMAT_TYPE_MPEGDASH;
                  }
                APISetPlayerSessionParameter(session_data->player_handle,session_data->session_handle,PLAYER_PARAM_TYPE_CONTENT_FORMAT,&play_param);
              }
          }

          params.thumbnail_seek_interval = (uint32_t)session_data->thumbnail_seek_interval;

          params.video_selection_cap.video_h_res = session_data->video_selection_cap.video_h_res;
          params.video_selection_cap.video_v_res = session_data->video_selection_cap.video_v_res;
          params.video_selection_cap.bitrate_cap = session_data->video_selection_cap.bitrate_cap;

          if (session_data->abr_vod_download_dir[0] != '\0')
          {
              memcpy(params.abr_vod_download_dir, session_data->abr_vod_download_dir, MAX_ASSET_DIR_PATH_SIZE);
              params.abr_vod_download_dir[MAX_ASSET_DIR_PATH_SIZE] = '\0';
          }
          else
          {
              memset(params.abr_vod_download_dir, '\0', sizeof(params.abr_vod_download_dir));
          }
          play_params = &params;
          stat = APIStartPlay(session_data->player_handle,
                              session_data->session_handle,
                              ev_ref,
                              session_data->content_url,
                              session_data->content_url_length,
                              session_data->start_pos,
                              END_POSITION,
                              session_data->speed_num,
                              session_data->speed_den,
                              play_params);

          XDEBUG_LOW_REPORT_1(0u,"APIStartPlay stat = %d\n", stat);
          if (stat != X_OK) {
            XDEBUG_ERROR_0(0u, "--- APIStartPlay failed ---" );
            FSM_Input(session_data->fsm, E_HTTP_NON_TS_PLAY_INP_ERROR);
          } else {
            PLAYER_Notify(session_data->player_handle,
            session_data->uplayer_id,
            PLAYER_EVENT_STATE_CHANGED,
            PLAYER_SESSION_STATE_STARTING,
            0);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_SESSION_DESTROY_SUCCESS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SESSION_DESTROY_SUCCESS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          stat = APIDestroyPlayer(session_data->player_handle);
          XDEBUG_LOW_REPORT_1(0u,"APIDestroyPlayer stat = %d\n", stat);
          PLAYER_Notify(session_data->player_handle,
                session_data->uplayer_id,
                PLAYER_EVENT_STATE_CHANGED,
                PLAYER_SESSION_STATE_NONE,
                0);

          GetSessionIndexForActivePlayer(session_data->player_handle, &playing_index);

#ifdef FEATURE_MULTIDRM_SUPPORT
          if(player_data[playing_index].http_nts_drm_info.auth_tokenID != NULL)
          {
              APIFree((void*)player_data[playing_index].http_nts_drm_info.auth_tokenID);
              player_data[playing_index].http_nts_drm_info.auth_tokenID = NULL;
          }

          if(player_data[playing_index].http_nts_drm_info.assetID != NULL)
          {
              APIFree((void*)player_data[playing_index].http_nts_drm_info.assetID);
              player_data[playing_index].http_nts_drm_info.assetID = NULL;
          }

          if(player_data[playing_index].http_nts_drm_info.tp_cp_blob != NULL)
          {
                APIFree((void*)player_data[playing_index].http_nts_drm_info.tp_cp_blob);
                player_data[playing_index].http_nts_drm_info.tp_cp_blob = NULL;
          }
#endif

          ClearAdEventLists(&(player_data[playing_index].http_nts_asset_details) );

          // Release memory of "iframeInitListDetails" and count for NonTs structure.
          if (NULL != player_data[playing_index].http_nts_asset_details.playerIframeInfo.iframeInitList)
          {
              APIFree(player_data[playing_index].http_nts_asset_details.playerIframeInfo.iframeInitList);
              player_data[playing_index].http_nts_asset_details.playerIframeInfo.iframeInitList = NULL;
          }

          player_data[playing_index].http_nts_asset_details.assetType = PLAYER_ASSET_TYPE_UNDEFINED;
          player_data[playing_index].in_use = XFALSE;
          memset(player_data[playing_index].content_url, '\0', MAX_CONTENT_URL_STRING_SIZE);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_PLAY_SUCCESS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_PLAY_SUCCESS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          PLAYER_Notify(session_data->player_handle,
                        session_data->uplayer_id,
                        PLAYER_EVENT_STATE_CHANGED,
                        PLAYER_SESSION_STATE_RUNNING,
                        0);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_STOP_SUCCESS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_STOP_SUCCESS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          stat = APIDestroyPlayerSession(session_data->player_handle,
                           session_data->session_handle);
          XDEBUG_LOW_REPORT_1(0u,"APIDestroyPlayerSession stat = %d\n", stat);
          if (stat != X_OK) {
            XDEBUG_ERROR_0(0u, "--- APIDestroyPlayerSession failed ---" );
            FSM_Input(session_data->fsm, E_HTTP_NON_TS_PLAY_INP_STOPPED);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_SUCCESS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_SUCCESS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          stat = APIGetSpeed(session_data->player_handle,
                             session_data->session_handle,
                             &speed_num,
                             &speed_den);
          if (stat == X_OK) {
            ConvertFractionalSpeedToIntegerSpeed(speed_num, speed_den, &speed);
            PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_PROGRESS,
                          PLAYER_SPEED,
                          speed);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_AD_STARTED:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_AD_STARTED Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
              /* Post ad_started notification to app. */
              PLAYER_Notify(session_data->player_handle,
                  session_data->uplayer_id,
                  PLAYER_EVENT_NOTIFY_PROGRESS,
                  PLAYER_AD_STARTED,
                  msg->info.vfp[1]);

              /* Free the memory allocated for event_payload */
              APIFree((void*)event_payload);
          }
      }
      break;
    case E_HTTP_NON_TS_MSG_TYPE_COMPONENT_STATUS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_COMPONENT_STATUS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          /* Update the component status */
          f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_FRAME_PRESENTED;

          PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_PROGRESS,
                          PLAYER_COMPONENT_STATUS_CHANGED,
                          msg->info.l[1]);

         /* Problem: For CDVR, content is encoded with LIVE PTS and player banner is not getting updated correctly.
            Since last decoded PTS is being used for play position display and PTS is of LIVE, play position is displayed incorrectly.
            Addressed the issue in mediastreamer by updating the reference play position and re-calculating the play position based on the ref position.
            and use the same value inside seek.
            Invoking GetPosition() here so that reference play position gets updated inside media streamer.
          */
          lock_stat = HTTPNonTsPlayLock();

          stat = APIGetPosition(session_data->player_handle,
                                session_data->session_handle,
                                &position);

          if (lock_stat == X_OK)
          {
              lock_stat = HTTPNonTsPlayUnlock();
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_BUFFER_STATUS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_BUFFER_STATUS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          reason = (msg->info.l[1] == 0)?PLAYER_ERROR_REASON_UNDERFLOW:PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED;

          if(reason == PLAYER_ERROR_REASON_UNDERFLOW)
          {
            /* Re-initialise the buffer progress state on Underflow */
            f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED;
          }
          else if(reason == PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED)
          {
            /* Update the buffer progress status on underflow recovery */
            f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_FRAME_PRESENTED;
          }
          PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_WARNING,
                          reason,
                          msg->info.l[1]);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_SUCCESS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_SUCCESS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          GetSessionIndexForActivePlayer(session_data->player_handle, &playing_index);
          uint32_t breakingEventIndex = 0;
          uint32_t adbreaksEventCount = player_data[playing_index].http_nts_asset_details.adbreaksList.adEventCount;

          stat = APIGetPosition(session_data->player_handle,
                                session_data->session_handle,
                                &position);

          for(breakingEventIndex=0; breakingEventIndex < adbreaksEventCount; breakingEventIndex++)
          {
              /* Resetting hasAdStarted flag, when SET_POSITION_SUCCESS notification received. */
              player_data[playing_index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].hasAdStarted = FALSE;
          }

          if (stat == X_OK) {
            PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_PROGRESS,
                          PLAYER_OFFSET_BEGINNING,
                          position);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_FAILURE:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SET_SPEED_FAILURE Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          PLAYER_Notify(session_data->player_handle,
                        session_data->uplayer_id,
                        PLAYER_EVENT_NOTIFY_WARNING,
                        PLAYER_ERROR_REASON_UNKNOWN,
                        0);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_FAILURE:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SET_POSITION_FAILURE Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          PLAYER_Notify(session_data->player_handle,
                        session_data->uplayer_id,
                        PLAYER_EVENT_NOTIFY_WARNING,
                        PLAYER_ERROR_REASON_UNKNOWN,
                        0);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_STREAM_STATUS_CHANGE:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_STREAM_STATUS_CHANGE Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if (event_payload) {
            stream_status = event_payload->httpplyr_stream_status_change.stream_status;
            if (stream_status == STREAM_REACHED_END) {
              PLAYER_Notify(session_data->player_handle,
                            session_data->uplayer_id,
                            PLAYER_EVENT_NOTIFY_PROGRESS,
                            PLAYER_OFFSET_END,
                            0);
            }
            else if (stream_status == STREAM_REACHED_START) {
              PLAYER_Notify(session_data->player_handle,
                            (LONG) (session_data->uplayer_id),
                            PLAYER_EVENT_NOTIFY_PROGRESS,
                            (LONG) PLAYER_OFFSET_BEGINNING,
                            0L);
            }
            APIFree((void*)event_payload);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_PLAY_FAILURE:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_PLAY_FAILURE Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          /* Initialise the buffer progress state */
          f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_INITIAL;
          if(ConvertIPErrorsToPlayerDRMErrors((ULONG)msg->info.vfp[1],&reason) == X_OK)
          {
              param1 = reason;
              param2 = session_data->http_nts_drm_info.error_reason;
          }
          else
          {
              param1 = PLAYER_SESSION_STATE_FATAL;
              param2 = PLAYER_ERROR_REASON_UNKNOWN;
          }
           XDEBUG_LOW_REPORT_2(0u,"E_HTTP_NON_TS_MSG_TYPE_PLAY_FAILURE param1 : [%d] param2 : [%d]",
                          param1, param2);
          PLAYER_Notify(session_data->player_handle,
                      (LONG)(session_data->uplayer_id),
                      PLAYER_EVENT_STATE_CHANGED,
                      param1,
                      param2);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_FAILURE:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_FAILURE Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_FAILURE Notification Recieved");
          PLAYER_Notify(session_data->player_handle,
                        (LONG)(session_data->uplayer_id),
                        PLAYER_EVENT_NOTIFY_WARNING,
                        PLAYER_ERROR_REASON_UNKNOWN,
                        0L);
      }
      break;
#ifdef FEATURE_MULTIDRM_SUPPORT
    case E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_REQUEST:
        XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_REQUEST Notification Recieved");
        player_handle = msg->info.vfp[0];
        stat = GetSessionIndexForActivePlayer(player_handle, &playing_index);
        if(stat == X_OK)
        {
            performServiceCertificateRequest(playing_index);
        }
    break;
    case E_HTTP_NON_TS_MSG_TYPE_LICENSE_REQUEST:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_LICENSE_REQUEST Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
            GetSessionIndexForActivePlayer(session_data->player_handle, &playing_index);
            performLicenseRequest(playing_index,event_payload->httpplyr_license_request.licenseResponseData,event_payload->httpplyr_license_request.responseDataLen);
            APIFree((void*)event_payload);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_REQUEST:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_REQUEST Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
            GetSessionIndexForActivePlayer(session_data->player_handle, &playing_index);
            performProvisioningRequest(playing_index,event_payload->httpplyr_provision_request.provisionResponseData,event_payload->httpplyr_provision_request.responseDataLen);
            APIFree((void*)event_payload);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_RESPONSE:
              XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_SERVICE_CERTIFICATE_RESPONSE Notification Recieved");
              HandleServiceCertificateResponse((MDRM_API_REQUEST_HANDLE)msg->info.l[0],(PLAYER_PARAMETER*)msg->info.vfp[1]);
              break;
    case E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_RESPONSE:

        XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_RESPONSE Notification Recieved");

        (void)MDRM_API_DestroyRequest((MDRM_API_REQUEST_HANDLE)msg->info.l[0]);

        stat = GetSessionIndexForActiveMDRMRequest((MDRM_API_REQUEST_HANDLE)msg->info.l[0], &index);

        payload = (PLAYER_PARAMETER*)msg->info.vfp[1];

        if ((stat == X_OK) && (payload))
        {
            session_data = &player_data[index];

            XDEBUG_LOW_REPORT_1(0u,"Updating Key Download Response...!! %s", payload->clearkey_key_response.response_data);

            /* Update Key Download Response */
            APISetPlayerSessionParameter(session_data->player_handle, session_data->session_handle, PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE, payload);

            /* free the memory allocated for Key Download response */
            if (NULL != payload->dash_wv_prov_response.response_data)
            {
                APIFree((void*)payload->dash_wv_prov_response.response_data);
                payload->dash_wv_prov_response.response_data = NULL;
            }

            /* Free the memory allocated for player_param */
            APIFree((void*)payload);
            payload = NULL;

            session_data->http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
        }
        break;

    case E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_RESPONSE:

        XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_PROVISIONING_RESPONSE Notification Recieved");

        (void)MDRM_API_DestroyRequest((MDRM_API_REQUEST_HANDLE)msg->info.l[0]);

        stat = GetSessionIndexForActiveMDRMRequest((MDRM_API_REQUEST_HANDLE)msg->info.l[0], &index);

        payload = (PLAYER_PARAMETER*)msg->info.vfp[1];

        if ((stat == X_OK) && (payload))
        {
            session_data = &player_data[index];

            XDEBUG_LOW_REPORT_0(0u,"Updating Provisioning Response...!!");

            /* Update Provisioning Response */
            APISetPlayerSessionParameter(session_data->player_handle, session_data->session_handle, PLAYER_PARAMETER_TYPE_PROVISION_REPONSE, payload);

            /* free the memory allocated for provisioning response */
            if (NULL != payload->dash_wv_prov_response.response_data)
            {
                APIFree((void*)payload->dash_wv_prov_response.response_data);
                payload->dash_wv_prov_response.response_data = NULL;
            }

            /* Free the memory allocated for player_param */
            APIFree((void*)payload);
            payload = NULL;

            session_data->http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
        }
        break;

    case E_HTTP_NON_TS_MSG_TYPE_LICENSE_RESPONSE:

        XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_LICENSE_RESPONSE Notification Recieved");

        (void)MDRM_API_DestroyRequest((MDRM_API_REQUEST_HANDLE)msg->info.l[0]);

        stat = GetSessionIndexForActiveMDRMRequest((MDRM_API_REQUEST_HANDLE)msg->info.l[0], &index);

        payload = (PLAYER_PARAMETER*)msg->info.vfp[1];

        if ((stat == X_OK) && (payload))
        {
            session_data = &player_data[index];

            XDEBUG_LOW_REPORT_0(0u,"Updating License Response...!!");

            /* Update License Response */
            APISetPlayerSessionParameter(session_data->player_handle, session_data->session_handle, PLAYER_PARAMETER_TYPE_LICENSE_REPONSE, payload);

            /* free the memory allocated for provisioning response */
            if (NULL != payload->dash_wv_license_response.response_data)
            {
                APIFree((void*)payload->dash_wv_license_response.response_data);
                payload->dash_wv_license_response.response_data = NULL;
            }

            /* Free the memory allocated for player_param */
            APIFree((void*)payload);
            payload = NULL;

            session_data->http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
        }
        break;
#endif

    case E_HTTP_NON_TS_MSG_TYPE_NETWORK_STATUS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_NETWORK_STATUS Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
        reason = msg->info.l[1];
        PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_WARNING,
                          PLAYER_ERROR_REASON_IP_NETWORK_DOWN,
                          reason);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_DISK_STATUS:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_DISK_STATUS Notification Recieved");
      player_handle = msg->info.vfp[0];
      playing_index = 0;
      if(GetSessionIndexForActivePlayer(player_handle, &playing_index) == X_OK)
      {
        reason = msg->info.l[1];
        PLAYER_Notify(player_data[playing_index].player_handle,
                          player_data[playing_index].uplayer_id,
                          PLAYER_EVENT_NOTIFY_WARNING,
                          PLAYER_ERROR_REASON_DISK_ERROR,
                          reason);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_INDEX_RETRIEVAL:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_INDEX_RETRIEVAL Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
        reason = msg->info.l[1];
        PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_WARNING,
                          PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND,
                          reason);
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_EVENTSTREAM_INFO:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_EVENTSTREAM_INFO Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
              lock_stat = HTTPNonTsPlayLock();
              /* Store the ad evenstream info in http_nonts_play. */
              StoreAdEventStreamInfo(&(event_payload->httpplyr_eventstream));

              /* Free the memory allocated for Ad EventStream */
              FreeEventStream(&(event_payload->httpplyr_eventstream.eventStream));

              if (lock_stat == X_OK)
              {
                lock_stat = HTTPNonTsPlayUnlock();
              }


              /* Free the memory allocated for event_payload */
              APIFree((void*)event_payload);
          }
      }
      break;

    case E_HTTP_NON_TS_MSG_TYPE_ABR_ASSET_INFO:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_ABR_ASSET_INFO Notification Recieved");
      if(f_current_buffer_progress_state == E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_INITIAL)
      {
         f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED;
      }

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          XBOOL notify_event = XFALSE;
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
              lock_stat = HTTPNonTsPlayLock();

              /* Store asset info. */
              notify_event = StoreAssetDetails(&(event_payload->httpplyr_asset_details));

              /* Dash resume with Ads(DAI) */
              if((event_payload->httpplyr_asset_details.assetDetails.eventStream.dateRangeCount > 0) && (session_data->start_pos > 0))
              {
                  XDEBUG_LOW_REPORT_1(0u,"Applying resume point with ads =%lu",session_data->start_pos);
                  APISetPosition(session_data->player_handle, session_data->session_handle,
                        ComputeAdResumeDuration(session_data->start_pos,&session_data->http_nts_asset_details.adbreaksList),
                        PLAYER_OFFSET_BEGINNING);

                  //Reset to 0, so it will not reset position again
                  session_data->start_pos = 0;
              }

              /* Free the memory allocated for Ad EventStream */
              FreeEventStream(&(event_payload->httpplyr_asset_details.assetDetails.eventStream));

              if (lock_stat == X_OK)
              {
                lock_stat = HTTPNonTsPlayUnlock();
              }

              /* Free the memory allocated for event_payload */
              APIFree((void*)event_payload);
          }
          XDEBUG_LOW_REPORT_1(0u,"Notify ABR_ASSET_INFO to upperlayer. notify_event=%u",notify_event);
          if(notify_event)
          {
              PLAYER_Notify(session_data->player_handle,
                  session_data->uplayer_id,
                  PLAYER_EVENT_NOTIFY_PROGRESS,
                  PLAYER_ABR_ASSET_INFO,
                  &f_pl_plyr_abr_asset_info);
          }
      }
      break;
    case E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST:
            XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST Notification Recieved");
        #ifdef FEATURE_OPEN_APP_SUPPORT
            SYSTEM_STATUS sys_status = HTTP_API_E_OK;
            int i = 0;
            uint32_t trackEventCount = 0;
            /* position is in seconds and based on start of epoch if its a live session */
            uint32_t endDurationOffset = END_DURATION_OFFSET;
            AD_REPORTING_MSG *p_sub_msg = msg->info.vfp[1];
            AD_REPORTING_MSG sub_msg;
            ULONG timescale = 1000; /* ms in one second */

            if (p_sub_msg) {
                sub_msg = *p_sub_msg;
                APIFree(p_sub_msg);
                p_sub_msg = &sub_msg;
            } else {
                XDEBUG_ERROR_0(0u, "Bad sub-message on E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST, ignoring.");
                break;
            }
            XDEBUG_LOW_REPORT_1(0u, "E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST, type = %d\n", sub_msg.type);
            playing_index = (int) (msg->info.vfp[0]);
            /* sub message type REPORT_STATUS */
            if (sub_msg.type == REPORT_STATUS) {
                HttpHandleReportingStatusMsg(playing_index, sub_msg);
                break;
            } /* else: sub message type REPORT_TRACKING */

            position = sub_msg.v.tracking.position;
            trackEventCount = player_data[playing_index].http_nts_asset_details.adtrackingList.adEventCount;
            if (player_data[playing_index].http_nts_asset_details.assetType == PLAYER_ASSET_TYPE_LIVE) {
                timescale = 1;
            }
            XDEBUG_LOW_REPORT_2(0u, "Check for reportable callbacks, position = %d, tracking event count = %d\n", position, trackEventCount);
            for (i=0; i<trackEventCount; i++) {
                PLAYER_AD_EVENT_INFO *adEvent = &(player_data[playing_index].http_nts_asset_details.adtrackingList.adEvent[i]);
                XDEBUG_LOW_REPORT_5(0u, "Tracking Event [%d] limits = [%d, %d+%d(ms)], hasReported = %s\n",
                                    i,
                                    adEvent->startPosition,
                                    adEvent->endPosition,
                                    endDurationOffset,
                                    adEvent->hasReported ? "true" : "false");
                /*
                *  Make HTTP request to report ad playback to backend if
                *  1. current position is in range of tracking event start and [end position + offset] in ms and
                *  2. Event has not already reported.
                *  3. No need to Reset hasReported flag after moving to next trackingEvent as palyfrom from start will report same url again.
                */
                if (positionMatchesTrackingEvent(position, sub_msg.v.tracking.previous_position,
                                                 adEvent->startPosition, adEvent->endPosition,
                                                 sub_msg.v.tracking.ad_break_start, sub_msg.v.tracking.ad_break_end,
                                                 timescale, (endDurationOffset * timescale)/1000))
                {
                    if (!(adEvent->hasReported))
                    {
                        HTTP_API_Handle_t *http_handle = NULL;
                        XDEBUG_LOW_REPORT_3(0u,"Reporting ad position = [%u] event index = [%d] by http request url [%s]", position, i, (uint8_t *) adEvent->message);

                        sys_status = performAdReporting(playing_index, PLAYER_AD_TRACKING_EVENT, i, &http_handle);
                        UpdateAdReportingHttpRequestInfo(&ad_reporting_info_list.ad_reporting_diag[i], (int) http_handle, sys_status);

                        if (HTTP_API_E_OK != sys_status)
                        {
                            XDEBUG_ERROR_4(0u,"Reporting ad failed with sys_status=[%d] for trackingEventId=[%s], index=[%d] and EventPostion=[%u] \n",
                                           sys_status, adEvent->id, i, adEvent->startPosition);
                            stat = NOT_OK;
                        } else {
                            XDEBUG_LOW_REPORT_4(0u,"Reporting ad success for trackingEventId=[%s], index=[%d] and EventPostion=[%u], http_handle=0x%08x",
                                                adEvent->id, i, adEvent->startPosition, http_handle);
                            adEvent->hasReported = XTRUE;
                        }
                    }
                    else{
                        XDEBUG_HIGH_REPORT_1(0u,"Already reported events or no retry planned ! ignore EventPostion=[%u]",
                                           adEvent->startPosition);
                    }
                }
                else{
                    //No significance of this print after commenting code
                    // XDEBUG_LOW_REPORT_1(0u,"No need to reset hasReported flag for tracking EventPostion=[%u]",
                    //                         adEvent.startPosition);
                    /*Ad can be replayed due to play from start and rewind tricmode but 2nd reporting on same event
                    * considered false alarm by Google Ad manager so not reseting hasReported flag till session active.
                    */
                    //adEvent.hasReported = XFALSE;
                }
            }
        #endif
            break;
    case E_HTTP_NON_TS_MSG_TYPE_BUFFER_PROGRESS_METADATA:
        XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_BUFFER_PROGRESS_METADATA Notification Recieved");
        session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
        if (session_data)
        {
            event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
            if(event_payload)
            {
                StoreBufferProgressMetadata(event_payload->httpplyr_buffer_progress_metadata);
                APIFree((void*)event_payload);
            }
        }
        break;
    case E_HTTP_NON_TS_MSG_TYPE_VIDEO_PROFILE_CHANGE:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_VIDEO_PROFILE_CHANGE Notification Recieved");

      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
              /* Post video profile change notification to app. */
              PLAYER_Notify(session_data->player_handle,
                          session_data->uplayer_id,
                          PLAYER_EVENT_NOTIFY_PROGRESS,
                          PLAYER_VIDEO_PROFILE_CHANGED,
                          msg->info.vfp[1]);

              /* Free the memory allocated for event_payload */
              APIFree((void*)event_payload);
          }
      }
      break;
      case E_HTTP_NON_TS_MSG_TYPE_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE:
        XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE Notification Recieved");

        session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
        if (session_data)
        {
            event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
            if(event_payload)
            {
                /* Post playback bandwidth change notification to app. */
                PLAYER_Notify(session_data->player_handle,
                            session_data->uplayer_id,
                            PLAYER_EVENT_NOTIFY_PROGRESS,
                            PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED,
                            msg->info.vfp[1]);

                /* Free the memory allocated for event_payload */
                APIFree((void*)event_payload);
            }
        }
        break;
    case E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_REQUEST:
      XDEBUG_LOW_REPORT_0(0u,"E_HTTP_NON_TS_MSG_TYPE_DOWNLOAD_KEY_REQUEST Notification Recieved");
#ifdef FEATURE_MULTIDRM_SUPPORT
      session_data = (HTTP_NON_TS_PLAYER_DATA*)msg->info.vfp[0];
      if (session_data)
      {
          event_payload = (PL_GENERIC_EVENT_PAYLOAD*)msg->info.vfp[1];
          if(event_payload)
          {
            GetSessionIndexForActivePlayer(session_data->player_handle, &playing_index);
            performKeyDownload(playing_index, event_payload->httpplyr_key_download_request.keyUri, event_payload->httpplyr_key_download_request.keyUriLength);
            APIFree((void*)event_payload);
          }
      }
#endif
      break;
        default:
            XDEBUG_ERROR_0(0u, "Unknown event came ---" );
            break;
    }
    return stat;
}
#ifdef FEATURE_OPEN_APP_SUPPORT

static size_t HttpAsyncWriteCBForAdReporting(void *data, size_t data_size, size_t nmemb, void *outstream)
{
    XDEBUG_DEFINE_FUNC("HttpAsyncWriteCBForAdReporting");
    XDEBUG_LOW_REPORT_2(0u,"WriteCB for position = [%u] total_size [%u]",outstream, (nmemb * data_size));

    /* Ignore the response - there is no need to process the response */
    return (nmemb * data_size);
}

PRVFUNC SYSTEM_STATUS performAdReporting(int playing_index, PLAYER_EVENTSTREAM_EVENT_TYPE event_type, int event_index, HTTP_API_Handle_t **http_handle)
{
    HTTP_API_Handle_t   *http_session_handle = NULL;
    SYSTEM_STATUS sys_status = HTTP_API_E_OK;
    char *url = NULL;
    ULONG position = 0;
    AD_REPORTING_HTTP_CBContext *p_cb_context = NULL;
    XDEBUG_DEFINE_FUNC("perfromAdReporting");

    switch (event_type) {
        case PLAYER_AD_TRACKING_EVENT:
            url = (uint8_t *)player_data[playing_index].http_nts_asset_details.adtrackingList.adEvent[event_index].message;
            position = player_data[playing_index].http_nts_asset_details.adtrackingList.adEvent[event_index].startPosition;
            break;
        case PLAYER_ADBREAK_EVENT:
            XDEBUG_WARNING_0(0u, "Nothing to report for ad-break even type");
            return HTTP_API_E_INTERNAL_ERROR;
        default:
            return HTTP_API_E_INTERNAL_ERROR;
    }

    http_session_handle = HTTP_API_SessionCreate();
    if (http_session_handle == NULL)
    {
        XDEBUG_ERROR_0(0u,"Failed to create HTTP session!!!!!");
        sys_status = HTTP_API_E_INTERNAL_ERROR;
        return sys_status;
    }

    if ( (IS_STR_EQ(url, HTTPS_PREFIX_LOWER_CASE)) ||(IS_STR_EQ(url, HTTPS_PREFIX_UPPER_CASE))){
        sys_status = HTTP_API_Setopt(http_session_handle, HTTP_API_OPT_SSLVERSION, HTTP_API_SSLVERSION_TLSv1_2);
        if (HTTP_API_E_OK != sys_status) // Check that status is ok
        {
            XDEBUG_ERROR_1(0u,"HTTP_API_Setopt-HTTP_API_OPT_SSLVERSION error 0x%08x", sys_status);
            HTTP_API_SessionDestroy(http_session_handle);
            return sys_status;
        }

        sys_status = HTTP_API_Setopt(http_session_handle, HTTP_API_OPT_CAINFO, "/NDS/config/SGRoot_Cert.pem");
        if (HTTP_API_E_OK != sys_status) // Check that status is ok
        {
            XDEBUG_ERROR_1(0u,"HTTP_API_Setopt-HTTP_API_OPT_CAINFO error 0x%08x", sys_status);
            HTTP_API_SessionDestroy(http_session_handle);
            return sys_status;
        }

        //If you dont want to verify the host identity
        sys_status = HTTP_API_Setopt(http_session_handle, HTTP_API_OPT_SSL_VERIFYHOST, 0);
        if (HTTP_API_E_OK != sys_status) // Check that status is ok
        {
            XDEBUG_ERROR_1(0u,"HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYHOST error 0x%08x", sys_status);
            HTTP_API_SessionDestroy(http_session_handle);
            return sys_status;
        }

        //If you dont want to verify the peer identity
        sys_status = HTTP_API_Setopt(http_session_handle, HTTP_API_OPT_SSL_VERIFYPEER, 0);
        // Check that status is ok
        if (HTTP_API_E_OK != sys_status) // Check that status is ok
        {
            XDEBUG_ERROR_1(0u,"HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYPEER error 0x%08x", sys_status);
            HTTP_API_SessionDestroy(http_session_handle);
            return sys_status;
        }
      }

      if(f_is_user_agent_updated == FALSE)
      {
          /* Below API will be called for every request till it successfully retrieves
             the data. On failure return, default http user agent ("NDS/http_user_agent")
             will be filled in the output param.
           */
          if (OK == CommonUtilGetHttpUserAgentHeader((UBYTE*)&f_user_agent_with_stb_identity, (USHORT)MAX_HTTP_USER_AGENT_LENGTH))
          {
              /* set flag to avoid duplicate updates */
              f_is_user_agent_updated = TRUE;
          }
      }

      if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_USERAGENT,f_user_agent_with_stb_identity)))
      {
          XDEBUG_ERROR_0(0u,"Requst failed for setting options of user_agent");
          HTTP_API_SessionDestroy(http_session_handle);
          return sys_status;
      }

      if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_POST,0)))
      {
          XDEBUG_ERROR_0(0u,"Requst failed for setting options of header");
          HTTP_API_SessionDestroy(http_session_handle);
          return sys_status;
      }

      if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_WRITEDATA,(void *)(position))))
      {
        XDEBUG_ERROR_0(0u,"Request failed for setting options of writedata");
        HTTP_API_SessionDestroy(http_session_handle);
        return sys_status;
      }

      if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_WRITEFUNCTION,HttpAsyncWriteCBForAdReporting)))
      {
        XDEBUG_ERROR_0(0u,"Request failed for setting options of writefunction");
        HTTP_API_SessionDestroy(http_session_handle);
        return sys_status;
       }

      /* From https://confluence01.engit.synamedia.com/x/_N_XD (IP-6439) paragraph about timeout to use */
      if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle, HTTP_API_OPT_TIMEOUT, 8)))
      {
        XDEBUG_ERROR_0(0u,"Request failed for setting option of timeout(8)");
        HTTP_API_SessionDestroy(http_session_handle);
        return sys_status;
      }

      /* Set the url you want to request */
      sys_status = HTTP_API_Setopt(http_session_handle, HTTP_API_OPT_URL, url);
      if (HTTP_API_E_OK != sys_status) // Check that status is ok
      {
          XDEBUG_ERROR_1(0u,"HTTP_API_Setopt (url) -error 0x%08x", sys_status);
          HTTP_API_SessionDestroy(http_session_handle);
          return sys_status;
      }

      p_cb_context = (AD_REPORTING_HTTP_CBContext*)APIMalloc(sizeof(AD_REPORTING_HTTP_CBContext));
      if (p_cb_context == NULL) {
          HTTP_API_SessionDestroy(http_session_handle);
          return HTTP_API_E_INTERNAL_ERROR;
      }
      p_cb_context->event_index = event_index;
      p_cb_context->event_type = event_type;
      p_cb_context->playing_index = playing_index;
      p_cb_context->position = position;

      // Perform transfer.
      sys_status = HTTP_API_ASYNC_Perform(g_http_async_queue_hdl,
                                      http_session_handle,
                                      HttpAsyncNotificationCBForAdReporting,
                                      (void *)(p_cb_context));
      if (HTTP_API_E_OK != sys_status) // Check that status is ok
      {
          XDEBUG_ERROR_1(0u,"async performed sys_status=%d",sys_status);
          HTTP_API_SessionDestroy(http_session_handle);
          APIFree(p_cb_context);
      } else {
          *http_handle = http_session_handle;
      }

    return sys_status;
}

PRVFUNC void HttpAsyncNotificationCBForAdReporting(HTTP_API_Handle_t *session_handle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData) {
    XDEBUG_DEFINE_FUNC("HttpAsyncNotificationCBForAdReporting")
    long   res_code = 0U; // The type has to match the curl's info 'type'.
    AD_REPORTING_HTTP_CBContext *p_cb_context = userData;
    AD_REPORTING_MSG *p_sub_msg = (AD_REPORTING_MSG*)APIMalloc(sizeof(AD_REPORTING_MSG));
    LONG position = (p_cb_context ? p_cb_context->position : -1);
    SYSTEM_STATUS stat = HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &res_code);

    if (stat == HTTP_API_E_OK )
    {
        XDEBUG_LOW_REPORT_4(0u,"Ad Reporting position=[%d] HTTP API event=[%d] status=[%08x] res_code=[%d]",(ULONG) position,event,status,res_code);
    }
    else
    {
        XDEBUG_LOW_REPORT_4(0u,"Get Resonse code failed for Reporting position=[%d] HTTP API event=[%d] status=[%08x] GetInfo stat=[%08x]",(ULONG) position, event, status, stat);
    }

    if ((p_sub_msg != NULL) && (p_cb_context != NULL)) {
        XMSG msg;
        p_sub_msg->type = REPORT_STATUS;
        p_sub_msg->playing_index = p_cb_context->playing_index;
        p_sub_msg->v.status.ad_event_index = p_cb_context->event_index;
        p_sub_msg->v.status.ad_event_type = p_cb_context->event_type;
        p_sub_msg->v.status.http_status = res_code; /* 200, 204... 404,.. */
        p_sub_msg->v.status.http_session_handle = session_handle;
        p_sub_msg->v.status.http_event = event; /* HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, ..CANCELLED etc. */
        p_sub_msg->v.status.http_api_status = status; /* HTTP_API_E_OK, .._TIMEOUTED, etc. */
        p_sub_msg->v.status.http_cb_context = p_cb_context; /* For associating event index */

        msg.msg_class = PSC_MSG_CLASS;
        msg.type = E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST;
        msg.info.vfp[0] = p_cb_context->playing_index;
        msg.info.vfp[1] = p_sub_msg;

        XTV_SendMessage(&msg);
    } else {
        XDEBUG_ERROR_2(0u, "E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST (type=REPORT_STATUS) not sent, p_sub_msg=%p, p_cb_context=%p\n", p_sub_msg, p_cb_context);
        /* Exceptional path to Destroy session created in HTTPCLIENT_API_SendAsyncRequest(). */
        if (session_handle != NULL) {
          HTTP_API_SessionDestroy(session_handle);
        }
        if (p_cb_context) {
            APIFree(p_cb_context);
        }
    }

    return;
}
#endif

PRVFUNC void HTTPNonTsStartPlay(HTTP_NON_TS_PLAYER_DATA* session_data)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsStartPlay")

  XMSG msg;
  msg.msg_class = PSC_MSG_CLASS;
  msg.type = E_HTTP_NON_TS_MSG_TYPE_SESSION_CREATE_SUCCESS;
  msg.info.vfp[0] = session_data;

  XTV_SendMessage(&msg);
}

PRVFUNC void HTTPNonTsHandleRunning(HTTP_NON_TS_PLAYER_DATA* session_data)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsHandleRunning")
#ifdef FEATURE_VOD_DLD_SUPPORT
  uint32_t prog_id = 0;
  PLANNER_PROP_VALUE planner_prop;
#endif

  XMSG msg;
  msg.msg_class = PSC_MSG_CLASS;
  msg.type = E_HTTP_NON_TS_MSG_TYPE_PLAY_SUCCESS;
  msg.info.vfp[0] = session_data;

#ifdef FEATURE_VOD_DLD_SUPPORT
  /* We are playing from disk, set viewed property to true */
  if (session_data->abr_vod_download_dir[0] != '\0')
  {
       prog_id = (uint32_t)strtol((const char *)session_data->abr_vod_download_dir, NULL, 16);
       planner_prop.type = EMD_PLANNER_PROP_IS_VIEWED;
       planner_prop.val.int_val = 1;
       UpdatePlannerProptery(prog_id, &planner_prop);
  }
#endif

  XTV_SendMessage(&msg);
}

#ifdef FEATURE_VOD_DLD_SUPPORT
PRVFUNC void UpdatePlannerProptery(uint32_t prog_id, PLANNER_PROP_VALUE *planner_prop_value)
{

  XDEBUG_DEFINE_FUNC("UpdatePlannerProptery")

  SYSTEM_STATUS  status = DP_API_STATUS_NOT_OK;
  DBP_CONTENT_ELEMENT     filter_content_element;
  DBP_CONTENT_ELEMENT     update_content_element;
  DBP_CONTENT_PROPERTY    filter_prop = {0};
  DBP_CONTENT_PROPERTY    update_prop = {0};

  XDEBUG_LOW_REPORT_3(0u,"UpdatePlannerProptery prog_id (%d) prop (%d) prop_value (%d)\n", prog_id, planner_prop_value->type, planner_prop_value->val.int_val);

  /* Initialize the filter properties */
  filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
  filter_prop.property_value.integer_value = prog_id;
  filter_content_element.num_of_properties = 1;
  filter_content_element.content_property = &filter_prop;

  /* Initialize the update properties */
  update_prop.pvr_property_id = planner_prop_value->type;
  update_prop.property_value.integer_value = planner_prop_value->val.int_val;
  update_content_element.content_property = &update_prop;
  update_content_element.num_of_properties = 1;

  /* Update the Event Media by providing Program Id */
  status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
  if (DP_API_STATUS_NOT_OK != status)
  {
      XDEBUG_LOW_REPORT_1(0u,"UpdatePlannerProptery status (0x%x) \n", status);
  }
}
#endif

PRVFUNC void HTTPNonTsHandleStopping(HTTP_NON_TS_PLAYER_DATA* session_data)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsHandleStopping")

  XSTATUS stat = X_ERROR;
#ifdef FEATURE_VOD_DLD_SUPPORT
  uint32_t prog_id = 0;
  PLANNER_PROP_VALUE planner_prop;
#endif

  if (session_data->uplayer_id != HTTP_NON_TS_PLAY_HANDLE_ILLEGAL) {
    stat = APIStopPlay(session_data->player_handle,
                       session_data->session_handle);

#ifdef FEATURE_VOD_DLD_SUPPORT
     /* If we are playing from disk, then update last play position in catalog */
    if ((session_data->abr_vod_download_dir[0] != '\0') && (session_data->last_play_position != 0U))
    {
        prog_id = (uint32_t)strtol((const char *)session_data->abr_vod_download_dir, NULL, 16);
        planner_prop.type = EMD_PLANNER_PROP_LAST_PLAYED_POSITION;
        planner_prop.val.int_val = session_data->last_play_position;
        UpdatePlannerProptery(prog_id, &planner_prop);
    }
#endif
#ifdef FEATURE_MULTIDRM_SUPPORT
    if(session_data->http_nts_drm_info.mdrm_request_handle != MDRM_API_INVALID_REQUEST_HANDLE)
    {
        (void)MDRM_API_DestroyRequest(session_data->http_nts_drm_info.mdrm_request_handle);
        session_data->http_nts_drm_info.mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
        session_data->http_nts_drm_info.no_of_serv_cert_retries = 0;
    }
    if (session_data->http_nts_drm_info.timer_id != INVALID_TIMER_ID)
    {
        APIClearTimerCallback(session_data->http_nts_drm_info.timer_id);
        session_data->http_nts_drm_info.timer_id = INVALID_TIMER_ID;
    }
#endif
    XDEBUG_LOW_REPORT_1(0u,"APIStopPlay stat = %d\n", stat);
    if (stat != X_OK) {
      XDEBUG_ERROR_0(0u, "--- APIStopPlay failed ---" );
      FSM_Input(session_data->fsm, E_HTTP_NON_TS_PLAY_INP_DESTROY_SESSION);
    }
  }
}

PRVFUNC void HTTPNonTsHandleSessionDestroy(HTTP_NON_TS_PLAYER_DATA* session_data)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsHandleSessionDestroy")

  XMSG msg;
  msg.msg_class = PSC_MSG_CLASS;
  msg.type = E_HTTP_NON_TS_MSG_TYPE_STOP_SUCCESS;
  msg.info.vfp[0] = session_data;

  XTV_SendMessage(&msg);
}

PRVFUNC void HTTPNonTsHandleReleasing(HTTP_NON_TS_PLAYER_DATA* session_data)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsHandleReleasing")

  XMSG msg;
  msg.msg_class = PSC_MSG_CLASS;
  msg.type = E_HTTP_NON_TS_MSG_TYPE_SESSION_DESTROY_SUCCESS;
  msg.info.vfp[0] = session_data;

  XTV_SendMessage(&msg);
}

PRVFUNC XBOOL IsLocalHostObject(XCHAR *object_name)
{
    XBOOL isLocalPlayer = XFALSE;

    if(NULL != strstr((XCHAR *)object_name,(const XCHAR *)LOCAL_HOST))
    {
        isLocalPlayer = XTRUE;
    }

    return isLocalPlayer;
}

PRVFUNC XSTATUS CreatePlayerSession(PLUGIN_SESSION_START_PARAM* pl_start_param, XULONG* mw_player_handle, int index)
{
  XDEBUG_DEFINE_FUNC("CreatePlayerSession")

  XSTATUS stat = X_OK;
  XULONG mw_player_session_handle = 0;

  if(XTRUE == IsLocalHostObject(pl_start_param->start_param.http_nonts_play.content_url)) {
    stat =  APICreatePlayer(HTTP_LO_PLAYER, mw_player_handle);
  }
  /* 3rd party engines which are handling network errors MW will honor the requests to create player irrespective of Ethernet is connected or not.*/
  else if(pl_start_param->lo_player_noIpCheck == TRUE)
  {
     stat =  APICreatePlayer(HTTP_LO_PLAYER, mw_player_handle);
  }
  else {
    stat =  APICreatePlayer(HTTP_PLAYER, mw_player_handle);
  }

  XDEBUG_LOW_REPORT_2(0u,"APICreatePlayer stat : [%d] mw_player_handle : [%ld]\n",
                      stat, *mw_player_handle);

  if (stat == X_OK) {
    stat = APIRegisterClient(*mw_player_handle, HandleCoreHTTPEvents);
    XDEBUG_LOW_REPORT_1(0u,"APIRegisterClient stat : [%d]\n", stat);

    if (stat == X_OK) {
      stat = APICreatePlayerSessionEx(*mw_player_handle, &mw_player_session_handle);
      XDEBUG_LOW_REPORT_2(0u,"APICreatePlayerSessionEx stat : [%d] mw_player_session_handle : [%ld]\n",
                          stat, mw_player_session_handle);

      if (stat == X_OK && pl_start_param != NULL) {
            stat = HTTPNonTsUpdatePlayerData(pl_start_param, mw_player_handle,index,mw_player_session_handle);
            if(stat != X_OK)
            {
                XDEBUG_ERROR_0(0u, "HTTPNonTsUpdatePlayerData failed ---" );
            }
          } else {
            XDEBUG_ERROR_0(0u, "APICreatePlayerSessionEx failed ---" );
          }

      if (stat == X_OK) {
        stat = APIStartPlayerSession(*mw_player_handle, mw_player_session_handle);
        XDEBUG_LOW_REPORT_1(0u,"APIStartPlayerSession stat : [%d]\n", stat);

      } else {
        XDEBUG_ERROR_0(0u, " APIStartPlayerSession failed ---" );
      }
    } else {
      XDEBUG_ERROR_0(0u, "APIRegisterClient failed ---" );
    }
  } else {
    XDEBUG_ERROR_0(0u, "APICreatePlayer failed ---" );
  }

  return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_Start(PLUGIN_SESSION_START_PARAM* pl_start_param,
                                   PLAYER_SESSION_HANDLE* phandlePlugin)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_Start");

  XSTATUS stat                                = X_OK;
  XSTATUS lock_stat                           = X_ERROR;
  XUSHORT index                               = 0;
  XULONG mw_player_handle                     = 0;
  XULONG mw_player_session_handle             = 0;

  *phandlePlugin = (PLAYER_SESSION_HANDLE)HTTP_NON_TS_PLAY_HANDLE_ILLEGAL;

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  for (index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++) {
    if (player_data[index].in_use == XFALSE)
      break;
  }

  if (index == HTTP_NON_TS_PLAY_MAX_HANDLES_NUM) {
    stat = X_ERROR; /* no free slot available */
  }

  if (stat == X_OK) {
      XDEBUG_LOW_REPORT_0 ( 0u, "New Play Request recived, there are no active player instances");
      stat = CreatePlayerSession(pl_start_param, &mw_player_handle, index);
      XDEBUG_LOW_REPORT_1(0u,"CreatePlayerSession stat : [%d]\n", stat);
      if (stat == X_OK)
        *phandlePlugin = mw_player_handle;
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  XDEBUG_LOW_REPORT_2(0u,"Started playing  play handle : [0%#x], stat: [%d] ", *phandlePlugin, stat);

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_Stop(_in_ PLAYER_SESSION_HANDLE play_handle,
                                   PLAYER_STOP_MODE stop_mode,
                                   ULONG errorcode)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_Stop");

  XSTATUS stat                                = X_OK;
  XSTATUS lock_stat                           = X_ERROR;
  unsigned int index                          = 0;

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_Stop Request came for : [%d] \n", play_handle);

  if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {

    FSM_Input(player_data[index].fsm, E_HTTP_NON_TS_PLAY_INP_STOP_REQUEST);

    /* NOTE: non-ts play stop should be asynchronous
       since client should handle destroying player and player session
       after invoking "ActionFreeXconn()" method
     */
    stat = PLAYER_STATUS_ASYNCHRONOUS;
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_GetDuration(_in_ PLAYER_SESSION_HANDLE play_handle,
                                         _out_ LONG *duration)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetDuration");

  XSTATUS stat                                = X_OK;
  PLAYER_PARAMETER player_param               = { 0 };
  unsigned int index                          = 0;
  XSTATUS lock_stat                           = X_ERROR;

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetDuration Request came for : [%d] \n", play_handle);

  if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {
    stat = APIGetPlayerSessionParameter(player_data[index].player_handle,
                                        player_data[index].session_handle,
                                        PLAYER_PARAM_TYPE_CONTENT_DURATION,
                                        &player_param);
    XDEBUG_LOW_REPORT_1(0u,"APIGetPlayerSessionParameter stat : [%d] \n", stat);
  }

  if (stat == X_OK) {
    XDEBUG_LOW_REPORT_1(0u,"duration : [%ld] \n", player_param.content_duration.duration);
    *duration = player_param.content_duration.duration;
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_GetAdlist(_in_ PLAYER_SESSION_HANDLE play_handle,
                                         _out_ PLAYER_AD_LIST *ad_list)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetAdlist");

  XSTATUS stat                                = X_OK;
  unsigned int index                          = 0;
  XSTATUS lock_stat                           = X_ERROR;
  unsigned int i = 0, j = 0;

    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetAdlist Request came for : [%d] \n", play_handle);

  if (stat == X_OK)
  {
    if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK)
    {
        if(ad_list->ad_info == NULL)
        {
            //Requested for ad count alone
            ad_list->ad_count = player_data[index].http_nts_asset_details.adbreaksList.adEventCount;
            XDEBUG_LOW_REPORT_1(0u,"ad_count:%d\n",ad_list->ad_count);
        }
        else if( ad_list->ad_count != 0)
        {
            //Requested ad_count no. of. ads
            for(i=0; (i<ad_list->ad_count) && (i<player_data[index].http_nts_asset_details.adbreaksList.adEventCount); i++)
            {
                ad_list->ad_info[i].start_position = player_data[index].http_nts_asset_details.adbreaksList.adEvent[i].startPosition;
                ad_list->ad_info[i].end_position = player_data[index].http_nts_asset_details.adbreaksList.adEvent[i].endPosition;

                //Getting available Iframe count for each AD in the asset. This info is not applicable for LINEAR ADs.
                if((f_pl_plyr_abr_asset_info.available_iframe_count > 0) && (NULL != player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList))
                {
                    for(j = 0; j < player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitListCount; j++)
                    {
                        if((ad_list->ad_info[i].start_position == player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList[j].periodStartPos) &&
                            (ad_list->ad_info[i].end_position == player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList[j].periodEndPos))
                        {
                            ad_list->ad_info[i].iframe_count = player_data[index].http_nts_asset_details.playerIframeInfo.iframeInitList[j].segmentCount;
                            break;
                        }
                    }
                }
                else
                {
                    //There is NO IFRAME in the whole asset.
                    ad_list->ad_info[i].iframe_count = 0;
                }

                XDEBUG_LOW_REPORT_4(0u,"ad_info:%d start:%llu end:%llu iframe:%u\n",
                                            i,
                                            ad_list->ad_info[i].start_position,
                                            ad_list->ad_info[i].end_position,
                                            ad_list->ad_info[i].iframe_count);
            }

            //Update no. of Ads. copied successfully
            ad_list->ad_count = i;
            ad_list->content_info.start_position = player_data[index].http_nts_asset_details.adbreaksList.contentInfo.startPosition;
            ad_list->content_info.end_position = player_data[index].http_nts_asset_details.adbreaksList.contentInfo.endPosition;
            XDEBUG_LOW_REPORT_2(0u,"content_info[startpos:%lu endpos=%lu]\n",ad_list->content_info.start_position,ad_list->content_info.end_position);
        }
     }
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_GetPlayerMetaData(_in_ PLAYER_SESSION_HANDLE play_handle,
                                         _out_ PLAYER_METADATA *player_metadata)
{
  XSTATUS stat                                = X_OK;
  unsigned int index                          = 0;
  XSTATUS lock_stat                           = X_ERROR;
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetPlayerMetaData");

  lock_stat = HTTPNonTsPlayLock();
  stat = lock_stat;

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetPlayerMetaData Request came for : [%d] \n", play_handle);

  if (stat == X_OK) {
    if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK)
    {
        if(NULL != player_metadata)
        {
            /* Fill the manifest type appripriately based on the asset_type */
            switch(player_data[index].http_nts_asset_details.assetType)
            {
                case PLAYER_ASSET_TYPE_VOD:
                    player_metadata->manifest_type = PLAYER_MANIFEST_TYPE_STATIC;
                break;

                case PLAYER_ASSET_TYPE_GROWING_VOD:
                case PLAYER_ASSET_TYPE_LIVE:
                    player_metadata->manifest_type = PLAYER_MANIFEST_TYPE_GROWING;
                break;

                default:
                    player_metadata->manifest_type = PLAYER_MANIFEST_TYPE_UNDEFINED;
                break;
            }

            XDEBUG_LOW_REPORT_1(0u,"player_metadata->manifest_type : %d\n", player_metadata->manifest_type);
        }
    }
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_GetSpeed(_in_ PLAYER_SESSION_HANDLE play_handle,
                                       _out_ XLONG* speed)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetSpeed");

  XSTATUS stat                                = X_OK;
  unsigned int index                          = 0;
  SHORT speed_num                             = 0;
  USHORT speed_den                            = 0;
  XSTATUS lock_stat                           = X_ERROR;

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetSpeed Request came for : [%d] \n", play_handle);

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {
    stat = APIGetSpeed(player_data[index].player_handle,
                       player_data[index].session_handle,
                       &speed_num,
                       &speed_den);
    XDEBUG_LOW_REPORT_1(0u,"APIGetSpeed stat : [%d] \n", stat);
  }

  if (stat == X_OK && speed_den != 0) {
    ConvertFractionalSpeedToIntegerSpeed(speed_num, speed_den, speed);
    XDEBUG_LOW_REPORT_1(0u,"speed : [%ld] \n", *speed);
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_GetPosition(_in_ PLAYER_SESSION_HANDLE play_handle, LONG* position)
{
    XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetPosition");

    XSTATUS stat                                = X_OK;
    unsigned int index                           = 0;
    XSTATUS lock_stat                           = X_ERROR;
    SHORT speed_num = 0;
    USHORT speed_den = 0;
    LONG speed = 0;
    uint32_t trackEventCount = 0,adbreaksEventCount = 0;
    uint32_t breakingEventIndex = 0,trackingEventIndex = 0,j =0;
    XLONG previous_play_position = player_data[index].last_play_position;
#ifdef FEATURE_ANALYTICS_LOGGER
    BOOLEAN isAdBreakSessionEnded = FALSE;
#endif

    XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetPosition Request came for : [%d] \n", play_handle);

    if (stat == X_OK) {
        lock_stat = HTTPNonTsPlayLock();
        stat = lock_stat;
    }

    *position = 0;
    stat = GetSessionIndexForActivePlayer(play_handle, &index);
    if ( stat == X_OK) {
        stat = APIGetPosition(player_data[index].player_handle,
                              player_data[index].session_handle,
                              position);

        player_data[index].last_play_position = *position;
        if(stat != OK)
        {
            stat = PLAYER_STATUS_ERROR;
        }
        else
        {
            stat = PLAYER_STATUS_OK;
        }

        XDEBUG_LOW_REPORT_2(0u,"APIGetPosition stat : [%d] position : [%ld]\n", stat, *position);
    }
    if(stat == X_OK){
        //check eventstream events are present or not
        trackEventCount = player_data[index].http_nts_asset_details.adtrackingList.adEventCount;
        adbreaksEventCount = player_data[index].http_nts_asset_details.adbreaksList.adEventCount;

        if(trackEventCount > 0 && adbreaksEventCount > 0){
            //check playspeed,update to server is not required in trickmodes
            stat = APIGetSpeed(player_data[index].player_handle,
                               player_data[index].session_handle,
                               &speed_num,
                               &speed_den);
            if (stat == X_OK) {
                ConvertFractionalSpeedToIntegerSpeed(speed_num, speed_den, &speed);
            }
            XDEBUG_HIGH_REPORT_1(0u,"speed=[%ld]",speed);
        #ifdef FEATURE_OPEN_APP_SUPPORT
            if (speed == 1000U)
            {
                /* position is in seconds and based on start of epoch if its a live session */
                uint32_t endDurationOffset = (player_data[index].http_nts_asset_details.assetType == PLAYER_ASSET_TYPE_LIVE) ? (END_DURATION_OFFSET/1000U) : END_DURATION_OFFSET;

                /* Loop for the AD started notification to Application */
                for(breakingEventIndex=0; breakingEventIndex < adbreaksEventCount; breakingEventIndex++)
                {
                    if((player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].startPosition < *position)
                       && (player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].endPosition > *position))
                    {
                        /* When sending AD_START notificaiton, no needs to check END_DURATION offset.
                        Because it leads on content playback few secs ad inprogress bannar, when user doing
                        trick rewind and reached BOF.*/
                        if((player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].hasAdStarted == FALSE) &&
                        (player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].endPosition > *position))
                        {
                            PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;
                            event_payload = (PL_GENERIC_EVENT_PAYLOAD*)APIMalloc(sizeof(PL_GENERIC_EVENT_PAYLOAD));
                            if (event_payload)
                            {
                                XMSG admsg;

                                /*This is to send AD start notifications */
                                memset(event_payload, 0, sizeof(PL_GENERIC_EVENT_PAYLOAD));
                                event_payload->httpplyr_ad_started_info.start_position = player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].startPosition;
                                event_payload->httpplyr_ad_started_info.duration = player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].endPosition - player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].startPosition;
                                admsg.msg_class = PSC_MSG_CLASS;
                                admsg.type = E_HTTP_NON_TS_MSG_TYPE_AD_STARTED;
                                admsg.info.vfp[0] = &player_data[index];
                                admsg.info.vfp[1] = event_payload;
                                player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].hasAdStarted = TRUE;
                                XDEBUG_LOW_REPORT_4(0u,"E_HTTP_NON_TS_MSG_TYPE_AD_STARTED adindex=%d startpos=%llu duration=%lu currentpos=%lu"
                                  ,breakingEventIndex,event_payload->httpplyr_ad_started_info.start_position
                                  ,event_payload->httpplyr_ad_started_info.duration,*position);

                                XTV_SendMessage(&admsg);
#ifdef FEATURE_ANALYTICS_LOGGER
                            /* Notify Conviva ad break start event ONCE per ad  */
                            NotifyAdBreakStartEvent(&player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex],
                                                    &player_data[index].http_nts_asset_details.adbreaksList.contentInfo);
#endif
                            }
                            else
                            {
                                XDEBUG_ERROR_2(0u,"Unable to allocate memory for generic event_payload to process ad_start change notification for adindex=%d startpos=%llu",breakingEventIndex,player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].startPosition);
                            }
                        }
                        break; //once current playing ad found then break it.
                    }
                    else
                    {
                        if(player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].hasAdStarted == TRUE)
                        {
                            XDEBUG_LOW_REPORT_3(0u,"AD_HAS_ENDED startpos=%llu endpos=%llu currenplaypos=%lu"
                              ,player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].startPosition
                              ,player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].endPosition,*position);

                            player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].hasAdStarted = FALSE;

#ifdef FEATURE_ANALYTICS_LOGGER
                            /* Check if this is the last ad in an ad break session */
                            /* An ad ends a session if it's the last ad OR next ad doesn't start immediately (has gap) */
                            isAdBreakSessionEnded = TRUE;
                            if (breakingEventIndex + 1 < adbreaksEventCount) {
                                /* Check if next ad starts exactly where this ad ends (consecutive ads in same session) */
                                if (player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex].endPosition == 
                                    player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex + 1].startPosition) {
                                    isAdBreakSessionEnded = FALSE;
                                }
                            }
                            
                            /* Notify ad break end event to Conviva for EVERY ad, with session end flag */
                            NotifyAdBreakEndEvent(isAdBreakSessionEnded);
#endif

                            XDEBUG_LOW_REPORT_3(0u,"total trackEventCount = %d & adbreaksEventCount = %d breakingEventIndex = %d ",
                                                    trackEventCount, adbreaksEventCount, breakingEventIndex);

                            /* Remove already reported ad events from played period dynamically when more than 10 ads period available and 5 reported
                            *  Replace tracking and break event data from remaining event data and free the space from end.
                            */

                            if ((player_data[index].http_nts_asset_details.assetType == PLAYER_ASSET_TYPE_LIVE)
                                && (breakingEventIndex >= AD_PERIOD_REPORTED_BEFORE_REMOVAL_COUNT ))
                            {
                                /* Below logic will free tracking events and breaking events from MAX_AD_PERIODS_REMOVAL_COUNT ad preriods.
                                * ad period start time is between 1st reported adbreak and 6th reported ad break start time which means 1st five ad reported tracking and breaking events.
                                * start time is used instead of end time because tracking event end time may not be same as breaking event end time.
                                */

                                while ((player_data[index].http_nts_asset_details.adtrackingList.adEvent[trackingEventIndex].startPosition >= player_data[index].http_nts_asset_details.adbreaksList.adEvent[0].startPosition)
                                       && (player_data[index].http_nts_asset_details.adtrackingList.adEvent[trackingEventIndex].startPosition < player_data[index].http_nts_asset_details.adbreaksList.adEvent[MAX_AD_PERIODS_REMOVAL_COUNT].startPosition))
                                {
                                    XDEBUG_LOW_REPORT_2(0u,"tracking event index= %d startTime = %llu",trackingEventIndex, player_data[index].http_nts_asset_details.adtrackingList.adEvent[trackingEventIndex].startPosition);
                                    trackingEventIndex++;
                                }

                                XDEBUG_LOW_REPORT_2(0u,"Number of tracking events = %d & adbreak events = %d will be removed",trackingEventIndex,MAX_AD_PERIODS_REMOVAL_COUNT);

                                //saving tracking event data
                                stat = CopyRemainingEventStreamData(&(player_data[index].http_nts_asset_details.adtrackingList),trackEventCount ,trackingEventIndex);
                                XDEBUG_LOW_REPORT_1(0u,"tracking event cleanup status stat = %d", stat);
                                //saving tracking event diag data
                                RemoveAdReportingDiagInfo(trackEventCount ,trackingEventIndex);

                                //saving ad break event data
                                stat = CopyRemainingEventStreamData(&(player_data[index].http_nts_asset_details.adbreaksList), adbreaksEventCount, MAX_AD_PERIODS_REMOVAL_COUNT);
                                XDEBUG_LOW_REPORT_1(0u,"ad breaking event cleanup status stat = %d", stat);

                                XDEBUG_LOW_REPORT_3(0u,"updated tracking event count = %d adbreak event count = %d starttime[0] = %llu",
                                    player_data[index].http_nts_asset_details.adtrackingList.adEventCount,
                                    player_data[index].http_nts_asset_details.adbreaksList.adEventCount,
                                    player_data[index].http_nts_asset_details.adtrackingList.adEvent[0].startPosition);

                                // update adbreaksEventCount as per remaining ad events
                                adbreaksEventCount = player_data[index].http_nts_asset_details.adbreaksList.adEventCount;
                            }
                        }
                    }
                }//end of AD Started notification for loop

                /* Loop for AD Reporting to AD server */
                for(breakingEventIndex=0; breakingEventIndex < adbreaksEventCount; breakingEventIndex++)
                {
                    PLAYER_AD_EVENT_INFO adBreak = player_data[index].http_nts_asset_details.adbreaksList.adEvent[breakingEventIndex];
                    //if current position is in range of ad break event start and [end position + offset] in ms then only make HTTP request to report back the ad.
                    if((adBreak.startPosition < *position) 
                       && (adBreak.endPosition + endDurationOffset > *position))
                    {
                        XMSG msg;
                        XDEBUG_LOW_REPORT_4(0u,"Currently Ad is playing so make a reporting call adindex=%u  startpos=%llu endpos=%llu currentpos=%lu",
                                breakingEventIndex,adBreak.startPosition,
                                adBreak.endPosition,*position);
                        AD_REPORTING_MSG *sub_msg = (AD_REPORTING_MSG*)APIMalloc(sizeof(AD_REPORTING_MSG));
                        if (sub_msg) {
                            sub_msg->type = REPORT_TRACKING;
                            sub_msg->playing_index = index;
                            sub_msg->v.tracking.position = *position;
                            sub_msg->v.tracking.previous_position = previous_play_position;
                            sub_msg->v.tracking.ad_break_start = adBreak.startPosition;
                            sub_msg->v.tracking.ad_break_end = adBreak.endPosition;
                            /* This is to initiate Ad reporting request to server for the ADs*/
                            msg.msg_class = PSC_MSG_CLASS;
                            msg.type = E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST;
                            msg.info.vfp[0] = index;
                            msg.info.vfp[1] = sub_msg;
                            XTV_SendMessage(&msg);
                        } else {
                          XDEBUG_ERROR_0(
                              0u,
                              "Failed allocating message payload for "
                              "E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST.");
                        }
                        break; //once current playing ad found then break it.
                    }
                } //end of AD Reporting notification for loop
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Ad reporting and Ad start notificaiton is not supported during trick play");
            }
        #endif //FEATURE_OPEN_APP_SUPPORT
        }
    }

    if (lock_stat == X_OK) {
        lock_stat = HTTPNonTsPlayUnlock();
    }
    return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_GetConfig(_in_ PLAYER_SESSION_HANDLE play_handle,
                                         _out_ PLAYER_CONFIG_PARAM *pconfig_param)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetConfig");

  XSTATUS stat                                = X_OK;
  ULONG xconn                                 = 0;
  unsigned int index                          = 0;
  XSTATUS lock_stat                           = X_ERROR;
  XUSHORT fsm_state                           = 0;    /* the internal state of the session as stored by the FSM module */
  CU_CONTENT_TYPE cont_type;

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetConfig Request came for : [%d] \n", play_handle);

  if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {
      stat = APIGetXconn(player_data[index].player_handle,
                            player_data[index].session_handle,
                            &xconn);

    XDEBUG_LOW_REPORT_1(0u,"APIGetXconn stat : [%d] \n", stat);
  }

  if (stat == X_OK) {
    XDEBUG_LOW_REPORT_1(0u,"xconn : [%ld] \n", xconn);

    ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->conn = xconn;

    stat = FSM_GetState(player_data[index].fsm, &fsm_state);
    switch (fsm_state)
    {
        case E_HTTP_NON_TS_PLAY_INT_ST_RUNNING:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_ACTIVE;
            break;
        case E_HTTP_NON_TS_PLAY_INT_ST_STARTING:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_CONFIG_ONLY;
            break;
        case E_HTTP_NON_TS_PLAY_INT_ST_STOPPING:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_STOPPED;
            break;
        default:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_UNDEFINED;
            break;
    }

    CU_GetContentType(player_data[index].cont_id, &cont_type);
    switch (cont_type)
    {
        case CU_CONTENT_TYPE_SERVICE:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->con_type = CON_TYPE_LIVE;
            break;
        case CU_CONTENT_TYPE_VOD:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->con_type = CON_TYPE_VOD_PLAY;
            break;
        default:
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->con_type = CON_TYPE_UNDEFINED;
            break;
    }

  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_SetSpeed(_in_ PLAYER_SESSION_HANDLE play_handle,
                                       _in_ XLONG speed)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_SetSpeed");

  XSTATUS stat                                = X_OK;
  XSTATUS lock_stat                           = X_ERROR;
  unsigned int index                          = 0;
  XSHORT speed_num                            = 0;
  XUSHORT speed_den                           = 0;

  XDEBUG_LOW_REPORT_2(0u,"HTTPNonTSPlay_SetSpeed Request came for : [%d] speed : [%d]\n", play_handle, speed);

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {
    ConvertIntegerSpeedToFractionalSpeed(&speed_num, &speed_den, speed);
    stat =  APISetSpeed(player_data[index].player_handle,
                        player_data[index].session_handle,
                        speed_num,
                        speed_den,
                        0);

    XDEBUG_LOW_REPORT_1(0u,"APISetSpeed stat : [%d]\n", stat);
  }

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_SetPosition(_in_ PLAYER_SESSION_HANDLE play_handle,
                                          PLAYER_OFFSET offset,
                                          LONG position)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_SetPosition");

  XSTATUS stat                                = X_OK;
  XSTATUS lock_stat                           = X_ERROR;
  unsigned int index                          = 0;

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_SetPosition Request came for : [%d] \n", play_handle);

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {
    stat =  APISetPosition(player_data[index].player_handle,
                        player_data[index].session_handle,
                        position,
                        offset); /* TODO: map PLAYER_OFFSET_* -> PLAYER_SEEK_* correctly */
    XDEBUG_LOW_REPORT_1(0u,"APISetPosition stat : [%d]\n", stat);
  }
  /* Re-initialise the buffer progress state on Seek */
  f_current_buffer_progress_state = E_HTTP_NON_TS_BUFFER_PROGRESS_STATE_MANIFEST_DOWNLOADED;

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC STATUS HTTPNonTSPlay_GetNumberOfActiveHandes(_out_ XULONG* num_handles)
{

  XDEBUG_DEFINE_FUNC("HTTPNonTsPlayLock")

  XSTATUS stat        = X_OK;
  XSTATUS lock_stat   = X_ERROR;
  unsigned int index  = 0;

  XDEBUG_LOW_REPORT_0(0u,"HTTPNonTSPlay_GetNumberOfActiveHandes \n");

  if (stat == X_OK) {
    lock_stat = HTTPNonTsPlayLock();
    stat = lock_stat;
  }

  *num_handles = 0;

  for (index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++) {
    if (player_data[index].in_use == XTRUE) {
      (*num_handles)++;
    }
  }

  XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetNumberOfActiveHandes num_handles(active)"
                      " : [%d]\n", *num_handles);

  if (lock_stat == X_OK) {
    lock_stat = HTTPNonTsPlayUnlock();
  }

  return stat;
}

PUBFUNC XSTATUS HTTPNonTSPlay_GetPlayackInfo(XCONNECTION xconn, XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC(HTTPNonTSPlay_GetPlayackInfo)

    XSTATUS stat = XSTATUS_ERROR;
    XULONG    index;
    XCONNECTION xconn_temp = XCONNECTION_INVALID;

    HTTPNonTsPlayLock();

    XDEBUG_LOW_REPORT_1(0u, "xconn:%d", xconn);

    for (index = 0; index < HTTP_NON_TS_PLAY_MAX_HANDLES_NUM; index++)
    {
        if (player_data[index].in_use == XTRUE)
        {
            stat = APIGetXconn(
                    player_data[index].player_handle,
                    (ULONG) player_data[index].session_handle,
                    &xconn_temp);

            if((stat==OK)&&(xconn==xconn_temp))
            {
                xconn_ext_info->INFO.nonts_play_param.content_type = (XULONG) player_data[index].http_nts_drm_info.content_type;
                XDEBUG_LOW_REPORT_2(0u,"xconn:%d content_type:%d", xconn, xconn_ext_info->INFO.nonts_play_param.content_type);
                stat = XSTATUS_OK;
                break;
            }
        }
    }

    if(index==HTTP_NON_TS_PLAY_MAX_HANDLES_NUM)
    {
        stat = XSTATUS_NOT_AVAILABLE;
        XDEBUG_LOW_REPORT_1(0u, "xconn:%d no playback instance found", xconn);
    }

    HTTPNonTsPlayUnlock();

    return stat;
}

PRVFUNC XSTATUS HTTPNonTsPlayLock(void)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsPlayLock")

  XSTATUS stat = X_OK;
  XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

  /* Lock the play module. */
  if (stat == X_OK) {
    stat = XCATALOG_Lock(cat_handle);
  }

  if (stat != X_OK) {
    PSC_SetFatalErrorInfo(stat, (XUCHAR *)"HTTPNonTsPlayLock");
  }

  XDEBUG_ASSERT(stat == X_OK);
  return stat;
}

PRVFUNC XSTATUS HTTPNonTsPlayUnlock(void)
{
  XDEBUG_DEFINE_FUNC("HTTPNonTsPlayUnlock")

  XSTATUS stat = X_OK;
  XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

  /* Unlock the module data. */
  if (stat == X_OK) {
    stat = XCATALOG_Unlock(cat_handle);
  }

  if (stat != X_OK) {
    PSC_SetFatalErrorInfo(stat, (XUCHAR *)"HTTPNonTsPlayUnlock");
  }

  XDEBUG_ASSERT(stat == X_OK);
  return stat;
}

PRVFUNC XSTATUS HTTPNonTsUpdatePlayerData(PLUGIN_SESSION_START_PARAM* pl_start_param,XULONG* mw_player_handle, int index,XULONG mw_player_session_handle)
{
#ifdef FEATURE_MULTIDRM_SUPPORT
    PLAYER_PARAMETER_TP_PLAY_RESPONSE play_response = {0};
    MDRM_API_STATUS status;
    PLAYER_PARAMETER play_parameter;
    uint32_t indx = 0;
#endif
    XDEBUG_DEFINE_FUNC("HTTPNonTsUpdatePlayerData")
    XSTATUS stat = X_OK;

    if (pl_start_param != NULL) {
        player_data[index].uplayer_id = (ULONG)pl_start_param->unique_id;
        player_data[index].player_handle = *mw_player_handle;
        player_data[index].session_handle = (XUSHORT) mw_player_session_handle; // TODO: Check width
        player_data[index].in_use = XTRUE;
        player_data[index].http_nts_asset_details.assetType = PLAYER_ASSET_TYPE_UNDEFINED;
        player_data[index].content_url_length = strlen((char*)(pl_start_param->start_param.http_nonts_play.content_url)); // TODO: strlen->strnlen (MAX_CONTENT_URL_STRING_SIZE-1)
        memcpy(player_data[index].content_url, pl_start_param->start_param.http_nonts_play.content_url,
            player_data[index].content_url_length + 1);
        XDEBUG_LOW_REPORT_1(0u,"APIStartPlayerSession content_url : [%s]\n", player_data[index].content_url);

        memset(&player_data[index].abr_vod_download_dir, '\0', (size_t)(MAX_DLD_DIR_PATH_LENGTH + 1));
        player_data[index].last_play_position = 0U;

        if (pl_start_param->start_param.http_nonts_play.abr_vod_download_dir[0] != '\0')
        {
            memcpy(player_data[index].abr_vod_download_dir, pl_start_param->start_param.http_nonts_play.abr_vod_download_dir,
                           MAX_DLD_DIR_PATH_LENGTH);
            player_data[index].abr_vod_download_dir[MAX_DLD_DIR_PATH_LENGTH] = '\0';

            XDEBUG_LOW_REPORT_1(0u,"APIStartPlayerSession abr_vod_download_directory : [%s]\n", player_data[index].abr_vod_download_dir);
        }

        memcpy(player_data[index].cont_id, pl_start_param->content_id,
            MAX_CONENTID_STRING_SIZE);
        XDEBUG_LOW_REPORT_1(0u,"APIStartPlayerSession content_id : [%s]\n", player_data[index].cont_id);
        player_data[index].content_url[player_data[index].content_url_length] = '\0';
        player_data[index].start_pos = pl_start_param->start_param.http_nonts_play.start_position;
        player_data[index].stop_pos = pl_start_param->start_param.http_nonts_play.stop_position;
        player_data[index].speed_num = pl_start_param->start_param.http_nonts_play.speed_num;
        player_data[index].speed_den = pl_start_param->start_param.http_nonts_play.speed_den;
        player_data[index].http_nts_drm_info.content_source = pl_start_param->pl_drmInfo.content_source;
        player_data[index].http_nts_drm_info.content_type = pl_start_param->pl_drmInfo.content_type;
        player_data[index].thumbnail_seek_interval = pl_start_param->start_param.http_nonts_play.thumbnail_seek_interval;

        player_data[index].video_selection_cap.video_h_res = pl_start_param->start_param.http_nonts_play.video_selection_cap.video_h_res;
        player_data[index].video_selection_cap.video_v_res = pl_start_param->start_param.http_nonts_play.video_selection_cap.video_v_res;
        player_data[index].video_selection_cap.bitrate_cap = pl_start_param->start_param.http_nonts_play.video_selection_cap.bitrate_cap;
#ifdef FEATURE_MULTIDRM_SUPPORT
        if((pl_start_param->pl_drmInfo.asset_length!=0 && pl_start_param->pl_drmInfo.auth_token_length!=0) ||
            (pl_start_param->pl_drmInfo.tp_cp_blob_len!=0))
        {
             /* TOKEN ID */
             player_data[index].http_nts_drm_info.auth_tokenID =
                 (char *)APIMalloc((size_t)(pl_start_param->pl_drmInfo.auth_token_length + 1));
             if(player_data[index].http_nts_drm_info.auth_tokenID != NULL)
             {
                memcpy(player_data[index].http_nts_drm_info.auth_tokenID,
                          pl_start_param->pl_drmInfo.auth_token,
                       (size_t)(pl_start_param->pl_drmInfo.auth_token_length));
                  player_data[index].http_nts_drm_info.auth_tokenID[pl_start_param->pl_drmInfo.auth_token_length] = '\0';
             }
              else
              {
                  stat = X_ERROR;
                  XDEBUG_ERROR_0(0u, "Token ID memory allocation failed ---" );
              }
              player_data[index].http_nts_drm_info.auth_tokenID_length =
                  pl_start_param->pl_drmInfo.auth_token_length;


              /* ASSET ID */
              player_data[index].http_nts_drm_info.assetID =
                  (char *)APIMalloc((size_t)pl_start_param->pl_drmInfo.asset_length + 1);
              if(player_data[index].http_nts_drm_info.assetID != NULL)
              {
                  memcpy(player_data[index].http_nts_drm_info.assetID,
                          pl_start_param->pl_drmInfo.asset_id,
                         (size_t) pl_start_param->pl_drmInfo.asset_length);
                  player_data[index].http_nts_drm_info.assetID[pl_start_param->pl_drmInfo.asset_length] = '\0';
              }
              else
              {
                  stat = X_ERROR;
                  XDEBUG_ERROR_0(0u, "Asset ID memory allocation failed ---" );
              }

              player_data[index].http_nts_drm_info.assetID_length =
                  pl_start_param->pl_drmInfo.asset_length;


              /* NOTE: if memory allocation failed for asset id / token id
                 in CreatePlayerSession(), then free those memories here itself.
               */
              if(stat == X_ERROR)
              {
                  if(player_data[index].http_nts_drm_info.auth_tokenID != NULL)
                  {
                      APIFree(player_data[index].http_nts_drm_info.auth_tokenID);
                      player_data[index].http_nts_drm_info.auth_tokenID = NULL;
                  }

                  if(player_data[index].http_nts_drm_info.assetID != NULL)
                  {
                      APIFree(player_data[index].http_nts_drm_info.assetID);
                      player_data[index].http_nts_drm_info.assetID = NULL;
                  }
              }

              if(pl_start_param->pl_drmInfo.tp_cp_blob_len != 0)
              {
                player_data[index].http_nts_drm_info.tp_cp_blob = (char *)APIMalloc((size_t)pl_start_param->pl_drmInfo.tp_cp_blob_len + 1);
                if(player_data[index].http_nts_drm_info.tp_cp_blob != NULL)
                {
                    memcpy(player_data[index].http_nts_drm_info.tp_cp_blob,pl_start_param->pl_drmInfo.tp_cp_blob, (size_t)pl_start_param->pl_drmInfo.tp_cp_blob_len);
                    player_data[index].http_nts_drm_info.tp_cp_blob[pl_start_param->pl_drmInfo.tp_cp_blob_len] = '\0';
                    player_data[index].http_nts_drm_info.tp_cp_blob_len = pl_start_param->pl_drmInfo.tp_cp_blob_len;
                    status = MDRM_API_TP_ParsePlayResponse(player_data[index].http_nts_drm_info.tp_cp_blob, (uint32_t)(player_data[index].http_nts_drm_info.tp_cp_blob_len), &play_response);
                    if((status == MDRM_API_STATUS_OK) && (play_response.num_of_header_info > 0))
                    {
                        play_parameter.play_header_response_params.num_of_header_info = play_response.num_of_header_info;
                        play_parameter.play_header_response_params.http_header_info = play_response.http_header_info;

                        /* Set the parameters with MW */
                        APISetPlayerSessionParameter(player_data[index].player_handle, (ULONG) player_data[index].session_handle, PLAYER_PARAMETER_TYPE_TP_PLAY_RESPONSE, &play_parameter);

                        /* free the memory once the data is set with MW */
                        for(indx = 0; indx < play_response.num_of_header_info; indx++)
                        {
                            /* Free the memory allocated in MDRM_API_TP_ParsePlayResponse for the header list */
                            if(play_response.http_header_info[indx].http_header != NULL)
                            {
                                APIFree(play_response.http_header_info[indx].http_header);
                                play_response.http_header_info[indx].http_header = NULL;
                            }
                        }
                        if(play_response.http_header_info != NULL)
                        {
                            APIFree(play_response.http_header_info);
                            play_response.http_header_info = NULL;
                            play_response.num_of_header_info = 0;
                        }
                     }
                }
                else
                {
                    XDEBUG_ERROR_0(0u, "TP CP blob memory allocation failed ---" );
                }
            }
        }
#endif
    }
    else
    {
        stat = X_ERROR;
    }
    return stat;
}

PRVFUNC XBOOL GetVideoPipelineSecureStatus(void)
{
    XDEBUG_DEFINE_FUNC("GetVideoPipelineSecureStatus")

    return ((TRUE == CLIENT_IsSecureVideoPipelineEnabled()) ? XTRUE : XFALSE);
}

PRVFUNC XBOOL GetPlayPreRollADOnResumeStatus(void)
{
    XDEBUG_DEFINE_FUNC("GetPlayPreRollADOnResumeStatus")

    return ((TRUE == CLIENT_IsPreRollADToBePlayedOnResume()) ? XTRUE : XFALSE);
}





PUBFUNC STATUS HTTPNonTSPlay_GetPlayStatusInfo(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        _out_ PLAYER_PLAY_STATUS_INFO *play_status_info)
{
    XSTATUS stat                = X_OK;
    int index                   = 0;
    XSTATUS lock_stat           = X_ERROR;
    PLAY_STATUS_INFO play_info  = {0};

    XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetPlayStatusInfo");

    XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetPlayStatusInfo Request came for : [%d] \n", play_handle);

    if (stat == X_OK) {
        lock_stat = HTTPNonTsPlayLock();
        stat = lock_stat;
    }
    if (GetSessionIndexForActivePlayer(play_handle, &index) == X_OK) {
        stat = APIGetPlayStatusInfo(player_data[index].player_handle,
                         player_data[index].session_handle,
                         &play_info);
        if(stat == X_OK)
        {
#ifdef SAFEC_LIB_SUPPORT
            memzero_s(play_status_info, sizeof(PLAYER_PLAY_STATUS_INFO));
            memcpy_s(play_status_info,sizeof(PLAYER_PLAY_STATUS_INFO),&play_info,sizeof(PLAY_STATUS_INFO));
#else
            memset(play_status_info, 0, sizeof(PLAYER_PLAY_STATUS_INFO));
            memcpy(play_status_info,&play_info,sizeof(PLAY_STATUS_INFO));
#endif
        }
        XDEBUG_LOW_REPORT_1(0u,"APIGetPlayStatusInfo stat : [%d] \n", stat);
    }

    if (lock_stat == X_OK) {
        lock_stat = HTTPNonTsPlayUnlock();
    }

    return stat;

}

PUBFUNC STATUS HTTPNonTSPlay_GetBufferProgressMetadata(_in_ PLAYER_SESSION_HANDLE play_handle,
                                        _out_ PLAYER_BUFFER_PROGRESS_METADATA *buffer_progress_metadata)
{
    XSTATUS stat = X_ERROR;

    XDEBUG_DEFINE_FUNC("HTTPNonTSPlay_GetBufferProgressMetadata");

    stat = HTTPNonTsPlayLock();
    if(stat == X_OK)
    {
        buffer_progress_metadata->buffer_progress_in_percent = (uint32_t)f_current_buffer_progress_state;
        XDEBUG_LOW_REPORT_1(0u,"HTTPNonTSPlay_GetBufferProgressMetadata stat buffer_progress_in_percent: [%d] \n", buffer_progress_metadata->buffer_progress_in_percent);
        HTTPNonTsPlayUnlock();
    }

    return stat;
}

PUBFUNC XSTATUS CopyRemainingEventStreamData(PLAYER_AD_EVENT_LIST *ad_eventlist,uint32_t Total_AdEventCount,uint32_t removal_count)
{
    XDEBUG_DEFINE_FUNC("CopyRemainingEventStreamData");
    XSTATUS stat = X_ERROR;
    uint32_t j = 0;
    PLAYER_AD_EVENT_LIST loc_adeventlist = {0};
    PLAYER_AD_EVENT_LIST *temp_adeventlist = &loc_adeventlist;

    memset(temp_adeventlist, 0, sizeof(PLAYER_AD_EVENT_LIST));
    temp_adeventlist->adEventCount = Total_AdEventCount - removal_count;
    temp_adeventlist->adEvent = (PLAYER_AD_EVENT_INFO *) APIMalloc((temp_adeventlist->adEventCount) * sizeof(PLAYER_AD_EVENT_INFO));

    if(temp_adeventlist->adEvent != NULL)
    {
        stat = X_OK;
        memset(temp_adeventlist->adEvent,0,temp_adeventlist->adEventCount * sizeof(PLAYER_AD_EVENT_INFO));
        for( j = 0; j < temp_adeventlist->adEventCount ; j++)
        {
            temp_adeventlist->adEvent[j].eventType = ad_eventlist->adEvent[removal_count + j].eventType;
            temp_adeventlist->adEvent[j].idLength = ad_eventlist->adEvent[removal_count + j].idLength;
            temp_adeventlist->adEvent[j].id = (unsigned char *) APIMalloc(sizeof(char) * (temp_adeventlist->adEvent[j].idLength + 1));

            if(NULL != temp_adeventlist->adEvent[j].id)
            {
              memset(temp_adeventlist->adEvent[j].id, 0, (sizeof(char) * (temp_adeventlist->adEvent[j].idLength + 1)));
              memcpy(temp_adeventlist->adEvent[j].id, ad_eventlist->adEvent[removal_count + j].id, (sizeof(char) * (temp_adeventlist->adEvent[j].idLength)));
              temp_adeventlist->adEvent[j].id[temp_adeventlist->adEvent[j].idLength] = '\0';
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Not able to allocate memory for ID value");
            }

            temp_adeventlist->adEvent[j].startPosition = (uint64_t) ad_eventlist->adEvent[removal_count + j].startPosition;
            temp_adeventlist->adEvent[j].endPosition = (uint64_t)ad_eventlist->adEvent[removal_count + j].endPosition;
            temp_adeventlist->adEvent[j].messageLength = ad_eventlist->adEvent[removal_count + j].messageLength;

            temp_adeventlist->adEvent[j].message = (unsigned char *) APIMalloc( sizeof(char) * (temp_adeventlist->adEvent[j].messageLength + 1));
            if(temp_adeventlist->adEvent[j].message){
                memset(temp_adeventlist->adEvent[j].message, 0, (sizeof(char) * (temp_adeventlist->adEvent[j].messageLength + 1)));
                memcpy(temp_adeventlist->adEvent[j].message, ad_eventlist->adEvent[removal_count + j].message, (sizeof(char) * (temp_adeventlist->adEvent[j].messageLength)));
                temp_adeventlist->adEvent[j].message[temp_adeventlist->adEvent[j].messageLength] = '\0';
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Not able to allocate memory for message value");
            }

            temp_adeventlist->adEvent[j].hasAdStarted = ad_eventlist->adEvent[removal_count + j].hasAdStarted;
            temp_adeventlist->adEvent[j].hasReported = ad_eventlist->adEvent[removal_count + j].hasReported;
            XDEBUG_LOW_REPORT_3(0u,"j = %d starttime[j] = %llu count = %d ",j , temp_adeventlist->adEvent[j].startPosition , temp_adeventlist->adEventCount);
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"Not able to allocate memory for PLAYER_AD_EVENT_INFO");
    }

    if(stat == X_OK){
        FreeAdEventList(ad_eventlist);
        ad_eventlist->adEventCount = temp_adeventlist->adEventCount;
        ad_eventlist->adEvent = temp_adeventlist->adEvent;
    }

    return stat;
}
