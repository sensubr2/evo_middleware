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
 *  File Name           :  voicerecognition.h
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/

 #ifndef _VOICE_SEARCH_H_
 #define _VOICE_SEARCH_H_

/*voice recognition status and error code*/
/* session_id and request_id holds request id*/

#define  PARAM_MASK(hi,lo)  ((((unsigned long long int)hi) << 32) | lo)
#define MAX_SESSION_ID_LENGTH          (40)


typedef enum _VR_RESPONSE_STATUS
{
/*{{{ The below are equalent to VOICE_RESPONSE_STATUS enum in api_voice_recog.h */
    VR_RESPONSE_STATUS_INVALID,
    VR_RESPONSE_STATUS_OK,
    VR_RESPONSE_STATUS_NOT_OK,               /* Any other errors */
    VR_RESPONSE_STATUS_RETRY,                /* Server asking for retry */
    VR_RESPONSE_STATUS_QUERY_ERROR,
    VR_RESPONSE_STATUS_BAD_REQUEST,          /* Bad request */
    VR_RESPONSE_STATUS_UNAUTHORIZED,         /* Unauthorized access */
    VR_RESPONSE_STATUS_SERVER_ERROR,          /* Any server error. Further error codes may be given in VOICE_ERROR_RESP_ID */
    VR_RESPONSE_STATUS_SOURCE_ERROR,
    VR_RESPONSE_STATUS_HTTP_COMM_ERROR,
    VR_RESPONSE_STATUS_TIMED_OUT,
    VR_RESPONSE_STATUS_INVALID_PARAMETER,       /* Invalide parameters */
/*}}}*/

    /* Internal errors which will be populated after parsing response */
    VR_RESPONSE_STATUS_EMPTY_FINAL_RESPONSE = 100,
    VR_RESPONSE_STATUS_RESPONSE_ERROR
} VR_RESPONSE_STATUS;

/* The below enums are directly mapped to com.nds.core.voice.ResponseStatus */
typedef enum _VR_ERROR_ID
{
/*{{{ The below are equalent to VOICE_ERROR_RESP_ID enum in api_voice_recog.h */
    VR_ERROR_ID_INVALID,
    VR_ERROR_ID_GENERAL,                 /* General error ID */
    VR_ERROR_ID_AUDIO_FORMAT_MISMATCH,   /* Audio format mismatch error ID */
    VR_ERROR_ID_AUDIO_DATA_NOT_STARTED,  /* Audio data not start error ID */
    VR_ERROR_ID_AUDIO_DATA_LOSS,         /* Audio data loss error ID */

    VR_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST,
    VR_ERROR_ID_HTTP_COULDNT_CONNECT,
    VR_ERROR_ID_HTTP_SSL_COULDNT_CONNECT,
    VR_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE,

    /* Error thrown by Server on server errors */
    VR_ERROR_ID_QUERY_ERROR_INVALID_PARAMS          = 100,
    VR_ERROR_ID_QUERY_ERROR_UNKNOWN_PARAMS,
    VR_ERROR_ID_QUERY_ERROR_NO_COMMAND_ACTION_FOUND,
    VR_ERROR_ID_QUERY_ERROR_RESOURCE_INIT_FAILED,
    VR_ERROR_ID_QUERY_ERROR_RESULT_PROCESSING_FAILURE,
    VR_ERROR_ID_QUERY_ERROR_RECOGNITION_START_FAILURE,
    VR_ERROR_ID_QUERY_ERROR_IN_DB_SETTINGS,
    VR_ERROR_ID_QUERY_ERROR_AUTHENTICATION_FAILURE,
    VR_ERROR_ID_QUERY_ERROR_RESOURCE_DISCONNECTED,
    VR_ERROR_ID_QUERY_ERROR_UNKNOWN_ERROR,
    VR_ERROR_ID_QUERY_ERROR_AUTHORIZE_ERROR_MAX_LIMIT,
    VR_ERROR_ID_QUERY_ERROR_AUTHORIZE_ERROR_USER_BLACKLISTED,
    VR_ERROR_ID_QUERY_ERROR_AUTHORIZE_ERROR_GENERAL,
    VR_ERROR_ID_QUERY_ERROR_CLIENT_ERROR,
    VR_ERROR_ID_QUERY_ERROR_INVALID_CODEC,

    /* Error thrown by Server on retry requested by server */
    VR_ERROR_ID_QUERY_RETRY_REASON_UNKNOWN          = 200,
    VR_ERROR_ID_QUERY_RETRY_AUDIO_NOT_MATCHED_WITH_SERVER,
    VR_ERROR_ID_QUERY_RETRY_EMPTY_AUDIO_RECEIVED,
    VR_ERROR_ID_QUERY_RETRY_RECOGNITION_TIMEOUT,
    VR_ERROR_ID_QUERY_RETRY_GENERAL_FAILURE,
    VR_ERROR_ID_QUERY_RETRY_SPEECH_TOO_EARLY,
    VR_ERROR_ID_QUERY_RETRY_TOO_MUCH_SPEECH,
/*}}}*/

    /* Error thrown by Server on voice command errors */
    VR_ERROR_ID_VOICE_COMMAND_INPUT_PARAMETER_ERROR   = 301,
    VR_ERROR_ID_VOICE_COMMAND_INTERNAL_ERROR_IN_SCHEMA_FILE = 302,
    VR_ERROR_ID_VOICE_COMMAND_COMMAND_MISSING_IN_SERVER_ERROR = 303,
    VR_ERROR_ID_VOICE_COMMAND_INTERNAL_SERVER_ERROR = 304
} VR_ERROR_ID;

typedef enum _VR_RESPONSE_TYPE
{
    VR_RESPONSE_TYPE_INVALID,
    VR_RESPONSE_TYPE_VOICE_EVENT,
    VR_RESPONSE_TYPE_VOICE_RESPONSE,
    VR_RESPONSE_TYPE_VOICE_COMMAND
} VR_RESPONSE_TYPE;

typedef struct _VR_REQUEST_INFO
{
    UBYTE catalog_id;
    UBYTE action_type;  /* To hold voice command required flag */
    USHORT input_device;
    ULONG param_mask_lo;
    ULONG param_mask_hi;
    ISO639 dictation_lang;
    VOICE_DATA_APP_INFO app_info;
    UBYTE *client_id;
    UBYTE *app_name;
    UBYTE *app_version;
}VR_REQUEST_INFO;

/* Structure to hold transcription of sentnce  */
typedef struct _SENTENCE_TRANSCRIPTION
{
     UBYTE *transcription;
}SENTENCE_TRANSCRIPTION;

typedef struct _SENTENCE_CONFIDENCE
{
    ULONG confidence;
}SENTENCE_CONFIDENCE;

typedef struct _SENTENCE_TRANSCRIPTION_RESPONSE
{
    USHORT number_of_responses;
    SENTENCE_CONFIDENCE *confidences;
    SENTENCE_TRANSCRIPTION *transcriptions;
}SENTENCE_TRANSCRIPTION_RESPONSE;

typedef struct _TRANSCRIPTION_RESPONSE
{
    SENTENCE_TRANSCRIPTION_RESPONSE st_transcription;
   /* WORD_TRANSCRIPTION_RESPONSE wt_responses;*/
}TRANSCRIPTION_RESPONSE;

typedef struct _VR_RESPONSE_INFO
{
    ULONG request_id;
    ISO639 transcription_lang;
    USHORT final_response;
    USHORT status_code;
    SENTENCE_TRANSCRIPTION_RESPONSE st_responses;
    UBYTE session_id[MAX_SESSION_ID_LENGTH + 1];
}VR_RESPONSE_INFO;

typedef struct _VOICE_RESPONSE_PAYLOAD
{
    ULONG               session_id;
    VR_RESPONSE_TYPE    response_type;
    VR_RESPONSE_STATUS  response_status;
    VR_ERROR_ID         error_id;
    VOICE_RESPONSE      voice_response;
}VOICE_RESPONSE_PAYLOAD;

 /* voice recognition response */
typedef STATUS (*NotifyVoiceRecognitionHandler)(VOICE_RESPONSE_PAYLOAD *payload);

void ENGAPIVRRegisterResponseHandler(_in_ NotifyVoiceRecognitionHandler handler);

/*****************************************************************************
*
* Function Name :   ENGAPIVRStartVoiceRecognition
* Description   :   Function to start voice recognition operation. i.e capturing
*                   speech inout data and translating speech data into text.
*                   Response will be notified through NotifyVoiceRecognitionHandler
*
* Parameters    :   VOICE_DATA_REQUEST* request_data
*                   ULONG* request_id - Session handle.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRStartVoiceRecognition(_in_ VR_REQUEST_INFO *request_data,
                                                _out_ ULONG *request_id);

/*****************************************************************************
*
* Function Name :   ENGAPIStopVoiceRecognition
* Description   :   Function to stop voice recognition operation.
*                   This will just stop capturing speech data from input device.
*
* Parameters    :   ULONG* request_id - Session handle.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
 STATUS ENGAPIVRStopVoiceRecognition(_in_ ULONG request_id);

/*****************************************************************************
*
* Function Name :   ENGAPICancelVoiceRecognition
* Description   :   Function to cancel voice recognition operation.This will
*                   free all allocated resources and stop sending responses
*
* Parameters    :   ULONG* request_id - Search Session handle.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRCancelVoiceRecognition(_in_ ULONG request_id);

/*****************************************************************************
*
* Function Name :   ENGAPIVRGetSentenceCount
* Description   :   Function to to get number of sentences in response
*
* Parameters    :   request_id
*
* Returns       :   USHORT - number of sentences
*****************************************************************************/
USHORT ENGAPIVRGetSentenceCount(_in_ ULONG request_id);

/*****************************************************************************
*
* Function Name :   ENGAPIVRGetSentenceCount
* Description   :   Function to to get number of words in each sentences
*
* Parameters    :   request_id
*                   size sentence count
*                   *word_count
*
* Returns       :   void
*****************************************************************************/
void ENGAPIVRGetWordCount(_in_ ULONG request_id, _in_ USHORT size, _out_ USHORT *word_count);


/*****************************************************************************
*
* Function Name :   ENGAPIVRGetTranscriptionData
* Description   :   Function to get trascription data
*
* Parameters    :   ULONG* request_id - Search Session handle.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRGetTranscriptionData(_in_ ULONG request_id,
                                         _out_ VR_RESPONSE_INFO **response_info);


/*****************************************************************************
*
* Function Name :   ENGAPIVRGetFinalResponseFlag
* Description   :   Function to get Final response value
*
* Parameters    :   ULONG* request_id - Search Session handle.
*                   BOOLEAN *flag
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRGetFinalResponseFlag(_in_ ULONG request_id, _out_ BOOLEAN *final_flag);

/*****************************************************************************
*
* Function Name :   ENGAPIVRGetResponseLanguage
* Description   :   Function to get response langauge
*
* Parameters    :   ULONG* request_id - Search Session handle.
*                   UBYTE  *response_lang
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRGetResponseLanguage(_in_ ULONG request_id, _out_ UBYTE *response_lang);

/*****************************************************************************
*
* Function Name :   ENGAPIVRDestroyTranscriptionData
* Description   :   Function to to free memory used for transcription data
*
* Parameters    :   request_id
*
* Returns       :   STATUS
*****************************************************************************/
STATUS ENGAPIVRDestroyTranscriptionData(_in_ ULONG request_id);

/*****************************************************************************
*
* Function Name :   VoiceRecognitionHandler
* Description   :   Function to handle self events posted by this module.
*
* Parameters    :   _in_ ULONG event - voice recognition event type.
*                   _in_ payload  - payload
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS VoiceRecognitionHandler(_in_ ULONG event, _in_ void *payload);

#ifdef FEATURE_VOICE_COMMAND
/*****************************************************************************
*
* Function Name :   ENGAPIVRGetVoiceCommandResponseInfo
* Description   :   Function to get the voice command response info.
*
* Parameters    :   _in_ ULONG request_id
*                   _out_ VOICE_COMMAND_RESPONSE *response_info
*
* Returns       :   STATUS - OK if response available
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRGetVoiceCommandResponseInfo(
                                _in_ ULONG                   request_id,
                               _out_ VOICE_COMMAND_RESPONSE *response_info);
#endif /* FEATURE_VOICE_COMMAND */

#ifdef ENABLE_VOICE_INJECTION
/*****************************************************************************
*
* Function Name :   ENGAPIVRStartVoiceInjection
* Description   :   Function to start the voice injection.
*
* Parameters    :   _in_ UBYTE* file_name - Name of the file to be injected.
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS ENGAPIVRStartVoiceInjection(_in_ UBYTE *file_name);
#endif /* ENABLE_VOICE_INJECTION */

 #endif /* _VOICE_SEARCH_H_ */
