/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Dtune Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : dtune_pbag.c
  \Created    : May 28, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "dtune_pbag_extension.h"
#include "dtune_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("DTUNE_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */


/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
DTUNE_PBAG Dtune_Pbag_Data[DTUNE_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* mark the specified field as "set" */
PRVFUNC void  setFlag(DTUNE_PBAG *pPbag, DTUNE_PBAG_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(DTUNE_PBAG *pPbag, DTUNE_PBAG_FIELD field);

/* validate that the given handle is an active DTUNE handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* validate that the give handle is valid and the desired field is "set". then retrieve the pbag. */
PRVFUNC XSTATUS validateForGet(_in_  PBAG_HANDLE handle, _in_  DTUNE_PBAG_FIELD field,
							   _in_  void *parm,		 _out_ DTUNE_PBAG **ppPbag);

/* retrieve the Pbag associated with the handle, validating that it is a DTUNE Pbag handle. */
PRVFUNC XSTATUS retrievePbag(_in_  PBAG_HANDLE handle, _out_ DTUNE_PBAG **ppPbag);
					

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

/* Library Callbacks */
XBOOL Dtune_Pbag_Constructor	     (void *pPbag)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_Constructor")
	DTUNE_PBAG *pDtune_Pbag = pPbag;
	unsigned int pvr_index;
	for (pvr_index = 0; pvr_index < DTUNE_PBAG_FIELD_COUNT; pvr_index++)
	{
		pDtune_Pbag->fields.isSet[pvr_index] = XFALSE;
	}

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

XBOOL Dtune_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_Copy_Constructor")
	DTUNE_PBAG *pNewDtune_Pbag    = pNewPbag;
	DTUNE_PBAG *pSourceDtune_Pbag = pSourcePbag;

	memcpy(&pNewDtune_Pbag->fields, &pSourceDtune_Pbag->fields, sizeof(pNewDtune_Pbag->fields));

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

void  Dtune_Pbag_Destructor (void)
{
	return;
}

/*-------------------------------------------------------------------------------*/
/* User Api */

PUBFUNC XSTATUS Dtune_Pbag_Create(PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_Create")
	return Pbag_Create(PBAG_TAG_DTUNE, pHandle); 
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Dtune_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_Copy")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_Copy(source_handle, pHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Dtune_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_CloneHandle")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_CloneHandle(source_handle, pNewHandle);
	
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Dtune_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_Destroy")
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Dtune_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_DTUNE, pIsValid);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Dtune_Pbag_SetPriority(_in_ PBAG_HANDLE handle, _in_ E_JOB_PRIORITY priority)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_SetPriority")
	DTUNE_PBAG *pPbag;
	XSTATUS stat = retrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.priority = priority;
		setFlag(pPbag, DTUNE_PBAG_FIELD_PRIORITY);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Dtune_Pbag_GetPriority(_in_  PBAG_HANDLE handle, _out_ E_JOB_PRIORITY *priority)
{
	XDEBUG_DEFINE_FUNC("Dtune_Pbag_GetPriority")
	DTUNE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, DTUNE_PBAG_FIELD_PRIORITY, priority, &pPbag);

	if (stat == X_OK)
		*priority = pPbag->fields.priority;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(DTUNE_PBAG *pPbag, DTUNE_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(DTUNE_PBAG *pPbag, DTUNE_PBAG_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_DTUNE, &isValid);
	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

	if (stat != X_OK)
	{
		XDEBUG_WARNING_0(0u,"Invalid handle or wrong tag (not a DTUNE pbag)");
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,	_in_ DTUNE_PBAG_FIELD field,
							   _in_ void *parm,			_out_ DTUNE_PBAG **ppPbag)
{
	XDEBUG_DEFINE_FUNC("validateForGet")
	XSTATUS stat  = X_OK;

	if (parm == XNULL)
		stat = XSTATUS_NULL_POINTER;

	if (stat == X_OK)
		stat = retrievePbag(handle, ppPbag);

	if ((stat == X_OK) && (getFlag(*ppPbag, field) != XTRUE))
		stat = XSTATUS_NOT_INITIALIZED;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, DTUNE_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		*ppPbag = Pbag_GetPbagPtr(handle);
		if (*ppPbag == XNULL)
			stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}
