/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Polymorphic Parameter Bag User include file.
			Use this extension ONLY when and API works with more than one type
			of Pbag AND ONLY if the type of Pbag is unknown at the time the Pbag
			operation is needed. Prefer instead only to use specific Pbag
			extensions (such as Live_Pbag). Losing type information in an API is
			usually a recipe for future bugs. Avoid it whenever possible.

  ===========================================================================
  \File       : polymorphic_pbag.h
  \Created    : June 7, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _POLYMORPHIC_PBAG_H_
#define _POLYMORPHIC_PBAG_H_

#include "xtvtypes.h"
#include "pbag.h"

/* Types */

PUBFUNC XSTATUS Polymorphic_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a copy of the Pbag and return a handle to the copy.
  \Parameters:
      \- source_handle: handle to pbag to copy
	  \- pHandle: new handle to
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Polymorphic_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a clone of the Pbag handle.
  \Parameters:
      \- source_handle: handle to live pbag
	  \- pHandle: new handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PUBFUNC XSTATUS Polymorphic_Pbag_Destroy(PBAG_HANDLE handle);
/*!<
  \Description: Destroy the Pbag handle (and possibly the underlying Pbag).
				The underlying Pbag is only destroyed if there are no other
				handles referring to it.
  \Parameters:
      \- handle: handle to pbag
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/* Verification */
PUBFUNC XSTATUS Polymorphic_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted.
  \Parameters:
      \- handle: handle to pbag
	  \- pIsValid: XTRUE if the handle is a valid Pbag of any type.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK, but *isValid will be XFALSE)
\*===========================================================================*/

/* Run Type Typing */
PUBFUNC XSTATUS Polymorphic_Pbag_GetTag(PBAG_HANDLE handle, PBAG_TAG *pTag);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, that the handle is not
				corrupted.
  \Parameters:
      \- handle: handle to pbag
	  \- pTag: The Tag type of the Pbag referred to by this handle.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/
#endif
