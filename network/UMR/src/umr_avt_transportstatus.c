/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Audeo Video Transport Service (AVT)
*  File Name         : umr_avt_transportstatus.c
*  Author            : Suresh Gani
*  Originated        :
*
*  Description       : This contains the functions which find and alter the
                        priority of the TransportStatus messages.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
/* General includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"
#include "tv_core.h"

#include "apitype.h"
#include "api_upnp.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "coredbg.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "semaphore.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"

#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

#include "umr.h"
#include "umr_avt.h"
#include "umr_xml_util.h"
#include "upnp_mgr.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

/* TransportStatus Errors Priorities according to STB behaviour */
#define PRIO_INVALID            (0u)
#define PRIO_OK                 (1u) /* OK */
#define PRIO_PIN_REQUIRED       (2u) /* ERROR_PIN_REQUIRED */
#define PRIO_CONTENT_EXPIRED    (3u) /* ERROR_CONTENT_EXPIRED */
#define PRIO_CA_CONDITION       (4u) /* ERROR_CA */
#define PRIO_NO_SIGNAL          (5u) /* ERROR_NO_SIGNAL */

/* This holds the current TransportStatus Priority which is already set */
static ULONG f_current_TransportStatus = PRIO_INVALID;

/* AVT Service handle */
extern SSM_UPNP_ServiceHdl g_avt_service_handle;

/* CQ: 01504902 */
const char *f_avt_play_started_state_vars[]     = { "TransportPlaySpeed",
                                                    "TransportState",
                                                    "CurrentTrackURI",
                                                    "AVTransportURI",
                                                    "CurrentTransportActions",
                                                    "TransportStatus"
                                                  };

const char  *f_avt_sig_state_state_vars[] =    { "TransportState",
                                                  "CurrentTransportActions",
                                                  "TransportStatus"
                                                };

const char  *f_avt_content_expired_state_vars[] = { "TransportState",
                                                    "CurrentTransportActions",
                                                    "CurrentTrackURI",
                                                    "AVTransportURI",
                                                    "TransportStatus"};

const char  *f_avt_sys_err_occured_state_vars[]   = { "CurrentTransportActions",
                                                      "TransportState",
                                                      "CurrentTrackURI",
                                                      "AVTransportURI",
                                                      "TransportStatus"
                                                    };

/*******************************************************************************
*  Function     : GetUpdatePriority
*
*  Description  : This function maps UpdateType to TransportStatus priority
*
*  Parameters   : UpdateType, Update type which decides the TransportStatus priority
*  return       : Priority value
*******************************************************************************/
static ULONG GetUpdatePriority(ULONG UpdateType)
{
    ULONG prio = PRIO_INVALID; /* invalid Prio: default not to update */

    switch(UpdateType)
    {
        case UPDATE_TYPE_LOCKED:
        case UPDATE_TYPE_PIN_CLEAR:
        case UPDATE_TYPE_PIN_CORRECT:
        case UPDATE_TYPE_PLAY_STARTED:
            /* OK */
            prio = PRIO_OK;
        break;

        case UPDATE_TYPE_PIN_REQUIRED:
            /* ERROR_PIN_REQUIRED */
            prio = PRIO_PIN_REQUIRED;
        break;

        case UPDATE_TYPE_CONTENT_EXPIRED:
            /* ERROR_CONTENT_EXPIRED */
            prio = PRIO_CONTENT_EXPIRED;
        break;

        case UPDATE_TYPE_CA_CONDITION:
            /* ERROR_CA */
            prio = PRIO_CA_CONDITION;
        break;

        case UPDATE_TYPE_NOT_LOCKED:
            /* ERROR_NO_SIGNAL */
            prio = PRIO_NO_SIGNAL;
        break;

        default:
            /* default value is invalid prio */
        break;
    }

    return(prio);
}

/*******************************************************************************
*  Function     : CheckExceptionalCase
*
*  Description  : This function checks whether this Update type is a exceptional
                    to TransportStatus priorities.
*
*  Parameters   : UpdateType, update type which is recieved now, the same
                    decides the TransportStatus priority
*  return       : true/false
*******************************************************************************/
static bool CheckExceptionalCase(ULONG UpdateType)
{
    bool isRequired = false;

    switch(UpdateType)
    {
        /* signal locked */
    case UPDATE_TYPE_LOCKED:
        if(PRIO_NO_SIGNAL == f_current_TransportStatus)
        {
            isRequired = true;
        }
    break;

    case UPDATE_TYPE_PIN_REQUIRED:
        if((PRIO_NO_SIGNAL == f_current_TransportStatus) || (PRIO_PIN_REQUIRED == f_current_TransportStatus))
        {
            isRequired = true;
        }
    break;

        /* play started after CA FAILURE or CONTENT EXPIRED ERROR */
    case UPDATE_TYPE_PLAY_STARTED:
        if((PRIO_CA_CONDITION == f_current_TransportStatus) ||
                            (PRIO_CONTENT_EXPIRED == f_current_TransportStatus))
        {
            isRequired = true;
        }
    break;

        /* clear the PIN after tuning to other Service */
    case UPDATE_TYPE_PIN_CLEAR:
    case UPDATE_TYPE_PIN_CORRECT:
         if((PRIO_PIN_REQUIRED == f_current_TransportStatus) ||
                            (PRIO_CA_CONDITION == f_current_TransportStatus))
         {
             isRequired = true;
         }
    break;

    default:
    break;

    }

    return (isRequired);
}

/*******************************************************************************
*  Function     : IsTransportStatusChangeRequired
*
*  Description  : This function compares TransportStatus priority of the recent
                    update recieved with the priority of the TransportStatus message
                    already set in the system and same is sent to Companion Device
*
*  Parameters   : UpdateType, UpdateType type which decides the TransportStatus priority
*                 prio, priority of this update
*  return       : true/false
*
*******************************************************************************/
bool IsTransportStatusChangeRequired(ULONG UpdateType, ULONG *prio)
{
    ULONG l_prio = PRIO_INVALID;
    bool isUpdateRequired = false;

    if(CheckExceptionalCase(UpdateType))
    {
        /* These are expeptional cases to TransportStatus PRIORITIES */
        isUpdateRequired = true;
        l_prio = PRIO_OK;
    }
    else
    {
        /* Get Priority of the current update */
        l_prio = GetUpdatePriority(UpdateType);

        /* if the incoming TransportStatus priority is greater then the
        current it must be changed to incoming */
        if(l_prio > f_current_TransportStatus)
        {
            /* update with higher TransportStatus priority */
            isUpdateRequired = true;
        }
    }

    *prio = l_prio;

    return (isUpdateRequired);
}

/*******************************************************************************
*  Function     : SetTransportStatusErrorPriority
*  Description  : Set TransportStatus priority in the global variable,
                    the same TransportStatus is sent to Companion Device.
*
*  Parameters   : prio, priority of the TransportStatus error
*  return       : void
*******************************************************************************/
void SetTransportStatusErrorPriority(ULONG prio)
{
    f_current_TransportStatus = prio;
    return;
}

/**********************************************************************************
 *  Function Name : UMR_AVT_StVarsUpdateTransportStatusOnPriority
 *
 *  Description   : update state variables, this includes if the TransportStatus change needs to
 *                  be updated according to the error priority only then update it otherwise
 *                  no change in TransportStatus. Only required State variables will be updated
 *  Parameters    : IN: system_stat, AVT system state
 *                  IN: response_id, update type
 *
 *  Returns       : SYSTEM_STATUS_OK/SYSTEM_STATUS_NOT_OK
 *
 *********************************************************************************/
SYSTEM_STATUS UMR_AVT_StVarsUpdateTransportStatusOnPriority(UMR_AVT_SYSTEM_STATE *system_stat, UBYTE response_id)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    UBYTE         num_vals = 0;
    char **var_names = NULL;
    ULONG UpdateType = 0u; /* This decides the TransportStatus priority */
    ULONG prio = PRIO_INVALID;
    bool isRequired = false;

    switch(response_id)
    {
        case UMR_AVT_RESP_PLAY_STARTED:
            UpdateType = UPDATE_TYPE_PLAY_STARTED;

            /* check whether TransportStatus update required */
            isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);
            if(true == isRequired)
            {
                num_vals = MAX_PLAY_STARTED_UPDATE_STATE_VARS;
            }
            else
            {
                num_vals = MAX_PLAY_STARTED_NO_TS_UPDATE_STATE_VARS;
            }

            /* state variables array */
            var_names = (char **)f_avt_play_started_state_vars;
            status = UMR_AVT_Play_Start_Update_State(system_stat, (const char **)var_names, num_vals);
        break;

        case UMR_AVT_RESP_SIGNAL_STATE:
            if(eTUNING_STATUS_LOCKED == (TUNING_STATUS)system_stat->signal_state)
            {
                UpdateType = UPDATE_TYPE_LOCKED;
                /* check whether TransportStatus update required */
                isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);

                if(true == isRequired)
                {
                    /* Normal_Channel_Change/Tune to Parental_locked_channel/Signal_Loss */
                    num_vals = MAX_SIGNAL_STATE_UPDATE_STATE_VARS;
                }
                else
                {
                    /* other higher TransportStatus priority set already */
                    num_vals = MAX_SIGNAL_STATE_NO_TS_UPDATE_STATE_VARS;
                }

                var_names = (char **)f_avt_sig_state_state_vars;
                status = UMR_AVT_Signal_Update_State(system_stat, (const char **)var_names, num_vals);
            }
            else
            {
                /* This is the highest priority TransportStatus, without checking priority set it */
                UpdateType = UPDATE_TYPE_NOT_LOCKED;
                isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);
                var_names = (char **)f_avt_sig_state_state_vars;
                num_vals = MAX_SIGNAL_STATE_UPDATE_STATE_VARS;
                status = UMR_AVT_Signal_Update_State(system_stat, (const char **)var_names, num_vals);
            }
        break;

        case UMR_AVT_RESP_AVT_CONTENT_EXPIRED:
            UpdateType = UPDATE_TYPE_CONTENT_EXPIRED;

            /* check whether TransportStatus update required */
            isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);

            if(true == isRequired)
            {
                num_vals = MAX_CONTENT_EXPIRED_UPDATE_STATE_VARS;
            }
            else
            {
                num_vals = MAX_CONTENT_EXPIRED_NO_TS_UPDATE_STATE_VARS;
            }

            var_names = (char **)f_avt_content_expired_state_vars;
            status = UMR_AVT_Content_Expiry_Update_State(system_stat, (const char **)var_names, num_vals);
        break;

        case UMR_AVT_RESP_SYSTEM_ERROR:
            if(AVT_ERROR_CA_FAILURE == system_stat->transport_error)
            {
                UpdateType = UPDATE_TYPE_CA_CONDITION;

                /* check whether TransportStatus update required */
                isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);

                if(true == isRequired)
                {
                    num_vals = MAX_SYSTEM_ERR_OCCURED_UPDATE_STATE_VARS;
                }
                else
                {
                    num_vals = MAX_SYSTEM_ERR_OCCURED_NO_TS_UPDATE_STATE_VARS;
                }
            }
            else
            {
                /* other system errors */
                num_vals = MAX_SYSTEM_ERR_OCCURED_NO_TS_UPDATE_STATE_VARS;
            }
            var_names = (char **)f_avt_sys_err_occured_state_vars;
            status = UMR_AVT_System_Error_Update_State(system_stat, (const char **)var_names, num_vals);
        break;

        default:
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_StVarsUpdateTransportStatusOnPriority", \
                             "Unknown action type response_id %d", response_id));
            status = SYSTEM_STATUS_NOT_OK;
        break;
    }

    /* Handling Last Change State variable updates here */
    if(SYSTEM_STATUS_OK == status)
    {
        if(SYSTEM_STATUS_OK == UMR_AVT_Send_LastChange_Update(num_vals, (const char **)var_names, g_avt_service_handle))
        {
            if(true == isRequired)
            {
                /* update the current priority in to global variable only when
                lastchange eventing is success */
                SetTransportStatusErrorPriority(prio);
            }
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_StVarsUpdateTransportStatusOnPriority", "invalid response id !"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_StVarsUpdateTransportStatusOnPriority", "exit: status 0x%X", status));

    return status;
}

/*******************************************************************************
*  Function     : UMR_AVT_PIN_Correct_Clear_Update_State
*
*  Description  : Update the below state variables for signal state
*                    "X_NDS_PINStatus",
*                    "TransportStatus"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*                 num_vals, numbers of state variables to update
*
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_PIN_Correct_Clear_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state,
                                                    const char **var_names, ULONG num_vals)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    const char   *l_state_values[MAX_PIN_CORRECT_CLEAR_UPDATE_STATE_VARS] = {NULL};

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_PIN_Correct_Clear_Update_State", "ENTRY"));

    /* set PIN status */
    l_state_values[0] =  GetPinStatusString(sys_state->pin_status);/* X_NDS_PINStatus */

    if(num_vals == MAX_PIN_CORRECT_CLEAR_UPDATE_STATE_VARS)
    {
        /* TransportStatus change required */
        l_state_values[1] = "OK";
    }

    /* set state variables values to SSM */
    status = UMR_AVT_SetStateVariablesFromStrings(num_vals,
                                                var_names,
                                                (const char **)l_state_values);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_PIN_Correct_Clear_Update_State", "Return status = 0x%X", status));
    return status;
}

/*******************************************************************************
*  Function     : UMR_AVT_Signal_Update_State
*
*  Description  : Update the below state variables for signal state
*                    "TransportStatus",
*                    "TransportState",
*                    "CurrentTransportActions"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*                 num_vals, number of state variables to update
*
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Signal_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals)
{
    SYSTEM_STATUS     l_status             = SYSTEM_STATUS_NOT_OK;
    const char        *l_state_values[MAX_SIGNAL_STATE_UPDATE_STATE_VARS]   = {" ", " " , " "} ;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Signal_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Signal_Update_State","Invalid service handle."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(UMR_AVT_TRANSPORT_TYPE_LIVE == sys_state->transport_type)
    {
        l_status = SYSTEM_STATUS_OK;

        l_state_values[1] = "Play,Pause,X_DLNA_PS";

        /* Engine would not notify any other states than 'locked' and 'not locked' state. */
        if(eTUNING_STATUS_LOCKED == (TUNING_STATUS)sys_state->signal_state)
        {
            l_state_values[0] = "PLAYING";

            /* CQ: 01504902 */
            if(MAX_SIGNAL_STATE_UPDATE_STATE_VARS == num_vals)
            {
                l_state_values[2] = "OK";
            }
        }
        else if(eTUNING_STATUS_NOT_LOCKED == (TUNING_STATUS)sys_state->signal_state)
        {
            l_state_values[0] = "STOPPED";

            l_state_values[2] = "ERROR_NO_SIGNAL";
        }
        else
        {
            l_status  = SYSTEM_STATUS_NOT_OK;
        }

        if((l_status == SYSTEM_STATUS_OK) && (SYSTEM_STATUS_OK == UMR_AVT_SetStateVariablesFromStrings(num_vals,
                                                                          (const char**)var_names,
                                                                          (const char**)l_state_values)))
        {
            /* Successful */
        }
        else
        {
            l_status  = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Signal_Update_State"," Failed to set state variable  "));
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Signal_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

