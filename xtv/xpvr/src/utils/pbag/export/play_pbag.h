/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play Parameter Bag User include file

  ===========================================================================
  \File       : play_pbag.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PLAY_PBAG_H_
#define _PLAY_PBAG_H_

#include "pvr_common.h"
#include "pbag.h"

/* Types */

PUBFUNC XSTATUS Play_Pbag_Create(PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a Play Pbag.
  \Parameters:
      \- pHandle: the new handle to the play pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Play_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a copy of the Play Pbag and return a handle to the copy.
  \Parameters:
      \- source_handle: handle to play pbag to copy
	  \- pHandle: new handle to
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Play_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a clone of the Play Pbag handle.
  \Parameters:
      \- source_handle: handle to play pbag
	  \- pHandle: new handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Play_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Play Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to play pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS Play_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *isValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted, and that it matches the tag type PBAG_TAG_PLAY.
  \Parameters:
      \- handle: handle to play pbag
	  \- isValid: XTRUE if the handle is a valid Play Pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/********************************************************************/
/*						Parameter Set Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Play_Pbag_SetSpeed(PBAG_HANDLE handle, XLONG speed);

PUBFUNC XSTATUS Play_Pbag_SetPosition(
		_in_ PBAG_HANDLE handle,
		_in_ XPOSITION_OFFSET origin,		/*!< The point from which the position_in_ms is derived */
		_in_ XLONG position_in_ms); 		/*!< The offset from which to play (in milliseconds) */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_Set_End_Position(
        _in_ PBAG_HANDLE handle,
        _in_ XLONG end_position_in_ms);

#endif
PUBFUNC XSTATUS Play_Pbag_SetIsPreviewMode(
		_in_ PBAG_HANDLE handle,
		_in_ XBOOL isPreviewMode);

PUBFUNC XSTATUS Play_Pbag_SetLedMode(
		_in_ PBAG_HANDLE handle,
		_in_ XLED_MODE led_mode);

PUBFUNC XSTATUS Play_Pbag_SetStopMode(
		_in_ PBAG_HANDLE handle,
		_in_ XSTOP_MODE stop_mode);

PUBFUNC XSTATUS Play_Pbag_SetDecoderType(
		_in_ PBAG_HANDLE handle,
		_in_ XDECODER_TYPE XDECODER_TYPE);

PUBFUNC XSTATUS Play_Pbag_SetProgramType(
		_in_ PBAG_HANDLE handle,
		_in_ XPVR_PLAY_PROGRAM_TYPE program_type);

PUBFUNC XSTATUS Play_Pbag_SetProgID(
		_in_ PBAG_HANDLE  handle,
		_in_ XPROGRAM_ID prog_id);

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_SetrbHandle(
        _in_ PBAG_HANDLE handle,
        _in_ XULONG pRbHandle);
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_Set_is_playback_of_content_from_rb(
        _in_ PBAG_HANDLE handle,
        _in_ XBOOL is_playback_of_content_from_rb);
#endif


PUBFUNC XSTATUS Play_Pbag_SetOfferID(_in_ PBAG_HANDLE  handle, _in_ XULONG offer_id);
PUBFUNC XSTATUS Play_Pbag_SetDRMFlags(_in_ PBAG_HANDLE  handle, _in_ XUSHORT drmFlags);
PUBFUNC XSTATUS Play_Pbag_SetHFCEM(_in_ PBAG_HANDLE  handle, _in_ HFECM_TYPE* phfecm);
PUBFUNC XSTATUS Play_Pbag_SetContentID(_in_ PBAG_HANDLE  handle, _in_ XUCHAR* content_id,int len);

PUBFUNC XSTATUS Play_Pbag_CreateFromPlayConfig(PBAG_HANDLE *pHandle, XPVR_PLAY_CONFIG *pPlayConfig);


#ifdef XTVSER_FEATURE_DRM_ABR_VOD
PUBFUNC XSTATUS Play_Pbag_SetPhysicalContentID(_in_ PBAG_HANDLE  handle, _in_ PHYSICAL_CONTENT_ID *physicalContentID);
PUBFUNC XSTATUS Play_Pbag_SetDeliveryType(_in_ PBAG_HANDLE  handle, _in_ XULONG delivery_type);
#endif

PUBFUNC XSTATUS Play_Pbag_CreateFullPbag(
					PBAG_HANDLE *pHandle,
					XLONG speed,
					XPOSITION_OFFSET origin,
					XDURATION position_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
					XDURATION user_last_viewed_position_in_ms,
					XDURATION end_position_in_ms,
#endif
					XBOOL is_preview_mode,
					XLED_MODE 			led_mode,
					XSTOP_MODE 			stop_mode
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
					,XULONG rbHandle,
					XBOOL is_playback_of_content_from_rb
#endif
                    );


/********************************************************************/
/*						Parameter Get Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Play_Pbag_GetSpeed(
		_in_  PBAG_HANDLE handle,
		_out_ XLONG *pSpeed);

PUBFUNC XSTATUS Play_Pbag_GetPosition(
		_in_  PBAG_HANDLE handle,
		_out_ XPOSITION_OFFSET *pOrigin,
		_out_ XLONG *pPosition_in_ms);
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetEndPosition(
        _in_  PBAG_HANDLE handle,
        _out_ XDURATION *pEnd_position);
#endif
PUBFUNC XSTATUS Play_Pbag_GetIsPreviewMode(
		_in_  PBAG_HANDLE handle,
		_out_ XBOOL *pIsPreviewMode);

PUBFUNC XSTATUS Play_Pbag_GetLedMode(
		_in_ PBAG_HANDLE,
		_out_ XLED_MODE *pLedMode);

PUBFUNC XSTATUS Play_Pbag_GetStopMode(
		_in_ PBAG_HANDLE,
		_out_ XSTOP_MODE *pStopMode);
PUBFUNC XSTATUS Play_Pbag_GetDecoderType(
		_in_  PBAG_HANDLE handle,
		_out_ XDECODER_TYPE *decoder_type);

PUBFUNC XSTATUS Play_Pbag_GetProgramType(
		_in_  PBAG_HANDLE handle,
		_out_ XPVR_PLAY_PROGRAM_TYPE *program_type);

PUBFUNC XSTATUS Play_Pbag_GetProgID(
		_in_ PBAG_HANDLE  handle,
		_out_ XPROGRAM_ID *prog_id);
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetrbHandle(
        _in_  PBAG_HANDLE handle,
        _out_ XULONG *pRbHandle);
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetBoundaryPBInformation(
                    _in_  PBAG_HANDLE   handle,
                    _out_ XULONG     *p_rb_handle,
                    _out_ XDURATION     *p_start_offset_in_ms,
                    _out_ XDURATION     *p_last_viewed_offset_in_ms,
                    _out_ XDURATION     *p_end_offset_in_ms );
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetIs_playback_of_content_from_rb(
                    _in_  PBAG_HANDLE handle,
                    _out_ XBOOL *pIs_playback_of_content_from_rb);
#endif


PUBFUNC XSTATUS Play_Pbag_GetAll(
	    _in_  PBAG_HANDLE handle,
		_out_ XLONG *pSpeed,
		_out_ XPOSITION_OFFSET *pOrigin,
		_out_ XDURATION *pPosition_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		_out_ XDURATION *pEnd_position,
#endif
		_out_ XBOOL *pIsPreviewMode,
		_out_ XLED_MODE 		*pLedMode,
		_out_ XSTOP_MODE 		*pStopMode
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		,_out_ XULONG *pRbHandle,
		_out_  XBOOL  *pIs_playback_of_content_from_rb
#endif
         );

PUBFUNC XSTATUS Play_Pbag_GetAllSetItems(
	    _in_  PBAG_HANDLE		handle,
		_out_ XLONG				*pSpeed,
		_out_ XBOOL				*pSpeed_isSet,
		_out_ XPOSITION_OFFSET	*pOrigin,
		_out_ XBOOL				*pOrigin_isSet,
		_out_ XDURATION			*pPosition_in_ms,
		_out_ XBOOL				*pPosition_in_ms_isSet,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		_out_ XDURATION			*pEnd_position,
		_out_ XBOOL				*pEnd_position_in_ms_isSet,
#endif
		_out_ XBOOL				*pIsPreviewMode,
		_out_ XBOOL				*pIsPreviewMode_isSet,
		_out_ XLED_MODE			*pLedMode,
		_out_ XBOOL				*pLedMode_isSet,
		_out_ XSTOP_MODE		*pStopMode,
		_out_ XBOOL				*pStopMode_isSet
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		,_out_ XULONG            *pRbHandle,
		_out_ XULONG            *pRbHandle_isSet,
	    _out_ XBOOL             *pIs_recorded_play_back,
		_out_ XBOOL             *pIs_recorded_play_back_isSet

#endif
        );

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
PUBFUNC XSTATUS Play_Pbag_GetAbrVodFields(
	    _in_  PBAG_HANDLE		handle,
		_out_ XULONG				*pOffer_id,
		_out_ XUSHORT	*pDrm_Flags,
		_out_ XUCHAR*	pContent_id,
		_out_ XUCHAR* pContent_id_length,
		_out_ HFECM_TYPE*	phfcem,
		_out_ PHYSICAL_CONTENT_ID *pPhysical_content_id,
		_out_ XLONG *pInitial_playback_position,
		_out_ XULONG *pDelivery_type );

#else

PUBFUNC XSTATUS Play_Pbag_GetAbrVodFields(
	    _in_  PBAG_HANDLE		handle,
		_out_ XULONG				*pOffer_id,
		_out_ XUSHORT	*pDrm_Flags,
		_out_ XUCHAR*	pContent_id,
		_out_ XUCHAR* pContent_id_length,
		_out_ HFECM_TYPE*	phfcem
);


#endif

PUBFUNC XSTATUS Play_Pbag_SetRemoteLoggingContent(_in_ PBAG_HANDLE handle,  _in_ XUCHAR* ex_content_logging_details, _in_ XULONG num_of_bytes);
PUBFUNC XSTATUS Play_Pbag_GetRemoteLoggingContent(_in_ PBAG_HANDLE handle, _out_ XUCHAR* ex_content_logging_details);

#endif
