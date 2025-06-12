/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "ABR_legacy.h"
#include "ABRBridgeFactory.h"
#include "ABRBridgeBase.h"
#include "AbrCommon.h"
#include "AbrVersion.h"
#include "Casts.h"
#include "ParserRegister.h"
#include "UserCallLogger.h"

DEPRECATED_ABR_LOGGER deprecatedAbrLogger = 0;

#ifdef ABR_ENABLE_LOGGING

template<>
legacy_abr::porting::string paramToStr<DEPRECATED_ABR_CALLBACKS>(DEPRECATED_ABR_CALLBACKS v) {
    return
        legacy_abr::porting::string("abr_callbacks_t {") +
            "_startOfContent=" + paramToStr(legacy_abr::union_cast<void*>(v._startOfContent)) + ", "
            "_endOfContent=" + paramToStr(legacy_abr::union_cast<void*>(v._endOfContent)) + ", "
            "_startOfChunk=" + paramToStr(legacy_abr::union_cast<void*>(v._startOfChunk)) + ", "
            "_endOfChunk=" + paramToStr(legacy_abr::union_cast<void*>(v._endOfChunk)) + ", "
            "_handleData=" + paramToStr(legacy_abr::union_cast<void*>(v._handleData)) + ", "
            "_statusCatcher=" + paramToStr(legacy_abr::union_cast<void*>(v._statusCatcher)) + ", "
            "_handleStatistics=" + paramToStr(legacy_abr::union_cast<void*>(v._handleStatistics)) + ", "
            "_handleStreamingReady=" + paramToStr(legacy_abr::union_cast<void*>(v._handleStreamingReady)) + ", "
            "_refreshSubchannels=" + paramToStr(legacy_abr::union_cast<void*>(v._refreshSubchannels)) + ", "
            "_refreshStreams=" + paramToStr(legacy_abr::union_cast<void*>(v._refreshStreams)) + ", "
            "_getLastDisplayPts=" + paramToStr(legacy_abr::union_cast<void*>(v._getLastDisplayPts)) + ", "
            "_handleReviewBufferExpiring=" + paramToStr(legacy_abr::union_cast<void*>(v._handleReviewBufferExpiring)) + ", "
            "_handleInitialContentUnavailable=" + paramToStr(legacy_abr::union_cast<void*>(v._handleInitialContentUnavailable)) + ", "
            "Demux {"
                "_handleReady=" + paramToStr(legacy_abr::union_cast<void*>(v._demux._handleReady)) + ", "
                "_handleTick=" + paramToStr(legacy_abr::union_cast<void*>(v._demux._handleTick)) + ", "
                "_handleAudioPes=" + paramToStr(legacy_abr::union_cast<void*>(v._demux._handleAudioPes)) + ", "
                "_handleH264Video=" + paramToStr(legacy_abr::union_cast<void*>(v._demux._handleH264Video)) +
                "_handleAllPes=" + paramToStr(legacy_abr::union_cast<void*>(v._demux._handleAllPes)) +
            "}, "
            "Network {"
            "_startOfAssetDownload=" + paramToStr(legacy_abr::union_cast<void*>(v._network._startOfAssetDownload)) + ", "
            "_endOfAssetDownload=" + paramToStr(legacy_abr::union_cast<void*>(v._network._endOfAssetDownload)) + ", "
            "_preProcessChunk=" + paramToStr(legacy_abr::union_cast<void*>(v._network._preProcessChunk)) + ", "
            "_preProcessAsync=" + paramToStr(legacy_abr::union_cast<void*>(v._network._preProcessAsync)) + ", "
            "_handleKeyUriChange=" + paramToStr(legacy_abr::union_cast<void*>(v._network._handleKeyUriChange)) + ", "
            "_handleAssetDetailChange=" + paramToStr(legacy_abr::union_cast<void*>(v._network._handleAssetDetailChange)) +
            "}, "
            "Download {"
            "_persistFullManifest=" + paramToStr(legacy_abr::union_cast<void*>(v._download._persistFullManifest)) + ", "
            "_persistFullSegment=" + paramToStr(legacy_abr::union_cast<void*>(v._download._persistFullSegment)) +
            "}, "
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
            "SmoothStreaming {"
            "_handlePes=" + paramToStr(legacy_abr::union_cast<void*>(v._smoothStreaming._handlePes)) +
            "}"
#endif
        "}";
}

template<>
legacy_abr::porting::string paramToStr<DEPRECATED_ABR_SESSION_CONFIG>(DEPRECATED_ABR_SESSION_CONFIG v) {
    return
        legacy_abr::porting::string("abr_session_config_t {") +
            "_sessionType=" + paramToStr(v._sessionType) + ", "
            "_maximumMemoryPoolSize=" + paramToStr(v._maximumMemoryPoolSize) + ", "
            "_userData=" + paramToStr(v._userData) + ", "
            "_afterChangeTuneTimeMs=" + paramToStr(v._afterChangeTuneTimeMs) + ", "
            "_ptsBurstAdaptationMs=" + paramToStr(v._ptsBurstAdaptationMs) + ", "
            "_delayStartMs=" + paramToStr(v._delayStartMs) + ", "
            "_reviewBufferExpirationNoticeMs=" + paramToStr(v._reviewBufferExpirationNoticeMs) + ", "
            "_enableVirtualLivePoint=" + paramToStr(v._enableVirtualLivePoint) + ", "
            "_maxDeliveryPerHandleData=" + paramToStr(v._maxDeliveryPerHandleData) + ", "
            "_livePointGuardMs=" + paramToStr(v._livePointGuardMs) + ", "
            "_networkUnavailableBackoffMs=" + paramToStr(v._networkUnavailableBackoffMs) + ", "
            "_systemBuffer= " + paramToStr(v._systemBuffer) + ", "
            "_systemBufferLength" + paramToStr(v._systemBufferLength) + ", "
            "_maxConsecutiveRedirections" + paramToStr(v._maxConsecutiveRedirections) +
        "}";
}

template<>
legacy_abr::porting::string paramToStr<DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING *>(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING *v) {
    return ParamToStrDereference(v);
}

#endif

#define __STR2__(x) #x
#define __STR1__(x) __STR2__(x)

void DEPRECATED_AbrSetLogger(DEPRECATED_ABR_LOGGER logger) {
#ifdef ABR_ENABLE_LOGGING
    deprecatedAbrLogger = logger;
    const UserCallLogger logCall("AbrSetLogger", legacy_abr::union_cast<void*>(logger));
    LOG_MILESTONE("D_ABR Version: " + __STR1__(ABR_VERSION_BRANCH) + " rev. " + __STR1__(ABR_VERSION_REVISION));
    legacy_abr::ParserRegister::instance().logSupportedFormats();
#endif
}

/**
 * Apply a default value to a configuration option.
 * If the value provided is 0, then assign a default value to it.
 * @param[in,out] value The value to check and apply a default to.
 * @param[in] defaultValue The default value to apply.
 * @return True if a default value was applied.
 */
template<typename T>
bool applyDefault(T &value, const T defaultValue) {
    bool defaultApplied = !value;
    if (defaultApplied) {
        value = defaultValue;
    }

    return defaultApplied;
}

DEPRECATED_ABR_SESSION DEPRECATED_AbrCreateSession(DEPRECATED_ABR_CALLBACKS callbacks, DEPRECATED_ABR_SESSION_CONFIG config) {
    UserCallLogger logCall("AbrCreateSession", callbacks, config);

    DEPRECATED_ABR_SESSION session = 0;
    if (applyDefault(config._decrypt._blockSizeMax, legacy_abr::porting::numeric_limits<unsigned long>::max())) {
        config._decrypt._inPlace = 1;
    }
    applyDefault(config._decrypt._blockSizeMin, legacy_abr::porting::numeric_limits<unsigned long>::max());
    applyDefault(config._decrypt._blockSizeStep, 1UL);
#ifndef ABR_GET_RESPONSE_HEADER_SUPPORTED
    // If we don't have AbrGetResponseHeader API call then redirection will fail,
    // but HttpClient probably doesn't know about redirection error code either
    if(config._maxConsecutiveRedirections != 0) {
        LOG_WARNING("Attempting to configure maxConsecutiveRedirections to " 
            + paramToStr(config._maxConsecutiveRedirections) 
            + " but AbrGetResponseHeader API is unavailable, will not take effect");
    }
#endif
    applyDefault(config._maxConsecutiveRedirections, 10UL);
    applyDefault(config._defaultSegmentDurationMs, 10000UL);

    session = static_cast<DEPRECATED_ABR_SESSION>(
                legacy_abr::AbrBridgeFactory::CreateAbrBridge(config._protocolType,
                                                       callbacks,
                                                       config));

    return logCall.returnValue(session);
}

void DEPRECATED_AbrSetUserData(DEPRECATED_ABR_SESSION session, DEPRECATED_ABR_USER_DATA data)
{
    const UserCallLogger logCall("AbrSetUserData", session, data);
	reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->SetUserData(data);
}

DEPRECATED_ABR_USER_DATA DEPRECATED_AbrGetUserData(DEPRECATED_ABR_SESSION session)
{
    // We won't log this.  Too spammy!
	return reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->GetUserData();
}

void DEPRECATED_AbrDestroySession(DEPRECATED_ABR_SESSION session) {
    const UserCallLogger logCall("AbrDestroySession", session);
    delete reinterpret_cast<legacy_abr::AbrBridgeBase*>(session);
}

int DEPRECATED_AbrSetSourceURI(const DEPRECATED_ABR_SESSION session, const char* const uri, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode) {
	UserCallLogger logCall("AbrSetSourceURI", session, uri, seekPosition, positionMode);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->setSource(uri, seekPosition, positionMode);
    LOG_MILESTONE("setSource done");
	return logCall.returnValue(0);
}

int DEPRECATED_AbrSetNextSourceURI(const DEPRECATED_ABR_SESSION session, const char* const uri, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode) {
    UserCallLogger logCall("AbrSetNextSourceURI", session, uri, seekPosition, positionMode);
	reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->setNextSource(uri,seekPosition, positionMode, false);
    return logCall.returnValue(0);
}

void DEPRECATED_AbrStart(const DEPRECATED_ABR_SESSION session) {
    const UserCallLogger logCall("AbrStart", session);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->start();
}

void DEPRECATED_AbrStop(const DEPRECATED_ABR_SESSION session, const int stopMode) {
    const UserCallLogger logCall("AbrStop", session, stopMode);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->stop(stopMode);
}

void DEPRECATED_AbrPause(const DEPRECATED_ABR_SESSION session) {
    const UserCallLogger logCall("AbrPause", session);
	reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->pause();
}

void DEPRECATED_AbrResume(const DEPRECATED_ABR_SESSION session) {
    const UserCallLogger logCall("AbrResume", session);
	reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->resume();
}

void DEPRECATED_AbrSeek(const DEPRECATED_ABR_SESSION session, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode) {
    const UserCallLogger logCall("AbrSeek", session, seekPosition, positionMode);
	reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->seek(seekPosition, positionMode);
}

int DEPRECATED_AbrGetLastSeekPosition(const DEPRECATED_ABR_SESSION session, DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping) {
    UserCallLogger logCall("AbrGetLastSeekPosition", session, OutParam("boundaryClipping", boundaryClipping));
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING discardedValue = DEPRECATED_ABR_SEEK_NOT_CLIPPED;
    return
        logCall.returnValue(
            reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->getAttainedSeekPosition(boundaryClipping ? *boundaryClipping : discardedValue));
}

int DEPRECATED_AbrGetCurrentPosition(const DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_POSITION_TYPE positionMode) {
    UserCallLogger logCall("AbrGetCurrentPosition", session, positionMode);
    return
        logCall.returnValue(
            reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->getCurrentPosition(positionMode));
}

void DEPRECATED_AbrTriggerSubchannelRefresh(const DEPRECATED_ABR_SESSION session){
    const UserCallLogger logCall("AbrTriggerSubchannelRefresh", session);
	reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->refreshSubchannels();
}

void DEPRECATED_AbrTriggerStreamRefresh(const DEPRECATED_ABR_SESSION session) {
    const UserCallLogger logCall("AbrTriggerStreamRefresh", session);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->refreshStreams();
}

void DEPRECATED_AbrSetTuneTime(const DEPRECATED_ABR_SESSION session, const unsigned long newTuneTime) {
    const UserCallLogger logCall("AbrAdjustTuneTime", session, newTuneTime);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->setNewTuneTime(newTuneTime);
}

void DEPRECATED_AbrHandleDecoderUnderflow(const DEPRECATED_ABR_SESSION session) {
    const UserCallLogger logCall("AbrHandleDecoderUnderflow", session);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->handleDecoderUnderflow();
}

void DEPRECATED_AbrNotifyPreProcessingComplete(const DEPRECATED_ABR_SESSION session,
                                    const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                    const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                    const unsigned long resultantDataLength){
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->notifyPreProcessingComplete(result,
                                                                                preProcessingResultInfo,
                                                                                resultantDataLength);
}

DEPRECATED_ABR_SET_TRICK_SPEED_RESULT DEPRECATED_AbrSetTrickSpeed(const DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection) {
    UserCallLogger logCall("AbrSetTrickSpeed", session);
    DEPRECATED_ABR_SET_TRICK_SPEED_RESULT result = reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->setTrickSpeed(trickModeType, trickModeSpeedDirection);
    return logCall.returnValue(result);
}  



DEPRECATED_ABR_SERIALISE_SESSION_RETURNS DEPRECATED_AbrSerialiseSession(const DEPRECATED_ABR_SESSION session, char * buffer, int * bufferLength){
    const UserCallLogger logCall("AbrSerialiseSession", session);
    return reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->serialiseSession(buffer,bufferLength);
}

DEPRECATED_ABR_SERIALISE_SESSION_RETURNS DEPRECATED_AbrRestoreSession(const DEPRECATED_ABR_SESSION session, char * buffer, int * bufferLength){
    const UserCallLogger logCall("AbrRestoreSession", session);
    return reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->restoreSession(buffer,bufferLength);
}


void DEPRECATED_AbrSetSeekBounds(DEPRECATED_ABR_SESSION session, const abr_uint64_t start, const abr_uint64_t end){
    const UserCallLogger logCall("AbrSetSeekBounds", session);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->setSeekBounds(start,end);
}


void DEPRECATED_AbrSeekToDate(DEPRECATED_ABR_SESSION session, const abr_uint64_t seekTime){
    const UserCallLogger logCall("AbrSeekToDate", session);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->seekToDate(seekTime);

}

int DEPRECATED_AbrRegisterUtcNotification(DEPRECATED_ABR_SESSION session, const abr_uint64_t notificationTime, DEPRECATED_ABR_USER_DATA opaqueData ){
    const UserCallLogger logCall("AbrRegisterUtcNotification", session);
    return reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->registerUtcNotification(notificationTime,opaqueData);

}

void DEPRECATED_AbrUnregisterUtcNotification(DEPRECATED_ABR_SESSION session, const int notificationHandle){
    const UserCallLogger logCall("AbrUnregisterUtcNotification", session);
    reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->unregisterUtcNotification(notificationHandle);

}

int DEPRECATED_AbrQuerySourceUri (const DEPRECATED_ABR_SESSION session, const char* const uri, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode) {
    UserCallLogger logCall("AbrQuerySourceUri", session, uri, seekPosition, positionMode);
    bool result = reinterpret_cast<legacy_abr::AbrBridgeBase*>(session)->querySourceUri(uri, seekPosition, positionMode);
    return logCall.returnValue(result ? 0 : 1);
}

