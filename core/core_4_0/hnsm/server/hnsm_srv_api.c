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

/* System includes */
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* XTV includes */
#include "xtvtypes.h"

#include "uplayer.h"

#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"


/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

/* Component Includes */
#include "coredbg.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include"hnsm_xml_util.h"
#include"hnsm_srv_list.h"
#include"hnsm_srv.h"
#include"hnsm_log.h"


/****************************************************************************
*
*  Function Name:  XMW_HNSMS_NotifyTransportState
*  Description   :    Unified Player plugin notifies the change in player state through this API.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_STATUS XMW_HNSMS_NotifyTransportState (_in_ HNSMS_SESSION_HANDLE SessionHandle,
    _in_ HNSMS_TRANSPORT_STATE TransportState)
{
    HNSM_STATUS status = HNSM_STATUS_ERROR;
    HNSMS_SESSION_PLAYER_EVENT_PAYLOAD ev_payload = {0};

    HNSM_DECLARE_FUNCTION("XMW_HNSMS_NotifyTransportState");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," SessionHandle [%d]   TransportState [%d]", SessionHandle, TransportState));

    if ((SessionHandle != HNSMS_SESSION_HANDLE_ILLEGAL) &&
        ((TransportState > HNSMS_TRANSPORT_STATE_UNDEF)
         && (TransportState < HNSMS_TRANSPORT_STATE_LAST)))
    {
        ev_payload.jobType = HNSM_JOB_STREAM_LIVE_TO_HTTP;
        ev_payload.session_handle = SessionHandle;
        ev_payload.state = TransportState;
        ev_payload.speed = 1000;   /*Need to check*/

        if(HNSM_INT_STATUS_ASYNC == HNSM_SendMessage((HNSM_EVENT)EV_HNSMS_SRV_MSG_TYPE_PLAYER,
                                    &ev_payload, sizeof(HNSMS_SESSION_PLAYER_EVENT_PAYLOAD)))
        {
            status= HNSM_STATUS_SUCCESS;
        }
    }
    else
    {
        status = HNSM_STATUS_PARAMETER_ERROR;
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Input Params Error!!!!!!!!!!"));
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO," XMW_HNSMS_NotifyTransportState return status [%d]", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

HNSM_STATUS XMW_HNSMS_NotifyRBStatus (_in_ HNSMS_SESSION_HANDLE SessionHandle,
    _in_ HNSMS_RB_STATUS RBStatus)
{
    HNSM_STATUS status = HNSM_STATUS_ERROR;
    HNSMS_SESSION_NOTIFY_RB_STATUS_PAYLOAD payload = {0};

    HNSM_DECLARE_FUNCTION("XMW_HNSMS_NotifyRBStatus");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," SessionHandle [%d]   RBStatus [%d]", SessionHandle, RBStatus));

    if ((SessionHandle != HNSMS_SESSION_HANDLE_ILLEGAL) &&
        ((RBStatus > HNSMS_RB_STATUS_UNDEF)
         && (RBStatus < HNSMS_RB_STATUS_LAST)))
    {
        payload.session_handle = SessionHandle;
        payload.jobType = HNSM_JOB_STREAM_LIVE_TO_HTTP;
        payload.rb_status = RBStatus;

        if(HNSM_INT_STATUS_ASYNC == HNSM_SendMessage((HNSM_EVENT)EV_HNSMS_SRV_MSG_TYPE_NOTIFY_RB_STATUS,
                                    &payload, sizeof(payload)))
        {
            status= HNSM_STATUS_SUCCESS;
        }
    }
    else
    {
        status = HNSM_STATUS_PARAMETER_ERROR;
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Input Params Error!!!!!!!!!!"));
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO," XMW_HNSMS_NotifyTransportState return status [%d]", status));
    HNSM_LOG_FN_EXIT();
    return status;
}


