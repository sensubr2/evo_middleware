/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    the setting of state variables in different response cases.
 */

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
#include "locator.h"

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

#define MAX_SCHEMA_FIELD_SIZE      (20)
#define MAX_TRANSPORT_STATE_VARS   (3)
#define NUM_STATE_VARS_ONE         (1U)
#define NUM_STATE_VARS_THREE       (3U)

#define AVT_CONCATENATE_STR(uri, new_string)  strcat((char *)uri, (const char *)new_string)

extern SSM_UPNP_ServiceHdl g_avt_service_handle;

/* CQ:01475908, pin status values start from 1 */
static const char *f_pin_status_values[] = {"NULL", "Error_Pin_Required", "Correct_User_Pin", "Incorrect_User_Pin", "Pin_Blocked", "No_Pin_Required"};

static SYSTEM_STATUS UMR_AVT_PRV_PlayerToAVTSpeed(const LONG speed, char *value);
static void AVT_ConcatentateTripletString(UMR_AVT_SERVICE_REF serv_ref, char *uri);
static SYSTEM_STATUS UMR_AVT_GetTransportInfo(SYSTEMUTIL_XML_Node_t resp_element);
static SYSTEM_STATUS UMR_AVT_GetDeviceCapabilities(SYSTEMUTIL_XML_Node_t resp_element);
static SYSTEM_STATUS UMR_AVT_GetTransportSettings(SYSTEMUTIL_XML_Node_t resp_element);
static SYSTEM_STATUS UMR_AVT_GetCurrentTransportActions(SYSTEMUTIL_XML_Node_t resp_element);


static void AVT_ConcatentateTripletString(UMR_AVT_SERVICE_REF serv_ref, char *uri)
{
    char  buffer[MAX_SCHEMA_FIELD_SIZE] = {0};

    snprintf((char *)buffer,MAX_SCHEMA_FIELD_SIZE,
                              AVT_SCHEMA_FORMAT_DVB_TRIPLET_STR,
                              serv_ref.original_network_id,
                              serv_ref.transport_stream_id,
                              serv_ref.service_id);

    AVT_CONCATENATE_STR(uri, buffer);
}

void AVT_GenerateURIFromSystemState(UMR_AVT_SYSTEM_STATE *sys_state, char *uri)
{
    /* CQ 1279319 : Live or RB will have the same URI */
    if((UMR_AVT_TRANSPORT_TYPE_LIVE == sys_state->transport_type) ||
        (UMR_AVT_TRANSPORT_TYPE_RB == sys_state->transport_type))
    {
        AVT_CONCATENATE_STR(uri, AVT_SCHEMA_LIVE_SEARCH_STR);
        AVT_ConcatentateTripletString(sys_state->transport.live.service, uri);
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type)
    {
        /* CQ:1736281- Removed IP address from the File URI */
        AVT_CONCATENATE_STR(uri, AVT_SCHEMA_RECORD_SEARCH_STR);
        AVT_CONCATENATE_STR(uri, AVT_SCHEMA_FOLDER_NAME_SEARCH_STR);
        AVT_CONCATENATE_STR(uri, sys_state->transport.file.folder_name);
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type)
    {
        AVT_CONCATENATE_STR(uri, AVT_SCHEMA_RECORD_HOME_NETWORK_SEARCH_STR);
        AVT_CONCATENATE_STR(uri, sys_state->transport.cds.udn);
        AVT_CONCATENATE_STR(uri, "/");
        AVT_CONCATENATE_STR(uri, sys_state->transport.cds.file.folder_name);
    }
    else if(UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == sys_state->transport_type) /* CQ 1469727 */
    {
        strncpy(uri, (char *)sys_state->transport.uri.src_uri,
                UMR_AVT_MAX_EXTERNAL_URL_LEN);
    }
}


/*******************************************************************************
*  Function     : UMR_AVT_SetStateVariablesFromStrings
*
*  Description  : sets state variables to string values passed
*
*  Parameters   : IN: num_variables, number of variables must be number of
                        changed values
*                 IN: variables, variable names
*                 IN: values, variable values
*
*  Retrun       : SYSTEM_STATUS_OK or SYSTEM_STATUS_NOT_OK
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_SetStateVariablesFromStrings(ULONG num_variables, const char **variables, const char **values)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(g_avt_service_handle,
                                                                    num_variables,
                                                                    variables,
                                                                    values);

    return ((status == SSM_UPNP_STATUS_OK) ? (SYSTEM_STATUS_OK) : (SYSTEM_STATUS_NOT_OK));
}

/*******************************************************************************
*  Function     : UMR_AVT_Play_Start_Update_State
*
*  Description  : Update the below state variables for play action
*                    "TransportPlaySpeed",
*                    "TransportState",
*                    "CurrentTrackURI",
*                    "AVTransportURI",
*                    "CurrentTransportActions",
*
*  Parameters   : *sys_state
*                 **var_names, state variable names
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Play_Start_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    char  *l_uri    = NULL;
    const char   *l_state_values[MAX_PLAY_STARTED_UPDATE_STATE_VARS] = {NULL};

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
       l_status = SYSTEM_STATUS_NOT_OK;
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State","Invalid service handle."));
    }
    else
    {
        /* CQ1271655: Companion device [CD] need not know the review buffer states.
         *  Avoid the start review buffer playback update to CD. Do not set the
         *  state variables and last change variable in this case. */
        if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
           (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type) ||
           (UMR_AVT_TRANSPORT_TYPE_LIVE == sys_state->transport_type) ||
           (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == sys_state->transport_type))/* CQ 1469727 */
        {
            /* set the transport play speed to 1 */
            l_state_values[0] = "1";

            /* set the AVT transport state to PLAYING */
            l_state_values[1] = "PLAYING";

            /* Updating CurrentTransportActions state variable. */
            if(UMR_AVT_TRANSPORT_TYPE_LIVE == sys_state->transport_type)
            {
                /*Only for OTT service, Play with different speeds is not supported*/
                if((SERVICE_DELIVERY_TYPE_IP == sys_state->delivery_type)&&
                   (sys_state->delivery_sub_type == SERVICE_DEL_SUB_TYPE_ABR))
                {
                    l_state_values[4] = "Pause,Seek,X_DLNA_PS";
                }
                else
                {
                    l_state_values[4] = "Play,Pause,X_DLNA_PS";
                }
            }
            else if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
                    (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type))
            {
                l_state_values[4] = "Play,Pause,X_DLNA_PS,Stop,Seek";
            }
            else if((UMR_AVT_TRANSPORT_TYPE_RB == sys_state->transport_type) ||
                    (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == sys_state->transport_type))/* CQ 1469727 */
            {
                l_state_values[4] = "Play,Pause,X_DLNA_PS,Stop";
            }
            else
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }

            if(MAX_PLAY_STARTED_UPDATE_STATE_VARS == num_vals)
            {
                /* TransportStatus */
                l_state_values[5] = "OK";
            }

            /* copying URI */
            l_uri = (char*)UMR_MEM_POOL_AllocateMemory(UMR_AVT_MAX_EXTERNAL_URL_LEN);
            if(NULL != l_uri)
            {
                memset((void *)l_uri, '\0', UMR_AVT_MAX_EXTERNAL_URL_LEN);

                AVT_GenerateURIFromSystemState(sys_state, l_uri);

                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State", \
                            "uri = %s, type = %d", l_uri, sys_state->transport_type));
                /* get the XSI URI for service locator*/
                l_state_values[2] = l_uri; /* CurrentTrackURI */
                l_state_values[3] = l_uri; /* AVTransportURI */

                if((SYSTEM_STATUS_OK == l_status) &&
                            (SYSTEM_STATUS_OK == UMR_AVT_SetStateVariablesFromStrings(num_vals,
                                                                                  (const char**)var_names,
                                                                                  (const char**)l_state_values)))
                {
                    /* Successful */
                    l_status = SYSTEM_STATUS_OK;
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State", "Failed to set state variable  "));
                    l_status = SYSTEM_STATUS_NOT_OK;
                }

                /* Freeing AVT URI string memory */
                (void)UMR_MEM_POOL_FreeMemory((void*)l_uri);
                l_uri = NULL;
            }
            else
            {
                l_status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State","ERROR: Could not allocate memory for Uri string"));
            }
        }
        else
        {
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State","INVALID transport type %d", sys_state->transport_type));
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Play_Start_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/********************************************************************************
*  Function     : GetCAConditionValue
*
*  Description  : gets CA condition reason values
*
*  Parameters   : ca_cond_val, CA reason
                  var_value, variable value
*******************************************************************************/
SYSTEM_STATUS GetCAConditionValue(ULONG ca_cond_val, char **var_value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"GetCAConditionValue", "Called by task %03lu", CORE_GET_TASK_ID));

    if((ca_cond_val < UMR_AVT_NO_CA_CONDITION) || (ca_cond_val > UMR_AVT_EVENT_IS_LOCKED))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetCAConditionValue", "invalid ca condition value"));
    }
    else
    {
            sprintf((char *)*var_value, "%lu", ca_cond_val);
            status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"GetCAConditionValue", "status = %d", status));

    return status;
}

/*******************************************************************************
*  Function     : GetPinStatusString
*
*  Description  : gets PIN status string values
*
*  Parameters   : pin_status, pin status values
*******************************************************************************/
const char* GetPinStatusString(ULONG pin_status)
{
    const char *p_pin_status = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"GetPinStatusString", "Called by task %03lu", CORE_GET_TASK_ID));

    /* CQ: 01504902 */
    if((pin_status < UMR_AVT_USER_PIN_REQUIRED) || (pin_status > UMR_AVT_USER_PIN_CLEAR ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetPinStatusString", "invalid pin status value"));
    }
    else
    {
            /* value by indexing global array */
            p_pin_status = f_pin_status_values[pin_status];
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"GetPinStatusString", "p_pin_status = %s", p_pin_status));

    /* NULL pin status is handled in SSM */
    return (p_pin_status);
}

/*******************************************************************************
*  Function     : UMR_AVT_Pin_Required_Update_State
*
*  Description  : Update the below state variables
*                    "TransportState",
*                    "X_NDS_CACondition",
*  Parameters   : *sys_state, AVT system state
*                 **var_names, variable names string
*                 num_vals, number of state variables to update
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Pin_Required_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    const char   *l_state_values[MAX_PIN_REQ_UPDATE_STATE_VARS] = {NULL};
    char *l_ca_condition = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Pin_Required_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pin_Required_Update_State","Invalid service handle."));
    }
    else
    {
        /* CQ: 01504902, set the AVT TransportStatus to ERROR_PIN_REQUIRED */
        if(MAX_PIN_REQ_UPDATE_STATE_VARS == num_vals)
        {
            l_state_values[1] = "ERROR_PIN_REQUIRED"; /* TransportStatus */
        }

        /* set CA Condition */
        l_ca_condition = UMR_MEM_POOL_AllocateMemory((ULONG)256);

        if(NULL != l_ca_condition)
        {
            memset((char *)l_ca_condition, 0, 256);

            (void)GetCAConditionValue(sys_state->ca_condition, (char **)&l_ca_condition); /* X_NDS_CACondition */

            l_state_values[0] = (const char *)l_ca_condition;

            /* set state variables values to SSM */
            l_status = UMR_AVT_SetStateVariablesFromStrings(num_vals,
                                                        var_names,
                                                        (const char **)l_state_values);

            /* Free memory */
            (void)UMR_MEM_POOL_FreeMemory((void*)l_ca_condition);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_AVT_Pin_Required_Update_State","Memory allocation failed !!"));
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Pin_Required_Update_State", "Return l_status = 0x%x", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_Pin_Status_Update_State
*
*  Description  : Update the below state variables
                     "X_NDS_PINStatus"
*  Parameters   : *sys_state
*                 **var_names, variable names string
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Pin_Status_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    const char   *l_state_values[MAX_PIN_STATUS_UPDATE_STATE_VARS] = {NULL};

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Pin_Status_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pin_Status_Update_State","Invalid service handle."));
    }
    else
    {
        /* set PIN status */
        l_state_values[0] =  GetPinStatusString(sys_state->pin_status);/* X_NDS_PINStatus */

        /* set state variables values to SSM */
        l_status = UMR_AVT_SetStateVariablesFromStrings(MAX_PIN_STATUS_UPDATE_STATE_VARS,
                                                    var_names,
                                                    (const char **)l_state_values);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Pin_Status_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_Stop_Update_State
*
*  Description  : Update the below state variables for stop action
*                    "TransportPlaySpeed",
*                    "TransportState",
*                    "CurrentTransportActions"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Stop_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names)
{
    SYSTEM_STATUS l_status       = SYSTEM_STATUS_OK;
    const char *l_state_values[MAX_PLAY_STOPPED_UPDATE_STATE_VARS] = {"1", "STOPPED", ""};
    /* TransportPlaySpeed variable does not support 0. Hence, assigned with 1. */

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Stop_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(!((sys_state->transport_type >= UMR_AVT_TRANSPORT_TYPE_LIVE) &&
                (sys_state->transport_type <= UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI)))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
    }

    if(SYSTEM_STATUS_OK != l_status)
    {
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Stop_Update_State","Status is NOT OK."));
    }
    else if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Stop_Update_State","Invalid service handle."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(MAX_PLAY_STOPPED_UPDATE_STATE_VARS,
                                                                      (const char**)var_names,
                                                                      (const char**)l_state_values))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Stop_Update_State", "Failed to set state variable  "));
        l_status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        /* Successful */
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Stop_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_Speed_Update_State
*
*  Description  : Update the below state variables for speed changed action.
*                    "TransportPlaySpeed",
*                    "TransportState",
*                    "CurrentTransportActions"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Speed_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names)
{
    SYSTEM_STATUS     l_status           = SYSTEM_STATUS_OK;
    const char        *l_state_values[MAX_SPEED_CHANGED_UPDATE_STATE_VARS] = {NULL};
    char              *l_avt_speed       = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Speed_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
       l_status  = SYSTEM_STATUS_NOT_OK;
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Speed_Update_State","Invalid service handle."));
    }
    else
    {
        if(UMR_AVT_SPEED_PAUSE == sys_state->speed)
        {
            l_state_values[0] = "1"; /* Speed 0 not allowed. */

            if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type)||
               (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type) ||
               (UMR_AVT_IsOTTService(sys_state) == TRUE))
            {
                l_state_values[1] = "PAUSED_PLAYBACK";
                l_state_values[2] = "Play,Seek,Stop,X_DLNA_PS";
            }
            else if((UMR_AVT_TRANSPORT_TYPE_RB == sys_state->transport_type)||
                    (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI== sys_state->transport_type))/* CQ 1469727 */
            {
                l_state_values[1] = "PAUSED_PLAYBACK";
                l_state_values[2] = "Play,Stop,X_DLNA_PS";
            }
            else
            {
                l_status  = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            l_state_values[1] = "PLAYING";
            if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
              (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type))
            {
                l_state_values[2] = "Play,Pause,Seek,Stop,X_DLNA_PS";
            }
            else if((UMR_AVT_TRANSPORT_TYPE_RB == sys_state->transport_type)||
                    (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI== sys_state->transport_type))/* CQ 1469727 */
            {
                l_state_values[2] = "Play,Pause,Stop,X_DLNA_PS";
            }
            /*For OTT service only speed supported is '1' indicating normal speed*/
            else if((UMR_AVT_IsOTTService(sys_state) == TRUE) && (sys_state->speed == AVT_SESSION_SPEED_PLAY))
            {
                l_state_values[2] = "Pause,Seek,Stop";
            }
            else
            {
                l_status  = SYSTEM_STATUS_NOT_OK;
            }

            if(l_status == SYSTEM_STATUS_OK)
            {
                l_avt_speed = (char *)UMR_MEM_POOL_AllocateMemory((ULONG)256U);
                if(l_avt_speed == NULL)
                {
                   l_status          = SYSTEM_STATUS_NOT_OK;
                   UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_AVT_Speed_Update_State"," Could not allocate memory for speed string"));
                }
                /* Map Player speed value to AVT:TransportSpeed value*/
                else
                {
                    if(SYSTEM_STATUS_OK != UMR_AVT_PRV_PlayerToAVTSpeed(sys_state->speed, l_avt_speed))
                    {
                        (void)UMR_MEM_POOL_FreeMemory((void*)l_avt_speed);
                        l_avt_speed = NULL;
                        l_status          = SYSTEM_STATUS_NOT_OK;

                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Speed_Update_State"," Failed to map speed to AVT:TransportSpeed."));
                    }
                    else
                    {
                        l_state_values[0] = l_avt_speed;
                    }
                }
            }
        }

        if(SYSTEM_STATUS_OK == l_status)
        {
            /* Update the AVT state variables as strings in SSM and update the last changed values. */
            if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(MAX_SPEED_CHANGED_UPDATE_STATE_VARS,
                                                                      (const char**)var_names,
                                                                      (const char**)l_state_values))
            {
                l_status  = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Speed_Update_State"," Failed to set state variable"));
            }
            else
            {
                /* Successful */
                l_status = SYSTEM_STATUS_OK;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Speed_Update_State"," Status is not OK. Please check !!"));
        }

        /* Freeing AVT Speed string memory */
        if(NULL != l_avt_speed)
        {
            (void)UMR_MEM_POOL_FreeMemory((void*)l_avt_speed);
            l_avt_speed = NULL;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Speed_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_EOF_Update_State
*
*  Description  : Update the below state variables for response of reaching EOF
*                    "TransportPlaySpeed",
*                    "TransportState",
*                    "AbsoluteTimePosition",
*                    "CurrentTransportActions"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_EOF_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names)
{
    SYSTEM_STATUS  l_status = SYSTEM_STATUS_OK;
    const char *l_state_values[MAX_EOF_REACHED_OTT_UPDATE_STATE_VARS] = { "1",
                                                                      "PAUSED_PLAYBACK",
                                                                      "END_OF_MEDIA"};
    ULONG vars_to_update = MAX_EOF_REACHED_NON_OTT_UPDATE_STATE_VARS;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_EOF_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type))
    {
        l_state_values[3] = "Play,X_DLNA_PS,Seek,Stop";
    }
    else if(UMR_AVT_IsOTTService(sys_state) == TRUE)
    {
        l_state_values[2] = "00:00:00";
        l_state_values[3] = "Play,X_DLNA_PS,Seek,Stop";
        l_state_values[4] = "00:00:00";
        vars_to_update = MAX_EOF_REACHED_OTT_UPDATE_STATE_VARS;
    }
    else if((UMR_AVT_TRANSPORT_TYPE_RB == sys_state->transport_type) ||
            (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == sys_state->transport_type))/* CQ 1469727 */
    {
        l_state_values[3] = "Play,X_DLNA_PS,Stop";
    }
    else
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
    }

    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_BOF_Update_State","Status is NOT OK."));
    }
    else if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_EOF_Update_State","Invalid service handle."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(vars_to_update,
                                                                    (const char**)var_names,
                                                                    (const char**)l_state_values))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_EOF_Update_State"," Failed to set state variable  "));
    }
    else
    {
        /* Successful */
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_EOF_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_BOF_Update_State
*
*  Description  : Update the below state variables for response of reaching BOF
*                    "TransportPlaySpeed",
*                    "TransportState",
*                    "AbsoluteTimePosition",
*                    "CurrentTransportActions"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_BOF_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names)
{
    SYSTEM_STATUS      l_status           = SYSTEM_STATUS_OK;
    const char        *l_state_values[MAX_BOF_REACHED_OTT_UPDATE_STATE_VARS] = { "1",
                                                                             "PAUSED_PLAYBACK",
                                                                             "00:00:00"};
    char position[AVT_MAX_POSITION_STR_LEN] = {0};
    ULONG vars_to_update = MAX_BOF_REACHED_NON_OTT_UPDATE_STATE_VARS;
    UBYTE secs = 0;
    UBYTE mins = 0;
    UBYTE hours = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_BOF_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
      (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type))
    {
        l_state_values[3] = "Play,X_DLNA_PS,Seek,Stop";
    }
    else if(UMR_AVT_IsOTTService(sys_state) == TRUE)
    {
        l_state_values[3] = "Play,X_DLNA_PS,Seek,Stop";

        /*Calculate the relative time position*/
        sys_state->position /= 1000;
        secs = (UBYTE) (sys_state->position % 60);
        mins = (UBYTE) ((sys_state->position %3600) / 60);
        hours = (UBYTE) (sys_state->position / 3600);

        sprintf(position,"-%02d:%02d:%02d",hours,mins,secs);
        l_state_values[4] = position;

        vars_to_update = MAX_BOF_REACHED_OTT_UPDATE_STATE_VARS;

    }
    else if((UMR_AVT_TRANSPORT_TYPE_RB == sys_state->transport_type) ||
            (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == sys_state->transport_type))/* CQ 1469727 */
    {
        l_state_values[3] = "Play,X_DLNA_PS,Stop";
    }
    else
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
    }

    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_BOF_Update_State","Status is NOT OK."));
    }
    else if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_BOF_Update_State","Invalid service handle."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(vars_to_update,
                                                                      (const char**)var_names,
                                                                      (const char**)l_state_values))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_BOF_Update_State"," Failed to set state variable  "));
    }
    else
    {
        /* Successful */
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_BOF_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_Pos_Changed_Update_State
*
*  Description  : Update the below state variables for response of reaching BOF
*                    "TransportPlaySpeed",
*                    "TransportState",
*                    "AbsoluteTimePosition"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Pos_Changed_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names)
{
    SYSTEM_STATUS      l_status           = SYSTEM_STATUS_NOT_OK;
    const char        *l_state_values[MAX_POS_CHANGED_OTT_UPDATE_STATE_VARS] = { NULL, NULL, NULL, NULL,NULL};
    char  *position    = NULL;
    char  *l_avt_speed     = NULL;
    ULONG vars_to_update = 0;
    UBYTE hours = 0;
    UBYTE mins = 0;
    UBYTE secs = 0;
    LONG speed = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type) ||
       (UMR_AVT_IsOTTService(sys_state) == TRUE))
    {
        /* CQ: 01481955, deciding TransportState of the system using current speed */
        if(TRUE == IsSystemInPauseState(&speed))
        {
            /* TransportPlaySpeed */
            l_state_values[0] = "1"; /* 0 value not allowed acc to UPNP spec */

            /* TransportState */
            l_state_values[1] = "PAUSED_PLAYBACK";
        }
        else
        {
            l_state_values[1] = "PLAYING";

            /* allocate memory for holding TransportPlaySpeed value */
            l_avt_speed = (char *)UMR_MEM_POOL_AllocateMemory((ULONG)256);
            if(NULL != l_avt_speed)
            {
                if(SYSTEM_STATUS_OK != UMR_AVT_PRV_PlayerToAVTSpeed(speed, l_avt_speed))
                {
                    (void)UMR_MEM_POOL_FreeMemory((void*)l_avt_speed);
                    l_avt_speed = NULL;
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State"," Failed to map speed to AVT:TransportSpeed."));
                }
                else
                {
                    /* TransportPlaySpeed */
                    l_state_values[0] = l_avt_speed;
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", \
                                " Failed to allocate memory to TransportPlaySpeed."));
            }
        }

        /* copy AbsoluteTimePosition value to state variable */
        position = (char*)UMR_MEM_POOL_AllocateMemory((ULONG)256U);
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", \
                        " position=%x",position));
        if(NULL != position)
        {
            sys_state->position /= 1000;
            secs = (UBYTE) (sys_state->position % 60);
            mins = (UBYTE) ((sys_state->position %3600) / 60);
            hours = (UBYTE) (sys_state->position / 3600);

            if (UMR_AVT_IsOTTService(sys_state) == TRUE)
            {
                /*For OTT services relative time will be negative and abs pos will be zero*/
                l_state_values[2] = "00:00:00";
                if (sys_state->position == 0)
                {
                    l_state_values[3] = "00:00:00";
                    l_state_values[4] = "Pause,Seek";
                }
                else
                {
                    /*Relative time will be zero or negative*/
                    l_state_values[3] = position;
                    sprintf ((char*)position, "-%02d:%02d:%02d", hours, mins, secs);
                    l_state_values[4] = "Pause,Seek,Stop";
                }
                vars_to_update = MAX_POS_CHANGED_OTT_UPDATE_STATE_VARS;
            }
            else
            {
                sprintf ((char*)position, "%02d:%02d:%02d", hours, mins, secs);
                l_state_values[2] = position;
                /*Don't update the RelativeTimePosition and TransportActions for OTT services*/
                vars_to_update = MAX_POS_CHANGED_NON_OTT_UPDATE_STATE_VARS;
            }
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", "Assigning status to OK"));
            l_status  = SYSTEM_STATUS_OK;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", \
                                    " Failed to allocate memory to abs_position."));
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", "Ravi status = 0x%X", l_status));

    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State","Status is NOT OK."));
    }
    else if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State","Invalid service handle."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(vars_to_update,
                                                                  (const char**)var_names,
                                                                  (const char**)l_state_values))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State"," Failed to set state variable  "));
    }
    else
    {
        /* Successful */
        l_status = SYSTEM_STATUS_OK;
    }

    if(NULL != l_avt_speed)
    {
        /* Freeing AVT Speed string memory */
        (void)UMR_MEM_POOL_FreeMemory((void*)l_avt_speed);
        l_avt_speed = NULL;
    }

    if(NULL != position)
    {
        /* Freeing AVT Absolute Time Position memory */
        (void)UMR_MEM_POOL_FreeMemory((void*)position);
        position = NULL;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Pos_Changed_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_Content_Expiry_Update_State
*
*  Description  : Update the state variables for response of content expiry update
*                    "TransportStatus",
*                    "TransportState",
*                    "CurrentTransportActions",
*                    "CurrentTrackURI",
*                    "AVTransportURI"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*                 num_vals, number of state variables to be updated
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_Content_Expiry_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals)
{
    SYSTEM_STATUS     l_status            = SYSTEM_STATUS_OK;
    char             *l_state_values[MAX_CONTENT_EXPIRED_UPDATE_STATE_VARS] = {"STOPPED", ""};
    char  *l_uri    = NULL;
    /* Above for transportstatus state variable, used vendor - specified values. */

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Content_Expiry_Update_State", "Called by task %03lu", CORE_GET_TASK_ID));

    if(UMR_AVT_TRANSPORT_TYPE_RECORDED != sys_state->transport_type)
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        /* CQ: 01504902 */
        if(MAX_CONTENT_EXPIRED_UPDATE_STATE_VARS == num_vals)
        {
            /* if the priority of this error is lower do not update to CD */
            l_state_values[4] = "ERROR_CONTENT_EXPIRED";
        }

        /* copying URI */
        l_uri = (char*)UMR_MEM_POOL_AllocateMemory(UMR_AVT_MAX_EXTERNAL_URL_LEN);/* CQ 1469727 */
        if(NULL != l_uri)
        {
            memset((void *)l_uri, '\0', UMR_AVT_MAX_EXTERNAL_URL_LEN);
            AVT_GenerateURIFromSystemState(sys_state, l_uri);

            /* get the URI for service locator*/
            l_state_values[2] = l_uri; /* CurrentTrackURI */
            l_state_values[3] = l_uri; /* AVTransportURI */

            /* Freeing AVT URI string memory */
            (void)UMR_MEM_POOL_FreeMemory((void*)l_uri);
            l_uri = NULL;
        }
        else
        {
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Content_Expiry_Update_State","ERROR: Could not allocate memory for Uri string"));
        }
    }

    if((SYSTEM_STATUS_NOT_OK == l_status) || (g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Content_Expiry_Update_State",\
                        "Invalid service handle or status NOT OK."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(num_vals,
                                                                  (const char**)var_names,
                                                                  (const char**)l_state_values))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Content_Expiry_Update_State", " Failed to set state variable  "));
    }
    else
    {
        /* Successful */
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Content_Expiry_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_System_Error_Update_State
*
*  Description  : Update below state variables for receiving system errors from engine.
*                    "TransportStatus",
*                    "TransportState",
*                    "TransportPlaySpeed"
*
*  Parameters   : *sys_state, avt system state
*                 **var_names, state variable names
*                 num_vals, number of state variables to be updated
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_System_Error_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals)
{
    SYSTEM_STATUS     l_status            = SYSTEM_STATUS_OK;
    int num_values = 0;
    const char        *l_state_values[MAX_SYSTEM_ERR_OCCURED_UPDATE_STATE_VARS] = {NULL};
    /* Above for transportstatus state variable, used vendor - specified values. */
    char  *l_uri    = NULL;
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State", \
            "transport_error %u", sys_state->transport_error));

    if(AVT_ERROR_CA_FAILURE == sys_state->transport_error)
    {
        if((UMR_AVT_TRANSPORT_TYPE_RECORDED == sys_state->transport_type) ||
           (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == sys_state->transport_type))
        {
            l_state_values[0] = "Stop";
        }
        else if(UMR_AVT_TRANSPORT_TYPE_LIVE == sys_state->transport_type)
        {
            l_state_values[0] = "";
        }
        else
        {
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State", \
                    "ERROR: Wrong Transport type received !!"));
        }
        l_state_values[1] = "STOPPED";

        /* CQ: 01504902 */
        num_values = num_vals;

        /* copying URI */
        l_uri = (char*)UMR_MEM_POOL_AllocateMemory(UMR_AVT_MAX_EXTERNAL_URL_LEN);
        if(NULL != l_uri)
        {
            memset((void *)l_uri, '\0', UMR_AVT_MAX_EXTERNAL_URL_LEN);
            AVT_GenerateURIFromSystemState(sys_state, l_uri);

            /* get the URI for service locator*/
            l_state_values[2] = l_uri; /* CurrentTrackURI */
            l_state_values[3] = l_uri; /* AVTransportURI */

            /* Freeing AVT URI string memory */
            (void)UMR_MEM_POOL_FreeMemory((void*)l_uri);
            l_uri = NULL;
        }
        else
        {
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State","ERROR: Could not allocate memory for Uri string"));
        }

        /* CQ: 01504902 */
        if(MAX_SYSTEM_ERR_OCCURED_UPDATE_STATE_VARS == num_vals)
        {
            /* only set if this has priority then other error set currently */
            l_state_values[4] = "ERROR_CA";
        }
    }
    else if(((sys_state->transport_error < AVT_ERROR_CA_FAILURE) &&
                (sys_state->transport_error >= AVT_ERROR_CONTENT_NOT_FOUND)) ||
                (AVT_ERROR_UNSPECIFIED == sys_state->transport_error))
    {
        l_state_values[0] = "";
        num_values = NUM_STATE_VARS_ONE;
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State", \
                    "ERROR: Unknown error val %d ", sys_state->transport_error));
        l_status  = SYSTEM_STATUS_NOT_OK;
    }


    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State","Status is NOT OK."));
    }
    else if(g_avt_service_handle == UMR_AVT_SERVICE_HDL_INVALID)
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State","Invalid service handle."));
    }
    /* Update the AVT state variables as strings in SSM and update the last changed values. */
    else if(SYSTEM_STATUS_OK != UMR_AVT_SetStateVariablesFromStrings(num_values,
                                                                  (const char**)var_names,
                                                                  (const char**)l_state_values))
    {
        l_status  = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State"," Failed to set state variable  "));
    }
    else
    {
        /* Successful */
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_System_Error_Update_State", "Return status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
*  Function     : UMR_AVT_PRV_PlayerToAVTSpeed
*
*  Description  : converths the player speed to AVT speed.
*
*  Parameters   : doc
*.
*******************************************************************************/
static SYSTEM_STATUS UMR_AVT_PRV_PlayerToAVTSpeed(const LONG speed, char *value)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_PRV_PlayerToAVTSpeed", \
                        "Called by task %03lu speed %d", CORE_GET_TASK_ID, speed));

    switch (speed)
    {
        case AVT_SESSION_SPEED_REWx32:
            (void)strcpy(value,"-32");
            break;

        case AVT_SESSION_SPEED_REWx30:
            (void)strcpy(value,"-30");
            break;

        case AVT_SESSION_SPEED_REWx16:
            (void)strcpy(value,"-16");
            break;

        case AVT_SESSION_SPEED_REWx8:
            (void)strcpy(value,"-8");
            break;

        case AVT_SESSION_SPEED_REWx4:
            (void)strcpy(value,"-4");
            break;

        case AVT_SESSION_SPEED_REWx2:
            (void)strcpy(value,"-2");
            break;

        case AVT_SESSION_SPEED_FFxBY10:
            (void)strcpy(value,"1/10");
            break;

        case AVT_SESSION_SPEED_FFxBY4:
            (void)strcpy(value,"1/4");
            break;

        case AVT_SESSION_SPEED_FFxBY2:
            (void)strcpy(value,"1/2");
            break;

        case AVT_SESSION_SPEED_PLAY:
            (void)strcpy(value,"1");
            break;

        case AVT_SESSION_SPEED_FFx2:
            (void)strcpy(value,"2");
            break;

        case AVT_SESSION_SPEED_FFx4:
            (void)strcpy(value,"4");
            break;

        case AVT_SESSION_SPEED_FFx8:
            (void)strcpy(value,"8");
            break;

        case AVT_SESSION_SPEED_FFx16:
            (void)strcpy(value,"16");
            break;

        case AVT_SESSION_SPEED_FFx30:
            (void)strcpy(value,"30");
            break;

        case AVT_SESSION_SPEED_FFx32:
            (void)strcpy(value,"32");
            break;

        default:
              UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_PRV_PlayerToAVTSpeed","Invalid Speed value received!"));
              (void)strcpy(value,"INVALID");
              l_status = SYSTEM_STATUS_NOT_OK;
              break;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_PRV_PlayerToAVTSpeed", "Return status = 0x%X", l_status));

    return l_status;
}

static SYSTEM_STATUS UMR_AVT_GetTransportInfo(SYSTEMUTIL_XML_Node_t resp_element)
{
    ULONG    err_code       = AVT_ERR_ACTION_FAILED;
    char    *avt_transport_state_names[] = { "TransportState", "TransportStatus", "TransportPlaySpeed" };
    char    *avt_transport_state_values[MAX_TRANSPORT_STATE_VARS];
    UBYTE   i = 0;

    for(i = 0; i< MAX_TRANSPORT_STATE_VARS; i++)
    {
        avt_transport_state_values[i] = (char*)UMR_MEM_POOL_AllocateMemory((uint32_t)256);
    }

    if((NULL != avt_transport_state_values[0]) &&
            (NULL != avt_transport_state_values[1]) &&
                (NULL != avt_transport_state_values[2]))
    {
        /*set up XML document for response */
        if(SSM_STATUS_OK != SSM_UPNP_Device_Service_GetStateVariablesAsStrings(g_avt_service_handle,
                                                                         NUM_STATE_VARS_THREE,
                                                                         avt_transport_state_names,
                                                                         avt_transport_state_values))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportInfo","Failed in call to SSM_UPNP_Device_Service_GetStateVariablesAsStrings"));
        }
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                                  (const DOMString)"CurrentTransportState",
                                                                  (const DOMString)avt_transport_state_values[0] ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
        }
        else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                                  (const DOMString)"CurrentTransportStatus",
                                                                  (const DOMString)avt_transport_state_values[1] ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
        }
        else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                                  (const DOMString)"CurrentSpeed",
                                                                  (const DOMString)avt_transport_state_values[2] ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
        }
        else
        {
            err_code = AVT_ERR_NONE;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportInfo","Failed to get memory. Pls check!! "));
    }

    for(i = 0; i < MAX_TRANSPORT_STATE_VARS; i++ )
    {
        if(avt_transport_state_values[i]!=NULL)
        {
            (void)UMR_MEM_POOL_FreeMemory((void*)avt_transport_state_values[i]);
            avt_transport_state_values[i] = NULL;
        }
    }

    return err_code;
}

static SYSTEM_STATUS UMR_AVT_GetDeviceCapabilities(SYSTEMUTIL_XML_Node_t resp_element)
{
    ULONG    err_code       = AVT_ERR_ACTION_FAILED;

    /*set up XML document for response */
    if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                              (const DOMString)"PlayMedia",
                                                              (const DOMString)"NONE" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetDeviceCapabilities","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                              (const DOMString)"RecMedia",
                                                              (const DOMString)"NONE" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetDeviceCapabilities","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                              (const DOMString)"RecQualityModes",
                                                              (const DOMString)"NOT_IMPLEMENTED" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetDeviceCapabilities","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
    }
    else
    {
        err_code = AVT_ERR_NONE;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_GetDeviceCapabilities", "err code %lu", err_code));
    return err_code;
}

static SYSTEM_STATUS UMR_AVT_GetTransportSettings(SYSTEMUTIL_XML_Node_t resp_element)
{
    ULONG    err_code       = AVT_ERR_ACTION_FAILED;

    /*set up XML document for response */
    if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                              (const DOMString)"PlayMode",
                                                              (const DOMString)"NORMAL" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportSettings","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                              (const DOMString)"RecQualityMode",
                                                              (const DOMString)"NOT_IMPLEMENTED" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetTransportSettings","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
    }
    else
    {
        err_code = AVT_ERR_NONE;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_GetTransportSettings", "err code %lu", err_code));
    return err_code;
}

static SYSTEM_STATUS UMR_AVT_GetCurrentTransportActions(SYSTEMUTIL_XML_Node_t resp_element)
{
    ULONG    err_code       = AVT_ERR_ACTION_FAILED;
    char    *avt_uri_state_names = "CurrentTransportActions";
    char    *avt_uri_state_values = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_GetMediaInfo_Ext", "Called by task %03lu", CORE_GET_TASK_ID));

    if(NULL != resp_element)
    {
    avt_uri_state_values = (char*)UMR_MEM_POOL_AllocateMemory((ULONG)256);

    if(NULL != avt_uri_state_values)
    {
        if(SSM_STATUS_OK != SSM_UPNP_Device_Service_GetStateVariablesAsStrings(g_avt_service_handle,
                                                                                NUM_STATE_VARS_ONE,
                                                                                (char **)&avt_uri_state_names,
                                                                                (char **)&avt_uri_state_values))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetMediaInfo_Ext", "Failed in call to SSM_UPNP_Device_Service_GetStateVariablesAsStrings"));
        }
        else
        {
             /*set up XML document for response */
            if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(resp_element,
                                                                      (const DOMString)"Actions",
                                                                      (const DOMString)avt_uri_state_values ))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetCurrentTransportActions","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            }
            else
            {
                err_code = AVT_ERR_NONE;
            }
        }

        (void)UMR_MEM_POOL_FreeMemory((void*)avt_uri_state_values);
        avt_uri_state_values = NULL;
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetCurrentTransportActions", "Could not allocate memory for avt_uri_state_values !"));
    }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_GetCurrentTransportActions", "err code %lu", err_code));
    return err_code;
}

/*******************************************************************************
*  Function     : UMR_AVT_GetInfo
*
*  Description  : Gets the result in xml format for all the get actions.
*
*  Parameters   : action_request, action_result, cookie, action_name
*.
*******************************************************************************/
SYSTEM_STATUS UMR_AVT_GetInfo(SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              void* cookie,
                              char *action_name)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    ULONG l_action_status       = AVT_ERR_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_GetInfo", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((action_name!=NULL) && (action_request != NULL) && (action_result != NULL))
    {
        if(SYSTEM_STATUS_OK != AVT_Create_ResponseXMLDoc(action_result,
                                                            &l_response_element,
                                                            action_name))
        {
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetInfo","Failed in call to UMR_XML_UTIL_AppendNewChildElementNS"));
        }
        else if(strcmp("GetTransportInfo", (const char*)action_name) == 0)
        {
            l_action_status = UMR_AVT_GetTransportInfo((SYSTEMUTIL_XML_Node_t)l_response_element);
        }
        else if(strcmp("GetDeviceCapabilities", (const char*)action_name) == 0)
        {
            l_action_status = UMR_AVT_GetDeviceCapabilities((SYSTEMUTIL_XML_Node_t)l_response_element);
        }
        else if(strcmp("GetTransportSettings", (const char*)action_name) == 0)
        {
            l_action_status = UMR_AVT_GetTransportSettings((SYSTEMUTIL_XML_Node_t)l_response_element);
        }
        else if(strcmp("GetCurrentTransportActions", (const char*)action_name) == 0)
        {
            l_action_status = UMR_AVT_GetCurrentTransportActions((SYSTEMUTIL_XML_Node_t)l_response_element);
        }
        else
        {
            l_action_status = AVT_ERR_INVALID_ACTION;
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_GetInfo","Action request not supported!"));
        }
        if(AVT_ERR_NONE != l_action_status)
        {
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        (void)UMR_AVT_SetResponseToSsm(action_request, action_result, cookie, (const char*)action_name, l_action_status);
    }
    else
    {
        l_status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GetInfo", \
            "ERROR: FATAL: Cannot notify to SSM UPNP as well. NULL inputs !!! "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_GetInfo", "Return status = 0x%X", l_status));
    return l_status;
}

SYSTEM_STATUS UMR_AVT_SetResponseToSsm(SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void* cookie,
                                    const char *action_name,
                                    ULONG err_code)
{
    SYSTEM_STATUS status  = SYSTEM_STATUS_NOT_OK;
    char    *error_text   = "ERROR_UNKNOWN";

    if( g_avt_service_handle != UMR_AVT_SERVICE_HDL_INVALID)
    {
        /* get error string */
        error_text = UMR_AVT_GetErrorFromCode(err_code);
        /*Notify SSM of action results */
        if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_avt_service_handle,
                                                                  action_name,
                                                                  action_request,
                                                                  action_result,
                                                                  (int32_t *)&err_code,
                                                                  &error_text,
                                                                  cookie ))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_AVT_SetResponseToSsm", \
                    "ERROR: FATAL: Failed notify SSM of action error!"));
        }
        else
        {
            status = SYSTEM_STATUS_OK;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_SetResponseToSsm", \
            "ERROR: FATAL: g_avt_service_handle is invalid. Cant Notify SSM Upnp !"));
    }

    return status;
}

