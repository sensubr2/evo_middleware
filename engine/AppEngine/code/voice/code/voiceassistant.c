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
 *  Task/Module Name    :  Engine interface for voice assistant Module
 *  File Name           :  voiceassistant.c
 *  Author              :  Vishweshwara
 *  Originated          :
 *
 *************************************************************************************/
/* General Includes */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

#include "hditype.h"
#include "hdievent.h"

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

/* VCPWS Client interface */
#include "vcpwsc_api.h"

/* Internal includes */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "appenglog.h"
#include "voiceassistant.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICEASSISTANT_DBG(params)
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
typedef enum _VOICE_ASSISTANT_RESPONSE_PARAM_TYPE
{
    VOICE_ASSISTANT_RESPONSE_PARAM_START,
    VOICE_ASSISTANT_RESPONSE_PARAM_ACTION,
    VOICE_ASSISTANT_RESPONSE_PARAM_KEY_CODE,
    VOICE_ASSISTANT_RESPONSE_PARAM_PARAMETERS,
    VOICE_ASSISTANT_RESPONSE_PARAM_LIST,
    VOICE_ASSISTANT_RESPONSE_PARAM_END,

    /* Json error response param */
    VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_START,
    VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_ID,
    VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_DESCRIPTION,
    VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_END
} VOICE_ASSISTANT_RESPONSE_PARAM_TYPE;

//extern void XCL_SendVoiceResponse(STATUS status,void  *userdata);
//extern void  *gXmppConnCtx ;

/***************** local file static members **********************************/
static SYSTEMUTIL_CTX_Context f_voice_assistant_sysutil_context = NULL;

/***************** local static function declaration **************************/
static void KH_PostEventToApplication(ULONG event);

static STATUS DecodeStringParam(_in_ SYSTEMUTIL_JSON_Item   json_object,
                                _in_ const char             *name,
                                _out_ UBYTE                 **string_param);
static STATUS DecodeIntegerParam(_in_ SYSTEMUTIL_JSON_Item  json_object,
                                 _in_ const char            *name,
                                 _out_ ULONG                *integer_param);
static STATUS DecodeAssistantParamList(_in_ SYSTEMUTIL_JSON_Item      json_object,
                                     _out_ VOICE_ASSISTANT_RESPONSE   *response);
static STATUS DecodeVoiceAssistantResponse(
                            _in_ VOICE_ASSISTANT_RESPONSE_PARAM_TYPE  param_type,
                            _in_ SYSTEMUTIL_JSON_Item               json_object,
                            _out_ VOICE_ASSISTANT_RESPONSE            *response);
static STATUS ParseVoiceAssistantJsonResponse(
                            _in_ UBYTE                      *response_json,
                            _in_out_ VOICE_ASSISTANT_RESPONSE *response_info);
static void MapErrorIdStringToErrorId(_in_ UBYTE                    *error_tag,
                                      _out_ VOICE_ASSISTANT_ERROR_ID  *error_id);
static void FreeVoiceAssistantResponse(_in_ VOICE_ASSISTANT_RESPONSE *response);
#ifdef _DEBUG
static void PrintVoiceAssistantResponse(_in_ VOICE_ASSISTANT_RESPONSE *response);
#endif

static STATUS ProcessVoiceRequest(UBYTE *action);


static VoiceAssistantHandler 		voiceAssistantCallback;
static VOICE_ASSISTANT_RESPONSE		f_assistant_response_info = {{0}};

/*******************************************************************************
 *
 *  Function Name : KH_PostEventToApplication
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void KH_PostEventToApplication(ULONG event)
{
    HDI_PL_KEY_HCI payload;

    payload.button_state = HCI_KEY_DOWN;
    payload.input_source = HCI_IR_REMOTE;
    payload.button_pressed = event;
    OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
    
    OSTimeDly(5);
    
    payload.button_state = HCI_KEY_UP;
    OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));                                     
}


void ENGAPIVoiceRegisterVoiceAssistantHandler(_in_ VoiceAssistantHandler handler)
{
    EPGE_DBG(("ENGAPIVoiceRegisterVoiceAssistantHandler : listener registerd... handler[0x%x]",handler));
    voiceAssistantCallback = handler;
}

STATUS ENGAPIVRGetVoiceAssistantCommandResponseInfo(
							   _out_ VOICE_ASSISTANT_RESPONSE *response_info)
{
	STATUS					status = ERROR;

	EPGE_ENTRY_DBG(("ENGAPIVRGetVoiceAssistantCommandResponseInfo"));

	if (NULL == response_info)
	{
		EPGE_DBG(("ENGAPIVRGetVoiceAssistantCommandResponseInfo: NULL response_info passed"));
		EPGE_EXIT_DBG(("ENGAPIVRGetVoiceAssistantCommandResponseInfo"));
		return status;
	}

	*response_info = f_assistant_response_info;

	status = VCPWSC_API_STATUS_OK;

	EPGE_DBG(("ENGAPIVRGetVoiceAssistantCommandResponseInfo: status[%d]", status));
	EPGE_EXIT_DBG(("ENGAPIVRGetVoiceAssistantCommandResponseInfo"));
	return status;
}


static STATUS ProcessVoiceRequest(UBYTE *action)
{
    STATUS status = NOT_OK;
    OPERATING_MODES mode = NORMAL_MODE;
    
    if(action != NULL)
    {               
        if(strncmp(action, "volume up", sizeof("volume up") - 1) == 0)
        {
            APIGetSTBOperatingMode(&mode);
            
            if(mode == NORMAL_MODE)
            {
                KH_PostEventToApplication(HDI_EV_IR_KEY_VOLUME_UP); 
                status = OK;
            }
        }
        else if(strncmp(action, "volume down", sizeof("volume down") - 1) == 0)
        {
            APIGetSTBOperatingMode(&mode);
            
            if(mode == NORMAL_MODE)
            {
                KH_PostEventToApplication(HDI_EV_IR_KEY_VOLUME_DN); 
                status = OK;
            }           
        }
        else if(strncmp(action, "mute", sizeof("mute") - 1) == 0)
        {
            APIGetSTBOperatingMode(&mode);
            
            if(mode == NORMAL_MODE)
            {
                KH_PostEventToApplication(HDI_EV_IR_KEY_MUTE);  
                status = OK;
            }           
        }
        else if(strncmp(action, "standby", sizeof("standby") - 1) == 0)
        {           
            APIGetSTBOperatingMode(&mode);
            
            if(mode == NORMAL_MODE)
            {
                KH_PostEventToApplication(HDI_EV_IR_KEY_STANDBY);   
                status = OK;
            }
        }
        else if(strncmp(action, "shutdown", sizeof("shutdown") - 1) == 0)
        {       
            APIGetSTBOperatingMode(&mode);
            
            if(mode == NORMAL_MODE)
            {
                KH_PostEventToApplication(HDI_EV_IR_KEY_STANDBY);   
                status = OK;
            }
        }
        else if(strncmp(action, "start", sizeof("start") - 1) == 0)
        {       
            APIGetSTBOperatingMode(&mode);
            
            if(mode == STANDBY_MODE)
            {
                KH_PostEventToApplication(HDI_EV_IR_KEY_STANDBY);       
                status = OK;                
            }
        } 
    }

    return status;
}


STATUS VOICEASSISTANT_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS                      status = ERROR;
    VCPWSC_API_RESPONSE_CB_INFO *response_data = NULL;

    EPGE_DBG(("VOICEASSISTANT_EventHandler: event[%d] payload[%p]", event, payload));
    
    if (NULL != payload)
    {
        switch (event)
        {
            case AP_EV_MISC_VOICE_ASSISTANT_EVENT:
                response_data = (VCPWSC_API_RESPONSE_CB_INFO *)payload;
                
                memset(&f_assistant_response_info,0, sizeof(VOICE_ASSISTANT_RESPONSE));

                if (EOK != memcpy_s((void*)f_assistant_response_info.status.response_language,
                                    (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                                    (const void*)response_data->response_language,
                                    (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
                {
                    // Failed to copy language code
                    EPGE_DBG(("VOICEASSISTANT_EventHandler: memcpy_s() failed for copying language code"));
                }				
                
                status = ParseVoiceAssistantJsonResponse(
                                        response_data->response,
                                        &f_assistant_response_info);
                			 
#ifdef _DEBUG
                PrintVoiceAssistantResponse(&f_assistant_response_info);
#endif              
                EPGE_DBG(("VOICEASSISTANT_EventHandler: "
                        "ParseVoiceAssistantJsonResponse: status[%d]", status));
                if (OK != status)
                {
                    FreeVoiceAssistantResponse(&f_assistant_response_info);
                }
                else
                {                   
                    if (NULL != voiceAssistantCallback)
                    {
                        voiceAssistantCallback();
                        status = OK;
                    }
                    else
                    {
                        EPGE_DBG(("VOICEASSISTANT_EventHandler: Not registered Handle at MW"));
                        status = ProcessVoiceRequest(f_assistant_response_info.action);
                    }
                    
                    //XCL_SendVoiceResponse(status,gXmppConnCtx);    
                }               
                break;   
        }
    }
    else
    {
        EPGE_ERROR_DBG(("VOICEASSISTANT_EventHandler: NULL payload"));
    }
    return status;
}

/************************** Status Functions *********************************/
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

static STATUS DecodeAssistantParamList(_in_ SYSTEMUTIL_JSON_Item      json_object,
                                     _out_ VOICE_ASSISTANT_RESPONSE   *response)
{
    STATUS                  status = OK; /* It is an optional paramerter */
    SYSTEMUTIL_JSON_Item    list_item = NULL;
    UBYTE                   loop_idx = 0;

    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, JSON_TAG_LIST);
    if (NULL != json_object)
    {
        response->num_list_params = SYSTEMUTIL_JSON_Array_GetSize(json_object);
        EPGE_DBG(("DecodeAssistantParamList: num_list_params[%d]",
                    response->num_list_params));
        if (response->num_list_params > 0)
        {
            response->list_param = APIMalloc(response->num_list_params *
                                        sizeof(VOICE_ASSISTANT_LIST_PARAM));
            if (NULL != response->list_param)
            {
                memset_s(response->list_param,
                         response->num_list_params * sizeof(VOICE_ASSISTANT_LIST_PARAM),
                         0,
                         response->num_list_params * sizeof(VOICE_ASSISTANT_LIST_PARAM));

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
                        EPGE_ERROR_DBG(("DecodeAssistantParamList: status[%d]"
                            " parsing list param failed", status));
                        break;
                    }
                }
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("DecodeAssistantParamList: Failed to allocate"));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("DecodeAssistantParamList: Empty list param received"));
        }
    }
    else
    {
        EPGE_DBG(("DecodeAssistantParamList: tag[%s] not present", JSON_TAG_LIST));
    }

    EPGE_DBG(("DecodeAssistantParamList: status[%d]", status));
    return status;
}

static STATUS DecodeVoiceAssistantResponse(
                            _in_ VOICE_ASSISTANT_RESPONSE_PARAM_TYPE  param_type,
                            _in_ SYSTEMUTIL_JSON_Item               json_object,
                            _out_ VOICE_ASSISTANT_RESPONSE            *response)
{
    STATUS  status = ERROR;
    UBYTE   *error_tag = NULL;

    switch (param_type)
    {
        case VOICE_ASSISTANT_RESPONSE_PARAM_ACTION:
        {
            status = DecodeStringParam(json_object,
                            JSON_TAG_ACTION, &response->action);
        }
            break;

        case VOICE_ASSISTANT_RESPONSE_PARAM_KEY_CODE:
        {
            status = DecodeIntegerParam(json_object,
                            JSON_TAG_KEYCODE, &response->key_code);
        }
            break;

        case VOICE_ASSISTANT_RESPONSE_PARAM_PARAMETERS:
        {
            (void)DecodeStringParam(json_object,
                            JSON_TAG_PARAMETERS, &response->parameters);

            /* Optional parameter, this will present for few actions */
            status = OK;
        }
            break;

        case VOICE_ASSISTANT_RESPONSE_PARAM_LIST:
        {
            status = DecodeAssistantParamList(json_object, response);
        }
            break;

        case VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_ID:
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

        case VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_DESCRIPTION:
        {
            status = DecodeStringParam(json_object,
                            JSON_TAG_ERROR_DESC, &error_tag);
            if ((OK == status) && (NULL != error_tag))
            {
                /* Error description is currently not used */
                EPGE_DBG(("DecodeVoiceAssistantResponse: Error description[%s]", error_tag));
                APIFree(error_tag);
            }
        }
            break;

        default:
        {
            EPGE_ERROR_DBG(("DecodeVoiceAssistantResponse: Unknown param_type[%d]",
                            param_type));
        }
            break;
    }
    EPGE_DBG(("DecodeVoiceAssistantResponse: status[%d] param_type[%d]",
                status, param_type));
    return status;
}

static STATUS ParseVoiceAssistantJsonResponse(
                            _in_ UBYTE                      *response_json,
                            _in_out_ VOICE_ASSISTANT_RESPONSE *response_info)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    UBYTE param_type = VOICE_ASSISTANT_RESPONSE_PARAM_START;
    UBYTE param_end = VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_END;

    if (NULL == f_voice_assistant_sysutil_context)
    {
        /* Create once and don't destory */
        SYSTEMUTIL_CTX_ContextCreate(&f_voice_assistant_sysutil_context,
             (SYSTEMUTIL_CTX_AllocMemFunc)MEM_ALLOC_FN,
             (SYSTEMUTIL_CTX_FreeMemFunc) MEM_FREE_FN,
             NULL,
             NULL);
    }

    EPGE_DBG(("ParseVoiceAssistantJsonResponse: response_json[%s] ctxt[%x]",
                response_json, f_voice_assistant_sysutil_context));

    if (NULL != f_voice_assistant_sysutil_context)
    {
        json_object = SYSTEMUTIL_JSON_Parse((const char*)response_json,
                                    f_voice_assistant_sysutil_context);
        EPGE_DBG(("ParseVoiceAssistantJsonResponse: SYSTEMUTIL_JSON_Parse: json_object[%p]", json_object));

        if (NULL != json_object)
        {
            if (VCPWSC_API_STATUS_OK == response_info->status.response_status)
            {
                param_type = VOICE_ASSISTANT_RESPONSE_PARAM_ACTION;
                param_end = VOICE_ASSISTANT_RESPONSE_PARAM_END;
            }
            else if (VCPWSC_API_STATUS_SERVER_ERROR == response_info->status.response_status)
            {
                /* Parse error id and error description field from erro JSON response */
                param_type = VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_ID;
                param_end = VOICE_ASSISTANT_RESPONSE_PARAM_ERROR_END;
            }
            else
            {
                EPGE_DBG(("ParseVoiceAssistantJsonResponse: Not supported response_status[%d]",
                        response_info->status.response_status));

                param_type = VOICE_ASSISTANT_RESPONSE_PARAM_ACTION;
                param_end = VOICE_ASSISTANT_RESPONSE_PARAM_ACTION;
            }

            for (;param_type < param_end; param_type ++)
            {
                status = DecodeVoiceAssistantResponse(param_type,
                                                    json_object,
                                                    response_info);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("ParseVoiceAssistantJsonResponse: status[%d]", status));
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
    EPGE_DBG(("ParseVoiceAssistantJsonResponse: status[%d]", status));
    return status;
}

static void FreeVoiceAssistantResponse(_in_ VOICE_ASSISTANT_RESPONSE *response)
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
static void PrintVoiceAssistantResponse(_in_ VOICE_ASSISTANT_RESPONSE *response)
{
    UBYTE param_idx = 0;

    EPGE_DBG(("PrintVoiceAssistantResponse: "));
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
                                      _out_ VOICE_ASSISTANT_ERROR_ID  *error_id)
{
    size_t  str_len = strnlen_s((const char *)error_tag, ERROR_ID_MAX_LENGTH);
    int     difference = 0;

    if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_INPUT_PARAMETER,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_ASSISTANT_ERROR_ID_INPUT_PARAMETER_ERROR;
    }
    else if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_SCHEMA_FILE_INTERNAL,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_ASSISTANT_ERROR_ID_SCHEMA_FILE_INTERNAL_ERROR;
    }
    else if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_COMMAND_MISSING,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_ASSISTANT_ERROR_ID_COMMAND_MISSING_ERROR;
    }
    else if ((EOK == strncmp_s((const char *)error_tag, str_len, ERROR_SERVER_INTERNAL,
            str_len, &difference)) && (0 == difference))
    {
        *error_id = VOICE_ASSISTANT_ERROR_ID_SERVER_INTERNAL_ERROR;
    }
    else
    {
        EPGE_DBG(("DecodeVoiceAssistantResponse: Error id not defined[%s]", error_tag));
    }
    EPGE_DBG(("DecodeVoiceAssistantResponse: Error id[%d]", *error_id));
}
