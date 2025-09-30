/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************
*
*  Task/Module Name    : http server agent
*  File Name		   : hsa_httpserver_util.h
*  Description		   : Generic Platform interfaces
*
******************************************************************************/

#ifndef _INCLUDE_HSA_HTTPSERVER_UTIL_H_
#define _INCLUDE_HSA_HTTPSERVER_UTIL_H_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define HSA_HTTPSERVER_MAX_REQ_PATH_LEN                (256)
#define HSA_HTTPSERVER_MAX_REQ_METHOD_LEN              (16)
#define HSA_HTTPSERVER_MAX_HEADER_SIZE                 (512)

/*! @brief Structure defining Httpserver request params.*/
typedef struct HSA_HTTPSERVER_REQ_PARAMS_
{
   uint8_t path[HSA_HTTPSERVER_MAX_REQ_PATH_LEN];          /*!< @brief http uri path */
   uint8_t method[HSA_HTTPSERVER_MAX_REQ_METHOD_LEN];      /*!< @brief http request method */
}HSA_HTTPSERVER_REQ_PARAMS;

/*! @brief httpserver connection handle.*/
typedef uint32_t HSA_HTTPSERVER_CONN_HANDLE;

/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_DeleteResourceCB
 *  Description   : Function pointer used as callback for deleting resource.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
typedef HSA_INT_STATUS (*HSA_HTTPSERVER_UTIL_RequestNotificationCB) (_in_ HSA_HTTPSERVER_CONN_HANDLE handle);


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_Init
 *  Description   : initializes http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_Init (void);


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_Term
 *  Description   : terminates http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_Term (void);


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_RegisterUri
 *  Description   : registers given Uri with http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_RegisterUri (_in_ uint8_t *p_uri,
                                                  _in_ uint16_t uri_len,
                                                  _in_ HSA_HTTPSERVER_UTIL_RequestNotificationCB p_cb_func);


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_DeRegisterUri
 *  Description   : Deregisters given Uri with http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_DeRegisterUri (_in_ uint8_t *p_uri);


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_GetRequestParams
 *  Description   : Gets the http request params
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_GetRequestParams (_in_ HSA_HTTPSERVER_CONN_HANDLE handle,
                                                       _out_ HSA_HTTPSERVER_REQ_PARAMS *p_params);


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_SendResponse
 *  Description   : sends the response buffer with header.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_SendResponse (_in_ HSA_HTTPSERVER_CONN_HANDLE handle,
                                                   _in_ uint8_t *p_header,
                                                   _in_ uint16_t header_len,
                                                   _in_ bool req_valid,
                                                   _in_ HSA_RANGE_PARAM *range_val,
                                                   _in_ uint8_t *path);

#ifdef __cplusplus
}
#endif

#endif /* HSA_HTTPSERVER_UTIL_H */
