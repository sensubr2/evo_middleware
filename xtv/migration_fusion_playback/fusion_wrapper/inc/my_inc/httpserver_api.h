/*
Copyright (c) NDS Limited Limited 2005-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#ifndef HTTPSERVER_API_H
#define HTTPSERVER_API_H

#include "system_common.h"
#include "httpserver.h"
#include "httpserver_types.h"
#include <stdbool.h>

/*****************************************************************************/
/** @addtogroup HTTPSERVER_API
 *  @{
 */

/**
   @par Example Code
   @par
   In this example a simple client request use case using a callback.
   @code

   void uri_callback(HTTPSERVER_API_Connection_t connection,
                     HTTPSERVER_API_CB_STATUS_t cb_status,
                     HTTPSERVER_API_UserData_t user_data)
   {
       //ITC call to API client thread.
   }

   SYSTEM_STATUS status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * user_data = "userdata";
   char * uri = "uri";
   char * ipaddr = "xx.xx.xx.xx";  //for ipv4 for instance.
   uint16_t port = PORTNUMBER;
   HTTPSERVER_API_Connection_t connection = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
   const char * header_name = "header_name";
   const char * header_value = "header_value";
   const uint8_t * buffer = "buffer_to_send";

   // Initialise the library
   status = HTTPSERVER_API_Init();
   // Check that status is ok

   // Create pbag.
   status = HTTPSERVER_API_PBAG_Create(&pbag);
   // Check that status is ok

   // Fill pbag.
   status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                               uri_callback);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag,
                                                   (HTTPSERVER_API_UserData_t)user_data);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                             uri);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                ipaddr);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                              PORTNUMBER);
   // Check that status is ok

   // Register pbag
   status = HTTPSERVER_API_Register_Uri_CB(pbag);
   // Check that status is ok

   // Wait for HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED event.

   // A remote client send a request with the uri,
   // IP addr, port that match the registered pbag.
   // The client callback is called with HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED event.
   // API Client sends ITC to its thread,
   // and leaves the callback.

   // add the special header.
   status = HTTPSERVER_API_Add_Response_Header(connection,
                                               header_name,
                                               header_value);
   // Check that status is ok

   // After having gathered data to send to the remote client :
   status = HTTPSERVER_API_SendBody(connection,
                                    buffer,
                                    BUFFERLEN);
   // Check that status is ok

   // Wait for  event HTTPSERVER_API_CB_STATUS_RESPONSE_SENT.

   // The registered callback is called with HTTPSERVER_API_CB_STATUS_RESPONSE_SENT event,
   // once the data have been sent.

   // Free the data buffer.

   // Unregister the pbag
   status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
   // Check that status is ok

   // Destroy the pbag
   status = HTTPSERVER_API_PBAG_Destroy(pbag);
   // Check that status is ok

   // Terminate the HTTPSERVER API.
   status = HTTPSERVER_API_Term();
   // Check that status is ok

   @endcode


   @par
   In this example the API client get the socket management.
   @code

   void uri_callback(HTTPSERVER_API_Connection_t connection,
                     HTTPSERVER_API_CB_STATUS_t cb_status,
                     HTTPSERVER_API_CB_Acknowledge_t cb_ack,
                     HTTPSERVER_API_UserData_t user_data)
   {
       int socketfd = -1;

       // Get socket management.
       status = HTTPSERVER_API_Get_Socket(connection,
                                          &socketfd);
       // Check that status is ok.

       //ITC call to API client thread.
   }

   SYSTEM_STATUS status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * user_data = "userdata";
   char * uri = "uri";
   char * ipaddr = "xx.xx.xx.xx";  //for ipv4 for instance.
   uint16_t port = PORTNUMBER;
   HTTPSERVER_API_Connection_t connection = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;

   // Initialise the library
   status = HTTPSERVER_API_Init();
   // Check that status is ok

   // Create pbag.
   status = HTTPSERVER_API_PBAG_Create(&pbag);
   // Check that status is ok

   // Fill pbag.
   status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                               uri_callback);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag,
                                                   (HTTPSERVER_API_UserData_t)user_data);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                             uri);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                ipaddr);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                              PORTNUMBER);
   // Check that status is ok

   // Register pbag
   status = HTTPSERVER_API_Register_Uri_CB(pbag);
   // Check that status is ok

   // Wait for HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED event.

   // A remote client send a request with the uri,
   // IP addr, port that match the registered pbag.
   // The client callback is called with HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED event.
   // API Client sends ITC to its thread ,
   // and leaves the callback.

   // Do some operations on the socket

   // Return the socket to be closed to httpserver.
   status = HTTPSERVER_API_Close_Socket(connection);
   // Check that status is ok

   // Unregister the pbag
   status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
   // Check that status is ok

   // Destroy the pbag
   status = HTTPSERVER_API_PBAG_Destroy(pbag);
   // Check that status is ok

   // Terminate the HTTPSERVER API.
   status = HTTPSERVER_API_Term();
   // Check that status is ok

   @endcode


   @par Example Code
   @par
   In this example a simple client request use case using an alias.
   @code

   SYSTEM_STATUS status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * ipaddr = "xx.xx.xx.xx";  //for ipv4 for instance.
   char * alias = "/alias"
   char * path_to_alias = "/files/subfolder"
   uint16_t port = PORTNUMBER;

   // Initialise the library
   status = HTTPSERVER_API_Init();
   // Check that status is ok

   // Create pbag.
   status = HTTPSERVER_API_PBAG_Create(&pbag);
   // Check that status is ok

   // Fill pbag.
   status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                               alias);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                       path_to_alias);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                ipaddr);
   // Check that status is ok

   status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                              PORTNUMBER);
   // Check that status is ok

   // Register pbag
   status = HTTPSERVER_API_Register_Uri_CB(pbag);
   // Check that status is ok

   //The server will try to access the resource and
   // will send it by itself to the remote client if it finds it.
   // Otherwise, it will send a 404 Not found response.

   //The Pbag should remain registered as long as the API client wants
   // the resource to be available for a remote client.

   // Unregister the pbag
   status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
   // Check that status is ok

   // Destroy the pbag
   status = HTTPSERVER_API_PBAG_Destroy(pbag);
   // Check that status is ok

   // Terminate the HTTPSERVER API.
   status = HTTPSERVER_API_Term();
   // Check that status is ok

   @endcode
 */
/*****************************************************************************/


/*****************************************************************************/
/* Status codes                                                              */
/*****************************************************************************/

#define HTTPSERVER_API_ID         0UL /*!< @brief ID for a HTTPSERVER API. */

/*! @brief Success status for HTTPSERVER. */
#define HTTPSERVER_API_STATUS_OK                       (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_NONE,    0))

/*!
 * @brief Status OK
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
#define HTTPSERVER_STATUS_OK         HTTPSERVER_API_STATUS_OK

/*! @brief Failure status for HTTPSERVER. */
#define HTTPSERVER_API_STATUS_FAILURE                  (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    1))

/*!
 * @brief Status OK
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
#define HTTPSERVER_STATUS_FAILURE  HTTPSERVER_API_STATUS_FAILURE

/*! @brief Invalid parameters were provided */
#define HTTPSERVER_API_STATUS_INVALID_PARAMETER        (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    2))

/*! @brief Not enough memory */
#define HTTPSERVER_API_STATUS_NOT_ENOUGH_MEMORY        (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    3))

/*! @brief The max number of registered callbacks has been reached. */
#define HTTPSERVER_API_STATUS_TOO_MANY_CB              (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    4))

/*! @brief The item was not found */
#define HTTPSERVER_API_STATUS_ITEM_NOT_FOUND           (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    5))

/*! @brief Item already exists */
#define HTTPSERVER_API_STATUS_ALREADY_EXIST            (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    6))

/*! @brief Cannot create listening socket. */
#define HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR      (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_SEVERE,    7))

/*! @brief Library is not initialised. */
#define HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED      (SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, HTTPSERVER_API_ID, SEVERITY_FATAL,    8))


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

SYSTEM_STATUS
HTTPSERVER_API_Init(void);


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

SYSTEM_STATUS
HTTPSERVER_API_Term(void);


/*!
 * @brief Create a parameter bag.
 *
 * @param[out] pbag : a parameter bag. Cannot be NULL.
 * @retval #HTTPSERVER_API_STATUS_OK if the parameter bag was successfully created,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if the parameter was not valid,
 * @retval #HTTPSERVER_API_STATUS_NOT_ENOUGH_MEMORY if there is no more memory to create a pbag,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise.
 *
 * @par Description:
 *         Allocate an empty pbag.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag);


/*!
 * @brief Destroy a parameter bag.
 *
 * @param[in]  pbag : Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @retval #HTTPSERVER_API_STATUS_OK if the parameter bag was successfully destroyed,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if the parameter was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Free a pbag.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag);


/*!
 * @brief Set the uri callback property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] uri_callback : the function to call back. Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with uri_callback parameter.
 *
 *         MUST BE SET to be able to register the pbag.
 *
 *         If not set, an alias must have been set.
 *         Both alias and CB can be set.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBag_t pbag,
                                   HTTPSERVER_API_Uri_CB_t uri_callback);


/*!
 * @brief Set the uri callback userdata property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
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

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBag_t pbag,
                                        HTTPSERVER_API_UserData_t user_data);


/*!
 * @brief Set the uri property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] uri : an array of size <= HTTPSERVER_URI_MAX_SIZE,
 *            containing an utf-8 encoded, non-escaped and null-terminated string that contains the uri to register to.
 *            A general uri pattern is as follow : "[scheme]://[authority][path]?[query]#[fragment]".
 *            Only the part "[path]" should be passed as parameter here.
 *            Cannot be NULL.
 *            Cannot be ""
 *            Cannot be " "
 *            Cannot be ".."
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

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBag_t pbag,
                                 char * uri);


/*!
 * @brief Set the IP address property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] ipaddr : an array of size INET_ADDRSTRLEN (or INET6_ADDRSSTRLEN in case IPv6 is used), containing an utf-8 encoded and null-terminated string
 *            that is the ip address to register to. (ipv4 or ipv6).
 *            The format of this string is xx.xx.xx.xx (or xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx in case Ipv6 is used). Lower case should be used.
 *            This string can be obtained well formated by calling the inet_ntop() function.
 *            Cannot be NULL.
 *            Cannot be ""
 *            Cannot be a name.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with IP address parameter.
 *         MUST BE SET to be able to register the pbag.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag,
                                    char * ipaddr);


/*!
 * @brief Set the port property in a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] port : the port number in host byte order.
 *            If no port is specified, a default port will be set (http : 80, https : 443).
 *            Cannot be equal to 0.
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

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag,
                                  uint16_t port);


/*!
 * @brief Set the ssl property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] isSSL : a boolean to specify that the socket to listen to should be ssl or not.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with SSL parameter.
 *         Optional.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Ssl(HTTPSERVER_API_PBag_t pbag,
                                 bool isSSL);

/*!
* @brief Set the SND-BUF size property in a parameter bag.
*
* @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
* @param[in] size : the size to be configured using setsockopt before listen. The override is  used  only for AV Sockets.
*            If no size is specified, a default kernel configured size will be used without using setsockopt
*            Cannot be equal to 0.
*
* @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
* @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
* @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
* @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
*
* @par Description:
*         Fill a pbag with size parameter.
*         Optional , only AV sockets where the SND-BUF data is more to be able to register the pbag.
 *        The SND_BUF value will hae no impact for already listening sockets
*
*/

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_SndBufSize(HTTPSERVER_API_PBag_t pbag,
                                  uint32_t size);



/*!
 * @brief Set the realm property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] realm :  A string utf-8 encoded and null-terminated
 *                     that contains the realm value for digest authentification.
 *                     Cannot be NULL.
 *                     Cannot be ""
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with SSL parameter.
 *         Optional.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Realm(HTTPSERVER_API_PBag_t pbag,
                                   char * realm);


/*!
 * @brief Set the username property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] user :  A string utf-8 encoded and null-terminated
 *                     that contains the user name for authentification.
 *                     Cannot be NULL.
 *                     Cannot be ""
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with user parameter.
 *         Optional.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_User(HTTPSERVER_API_PBag_t pbag,
                                  char * user);


/*!
 * @brief Set the password property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] passwd :  A string utf-8 encoded and null-terminated
 *                     that contains the passwd for authentification.
 *                     Cannot be NULL.
 *                     Cannot be ""
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with password parameter.
 *         Optional.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Passwd(HTTPSERVER_API_PBag_t pbag,
                                    char * passwd);


/*!
 * @brief Set the alias property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have the value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 * @param[in] alias :  A string utf-8 encoded and null-terminated
 *                     that contains the alias string. No "", no "..", no "*".
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with an alias parameter.
 *         The alias is a part of the path that will be changed to path to alias.
 *
 *         i.e. http://IP:Port/test/alias/image.jpg would become http://IP:Port/test/path_to_alias/image.jpg
 *
 *         MUST BE SET to be able to register the pbag.
 *         If no alias is set, a uri callback should be set.
 *         Both alias and CB can be set.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Alias(HTTPSERVER_API_PBag_t pbag,
                                   char * alias);


/*!
 * @brief Set the path to alias property of a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag.
 * @param[in] path_to_alias :  A string utf-8 encoded and null-terminated
 *                             that contains the path to alias string. No "", no "..", no "*".
 *
 * @retval #HTTPSERVER_API_STATUS_OK if the property was successfully set,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *         Fill a pbag with a path to path_to_alias parameter.
 *         The path to alias is what will replace the alias in the uri.
 *         i.e. http://IP:Port/test/alias/image.jpg would become http://IP:Port/test/path_to_alias/image.jpg
 *
 *         MUST BE SET if an alias was set.
 */

SYSTEM_STATUS
HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(HTTPSERVER_API_PBag_t pbag,
                                           char * path_to_alias);

/*!
 * @brief
 *     Register to a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have the value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_ALREADY_EXIST if a pbag with the same triplet (uri, IP addr, port) is already registered,
 * @retval #HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR if a matching listening socket cannot be created,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_TOO_MANY_CB if too many pbags have been registered.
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

SYSTEM_STATUS
HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag);


/*!
 * @brief
 *    Unregister a parameter bag.
 *
 * @param[in] pbag  :  Parameter bag. Cannot have the value #HTTPSERVER_API_PBAG_ILLEGAL_VALUE.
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

SYSTEM_STATUS
HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBag_t pbag);


/*!
 * @brief
 *     Get the socket fd of the current connection, and thus give the management of the socket to the API Client.
 *
 * @param[in] conn : a pointer to the connection got from the callback. Cannot have the value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] socketfd : a pointer to the socket fd. Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *  In the case the client has registered a uri callback, when the callback is called, the client has the possibility to get
 *  the requesting socket file descriptor. In this case, the client is, from this moment, in charge of this socket,
 *  this implies answering the distant client and closing the socket through HTTPSERVER_API_Close_Socket once finished with it.
 *  This API must be called only during the callback call.
 *  The returned socket fd is always NON-BLOCKING.
 */

SYSTEM_STATUS 
HTTPSERVER_API_Get_Socket(HTTPSERVER_API_Connection_t conn,
                          int * socketfd);


/*!
 * @brief
 *     The API client gives back the management of the connection so HTTPSERVER can close it.
 *
 * @param[in] conn : a pointer to the connection got from the callback. Cannot have the value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *  The client should only call this API after a call to #HTTPSERVER_API_Get_Socket
 *  has been made for this connection.
 *  The only option for this connection is to be closed as the API client may have done several requests
 *  and answers on this connection.
 *  The socket is always NON-BLOCKING and MUST be NON-BLOCKING when this API is called.
 *
 */

SYSTEM_STATUS
HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn);


/*!
 * @brief
 *     The API client gives back the management of the connection.
 *
 * @param[in] conn : a pointer to the connection got from the callback. Cannot have the value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *  The client should only call this API after a call to #HTTPSERVER_API_Get_Socket
 *  has been made for this connection.
 *  The only option for this connection is to be closed as the API client may have done several requests
 *  and answers on this connection.
 *  The socket is always NON-BLOCKING and MUST be NON-BLOCKING when this API is called.
 *
 */
 
SYSTEM_STATUS
HTTPSERVER_API_Return_Socket(HTTPSERVER_API_Connection_t conn);

/*!
 * @brief
 *    Add an extra header to the response.
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have the value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[in] header_name : pointer to header name null-terminated and utf-8 encoded.
 *            Pointer must remain valid till the client is notified that the response has been sent. Cannot be NULL.
 * @param[in] header_value : pointer to header value null-terminated and utf-8 encoded.
 *            Pointer must remain valid till the client is notified that the response has been sent. Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *  Add an extra header to the response.
 *
 */

SYSTEM_STATUS
HTTPSERVER_API_Add_Custom_Header(HTTPSERVER_API_Connection_t conn,
                                 char * header_name,
                                 char * header_value);


/*!
 * @brief
 *     Pass the buffer to be sent.
 *
 * @param[in] conn : a pointer to the connection. Cannot have the value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[in] body : a pointer to the body to be sent.
 *            This buffer should be valid till the API client is notified that the response has been sent.
 * @param[in] body_len : the length of the body.
 * @param[in] http_status : the http status to return.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Pass the body to be sent to the distant client.
 *      This is a non-blocking API.
 *      The client will be notified when the response has been sent through the cb he registered.
 *
 */

SYSTEM_STATUS 
HTTPSERVER_API_SendBody(HTTPSERVER_API_Connection_t conn,
                        uint8_t * body,
                        size_t body_len,
                        uint32_t http_status);


/*!
 * @brief
 *     Get the method of the request.
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] method : a pointer to the method buffer allocated by client. Cannot be NULL.
 * @param[in] method_len : the length of the method buffer (including the '\0'). Cannot be equal to 0.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Pass a buffer to get the method requested utf-8 encoded and null-terminated. (GET, POST, HEAD, ...)
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      This API must be called in the API client context.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetMethod(HTTPSERVER_API_Connection_t conn,
                         char * method,
                         size_t method_len);

/*!
 * @brief
 *     Get the header number idx.
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[in] idx : the number of the header in the header list. Cannot be inferior to 0.
 * @param[out] header_name : a pointer to the matching header_name buffer. Cannot be NULL.
 * @param[out] header_name_len : a pointer to the length of the header_name buffer (including the '\0'). Cannot be NULL.
 * @param[out] header_value : a pointer to the matching header_value buffer. Cannot be NULL.
 * @param[out] header_value_len : a pointer to the length of the header_value buffer (including the '\0'). Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the header number does not exist in the list.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get pointers to the header name and value matching the entry number idx.
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      This API must be called in the API client context.
 *      The header name and value are allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetHeaderById(HTTPSERVER_API_Connection_t conn,
                             int idx,
                             char ** header_name,
                             size_t * header_name_len,
                             char ** header_value,
                             size_t * header_value_len);


/*!
 * @brief
 *     Get the header value from the header name.
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[in] header_name : a pointer to the header_name buffer utf-8 encoded
 *            and null-terminated allocated by client. Cannot be NULL.
 * @param[out] header_value : a pointer to the header_value. Cannot be NULL.
 * @param[out] header_value_len : a pointer to the length of the header_value (including the '\0'). Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the header does not exist in the list.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get the header value from the header name.
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      This API must be called in the API client context.
 *      The header value is allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_Connection_t conn,
                              char * header_name,
                              char ** header_value,
                              size_t * header_value_len);

/*!
 * @brief
 *     Get the post payload.
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] payload : a pointer to the payload buffer. Cannot be NULL.
 * @param[out] payload_len : a pointer to the header_value (including the '\0'). Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the payload was not found.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get a pointer to the payload.
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      This API must be called in the API client context.
 *      This API provides post payload if the payload is less the 64 * 1024 Bytes.
 *      Otherwise, NULL pointer and size equal to 0 will be returned.
 *      The payload is allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetPostPayload(HTTPSERVER_API_Connection_t conn,
                              char ** payload,
                              size_t * payload_len);

/*!
 * @brief
 *     Get the query string.
 *     (scheme://(authority)(path)?(query)#(fragment)
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] query : a pointer to the query. Cannot be NULL.
 * @param[out] query_len : a pointer to the query length (including the '\0'). Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the query was not found.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get a pointer to the query string.
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      This API must be called in the API client context.
 *      The query is allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetQuery(HTTPSERVER_API_Connection_t conn,
                        char ** query,
                        size_t * query_len);

/*!
 * @brief
 *     Get the path string.
 *     (scheme://(authority)(path)?(query)#(fragment)
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] path : a pointer to the path. Cannot be NULL.
 * @param[out] path_len : a pointer to the path length (including the '\0'). Cannot be NULL.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the path was not found.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get a pointer to the path string.
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      This API must be called in the API client context.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      The path is the path as received by the server before any possible modifications (alias, ...).
 *      The path is allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetPath(HTTPSERVER_API_Connection_t conn,
                       char ** path,
                       size_t * path_len);

/*!
 * @brief
 *     Get the raw path string.
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] path : a pointer to the path. Cannot be NULL.
 * @param[out] path_len : a pointer to the path length (including the '\0'). Cannot be NULL.
 *
 * @retval #HTTPSERVER_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the path was not found.
 * @retval #HTTPSERVER_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get a pointer to the raw path string.
 *      This function is available not before an API client callback has been called following the reception of a request
 *      and not after the API Client sent the response using #HTTPSERVER_API_SendBody().
 *      If no callback is called, this function should not be called.
 *      This API must be called in the API client context.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      The path is the path as received by the server before any possible modifications (alias, ...).
 *      The path is allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetRawPath(HTTPSERVER_API_Connection_t conn,
                                        char ** path,
                                        size_t * path_len);

/*!
 * @brief
 *     Get the destination IP address
 *
 * @param[in] conn : a pointer to the connection got from callback. Cannot have value #HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE.
 * @param[out] dst_ipaddr : a pointer to the dst_ipaddr buffer allocated by client.
 *                          This will be filled as a null-terminated string containing Ip address in presentation format. (To support both Ipv4 and Ipv6.)
 *                          Cannot be NULL.
 * @param[in] dst_ipaddr_len : the length of the dst_ipaddr buffer.
 *                             Length must be at least INET_ADDRSTRLEN + 1 in case Ipv6 is not used at all.
 *                             Length must be at least INET6_ADDRSTRLEN + 1 in case Ipv6 is used.
 *                             Cannot be equal to 0.
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the destination address was not found.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Pass a buffer to get the Ip destination address, utf-8 encoded and null-terminated.
 *      (i.e. "xxx.xxx.xxx.xxx" (ipv4) or "xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx" (ipv6))
 *      This API must be called in the API client context and before any call to #HTTPSERVER_API_SendBody().
 */

SYSTEM_STATUS
HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_Connection_t conn,
                             char * dst_ipaddr,
                             size_t dst_ipaddr_len);

/*!
 * @brief
 *     Get the SERVER DOC ROOT
 *
 * @param[out] doc_root : a pointer to doc_root. Cannot be NULL.
 * @param[out] doc_root_len : length of doc_root
 *
 * @retval #HTTPSERVER_API_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if SERVER DOC ROOT was not found.
 * @retval #HTTPSERVER_API_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Get a pointer to the DOC ROOT string.
 *      This API must be called in the API client context.
 *      This API must be called after HTTPSERVER_API_Init.
 *      The data pointed by the returned pointer must not be modified and only be copied.
 *      The doc_root is the DOC ROOT as read from HTTPSERVER config file.
 *      The doc_root is allocated in the HTTPSERVER pool and its life-cycle is managed by HTTPSERVER.
 */

SYSTEM_STATUS
HTTPSERVER_API_GetDocRoot(char **doc_root, size_t *doc_root_len);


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

/** @} */
#endif /* HTTPSERVER_API_H */

