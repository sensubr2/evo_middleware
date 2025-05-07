/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SSM_UPNP_EXCEPTION_H
#define SSM_UPNP_EXCEPTION_H

/* FUSION profiles using SSM_UPNP will all define FUSION_HOME_NETWORK_SUPPORTED
 * All fusion builds of SSM_UPNP should use SYSTEMCOMMON\system_exception.h
 */
#ifdef FUSION_HOME_NETWORK_SUPPORTED
#define USE_SYSTEM_EXCEPTION
#endif

#ifdef USE_SYSTEM_EXCEPTION

  #include "system_exception.h"

#else /* USE_SYSTEM_EXCEPTION */

  #ifdef SYSTEM_EXCEPTION_H_

    #error system_exception.h included but USE_SYSTEM_EXCEPTION not defined

  #else /* SYSTEM_EXCEPTION_H_ */

    /* If there is no system_exception.h define the exceptions used by SSM_UPNP here */

    /** @brief System exception types */
    typedef enum SYSTEM_EXCEPTIONS_TYPE_TAG
    {
        SYSTEM_EXCEPTION_TYPE_UNDEF = 0,

        SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DESC = 190,                   /*!< @brief A description document passed to UPNP is invalid. */
        SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_URL,                          /*!< @brief A URL passed to UPNP is invalid. */
        SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SID,                          /*!< @brief A service ID passed to UPNP is invalid. */
        SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DEVICE,                       /*!< @brief A device ID passed to UPNP is invalid. */
        SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SERVICE,                      /*!< @brief The device ID/service ID pair does not refer to a valid service. */
        SYSTEM_EXCEPTION_TYPE_UPNP_BAD_RESPONSE,                         /*!< @brief The response received from the remote side of a connection is not correct for the protocol. */
        SYSTEM_EXCEPTION_TYPE_UPNP_BAD_HTTPMSG,                          /*!< @brief recieved message contains invalid message headers. */
        SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INTERFACE,                    /*!< @brief The interface provided is unknown or does not have a valid IPv4 or IPv6 address configured. */
        SYSTEM_EXCEPTION_TYPE_UPNP_NETWORK_ERROR,                        /*!< @brief Network problem has occured. */
        SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT,                             /*!< @brief operation has timed out. */
        SYSTEM_EXCEPTION_TYPE_UPNP_CANCELED,                             /*!< @brief operation has been canceled. */
        SYSTEM_EXCEPTION_TYPE_UPNP_EVENT_PROTOCOL,                       /*!< @brief An event protocol error has occured. */
        SYSTEM_EXCEPTION_TYPE_UPNP_SUBSCRIBE_UNACCEPTED,                 /*!< @brief A subscription request was rejected from the remote side. */
        SYSTEM_EXCEPTION_TYPE_UPNP_UNSUBSCRIBE_UNACCEPTED,               /*!< @brief An unsubscribe request was rejected from the remote side. */
        SYSTEM_EXCEPTION_TYPE_UPNP_NOTIFY_UNACCEPTED,                    /*!< @brief The remote host did not accept the notify sent from the local device. */
        SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR,                       /*!< @brief Generic error code for UPNP library internal conditions. */
        SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_401_INVALID_ACTION,              /*!< @brief A SOAP 401 Invalid action response has been recieved. */
        SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_402_INVALID_ARGS,                /*!< @brief A SOAP 402 Invalid arguments response has been recieved. */
        SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_403_OUT_OF_SYNC,                 /*!< @brief A SOAP 403 out of sync response has been recieved. */
        SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_404_INVALID_VAR,                 /*!< @brief A SOAP 404 Invalid variable response has been recieved. */
        SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_501_ACTION_FAILED,               /*!< @brief A SOAP 501 action failed response has been recieved. */
    } SYSTEM_EXCEPTION_Type;

  #endif /* SYSTEM_EXCEPTION_H_ */

#endif /* USE_SYSTEM_EXCEPTION */

#endif /* SSM_UPNP_EXCEPTION_H */

