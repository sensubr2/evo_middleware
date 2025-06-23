/******************************************************************************
*       Copyright (c) 2006       : NDS - News Digital Systems                                                   *
*                                                                                                                                       *
*           P R O P R I E T A R Y       C O N F I D E N T I A L                                                      *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                                  *
* without whose prior written permission its contents must not be published,                            *
* adapted or reproduced in any form or disclosed or issued to any third party.                         *
*******************************************************************************
*                                                                                                                                       *
*  Project Name        :  AppEngine                                                                                       *
*  Task/Module Name    :  AVT Request Hanlder Module                                                         *
*  File Name           :  remoteavtaction                                                                                 *
*  Author              : Chinnusamy                                                                                         *
*  Originated          :                                                                                                           *
*                                                                                                                                       *
*  Description         :  Interface to deal with AVT module                                                        *
*                      :                                                                                                                *
*                                                                                                                                       *
*******************************************************************************
*                                                                                                                                       *
*  Last Modification  (Ref. PVCS for Modification History)                                                        *
*  -------------------------------------------------------                                                                *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Dec 16 2011 17:26:02  $                           *
*                                                                                                                                       *
******************************************************************************/

/*
 * To remove error C2183: translation unit is empty
 * type.h inclusion excluded from FD switch
 */
#include "type.h"

#ifdef FEATURE_UPNP_MEDIARENDERER
#include <string.h>

#include "device.h"

#include "xtv1_037.h"

/* Core Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "api_upnp.h"
#include "apicontext.h"
#include "apidld.h"
#include "apimodem.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apirtc.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_util.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "appbase.h"
#include "appevent.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "states.h"
#include "stream.h"
#include "purchase.h"
#include "parental.h"
#include "videoguard.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "xtvreviewbuffer.h"
#include "transportstream.h"
#include "networksearch.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "remoteaction.h"
#include "remoteavtaction.h"
#include "context.h"
#include "system.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "profile.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "servicequery.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"


/* Generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params)  EPGE_REMOTEAVTACTION_DBG(params)
#else
 #define EPGE_DBG(params) 
#endif

/***********Temp Defines for compilation**********************************************/
/* Considering External Content's title, URL and  other properties */
#define MAX_DESC_LENGTH (512 + sizeof(REMOTEACTION_EXTERNAL_PLAY_PARAMS))
#define MAX_AVT_REPLY_DESC_LENGTH (MAX_DESC_LENGTH + 8)
#define SYSTEM_ERROR_DESC_RESERVED1_BYTES (12)

/***************Structures*********************************************************/

/* AVT command/response payload data which related to StreamPlayer actions */
typedef struct _AVT_SIGNAL_STATE_INFO
{
    LOCATOR locator;
    UBYTE is_signal_lock;
    STREAM_TYPE stream_type;
}AVT_SIGNAL_STATE_INFO;

typedef struct _AVT_SYSTEM_ERROR_INFO
{
    LOCATOR locator;
    STREAM_TYPE stream_type;
    UMR_AVT_TRANSPORT_ERROR avt_error_code;
    /* External Content's title, URL and  other properties */
    REMOTEACTION_EXTERNAL_PLAY_PARAMS external_play_params;
}AVT_SYSTEM_ERROR_INFO;

/* This structure is to give the properties of currently playing content in STB
 * to AVT
 *
 * please refer NDS_MW_CORE_COMP_DEV_AVT_APPLICATION_INTERFACE_v4.doc for the property list
 */
typedef struct _AVT_RESPONSE_MEDIA_INFO
{
    LOCATOR locator;
    ULONG playback_position;
    ULONG recorded_duration;
    STREAM_TYPE stream_type;
    USHORT event_id;
    UBYTE event_name[MAX_DVB_TITLE+1];
    UBYTE channel_name[MAX_DVB_TITLE+1];
    UBYTE event_desc[MAX_DVB_SYNOPSIS+1];
    DVB_SERVICE_GENRE_INFO service_genre_info;
    UBYTE service_type;
    XTV_BOOKING_TYPE booking_type;
    UBYTE event_flags;
}AVT_RESPONSE_MEDIA_INFO;

typedef struct _AVT_NOTIFY_ACTION_STATUS
{
    ULONG acceptance_status;
    ULONG payload_handle;
}AVT_ACTION_RESPONSE;

typedef struct _AVT_PIN_STATUS_INFO
{
    LOCATOR locator;
    ULONG pin_status;
    ULONG ca_condition;
    STREAM_TYPE stream_type;
}AVT_PIN_STATUS_INFO;

typedef struct _AVT_NOTIFY_STATUS_INFO
{
    union
    {
        REMOTEACTION_STREAMPLAY_PARAMS play_response;
        AVT_SIGNAL_STATE_INFO signal_info;
        AVT_ACTION_RESPONSE action_status;
        AVT_SYSTEM_ERROR_INFO system_errors;
        AVT_RESPONSE_MEDIA_INFO media_info;
        AVT_PIN_STATUS_INFO pin_status_info;
    }status_update;

    UBYTE notification_id;
}AVT_NOTIFY_STATUS_INFO;

typedef struct _AVT_INPUT_PAYLOAD
{
    ULONG payload_handle;
    UBYTE input_payload[MAX_DESC_LENGTH];
    USHORT actual_payload_size;
    UBYTE is_valid;
}AVT_INPUT_PAYLOAD;

/***************Static Variables****************************************************/
static AVT_INPUT_PAYLOAD f_current_action_payload_cache = {0};

/* Cache external http play params */
static REMOTEACTION_EXTERNAL_PLAY_PARAMS f_current_external_play_params = {{0}};

/***************Static API Prototypes************************************************/
static STATUS ProcessStartPlayRequest(_in_ void *payload);
static STATUS ProcessSetSpeedRequest(_in_ void *payload);
static STATUS ProcessSetPositionRequest(_in_ void *payload);
static STATUS ProcessStopPlayRequest(_in_ void *payload);
static STATUS ProcessGetMediaInfoRequest(_in_ void *payload);

static STATUS ParseStreamPlayerActionRequests(
                    _in_ void                       *payload,
                    _out_ UMR_AVT_TRANSPORT_TYPE    *avt_stream_type,
                    _out_ REMOTE_ACTION_PAYLOAD     *action_payload);

static STATUS UpdateCommandStatus(_in_ ULONG payload_handle,
    _in_ ULONG action_status, _in_ UMR_AVT_TRANSPORT_ERROR avt_error_code);

static STATUS UpdatePinStatus(_in_ ULONG avt_pin_status, _in_ ULONG avt_ca_reason);

static STATUS RespondToGetMediaInfo(void);

static STATUS ConstructAndNotifyAVTReplyDesc(AVT_NOTIFY_STATUS_INFO *status_info);

static void MapStreamNotificationsToAVT(_in_ ULONG stream_notification,
    _out_ ULONG *avt_response_id);

static void MapEngineStreamTypeToAVTStreamType(
    _in_ STREAM_TYPE eng_stream_type, _in_ CONTENT_ORIGIN_TYPE origin_type, _out_ UMR_AVT_TRANSPORT_TYPE *avt_stream_type);

static void MapAVTStreamTypeToEngineType(
    _in_ UMR_AVT_TRANSPORT_TYPE avt_stream_type,_out_ STREAM_TYPE *eng_stream_type);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static void MapRBStartStatusToAVTFailures(
    _in_ REVIEWBUFFER_START_STATE rbstart_state,_out_ UMR_AVT_TRANSPORT_ERROR *avt_error_code);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

static void MapEPGFailuesToAVTErrors(_in_ ULONG faliure_reason,
    _out_ UMR_AVT_TRANSPORT_ERROR *avt_error_code);

static void MapEPGPinStatusToAVTStatus(_in_ ULONG status_reason, _out_ ULONG *avt_pin_status, _out_ ULONG *avt_ca_reason);


static void ExtractLocatorFromPayload(_in_ UBYTE **desc,
    _out_ STREAM_TYPE *stream_type, _out_ LOCATOR *locator, _out_ UMR_AVT_TRANSPORT_TYPE *avt_stream_type);


static void AppendLocatorIntoReplyDesc(
    _in_ LOCATOR *locator, _in_ STREAM_TYPE stream_type, _in_out_ UBYTE **desc);

static void AppendMediaInfoIntoReplyDesc(_in_ AVT_RESPONSE_MEDIA_INFO *media_info,
    _in_out_ UBYTE **desc);

static void CopyRemoteActionExternalPlayData(_in_ UBYTE prop_id,
                                     _in_ UBYTE *buf_data,
                                     _out_ REMOTEACTION_EXTERNAL_PLAY_PARAMS *external_play_params,
                                     _out_ USHORT *bytes_read);

static void CacheExternalPlayParams(REMOTEACTION_EXTERNAL_PLAY_PARAMS *play_params);

static void ClearExternalPlayParams(void);

static void AppendContentInfoIntoReplyDesc(
        REMOTEACTION_STREAMPLAY_PARAMS *play_params, UBYTE **desc);

/***************API Definitions******************************************************/
STATUS REMOTEAVTACTION_InitHandler(void)
{
    TUNING_STATUS current_tuning_status = TUNING_STATUS_NOT_LOCKED;

    ENGAPITransportStreamGetCurrentTuningStatus(TUNER_0, &current_tuning_status);
    REMOTEAVTACTION_NotifySignalState(current_tuning_status);

    return OK;
}

/* Handler API */
STATUS REMOTEAVTACTION_Handler(_in_ void *payload)
{
    PL_UMR_AVT_COMMAND *avt_payload = (PL_UMR_AVT_COMMAND *)payload;
    UBYTE *action_id = NULL;
    STATUS status = OK;

    EPGE_ENTRY_DBG((" REMOTEAVTACTION_Handler Entered "));

    if ((NULL == avt_payload) || (NULL == avt_payload->desc))
    {
        EPGE_ERROR_DBG((" REMOTEAVTACTION_Handler: NULL payload "));
        return status;
    }

    action_id = avt_payload->desc;
    EPGE_DBG((" REMOTEAVTACTION_Handler: ActionID = %d", *action_id));

    switch (*action_id)
    {
        case UMR_AVT_COMMAND_START_PLAY:
        {
            status = ProcessStartPlayRequest(avt_payload->desc);
        }
        break;

        case UMR_AVT_COMMAND_PLAY_SPEED:
        {
            status = ProcessSetSpeedRequest(avt_payload->desc);
        }
        break;

        case UMR_AVT_COMMAND_PLAY_JUMP:
        {
            status = ProcessSetPositionRequest(avt_payload->desc);
        }
        break;

        case UMR_AVT_COMMAND_STOP:
        {
            status = ProcessStopPlayRequest(avt_payload->desc);
        }
        break;

        case UMR_AVT_COMMAND_GET_MEDIA_INFO:
        {
            status = ProcessGetMediaInfoRequest(avt_payload->desc);
        }
        break;

        default:
        {
            EPGE_ERROR_DBG((" REMOTEAVTACTION_Handler: Undefined action type "
                "[ ActionID =%d ] ", *action_id));
            status = ERROR;
        }
        break;
    }

    APIUpnpFreePayloadBuffer(avt_payload->desc);

    EPGE_EXIT_DBG((" REMOTEAVTACTION_Handler "));
    return OK;
}

void REMOTEAVTACTION_NotifySignalState(_in_ TUNING_STATUS current_tuning_status)
{
    AVT_NOTIFY_STATUS_INFO status_info;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" REMOTEAVTACTION_NotifySignalState "));
    EPGE_DBG((" REMOTEAVTACTION_NotifySignalState: "
                        "current_tuning_status: %d \n", current_tuning_status));

    if (((TUNING_STATUS_LOCKED == current_tuning_status) ||
        (TUNING_STATUS_NOT_LOCKED == current_tuning_status)))
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);

        /* UMR-AVT plug-in only interested signal state for live mode */
        if (STREAM_TYPE_LIVE == stream_type)
        {
            ENGAPIStreamStateGetServiceLocator(xconn,
                &status_info.status_update.signal_info.locator);

            status_info.notification_id = UMR_AVT_RESP_SIGNAL_STATE;
            status_info.status_update.signal_info.stream_type = stream_type;
            status_info.status_update.signal_info.is_signal_lock =
                (TUNING_STATUS_LOCKED == current_tuning_status) ? TRUE:FALSE;

            EPGE_DBG((" REMOTEAVTACTION_NotifySignalState: stream type :%d ", stream_type));

            status = ConstructAndNotifyAVTReplyDesc(&status_info);
        }
    }

    EPGE_EXIT_DBG((" REMOTEAVTACTION_NotifySignalState: notification status %d", status));
}

STATUS REMOTEAVTACTION_NotifyStreamState(_in_ CONTEXT_ID context_id, _in_ ULONG notification,
    _in_ STREAM_TYPE stream_type, _in_ LOCATOR *loc, _in_ ULONG speed,
    _in_ ULONG pos, _in_ UBYTE delivery_type,_in_ UBYTE delivery_sub_type)
{
    AVT_NOTIFY_STATUS_INFO status_info;
    ULONG avt_response_id = 0;
    STATUS status = ERROR;
    BOOLEAN is_primary = FALSE;

    EPGE_ENTRY_DBG((" REMOTEAVTACTION_NotifyStreamState "));

    if ((NULL == loc) || ((OK == ENGAPIContextIsPrimaryContext(context_id, &is_primary)) && (FALSE == is_primary)))
    {
        EPGE_DBG(("REMOTEAVTACTION_NotifyStreamState:Invalid ARG "
                "loc[%p] is_primary[%d] context_id[%d]",
                loc, is_primary, context_id));
        return ERROR;
    }

    EPGE_DBG((" REMOTEAVTACTION_NotifyStreamState notification: %ld", notification));

    MapStreamNotificationsToAVT(notification, &avt_response_id);
    status_info.notification_id = avt_response_id;
    status_info.status_update.play_response.locator = *loc;
    status_info.status_update.play_response.delivery_type = delivery_type;
    status_info.status_update.play_response.delivery_sub_type = delivery_sub_type;
    status_info.status_update.play_response.stream_type = stream_type;
    status_info.status_update.play_response.playback_config.speed = speed;
    status_info.status_update.play_response.playback_config.position = pos;

    /* Retrieve from Cache, as nobody else is holding this info */
    if (STREAM_TYPE_HTTP_PLAYBACK == stream_type)
    {
        status_info.status_update.play_response.external_play_params = f_current_external_play_params;
    }

    status = ConstructAndNotifyAVTReplyDesc(&status_info);
    EPGE_EXIT_DBG((" REMOTEAVTACTION_NotifyStreamState "));
    return status;
}

STATUS REMOTEAVTACTION_NotifyStreamErrors(_in_ LOCATOR *locator,
    _in_ STREAM_TYPE stream_type, _in_ UMR_AVT_TRANSPORT_ERROR avt_errors)
{
    AVT_NOTIFY_STATUS_INFO status_info;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" REMOTEAVTACTION_NotifyStreamErrors "));

    if (NULL == locator)
    {
        return ERROR;
    }

    EPGE_DBG((" REMOTEAVTACTION_NotifyStreamErrors AVT error code: %d",
        avt_errors));

    status_info.notification_id = UMR_AVT_RESP_SYSTEM_ERROR;
    status_info.status_update.system_errors.locator = *locator;
    status_info.status_update.system_errors.stream_type = stream_type;
    status_info.status_update.system_errors.avt_error_code = avt_errors;

    if (STREAM_TYPE_HTTP_PLAYBACK == stream_type)
    {
        status_info.status_update.system_errors.external_play_params = f_current_external_play_params;
    }

    status = ConstructAndNotifyAVTReplyDesc(&status_info);
    EPGE_EXIT_DBG((" REMOTEAVTACTION_NotifyStreamErrors "));
    return status;
}

STATUS REMOTEAVTACTION_UpdateCommandStatus(_in_ ULONG payload_handle,
    _in_ ULONG action_status, _in_ ULONG failure_reason)
{
    UMR_AVT_TRANSPORT_ERROR avt_error_code = AVT_ERROR_NO_ERROR;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" REMOTEAVTACTION_UpdateCommandStatus "));
    EPGE_DBG((" REMOTEAVTACTION_UpdateCommandStatus: [failure_reason %ld] ",
        failure_reason));

    MapEPGFailuesToAVTErrors(failure_reason, &avt_error_code);
    status = UpdateCommandStatus(payload_handle, action_status, avt_error_code);

    EPGE_DBG((" REMOTEAVTACTION_UpdateCommandStatus: [status %d] ", status));
    EPGE_ENTRY_DBG((" REMOTEAVTACTION_UpdateCommandStatus "));

    return status;
}

STATUS REMOTEAVTACTION_UpdatePinStatus(_in_ ULONG status_reason)
{
    ULONG avt_pin_status = AVT_ERROR_NO_ERROR;
    ULONG avt_ca_reason  = UMR_AVT_NO_CA_CONDITION;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG((" REMOTEAVTACTION_UpdatePinStatus "));
    EPGE_DBG((" REMOTEAVTACTION_UpdatePinStatus:[status_reason %ld] ",status_reason));

    MapEPGPinStatusToAVTStatus(status_reason, &avt_pin_status, &avt_ca_reason);
    status = UpdatePinStatus(avt_pin_status, avt_ca_reason);

    EPGE_DBG((" REMOTEAVTACTION_UpdatePinStatus: [status %d] ", status));
    EPGE_ENTRY_DBG((" REMOTEAVTACTION_UpdatePinStatus "));

    return status;
}

STATUS REMOTEAVTACTION_NotifyCAViewingStatus(_in_ CONTEXT_ID context_id,
     _in_ LOCATOR *evt_loc, _in_ STREAM_TYPE stream_type, _in_ ULONG viewing_problem)
{
    LOCATOR loc_to_update = {0};
    STREAM_STATE current_stream_state = STREAM_STATE_NONE;
    STATUS status = ERROR;
    CONTEXT_ID primary_context_id = CONTEXT_ID_INVALID;
    UBYTE del_type = 0;
    UBYTE del_sub_type = 0;
    EPG_SERVICE_INFO serv_info = {{0}};
    BOOLEAN is_primary = FALSE;

    if ((NULL == evt_loc) || ((OK == ENGAPIContextIsPrimaryContext(context_id, &is_primary)) && (FALSE == is_primary)))
    {
        EPGE_DBG(("REMOTEAVTACTION_NotifyCAViewingStatus:Invalid ARG "
                "evt_loc[%p] is_primary[%d] context_id[%d]",
                evt_loc, is_primary, context_id));
        return ERROR;
    }

    EPGE_DBG((" REMOTEAVTACTION_NotifyCAViewingStatus: viewing_problem %lu \n ",
        viewing_problem));

    /* These conversions required as we are getting the evt_locator from Viewing
     * status Callback
     */
    if ((STREAM_TYPE_LIVE == stream_type) && (LOCATOR_TYPE_DVB_EVENT == evt_loc->loc_type))
    {
        APPBASE_GetServiceLocatorFromEventLocator(evt_loc, &loc_to_update);
    }
    else if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)
    {
        /* This event locator is invalid for RB playback */
        if (OK == ENGAPIStreamStateGetCurrentDecoderLocator(evt_loc))
        {
            XTVSIM_GetServiceLocatorFromXtvLocator(evt_loc, &loc_to_update);
        }
    }
    else
    {
        loc_to_update = *evt_loc;
    }

    /* If issues in viewing status which has to be notified to AVT as CA Failure */
    if (viewing_problem)
    {
        status = REMOTEAVTACTION_NotifyStreamErrors(&loc_to_update, stream_type,
            AVT_ERROR_CA_FAILURE);
    }
    else
    {
        /* If user watching the playback/live and he removes CARD and inserting back
         * in that case, UMR-AVT has to be updated with the status 'PLAYING'
         */
         if (OK == ENGAPIContextGetPrimaryContextID(&primary_context_id))
        {
            ENGAPIStreamStateGetCurrentDecoderStreamState(primary_context_id, &current_stream_state);
        }
        /* Other than 'STREAM_STATE_STARTED', the START_LIVE/START_PLAY will be
         * notified from streamstate to UMR-AVT
         */
        if (STREAM_STATE_STARTED == current_stream_state)
        {
            if ((STREAM_TYPE_LIVE == stream_type) ||
                (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type))
            {
                if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&loc_to_update, &serv_info))
                {
                    del_type = serv_info.hybrid_serv_info.delivery_type;
                    del_sub_type = serv_info.hybrid_serv_info.delivery_sub_type;
                }
                status = REMOTEAVTACTION_NotifyStreamState(context_id, E_XPVR_NOTIFY_START_LIVE,
                    stream_type, &loc_to_update, 0, 0, del_type,del_sub_type);
            }
            else if (STREAM_TYPE_PLAYBACK == stream_type)
            {
                status = REMOTEAVTACTION_NotifyStreamState(context_id, E_XPVR_NOTIFY_START_PLAY,
                    stream_type, &loc_to_update, 0, 0, 0, 0);
            }
        }
    }

    EPGE_DBG((" REMOTEAVTACTION_NotifyCAViewingStatus: [status: %d] ", status));
    return status;
}

static STATUS ProcessStartPlayRequest(_in_ void *payload)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    XLOCATOR xlocator = {{{0}}};
    XLOCATOR dest_xlocator = {{{0}}};
    UMR_AVT_TRANSPORT_ERROR response = AVT_ERROR_NO_ERROR;
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    XRCM_CONFLICT_HANDLE conflict_handle = 0;
    STATUS status = ERROR;
    XBOOL conflict_exists = XTRUE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    XSTATUS xstatus = XSTATUS_ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};

    remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_PLAY_START;
    status = ParseStreamPlayerActionRequests(payload,
                    &avt_stream_type, &remote_action_payload);

    if (OK == status)
    {
        if (STREAM_TYPE_PLAYBACK ==
            remote_action_payload.data.remote_play_params.stream_type)
        {
            if ((UMR_AVT_TRANSPORT_TYPE_RECORDED == avt_stream_type) &&
                (XSTATUS_OK != ENGAPIXTVEIMIsValidXTVProgramID(
                remote_action_payload.data.remote_play_params.locator.loc.xtv_prog_id)))
            {
                EPGE_ERROR_DBG(("ProcessStartPlayRequest: invalid XProgram id"));
                response = AVT_ERROR_CONTENT_NOT_FOUND;
            }
            else if ((UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == avt_stream_type) &&
                (XPROGRAM_ID_ILLEGAL == remote_action_payload.data.remote_play_params.locator.loc.xtv_prog_id))
            {
                EPGE_ERROR_DBG(("ProcessStartPlayRequest: invalid XProgram id"));
                response = AVT_ERROR_CONTENT_NOT_FOUND;
            }
        }
        else if (STREAM_TYPE_LIVE ==
            remote_action_payload.data.remote_play_params.stream_type)
        {
            /*Primary check is whether the given service ref is present in DB or not*/
            if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(
                &(remote_action_payload.data.remote_play_params.locator), &serv_info))
            {
                status = ENGAPIContextGetPrimaryContextID(&context_id);
                if ((OK == status) && (XSTATUS_OK == ENGAPIStreamStateGetSourceLocAndDestLoc(context_id,
                    &(remote_action_payload.data.remote_play_params.locator.loc.srv_ref), &dest_xlocator, &xlocator)))
                {
                    xstatus = ENGAPIXtvRcmCheckTunerImmediateConflict(
                            &xlocator, &dest_xlocator, &conflict_handle, &conflict_exists);

                    if ((XSTATUS_OK == xstatus) && (XTRUE == conflict_exists))
                    {
                        response = AVT_ERROR_TRANSPORT_LOCKED;
                        ENGAPIXtvRcmReleaseConflict(conflict_handle);
                    }
                    EPGE_DBG((" ProcessStartPlayRequest: [conflict_exists %d] ", conflict_exists));
                }
                else
                {
                    response = AVT_ERROR_UNSPECIFIED;
                }
            }
            else
            {
                response = AVT_ERROR_CONTENT_NOT_FOUND;
            }
        }
        else if (STREAM_TYPE_HTTP_PLAYBACK ==
            remote_action_payload.data.remote_play_params.stream_type)
        {
            CacheExternalPlayParams(&(remote_action_payload.data.remote_play_params.external_play_params));
            EPGE_DBG(("ProcessStartPlayRequest: STREAM_TYPE_HTTP_PLAYBACK"));
        }

        if (AVT_ERROR_NO_ERROR == response)
        {
            status = REMOTEACTION_NotifyRemoteAction(&remote_action_payload);
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        response = AVT_ERROR_UNSPECIFIED;
        EPGE_ERROR_DBG(("ProcessStartPlayRequest: "
            "Input Payload parsing Failed, can't Idetify the Event to Play"));
    }

    /* If the action request not posted to EPG */
    if (ERROR == status)
    {
        UpdateCommandStatus(remote_action_payload.handle,
            status, response);
    }

    return status;
}

static STATUS ProcessSetSpeedRequest(_in_ void *payload)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLOCATOR xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    UMR_AVT_TRANSPORT_ERROR response = AVT_ERROR_NO_ERROR;
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    STATUS status = ERROR;

    remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_SET_SPEED;
    status = ParseStreamPlayerActionRequests(payload,
                    &avt_stream_type, &remote_action_payload);

    if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK ==
                remote_action_payload.data.remote_play_params.stream_type)
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        if ((RB_STATE_STARTED != XTVREVIEWBUFFER_GetRBSTATE() &&
            RB_STATE_START_REQUESTED != XTVREVIEWBUFFER_GetRBSTATE()))
        {
            if (FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))
            {
                status = ERROR;
                MapRBStartStatusToAVTFailures(rbstart_error, &response);
            }
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    }

    if (OK == status)
    {
        status = REMOTEACTION_NotifyRemoteAction(&remote_action_payload);
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessSetSpeedRequest: "
            "Input Payload parsing Failed, can't Idetify the data"));

        /* If the action request not posted to EPG */
        UpdateCommandStatus(remote_action_payload.handle,
            status, response);
    }

    return status;
}

static STATUS ProcessSetPositionRequest(_in_ void *payload)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLOCATOR xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    UMR_AVT_TRANSPORT_ERROR response = AVT_ERROR_NO_ERROR;
    STATUS status = ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE dec_stream_type = STREAM_TYPE_NONE;
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    XDURATION real_duration = 0;

    remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_SET_POSITION;
    status = ParseStreamPlayerActionRequests(payload,
                &avt_stream_type, &remote_action_payload);

    if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK ==
                remote_action_payload.data.remote_play_params.stream_type)
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        if ((RB_STATE_STARTED != XTVREVIEWBUFFER_GetRBSTATE() &&
            RB_STATE_START_REQUESTED != XTVREVIEWBUFFER_GetRBSTATE()))
        {
            if (FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))
            {
                status = ERROR;
                MapRBStartStatusToAVTFailures(rbstart_error, &response);
            }
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    }

    /*CQ1934581: If the set position value is greater than the duration of the content, then
    AVT error should be returned. This check is done only for playback content which uses Absolute
    time unit (i.e starting from 0 and positive values above) and not required for RB playback
    which uses Relative time unit (i.e starting from live and negative values)*/
    if (STREAM_TYPE_PLAYBACK == remote_action_payload.data.remote_play_params.stream_type)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &dec_stream_type);
        ENGAPIStreamGetRealDuration(xconnection, &real_duration);

        if (remote_action_payload.data.remote_play_params.playback_config.position > real_duration)
        {
            status = ERROR;
            response = AVT_ERROR_INVALID_SEEK_TARGET;
        }
    }

    if (OK == status)
    {
        status = REMOTEACTION_NotifyRemoteAction(&remote_action_payload);
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessSetPositionRequest: "
            "Input Payload parsing Failed, can't Idetify the data"));

        /* If the action request not posted to EPG */
        UpdateCommandStatus(remote_action_payload.handle,
            status, response);
    }


    return status;
}

static STATUS ProcessStopPlayRequest(_in_ void *payload)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    UMR_AVT_TRANSPORT_ERROR response_to_avt = AVT_ERROR_NO_ERROR;
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    STATUS status = ERROR;

    remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_PLAY_STOP;
    status = ParseStreamPlayerActionRequests(payload,
                &avt_stream_type, &remote_action_payload);

    if (OK == status)
    {
        if ((STREAM_TYPE_PLAYBACK ==
            remote_action_payload.data.remote_play_params.stream_type))
        {
            if (XSTATUS_OK != ENGAPIXTVEIMIsValidXTVProgramID(
                remote_action_payload.data.remote_play_params.locator.loc.xtv_prog_id))
            {
                response_to_avt = AVT_ERROR_CONTENT_NOT_FOUND;
            }
        }
        else if (STREAM_TYPE_HTTP_PLAYBACK ==
            remote_action_payload.data.remote_play_params.stream_type)
        {
            /* clear the current playing params*/
            ClearExternalPlayParams();
        }
    }
    else
    {
        response_to_avt = AVT_ERROR_UNSPECIFIED;
        EPGE_ERROR_DBG(("ProcessStopPlayRequest: "
            "Input Payload parsing Failed, can't Idetify the Event to stop"));
    }

    if (OK == status)
    {
        status = REMOTEACTION_NotifyRemoteAction(&remote_action_payload);
    }
    else
    {
        /* If the action request not posted to EPG */
        UpdateCommandStatus(remote_action_payload.handle,
            status, response_to_avt);
    }

    return status;
}

static STATUS ProcessGetMediaInfoRequest(_in_ void *payload)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    UMR_AVT_TRANSPORT_ERROR response_to_avt = AVT_ERROR_UNSPECIFIED;
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    STATUS status = ERROR;

    status = ParseStreamPlayerActionRequests(payload,
                &avt_stream_type, &remote_action_payload);

    if (OK == status)
    {
        stream_type = remote_action_payload.data.remote_play_params.stream_type;


        if ((STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)
            || (STREAM_TYPE_PLAYBACK == stream_type)
            || (STREAM_TYPE_LIVE == stream_type))
        {
            response_to_avt = AVT_ERROR_NO_ERROR;
        }
        else
        {
            response_to_avt = AVT_ERROR_ACTION_NOT_ALLOWED;
        }
    }

    /* As UMS-plugin expecting command acceptance for all AVT commands */
    UpdateCommandStatus(remote_action_payload.handle,
        status, response_to_avt);

    if (AVT_ERROR_NO_ERROR == response_to_avt)
    {
        RespondToGetMediaInfo();
    }

    return status;
}

static void CopyRemoteActionExternalPlayData(UBYTE prop_id, UBYTE *buf_data, REMOTEACTION_EXTERNAL_PLAY_PARAMS *external_play_params, USHORT *bytes_read)
{
    USHORT str_len = 0;

    *bytes_read = 0;

    /* Only Title, Class and protocol info are supported as of now. */

    GET_USHORT_FROM_BE_PAYLOAD(str_len, buf_data);
    *bytes_read += sizeof(USHORT);

    switch(prop_id)
    {
       case UMR_AVT_PROP_DC_TITLE:
       {
         memcpy(external_play_params->content_title,buf_data,str_len);
       }
           break;

       case UMR_AVT_PROP_UPNP_CLASS:
       {
           memcpy(external_play_params->item_class,buf_data,str_len);
       }
           break;

       case UMR_AVT_PROP_RES_PROTOCOL_INFO:
       {
           memcpy(external_play_params->protocol_info,buf_data,str_len);
       }
           break;

       default:
            break;
    }

    *bytes_read += str_len;
}

static STATUS ParseStreamPlayerActionRequests(
                _in_ void                       *payload,
                _out_ UMR_AVT_TRANSPORT_TYPE    *avt_stream_type,
                _out_ REMOTE_ACTION_PAYLOAD     *action_payload)
{
    LOCATOR locator = {0};
    UBYTE *buf_data;
    ULONG speed = 0;
    ULONG position = 0;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    UBYTE action_id = 0;
    STATUS status = OK;
    USHORT desc_length = 0;
    USHORT actual_length_in_bytes = 0;
    USHORT uri_len = 0;
    UBYTE  prop_id = 0;
    USHORT bytes_read = 0;
    USHORT num_of_props = 0;

    action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
    /* Descriptor formats are referred in the latest
     *  NDS_MW_CORE_COMP_DEV_AVT_APPLICATION_INTERFACE_v3.doc
     */
    buf_data = (UBYTE*)payload;

    GET_UBYTE_FROM_PAYLOAD(action_id, buf_data);
    GET_USHORT_FROM_BE_PAYLOAD(desc_length, buf_data);

    EPGE_DBG((" ParseStreamPlayerActionRequests: DescID:%d Length:%d ",
        action_id, desc_length));

    if (desc_length <= 0)
    {
        EPGE_ERROR_DBG((" ParseStreamPlayerActionRequests: DescLength Undefined "));
        status = ERROR;
    }
    else
    {
        if(UMR_AVT_COMMAND_PLAY_SPEED == action_id)
        {
            GET_ULONG_FROM_BE_PAYLOAD(speed, buf_data);
            EPGE_DBG((" ParseStreamPlayerActionRequests: Speed:%lu ", speed));
        }
        else if (UMR_AVT_COMMAND_PLAY_JUMP == action_id)
        {
            GET_ULONG_FROM_BE_PAYLOAD(position, buf_data);
            EPGE_DBG((" ParseStreamPlayerActionRequests: Position:%lu ", position));
        }
        ExtractLocatorFromPayload(&buf_data, &stream_type, &locator, avt_stream_type);

        if (UMR_AVT_COMMAND_START_PLAY == action_id)
        {
            if (STREAM_TYPE_PLAYBACK == stream_type)
            {
                GET_ULONG_FROM_BE_PAYLOAD(position, buf_data);
                GET_ULONG_FROM_BE_PAYLOAD(speed, buf_data);
                EPGE_DBG((" ParseStreamPlayerActionRequests: Speed:%lu Position:%lu ",
                    speed, position));
            }
            else if (STREAM_TYPE_HTTP_PLAYBACK == stream_type)
            {
                /* Get the URI len here */
                GET_USHORT_FROM_BE_PAYLOAD(uri_len, buf_data);

                /* Copy the URI here */
                memcpy(action_payload->data.remote_play_params.external_play_params.content_url,buf_data,uri_len);

                buf_data += uri_len;

                /* Get the number of properties */
                GET_UBYTE_FROM_PAYLOAD(num_of_props, buf_data);

                /* Copy the metadata properties here */
                while(num_of_props-- != 0)
                {
                    GET_UBYTE_FROM_PAYLOAD(prop_id,buf_data);
                    CopyRemoteActionExternalPlayData(prop_id, buf_data, &(action_payload->data.remote_play_params.external_play_params), &bytes_read);
                    buf_data += bytes_read;
                }
            }
        }

        /* desc_length excludes action_id & desc_length fields, so that the actual size  */
        actual_length_in_bytes = desc_length + sizeof(UBYTE) + sizeof(USHORT);
        if (actual_length_in_bytes > MAX_DESC_LENGTH)
        {
            actual_length_in_bytes = MAX_DESC_LENGTH;
            EPGE_ERROR_DBG((" ParseStreamPlayerActionRequests: "
                "<!WARNING> desc_length exceeds caching size "));
        }

        f_current_action_payload_cache.actual_payload_size = actual_length_in_bytes;
        memcpy(f_current_action_payload_cache.input_payload, payload,
            actual_length_in_bytes);
        f_current_action_payload_cache.is_valid = TRUE;
        f_current_action_payload_cache.payload_handle++;

        action_payload->handle = f_current_action_payload_cache.payload_handle;

        action_payload->data.remote_play_params.stream_type = stream_type;
        action_payload->data.remote_play_params.playback_config.speed = speed;
        action_payload->data.remote_play_params.playback_config.position = position;
        action_payload->data.remote_play_params.locator = locator;
        EPGE_DBG((" ParseStreamPlayerActionRequests: generated Payload handle :%lu",
                            f_current_action_payload_cache.payload_handle));
    }

    EPGE_DBG((" ParseStreamPlayerActionRequests: [status: %d] ", status));
    return status;
}

static void CacheExternalPlayParams(REMOTEACTION_EXTERNAL_PLAY_PARAMS *play_params)
{
    f_current_external_play_params = *play_params;
}

static void ClearExternalPlayParams()
{
    memset(&f_current_external_play_params, 0, sizeof(REMOTEACTION_EXTERNAL_PLAY_PARAMS));
}

static STATUS UpdateCommandStatus(_in_ ULONG payload_handle,
    _in_ ULONG action_status, _in_ UMR_AVT_TRANSPORT_ERROR avt_error_code)
{
    AVT_NOTIFY_STATUS_INFO status_info;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" UpdateCommandStatus "));
    EPGE_DBG((" UpdateCommandStatus: [avt_error_code %d] ", avt_error_code));

    status_info.notification_id = UMR_AVT_RESP_COMMAND_ACCEPTANCE;
    status_info.status_update.action_status.acceptance_status = avt_error_code;
    status_info.status_update.action_status.payload_handle = payload_handle;
    status = ConstructAndNotifyAVTReplyDesc (&status_info);

    EPGE_DBG((" UpdateCommandStatus: [status %d] ", status));
    EPGE_EXIT_DBG((" UpdateCommandStatus "));

    return status;
}

static STATUS UpdatePinStatus(_in_ ULONG avt_pin_status, _in_ ULONG avt_ca_reason)
{
    AVT_NOTIFY_STATUS_INFO status_info;
    XCONNECTION            xconn       = XCONNECTION_INVALID;
    STREAM_TYPE            stream_type = STREAM_TYPE_NONE;
    STATUS                 status      = ERROR;

    EPGE_ENTRY_DBG((" UpdatePinStatus "));
    EPGE_DBG((" UpdatePinStatus AVT pin status: %ld, ca reason: %ld", avt_pin_status, avt_ca_reason));

    status_info.notification_id = UMR_AVT_RESP_USER_PIN_STATUS;
    status_info.status_update.pin_status_info.pin_status = avt_pin_status;
    status_info.status_update.pin_status_info.ca_condition = avt_ca_reason;

    status = ENGAPITransportStreamGetCurrentServiceLocator(&(status_info.status_update.pin_status_info.locator));
    if(status != OK)
    {
        EPGE_DBG((" UpdatePinStatus::ENGAPITransportStreamGetCurrentServiceLocator"
            "status: %ld ",status));
        return status;
    }

    status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
    if(status != OK)
    {
        EPGE_DBG((" UpdatePinStatus::ENGAPIStreamStateGetCurrentDecoderInfo"
            "status: %ld ",status));
        return status;
    }

    status_info.status_update.pin_status_info.stream_type = stream_type;
    status = ConstructAndNotifyAVTReplyDesc(&status_info);

    EPGE_DBG((" UpdatePinStatus status %ld", status));
    EPGE_EXIT_DBG((" UpdatePinStatus "));
    return status;
}

/* Get the sercvice related properties service name, service type and genre */
static void GetServiceRelatedProps(_in_ LOCATOR *serv_loc, _in_out_ AVT_RESPONSE_MEDIA_INFO *media_info)
{
    DVB_SERVICE_INFO serv_info = {0};
    USHORT channel_name_size = 0;

    channel_name_size = sizeof(media_info->channel_name);
    ENGAPIDvbSimGetServiceName(serv_loc, media_info->channel_name,
                               &channel_name_size);

    if(ENGAPIDvbSimGetServiceInfo(serv_loc, &serv_info) == OK)
    {
        media_info->service_type = serv_info.serv_type;
        memcpy(&(media_info->service_genre_info),
               &(serv_info.service_genre),
               sizeof(media_info->service_genre_info));
    }
}

/* Get the event related properties event name and event descriptor */
static void GetEventRelatedProps(_in_ LOCATOR *event_loc, _in_out_ AVT_RESPONSE_MEDIA_INFO *media_info)
{
    USHORT temp_size = 0;

    temp_size = sizeof(media_info->event_name);
    ENGAPIDvbEimGetEventName(event_loc,
                             media_info->event_name,
                             &temp_size);

    temp_size = sizeof(media_info->event_desc);
    ENGAPIDvbEimGetEventDescription(event_loc,
                                    media_info->event_desc,
                                    &temp_size);

    media_info->event_id = event_loc->loc.evt_ref.event_id;
}

/* Get the XTV event related properties */
static void GetXTVRelatedProps(_in_ LOCATOR *event_loc, _in_out_ AVT_RESPONSE_MEDIA_INFO *media_info)
{
    USHORT temp_size = 0;
    XSTATUS xstatus = X_OK;
    DVB_SERVICE_INFO service_info = {0};
    LOCATOR serv_locator = {0};
    STATUS status = ERROR;

    temp_size = sizeof(media_info->event_name);
    ENGAPIXtvEimGetXTVEventName(event_loc,
                                XTRUE,
                                media_info->event_name,
                                &temp_size);

    temp_size = sizeof(media_info->event_desc);
    ENGAPIXtvEimGetXTVEventDescription(event_loc,
                                       media_info->event_desc,
                                       &temp_size);

    ENGAPIXtvEimGetXTVEventBookingType(event_loc,
                                       &media_info->booking_type);

    temp_size = sizeof(media_info->channel_name);
    ENGAPIXtvEimGetXTVEventServiceName(event_loc,
                    media_info->channel_name, &temp_size);

    xstatus = ENGAPIXtvEimGetXTVEventServiceInfo(event_loc,
                                       &service_info);
    if(xstatus == OK)
    {
        APPBASE_GetLocatorFromServiceReference(&service_info.serv_ref,
                                               &serv_locator);

        status = ENGAPIDvbSimGetServiceInfo(&serv_locator,
                                            &service_info);
        if(status == OK)
        {
            media_info->service_type = service_info.serv_type;

            memcpy(&(media_info->service_genre_info),
                   &(service_info.service_genre),
                   sizeof(media_info->service_genre_info));
        }
    }
}

static void FetchTimeShiftedEventInfo(AVT_RESPONSE_MEDIA_INFO *media_info)
{
    STATUS status = NOT_OK;
    ULONG grid_query_start_time = 0;
    UBYTE grid_flags = 0;
    GRID_WINDOW_REQ grid_req;
    GRID_EVENT_INFO event_info;
    GRID_SERVICE_INFO service_info;
    GRID_WINDOW_RESP grid_resp;
    CRID_INFO crid_info;
    TAG request_handle = 0;

    memset(&grid_req, 0 , sizeof(grid_req));
    memset(&grid_resp, 0 , sizeof(grid_resp));
    memset(&service_info,0, sizeof(service_info));
    memset(&event_info,0, sizeof(event_info));
    memset(&crid_info,0, sizeof(crid_info));

    /*Calculate the start time based on the time shifted playback*/
    APIGetUtcNdsCurrentTime(&(grid_req.start_date_time));
    APINdsTimeToAnsiTimeType(&(grid_req.start_date_time),&grid_query_start_time);
    grid_query_start_time -= (media_info->playback_position/1000);
    APIAnsiTimeTypeToNdsTime(&grid_query_start_time,&(grid_req.start_date_time));

    grid_flags = (GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC);

    /*To include synopsis*/
    grid_req.flag = OOB_EI_IX_INCLUDE_SYNOPSIS;
    grid_req.include_current_event = TRUE;
    /*Put a dummy window value. This is required so that we can get the events from the CAL cache*/
    grid_req.window_duration = 18000;

    grid_resp.num_services = 1;
    grid_resp.no_of_events = 1;
    grid_resp.max_title_length = MAX_DVB_TITLE;
    grid_resp.max_synopsis_length = MAX_DVB_SYNOPSIS;
    grid_resp.grid_resp_serv = &service_info;

    service_info.no_of_events = 1;
    service_info.serv_ref = media_info->locator.loc.srv_ref;
    service_info.p_grid_event = &event_info;

    event_info.event_title = media_info->event_name;
    event_info.synopsis = media_info->event_desc;
    event_info.event_crid_info = &crid_info;

    status = APISchGridWindowEventsRequest(grid_flags,&grid_req,&request_handle,&grid_resp);
    if(status == OK)
    {
        /*Copy the event id*/
        media_info->event_id = grid_resp.grid_resp_serv->p_grid_event->event_id;
        EPGE_DBG(("Fetching media info for time shifted playback is success"));
    }
}

static void GetCurrentAspectRatioStatus(XCONNECTION             xconnection,
                                        AVT_RESPONSE_MEDIA_INFO *media_info)
{
    XSTATUS status = ERROR;
    VIDEO_CONFIG video_config = {0};

    status = APIEnquireVideoParameters(&video_config, xconnection);
    if (OK == status)
    {
        switch (video_config.aspect_ratio)
        {
            case AR16_9:
            {
                media_info->event_flags |= UMR_AVT_EVENT_X_FLAG_ASPECT_RATIO_16BY9;
            }
                break;

            case AR4_3:
            {
                media_info->event_flags |= UMR_AVT_EVENT_X_FLAG_ASPECT_RATIO_4BY3;
            }
                break;

            default:
                break;
        }
    }
    EPGE_DBG(("GetCurrentAspectRatioStatus: status[%d] aspect_ratio[%d] event_flags[%X]",
                status, video_config.aspect_ratio, media_info->event_flags));
}

static void GetCurrentAudioDolbyStatus(XCONNECTION xconnection,AVT_RESPONSE_MEDIA_INFO *media_info)
{
    STATUS status;
    USHORT audio_index = 0;
    USHORT total_num_audios = 1u;
    AUDIO_DESC_EX audio_desc = {0,{""}};

    status = APIEnquireCurrentAudioIndex(xconnection,&audio_index);
    if(status == OK)
    {
        status = APIGetAudioLangDescEx(xconnection,&(media_info->locator.loc.srv_ref),audio_index,&total_num_audios,&audio_desc);
        if(status == OK)
        {
            switch(audio_desc.type)
            {
                case AC3_AUDIO:
                {
                    media_info->event_flags |= UMR_AVT_EVENT_X_FLAG_AUDIO_DD;
                    break;
                }
                case AC3_PLUS_AUDIO:
                {
                    media_info->event_flags |= UMR_AVT_EVENT_X_FLAG_AUDIO_DD_PLUS;
                    break;
                }
                default:
                    break;
            }
        }
    }
}

static STATUS RespondToGetMediaInfo(void)
{
    AVT_NOTIFY_STATUS_INFO status_info;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE dec_stream_type = STREAM_TYPE_NONE;
    XDURATION real_duration = 0;
    LONG position = 0;
    LOCATOR event_ref = {0};
    AVT_RESPONSE_MEDIA_INFO *media_info = NULL;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;

    memset(&status_info, 0 , sizeof(status_info));
    media_info = &(status_info.status_update.media_info);

    ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &dec_stream_type);

    xstatus = ENGAPIStreamStateGetCurrentDecoderLocator(&(media_info->locator));

    if (XSTATUS_OK == xstatus)
    {
        if(dec_stream_type == STREAM_TYPE_LIVE)
        {
            GetServiceRelatedProps(&(media_info->locator),
                                    media_info);

            /*CQ2220836: Get the audio type for the current playing event. E.g. Dolby, Dolby plus, etc.*/
            /*Get the current active audio track index*/
            GetCurrentAudioDolbyStatus(xconnection,media_info);
            GetCurrentAspectRatioStatus(xconnection,media_info);

            /*FOR OTT live play back, postion needs to be filled */
            if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&(media_info->locator),
                &epg_serv_info))
            {
                if((epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP)&&
                   (epg_serv_info.hybrid_serv_info.delivery_sub_type == SERVICE_DEL_SUB_TYPE_ABR))
                {
                    ENGAPIStreamStateGetPlayPosition(xconnection, &position);
                    media_info->playback_position = (ULONG)position;
                }
            }

            /*If Playback position is greater than 0 for stream type LIVE, this indicates a timeshift playback on
              ABR service. Thus the current event should be decided based on the curent time shif time.*/
            if(media_info->playback_position > 0)
            {
                EPGE_DBG(("Fetching media info for time shifted playback"));
                FetchTimeShiftedEventInfo(media_info);
            }
            else
            {
                event_ref = media_info->locator;
                status = ENGAPIDvbEimGetCurrentEventInfo(&event_ref);
                if(status == OK)
                {
                    GetEventRelatedProps(&event_ref,
                                         media_info);
                }
            }
        }
        else if ((dec_stream_type == STREAM_TYPE_PLAYBACK) ||
                 (dec_stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
        {
            ENGAPIStreamStateGetPlayPosition(xconnection, &position);
            ENGAPIStreamGetRealDuration(xconnection, &real_duration);
            media_info->playback_position = (ULONG)position;
            media_info->recorded_duration = (ULONG)real_duration;

            GetXTVRelatedProps(&(media_info->locator),
                               media_info);
        }
        else
        {
            /* Should not come here */
            EPGE_DBG((" RespondToGetMediaInfo: Unexpected stream type passed [dec_stream_type %d] "
                      ,dec_stream_type));
        }
    }


    EPGE_DBG((" RespondToGetMediaInfo: [position %ld] "
              "[real duration %ld]", media_info->playback_position,
              media_info->recorded_duration));

    EPGE_DBG((" RespondToGetMediaInfo: [event_name %s] " "[channel_name %s]" \
               "[event_desc%s]" "[service_type %d]" ,
              media_info->event_name, media_info->channel_name,
              media_info->event_desc, media_info->service_type));

    if (STREAM_TYPE_HTTP_PLAYBACK == dec_stream_type)
    {
        status_info.status_update.play_response.external_play_params = f_current_external_play_params;
    }

    status_info.notification_id = UMR_AVT_RESP_GET_MEDIA_INFO;
    status_info.status_update.media_info.stream_type = dec_stream_type;

    status = ConstructAndNotifyAVTReplyDesc(&status_info);
    EPGE_DBG((" RespondToGetMediaInfo: [status %d] ", status));

    return status;
}

static BOOLEAN IsOTTService(REMOTEACTION_STREAMPLAY_PARAMS *params)
{
    if((params->stream_type == STREAM_TYPE_LIVE) &&
       (params->delivery_type == SERVICE_DELIVERY_TYPE_IP) &&
       (params->delivery_sub_type == SERVICE_DEL_SUB_TYPE_ABR))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static STATUS ConstructAndNotifyAVTReplyDesc(AVT_NOTIFY_STATUS_INFO *status_info)
{
    LOCATOR locator = {0};
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    UBYTE *buf_data = NULL;
    UBYTE *desc_length = NULL;
    STATUS status = OK;
    UBYTE reply_desc[MAX_AVT_REPLY_DESC_LENGTH] = {0};
    USHORT buffer_len = 0;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE dec_stream_type = STREAM_TYPE_NONE;
    LONG position = 0;

    buf_data = reply_desc;
    EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: [NotificationID: %d] ", status_info->notification_id));
    *buf_data++ = status_info->notification_id;

    /* desc length */
    desc_length = buf_data;
    buf_data += sizeof(USHORT);

    switch (status_info->notification_id)
    {
        case UMR_AVT_RESP_COMMAND_ACCEPTANCE:
        {
            /* Descriptor formats are referred in the latest
             *  NDS_MW_CORE_COMP_DEV_AVT_APPLICATION_INTERFACE_v3.doc
             *
             * responseID - 1byte
             * desc_length - 2bytes
             * Actionstatus - 4bytes
             * request_desc - n bytes
             */

            /* assign the acceptance status */
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data,
                status_info->status_update.action_status.acceptance_status);

            EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: [Engine cache handle %lu] "
                                "[EPG responsed handle %lu] ", f_current_action_payload_cache.payload_handle,
                                status_info->status_update.action_status.payload_handle));

            if (f_current_action_payload_cache.payload_handle ==
                status_info->status_update.action_status.payload_handle)
            {
                /* Before memcpy need to check payload validity */
                if (f_current_action_payload_cache.is_valid)
                {
                    memcpy(buf_data, f_current_action_payload_cache.input_payload, f_current_action_payload_cache.actual_payload_size);
                    buf_data += f_current_action_payload_cache.actual_payload_size;
                    EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: [request desc. attached] "));
                }

                f_current_action_payload_cache.is_valid = FALSE;
            }
        }
        break;

        case UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED:
        case UMR_AVT_RESP_END_OF_FILE_REACHED:
        case UMR_AVT_RESP_SIGNAL_STATE:
        case UMR_AVT_RESP_PLAY_SPEED:
        case UMR_AVT_RESP_POSITION_CHANGED:
        case UMR_AVT_RESP_PLAY_STARTED:
        case UMR_AVT_RESP_PLAY_STOPPED:
        {
            /* Descriptor formats are referred in the latest
             *  NDS_MW_CORE_COMP_DEV_AVT_APPLICATION_INTERFACE_v3.doc
             */

            if (UMR_AVT_RESP_PLAY_SPEED == status_info->notification_id)
            {
                /* Assign the speed */
                APPEND_ULONG_TO_BE_PAYLOAD(buf_data,
                    status_info->status_update.play_response.playback_config.speed);

                locator = status_info->status_update.play_response.locator;
                stream_type = status_info->status_update.play_response.stream_type;
                EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: SPEED changed to: %lu ",
                                    status_info->status_update.play_response.playback_config.speed));
            }
            else if((UMR_AVT_RESP_POSITION_CHANGED == status_info->notification_id)||
                    ((UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED == status_info->notification_id) &&
                     (IsOTTService(&status_info->status_update.play_response) == TRUE)))
            {
                locator = status_info->status_update.play_response.locator;
                stream_type = status_info->status_update.play_response.stream_type;

                if (IsOTTService(&status_info->status_update.play_response) == TRUE)
                {
                    /*For calculating the position for OTT service. The position which is passed here
                      is the offset from the current playing position, but for OTT service the
                      'RelativeTimePosition' keeps track of the time which is calculted from the
                      the current LIVE position*/
                    ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &dec_stream_type);
                    if(dec_stream_type == stream_type)
                    {
                        ENGAPIStreamStateGetPlayPosition( xconnection,&position);
                        APPEND_ULONG_TO_BE_PAYLOAD(buf_data,position);
                        EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: POSITION changed to: %d ",position));
                    }
                    else
                    {
                        EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: Notification stream type"
                                                            "is not same as the current xconn stream type. dec_stream_type: %d",
                                                            dec_stream_type));
                    }
                }
                else
                {
                    APPEND_ULONG_TO_BE_PAYLOAD(buf_data,
                        status_info->status_update.play_response.playback_config.position);
                }
                EPGE_DBG((" ConstructAndNotifyAVTReplyDesc: POSITION changed to: %lu ",
                                        status_info->status_update.play_response.playback_config.position));
            }
            else if (UMR_AVT_RESP_SIGNAL_STATE == status_info->notification_id)
            {
                *buf_data++ = status_info->status_update.signal_info.is_signal_lock;
                locator = status_info->status_update.signal_info.locator;
                stream_type = status_info->status_update.signal_info.stream_type;
            }
            else
            {
                locator = status_info->status_update.play_response.locator;
                stream_type = status_info->status_update.play_response.stream_type;
            }

            if(STREAM_TYPE_HTTP_PLAYBACK == stream_type)
            {
               AppendContentInfoIntoReplyDesc(&(status_info->status_update.play_response), &buf_data);
            }
            else
            {
               AppendLocatorIntoReplyDesc(&locator, stream_type, &buf_data);
            }

            if (UMR_AVT_RESP_PLAY_STARTED == status_info->notification_id)
            {
                if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)
                {
                    APPEND_ULONG_TO_BE_PAYLOAD(buf_data,
                        status_info->status_update.play_response.playback_config.speed);
                }
                else if(STREAM_TYPE_LIVE == stream_type)
                {
                    APPEND_UBYTE_TO_PAYLOAD(buf_data,
                    status_info->status_update.play_response.delivery_type);
                    /*Check for the sub type only if it is an IP service.
                      Only IP service can have a sub type. OTT or Multicast*/
                    if(status_info->status_update.play_response.delivery_type == SERVICE_DELIVERY_TYPE_IP)
                    {
                        APPEND_UBYTE_TO_PAYLOAD(buf_data,
                            status_info->status_update.play_response.delivery_sub_type);
                    }
                }
            }
        }
        break;

        case UMR_AVT_RESP_GET_MEDIA_INFO:
        {
            AppendMediaInfoIntoReplyDesc(&status_info->status_update.media_info,
                &buf_data);
        }
            break;

        case UMR_AVT_RESP_AVT_CONTENT_EXPIRED:
        {
            /* Descriptor formats are referred in the latest
             *  NDS_MW_CORE_COMP_DEV_AVT_APPLICATION_INTERFACE_v3.doc
             */
            AppendLocatorIntoReplyDesc(&locator, stream_type, &buf_data);
        }
        break;

        case UMR_AVT_RESP_SYSTEM_ERROR:
        {
            /* Descriptor formats are referred in the latest
             *  NDS_MW_CORE_COMP_DEV_AVT_APPLICATION_INTERFACE_v3.doc
             */
            /* Appening actual AVT error code based on Engine state */
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, status_info->status_update.system_errors.avt_error_code);
            /* add reserved area +12 as expected in the AVT response payload */
            buf_data += SYSTEM_ERROR_DESC_RESERVED1_BYTES;

            stream_type = status_info->status_update.system_errors.stream_type;
            locator = status_info->status_update.system_errors.locator;
            AppendLocatorIntoReplyDesc(&locator, stream_type, &buf_data);
        }
        break;

        case UMR_AVT_RESP_USER_PIN_STATUS:
        {
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, status_info->status_update.pin_status_info.pin_status);
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, status_info->status_update.pin_status_info.ca_condition);

            locator = status_info->status_update.pin_status_info.locator;
            stream_type = status_info->status_update.pin_status_info.stream_type;

            AppendLocatorIntoReplyDesc(&locator, stream_type, &buf_data);
        }
        break;

        default:
            status = ERROR;
            EPGE_ERROR_DBG((" ConstructAndNotifyAVTReplyDesc: [undefined notification] "));
        break;
    }

    if (OK == status)
    {
        /* Exclude the action_id & desc_length to calculate the length*/

        buffer_len = (buf_data -(UBYTE *)reply_desc) - (sizeof(UBYTE) + sizeof(USHORT));

        APPEND_USHORT_TO_BE_PAYLOAD(desc_length, buffer_len);
        status = API_UMR_AVT_UpdateStatus(reply_desc);
    }

    return status;
}

static void MapStreamNotificationsToAVT(_in_ ULONG stream_notification,
    _out_ ULONG *avt_response_id)
{
    EPGE_DBG((" MapStreamNotificationsToAVT: stream_notification: %lu ",
        stream_notification));

    switch (stream_notification)
    {
        case E_XPVR_NOTIFY_START_PLAY:
        case E_XPVR_NOTIFY_START_LIVE:
        {
            *avt_response_id = UMR_AVT_RESP_PLAY_STARTED;
        }
            break;

        case E_XPVR_NOTIFY_STOP_PLAY:
        case E_XPVR_NOTIFY_STOP_LIVE:
        {
            *avt_response_id = UMR_AVT_RESP_PLAY_STOPPED;
        }
            break;

        case E_XPVR_NOTIFY_REACHED_BEGIN:
        {
            *avt_response_id = UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED;
        }
            break;

        case E_XPVR_NOTIFY_REACHED_END:
        {
            *avt_response_id = UMR_AVT_RESP_END_OF_FILE_REACHED;
        }
            break;

        case E_XPVR_NOTIFY_OFFSET:
        {
            *avt_response_id = UMR_AVT_RESP_POSITION_CHANGED;
        }
            break;

        case E_XPVR_NOTIFY_SPEED:
        {
            *avt_response_id = UMR_AVT_RESP_PLAY_SPEED;
        }
            break;

        default:
        {

        }
    }

    EPGE_DBG((" MapStreamNotificationsToAVT: avt response id: %lu ",
        *avt_response_id));
}

static void MapEngineStreamTypeToAVTStreamType(
    _in_ STREAM_TYPE eng_stream_type, _in_ CONTENT_ORIGIN_TYPE origin_type, _out_ UMR_AVT_TRANSPORT_TYPE *avt_stream_type)
{
    EPGE_DBG((" MapEngineStreamTypeToAVTStreamType: Engine Stream Type: %d ",
        eng_stream_type));

    switch (eng_stream_type)
    {
        case STREAM_TYPE_LIVE:
        {
            *avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
        }
            break;

        case STREAM_TYPE_PLAYBACK:
        case STREAM_TYPE_RECORD:
        {
            if (origin_type == ORIGIN_TYPE_HOME_NETWORK)
            {
                *avt_stream_type = UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK;
            }
            else
            {
                *avt_stream_type = UMR_AVT_TRANSPORT_TYPE_RECORDED;
            }
        }
            break;

        case STREAM_TYPE_REVIEWBUFFER:
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
        {
            *avt_stream_type = UMR_AVT_TRANSPORT_TYPE_RB;
        }
            break;

        case STREAM_TYPE_HTTP_PLAYBACK:
        {
           *avt_stream_type = UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI;
        }
            break;

        default:
            *avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
            EPGE_ERROR_DBG((" MapEngineStreamTypeToAVTStreamType: Unsupported Engine Stream Type "));
            break;
    }

    EPGE_DBG((" MapEngineStreamTypeToAVTStreamType: Output AVT Stream Type: %d ",
        *avt_stream_type));
}

static void MapAVTStreamTypeToEngineType(
    _in_ UMR_AVT_TRANSPORT_TYPE avt_stream_type,_out_ STREAM_TYPE *eng_stream_type)
{
    EPGE_DBG((" MapAVTStreamTypeToEngineType: Stream Type of AVT handler: %d ", avt_stream_type));

    switch (avt_stream_type)
    {
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
        {
            *eng_stream_type = STREAM_TYPE_LIVE;
        }
            break;
        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            *eng_stream_type = STREAM_TYPE_PLAYBACK;
        }
            break;
        case UMR_AVT_TRANSPORT_TYPE_RB:
        {
            *eng_stream_type = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
        }
            break;

        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            *eng_stream_type = STREAM_TYPE_HTTP_PLAYBACK;
        }
            break;

        default:
        {
            *eng_stream_type = STREAM_TYPE_NONE;
            EPGE_ERROR_DBG((" MapAVTStreamTypeToEngineType: Unsupported Core Type "));
        }
            break;
    }
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static void MapRBStartStatusToAVTFailures(
    _in_ REVIEWBUFFER_START_STATE rbstart_state,_out_ UMR_AVT_TRANSPORT_ERROR *avt_error_code)
{
    EPGE_DBG((" MapRBStartStatusToAVTFailures: RB state status: %d ", rbstart_state));
    switch (rbstart_state)
    {
        case REVIEWBUFFER_START_STATE_SUCCESS:
        {
            *avt_error_code = AVT_ERROR_NO_ERROR;
        }
            break;

        case REVIEWBUFFER_START_STATE_HDD_POWER_OFF:
        case REVIEWBUFFER_START_STATE_EVENT_NOT_FOUND:
        {
            *avt_error_code = AVT_ERROR_CONTENT_NOT_FOUND;
        }
            break;

        case REVIEWBUFFER_START_STATE_CARD_ERROR:
        case REVIEWBUFFER_START_STATE_XTV_NOT_SUPPORTED:
        {
            *avt_error_code = AVT_ERROR_CA_FAILURE;
        }
            break;

        case REVIEWBUFFER_START_STATE_LIVE_IN_FASTZAP:
        {
            *avt_error_code = AVT_ERROR_TRANSPORT_LOCKED;
        }
            break;

        case REVIEWBUFFER_START_STATE_NOT_ALLOWED_SERVICE:
        case REVIEWBUFFER_START_STATE_PVR_NOT_ENABLED:
        {
            *avt_error_code = AVT_ERROR_ACTION_NOT_ALLOWED;
        }
            break;

        default:
        {
            *avt_error_code = AVT_ERROR_UNSPECIFIED;
            EPGE_ERROR_DBG((" MapRBStartStatusToAVTFailures: Unsupported Core Type "));
        }
            break;
    }
}
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

static void MapEPGFailuesToAVTErrors(_in_ ULONG faliure_reason, _out_ UMR_AVT_TRANSPORT_ERROR *avt_error_code)
{
    EPGE_DBG((" MapEPGFailuesToAVTErrors: EPG cmmand acceptance status: %lu ", faliure_reason));

    switch (faliure_reason)
    {
        case FAILURE_NONE:
        {
            *avt_error_code = AVT_ERROR_NO_ERROR;
        }
            break;

        case ACTION_NOT_ALLOWED:
        {
            *avt_error_code = AVT_ERROR_ACTION_NOT_ALLOWED;
        }
            break;

        case TRANSPORT_LOCKED:
        {
            *avt_error_code = AVT_ERROR_TRANSPORT_LOCKED;
        }
            break;

        case CONTENT_NOT_FOUND:
        {
            *avt_error_code = AVT_ERROR_CONTENT_NOT_FOUND;
        }
            break;

        case INVALID_SEEK_TARGET:
        {
            *avt_error_code = AVT_ERROR_INVALID_SEEK_TARGET;
        }
            break;

        case EPG_BUSY:
        {
            *avt_error_code = AVT_ERROR_SYSTEM_BUSY;
        }
            break;

        case NETWORK_ERROR:
        {
            *avt_error_code = AVT_ERROR_SERVER_NOT_REACHABLE;
        }
            break;

        case SERVER_NOT_AVAILABLE:
        {
            *avt_error_code = AVT_ERROR_SERVER_NOT_AVAILABLE;
        }
            break;

        case CA_PROBLEM:
        {
            *avt_error_code = AVT_ERROR_CARD_NOT_CONFIGURED;
        }
            break;

        default:
        {
            *avt_error_code = AVT_ERROR_UNSPECIFIED;
        }
            break;
    }
}

static void MapEPGPinStatusToAVTStatus(_in_ ULONG status_reason, _out_ ULONG *avt_pin_status, _out_ ULONG *avt_ca_reason)
{
    EPGE_DBG((" MapEPGPinStatusToAVTStatus:[status_reason %ld] ",status_reason));
        switch(status_reason)
        {
            case APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_SERVICE_BLOCKED:
                *avt_pin_status = UMR_AVT_USER_PIN_REQUIRED;
                *avt_ca_reason  = UMR_AVT_SERVICE_BLOCKED;
                break;

            case APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_EXCEEDED_EVENT_RATING:
                *avt_pin_status = UMR_AVT_USER_PIN_REQUIRED;
                *avt_ca_reason  = UMR_AVT_EXCEEDED_EVENT_RATING;
                break;

            case APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_EVENT_IS_LOCKED:
                *avt_pin_status = UMR_AVT_USER_PIN_REQUIRED;
                *avt_ca_reason  = UMR_AVT_EVENT_IS_LOCKED;
                break;

            case APPLICATION_STATUS_UPDATE_USER_PIN_INCORRECT:
                *avt_pin_status = UMR_AVT_USER_PIN_INCORRECT;
                *avt_ca_reason  = UMR_AVT_NO_CA_CONDITION;
                break;

            case APPLICATION_STATUS_UPDATE_USER_PIN_BLOCKED:
                *avt_pin_status = UMR_AVT_USER_PIN_BLOCKED;
                *avt_ca_reason  = UMR_AVT_NO_CA_CONDITION;
            break;

            case APPLICATION_STATUS_UPDATE_USER_PIN_CLEARED:
                *avt_pin_status = UMR_AVT_USER_PIN_CLEAR;
                *avt_ca_reason  = UMR_AVT_NO_CA_CONDITION;
                 break;

            case APPLICATION_STATUS_UPDATE_USER_PIN_CORRECT:
                *avt_pin_status = UMR_AVT_USER_PIN_CORRECT;
                *avt_ca_reason  = UMR_AVT_NO_CA_CONDITION;
                break;

            default:
                *avt_pin_status = AVT_ERROR_UNSPECIFIED;
                *avt_ca_reason  = UMR_AVT_NO_CA_CONDITION;
                break;
        }

    EPGE_DBG((" MapEPGPinStatusToAVTStatus:[avt_pin_status %ld][avt_ca_reason %d] ",
        *avt_pin_status, *avt_ca_reason));
}

static void ExtractLocatorFromPayload(_in_ UBYTE **desc,
    _out_ STREAM_TYPE *stream_type, _out_ LOCATOR *locator, _out_ UMR_AVT_TRANSPORT_TYPE *avt_stream_type)
{
    UBYTE *buf_data = NULL;
    USHORT folder_name_length = 0;
    UBYTE folder_name[XFILE_NAME_MAX_LEN] = {0};
    USHORT udn_length = 0;
    UBYTE udn_buffer[REMOTE_ACTION_AVT_MAX_UDN_SIZE+1] = {0};

    buf_data = *desc;
    GET_UBYTE_FROM_PAYLOAD(*avt_stream_type, buf_data);

    EPGE_DBG((" ExtractLocatorFromPayload: AVT Stream Type:%u ", *avt_stream_type));
    MapAVTStreamTypeToEngineType(*avt_stream_type, stream_type);

    if ((STREAM_TYPE_LIVE == *stream_type) ||
        (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == *stream_type))
    {
        locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;

        /* Assign Original. networkID */
        GET_USHORT_FROM_BE_PAYLOAD(locator->loc.srv_ref.original_network_id, buf_data);
        /* Assign transportStream ID */
        GET_USHORT_FROM_BE_PAYLOAD(locator->loc.srv_ref.transport_stream_id, buf_data);
        /* Assign Service ID */
        GET_USHORT_FROM_BE_PAYLOAD(locator->loc.srv_ref.service_id, buf_data);

        EPGE_DBG((" ExtractLocatorFromPayload: Locator Details"
                            "[ServiceID:%u TsID:%u ONID:%u]",
                            locator->loc.srv_ref.service_id,
                            locator->loc.srv_ref.transport_stream_id,
                            locator->loc.srv_ref.original_network_id));
    }
    else if (STREAM_TYPE_PLAYBACK == *stream_type)
    {
        if(UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == *avt_stream_type)
        {
            GET_UBYTE_FROM_PAYLOAD(udn_length, buf_data);

            if (udn_length == REMOTE_ACTION_AVT_MAX_UDN_SIZE)
            {
                memcpy_s(udn_buffer, REMOTE_ACTION_AVT_MAX_UDN_SIZE, buf_data, udn_length);
                buf_data += udn_length;
                udn_buffer[REMOTE_ACTION_AVT_MAX_UDN_SIZE] = '\0';
            }
            EPGE_DBG((" ExtractLocatorFromPayload: udn_buffer:%s ",
                udn_buffer));
        }
        GET_UBYTE_FROM_PAYLOAD(folder_name_length, buf_data);

        if (folder_name_length < XFILE_NAME_MAX_LEN)
        {
            memcpy(folder_name, buf_data, folder_name_length);
            buf_data += folder_name_length;

#if 0
            if (XSTATUS_OK != XTVEIM_GetXTVLocatorFromFileName(
                folder_name, folder_name_length, locator))
            {
                EPGE_ERROR_DBG((" ExtractLocatorFromPayload: xtv loc fetching failed"));
            }
#else
            /* CSCvn40319- Using prog id as per upnp spec */
            /* Playback fails from voice app on SFRB content because of folder_name as RBS0
               which would be same for all events in actively growing RB.
               As per upnp spec, xtv prog id is used for url.
               UPNPS_UMS_DM also updated for not to use folder_name */
            locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
            sscanf((const char *)folder_name, "%lX", &(locator->loc.xtv_prog_id));

            if ((UMR_AVT_TRANSPORT_TYPE_RECORDED == *avt_stream_type) &&
                (XSTATUS_OK != LPS_API_IsValidXTVProgramID(locator->loc.xtv_prog_id)))
            {
                EPGE_DBG((" ExtractLocatorFromPayload: invalid xtv_prog_id:%lu not found in catalogue",
                    locator->loc.xtv_prog_id));
            }
            else if ((UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == *avt_stream_type) &&
                        (XPROGRAM_ID_ILLEGAL == locator->loc.xtv_prog_id))
            {
                EPGE_DBG((" ExtractLocatorFromPayload: invalid xtv_prog_id:%lu received",
                    locator->loc.xtv_prog_id));
            }
#endif
        }

        EPGE_DBG((" ExtractLocatorFromPayload: xtv_prog_id:%lu ",
            locator->loc.xtv_prog_id));
        if(UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == *avt_stream_type)
        {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            if (OK != APPBASE_CreateXTVEventLocatorForHomeNetwork(locator->loc.xtv_prog_id, udn_buffer, locator))
            {
                EPGE_DBG((" ExtractLocatorFromPayload: APPBASE_CreateXTVEventLocatorForHomeNetwork:"
                                 "invalid xtv event "));
            }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        }
    }
    else if (STREAM_TYPE_HTTP_PLAYBACK == *stream_type)
    {
          /* Do Nothing */
    }
    else
    {
        EPGE_ERROR_DBG((" ExtractLocatorFromPayload: Undefined StreamType "));
    }

    *desc = buf_data;
}

static void AppendContentInfoIntoReplyDesc(
        REMOTEACTION_STREAMPLAY_PARAMS *play_params, UBYTE **desc)
{
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    UBYTE *reply_desc = *desc;
    LOCATOR *locator;
    USHORT value_len = 0;

    locator = &play_params->locator;

    MapEngineStreamTypeToAVTStreamType(play_params->stream_type, locator->origin_type, &avt_stream_type);
    /* assign stream source type */
    *reply_desc++ = avt_stream_type;

    /* Assign locator info based on avt stream types */
    if (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == avt_stream_type)
    {

        EPGE_DBG((" AppendContentInfoIntoReplyDesc: EXTERNAL_URI Details"));

        /*Append URL*/
        value_len = strlen ((const char*)play_params->external_play_params.content_url);

        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc,value_len);

        memcpy(reply_desc,play_params->external_play_params.content_url,value_len);
        reply_desc += value_len;

        /*Append Title*/
        value_len = strlen ((const char*)play_params->external_play_params.content_title);

        APPEND_UBYTE_TO_PAYLOAD(reply_desc,UMR_AVT_PROP_DC_TITLE);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc,value_len);

        memcpy(reply_desc,play_params->external_play_params.content_title,value_len);
        reply_desc += value_len;

        /*Append Class*/
        value_len = strlen ((const char*)play_params->external_play_params.item_class);

        APPEND_UBYTE_TO_PAYLOAD(reply_desc,UMR_AVT_PROP_UPNP_CLASS);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc,value_len);

        memcpy(reply_desc,play_params->external_play_params.item_class,value_len);
        reply_desc += value_len;

        /*Append Protocol Info */
        value_len = strlen ((const char*)play_params->external_play_params.protocol_info);

        APPEND_UBYTE_TO_PAYLOAD(reply_desc,UMR_AVT_PROP_RES_PROTOCOL_INFO);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc,value_len);

        memcpy(reply_desc,play_params->external_play_params.protocol_info,value_len);
        reply_desc += value_len;

    }
    else
    {
        EPGE_ERROR_DBG((" AppendContentInfoIntoReplyDesc: [undefined stream type] "));
    }

    *desc = reply_desc;
}


static void AppendLocatorIntoReplyDesc(
    _in_ LOCATOR *locator, _in_ STREAM_TYPE stream_type, _in_out_ UBYTE **desc)
{
    UMR_AVT_TRANSPORT_TYPE avt_stream_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
    UBYTE *reply_desc = *desc;
    UBYTE *folder_name_length = NULL;
    USHORT xtv_evt_filename_length = 0;

    MapEngineStreamTypeToAVTStreamType(stream_type, locator->origin_type, &avt_stream_type);
    /* assign stream source type */
    *reply_desc++ = avt_stream_type;

    /* Assign locator info based on avt stream types */
    if ((UMR_AVT_TRANSPORT_TYPE_LIVE == avt_stream_type) ||
        (UMR_AVT_TRANSPORT_TYPE_RB == avt_stream_type))
    {
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, locator->loc.srv_ref.original_network_id);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, locator->loc.srv_ref.transport_stream_id);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, locator->loc.srv_ref.service_id);

        EPGE_DBG((" AppendLocatorIntoReplyDesc: Locator Details"
                            "[ServiceID:%x TsID:%x ONID:%x]",
                            locator->loc.srv_ref.service_id,
                            locator->loc.srv_ref.transport_stream_id,
                            locator->loc.srv_ref.original_network_id));

    }
    else if ((UMR_AVT_TRANSPORT_TYPE_RECORDED == avt_stream_type) ||
             (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == avt_stream_type))
    {
        if (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == avt_stream_type)
        {
            /* Appending udn length */
            *reply_desc = REMOTE_ACTION_AVT_MAX_UDN_SIZE;
            reply_desc += sizeof(UBYTE);

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            /* Appending udn buffer */
            APPBASE_GetUdnFromCU(locator->content_identifier,
                                         (REMOTE_ACTION_AVT_MAX_UDN_SIZE+1), reply_desc);
            EPGE_DBG(("AppendLocatorIntoReplyDesc reply_desc_udn[%s]", reply_desc));
#endif
            /* Skipping udn buffer length */
            reply_desc += REMOTE_ACTION_AVT_MAX_UDN_SIZE;
        }

        xtv_evt_filename_length = XFILE_NAME_MAX_LEN;
        folder_name_length = reply_desc;
        reply_desc += sizeof(UBYTE);

#if 0
        XTVEIM_GetFileNameFromXTVEvent(locator, reply_desc, &xtv_evt_filename_length);
        /* As needs to exclude the null character in descriptor */
        xtv_evt_filename_length -= 1;
        *folder_name_length = xtv_evt_filename_length;
        reply_desc += xtv_evt_filename_length;
#else
        /* CSCvn40319- Using prog id as per upnp spec */
        /* Playback fails from voice app on SFRB content because of folder_name as RBS0
           which would be same for all events in actively growing RB.
           As per upnp spec, xtv prog id is used for url.
           UPNPS_UMS_DM also updated for not to use folder_name */
        *folder_name_length = snprintf((const char *)reply_desc, xtv_evt_filename_length, "%lX", locator->loc.xtv_prog_id);

        /* Skipping folder name length */
        reply_desc += *folder_name_length;
#endif

        EPGE_DBG((" AppendLocatorIntoReplyDesc: Locator Details"
                            "[xtv progid:%lx]",
                            locator->loc.xtv_prog_id));
    }
    else
    {
        EPGE_ERROR_DBG((" ConstructAndNotifyAVTReplyDesc: [undefined stream type] "));
    }

    *desc = reply_desc;
}

static void AppendMediaInfoIntoReplyDesc(_in_ AVT_RESPONSE_MEDIA_INFO *media_info,
    _in_out_ UBYTE **desc)
{
    LOCATOR serv_locator = {0};
    UBYTE *reply_desc = *desc;
    USHORT len = 0;
    UBYTE indx = 0;
    UBYTE no_props_added = 0;
    UBYTE *no_of_props = NULL;
#ifdef FEATURE_IP_PDL
    LOCATOR ip_event_locator = {0};
    BOOLEAN is_download = FALSE;
#endif

    /* 'GET MEDIA INFO REPLY' desc. - Syntax
     * Action ID('9')       - [1 Byte]
     * desc_length          - [2 Bytes]
     * type                 - [1 Byte]
     * If (type == LIVE) {
     *  network_id          - [2 Bytes]
     *  transport_stream_id - [2 Bytes]
     *  service_id          - [2 Bytes]
     *  Reserved            - [16 Bytes]
     * }
     * If (type == RB_PLAY) {
     *  network_id          - [2 Bytes]
     *  transport_stream_id - [2 Bytes]
     *  service_id          - [2 Bytes]
     *  Reserved            - [16 Bytes]
     * }
     * If (type == RECORDED) {
     *  Folder_name_length  - [1 Byte]
     *  Folder_name         - [Folder_name_length bytes]
     *  Reserved            - [16 Bytes]
     * }
     * Num_of_props         - [1 Byte]
     * For (i=0; i< Num_of_props_; i++) {
     * Property Type1       - [1 Byte]
     * Property Length      - [2 Bytes]
     * Property Value       - [Property Length Bytes]
     */

    if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == media_info->stream_type)
    {
        XTVSIM_GetServiceLocatorFromXtvLocator(&media_info->locator, &serv_locator);
        media_info->locator = serv_locator;
    }

    AppendLocatorIntoReplyDesc(&media_info->locator, media_info->stream_type, &reply_desc);

    /* reserved 16 bytes */
    reply_desc += 16;

    /* Store the pointer where the no. of props shall be added later */
    no_of_props = reply_desc;
    reply_desc += 1;

    EPGE_DBG((" AppendMediaInfoIntoReplyDesc: Media Info [playback position -%lu] "
        "[record duration -%lu] ", media_info->playback_position,
        media_info->recorded_duration));

    /* Append Media Info Properties */

    if((media_info->stream_type == STREAM_TYPE_PLAYBACK) ||
        (media_info->stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
    {
        /* Append value for property 'position' */
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_POSITION);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(ULONG));
        APPEND_ULONG_TO_BE_PAYLOAD(reply_desc, media_info->playback_position);
        ++no_props_added;


        /* Append value for property 'current track duration' */
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_TRACK_DURATION);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(ULONG));
        APPEND_ULONG_TO_BE_PAYLOAD(reply_desc, media_info->recorded_duration);
        ++no_props_added;

#ifdef FEATURE_IP_PDL
        if ((media_info->stream_type == STREAM_TYPE_PLAYBACK) &&
            (OK == ENGAPIXtvEimIsDownloadEvent(&(media_info->locator),&is_download)) &&
            (is_download))
        {
            if (OK == LPS_API_GetIPEventLocator(&(media_info->locator), &ip_event_locator))
            {
                APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_PDL_CATALOG_ID);
                APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(USHORT));
                APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, ip_event_locator.loc.ip_evt_loc.catalogue_id);
                ++no_props_added;

                APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_PDL_ASSET_ID);
                APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(ULONG));
                APPEND_ULONG_TO_BE_PAYLOAD(reply_desc, ip_event_locator.loc.ip_evt_loc.programme_id);
                ++no_props_added;

                APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_PDL_GROUP_ID);
                APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(ULONG));
                APPEND_ULONG_TO_BE_PAYLOAD(reply_desc, ip_event_locator.loc.ip_evt_loc.group_programme_id);
                ++no_props_added;
            }
        }
#endif
    }
    else if(media_info->stream_type == STREAM_TYPE_LIVE)
    {
    /* Append value for property 'current event id' */
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_EVENT_ID);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(USHORT));
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, media_info->event_id);
        ++no_props_added;

        /*Append value for property 'position' for OTT service. Playback position
          would be other than zero, only if it's an OTT service*/
        if(media_info->playback_position)
        {
            APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_POSITION);
            APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(ULONG));
            APPEND_ULONG_TO_BE_PAYLOAD(reply_desc, media_info->playback_position);
            ++no_props_added;
        }

        /*Append value for event 'x_flags' property*/
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_EVENT_X_FLAGS);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(UBYTE));
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, media_info->event_flags);
        ++no_props_added;
    }

    /* Append value for property 'current event name' */
    APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_EVENT_NAME);
    /*ULive01943562: Replacing all strlen with APIStrLen as the string properties are
                     recieved in DVB text encoding*/
    APIStrLen(media_info->event_name,&len);
    APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, len);
    memcpy(reply_desc, media_info->event_name, len);
    reply_desc+=len;
    ++no_props_added;

    /* Append value for property 'current event description' */
    APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_EVENT_DESCR);
    APIStrLen(media_info->event_desc,&len);
    APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, len);
    memcpy(reply_desc, media_info->event_desc, len);
    reply_desc+=len;
    ++no_props_added;

    /* Append value for property 'current channel name ' */
    /* For PDL channel name is not applicable so add only if its valid */
    if((media_info->booking_type != XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) &&
       (media_info->booking_type != XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
    {
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_CHANNEL_NAME);
        APIStrLen(media_info->channel_name,&len);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, len);
        memcpy(reply_desc, media_info->channel_name, len);
        reply_desc+=len;
        ++no_props_added;
    }

    /* Append value for property 'current service type ' */
    APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_SERV_TYPE);
    APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(UBYTE));
    APPEND_UBYTE_TO_PAYLOAD(reply_desc, media_info->service_type);
    ++no_props_added;


    /* Append value for property 'current service genre ' */
    for(indx = 0; indx < media_info->service_genre_info.genre_list_size; indx++)
    {
        APPEND_UBYTE_TO_PAYLOAD(reply_desc, UMR_AVT_PROP_CURR_SERV_GENRE);
        APPEND_USHORT_TO_BE_PAYLOAD(reply_desc, sizeof(ULONG));
        APPEND_ULONG_TO_BE_PAYLOAD(reply_desc, media_info->service_genre_info.genre_list[indx]);
        ++no_props_added;
    }

    EPGE_DBG((" AppendMediaInfoIntoReplyDesc: [no_props_added -%u] ",
              no_props_added));

    *no_of_props = no_props_added;

    *desc = reply_desc;
}
#endif /* FEATURE_UPNP_MEDIARENDERER */

