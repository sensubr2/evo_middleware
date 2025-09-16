/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The panel Httpplay include file

  ===========================================================================
  VSS file:    $Workfile: Pvp_httpplay.h $    $Revision: 1 $
  VSS last change:    $Author: Ruchid $    $Date: 02/13/20167 9:39a $ $Modtime: 5/24/04 11:55a $

\*****************************************************************************/
#ifndef _PVP_PLAYHTTP_H_
#define _PVP_PLAYHTTP_H_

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
PUBFUNC XSTATUS PANEL_PlayHttpConfigure (
                                     _in_ XCONNID con_id,
                                     _in_ XLOCATOR *src,
                                     _in_ XLOCATOR *dest,
                                     _out_ XCONNECTION *pPlayHttp_xcon,
                                     _in_ XBOOL is_partial_streaming,
                                     _in_ XDURATION start_offset_in_ms,
                                     _in_ XDURATION end_offset_in_ms,
                                     _in_ XBOOL is_growing);
/*!<
  \Description: configure play http streaming xconnection.
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StopPlayHttp (_in_ XCONNECTION xcon, 
                                               _in_ XSTOP_MODE stop_mode,
                                               _in_ XULONG stop_reason);
/*!<
  \Description: stop playhttp streaming xconnection
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayHttpAllowRelease(_in_  XCONNECTION xcon,
                                                           _in_ XULONG stop_reason );
/*!<
  \Description: Free streaming xconnection
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayHttpSetSpeed(_in_  XCONNECTION play_xcon,
                                            _in_  XLONG speed);
/*!<
  \Description: change speed for IPC streaming
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayHttpEofMsg(_in_ XMSG * pMsg,
                                                                    _in_ XUSHORT con_entry);
/*!<
  \Description: Receive and process EOF/BOF in playhttp streaming
  \Parameters:
  \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_PlayHttpSetOffset(_in_  XCONNECTION play_xcon,
                                        _in_  XPOSITION_OFFSET offset_type,
                                        _in_  XDURATION offset);

PUBFUNC XSTATUS PANEL_PlayHttpGetSpeed(_in_ XCONNECTION play_xcon,
                                _out_ XLONG *pSpeed);


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayHttpGetOffset(_in_ XCONNECTION play_xcon, _out_ XDURATION *pOffset);
/*!<
  \Description:Gets the current offset value of given xconnection
  \Parameters:
  \- play_xcon: The xconnection of play
  \- pOffset  : current play position
  \Returns: X_OK for success, All others indicate error
\*===========================================================================*/

#endif /* _PVP_PLAYHTTP_H_ */
