/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider
*  Task/Module Name    : SP
*  File Name           : vwss_sp.h
*  Author              : Naveen
*  Originated          : 7-Apr-2015
*
*  Description         : This file provides the interfaces required by the
*                        clients to legacy service provider
*
******************************************************************************/

#ifndef VWSS_SP_H_
#define VWSS_SP_H_

//#include "sqlite3.h"

/******************************************************************************
###############################################################################
#                               Defines Section.                              #
###############################################################################
******************************************************************************/
/*!
 *  @ingroup VWSS service provider constants
 *  @{
 */

#define THREAD_POOL_ENABLE

#define HTTP_REQ_POST       "POST"
#define HTTP_REQ_PUT        "PUT"
#define HTTP_REQ_DELETE     "DELETE"
#define HTTP_REQ_GET        "GET"

#define VWSS_SP_REQUEST_PATH_PPS            "/pps/households"
#define VWSS_SP_REQUEST_PATH_UPM            "/upm/households"
#define VWSS_SP_REQUEST_PATH_HEP            "/hep"
#define VWSS_SP_REQUEST_PATH_CCS	        "/ccs/devices"

#define VWSS_SP_HTTP_CODE_500               500
#define VWSS_SP_HTTP_CODE_400               400
#define VWSS_SP_HTTP_CODE_404               404
#define VWSS_SP_HTTP_CODE_200               200
#define VWSS_SP_HTTP_CODE_201               201

#define VWSS_SP_HTTP_CODE_500_STRING        ("Internal Server Error")
#define VWSS_SP_HTTP_CODE_404_STRING        ("Not Found")

#define VWSS_SP_CONTENT_TYPE_TEXT_PLAIN       ("text/plain; charset=utf-8")
#define VWSS_SP_CONTENT_TYPE_EVENT_STREAM     ("text/event-stream")
#define VWSS_SP_CONTENT_TYPE_APPLICATION_JSON ("application/json")
#define VWSS_SP_INVALID_PARAM_RESP            ("{ \"Error\" : { \"code\" : 0 } }")


#define DP_COMMON_CONFIG_FILE               "dp_common.cfg"
#define SP_EVENT_DB_FILE_SYSTEM_IDENTIFIER  "/mnt/ram/"
#define SP_SERVICE_DB                       "db_service.db"

#define SP_MAX_DB_FILE_NAME_SIZE            (64)
#define MAX_ERR_LENGTH                      (32)
#define PATH_KEYWORD_LENGTH                 (32)
#define MAX_DEVICE_LENGTH                   (32)
#define MAX_RESP_BUFFER_SIZE                (64)

/*Url separators*/
#define SEPERATOR_SLASH     '/'
#define SEPERATOR_DOT       '.'
#define SEPERATOR_SEMICOLON ';'
#define SEPERATOR_TILT      '~'

#define MAX_JSON_ERROR_MSG_LEN    256
#define MAX_STRING_LENG           32

#define VALIDATE_IN_PARAMS(request_params)    \
       (request_params == NULL || \
        request_params->response_callback == NULL || \
        request_params->path == NULL || (!request_params->path_length) || \
        strlen((const char*)request_params->method) == 0 )


/*! @} */

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/


/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief Request parameters for making the HTTP request with the Service Provider
 */
typedef struct _VWSS_SP_REQUEST_PARAMS_
{
    uint8_t   method[16];      /*!< method of HTTP rest request */
    uint8_t   *path;           /*!< path of HTTP rest request */
    uint16_t  path_length;    /*!< length of the path in the rest request */
    uint8_t   *query;          /*!< query of HTTP rest request */
    uint16_t  query_length;   /*!< length of the query in the rest request */
    uint8_t   *payload;        /*!< payload of HTTP rest request */
    uint16_t  payload_length;   /*!< length of the payload in the rest request */
    void      *user_data;     /*!< user data passed from the application  */

    /* TODO to change to SP_ResponseCallback */
    VWSS_API_restfulResponseCallback response_callback;

} VWSS_SP_REQUEST_PARAMS;

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : VWSS_SP_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Service Provider Agent.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Init(void);

/******************************************************************************
 *  Function Name : VWSS_SP_Term
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate SP interface. Once all the
 *                  interface are terminated, SP shall destroy all the
 *                  system resources.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            Service Provider is initialized.
 *
 *  \post           Service Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Term(void);

/******************************************************************************
 *  Function Name : VWSS_SP_ExecuteRequest
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      SP_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_ExecuteRequest(VWSS_SP_REQUEST_PARAMS *params);

#endif /* !SP_H_ */

