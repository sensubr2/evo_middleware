/*

    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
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

#include "coredbg.h"

    /* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_log.h"
#include "hnsm_srv_session.h"

/*
*  ! static function
*/
static void HNSMS_UtilTimeOut_Callback(_HNSM_IN_ SYSTEMALARM_ALARM_HANDLE handle, _HNSM_IN_ uint32_t data);

/****************************************************************************
*
*  Function Name:  HNSMS_UtilTimeOut_setAlarm
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_UtilTimeOut_setAlarm(_HNSM_IN_ HNSMS_Session *pSession, _HNSM_IN_ LONG timeout)
{
    SYSTEMALARM_ALARM_INFO alarm_info;
    SYSTEM_STATUS   status = SYSTEMALARM_STATUS_FAILED;

    /*For PCLint; status not accessed*/
    status = status;

    HNSM_DECLARE_FUNCTION(("HNSMS_UtilTimeOut_setAlarm"));

    HNSMS_UtilTimeOut_CancelAlarm(pSession);

    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.user_data    = (uint32_t)pSession->SessionHandle;
    alarm_info.alarm_data.rel_info.callback     = HNSMS_UtilTimeOut_Callback;
    alarm_info.alarm_data.rel_info.timeout      = (timeout * 1000u); /*convert from seconds to mili*/
    alarm_info.alarm_data.rel_info.is_repeating = false;

    status = SYSTEMALARM_Set(&alarm_info, &(pSession->timeOutAlarmHdl));
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "session handle [%d] timeout [%d] status [%d] timeOutAlarmHdl [%d]",
                   pSession->SessionHandle,
                   timeout,
                   status,
                   pSession->timeOutAlarmHdl));
}

/****************************************************************************
*
*  Function Name:  HNSMS_UtilTimeOut_CancelAlarm
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_UtilTimeOut_CancelAlarm(_HNSM_IN_ HNSMS_Session* pSession)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_FAILED;

    HNSM_DECLARE_FUNCTION(("HNSMS_UtilTimeOut_CancelAlarm"));

    /*For PCLint; status not accessed*/
    status = status;

    if (pSession->timeOutAlarmHdl != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        status = SYSTEMALARM_Cancel(pSession->timeOutAlarmHdl);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "connectonID [%d] sessionhandle [%d] timeOutAlarmHdl [%d] status [%d]",
                    pSession->ConnectionID,
                    pSession->SessionHandle,
                    pSession->timeOutAlarmHdl,
                    status));

    pSession->timeOutAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
}

/****************************************************************************
*
*  Function Name:  HNSMS_Util_SetErrorCode
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_Util_SetErrorCode(_HNSM_IN_ E_HNSM_UPNP_ERROR upnp_error,
                                                            _HNSM_OUT_ LONG *error_code,
                                                            _HNSM_OUT_ BYTE **error_text)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_Util_SetErrorCode"));
    HNSM_LOG_FN_ENTRY();
    if((upnp_error > E_HNSM_UPNP_ERROR_UNDEF) && (upnp_error < E_HNSM_UPNP_ERROR_LAST))
    {
        switch (upnp_error)
        {
            case E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR:
                *error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                *error_text = (BYTE *)"Internal Server Error";
                break;
            case E_HNSM_UPNP_ERROR_502_TIMEOUT_ERROR:
                *error_code = SSM_UPNP_SOAP_E_ACTION_TIMEOUT;
                *error_text = (BYTE *)"Server Timeout Error";
                break;
            case E_HNSM_UPNP_ERROR_CM_706_INVALID_CONNECTION_REFERENCE:
                *error_code = 706;
                *error_text = (BYTE *)"Invalid connection reference";
                break;
            case E_HNSM_UPNP_ERROR_CM_708_CONNECTION_TABLE_OVERFLOW:
                *error_code = 708;
                *error_text = (BYTE *)"Connection Table overflow";
                break;
            case E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE:
                *error_code = 718;
                *error_text = (BYTE *)"Invalid InstanceID";
                break;
            case E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE:
                *error_code = 701;
                *error_text = (BYTE *)"Transition not available";
                break;
            case E_HNSM_UPNP_ERROR_AVT_721_SERVICE_NOT_SUBSCRIBED:
                *error_code = 721;
                *error_text = (BYTE *)"Service not subscribed";
            break;
            case E_HNSM_UPNP_ERROR_CM_710_MGW_MAX_CONNECTIONS_REACHED:
                *error_code = 710;
                *error_text = (BYTE *)"MGW MAX Connections Reached";
                break;
            case E_HNSM_UPNP_ERROR_UNDEF:
            case E_HNSM_UPNP_ERROR_LAST:
                break;
        }
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "upnp_error [%d] error_code [%d] error_text [%s]",
                    upnp_error,
                    *error_code,
                    *error_text));
    HNSM_LOG_FN_EXIT();
}

/*
 * notify - if true, and if state has changed form previous value, send notification of change
 */
/****************************************************************************
*
*  Function Name:  HNSMS_Util_SetTransportState
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_Util_SetTransportState(_HNSM_IN_ HNSMS_Session *session,
                                  _HNSM_IN_ E_HNSM_XML_TRANSPORT_STATE transport_state,
                                  _HNSM_IN_ bool notify)
{
    HNSM_XML_VariableState state_variable;

    /* if the new state is changed relative to the current state
       (and if notifications were requested), notify about it */
    if (session->hnsms_xml_transport_state != transport_state)
    {
        HNSMS_UpdateTransportState(session, transport_state);

        if (notify)
        {
            state_variable.variable_type = E_HNSM_XML_VariableType_AVT_TransportState;
            state_variable.InstanceID = session->AVTransportID;
            state_variable.specific.transportState = transport_state;

            HNSMS_NotifyStateVariable(&state_variable,1U);
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_UtilTimeOut_Callback
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_UtilTimeOut_Callback(_HNSM_IN_ SYSTEMALARM_ALARM_HANDLE handle,
                                       _HNSM_IN_ uint32_t data)
{
    HNSM_SRV_MSG_TIMEOUT_PAYLOAD payload;

    HNSM_DECLARE_FUNCTION(("HNSMS_UtilTimeOut_Callback"));

    payload.user_data = data;
    payload.timeoutHdl = handle;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSM session handle [%d] timeoutHdl [%d]",
                    payload.user_data,
                    payload.timeoutHdl));

    /* notify the module timer arrived  */
    HNSM_SendMessage((HNSM_EVENT)EV_HNSMS_SRV_MSG_TYPE_TIMEOUT,
                     &payload,
                     sizeof(HNSM_SRV_MSG_TIMEOUT_PAYLOAD));

    HNSM_LOG_FN_EXIT();
}


/****************************************************************************
*
*  Function Name:  HNSMS_NotifyTransportStateStoppedWithError
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
 void HNSMS_NotifyTransportStateStoppedWithError(_HNSM_IN_ const HNSMS_Session *session,
                                                               _HNSM_IN_ HNSM_INT_STATUS transportStatus)
{
    HNSM_XML_VariableState state_variable[MAX_STATE_VARIABLES_NOTIFIED];
    USHORT n_variables = 0U;

    /* set transport status */
    state_variable[n_variables].InstanceID = session->AVTransportID;
    state_variable[n_variables].variable_type = E_HNSM_XML_VariableType_AVT_TransportStatus;
    state_variable[n_variables].specific.transportStatus = transportStatus;
    n_variables++;


    /* set transport state */
    state_variable[n_variables].InstanceID = session->AVTransportID;
    state_variable[n_variables].variable_type = E_HNSM_XML_VariableType_AVT_TransportState;
    state_variable[n_variables].specific.transportState = E_HNSM_XML_TRANSPORT_STATE_STOPPED;
    n_variables++;

    HNSMS_NotifyStateVariable(state_variable,n_variables);
}

