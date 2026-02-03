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
 * xpvrCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
 * for x37_pvr.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef X37_PVR_MOCK_HEADER
#define X37_PVR_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original x37_pvr.h file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif
#include "xtv1_037.h"
#include "xt_t048.h"

#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apimodem.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "appmgr.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

#include "xtvsim.h"
#include "xtvcontrol.h"
#include "x37_pvr.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class XPVR_x37_pvrMock : public EvoModuleMock
{
public:
    virtual ~XPVR_x37_pvrMock(){}

    /* Mock APIs for XPVR functions */
    MOCK_METHOD(XSTATUS, XPVR_SetEnabled, (XBOOL enabled, XPVR_ENABLED_INFO *pEnabledInfo), ());
    MOCK_METHOD(XSTATUS, XPVR_GetEnabled, (XBOOL *pEnabled, XPVR_ENABLED_INFO *pEnabledInfo), ());
    MOCK_METHOD(XSTATUS, XPVR_StopCurrentRecording, (XPROGRAM_ID prog_id), ());
    MOCK_METHOD(XSTATUS, XPVR_GetProgramInfo, (XPROGRAM_ID prog_id, XPVR_PROGRAM_INFO *pProg_info), ());
    MOCK_METHOD(XSTATUS, XPVR_GetXconnConnId, (XCONNID conn_id, XCONNECTION *pActive_xconn, XCONNECTION *pPending_xconn), ());
    MOCK_METHOD(XSTATUS, XPVR_QueryStreamComponent, (XCONNECTION connection, MW_STREAM_COMPONENT_REF *pComponent_ref, XBOOL *pIs_present, MW_STREAM_COMPONENT_DATA *pComponent_data), ());
    MOCK_METHOD(XSTATUS, XPVR_GetXconnInfo, (XCONNECTION connection, XPVR_XCON_INFO *pXcon_info), ());
    MOCK_METHOD(XSTATUS, XPVR_FindXconnByDest, (XLOCATOR *pDest, int *pNum_items_found, XCONNECTION *pConnections), ());
    MOCK_METHOD(XSTATUS, XPVR_StartPlayProgram, (XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_PLAY_PARAMS_HANDLE play_params, XCONNECTION *pPlay_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StartVODPlay, (XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_VOD_PLAY_CONFIG *pConfig_params, XCONNECTION *pVodPlay_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StopPlay, (XCONNECTION play_handle, XSTOP_MODE stop_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayConfigUpdate, (XCONNECTION xconn, XPVR_PLAY_PARAMS_HANDLE play_params), ());
    MOCK_METHOD(XSTATUS, XPVR_SetSpeed, (XCONNECTION play_handle, XLONG speed), ());
    MOCK_METHOD(XSTATUS, XPVR_GetSpeed, (XCONNECTION play_handle, XLONG *pSpeed), ());
    MOCK_METHOD(XSTATUS, XPVR_SetPosition, (XCONNECTION play_handle, XPOSITION_OFFSET origin, XLONG position_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_GetPosition, (XCONNECTION play_handle, XLONG *pPosition_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_GetOffsetBasedPosition, (XCONNECTION play_handle, XPOSITION_OFFSET from_where, XLONG *pPosition_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_GetRecordTime, (XCONNECTION play_xcon, XTIME *pRecord_time), ());
    MOCK_METHOD(XSTATUS, XPVR_GetPlayInterruptionReason, (XCONNECTION play_xconn, XRECORD_REASON *pLast_reason), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsCreate, (XPVR_PLAY_PARAMS_HANDLE *pPlay_params), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsDestroy, (XPVR_PLAY_PARAMS_HANDLE play_params), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetSpeed, (XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetPosition, (XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetPreviewMode, (XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetLedMode, (XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetStopMode, (XPVR_PLAY_PARAMS_HANDLE play_params, XSTOP_MODE stop_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetDecoderType, (XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetProgramType, (XPVR_PLAY_PARAMS_HANDLE play_params, XPVR_PLAY_PROGRAM_TYPE program_type), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetProgID, (XPVR_PLAY_PARAMS_HANDLE play_params, XPROGRAM_ID prog_id), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamSetDRMflags, (XPVR_PLAY_PARAMS_HANDLE play_params, XSHORT flags), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetOfferID, (XPVR_PLAY_PARAMS_HANDLE play_params, XULONG offer_id), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamSetHFECM, (XPVR_PLAY_PARAMS_HANDLE play_params, HFECM_TYPE* phfecm), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamSetContentID, (XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR* content_id, int length), ());
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
    MOCK_METHOD(XSTATUS, XPVR_PlayParamSetPhysicalContentID, (XPVR_PLAY_PARAMS_HANDLE play_params, PHYSICAL_CONTENT_ID *physicalContentID), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamSetDeliveryType, (XPVR_PLAY_PARAMS_HANDLE play_params, XULONG delivery_type), ());
#endif
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsCreate, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE *pParams), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsDestroy, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsSetMode, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE ppc_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPOSITION_OFFSET origin, XLONG position_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime, (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XDURATION duration), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_IsPlaybackPossible, (XPROGRAM_ID prog_id, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_GetTimetoReadyForPlayback, (XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle, XDURATION *pReady_for_playback_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_CreatePlaybackPossibleMonitor, (XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params, XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle, XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor, (XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_CTRANSFER_GetMonitorProgramId, (XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle, XPROGRAM_ID *pProg_id), ());
    MOCK_METHOD(XSTATUS, XPVR_StartLiveEx, (XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_LIVE_PARAMS_HANDLE live_params, XCONNECTION *pLive_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StopLiveViewing, (XCONNECTION live_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StopLiveOnDestination, (XLOCATOR *pDest), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveConfigUpdate, (XCONNECTION xconn, XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_PARAMS_HANDLE live_params), ());
    MOCK_METHOD(XSTATUS, XPVR_GetLiveXconnection, (XLOCATOR *pDest, XCONNECTION *pLive_xconn), ());
    MOCK_METHOD(XSTATUS, XPVR_GetLiveTuner, (XLOCATOR *pDest, XULONG *pTuner_num), ());
    MOCK_METHOD(XSTATUS, XPVR_GetTuningState, (XPVR_TUNING_STATE *pTuningConnState, XDURATION *pStateDuration), ());
    MOCK_METHOD(XSTATUS, XPVR_GetLiveHandles, (int max_handles_num, XPVR_LIVE_HANDLE *pLive_handles, int *pNum_handles), ());
    MOCK_METHOD(XSTATUS, XPVR_SetLiveStopMode, (XCONNECTION live_handle, XSTOP_MODE stop_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_SetLivePriority, (XPVR_LIVE_HANDLE live_handle, E_JOB_PRIORITY priority), ());
    MOCK_METHOD(XSTATUS, XPVR_SetLiveStrategy, (XPVR_LIVE_HANDLE live_handle, XULONG strategy), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsCreate, (XPVR_LIVE_PARAMS_HANDLE *pLive_params), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsDestroy, (XPVR_LIVE_PARAMS_HANDLE live_params), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetAction, (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetStrategy, (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetPriority, (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG priority), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetRunningPriority, (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG running_priority), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetPhysicalTuner, (XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetStopMode, (XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE stop_mode), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetSpeed, (XPVR_LIVE_PARAMS_HANDLE live_params, XLONG speed), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetPosition, (XPVR_LIVE_PARAMS_HANDLE live_params, XPOSITION_OFFSET origin, XLONG position_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetLiveType, (XPVR_LIVE_PARAMS_HANDLE live_params, XLONG live_type), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveParamsSetDecoderType, (XPVR_LIVE_PARAMS_HANDLE live_params, XDECODER_TYPE dec_type), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoCreate, (XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_INFO_HANDLE *pLive_info_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoDestroy, (XPVR_LIVE_INFO_HANDLE live_info_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetSource, (XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pSrc), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetDestination, (XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetXconn, (XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetStrategy, (XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetAction, (XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pAction), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetStatus, (XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetSpeed, (XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pSpeed), ());
    MOCK_METHOD(XSTATUS, XPVR_LiveInfoGetPosition, (XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pPosition_in_ms), ());
    MOCK_METHOD(XSTATUS, XPVR_StartDtune, (XLOCATOR *pSrc, XPVR_DTUNE_PARAMS_HANDLE dtune_params, XPVR_DTUNE_HANDLE *pDtune_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StopDtune, (XPVR_DTUNE_HANDLE dtune_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_GetDtuneTuner, (XPVR_DTUNE_HANDLE dtune_handle, XULONG *pTuner_num), ());
    MOCK_METHOD(XSTATUS, XPVR_SetDtunePriority, (XPVR_DTUNE_HANDLE dtune_handle, E_JOB_PRIORITY priority), ());
    MOCK_METHOD(XSTATUS, XPVR_DtuneParamsCreate, (XPVR_DTUNE_PARAMS_HANDLE *pDtune_params), ());
    MOCK_METHOD(XSTATUS, XPVR_DtuneParamsDestroy, (XPVR_DTUNE_PARAMS_HANDLE dtune_params), ());
    MOCK_METHOD(XSTATUS, XPVR_DtuneParamsSetPriority, (XPVR_DTUNE_PARAMS_HANDLE dtune_params, E_JOB_PRIORITY priority), ());
    MOCK_METHOD(XSTATUS, XPVR_GetDtuneHandles, (int max_handles_num, XPVR_DTUNE_HANDLE *pDtune_handles, int *pNum_handles), ());
    MOCK_METHOD(XSTATUS, XPVR_DtuneInfoCreate, (XPVR_DTUNE_HANDLE dtune_handle, XPVR_DTUNE_INFO_HANDLE *pDtune_info_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_DtuneInfoDestroy, (XPVR_DTUNE_INFO_HANDLE dtune_info_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_DtuneInfoGetStatus, (XPVR_DTUNE_INFO_HANDLE dtune_info_handle, XPVR_DTUNE_STATUS *pStatus), ());
    MOCK_METHOD(XSTATUS, XPVR_RB_StartReviewBuffer, (XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_RB_CONFIG *pRb_config, XPVR_RB_HANDLE *pRb_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_RB_StartReviewBufferEx, (XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_RB_PARAMS_HANDLE rb_params, XPVR_RB_HANDLE *pRb_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_RBParamsSetSplitDuration, (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION split_duration), ());
    MOCK_METHOD(XSTATUS, XPVR_RBParamsSetBufferSize, (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION buffer_size), ());
    /* Mock APIs for Review Buffer Parameter functions */
    MOCK_METHOD(XSTATUS, XPVR_RBParamsSetTimerCutDuration, (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION timer_cut_duration), ());
    MOCK_METHOD(XSTATUS, XPVR_RBParamsCreate, (XPVR_RB_PARAMS_HANDLE *pRb_params), ());
    MOCK_METHOD(XSTATUS, XPVR_RBParamsDestroy, (XPVR_RB_PARAMS_HANDLE rb_params), ());

    /* Mock APIs for Review Buffer functions */
    MOCK_METHOD(XSTATUS, XPVR_RB_StopReviewBuffer, (XPVR_RB_HANDLE rb_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_RB_CleanupReviewBuffer, (XPVR_RB_HANDLE rb_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_RB_GetReviewBufferInfo, (XPVR_RB_HANDLE rb_handle, XPVR_RB_INFO *pRb_info), ());
    MOCK_METHOD(XSTATUS, XPVR_RB_StartPlayReviewBuffer, (XPVR_RB_HANDLE rb_handle, XLOCATOR *pPlay_dest, XLONG speed, XPOSITION_OFFSET origin, XLONG position_in_ms, XCONNECTION *pRb_play_xcon), ());
    MOCK_METHOD(XSTATUS, XPVR_IsInReviewBufferDepth, (XCONNECTION rb_play_xconn, XBOOL *pb_IsInRBDepth), ());

    /* Mock APIs for Destination Client functions */
    MOCK_METHOD(XSTATUS, XPVR_AddDestinationClient, (XLOCATOR *pDest, XCLIENT_ID xclient_id), ());
    MOCK_METHOD(XSTATUS, XPVR_RemoveDestinationClient, (XLOCATOR *pDest, XCLIENT_ID xclient_id), ());
    MOCK_METHOD(XSTATUS, XPVR_GetDestinationClients, (XLOCATOR *pDest, int *pNum_xclients, XCLIENT_ID *pXclient_id), ());
    MOCK_METHOD(XSTATUS, XPVR_GetClientDestinations, (XCLIENT_ID xclient_id, int *pNum_dest, XLOCATOR *pDest), ());

    /* Mock APIs for Deprecated functions */
    MOCK_METHOD(XSTATUS, XPVR_GetCurrentStream, (XCONNECTION connection, XPVR_STREAM_STATUS *pStream), ());
    MOCK_METHOD(XSTATUS, XPVR_GetProgramId, (XCONNECTION connection, XPROGRAM_ID *pProg_id), ());
    MOCK_METHOD(XSTATUS, XPVR_GetConnId, (XCONNECTION connection, XCONNID *pConn_id), ());
    MOCK_METHOD(XSTATUS, XPVR_QueryMWInfo, (XCONNECTION connection, MW_XCONN_INFO *pMW_xconn_info), ());
	/* Mock APIs for Connection Info functions */
    MOCK_METHOD(XSTATUS, XPVR_GetXconnectionInfo, (XCONNECTION connection, XPVR_XCON_INFO *pXcon_info), ());

    /* Mock APIs for Live Viewing functions */
    MOCK_METHOD(XSTATUS, XPVR_ConfigLiveViewing, (XLOCATOR *pSrc, XLOCATOR *pDest, XULONG action, XULONG strategy, XULONG priority, XCONNECTION *pLive_handle, XPROGRAM_ID *pConflict_prog_id), ());
    MOCK_METHOD(XSTATUS, XPVR_StartLive, (XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_LIVE_CONFIG *pConfig_params, XCONNECTION *pLive_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_GetXconnectionInfoEx, (XCONNECTION connection, XPVR_XCON_INFO_TYPE info_type, void *pXcon_info), ());

    /* Mock APIs for Review Buffer functions - Deprecated */
    MOCK_METHOD(XSTATUS, XPVR_StartReviewBuffer, (XLOCATOR *pSrc, XCONNECTION *pRb_rec_xconn), ());
    MOCK_METHOD(XSTATUS, XPVR_StopReviewBuffer, (XLOCATOR *pSrc), ());
    MOCK_METHOD(XSTATUS, XPVR_GetReviewBufferInfo, (XLOCATOR *pSrc, XPROGRAM_ID *pReview_Buffer_id, XCONNECTION *pRb_rec_xconn), ());
    MOCK_METHOD(XSTATUS, XPVR_GetSaveRB_NumItems, (XLOCATOR *pSrc, XULONG *pSaveRB_NumItems, XULONG *pTotalRB_NumItems), ());
    MOCK_METHOD(XSTATUS, XPVR_StartPlayReviewBuffer, (XLOCATOR *play_dest, XLOCATOR *pSrc, XLONG speed, XPOSITION_OFFSET origin, XLONG position_in_ms, XCONNECTION *pRb_play_xconn), ());

    /* Mock APIs for Review Buffer Utility functions */
    MOCK_METHOD(XSTATUS, XPVR_IsXconUsedByReviewBuffer, (XCONNECTION xcon, XBOOL *pIsUsed), ());

    /* Mock APIs for Playback functions */
    MOCK_METHOD(XSTATUS, XPVR_StartPlayProgramEx, (XLOCATOR *pSrc, XLOCATOR *pDest, XPVR_PLAY_PARAMS_HANDLE play_params, XCONNECTION *pPlay_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StartPlay, (XPROGRAM_ID prog_id, XLOCATOR *pDest, XLONG speed, XPOSITION_OFFSET origin, XLONG position_in_ms, XSTOP_MODE stop_mode, XCONNECTION *pPlay_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_StartPlayEx, (XPROGRAM_ID prog_id, XLOCATOR *pDest, XPVR_PLAY_CONFIG *pConfig_params, XCONNECTION *pPlay_handle), ());
    MOCK_METHOD(XSTATUS, XPVR_GetProgramStartEndRecordTime, (XPROGRAM_ID prog_id, XTIME *pStartTime, XTIME *pEndTime), ());
    MOCK_METHOD(XSTATUS, XPVR_PlaySetTriggerOffset, (XCONNECTION play_handle, XLONG position_in_ms, XPOSITION_OFFSET position_offset, XUSHORT user_param, XPVR_OFFSET_NOTIFY_TYPE notification_type), ());

    /* Mock APIs for BDL functions */
#ifdef XTVSER_FEATURE_BDL
    MOCK_METHOD(XBOOL, XPVR_IsBDLEvent, (XPROGRAM_ID prog_id), ());
#endif

    /* Mock APIs for Live Context functions */
    MOCK_METHOD(XSTATUS, XPVR_SwapLiveContext, (XPVR_LIVE_SWAP_INFO *p_context_first, XPVR_LIVE_SWAP_INFO *p_context_second), ());

    /* Mock APIs for License functions */
    MOCK_METHOD(XSTATUS, XPVR_SetLicenseData, (XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XUCHAR *license_data, XULONG license_length), ());
    MOCK_METHOD(XSTATUS, XPVR_GetLicenseData, (XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XUCHAR *license_data, XULONG *license_length), ());
    MOCK_METHOD(XSTATUS, XPVR_CopyLicenseData, (XUCHAR *src_record_folder_name, XUCHAR *dest_record_folder_name), ());

    /* Mock APIs for Catalog functions */
    MOCK_METHOD(XSTATUS, XPVR_StoreToCatalog, (XPROGRAM_ID prog_id, XLONG last_play_pos), ());

    /* Mock APIs for Follow Me functions */
    MOCK_METHOD(XSTATUS, XPVR_InitiateFollowMe, (XCONNECTION xcon), ());
    MOCK_METHOD(XSTATUS, XPVR_GetFollowMeInfo, (XLOCATOR *pSrc, XPVR_FOLLOW_ME_INFO *pInfo), ());

    /* Mock APIs for MRDVR functions */
    MOCK_METHOD(XSTATUS, XPVR_IsMRDVR, (XCONNECTION play_xcon, XBOOL *pIsMrdvr), ());
    MOCK_METHOD(XSTATUS, XPVR_PlayParamsSetRemoteLoggingContent, (XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR *ex_content_logging_details, XULONG num_of_bytes), ());
    MOCK_METHOD(XSTATUS, XPVR_GetRemotePlaybackDetails, (XCONNECTION play_xcon, XPVR_REMOTE_PLAYBACK_DETAILS *remote_playback_det), ());
};

#endif /* X37_PVR_MOCK_HEADER */