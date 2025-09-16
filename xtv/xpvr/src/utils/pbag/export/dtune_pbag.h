/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Dtune Parameter Bag User include file

  ===========================================================================
  \File       : dtune_pbag.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _DTUNE_PBAG_H_
#define _DTUNE_PBAG_H_

#include "xtvtypes.h"
#include "pbag.h"

/* Types */

PUBFUNC XSTATUS Dtune_Pbag_Create(PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a Dtune Pbag.
  \Parameters:
      \- pHandle: the new handle to the dtune pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Dtune_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a copy of the Dtune Pbag and return a handle to the copy.
  \Parameters:
      \- source_handle: handle to dtune pbag to copy
	  \- pHandle: new handle to
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Dtune_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a clone of the Dtune Pbag handle.
  \Parameters:
      \- source_handle: handle to dtune pbag
	  \- pHandle: new handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Dtune_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Dtune Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to dtune pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS Dtune_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted, and that it matches the tag type PBAG_TAG_DTUNE.
  \Parameters:
      \- handle: handle to dtune pbag
	  \- pIsValid: XTRUE if the handle is a valid Dtune Pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/********************************************************************/
/*						Parameter Set Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Dtune_Pbag_SetPriority(
					_in_ PBAG_HANDLE handle,
					_in_ E_JOB_PRIORITY   priority);

/********************************************************************/
/*						Parameter Get Functions						*/
/********************************************************************/
PUBFUNC XSTATUS Dtune_Pbag_GetPriority(
					_in_  PBAG_HANDLE handle, 
					_out_ E_JOB_PRIORITY *priority);
#endif
