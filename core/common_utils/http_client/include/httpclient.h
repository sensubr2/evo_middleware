/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Http Client                                           *
*  Task/Module Name    :  HTTP CLIENT interfaces                              *
*  File Name           :  http_client.h                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with HTTP Client                  *
*                                                                             *
*                      :                                                      *
******************************************************************************/

#ifndef _INC_API_HTTPCLIENT_H_
#define _INC_API_HTTPCLIENT_H_

/* HTTP Request methods */
typedef enum _http_request_methood
{
    HTTP_REQUEST_METHOD_UNDEF,       /* Undefined Http Client HTTP request method. */
    HTTP_REQUEST_METHOD_GET,         /* Http Client request method type for HTTP GET method. */
    HTTP_REQUEST_METHOD_POST,        /* Http Client request method type for HTTP PSOT method. */
    HTTP_REQUEST_METHOD_PUT,         /* Http Client request method type for HTTP PUT method. */
    HTTP_REQUEST_METHOD_DELETE,      /* Http Client request method type for HTTP DELETE method. */
    HTTP_REQUEST_METHOD_LAST_VALUE   /* Last value of Http Client HTTP request methods. */
}HTTP_REQUEST_METHOD;

/* HTTP option value pair. */
typedef struct _http_option_values
{
    HTTP_API_Option_t http_option;  /* HTTP option. */
    void *option_value;             /* Value for HTTP option. */
}HTTP_OPTION_VALUES;


/*********************************************************************/
/* Function: HTTPCLIENT_Initialise                                   */
/*                                                                   */
/* Description:  function to initialise the HTTP Client              */
/*                                                                   */
/* Returns:      OK if success                                       */
/*               else other ERROR                                    */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS HTTPCLIENT_API_Initialise(void);

/*********************************************************************/
/* Function: HTTPCLIENT_API_CancelDownload                           */
/*                                                                   */
/* Description:  to cancel the download                              */
/*                                                                   */
/* Params :[in]  http_session_handle - http session handle           */
/*                                                                   */
/* Returns:      OK if success                                       */
/*               else other ERROR                                    */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS HTTPCLIENT_API_CancelDownload(HTTP_API_Handle_t *http_session_handle);

/*********************************************************************/
/* Function: HTTPCLIENT_SendAsyncRequest                             */
/*                                                                   */
/* Description:  function to send the asynchronous HTTP request      */
/*                                                                   */
/* Params :[in] url - url string which needs to be triggered         */
/* Params :[in] httpAsyncCB - Notification CB to be called when an   */
/*                            event arrives                          */
/* Params :[in] write_cb - Actual response data is received through  */
/*                         this cb.                                  */
/*  This Function pointer that should match the following prototype: */
/*  size_t n(void *ptr,size_t size,size_t nmemb,void *stream);       */
/*                                                                   */
/* Params :[in] header_cb -   Notification CB to be called when an   */
/*                            header arrives                         */
/*  This Function pointer that should match the following prototype: */
/*  size_t fn(void *ptr, size_t size, size_t nmemb, void *stream);   */
/*                                                                   */
/* Params :[in] requestMethod - HTTP request method ex. GET/POST     */
/* Params :[in] req_header_options -  variable header list.          */
/* Params :[in] req_header_options_len - lenght of header list.      */
/* Params :[out] session_handle - http session handle                */
/* Returns:      OK if success                                       */
/*               else ERROR                                          */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS HTTPCLIENT_API_SendAsyncRequest(
                    UBYTE *url,
                    HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                    void *write_cb,
                    void *header_cb,
                    HTTP_REQUEST_METHOD requestMethod,
                    ULONG user_data,
                    HTTP_OPTION_VALUES *req_header_options,
                    const USHORT req_header_options_len,
                    HTTP_API_Handle_t **session_handle);

/*********************************************************************/
/* Function: HTTPCLIENT_Terminate                                    */
/*                                                                   */
/* Description:  function to terminate the HTTP Client               */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*********************************************************************/
void HTTPCLIENT_API_Terminate(void);

#endif /* _INC_API_HTTPCLIENT_H_ */

