/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Rb Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : rb_pbag.c
  \Created    :
  \Author     :
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "rb_pbag_extension.h"
#include "rb_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("RB_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */

/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
RB_PBAG Rb_Pbag_Data[RB_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* set all bag fields at once */
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PRVFUNC void setAllFields(
				RB_PBAG *pPbag,
				XDURATION split_duration,
				XDURATION buffer_size,
				XDURATION timer_cut_duration,
                XPVR_RB_CLIENT_PROFILE  ClientProfile,
                XPVR_RB_ACCESS_MODE rb_access_mode);
#else
PRVFUNC void setAllFields(
				RB_PBAG *pPbag,
				XDURATION split_duration,
				XDURATION buffer_size,
				XDURATION timer_cut_duration);
#endif
/* mark the specified field as "set" */
PRVFUNC void  setFlag(RB_PBAG *pPbag, RB_PBAG_FIELD field);

/* mark the specified field as "unset" */
//PRVFUNC void  unsetFlag(RB_PBAG *pPbag, RB_PBAG_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(RB_PBAG *pPbag, RB_PBAG_FIELD field);

/* validate that the given handle is an active RB handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* validate that the give handle is valid and the desired field is "set". then retrieve the pbag. */
PRVFUNC XSTATUS validateForGet(_in_  PBAG_HANDLE handle, _in_  RB_PBAG_FIELD field,
							   _in_  void *pParm,		 _out_ RB_PBAG **ppPbag);

/* retrieve the Pbag associated with the handle, validating that it is a RB Pbag handle. */
PRVFUNC XSTATUS validateAndRetrievePbag(_in_  PBAG_HANDLE handle, _out_ RB_PBAG **ppPbag);

/* retrieve without validation */
PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, RB_PBAG **ppPbag);

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

/* Library Callbacks */
XBOOL Rb_Pbag_Constructor	     (void *pPbag)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_Constructor")
	RB_PBAG *pRb_Pbag = pPbag;
	unsigned int rb_index;
	for (rb_index = 0; rb_index < RB_PBAG_FIELD_COUNT; rb_index++)
	{
		pRb_Pbag->fields.isSet[rb_index] = XFALSE;
	}

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

XBOOL Rb_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_Copy_Constructor")
	RB_PBAG *pNewRb_Pbag    = pNewPbag;
	RB_PBAG *pSourceRb_Pbag = pSourcePbag;

	memcpy(&pNewRb_Pbag->fields, &pSourceRb_Pbag->fields, sizeof(pNewRb_Pbag->fields));

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

void  Rb_Pbag_Destructor	     (void)
{
	return;
}

/*-------------------------------------------------------------------------------*/
/* User Api */

PUBFUNC XSTATUS Rb_Pbag_Create(PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_Create")
	return Pbag_Create(PBAG_TAG_RB, pHandle);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_Copy")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_Copy(source_handle, pHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_CloneHandle")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_CloneHandle(source_handle, pNewHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_Destroy")
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_RB, pIsValid);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_CreateFromRbConfig (PBAG_HANDLE *pHandle, XPVR_RB_CONFIG *pRbConfig)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_CreateFromRbConfig")
	RB_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_RB, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	if (stat == X_OK) {
		setAllFields(
				pPbag,
				pRbConfig->split_duration,
				pRbConfig->buffer_size,
				pRbConfig->timer_cut_duration,
                pRbConfig->ClientProfile,
                pRbConfig->rb_access_mode);
	}
#else
	if (stat == X_OK) {
		setAllFields(
				pPbag,
				pRbConfig->split_duration,
				pRbConfig->buffer_size,
				pRbConfig->timer_cut_duration);
	}
#endif
	return stat;
}

/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Rb_Pbag_CreateFullPbag(
					PBAG_HANDLE *pHandle,
					XDURATION split_duration,
					XDURATION buffer_size,
					XDURATION timer_cut_duration,
                    XPVR_RB_CLIENT_PROFILE  ClientProfile,
                    XPVR_RB_ACCESS_MODE rb_access_mode)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_CreateFullPbag")
	RB_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_RB, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK)
        setAllFields(pPbag, split_duration, buffer_size, timer_cut_duration,ClientProfile, rb_access_mode);

	return stat;
}
#else

PUBFUNC XSTATUS Rb_Pbag_CreateFullPbag(
					PBAG_HANDLE *pHandle,
					XDURATION split_duration,
					XDURATION buffer_size,
					XDURATION timer_cut_duration)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_CreateFullPbag")
	RB_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_RB, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK)
		setAllFields(pPbag, split_duration, buffer_size, timer_cut_duration);

	return stat;
}
#endif
/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_SetSplitDuration(_in_ PBAG_HANDLE handle, _in_ XDURATION split_duration)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_SetSplitDuration")
	RB_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.split_duration = split_duration;
		setFlag(pPbag, RB_PBAG_FIELD_SPLIT_DURATION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Rb_Pbag_SetClientProfile(_in_ PBAG_HANDLE handle, _in_ XPVR_RB_CLIENT_PROFILE ClientProfile)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_SetBufferSize")
	RB_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);
	if (stat == X_OK) {
		pPbag->fields.client_profile = ClientProfile;
		setFlag(pPbag, RB_PBAG_FIELD_CLIENT_PROFILE);
	}
	return stat;
}

PUBFUNC XSTATUS Rb_Pbag_SetRBAccessMode(_in_ PBAG_HANDLE handle, _in_ XPVR_RB_ACCESS_MODE rb_access_mode)
{
    XDEBUG_DEFINE_FUNC("Rb_Pbag_SetRBAccessMode")
    RB_PBAG *pPbag;

    XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

    if (stat == X_OK)
    {
        pPbag->fields.rb_access_mode = rb_access_mode;
        setFlag(pPbag, RB_PBAG_FIELD_CLIENT_ACCESS_MODE);
    }

    return stat;
}

#endif
/*-------------------------------------------------------------------------------*/
PUBFUNC XSTATUS Rb_Pbag_SetBufferSize(_in_ PBAG_HANDLE handle, _in_ XDURATION buffer_size)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_SetBufferSize")
	RB_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.buffer_size = buffer_size;
		setFlag(pPbag, RB_PBAG_FIELD_BUFFER_SIZE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_SetTimerCutDuration(_in_ PBAG_HANDLE handle, _in_ XDURATION timer_cut_duration)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_SetTimerCutDuration")
	RB_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.timer_cut_duration = timer_cut_duration;
		setFlag(pPbag, RB_PBAG_FIELD_TIMER_CUT_DURATION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_GetSplitDuration(_in_  PBAG_HANDLE handle, _out_ XDURATION *split_duration)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_GetSplitDuration")
	RB_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, RB_PBAG_FIELD_SPLIT_DURATION, split_duration, &pPbag);

	if (stat == X_OK)
		*split_duration = pPbag->fields.split_duration;

	return stat;
}
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Rb_Pbag_GetClientProfile (_in_ PBAG_HANDLE handle, _out_ XPVR_RB_CLIENT_PROFILE *pClientProfile)
{
    XDEBUG_DEFINE_FUNC("Rb_Pbag_GetClientProfile")
    RB_PBAG *pPbag;
    XSTATUS stat = validateForGet(handle, RB_PBAG_FIELD_CLIENT_PROFILE, pClientProfile, &pPbag);

    if (stat == X_OK)
        *pClientProfile = pPbag->fields.client_profile;

    return X_OK;

}

PUBFUNC XSTATUS Rb_Pbag_GetRBAccessMode(_in_ PBAG_HANDLE handle, _out_ XPVR_RB_ACCESS_MODE *pRbAccessMode)
{
    XDEBUG_DEFINE_FUNC("Rb_Pbag_GetRBAccessMode")
    RB_PBAG *pPbag;

    XSTATUS stat = validateForGet(handle, RB_PBAG_FIELD_CLIENT_ACCESS_MODE, pRbAccessMode, &pPbag);

    if (stat == X_OK)
    {
        *pRbAccessMode = pPbag->fields.rb_access_mode;
    }

    return X_OK;
}

#endif
/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_GetBufferSize(_in_  PBAG_HANDLE handle, _out_ XDURATION *buffer_size)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_GetBufferSize")
	RB_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, RB_PBAG_FIELD_BUFFER_SIZE, buffer_size, &pPbag);

	if (stat == X_OK)
		*buffer_size = pPbag->fields.buffer_size;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Rb_Pbag_GetTimerCutDuration(_in_  PBAG_HANDLE handle, _out_ XDURATION *timer_cut_duration)
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_GetTimerCutDuration")
	RB_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, RB_PBAG_FIELD_TIMER_CUT_DURATION, timer_cut_duration, &pPbag);

	if (stat == X_OK)
		*timer_cut_duration = pPbag->fields.timer_cut_duration;

	return stat;
}


/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Rb_Pbag_GetAll(
	    _in_	PBAG_HANDLE handle,
		_out_	XDURATION *split_duration,
		_out_	XDURATION *buffer_size,
		_out_	XDURATION *timer_cut_duration,
		_out_ 	XPVR_RB_CLIENT_PROFILE *pClientProfile,
		_out_ 	XPVR_RB_ACCESS_MODE *pAccessMode)
#else
PUBFUNC XSTATUS Rb_Pbag_GetAll(
	    _in_	PBAG_HANDLE handle,
		_out_	XDURATION *split_duration,
		_out_	XDURATION *buffer_size,
		_out_	XDURATION *timer_cut_duration)
#endif
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_GetAll")

	RB_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		if ((stat == X_OK) && (split_duration != XNULL))
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_SPLIT_DURATION) == XTRUE)
				*split_duration = pPbag->fields.split_duration;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (buffer_size != XNULL))
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_BUFFER_SIZE) == XTRUE)
				*buffer_size = pPbag->fields.buffer_size;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (timer_cut_duration != XNULL))
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_TIMER_CUT_DURATION) == XTRUE)
				*timer_cut_duration = pPbag->fields.timer_cut_duration;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
		if ((stat == X_OK) && (pClientProfile != XNULL))
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_CLIENT_PROFILE) == XTRUE)
				*pClientProfile = pPbag->fields.client_profile;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}


        if ((stat == X_OK) && (pAccessMode != XNULL))
        {
            if (getFlag(pPbag, RB_PBAG_FIELD_CLIENT_ACCESS_MODE) == XTRUE)
                *pAccessMode = pPbag->fields.rb_access_mode;
            else
                stat = XSTATUS_NOT_INITIALIZED;
        }
#endif
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Rb_Pbag_GetAllSetItems(
					_in_  PBAG_HANDLE	handle,
					_out_ XDURATION *split_duration,
					_out_ XBOOL			*split_duration_flag,
					_out_ XDURATION *buffer_size,
					_out_ XBOOL			*buffer_size_flag,
					_out_ XDURATION *timer_cut_duration,
					_out_ XBOOL			*timer_cut_duration_flag,
					_out_ XPVR_RB_CLIENT_PROFILE *pClientProfile,
                    _out_ XBOOL         *client_profile_flag,
                    _out_ XPVR_RB_ACCESS_MODE *pRBAccessMode,
                    _out_ XBOOL         *rb_access_mode_flag)
#else
PUBFUNC XSTATUS Rb_Pbag_GetAllSetItems(
					_in_  PBAG_HANDLE	handle,
					_out_ XDURATION *split_duration,
					_out_ XBOOL			*split_duration_flag,
					_out_ XDURATION *buffer_size,
					_out_ XBOOL			*buffer_size_flag,
					_out_ XDURATION *timer_cut_duration,
					_out_ XBOOL			*timer_cut_duration_flag)

#endif
{
	XDEBUG_DEFINE_FUNC("Rb_Pbag_GetAllSetItems")
	RB_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		/* split_duration */
		if (split_duration_flag != XNULL)
		{
			*split_duration_flag = getFlag(pPbag, RB_PBAG_FIELD_SPLIT_DURATION);
		}

		if (split_duration != XNULL)
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_SPLIT_DURATION) == XTRUE)
				*split_duration = pPbag->fields.split_duration;
		}

		/* buffer_size */
		if (buffer_size_flag != XNULL)
		{
			*buffer_size_flag = getFlag(pPbag, RB_PBAG_FIELD_BUFFER_SIZE);
		}

		if (buffer_size != XNULL)
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_BUFFER_SIZE) == XTRUE)
				*buffer_size = pPbag->fields.buffer_size;
		}

		/* timer_cut_duration */
		if (timer_cut_duration_flag != XNULL)
		{
			*timer_cut_duration_flag = getFlag(pPbag, RB_PBAG_FIELD_TIMER_CUT_DURATION);
		}

		if (timer_cut_duration != XNULL)
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_TIMER_CUT_DURATION) == XTRUE)
				*timer_cut_duration = pPbag->fields.timer_cut_duration;
		}
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
		if(client_profile_flag != XNULL)
		{
			*client_profile_flag = getFlag(pPbag, RB_PBAG_FIELD_CLIENT_PROFILE);
		}


		if (pClientProfile != XNULL)
		{
			if (getFlag(pPbag, RB_PBAG_FIELD_CLIENT_PROFILE) == XTRUE)
				*pClientProfile = pPbag->fields.client_profile;
		}

        if(rb_access_mode_flag != XNULL)
        {
            *rb_access_mode_flag = getFlag(pPbag, RB_PBAG_FIELD_CLIENT_ACCESS_MODE);
        }

        if (pRBAccessMode != XNULL)
        {
            if (getFlag(pPbag, RB_PBAG_FIELD_CLIENT_ACCESS_MODE) == XTRUE)
                *pRBAccessMode = pPbag->fields.rb_access_mode;
        }

#endif
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PRVFUNC void setAllFields(
				RB_PBAG *pPbag,
				XDURATION split_duration,
				XDURATION buffer_size,
				XDURATION timer_cut_duration,
                XPVR_RB_CLIENT_PROFILE  ClientProfile,
                XPVR_RB_ACCESS_MODE rb_access_mode)
{
	pPbag->fields.split_duration = split_duration;
	setFlag(pPbag, RB_PBAG_FIELD_SPLIT_DURATION);

	pPbag->fields.buffer_size		 = buffer_size;
	setFlag(pPbag, RB_PBAG_FIELD_BUFFER_SIZE);

	pPbag->fields.timer_cut_duration = timer_cut_duration;
	setFlag(pPbag, RB_PBAG_FIELD_TIMER_CUT_DURATION);

	pPbag->fields.client_profile = ClientProfile;
	setFlag(pPbag, RB_PBAG_FIELD_CLIENT_PROFILE);

    pPbag->fields.rb_access_mode = rb_access_mode;
    setFlag(pPbag, RB_PBAG_FIELD_CLIENT_ACCESS_MODE);

}
#else

PRVFUNC void setAllFields(
				RB_PBAG *pPbag,
				XDURATION split_duration,
				XDURATION buffer_size,
				XDURATION timer_cut_duration)
{
	pPbag->fields.split_duration = split_duration;
	setFlag(pPbag, RB_PBAG_FIELD_SPLIT_DURATION);

	pPbag->fields.buffer_size		 = buffer_size;
	setFlag(pPbag, RB_PBAG_FIELD_BUFFER_SIZE);

	pPbag->fields.timer_cut_duration = timer_cut_duration;
	setFlag(pPbag, RB_PBAG_FIELD_TIMER_CUT_DURATION);

}

#endif
/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(RB_PBAG *pPbag, RB_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

/*PRVFUNC void unsetFlag(RB_PBAG *pPbag, RB_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XFALSE;
}*/

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(RB_PBAG *pPbag, RB_PBAG_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_RB, &isValid);
	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

	if( stat != X_OK )
	{
		XDEBUG_WARNING_0(0u,"Invalid handle or wrong tag (not a RB pbag)");
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,	_in_ RB_PBAG_FIELD field,
							   _in_ void *pParm,			_out_ RB_PBAG **ppPbag)
{
	XDEBUG_DEFINE_FUNC("validateForGet")
	XSTATUS stat  = X_OK;

	if (pParm == XNULL)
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

PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, RB_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		stat = retrievePbag(handle, ppPbag);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, RB_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	*ppPbag = Pbag_GetPbagPtr(handle);
	if (*ppPbag == XNULL) {
		stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}
