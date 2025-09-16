/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The Panel FSM include file

  ===========================================================================
  VSS file:    $Workfile: PvP_fsm.h $    $Revision: 2 $
  VSS last change:    $Author: Ymirsky $    $Date: 12/18/03 7:47p $    $Modtime: 12/18/03 7:44p $
  
\*****************************************************************************/
#ifndef _PVP_FSM_H_
#define _PVP_FSM_H_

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
PUBFUNC XSTATUS PANEL_Fsm(_in_ unsigned short con_entry, 
						_in_ PANEL_EVENT event, 
						_in_ PANEL_EVENT_DATA *event_data);
/*!<
  \Description: Passes an event the Connection's FSM
  \Parameters: 
      \- con_entry : The connection entry 
      \- event     : The event to pass
      \- event_data: event specific data
  \Returns: XSTATUS_OK if everything's ok :-). Other values indicated errors
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char *PANEL_STATE_2_STR(_in_ PANEL_STATE state);
/*!<
  \Description: Returns a string representing a certain state
  \Parameters: 
      \- state  : The state to convert
  \Returns: The string representing the state
\*===========================================================================*/



#endif /* _PVP_FSM_H_ */
