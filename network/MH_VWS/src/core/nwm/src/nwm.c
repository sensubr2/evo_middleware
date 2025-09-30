/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        nwm.c
 * Description : NWM - Network Monitor for VWS.
 */

#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include "type.h"
#include "apitype.h"
#include "apidev.h"
#include "apirtc.h"
#include "apiofs.h"
#include "ip_util.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemitc_api.h"

#include "systemalarm.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "vwss_common.h"
#include "vwsc_common.h"
#include "vwss_conv.h"
#include "vwss_private.h"
#include "vwss_diag.h"
#include "vwss_cfg.h"
#include "vws_mem.h"
#include "vwss_thr_server.h"
#include "vwss_itc_types.h"
#include "vws_init_helper.h"
#include "vwss_server.h"
#include "vws_common.h"
#include "vwss_api.h"
#include "vws_evo.h"
#include "vws_ref_error.h"
#include "vws_context.h"
#include "csdsc.h"

#include "http_api.h"
#include "http_api_async.h"
#include "http_client.h"

#include "systemutil_json.h"
#include "nwm.h"
#include "netutils.h"
#include "apicagen.h"
#include "sac_support.h"
#include "vgc_drm.h"
#include "vg_common.h"
#include "vg_drm.h"
#include "vwsc_connection.h"
#include "vwsc_uhe_api.h"
#include "apisdlm.h"
#include "xtv1_037.h"
#include "appbase.h"
#include "apierror.h"
#include "apiplay.h"
#include "mediaplayer.h"
#include "lpsapi_common.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
#include "trwifidev.h"
#include "wifi.h"
#endif
#include "apigfxkeyevent.h"

/* Nvram Includes */
#include "memcfg.h"

/* Added to get VWS connectivity logs */
#if (defined IVP_VWS_OAUTH_DEBUG_WITH_PRINTF || defined IVP_WIFI_DEBUG_WITH_PRINTF)
#undef VWSS_LOG_INFO
#undef VWSS_LOG_EVENT
#undef VWSS_LOG_ERROR
#undef VWSS_LOG_WARN
#define VWSS_LOG_INFO(msg)     do { printf ("[VWSS]: :: %s:%s():%d ^%lu INFO: ",__FILE__,__FUNCTION__,__LINE__, OSTimeGet());printf msg; printf("\n"); fflush(0);} while (0)
#define VWSS_LOG_EVENT(msg)    do { printf ("[VWSS]: :: %s:%s():%d ^%lu EVENT: ",__FILE__,__FUNCTION__,__LINE__, OSTimeGet());printf msg; printf("\n"); fflush(0);} while (0)
#define VWSS_LOG_WARN(msg)    do { printf ("[VWSS]: :: %s:%s():%d ^%lu WRN: ",__FILE__,__FUNCTION__,__LINE__, OSTimeGet());printf msg; printf("\n"); fflush(0);} while (0)
#define VWSS_LOG_ERROR(msg)    do { printf ("[VWSS]: :: %s:%s():%d ^%lu ERROR: ",__FILE__,__FUNCTION__,__LINE__, OSTimeGet());printf msg; printf("\n"); fflush(0);} while (0)
#endif /* IVP_VWS_OAUTH_DEBUG_WITH_PRINTF */

#define VWS_NWM_MAX_CONFIG_LENGTH      (25)
#define VWS_NWM_CONFIG_SECTION      "VWS_NWM"
#define VWS_NWM_THREAD_NAME         "VWS_NWM_THREAD_NAME"
#define VWS_NWM_STACKSIZE           "VWS_NWM_STACKSIZE"
#define VWS_NWM_PRIO                "VWS_NWM_PRIO"
#define VWS_NWM_IPACQ_TIMEOUT       "VWS_NWM_IPACQ_TIMEOUT"
#define VWS_NWM_CTC_TIMEOUT         "VWS_NWM_CTC_TIMEOUT"
#define VWS_NWM_MIN_BOFT            "VWS_NWM_MIN_BOFT" /* Minimum back of time value to start with*/
#define VWS_NWM_MAX_BOFT            "VWS_NWM_MAX_BOFT" /* Maximum back of time value to start with*/
#define VWS_NWM_SCT_BM              "VWS_NWM_SCT_BM" /* Stable Connected Time Benchmark value to compare for stable network */
#define VWS_NWM_CAPTURE             "VWS_NWM_CAPTURE" /* Flag to enable/disable NWM_CAPTURE*/
#define VWS_NWM_HTTP_CLIENT_ERROR   "VWS_NWM_HTTP_CLIENT_ERROR" /* Prefix Text for HTTP Client Failure codes*/
#define VWS_NWM_HTTP_SERVER_ERROR   "VWS_NWM_HTTP_SERVER_ERROR" /* Prefix Text for HTTP Server Failure codes*/
#define VWS_NWM_SAC_ERROR           "VWS_NWM_SAC_ERROR" /* Prefix Text for SAC Failure codes*/
#define VWS_NWM_IP_ERROR            "VWS_NWM_IP_ERROR" /* Prefix Text for IP Failure codes*/
#define VWS_NWM_OAUTH_ERROR         "VWS_NWM_OAUTH_ERROR" /* Prefix Text for OAUTH Failure codes*/
#define VWS_NWM_CTAP_RETRY_ON_EXT_BE_AUTH_ERR "VWS_NWM_CTAP_RETRY_ON_EXT_BE_AUTH_ERR" /* CTAP retry timeout on external backend auth error*/
#define VWS_NWM_DISCON_ERROR_LENGTH (VWS_NWM_MAX_CONFIG_LENGTH + 5) /* Max length for disconnection error code*/
/* Warning: IPDTH-54057 VWS_NWM_CONNECTIVITY_TIMEOUT has to be used only for testing purpose, to have delayed moving to connected mode. */
#define VWS_NWM_DELAYED_CONNECTIVITY_CHECK_TIMEOUT  "VWS_NWM_CONNECTIVITY_TIMEOUT"

#define VWS_NWM_WRM_CONNECT_TIMEOUT          "VWS_NWM_WRM_CONNECT_TIMEOUT" /* Prefix Text for Waitingroom Transfer timeout */
#define VWS_NWM_WRM_TRANSFER_TIMEOUT         "VWS_NWM_WRM_TRANSFER_TIMEOUT" /* Prefix Text for Waitingroom Connection timeout */

#define VWS_APPMODE_SWITCH_IN_BGRND_CONFIG_SECTION  "vwsc_appmode_switch_in_background_configuration"
#define VWS_APPMODE_SWITCH_IN_BGRND_NAME            "appmode_switch_in_background"

#define E(w,x,y,z) {w,x,y,z}
#define NWM_CTAP_END_POINT                   "/ctap/about/"
#define NWM_WAITING_ROOM_END_POINT           "/waitingRoom/status/"
#define NWM_SESSION_GUARD_URL_PREFIX         "sg-sg-sg-"
#define NWM_SESSION_GUARD_URL_PREFIX_LENGTH  (9)
#define NWM_HTTPS_URL_PREFIX                 ("https://")
#define NWM_HTTPS_URL_PREFIX_LENGTH          (8)

/* Default retry time delay */
#define VWS_NWM_DEFAULT_HOLDDOWN_TIME  (30) /*Second*/
#define VWS_NWM_MAX_RANDOM_TIME  (20000) /* 20 thousand Milli Seconds*/
#define VWS_NWM_MIN_RANDOM_TIME  (5000) /* 5 thousand Milli Seconds*/
#define VWS_NWM_MAX_SAC_TIME  (5000) /* 5 thousand Milli Seconds*/
#define VWS_NWM_MIN_SAC_TIME  (2000) /* 2 thousand Milli Seconds*/
#define VWS_NWM_OFFSET_COMMUNICATION_DELAY  (3000) /*To handle delay between NWM & UI timer delay*/
#define VWS_NWM_CTAP_CHECK_CONNECTIVITY_DELAY  (1000) /*To add delay between SAC Acquisition & firing /ctap/about query*/
#define VWS_NWM_DEFAULT_WRM_HTTP_CONNECT_TIMEOUT (2) /* Waiting room HTTP request connection timeout in seconds */
#define VWS_NWM_DEFAULT_WRM_HTTP_TRANSFER_TIMEOUT (2) /* Waiting room HTTP request transfer timeout in seconds */
/* To delay IR key event while entering into waitingroom state due to
   waitingroom precheck, timeout in Milli Seconds. */
#define VWS_NWM_DELAY_IR_KEY_EVENT_FROM_WRM_EVENT (500)
#define VWS_NWM_DEFAULT_MAX_WRM_RETRY_COUNT (5) /* Maximum number of waiting room status check retry count */
#ifdef SDLM_NOTIFY_OTA_UPDATE
#define VWS_NWM_MAX_OTA_UPDATE_TIME  (5) /*Seconds*/
#define VWS_NWM_MIN_OTA_UPDATE_TIME  (2) /*Seconds*/
#endif
#define VWS_NWM_TICKS_PER_SECOND  (100) /* 100 Ticks is 1 Second */

#define VWS_NWM_DIRECTORY_PERMISSION (0x0FFFU)
#define VWS_NWM_CHMOD_PERMISSIONS ((mode_t)((uint32_t)S_IRWXU | (uint32_t)S_IRWXG))
#define VWS_NWM_CAPTURE_PATH "/tmp/NWM"
#define VWS_NWM_CAPTURE_FILENAME "nwminfo.txt"
#define VWS_NWM_CAPTURE_FILE_LENGTH 50
#define VWS_NWM_HTTP_CLIENT_ERROR_BASE_VALUE (400) /* Base Value for HTTP Client Error Codes */
#define VWS_NWM_HTTP_CLIENT_ERROR_MAX_VALUE (499) /* Max Value for HTTP Client Error Codes */
#define VWS_NWM_HTTP_SERVER_ERROR_BASE_VALUE (500) /* Base Value for HTTP Server Error Codes */
#define VWS_NWM_HTTP_SERVER_ERROR_MAX_VALUE (599) /* Max Value for HTTP Server Error Codes */
#define VWS_NWM_SAC_ERROR_BASE_VALUE (700) /* Base Value for SAC Error Codes */
#define VWS_NWM_SAC_ERROR_MAX_VALUE (799) /* Max Value for SAC Error Codes */
#define VWS_NWM_IP_ERROR_BASE_VALUE (800) /* Base Value for IP Error Codes */
#define VWS_NWM_IP_ERROR_MAX_VALUE (899) /* Max Value for IP Error Codes */
#define VWS_NWM_OTA_UPDATE_ERROR_BASE_VALUE (900) /* Base Value for OTA Update Error Codes */
#define VWS_NWM_OTA_UPDATE_ERROR_MAX_VALUE (910) /* Max Value for IP Error Codes */
#define VWS_NWM_OAUTH_ERROR_BASE_VALUE (911) /* Base Value for OAUTH Error Codes */
#define VWS_NWM_OAUTH_ERROR_MAX_VALUE (950) /* Max Value for OAUTH Error Codes */
#define VWS_NWM_WRM_ERROR_BASE_VALUE (951) /* Base Value for WaitingRoom Error Codes */
#define VWS_NWM_WRM_ERROR_MAX_VALUE (960) /* Max Value for WaitingRoom Error Codes */

#define VWS_NWM_HTTP_STATUS_CODE_LINK_DOWN_TEXT "Link Down"
#define VWS_NWM_HTTP_STATUS_CODE_401_TEXT "HTTP_Status_Unauthorized"
#define VWS_NWM_HTTP_STATUS_CODE_408_TEXT "Request Time out"
#define VWS_NWM_HTTP_STATUS_CODE_500_TEXT "HTTP Internal Server"
#define VWS_NWM_HTTP_STATUS_CODE_502_TEXT "HTTP_Status_BadGateway"
#define VWS_NWM_HTTP_STATUS_CODE_503_TEXT "HTTP_Status_ServiceUnavailable"
#define VWS_NWM_HTTP_STATUS_CODE_UNDEFINED_TEXT "Undefined Http Error"
#define VWS_NWM_HTTP_CLIENT_ERROR_TEXT "HTTP-CE" /* Default Text for HTTP Client Failure codes*/
#define VWS_NWM_HTTP_SERVER_ERROR_TEXT "HTTP-SE" /* Default Text for HTTP Server Failure codes*/
#define VWS_NWM_SAC_ERROR_TEXT "SAC-E" /* Default Text for SAC Failure codes*/
#define VWS_NWM_IP_ERROR_TEXT "IP-E" /* Default Text for IP Failure codes*/
#define VWS_NWM_OAUTH_ERROR_TEXT "OAUTH-E" /* Default Text for OAUTH Failure codes*/

#define VWS_NWM_MAX_SYNC_CLIENTS 2
/* TMS, MSP, PVR, IVPA , CLOUD SYNC, VOICE CONTROLLER, RNC, cloudlogger and Commercial Icon (AppEngine) */
#define VWS_NWM_MAX_CONN_STATUS_CLIENTS 9
#define VWS_NWM_IS_VALID_SYNC_CLIENT_HANDLE(handle) (handle >= 0 && handle < VWS_NWM_MAX_SYNC_CLIENTS)

#define VWS_NWM_IS_OAUTH_ERROR_SET ((f_nwm_discon_reason <= VWS_NWM_OAUTH_ERROR_MAX_VALUE) && \
                                    (f_nwm_discon_reason >= VWS_NWM_OAUTH_ERROR_BASE_VALUE))

#define VWS_NWM_IS_SAC_ERROR_SET ((f_nwm_discon_reason <= VWS_NWM_SAC_ERROR_MAX_VALUE) && \
                                    (f_nwm_discon_reason >= VWS_NWM_SAC_ERROR_BASE_VALUE))

#define DEFAULT_SAC_BOOTSTRAP_DELAY    120
#define VWS_NWM_WAITING_ROOM_STATUS_MAX_SIZE 12 /* To process the status field from waiting room http response */

/* Reporting Waiting room Events for SDLM & Logging services */
#define WAITING_ROOM_CLIENTS_MAX 2

#ifdef ENABLE_WEBDRIVER
/*Used by test code to store the test connection state in flash to be used after a reboot.*/
#define VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME "/mnt/flash/test_connectionStatus"
#define VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME_LENGTH 34
#endif

/* Possible NWM state machine inputs */
typedef enum E_NWM_INPUT_ {
    E_NWM_INP_IPADDR_ACQUIRED = 0,
    E_NWM_INP_IPADDR_LOST = 1,
    E_NWM_INP_VWS_REQUEST_FAILED = 2,
    E_NWM_INP_HOLDDOWN_TIMER_EXPIRED = 3,
    E_NWM_INP_RANDOM_TIMER_EXPIRED = 4,
    E_NWM_INP_RECOVERY_HTTP_RESPONSE_SUCCESS = 5,
    E_NWM_INP_RECOVERY_HTTP_RESPONSE_FAILURE = 6,
    E_NWM_INP_CHECK_CLOUD_SERVER_STATUS = 7,
    E_NWM_INP_CLOUD_SERVER_BUSY = 8,
    E_NWM_INP_CLOUD_SERVER_AVAILABLE = 9,
    E_NWM_INP_EXIT_WAITING_ROOM = 10,
    E_NWM_INP_REQUEST_WAITING_ROOM_STATUS = 11,
    E_NWM_INP_HANDLE_SYNC_CONFIRMED =12,
    E_NWM_INP_USER_RETRY_CONNECTION = 13,
    E_NWM_INP_OAUTH_REQUEST_FAILURE = 14,
    E_NWM_INP_HANDLE_SYNC_CONFIRMED_TEST_STATUS =15
} E_NWM_INPUT;

typedef enum E_NWM_INT_ST_ {
    E_NWM_INT_ST_NONE = 0,
    E_NWM_INT_ST_CONNECTED = 1,
    E_NWM_INT_ST_DISCONNECTED = 2,
    E_NWM_INT_ST_TEMP_NW_LOSS = 3,
    E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS = 4,
    E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS = 5,
    E_NWM_INT_ST_WAITING_ROOM = 6
}E_NWM_INT_STATES;

typedef enum _VWS_NWM_CLOUD_SERVER_STATUS
{
    VWSC_NWM_CLOUD_SERVER_STATUS_UNKNOWN,
    VWSC_NWM_CLOUD_SERVER_STATUS_AVAILABLE,
    VWSC_NWM_CLOUD_SERVER_STATUS_BUSY
}VWS_NWM_CLOUD_SERVER_STATUS;

typedef struct _NWM_CLOUD_SERVER_RESPONSE
{
    VWS_NWM_CLOUD_SERVER_STATUS status;
    uint32_t timeout;
}NWM_CLOUD_SERVER_RESPONSE;

typedef struct _NWM_RECOVERY_HTTP_RESP_PAYLOAD
{
    HTTP_API_Handle_t *session_handle;
    HTTP_API_ASYNC_Event_t event;
}NWM_RECOVERY_HTTP_RESP_PAYLOAD;

typedef struct _NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD
{
    HTTP_API_Handle_t *session_handle;
    HTTP_API_ASYNC_Event_t event;
    void *user_data; /*Holds the VWSC_Connection_t details, so that it can be retried later*/
}NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD;

typedef struct _NMW_CONNECTION_STATUS_PAYLOAD
{
    NU_IP_STATUS new_status;
}NMW_CONNECTION_STATUS_PAYLOAD;

typedef struct _NMW_MEDIAPLAYER_STATUS_PAYLOAD
{
    MEDIAPLAYER_NOTIFY_EVENT event_type;
    union {
        MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA speed_change_data;       /* MP Data for Notify type 'Speed change' */
        MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA position_change_data; /* MP Data for Notify type 'Position change' */
        MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA state_change_data;         /* MP Data for Notify type 'State change' */
        MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA network_status;        /* MP Data for Notify type 'Network status change' */
    }event_payload;
}NMW_MEDIAPLAYER_STATUS_PAYLOAD;

typedef struct _NMW_DND_STATUS
{
    BOOLEAN dnd_mode;
    NU_IP_STATUS dnd_ip_status;
}NMW_DND_STATUS;

typedef struct _NWM_EVENT_HTTP_STATUS_PAYLOAD
{
    uint16_t http_code;
    uint16_t ovp_ccpm_errors;
    uint16_t ext_be_auth_errors;  /*This is backend authentication error coming from external authentication server(like WYNK in case of Airte)*/
}NWM_EVENT_HTTP_STATUS_PAYLOAD;

typedef struct _NWM_SYNC_COMPLETED_PAYLOAD
{
    VWS_NWM_SYNCHRONIZATION_HANDLE client_handle;
}NWM_SYNC_COMPLETED_PAYLOAD;

typedef SYSTEM_STATUS (*NWM_ACTION) (void);

typedef struct NWM_ENTRY_ {
    E_NWM_INT_STATES    internal_state;
    E_NWM_INPUT         input;
    E_NWM_INT_STATES    internal_new_state;
    NWM_ACTION          action;
} NWM_ENTRY;

typedef struct NWM {
    NWM_ENTRY       *entry;
    uint16_t         no_of_entry;
    E_NWM_INT_STATES current_internal_state;
} NWM;

/*Current status of an NWM client.*/
typedef enum _NWM_SYNCHRONIZATION_STATUS
{
    NWM_SYNCHRONIZATION_STATUS_INVALID,      /*client not registered and the slot is invlaid.*/
    NWM_SYNCHRONIZATION_STATUS_NONE,         /*client is ready to recieve notifications.*/
    NWM_SYNCHRONIZATION_STATUS_NOTIFIED,     /*cleint is processing the previous NWM client callback notification*/
    NWM_SYNCHRONIZATION_STATUS_CONFIRMED    /*client finished syncing*/
}NWM_SYNCHRONIZATION_STATUS;

 /*internal structure encapsulating a client callback and status*/
typedef struct _NWM_SYNCHRONIZATION_CLIENT
{
    NWM_SYNCHRONIZATION_STATUS status;
    VWSNWMSynchronizationCallback callback;
} NWM_SYNCHRONIZATION_CLIENT;

static VWS_NWM_CONN_ERROR_INFO f_vws_nwm_error;

static NWM f_nwm_obj = {0};
static NWM_CONNECTION_STATUS_CLIENT f_nwm_connection_status_clients [VWS_NWM_MAX_CONN_STATUS_CLIENTS];
static VWSNWMConnectToCloudCallback VWSNWMConnectToCloudNotification = NULL;
static SYSTEMUTIL_CTX_Context f_ctx;
static SYSTEMITC_API_QUEUE f_nwm_queue_handle;
static VWS_NWM_CONN_STATUS f_nwm_connection_status = VWS_NWM_CONN_STATUS_NONE;

#ifdef ENABLE_WEBDRIVER
static VWS_NWM_CONN_STATUS f_test_connection_status = VWS_NWM_CONN_STATUS_NONE;
static BOOLEAN f_persist_test_connection_status = FALSE;
#endif

static SYSTEMUTIL_THR_Thread_t f_nwm_thread = {0};
static uintptr_t  f_nwm_timer_id = API_TIMER_ID_INVALID; /* To hold the timer id */
static uintptr_t  f_ctc_timer_id = API_TIMER_ID_INVALID; /* Connect To Cloud timer id */
#ifdef SDLM_NOTIFY_OTA_UPDATE
static uintptr_t  f_ota_timer_id = API_TIMER_ID_INVALID; /* To hold ota timer id */
#endif
static uint32_t  f_ctc_timeout = 0; /* Connect To Cloud timeout value */
static uintptr_t  f_ipacq_timer_id = API_TIMER_ID_INVALID; /* Link To IP acquisition timer id */
static uint32_t  f_ipacq_timeout = 0; /* Link To IP acquisition timeout value */
static NMW_DND_STATUS f_nwm_dnd_status = {0};  /* DND Status */
static uint32_t  f_delayed_connectivity_timeout = 0; /* CTAP connectivity delay */

static NWM_SYNCHRONIZATION_CLIENT f_nwm_sync_clients[VWS_NWM_MAX_SYNC_CLIENTS];

static uint32_t f_nwm_min_boft = 0;     /* Minimum Back Off Time value */
static uint32_t f_nwm_max_boft = 0;     /* Maximum Back Off Time value */
static uint32_t f_nwm_sct_bm = 0;       /* Stable Connected Time Benchmark */
static uint32_t f_nwm_capture_flag = 0; /* NWM Capture Enable(1)/Disable(0) Flag */
static ULONG f_nwm_backofftime = 0;     /* Back Off Time (BOFT) */
static ULONG f_nwm_connect_time = 0;    /* Last Time box moved to connected mode */
static ULONG f_nwm_disconnect_time = 0; /* Last Time box moved to dis-connected mode */
static ULONG f_nwm_exboft_count = 0;    /* Exponential BOFT count to increase BOFT exponentially */
static int32_t f_nwm_discon_reason = 0; /* HTTP error code reason for switching to TLC */
static int32_t f_nwm_prev_discon_reason = 0; /* Tracks the previous discon reason with current one, if its differnt - send NWM notification */
/*It holds the network errors happening during waiting room. Cached error will
  be updated to f_nwm_discon_reason while exiting the waiting room */
static int32_t f_nwm_network_err_cache = 0;
static uint16_t f_ovp_ccpm_errors = OVP_CCPM_ERROR_NONE;/*Caching CCPM Errors OVP_CCPM_ERRORS */
static uint16_t f_ext_be_auth_errors = EXT_BE_AUTH_ERROR_NONE ;/*Caching Authentication Errors EXT_AUTH_ERRORS */
static BOOLEAN f_ctap_connectivity_check = FALSE; /* Flag will be TRUE when ctap connectvity check is in progress */
static uint32_t f_ctap_connectivity_code = 0; /* CTAP about HTTP code */
static BOOLEAN f_user_retry = FALSE; /* In disconnected mode, user option to retry connection */
/* used to indicate foreground waitingroom status check during UX API request failure
   when TRUE, Notifes Server load status to NWM clients */
static BOOLEAN f_fgnd_wrm_status_check = FALSE;
static uint16_t f_wrm_retry_count = 0; /* used to track the WRM retry attempts, done every f_max_wrm_retry_count */
static uint16_t f_max_wrm_retry_count = VWS_NWM_DEFAULT_MAX_WRM_RETRY_COUNT;
static BOOLEAN f_is_booting = TRUE; /* during boot up only send delay for swdl bootstrap */
static BOOLEAN f_check_wrm_on_bootup = TRUE; /* checks waiting room status only on first time IP acquired after bootup*/
static uint16_t f_wrm_connect_timeout = 0; /* waitingroom http request connection timeout */
static uint16_t f_wrm_transfer_timeout = 0; /* waitingroom http request transfer timeout */
/* set to TRUE to indicate precheck of waitingroom during specific scenarios like standby-out */
static BOOLEAN f_precheck_wrm_status = FALSE;
/* used to indicate background waitingroom status check during background http request failure */
static BOOLEAN f_bkgd_wrm_status_check = FALSE;
static uintptr_t f_wrm_timer_id = API_TIMER_ID_INVALID; /* used to delay IR key event while sendig NWM server busy disconnect event.*/
static uint16_t f_wrm_timeout = VWS_NWM_DELAY_IR_KEY_EVENT_FROM_WRM_EVENT;
static BOOLEAN f_server_load_check = FALSE; /* set TRUE when Cloud Server Load check is in progress */
static NWM_CLOUD_SERVER_RESPONSE f_nwm_cloud_server_response= {0}; /* Stores the waitingRoom response */
static char f_nwm_http_client_error[VWS_NWM_MAX_CONFIG_LENGTH] = {0};
static char f_nwm_http_server_error[VWS_NWM_MAX_CONFIG_LENGTH] = {0};
static char f_nwm_sac_error[VWS_NWM_MAX_CONFIG_LENGTH] = {0};
static char f_nwm_ip_error[VWS_NWM_MAX_CONFIG_LENGTH] = {0};
static char f_nwm_oauth_error[VWS_NWM_MAX_CONFIG_LENGTH] = {0};
static uint16_t f_vws_nwm_waiting_room_time_spent = 0; /* Total time spent(in seconds) for waiting room */
static uint16_t f_vws_nwm_waiting_room_retry_count = 0; /* Retry count for waiting room */
static  VWSNWMWaitingRoomStatusCallback f_waiting_room_status_hdl[WAITING_ROOM_CLIENTS_MAX] = {NULL, NULL};
static uint32_t f_nwm_ctap_retry_on_ext_be_auth_err = 0; /* Ctap retry timer on external backend auth Error */
static BOOLEAN f_nwm_config_appmode_switch_in_background = FALSE; /* Used to indicate if appmode switch should happen in background */
static BOOLEAN f_first_switch_to_connected_mode_done = FALSE;/* set to TRUE when the first switch to connected mode has been done*/

static void *NWMThread(void *args);
static SYSTEM_STATUS InitializeThreadParameter(SYSTEMUTIL_THR_Thread_t *thread, char *thread_name);
static SYSTEM_STATUS InitializeConnectionStatus(void);
static void EventHandler(uintptr_t event, void *event_payload, size_t payload_size);
static void HandleEventInit(void);
static void HandleEventConnStatus(void *event_payload,uint32_t payload_size);
static void HandleEventMediaPlayerStatus(void *event_payload, uint32_t payload_size);
static void UpdateDNDOnNetworkRecovery(void);
static void HandleEventDNDStatus(void *event_payload, uint32_t payload_size);
static void HandleEventHttpStatus(NWM_EVENT_HTTP_STATUS_PAYLOAD *http_status_payload,uint32_t payload_size);
static void HandleEventRandomTimerExpiry(void *payload, uint32_t payload_size);
static void HandleEventHoldDownTimerExpiry(void * payload,uint32_t payload_size);
static void HandleEventWaitingRoomTimerExpiry(void * payload,uint32_t payload_size);
static void HandleEventWaitingRoomHTTPResponse(NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD *response);
static void HandleEventRecoveryHTTPResponse(NWM_RECOVERY_HTTP_RESP_PAYLOAD *response);
static void HandleEventSacTimerExpiry(void);
static void HandleEventConnectToCloudTimerExpiry(void);
static void HandleEventPreCheckWRMTimerExpiry(void);
static void HandleEventPreCheckWRMStatus(void);
static void HandleEventLinkToIPAddressTimerExpiry(void);
static void HandleEventUserRetryConnection(void);
static void HandleEventRequestWaitingRoomStatus(void);
static void HandleEventSendWaitingRoomHttpRequest(NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD *payload_buffer, int32_t payload_size);
static void HandleEventSacStatus(PL_VGDRM_SAC_STATUS *sac_payload, uint32_t payload_size);
static void HandleSacFailure(VGDRM_SAC_STATUS sac_error_type);
#ifdef SDLM_NOTIFY_OTA_UPDATE
static void HandleEventOTAUpdateStatus(SDLM_API_OTA_UPDATED_STATUS *ota_update_status, uint32_t payload_size);
static void HandleOTAUpdateStatusFailure(SDLM_API_OTA_UPDATED_STATUS ota_update_status);
static void HandleEventOTAUpdateStatusTimerExpiry(void);
static void StartOTAUpdateStatusRetryTimer(void);
static uint32_t GetOTAUpdateStatusTimerDelay(void);
static SYSTEM_STATUS StartOTAUpdateStatusTimer(uint32_t delay , API_TIMER_CALLBACK timer_callback);
static SYSTEM_STATUS StopOTAUpdateStatusTimer(void);
static void OTAUpdateStatusRetryTimerCallback(ULONG timer_id, TAG param);
#endif
static void CalculateBackOffTime(VWS_NWM_CONN_STATUS new_status);
static ULONG GetBackOffTime(void);
static void CaptureNetworkIssues(VWS_NWM_CONN_STATUS new_status);
static const char * Gethttperrortext(int httpCode);
static void UpdateDisconnectionReason();
static void NotifyNwmConnectionInfo(BOOLEAN notify_only_retry_clients);
static void ExitWaitingRoomAndNotify(void);
static BOOLEAN PreCheckWaitingRoomStatus(void);
static BOOLEAN IsWaitingRoomUrlAvailable(void);
static BOOLEAN IsMaxBackOffTimeReached(void);

static SYSTEM_STATUS HandleNWMInput(E_NWM_INPUT nwm_input);
static SYSTEM_STATUS HandleInputIPAddressAcquired(void);
static SYSTEM_STATUS HandleInputIPAddressLost(void);
static SYSTEM_STATUS HandleInputVWSRequestFailure(void);
static SYSTEM_STATUS HandleInputHoldDownTimerExpiry(void);
static SYSTEM_STATUS HandleInputRandomTimerExpiry(void);
static SYSTEM_STATUS HandleInputCheckCloudServerStatus(void);
static SYSTEM_STATUS HandleInputCloudServerBusy(void);
static SYSTEM_STATUS HandleInputCloudServerAvailable(void);
static SYSTEM_STATUS HandleInputExitWaitingRoom(void);
static SYSTEM_STATUS HandleInputRecoveryHTTPResponseSuccess(void);
static SYSTEM_STATUS HandleInputRecoveryHTTPResponseFailure(void);
static SYSTEM_STATUS HandleInputUserRetryConnection(void);
static SYSTEM_STATUS HandleInputRequestWaitingRoomStatus(void);
static void HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS new_status);
static STATUS NetworkStatusCallback(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);
static void MediaPlayerStatusCallback(MEDIAPLAYER_CLIENT_HANDLE handle, MEDIAPLAYER_NOTIFY_PAYLOAD *payload);
static size_t HttpWriteCB(char *buffer, size_t size, size_t nitems, void *userdata);
static size_t HttpHeaderCB(void *ptr, size_t size, size_t nitems, void *prv_data);
static void HttpAPIAsyncNotificationCB( HTTP_API_Handle_t *session_handle,
                                        HTTP_API_ASYNC_Event_t event,
                                        SYSTEM_STATUS status, void *userData );
static size_t WaitingRoomHttpWriteCB(char *buffer, size_t size, size_t nitems, void *userdata);
static void WaitingRoomHttpAPIAsyncNotificationCB( HTTP_API_Handle_t *session_handle,
                                        HTTP_API_ASYNC_Event_t event,
                                        SYSTEM_STATUS status, void *userData );
BOOLEAN VWS_NWM_IsHttpServerError(int httpCode);

static void StartHoldDownTimer(void);
static void StartRandomRetryTimer(void);
static void StartWaitingRoomTimer(void);
static void CalculateHoldDownTimer(void);
static void CalculateRandomRetryTimer(void);
static void StartSacRetryTimer(void);
static uint32_t GetHoldDownTimerDelay(void);
static uint32_t GetRandomTimerDelay(void);
static uint32_t GetSacTimerDelay(void);
static void HoldDownTimerExpiryCallback(ULONG timer_id, TAG param);
static void RandomRetryTimerExpiryCallback(ULONG timer_id, TAG param);
static void WaitingRoomTimerExpiryCallback(ULONG timer_id, TAG param);
static void SacRetryTimerCallback(ULONG timer_id, TAG param);
static void ConnectToCloudTimerCallback(ULONG timer_id, TAG param);
static void PreCheckWRMTimerCallback(ULONG timer_id, TAG param);
static void LinkToIPAddressTimerCallback(ULONG timer_id, TAG param);
static SYSTEM_STATUS StartNWMTimer(uint32_t delay, API_TIMER_CALLBACK timer_callback);
static SYSTEM_STATUS StopNWMTimer(void);
static SYSTEM_STATUS StartConnectToCloudTimer(void);
static SYSTEM_STATUS StopConnectToCloudTimer(void);
static SYSTEM_STATUS StartWaitingRoomPreCheckTimer(void);
static SYSTEM_STATUS StartLinkToIPAddressTimer(void);
static SYSTEM_STATUS StopLinkToIPAddressTimer(void);
static SYSTEM_STATUS CheckCTAPConnectivity(void);
static SYSTEM_STATUS CheckCloudServerStatus(void* user_data);
static SYSTEM_STATUS NWMSendAsyncRequest(char* url,
                     HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *write_cb,
                     void *header_cb, HTTP_API_Option_t method,
                     uint32_t connect_timeout, uint32_t transfer_timeout, void* user_data);

static SYSTEM_STATUS HandleInputSyncConfirmed(void);
static void NotifyAllRegisteredClients(void);
static void HandleSyncCompletedResponse(NWM_SYNC_COMPLETED_PAYLOAD *response);
static void EnableDND(BOOLEAN enable);
static BOOLEAN isDNDEnabled(void);
static void UpdateDNDNetworkStatus(NU_IP_STATUS dnd_ip_status);
static NU_IP_STATUS GetDNDNetworkStatus(void);
static SYSTEM_STATUS HandleOAUTHRequestFailure(void);

#ifdef ENABLE_WEBDRIVER
static void SaveTestConnectionMode(VWS_NWM_CONN_STATUS new_status);
static VWS_NWM_CONN_STATUS GetTestConnectionMode(void);
#endif

static NWM_ENTRY f_nwm_ntries[] = {

    E(  E_NWM_INT_ST_NONE,                                      /* state */
        E_NWM_INP_IPADDR_ACQUIRED,                              /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputIPAddressAcquired ),             /* action */

    E(  E_NWM_INT_ST_NONE,                                      /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                 /* action */

    E(  E_NWM_INT_ST_DISCONNECTED,                              /* state */
        E_NWM_INP_IPADDR_ACQUIRED,                              /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputIPAddressAcquired ),             /* action */

    E(  E_NWM_INT_ST_CONNECTED,                                 /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                 /* action */

    E(  E_NWM_INT_ST_DISCONNECTED,                              /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                 /* action */

    E(  E_NWM_INT_ST_CONNECTED,                                 /* state */
        E_NWM_INP_VWS_REQUEST_FAILED,                           /* input */
        E_NWM_INT_ST_TEMP_NW_LOSS,                              /* new state */
        (NWM_ACTION)HandleInputVWSRequestFailure ),             /* action */

    E(  E_NWM_INT_ST_TEMP_NW_LOSS,                              /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                 /* action */

    E(  E_NWM_INT_ST_TEMP_NW_LOSS,                              /* state */
        E_NWM_INP_HOLDDOWN_TIMER_EXPIRED,                       /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputHoldDownTimerExpiry ),           /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                 /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_RECOVERY_HTTP_RESPONSE_SUCCESS,               /* input */
        E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputRecoveryHTTPResponseSuccess ),   /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_RECOVERY_HTTP_RESPONSE_FAILURE,               /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputRecoveryHTTPResponseFailure ),   /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_RANDOM_TIMER_EXPIRED,                         /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputRandomTimerExpiry ),              /* action */

    E(  E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS,             /* state */
        E_NWM_INP_HANDLE_SYNC_CONFIRMED,                        /* input */
        E_NWM_INT_ST_CONNECTED,                                 /* new state */
        (NWM_ACTION)HandleInputSyncConfirmed ),                 /* action */

#ifdef ENABLE_WEBDRIVER
    E(  E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS,             /* state */
        E_NWM_INP_HANDLE_SYNC_CONFIRMED_TEST_STATUS,            /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputSyncConfirmed ),                 /* action */
#endif

    E(  E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS,             /* state */
        E_NWM_INP_VWS_REQUEST_FAILED,                           /* input */
        E_NWM_INT_ST_TEMP_NW_LOSS,                              /* new state */
        (NWM_ACTION)HandleInputVWSRequestFailure ),             /* action */

    E(  E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS,             /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_DISCONNECTED,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                  /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_IPADDR_ACQUIRED,                              /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputIPAddressAcquired ),             /* action */

    E(  E_NWM_INT_ST_TEMP_NW_LOSS,                              /* state */
        E_NWM_INP_USER_RETRY_CONNECTION,                        /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputUserRetryConnection ),           /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_USER_RETRY_CONNECTION,                        /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputUserRetryConnection ),           /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_REQUEST_WAITING_ROOM_STATUS,                  /* input */
        E_NWM_INT_ST_WAITING_ROOM               ,               /* new state */
        (NWM_ACTION)HandleInputRequestWaitingRoomStatus ),      /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_CHECK_CLOUD_SERVER_STATUS,                    /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputCheckCloudServerStatus ),        /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_CHECK_CLOUD_SERVER_STATUS,                    /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputCheckCloudServerStatus ),        /* action */

    E(  E_NWM_INT_ST_CONNECTED,                                 /* state */
        E_NWM_INP_CLOUD_SERVER_BUSY,                            /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputCloudServerBusy ),               /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_CLOUD_SERVER_BUSY,                            /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputCloudServerBusy ),               /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_CLOUD_SERVER_AVAILABLE,                       /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputCloudServerAvailable ),          /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_CLOUD_SERVER_BUSY,                            /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputCloudServerBusy ),               /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_CLOUD_SERVER_AVAILABLE,                       /* input */
        E_NWM_INT_ST_TEMP_NW_LOSS,                              /* new state */
        (NWM_ACTION)HandleInputCloudServerAvailable ),          /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_EXIT_WAITING_ROOM,                            /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputExitWaitingRoom ),               /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_RECOVERY_HTTP_RESPONSE_FAILURE,               /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputRecoveryHTTPResponseFailure ),   /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_RECOVERY_HTTP_RESPONSE_SUCCESS,               /* input */
        E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputRecoveryHTTPResponseSuccess ),   /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_IPADDR_LOST,                                  /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressLost ),                 /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_IPADDR_ACQUIRED,                              /* input */
        E_NWM_INT_ST_WAITING_ROOM,                              /* new state */
        (NWM_ACTION)HandleInputIPAddressAcquired ),             /* action */

    E(  E_NWM_INT_ST_WAITING_ROOM,                              /* state */
        E_NWM_INP_RANDOM_TIMER_EXPIRED,                         /* input */
        E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* new state */
        (NWM_ACTION)HandleInputRandomTimerExpiry ),             /* action */

    E(  E_NWM_INT_ST_TEMP_NW_RECOEVERY_IN_PROGRESS,             /* state */
        E_NWM_INP_OAUTH_REQUEST_FAILURE,                        /* input */
        E_NWM_INT_ST_TEMP_NW_LOSS,                              /* new state */
        (NWM_ACTION)HandleOAUTHRequestFailure ),                /* action */

    E(  E_NWM_INT_ST_CONNECTED,                                 /* state */
        E_NWM_INP_OAUTH_REQUEST_FAILURE,                        /* input */
        E_NWM_INT_ST_TEMP_NW_LOSS,                              /* new state */
        (NWM_ACTION)HandleOAUTHRequestFailure )                 /* action */
};

/*********************************API Exposed to outside the Module*********************************/
/* NWM Thread Creation*/
SYSTEM_STATUS VWS_NWM_Init(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    errno_t safec_status = EOK;

    char thread_name_buffer[VWS_NWM_MAX_CONFIG_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Init())
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_ERROR(("Failed SYSTEMCONFIG_Init!"));
    }
    else if (OK != HTTPCLIENT_Initialise())
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_ERROR(("Failed Http Initialization failed...!!"));
    }
    else if (SYSTEM_STATUS_OK != InitializeConnectionStatus())
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_ERROR(("Failed InitializeConnectionStatus!"));
    }
    else if(SYSTEM_STATUS_OK !=InitializeThreadParameter(&f_nwm_thread, &thread_name_buffer[0]))
    {
         status = VWS_STATUS_FAILED;
         VWSS_LOG_ERROR(("Failed InitializeThreadParameter!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
    {
        VWSS_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR!"));
        status = VWS_STATUS_FAILED;
    }
    else if (VWS_ctxGet(&f_ctx) != VWS_STATUS_OK)
    {
        VWSS_LOG_ERROR(("Failed to get VWS_ctx!"));
        status = VWS_STATUS_FAILED;
    }
    else if (SYSTEMITC_OK != SYSTEMITC_API_CreateEventQueue(&f_nwm_queue_handle))
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_ERROR((" create event queue failed return status %d", status));
    }
    else if(NULL ==(f_nwm_thread.stackbase = VWS_alloc(f_nwm_thread.stacksize)))
    {
        status = VWS_STATUS_FAILED;
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetStack(
                        &f_nwm_thread,
                        f_nwm_thread.stacksize,
                        f_nwm_thread.stackbase))
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_ERROR((" SYSTEMUTIL_THR_SetStack falied status %d", status));
    }
    else if(SYSTEMUTIL_THR_Create(&f_nwm_thread, &thread_name_buffer[0], NWMThread, NULL, f_ctx) != SYSTEMUTIL_STATUS_OK)
    {
        VWSS_LOG_ERROR(("Failed to create NWM thread"));
        status = VWS_STATUS_FAILED;
    }
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    else if( APIGFXKeyEvent_RegisterCacheKeyEventDecider(PreCheckWaitingRoomStatus) != OK)
    {
        VWSS_LOG_ERROR(("Failed to register with GFX to trigger waitingroom request"));
        status = VWS_STATUS_FAILED;
    }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    safec_status = memset_s(f_nwm_sync_clients,
        (sizeof(NWM_SYNCHRONIZATION_CLIENT) * VWS_NWM_MAX_SYNC_CLIENTS),
        0, (sizeof(NWM_SYNCHRONIZATION_CLIENT) * VWS_NWM_MAX_SYNC_CLIENTS));
    safec_status |= memset_s(f_nwm_connection_status_clients,
        (sizeof(NWM_CONNECTION_STATUS_CLIENT) * VWS_NWM_MAX_CONN_STATUS_CLIENTS),
        0, (sizeof(NWM_CONNECTION_STATUS_CLIENT) * VWS_NWM_MAX_CONN_STATUS_CLIENTS));

    if ((safec_status == EOK) && (status == VWS_STATUS_OK))
    {
        f_nwm_obj.current_internal_state = E_NWM_INT_ST_NONE;
        f_nwm_obj.entry = f_nwm_ntries;
        f_nwm_obj.no_of_entry = sizeof(f_nwm_ntries) / sizeof(NWM_ENTRY);

        PostEventToVWSNWMThread(VWS_NWM_EVENT_INIT,NULL,0);
    }
    else
    {
        VWSS_LOG_ERROR(("Failed in memset_s status=0x%08x status=0x%08x ",
            safec_status, status));
        if(f_nwm_thread.stackbase != NULL)
        {
            VWS_free(f_nwm_thread.stackbase);
            f_nwm_thread.stackbase = NULL;
        }
        SYSTEMCONFIG_Term();
        SYSTEMUTIL_THR_Term();
        SYSTEMITC_API_DeleteEventQueue(&f_nwm_queue_handle);
    }

    VWSS_LOG_RETURN(("status=0x%08x", status));
    VWSS_LOG_FN_EXIT(status);

    return status;
}

void VWS_NWM_GetWRMState(BOOLEAN *in_waiting_room, BOOLEAN *bkgd_wrm)
{
    if (in_waiting_room != NULL )
    {
        *in_waiting_room = f_vws_nwm_error.in_waiting_room;
    }

    if (bkgd_wrm != NULL )
    {
        *bkgd_wrm = f_vws_nwm_error.bkgd_wrm;
    }
    return;
}

void VWS_NWM_UpdateDisconnectURL(char *path)
{
    if (path != NULL)
    {
        memset_s(f_vws_nwm_error.urlbuf, sizeof(f_vws_nwm_error.urlbuf), '\0',
            sizeof(f_vws_nwm_error.urlbuf));

        sprintf(f_vws_nwm_error.urlbuf,"%s",path);
        VWSS_LOG_INFO(("updating disconnect url:%s",f_vws_nwm_error.urlbuf));
    }
    return;
}

/* Return the connected/disconnected status of NWM
   Connected return TRUE ,Disconnected return FALSE */
BOOLEAN VWS_NWM_IsConnected(BOOLEAN allow_requests_during_sync)
{
    STATUS status = NOT_OK;
    BOOLEAN is_connected = FALSE;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
    VGDRM_SAC_STATUS_INFO sac_status = {0};
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {'\0'};
    BOOLEAN is_this_wifi = FALSE;
#endif

    VWSS_DECLARE_FN();
    memset_s ((void*)&sac_status, sizeof(VGDRM_SAC_STATUS_INFO),
                   0, (size_t)sizeof(VGDRM_SAC_STATUS_INFO));

    sac_status.sac_error_type = VGDRM_SAC_STATUS_DOWN;
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    if(allow_requests_during_sync == TRUE)
    {
        /* Get the current or active interface name */
        if (OK == GetDefaultIfaceName(iface_name))
        {
            /* Check the interface device is wifi or ethernet */
            WifiIsThisWifiDevice(iface_name, &is_this_wifi);
        }
    }

    /* While in WIFI mode, fail any cloud REF request if user is in wifi context screens or
       wifi is disabled/enabled by user, so that UI will not struck due to diskQuota REF call
       sent to cloud taking more time (10 secs) to get response.
     */
    if (allow_requests_during_sync == TRUE && is_this_wifi &&
        ( ENGAPIWifiIsAutoSwitchDisabled() ||
          (ENGAPIWifiGetPowerMode() == WIFI_POWER_MODE_OFF) ||
          (ENGAPIWifiIsConnected() == FALSE)))
    {
        is_connected = FALSE;
    }
    else
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
    if(f_nwm_connection_status == VWS_NWM_CONN_STATUS_CONNECTED)
    {
        is_connected = TRUE;
    }
    else if(E_NWM_INT_ST_SYNC_CONFIRMATION_IN_PROGRESS == f_nwm_obj.current_internal_state)
    {
        is_connected = allow_requests_during_sync;
    }
    else if(f_nwm_connection_status == VWS_NWM_CONN_STATUS_NONE)/* To handle bootup edge case*/
    {
        status = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &ip_status);
        if((OK == status) &&
           ((NU_IP_EV_IPADDR_ACQUIRED == ip_status) ||
            (NU_IP_EV_IPADDR_RENEWED == ip_status) ||
            (NU_IP_EV_IPADDR_NEW_IP == ip_status) ||
            (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)))
        {
            VGDRM_Support_GetSACStatus(&sac_status);
            VWSS_LOG_INFO(("VWS_NWM_IsConnected:: sac_status %d", sac_status));
            if(sac_status.sac_error_type == VGDRM_SAC_STATUS_OK)
            {
                is_connected = TRUE;
            }
        }
    }
    VWSS_LOG_EVENT(("VWS_NWM_IsConnected is_connected [%d]", is_connected));
    return is_connected;
}

#ifdef ENABLE_WEBDRIVER

/*
    *** Test Code Start ***
    ===!!!WARNING!!!===
    This API should be used only for test purpose
    Set the box state to connected or disconnected
*/
SYSTEM_STATUS VWS_NWM_SetConnectionMode(BOOLEAN connected, BOOLEAN persist)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    VWSS_DECLARE_FN();

    if((f_nwm_obj.current_internal_state != E_NWM_INT_ST_CONNECTED) &&
        (f_nwm_obj.current_internal_state != E_NWM_INT_ST_DISCONNECTED))
    {
        status = SYSTEM_STATUS_NOT_OK;
        VWSS_LOG_ERROR(("Not able to handle requesat in state[%d]",f_nwm_obj.current_internal_state));
     }
    else
    {
        if(connected)
        {
            if(f_nwm_connection_status == VWS_NWM_CONN_STATUS_DISCONNECTED)
            {
                f_persist_test_connection_status = persist;
                HandleNWMInput(E_NWM_INP_IPADDR_ACQUIRED);
            }
        }
        else
        {
            if(f_nwm_connection_status == VWS_NWM_CONN_STATUS_CONNECTED)
            {
                f_persist_test_connection_status = persist;
                HandleNWMInput(E_NWM_INP_IPADDR_LOST);
            }
        }
    }
    return status;
}

/**
 * Saves test connection status in flash.
 */
static void SaveTestConnectionMode(VWS_NWM_CONN_STATUS new_status)
{
    FILE *nwm_file = NULL;
    int err_num = 0;
    char file_path[VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME_LENGTH] = {'\0'};

    VWSS_DECLARE_FN();
    VWSS_LOG_EVENT(("SaveTestConnectionMode new_status %d", new_status));

    snprintf(file_path,(size_t)VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME_LENGTH,"%s",VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME);
    nwm_file = fopen(file_path,"w");
    if(NULL != nwm_file)
    {
        fwrite(&new_status,sizeof(new_status),(size_t)1,nwm_file);
        fflush(nwm_file);
        fclose(nwm_file);
    }
    else
    {
        err_num = errno;
        VWSS_LOG_ERROR(("SaveTestConnectionMode opening %s failed  Error:%d - %s ",file_path,errno,strerror( err_num )));
    }
}

/**
 * reads test connection status stored in flash and deletes the file.
 */
static VWS_NWM_CONN_STATUS GetTestConnectionMode(void)
{
    FILE *nwm_file = NULL;
    int err_num = 0;
    VWS_NWM_CONN_STATUS value = VWS_NWM_CONN_STATUS_NONE;
    char file_path[VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME_LENGTH] = {'\0'};
    VWS_NWM_CONN_STATUS ret_val = VWS_NWM_CONN_STATUS_NONE;

    VWSS_DECLARE_FN();

    snprintf(file_path,(size_t)VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME_LENGTH,"%s",VWS_NWM_TEST_CONNECTION_STATE_FILE_NAME);
    nwm_file = fopen(file_path,"r");

    if(NULL != nwm_file)
    {
        fread(&value,sizeof(value),(size_t)1,nwm_file);
        fclose(nwm_file);
        remove(file_path);
        if (VWS_NWM_CONN_STATUS_DISCONNECTED == value)
        {
            ret_val = value;
        }
    }
    else
    {
        err_num = errno;
        VWSS_LOG_ERROR(("GetTestConnectionMode opening %s failed  Error:%d - %s ",file_path,errno,strerror( err_num )));
    }

    VWSS_LOG_EVENT(("GetTestConnectionMode value %d, ret_val %d",value,ret_val));
    return ret_val;
}

#else

SYSTEM_STATUS VWS_NWM_SetConnectionMode(BOOLEAN connected, BOOLEAN persist)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_ERROR(("This test API 'VWS_NWM_SetConnectionMode' is only available when built with QTWEBDRIVER=on env variable."));

    return SYSTEM_STATUS_NOT_OK;
}

#endif
/*    *** Test Code End *** */

SYSTEM_STATUS VWS_NWM_RegisterSynchronizationCallback(VWSNWMSynchronizationCallback handler, VWS_NWM_SYNCHRONIZATION_HANDLE *client_handle)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint32_t client_arr_index = 0U;
    VWSS_DECLARE_FN();

    if(!handler || !client_handle)
    {
        VWSS_LOG_ERROR(("NULL params passed. client_handle %p, handler %p",client_handle,handler));
    }
    else
    {
        *client_handle = VWS_NWM_INVALID_SYNCHRONIZATION_HANDLE;
        for(; client_arr_index < VWS_NWM_MAX_SYNC_CLIENTS; client_arr_index++)
        {
            if(NWM_SYNCHRONIZATION_STATUS_INVALID == f_nwm_sync_clients[client_arr_index].status)
            {
                f_nwm_sync_clients[client_arr_index].callback = handler;
                f_nwm_sync_clients[client_arr_index].status = NWM_SYNCHRONIZATION_STATUS_NONE;
                *client_handle = client_arr_index;
                status = SYSTEM_STATUS_OK;
                break;
            }
        }
        VWSS_LOG_EVENT(("status 0x%x, client handle : %d",status,*client_handle));
    }

    return status;
}

SYSTEM_STATUS VWS_NWM_SynchronizationConfirmed(VWS_NWM_SYNCHRONIZATION_HANDLE handle)
{
    NWM_SYNC_COMPLETED_PAYLOAD *payload = NULL;

    VWSS_DECLARE_FN();
    if(!VWS_NWM_IS_VALID_SYNC_CLIENT_HANDLE(handle))
    {
        VWSS_LOG_ERROR(("invalid handle passed : %d", handle));
    }
    else
    {
        VWSS_LOG_EVENT(("sending NWM_SYNC_COMPLETED_PAYLOAD for handle : %d",handle));
        payload = (NWM_SYNC_COMPLETED_PAYLOAD *) VWS_alloc(sizeof(NWM_SYNC_COMPLETED_PAYLOAD));
        if(payload)
        {
            payload->client_handle = handle;
            PostEventToVWSNWMThread(VWS_NWM_EVENT_SYNC_CONFIRMATION, payload,
                                        sizeof(NWM_SYNC_COMPLETED_PAYLOAD));
            VWS_free(payload);
        }
    }

    return SYSTEM_STATUS_OK;
}

/* NWM Waiting Room Clients should  register with this function to get
   waiting room status on entry and exit of waiting room. */
STATUS VWS_NWM_RegisterWaitingRoomStatusHandler(VWSNWMWaitingRoomStatusCallback handler)
{
    uint16_t idx;
    STATUS status = ERROR;

    VWSS_DECLARE_FN();

    for(idx = 0; idx < WAITING_ROOM_CLIENTS_MAX; idx++)
    {
        if(f_waiting_room_status_hdl[idx] != NULL)
        {
            continue;
        }
        else
        {
            f_waiting_room_status_hdl[idx] = handler;
            status = OK;
            break;
        }
    }

    return status;
}

/* All NWM clients call this function to register with NWM for connection status.*/
SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler(NWM_CONNECTION_STATUS_CLIENT handler)
{
    VWSS_DECLARE_FN();
    uint8_t idx = 0;
    errno_t safec_status = EOK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    for (; idx < VWS_NWM_MAX_CONN_STATUS_CLIENTS; idx++)
    {
        if (f_nwm_connection_status_clients[idx].callback == NULL)
        {
            safec_status = memset_s(f_nwm_connection_status_clients[idx].client_name,
                sizeof(f_nwm_connection_status_clients[idx].client_name), '\0',
                sizeof(f_nwm_connection_status_clients[idx].client_name));
            if (safec_status == EOK)
            {
                safec_status = strncpy_s(f_nwm_connection_status_clients[idx].client_name,
                    sizeof(f_nwm_connection_status_clients[idx].client_name),
                    handler.client_name, strnlen_s(handler.client_name,
                    (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
                if (safec_status == EOK)
                {
                    f_nwm_connection_status_clients[idx].callback = handler.callback;
                    f_nwm_connection_status_clients[idx].notify_retry_status = handler.notify_retry_status;
                    VWSS_LOG_INFO(("Register connection status, client %d client_name[%s] notify_retry_status %d",
                        idx, f_nwm_connection_status_clients[idx].client_name,
                        f_nwm_connection_status_clients[idx].notify_retry_status));
                    status = SYSTEM_STATUS_OK;
                }
                else
                {
                    VWSS_LOG_ERROR(("Register connection status, failed in strncpy_s, status:0x%08X", safec_status));
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Register connection status, failed in memset_s, status:0x%08X", safec_status));
            }
            break;
        }
    }

    return status;
}

/* TMS call this func to register with NWM to get the Notification  */
SYSTEM_STATUS VWS_NWM_RegisterTMSConnectToCloudNotification(VWSNWMConnectToCloudCallback handler)
{
    VWSS_DECLARE_FN();

    VWSNWMConnectToCloudNotification = handler;

    return (SYSTEM_STATUS_OK);
}


/* This function is called by vwsc for all http response.If the http error code
   needs to be handled by NWM, then its posted to NWM thread. */
void VWS_NWM_HandleHTTPResponseStatus(int http_code,uint16_t ovp_ccpm_errors,char *plugin_version, char *URL, uint16_t ext_be_auth_errors)
{
    NWM_EVENT_HTTP_STATUS_PAYLOAD *http_status_payload = NULL;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWS_NWM_HandleHTTPResponseStatus::Handling:: httpCode %d", http_code));
    if((VWS_NWM_IsHttpServerError(http_code)) && (VWS_NWM_CONN_STATUS_CONNECTED == VWS_NWM_GetConnectionState() ||
                    (VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE == VWS_NWM_GetConnectionState())))
    {
        http_status_payload = (NWM_EVENT_HTTP_STATUS_PAYLOAD *) VWS_alloc(sizeof(NWM_EVENT_HTTP_STATUS_PAYLOAD));
        if(http_status_payload)
        {
            http_status_payload->http_code= http_code;
            http_status_payload->ovp_ccpm_errors = ovp_ccpm_errors;
            http_status_payload->ext_be_auth_errors = ext_be_auth_errors;
            VWSS_LOG_INFO(("VWS_NWM_HandleHTTPResponseStatus::Handling:: ext_be_auth_errors %d", ext_be_auth_errors));

            if(plugin_version && ovp_ccpm_errors == OVP_CCPM_ERROR_PLUGIN_MISMTACH)
            {
                strncpy_s(f_vws_nwm_error.error_detail,CCPM_PLUGIN_VERSION_SIZE, plugin_version, strnlen_s(plugin_version, CCPM_PLUGIN_VERSION_SIZE));
            }
            else if (ovp_ccpm_errors != OVP_CCPM_ERROR_NONE)
            {
                sprintf(f_vws_nwm_error.error_detail,"%s %d","CCPM",ovp_ccpm_errors);
            }
            else
            {
                /* If Other than any error no need to copy detail*/
                memset_s(f_vws_nwm_error.error_detail,CCPM_PLUGIN_VERSION_SIZE,0,CCPM_PLUGIN_VERSION_SIZE);
            }

            if ((URL != NULL) && (f_ctap_connectivity_check == FALSE))
            {
                memset_s(f_vws_nwm_error.urlbuf, sizeof(f_vws_nwm_error.urlbuf), '\0',
                    sizeof(f_vws_nwm_error.urlbuf));

                sprintf(f_vws_nwm_error.urlbuf,"%s",URL);
                VWSS_LOG_INFO(("updating disconnect url:%s",f_vws_nwm_error.urlbuf));

            }
            PostEventToVWSNWMThread(VWS_NWM_EVENT_HTTP_STATUS, http_status_payload,
                                        sizeof(NWM_EVENT_HTTP_STATUS_PAYLOAD));
            VWS_free(http_status_payload);
        }
    }
}


/* VWS HTTP error codes which needs to be handled by the NWM module */
BOOLEAN VWS_NWM_IsHttpServerError(int httpCode)
{
    BOOLEAN ret = FALSE;

    VWSS_DECLARE_FN();

    switch(httpCode)
    {
        case HTTP_STATUS_CODE_100:
        case HTTP_STATUS_CODE_200:
        case HTTP_STATUS_CODE_201:
        case HTTP_STATUS_CODE_204:
        /* In case of redirect URL both 302 and 303 to be supported */
        case HTTP_STATUS_CODE_302:
        case HTTP_STATUS_CODE_303:
            ret = FALSE;
            VWSS_LOG_INFO(("VWS_NWM_HandleHTTPResponseStatus::Success There is NO HTTP ERROR  %d", httpCode));
        break;

        case HTTP_STATUS_TIME_OUT_0:
        default:
            ret = TRUE;
            VWSS_LOG_INFO(("VWS_NWM_HandleHTTPResponseStatus:: ERROR   %d", httpCode));
        break;
    }
    return ret;
}

/* Giving NWM state */
VWS_NWM_CONN_STATUS  VWS_NWM_GetConnectionState(void)
{
    VWS_NWM_CONN_STATUS nwm_connection_state = VWS_NWM_CONN_STATUS_NONE;

    VWSS_DECLARE_FN();

    nwm_connection_state = f_nwm_connection_status;
    VWSS_LOG_INFO(("VWS_NWM_GetConnectionState:: state %d", nwm_connection_state));
    return nwm_connection_state;
}

SYSTEM_STATUS VWS_NWM_SetAppMode(VWS_NWM_CONN_STATUS state)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWS_NWM_SetAppMode to state - [%d]", state));
    if(state == VWS_NWM_CONN_STATUS_CONNECTED)
    {
        CalculateBackOffTime(state);
        HandleConnectionStatusUpdate(state);
    }
    else
    {
        VWSS_LOG_INFO(("VWS_NWM_SetAppMode wrong state passed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    return status;
}

uint32_t VWS_NWM_CheckCTAPAboutStatus(void)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWS_NWM_CheckCTAPAboutStatus: f_ctap_connectivity_httpcode is [%d]", f_ctap_connectivity_code));

    return f_ctap_connectivity_code;
}

void VWS_NWM_UpdateOAUTHStatus(VWSC_NWM_OAUTH_STATUS oauth_status)
{
    if (VWSC_NWM_OAUTH_STATUS_OK == oauth_status)
    {
        /* Reset the existing OAUTH error if any */
        if (VWS_NWM_IS_OAUTH_ERROR_SET)
        {
            f_nwm_discon_reason = 0;
        }
    }
    else
    {
        f_nwm_discon_reason = VWS_NWM_OAUTH_ERROR_BASE_VALUE + oauth_status;

        HandleNWMInput(E_NWM_INP_OAUTH_REQUEST_FAILURE);
    }

    VWSS_LOG_INFO(("VWS_NWM_UpdateOAUTHStatus: f_nwm_discon_reason[%d] http_code[%d] current_internal_state[%d]",
            f_nwm_discon_reason, oauth_status, f_nwm_obj.current_internal_state));
}

/*********************************Function Internal to NWM Module*********************************/
/* Initialize connection status to disconnected if greenfactory image */
static SYSTEM_STATUS InitializeConnectionStatus(void)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_OK;

    if (TRUE == CLIENT_GetGreenFactoryConfig())
    {
        /* Factory image */
        f_nwm_connection_status = VWS_NWM_CONN_STATUS_DISCONNECTED;
    }

#ifdef ENABLE_WEBDRIVER

    /*** Test Code Start ***
     *
     * Reads the test connection status stored in flash before reboot and stores in global variable.
     * The flash file, if present is also deleted.
     *
     * Only disconnected state is used.
    */

    f_test_connection_status = GetTestConnectionMode();

    /*** Test Code End***/

#endif

    return system_status;
}


/* Initialize NWM thread with values given in vws.cfg file */
static SYSTEM_STATUS InitializeThreadParameter(SYSTEMUTIL_THR_Thread_t *thread,
                                                    char *thread_name)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_OK;
    uint32_t            prio;
    uint32_t            stacksize;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t string_length = VWS_NWM_MAX_CONFIG_LENGTH;

    if ((SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile("vws.cfg", &cfg_handle)) && (SYSTEMCONFIG_HANDLE_INVALID != cfg_handle))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_THREAD_NAME,
                          &string_length,
                          thread_name))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_STACKSIZE,
                          &stacksize))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_PRIO,
                          &prio))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        thread->stacksize = ((stacksize >= SYSTEMUTIL_THR_STACK_SIZE_DEFAULT) ?
                                stacksize: SYSTEMUTIL_THR_STACK_SIZE_DEFAULT);
        if(prio <= SYSTEMUTIL_THR_PRIORITY_MAX )
        {
            thread->prio = prio;
        }
        else
        {
            system_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_IPACQ_TIMEOUT,
                           &f_ipacq_timeout))
    {
        f_ipacq_timeout = 0;
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_DELAYED_CONNECTIVITY_CHECK_TIMEOUT,
                           &f_delayed_connectivity_timeout))
    {
        f_delayed_connectivity_timeout = 0;
    }
    VWSS_LOG_INFO(("f_delayed_connectivity_timeout:%d", f_delayed_connectivity_timeout));
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_CTC_TIMEOUT,
                           &f_ctc_timeout))
    {
        f_ctc_timeout = 0;
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_MIN_BOFT,
                           &f_nwm_min_boft))
    {
        f_nwm_min_boft = 0;
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_MAX_BOFT,
                           &f_nwm_max_boft))
    {
        f_nwm_max_boft = 0;
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_SCT_BM,
                           &f_nwm_sct_bm))
    {
        f_nwm_sct_bm = 0;
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_CAPTURE,
                           &f_nwm_capture_flag))
    {
        f_nwm_capture_flag = 0;
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_WRM_CONNECT_TIMEOUT,
                           &f_wrm_connect_timeout))
    {
        f_wrm_connect_timeout = VWS_NWM_DEFAULT_WRM_HTTP_CONNECT_TIMEOUT;
        VWSS_LOG_WARN(("Not configured in cfg, assign default waiting room http connect timeout:%d ",f_wrm_connect_timeout));
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_WRM_TRANSFER_TIMEOUT,
                           &f_wrm_transfer_timeout))
    {
        f_wrm_transfer_timeout = VWS_NWM_DEFAULT_WRM_HTTP_TRANSFER_TIMEOUT;
        VWSS_LOG_WARN(("Not configured in cfg, assign default waiting room http transfer timeout:%d ",f_wrm_transfer_timeout));
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_HTTP_CLIENT_ERROR,
                          &string_length,
                          f_nwm_http_client_error))
    {
        strncpy_s(f_nwm_http_client_error,VWS_NWM_MAX_CONFIG_LENGTH,VWS_NWM_HTTP_CLIENT_ERROR_TEXT,
                                (strnlen_s(VWS_NWM_HTTP_CLIENT_ERROR_TEXT,VWS_NWM_MAX_CONFIG_LENGTH) + 1));
        VWSS_LOG_ERROR(("VWS_NWM VWS_NWM_HTTP_CLIENT_ERROR not defined in configuration file."));
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_HTTP_SERVER_ERROR,
                          &string_length,
                          f_nwm_http_server_error))
    {
        strncpy_s(f_nwm_http_server_error,VWS_NWM_MAX_CONFIG_LENGTH,VWS_NWM_HTTP_SERVER_ERROR_TEXT,
                                (strnlen_s(VWS_NWM_HTTP_SERVER_ERROR_TEXT,VWS_NWM_MAX_CONFIG_LENGTH) + 1));
        VWSS_LOG_ERROR(("VWS_NWM VWS_NWM_HTTP_SERVER_ERROR not defined in configuration file."));
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_SAC_ERROR,
                          &string_length,
                          f_nwm_sac_error))
    {
        strncpy_s(f_nwm_sac_error,VWS_NWM_MAX_CONFIG_LENGTH,VWS_NWM_SAC_ERROR_TEXT,
                                (strnlen_s(VWS_NWM_SAC_ERROR_TEXT,VWS_NWM_MAX_CONFIG_LENGTH) + 1));
        VWSS_LOG_ERROR(("VWS_NWM VWS_NWM_SAC_ERROR not defined in configuration file."));
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_IP_ERROR,
                          &string_length,
                          f_nwm_ip_error))
    {
        strncpy_s(f_nwm_ip_error,VWS_NWM_MAX_CONFIG_LENGTH,VWS_NWM_IP_ERROR_TEXT,
                                (strnlen_s(VWS_NWM_IP_ERROR_TEXT,VWS_NWM_MAX_CONFIG_LENGTH) + 1));
        VWSS_LOG_ERROR(("VWS_NWM VWS_NWM_IP_ERROR not defined in configuration file."));
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          VWS_NWM_CONFIG_SECTION,
                          VWS_NWM_OAUTH_ERROR,
                          &string_length,
                          f_nwm_oauth_error))
    {
        strncpy_s(f_nwm_oauth_error,VWS_NWM_MAX_CONFIG_LENGTH,VWS_NWM_OAUTH_ERROR_TEXT,
                                (strnlen_s(VWS_NWM_OAUTH_ERROR_TEXT,VWS_NWM_MAX_CONFIG_LENGTH) + 1));
        VWSS_LOG_ERROR(("VWS_NWM VWS_NWM_OAUTH_ERROR_TEXT not defined in configuration file."));
    }
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                           VWS_NWM_CONFIG_SECTION,
                           VWS_NWM_CTAP_RETRY_ON_EXT_BE_AUTH_ERR,
                           &f_nwm_ctap_retry_on_ext_be_auth_err))
    {
        f_nwm_ctap_retry_on_ext_be_auth_err = 0;
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(cfg_handle,
                                                        VWS_APPMODE_SWITCH_IN_BGRND_CONFIG_SECTION,
                                                        VWS_APPMODE_SWITCH_IN_BGRND_NAME,
                                                        &f_nwm_config_appmode_switch_in_background))
    {
        f_nwm_config_appmode_switch_in_background = false;
        VWSS_LOG_ERROR(("ERROR in reading %s from vws.cfg, default to %u",
                            "f_nwm_config_appmode_switch_in_background", f_nwm_config_appmode_switch_in_background));
    }

    if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        SYSTEMCONFIG_CloseFile(cfg_handle);
    }

    return system_status;
}

/* NWM Thread */
static void *NWMThread(void *args)
{
    uintptr_t          event;
    char              event_payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    size_t          payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;

    VWSS_DECLARE_FN();

    for(;;)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(&f_nwm_queue_handle, SYSTEMITC_API_PEND_FOREVER)))
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            if (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&f_nwm_queue_handle,
                                                            &event,
                                                            &event_payload[0],
                                                            &payload_size)))
            {
                EventHandler(event,&event_payload[0],payload_size);
            }
            else
            {
                VWSS_LOG_ERROR(("VWS_NWM Read from queue returned an error"));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("VWS_NWM Pend on queue returned an error"));
        }
    }
    return NULL;
}

/* Event Handler for NWM Module */
static void EventHandler(uintptr_t event, void *event_payload, size_t payload_size)
{
    VWSS_DECLARE_FN();

    switch (event)
    {
        case VWS_NWM_EVENT_INIT:
            HandleEventInit();
        break;

        case VWS_NWM_EVENT_CONNECTION_STATUS:
            HandleEventConnStatus(event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_HTTP_STATUS:
            HandleEventHttpStatus((NWM_EVENT_HTTP_STATUS_PAYLOAD*)event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_HOLDDOWN_TIMER_EXPIRED:
            HandleEventHoldDownTimerExpiry(event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_RANDOM_RETRY_TIMER_EXPIRED:
            HandleEventRandomTimerExpiry(event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_WAITING_ROOM_TIMER_EXPIRED:
            HandleEventWaitingRoomTimerExpiry(event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_WAITING_ROOM_HTTP_RESPONSE:
            HandleEventWaitingRoomHTTPResponse((NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD *)event_payload);
        break;

        case VWS_NWM_EVENT_RECOVERY_HTTP_RESPONSE:
            HandleEventRecoveryHTTPResponse((NWM_RECOVERY_HTTP_RESP_PAYLOAD *)event_payload);
        break;

        case VWS_NWM_EVENT_SYNC_CONFIRMATION:
            HandleSyncCompletedResponse((NWM_SYNC_COMPLETED_PAYLOAD *)event_payload);
        break;

        case VWS_NWM_EVENT_SAC_TIMER_EXPIRED:
            HandleEventSacTimerExpiry();
        break;

#ifdef SDLM_NOTIFY_OTA_UPDATE
        case VWS_NWM_EVENT_OTA_UPDATE_STATUS_TIMER_EXPIRED:
            HandleEventOTAUpdateStatusTimerExpiry();
        break;

       case VWS_NWM_EVENT_OTA_UPDATE_STATUS:
           HandleEventOTAUpdateStatus((SDLM_API_OTA_UPDATED_STATUS*)event_payload, payload_size);
       break;
#endif

        case VWS_NWM_EVENT_CONNECTTOCLOUD_TIMER_EXPIRED:
            HandleEventConnectToCloudTimerExpiry();
        break;

        case VWS_NWM_EVENT_LINKTOIPADDRESS_TIMER_EXPIRED:
            HandleEventLinkToIPAddressTimerExpiry();
        break;

        case VWS_NWM_EVENT_SAC_STATUS:
            HandleEventSacStatus((PL_VGDRM_SAC_STATUS*)event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_MEDIAPLAYER_STATUS:
            HandleEventMediaPlayerStatus((NMW_MEDIAPLAYER_STATUS_PAYLOAD*)event_payload, payload_size);
        break;

        case VWS_NWM_EVENT_DND_STATUS:
            HandleEventDNDStatus(event_payload,payload_size);
        break;

        case VWS_NWM_EVENT_USER_RETRY_CONNECTION:
            HandleEventUserRetryConnection();
        break;

        case VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS:
            HandleEventRequestWaitingRoomStatus();
        break;

        case VWS_NWM_EVENT_SEND_WAITING_ROOM_HTTP_REQUEST:
            HandleEventSendWaitingRoomHttpRequest((NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD*)event_payload, payload_size);
        break;

        case VWS_NWM_EVENT_PRE_CHECK_WRM_STATUS:
            HandleEventPreCheckWRMStatus();
        break;

        case VWS_NWM_EVENT_PRE_CHECK_WRM_TIMER_EXPIRED:
            HandleEventPreCheckWRMTimerExpiry();
        break;

        default:
            VWSS_LOG_ERROR(("VWS_NWM Event is not handled event :: %d",event));
            /*do nothing*/
        break;
    }
}

/* HandleEventInit is called during NWM module initilization */
static void HandleEventInit(void)
{
    ULONG cb_handle = 0;
    MEDIAPLAYER_CLIENT_HANDLE mp_cb_handle = 0;

    VWSS_DECLARE_FN();

    if (FALSE == CLIENT_GetGreenFactoryConfig())
    {
        NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, (NU_IP_STATUS_CB)NetworkStatusCallback, &cb_handle);
    }

    ENGAPIMEDIAPLAYERRegisterClient ("NWM", MediaPlayerStatusCallback, &mp_cb_handle);

    if(f_nwm_capture_flag)
    {
        if((0 != mkdir(VWS_NWM_CAPTURE_PATH, VWS_NWM_DIRECTORY_PERMISSION)) && (errno != EEXIST))
        {
           VWSS_LOG_ERROR(("HandleEventInit NWM Directory %s creation failed. Error = %d %s",VWS_NWM_CAPTURE_PATH, errno, strerror(errno)));
        }
        else if( 0 != chmod(VWS_NWM_CAPTURE_PATH, VWS_NWM_CHMOD_PERMISSIONS))
        {
            VWSS_LOG_ERROR(("HandleEventInit NWM Directory %s Permission mode failed. Error = %d %s",VWS_NWM_CAPTURE_PATH, errno, strerror(errno)));
        }
        else
        {
            VWSS_LOG_INFO(("HandleEventInit NWM_CAPTURE is on  f_nwm_capture_flag = %d",f_nwm_capture_flag));
        }
    }
    else
    {
        VWSS_LOG_INFO(("HandleEventInit NWM_CAPTURE is off  f_nwm_capture_flag = %d",f_nwm_capture_flag));
    }
}

/* NWM Handle IP Connectivity status*/
static void HandleEventConnStatus(void *event_payload, uint32_t payload_size)
{
    NMW_CONNECTION_STATUS_PAYLOAD *conn_payload = ((NMW_CONNECTION_STATUS_PAYLOAD*)event_payload);
    VGDRM_SAC_STATUS_INFO sac_status = {0};
    VWSS_DECLARE_FN();

    if(conn_payload != NULL)
    {
        VWSS_LOG_EVENT(("HandleEventConnStatus conn_payload->new_status %d", conn_payload->new_status));

        UpdateDNDNetworkStatus(conn_payload->new_status);

        /* Disable DND mode, if mesh roaming status is being updated by user, so that settings UI screen
          will not get struck for long time (around 10 secs) due to cloud diskQuota call request.*/
        if ((ENGAPIWifiIsMeshRoamingStatusUpdateInProgress() == TRUE))
        {
            EnableDND(FALSE);
        }

        if(FALSE == isDNDEnabled())
        {
            switch (conn_payload->new_status)
            {
                case NU_IP_EV_IPADDR_NEW_STATIC_IP:
                case NU_IP_EV_IPADDR_NEW_IP:
                     StopLinkToIPAddressTimer();
                     memset_s ((void*)&sac_status, sizeof(VGDRM_SAC_STATUS_INFO),
                                        0, (size_t)sizeof(VGDRM_SAC_STATUS_INFO));

                     sac_status.sac_error_type = VGDRM_SAC_STATUS_DOWN;
                     VGDRM_Support_GetSACStatus(&sac_status);
                     if(f_vws_nwm_error.in_waiting_room == FALSE)
                     {
                         VWSS_LOG_INFO(("While not in waiting room, acquired the IP, reset the NWM timer"));
                         StopNWMTimer();
                     }
                     else
                     {
                         VWSS_LOG_INFO(("While in waiting room, acquired the IP, not reset the NWM timer"));
                     }

                     if(sac_status.sac_error_type == VGDRM_SAC_STATUS_OK)
                     {
                         HandleNWMInput(E_NWM_INP_IPADDR_ACQUIRED);
                     }
                     else
                     {
                         HandleSacFailure(sac_status.sac_error_type);
                     }
                break;
/* When Link is UP, wait for few seconds (timeout configuration) to acquire IP address.
  If IP is still not acquired and if we are NOT getting the event NU_IP_EV_IPADDR_ACQ_TIMEOUT,
  then move to disconnect mode on the expiry of the timer.*/
                case NU_IP_EV_IPADDR_OK:
                     StartLinkToIPAddressTimer();
                break;

                case NU_IP_EV_CARRIER_LOST:
                case NU_IP_EV_IPADDR_ACQ_TIMEOUT:
                case NU_IP_EV_IPADDR_NO_DNS:
                case NU_IP_EV_IPADDR_NO_GATEWAY:
                     StopLinkToIPAddressTimer();

                     if (f_vws_nwm_error.in_waiting_room == FALSE)
                     {
                         f_nwm_discon_reason = VWS_NWM_IP_ERROR_BASE_VALUE + conn_payload->new_status;
                         f_nwm_network_err_cache = 0;
                     }
                     else
                     {
                         /* while in waiting room, if there are momentary network issues, cache the error,
                         till exiting waiting room. This is to avoid showing waitingroom OSD with
                         any momentarty network errors(like IP7) */
                         f_nwm_network_err_cache = VWS_NWM_IP_ERROR_BASE_VALUE + conn_payload->new_status;
                     }

                     HandleNWMInput(E_NWM_INP_IPADDR_LOST);
                break;

                default:
                    /*do nothing*/
                    VWSS_LOG_EVENT(("HandleEventConnStatus: Unhandled message[%d]", conn_payload->new_status));
                break;
            }
        }
        else
        {
            VWSS_LOG_EVENT(("HandleEventConnStatus- DND enabled - IP status is on Hold "));
        }
    }
}

/* Currently DND event handler is just a bypass for the Network Connection Status Handler.*/
static void HandleEventDNDStatus(void *event_payload, uint32_t payload_size)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleEventDNDStatus "));

    HandleEventConnStatus(event_payload,payload_size);
}

/* DND - Do Not Disturb  mode for NWM
  enable value- TRUE will enabled DND / FALSE will disable DND.
  If DND mode is enabled then NWM will not take any action for the network failures happening
  during the time. NWM will cache the latest network status and when DND gets disabled
  NWM takes action as per the latest cached IP status */
static void EnableDND(BOOLEAN enable)
{
    NMW_CONNECTION_STATUS_PAYLOAD *payload = NULL;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("EnableDND enable : %d",enable));

    if((f_nwm_dnd_status.dnd_mode != enable) )
    {
        if((TRUE == enable) && (VWS_NWM_CONN_STATUS_CONNECTED == f_nwm_connection_status))
        {
            f_nwm_dnd_status.dnd_mode = enable;
            UpdateDNDNetworkStatus(NU_IP_EV_IPADDR_NEW_IP);
            VWSS_LOG_INFO(("Started DND Mode"));
        }
        else if(FALSE == enable)
        {
            f_nwm_dnd_status.dnd_mode = enable;
            if(NU_IP_EV_IPADDR_NEW_IP != f_nwm_dnd_status.dnd_ip_status)
            {
                payload = (NMW_CONNECTION_STATUS_PAYLOAD *) VWS_alloc(sizeof(NMW_CONNECTION_STATUS_PAYLOAD));
                if(payload)
                {
                    payload->new_status = f_nwm_dnd_status.dnd_ip_status;
                    PostEventToVWSNWMThread(VWS_NWM_EVENT_DND_STATUS, payload, sizeof(NMW_CONNECTION_STATUS_PAYLOAD));
                    VWS_free(payload);
                }
            }
            VWSS_LOG_INFO(("Stopped DND Mode"));
        }
        else
        {
            VWSS_LOG_INFO(("Could Not Enable DND Mode"));
        }
    }
}

static BOOLEAN isDNDEnabled(void)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("isDNDEnabled f_nwm_dnd_status.dnd_mode : %d",f_nwm_dnd_status.dnd_mode));

    return (f_nwm_dnd_status.dnd_mode);
}

static void UpdateDNDNetworkStatus(NU_IP_STATUS dnd_ip_status)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("UpdateDNDNetworkStatus dnd_ip_status : %d",f_nwm_dnd_status.dnd_ip_status));

    if(f_nwm_dnd_status.dnd_ip_status != dnd_ip_status)
    {
        VWSS_LOG_INFO(("UpdateDNDNetworkStatus new dnd_ip_status : %d",dnd_ip_status));
        f_nwm_dnd_status.dnd_ip_status = dnd_ip_status;
    }
}

/* This function returns the latest network status */
static NU_IP_STATUS GetDNDNetworkStatus(void)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("GetDNDNetworkStatus dnd_ip_status : %d",f_nwm_dnd_status.dnd_ip_status));

    return (f_nwm_dnd_status.dnd_ip_status);
}

static void HandleEventMediaPlayerStatus(void *event_payload, uint32_t payload_size)
{
    NMW_MEDIAPLAYER_STATUS_PAYLOAD *nwm_mp_status = ((NMW_MEDIAPLAYER_STATUS_PAYLOAD*)event_payload);
    MEDIAPLAYER_STATE play_state = MEDIAPLAYER_STATE_NONE;
    LONG speed = 0;
    CONTEXT_ID context_id = 0;
    MEDIAPLAYER_STREAMING_INFO streaming_info = {0};

    if(NULL != nwm_mp_status)
    {
        ENGAPIContextGetPrimaryContextID(&context_id);
        ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(context_id, &streaming_info);

        VWSS_LOG_EVENT(("HandleEventMediaPlayerStatus content_type %d event_type %d", streaming_info.content_type, nwm_mp_status->event_type));

        if(MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY == streaming_info.content_type)
        {
            if(MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE == nwm_mp_status->event_type)
            {
                play_state = nwm_mp_status->event_payload.state_change_data.play_state;
                VWSS_LOG_EVENT(("HandleEventMediaPlayerStatus player_state %d", play_state));

                switch(play_state)
                {
                    case MEDIAPLAYER_STATE_PLAY_STARTING:
                    case MEDIAPLAYER_STATE_PLAY_STARTED:
                    case MEDIAPLAYER_STATE_HAS_ENOUGH_DATA:
                    case MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED:
                         EnableDND(TRUE);
                    break;

                    case MEDIAPLAYER_STATE_PLAY_STOPPED:
                    case MEDIAPLAYER_STATE_PLAY_STOPPING:
                    case MEDIAPLAYER_STATE_BUFFERING:
                    case MEDIAPLAYER_STATE_PAUSE:
                    case MEDIAPLAYER_STATE_ERROR:
                        EnableDND(FALSE);
                    break;

                    default:
                        VWSS_LOG_EVENT(("Unhandled Mediaplayer State : %d", play_state));
                        /* Do Nothing*/
                    break;
                }
            }
            else if(MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE == nwm_mp_status->event_type)
            {
                speed = nwm_mp_status->event_payload.speed_change_data.speed;
                VWSS_LOG_EVENT(("HandleEventMediaPlayerStatus Speed %d", speed));
                EnableDND(((0 == speed) ? FALSE : TRUE));
            }
        }
        else if((MEDIAPLAYER_CONTENT_TYPE_LIVE == streaming_info.content_type) ||
                (MEDIAPLAYER_CONTENT_TYPE_HDDPLAY == streaming_info.content_type))
        {
            if(MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE == nwm_mp_status->event_type)
            {
                play_state = nwm_mp_status->event_payload.state_change_data.play_state;
                VWSS_LOG_EVENT(("HandleEventMediaPlayerStatus player_state %d", play_state));
                switch(play_state)
                {
                    case MEDIAPLAYER_STATE_PLAY_STARTING:
                    case MEDIAPLAYER_STATE_PLAY_STARTED:
                    case MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED:
                         EnableDND(FALSE);
                    break;

                    default:
                        VWSS_LOG_EVENT(("Unhandled Mediaplayer State : %d", play_state));
                        /* Do Nothing*/
                    break;
                }
            }
        }
    }
}

/*  UpdateDNDOnNetworkRecovery:
    Before Moving to connected mode, check if VOD playback is in progress.
    If VOD play is in progress then enable DND here as we may not get a new Media Player(MP) status
    as there is not state change in MP. This case can happen if UX query failure happens during VOD playback  */
static void UpdateDNDOnNetworkRecovery(void)
{
    CONTEXT_ID context_id;
    MEDIAPLAYER_STREAMING_INFO streaming_info = {0};

    if(VWS_NWM_CONN_STATUS_CONNECTED == f_nwm_connection_status)
    {
        ENGAPIContextGetPrimaryContextID(&context_id);
        ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(context_id, &streaming_info);
        VWSS_LOG_EVENT(("UpdateDNDOnNetworkRecovery Content Type: %lu  Play State: %d",streaming_info.content_type, streaming_info.play_state));

        if(MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY == streaming_info.content_type)
        {
            switch(streaming_info.play_state)
            {
                case MEDIAPLAYER_STATE_PLAY_STARTING:
                case MEDIAPLAYER_STATE_PLAY_STARTED:
                case MEDIAPLAYER_STATE_HAS_ENOUGH_DATA:
                case MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED:
                     EnableDND(TRUE);
                break;

                default:
                    VWSS_LOG_EVENT(("Unhandled Mediaplayer Play State : %d", streaming_info.play_state));
                    /* Do Nothing*/
                break;
            }
        }
    }
    else
    {
        VWSS_LOG_EVENT(("UpdateDNDOnNetworkRecovery Failed due to disconnected status."));
    }
}

/* NWM handle the timer expiry event to initiate recovery request */
static void HandleEventHoldDownTimerExpiry(void *payload, uint32_t payload_size)
{
    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventHoldDownTimerExpiry"));

    HandleNWMInput(E_NWM_INP_HOLDDOWN_TIMER_EXPIRED);
}

/* NWM handle the timer expiry event to initiate recovery request */
static void HandleEventRandomTimerExpiry(void *payload, uint32_t payload_size)
{
    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventRandomTimerExpiry"));

    HandleNWMInput(E_NWM_INP_RANDOM_TIMER_EXPIRED);
}

static void HandleEventWaitingRoomTimerExpiry(void * payload,uint32_t payload_size)
{
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
    BOOLEAN notify_only_retry_clients = TRUE;
    BOOLEAN in_bkgd_wrm = f_vws_nwm_error.bkgd_wrm;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventWaitingRoomTimerExpiry"));

    /*Check the latest network IP status, if its valid trigger waiting room check else wait for IP to acquire*/
    ip_status = GetDNDNetworkStatus();
    if(ip_status == NU_IP_EV_IPADDR_NEW_IP)
    {
        HandleNWMInput(E_NWM_INP_CHECK_CLOUD_SERVER_STATUS);
    }
    else
    {
        VWSS_LOG_INFO(("Exiting Waiting Room, due to network issue IP status %d", ip_status));
        /* IP loss event during waiting room state, notify new error and exit waiting room state */
        ExitWaitingRoomAndNotify();
        if ((f_fgnd_wrm_status_check == TRUE) || (in_bkgd_wrm == TRUE) ||
            (f_nwm_prev_discon_reason != f_nwm_discon_reason) )
        {
            /*Notify the updated disconnect failure reason to NWM clients*/
            UpdateDisconnectionReason();
            NotifyNwmConnectionInfo(notify_only_retry_clients);
        }

        if (f_precheck_wrm_status == TRUE)
        {
            VWSS_LOG_INFO(("IP lost on WRM timer expiry, cleanup precheck waiting room status check pending"));
            HandleEventPreCheckWRMTimerExpiry();
        }
    }

}

static void HandleEventSacTimerExpiry(void)
{
    VGDRM_SAC_STATUS_INFO sac_status = {0};

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventSacTimerExpiry"));

    memset_s ((void*)&sac_status, sizeof(VGDRM_SAC_STATUS_INFO),
                       0, (size_t)sizeof(VGDRM_SAC_STATUS_INFO));

    sac_status.sac_error_type = VGDRM_SAC_STATUS_DOWN;

    VGDRM_Support_GetSACStatus(&sac_status);
    if(sac_status.sac_error_type == VGDRM_SAC_STATUS_OK)
    {
        HandleNWMInput(E_NWM_INP_IPADDR_ACQUIRED);
    }
    else
    {
        if(f_nwm_obj.current_internal_state == E_NWM_INT_ST_NONE)
        {
            VWSS_LOG_INFO(("HandleEventSacTimerExpiry  moving::E_NWM_INT_ST_NONE to E_NWM_INP_IPADDR_LOST"));
            HandleNWMInput(E_NWM_INP_IPADDR_LOST);
        }
        StartSacRetryTimer();
    }
}

static void HandleEventSacStatus(PL_VGDRM_SAC_STATUS *sac_payload, uint32_t payload_size)
{
    int swdl_bootstrap_random_delay = 0;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventSacStatus"));

    StopNWMTimer();

    if(NULL != sac_payload)
    {
        VWSS_LOG_EVENT(("HandleEventSacStatus: SAC Status [ %d ]",sac_payload->sac_status.sac_error_type));
        if(sac_payload->sac_status.sac_error_type == VGDRM_SAC_STATUS_OK)
        {
            /* if payload and no error in sac notification than send random delay to sdlm client */
            if(f_is_booting)
            {
                /*Get the randomization duration for sw download bootstrap */
                if(OK != ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_BOOTSTRAP_DELAY_NOTIFICATION, &swdl_bootstrap_random_delay))
                {
                    /*if ENGINAPI is failed than assign default delay*/
                    swdl_bootstrap_random_delay = (ULONG)(1000 *(rand() % (DEFAULT_SAC_BOOTSTRAP_DELAY)));
                }
                f_is_booting = FALSE;
            }
            /* inform sac success to SDLM_CLIENT*/
            VWSS_LOG_EVENT(("HandleEventSacStatus inform sac success to SDLM_CLIENT delay %d  SAC staus = %d ", swdl_bootstrap_random_delay, SDLM_VGDRM_SAC_STATUS_OK));
            SDLM_API_Update_Sac_Status(SDLM_VGDRM_SAC_STATUS_OK, swdl_bootstrap_random_delay);
            /* After SAC success, set ctap connectivity to server error untill ctap/about response */
            f_ctap_connectivity_code = VWS_NWM_HTTP_SERVER_ERROR_BASE_VALUE;
            HandleNWMInput(E_NWM_INP_IPADDR_ACQUIRED);
        }
        else
        {
            HandleSacFailure(sac_payload->sac_status.sac_error_type);
        }
    }
}

#ifdef SDLM_NOTIFY_OTA_UPDATE
static void HandleEventOTAUpdateStatusTimerExpiry(void)
{
    SDLM_API_OTA_UPDATED_STATUS ota_update_status = SDLM_API_OTA_UPDATED_STATUS_UNKNOWN;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventOTAUpdateStatusTimerExpiry"));

    SDLM_API_GetOTA_Updated_Status(&ota_update_status);
    if(ota_update_status == SDLM_API_OTA_UPDATED_STATUS_SUCCESS)
    {
        StopOTAUpdateStatusTimer();
        HandleNWMInput(E_NWM_INP_IPADDR_ACQUIRED);
    }
    else
    {
        if(f_nwm_obj.current_internal_state == E_NWM_INT_ST_NONE)
        {
            VWSS_LOG_INFO(("HandleEventOTAUpdateStatusTimerExpiry  moving::E_NWM_INT_ST_NONE to E_NWM_INP_IPADDR_LOST"));
            HandleNWMInput(E_NWM_INP_IPADDR_LOST);
        }
        StartOTAUpdateStatusRetryTimer();
    }
}

static void HandleEventOTAUpdateStatus(SDLM_API_OTA_UPDATED_STATUS *ota_update_status, uint32_t payload_size)
{
    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventOTAUpdateStatus"));
    VGDRM_SAC_STATUS_INFO sac_status = {0};

    memset_s ((void*)&sac_status, sizeof(VGDRM_SAC_STATUS_INFO),
            0, (size_t)sizeof(VGDRM_SAC_STATUS_INFO));

    StopOTAUpdateStatusTimer();

    if(ota_update_status != NULL ){
        VWSS_LOG_EVENT(("HandleEventOTAUpdateStatus: [ %d ]",*ota_update_status));
        if(*ota_update_status == SDLM_API_OTA_UPDATED_STATUS_SUCCESS)
        {
            VGDRM_Support_GetSACStatus(&sac_status);
            VWSS_LOG_INFO(("HandleEventOTAUpdateStatus:: sac_status %d", sac_status));
            if(sac_status.sac_error_type == VGDRM_SAC_STATUS_OK)
            {
                HandleNWMInput(E_NWM_INP_IPADDR_ACQUIRED);
            }
        }
    }
}


static void HandleOTAUpdateStatusFailure(SDLM_API_OTA_UPDATED_STATUS ota_update_status)
{
    VWSS_DECLARE_FN();

    f_nwm_discon_reason = VWS_NWM_OTA_UPDATE_ERROR_BASE_VALUE + ota_update_status;

    VWSS_LOG_INFO(("HandleOTAUpdateStatusFailure StartOTAUpdateStatusRetryTimer f_nwm_discon_reason = %d ",f_nwm_discon_reason));

    StartOTAUpdateStatusRetryTimer();
}

static SYSTEM_STATUS StartOTAUpdateStatusTimer(uint32_t delay , API_TIMER_CALLBACK timer_callback)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if (delay)
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)delay, NULL, timer_callback, (ULONG *)&f_ota_timer_id);
        if (OK == status)
        {
            status = VWS_STATUS_OK;
            VWSS_LOG_EVENT(("StartOTAUpdateStatusTimer f_ota_timer_id [%u] wait_time = %d", f_ota_timer_id, delay));
        }
        else
        {
            VWSS_LOG_ERROR(("StartOTAUpdateStatusTimer failed status = %d ", status));
        }
    }

    return status;
}

/* Clearing the timer, if exists */
static SYSTEM_STATUS StopOTAUpdateStatusTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if (API_TIMER_ID_INVALID != f_ota_timer_id)
    {
        status = (SYSTEM_STATUS)APIClearTimerCallback((ULONG)f_ota_timer_id);
        f_ota_timer_id = API_TIMER_ID_INVALID;
    }

    return status;
}

static void StartOTAUpdateStatusRetryTimer(void)
{
    uint32_t        delay = 0;

    VWSS_DECLARE_FN();

    delay = GetOTAUpdateStatusTimerDelay();
    StartOTAUpdateStatusTimer(delay, OTAUpdateStatusRetryTimerCallback);

    VWSS_LOG_INFO(("GetOTAUpdateStatusRetryTimer::delay[%d]",delay));
}

static uint32_t GetOTAUpdateStatusTimerDelay(void)
{
    uint32_t delay = 1000;

    VWSS_DECLARE_FN();

    delay = ( VWS_NWM_MIN_OTA_UPDATE_TIME + (((uint32_t)rand()) % ( VWS_NWM_MAX_OTA_UPDATE_TIME)));

    VWSS_LOG_INFO(("GetOTAUpdateStatusTimerDelay::delay[%d]",delay));

    return (delay * 1000);
}

static void OTAUpdateStatusRetryTimerCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("OTAUpdateStatusRetryTimerCallback"));

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_OTA_UPDATE_STATUS_TIMER_EXPIRED, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("Post VWS_NWM_EVENT_OTA_UPDATE_STATUS_TIMER_EXPIRED EventToVWSNWMThread status = %d ", status));
    }
}


#endif


/* NWM handler for ConnectToCloud Notification */
static void HandleEventConnectToCloudTimerExpiry(void)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleEventConnectToCloudTimerExpiry"));

    if(NULL != VWSNWMConnectToCloudNotification)
    {
        if(VWS_NWM_CONN_STATUS_DISCONNECTED == f_nwm_connection_status)
        {
            VWSNWMConnectToCloudNotification();
            StartConnectToCloudTimer();
        }
    }
}

/* while entering into waitingroom due to precheck waitingroom status, used to
   introduce a delay before invoking the graphics API to release the cached IR key*/
static SYSTEM_STATUS StartWaitingRoomPreCheckTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if(f_wrm_timeout)
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)(f_wrm_timeout),
            NULL, PreCheckWRMTimerCallback, (ULONG *)&f_wrm_timer_id);
        if (OK == status)
        {
            status = VWS_STATUS_OK;
            VWSS_LOG_EVENT(("StartWaitingRoomPreCheckTimer f_wrm_timer_id [%u] wait_time = %d Milli Seconds", f_wrm_timer_id, f_wrm_timeout));
        }
        else
        {
            VWSS_LOG_ERROR(("StartWaitingRoomPreCheckTimer failed status = %d ", status));
        }
    }

    return status;

}

/*used to POST VWS_NWM_EVENT_PRE_CHECK_WRM_TIMER_EXPIRED event to NWM */
static void PreCheckWRMTimerCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("PreCheckWRMTimerCallback"));

    status = PostEventToVWSNWMThread((uintptr_t)VWS_NWM_EVENT_PRE_CHECK_WRM_TIMER_EXPIRED, NULL, (size_t)0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("Failed in Post VWS_NWM_EVENT_PRE_CHECK_WRM_TIMER_EXPIRED EventToVWSNWMThread status = %d ", status));
    }
}


/* used to invoke Graphics API, to release the cached key during precheck waitingroom request*/
static void HandleEventPreCheckWRMTimerExpiry(void)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleEventPreCheckWRMTimerExpiry"));
    if(f_precheck_wrm_status == TRUE)
    {
        APIGFXKeyEvent_SendCachedKeyEvent();
        f_precheck_wrm_status = FALSE;
    }
    else
    {
        VWSS_LOG_ERROR(("Error NOT calling APIGFXKeyEvent_SendCachedKeyEvent as precheck_waiting_room_status: FALSE"));
    }

}
/* used to find waitingroom end point available from CSDS response */
static BOOLEAN IsWaitingRoomUrlAvailable(void)
{
    BOOLEAN waiting_room_url_available = FALSE;

#ifdef CSDS_SUPPORT_ENABLED
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    CSDS_SERVICE_DETAILS    sgw_details = {0};

    sgw_details.service_url[0] = '\0';
    sgw_details.url_size = CSDS_MAX_URL_LENGTH;

    csds_status = CSDSC_Get_Url(CSDSC_SERVICE_TYPE_WAITING_ROOM, &sgw_details);

    if ((csds_status == CSDSC_STATUS_OK) && (strnlen_s(sgw_details.service_url, (size_t)CSDS_MAX_URL_LENGTH) > 0 ))
    {
        waiting_room_url_available = TRUE;
    }
#endif

    return waiting_room_url_available;
}

/*used to precheck waitingroom status - This function is registered as a callback
  with graphics, to be invoked on specific scenarios like standby out. */
static BOOLEAN PreCheckWaitingRoomStatus(void)
{
    BOOLEAN ret = FALSE;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    BOOLEAN waiting_room_url_available = FALSE;

    VWSS_DECLARE_FN();

    do
    {
        /* Allow waiting room pre check, in connected state or disconnected waiting room state only */
        if ( (VWS_NWM_CONN_STATUS_CONNECTED != VWS_NWM_GetConnectionState()) &&
             (f_vws_nwm_error.in_waiting_room == FALSE))
        {
            VWSS_LOG_ERROR(("In normal disconnected case, not possible to check waiting room status"));
            break;
        }

        VWSS_LOG_INFO(("current waiting room precheck status:%d", f_precheck_wrm_status));

        if (f_precheck_wrm_status == TRUE)
        {
            VWSS_LOG_ERROR(("Already requested to precheck waiting room status, why another request?"));
            break;
        }

        waiting_room_url_available = IsWaitingRoomUrlAvailable();

        if(waiting_room_url_available == FALSE)
        {
            VWSS_LOG_ERROR(("No Waiting Room URL from CSDS"));
            break;
        }

        status = PostEventToVWSNWMThread((uintptr_t)VWS_NWM_EVENT_PRE_CHECK_WRM_STATUS, NULL, (size_t)0);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("Failed to Post VWS_NWM_EVENT_PRE_CHECK_WRM_STATUS EventToVWSNWMThread status = %d ", status));
            break;
        }
        ret = TRUE;
    }while(0);
    return ret;
}

/*Handler to process precheck waitingroom event*/
static void HandleEventPreCheckWRMStatus(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();

    do
    {
        VWSS_LOG_INFO(("current waiting room precheck status:%d", f_precheck_wrm_status));

        if (f_vws_nwm_error.in_waiting_room == TRUE)
        {
            status = HandleNWMInput(E_NWM_INP_REQUEST_WAITING_ROOM_STATUS);
        }
        else
        {
            status = CheckCloudServerStatus(NULL);
        }

        if(VWS_STATUS_OK != status)
        {
            VWSS_LOG_INFO(("Error in CheckCloudServerStatus"));
            APIGFXKeyEvent_SendCachedKeyEvent();
            break;
        }

        VWSS_LOG_INFO(("Requesting CheckCloudServerStatus success"));
        f_precheck_wrm_status = TRUE;
    }while(0);

}


/* NWM handler for LinkToIPAddress Timer Expiry */
static void HandleEventLinkToIPAddressTimerExpiry(void)
{
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleEventLinkToIPAddressTimerExpiry"));

    StopLinkToIPAddressTimer();
    /* Just to handle the edge case check the IP status before going to disconnect mode */
    status = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &ip_status);
    if(!((OK == status) &&
       ((NU_IP_EV_IPADDR_NEW_IP == ip_status) ||
        (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status))))
    {
        f_nwm_discon_reason = VWS_NWM_IP_ERROR_BASE_VALUE + NU_IP_EV_IPADDR_ACQ_TIMEOUT;
        HandleNWMInput(E_NWM_INP_IPADDR_LOST);
    }
}

/* NWM handler to register that UI is interested in Waiting Room status */
static void HandleEventRequestWaitingRoomStatus(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_FAILED;
    BOOLEAN notify_only_retry_clients = TRUE;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleEventRequestWaitingRoomStatus with fgdn_wrm_status_check %d ", f_fgnd_wrm_status_check));
    do
    {
        if (f_fgnd_wrm_status_check == TRUE)
        {
            VWSS_LOG_ERROR((" Already requested for waiting room status , ignore the request"));
            break;
        }
        ret_status = HandleNWMInput(E_NWM_INP_REQUEST_WAITING_ROOM_STATUS);

        if ( VWS_STATUS_OK != ret_status )
        {
            if (VWS_NWM_IS_SAC_ERROR_SET)
            {
                VWSS_LOG_ERROR((" NWM Not able to process waiting room status request, sending notifiaction immediately to recover QML state"));
                UpdateDisconnectionReason();
                NotifyNwmConnectionInfo(notify_only_retry_clients);
            }
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
            else if (ENGAPIWifiIsAutoSwitchInProgress() == TRUE)
            {
                VWSS_LOG_ERROR((" NWM Not able to process waiting room status request, WifiAutoSwitchInProgress sending notifiaction immediately to recover QML state"));
                UpdateDisconnectionReason();
                NotifyNwmConnectionInfo(notify_only_retry_clients);
            }
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
            else
            {
                VWSS_LOG_ERROR((" NWM Not able to process waiting room status request, notify on next connectivity response to recover QML state"));
                f_fgnd_wrm_status_check = TRUE;
            }
        }

    } while (0);

}

/*NWM handler to send waitingroom http request, used by VWSC on UX request failure*/
static void HandleEventSendWaitingRoomHttpRequest(NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD *payload, int32_t payload_size)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    do
    {
        if (payload == NULL)
        {
            VWSS_LOG_ERROR(("Error, Received NULL payload param"));
            break;
        }

        VWSS_LOG_INFO(("HandleEventSendWaitingRoomHttpRequest with user_data %p http_code %d ",payload->user_data, payload->http_code));

        if (f_vws_nwm_error.in_waiting_room == TRUE)
        {
            VWSS_LOG_INFO(("Already in waiting room state, close the connection"));
            ret_status = VWSC_UHE_ReleaseVWSConnection((VWSC_Connection_t*)payload->user_data, payload->http_code);
            if (ret_status != VWS_STATUS_OK)
            {
                VWSS_LOG_ERROR(("Failed in VWSC_UHE_ReleaseVWSConnection status %d", ret_status));
            }
            break;
        }

        /*send waiting room status request */
        ret_status = CheckCloudServerStatus(payload->user_data);

        if (ret_status == VWS_STATUS_FAILED)
        {
            VWSS_LOG_ERROR(("Not able to send waiting room http request, proceed with retry"));
            ret_status = VWSC_UHE_SendRetryEventToSGTask((VWSC_Connection_t*)payload->user_data);

            if (ret_status != VWS_STATUS_OK)
            {
                VWSS_LOG_ERROR(("Failed in VWSC_UHE_SendRetryEventToSGTask status %d", ret_status));
            }
            break;
        }

        f_nwm_discon_reason = (int32_t) payload->http_code;

        if ((payload->url_path != NULL) && (f_ctap_connectivity_check == FALSE))
        {
            memset_s(f_vws_nwm_error.urlbuf, sizeof(f_vws_nwm_error.urlbuf), '\0',
                sizeof(f_vws_nwm_error.urlbuf));

            sprintf(f_vws_nwm_error.urlbuf,"%s",payload->url_path);
            VWSS_LOG_INFO(("updating disconnect url:%s",f_vws_nwm_error.urlbuf));
        }

        if(payload->bkgd_wrm_check == TRUE)
        {
            VWSS_LOG_INFO(("Triggered BKGDWRM check"));
            f_bkgd_wrm_status_check = TRUE;
        }

    }while(0);

}

/* NWM handler for User Retry request to check cloud connectivity*/
static void HandleEventUserRetryConnection(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_FAILED;
    BOOLEAN notify_only_retry_clients = TRUE;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleEventUserRetryConnection with user_retry %d ", f_user_retry));
    do
    {
        if (f_user_retry == TRUE)
        {
            VWSS_LOG_ERROR((" NWM user retry connection request already inprogress, ignore the request"));
            break;
        }
        ret_status = HandleNWMInput(E_NWM_INP_USER_RETRY_CONNECTION);

        if ( VWS_STATUS_OK != ret_status )
        {
            VWSS_LOG_ERROR((" NWM Not able to process the request, sending notifiaction immediately to recover QML state"));
            UpdateDisconnectionReason();
            NotifyNwmConnectionInfo(notify_only_retry_clients);
        }

    } while (0);
}


/* NWM Handle the VWS request failure cases */
static void HandleEventHttpStatus(NWM_EVENT_HTTP_STATUS_PAYLOAD *http_status_payload,uint32_t payload_size)
{
    NU_IP_STATUS dnd_nw_status = NU_IP_STATUS_UNKNOWN;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleEventHttpStatus"));

    if(http_status_payload != NULL)
    {
        f_nwm_discon_reason = http_status_payload->http_code;
        f_ovp_ccpm_errors = http_status_payload->ovp_ccpm_errors;
        f_ext_be_auth_errors = http_status_payload->ext_be_auth_errors;

        VWSS_LOG_INFO(("HandleEventHttpStatus f_ovp_ccpm_errors :: %d , f_ext_be_auth_errors ::%d ",http_status_payload->ovp_ccpm_errors,http_status_payload->ext_be_auth_errors));

        if(isDNDEnabled())
        {
            dnd_nw_status = GetDNDNetworkStatus();
            EnableDND(FALSE);
            if(NU_IP_EV_IPADDR_NEW_IP == dnd_nw_status)
            {
                HandleNWMInput(E_NWM_INP_VWS_REQUEST_FAILED);
            }
        }
        else
        {
            HandleNWMInput(E_NWM_INP_VWS_REQUEST_FAILED);
        }
    }
}

static void HandleSacFailure(VGDRM_SAC_STATUS sac_error_type)
{
    VWSS_DECLARE_FN();

    f_nwm_discon_reason = VWS_NWM_SAC_ERROR_BASE_VALUE + sac_error_type;

    /* In function HandleEventConnStatus(): After IP acquisition, ctap/about will be called only when SAC status is ok. So updating ctap/about connectivity status code here */
    f_ctap_connectivity_code = VWS_NWM_SAC_ERROR_BASE_VALUE;

    VWSS_LOG_INFO(("HandleSacFailure StartSacRetryTimer f_nwm_discon_reason = %d ",f_nwm_discon_reason));

    StartSacRetryTimer();
}


/* To handle VWS request failures, NWM starts timer to initiate recovery request */
static SYSTEM_STATUS StartNWMTimer(uint32_t delay , API_TIMER_CALLBACK timer_callback)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if (delay)
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)delay, NULL, timer_callback, (ULONG *)&f_nwm_timer_id);
        if (OK == status)
        {
            status = VWS_STATUS_OK;
            VWSS_LOG_EVENT(("StartRetryTimer f_nwm_timer_id [%u] wait_time = %d", f_nwm_timer_id, delay));
        }
        else
        {
            VWSS_LOG_ERROR(("StartRetryTimer failed status = %d ", status));
        }
    }

    return status;
}


/* Clearing the timer, if exists */
static SYSTEM_STATUS StopNWMTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if (API_TIMER_ID_INVALID != f_nwm_timer_id)
    {
        status = (SYSTEM_STATUS)APIClearTimerCallback((ULONG)f_nwm_timer_id);
        f_nwm_timer_id = API_TIMER_ID_INVALID;
        f_vws_nwm_error.retry_timeout = 0;
    }

    return status;
}
/* If linkup event happens, just wait for some time to get the IP Address.
   If IP address is not acquired within the timeout period, then NWM will move to disconnect mode*/
static SYSTEM_STATUS StartLinkToIPAddressTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if(f_ipacq_timeout)
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)(f_ipacq_timeout*1000), NULL, LinkToIPAddressTimerCallback, (ULONG *)&f_ipacq_timer_id);
        if (OK == status)
        {
            status = VWS_STATUS_OK;
            VWSS_LOG_EVENT(("StartLinkToIPAddressTimer f_ipacq_timer_id [%u] wait_time = %d Seconds", f_ipacq_timer_id, f_ipacq_timeout));
        }
        else
        {
            VWSS_LOG_ERROR(("StartLinkToIPAddressTimer failed status = %d ", status));
        }
    }
    else
    {
        /* If f_ipacq_timeout is ZERO, then move to TLC mode immediately.*/
        HandleEventLinkToIPAddressTimerExpiry();
    }

    return status;
}

/* If exists, stop the StartLinkToIPAddressTimer when IP address is acquired */
static SYSTEM_STATUS StopLinkToIPAddressTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if (API_TIMER_ID_INVALID != f_ipacq_timer_id)
    {
        status = (SYSTEM_STATUS)APIClearTimerCallback((ULONG)f_ipacq_timer_id);
        f_ipacq_timer_id = API_TIMER_ID_INVALID;
    }

    return status;
}


/* The ConnectToCloudTimer timer is to remind user to move to connected mode for better viewing experience
   The timer start once the box goes to disconnected mode and stops when it moves to
   connected mode. On timer expiry a notification will be sent to application reminding
   the user to try connected mode. The timer duration is configurable value VWS_NWM_CTC_TIMEOUT */
static SYSTEM_STATUS StartConnectToCloudTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if(f_ctc_timeout)
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)(f_ctc_timeout*1000), NULL, ConnectToCloudTimerCallback, (ULONG *)&f_ctc_timer_id);
        if (OK == status)
        {
            status = VWS_STATUS_OK;
            VWSS_LOG_EVENT(("StartConnectToCloudTimer f_ctc_timer_id [%u] wait_time = %d Seconds", f_ctc_timer_id, f_ctc_timeout));
        }
        else
        {
            VWSS_LOG_ERROR(("StartConnectToCloudTimer failed status = %d ", status));
        }
    }

    return status;
}

/* If exists, stop the ConnectToCloudTimer while moving to connected mode */
static SYSTEM_STATUS StopConnectToCloudTimer(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if (API_TIMER_ID_INVALID != f_ctc_timer_id)
    {
        status = (SYSTEM_STATUS)APIClearTimerCallback((ULONG)f_ctc_timer_id);
        f_ctc_timer_id = API_TIMER_ID_INVALID;
    }

    return status;
}

static void CalculateHoldDownTimer(void)
{
    VWSS_DECLARE_FN();

    if( f_ovp_ccpm_errors == OVP_CCPM_ERROR_NONE && f_ext_be_auth_errors == EXT_BE_AUTH_ERROR_NONE)
    {
        f_vws_nwm_error.retry_timeout = (GetHoldDownTimerDelay() + GetBackOffTime() + GetRandomTimerDelay());
    }
    else
    {
        VWSS_LOG_INFO(("CalculateHoldDownTimer Not Retrying ctap/about :: It could be due to CCPM:%d or BOOTSTRAP:%d error", f_ovp_ccpm_errors, f_ext_be_auth_errors));
    }

    if ((f_ext_be_auth_errors == EXT_BE_AUTH_SERVER_UNAVAILABLE_ERROR) && (f_nwm_ctap_retry_on_ext_be_auth_err))
    {
        /* Convert the duration in seconds to milliseconds for use in Timers */
        f_vws_nwm_error.retry_timeout = f_vws_nwm_error.retry_timeout + (f_nwm_ctap_retry_on_ext_be_auth_err * 1000);
    }

    VWSS_LOG_INFO(("CalculateHoldDownTimer with delay[%d]", f_vws_nwm_error.retry_timeout));
}

static void CalculateRandomRetryTimer(void)
{
    VWSS_DECLARE_FN();
    f_vws_nwm_error.retry_timeout = GetRandomTimerDelay();
    VWSS_LOG_INFO(("CalculateRandomRetryTimer with delay[%d]", f_vws_nwm_error.retry_timeout));
}

static void StartHoldDownTimer(void)
{
    uint32_t        delay = 0;
    VWSS_DECLARE_FN();

    /*Additional delay added to adjust the communication delay between NWM to UI
      & back from UI to NWM through VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS */
    delay = f_vws_nwm_error.retry_timeout + VWS_NWM_OFFSET_COMMUNICATION_DELAY;
    StartNWMTimer(delay, HoldDownTimerExpiryCallback);

    VWSS_LOG_INFO(("StartHoldDownTimer HoldDownTime with delay[%d]", delay));
}

static void StartRandomRetryTimer(void)
{
    uint32_t        delay = 0;
    VWSS_DECLARE_FN();

    /*Additional delay added to adjust the communication delay between NWM to UI
      & back from UI to NWM through VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS */
    delay = f_vws_nwm_error.retry_timeout + VWS_NWM_OFFSET_COMMUNICATION_DELAY;
    StartNWMTimer(delay, RandomRetryTimerExpiryCallback);

    VWSS_LOG_INFO(("StartRandomRetryTimer::delay[%d]", delay));
}

static void StartWaitingRoomTimer(void)
{
    uint32_t        delay = 0;
    VWSS_DECLARE_FN();

    /*Additional delay added to adjust the communication delay between NWM to UI
      & back from UI to NWM through VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS */
    delay = f_vws_nwm_error.retry_timeout + VWS_NWM_OFFSET_COMMUNICATION_DELAY;
    StartNWMTimer(delay, WaitingRoomTimerExpiryCallback);

    VWSS_LOG_INFO(("StartWaitingRoomTimer::delay[%d]", delay));
}

static void StartSacRetryTimer(void)
{
    uint32_t        delay = 0;

    VWSS_DECLARE_FN();

    delay = GetSacTimerDelay();
    StartNWMTimer(delay, SacRetryTimerCallback);

    VWSS_LOG_INFO(("StartSacRetryTimer::delay[%d]",delay));
}



/* To Get Retry timer delay based on CSDC or default*/
static uint32_t GetHoldDownTimerDelay(void)
{
    uint32_t                delay = 0;
#ifdef CSDS_SUPPORT_ENABLED
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    CSDS_SERVICE_DETAILS    sgw_details = {0};
#endif /* CSDS_SUPPORT_ENABLED */

    VWSS_DECLARE_FN();

#ifdef CSDS_SUPPORT_ENABLED
    sgw_details.url_size = CSDS_MAX_URL_LENGTH;
    csds_status = CSDSC_Get_Url(CSDSC_SERVICE_TYPE_SESSION_GUARD,&sgw_details);

    VWSS_LOG_INFO(("GetHoldDownTimerDelay::CSDSC_Get_Url::csds_status[%d]",csds_status));
    if(csds_status ==CSDSC_STATUS_OK)
    {
		if(sgw_details.holddown_time != 0)
		{
			delay = sgw_details.holddown_time;
			VWSS_LOG_INFO(("GetHoldDownTimerDelay::CSDSC_Get_Url::sgw_details.holddown_time[%d]",sgw_details.holddown_time));
		}
		else
		{
			delay = (VWS_NWM_DEFAULT_HOLDDOWN_TIME *1000);
			VWSS_LOG_INFO(("CSDSC returned delay 0 so default delay[%d]",delay));
		}
		VWSS_LOG_INFO(("HoldDownTimerDelay[%d]",delay));
    }
    else
#endif /* CSDS_SUPPORT_ENABLED */
    {
        delay = (VWS_NWM_DEFAULT_HOLDDOWN_TIME *1000);
        VWSS_LOG_ERROR(("CSDSC_Get_Url::failed or FD Not Defined:: delay=%d ", delay));
    }

    VWSS_LOG_INFO(("GetHoldDownTimerDelay::delay[%d]",delay));

    return delay;
}

static uint32_t GetRandomTimerDelay(void)
{
    uint32_t delay = 0;
    uint32_t max_randomized_delay_duration = 0;

    VWSS_DECLARE_FN();

    if(OK == ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_NWM_DELAY_CTAP_CONNECTIVITY,&max_randomized_delay_duration))
    {
        delay = max_randomized_delay_duration;
    }
    else
    {
        delay = (uint32_t)rand() % VWS_NWM_MAX_RANDOM_TIME;
    }

    delay = delay + VWS_NWM_MIN_RANDOM_TIME;

    VWSS_LOG_INFO(("GetRandomTimerDelay::delay[%d]",delay));

    return (delay);
}

static uint32_t GetSacTimerDelay(void)
{
    uint32_t delay = 0;
    uint32_t max_randomized_delay_duration = 0;

    VWSS_DECLARE_FN();

    if(OK == ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_NWM_DELAY_SAC_CONNECTIVITY,&max_randomized_delay_duration))
    {
        delay = max_randomized_delay_duration;
    }
    else
    {
        delay = (uint32_t)rand() % VWS_NWM_MAX_SAC_TIME;
    }

    delay = delay + VWS_NWM_MIN_SAC_TIME;

    VWSS_LOG_INFO(("GetSacTimerDelay::delay[%d]",delay));

    return (delay);
}


/* RTC timer callback for NWM to initiate recovery request */
static void HoldDownTimerExpiryCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HoldDownTimerExpiryCallback"));

    f_vws_nwm_error.retry_timeout = 0;

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_HOLDDOWN_TIMER_EXPIRED,NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("PostEventToVWSNWMThread status = %d ", status));
    }
}

/* RTC timer callback for NWM to initiate recovery request */
static void RandomRetryTimerExpiryCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("RandomRetryTimerExpiryCallback"));
    f_vws_nwm_error.retry_timeout = 0;

    if (IsWaitingRoomUrlAvailable() == FALSE)
    {
        f_check_wrm_on_bootup = FALSE;
    }

    if(f_check_wrm_on_bootup == TRUE)
    {
        VWSS_LOG_INFO(("Check waiting Room Status on first time IP Acquired event"));
        if(VWS_STATUS_OK != CheckCloudServerStatus(NULL))
        {
            VWSS_LOG_INFO(("Error in CheckCloudServerStatus"));
        }
    }
    else
    {
        status = PostEventToVWSNWMThread(VWS_NWM_EVENT_RANDOM_RETRY_TIMER_EXPIRED, NULL,0);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("PostEventToVWSNWMThread status = %d ", status));
        }
    }
}

/* Waiting Room Timer callback for NWM to retry cloud server status */
static void WaitingRoomTimerExpiryCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("WaitingRoomTimerExpiryCallback"));
    f_vws_nwm_error.retry_timeout = 0;

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_WAITING_ROOM_TIMER_EXPIRED, NULL,0);
    VWSS_LOG_INFO(("Waiting Room Timer expired"));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("PostEventToVWSNWMThread status = %d ", status));
    }

}

static void SacRetryTimerCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("SacRetryTimerCallback"));

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_SAC_TIMER_EXPIRED, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("Post VWS_NWM_EVENT_SAC_TIMER_EXPIRED EventToVWSNWMThread status = %d ", status));
    }
}



static void ConnectToCloudTimerCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("ConnectToCloudTimerCallback"));

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_CONNECTTOCLOUD_TIMER_EXPIRED, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("Post VWS_NWM_EVENT_CONNECTTOCLOUD_TIMER_EXPIRED EventToVWSNWMThread status = %d ", status));
    }
}

static void LinkToIPAddressTimerCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("LinkToIPAddressTimerCallback"));

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_LINKTOIPADDRESS_TIMER_EXPIRED, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("Post VWS_NWM_EVENT_LINKTOIPADDRESS_TIMER_EXPIRED EventToVWSNWMThread status = %d ", status));
    }
}

/* Handles the Waiting room http response */
static void HandleEventWaitingRoomHTTPResponse(NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD *response)
{
    long http_code = 0U;
    SYSTEM_STATUS ret_status = VWS_STATUS_FAILED;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO((" ctap_connectivity_check:%d server_load_check:%d wrm_retry_count:%d",f_ctap_connectivity_check, f_server_load_check, f_wrm_retry_count));


    if (f_server_load_check == TRUE)
    {
        if (response != NULL && response->user_data != NULL)
        {
            /* Handles waiting room http response while in connected state */
            VWSS_LOG_INFO(("Received waiting room response for user_data %p http_code:%d ", response->user_data, f_nwm_discon_reason));

            /*Handle the connection param based waiting room response */
#ifdef SESSION_GUARD_ENABLED
            if (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_BUSY )
            {
                ret_status = VWSC_UHE_ReleaseVWSConnection((VWSC_Connection_t*)response->user_data, (uint32_t)f_nwm_discon_reason);
                if (ret_status != VWS_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Failed in VWSC_UHE_ReleaseVWSConnection status %d", ret_status));
                }

                /* start waiting room disconnect processing */
                VWSS_LOG_INFO(("In the process of entering Waiting room with timeout %d ", f_nwm_cloud_server_response.timeout));
                f_vws_nwm_error.retry_timeout = f_nwm_cloud_server_response.timeout;

                if (f_bkgd_wrm_status_check == TRUE)
                {
                    /* handling background waitingroom status check response */
                    VWSS_LOG_INFO(("Entered into BKGDWRM mode"));
                    f_vws_nwm_error.bkgd_wrm = TRUE;
                }
                else
                {
                    /* handling foreground waitingroom status check response */
                    VWSS_LOG_INFO(("Entered into FGNDWRM mode"));
                }

                HandleNWMInput(E_NWM_INP_CLOUD_SERVER_BUSY);
            }
            else
            {
                /* Cloud Server is available, proceed with retry of failed request*/
                ret_status = VWSC_UHE_SendRetryEventToSGTask((VWSC_Connection_t*)response->user_data);
                if (ret_status != VWS_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Failed in VWSC_UHE_SendRetryEventToSGTask status %d", ret_status));
                }
            }
            f_bkgd_wrm_status_check = FALSE;
#endif
        }
        else if (response != NULL)
        {
            /* Handles waiting room http response while already in waiting room state
               or pre check waitingroom status */
            HTTP_API_GetInfo(response->session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
            VWSS_LOG_INFO(("http code %d, event %d is_waiting_room %d", http_code, response->event, f_vws_nwm_error.in_waiting_room));
            /* Get the latest network IP status */
            ip_status = GetDNDNetworkStatus();

            if ( f_precheck_wrm_status == TRUE)
            {
                VWSS_LOG_INFO(("Handling precheck waiting room status response"));
                if ((f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_BUSY) &&
                    (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == response->event) &&
                    (HTTP_STATUS_CODE_200 == http_code) )
                {
                    VWSS_LOG_INFO(("precheck waiting room status, entering into Waiting room with timeout %d ", f_nwm_cloud_server_response.timeout));
                    f_vws_nwm_error.retry_timeout = f_nwm_cloud_server_response.timeout;
                    f_vws_nwm_error.waiting_room_precheck = TRUE;
                    HandleNWMInput(E_NWM_INP_CLOUD_SERVER_BUSY);
                    /* start a timer to sequence the NWM event to reach first and then the IR Key event.*/
                    StartWaitingRoomPreCheckTimer();
                }
                else if (f_vws_nwm_error.in_waiting_room == TRUE)
                {
                    VWSS_LOG_INFO(("precheck waiting room status, while already in waitingroom state"));
                    HandleEventPreCheckWRMTimerExpiry();

                    if (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_AVAILABLE)
                    {
                        VWSS_LOG_INFO(("precheck waiting room status, In the process of exiting Waiting room, test ctap/about"));
                        HandleNWMInput(E_NWM_INP_EXIT_WAITING_ROOM);
                    }
                    else if (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_UNKNOWN)
                    {
                        VWSS_LOG_INFO(("precheck waiting room status, Waiting room API failed, handle it as normal disconnect handling"));
                        HandleNWMInput(E_NWM_INP_CLOUD_SERVER_AVAILABLE);
                    }
                }
                else
                {
                    VWSS_LOG_INFO(("precheck waiting room status, no Waiting room status case"));
                    HandleEventPreCheckWRMTimerExpiry();
                }
            }
            else if ((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == response->event) &&
                (HTTP_STATUS_CODE_200 == http_code) &&
                (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_BUSY ) &&
                (f_wrm_retry_count >= f_max_wrm_retry_count) )
            {
                VWSS_LOG_INFO(("Maximum number of WRM retry count [%d] reached, test ctap/about", f_wrm_retry_count));
                HandleNWMInput(E_NWM_INP_EXIT_WAITING_ROOM);
            }
            else if ((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == response->event) &&
                (HTTP_STATUS_CODE_200 == http_code) &&
                (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_BUSY ) )
            {
                /* start waiting room disconnect processing */
                VWSS_LOG_INFO(("In the process of entering Waiting room with timeout %d ", f_nwm_cloud_server_response.timeout));
                f_vws_nwm_error.retry_timeout = f_nwm_cloud_server_response.timeout;
                HandleNWMInput(E_NWM_INP_CLOUD_SERVER_BUSY);
            }
            else if ( (f_vws_nwm_error.in_waiting_room == TRUE) &&
                (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == response->event) &&
                (HTTP_STATUS_CODE_200 == http_code) &&
                (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_AVAILABLE) )
            {
                VWSS_LOG_INFO(("In the process of exiting Waiting room, test ctap/about"));
                HandleNWMInput(E_NWM_INP_EXIT_WAITING_ROOM);
            }
            else if ( (f_vws_nwm_error.in_waiting_room == FALSE) &&
                (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == response->event) &&
                (HTTP_STATUS_CODE_200 == http_code) &&
                (f_nwm_cloud_server_response.status == VWSC_NWM_CLOUD_SERVER_STATUS_AVAILABLE) )
            {
                VWSS_LOG_INFO(("In the process of normal disconnect handling, start Hold Down Timer"));
                HandleNWMInput(E_NWM_INP_CLOUD_SERVER_AVAILABLE);
            }
            else if (ip_status != NU_IP_EV_IPADDR_NEW_IP)
            {
                VWSS_LOG_INFO(("IP loss detected while processing waitingroom response, wait for IP acquired"));
            }
            else if ( (f_vws_nwm_error.in_waiting_room == TRUE) && (HTTP_STATUS_CODE_200 != http_code))
            {
                VWSS_LOG_INFO(("while in Waiting room, '/waitingRoom/status' API failed with http_code %d exit waiting room state", http_code));
                HandleNWMInput(E_NWM_INP_CLOUD_SERVER_AVAILABLE);
            }
            else
            {
                VWSS_LOG_INFO(("while NOT in Waiting room, '/waitingRoom/status' API failed with http_code %d , handle it as normal disconnect handling", http_code));
                HandleNWMInput(E_NWM_INP_CLOUD_SERVER_AVAILABLE);
            }
        }
    }

    if (response != NULL && response->session_handle != NULL)
    {
        /* Destroy session created in NWMSendAsyncRequest */
        VWSS_LOG_INFO(("Calling HTTP_API_SessionDestroy with session_handle %p ",response->session_handle));
        HTTP_API_SessionDestroy(response->session_handle);
    }

    f_server_load_check = FALSE;
}



/* NWM handle the recovery request's response during a temporary outage */
static void HandleEventRecoveryHTTPResponse(NWM_RECOVERY_HTTP_RESP_PAYLOAD *response)
{
    long http_code = 0U;

    VWSS_DECLARE_FN();

    if(response != NULL)
    {
        HTTP_API_GetInfo(response->session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
        if (http_code == 0)
        {
            /* HTTP client is giving 0 -in case of http timeout. This mapping can be removed after its fixed in http client. */
            http_code = HTTP_STATUS_CODE_408;
        }

        f_ctap_connectivity_code = (uint32_t)http_code;
        VWSS_LOG_INFO(("http code %d, event %d user_retry %d ", http_code, response->event, f_user_retry));

        if((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == response->event)&&(HTTP_STATUS_CODE_200 == http_code))
        {
            HandleNWMInput(E_NWM_INP_RECOVERY_HTTP_RESPONSE_SUCCESS);
        }
        else if (f_wrm_retry_count >= f_max_wrm_retry_count)
        {
            VWSS_LOG_INFO(("ctap/about also failed after Maximum number of WRM retry count, go back to WRM check"));
            HandleNWMInput(E_NWM_INP_CHECK_CLOUD_SERVER_STATUS);
        }
        else
        {
            /* Update the error status of "/ctap/about" (triggered via CheckCTAPConnectivity) other than OAuth errors */
            if (!VWS_NWM_IS_OAUTH_ERROR_SET)
            {
                f_nwm_discon_reason = http_code;
            }

            if (f_vws_nwm_error.in_waiting_room == FALSE)
            {
                HandleNWMInput(E_NWM_INP_RECOVERY_HTTP_RESPONSE_FAILURE);
            }
            else
            {
                VWSS_LOG_INFO(("ignore ctap/about response as already in waiting room"));
            }
        }

        if (NULL != response->session_handle)
        {
            /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
            HTTP_API_SessionDestroy(response->session_handle);
        }
    }
    f_wrm_retry_count = 0;
    f_ctap_connectivity_check = FALSE;
}

static void HandleSyncCompletedResponse(NWM_SYNC_COMPLETED_PAYLOAD *response)
{
    uint32_t client_arr_index = 0U;
    BOOLEAN notify = FALSE;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("response : %p",response));

    if(response != NULL)
    {
        VWSS_LOG_INFO(("response->client_handle : %x",response->client_handle));

        if(response->client_handle != VWS_NWM_INVALID_SYNCHRONIZATION_HANDLE)
        {
            VWSS_LOG_INFO(("response->client_handle : %d",response->client_handle));

            f_nwm_sync_clients[response->client_handle].status = NWM_SYNCHRONIZATION_STATUS_CONFIRMED;
            notify = TRUE;
            /*check if all clients have finished processing.*/
            for( client_arr_index = 0; client_arr_index < VWS_NWM_MAX_SYNC_CLIENTS; client_arr_index++)
            {
                if(NWM_SYNCHRONIZATION_STATUS_NOTIFIED == f_nwm_sync_clients[client_arr_index].status)
                {
                    notify = FALSE;
                    break;
                }
            }
        }
        else
        {
            notify = TRUE;
        }
    }

    VWSS_LOG_INFO(("send TMS notification? : %d",notify));
    /*send TMS notification.*/
    if (notify)
    {
        for( client_arr_index = 0; client_arr_index < VWS_NWM_MAX_SYNC_CLIENTS; client_arr_index++)
        {
            if(NWM_SYNCHRONIZATION_STATUS_CONFIRMED == f_nwm_sync_clients[client_arr_index].status)
            {
                f_nwm_sync_clients[client_arr_index].status = NWM_SYNCHRONIZATION_STATUS_NONE;
            }
        }
#ifdef ENABLE_WEBDRIVER
        HandleNWMInput(f_test_connection_status == VWS_NWM_CONN_STATUS_DISCONNECTED ? E_NWM_INP_HANDLE_SYNC_CONFIRMED_TEST_STATUS : E_NWM_INP_HANDLE_SYNC_CONFIRMED);
#else
        HandleNWMInput(E_NWM_INP_HANDLE_SYNC_CONFIRMED);
#endif
    }
}

static void NotifyAllRegisteredClients()
{
    USHORT client_arr_index = 0, update_count = 0;
    NWM_SYNC_COMPLETED_PAYLOAD *payload = NULL;

    VWSS_DECLARE_FN();

    /*notify registered clients*/
    for(; client_arr_index < VWS_NWM_MAX_SYNC_CLIENTS ; client_arr_index++)
    {
        if (NWM_SYNCHRONIZATION_STATUS_NONE == f_nwm_sync_clients[client_arr_index].status &&
            f_nwm_sync_clients[client_arr_index].callback)
        {
            f_nwm_sync_clients[client_arr_index].status = NWM_SYNCHRONIZATION_STATUS_NOTIFIED;
            /*client is expected to switch context.*/
            f_nwm_sync_clients[client_arr_index].callback(VWS_NWM_SYNC_EVENT_CONNECTING);
            update_count++;
        }
    }

    if(!update_count)
    {
        payload = (NWM_SYNC_COMPLETED_PAYLOAD *) VWS_alloc(sizeof(NWM_SYNC_COMPLETED_PAYLOAD));
        if(payload)
        {
            payload->client_handle = VWS_NWM_INVALID_SYNCHRONIZATION_HANDLE;

            PostEventToVWSNWMThread(VWS_NWM_EVENT_SYNC_CONFIRMATION, payload,
                                        sizeof(NWM_SYNC_COMPLETED_PAYLOAD));
            VWS_free(payload);
        }
    }

}

/* Update the NWM connection status */
static void HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS new_status)
{
    BOOLEAN notify_only_retry_clients = TRUE;
    BOOLEAN notify = TRUE;
    const char *conn_reason[] = {"bootup", "re-connect"};
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    char iface_name[MAX_IFACE_NAME_LENGTH] = {'\0'};
    BOOLEAN is_this_wifi = FALSE;
    STATUS  wifi_status = ERROR;
    USHORT idx = 0;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
#endif

    VWSS_DECLARE_FN();

    VWSS_LOG_MIL(("<NWM> new_status:%d cur_status:%d user_retry:%d "
                       "fgnd_wrm_status_check:%d prev_discon_reason:%d discon_reason:%d",
                        new_status, f_nwm_connection_status, f_user_retry,
                        f_fgnd_wrm_status_check,f_nwm_prev_discon_reason, f_nwm_discon_reason));

    if(new_status != f_nwm_connection_status)
    {
        if(VWS_NWM_CONN_STATUS_DISCONNECTED == new_status)
        {
            StartConnectToCloudTimer();
            UpdateDisconnectionReason();

            /* On bootup the box with only wifi connected, disconnected popup displayed & then
               going to connected mode. So, handling the bootup edge case here to avoid the first
               disconnected notification, which comes for ethernet interface, eventhough ethernet
               cable is not connected. */
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
            /* Get the current or active interface name */
            if (OK != GetDefaultIfaceName(iface_name))
            {
                VWSS_LOG_ERROR(("GetDefaultIfaceName failed"));
            }
            /* Check the interface device is wifi or ethernet */
            else if(OK != WifiIsThisWifiDevice(iface_name, &is_this_wifi))
            {
                VWSS_LOG_ERROR(("WifiIsThisWifiDevice failed"));
            }
            else
            {
                VWSS_LOG_INFO(("if_name = %s is_this_wifi = %d \n", iface_name, is_this_wifi));

                /* Handle the bootup edge case, if the current interface is not wifi device */
                if ((f_nwm_connection_status == VWS_NWM_CONN_STATUS_NONE) && !is_this_wifi)
                {
                    for (idx = 0; idx < EPGE_NV_WIFI_INFO_COUNT; idx++)
                    {
                        if (EOK != memset_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO),0,sizeof(WIFI_PERSISTENT_INFO)))
                        {
                            VWSS_LOG_ERROR(("memset_s failure.."));
                            break;
                        }

                        /* Get the wifi AP details stored in nvram and check proper AP details are
                           stored in nvram & it is enabled */
                        wifi_status = ENGAPIWifiGetPersistentInfo(&wifi_persistent_info, idx);

                        if ((OK == wifi_status) && (wifi_persistent_info.wifi_enable == TRUE))
                        {
                            notify = FALSE;
                            VWSS_LOG_INFO(("WiFi connection is in-progress, so don't notify disconnected notification for eth interface"));
                            break;
                        }
                    }
                }
                VWSS_LOG_INFO(("if_name = %s is_this_wifi = %d notify = %d\n",
                    iface_name, is_this_wifi, notify));
            }
#endif
        }
        else if(VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE == new_status)
        {
              strncpy_s(f_vws_nwm_error.conn_reason, sizeof(f_vws_nwm_error.conn_reason),
                              conn_reason[1], strnlen_s(conn_reason[1], VWS_NWM_CONN_REASON_MAX_LENGTH - 1));
        }
        else if(VWS_NWM_CONN_STATUS_CONNECTED == new_status)
        {
            f_nwm_discon_reason = 0; /*Reset the last disconnect reason while going to connected mode */
            f_nwm_network_err_cache = 0;
            StopConnectToCloudTimer();

            if(f_nwm_connection_status == VWS_NWM_CONN_STATUS_NONE || !(f_first_switch_to_connected_mode_done))
            {
                strncpy_s(f_vws_nwm_error.conn_reason, sizeof(f_vws_nwm_error.conn_reason),
                            conn_reason[0], strnlen_s(conn_reason[0], VWS_NWM_CONN_REASON_MAX_LENGTH - 1));
                VWSS_LOG_INFO(("SETTING f_first_switch_to_connected_mode_done as TRUE"));
                f_first_switch_to_connected_mode_done = TRUE;
            }
            else
            {
                strncpy_s(f_vws_nwm_error.conn_reason, sizeof(f_vws_nwm_error.conn_reason),
                            conn_reason[1], strnlen_s(conn_reason[1], VWS_NWM_CONN_REASON_MAX_LENGTH - 1));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("INVLAID status"));
        }
        /* Update the f_nwm_connection_status to handle the bootup edge case, since QML will query &
           get the value of f_nwm_connection_status to move to connected or disconnected mode on bootup */
        if (notify)
        {
            f_nwm_connection_status = new_status;

#ifdef ENABLE_WEBDRIVER
            /* Test Code Start */

            if(f_test_connection_status == VWS_NWM_CONN_STATUS_DISCONNECTED && new_status == VWS_NWM_CONN_STATUS_CONNECTED)
            {
                f_nwm_connection_status = f_test_connection_status;
                VWSS_LOG_INFO((" f_nwm_connection_status modified to previous persistent test connection status %d",
                    f_test_connection_status));
                f_test_connection_status = VWS_NWM_CONN_STATUS_NONE;
            }

            /*Save test connection mode, if required, in flash to be used upon next boot-up.*/
            if(f_persist_test_connection_status)
            {
                f_persist_test_connection_status = FALSE;
                SaveTestConnectionMode(new_status);
            }
            /* Test Code End*/
#endif
        }


        if(VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE != new_status)
        {
          /* Before Moving to connected mode, check if VOD playback is in progress.
            If VOD play is in progress then enable DND here as we may not get a new Media Player(MP) status
            as there is not state change in MP. This case can happen if UX query failure happens during VOD playback  */
            UpdateDNDOnNetworkRecovery();
        }
        notify_only_retry_clients = FALSE;

        /* Notify NWM status to application */
        if (notify)
        {
            NotifyNwmConnectionInfo(notify_only_retry_clients);
        }

    }
    else if (( (f_user_retry == TRUE) && (VWS_NWM_CONN_STATUS_DISCONNECTED == new_status) ) ||
             (f_fgnd_wrm_status_check == TRUE) ||
             (f_nwm_prev_discon_reason != f_nwm_discon_reason))
    {
        /* Handling case where UI requested for NWM connection info via REF API,
          triggerCloudConnectivity or checkCloudServerStatus or found a new error code */
        UpdateDisconnectionReason();
        notify_only_retry_clients = TRUE;
        NotifyNwmConnectionInfo(notify_only_retry_clients);
    }
}

/* Notify all or specific clients with the nam connection status
   When there is connection status change, NWM informs all clients, if there is
   no change in status then the connection status will be informed only to the
   clients who requested a network connection retry and status of it.*/
static void NotifyNwmConnectionInfo(BOOLEAN notify_only_retry_clients)
{
    uint8_t idx = 0;
    VWS_NWM_CONN_ERROR_INFO error_info;
    BOOLEAN is_connected = (f_nwm_connection_status == VWS_NWM_CONN_STATUS_CONNECTED) ? TRUE : FALSE;
    int str_op_ret_status = 0;

    VWSS_DECLARE_FN();

    strcpy_s(error_info.error_code,VWS_NWM_ERROR_CODE_SIZE,f_vws_nwm_error.error_code);
    strcpy_s(error_info.error_detail,VWS_NWM_ERROR_DESC_SIZE,f_vws_nwm_error.error_detail);
    strcpy_s(error_info.urlbuf,VWS_NWM_HTTP_MAX_PATH_LENGTH,f_vws_nwm_error.urlbuf);
    strcpy_s(error_info.conn_reason,VWS_NWM_CONN_REASON_MAX_LENGTH,f_vws_nwm_error.conn_reason);
    error_info.retry_timeout = f_vws_nwm_error.retry_timeout;
    error_info.in_waiting_room = f_vws_nwm_error.in_waiting_room;
    error_info.is_wrm_exit = f_vws_nwm_error.is_wrm_exit;
    error_info.waiting_room_precheck = f_vws_nwm_error.waiting_room_precheck;
    error_info.bkgd_wrm = f_vws_nwm_error.bkgd_wrm;
    error_info.error_id = f_vws_nwm_error.error_id;
    error_info.nw_error_update = FALSE;
    error_info.is_wifi_auto_connect_applicable = f_vws_nwm_error.is_wifi_auto_connect_applicable;
    f_vws_nwm_error.error_id = 0;
    error_info.max_backoff_time_reached = IsMaxBackOffTimeReached();

    if (f_nwm_prev_discon_reason != f_nwm_discon_reason )
    {
        /* Identify only disconnected error change*/
        if (is_connected == FALSE && f_nwm_prev_discon_reason != 0)
        {
            error_info.nw_error_update = TRUE;
            VWSS_LOG_INFO(("While in disconnected state, Detected change in error, old error: %d new error:%d ",
                f_nwm_prev_discon_reason, f_nwm_discon_reason));
        }
        f_nwm_prev_discon_reason = f_nwm_discon_reason;
    }

    VWSS_LOG_INFO((" in_waiting_room:%d waiting_room_precheck:%d bkgd_wrm:%d is_wrm_exit:%d",
        error_info.in_waiting_room, error_info.waiting_room_precheck, error_info.bkgd_wrm, error_info.is_wrm_exit));

    /* send the notification to client in case of new error code detected while in
       disconnected state itself or During boot up background waitingroom was detected
       & after a while system recovered to connected state. */
    if ( (error_info.bkgd_wrm == FALSE) || (is_connected == TRUE) ||
         (error_info.nw_error_update == TRUE ) )
    {
        for (; ((idx < VWS_NWM_MAX_CONN_STATUS_CLIENTS) && (f_nwm_connection_status_clients[idx].callback != NULL)); idx++)
        {
            VWSS_LOG_INFO((" notify nwm_connection_status[%d] connection status, client %d client_name[%s] notify_retry_status %d notify_only_retry_clients %d",
                f_nwm_connection_status, idx, f_nwm_connection_status_clients[idx].client_name,
                f_nwm_connection_status_clients[idx].notify_retry_status, notify_only_retry_clients));
            if(notify_only_retry_clients == TRUE)
            {
                if (f_nwm_connection_status_clients[idx].notify_retry_status == TRUE)
                {
                    f_nwm_connection_status_clients[idx].callback(f_nwm_connection_status, &error_info);
                }
            }
            else
            {
                f_nwm_connection_status_clients[idx].callback(f_nwm_connection_status, &error_info);
            }
        }
        /* Notify App engine about software download due to CCPM error to handle interactive application exit */
        if ((TRUE == CLIENT_IsSwDownloadEMMFromRAMEnabled()) || (TRUE == CLIENT_IsSwDownloadEMMFromPersistenceEnabled()))
        {
            if (VWS_NWM_CONN_STATUS_DISCONNECTED == f_nwm_connection_status
                   && (EOK == strcmp_s(error_info.error_code, sizeof(error_info.error_code), "CCPM_P 500", &str_op_ret_status))
                   && (0 == str_op_ret_status))
            {
                ENGAPISystemSoftwareDownloadNotify();
            }
        }
    }
    else
    {
        VWSS_LOG_INFO(("NOT notifying NWM clients as BKGDWRM mode is TRUE"));
    }


    f_fgnd_wrm_status_check = FALSE;
    f_user_retry = FALSE;
    f_vws_nwm_error.waiting_room_precheck = FALSE;
    f_vws_nwm_error.is_wifi_auto_connect_applicable = FALSE;
    f_vws_nwm_error.is_wrm_exit = FALSE;
    memset_s(f_vws_nwm_error.urlbuf, sizeof(f_vws_nwm_error.urlbuf), '\0',
        sizeof(f_vws_nwm_error.urlbuf));
}

/* CalculateBackOffTime - To avoid frequent aggressive TLC connected switching.

f_nwm_min_boft - Minimum back of time value to start with. For e.g if the value is 5 initially
then BOFT will be 5, next BOFT will be 10, then 20 and so on.

f_nwm_max_boft - Maximum value which BOFT can grow to, this to avoid who huge delays in getting
back to connected mode during frequent TLC switches.

f_nwm_sct_bm - Stable Connected Time Benchmark in connected mode for a stable connection. If a connected time
duration falls less than this benchmark then we consider it as a candidate to increase the BOFT exponentially.

f_nwm_exboft_count - Exponential BOFT count to increase BOFT exponentially, this will be reset on detecting stable network.

f_nwm_backofftime - This is the additional time (apart from Hold Down and Random Time) box has to spend in TLC mode during a Transient Failure.
This value doubles during every unstable switch and get reset with a stable switch.  */

static void CalculateBackOffTime(VWS_NWM_CONN_STATUS new_status)
{
    LONG connect_duration = 0; /* Time(seconds) box spend in connected mode*/

    VWSS_DECLARE_FN();

    if (new_status != f_nwm_connection_status)
    {
        switch (new_status)
        {
            case VWS_NWM_CONN_STATUS_CONNECTED:
                APIGetOSTime(&f_nwm_connect_time);
            break;

            case VWS_NWM_CONN_STATUS_DISCONNECTED:
                if(f_nwm_connect_time != 0)
                {
                    APIGetOSTime(&f_nwm_disconnect_time);
                    connect_duration = (f_nwm_disconnect_time - f_nwm_connect_time)/VWS_NWM_TICKS_PER_SECOND;

                    if (connect_duration > f_nwm_sct_bm)
                    {
                        f_nwm_exboft_count = 0;
                        f_nwm_backofftime = f_nwm_min_boft;
                    }
                    else if (f_nwm_backofftime < f_nwm_max_boft)
                    {
                        f_nwm_backofftime = f_nwm_min_boft * pow(2,f_nwm_exboft_count);
                        if(f_nwm_backofftime > f_nwm_max_boft)
                        {
                            f_nwm_backofftime = f_nwm_max_boft;
                        }
                        f_nwm_exboft_count++;
                    }
                }
            break;

            default:
                /*do nothing*/
            break;
        }

        if(f_nwm_capture_flag)
        {
            CaptureNetworkIssues(new_status);
        }
    }
    VWSS_LOG_EVENT(("SetBackOfTime Connection_Status: %d  f_nwm_backofftime: %d", new_status, f_nwm_backofftime));
}

/* Returns TRUE if current NWM back off time reaches the maximum back off time.*/
static BOOLEAN IsMaxBackOffTimeReached(void)
{
    BOOLEAN max_backoff_time_reached = FALSE;

    VWSS_DECLARE_FN();

    if (f_nwm_backofftime >= f_nwm_max_boft)
    {
        max_backoff_time_reached = TRUE;
    }

    VWSS_LOG_EVENT(("IsMaxBackOffTimeReached backofftime %d (Seconds), max_backoff_time_reached %d", f_nwm_backofftime, max_backoff_time_reached));

    return (max_backoff_time_reached);
}

/* GetBackOffTime - Back Of Time (milli seconds)value to avoid aggressive TLC connected switching. */
static ULONG GetBackOffTime(void)
{
    ULONG backofftime = 0;

    VWSS_DECLARE_FN();

    /* time in milliseconds */
    backofftime = f_nwm_backofftime * 1000;

    VWSS_LOG_EVENT(("GetBackOffTime backofftime (Milli Seconds) %d", backofftime));

    return (backofftime);
}

static void CaptureNetworkIssues(VWS_NWM_CONN_STATUS new_status)
{
    FILE *nwm_file = NULL;
    LONG connect_duration = 0; /* Time(seconds) box spend in connected mode*/
    LONG tlc_duration = 0; /* Time(seconds) box spend in dis-connected mode*/
    int errnum = 0;
    char file_path[VWS_NWM_CAPTURE_FILE_LENGTH] = {'\0'};

    VWSS_DECLARE_FN();
    VWSS_LOG_EVENT(("CaptureNetworkIssues new_status %d", new_status));

    if(f_nwm_disconnect_time != 0)
    {
        snprintf(file_path,VWS_NWM_CAPTURE_FILE_LENGTH,"%s/%s",VWS_NWM_CAPTURE_PATH,VWS_NWM_CAPTURE_FILENAME);
        nwm_file = fopen(file_path,"a");

        if(NULL != nwm_file)
        {
            switch (new_status)
            {
                case VWS_NWM_CONN_STATUS_CONNECTED:
                    tlc_duration = ((f_nwm_connect_time - f_nwm_disconnect_time)/VWS_NWM_TICKS_PER_SECOND);
                    fprintf(nwm_file,"Connected \t C-Time:%-10lu D-Time:%-10lu TLC-Duration:%-10d\n",f_nwm_connect_time,f_nwm_disconnect_time,tlc_duration);
                break;

                case VWS_NWM_CONN_STATUS_DISCONNECTED:
                    connect_duration = ((f_nwm_disconnect_time - f_nwm_connect_time)/VWS_NWM_TICKS_PER_SECOND);
                    fprintf(nwm_file,"Disconnected \t C-Time:%-10lu D-Time:%-10lu CON-Duration:%-10d Reason:%-4d %s\n",f_nwm_connect_time,f_nwm_disconnect_time,connect_duration,f_nwm_discon_reason,Gethttperrortext(f_nwm_discon_reason));
                break;

                default:
                    /*do nothing*/
                break;
            }
            fflush(nwm_file);
            fclose(nwm_file);
        }
        else
        {
            errnum = errno;
            VWSS_LOG_ERROR(("CaptureNetworkIssues opening %s failed  Error:%d - %s ",file_path,errno,strerror( errnum )));
        }
    }
}

static const char * Gethttperrortext(int httpCode)
{
    VWSS_DECLARE_FN();

    if((httpCode > VWS_NWM_IP_ERROR_BASE_VALUE) && (httpCode < VWS_NWM_IP_ERROR_MAX_VALUE))
    {
        return (VWS_NWM_HTTP_STATUS_CODE_LINK_DOWN_TEXT);
    }
    else if(HTTP_STATUS_CODE_401 == httpCode)
    {
        return (VWS_NWM_HTTP_STATUS_CODE_401_TEXT);
    }
    else if(HTTP_STATUS_CODE_408 == httpCode)
    {
        return (VWS_NWM_HTTP_STATUS_CODE_408_TEXT);
    }
    else if(HTTP_STATUS_CODE_500 == httpCode)
    {
        return (VWS_NWM_HTTP_STATUS_CODE_500_TEXT);
    }
    else if(HTTP_STATUS_CODE_502 == httpCode)
    {
        return (VWS_NWM_HTTP_STATUS_CODE_502_TEXT);
    }
    else if(HTTP_STATUS_CODE_503 == httpCode)
    {
        return (VWS_NWM_HTTP_STATUS_CODE_503_TEXT);
    }
    else
    {
        return (VWS_NWM_HTTP_STATUS_CODE_UNDEFINED_TEXT);
    }
}

/* Form the disconnection reason code to send to application */
static void UpdateDisconnectionReason()
{
    VWSS_DECLARE_FN();
    char *error_code=f_vws_nwm_error.error_code;

    if(NULL != error_code)
    {
        if((f_nwm_discon_reason <= VWS_NWM_HTTP_CLIENT_ERROR_MAX_VALUE) &&
           (f_nwm_discon_reason >= VWS_NWM_HTTP_CLIENT_ERROR_BASE_VALUE))
        {
            sprintf(error_code,"%s %d",f_nwm_http_client_error,f_nwm_discon_reason);
        }
        else if((f_nwm_discon_reason <= VWS_NWM_HTTP_SERVER_ERROR_MAX_VALUE) &&
                (f_nwm_discon_reason >= VWS_NWM_HTTP_SERVER_ERROR_BASE_VALUE))
        {
             /* If it is Plugin Mismatch  error */
            if(f_ovp_ccpm_errors == OVP_CCPM_ERROR_PLUGIN_MISMTACH)
            {
               VWSS_LOG_INFO(("UpdateDisconnectionReason:plugin[ %s ] f_ovp_ccpm_errors[ %d ]",f_vws_nwm_error.error_detail,f_ovp_ccpm_errors));
               sprintf(error_code,"%s %d","CCPM_P",f_nwm_discon_reason);
            }else if(f_ext_be_auth_errors == EXT_BE_AUTH_SERVER_UNAVAILABLE_ERROR)
            {
                VWSS_LOG_INFO(("UpdateDisconnectionReason:plugin[ %s ] f_ext_be_auth_errors[ %d ]",f_vws_nwm_error.error_detail,f_ext_be_auth_errors));
                sprintf(f_vws_nwm_error.error_detail,"%s %d","EXT_BE_AUTH_ERR",f_ext_be_auth_errors);
                sprintf(error_code,"%s %d",f_nwm_http_server_error,f_nwm_discon_reason);
                f_vws_nwm_error.error_id = f_ext_be_auth_errors;
            }
            else
            {
                sprintf(error_code,"%s %d",f_nwm_http_server_error,f_nwm_discon_reason);
            }
        }
        else if((f_nwm_discon_reason <= VWS_NWM_SAC_ERROR_MAX_VALUE) &&
                (f_nwm_discon_reason >= VWS_NWM_SAC_ERROR_BASE_VALUE))
        {
            sprintf(error_code,"%s %d",f_nwm_sac_error,(f_nwm_discon_reason - VWS_NWM_SAC_ERROR_BASE_VALUE));
        }
        else if((f_nwm_discon_reason <= VWS_NWM_IP_ERROR_MAX_VALUE) &&
                (f_nwm_discon_reason >= VWS_NWM_IP_ERROR_BASE_VALUE))
        {
            sprintf(error_code,"%s %d",f_nwm_ip_error,(f_nwm_discon_reason - VWS_NWM_IP_ERROR_BASE_VALUE));
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
            f_vws_nwm_error.is_wifi_auto_connect_applicable = ((ENGAPIWifiGetAutoSwitchApplicabilityStatus() && ENGAPIWifiIsAutoSwitchAllowed()) ||
            (ENGAPIWifiIsMeshRoamingTimerActive()));
/*
cases:
1. normal connection drop -> wifi on & roaming on -> mesh roaming timer active
2. connection drop during DND -no notification and later on DND end sends nwm notification,
based on mesh roaming timer status.
*/
#endif
        }
        else if (VWS_NWM_IS_OAUTH_ERROR_SET)
        {
            sprintf(error_code,"%s %d",f_nwm_oauth_error,(f_nwm_discon_reason - VWS_NWM_OAUTH_ERROR_BASE_VALUE));
        }
        VWSS_LOG_MIL(("<NWM> f_nwm_discon_reason:%d err_code:%s",
                        f_nwm_discon_reason,error_code));
    }
}


/* Post event to NWM thread */
SYSTEM_STATUS PostEventToVWSNWMThread (uintptr_t event, void * payload, size_t payload_size)
{
    SYSTEM_STATUS  ret_system_status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    ret_system_status = SYSTEMITC_API_PostEvent( &f_nwm_queue_handle,event,payload,payload_size);
    if (SYSTEMITC_OK != ret_system_status)
    {
        ret_system_status = VWS_STATUS_FAILED;
    }

    return (ret_system_status);
}

/* The func will be called by NetUtils on new IP status*/
static STATUS NetworkStatusCallback(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_OK;
    NMW_CONNECTION_STATUS_PAYLOAD *conn_payload = NULL;

    VWSS_DECLARE_FN();

    interface_type = interface_type; /*pclint*/
    VWSS_LOG_EVENT(("NetworkStatusCallback: interface_type %d new_status %d", interface_type, new_status));

    if((NU_IP_EV_IPADDR_NEW_IP == new_status) ||
       (NU_IP_EV_CARRIER_LOST == new_status) ||
       (NU_IP_EV_IPADDR_OK == new_status) ||
       (NU_IP_EV_IPADDR_NEW_STATIC_IP == new_status)||
       (NU_IP_EV_IPADDR_ACQ_TIMEOUT == new_status) ||
       (NU_IP_EV_IPADDR_NO_DNS == new_status) ||
       (NU_IP_EV_IPADDR_NO_GATEWAY == new_status))
    {
        conn_payload = (NMW_CONNECTION_STATUS_PAYLOAD *) VWS_alloc(sizeof(NMW_CONNECTION_STATUS_PAYLOAD));
        if(conn_payload)
        {
            VWSS_LOG_INFO(("NetworkStatusCallback::handling ::new_status[%d]",new_status));

            conn_payload->new_status = new_status;
            PostEventToVWSNWMThread(VWS_NWM_EVENT_CONNECTION_STATUS, conn_payload,
                                        sizeof(NMW_CONNECTION_STATUS_PAYLOAD));
            VWS_free(conn_payload);
            conn_payload = NULL;
        }
    }

    return ret_status;
}

static void MediaPlayerStatusCallback(MEDIAPLAYER_CLIENT_HANDLE handle, MEDIAPLAYER_NOTIFY_PAYLOAD *payload)
{
    NMW_MEDIAPLAYER_STATUS_PAYLOAD *mp_payload = NULL;

    VWSS_DECLARE_FN();

    handle = handle;

    if(NULL != payload)
    {
        VWSS_LOG_EVENT(("MediaPlayerStatusCallback Event Type: %d",payload->event_type));

        mp_payload = (NMW_MEDIAPLAYER_STATUS_PAYLOAD *) VWS_alloc(sizeof(NMW_MEDIAPLAYER_STATUS_PAYLOAD));
        if(NULL != mp_payload)
        {
            mp_payload->event_type = payload->event_type;
            memcpy_s(&(mp_payload->event_payload), sizeof(&(mp_payload->event_payload)),&(payload->event_payload),sizeof(&(payload->event_payload)));
            PostEventToVWSNWMThread(VWS_NWM_EVENT_MEDIAPLAYER_STATUS, mp_payload, sizeof(NMW_MEDIAPLAYER_STATUS_PAYLOAD));
            VWS_free(mp_payload);
        }
    }
}


/* NWM internal state machine handler */
static SYSTEM_STATUS HandleNWMInput(E_NWM_INPUT nwm_input)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_FAILED;
    uint16_t client_arr_index = 0;
    NWM_ENTRY *nwm_entry = f_nwm_obj.entry;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("Entry current_internal_state[%d], Input[%d] ",
                   f_nwm_obj.current_internal_state, nwm_input));

    for (client_arr_index = 0; client_arr_index < f_nwm_obj.no_of_entry ; client_arr_index++)
    {
        if((nwm_entry[client_arr_index].internal_state == f_nwm_obj.current_internal_state) &&
            (nwm_entry[client_arr_index].input == nwm_input))
        {
            ret_status = nwm_entry[client_arr_index].action();

            if(ret_status == VWS_STATUS_OK)
            {
                f_nwm_obj.current_internal_state = nwm_entry[client_arr_index].internal_new_state;
                break;
            }
            else
            {
                VWSS_LOG_ERROR(("Action failed:current_internal_state[%d], new_state[%d],Input[%d] ",
                               f_nwm_obj.current_internal_state,nwm_entry->internal_new_state, nwm_input));
            }
        }
    }

    if((client_arr_index == f_nwm_obj.no_of_entry) && (ret_status == VWS_STATUS_FAILED))
    {
        VWSS_LOG_ERROR(("No Handling for :current_internal_state[%d],Input[%d] ", f_nwm_obj.current_internal_state, nwm_input));
    }

    return ret_status;
}

/* Handle IP address acquired */
static SYSTEM_STATUS HandleInputIPAddressAcquired(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;
#ifdef FEATURE_DYNAMIC_RETURNPATH
    NW_DEV_TYPE nw_device_type = INVALID_DEV;
    IP_IF_TYPE  active_iface_type = IP_IF_INVALID;
    ULONG       delay_in_msec = VWS_NWM_CTAP_CHECK_CONNECTIVITY_DELAY;
#endif

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleInputIPAddressAcquired:: waiting room[%d]",f_vws_nwm_error.in_waiting_room));

    if(f_vws_nwm_error.in_waiting_room == TRUE)
    {
        if (f_nwm_timer_id == API_TIMER_ID_INVALID )
        {
            VWSS_LOG_INFO(("Gaining the IP after the waiting room timer expiry, still in waiting room state"));
            /* While in waiting room, on gaining the IP, try the "waitingRoom/status" */
            HandleNWMInput(E_NWM_INP_CHECK_CLOUD_SERVER_STATUS);
        }
        else
        {
            VWSS_LOG_INFO(("Gaining the IP before the waiting room timer expiry, lets wait for expiry"));
        }
    }
    else
    {
        VWSS_LOG_INFO(("current_internal_state[%d] ", f_nwm_obj.current_internal_state));

        /* Once IP is acquired, lets make sure that we are able to reach the cloud ctap.
           If we could successfully reach the cloud ctap then move to connected mode, else continue in TLC mode. */
#ifdef FEATURE_DYNAMIC_RETURNPATH
        if (f_delayed_connectivity_timeout)
        {
            delay_in_msec = f_delayed_connectivity_timeout * 1000;
        }
        /* In case of WiFi, adding some delay to query /ctap/about to reach the cloud ctap, since
            sometimes first /catp/about query is failing on bootup & adding extra delay to move to
            connected mode */
        if (OK != APIGetActiveIfaceAndNWDevType(&active_iface_type, &nw_device_type))
        {
            VWSS_LOG_ERROR(("APIGetActiveIfaceAndNWDevType failed"));
            StartNWMTimer(delay_in_msec, RandomRetryTimerExpiryCallback);
        }
        /** Warning: IPDTH-54057 f_delayed_connectivity_timeout will be non-zero only
         *           when VWS_NWM_CONNECTIVITY_TIMEOUT defined. Currently this config
         *           is used to boot STB in TLC mode and move to connected mode later.
         */
        else if ((nw_device_type == WIFI_DEV) || f_delayed_connectivity_timeout)
        {
            VWSS_LOG_INFO(("Connected Device type: %d delay: %d", nw_device_type, delay_in_msec));
            StartNWMTimer(delay_in_msec, RandomRetryTimerExpiryCallback);
        }
        else
#endif
        {
            /* Handling Ethernet connection case */
            if (IsWaitingRoomUrlAvailable() == FALSE)
            {
                f_check_wrm_on_bootup = FALSE;
            }

            if (f_check_wrm_on_bootup == TRUE )
            {
                VWSS_LOG_INFO(("Check waiting Room Status on first time IP Acquired event without additional delay - using ETH connection"));

                if(VWS_STATUS_OK != CheckCloudServerStatus(NULL))
                {
                    VWSS_LOG_INFO(("Error in CheckCloudServerStatus"));
                    ret_status = VWS_STATUS_FAILED;
                }

            }
            else
            {
                if (VWS_STATUS_OK != CheckCTAPConnectivity())
                {
                  /* If we fail to make CTAP Connectivity check, lets retry after random timer expiry.*/
                    CalculateRandomRetryTimer();
                    StartRandomRetryTimer();
                }
            }

        }
    }

    return ret_status;
}

/* Handle IP address lost */
static SYSTEM_STATUS HandleInputIPAddressLost(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleInputIPAddressLost: f_nwm_discon_reason[%d] waiting room[%d]",
        f_nwm_discon_reason, f_vws_nwm_error.in_waiting_room));

    /* ctap/about will not happen when IP is not there. So updating ctap/about connectivity status code here */
    f_ctap_connectivity_code = VWS_NWM_IP_ERROR_BASE_VALUE;

    memset_s(f_vws_nwm_error.error_detail,VWS_NWM_ERROR_DESC_SIZE,0,VWS_NWM_ERROR_DESC_SIZE);

    /*While in waiting room, dont stop the timer, will retry on expiry of timer*/
    if(f_vws_nwm_error.in_waiting_room == FALSE)
    {
        VWSS_LOG_INFO(("Lost the IP while not in Waiting Room, stop the NWM timer "));
        StopNWMTimer();
    }
    else
    {
        VWSS_LOG_INFO(("Lost the IP while in Waiting Room, lets wait till timer expiry "));
    }

    CalculateBackOffTime(VWS_NWM_CONN_STATUS_DISCONNECTED);

    HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS_DISCONNECTED);

    return ret_status;
}

/* Handle VWS request failure cases */
static SYSTEM_STATUS HandleInputVWSRequestFailure(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleInputVWSRequestFailure::"));

    CalculateBackOffTime(VWS_NWM_CONN_STATUS_DISCONNECTED);
    /*If CCPM failure due to plugin mismatch during ctap init no need to start the hold Down Timer  */
    VWSS_LOG_INFO(("HandleInputVWSRequestFailure  f_ovp_ccpm_errors %d , f_ext_be_auth_errors %d",f_ovp_ccpm_errors ,f_ext_be_auth_errors));
    CalculateHoldDownTimer();
    HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS_DISCONNECTED);
    f_ctap_connectivity_code = VWS_NWM_HTTP_SERVER_ERROR_BASE_VALUE;

    if( f_ovp_ccpm_errors == OVP_CCPM_ERROR_NONE )
    {
        StartHoldDownTimer();
    }

    return ret_status;
}

/* Handle timer expiry */
static SYSTEM_STATUS HandleInputHoldDownTimerExpiry(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if(VWS_STATUS_OK != CheckCTAPConnectivity())
    {
        CalculateRandomRetryTimer();
        StartRandomRetryTimer();
    }

    return ret_status;
}

/* Handle timer expiry */
static SYSTEM_STATUS HandleInputRandomTimerExpiry(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if(VWS_STATUS_OK != CheckCTAPConnectivity())
    {
        CalculateRandomRetryTimer();
        StartRandomRetryTimer();
    }

    return ret_status;
}

static SYSTEM_STATUS HandleInputCheckCloudServerStatus(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if(VWS_STATUS_OK != CheckCloudServerStatus(NULL))
    {
        VWSS_LOG_INFO(("Error in CheckCloudServerStatus"));
        ret_status = VWS_STATUS_FAILED;
    }

    return ret_status;

}

/*To handle waiting room processing when cloud server is busy */
static SYSTEM_STATUS HandleInputCloudServerBusy(void)
{
    uint16_t idx;
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    /* handle bootup waiting room case */
    if (f_check_wrm_on_bootup == TRUE)
    {
        f_check_wrm_on_bootup = FALSE;
        f_vws_nwm_error.bkgd_wrm = TRUE;
        f_nwm_discon_reason = HTTP_STATUS_CODE_500; /*set dummy http error code */
        VWSS_LOG_INFO(("Waiting room check on first time IP Acquire completed - BKGDWRM server busy state "));
    }

    /* handle standby out waiting room case */
    if ( (f_precheck_wrm_status == TRUE) && (f_vws_nwm_error.in_waiting_room == FALSE))
    {
        /* Entering into waitingroom without any UX API failure */
        f_nwm_discon_reason = HTTP_STATUS_CODE_500; /*set dummy http error code */
    }

    f_vws_nwm_error.in_waiting_room = TRUE;
    /* Disable DND while entering Waiting Room */
    EnableDND(FALSE);

    /* ctap/about will not happen when system in waiting room state, So updating ctap/about connectivity status code here */
    f_ctap_connectivity_code = VWS_NWM_WRM_ERROR_BASE_VALUE;

    VWSS_LOG_INFO(("Entering Waiting Room Period"));

    /* Sending Waiting room entry event only for the First cloud server busy response */
    if(f_vws_nwm_waiting_room_time_spent == 0 && f_vws_nwm_waiting_room_retry_count == 0)
    {
        if ((f_vws_nwm_error.bkgd_wrm == FALSE) && (f_fgnd_wrm_status_check == FALSE))
        {
            /* Normally entering into waitingroom state happens from connected state.
               But its also possible to enter waitingroom state from disconnected state.
               ie, STB just acquired IP and ctap/about request fails due to cloud server busy
               and STB enters into waiting room state from disconnected state. In this
               case, NWM connection info needs to notified explictly. */
            f_fgnd_wrm_status_check = TRUE;
            VWSS_LOG_INFO((" entering foreground waiting room state, updating fgnd_wrm_status_check %d ", f_fgnd_wrm_status_check));
        }

        for(idx = 0; idx < WAITING_ROOM_CLIENTS_MAX; idx++)
        {
            if(f_waiting_room_status_hdl[idx] != NULL)
            {
                f_waiting_room_status_hdl[idx](f_vws_nwm_error.in_waiting_room,
                           (f_vws_nwm_error.retry_timeout/1000),
                           f_vws_nwm_waiting_room_retry_count);
            }
        }
    }
    f_vws_nwm_waiting_room_time_spent += (f_vws_nwm_error.retry_timeout/1000);

    /* used to report total number of WRM attempts, from WRM entry to till exit of WRM */
    f_vws_nwm_waiting_room_retry_count++;

    /* used to track number of WRM attempts done every f_max_wrm_retry_count */
    f_wrm_retry_count++;

    HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS_DISCONNECTED);

    /* Start Waiting Room Timer */
    StartWaitingRoomTimer();

    return ret_status;
}

/* To handle no waiting room (server not loaded) response */
static SYSTEM_STATUS HandleInputCloudServerAvailable(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();
    if (f_vws_nwm_error.in_waiting_room == TRUE)
    {
        VWSS_LOG_INFO(("Exiting Waiting Room, due to cloud server available input "));

        if (f_vws_nwm_error.bkgd_wrm == TRUE)
        {
            f_fgnd_wrm_status_check = TRUE;
            VWSS_LOG_INFO((" Notifying Exit of BKGDWRM mode"));
        }

        ExitWaitingRoomAndNotify();
    }

    if (f_check_wrm_on_bootup == TRUE)
    {
        f_check_wrm_on_bootup = FALSE;
        VWSS_LOG_INFO(("Waiting room check on first time IP Acquire completed - server available going for ctap/about check"));
        if (VWS_STATUS_OK != CheckCTAPConnectivity())
        {
          /* If we fail to make CTAP Connectivity check, lets retry after random timer expiry.*/
            CalculateRandomRetryTimer();
            StartRandomRetryTimer();
        }
    }
    else
    {
        /*Trigger the normal disconnect processing with Hold Down timer start flow */
        ret_status = HandleInputVWSRequestFailure();
    }
    return ret_status;
}

/*To handle exiting from waiting room state */
static SYSTEM_STATUS HandleInputExitWaitingRoom(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if ((f_vws_nwm_error.in_waiting_room == TRUE) &&
        (f_wrm_retry_count < f_max_wrm_retry_count))
    {
        VWSS_LOG_INFO(("Exiting Waiting Room, and triggering ctap/about check "));
        ExitWaitingRoomAndNotify();
    }

    /*Trigger the ctap/about check flow, while exiting waiting room */
    ret_status = HandleInputHoldDownTimerExpiry();
    return ret_status;

}

/*
    This function is called from NWM and from VWS. The param user_data will be NULL for NWM call
    and will be VWSC_Connection_t pointer for VWS call.
    when UX request fails with http error 408,503,429, NWM will check Cloud server
    is busy or available.
    If its busy, then disconnect notification will be sent
    with Waiting Room timer value to show waiting room message in UI.
    If server is avalable, then normal disconnect processing with Hold down timer starts.
    If "/waitingRoom/status" fails with http error, then also normal disconnect
    processing with Hold down timer starts.

    Typical Response
    Response (No load)
    200 OK
    {
      "status" : "OK"
    }

    Response (Under load)
    200 OK
    {
      "status" : "WaitingRoom",
      "retryInSeconds" : 300
    }
 */
static SYSTEM_STATUS CheckCloudServerStatus(void* user_data)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_FAILED;
#ifdef CSDS_SUPPORT_ENABLED
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    CSDS_SERVICE_DETAILS    sgw_details = {0};
#endif /* CSDS_SUPPORT_ENABLED */
    char *sub_string = NULL;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("CheckCloudServerStatus with user_data[%p]",user_data));

    /* If a waiting room request is already in progress, lets not trigger another query.*/
    if(FALSE == f_server_load_check)
    {
#ifdef CSDS_SUPPORT_ENABLED
        sgw_details.service_url[0] = '\0';
        sgw_details.url_size = CSDS_MAX_URL_LENGTH;

        csds_status = CSDSC_Get_Url(CSDSC_SERVICE_TYPE_WAITING_ROOM, &sgw_details);

        VWSS_LOG_INFO(("CheckCloudServerStatus::CSDSC_Get_Url::csds_status[%d] url_size[%d]",
            csds_status, sgw_details.url_size));
        if(csds_status == CSDSC_STATUS_OK && strnlen_s(sgw_details.service_url, CSDS_MAX_URL_LENGTH) > 0 )
        {
             if (sgw_details.max_wrm_retry_count > 0 )
             {
                 f_max_wrm_retry_count = sgw_details.max_wrm_retry_count;
             }
             VWSS_LOG_INFO(("CheckCloudServerStatus from csds waitingRoom URL[%s]", sgw_details.service_url));
             if( (EOK == strstr_s((char*)sgw_details.service_url, CSDS_MAX_URL_LENGTH,
                          NWM_SESSION_GUARD_URL_PREFIX, NWM_SESSION_GUARD_URL_PREFIX_LENGTH, &sub_string)) &&
                 (sub_string != NULL))
             {
                 /*Convert the session guard based waitingRoom URL to localhost URL*/
                 sprintf((char*)sgw_details.service_url,"http://localhost:%u%s"
                                                       , VWSC_GET_HTTPSERVER_PORTNUM()
                                                       , NWM_WAITING_ROOM_END_POINT);
             }

             VWSS_LOG_INFO(("CheckCloudServerStatus final waitingRoom URL[%s] max_wrm_retry_count[%d]", sgw_details.service_url, f_max_wrm_retry_count));

             if (VWS_STATUS_OK == NWMSendAsyncRequest(sgw_details.service_url,
                WaitingRoomHttpAPIAsyncNotificationCB, WaitingRoomHttpWriteCB,
                NULL, HTTP_API_OPT_HTTPGET, f_wrm_connect_timeout,
                f_wrm_transfer_timeout, user_data))
             {
                 f_server_load_check = TRUE;
                 f_nwm_cloud_server_response.status = VWSC_NWM_CLOUD_SERVER_STATUS_UNKNOWN;
                 ret_status = VWS_STATUS_OK;
             }
             else
             {
                  VWSS_LOG_ERROR(("Sending waiting room http request failed"));
             }
         }
         else
#endif /* CSDS_SUPPORT_ENABLED */
         {
             VWSS_LOG_ERROR(("CheckCloudServerStatus CSDSC_Get_Url::failed or FD Not Defined "));
         }

    }
    else
    {
        /*when one waiting room request is in progress, another http request is
         in need of waiting room check, then return as failed, so that retry
         of that connection can happen.*/
        if (user_data == NULL)
        {
            ret_status = VWS_STATUS_OK;
        }
        VWSS_LOG_INFO(("CheckCloudServerStatus is already in progress, user_data %p ret_status %d", user_data, ret_status));
    }

    return ret_status;
}

/* To send HTTP/HTTPS request from NWM
   connect_timeout, transfer_timeout params:
     if non zero, same will be set in the http request.
     if zero, timeout value as per VWSC_SERVER_CTAP will be set.
 */
static SYSTEM_STATUS NWMSendAsyncRequest(char* url,
                     HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *write_cb,
                     void *header_cb, HTTP_API_Option_t method, uint32_t connect_timeout,
                     uint32_t transfer_timeout, void* user_data)
{
    HTTP_API_Handle_t   *http_session_hdl = NULL; /*!< @brief - HTTP session handle associated to the request - for sending the request and receiving the response */
    HTTP_API_Slist_t    *temp_ptr = NULL;
    VWSC_SERVER_t       *server = NULL;
    SYSTEM_STATUS       system_status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("NWMSendAsyncRequest"));
    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CTAP);

    /* Validating the server */
    if (server == NULL || url == NULL || httpAsyncCB == NULL || write_cb == NULL)
    {
        VWSS_LOG_ERROR(("URL/Scheme is not set properly in configuration"));
        return VWS_STATUS_FAILED;
    }

    /* Create HTTP session */
    http_session_hdl = HTTP_API_SessionCreate();
    if (NULL == http_session_hdl)
    {
        VWSS_LOG_ERROR(("HTTP_API_SessionCreate error"));
        return VWS_STATUS_FAILED;
    }
    VWSS_LOG_INFO((" HTTP_API_SessionCreate created session_handle %p ",http_session_hdl));

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("- Set option HTTP_API_OPT_HTTP_VERSION FAILURE: error  0x%x", system_status));
    }

    VWSS_LOG_INFO(("url=%s", url));

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, url);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt-URL %s error 0x%08x", url, system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPHEADER, temp_ptr);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed error 0x%08x", system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, http_session_hdl);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt: HTTP_API_OPT_WRITEDATA failed error 0x%08x", system_status));
    }

    if (header_cb != NULL )
    {
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HEADERFUNCTION, header_cb );
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt: HeaderCallback error 0x%08x", system_status));
        }
    }

    /* Set the write callback that will be called each time a buffer of the wanted data has been retrieved.
    The data in the buffer provided by this callback are valid till the callback returns. */
    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, write_cb);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt-WriteCallback error 0x%08x", system_status));
    }

    if(connect_timeout == 0)
    {
        /* update connection timeout if not passed*/
        connect_timeout = server->connect_timeout;
    }

    if(transfer_timeout == 0)
    {
        /* update transfer timeout if not passed*/
        transfer_timeout = server->transfer_timeout;
    }

    VWSS_LOG_INFO(("server connect_timeout %d transfer_timeout %d min_tls_version %d verify_host %d verify_peer %d",
        connect_timeout, transfer_timeout, server->min_tls_version,
        server->verify_host, server->verify_peer));

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_CONNECTTIMEOUT, connect_timeout);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt-ConnectTimeout %u error 0x%08x", connect_timeout, system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, transfer_timeout);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt-Timeout %u error 0x%08x", transfer_timeout, system_status));
    }

    if (EOK == strprefix_s(url, NWM_HTTPS_URL_PREFIX_LENGTH, NWM_HTTPS_URL_PREFIX))
    {
        VWSS_LOG_INFO(("It's https Scheme \n"));
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_SSLVERSION, server->min_tls_version);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSS_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSLVERSION error 0x%08x", system_status));
        }

        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_CAINFO, "/NDS/config/SGRoot_Cert.pem");
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSS_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_CAINFO error 0x%08x", system_status));
        }

        /* To verify the server name against certificate */
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_SSL_VERIFYHOST, server->verify_host);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSS_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYHOST error 0x%08x", system_status));
        }

        /* To verify the peer identity */
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_SSL_VERIFYPEER, server->verify_peer);
        /* Check that status is ok */
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSS_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYPEER error 0x%08x", system_status));
        }
    }

    /* Set the method type */
    system_status = HTTP_API_Setopt(http_session_hdl, method, 1);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_WARN(("HTTP_API_Setopt-method error 0x%08x", system_status));
    }

    /* Perform transfer.*/
    VWSS_LOG_INFO(("Calling async perform"));

    system_status = HTTP_API_ASYNC_Perform(VWSC_GET_HTTP_QUEUE_HANDLE(),
                                    http_session_hdl,
                                    httpAsyncCB,
                                    (void *)user_data);

    VWSS_LOG_INFO(("async perform done, status = 0x%08x", system_status));
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSS_LOG_ERROR(("HTTP_API_ASYNC_Perform failed error 0x%08x", system_status));
        system_status = VWS_STATUS_FAILED;
    }
    else
    {
        VWSS_LOG_INFO(("HTTP_API_ASYNC_Perform success"));
        system_status = VWS_STATUS_OK;
    }

    return system_status;
}


/* To move to connected mode we need to make sure that ctap is reachable over the network.
   The response callback of CheckCTAPConnectivity will tell 200 OK if ctap is rechable.*/
static SYSTEM_STATUS CheckCTAPConnectivity(void)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;
    char url[255]={0};

    VWSS_DECLARE_FN();

    /* If a ctap connectivity check is already in progress, lets not trigger another query.*/
    if(FALSE == f_ctap_connectivity_check)
    {
         sprintf((char*)url,"http://localhost:%u%s"
                                               , VWSC_GET_HTTPSERVER_PORTNUM()
                                               , NWM_CTAP_END_POINT);

         VWSS_LOG_INFO(("CheckCTAPConnectivity URL[%s]", url));
         if (VWS_STATUS_OK == NWMSendAsyncRequest(url,
            HttpAPIAsyncNotificationCB, HttpWriteCB,
            HttpHeaderCB, HTTP_API_OPT_HTTPGET, 0, 0, NULL))
         {
              f_ctap_connectivity_check = TRUE;
         }
         else
         {
              ret_status = VWS_STATUS_FAILED;
              VWSS_LOG_ERROR(("Sending http request failed"));
         }
    }
    else
    {
         VWSS_LOG_INFO(("CheckCTAPConnectivity is already in progress."));
    }

    return ret_status;
}

/* Handle Recovery request sucess case */
static SYSTEM_STATUS HandleInputRecoveryHTTPResponseSuccess(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();
    if ((f_vws_nwm_error.in_waiting_room == TRUE) &&
        (f_wrm_retry_count >= f_max_wrm_retry_count))
    {
        VWSS_LOG_INFO(("Exiting Waiting Room, due to ctap/about success after maximum waiting room retries "));
        ExitWaitingRoomAndNotify();
    }


    VWSS_LOG_INFO(("Notifying to clients"));
    NotifyAllRegisteredClients();

    return ret_status;
}

/* Handle Recovery request failure case */
static SYSTEM_STATUS HandleInputRecoveryHTTPResponseFailure(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleInputRecoveryHTTPResponseFailure: f_nwm_discon_reason[%d]", f_nwm_discon_reason));


    CalculateBackOffTime(VWS_NWM_CONN_STATUS_DISCONNECTED);
    CalculateRandomRetryTimer();

    /* If the box is NONE state during bootup, need to move it to DISCONNECTED state*/
    HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS_DISCONNECTED);

    StartRandomRetryTimer();

    return ret_status;
}

/* using the REF API, UI registers to NWM that its interested in the
   "/waitingRoom/status" request status. If its not registered, then NWM keeps
   retrying in the background. */
static SYSTEM_STATUS HandleInputRequestWaitingRoomStatus(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;
    VWSS_DECLARE_FN();

    if (f_vws_nwm_error.bkgd_wrm == TRUE)
    {
        VWSS_LOG_INFO(("Moving from BKGDWRM mode to FGNDWRM mode"));
        f_vws_nwm_error.bkgd_wrm = FALSE;
    }

    /* set to notify nwm connection info, after processing waitingroom response*/
    f_fgnd_wrm_status_check = TRUE;
    VWSS_LOG_INFO(("HandleInputRequestWaitingRoomStatus updating fgnd_wrm_status_check %d ", f_fgnd_wrm_status_check));

    StopNWMTimer();

    ret_status = PostEventToVWSNWMThread(VWS_NWM_EVENT_WAITING_ROOM_TIMER_EXPIRED, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(ret_status))
    {
        VWSS_LOG_ERROR(("PostEventToVWSNWMThread status = %d ", ret_status));
    }

    ret_status = VWS_STATUS_OK;


    return ret_status;

}

/* Handle User retry request to establish cloud connectivity */
static SYSTEM_STATUS HandleInputUserRetryConnection(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleInputUserRetryConnection updating user_retry %d ", TRUE));

    f_user_retry = TRUE;
    StopNWMTimer();

    ret_status = PostEventToVWSNWMThread(VWS_NWM_EVENT_RANDOM_RETRY_TIMER_EXPIRED, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(ret_status))
    {
        VWSS_LOG_ERROR(("PostEventToVWSNWMThread status = %d ", ret_status));
    }

    ret_status = VWS_STATUS_OK;

    return ret_status;
}

/* Handle OAUTH request failure case */
static SYSTEM_STATUS HandleOAUTHRequestFailure(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleOAUTHRequestFailure: f_nwm_discon_reason[%d] f_ovp_ccpm_errors[%d] f_ext_be_auth_errors[%d] ",
            f_nwm_discon_reason, f_ovp_ccpm_errors, f_ext_be_auth_errors));

    /* Trigger the normal disconnect processing with Hold Down timer start flow */
    ret_status = HandleInputVWSRequestFailure();

    return ret_status;
}

/* Handle client update */
static SYSTEM_STATUS HandleInputSyncConfirmed(void)
{
    SYSTEM_STATUS ret_status    = VWS_STATUS_OK;

    VWSS_DECLARE_FN();
    /* Move to intermediate state - connection_possibe only if feature is defined in project and first connection to
     * connected mode has already happened.
     */
    if(f_nwm_config_appmode_switch_in_background && f_first_switch_to_connected_mode_done)
    {
        VWSS_LOG_INFO(("Moving to VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE"));
        HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE);
    }
    else
    {
        VWSS_LOG_INFO(("Moving to VWS_NWM_CONN_STATUS_CONNECTED"));
        CalculateBackOffTime(VWS_NWM_CONN_STATUS_CONNECTED);
        HandleConnectionStatusUpdate(VWS_NWM_CONN_STATUS_CONNECTED);
    }
    return ret_status;
}

static size_t HttpWriteCB(char *buffer, size_t size, size_t nitems, void *userdata)
{
    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HttpWriteCB ignoring the response data."));
    return (size * nitems);
}

static size_t WaitingRoomHttpWriteCB(char *buffer, size_t size, size_t nitems, void *userdata)
{
    SYSTEMUTIL_JSON_Item json_object = NULL;
    SYSTEMUTIL_JSON_Item timeout_object = NULL;
    SYSTEMUTIL_JSON_Item status_object = NULL;
    const char *waiting_room_status = NULL;
    int cmp_status = 0;

    VWSS_DECLARE_FN();
    if ( f_server_load_check == TRUE )
    {
        if (buffer != NULL)
        {
            VWSS_LOG_INFO(("waiting_room response data size %d .buffer %s ",size, buffer));

            json_object = SYSTEMUTIL_JSON_Parse((const char*)buffer, VWSC_GET_SYSTEMUTIL_CONTEXT());
            if (json_object != NULL )
            {
                timeout_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "retryInSeconds");
                status_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "status");
            }

            if (timeout_object != NULL)
            {
                /* Convert the received duration in seconds to milliseconds for use in Timers */
                f_nwm_cloud_server_response.timeout = (SYSTEMUTIL_JSON_Item_GetUInt32(timeout_object) * 1000);
                VWSS_LOG_INFO(("waiting_room response waiting_room_timeout %d ", f_nwm_cloud_server_response.timeout));

                SYSTEMUTIL_JSON_Item_Delete(timeout_object);
                timeout_object = NULL;
            }

            if (status_object != NULL)
            {
                waiting_room_status = SYSTEMUTIL_JSON_Item_GetString(status_object);

                if ( (EOK == strcmp_s(waiting_room_status, VWS_NWM_WAITING_ROOM_STATUS_MAX_SIZE, "WaitingRoom", &cmp_status)) &&
                    (cmp_status == 0) )
                {
                    f_nwm_cloud_server_response.status = VWSC_NWM_CLOUD_SERVER_STATUS_BUSY;
                }
                else if ((EOK == strcmp_s(waiting_room_status, VWS_NWM_WAITING_ROOM_STATUS_MAX_SIZE, "OK", &cmp_status)) &&
                    (cmp_status == 0) )
                {
                    f_nwm_cloud_server_response.status = VWSC_NWM_CLOUD_SERVER_STATUS_AVAILABLE;
                }
                VWSS_LOG_INFO(("waiting_room response status %d",f_nwm_cloud_server_response.status));

                SYSTEMUTIL_JSON_Item_Delete(status_object);
                status_object = NULL;
            }

            if(json_object != NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(json_object);
                json_object = NULL;
            }
        }

    }
    else
    {
        VWSS_LOG_INFO(("ignoring the response data."));
    }

    return (size * nitems);
}

static size_t HttpHeaderCB(void *ptr, size_t size, size_t nitems, void *prv_data)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HttpHeaderCB"));

    return (size * nitems);
}

/* Handle Recovery request callback */
static void HttpAPIAsyncNotificationCB( HTTP_API_Handle_t *session_handle,
                                                    HTTP_API_ASYNC_Event_t event,
                                                    SYSTEM_STATUS status, void *userData )
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HttpAPIAsyncNotificationCB:: ctap_check[%d] waiting_room_check [%d] event[%d], status[%d] user_data[%p]",
        f_ctap_connectivity_check, f_server_load_check, event, status, userData));

    if (f_ctap_connectivity_check == TRUE)
    {
        NWM_RECOVERY_HTTP_RESP_PAYLOAD  *http_response = NULL;

        http_response = (NWM_RECOVERY_HTTP_RESP_PAYLOAD *) VWS_alloc(sizeof(NWM_RECOVERY_HTTP_RESP_PAYLOAD));
        if(http_response != NULL)
        {
            http_response->session_handle = session_handle;
            http_response->event = event;

            PostEventToVWSNWMThread(VWS_NWM_EVENT_RECOVERY_HTTP_RESPONSE, http_response,
                                            sizeof(NWM_RECOVERY_HTTP_RESP_PAYLOAD));
            if(http_response != NULL)
            {
                VWS_free(http_response);
            }
        }
    }
}

static void WaitingRoomHttpAPIAsyncNotificationCB( HTTP_API_Handle_t *session_handle,
                                        HTTP_API_ASYNC_Event_t event,
                                        SYSTEM_STATUS status, void *userData )
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("WaitingRoomHttpAPIAsyncNotificationCB:: ctap_check[%d] waiting_room_check [%d] event[%d], status[%d] user_data[%p]",
        f_ctap_connectivity_check, f_server_load_check, event, status, userData));

    NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD  *http_response = NULL;
    http_response = (NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD *) VWS_alloc(sizeof(NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD));
    if(http_response != NULL)
    {
        http_response->session_handle = session_handle;
        http_response->event = event;
        http_response->user_data = userData;

        PostEventToVWSNWMThread(VWS_NWM_EVENT_WAITING_ROOM_HTTP_RESPONSE, http_response,
                                sizeof(NWM_WAITING_ROOM_HTTP_RESP_PAYLOAD));
        if(http_response != NULL)
        {
            VWS_free(http_response);
        }
    }
}

/*Exit Waiting Room state and Notify NWM waiting room clients*/
static void ExitWaitingRoomAndNotify(void)
{
    uint16_t idx;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("Exiting Waiting Room, with in_waiting_room %d ",f_vws_nwm_error.in_waiting_room));

    if (f_vws_nwm_error.in_waiting_room == TRUE)
    {
        f_vws_nwm_error.in_waiting_room = FALSE;
        f_vws_nwm_error.is_wrm_exit = TRUE;
        VWSS_LOG_INFO(("setting is waiting room exit as TRUE"));
    }

    if (f_vws_nwm_error.bkgd_wrm == TRUE)
    {
        f_vws_nwm_error.bkgd_wrm = FALSE;
        VWSS_LOG_INFO(("Exiting BKGDWRM mode"));
    }

    if (f_nwm_network_err_cache != 0)
    {
        VWSS_LOG_INFO(("updating nwm_discon_reason %d with nwm_waiting_room_discon_reason %d",
            f_nwm_discon_reason, f_nwm_network_err_cache));

        /* Update actual network error, after exiting waiting room only */
        f_nwm_discon_reason = f_nwm_network_err_cache;
        f_nwm_network_err_cache = 0;
    }

    /* Notify Waiting Room Exit to NWM Waiting Room clients */
    for(idx = 0; idx < WAITING_ROOM_CLIENTS_MAX; idx++)
    {
        if (f_waiting_room_status_hdl[idx] != NULL)
        {
            f_waiting_room_status_hdl[idx](f_vws_nwm_error.in_waiting_room,
                 f_vws_nwm_waiting_room_time_spent, f_vws_nwm_waiting_room_retry_count);

        }
    }
    f_vws_nwm_waiting_room_time_spent = 0;
    f_vws_nwm_waiting_room_retry_count = 0;
    f_wrm_retry_count = 0;
}

