/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : live_pbag.c
  \Created    : May 28, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "live_pbag_extension.h"
#include "live_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LIVE_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */

/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
LIVE_PBAG Live_Pbag_Data[LIVE_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* set all bag fields at once */
PRVFUNC void setAllFields(
				LIVE_PBAG *pPbag,
				XULONG action,
				XULONG strategy,
				E_JOB_PRIORITY priority,
				E_JOB_PRIORITY running_priority,
				int specific_physical_tuner,
				XSTOP_MODE stop_mode,
				XLONG speed,
				XPOSITION_OFFSET origin,
				XDURATION position_in_ms,
				XULONG live_type);

/* mark the specified field as "set" */
PRVFUNC void  setFlag(LIVE_PBAG *pPbag, LIVE_PBAG_FIELD field);

/* mark the specified field as "unset" */
PRVFUNC void  unsetFlag(LIVE_PBAG *pPbag, LIVE_PBAG_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(LIVE_PBAG *pPbag, LIVE_PBAG_FIELD field);

/* validate that the given handle is an active LIVE handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* validate that the give handle is valid and the desired field is "set". then retrieve the pbag. */
PRVFUNC XSTATUS validateForGet(_in_  PBAG_HANDLE handle, _in_  LIVE_PBAG_FIELD field,
							   _in_  void *pParm,		 _out_ LIVE_PBAG **ppPbag);

/* retrieve the Pbag associated with the handle, validating that it is a LIVE Pbag handle. */
PRVFUNC XSTATUS validateAndRetrievePbag(_in_  PBAG_HANDLE handle, _out_ LIVE_PBAG **ppPbag);
					
/* retrieve without validation */
PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, LIVE_PBAG **ppPbag);

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

/* Library Callbacks */
XBOOL Live_Pbag_Constructor	     (void *pPbag)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_Constructor")
	LIVE_PBAG *pLive_Pbag = pPbag;
	unsigned int pvr_index;
	for (pvr_index = 0; pvr_index < LIVE_PBAG_FIELD_COUNT; pvr_index++)
	{
		pLive_Pbag->fields.isSet[pvr_index] = XFALSE;
	}

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

XBOOL Live_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_Copy_Constructor")
	LIVE_PBAG *pNewLive_Pbag    = pNewPbag;
	LIVE_PBAG *pSourceLive_Pbag = pSourcePbag;

	memcpy(&pNewLive_Pbag->fields, &pSourceLive_Pbag->fields, sizeof(pNewLive_Pbag->fields));

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/

void  Live_Pbag_Destructor	     (void)
{

	return;
}

/*-------------------------------------------------------------------------------*/
/* User Api */

PUBFUNC XSTATUS Live_Pbag_Create(PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_Create")
	return Pbag_Create(PBAG_TAG_LIVE, pHandle); 
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_Copy")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_Copy(source_handle, pHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_CloneHandle")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_CloneHandle(source_handle, pNewHandle);
	
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_Destroy")
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_LIVE, pIsValid);
}

/*-------------------------------------------------------------------------------*/
/* Note this function cannot be used with UNified player since there is no fielsd to set speed and position in 
XPVR_LIVE_CONFIG struct */
PUBFUNC XSTATUS Live_Pbag_CreateFromLiveConfig(PBAG_HANDLE *pHandle, XPVR_LIVE_CONFIG *pLiveConfig)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_CreateFromPlayConfig")
	LIVE_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_LIVE, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK) {
		setAllFields(
				pPbag,
				pLiveConfig->action,
				pLiveConfig->strategy,
				(E_JOB_PRIORITY)pLiveConfig->priority, /* "Priority" field */
				E_JOB_PRIORITY_INVALID,	   /* "Running priority" field */
				pLiveConfig->specific_physical_tuner,
				XSTOP_MODE_DEFAULT,
				XPVR_IP_LIVE_SPEED_ILLEGAL,
				XPVR_IP_LIVE_ORIGIN_ILLEGAL,
				XPVR_IP_LIVE_OFFSET_ILLEGAL,
				XPVR_LIVE_TYPE_MAIN );

		/* Backward compatibility for Live: no running priority. */
		unsetFlag(pPbag, LIVE_PBAG_FIELD_RUNNING_PRIORITY);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_CreateFullPbag(
					PBAG_HANDLE	*pHandle,
					XULONG		action,
					XULONG		strategy,
					E_JOB_PRIORITY	priority,
					E_JOB_PRIORITY	running_priority,
					int			specific_physical_tuner,
					XSTOP_MODE	stop_mode,
					XLONG speed,
					XPOSITION_OFFSET origin,
					XDURATION position_in_ms,
					XULONG live_type)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_CreateFullPbag")
	LIVE_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_LIVE, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK)
		setAllFields(pPbag, action, strategy, priority, running_priority, specific_physical_tuner, stop_mode,
					speed,origin,position_in_ms,live_type);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetAction(_in_ PBAG_HANDLE handle, _in_ XULONG action)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetAction")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.action = action;
		setFlag(pPbag, LIVE_PBAG_FIELD_ACTION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetStrategy(_in_ PBAG_HANDLE handle, _in_ XULONG strategy)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetStrategy")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.strategy = strategy;
		setFlag(pPbag, LIVE_PBAG_FIELD_STRATEGY);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetPriority(_in_ PBAG_HANDLE handle, _in_ E_JOB_PRIORITY priority)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetPriority")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.priority = priority;
		setFlag(pPbag, LIVE_PBAG_FIELD_PRIORITY);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetRunningPriority(_in_ PBAG_HANDLE handle, _in_ E_JOB_PRIORITY running_priority)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetRunningPriority")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.running_priority = running_priority;
		setFlag(pPbag, LIVE_PBAG_FIELD_RUNNING_PRIORITY);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetSpecificPhysicalTuner(_in_ PBAG_HANDLE handle, _in_ int specific_physical_tuner)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetSpecificPhysicalTuner")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.specific_physical_tuner = specific_physical_tuner;
		setFlag(pPbag, LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetStopMode(_in_ PBAG_HANDLE handle, _in_ XSTOP_MODE stop_mode)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetStopMode")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.stop_mode = stop_mode;
		setFlag(pPbag, LIVE_PBAG_FIELD_STOP_MODE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetSpeed(_in_ PBAG_HANDLE handle, _in_ XLONG speed)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetSpeed")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.speed = speed;
		setFlag(pPbag, LIVE_PBAG_FIELD_SPEED);
	}
	return stat;
}
PUBFUNC XSTATUS Live_Pbag_SetDecoderType(_in_ PBAG_HANDLE handle, _in_ XDECODER_TYPE dec_type)
{
    XDEBUG_DEFINE_FUNC("Live_Pbag_SetDecoderType")
    LIVE_PBAG *pPbag;
    XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

    if (stat == X_OK) {
         pPbag->fields.live_decoder_type = dec_type;
        setFlag(pPbag, LIVE_PBAG_FIELD_DECODER_TYPE);
    }
    return stat;
}



PUBFUNC XSTATUS Live_Pbag_SetLiveType(_in_ PBAG_HANDLE handle, _in_ XLONG liveType)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_SetLiveType")
		
	LIVE_PBAG *pPbag;
	
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		pPbag->fields.live_type = liveType;
		setFlag(pPbag, LIVE_PBAG_FIELD_LIVE_TYPE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_SetPosition(_in_ PBAG_HANDLE handle, _in_ XPOSITION_OFFSET origin, _in_ XLONG position_in_ms)
{
	XDEBUG_DEFINE_FUNC("live_Pbag_SetPosition")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.origin		  = origin;
		pPbag->fields.position_in_ms  = position_in_ms;
		setFlag(pPbag, LIVE_PBAG_FIELD_ORIGIN);
		setFlag(pPbag, LIVE_PBAG_FIELD_POSITION);
	}
	return stat;
}


/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetAction(_in_  PBAG_HANDLE handle, _out_ XULONG *pAction)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetAction")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_STRATEGY, pAction, &pPbag);

	if (stat == X_OK)
		*pAction = pPbag->fields.action;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetStrategy(_in_  PBAG_HANDLE handle, _out_ XULONG *pStrategy)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetStrategy")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_STRATEGY, pStrategy, &pPbag);

	if (stat == X_OK)
		*pStrategy = pPbag->fields.strategy;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetPriority(_in_  PBAG_HANDLE handle, _out_ E_JOB_PRIORITY *pPriority)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetPriority")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_PRIORITY, pPriority, &pPbag);

	if (stat == X_OK)
		*pPriority = pPbag->fields.priority;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetRunningPriority(_in_  PBAG_HANDLE handle, _out_ E_JOB_PRIORITY *pRunning_priority)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetRunningPriority")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_RUNNING_PRIORITY, pRunning_priority, &pPbag);

	if (stat == X_OK)
		*pRunning_priority = pPbag->fields.running_priority;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetSpecificPhysicalTuner(_in_  PBAG_HANDLE handle, _out_ int *pSpecific_physical_tuner)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetSpecificPhysicalTuner")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER, pSpecific_physical_tuner, &pPbag);

	if (stat == X_OK)
		*pSpecific_physical_tuner = pPbag->fields.specific_physical_tuner;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetStopMode(_in_  PBAG_HANDLE handle, _out_ XSTOP_MODE *pStop_mode)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetStopMode")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_STOP_MODE, pStop_mode, &pPbag);

	if (stat == X_OK)
		*pStop_mode = pPbag->fields.stop_mode;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetSpeed(_in_  PBAG_HANDLE handle, _out_ XLONG *pSpeed)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetSpeed")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_SPEED, pSpeed, &pPbag);

	if (stat == X_OK)
		*pSpeed = pPbag->fields.speed;

	return stat;
}

PUBFUNC XSTATUS Live_Pbag_GetDecoderType(_in_ PBAG_HANDLE handle, _in_ XDECODER_TYPE *dec_type)
{

    XDEBUG_DEFINE_FUNC("Live_Pbag_GetDecoderType")
    LIVE_PBAG *pPbag;
    XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_DECODER_TYPE, dec_type, &pPbag);

    if (stat == X_OK)
        *dec_type = pPbag->fields.live_decoder_type;

    return stat;
    
}

PUBFUNC XSTATUS Live_Pbag_GetLiveType(_in_  PBAG_HANDLE handle, _out_ XLONG *pLiveType)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetLiveType")
	LIVE_PBAG *pPbag;
	
	XSTATUS stat = validateForGet(handle, LIVE_PBAG_FIELD_LIVE_TYPE, pLiveType, &pPbag);

	if (stat == X_OK)
	{
		*pLiveType = pPbag->fields.live_type;
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetPosition(
					_in_  PBAG_HANDLE handle,
					_out_ XPOSITION_OFFSET *pOrigin,
					_out_ XLONG *pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetPosition")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle,LIVE_PBAG_FIELD_ORIGIN,pOrigin,
						&pPbag);

	if(stat == X_OK)
		stat = validateForGet(handle,LIVE_PBAG_FIELD_POSITION,pPosition_in_ms,
						&pPbag);

	if (stat == X_OK) {
		*pOrigin		 = pPbag->fields.origin;
		*pPosition_in_ms = pPbag->fields.position_in_ms;
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetAll(
	    _in_	PBAG_HANDLE handle,
		_out_	XULONG		*pAction,
		_out_	XULONG		*pStrategy,
		_out_	E_JOB_PRIORITY	*pPriority,
		_out_	E_JOB_PRIORITY	*pRunning_priority,
		_out_	int			*pSpecific_physical_tuner,
		_out_	XSTOP_MODE	*pStop_mode,
		_out_ XLONG				*pSpeed,
		_out_ XPOSITION_OFFSET	*pOrigin,
		_out_ XDURATION			*pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetAll")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		if ((stat == X_OK) && (pAction != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_ACTION) == XTRUE)
				*pAction = pPbag->fields.action;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pStrategy != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_STRATEGY) == XTRUE)
				*pStrategy = pPbag->fields.strategy;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pPriority != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_PRIORITY) == XTRUE)
				*pPriority = pPbag->fields.priority;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pRunning_priority != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_RUNNING_PRIORITY) == XTRUE)
				*pRunning_priority = pPbag->fields.running_priority;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pSpecific_physical_tuner != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER) == XTRUE)
				*pSpecific_physical_tuner = pPbag->fields.specific_physical_tuner;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pStop_mode != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_STOP_MODE) == XTRUE)
				*pStop_mode = pPbag->fields.stop_mode;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pSpeed != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_SPEED) == XTRUE)
				*pSpeed = pPbag->fields.speed;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pOrigin != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_ORIGIN) == XTRUE)
				*pOrigin = pPbag->fields.origin;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pPosition_in_ms != XNULL))
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_POSITION) == XTRUE)
				*pPosition_in_ms = pPbag->fields.position_in_ms;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Live_Pbag_GetAllSetItems(
					_in_  PBAG_HANDLE	handle,
					_out_ XULONG		*pAction,
					_out_ XBOOL			*pAction_isSet,
					_out_ XULONG		*pStrategy,
					_out_ XBOOL			*pStrategy_isSet,
					_out_ E_JOB_PRIORITY		*pPriority,
					_out_ XBOOL			*pPriority_isSet,
					_out_ E_JOB_PRIORITY		*pRunning_priority,
					_out_ XBOOL			*pRunning_priority_isSet,
					_out_ int			*pSpecific_physical_tuner,
					_out_ XBOOL			*pSpecific_physical_tuner_isSet,
					_out_ XSTOP_MODE	*pStop_mode,
					_out_ XBOOL			*pStop_mode_isSet,
					_out_ XLONG				*pSpeed,
					_out_ XBOOL				*pSpeed_isSet,
					_out_ XPOSITION_OFFSET	*pOrigin,
					_out_ XBOOL				*pOrigin_isSet,
					_out_ XDURATION			*pPosition_in_ms,
					_out_ XBOOL				*pPosition_in_ms_isSet,
					_out_ XULONG		    *pLive_type,
					_out_ XBOOL				*pLive_type_is_set,
					_out_ XDECODER_TYPE      *pDecoder_type,
					_out_ XBOOL             *pDecoder_type_set)
{
	XDEBUG_DEFINE_FUNC("Live_Pbag_GetAllSetItems")
	LIVE_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		/* Action */
		if (pAction_isSet != XNULL)
		{
			*pAction_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_ACTION);
		}

		if (pAction != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_ACTION) == XTRUE)
				*pAction = pPbag->fields.action;
		}

		/* Strategy */
		if (pStrategy_isSet != XNULL)
		{
			*pStrategy_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_STRATEGY);
		}

		if (pStrategy != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_STRATEGY) == XTRUE)
				*pStrategy = pPbag->fields.strategy;
		}

		/* Priority */
		if (pPriority_isSet != XNULL)
		{
			*pPriority_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_PRIORITY);
		}

		if (pPriority != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_PRIORITY) == XTRUE)
				*pPriority = pPbag->fields.priority;
		}

		/* Running Priority */
		if (pRunning_priority_isSet != XNULL)
		{
			*pRunning_priority_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_RUNNING_PRIORITY);
		}

		if (pRunning_priority != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_RUNNING_PRIORITY) == XTRUE)
				*pRunning_priority = pPbag->fields.running_priority;
		}

		/* Specific physical tuner */
		if (pSpecific_physical_tuner_isSet != XNULL)
		{
			*pSpecific_physical_tuner_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER);
		}

		if (pSpecific_physical_tuner != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER) == XTRUE)
				*pSpecific_physical_tuner = pPbag->fields.specific_physical_tuner;
		}

		/* Stop Mode */
		if (pStop_mode_isSet != XNULL)
		{
			*pStop_mode_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_STOP_MODE);
		}


		if (pStop_mode != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_STOP_MODE) == XTRUE)
				*pStop_mode = pPbag->fields.stop_mode;
		}

		/* Speed */
		if (pSpeed_isSet != XNULL)
		{
			*pSpeed_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_SPEED);
		}

		if (pSpeed != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_SPEED) == XTRUE)
				*pSpeed = pPbag->fields.speed;
		}

		/* Origin */
		if (pOrigin_isSet != XNULL)
		{
			*pOrigin_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_ORIGIN);
		}

		if (pOrigin != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_ORIGIN) == XTRUE)
				*pOrigin = pPbag->fields.origin;
		}

		/* Position */
		if (pPosition_in_ms_isSet != XNULL)
		{
			*pPosition_in_ms_isSet = getFlag(pPbag, LIVE_PBAG_FIELD_POSITION);
		}

		if (pPosition_in_ms != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_POSITION) == XTRUE)
				*pPosition_in_ms = pPbag->fields.position_in_ms;
		}
		if (pLive_type_is_set != XNULL)
		{ 
		  *pLive_type_is_set = getFlag(pPbag, LIVE_PBAG_FIELD_LIVE_TYPE);
		}
		
         /* Type of Live regular /dummy Live( for RB) */
		if (pLive_type != XNULL)
		{
			if (getFlag(pPbag, LIVE_PBAG_FIELD_LIVE_TYPE) == XTRUE)
				*pLive_type = pPbag->fields.live_type;
		}

        /* Setting Decoder type for 4K only */
        if(pDecoder_type_set != NULL)
        {
            *pDecoder_type_set = getFlag(pPbag,LIVE_PBAG_FIELD_DECODER_TYPE);
        }
        if (pDecoder_type != NULL)
        {
            if(getFlag(pPbag,LIVE_PBAG_FIELD_DECODER_TYPE) == XTRUE)
                *pDecoder_type = pPbag->fields.live_decoder_type;
        }
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------*/

PRVFUNC void setAllFields(
				LIVE_PBAG *pPbag,
				XULONG action,
				XULONG strategy,
				E_JOB_PRIORITY priority,
				E_JOB_PRIORITY running_priority,
				int specific_physical_tuner,
				XSTOP_MODE stop_mode,
				XLONG speed,
				XPOSITION_OFFSET origin,
				XDURATION position_in_ms,
				XULONG live_type)
{
	pPbag->fields.action = action;
	setFlag(pPbag, LIVE_PBAG_FIELD_ACTION);

	pPbag->fields.strategy		 = strategy;
	setFlag(pPbag, LIVE_PBAG_FIELD_STRATEGY);

	pPbag->fields.priority = priority;
	setFlag(pPbag, LIVE_PBAG_FIELD_PRIORITY);

	pPbag->fields.running_priority = running_priority;
	setFlag(pPbag, LIVE_PBAG_FIELD_RUNNING_PRIORITY);

	pPbag->fields.specific_physical_tuner  = specific_physical_tuner;
	setFlag(pPbag, LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER);

	pPbag->fields.stop_mode = stop_mode;
	setFlag(pPbag, LIVE_PBAG_FIELD_STOP_MODE);
	
	pPbag->fields.live_type = live_type;
	setFlag(pPbag, LIVE_PBAG_FIELD_LIVE_TYPE);
	
		
	if(speed != XPVR_IP_LIVE_SPEED_ILLEGAL)
	{
		pPbag->fields.speed = speed;
		setFlag(pPbag, LIVE_PBAG_FIELD_SPEED);
	}

	if(origin != XPVR_IP_LIVE_ORIGIN_ILLEGAL)
	{
		pPbag->fields.origin		 = origin;
		setFlag(pPbag, LIVE_PBAG_FIELD_ORIGIN);
	}

	if(position_in_ms != XPVR_IP_LIVE_OFFSET_ILLEGAL)
	{
		pPbag->fields.position_in_ms = position_in_ms;
		setFlag(pPbag, LIVE_PBAG_FIELD_POSITION);
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(LIVE_PBAG *pPbag, LIVE_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void unsetFlag(LIVE_PBAG *pPbag, LIVE_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XFALSE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(LIVE_PBAG *pPbag, LIVE_PBAG_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_LIVE, &isValid);
	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

	if( stat != X_OK )
	{
		XDEBUG_WARNING_0(0u,"Invalid handle or wrong tag (not a LIVE pbag)");
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,	_in_ LIVE_PBAG_FIELD field,
							   _in_ void *pParm,			_out_ LIVE_PBAG **ppPbag)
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

PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, LIVE_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		stat = retrievePbag(handle, ppPbag);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, LIVE_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	*ppPbag = Pbag_GetPbagPtr(handle);
	if (*ppPbag == XNULL) {
		stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}
