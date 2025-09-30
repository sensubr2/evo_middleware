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

#ifndef _VWSC_CONNECTION_H_
#define _VWSC_CONNECTION_H_

#include "httpserver_api.h"

#ifdef __cplusplus
extern  "C"
{
#endif

#define VWSC_MAX_HTTP_HEADER_BUFFER_SIZE   4096u
#define VWSC_MAX_HTTP_HEADERS 20u

#ifndef MAX_VWSC_CONCURRENT_CONNECTIONS
#define VWSC_MAX_CONCURRENT_CONNECTION   (10u)
#else
#define VWSC_MAX_CONCURRENT_CONNECTION   MAX_VWSC_CONCURRENT_CONNECTIONS
#endif

#ifndef VWSC_MAX_URL_BUFFER_SIZE
#define VWSC_MAX_URL_BUFFER_SIZE   1024u
#endif

#define VWSC_MAX_SG_COOKIE_SIZE 4096u /* sg_session cookie size which is used for SG communication */
#define VWSC_MAX_CHALLEGE_SIZE 34u    /* challenge string size which got from the SG (used for getting the DRM challege response)*/
#define VWSC_MAX_CH_COOKIE_SIZE 256u  /* challenge cookie size which client need to set back for the same for requeset*/

#define CCPM_PLUGIN_VERSION_SIZE 16u

typedef enum _VWS_REQ_DESTINATION_TYPE_
{
    VWS_REQ_DESTINATION_TYPE_INVALID,
    VWS_REQ_DESTINATION_TYPE_UHE,
    VWS_REQ_DESTINATION_TYPE_PLATFORM

} VWS_REQ_DESTINATION_TYPE;

typedef struct
{
    HTTPSERVER_API_Connection_t http_conn;
    HTTP_API_Handle_t                *httpHandle;                     /** @brief HTTP handle to access UHE RESTful server */
    char header_buffer[VWSC_MAX_HTTP_HEADER_BUFFER_SIZE];
	char *header_name[VWSC_MAX_HTTP_HEADERS];
	char *header_value[VWSC_MAX_HTTP_HEADERS];
	size_t header_name_len[VWSC_MAX_HTTP_HEADERS];
	size_t header_value_len[VWSC_MAX_HTTP_HEADERS];
    char http_error[HTTP_API_ERROR_SIZE];
	int request_header_count;
	struct HTTP_API_Slist *http_header_handle;
    int content_length;
    int resp_count;
    int header_offset;
    int header_count;
    VWS_REQ_DESTINATION_TYPE req_destination_type; /* VWS_REQUEST_DESTINATION_TYPE */
    int sock_fd;
    bool chunked;
    void *user_data; /* Keep user_data if required */
    void *httpHeaderCb; /* Override callback if required */
    HTTP_API_WriteCallback_t httpWriteCb;
    HTTP_API_ASYNC_NotificationCB_t httpAsyncCb;
} VWSC_Connection_t;


#if SESSION_GUARD_ENABLED
/*List of possible Waiting Room Status, in connection param*/
typedef enum _WAITING_ROOM_REQUEST_STATUS
{
    VWS_WAITING_ROOM_NOT_REQUESTED,
    VWS_WAITING_ROOM_CHECK_NEEDED,
    VWS_WAITING_ROOM_BKGD_CHECK_NEEDED,
    VWS_WAITING_ROOM_CHECK_COMPLETED
}WAITING_ROOM_REQUEST_STATUS;

typedef struct
{
    char challenge[VWSC_MAX_CHALLEGE_SIZE];     /* hexa string representing 16 bytes random challenge */
    char sg_cookie [VWSC_MAX_SG_COOKIE_SIZE];   /* sg_cookie won't be used when OAUTH based authorization enabled */
    char ch_cookie [VWSC_MAX_CH_COOKIE_SIZE];
    char wsb_cookie[VWSC_MAX_SG_COOKIE_SIZE];
    char cmty_cookie[VWSC_MAX_CH_COOKIE_SIZE];
} SG_Cookie_Info_t;

typedef struct
{
    char method[VWSC_MAX_METHOD_LEN];
    const char* path;
    const char* query;
    const char *payload;
    size_t payload_len;
    int32_t destination;
    char urlbuf[VWS_MAX_URI_LEN];
    uint32_t url_len;
}VWSC_Req_Prarams_t;

typedef struct
{
    VWSC_Connection_t *conn;
    bool need_to_authorise;
    bool resent_authRequest;
    VWSC_Req_Prarams_t vwsc_req_params;
    uint16_t no_of_tries;
    uint16_t ovp_ccpm_errors;
    char *plugin_version;
    WAITING_ROOM_REQUEST_STATUS waiting_room_status;
    uint16_t ext_be_auth_errors;  /*This is backend authentication error coming from external authentication server(like WYNK in case of Airte)*/
}VWSC_Conn_params_t;

/* Below CCPM error values should be in sync with ctap bootstrap errorCodes present in cue/lib/eventCodes.js */
typedef enum _OVP_CCPM_ERRORS
{
    OVP_CCPM_ERROR_NONE                      = (0x00),
    OVP_CCPM_ERROR_COMMUNITY_NOT_FOUND       = (1001),
    OVP_CCPM_ERROR_DISTRIBUTION_NOT_FOUND    = (1002),
    OVP_CCPM_ERROR_CCPACKAGE_NOT_FOUND       = (1003),
    OVP_CCPM_ERROR_CCPACKAGE_INFO_NOT_FOUND  = (1004),
    OVP_CCPM_ERROR_PLUGIN_MISMTACH           = (2000)
}OVP_CCPM_ERRORS;

typedef struct
{
    VWSC_Conn_params_t conn_param[VWSC_MAX_CONCURRENT_CONNECTION];
    SG_Cookie_Info_t sg_cookieinfo;
    char * auth_header;
    VWSC_Connection_t *un_auth_conn;
    VWSC_Conn_params_t *latest_cloud_conn_param;
}VWSC_SG_Connection_t;

typedef struct
{
    VWSC_Conn_params_t *conn_param;
}VWSC_SG_Payload_Retry_t;

typedef struct _VWSC_SG_Payload_Unauthorized_t
{
    VWSC_Connection_t   *conn;
    void                *user_data;
    bool                is_oauth_request;
}VWSC_SG_Payload_Unauthorized_t;

/*Below are backend authentication error code coming from CTAP */

typedef enum _EXT_BE_AUTH_ERRORS
{
    EXT_BE_AUTH_ERROR_NONE   = (0x00),
    EXT_BE_AUTH_SERVER_UNAVAILABLE_ERROR  = (6000)  /*This error code will be send by the CTAP when external Backend Authentication  server is not Available */
}EXT_BE_AUTH_ERRORS;

#endif

extern char *rest_resp_buf;

/*########################## FUNCTIONS  #######################*/

/** @brief Add a new connection
 *
 *  @param http_conn[in]   - associated http server connection
 *  @param conn[out]       - new connection created
 *
 *  @return #VWS_STATUS_OK
 */
SYSTEM_STATUS VWSC_Add_Connection(VWSC_Connection_t **conn, HTTPSERVER_API_Connection_t http_conn);

/** @brief Find a connection
 *
 *  @param http_conn[in]   - associated http server connection
 *  @param conn[out]       - connection to be found
 *
 *  @return #VWS_STATUS_OK
 */
SYSTEM_STATUS VWSC_Find_Connection(VWSC_Connection_t **conn, HTTPSERVER_API_Connection_t http_conn);

/** @brief Clear existing connection
 *
 *  @param conn[in]       - connection to be cleared
 *
 *  @return #VWS_STATUS_OK
 */
SYSTEM_STATUS VWSC_Clear_Connection(VWSC_Connection_t *conn);

/** @brief Returns connection objects at given index
 *
 *  @param conn[in]       - Index of connection object
 *
 *  @return # connection object
 */
VWSC_Connection_t * VWSC_GetHTTPConnectionAtIndex(USHORT idx);

/** @brief size of connection list
 *
 *  @param conn[in]       - void
 *
 *  @return size of array
 */
USHORT VWSC_MaxConnectionSize(void);

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif   /* !_VWSC_API_REST_H_ */

