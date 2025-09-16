/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "x37_pvr.h"

#include "xpvr_cdu_stubs.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef __cplusplus
#endif

/*===========================================================================*/
PUBFUNC void X37_PVR_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_SetEnabled(_in_ XBOOL enabled,
                                _in_ XPVR_ENABLED_INFO *pEnabledInfo                                )
{
	XDEBUG_DEFINE_FUNC(XPVR_SetEnabled)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetEnabled(_out_ XBOOL * pEnabled                                                    ,
                                _out_ XPVR_ENABLED_INFO *pEnabledInfo                                      )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetEnabled)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StopCurrentRecording ( _in_ XPROGRAM_ID prog_id )
{
	XDEBUG_DEFINE_FUNC(XPVR_StopCurrentRecording)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetProgramInfo (
            _in_  XPROGRAM_ID prog_id,
            _out_ XPVR_PROGRAM_INFO *pProg_info                                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetProgramInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS:
			ret = XSTATUS_OK;
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetXconnConnId(
            _in_ XCONNID      conn_id,
            _out_ XCONNECTION *pActive_xconn                    ,
            _out_ XCONNECTION *pPending_xconn                    )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetXconnConnId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_QueryStreamComponent (
            _in_  XCONNECTION  connection,
            _in_  MW_STREAM_COMPONENT_REF *pComponent_ref                                  ,
            _out_ XBOOL        *pIs_present                                                ,
            _out_ MW_STREAM_COMPONENT_DATA       *pComponent_data                          )
{
	XDEBUG_DEFINE_FUNC(XPVR_QueryStreamComponent)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetXconnInfo (_in_ XCONNECTION connection,
                           _out_ XPVR_XCON_INFO *pXcon_info                                 )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetXconnInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_FindXconnByDest(
        _in_  XLOCATOR 		 *pDest                                      ,
        _out_ int                *pNum_items_found                           ,
        _out_ XCONNECTION        *pConnections                                )
{
	XDEBUG_DEFINE_FUNC(XPVR_FindXconnByDest)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartPlayProgram(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                         ,
            _in_  XPVR_PLAY_PARAMS_HANDLE   play_params                               ,
            _out_ XCONNECTION        *pPlay_handle                                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartPlayProgram)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartVODPlay(
            _in_  XLOCATOR				*pSrc				  ,
            _in_  XLOCATOR 				*pDest                 ,
            _in_  XPVR_VOD_PLAY_CONFIG  *pConfig_params        ,
            _out_ XCONNECTION			*pVodPlay_handle          )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartVODPlay)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StopPlay(
            _in_ XCONNECTION play_handle,
            _in_ XSTOP_MODE  stop_mode )
{
	XDEBUG_DEFINE_FUNC(XPVR_StopPlay)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayConfigUpdate(_in_ XCONNECTION xconn  ,
							  _in_ XPVR_PLAY_PARAMS_HANDLE play_params  )
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayConfigUpdate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_SetSpeed(
            _in_ XCONNECTION play_handle,
            _in_ XLONG       speed )
{
	XDEBUG_DEFINE_FUNC(XPVR_SetSpeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetSpeed(
            _in_ XCONNECTION play_handle,
            _out_ XLONG      *pSpeed                                       )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetSpeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms )
{
	XDEBUG_DEFINE_FUNC(XPVR_SetPosition)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetPosition(
            _in_  XCONNECTION play_handle,
            _out_ XLONG       *pPosition_in_ms                                       )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetPosition)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetRecordTime(_in_  XCONNECTION play_xcon,
			   _out_ XTIME    *pRecord_time                           )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetRecordTime)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetPlayInterruptionReason (
		 _in_  XCONNECTION play_xconn,
		 _out_ XRECORD_REASON *pLast_reason                                                )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetPlayInterruptionReason)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsCreate (XPVR_PLAY_PARAMS_HANDLE *pPlay_params )
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsCreate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsDestroy (XPVR_PLAY_PARAMS_HANDLE play_params)
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsDestroy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsSetSpeed (XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed)
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsSetSpeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsSetDecoderType (XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type)
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsSetDecoderType)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsSetPosition (XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsSetPosition)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsSetPreviewMode (XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode)
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsSetPreviewMode)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_PlayParamsSetLedMode (XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode)
{
	XDEBUG_DEFINE_FUNC(XPVR_PlayParamsSetLedMode)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsCreate  (
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  *pParams )
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsCreate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsDestroy  (
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  params)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsDestroy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE  ppc_mode)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsSetMode)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition (
				XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
				XPOSITION_OFFSET origin, XLONG position_in_ms)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_IsPlaybackPossible(
	_in_ XPROGRAM_ID prog_id,
	_in_  XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState  )
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_IsPlaybackPossible)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(
	_in_  XPROGRAM_ID prog_id,
    _in_  XLOCATOR *pDest ,
	_in_  XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_out_ XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle  ,
	_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state )
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_CreatePlaybackPossibleMonitor)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(
	_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle)
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_CTRANSFER_GetMonitorProgramId(
	_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle,
	_out_ XPROGRAM_ID *pProg_id  )
{
	XDEBUG_DEFINE_FUNC(XPVR_CTRANSFER_GetMonitorProgramId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartLiveEx(
            _in_  XLOCATOR 		*pSrc                                                     ,
            _in_  XLOCATOR 		*pDest                                                    ,
            _in_  XPVR_LIVE_PARAMS_HANDLE       live_params                                          ,
            _out_ XCONNECTION           *pLive_handle                                             )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartLiveEx)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StopLiveViewing( _in_ XCONNECTION live_handle )
{
	XDEBUG_DEFINE_FUNC(XPVR_StopLiveViewing)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StopLiveOnDestination( _in_ XLOCATOR *pDest                                    )
{
	XDEBUG_DEFINE_FUNC(XPVR_StopLiveOnDestination)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveConfigUpdate(_in_ XCONNECTION xconn ,
							  _in_ XPVR_LIVE_HANDLE live_handle ,
							  _in_ XPVR_LIVE_PARAMS_HANDLE live_params )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveConfigUpdate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetLiveXconnection(
		_in_ XLOCATOR *pDest                                          ,
		_out_ XCONNECTION *pLive_xconn                                 )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetLiveXconnection)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetLiveTuner(
		_in_ XLOCATOR *pDest                                      ,
		_out_ XULONG *pTuner_num                                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetLiveTuner)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetTuningState(
		_out_ XPVR_TUNING_STATE *pTuningConnState                                 ,
		_out_ XDURATION *pStateDuration                                           )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetTuningState)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetLiveHandles(int max_handles_num, XPVR_LIVE_HANDLE *pLive_handles , int *pNum_handles )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetLiveHandles)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_SetLiveStopMode(XCONNECTION live_handle, XSTOP_MODE  stop_mode)
{
	XDEBUG_DEFINE_FUNC(XPVR_SetLiveStopMode)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsCreate (XPVR_LIVE_PARAMS_HANDLE *pLive_params )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsCreate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsDestroy (XPVR_LIVE_PARAMS_HANDLE live_params)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsDestroy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsSetAction (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsSetAction)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsSetStrategy (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsSetStrategy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsSetPriority (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG priority)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsSetPriority)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsSetRunningPriority( XPVR_LIVE_PARAMS_HANDLE live_params,
										   XULONG running_priority)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsSetRunningPriority)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsSetPhysicalTuner (XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsSetPhysicalTuner)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveParamsSetStopMode (XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE  stop_mode)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveParamsSetStopMode)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoCreate(XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_INFO_HANDLE *pLive_info_handle )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoCreate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoDestroy(XPVR_LIVE_INFO_HANDLE live_info_handle)
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoDestroy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoGetSource(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pSrc  )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoGetSource)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoGetDestination(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoGetDestination)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoGetXconn(XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoGetXconn)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoGetStrategy(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoGetStrategy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_LiveInfoGetAction(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pAction  )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoGetAction)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
    XSTATUS XPVR_LiveInfoGetStatus(XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus )
{
	XDEBUG_DEFINE_FUNC(XPVR_LiveInfoGetStatus)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartDtune(
            _in_  XLOCATOR 		*pSrc                                                     ,
            _in_  XPVR_DTUNE_PARAMS_HANDLE       dtune_params                                          ,
            _out_ XPVR_DTUNE_HANDLE           *pDtune_handle                                             )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartDtune)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StopDtune( _in_ XPVR_DTUNE_HANDLE dtune_handle )
{
	XDEBUG_DEFINE_FUNC(XPVR_StopDtune)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetDtuneTuner(
		_in_ XPVR_DTUNE_HANDLE dtune_handle                        ,
		_out_ XULONG *pTuner_num                                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetDtuneTuner)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_SetDtunePriority(
		_in_ XPVR_DTUNE_HANDLE dtune_handle                        ,
		_in_ E_JOB_PRIORITY priority)
{
	XDEBUG_DEFINE_FUNC(XPVR_SetDtunePriority)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_DtuneParamsCreate (XPVR_DTUNE_PARAMS_HANDLE *pDtune_params )
{
	XDEBUG_DEFINE_FUNC(XPVR_DtuneParamsCreate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_DtuneParamsDestroy (XPVR_DTUNE_PARAMS_HANDLE dtune_params)
{
	XDEBUG_DEFINE_FUNC(XPVR_DtuneParamsDestroy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_DtuneParamsSetPriority (XPVR_DTUNE_PARAMS_HANDLE dtune_params, E_JOB_PRIORITY priority)
{
	XDEBUG_DEFINE_FUNC(XPVR_DtuneParamsSetPriority)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetDtuneHandles(_in_ int max_handles_num,
			  			 	_out_ XPVR_DTUNE_HANDLE *pDtune_handles ,
						   	_out_ int *pNum_handles )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetDtuneHandles)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_DtuneInfoCreate( _in_ XPVR_DTUNE_HANDLE dtune_handle,
							_out_ XPVR_DTUNE_INFO_HANDLE *pDtune_info_handle )
{
	XDEBUG_DEFINE_FUNC(XPVR_DtuneInfoCreate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_DtuneInfoDestroy(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle)
{
	XDEBUG_DEFINE_FUNC(XPVR_DtuneInfoDestroy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
    XSTATUS XPVR_DtuneInfoGetStatus(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle , 
							 	   _out_ XPVR_DTUNE_STATUS *pStatus )
{
	XDEBUG_DEFINE_FUNC(XPVR_DtuneInfoGetStatus)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RB_StartReviewBuffer (     _in_ XLOCATOR			*pSrc                                  ,
				        	_in_ XLOCATOR			*pDest                                 ,
						_in_ XPVR_RB_CONFIG		*pRb_config                            ,
						_out_ XPVR_RB_HANDLE	        *pRb_handle                            )
{
	XDEBUG_DEFINE_FUNC(XPVR_RB_StartReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_RB_StopReviewBuffer (_in_ XPVR_RB_HANDLE rb_handle)
{
	XDEBUG_DEFINE_FUNC(XPVR_RB_StopReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_RB_GetReviewBufferInfo (
		_in_ XPVR_RB_HANDLE rb_handle,
		_out_ XPVR_RB_INFO *pRb_info                                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_RB_GetReviewBufferInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS:
			ret = XSTATUS_OK;
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_RB_StartPlayReviewBuffer(
			_in_  XPVR_RB_HANDLE	rb_handle,
		_in_  XLOCATOR 		*pPlay_dest                                   ,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
		_out_ XCONNECTION	*pRb_play_xcon                                   )
{
	XDEBUG_DEFINE_FUNC(XPVR_RB_StartPlayReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_IsInReviewBufferDepth (
		_in_ XCONNECTION rb_play_xconn,
		_out_ XBOOL * pb_IsInRBDepth                                           )
{
	XDEBUG_DEFINE_FUNC(XPVR_IsInReviewBufferDepth)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_AddDestinationClient(_in_ XLOCATOR * pDest                                   ,
										  _in_ XCLIENT_ID xclient_id)
{
	XDEBUG_DEFINE_FUNC(XPVR_AddDestinationClient)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RemoveDestinationClient(_in_ XLOCATOR * pDest                                  ,
											 _in_ XCLIENT_ID xclient_id)
{
	XDEBUG_DEFINE_FUNC(XPVR_RemoveDestinationClient)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest                                    ,
					   _out_ int * pNum_xclients                                ,
					   _out_ XCLIENT_ID * pXclient_id                           )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetDestinationClients)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS:
			ret = XPVR_CDU_STUB_GetDestinationClients(pDest, pNum_xclients, pXclient_id);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetClientDestinations(_in_ XCLIENT_ID xclient_id,
					   _out_ int       * pNum_dest                   ,
					   _out_ XLOCATOR  * pDest                       )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetClientDestinations)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS:
			ret = XPVR_CDU_STUB_GetClientDestinations(xclient_id, pNum_dest, pDest);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetCurrentStream (
            _in_  XCONNECTION    connection ,
            _out_ XPVR_STREAM_STATUS *pStream                     )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetCurrentStream)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetProgramId (
            _in_  XCONNECTION connection,
            _out_ XPROGRAM_ID *pProg_id                     )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetProgramId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetConnId(
            _in_  XCONNECTION connection,
            _out_ XCONNID     *pConn_id                     )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetConnId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_QueryMWInfo (
            _in_  XCONNECTION  connection,
            _out_ MW_XCONN_INFO *pMW_xconn_info                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_QueryMWInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetXconnectionInfo (_in_ XCONNECTION connection, _out_ XPVR_XCON_INFO *pXcon_info )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetXconnectionInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_ConfigLiveViewing(
            _in_  XLOCATOR 		*pSrc                      ,
            _in_  XLOCATOR 		*pDest                     ,
            _in_  XULONG          	action,
            _in_  XULONG          	strategy,
            _in_  XULONG		priority,
            _out_ XCONNECTION           *pLive_handle                  ,
	    _out_ XPROGRAM_ID		*pConflict_prog_id              )
{
	XDEBUG_DEFINE_FUNC(XPVR_ConfigLiveViewing)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartLive(
            _in_  XLOCATOR 		*pSrc                                                     ,
            _in_  XLOCATOR 		*pDest                                                    ,
            _in_  XPVR_LIVE_CONFIG      *pConfig_params                                           ,
            _out_ XCONNECTION           *pLive_handle                                             )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartLive)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartReviewBuffer (
		_in_ XLOCATOR *pSrc                               ,
		_out_ XCONNECTION *pRb_rec_xconn                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StopReviewBuffer (_in_ XLOCATOR *pSrc                      )
{
	XDEBUG_DEFINE_FUNC(XPVR_StopReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetReviewBufferInfo (
		_in_ XLOCATOR *pSrc                                     ,
		_out_ XPROGRAM_ID *pReview_Buffer_id                    ,
		_out_ XCONNECTION *pRb_rec_xconn                        )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetReviewBufferInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_GetSaveRB_NumItems (
		_in_ XLOCATOR *pSrc                              ,
		_out_ XULONG *pSaveRB_NumItems                   ,
		_out_ XULONG *pTotalRB_NumItems                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_GetSaveRB_NumItems)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartPlayReviewBuffer(
			_in_  XLOCATOR 		  *play_dest                   ,
			_in_  XLOCATOR 		  *pSrc                  ,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
                        _out_ XCONNECTION         *pRb_play_xconn                              )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartPlayReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION	xcon,
                                               _out_ XBOOL *pIsUsed                   )
{
	XDEBUG_DEFINE_FUNC(XPVR_IsXconUsedByReviewBuffer)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartPlay(
            _in_  XPROGRAM_ID      prog_id,
            _in_  XLOCATOR 	   *pDest                                ,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
            _in_  XSTOP_MODE       stop_mode,
            _out_ XCONNECTION      *pPlay_handle                          )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartPlay)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XPVR_StartPlayEx(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                         ,
            _in_  XPVR_PLAY_CONFIG   *pConfig_params                                ,
            _out_ XCONNECTION        *pPlay_handle                                  )
{
	XDEBUG_DEFINE_FUNC(XPVR_StartPlayEx)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
#ifdef __cplusplus
#endif

                                                                
