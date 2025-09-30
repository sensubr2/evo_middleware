#ifndef _VWSC_API_REST_H_
#define _VWSC_API_REST_H_

/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

 Scope: Implement VWSC REST API
 ======

History
========

+------------+-------------+------------------------------------------------------+
|   Author   |   Date      |  Comments                                            |
+------------+-------------+------------------------------------------------------+
| Y. CHEN    | 25/02/2013  | CQ xxxxxx : Creation                                 |
+------------+-------------+------------------------------------------------------+


*/

#include "httpserver_api.h"
#include "systemutil_json.h"


#ifdef __cplusplus
extern  "C"
{
#endif

extern char *rest_resp_buf;

/*########################## FUNCTIONS  #######################*/

/** @brief Initialize HTTP server to accept REST requests */
SYSTEM_STATUS VWSC_HTTPSERVER_Init(void);

/** @brief Terminates the HTTP server that handle REST request */
SYSTEM_STATUS VWSC_HTTPSERVER_Term(void);


/** @brief Process HTTP Request
 *
 *  @param[in] connection - HTTP connection
 *
 */
void VWSC_Process_HTTP_Request(HTTPSERVER_API_Connection_t connection);

/** @brief Process Redirect Request
 *
 *  @param[in] connection - HTTP connection
 *  @param[in] uri - uri in the cloud
 *  @param[in] uriLength - length of uri
 */
    void VWSC_Process_Redirect_Request(HTTPSERVER_API_Connection_t connection, char* method, char* uri, uint32_t uriLength);

/** @brief Process HTTP Response Sent
 *
 *  @param[in] connection - HTTP connection
 *
 */
void VWSC_Process_HTTP_Response_Sent(HTTPSERVER_API_Connection_t connection);

/** @brief Process /platform/channels RESTful query
 *
 *  @param[in] path
 *  @param[in] path_len
 *  @param[in] query
 *  @param[in] query_len
 */
SYSTEMUTIL_JSON_Item VWSC_Process_Get_Channel_List(const char *path, size_t path_len,
                                                  const char *query, size_t query_len);

/** @brief Process /cmdc/services RESTful query
 *
 *  @param[in] path
 *  @param[in] path_len
 *  @param[in] query
 *  @param[in] query_len
 */
SYSTEMUTIL_JSON_Item VWSC_Process_Get_Services(const char *httpserver_ipaddr,
                                              const char *path, size_t path_len,
                                              const char *query, size_t query_len,
                                              bool withSchedule);

/** @brief Callback function to send RESTful response via HTTP server
 *
 *  @param[in] userData - connection to HTTPServer
 *  @param[in] httpCode - HTTP status code
 *  @param[in] additionalHeader - additional header to be sent in response
 *  @param[in] respBuffer - response buffer
 *  @param[in] respBufferSize - response buffer size
 *  @param[in] redirectToUHE - whether the resource wasn't found and should be redirected to UHE
 */

void VWSC_Handle_Platform_Response(void *userData,
                                   uint32_t httpCode,
                                   int32_t respSize,
                                   const char* contentType,
                                   bool completed,
                                   const char *additionalHeader,
                                   const char *respBuffer,
                                   uint32_t respBufferSize,
                                   bool redirectToUHE);


void VWSC_Send_Restful_Response_Multipart(void *userData,
                                          uint32_t httpCode,
                                          int32_t respSize,
                                          const char* contentType,
                                          bool completed,
                                          const char *additionalHeader,
                                          const char *respBuffer,
                                          uint32_t respBufferSize);

SYSTEM_STATUS VWSC_HTTPSERVER_GetClientIPFromConnection(void *userData,
                                               char* dstip, size_t ipaddr_size);

/** @brief closes http connection and aborts lib curl requests
 *  when qml/client aborts http request. qtih sends dbus notification
 *  to vws adaptor to close the connection.
 *  @param[in] request_id : unique identifier from client to identify
 *                          which request need to be closed
 *  @param[in] nwm_disconnect : Trigger NWM into disconnected mode if its true
 */
void VWSC_HTTPSERVER_ResetConnection(const uint32_t request_id, const bool nwm_disconnect);

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif   /* !_VWSC_API_REST_H_ */

