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

#ifndef HTTPSERVER_TYPES_H
#define HTTPSERVER_TYPES_H

/** @addtogroup HTTPSERVER_API
  *  @{
  */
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
 * @brief Illegal value for HTTPSERVER Connection.
 */
#define HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE ((HTTPSERVER_API_Connection_t) (NULL))


/*!
 * @brief Illegal value for HTTPSERVER PBAG.
 */
#define HTTPSERVER_API_PBAG_ILLEGAL_VALUE ((HTTPSERVER_API_PBag_t) (NULL))


/*!
 * @brief Illegal value for HTTPSERVER USERDATA.
 */
#define HTTPSERVER_API_USERDATA_ILLEGAL_VALUE ((HTTPSERVER_API_UserData_t) (NULL))


/*!
 * @brief Max size in bytes for uri passed as args in httpserver API.
 */
#define HTTPSERVER_URI_MAX_SIZE   1024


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

/** @} */
#endif /* HTTPSERVER_TYPES_H */
