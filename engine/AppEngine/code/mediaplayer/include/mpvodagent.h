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
*  Task/Module Name    :  Media Player, VOD Content Player Agent interfaces   *
*                         prototypes                                          *
*  File Name           :  mpvodagent.h                               *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface to handle VOD content      *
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

#ifndef _VOD_PLAYER_AGENT_H_
#define _VOD_PLAYER_AGENT_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/******************************************************************************
*
*  Function Name : MPVodAgent_Initialise
*
******************************************************************************/
/*!
*  \brief       Initializes VOD Content player agent.
*
*  \param[in]     
*
*  \return        OK - successful
*                 ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MPVodAgent_Initialise(void);

/******************************************************************************
*
*  Function Name : MPVodAgent_Terminate
*
******************************************************************************/
/*!
*  \brief         Terminate VOD Content Player Agent
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        OK - successful
*                 ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MPVodAgent_Terminate(void);

#endif /* _VOD_PLAYER_AGENT_H_ */
