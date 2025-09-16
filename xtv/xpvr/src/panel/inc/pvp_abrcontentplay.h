/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The panel play include file

  ===========================================================================
  VSS file:    $Workfile: PvP_abrcontentplay.h $    $Revision: 0 $
  VSS last change:    $Author: veerakumars $    $Date: 18/02/2015 9:39a $    $Modtime: 5/24/04 11:55a $
  
\*****************************************************************************/

/*****************************************************************************/
#ifndef _PVP_ABRCONTPLAY_H_
#define _PVP_ABRCONTPLAY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/


PUBFUNC XSTATUS PANEL_AbrContentPlayStop (_in_  XCONNECTION xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG  stop_reason);

PUBFUNC XSTATUS PANEL_AbrContStop(_in_  XCONNECTION xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG  stop_reason);
PUBFUNC XSTATUS PANEL_AbrVodConfigure ( _in_  XCONNID   con_id, _in_  XLOCATOR  *src, _in_  XLOCATOR    *dest, _in_  XLONG  speed,
                                     _in_  XPOSITION_OFFSET offset_type, _in_  XDURATION offset, _in_  XBOOL is_uplayer, _out_ XCONNECTION  *pPlay_xcon);
PUBFUNC XSTATUS PANEL_AbrLiveConfigure ( _in_  XCONNID  con_id, _in_  XLOCATOR  *src, _in_  XLOCATOR    *dest, _in_  XLONG  speed,
                                     _in_  XPOSITION_OFFSET offset_type, _in_  XDURATION offset,_in_  XBOOL is_uplayer, _out_ XCONNECTION   *pLive_xcon);


PUBFUNC XSTATUS PANEL_AbrcontGetPosition(_in_  XCONNECTION  Abrcont_xcon,
                                     _in_ XPOSITION_OFFSET origin,
                                     _out_ XDURATION    *pOffset);
PUBFUNC XSTATUS PANEL_AbrcontSetPosition(_in_  XCONNECTION  Abrcont_xcon,
                                     _in_  XPOSITION_OFFSET offset_type,
                                     _in_  XDURATION offset);
PUBFUNC XSTATUS PANEL_AbrContSetSpeed(_in_  XCONNECTION Abrcont_xcon,_in_  XLONG speed);
PUBFUNC XSTATUS PANEL_AbrcontOnActive(_in_ XUSHORT con_entry);
PUBFUNC XSTATUS PANEL_AbrcontGetSpeed(_in_  XCONNECTION Abrcont_xcon,
                                   _out_ XLONG          *pSpeed);
PUBFUNC XSTATUS PANEL_AbrContentPlayConfigure ( _in_  XCONNID   con_id,
                                     _in_  XLOCATOR *src,
                                     _in_  XLOCATOR *dest,
                                     _in_  XLONG    speed,
                                     _in_  XPOSITION_OFFSET offset_type,
                                     _in_  XDURATION offset,
                                     _in_  XBOOL is_uplayer,
                                     _out_ XCONNECTION  *pPlay_xcon);
PUBFUNC XSTATUS PANEL_AbrcontAllowRelease(_in_  XCONNECTION	xcon, _in_ XULONG 	stop_reason );
PUBFUNC void PANEL_HandleInternalAbrcontAlarm(_in_ XMSG * pMsg);
PUBFUNC void PANEL_HandleInternalAbrcontEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
PUBFUNC void PANEL_HandleInternalAbrcontPosMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PUBFUNC XSTATUS PANEL_AbrcontGetDuration(_in_  XCONNECTION  Abrcont_xcon,
                                     _out_  XULONG *pDuration);
PUBFUNC XSTATUS PANEL_AbrcontPreRunCon(_in_ XUSHORT con_entry);
PUBFUNC void PANEL_HandleInternalAbrcontDurationMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

/*===========================================================================*/


#endif /* _PVP_ABRCONTPLAY_H_ */


