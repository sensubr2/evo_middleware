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

#ifndef _PPLAY_H_
#define _PPLAY_H_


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
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* A playback handle */
#ifdef ENABLE_LP64_SUPPORT
typedef intptr_t PPLAY_HANDLE;
#define PPLAY_HANDLE_ILLEGAL (-1L)	/* illegal playback handle value */
#else
typedef int PPLAY_HANDLE;
#define PPLAY_HANDLE_ILLEGAL (-1)	/* illegal playback handle value */
#endif



/* Maximum number of play sessions */
#define PPLAY_MAX_HANDLES_NUM 5

/* Maximum number of playback sessions per destination */
#define PPLAY_MAX_NUM_OF_HANDLES_PER_DEST 3

/* error codes */
#define PPLAY_MODULE 110

#define PPLAY_ERR_PARAM_ERROR X_ERR_CREATE(PPLAY_MODULE, XSTATUS_INVALID_PARAMS, "play: Bad parameters")
#define PPLAY_ERR_NOT_FOUND   X_ERR_CREATE(PPLAY_MODULE, XSTATUS_NO_MATCH, "play: no matching handle found")
#define PPLAY_ERR_NOT_RUNNING   X_ERR_CREATE(PPLAY_MODULE, XSTATUS_CONNECTION_ISNT_USED, "play: connection is not running")
#define PPLAY_ERR_ALREADY_PLAYING   X_ERR_CREATE(PPLAY_MODULE, XSTATUS_CONNECTION_IS_USED, "play: program is already playing")
#define PPLAY_ERR_IN_TRANSITION  X_ERR_CREATE(PPLAY_MODULE, XSTATUS_IN_TRANSITION, "play: connection is in transition")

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
PUBFUNC XSTATUS PPlay_Init(_in_ XSYSTEM_MODE_BITMASK mode);
/*!<
  \Description: Initialize module
  \Parameters:
      \- mode : to indicate the current system mode
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPlay_Term(_in_ XBOOL term_fsm);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- term_fsm : indicates if play fsm should be terminated or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPlay_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS PPlay_IsTriggerForLED(_in_ PPLAY_HANDLE play_handle, _out_ XBOOL *pIs_trigger);

/*===========================================================================*/
PUBFUNC XSTATUS PPlay_Notify(_in_  E_PSC_EVENT event,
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
PUBFUNC XSTATUS PPlay_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC STATUS PPlay_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin );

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


PUBFUNC STATUS PPlay_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason );

PUBFUNC XSTATUS Play_StopInternal(_in_  PPLAY_HANDLE play_handle);


/*===========================================================================*/
PUBFUNC STATUS PPlay_SetSpeed(_in_  PLAYER_SESSION_HANDLE pHandle,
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
PUBFUNC STATUS PPlay_SetPosition(_in_  PLAYER_SESSION_HANDLE pHandle,
 						_in_  PLAYER_OFFSET pos_origin,
 						_in_  XLONG  pos_in_ms);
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

PUBFUNC STATUS PPlay_GetPosition(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _out_ XLONG  *pPosition_in_ms);
PUBFUNC STATUS PPlay_GetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _out_ PLAYER_CONFIG_PARAM  *pConfigpConfig);
PUBFUNC STATUS PPlay_GetSpeed(_in_    PLAYER_SESSION_HANDLE pHandle,
							  _out_ XLONG  *pSpeed);

PUBFUNC STATUS PPLAY_ExecuteCmd( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data);

/*===========================================================================*/
//PUBFUNC XSTATUS Play_SetStopMode(_in_  PLAY_HANDLE play_handle,
	//		  	_in_  XSTOP_MODE stop_mode);
/*!<
  \Description: Set the stop mode
  \Parameters:
      \- play_handle : playback handle
      \- stop_mode   : stop mode to set
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
//PUBFUNC XSTATUS Play_GetState(_in_  PLAY_HANDLE play_handle,
//                                _out_ PLAY_STATE *pPlay_state);
/*!<
  \Description: Get the playback state
  \Parameters:
      \- play_handle : playback handle
      \- pPlay_state : pointer to the returned playback state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPlay_GetProgram(_in_  PPLAY_HANDLE play_handle,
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
PUBFUNC XSTATUS PPlay_GetXcon(_in_  PPLAY_HANDLE play_handle,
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
PUBFUNC XSTATUS PPlay_GetDest(_in_  PPLAY_HANDLE play_handle,
							 _out_ XLOCATOR  *pDest);
/*!<
  \Description: Get the playback destination
  \Parameters:
      \- play_handle : playback handle
      \- pDest : pointer to the returned destination
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS PPlay_GetHandles(_in_  XULONG max_num,
									 _out_ PPLAY_HANDLE * pplay_handles,
									 _out_ XULONG *pNum_handles);
PUBFUNC XSTATUS PPlay_GetFileName(_in_  PPLAY_HANDLE play_handle,
 									_out_ XUCHAR  *pFile_name);

PUBFUNC XSTATUS PPlay_GetFileFullPath(_in_  PPLAY_HANDLE play_handle,
                                 _out_ XUCHAR  *pFull_path_name);

PUBFUNC XSTATUS PPlay_FindByProgram(_in_  XPROGRAM_ID prog_id,
								   _in_  PPLAY_HANDLE prev_play_handle,
								   _out_ PPLAY_HANDLE * pPlay_handle);

PUBFUNC XSTATUS PPlay_UpdateRBProgId(_in_  PPLAY_HANDLE play_handle,
                                 _in_ XPROGRAM_ID        prog_id);

PUBFUNC XSTATUS PPlay_FindByDest(_in_  XLOCATOR  *pDest,
								 _out_ XULONG		*pNum_Play_handles,
								 _out_ PPLAY_HANDLE	*pPlay_handle_buf );

PUBFUNC XSTATUS PPlay_FindByXcon(
                        _in_  XCONNECTION xcon,
 						_in_  PPLAY_HANDLE prev_play_handle,
						_out_ PPLAY_HANDLE * pPlay_handle);
PUBFUNC XSTATUS PPlay_IsMRDVR(_in_ PPLAY_HANDLE play_handle,
							 _out_ XBOOL *is_mrdvr);
PUBFUNC XSTATUS PPlay_IsAbrVod(_in_ PPLAY_HANDLE play_handle, _out_ XBOOL *is_abrVod);

PUBFUNC XSTATUS PPlay_GetABRconfigParams(PPLAY_HANDLE play_handle, XCONN_EXT_INFO *xconn_ext_info) ;

PUBFUNC XSTATUS PPlay_isMANREC(PPLAY_HANDLE play_handle, XBOOL * isManRec);

PUBFUNC XSTATUS PPlay_sessionisRB(PPLAY_HANDLE play_handle,XBOOL *isRB);

PUBFUNC XSTATUS PPlay_GetStreamDefinitionType(PPLAY_HANDLE play_handle, XSTREAM_DEFINITION_TYPE *streamDefinitionType);

PUBFUNC XSTATUS PPlay_GetInitialPosition(_in_  PPLAY_HANDLE play_handle,
                 _out_  XBOOL * isResumed, _out_ XDURATION  *pPosition_in_ms);

PUBFUNC XSTATUS PPlay_SetTriggerOffset(
						_in_  PPLAY_HANDLE play_handle,
 						_in_  XDURATION  pos_in_ms,
 						_in_  XPOSITION_OFFSET pos_origin );
PUBFUNC STATUS PPlay_SetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _out_ PLAYER_CONFIG_PARAM  *pConfigpConfig);

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS PPlay_GetLicense(
				_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS PPlay_SetLicense(_in_  XCONNECTION xcon,
                                _in_ DRM_LICENSE_INFO *drm_info);
#endif

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
PUBFUNC XSTATUS PPlay_GetFusionVfileLocator(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS PPlay_GetFusionFileDuration(_in_  XCONNECTION xcon,
                _out_ XDURATION*       duration);


#endif

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
PUBFUNC XSTATUS PPlay_SetTriggerOffsetEx(
                        _in_  PPLAY_HANDLE              play_handle,
                        _in_  XDURATION                 position_in_secs,
                        _in_  XPOSITION_OFFSET          pos_origin,
                        _in_  XUSHORT                   user_param,
                        _in_  XPVR_OFFSET_NOTIFY_TYPE   notify_type );
#endif /* XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT */

PUBFUNC XSTATUS PPlay_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info);

#endif /* _PLAY_H_ */
