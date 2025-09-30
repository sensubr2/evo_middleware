/*
  Copyright (c) Cisco Systems, Inc. 2013-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

  File :        nwm.h
  Description : NWM - Network Monitor for VWS.
*/

#ifndef NWM_H
#define NWM_H

#define VWS_NWM_ERROR_CODE_SIZE 16
#define VWS_NWM_ERROR_DESC_SIZE 64
#define VWS_NWM_CONN_REASON_MAX_LENGTH         (16)
#define VWS_NWM_CLIENT_NAME_MAX_SIZE 7 /* Maximum client name including null character*/
#define VWS_NWM_HTTP_MAX_PATH_LENGTH                (256)

typedef enum VWS_NWM_EVENT_
{
    VWS_NWM_EVENT_NONE,
    VWS_NWM_EVENT_INIT,
    VWS_NWM_EVENT_CONNECTION_STATUS,
    VWS_NWM_EVENT_HTTP_STATUS,
    VWS_NWM_EVENT_HOLDDOWN_TIMER_EXPIRED,
    VWS_NWM_EVENT_RANDOM_RETRY_TIMER_EXPIRED,
    VWS_NWM_EVENT_WAITING_ROOM_TIMER_EXPIRED,
    VWS_NWM_EVENT_SAC_TIMER_EXPIRED,
    VWS_NWM_EVENT_RECOVERY_HTTP_RESPONSE,
    VWS_NWM_EVENT_WAITING_ROOM_HTTP_RESPONSE,
    VWS_NWM_EVENT_SYNC_CONFIRMATION,
    VWS_NWM_EVENT_CONNECTTOCLOUD_TIMER_EXPIRED,
    VWS_NWM_EVENT_LINKTOIPADDRESS_TIMER_EXPIRED,
    VWS_NWM_EVENT_SAC_STATUS,
    VWS_NWM_EVENT_OTA_UPDATE_STATUS_TIMER_EXPIRED,
    VWS_NWM_EVENT_OTA_UPDATE_STATUS,
    VWS_NWM_EVENT_MEDIAPLAYER_STATUS,
    VWS_NWM_EVENT_DND_STATUS,
    VWS_NWM_EVENT_USER_RETRY_CONNECTION,
    VWS_NWM_EVENT_SEND_WAITING_ROOM_HTTP_REQUEST,
    VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS,
    VWS_NWM_EVENT_PRE_CHECK_WRM_STATUS,
    VWS_NWM_EVENT_PRE_CHECK_WRM_TIMER_EXPIRED,
    VWS_NWM_EVENT_LAST
}VWS_NWM_EVENT;

typedef enum VWS_NWM_CONN_STATUS_
{
    VWS_NWM_CONN_STATUS_NONE,
    VWS_NWM_CONN_STATUS_CONNECTED,
    VWS_NWM_CONN_STATUS_DISCONNECTED,
    VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE,/* This is an intermediate state which will be set when the /ctap/about returns 200. */
    VWS_NWM_CONN_STATUS_LAST
}VWS_NWM_CONN_STATUS;

typedef enum VWS_NWM_SYNC_EVENT_
{
  VWS_NWM_SYNC_EVENT_CONNECTING
}VWS_NWM_SYNC_EVENT;

/* Error during OAUTH token process */
typedef enum _vwsc_nwm_oauth_status
{
    VWSC_NWM_OAUTH_STATUS_OK = 0,
    VWSC_NWM_OAUTH_STATUS_FAILED = 1,
    VWSC_NWM_OAUTH_STATUS_FAILED_UNAUTHORIZED = 2,              /* 401 - User not authorized */
    VWSC_NWM_OAUTH_STATUS_FAILED_SERVER_ERROR = 3,              /* 500 - Server Internal error */
    VWSC_NWM_OAUTH_STATUS_FAILED_SERVER_UNABLE_TO_PROCESS = 4,  /* 503 - Server temporarily unavailable to process */
    VWSC_NWM_OAUTH_STATUS_FAILED_INVALID_REQUEST = 5,           /* 400 - Invalid request sent */

    /* The below errors shall be thrown from server on /oauth2/token with 400 error */
    VWSC_NWM_OAUTH_STATUS_FAILED_INVALID_CLIENT = 6,            /* 400 - client authentication failed */
    VWSC_NWM_OAUTH_STATUS_FAILED_INVALID_GRANT = 7,             /* 400 - either `code` or `refresh_token` is invalid, expired or revoked. */
    VWSC_NWM_OAUTH_STATUS_FAILED_INVALID_SCOPE = 8,             /* 400 - requested scope is invalid, unknown, malformed, or exceeds the scope allowed for the requesting client */
    VWSC_NWM_OAUTH_STATUS_FAILED_DEVICE_QUOTA_EXCEEDED = 9,     /* 400 - User has too many devices (sometimes of a particular type) registered to their household. */
    VWSC_NWM_OAUTH_STATUS_FAILED_AUTHORIZATION_PENDING = 10,    /* 400 - The authorization request is still pending as the end user hasn't
                                                                  yet completed the user interaction steps. */
    VWSC_NWM_OAUTH_STATUS_FAILED_SLOW_DOWN = 11,                /* 400 - A variant of "authorization_pending", the authorization request is still pending and polling should continue,
                                                                  but the interval MUST be increased by 5 seconds for this and all subsequent requests. */
    VWSC_NWM_OAUTH_STATUS_FAILED_EXPIRED_TOKEN = 12,            /* 400 - The "device_code" has expired and the device authorization session has concluded.
                                                                  The client MAY commence a new Device Authorization Request but SHOULD wait for user interaction
                                                                  before restarting to avoid unnecessary polling. */
    VWSC_NWM_OAUTH_STATUS_FAILED_ACCESS_DENINED = 13            /* 400 - The authorization request was denied. Typically, either the user failed to authenticate or
                                                                  the user cancelled the login process. */
} VWSC_NWM_OAUTH_STATUS;

typedef struct _VWS_NWM_CONN_ERROR_INFO
{
    char error_code[VWS_NWM_ERROR_CODE_SIZE];
    char error_detail[VWS_NWM_ERROR_DESC_SIZE];
    char urlbuf[VWS_NWM_HTTP_MAX_PATH_LENGTH];
    char conn_reason[VWS_NWM_CONN_REASON_MAX_LENGTH];
    uint32_t retry_timeout;
    uint32_t error_id;
    BOOLEAN in_waiting_room; /* set TRUE when STB is in Waiting Room Period as instructed by Cloud Server */
    BOOLEAN is_wrm_exit; /* set TRUE to indicate system exited from waiting room at the moment */
    BOOLEAN waiting_room_precheck; /* set TRUE when entering waitingroom due to IR key press */
    BOOLEAN bkgd_wrm; /*set TRUE when entering waiting room due background request failure (NON UX API) */
    BOOLEAN nw_error_update; /* set TRUE to indicate there is a change in error code while in disconnection */
    BOOLEAN is_wifi_auto_connect_applicable; /* During IP loss, set TRUE to indicate Auto switch to another stored wifi AP (with auto connect ON) */
    BOOLEAN max_backoff_time_reached; /* set TRUE to indicate network is unstable, as frequent http request failures are seen */
}VWS_NWM_CONN_ERROR_INFO;

#define VWS_NWM_SYNCHRONIZATION_HANDLE uint32_t


#define VWS_NWM_INVALID_SYNCHRONIZATION_HANDLE 0xFFFF

typedef void (*VWSNWMSynchronizationCallback)(VWS_NWM_SYNC_EVENT event);

typedef void (*VWSNWMConnectionStatusCallback)(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_code);

typedef void (*VWSNWMConnectToCloudCallback)(void);
typedef void (*VWSNWMWaitingRoomStatusCallback)(BOOLEAN inWaitingRoom, USHORT waitingTime, USHORT retryCount);
 /* structure encapsulating a client callback and other details*/
typedef struct _NWM_CONNECTION_STATUS_CLIENT
{
    BOOLEAN notify_retry_status; /* If its set & an REF(middleware/triggercloudConnectivity) request is active (f_user_retry), then connection retry status will be notified.*/
    char client_name[VWS_NWM_CLIENT_NAME_MAX_SIZE];
    VWSNWMConnectionStatusCallback callback;
} NWM_CONNECTION_STATUS_CLIENT;

typedef struct _NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD
{
    void *user_data; /*Holds the VWSC_Connection_t details, so that it can be retried later*/
    uint32_t http_code;
    BOOLEAN bkgd_wrm_check; /*set TRUE when requesting waiting room check for background request failure*/
    char* url_path; /* Holds Url Path Info */
}NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD;

SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler(NWM_CONNECTION_STATUS_CLIENT handler);

SYSTEM_STATUS VWS_NWM_RegisterTMSConnectToCloudNotification(VWSNWMConnectToCloudCallback handler);

void VWS_NWM_HandleHTTPResponseStatus(int http_code,uint16_t ovp_ccpm_errors,char *plugin_version, char *url, uint16_t ext_be_auth_errors);

BOOLEAN VWS_NWM_IsConnected(BOOLEAN allow_requests_during_sync);

void VWS_NWM_GetWRMState(BOOLEAN *in_waiting_room, BOOLEAN *bkgd_wrm);

void VWS_NWM_UpdateDisconnectURL(char *path);

BOOLEAN VWS_NWM_IsHttpServerError(int httpCode);

SYSTEM_STATUS VWS_NWM_Init(void);

SYSTEM_STATUS VWS_NWM_RegisterSynchronizationCallback(VWSNWMSynchronizationCallback callback, VWS_NWM_SYNCHRONIZATION_HANDLE *handle);

SYSTEM_STATUS VWS_NWM_SynchronizationConfirmed(VWS_NWM_SYNCHRONIZATION_HANDLE handle);

SYSTEM_STATUS PostEventToVWSNWMThread(uintptr_t event, void * payload, size_t payload_size);

VWS_NWM_CONN_STATUS  VWS_NWM_GetConnectionState(void);

/******************************************************************************
 *  Function Name : VWS_NWM_SetAppMode
 *****************************************************************************/
 /*!
 *  \brief          set application mode
 *
 *  \param[IN]      state to be set
 *
 *  \param[OUT]     none
 *
 *****************************************************************************/
SYSTEM_STATUS VWS_NWM_SetAppMode(VWS_NWM_CONN_STATUS state);


STATUS VWS_NWM_RegisterWaitingRoomStatusHandler(VWSNWMWaitingRoomStatusCallback handler);
/*
    ===!!!WARNING!!!===
    This API shpuld be used only for test purpose
    Set the box state to connected or disconnected
*/
SYSTEM_STATUS VWS_NWM_SetConnectionMode(BOOLEAN connected, BOOLEAN persist);

/******************************************************************************
 *  Function Name : VWS_NWM_CheckCTAPAboutStatus
 *****************************************************************************/
 /*!
 *  \brief          caches http code of ctap/about request and returns the same
 *
 *  \param[IN]      none
 *
 *  \param[OUT]     http code of ctap/about request
 *
 *****************************************************************************/
uint32_t VWS_NWM_CheckCTAPAboutStatus(void);

/******************************************************************************
 *  Function Name : VWS_NWM_UpdateOAUTHStatus
 *****************************************************************************/
 /*!
 *  \brief          caches oauth status
 *
 *  \param[IN]      oauth_status
 *
 *  \param[OUT]     none
 *
 *****************************************************************************/
void VWS_NWM_UpdateOAUTHStatus(VWSC_NWM_OAUTH_STATUS oauth_status);
#endif   /* NWM_H */


