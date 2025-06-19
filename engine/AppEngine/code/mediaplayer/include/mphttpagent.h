/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine - MediaPlayer                             *
*  Task/Module Name    :  Media Player, HTTP Content Player Agent interfaces  *
*                         prototypes                                          *
*  File Name           :  mp_http_agent.h                              *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface to handle HTTP content     *
*                         playback functionality.                             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.01  $$Author:   vijayp  $$Date:   Jun 01 2013 15:56:06    $ *
*                                                                             *
******************************************************************************/

#ifndef _HTTP_PLAYER_AGENT_H_
#define _HTTP_PLAYER_AGENT_H_

#include "mpagent.h"
/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
 
/******************************************************************************
*
*  Function Name : MPHttpAgent_Initialise
*
******************************************************************************/
/*!
*  \brief         
*
*  \param[in]     
*
*  \return        OK - successful
*                 ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MPHttpAgent_Initialise(void);

/******************************************************************************
*
*  Function Name : MPHttpAgent_Terminate
*
******************************************************************************/
/*!
*  \brief         Terminate HTTP Content Player Agent
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        OK - successful
*                 ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MPHttpAgent_Terminate(void);

/******************************************************************************
*
*  Function Name : MPHTTPAGENT_UplayerEventHandler
*
******************************************************************************/
/*!
*  \brief         Gets the notification from UPlayer for http related events.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        OK - Event is consumend.
*                 STATUS_CONTINUE - Event is not consumed, give event to next
*                                   handler.
*
******************************************************************************/
#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT

STATUS MPHTTPAGENT_UplayerEventHandler(ULONG event, void* payload);

void MPHTTPAGENT_HandleStreamStopped(void);

#endif

#ifdef FEATURE_ANALYTICS_LOGGER
STATUS MPHTTPAGENT_GetCurrentPosition(LONG* position);
#endif

#endif /* _HTTP_PLAYER_AGENT_H_ */
