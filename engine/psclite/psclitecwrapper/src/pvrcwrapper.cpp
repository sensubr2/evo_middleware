/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  PvrCWrapper.cpp
*  Author              :  aweitman
*  Originated          :  2005/04/12  8:56:03 GMT
*
******************************************************************************/

extern "C"
{
#include "xtv1_037.h"
#include "xt_t048.h"
}

#include "pvr.hpp"
#include "tmanager.hpp"


/*===========================================================================*/
#ifdef XTV_2_5_SUPPORTED
PUBFUNC XSTATUS XPVR_GetCurrentStream(_in_ XCONNECTION connection ,
                                      _out_ XPVR_STREAM_STATUS *pStream)
{
  return tPvrEngine::Instance()->GetCurrentStream(connection, pStream);
}
#endif


#ifdef XTV_6_0_SUPPORTED
PUBFUNC XSTATUS XPVR_GetXconnInfo (_in_ XCONNECTION connection,
									_out_ XPVR_XCON_INFO *pXcon_info )
{
	return tPvrEngine::Instance()->GetXconnectionInfo(connection, pXcon_info);
}

PUBFUNC XSTATUS XPVR_GetXconnectionInfoEx (_in_ XCONNECTION connection,_in_ XPVR_XCON_INFO_TYPE info_type,
									_out_ void *pXcon_info )
{
	return tPvrEngine::Instance()->GetXconnectionInfoEx(connection, info_type, pXcon_info);
}

PUBFUNC XSTATUS XPVR_StartLive(
            _in_  XLOCATOR 				*pSrc                                             /* \XRPC IN */,
            _in_  XLOCATOR 				*pDest                                            /* \XRPC IN */,
            _in_  XPVR_LIVE_CONFIG      *pConfig_params                                   /* \XRPC IN */,
            _out_ XCONNECTION           *pLive_handle                                     /* \XRPC OUT */)
{
	XPROGRAM_ID		conflict_prog_id = XPROGRAM_ID_ILLEGAL;

	return tPvrEngine::Instance()->ConfigLiveViewing(pSrc, pDest, pConfig_params->action,F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE,
														pConfig_params->priority, pLive_handle, &conflict_prog_id);

}
#endif

PUBFUNC XSTATUS XPVR_GetProgramInfo (_in_  XPROGRAM_ID prog_id,
							 _out_ XPVR_PROGRAM_INFO *pProg_info)
{
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XPVR_ConfigLiveViewing( _in_  XLOCATOR *pSrc, _in_  XLOCATOR *pDest,
                                _in_  XULONG action, _in_  XULONG strategy, _in_ XPRIORITY priority,
                                _out_ XCONNECTION *pLive_xcon,  _out_ XPROGRAM_ID *pConflict_prog_id  )
{
  return tPvrEngine::Instance()->ConfigLiveViewing(pSrc, pDest, action, strategy, priority, pLive_xcon, pConflict_prog_id);
}

PUBFUNC XSTATUS XPVR_StopLiveViewing( _in_ XCONNECTION liveXcon )
{
  return tPvrEngine::Instance()->StopLiveViewing(liveXcon);
}


PUBFUNC XSTATUS XPVR_GetLiveXconnection( _in_ XLOCATOR *pDest, _out_ XCONNECTION *pLiveXcon)
{
  return tPvrEngine::Instance()->GetLiveXconnection(pDest, pLiveXcon);
}


PUBFUNC XSTATUS XPVR_GetLiveTuner( _in_ XLOCATOR *pDest, _out_ XULONG *pTunerNum)
{
  return tPvrEngine::Instance()->GetLiveTuner(pDest, pTunerNum);
}

PUBFUNC XSTATUS XPVR_GetXconnConnId(_in_ XCONNID      conId,
            						    _out_ XCONNECTION *pActiveXconn,
                            _out_ XCONNECTION *pPendingXconn )
{
  return tPvrEngine::Instance()->GetXconnConnId(conId, pActiveXconn, pPendingXconn);
}


PUBFUNC XSTATUS XPVR_QueryMWInfo (_in_  XCONNECTION  xcon,
									        _out_ MW_XCONN_INFO *pMWXconnInfo)
{
  return tPvrEngine::Instance()->QueryMWInfo(xcon, pMWXconnInfo);
}

PUBFUNC XSTATUS XPVR_GetTuningState(_out_ XPVR_TUNING_STATE *pTuningConnState,
                                    _out_ XDURATION *pStateDuration)
{
  return tTuner::Instance()->GetTunerConnectionState(pTuningConnState, pStateDuration);
}

PUBFUNC XSTATUS XPVR_SetEnabled(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *pEnabledInfo)
{
  return tPvrEngine::Instance()->SetEnabled(enabled, pEnabledInfo);
}

PUBFUNC XSTATUS XPVR_GetEnabled(_out_ XBOOL * pEnabled, _out_ XPVR_ENABLED_INFO *pEnabledInfo)
{
  return tPvrEngine::Instance()->GetEnabled(pEnabled, pEnabledInfo);
}

PUBFUNC XSTATUS XPVR_PlaySetTriggerOffset(
_in_ XCONNECTION        play_handle,
_in_ XLONG              position_in_ms,
_in_ XPOSITION_OFFSET   position_offset,
_in_ XUSHORT             user_param,
_in_ XPVR_OFFSET_NOTIFY_TYPE notify_offset_type)
{
    return XSTATUS_ERROR;
}

extern "C"  /* To prevent name mangling */
{
PUBFUNC XSTATUS XPVR_GetXconnectionInfo(_in_ XCONNECTION connection, _out_ XPVR_XCON_INFO *pXcon_info)
{
  return tPvrEngine::Instance()->GetXconnectionInfo(connection, pXcon_info);
}
}


//////////////////////////// NOT IMPLEMENTED functions /////////////////////////

PUBFUNC XSTATUS XPVR_QueryStreamComponent(_in_ XCONNECTION /*connection*/,
                                          _in_ MW_STREAM_COMPONENT_REF * /*pComponent_ref*/,
                                          _out_ XBOOL * /*pIs_present*/,
                                          _out_ MW_STREAM_COMPONENT_DATA * /*pComponent_data*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_StopCurrentRecording ( _in_ XPROGRAM_ID /*prog_id*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetProgramId (_in_  XCONNECTION /*connection*/,
                           _out_ XPROGRAM_ID * /*pProg_id*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetConnId(_in_  XCONNECTION /*connection*/,
                       _out_ XCONNID     * /*pConn_id*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_StartPlay(_in_  XPROGRAM_ID      /*prog_id*/,
                       _in_  XLOCATOR 		   * /*pDest*/,
                       _in_  XLONG            /*speed*/,
                       _in_  XPOSITION_OFFSET /*origin*/,
                       _in_  XLONG            /*position_in_ms*/,
                       _in_  XSTOP_MODE       /*stop_mode*/,
                       _out_ XCONNECTION      * /*pPlay_handle*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_StopPlay(_in_ XCONNECTION /*play_handle*/,
                      _in_ XSTOP_MODE  /*stop_mode*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_SetSpeed(_in_ XCONNECTION /*play_handle*/,
                      _in_ XLONG       /*speed*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetSpeed(_in_ XCONNECTION /*play_handle*/,
                      _out_ XLONG      * /*pSpeed*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_SetPosition(_in_ XCONNECTION      /*play_handle*/,
                         _in_ XPOSITION_OFFSET /*origin*/,
                         _in_ XLONG            /*position_in_ms*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetPosition(_in_  XCONNECTION /*play_handle*/,
                         _out_ XLONG       * /*pPosition_in_ms*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetOffsetBasedPosition(
            _in_  XCONNECTION  /*play_handle*/,
            _in_  XPOSITION_OFFSET  /*from_where*/,
            _out_ XLONG       * /*pPosition_in_ms*/  )
{
	  return XSTATUS_ERROR;
}


XSTATUS XPVR_GetRecordTime(_in_  XCONNECTION /*play_xcon*/,
                           _out_ XTIME    * /*pRecord_time*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetPlayInterruptionReason (_in_  XCONNECTION /*play_xconn*/,
                                        _out_ XRECORD_REASON * /*pLast_reason*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_StartReviewBuffer (_in_ XLOCATOR * /*pSrc*/,
                                _out_ XCONNECTION * /*pRb_rec_xconn*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_StopReviewBuffer (_in_ XLOCATOR * /*pSrc*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetReviewBufferInfo (_in_ XLOCATOR * /*pSrc*/,
                                  _out_ XPROGRAM_ID * /*pReview_Buffer_id*/,
                                  _out_ XCONNECTION * /*pRb_rec_xconn*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_GetSaveRB_NumItems (_in_ XLOCATOR * /*pSrc*/,
                                 _out_ XULONG * /*pSaveRB_NumItems*/,
                                 _out_ XULONG * /*pTotalRB_NumItems*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_StartPlayReviewBuffer(_in_  XLOCATOR * /*play_dest*/,
                                   _in_  XLOCATOR * /*pSrc*/,
                                   _in_  XLONG /*speed*/,
                                   _in_  XPOSITION_OFFSET /*origin*/,
                                   _in_  XLONG /*position_in_ms*/,
                                   _out_ XCONNECTION * /*pRb_play_xconn*/ )
{
  return XSTATUS_ERROR;
}

XSTATUS XPVR_IsInReviewBufferDepth (_in_ XCONNECTION /*rb_play_xconn*/,
                                    _out_ XBOOL * /*pb_IsInRBDepth*/)
{
  return XSTATUS_ERROR;
}


#ifdef XTV_6_0_SUPPORTED
/* XTV6 Functions */
PUBFUNC XSTATUS XPVR_RB_StopReviewBuffer (_in_ XPVR_RB_HANDLE rb_handle)
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XPVR_AddDestinationClient(_in_ XLOCATOR * pDest                                  /* \XRPC IN */ ,
										  _in_ XCLIENT_ID xclient_id)
{
	return XSTATUS_OK;
}


PUBFUNC XSTATUS XPVR_RB_StartReviewBuffer (_in_ XLOCATOR			*pSrc    /* \XRPC IN */,
				        	_in_ XLOCATOR			*pDest                       /* \XRPC IN */,
							_in_ XPVR_RB_CONFIG		*pRb_config                      /* \XRPC IN */,
							_out_ XPVR_RB_HANDLE	        *pRb_handle              /* \XRPC OUT */)
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XPVR_RB_GetReviewBufferInfo (
		_in_ XPVR_RB_HANDLE rb_handle,
		_out_ XPVR_RB_INFO *pRb_info                                  /* \XRPC OUT */)
{
	return XSTATUS_ERROR;
}


PUBFUNC XSTATUS XPVR_RB_StartPlayReviewBuffer(
			_in_  XPVR_RB_HANDLE	rb_handle,
		_in_  XLOCATOR 		*pPlay_dest                                   /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
		_out_ XCONNECTION	*pRb_play_xcon                                  /* \XRPC OUT */ )
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XPVR_StartPlayEx(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                        /* \XRPC IN */ ,
            _in_  XPVR_PLAY_CONFIG   *pConfig_params                               /* \XRPC IN */ ,
            _out_ XCONNECTION        *pPlay_handle                                 /* \XRPC OUT */ )
{
	return XSTATUS_ERROR;
}

#endif

PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION	/*xcon*/,
                                               _out_ XBOOL * /*pIsUsed*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS X48_CONN_Notify_Position (_in_ XCONNECTION	/*connection*/,
										  _in_ XLONG		/*pos_milli*/,
										  _in_ XULONG		/*request_tag*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS X48_CONN_Notify_Duration (_in_ XCONNECTION	/*connection*/,
										  _in_ XULONG		/*duration*/,
										  _in_ XULONG		/*request_tag*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS X48_CONN_Notify_Speed (_in_ XCONNECTION /*connection*/,
									   _in_ XLONG /*speed*/,
									   _in_ XULONG		/*request_tag*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS X48_CONN_Notify_Eof (_in_ XCONNECTION /*connection*/,
                                     _in_ XEOF_POSITION /*position*/)
{
  return XSTATUS_ERROR;
}


XSTATUS X48_XCONN_EVENT_Notify_Status(	_in_ XCONNECTION 			/*xcon*/,
								  		_in_ XLOCATOR_EVENT  	   * /*pEvent_reference*/,
								  		_in_ XCONN_EVENT_STATUS 	/*event_status*/)
{
  return XSTATUS_ERROR;
}


//XSTATUS X48_XCONN_EVENT_Notify_Info(	_in_		XCONNECTION    /*connection*/,
//										_in_ const	XCONN_EVENT_INFO* /*info*/)
//{
//  return XSTATUS_ERROR;
//}
#ifdef XTV_6_0_SUPPORTED
XSTATUS XPVR_StartLiveEx(
            _in_  XLOCATOR 		*pSrc,
            _in_  XLOCATOR 		*pDest,
            _in_  XPVR_LIVE_PARAMS_HANDLE       live_params,
            _out_ XCONNECTION           *pLive_handle   ){

	XPROGRAM_ID		conflict_prog_id = XPROGRAM_ID_ILLEGAL;
	unsigned long action   = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_RUN;
	unsigned long priority = E_XPRIORITY_MID;

	/*Passing action and priority values are same as appengine being passed*/
	return tPvrEngine::Instance()->ConfigLiveViewing(pSrc, pDest, action, F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE,
														priority, pLive_handle, &conflict_prog_id);
}


XSTATUS XPVR_LiveParamsCreate (XPVR_LIVE_PARAMS_HANDLE *pLive_params ){
	return XSTATUS_OK;

}

XSTATUS XPVR_LiveParamsDestroy (XPVR_LIVE_PARAMS_HANDLE live_params){
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetAction (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action){

	return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetStrategy (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy){

	return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetPriority (XPVR_LIVE_PARAMS_HANDLE live_params, XPRIORITY priority){
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetPosition (XPVR_LIVE_PARAMS_HANDLE live_params,
											XPOSITION_OFFSET origin,
											XLONG position_in_ms) {
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetPhysicalTuner (XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner) {
	return XSTATUS_ERROR;
}

XSTATUS XPVR_LiveParamsSetStopMode (XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE  stop_mode){
	return tPvrEngine::Instance()->SetOverridenVideoMode(stop_mode);
}

XSTATUS XPVR_LiveConfigUpdate(_in_ XCONNECTION xconn,
							  _in_ XPVR_LIVE_HANDLE live_handle,
							  _in_ XPVR_LIVE_PARAMS_HANDLE live_params){
	return XSTATUS_OK;
}

XSTATUS XPVR_RB_CleanupReviewBuffer (_in_ XPVR_RB_HANDLE rb_handle)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsCreate (XPVR_PLAY_PARAMS_HANDLE *pPlay_params )
{
    return XSTATUS_ERROR;
}
XSTATUS XPVR_PlayParamsSetDecoderType (XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type)
{
    return XSTATUS_ERROR;
}	
XSTATUS XPVR_LiveParamsSetDecoderType (XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type)
{
    return XSTATUS_OK;
}	
PUBFUNC XSTATUS XPVR_PlayParamsSetProgramType (XPVR_PLAY_PARAMS_HANDLE play_params, XPVR_PLAY_PROGRAM_TYPE program_type)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsSetProgID (XPVR_PLAY_PARAMS_HANDLE play_params, XPROGRAM_ID prog_id)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsDestroy (XPVR_PLAY_PARAMS_HANDLE play_params)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsSetSpeed (XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsSetPosition (XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsSetPreviewMode (XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_PlayParamsSetLedMode (XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode)
{
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XPVR_StartPlayProgramEx(_in_  XLOCATOR       *pSrc,
                                            _in_  XLOCATOR       *pDest,
                                            _in_  XPVR_PLAY_PARAMS_HANDLE   play_params ,
                                            _out_ XCONNECTION        *pPlay_handle )
{
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_ConvertItemCreateParams(_in_out_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  *params_handle)
{
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_ConvertItemSetLocator(_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE params_handle, _in_ XLOCATOR *plocator)
{
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_ConvertItem(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle, _in_ XCATALOG_CONVERT_ITEM_TYPE  from_item_type, _in_ XCATALOG_CONVERT_ITEM_TYPE to_item_type)
{
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XCATALOG_ConvertItemReleaseParams(_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle)
{
    return XSTATUS_ERROR;
}

XSTATUS XPVR_SwapLiveContext(_in_ XPVR_LIVE_SWAP_INFO* p_context_first, _in_ XPVR_LIVE_SWAP_INFO* p_context_second)
{
    return XSTATUS_ERROR;
}
#endif /*XTV_6_0_SUPPORTED*/

