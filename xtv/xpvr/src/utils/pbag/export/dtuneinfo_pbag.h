/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Dtune Info Parameter Bag User include file

  ===========================================================================
  \File       : dtuneinfo_pbag.h
  \Created    : Jan 17, 2007
  \Author     : M.Pfeffer, L.Rosin
  ===========================================================================
  \*****************************************************************************/
#ifndef _DTUNEINFO_PBAG_H_
#define _DTUNEINFO_PBAG_H_

#include "xtvtypes.h"
#include "pbag.h"

PUBFUNC XSTATUS DtuneInfo_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Dtune Info Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to dtune pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS DtuneInfo_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted, and that it matches the tag type PBAG_TAG_DTUNEINFO.
  \Parameters:
      \- handle: handle to dtune info pbag
	  \- pIsValid: XTRUE if the handle is a valid DtuneInfo Pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/********************************************************************/
/*						Parameter Set Functions						*/
/********************************************************************/

PUBFUNC XSTATUS DtuneInfo_Pbag_CreateFullPbag(
					PBAG_HANDLE			*pHandle,
					XPVR_DTUNE_STATUS	dtune_status);

/********************************************************************/
/*						Parameter Get Functions						*/
/********************************************************************/
PUBFUNC XSTATUS DtuneInfo_Pbag_GetStatus(
					_in_  PBAG_HANDLE handle,
					_out_ XPVR_DTUNE_STATUS *pDtune_status );
#endif
