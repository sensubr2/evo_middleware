/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PPC Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : ppc_pbag.c
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "ppc_pbag_extension.h"
#include "ppc_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */


/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
PPC_PLAYBACK_POSSIBLE_PBAG PPC_PlaybackPossible_Pbag_Data[PPC_PLAYBACK_POSSIBLE_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* mark the specified field as "set" */
PRVFUNC void  setFlag(
				PPC_PLAYBACK_POSSIBLE_PBAG *pPbag,
				PPC_PLAYBACK_POSSIBLE_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(
				PPC_PLAYBACK_POSSIBLE_PBAG *pPbag,
				PPC_PLAYBACK_POSSIBLE_FIELD field);

/* validate that the given handle is an active PPC_PLAYBACK_POSSIBLE handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* retrieve the Pbag associated with the handle, validating that it is a PPC Playback Possible Pbag handle. */
PRVFUNC XSTATUS validateAndRetrievePbag(
					_in_  PBAG_HANDLE handle,
					_out_ PPC_PLAYBACK_POSSIBLE_PBAG **ppPbag);
					
/* retrieve without validation */
PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, PPC_PLAYBACK_POSSIBLE_PBAG **ppPbag);

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

/* Library Callbacks */
XBOOL PPC_PlaybackPossible_Pbag_Constructor	     (void *pPbag)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPPC_PlaybackPossible_Pbag = pPbag;
	unsigned int pvr_index;
	for (pvr_index = 0; pvr_index < PPC_PLAYBACK_POSSIBLE_FIELD_COUNT; pvr_index++)
	{
		pPPC_PlaybackPossible_Pbag->fields.isSet[pvr_index] = XFALSE;
	}

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

XBOOL PPC_PlaybackPossible_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pNewPPC_Pbag    = pNewPbag;
	PPC_PLAYBACK_POSSIBLE_PBAG *pSourcePPC_Pbag = pSourcePbag;

	memcpy(&pNewPPC_Pbag->fields, &pSourcePPC_Pbag->fields, sizeof(pNewPPC_Pbag->fields));

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

void  PPC_PlaybackPossible_Pbag_Destructor	     (void)
{
	return;
}

/*-------------------------------------------------------------------------------*/
/* User Api */

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_Create(PBAG_HANDLE *pHandle)
{
	return Pbag_Create(PBAG_TAG_PPC_PLAYBACK_POSSIBLE, pHandle); 
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_Copy(source_handle, pHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle)
{
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_CloneHandle(source_handle, pNewHandle);
	
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_Destroy(PBAG_HANDLE handle)
{
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_PPC_PLAYBACK_POSSIBLE, pIsValid);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMode(
						_in_ PBAG_HANDLE handle,
						_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE mode)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.mode		  = mode;
		setFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MODE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetPosition(
						_in_ PBAG_HANDLE handle,
						_in_ XPOSITION_OFFSET origin,
						_in_ XLONG position_in_ms)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.origin		  = origin;
		pPbag->fields.position_in_ms  = position_in_ms;
		setFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_ORIGIN);
		setFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_POSITION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMinPlaybackDuration(
					_in_ PBAG_HANDLE handle, _in_ XDURATION duration)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.minPlaybackDuration = duration;
		setFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_DURATION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMinPlaybackFutureDuration(
					_in_ PBAG_HANDLE handle, _in_ XDURATION duration)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.minPlaybackFutureDuration = duration;
		setFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_FUTURE_DURATION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_SetMinDownloadDuration(
					_in_ PBAG_HANDLE handle, _in_ XDURATION duration)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.minDownloadDuration = duration;
		setFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_DOWNLOAD_DURATION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_GetAll(
	    _in_	PBAG_HANDLE handle,
		_out_	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE	*pMode,
		_out_	XPOSITION_OFFSET						*pOrigin,
		_out_	XLONG									*pPosition_in_ms,
		_out_	XDURATION								*pMinPlaybackDuration,
		_out_	XDURATION								*pMinPlaybackFutureDuration,
		_out_	XDURATION								*pMinDownloadDuration)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		if ((stat == X_OK) && (pMode != XNULL))
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MODE) == XTRUE)
				*pMode = pPbag->fields.mode;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pOrigin != XNULL))
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_ORIGIN) == XTRUE)
				*pOrigin = pPbag->fields.origin;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pPosition_in_ms != XNULL))
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_POSITION) == XTRUE)
				*pPosition_in_ms = pPbag->fields.position_in_ms;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pMinPlaybackDuration != XNULL))
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_DURATION) == XTRUE)
				*pMinPlaybackDuration = pPbag->fields.minPlaybackDuration;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pMinPlaybackFutureDuration != XNULL))
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_FUTURE_DURATION) == XTRUE)
				*pMinPlaybackFutureDuration = pPbag->fields.minPlaybackFutureDuration;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pMinDownloadDuration != XNULL))
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_DOWNLOAD_DURATION) == XTRUE)
				*pMinDownloadDuration = pPbag->fields.minDownloadDuration;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_PlaybackPossible_Pbag_GetAllSetItems(
					_in_  PBAG_HANDLE								handle,
					_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE		*pMode,
					_out_ XBOOL										*pMode_isSet,
					_out_ XPOSITION_OFFSET							*pOrigin,
					_out_ XBOOL										*pOrigin_isSet,
					_out_ XLONG										*pPosition,
					_out_ XBOOL										*pPosition_isSet,
					_out_ XDURATION									*pMinPlaybackDuration,
					_out_ XBOOL										*pMinPlaybackDuration_isSet,
					_out_ XDURATION									*pMinPlaybackFutureDuration,
					_out_ XBOOL										*pMinPlaybackFutureDuration_isSet,
					_out_ XDURATION									*pMinDownloadDuration,
					_out_ XBOOL										*pMinDownloadDuration_isSet)
{
	PPC_PLAYBACK_POSSIBLE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		/* Mode */
		if (pMode_isSet != XNULL)
		{
			*pMode_isSet = getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MODE);
		}

		if (pMode != XNULL)
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MODE) == XTRUE)
				*pMode = pPbag->fields.mode;
		}

		/* Playback Origin */
		if (pOrigin_isSet != XNULL)
		{
			*pOrigin_isSet = getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_ORIGIN);
		}

		if (pOrigin != XNULL)
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_ORIGIN) == XTRUE)
				*pOrigin = pPbag->fields.origin;
		}

		/* Position */
		if (pPosition_isSet != XNULL)
		{
			*pPosition_isSet = getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_POSITION);
		}

		if (pPosition != XNULL)
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_POSITION) == XTRUE)
				*pPosition = pPbag->fields.position_in_ms;
		}

		/* Min Playback Duration */
		if (pMinPlaybackDuration_isSet != XNULL)
		{
			*pMinPlaybackDuration_isSet = getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_DURATION);
		}

		if (pMinPlaybackDuration != XNULL)
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_DURATION) == XTRUE)
				*pMinPlaybackDuration = pPbag->fields.minPlaybackDuration;
		}

		/* Min Playback Future Duration */
		if (pMinPlaybackFutureDuration_isSet != XNULL)
		{
			*pMinPlaybackFutureDuration_isSet = getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_FUTURE_DURATION);
		}

		if (pMinPlaybackFutureDuration != XNULL)
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_FUTURE_DURATION) == XTRUE)
				*pMinPlaybackFutureDuration = pPbag->fields.minPlaybackFutureDuration;
		}

		/* Download Duration */
		if (pMinDownloadDuration_isSet != XNULL)
		{
			*pMinDownloadDuration_isSet = getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_DOWNLOAD_DURATION);
		}


		if (pMinDownloadDuration!= XNULL)
		{
			if (getFlag(pPbag, PPC_PLAYBACK_POSSIBLE_FIELD_MIN_DOWNLOAD_DURATION) == XTRUE)
				*pMinDownloadDuration = pPbag->fields.minDownloadDuration;
		}
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(PPC_PLAYBACK_POSSIBLE_PBAG *pPbag, PPC_PLAYBACK_POSSIBLE_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(PPC_PLAYBACK_POSSIBLE_PBAG *pPbag, PPC_PLAYBACK_POSSIBLE_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_PPC_PLAYBACK_POSSIBLE, &isValid);

	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u)	/* if some debug code needs to be generated */
	if (stat != X_OK)
		XDEBUG_LOW_REPORT_0(0u,"Invalid handle or wrong tag (not a PPC PLAYBACK POSSIBLE pbag)");
#endif

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, PPC_PLAYBACK_POSSIBLE_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		stat = retrievePbag(handle, ppPbag);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, PPC_PLAYBACK_POSSIBLE_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	*ppPbag = Pbag_GetPbagPtr(handle);
	if (*ppPbag == XNULL) {
		stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}
