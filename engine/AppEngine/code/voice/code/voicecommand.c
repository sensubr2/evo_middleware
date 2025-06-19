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
 *  Task/Module Name    :  Engine interface for voice command Module
 *  File Name           :  voicecommand.c
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
/* General Includes */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "locator.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* System util includes for JSON functionalities */
#include "systemutil_ctx.h"
#include "systemutil_json.h"

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#endif

/* VCPWS Client interface */
#include "vcpwsc_api.h"

/* Internal includes */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "appenglog.h"
#include "voicecommand.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICECOMMAND_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/***************** local structure and enumaration declaration ****************/
#define VC_MAX_REQUEST          (1)

#define JSON_TAG_ACTION         (const char *)"action"
#define JSON_TAG_KEYCODE        (const char *)"keycode"
#define JSON_TAG_PARAMETERS     (const char *)"parameters"
#define JSON_TAG_LIST           (const char *)"list"
#define JSON_TAG_NAME           (const char *)"name"
#define JSON_TAG_TYPE           (const char *)"type"
#define JSON_TAG_VALUE          (const char *)"value"
#define JSON_TAG_ERROR_ID       (const char *)"id"
#define JSON_TAG_ERROR_DESC     (const char *)"description"

#define ERROR_ID_MAX_LENGTH         (5)

#define ERROR_INPUT_PARAMETER       "E2103"
#define ERROR_SCHEMA_FILE_INTERNAL  "E2401"
#define ERROR_COMMAND_MISSING       "E2404"
#define ERROR_SERVER_INTERNAL       "E2500"

#define MEM_ALLOC_FN                APIMalloc
#define MEM_FREE_FN                 APIFree

/* Json response param */
typedef enum _VOICE_COMMAND_RESPONSE_PARAM_TYPE
{
    VOICE_COMMAND_RESPONSE_PARAM_START,
    VOICE_COMMAND_RESPONSE_PARAM_ACTION,
    VOICE_COMMAND_RESPONSE_PARAM_KEY_CODE,
    VOICE_COMMAND_RESPONSE_PARAM_PARAMETERS,
    VOICE_COMMAND_RESPONSE_PARAM_LIST,
    VOICE_COMMAND_RESPONSE_PARAM_END,

    /* Json error response param */
    VOICE_COMMAND_RESPONSE_PARAM_ERROR_START,
    VOICE_COMMAND_RESPONSE_PARAM_ERROR_ID,
    VOICE_COMMAND_RESPONSE_PARAM_ERROR_DESCRIPTION,
    VOICE_COMMAND_RESPONSE_PARAM_ERROR_END
} VOICE_COMMAND_RESPONSE_PARAM_TYPE;

typedef struct _VC_REQUEST_INFO_NODE
{
    VCPWSC_API_HANDLE           vc_request_handle;
    VOICE_COMMAND_RESPONSE      response;
    VOICE_COMMAND_RESPONSE_CB   response_cb;
} VC_REQUEST_INFO_NODE;

/***************** local file static members **********************************/
static SYSTEMUTIL_CTX_Context f_voice_command_sysutil_context = NULL;
static VC_REQUEST_INFO_NODE f_vc_request_node[VC_MAX_REQUEST] = {{0}};

/***************** local static function declaration **************************/
static void VCPWSCResponseCallback(_in_ VCPWSC_API_RESPONSE_CB_INFO *response);
static STATUS DecodeStringParam(_in_ SYSTEMUTIL_JSON_Item   json_object,
                                _in_ const char             *name,
                                _out_ UBYTE                 **string_param);
static STATUS DecodeIntegerParam(_in_ SYSTEMUTIL_JSON_Item  json_object,
                                 _in_ const char            *name,
                                 _out_ ULONG                *integer_param);
static STATUS DecodeCommandParamList(_in_ SYSTEMUTIL_JSON_Item      json_object,
                                     _out_ VOICE_COMMAND_RESPONSE   *response);
static STATUS DecodeVoiceCommandResponse(
                            _in_ VOICE_COMMAND_RESPONSE_PARAM_TYPE  param_type,
                            _in_ SYSTEMUTIL_JSON_Item               json_object,
                            _out_ VOICE_COMMAND_RESPONSE            *response);
static STATUS ParseVoiceCommandJsonResponse(
                            _in_ UBYTE                      *response_json,
                            _in_out_ VOICE_COMMAND_RESPONSE *response_info);
static void MapErrorIdStringToErrorId(_in_ UBYTE                    *error_tag,
                                      _out_ VOICE_COMMAND_ERROR_ID  *error_id);
static void FreeVoiceCommandResponse(_in_ VOICE_COMMAND_RESPONSE *response);
#ifdef _DEBUG
static void PrintVoiceCommandResponse(_in_ VOICE_COMMAND_RESPONSE *response);
#endif
static STATUS GetVCRequestNode(_in_ VCPWSC_API_HANDLE       request_handle,
                               _out_ VC_REQUEST_INFO_NODE   **request_node);
static STATUS GetFreeVCRequestNode(_out_ VC_REQUEST_INFO_NODE   **request_node);
static STATUS FreeVCRequestNode(_in_ VCPWSC_API_HANDLE request_handle);

STATUS ENGAPIVoiceCommandSendRequest(
                            _in_ VOICE_COMMAND_REQUEST_INFO *request,
                            _in_ VOICE_COMMAND_RESPONSE_CB  response_cb,
                            _out_ VCPWSC_API_HANDLE         *request_handle)
{
    VCPWSC_API_STATUS           status = VCPWSC_API_STATUS_NOT_OK;
    VCPWSC_API_REQUEST_PARAM    request_param[VOICE_COMMAND_REQUEST_PARAM_MAX] = {{0}};
    VCPWSC_API_REQUEST_INFO     request_info = {0};
    CA_STB_IDENTITY_INFO        stb_id = {{{0},}, 0, 0, {0}};
    VC_REQUEST_INFO_NODE        *request_node = NULL;
    UBYTE                       region_id = 0;
    UBYTE                       param_count = 0;

    EPGE_ENTRY_DBG(("ENGAPIVoiceCommandSendRequest"));
    if ((NULL == request) || (NULL == request->text) || (NULL == request_handle))
    {
        EPGE_DBG(("ENGAPIVoiceCommandSendRequest: NULL input passed"));
        EPGE_EXIT_DBG(("ENGAPIVoiceCommandSendRequest"));
        return status;
    }

    request_param[param_count].param_type = VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT;
    request_param[param_count].param_data = (void *) (request->text);
    param_count ++;

    request_param[param_count].param_type = VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID;
    request_param[param_count].param_data = (void *) ((ULONG)request->catalog_id);
    param_count ++;

    request_param[param_count].param_type = VCPWSC_API_PARAM_TYPE_LANGUAGE;
    request_param[param_count].param_data = (void *) (request->language);
    param_count ++;

    if (GCA_OK == APICAGetSTBIdentity(&stb_id))
    {
        request_param[param_count].param_type = VCPWSC_API_PARAM_TYPE_STB_ID;
        request_param[param_count].param_data = (void *) (stb_id.stb_id);
        param_count ++;
    }

    if (OK == VIDEOGUARD_GetRegionID(&region_id))
    {
        request_param[param_count].param_type = VCPWSC_API_PARAM_TYPE_STB_REGION_ID;
        request_param[param_count].param_data = (void *) ((ULONG)region_id);
        param_count ++;
    }

    status = GetFreeVCRequestNode(&request_node);
    if ((OK == status) && (NULL != request_node))
    {
        /* Assigning the response callback */
        request_node->response_cb = response_cb;

        request_info.num_params = param_count;
        request_info.param = request_param;
        status = VCPWSC_API_SendRequest(&request_info,
                                VCPWSCResponseCallback, request_handle);
        EPGE_DBG(("ENGAPIVoiceCommandSendRequest: VCPWSC_API_SendRequest: "
                "status[%d] request_handle[%x] param_count[%d] text[%s]",
                status, *request_handle, param_count, request->text));

        if (VCPWSC_API_STATUS_OK == status)
        {
            request_node->vc_request_handle = *request_handle;
        }
        else
        {
            status = ERROR;
            request_node->vc_request_handle = VCPWSC_API_HANDLE_INVALID;

            EPGE_ERROR_DBG(("ENGAPIVoiceCommandDestroyRequest: "
                    "VCPWSC_API_SendRequest: failed status[%d]", status));
        }
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIVoiceCommandDestroyRequest: Free slot not found"));
    }

    EPGE_EXIT_DBG(("ENGAPIVoiceCommandDestroyRequest"));

    return (VCPWSC_API_STATUS_OK == status) ? OK : ERROR;
}

STATUS ENGAPIVoiceCommandCancelRequest(_in_ VCPWSC_API_HANDLE request_handle)
{
    VCPWSC_API_STATUS       status = VCPWSC_API_STATUS_OK;
    VC_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVoiceCommandCancelRequest"));
    EPGE_DBG(("ENGAPIVoiceCommandCancelRequest: request_handle[%x]", request_handle));

    if (OK == GetVCRequestNode(request_handle, &request_node))
    {
        /* Cancel the request if response not received */
        if (request_node->response.status.request_handle != request_handle)
        {
            status = VCPWSC_API_CancelRequest(request_handle);
            EPGE_DBG(("ENGAPIVoiceCommandCancelRequest: VCPWSC_API_CancelRequest: "
                        "status[%d] request_handle[%x]", status, request_handle));
        }
    }
    EPGE_DBG(("ENGAPIVoiceCommandCancelRequest: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIVoiceCommandCancelRequest"));
    return (VCPWSC_API_STATUS_OK == status) ? OK : ERROR;
}

STATUS ENGAPIVoiceCommandDestroyRequest(_in_ VCPWSC_API_HANDLE request_handle)
{
    VCPWSC_API_STATUS       status = VCPWSC_API_STATUS_NOT_OK;
    VC_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVoiceCommandDestroyRequest"));
    EPGE_DBG(("ENGAPIVoiceCommandDestroyRequest: request_handle[%x]", request_handle));

    if (OK == GetVCRequestNode(request_handle, &request_node))
    {
        FreeVoiceCommandResponse(&request_node->response);
        FreeVCRequestNode(request_handle);
        EPGE_DBG(("ENGAPIVoiceCommandDestroyRequest: response freed"));
    }

    status = VCPWSC_API_DestroyRequest(request_handle);
    EPGE_DBG(("ENGAPIVoiceCommandDestroyRequest: VCPWSC_API_DestroyRequest: "
                "status[%d] request_handle[%x]", status, request_handle));

    EPGE_EXIT_DBG(("ENGAPIVoiceCommandDestroyRequest"));

    return (VCPWSC_API_STATUS_OK == status) ? OK : ERROR;
}

STATUS ENGAPIVoiceCommandGetResponseInfo(
                            _in_ VCPWSC_API_HANDLE          request_handle,
                            _out_ VOICE_COMMAND_RESPONSE    *response_info)
{
    STATUS                  status = ERROR;
    VC_REQUEST_INFO_NODE    *request_node = NULL;

    if (NULL == response_info)
    {
        EPGE_DBG(("ENGAPIVoiceCommandGetResponseInfo: NULL input passed"));
        EPGE_EXIT_DBG(("ENGAPIVoiceCommandGetResponseInfo"));
        return status;
    }

    if (OK == GetVCRequestNode(request_handle, &request_node))
    {
        status = OK;
        *response_info = request_node->response;
    }
    return status;
}

STATUS VOICECOMMAND_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS                      status = ERROR;
    VCPWSC_API_RESPONSE_CB_INFO *response_data = NULL;
    VC_REQUEST_INFO_NODE        *request_node = NULL;
    VOICE_COMMAND_RESPONSE      response_info = {{0}};

    EPGE_DBG(("VOICECOMMAND_EventHandler: event[%d] payload[%p]", event, payload));

    if (NULL != payload)
    {
        switch (event)
        {
            case AP_EV_MISC_VOICE_COMMAND_EVENT:
            {
                response_data = (VCPWSC_API_RESPONSE_CB_INFO *)payload;

                if ((OK == GetVCRequestNode(response_data->request_handle,
                        &request_node)) && (NULL != request_node))
                {
                    response_info.status.request_handle = response_data->request_handle;
                    response_info.status.response_status = response_data->response_status;
                    response_info.status.error_id = (VOICE_COMMAND_ERROR_ID)response_data->error_id;

                    if (EOK != memcpy_s((void*)response_info.status.response_language,
                                        (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                                        (const void*)response_data->response_language,
                                        (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
                    {
                        // Failed to copy language code
                        EPGE_DBG(("VOICECOMMAND_EventHandler: memcpy_s() failed for copying language code"));
                    }

                    /* Parse the response JSON received */
                    if ((VCPWSC_API_STATUS_OK == response_info.status.response_status)
                        || (VCPWSC_API_STATUS_SERVER_ERROR == response_info.status.response_status))
                    {
                        status = ParseVoiceCommandJsonResponse(
                                                response_data->response,
                                                &response_info);
                        EPGE_DBG(("VOICECOMMAND_EventHandler: "
                                "ParseVoiceCommandJsonResponse: status[%d]", status));
                        if (OK != status)
                        {
                            FreeVoiceCommandResponse(&response_info);
                        }
                    }

                    /* Keep the response info in node */
                    request_node->response = response_info;
#ifdef _DEBUG
                    PrintVoiceCommandResponse(&response_info);
#endif
                    if (NULL != request_node->response_cb)
                    {
                        request_node->response_cb(&response_info.status);
                    }
                }
                else
                {
                    EPGE_DBG(("VOICECOMMAND_EventHandler: Not interested on response"));
                }
                /* Free the response memory allocated */
                APIFree(response_data->response);
                response_data->response = NULL;
            }
                break;

            default:
            {
                EPGE_ERROR_DBG(("VOICECOMMAND_EventHandler: Unknown event(%d) "
                            "received", event));
            }
                break;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("VOICECOMMAND_EventHandler: NULL payload"));
    }
    return OK;
}

/************************** Status Functions *********************************/
static void VCPWSCResponseCallback(_in_ VCPWSC_API_RESPONSE_CB_INFO *response)
{
    VCPWSC_API_RESPONSE_CB_INFO response_data ={0};

    EPGE_DBG(("VCPWSCResponseCallback: received, response[%p]", response));
    if (NULL != response)
    {
        EPGE_DBG(("VCPWSCResponseCallback: request_handle[%x] response_status[%d]"
                " response_len[%d] response[%s] error_id[%d] language[%c%c%c]",
                response->request_handle, response->response_status,
                response->response_len, response->response, response->error_id,
                response->response_language[0], response->response_language[1],
                response->response_language[2]));

        response_data = *response;

        /* Copy the response JSON */
        if (response_data.response_len > 0)
        {
            response_data.response_len += 1; /* For Null */
            response_data.response = (UBYTE *)APIMalloc(response_data.response_len);
            if (NULL != response_data.response)
            {
                memset_s(response_data.response,
                         response_data.response_len,
                         0,
                         response_data.response_len);
                APIStrnCpy(response_data.response,
                           response->response,
                           response_data.response_len);
            }
        }

        if (OK != APISendSelfEvent(AP_EV_MISC_VOICE_COMMAND_EVENT,
                         &response_data, sizeof(response_data)))
        {
            EPGE_ERROR_DBG(("VCPWSCResponseCallback: Failed to post "
                "AP_EV_MISC_VOICE_COMMAND_EVENT event"));

            if (NULL != response_data.response)
            {
                APIFree(response_data.response);
                response_data.response = NULL;
            }
        }
     }
}

static STATUS DecodeStringParam(_in_ SYSTEMUTIL_JSON_Item   json_object,
                                _in_ const char             *name,
                                _out_ UBYTE                 **string_param)
{
    STATUS  status = ERROR;
    UBYTE   *json_string = NULL;
    USHORT  str_len = 0;

    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, name);
    if (json_object != NULL)
    {
        json_string = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_object);
        EPGE_DBG(("DecodeStringParam: json_string[%s]", json_string));
        if (NULL != json_string)
        {
            APIStrLen(json_string, &str_len);
            *string_param = APIMalloc(str_len * sizeof(UBYTE));
            if (NULL != *string_param)
            {
                status = OK;
                APIStrnCpy(*string_param, json_string, str_len);
                EPGE_DBG(("DecodeStringParam: name[%s] *string_param[%s] len[%d]",
                        name, *string_param, str_len));
            }
        }
    }
    else
    {
        EPGE_DBG(("DecodeStringParam: tag[%s] not present", name));
    }
    EPGE_DBG(("DecodeStringParam: status[%d]", status));
    return status;
}

static STATUS DecodeIntegerParam(_in_ SYSTEMUTIL_JSON_Item  json_object,
                                 _in_ const char            *name,
                                 _out_ ULONG                *integer_param)
{
    STATUS status = ERROR;

    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, name);
    if (json_object != NULL)
    {
        status = OK;
        *integer_param = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_object);
    }
    EPGE_DBG(("DecodeIntegerParam: status[%d] value[%d]", status, *integer_param));
    return status;
}

static STATUS DecodeCommandParamList(_in_ SYSTEMUTIL_JSON_Item      json_object,
                                     _out_ VOICE_COMMAND_RESPONSE   *response)
{
    STATUS                  status = OK; /* It is an optional paramerter */
    SYSTEMUTIL_JSON_Item    list_item = NULL;
    UBYTE                   loop_idx = 0;

    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, JSON_TAG_LIST);
    if (NULL != json_object)
    {
        response->num_list_params = SYSTEMUTIL_JSON_Array_GetSize(json_object);
        EPGE_DBG(("DecodeCommandParamList: num_list_params[%d]",
                    response->num_list_params));
        if (response->num_list_params > 0)
        {
            response->list_param = APIMalloc(response->num_list_params *
                                        sizeof(VOICE_COMMAND_LIST_PARAM));
            if (NULL != response->list_param)
            {
                memset_s(response->list_param,
                         response->num_list_params * sizeof(VOICE_COMMAND_LIST_PARAM),
                         0,
                         response->num_list_params * sizeof(VOICE_COMMAND_LIST_PARAM));

                for (; loop_idx < response->num_list_params; loop_idx ++)
                {
                    list_item = SYSTEMUTIL_JSON_Array_GetItem(json_object, loop_idx);
                    status |= DecodeStringParam(list_item,
                                                JSON_TAG_NAME,
                                                &response->list_param[loop_idx].name);
                    status |= DecodeStringParam(list_item,
                                                JSON_TAG_TYPE,
                                                &response->list_param[loop_idx].type);
                    status |= DecodeStringParam(list_item,
                                                JSON_TAG_VALUE,
                                                &response->list_param[loop_idx].value);
                    if (OK != status)
                    {
                        EPGE_ERROR_DBG(("DecodeCommandParamList: status[%d]"
                            " parsing list param failed", status));
                        break;
                    }
                }
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("DecodeCommandParamList: Failed to allocate"));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("DecodeCommandParamList: Empty list param received"));
        }
    }
    else
    {
        EPGE_DBG(("DecodeCommandParamList: tag[%s] not present", JSON_TAG_LIST));
    }

    EPGE_DBG(("DecodeCommandParamList: status[%d]", status));
    return status;
}

static STATUS DecodeVoiceCommandResponse(
                            _in_ VOICE_COMMAND_RESPONSE_PARAM_TYPE  param_type,
                            _in_ SYSTEMUTIL_JSON_Item               json_object,
                            _out_ VOICE_COMMAND_RESPONSE            *response)
{
    STATUS  status = ERROR;
    UBYTE   *error_tag = NULL;

    switch (param_type)
    {
        case VOICE_COMMAND_RESPONSE_PARAM_ACTION:
        {
            status = DecodeStringParam(json_object,
                            JSON_TAG_ACTION, &response->action);
        }
            break;

        case VOICE_COMMAND_RESPONSE_PARAM_KEY_CODE:
        {
            status = DecodeIntegerParam(json_object,
                            JSON_TAG_KEYCODE, &response->key_code);
        }
            break;

        case VOICE_COMMAND_RESPONSE_PARAM_PARAMETERS:
        {
            (void)DecodeStringParam(json_object,
                            JSON_TAG_PARAMETERS, &response->parameters);

            /* Optional parameter, this will present for few actions */
            status = OK;
        }
            break;

        case VOICE_COMMAND_RESPONSE_PARAM_LIST:
        {
            status = DecodeCommandParamList(json_object, response);
        }
            break;

        case VOICE_COMMAND_RESPONSE_PARAM_ERROR_ID:
        {
            status = DecodeStringParam(json_object,
                        JSON_TAG_ERROR_ID, &error_tag);
            if ((OK == status) && (NULL != error_tag))
            {
                MapErrorIdStringToErrorId(error_tag, &response->status.error_id);
                APIFree(error_tag);
            }
        }
            break;

        case VOICE_COMMAND_RESPONSE_PARAM_ERROR_DESCRIPTION:
        {
            status = DecodeStringParam(json_object,
                            JSON_TAG_ERROR_DESC, &error_tag);
            if ((OK == status) && (NULL != error_tag))
            {
                /* Error description is currently not used */
                EPGE_DBG(("DecodeVoiceCommandResponse: Error description[%s]", error_tag));
                APIFree(error_tag);
            }
        }
            break;

        default:
        {
            EPGE_ERROR_DBG(("DecodeVoiceCommandResponse: Unknown param_type[%d]",
                            param_type));
        }
            break;
    }
    EPGE_DBG(("DecodeVoiceCommandResponse: status[%d] param_type[%d]",
                status, param_type));
    return status;
}

static STATUS ParseVoiceCommandJsonResponse(
                            _in_ UBYTE                      *response_json,
                            _in_out_ VOICE_COMMAND_RESPONSE *response_info)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    UBYTE param_type = VOICE_COMMAND_RESPONSE_PARAM_START;
    UBYTE param_end = VOICE_COMMAND_RESPONSE_PARAM_ERROR_END;

    if (NULL == f_voice_command_sysutil_context)
    {
        /* Create once and don't destory */
        SYSTEMUTIL_CTX_ContextCreate(&f_voice_command_sysutil_context,
             (SYSTEMUTIL_CTX_AllocMemFunc)MEM_ALLOC_FN,
             (SYSTEMUTIL_CTX_FreeMemFunc) MEM_FREE_FN,
             NULL,
             NULL);
    }

    EPGE_DBG(("ParseVoiceCommandJsonResponse: response_json[%s] ctxt[%x]",
                response_json, f_voice_command_sysutil_context));

    if (NULL != f_voice_command_sysutil_context)
    {
        json_object = SYSTEMUTIL_JSON_Parse((const char*)response_json,
                                    f_voice_command_sysutil_context);
        EPGE_DBG(("ParseVoiceCommandJsonResponse: SYSTEMUTIL_JSON_Parse: json_object[%p]", json_object));

        if (NULL != json_object)
        {
            if (VCPWSC_API_STATUS_OK == response_info->status.response_status)
            {
                param_type = VOICE_COMMAND_RESPONSE_PARAM_ACTION;
                param_end = VOICE_COMMAND_RESPONSE_PARAM_END;
            }
            else if (VCPWSC_API_STATUS_SERVER_ERROR == response_info->status.response_status)
            {
                /* Parse error id and error description field from erro JSON response */
                param_type = VOICE_COMMAND_RESPONSE_PARAM_ERROR_ID;
                param_end = VOICE_COMMAND_RESPONSE_PARAM_ERROR_END;
            }
            else
            {
                EPGE_DBG(("ParseVoiceCommandJsonResponse: Not supported response_status[%d]",
                        response_info->status.response_status));

                param_type = VOICE_COMMAND_RESPONSE_PARAM_ACTION;
                param_end = VOICE_COMMAND_RESPONSE_PARAM_ACTION;
            }

            for (;param_type < param_end; param_type ++)
            {
                status = DecodeVoiceCommandResponse(param_type,
                                                    json_object,
                                                    response_info);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("ParseVoiceCommandJsonResponse: status[%d]", status));
                    break;
                }
            }
        }
    }

    if (NULL != json_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_object);
        json_object = NULL;
    }
    EPGE_DBG(("ParseVoiceCommandJsonResponse: status[%d]", status));
    return status;
}

static void FreeVoiceCommandResponse(_in_ VOICE_COMMAND_RESPONSE *response)
{
    UBYTE param_idx = 0;

    if (NULL != response->action)
    {
        APIFree(response->action);
        response->action = NULL;
    }

    if (NULL != response->parameters)
    {
        APIFree(response->parameters);
        response->parameters = NULL;
    }

    if (NULL != response->list_param)
    {
        for (param_idx = 0; param_idx < response->num_list_params; param_idx ++)
        {
            if (NULL != response->list_param[param_idx].name)
            {
                APIFree(response->list_param[param_idx].name);
                response->list_param[param_idx].name = NULL;
            }

            if (NULL != response->list_param[param_idx].type)
            {
                APIFree(response->list_param[param_idx].type);
                response->list_param[param_idx].type = NULL;
            }

            if (NULL != response->list_param[param_idx].value)
            {
                APIFree(response->list_param[param_idx].value);
                response->list_param[param_idx].value = NULL;
            }
        }
        APIFree(response->list_param);
        response->list_param = NULL;
    }
    response->num_list_params = 0;
}

#ifdef _DEBUG
static void PrintVoiceCommandResponse(_in_ VOICE_COMMAND_RESPONSE *response)
{
    UBYTE param_idx = 0;

    EPGE_DBG(("PrintVoiceCommandResponse: "));
    if (NULL != response->action)
    {
        EPGE_DBG(("Action: %s", response->action));
    }
    EPGE_DBG(("key_code: 0x%X", response->key_code));

    if (NULL != response->parameters)
    {
        EPGE_DBG(("Parameters: %s", response->parameters));
    }

    if (NULL != response->list_param)
    {
        EPGE_DBG(("num_list_params: %d", response->num_list_params));
        for (param_idx = 0; param_idx < response->num_list_params; param_idx ++)
        {
            if (NULL != response->list_param[param_idx].name)
            {
                EPGE_DBG(("Name: %s Type: %s Value: %s",
                        response->list_param[param_idx].name,
                        response->list_param[param_idx].type,
                        response->list_param[param_idx].value));
            }
        }
    }
}
#endif

static void MapErrorIdStringToErrorId(_in_ UBYTE                    *error_tag,
                                      _out_ VOICE_COMMAND_ERROR_ID  *error_id)
{
    size_t  str_len = strnlen_s((const char *)error_tag, ERROR_ID_MAX_LENGTH);
    int     difference = 0;

    if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_INPUT_PARAMETER,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_COMMAND_ERROR_ID_INPUT_PARAMETER_ERROR;
    }
    else if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_SCHEMA_FILE_INTERNAL,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_COMMAND_ERROR_ID_SCHEMA_FILE_INTERNAL_ERROR;
    }
    else if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_COMMAND_MISSING,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_COMMAND_ERROR_ID_COMMAND_MISSING_ERROR;
    }
    else if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_SERVER_INTERNAL,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_COMMAND_ERROR_ID_SERVER_INTERNAL_ERROR;
    }
    else
    {
        EPGE_DBG(("DecodeVoiceCommandResponse: Error id not defined[%s]", error_tag));
    }
    EPGE_DBG(("DecodeVoiceCommandResponse: Error id[%d]", *error_id));
}

static STATUS GetFreeVCRequestNode(_out_ VC_REQUEST_INFO_NODE   **request_node)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < VC_MAX_REQUEST; loop_idx ++)
    {
        if (VCPWSC_API_HANDLE_INVALID == f_vc_request_node[loop_idx].vc_request_handle)
        {
            status = OK;
            memset_s(&f_vc_request_node[loop_idx],
                     sizeof(f_vc_request_node[loop_idx]),
                     0,
                     sizeof(f_vc_request_node[loop_idx]));
            *request_node = &(f_vc_request_node[loop_idx]);
            break;
        }
    }
    EPGE_DBG(("GetFreeVCRequestNode: status[%d]", status));
    return status;
}

static STATUS FreeVCRequestNode(_in_ VCPWSC_API_HANDLE request_handle)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < VC_MAX_REQUEST; loop_idx ++)
    {
        if (request_handle == f_vc_request_node[loop_idx].vc_request_handle)
        {
            status = OK;
            memset_s(&f_vc_request_node[loop_idx],
                     sizeof(f_vc_request_node[loop_idx]),
                     0,
                     sizeof(f_vc_request_node[loop_idx]));
            break;
        }
    }
    EPGE_DBG(("FreeVCRequestNode: status[%d] request_handle[%d]", status, request_handle));
    return status;
}


static STATUS GetVCRequestNode(_in_ VCPWSC_API_HANDLE       request_handle,
                               _out_ VC_REQUEST_INFO_NODE   **request_node)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < VC_MAX_REQUEST; loop_idx ++)
    {
        if (request_handle == f_vc_request_node[loop_idx].vc_request_handle)
        {
            status = OK;
            *request_node = &(f_vc_request_node[loop_idx]);
            break;
        }
    }
    EPGE_DBG(("GetVCRequestNode: status[%d]", status));
    return status;
}

