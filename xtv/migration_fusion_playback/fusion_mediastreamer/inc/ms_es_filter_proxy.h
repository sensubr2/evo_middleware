/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/**
 * 
 * @file   ms_es_filter_proxy.h
 * @author Moshitch
 * @date   Wed Apr 25 12:57:14 2007
 * 
 * @brief  Defines the interface for controlling the elementary filters.
 *         The implementation of this interface is project dependant.
 * 
 * 
 */


/* NOTE : Use the function as MS_ES_FILTER_PROXY_* and not the internal form ES_FILTER_PROXY_*, in order to pass through the macros of IOCTL_DEBUG */

#ifndef MS_ES_FILTER_PROXY_H
#define MS_ES_FILTER_PROXY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "ioctl_debug.h"
#include "ms_port.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Starts the video ES filter for the given connection
  *
  *  @param[in] connection Id of the connection on which the video ES filter
  *                        should be started
  *
  *  @return 0 on success, -1 on error.
  */
/*===========================================================================*/
int ES_FILTER_PROXY_StartVideo(XCONNECTION connection);


/*===========================================================================*/
/**  @brief Stops the video ES filter for the given connection
  *
  *  @param[in] connection Id of the connection on which the video ES filter
  *                        should be stopped
  *
  *  @return 0 on success, -1 on error.
  */
/*===========================================================================*/
int ES_FILTER_PROXY_StopVideo(XCONNECTION connection);


/*===========================================================================*/
/**  @brief Starts the audio ES filter for the given connection
  *
  *  @param[in] connection Id of the connection on which the audio ES filter
  *                        should be started
  *
  *  @return 0 on success, -1 on error.
  */
/*===========================================================================*/
int ES_FILTER_PROXY_StartAudio(XCONNECTION connection);


/*===========================================================================*/
/**  @brief Stops the audio ES filter for the given connection
  *
  *  @param[in] connection Id of the connection on which the audio ES filter
  *                        should be stopped
  *
  *  @return 0 on success, -1 on error.
  */
/*===========================================================================*/
int ES_FILTER_PROXY_StopAudio(XCONNECTION connection);



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef MS_IOCTL_DEBUG
#define MS_ES_FILTER_PROXY_StartVideo(connection)  PrintES_FILTER_PROXY_StartVideo(connection,__FILE__,__LINE__)
#define MS_ES_FILTER_PROXY_StopVideo(connection)   PrintES_FILTER_PROXY_StopVideo(connection,__FILE__,__LINE__)
#define MS_ES_FILTER_PROXY_StartAudio(connection)  PrintES_FILTER_PROXY_StartAudio(connection,__FILE__,__LINE__)
#define MS_ES_FILTER_PROXY_StopAudio(connection)   PrintES_FILTER_PROXY_StopAudio(connection,__FILE__,__LINE__)
#else
#define MS_ES_FILTER_PROXY_StartVideo(connection)  ES_FILTER_PROXY_StartVideo(connection)
#define MS_ES_FILTER_PROXY_StopVideo(connection)   ES_FILTER_PROXY_StopVideo(connection)
#define MS_ES_FILTER_PROXY_StartAudio(connection)  ES_FILTER_PROXY_StartAudio(connection)
#define MS_ES_FILTER_PROXY_StopAudio(connection)   ES_FILTER_PROXY_StopAudio(connection)
#endif



#endif /* MS_ES_FILTER_PROXY_H */
