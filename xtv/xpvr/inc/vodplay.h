/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Purpose: VOD Play module API

  ===========================================================================
  Author: Moshe Pfeffer
  Date:   July 26, 2006
  ===========================================================================
  Modification History
  Date   Author             Description 

\*****************************************************************************/

#ifndef _VOD_PLAY_H_
#define _VOD_PLAY_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* A VOD Playback handle */
typedef int VOD_PLAY_HANDLE;

#define VOD_PLAY_HANDLE_ILLEGAL (-1)	/* illegal VOD Play handle value */

/* Maximum number of VOD Play sessions */
#define VOD_PLAY_MAX_HANDLES_NUM 5

/* Maximum number of VOD Play sessions per destination */
#define VOD_PLAY_MAX_NUM_OF_HANDLES_PER_DEST 2

/* playback states */
typedef enum VOD_PLAY_STATE_ {
	E_VOD_PLAY_STATE_UNDEF = 0,

	E_VOD_PLAY_STATE_STARTING,
	E_VOD_PLAY_STATE_RUNNING,
	E_VOD_PLAY_STATE_STOPPING,
	E_VOD_PLAY_STATE_STOPPED,

	E_VOD_PLAY_STATE_LAST /* enum last value */
} VOD_PLAY_STATE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Term(void);
/*!<
  \Description: Terminate module. Muse not be called from PSC task/process.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/
PUBFUNC XUSHORT VODPlay_NumSessionsInUse(void);
/* Returns the number of VODPlay sessions in use */

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Notify(	_in_  E_PSC_EVENT event,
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
PUBFUNC XSTATUS VODPlay_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Start(
			_in_  XLOCATOR  *pSrc,
 			_in_  XLOCATOR  *pDest,
			_in_  XPVR_VOD_PLAY_CONFIG *pConfigParams, 			  
 			_out_ VOD_PLAY_HANDLE *pVODPlay_handle);
/*!<
  \Description: Start play of a VOD program or trailer.
  \Parameters:
      \- pSrc: playback source (i.e. VOD server parameters)
      \- pDest : playback destination - usually a device (e.g. decoder)
      \- pConfigParams - contains parameters for VOD Play.
      \- pVODPlay_handle : pointer to the returned VOD Play handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Stop(_in_  VOD_PLAY_HANDLE VODPlay_handle,
							 _in_  XSTOP_MODE stop_mode);
/*!<
  \Description: Stop a VOD Play
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- stop_mode : stop mode
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_SetSpeed(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_in_  XLONG  speed);
/*!<
  \Description: Set the VOD Play speed
  \Parameters:
      \- VODPlay_handle : VOD Play handle
      \- speed : speed
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_SetPosition(
                        _in_  VOD_PLAY_HANDLE VODPlay_handle,
 						_in_  XPOSITION_OFFSET pos_origin,
 						_in_  XDURATION pos_in_ms);
/*!<
  \Description: Set the VOD Play position
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pos_origin : position origin
      \- pos_in_ms : position offset from origin, in millisecs
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetState(_in_  VOD_PLAY_HANDLE VODPlay_handle,
                                _out_ VOD_PLAY_STATE *pVODPlay_state);
/*!<
  \Description: Get the VOD Play state
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pVODPlay_state : pointer to the returned VODPlay state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetProgram(	_in_  VOD_PLAY_HANDLE VODPlay_handle,
									_out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Get the VODPlay program id
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pProg_id : pointer to the returned program id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetXcon(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_out_ XCONNECTION *pXcon);
/*!<
  \Description: Get the VODPlay xconnection
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pXcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetDest(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_out_ XLOCATOR  *pDest);
/*!<
  \Description: Get the VODPlay destination
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pDest : pointer to the returned destination
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetSpeed(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								 _out_ XLONG  *pSpeed);
/*!<
  \Description: Get the VOD Play speed
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pSpeed : pointer to the returned VODPlay speed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetPosition(_in_  VOD_PLAY_HANDLE VODPlay_handle,
									_out_ XDURATION  *pPosition_in_ms);
/*!<
  \Description: Get the VODPlay position
  \Parameters:
      \- VODPlay_handle : VODPlay handle
      \- pPosition_in_ms : pointer to the returned VODPlay position in millisecs (relative to file start)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_FindBySrcAndDest(_in_  XLOCATOR *pSrc,
                                         _in_  XLOCATOR  *pDest,
                                         _out_ VOD_PLAY_HANDLE *pVODPlay_handle);
/*!<
  \Description: Find a VODPlay by its source and destination
  \Parameters:
      \- pSrc : pointer to the source
      \- pDest : pointer to the destination
      \- pVODPlay_handle : pointer to the returned VODPlay handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS VODPlay_FindByProgramAndDest(_in_  XPROGRAM_ID	   prog_id,
 									  		 _in_  XLOCATOR  	   *pDest,
 									  		 _out_ VOD_PLAY_HANDLE *pVODPlay_handle);
/*!<
  \Description: Find a VODPlay by its prog Id and destination
  \Parameters:
      \- prog_id : program Id
      \- pDest : pointer to the destination
      \- pVODPlay_handle : pointer to the returned VODPlay handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS VODPlay_FindByXcon(
                        _in_  XCONNECTION xcon,
						_out_ VOD_PLAY_HANDLE * pVODPlay_handle);
/*!<
  \Description: Find a VODPlay by its xconnection //?? probably don't need prev parameter for VODPlays.
    this API allows to find all on the xconn, one at a time
  \Parameters:
      \- xcon : xconnection
      \- prev_VODPlay_handle : VODPlay handle returned in a previous call to this API, or
	    VOD_PLAY_HANDLE_ILLEGAL to find the first VODPlay
      \- pVODPlay_handle : pointer to the returned VODPlay handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_FindByDest(	_in_ XLOCATOR			*pDest,
									_out_ XULONG				*pNum_VODPlay_handles,
									_out_ VOD_PLAY_HANDLE	*pVODPlay_handle_buf );
/*!<
  \Description: Find a VODPlay by its destination
    this API allows to find each of the VODPlays on the destination, one at a time.
  \Parameters:
      \- pDest : destination
      \- prev_VODPlay_handle : VODPlay handle returned in a previous call to this API, or
	    VOD_PLAY_HANDLE_ILLEGAL to find the first VODPlay
      \- pVODPlay_handle : pointer to the returned VODPlay handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS VODPlay_FindByProgram(_in_  XPROGRAM_ID prog_id,
									  _in_  VOD_PLAY_HANDLE prev_VODPlay_handle,
									  _out_ VOD_PLAY_HANDLE * pVODPlay_handle);

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetHandles(_in_  XULONG max_num,
									 _out_ VOD_PLAY_HANDLE * pVODPlay_handles,
									 _out_ XULONG *pNum_handles);
/*!<
  \Description: Return all VODPlay handles.
  \Parameters:
      \- max_num : maximum number of handles (array size).
      \- pVODPlay_handles : array containing VODPlay handles
      \- pNum_handles : number of returned handles.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_IsTriggerForLED(_in_ VOD_PLAY_HANDLE VODPlay_handle, _out_ XBOOL *pIs_trigger);
/*!<
  \Description: Checks if the VOD Play should impact the LEDs.
  \Parameters:
		handle - the VODPlay handle for which the test is made.
		pIstrigger - whether the VOD Play should impact the LEDs.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL VODPlay_GetIsVODPlayDisabled(void);
/*!<
  \Description:
  \Parameters:
  \Returns: XTRUE indicates VODPlay disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_SetIsVODPlayDisabled( _in_ XBOOL new_value);
/*!<
  \Description:
  \Parameters: XBOOL to set if VODPlay disabled
  \Returns:
\*===========================================================================*/


#endif /* _VOD_PLAY_H_ */
