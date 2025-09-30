/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     : Rendering Control Service
*  File Name                : umr_rcs_actions.c
*  Author                       : Sujit P
*  Originated               : 16/01/2012
*
*  Description              : Action handlers and processing for RCS actions
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */

#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "ucos.h"
#include "coretask.h"
#include "coredbg.h"
#include "api_cmm.h"
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "ssm_upnp_device.h"
#include "descutils.h"
#include "api_upnp.h"
#include "umr.h"
#include "umr_rcs.h"
#include "umr_rcs_priv.h"
#include "umr_rcs_actions.h"
#include "umr_xml_util.h"
#include "apievent.h"
#include "upnp_mgr.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define NSURI_UPNP_RCS_V2 (const DOMString)("urn:schemas-upnp-org:service:RenderingControl:2")
static const char *RCS_LASTCHANGE_STATE_VAR = "LastChange";

extern MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;
extern SSM_UPNP_ServiceHdl g_rcs_service_handle;


/* ********************************************************************
    The following will be updated on updtaes from EPGE for the following reasons.
    1) UPNP state variable cannot be relied as they don't maintain separate variables for each channel. They only maintain the latest
        channel and volume. If we follow his we have tw problems.
        a) We will need to generate lastChange documet each time ther is any update. This requires that we create doc if it does not exist. If it exists,
            we will have to parse XML, see if that attribute exists/ changed and update it.
        b) In case we get a GetVolumeDB request for some channel which is  not saved inthe UPNP state variable now, we wil have to go to
            engine. So basically we will have many events being sent for engine.

    Instead, we will maintain these state variables locally. These are not mandatory state variables and can be mainted by us. On each update triggered
    either by out request or remote from user,engine calls  API_RCS_UpdateStatus. We will update the mute/ volume value for the respective channel and
    maintain a flag that it si updated. Also we start the lastChange moderation timer. At end ot 0.2 sec, when the timer expires, we will create only one document,
    at one shot with all the updated variables and their values.
    Advantages:
        a) lastChanage document needs to be created only once when we really want to send it out. We dont have to repeatedly parse and see if any entry
        in document has changed.
        b) We dont need to go to engine to get mute/volume values. They are readily present with us with latest values and we can send response
        to SSM UPNP directly.
**********************************************************************/

static UMR_RCS_AUDIO_STATE_VARIABLE f_rcs_mute_value[RCS_NUM_CHANNELS_SUPPORTED] = {{"0",0}
#ifdef RCS_FUTURE_SUPPORT
        ,{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0}
#endif
};

static UMR_RCS_AUDIO_STATE_VARIABLE f_rcs_volume_db_value[RCS_NUM_CHANNELS_SUPPORTED] = {{"0",0}
#ifdef RCS_FUTURE_SUPPORT
        ,{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0}
#endif
};

static UMR_RCS_AUDIO_STATE_VARIABLE f_rcs_volume_db_min_range[RCS_NUM_CHANNELS_SUPPORTED] = {{"0",0}
#ifdef RCS_FUTURE_SUPPORT
        ,{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0}
#endif
};

static UMR_RCS_AUDIO_STATE_VARIABLE f_rcs_volume_db_max_range[RCS_NUM_CHANNELS_SUPPORTED] = {{"0",0}
#ifdef RCS_FUTURE_SUPPORT
        ,{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0},{"0",0}
#endif
};

static char *f_rcs_audio_channel_names[RCS_NUM_CHANNELS_SUPPORTED] = { "Master"
#ifdef RCS_FUTURE_SUPPORT
        ,{"LF"},{"RF"},{"CF"},{"LFE"},{"LS"},{"RS"},{"LFC"},{"RFC"},{"SD"},{"SL"},{"SR"},{"T"}.{"B"}
#endif
};

static bool f_rcs_pending_set_action_response = false;

extern OS_EVENT *APP_EV_QUEUE;
extern SYSTEMITC_API_QUEUE   f_umr_queue_handle;

UMR_RCS_PL_ACTION_REQUEST  rcs_pending_req = {0};
static SYSTEM_STATUS UMR_RCS_ProcessMuteStatusUpdate(UBYTE * resp_desc);
static SYSTEM_STATUS UMR_RCS_ProcessVolumeDBStatusUpdate(UBYTE * resp_desc);
static SYSTEM_STATUS UMR_RCS_ProcessVolumeDBRangeStatusUpdate(UBYTE * resp_desc);
static SYSTEM_STATUS UMR_RCS_ProcessSetResponse(UBYTE * resp_desc);
static SYSTEM_STATUS UMR_RCS_ProcessStatusUpdate(UBYTE * resp_desc);
static void UMR_RCS_CommandAcceptanceTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);
static void UMR_RCS_LastChangeTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);
static uint32_t UMR_RCS_SendSetCommandToEngine(UMR_EVENT event, void *payload);
static SYSTEM_STATUS UMR_RCS_UpdateLastChangedAudioState(const DOMString rcs_var_type,SYSTEMUTIL_XML_Document_t *target_doc,SYSTEMUTIL_XML_Element_t * target_node,UMR_RCS_AUDIO_STATE_VARIABLE * rcs_audio_state_var);
static SYSTEM_STATUS UMR_RCS_ProcessPendingAction(void);
static SYSTEM_STATUS UMR_RCS_startLastChangeVariableTimer(void);
static int UMR_RCS_GetValidAudioChannel(char * rcs_channel_name);
static ULONG UMR_RCS_CheckValidInstanceID(void *payload);
static SYSTEM_STATUS UMR_RCS_AddPayloadToLocalQ(UMR_EVENT event,void * payload);

static int32_t GetInt32FromString(const DOMString str, int32_t *val);
static BOOL UMR_RCS_ISQEmpty(void);
static BOOL UMR_RCS_ISQFull(void);
static STATUS ValidateBooleanString (const char *boolean_string, UBYTE *value);

static int f_rcsqCount = 0;
static UMR_EVENT_QUEUE *f_rcsqFront =  NULL;
static UMR_EVENT_QUEUE *f_rcsqEnd =  NULL;

#define RCS_MAX_LOCAL_Q_COUNT 5
#define RCS_MAX_BOOLEAN_STRING_LENGTH 6


/*--------------------------------------------
             UMR_RCS_ActionGetHandler
--------------------------------------------*/
/*!
    \brief
         Action handler for GET actions
        Posts event to process in UMRcontecxt
    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return
*/

void UMR_RCS_ActionGetHandler(UMR_EVENT event,void *payload)
{
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    int32_t l_action_status   = 0;
    const char l_token[] = "u:";
    char *l_action_name = NULL;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;
    char *                       l_error_str = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Entry"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        l_action_name = MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256U);
    }

    if ((rcs_payload != NULL) && (rcs_payload->action_name != NULL) && (l_action_name != NULL))
    {
        (void)strcpy(l_action_name, l_token);
        (void)strcat(l_action_name, (const char *)rcs_payload->action_name);
        (void)strcat(l_action_name, "Response");
        if (!SYSTEM_STATUS_IS_OK(UMR_XML_RCS_AppendNewChildElementNS(
                                                          rcs_payload->action_result,
                                                          (const DOMString)l_action_name,
                                                          (const DOMString)"xmlns:u",
                                                          (const DOMString)NSURI_UPNP_RCS_V2,
                                                          &l_response_element)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Failed in call to UMR_XML_UTIL_AppendNewChildElementNS"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        else
        {
            l_action_status = UMR_RCS_CheckValidInstanceID(payload);

            if (RCS_NO_ERROR == l_action_status)
            {
                switch (event)
                {
                    case UMR_EV_RCS_ACTION_GETMUTE:
                        l_action_status = UMR_RCS_GenerateGetMuteResponse(rcs_payload->action_request,l_response_element);
                        break;
                    case UMR_EV_RCS_ACTION_GETVOLUMEDB:
                        l_action_status = UMR_RCS_GenerateGetVolumeDBResponse(rcs_payload->action_request,l_response_element);
                        break;
                    case UMR_EV_RCS_ACTION_GETVOLUMEDB_RANGE:
                        l_action_status = UMR_RCS_GenerateGetVolumeDBRangeResponse(rcs_payload->action_request,l_response_element);
                        break;
                    default:
                        break;
                }
            }
        }


        if(g_rcs_service_handle != UMR_RCS_SERVICE_HDL_INVALID)
        {
            /*Notify SSM of action results */
            l_error_str = UMR_RCS_GetErrorStringFromErrorCode(l_action_status);
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","UPnP Error 0x%x %s!",l_action_status,l_error_str));
            if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_rcs_service_handle ,
                                                               (const char*)rcs_payload->action_name,
                                                                rcs_payload->action_request,
                                                                rcs_payload->action_result,
                                                                &l_action_status,
                                                                &l_error_str,
                                                                rcs_payload->cookie ))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Failed notify SSM of action error!"));
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UPNP action  error %s",l_error_str));
            }
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Problem with action name. Should not come here if correct callback is invoked"));
    }
    if (l_action_name != NULL)
    {
        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_action_name)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Unable to free l_action_name"));
        }
        l_action_name = NULL;
    }
    /*Free payload allocated in UMR_RCS_ActionCB*/
    if (payload != NULL)
    {
        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Unable o free memory"));
        }
        payload = NULL;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ActionGetHandler","Exit l_action_status = %d",l_action_status));
}

/*--------------------------------------------
             UMR_RCS_GenerateGetMuteResponse
--------------------------------------------*/
/*!
    \brief
         Generates response for GETMute action. We just return prepare XML based on our state variables.

    <u:GetMuteResponse xmlns:u="urn:schemas-upnp-org:service:RenderingControl:2">
    <CurrentMute>0</CurrentMute>
    </u:GetMuteResponse>

    \param[in]  rcs_action_req   action request
    \param[out  rcs_resp_elem   response element with generated XML
    \return         int32   upnp action status
*/
int32_t UMR_RCS_GenerateGetMuteResponse(SYSTEMUTIL_XML_Node_t rcs_action_req,SYSTEMUTIL_XML_Element_t  rcs_resp_elem)
{
    int32_t l_action_status      = RCS_NO_ERROR;
    const DOMString             l_audio_channel_name        = NULL;
    int                         l_audio_channel = RCS_CHANNEL_INVALID;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_GenerateGetMuteResponse","Entry"));
    l_audio_channel_name = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_action_req->ownerDocument,(const DOMString)("Channel"));
    if (RCS_CHANNEL_INVALID == (l_audio_channel = UMR_RCS_GetValidAudioChannel((char *)l_audio_channel_name)))
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_GenerateGetMuteResponse","Invalid Channel - Right now we support only master"));
        l_action_status = RCS_ERROR_INVALID_CHANNEL;
    }
    else
    {
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)rcs_resp_elem,
                                                      (const DOMString)"CurrentMute",
                                                      (const DOMString) f_rcs_mute_value[l_audio_channel].stateValue))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_GenerateGetMuteResponse","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_GenerateGetMuteResponse","Response generated successfully"));
            l_action_status = RCS_NO_ERROR;
        }
    }

    /* CQ 1479510 */
    if(NULL != l_audio_channel_name)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_audio_channel_name);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_GenerateGetMuteResponse","EXIT l_action_status %d",l_action_status));
    return l_action_status;

}

/*--------------------------------------------
             UMR_RCS_GenerateGetVolumeDBResponse
--------------------------------------------*/
/*!
    \brief
         Generates response for GetVolumeDB action. We just return prepare XML based on our state variables.


    <u:GetVolumeDBResponse xmlns:u="urn:schemas-upnp-org:service:RenderingControl:2">
    <CurrentVolume>0</CurrentVolume>
    </u:GetVolumeDBResponse>


    \param[in]  rcs_action_req   action request
    \param[out  rcs_resp_elem   response element with generated XML
    \return         int32_t upnp action status
*/
int32_t UMR_RCS_GenerateGetVolumeDBResponse(SYSTEMUTIL_XML_Node_t rcs_action_req,SYSTEMUTIL_XML_Element_t  rcs_resp_elem)
{
    int32_t l_action_status      = RCS_NO_ERROR;
    const DOMString             l_audio_channel_name        = NULL;
    int                         l_audio_channel = RCS_CHANNEL_INVALID;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBResponse","ENTRY"));
    l_audio_channel_name = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_action_req->ownerDocument,(const DOMString)("Channel"));
    if (RCS_CHANNEL_INVALID == (l_audio_channel = UMR_RCS_GetValidAudioChannel((char *)l_audio_channel_name)))
    {
        UMR_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBResponse","Invalid Channel - Right now we support only master"));
        l_action_status = RCS_ERROR_INVALID_CHANNEL;
    }
    else
    {
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)rcs_resp_elem,
                                                          (const DOMString)"CurrentVolume",
                                                          (const DOMString) f_rcs_volume_db_value[l_audio_channel].stateValue))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBResponse","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBResponse","Response generated successfully"));
            l_action_status = RCS_NO_ERROR;
        }
    }

    /* CQ 1479510 */
    if(NULL != l_audio_channel_name)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_audio_channel_name);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBResponse","EXIT l_action_status %d",l_action_status));
    return l_action_status;

}

/*--------------------------------------------
             UMR_RCS_GenerateGetVolumeDBRangeResponse
--------------------------------------------*/
/*!
    \brief
         Generates response for GetVolumeDBRange action. We just return prepare XML based on our state variables.

    <u:GetVolumeDBRangeResponse xmlns:u="urn:schemas-upnp-org:service:RenderingControl:2">
    <MinValue>0</MinValue>
    <MaxValue>0</MaxValue>
    </u:GetVolumeDBRangeResponse>

    \param[in]  rcs_action_req   action request
    \param[out  rcs_resp_elem   response element with generated XML
    \return         int32_t upnp action status
*/
int32_t UMR_RCS_GenerateGetVolumeDBRangeResponse(SYSTEMUTIL_XML_Node_t rcs_action_req,SYSTEMUTIL_XML_Element_t  rcs_resp_elem)
{
    int32_t l_action_status      = RCS_NO_ERROR;
    const DOMString             l_audio_channel_name        = NULL;
    int                         l_audio_channel = RCS_CHANNEL_INVALID;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBRangeResponse","ENTRY"));
    l_audio_channel_name = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_action_req->ownerDocument,(const DOMString)("Channel"));
    if (RCS_CHANNEL_INVALID == (l_audio_channel = UMR_RCS_GetValidAudioChannel((char *)l_audio_channel_name)))
    {
        UMR_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBRangeResponse","Invalid Channel - Right now we support only master"));
        l_action_status = RCS_ERROR_INVALID_CHANNEL;
    }
    else
    {
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)rcs_resp_elem,
                                                              (const DOMString)"MinValue",
                                                              (const DOMString) f_rcs_volume_db_min_range[l_audio_channel].stateValue))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBRangeResponse","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)rcs_resp_elem,
                                                              (const DOMString)"MaxValue",
                                                              (const DOMString) f_rcs_volume_db_max_range[l_audio_channel].stateValue))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBRangeResponse","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBRangeResponse","Response generated successfully"));
            l_action_status = RCS_NO_ERROR;
        }
    }

    /* CQ 1479510 */
    if(NULL != l_audio_channel_name)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_audio_channel_name);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_GenerateGetVolumeDBRangeResponse","EXIT l_action_status %d",l_action_status));
    return l_action_status;

}

/*--------------------------------------------
             UMR_RCS_CheckValidInstanceID
--------------------------------------------*/
/*!
    \brief
         Check if the instance id is valid in the request. Currently we support only instanceID 0
    \param[in]  payload
    \param[out
    \return         error status if invalid/ else success*/
static ULONG UMR_RCS_CheckValidInstanceID(void *payload)
{
    const DOMString     l_instance_id = NULL;
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    int32_t l_action_status      = RCS_NO_ERROR;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_CheckValidInstanceID","ENTRY"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        l_instance_id = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_payload->action_request->ownerDocument,(const DOMString)("InstanceID"));
        if((l_instance_id != NULL) )
        {
            if (0 != strcmp("0",(const char *)l_instance_id))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_CheckValidInstanceID", \
                "InstanceID NOT equal to 0. We support only 0"));
                l_action_status = RCS_ERROR_INVALID_INSTANCE_ID;
            }

            /* CQ 1479510 */
            (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_instance_id);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_CheckValidInstanceID", \
            "InstanceID not found"));
            l_action_status = RCS_ERROR_INVALID_INSTANCE_ID;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_CheckValidInstanceID", \
            "NULL input"));
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_CheckValidInstanceID","EXIT l_action_status %d",l_action_status));
    return l_action_status;
}

/*--------------------------------------------
             UMR_RCS_ActionListPresetHandler
--------------------------------------------*/
/*!
    \brief
         Action handler for ListPreset actions
        Will generate ListPresetsResponse xml with FactoryDefauls as the only supported preset.

        <u:ListPresetsResponse xmlns:u="urn:schemas-upnp-org:service:RenderingControl:2">
        <CurrentPresetNameList>FactoryDefaults</CurrentPresetNameList>
        </u:ListPresetsResponse>

    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return
*/
void UMR_RCS_ActionListPresetHandler(UMR_EVENT event, void *payload)
{
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    int32_t l_action_status      = 0;
    const char l_token[] = "u:";
    char *l_action_name = NULL;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;
    char *l_error_string = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","ENTRY"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        l_action_name = MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256U);
    }

    if ((rcs_payload != NULL) && (rcs_payload->action_name != NULL) && (l_action_name != NULL))
    {
        (void)strcpy(l_action_name, l_token);
        (void)strcat(l_action_name, (const char *)rcs_payload->action_name);
        (void)strcat(l_action_name, "Response");
        if (!SYSTEM_STATUS_IS_OK(UMR_XML_RCS_AppendNewChildElementNS(
                                                                         rcs_payload->action_result,
                                                                         (const DOMString)l_action_name,
                                                                         (const DOMString)"xmlns:u",
                                                                         (const DOMString)NSURI_UPNP_RCS_V2,
                                                                         &l_response_element)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Failed in call to UMR_XML_UTIL_AppendNewChildElementNS"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        else
        {
            l_action_status = UMR_RCS_CheckValidInstanceID(payload);
            if (RCS_NO_ERROR == l_action_status)
            {
                if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                          (const DOMString)"CurrentPresetNameList",
                                                                          (const DOMString)"FactoryDefaults" ))
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    l_action_status = RCS_ERROR_ACTION_FAILED;
                }
                else
                {

                    printf("    UMR_RCS_ActionListPresetHandler  Appended response success\n");
                    l_action_status = RCS_NO_ERROR;
                }
            }
        }
        if( g_rcs_service_handle != UMR_RCS_SERVICE_HDL_INVALID)
        {
            /*Notify SSM of action results */
            l_error_string = UMR_RCS_GetErrorStringFromErrorCode(l_action_status);
            if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_rcs_service_handle ,
                                                                      (const char*)rcs_payload->action_name,
                                                                       rcs_payload->action_request,
                                                                       rcs_payload->action_result,
                                                                       &l_action_status,
                                                                       &l_error_string,
                                                                       rcs_payload->cookie ))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Failed notify SSM of action error!"));
            }
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Problem with action name. Should not come here if correct callback is invoked"));
    }

    if (l_action_name != NULL)
    {
        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_action_name)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Unable to free l_action_name"));
        }
        l_action_name = NULL;
    }
    /*Free payload allocated in UMR_RCS_ActionCB*/
    if (payload != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Unable to Free payload data"));
        }
        payload = NULL;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Exit l_action_status = %d",l_action_status));
}


/*--------------------------------------------
             UMR_RCS_ActionSelectPresetHandler
--------------------------------------------*/
/*!
    \brief
         Action handler for SelectPreset actions
        Will generate SelectPresetResponse xml. As discussed with architect, no action to be taken even
        if user selects preset as FactoryDefaults (same is done in Fusion also).

        <u:SelectPresetResponse xmlns:u="urn:schemas-upnp-org:service:RenderingControl:2"></u:SelectPresetResponse>

    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return
*/
void UMR_RCS_ActionSelectPresetHandler(UMR_EVENT event, void *payload)
{
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    int32_t l_action_status      = 0;
    const char l_token[] = "u:";
    char *l_action_name = NULL;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;
    const DOMString             l_preset_name       = NULL;
    char *l_error_string = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","ENTRY"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        l_action_name = MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256U);
    }

    if ((rcs_payload != NULL) && (rcs_payload->action_name != NULL) && (l_action_name != NULL))
    {
        (void)strcpy(l_action_name, l_token);
        (void)strcat(l_action_name, (const char *)rcs_payload->action_name);
        (void)strcat(l_action_name, "Response");
        if (!SYSTEM_STATUS_IS_OK(UMR_XML_RCS_AppendNewChildElementNS(
                                                                         rcs_payload->action_result,
                                                                         (const DOMString)l_action_name,
                                                                         (const DOMString)"xmlns:u",
                                                                         (const DOMString)NSURI_UPNP_RCS_V2,
                                                                         &l_response_element)))
            {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","Failed in call to UMR_XML_UTIL_AppendNewChildElementNS"));
            l_action_status = RCS_ERROR_ACTION_FAILED;
            }
        else
        {
            l_action_status = UMR_RCS_CheckValidInstanceID(payload);
            if (RCS_NO_ERROR == l_action_status)
            {
                l_preset_name = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_payload->action_request->ownerDocument,(const DOMString)("PresetName"));
                if (l_preset_name != NULL)
                {
                    if (0 == strcmp("FactoryDefaults", (const char*)l_preset_name))
                    {
                        l_action_status = 0;
                        /*As per discussion with architect, we follow Fusion implementation.
                           Nothing needs to be done here, since we do not want to restore factory
                           settings from Companion Device*/
                    }
                    else
                    {
                        l_action_status = RCS_ERROR_INVALID_PRESET_NAME;
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_ActionCB", "Invalid Preset name"));
                    }
                    /* CQ 1479510 */
                    (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_preset_name);
                }
                else
                {
                    l_action_status = RCS_ERROR_INVALID_PRESET_NAME;
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_ActionCB", "Could not extract Preset name"));

                }
            }
        }

        if( g_rcs_service_handle != UMR_RCS_SERVICE_HDL_INVALID)
        {
            /*Notify SSM of action results */
            l_error_string = UMR_RCS_GetErrorStringFromErrorCode(l_action_status);
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","UPnP Error code 0x%x %s ",l_action_status,l_error_string));
            if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_rcs_service_handle ,
                                                                      (const char*)rcs_payload->action_name,
                                                                       rcs_payload->action_request,
                                                                       rcs_payload->action_result,
                                                                       &l_action_status,
                                                                       &l_error_string,
                                                                       rcs_payload->cookie ))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","Failed notify SSM of action error!"));
            }
        }

    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","Problem with action name. Should not come here if correct callback is invoked"));
    }

    if (l_action_name != NULL)
    {
        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_action_name)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","Unable to free l_action_name"));
        }
        l_action_name = NULL;
    }
    /*Free payload allocated in UMR_RCS_ActionCB*/
    if (payload != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","Unable to Free payload data"));
        }
        payload = NULL;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ActionSelectPresetHandler","EXIT l_action_status = %d",l_action_status));
}

/*--------------------------------------------
             UMR_RCS_SendSetCommandToEngine
--------------------------------------------*/
/*!
    \brief
         Will send the SET action command to engine after generating the descriptor as per API spec.
         Event is psted to engine, and on successful post, timer is set for command acceptance response.
         The actual update for SET action will be informed through API_RCS_UpdateStatus. In case of no response
         from engine, timer expires and we generate a fail response to SSM_UPNP
    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return         status
*/
static uint32_t UMR_RCS_SendSetCommandToEngine(UMR_EVENT event, void *payload)
{
    UMR_RCS_PL_RCS_COMMAND   pl_rcs_command = {0};
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    int32_t     l_action_status = RCS_NO_ERROR;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_SendSetCommandToEngine","ENTRY"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        l_action_status = UMR_RCS_ParseGenerateDesc(event,payload, &pl_rcs_command.desc);

        if (l_action_status == RCS_NO_ERROR) /*Success in generating desc. If there was error, error response has already been sent in parse call. So dont worry*/
        {
        /*Success in generating desc. If there was error, error response has already been sent in parsegenerate call. So dont worry*/
        /* Happily send event to Engine*/
            if (OK != OSQEasyPost((void *)&pl_rcs_command,
                              sizeof(pl_rcs_command),
                              APP_EV_QUEUE,
                              OSGetTaskID(),
                              APP_TASK,
                              EV_UMR_RCS_COMMAND))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_SendSetCommandToEngine","Error posting to Engine. Return UPNP failure"));
                l_status = SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_SendSetCommandToEngine","Posted EV_RCS_COMMAND success"));

                rcs_pending_req.action_request  = rcs_payload->action_request;
                rcs_pending_req.action_result   = rcs_payload->action_result;
                memcpy(rcs_pending_req.action_name,rcs_payload->action_name,64);
                rcs_pending_req.cookie = rcs_payload->cookie;
                f_rcs_pending_set_action_response = true;

                /* Set up alarm to monitor if action response is timeout*/
                actionAlarm.is_absolute = false;
                actionAlarm.alarm_data.rel_info.callback = UMR_RCS_CommandAcceptanceTimerExpiry;
                actionAlarm.alarm_data.rel_info.is_repeating = false;
                actionAlarm.alarm_data.rel_info.timeout = UMR_RCS_COMM_ACCP_DELAY;
                /*Pass service handle as user data*/
                actionAlarm.alarm_data.rel_info.user_data = 0;

                if (SYSTEMALARM_Set(&actionAlarm, &g_rcs_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_SendSetCommandToEngine","failed to set timeout for action response event"));
                    g_rcs_comm_accp_alarm_handle = SYSTEMALARM_INVALID_HANDLE;
                    /*Command has been sent to engine. Even if timer fails we canot return error as in error case we will free up descriptor, and if engine processes,
                    it will also free descriptor*/
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_SendSetCommandToEngine", \
                           "SYSTEMALARM_Set() handle = 0x%X", g_rcs_comm_accp_alarm_handle));
                    /* Debug statement */
                }
            }
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_SendSetCommandToEngine", \
               "NULL payload"));
        l_status = SYSTEM_STATUS_NOT_OK;
    }
    if ((l_status != SYSTEM_STATUS_OK) && (l_action_status == RCS_NO_ERROR))
    {
        l_action_status = RCS_ACTION_FAILED;
    }
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_SendSetCommandToEngine","EXIT l_status %d l_action_status %d",l_status,l_action_status));
    return l_action_status;
}


/*--------------------------------------------
             UMR_RCS_ActionSetHandler
--------------------------------------------*/
/*!
    \brief
         Action handler for SET Actions
         Here we have to make sure that we only send one command to engine and next command goes after previous one is processed
         or timed out.
         SO check if there is a pending SET command for which we are awaiting response from engine.
         if pending, then the SET action goes into the RCS Q
         if no pending, SET action directly sent to engine
         If pending action being processed and RCS Q full, then send error response to SSM UPNP as we cannot process this request.
         On reponse / timeout, event is poped from Q and processed.
    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return
*/
void UMR_RCS_ActionSetHandler(UMR_EVENT event,void *payload)
{
    int32_t l_action_status   = RCS_ERROR_ACTION_FAILED;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    BOOL                    bAddedToQ = FALSE;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","ENTRY"));
    if (payload != NULL)
    {
        l_action_status = UMR_RCS_CheckValidInstanceID(payload);
    }

    if (RCS_NO_ERROR == l_action_status)
    {

        if (f_rcs_pending_set_action_response)
        {
            if (UMR_RCS_ISQFull()) /*Q full, so return failure*/
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                /*Add to Q*/
                if (!SYSTEM_STATUS_IS_OK(UMR_RCS_AddPayloadToLocalQ(event,payload)))
                {
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","ERROR - not able to add to Q"));
                    l_status = SYSTEM_STATUS_NOT_OK;
                }
                else
                {
                    bAddedToQ = TRUE;
                    l_status = SYSTEM_STATUS_OK;
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","add to Q success"));
                }
            }
        }
        else
        {
            if (UMR_RCS_ISQEmpty()) /*Q empty, and no pending action , so immediately process event*/
            {
                l_action_status = UMR_RCS_SendSetCommandToEngine(event,payload);
                if (l_action_status == RCS_NO_ERROR)
                {
                    l_status = SYSTEM_STATUS_OK;
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","ERROR - not possible for no pending action and q having elements. Check!!"));
                /*Should not come here, but handling error anyways by adding elem to Q, and calling pendingactionhandler, to trigger popping element from local Q*/
                /*If we dont do this, we will get stuck with elements in Q and no mechanism of triggering them out*/
                /*Add to Q*/
                if (!SYSTEM_STATUS_IS_OK(UMR_RCS_AddPayloadToLocalQ(event,payload)))
                {
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","ERROR - not able to add to Q"));
                    l_status = SYSTEM_STATUS_NOT_OK;
                }
                else
                {
                    bAddedToQ = TRUE;
                    l_status = SYSTEM_STATUS_OK;
                    /*Call pending action handler. This will trigger processpending action to remove element from Q and process.
                    If this also fails, then serious system bug which we canot recover from. Need to resolve that first!!*/
                    UMR_RCS_ProcessPendingAction();
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","add to Q success"));
                }
            }
        }
    }
    /*Send error response only if we were not able to succeed in adding to Q or sending to engine*/
    if ((l_status != SYSTEM_STATUS_OK) || (l_action_status != RCS_NO_ERROR))
    {
        l_status = SYSTEM_STATUS_NOT_OK;
        if (l_action_status == RCS_NO_ERROR) /*return SET failed if no other UPNP error set*/
        {
                l_action_status = RCS_ERROR_ACTION_FAILED;
        }
        l_status |= UMR_RCS_SendSetActionResponse(payload, l_action_status); /*We have to return error anyway, so OR the error*/
    }
    /*Free payload allocated in UMR_RCS_ActionCB. If added to Q, then do not free as it is required to be accessed in ProcessPendingAction and then only freed*/
    if ((payload != NULL) && (!bAddedToQ))
    {
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","Unable to Free payload data"));
        }
        payload = NULL;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ActionSetHandler","EXIT l_status = %d",l_status));
}

/*--------------------------------------------
             UMR_RCS_AddPayloadToLocalQ
--------------------------------------------*/
/*!
    \brief
         Call to create Q element and add the payload to our local RCS Q.
         This is done to serialize the handling of events from SSM_UPNP within UMR

    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/
static SYSTEM_STATUS UMR_RCS_AddPayloadToLocalQ(UMR_EVENT event,void * payload)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    UMR_EVENT_QUEUE_PL *rcs_ev_queue_pl;
    /*Add to Q*/
    rcs_ev_queue_pl = (UMR_EVENT_QUEUE_PL *)MEMMAN_API_AllocStaticP(g_umr_pool_handle,sizeof(UMR_EVENT_QUEUE_PL));
    rcs_ev_queue_pl->event = event;
    rcs_ev_queue_pl->payload = payload;
    if (rcs_ev_queue_pl == NULL)
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_AddPayloadToLocalQ","Unable to allocate memory for payload Q to serialize!!"));
        l_status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(UMR_AddElemToQ(&f_rcsqFront,&f_rcsqEnd,(void **)&rcs_ev_queue_pl,&f_rcsqCount,RCS_MAX_LOCAL_Q_COUNT)))
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_AddPayloadToLocalQ","ERROR - not able to add to Q"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            l_status = SYSTEM_STATUS_OK;
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_AddPayloadToLocalQ","add to Q success"));

        }
    }
    return l_status;
}

/*--------------------------------------------
             UMR_RCS_SendSetActionResponse
--------------------------------------------*/
/*!
    \brief
         Response generation handler for SET Actions.
         Generates XML success/error response. This response only indicates that the command was accepted for processing
         by EPGE. Actual status will be through status updates and they will be notified through lastChange variable update.

    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/

SYSTEM_STATUS UMR_RCS_SendSetActionResponse(void *payload, int32_t l_action_status)
{
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    const char l_token[] = "u:";
    char *l_action_name = NULL;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    char *                   l_error_string = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_SendSetActionResponse","Entry"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        l_action_name = MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256U);
    }

    if ((rcs_payload != NULL) && (rcs_payload->action_name != NULL) && (l_action_name != NULL))
    {
        (void)strcpy(l_action_name, l_token);
        (void)strcat(l_action_name, (const char *)rcs_payload->action_name);
        (void)strcat(l_action_name, "Response");
         if (!SYSTEM_STATUS_IS_OK(UMR_XML_RCS_AppendNewChildElementNS(
                                                                          rcs_payload->action_result,
                                                                          (const DOMString)l_action_name,
                                                                          (const DOMString)"xmlns:u",
                                                                          (const DOMString)NSURI_UPNP_RCS_V2,
                                                                          &l_response_element)))
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_SendSetActionResponse","Unable to create response element"));
             l_status = SYSTEM_STATUS_NOT_OK;
         }
         else
         {
             if( g_rcs_service_handle != UMR_RCS_SERVICE_HDL_INVALID)
             {
                 /*Notify SSM of action results */
                 l_error_string = UMR_RCS_GetErrorStringFromErrorCode(l_action_status);
                 if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_rcs_service_handle ,
                                                                           (const char*)rcs_payload->action_name,
                                                                            rcs_payload->action_request,
                                                                            rcs_payload->action_result,
                                                                            &l_action_status,
                                                                            &l_error_string,
                                                                            rcs_payload->cookie ))
                 {
                     UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_SendSetActionResponse","Failed notify SSM of action error!"));
                     l_status = SYSTEM_STATUS_NOT_OK;
                 }

             }
         }
    }
    if (l_action_name != NULL)
    {
        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_action_name)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ActionListPresetHandler","Unable to free l_action_name"));
        }
        l_action_name = NULL;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_SendSetActionResponse","Exit l_status %d",l_status));
    return l_status;
}


/*--------------------------------------------
             UMR_RCS_ParseGenerateSetMuteDesc
--------------------------------------------*/
/*!
    \brief
         Parse SET MUTE action and generate Descriptor to send to engine
        Posts event to process in UMRcontecxt
    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/
int32_t UMR_RCS_ParseGenerateSetMuteDesc(UMR_EVENT event,void *payload,UBYTE **set_desc)
{
    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    int32_t l_action_status   = RCS_NO_ERROR;
    const DOMString          l_audio_channel_name        = NULL;
    const DOMString          l_mute_str      = NULL;
    int                      l_audio_channel = RCS_CHANNEL_INVALID;
    UBYTE                    mute_val = 0;
    UBYTE *desc = NULL;
    USHORT command_bytes_added = 0;
    USHORT mute_desc_bytes_added = 0;
    USHORT command_desc_len_index = 1;
    USHORT mute_desc_len_index = 3;
    STATUS status = OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","ENTRY"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;

        if (rcs_payload->action_name != NULL)
        {

            l_audio_channel_name = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_payload->action_request->ownerDocument,(const DOMString)("Channel"));

            if (RCS_CHANNEL_INVALID == (l_audio_channel = UMR_RCS_GetValidAudioChannel((char *)l_audio_channel_name)))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","Invalid Channel - Right now we support only master"));
                l_action_status = RCS_ERROR_INVALID_CHANNEL;
            }
            else
            {

                l_mute_str = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_payload->action_request->ownerDocument,(const DOMString)("DesiredMute"));
                if (l_mute_str == NULL)
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","DesiredMute tag missing in request!!!!"));
                    l_action_status = RCS_ERROR_INVALID_ARGS;
                }
                else
                {
                    status = ValidateBooleanString((const char *) l_mute_str, &mute_val);
                    if (status != OK)
                    {
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","Invalid Mute VALUE!!!!"));
                        l_action_status = RCS_ERROR_INVALID_ARGS;
                    }
                }
            }

            if (l_action_status == RCS_NO_ERROR)
            {
                desc = (UBYTE *)UPNP_MGR_MemoryAllocate(RCS_COMMAND_DESC_MAX_SIZE);

                desc[0]         = RCS_COMMAND_SET_MUTE;
                command_bytes_added = RCS_SET_DESC_HEADER_SIZE; /* Start filling in after desc length field. */
                command_bytes_added += RCS_MUTE_DESC_LEN_FIELD_SIZE; /*Fill in after finding the desc details*/

                AddByteToDescriptor(desc,(UBYTE) mute_val, &command_bytes_added);
                mute_desc_bytes_added ++;
                AddByteToDescriptor(desc,(UBYTE) l_audio_channel, &command_bytes_added);
                mute_desc_bytes_added ++;
                AddLongToDescriptor(desc,(ULONG)(rcs_payload->cookie),&command_bytes_added);
                AddByteToDescriptor(desc, (UBYTE)mute_desc_bytes_added, &mute_desc_len_index);
                AddShortToDescriptor(desc, (USHORT)(command_bytes_added -RCS_SET_DESC_HEADER_SIZE) , &command_desc_len_index);
                *set_desc = desc;
            }
        }
        else
        {
            l_action_status = RCS_ERROR_ACTION_FAILED;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","Invalid action!!!!"));
        }
    }
    else
    {
        l_action_status = RCS_ERROR_ACTION_FAILED;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","NULL action!!!!"));
    }

    /* CQ 1479510 */
    if(NULL != l_audio_channel_name)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_audio_channel_name);
    }

    if(NULL != l_mute_str)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_mute_str);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetMuteDesc","Exit action_status %d",l_action_status));
    return l_action_status;
}

/*--------------------------------------------
             UMR_RCS_ParseGenerateSetVolumeDBDesc
--------------------------------------------*/
/*!
    \brief
         Parse SET VOLUME DB action and generate Descriptor to send to engine
        Posts event to process in UMRcontecxt
    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/
int32_t UMR_RCS_ParseGenerateSetVolumeDBDesc(UMR_EVENT event,void *payload,UBYTE ** set_desc)
{

    UMR_RCS_PL_ACTION_REQUEST    *rcs_payload = NULL;
    int32_t l_action_status   = RCS_NO_ERROR;
    const DOMString          l_audio_channel_name        = NULL;
    const DOMString          l_volume_db_str         = NULL;
    int                      l_audio_channel = RCS_CHANNEL_INVALID;
    int32_t             volume_db_val = 0,volume_db_min = 0, volume_db_max = 0;;
    UBYTE * desc = NULL;
    USHORT command_bytes_added = 0;
    USHORT vol_desc_bytes_added = 0;
    USHORT command_desc_len_index = 1;
    USHORT vol_desc_len_index = 3;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetVolumeDBDesc","Entry"));
    if (payload != NULL)
    {
        rcs_payload = (UMR_RCS_PL_ACTION_REQUEST *)payload;
        if (rcs_payload->action_name != NULL)
        {
            l_audio_channel_name = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_payload->action_request->ownerDocument,(const DOMString)("Channel"));

            if (RCS_CHANNEL_INVALID == (l_audio_channel = UMR_RCS_GetValidAudioChannel((char *)l_audio_channel_name)))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetVolumeDBDesc","Invalid Channel - Right now we support only master"));
                l_action_status = RCS_ERROR_INVALID_CHANNEL;
            }
            else
            {
                l_volume_db_str = (const DOMString)UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)rcs_payload->action_request->ownerDocument,(const DOMString)("DesiredVolume"));
                if (l_volume_db_str == NULL)
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetVolumeDBDesc","DesiredVolume tag missing in request!!!!"));
                    l_action_status = RCS_ERROR_ACTION_FAILED;
                }
                else
                {
                    l_action_status = GetInt32FromString(l_volume_db_str,&volume_db_val);
                    l_action_status = GetInt32FromString((const DOMString)f_rcs_volume_db_min_range[l_audio_channel].stateValue,&volume_db_min);
                    l_action_status = GetInt32FromString((const DOMString)f_rcs_volume_db_max_range[l_audio_channel].stateValue,&volume_db_max);
                }
            }
        }
        else
        {
            l_action_status = RCS_ERROR_ACTION_FAILED;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetVolumeDBDesc","invalid action!!!!"));
        }

        if (l_action_status == RCS_NO_ERROR)
        {
            if ((volume_db_val >= volume_db_min ) && (volume_db_val <= volume_db_max))
            {
                desc = (UBYTE *)UPNP_MGR_MemoryAllocate(RCS_COMMAND_DESC_MAX_SIZE);

                desc[0]         = RCS_COMMAND_SET_VOLUMEDB;
                command_bytes_added = RCS_SET_DESC_HEADER_SIZE; /* Start filling in after desc length field. */
                command_bytes_added += RCS_VOL_DESC_LEN_FIELD_SIZE; /*Fill in after finding the desc details*/

                AddShortToDescriptor(desc, volume_db_val, &command_bytes_added);
                vol_desc_bytes_added +=sizeof(USHORT);
                AddByteToDescriptor(desc,(UBYTE) l_audio_channel, &command_bytes_added);
                vol_desc_bytes_added ++;
                AddLongToDescriptor(desc,(ULONG)(rcs_payload->cookie),&command_bytes_added);
                AddByteToDescriptor(desc, (UBYTE)vol_desc_bytes_added, &vol_desc_len_index);
                AddShortToDescriptor(desc, (USHORT)(command_bytes_added -RCS_SET_DESC_HEADER_SIZE) , &command_desc_len_index);
                *set_desc = desc;
            }
            else
            {
                l_action_status = RCS_ERROR_ACTION_FAILED;
            }
        }

    }
    else
    {
        l_action_status = RCS_ERROR_ACTION_FAILED;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetVolumeDBDesc","NULL action!!!!"));
    }

    /* CQ 1479510 */
    if(NULL != l_audio_channel_name)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_audio_channel_name);
    }

    if(NULL != l_volume_db_str)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_volume_db_str);
    }


    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ParseGenerateSetVolumeDBDesc","Exit  action_status %d",l_action_status));
    return l_action_status;
}

/*--------------------------------------------
             UMR_RCS_ParseGenerateDesc
--------------------------------------------*/
/*!
    \brief
         Parse SET action and generate Descriptor to send to engine
        Posts event to process in UMRcontecxt
    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/
int32_t UMR_RCS_ParseGenerateDesc(UMR_EVENT event,void *payload,UBYTE ** set_desc)
{
    int32_t   l_status = RCS_NO_ERROR;

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ParseGenerateDesc","ENTRY"));
    if (payload != NULL)
    {
        switch(event)
        {
            case UMR_EV_RCS_ACTION_SETMUTE:
                l_status = UMR_RCS_ParseGenerateSetMuteDesc(event,payload,set_desc);
                break;
            case UMR_EV_RCS_ACTION_SETVOLUMEDB:
                l_status = UMR_RCS_ParseGenerateSetVolumeDBDesc(event,payload,set_desc);
                break;
            default:
                break;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ParseGenerateDesc","Exit l_status %d",l_status));
    return l_status;
}


/*--------------------------------------------
             UMR_RCS_UpdateLastChangeVariable
--------------------------------------------*/
/*!
    \brief
         Update lastChange variable. It is moderated and evented every 0.2 s when there is some change. The format is as shown below
         All changes within the moderation period are acumulated and only the latest one is sent.

          <?xml version="1.0"?>
         <Event xmlns="urn:schemas-upnp-org:metadata-1-0/RCS/" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:schemaLocation="urn:schemas-upnp-org:metadata-1-0/RCS/ http://www.upnp.org/schemas/av/rcs-event-v1-20060531.xsd">^M
        <InstanceID val="0">
        <Mute channel="Master" val="1"></Mute>
        <VolumeDB channel="Master" val="22"></VolumeDB>
        </InstanceID>
        </Event>

    \param[in]  void
    \return         status
*/
void UMR_RCS_UpdateLastChangeVariable(UMR_EVENT event,void *payload)
{
    SYSTEMUTIL_XML_Document_t lastChangeDoc = NULL;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Element_t event_ele = NULL;
    DOMString str_value;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_UpdateLastChangeVariable","Entry"));
    event = event;
    payload = payload;

    if(SYSTEM_STATUS_OK != UMR_XML_UTIL_RCS_LastChangeDoc_Create(&lastChangeDoc))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_UpdateLastChangeVariable", \
                         "UMR_XML_UTIL_LastChangeDoc_Create() fails"));
        l_status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        event_ele = UMR_XML_UTIL_doc_getFirstElement(lastChangeDoc);

        if (event_ele != NULL)
        {
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createElement(lastChangeDoc,
                                                       (const DOMString)"InstanceID",
                                                       &new_element_node))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangeVariable","Failed in call to SYSTEMUTIL_XML_Document_createElement"));
            }
            else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(new_element_node,
                                                                        (const DOMString)"val",
                                                                        (const DOMString)"0"))
            {
            /*Note : instanceId harcoded to 0 as per requirement. In future (unlikely) in case we wnat to support, then
                   we need to loop over instance Id*/
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangeVariable","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
            }
            else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild(
                                    (SYSTEMUTIL_XML_Node_t)event_ele,
                                    (SYSTEMUTIL_XML_Node_t)new_element_node))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangeVariable","Failed to append item"));
            }
                else
                {
                /*Update all audio state variables that have changed for each channel*/
                l_status = UMR_RCS_UpdateLastChangedAudioState((const DOMString)"Mute",&lastChangeDoc,&new_element_node,f_rcs_mute_value);
                l_status |= UMR_RCS_UpdateLastChangedAudioState((const DOMString)"VolumeDB",&lastChangeDoc,&new_element_node,f_rcs_volume_db_value);
                if (l_status != SYSTEM_STATUS_NOT_OK)
                {
                    str_value = SYSTEMUTIL_XML_DocumenttoString(lastChangeDoc, g_umr_xml_ctx);

                    if(str_value != NULL)
                    {
                        if(SSM_STATUS_OK != SSM_UPNP_Device_Service_SetStateVariablesFromStrings(g_rcs_service_handle,
                                                                          (size_t)1U,
                                                                          &RCS_LASTCHANGE_STATE_VAR,
                                                                          (const char **)&str_value))
                        {
                                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_UpdateLastChangeVariable", \
                                                         "SetStateVariablesFromStrings() fails"));
                                        l_status = SYSTEM_STATUS_NOT_OK;
                        }

                        SYSTEMUTIL_XML_FreeDOMString(str_value, g_umr_xml_ctx);
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_UpdateLastChangeVariable", \
                                     "SYSTEMUTIL_XML_DocumenttoString() fails"));
                        l_status = SYSTEM_STATUS_NOT_OK;
                    }
                }
                }

        }
        SYSTEMUTIL_XML_Document_free(lastChangeDoc);
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_UpdateLastChangeVariable","Exit l_status %d",l_status));
}


/*--------------------------------------------
             UMR_RCS_UpdateLastChangedAudioState
--------------------------------------------*/
/*!
    \brief
         Update lastChange xml document with the audio state changed., volume or mute

         Ex <VolumeDB channel="Master" val=20></VolumeDB>
             <Mute     channel="Master" val=1></Mute>

        See description for f_rcs_mute_value for more details
    \param[in]  void
    \return         status
*/
static SYSTEM_STATUS UMR_RCS_UpdateLastChangedAudioState(const DOMString rcs_var_type,SYSTEMUTIL_XML_Document_t *target_doc,SYSTEMUTIL_XML_Element_t * target_node,UMR_RCS_AUDIO_STATE_VARIABLE * rcs_audio_state_var)
{
    int i_count = 0;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    SYSTEMUTIL_XML_Element_t new_child_element_node;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_UpdateLastChangedAudioState","Entry"));
    for (i_count=0;i_count<RCS_NUM_CHANNELS_SUPPORTED;i_count++)
    {
        if (rcs_audio_state_var[i_count].updated == 1)
        {
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createElement(*target_doc,
                                                   (const DOMString)rcs_var_type,
                                                   &new_child_element_node))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangedMuteState","Failed in call to SYSTEMUTIL_XML_Document_createElement"));
                l_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_child_element_node,
                                                                                (const DOMString)"channel",
                                                                                (const DOMString)f_rcs_audio_channel_names[i_count]))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangedAudioState","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
                l_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_child_element_node,
                                                                                (const DOMString)"val",
                                                                                (const DOMString)rcs_audio_state_var[i_count].stateValue))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangedAudioState","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
                l_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)*target_node,
                                                                            (SYSTEMUTIL_XML_Node_t)new_child_element_node))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_RCS_UpdateLastChangedAudioState","Failed in call to SYSTEMUTIL_XML_Node_appendChild"));
                l_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else
            {
                l_status = SYSTEM_STATUS_OK;
            }
            /*Now that we have populated the lastChange XML, we can reset the update flag , till it is actually updated again on status update from engine*/
            /*The flag is being maintianed only to know what values have changed from previous lastChange update*/
            rcs_audio_state_var[i_count].updated = 0;
        }
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_UpdateLastChangedAudioState","Exit l_status %d",l_status));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_RCS_ProcessMuteStatusUpdate
 *  Description   : Process the status update of Mute status from engine. Parse the descriptor as per API spec,
                and update f_rcs_mute_value
 *
 *  Parameters    :
 *          [in] resp_desc  descriptor with response
 *
 *  Changes       :
 *
 *  Returns       : status
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_RCS_ProcessMuteStatusUpdate(UBYTE * resp_desc)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;
    UBYTE mute_desc_len = 0;
    UBYTE numValues = 0;
    int i_count = 0;
    UBYTE l_channel = RCS_CHANNEL_INVALID;
    UBYTE * mute_resp_desc = NULL;
    UBYTE mute_update_status = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessMuteStatusUpdate","Entry"));
    if (resp_desc != NULL)
    {
        mute_desc_len = resp_desc[RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH];
        numValues = mute_desc_len / (RCS_MUTE_VALUE_LEN + RCS_CHAN_VALUE_LEN);
        UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessMuteStatusUpdate","Mute desc len = %d, num of mute values %d\n",mute_desc_len, numValues));
        /*In case engine in future decides o send muliple updates on one comand, right now numValue is 1 as only one channel is
        updated*/
        mute_resp_desc = &resp_desc[RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH + 1]; /*One byte for mute_desc_len.*/
        for (i_count=0;i_count<numValues;i_count++)
        {
            mute_update_status = *mute_resp_desc++;
            l_channel = *mute_resp_desc++;
            if (l_channel < RCS_NUM_CHANNELS_SUPPORTED)
            {
                memset(f_rcs_mute_value[l_channel].stateValue,0,RCS_MAX_AUDIO_STATE_SIZE);
                sprintf(f_rcs_mute_value[l_channel].stateValue,"%d",mute_update_status);
                f_rcs_mute_value[l_channel].updated = 1;
                ret_status = SYSTEM_STATUS_OK;
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessMuteStatusUpdate", "f_rcs_mute_value %s channel %d updated %d",f_rcs_mute_value[l_channel].stateValue,l_channel,f_rcs_mute_value[l_channel].updated));
            }
            else
            {
                ret_status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_RCS_ProcessMuteStatusUpdate", "Invalid channel in updates status from engine"));
            }
        }
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ProcessMuteStatusUpdate","Exit ret_status %d",ret_status));
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_RCS_ProcessVolumeDBStatusUpdate
 *  Description   : Process the status update of volumeDB status from engine. Parse the descriptor as per API spec,
                and update f_rcs_volume_db_value
 *  Parameters    :
 *          [in] resp_desc  descriptor with response
 *
 *  Changes       :
 *
 *  Returns       : status
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_RCS_ProcessVolumeDBStatusUpdate(UBYTE * resp_desc)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;
    UBYTE volume_db_desc_len = 0;
    UBYTE numValues = 0;
    int i_count = 0;
    UBYTE l_channel = RCS_CHANNEL_INVALID;
    UBYTE * voldb_resp_desc = NULL;
    SHORT volume_update_status = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessVolumeDBStatusUpdate","Entry"));
    if (resp_desc != NULL)
    {
        volume_db_desc_len = resp_desc[RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH];
        numValues = volume_db_desc_len / (RCS_VOLUMEDB_VALUE_LEN + RCS_CHAN_VALUE_LEN);
        /*In case engine in future decides o send muliple updates on one comand, right now numValue is 1 as only one channel is
        updated*/
        UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessVolumeDBStatusUpdate","vol desc len = %d, num of vol values %d\n",volume_db_desc_len, numValues));
        voldb_resp_desc = &resp_desc[RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH + 1]; /*One byte for mute_desc_len.*/
        for (i_count=0;i_count<numValues;i_count++)
        {
            volume_update_status = GET_SHORT(voldb_resp_desc);
            voldb_resp_desc+=2;  /*Two bytes for volume db*/
            l_channel = *voldb_resp_desc++;
            if (l_channel < RCS_NUM_CHANNELS_SUPPORTED)
            {
                memset(f_rcs_volume_db_value[l_channel].stateValue,0,RCS_MAX_AUDIO_STATE_SIZE);
                sprintf(f_rcs_volume_db_value[l_channel].stateValue,"%d",volume_update_status);
                f_rcs_volume_db_value[l_channel].updated = 1;
                ret_status = SYSTEM_STATUS_OK;
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessVolumeDBStatusUpdate", "f_rcs_volume_db_value %s channel %d updated %d",f_rcs_volume_db_value[l_channel].stateValue,l_channel,f_rcs_volume_db_value[l_channel].updated));
            }
            else
            {
                ret_status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_RCS_ProcessVolumeDBStatusUpdate", "Invalid channel in updates status from engine"));
            }
        }
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ProcessVolumeDBStatusUpdate","Exit ret_status %d",ret_status));
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : UMR_RCS_ProcessVolumeDBRangeStatusUpdate
 *  Description   : Process the status update of VolumeDBRange status from engine. Parse the descriptor as per API spec,
                and update f_volume_db_range_value
 *  Parameters    :
 *          [in] resp_desc  descriptor with response
 *
 *  Changes       :
 *
 *  Returns       : status
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_RCS_ProcessVolumeDBRangeStatusUpdate(UBYTE * resp_desc)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;
    UBYTE volume_db_desc_len = 0;
    UBYTE numValues = 0;
    int i_count = 0;
    UBYTE l_channel = RCS_CHANNEL_INVALID;
    UBYTE * voldb_resp_desc = NULL;
    SHORT volume_db_min_update = 0;
    SHORT volume_db_max_update = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessVolumeDBRangeStatusUpdate","Entry"));
    if (resp_desc != NULL)
    {
        volume_db_desc_len = resp_desc[RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH];
        numValues = volume_db_desc_len / (2*RCS_VOLUMEDB_VALUE_LEN + RCS_CHAN_VALUE_LEN);   /* 2*value_len since we have max and min*/
        /*In case engine in future decides o send muliple updates on one comand, right now numValue is 1 as only one channel is
        updated*/
        voldb_resp_desc = &resp_desc[RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH + 1]; /*One byte for mute_desc_len.*/
        for (i_count=0;i_count<numValues;i_count++)
        {
            volume_db_min_update = GET_SHORT(voldb_resp_desc);
            voldb_resp_desc+=2;  /*Two bytes for volume db*/
            volume_db_max_update = GET_SHORT(voldb_resp_desc);
            voldb_resp_desc+=2;  /*Two bytes for volume db*/

            l_channel = *voldb_resp_desc++;
            if (l_channel < RCS_NUM_CHANNELS_SUPPORTED)
            {
                memset(f_rcs_volume_db_min_range[l_channel].stateValue,0,RCS_MAX_AUDIO_STATE_SIZE);
                memset(f_rcs_volume_db_max_range[l_channel].stateValue,0,RCS_MAX_AUDIO_STATE_SIZE);
                sprintf(f_rcs_volume_db_min_range[l_channel].stateValue,"%d",volume_db_min_update);
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessVolumeDBRangeStatusUpdate", "volume_db_range min %s channel %d updated %d",f_rcs_volume_db_min_range[l_channel].stateValue,l_channel,f_rcs_volume_db_min_range[l_channel].updated));
                sprintf(f_rcs_volume_db_max_range[l_channel].stateValue,"%d",volume_db_max_update);
                ret_status = SYSTEM_STATUS_OK;
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessVolumeDBRangeStatusUpdate", "volume_db_range max %s channel %d updated %d",f_rcs_volume_db_max_range[l_channel].stateValue,l_channel,f_rcs_volume_db_max_range[l_channel].updated));
                /*NOTE: We are not updating updateStatus value for min add max value as they are not evented!!*/
            }
            else
            {
                ret_status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_RCS_ProcessVolumeDBRangeStatusUpdate", "Invalid channel in updates status from engine"));
            }
        }
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ProcessVolumeDBRangeStatusUpdate","Exit ret_status %d",ret_status));
    return ret_status;
}

/*--------------------------------------------
             UMR_RCS_GetErrorStringFromErrorCode
--------------------------------------------*/
/*!
    \brief
         Get error string from error code
    \param[in]  error_code
    \paramout]  error string
    \return         status
*/
char* UMR_RCS_GetErrorStringFromErrorCode(const int32_t error_code)
{
    char *rval = "UNKNOWN";
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_RCS_GetErrorStringFromErrorCode", "error_code = 0x%X", error_code));
    switch(error_code)
    {
        case RCS_NO_ERROR:
            rval = "SUCCESS";
            break;
        case RCS_ACTION_FAILED:
            rval = "SET ACTION FAIL";
            break;
        case RCS_ACTION_NOT_ALLOWED:
            rval = "SET ACTION NOT ALLOWED";
            break;
        case RCS_ERROR_ACTION_FAILED:
            rval = "RCS ACTION FAILED";
            break;
        case RCS_ERROR_INVALID_CHANNEL:
            rval = "RCS INVALID CHANNEL";
            break;
        case RCS_ERROR_INVALID_PRESET_NAME:
            rval = "RCS INVALID_PRESET_NAME";
            break;
        case RCS_ERROR_INVALID_INSTANCE_ID:
            rval = "RCS INVALID INSTANCE ID";
            break;
        default:
            break;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_RCS_GetErrorStringFromErrorCode", "rval = %s", rval));
    return rval;
}


/*--------------------------------------------
             UMR_RCS_GetValidAudioChannel
--------------------------------------------*/
/*!
    \brief
         UMR_RCS_GetValidAudioChannel - check if valid audio channel name and reurn value that can be sent to engine
    \param[in]  audio channel name (such as "Master", "LF" etc)
    \return         audio channel number  (such as RCS_CHANNEL_MASTER)
*/
static int UMR_RCS_GetValidAudioChannel(char * rcs_channel_name)
{
    int validChannel = RCS_CHANNEL_INVALID;
    int i_count = 0;

    /*Right now we will support only Mater channel. If not master , then report invalid channel*/
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_GetValidAudioChannel","Entry"));
    if (rcs_channel_name != NULL)
    {

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_GetValidAudioChannel","Requested channel %s",rcs_channel_name));
        for (i_count = 0;i_count<RCS_NUM_CHANNELS_SUPPORTED;i_count++)
        {
            if (strcmp(f_rcs_audio_channel_names[i_count],rcs_channel_name) == 0)
            {
                validChannel = i_count;
                break;
            }
        }

        if (i_count >= RCS_NUM_CHANNELS_SUPPORTED)
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_GetValidAudioChannel", "Channel %s not supported\n"));
        }
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_GetValidAudioChannel","Exit valiChannel %d",validChannel));
    return validChannel;
}


/*--------------------------------------------
             UMR_RCS_ProcessPendingAction
--------------------------------------------*/
/*!
    \brief
        Process any pending SET action.
        NOTE: this is valid only for SET action since we are serializing in CORE to make sure engine gets only
        one command at a time
        We pop from RCS Q if any event exists in Q and process it.
    param [in]
    param[out]
    return status
*/
static SYSTEM_STATUS UMR_RCS_ProcessPendingAction(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    UMR_EVENT_QUEUE_PL* pload = NULL;
    UMR_MESSAGE msg           = {UMR_EV_INVALID, NULL, NULL ,0};
    int32_t l_action_status = RCS_NO_ERROR;
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessPendingAction","Entry"));
    if (UMR_RCS_ISQEmpty()) /*Q empty*/
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessPendingAction", \
                   "No Pending SET action. Return OK"));
        l_status = SYSTEM_STATUS_OK;
    }
    else
    {
        /*Pop event form Q and send to Engine*/
        l_status = UMR_RemoveElemFromQ(&f_rcsqFront,&f_rcsqEnd,(void **)&pload,&f_rcsqCount);
        if ((l_status == SYSTEM_STATUS_OK) && (pload != NULL))
        {
            l_action_status = UMR_RCS_SendSetCommandToEngine(pload->event,pload->payload);
            /*we have to free memory anyway*/
            if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle,pload->payload)))
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "UMR_RCS_ProcessPendingAction","Could not free payload. (Payload in elem from Q)"));
            }

            if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle,pload)))
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "UMR_RCS_ProcessPendingAction","Could not free pload .(Element popped from Q)"));
            }

            if (l_status != SYSTEM_STATUS_OK)
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "UMR_RCS_ProcessPendingAction", "Failed to send command to engine"));
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UMR_RCS_ProcessPendingAction","Sucess processing pending action"));
                pload->payload = NULL;
                pload = NULL;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UMR_RCS_ProcessPendingAction","Unable to get element. Q EMPTY ?"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }

    }

    if (((l_status != SYSTEM_STATUS_OK) || (l_action_status != RCS_NO_ERROR)) && (pload != NULL)) /*Check for plaod to avoid sending out to SSM if pop from Q itself fails*/
    {
        /*Error processing the pending action , due to post failure to engine or descriptor creation failure. SO send error response to SSM_UPNP*/
        l_status |= UMR_RCS_SendSetActionResponse(pload->payload,RCS_ERROR_ACTION_FAILED); /*We have to return error anyway, so OR the error*/
        /*In case of error post messgae to UMR task so that we can have some trigger to pop element out of Q*/
        msg.event = UMR_EV_RCS_PEND_ACTION_TRIGGER;
        msg.payload = NULL;
        msg.handler = UMR_RCS_PendingActionHandler;
        msg.umr_msg_size= sizeof(UMR_MESSAGE);
        if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_ProcessPendingAction", \
               "FAILED to send trigger event Tyring again"));
            /*Case should not happen. If msg post fails, somethng seriously wrong.
            But we cannot keep SSM UPNP blocked waiting for response permanently as timer expiry indicates SET response is not coming.
            Try once more. Calling UMR_RCS_PeningActionHandler directly will become recursive. So post once more. If it stikl fails,
            it is a serious system error from which we cannot recover*/
            if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg)))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_ProcessPendingAction", \
                "FAILED to send trigger event second time. SERIOUS SYSTEM ERROR. No recovery..."));
            }
        }
        else
        {
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessPendingAction", \
                           "Posting comm accp or resp timer event..."));
        }

    }
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessPendingAction","Exit l_status %d",l_status));
    return l_status;
}

/*--------------------------------------------
             UMR_RCS_PendingActionHandler
--------------------------------------------*/
/*!
    \brief
         UMR_RCS_PendingActionHandler is invoked to trigger the local serilaization Q to pop out element for processing.
         Usually UMR_RCS_ProcessResponse is trigerred on SET response / timeout. But during processing , if there is a failure , say to post
         message to engine, then we need a recovery mechanism to pop ou next element from serialization Q.
         So UMR_RCS_PorcessResponse, posts a self message in case of error case, and this handler will again call UMR_RCS_Process.
         The event posting anf handler is to avoid recursive calls of UMR_RCS_Processhandler
    \param[in]  payload   - Both input parameters are dont care.
    \param[in]  l_action_status  action status to generate error
    \return         status
*/
void UMR_RCS_PendingActionHandler(UMR_EVENT event, void *payload)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    if(false == f_rcs_pending_set_action_response)
    {
        l_status = UMR_RCS_ProcessPendingAction();
    }
    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_PendingActionHandler","UMR_RCS_ProcessPendingAction l_status %d\n",l_status));
    /*Nothing else we can do here. All recovery mechasim has already been tried in UMR_RCS_ProcessPendingAction*/
    l_status = l_status; /*pclint */ /*l_status is used only to now in debug if here is an error*/
}

/*--------------------------------------------
             UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler
--------------------------------------------*/
/*!
    \brief
         Invoked when command acceptance timer has expired for SET action, ie egine has not responded.
         So we will send error response to SSM_UPNP.
    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/
void UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler(UMR_EVENT event, void * payload)
{
    SYSTEM_STATUS status               = SYSTEM_STATUS_NOT_OK;
    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler","Entry"));
    event = event; /*pc lint*/
    payload = payload; /*pc lint*/
    status = status; /*pc lint*/
    if (f_rcs_pending_set_action_response == true)
    {
        status = UMR_RCS_SendSetActionResponse(&rcs_pending_req,RCS_ERROR_ACTION_FAILED);
        f_rcs_pending_set_action_response = false; /*Pending request has been cleared*/
        status |= UMR_RCS_ProcessPendingAction(); /*Process next pending SET action if any*/
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler","UMR_RCS_SendSetActionResponse and UMR_RCS_ProcessPendingAction called"));

    }
    else
    {
        status = SYSTEM_STATUS_OK;
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler","f_rcs_pending_set_action_response is false"));
        /*This is to handle race condition. Before response was processed and timer cancelled, timer expires.
            SO this is anyway processed in the UMR task queue. So f_rcs_pending_set_action_response would be false if
            action is processed. So ignore this timout and proceed*/
    }

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler","EXIT status %d",status));
}


/*******************************************************************************
 *
 *  Function Name : UMR_RCS_UpdateStatusHandler
 *  Description   : Update Status received from engine either for some SET action triggered by us OR
                 by some user action from remote (say user presses volume up). Engine informs us and
                 we save the latest values so that we can provide these on GET requests directly.
 *
 *  Parameters    :event
 *                payload
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void UMR_RCS_UpdateStatusHandler(UMR_EVENT event, void* payload)
{
    UMR_RCS_PL_STATUS_UPDATE  *command_payload;
    UBYTE pl_desc_length = 0;
    ULONG resp_cookie = 0;
    command_payload = (UMR_RCS_PL_STATUS_UPDATE *)payload;
    SYSTEM_STATUS retVal = SYSTEM_STATUS_NOT_OK;
    USHORT          bytes_parsed = 0;
    UBYTE       comm_id = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_UpdateStatusHandler","Entry"));

    retVal = retVal; /*pc lint*/ /*this is used for noting return status in case of error*/
    comm_id = RetrieveByteFromDescriptor(command_payload->desc, &bytes_parsed);
    if(RCS_STATUS_SET_RESPONSE == comm_id)
    {
        /*We are interested in reacing the cookie, and not interested in values ahead of it. So just increment parsed bytes*/
        bytes_parsed += RCS_CMD_DESC_LEN; /*2 bytes for length of desctriptor field*/
        bytes_parsed += RCS_STATUS_DATA_LEN;  /*4 bytes for status */
        bytes_parsed += RCS_SET_RESPONSE_PRIVATE_DATA_LEN;  /*12 byte private data*/
        bytes_parsed+= RCS_SET_DESC_HEADER_SIZE;
        pl_desc_length = RetrieveByteFromDescriptor(command_payload->desc, &bytes_parsed);
        bytes_parsed += pl_desc_length;
        resp_cookie = RetrieveLongFromDescriptor(command_payload->desc, &bytes_parsed);

        UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_UpdateStatusHandler","Desc_length = %d  \n",pl_desc_length));

        /*cookie comparison  is to check if the response is for the command we sent. We can have a case
          where we time out, and response for the timed out command just comes afer the timeout.
          In this case we need to identify if this response is really valid for the new comand we have sent to engine*/
        if (resp_cookie == (ULONG)(rcs_pending_req.cookie))
        {
            /* Resetting the ******* comm_accp_timer ******* Timer */
            if(g_rcs_comm_accp_alarm_handle != SYSTEMALARM_INVALID_HANDLE)
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Cancel(g_rcs_comm_accp_alarm_handle)))
                {
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_UpdateStatusHandler",
                            "SYSTEMALARM_Cancel fails for 0x%x",g_rcs_comm_accp_alarm_handle));
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_UpdateStatusHandler",
                            "SYSTEMALARM_Cancel success for 0x%x",g_rcs_comm_accp_alarm_handle));
                }
            }
            retVal = UMR_RCS_ProcessSetResponse(command_payload->desc);
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_UpdateStatusHandler",
                   "UMR_RCS_ProcessSetResponse returns 0x%x",retVal));
            /*NO handling of retVal failure case, since the in UMR_RCS_ProcessSetResponse we are actually making call
               for returning to SSM_UPNP. If that itself fails, nothing more we can do*/
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_UpdateStatusHandler",
                   "IGNORE as this is not a valid reponse for the command we sent"));
        }

    }
    else
    {
        UMR_RCS_ProcessStatusUpdate(command_payload->desc);
    }

    /* Deleting the descriptor received from EPG Engine*/

    if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)command_payload->desc)))
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_RCS_UpdateStatusHandler", \
                         "MEMMAN_API_FreeStaticP() fails "));
    }
    command_payload->desc = NULL;
    if ((payload != NULL))
    {
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_UpdateStatusHandler","Unable to Free payload data"));
        }
        payload = NULL;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_UpdateStatusHandler freed descriptor and payload","Exit"));
}

/*******************************************************************************
 *
 *  Function Name : UMR_RCS_ProcessSetResponse
 *  Description   : Process the SET command response received from engine in response to the SET command (such as SetMute)
 *              Ex:
                <u:SetVolumeDBResponse xmlns:u="urn:schemas-upnp-org:service:RenderingControl:2"></u:SetVolumeDBResponse>
 *  Parameters    :
 *          [in] resp_desc  descriptor with response
 *
 *  Changes       :
 *
 *  Returns       : status
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_RCS_ProcessSetResponse(UBYTE * resp_desc)
{
    SYSTEM_STATUS status       = SYSTEM_STATUS_NOT_OK;
    ULONG comm_accp_status     = 255;
    ULONG errorCode = RCS_NO_ERROR;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessSetResponse","Entry"));
    /*If we have come here, it means cookie is checked and response is valid for the current pending command*/
    if (resp_desc != NULL)
    {
        comm_accp_status = GET_ULONG(&resp_desc[RCS_INDEX_SET_RESPONSE_STATUS]);
        if (comm_accp_status == 0)
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ProcessSetResponse"," Command accepted by engine successfully"));
        }
        else if (comm_accp_status == RCS_ACTION_FAILED)
        {
            errorCode = RCS_ERROR_ACTION_FAILED;
        }
        else if (comm_accp_status == RCS_ACTION_NOT_ALLOWED)
        {
            errorCode = RCS_ERROR_ACTION_FAILED;
        }
        status = UMR_RCS_SendSetActionResponse(&rcs_pending_req,errorCode);
        f_rcs_pending_set_action_response = false;
        status |= UMR_RCS_ProcessPendingAction();
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_ProcessSetResponse","Exit"));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : UMR_RCS_ProcessStatusUpdate
 *  Description   : Process the status update . Called from UMR_RCS_UpdateStatusHandler
 *               Status update processed and we set the lastChange timer for 0.2 sec
 *  Parameters    :
 *          [in] resp_desc  descriptor with response
 *
 *  Changes       :
 *
 *  Returns       : status
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_RCS_ProcessStatusUpdate(UBYTE * resp_desc)
{
    SYSTEM_STATUS status       = SYSTEM_STATUS_NOT_OK;
    UBYTE resp_id   = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessStatusUpdate","Entry"));
    if (resp_desc != NULL)
    {
        resp_id = resp_desc[RCS_INDEX_STATUS_UPDATE_RESPONSE];
        switch(resp_id)
        {
            case RCS_STATUS_MUTE_UPDATE:
                status = UMR_RCS_ProcessMuteStatusUpdate(resp_desc);
                break;

            case RCS_STATUS_VOLUMEDB_UPDATE:
                status = UMR_RCS_ProcessVolumeDBStatusUpdate(resp_desc);
                break;

            case RCS_STATUS_VOLUMEDBRANGE_UPDATE:
                status = UMR_RCS_ProcessVolumeDBRangeStatusUpdate(resp_desc);
                break;

            default:
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UMR_RCS_ProcessStatusUpdate","Invalid response/ update from Engine!!"));
                break;
        }
        if (status == SYSTEM_STATUS_OK)
        {
            if (!SYSTEM_STATUS_IS_OK(UMR_RCS_startLastChangeVariableTimer()))
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UMR_RCS_ProcessStatusUpdate","Failed to set lastChange timer"));
                /*We can still go on, only lastupdate will not go out*/
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_ProcessStatusUpdate","Exit"));
    return status;
}


/**
------------------------
       UMR_RCS_CommandAcceptanceTimerExpiry
-------------------------
   @brief Action response timeout handler used when timer expires. We just send self event to handle this in our context.
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
   @return status
*/
static void UMR_RCS_CommandAcceptanceTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    UMR_MESSAGE msg                    = {UMR_EV_INVALID, NULL, NULL, 0};

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_CommandAcceptanceTimerExpiry","Entry"));
    if(g_rcs_comm_accp_alarm_handle == handle)
    {
        msg.event = UMR_EV_RCS_COMM_ACCP_TIMER_EV;
        msg.payload = &handle;
        msg.handler = UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler;
        msg.umr_msg_size= sizeof(UMR_MESSAGE);
        if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_CommandAcceptanceTimerExpiry", \
                   "FAILED comm accp or resp timer event..."));
            /*Case should not happen. If msg post fails, somethng seriously wrong.
            But we cannot keep SSM UPNP blocked waiting for response permanently as timer expiry indicates SET response is not coming.
            Try once more, esle no recovery if Message post fails. It needs to be investigated for reason of failure.!!*/
            if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg)))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_CommandAcceptanceTimerExpiry", \
                   "FAILED comm accp or resp timer event..second attempt..SERIOUS ISSUE..NO recovery."));
            }

        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_CommandAcceptanceTimerExpiry", \
                       "Posting comm accp or resp timer event..."));
        }
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_CommandAcceptanceTimerExpiry","Exit"));
}

/**
  ------------------------
         UMR_RCS_startLastChangeVariableTimer
  -------------------------

  @brief call to start timer for lastChange state variable as it is moderated at 0.2s
   @param[in] void
   @return status
*/
static SYSTEM_STATUS UMR_RCS_startLastChangeVariableTimer(void)
{
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_startLastChangeVariableTimer","Entry"));
    /* Set up alarm to monitor if action response is timeout*/
    actionAlarm.is_absolute = false;
    actionAlarm.alarm_data.rel_info.callback = UMR_RCS_LastChangeTimerExpiry;
    actionAlarm.alarm_data.rel_info.is_repeating = false;
    actionAlarm.alarm_data.rel_info.timeout = UMR_RCS_LAST_CHANGE_DELAY;
    /*Pass service handle as user data*/
    actionAlarm.alarm_data.rel_info.user_data = 0;
    if (g_rcs_lastchange_alarm_handle == SYSTEMALARM_INVALID_HANDLE)
    {
        if (SYSTEMALARM_Set(&actionAlarm, &g_rcs_lastchange_alarm_handle) != SYSTEMALARM_STATUS_OK)
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_startLastChangeVariableTimer","failed to set timeout for action response event"));
            l_status |= SYSTEM_STATUS_NOT_OK;
            g_rcs_lastchange_alarm_handle = SYSTEMALARM_INVALID_HANDLE;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_startLastChangeVariableTimer","Alarm set successfully"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_startLastChangeVariableTimer","Alarm already RUNNING"));
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_startLastChangeVariableTimer","Exit"));
    return l_status;

}

/**
--------------------------------------
   UMR_RCS_LastChangeTimerExpiry
--------------------------------------
   @brief Action response timeout handler for lastChange timer
            We post self event to process in our context.
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
static void UMR_RCS_LastChangeTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    UMR_MESSAGE msg = {UMR_EV_INVALID, NULL, NULL, 0};
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_LastChangeTimerExpiry","Entry"));
    if(g_rcs_lastchange_alarm_handle == handle)
    {
        msg.event= UMR_EV_RCS_LAST_CHANGE_TIMER_EV;
        msg.payload = (void *)&handle;
        msg.handler = UMR_RCS_UpdateLastChangeVariable;
        msg.umr_msg_size= sizeof(UMR_MESSAGE);
        if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_LastChangeTimerExpiry", \
                       "Posting lastchange timer event..."));
        /*In this case we can do nothing, since it is only eventing. If this fails, next time eventing will go out..hopefully*/
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_LastChangeTimerExpiry", \
                       "Posting lastchange timer event..."));
        }
    /*Timer expired , so reset for next use*/
        g_rcs_lastchange_alarm_handle = SYSTEMALARM_INVALID_HANDLE;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_LastChangeTimerExpiry","Exit"));
}

/**************************************************************************************
 *  Function Name : ValidateBooleanString
 *  Description   : The function validates the input boolean string and returns the
 *                  corresponding value.
 *  Parameters    : [in] *boolean_string : boolean string to be validated
 *                  [in] *value : For "1", "yes" and "true" input, it will be set to 1
 *                                For "0", "no" and "false" input, it will be set to 0
 *
 *  Changes       : None
 *  Returns       : OK on successful validation of input
 *                  NOT_OK if input paramter is incorrect or input string is unexpected
 ***************************************************************************************/
static STATUS ValidateBooleanString (const char *boolean_string, UBYTE *value)
{
    STATUS status = NOT_OK;
    UBYTE bool_str[RCS_MAX_BOOLEAN_STRING_LENGTH]={0};
    UBYTE i = 0;
    UBYTE boolean_string_len = 0;

    if ((boolean_string != NULL) && (value != NULL))
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ValidateBooleanString", \
                       "Input boolean string = %s ",boolean_string));

        boolean_string_len = strlen(boolean_string);

        if (boolean_string_len < RCS_MAX_BOOLEAN_STRING_LENGTH)
        {
            for(i = 0; i < boolean_string_len ; i++)
            {
                bool_str[i] = (char)tolower(boolean_string[i]);
            }

            if ((0 == strcmp((const char *)bool_str, (const char *)"0"))
             || (0 == strcmp((const char *)bool_str, (const char *)"no"))
             || (0 == strcmp((const char *)bool_str, (const char *)"false")))
            {
                *value = 0;
                status = OK;
            }
            else if ((0 == strcmp((const char *)bool_str, (const char *)"1"))
                  || (0 == strcmp((const char *)bool_str, (const char *)"yes"))
                  || (0 == strcmp((const char *)bool_str, (const char *)"true")))
            {
                *value = 1;
                status = OK;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateBooleanString", \
                       "Input string of incorrect length! %d ",boolean_string_len));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateBooleanString", \
                   "Input parameter(s) invalid "));

    }

    return status;
}
static int32_t GetInt32FromString(const DOMString str, int32_t *val)
{
    int32_t rcs_err = RCS_NO_ERROR;

    if (sscanf((const char *)str, "%d", val) != 1)
    {
        rcs_err = RCS_ERROR_INVALID_ARGS;
    }

    return rcs_err;
}

/*--------------------------------------------
             UMR_RCS_ISQEmpty
--------------------------------------------*/
/*!
    \brief
         Check if rcs Q is empty
    \param[in]  void
    \param[out]
    \return bool
*/
static BOOL UMR_RCS_ISQEmpty(void)
{
    return (BOOL)(f_rcsqCount == 0);
}

/*--------------------------------------------
             UMR_RCS_ISQFull
--------------------------------------------*/
/*!
    \brief
         Check if rcs Q is full
    \param[in]  void
    \param[out]
    \return bool
*/
static BOOL UMR_RCS_ISQFull(void)
{
    return (BOOL)(f_rcsqCount >= RCS_MAX_LOCAL_Q_COUNT);
}

#ifdef TEST_UMR_RCS
void TEST_UMR_RCS_CommandAcceptanceTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    UMR_RCS_CommandAcceptanceTimerExpiry(handle, data);
}

void TEST_UMR_RCS_LastChangeTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    UMR_RCS_LastChangeTimerExpiry(handle, data);
}

#endif

