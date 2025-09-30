/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC (voice commands parsing web server client)
*  File Name         : vcpwsc_api.h
*  Author            : Vasundhara Kamat
*  Originated        :
*
*  Description       : voice commands parsing web server client interfaces
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _VCPWSC_API_H_
#define _VCPWSC_API_H_

#include "type.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define VCPWSC_API_HANDLE_INVALID             (0)
#define VCPWSC_LANGUAGE_CODE_LEN              (3)
#define VCPWS_SERVER_NAME_MAX_LEN             (256)
#define VOICE_COMMAND_TEXT_MAX_LEN            (256)

/*! @brief Handle returned by VCPWS client for request */
typedef ULONG VCPWSC_API_HANDLE;


/*! @brief Status returned by VCPWS client */
typedef enum vcpwsc_api_status
{
    VCPWSC_API_STATUS_OK                    = 0U,
    VCPWSC_API_STATUS_NOT_OK                = 1U,
    VCPWSC_API_STATUS_INVALID_PARAMETER     = 2U, /* Input validation error */
    VCPWSC_API_STATUS_TIMED_OUT             = 3U,
    VCPWSC_API_STATUS_MEMORY_UNAVAILABLE    = 4U,
    VCPWSC_API_STATUS_PARSER_ERROR          = 5U, /* Wrong Json/data received */
    VCPWSC_API_STATUS_HTTP_COMM_ERROR       = 6U,
    VCPWSC_API_STATUS_SERVER_ERROR          = 7U
} VCPWSC_API_STATUS;


typedef enum vcpwsc_api_param_type
{
    VCPWSC_API_PARAM_TYPE_INVALID            = 0U,
    VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT = 1U,  /* (UBYTE *) Input voice command text null terminated string */
    VCPWSC_API_PARAM_TYPE_API_VERSION_ID     = 2U,  /* VCPWSC_API_VERSION_ID, API version ID. Default value will be from cfg */
    VCPWSC_API_PARAM_TYPE_STB_ID             = 3U,  /* (ULONG) STB ID for the box */
    VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID     = 4U,  /* (ULONG) Catalog ID of the STB */
    VCPWSC_API_PARAM_TYPE_STB_REGION_ID      = 5U,  /* (ULONG) Region ID of the STB */
    VCPWSC_API_PARAM_TYPE_LANGUAGE           = 6U   /* (UBYTE[3]) Three byte ISO language code */
} VCPWSC_API_PARAM_TYPE;


typedef enum vcpwsc_api_version_id
{
    VCPWSC_API_VERSION_ID_INVALID  = 0U, /* api version id invalid */
    VCPWSC_API_VERSION_ID_1_0      = 1U, /* api version id 1.0 */
    VCPWSC_API_VERSION_ID_2_0      = 2U, /* api version id 2.0 */
    VCPWSC_API_VERSION_ID_MAX      = 3U  /* add incrementel versions above this enum */
} VCPWSC_API_VERSION_ID;


/*!
  *   Detailed error id
  *   For server_error case --> JSON to be passed to application to process further
  */
typedef enum _vcpwsc_api_error_id
{
    VCPWSC_API_ERROR_ID_UNDEF                                           = -1,
    VCPWSC_API_ERROR_ID_GENERAL                                         = 0U,

    /* Error thrown by Http */
    VCPWSC_API_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST                       = 1U,
    VCPWSC_API_ERROR_ID_HTTP_COULDNT_CONNECT                            = 2U,
    VCPWSC_API_ERROR_ID_HTTP_SSL_COULDNT_CONNECT                        = 3U,
    VCPWSC_API_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE                      = 4U
} VCPWSC_API_ERROR_ID;


typedef struct vcpwsc_api_request_param
{
    VCPWSC_API_PARAM_TYPE param_type;
    void *param_data;
} VCPWSC_API_REQUEST_PARAM;

typedef struct vcpwsc_api_request_info
{
    USHORT                      num_params;
    VCPWSC_API_REQUEST_PARAM    *param;
} VCPWSC_API_REQUEST_INFO;


typedef struct vcpwsc_api_response_cb_info
{
    VCPWSC_API_HANDLE      request_handle;                              /*!< @brief Request handle - Unique identifier to track the request */
    VCPWSC_API_STATUS      response_status;                             /*!< @brief status of the response */
    ULONG                  response_len;                                /*!< @brief length of the response data , valid only for success*/
    UBYTE                  *response;                                   /*!< @brief response buffer.*/
    VCPWSC_API_ERROR_ID    error_id;                                    /*!@brief  Error Id */; /*! Valid when response_status is VCPWSC_API_STATUS_HTTP_COMM_ERROR*/
    UBYTE                  response_language[VCPWSC_LANGUAGE_CODE_LEN]; /* _out_ response language */
} VCPWSC_API_RESPONSE_CB_INFO;

/*! \brief Function pointer for the response callback
 *  This callback will be called when final response received from vcpwsc server.
 *  \param response
 */
typedef void (*VCPWSC_API_RESPONSE_CB) (VCPWSC_API_RESPONSE_CB_INFO *response);

/*! \brief This is called by client of VCPWSC to set server location
 *
 *  \param vcpwsc_server_url: vcpwsc server url
 *  \retval VCPWSC_API_STATUS_OK if success else VCPWSC_API_STATUS_NOT_OK
 */
VCPWSC_API_STATUS VCPWSC_API_SetServerLocation(_in_ const UBYTE *vcpwsc_server_url);

/*! \brief send the request to the server
 *  The request will be processed in vcpwsc task context after validation of input params.
 *
 *  \param request: request info
 *  \param response_cbk: response callback
 *  \param request_handle: request handle
 *  \retval VCPWSC_API_STATUS_OK if success else VCPWSC_API_STATUS_NOT_OK
 */
VCPWSC_API_STATUS VCPWSC_API_SendRequest(_in_  VCPWSC_API_REQUEST_INFO  *request,
                                         _in_  VCPWSC_API_RESPONSE_CB   response_cbk,
                                         _out_ VCPWSC_API_HANDLE        *request_handle);

/*! \brief Cancel the request which is sent.
 *  \param request_handle handle received in VCPWSC_API_SendRequest()
 *  \retval VCPWSC_API_STATUS_OK if success else VCPWSC_API_STATUS_NOT_OK
 */
VCPWSC_API_STATUS VCPWSC_API_CancelRequest(_in_ VCPWSC_API_HANDLE request_handle);

/*! \brief Destroy the request and response received.
 *  All the memory and resource which used internally will be removed.
 *  \param request_handle handle received in VCPWSC_API_SendRequest()
 *  \retval VCPWSC_API_STATUS_OK if success else VCPWSC_API_STATUS_NOT_OK
 */
VCPWSC_API_STATUS VCPWSC_API_DestroyRequest(_in_ VCPWSC_API_HANDLE request_handle);

#endif /* !_VCPWSC_API_H_ */

