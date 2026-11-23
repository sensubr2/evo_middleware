/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/**
 * ============================
 * subscribermanagement.c
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 09-09-2026
 *
 */
/* Common Includes */
#include <time.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "type.h"
#include "device.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#else
#error "subscribermanagement.c requires SAFEC_LIB_SUPPORT"
#endif

#include "xtv1_037.h"

/* Core Includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicaci.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "api_upnp.h"
#include "apidev.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

#include "http_api.h"
#include "http_api_async.h"
#include "http_client.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MSP includes */
#include "mspif.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "states.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "corestubs.h"
#include "blocked.h"
#include "dvbeim.h"
#include "stream.h"
#include "onsim.h"
#include "bmail.h"
#include "parental.h"
#include "videoguard.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvdevicevalidation.h"
#include "caservicemapping.h"
#include "xtvsignup.h"
#include "xtvpush.h"
#include "cam.h"
#include "biss.h"
#include "usermonitoring.h"
//#include "hidef.h"
#include "data2ird.h"
#include "session.h"
#include "xtvappengclient.h"
#include "remoteavtaction.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "timebasedblock.h"
#include "hephistory.h"
#include "subscribermanagement.h"
#include "diagnostics.h"
#include "clientdef.h"
#include "systemconfig.h"

/* For Logger */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_SUBSCRIBERMANAGEMENT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define RENEWAL_RESPONSE_BUFFER_SIZE    (4096U)
#define RENEWAL_LOGIN_AUTHORITY_SIZE    (2048U)
#define SUBSCRMGMT_LOGIN_USERNAME_SIZE  (128U)
#define SUBSCRMGMT_LOGIN_PASSWORD_SIZE  (256U)
#define SUBSCRMGMT_LOGIN_REQUEST_BODY_SIZE \
    (sizeof("grant_type=password&username=&password=") + \
     (3U * ((SUBSCRMGMT_LOGIN_USERNAME_SIZE - 1U) + (SUBSCRMGMT_LOGIN_PASSWORD_SIZE - 1U))))
#define HTTP_STATUS_STRING_BUFFER_SIZE  (32U)
#define SUBSCRMGMT_CONFIG_FILE          "subscrmgmt.cfg"
#define SUBSCRMGMT_SERVER_SECTION       "subscrmgmt_server_configuration"
#define SUBSCRMGMT_REQUEST_SECTION      "subscrmgmt_request_configuration"
#define SUBSCRMGMT_URL_SIZE             (256U)
#define SUBSCRMGMT_PATH_SIZE            (128U)
#define SUBSCRMGMT_SSL_PATH_SIZE        (128U)
#define SUBSCRMGMT_ERROR_SC_ERROR       "ERR-SC-ERROR"
#define SUBSCRMGMT_ERROR_LOCAL          "ERR-LOCAL-ERROR"
#define SUBSCRMGMT_ERROR_ACCESS_TOKEN   "ERR-ACCESS-TOKEN"
#define SUBSCRMGMT_ERROR_MISSING_CODE   "ERR-MISSING-CODE"
#define SUBSCRMGMT_ERROR_INVALID_RESPONSE "ERR-INVALID-RESPONSE"
#define UTF8_CONTINUATION_BYTE_MASK     (0xC0U)
#define UTF8_CONTINUATION_BYTE_PREFIX   (0x80U)


/* ULONG smart-card ID rendered as an unsigned decimal string, including NUL. */
#define SMART_CARD_ID_STRING_SIZE       (11U)

/* Backward-compat aliases - must be defined before public API functions that use them */
#define FreeActivationRequestData(req)  FreeSBSHttpsRequestData(req)
#define FreeNetworkReportRequestData(req)  FreeSBSHttpsRequestData(req)

/* Forward declarations for types used in config structs */
typedef struct _SBS_REQUEST_CONTEXT SBS_REQUEST_CONTEXT;
typedef struct _SBS_HTTPS_REQUEST_DATA SBS_HTTPS_REQUEST_DATA;

/* Backward-compat aliases - preserve existing type names used throughout this file */
typedef SBS_REQUEST_CONTEXT RENEWAL_REQUEST_CONTEXT;
typedef SBS_HTTPS_REQUEST_DATA RENEWAL_ACTIVATION_REQUEST_DATA;
typedef SBS_REQUEST_CONTEXT REPORT_NETWORK_STATUS_REQUEST_CONTEXT;
typedef SBS_HTTPS_REQUEST_DATA REPORT_NETWORK_STATUS_SEND_REQUEST_DATA;


/* ===================== SBS Shared Request/Response Types =====================
 * Unified state/context types for subscription and network status operations
 * (ReportNetworkStatus) - both flows are a LoginAuthority step followed by a
 * second HTTP step, with the same retry/cancellation/state-machine shape. Each
 * flow keeps its own separate static instance - never shared between them.
 */
typedef enum _SBS_REQUEST_STATE
{
    SBS_REQUEST_STATE_IDLE = 0,
    SBS_REQUEST_STATE_LOGIN_AUTHORITY,
    SBS_REQUEST_STATE_ACTIVATION_CODE,     /* Subscription renewal operation */
    SBS_REQUEST_STATE_NETWORK_STATUS,      /* Network status report operation */
    SBS_REQUEST_STATE_COMPLETED,
    SBS_REQUEST_STATE_FAILED,
    SBS_REQUEST_STATE_CANCELLED
} SBS_REQUEST_STATE;

/* Context type discriminator for distinguishing renewal vs network status flows */
typedef enum {
    SBS_CONTEXT_TYPE_RENEWAL = 0,
    SBS_CONTEXT_TYPE_NETWORK_STATUS = 1
} SBS_CONTEXT_TYPE;

/* Per-request transport metadata, part of SBS_REQUEST_CONTEXT. */
typedef struct _SBS_REQUEST_DATA
{
    ULONG                   request_id;         /* Unique ID for each request, used to detect stale callbacks */
    UBYTE                   retry_count;
    UBYTE                   max_retries;
    USHORT                  request_timeout;
    HTTP_API_Handle_t       *active_handle;      /* HTTP session handle of the in-flight request, used for cancellation */
} SBS_REQUEST_DATA;

/* Shared response buffer/length - used by both the LoginAuthority step and the 2nd
 * HTTP step (only one step is ever in-flight per context at a time). */
typedef struct _SBS_RESPONSE_DATA
{
    UBYTE                   buffer[RENEWAL_RESPONSE_BUFFER_SIZE];
    ULONG                   buffer_len;
} SBS_RESPONSE_DATA;

/* Result data - mutually exclusive union for subscription renewal code and report network status.
 * Only one branch is ever populated per context instance (never shared). */
typedef union _SBS_RESULT_DATA
{
    SUBSCRIPTION_RENEWAL_EVENT      renewal;       /* Subscription Renewal result - notification to listener */
    REPORT_NETWORK_STATUS_RESULT    network;       /* Report Network Status result - recorded to diagnostics */
} SBS_RESULT_DATA;

/* Configuration for LoginAuthority callback success path deferral.
 * Parametrizes the post-LoginAuthority-success behavior differences between Subscription Renewal and Report Network Status:
 * Subscription Renewal: Defer ActivationCode request (next_state=ACTIVATION_CODE)
 * Report Network Status: Defer ReportNetworkStatus request (next_state=NETWORK_STATUS)
 * Configurations are static constants in the flow-specific response processors. */
typedef struct _POST_LOGIN_AUTHORITY_CONFIG
{
    SBS_REQUEST_STATE       next_state;             /* ACTIVATION_CODE or NETWORK_STATUS */
    TIMEUTIL_TIMER          *timer;                 /* Flow-specific static timer to schedule */
    TIMEUTIL_TIMER_PROC     timer_proc;             /* RenewalActivationTimerProc or ReportNetworkStatusReportTimerProc */
    void (*schedule_retry_func)(void);              /* RenewalScheduleRetry or ReportNetworkStatusScheduleRetry */
} POST_LOGIN_AUTHORITY_CONFIG;

/* Configuration for retry handling logic.
 * Parametrizes UC-specific differences in state validation, request functions, and max-retries behavior.
 * Subscription Renewal: Sends notification on max-retries exhaustion
 * Report Network Status: Records diagnostics silently on max-retries exhaustion
 * Configurations are static constants in the flow-specific retry handlers. */
typedef struct _RETRY_HANDLER_CONFIG
{
    SBS_REQUEST_STATE       login_authority_state;          /* First valid retry state (LOGIN_AUTHORITY) */
    SBS_REQUEST_STATE       activation_network_state;       /* Second valid retry state (ACTIVATION_CODE or NETWORK_STATUS) */
    STATUS (*request_login_authority_func)(void);   /* Flow-specific authentication request */
    STATUS (*request_second_step_func)(void);       /* Flow-specific activation-code or network-status request */
    void (*handle_max_retries_func)(SBS_REQUEST_CONTEXT *ctx);  /* Flow-specific retry-exhaustion handler */
    void (*handle_request_failure_func)(void);      /* Flow-specific no-argument failure handler */
} RETRY_HANDLER_CONFIG;

/* Configuration for post-auth HTTP request (ActivationCode or ReportNetworkStatus).
 * Sent after successful LoginAuthority, parametrizes UC-specific differences in state, URL, and callbacks.
 * JSON key is "ScNumber" for both flows.
 * Subscription Renewal: Request activation code, notify listener on result
 * Report Network Status: Request network status, record diagnostics silently
 * Created on the stack in the flow-specific request handler. */
typedef struct _POST_AUTH_REQUEST_CONFIG
{
    SBS_REQUEST_STATE       target_state;           /* ACTIVATION_CODE or NETWORK_STATUS */
    const UBYTE             *url;                   /* Endpoint URL (renewal_activation_code_url or report_network_status_url) */
    HTTP_API_ASYNC_NotificationCB_t response_callback;      /* UC-specific response callback */
    HTTP_API_WriteCallback_t write_callback;         /* UC-specific write callback */
    SBS_HTTPS_REQUEST_DATA  **global_request_data;  /* Pointer to UC-specific global request_data */
    void (*on_http_error_func)(SBS_REQUEST_CONTEXT *ctx);  /* Handler on HTTP request failure */
} POST_AUTH_REQUEST_CONFIG;

/* Single context struct for both subscription renewal and network status operations
 * (Report Network Status). One separate static instance per UC - never shared.
 * 
 * Note: Result data (error_code, activation_code, etc.) are stored in the union
 * ctx->result which contains either SUBSCRIPTION_RENEWAL_EVENT (Subscription Renewal) or
 * REPORT_NETWORK_STATUS_RESULT (Report Network Status). No duplicate tracking fields needed. */
struct _SBS_REQUEST_CONTEXT
{
    SBS_REQUEST_STATE       state;
    SBS_CONTEXT_TYPE        type;                   /* Context type discriminator (Renewal vs Network Status) */
    SBS_REQUEST_DATA        request;
    SBS_RESPONSE_DATA       response;
    SBS_RESULT_DATA         result;                 /* Result storage (renewal OR network) */
    UBYTE                   login_authority[RENEWAL_LOGIN_AUTHORITY_SIZE];  /* Bearer token from authentication step */

    /* HTTP status tracking for diagnostics recording */
    ULONG                   last_http_status;
};

/* Heap-allocated per-request data for the 2nd HTTP step (ActivationCode / ReportNetworkStatus). */
struct _SBS_HTTPS_REQUEST_DATA
{
    UBYTE                   request_body[sizeof("{\"ScNumber\":\"\"}") + SMART_CARD_ID_STRING_SIZE];
    UBYTE                   authorization_header[sizeof("Authorization: Bearer ") + RENEWAL_LOGIN_AUTHORITY_SIZE];
    HTTP_API_Slist_t        *header_list;
};

typedef enum _SUBSCRMGMT_URL_TYPE
{
    SUBSCRMGMT_LOGIN_AUTHORITY_URL = 0,
    SUBSCRMGMT_RENEWAL_ACTIVATION_CODE_URL,
    SUBSCRMGMT_NETWORK_STATUS_URL,
    SUBSCRMGMT_URL_COUNT
} SUBSCRMGMT_URL_TYPE;

typedef struct _SUBSCRMGMT_RETRY_CONFIG
{
    UBYTE  max_retries;
    USHORT request_timeout;
} SUBSCRMGMT_RETRY_CONFIG;

typedef struct _SUBSCRMGMT_CONFIG
{
    UBYTE urls[SUBSCRMGMT_URL_COUNT][SUBSCRMGMT_URL_SIZE];
    UBYTE login_authority_username[SUBSCRMGMT_LOGIN_USERNAME_SIZE];
    UBYTE login_authority_password[SUBSCRMGMT_LOGIN_PASSWORD_SIZE];
    UBYTE login_authority_request_body[SUBSCRMGMT_LOGIN_REQUEST_BODY_SIZE];
    HTTP_API_Slist_t *login_authority_headers;
    char ssl_certificate_path[SUBSCRMGMT_SSL_PATH_SIZE];
    char ssl_certificate_info[SUBSCRMGMT_SSL_PATH_SIZE];
    SUBSCRMGMT_RETRY_CONFIG retry;
} SUBSCRMGMT_CONFIG;

typedef struct _RENEWAL_HTTP_RESPONSE
{
    HTTP_API_Handle_t *handle;
    HTTP_API_ASYNC_Event_t event;
    SYSTEM_STATUS status;
    void *user_data;
    BOOLEAN activation_code;
} RENEWAL_HTTP_RESPONSE;

typedef struct _NETWORK_HTTP_RESPONSE
{
    HTTP_API_Handle_t *handle;
    HTTP_API_ASYNC_Event_t event;
    SYSTEM_STATUS status;
    void *user_data;
    BOOLEAN report;
} NETWORK_HTTP_RESPONSE;


/*** ====== GLOBAL VARIABLES & CONSTANTS ====== ***/

/*** ====== Subscription Renewal SPECIFIC GLOBALS (Renewal Code Request) ====== ***/

/* Renewal Request Context */
static RENEWAL_REQUEST_CONTEXT f_renewal_request_context = {0};

/* Next request ID - incremented for each new request to detect stale callbacks */
static ULONG f_renewal_next_request_id = 1;

/* Renewal Code Listener callback */
static RenewalCodeListener f_renewal_code_listener = NULL;

/* Renewal timer instances */
static TIMEUTIL_TIMER f_renewal_start_timer = {0};
static TIMEUTIL_TIMER f_renewal_activation_timer = {0};
static TIMEUTIL_TIMER f_renewal_retry_timer = {0};
static TIMEUTIL_TIMER f_renewal_notification_timer = {0};

/* Heap-allocated request data for renewal activation code step */
static SBS_HTTPS_REQUEST_DATA *f_renewal_activation_request_data = NULL;
static SBS_HTTPS_REQUEST_DATA *f_renewal_cancelled_request_data = NULL;
static ULONG f_renewal_cancelled_request_id = 0;
static BOOLEAN f_renewal_cancel_pending = FALSE;
static BOOLEAN f_renewal_cancel_callback_received = FALSE;
static BOOLEAN f_renewal_replacement_ready = FALSE;
static RENEWAL_HTTP_RESPONSE f_renewal_lost_http_response = {0};
static BOOLEAN f_renewal_lost_http_response_valid = FALSE;

/*** ====== Report Network Status SPECIFIC GLOBALS (Report Network Status) ====== ***/

/* Network Status Reporting Request Context */
static REPORT_NETWORK_STATUS_REQUEST_CONTEXT f_report_network_status_context = {0};

/* Next request ID - incremented for each new request to detect stale callbacks */
static ULONG f_report_network_status_next_request_id = 1;

/* Network status report timer instances */
static TIMEUTIL_TIMER f_report_network_status_retry_timer = {0};
static TIMEUTIL_TIMER f_report_network_status_report_timer = {0};
static TIMEUTIL_TIMER f_report_network_status_response_timer = {0};

static NETWORK_HTTP_RESPONSE f_report_network_status_unposted_response = {0};
static unsigned int f_report_network_status_unposted_response_valid = 0;

/* In-memory only, reset to all-zero on reboot, never written to NVRAM */
static REPORT_NETWORK_STATUS_RESULT f_report_network_status_result = {0};

/* Heap-allocated request data for network status report step */
static SBS_HTTPS_REQUEST_DATA *f_report_network_status_request_data = NULL;

static SUBSCRMGMT_CONFIG f_subscrmgmt_config = {0};
static BOOLEAN f_subscrmgmt_config_loaded = FALSE;



/****************** STATIC FUNCTION DECLARATIONS ********************/

/*** ====== GENERIC/SHARED FUNCTIONS (used by both Subscription Renewal and Report Network Status) ====== ***/

static size_t WriteCallback(void *ptr, size_t size, size_t nmemb, 
                            void *stream, SBS_REQUEST_CONTEXT *ctx);
static void LoginAuthorityCallback(HTTP_API_Handle_t *handle,
                                   HTTP_API_ASYNC_Event_t event,
                                   SYSTEM_STATUS status,
                                   void *user_data,
                                   SBS_REQUEST_CONTEXT *ctx,
                                   const POST_LOGIN_AUTHORITY_CONFIG *next_step);
static void HandleRetry(SBS_REQUEST_CONTEXT *ctx,
                        const RETRY_HANDLER_CONFIG *config);
static void ScheduleRetry(SBS_REQUEST_CONTEXT *ctx,
                          TIMEUTIL_TIMER *retry_timer,
                          TIMEUTIL_TIMER_PROC timer_proc,
                          void (*on_failure_func)(void));
static STATUS SendPostAuthRequest(SBS_REQUEST_CONTEXT *ctx,
                                  const POST_AUTH_REQUEST_CONFIG *config);
static STATUS SendLoginAuthorityRequest(
    SBS_REQUEST_CONTEXT *ctx,
    HTTP_API_ASYNC_NotificationCB_t response_callback,
    HTTP_API_WriteCallback_t write_callback);
static const UBYTE *FindJsonValueStart(const UBYTE *json, const UBYTE *key);
static void FreeSBSHttpsRequestData(SBS_HTTPS_REQUEST_DATA *request_data);
static void DestroySession(HTTP_API_Handle_t *handle);
static STATUS LoadSubscriberManagementConfig(void);
static STATUS BuildLoginAuthorityRequestBody(SUBSCRMGMT_CONFIG *config);
static STATUS AppendFormEncodedValue(UBYTE *buffer, size_t capacity,
                                     size_t *length, const UBYTE *value);
static void SetLocalErrorCode(SBS_REQUEST_CONTEXT *ctx, const char *error_code,
                              const char *error_description);

/*** ====== Subscription Renewal SPECIFIC FUNCTIONS (Renewal Code Request) ====== ***/

static size_t RenewalLoginAuthorityWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream);
static size_t RenewalActivationCodeWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream);
static void RenewalActivationCodeCallback(HTTP_API_Handle_t *handle,
                                          HTTP_API_ASYNC_Event_t event,
                                          SYSTEM_STATUS status,
                                          void *user_data);
static void RenewalLoginAuthorityCallback(HTTP_API_Handle_t *handle,
                                          HTTP_API_ASYNC_Event_t event,
                                          SYSTEM_STATUS status,
                                          void *user_data);
static STATUS RenewalRequestLoginAuthority(void);
static void RenewalProcessLoginAuthorityResponse(HTTP_API_Handle_t *handle,
                                                 HTTP_API_ASYNC_Event_t event,
                                                 SYSTEM_STATUS status,
                                                 void *user_data);
static void RenewalProcessActivationCodeResponse(HTTP_API_Handle_t *handle,
                                                 HTTP_API_ASYNC_Event_t event,
                                                 SYSTEM_STATUS status,
                                                 void *user_data);
static STATUS RenewalRequestActivationCode(void);
static STATUS RenewalStartTimerProc(_out_ TIMEUTIL_TIMER *start_timer);
static STATUS RenewalActivationTimerProc(_out_ TIMEUTIL_TIMER *activation_timer);
static STATUS RenewalRetryTimerProc(_out_ TIMEUTIL_TIMER *retry_timer);
static STATUS RenewalNotificationTimerProc(_out_ TIMEUTIL_TIMER *notification_timer);
static STATUS RenewalScheduleReplacementRequest(void);
static void RenewalHandleCancelledRequestCallback(ULONG callback_request_id);
static BOOLEAN RenewalConsumeLostHttpResponse(ULONG request_id);
static STATUS RenewalScheduleNotification(ULONG request_id);
static void RenewalClearNotification(void);
static void RenewalClearDeferredWork(void);
static void RenewalFailRequest(RENEWAL_FAILURE_REASON failure_reason);
static void RenewalClearTransportData(void);
static void RenewalClearSensitiveData(void);
static void RenewalClearLastError(void);
static void RenewalNotifyListener(SUBSCRIPTION_RENEWAL_EVENT *event);
static void RenewalScheduleRetry(void);
static void RenewalHandleRetry(void);

/*** ====== Report Network Status SPECIFIC FUNCTIONS ====== ***/

static size_t ReportNetworkStatusLoginAuthorityWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream);
static size_t ReportNetworkStatusWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream);
static void ReportNetworkStatusLoginAuthorityCallback(HTTP_API_Handle_t *handle,
                                                      HTTP_API_ASYNC_Event_t event,
                                                      SYSTEM_STATUS status,
                                                      void *user_data);
static void ReportNetworkStatusReportCallback(HTTP_API_Handle_t *handle,
                                              HTTP_API_ASYNC_Event_t event,
                                              SYSTEM_STATUS status,
                                              void *user_data);
static void ReportNetworkStatusProcessLoginAuthorityResponse(HTTP_API_Handle_t *handle,
                                                             HTTP_API_ASYNC_Event_t event,
                                                             SYSTEM_STATUS status,
                                                             void *user_data);
static void ReportNetworkStatusProcessReportResponse(HTTP_API_Handle_t *handle,
                                                    HTTP_API_ASYNC_Event_t event,
                                                    SYSTEM_STATUS status,
                                                    void *user_data);
static STATUS ReportNetworkStatusRequestLoginAuthority(void);
static STATUS ReportNetworkStatusRequestReport(void);
static STATUS ReportNetworkStatusRetryTimerProc(_out_ TIMEUTIL_TIMER *retry_timer);
static STATUS ReportNetworkStatusReportTimerProc(_out_ TIMEUTIL_TIMER *report_timer);
static STATUS ReportNetworkStatusResponseTimerProc(_out_ TIMEUTIL_TIMER *response_timer);
static void ReportNetworkStatusClearDeferredWork(void);
static void ReportNetworkStatusFailRequest(SBS_REQUEST_CONTEXT *ctx);
static void ReportNetworkStatusScheduleRetry(void);
static void ReportNetworkStatusHandleRetry(void);
static void ReportNetworkStatusClearSensitiveData(void);
static void ReportNetworkStatusRecordResult(BOOLEAN success, const UBYTE *http_status);
static STATUS ReadSubscrMgmtString(SYSTEMCONFIG_HANDLE handle, const char *section,
                                   const char *key, char *buffer, size_t capacity);
static STATUS LoadSubscriberManagementConfig(void);

/****************** EXPOSED PUBLIC API FUNCTIONS ********************/

void ENGAPISubscrMgmtRegisterRenewalCodeListener(_in_ RenewalCodeListener listener)
{
    EPGE_ENTRY_DBG(("ENGAPISubscrMgmtRegisterRenewalCodeListener"));
    EPGE_DBG(("ENGAPISubscrMgmtRegisterRenewalCodeListener: listener=0x%x", listener));

    f_renewal_code_listener = listener;

    EPGE_EXIT_DBG(("ENGAPISubscrMgmtRegisterRenewalCodeListener"));
}

STATUS ENGAPISubscrMgmtRequestRenewalCode(void)
{
    STATUS status = ERROR;
    STATUS cancel_status = ERROR;
    BOOLEAN previous_request_cancelled = FALSE;
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    SUBSCRMGMT_RETRY_CONFIG retry_config = {0};
    SBS_REQUEST_STATE previous_state = SBS_REQUEST_STATE_IDLE;
    ULONG previous_request_id = 0;
    HTTP_API_Handle_t *previous_active_handle = NULL;

    EPGE_ENTRY_DBG(("ENGAPISubscrMgmtRequestRenewalCode"));

    /* Check if listener is registered */
    if (f_renewal_code_listener == NULL)
    {
        EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: No listener registered"));
        return ERROR;
    }

    /* Get retry configuration first - if this fails, don't cancel old request */
    if (LoadSubscriberManagementConfig() != OK)
    {
        EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: server config keyword not present"));
        return ERROR;
    }
    retry_config = f_subscrmgmt_config.retry;

    if (f_renewal_cancel_pending)
    {
        EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Replacement already pending"));
        return OK;
    }

    if ((ctx->state == SBS_REQUEST_STATE_LOGIN_AUTHORITY ||
         ctx->state == SBS_REQUEST_STATE_ACTIVATION_CODE) &&
        ctx->request.active_handle == NULL)
    {
        EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Completion callback or deferred step in progress"));
        return OK;
    }

    RenewalClearDeferredWork();

    /* Cancel any previous request in progress by invalidating request_id.
     * This ensures pending callbacks from old request will be ignored.
     * Do this AFTER config check so we don't cancel if new request can't start. */
    if (ctx->state == SBS_REQUEST_STATE_LOGIN_AUTHORITY ||
        ctx->state == SBS_REQUEST_STATE_ACTIVATION_CODE)
    {
        previous_request_cancelled = TRUE;
        previous_state = ctx->state;
        previous_request_id = ctx->request.request_id;
        previous_active_handle = ctx->request.active_handle;
        EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Cancelling previous request (state=%d, request_id=%lu)",
                  ctx->state, ctx->request.request_id));

        if (previous_active_handle != NULL)
        {
            f_renewal_cancelled_request_id = previous_request_id;
            f_renewal_cancelled_request_data = f_renewal_activation_request_data;
            f_renewal_activation_request_data = NULL;
            f_renewal_cancel_pending = TRUE;
            f_renewal_cancel_callback_received = FALSE;
            f_renewal_replacement_ready = FALSE;

            /* Keep the old request buffers alive until its async cancellation callback. */
            ctx->request.request_id = 0;
            ctx->state = SBS_REQUEST_STATE_CANCELLED;
            cancel_status = HTTPCLIENT_CancelRequest(previous_active_handle);
            /* A matching marker means the callback finished but its event was lost;
             * consume the completed handle instead of restoring a transfer off-queue. */
            if (RenewalConsumeLostHttpResponse(previous_request_id))
            {
                EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Previous transfer callback was not posted"));
                f_renewal_cancel_callback_received = TRUE;
            }
            if (cancel_status != OK && !f_renewal_cancel_callback_received)
            {
                EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Failed to cancel previous request"));
                ctx->state = previous_state;
                ctx->request.request_id = previous_request_id;
                ctx->request.active_handle = previous_active_handle;
                f_renewal_activation_request_data = f_renewal_cancelled_request_data;
                f_renewal_cancelled_request_data = NULL;
                f_renewal_cancelled_request_id = 0;
                f_renewal_cancel_pending = FALSE;
                f_renewal_cancel_callback_received = FALSE;
                f_renewal_replacement_ready = FALSE;
                return ERROR;
            }
            ctx->request.active_handle = NULL;
        }
        else
        {
            /* No active transport handle remains; deferred work was cleared above. */
            ctx->request.request_id = 0;
            ctx->state = SBS_REQUEST_STATE_CANCELLED;
        }
    }

    /* Initialize context for new request */
    RenewalClearLastError();
    if (memset_s(ctx, sizeof(RENEWAL_REQUEST_CONTEXT), 0,
                 sizeof(RENEWAL_REQUEST_CONTEXT)) != EOK)
    {
        EPGE_ERROR_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Failed to initialize request context"));
        return ERROR;
    }
    ctx->state = SBS_REQUEST_STATE_IDLE;
    ctx->type = SBS_CONTEXT_TYPE_RENEWAL;  /* Set context type for downstream logic to discriminate renewal vs network status flows */
    ctx->request.retry_count = 0;
    ctx->request.max_retries = retry_config.max_retries;
    ctx->request.request_timeout = retry_config.request_timeout;

    /* Assign unique request_id for stale callback detection.
     * f_renewal_next_request_id starts at 1 and increments, so valid IDs are >= 1.
     * Cancelled/stale callbacks have ID that won't match current ctx->request.request_id. */
    if (f_renewal_next_request_id == 0)
    {
        f_renewal_next_request_id = 1;
    }
    ctx->request.request_id = f_renewal_next_request_id++;

    EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: request_id=%lu, timeout=%u, max_retries=%d",
              ctx->request.request_id, (unsigned int)ctx->request.request_timeout, ctx->request.max_retries));

    /* Defer replacement until the old transfer callback releases its buffers and queue slot. */
    if (f_renewal_cancel_pending)
    {
        f_renewal_replacement_ready = TRUE;
        status = f_renewal_cancel_callback_received ?
                 RenewalScheduleReplacementRequest() : OK;
    }
    else if (previous_request_cancelled)
    {
        f_renewal_start_timer.delay = 0;
        f_renewal_start_timer.timer_proc = RenewalStartTimerProc;
        f_renewal_start_timer.userdata = (void *)(uintptr_t)ctx->request.request_id;
        status = TIMEUTIL_SetTimer(&f_renewal_start_timer);
        if (status != OK)
        {
            EPGE_DBG(("ENGAPISubscrMgmtRequestRenewalCode: Failed to schedule replacement request"));
            ctx->state = SBS_REQUEST_STATE_IDLE;
        }
    }
    else
    {
        status = RenewalRequestLoginAuthority();
    }

    EPGE_EXIT_DBG(("ENGAPISubscrMgmtRequestRenewalCode: status=%d", status));
    return status;
}

/*******************************************************************************
 *  Function Name : ENGAPISubscrMgmtGetReportNetworkStatusResult
 *  Description   : Read-only snapshot of the last network status report call's
 *                  result for external consumers.
 ******************************************************************************/
void ENGAPISubscrMgmtGetReportNetworkStatusResult(_out_ REPORT_NETWORK_STATUS_RESULT *result)
{
    if (result != NULL)
    {
        *result = f_report_network_status_result;
    }
}

void SUBSCRIBERMANAGEMENT_Init(void)
{
    if (OK != HTTPCLIENT_Initialise())
    {
        EPGE_ERROR_DBG(("HTTP initialisation failed"));
    }

}

/*******************************************************************************
 *  Function Name : SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM
 *  Description   : Entry point for network status reporting operations.
 *                  Initiates authentication followed by status report.
 *                  If a request is already in-flight, the new trigger is ignored
 *                  to allow the existing operation to complete untouched.
 *******************************************************************************/
STATUS SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(void)
{
    STATUS status = ERROR;
    REPORT_NETWORK_STATUS_REQUEST_CONTEXT *ctx = &f_report_network_status_context;
    SUBSCRMGMT_RETRY_CONFIG retry_config = {0};

    EPGE_ENTRY_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM"));

    /* A request already in-flight keeps running; a new trigger arriving while
       the previous flow is still in-flight is ignored, leaving deferred work/timers
       untouched per the architect's decision. */
    if (ctx->state == SBS_REQUEST_STATE_LOGIN_AUTHORITY ||
        ctx->state == SBS_REQUEST_STATE_NETWORK_STATUS)
    {
        EPGE_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM: Request already in-flight (state=%d, request_id=%lu), ignoring new trigger",
                  ctx->state, ctx->request.request_id));
        EPGE_EXIT_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM: status=%d", OK));
        return OK;
    }

    if (LoadSubscriberManagementConfig() != OK)
    {
        EPGE_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM: Retry config not available"));
        return ERROR;
    }
    retry_config = f_subscrmgmt_config.retry;

    ReportNetworkStatusClearDeferredWork();

    /* Clean up any orphaned heap data from previous flows (e.g., stuck callbacks).
     * Unlike renewal, network status doesn't cancel old requests, but we still
     * need to prevent orphaned blocks if a request never completes. */
    if (f_report_network_status_request_data != NULL)
    {
        FreeNetworkReportRequestData(f_report_network_status_request_data);
        f_report_network_status_request_data = NULL;
    }

    if (memset_s(ctx, sizeof(*ctx), 0, sizeof(*ctx)) != EOK)
    {
        EPGE_ERROR_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM: Failed to clear request context"));
    }
    ctx->state = SBS_REQUEST_STATE_IDLE;
    ctx->type = SBS_CONTEXT_TYPE_NETWORK_STATUS;
    ctx->request.max_retries = retry_config.max_retries;
    ctx->request.request_timeout = (USHORT)retry_config.request_timeout;

    if (f_report_network_status_next_request_id == 0)
    {
        f_report_network_status_next_request_id = 1;
    }
    ctx->request.request_id = f_report_network_status_next_request_id++;

    EPGE_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM: request_id=%lu, timeout=%lu, max_retries=%d",
              ctx->request.request_id, ctx->request.request_timeout, ctx->request.max_retries));

    f_report_network_status_response_timer.delay = 1;
    f_report_network_status_response_timer.timer_proc = ReportNetworkStatusResponseTimerProc;
    f_report_network_status_response_timer.userdata = (void *)(uintptr_t)ctx->request.request_id;
    status = TIMEUTIL_SetTimer(&f_report_network_status_response_timer);
    if (status == OK)
    {
        status = ReportNetworkStatusRequestLoginAuthority();
    }
    if (status != OK)
    {
        ReportNetworkStatusFailRequest(NULL);
    }

    EPGE_EXIT_DBG(("SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM: status=%d", status));
    return status;
}

/******************************************************************************
 ******************** STATIC FUNCTION IMPLEMENTATIONS **************************
 ******************************************************************************/

/*** ====== GENERIC/SHARED FUNCTION IMPLEMENTATIONS ====== ***/

static const UBYTE *FindJsonValueStart(const UBYTE *json, const UBYTE *key)
{
    UBYTE search_key[64];
    const UBYTE *key_pos = NULL;
    const UBYTE *cursor = NULL;
    int search_key_len = 0;

    if (json == NULL || key == NULL)
    {
        return NULL;
    }

    search_key_len = snprintf((char *)search_key, sizeof(search_key),
                              "\"%s\"", (const char *)key);
    if (search_key_len < 0 || (size_t)search_key_len >= sizeof(search_key))
    {
        return NULL;
    }

    key_pos = json;
    while ((key_pos = (const UBYTE *)strstr((const char *)key_pos,
                                            (const char *)search_key)) != NULL)
    {
        cursor = key_pos + (size_t)search_key_len;
        while (*cursor == ' ' || *cursor == '\t' ||
               *cursor == '\n' || *cursor == '\r')
        {
            cursor++;
        }
        if (*cursor == ':')
        {
            cursor++;
            while (*cursor == ' ' || *cursor == '\t' ||
                   *cursor == '\n' || *cursor == '\r')
            {
                cursor++;
            }
            return cursor;
        }
        key_pos++;
    }

    return NULL;
}

/*******************************************************************************
 *  Function Name : DecodeJsonString
 *  Description   : Decode JSON string contents into a bounded UTF-8 string.
 *  Parameters    : cursor - First byte after the opening quote
 *                  end - Closing quote
 *                  output - Destination buffer
 *                  capacity - Destination capacity including NUL
 *  Returns       : FALSE for invalid escapes, embedded NUL or insufficient space
 ******************************************************************************/
static BOOLEAN DecodeJsonString(const UBYTE *cursor, const UBYTE *end,
                                UBYTE *output, size_t capacity)
{
    size_t length = 0;
    size_t digit_index = 0;
    size_t byte_count = 0;
    ULONG codepoint = 0;
    ULONG low_surrogate = 0;
    ULONG hex_value = 0;
    UBYTE encoded[4] = {0};
    UBYTE current = 0;
    BOOLEAN unicode_escape = FALSE;

    if (cursor == NULL || end == NULL || output == NULL || capacity == 0)
    {
        return FALSE;
    }
    output[0] = '\0';
    while (cursor < end)
    {
        unicode_escape = FALSE;
        current = *cursor++;
        codepoint = current;
        if (current < 0x20U)
        {
            return FALSE;
        }
        if (current == '\\')
        {
            if (cursor == end)
            {
                return FALSE;
            }
            current = *cursor++;
            switch (current)
            {
                case '"': case '\\': case '/': codepoint = current; break;
                case 'b': codepoint = '\b'; break;
                case 'f': codepoint = '\f'; break;
                case 'n': codepoint = '\n'; break;
                case 'r': codepoint = '\r'; break;
                case 't': codepoint = '\t'; break;
                case 'u':
                    unicode_escape = TRUE;
                    codepoint = 0;
                    low_surrogate = 0;
                    for (digit_index = 0; digit_index < 4U; digit_index++)
                    {
                        if (cursor == end)
                        {
                            return FALSE;
                        }
                        current = *cursor++;
                        if (current >= '0' && current <= '9')
                            hex_value = current - '0';
                        else if (current >= 'a' && current <= 'f')
                            hex_value = current - 'a' + 10U;
                        else if (current >= 'A' && current <= 'F')
                            hex_value = current - 'A' + 10U;
                        else
                            return FALSE;
                        codepoint = (codepoint << 4) | hex_value;
                    }
                    if (codepoint >= 0xD800UL && codepoint <= 0xDBFFUL)
                    {
                        if (end - cursor < 6 || cursor[0] != '\\' || cursor[1] != 'u')
                        {
                            return FALSE;
                        }
                        cursor += 2;
                        for (digit_index = 0; digit_index < 4U; digit_index++)
                        {
                            current = *cursor++;
                            if (current >= '0' && current <= '9')
                                hex_value = current - '0';
                            else if (current >= 'a' && current <= 'f')
                                hex_value = current - 'a' + 10U;
                            else if (current >= 'A' && current <= 'F')
                                hex_value = current - 'A' + 10U;
                            else
                                return FALSE;
                            low_surrogate = (low_surrogate << 4) | hex_value;
                        }
                        if (low_surrogate < 0xDC00UL || low_surrogate > 0xDFFFUL)
                        {
                            return FALSE;
                        }
                        codepoint = 0x10000UL + ((codepoint - 0xD800UL) << 10) +
                                    (low_surrogate - 0xDC00UL);
                    }
                    else if (codepoint >= 0xDC00UL && codepoint <= 0xDFFFUL)
                    {
                        return FALSE;
                    }
                    break;
                default:
                    return FALSE;
            }
        }
        if (codepoint == 0)
        {
            return FALSE;
        }
        if (!unicode_escape || codepoint < 0x80UL)
        {
            encoded[0] = (UBYTE)codepoint;
            byte_count = 1U;
        }
        else if (codepoint < 0x800UL)
        {
            encoded[0] = (UBYTE)(0xC0U | (codepoint >> 6));
            encoded[1] = (UBYTE)(0x80U | (codepoint & 0x3FU));
            byte_count = 2U;
        }
        else if (codepoint < 0x10000UL)
        {
            encoded[0] = (UBYTE)(0xE0U | (codepoint >> 12));
            encoded[1] = (UBYTE)(0x80U | ((codepoint >> 6) & 0x3FU));
            encoded[2] = (UBYTE)(0x80U | (codepoint & 0x3FU));
            byte_count = 3U;
        }
        else
        {
            encoded[0] = (UBYTE)(0xF0U | (codepoint >> 18));
            encoded[1] = (UBYTE)(0x80U | ((codepoint >> 12) & 0x3FU));
            encoded[2] = (UBYTE)(0x80U | ((codepoint >> 6) & 0x3FU));
            encoded[3] = (UBYTE)(0x80U | (codepoint & 0x3FU));
            byte_count = 4U;
        }
        if (byte_count > capacity - length - 1U)
        {
            return FALSE;
        }
        memcpy(output + length, encoded, byte_count);
        length += byte_count;
        output[length] = '\0';
    }
    return TRUE;
}

static BOOLEAN IsValidBearerToken(const UBYTE *token, size_t capacity)
{
    size_t index = 0;
    BOOLEAN padding = FALSE;
    UBYTE current = 0;

    if (token == NULL || capacity == 0 || token[0] == '\0' || token[0] == '=')
    {
        return FALSE;
    }
    for (index = 0; index < capacity; index++)
    {
        current = token[index];
        if (current == '\0')
        {
            return TRUE;
        }
        if (current == '=')
        {
            padding = TRUE;
        }
        else if (padding || !((current >= 'A' && current <= 'Z') ||
                              (current >= 'a' && current <= 'z') ||
                              (current >= '0' && current <= '9') ||
                              current == '-' || current == '.' || current == '_' ||
                              current == '~' || current == '+' || current == '/'))
        {
            return FALSE;
        }
    }
    return FALSE;
}

static BOOLEAN ExtractJsonStringValue(const UBYTE *json, const UBYTE *key,
                                             UBYTE *out_value, size_t out_value_size)
{
    const UBYTE *value_start;
    const UBYTE *value_end;

    if (json == NULL || key == NULL || out_value == NULL || out_value_size == 0)
    {
        return FALSE;
    }

    value_start = FindJsonValueStart(json, key);
    if (value_start == NULL)
    {
        return FALSE;
    }

    /* Check if value starts with quote (string value) */
    if (*value_start != '"')
    {
        return FALSE;
    }
    value_start++; /* Skip opening quote */

    /* Find closing quote */
    value_end = value_start;
    while (*value_end != '\0' && *value_end != '"')
    {
        /* Skip complete escape pairs when looking for the closing quote. */
        if (*value_end == '\\' && *(value_end + 1) != '\0')
        {
            value_end += 2;
        }
        else
        {
            value_end++;
        }
    }

    if (*value_end != '"')
    {
        return FALSE;
    }

    return DecodeJsonString(value_start, value_end, out_value, out_value_size);
}

/*******************************************************************************
 *  Function Name : ParseErrorResponse
 *  Description   : Parse GetRenewalCode business-failure response and extract
 *                  the nested error code and localized descriptions.
 *                  Response format:
 *                  {"isSuccess": false, "code": "", "error": {"code": "ERR-30",
 *                   "description": {"eng": "...", "ara": "...", "spa": "...", "fra": "..."}}}
 *  Parameters    : response - JSON response string
 *                  error_code - Buffer for error code (e.g., "ERR-30")
 *                  error_code_size - Size of error_code buffer
 *                  error_descriptions - Output: allocated array of localized descriptions
 *                  error_description_count - Output: number of descriptions populated
 ******************************************************************************/
static void ParseErrorResponse(const UBYTE *response,
                                      UBYTE *error_code, size_t error_code_size,
                                      RENEWAL_ERROR_DESCRIPTION **error_descriptions,
                                      size_t *error_description_count)
{
    const UBYTE *error_obj = NULL;
    const UBYTE *desc_obj = NULL;
    const UBYTE *cursor = NULL;
    const UBYTE *key_start = NULL;
    const UBYTE *key_end = NULL;
    const UBYTE *value_start = NULL;
    const UBYTE *value_end = NULL;
    RENEWAL_ERROR_DESCRIPTION *parsed_descriptions = NULL;
    UBYTE key[RENEWAL_ERROR_LANGUAGE_LEN] = {0};
    static UBYTE decoded_text[RENEWAL_RESPONSE_BUFFER_SIZE] = {0};
    size_t desc_count = 0;
    size_t desc_index = 0;
    size_t key_len = 0;
    size_t value_len = 0;

    EPGE_DBG(("ParseErrorResponse: start response=%p error_code=%p error_code_size=%d",
              response, error_code, (int)error_code_size));

    if (response == NULL)
    {
        EPGE_DBG(("ParseErrorResponse: response is NULL"));
        return;
    }

    /* Locate the nested "error" object; scoping subsequent lookups to start
     * here (instead of the full response) avoids matching the decoy
     * top-level "code": "" field that accompanies a business failure. */
    error_obj = FindJsonValueStart(response, (const UBYTE *)"error");
    EPGE_DBG(("ParseErrorResponse: error_obj=%p", error_obj));

    /* Extract nested error code (error.code) */
    if (error_code != NULL && error_code_size > 0)
    {
        if (error_obj == NULL || *error_obj != '{' ||
            !ExtractJsonStringValue(error_obj, (const UBYTE *)"code", error_code, error_code_size))
        {
            if (strncpy_s((char *)error_code, error_code_size,
                          SUBSCRMGMT_ERROR_INVALID_RESPONSE, error_code_size - 1U) != EOK)
            {
                error_code[0] = '\0';
            }
        }
        EPGE_DBG(("ParseErrorResponse: error_code=%s", (const char *)error_code));
    }

    /* Free any previous allocation to prevent orphaned blocks on retry.
     * This must happen before every allocation path in this function. */
    if (error_descriptions != NULL)
    {
        if (*error_descriptions != NULL)
        {
            APIFree(*error_descriptions);
        }
        *error_descriptions = NULL;
    }
    if (error_description_count != NULL)
    {
        *error_description_count = 0;
    }

    desc_obj = (error_obj != NULL && *error_obj == '{') ?
               FindJsonValueStart(error_obj, (const UBYTE *)"description") : NULL;
    EPGE_DBG(("ParseErrorResponse: desc_obj=%p", desc_obj));
    if (desc_obj != NULL && *desc_obj == '{')
    {
        cursor = desc_obj;

        EPGE_DBG(("ParseErrorResponse: first pass object start cursor=%p char=0x%02x",
                  cursor, (unsigned int)(UBYTE)*cursor));
        if (*cursor == '{')
        {
            cursor++;
            EPGE_DBG(("ParseErrorResponse: first pass entered object cursor=%p",
                      cursor));
            while (*cursor != '\0')
            {
                while (*cursor != '\0' &&
                       (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r' ||
                        *cursor == '{' || *cursor == ','))
                {
                    cursor++;
                }

                if (*cursor == '\0' || *cursor == '}')
                {
                    break;
                }

                if (*cursor != '"')
                {
                    cursor++;
                    continue;
                }

                key_start = ++cursor;
                key_end = key_start;
                while (*key_end != '\0' && *key_end != '"')
                {
                    if (*key_end == '\\' && *(key_end + 1) != '\0')
                    {
                        key_end += 2;
                    }
                    else
                    {
                        key_end++;
                    }
                }

                if (*key_end != '"')
                {
                    break;
                }

                EPGE_DBG(("ParseErrorResponse: first pass key cursor=%p key_len=%d",
                          key_start, (int)(key_end - key_start)));

                key_len = (size_t)(key_end - key_start);
                if (key_len == 0 || key_len >= sizeof(key))
                {
                    EPGE_DBG(("ParseErrorResponse: first pass skipping invalid language length=%d",
                              (int)key_len));
                    cursor = key_end + 1;
                    continue;
                }

                value_len = key_len;
                if (value_len >= sizeof(key))
                {
                    value_len = sizeof(key);
                }
                if (memset_s(key, sizeof(key), 0, sizeof(key)) != EOK ||
                    memcpy_s(key, sizeof(key), key_start, value_len) != EOK)
                {
                    return;
                }

                cursor = key_end + 1;
                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
                {
                    cursor++;
                }

                if (*cursor != ':')
                {
                    continue;
                }
                cursor++;

                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
                {
                    cursor++;
                }

                if (*cursor != '"')
                {
                    continue;
                }

                cursor++;
                value_start = cursor;
                value_end = cursor;
                while (*value_end != '\0' && *value_end != '"')
                {
                    if (*value_end == '\\' && *(value_end + 1) != '\0')
                    {
                        value_end += 2;
                    }
                    else
                    {
                        value_end++;
                    }
                }

                if (*value_end == '"' && value_end > value_start)
                {
                    desc_count++;
                    cursor = value_end + 1;
                    EPGE_DBG(("ParseErrorResponse: first pass value complete cursor=%p desc_count=%d",
                              cursor, (int)desc_count));
                }
                else if (*value_end == '"')
                {
                    EPGE_DBG(("ParseErrorResponse: first pass skipping empty text"));
                    cursor = value_end + 1;
                }
                else
                {
                    EPGE_DBG(("ParseErrorResponse: first pass invalid or unterminated text"));
                    break;
                }
            }
        }
    }

    if (desc_count == 0)
    {
        EPGE_DBG(("ParseErrorResponse: no error descriptions found"));
        if (error_descriptions != NULL)
        {
            *error_descriptions = NULL;
        }
        if (error_description_count != NULL)
        {
            *error_description_count = 0;
        }
        return;
    }

    /* Allocate one extra zeroed entry as a sentinel; the reported count excludes it. */
    if (APPBASE_Malloc((desc_count + 1U) * sizeof(RENEWAL_ERROR_DESCRIPTION),
                       (void **)&parsed_descriptions) != OK)
    {
        EPGE_ERROR_DBG(("ParseErrorResponse: failed to allocate %d descriptions",
                        (int)(desc_count + 1U)));
        if (error_descriptions != NULL)
        {
            *error_descriptions = NULL;
        }
        if (error_description_count != NULL)
        {
            *error_description_count = 0;
        }
        return;
    }

    if (desc_obj != NULL && *desc_obj == '{')
    {
        cursor = desc_obj;

        EPGE_DBG(("ParseErrorResponse: second pass object start cursor=%p char=0x%02x",
                  cursor, (unsigned int)(UBYTE)*cursor));
        if (*cursor == '{')
        {
            cursor++;
            EPGE_DBG(("ParseErrorResponse: second pass entered object cursor=%p",
                      cursor));
            while (*cursor != '\0' && desc_index < desc_count)
            {
                while (*cursor != '\0' &&
                       (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r' ||
                        *cursor == '{' || *cursor == ','))
                {
                    cursor++;
                }

                if (*cursor == '\0' || *cursor == '}')
                {
                    break;
                }

                if (*cursor != '"')
                {
                    cursor++;
                    continue;
                }

                key_start = ++cursor;
                key_end = key_start;
                while (*key_end != '\0' && *key_end != '"')
                {
                    if (*key_end == '\\' && *(key_end + 1) != '\0')
                    {
                        key_end += 2;
                    }
                    else
                    {
                        key_end++;
                    }
                }

                if (*key_end != '"')
                {
                    break;
                }

                EPGE_DBG(("ParseErrorResponse: second pass key cursor=%p key_len=%d desc_index=%d",
                          key_start, (int)(key_end - key_start), (int)desc_index));

                key_len = (size_t)(key_end - key_start);
                if (key_len == 0 || key_len >= sizeof(parsed_descriptions[desc_index].language))
                {
                    EPGE_DBG(("ParseErrorResponse: second pass skipping invalid language length=%d",
                              (int)key_len));
                    cursor = key_end + 1;
                    continue;
                }

                value_len = key_len;
                if (value_len >= sizeof(key))
                {
                    value_len = sizeof(key);
                }
                if (memset_s(key, sizeof(key), 0, sizeof(key)) != EOK ||
                    memcpy_s(key, sizeof(key), key_start, value_len) != EOK)
                {
                    EPGE_ERROR_DBG(("ParseErrorResponse: failed to copy description language"));
                    APIFree(parsed_descriptions);
                    return;
                }

                cursor = key_end + 1;
                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
                {
                    cursor++;
                }

                if (*cursor != ':')
                {
                    continue;
                }
                cursor++;

                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
                {
                    cursor++;
                }

                if (*cursor != '"')
                {
                    continue;
                }

                cursor++;
                value_start = cursor;
                value_end = cursor;
                while (*value_end != '\0' && *value_end != '"')
                {
                    if (*value_end == '\\' && *(value_end + 1) != '\0')
                    {
                        value_end += 2;
                    }
                    else
                    {
                        value_end++;
                    }
                }

                if (*value_end != '"')
                {
                    EPGE_DBG(("ParseErrorResponse: second pass invalid or unterminated text"));
                    break;
                }

                EPGE_DBG(("ParseErrorResponse: second pass value cursor=%p value_len=%d",
                          value_start, (int)(value_end - value_start)));

                if (value_end == value_start)
                {
                    EPGE_DBG(("ParseErrorResponse: second pass skipping empty text"));
                    cursor = value_end + 1;
                    continue;
                }

                if (!DecodeJsonString(value_start, value_end, decoded_text, sizeof(decoded_text)))
                {
                    APIFree(parsed_descriptions);
                    return;
                }
                value_len = strlen((const char *)decoded_text);
                if (value_len >= sizeof(parsed_descriptions[desc_index].text))
                {
                    value_len = sizeof(parsed_descriptions[desc_index].text) - 1U;
                          /* If the first excluded byte is a UTF-8 continuation byte,
                              back up to exclude the entire partially copied character. */
                    while (value_len > 0U &&
                              (decoded_text[value_len] & UTF8_CONTINUATION_BYTE_MASK) ==
                              UTF8_CONTINUATION_BYTE_PREFIX)
                    {
                        value_len--;
                    }
                }

                if (memcpy_s(parsed_descriptions[desc_index].language,
                             sizeof(parsed_descriptions[desc_index].language),
                             key,
                             sizeof(parsed_descriptions[desc_index].language) - 1U) != EOK ||
                    memcpy_s(parsed_descriptions[desc_index].text,
                             sizeof(parsed_descriptions[desc_index].text),
                             decoded_text,
                             value_len) != EOK)
                {
                    EPGE_ERROR_DBG(("ParseErrorResponse: failed to copy description %d",
                                    (int)desc_index));
                    APIFree(parsed_descriptions);
                    return;
                }
                parsed_descriptions[desc_index].language[
                    sizeof(parsed_descriptions[desc_index].language) - 1U] = '\0';
                parsed_descriptions[desc_index].text[value_len] = '\0';

                desc_index++;
                cursor = value_end + 1;
                EPGE_DBG(("ParseErrorResponse: second pass advanced cursor=%p desc_index=%d",
                          cursor, (int)desc_index));
            }
        }
    }

    if (error_descriptions != NULL)
    {
        *error_descriptions = parsed_descriptions;
    }
    if (error_description_count != NULL)
    {
        *error_description_count = desc_index;
    }
    EPGE_DBG(("ParseErrorResponse: parsed %d of %d descriptions",
              (int)desc_index, (int)desc_count));
}

/*******************************************************************************
 *  Function Name : ExtractJsonNumericValue
 *  Description   : Extract a JSON numeric value for a given key.
 *                  Simple parser - finds "key": number pattern.
 *  Parameters    : json - JSON string to parse
 *                  key - Key to search for (without quotes)
 *                  out_value - Pointer to store extracted value
 *  Returns       : TRUE if found and extracted, FALSE otherwise
 ******************************************************************************/
static BOOLEAN ExtractJsonNumericValue(const UBYTE *json, const UBYTE *key, ULONG *out_value)
{
    const UBYTE *value_start;
    char *end_ptr = NULL;
    unsigned long value;

    if (json == NULL || key == NULL || out_value == NULL)
    {
        return FALSE;
    }

    value_start = FindJsonValueStart(json, key);
    if (value_start == NULL)
    {
        return FALSE;
    }

    /* Parse numeric value */
    errno = 0;
    value = strtoul((const char *)value_start, &end_ptr, 10);
    if (end_ptr == (const char *)value_start || errno == ERANGE)
    {
        return FALSE; /* No digits parsed */
    }

    while (*end_ptr == ' ' || *end_ptr == '\t' ||
           *end_ptr == '\n' || *end_ptr == '\r')
    {
        end_ptr++;
    }
    if (*end_ptr != ',' && *end_ptr != '}' &&
        *end_ptr != ']' && *end_ptr != '\0')
    {
        return FALSE;
    }

    *out_value = (ULONG)value;
    return TRUE;
}

/*******************************************************************************
 *  Function Name : ExtractJsonBooleanValue
 *  Description   : Extract a JSON boolean literal (true/false) for a given key.
 *  Parameters    : json - JSON string to parse
 *                  key - Key to search for (without quotes)
 *                  out_value - Pointer to store extracted value
 *  Returns       : TRUE if found and extracted, FALSE otherwise
 ******************************************************************************/
static BOOLEAN ExtractJsonBooleanValue(const UBYTE *json, const UBYTE *key, BOOLEAN *out_value)
{
    const UBYTE *value_start;
    BOOLEAN parsed_value;

    if (json == NULL || key == NULL || out_value == NULL)
    {
        return FALSE;
    }

    value_start = FindJsonValueStart(json, key);
    if (value_start == NULL)
    {
        return FALSE;
    }

    if (strncmp((const char *)value_start, "true", 4) == 0)
    {
        value_start += 4;
        parsed_value = TRUE;
    }
    else if (strncmp((const char *)value_start, "false", 5) == 0)
    {
        value_start += 5;
        parsed_value = FALSE;
    }
    else
    {
        return FALSE;
    }

    switch (*value_start)
    {
        case '\0':
        case ' ':
        case '\t':
        case '\n':
        case '\r':
        case ',':
        case '}':
        case ']':
            *out_value = parsed_value;
            return TRUE;
        default:
            return FALSE;
    }
}

/*******************************************************************************
 *  Function Name : WriteCallback
 *  Description   : HTTP response body callback for accumulating response data.
 *                  Shared by Subscription Renewal and Report Network Status;
 *                  appends data to the supplied context after checking the request ID.
 *  Parameters    : ptr - response data buffer pointer
 *                  size - size of each data element
 *                  nmemb - number of data elements
 *                  stream - encoded request_id for stale-request detection
 *                  ctx - explicit SBS_REQUEST_CONTEXT pointer (Subscription Renewal or Report Network status)
 *  Returns       : size_t - bytes processed (total_size on success, 0 on error/stale)
 *  Thread Safety : Updates the supplied context without internal synchronization.
 ******************************************************************************/
static size_t WriteCallback(void *ptr, size_t size, size_t nmemb, 
                            void *stream, SBS_REQUEST_CONTEXT *ctx)
{
    ULONG callback_request_id = (ULONG)(uintptr_t)stream;
    size_t total_size = 0;

    if (ctx == NULL)
    {
        EPGE_DBG(("WriteCallback: Invalid context parameter"));
        return 0;
    }

    if (ptr == NULL || size == 0 || nmemb == 0 || size > ((size_t)-1 / nmemb))
    {
        EPGE_DBG(("WriteCallbackGeneric: Invalid parameters (ptr=%p, size=%zu, nmemb=%zu)",
                  ptr, size, nmemb));
        return 0;
    }

    total_size = size * nmemb;

    /* Stale-request detection: callback for a cancelled/replaced request.
     * Each request gets unique request_id; stale callbacks have mismatched ID.
     * Safe check before accessing context fields. */
    if (callback_request_id != ctx->request.request_id)
    {
        EPGE_DBG(("WriteCallbackGeneric: Stale request ignored (callback_id=%lu, current_id=%lu)",
                  callback_request_id, ctx->request.request_id));
        return 0;
    }

    EPGE_DBG(("WriteCallbackGeneric: Received %zu bytes", total_size));

    /* Shared response buffer - only one HTTP step ever in-flight per context.
     * Both LoginAuthority step and 2nd step (ActivationCode/ReportNetworkStatus) share
     * this buffer, but sequential execution (step 1 completes before step 2 starts) ensures
     * no collision. Buffer size check prevents overflow. */
    if (ctx->response.buffer_len < sizeof(ctx->response.buffer) &&
        total_size <= (sizeof(ctx->response.buffer) - ctx->response.buffer_len - 1U))
    {
        if (memcpy_s(&ctx->response.buffer[ctx->response.buffer_len],
                     sizeof(ctx->response.buffer) - ctx->response.buffer_len,
                     ptr, total_size) != EOK)
        {
            EPGE_ERROR_DBG(("WriteCallbackGeneric: memcpy_s failed (len=%zu, avail=%zu)",
                            total_size, 
                            sizeof(ctx->response.buffer) - ctx->response.buffer_len));
            return 0;
        }
        ctx->response.buffer_len += (ULONG)total_size;
        ctx->response.buffer[ctx->response.buffer_len] = '\0';
        return total_size;
    }

    EPGE_DBG(("WriteCallback: Response exceeds buffer capacity (len=%zu, capacity=%zu)",
              ctx->response.buffer_len + total_size, sizeof(ctx->response.buffer)));
    return 0;
}

/*** ====== SUBSCRIPTION RENEWAL CODE SPECIFIC FUNCTION IMPLEMENTATIONS ====== ***/

/*******************************************************************************
 *  Function Name : RenewalNotifyListener
 *  Description   : Notify registered listener with renewal event
 ******************************************************************************/
static void RenewalNotifyListener(SUBSCRIPTION_RENEWAL_EVENT *event)
{
    EPGE_DBG(("RenewalNotifyListener: status=%d, failure_reason=%d",
              (event != NULL) ? event->status : SBS_STATUS_INVALID,
              (event != NULL) ? event->failure_reason : RENEWAL_FAILURE_REASON_OTHERS));

    if (f_renewal_code_listener == NULL || event == NULL)
    {
        EPGE_DBG(("RenewalNotifyListener: Missing listener or event"));
        return;
    }

    f_renewal_code_listener(event);
}

/*******************************************************************************
 *  Function Name : ScheduleRetry
 *  Description   : Retry scheduling handler for both Subscription Renewal and Report Network Status.
 *                  Schedules a retry timer with UC-specific timer proc and failure handler.
 *  Parameters    : ctx - explicit SBS_REQUEST_CONTEXT pointer
 *                  retry_timer - timer to schedule (UC-specific: renewal or network status)
 *                  timer_proc - flow-specific retry timer callback
 *                  on_failure_func - no-argument handler for scheduling failure
 *  Returns       : void
 ******************************************************************************/
static void ScheduleRetry(SBS_REQUEST_CONTEXT *ctx,
                          TIMEUTIL_TIMER *retry_timer,
                          TIMEUTIL_TIMER_PROC timer_proc,
                          void (*on_failure_func)(void))
{
    if (ctx == NULL || retry_timer == NULL || timer_proc == NULL || on_failure_func == NULL)
    {
        EPGE_DBG(("ScheduleRetry: Invalid parameters"));
        if (on_failure_func != NULL)
        {
            on_failure_func();
        }
        return;
    }

    TIMEUTIL_ClearTimer(retry_timer);
    retry_timer->delay = 0;
    retry_timer->timer_proc = timer_proc;
    retry_timer->userdata = (void *)(uintptr_t)ctx->request.request_id;

    if (TIMEUTIL_SetTimer(retry_timer) != OK)
    {
        EPGE_DBG(("ScheduleRetry: Failed to schedule retry timer"));
        on_failure_func();
    }
}

/*******************************************************************************
 *  Function Name : HandleRetry
 *  Description   : Retry logic handler for both Subscription Renewal and Report Network Status.
 *                  Implements core retry state machine: check state validity,
 *                  enforce max-retries limit, increment counter, re-request based on state.
 *                  UC-specific behavior parametrized via config struct.
 *  Parameters    : ctx - explicit SBS_REQUEST_CONTEXT pointer (renewal or network status)
 *                  config - retry config struct with UC-specific functions and state validators
 *  Returns       : void
 ******************************************************************************/
static void HandleRetry(SBS_REQUEST_CONTEXT *ctx,
                        const RETRY_HANDLER_CONFIG *config)
{
    STATUS status = ERROR;

    if (ctx == NULL || config == NULL)
    {
        EPGE_DBG(("HandleRetry: Invalid parameters"));
        return;
    }

    EPGE_DBG(("HandleRetry: retry_count=%d, max_retries=%d, current_state=%d",
              ctx->request.retry_count, ctx->request.max_retries, ctx->state));

    /* Validate state is one of the retryable states.
       Different for Subscription Renewal (LOGIN_AUTHORITY, ACTIVATION_CODE)
       vs Report Network Status (LOGIN_AUTHORITY, NETWORK_STATUS). */
    if ((ctx->state != config->login_authority_state) &&
        (ctx->state != config->activation_network_state))
    {
        EPGE_DBG(("HandleRetry: State %d not retryable for this UC", ctx->state));
        return;
    }

    /* If max retries exhausted, call UC-specific handler (notify vs record silently) */
    if (ctx->request.retry_count >= ctx->request.max_retries)
    {
        EPGE_DBG(("HandleRetry: Max retries %d exhausted", ctx->request.max_retries));
        config->handle_max_retries_func(ctx);
        return;
    }

    /* Increment retry counter */
    ctx->request.retry_count++;
    EPGE_DBG(("HandleRetry: Incremented to retry_count=%d", ctx->request.retry_count));

    /* Retry based on current state - use config-provided request functions */
    if (ctx->state == config->login_authority_state)  /* LOGIN_AUTHORITY state */
    {
        EPGE_DBG(("HandleRetry: Retrying LoginAuthority request"));
        status = config->request_login_authority_func();
    }
    else if (ctx->state == config->activation_network_state)  /* ACTIVATION_CODE or NETWORK_STATUS state */
    {
        EPGE_DBG(("HandleRetry: Retrying second-step request"));
        status = config->request_second_step_func();
    }

    if (status != OK)
    {
        EPGE_DBG(("HandleRetry: Request failed with status=%d", status));
        config->handle_request_failure_func();
    }
}

/******************************************************************************
 *  Function Name : RenewalHandleMaxRetriesExhausted
 *  Description   : Renewal flow-specific handler for max retries exhaustion.
 *                  Marks the request failed and schedules listener notification
 *                  with the timeout failure reason.
 ******************************************************************************/
static void RenewalHandleMaxRetriesExhausted(SBS_REQUEST_CONTEXT *ctx)
{
    ULONG i = 0;

    if (ctx == NULL)
    {
        return;
    }

    EPGE_DBG(("HandleMaxRetriesExhausted_UC1: error_code=%s",
              (ctx->result.renewal.error_code[0] != '\0') ? (const char *)ctx->result.renewal.error_code : "NULL"));
    EPGE_DBG(("HandleMaxRetriesExhausted_UC1: Last error descriptions count=%lu",
              ctx->result.renewal.error_description_count));
    for (i = 0; i < ctx->result.renewal.error_description_count; i++)
    {
        EPGE_DBG(("HandleMaxRetriesExhausted_UC1: error_description[%lu]=%s", i,
                  (const char *)ctx->result.renewal.error_description[i].text));
    }

    ctx->state = SBS_REQUEST_STATE_FAILED;
    RenewalClearDeferredWork();

    ctx->result.renewal.status = SBS_STATUS_FAILED;
    ctx->result.renewal.failure_reason = RENEWAL_FAILURE_REASON_TIME_OUT;
    ctx->request.retry_count = 0;
    (void)RenewalScheduleNotification(ctx->request.request_id);
}

/* Renewal flow handler for request failure (takes ctx parameter to match POST_AUTH_REQUEST_CONFIG signature) */
static void RenewalRequestOnRetryFailed(SBS_REQUEST_CONTEXT *ctx)
{
    (void)ctx;  /* unused - called from SendPostAuthRequest with context */
    RenewalFailRequest(RENEWAL_FAILURE_REASON_OTHERS);
}

/* Adapter for ScheduleRetry callback (requires no-arg signature) */
static void RenewalRequestOnRetryFailed_Wrapper(void)
{
    RenewalRequestOnRetryFailed(NULL);
}

/******************************************************************************
 *  Function Name : RenewalHandleRetry
 *  Description   : Handle retry logic based on current state (Renewal flow)
 *                  Delegator: calls HandleRetry with Renewal config
 ******************************************************************************/
static void RenewalHandleRetry(void)
{
    static const RETRY_HANDLER_CONFIG retry_config = {
        .login_authority_state = SBS_REQUEST_STATE_LOGIN_AUTHORITY,
        .activation_network_state = SBS_REQUEST_STATE_ACTIVATION_CODE,
        .request_login_authority_func = RenewalRequestLoginAuthority,
        .request_second_step_func = RenewalRequestActivationCode,
        .handle_max_retries_func = RenewalHandleMaxRetriesExhausted,
        .handle_request_failure_func = RenewalRequestOnRetryFailed_Wrapper
    };
    
    HandleRetry(&f_renewal_request_context, &retry_config);
}

static STATUS RenewalRetryTimerProc(_out_ TIMEUTIL_TIMER *retry_timer)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG timer_request_id = 0;

    if (retry_timer == NULL)
    {
        return ERROR;
    }

    timer_request_id = (ULONG)(uintptr_t)retry_timer->userdata;

    if (timer_request_id == ctx->request.request_id)
    {
        RenewalHandleRetry();
    }
    else
    {
        EPGE_DBG(("RenewalRetryTimerProc: Stale timer ignored"));
    }

    return OK;
}

/*******************************************************************************
 *  Function Name : SendPostAuthRequest
 *  Description   : HTTP request handler for post-auth operations.
 *                  Generic implementation for both Subscription Renewal (ActivationCode) and Report Network Status (ReportNetworkStatus).
 *                  Parametrizes UC-specific differences: state, URL, callbacks, error handling.
 *                  Uses configured TLS settings and retains request data for async completion.
 ******************************************************************************/
static STATUS SendPostAuthRequest(SBS_REQUEST_CONTEXT *ctx,
                                  const POST_AUTH_REQUEST_CONFIG *config)
{
    STATUS status = ERROR;
    SBS_HTTPS_REQUEST_DATA *request_data = NULL;
    HTTP_API_Handle_t *session_handle = NULL;
    UBYTE card_status = CA_CARD_INVALID;
    ULONG smart_card_id = 0;
    ULONG byte_index = 0;
    HTTP_API_Slist_t *header_list = NULL;
    BOOLEAN headers_created = TRUE;
    const char *headers[] = {"Accept:application/json", "Content-Type:application/json", NULL, NULL};
    HTTP_OPTION_VALUES request_options[] = {
        {HTTP_API_OPT_HTTPHEADER, NULL},
        {HTTP_API_OPT_POSTFIELDS, NULL},
        {HTTP_API_OPT_TIMEOUT, NULL},
        {HTTP_API_OPT_SSLVERSION, (void *)(uintptr_t)HTTP_API_SSLVERSION_TLSv1_2},
        {HTTP_API_OPT_CAPATH, NULL},
        {HTTP_API_OPT_CAINFO, NULL},
        {HTTP_API_OPT_SSL_VERIFYHOST, (void *)(uintptr_t)2},
        {HTTP_API_OPT_SSL_VERIFYPEER, (void *)(uintptr_t)1}
    };

    if (ctx == NULL || config == NULL)
    {
        EPGE_DBG(("SendPostAuthRequest: Invalid parameters"));
        return ERROR;
    }

    EPGE_DBG(("SendPostAuthRequest: request_id=%lu, state=%d",
              ctx->request.request_id, config->target_state));

    ctx->state = config->target_state;
    ctx->response.buffer_len = 0;
    memset(ctx->response.buffer, 0, sizeof(ctx->response.buffer));

    if (!IsValidBearerToken(ctx->login_authority, sizeof(ctx->login_authority)))
    {
        SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_ACCESS_TOKEN, NULL);
        config->on_http_error_func(ctx);
        return ERROR;
    }

    if (ENGAPIVideoguardGetCardStatus(&card_status) != OK ||
        card_status != CA_CARD_READY ||
        VIDEOGUARD_GetSmartCardID(&smart_card_id) != OK ||
        smart_card_id == 0)
    {
        EPGE_DBG(("SendPostAuthRequest: Smart card is not ready or ID is invalid"));
        SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_SC_ERROR, NULL);
        config->on_http_error_func(ctx);
        return ERROR;
    }

    if (APPBASE_Malloc(sizeof(*request_data), (void **)&request_data) != OK)
    {
        EPGE_DBG(("SendPostAuthRequest: Failed to allocate request data"));
        SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_LOCAL, NULL);
        config->on_http_error_func(ctx);
        return ERROR;
    }

    request_data->header_list = NULL;
    {
        int request_body_length = snprintf((char *)request_data->request_body,
                                           sizeof(request_data->request_body),
                                           "{\"ScNumber\":\"%lu\"}",
                                           (unsigned long)smart_card_id);
        int authorization_header_length = snprintf(
            (char *)request_data->authorization_header,
            sizeof(request_data->authorization_header),
            "Authorization: Bearer %s", (char *)ctx->login_authority);

        if (request_body_length < 0 ||
            (size_t)request_body_length >= sizeof(request_data->request_body) ||
            authorization_header_length < 0 ||
            (size_t)authorization_header_length >= sizeof(request_data->authorization_header))
        {
            EPGE_DBG(("SendPostAuthRequest: Request data exceeds buffer size"));
            FreeSBSHttpsRequestData(request_data);
            SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_LOCAL, NULL);
            config->on_http_error_func(ctx);
            return ERROR;
        }

        headers[2] = (const char *)request_data->authorization_header;
        for (byte_index = 0; headers[byte_index] != NULL; byte_index++)
        {
            header_list = HTTP_API_SlistAppend(request_data->header_list, headers[byte_index]);
            if (header_list == NULL)
            {
                EPGE_DBG(("SendPostAuthRequest: Failed to create request headers"));
                headers_created = FALSE;
                break;
            }
            request_data->header_list = header_list;
        }

        if (!headers_created)
        {
            FreeSBSHttpsRequestData(request_data);
            SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_LOCAL, NULL);
            config->on_http_error_func(ctx);
            return ERROR;
        }

        request_options[0].option_value = request_data->header_list;
        request_options[1].option_value = request_data->request_body;
        request_options[2].option_value = (void *)(uintptr_t)ctx->request.request_timeout;
        request_options[4].option_value = f_subscrmgmt_config.ssl_certificate_path;
        request_options[5].option_value = f_subscrmgmt_config.ssl_certificate_info;

        if (config->global_request_data != NULL)
        {
            *config->global_request_data = request_data;
        }

#ifdef SUBSCRMGMT_REQUEST_DEBUG
         EPGE_DBG(("[HTTP CURL][POST AUTH RAW DEBUG] Prepared request only; upload is not yet confirmed. operation=%s request_id=%lu\nPOST %s",
               ctx->type == SBS_CONTEXT_TYPE_RENEWAL ? "GetRenewalCode" : "ReportNetworkStatus",
             (unsigned long)ctx->request.request_id, (const char *)config->url));
        for (byte_index = 0; headers[byte_index] != NULL; byte_index++)
        {
            EPGE_DBG(("[HTTP CURL][POST AUTH RAW DEBUG] %s", headers[byte_index]));
        }
         EPGE_DBG(("[HTTP CURL][POST AUTH RAW DEBUG] Body-Length: %zu\nBody: %s",
               strlen((const char *)request_data->request_body),
             (const char *)request_data->request_body));
#endif

        status = HTTPCLIENT_SendAsyncRequest(
            (UBYTE *)config->url,
            config->response_callback,
            config->write_callback,
            NULL,
            APPENG_HTTP_REQUEST_METHOD_POST,
            ctx->request.request_id,
            request_options,
            sizeof(request_options) / sizeof(request_options[0]),
            &session_handle
        );

        if (status == OK)
        {
            ctx->request.active_handle = session_handle;
        }
    }

    if (status != OK)
    {
        EPGE_DBG(("SendPostAuthRequest: HTTP request failed"));
        /* Clear global pointer before freeing to prevent use-after-free and double-free */
        if (config->global_request_data != NULL)
        {
            *config->global_request_data = NULL;
        }
        FreeSBSHttpsRequestData(request_data);
        ctx->state = SBS_REQUEST_STATE_IDLE;
        ctx->request.active_handle = NULL;
        SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_LOCAL, NULL);
        config->on_http_error_func(ctx);
    }

    EPGE_DBG(("SendPostAuthRequest: status=%d", status));
    return status;
}

static void RenewalClearDeferredWork(void)
{
    TIMEUTIL_ClearTimer(&f_renewal_start_timer);
    TIMEUTIL_ClearTimer(&f_renewal_activation_timer);
    TIMEUTIL_ClearTimer(&f_renewal_retry_timer);
    RenewalClearNotification();
}

static void RenewalClearNotification(void)
{
    TIMEUTIL_ClearTimer(&f_renewal_notification_timer);
}

static STATUS RenewalScheduleNotification(ULONG request_id)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    STATUS timer_status = ERROR;

    if (request_id == 0 || request_id != ctx->request.request_id)
    {
        return ERROR;
    }

    RenewalClearNotification();
    RenewalClearTransportData();

    f_renewal_notification_timer.delay = 0;
    f_renewal_notification_timer.timer_proc = RenewalNotificationTimerProc;
    f_renewal_notification_timer.userdata = (void *)(uintptr_t)request_id;
    timer_status = TIMEUTIL_SetTimer(&f_renewal_notification_timer);
    if (timer_status != OK)
    {
        EPGE_ERROR_DBG(("RenewalScheduleNotification: Failed to schedule notification for request_id=%lu; result not delivered", request_id));
        RenewalClearNotification();
        RenewalClearSensitiveData();
        RenewalClearLastError();
        if (memset_s(&ctx->result.renewal, sizeof(ctx->result.renewal), 0,
                     sizeof(ctx->result.renewal)) != EOK)
        {
            EPGE_ERROR_DBG(("RenewalScheduleNotification: Failed to clear undelivered result"));
        }
    }
    else
    {
        EPGE_DBG(("RenewalScheduleNotification: queued request_id=%lu", request_id));
    }
    return timer_status;
}

static STATUS RenewalNotificationTimerProc(_out_ TIMEUTIL_TIMER *notification_timer)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG request_id = 0;

    if (notification_timer == NULL)
    {
        return ERROR;
    }
    request_id = (ULONG)(uintptr_t)notification_timer->userdata;
    if (request_id == 0 || request_id != ctx->request.request_id ||
        (ctx->state != SBS_REQUEST_STATE_COMPLETED && ctx->state != SBS_REQUEST_STATE_FAILED))
    {
        EPGE_DBG(("RenewalNotificationTimerProc: Stale notification ignored"));
        return OK;
    }

    RenewalClearNotification();
    EPGE_DBG(("RenewalNotificationTimerProc: delivering request_id=%lu status=%d",
              request_id, ctx->result.renewal.status));
    RenewalNotifyListener(&ctx->result.renewal);

    /* The listener can re-enter and start a new request, which replaces ctx. */
    if (request_id == ctx->request.request_id)
    {
        RenewalClearSensitiveData();
        RenewalClearLastError();
        if (memset_s(&ctx->result.renewal, sizeof(ctx->result.renewal), 0,
                     sizeof(ctx->result.renewal)) != EOK)
        {
            EPGE_ERROR_DBG(("RenewalNotificationTimerProc: Failed to clear delivered result"));
        }
    }
    return OK;
}

static STATUS SendLoginAuthorityRequest(
    SBS_REQUEST_CONTEXT *ctx,
    HTTP_API_ASYNC_NotificationCB_t response_callback,
    HTTP_API_WriteCallback_t write_callback)
{
    STATUS status = ERROR;
    HTTP_API_Handle_t *session_handle = NULL;
    HTTP_OPTION_VALUES request_options[] =
    {
        {HTTP_API_OPT_HTTPHEADER, NULL},
        {HTTP_API_OPT_POSTFIELDS, NULL},
        {HTTP_API_OPT_TIMEOUT, NULL},
        {HTTP_API_OPT_SSLVERSION, (void *)(uintptr_t)HTTP_API_SSLVERSION_TLSv1_2},
        {HTTP_API_OPT_CAPATH, NULL},
        {HTTP_API_OPT_CAINFO, NULL},
        {HTTP_API_OPT_SSL_VERIFYHOST, (void *)(uintptr_t)2},
        {HTTP_API_OPT_SSL_VERIFYPEER, (void *)(uintptr_t)1}
    };

    if (ctx == NULL || response_callback == NULL || write_callback == NULL)
    {
        return ERROR;
    }

    EPGE_DBG(("SendLoginAuthorityRequest: request_id=%lu", ctx->request.request_id));

    ctx->state = SBS_REQUEST_STATE_LOGIN_AUTHORITY;
    request_options[0].option_value = f_subscrmgmt_config.login_authority_headers;
    request_options[1].option_value = f_subscrmgmt_config.login_authority_request_body;
    request_options[2].option_value = (void *)(uintptr_t)ctx->request.request_timeout;
    request_options[4].option_value = f_subscrmgmt_config.ssl_certificate_path;
    request_options[5].option_value = f_subscrmgmt_config.ssl_certificate_info;

    ctx->response.buffer_len = 0;
    memset(ctx->response.buffer, 0, sizeof(ctx->response.buffer));
#ifdef SUBSCRMGMT_REQUEST_DEBUG
        EPGE_DBG(("[HTTP CURL][LOGIN RAW DEBUG] Prepared request only; upload is not yet confirmed. request_id=%lu",
            (unsigned long)ctx->request.request_id));
        EPGE_DBG(("[HTTP CURL][LOGIN RAW DEBUG] POST %s\nContent-Type: application/x-www-form-urlencoded\nBody-Length: %zu\nBody: %s",
           (const char *)f_subscrmgmt_config.urls[SUBSCRMGMT_LOGIN_AUTHORITY_URL],
           strlen((const char *)f_subscrmgmt_config.login_authority_request_body),
            (const char *)f_subscrmgmt_config.login_authority_request_body));
#endif
    status = HTTPCLIENT_SendAsyncRequest(
        f_subscrmgmt_config.urls[SUBSCRMGMT_LOGIN_AUTHORITY_URL],
        response_callback,
        write_callback,
        NULL,
        APPENG_HTTP_REQUEST_METHOD_POST,
        ctx->request.request_id,
        request_options, sizeof(request_options) / sizeof(request_options[0]),
        &session_handle
    );

    if (status == OK)
    {
        ctx->request.active_handle = session_handle;
    }

    if (status != OK)
    {
        EPGE_DBG(("SendLoginAuthorityRequest: HTTP request failed"));
        ctx->state = SBS_REQUEST_STATE_IDLE;
        ctx->request.active_handle = NULL;
        if (ctx->type == SBS_CONTEXT_TYPE_RENEWAL)
        {
        SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_LOCAL, NULL);
        }
    }

    EPGE_DBG(("SendLoginAuthorityRequest: status=%d", status));
    return status;
}

static STATUS RenewalRequestLoginAuthority(void)
{
    return SendLoginAuthorityRequest(&f_renewal_request_context,
                                     RenewalLoginAuthorityCallback,
                                     RenewalLoginAuthorityWriteCallback);
}

static void RenewalFailRequest(RENEWAL_FAILURE_REASON failure_reason)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG failed_request_id = ctx->request.request_id;

    ctx->state = SBS_REQUEST_STATE_FAILED;
    RenewalClearDeferredWork();

    ctx->result.renewal.status = SBS_STATUS_FAILED;
    ctx->result.renewal.failure_reason = failure_reason;
    (void)RenewalScheduleNotification(failed_request_id);
}

static void RenewalScheduleRetry(void)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ScheduleRetry(ctx, &f_renewal_retry_timer, RenewalRetryTimerProc, RenewalRequestOnRetryFailed_Wrapper);
}

/*******************************************************************************
 *  Function Name : FreeSBSHttpsRequestData
 *  Description   : Release resources retained for an asynchronous HTTP request.
 ******************************************************************************/
static void FreeSBSHttpsRequestData(SBS_HTTPS_REQUEST_DATA *request_data)
{
    if (request_data != NULL)
    {
        if (request_data->header_list != NULL)
        {
            HTTP_API_SlistFreeAll(request_data->header_list);
        }
        if (memset_s(request_data, sizeof(*request_data), 0,
                     sizeof(*request_data)) != EOK)
        {
            EPGE_ERROR_DBG(("FreeSBSHttpsRequestData: Failed to clear request data"));
        }
        APIFree(request_data);
    }
}

static void DestroySession(HTTP_API_Handle_t *handle)
{
    if (handle != NULL)
    {
        HTTP_API_SessionDestroy(handle);
    }
}

static void RenewalClearLastError(void)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;

    if (ctx->result.renewal.error_description != NULL)
    {
        APIFree(ctx->result.renewal.error_description);
        ctx->result.renewal.error_description = NULL;
    }
    if (memset_s(ctx->result.renewal.error_code, sizeof(ctx->result.renewal.error_code), 0,
                 sizeof(ctx->result.renewal.error_code)) != EOK)
    {
        EPGE_ERROR_DBG(("RenewalClearLastError: Failed to clear error code"));
    }
    ctx->result.renewal.error_description_count = 0;
}

static void SetLocalErrorCode(SBS_REQUEST_CONTEXT *ctx, const char *error_code,
                              const char *error_description)
{
    RENEWAL_ERROR_DESCRIPTION *description = NULL;

    if (ctx != NULL && ctx->type == SBS_CONTEXT_TYPE_RENEWAL && error_code != NULL)
    {
        RenewalClearLastError();
        (void)strncpy_s((char *)ctx->result.renewal.error_code,
                        sizeof(ctx->result.renewal.error_code),
                        error_code,
                        sizeof(ctx->result.renewal.error_code) - 1U);

        if (error_description != NULL &&
            APPBASE_Malloc(sizeof(*description), (void **)&description) == OK)
        {
            if (strncpy_s((char *)description->language,
                          sizeof(description->language),
                          "eng",
                          sizeof(description->language) - 1U) != EOK ||
                strncpy_s((char *)description->text,
                          sizeof(description->text),
                          error_description,
                          sizeof(description->text) - 1U) != EOK)
            {
                APIFree(description);
                return;
            }
            ctx->result.renewal.error_description = description;
            ctx->result.renewal.error_description_count = 1;
        }
    }
}

/*******************************************************************************
 *  Function Name : SetHttpStatusErrorCode
 *  Description   : Synthesize an "ERR-HTTP-<status>" error code for a non-200
 *                  response whose body is not parsed (undocumented/inconsistent
 *                  shape across status codes) - no description is captured.
 ******************************************************************************/
static void SetHttpStatusErrorCode(SBS_REQUEST_CONTEXT *ctx, ULONG http_status)
{
    char error_code[RENEWAL_ERROR_CODE_LEN];

    (void)snprintf(error_code, sizeof(error_code), "ERR-HTTP-%lu", http_status);
    SetLocalErrorCode(ctx, error_code, NULL);
}

static void RenewalClearSensitiveData(void)
{
    RenewalClearTransportData();
    if (memset_s(f_renewal_request_context.result.renewal.activation_code,
                 sizeof(f_renewal_request_context.result.renewal.activation_code), 0,
                 sizeof(f_renewal_request_context.result.renewal.activation_code)) != EOK)
    {
        EPGE_ERROR_DBG(("RenewalClearSensitiveData: Failed to clear activation code"));
    }
}

static void RenewalClearTransportData(void)
{
    if (memset_s(f_renewal_request_context.login_authority,
                 sizeof(f_renewal_request_context.login_authority), 0,
                 sizeof(f_renewal_request_context.login_authority)) != EOK ||
        memset_s(f_renewal_request_context.response.buffer,
                 sizeof(f_renewal_request_context.response.buffer), 0,
                 sizeof(f_renewal_request_context.response.buffer)) != EOK)
    {
        EPGE_ERROR_DBG(("RenewalClearTransportData: Failed to clear request data"));
    }
    f_renewal_request_context.response.buffer_len = 0;
}



static STATUS RenewalStartTimerProc(_out_ TIMEUTIL_TIMER *start_timer)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG timer_request_id = 0;
    STATUS status = OK;

    if (start_timer == NULL)
    {
        return ERROR;
    }

    timer_request_id = (ULONG)(uintptr_t)start_timer->userdata;

    if (timer_request_id == ctx->request.request_id &&
        ctx->state == SBS_REQUEST_STATE_IDLE)
    {
        status = RenewalRequestLoginAuthority();
        if (status != OK)
        {
            RenewalFailRequest(RENEWAL_FAILURE_REASON_OTHERS);
        }
    }
    else
    {
        EPGE_DBG(("RenewalStartTimerProc: Stale replacement request ignored"));
    }

    return status;
}

static STATUS RenewalScheduleReplacementRequest(void)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG request_id = ctx->request.request_id;

    if (!f_renewal_cancel_pending || !f_renewal_cancel_callback_received ||
        !f_renewal_replacement_ready || request_id == 0)
    {
        return ERROR;
    }

    if (f_renewal_cancelled_request_data != NULL)
    {
        FreeActivationRequestData(f_renewal_cancelled_request_data);
        f_renewal_cancelled_request_data = NULL;
    }
    f_renewal_cancelled_request_id = 0;
    f_renewal_cancel_pending = FALSE;
    f_renewal_cancel_callback_received = FALSE;
    f_renewal_replacement_ready = FALSE;

    f_renewal_start_timer.delay = 0;
    f_renewal_start_timer.timer_proc = RenewalStartTimerProc;
    f_renewal_start_timer.userdata = (void *)(uintptr_t)request_id;
    if (TIMEUTIL_SetTimer(&f_renewal_start_timer) != OK)
    {
        EPGE_DBG(("RenewalScheduleReplacementRequest: Failed to schedule replacement request"));
        ctx->state = SBS_REQUEST_STATE_IDLE;
        RenewalFailRequest(RENEWAL_FAILURE_REASON_OTHERS);
        return ERROR;
    }

    return OK;
}

static void RenewalHandleCancelledRequestCallback(ULONG callback_request_id)
{
    if (!f_renewal_cancel_pending ||
        callback_request_id != f_renewal_cancelled_request_id)
    {
        return;
    }

    f_renewal_cancel_callback_received = TRUE;
    if (f_renewal_replacement_ready)
    {
        (void)RenewalScheduleReplacementRequest();
    }
}

static BOOLEAN RenewalConsumeLostHttpResponse(ULONG request_id)
{
    ULONG lost_request_id = 0;

    if (!f_renewal_lost_http_response_valid)
    {
        return FALSE;
    }

    lost_request_id = (ULONG)(uintptr_t)f_renewal_lost_http_response.user_data;
    if (lost_request_id != request_id)
    {
        return FALSE;
    }

    DestroySession(f_renewal_lost_http_response.handle);
    if (memset_s(&f_renewal_lost_http_response,
                 sizeof(f_renewal_lost_http_response), 0,
                 sizeof(f_renewal_lost_http_response)) != EOK)
    {
        EPGE_ERROR_DBG(("RenewalConsumeLostHttpResponse: Failed to clear lost response"));
    }
    f_renewal_lost_http_response_valid = FALSE;
    return TRUE;
}

static STATUS RenewalActivationTimerProc(_out_ TIMEUTIL_TIMER *activation_timer)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG timer_request_id = 0;
    STATUS status = OK;

    if (activation_timer == NULL)
    {
        return ERROR;
    }

    timer_request_id = (ULONG)(uintptr_t)activation_timer->userdata;

    if (timer_request_id == ctx->request.request_id &&
        ctx->state == SBS_REQUEST_STATE_ACTIVATION_CODE)
    {
        status = RenewalRequestActivationCode();
        if (status != OK)
        {
            RenewalFailRequest(RENEWAL_FAILURE_REASON_OTHERS);
        }
    }
    else
    {
        EPGE_DBG(("RenewalActivationTimerProc: Stale timer ignored"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : LoginAuthorityCallback
 *  Description   : Process a LoginAuthority response on the AppEngine event thread.
 *                  Implements core auth logic shared between Subscription Renewal and Report Network status.
 *                  Parametrizes only the success-path differences via config struct.
 *  Parameters    : handle - HTTP session handle
 *                  event - HTTP_API_ASYNC_Event_t (success/failure)
 *                  status - transport layer status
 *                  user_data - encoded request_id for stale-request detection
 *                  ctx - explicit SBS_REQUEST_CONTEXT pointer (Subscription Renewal or Report Network status)
 *                  next_step - config for success-path (next state, timer, proc, retry func)
 *  Returns       : void
 ******************************************************************************/
static void LoginAuthorityCallback(HTTP_API_Handle_t *handle,
                                   HTTP_API_ASYNC_Event_t event,
                                   SYSTEM_STATUS status,
                                   void *user_data,
                                   SBS_REQUEST_CONTEXT *ctx,
                                   const POST_LOGIN_AUTHORITY_CONFIG *next_step)
{
    ULONG callback_request_id = (ULONG)(uintptr_t)user_data;
    ULONG http_status = 0;
    SYSTEM_STATUS http_api_status = HTTP_API_E_INTERNAL_ERROR;
    UBYTE error_key[RENEWAL_ERROR_CODE_LEN] = {0};
#ifdef SUBSCRMGMT_REQUEST_DEBUG
    UBYTE response_token_type[32] = {0};
    UBYTE response_error[128] = {0};
    UBYTE response_error_description[256] = {0};
    ULONG response_expires_in = 0;
#endif
    BOOLEAN retry_request = FALSE;
    RENEWAL_ERROR_DESCRIPTION *error_descriptions = NULL;
    size_t error_description_count = 0;

    if (ctx == NULL || next_step == NULL)
    {
        EPGE_DBG(("LoginAuthorityCallback: Invalid parameters"));
        return;
    }

    EPGE_DBG(("LoginAuthorityCallback: event=%d, transport_status=%d, callback_req_id=%lu, current_req_id=%lu",
              event, status, callback_request_id, ctx->request.request_id));

    /* Stale-request detection: callback for a cancelled/replaced request.
     * Each request gets unique request_id; stale callbacks have mismatched ID.
     * Safe check before accessing context fields. */
    if (callback_request_id != ctx->request.request_id)
    {
        EPGE_DBG(("LoginAuthorityCallback: Stale callback ignored"));
        DestroySession(handle);
        return;
    }

    /* This handle's transfer has completed; clear it before any follow-up request. */
    ctx->request.active_handle = NULL;

#ifdef SUBSCRMGMT_REQUEST_DEBUG
        EPGE_DBG(("[HTTP CURL][LOGIN RAW DEBUG] Received response request_id=%lu event=%d transport_status=0x%08lx body_len=%lu\nBody: %.*s",
           (unsigned long)callback_request_id, (int)event, (unsigned long)status,
           (unsigned long)ctx->response.buffer_len, (int)ctx->response.buffer_len,
            (const char *)ctx->response.buffer));
#endif

#ifdef SUBSCRMGMT_REQUEST_DEBUG
    if (ctx->response.buffer_len > 0)
    {
        const char *token_status =
            (FindJsonValueStart(ctx->response.buffer, (const UBYTE *)"access_token") != NULL) ?
            "<redacted>" : "<missing>";
        BOOLEAN token_type_found = ExtractJsonStringValue(
            ctx->response.buffer, (const UBYTE *)"token_type",
            response_token_type, sizeof(response_token_type));
        BOOLEAN expires_in_found = ExtractJsonNumericValue(
            ctx->response.buffer, (const UBYTE *)"expires_in", &response_expires_in);
        BOOLEAN error_found = ExtractJsonStringValue(
            ctx->response.buffer, (const UBYTE *)"error",
            response_error, sizeof(response_error));
        BOOLEAN error_description_found = ExtractJsonStringValue(
            ctx->response.buffer, (const UBYTE *)"error_description",
            response_error_description, sizeof(response_error_description));

        EPGE_DBG(("LoginAuthorityCallback: response body: access_token=%s, token_type=%s, expires_in=%lu (present=%d), error=%s, error_description=%s, body_len=%lu",
                  token_status,
                  token_type_found ? (const char *)response_token_type : "<missing>",
                  response_expires_in,
                  expires_in_found,
                  error_found ? (const char *)response_error : "<missing>",
                  error_description_found ? (const char *)response_error_description : "<missing>",
                  ctx->response.buffer_len));
    }
#endif

    if (event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
    {
        http_api_status = HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, &http_status);
        if (ctx->type == SBS_CONTEXT_TYPE_NETWORK_STATUS && http_api_status == HTTP_API_E_OK)
        {
            ctx->last_http_status = http_status;
        }
        EPGE_DBG(("LoginAuthorityCallback: Download succeeded, http_status=%lu, response_len=%lu",
                  http_status, ctx->response.buffer_len));
        if (http_api_status != HTTP_API_E_OK)
        {
            EPGE_DBG(("LoginAuthorityCallback: Failed to obtain HTTP response code: status=%d",
                      http_api_status));
            retry_request = TRUE;
        }
        else if (http_status != 200)
        {
            EPGE_DBG(("LoginAuthorityCallback: HTTP error %lu, scheduling retry", http_status));
            /* Non-200 bodies are inconsistent/undocumented across status codes; synthesize
               the error code from the HTTP status alone, no body parsing. Renewal-only to
               avoid union overlay for Report Network Status. */
            if (ctx->type == SBS_CONTEXT_TYPE_RENEWAL)
            {
                SetHttpStatusErrorCode(ctx, http_status);
            }
            /* Report Network Status: Do not parse error responses to prevent union member corruption and leaks */
            retry_request = TRUE;
        }
        else if (ctx->response.buffer_len > 0)
        {
            /* HTTP 200 - check for JSON error field (business-level error) */
            if (ExtractJsonStringValue(ctx->response.buffer, (const UBYTE *)"error",
                                       error_key, sizeof(error_key)))
            {
                EPGE_DBG(("LoginAuthorityCallback: HTTP 200 but server returned error response"));

                /* Parse error response only for Subscription Renewal to avoid union overlay for Report Network Status.
                   Check context type to differentiate Renewal from Network Status flows */
                if (ctx->type == SBS_CONTEXT_TYPE_RENEWAL)
                {
                    /* Undocumented edge case (LoginAuthority never documents HTTP 200 + error);
                       copy the already-extracted flat error string directly, no description. */
                    RenewalClearLastError();
                    (void)strncpy_s((char *)ctx->result.renewal.error_code,
                                    sizeof(ctx->result.renewal.error_code),
                                    (const char *)error_key, sizeof(ctx->result.renewal.error_code) - 1U);
                    EPGE_DBG(("LoginAuthorityCallback: error_code=%s",
                              (const char *)ctx->result.renewal.error_code));
                }
                else
                {
                    /* Do not populate renewal error descriptions for the network-status flow. */
                    EPGE_DBG(("LoginAuthorityCallback: Report Network Status treats HTTP 200 + error as terminal failure, no details parsed"));
                }

                ctx->state = SBS_REQUEST_STATE_FAILED;
                /* Leave flow-specific cleanup to the calling response processor. */
                retry_request = FALSE;  /* Treat as terminal failure, not retry */
                
            }
            else
            {
                /* Success response - extract access_token */
                if (ExtractJsonStringValue(ctx->response.buffer, (const UBYTE *)"access_token",
                                           ctx->login_authority, sizeof(ctx->login_authority)) &&
                    IsValidBearerToken(ctx->login_authority, sizeof(ctx->login_authority)))
                {
                    EPGE_DBG(("LoginAuthorityCallback: access_token received (len=%d)",
                              (int)strlen((char *)ctx->login_authority)));

                    /* Reset for next step */
                    ctx->request.retry_count = 0;

                    /* Schedule the configured next step on an AppEngine timer. */
                    ctx->state = next_step->next_state;
                    next_step->timer->delay = 0;
                    next_step->timer->timer_proc = next_step->timer_proc;
                    next_step->timer->userdata = (void *)(uintptr_t)ctx->request.request_id;
                    if (TIMEUTIL_SetTimer(next_step->timer) != OK)
                    {
                        EPGE_DBG(("LoginAuthorityCallback: Failed to schedule next step"));
                        /* Only populate error code for Subscription Renewal to prevent union member corruption for Report Network Status */
                        if (ctx->type == SBS_CONTEXT_TYPE_RENEWAL)
                        {
                            SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_LOCAL, NULL);
                        }
                        retry_request = TRUE;
                    }
                }
                else
                {
                    /* Missing or invalid tokens must not reach an HTTP header. */
                    EPGE_DBG(("LoginAuthorityCallback: Missing or invalid access_token"));
                    /* Only populate error code for Subscription Renewal to prevent union member corruption for Report Network Status */
                    if (ctx->type == SBS_CONTEXT_TYPE_RENEWAL)
                    {
                        SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_ACCESS_TOKEN, NULL);
                    }
                    else
                    {
                        ReportNetworkStatusClearSensitiveData();
                        ReportNetworkStatusRecordResult(FALSE, (const UBYTE *)SUBSCRMGMT_ERROR_ACCESS_TOKEN);
                    }
                    ctx->state = SBS_REQUEST_STATE_FAILED;
                    retry_request = FALSE;  /* Intentionally do not retry an invalid or missing token. */
                }
            }
        }
        else
        {
            EPGE_DBG(("LoginAuthorityCallback: Empty response, scheduling retry"));
            retry_request = TRUE;
        }
    }
    else
    {
        /* HTTP request failed - network error, timeout, etc. */
        EPGE_DBG(("LoginAuthorityCallback: Request failed (event=%d), scheduling retry", event));
        retry_request = TRUE;
    }

    DestroySession(handle);
    if (retry_request)
    {
        next_step->schedule_retry_func();
    }
    EPGE_DBG(("LoginAuthorityCallback: complete"));
}

/*******************************************************************************
 *  Function Name : RenewalPostHttpResponse
 *  Description   : Post authentication or activation-code completion to the AppEngine
 *                  event thread. If posting fails, retain the response for the next
 *                  renewal request to handle.
 ******************************************************************************/
static void RenewalPostHttpResponse(HTTP_API_Handle_t *handle,
                                    HTTP_API_ASYNC_Event_t event,
                                    SYSTEM_STATUS status,
                                    void *user_data,
                                    BOOLEAN activation_code)
{
    RENEWAL_HTTP_RESPONSE response = {0};

    response.handle = handle;
    response.event = event;
    response.status = status;
    response.user_data = user_data;
    response.activation_code = activation_code;
    if (APISendSelfEvent(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE,
                         &response, sizeof(response)) != OK)
    {
        EPGE_ERROR_DBG(("RenewalPostHttpResponse: Failed to post renewal HTTP response"));
        f_renewal_lost_http_response = response;
        f_renewal_lost_http_response_valid = TRUE;
    }
}

static void RenewalLoginAuthorityCallback(HTTP_API_Handle_t *handle,
                                          HTTP_API_ASYNC_Event_t event,
                                          SYSTEM_STATUS status,
                                          void *user_data)
{
    RenewalPostHttpResponse(handle, event, status, user_data, FALSE);
}

static void RenewalActivationCodeCallback(HTTP_API_Handle_t *handle,
                                          HTTP_API_ASYNC_Event_t event,
                                          SYSTEM_STATUS status,
                                          void *user_data)
{
    RenewalPostHttpResponse(handle, event, status, user_data, TRUE);
}

STATUS SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(ULONG event, void *payload)
{
    RENEWAL_HTTP_RESPONSE *response = (RENEWAL_HTTP_RESPONSE *)payload;

    if (event != AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE || response == NULL)
    {
        return ERROR;
    }

    if (response->activation_code)
    {
        RenewalProcessActivationCodeResponse(response->handle, response->event,
                                             response->status, response->user_data);
    }
    else
    {
        RenewalProcessLoginAuthorityResponse(response->handle, response->event,
                                             response->status, response->user_data);
    }
    return OK;
}

static void RenewalProcessLoginAuthorityResponse(HTTP_API_Handle_t *handle,
                                                 HTTP_API_ASYNC_Event_t event,
                                                 SYSTEM_STATUS status,
                                                 void *user_data)
{
    static const POST_LOGIN_AUTHORITY_CONFIG next_step = {
        .next_state = SBS_REQUEST_STATE_ACTIVATION_CODE,
        .timer = &f_renewal_activation_timer,
        .timer_proc = RenewalActivationTimerProc,
        .schedule_retry_func = RenewalScheduleRetry
    };

    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG callback_request_id = (ULONG)(uintptr_t)user_data;

    /* Call generic implementation with Subscription Renewal context and config */
    LoginAuthorityCallback(handle, event, status, user_data, ctx, &next_step);

    /* The generic callback ignores stale HTTP completions; don't let their wrapper
       report a terminal state belonging to a newer request. */
    if (callback_request_id != ctx->request.request_id)
    {
        EPGE_DBG(("RenewalProcessLoginAuthorityResponse: Stale callback post-processing ignored"));
        RenewalHandleCancelledRequestCallback(callback_request_id);
        return;
    }

    /* Subscription Renewal-specific post-processing for terminal failures */
    if (ctx->state == SBS_REQUEST_STATE_FAILED)
    {
        RenewalClearDeferredWork();
        RenewalClearSensitiveData();

        /* Prepare the terminal result for deferred listener notification. */
        ctx->result.renewal.status = SBS_STATUS_FAILED;
        ctx->result.renewal.failure_reason = RENEWAL_FAILURE_REASON_OTHERS;
        ctx->request.retry_count = 0;

        /* Schedule listener notification as in activation completion. */
        (void)RenewalScheduleNotification(callback_request_id);
    }
}

/*******************************************************************************
 *  Function Name : RenewalProcessActivationCodeResponse
 *  Description   : Process the GetRenewalCode response on the AppEngine event thread.
 *                  The documented HTTP 200 business result is carried by isSuccess;
 *                  transport and HTTP failures are retried.
 *                  Success response: {"isSuccess": true, "code": "123456", "error": null}
 *                  Failure response: {"isSuccess": false, "code": "", "error": {"code": "ERR-30",
 *                   "description": {"eng": "...", "ara": "...", "spa": "...", "fra": "..."}}}
 ******************************************************************************/
static void RenewalProcessActivationCodeResponse(HTTP_API_Handle_t *handle,
                                                 HTTP_API_ASYNC_Event_t event,
                                                 SYSTEM_STATUS status,
                                                 void *user_data)
{
    RENEWAL_REQUEST_CONTEXT *ctx = &f_renewal_request_context;
    ULONG callback_request_id = (ULONG)(uintptr_t)user_data;
    ULONG issued_at = 0;
    ULONG expiry_time = 0;
    ULONG http_status = 0;
    SYSTEM_STATUS http_api_status = HTTP_API_E_INTERNAL_ERROR;
    BOOLEAN retry_request = FALSE;
    BOOLEAN notify_result = FALSE;
    SBS_HTTPS_REQUEST_DATA *completed_request_data = NULL;

    EPGE_DBG(("RenewalProcessActivationCodeResponse: event=%d, transport_status=%d, callback_req_id=%lu, current_req_id=%lu",
                    event, status, callback_request_id, ctx->request.request_id));

    /* Check if this callback is for the current request (not stale/cancelled) */
    if (callback_request_id != ctx->request.request_id)
    {
        EPGE_DBG(("RenewalProcessActivationCodeResponse: Stale callback ignored"));
        DestroySession(handle);
        RenewalHandleCancelledRequestCallback(callback_request_id);
        EPGE_EXIT_DBG(("RenewalProcessActivationCodeResponse"));
        return;
    }

    /* This handle's transfer has completed; clear it. */
    ctx->request.active_handle = NULL;
    completed_request_data = f_renewal_activation_request_data;
    f_renewal_activation_request_data = NULL;

#ifdef SUBSCRMGMT_REQUEST_DEBUG
        EPGE_DBG(("[HTTP CURL][POST AUTH RAW DEBUG] Received response operation=GetRenewalCode request_id=%lu event=%d transport_status=0x%08lx body_len=%lu\nBody: %.*s",
           (unsigned long)callback_request_id, (int)event, (unsigned long)status,
           (unsigned long)ctx->response.buffer_len, (int)ctx->response.buffer_len,
            (const char *)ctx->response.buffer));
#endif

    if (event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
    {
        http_api_status = HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, &http_status);
        EPGE_DBG(("RenewalProcessActivationCodeResponse: Download succeeded, http_status=%lu, response_len=%lu",
              http_status, ctx->response.buffer_len));
        if (http_api_status != HTTP_API_E_OK)
        {
            EPGE_DBG(("RenewalProcessActivationCodeResponse: Failed to obtain HTTP response code: status=%d",
                      http_api_status));
            retry_request = TRUE;
        }

        else if (http_status != 200)
        {
            EPGE_DBG(("RenewalProcessActivationCodeResponse: HTTP error %lu, scheduling retry", http_status));
            /* This endpoint always returns HTTP 200 per spec; any other status is
               undocumented, so its body is not parsed - synthesize from status alone. */
            SetHttpStatusErrorCode(ctx, http_status);
            retry_request = TRUE;
        }
        else if (ctx->response.buffer_len > 0)
        {
            BOOLEAN is_success = FALSE;

            if (!ExtractJsonBooleanValue(ctx->response.buffer, (const UBYTE *)"isSuccess", &is_success))
            {
                /* isSuccess missing entirely -> malformed/unexpected payload, treat as failure defensively */
                EPGE_DBG(("RenewalProcessActivationCodeResponse: isSuccess field missing/unparseable"));
                SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_INVALID_RESPONSE, NULL);
                ctx->state = SBS_REQUEST_STATE_FAILED;
                RenewalClearDeferredWork();

                ctx->result.renewal.status = SBS_STATUS_FAILED;
                ctx->result.renewal.failure_reason = RENEWAL_FAILURE_REASON_OTHERS;
                notify_result = TRUE;
            }
            else if (!is_success)
            {
                EPGE_DBG(("RenewalProcessActivationCodeResponse: HTTP 200 but isSuccess=false"));

                /* Parse nested error code and description for UI display - store directly in result union */
                ParseErrorResponse(ctx->response.buffer,
                                          ctx->result.renewal.error_code, sizeof(ctx->result.renewal.error_code),
                                          &ctx->result.renewal.error_description, 
                                          &ctx->result.renewal.error_description_count);

                EPGE_DBG(("RenewalProcessActivationCodeResponse: error_code=%s",
                          (const char *)ctx->result.renewal.error_code));

                ctx->state = SBS_REQUEST_STATE_FAILED;
                RenewalClearDeferredWork();

                ctx->result.renewal.status = SBS_STATUS_FAILED;
                ctx->result.renewal.failure_reason = RENEWAL_FAILURE_REASON_NW_ILLIGITIMATE_USAGE;
                notify_result = TRUE;
            }
            else
            {
                /* isSuccess == true: extract code; iat/exp kept for forward-compat, not in current payload */
                if (ExtractJsonStringValue(ctx->response.buffer, (const UBYTE *)"code",
                                                  ctx->result.renewal.activation_code, sizeof(ctx->result.renewal.activation_code)) &&
                                                  ctx->result.renewal.activation_code[0] != '\0')
                {
                    if (!ExtractJsonNumericValue(ctx->response.buffer, (const UBYTE *)"iat", &issued_at))
                    {
                        EPGE_DBG(("RenewalProcessActivationCodeResponse: Warning - iat not found in response"));
                    }
                    if (!ExtractJsonNumericValue(ctx->response.buffer, (const UBYTE *)"exp", &expiry_time))
                    {
                        EPGE_DBG(("RenewalProcessActivationCodeResponse: Warning - exp not found in response"));
                    }

                    EPGE_DBG(("RenewalProcessActivationCodeResponse: code=%s, iat=%lu, exp=%lu",
                              ctx->result.renewal.activation_code, issued_at, expiry_time));

                    RenewalClearLastError();
                    ctx->state = SBS_REQUEST_STATE_COMPLETED;
                    RenewalClearDeferredWork();

                    ctx->result.renewal.status = SBS_STATUS_SUCCESS;
                    ctx->result.renewal.failure_reason = RENEWAL_FAILURE_REASON_NONE;
                    ctx->result.renewal.activation_code_generation_date = issued_at;
                    ctx->result.renewal.activation_code_expiry_date = expiry_time;
                    notify_result = TRUE;
                }
                else
                {
                    /* code is missing or empty - invalid response format */
                    EPGE_DBG(("RenewalProcessActivationCodeResponse: code missing or empty in response"));
                    SetLocalErrorCode(ctx, SUBSCRMGMT_ERROR_MISSING_CODE, NULL);
                    ctx->state = SBS_REQUEST_STATE_FAILED;
                    RenewalClearDeferredWork();
                    
                    ctx->result.renewal.status = SBS_STATUS_FAILED;
                    ctx->result.renewal.failure_reason = RENEWAL_FAILURE_REASON_OTHERS;
                    notify_result = TRUE;
                }
            }
        }
        else
        {
            EPGE_DBG(("RenewalProcessActivationCodeResponse: Empty response, scheduling retry"));
            retry_request = TRUE;
        }
    }
    else
    {
        /* HTTP request failed - network error, timeout, etc. */
        EPGE_DBG(("RenewalProcessActivationCodeResponse: Request failed (event=%d), scheduling retry", event));
        retry_request = TRUE;
    }

    DestroySession(handle);
    FreeActivationRequestData(completed_request_data);
    if (retry_request)
    {
        RenewalScheduleRetry();
    }
    else if (notify_result)
    {
        (void)RenewalScheduleNotification(callback_request_id);
    }
    EPGE_DBG(("RenewalProcessActivationCodeResponse"));
}

/*******************************************************************************
 *  Function Name : RenewalRequestActivationCode
 *  Description   : Configure the renewal activation-code endpoint, state, callbacks
 *                  and failure handler, then delegate to SendPostAuthRequest.
 ******************************************************************************/
static STATUS RenewalRequestActivationCode(void)
{
    POST_AUTH_REQUEST_CONFIG config = {
        .target_state = SBS_REQUEST_STATE_ACTIVATION_CODE,
        .url = f_subscrmgmt_config.urls[SUBSCRMGMT_RENEWAL_ACTIVATION_CODE_URL],
        .response_callback = RenewalActivationCodeCallback,
        .write_callback = RenewalActivationCodeWriteCallback,
        .global_request_data = &f_renewal_activation_request_data,
        .on_http_error_func = RenewalRequestOnRetryFailed
    };
    return SendPostAuthRequest(&f_renewal_request_context, &config);
}

/*** ====== Report Network Status SPECIFIC FUNCTION IMPLEMENTATIONS ====== ***/

/*******************************************************************************
 *  Function Name : ReportNetworkStatusRecordResult
 *  Description   : Publish a timestamped network-status result, copying the supplied
 *                  HTTP status or local error code on failure.
 *  Parameters    : success - TRUE if request completed successfully
 *                  http_status - optional failure-code string; ignored on success
 *  Returns       : void
 ******************************************************************************/
static void ReportNetworkStatusRecordResult(BOOLEAN success, const UBYTE *http_status)
{
    size_t error_code_len = 0;
    REPORT_NETWORK_STATUS_RESULT new_result = {0};

    if (ENGAPIAppBaseGetCurrentLocalTimeAsLong(&new_result.timestamp) != OK)
    {
        EPGE_ERROR_DBG(("ReportNetworkStatusRecordResult: Failed to obtain local time"));
    }

    if (success)
    {
        new_result.status = SBS_STATUS_SUCCESS;
    }
    else
    {
        new_result.status = SBS_STATUS_FAILED;

        if (http_status != NULL)
        {
            /* Copy the failure code and terminate at the actual end of the string. */
            error_code_len = strlen((const char *)http_status);
            if (error_code_len >= sizeof(new_result.error_code))
            {
                /* Reserve space for the terminator when truncating the failure code. */
                error_code_len = sizeof(new_result.error_code) - 1U;
            }
            if (memcpy_s(new_result.error_code, sizeof(new_result.error_code),
                         http_status, error_code_len) != EOK)
            {
                EPGE_ERROR_DBG(("ReportNetworkStatusRecordResult: Failed to copy http status"));
                error_code_len = 0;
            }
            /* Null-terminator at actual end of copied string, not at buffer boundary */
            new_result.error_code[error_code_len] = '\0';
        }
    }

    f_report_network_status_result = new_result;

    EPGE_DBG(("ReportNetworkStatusRecordResult: timestamp=%lu, status=%d, http_status=%s",
              new_result.timestamp,
              new_result.status,
              (http_status != NULL) ? (const char *)http_status : ""));
}

static void ReportNetworkStatusClearDeferredWork(void)
{
    TIMEUTIL_ClearTimer(&f_report_network_status_report_timer);
    TIMEUTIL_ClearTimer(&f_report_network_status_retry_timer);
    TIMEUTIL_ClearTimer(&f_report_network_status_response_timer);
}

/* Scrub the Bearer token and response body from memory once the flow reaches a
   terminal state (success or final failure) for security. */
static void ReportNetworkStatusClearSensitiveData(void)
{
    if (memset_s(f_report_network_status_context.login_authority,
                 sizeof(f_report_network_status_context.login_authority), 0,
                 sizeof(f_report_network_status_context.login_authority)) != EOK ||
        memset_s(f_report_network_status_context.response.buffer,
                 sizeof(f_report_network_status_context.response.buffer), 0,
                 sizeof(f_report_network_status_context.response.buffer)) != EOK)
    {
        EPGE_ERROR_DBG(("ReportNetworkStatusClearSensitiveData: Failed to clear sensitive data"));
    }
    f_report_network_status_context.response.buffer_len = 0;
}

/* Terminal failure path: no retries left (or a retry attempt failed synchronously).
   Records diagnostics but does not notify any listener (silent background operation).
   Takes optional context for logging (used when called from max-retries handler). */
static void ReportNetworkStatusFailRequest(SBS_REQUEST_CONTEXT *ctx)
{
    REPORT_NETWORK_STATUS_REQUEST_CONTEXT *network_ctx = &f_report_network_status_context;
    UBYTE http_status_str[HTTP_STATUS_STRING_BUFFER_SIZE] = {0};

    if (ctx == NULL)
    {
        ctx = network_ctx;
    }

    if (ctx->last_http_status > 0)
    {
        EPGE_DBG(("ReportNetworkStatusFailRequest: Max retries exceeded, last_http_status=%lu",
                  ctx->last_http_status));
        (void)snprintf((char *)http_status_str, sizeof(http_status_str), "%lu", ctx->last_http_status);
    }

    network_ctx->state = SBS_REQUEST_STATE_FAILED;
    ReportNetworkStatusClearDeferredWork();
    ReportNetworkStatusClearSensitiveData();
    ReportNetworkStatusRecordResult(FALSE,
                                    (http_status_str[0] != '\0') ?
                                    http_status_str :
                                    (const UBYTE *)SUBSCRMGMT_ERROR_LOCAL);
}

/* Adapter for ScheduleRetry callback (requires no-arg signature) */
static void ReportNetworkStatusFailRequest_Wrapper(void)
{
    ReportNetworkStatusFailRequest(NULL);
}

static void ReportNetworkStatusScheduleRetry(void)
{
    REPORT_NETWORK_STATUS_REQUEST_CONTEXT *ctx = &f_report_network_status_context;
    ScheduleRetry(ctx, &f_report_network_status_retry_timer, 
                  ReportNetworkStatusRetryTimerProc, ReportNetworkStatusFailRequest_Wrapper);
}

static STATUS ReportNetworkStatusRetryTimerProc(_out_ TIMEUTIL_TIMER *retry_timer)
{
    REPORT_NETWORK_STATUS_REQUEST_CONTEXT *ctx = &f_report_network_status_context;
    ULONG timer_request_id = 0;

    if (retry_timer == NULL)
    {
        return ERROR;
    }

    timer_request_id = (ULONG)(uintptr_t)retry_timer->userdata;

    if (timer_request_id == ctx->request.request_id)
    {
        ReportNetworkStatusHandleRetry();
    }
    else
    {
        EPGE_DBG(("ReportNetworkStatusRetryTimerProc: Stale timer ignored"));
    }

    return OK;
}

/* Delegator for ReportNetworkStatusHandleRetry using generic handler */
static void ReportNetworkStatusHandleRetry(void)
{
    static const RETRY_HANDLER_CONFIG retry_config = {
        .login_authority_state = SBS_REQUEST_STATE_LOGIN_AUTHORITY,
        .activation_network_state = SBS_REQUEST_STATE_NETWORK_STATUS,
        .request_login_authority_func = ReportNetworkStatusRequestLoginAuthority,
        .request_second_step_func = ReportNetworkStatusRequestReport,
        .handle_max_retries_func = (void (*)(SBS_REQUEST_CONTEXT *))ReportNetworkStatusFailRequest,
        .handle_request_failure_func = ReportNetworkStatusFailRequest_Wrapper
    };
    
    HandleRetry(&f_report_network_status_context, &retry_config);
}

static size_t RenewalLoginAuthorityWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream)
{
    size_t result = 0;
    EPGE_DBG(("RenewalLoginAuthorityWriteCallback: Delegating... size=%zu, nmemb=%zu", size, nmemb));
    result = WriteCallback(ptr, size, nmemb, stream, &f_renewal_request_context);
    EPGE_DBG(("RenewalLoginAuthorityWriteCallback: Wrote %zu bytes", result));
    return result;
}

static size_t RenewalActivationCodeWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream)
{
    size_t result = 0;
    EPGE_DBG(("RenewalActivationCodeWriteCallback: Delegating... size=%zu, nmemb=%zu", size, nmemb));
    result = WriteCallback(ptr, size, nmemb, stream, &f_renewal_request_context);
    EPGE_DBG(("RenewalActivationCodeWriteCallback: Wrote %zu bytes", result));
    return result;
}

static size_t ReportNetworkStatusLoginAuthorityWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream)
{
    size_t result = 0;
    EPGE_DBG(("ReportNetworkStatusLoginAuthorityWriteCallback: Delegating... size=%zu, nmemb=%zu", size, nmemb));
    result = WriteCallback(ptr, size, nmemb, stream, &f_report_network_status_context);
    EPGE_DBG(("ReportNetworkStatusLoginAuthorityWriteCallback: Wrote %zu bytes", result));
    return result;
}

static size_t ReportNetworkStatusWriteCallback(void *ptr, size_t size, size_t nmemb, void *stream)
{
    size_t result = 0;
    EPGE_DBG(("ReportNetworkStatusWriteCallback: Delegating... size=%zu, nmemb=%zu", size, nmemb));
    result = WriteCallback(ptr, size, nmemb, stream, &f_report_network_status_context);
    EPGE_DBG(("ReportNetworkStatusWriteCallback: Wrote %zu bytes", result));
    return result;
}

static STATUS ReportNetworkStatusReportTimerProc(_out_ TIMEUTIL_TIMER *report_timer)
{
    REPORT_NETWORK_STATUS_REQUEST_CONTEXT *ctx = &f_report_network_status_context;
    ULONG timer_request_id = 0;
    STATUS status = OK;

    if (report_timer == NULL)
    {
        return ERROR;
    }

    timer_request_id = (ULONG)(uintptr_t)report_timer->userdata;

    if (timer_request_id == ctx->request.request_id &&
        ctx->state == SBS_REQUEST_STATE_NETWORK_STATUS)
    {
        status = ReportNetworkStatusRequestReport();
        if (status != OK)
        {
            ReportNetworkStatusFailRequest(NULL);
        }
    }
    else
    {
        EPGE_DBG(("ReportNetworkStatusReportTimerProc: Stale timer ignored"));
    }

    return status;
}

static STATUS ReportNetworkStatusResponseTimerProc(_out_ TIMEUTIL_TIMER *response_timer)
{
    NETWORK_HTTP_RESPONSE response = {0};
    BOOLEAN response_valid = FALSE;
    STATUS status = ERROR;

    if (response_timer == NULL ||
        (ULONG)(uintptr_t)response_timer->userdata != f_report_network_status_context.request.request_id)
    {
        return ERROR;
    }

    response_timer->delay = 1;
    status = TIMEUTIL_SetTimer(response_timer);
    if (status != OK)
    {
        EPGE_ERROR_DBG(("ReportNetworkStatusResponseTimerProc: Failed to rearm response timer"));
    }

    if (__sync_bool_compare_and_swap(&f_report_network_status_unposted_response_valid, 1, 0))
    {
        response = f_report_network_status_unposted_response;
        response_valid = TRUE;
    }

    if (response_valid)
    {
        (void)SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE,
                                                             &response);
    }
    return status;
}

/*******************************************************************************
 *  Function Name : ReportNetworkStatusPostHttpResponse
 *  Description   : Post authentication or report completion to the AppEngine event
 *                  thread. If posting fails, retain the response for replay by the
 *                  network-status response poll timer.
 ******************************************************************************/
static void ReportNetworkStatusPostHttpResponse(HTTP_API_Handle_t *handle,
                                                HTTP_API_ASYNC_Event_t event,
                                                SYSTEM_STATUS status,
                                                void *user_data,
                                                BOOLEAN report)
{
    NETWORK_HTTP_RESPONSE response = {0};

    response.handle = handle;
    response.event = event;
    response.status = status;
    response.user_data = user_data;
    response.report = report;
    if (APISendSelfEvent(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE,
                         &response, sizeof(response)) != OK)
    {
        EPGE_ERROR_DBG(("ReportNetworkStatusPostHttpResponse: Failed to post network HTTP response"));
        f_report_network_status_unposted_response = response;
        (void)__sync_bool_compare_and_swap(&f_report_network_status_unposted_response_valid, 0, 1);
    }
}

static void ReportNetworkStatusLoginAuthorityCallback(HTTP_API_Handle_t *handle,
                                                      HTTP_API_ASYNC_Event_t event,
                                                      SYSTEM_STATUS status,
                                                      void *user_data)
{
    ReportNetworkStatusPostHttpResponse(handle, event, status, user_data, FALSE);
}

static void ReportNetworkStatusReportCallback(HTTP_API_Handle_t *handle,
                                              HTTP_API_ASYNC_Event_t event,
                                              SYSTEM_STATUS status,
                                              void *user_data)
{
    ReportNetworkStatusPostHttpResponse(handle, event, status, user_data, TRUE);
}

STATUS SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(ULONG event, void *payload)
{
    NETWORK_HTTP_RESPONSE *response = (NETWORK_HTTP_RESPONSE *)payload;

    if (event != AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE || response == NULL)
    {
        return ERROR;
    }

    if (response->report)
    {
        ReportNetworkStatusProcessReportResponse(response->handle, response->event,
                                                 response->status, response->user_data);
    }
    else
    {
        ReportNetworkStatusProcessLoginAuthorityResponse(response->handle, response->event,
                                                         response->status, response->user_data);
    }
    return OK;
}

static void ReportNetworkStatusProcessLoginAuthorityResponse(HTTP_API_Handle_t *handle,
                                                             HTTP_API_ASYNC_Event_t event,
                                                             SYSTEM_STATUS status,
                                                             void *user_data)
{
    static const POST_LOGIN_AUTHORITY_CONFIG next_step = {
        .next_state = SBS_REQUEST_STATE_NETWORK_STATUS,
        .timer = &f_report_network_status_report_timer,
        .timer_proc = ReportNetworkStatusReportTimerProc,
        .schedule_retry_func = ReportNetworkStatusScheduleRetry
    };
    
    /* Call generic implementation with Report Network Status context and config */
    LoginAuthorityCallback(handle, event, status, user_data,
                           &f_report_network_status_context, &next_step);

    if ((ULONG)(uintptr_t)user_data != f_report_network_status_context.request.request_id)
    {
        return;
    }
    if (f_report_network_status_context.state == SBS_REQUEST_STATE_FAILED)
    {
        TIMEUTIL_ClearTimer(&f_report_network_status_response_timer);
    }
    
    /* Report Network Status -specific post-processing: record HTTP status for diagnostics */
    if (f_report_network_status_context.state != SBS_REQUEST_STATE_IDLE)
    {
        /* Track HTTP status for diagnostics recording */
        f_report_network_status_context.last_http_status = 
            (event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED) ? 
            f_report_network_status_context.last_http_status : 0;
    }
}

/*******************************************************************************
 *  Function Name : ReportNetworkStatusProcessReportResponse
 *  Description   : Process report completion on the AppEngine event thread.
 *                  Record success for HTTP 200 or schedule retries on failure,
 *                  releasing completed request resources. No listener is notified.
 ******************************************************************************/
static void ReportNetworkStatusProcessReportResponse(HTTP_API_Handle_t *handle,
                                                    HTTP_API_ASYNC_Event_t event,
                                                    SYSTEM_STATUS status,
                                                    void *user_data)
{
    REPORT_NETWORK_STATUS_REQUEST_CONTEXT *ctx = &f_report_network_status_context;
    ULONG callback_request_id = (ULONG)(uintptr_t)user_data;
    ULONG http_status = 0;
    SYSTEM_STATUS http_api_status = HTTP_API_E_INTERNAL_ERROR;
    BOOLEAN retry_request = FALSE;

    EPGE_DBG(("ReportNetworkStatusProcessReportResponse: event=%d, transport_status=%d, callback_req_id=%lu, current_req_id=%lu",
              event, status, callback_request_id, ctx->request.request_id));

    if (callback_request_id != ctx->request.request_id)
    {
        EPGE_DBG(("ReportNetworkStatusProcessReportResponse: Stale callback ignored"));
        DestroySession(handle);
        return;
    }

    ctx->request.active_handle = NULL;

#ifdef SUBSCRMGMT_REQUEST_DEBUG
        EPGE_DBG(("[HTTP CURL][POST AUTH RAW DEBUG] Received response operation=ReportNetworkStatus request_id=%lu event=%d transport_status=0x%08lx body_len=%lu\nBody: %.*s",
           (unsigned long)callback_request_id, (int)event, (unsigned long)status,
           (unsigned long)ctx->response.buffer_len, (int)ctx->response.buffer_len,
            (const char *)ctx->response.buffer));
#endif

    if (event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
    {
        http_api_status = HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, &http_status);
        ctx->last_http_status = http_status;

        if (http_api_status != HTTP_API_E_OK)
        {
            EPGE_DBG(("ReportNetworkStatusProcessReportResponse: Failed to obtain HTTP response code: status=%d",
                      http_api_status));
            retry_request = TRUE;
        }
        else if (http_status != 200)
        {
            EPGE_DBG(("ReportNetworkStatusProcessReportResponse: HTTP error %lu, scheduling retry", http_status));
            retry_request = TRUE;
        }
        else
        {
            EPGE_DBG(("ReportNetworkStatusProcessReportResponse: HTTP 200, ReportNetworkStatus succeeded"));
            ctx->state = SBS_REQUEST_STATE_COMPLETED;
            ReportNetworkStatusClearDeferredWork();
            ReportNetworkStatusClearSensitiveData();
            ReportNetworkStatusRecordResult(TRUE, NULL);
        }
    }
    else
    {
        EPGE_DBG(("ReportNetworkStatusProcessReportResponse: Request failed (event=%d), scheduling retry", event));
        retry_request = TRUE;
    }

    DestroySession(handle);
    if (f_report_network_status_request_data != NULL)
    {
        FreeNetworkReportRequestData(f_report_network_status_request_data);
        f_report_network_status_request_data = NULL;
    }
    if (retry_request)
    {
        ReportNetworkStatusScheduleRetry();
    }
}

/*******************************************************************************
 *  Function Name : ReportNetworkStatusRequestLoginAuthority
 *  Description   : Send HTTP request to get LoginAuthority access_token.
 ******************************************************************************/
static STATUS ReportNetworkStatusRequestLoginAuthority(void)
{
    return SendLoginAuthorityRequest(&f_report_network_status_context,
                                    ReportNetworkStatusLoginAuthorityCallback,
                                    ReportNetworkStatusLoginAuthorityWriteCallback);
}

/*******************************************************************************
 *  Function Name : ReportNetworkStatusRequestReport
 *  Description   : Configure the network-status endpoint, state, callbacks and
 *                  failure handler, then delegate to SendPostAuthRequest.
 ******************************************************************************/
static STATUS ReportNetworkStatusRequestReport(void)
{
    POST_AUTH_REQUEST_CONFIG config = {
        .target_state = SBS_REQUEST_STATE_NETWORK_STATUS,
        .url = f_subscrmgmt_config.urls[SUBSCRMGMT_NETWORK_STATUS_URL],
        .response_callback = ReportNetworkStatusReportCallback,
        .write_callback = ReportNetworkStatusWriteCallback,
        .global_request_data = &f_report_network_status_request_data,
        .on_http_error_func = ReportNetworkStatusFailRequest
    };
    return SendPostAuthRequest(&f_report_network_status_context, &config);
}

static STATUS ReadSubscrMgmtString(SYSTEMCONFIG_HANDLE handle, const char *section,
                                   const char *key, char *buffer, size_t capacity)
{
    uint32_t length = (uint32_t)capacity;
    SYSTEM_STATUS status = SYSTEMCONFIG_GetStringValue(handle, section, key, &length, buffer);

    if (status != SYSTEMCONFIG_STATUS_OK || length == 0 || length >= capacity)
    {
        EPGE_ERROR_DBG(("subscrmgmt.cfg: Invalid or missing %s (status=0x%x)", key, status));
        return ERROR;
    }

    buffer[length] = '\0';
    return OK;
}

static STATUS AppendFormEncodedValue(UBYTE *buffer, size_t capacity,
                                     size_t *length, const UBYTE *value)
{
    static const char hex_digits[] = "0123456789ABCDEF";
    size_t index;
    UBYTE current = 0;
    size_t encoded_length = 3U;

    if (buffer == NULL || length == NULL || value == NULL || *length >= capacity)
    {
        return ERROR;
    }

    for (index = 0; value[index] != '\0'; index++)
    {
        current = value[index];
        encoded_length = 3U;

        if ((current >= 'A' && current <= 'Z') ||
            (current >= 'a' && current <= 'z') ||
            (current >= '0' && current <= '9') ||
            current == '-' || current == '_' || current == '.' || current == '~' ||
            current == ' ')
        {
            encoded_length = 1U;
        }

        if (encoded_length > capacity - *length - 1U)
        {
            return ERROR;
        }

        if (current == ' ')
        {
            buffer[(*length)++] = '+';
        }
        else if (encoded_length == 1U)
        {
            buffer[(*length)++] = current;
        }
        else
        {
            buffer[(*length)++] = '%';
            buffer[(*length)++] = (UBYTE)hex_digits[(current >> 4) & 0x0FU];
            buffer[(*length)++] = (UBYTE)hex_digits[current & 0x0FU];
        }
        buffer[*length] = '\0';
    }

    return OK;
}

static STATUS BuildLoginAuthorityRequestBody(SUBSCRMGMT_CONFIG *config)
{
    static const char request_prefix[] = "grant_type=password&username=";
    static const char password_prefix[] = "&password=";
    size_t body_length = 0;
    size_t password_prefix_length = sizeof(password_prefix) - 1U;
    int prefix_length;

    if (config == NULL || config->login_authority_username[0] == '\0' ||
        config->login_authority_password[0] == '\0')
    {
        return ERROR;
    }

    prefix_length = snprintf((char *)config->login_authority_request_body,
                             sizeof(config->login_authority_request_body),
                             "%s", request_prefix);
    if (prefix_length < 0 ||
        (size_t)prefix_length >= sizeof(config->login_authority_request_body))
    {
        return ERROR;
    }
    body_length = (size_t)prefix_length;

    /* Append the username after the fixed grant_type and username fields. */
    if (AppendFormEncodedValue(config->login_authority_request_body,
                               sizeof(config->login_authority_request_body),
                               &body_length,
                               (const UBYTE *)config->login_authority_username) != OK)
    {
        return ERROR;
    }

    /* Reserve space for '&password=' and the final NUL before copying. */
    if (body_length >= sizeof(config->login_authority_request_body) ||
        password_prefix_length >
            sizeof(config->login_authority_request_body) - body_length - 1U)
    {
        return ERROR;
    }

    /* Append the field separator literally; only its value needs encoding. */
    if (memcpy_s(&config->login_authority_request_body[body_length],
                 sizeof(config->login_authority_request_body) - body_length,
                 password_prefix, password_prefix_length) != EOK)
    {
        return ERROR;
    }
    body_length += password_prefix_length;
    config->login_authority_request_body[body_length] = '\0';

    /* Encode the password so form-reserved characters remain part of its value. */
    return AppendFormEncodedValue(config->login_authority_request_body,
                                  sizeof(config->login_authority_request_body),
                                  &body_length,
                                  (const UBYTE *)config->login_authority_password);
}

static STATUS LoadSubscriberManagementConfig(void)
{
    static const char *const path_keys[SUBSCRMGMT_URL_COUNT] = {
        "login_authority_path",
        "renewal_activation_code_path",
        "network_status_path"
    };
    SYSTEMCONFIG_HANDLE handle = SYSTEMCONFIG_HANDLE_INVALID;
    SUBSCRMGMT_CONFIG config = {0};
    char scheme[8] = {0};
    char server_name[128] = {0};
    char paths[SUBSCRMGMT_URL_COUNT][SUBSCRMGMT_PATH_SIZE] = {{0}};
    uint32_t port_number = 0;
    uint32_t max_retries = 0;
    uint32_t request_timeout = 0;
    SYSTEM_STATUS config_status;
    STATUS status = ERROR;
    size_t index;
    int url_length;

    if (f_subscrmgmt_config_loaded)
    {
        return OK;
    }

    config_status = SYSTEMCONFIG_OpenFile(SUBSCRMGMT_CONFIG_FILE, &handle);
    if (config_status != SYSTEMCONFIG_STATUS_OK)
    {
        EPGE_ERROR_DBG(("Failed to open %s (status=0x%x)", SUBSCRMGMT_CONFIG_FILE, config_status));
        return ERROR;
    }

    do
    {
        if (ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, "subscrmgmt_server_scheme",
                                 scheme, sizeof(scheme)) != OK ||
            ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, "subscrmgmt_server_name",
                                 server_name, sizeof(server_name)) != OK ||
            ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, "login_authority_username",
                                 (char *)config.login_authority_username,
                                 sizeof(config.login_authority_username)) != OK ||
            ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, "login_authority_password",
                                 (char *)config.login_authority_password,
                                 sizeof(config.login_authority_password)) != OK ||
            ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, "RENEWAL_SSL_CERTIFICATE_PATH",
                                 config.ssl_certificate_path, sizeof(config.ssl_certificate_path)) != OK ||
            ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, "RENEWAL_SSL_CERTIFICATE_INFO",
                                 config.ssl_certificate_info, sizeof(config.ssl_certificate_info)) != OK ||
            SYSTEMCONFIG_GetIntegerValue(handle, SUBSCRMGMT_SERVER_SECTION,
                                         "subscrmgmt_server_portnum", &port_number) != SYSTEMCONFIG_STATUS_OK ||
            SYSTEMCONFIG_GetIntegerValue(handle, SUBSCRMGMT_REQUEST_SECTION,
                                         "max_retries", &max_retries) != SYSTEMCONFIG_STATUS_OK ||
            SYSTEMCONFIG_GetIntegerValue(handle, SUBSCRMGMT_REQUEST_SECTION,
                                         "request_timeout", &request_timeout) != SYSTEMCONFIG_STATUS_OK)
        {
            EPGE_ERROR_DBG(("subscrmgmt.cfg: Missing server or retry configuration"));
            break;
        }

        if (strcmp(scheme, "https") != 0 ||
            strchr(server_name, '/') != NULL || strchr(server_name, ':') != NULL ||
            config.ssl_certificate_path[0] != '/' || config.ssl_certificate_info[0] != '/' ||
            port_number == 0 || port_number > 65535U || max_retries > 255U ||
            request_timeout == 0 || request_timeout > 65535U)
        {
            EPGE_ERROR_DBG(("subscrmgmt.cfg: Invalid server or retry configuration"));
            break;
        }

        for (index = 0; index < SUBSCRMGMT_URL_COUNT; index++)
        {
            if (ReadSubscrMgmtString(handle, SUBSCRMGMT_SERVER_SECTION, path_keys[index],
                                     paths[index], sizeof(paths[index])) != OK || paths[index][0] != '/')
            {
                EPGE_ERROR_DBG(("subscrmgmt.cfg: Invalid URL path %s", path_keys[index]));
                break;
            }

            url_length = snprintf((char *)config.urls[index], sizeof(config.urls[index]),
                                  "%s://%s:%lu%s", scheme, server_name,
                                  (unsigned long)port_number, paths[index]);
            if (url_length < 0 || (size_t)url_length >= sizeof(config.urls[index]))
            {
                EPGE_ERROR_DBG(("subscrmgmt.cfg: URL too long for %s", path_keys[index]));
                break;
            }
        }

        if (index != SUBSCRMGMT_URL_COUNT)
        {
            break;
        }

        if (BuildLoginAuthorityRequestBody(&config) != OK)
        {
            EPGE_ERROR_DBG(("subscrmgmt.cfg: Invalid LoginAuthority credentials or form body"));
            break;
        }
        config.login_authority_headers = HTTP_API_SlistAppend(
            NULL, "Content-Type: application/x-www-form-urlencoded");
        if (config.login_authority_headers == NULL)
        {
            EPGE_ERROR_DBG(("subscrmgmt.cfg: Failed to create LoginAuthority headers"));
            break;
        }

        config.retry.max_retries = (UBYTE)max_retries;
        config.retry.request_timeout = (USHORT)request_timeout;
        status = OK;
    } while (0);

    config_status = SYSTEMCONFIG_CloseFile(handle);
    if (config_status != SYSTEMCONFIG_STATUS_OK)
    {
        EPGE_ERROR_DBG(("Failed to close %s (status=0x%x)", SUBSCRMGMT_CONFIG_FILE, config_status));
        status = ERROR;
    }

    if (status == OK)
    {
        f_subscrmgmt_config = config;
        f_subscrmgmt_config_loaded = TRUE;
        EPGE_DBG(("Loaded %s (max_retries=%u, timeout=%u)", SUBSCRMGMT_CONFIG_FILE,
                  (unsigned int)config.retry.max_retries, (unsigned int)config.retry.request_timeout));
    }

    return status;
}
