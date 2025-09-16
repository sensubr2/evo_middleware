/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The panel play include file

  ===========================================================================
  VSS file:    $Workfile: PvP_livetohorizontal.h $    $Revision: 2 $
  VSS last change:    $Author: mathus $    $Date: 21/06/2013 9:39a $    $Modtime: 5/24/04 11:55a $
  
\*****************************************************************************/
#ifndef _PVP_LIVETOHORIZONTAL_H_
#define _PVP_LIVETOHORIZONTAL_H_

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
PUBFUNC XSTATUS PANEL_LiveToHorizontalConfigure (
                                     _in_  XCONNID  con_id,
                                     _in_  XLOCATOR *src,
                                     _in_  XLOCATOR *dest,                          
                                     _out_ XCONNECTION  *pLiveToHorizontal_xcon);
/*!<
  \Description: configure content streaming xconnection.
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StopLiveToHorizontal (_in_  XCONNECTION   xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG  stop_reason);
/*!<
  \Description: Stop content streaming xconnection
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveToHorizontalAllowRelease(_in_  XCONNECTION    xcon, _in_ XULONG   stop_reason );
/*!<
  \Description: Free streaming xconnection
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC void PANEL_HandleInternalLiveToHorizontalEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Receive and process EOF/BOF in content streaming
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

#endif /* _PVP_LIVETOHORIZONTAL_H_ */
