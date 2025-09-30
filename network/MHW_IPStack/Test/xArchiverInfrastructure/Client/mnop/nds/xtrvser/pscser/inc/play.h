/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play module API

  ===========================================================================
  VSS file:    $Workfile: play.h $    $Revision: 4 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:19p $

\*****************************************************************************/

#ifndef _PLAY_H_
#define _PLAY_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* a playback handle */
typedef int PLAY_HANDLE;

#define PLAY_HANDLE_ILLEGAL (-1)	/* illegal playback handle value */

/* maximum number of playback sessions */
#define PLAY_MAX_HANDLES_NUM 5

/* error codes */
#define PLAY_MODULE 29

#define PLAY_ERR_PARAM_ERROR X_ERR_CREATE(PLAY_MODULE, XSTATUS_INVALID_PARAMS, "play: Bad parameters")
#define PLAY_ERR_NOT_FOUND   X_ERR_CREATE(PLAY_MODULE, XSTATUS_NO_MATCH, "play: no matching handle found")
#define PLAY_ERR_NOT_RUNNING   X_ERR_CREATE(PLAY_MODULE, XSTATUS_CONNECTION_ISNT_USED, "play: connection is not running")
#define PLAY_ERR_ALREADY_PLAYING   X_ERR_CREATE(PLAY_MODULE, XSTATUS_CONNECTION_IS_USED, "play: program is already playing")

/* playback states */
typedef enum PLAY_STATE_ {
	E_PLAY_STATE_UNDEF = 0,

	E_PLAY_STATE_STARTING,
	E_PLAY_STATE_RUNNING,
	E_PLAY_STATE_STOPPING,
	E_PLAY_STATE_STOPPED,

	E_PLAY_STATE_LAST /* enum last value */
} PLAY_STATE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Term(void);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Notify(_in_  E_PSC_EVENT event,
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
PUBFUNC XSTATUS Play_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Start(
              _in_  XPROGRAM_ID prog_id,
 			  _in_  XLOCATOR  *pDest,
 			  _in_  XLONG speed,
 			  _in_  XPOSITION_OFFSET pos_origin,
 			  _in_  XDURATION pos_in_ms,
			  _in_ 	XBOOL is_rb_playback,
 			  _out_ PLAY_HANDLE *pPlay_handle);
/*!<
  \Description: Start playback of a catalog program
  \Parameters:
      \- prog_id : program id of the catalog event to be played
      \- pDest : playback destination - usually a device (e.g. decoder)
      \- speed : playback speed
      \- pos_origin : start position origin
      \- pos_in_ms : start position offset from origin, in millisecs
      \- pPlay_handle : pointer to the returned playback handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Stop(_in_  PLAY_HANDLE play_handle,
                          _in_  XSTOP_MODE stop_mode);
/*!<
  \Description: Stop a playback
  \Parameters:
      \- play_handle : playback handle
      \- stop_mode : stop mode
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetSpeed(_in_  PLAY_HANDLE play_handle,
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
PUBFUNC XSTATUS Play_SetPosition(
                        _in_  PLAY_HANDLE play_handle,
 						_in_  XPOSITION_OFFSET pos_origin,
 						_in_  XDURATION  pos_in_ms);
/*!<
  \Description: Set the playback position
  \Parameters:
      \- play_handle : playback handle
      \- pos_origin : position origin
      \- pos_in_ms : position offset from origin, in millisecs
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetState(_in_  PLAY_HANDLE play_handle,
                                _out_ PLAY_STATE *pPlay_state);
/*!<
  \Description: Get the playback state
  \Parameters:
      \- play_handle : playback handle
      \- pPlay_state : pointer to the returned playback state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetProgram(_in_  PLAY_HANDLE play_handle,
								  _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Get the playback program id
  \Parameters:
      \- play_handle : playback handle
      \- pProg_id : pointer to the returned program id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetXcon(_in_  PLAY_HANDLE play_handle,
							   _out_ XCONNECTION *pXcon);
/*!<
  \Description: Get the playback xconnection
  \Parameters:
      \- play_handle : playback handle
      \- pXcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetDest(_in_  PLAY_HANDLE play_handle,
							 _out_ XLOCATOR  *pDest);
/*!<
  \Description: Get the playback destination
  \Parameters:
      \- play_handle : playback handle
      \- pDest : pointer to the returned destination
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetSpeed(_in_  PLAY_HANDLE play_handle,
							  _out_ XLONG  *pSpeed);
/*!<
  \Description: Get the playback speed
  \Parameters:
      \- play_handle : playback handle
      \- pSpeed : pointer to the returned playback speed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetPosition(_in_  PLAY_HANDLE play_handle,
                                 _out_ XDURATION  *pPosition_in_ms);
/*!<
  \Description: Get the playback position
  \Parameters:
      \- play_handle : playback handle
      \- pPosition_in_ms : pointer to the returned playback position in millisecs (relative to file start)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetInterruptionReason(_in_  PLAY_HANDLE play_handle,
                                           _out_ XRECORD_REASON  *pReason);
/*!<
  \Description: Get the playback last interruption reason that occured during recording
  \Parameters:
      \- play_handle : playback handle
      \- pReason : pointer to the returned last interruption reason
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetFileName(_in_  PLAY_HANDLE play_handle,
                                 _out_ XUCHAR  *pFile_name);
/*!<
  \Description: Get the playback file name
  \Parameters:
      \- play_handle : playback handle
      \- pFile_name : the file playing on the playback connection.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByProgramAndDest(_in_  XPROGRAM_ID prog_id,
                                          _in_  XLOCATOR  *pDest,
                                          _out_ PLAY_HANDLE *pPlay_handle);
/*!<
  \Description: Find a playback by its program id and destination
  \Parameters:
      \- prog_id : program id
      \- pDest : pointer to the destination
      \- pPlay_handle : pointer to the returned playback handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByProgram(_in_  XPROGRAM_ID prog_id,
								   _in_  PLAY_HANDLE prev_play_handle,
								   _out_ PLAY_HANDLE * pPlay_handle);
/*!<
  \Description: Find a playback by its program id
    NOTE: currently there may be a few playbacks that answer this criteria - this API allows to find each of them
  \Parameters:
      \- prog_id : program id
      \- prev_play_handle : playback handle returned in a previous call to this API, or
	    PLAY_HANDLE_ILLEGAL to find the first playback
      \- pPlay_handle : pointer to the returned playback handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByXcon(
                        _in_  XCONNECTION xcon,
 						_in_  PLAY_HANDLE prev_play_handle,
						_out_ PLAY_HANDLE * pPlay_handle);
/*!<
  \Description: Find a playback by its xconnection
    NOTE: currently there may be a few playbacks that answer this criteria - this API allows to find each of them
  \Parameters:
      \- xcon : xconnection
      \- prev_play_handle : playback handle returned in a previous call to this API, or
	    PLAY_HANDLE_ILLEGAL to find the first playback
      \- pPlay_handle : pointer to the returned playback handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByDest(_in_  XLOCATOR  *pDest,
 					 _in_  PLAY_HANDLE prev_play_handle,
 					 _out_ PLAY_HANDLE *pPlay_handle);
/*!<
  \Description: Find a playback by its destination
    NOTE: currently there may be a few playbacks that answer this criteria - this API allows to find each of them
  \Parameters:
      \- pDest : destination
      \- prev_play_handle : playback handle returned in a previous call to this API, or
	    PLAY_HANDLE_ILLEGAL to find the first playback
      \- pPlay_handle : pointer to the returned playback handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetHandles(_in_  XULONG max_num,
									 _out_ PLAY_HANDLE * pPlay_handles,
									 _out_ XULONG *pNum_handles);
/*!<
  \Description: Return all playback handles.
  \Parameters:
      \- max_num : maximum number of handles (array size).
      \- pPlay_handles : array containing playback handles
      \- pNum_handles : number of returned handles.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL Play_GetIsPlaybackDisabled(void);
/*!<
  \Description:  
  \Parameters:
  \Returns: XTRUE indicates playback disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetIsPlaybackDisabled( _in_ XBOOL new_value);
/*!<
  \Description:
  \Parameters: XBOOL to set if playback disabled
  \Returns:
\*===========================================================================*/


#endif /* _PLAY_H_ */
