/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  voice recognition
*  File Name           :  api_voice_recog.h
*  Author              :  Vasundhara Kamat
*  Originated          :  21/02/2017
*
*  Description         :  Header file for the API functions related to
*                      :  the voice recognition
*
******************************************************************************/
#ifndef APIVOICERECOG_H
#define APIVOICERECOG_H

#define VOICERECOG_INVALID_REQUEST_TAG      0xFFFFFFFF
#define VOICERECOG_INVALID_RESPONSE_TAG      0xFFFFFFFF

typedef enum voice_data_req_param_type
{
    VOICE_DATA_PARAM_TYPE_INVALID,
    VOICE_DATA_PARAM_TYPE_DEVICE_NAME,          /* Device name like RF4CE /bluetooth, OPTIONAL */
    VOICE_DATA_PARAM_TYPE_PREF_LANGUAGE_MODEL,  /* Preferred language model by application, MANDATORY */
    VOICE_DATA_PARAM_TYPE_CLIENT_ID,            /* Unique ID for the box (smart card id/house hold id/UUID), OPTIONAL */
    VOICE_DATA_PARAM_TYPE_APP_INFO,             /* Unique ID and Key received from application, VOICE_DATA_APP_INFO, OPTIONAL */
    VOICE_DATA_PARAM_TYPE_INTERIM_RESPONSE,     /* TRUE for getting intermediate response from server, OPTIONAL */
    VOICE_DATA_PARAM_TYPE_RAW_RESPONSE,         /* TRUE for getting the unparsed raw response, OPTIONAL */
    VOICE_DATA_PARAM_TYPE_APP_NAME,             /* Application name */
    VOICE_DATA_PARAM_TYPE_APP_VERSION,          /* Application version number */
    VOICE_DATA_PARAM_TYPE_DEVICE_MODEL,         /* Model of the STB */
    VOICE_DATA_PARAM_TYPE_NETWORK_TYPE,         /* Network type used by the device */
    VOICE_DATA_PARAM_TYPE_DEVICE_SUBMODEL,      /* Sub Model number of the device */
    VOICE_DATA_PARAM_TYPE_SUBSCRIBER_ID         /*Subscriber id for box(house hold id)*/
} VOICE_DATA_REQ_PARAM_TYPE;

typedef enum voice_data_device_name
{
    VOICE_DATA_DEVICE_INVALID,
    VOICE_DATA_DEVICE_RF4CE                     /* rf4ce device */
}VOICE_DATA_DEVICE_NAME;

typedef enum voice_response_type
{
    VOICE_RESPONSE_TYPE_INVALID,
    VOICE_RESPONSE_TYPE_TEXT,                   /* Response is in text format */
    VOICE_RESPONSE_TYPE_JSON,                   /* Response is in JSON format */
    VOICE_RESPONSE_TYPE_MULTIPART_FORM_DATA,    /* Response is in multipart form format */
    VOICE_RESPONSE_TYPE_RAW                     /* Response is in raw format */
}VOICE_RESPONSE_TYPE;

typedef enum voice_response_status
{
    VOICE_RESPONSE_STATUS_INVALID,
    VOICE_RESPONSE_STATUS_OK,
    VOICE_RESPONSE_STATUS_NOT_OK,               /* Any other errors */
    VOICE_RESPONSE_STATUS_RETRY,                /* Server asking for retry */
    VOICE_RESPONSE_STATUS_QUERY_ERROR,          /* Server asking for retry */
    VOICE_RESPONSE_STATUS_BAD_REQUEST,          /* Bad request */
    VOICE_RESPONSE_STATUS_UNAUTHORIZED,         /* Unauthorized access */
    VOICE_RESPONSE_STATUS_SERVER_ERROR,         /* Any server error. Further error codes may be given in VOICE_ERROR_RESP_ID */
    VOICE_RESPONSE_STATUS_SOURCE_ERROR,         /* Any errors from the audio data source . Refer VOICE_ERROR_RESP_ID for further details on error id */
    VOICE_RESPONSE_STATUS_HTTP_COMM_ERROR,      /* Communication error on reaching server */
    VOICE_RESPONSE_STATUS_TIMED_OUT,            /* Request processing timed-out */
    VOICE_RESPONSE_STATUS_INVALID_PARAMETER     /* Invalid parameters request */
}VOICE_RESPONSE_STATUS;

typedef enum voice_data_event
{
    VOICE_DATA_INVALID,
    VOICE_DATA_START,                           /* start of audio data */
    VOICE_DATA_STOP,                            /* stop of audio data */
    VOICE_DATA_BEGIN_OF_SPEECH,                 /* Begenning of speech in audio data */
    VOICE_DATA_CONFIRM_OF_SPEECH,               /* confirm of speech in audio data */
    VOICE_DATA_END_OF_SPEECH,                   /* end of speech in audio data */
    VOICE_DATA_TRANSACTION_COMPLETED            /* final transaction completed */
}VOICE_DATA_EVENT;

typedef enum voice_data_type
{
    VOICE_DATA_TYPE_INVALID,
    VOICE_DATA_TYPE_EVENT,                      /* Event in response */
    VOICE_DATA_TYPE_RESPONSE                    /* Server response in response */
}VOICE_DATA_TYPE;

/*! \brief Need to add specific error codes for VOICE_RESPONSE_STATUS */
typedef enum voice_error_resp_id
{
    VOICE_ERROR_RESP_ID_INVALID,
    VOICE_ERROR_RESP_ID_GENERAL,                 /* General error ID */
    VOICE_ERROR_RESP_ID_AUDIO_FORMAT_MISMATCH,   /* Audio format mismatch error ID */
    VOICE_ERROR_RESP_ID_AUDIO_DATA_NOT_STARTED,  /* Audio data not start error ID */
    VOICE_ERROR_RESP_ID_AUDIO_DATA_LOSS,         /* Audio data loss error ID */

    VOICE_ERROR_RESP_ID_HTTP_COULDNT_RESOLVE_HOST,
    VOICE_ERROR_RESP_ID_HTTP_COULDNT_CONNECT,
    VOICE_ERROR_RESP_ID_HTTP_SSL_COULDNT_CONNECT,
    VOICE_ERROR_RESP_ID_HTTP_SSL_CERTIFICATE_ISSUE,
    
    /* Error thrown by Server on server errors */
    VOICE_ERROR_RESP_ID_QUERY_ERROR_INVALID_PARAMS          = 100,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_UNKNOWN_PARAMS,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_NO_COMMAND_ACTION_FOUND,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_RESOURCE_INIT_FAILED,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_RESULT_PROCESSING_FAILURE,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_RECOGNITION_START_FAILURE,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_IN_DB_SETTINGS,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHENTICATION_FAILURE,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_RESOURCE_DISCONNECTED,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_UNKNOWN_ERROR,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_MAX_LIMIT,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_USER_BLACKLISTED,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_GENERAL,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_CLIENT_ERROR,
    VOICE_ERROR_RESP_ID_QUERY_ERROR_INVALID_CODEC,
    
    /* Error thrown by Server on retry requested by server */
    VOICE_ERROR_RESP_ID_QUERY_RETRY_REASON_UNKNOWN          = 200,
    VOICE_ERROR_RESP_ID_QUERY_RETRY_AUDIO_NOT_MATCHED_WITH_SERVER,
    VOICE_ERROR_RESP_ID_QUERY_RETRY_EMPTY_AUDIO_RECEIVED,
    VOICE_ERROR_RESP_ID_QUERY_RETRY_RECOGNITION_TIMEOUT,
    VOICE_ERROR_RESP_ID_QUERY_RETRY_GENERAL_FAILURE,
    VOICE_ERROR_RESP_ID_QUERY_RETRY_SPEECH_TOO_EARLY,
    VOICE_ERROR_RESP_ID_QUERY_RETRY_TOO_MUCH_SPEECH
}VOICE_ERROR_RESP_ID;

/*! \brief Application information */
typedef struct voice_data_app_info
{
    UBYTE   *app_id;                              /* Application ID */
    UBYTE   *app_key;                             /* Application Key */
} VOICE_DATA_APP_INFO;

/*! \brief voice recognition request params */
typedef struct voice_data_request_param
{
   VOICE_DATA_REQ_PARAM_TYPE    param_type;      /* Parameter type */
   void                         *param_data;     /* Parameter data */
} VOICE_DATA_REQUEST_PARAM;

/*! \brief voice recognition request */
typedef struct voice_data_request
{
    USHORT                      num_params;     /* Total number of parameters */
    VOICE_DATA_REQUEST_PARAM    *param;         /* Request parameter data */
}VOICE_DATA_REQUEST;

/*! \brief voice recognition response */
typedef struct voice_data_response
{
    USHORT                  response_length;        /* length of the response data */
    ISO639                  response_language_model;/* language of the response data */
    VOICE_RESPONSE_TYPE     response_type;          /* format of response JSON/TEXT */
    VOICE_RESPONSE_STATUS   response_status;        /* status of response JSON/TEXT */
    UBYTE                   *response_data;         /* response data buffer */
}VOICE_DATA_RESPONSE;

/*! \brief voice error response */
typedef struct voice_error_response
{
    VOICE_ERROR_RESP_ID     error_resp_id;          /* Specific error codes/ID's */
}VOICE_ERROR_RESPONSE;

/*! \brief voice response information */
typedef struct voice_response_data
{
    USHORT                  response_len;           /* length of the response data , valid only for success*/
    ULONG                   response_id;            /* Unique id of every response */
    VOICE_RESPONSE_STATUS   response_status;        /* Response status, SUCCESS or FAILURE */
    VOICE_ERROR_RESPONSE    *error_response;        /* Valid only for failure response status */
}VOICE_RESPONSE_DATA;

/*! \brief voice response */
typedef struct voice_response
{
    VOICE_DATA_TYPE             data_type;          /* Type of response, event or response */
    union
    {
        VOICE_DATA_EVENT        voice_event;        /* Event data */
        VOICE_RESPONSE_DATA     voice_response;     /* Response data */
    }data;
}VOICE_RESPONSE;


/* voice response callback */
typedef void (*VOICE_RESPONSE_CB)(ULONG request_id, VOICE_RESPONSE *response);

/******************************************************************************
 * Function: APIStartVoiceRecognition
 ******************************************************************************/
/*!
 *
 * \brief      This API is to start voice recognition
 *
 *
 * \param[in]  VOICE_DATA_REQUEST *request_info - request info for voice recognition
 * \param[in]  VOICE_RESPONSE_CB voice_data_cbk - callback for voice response
 * \param[out] ULONG *request_id - request ID assigned to the new request
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS APIStartVoiceRecognition( VOICE_DATA_REQUEST *request_info,
                                            VOICE_RESPONSE_CB voice_data_cbk,
                                            ULONG *request_id);

/******************************************************************************
 * Function: APIGetVoiceResponse
 ******************************************************************************/
/*!
 *
 * \brief      This API is to get the voice response
 *
 *
 * \param[in]  ULONG response_id - response id for voice response
 * \param[out] VOICE_DATA_RESPONSE *response - voice response data
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS APIGetVoiceResponse(ULONG response_id, VOICE_DATA_RESPONSE *response);

/******************************************************************************
 * Function: APIStopVoiceRecognition
 ******************************************************************************/
/*!
 *
 * \brief      This API is to stop further voice data from device
 *
 *
 * \param[in]  ULONG request_id - request id of the voice request
 * \param[out] None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
 STATUS APIStopVoiceRecognition(ULONG request_id);

/******************************************************************************
 * Function: APICancelVoiceRecognition
 ******************************************************************************/
/*!
 *
 * \brief      This API is to cancel the exsisting voice recognition request
 *
 *
 * \param[in]  ULONG request_id - request id of the voice request
 * \param[out] None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS APICancelVoiceRecognition(ULONG request_id);

#endif /* APIVOICERECOG_H */
