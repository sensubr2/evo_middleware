/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_ccs.h
*  Author              : Vamsi Krishna U
*  Originated          : 04-July-2014
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module
*
******************************************************************************/
#ifndef __VWSS_SP_CCS_H__
#define __VWSS_SP_CCS_H__

#define CCS_REQ_PATH_CCS                    "ccs"
#define CCS_REQ_PATH_DEVICES                "devices"
#define CCS_REQ_PATH_CONTROL                "control"
#define CCS_REQ_PATH_PLAYOUT                "playout"
#define CCS_REQ_PATH_MAIN                   "main"
#define CCS_REQ_PATH_SPEED                  "speed"
#define CCS_REQ_PATH_POSITION               "position"
#define CCS_REQ_PATH_VOLUME                 "volume"

#define CCS_INTERNAL_ERROR_MSG              "internal server error"
#define CCS_INVALID_PARAM_MSG               "invalid parameter"
#define CCS_MANDATORY_PARAM_MSG             "mandatory parameter missing"
#define CCS_DATA_UNAVAILABLE_MSG            "data unavailable"
#define CCS_SERVICE_UNAVAILABLE_MSG         "service unavailable"

#define CCS_PATH_DEVICES                    "/ccs/devices"
#define CCS_PATH_VOLUME                     "/volume"
#define CCS_PATH_SPEED                      "/speed"
#define CCS_PATH_POSITION                   "/position"
#define CCS_PATH_PLAYOUT_MAIN               "/control/playout/main"
#define CCS_PATH_KEY                       "/control/key"
#define CCS_PATH_UI_DIALOG                   "/control/ui/dialogue"
#ifdef ENABLE_RCE_SUPPORT
#define CCS_PATH_SNAPSHOT                   "/snapshot"
#endif
#define CCS_PATH_FTISETUP           "/platform/install"

#define VWSS_CCS_INPUT_OBJECT_NUMENTRY                      "NUMBERENTRY"
#define VWSS_CCS_ERROR_OBJECT_CA                            "ERROR_CA"
#define VWSS_CCS_ERROR_OBJECT_SIGNAL_LOSS                   "ERROR_NO_SIGNAL"
#define VWSS_CCS_ERROR_OBJECT_SIGNAL                        "ERROR_SIGNAL"
#define VWSS_CCS_ERROR_OBJECT_NO_PLAYOUT                    "ERROR_NO_PLAYOUT"

#define SP_CCS_MAX_SNAPSHOT_FORMAT_LEN  (6)

#define IsCCSRequestTypePrimary(x) ((x & 0x100))

typedef enum _SP_CCS_REQUEST_TYPE_
{
    CCS_REQ_TYPE_INVALID,

    CCS_REQ_TYPE_MAIN_PLAYOUT = 0x101,

    CCS_REQ_TYPE_MAIN_SPEED = 0x102,

    CCS_REQ_TYPE_MAIN_POSITION = 0x103,

    CCS_REQ_TYPE_MAIN_VOLUME = 0x104,

/* Snaphot request for primary context*/
    CCS_REQ_TYPE_MAIN_SNAPSHOT = 0x105,

    CCS_REQ_TYPE_UI_DIALOG = 0x106,

    CCS_REQ_TYPE_SECONDARY_PLAYOUT = 0x201,

 /* It covers both Speed and Position Req Type For Secondary Context*/
    CCS_REQ_TYPE_SECONDARY_PLAYBACK = 0x202,

    CCS_REQ_TYPE_SECONDARY_VOLUME = 0x203,
    CCS_REQ_TYPE_CONTROL_KEY ,

 /* Platform APIs */
    CCS_REQ_TYPE_PLATFORM_FTI_SETUP = 0x301,
    CCS_REQ_TYPE_LAST_VALUE
} SP_CCS_REQUEST_TYPE;

typedef enum _SP_CCS_RESPONSE_RETURN_TYPE_
{
    CCS_RESPONSE_RETURN_TYPE_INVALID,
    CCS_RESPONSE_RETURN_TYPE_SYNC,
    CCS_RESPONSE_RETURN_TYPE_ASYNC,

} SP_CCS_RESPONSE_RETURN_TYPE;

/* ENABLE_RCE_SUPPORT */
typedef struct _SP_SNAPSHOT_PARAMS_
{
    USHORT width;
    USHORT height;
    char format[SP_CCS_MAX_SNAPSHOT_FORMAT_LEN];
}SP_SNAPSHOT_PARAMS;
/* ENABLE_RCE_SUPPORT */

typedef struct _SP_CONTROL_KEY_PARAMS_
{
  UBYTE message_type;
  UBYTE down_flag;
  uint32_t key_val;

}SP_CONTROL_KEY_PARAMS;

typedef struct _SP_CCS_PLAYOUT_MAIN_PUT_PARAMS_
{
    LONG position;
    LONG volume_level;
    UBYTE instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE speed[VWSS_SPEED_STRING_LENGTH];
    BOOLEAN  mute;

}SP_CCS_PLAYOUT_MAIN_PUT_PARAMS;

typedef struct _SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS_
{
    LOCATOR locator;
    LONG speed;
    LONG position;
    ULONG viewing_problem;
    ULONG pin_status;
    ULONG notification;
    ULONG stream_type;
    UBYTE tuning_status;
    UBYTE event_type[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT];
}SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS;


typedef struct _SP_CCS_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_CCS_REQUEST_TYPE         ccs_req_type;
    CONTEXT_ID                  context_id;
    SYSTEM_STATUS               status;
    SP_CCS_RESPONSE_RETURN_TYPE resp_ret_type;
    UBYTE                       device_id[MAX_DEVICE_LENGTH];
    UBYTE                       error_param[MAX_ERR_LENGTH];
    union
    {
    SP_CCS_PLAYOUT_MAIN_PUT_PARAMS  playout_main_put_param;
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS ccs_notifcation_params;
    SP_SNAPSHOT_PARAMS snapshot;
    SP_CONTROL_KEY_PARAMS control_key;
    }payload_params;

} SP_CCS_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_CCS_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_CCS_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : VWSS_SP_CCS_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_CCS_ExecReqAndFrameJSONResp(SP_CCS_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_CCS_FrameNotificationJSONResp(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification);

SYSTEM_STATUS VWSS_InitCCSMsgTable(void);
SYSTEM_STATUS  VWSS_ProcessSetSpeedRequest(SP_CCS_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_ProcessSetPositionRequest(SP_CCS_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_ProcessSetVolumeAndMuteRequest(SP_CCS_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_ProcessStartPlayoutRequest(SP_CCS_CONTEXT *ctx);
SYSTEM_STATUS VWSS_ProcessPlayoutMainEventNotification(void *input);
SYSTEM_STATUS FrameInputObjectJSONResponse(SP_CCS_CONTEXT *ctx);



#endif /* __VWSS_SP_CCS_H__ */

