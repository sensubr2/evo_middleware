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
#include "pbag.h"

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* A playback handle */
#ifdef ENABLE_LP64_SUPPORT
typedef intptr_t PLAY_HANDLE;
#else
typedef int PLAY_HANDLE;
#endif

#ifdef ENABLE_LP64_SUPPORT
#define PLAY_HANDLE_ILLEGAL (-1L)	/* illegal playback handle value */
#else
#define PLAY_HANDLE_ILLEGAL (-1)	/* illegal playback handle value */
#endif

/* Maximum number of playback sessions */
#define PLAY_MAX_HANDLES_NUM 5

/* Maximum number of playback sessions per destination */
#define PLAY_MAX_NUM_OF_HANDLES_PER_DEST 3

#define PLAY_MAX_NUM_OF_HANDLES_PER_SRC 2
/* error codes */
#define PLAY_MODULE 29

#define PLAY_ERR_PARAM_ERROR X_ERR_CREATE(PLAY_MODULE, XSTATUS_INVALID_PARAMS, "play: Bad parameters")
#define PLAY_ERR_NOT_FOUND   X_ERR_CREATE(PLAY_MODULE, XSTATUS_NO_MATCH, "play: no matching handle found")
#define PLAY_ERR_NOT_RUNNING   X_ERR_CREATE(PLAY_MODULE, XSTATUS_CONNECTION_ISNT_USED, "play: connection is not running")
#define PLAY_ERR_ALREADY_PLAYING   X_ERR_CREATE(PLAY_MODULE, XSTATUS_CONNECTION_IS_USED, "play: program is already playing")
#define PLAY_ERR_IN_TRANSITION  X_ERR_CREATE(PLAY_MODULE, XSTATUS_IN_TRANSITION, "play: connection is in transition")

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
PUBFUNC XSTATUS Play_Init(_in_ XSYSTEM_MODE_BITMASK mode);
/*!<
  \Description: Initialize module
  \Parameters:
      \- mode : to indicate the current system mode
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Term(_in_ XBOOL term_fsm);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- term_fsm : indicates if play fsm should be terminated or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS Play_ReleaseFsm(void);
/*!<
  \Description: Release all Play resources before relesing the XTV manager memory.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif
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

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PRVFUNC XSTATUS RBHandleRBEvent (_in_ E_PSC_EVENT event,
			                     _in_ PSC_EVENT_DATA *pEventData);

#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
/*===========================================================================*/
PUBFUNC XBOOL Play_IsContentPlayedFromRB (_in_ XCONNECTION xconn );
/*!<
  \Description: Returns whether the playback is playback of content from RB or normal playback
  \Parameters: xconn : xconn of the playback
  \Returns: XTRUE if the playback is playback of content from RB or else returns XFALSE
\*===========================================================================*/

#endif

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
			  _in_  PBAG_HANDLE pbag_handle,
			  _in_ 	XBOOL is_rb_playback,
 			  _out_ PLAY_HANDLE *pPlay_handle);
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

/*===========================================================================*/


PUBFUNC XSTATUS Play_StartProgramEx(
						   _in_  XLOCATOR		 *pSrc,
						   _in_  XLOCATOR 	     *pDest,
						   _in_  PBAG_HANDLE pbag_handle,
						   _out_ PLAY_HANDLE *pPlay_handle);
/*!<
  \Description: Start MRDVR playback
  @param[in] pSrc         Reference to the content to be viewed. Contains ARA URI as a file locator for play pbag program_type MRDVR and NULL for LOCAL.
  @param[in] pDest    		  Reference for the destination where the event will be viewed.
  @param[in] pbag_handle :play pbag handle
  @param[out] pPlay_handle : pointer to the returned playback handle

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Stop(_in_  PLAY_HANDLE play_handle);
/*!<
  \Description: Stop a playback
  \Parameters:
      \- play_handle : playback handle
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_ConfigUpdate(XCONNECTION xconn, PBAG_HANDLE handle);
/*!<
  \Description: Reconfigure a playback
  \Parameters:
      \- xconn : xconnection to reconfigure
	  \- handle : parameters to update in the playback(s) on the xconn
  \Returns: XSTATUS_OK on successful completion
		XSTATUS_ASYNCHRONOUS if the action will be completed asynchronously
        other XSTATUS value if error occured
	Note: This function updates asynchronously (e.g. speed, position)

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
PUBFUNC XSTATUS Play_SetTriggerOffset(
						_in_  PLAY_HANDLE play_handle,
 						_in_  XDURATION  pos_in_ms,
 						_in_  XPOSITION_OFFSET pos_origin,
 						_in_  XUSHORT	user_param,
 						_in_  XPVR_OFFSET_NOTIFY_TYPE		notify_type );
/*!<
  \Description: Register for play position notification
  \Parameters:
      \- play_handle : handle to play instance
      \- pos_in_ms : position value in seconds
      \- pos_origin : from where the offset means
      \- user_param : user parameter returned during callback
      \- repeat : whether monitoring is required to be repeated
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetStopMode(_in_  PLAY_HANDLE play_handle,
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
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_GetCurrentPlayPoint(_in_  PLAY_HANDLE play_handle,
                                         _out_ XDURATION  *current_play_point);
/*!<
  \Description: Get the current play position
  \Parameters:
      \- play_handle : playback handle
      \- current_play_point : pointer to the returned current play position in millisecs
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured

/*===========================================================================*/
#endif
PUBFUNC XSTATUS Play_GetInitialPosition(_in_  PLAY_HANDLE play_handle,
                                 _out_ XDURATION  *pPosition_in_ms);
/*!<
  \Description: Get the initial playback position
  \Parameters:
      \- play_handle : playback handle
      \- pPosition_in_ms : pointer to the returned playback position in millisecs (relative to file start)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS Play_GetOffsetAndRecordTime(_in_  PLAY_HANDLE play_handle,
											_out_ XLONG	*pOffset,
											_out_ XTIME	*pRecord_time);
/*!<
  \Description: Get the playback recording time
  \Parameters:
      \- play_handle : playback handle
      \- pOffset : pointer to the returned playback position
	  \- pRecord_time : pointer to the recording time for the current playback position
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
PUBFUNC XSTATUS Play_GetFileFullPath(_in_  PLAY_HANDLE play_handle,
                                 _out_ XUCHAR  *pFull_path_name);
/*!<
  \Description: Get the playback full path name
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
PUBFUNC XSTATUS Play_FindBySrc(_in_  XLOCATOR  *pSrc,
									 _out_ XULONG		*pNum_Play_handles,
									 _out_ PLAY_HANDLE	*pPlay_handle_buf );
PUBFUNC XSTATUS Play_GetDecoderType_BySrcLoc(_in_	XLOCATOR	*pSrc,
							XDECODER_TYPE	*decoder_type );
PUBFUNC XSTATUS Play_FindByDest(_in_  XLOCATOR  *pDest,
								 _out_ XULONG		*pNum_Play_handles,
								 _out_ PLAY_HANDLE	*pPlay_handle_buf );
/*!<
  \Description: Find playbacks by their destination
  \Parameters:
      \- pDest : destination
      \- pNum_Play_handles : number of playback handles returned
      \- pPlay_handle_buf : pointer to the returned playback handles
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
PUBFUNC XSTATUS Play_IsMRDVR(_in_ PLAY_HANDLE play_handle,
							 _out_ XBOOL *is_mrdvr);
/*!<
  \Description: Return wether play back is MRDVR.
  \Parameters:

      \- play_handle : array containing playback handles
      \- is_mrdvr : Is the paly is MRDVR
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS Play_IsAbrVod(_in_ PLAY_HANDLE play_handle, _out_ XBOOL *is_abrVod);


/*===========================================================================*/
PUBFUNC XSTATUS Play_IsTriggerForLED(_in_ PLAY_HANDLE play_handle, _out_ XBOOL *pIs_trigger);
/*!<
  \Description: Checks if the playback should impact the LEDs.
  \Parameters:
		handle - the playback handle for which the test is made.
		pIstrigger - whether the playback should impact the LEDs.
  \Returns:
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
PUBFUNC XSTATUS Play_StartProgramABRVOD( _in_  XLOCATOR		 *pSrc,
						   _in_  XLOCATOR 	     *pDest,
						   _in_  PBAG_HANDLE pbag_handle,
						   _in_  XPROGRAM_ID prog_id,
						   _out_ PLAY_HANDLE *pPlay_handle);


/*!<
  \Description: Start playback of ABRVOD
  \Parameters:
  	  \- pSrc: source locator.
  	  \- pDest: destination locator.
  	  \- pbag_handle: play pbag handle. handle used to get the pbag values before start the playback.
      \- prog_id : program id not used.
      \- pPlay_handle : pointer to the returned playback handle
      \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS Play_GetStreamDefinitionType(_in_ PLAY_HANDLE play_handle,
							 _out_ XSTREAM_DEFINITION_TYPE *streamDefinitionType);
/*!<
  \Description: Gets Stream Definition Type property.
  \Parameters:
      \- play_handle : array containing playback handles
      \- streamDefinitionType : Stream Definition Type
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

#ifdef XTVSER_FEATURE_DRM_ABR_VOD

PUBFUNC XSTATUS Play_GetABRconfigParams(_in_ PLAY_HANDLE play_handle, _out_ XCONN_EXT_INFO *xconn_ext_info);

/*!<
  \Description: Get the ABR configuration parameters.
  \Parameters:
  \- play_handle: play back handle.
  \- xconn_ext_info: contains ABR configuration parameters, and those values are set from play session.
  \- Returns: XSTATUS_OK on successful completion
     other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

#endif
PUBFUNC XSTATUS Play_sessionisRB(PLAY_HANDLE play_handle, XBOOL * isRB);

/*!<
  \Description:
  \Parameters: XBOOL to set if playback is in RB.
  \Returns: XSTATUS


\*===========================================================================*/
PUBFUNC XSTATUS play_sessionisMANREC(PLAY_HANDLE play_handle, XBOOL * isManRec);

/*!<
  \Description:
  \Parameters: XBOOL to set if playback in a manual record content.
  \Returns: XSTATUS


\*===========================================================================*/
PUBFUNC XSTATUS play_IsResumed(PLAY_HANDLE play_handle, XBOOL * isResumed);

/*!<
  \Description:
  \Parameters: XBOOL to set if playback in a manual record content.
  \Returns: XSTATUS


\*===========================================================================*/
PUBFUNC XSTATUS play_sessionisMRDVR(PLAY_HANDLE play_handle, XBOOL * isMRDVR);

/*!<
  \Description:
  \Parameters: XBOOL to set if playback is an mrdvr playback.
  \Returns: XSTATUS

\*===========================================================================*/

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS Play_GetLicense(
				_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS Play_SetLicense(_in_  XCONNECTION xcon,
                                _in_ DRM_LICENSE_INFO *drm_info);

#endif
PUBFUNC XSTATUS Play_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS Play_GetRemotePlaybackDetails(_in_  PLAY_HANDLE play_handle,
                                _out_ XPVR_REMOTE_PLAYBACK_DETAILS *remote_playback_detail);

#endif /* _PLAY_H_ */


PUBFUNC XSTATUS Play_GetCatalogHandle(_out_ XCATHANDLE *pCat_handle);

