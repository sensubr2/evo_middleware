/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live Info Parameter Bag User include file

  ===========================================================================
  \File       : liveinfo_pbag.h
  \Created    : July 22, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _LIVEINFO_PBAG_H_
#define _LIVEINFO_PBAG_H_

#include "xtvtypes.h"
#include "pbag.h"

PUBFUNC XSTATUS LiveInfo_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Live Info Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to live pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS LiveInfo_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted, and that it matches the tag type PBAG_TAG_LIVEINFO.
  \Parameters:
      \- handle: handle to live info pbag
	  \- pIsValid: XTRUE if the handle is a valid LiveInfo Pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/********************************************************************/
/*						Parameter Set Functions						*/
/********************************************************************/

PUBFUNC XSTATUS LiveInfo_Pbag_CreateFullPbag(
					PBAG_HANDLE			*pHandle,
					XLOCATOR			*pSrc,
					XLOCATOR			*pDest,
					XCONNECTION			xconn,
					XULONG				action,
					XULONG				strategy,
					XPVR_LIVE_STATUS	live_status,
					XLONG 				speed,
					XDURATION 			position_in_ms);

/********************************************************************/
/*						Parameter Get Functions						*/
/********************************************************************/
PUBFUNC XSTATUS LiveInfo_Pbag_GetSrc(
					_in_  PBAG_HANDLE handle,
					_out_ XLOCATOR *pSrc );

PUBFUNC XSTATUS LiveInfo_Pbag_GetDest(
					_in_  PBAG_HANDLE handle,
					_out_ XLOCATOR *pDest );

PUBFUNC XSTATUS LiveInfo_Pbag_GetXconn(
					_in_  PBAG_HANDLE handle,
					_out_ XCONNECTION *pXconn );

PUBFUNC XSTATUS LiveInfo_Pbag_GetAction(
					_in_  PBAG_HANDLE handle,
					_out_ XULONG *pAction );

PUBFUNC XSTATUS LiveInfo_Pbag_GetStrategy(
					_in_  PBAG_HANDLE handle,
					_out_ XULONG *pStrategy );

PUBFUNC XSTATUS LiveInfo_Pbag_GetStatus(
					_in_  PBAG_HANDLE handle,
					_out_ XPVR_LIVE_STATUS *pLive_status );

PUBFUNC XSTATUS LiveInfo_Pbag_GetSpeed(
					_in_  PBAG_HANDLE handle, 
					_out_ XLONG *pSpeed);

PUBFUNC XSTATUS LiveInfo_Pbag_GetPosition(
					_in_  PBAG_HANDLE handle,
					_out_ XLONG *pPosition_in_ms);

#endif
