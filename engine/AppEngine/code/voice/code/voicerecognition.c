/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for voice recognition Module
 *  File Name           :  voicerecognition.c
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/

#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "device.h"
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidlddg.h"
#include "api_voice_recog.h"
#ifdef FEATURE_VOICE_COMMAND
#include "vcpwsc_api.h"
#endif /* FEATURE_VOICE_COMMAND */

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

#include "systemutil_ctx.h"
#include "systemutil_json.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "transportstream.h"
#ifdef FEATURE_VOICE_COMMAND
#include "voicecommand.h"
#endif /* FEATURE_VOICE_COMMAND */
#include "voicerecognition.h"
#include "appenglog.h"
#include "diagnostics.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICERECOGNITION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define DEVICE_SUB_MODEL_SIZE 15  /* 4 byte (manufacture id as 0x%x)+1 byte (delimiter)+4 byte (stbmodel id as 0x%x)+1 byte (delimiter)+4 byte ((hardware id as 0x%x)+1 byte (for null)*/
#define NETWORK_TYPE_SIZE 10
#define NETWORK_TYPE_ETHERNET (const UBYTE *)"Ethernet"
#define DEVICE_MODEL_SIZE VERSION_STRING_SIZE /*Currently the Device model size is 128 bytes*/


#define MASK_SET(a, b) ((PARAM_MASK(a->param_mask_hi, a->param_mask_lo) & b) == b)
#define VR_MEM_ALLOC_FN  APIMalloc
#define VR_MEM_FREE_FN APIFree

#define VR_IS_EMPTY_FINAL_RESPONSE(result_format)   \
            (0 == strncmp((char *)result_format,\
                "empty_final_response", strlen((char *)"empty_final_response")))

#define FORM_SUBMODEL(dest, hardware_diagnostics) \
    snprintf((char *)dest, DEVICE_SUB_MODEL_SIZE, "0x%x-0x%x-0x%x", hardware_diagnostics.manufacturerID,  \
              hardware_diagnostics.STBModel, hardware_diagnostics.hardwareID);

#define VR_MAX_REQUEST              (1)
#define DEFAULT_VR_REQUEST_HANDLE   (0)

#define ACTION_TYPE_SEARCH          (1)
#define ACTION_TYPE_VOICE_COMMAND   (2)

/***************** local structure and enumaration declaration ****************/

typedef enum _VR_RESPONSE_PARAM_TYPE
{
    VR_RESPONSE_PARAM_START,
    VR_RESPONSE_PARAM_RESULT_FORMAT,
    VR_RESPONSE_PARAM_FINAL_RESPONSE,
    VR_RESPONSE_PARAM_STATUS_CODE,
    VR_RESPONSE_PARAM_CONFIDENCES,
    VR_RESPONSE_PARAM_TRANSCRIPTIONS,
    VR_RESPONSE_PARAM_END
}VR_RESPONSE_PARAM_TYPE;

typedef enum _VR_PARAM_MASK
{
    VR_PARAM_MASK_AUDIO_INPUT_DEVICE = 0x000001,
    VR_PARAM_MASK_DICTATION_LANG = 0x000002,
    VR_PARAM_MASK_CLIENT_ID = 0x000004,
    VR_PARAM_MASK_APP_INFO = 0x000008,
    VR_PARAM_MASK_APP_NAME = 0x000010,
    VR_PARAM_MASK_APP_VERSION = 0x000020
} VR_PARAM_MASK;

typedef struct _ADDITIONAL_REQUEST_DATA
{
    UBYTE app_version[VERSION_STRING_SIZE];
    UBYTE device_model[DEVICE_MODEL_SIZE];
    UBYTE device_submodel[DEVICE_SUB_MODEL_SIZE];
    UBYTE network_type[NETWORK_TYPE_SIZE];
    UBYTE subscriber_id[VGDRM_DOMAIN_ID_LENGTH + 1];
}ADDITIONAL_REQUEST_DATA;

typedef struct _VR_REQUEST_INFO_NODE
{
    ULONG               request_id;
    VR_RESPONSE_INFO    response_info;
#ifdef FEATURE_VOICE_COMMAND
    VCPWSC_API_HANDLE   vc_request_handle;
    BOOLEAN             voice_command_flag;
    UBYTE               catalog_id;
#endif /* FEATURE_VOICE_COMMAND */
} VR_REQUEST_INFO_NODE;

/*******************  static functions declaration  ******************************/

static USHORT GetRequestParamCount(_in_ VR_REQUEST_INFO *request_data);

static STATUS FillRequestData(_in_ VR_REQUEST_INFO *request_data,
    _out_ VOICE_DATA_REQUEST *voice_data_request, _out_ ADDITIONAL_REQUEST_DATA *additional_request_data);

static void FillAdditionalRequestData(_in_ VR_REQUEST_INFO *request_data,
                            _in_ VOICE_DATA_REQUEST *voice_data_request,
                            _out_ ADDITIONAL_REQUEST_DATA *additional_request_data,
                            _out_ VOICE_DATA_REQUEST_PARAM *request_param,
                            _out_ USHORT *num_params);

static void VoiceResponseCallback(_in_ ULONG request_id, _in_ VOICE_RESPONSE *response);

static STATUS HandleVRDataEvent(_in_ VOICE_RESPONSE_PAYLOAD *data_event);

static STATUS HandleVRResponseStatus(_in_ VOICE_RESPONSE_PAYLOAD *data_event);

static void FreeVoiceResponseMemory(_in_ VR_RESPONSE_INFO *vr_response);

static STATUS DecodeVoiceResponse(_in_ VR_RESPONSE_PARAM_TYPE param_type, _in_ SYSTEMUTIL_JSON_Item json_object,
    _out_ VR_RESPONSE_INFO *vr_response);

static STATUS ParseJsonResponse(_in_ UBYTE                  *response,
                                _out_ VR_RESPONSE_INFO      *vr_response,
                                _out_ VR_RESPONSE_STATUS    *response_status);

static void MapVoiceResponseStatusToVRResponseStatus(
                                    VOICE_RESPONSE_STATUS   status,
                                    VR_RESPONSE_STATUS      *response_status);

static STATUS AddVRRequestNode(_in_ ULONG   request_id
#ifdef FEATURE_VOICE_COMMAND
                               ,_in_ BOOLEAN vc_flag
                               ,_in_ UBYTE   catalog_id
#endif /* FEATURE_VOICE_COMMAND */
                               );

static STATUS GetVRRequestNode(_in_ ULONG                   request_id,
                               _out_ VR_REQUEST_INFO_NODE   **request_node);

#ifdef FEATURE_VOICE_COMMAND
static STATUS GetVRRequestNodeByRequestHandle(_in_ VCPWSC_API_HANDLE        request_handle,
                                              _out_ VR_REQUEST_INFO_NODE    **request_node);

static void NotifyVoiceCommandResponse(
                        _in_ ULONG                          session_id,
                        _in_ VOICE_COMMAND_RESPONSE_STATUS  *resp_status);

static void VoiceCommandResponseCallback(_in_ VOICE_COMMAND_RESPONSE_STATUS *response_status);

static void MapVoiceCommandResponseToVRResponseStatus(
                                _in_ VCPWSC_API_STATUS      vc_status,
                                _out_ VR_RESPONSE_STATUS    *response_status);

static void MapVoiceCommandErrorId(_in_ VOICE_COMMAND_ERROR_ID  error_id,
                                   _out_ VR_ERROR_ID            *voice_error_id);
#endif /* FEATURE_VOICE_COMMAND */

/***************************Global and static variables ************************/

static NotifyVoiceRecognitionHandler NotifyResultHandler = NULL;
static SYSTEMUTIL_CTX_Context  vr_sysutil_context = NULL;
/* This array contains the request param which has to be set by Engine */
static VOICE_DATA_REQ_PARAM_TYPE additional_req_params[] =
{
    VOICE_DATA_PARAM_TYPE_APP_VERSION, /* If application fail to set app version, then Eng sets */
    VOICE_DATA_PARAM_TYPE_DEVICE_MODEL,
    VOICE_DATA_PARAM_TYPE_NETWORK_TYPE,
    VOICE_DATA_PARAM_TYPE_DEVICE_SUBMODEL,
    VOICE_DATA_PARAM_TYPE_SUBSCRIBER_ID
};
static VR_REQUEST_INFO_NODE f_vr_request_node[VR_MAX_REQUEST] = {{0}};

/******************************************************************************/

void ENGAPIVRRegisterResponseHandler(_in_ NotifyVoiceRecognitionHandler handler)
{
    EPGE_DBG(("ENGAPIVRRegisterResponseHandler: handler = 0x%x",handler));
    NotifyResultHandler = handler;
}

/*Multiple start session are not handled, if required need implement in future
by cashing session informarion in a list*/
STATUS ENGAPIVRStartVoiceRecognition(_in_ VR_REQUEST_INFO *request_data,
                                               _out_ ULONG *request_id)
{
    STATUS status = ERROR;
    VOICE_DATA_REQUEST voice_data_request = {0};
    ADDITIONAL_REQUEST_DATA additional_request_data = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIVRStartVoiceRecognition"));

    if ((NULL == request_data) || (NULL == request_id))
    {
        EPGE_ERROR_DBG(("ENGAPIVRStartVoiceRecognition: NULL parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIVRStartVoiceRecognition"));
        return ERROR;
    }

    status = FillRequestData(request_data, &voice_data_request, &additional_request_data);
    if(status == OK)
    {
        status = APIStartVoiceRecognition(&voice_data_request, VoiceResponseCallback, request_id);
        EPGE_DBG(("ENGAPIVRStartVoiceRecognition: "
            "APIStartVoiceRecognition: status = %d, request_id = 0x%x action_type[%d] catalog_id[%d]",
            status, *request_id, request_data->action_type, request_data->catalog_id));

        if (OK == status)
        {
            status = AddVRRequestNode(*request_id
#ifdef FEATURE_VOICE_COMMAND
                                      ,(request_data->action_type == ACTION_TYPE_VOICE_COMMAND) ? TRUE : FALSE
                                      ,request_data->catalog_id
#endif /* FEATURE_VOICE_COMMAND */
                                      );
            if (OK != status)
            {
                EPGE_ERROR_DBG(("ENGAPIVRStartVoiceRecognition: Failed to add to VR request node"));
                (void)ENGAPIVRCancelVoiceRecognition(*request_id);
            }
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIVRStartVoiceRecognition :Failed to allocate memory for parameters"));
    }
    if (voice_data_request.num_params > 0)
    {
        APIFree(voice_data_request.param);
    }
    EPGE_EXIT_DBG(("ENGAPIVRStartVoiceRecognition"));

    return status;
}

STATUS ENGAPIVRStopVoiceRecognition(_in_ ULONG request_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVRStopVoiceRecognition"));

    status = APIStopVoiceRecognition(request_id);

    EPGE_DBG(("ENGAPIVRStopVoiceRecognition: APIStopVoiceRecognition: status = %d, request_id = 0x%x",status, request_id));
    EPGE_EXIT_DBG(("ENGAPIVRStopVoiceRecognition"));
    return status;
}

STATUS ENGAPIVRCancelVoiceRecognition(_in_ ULONG request_id)
{
    STATUS                  status = ERROR;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVRCancelVoiceRecognition"));

    if (OK == GetVRRequestNode(request_id, &request_node))
    {
#ifdef FEATURE_VOICE_COMMAND
        if (VCPWSC_API_HANDLE_INVALID != request_node->vc_request_handle)
        {
            EPGE_DBG(("ENGAPIVRCancelVoiceRecognition: cancelling voice command request: %d",
                    request_node->vc_request_handle));

            (void)ENGAPIVoiceCommandCancelRequest(request_node->vc_request_handle);
            (void)ENGAPIVoiceCommandDestroyRequest(request_node->vc_request_handle);
            request_node->vc_request_handle = VCPWSC_API_HANDLE_INVALID;
        }
#endif /* FEATURE_VOICE_COMMAND */
        request_node->request_id = DEFAULT_VR_REQUEST_HANDLE;
    }

    status = APICancelVoiceRecognition(request_id);
    EPGE_DBG(("ENGAPIVRCancelVoiceRecognition: request_id = %d",request_id));

    EPGE_EXIT_DBG(("ENGAPIVRCancelVoiceRecognition"));
    return status;
}

USHORT ENGAPIVRGetSentenceCount(_in_ ULONG request_id)
{
    USHORT                  sentence_count = 0;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVRGetSentenceCount"));

    if (OK == GetVRRequestNode(request_id, &request_node))
    {
        sentence_count = request_node->response_info.st_responses.number_of_responses;
    }

    EPGE_DBG(("ENGAPIVRGetSentenceCount: sentence_count = %d",sentence_count));
    EPGE_EXIT_DBG(("ENGAPIVRGetSentenceCount"));

    return sentence_count;
}

/* Actual implementation will be done in next sprint*/
void ENGAPIVRGetWordCount(_in_ ULONG request_id, _in_ USHORT size, _out_ USHORT *word_count)
{
    USHORT count = 0;

    EPGE_ENTRY_DBG(("ENGAPIVRGetWordCount"));
    if (size > 0 && NULL != word_count)
    {
        for(; count < size; count++)
        {
            word_count[count] = 0;
        }
    }
    EPGE_ENTRY_DBG(("ENGAPIVRGetWordCount"));
}

STATUS ENGAPIVRGetTranscriptionData(ULONG request_id,
                                         VR_RESPONSE_INFO **response_info)
{
    STATUS                  status = ERROR;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVRGetTranscriptionData"));

    if (OK == GetVRRequestNode(request_id, &request_node))
    {
        status = OK;
        *response_info = &request_node->response_info;
    }
    EPGE_DBG(("ENGAPIVRGetTranscriptionData: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIVRGetTranscriptionData"));
    return status;
}

STATUS ENGAPIVRGetFinalResponseFlag(ULONG request_id, BOOLEAN *final_flag)
{
    STATUS                  status = ERROR;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVRGetFinalResponseFlag"));

    if ((NULL != final_flag) &&
        (OK == GetVRRequestNode(request_id, &request_node)))
    {
        status = OK;
        *final_flag = request_node->response_info.final_response;
    }
    EPGE_DBG(("ENGAPIVRGetFinalResponseFlag: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIVRGetFinalResponseFlag"));
    return status;
}


STATUS ENGAPIVRGetResponseLanguage(_in_ ULONG request_id, _out_ UBYTE *response_lang)
{
    STATUS                  status = ERROR;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVRGetResponseLanguage"));

    if ((NULL != response_lang) &&
        (OK == GetVRRequestNode(request_id, &request_node)))
    {
        status = OK;
        memcpy(response_lang,
               &request_node->response_info.transcription_lang,
               sizeof(ISO639));
    }
    EPGE_DBG(("ENGAPIVRGetResponseLanguage: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIVRGetResponseLanguage"));
    return status;
}

#ifdef FEATURE_VOICE_COMMAND
STATUS ENGAPIVRGetVoiceCommandResponseInfo(
                                _in_ ULONG                   request_id,
                               _out_ VOICE_COMMAND_RESPONSE *response_info)
{
    STATUS                  status = ERROR;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVRGetVoiceCommandResponseInfo"));

    if (NULL == response_info)
    {
        EPGE_DBG(("ENGAPIVRGetVoiceCommandResponseInfo: NULL response_info passed"));
        EPGE_EXIT_DBG(("ENGAPIVRGetVoiceCommandResponseInfo"));
        return status;
    }

    status = GetVRRequestNode(request_id, &request_node);
    EPGE_DBG(("ENGAPIVRGetVoiceCommandResponseInfo: GetVRRequestNode: status[%d]"
        "request_id[%d] request_node[%p]", status, request_id, request_node));

    if ((OK == status) && (NULL != request_node))
    {
        status = ENGAPIVoiceCommandGetResponseInfo(
                        request_node->vc_request_handle, response_info);
    }
    EPGE_DBG(("ENGAPIVRGetVoiceCommandResponseInfo: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIVRGetVoiceCommandResponseInfo"));
    return status;
}
#endif /* FEATURE_VOICE_COMMAND */

/* Handles VR event */
STATUS VoiceRecognitionHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    VOICE_RESPONSE_PAYLOAD *response = NULL;

    if (NULL != payload)
    {
        response = (VOICE_RESPONSE_PAYLOAD *) payload;
        EPGE_DBG(("VoiceRecognitionHandler: data_type = %d",response->response_type));

        switch (response->response_type)
        {
            case VR_RESPONSE_TYPE_VOICE_EVENT:
                status = HandleVRDataEvent(response);
                break;

            case VR_RESPONSE_TYPE_VOICE_RESPONSE:
                status = HandleVRResponseStatus(response);
                break;

            default:
                break;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("VoiceRecognitionHandler: NULL payload"));
    }

    return status;
}

static STATUS HandleVRDataEvent(_in_ VOICE_RESPONSE_PAYLOAD *data_event)
{
    STATUS                  status = ERROR;
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_DBG(("HandleVRDataEvent: NotifyResultHandler[%p] voice_event[%d]\n",
        NotifyResultHandler, data_event->voice_response.data.voice_event));

#ifdef FEATURE_VOICE_COMMAND
    if (VOICE_DATA_TRANSACTION_COMPLETED == data_event->voice_response.data.voice_event)
    {
        if ((OK == GetVRRequestNode(data_event->session_id, &request_node)) &&
            (NULL != request_node) &&
            (VCPWSC_API_HANDLE_INVALID != request_node->vc_request_handle))
        {
            EPGE_DBG(("HandleVRDataEvent: Pending VOICE_DATA_TRANSACTION_COMPLETED event"));
            return OK;
        }
    }
#endif /* FEATURE_VOICE_COMMAND */
    if (NULL != NotifyResultHandler)
    {
        /* Notify to application */
        NotifyResultHandler(data_event);
        status = OK;
    }

    return status;
}

static STATUS HandleVRResponseStatus(_in_ VOICE_RESPONSE_PAYLOAD *data_event)
{
    STATUS                      status = ERROR;
    BOOLEAN                     notify = TRUE;
    VOICE_DATA_RESPONSE         response = {0};
    VR_REQUEST_INFO_NODE        *request_node = NULL;
#ifdef FEATURE_VOICE_COMMAND
    VCPWSC_API_HANDLE               request_handle = VCPWSC_API_HANDLE_INVALID;
    VOICE_COMMAND_REQUEST_INFO      request = {0};
    VOICE_COMMAND_RESPONSE_STATUS   voice_comand_status = {0};
#endif /* FEATURE_VOICE_COMMAND */

    if (OK != GetVRRequestNode(data_event->session_id, &request_node))
    {
        EPGE_DBG(("HandleVRResponseStatus: Application is not interested on response"));
        return OK;
    }

    /* If reponse is successful get the reponse data  */
    if (VOICE_RESPONSE_STATUS_OK == data_event->voice_response.data.voice_response.response_status)
    {
        response.response_length = data_event->voice_response.data.voice_response.response_len;
        response.response_data = (UBYTE *)APIMalloc(response.response_length);

        /* Get complete response */
        if (NULL != response.response_data)
        {
            status = APIGetVoiceResponse(
                        data_event->voice_response.data.voice_response.response_id,
                        &response);
            EPGE_DBG(("HandleVRResponseStatus: APIGetVoiceResponse: status = %d "
                "response_length = %d, response_status = %d response_type = %d "
                "session_id = %d response_id = %d",
                status, response.response_length, response.response_status,
                response.response_type, data_event->session_id,
                data_event->voice_response.data.voice_response.response_id));
        }

        if (OK == status)
        {
            /* Free previous memeory allocation if not freed */
            FreeVoiceResponseMemory(&request_node->response_info);
            if ((VOICE_RESPONSE_TYPE_JSON == response.response_type) &&
                (VOICE_RESPONSE_STATUS_OK == response.response_status))
            {
                /* copy response data */
                request_node->response_info.transcription_lang = response.response_language_model;
                request_node->response_info.request_id = data_event->session_id;
                /* parse json response */
                status = ParseJsonResponse(response.response_data,
                                &request_node->response_info, &data_event->response_status);
                EPGE_DBG(("HandleVRResponseStatus: ParseJsonResponse: status[%d] response_status[%d]",
                        status, data_event->response_status));
            }
            else
            {
                MapVoiceResponseStatusToVRResponseStatus(
                                        response.response_status,
                                        &data_event->response_status);

                status = ERROR;
                EPGE_ERROR_DBG(("HandleVRResponseStatus: APIMalloc failed or issue with response !!!!"));
            }
        }
        else
        {
            notify = FALSE;
            /* set error response status FAILED TO POPULATE RESPONSE */
        }
        if (NULL != response.response_data)
        {
            APIFree(response.response_data);
            response.response_data = NULL;
        }
    }
    else
    {
        MapVoiceResponseStatusToVRResponseStatus(
                        data_event->voice_response.data.voice_response.response_status,
                        &(data_event->response_status));
        EPGE_DBG(("HandleVRResponseStatus: response_status[%d] error_resp_id[%d]",
                data_event->response_status, data_event->error_id));
    }

    if ((TRUE == notify) && (NULL != NotifyResultHandler))
    {
        /* Notify to application */
        NotifyResultHandler(data_event);

#ifdef FEATURE_VOICE_COMMAND
        if ((VR_RESPONSE_STATUS_OK == data_event->response_status) &&
            (TRUE == request_node->response_info.final_response) &&
            ((NULL != request_node) && (TRUE == request_node->voice_command_flag)))
        {
            memcpy_s(request.language,
                     VOICE_COMMAND_LANGUAGE_CODE_LEN,
                     request_node->response_info.transcription_lang.lang,
                     VOICE_COMMAND_LANGUAGE_CODE_LEN);
            request.catalog_id = request_node->catalog_id;

            /* Current Design is to go with the first transcription received */
            request.text = request_node->response_info.st_responses.transcriptions[0].transcription;

            status = ENGAPIVoiceCommandSendRequest(&request,
                            VoiceCommandResponseCallback, &request_handle);
            EPGE_DBG(("HandleVRResponseStatus: ENGAPIVoiceCommandSendRequest: "
                    "status[%d]", status));
            if (OK == status)
            {
                request_node->vc_request_handle = request_handle;
            }
            else
            {
                voice_comand_status.request_handle = VCPWSC_API_HANDLE_INVALID;
                voice_comand_status.response_status = VCPWSC_API_STATUS_NOT_OK;
                voice_comand_status.error_id = VOICE_COMMAND_ERROR_ID_GENERAL;

                EPGE_DBG(("HandleVRResponseStatus: Notify voice command failure status"));
                NotifyVoiceCommandResponse(data_event->session_id, &voice_comand_status);
            }
        }
#endif /* FEATURE_VOICE_COMMAND */
    }
    return status;
}

/* VR_PARAM_MASK_APP_VERSION: No need to consider as it will be counted
 * by default in additional_req_params
 */
static USHORT GetRequestParamCount(_in_ VR_REQUEST_INFO *request_data)
{
    USHORT count = 0;

    if (MASK_SET(request_data, VR_PARAM_MASK_AUDIO_INPUT_DEVICE))
        count++;
    if (MASK_SET(request_data, VR_PARAM_MASK_DICTATION_LANG))
        count++;
    if (MASK_SET(request_data, VR_PARAM_MASK_CLIENT_ID))
        count++;
    if (MASK_SET(request_data, VR_PARAM_MASK_APP_INFO))
        count++;
    if (MASK_SET(request_data, VR_PARAM_MASK_APP_NAME))
        count++;

    return count;
}

static STATUS InitializeRequestData(VR_REQUEST_INFO *request_data,  VOICE_DATA_REQUEST *voice_data_request)
{
    STATUS status = ERROR;
    USHORT num_app_params = 0; /* Number of params set by application */
    USHORT total_num_params = 0; /* num_app_params +  Number of addational params set by Engine */

    /* calcualte num_app_params from the application request_data input*/
    num_app_params = GetRequestParamCount(request_data);
    total_num_params = num_app_params + sizeof(additional_req_params)/sizeof(additional_req_params[0]);

    EPGE_DBG(("InitializeRequestData: num_app_params = %d, total_num_params = %d",num_app_params,total_num_params));
    voice_data_request->param =
            (VOICE_DATA_REQUEST_PARAM *)APIMalloc(total_num_params * sizeof(VOICE_DATA_REQUEST_PARAM));
    if (NULL != voice_data_request->param)
    {
        memset(voice_data_request->param, 0x00, (total_num_params * sizeof(VOICE_DATA_REQUEST_PARAM)));
        voice_data_request->num_params = total_num_params;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("InitializeRequestData: APIMalloc failed!!!"));
    }

    return status;
}

static STATUS FillRequestData(_in_ VR_REQUEST_INFO *request_data,
    _out_ VOICE_DATA_REQUEST *voice_data_request, _out_ ADDITIONAL_REQUEST_DATA *additional_request_data)
{
    STATUS status = ERROR;
    USHORT num_params = 0;
    VOICE_DATA_REQUEST_PARAM *request_param = NULL;

    status = InitializeRequestData(request_data, voice_data_request);
    request_param = voice_data_request->param;

    if (status == OK)
    {
        if (NULL != voice_data_request->param)
        {
            if ((num_params < voice_data_request->num_params) &&
                MASK_SET(request_data, VR_PARAM_MASK_AUDIO_INPUT_DEVICE))
            {
                request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_NAME;
                request_param->param_data = (void *) &(request_data->input_device);
                request_param++;
                num_params++;
            }

            if ((num_params < voice_data_request->num_params) &&
                MASK_SET(request_data, VR_PARAM_MASK_DICTATION_LANG))
            {
                request_param->param_type= VOICE_DATA_PARAM_TYPE_PREF_LANGUAGE_MODEL;
                request_param->param_data = (void *) &(request_data->dictation_lang);
                request_param++;
                num_params++;
            }

            if ((num_params < voice_data_request->num_params) &&
                MASK_SET(request_data, VR_PARAM_MASK_CLIENT_ID))
            {
                request_param->param_type = VOICE_DATA_PARAM_TYPE_CLIENT_ID;
                request_param->param_data = (void *) (request_data->client_id);
                request_param++;
                num_params++;
            }

            if ((num_params < voice_data_request->num_params) &&
                MASK_SET(request_data, VR_PARAM_MASK_APP_INFO))
            {
                request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_INFO;
                request_param->param_data = (void *) &(request_data->app_info);
                request_param++;
                num_params++;
            }

            if ((num_params < voice_data_request->num_params) &&
                MASK_SET(request_data, VR_PARAM_MASK_APP_NAME))
            {
                request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_NAME;
                request_param->param_data = (void *)(request_data->app_name);
                request_param++;
                num_params++;
            }

            if ((num_params < voice_data_request->num_params) &&
                MASK_SET(request_data, VR_PARAM_MASK_APP_VERSION))
            {
                request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_VERSION;
                request_param->param_data = (void *)(request_data->app_version);
                request_param++;
                num_params++;
            }

            FillAdditionalRequestData(request_data,
                voice_data_request, additional_request_data, request_param, &num_params);

            voice_data_request->num_params = num_params; /* assigning number of params filled to request params*/
        }
    }

    EPGE_DBG(("FillRequestData status = 0x%x",status));
    return status;
}

/* FillOtherRequestData: Fill other mandatory request data, whose information is
 not with application but available with Engine */
static void FillAdditionalRequestData(_in_ VR_REQUEST_INFO *request_data,_in_ VOICE_DATA_REQUEST *voice_data_request,
    _out_ ADDITIONAL_REQUEST_DATA *additional_request_data,
    _out_ VOICE_DATA_REQUEST_PARAM *request_param, _out_ USHORT *num_params)
{
    STATUS status = ERROR;
    DIAGNOSTICS_SOFTWARE software_diagnostics = {{0}};
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    USHORT  domain_id_len = VGDRM_DOMAIN_ID_LENGTH;

    status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, RECVSOFTWARE);
    status |= ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);

    if (status == OK)
    {
        if ((*num_params < voice_data_request->num_params) &&
                !MASK_SET(request_data, VR_PARAM_MASK_APP_VERSION)) /* If not set by App, eng has to set it explictly */
        {
            APIStrnCpy (additional_request_data->app_version, software_diagnostics.componentVersionID, VERSION_STRING_SIZE);
            request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_VERSION;
            request_param->param_data = (void *) (additional_request_data->app_version);
            request_param++;
            (*num_params)++;
        }

        if (*num_params < voice_data_request->num_params)
        {
            APIStrnCpy (additional_request_data->device_model, software_diagnostics.componentVersionID, VERSION_STRING_SIZE);
            request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_MODEL;
            request_param->param_data = (void *) (additional_request_data->device_model);
            request_param++;
            (*num_params)++;
        }

        if (*num_params < voice_data_request->num_params)
        {
            FORM_SUBMODEL(additional_request_data->device_submodel, hardware_diagnostics);

            request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_SUBMODEL;
            request_param->param_data = (void *) (additional_request_data->device_submodel);
            request_param++;
            (*num_params)++;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("FillAdditionalRequestData: diagnostics api's failed with 0x%x",status));
    }

    if ((*num_params < voice_data_request->num_params) &&
            (VIDEOGUARD_IsDomainIdAvailable() == TRUE))
    {
        request_param->param_type = VOICE_DATA_PARAM_TYPE_SUBSCRIBER_ID;
        VIDEOGUARD_GetDomainId(additional_request_data->subscriber_id, &domain_id_len);
        request_param->param_data = (void *) (additional_request_data->subscriber_id);
        request_param++;
        (*num_params)++;
    }

    /* Note: Temporarly network_type is hardocded. once moca integration is done, this string should be
        read from core */
    if (*num_params < voice_data_request->num_params)
    {
        APIStrnCpy(additional_request_data->network_type, NETWORK_TYPE_ETHERNET, NETWORK_TYPE_SIZE);
        request_param->param_type = VOICE_DATA_PARAM_TYPE_NETWORK_TYPE;
        request_param->param_data = (void *) (additional_request_data->network_type);
        request_param++;
        (*num_params)++;
    }

    EPGE_DBG(("FillAdditionalRequestData: Appversion[%s]:  Device model [%s] : Devicesubmodel [%s] : Subscriber id [%S] : network interface [%s]",
        additional_request_data->app_version, additional_request_data->device_model,additional_request_data->device_submodel,additional_request_data->subscriber_id,additional_request_data->network_type));
}

static void FreeVoiceResponseMemory(_in_ VR_RESPONSE_INFO *vr_response)
{
    USHORT count = 0;
    SENTENCE_TRANSCRIPTION *ptr_trans= NULL;

    EPGE_DBG(("FreeVoiceResponseMemory number of responses = %d\n",vr_response->st_responses.number_of_responses));

    if (vr_response->st_responses.number_of_responses > 0)
    {
        if (NULL != vr_response->st_responses.confidences)
        {
            EPGE_DBG(("FreeVoiceResponseMemory: confidences memory being freed = 0x%x",
                vr_response->st_responses.confidences));
            APIFree(vr_response->st_responses.confidences);
            vr_response->st_responses.confidences = NULL;
        }
        if (NULL != vr_response->st_responses.transcriptions)
        {
            ptr_trans = vr_response->st_responses.transcriptions;
            for (count = 0; (count < vr_response->st_responses.number_of_responses) && ptr_trans;
                    count++, ptr_trans++)
            {
                EPGE_DBG(("FreeVoiceResponseMemory: transscription memory being freed = 0x%x, count = %d",
                    ptr_trans->transcription, count));
                APIFree(ptr_trans->transcription);
                ptr_trans->transcription = NULL;
            }
            EPGE_DBG(("FreeVoiceResponseMemory: transscriptions memory being freed = 0x%x",
                vr_response->st_responses.transcriptions));
            APIFree(vr_response->st_responses.transcriptions);
            vr_response->st_responses.transcriptions = NULL;
        }
        memset(&vr_response->transcription_lang, 0, sizeof(ISO639));
        vr_response->st_responses.number_of_responses = 0;
        vr_response->request_id = DEFAULT_VR_REQUEST_HANDLE;
    }
}

static STATUS DecodeVoiceResponse(_in_ VR_RESPONSE_PARAM_TYPE param_type,
    _in_ SYSTEMUTIL_JSON_Item json_object, _out_ VR_RESPONSE_INFO *vr_response)
{
    STATUS status = ERROR;
    USHORT number_of_responses = 0;
    USHORT count = 0;
    USHORT string_length = 0;
    UBYTE *string = NULL;
    UBYTE *op_string = NULL;
    SENTENCE_CONFIDENCE *confidences = NULL;
    SENTENCE_TRANSCRIPTION *st_transcription = NULL;
    SYSTEMUTIL_JSON_Item json_object_element = NULL;
    UBYTE *result_format = NULL;
    SYSTEMUTIL_JSON_Item json_object_temp = json_object;

    EPGE_DBG(("DecodeVoiceResponse: param_type = 0x%x, json_object = 0x%x",param_type, json_object));

    switch(param_type)
    {
        case VR_RESPONSE_PARAM_FINAL_RESPONSE:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "final_response");
            if (json_object != NULL)
            {
                vr_response->final_response = (USHORT)SYSTEMUTIL_JSON_Item_GetUInt32(json_object);
                status = OK;
                EPGE_DBG(("DecodeVoiceResponse: final_response = %d",vr_response->final_response));
                if(TRUE == vr_response->final_response)
                {
                    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object_temp, "NMAS_PRFX_SESSION_ID");
                    if (NULL != json_object)
                    {
                        APIStrnCpy(vr_response->session_id,
                            SYSTEMUTIL_JSON_Item_GetString(json_object),
                            (MAX_SESSION_ID_LENGTH + 1));
                        EPGE_DBG(("DecodeVoiceResponse: Nuance session id: %s", vr_response->session_id));
                    }
                }
            }
            break;
        case VR_RESPONSE_PARAM_STATUS_CODE:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "status_code");
            if (NULL != json_object)
            {
                vr_response->status_code = (USHORT)SYSTEMUTIL_JSON_Item_GetUInt32(json_object);
                status = OK;
                EPGE_DBG(("DecodeVoiceResponse: status_code = %d",vr_response->status_code));
            }
            break;
        case VR_RESPONSE_PARAM_RESULT_FORMAT:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "result_format");
            if (NULL != json_object)
            {
                result_format = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                EPGE_DBG(("DecodeVoiceResponse: result_format = %s",result_format));
                if (VR_IS_EMPTY_FINAL_RESPONSE(result_format))
                {
                    EPGE_DBG(("DecodeVoiceResponse: Received empty_final_response from server"));
                    break;
                }
                status = OK;
            }
            break;
        case VR_RESPONSE_PARAM_CONFIDENCES:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "confidences");
            if (NULL != json_object)
            {
                number_of_responses = vr_response->st_responses.number_of_responses = SYSTEMUTIL_JSON_Array_GetSize(json_object);
                EPGE_DBG(("DecodeVoiceResponse: number_of_responses = %d",number_of_responses));
                confidences = vr_response->st_responses.confidences =
                    (SENTENCE_CONFIDENCE *)APIMalloc(number_of_responses * sizeof(SENTENCE_CONFIDENCE));
                for (count = 0; count < number_of_responses; count++,confidences++)
                {
                    json_object_element = SYSTEMUTIL_JSON_Array_GetItem(json_object, count);
                    confidences->confidence = (USHORT)SYSTEMUTIL_JSON_Item_GetUInt32(json_object_element);
                    EPGE_DBG(("DecodeVoiceResponse: confidences = %d",confidences->confidence));
                }
                status = OK;
            }
            break;
        case VR_RESPONSE_PARAM_TRANSCRIPTIONS:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "transcriptions");
            if (NULL != json_object)
            {
                number_of_responses = vr_response->st_responses.number_of_responses;
                st_transcription = vr_response->st_responses.transcriptions =
                    (SENTENCE_TRANSCRIPTION *)APIMalloc(number_of_responses * sizeof(SENTENCE_TRANSCRIPTION));
                for (count = 0; count < number_of_responses; count++, st_transcription++)
                {
                    json_object_element = (SYSTEMUTIL_JSON_Item)SYSTEMUTIL_JSON_Array_GetItem(json_object, count);
                    string = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_object_element);
                    if (NULL != string)
                    {
                        APIStrLen(string, &string_length);
                        op_string = st_transcription->transcription =
                            (UBYTE *)APIMalloc(string_length + 1);
                        if (op_string && (string_length > 0))
                        {
                            op_string[string_length] = '\0';
                            memcpy(op_string, string, string_length);
                            EPGE_DBG(("DecodeVoiceResponse transcription =  %s", op_string));
                        }
                    }
                }
                status = OK;
            }
            break;
        default:
            break;
    }

    EPGE_DBG(("DecodeVoiceResponse: status = %d",status));
    return status;
}

static STATUS ParseJsonResponse(_in_ UBYTE                  *response,
                                _out_ VR_RESPONSE_INFO      *vr_response,
                                _out_ VR_RESPONSE_STATUS    *response_status)
{
    STATUS status = OK;
    VR_RESPONSE_PARAM_TYPE param_type = VR_RESPONSE_PARAM_FINAL_RESPONSE;
    SYSTEMUTIL_JSON_Item json_object = NULL;

    EPGE_DBG(("ParseJsonResponse"));

    if (NULL == vr_sysutil_context)
    {
        /* Create once and don't destory */
        SYSTEMUTIL_CTX_ContextCreate(&vr_sysutil_context,
             (SYSTEMUTIL_CTX_AllocMemFunc)VR_MEM_ALLOC_FN, (SYSTEMUTIL_CTX_FreeMemFunc) VR_MEM_FREE_FN, NULL, NULL);
    }

    if (NULL != vr_sysutil_context)
    {
        json_object = SYSTEMUTIL_JSON_Parse((const char*)response, vr_sysutil_context);
        EPGE_DBG(("ParseJsonResponse: json_object[%p]", json_object));

        status = DecodeVoiceResponse(VR_RESPONSE_PARAM_RESULT_FORMAT, json_object, vr_response);
        if (OK != status)
        {
            *response_status = VR_RESPONSE_STATUS_EMPTY_FINAL_RESPONSE;
            param_type = VR_RESPONSE_PARAM_END; // No need to process further
        }

        for (; (param_type < VR_RESPONSE_PARAM_END) && (NULL != json_object); param_type++)
        {
            status = DecodeVoiceResponse(param_type, json_object, vr_response);
            if (status != OK)
            {
                *response_status = VR_RESPONSE_STATUS_RESPONSE_ERROR;
                break;
            }
        }
        if(json_object != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(json_object);
            json_object = NULL;
        }
        if (OK == status)
        {
            *response_status = VR_RESPONSE_STATUS_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ParseJsonResponse : failed to create the systemutil context."));
        status = ERROR;
    }

    EPGE_DBG(("ParseJsonResponse: status = %d",status));
    return status;
}

static void VoiceResponseCallback(_in_ ULONG request_id, _in_ VOICE_RESPONSE *response)
{
    VOICE_RESPONSE_PAYLOAD payload = {0};

    if (NULL != response)
    {
        payload.session_id = request_id;
        payload.response_type = (VOICE_DATA_TYPE_EVENT == response->data_type) ?
                    VR_RESPONSE_TYPE_VOICE_EVENT : VR_RESPONSE_TYPE_VOICE_RESPONSE;
        payload.error_id = (NULL != response->data.voice_response.error_response) ?
                    response->data.voice_response.error_response->error_resp_id :
                    VR_ERROR_ID_INVALID;
        payload.voice_response = *response;

        EPGE_DBG(("VoiceResponseCallback: request_id[%u] data_type[%u] "
                "response_type[%u] error_id[%d]", request_id,
                response->data_type, payload.response_type, payload.error_id));

        APISendSelfEvent(AP_EV_MISC_VOICE_RECOGNITION_EVENT,
                         &payload,
                         sizeof(VOICE_RESPONSE_PAYLOAD));
    }
    else
    {
        EPGE_ERROR_DBG(("VoiceResponseCallback: NULL payload in the callback"));
    }
}

static void MapVoiceResponseStatusToVRResponseStatus(
                                    VOICE_RESPONSE_STATUS   status,
                                    VR_RESPONSE_STATUS      *response_status)
{
    switch (status)
    {
        case VOICE_RESPONSE_STATUS_OK:
            *response_status = VR_RESPONSE_STATUS_OK;
            break;

        case VOICE_RESPONSE_STATUS_NOT_OK:
            *response_status = VR_RESPONSE_STATUS_NOT_OK;
            break;

        case VOICE_RESPONSE_STATUS_RETRY:
            *response_status = VR_RESPONSE_STATUS_RETRY;
            break;

        case VOICE_RESPONSE_STATUS_QUERY_ERROR:
            *response_status = VR_RESPONSE_STATUS_QUERY_ERROR;
            break;

        case VOICE_RESPONSE_STATUS_BAD_REQUEST:
            *response_status = VR_RESPONSE_STATUS_BAD_REQUEST;
            break;

        case VOICE_RESPONSE_STATUS_UNAUTHORIZED:
            *response_status = VR_RESPONSE_STATUS_UNAUTHORIZED;
            break;

        case VOICE_RESPONSE_STATUS_SERVER_ERROR:
            *response_status = VR_RESPONSE_STATUS_SERVER_ERROR;
            break;

        case VOICE_RESPONSE_STATUS_SOURCE_ERROR:
            *response_status = VR_RESPONSE_STATUS_SOURCE_ERROR;
            break;

        case VOICE_RESPONSE_STATUS_HTTP_COMM_ERROR:
            *response_status = VR_RESPONSE_STATUS_HTTP_COMM_ERROR;
            break;

        case VOICE_RESPONSE_STATUS_TIMED_OUT:
            *response_status = VR_RESPONSE_STATUS_TIMED_OUT;
            break;

        case VOICE_RESPONSE_STATUS_INVALID_PARAMETER:
            *response_status = VR_RESPONSE_STATUS_INVALID_PARAMETER;
            break;

        default:
            break;
    }
}

static STATUS AddVRRequestNode(_in_ ULONG   request_id
#ifdef FEATURE_VOICE_COMMAND
                               ,_in_ BOOLEAN vc_flag
                               ,_in_ UBYTE   catalog_id
#endif /* FEATURE_VOICE_COMMAND */
                               )
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < VR_MAX_REQUEST; loop_idx ++)
    {
        if (DEFAULT_VR_REQUEST_HANDLE == f_vr_request_node[loop_idx].request_id)
        {
            status = OK;
            f_vr_request_node[loop_idx].request_id = request_id;
#ifdef FEATURE_VOICE_COMMAND
            f_vr_request_node[loop_idx].catalog_id = catalog_id;
            f_vr_request_node[loop_idx].voice_command_flag = vc_flag;
            f_vr_request_node[loop_idx].vc_request_handle = VCPWSC_API_HANDLE_INVALID;
#endif /* FEATURE_VOICE_COMMAND */
            break;
        }
    }
    EPGE_DBG(("AddVRRequestNode: status[%u] request_id[%u]", status, request_id));
    return status;
}

static STATUS GetVRRequestNode(_in_ ULONG                   request_id,
                               _out_ VR_REQUEST_INFO_NODE   **request_node)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < VR_MAX_REQUEST; loop_idx ++)
    {
        if (request_id == f_vr_request_node[loop_idx].request_id)
        {
            status = OK;
            *request_node = &(f_vr_request_node[loop_idx]);
            break;
        }
    }
    EPGE_DBG(("GetVRRequestNode: status[%d]", status));
    return status;
}

#ifdef FEATURE_VOICE_COMMAND
static STATUS GetVRRequestNodeByRequestHandle(_in_ VCPWSC_API_HANDLE        request_handle,
                                              _out_ VR_REQUEST_INFO_NODE    **request_node)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < VR_MAX_REQUEST; loop_idx ++)
    {
        if (request_handle == f_vr_request_node[loop_idx].vc_request_handle)
        {
            status = OK;
            *request_node = &(f_vr_request_node[loop_idx]);
            break;
        }
    }
    EPGE_DBG(("GetVRRequestNodeByRequestHandle: status[%d]", status));
    return status;
}

static void NotifyVoiceCommandResponse(
                _in_ ULONG                          session_id,
                _in_ VOICE_COMMAND_RESPONSE_STATUS  *resp_status)
{
    VOICE_RESPONSE_PAYLOAD  data_event = {0};

    EPGE_DBG(("NotifyVoiceCommandResponse: session_id[%d] NotifyResultHandler[%p]",
            session_id, NotifyResultHandler));
    if (NULL != NotifyResultHandler)
    {
        data_event.session_id = session_id;
        data_event.response_type = VR_RESPONSE_TYPE_VOICE_COMMAND;

        MapVoiceCommandResponseToVRResponseStatus(
                resp_status->response_status,
                &data_event.response_status);

        MapVoiceCommandErrorId(resp_status->error_id,
                &data_event.error_id);

        EPGE_DBG(("NotifyVoiceCommandResponse: response_status[%d] error_id[%d]",
                data_event.response_status, data_event.error_id));

        NotifyResultHandler(&data_event);
    }
}

static void VoiceCommandResponseCallback(_in_ VOICE_COMMAND_RESPONSE_STATUS *resp_status)
{
    VOICE_RESPONSE_PAYLOAD  data_event = {0};
    VR_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_DBG(("VoiceCommandResponseCallback: received, response_status[%p]", resp_status));
    if (NULL != resp_status)
    {
        if (OK == GetVRRequestNodeByRequestHandle(resp_status->request_handle, &request_node))
        {
            NotifyVoiceCommandResponse(request_node->request_id, resp_status);

            /* Destroy the request  */
            ENGAPIVoiceCommandDestroyRequest(resp_status->request_handle);
            request_node->vc_request_handle = VCPWSC_API_HANDLE_INVALID;

            if (NULL != NotifyResultHandler)
            {
                EPGE_DBG(("VoiceCommandResponseCallback: Sending "
                        "VOICE_DATA_TRANSACTION_COMPLETED event"));

                data_event.response_type = VR_RESPONSE_TYPE_VOICE_EVENT;
                data_event.session_id = request_node->request_id;
                data_event.voice_response.data_type = VOICE_DATA_TYPE_EVENT;
                data_event.voice_response.data.voice_event = VOICE_DATA_TRANSACTION_COMPLETED;
                NotifyResultHandler(&data_event);
            }
        }
        else
        {
            EPGE_DBG(("VoiceCommandResponseCallback: request not interested"));
        }
    }
}

static void MapVoiceCommandResponseToVRResponseStatus(
                                _in_ VCPWSC_API_STATUS      vc_status,
                                _out_ VR_RESPONSE_STATUS    *response_status)
{
    switch (vc_status)
    {
        case VCPWSC_API_STATUS_OK:
        {
            *response_status = VR_RESPONSE_STATUS_OK;
        }
            break;

        case VCPWSC_API_STATUS_INVALID_PARAMETER:
        {
            *response_status = VR_RESPONSE_STATUS_INVALID_PARAMETER;
        }
            break;

        case VCPWSC_API_STATUS_TIMED_OUT:
        {
            *response_status = VR_RESPONSE_STATUS_TIMED_OUT;
        }
            break;

        case VCPWSC_API_STATUS_HTTP_COMM_ERROR:
        {
            *response_status = VR_RESPONSE_STATUS_HTTP_COMM_ERROR;
        }
            break;

        case VCPWSC_API_STATUS_SERVER_ERROR:
        {
            *response_status = VR_RESPONSE_STATUS_SERVER_ERROR;
        }
            break;

        case VCPWSC_API_STATUS_PARSER_ERROR:
        case VCPWSC_API_STATUS_MEMORY_UNAVAILABLE:
        {
            *response_status = VR_RESPONSE_STATUS_NOT_OK; // To be mapped
        }
            break;

        default:
        {
            *response_status = VR_RESPONSE_STATUS_NOT_OK;
        }
            break;
    }
    EPGE_DBG(("MapVoiceCommandResponse: vc_status[%d] *response_status[%d]",
            vc_status, *response_status));
}

static void MapVoiceCommandErrorId(_in_ VOICE_COMMAND_ERROR_ID  error_id,
                                   _out_ VR_ERROR_ID            *voice_error_id)
{
    switch (error_id)
    {
        case VOICE_COMMAND_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST:
        {
            *voice_error_id = VR_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_HTTP_COULDNT_CONNECT:
        {
            *voice_error_id = VR_ERROR_ID_HTTP_COULDNT_CONNECT;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_HTTP_SSL_COULDNT_CONNECT:
        {
            *voice_error_id = VR_ERROR_ID_HTTP_SSL_COULDNT_CONNECT;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE:
        {
            *voice_error_id = VR_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_UNDEF:
        {
            *voice_error_id = VR_ERROR_ID_INVALID;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_INPUT_PARAMETER_ERROR:
        {
            *voice_error_id = VR_ERROR_ID_VOICE_COMMAND_INPUT_PARAMETER_ERROR;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_SCHEMA_FILE_INTERNAL_ERROR:
        {
            *voice_error_id = VR_ERROR_ID_VOICE_COMMAND_INTERNAL_ERROR_IN_SCHEMA_FILE;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_COMMAND_MISSING_ERROR:
        {
            *voice_error_id = VR_ERROR_ID_VOICE_COMMAND_COMMAND_MISSING_IN_SERVER_ERROR;
        }
            break;

        case VOICE_COMMAND_ERROR_ID_SERVER_INTERNAL_ERROR:
        {
            *voice_error_id = VR_ERROR_ID_VOICE_COMMAND_INTERNAL_SERVER_ERROR;
        }
            break;

        default:
        case VOICE_COMMAND_ERROR_ID_GENERAL:
        {
            *voice_error_id = VR_ERROR_ID_GENERAL;
        }
            break;
    }
    EPGE_DBG(("MapVoiceCommandErrorId: error_id[%d] *voice_error_id[%d]",
            error_id, *voice_error_id));
}
#endif /* FEATURE_VOICE_COMMAND */

#ifdef ENABLE_VOICE_INJECTION
STATUS ENGAPIVRStartVoiceInjection(_in_ UBYTE *file_name)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVRStartVoiceInjection"));

    status = APIStartInjector(file_name);
    EPGE_DBG(("ENGAPIVRStartVoiceInjection: APIStartInjector: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIVRStartVoiceInjection"));

    return status;
}
#endif /* ENABLE_VOICE_INJECTION */

