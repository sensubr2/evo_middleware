/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Polymorphic Parameter Bag Library Extension implementation file.
			Permits calls in user code on any type of Pbag.

  ===========================================================================
  \File       : polymorphic_pbag.c
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "pbag_extension.h"
#include "polymorphic_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("POLYMORPHIC_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */


/*-------------------------------------------------------------------------------*/
/* Variables */

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

PUBFUNC XSTATUS Polymorphic_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Polymorphic_Pbag_Copy")
	return Pbag_Copy(source_handle, pHandle);
}

PUBFUNC XSTATUS Polymorphic_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Polymorphic_Pbag_CloneHandle")
	return Pbag_CloneHandle(source_handle, pHandle);
}

PUBFUNC XSTATUS Polymorphic_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Polymorphic_Pbag_Destroy")
	return Pbag_Destroy(handle);
}

PUBFUNC XSTATUS Polymorphic_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("Polymorphic_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_ALL, pIsValid);
}

PUBFUNC XSTATUS Polymorphic_Pbag_GetTag(PBAG_HANDLE handle, PBAG_TAG *pTag)
{
	XDEBUG_DEFINE_FUNC("Polymorphic_Pbag_GetTag")
	return Pbag_GetTag(handle, pTag);
}
