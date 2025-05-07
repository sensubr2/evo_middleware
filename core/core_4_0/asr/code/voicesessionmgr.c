/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    ASR
*  File Name           :    voicesession.c
*  Author              :    Vasundhara Kamat
*  Originated          :    14/03/2017 13:35:55
*
*  Description         :    Implements the session related functionality for Voice recognition
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Mar 14 2017 15:39:58  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* Intermodule includes */
#include "coredbg.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_voice_recog.h"
#include "apigui.h"


/* Intramodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#include "vr_api.h"
#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "audio_dev_interface.h"
#include "voicesession.h"
#include "voicesessionmgr.h"
#include "voicerecogtask.h"
#include "voicepluginevent.h"
#include "voicesourceevent.h"

/* Static Methods */
static STATUS ActionVRResponse(void *payload);
static STATUS ActionVRFinalResponse(void *payload);
static STATUS ActionConnectionStatus(void *payload);
static STATUS ActionVoiceStart(void *payload);
static STATUS ActionBeginOfSpeech(void *payload);
static STATUS ActionConfirmOfSpeech(void *payload);
static STATUS ActionEndOfSpeech(void *payload);
static STATUS ActionStreamingPaused(void *payload);
static STATUS ActionResumeStreaming(void *payload);
static STATUS ActionStreamingComplete(void *payload);
static STATUS ActionVoiceStop(void *payload);
static STATUS ActionProcessAudioDataSrcError(void *payload);
static STATUS ActionStartVoiceRecognition(void *payload);
static STATUS ActionStopVoiceRecognition(void *payload);
static STATUS ActionCancelVoiceRecognition(void *payload);
static STATUS ActionVoiceRecognitionResponse(void *payload);
static STATUS ActionProcessTimerEvent(void *payload);


/*******************************************************************************
 *  Function Name : HandleVrAppEvents
 *  Description   : Handler for processing application related events
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *
 *  Returns       : NONE
 ******************************************************************************/
STATUS HandleVrAppEvents(ULONG event, void *payload)
{
    STATUS ret_status = NOT_OK;

    switch (event)
    {
        case VOICE_EV_START_RECOGNITION:
        {
            ret_status = ActionStartVoiceRecognition(payload);
        }
            break;
        case VOICE_EV_STOP_RECOGNITION:
        {
            ret_status = ActionStopVoiceRecognition(payload);
        }
            break;
        case VOICE_EV_CANCEL_RECOGNITION:
        {
            ret_status = ActionCancelVoiceRecognition(payload);
        }
            break;
        case VOICE_EV_RECOGNITION_RESPONSE:
        {
            ret_status = ActionVoiceRecognitionResponse(payload);
        }
            break;

        default:
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleVrAppEvents","event[%X] not handled", event));
            break;
        }
    }
    return ret_status;
}

/*******************************************************************************
 *  Function Name : HandleVrPluginEvents
 *  Description   : Handler for processing VR plugin related events
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *
 *  Returns       : NONE
 ******************************************************************************/
STATUS HandleVrPluginEvents(ULONG event, void *payload)
{
    STATUS ret_status = NOT_OK;

    switch (event)
    {
        case VOICE_EV_VR_RESPONSE:
        {
            ret_status = ActionVRResponse(payload);
        }
            break;

        case VOICE_EV_VR_FINAL_RESPONSE:
        {
            ret_status = ActionVRFinalResponse(payload);
        }
            break;

        case VOICE_EV_VR_CONNECTION_STATUS:
        {
            ret_status = ActionConnectionStatus(payload);
        }

        default:
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleVrPluginEvents","event[%X] not handled", event));
            ret_status = NOT_OK;
        }
            break;
    }
    return ret_status;
}

/*******************************************************************************
 *  Function Name : HandleAudioSourceEvents
 *  Description   : Handler for processing audio source related events
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *
 *  Returns       : NONE
 ******************************************************************************/
STATUS HandleAudioSourceEvents(ULONG event, void *payload)
{
    STATUS ret_status = NOT_OK;

    switch (event)
    {
        case VOICE_EV_VOICE_START:
        {
            ret_status = ActionVoiceStart(payload);
        }
            break;

        case VOICE_EV_BEGIN_OF_SPEECH:
        {
            ret_status = ActionBeginOfSpeech(payload);
        }
            break;

        case VOICE_EV_CONFIRM_OF_SPEECH:
        {
            ret_status = ActionConfirmOfSpeech(payload);
        }
            break;

        case VOICE_EV_END_OF_SPEECH:
        {
            ret_status = ActionEndOfSpeech(payload);
        }
            break;

        case VOICE_EV_STREAMING_PAUSED:
        {
            ret_status = ActionStreamingPaused(payload);
        }
            break;

        case VOICE_EV_STREAMING_RESUME:
        {
            ret_status = ActionResumeStreaming(payload);
        }
            break;

        case VOICE_EV_STREAMING_COMPLETE:
        {
            ret_status = ActionStreamingComplete(payload);
        }
            break;

        case VOICE_EV_VOICE_STOP:
        {
            ret_status = ActionVoiceStop(payload);
        }
            break;

        case VOICE_EV_AUDIO_DATA_SRC_ERROR:
        {
            ret_status = ActionProcessAudioDataSrcError(payload);
        }
            break;

        case VOICE_EV_AUDIO_DATA_SOURCE_TIMER:
        {
            ret_status = ActionProcessTimerEvent(payload);
        }
            break;

        default:
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleAudioSourceEvents","event[%X] not handled", event));
            ret_status = NOT_OK;
        }
            break;
    }
    return ret_status;
}

/*******************************************************************************
 *  Function Name  : ActionVRResponse
 *  Description       : Handler for VOICE_EV_VR_RESPONSE event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionVRResponse(void *payload)
{
    STATUS status = NOT_OK;
    VR_API_RESPONSE_CB_INFO *pld = (VR_API_RESPONSE_CB_INFO *)payload;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    VOICE_SESSION *session = NULL;
    VR_API_RESPONSE_PARSE_INFO response_info = {0};
    VOICE_RESPONSE response = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionVRResponse","ENTRY!!!"));

    status = VoiceSessionGetObjByReqHandle(pld->request_handle, &session);
    if (status == OK)
    {
        response_info.chunk_handle = pld->chunk_handle;
        response_info.response_handle = session->response_handle;

        vr_status = VR_API_ProcessResponse(session->request_handle, &response_info);
        if (vr_status == VR_API_STATUS_PARTIAL_RESPONSE)
        {
            session->response_id = response_info.response_id;
            session->response_state = VOICE_RESPONSE_PARTIAL;
        }
        else if (vr_status == VR_API_STATUS_OK)
        {
            session->response_id = response_info.response_id;
            response.data_type = VOICE_DATA_TYPE_RESPONSE;
            response.data.voice_response.response_id = session->response_id;
            response.data.voice_response.response_len = response_info.response_size;
            response.data.voice_response.response_status = VOICE_RESPONSE_STATUS_OK;

            VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVRResponse","response_id[%d] response_size[%d]",
                    response_info.response_id, response_info.response_size));

            (session->callback)(session->request_id, &response);
            session->response_state = VOICE_RESPONSE_COMPLETED;
        }
        else
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionVRResponse","VR_API_ProcessResponse: failed, vr_status[%d]", vr_status));
            status = NOT_OK;
        }
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionVRResponse","EXIT!!!"));
    return status;
}


/*******************************************************************************
 *  Function Name  : ActionVRFinalResponse
 *  Description       : Handler for VOICE_EV_VR_FINAL_RESPONSE event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionVRFinalResponse(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE_STATUS voice_status = VOICE_RESPONSE_STATUS_NOT_OK;
    VOICE_RESPONSE response = {0};
    VR_API_FINAL_RESPONSE *pld = (VR_API_FINAL_RESPONSE *)payload;
    VOICE_ERROR_RESPONSE error_response = {VOICE_ERROR_RESP_ID_INVALID};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionVRFinalResponse","ENTRY!!!"));

    status = VoiceSessionGetObjByReqHandle(pld->request_handle, &session);
    if (status == OK)
    {
        voice_status = GetVoiceResponseStatus(pld->response_status);
        if (VOICE_RESPONSE_STATUS_OK == voice_status)
        {
            response.data_type = VOICE_DATA_TYPE_EVENT;
            response.data.voice_event = VOICE_DATA_TRANSACTION_COMPLETED;
        }
        else
        {
            error_response.error_resp_id = ConvertVRErrToVoiceResponseErr(
                                                    pld->error_response.error_id);

            /* Inform client on any status */
            response.data_type = VOICE_DATA_TYPE_RESPONSE;
            response.data.voice_response.response_id = VOICERECOG_INVALID_RESPONSE_TAG;
            response.data.voice_response.response_len = 0;
            response.data.voice_response.response_status = voice_status;
            response.data.voice_response.error_response = &error_response;
        }

        (session->callback)(session->request_id, &response);

        VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVRFinalResponse",
                    "response_status[%d] voice_status[%d] error_resp_id[%d] session_state[%d]",
                    pld->response_status, voice_status,session->session_state,
                    error_response.error_resp_id));

        /* Session is completed as final response has arrived */
        session->session_state = VOICE_SESSION_COMPLETED;
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionVRFinalResponse","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name : ActionVoiceStart
 *  Description   : Handler for Audio data source start notification
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 ******************************************************************************/
static STATUS ActionVoiceStart(void *payload)
{
    USHORT  param_idx = 0;
    STATUS status = NOT_OK;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    ULONG param_mask = 0;
    ULONG *request_id = (ULONG *)payload;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE response = {0};
    VR_API_REQUEST_INFO request = {0,NULL};
    VR_API_REQUEST_PARAM request_params[VOICE_REQUEST_PARAM_MAX] = {{0}};
    VR_API_AUDIO_INPUT audio_input = {VR_API_AUDIO_INPUT_TYPE_BUFFER, {{0}}};
    VR_API_SERVER_INFO server_info = {0};
    VOICE_ERROR_RESPONSE error_response = {VOICE_ERROR_RESP_ID_INVALID};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionVoiceStart","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*request_id,&session);
    if (OK == status)
    {
        response.data_type = VOICE_DATA_TYPE_EVENT;
        response.data.voice_event = VOICE_DATA_START;
        /* Call the application registered call back to notify start */
        session->callback(session->request_id, &response);

        if (session->request_handle == VOICE_SESSION_INVALID_HANDLE)
        {
            request.param = request_params;
            request.num_params = 0;
            param_mask = session->request_param.param_mask;

            /* Triggger the VR sendrequest */
            for (param_idx=0; (param_mask >> param_idx); ++param_idx)
            {
                switch (param_mask & (1<<param_idx))
                {
                    case VOICE_PARAM_TYPE_DEVICE_NAME:
                    {
                        if (VOICE_DATA_DEVICE_RF4CE == session->request_param.device_name)
                        {
                            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_DEVICE_NAME;
                            request_params[request.num_params].param_data = VOICE_DATA_DEVICE_RF4CE_STRING;
                            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","DeviceName[%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                            request.num_params++;
                        }
                    }
                        break;
                    case VOICE_PARAM_TYPE_PREF_LANGUAGE_MODEL:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_DICTATION_LANGUAGE;
                        request_params[request.num_params].param_data = (void *)&session->request_param.language_model;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Language[%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;
                    case VOICE_PARAM_TYPE_CLIENT_ID:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_USER_ID;
                        request_params[request.num_params].param_data = (void *)&session->request_param.client_id;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Client id [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;
                    case VOICE_PARAM_TYPE_APP_INFO:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_SERVER_SETUP;
                        server_info.app_id = (UBYTE *)&session->request_param.app_info.app_id;
                        server_info.app_key = (UBYTE *)&session->request_param.app_info.app_key;
                        request_params[request.num_params].param_data = (void *)&server_info;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","App info [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;
                    case VOICE_PARAM_TYPE_INTERIM_RESPONSE:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_FILTER_STREAMING_RESPONSE;
                        request_params[request.num_params].param_data = (void *)session->request_param.interm_response;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Interm respones [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                    case VOICE_PARAM_TYPE_APP_NAME:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_APP_NAME;
                        request_params[request.num_params].param_data = (void *)&session->request_param.app_name;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","App name [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                    case VOICE_PARAM_TYPE_APP_VERSION:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_APP_VERSION;
                        request_params[request.num_params].param_data = (void *)&session->request_param.app_version;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","App version [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                    case VOICE_PARAM_TYPE_DEVICE_MODEL:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_DEVICE_MODEL;
                        request_params[request.num_params].param_data = (void *)&session->request_param.device_model;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","device_model [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                    case VOICE_PARAM_TYPE_NETWORK_TYPE:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_NETWORK_TYPE;
                        request_params[request.num_params].param_data = (void *)&session->request_param.network_type;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","network_type [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                    case VOICE_PARAM_TYPE_DEVICE_SUBMODEL:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_DEVICE_SUBMODEL;
                        request_params[request.num_params].param_data = (void *)&session->request_param.device_submodel;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Device_submodel [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                    case VOICE_PARAM_TYPE_SUBSCRIBER_ID:
                    {
                        request_params[request.num_params].param_type = VR_API_PARAM_TYPE_SUBSCRIBER_ID;
                        request_params[request.num_params].param_data = (void *)&session->request_param.subscriber_id;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","subscriber_id [%d] [%s]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
                        request.num_params++;
                    }
                        break;

                }
            }

            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_REQUEST_TYPE;
            request_params[request.num_params].param_data = (void *)VR_API_REQUEST_TYPE_ASR;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Req Type [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
            request.num_params++;

            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_IN_CODEC;
            request_params[request.num_params].param_data = (void *)"IMA_ADPCM_16K";
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Voice info [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
            request.num_params++;

            audio_input.type = VR_API_AUDIO_INPUT_TYPE_BUFFER;
            audio_input.data.stream_data.tag_value = session->src_handle;
            audio_input.data.stream_data.clbk = VoiceStreamDataCb;
            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_AUDIO_INFO;
            request_params[request.num_params].param_data = (void *)&audio_input;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Voice recognition cb [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
            request.num_params++;

            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_RESPONSE_CB;
            request_params[request.num_params].param_data = (void *)VoiceResponseCb;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Voice recognition cb [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
            request.num_params++;

            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_FINAL_RESPONSE_STATUS_CB;
            request_params[request.num_params].param_data = (void *)VoiceFinalResponseStatusCB;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Voice recognition cb [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
            request.num_params++;

            request_params[request.num_params].param_type = VR_API_PARAM_TYPE_CONNECTION_STATUS_CB;
            request_params[request.num_params].param_data = (void *)VoiceConnectionStatusCB;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","Connection Request Status cb [%d] [0x%x]",request_params[request.num_params].param_type,request_params[request.num_params].param_data));
            request.num_params++;

            vr_status = VR_API_ConnectionRequest(&request, &session->request_handle);
            if (VR_API_STATUS_OK == vr_status)
            {
                vr_status = VR_API_CreateResponseHandle(session->request_handle, &session->response_handle);
                if (VR_API_STATUS_OK != vr_status)
                {
                    status = NOT_OK;
                    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStart","VR_API_CreateResponseBuffer Failure status[%d]",vr_status));
                }
            }
            else
            {
                status = NOT_OK;
                VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionVoiceStart","VR_API_ConnectionRequest: failed status[%d]",vr_status));
            }

            if (NOT_OK == status)
            {
                response.data_type = VOICE_DATA_TYPE_RESPONSE;
                response.data.voice_response.response_id = 0;
                response.data.voice_response.response_len = 0;
                response.data.voice_response.response_status = GetVoiceResponseStatus(vr_status);
                response.data.voice_response.error_response = &error_response;
                VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionVoiceStart","Error response_status[%d]",response.data.voice_response.response_status));
                (session->callback)(session->request_id, &response);
            }
        }
        else
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionVoiceStart","Session is not freed earlier[%d]",status));
        }
    }
    else
    {
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionVoiceStart","Voice session request Failure[%d]",status));
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionVoiceStart","EXIT!!!"));
    return status;
}


/*******************************************************************************
 *  Function Name  : ActionBeginOfSpeech
 *  Description       : Handler for VOICE_EV_BEGIN_OF_SPEECH event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionBeginOfSpeech(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE response = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionBeginOfSpeech","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*((ULONG *)payload), &session);
    if (status == OK)
    {
        /*  Inform client on speech start  */
        response.data_type = VOICE_DATA_TYPE_EVENT;
        response.data.voice_event = VOICE_DATA_BEGIN_OF_SPEECH;
        (session->callback)(session->request_id, &response);
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionBeginOfSpeech","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name  : ActionConfirmOfSpeech
 *  Description       : Handler for VOICE_EV_CONFIRM_OF_SPEECH event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionConfirmOfSpeech(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE response = {0};
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    VOICE_ERROR_RESPONSE error_response = {VOICE_ERROR_RESP_ID_INVALID};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionConfirmOfSpeech","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*((ULONG *)payload), &session);
    if (status == OK)
    {
        session->is_valid_audio = TRUE;
        /*  Inform client on speech confirm  */
        response.data_type = VOICE_DATA_TYPE_EVENT;
        response.data.voice_event = VOICE_DATA_CONFIRM_OF_SPEECH;
        (session->callback)(session->request_id, &response);

        if (session->streaming_state == VOICE_STREAMING_CONNECTED)
        {
            vr_status = VR_API_SendRequest(session->request_handle);
            if (vr_status == VR_API_STATUS_OK)
            {
                session->streaming_state = VOICE_STREAMING_STARTED;
            }
            else
            {
                status = NOT_OK;
                VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionConfirmOfSpeech","VR_API_SendRequest: failed status[%d]",vr_status));
            }

            if (NOT_OK == status)
            {
                response.data_type = VOICE_DATA_TYPE_RESPONSE;
                response.data.voice_response.response_id = VOICERECOG_INVALID_RESPONSE_TAG;
                response.data.voice_response.response_len = 0;
                response.data.voice_response.response_status = GetVoiceResponseStatus(vr_status);
                response.data.voice_response.error_response = &error_response;
                VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionConfirmOfSpeech","Error response_status[%d]",response.data.voice_response.response_status));
                (session->callback)(session->request_id, &response);
            }
        }
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionConfirmOfSpeech","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name  : ActionEndOfSpeech
 *  Description       : Handler for VOICE_EV_END_OF_SPEECH event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionEndOfSpeech(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE response = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionEndOfSpeech","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*((ULONG *)payload), &session);
    if (status == OK)
    {
        /*  Inform client on speech end  */
        response.data_type = VOICE_DATA_TYPE_EVENT;
        response.data.voice_event = VOICE_DATA_END_OF_SPEECH;
        (session->callback)(session->request_id, &response);
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionEndOfSpeech","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionConnectionStatus
 *  Description   : Handler for the connection status response from VR Plugin
 *  Parameters    : [IN]void *payload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ActionConnectionStatus(void *payload)
{
    STATUS status = NOT_OK;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE response = {0};
    VOICE_ERROR_RESPONSE error_response = {VOICE_ERROR_RESP_ID_INVALID};
    VR_API_CONN_STATUS_INFO *status_info = (VR_API_CONN_STATUS_INFO *)payload;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionConnectionStatus","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionConnectionStatus", "status_info->connection_status:[%d]", status_info->connection_status));

    status = VoiceSessionGetObjByReqHandle(status_info->request_handle, &session);
    if (status == OK)
    {
        if (VR_API_STATUS_CONNECTION_SUCCESS == status_info->connection_status)
        {
            if (TRUE == session->is_valid_audio)
            {
                vr_status = VR_API_SendRequest(session->request_handle);
                if (VR_API_STATUS_OK == vr_status)
                {
                    session->streaming_state = VOICE_STREAMING_STARTED;
                }
                else
                {
                    status = NOT_OK;
                    VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionConnectionStatus","VR_API_SendRequest: failed status[%d]",vr_status));
                }
            }
            else
            {
                session->streaming_state = VOICE_STREAMING_CONNECTED;
            }
        }
        else
        {
            status = NOT_OK;
            VOICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionConnectionStatus","Connection Failed: failed status[%d]",status_info->connection_status));
        }

        if (NOT_OK == status)
        {
            response.data_type = VOICE_DATA_TYPE_RESPONSE;
            response.data.voice_response.response_id = VOICERECOG_INVALID_RESPONSE_TAG;
            response.data.voice_response.response_len = 0;
            response.data.voice_response.response_status = GetVoiceResponseStatus(vr_status);
            response.data.voice_response.error_response = &error_response;
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionConnectionStatus","Error response_status[%d]",response.data.voice_response.response_status));
            (session->callback)(session->request_id, &response);
        }
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionConnectionStatus","EXIT!!!"));
    return status;
}
/*******************************************************************************
 *  Function Name  : ActionStreamingPaused
 *  Description       : Handler for VOICE_EV_STREAMING_PAUSED event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionStreamingPaused(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionStreamingPaused","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*((ULONG *)payload), &session);
    if (status == OK)
    {
        /*  Update the session streaming state  */
        session->streaming_state = VOICE_STREAMING_PAUSED;
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionStreamingPaused","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name  : ActionResumeStreaming
 *  Description       : Handler for VOICE_EV_STREAMING_RESUMSE event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionResumeStreaming(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionResumeStreaming","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*((ULONG *)payload), &session);
    if ((status == OK) && (session->streaming_state == VOICE_STREAMING_PAUSED))
    {
        /*  Resume the voice recognition request  */
        vr_status = VR_API_ResumeRequest(session->request_handle);
        if (vr_status == VR_API_STATUS_OK)
        {
            /*  Update the session streaming state  */
            session->streaming_state = VOICE_STREAMING_STARTED;
        }
        else
        {
            status = NOT_OK;
        }
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionResumeStreaming","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name  : ActionStreamingComplete
 *  Description       : Handler for VOICE_EV_STREAMING_COMPLETE event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionStreamingComplete(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionStreamingComplete","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*((ULONG *)payload), &session);
    if (status == OK)
    {
        /*  Update the session streaming state  */
        session->streaming_state = VOICE_STREAMING_COMPLETED;
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionStreamingComplete","EXIT!!!"));
    return status;
}


/*******************************************************************************
 *  Function Name  : ActionVoiceStop
 *  Description   : Handler for Audio data source stop notification
 *  Parameters    : NONE
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionVoiceStop(void *payload)
{
    STATUS status = NOT_OK;
    ULONG   *request_id = (ULONG *)payload;
    VOICE_SESSION *session = NULL;
    VOICE_RESPONSE response = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionVoiceStop","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(*request_id,&session);
    if (OK == status)
    {
        response.data_type = VOICE_DATA_TYPE_EVENT;
        response.data.voice_event = VOICE_DATA_STOP;
        /* Call the application registered call back to notify stop */
        session->callback(session->request_id, &response);
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceStop","Voice session request Failure [%d]",status));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionVoiceStop","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name  : ActionProcessAudioDataSrcError
 *  Description       : Handler for VOICE_EV_AUDIO_DATA_SRC_ERROR event
 *  Parameters      : [IN]void *payload
 *
 *  Returns           : NONE
 ******************************************************************************/
static STATUS ActionProcessAudioDataSrcError(void *payload)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session = NULL;
    VOICE_PL_AUDIO_DATA_SRC_ERROR *err_pld = (VOICE_PL_AUDIO_DATA_SRC_ERROR *)payload;
    VOICE_ERROR_RESPONSE response_error = {VOICE_ERROR_RESP_ID_INVALID};
    VOICE_RESPONSE response = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionProcessAudioDataSrcError","ENTRY!!!"));

    status = VoiceSessionGetObjByReqId(err_pld->request_id, &session);
    if (status == OK)
    {
        response_error.error_resp_id = ConvertSourceErrToVoiceResponseErr(err_pld->error_id);
        /*  Inform client on audio data src errors  */
        response.data_type = VOICE_DATA_TYPE_RESPONSE;
        response.data.voice_response.response_status = VOICE_RESPONSE_STATUS_SOURCE_ERROR;
        response.data.voice_response.error_response = &response_error;
        (session->callback)(session->request_id, &response);
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionProcessAudioDataSrcError","EXIT!!!"));
    return status;
}

/*******************************************************************************
  *  Function Name  : ActionStartVoiceRecognition
  *  Description    : Handler for appication start event
  *  Parameters     : [IN]void *payload
  *
  *  Returns        : OK : success case
  *                   NOT_OK : Failure case
  ******************************************************************************/
static STATUS ActionStartVoiceRecognition(void *payload)
{
    STATUS status = NOT_OK;
    USHORT param_idx = 0;
    VOICE_PL_START_RECOGNITION *pload = (VOICE_PL_START_RECOGNITION *)payload;
    VOICE_DATA_REQUEST *request_info = NULL;
    VOICE_SESSION *session = NULL;
    VOICE_DATA_APP_INFO *voice_server_info = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionStartVoiceRecognition","ENTRY!!!"));
    if (NULL!=pload)
    {
        request_info = pload->request_info;
        status = VoiceSessionRequestObj(&session);
        if (OK == status)
        {
            for (param_idx=0; param_idx < request_info->num_params; ++param_idx)
            {
                switch (request_info->param[param_idx].param_type)
                {
                    case VOICE_DATA_PARAM_TYPE_DEVICE_NAME:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_DEVICE_NAME;
                        memcpy(&session->request_param.device_name, request_info->param[param_idx].param_data, sizeof(VOICE_DATA_DEVICE_NAME));
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","language_model param_mask[0x%X] device_name[%d]",session->request_param.param_mask, session->request_param.device_name));
                    }
                        break;
                    case VOICE_DATA_PARAM_TYPE_PREF_LANGUAGE_MODEL:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_PREF_LANGUAGE_MODEL;
                        memcpy(&session->request_param.language_model, request_info->param[param_idx].param_data, sizeof(ISO639));
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","language_model param_mask[0x%X] ISO lang[%c%c%c]",session->request_param.param_mask, session->request_param.language_model.lang[0],session->request_param.language_model.lang[1],session->request_param.language_model.lang[2]));
                    }
                        break;
                    case VOICE_DATA_PARAM_TYPE_CLIENT_ID:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_CLIENT_ID;
                        APIStrnCpy((UBYTE *)&session->request_param.client_id, (UBYTE *)request_info->param[param_idx].param_data, CLIENT_ID_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","client_id param_mask[0x%X] client_id[%s]",session->request_param.param_mask, session->request_param.client_id));
                    }
                        break;
                    case VOICE_DATA_PARAM_TYPE_APP_INFO:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_APP_INFO;
                        voice_server_info = (VOICE_DATA_APP_INFO *)request_info->param[param_idx].param_data;
                        if (NULL != voice_server_info)
                        {
                            memcpy(&session->request_param.app_info.app_id, voice_server_info->app_id, APP_ID_LENGTH_MAX);
                            memcpy(&session->request_param.app_info.app_key, voice_server_info->app_key, APP_KEY_LENGTH_MAX);
                        }
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","App_info param_mask[0x%x] [%s] [%s]",session->request_param.param_mask, session->request_param.app_info.app_id, session->request_param.app_info.app_key));
                    }
                        break;
                    case VOICE_DATA_PARAM_TYPE_INTERIM_RESPONSE:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_INTERIM_RESPONSE;
                        session->request_param.interm_response = (BOOLEAN)request_info->param[param_idx].param_data;
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","Interim_response param_mask[0x%X] response[%d]",session->request_param.param_mask, session->request_param.interm_response));
                    }
                        break;

                    case VOICE_DATA_PARAM_TYPE_APP_NAME:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_APP_NAME;
                        APIStrnCpy((UBYTE *)&session->request_param.app_name, (UBYTE *)request_info->param[param_idx].param_data, APP_NAME_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","App_name param_mask[0x%X] app_name[%s]",session->request_param.param_mask, session->request_param.app_name));
                    }
                        break;

                    case VOICE_DATA_PARAM_TYPE_APP_VERSION:
                    {
                        session->request_param.param_mask |=  VOICE_PARAM_TYPE_APP_VERSION;
                        APIStrnCpy((UBYTE *)&session->request_param.app_version, (UBYTE *)request_info->param[param_idx].param_data, APP_VERSION_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","App_Version param_mask[0x%X] app_version[%s]",session->request_param.param_mask, session->request_param.app_version));
                    }
                        break;

                    case VOICE_DATA_PARAM_TYPE_DEVICE_MODEL:
                    {
                        session->request_param.param_mask |= VOICE_PARAM_TYPE_DEVICE_MODEL;
                        APIStrnCpy((UBYTE *)&session->request_param.device_model, (UBYTE *)request_info->param[param_idx].param_data,DEVICE_MODEL_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","device param_mask[0x%X] device_model[%s]",session->request_param.param_mask, session->request_param.device_model));
                    }
                        break;

                    case VOICE_DATA_PARAM_TYPE_NETWORK_TYPE:
                    {
                        session->request_param.param_mask |= VOICE_PARAM_TYPE_NETWORK_TYPE;
                        APIStrnCpy((UBYTE *)&session->request_param.network_type, (UBYTE *)request_info->param[param_idx].param_data, NETWORK_TYPE_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","network_type param_mask[0x%X] network_type[%s]",session->request_param.param_mask, session->request_param.network_type));
                    }
                        break;

                    case VOICE_DATA_PARAM_TYPE_DEVICE_SUBMODEL:
                    {
                        session->request_param.param_mask |= VOICE_PARAM_TYPE_DEVICE_SUBMODEL;
                        APIStrnCpy((UBYTE *)&session->request_param.device_submodel, (UBYTE *)request_info->param[param_idx].param_data, SUBMODEL_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","client_hardware param_mask[0x%X] submodel[%s]",session->request_param.param_mask, session->request_param.device_submodel));
                    }
                        break;

                    case VOICE_DATA_PARAM_TYPE_SUBSCRIBER_ID:
                    {
                        session->request_param.param_mask |= VOICE_PARAM_TYPE_SUBSCRIBER_ID;
                        APIStrnCpy((UBYTE *)&session->request_param.subscriber_id, (UBYTE *)request_info->param[param_idx].param_data, SUBSCRIBER_ID_LENGTH_MAX);
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","subscriber_id param_mask[0x%X] subscriber_id[%s]",session->request_param.param_mask, session->request_param.subscriber_id));
                    }
                        break;

                    default:
                    {
                        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionStartVoiceRecognition","unsupported param type[%d] passed",request_info->param[param_idx].param_type));
                    }
                        break;
                }
            }
            session->callback = pload->voice_data_cbk;
            session->request_id = pload->request_id;
            session->session_state = VOICE_SESSION_STARTED;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStartVoiceRecognition","request_id[%d] session_state[%d]",session->request_id,session->session_state));

            status = AudioDataSourceAttachClient(AUDIO_DEVICE_TYPE_RF4CE,
                                                 session->request_id,
                                                 AudioDataSourceNotifyCB,
                                                 &session->src_handle);
            if (OK != status)
            {
                VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionStartVoiceRecognition","AudioDataSourceAttachClient failed, status[%d] request_id[%d]",status, session->request_id));
            }
        }
        else
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionStartVoiceRecognition","Voice session request Failure"));
        }
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionStartVoiceRecognition","EXIT!!!"));
    return status;
}

/*******************************************************************************
  *  Function Name  : ActionStopVoiceRecognition
  *  Description    : Handler for appication stop event
  *  Parameters     : [IN]void *payload
  *
  *  Returns        : OK : success case
  *                   NOT_OK : Failure case
  ******************************************************************************/
static STATUS ActionStopVoiceRecognition(void *payload)
{
    STATUS status = NOT_OK;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    ULONG *request_id = (ULONG *)payload;
    VOICE_SESSION *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionStopVoiceRecognition","ENTRY!!!"));
    if (NULL != request_id)
    {
        status = VoiceSessionGetObjByReqId(*request_id, &session);
        if ((OK == status) && (VOICE_SESSION_STARTED == session->session_state))
        {
            session->session_state = VOICE_SESSION_STOPPED;
            status = AudioDataSourceAccept(session->src_handle, FALSE);
            if (VOICE_STREAMING_PAUSED == session->streaming_state)
            {
                vr_status = VR_API_ResumeRequest(session->request_handle);
                if (VR_API_STATUS_OK == vr_status)
                {
                    session->streaming_state = VOICE_STREAMING_STARTED;
                }
                else
                {
                    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStopVoiceRecognition","VR_API_ResumeRequest Fail vr_status[%d]",vr_status));
                }
            }
        }
        else
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionStopVoiceRecognition","Get Voice session Obj Failure"));
        }

    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionStopVoiceRecognition","EXIT!!!"));
    return status;
}

/*******************************************************************************
  *  Function Name  : ActionCancelVoiceRecognition
  *  Description     : Handler for appication cancel event
  *  Parameters  : [IN]void *payload
  *
  *  Returns         : OK : success case
  *                NOT_OK : Failure case
  ******************************************************************************/
static STATUS ActionCancelVoiceRecognition(void *payload)
{
    STATUS status = NOT_OK;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    ULONG *request_id = (ULONG *)payload;
    VOICE_SESSION *session = NULL;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionCancelVoiceRecognition","ENTRY!!!"));
    if (NULL != request_id && VOICERECOG_INVALID_REQUEST_TAG !=*request_id)
    {
        status = VoiceSessionGetObjByReqId(*request_id, &session);
        if (OK == status)
        {
            /* Detaching the audio data source client */
            status = AudioDataSourceDetachClient(session->src_handle);

            if (VOICE_SESSION_INVALID_HANDLE != session->request_handle)
            {
                /* Cancelling the VR request if the request is not completed */
                if (VOICE_SESSION_COMPLETED != session->session_state)
                {
                    vr_status = VR_API_CancelRequest(session->request_handle);
                    if (VR_API_STATUS_OK != vr_status)
                    {
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionCancelVoiceRecognition","VR_API_CancelRequest fail vr_status[%d]",vr_status));
                    }
                }

                /* Destroying the Response handle created */
                if (VOICE_SESSION_INVALID_HANDLE != session->response_handle)
                {
                    vr_status = VR_API_DestroyResponseHandle(session->request_handle, session->response_handle);
                    if (VR_API_STATUS_OK != vr_status)
                    {
                        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionCancelVoiceRecognition","VR_API_DestroyResponseHandle Fail vr_status[%d]",vr_status));
                    }
                }

                /* Destroying the VR request */
                vr_status = VR_API_DestroyRequest(session->request_handle);
                if (VR_API_STATUS_OK != vr_status)
                {
                    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionCancelVoiceRecognition","VR_API_DestroyRequest Fail vr_status[%d]",vr_status));
                }
            }
            /* destroy session object to reset the state as invalid */
            VoiceSessionReleaseObj(session);
        }
        else
        {
            VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionCancelVoiceRecognition","Get Voice session Obj Failure"));
        }
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionCancelVoiceRecognition","EXIT!!!"));
    return status;
}

/*******************************************************************************
  *  Function Name  : ActionVoiceRecognitionResponse
  *  Description    : Handler for appication response event
  *  Parameters     : [IN]void *payload
  *
  *  Returns        : OK : success case
  *                   NOT_OK : Failure case
  ******************************************************************************/
static STATUS ActionVoiceRecognitionResponse(void *payload)
{
    STATUS status = NOT_OK;
    VR_API_STATUS vr_status = VR_API_STATUS_NOT_OK;
    ULONG response_id = VOICERECOG_INVALID_RESPONSE_TAG;
    VOICE_PL_RESPONSE_RECOGNITION *pload = (VOICE_PL_RESPONSE_RECOGNITION *)payload;
    VOICE_SESSION *session = NULL;
    VOICE_DATA_RESPONSE *response = NULL;
    VR_API_RESPONSE_INFO response_info = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionVoiceRecognitionResponse","ENTRY!!!"));
    response_id = pload->response_id;
    response = pload->response;

    status = VoiceSessionGetObjByResponseId(response_id, &session);
    if (OK == status)
    {
        response_info.response_id = response_id;
        response_info.response_size = response->response_length;
        response_info.response_buffer = response->response_data;
        response_info.buffer_handle = session->response_handle;
        vr_status = VR_API_GetResponseInfo(session->request_handle, &response_info);
        if (VR_API_STATUS_OK == vr_status)
        {
            response->response_length = response_info.response_size;
            memcpy(&response->response_language_model, &response_info.response_language, sizeof(ISO639));
            response->response_type = response_info.response_type;
            response->response_status = VOICE_RESPONSE_STATUS_OK;
            status = OK;
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceRecognitionResponse","response_status[%d] response_type[%d] len[%d] buf[%s]",
                                                    response->response_status,
                                                    response->response_type,
                                                    response->response_length,
                                                    response->response_data));
        }
        else
        {
            response->response_status = GetVoiceResponseStatus(vr_status);
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceRecognitionResponse","VR_API_GetResponseInfo Failure vr_status[%d]",vr_status));
        }
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionVoiceRecognitionResponse","Get Voice session Obj Failure"));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionVoiceRecognitionResponse","EXIT!!!"));
    return status;
}

/*******************************************************************************
  *  Function Name  : ActionProcessTimerEvent
  *  Description    : Handler for Timer event
  *  Parameters     : [IN]void *payload
  *
  *  Returns        : OK : success case
  *                   NOT_OK : Failure case
  ******************************************************************************/
static STATUS ActionProcessTimerEvent(void *payload)
{
    STATUS status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionProcessTimerEvent","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionProcessTimerEvent","payload %p", payload));

    status = AudioDeviceHandleTimerEvent(payload);

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionProcessTimerEvent","Status %d",status));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionProcessTimerEvent","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VoiceConnectionStatusCB
 *  Description   : Callback for the connection request to VR plugin
 *  Parameters    : [IN/OUT]VR_API_CONN_STATUS_INFO: status_info
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void VoiceConnectionStatusCB(VR_API_CONN_STATUS_INFO *status_info)
{
    STATUS status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceConnectionStatusCB","status_info->request_handle[%x]",
                                                        "status_info->response_status", status_info->request_handle, status_info->connection_status));

    if (OK != (status = VoiceRecognitionSendSelfEventAsync(VOICE_EV_VR_CONNECTION_STATUS,
                            (void *)status_info, sizeof(VR_API_CONN_STATUS_INFO))))
    {
         VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConnectionStatusCB", "OSQEasyPost Failed!!!! with status = %d ",status));
    }
}

/*******************************************************************************
 *
 *  Function Name : VoiceStreamDataCb
 *  Description   : Callback for the Data streaming to VR plugin
 *  Parameters    : [IN/OUT]VR_API_STREAMING_INFO: stream info
 *  Changes       : Read pointer in voice buffer
 *  Returns       : None
 *
 ******************************************************************************/
void VoiceStreamDataCb(VR_API_STREAMING_INFO *stream_info)
{
    USHORT num_bytes = 0;
    STATUS status = NOT_OK;
    AUDIO_DATA_SOURCE_STATE state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_SOURCE_HANDLE src_handle = stream_info->tag_value;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceStreamDataCb","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceStreamDataCb", "stream_info->size[%d] request_handle[%d] tag_value[%d]",stream_info->size,stream_info->request_handle,stream_info->tag_value));

    if (stream_info->size != 0)
    {
        num_bytes = stream_info->size;
        status = AudioDataSourceRequestData(src_handle, stream_info->buffer, &num_bytes, &state);
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceStreamDataCb", "status[%d] num_bytes[%d] state[%d]",status,num_bytes,state));
        if (status == OK)
        {
            if (state == AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE)
            {
                if (num_bytes != stream_info->size)
                {
                    stream_info->size = num_bytes;
                }
            }
            else if (state == AUDIO_DATA_SOURCE_STATE_EMPTY)
            {
                /* Waiting for stream data */
                stream_info->size = VR_API_STREAMING_PAUSE;
            }
            else if (state == AUDIO_DATA_SOURCE_STATE_COMPLETED)
            {
                /* No further data to stream */
                stream_info->size = VR_API_STREAMING_COMPLETE;
            }
        }
    }
    else
    {
        /* Request error as size is 0*/
        stream_info->size = VR_API_STREAMING_COMPLETE;
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceStreamDataCb","EXIT!!!"));
}


/*******************************************************************************
 *
 *  Function Name : VoiceResponseCb
 *  Description   : Callback for the response from VR plugin
 *  Parameters    : [IN]VR_API_RESPONSE_CB_INFO: response data
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void VoiceResponseCb(VR_API_RESPONSE_CB_INFO *response)
{
    STATUS status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceResponseCb","request_handle[%x] chunk_handle[%x]", response->request_handle, response->chunk_handle));
    if (OK != (status = VoiceRecognitionSendSelfEventAsync(VOICE_EV_VR_RESPONSE,
                            (void *)response, sizeof(VR_API_RESPONSE_CB_INFO))))
    {
         VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceResponseCb", "OSQEasyPost Failed!!!! with status = %d ",status));
    }
}

/*******************************************************************************
 *
 *  Function Name : VoiceFinalResponseStatusCB
 *  Description   : Callback for the response from VR plugin
 *  Parameters    : [IN]VR_API_HANDLE: request handle
 *                  [OUT]VR_API_STATUS: final response status
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void VoiceFinalResponseStatusCB(VR_API_FINAL_RESPONSE *final_response)
{
    STATUS status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceFinalResponseStatusCB","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceFinalResponseStatusCB", "final_response[%p]",final_response));

    if (NULL != final_response)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceFinalResponseStatusCB",
            "request_handle[%d] response_status[%d] error_id[%d] error_source[%d]"
            "num_descriptions[%d] error_desription[%s]", final_response->request_handle,
            final_response->response_status, final_response->error_response.error_id,
            final_response->error_response.error_source, final_response->error_response.num_descriptions,
            ((NULL != final_response->error_response.p_description) &&
             (NULL != final_response->error_response.p_description[0])) ?
                final_response->error_response.p_description[0] : ""));

        if (OK != (status = VoiceRecognitionSendSelfEventAsync(
                VOICE_EV_VR_FINAL_RESPONSE, (void *)final_response, sizeof(VR_API_FINAL_RESPONSE))))
        {
            VOICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VoiceFinalResponseStatusCB", "OSQEasyPost Failed!!!! with status = %d ",status));
        }
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceFinalResponseStatusCB","EXIT!!!"));
}

/*******************************************************************************
 *
 *  Function Name : AudioDataSourceNotifyCB
 *  Description   : Callback for the events from audio data source module
 *  Parameters    : [IN]event: event
 *                  [IN]client_id: session id
 *                  [IN]payload: payload data
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
STATUS AudioDataSourceNotifyCB(USHORT event, ULONG client_id, void *payload)
{
    STATUS status = NOT_OK;
    ULONG payload_len = sizeof(ULONG);
    ULONG notify_event = 0;
    void *notify_payload = &client_id;
    VOICE_PL_AUDIO_DATA_SRC_ERROR err_pld = {0};

    VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceNotifyCB", "event[%d] client_id[%d]", event, client_id));
    switch (event)
    {
        case AUDIO_DATA_SOURCE_EV_AUDIO_STARTED:
        {
            notify_event = VOICE_EV_VOICE_START;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_SPEECH_DETECTED:
        {
            notify_event = VOICE_EV_BEGIN_OF_SPEECH;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_SPEECH_CONFIRMED:
        {
            notify_event = VOICE_EV_CONFIRM_OF_SPEECH;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_SPEECH_ENDED:
        {
            notify_event = VOICE_EV_END_OF_SPEECH;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_PAUSED_STREAMING:
        {
            notify_event = VOICE_EV_STREAMING_PAUSED;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_RESUME_STREAMING:
        {
            notify_event = VOICE_EV_STREAMING_RESUME;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_COMPLETED_STREAMING:
        {
            notify_event = VOICE_EV_STREAMING_COMPLETE;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_AUDIO_STOPPED:
        {
            notify_event = VOICE_EV_VOICE_STOP;
        }
            break;

        case AUDIO_DATA_SOURCE_EV_ERROR_DETECTED:
        {
            err_pld.request_id = client_id;
            err_pld.error_id = *((AUDIO_DATA_SRC_ERROR_ID *)payload);
            notify_payload = (void *)&err_pld;

            notify_event = VOICE_EV_AUDIO_DATA_SRC_ERROR;
            payload_len = sizeof(VOICE_PL_AUDIO_DATA_SRC_ERROR);
        }
            break;

        default:
            break;
    }

    if ((0 != notify_event) && (OK != (status = VoiceRecognitionSendSelfEventAsync(
                notify_event, notify_payload, payload_len))))
    {
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceNotifyCB","unhandled event[%d] or OSQEasyPost Failed!!!! status[%d]", event, status));
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : GetVoiceResponseStatus
 *  Description      : Converts VR status to voice response status
 *  Params           : [IN] vr_status: vr plugin status
 *  Changes         : none
 *  Returns          : status: voice response status
 *
 ******************************************************************************/
VOICE_RESPONSE_STATUS GetVoiceResponseStatus(VR_API_STATUS vr_status)
{
    VOICE_RESPONSE_STATUS status = VOICE_RESPONSE_STATUS_INVALID;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVoiceResponseStatus","ENTRY!!!"));

    switch (vr_status)
    {
        case VR_API_STATUS_OK:
            status = VOICE_RESPONSE_STATUS_OK;
        break;

        case VR_API_STATUS_NOT_OK:
            status = VOICE_RESPONSE_STATUS_NOT_OK;
        break;

        case VR_API_STATUS_QUERY_RETRY:
            status = VOICE_RESPONSE_STATUS_RETRY;
        break;

        case VR_API_STATUS_QUERY_ERROR:
            status = VOICE_RESPONSE_STATUS_QUERY_ERROR;
        break;

        case VR_API_STATUS_SERVER_ERROR:
            status = VOICE_RESPONSE_STATUS_SERVER_ERROR;
        break;

        case VR_API_STATUS_TIMED_OUT:
            status = VOICE_RESPONSE_STATUS_TIMED_OUT;
        break;

        case VR_API_STATUS_HTTP_COMM_ERROR:
            status = VOICE_RESPONSE_STATUS_HTTP_COMM_ERROR;
        break;

        case VR_API_STATUS_INVALID_PARAMETER:
            status = VOICE_RESPONSE_STATUS_INVALID_PARAMETER;
        break;

        default:
            status = VOICE_RESPONSE_STATUS_NOT_OK;
        break;
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetVoiceResponseStatus", "vr_status[%d] status[%d] ",vr_status,status));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetVoiceResponseStatus","EXIT!!!"));
    return status;
}

/******************************************************************************
 *
 *  Function Name  : ConvertSourceErrToVoiceResponseErr
 *  Description     : Converts audio data src error to voice response error
 *  Params          : [IN] error_id: audio data source error id
 *  Changes           : none
 *  Returns             : err_id: voice response error ID
 *
 ******************************************************************************/
VOICE_ERROR_RESP_ID ConvertSourceErrToVoiceResponseErr(AUDIO_DATA_SRC_ERROR_ID error_id)
{
    VOICE_ERROR_RESP_ID err_id = VOICE_ERROR_RESP_ID_INVALID;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertSourceErrToVoiceResponseErr","ENTRY!!!"));

    switch (error_id)
    {
        case AUDIO_DATA_SOURCE_ERROR_AUDIO_FORMAT_MISMATCH:
            err_id = VOICE_ERROR_RESP_ID_AUDIO_FORMAT_MISMATCH;
        break;

        case AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_NOT_AVAILABLE:
            err_id = VOICE_ERROR_RESP_ID_AUDIO_DATA_NOT_STARTED;
        break;

        case AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_LOSS:
            err_id = VOICE_ERROR_RESP_ID_AUDIO_DATA_LOSS;
        break;

        default:
        break;
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertSourceErrToVoiceResponseErr", "error_id[%d] err_id[%d] ",error_id,err_id));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertSourceErrToVoiceResponseErr","EXIT!!!"));
    return err_id;
}

/******************************************************************************
 *
 *  Function Name  : ConvertVRErrToVoiceResponseErr
 *  Description     : Converts audio data src error to voice response error
 *  Params          : [IN] error_id: audio data source error id
 *  Changes           : none
 *  Returns             : err_id: voice response error ID
 *
 ******************************************************************************/
VOICE_ERROR_RESP_ID ConvertVRErrToVoiceResponseErr(VR_API_ERROR_ID error_id)
{
    VOICE_ERROR_RESP_ID err_id = VOICE_ERROR_RESP_ID_INVALID;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertVRErrToVoiceResponseErr","ENTRY!!!"));

    switch (error_id)
    {
        case VR_API_ERROR_ID_GENERAL:
        {
            err_id = VOICE_ERROR_RESP_ID_GENERAL;
        }
            break;
        case VR_API_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST:
        {
            err_id = VOICE_ERROR_RESP_ID_HTTP_COULDNT_RESOLVE_HOST;
        }
            break;
        case VR_API_ERROR_ID_HTTP_COULDNT_CONNECT:
        {
            err_id = VOICE_ERROR_RESP_ID_HTTP_COULDNT_CONNECT;
        }
            break;
        case VR_API_ERROR_ID_HTTP_SSL_COULDNT_CONNECT:
        {
            err_id = VOICE_ERROR_RESP_ID_HTTP_SSL_COULDNT_CONNECT;
        }
            break;
        case VR_API_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE:
        {
            err_id = VOICE_ERROR_RESP_ID_HTTP_SSL_CERTIFICATE_ISSUE;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_INVALID_PARAMS:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_INVALID_PARAMS;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_UNKNOWN_PARAMS:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_UNKNOWN_PARAMS;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_NO_COMMAND_ACTION_FOUND:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_NO_COMMAND_ACTION_FOUND;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_RESOURCE_INIT_FAILED:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_RESOURCE_INIT_FAILED;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_RESULT_PROCESSING_FAILURE:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_RESULT_PROCESSING_FAILURE;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_RECOGNITION_START_FAILURE:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_RECOGNITION_START_FAILURE;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_IN_DB_SETTINGS:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_IN_DB_SETTINGS;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_AUTHENTICATION_FAILURE:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHENTICATION_FAILURE;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_RESOURCE_DISCONNECTED:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_RESOURCE_DISCONNECTED;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_UNKNOWN_ERROR:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_UNKNOWN_ERROR;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_AUTHORIZE_ERROR_MAX_LIMIT:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_MAX_LIMIT;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_AUTHORIZE_ERROR_USER_BLACKLISTED:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_USER_BLACKLISTED;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_AUTHORIZE_ERROR_GENERAL:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_GENERAL;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_CLIENT_ERROR:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_CLIENT_ERROR;
        }
            break;
        case VR_API_ERROR_ID_QUERY_ERROR_INVALID_CODEC:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_ERROR_INVALID_CODEC;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_REASON_UNKNOWN:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_REASON_UNKNOWN;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_AUDIO_NOT_MATCHED_WITH_SERVER:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_AUDIO_NOT_MATCHED_WITH_SERVER;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_EMPTY_AUDIO_RECEIVED:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_EMPTY_AUDIO_RECEIVED;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_RECOGNITION_TIMEOUT:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_RECOGNITION_TIMEOUT;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_GENERAL_FAILURE:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_GENERAL_FAILURE;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_SPEECH_TOO_EARLY:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_SPEECH_TOO_EARLY;
        }
            break;
        case VR_API_ERROR_ID_QUERY_RETRY_TOO_MUCH_SPEECH:
        {
            err_id = VOICE_ERROR_RESP_ID_QUERY_RETRY_TOO_MUCH_SPEECH;
        }
            break;
        case VR_API_ERROR_ID_UNDEF:
        default:
        {
            err_id = VOICE_ERROR_RESP_ID_INVALID;
        }
            break;
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertVRErrToVoiceResponseErr", "error_id[%d] err_id[%d] ",error_id,err_id));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertVRErrToVoiceResponseErr","EXIT!!!"));
    return err_id;
}

