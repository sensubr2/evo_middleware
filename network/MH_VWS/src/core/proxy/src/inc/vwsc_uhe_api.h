#ifndef _VWSC_UHE_API_H_
#define _VWSC_UHE_API_H_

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
#include "vwsc_connection.h"


#ifdef __cplusplus
extern  "C"
{
#endif


/*########################## FUNCTIONS  #######################*/

/** @brief Initialize HTTP library */
SYSTEM_STATUS VWSC_HTTP_Init(void);

/** @brief Terminates HTTP library */
SYSTEM_STATUS VWSC_HTTP_Term(void);

/** @brief pass through RESTful request to CMDC server */
SYSTEM_STATUS VWSC_Pass_Through_REST_Request(VWSC_Connection_t *conn,
                                             const char* method,
                                             const char* path,
                                             const char* query,
                                             const char *payload,
                                             size_t payload_len,
                                             int32_t destination,
                                             const char* uri,
                                             uint32_t uri_len);

#ifdef SESSION_GUARD_ENABLED
/** @brief Method to check retry required or not */
bool VWSC_UHE_IsRetryAllowed(int httpcode,VWSC_Conn_params_t *conn_param,HTTP_API_ASYNC_Event_t event, char * URL);

/** @brief Method to send the http response and close the connection */
SYSTEM_STATUS VWSC_UHE_ReleaseVWSConnection(VWSC_Connection_t *connection, uint32_t http_code);

/** @brief Method to send retry event to SG Task */
SYSTEM_STATUS VWSC_UHE_SendRetryEventToSGTask(VWSC_Connection_t *connection);

/** @brief Method to find out the URL is whitelisted or not */
bool VWSC_UHE_IsWhitelistURL(char * URL);

#endif /* SESSION_GUARD_ENABLED */

/** @brief Method to send cancel download request to curl */
SYSTEM_STATUS VWSC_UHE_CancelRequest(VWSC_Connection_t *conn);

/** @brief Method to update the current timezone of the STB*/
SYSTEM_STATUS VWSC_UHE_UpdateTimeZone(const char *time_zone, uint32_t len);

/** @brief Getter to return current dctap request failed counter */
USHORT VWSC_UHE_GetDctapReqFailedCounter(void);

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif   /* !_VWSC_UHE_API_H_ */

