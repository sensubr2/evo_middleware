/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The panel play include file

  ===========================================================================
  VSS file:    $Workfile: PvP_play.h $    $Revision: 2 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 11:55a $
  
\*****************************************************************************/
#ifndef _PVP_PLAY_H_
#define _PVP_PLAY_H_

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
PUBFUNC XSTATUS PANEL_PlayPreRunCon(_in_ XUSHORT con_entry);
/*!<
  \Description: Performs operations for Play connections that are needed before RunCon
  \Parameters: 
      \- conEntry : The connection to handle
  \Returns: XSTATUS_OK for success, other for error 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'SPEED' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_GetPositionOffset(XUSHORT con_entry, XULONG *positions);
/*!<
  \Description:Gets the current offset value of given xconnection
  \Parameters:
		
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'SPEED' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'EOF' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayAlarm(_in_ XMSG * pMsg);
/*!<
  \Description: Handles the internal panel msg 'PLAY ALARM' (originated from the alarm)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayOnActive(_in_ XUSHORT con_entry);
/*!<
  \Description: Called when the play xconnection enteres the active state
  \Parameters: 
      \- con_entry : connection entry that became active
  \Returns: X_OK
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_PlayReachedMetadataPosition    (_in_ META_CONTEXT           contextHandle,
										 _in_ XCONNECTION			metadata_xcon,
										 _in_ const char			   *dataBuffer,
										 _in_ unsigned int			dataLength,
                                         _in_ META_TIME              dataOffset,
                                         _in_ META_PACKET_NUM        dataPacketNumber);
/*!<
  \Description: Handle the metadata message of reaching a change in a metadata variable
  \Parameters: 
      \- contextHandle : The metadata context handle
      \- metadata_xcon : The SPECIAL metadata xconnection (not the reguler 48 connection)
      \- dataBuffer :    The buffer with the MD variable 
      \- dataLength :	 The length of the above buffer
      \- dataOffset :    The time from the beginning of the recording
      \- dataPacketNumber : The packet number since the beginning of the recording
  \Returns: None
\*===========================================================================*/

#endif /* _PVP_PLAY_H_ */
