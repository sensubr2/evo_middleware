/*
Copyright (c) NDS Limited Limited 2005-2011

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef HTTPSERVER_SERVER_SIMULATOR_H
#define HTTPSERVER_SERVER_SIMULATOR_H

#include "system_common.h"
#include "httpserver.h"
#include "systemstring.h"
/*****************************************************************************/
/* Status codes                                                              */
/*****************************************************************************/
#define MAX_URI_LEN 256

#define HTTPSERVER_API_ID         0UL /*!< @brief ID for a HTTPSERVER API. */

/*! @brief Success status for HTTPSERVER. */
#define HTTPSERVER_API_STATUS_OK                       0x00000000

/*! @brief Failure status for HTTPSERVER. */
#define HTTPSERVER_API_STATUS_FAILURE                  0x00000002

/*! @brief Invalid parameters were provided */
#define HTTPSERVER_API_STATUS_INVALID_PARAMETER        0x00000004

/*! @brief The item was not found */
#define HTTPSERVER_API_STATUS_ITEM_NOT_FOUND           0x00000008

/*! @brief Item already exists */
#define HTTPSERVER_API_STATUS_ALREADY_EXIST            0x00000010

/*! @brief Cannot create listening socket. */
#define HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR      0x00000020

/*! @brief Library is not initialised. */
#define HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED      0x00000040



#define HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE ((HTTPSERVER_API_Connection_t)NULL)


/*!
 * @typedef #HTTPSERVER_API_Connection_t
 * @brief Connection type.
 */
typedef void * HTTPSERVER_API_Connection_t;


/*!
 * @typedef #HTTPSERVER_API_PBag_t
 * @brief Parameter bag type.
 */
typedef void * HTTPSERVER_API_PBag_t;


/*!
 * @typedef #HTTPSERVER_API_UserData_t
 * @brief  User Data type.
 */
typedef void * HTTPSERVER_API_UserData_t;


/*!
 * @brief Illegal value for HTTPSERVER PBAG.
 */
#define HTTPSERVER_API_PBAG_ILLEGAL_VALUE ((HTTPSERVER_API_PBag_t) (NULL))

/*!
 * @brief
 *        User Data type.
 */
typedef enum HTTPSERVER_API_CB_Status_tag
{
    HTTPSERVER_API_CB_STATUS_UNDEF = 0,         /*!< @brief Undef */
    HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,  /*!< @brief to client callback when a matching request is received */
    HTTPSERVER_API_CB_STATUS_RESPONSE_SENT,     /*!< @brief Call to client callback when the response to the request has been sent */
    HTTPSERVER_API_CB_STATUS_ERROR,             /*!< @brief Call to client callback when an error occured during the answer */
    HTTPSERVER_API_CB_STATUS_LAST               /*!< @brief Last */

} HTTPSERVER_API_CB_STATUS_t;

/*!
 * @brief
 *
 * @param[in] conn : a pointer to the current connection.
 * @param[in] cb_status : the status of the callback.
 * @param[in] user_data : a pointer to the user data
 *
 * @par Description:
 *  This callback is called when a request matches a registered pbag.
 *  The time spent in this callback must the minimum as it is a blocking
 *  call for the httpserver thread.
 *
 */

typedef void (*HTTPSERVER_API_Uri_CB_t)(HTTPSERVER_API_Connection_t conn,
                                        HTTPSERVER_API_CB_STATUS_t cb_status,
                                        HTTPSERVER_API_UserData_t user_data);

typedef struct _HTTPSERVER_PBag_t {
    char 			m_ipaddr[256] ; 
    int 			m_port ; 
    char 			m_uri[MAX_URI_LEN ] ; 
    void * 			m_user_data ; 
    HTTPSERVER_API_Uri_CB_t 	m_uri_cb; 
}HTTPSERVER_PBag_t; 




/*!
 * @brief
 *   Init the HTTPERVER API.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the library was successfully initiated,
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *          1 thread is created and is aimed to process all requests.
 *          Resources are allocated.
 *          If this API was already called once, do nothing.  
 *
 */

SYSTEM_STATUS HTTPSERVER_API_Init(void);


/*!
 * @brief
 *    Terminate the HTTPSERVER API.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the library was successfully destroyed,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Free resources and close the thread.
 *         If some connections remains, they are closed without waiting.
 *         If no call to #HTTPSERVER_API_Init was made before, do nothing.
 *
 */

SYSTEM_STATUS HTTPSERVER_API_Term(void);


/*!
 * @brief Create a parameter bag.
 *
 * @param[out] pbag : a parameter bag.
 * @retval #HTTPSERVER_API_STATUS_OK if the parameter bag was successfully created,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if the parameter was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise.
 *
 * @par Description:
 *         Allocate an empty pbag.
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag);


/*!
 * @brief Destroy a parameter bag.
 *
 * @param[in]  pbag : Parameter bag.
 * @retval #HTTPSERVER_API_STATUS_OK if the parameter bag was successfully destroyed,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if the parameter was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Free a pbag.
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag);


/*!
 * @brief Set the uri callback properties in a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 * @param[in] uri_callback : the function to call back.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with uri_callback parameter.
 *         MUST BE SET to be able to register the pbag.
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBag_t pbag,
						 HTTPSERVER_API_Uri_CB_t uri_callback);


/*!
 * @brief Set the uri callback properties in a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 * @param[in] user_data : a pointer to some user_data or NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with cb data parameter.
 *         Optional.
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBag_t pbag,
						      HTTPSERVER_API_UserData_t user_data);


/*!
 * @brief Set the uri callback properties in a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 * @param[in] uri : an array of size <= HTTPSERVER_URI_MAX_SIZE,
 *            containing an utf-8 encoded, non-escaped and null-terminated string that contains the uri to register to.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with uri parameter.
 *         MUST BE SET to be able to register the pbag.
 *
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBag_t pbag,
					       char * uri);


/*!
 * @brief Set the uri callback properties in a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 * @param[in] ipaddr : an array of size IN_ADDRSTRLEN (or IN6_ADDRSSTRLEN in case IPv6 is used), containing an utf-8 encoded and null-terminated string
 *            that is the ip address to register to. (ipv4 or ipv6).
 *            The format of this string is xx.xx.xx.xx (or xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx in case Ipv6 is used).
 *            This string can be obtained well formated by calling the inet_ntop() function.
 *            If no address is specified, all valid IP address are set.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with IP address parameter.
 *         Optional.
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag,
						  char * ipaddr);


/*!
 * @brief Set the uri callback properties in a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 * @param[in] port : the port number in host byte order.
 *            If no port is specified, a default port will be set (http : 80, https : 443).
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with port parameter.
 *         MUST BE SET to be able to register the pbag.
 *
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag,
						uint16_t port);



/*!
 * @brief
 *     Register to a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_ALREADY_EXIST if a pbag with the same triplet (uri, IP addr, port) is already registered,
 * @retval #HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR if a matching listening socket cannot be created,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      The client has the possibility to register to a parameter bag that contains {uri, IP address, port, ...}.
 *      When a request matching this parameter bag is detected by the server,
 *      the API Client callback registered is called.
 *      If the client registers to a set {IP:port} that the server is not listening to,
 *      the server will start listening to this set.
 *
 */

SYSTEM_STATUS  HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag);


/*!
 * @brief
 *    Unregister a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if the parameter was not valid,
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the pbag to unregister was not found,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR if a matching listening socket cannot be destroyed,
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      The client has the possibility to unregister to a parameter bag.
 *      If the client was not registered to this parameter bag, do nothing.
 *      A client should unregister all its registered parameter bags before destroying its session.
 *      If a client unregister a pbag and if it was the last one to use the set (IP addr:port),
 *      the matching listening socket will be closed.
 */

SYSTEM_STATUS HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBag_t pbag);


/*!
 * @brief
 *     Get the socket fd of the current connection, and thus give the management of the socket to the API Client.
 *
 * @param[in] conn : a pointer to the connection got from the callback.
 * @param[out] socketfd : a pointer to the socket fd
 *
 * @retval #HTTPSERVER_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_STATUS_FAILURE otherwise
 *
 * @par Description:
 *  In the case the client has registered a uri callback, when the callback is called, the client has the possibility to get
 *  the requesting socket file descriptor. In this case, the client is, from this moment, in charge of this socket,
 *  this implies answering the distant client and closing the socket through HTTPSERVER_API_Close_Socket once finished with it.
 *  This API must be called only during the callback call.
 */

SYSTEM_STATUS HTTPSERVER_API_Get_Socket(HTTPSERVER_API_Connection_t conn,
					int * socketfd);


/*!
 * @brief
 *     The API client gives back the management of the connection so HTTPSERVER can close it.
 *
 * @param[in] conn : a pointer to the connection got from the callback.
 *
 * @retval #HTTPSERVER_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_STATUS_FAILURE otherwise
 *
 * @par Description:
 *  The client should only call this API after a call to #HTTPSERVER_API_Get_Socket_Management
 *  has been made for this connection.
 *  The only option for this connection is to be closed as the API client may have done several requests
 *  and answers on this connection.
 *
 */

SYSTEM_STATUS HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn);



/*!
 * @brief
 *     Get the header value from the header name.
 *
 * @param[in] conn : a pointer to the connection got from callback.
 * @param[in] header_name : a pointer to the header_name buffer utf-8 encoded
 *            and null-terminated allocated by client.
 * @param[out] header_value : a pointer to the header_value.
 * @param[out] header_value_len : a pointer to the length of the header_value.
 *
 * @retval #HTTPSERVER_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the header does not exist in the list.
 * @retval #HTTPSERVER_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get the header value from the header name.
 *      This API must be called in the API client context and before any call to #HTTPSERVER_API_SendBody().
 */

SYSTEM_STATUS HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_Connection_t conn,
					    char * header_name,
					    char ** header_value,
					    size_t * header_value_len);


SYSTEM_STATUS HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn);
/*!
 * @brief
 *     Get the requested uri without the query.
 *
 * @param[in] conn : a pointer to the connection got from callback.
 * @param[out] uri : a pointer to the uri buffer allocated by client.
 *                          This will be filled as a null-terminated string containing the requested uri with the format. (scheme://(hostname)(path))
 * @param[in] uri_len : a pointer to the length of the uri buffer.
 *
 * @retval #HTTPSERVER_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the destination address was not found.
 * @retval #HTTPSERVER_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Pass a buffer to get the requested uri, utf-8 encoded and null-terminated.
 *      This API can be called twice to get the size to allocate. The first call with uri field set to NULL.
 *      This API must be called in the API client context and before any call to #HTTPSERVER_API_SendBody().
 */
SYSTEM_STATUS HTTPSERVER_API_GetUri(HTTPSERVER_API_Connection_t conn,
                                    char * uri,
                                    size_t * uri_len);
SYSTEM_STATUS HTTPSERVER_API_GetPath(HTTPSERVER_API_Connection_t conn,
                      char ** path,
                      size_t * path_len);

SYSTEM_STATUS HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_Connection_t conn,
                            char   *dst_ipaddr,
                            size_t dst_ipaddr_len);

SYSTEM_STATUS SCM_GetStreamingPath(SYSTEMSTRING_Handle *str_path);

SYSTEM_STATUS HTTPSERVER_API_SendBody(HTTPSERVER_API_Connection_t conn,
    uint8_t * body,
    size_t body_len,
    uint32_t http_status);

#endif /* HTTPSERVER_SERVER_SIMULATOR_H*/

