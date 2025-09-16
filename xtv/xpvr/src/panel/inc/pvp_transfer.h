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
#ifndef _PVP_TRANSFER_H_
#define _PVP_TRANSFER_H_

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
PUBFUNC XSTATUS PANEL_TransferPreRunCon(_in_ XUSHORT con_entry);
/*!<
  \Description: Performs operations for Play connections that are needed before RunCon
  \Parameters: 
      \- conEntry : The connection to handle
  \Returns: XSTATUS_OK for success, other for error 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTransferPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'SPEED' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_TransferAllowRelease(_in_  XCONNECTION	xcon, _in_ XULONG 	stop_reason );
/*!<
  \Description: Free transfer xconnection
  \Parameters:
      \- conEntry : The connection to handle
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTransferEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'EOF' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/



#endif /* _PVP_PLAY_H_ */
