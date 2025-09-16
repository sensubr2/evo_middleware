/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RB streaming module API

  ===========================================================================
  VSS file:    $Workfile: rbstreaming.h $    $Revision: 0 $
  VSS last change:    $Author: mathus $    $Date: 06/18/13

\*****************************************************************************/

#ifndef _RBSTREAMING_H_
#define _RBSTREAMING_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*
RB Streaming sessions can be used by
IPC (MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS) and CDs (MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
*/
#define RBSTREAMING_MAX_SESSIONS        (MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS + MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS) //(MW_MAX_TUNERS) 

typedef XULONG	RBSTREAMING_HANDLE;

/* error codes */
#define RBSTREAMING_MODULE 112

#define RBSTREAMING_ERR_NOT_FOUND   	X_ERR_CREATE(RBSTREAMING_MODULE, XSTATUS_NO_MATCH, "review buffer streaming: no matching handle found")
#define RBSTREAMING_ERR_ALREADY_RUNNING	X_ERR_CREATE(RBSTREAMING_MODULE, XSTATUS_CONNECTION_IS_USED, "review buffer streaming: is already running")
#define RBSTREAMING_ERR_PARAM_ERROR 	X_ERR_CREATE(RBSTREAMING_MODULE, XSTATUS_INVALID_PARAMS, "review buffer streaming: Bad parameters")
#define RBSTREAMING_NOT_ENTITLED		X_ERR_CREATE(RBSTREAMING_MODULE, XSTATUS_XTV_NOT_ENTITLED, "review buffer streaming: xtv is not entitled")


#define RBSTREAMING_HANDLE_ILLEGAL			(0)



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_Init(void);
/*!<
  \Description: Initialize the review buffer streaming module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate the review buffer streaming module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_DebugDisplay(void); 
/*!<
  \Description: Print review buffer streaming module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the review buffer streaming module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the review buffer streaming module about a received message
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
	PUBFUNC XBOOL RBStreaming_IsInUse (_in_ XCONNECTION xconn );

PUBFUNC XSTATUS RBStreamingResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle);

PUBFUNC XSTATUS RBstreamingIsFileUsedByAnyOtherActiveXcon(
                                        _in_ XCONNECTION    current_xcon,
                                        _in_ XCHAR          *file_name,
                                        _out_ XBOOL          *isused,
                                        _out_ XCONNECTION   *used_xconn);


PUBFUNC XSTATUS RBStreaming_GetInfo(
				_in_  XCONNECTION xconnection, 
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS RBStreaming_FindByXcon ( 
						_in_ 	XCONNECTION 			xcon,
						_out_	XULONG					*handle );

PUBFUNC XSTATUS RBStreaming_SetPlayingProgid ( 
						_in_ 	XULONG 					handle,
						_in_	XPROGRAM_ID				playing_prog_id );

PUBFUNC XSTATUS RBStreaming_GetPlayingProgid ( 
						_in_ 	XULONG					handle,
						_out_	XPROGRAM_ID				*playing_prog_id );

PUBFUNC XSTATUS RBStreaming_GetFileName (
                        _in_    XULONG                  handle,
                        _out_   XUCHAR                  *pFile_name);

PUBFUNC XSTATUS RBStreaming_GetCurrentPlayPoint (
                         _in_  PLAYER_SESSION_HANDLE handle,
                         _out_ XDURATION  *current_play_point );


#endif /* _CSTREAMING_H_ */

