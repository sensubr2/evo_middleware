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
*  Task/Module Name    :  Media Player, Live Tune Agent interfaces prototypes *
*  File Name           :  mp_live_agent.h                                *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface to handle Live Tune        *
*                         functionality.                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.01  $$Author:   vijayp  $$Date:   Jun 01 2013 15:56:06    $ *
*                                                                             *
******************************************************************************/

#ifndef _MP_LIVE_AGENT_H_
#define _MP_LIVE_AGENT_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/******************************************************************************
*
*  Function Name : MPLiveAgent_Initialise
*
******************************************************************************/
/*!
*  \brief       Initializes Live Tune agent.
*
*  \param[in]
*
*  \return      MP_STATUS_OK - successful
*               ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MPLiveAgent_Initialise(void);

/******************************************************************************
*
*  Function Name : MPLiveAgent_Terminate
*
******************************************************************************/
/*!
*  \brief         Terminates Live Tuning Agent
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        OK - successful
*                 ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MPLiveAgent_Terminate(void);

#endif /* _MP_LIVE_AGENT_H_ */

