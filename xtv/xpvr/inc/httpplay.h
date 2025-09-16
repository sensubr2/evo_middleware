/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play module API

  ===========================================================================
  VSS file:    $Workfile: httpPlay.h $    $Revision: 4 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:19p $

\*****************************************************************************/

#ifndef _HTTPPLAY_H_
#define _HTTPPLAY_H_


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
typedef int HTTPPLAY_HANDLE;

#define HTTPPLAY_HANDLE_ILLEGAL (-1)	/* illegal playback handle value */

/* Maximum number of httpPlay sessions */
#define HTTPPLAY_MAX_HANDLES_NUM 5

/* Maximum number of playback sessions per destination */
#define HTTPPLAY_MAX_NUM_OF_HANDLES_PER_DEST 3

/* error codes */
#define HTTPPLAY_MODULE 110

#define HTTPPLAY_ERR_PARAM_ERROR X_ERR_CREATE(HTTPPLAY_MODULE, XSTATUS_INVALID_PARAMS, "play: Bad parameters")
#define HTTPPLAY_ERR_NOT_FOUND   X_ERR_CREATE(HTTPPLAY_MODULE, XSTATUS_NO_MATCH, "play: no matching handle found")
#define HTTPPLAY_ERR_NOT_RUNNING   X_ERR_CREATE(HTTPPLAY_MODULE, XSTATUS_CONNECTION_ISNT_USED, "play: connection is not running")
#define HTTPPLAY_ERR_ALREADY_PLAYING   X_ERR_CREATE(HTTPPLAY_MODULE, XSTATUS_CONNECTION_IS_USED, "play: program is already playing")
#define HTTPPLAY_ERR_IN_TRANSITION  X_ERR_CREATE(HTTPPLAY_MODULE, XSTATUS_IN_TRANSITION, "play: connection is in transition")

/* playback states */
typedef enum HTTPPLAY_STATE_ {
	E_HTTPPLAY_STATE_UNDEF = 0,

	E_HTTPPLAY_STATE_STARTING,
	E_HTTPPLAY_STATE_RUNNING,
	E_HTTPPLAY_STATE_STOPPING,
	E_HTTPPLAY_STATE_STOPPED,

	E_HTTPPLAY_STATE_LAST /* enum last value */
} HTTPPLAY_STATE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- mode : to indicate the current system mode
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_Term(_in_ XBOOL term_fsm);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- term_fsm : indicates if play fsm should be terminated or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_Notify(_in_  E_PSC_EVENT event,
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
PUBFUNC XSTATUS HttpPlay_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC STATUS HttpPlay_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin );

/*!<
  \Description: Start playback of a catalog program
  \Parameters:
      \- prog_id : program id of the catalog event to be played
      \- pDest : playback destination - usually a device (e.g. decoder)
      \- pConfigParams - contains playback speed, start position origin, start position offset from origin, in millisecs and whether this is preview mode
      \- pPlay_handle : pointer to the returned playback handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/



PUBFUNC STATUS HttpPlay_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason );




/*===========================================================================*/
PUBFUNC STATUS HttpPlay_SetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG speed );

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
PUBFUNC XSTATUS HttpPlay_SetStopMode(_in_  HTTPPLAY_HANDLE play_handle,
			  	_in_  XSTOP_MODE stop_mode);
/*!<
  \Description: Set the stop mode
  \Parameters:
      \- play_handle : playback handle
      \- stop_mode   : stop mode to set
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_GetState(_in_  HTTPPLAY_HANDLE play_handle,
                                _out_ HTTPPLAY_STATE *pPlay_state);
/*!<
  \Description: Get the playback state
  \Parameters:
      \- play_handle : playback handle
      \- pPlay_state : pointer to the returned playback state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS HttpPlay_GetHandles(_in_  XULONG max_num,
									 _out_ HTTPPLAY_HANDLE * phttpPlay_handles,
									 _out_ XULONG *pNum_handles);
PUBFUNC XSTATUS HttpPlay_GetFileName(_in_  HTTPPLAY_HANDLE httpPlay_handle,
 									_out_ XUCHAR  *pFile_name);
PUBFUNC XSTATUS HttpPlay_FindByXcon(_in_  XCONNECTION xcon,
 						_in_  HTTPPLAY_HANDLE prev_httpPlay_handle,
						_out_ HTTPPLAY_HANDLE * phttpPlay_handle);

PUBFUNC XSTATUS HttpPlay_GetHNSPSessionHdl(HTTPPLAY_HANDLE httpPlay_handle,
							   _out_ XULONG *pSessionHdl);

/*Interacts with Unified player , unified player sets the speed */
PUBFUNC STATUS HttpPlay_SetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG speed );
PUBFUNC STATUS HttpPlay_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin );
PUBFUNC STATUS HttpPlay_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason );
PUBFUNC STATUS HttpPlay_GetConfig(_in_    PLAYER_SESSION_HANDLE pHandle, _out_ PLAYER_CONFIG_PARAM  *pConfigpConfig);
PUBFUNC STATUS HttpPlay_SetConfig(_in_    PLAYER_SESSION_HANDLE pHandle, _in_ PLAYER_CONFIG_PARAM  *pConfigpConfig);
PRVFUNC XSTATUS HttpPlayFreeFSMs(_in_ XLOCATOR *pDest);
PUBFUNC XSTATUS HttpPlay_GetHNSPConnnectionID(HTTPPLAY_HANDLE httpPlay_handle,_out_ XLONG *pConnectionID);
PUBFUNC XSTATUS HttpPlay_GetHNSPContentType(HTTPPLAY_HANDLE httpPlay_handle,_out_ XCON_CONTENT_TYPE *pContentType);

#endif /* _PLAY_H_ */
