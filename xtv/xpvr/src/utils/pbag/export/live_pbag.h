/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live Parameter Bag User include file

  ===========================================================================
  \File       : live_pbag.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _LIVE_PBAG_H_
#define _LIVE_PBAG_H_

#include "xtvtypes.h"
#include "pbag.h"

/* Types */

PUBFUNC XSTATUS Live_Pbag_Create(PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a Live Pbag.
  \Parameters:
      \- pHandle: the new handle to the live pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Live_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a copy of the Live Pbag and return a handle to the copy.
  \Parameters:
      \- source_handle: handle to live pbag to copy
	  \- pHandle: new handle to
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Live_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a clone of the Live Pbag handle.
  \Parameters:
      \- source_handle: handle to live pbag
	  \- pHandle: new handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Live_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Live Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to live pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS Live_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted, and that it matches the tag type PBAG_TAG_LIVE.
  \Parameters:
      \- handle: handle to live pbag
	  \- pIsValid: XTRUE if the handle is a valid Live Pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/********************************************************************/
/*						Parameter Set Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Live_Pbag_SetAction(
					_in_ PBAG_HANDLE handle,
					_in_ XULONG action );

PUBFUNC XSTATUS Live_Pbag_SetStrategy(
					_in_ PBAG_HANDLE handle,
					_in_ XULONG strategy );

PUBFUNC XSTATUS Live_Pbag_SetPriority(
					_in_ PBAG_HANDLE handle,
					_in_ E_JOB_PRIORITY priority );

PUBFUNC XSTATUS Live_Pbag_SetRunningPriority(
					_in_ PBAG_HANDLE handle,
					_in_ E_JOB_PRIORITY running_priority );

PUBFUNC XSTATUS Live_Pbag_SetSpecificPhysicalTuner(
					_in_ PBAG_HANDLE handle,
					_in_ int specific_physical_tuner );

PUBFUNC XSTATUS Live_Pbag_SetStopMode(
					_in_ PBAG_HANDLE handle,
					_in_ XSTOP_MODE stop_mode );

PUBFUNC XSTATUS Live_Pbag_SetSpeed(
					_in_ PBAG_HANDLE handle,
					_in_ XLONG speed);

PUBFUNC XSTATUS Live_Pbag_SetDecoderType(
					_in_ PBAG_HANDLE handle,
					_in_ XDECODER_TYPE dec_type);

#ifdef ENABLE_LP64_SUPPORT
PUBFUNC XSTATUS Live_Pbag_SetLiveType(
					_in_ PBAG_HANDLE handle,
					_in_ XLONG liveType);
#endif

PUBFUNC XSTATUS Live_Pbag_SetPosition(
					_in_ PBAG_HANDLE handle,
					_in_ XPOSITION_OFFSET origin, 
					_in_ XLONG position_in_ms);

/* This function cannot be used with Unified player since it does not support the passing of speed 
     and offset from the epg/engine*/
PUBFUNC XSTATUS Live_Pbag_CreateFromLiveConfig(PBAG_HANDLE *pHandle, XPVR_LIVE_CONFIG *pLiveConfig);

PUBFUNC XSTATUS Live_Pbag_CreateFullPbag(
					PBAG_HANDLE *pHandle,
					XULONG action,
					XULONG strategy,
					E_JOB_PRIORITY priority,
					E_JOB_PRIORITY running_priority,
					int specific_physical_tuner,
					XSTOP_MODE stop_mode,
					XLONG speed,
					XPOSITION_OFFSET origin,
					XDURATION position_in_ms,
					XULONG live_type);

/********************************************************************/
/*						Parameter Get Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Live_Pbag_GetAction(
					_in_  PBAG_HANDLE handle, 
					_out_ XULONG *pAction);

PUBFUNC XSTATUS Live_Pbag_GetStrategy(
					_in_  PBAG_HANDLE handle,
					_out_ XULONG *pStrategy );

PUBFUNC XSTATUS Live_Pbag_GetPriority(
					_in_  PBAG_HANDLE handle,
					_out_ E_JOB_PRIORITY *pPriority );

PUBFUNC XSTATUS Live_Pbag_GetRunningPriority(
					_in_  PBAG_HANDLE handle,
					_out_ E_JOB_PRIORITY *pRunning_priority );

PUBFUNC XSTATUS Live_Pbag_GetSpecificPhysicalTuner(
					_in_  PBAG_HANDLE handle,
					_out_ int *pSpecific_physical_tuner );

PUBFUNC XSTATUS Live_Pbag_GetStopMode(
					_in_  PBAG_HANDLE handle,
					_out_ XSTOP_MODE *pStop_mode );

PUBFUNC XSTATUS Live_Pbag_GetSpeed(
					_in_  PBAG_HANDLE handle, 
					_out_ XLONG *pSpeed);

PUBFUNC XSTATUS Live_Pbag_GetDecoderType(
					_in_ PBAG_HANDLE handle,
					_in_ XDECODER_TYPE *dec_type);

#ifdef ENABLE_LP64_SUPPORT
PUBFUNC XSTATUS Live_Pbag_GetLiveType(
					_in_  PBAG_HANDLE handle,
					_out_ XLONG *pLiveType);
#endif

PUBFUNC XSTATUS Live_Pbag_GetPosition(
					_in_  PBAG_HANDLE handle,
					_out_ XPOSITION_OFFSET *pOrigin,
					_out_ XLONG *pPosition_in_ms);

PUBFUNC XSTATUS Live_Pbag_GetAll(
					_in_  PBAG_HANDLE handle,
					_out_ XULONG *pAction,
					_out_ XULONG *pStrategy,
					_out_ E_JOB_PRIORITY *pPriority,
					_out_ E_JOB_PRIORITY *pRunning_priority,
					_out_ int *pSpecific_physical_tuner,
					_out_ XSTOP_MODE *pStop_mode,
					_out_ XLONG				*pSpeed,
					_out_ XPOSITION_OFFSET	*pOrigin,
					_out_ XDURATION			*pPosition_in_ms);

PUBFUNC XSTATUS Live_Pbag_GetAllSetItems(
					_in_  PBAG_HANDLE	handle,
					_out_ XULONG		*pAction,
					_out_ XBOOL			*pAction_flag,
					_out_ XULONG		*pStrategy,
					_out_ XBOOL			*pStrategy_flag,
					_out_ E_JOB_PRIORITY		*pPriority,
					_out_ XBOOL			*pPriority_flag,
					_out_ E_JOB_PRIORITY		*pRunning_priority,
					_out_ XBOOL			*pRunning_priority_flag,
					_out_ int			*pSpecific_physical_tuner,
					_out_ XBOOL			*pSpecific_physical_tuner_flag,
					_out_ XSTOP_MODE	*pStop_mode,
					_out_ XBOOL			*pStop_mode_flag,
					_out_ XLONG				*pSpeed,
					_out_ XBOOL				*pSpeed_isSet,
					_out_ XPOSITION_OFFSET	*pOrigin,
					_out_ XBOOL				*pOrigin_isSet,
					_out_ XDURATION			*pPosition_in_ms,
					_out_ XBOOL				*pPosition_in_ms_isSet,
					_out_ XULONG		    *pLive_type,
					_out_ XBOOL				*pLive_type_is_set,
                    _out_ XDECODER_TYPE      *pDecoder_type,
                    _out_ XBOOL      *pLive_decoder_type);

#endif
