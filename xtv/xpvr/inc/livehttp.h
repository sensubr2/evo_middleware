/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play module API

  ===========================================================================
  VSS file:    $Workfile: liveHttp.h $    $Revision: 4 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:19p $

\*****************************************************************************/

#ifndef _LIVEHTTP_H_
#define _LIVEHTTP_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "uplayer.h"
#include "uplugin.h"
#include "type.h"
#include "apitype.h"
#include "content_util.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* A playback handle */
typedef ULONG LIVEHTTP_HANDLE;

#define LIVEHTTP_HANDLE_ILLEGAL (0)	/* illegal playback handle value */

/* Maximum number of liveHttp sessions */
#define LIVEHTTP_MAX_HANDLES_NUM 7

/* Maximum number of playback sessions per destination */
#define LIVEHTTP_MAX_NUM_OF_HANDLES_PER_DEST 3

/* error codes */
#define LIVEHTTP_MODULE 110

#define LIVEHTTP_ERR_PARAM_ERROR X_ERR_CREATE(LIVEHTTP_MODULE, XSTATUS_INVALID_PARAMS, "play: Bad parameters")
#define LIVEHTTP_ERR_NOT_FOUND   X_ERR_CREATE(LIVEHTTP_MODULE, XSTATUS_NO_MATCH, "play: no matching handle found")
#define LIVEHTTP_ERR_NOT_RUNNING   X_ERR_CREATE(LIVEHTTP_MODULE, XSTATUS_CONNECTION_ISNT_USED, "play: connection is not running")
#define LIVEHTTP_ERR_ALREADY_PLAYING   X_ERR_CREATE(LIVEHTTP_MODULE, XSTATUS_CONNECTION_IS_USED, "play: program is already playing")
#define LIVEHTTP_ERR_IN_TRANSITION  X_ERR_CREATE(LIVEHTTP_MODULE, XSTATUS_IN_TRANSITION, "play: connection is in transition")

/* playback states */
typedef enum LIVEHTTP_STATE_ {
	E_LIVEHTTP_STATE_UNDEF = 0,

	E_LIVEHTTP_STATE_STARTING,
	E_LIVEHTTP_STATE_RUNNING,
	E_LIVEHTTP_STATE_STOPPING,
	E_LIVEHTTP_STATE_STOPPED,

	E_LIVEHTTP_STATE_LAST /* enum last value */
} LIVEHTTP_STATE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- mode : to indicate the current system mode
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_Term(_in_ XBOOL term_fsm);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- term_fsm : indicates if play fsm should be terminated or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_Notify(_in_  E_PSC_EVENT event,
							_in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_SetSpeed(_in_  LIVEHTTP_HANDLE play_handle,
                              _in_  XLONG  speed);
/*!<
  \Description: Set the playback speed
  \Parameters:
      \- play_handle : playback handle
      \- speed : speed
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_SetStopMode(_in_  LIVEHTTP_HANDLE play_handle,
			  	_in_  XSTOP_MODE stop_mode);
/*!<
  \Description: Set the stop mode
  \Parameters:
      \- play_handle : playback handle
      \- stop_mode   : stop mode to set
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS LiveHttp_GetHandles(_in_  XULONG max_num,
									 _out_ LIVEHTTP_HANDLE * pliveHttp_handles,
									 _out_ XULONG *pNum_handles);
PUBFUNC XSTATUS LiveHttp_GetFileName(_in_  LIVEHTTP_HANDLE liveHttp_handle,
 									_out_ XUCHAR  *pFile_name);

PUBFUNC XSTATUS LiveHttp_GetEncryptionType(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS LiveHttp_GetLicense(
                _in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XBOOL LiveHttp_IsInUse (_in_ XCONNECTION xconn );

PUBFUNC XSTATUS LiveHttpRCMResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle);

    /*----------------------------------------*/
    /*Unified Player interface functions */
    /*----------------------------------------*/

 PUBFUNC STATUS LiveHttp_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin );
 PUBFUNC STATUS LiveHttp_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason );
 PUBFUNC STATUS LiveHttp_ExecuteCommand( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data);

 PUBFUNC XSTATUS LiveHttp_FindByXcon(_in_  XCONNECTION xcon,
                         _in_  LIVEHTTP_HANDLE prev_liveHttp_handle,
                        _out_ LIVEHTTP_HANDLE * pliveHttp_handle);
#endif /* _PLAY_H_ */
