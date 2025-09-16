/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Abr content playback panel module API

  ===========================================================================
  VSS file:    $Workfile: abrcontplay.h $    $Revision: 0 $
  VSS last change:    $Author: veerakumars $    $Date: 2/18/15

\*****************************************************************************/


#ifndef _ABRCONTPLAY_H_
#define _ABRCONTPLAY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ABRCONTPLAY_MAX_SESSIONS    (1)

typedef XULONG ABRCONTPLAY_HANDLE;

#define ABRCONTPLAY_MODULE 113

#define ABRCONTPLAY_ERR_ALREADY_RUNNING     X_ERR_CREATE(ABRCONTPLAY_MODULE, XSTATUS_CONNECTION_IS_USED, "Abrvod/live Play is already running")
#define ABRCONTPLAY_ERR_MAX_SESSIONS_REACHED            X_ERR_CREATE(ABRCONTPLAY_MODULE, XSTATUS_NO_MATCH, "Abrvod/live play: no free session slot found")
#define ABRCONTPLAY_ERR_BAD_PARAM           X_ERR_CREATE(ABRCONTPLAY_MODULE, XSTATUS_INVALID_PARAMS, "Abrvod/live play: Bad param")
#define ABRCONTPLAY_BAD_HANDLE              X_ERR_CREATE(ABRCONTPLAY_MODULE, XSTATUS_INVALID_HANDLE, "Abrvod/live play: Bad handle")
#define ABRCONTPLAY_NOT_RUNNING         X_ERR_CREATE(ABRCONTPLAY_MODULE, XSTATUS_NOT_RUNNING, "Abrvod/live play: Incorrect state")

#define ABRCONTPLAY_HANDLE_ILLEGAL (0)


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/* plug-in module initialization and registration with uplayer . 
    called as part of PVR_EnterMode
    System should be in LIVE mode with PVR or PDL mode enabled */
/*===========================================================================*/
PUBFUNC XSTATUS ABRCONT_Init(void);

/*===========================================================================*/
/* Called when pvr is terminated.
     Unregisters with uplayer and resets the session fsm    */
/*===========================================================================*/
PUBFUNC XSTATUS ABRCONT_Term(XBOOL IsTerm);

/*===========================================================================*/
/*receives notification on xconn changes and passes the msg to plug-in handler
    parameters:
        event - meg type
        pEventData - msg information */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontNotify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData);

/*===========================================================================*/
/* received plug-in specific msgs from xtv and puts it into abr play session fsm.*/
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontPlayReceiveMsg (_in_  XMSG *msg);

/*===========================================================================*/
 /* returns  the requried information on the given xcon. this is required by core
    parameters
        xconnection - xcon for which the info is required
        xcon_type - xconnection type for extended info, currently unused
        xconn_ext_info - return param to hold the xcon info*/
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontGetLiveXconInfo(_in_  XCONNECTION xconnection, _out_ XCONN_EXT_INFO *xconn_ext_info);

/*===========================================================================*/
 /* returns  the requried information on the given xcon. this is required by MS
 *     parameters
 *             xconnection - xcon for which the info is required
 *             xpvr_ext_info - return param to hold the play status info*/
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontQueryPlayStatus(_in_  XCONNECTION xconnection, _out_ XPVR_EXT_INFO *xpvr_ext_info);

/*===========================================================================*/
 /* updates the out param xconn info with ABR session management enabled status
    parameters
        xconn_ext_info - return param to hold the playback url */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontGetSessionManagementStatus(_out_ XCONN_EXT_INFO *xconn_ext_info);

/*===========================================================================*/
 /* returns  the requried information on the given xcon.
    parameters
        xconnection - xcon for which the info  is required
        xcon_type - xconnection type for extended info, currently unused
        xconn_ext_info - return param to hold the xcon infol */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontGetVODXconInfo(_in_  XCONNECTION xconnection, _out_ XCONN_EXT_INFO *xconn_ext_info);


#endif /* _ABRCONTPLAY_H_ */

