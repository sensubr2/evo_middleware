/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _HNSM_INTERNAL_H /* _HNSM_INTERNAL_H */
#define _HNSM_INTERNAL_H

#define PRId8 "d"
#define PRId16 "d"
#define PRId32 "ld"
#define PRId64 "lld"


#define PRIu8 "u"
#define PRIu16 "u"
#define PRIu32 "lu"
#define PRIu64 "llu"

/*Function pointer for alaram callback*/
typedef void (*HNSM_ALARM_CALLBACK_FN)(void *);


/* definitions for reading paramerters from systemcommon.cfg */
#define UPNP_MS_AVT_SERVICE_SECTION	"UPNP_MS_AVT_SERVICE"
#define UPNP_MS_CM_SERVICE_SECTION	"UPNP_MS_CM_SERVICE"
#define UPNP_MS_BMS_SERVICE_SECTION	"UPNP_MS_BMS_SERVICE"
#define UPNP_MS_VWS_SERVICE_SECTION	"UPNP_MS_VWS_SERVICE"

#define UPNP_SERVICE_PARAM_KW_DOMAIN "domain"
#define UPNP_SERVICE_PARAM_KW_NAME "name"
#define UPNP_SERVICE_PARAM_KW_VERSION "ver"

/* Systemcommon.cfg file name*/
#define SYSTEMCOMMON_CFG_FILE_NAME "systemcommon.cfg"

/* Default values for service ConnectionManager */
#define HNSM_UPNP_SERVICE_TYPE_CM "ConnectionManager"
#define HNSM_UPNP_SERVICE_VERSION_CM 2u
#define HNSM_UPNP_SERVICE_DOMAIN_CM "upnp-org"

/*Default values for service AVTransport */
#define HNSM_UPNP_SERVICE_TYPE_AVT "AVTransport"
#define HNSM_UPNP_SERVICE_VERSION_AVT 2u
#define HNSM_UPNP_SERVICE_DOMAIN_AVT "upnp-org"

/*TODO; check if this length is sufficient and in agreement wth gateway*/
#define HNSM_MAX_CONTENT_URI_LEN	256

#define HNSM_HTTP "http://"

#define HNSM_STREAM "/stream/CHAN:dvb://"

#define HNSM_PVRSTREAM "/stream/REC:pvr://"

/*Audio lanagauge supported that need to supported from companion devices */
#define HNSM_MAX_LANG_LEN 3
#define HNSM_AUDIO_LANG    "audioLanguages="
#define HNSM_SUBTITLE_LANG "subtitleLanguages="

/*MAX URL size which can be send through XHNAPP INFO. Below constant should be sync
    MS define MS_MAX_APP_INFO_LEN*/
#define HNSM_XHN_APPIFO_STRING_MAX_SIZE (256)

/*live streamign in passthru mode*/
#define HNSM_HORIZONTAL_DEVICE_PASSTHRU_LIVESTREAM "/passthrough/CHAN:"

/*PVR streamign in transcode mode*/
#define HNSM_HORIZONTAL_DEVICE_TRANS_PVRSTREAM "/trans/pvr:"

/*PVR streamign in passthtrough mode*/
#define HNSM_HORIZONTAL_DEVICE_PASSTHRU_PVRSTREAM "/passthrough/pvr:"
#define HNSM_HORIZONTAL_DEVICE_TRANSFER_SYNC_AND_GO "/Syncngo/pvr:"

#define HNSM_HORIZONTAL_DEVICE_TRANS_LIVESTREAM "/trans/CHAN:"

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#define HNSM_DEVICE_ID_LEN               VGDRM_DEVICE_ID_LENGTH
#endif

#define HNSM_UPNP_DEVICE_UDN_LEN         50U /* in most places (SSM,UPnP) Udn length is 41 */


#define HNSM_UPNP_BMS_DEVICE_STATUS_STR_MAX_LENGTH  (200U)

#define HNSM_INVALID_DEVICE_UNIQUE_ID   0
#define HNSM_INALID_USER_TAG            0

#define HNSM_MAX_SERV_LEN   50U

#define HNSM_MSG_RANGE_START            (0u)
#define HNSM_EV_SYNC_RETURN             (1)

/* HNSM GW message */
#define HNSM_MSG_RANGE_HNSM_SRV_START       (HNSM_EV_SYNC_RETURN                + 1u)
#define HNSM_MSG_RANGE_HNSM_SRV_END         (HNSM_MSG_RANGE_HNSM_SRV_START      + 100u)

/* HNSM CLIENT range */
#define HNSM_MSG_RANGE_HNSM_CLIENT_START        (HNSM_MSG_RANGE_HNSM_SRV_END)
#define HNSM_MSG_RANGE_HNSM_CLIENT_END          (HNSM_MSG_RANGE_HNSM_CLIENT_START + 100u)

#define HNSM_SESSION_HANDLE_ILLEGAL            0xffffffffu

#define HNSM_CM_ID_ILLEGAL                     -1
#define HNSM_AVT_ID_ILLEGAL                    -1
#define HNSM_BMS_ID_ILLEGAL                    -1
#define HNSM_RCS_ID_ILLEGAL                    -1

/* vrp rb reange*/

typedef enum _hnsm_operation_state
{
    HNSM_STATE_INVALID,
    HNSM_STATE_INITIALIZED,
    HNSM_STATE_STOPPED,
    HNSM_STATE_RUNNING,
    HNSM_STATE_MAX
}HNSM_OPERATION_STATE;

/* NSM Client event messages */
typedef enum {
    HNSMC_EV_UNDEFINED = HNSM_MSG_RANGE_HNSM_CLIENT_START,
    HNSMC_EV_CREATE_SESSION,
    HNSMC_EV_START_SESSION,
    HNSMC_EV_STOP_SESSION,
    HNSMC_EV_DESTROY_SESSION,
    HNSMC_EV_UPNP_ACTION_RESULTS,
    HNSMC_EV_UPNP_STATE_VARIABLE_CHANGE,
    HNSMC_EV_ALARM_TIMEOUT,
    HNSMC_EV_DISCOVERY_SESSION_UPDATE,
    HNSMC_EV_DEVICE_STATUS_UPDATE,
    HNSMC_EV_SESSION_PROPERTIES,
    HNSMC_EV_SET_SESSION_PARAMS,
    HNSMC_EV_XCONN_STATE,
    HNSMC_EV_BMS_REGISTER_FOR_SERVICE_LIST_UPDATE,
    HNSMC_EV_EXECUTE_COMMAND,
    HNSMC_EV_STB_OPERATING_MODE,
    HNSMC_EV_LAST = HNSM_MSG_RANGE_HNSM_CLIENT_END
} HNSMC_EV_TYPE;

typedef enum  _HNSM_INT_STATUS
{
    HNSM_INT_STATUS_OK = 0,
    HNSM_INT_STATUS_NOT_OK,
    HNSM_INT_STATUS_ASYNC,
    HNSM_INT_STATUS_INVALID_PARAMS,
    HNSM_INT_STATUS_FEATURE_NOT_SUPPORTED,
    HNSM_INT_STATUS_NOT_INITIALIZED,
    HNSM_INT_STATUS_SYNC_POST_FAILED,
    HNSM_INT_STATUS_NAV_ALREADY_INITIALIZED,
    HNSM_INT_STATUS_POST_FAILED,
    HNSM_INT_STATUS_COMMUNICATION_ERROR,
    HNSM_INT_STATUS_WRITE_DELAY_ERROR
}HNSM_INT_STATUS;


/* Default values for service ConnectionManager */
#define HNSM_UPNP_SERVICE_TYPE_CM "ConnectionManager"
#define HNSM_UPNP_SERVICE_VERSION_CM 2u
#define HNSM_UPNP_SERVICE_DOMAIN_CM "upnp-org"

/*Default values for service AVTransport */
#define HNSM_UPNP_SERVICE_TYPE_AVT "AVTransport"
#define HNSM_UPNP_SERVICE_VERSION_AVT 2u
#define HNSM_UPNP_SERVICE_DOMAIN_AVT "upnp-org"

/*Default values for service BMS */
#define HNSM_UPNP_SERVICE_TYPE_BMS "BasicManagement"
#define HNSM_UPNP_SERVICE_VERSION_BMS 1U
#define HNSM_UPNP_SERVICE_DOMAIN_BMS "upnp-org"

/*TODO*/
#define HNSM_TASK_ID                                 (155)

#define HNSM_INVALID_CLIENT_VALUE (-1)

#define ILLEGAL_SESSION_HANDLE  (0xffff)


#define HNSM_SERVICE_REF_PARAM          (4)
#define HNSM_HORIZANATL_DEVICE_SERV_REF_PARAM          (3)
#define HNSM_XTVPLAY_REF_PARAM    (1)

typedef unsigned int HNSM_EVENT;

/*TODO:c ehckt he sync msg post handling part*/
typedef struct _HNSM_PL_SYNC_RETURN
{
    HNSM_INT_STATUS status;
} HNSM_PL_SYNC_RETURN;

typedef struct _HNSM_PAYLOAD
{
    void* pHandler_param;
    unsigned int payloadsize;
}HNSM_PAYLOAD;


typedef enum
{
	HNSM_JOB_UNDEF,
	HNSM_JOB_STREAM_FROM_HTTP,
        HNSM_JOB_STREAM_LIVE_TO_HTTP,
	HNSM_JOB_LAST
}HNSM_JOB_TYPE;


/* UPNP Error Codes */
typedef enum {
    E_HNSM_UPNP_ERROR_UNDEF = 0, /* equivalent to success */

    /*XXX don't know if this is part of the UPnP standard, but I need something like this...*/
    E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR =            501,
    E_HNSM_UPNP_ERROR_502_TIMEOUT_ERROR =                    502,
    E_HNSM_UPNP_ERROR_CM_706_INVALID_CONNECTION_REFERENCE =  706,
    E_HNSM_UPNP_ERROR_CM_708_CONNECTION_TABLE_OVERFLOW =     708,
    E_HNSM_UPNP_ERROR_CM_710_MGW_MAX_CONNECTIONS_REACHED =  710,
    E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE =     701,
    E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE =             718,
    E_HNSM_UPNP_ERROR_AVT_721_SERVICE_NOT_SUBSCRIBED =    721,
    E_HNSM_UPNP_ERROR_LAST =                                 1000
} E_HNSM_UPNP_ERROR;


#define HNSM_CONNECTION_ID_ILLEGAL   (-1)	/*illegal value for CM_ID */
#define IS_HNSM_PARAM_NULL(X)             ((X == NULL) ? TRUE :FALSE)
#define IS_HNSM_PARAM_NOT_NULL(X)             ((X != NULL) ? TRUE :FALSE)

#define IS_HNSM_STATUS_OK(status) ((status == HNSM_INT_STATUS_OK) ? TRUE:FALSE)

#define IS_HNSM_STATUS_ERROR(status) ((status == HNSM_INT_STATUS_NOT_OK) ?TRUE:FALSE)

#define MAP_SYSTEM_STATUS_TO_HNSM_STATUS(sys_status)  ((SYSTEM_STATUS_IS_OK(sys_status))? HNSM_INT_STATUS_OK: HNSM_INT_STATUS_NOT_OK)
#define MAP_SYSTEM_STATUS_TO_STATUS(sys_status) ((SYSTEM_STATUS_IS_OK(sys_status))? OK: ERROR)
#define MAP_NAVIGATOR_STATUS_TO_STATUS(nav_status) (((nav_status == NAV_STATUS_OK) || (nav_status == NAV_STATUS_ASYNC)) ?  OK: ERROR)
#define MAP_SYSUTIL_STATUS_TO_HNSM_STATUS(sys_status) ((SYSTEM_STATUS_IS_OK(sys_status)) ? HNSM_INT_STATUS_OK: HNSM_INT_STATUS_NOT_OK)

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
/*===========================================================================*/
HNSM_INT_STATUS HNSM_TaskInit(void);
/*!<
  \Description: Create  a HNSM task with Middleware  .
  \Parameters: None
  \Returns: HNSM_INT_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

HNSM_INT_STATUS HNSM_SendMessage(HNSM_EVENT event, void *payload, UBYTE  payloadsize);
/*!<
  \Description: Mehod is used to post message to HNSM task  .
  \Parameters: None
  \Returns: HNSM_INT_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

BOOLEAN HNSM_IsOperationStateRunning(void);
/*!<
  \Description: Mehod is find the check operation as runnning state
  \Parameters: None
  \Returns: TRUE if the state as running  successful completion, other if False in other case
\*===========================================================================*/
extern HNSM_INT_STATUS HNSMS_Term(void);
extern HNSM_INT_STATUS HNSMS_StartService(void);
extern HNSM_INT_STATUS HNSMS_StopService(void);

#endif /* _HNSM_INTERNAL_H */

