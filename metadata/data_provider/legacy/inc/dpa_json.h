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
*  Project Name        : Data Provider
*  Task/Module Name    : DP
*  File Name           : dpa_json.h
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces for the
*                        clients of data provider initialization/termination
******************************************************************************/
#ifndef DPA_JSON_CLIENT_H_
#define DPA_JSON_CLIENT_H_

#include "vws_platform.h"

#ifdef __cplusplus
extern  "C"
{
#endif


/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/

#define DPA_COMP_NAME                                       ("DATA_PROVIDER")

#define DPA_JSON_REQUEST_PATH_SERVICE                       "/cmdc/services"
#define DPA_JSON_REQUEST_PATH_SERVICE_LEN                   (14)

#define DPA_JSON_REQUEST_PATH_EVENT                         "/cmdc/services/schedule/"
#define DPA_JSON_REQUEST_PATH_EVENT_LEN                     (24)

#define DPA_JSON_REQUEST_PATH_CONTENT                       "/cmdc/content"
#define DPA_JSON_REQUEST_PATH_CONTENT_LEN                   (13)

#define DPA_JSON_REQUEST_PATH_UPM                           "/upm"
#define DPA_JSON_REQUEST_PATH_UPM_LEN                       (4)

#define DPA_JSON_REQUEST_PATH_PPS                           "/pps/households"
#define DPA_JSON_REQUEST_PATH_PPS_LEN                       (15)

#define DPA_JSON_REQUEST_PATH_RECOMMEND                     "/cmdc/recommend/"
#define DPA_JSON_REQUEST_PATH_RECOMMEND_LEN                 (16)

#define REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH           "/service/preference/recommend"
#define REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH_LEN       (29)

/* HTTP Error Code for JSON */
#define HTTP_CODE_SUCCESS                       (200)
#define HTTP_CODE_DATA_UNAVAILABLE              (200)
#define HTTP_CODE_BAD_REQUEST                   (400)
#define HTTP_CODE_MANDATORY_PARAM_MISSING       (400)
#define HTTP_CODE_NOT_AUTHORIZED                (403)
#define HTTP_CODE_RESOURCE_DOES_NOT_EXIST       (404)
#define HTTP_CODE_ACCEPT_ERROR                  (406)
#define HTTP_CODE_INTERNAL_ERROR                (500)
#define HTTP_CODE_NOT_IMPLEMENTED               (501)
#define HTTP_CODE_SERVICE_UNAVAILABLE           (503)

#define METHOD_GET                              "GET"
#define METHOD_POST                             "POST"
#define METHOD_PUT                              "PUT"
#define METHOD_DELETE                           "DELETE"
#define METHOD_SET                              "SET"

/*! Using as is!! has to be under compiler support switch */
typedef unsigned long long                      ul64_t;

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
typedef enum _DPA_JSON_URI_TYPE
{
    DPA_JSON_URI_TYPE_UNDEF,
    DPA_JSON_URI_TYPE_PPS_START,
    DPA_JSON_URI_TYPE_PPS_BOOKMARK,
    DPA_JSON_URI_TYPE_PPS_END,
    DPA_JSON_URI_TYPE_LASTVAL
}DPA_JSON_URI_TYPE;

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief Request parameters for making the HTTP request with the Data Provider
 */
typedef struct _DPA_JSON_REQUEST_PARAMS_
{
    UBYTE   method[16];
    UBYTE   *path;           /*!< path of HTTP rest request */
    USHORT  path_length;    /*!< length of the path in the rest request */
    UBYTE   *query;          /*!< query of HTTP rest request */
    USHORT  query_length;   /*!< length of the query in the rest request */
    UBYTE   *payload;        /*!< payload of HTTP rest request */
    USHORT  payload_length;   /*!< length of the payload in the rest request */
    void    *user_data;     /*!< user data passed from the application  */

    /* TODO to change to DPA_ResponseCallback */
    VWSS_API_restfulResponseCallback response_callback;

} DPA_JSON_REQUEST_PARAMS;

/******************************************************************************
###############################################################################
#                               Defines Section.                              #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : DPA_JSON_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the start the client
 *                  by Data provider
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_Init(void);

/******************************************************************************
 *  Function Name : DPA_JSON_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  termination by the Data Provider.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is termination.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_Term(void);

/******************************************************************************
 *  Function Name : DPA_JSON_GetList
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      DPA_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetList(DPA_JSON_REQUEST_PARAMS *in_request_params);

#ifdef __cplusplus
}
#endif

#endif /* !DPA_JSON_CLIENT_H_ */

