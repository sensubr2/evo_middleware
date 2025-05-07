/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _HNSM_SRV_HORIZONTAL_DEV_H_
#define _HNSM_SRV_HORIZONTAL_DEV_H_

HNSM_INT_STATUS HNSMS_HorizontalDeviceStartRequest(_HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl);

STATUS HNSMS_HandleSVMEventAudioAndSubtitleUpdate(_HNSM_IN_ HNSMS_SVM_AUDIO_SUBTITLE_LANG_UPDATE_PAYLOAD *payload);

HNSM_INT_STATUS HNSMS_HorizontalPendingStartRequest(_HNSM_IN_ HNSMS_Session* session);

STATUS HNSMS_GetStreamingPreferredLang(_HNSM_IN_ CONTEXT_ID context_id, _HNSM_IN_OUT_ ISO639 *language, UBYTE comp_type);

void HNSMS_NotifyErrorToMS(_HNSM_IN_ HNSMS_Session* session);

HNSM_INT_STATUS HNSMS_EnableFeature(_HNSM_IN_ FEATURE_ID feature, _HNSM_IN_ BOOLEAN enabled);

STATUS HNSMS_HandlePlayerStopEventForHorizontalDevice(_HNSM_IN_OUT_ HNSMS_Session* session);

void HNSMS_ConvertPlayerErrorReasonToMsStatus(_HNSM_IN_ ULONG error_code, _HNSM_IN_OUT_ MS_STATUS *ms_status);

void HNSMS_ConvertPlayerErrorToMsStatus(_HNSM_IN_ ULONG error_code, _HNSM_IN_OUT_ MS_STATUS *ms_status);

BOOLEAN HNSMS_IsFeatureEnabled(FEATURE_ID feature);

#ifdef ENABLE_REF_API_SUPPORT
HNSM_STATUS HNSMS_CheckIfSessionAllowed(
                                        SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE req_type,
                                        UBYTE* device_ip);

FEATURE_ID HNSMS_GetFeatureFromRequestType(SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE req_type);

#endif


#endif  /*_HNSM_SRV_HORIZONTAL_DEV_H_*/

