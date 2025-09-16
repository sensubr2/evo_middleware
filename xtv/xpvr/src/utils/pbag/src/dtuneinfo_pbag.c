/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Dtune Info Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : dtuneinfo_pbag.c
  \Created    : Jan 17, 2007
  \Author     : M.Pfeffer, L.Rosin
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "dtuneinfo_pbag_extension.h"
#include "dtuneinfo_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("DTUNEINFO_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */


/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
DTUNEINFO_PBAG DtuneInfo_Pbag_Data[DTUNEINFO_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* set all bag fields at once */
PRVFUNC void setAllFields(
				DTUNEINFO_PBAG		*pPbag,
				XPVR_DTUNE_STATUS	dtune_status);

/* mark the specified field as "set" */
PRVFUNC void  setFlag(DTUNEINFO_PBAG *pPbag, DTUNEINFO_PBAG_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(DTUNEINFO_PBAG *pPbag, DTUNEINFO_PBAG_FIELD field);

/* validate that the given handle is an active DTUNE INFO handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* validate that the give handle is valid and the desired field is "set". then retrieve the pbag. */
PRVFUNC XSTATUS validateForGet(_in_  PBAG_HANDLE handle, _in_  DTUNEINFO_PBAG_FIELD field,
							   _in_  void *parm,		 _out_ DTUNEINFO_PBAG **ppPbag);

/* retrieve the Pbag associated with the handle, validating that it is a DTUNE Info Pbag handle. */
PRVFUNC XSTATUS validateAndRetrievePbag(_in_  PBAG_HANDLE handle, _out_ DTUNEINFO_PBAG **ppPbag);
					
/* retrieve without validation */
PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, DTUNEINFO_PBAG **ppPbag);

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

/* Library Callbacks */
XBOOL DtuneInfo_Pbag_Constructor	     (void *pPbag)
{
	XDEBUG_DEFINE_FUNC("DtuneInfo_Pbag_Constructor")
	DTUNEINFO_PBAG *pDtuneInfo_Pbag = pPbag;
	unsigned int pvr_index;
	for (pvr_index = 0; pvr_index < DTUNEINFO_PBAG_FIELD_COUNT; pvr_index++)
	{
		pDtuneInfo_Pbag->fields.isSet[pvr_index] = XFALSE;
	}

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/
/* User Api */

PUBFUNC XSTATUS DtuneInfo_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("DtuneInfo_Pbag_Destroy")
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS DtuneInfo_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("DtuneInfo_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_DTUNEINFO, pIsValid);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS DtuneInfo_Pbag_CreateFullPbag(
					PBAG_HANDLE			*pHandle,
					XPVR_DTUNE_STATUS	dtune_status)
{
	XDEBUG_DEFINE_FUNC("DtuneInfo_Pbag_CreateFullPbag")
	DTUNEINFO_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_DTUNEINFO, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK)
		setAllFields(pPbag, dtune_status);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS DtuneInfo_Pbag_GetStatus(_in_  PBAG_HANDLE handle, _out_ XPVR_DTUNE_STATUS *pDtune_status)
{
	XDEBUG_DEFINE_FUNC("DtuneInfo_Pbag_GetStatus")
	DTUNEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, DTUNEINFO_PBAG_FIELD_DTUNE_STATUS, pDtune_status, &pPbag);

	if (stat == X_OK)
		*pDtune_status = pPbag->fields.dtune_status;

	return stat;
}

/*-------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------*/

PRVFUNC void setAllFields(
				DTUNEINFO_PBAG		*pPbag,
				XPVR_DTUNE_STATUS	dtune_status)
{
	pPbag->fields.dtune_status = dtune_status;
	setFlag(pPbag, DTUNEINFO_PBAG_FIELD_DTUNE_STATUS);
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(DTUNEINFO_PBAG *pPbag, DTUNEINFO_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(DTUNEINFO_PBAG *pPbag, DTUNEINFO_PBAG_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_DTUNEINFO, &isValid);
	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

	if (stat != X_OK)
	{
		XDEBUG_WARNING_0(0u,"Invalid handle or wrong tag (not a DTUNEINFO pbag)");
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,	_in_ DTUNEINFO_PBAG_FIELD field,
							   _in_ void *parm,			_out_ DTUNEINFO_PBAG **ppPbag)
{
	XDEBUG_DEFINE_FUNC("validateForGet")
	XSTATUS stat  = X_OK;

	if (parm == XNULL)
		stat = XSTATUS_NULL_POINTER;

	if (stat == X_OK)
	{
		stat = validateAndRetrievePbag(handle, ppPbag);

		if ((stat == X_OK) && (getFlag(*ppPbag, field) != XTRUE))
			stat = XSTATUS_NOT_INITIALIZED;
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, DTUNEINFO_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		stat = retrievePbag(handle, ppPbag);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, DTUNEINFO_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	*ppPbag = Pbag_GetPbagPtr(handle);
	if (*ppPbag == XNULL) {
		stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}
