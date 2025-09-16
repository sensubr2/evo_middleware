/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: content streaming module API

  ===========================================================================
  VSS file:    $Workfile: live to horizonatl along review buffer without transcode.h $    $Revision: 0 $
  VSS last change:    $Author: mathus $    $Date: 06/18/13

\*****************************************************************************/

#ifndef _LTOHRB_NOTC_H_
#define _LTOHRB_NOTC_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef LTOHRB_NOTC_MAX_SESSIONS
#define LTOHRB_NOTC_MAX_SESSIONS       (5)
#endif

typedef XULONG  LTOHRB_NOTC_HANDLE;

/* error codes */
#define LTOHRB_NOTC_MODULE 116

#define LTOHRB_NOTC_ERR_NOT_FOUND              X_ERR_CREATE(LTOHRB_NOTC_MODULE, XSTATUS_NO_MATCH, "content streaming: no matching handle found")
#define LTOHRB_NOTC_ERR_ALREADY_RUNNING        X_ERR_CREATE(LTOHRB_NOTC_MODULE, XSTATUS_CONNECTION_IS_USED, "content streaming: is already running")
#define LTOHRB_NOTC_ERR_PARAM_ERROR            X_ERR_CREATE(LTOHRB_NOTC_MODULE, XSTATUS_INVALID_PARAMS, "content streaming: Bad parameters")
#define LTOHRB_NOTC_ERR_XTV_NOT_ENTITLED       X_ERR_CREATE(LTOHRB_NOTC_MODULE,   XSTATUS_XTV_NOT_ENTITLED,"content streaming: xtv not entitled")


#define LTOHRB_NOTC_HANDLE_ILLEGAL         (0)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_Init(void);
/*!<
  \Description: Initialize the content streaming module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate the content streaming module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_DebugDisplay(void); 
/*!<
  \Description: Print content streaming module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the content streaming module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the content streaming module about a received message
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_ResourceRetry ( PSC_RCM_JOB_HANDLE rcm_job_handle );
/*!<
  \Description: Notify content streaming module to resume the previously paused content streaming sesions
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_GetInfo(
                _in_  XCONNECTION xconnection, 
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: Retrive information about source content type (TBR,EBR or PDL) and corresponding event reference
  \Parameters:
      \- xconnection    : xconnection whose source information to be retrieved
      \- xcon_type      : type of information required
      \- xconn_ext_info : buffer to store information retrieved
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


PUBFUNC XSTATUS Ltohrb_NotcSetPlayingProgid ( _in_ PLAYER_SESSION_HANDLE handle,
                                              _in_ XPROGRAM_ID playing_prog_id );

/*!<
  \Description: Set playing Xprog id to corresponding to Recording event 
  \Parameters:
      \- handle    : Uplayer session handle 
      \- playing_prog_id   : program id need to be set 
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_NotcGetPlayingProgid ( _in_ PLAYER_SESSION_HANDLE handle,
                                              _out_ XPROGRAM_ID *playing_prog_id );

/*!<
  \Description: fetch playing Xprog id from corresponding to Recording event 
  \Parameters:
      \- handle    : Uplayer session handle 
      \- playing_prog_id   : program id need to be fetched 
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_GetLicense( _in_  XCONNECTION xcon, 
                                        _out_ XCONN_EXT_INFO *xconn_ext_info);

/*!<
  \Description: fetch the content licience for the catalog entries while playback 
  \Parameters:
      \- xconnection    : xconnection whose source information to be retrieved
      \- xconn_ext_info : buffer to store information retrieved
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_GetEncryptionType(_in_ XCONNECTION xcon, 
                                              _out_ XCONN_EXT_INFO *xconn_ext_info);

/*!<
  \Description: fetch the content encryption type property for the catalog entries
  while playback 
  \Parameters:
      \- xconnection    : xconnection whose source information to be retrieved
      \- xconn_ext_info : buffer to store information retrieved
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS Ltohrb_NotcFindByXcon ( _in_ XCONNECTION xcon,
                                        _out_ PLAYER_SESSION_HANDLE *handle );

/*!<
  \Description: fetch the player handle for the xconn
  \Parameters:
      \- xconnection    : xconnection whose source information to be retrieved
      \- handle    : Uplayer session handle 
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif /* _LTOHRB_NOTC_H_ */

