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
 *  File Name           :  voiceassistant.h
 *  Author              :  Vishweshwara 
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _VOICEASSISTANT_H_
#define _VOICEASSISTANT_H_

/***************** Macros *****************************************************/
#define VOICE_ASSISTANT_REQUEST_PARAM_MAX         (5)
#define VOICE_ASSISTANT_LANGUAGE_CODE_LEN         (3)

/***************** local structure and enumaration declaration ****************/
typedef enum _VOICE_ASSISTANT_ERROR_ID
{
    /*{{{ The below are equalent to VCPWSC_API_ERROR_ID enum in vcpwsc_api.h */
    VOICE_ASSISTANT_ERROR_ID_UNDEF                        = -1,
    VOICE_ASSISTANT_ERROR_ID_GENERAL                      = 0U,
    VOICE_ASSISTANT_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST    = 1U,
    VOICE_ASSISTANT_ERROR_ID_HTTP_COULDNT_CONNECT         = 2U,
    VOICE_ASSISTANT_ERROR_ID_HTTP_SSL_COULDNT_CONNECT     = 3U,
    VOICE_ASSISTANT_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE   = 4U,
    /*}}}*/

    VOICE_ASSISTANT_ERROR_ID_INPUT_PARAMETER_ERROR        = 100U,
    VOICE_ASSISTANT_ERROR_ID_SCHEMA_FILE_INTERNAL_ERROR   = 101U,
    VOICE_ASSISTANT_ERROR_ID_COMMAND_MISSING_ERROR        = 102U,
    VOICE_ASSISTANT_ERROR_ID_SERVER_INTERNAL_ERROR        = 103U
} VOICE_ASSISTANT_ERROR_ID;

typedef struct _VOICE_ASSISTANT_REQUEST_INFO
{
    UBYTE   *text;          /* Null terminated string */
    UBYTE   language[VOICE_ASSISTANT_LANGUAGE_CODE_LEN];
    UBYTE   catalog_id;
} VOICE_ASSISTANT_REQUEST_INFO;

typedef struct _VOICE_ASSISTANT_LIST_PARAM
{
    UBYTE *name;
    UBYTE *type;
    UBYTE *value;
} VOICE_ASSISTANT_LIST_PARAM;

typedef struct _VOICE_ASSISTANT_RESPONSE_STATUS
{
    VCPWSC_API_HANDLE       request_handle;
    VCPWSC_API_STATUS       response_status;
    VOICE_ASSISTANT_ERROR_ID  error_id;
    UBYTE                   response_language[VCPWSC_LANGUAGE_CODE_LEN];
} VOICE_ASSISTANT_RESPONSE_STATUS;

typedef struct _VOICE_ASSISTANT_RESPONSE
{
    VOICE_ASSISTANT_RESPONSE_STATUS   status;
    ULONG                           key_code;
    UBYTE                           *action;
    UBYTE                           *parameters;
    UBYTE                           num_list_params;
    VOICE_ASSISTANT_LIST_PARAM        *list_param;
} VOICE_ASSISTANT_RESPONSE;

typedef void (*VOICE_ASSISTANT_RESPONSE_CB)(
                    _in_ VOICE_ASSISTANT_RESPONSE_STATUS *response);

typedef void (*VoiceAssistantHandler)() ;

void ENGAPIVoiceRegisterVoiceAssistantHandler(_in_ VoiceAssistantHandler handler);

/*****************************************************************************
*
* Function Name :   ENGAPIVRGetVoiceAssistantCommandResponseInfo
* Description   :   Function to get the response information.
*
* Parameters    :   _out_ VOICE_ASSISTANT_RESPONSE    *response_info
*
* Returns       :   STATUS - OK if information is available.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRGetVoiceAssistantCommandResponseInfo(
                            _out_ VOICE_ASSISTANT_RESPONSE    *response_info);

/*****************************************************************************
*
* Function Name :   VOICEASSISTANT_EventHandler
* Description   :   Function to handle self events posted by this module.
*
* Parameters    :   _in_ ULONG event - voice command event type.
*                   _in_ payload  - payload
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS VOICEASSISTANT_EventHandler(_in_ ULONG event, _in_ void *payload);

#endif /* _VOICEASSISTANT_H_ */

