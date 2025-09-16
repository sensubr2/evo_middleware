/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The panel VOD Play include file

  ===========================================================================
  VSS file:    $Workfile: PvP_play.h $    $Revision: 2 $
  VSS last change:    $Author: MPfeffer $    $Date: 9/25/06 3:44p $
  
\*****************************************************************************/
#ifndef _PVP_VOD_PLAY_H_
#define _PVP_VOD_PLAY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pvp_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayPreRunCon(_in_ XUSHORT con_entry);
/*!<
  \Description: Performs operations for VODPlay connections that are needed before RunCon
  \Parameters: 
      \- conEntry : The connection to handle
  \Returns: XSTATUS_OK for success, other for error 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlayPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'POSITION' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'SPEED' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlayEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'EOF' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlayAlarm(_in_ XMSG * pMsg);
/*!<
  \Description: Handles the internal panel msg 'VOD PLAY ALARM' (originated from the alarm)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayOnActive(_in_ XUSHORT con_entry);
/*!<
  \Description: Called when the VOD play xconnection enteres the active state
  \Parameters: 
      \- con_entry : connection entry that became active
  \Returns: X_OK
\*===========================================================================*/



#endif /* _PVP_VOD_PLAY_H_ */
