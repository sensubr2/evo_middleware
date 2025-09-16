/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : play_pbag.c
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "play_pbag_extension.h"
#include "play_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PLAY_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */


/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
PLAY_PBAG Play_Pbag_Data[PLAY_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* set all bag fields at once */
PRVFUNC void setAllFields(
				PLAY_PBAG *pPbag,
				XLONG speed,
				XPOSITION_OFFSET origin,
				XDURATION position_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
				XDURATION user_last_viewed_position_in_ms,
				XDURATION end_position,
#endif
				XBOOL is_preview_mode,
				XLED_MODE led_mode,
				XSTOP_MODE stop_mode
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
				,XULONG rbHandle,
				XBOOL is_playback_of_content_from_rb
#endif
                );

/* mark the specified field as "set" */
PRVFUNC void setFlag(PLAY_PBAG *pPbag, PLAY_PBAG_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(PLAY_PBAG *pPbag, PLAY_PBAG_FIELD field);

/* validate that the given handle is an active LIVE handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* validate that the give handle is valid and the desired field is "set". Then retrieve the pbag. */
PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,		_in_ PLAY_PBAG_FIELD field,
							   _in_ void *pParm,				_out_ PLAY_PBAG **ppPbag);

/* validate that the give handle is valid and the desired fields are "set". Then retrieve the pbag. */
PRVFUNC XSTATUS validate2ForGet(_in_ PBAG_HANDLE handle,
								_in_ PLAY_PBAG_FIELD field1, _in_ PLAY_PBAG_FIELD field2,
							    _in_ void *pParm1,			_in_ void *pParm2,
								_out_ PLAY_PBAG **ppPbag);

/* retrieve the Pbag associated with the handle, validating that it is a LIVE Pbag handle. */
PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, PLAY_PBAG **ppPbag);

/* retrieve without validation */
PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, PLAY_PBAG **ppPbag);

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

XBOOL Play_Pbag_Constructor	     (void *pPbag)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_Constructor")
	PLAY_PBAG *pPlay_Pbag = pPbag;

	XBOOL result = XTRUE;

	unsigned int pvr_index;
	for (pvr_index = 0; pvr_index < PLAY_PBAG_FIELD_COUNT; pvr_index++)
	{
		pPlay_Pbag->fields.isSet[pvr_index] = XFALSE;
	}

	return result;
}

/*-------------------------------------------------------------------------------*/

XBOOL Play_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_Copy_Constructor")
	PLAY_PBAG *pNewPlay_Pbag    = pNewPbag;
	PLAY_PBAG *pSourcePlay_Pbag = pSourcePbag;

	XBOOL result = XTRUE;

	memcpy(&pNewPlay_Pbag->fields, &pSourcePlay_Pbag->fields, sizeof(pNewPlay_Pbag->fields));

	return result;
}

/*-------------------------------------------------------------------------------*/

void  Play_Pbag_Destructor	     (void)
{
	return;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_Create(PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_Create")
	return Pbag_Create(PBAG_TAG_PLAY, pHandle);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_Copy")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_Copy(source_handle, pHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_CloneHandle")
	XSTATUS stat = validate(source_handle);
	if (stat == X_OK)
		stat = Pbag_CloneHandle(source_handle, pNewHandle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_Destroy")
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_PLAY, pIsValid);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_CreateFromPlayConfig(PBAG_HANDLE *pHandle, XPVR_PLAY_CONFIG *pPlayConfig)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_CreateFromPlayConfig")
	PLAY_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_PLAY, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK) {
		setAllFields(
			pPbag,
			pPlayConfig->speed,
			pPlayConfig->origin,
			pPlayConfig->position_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
			pPlayConfig->user_last_viewed_position_in_ms,
			pPlayConfig->end_position_in_ms,
#endif
			pPlayConfig->is_preview_mode,
			E_XLED_MODE_NORMAL,
			XSTOP_MODE_DEFAULT
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
			,pPlayConfig->rbHandle,
			pPlayConfig->is_recorded_play_back
#endif
            );
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_CreateFullPbag(
					PBAG_HANDLE			*pHandle,
					XLONG				speed,
					XPOSITION_OFFSET	origin,
					XDURATION			position_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
					XDURATION			user_last_viewed_position_in_ms,
					XDURATION           end_position_in_ms,
#endif
					XBOOL				is_preview_mode,
					XLED_MODE			led_mode,
					XSTOP_MODE			stop_mode
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
					,XULONG           rbHandle,
					XBOOL             is_playback_of_content_from_rb
#endif
                    )
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_CreateFullPbag")
	PLAY_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_PLAY, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK)
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		setAllFields(pPbag, speed, origin, position_in_ms, user_last_viewed_position_in_ms,end_position_in_ms, is_preview_mode, led_mode, stop_mode,rbHandle,is_playback_of_content_from_rb);
#else
		setAllFields(pPbag, speed, origin, position_in_ms, is_preview_mode, led_mode, stop_mode);
#endif

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_SetSpeed(_in_ PBAG_HANDLE handle, _in_ XLONG speed)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetSpeed")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.speed = speed;
		setFlag(pPbag, PLAY_PBAG_FIELD_SPEED);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_SetPosition(_in_ PBAG_HANDLE handle, _in_ XPOSITION_OFFSET origin, _in_ XLONG position_in_ms)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetPosition")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.origin		  = origin;
		pPbag->fields.position_in_ms  = position_in_ms;
		setFlag(pPbag, PLAY_PBAG_FIELD_ORIGIN);
		setFlag(pPbag, PLAY_PBAG_FIELD_POSITION);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_Set_End_Position(_in_ PBAG_HANDLE handle, _in_ XLONG end_position_in_ms)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetPosition")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);
	if (stat == X_OK) {
		pPbag->fields.position_in_ms  = end_position_in_ms;
		setFlag(pPbag, PLAY_PBAG_FIELD_END_POSITION);
	}
	return stat;
}
/*-------------------------------------------------------------------------------*/
#endif
PUBFUNC XSTATUS Play_Pbag_SetIsPreviewMode(_in_ PBAG_HANDLE handle, _in_ XBOOL isPreviewMode)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetIsPreviewMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.isPreviewMode = isPreviewMode;
		setFlag(pPbag, PLAY_PBAG_FIELD_IS_PREVIEW_MODE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_SetLedMode(_in_ PBAG_HANDLE handle, _in_ XLED_MODE led_mode)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetLedMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.led_mode = led_mode;
		setFlag(pPbag, PLAY_PBAG_FIELD_LED_MODE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_SetStopMode(_in_ PBAG_HANDLE handle, _in_ XSTOP_MODE stop_mode)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetStopMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.stop_mode = stop_mode;
		setFlag(pPbag, PLAY_PBAG_FIELD_STOP_MODE);
	}
	return stat;
}

PUBFUNC XSTATUS Play_Pbag_SetDecoderType(_in_ PBAG_HANDLE handle, _in_ XDECODER_TYPE decoder_type)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetDecoderType")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);
	if (stat == X_OK) {
		pPbag->fields.decoder_type = decoder_type;
		setFlag(pPbag, PLAY_PBAG_FIELD_DECODER_TYPE);
	}
	return stat;
}
/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_SetProgramType(_in_ PBAG_HANDLE handle,_in_ XPVR_PLAY_PROGRAM_TYPE program_type)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetProgramType")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.prog_type = program_type;
		setFlag(pPbag, PLAY_PBAG_FIELD_PROG_TYPE);
	}
	return stat;
}
/*-------------------------------------------------------------------------------*/
PUBFUNC XSTATUS Play_Pbag_SetContentID(_in_ PBAG_HANDLE  handle, _in_ XUCHAR* content_id,int len)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetContentID")
		PLAY_PBAG *pPbag;

	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{

		memcpy(pPbag->fields.content_id,content_id,len);
		pPbag->fields.content_id_len = (XUCHAR) len;
		setFlag(pPbag, PLAY_PBAG_FIELD_CONTENT_ID);
	}
	return stat;
}

PUBFUNC XSTATUS Play_Pbag_SetRemoteLoggingContent(_in_ PBAG_HANDLE handle,  _in_ XUCHAR* ex_content_logging_details, _in_ XULONG num_of_bytes)
{
    XDEBUG_DEFINE_FUNC("Play_Pbag_SetRemoteLoggingContent")
        PLAY_PBAG *pPbag;

    XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

    if ((stat == X_OK) && (ex_content_logging_details != XNULL) && (num_of_bytes < XPVR_MAX_REMOTE_LOGGING_CONTENT))
    {
        memset(pPbag->fields.ex_content_logging_details, 0, XPVR_MAX_REMOTE_LOGGING_CONTENT);
        memcpy(pPbag->fields.ex_content_logging_details, ex_content_logging_details, num_of_bytes);
        setFlag(pPbag, PLAY_PBAG_FIELD_LOGGING_CONTENT);
    }
    else
    {
        stat = X_ERROR;
    }
    return stat;
}


/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_SetrbHandle(_in_ PBAG_HANDLE handle, _in_ XULONG pRbHandle)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_rbHandle")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.rbHandle  = pRbHandle;
		setFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE);
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/
#endif


#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_Set_is_playback_of_content_from_rb(_in_ PBAG_HANDLE handle, _in_ XBOOL is_playback_of_content_from_rb)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_Set_is_playback_of_content_from_rb")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);
	if (stat == X_OK) {
		pPbag->fields.is_playback_of_content_from_rb  = is_playback_of_content_from_rb;
		setFlag(pPbag, PLAY_PBAG_FIELD_IS_PLAYBACK_OF_CONTENT_FROM_RB);
	}
	return stat;
}
/*-------------------------------------------------------------------------------*/
#endif

PUBFUNC XSTATUS Play_Pbag_SetProgID(	_in_ PBAG_HANDLE  handle, _in_ XPROGRAM_ID prog_id)
{

	XDEBUG_DEFINE_FUNC("Play_Pbag_SetProgID")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.prog_id = prog_id;
		setFlag(pPbag, PLAY_PBAG_FIELD_PROG_ID);
	}
	return stat;


}

PUBFUNC XSTATUS Play_Pbag_SetOfferID(_in_ PBAG_HANDLE  handle, _in_ XULONG offer_id)
{

	XDEBUG_DEFINE_FUNC("Play_Pbag_SetOfferID")
		PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK) {
		pPbag->fields.offer_id = offer_id;
		setFlag(pPbag, PLAY_PBAG_FIELD_OFFER_ID);
	}
	return stat;

}

PUBFUNC XSTATUS Play_Pbag_SetDRMFlags(_in_ PBAG_HANDLE  handle, _in_ XUSHORT drmFlags)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetDRMFlags")
		PLAY_PBAG *pPbag;

	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		pPbag->fields.drm_flags= drmFlags;
		setFlag(pPbag, PLAY_PBAG_FIELD_DRM_FLAGS);
	}
	return stat;
}
PUBFUNC XSTATUS Play_Pbag_SetHFCEM(_in_ PBAG_HANDLE  handle, _in_ HFECM_TYPE* phfecm)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_SetHFCEM")
		PLAY_PBAG *pPbag;

	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		memcpy((pPbag->fields.hfcem).data ,phfecm->data,phfecm->length);
		//(pPbag->fields.hfcem).data =phfecm->data ;
		(pPbag->fields.hfcem).length=phfecm->length;
		 setFlag(pPbag, PLAY_PBAG_FIELD_HFCEM);
	}
	return stat;
}


#ifdef XTVSER_FEATURE_DRM_ABR_VOD

#if 0

// following function is commented, it may be used in future.

PUBFUNC XSTATUS Play_Pbag_SetKeyFileURI(_in_ PBAG_HANDLE  handle, _in_ KEY_FILE_URI *keyFileURI) {

	XDEBUG_DEFINE_FUNC("Play_Pbag_SetKeyFileURI")

	PLAY_PBAG *pPbag;

	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		memcpy((pPbag->fields.key_file_uri).uri, keyFileURI->uri, keyFileURI->length);

		pPbag->fields.key_file_uri.length = keyFileURI->length;

		setFlag(pPbag, PLAY_PBAG_FIELD_KEYFILEURI);
	}

	return stat;
}

#endif

PUBFUNC XSTATUS Play_Pbag_SetPhysicalContentID(_in_ PBAG_HANDLE  handle, _in_ PHYSICAL_CONTENT_ID *physicalContentID) {

	XDEBUG_DEFINE_FUNC("Play_Pbag_SetPhysicalContentID")

	PLAY_PBAG *pPbag;

	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		memcpy(pPbag->fields.physical_content_id.physical_content_identifier,
				physicalContentID->physical_content_identifier, physicalContentID->length);

		pPbag->fields.physical_content_id.length = physicalContentID->length;

		setFlag(pPbag, PLAY_PBAG_FIELD_PHYSICAL_CONTENT_ID);
	}

	return stat;

}


PUBFUNC XSTATUS Play_Pbag_SetDeliveryType(_in_ PBAG_HANDLE  handle, _in_ XULONG delivery_type) {

	XDEBUG_DEFINE_FUNC("Play_Pbag_SetDeliveryType")

	PLAY_PBAG *pPbag;

	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		pPbag->fields.delivery_type = delivery_type;
		setFlag(pPbag, PLAY_PBAG_FIELD_DELIVERY_TYPE);
	}

	return stat;

}



#endif

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetSpeed(_in_  PBAG_HANDLE handle, _out_ XLONG *pSpeed)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetSpeed")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_SPEED, pSpeed, &pPbag);

	if (stat == X_OK)
		*pSpeed = pPbag->fields.speed;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetPosition(
					_in_  PBAG_HANDLE handle,
					_out_ XPOSITION_OFFSET *pOrigin,
					_out_ XLONG *pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetPosition")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validate2ForGet(handle,
						PLAY_PBAG_FIELD_ORIGIN,
						PLAY_PBAG_FIELD_POSITION,
						pOrigin,
						pPosition_in_ms,
						&pPbag);

	if (stat == X_OK) {
		*pOrigin		 = pPbag->fields.origin;
		*pPosition_in_ms = pPbag->fields.position_in_ms;
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetIsPreviewMode(_in_  PBAG_HANDLE handle, _out_ XBOOL *pIsPreviewMode)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetIsPreviewMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_IS_PREVIEW_MODE, pIsPreviewMode, &pPbag);

	if (stat == X_OK)
		*pIsPreviewMode = pPbag->fields.isPreviewMode;

	return stat;
}

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetEndPosition(_in_  PBAG_HANDLE handle, _out_ XDURATION *pEnd_position)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetEndPosition")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_END_POSITION, pEnd_position, &pPbag);

	if (stat == X_OK)
		*pEnd_position = pPbag->fields.end_position;

	return stat;
}
#endif

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetLedMode(_in_  PBAG_HANDLE handle, _out_ XLED_MODE *pLed_mode)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetLedMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_LED_MODE, pLed_mode, &pPbag);

	if (stat == X_OK)
		*pLed_mode = pPbag->fields.led_mode;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetStopMode(_in_  PBAG_HANDLE handle, _out_ XSTOP_MODE *pStop_mode)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetStopMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_STOP_MODE, pStop_mode, &pPbag);

	if (stat == X_OK)
		*pStop_mode = pPbag->fields.stop_mode;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetDecoderType(_in_  PBAG_HANDLE handle, _out_ XDECODER_TYPE *decoder_type)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetDecoderType")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_DECODER_TYPE, decoder_type, &pPbag);
	if (stat == X_OK)
		*decoder_type = pPbag->fields.decoder_type;
	return stat;
}

PUBFUNC XSTATUS Play_Pbag_GetProgramType(_in_  PBAG_HANDLE handle, _out_ XPVR_PLAY_PROGRAM_TYPE *program_type)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetProgramType")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_PROG_TYPE, program_type, &pPbag);

	if (stat == X_OK)
		*program_type = pPbag->fields.prog_type;

	return stat;
}


/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Play_Pbag_GetProgID(	_in_ PBAG_HANDLE  handle, _out_ XPROGRAM_ID *prog_id)
{

	XDEBUG_DEFINE_FUNC("Play_Pbag_GetProgID")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_PROG_ID, prog_id, &pPbag);

	if (stat == X_OK)
		*prog_id = pPbag->fields.prog_id;

	return stat;
}

/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetrbHandle(_in_  PBAG_HANDLE handle, _out_ XULONG *pRbHandle)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetLedMode")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_RB_HANDLE, pRbHandle, &pPbag);
	if (stat == X_OK)
		*pRbHandle = pPbag->fields.rbHandle;
	return stat;
}
/*-------------------------------------------------------------------------------*/
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetIs_playback_of_content_from_rb(_in_  PBAG_HANDLE handle, _out_ XBOOL *pIs_playback_of_content_from_rb)
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetIs_playback_of_content_from_rb")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, PLAY_PBAG_FIELD_IS_PLAYBACK_OF_CONTENT_FROM_RB, pIs_playback_of_content_from_rb, &pPbag);

	if (stat == X_OK)
		*pIs_playback_of_content_from_rb = pPbag->fields.is_playback_of_content_from_rb;

	return stat;
}
#endif

PUBFUNC XSTATUS Play_Pbag_GetAll(
	    _in_  PBAG_HANDLE		handle,
		_out_ XLONG				*pSpeed,
		_out_ XPOSITION_OFFSET	*pOrigin,
		_out_ XDURATION			*pPosition_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		_out_ XDURATION         *pEnd_position,
#endif
		_out_ XBOOL				*pIsPreviewMode,
		_out_ XLED_MODE			*pLed_mode,
		_out_ XSTOP_MODE		*pStop_mode
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		,_out_  XULONG         *pRbHandle,
		 _out_  XBOOL          *pIs_playback_of_content_from_rb
#endif
         )
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetAll")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		if ((stat == X_OK) && (pSpeed != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_SPEED) == XTRUE)
				*pSpeed = pPbag->fields.speed;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pOrigin != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_ORIGIN) == XTRUE)
				*pOrigin = pPbag->fields.origin;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pPosition_in_ms != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_POSITION) == XTRUE)
				*pPosition_in_ms = pPbag->fields.position_in_ms;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        if ((stat == X_OK) && (pEnd_position != XNULL))
        {
            if (getFlag(pPbag, PLAY_PBAG_FIELD_END_POSITION) == XTRUE)
                *pEnd_position = pPbag->fields.end_position;
            else
                stat = XSTATUS_NOT_INITIALIZED;
        }
#endif

		if ((stat == X_OK) && (pIsPreviewMode != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_IS_PREVIEW_MODE) == XTRUE)
				*pIsPreviewMode = pPbag->fields.isPreviewMode;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}

		if ((stat == X_OK) && (pLed_mode != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_LED_MODE) == XTRUE)
				*pLed_mode = pPbag->fields.led_mode;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}
		if ((stat == X_OK) && (pStop_mode != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_STOP_MODE) == XTRUE)
				*pStop_mode = pPbag->fields.stop_mode;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        if ((stat == X_OK) && (pRbHandle != XNULL))
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE) == XTRUE)
				*pRbHandle = pPbag->fields.rbHandle;
			else
				stat = XSTATUS_NOT_INITIALIZED;
		}
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            if ((stat == X_OK) && (pIs_playback_of_content_from_rb != XNULL))
            {
                if (getFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE) == XTRUE)
                    *pIs_playback_of_content_from_rb = pPbag->fields.is_playback_of_content_from_rb;
                else
                    stat = XSTATUS_NOT_INITIALIZED;
            }
#endif

	}

	return stat;
}
/*-------------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_Pbag_GetBoundaryPBInformation(
                                    _in_  PBAG_HANDLE   handle,
                                    _out_ XULONG     *p_rb_handle,
                                    _out_ XDURATION     *p_start_offset_in_ms,
                                    _out_ XDURATION     *p_last_viewed_offset_in_ms,
                                    _out_ XDURATION     *p_end_offset_in_ms )
{
    XSTATUS stat = XSTATUS_ERROR;
	PLAY_PBAG *pPbag;
	stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
	    if(p_rb_handle!=XNULL)
        {
            if(getFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE)==XTRUE)
            {
               *p_rb_handle = pPbag->fields.rbHandle;
            }
        }
        if(p_start_offset_in_ms!=XNULL)
        {
            if(getFlag(pPbag, PLAY_PBAG_FIELD_POSITION)==XTRUE)
            {
                *p_start_offset_in_ms = pPbag->fields.position_in_ms;
            }
        }

        if(p_last_viewed_offset_in_ms!=XNULL)
        {
            if(getFlag(pPbag, PLAY_PBAG_FIELD_LAST_VIEWED_POSITION)==XTRUE)
            {
                *p_last_viewed_offset_in_ms = pPbag->fields.user_last_viewed_position_in_ms;
            }
        }

        if(p_end_offset_in_ms!=XNULL)
        {
            if(getFlag(pPbag, PLAY_PBAG_FIELD_END_POSITION)==XTRUE)
            {
                *p_end_offset_in_ms =  pPbag->fields.end_position;
            }
        }

    }
    return stat;
}
#endif
PUBFUNC XSTATUS Play_Pbag_GetAllSetItems(
	    _in_  PBAG_HANDLE		handle,
		_out_ XLONG				*pSpeed,
		_out_ XBOOL				*pSpeed_isSet,
		_out_ XPOSITION_OFFSET	*pOrigin,
		_out_ XBOOL				*pOrigin_isSet,
		_out_ XDURATION			*pPosition_in_ms,
		_out_ XBOOL				*pPosition_in_ms_isSet,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		_out_ XDURATION			*pEnd_position,
		_out_ XBOOL				*pEnd_position_in_ms_isSet,
#endif
		_out_ XBOOL				*pIsPreviewMode,
		_out_ XBOOL				*pIsPreviewMode_isSet,
		_out_ XLED_MODE			*pLedMode,
		_out_ XBOOL				*pLedMode_isSet,
		_out_ XSTOP_MODE		*pStopMode,
		_out_ XBOOL				*pStopMode_isSet
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		,_out_ XULONG            *pRbHandle,
		_out_ XULONG            *pRbHandle_isSet,
		_out_ XBOOL             *pIs_playback_of_content_from_rb,
		_out_ XBOOL             *pIs_playback_of_content_from_rb_isSet
#endif
         )
{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetAllFlags")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if (stat == X_OK)
	{
		/* Get only those requested (i.e. ones that have non-null output parameters.) */

		/* Speed */
		if (pSpeed_isSet != XNULL)
		{
			*pSpeed_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_SPEED);
		}

		if (pSpeed != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_SPEED) == XTRUE)
				*pSpeed = pPbag->fields.speed;
		}

		/* Origin */
		if (pOrigin_isSet != XNULL)
		{
			*pOrigin_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_ORIGIN);
		}

		if (pOrigin != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_ORIGIN) == XTRUE)
				*pOrigin = pPbag->fields.origin;
		}

		/* Position */
		if (pPosition_in_ms_isSet != XNULL)
		{
			*pPosition_in_ms_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_POSITION);
		}

		if (pPosition_in_ms != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_POSITION) == XTRUE)
				*pPosition_in_ms = pPbag->fields.position_in_ms;
		}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        /* End Position */
		if (pEnd_position_in_ms_isSet != XNULL)
		{
			*pEnd_position_in_ms_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_END_POSITION);
		}

		if (pEnd_position != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_END_POSITION) == XTRUE)
				*pEnd_position = pPbag->fields.end_position;
		}
#endif
		/* Is Preview Mode */
		if (pIsPreviewMode_isSet != XNULL)
		{
			*pIsPreviewMode_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_IS_PREVIEW_MODE);
		}

		if (pIsPreviewMode != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_IS_PREVIEW_MODE) == XTRUE)
				*pIsPreviewMode = pPbag->fields.isPreviewMode;
		}

		/* Led mode */
		if (pLedMode_isSet != XNULL)
		{
			*pLedMode_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_LED_MODE);
		}

		if (pLedMode != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_LED_MODE) == XTRUE)
				*pLedMode = pPbag->fields.led_mode;
		}

		/* Stop mode */
		if (pStopMode_isSet != XNULL)
		{
			*pStopMode_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_STOP_MODE);
		}

		if (pStopMode != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_STOP_MODE) == XTRUE)
				*pStopMode = pPbag->fields.stop_mode;
		}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        /* RbHandle */
		if (pRbHandle_isSet != XNULL)
		{
			*pRbHandle_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE);
		}

		if (pRbHandle != XNULL)
		{
			if (getFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE) == XTRUE)
				*pRbHandle = pPbag->fields.rbHandle;
		}
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            /* RbHandle */
            if (pIs_playback_of_content_from_rb_isSet != XNULL)
            {
                *pIs_playback_of_content_from_rb_isSet = getFlag(pPbag, PLAY_PBAG_FIELD_IS_PLAYBACK_OF_CONTENT_FROM_RB);
            }

            if (pIs_playback_of_content_from_rb != XNULL)
            {
                if (getFlag(pPbag, PLAY_PBAG_FIELD_IS_PLAYBACK_OF_CONTENT_FROM_RB) == XTRUE)
                    *pIs_playback_of_content_from_rb = pPbag->fields.is_playback_of_content_from_rb;
            }
#endif

	}

	return stat;
}

/*-------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------*/

PRVFUNC void setAllFields(
				PLAY_PBAG *pPbag,
				XLONG speed,
				XPOSITION_OFFSET origin,
				XDURATION position_in_ms,
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
				XDURATION user_last_viewed_position_in_ms,
				XDURATION   end_position,
#endif
				XBOOL is_preview_mode,
				XLED_MODE led_mode,
				XSTOP_MODE stop_mode
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
				,XULONG rbHandle,
				XBOOL is_playback_of_content_from_rb
#endif
                )
{

	pPbag->fields.speed = speed;
	setFlag(pPbag, PLAY_PBAG_FIELD_SPEED);

	pPbag->fields.origin		 = origin;
	setFlag(pPbag, PLAY_PBAG_FIELD_ORIGIN);

	pPbag->fields.position_in_ms = position_in_ms;
	setFlag(pPbag, PLAY_PBAG_FIELD_POSITION);
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
	pPbag->fields.user_last_viewed_position_in_ms = user_last_viewed_position_in_ms;
	setFlag(pPbag, PLAY_PBAG_FIELD_LAST_VIEWED_POSITION);

	pPbag->fields.end_position = end_position;
	setFlag(pPbag, PLAY_PBAG_FIELD_END_POSITION);
#endif
	pPbag->fields.isPreviewMode = is_preview_mode;
	setFlag(pPbag, PLAY_PBAG_FIELD_IS_PREVIEW_MODE);

	pPbag->fields.led_mode = led_mode;
	setFlag(pPbag, PLAY_PBAG_FIELD_LED_MODE);

	pPbag->fields.stop_mode = stop_mode;
	setFlag(pPbag, PLAY_PBAG_FIELD_STOP_MODE);
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    pPbag->fields.rbHandle = rbHandle;

	setFlag(pPbag, PLAY_PBAG_FIELD_RB_HANDLE);
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    pPbag->fields.is_playback_of_content_from_rb = is_playback_of_content_from_rb;
    setFlag(pPbag, PLAY_PBAG_FIELD_IS_PLAYBACK_OF_CONTENT_FROM_RB);
#endif

}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(PLAY_PBAG *pPbag, PLAY_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(PLAY_PBAG *pPbag, PLAY_PBAG_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_PLAY, &isValid);
	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

	if (stat != X_OK)
	{
		XDEBUG_WARNING_0(0u,"Invalid handle or wrong tag (not a PLAY pbag)");
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,	_in_ PLAY_PBAG_FIELD field,
							   _in_ void *pParm,		_out_ PLAY_PBAG **ppPbag)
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

PRVFUNC XSTATUS validate2ForGet(_in_ PBAG_HANDLE handle,
								_in_ PLAY_PBAG_FIELD field1, _in_ PLAY_PBAG_FIELD field2,
							    _in_ void *pParm1,			 _in_ void *pParm2,
								_out_ PLAY_PBAG **ppPbag)
{
	XDEBUG_DEFINE_FUNC("validate2ForGet")
	XSTATUS stat = X_OK;

	if ((pParm1 == XNULL) || (pParm2 == XNULL)) {
		stat = XSTATUS_NULL_POINTER;
	}

	if (stat == X_OK)
		stat = validateAndRetrievePbag(handle, ppPbag);

	if ( (stat == X_OK) &&
		 ( (getFlag(*ppPbag, field1) != XTRUE) || getFlag(*ppPbag, field2) != XTRUE ) )
		stat = XSTATUS_NOT_INITIALIZED;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, PLAY_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		stat = retrievePbag(handle, ppPbag);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, PLAY_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	*ppPbag = Pbag_GetPbagPtr(handle);
	if (*ppPbag == XNULL) {
		stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}


#ifdef XTVSER_FEATURE_DRM_ABR_VOD

PUBFUNC XSTATUS Play_Pbag_GetAbrVodFields(
	    _in_  PBAG_HANDLE		handle,
		_out_ XULONG				*pOffer_id,
		_out_ XUSHORT	*pDrm_Flags,
		_out_ XUCHAR*	pContent_id,
		_out_ XUCHAR* pContent_id_length,
		_out_ HFECM_TYPE*	phfcem,
		_out_ PHYSICAL_CONTENT_ID *pPhysical_content_id,
		_out_ XLONG *pInitial_playback_position,
		_out_ XULONG *pDelivery_type
)

#else

PUBFUNC XSTATUS Play_Pbag_GetAbrVodFields(
	    _in_  PBAG_HANDLE		handle,
		_out_ XULONG				*pOffer_id,
		_out_ XUSHORT	*pDrm_Flags,
		_out_ XUCHAR*	pContent_id,
		_out_ XUCHAR* pContent_id_length,
		_out_ HFECM_TYPE*	phfcem
)


#endif


{
	XDEBUG_DEFINE_FUNC("Play_Pbag_GetAbrVodFields")
	PLAY_PBAG *pPbag;
	XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

	if ((stat == X_OK) && (pOffer_id != XNULL))
	{
		if (getFlag(pPbag, PLAY_PBAG_FIELD_OFFER_ID) == XTRUE)
			*pOffer_id = pPbag->fields.offer_id;
		else
			stat = XSTATUS_NOT_INITIALIZED;
	}

	if ((stat == X_OK) && (pDrm_Flags != XNULL))
	{
		if (getFlag(pPbag, PLAY_PBAG_FIELD_DRM_FLAGS) == XTRUE)
			*pDrm_Flags = pPbag->fields.drm_flags;

		else
			stat = XSTATUS_NOT_INITIALIZED;
	}
	if ((stat == X_OK) && (pContent_id != XNULL))
	{
		if (getFlag(pPbag, PLAY_PBAG_FIELD_CONTENT_ID) == XTRUE)
		{
			memcpy(pContent_id,pPbag->fields.content_id,(XUSHORT)pPbag->fields.content_id_len);
			*pContent_id_length = pPbag->fields.content_id_len;
		} else {
			stat = XSTATUS_NOT_INITIALIZED;
		}
	}
	if ((stat == X_OK) && (phfcem != XNULL))
	{
		if (getFlag(pPbag, PLAY_PBAG_FIELD_HFCEM) == XTRUE)
		{
			memcpy(phfcem->data, pPbag->fields.hfcem.data, pPbag->fields.hfcem.length);
			phfcem->length=(pPbag->fields.hfcem).length;
		} else {
 			stat = XSTATUS_NOT_INITIALIZED;
		}
	}

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
	#if 0
		//following lines commented, may be used in future

		if( (stat == X_OK) && (XNULL != pkey_file_uri)) {
			if (getFlag(pPbag, PLAY_PBAG_FIELD_KEYFILEURI) == XTRUE ) {
				pkey_file_uri->uri = (pPbag->fields.key_file_uri).uri;
				pkey_file_uri->length = (pPbag->fields.key_file_uri).length;
			}else {
				stat = XSTATUS_NOT_INITIALIZED;
			}
		}
	#endif


	if( (stat == X_OK) && (XNULL != pPhysical_content_id)) {
			if (getFlag(pPbag, PLAY_PBAG_FIELD_PHYSICAL_CONTENT_ID) == XTRUE ) {
				memcpy(pPhysical_content_id->physical_content_identifier,
					   pPbag->fields.physical_content_id.physical_content_identifier,
					   pPbag->fields.physical_content_id.length);
				pPhysical_content_id->length = (pPbag->fields.physical_content_id).length;
			} else {
				stat = XSTATUS_NOT_INITIALIZED;
			}
	}

	if((XNULL!=pInitial_playback_position)){

		if(getFlag(pPbag,PLAY_PBAG_FIELD_POSITION)==XTRUE)
		{
			*pInitial_playback_position = pPbag->fields.position_in_ms;
		}

	}

	if(XNULL!=pDelivery_type){

		if(getFlag(pPbag,PLAY_PBAG_FIELD_DELIVERY_TYPE)==XTRUE)
		{
			*pDelivery_type = pPbag->fields.delivery_type;
		}
	}

#endif

	return stat;
}

PUBFUNC XSTATUS Play_Pbag_GetRemoteLoggingContent(_in_ PBAG_HANDLE handle, _out_ XUCHAR* ex_content_logging_details)
{
    XDEBUG_DEFINE_FUNC("Play_Pbag_GetRemoteLoggingContent")
    PLAY_PBAG *pPbag;
    XSTATUS stat = validateAndRetrievePbag(handle, &pPbag);

    if ((stat == X_OK) && (ex_content_logging_details != XNULL))
    {
        if (getFlag(pPbag, PLAY_PBAG_FIELD_LOGGING_CONTENT) == XTRUE) {
            memcpy(ex_content_logging_details, pPbag->fields.ex_content_logging_details, XPVR_MAX_REMOTE_LOGGING_CONTENT);
        }
        else{
            stat = XSTATUS_NOT_INITIALIZED;
        }
    }

    return stat;
}

