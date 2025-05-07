/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD
*  Task/Module Name    :  PLAYER
*  File Name           :  vcal_nds.c
*  Author              :  Felix J.
*  Originated          :  April 29, 2006
*
*  Description         :  VOD Client Abstraction Layer
*                         The VCAL implementation for communication with
*                         SRM & VOD Server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   Aug 14 2007 13:39:56  $
*
******************************************************************************/
#ifdef NDS_VOD_CLIENT_USED
/* Standard Includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* General Includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"


/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apierror.h"	/* ULive01712034 */
#include "apirtc.h"

/* Intermodule includes */
#include "socket.h"
#include "coretask.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "v_ip.h"
#include "v_cable.h"
#include "vcal.h"
#include "rtsptype.h"
#include "rtspapi.h"
#include "apixdbg.h"
#include "svmdiags.h"
#include "rtc.h"
#ifdef OCT_USED
#include "provmgr.h"
#include "oct_nq.h"
#endif
#include "hwei_bo.h"
#include "cmi_cmm.h"

#define RTSP_PROTOCOL_LEN 7 /* 7 bytes for the "rtsp://" part   */

#define MAX_VOD_PLAYER_SESSIONS (1) /* TEMP FIX */

#define INVALID_PLAY_POSITION (0xFFFFFFFF)
#define GET_PLAY_POSITION_TIMEOUT (200)

#define PLAY_POSITION_ACQ_TIMEOUT (2)
#define PLAY_POSITION_ACQ_SUCCESS (3)
#define PLAY_POSITION_ACQ_FAILURE (4)
#define PLAY_POSITION_ACQ_INIT    (5)

/* States in acquiring TSTV window similar to GET position */
#define GET_TSTV_WINDOW_TIMEOUT (GET_PLAY_POSITION_TIMEOUT)
#define TSTV_WINDOW_ACQ_TIMEOUT (2)
#define TSTV_WINDOW_ACQ_SUCCESS (3)
#define TSTV_WINDOW_ACQ_FAILURE (4)
#define TSTV_WINDOW_ACQ_INIT    (5)

#define POSITION_UPDATE_TIMER_INTERVAL_IN_MS (1000)

/*Below 3 defines used only for BITBAND_IP_VOD_CLIENT */
#define  RTSP_NAT_FIREWALL_PACKET_FREQ_MIN  (250)
#define  RTSP_NAT_FIREWALL_PACKET_FREQ_MAX (1000)
#define  RTSP_NAT_FIREWALL_PACKET_RETRIES (15)

#define MAX_REQ_ID_VALUE   (32767)

/*CQ 769887 for KBW the server ping timeout is 15mins
  so we consider the timeout as half of that so we can
  send another PING if the first one fails before server
  times out */
#define PING_TIMEOUT       (7*60)

#define PLAYER_NO_ERROR (0)

#define RTSP_ERR_CODE_INVALID   (0xFFFFFFFF)    /* ULive01712034 */

/* CQ 899404 */
/* Require strings used in KBW and SCTV VOD clients */
#define REQUIRE_STR_S1 "com.comcast.ngod.s1"
#define REQUIRE_STR_C1 "com.comcast.ngod.c1"

/* For SCTV Cable VOD, we use transport stream id and network id as 0xffff */
#define DEFAULT_TS_ID 0xffff
#define DEFAULT_NETWORK_ID 0xffff

typedef struct vod_vcal_session
{
    /* In case of TANDBERG Cable VOD system,
       RTSP SETUP is sent to SRM & PLAY command to VOD server */
    ULONG srm_rtsp_client_handle;
    OS_EVENT *sync_semaphore;
    ULONG current_play_position;
    UBYTE play_position_acq_status;
    BOOLEAN is_acs_initialized; /* Holds the ACS Initialization status for Wenzhou VOD*/
    MEMORY_TAG http_cookie_tag; /* Holds the HTTP heartbeat cookie (JSESSIONID) */
    MEMORY_TAG heart_beat_url_tag; /* Holds the Http Heartbeat URL */
    ULONG service_heartbeat_interval; /* Holds the HHTP heart-beat interval */
    ACS_START_HEARTBEAT_TYPE last_hwei_start_hb_type; /* Stores the last HTTP heart-beat type */
    HEARTBEAT_REASON last_hwei_hb_reason; /* Stores the last HTTP heart beat reason */
    VCAL_CONTENT_TYPE content_type; /* Below entities are Added for TSTV */
    ULONG tstv_window_start_time; /* Stores the last queried TSTV window start time */
    ULONG tstv_window_end_time; /* Stores the last queried TSTV window end time */
    UBYTE tstv_window_acq_status; /* Stores the TSTV window acquisition status */
    BOOLEAN report_srm_ping_status; /* Stores the SRM ping report status */
    BOOLEAN report_vodserver_ping_status; /* Stores the VOD server Ping report status */
}VOD_VCAL_SESSION;

typedef struct bitband_ip_vod_vcal_session
{
    ULONG ssrc;
}BITBAND_IP_VOD_VCAL_SESSION;

typedef struct nds_vcal_session
{
    BYTE vod_content_url[MAX_RTSP_URL_LENGTH];
    ULONG client_handle;
    ULONG vod_server_rtsp_client_handle;
    VCAL_CLIENT_TYPE client_type;
    VCAL_CLIENT_STATE client_state;
    VCAL_NOTIFY_EVENT_CB callback;
    void *callback_tag;        /* Latest tag supplied with call.
                                  There is a possibility of tags getting overridden
                                  since we store only the last tag ..
                                  Beware!!! */
    BOOLEAN in_use;
    union
    {
        BITBAND_IP_VOD_VCAL_SESSION bb_session_params;
        VOD_VCAL_SESSION session_params;
    }session;
}NDS_VCAL_SESSION;

static NDS_VCAL_SESSION nds_vcal_session[MAX_VOD_PLAYER_SESSIONS];

static void VodServerRTSPCallback(ULONG rtsp_session_handle,
                                  ULONG event,
                                  USHORT status,
                                  void *payload);
static void SrmRTSPCallback(ULONG rtsp_session_handle,
                            ULONG event,
                            USHORT status,
                            void *payload);

static NDS_VCAL_SESSION *MapVcalClientHandle(ULONG client_handle);
static NDS_VCAL_SESSION *MapVodServerRtspClientHandleToVcalSession(ULONG vod_server_rtsp_handle);
static NDS_VCAL_SESSION *GetFreeVcalSession(void);

static STATUS FreeVcalSession(NDS_VCAL_SESSION *vcal_session);
static void GetRTSPSessionSeqId(USHORT *session_seq_id);

void ReportDiagnosticParameter(DIAGNOSTIC_TYPE diag_type, void *parameter);
static void CheckAndConvertAnnounceEventToPlayerError(NDS_VCAL_SESSION *vcal_session, ULONG event, USHORT *player_error_code);
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
static STATUS AcsInitializationVcalCallback(ULONG event, void *payload, ULONG payload_size, void *tag);
static STATUS AcsHeartbeatDaemonVcalCallback(ULONG event, void *payload, ULONG payload_size, void *tag);
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
static void MapKBWAnnounceEventToPlayerError(ULONG event, USHORT *player_error_code);
static void MapHuaweiAnnounceEventToPlayerError(ULONG event, USHORT *player_error_code);
static void MapSeachangeAnnounceEventToPlayerError(ULONG event, USHORT *player_error_code);
static void MapSRMRtspErrorToPlayerError(NDS_VCAL_SESSION *vcal_session, USHORT status, USHORT* player_error_code, UBYTE* extended_error_code);
static void MapGeneralRtspErrorToPlayerError(USHORT status, USHORT* player_error_code, UBYTE* extended_error_code);
static void MapHuaweiRtspErrorToPlayerError(USHORT status, USHORT* player_error_code, UBYTE* extended_error_code);
static HEARTBEAT_REASON MapRTSPErrorToHeartBeatReason(USHORT status);

static void SetRtspConfigParamsForTDGIPClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                              VCAL_CLIENT_CONFIG *client_config);
static void SetRtspConfigParamsForTDGCableClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                 VCAL_CLIENT_CONFIG *client_config);
static void SetRtspConfigParamsForBitBandIPClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                  VCAL_CLIENT_CONFIG *client_config);
static void SetRtspConfigParamsForCiscoCableClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                   VCAL_CLIENT_CONFIG *client_config);
static void SetRtspConfigParamsForEventisCableClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                      VCAL_CLIENT_CONFIG *client_config);
/* CQ 892889 */
static void HandleRtspPositionUpdate(NDS_VCAL_SESSION *vcal_session, USHORT status, void *payload);
static void HandleRtspWindowUpdate(NDS_VCAL_SESSION *vcal_session, USHORT status, void *payload);
static void MapVODRtspErrorToPlayerError(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                         USHORT* player_error_code, UBYTE* extended_error_code);
static void HandleDefaultRtspPlayEvent(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                       ULONG rtsp_session_handle, ULONG *event_to_send);
static void HandleRtspPlayEventForHuawei(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                         ULONG rtsp_session_handle, ULONG *event_to_send);
static void HandleRtspPlayEventForBitband(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                          ULONG rtsp_session_handle, ULONG *event_to_send);
static void HandleRtspAnnounceEvent(NDS_VCAL_SESSION *vcal_session, ULONG event, USHORT status);
static void HandleHttpHeartbeats(NDS_VCAL_SESSION *vcal_session,ACS_START_HEARTBEAT_TYPE hwei_start_hb_type,
                                 HEARTBEAT_REASON hwei_hb_reason);
void InitRTSPConfigParamsWithDefault(RTSP_CONFG_PARAMS *rtsp_config_params);

/* ULive01712034 */
static void SetServerErrorCodeInDiag(ULONG server_error_code);
static BOOLEAN IsServerError(USHORT player_error_code);
static USHORT GetServerErrorCode(void *parameter, ULONG *server_error_code);



/*******************************************************************************
 *
 *  Function Name : VCALInit
 *  Description   : Initialises Vod Client Abstraction Layer.
 *
 *  Parameters    : Input : void
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALInit(void)
{
    STATUS status = NOT_OK;
    BYTE i = 0;

    status = RTSPInitialise();

    /* Create lock semaphores */
    for(; i < MAX_VOD_PLAYER_SESSIONS; i++)
    {
        nds_vcal_session[i].in_use = FALSE;
        nds_vcal_session[i].callback_tag = NULL;
    }

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALInit()", "Status = %d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetFreeVcalSession
 *  Description   : Acquires a free VCAL session data struct.
 *
 *  Parameters    : Input : void
 *                  Output : NDS_VCAL_SESSION *
 *  Changes       :
 *  Returns       : Pointer to NDS_VCAL_SESSION on success
 *                  NULL on Failure.
 *
 ******************************************************************************/
static NDS_VCAL_SESSION *GetFreeVcalSession(void)
{
    UBYTE i = 0;
    NDS_VCAL_SESSION *session = NULL;

    for(; i < MAX_VOD_PLAYER_SESSIONS; i++)
    {
        if(FALSE == nds_vcal_session[i].in_use)
        {
            /* CQ 892889 */
            nds_vcal_session[i].client_handle = INVALID_VCAL_CLIENT_HANDLE;
            nds_vcal_session[i].vod_server_rtsp_client_handle = RTSP_INVALID_SESSION_HANDLE;
            nds_vcal_session[i].client_type = INVALID_VCAL_CLIENT_TYPE;
            nds_vcal_session[i].client_state = INVALID_VCAL_CLIENT_STATE;
            nds_vcal_session[i].callback = NULL;
            nds_vcal_session[i].callback_tag = NULL;
            nds_vcal_session[i].in_use = TRUE;
            nds_vcal_session[i].session.session_params.http_cookie_tag = NULL;
            nds_vcal_session[i].session.session_params.heart_beat_url_tag = NULL;
            nds_vcal_session[i].session.session_params.service_heartbeat_interval = 0;
            nds_vcal_session[i].session.session_params.last_hwei_start_hb_type = ACS_START_HEARTBEAT_TYPE_INVALID;
            nds_vcal_session[i].session.session_params.last_hwei_hb_reason = ACS_HEARTBEAT_REASON_INVALID;
            nds_vcal_session[i].session.session_params.content_type = CONTENT_TYPE_ANY;
            nds_vcal_session[i].session.session_params.tstv_window_start_time = 0;
            nds_vcal_session[i].session.session_params.tstv_window_end_time = 0;
            nds_vcal_session[i].session.session_params.report_srm_ping_status = FALSE;
            nds_vcal_session[i].session.session_params.report_vodserver_ping_status = FALSE;
            session = &nds_vcal_session[i];
            break;
        }
    }

    return session;
}

/*******************************************************************************
 *
 *  Function Name : FreeVcalSession
 *  Description   : Free VCAL session data struct.
 *
 *  Parameters    : Input : NDS_VCAL_SESSION *vcal_session
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS FreeVcalSession(NDS_VCAL_SESSION *vcal_session)
{
    STATUS status = NOT_OK;

    if(vcal_session != NULL)
    {
        if(TRUE == vcal_session->in_use)
        {
            /* CQ 892889 */
            vcal_session->client_handle = INVALID_VCAL_CLIENT_HANDLE;

            if(NULL != vcal_session->session.session_params.heart_beat_url_tag)
            {
                /* Release memory allocated for HTTP heart-beat URL*/
                CMIMemoryRelease(&vcal_session->session.session_params.heart_beat_url_tag);
            }
            if(NULL != vcal_session->session.session_params.http_cookie_tag)
            {
                /* Release memory allocated for HTTP cookie */
                CMIMemoryRelease(&vcal_session->session.session_params.http_cookie_tag);
            }
            vcal_session->in_use = FALSE;
            status = OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : MapVcalClientHandle
 *  Description   : Map client handle to VCAL_SESSION.
 *
 *  Parameters    : Input : ULONG client_handle
 *                  Output : NDS_VCAL_SESSION *vcal_session
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static NDS_VCAL_SESSION *MapVcalClientHandle(ULONG client_handle)
{
    UBYTE i = 0;
    NDS_VCAL_SESSION *session = NULL;

    if(client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        for(; i < MAX_VOD_PLAYER_SESSIONS; i++)
        {
            if(TRUE == nds_vcal_session[i].in_use)
            {
                if(client_handle == nds_vcal_session[i].client_handle)
                {
                    session = &nds_vcal_session[i];
                    break;
                }
            }
        }
    }

    return session;
}

/*******************************************************************************
 *
 *  Function Name : MapVodServerRtspClientHandleToVcalSession
 *  Description   : Map vod server rtsp client handle to VCAL_SESSION.
 *                  For Tandberg based Cable VOD, there needs to be 2 RTSP sessions,
 *                  one with the VOD server and another with the SRM.
 *
 *  Parameters    : Input : ULONG vod_server_rtsp_handle
 *                  Output : NDS_VCAL_SESSION *vcal_session
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static NDS_VCAL_SESSION *MapVodServerRtspClientHandleToVcalSession(ULONG vod_server_rtsp_handle)
{
    UBYTE i = 0;
    NDS_VCAL_SESSION *session = NULL;

    for(; i < MAX_VOD_PLAYER_SESSIONS; i++)
    {
        if(TRUE == nds_vcal_session[i].in_use)
        {
            if(vod_server_rtsp_handle == nds_vcal_session[i].vod_server_rtsp_client_handle)
            {
                session = &nds_vcal_session[i];
                break;
            }
        }
    }

    return session;
}

/*******************************************************************************
 *
 *  Function Name : InitRTSPConfigParamsWithDefault
 *  Description   : Initialises the VOD client with default parameters which can
 *                  be overridden depending on client type/requirement
 *
 *  Parameters    : I/O : RTSP_CONFG_PARAMS *rtsp_config_params
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void InitRTSPConfigParamsWithDefault(RTSP_CONFG_PARAMS *rtsp_config_params)
{
    rtsp_config_params->urls->priority = 0;
    rtsp_config_params->url_count = 1;
    rtsp_config_params->is_synchronous = _FALSE; /* FIX ME !! */
    rtsp_config_params->alt_srvr_switching = _FALSE;
    rtsp_config_params->retries = 5; /* retries reduced to 5 CQ 185382*/
    rtsp_config_params->sock_type = TCP_TYPE;
    rtsp_config_params->life_time = NEVER_CLOSE;
    rtsp_config_params->ssl = SERVER_PRIORITY;
    rtsp_config_params->dplay.dplay_reqd = _FALSE;
    rtsp_config_params->response_timeout = 10;
    rtsp_config_params->asset_type = ASSET_ANY;
}

#ifdef CORE_CONFIG_HTTP_HEARTBEAT
/*******************************************************************************
 *
 *  Function Name : AcsInitializationVcalCallback
 *  Description   : Callback received on ACS initialization.
 *
 *
 *  Parameters    : event - Event for which the call back is received
 *                  payload - payload corresponding to the event.
 *                  payload_size - size of the payload.
 *  Changes       : None
 *  Returns       : OK - Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/
static STATUS AcsInitializationVcalCallback(ULONG event, void *payload, ULONG payload_size, void *tag)
{
    PL_ACS_INIT_STATUS *init_status = (PL_ACS_INIT_STATUS *)payload;
    NDS_VCAL_SESSION *vcal_session = (NDS_VCAL_SESSION *)tag;
    STATUS status = NOT_OK;
    ACS_RUN_HEARTBEAT_DAEMON_PARAMS params;

    /* Initialise params */
    memset((void *)&params, 0  ,sizeof(ACS_RUN_HEARTBEAT_DAEMON_PARAMS));

    payload_size = payload_size; /* To avoid compiler warnings */

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AcsInitializationVcalCallback()",
              "event = %d , status = %d",event,init_status->status));

    if((ACS_EV_INIT_STATUS == event) &&
       (NULL != init_status) &&
       (init_status->status == ACS_INIT_STATUS_OK_LINK_UP))
    {
        if((vcal_session != NULL) &&
           (TRUE == vcal_session->in_use) &&
           (FALSE == vcal_session->session.session_params.is_acs_initialized))
        {
            vcal_session->session.session_params.is_acs_initialized = TRUE;

            /* This means that the heartbeat would not have been sent
               because of initialization delay. Hence, send it now */
                /* Check whether we need to call the RunDaemon or the StopDaemon */

            if((vcal_session->session.session_params.last_hwei_hb_reason >= ACS_PLAYOUT_END_REASON_EOF) &&
               (vcal_session->session.session_params.last_hwei_hb_reason <= ACS_PLAYOUT_END_REASON_ABNORMAL_TERMINATION))
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "AcsInitializationVcalCallback()",
                          "Calling ACS_StophaertbeatDaemon with reason = %d",
                          vcal_session->session.session_params.last_hwei_hb_reason));

                status = ACS_StopHeartbeatDaemon(vcal_session->session.session_params.last_hwei_hb_reason);
            }
            /* CQ 892889 */
            else if(((vcal_session->session.session_params.last_hwei_start_hb_type == ACS_START_HEARTBEAT_TYPE_PLAYOUT_STARTED) ||
                    (vcal_session->session.session_params.last_hwei_start_hb_type == ACS_START_HEARTBEAT_TYPE_ERROR)) &&
                    (vcal_session->session.session_params.last_hwei_hb_reason != ACS_HEARTBEAT_REASON_INVALID))
            {
                VCAL_MSG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "AcsInitializationVcalCallback()",
                          "Calling ACS_RunhaertbeatDaemon with type = %d and reason = %d",
                           vcal_session->session.session_params.last_hwei_start_hb_type,
                           vcal_session->session.session_params.last_hwei_hb_reason));

                /* CQ 892889 */
                if(OK == CMIMemoryLock(vcal_session->session.session_params.http_cookie_tag, (void *)&params.session_id_cookie))
                {
                    if(OK == CMIMemoryLock(vcal_session->session.session_params.heart_beat_url_tag, (void *)&params.heartbeat_url))
                    {
                        params.heartbeat_interval_in_ms = vcal_session->session.session_params.service_heartbeat_interval;
                        params.hb_type = vcal_session->session.session_params.last_hwei_start_hb_type;
                        params.reason = vcal_session->session.session_params.last_hwei_hb_reason;
                        params.status_cb = AcsHeartbeatDaemonVcalCallback;
                        params.tag = vcal_session;

                        status = ACS_RunHeartbeatDaemon(&params);

                        CMIMemoryUnlock(vcal_session->session.session_params.heart_beat_url_tag);
                    }
                    else
                    {
                        VCAL_MSG((CORE_SEVERITY_WARNING,
                                  INS_FILE_LINE,
                                  "AcsInitializationVcalCallback()",
                                  "CMI Lock Failed for HTTP heartbeat URL tag"));
                    }

                    CMIMemoryUnlock(vcal_session->session.session_params.http_cookie_tag);
                }
                else
                {
                    VCAL_MSG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              "AcsInitializationVcalCallback()",
                              "CMI Lock Failed for HTTP cookie tag"));
                }
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AcsInitializationVcalCallback()",
                      "Vcal-Acs already initialized"));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : AcsHeartbeatDaemonVcalCallback
 *  Description   : Callback received to handle Heart-beat success or failure.
 *
 *
 *  Parameters    : event - Event for which the call back is received
 *                  payload - payload corresponding to the event.
 *                  payload_size - size of the payload.
 *  Changes       : None
 *  Returns       : OK - Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/

static STATUS AcsHeartbeatDaemonVcalCallback(ULONG event, void *payload, ULONG payload_size, void *tag)
{
    STATUS status = OK;
    PL_ACS_HEARTBEAT_STATUS *hb_status = (PL_ACS_HEARTBEAT_STATUS *)payload;

    payload_size = payload_size;
    tag = tag;

    /*  If Heart-beat failure or success has to be notified to APP
        It should be handled here as its not required now we do nothing */

    if((ACS_EV_HEARTBEAT_STATUS == event) && (NULL != hb_status))
    {
        switch(hb_status->code)
        {
            case ACS_HEARTBEAT_STATUS_STARTED:

                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "AcsHeartbeatDaemonVcalCallback()",
                          "Heart-beat daemon successfully started "));
                break;

            case ACS_HEARTBEAT_STATUS_IN_PROGRESS:

                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "AcsHeartbeatDaemonVcalCallback()",
                          "Heart-beat in progress "));
                break;

            case ACS_HEARTBEAT_STATUS_ERROR:

                VCAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                          "AcsHeartbeatDaemonVcalCallback()",
                          "error in starting heart-beats  "));
                break;

            case ACS_HEARTBEAT_STATUS_ENDED:

                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "AcsHeartbeatDaemonVcalCallback()",
                          "Heart-beat daemon successfully ended "));
                break;

            default :

                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "AcsHeartbeatDaemonVcalCallback()",
                          "Invalid status code"));
        }
    }

    return status;

}
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForTDGIPClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                  For Tandberg IP vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void SetRtspConfigParamsForTDGIPClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                              VCAL_CLIENT_CONFIG *client_config)
{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    rtsp_config_params->vsc_params.vendor_type = GET_TANDBERG_CISCO;
    rtsp_config_params->stm = MP2T_DVBC_UDP;

    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.tdg_config_params.srm_url;

    strncpy((char *)rtsp_config_params->user_agent,
            (char *)client_config->config.tdg_config_params.user_agent,
            MAX_RTSP_USER_AGENT_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.gv_params.mac_addr,
            (char *)client_config->config.tdg_config_params.stb_mac_addr,
            MAX_RTSP_MAC_ADDR_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.gv_params.service_name,
            (char *)client_config->config.tdg_config_params.service_name,
            SERVICE_NAME_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.gv_params.offering_type,
            (char *)client_config->config.tdg_config_params.offering_id,
            OFFERING_TYPE_LENGTH);

    strncpy((char *)rtsp_config_params->client_details.client_ip ,
           (char *)client_config->config.tdg_config_params.dest_ip_address,
           MAX_IP_ADDRESS_STRING_LENGTH);

    rtsp_config_params->client_details.client_port = client_config->config.tdg_config_params.dest_port_number;

    if(client_config->config.tdg_config_params.sgw_url[0] != 0)
    {
        VCAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "SetRtspConfigParamsForTDGIPClient",
                  "SGW URL is NOT NULL \n"));

        rtsp_config_params->sgw_params.is_auth_reqd = _TRUE;

        strncpy((char *)rtsp_config_params->sgw_params.sgw_url,
               (char *)client_config->config.tdg_config_params.sgw_url,
                MAX_RTSP_URL_LENGTH);
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_WARNING,
                  INS_FILE_LINE,
                  "SetRtspConfigParamsForTDGIPClient",
                  "SGW URL is NULL \n"));

        rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;
    }

    if(client_config->config.tdg_config_params.content_type==CONTENT_TYPE_TRAILER)
    {
        rtsp_config_params->asset_type=ASSET_TRAILER;
    }
    else
    {
        rtsp_config_params->asset_type=ASSET_FEATURE;
    }

    return;

}
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForTDGCableClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                  For Tandberg Cable vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetRtspConfigParamsForTDGCableClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                 VCAL_CLIENT_CONFIG *client_config)
{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    rtsp_config_params->vsc_params.vendor_type = GET_TANDBERG_CISCO;
    rtsp_config_params->stm = MP2T_DVBC_QAM;

    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.tdg_config_params.srm_url;

    strncpy((char *)rtsp_config_params->user_agent,
            (char *)client_config->config.tdg_config_params.user_agent,
            MAX_RTSP_USER_AGENT_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.gv_params.mac_addr,
            (char *)client_config->config.tdg_config_params.stb_mac_addr,
            MAX_RTSP_MAC_ADDR_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.gv_params.service_name,
            (char *)client_config->config.tdg_config_params.service_name,
            SERVICE_NAME_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.gv_params.offering_type,
             (char *)client_config->config.tdg_config_params.offering_id,
             OFFERING_TYPE_LENGTH);

    rtsp_config_params->vsc_params.cfg_params.gv_params.node_id = client_config->config.tdg_config_params.group_id; /*not required for GET zapper IP VOD*/

    if(client_config->config.tdg_config_params.sgw_url[0] != 0)
    {
        VCAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "SetRtspConfigParamsForTDGCableClient",
                  "SGW URL is not NULL"));

        rtsp_config_params->sgw_params.is_auth_reqd = _TRUE;

        strncpy((char *)rtsp_config_params->sgw_params.sgw_url,
                (char *)client_config->config.tdg_config_params.sgw_url,
                 MAX_RTSP_URL_LENGTH);
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_WARNING,
                  INS_FILE_LINE,
                  "SetRtspConfigParamsForTDGCableClient",
                  "SGW URL is NULL"));

        rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;
    }

    if(client_config->config.tdg_config_params.content_type==CONTENT_TYPE_TRAILER)
    {
        rtsp_config_params->asset_type = ASSET_TRAILER;
    }
    else
    {
        rtsp_config_params->asset_type = ASSET_FEATURE;
    }

    return;
}
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForBitBandIPClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                  For BIT band IP  vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetRtspConfigParamsForBitBandIPClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                  VCAL_CLIENT_CONFIG *client_config)
{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    rtsp_config_params->vsc_params.vendor_type = DBS_BIT_BAND;
    rtsp_config_params->stm = RTP_AVP_UDP;

    /* ASX playlist if supplied, needs to be parsed here
       and sent to the RTSP client as multiple URLs.

       If RTSP client provides parsing of ASX file, then
       we need to supply the complete file to the client
     */
    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.bb_config_params.url;

    strcpy((char *)rtsp_config_params->user_agent, "NDS RTSP");


    rtsp_config_params->url_count = 0;
    rtsp_config_params->client_details.client_port = client_config->config.bb_config_params.dest_port_number;
    rtsp_config_params->asx_file = client_config->config.bb_config_params.playlist_file.playlist_buffer;
    rtsp_config_params->asx_file_size = client_config->config.bb_config_params.playlist_file.playlist_buff_size;
    rtsp_config_params->alt_srvr_switching = _TRUE;
    rtsp_config_params->retries = 30;
    rtsp_config_params->use_ssrc = _TRUE;
    rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;
    strcpy(rtsp_config_params->client_details.client_ip,client_config->config.bb_config_params.dest_ip_address);

    /* NAT Support */
    rtsp_config_params->ssrc = client_config->config.bb_config_params.ssrc;
    rtsp_config_params->nat_traversal.is_nat_required = _TRUE;
    rtsp_config_params->nat_traversal.nat_algorith = SYMMETRIC_RTP;
    rtsp_config_params->nat_traversal.firewall_packet_frequency_min = RTSP_NAT_FIREWALL_PACKET_FREQ_MIN;
    rtsp_config_params->nat_traversal.firewall_packet_frequency_max = RTSP_NAT_FIREWALL_PACKET_FREQ_MAX;
    rtsp_config_params->nat_traversal.firewall_packet_retries = RTSP_NAT_FIREWALL_PACKET_RETRIES;

    return;
}
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForCiscoCableClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                  For Cisco Cable  vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetRtspConfigParamsForCiscoCableClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                   VCAL_CLIENT_CONFIG *client_config)
{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    rtsp_config_params->vsc_params.vendor_type = ASTER_TRAXIS_CISCO;
    rtsp_config_params->stm = MP2T_DVBC_QAM;

    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.aster_config_params.srm_url;

    strncpy((char *)rtsp_config_params->user_agent,
            (char *)client_config->config.aster_config_params.user_agent,
            MAX_RTSP_USER_AGENT_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.av_params.stb_id,
            (char *)client_config->config.aster_config_params.stb_mac_addr,
            MAX_RTSP_STB_ID_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.av_params.asset_id,
            (char *)client_config->config.aster_config_params.offering_id,
            ASSETID_LENGTH);

    rtsp_config_params->vsc_params.cfg_params.av_params.vod_serving_area_id
            = client_config->config.aster_config_params.group_id;

    rtsp_config_params->pos_up_params.pos_upd_meth = USE_TIMER;
    rtsp_config_params->pos_up_params.pos_parameters.timer_resolution = POSITION_UPDATE_TIMER_INTERVAL_IN_MS;


    if(client_config->config.aster_config_params.sgw_url[0] != 0)
    {
        VCAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "SetRtspConfigParamsForCiscoCableClient",
                  "SGW URL is not NULL \n"));

        rtsp_config_params->sgw_params.is_auth_reqd = _TRUE;

        strncpy((char *)rtsp_config_params->sgw_params.sgw_url,
                (char *)client_config->config.aster_config_params.sgw_url,
                 MAX_RTSP_URL_LENGTH);
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "SetRtspConfigParamsForCiscoCableClient",
                  "SGW URL is NULL \n"));

        rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;
    }

    return;
}
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForEventisCableClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                  For Harmonic Eventis(KBW)  vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetRtspConfigParamsForEventisCableClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                   VCAL_CLIENT_CONFIG *client_config)

{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    USHORT session_seq_id = 0;

    rtsp_config_params->vsc_params.vendor_type = KBW_HARMONIC_EVENTIS;
    rtsp_config_params->stm = MP2T_DVBC_QAM;

    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.eventis_config_params.srm_url;

    strncpy((char *)rtsp_config_params->user_agent,
        (char *)client_config->config.eventis_config_params.user_agent,
        MAX_RTSP_USER_AGENT_LENGTH);

    /* CQ899404 */
    /* This string is used in session creation and termination with SRM*/
    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.ngodv_params.require_str_s1,
        REQUIRE_STR_S1,
        MAX_RTSP_REQUIRE_STR_LENGTH);

    /* This is not being used in SRM session, hence resetting it to 0 */
    memset((char *)rtsp_config_params->vsc_params.cfg_params.ngodv_params.require_str_c1,
            0,
            MAX_RTSP_REQUIRE_STR_LENGTH);

    strncpy((char *)rtsp_config_params->stream_ctrl_proto,
        (char *)client_config->config.eventis_config_params.StreamControlProto,
        MAX_RTSP_STRM_CTRL_PROTO_LENGTH);

    rtsp_config_params->vsc_params.cfg_params.ngodv_params.client_id =
               client_config->config.eventis_config_params.client_id;

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.ngodv_params.purchase_token,
        (char *)client_config->config.eventis_config_params.purchase_token,
         ASSETID_LENGTH);

    rtsp_config_params->vsc_params.cfg_params.ngodv_params.vod_serving_area_id =
       client_config->config.eventis_config_params.group_id;

    /*stb serial no */
    rtsp_config_params->vsc_params.cfg_params.ngodv_params.stb_serial_no
       = client_config->config.eventis_config_params.stb_serial_no;

    rtsp_config_params->vsc_params.cfg_params.ngodv_params.session_timeout
       = PING_TIMEOUT; /* in seconds */

    /* should below seq no be part of vendor specific params ?? */
    GetRTSPSessionSeqId(&session_seq_id);

    rtsp_config_params->vsc_params.cfg_params.ngodv_params.seq_no = session_seq_id;

    rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;

    return;
}
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForHuaweiClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                          for Huawei Cable/IP  vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetRtspConfigParamsForHuaweiClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                    VCAL_CLIENT_CONFIG *client_config)
{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    rtsp_config_params->vsc_params.vendor_type = WENZOUH_HUAWEI;
    rtsp_config_params->stm = RAW_RAW_UDP;
    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.huawei_config_params.vod_server_url;

    strncpy((char *)rtsp_config_params->user_agent,
            (char *)client_config->config.huawei_config_params.user_agent,
             MAX_RTSP_USER_AGENT_LENGTH);

    rtsp_config_params->pos_up_params.pos_upd_meth = USE_TIMER;
    rtsp_config_params->pos_up_params.pos_parameters.timer_resolution = POSITION_UPDATE_TIMER_INTERVAL_IN_MS;
    rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;

    memset(rtsp_config_params->vsc_params.cfg_params.huawei_params.ip_addr,
           0,
           MAX_RTSP_QAM_IP_ADDR_LEN);

    memset(rtsp_config_params->vsc_params.cfg_params.huawei_params.ip_port_range,
           0,
           MAX_RTSP_QAM_IP_PORT_RANGE_LEN);

    strcpy(rtsp_config_params->vsc_params.cfg_params.huawei_params.ip_addr,
                 (char *)client_config->config.huawei_config_params.ip_addr);

    strcpy(rtsp_config_params->vsc_params.cfg_params.huawei_params.ip_port_range,
                 (char *)client_config->config.huawei_config_params.ip_port_range);
    
    rtsp_config_params->vsc_params.cfg_params.huawei_params.session_timeout = 65;

    if(client_config->config.huawei_config_params.content_type == CONTENT_TYPE_TSTV)
    {
        rtsp_config_params->asset_type = ASSET_TSTV;
    }

    return;
}

/* CQ899404 */
/*******************************************************************************
 *
 *  Function Name : SetRtspConfigParamsForSeachangeClient
 *  Description   : Helper function which Copies Rtsp Config params from the client_config
 *                  For Seachange Cable  vod client
 *  Parameters    : Input : *rtsp_config_params - RTSP config params
 *                          VCAL_CLIENT_CONFIG *client_config - VCAL client config params
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetRtspConfigParamsForSeachangeClient(RTSP_CONFG_PARAMS *rtsp_config_params,
                                                    VCAL_CLIENT_CONFIG *client_config)
{

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    rtsp_config_params->vsc_params.vendor_type = SCTV_SEACHANGE;
    
    rtsp_config_params->urls->rtsp_url = (char *)client_config->config.seachange_config_params.vod_server_url;

    strncpy((char *)rtsp_config_params->user_agent,
            (char *)client_config->config.seachange_config_params.user_agent,
             MAX_RTSP_USER_AGENT_LENGTH);

    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.ngodv_params.mac_addr,
            (char *)client_config->config.seachange_config_params.stb_mac_addr,
            MAX_RTSP_MAC_ADDR_LENGTH);

     /* This string is used in session creation and termination with VOD server */
     strncpy((char *)rtsp_config_params->vsc_params.cfg_params.ngodv_params.require_str_s1,
             REQUIRE_STR_S1,
             MAX_RTSP_REQUIRE_STR_LENGTH);
             
    /* This string is used in PLAY,PAUSE request to the VOD server*/
    strncpy((char *)rtsp_config_params->vsc_params.cfg_params.ngodv_params.require_str_c1,
            REQUIRE_STR_C1,
            MAX_RTSP_REQUIRE_STR_LENGTH);
    
    rtsp_config_params->pos_up_params.pos_upd_meth = USE_TIMER;
    
    rtsp_config_params->pos_up_params.pos_parameters.timer_resolution = 
             POSITION_UPDATE_TIMER_INTERVAL_IN_MS;
             
    rtsp_config_params->sgw_params.is_auth_reqd = _FALSE;

        /* service group id */
    rtsp_config_params->vsc_params.cfg_params.ngodv_params.vod_serving_area_id =
           client_config->config.seachange_config_params.group_id;
    
        /* stb serial no */
    rtsp_config_params->vsc_params.cfg_params.ngodv_params.stb_serial_no =
           client_config->config.seachange_config_params.stb_serial_no;
           
       /* content duration */    
    rtsp_config_params->vsc_params.cfg_params.ngodv_params.presentationDuration=
           client_config->config.seachange_config_params.content_duration;

    if( CABLE_TYPE == client_config->config.seachange_config_params.transport_type )
    {
        /* Transport method */
        rtsp_config_params->stm = MP2T_DVBC_QAM;
    }
    else if( IP_TYPE == client_config->config.seachange_config_params.transport_type )
    {
        /* Transport method */
        rtsp_config_params->stm = MP2T_AVP_UDP;
        
        /* STB IP address */
        strncpy(rtsp_config_params->client_details.client_ip ,
                (char *)client_config->config.seachange_config_params.dest_ip_address,
                MAX_IP_ADDRESS_STRING_LENGTH);

        /* Gateway MAC address */
        strncpy(rtsp_config_params->vsc_params.cfg_params.ngodv_params.gateway_mac_address,
                (char *)client_config->config.seachange_config_params.gateway_mac_address,
                MAX_RTSP_MAC_ADDR_LENGTH);
        
        /* STB port */
        rtsp_config_params->client_details.client_port = client_config->config.seachange_config_params.dest_port_number;
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : CopyVCALSessionParamsForHuawei
 *  Description   : Helper function which Copies VCAL Config params from the client_config
 *                  For Huawei Cable  vod client
 *  Parameters    : Input : NDS_VCAL_SESSION *vcal_session - VCAL session object to where the
 *                          necessary parameters are copied.
 *                          VCAL_CLIENT_CONFIG *client_config - client config params from where
 *                          the config data is copied.
 *
 *  Changes       : vcal_session
 *  Returns       : OK - successfull
 *                  NOT_OK - Failure
 * CQ 892889
 ******************************************************************************/
static STATUS CopyVCALSessionParamsForHuawei(NDS_VCAL_SESSION *vcal_session,
                                            VCAL_CLIENT_CONFIG *client_config)
{
    UBYTE *param_ptr = NULL;
    STATUS status = NOT_OK;
    ULONG param_length = 0;
    BOOLEAN flag = FALSE;
    MEMORY_TAG temp_tag = NULL;

    do
    {

        /* Copy the heart - beat URL into VCAL session here */
        param_length = strlen((char *)client_config->config.huawei_config_params.service_heart_beat_url);
        /* ULive01123940 */
        if(OK == CMIMemoryRequest(&temp_tag, NO_DISCARD, param_length + 1))
        {
            if(OK == CMIMemoryLock(temp_tag, (void *)&param_ptr))
            {
                memset((void *)param_ptr, 0 , param_length + 1);

                memcpy((void *)param_ptr,
                       (void *)client_config->config.huawei_config_params.service_heart_beat_url,
                       param_length);

                CMIMemoryUnlock(temp_tag);
                vcal_session->session.session_params.heart_beat_url_tag = temp_tag;
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "CopyVCALSessionParamsForHuawei",
                          "Failed to lock memory for heart beat url tag"));

                CMIMemoryRelease(&temp_tag);
                break;
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "CopyVCALSessionParamsForHuawei",
                      "Failed to allocate memory for heart beat url tag"));
            break;
        }

        /* Copy HTTP cookie into VCAL session here */
        param_length = 0;
        temp_tag = NULL;
        param_length = strlen((char *)client_config->config.huawei_config_params.http_cookie);
        /* ULive01123940 */
        if(OK == CMIMemoryRequest(&temp_tag, NO_DISCARD, param_length + 1))
        {
            if(OK == CMIMemoryLock(temp_tag, (void *)&param_ptr))
            {
                memset((void *)param_ptr, 0 , param_length + 1);

                memcpy((void *)param_ptr,
                       (void *)client_config->config.huawei_config_params.http_cookie,
                       param_length);

                CMIMemoryUnlock(temp_tag);
                vcal_session->session.session_params.http_cookie_tag = temp_tag;
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "CopyVCALSessionParamsForHuawei",
                          "Failed to lock memory for heart cookie tag"));

                CMIMemoryRelease(&temp_tag);
                break;
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "CopyVCALSessionParamsForHuawei",
                      "Failed to allocate memory for http cookie tag"));
            break;
        }


        vcal_session->session.session_params.service_heartbeat_interval
             = client_config->config.huawei_config_params.service_heartbeat_interval;

        if(client_config->config.huawei_config_params.content_type == CONTENT_TYPE_TSTV)
        {
            vcal_session->session.session_params.content_type = CONTENT_TYPE_TSTV;
        }

        status = OK;

    }while(flag);

    return status;
}
/*******************************************************************************
 *
 *  Function Name : VCALCreateClient
 *  Description   : Creates/Initialises the VOD client.
 *                  Send VCAL_EV_CLIENT_CREATION_STATUS once creation is complete.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          VCAL_CLIENT_CONFIG *client_config
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALCreateClient(ULONG *client_handle, VCAL_CLIENT_CONFIG *client_config, void *tag)
{
    STATUS status = NOT_OK;
    RTSP_CONFG_PARAMS rtsp_config_params = {0};
    Content_URL url;
    NDS_VCAL_SESSION *vcal_session = NULL;
    RTSP_RESPONSE_CB rtsp_resp_cb = NULL;
    static OS_EVENT *sync_sem = NULL;

    if((NULL != client_handle) && (NULL != client_config))
    {
        vcal_session = GetFreeVcalSession();

        if(vcal_session != NULL)
        {
            vcal_session->callback = client_config->vcal_event_cb;
            vcal_session->callback_tag = tag;

            if(BITBAND_IP_VOD_CLIENT != client_config->client_type)
            {
                if(NULL == sync_sem)
                {
                    sync_sem = OSSemCreate(0);
                }
                vcal_session->session.session_params.sync_semaphore = sync_sem;
                vcal_session->session.session_params.srm_rtsp_client_handle = 0;
            }

            rtsp_config_params.urls = &url;

            InitRTSPConfigParamsWithDefault(&rtsp_config_params);

            /* ULive01712034: reset RTSP error code in diag to INVALID at session creation. This will be updated when there
                       * is an RTSP error code received from server.
                       */
            SetServerErrorCodeInDiag(RTSP_ERR_CODE_INVALID); 

            vcal_session->client_type = client_config->client_type;

            /* CQ 793222 */
            switch(client_config->client_type)
            {
                case TANDBERG_IP_VOD_CLIENT:
                {
                    rtsp_resp_cb = (RTSP_RESPONSE_CB)SrmRTSPCallback;

                    SetRtspConfigParamsForTDGIPClient(&rtsp_config_params,
                                                       client_config);
                    status = OK;
                }
                break;

                case TANDBERG_CABLE_VOD_CLIENT:
                {
                    rtsp_resp_cb = (RTSP_RESPONSE_CB)SrmRTSPCallback;

                    SetRtspConfigParamsForTDGCableClient(&rtsp_config_params,
                                                         client_config);
                    status = OK;
                }
                break;

                case BITBAND_IP_VOD_CLIENT:
                {
                    rtsp_resp_cb = (RTSP_RESPONSE_CB)VodServerRTSPCallback;

                    memset(vcal_session->vod_content_url, 0, MAX_RTSP_URL_LENGTH);

                    strcpy(vcal_session->vod_content_url, client_config->config.bb_config_params.url);

                    SetRtspConfigParamsForBitBandIPClient(&rtsp_config_params,
                                                          client_config);
                    status = OK;
                 }
                 break;

                 case CISCO_CABLE_VOD_CLIENT:
                 {
                     rtsp_resp_cb = (RTSP_RESPONSE_CB)VodServerRTSPCallback;

                     SetRtspConfigParamsForCiscoCableClient(&rtsp_config_params,
                                                            client_config);
                     status = OK;
                 }
                 break;

                 case EVENTIS_CABLE_VOD_CLIENT:
                 {
                     rtsp_resp_cb = (RTSP_RESPONSE_CB)SrmRTSPCallback;

                     SetRtspConfigParamsForEventisCableClient(&rtsp_config_params,
                                                              client_config);
                     status = OK;
                 }
                 break;

/* CQ1105460 */
                 case HUAWEI_VOD_CLIENT:
                 {
                     rtsp_resp_cb = (RTSP_RESPONSE_CB)VodServerRTSPCallback;

                     /* CQ 892889 */
                     status = CopyVCALSessionParamsForHuawei(vcal_session, client_config);

                     if(OK == status)
                     {
                         SetRtspConfigParamsForHuaweiClient(&rtsp_config_params,
                                                             client_config);

                         vcal_session->session.session_params.is_acs_initialized = FALSE;
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
                         /* For Wenzhou We need to send HTTP heart beats which is done through ACS module
                            We initialize the ACS here and once ACS is initialized we can start sending heart-beats
                            If it returns OK that means its already initialized else it returns STATUS_ASYNCHRONOUS */

                         if(OK == ACS_Initialize(NULL, AcsInitializationVcalCallback, (void *)vcal_session))
                         {
                             vcal_session->session.session_params.is_acs_initialized = TRUE;
                         }
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
                     }
                     else
                     {
                         VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                   "VCALCreateClient", "Failed !!! to copy session params "));
                     }
                 }
                 break;

                 /* CQ899404 */
                 case SEACHANGE_VOD_CLIENT:
                 {
                     rtsp_resp_cb = (RTSP_RESPONSE_CB)VodServerRTSPCallback;

                     SetRtspConfigParamsForSeachangeClient(&rtsp_config_params,
                                                                client_config);
                     status = OK;                                                                
                 }
                 break;

                 default :
                    break;
            }
            if(OK == status)
            {
                status = RTSPCreateHandle((uint32_t *)client_handle);

                if(OK == status)
                {
                    switch(client_config->client_type)
                    {
                        case TANDBERG_CABLE_VOD_CLIENT:
                        case TANDBERG_IP_VOD_CLIENT:
                        case EVENTIS_CABLE_VOD_CLIENT:
                        /* SRM session handle is used as the VCAL handle */
                        vcal_session->session.session_params.srm_rtsp_client_handle = *client_handle;
                            break;

                        case BITBAND_IP_VOD_CLIENT:
                        case CISCO_CABLE_VOD_CLIENT:
/* CQ1105460 */
                        case HUAWEI_VOD_CLIENT:
                        /* CQ899404 */
                        case SEACHANGE_VOD_CLIENT:
                        vcal_session->vod_server_rtsp_client_handle = *client_handle;
                            break;
                        default:
                            break;
                    }

                    vcal_session->client_handle = *client_handle;

                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "VCALCreateClient",
                              "SUCCESS!!  .. VCALClientHandle = %d", vcal_session->client_handle));

                    status = RTSPCreateSession(vcal_session->client_handle,
                                               &rtsp_config_params,
                                               (RTSP_RESPONSE_CB) rtsp_resp_cb);

                    if( OK == status )
                    {
                        status = VCAL_STATUS_IN_PROGRESS;

                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "VCALCreateClient", "RTSPCreateSession SUCCESS!!"));
                    }
                    else
                    {
                        VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "VCALCreateClient",
                                  "RTSP session creation: ERROR!!  .. Status = %d", status));
                    }
                }
                else
                {
                    VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "VCALCreateClient",
                            "RTSP session handle ERROR!!  .. Status = %d", status));
                }
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "VCALCreateClient", "ERROR!! Unable to acquire VCAL SESSION .."));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "VCALCreateClient", "ERROR!! NULL parameters .."));
    }

    return status;
}

 /*******************************************************************************
 *
 *  Function Name : GetRTSPSessionSeqId
 *  Description   :This function returns unique request identifier
 *  Parameters    :Output - request_id
 *  Changes       :increments the request_identifier
 *  Returns       :Returns unique request identifier
 *
 ******************************************************************************/
static void GetRTSPSessionSeqId(USHORT *session_seq_id)
{
    static USHORT req_identifier = 1;

    /* Request message identifier used to
    track and match request/responses,
    value should be 0 - 32767 */
    if(req_identifier > MAX_REQ_ID_VALUE)
    {
        req_identifier = 1;
    }
    *session_seq_id = req_identifier++;
}

/*******************************************************************************
 *
 *  Function Name : VCALSetParameter
 *  Description   : Sets the specified VOD client parameter/configuration.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          VCAL_PARAMETER_TYPE param_type
 *                          void *param
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALSetParameter(ULONG client_handle,
                        VCAL_PARAMETER_TYPE param_type,
                        void *param)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
               || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                 || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
                   || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
        {
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                {
                    VCAL_PARAM_CONTENT_URL *payload = (VCAL_PARAM_CONTENT_URL *)param;

                    memset(vcal_session->vod_content_url, 0, MAX_RTSP_URL_LENGTH);
                    memcpy(vcal_session->vod_content_url, payload->content_url, payload->content_url_length);
                    status = OK;
                }
                    break;
                default:
                    break;
            }
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                {
                    VCAL_PARAM_CONTENT_URL *payload = (VCAL_PARAM_CONTENT_URL *)param;

                    memset(vcal_session->vod_content_url, 0, MAX_RTSP_URL_LENGTH);
                    memcpy(vcal_session->vod_content_url, payload->content_url, payload->content_url_length);
                    status = OK;
                }
                    break;
                case VCAL_PARAM_TYPE_VOD_SSRC:
                {
                    vcal_session->session.bb_session_params.ssrc = *(ULONG *)param;
                    status = OK;
                }
                    break;
                default:
                    break;
            }
        }
        else if(EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
        {
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                {
                    VCAL_PARAM_CONTENT_URL *payload = (VCAL_PARAM_CONTENT_URL *)param;

                    memset(vcal_session->vod_content_url, 0, MAX_RTSP_URL_LENGTH);

                    memcpy(vcal_session->vod_content_url, payload->content_url, payload->content_url_length);

                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALSetParameter", "vod_content_url %s",vcal_session->vod_content_url));

                    status = OK;
                }
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALSetParameter", "ERROR!! Invalid VCAL client handle"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetParameter
 *  Description   : Gets the specified VOD client parameter/configuration.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          VCAL_PARAMETER_TYPE param_type
 *                          void *param
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALGetParameter(ULONG client_handle,
                        VCAL_PARAMETER_TYPE param_type,
                        void *param)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    VENDOR_SPECIFIC_DATA srm_session_output;
    VCAL_PARAM_CONTENT_URL *vcal_content_url = NULL;
    UBYTE length_to_copy;
    UBYTE err = NOT_OK;

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," param-type= %d\n",param_type));

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type) ||
            (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type))
        {
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE:
                    if(TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                    {
                        (*((VCAL_CLIENT_TYPE *)param)) = TANDBERG_CABLE_VOD_CLIENT;
                    }
                    else
                    {
                        (*((VCAL_CLIENT_TYPE *)param)) = TANDBERG_IP_VOD_CLIENT;
                    }
                    status = OK;
                    break;
                case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                {
                    vcal_content_url = (VCAL_PARAM_CONTENT_URL *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    memset(vcal_content_url->content_url, 0, vcal_content_url->content_url_length);

                    length_to_copy = (UBYTE)strlen(srm_session_output.gv_info.vod_server_url);

                    if(length_to_copy > vcal_content_url->content_url_length)
                    {
                        length_to_copy = vcal_content_url->content_url_length;
                    }

                    memcpy((void *)(vcal_content_url->content_url),
                           (void *)srm_session_output.gv_info.vod_server_url,
                           length_to_copy);

                    vcal_content_url->content_url_length = length_to_copy;

                }
                    break;
                case VCAL_PARAM_TYPE_VOD_PLAYLIST:
                    break;
                case VCAL_PARAM_TYPE_CONTENT_DURATION:
                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       CONTENT_DURATION,
                                                       param);
                    break;
                case VCAL_PARAM_TYPE_CABLE_VOD_CONTROL_SESSION_ID:
                {
                    VCAL_PARAM_CABLE_VOD_CONTROL_SESSION_ID *session_id = (VCAL_PARAM_CABLE_VOD_CONTROL_SESSION_ID *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        USHORT length;

                        memset(session_id->control_session_id, 0, session_id->control_session_id_length);

                        length =(USHORT) strlen(srm_session_output.gv_info.control_session);

                        if(length > session_id->control_session_id_length)
                        {
                            length = session_id->control_session_id_length;
                        }

                        memcpy(session_id->control_session_id,
                               srm_session_output.gv_info.control_session,
                               length);

                        session_id->control_session_id_length = length;
                    }
                }
                    break;
                case VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS:
                {
                    VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *tuning_details = (VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        tuning_details->modulation = srm_session_output.gv_info.modulation;
                        tuning_details->symbol_rate = srm_session_output.gv_info.symbol_rate;
                        tuning_details->tuning_freq = srm_session_output.gv_info.tuning_freq;
                        tuning_details->fec_outer = srm_session_output.gv_info.fec_inner;
                        tuning_details->fec_inner = srm_session_output.gv_info.fec_outer;
                        tuning_details->ts_id = srm_session_output.gv_info.ts_id;
                        tuning_details->service_id = srm_session_output.gv_info.svc_id;

                        ReportDiagnosticParameter(VOD_LAST_MODULATION_TYPE, &(tuning_details->modulation));
                        ReportDiagnosticParameter(VOD_LAST_FREQUENCY, &(tuning_details->tuning_freq));
                        ReportDiagnosticParameter(VOD_LAST_SYMBOL_RATE, &(tuning_details->symbol_rate));
                        ReportDiagnosticParameter(VOD_LAST_TS_ID, &(tuning_details->ts_id));
                        ReportDiagnosticParameter(VOD_LAST_SERVICE_ID, &(tuning_details->service_id));

                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS"));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - Mod = %d", tuning_details->modulation));
                    }
                }
                    break;

                case VCAL_PARAM_TYPE_VOD_EVENT_REFERENCE:
                {
                    VCAL_PARAM_VOD_EVENT_REFERENCE *event_ref = (VCAL_PARAM_VOD_EVENT_REFERENCE *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        event_ref->transport_stream_id = srm_session_output.gv_info.ts_id;
                        event_ref->service_id = srm_session_output.gv_info.svc_id;
                    }
                }
                    break;
                default:
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "ERROR!! Param Type not supported"));
                    break;

            }
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE:
                    (*((VCAL_CLIENT_TYPE *)param)) = BITBAND_IP_VOD_CLIENT;
                    status = OK;
                    break;
                case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                {
                    vcal_content_url = (VCAL_PARAM_CONTENT_URL *)param;

                    memset(vcal_content_url->content_url, 0, vcal_content_url->content_url_length);

                    length_to_copy = (UBYTE)strlen((char *)vcal_session->vod_content_url);

                    if(length_to_copy > vcal_content_url->content_url_length)
                    {
                        length_to_copy = vcal_content_url->content_url_length;
                    }

                    memcpy((void *)(vcal_content_url->content_url),
                           (void *)vcal_session->vod_content_url,
                           length_to_copy);

                    vcal_content_url->content_url_length = length_to_copy;
                    status = OK;
                }
                    break;
                case VCAL_PARAM_TYPE_VOD_PLAYLIST: /* Need to check whether required or not*/
                    break;
                case VCAL_PARAM_TYPE_CONTENT_DURATION:
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                                       CONTENT_DURATION,
                                                       param);
                    break;
                case VCAL_PARAM_TYPE_VOD_SSRC:
                {
                    (*(ULONG *)param) = vcal_session->session.bb_session_params.ssrc;
                    status = OK;
                }
                    break;
                default:
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "ERROR!! Param Type not supported"));
                    break;
            }
        }
        else if(CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()","Client Type CISCO_CABLE_VOD_CLIENT_TRAXIS_CABLE_VOD_CLIENT"));
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE:
                    (*((VCAL_CLIENT_TYPE *)param)) = CISCO_CABLE_VOD_CLIENT;
                    status = OK;
                    break;
                case VCAL_PARAM_TYPE_VCAL_MODULATION:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);

                    if(status == OK && VALID_MODULATION_INDEX(srm_session_output.av_info.modulation))
                    {
                        *((uint8_t*)param) = srm_session_output.av_info.modulation;
                    }
                    else
                    {
                        status = NOT_OK;
                    }
                }
                break;
                case VCAL_PARAM_TYPE_VCAL_TUNING_FREQUENCY:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);
                    *((uint32_t*)param) = srm_session_output.av_info.tuning_freq;

                }
                break;
                case VCAL_PARAM_TYPE_VCAL_SYMBOL_RATE:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);
                   *((uint32_t*)param) = srm_session_output.av_info.symbol_rate;

                }
                break;
                case VCAL_PARAM_TYPE_VCAL_TS_ID:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);
                   if(status == OK)
                   {
                        *((uint32_t*)param) = srm_session_output.av_info.ts_id;
                   }

                }
                break;
                case VCAL_PARAM_TYPE_VCAL_SVC_ID:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);

                }
                break;
                case VCAL_PARAM_TYPE_VCAL_FEC_OUTER:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);
                   *((uint8_t*)param) = srm_session_output.av_info.fec_outer;

                }
                break;
                case VCAL_PARAM_TYPE_VCAL_FEC_INNER:
                {
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);
                   *((uint8_t*)param) = srm_session_output.av_info.fec_inner;

                }
                break;
                case VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS:
                {
                    VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *tuning_details = (VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *)param;

                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                       VENDOR_SPECIFIC_PARAMETERS,
                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        tuning_details->modulation = srm_session_output.av_info.modulation;
                        tuning_details->symbol_rate = srm_session_output.av_info.symbol_rate;
                        tuning_details->tuning_freq = srm_session_output.av_info.tuning_freq;
                        tuning_details->ts_id = srm_session_output.av_info.ts_id;
                        tuning_details->service_id = srm_session_output.av_info.svc_id;
                        tuning_details->fec_outer = srm_session_output.av_info.fec_inner;
                        tuning_details->fec_inner = srm_session_output.av_info.fec_outer;

                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()" ,"VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS"));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()" ,"Mod = %d", tuning_details->modulation));
                    }
                }
                break;
                case VCAL_PARAM_TYPE_CONTENT_DURATION:
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle, CONTENT_DURATION, param);
                    break;
                default:
                    break;
            }
        }
        else if(EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
        {
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE:
                    (*((VCAL_CLIENT_TYPE *)param)) = EVENTIS_CABLE_VOD_CLIENT;
                    status = OK;
                    break;
                case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                {
                    vcal_content_url = (VCAL_PARAM_CONTENT_URL *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    memset(vcal_content_url->content_url, 0, vcal_content_url->content_url_length);

                    length_to_copy = (UBYTE)strlen(srm_session_output.ngodv_info.vod_server_url);

                    if(length_to_copy > vcal_content_url->content_url_length)
                    {
                        length_to_copy = vcal_content_url->content_url_length;
                    }

                    memcpy((void *)(vcal_content_url->content_url),
                           (void *)srm_session_output.ngodv_info.vod_server_url,
                           length_to_copy);

                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "line %d content_url %s vcal_session->vod_content_url %s ",__LINE__,vcal_content_url->content_url,vcal_session->vod_content_url));

                    vcal_content_url->content_url_length = length_to_copy;

                }
                    break;
                case VCAL_PARAM_TYPE_VOD_PLAYLIST:
                    break;
                case VCAL_PARAM_TYPE_CONTENT_DURATION:
                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       CONTENT_DURATION,
                                                       param);
                    break;
                case VCAL_PARAM_TYPE_CABLE_VOD_CONTROL_SESSION_ID:
                {
                    VCAL_PARAM_CABLE_VOD_CONTROL_SESSION_ID *session_id = (VCAL_PARAM_CABLE_VOD_CONTROL_SESSION_ID *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        USHORT length;

                        memset(session_id->control_session_id, 0, session_id->control_session_id_length);

                        length =(USHORT) strlen(srm_session_output.ngodv_info.control_session);

                        if(length > session_id->control_session_id_length)
                        {
                            length = session_id->control_session_id_length;
                        }

                        memcpy(session_id->control_session_id,
                               srm_session_output.ngodv_info.control_session,
                               length);

                        session_id->control_session_id_length = length;
                    }
                }
                    break;

                case VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS:
                {
                    VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *tuning_details = (VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        tuning_details->modulation = srm_session_output.ngodv_info.modulation;
                        tuning_details->symbol_rate = srm_session_output.ngodv_info.symbol_rate;
                        tuning_details->tuning_freq = srm_session_output.ngodv_info.tuning_freq;
                        tuning_details->fec_outer = srm_session_output.ngodv_info.fec_inner;
                        tuning_details->fec_inner = srm_session_output.ngodv_info.fec_outer;
                        tuning_details->service_id = srm_session_output.ngodv_info.svc_id;

                        ReportDiagnosticParameter(VOD_LAST_MODULATION_TYPE, &(tuning_details->modulation));
                        ReportDiagnosticParameter(VOD_LAST_FREQUENCY, &(tuning_details->tuning_freq));
                        ReportDiagnosticParameter(VOD_LAST_SYMBOL_RATE, &(tuning_details->symbol_rate));
                        ReportDiagnosticParameter(VOD_LAST_TS_ID, &(tuning_details->ts_id));
                        ReportDiagnosticParameter(VOD_LAST_SERVICE_ID, &(tuning_details->service_id));

                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS"));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - Mod = %d", tuning_details->modulation));
                    }
                }
                    break;

                case VCAL_PARAM_TYPE_VOD_EVENT_REFERENCE:
                {
                    VCAL_PARAM_VOD_EVENT_REFERENCE *event_ref = (VCAL_PARAM_VOD_EVENT_REFERENCE *)param;

                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        event_ref->service_id = srm_session_output.ngodv_info.svc_id;
                    }
                }
                    break;
                default:
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "ERROR!! Param Type not supported"));
                    break;

            }
        }
        else if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
        {
           switch(param_type)
           {
               case VCAL_PARAM_TYPE_CONTENT_DURATION:
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                                       CONTENT_DURATION,
                                                       param);
                    break;
               case VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE:
                    (*((VCAL_CLIENT_TYPE *)param)) = HUAWEI_VOD_CLIENT;
                    status = OK;
                    break;
               case VCAL_PARAM_TYPE_VCAL_TSTV_WINDOW:
                {
                    /* Initialise acquisition status to INIT */
                    vcal_session->session.session_params.tstv_window_acq_status
                           = TSTV_WINDOW_ACQ_INIT ;

                    /* Get the TSTV window update from RTSP */
                    status = RTSPGetPlayBackWindowUpdate(vcal_session->vod_server_rtsp_client_handle);

                    /* We pend on semaphore which will be posted on getting the event
                       EV_RTSP_WINDOW_UPDATE from RTSP */
                    OSSemPend(vcal_session->session.session_params.sync_semaphore,
                              GET_TSTV_WINDOW_TIMEOUT, &err);

                    if(OS_NO_ERR == err)
                    {
                        ((VCAL_PARAM_TSTV_WINDOW_INFO *)param)->window_start_time
                            = vcal_session->session.session_params.tstv_window_start_time;

                        ((VCAL_PARAM_TSTV_WINDOW_INFO *)param)->window_end_time
                            = vcal_session->session.session_params.tstv_window_end_time;

                        VCAL_MSG((CORE_SEVERITY_NONE,
                                  INS_FILE_LINE,
                                  " VCALGetParameter()"," - SUCCESS!!! OSSemPend TSTV window start-time  = %lu end-time = %lu",
                                  vcal_session->session.session_params.tstv_window_start_time,
                                  vcal_session->session.session_params.tstv_window_end_time));

                        status = OK;
                    }
                    else
                    {
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  " VCALGetParameter()"," - ERROR!!! OSSemPend err = %d "
                                  , err));
                        /* Mark the status as timeout so no need to post the semaphore later */
                        vcal_session->session.session_params.tstv_window_acq_status
                                    = TSTV_WINDOW_ACQ_TIMEOUT;

                        ((VCAL_PARAM_TSTV_WINDOW_INFO *)param)->window_start_time
                                    = INVALID_PLAY_POSITION;
                        ((VCAL_PARAM_TSTV_WINDOW_INFO *)param)->window_end_time
                                    = INVALID_PLAY_POSITION;

                        status = NOT_OK;
                    }
                    break;
                }
                default:
                     VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "ERROR!! Param Type not supported"));
                     break;
           }
        }
        /* CQ899404 */
        else if( SEACHANGE_VOD_CLIENT == vcal_session->client_type )
        {
            
            switch(param_type)
            {
                case VCAL_PARAM_TYPE_CONTENT_DURATION:
                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                                       CONTENT_DURATION,
                                                       param);
                    break;
                case VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE:
                    (*((VCAL_CLIENT_TYPE *)param)) = SEACHANGE_VOD_CLIENT;
                    status = OK;
                    break;

                case VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS:
                {
                    VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *tuning_details = (VCAL_PARAM_CABLE_VOD_TUNING_DETAILS *)param;

                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        
                        tuning_details->modulation = srm_session_output.ngodv_info.modulation;
                        tuning_details->symbol_rate = srm_session_output.ngodv_info.symbol_rate;
                        tuning_details->tuning_freq = srm_session_output.ngodv_info.tuning_freq;
                        tuning_details->fec_outer = srm_session_output.ngodv_info.fec_outer;
                        tuning_details->fec_inner = srm_session_output.ngodv_info.fec_inner;
                        tuning_details->service_id = srm_session_output.ngodv_info.svc_id;
                        tuning_details->ts_id = DEFAULT_TS_ID;
                        
                        
                        ReportDiagnosticParameter(VOD_LAST_FREQUENCY, &(tuning_details->tuning_freq));
                        ReportDiagnosticParameter(VOD_LAST_SERVICE_ID, &(tuning_details->service_id));

                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS"));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - Frequency = %d", tuning_details->tuning_freq));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - symbol_rate = %d", tuning_details->symbol_rate));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - modulation = %d",tuning_details->modulation));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - fec_inner = %d", tuning_details->fec_inner));
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - fec_outer = %d", tuning_details->fec_outer) );
                        
                    }
                }
                    break;
                case VCAL_PARAM_TYPE_VOD_EVENT_REFERENCE:
                {
                    VCAL_PARAM_VOD_EVENT_REFERENCE *event_ref = (VCAL_PARAM_VOD_EVENT_REFERENCE *)param;

                    status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                                       VENDOR_SPECIFIC_PARAMETERS,
                                                       (void *)&srm_session_output);

                    if(OK == status)
                    {
                        event_ref->service_id = srm_session_output.ngodv_info.svc_id;
                        event_ref->network_id = DEFAULT_NETWORK_ID;
                        event_ref->transport_stream_id = DEFAULT_TS_ID;
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetParameter()"," - Service_id = %d", event_ref->service_id));
                    }
                }
                    break;

                default:
                     VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "ERROR!! Param Type not supported"));
                     break;
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetParameter", "ERROR!! Client Type not supported"));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VCALGetParameter", " ERROR!! Invalid VCAL client handle"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALStartPlay
 *  Description   : Starts playing from the specified content_url.
 *                  Sends VCAL_EV_START_PLAY_STATUS once play has started or once
 *                  an error is encountered.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          etc...
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALStartPlay(ULONG client_handle,
                     UBYTE plst_entry_num,
                     ULONG position,
                     LONG scale,
                     USHORT *player_error_code,
                     UBYTE *extended_error_info,
                     void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    RTSP_CONFG_PARAMS rtsp_config_params = {0};
    PLAY_EX rtsp_play_params;
    VENDOR_SPECIFIC_DATA srm_session_output;
    Content_URL url;
    LONG sync = 0;

    plst_entry_num = plst_entry_num;/* To avoid compiler warnings */

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALStartPlay", "-START"));

    /* rtsp_session_handle is the client_handle which is passed to the VCAL client */
    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALStartPlay", "client type %d",vcal_session->client_type));

        ReportDiagnosticParameter(VOD_SERVER_IP_ADDRESS, (char *)vcal_session->vod_content_url);/*ULive01128936 */
            /* If somebody attempts to do start play, after stop play,
        then say OK, because we do not do anything in stop play */
        if(vcal_session->client_state != STOP_STATE)
        {
            status = OK;
            /* We need to call the call back also.. */
        }
        /* For Tandberg based systems, two different RTSP sessions
           need to be created, one for the Tandberg SRM and another
           for the VOD Server. For the VOD server session, SETUP has
           to be skipped. PLAY RTSP command can be directly sent to the
           VOD server.
        */
        else if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                 || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                 || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type))
        {
            if(vcal_session->vod_content_url == NULL)
            {
                *player_error_code = IP_PLAYER_SRV_INFO_UNAVAILABLE;
                *extended_error_info = NOT_OK;
            }
            url.rtsp_url = (char *)vcal_session->vod_content_url;
            url.priority = 0;

            if(EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
            {
                rtsp_config_params.vsc_params.vendor_type = KBW_HARMONIC_EVENTIS;
            }
            else
            {
                rtsp_config_params.vsc_params.vendor_type = GET_TANDBERG_CISCO;
            }
            rtsp_config_params.urls = &url;
            rtsp_config_params.url_count = 1;
            rtsp_config_params.is_synchronous = _TRUE; /* Making this synchronous */
            rtsp_config_params.alt_srvr_switching = _FALSE;
            rtsp_config_params.retries = 3;
            rtsp_config_params.sock_type = TCP_TYPE;
            rtsp_config_params.life_time = NEVER_CLOSE;
            rtsp_config_params.ssl = SERVER_PRIORITY;
            rtsp_config_params.dplay.dplay_reqd = _TRUE;
            rtsp_config_params.sgw_params.is_auth_reqd = _FALSE;
            rtsp_config_params.pos_up_params.pos_upd_meth = USE_TIMER;
            rtsp_config_params.pos_up_params.pos_parameters.timer_resolution = POSITION_UPDATE_TIMER_INTERVAL_IN_MS;

            status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                               VENDOR_SPECIFIC_PARAMETERS,
                                               (void *)&srm_session_output);

            if(OK == status)
            {
                ReportDiagnosticParameter(VOD_LAST_SRM_SESSION_ID, (void *)vcal_session);
                if(EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
                {
                    /*CQ 769887 For KBW the response timeout is reduced to 3 secs as per requirement
                      So any response timed-out will be notified to APP early */
                    rtsp_config_params.response_timeout = 3;
                    ReportDiagnosticParameter(VOD_LAST_CONTROL_SESSION_ID, (void *)srm_session_output.ngodv_info.control_session);
                    rtsp_config_params.dplay.session_id = (char *)srm_session_output.ngodv_info.control_session;
                     /* CQ899404 */
                    strncpy((char *)rtsp_config_params.vsc_params.cfg_params.ngodv_params.require_str_s1,
                             REQUIRE_STR_S1,
                             MAX_RTSP_REQUIRE_STR_LENGTH);
                             
                    strncpy((char *)rtsp_config_params.vsc_params.cfg_params.ngodv_params.require_str_c1,
                             REQUIRE_STR_C1,
                             MAX_RTSP_REQUIRE_STR_LENGTH);
                             
                    status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                       CONTENT_DURATION,
                                                       (void *)&(rtsp_config_params.vsc_params.cfg_params.ngodv_params.presentationDuration));

                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALStartPlay", "presentationDuration %d",rtsp_config_params.vsc_params.cfg_params.ngodv_params.presentationDuration));

                }
                else
                {
                    /* For other projects its 10 secs only */
                    rtsp_config_params.response_timeout = 10;
                    ReportDiagnosticParameter(VOD_LAST_CONTROL_SESSION_ID, (void *)srm_session_output.gv_info.control_session);
                    rtsp_config_params.dplay.session_id = srm_session_output.gv_info.control_session;
                }
                status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                   SESSION_TIMEOUT,
                                                   (void *)&(rtsp_config_params.dplay.session_timeout));


                if(OK == status)
                {
                    status = RTSPCreateHandle((uint32_t *)&(vcal_session->vod_server_rtsp_client_handle));

                    if(OK == status)
                    {
                        /* This call has been made synchronous */
                        status = RTSPCreateSession(vcal_session->vod_server_rtsp_client_handle,
                                                   &rtsp_config_params,
                                                   (RTSP_RESPONSE_CB)VodServerRTSPCallback);

                        if(OK == status)
                        {
                            rtsp_play_params.position = position;
                            rtsp_play_params.offset = 0;
                            rtsp_play_params.scale_num = scale;
                            rtsp_play_params.scale_denom = 1;
                            rtsp_play_params.flag = RTSP_ABSOLUTE_POSITION;
                            rtsp_play_params.duration = RTSP_DONT_CARE;

                            /* From now onwards, make all RTSP APIs synchronous */
                            RTSPSetSessionConfigurationParameter(vcal_session->vod_server_rtsp_client_handle,
                                                                 SYNC_ASYNC_FLAG,
                                                                 (void *)&sync);

                            vcal_session->callback_tag = tag;

                            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, rtsp_play_params);

                            if(OK == status)
                            {
                                /* We'll receive a callback from RTSP client regarding this */
                                status = VCAL_STATUS_IN_PROGRESS;
                            }
                            else
                            {
                                VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " VCALStartPlay", "ERROR !!! RTSP Start play Status = %d", status));
                            }
                        }
                        else
                        {
                            VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VCALStartPlay", "ERROR !!! Unable to create RTSP session for VOD play"));
                        }
                    }
                    else
                    {
                        VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VCALStartPlay", "ERROR !!! Unable to create RTSP handle for VOD playback"));
                    }
                }
                else
                {
                    VCAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VCALStartPlay", "ERROR!! Unable to retrieve session timeout"));
                }
            }
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            rtsp_play_params.position = position;
            rtsp_play_params.offset = 0;
            rtsp_play_params.scale_num = scale;
            rtsp_play_params.scale_denom = 1;
            rtsp_play_params.flag = RTSP_ABSOLUTE_POSITION;
            rtsp_play_params.duration = RTSP_DONT_CARE;

            vcal_session->callback_tag = tag;

            VCALGetParameter(client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &(rtsp_play_params.ssrc));

            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, rtsp_play_params);

            if(OK == status)
            {
                /* We'll receive a callback from RTSP client regarding this */
                status = VCAL_STATUS_IN_PROGRESS;
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALStartPlay", "ERROR !!! RTSP Start play Status = %d", status));
            }
        }
        else if((CISCO_CABLE_VOD_CLIENT == vcal_session->client_type ) ||
                (HUAWEI_VOD_CLIENT == vcal_session->client_type )||
                (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
        {

            rtsp_play_params.offset = 0;
            rtsp_play_params.scale_num = scale;
            rtsp_play_params.scale_denom = 1;
            rtsp_play_params.flag = RTSP_ABSOLUTE_POSITION;
            rtsp_play_params.duration = RTSP_DONT_CARE;

            /* CQ 793222 */
            /* For TSTV when we start the playback we need not specify the position in the Range header
               which will be normally zero for VOD . So here set the position as DONT_CARE for RTSP */
            if((vcal_session->session.session_params.content_type == CONTENT_TYPE_TSTV)
                && (position == 0))
            {
                rtsp_play_params.position = RTSP_DONT_CARE;
            }
            else
            {
                rtsp_play_params.position = position;
            }

            vcal_session->callback_tag = tag;

            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, rtsp_play_params);

            if(OK == status)
            {
                /* We'll receive a callback from RTSP client regarding this */
                status = VCAL_STATUS_IN_PROGRESS;
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VCALStartPlay", "ERROR !!! RTSP Start play Status = %d", status));
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALStartPlay", "ERROR!! Invalid Client Type"));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALStartPlay", "ERROR!! Invalid VCAL client handle"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALPause
 *  Description   : Tells the VOD Client to pause the VOD stream being played..
 *                  Sends VCAL_EV_PAUSE_STATUS once stream has been successfully
 *                  paused or when an error is encountered.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          USHORT *player_error_code
 *                          UBYTE *extended_error_info
 *                          void *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALPause(ULONG client_handle,
                 USHORT *player_error_code,
                 UBYTE *extended_error_info,
                 void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        status = RTSPPause(vcal_session->vod_server_rtsp_client_handle);

        if(OK == status)
        {
            status = VCAL_STATUS_IN_PROGRESS;
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALPause()","  - ERROR !!! - RTSPPause() failed %d", status));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALPause()","  - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALContinue
 *  Description   : Tells the VOD Client to continue playing the VOD stream
 *                  that has been paused..
 *                  Sends VCAL_EV_CONTINUE_STATUS once stream has been successfully
 *                  continued or when an error is encountered.
 *
 *  Parameters    : Input : ULONG  *client_handle
 *                          ULONG   pts_32
 *                          USHORT *player_error_code
 *                          UBYTE  *extended_error_info
 *                          void   *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALContinue(ULONG client_handle,
                    ULONG pts_32,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info,
                    void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    PLAY_EX rtsp_play_params;

    /* rtsp_session_handle is the client_handle which is passed to the VCAL client */
    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
            || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
            || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
        {
            status = RTSPResumePlay(vcal_session->vod_server_rtsp_client_handle);
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            rtsp_play_params.position =(ULONG)POS_CURRENT;
            rtsp_play_params.offset = 0;
            rtsp_play_params.scale_num = 1;
            rtsp_play_params.scale_denom = 1;
            rtsp_play_params.flag = RTSP_RELATIVE_POSITION;
            rtsp_play_params.duration = RTSP_DONT_CARE;

            VCALGetParameter(client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &rtsp_play_params.ssrc);

            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, rtsp_play_params);
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALContinue", "ERROR!! Invalid Client Type"));
        }

        if(OK == status)
        {
            status = VCAL_STATUS_IN_PROGRESS;
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALContinue()"," - ERROR !!! - RTSPResumePlay() failed %d", status));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALContinue()","  - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALFastForward
 *  Description   : Tells the VOD Client to fast forward the VOD stream
 *                  Sends VCAL_EV_FAST_FORWARD_STATUS once stream has been successfully
 *                  fast forwarded or when an error is encountered.
 *
 *  Parameters    : Input : ULONG  *client_handle
 *                          LONG    scale
 *                          ULONG   pts_32
 *                          USHORT *player_error_code
 *                          UBYTE  *extended_error_info
 *                          void   *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALFastForward(ULONG client_handle,
                       LONG scale,
                       ULONG pts_32,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    PLAY_EX rtsp_play_params;

    /* rtsp_session_handle is the client_handle which is passed to the VCAL client */
    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
            ||(TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
            || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
            || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
        {
            status = RTSPSetScale(vcal_session->vod_server_rtsp_client_handle, scale, 1);
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            rtsp_play_params.position = (ULONG) POS_CURRENT;
            rtsp_play_params.offset = 0;
            rtsp_play_params.scale_num = scale;
            rtsp_play_params.scale_denom = 1;
            rtsp_play_params.flag = RTSP_RELATIVE_POSITION;
            rtsp_play_params.duration = RTSP_DONT_CARE;

            VCALGetParameter(client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &rtsp_play_params.ssrc);

            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, rtsp_play_params);
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALFastForward", "ERROR!! Invalid Client Type"));
        }

        if(OK == status)
        {
            status = VCAL_STATUS_IN_PROGRESS;
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastForward()"," - ERROR !!! - RTSPSetScale() failed %d", status));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastForward()"," - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALFastBackward
 *  Description   : Tells the VOD Client to fast backward the VOD stream
 *                  Sends VCAL_EV_FAST_BACKWARD_STATUS once stream has been successfully
 *                  fast backwarded or when an error is encountered.
 *
 *  Parameters    : Input : ULONG  *client_handle
 *                          LONG    scale
 *                          ULONG   pts_32
 *                          USHORT *player_error_code
 *                          UBYTE  *extended_error_info
 *                          void   *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALFastBackward(ULONG client_handle,
                        LONG scale,
                        ULONG pts_32,
                        USHORT *player_error_code,
                        UBYTE *extended_error_info,
                        void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    PLAY_EX rtsp_play_params;

    /* rtsp_session_handle is the client_handle which is passed to the VCAL client */
    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)|| (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
            || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
              || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
               || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
                || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
                 || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
        {
            status = RTSPSetScale(vcal_session->vod_server_rtsp_client_handle, (-1 * scale), 1);
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            rtsp_play_params.position = (ULONG)POS_CURRENT;
            rtsp_play_params.offset = 0;
            rtsp_play_params.scale_num = (-1 * scale);
            rtsp_play_params.scale_denom = 1;
            rtsp_play_params.flag = RTSP_RELATIVE_POSITION;
            rtsp_play_params.duration = RTSP_DONT_CARE;

            vcal_session->callback_tag = tag;

            VCALGetParameter(client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &rtsp_play_params.ssrc);

            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, rtsp_play_params);
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALFastBackward", "ERROR!! Invalid Client Type"));
        }

        if(OK == status)
        {
            status = VCAL_STATUS_IN_PROGRESS;
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastBackward()"," - ERROR !!! - RTSPSetScale() failed %d", status));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastBackward()"," - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALSetPlayPosition
 *  Description   : Tells the VOD Client to jump to the specified position in the
 *                  VOD stream. Sends VCAL_EV_SET_PLAY_POSITION_STATUS once jump is
 *                  done or when an error is encountered.
 *
 *  Parameters    : Input : ULONG  *client_handle
 *                          ULONG   position
 *                          SHORT   scale_numerator
 *                          USHORT  scale_denominator
 *                          USHORT *player_error_code
 *                          UBYTE  *extended_error_info
 *                          void   *tag
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALSetPlayPosition(ULONG client_handle,
                           ULONG position,
                           SHORT scale_numerator,
                           USHORT scale_denominator,
                           USHORT *player_error_code,
                           UBYTE *extended_error_info,
                           void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    PLAY_EX play_params;

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;
        play_params.position = position;

        if((scale_numerator != INVALID_VCAL_SPEED_VALUE) &&
           (scale_denominator != INVALID_VCAL_SPEED_VALUE))
        {
            play_params.scale_num = scale_numerator;
            play_params.scale_denom = scale_denominator;
            play_params.duration = RTSP_DONT_CARE;
            play_params.flag = RTSP_ABSOLUTE_POSITION;

            /* Why should this be 0? since I give RTSP_ABSOLUTE_POSITION */
            play_params.offset = 0;

            if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                  || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                   || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
                    || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
                     || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
            {
                play_params.ssrc = 0;
            }
            else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
            {
                VCALGetParameter(client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &play_params.ssrc);
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALSetPlayPosition", "ERROR!! Invalid Client Type"));
            }

            status = RTSPPlayEx(vcal_session->vod_server_rtsp_client_handle, play_params);
        }
        else
        {
            status = RTSPSetPosition(vcal_session->vod_server_rtsp_client_handle, _TRUE, position, 0);
        }

        if(OK == status)
        {
            status = VCAL_STATUS_IN_PROGRESS;
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALSetPlayPosition()"," - ERROR !!! - RTSPSetScale() failed %d", status));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALSetPlayPosition()"," - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetPlayPosition
 *  Description   : Gets the current play position from the VOD Client.
 *
 *                  Currently this VCAL API implementation is for synchronous behaviour,
 *                  But, since we have the tag, we can even make this asynchrnous in future.
 *                  But, this means a change in the PLAYER API for asynchronous GetPosition()
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          void *tag
 *                  Output: ULONG *position
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - Asynchronous
 *
 ******************************************************************************/
STATUS VCALGetPlayPosition(ULONG client_handle,
                           ULONG *position,
                           ULONG pts_32,
                           BOOLEAN by_pts,
                           USHORT *player_error_code,
                           UBYTE *extended_error_info,
                           void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    UBYTE err;
    int sync = 1; /* Synchronous Behaviour */

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        if(vcal_session->vod_server_rtsp_client_handle != RTSP_INVALID_SESSION_HANDLE)
        {
           if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
               || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                 || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
                  || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
                   ||(SEACHANGE_VOD_CLIENT == vcal_session->client_type))
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALGetPlayPosition()"," - Starting position acquisition "));

                vcal_session->session.session_params.play_position_acq_status = PLAY_POSITION_ACQ_INIT;

                status = RTSPGetPositionUpdate(vcal_session->vod_server_rtsp_client_handle,
                                               (uint32_t *)position);

                OSSemPend(vcal_session->session.session_params.sync_semaphore,
                          GET_PLAY_POSITION_TIMEOUT, &err);

                if(OS_NO_ERR == err)
                {
                    *position = vcal_session->session.session_params.current_play_position;
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALGetPlayPosition()"," - SUCCESS!!! OSSemPend Position = %d ", *position));
                    status = OK;
                }
                else
                {
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALGetPlayPosition()"," - ERROR!!! OSSemPend err = %d ", err));
                    vcal_session->session.session_params.play_position_acq_status = PLAY_POSITION_ACQ_TIMEOUT;
                    *position = INVALID_PLAY_POSITION;
                    status = NOT_OK;
                }
            }
            else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
            {
                /* Configure RTSP client to make this function call synchronous */
                RTSPSetSessionConfigurationParameter(vcal_session->vod_server_rtsp_client_handle,
                                                     SYNC_ASYNC_FLAG,
                                                     (void *)&sync);

                status = RTSPGetPositionUpdate(vcal_session->vod_server_rtsp_client_handle,
                                               (uint32_t *)position);

                sync = 0; /* Back to Asynchronous behaviour */

                /* Configure RTSP client to make other function calls asynchronous again */
                RTSPSetSessionConfigurationParameter(vcal_session->vod_server_rtsp_client_handle,
                                                     SYNC_ASYNC_FLAG,
                                                     (void *)&sync);
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetPlayPosition", "ERROR!! Invalid Client Type"));
            }
        }
        else
        {
            status = NOT_OK;
        }

        if(status != OK)
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALGetPlayPosition()"," - ERROR !!! - RTSPGetPositionUpdate() failed %d", status));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VCALGetPlayPosition()"," - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetScale
 *  Description   : Gets the current play scale from the VOD Client.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          USHORT *player_error_code
 *                          UBYTE *extended_error_info
 *                  Output: LONG *scale
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALGetScale(ULONG client_handle,
                    LONG *scale,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    LONG current_scale[2]; /* why array? */

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        if(vcal_session->vod_server_rtsp_client_handle != RTSP_INVALID_SESSION_HANDLE)
        {
            status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle, RTSP_SCALE, (void *)current_scale);

            if(OK == status)
            {
                *scale = current_scale[0];
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetScale()"," vcal_cab.c,\t VCALGetScale() : scale: %d \n", *scale));
            }
            else
            {
                *player_error_code = IP_PLAYER_INTERN_ERROR;
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetScale()"," - ERROR !!! - RTSPGetScale() failed %d", status));
            }
        }
        else
        {
            status = NOT_OK;
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALGetScale", "ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALIsEndOfPlayList
 *  Description   : Check whether END of Stream or Begin of Stream has
 *                  been reached.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                  Output: USHORT *player_error_code
 *                          UBYTE *extended_error_info
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
BOOLEAN VCALIsEndOfPlayList(ULONG client_handle,
                            USHORT *player_error_code,
                            UBYTE *extended_error_info)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    STREAM_STATE stream_status;
    BOOLEAN is_eop = FALSE;

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle, RTSP_STATE, (void *)&stream_status);

        if(OK == status)
        {
            if((STREAM_STOPPED_AT_END == stream_status) ||
               (STREAM_STOPPED_AT_BEGIN == stream_status))
            {
                is_eop = TRUE;
                *player_error_code = 0;
            }
        }
        else
        {
            *player_error_code = IP_PLAYER_INTERN_ERROR;
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALIsEndOfPlayList()","- ERROR !!! - RTSPGetSessionInformation() failed %d", status));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALIsEndOfPlayList()"," - ERROR !! Unable to find VCAL session "));
    }

    return is_eop;
}

/*******************************************************************************
 *
 *  Function Name : VCALStopPlay
 *  Description   : Stops the VOD stream being played.
 *  Parameters    : Input : ULONG  *client_handle
 *                          void   *tag
 *                  Output: USHORT *player_error_code
 *                          UBYTE  *extended_error_info
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - In progress.
 *
 ******************************************************************************/
STATUS VCALStopPlay(ULONG client_handle,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info,
                    void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        status = RTSPDestroySession(vcal_session->vod_server_rtsp_client_handle);

        if(OK == status)
        {
            status = VCAL_STATUS_IN_PROGRESS;
        }
        else
        {
            *player_error_code = IP_PLAYER_INTERN_ERROR;
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALStopPlay()"," - ERROR !! RTSPDestroySession(vod_server) returned NOT_OK"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALStopPlay()","  - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALCloseClient
 *  Description   : Closes/Destroys the VOD client.
 *
 *
 *  Parameters    : Input : ULONG  *client_handle
 *                          void   *tag
 *                  Output: USHORT *player_error_code
 *                          UBYTE  *extended_error_info
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  VCAL_STATUS_IN_PROGRESS - In progress.
 *
 ******************************************************************************/
STATUS VCALCloseClient(ULONG client_handle,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       void *tag)
{
    STATUS status = NOT_OK;
    NDS_VCAL_SESSION *vcal_session = NULL;
    ULONG event_to_send = EV_NONE, event_payload_size_to_send = 0;
    void *event_payload_to_send = NULL;

    if((vcal_session = MapVcalClientHandle(client_handle)) != NULL)
    {
        vcal_session->callback_tag = tag;

        if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
            || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
              || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type))
        {

            if(vcal_session->vod_server_rtsp_client_handle != RTSP_INVALID_SESSION_HANDLE)
            {
                status = RTSPDestroySession(vcal_session->vod_server_rtsp_client_handle);
            }

            status = RTSPDestroySession(vcal_session->session.session_params.srm_rtsp_client_handle);

            if(OK == status)
            {
                status = VCAL_STATUS_IN_PROGRESS;
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCloseClient()"," - INFO!! IN Progress..."));
            }
            else
            {
                *player_error_code = IP_PLAYER_INTERN_ERROR;
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCloseClient()"," - ERROR !! RTSPDestroySession(vod_server) returned NOT_OK"));
            }
        }
        else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
        {
            /* Nothing done as session destroyed already in STOP Play */
            status = OK;

            event_to_send = VCAL_EV_CLIENT_CLOSE_STATUS;

            vcal_session->callback(vcal_session->client_handle,
                                               event_to_send,
                                               event_payload_to_send,
                                               event_payload_size_to_send,
                                               status,
                                               0,
                                               0,
                                               vcal_session->callback_tag);

            FreeVcalSession(vcal_session);
        }
        else if((CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
                || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
        {
            if(vcal_session->vod_server_rtsp_client_handle != RTSP_INVALID_SESSION_HANDLE)
            {
                status = RTSPDestroySession(vcal_session->vod_server_rtsp_client_handle);
            }

            SrmRTSPCallback(client_handle, EV_RTSP_DESTROY_SESSION, OK, NULL);

            if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
            {
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
                /* This is actually not necessary in normal flow but added to make sure
                   Heart-beat is stopped in case APP closed the session
                   calling APIDestroyPlayerSession() without calling APIStopPlay() */
                ACS_StopHeartbeatDaemon(ACS_PLAYOUT_END_REASON_USER_STOPPED);
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
            }
            if(OK == status)
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCloseClient()"," - INFO!! IN Progress..."));
                status = VCAL_STATUS_IN_PROGRESS;
            }
            else
            {
                *player_error_code = IP_PLAYER_INTERN_ERROR;
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCloseClient()"," - ERROR !! RTSPDestroySession(vod_server) returned NOT_OK"));
            }
        }
        else
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VCALCloseClient", "ERROR!! Invalid Client Type"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCloseClient()"," - ERROR !! Unable to find VCAL session "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodServerRTSPCallback
 *  Description   : VOD Server RTSP Session Callback. Called by the RTSP client.
 *
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          ULONG event
 *                          USHORT status
 *                          void *payload
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void VodServerRTSPCallback(ULONG rtsp_session_handle,
                                  ULONG event,
                                  USHORT status,
                                  void *payload)
{
    USHORT player_error_code = 0;
    UBYTE extended_error_code = 0;
    NDS_VCAL_SESSION *vcal_session = NULL;
    ULONG event_to_send = EV_NONE, event_payload_size_to_send = 0;
    LONG current_scale[2];
    void *event_payload_to_send = NULL;
#ifdef VCAL_CABLE_ASYNC_GET_POSITION_SUPPORT
    VCAL_PL_GET_POSITION get_position_pl = {0};
#endif /* VCAL_CABLE_ASYNC_GET_POSITION_SUPPORT */
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
    ACS_START_HEARTBEAT_TYPE hwei_start_hb_type = ACS_START_HEARTBEAT_TYPE_INVALID;
    HEARTBEAT_REASON hwei_hb_reason = ACS_HEARTBEAT_REASON_INVALID;
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
    /* ULive01712034 */
    ULONG server_error_code = RTSP_ERR_CODE_INVALID;

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodServerRTSPCallback()",
              " - SessHandle = %d Event = %d Status = %d ", rtsp_session_handle, event, status));

    /* rtsp_session_handle is the client_handle which is passed to the VCAL client */
    if((vcal_session = MapVodServerRtspClientHandleToVcalSession(rtsp_session_handle)) != NULL)
    {
        switch(event)
        {
            case EV_RTSP_SET_SPEED:
                break;
            case EV_RTSP_NAT_TRAVERSAL:/*NAT Traversal*/
                if(BITBAND_IP_VOD_CLIENT != vcal_session->client_type)
                {
                    break;/*for other client types it should not enter this case hence break else fall thru */
                }

            /*lint -e616*/ /* We need to use fallthrough here so we supress lint */
            case EV_RTSP_CREATE_SESSION:
                if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                    || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                    || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type))
                {
                    /* Nothing to do as this has been made a synchronous call */
                    break;
                }
                else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
                {
                    if(EV_NONE == event_to_send)
                    {
                        event_to_send = VCAL_EV_CLIENT_CREATION_STATUS;
                        vcal_session->client_state = STOP_STATE;

                    } /* Fall through intentional */
                }
                else if((CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                        || (SEACHANGE_VOD_CLIENT == vcal_session->client_type) )
                {
                    SrmRTSPCallback(rtsp_session_handle, event, status, payload);
                    break;
                }
                else if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
                {
                    SrmRTSPCallback(rtsp_session_handle, event, status, payload);

#ifdef CORE_CONFIG_HTTP_HEARTBEAT /* CQ 892889 */
                    if(status != OK)
                    {
                        /* Update Heart-beat type and Heart-beat reason */
                        hwei_start_hb_type = ACS_START_HEARTBEAT_TYPE_ERROR;
                        hwei_hb_reason = ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_RTSP_COMM_ERROR;
                    }
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
                    break;
                }
                /* CQ899404 */
                else
                {
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodServerRTSPCallback", "ERROR!! Invalid Client Type"));
                    break;
                }
            case EV_RTSP_PAUSE:
                if(EV_NONE == event_to_send)
                {
                    vcal_session->client_state = PAUSE_STATE;
                    event_to_send = VCAL_EV_PAUSE_STATUS;
                } /* Fall through intentional */

            case EV_RTSP_SET_SCALE:
                if(EV_NONE == event_to_send)
                {
                    if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
                    {
                        if(current_scale[0] > 0)
                        {
                            if(status == OK)
                            {
                                vcal_session->client_state = FF_STATE;
                            }
                            event_to_send = VCAL_EV_FAST_FORWARD_STATUS;
                        }
                        else if(current_scale[0] < 0)
                        {
                            if(status == OK)
                            {
                                vcal_session->client_state = REWIND_STATE;
                            }
                            event_to_send = VCAL_EV_FAST_BACKWARD_STATUS;
                        }
                    }
                } /* Fall through intentional */

            case EV_RTSP_SET_POSITION:
                if(EV_NONE == event_to_send)
                {
                    event_to_send = VCAL_EV_SET_PLAY_POSITION_STATUS;
                } /* Fall through intentional */

            case EV_RTSP_RESUME_PLAY:
                if(EV_NONE == event_to_send)
                {
                    vcal_session->client_state = PLAY_STATE;
                    event_to_send = VCAL_EV_CONTINUE_STATUS;
                } /* Fall through intentional */

            /* Currently, RTSP client calls the callback even for synchrnous
               API behaviour - the below implementation may be useful, when we need
               asynchronous behaviour for VCALGetPlayPosition() */
            case EV_RTSP_POSITION_UPDATE:
                if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                    || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                      || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                       || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
                        || (HUAWEI_VOD_CLIENT == vcal_session->client_type)
                         || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
                {
                    if(EV_NONE == event_to_send)
                    {
                        /* CQ 892889 */
                        HandleRtspPositionUpdate(vcal_session, status,payload);
                        break;
                    }
                }

#ifdef VCAL_CABLE_ASYNC_GET_POSITION_SUPPORT /* Can this be removed? */

            /* Currently, RTSP client calls the callback even for synchrnous
               API behaviour - the below implementation may be useful, when we need
               asynchronous behaviour for VCALGetPlayPosition() */
            case EV_RTSP_POSITION_UPDATE:
                if(EV_NONE == event_to_send)
                {
                    if(OK == status)
                        get_position_pl.position = *((ULONG *)payload);

                    event_payload_to_send = (void *)&get_position_pl;
                    event_payload_size_to_send = sizeof(VCAL_PL_GET_POSITION);
                    event_to_send = VCAL_EV_GET_POSITION_STATUS;
                } /* Fall through intentional */
#endif
            case EV_RTSP_WINDOW_UPDATE:
                if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
                {
                    if(EV_NONE == event_to_send)
                    {
                        HandleRtspWindowUpdate(vcal_session, status, payload);
                        break;
                    }
                }
            case EV_RTSP_END_OF_STREAM:
                if(EV_NONE == event_to_send)
                {
                    vcal_session->client_state = EOS_STATE;
                    event_to_send = VCAL_EV_END_OF_STREAM;
                } /* Fall through intentional */

            case EV_RTSP_BEGIN_OF_STREAM:
                 /* lint -fallthrough*/
                if(EV_NONE == event_to_send)
                {
                    vcal_session->client_state = BOS_STATE;
                    event_to_send = VCAL_EV_BEGIN_OF_STREAM;
                } /* Fall through intentional */

            /* CQ01258545 when SCTV RestartTV seachange VOD Server playback meets the LIVE point*/
            case EV_RTSP_REACHED_LIVE:
                if(EV_NONE == event_to_send)
                {
                    if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
                    {
                        if(current_scale[0] == 1)
                        {
                            if(status == OK)
                            {
                                vcal_session->client_state = PLAY_STATE;
                            }
                            event_to_send = VCAL_EV_REACHED_LIVE_STATUS;
                        }
                    }
                } /* Fall through intentional */

            case EV_RTSP_DESTROY_SESSION:
                 /* lint -fallthrough*/
                /* Post message to VCAL only if we are in PLAY_STATE or after.
                   This is because if VCALStartPlay() fails, then PLAYER calls
                   VCALCloseClient() which closes the VOD server session also,
                   if it is alive, for which you may receive a callback, which is
                   internal and does not require an event to be sent to VCAL. */
                if(EV_NONE == event_to_send)
                {

                    vcal_session->vod_server_rtsp_client_handle = RTSP_INVALID_SESSION_HANDLE;

                    if(vcal_session->client_state > STOP_STATE)
                    {
                        event_to_send = VCAL_EV_STOP_PLAY_STATUS;
                    }

                    if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
                    {
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
                        if(vcal_session->client_state == BOS_STATE)
                        {
                            hwei_hb_reason = ACS_PLAYOUT_END_REASON_BOF;
                        }
                        else if(vcal_session->client_state == EOS_STATE)
                        {
                            hwei_hb_reason = ACS_PLAYOUT_END_REASON_EOF;
                        }
                        else
                        {
                            hwei_hb_reason = ACS_PLAYOUT_END_REASON_USER_STOPPED;
                        }
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
                    }
                    vcal_session->client_state = STOP_STATE;

                } /* Fall through intentional */
            case EV_RTSP_GETPARAMETER:
                 /* lint -fallthrough*/
                 /*CQ 769887 The status of RTSP Ping will be always notified
                      to APP on failure and success we notify only if has failed last time */
                 if(EV_NONE == event_to_send)
                 {
                      /* CQ 892889 */
                     /* If request has timed out */
                     if(RTSP_ERR_REQ_TIMED_OUT == (RTSP_ERRORS)status)
                     {
                         event_to_send = VCAL_EV_VOD_SERVER_PING_STATUS;
                         /* Set to True because Next time Success should be notified */
                         vcal_session->session.session_params.report_vodserver_ping_status = TRUE;
                     }
                     else if((OK == status)&&
                             (TRUE == vcal_session->session.session_params.report_vodserver_ping_status))/* If success but has failed last time */
                     {
                         event_to_send = VCAL_EV_VOD_SERVER_PING_STATUS;

                         /* False because only next failure should be notified*/
                         vcal_session->session.session_params.report_vodserver_ping_status = FALSE;
                     }
                     else
                     {
                        /* just success without failure will not be notified */
                        break;
                     }
                 }

            case EV_RTSP_PLAY_EX:/* CQ 892889 */
                 if(EV_NONE == event_to_send)
                 {
                     if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                         || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                           || (CISCO_CABLE_VOD_CLIENT == vcal_session->client_type)
                             || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
                              || (SEACHANGE_VOD_CLIENT == vcal_session->client_type))
                     {
                         HandleDefaultRtspPlayEvent(vcal_session,status,rtsp_session_handle , &event_to_send);
                     }
                     else if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
                     {
                         HandleRtspPlayEventForHuawei(vcal_session, status, rtsp_session_handle, &event_to_send);
                     }
                     else if(BITBAND_IP_VOD_CLIENT == vcal_session->client_type)
                     {
                         HandleRtspPlayEventForBitband(vcal_session, status, rtsp_session_handle, &event_to_send);
                     }
                     else
                     {
                        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodServerRTSPCallback", "ERROR!! Invalid Client Type"));
                        break;
                     }
                 }

                 if((vcal_session->callback != NULL) &&
                    (event_to_send != EV_NONE))
                 {
                     if(OK == status)
                     {
                         player_error_code = 0;
                         extended_error_code = 0;
                     }
                     else
                     {
                         /* CQ 892889 */
                         MapVODRtspErrorToPlayerError(vcal_session,status,
                                                     &player_error_code,
                                                     &extended_error_code);

                         PlayerReportLastErrorToDiag(player_error_code);
                         
                         /* ULive01712034 */
                         if(TRUE == IsServerError(player_error_code))
                         {
                             if(OK == GetServerErrorCode(vcal_session, &server_error_code))
                             {
                                 SetServerErrorCodeInDiag(server_error_code);
                             }
                         }
                         status = NOT_OK;
                     }

                     /* RTSP needs to be enhanced to pass the size..
                        Is payload_size really required? think..
                      */
                     vcal_session->callback(vcal_session->client_handle,
                                            event_to_send,
                                            event_payload_to_send,
                                            event_payload_size_to_send,
                                            status,
                                            player_error_code,
                                            extended_error_code,
                                            vcal_session->callback_tag);
                 }
                 break;

            default:
                break;
            /*lint -e616*/
        }

        if( EV_NONE == event_to_send )
        {
            /* CQ 892889 */
            HandleRtspAnnounceEvent(vcal_session, event, status);
        }
        else if(HUAWEI_VOD_CLIENT == vcal_session->client_type)
        {
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
            /* CQ 892889 */
            HandleHttpHeartbeats(vcal_session, hwei_start_hb_type, hwei_hb_reason );
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodServerRTSPCallback()"," - ERROR !!! - Unable to find VCAL session"));
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : SrmRTSPCallback
 *  Description   : OpenStream SRM RTSP communication callback..
 *                  Called by the RTSP client.
 *
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          ULONG event
 *                          USHORT status
 *                          void *payload
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void SrmRTSPCallback(ULONG rtsp_session_handle,
                            ULONG event,
                            USHORT status,
                            void *payload)
{
    USHORT player_error_code = 0;
    UBYTE extended_error_code;
    ULONG vcal_event = EV_NONE;
    NDS_VCAL_SESSION *vcal_session = NULL;
#ifdef OCT_USED
    OCT_SERVER_STATE server_status;
#endif
    /* ULive01712034 */
    ULONG server_error_code = RTSP_ERR_CODE_INVALID;

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SrmRTSPCallback()"," - SessHandle = %d Event = %d Status = %d ", rtsp_session_handle, event, status));

    payload = payload; /*To remove warning */
    /* rtsp_session_handle is the client_handle which is passed to the VCAL client */
    if((vcal_session = MapVcalClientHandle(rtsp_session_handle)) != NULL)
    {
        switch(event)
        {
            /*CQ 769887 The status of RTSP Ping will be always notified
            to APP on failure and success we notify only if has failed last time */
            case EV_RTSP_GETPARAMETER:
                 /* lint -fallthrough*/
                 /* If request has timed out */
                 if(status == (USHORT)RTSP_ERR_REQ_TIMED_OUT)
                 {
                     vcal_event = VCAL_EV_SRM_PING_STATUS;
                      /* CQ 892889 */
                     /* Set True because Next time Success should be notified */
                     vcal_session->session.session_params.report_srm_ping_status = TRUE;
                 }
                 else if((OK == status) &&
                         (TRUE == vcal_session->session.session_params.report_srm_ping_status))/* If success but has failed last time */
                 {
                     vcal_event = VCAL_EV_SRM_PING_STATUS;
                      /* CQ 892889 */
                     /*Set False because only next failure should be notified */
                     vcal_session->session.session_params.report_srm_ping_status = FALSE;
                 }
                 else
                 {
                     /* just success without any previous failure will not be notified */
                     break;
                 }

            case EV_RTSP_DESTROY_SESSION:
                 if(EV_NONE == vcal_event)/*To make sure if there is a fall through above*/
                 {
                    ReportDiagnosticParameter(VOD_END_OF_LAST_SESSION_DATE_AND_TIME, NULL);
                    vcal_event = VCAL_EV_CLIENT_CLOSE_STATUS; /* Fall through */
                 }
            case EV_RTSP_CREATE_SESSION:
                if(vcal_session->callback != NULL)
                {
                    if(EV_NONE == vcal_event)
                    {
                        vcal_event = VCAL_EV_CLIENT_CREATION_STATUS;
                    }
#ifdef OCT_USED
                    if(status != (USHORT)RTSP_ERR_SGW_PROXY_CONNECTION_FAILED)
                    {
                        server_status = OCT_SERVER_OK;
                        DVBSI_UpdateServerAccessInfo(SCGW_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&server_status, NULL);
                        DVBSI_UpdateServerAccessInfo(SCGW_SERVER_PROTOCOL, OCT_SERVER_ACCESS_TIME, NULL, NULL);
                        if(status != (USHORT)RTSP_ERR_CONNECTION_FAILED)
                        {
                            server_status = OCT_SERVER_OK;
                            DVBSI_UpdateServerAccessInfo(SRM_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&server_status, NULL);
                            DVBSI_UpdateServerAccessInfo(SRM_SERVER_PROTOCOL, OCT_SERVER_ACCESS_TIME, NULL, NULL);
                        }
                    }
#endif
                    if(OK == status)
                    {
                        ReportDiagnosticParameter(VOD_LAST_SRM_SESSION_STATUS, vcal_session);
                        player_error_code = 0;
                        extended_error_code = 0;
                    }
                    else
                    {
                        if(EV_RTSP_GETPARAMETER != event)
                        {
                            /* CQ: 769887 Ping failure is not considered as VOD session failure */
                            ReportDiagnosticParameter(VOD_SESSION_FAILURES_COUNT, NULL);
                        }

                        MapSRMRtspErrorToPlayerError(vcal_session,status,&player_error_code,&extended_error_code);
                                /* Unknown server Error */
                        PlayerReportLastErrorToDiag(player_error_code);

                        /* ULive01712034 */
                        if(TRUE == IsServerError(player_error_code))
                        {
                            if(OK == GetServerErrorCode(vcal_session, &server_error_code))
                            {
                                SetServerErrorCodeInDiag(server_error_code);
                            }
                        }
                    }

                    if(EV_RTSP_GETPARAMETER != event)
                    {
                        /* CQ:769887 should Not change the state if the event is EV_RTSP_GETPARAMETER */
                        vcal_session->client_state = STOP_STATE;
                    }
                    vcal_session->callback(vcal_session->client_handle,
                                           vcal_event,
                                           NULL,
                                           0,
                                           status,
                                           player_error_code,
                                           extended_error_code,
                                           vcal_session->callback_tag);

                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SrmRTSPCallback()"," - Callback called with vcal_event = 0x%X CH = %d status = %d",
                                                                                vcal_event, vcal_session->client_handle, status));

                    if((event == (ULONG)EV_RTSP_DESTROY_SESSION) ||
                       ((event == (ULONG)EV_RTSP_CREATE_SESSION) && (status != (USHORT)RTSP_ERR_OK)))
                    {
                        FreeVcalSession(vcal_session);
                    }

                }
                break;

            default:
               break;
        }
        if(EV_NONE == vcal_event)
        {
          /* CQ 892889 */
          HandleRtspAnnounceEvent(vcal_session, event, status);
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SrmRTSPCallback()"," - ERROR !! MapVcalClientHandle() failed ..."));
    }

    return;
}

/*******************************************************************************
 *  Function Name : HandleRtspPositionUpdate
 *  Description   : Helper function to handle the RTSP event EV_RTSP_POSITION_UPDATE
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           USHORT status - Status for the event
 *                           void *payload - Payload for the event
 *
 *  Changes         :Current play position stored in VCAL session
 *  Returns          : None.
 * CQ 892889 
 ******************************************************************************/
static void HandleRtspPositionUpdate(NDS_VCAL_SESSION *vcal_session, USHORT status, void *payload)
{
     UBYTE play_position_acq_status = 0;

     VCAL_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "HandleRtspPositionUpdate()"," Entered status = %u",status));

     play_position_acq_status = vcal_session->session.session_params.play_position_acq_status;

     if((OK == status) && (NULL != payload))
     {
         vcal_session->session.session_params.current_play_position = *((ULONG *)payload);
         vcal_session->session.session_params.play_position_acq_status = PLAY_POSITION_ACQ_SUCCESS;
     }
     else
     {
         vcal_session->session.session_params.play_position_acq_status = PLAY_POSITION_ACQ_FAILURE;
         vcal_session->session.session_params.current_play_position = INVALID_PLAY_POSITION;
     }

     VCAL_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "HandleRtspPositionUpdate()"," - INFO!!! Status = %d Position = %d OldStatus = %d",
               vcal_session->session.session_params.play_position_acq_status,
               vcal_session->session.session_params.current_play_position,
               play_position_acq_status));

     /* Post the semaphore only if the acquisition status is not a
        TIMEOUT. This is because the semaphore may be released with a
        OS_ERR_TIMEOUT by the OS, in case of a timeout. So, no need to
        post this again */

     if(play_position_acq_status != PLAY_POSITION_ACQ_TIMEOUT)
     {
         OSSemPost(vcal_session->session.session_params.sync_semaphore);
     }
     else
     {
         VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleRtspPositionUpdate()"," - INFO!!! PLAY_POSITION_ACQ_TIMEOUT happened \n"));
     }

    return;
}
/*******************************************************************************
 *  Function Name : HandleRtspWindowUpdate
 *  Description   : Helper function to handle the RTSP event EV_RTSP_WINDOW_UPDATE
 *
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           USHORT status - Status for the event
 *                           void *payload - Payload for the event
 *
 *  Changes        :Current window start and end time stored in VCAL session
 *
 *  Returns        : None.
 * CQ 892889
 ******************************************************************************/
static void HandleRtspWindowUpdate(NDS_VCAL_SESSION *vcal_session, USHORT status, void *payload)
{
     UBYTE tstv_window_acq_status = 0;

     VCAL_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "HandleRtspWindowUpdate()"," Entered status = %u",status));

     tstv_window_acq_status = vcal_session->session.session_params.tstv_window_acq_status;

     if((OK == status) && (NULL != payload))
     {
         /* mark the status as success */
         vcal_session->session.session_params.tstv_window_acq_status
                 = PLAY_POSITION_ACQ_SUCCESS;
         /* Update the TSTV window in session params which will be read later */
         vcal_session->session.session_params.tstv_window_start_time
             = ((PAYLOAD_PLAYBACK_WINDOW_PARAMS  *)payload)->start_time;

         vcal_session->session.session_params.tstv_window_end_time
             = ((PAYLOAD_PLAYBACK_WINDOW_PARAMS  *)payload)->end_time;
     }
     else
     {
         /* Set the status as failure */
         vcal_session->session.session_params.tstv_window_acq_status
                 = TSTV_WINDOW_ACQ_FAILURE;
         vcal_session->session.session_params.tstv_window_start_time
                 = INVALID_PLAY_POSITION;
         vcal_session->session.session_params.tstv_window_end_time
                 = INVALID_PLAY_POSITION;
     }

     VCAL_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "HandleRtspWindowUpdate()"," EV_RTSP_WINDOW_UPDATE Status = %d window start_time = %lu window_end_time = %lu",
               status,vcal_session->session.session_params.tstv_window_start_time,
               vcal_session->session.session_params.tstv_window_end_time));

     /* Post the semaphore only if it has not timed out already else not necessary */
     if(tstv_window_acq_status != TSTV_WINDOW_ACQ_TIMEOUT)
     {
         OSSemPost(vcal_session->session.session_params.sync_semaphore);
     }
     else
     {
         VCAL_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "HandleRtspWindowUpdate()"," - INFO!!! TSTV_WINDOW_ACQ_TIMEOUT happened \n"));
     }

    return;
}
/*******************************************************************************
 *  Function Name : HandleDefaultRtspPlayEvent
 *  Description   : Helper function to handle the RTSP event EV_RTSP_PLAY_EX
 *                  This is the generic handler for this event , projects requiring
 *                  specific handling should implemet seperately
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           USHORT status - Status for the event
 *                           ULONG rtsp_session_handle - Session handle to identify the RTSP session.
 *                  Input/ Output:  ULONG *event_to_send - Updates the event to send with the VCAL event
 *
 *  Changes         : VCAL client state
 *  Returns          : None.
 * CQ 892889
 ******************************************************************************/
static void HandleDefaultRtspPlayEvent(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                       ULONG rtsp_session_handle, ULONG *event_to_send)
{
    LONG current_scale[2] = {0};

    VCAL_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "HandleDefaultRtspPlayEvent()"," Entered status = %u",status));

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    switch(vcal_session->client_state)
    {
        case STOP_STATE:
        case EOS_STATE:
        case BOS_STATE:

        /* Change the STATE only if PLAY succeeds */
        if(OK == status)
        {
            ReportDiagnosticParameter(VOD_START_OF_LAST_SESSION_DATE_AND_TIME, NULL);

            if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
            {
                if(current_scale[0] == 1)
                {
                    vcal_session->client_state = PLAY_STATE;
                }
                else if(current_scale[0] < 0)
                {
                    vcal_session->client_state = REWIND_STATE;
                }
                else if(current_scale[0] == 0)
                {
                    vcal_session->client_state = PAUSE_STATE;
                }
                else
                {
                    vcal_session->client_state = FF_STATE;
                }
            }
        }
        else
        {
            ReportDiagnosticParameter(VOD_SESSION_FAILURES_COUNT, NULL);
        }

        *event_to_send = VCAL_EV_START_PLAY_STATUS;

        ReportDiagnosticParameter(VOD_LAST_CONTROL_SESSION_STATUS, vcal_session);
        break;

        default:
        break; /* Do nothing here */
    }

    return;
}
/*******************************************************************************
 *  Function Name : HandleRtspPlayEventForHuawei
 *  Description   : Helper function to handle the RTSP event EV_RTSP_PLAY_EX
 *                  for Huawei Cable VOD client.
 *                  Updates client state and send HTTP heartbeats
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           USHORT status - Status for the event
 *                           void *payload - Payload for the event
 *                           ULONG rtsp_session_handle - Session handle to identify the RTSP session.
 *                   Input/Output :ULONG *event_to send - Updates the VCAL event_to_send based
 *                                                  on the stream scale
 *  Changes         : VCAL client state
 *  Returns          : None.
 * CQ 892889
 ******************************************************************************/
static void HandleRtspPlayEventForHuawei(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                         ULONG rtsp_session_handle, ULONG *event_to_send)
{
    VCAL_CLIENT_STATE previous_state = INVALID_VCAL_CLIENT_STATE;
    LONG current_scale[2] = {0};
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
    HEARTBEAT_REASON hwei_hb_reason = ACS_HEARTBEAT_REASON_INVALID;
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */


    VCAL_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "HandleRtspPlayEventForHuawei()"," Entered status = %u",status));

    switch(vcal_session->client_state)
    {
        case STOP_STATE:
        case EOS_STATE:
        case BOS_STATE:
        /* Store the current state temporarily to use later below */
        previous_state = vcal_session->client_state;

        /* Change the STATE only if PLAY succeeds */
        if(OK == status)
        {
            ReportDiagnosticParameter(VOD_START_OF_LAST_SESSION_DATE_AND_TIME, NULL);

#ifdef CORE_CONFIG_HTTP_HEARTBEAT
            /* We need to send heart-beat only first Time Start-play is called
               so we check for client state = STOP_STATE here */
            if(STOP_STATE == vcal_session->client_state)
            {
                HandleHttpHeartbeats(vcal_session,
                                     ACS_START_HEARTBEAT_TYPE_PLAYOUT_STARTED,
                                     ACS_HEARTBEAT_NO_REASON);
            }
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */

            /* CQ 793222 */
            /* For TSTV the playback can start with PAUSE / REWIND so we need
               to update the client state accordingly */
            if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
            {
                if(current_scale[0] == 1)
                {
                    vcal_session->client_state = PLAY_STATE;
                }
                else if(current_scale[0] < 0)
                {
                    vcal_session->client_state = REWIND_STATE;
                }
                else if(current_scale[0] == 0)
                {
                    vcal_session->client_state = PAUSE_STATE;
                }
                else
                {
                    vcal_session->client_state = FF_STATE;
                }
            }
        }
        else
        {
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
            /* We need to send error heart-beat only first Time Start-play is called
               and it fails so we check for client state = STOP_STATE here */
            if(STOP_STATE == vcal_session->client_state)
            {
                /* Error in start play so we send a Heart-beat to denote playback failed to start  */
                hwei_hb_reason = MapRTSPErrorToHeartBeatReason(status);

                HandleHttpHeartbeats(vcal_session,
                                     ACS_START_HEARTBEAT_TYPE_ERROR,
                                     hwei_hb_reason);
            }
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */

            ReportDiagnosticParameter(VOD_SESSION_FAILURES_COUNT, NULL);
        }

        /* CQ 793222 */
        if((previous_state == BOS_STATE) &&
            (CONTENT_TYPE_TSTV == vcal_session->session.session_params.content_type) &&
            (HUAWEI_VOD_CLIENT == vcal_session->client_type))
        {
            /* For Wenzhou TSTV on reaching BOS app will call APISetSpeed with position as
               beginning so we need to consider as play resume here */
            *event_to_send = VCAL_EV_CONTINUE_STATUS;
        }
        else
        {
            *event_to_send = VCAL_EV_START_PLAY_STATUS;
        }

        ReportDiagnosticParameter(VOD_LAST_CONTROL_SESSION_STATUS, vcal_session);
        break;

        /* CQ 793222 */
        /* For TSTV Jump APISetSpeed will be called with position
           so we get the return event as EV_RTSP_PLAY_EX only
           we need to map to respective VCAL event based on the stream scale set  */
        case PAUSE_STATE:
        case PLAY_STATE:
        case FF_STATE:
        case REWIND_STATE:
             if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
             {
                 if(current_scale[0] == 1)
                 {
                     vcal_session->client_state = PLAY_STATE;
                     *event_to_send = VCAL_EV_CONTINUE_STATUS;
                 }
                 else if(current_scale[0] > 0)
                 {
                     vcal_session->client_state = FF_STATE;
                     *event_to_send = VCAL_EV_FAST_FORWARD_STATUS;
                 }
                 else if(current_scale[0] < 0)
                 {
                     vcal_session->client_state = REWIND_STATE;
                     *event_to_send = VCAL_EV_FAST_BACKWARD_STATUS;
                 }
             }
             break;

        default:
            break;
    }
    return;
}

/*******************************************************************************
 *  Function Name : HandleRtspPlayEventForBitband
 *  Description   : Helper function to handle the RTSP event EV_RTSP_PLAY_EX
 *                  for Bitband client.
 *                  Updates client state
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           USHORT status - Status for the event
 *                           void *payload - Payload for the event
 *                           ULONG rtsp_session_handle - Session handle to identify the RTSP session.
 *                   Input/Output :ULONG *event_to send - Updates the VCAL event_to_send based
 *                                                  on the stream scale
 *
 *  Changes         : VCAL client state
 *  Returns          : None.
 * CQ 892889
 ******************************************************************************/
static void HandleRtspPlayEventForBitband(NDS_VCAL_SESSION *vcal_session, USHORT status,
                                          ULONG rtsp_session_handle, ULONG *event_to_send)
{
    LONG current_scale[2] = {0};

    VCAL_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "HandleRtspPlayEventForBitband()"," Entered status = %u",status));

    switch(vcal_session->client_state)
    {
        case STOP_STATE:
            /* Change the STATE only if PLAY succeeds */
            if(OK == status)
            {
                vcal_session->client_state = PLAY_STATE;
                *event_to_send = VCAL_EV_START_PLAY_STATUS;
            }
            break;

        case BOS_STATE:
            vcal_session->client_state = PLAY_STATE;
            *event_to_send = VCAL_EV_SET_PLAY_POSITION_STATUS;
            break;

        case PAUSE_STATE:
        case PLAY_STATE:
        case FF_STATE:
        case REWIND_STATE:
            if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
            {
                if(current_scale[0] == 1)
                {
                    vcal_session->client_state = PLAY_STATE;
                    *event_to_send = VCAL_EV_CONTINUE_STATUS;
                }
                else if(current_scale[0] > 0)
                {
                    vcal_session->client_state = FF_STATE;
                    *event_to_send = VCAL_EV_FAST_FORWARD_STATUS;
                }
                else if(current_scale[0] < 0)
                {
                    vcal_session->client_state = REWIND_STATE;
                    *event_to_send = VCAL_EV_FAST_BACKWARD_STATUS;
                }
            }
            break;
          case EOS_STATE:
            if(OK == RTSPGetSessionInformation(rtsp_session_handle, RTSP_SCALE, (void *)current_scale))
            {
                if(current_scale[0] == 1)
                {
                    vcal_session->client_state = PLAY_STATE;
                    *event_to_send = VCAL_EV_SET_PLAY_POSITION_STATUS;
                }
                else if(current_scale[0] < 0)
                {
                    vcal_session->client_state = REWIND_STATE;
                    *event_to_send = VCAL_EV_FAST_BACKWARD_STATUS;
                }
            }
            break;
        default:
            break;
    }
    return;
}
/*******************************************************************************
 *  Function Name : HandleRtspAnnounceEvent
 *  Description   : Checks whether an Announce event is received and notifies the same
 *                  to player
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           ULONG event : RTSP event
 *                           USHORT status
 *
 *  Changes         :
 *  Returns          : None.
 * CQ 892889
 ******************************************************************************/
static void HandleRtspAnnounceEvent(NDS_VCAL_SESSION *vcal_session, ULONG event, USHORT status)
{

    USHORT player_error_code = 0;
    UBYTE extended_error_code = 0;

    CheckAndConvertAnnounceEventToPlayerError(vcal_session, event, &player_error_code);

    if(0 != player_error_code)
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "HandleRtspAnnounceEvent()"," event = %lu player_error_code = %d",event,player_error_code));

        PlayerReportLastErrorToDiag(player_error_code);

        /* A notification will be sent to APP about announce error and it is expected that
           the APP closes the session. */
        if(vcal_session->callback != NULL)
        {

            vcal_session->callback(vcal_session->client_handle,
                                   VCAL_EV_SERVER_ANNOUNCE,
                                   NULL,
                                   0,
                                   status,
                                   player_error_code,
                                   extended_error_code,
                                   vcal_session->callback_tag);
         }
    }

    return;
}

/*******************************************************************************
 *  Function Name : MapSRMRtspErrorToPlayerError
 *  Description      : Maps SRM RTSP error to player error corresponding to VOD clients which will be reported to application/engine
 *                      Called by the SrmRtspCallback.
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
                                       USHORT status
 *                  Output:UHORT* player_error_code
 *                     UBYTE* extended_error_code
 *
 *  Changes         :
 *  Returns          : None.
 *
 ******************************************************************************/

static void MapSRMRtspErrorToPlayerError(NDS_VCAL_SESSION *vcal_session, USHORT status, USHORT* player_error_code, UBYTE* extended_error_code)
{
    if( vcal_session->client_type == HUAWEI_VOD_CLIENT )
    {
        /* This will map Huawei Rtsp error to Player error */
        MapHuaweiRtspErrorToPlayerError(status, player_error_code, extended_error_code);
    }
    else
    {
        /* For all other VOD clients we use below mapping to Player error */
        MapGeneralRtspErrorToPlayerError(status, player_error_code, extended_error_code);
    }
}
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
/*******************************************************************************
 *  Function Name : HandleHttpHeartbeats
 *  Description   : Helper function to handle HTTP heartbeats.
 *                  Calls RUN or STop Heartbeat daemon based on the Heart-beat type and reason
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           ACS_START_HEARTBEAT_TYPE hwei_start_hb_type - Heartbeat type
 *                           HEARTBEAT_REASON hwei_hb_reason - Hearteat reason
 *                   Output: None
 *
 *  Changes         :
 *  Returns          : None.
 * CQ 892889
 ******************************************************************************/

static void HandleHttpHeartbeats(NDS_VCAL_SESSION *vcal_session,ACS_START_HEARTBEAT_TYPE hwei_start_hb_type,
                                 HEARTBEAT_REASON hwei_hb_reason)
{

    ACS_RUN_HEARTBEAT_DAEMON_PARAMS params;
    STATUS ret_status = NOT_OK;

    memset((void *)&params, 0 , sizeof(params));

    /* If acs was initialized and Playout has either started /failed to start
       then we send the respective heart-beat here */
    if(TRUE == vcal_session->session.session_params.is_acs_initialized)
    {
        /* Check whether we need to call the RunDaemon or the StopDaemon */
        if((hwei_hb_reason >= ACS_PLAYOUT_END_REASON_EOF) &&
           (hwei_hb_reason <= ACS_PLAYOUT_END_REASON_ABNORMAL_TERMINATION))
        {
            ACS_StopHeartbeatDaemon(hwei_hb_reason);
        }
        /* Else If the heartbeat reason is successfull condition we call run heart-beat daemon */
        else if((hwei_start_hb_type != ACS_START_HEARTBEAT_TYPE_INVALID) &&
                (hwei_hb_reason != ACS_HEARTBEAT_REASON_INVALID))
        {
            if(OK == CMIMemoryLock(vcal_session->session.session_params.http_cookie_tag, (void *)&params.session_id_cookie))
            {
                if(OK == CMIMemoryLock(vcal_session->session.session_params.heart_beat_url_tag, (void *)&params.heartbeat_url))
                {
                    params.heartbeat_interval_in_ms = vcal_session->session.session_params.service_heartbeat_interval;
                    params.hb_type = hwei_start_hb_type;
                    params.reason = hwei_hb_reason;
                    params.status_cb = AcsHeartbeatDaemonVcalCallback;
                    params.tag = vcal_session;

                    ret_status  = ACS_RunHeartbeatDaemon(&params);

                    CMIMemoryUnlock(vcal_session->session.session_params.heart_beat_url_tag);

                    VCAL_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "HandleHttpHeartbeats()",
                              "ACS_RunHeartbeatDaemon returns status = %d",ret_status));
                }
                else
                {
                    VCAL_MSG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              "HandleHttpHeartbeats()",
                              "CMI Lock Failed for HTTP heartbeat URL tag"));
                }
                CMIMemoryUnlock(vcal_session->session.session_params.http_cookie_tag);
            }
            else
            {
                VCAL_MSG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "HandleHttpHeartbeats()",
                          "CMI Lock Failed for HTTP cookie tag"));
            }
        }
    }
    else
    {
       /*  If It comes here but that means ACS is not yet initialized so we save the heart-beat type and reason
           here which will be used in AcsInitializationVcalCallback once ACS is successfully initialized */

        vcal_session->session.session_params.last_hwei_hb_reason = hwei_hb_reason;
        vcal_session->session.session_params.last_hwei_start_hb_type = hwei_start_hb_type;
    }
    return;
}
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */

/*******************************************************************************
 *
 *  Function Name : MapGeneralRtspErrorToPlayerError
 *  Description      : Maps KBW,GET, Aster specific RTSP error to player error which will be reported to application/engine
 *                  Called by the SrmRtspCallback.
 *
 *
 *  Parameters  : Input :  USHORT status
 *                Output: USHORT* player_error_code
 *                          UBYTE* extended error code
 *
 *  Changes         :
 *  Returns         : None.
 *
 ******************************************************************************/
static void MapGeneralRtspErrorToPlayerError(USHORT status,USHORT *player_error_code,UBYTE *extended_error_code)
{
#ifdef OCT_USED
    OCT_SERVER_STATE server_status = OCT_SERVER_DOWN;
#endif

    switch(status)
    {
        case RTSP_ERR_CONNECTION_FAILED:
            *player_error_code = IP_PLAYER_SRM_NOT_AVAILABLE;
            *extended_error_code = 0;
#ifdef OCT_USED
            server_status = OCT_SERVER_DOWN;
            DVBSI_UpdateServerAccessInfo(SRM_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&server_status, NULL);
#endif
            break;
       case RTSP_ERR_SGW_PROXY_CONNECTION_FAILED:
            *player_error_code = IP_PLAYER_SGW_CONNECT_ERROR;
            *extended_error_code = 0;
#ifdef OCT_USED
            server_status = OCT_SERVER_DOWN;
            DVBSI_UpdateServerAccessInfo(SCGW_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&server_status, NULL);
#endif
            break;
        case RTSP_ERR_MESSAGE_SENDING_FAILED:
            *player_error_code = IP_PLAYER_SRM_REQUEST_TIMED_OUT;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_SERVER_ERROR:
            /* Unknown server Error */
            *player_error_code = IP_PLAYER_SRM_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_AUTHORIZATION_FAILED:
            *player_error_code=IP_PLAYER_SGW_AUTHORISATION_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_NO_BANDWIDH:
            *player_error_code=IP_PLAYER_SRM_NO_BANDWIDTH_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_ASSET:
            *player_error_code=IP_PLAYER_SRM_INVALID_ASSET_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_SERVICE_GROUP:
            *player_error_code=IP_PLAYER_SRM_INVALID_SGP_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PROXY_REQUEST_TIMED_OUT:
            *player_error_code = IP_PLAYER_SGW_REQUEST_TIMED_OUT;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PROXY_NAME_RES_FAILED:
            *player_error_code = IP_PLAYER_SGW_NAME_RESOLUTION_FAILED;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PROXY_UNKNOWN:
            *player_error_code = IP_PLAYER_SGW_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_SERVER_NAME_RES_FAILED:
            *player_error_code = IP_PLAYER_SRM_NAME_RESOLUTION_FAILED;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_SRM_AUTHORIZATION_FAIL:
            *player_error_code=IP_PLAYER_SRM_AUHORISATION_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PRECONDITION_FAILURE:
            *player_error_code=IP_PLAYER_SRM_PRECONDITION_FAILURE;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PARAM_ERROR:
            *player_error_code=IP_PLAYER_SRM_PARAM_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_SESSION:
            *player_error_code=IP_PLAYER_SRM_INVALID_SESSION;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_REQUEST:
            *player_error_code=IP_PLAYER_SRM_INVALID_REQUEST;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_REQ_TIMED_OUT:/* present only in vodcallBack */
            *player_error_code = IP_PLAYER_SRM_REQUEST_TIMED_OUT;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PAYMENT_REQUIRED:
            *player_error_code=IP_PLAYER_SRM_PAYMENT_REQUIRED;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_NOT_SUPPORTED:
            *player_error_code=IP_PLAYER_SRM_NOT_SUPPORTED;
            *extended_error_code = 0;
            break;
/* ULive01712034 */
        case RTSP_CLIENT_ERR_ASSET_NOT_FOUND:
            *player_error_code = IP_PLAYER_SRM_ASSET_NOT_FOUND;
            *extended_error_code = 0;
            break;
        case RTSP_CLIENT_ERR_PARAM_NOT_UNDERSTOOD:
            *player_error_code = IP_PLAYER_SRM_PARAM_NOT_UNDERSTOOD;
            *extended_error_code = 0;
            break;
        case RTSP_CLIENT_ERR_INVALID_SESSION:
            *player_error_code = IP_PLAYER_SRM_INVALID_CLIENT_SESSION;
            *extended_error_code = 0;
            break;
        case RTSP_CLIENT_ERR_INVALID_METHOD:
            *player_error_code = IP_PLAYER_SRM_INVALID_METHOD;
            *extended_error_code = 0;
            break;
        case RTSP_CLIENT_ERR_UNSUPPORTED_TRANSPORT:
            *player_error_code = IP_PLAYER_SRM_UNSUPPORTED_TRANSPORT;
            *extended_error_code = 0;
            break;
        case RTSP_SERVER_ERR_INTERNAL_ERROR:
            *player_error_code = IP_PLAYER_SRM_SERVER_INTERNAL_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_SERVER_ERR_VERSION_NOT_SUPPORTED:
            *player_error_code = IP_PLAYER_SRM_VERSION_NOT_SUPPORTED;
            *extended_error_code = 0;
            break;
        case RTSP_SERVER_ERR_SERVICE_UNAVAILABLE:
            *player_error_code = IP_PLAYER_SRM_SERVICE_UNAVAILABLE;
            *extended_error_code = 0;
            break;
        default:
            *player_error_code=IP_PLAYER_SRM_ERROR;
            *extended_error_code = 0;
            break;
    }

}

/*******************************************************************************
 *
 *  Function Name : MapHuaweiRtspErrorToPlayerError
 *  Description      : Maps Huawei specific RTSP error to player error which will be reported to application/engine
 *                  Called by the SrmRtspCallback.
 *
 *
 *  Parameters  : Input :  USHORT status
 *                Output: USHORT* player_error_code
 *                          UBYTE* extended error code
 *
 *  Changes         :
 *  Returns         : None.
 *
 ******************************************************************************/


static void MapHuaweiRtspErrorToPlayerError(USHORT status,USHORT *player_error_code,UBYTE *extended_error_code)
{
#ifdef OCT_USED
    OCT_SERVER_STATE server_status = OCT_SERVER_DOWN;
#endif

    switch(status)
    {
        case RTSP_ERR_CONNECTION_FAILED:
            *player_error_code = IP_PLAYER_SRV_REP_CONNECT_ERROR;
            *extended_error_code = 0;
#ifdef OCT_USED
            server_status = OCT_SERVER_DOWN;
            DVBSI_UpdateServerAccessInfo(SRM_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&server_status, NULL);
#endif
            break;
        case RTSP_ERR_MESSAGE_SENDING_FAILED:
            *player_error_code = IP_PLAYER_SOCKET_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_SERVER_ERROR:
            /* Unknown server Error */
            *player_error_code = IP_PLAYER_SRV_REP_UNKNOWN;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_NO_BANDWIDH:
            *player_error_code=IP_PLAYER_SRV_NO_BANDWIDTH_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_ASSET:
            *player_error_code=IP_PLAYER_SRV_INVALID_ASSET_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PROXY_UNKNOWN:
            *player_error_code = IP_PLAYER_SRV_PROXY_UNKNOWN_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_SERVER_NAME_RES_FAILED:
            *player_error_code = IP_PLAYER_SRV_NAME_RESOLUTION_FAILED;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PRECONDITION_FAILURE:
            *player_error_code=IP_PLAYER_SRV_PRECONDITION_FAILURE;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PARAM_ERROR:
            *player_error_code=IP_PLAYER_SRV_PARAM_ERROR;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_SESSION:
            *player_error_code=IP_PLAYER_SRV_INVALID_SESSION;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_INVALID_REQUEST:
            *player_error_code=IP_PLAYER_SRV_INVALID_REQUEST;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_REQ_TIMED_OUT:/* present only in vodcallBack */
            *player_error_code = IP_PLAYER_SRV_REP_TIMEOUT;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_PAYMENT_REQUIRED:
            *player_error_code=IP_PLAYER_SRV_PAYMENT_REQUIRED;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_NOT_SUPPORTED:
            *player_error_code=IP_PLAYER_SRV_NOT_SUPPORTED;
            *extended_error_code = 0;
            break;
        case RTSP_ERR_UNAUTHORIZED:
            *player_error_code=IP_PLAYER_SRV_UNAUTHORIZED;
            *extended_error_code = 0;
            break;
        default:
            *player_error_code=IP_PLAYER_SRV_REP_UNKNOWN;
            *extended_error_code = 0;
            break;
    }
}

#ifdef CORE_CONFIG_HTTP_HEARTBEAT
/*******************************************************************************
 *
 *  Function Name : MapRTSPErrorToHeartBeatReason
 *  Description   : This function maps the RTSP error to the respective HTTP Heart-beat reason
 *
 *  Parameters    : Input : status : RTSP return status
 *
 *  Changes       :
 *  Returns       :HEARTBEAT_REASON : The corresponding heart-beat reason.
 *
 ****************************************************************************/
static HEARTBEAT_REASON MapRTSPErrorToHeartBeatReason(USHORT status)
{
    HEARTBEAT_REASON hb_reason = ACS_HEARTBEAT_NO_REASON;

    /* This function has to be extended to map all the error codes in
       Huawei spec. but since RTSP doesn't supoort all the error codes as of now
       only these are used */
    switch(status)
    {
        case RTSP_ERR_NO_BANDWIDH:
             hb_reason = ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_INSUFFICIENT_SERVER_BANDWIDTH;
             break;
        case RTSP_ERR_INVALID_ASSET:
             hb_reason = ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_INVALID_ASSETS_FROM_SERVER;
             break;
        case RTSP_ERR_REDIRECT:
             hb_reason  = ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_REDIRECTION_FAILS;
             break;
        default :
             hb_reason = ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_RTSP_COMM_ERROR;
             break;
    }
    return hb_reason;
}
#endif /* CORE_CONFIG_HTTP_HEARTBEAT */
/*******************************************************************************
 *
 *  Function Name : CheckAndConvertAnnounceEventToPlayerError
 *  Description   : This function will check if the event passed is a valid
 *                  announce event and convert it to the player error code based on the vendor type.
 *
 *  Parameters    : Input :  NDS_VCAL_SESSION *vcal_session
 *                                    ULONG event
 *                  Output : USHORT *player_error_code
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/

static void CheckAndConvertAnnounceEventToPlayerError(NDS_VCAL_SESSION *vcal_session, ULONG event, USHORT *player_error_code)
{
    if(EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type)
    {
        MapKBWAnnounceEventToPlayerError(event, player_error_code);
    }
    else if (HUAWEI_VOD_CLIENT == vcal_session->client_type )
    {
        MapHuaweiAnnounceEventToPlayerError(event, player_error_code);
    }
    /* CQ899404 */
    else if (SEACHANGE_VOD_CLIENT == vcal_session->client_type)
    {
        MapSeachangeAnnounceEventToPlayerError(event, player_error_code);
    }
        
}

/*******************************************************************************
 *
 *  Function Name : MapKBWAnnounceEventToPlayerError
 *  Description   : This function will check if the event passed is a valid
 *                  announce event and convert it to the player error code
 *
 *  Parameters    : Input :  ULONG event
 *                         Output : USHORT *player_error_code
 *
 *  Changes      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void MapKBWAnnounceEventToPlayerError(ULONG event, USHORT *player_error_code)
{
    switch(event)
    {
        case EV_RTSP_DOWNSTREAM_FAILURE:
                *player_error_code=IP_PLAYER_SRM_DOWNSTREAM_FAILURE;
                break;

        case EV_RTSP_SESSION_TERMINATED:
                *player_error_code=IP_PLAYER_SRM_SESSION_TERMINATED;
                break;

        case EV_RTSP_SESSION_TERMINATED_HEART_BEAT_MISSED:
                *player_error_code=IP_PLAYER_SRM_SESSION_TERMINATED_HEART_BEAT_MISSED;
                break;

        case EV_RTSP_SESSION_TERMINATED_ASSET_DELETED:
                *player_error_code=IP_PLAYER_SRM_SESSION_TERMINATED_ASSET_DELETED;
                break;

        case EV_RTSP_SESSION_TERMINATED_RESOURCE_UNAVAILABLE:
                *player_error_code=IP_PLAYER_SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE;
                break;

        case EV_RTSP_CLIENT_SESSION_TERMINATED:
                *player_error_code=IP_PLAYER_SRM_CLIENT_SESSION_TERMINATED;
                break;

        case EV_RTSP_DATA_READ_ERROR:
                *player_error_code=IP_PLAYER_SRM_DATA_READ_ERROR;
                break;

        case EV_RTSP_SERVER_ISSUE:
                *player_error_code = IP_PLAYER_SRM_SERVER_ERROR;
                break;

        case EV_RTSP_SERVER_INTERNAL_ISSUE:
                *player_error_code = IP_PLAYER_SRM_SERVER_INTERNAL_ERROR;
                break;

        case EV_RTSP_BANDWIDTH_LIMIT_EXCEEDED:
                *player_error_code = IP_PLAYER_SRM_BANDWIDTH_LIMIT_EXCEEDED;
                break;

        case EV_RTSP_SESSION_IN_PROGRESS:
                *player_error_code = IP_PLAYER_SRM_SESSION_IN_PROGRESS;
                break;
        case EV_RTSP_TICKET_EXPIRED:
                *player_error_code=IP_PLAYER_SRM_TICKET_EXPIRED;
                break;
        case EV_RTSP_PLAYOUT_RESUMED:
                *player_error_code=IP_PLAYER_SRM_PLAYOUT_RESUMED;
                break;

        case EV_RTSP_STREAM_MARKER_MISMATCH:
                *player_error_code=IP_PLAYER_SRM_STREAM_MARKER_MISMATCH;
                break;
 /*below error codes are not standard */
        case EV_RTSP_ENCRYPTION_ENGINE_FAILURE:
                *player_error_code=IP_PLAYER_SRM_ENCRYPTION_ENGINE_FAILURE;
                break;

        case EV_RTSP_STREAM_BANDWIDTH_EXCEEDS:
                *player_error_code=IP_PLAYER_SRM_STREAM_BANDWIDTH_EXCEEDS;
                break;

        case EV_RTSP_DOWNSTREAM_DESTINATION_UNREACHABLE:
                *player_error_code=IP_PLAYER_SRM_DOWNSTREAM_DESTINATION_UNREACHABLE;
                break;

        case EV_COMPONENT_ENCRYPTION_FAILURE:
                *player_error_code=IP_PLAYER_SRM_COMPONENT_ENCRYPTION_FAILURE;
                break;

        case EV_RTSP_ECMG_SESSION_FAILURE:
                *player_error_code=IP_PLAYER_SRM_ECMG_SESSION_FAILURE;
                break;
        case EV_RTSP_PLAYOUT_STALLED:
                *player_error_code=IP_PLAYER_SRV_PLAYOUT_STALLED;
                break;
        default:
                *player_error_code = PLAYER_NO_ERROR;
                break;
    }
}
/*******************************************************************************
 *
 *  Function Name : MapHuaweiAnnounceEventToPlayerError
 *  Description   : This function will check if the event passed is a valid
 *                  announce event and convert it to the player error code
 *
 *  Parameters    : Input :  ULONG event
 *                         Output : USHORT *player_error_code
 *
 *  Changes      :
 *  Returns       : None.
 *
 ******************************************************************************/

static void MapHuaweiAnnounceEventToPlayerError(ULONG event, USHORT *player_error_code)
{
    switch(event)
    {
        case EV_RTSP_PLAYOUT_CANCELLED:
                *player_error_code=IP_PLAYER_SRV_PLAYOUT_CANCELLED;
                break;

        case EV_RTSP_PLAYOUT_STARTED:
                *player_error_code=IP_PLAYER_SRV_PLAYOUT_STARTED;
                break;

        case EV_RTSP_PLAYOUT_STALLED:
                *player_error_code=IP_PLAYER_SRV_PLAYOUT_STALLED;
                break;

        case EV_RTSP_PLAYOUT_RESUMED:
                *player_error_code=IP_PLAYER_SRV_PLAYOUT_RESUMED;
                break;

        case EV_RTSP_COMPULSORY_QUIT:
                *player_error_code=IP_PLAYER_SRV_COMPULSORY_QUIT;
                break;

        case EV_RTSP_LOCATE_AT_CURRENT_LIVE:
                *player_error_code=IP_PLAYER_SRV_LOCATE_AT_CURRENT_LIVE;
                break;

        case EV_RTSP_SERVICE_NOT_SUBSCRIBED:
                *player_error_code=IP_PLAYER_SRV_SERVICE_NOT_SUBSCRIBED;
                break;

        case EV_RTSP_SESSION_EXPIRED:
                *player_error_code=IP_PLAYER_SRV_SESSION_EXPIRED;
                break;

        case EV_RTSP_TICKET_EXPIRED:
                *player_error_code=IP_PLAYER_SRV_TICKET_EXPIRED;
                break;

        case EV_RTSP_BAD_FILE:
                *player_error_code=IP_PLAYER_SRV_BAD_FILE;
                break;

        case EV_RTSP_MISSING_FILE:
                *player_error_code=IP_PLAYER_SRV_MISSING_FILE;
                break;

        case EV_RTSP_INSUFFICIENT_MDS_BANDWIDTH:
                *player_error_code=IP_PLAYER_SRV_INSUFFICIENT_MDS_BANDWIDTH;
                break;

        case EV_RTSP_SERVER_RESOURCE_NOT_AVAILABLE:
                *player_error_code=IP_PLAYER_SRV_SERVER_RESOURCE_NOT_AVAILABLE;
                break;

        case EV_RTSP_DOWNSTREAM_FAILURE:
                *player_error_code=IP_PLAYER_SRV_DOWNSTREAM_FAILURE;
                break;

        case EV_RTSP_CLIENT_SESSION_TERMINATED:
                *player_error_code=IP_PLAYER_SRV_CLIENT_SESSION_TERMINATED;
                break;

        case EV_RTSP_SERVER_ISSUE:
                *player_error_code = IP_PLAYER_SRV_SERVER_ISSUE;
                break;

        case EV_RTSP_SERVER_UNKNOWN_ERROR:
                *player_error_code=IP_PLAYER_SRV_SERVER_UNKNOWN_ERROR;
                break;

        case EV_RTSP_SERVER_INTERNAL_ISSUE:
                *player_error_code = IP_PLAYER_SRV_SERVER_INTERNAL_ERROR;
                break;

        default:
                *player_error_code = PLAYER_NO_ERROR;
                break;
    }
}

/* CQ899404 */
/*******************************************************************************
 *
 *  Function Name : MapSeachangeAnnounceEventToPlayerError
 *  Description   : This function will check if the event passed is a valid
 *                  announce event and convert it to the player error code
 *
 *  Parameters    : Input :  ULONG event
 *                         Output : USHORT *player_error_code
 *
 *  Changes      :
 *  Returns       : None.
 *
 ******************************************************************************/

static void MapSeachangeAnnounceEventToPlayerError(ULONG event, USHORT *player_error_code)
{
    switch(event)
    {
        case EV_RTSP_CLIENT_SESSION_TERMINATED:
                *player_error_code=IP_PLAYER_SRV_CLIENT_SESSION_TERMINATED;
                break;

        default:
                *player_error_code = PLAYER_NO_ERROR;
                break;
    }
}
                

/*******************************************************************************
 *  Function Name : MapVODRtspErrorToPlayerError
 *  Description   : Maps VOD RTSP error to player error corresponding to VOD clients which will be reported to application/engine
 *                  Called by the VodServerRTSPCallback.
 *
 *
 *  Parameters     : Input : NDS_VCAL_SESSION vcal_session
 *                           USHORT status
 *                   Output:UHORT* player_error_code
 *                          UBYTE* extended_error_code
 *
 *  Changes        :
 *  Returns        : None.
 * CQ 892889 
 ******************************************************************************/

static void MapVODRtspErrorToPlayerError(NDS_VCAL_SESSION *vcal_session, USHORT status, USHORT* player_error_code, UBYTE* extended_error_code)
{

    *extended_error_code = 0;
    switch(status)
    {
        case RTSP_ERR_SERVER_ERROR:
            *player_error_code = IP_PLAYER_SRV_REP_UNKNOWN;
            break;

        case RTSP_ERR_URL_INVALID:
            *player_error_code = IP_PLAYER_SRV_REP_UNKNOWN;
            break;

        case RTSP_ERR_SOCKET_ERROR:
            *player_error_code = IP_PLAYER_SOCKET_ERROR;
            break;

        case RTSP_ERR_REQ_TIMED_OUT:
            *player_error_code = IP_PLAYER_SRV_REP_TIMEOUT;
            break;

        case RTSP_ERR_CONNECTION_FAILED:
            *player_error_code = IP_PLAYER_SRV_REP_CONNECT_ERROR;
            break;

        case RTSP_ERR_MESSAGE_SENDING_FAILED:
            *player_error_code = IP_PLAYER_SOCKET_ERROR;
            break;

       case RTSP_ERR_NO_BANDWIDH:
            *player_error_code = IP_PLAYER_SRV_NO_BANDWIDTH_ERROR;
            break;

        case RTSP_ERR_SERVER_NAME_RES_FAILED:
            *player_error_code = IP_PLAYER_SRV_NAME_RESOLUTION_FAILED;
            break;

        case RTSP_ERR_PRECONDITION_FAILURE:
            *player_error_code=IP_PLAYER_SRV_PRECONDITION_FAILURE;
            break;

        case RTSP_ERR_PARAM_ERROR:
            *player_error_code=IP_PLAYER_SRV_PARAM_ERROR;
            break;

        case RTSP_ERR_INVALID_SESSION:
            *player_error_code=IP_PLAYER_SRV_INVALID_SESSION;
            break;

        case RTSP_ERR_INVALID_REQUEST:
            *player_error_code=IP_PLAYER_SRV_INVALID_REQUEST;
            break;

        case RTSP_ERR_INVALID_RANGE:
            *player_error_code=IP_PLAYER_SRV_INVALID_RANGE;
            break;

        case RTSP_ERR_NOT_SUPPORTED:
            *player_error_code=IP_PLAYER_SRV_NOT_SUPPORTED;
            break;

        case RTSP_ERR_PAYMENT_REQUIRED:
            *player_error_code=IP_PLAYER_SRV_PAYMENT_REQUIRED;
            break;

        case RTSP_ERR_INVALID_ASSET:
            *player_error_code=IP_PLAYER_SRV_INVALID_ASSET_ERROR;
            break;

        case RTSP_ERR_PROXY_UNKNOWN:
            *player_error_code=IP_PLAYER_SRV_PROXY_UNKNOWN_ERROR;
            break;

        case RTSP_ERR_UNAUTHORIZED:
            *player_error_code=IP_PLAYER_SRV_UNAUTHORIZED;
            break;

/* ULive01712034 */     
        case RTSP_CLIENT_ERR_PARAM_NOT_UNDERSTOOD:
            *player_error_code = IP_PLAYER_SRV_PARAM_NOT_UNDERSTOOD;
            break;

        case RTSP_CLIENT_ERR_INVALID_SESSION:
            *player_error_code = IP_PLAYER_SRV_INVALID_CLIENT_SESSION;
            break;

        case RTSP_CLIENT_ERR_INVALID_METHOD:
            *player_error_code = IP_PLAYER_SRV_INVALID_METHOD;
            break;

        case RTSP_CLIENT_ERR_HEADER_INVALID_RANGE:
            *player_error_code = IP_PLAYER_SRV_HEADER_INVALID_RANGE;
            break;
            
        case RTSP_SERVER_ERR_INTERNAL_ERROR:
            *player_error_code = IP_PLAYER_SRV_SERVER_INTERNAL_ERROR;
            break;

        case RTSP_SERVER_ERR_VERSION_NOT_SUPPORTED:
            *player_error_code = IP_PLAYER_SRV_VERSION_NOT_SUPPORTED;
            break;

        case RTSP_SERVER_ERR_SERVICE_UNAVAILABLE:
            *player_error_code = IP_PLAYER_SRV_SERVICE_UNAVAILABLE;
            break;

        default:
            *player_error_code = IP_PLAYER_SRV_REP_UNKNOWN;
        break;
    }
    return;
}
/*******************************************************************************
 *
 *  Function Name : ReportDiagnosticParameter
 *  Description   : This function will set the VOD diagnostic parameters.
 *
 *
 *  Parameters    : Input : DIAGNOSTIC_TYPE diag_type
 *                          void *parameter
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
void ReportDiagnosticParameter(DIAGNOSTIC_TYPE diag_type, void *parameter)
{
    DIAGNOSTIC_PARAMETER diag_param = {{0}};
    STATUS status = NOT_OK;

    switch(diag_type)
    {
        case VOD_LAST_SRM_SESSION_STATUS:
        {
            NDS_VCAL_SESSION *vcal_session = (NDS_VCAL_SESSION *)parameter;
            USHORT rtsp_status = NOT_OK;
            ULONG srm_session_status = 0;

            if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                 || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type))
            {
                    rtsp_status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                            SERVER_ERROR_CODE,
                                                            (void *)&srm_session_status);
            }
            if(OK == rtsp_status)
            {
                diag_param.vod_last_srm_session_status = srm_session_status;
                status = OK;
            }
        }
        break;

        case VOD_LAST_SRM_SESSION_ID:
        {
            NDS_VCAL_SESSION *vcal_session = (NDS_VCAL_SESSION *)parameter;
            BYTE srm_session_id[SESSION_ID_LENGTH] = {0};
            USHORT rtsp_status = NOT_OK;

            if((TANDBERG_CABLE_VOD_CLIENT == vcal_session->client_type)
                || (TANDBERG_IP_VOD_CLIENT == vcal_session->client_type)
                 || (EVENTIS_CABLE_VOD_CLIENT == vcal_session->client_type))
            {
                        rtsp_status = RTSPGetSessionInformation(vcal_session->session.session_params.srm_rtsp_client_handle,
                                                        SESSION_ID,
                                                        (void *)srm_session_id);
            }

            if(OK == rtsp_status)
            {
                USHORT lengh_to_copy = 0;

                lengh_to_copy = (USHORT)strlen((char *)srm_session_id);
                if(lengh_to_copy > SESSION_ID_LENGTH-1)
                {
                    lengh_to_copy = SESSION_ID_LENGTH-1;
                }
                memset(diag_param.vod_last_srm_session_id, 0, SESSION_ID_LENGTH);
                memcpy(diag_param.vod_last_srm_session_id, srm_session_id, lengh_to_copy);

                status = OK;
            }
        }
        break;

        case VOD_LAST_CONTROL_SESSION_STATUS:
        {
            NDS_VCAL_SESSION *vcal_session = (NDS_VCAL_SESSION *)parameter;
            USHORT rtsp_status = NOT_OK;
            ULONG ctrl_session_status = 0;

            rtsp_status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                                    SERVER_ERROR_CODE,
                                                    (void *)&ctrl_session_status);
            if(OK == rtsp_status)
            {
                diag_param.vod_last_control_session_status = (USHORT)ctrl_session_status;
                status = OK;
            }
        }
        break;

        case VOD_LAST_CONTROL_SESSION_ID:
        {
            char *session_id = (char  *)parameter;
            USHORT lengh_to_copy = 0;

            lengh_to_copy = (USHORT)strlen(session_id);
            if(lengh_to_copy > SESSION_ID_LENGTH-1)
            {
                lengh_to_copy = SESSION_ID_LENGTH-1;
            }
            memset(diag_param.vod_last_control_session_id, 0, SESSION_ID_LENGTH);
            memcpy(diag_param.vod_last_control_session_id, session_id, lengh_to_copy);
            status = OK;
        }
        break;

        case VOD_START_OF_LAST_SESSION_DATE_AND_TIME:
        {
            GetUtcNdsCurrentTime(&diag_param.vod_start_of_last_session_data_and_time);
            status = OK;
        }
        break;

        case VOD_END_OF_LAST_SESSION_DATE_AND_TIME:
        {
            GetUtcNdsCurrentTime(&diag_param.vod_end_of_last_session_data_and_time);
            status = OK;
        }
        break;

        case VOD_SESSION_FAILURES_COUNT:
        {
            status = OK;
        }
        break;

        case VOD_LAST_MODULATION_TYPE:
        {
            if(parameter != NULL)
            {
                diag_param.vod_last_modulation_type = *((UBYTE *) parameter);
                status = OK;
            }
        }
        break;

        case VOD_LAST_FREQUENCY:
        {
            if(parameter != NULL)
            {
                diag_param.vod_last_frequency = *((ULONG *) parameter);
                status = OK;
            }
        }
        break;

        case VOD_LAST_SYMBOL_RATE:
        {
            if(parameter != NULL)
            {
                diag_param.vod_last_symbol_rate = *((ULONG *) parameter);
                status = OK;
            }
        }
        break;

        case VOD_LAST_TS_ID:
        {
            if(parameter != NULL)
            {
                diag_param.vod_last_ts_id = *((USHORT *) parameter);
                status = OK;
            }
        }
        break;

        case VOD_LAST_SERVICE_ID:
        {
            if(parameter != NULL)
            {
                diag_param.vod_last_service_id = *((USHORT *) parameter);
                status = OK;
            }
        }
        break;

        /*ULive01128936 */
        case VOD_SERVER_IP_ADDRESS:
         {
             if(parameter != NULL)
             {  
                char temp_addr[MAX_IP_ADDR_STR_LEN] ;
                memset(temp_addr,0,MAX_IP_ADDR_STR_LEN) ;
                strncpy(temp_addr,(char*) parameter+RTSP_PROTOCOL_LEN, MAX_IP_ADDR_STR_LEN-1) ; /* 7 bytes added, to skip the "rtsp://" part */
                strtok(temp_addr,":/?") ;
                diag_param.ip_address.address.IPv4_Address = inet_addr(temp_addr) ;
                diag_param.ip_address.type = IPV4_ADDRESS_TYPE ;
                status = OK;
             }
         }
         break;
        default:
        break;
    }

    if(OK == status)
    {
        SetDiagnosticParameter(diag_type, &diag_param);
    }

}

/*******************************************************************************
 *
 *  Function Name : VCALGetError
 *  Description   : NOT Implemented.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                  Output: USHORT *play_error_code
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALGetError(ULONG client_handle, USHORT *play_error_code)
{
    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : VCALPendOnBufferThreshold
 *  Description   : Not Implemented.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          etc...
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALPendOnBufferThreshold(ULONG client_handle,
                                 ULONG buffer_threshold_in_bytes,
                                 BOOLEAN check_eos_bos,
                                 USHORT *player_error_code,
                                 UBYTE *extended_error_info,
                                 ULONG time_out)
{
    /* Not required */
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VCALPendOnState
 *  Description   : Not Implemented.
 *
 *  Parameters    : Input : ULONG *client_handle
 *                          etc...
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
STATUS VCALPendOnState(ULONG client_handle,
                       VCAL_CLIENT_STATE state_to_wait_for,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       ULONG time_out)
{
    /* Will be implemented when required */
    return OK;
}

/* ULive01712034 */
/*******************************************************************************
 *
 *  Function Name : SetServerErrorCodeInDiag
 *  Description   : Set RTSP error code in diag to INVALID
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void SetServerErrorCodeInDiag(ULONG server_error_code)
{
    NDS_TIME error_time = {0};
    DIAG_ERROR_INFO error_info = {0};
    DIAG_ERROR_TYPE error_type = UNKNOWN_ERROR_TYPE;

    error_type = RTSP_GENERAL;
    error_info.error_code = server_error_code;
    
    if(GetUtcNdsCurrentTime(&error_time) == OK)
    {
        error_info.error_time = error_time;
        (void)StoreDiagErrorInfo((DIAG_ERROR_TYPE)error_type, &error_info, 1);
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 " SetServerErrorCodeInDiag ","GetUtcNdsCurrentTime() returns ERROR"));
    }
}

static USHORT GetServerErrorCode(void *parameter, ULONG *server_error_code)
{
    NDS_VCAL_SESSION *vcal_session = (NDS_VCAL_SESSION *)parameter;
    USHORT rtsp_status = NOT_OK;
    
    rtsp_status = RTSPGetSessionInformation(vcal_session->vod_server_rtsp_client_handle,
                                            SERVER_ERROR_CODE,
                                            (void *)server_error_code);

    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "RTSPGetSessionInformation() status = %u, Server(RTSP) Error code = %u",
              rtsp_status, *server_error_code));

    return rtsp_status;
}

static BOOLEAN IsServerError(USHORT player_error_code)
{
    BOOLEAN is_server_error = FALSE;
    
    switch(player_error_code)
    {
        /* Errors from SRM */
        case IP_PLAYER_SRM_ASSET_NOT_FOUND: /* 404 */
        case IP_PLAYER_SRM_PARAM_NOT_UNDERSTOOD: /* 451 */
        case IP_PLAYER_SRM_NO_BANDWIDTH_ERROR: /* 453 */
        case IP_PLAYER_SRM_INVALID_CLIENT_SESSION: /* 454 */
        case IP_PLAYER_SRM_INVALID_METHOD: /* 455 */
        case IP_PLAYER_SRM_UNSUPPORTED_TRANSPORT: /* 461 */
        case IP_PLAYER_SRM_SERVER_INTERNAL_ERROR: /* 500 */
        case IP_PLAYER_SRM_SERVICE_UNAVAILABLE: /* 503 */
        case IP_PLAYER_SRM_VERSION_NOT_SUPPORTED: /* 505 */

        /* Errors from VOD server */
        case IP_PLAYER_SRV_PARAM_NOT_UNDERSTOOD: /* 451 */
        case IP_PLAYER_SRV_NO_BANDWIDTH_ERROR: /* 453 */
        case IP_PLAYER_SRV_INVALID_CLIENT_SESSION: /* 454 */
        case IP_PLAYER_SRV_INVALID_METHOD: /* 455 */
        case IP_PLAYER_SRV_HEADER_INVALID_RANGE: /* 457 */
        case IP_PLAYER_SRV_SERVER_INTERNAL_ERROR: /* 500 */
        case IP_PLAYER_SRV_SERVICE_UNAVAILABLE: /* 503 */
        case IP_PLAYER_SRV_VERSION_NOT_SUPPORTED: /* 505 */
            is_server_error = TRUE ;
            break;
    }

    return is_server_error;
}

#endif


