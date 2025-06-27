/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * xpvrCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
 * for xpvrCommonMock.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "xpvrCommonMock.h"

extern "C" {

/* Mock Function Implementation */
XSTATUS XPVR_SetEnabled(XBOOL enabled, XPVR_ENABLED_INFO *pEnabledInfo)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetEnabled(enabled, pEnabledInfo));
}

XSTATUS XPVR_GetEnabled(XBOOL *pEnabled, XPVR_ENABLED_INFO *pEnabledInfo)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetEnabled(pEnabled, pEnabledInfo));
}

XSTATUS XPVR_StopCurrentRecording(XPROGRAM_ID prog_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopCurrentRecording(prog_id));
}

XSTATUS XPVR_GetProgramInfo(XPROGRAM_ID prog_id, XPVR_PROGRAM_INFO *pProg_info)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetProgramInfo(prog_id, pProg_info));
}

XSTATUS XPVR_GetXconnConnId(XCONNID conn_id, XCONNECTION *pActive_xconn, XCONNECTION *pPending_xconn)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetXconnConnId(conn_id, pActive_xconn, pPending_xconn));
}

XSTATUS XPVR_QueryStreamComponent(XCONNECTION connection, MW_STREAM_COMPONENT_REF *pComponent_ref, XBOOL *pIs_present, MW_STREAM_COMPONENT_DATA *pComponent_data)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_QueryStreamComponent(connection, pComponent_ref, pIs_present, pComponent_data));
}

XSTATUS XPVR_GetXconnInfo(XCONNECTION connection, XPVR_XCON_INFO *pXcon_info)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetXconnInfo(connection, pXcon_info));
}

XSTATUS XPVR_FindXconnByDest(XLOCATOR *pDest, int *pNum_items_found, XCONNECTION *pConnections)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_FindXconnByDest(pDest, pNum_items_found, pConnections));
}

XSTATUS XPVR_StartPlayProgram(XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_PLAY_PARAMS_HANDLE play_params, XCONNECTION *pPlay_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartPlayProgram(prog_id, pDest, play_params, pPlay_handle));
}

XSTATUS XPVR_StartVODPlay(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_VOD_PLAY_CONFIG *pConfig_params, XCONNECTION *pVodPlay_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartVODPlay(pSrc, pDest, pConfig_params, pVodPlay_handle));
}

XSTATUS XPVR_StopPlay(XCONNECTION play_handle, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopPlay(play_handle, stop_mode));
}

XSTATUS XPVR_PlayConfigUpdate(XCONNECTION xconn, XPVR_PLAY_PARAMS_HANDLE play_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayConfigUpdate(xconn, play_params));
}

XSTATUS XPVR_SetSpeed(XCONNECTION play_handle, XLONG speed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetSpeed(play_handle, speed));
}

XSTATUS XPVR_GetSpeed(XCONNECTION play_handle, XLONG *pSpeed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetSpeed(play_handle, pSpeed));
}

XSTATUS XPVR_SetPosition(XCONNECTION play_handle, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetPosition(play_handle, origin, position_in_ms));
}

XSTATUS XPVR_GetPosition(XCONNECTION play_handle, XLONG *pPosition_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetPosition(play_handle, pPosition_in_ms));
}

XSTATUS XPVR_GetOffsetBasedPosition(XCONNECTION play_handle, XPOSITION_OFFSET from_where, XLONG *pPosition_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetOffsetBasedPosition(play_handle, from_where, pPosition_in_ms));
}

XSTATUS XPVR_GetRecordTime(XCONNECTION play_xcon, XTIME *pRecord_time)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetRecordTime(play_xcon, pRecord_time));
}

XSTATUS XPVR_GetPlayInterruptionReason(XCONNECTION play_xconn, XRECORD_REASON *pLast_reason)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetPlayInterruptionReason(play_xconn, pLast_reason));
}

XSTATUS XPVR_PlayParamsCreate(XPVR_PLAY_PARAMS_HANDLE *pPlay_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsCreate(pPlay_params));
}

XSTATUS XPVR_PlayParamsDestroy(XPVR_PLAY_PARAMS_HANDLE play_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsDestroy(play_params));
}

XSTATUS XPVR_PlayParamsSetSpeed(XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetSpeed(play_params, speed));
}

XSTATUS XPVR_PlayParamsSetPosition(XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetPosition(play_params, origin, position_in_ms));
}

XSTATUS XPVR_PlayParamsSetPreviewMode(XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetPreviewMode(play_params, is_preview_mode));
}

XSTATUS XPVR_PlayParamsSetLedMode(XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetLedMode(play_params, led_mode));
}

XSTATUS XPVR_PlayParamsSetStopMode(XPVR_PLAY_PARAMS_HANDLE play_params, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetStopMode(play_params, stop_mode));
}

XSTATUS XPVR_PlayParamsSetDecoderType(XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetDecoderType(play_params, decoder_type));
}

XSTATUS XPVR_PlayParamsSetProgramType(XPVR_PLAY_PARAMS_HANDLE play_params, XPVR_PLAY_PROGRAM_TYPE program_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetProgramType(play_params, program_type));
}

XSTATUS XPVR_PlayParamsSetProgID(XPVR_PLAY_PARAMS_HANDLE play_params, XPROGRAM_ID prog_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetProgID(play_params, prog_id));
}

XSTATUS XPVR_PlayParamSetDRMflags(XPVR_PLAY_PARAMS_HANDLE play_params, XSHORT flags)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetDRMflags(play_params, flags));
}

XSTATUS XPVR_PlayParamsSetOfferID(XPVR_PLAY_PARAMS_HANDLE play_params, XULONG offer_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetOfferID(play_params, offer_id));
}

XSTATUS XPVR_PlayParamSetHFECM(XPVR_PLAY_PARAMS_HANDLE play_params, HFECM_TYPE* phfecm)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetHFECM(play_params, phfecm));
}

XSTATUS XPVR_PlayParamSetContentID(XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR* content_id, int length)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetContentID(play_params, content_id, length));
}

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
XSTATUS XPVR_PlayParamSetPhysicalContentID(XPVR_PLAY_PARAMS_HANDLE play_params, PHYSICAL_CONTENT_ID *physicalContentID)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetPhysicalContentID(play_params, physicalContentID));
}

XSTATUS XPVR_PlayParamSetDeliveryType(XPVR_PLAY_PARAMS_HANDLE play_params, XULONG delivery_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetDeliveryType(play_params, delivery_type));
}
#endif

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsCreate(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE *pParams)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsCreate(pParams));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(params));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE ppc_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(params, ppc_mode));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition(params, origin, position_in_ms));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(params, duration));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(params, duration));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(params, duration));
}

XSTATUS XPVR_CTRANSFER_IsPlaybackPossible(XPROGRAM_ID prog_id, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_IsPlaybackPossible(prog_id, params, pState));
}

XSTATUS XPVR_CTRANSFER_GetTimetoReadyForPlayback(XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle, XDURATION *pReady_for_playback_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_GetTimetoReadyForPlayback(monitor_handle, pReady_for_playback_in_ms));
}

XSTATUS XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(prog_id, pDest, params, pMonitor_handle, pMonitor_state));
}

XSTATUS XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(monitor_handle));
}

XSTATUS XPVR_CTRANSFER_GetMonitorProgramId(XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle, XPROGRAM_ID *pProg_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_GetMonitorProgramId(monitor_handle, pProg_id));
}

XSTATUS XPVR_StartLiveEx(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_LIVE_PARAMS_HANDLE live_params, XCONNECTION *pLive_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartLiveEx(pSrc, pDest, live_params, pLive_handle));
}

XSTATUS XPVR_StopLiveViewing(XCONNECTION live_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopLiveViewing(live_handle));
}

XSTATUS XPVR_StopLiveOnDestination(XLOCATOR *pDest)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopLiveOnDestination(pDest));
}

XSTATUS XPVR_LiveConfigUpdate(XCONNECTION xconn, XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_PARAMS_HANDLE live_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveConfigUpdate(xconn, live_handle, live_params));
}

XSTATUS XPVR_GetLiveXconnection(XLOCATOR *pDest, XCONNECTION *pLive_xconn)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetLiveXconnection(pDest, pLive_xconn));
}

XSTATUS XPVR_GetLiveTuner(XLOCATOR *pDest, XULONG *pTuner_num)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetLiveTuner(pDest, pTuner_num));
}

XSTATUS XPVR_GetTuningState(XPVR_TUNING_STATE *pTuningConnState, XDURATION *pStateDuration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetTuningState(pTuningConnState, pStateDuration));
}

XSTATUS XPVR_GetLiveHandles(int max_handles_num, XPVR_LIVE_HANDLE *pLive_handles, int *pNum_handles)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetLiveHandles(max_handles_num, pLive_handles, pNum_handles));
}

XSTATUS XPVR_SetLiveStopMode(XCONNECTION live_handle, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetLiveStopMode(live_handle, stop_mode));
}

XSTATUS XPVR_SetLivePriority(XPVR_LIVE_HANDLE live_handle, E_JOB_PRIORITY priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetLivePriority(live_handle, priority));
}

XSTATUS XPVR_SetLiveStrategy(XPVR_LIVE_HANDLE live_handle, XULONG strategy)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetLiveStrategy(live_handle, strategy));
}

XSTATUS XPVR_LiveParamsCreate(XPVR_LIVE_PARAMS_HANDLE *pLive_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsCreate(pLive_params));
}

XSTATUS XPVR_LiveParamsDestroy(XPVR_LIVE_PARAMS_HANDLE live_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsDestroy(live_params));
}

XSTATUS XPVR_LiveParamsSetAction(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetAction(live_params, action));
}

XSTATUS XPVR_LiveParamsSetStrategy(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetStrategy(live_params, strategy));
}

XSTATUS XPVR_LiveParamsSetPriority(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetPriority(live_params, priority));
}

XSTATUS XPVR_LiveParamsSetRunningPriority(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG running_priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetRunningPriority(live_params, running_priority));
}

XSTATUS XPVR_LiveParamsSetPhysicalTuner(XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetPhysicalTuner(live_params, specific_physical_tuner));
}

XSTATUS XPVR_LiveParamsSetStopMode(XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetStopMode(live_params, stop_mode));
}

XSTATUS XPVR_LiveParamsSetSpeed(XPVR_LIVE_PARAMS_HANDLE live_params, XLONG speed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetSpeed(live_params, speed));
}

XSTATUS XPVR_LiveParamsSetPosition(XPVR_LIVE_PARAMS_HANDLE live_params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetPosition(live_params, origin, position_in_ms));
}

XSTATUS XPVR_LiveParamsSetLiveType(XPVR_LIVE_PARAMS_HANDLE live_params, XLONG live_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetLiveType(live_params, live_type));
}

XSTATUS XPVR_LiveParamsSetDecoderType(XPVR_LIVE_PARAMS_HANDLE live_params, XDECODER_TYPE dec_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetDecoderType(live_params, dec_type));
}

XSTATUS XPVR_LiveInfoCreate(XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_INFO_HANDLE *pLive_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoCreate(live_handle, pLive_info_handle));
}

XSTATUS XPVR_LiveInfoDestroy(XPVR_LIVE_INFO_HANDLE live_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoDestroy(live_info_handle));
}

XSTATUS XPVR_LiveInfoGetSource(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pSrc)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetSource(live_info_handle, pSrc));
}

XSTATUS XPVR_LiveInfoGetDestination(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetDestination(live_info_handle, pDest));
}

XSTATUS XPVR_LiveInfoGetXconn(XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetXconn(live_info_handle, pXconn));
}

XSTATUS XPVR_LiveInfoGetStrategy(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetStrategy(live_info_handle, pStrategy));
}

XSTATUS XPVR_LiveInfoGetAction(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pAction)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetAction(live_info_handle, pAction));
}

XSTATUS XPVR_LiveInfoGetStatus(XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetStatus(live_info_handle, pStatus));
}

XSTATUS XPVR_LiveInfoGetSpeed(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pSpeed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetSpeed(live_info_handle, pSpeed));
}

XSTATUS XPVR_LiveInfoGetPosition(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pPosition_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetPosition(live_info_handle, pPosition_in_ms));
}

XSTATUS XPVR_StartDtune(XLOCATOR *pSrc, XPVR_DTUNE_PARAMS_HANDLE dtune_params, XPVR_DTUNE_HANDLE *pDtune_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartDtune(pSrc, dtune_params, pDtune_handle));
}

XSTATUS XPVR_StopDtune(XPVR_DTUNE_HANDLE dtune_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopDtune(dtune_handle));
}

XSTATUS XPVR_GetDtuneTuner(XPVR_DTUNE_HANDLE dtune_handle, XULONG *pTuner_num)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetDtuneTuner(dtune_handle, pTuner_num));
}

XSTATUS XPVR_SetDtunePriority(XPVR_DTUNE_HANDLE dtune_handle, E_JOB_PRIORITY priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetDtunePriority(dtune_handle, priority));
}

XSTATUS XPVR_DtuneParamsCreate(XPVR_DTUNE_PARAMS_HANDLE *pDtune_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneParamsCreate(pDtune_params));
}

XSTATUS XPVR_DtuneParamsDestroy(XPVR_DTUNE_PARAMS_HANDLE dtune_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneParamsDestroy(dtune_params));
}

XSTATUS XPVR_DtuneParamsSetPriority(XPVR_DTUNE_PARAMS_HANDLE dtune_params, E_JOB_PRIORITY priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneParamsSetPriority(dtune_params, priority));
}

XSTATUS XPVR_GetDtuneHandles(int max_handles_num, XPVR_DTUNE_HANDLE *pDtune_handles, int *pNum_handles)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetDtuneHandles(max_handles_num, pDtune_handles, pNum_handles));
}

XSTATUS XPVR_DtuneInfoCreate(XPVR_DTUNE_HANDLE dtune_handle, XPVR_DTUNE_INFO_HANDLE *pDtune_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneInfoCreate(dtune_handle, pDtune_info_handle));
}

XSTATUS XPVR_DtuneInfoDestroy(XPVR_DTUNE_INFO_HANDLE dtune_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneInfoDestroy(dtune_info_handle));
}

XSTATUS XPVR_DtuneInfoGetStatus(XPVR_DTUNE_INFO_HANDLE dtune_info_handle, XPVR_DTUNE_STATUS *pStatus)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneInfoGetStatus(dtune_info_handle, pStatus));
}

XSTATUS XPVR_RB_StartReviewBuffer(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_RB_CONFIG *pRb_config, XPVR_RB_HANDLE *pRb_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RB_StartReviewBuffer(pSrc, pDest, pRb_config, pRb_handle));
}

XSTATUS XPVR_RB_StartReviewBufferEx(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_RB_PARAMS_HANDLE rb_params, XPVR_RB_HANDLE *pRb_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RB_StartReviewBufferEx(pSrc, pDest, rb_params, pRb_handle));
}

XSTATUS XPVR_RBParamsSetSplitDuration(XPVR_RB_PARAMS_HANDLE rb_params, XDURATION split_duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RBParamsSetSplitDuration(rb_params, split_duration));
}

XSTATUS XPVR_RBParamsSetBufferSize(XPVR_RB_PARAMS_HANDLE rb_params, XDURATION buffer_size)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RBParamsSetBufferSize(rb_params, buffer_size));
}

XSTATUS XPVR_RBParamsSetTimerCutDuration(XPVR_RB_PARAMS_HANDLE rb_params, XDURATION timer_cut_duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RBParamsSetTimerCutDuration(rb_params, timer_cut_duration));
}// filepath: w:\Astro_IVP_11Jun2025\code\evo_middleware\evo_tools\mocks\XPVR\x37_pvr.cpp
/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * x37_pvr.cpp
 * ============================
 *
 * @Author - Generated
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
 * for x37_pvr.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "x37_pvrMock.h"

/* Mock Function Implementation */
XSTATUS XPVR_SetEnabled(XBOOL enabled, XPVR_ENABLED_INFO *pEnabledInfo)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetEnabled(enabled, pEnabledInfo));
}

XSTATUS XPVR_GetEnabled(XBOOL *pEnabled, XPVR_ENABLED_INFO *pEnabledInfo)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetEnabled(pEnabled, pEnabledInfo));
}

XSTATUS XPVR_StopCurrentRecording(XPROGRAM_ID prog_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopCurrentRecording(prog_id));
}

XSTATUS XPVR_GetProgramInfo(XPROGRAM_ID prog_id, XPVR_PROGRAM_INFO *pProg_info)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetProgramInfo(prog_id, pProg_info));
}

XSTATUS XPVR_GetXconnConnId(XCONNID conn_id, XCONNECTION *pActive_xconn, XCONNECTION *pPending_xconn)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetXconnConnId(conn_id, pActive_xconn, pPending_xconn));
}

XSTATUS XPVR_QueryStreamComponent(XCONNECTION connection, MW_STREAM_COMPONENT_REF *pComponent_ref, XBOOL *pIs_present, MW_STREAM_COMPONENT_DATA *pComponent_data)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_QueryStreamComponent(connection, pComponent_ref, pIs_present, pComponent_data));
}

XSTATUS XPVR_GetXconnInfo(XCONNECTION connection, XPVR_XCON_INFO *pXcon_info)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetXconnInfo(connection, pXcon_info));
}

XSTATUS XPVR_FindXconnByDest(XLOCATOR *pDest, int *pNum_items_found, XCONNECTION *pConnections)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_FindXconnByDest(pDest, pNum_items_found, pConnections));
}

XSTATUS XPVR_StartPlayProgram(XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_PLAY_PARAMS_HANDLE play_params, XCONNECTION *pPlay_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartPlayProgram(prog_id, pDest, play_params, pPlay_handle));
}

XSTATUS XPVR_StartVODPlay(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_VOD_PLAY_CONFIG *pConfig_params, XCONNECTION *pVodPlay_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartVODPlay(pSrc, pDest, pConfig_params, pVodPlay_handle));
}

XSTATUS XPVR_StopPlay(XCONNECTION play_handle, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopPlay(play_handle, stop_mode));
}

XSTATUS XPVR_PlayConfigUpdate(XCONNECTION xconn, XPVR_PLAY_PARAMS_HANDLE play_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayConfigUpdate(xconn, play_params));
}

XSTATUS XPVR_SetSpeed(XCONNECTION play_handle, XLONG speed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetSpeed(play_handle, speed));
}

XSTATUS XPVR_GetSpeed(XCONNECTION play_handle, XLONG *pSpeed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetSpeed(play_handle, pSpeed));
}

XSTATUS XPVR_SetPosition(XCONNECTION play_handle, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetPosition(play_handle, origin, position_in_ms));
}

XSTATUS XPVR_GetPosition(XCONNECTION play_handle, XLONG *pPosition_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetPosition(play_handle, pPosition_in_ms));
}

XSTATUS XPVR_GetOffsetBasedPosition(XCONNECTION play_handle, XPOSITION_OFFSET from_where, XLONG *pPosition_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetOffsetBasedPosition(play_handle, from_where, pPosition_in_ms));
}

XSTATUS XPVR_GetRecordTime(XCONNECTION play_xcon, XTIME *pRecord_time)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetRecordTime(play_xcon, pRecord_time));
}

XSTATUS XPVR_GetPlayInterruptionReason(XCONNECTION play_xconn, XRECORD_REASON *pLast_reason)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetPlayInterruptionReason(play_xconn, pLast_reason));
}

XSTATUS XPVR_PlayParamsCreate(XPVR_PLAY_PARAMS_HANDLE *pPlay_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsCreate(pPlay_params));
}

XSTATUS XPVR_PlayParamsDestroy(XPVR_PLAY_PARAMS_HANDLE play_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsDestroy(play_params));
}

XSTATUS XPVR_PlayParamsSetSpeed(XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetSpeed(play_params, speed));
}

XSTATUS XPVR_PlayParamsSetPosition(XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetPosition(play_params, origin, position_in_ms));
}

XSTATUS XPVR_PlayParamsSetPreviewMode(XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetPreviewMode(play_params, is_preview_mode));
}

XSTATUS XPVR_PlayParamsSetLedMode(XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetLedMode(play_params, led_mode));
}

XSTATUS XPVR_PlayParamsSetStopMode(XPVR_PLAY_PARAMS_HANDLE play_params, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetStopMode(play_params, stop_mode));
}

XSTATUS XPVR_PlayParamsSetDecoderType(XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetDecoderType(play_params, decoder_type));
}

XSTATUS XPVR_PlayParamsSetProgramType(XPVR_PLAY_PARAMS_HANDLE play_params, XPVR_PLAY_PROGRAM_TYPE program_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetProgramType(play_params, program_type));
}

XSTATUS XPVR_PlayParamsSetProgID(XPVR_PLAY_PARAMS_HANDLE play_params, XPROGRAM_ID prog_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetProgID(play_params, prog_id));
}

XSTATUS XPVR_PlayParamSetDRMflags(XPVR_PLAY_PARAMS_HANDLE play_params, XSHORT flags)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetDRMflags(play_params, flags));
}

XSTATUS XPVR_PlayParamsSetOfferID(XPVR_PLAY_PARAMS_HANDLE play_params, XULONG offer_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamsSetOfferID(play_params, offer_id));
}

XSTATUS XPVR_PlayParamSetHFECM(XPVR_PLAY_PARAMS_HANDLE play_params, HFECM_TYPE* phfecm)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetHFECM(play_params, phfecm));
}

XSTATUS XPVR_PlayParamSetContentID(XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR* content_id, int length)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetContentID(play_params, content_id, length));
}

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
XSTATUS XPVR_PlayParamSetPhysicalContentID(XPVR_PLAY_PARAMS_HANDLE play_params, PHYSICAL_CONTENT_ID *physicalContentID)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetPhysicalContentID(play_params, physicalContentID));
}

XSTATUS XPVR_PlayParamSetDeliveryType(XPVR_PLAY_PARAMS_HANDLE play_params, XULONG delivery_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_PlayParamSetDeliveryType(play_params, delivery_type));
}
#endif

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsCreate(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE *pParams)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsCreate(pParams));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(params));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE ppc_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(params, ppc_mode));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition(params, origin, position_in_ms));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(params, duration));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(params, duration));
}

XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(params, duration));
}

XSTATUS XPVR_CTRANSFER_IsPlaybackPossible(XPROGRAM_ID prog_id, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_IsPlaybackPossible(prog_id, params, pState));
}

XSTATUS XPVR_CTRANSFER_GetTimetoReadyForPlayback(XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle, XDURATION *pReady_for_playback_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_GetTimetoReadyForPlayback(monitor_handle, pReady_for_playback_in_ms));
}

XSTATUS XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(prog_id, pDest, params, pMonitor_handle, pMonitor_state));
}

XSTATUS XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(monitor_handle));
}

XSTATUS XPVR_CTRANSFER_GetMonitorProgramId(XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle, XPROGRAM_ID *pProg_id)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_CTRANSFER_GetMonitorProgramId(monitor_handle, pProg_id));
}

XSTATUS XPVR_StartLiveEx(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_LIVE_PARAMS_HANDLE live_params, XCONNECTION *pLive_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartLiveEx(pSrc, pDest, live_params, pLive_handle));
}

XSTATUS XPVR_StopLiveViewing(XCONNECTION live_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopLiveViewing(live_handle));
}

XSTATUS XPVR_StopLiveOnDestination(XLOCATOR *pDest)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopLiveOnDestination(pDest));
}

XSTATUS XPVR_LiveConfigUpdate(XCONNECTION xconn, XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_PARAMS_HANDLE live_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveConfigUpdate(xconn, live_handle, live_params));
}

XSTATUS XPVR_GetLiveXconnection(XLOCATOR *pDest, XCONNECTION *pLive_xconn)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetLiveXconnection(pDest, pLive_xconn));
}

XSTATUS XPVR_GetLiveTuner(XLOCATOR *pDest, XULONG *pTuner_num)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetLiveTuner(pDest, pTuner_num));
}

XSTATUS XPVR_GetTuningState(XPVR_TUNING_STATE *pTuningConnState, XDURATION *pStateDuration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetTuningState(pTuningConnState, pStateDuration));
}

XSTATUS XPVR_GetLiveHandles(int max_handles_num, XPVR_LIVE_HANDLE *pLive_handles, int *pNum_handles)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetLiveHandles(max_handles_num, pLive_handles, pNum_handles));
}

XSTATUS XPVR_SetLiveStopMode(XCONNECTION live_handle, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetLiveStopMode(live_handle, stop_mode));
}

XSTATUS XPVR_SetLivePriority(XPVR_LIVE_HANDLE live_handle, E_JOB_PRIORITY priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetLivePriority(live_handle, priority));
}

XSTATUS XPVR_SetLiveStrategy(XPVR_LIVE_HANDLE live_handle, XULONG strategy)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetLiveStrategy(live_handle, strategy));
}

XSTATUS XPVR_LiveParamsCreate(XPVR_LIVE_PARAMS_HANDLE *pLive_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsCreate(pLive_params));
}

XSTATUS XPVR_LiveParamsDestroy(XPVR_LIVE_PARAMS_HANDLE live_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsDestroy(live_params));
}

XSTATUS XPVR_LiveParamsSetAction(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetAction(live_params, action));
}

XSTATUS XPVR_LiveParamsSetStrategy(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetStrategy(live_params, strategy));
}

XSTATUS XPVR_LiveParamsSetPriority(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetPriority(live_params, priority));
}

XSTATUS XPVR_LiveParamsSetRunningPriority(XPVR_LIVE_PARAMS_HANDLE live_params, XULONG running_priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetRunningPriority(live_params, running_priority));
}

XSTATUS XPVR_LiveParamsSetPhysicalTuner(XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetPhysicalTuner(live_params, specific_physical_tuner));
}

XSTATUS XPVR_LiveParamsSetStopMode(XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE stop_mode)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetStopMode(live_params, stop_mode));
}

XSTATUS XPVR_LiveParamsSetSpeed(XPVR_LIVE_PARAMS_HANDLE live_params, XLONG speed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetSpeed(live_params, speed));
}

XSTATUS XPVR_LiveParamsSetPosition(XPVR_LIVE_PARAMS_HANDLE live_params, XPOSITION_OFFSET origin, XLONG position_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetPosition(live_params, origin, position_in_ms));
}

XSTATUS XPVR_LiveParamsSetLiveType(XPVR_LIVE_PARAMS_HANDLE live_params, XLONG live_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetLiveType(live_params, live_type));
}

XSTATUS XPVR_LiveParamsSetDecoderType(XPVR_LIVE_PARAMS_HANDLE live_params, XDECODER_TYPE dec_type)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveParamsSetDecoderType(live_params, dec_type));
}

XSTATUS XPVR_LiveInfoCreate(XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_INFO_HANDLE *pLive_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoCreate(live_handle, pLive_info_handle));
}

XSTATUS XPVR_LiveInfoDestroy(XPVR_LIVE_INFO_HANDLE live_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoDestroy(live_info_handle));
}

XSTATUS XPVR_LiveInfoGetSource(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pSrc)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetSource(live_info_handle, pSrc));
}

XSTATUS XPVR_LiveInfoGetDestination(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetDestination(live_info_handle, pDest));
}

XSTATUS XPVR_LiveInfoGetXconn(XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetXconn(live_info_handle, pXconn));
}

XSTATUS XPVR_LiveInfoGetStrategy(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetStrategy(live_info_handle, pStrategy));
}

XSTATUS XPVR_LiveInfoGetAction(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pAction)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetAction(live_info_handle, pAction));
}

XSTATUS XPVR_LiveInfoGetStatus(XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetStatus(live_info_handle, pStatus));
}

XSTATUS XPVR_LiveInfoGetSpeed(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pSpeed)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetSpeed(live_info_handle, pSpeed));
}

XSTATUS XPVR_LiveInfoGetPosition(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pPosition_in_ms)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_LiveInfoGetPosition(live_info_handle, pPosition_in_ms));
}

XSTATUS XPVR_StartDtune(XLOCATOR *pSrc, XPVR_DTUNE_PARAMS_HANDLE dtune_params, XPVR_DTUNE_HANDLE *pDtune_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StartDtune(pSrc, dtune_params, pDtune_handle));
}

XSTATUS XPVR_StopDtune(XPVR_DTUNE_HANDLE dtune_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_StopDtune(dtune_handle));
}

XSTATUS XPVR_GetDtuneTuner(XPVR_DTUNE_HANDLE dtune_handle, XULONG *pTuner_num)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetDtuneTuner(dtune_handle, pTuner_num));
}

XSTATUS XPVR_SetDtunePriority(XPVR_DTUNE_HANDLE dtune_handle, E_JOB_PRIORITY priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_SetDtunePriority(dtune_handle, priority));
}

XSTATUS XPVR_DtuneParamsCreate(XPVR_DTUNE_PARAMS_HANDLE *pDtune_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneParamsCreate(pDtune_params));
}

XSTATUS XPVR_DtuneParamsDestroy(XPVR_DTUNE_PARAMS_HANDLE dtune_params)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneParamsDestroy(dtune_params));
}

XSTATUS XPVR_DtuneParamsSetPriority(XPVR_DTUNE_PARAMS_HANDLE dtune_params, E_JOB_PRIORITY priority)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneParamsSetPriority(dtune_params, priority));
}

XSTATUS XPVR_GetDtuneHandles(int max_handles_num, XPVR_DTUNE_HANDLE *pDtune_handles, int *pNum_handles)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_GetDtuneHandles(max_handles_num, pDtune_handles, pNum_handles));
}

XSTATUS XPVR_DtuneInfoCreate(XPVR_DTUNE_HANDLE dtune_handle, XPVR_DTUNE_INFO_HANDLE *pDtune_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneInfoCreate(dtune_handle, pDtune_info_handle));
}

XSTATUS XPVR_DtuneInfoDestroy(XPVR_DTUNE_INFO_HANDLE dtune_info_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneInfoDestroy(dtune_info_handle));
}

XSTATUS XPVR_DtuneInfoGetStatus(XPVR_DTUNE_INFO_HANDLE dtune_info_handle, XPVR_DTUNE_STATUS *pStatus)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_DtuneInfoGetStatus(dtune_info_handle, pStatus));
}

XSTATUS XPVR_RB_StartReviewBuffer(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_RB_CONFIG *pRb_config, XPVR_RB_HANDLE *pRb_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RB_StartReviewBuffer(pSrc, pDest, pRb_config, pRb_handle));
}

XSTATUS XPVR_RB_StartReviewBufferEx(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_RB_PARAMS_HANDLE rb_params, XPVR_RB_HANDLE *pRb_handle)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RB_StartReviewBufferEx(pSrc, pDest, rb_params, pRb_handle));
}

XSTATUS XPVR_RBParamsSetSplitDuration(XPVR_RB_PARAMS_HANDLE rb_params, XDURATION split_duration)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RBParamsSetSplitDuration(rb_params, split_duration));
}

XSTATUS XPVR_RBParamsSetBufferSize(XPVR_RB_PARAMS_HANDLE rb_params, XDURATION buffer_size)
{
    return (GetInstance<XPVR_x37_pvrMock>().XPVR_RBParamsSetBufferSize(rb_params, buffer_size));
}

/* Mock Function Implementation for Review Buffer Parameter functions */
XSTATUS XPVR_RBParamsSetTimerCutDuration(XPVR_RB_PARAMS_HANDLE rb_params, XDURATION timer_cut_duration)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RBParamsSetTimerCutDuration(rb_params, timer_cut_duration));
}

XSTATUS XPVR_RBParamsCreate(XPVR_RB_PARAMS_HANDLE *pRb_params)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RBParamsCreate(pRb_params));
}

XSTATUS XPVR_RBParamsDestroy(XPVR_RB_PARAMS_HANDLE rb_params)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RBParamsDestroy(rb_params));
}

/* Mock Function Implementation for Review Buffer functions */
XSTATUS XPVR_RB_StopReviewBuffer(XPVR_RB_HANDLE rb_handle)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RB_StopReviewBuffer(rb_handle));
}

XSTATUS XPVR_RB_CleanupReviewBuffer(XPVR_RB_HANDLE rb_handle)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RB_CleanupReviewBuffer(rb_handle));
}

XSTATUS XPVR_RB_GetReviewBufferInfo(XPVR_RB_HANDLE rb_handle, XPVR_RB_INFO *pRb_info)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RB_GetReviewBufferInfo(rb_handle, pRb_info));
}

XSTATUS XPVR_RB_StartPlayReviewBuffer(XPVR_RB_HANDLE rb_handle, XLOCATOR *pPlay_dest, XLONG speed, XPOSITION_OFFSET origin, XLONG position_in_ms, XCONNECTION *pRb_play_xcon)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RB_StartPlayReviewBuffer(rb_handle, pPlay_dest, speed, origin, position_in_ms, pRb_play_xcon));
}

XSTATUS XPVR_IsInReviewBufferDepth(XCONNECTION rb_play_xconn, XBOOL *pb_IsInRBDepth)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_IsInReviewBufferDepth(rb_play_xconn, pb_IsInRBDepth));
}

/* Mock Function Implementation for Destination Client functions */
XSTATUS XPVR_AddDestinationClient(XLOCATOR *pDest, XCLIENT_ID xclient_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_AddDestinationClient(pDest, xclient_id));
}

XSTATUS XPVR_RemoveDestinationClient(XLOCATOR *pDest, XCLIENT_ID xclient_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_RemoveDestinationClient(pDest, xclient_id));
}

XSTATUS XPVR_GetDestinationClients(XLOCATOR *pDest, int *pNum_xclients, XCLIENT_ID *pXclient_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetDestinationClients(pDest, pNum_xclients, pXclient_id));
}

XSTATUS XPVR_GetClientDestinations(XCLIENT_ID xclient_id, int *pNum_dest, XLOCATOR *pDest)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetClientDestinations(xclient_id, pNum_dest, pDest));
}

/* Mock Function Implementation for Deprecated functions */
XSTATUS XPVR_GetCurrentStream(XCONNECTION connection, XPVR_STREAM_STATUS *pStream)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetCurrentStream(connection, pStream));
}

XSTATUS XPVR_GetProgramId(XCONNECTION connection, XPROGRAM_ID *pProg_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetProgramId(connection, pProg_id));
}

XSTATUS XPVR_GetConnId(XCONNECTION connection, XCONNID *pConn_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetConnId(connection, pConn_id));
}

XSTATUS XPVR_QueryMWInfo(XCONNECTION connection, MW_XCONN_INFO *pMW_xconn_info)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_QueryMWInfo(connection, pMW_xconn_info));
}

/* Mock Function Implementation for Connection Info functions */
XSTATUS XPVR_GetXconnectionInfo(XCONNECTION connection, XPVR_XCON_INFO *pXcon_info)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetXconnectionInfo(connection, pXcon_info));
}

/* Mock Function Implementation for Live Viewing functions */
XSTATUS XPVR_ConfigLiveViewing(XLOCATOR *pSrc, XLOCATOR *pDest, XULONG action, XULONG strategy, XULONG priority, XCONNECTION *pLive_handle, XPROGRAM_ID *pConflict_prog_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_ConfigLiveViewing(pSrc, pDest, action, strategy, priority, pLive_handle, pConflict_prog_id));
}

XSTATUS XPVR_StartLive(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_LIVE_CONFIG *pConfig_params, XCONNECTION *pLive_handle)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StartLive(pSrc, pDest, pConfig_params, pLive_handle));
}

XSTATUS XPVR_GetXconnectionInfoEx(XCONNECTION connection, XPVR_XCON_INFO_TYPE info_type, void *pXcon_info)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetXconnectionInfoEx(connection, info_type, pXcon_info));
}

/* Mock Function Implementation for Review Buffer functions - Deprecated */
XSTATUS XPVR_StartReviewBuffer(XLOCATOR *pSrc, XCONNECTION *pRb_rec_xconn)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StartReviewBuffer(pSrc, pRb_rec_xconn));
}

XSTATUS XPVR_StopReviewBuffer(XLOCATOR *pSrc)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StopReviewBuffer(pSrc));
}

XSTATUS XPVR_GetReviewBufferInfo(XLOCATOR *pSrc, XPROGRAM_ID *pReview_Buffer_id, XCONNECTION *pRb_rec_xconn)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetReviewBufferInfo(pSrc, pReview_Buffer_id, pRb_rec_xconn));
}

XSTATUS XPVR_GetSaveRB_NumItems(XLOCATOR *pSrc, XULONG *pSaveRB_NumItems, XULONG *pTotalRB_NumItems)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetSaveRB_NumItems(pSrc, pSaveRB_NumItems, pTotalRB_NumItems));
}

XSTATUS XPVR_StartPlayReviewBuffer(XLOCATOR *play_dest, XLOCATOR *pSrc, XLONG speed, XPOSITION_OFFSET origin, XLONG position_in_ms, XCONNECTION *pRb_play_xconn)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StartPlayReviewBuffer(play_dest, pSrc, speed, origin, position_in_ms, pRb_play_xconn));
}

/* Mock Function Implementation for Review Buffer Utility functions */
XSTATUS XPVR_IsXconUsedByReviewBuffer(XCONNECTION xcon, XBOOL *pIsUsed)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_IsXconUsedByReviewBuffer(xcon, pIsUsed));
}

/* Mock Function Implementation for Playback functions */
XSTATUS XPVR_StartPlayProgramEx(XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_PLAY_PARAMS_HANDLE play_params, XCONNECTION *pPlay_handle)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StartPlayProgramEx(pSrc, pDest, play_params, pPlay_handle));
}

XSTATUS XPVR_StartPlay(XPROGRAM_ID prog_id, XLOCATOR *pDest, XLONG speed, XPOSITION_OFFSET origin, XLONG position_in_ms, XSTOP_MODE stop_mode, XCONNECTION *pPlay_handle)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StartPlay(prog_id, pDest, speed, origin, position_in_ms, stop_mode, pPlay_handle));
}

XSTATUS XPVR_StartPlayEx(XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_PLAY_CONFIG *pConfig_params, XCONNECTION *pPlay_handle)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StartPlayEx(prog_id, pDest, pConfig_params, pPlay_handle));
}

XSTATUS XPVR_GetProgramStartEndRecordTime(XPROGRAM_ID prog_id, XTIME *pStartTime, XTIME *pEndTime)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetProgramStartEndRecordTime(prog_id, pStartTime, pEndTime));
}

XSTATUS XPVR_PlaySetTriggerOffset(XCONNECTION play_handle, XLONG position_in_ms, XPOSITION_OFFSET position_offset, XUSHORT user_param, XPVR_OFFSET_NOTIFY_TYPE notification_type)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_PlaySetTriggerOffset(play_handle, position_in_ms, position_offset, user_param, notification_type));
}

/* Mock Function Implementation for BDL functions */
#ifdef XTVSER_FEATURE_BDL
XBOOL XPVR_IsBDLEvent(XPROGRAM_ID prog_id)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_IsBDLEvent(prog_id));
}
#endif

/* Mock Function Implementation for Live Context functions */
XSTATUS XPVR_SwapLiveContext(XPVR_LIVE_SWAP_INFO *p_context_first, XPVR_LIVE_SWAP_INFO *p_context_second)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_SwapLiveContext(p_context_first, p_context_second));
}

/* Mock Function Implementation for License functions */
XSTATUS XPVR_SetLicenseData(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XUCHAR *license_data, XULONG license_length)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_SetLicenseData(cat_handle, prog_handle, license_data, license_length));
}

XSTATUS XPVR_GetLicenseData(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XUCHAR *license_data, XULONG *license_length)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetLicenseData(cat_handle, prog_handle, license_data, license_length));
}

XSTATUS XPVR_CopyLicenseData(XUCHAR *src_record_folder_name, XUCHAR *dest_record_folder_name)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_CopyLicenseData(src_record_folder_name, dest_record_folder_name));
}

/* Mock Function Implementation for Catalog functions */
XSTATUS XPVR_StoreToCatalog(XPROGRAM_ID prog_id, XLONG last_play_pos)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_StoreToCatalog(prog_id, last_play_pos));
}

/* Mock Function Implementation for Follow Me functions */
XSTATUS XPVR_InitiateFollowMe(XCONNECTION xcon)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_InitiateFollowMe(xcon));
}

XSTATUS XPVR_GetFollowMeInfo(XLOCATOR *pSrc, XPVR_FOLLOW_ME_INFO *pInfo)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetFollowMeInfo(pSrc, pInfo));
}

/* Mock Function Implementation for MRDVR functions */
XSTATUS XPVR_IsMRDVR(XCONNECTION play_xcon, XBOOL *pIsMrdvr)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_IsMRDVR(play_xcon, pIsMrdvr));
}

XSTATUS XPVR_PlayParamsSetRemoteLoggingContent(XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR *ex_content_logging_details, XULONG num_of_bytes)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_PlayParamsSetRemoteLoggingContent(play_params, ex_content_logging_details, num_of_bytes));
}

XSTATUS XPVR_GetRemotePlaybackDetails(XCONNECTION play_xcon, XPVR_REMOTE_PLAYBACK_DETAILS *remote_playback_det)
{
    return (GetInstance<AppEngine_x37_pvrMock>().XPVR_GetRemotePlaybackDetails(play_xcon, remote_playback_det));
}

}