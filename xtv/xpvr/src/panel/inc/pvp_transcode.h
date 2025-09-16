/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The panel transcode include file

  ===========================================================================
  VSS file:    $Workfile: PvP_transcode.h $    $Revision:0 $
  VSS last change:    $Author: sivakrishnal $    $Date: 05/04/13 
  
\*****************************************************************************/
#ifndef _PVP_TRNSCD_H_
#define _PVP_TRNSCD_H_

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
PUBFUNC XSTATUS PANEL_TranscodePreRunCon(_in_ XUSHORT con_entry);
/*!<
  \Description: Performs operations for transcode connections that are needed before RunCon
  \Parameters: 
      \- conEntry : The connection to handle
  \Returns: XSTATUS_OK for success, other for error 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTranscodePositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'POSITION' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  	\- con_entry : connection entry
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTranscodeEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'EOF' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
 	 \- con_entry : connection entry
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTranscodeAlarm(_in_ XMSG * pMsg);
/*!<
  \Description: Handles the internal panel msg 'Transcode ALARM' (originated from the alarm)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_TranscodeOnActive(_in_ XUSHORT con_entry);
/*!<
  \Description: Called when the transcode xconnection enteres the active state
  \Parameters: 
      \- con_entry : connection entry that became active
  \Returns: XSTATUS_OK for success, other for error 
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_TranscodeSetPosition(_in_  XCONNECTION	play_xcon,_in_  XDURATION offset);
/*!<
  \Description: Handles setting start position for transcoding for content part of RB 
  \Parameters:
      \- play_xcon : transcode xcon
 	 \- offset : position to be set
  \Returns: XSTATUS
\*===========================================================================*/


#endif /* _PVP_TRNSCD_H_ */
