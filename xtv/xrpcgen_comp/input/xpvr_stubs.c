/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    :
*  File Name           :
*  Author              : Julia Uvarov
*  Originated          :
*
*  Description         : Stubs for XPVR functions of API 037
*						  
******************************************************************************/

/* system include files */

#include "xtv1_037.h"
#include "xtvtypes.h"

#include <stdio.h>
#include <string.h>


#if ! defined (XTVSER_FEATURE_PDL)
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsCreate  (
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  *pParams ){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsDestroy  (
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  params){
return XSTATUS_OK;					
}
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE  ppc_mode){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition (
				XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
				XPOSITION_OFFSET origin, XLONG position_in_ms){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_IsPlaybackPossible(
	_in_ XPROGRAM_ID prog_id,
	_in_  XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState ){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(
	_in_  XPROGRAM_ID prog_id,
    _in_  XLOCATOR *pDest ,
	_in_  XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_out_ XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle ,
	_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(
	_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle){
return XSTATUS_OK;					
}

XSTATUS XPVR_CTRANSFER_GetMonitorProgramId(
	_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle,
	_out_ XPROGRAM_ID *pProg_id ){
return XSTATUS_OK;					
}

#endif

XSTATUS XPVR_SetLiveStopMode(XCONNECTION live_handle, XSTOP_MODE  stop_mode){
	return XSTATUS_OK;
}


/* XSTATUS XPVR_PlayParamsCreate (XPVR_PLAY_PARAMS_HANDLE *pPlay_params ){
	  return XSTATUS_OK;
}

XSTATUS XPVR_PlayParamsDestroy (XPVR_PLAY_PARAMS_HANDLE play_params){
	  return XSTATUS_OK;
}

XSTATUS XPVR_PlayParamsSetSpeed (XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed){
	  return XSTATUS_OK;
}

XSTATUS XPVR_PlayParamsSetPosition (XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms){
	  return XSTATUS_OK;
}

XSTATUS XPVR_PlayParamsSetPreviewMode (XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode){
	  return XSTATUS_OK;
}

XSTATUS XPVR_PlayParamsSetLedMode (XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode){
	  return XSTATUS_OK;
}



XSTATUS XPVR_StartPlayProgram(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                     ,
            _in_  XPVR_PLAY_PARAMS_HANDLE   play_params                               ,
            _out_ XCONNECTION        *pPlay_handle                                ){
	  return XSTATUS_OK;
}
 */


/*XSTATUS XPVR_SetDtunePriority(
		_in_ XPVR_DTUNE_HANDLE dtune_handle                        ,
		_in_ XPRIORITY priority){
	  return XSTATUS_OK;
}*/


/*XSTATUS XPVR_StartDtune(
            _in_  XLOCATOR 		*pSrc                                                  ,
            _in_  XPVR_DTUNE_PARAMS_HANDLE       dtune_params                                          ,
            _out_ XPVR_DTUNE_HANDLE           *pDtune_handle                                         ){
	  return XSTATUS_OK;
}*/


/*XSTATUS XPVR_GetDtuneTuner(
		_in_ XPVR_DTUNE_HANDLE dtune_handle                        ,
		_out_ XULONG *pTuner_num                            ){
	  return XSTATUS_OK;
}*/



/*XSTATUS XPVR_StopDtune( _in_ XPVR_DTUNE_HANDLE dtune_handle ){
	  return XSTATUS_OK;
}*/

//JU@NDS closed for PPC
 /*XSTATUS XPVR_PlayParamsSetPpcMode   (
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XPVR_PPC_MODE ppc_mode){
	  return XSTATUS_OK;
}

 XSTATUS XPVR_PlayParamsSetPpcMinStartPlayDuration   (
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XDURATION duration)  {
	  return XSTATUS_OK;
}
 
 XSTATUS XPVR_PlayParamsSetPpcMaxSuspendPlayDuration(
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XDURATION duration)   {
	  return XSTATUS_OK;
}
 
 XSTATUS XPVR_PlayParamsSetPpcMinResumePlayDuration(
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XDURATION duration)    {
	  return XSTATUS_OK;
}
 
 XSTATUS XPVR_PlayParamsSetPpcMinStartPlayFutureDuration(
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XDURATION duration){
	  return XSTATUS_OK;
}
 
	
 XSTATUS XPVR_PlayParamsSetPpcMaxSuspendPlayFutureDuration(
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XDURATION duration){
	  return XSTATUS_OK;
}
 
	
 XSTATUS XPVR_PlayParamsSetPpcMinResumePlayFutureDuration(
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_in_ XDURATION duration){
	  return XSTATUS_OK;
}
XSTATUS XPVR_PPC_IsPlaybackPossible(
	_in_ XPROGRAM_ID prog_id,
	_in_ XLOCATOR *pDest ,
	_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
	_out_ XBOOL *pIs_playback_possible  )  {
	  return XSTATUS_OK;
}

XSTATUS XPVR_CTRANSFER_CreatePlayReadyMonitor(
	_in_  XPROGRAM_ID prog_id,
    _in_  XLOCATOR *pDest ,
	_in_  XPVR_PLAY_PARAMS_HANDLE play_params,
	_out_ XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle  ){
	  return XSTATUS_OK;
}

XSTATUS XPVR_CTRANSFER_DestroyMonitor(_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle){
	  return XSTATUS_OK;
}
*/


/* XSTATUS XPVR_GetLiveHandles(int max_handles_num, XPVR_LIVE_HANDLE *pLive_handles 
							, int *pNum_handles  ) {
	return XSTATUS_OK;
}   

XSTATUS XPVR_LiveInfoCreate(XPVR_LIVE_HANDLE live_handle, 
							XPVR_LIVE_INFO_HANDLE *pLive_info_handle  ){
	return XSTATUS_OK;
} 


/* XSTATUS XPVR_LiveInfoDestroy(XPVR_LIVE_INFO_HANDLE live_info_handle){
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveInfoGetDestination(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest ){
	return XSTATUS_OK;
}


XSTATUS XPVR_LiveInfoGetXconn(XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn ){
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveInfoGetStrategy(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy ){
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveInfoGetStatus(XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus ){
	return XSTATUS_OK;
}
*/

