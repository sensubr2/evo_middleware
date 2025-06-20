/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The Panel FSM include file

  ===========================================================================
  VSS file:    $Workfile:   fsm.hpp  $    $Revision:   1.0  $
  VSS last change:    $Author:   satisha  $    $Date:   Sep 22 2006 19:26:32  $    $Modtime:   May 30 2006 19:46:06  $
  
\*****************************************************************************/
#ifndef _PVP_FSM_H_
#define _PVP_FSM_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
// system include files 

// project include files 
extern "C"
{
#include "xtv1_037.h"
#include "xtvtypes.h"
}

#include "pvrconnection.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Fsm(_in_ tPvrConnection*, 
						_in_ tPvrEvent event, 
						_in_ tPvrEventData *event_data);
/*!<
  \Description: Passes an event the Connection's FSM
  \Parameters: 
      \- con_entry : The connection entry 
      \- event     : The event to pass
      \- event_data: event specific data
  \Returns: XSTATUS_OK if everything's ok :-). Other values indicated errors
\*===========================================================================*/



#endif /* _PVP_FSM_H_ */
