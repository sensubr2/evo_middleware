/*
  Copyright (c) Cisco Systems, Inc. 2013-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef VWS_PLATFORM_H
#define VWS_PLATFORM_H

#include <stdbool.h>
#include "vws_common.h"

EXTERN_C_BEGIN

/**
@if STANDALONE_ICD
@mainpage VWS - Videoscape Web Services Main Page
@par [Common Middleware Components
- @ref VWS
@endif
*/

typedef enum {
    VWS_HTTP_Status_None                    =   0,
    VWS_HTTP_Status_OK                      =   200,
    VWS_HTTP_Status_Created                 =   201,
    VWS_HTTP_Status_Accepted                =   202,
    VWS_HTTP_Status_NoContent               =   204,
    VWS_HTTP_Status_AlreadyBooked           =   230,
    VWS_HTTP_Status_NotModified             =   304,
    VWS_HTTP_Status_BadRequest              =   400,
    VWS_HTTP_Status_Unauthorized            =   401,
    VWS_HTTP_Status_Forbidden               =   403,
    VWS_HTTP_Status_NotFound                =   404,
    VWS_HTTP_Status_MethodNotAllowed        =   405,
    VWS_HTTP_Status_RequestTimeout          =   408,
    VWS_HTTP_Status_Conflict                =   409,
    VWS_HTTP_Status_InternalServerError     =   500,
    VWS_HTTP_Status_NotImplemented          =   501,
    VWS_HTTP_Status_ServiceUnavailable      =   503,
} VWS_HTTP_Status_Code_e;

typedef enum {
    VWS_HTTP_Content_Type_NONE,    
    VWS_HTTP_Content_Type_PLAIN,
    VWS_HTTP_Content_Type_JSON,
    VWS_HTTP_Content_Type_XML
} VWS_HTTP_Content_Type_e;

/** @brief VWSS RESTFUL response callback function
 *         This callback function is provided by VWS client when it is calling VWSSS_API_processRestfulRequestAsync.
 *
 *  @param[in] userData – provided by client while making asynchronous restful request {HANDLE}
 *  @param[in] httpCode – HTTP status code as defined here: http://www.w3.org/Protocols/rfc2616/rfc2616-sec10.html
 *                        Some examples:
 *                        200   -     OK = successful
 *                        400   -     Bad Request
 *                        500   -     Internal Server Error
 *                        501   -     Not Implemented
 *  @param[in] respSize    - total response size, -1 if size not available (for multiple callback)
 *  @param[in] contentType – response content type, should be "application/json" for JSON response {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] completed   – true if response is completed, false for partial data and client should expect more callback
 *                           (Feature planned for future, for now, always set this to true here)
 *  @param[in] additionalHeader - additional header to be sent back in response {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] respBuffer  – response buffer, VWS server is responsible for managing response and it becomes invalid when
 *                           callback is returned. {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] respBufferSize – number of bytes in response buffer, for single callback, this value should be same as respSize,
 *                              for multiple callback, this value should add up to respSize(if provided)
 */
typedef void (*VWSS_API_restfulResponseCallback)(void *userData,
                                                 VWS_HTTP_Status_Code_e httpCode, int32_t respSize, const char* contentType,
                                                 bool completed,
                                                 const char *additionalHeader,
                                                 const char *respBuffer,
                                                 uint32_t respBufferSize,
                                                 bool redirect);


/** @brief VWSS HTTP Server Config callback function
 *         This callback function is provided by VWS client to receive VWS and CMDC HTTP Server URIs.
 *
 *  @param[out] a_VwsUrl - VWS URI (IP+Port)
 *  @param[out] a_CmdcUrl - CMDC URI (IP+Port)
 *  @param[out] a_SgwUrl - SGW URI
 *  @param[in] userData – provided by client while making asynchronous restful request {HANDLE}
 */
typedef void (*VWSS_API_httpServerConfigCallback)(char *a_VwsUrl, char *a_CmdcUrl, char *a_SgwUrl, void *userData);

/** @brief Process asynchronous restful request
 *
 *  @param[in] vws_ip   - VWS Proxy HTTP Server's IP address {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] vws_port - VWS Proxy HTTP Server's port number 
 *  @param[in] method   HTTP method such as GET/PUT/DELETE/POST {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] path     HTTP path such as "/cmdc/services" {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] query    HTTP query string such as "count=2" {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] queryLength   HTTP query length
 *  @param[in] payload       HTTP payload             {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] payloadLength HTTP payload length 
 *  @param[in] respCb   callback function pointer that VWS server use to pass back asynchronous response
 *  @param[in] userData to be used by VWS server in callback function so client may correlate response with request
 *
 *  @return SYSTEM_STATUS – TBD
 */
SYSTEM_STATUS VWSS_API_processRestfulRequestAsync(const char* vws_ip, uint32_t vws_port,
                                                  const char* method,
                                                  const char* path, uint32_t pathLength,
                                                  const char* query, uint32_t queryLength,
                                                  const char* payload, uint32_t payloadLength,
                                                  const char* uri, uint32_t uri_length,
                                                  VWSS_API_restfulResponseCallback respCb, void *userData, 
                                                  VWS_HTTP_Content_Type_e accept_type, 
                                                  VWS_HTTP_Content_Type_e content_type);

/** @} */

EXTERN_C_END

#endif   /*VWS_PLATFORM_H */
