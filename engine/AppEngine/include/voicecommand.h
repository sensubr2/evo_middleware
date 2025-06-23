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
 *  File Name           :  voicecommand.h
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _VOICECOMMAND_H_
#define _VOICECOMMAND_H_

/***************** Macros *****************************************************/
#define VOICE_COMMAND_REQUEST_PARAM_MAX         (5)
#define VOICE_COMMAND_LANGUAGE_CODE_LEN         (3)

/***************** local structure and enumaration declaration ****************/
typedef enum _VOICE_COMMAND_ERROR_ID
{
    /*{{{ The below are equalent to VCPWSC_API_ERROR_ID enum in vcpwsc_api.h */
    VOICE_COMMAND_ERROR_ID_UNDEF                        = -1,
    VOICE_COMMAND_ERROR_ID_GENERAL                      = 0U,
    VOICE_COMMAND_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST    = 1U,
    VOICE_COMMAND_ERROR_ID_HTTP_COULDNT_CONNECT         = 2U,
    VOICE_COMMAND_ERROR_ID_HTTP_SSL_COULDNT_CONNECT     = 3U,
    VOICE_COMMAND_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE   = 4U,
    /*}}}*/

    VOICE_COMMAND_ERROR_ID_INPUT_PARAMETER_ERROR        = 100U,
    VOICE_COMMAND_ERROR_ID_SCHEMA_FILE_INTERNAL_ERROR   = 101U,
    VOICE_COMMAND_ERROR_ID_COMMAND_MISSING_ERROR        = 102U,
    VOICE_COMMAND_ERROR_ID_SERVER_INTERNAL_ERROR        = 103U
} VOICE_COMMAND_ERROR_ID;

typedef struct _VOICE_COMMAND_REQUEST_INFO
{
    UBYTE   *text;          /* Null terminated string */
    UBYTE   language[VOICE_COMMAND_LANGUAGE_CODE_LEN];
    UBYTE   catalog_id;
} VOICE_COMMAND_REQUEST_INFO;

typedef struct _VOICE_COMMAND_LIST_PARAM
{
    UBYTE *name;
    UBYTE *type;
    UBYTE *value;
} VOICE_COMMAND_LIST_PARAM;

typedef struct _VOICE_COMMAND_RESPONSE_STATUS
{
    VCPWSC_API_HANDLE       request_handle;
    VCPWSC_API_STATUS       response_status;
    VOICE_COMMAND_ERROR_ID  error_id;
    UBYTE                   response_language[VCPWSC_LANGUAGE_CODE_LEN];
} VOICE_COMMAND_RESPONSE_STATUS;

typedef struct _VOICE_COMMAND_RESPONSE
{
    VOICE_COMMAND_RESPONSE_STATUS   status;
    ULONG                           key_code;
    UBYTE                           *action;
    UBYTE                           *parameters;
    UBYTE                           num_list_params;
    VOICE_COMMAND_LIST_PARAM        *list_param;
} VOICE_COMMAND_RESPONSE;

typedef void (*VOICE_COMMAND_RESPONSE_CB)(
                    _in_ VOICE_COMMAND_RESPONSE_STATUS *response);

/*****************************************************************************
*
* Function Name :   ENGAPIVoiceCommandSendRequest
* Description   :   Function to sned the voice command request. i.e send the
*                   voice text response from NUANCE to VCPWS server.
*
* Parameters    :   _in_ VOICE_COMMAND_REQUEST_INFO *request
*                   _in_ VOICE_COMMAND_RESPONSE_CB  response_cb,
*                   _out_ VCPWSC_API_HANDLE         *request_handle
*
* Returns       :   STATUS - OK if command text sent successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVoiceCommandSendRequest(
                            _in_ VOICE_COMMAND_REQUEST_INFO *request,
                            _in_ VOICE_COMMAND_RESPONSE_CB  response_cb,
                            _out_ VCPWSC_API_HANDLE         *request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIVoiceCommandGetResponseInfo
* Description   :   Function to get the response information.
*
* Parameters    :   _in_ VCPWSC_API_HANDLE          request_handle
*                   _out_ VOICE_COMMAND_RESPONSE    *response_info
*
* Returns       :   STATUS - OK if information is available.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVoiceCommandGetResponseInfo(
                            _in_ VCPWSC_API_HANDLE          request_handle,
                            _out_ VOICE_COMMAND_RESPONSE    *response_info);

/*****************************************************************************
*
* Function Name :   ENGAPIVoiceCommandCancelRequest
* Description   :   Function to cancelthe request sent.
*
* Parameters    :   VCPWSC_API_HANDLE request_handle - VCPWS client Request handle
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVoiceCommandCancelRequest(_in_ VCPWSC_API_HANDLE request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIVoiceCommandDestroyRequest
* Description   :   Function to destroy the memory/resources allocated for voice
*                   command request.
*
* Parameters    :   VCPWSC_API_HANDLE request_handle - VCPWS client Request handle
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVoiceCommandDestroyRequest(_in_ VCPWSC_API_HANDLE request_handle);

/*****************************************************************************
*
* Function Name :   VOICECOMMAND_EventHandler
* Description   :   Function to handle self events posted by this module.
*
* Parameters    :   _in_ ULONG event - voice command event type.
*                   _in_ payload  - payload
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS VOICECOMMAND_EventHandler(_in_ ULONG event, _in_ void *payload);
#endif /* _VOICECOMMAND_H_ */

