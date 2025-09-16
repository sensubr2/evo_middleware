/*****************************************************************************\
  Copyright (C) 2013  : Cisco Video Technologies Israel Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Cisco Video Technologies Israel Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Type definitions for transcoding related notifications and APIs to CORE 

  ===========================================================================

\*****************************************************************************/


#ifndef MS_MOR_TRANSCODING_
#define MS_MOR_TRANSCODING_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "httpserver_api.h"

/*===========================================================================*/
/* network API for horizontal client (Transcoding). */
/*
 * @brief Callback definition, MS notifies. 
 * @pre MS_RegisterNetworkClientListener was called.
 * connection - connection handle that was identifies the connection with HTTPSERVER. Passed to MS by the HTTPSERVER when a new client sends a HTTP request.
 * cookie - Identifies a HTTP request in MS's queue of client requests.
 * @temporal synchronous, immediate
 */
/*===========================================================================*/
typedef void (*MS_NETWORK_CLIENT_LISTENER)(HTTPSERVER_API_Connection_t connection, void * cookie);

/*===========================================================================*/
/**  @brief  Registers a function of type MS_NETWORK_CLIENT_LISTENER.

  @param[in]  listener :See MS_NETWORK_CLIENT_LISTENER

*/

PUBFUNC MS_STATUS MS_RegisterNetworkClientListener(MS_NETWORK_CLIENT_LISTENER listener);
/*===========================================================================*/
/**  @brief  For notifying Error to MS before media connection is created. 
     MS will send a HTTP response that correspnds to the status 
     close the socket with the HTTPSERVER and then remove client request's the queue of requests inside MS.

  @param[in]  cookie - Identifies a HTTP request in MS's queue of client requests.
  @param[in]  status - status of type MS_STATUS which will be converted to a HTTP response status by MS.

*/
PUBFUNC MS_STATUS MS_NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS  status);
/*===========================================================================*/
/**  @brief  For notifying Error to MS after media connection is created.
     If a response has not been sent already, MS will send a HTTP response that correspnds to the status 
     close the socket with the HTTPSERVER and then remove client request's the queue of requests inside MS.

  @param[in]  xcon - the xconnection for which the error has occured.
  @param[in]  status - status of type MS_STATUS which will be converted to a HTTP response status by MS.

*/

/**/
PUBFUNC MS_STATUS MS_NotifyNetworkClientConnectionStatus(XCONNECTION xcon, MS_STATUS  status);

#endif /* MS_MOR_TRANSCODING_ */
