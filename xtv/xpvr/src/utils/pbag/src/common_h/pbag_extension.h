/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Parameter Bag Library Extensions include file
			This file for library use only.
			See pbag.c for implementation.
			See pbag library extension "play_pbag.c" for example use.

  ===========================================================================
  \File       : pbag_extension.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/

#ifndef _PBAG_EXTENSION_H
#define _PBAG_EXTENSION_H
#include "pbag.h"
#include "pbag_tags.h"

/* Pbag library API. Used by Pbag Extension Implementation Modules (e.g. Play Pbag) */

/* PBAG_HEADER must be at the front of every Pbag...
   E.g. 
		typedef struct _mypbag_struct {
			PBAG_HEADER header;
			...
		} MYPBAG_STRUCT;
*/
		
typedef XULONG PBAG_ID;

typedef struct {
	PBAG_ID			pbag_id;
	unsigned int	reference_count;
} PBAG_HEADER;

/* Types of functions to be registered by Pbag Extension Packages (e.g. Play Pbags) */
typedef XBOOL (*PBAG_CONSTRUCTOR)	   (void *pPbag);
typedef XBOOL (*PBAG_COPY_CONSTRUCTOR) (void *pNewPbag, void *pSourcePbag);
typedef void  (*PBAG_DESTRUCTOR)	   (void);

/* PBag Library API */

/* PBag Creation/Destruction */

PKGFUNC XSTATUS Pbag_Create(PBAG_TAG tag, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a Pbag of the specified type (indicated by the PBAG_TAG).
				See export/pbag_tag.h for the PBAG_TAG definition
  \Parameters:
	  \- tag : the tag type of the pbag to create.
      \- pHandle : the new handle to the pbag.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PKGFUNC XSTATUS Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a copy of the Pbag and return a handle to the copy.
  \Parameters:
      \- source_handle: handle to pbag to copy
	  \- pHandle: new handle to
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PKGFUNC XSTATUS Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle);
/*!<
  \Description: Create a clone of thePbag handle.
  \Parameters:
      \- source_handle: handle to pbag
	  \- pHandle: new handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

PKGFUNC XSTATUS Pbag_Destroy(PBAG_HANDLE handle);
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
PKGFUNC XSTATUS Pbag_ValidateHandleWithTag(PBAG_HANDLE handle, PBAG_TAG tag, XBOOL *isValid);
/*!<
  \Description: Validate the Pbag handle.
				The handle is validated as existing, not corrupted, and matching
				the tag type given.
  \Parameters:
      \- handle: handle to pbag
	  \- tag: the tag type of the handle
	  \- isValid: XTRUE if the handle is valid and of the specified tag type.
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred
		(Note: invalid handle will return X_OK)
\*===========================================================================*/

/* The following define provides a method for sending a non-void pointer without compiler warning. */

PKGFUNC void * Pbag_GetPbagPtr(PBAG_HANDLE handle);

/*!<
  \Description: Retrieve a pointer to the Pbag referred to by the given handle.
  \Parameters:
      \- handle: handle to Pbag
	  \- ppPbag: the Pbag ptr
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred, including invalid handle.
\*===========================================================================*/

PKGFUNC XSTATUS Pbag_GetTag(PBAG_HANDLE handle, PBAG_TAG *pTag);
/*!<
  \Description: Retrieve the tag type of a Pbag handle.
  \Parameters:
      \- handle: handle to Pbag
	  \- pTag: the tag type of the handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occurred, including invalid handle.
\*===========================================================================*/


#endif
