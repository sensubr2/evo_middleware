/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RB Parameter Bag User include file

  ===========================================================================
  \File       : rb_pbag.h
  \Created    : October 30, 2008
  \Author     : Sonia Starik
  ===========================================================================
  \*****************************************************************************/
#ifndef _RB_PBAG_H_
#define _RB_PBAG_H_

#include "xtvtypes.h"
#include "pbag.h"

/* Types */

PUBFUNC XSTATUS Rb_Pbag_Create(PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a RB Pbag.
  \Parameters:
      \- pHandle: the new handle to the rb pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Rb_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a copy of the Rb Pbag and return a handle to the copy.
  \Parameters:
      \- source_handle: handle to rb pbag to copy
	  \- pHandle: new handle to
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Rb_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a clone of the Rb Pbag handle.
  \Parameters:
      \- source_handle: handle to rb pbag
	  \- pHandle: new handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Rb_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Rb Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to rb pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS Rb_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted, and that it matches the tag type PBAG_TAG_RB.
  \Parameters:
      \- handle: handle to rb pbag
	  \- pIsValid: XTRUE if the handle is a valid Rb Pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/********************************************************************/
/*						Parameter Set Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Rb_Pbag_SetSplitDuration(
					_in_ PBAG_HANDLE handle,
					_in_ XDURATION split_duration );

PUBFUNC XSTATUS Rb_Pbag_SetBufferSize(
					_in_ PBAG_HANDLE handle,
					_in_ XDURATION buffer_size );

PUBFUNC XSTATUS Rb_Pbag_SetTimerCutDuration(
					_in_ PBAG_HANDLE handle,
					_in_ XDURATION timer_cut_duration );




PUBFUNC XSTATUS Rb_Pbag_CreateFromRbConfig(PBAG_HANDLE *pHandle, XPVR_RB_CONFIG *pRbConfig);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Rb_Pbag_CreateFullPbag(
					PBAG_HANDLE *pHandle,
					XDURATION split_duration,
					XDURATION buffer_size,
					XDURATION timer_cut_duration,
                    XPVR_RB_CLIENT_PROFILE  ClientProfile,
                    XPVR_RB_ACCESS_MODE rb_access_mode);
#else

PUBFUNC XSTATUS Rb_Pbag_CreateFullPbag(
					PBAG_HANDLE *pHandle,
					XDURATION split_duration,
					XDURATION buffer_size,
					XDURATION timer_cut_duration);
#endif
/********************************************************************/
/*						Parameter Get Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Rb_Pbag_GetSplitDuration(
					_in_  PBAG_HANDLE handle,
					_out_ XDURATION *split_duration);

PUBFUNC XSTATUS Rb_Pbag_GetBufferSize(
					_in_  PBAG_HANDLE handle,
					_out_ XDURATION *buffer_size );

PUBFUNC XSTATUS Rb_Pbag_GetTimerCutDuration(
					_in_  PBAG_HANDLE handle,
					_out_ XDURATION *timer_cut_duration );

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT

PUBFUNC XSTATUS Rb_Pbag_GetAll(
                    _in_  PBAG_HANDLE handle,
                    _out_ XDURATION *split_duration,
                    _out_ XDURATION *buffer_size,
                    _out_   XDURATION *timer_cut_duration,
                    _out_   XPVR_RB_CLIENT_PROFILE *pClientProfile,
                    _out_   XPVR_RB_ACCESS_MODE *pAccessMode);

PUBFUNC XSTATUS Rb_Pbag_GetAllSetItems(
                    _in_  PBAG_HANDLE   handle,
                    _out_ XDURATION *split_duration,
                    _out_ XBOOL         *split_duration_flag,
                    _out_ XDURATION *buffer_size,
                    _out_ XBOOL         *buffer_size_flag,
                    _out_ XDURATION *timer_cut_duration,
                    _out_ XBOOL         *timer_cut_duration_flag,
                    _out_ XPVR_RB_CLIENT_PROFILE *pClientProfile,
                    _out_ XBOOL         *client_profile_flag,
                    _out_ XPVR_RB_ACCESS_MODE *pRBAccessMode,
                    _out_ XBOOL         *rb_access_mode_flag);

#else
PUBFUNC XSTATUS Rb_Pbag_GetAll(
					_in_  PBAG_HANDLE handle,
					_out_ XDURATION *split_duration,
					_out_ XDURATION *buffer_size,
					_out_ XDURATION *timer_cut_duration);

PUBFUNC XSTATUS Rb_Pbag_GetAllSetItems(
					_in_  PBAG_HANDLE	handle,
					_out_ XDURATION *split_duration,
					_out_ XBOOL			*split_duration_flag,
					_out_ XDURATION *buffer_size,
					_out_ XBOOL			*buffer_size_flag,
					_out_ XDURATION *timer_cut_duration,
					_out_ XBOOL			*timer_cut_duration_flag);
#endif

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT

PUBFUNC XSTATUS Rb_Pbag_GetClientProfile (_in_ PBAG_HANDLE handle, _out_ XPVR_RB_CLIENT_PROFILE *pClientProfile);

PUBFUNC XSTATUS Rb_Pbag_SetClientProfile(_in_ PBAG_HANDLE handle, _in_ XPVR_RB_CLIENT_PROFILE ClientProfile);

PUBFUNC XSTATUS Rb_Pbag_SetRBAccessMode(_in_ PBAG_HANDLE handle, _in_ XPVR_RB_ACCESS_MODE rb_access_mode);

PUBFUNC XSTATUS Rb_Pbag_GetRBAccessMode(_in_ PBAG_HANDLE handle, _out_ XPVR_RB_ACCESS_MODE *pRbAccessMode);


#endif

#endif
