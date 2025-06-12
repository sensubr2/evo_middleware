/*
 * Copyright (c) 2011: NDS Limited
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
#include "ABRBridgeBase.h"

namespace legacy_abr {

#ifdef WIN32
// C4355: 'this' : used in base member initializer list
#pragma warning(disable: 4355)
#endif

const int AbrBridgeBase::m_defaultCallbackReturnTimeExpectation = 250;

AbrBridgeBase::AbrBridgeBase(const DEPRECATED_ABR_CALLBACKS &callbacks,
                             const DEPRECATED_ABR_SESSION_CONFIG &config) :
    m_systemCounter(this),
    m_sessionConfig(config),
    m_callbacks(callbacks),
    m_userData(config._userData) {
}

AbrBridgeBase::~AbrBridgeBase() {

}

void AbrBridgeBase::handleFlushCompleteNotification() {
    execCallback<CallbackInstance>("handleFlushCompleteNotification", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleFlushCompleteNotification, this);
}

int AbrBridgeBase::preProcessAsync(const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessInfo,
                                  const unsigned char *const sourceData,
                                  unsigned char *const intermediateBuffer,
                                  unsigned char *const destinationBuffer,
                                  const unsigned long dataLength,
                                  DEPRECATED_ABR_PREPROCESS_RESULT *const result) {
    return execNonVoidCallback<CallbackInstance>("preProcessAsync",
                                                 m_defaultCallbackReturnTimeExpectation,
                                                 m_callbacks._network._preProcessAsync,
                                                 DEPRECATED_PREPROCESSING_NO_CALLBACK,
                                                 this,
                                                 preProcessInfo,
                                                 sourceData,
                                                 intermediateBuffer,
                                                 destinationBuffer,
                                                 dataLength,
                                                 result);
}

void AbrBridgeBase::handleKeyUriChange(const char *const keyUri) {
    execCallback<CallbackInstance>("handleKeyUriChange", m_defaultCallbackReturnTimeExpectation, m_callbacks._network._handleKeyUriChange, this, keyUri);
}

void AbrBridgeBase::handleAssetDetailChange(const DEPRECATED_ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
    DEPRECATED_ABR_ASSET_INFO assetInfo = {
        assetType,
        assetDurationMs,
        trickModeAvailable
    };
    execCallback<CallbackInstance>("handleAssetDetailChange", m_defaultCallbackReturnTimeExpectation, m_callbacks._network._handleAssetDetailChange, this, &assetInfo);
}

void AbrBridgeBase::handleReviewBufferExpiring(const unsigned long expiringInMs) {
    execCallback<CallbackInstance>("handleReviewBufferExpiring", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleReviewBufferExpiring, this, expiringInMs);
}


DEPRECATED_ABR_USER_DATA AbrBridgeBase::GetUserData() {
    return m_userData;
}

void AbrBridgeBase::SetUserData(DEPRECATED_ABR_USER_DATA userData) {
    m_userData = userData;
}

void AbrBridgeBase::setSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode) {
    LOG_MILESTONE("setSource:" + uri);
    setNextSource(uri, seekPosition, positionMode, true);
}

DEPRECATED_RETRIEVAL_ERROR_ACTION AbrBridgeBase::handleContentRetrievalError(const DEPRECATED_ABR_STATUS abrStatus) {
    return execNonVoidCallback<CallbackInstance>("handleContentRetrievalError", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleContentRetrievalError, DEPRECATED_ABR_DONT_RETRY, this, abrStatus);
}

void AbrBridgeBase::handleDecoderUnderflow() {
    LOG_MILESTONE("Decoder has underflowed.");
}

DEPRECATED_ABR_SESSION_CONFIG AbrBridgeBase::getAbrSessionConfig(void) {
    return m_sessionConfig;
}

int AbrBridgeBase::callPreProcessAsyncCb(const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessInfo,
                                         const unsigned char *const sourceData,
                                         unsigned char *const intermediateBuffer,
                                         unsigned char *const destinationBuffer,
                                         const unsigned long dataLength,
                                         DEPRECATED_ABR_PREPROCESS_RESULT *const result) {
    return preProcessAsync(preProcessInfo, sourceData, intermediateBuffer, destinationBuffer, dataLength, result);
}




int AbrBridgeBase::preProcessChunk(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *const chunk, DEPRECATED_ABR_PREPROCESS_INFO *preProcessInfo) {
    return execNonVoidCallback<CallbackInstance>("preProcessChunk", m_defaultCallbackReturnTimeExpectation, m_callbacks._network._preProcessChunk, DEPRECATED_PREPROCESSING_NO_CALLBACK, this, chunk, preProcessInfo);
}

void AbrBridgeBase::handleStartOfData(){
    execCallback<CallbackInstance>("handleStartOfData", m_defaultCallbackReturnTimeExpectation, m_callbacks._startOfContent, this);
}

void AbrBridgeBase::handleStartOfChunk(const DEPRECATED_ABR_CHUNK_INFO* chunkInfo) {
    execCallback<CallbackInstance>("handleStartOfChunk", m_defaultCallbackReturnTimeExpectation, m_callbacks._startOfChunk, this, chunkInfo);
}

void AbrBridgeBase::handleData(const unsigned char *const ts, const unsigned long tsLength) {
    execCallback<CallbackInstance>("handleData", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleData, this, reinterpret_cast<const char *const>(ts), tsLength);
}

void AbrBridgeBase::handleEndOfChunk() {
    execCallback<CallbackInstance>("handleEndOfChunk", m_defaultCallbackReturnTimeExpectation, m_callbacks._endOfChunk, this);
}

void AbrBridgeBase::handleEndOfData() {
    execCallback<CallbackInstance>("handleEndOfData", m_defaultCallbackReturnTimeExpectation, m_callbacks._endOfContent, this);
}

void AbrBridgeBase::handleStartOfAssetDownload(const DEPRECATED_ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
    DEPRECATED_ABR_ASSET_INFO assetInfo = {
        assetType,
        assetDurationMs,
        trickModeAvailable
    };
    execCallback<CallbackInstance>("handleStartOfAssetDownload", m_defaultCallbackReturnTimeExpectation, m_callbacks._network._startOfAssetDownload, this, &assetInfo);
}

void AbrBridgeBase::handleEndOfAssetDownload() {
    execCallback<CallbackInstance>("handleEndOfAssetDownload", m_defaultCallbackReturnTimeExpectation, m_callbacks._network._endOfAssetDownload, this);
}

void AbrBridgeBase::handleStatusNotification(const DEPRECATED_ABR_STATUS statusCode) {
    execCallback<CallbackInstance>("handleStatusNotification", m_defaultCallbackReturnTimeExpectation, m_callbacks._statusCatcher, this, statusCode);
}

void AbrBridgeBase::handleStatistics(DEPRECATED_ABR_FEEDBACK_DETAIL &feedback) {
    execCallback<CallbackInstance>("handleStatistics", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleStatistics, this, &feedback);
}

void AbrBridgeBase::handleStreamingReady(const DEPRECATED_ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange) {
    execCallback<CallbackInstance>("handleStreamingReady", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleStreamingReady, this, &chunkInfo, followingFlush, followingEcmPsiChange);
}

bool AbrBridgeBase::handleDelayStart(const DEPRECATED_ABR_CHUNK_INFO &chunkInfo) {
    execCallback<CallbackInstance>("handleDelayStart", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleDelayStart, this, &chunkInfo);
    return m_callbacks._handleDelayStart != 0;
}

void AbrBridgeBase::handleDemuxDataAvailable(const DEPRECATED_ABR_H264_NAL *const nals, const unsigned long nalCount, const DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    execCallback<CallbackInstance>("handleDemuxDataAvailable", m_defaultCallbackReturnTimeExpectation, m_callbacks._demux._handleReady, this, nals, nalCount, audioSpecificConfig);
}

void AbrBridgeBase::handleH264Video(const DEPRECATED_ABR_PES *const pes, const DEPRECATED_ABR_H264_NAL *const nals, const unsigned long nalCount) {
    execCallback<CallbackInstance>("handleH264Video", m_defaultCallbackReturnTimeExpectation, m_callbacks._demux._handleH264Video, this, pes, nals, nalCount);
}

void AbrBridgeBase::handleTick(const DEPRECATED_ABR_PTS_90_KHZ tick) {
    execCallback<CallbackInstance>("handleTick", m_defaultCallbackReturnTimeExpectation, m_callbacks._demux._handleTick, this, tick);
}

void AbrBridgeBase::handleAudio(const DEPRECATED_ABR_PES *const pes) {
    execCallback<CallbackInstance>("handleAudio", m_defaultCallbackReturnTimeExpectation, m_callbacks._demux._handleAudioPes, this, pes);
}

void AbrBridgeBase::handleAllPes(const DEPRECATED_ABR_PES *const pes) {
    execCallback<CallbackInstance>("handleAllPes", m_defaultCallbackReturnTimeExpectation, m_callbacks._demux._handleAllPes, this, pes);
}

DEPRECATED_ABR_PTS_90_KHZ AbrBridgeBase::getLastDisplayPts(){
    return execNonVoidCallback<NullCallbackInstance>("getLastDisplayPts", m_defaultCallbackReturnTimeExpectation, m_callbacks._getLastDisplayPts, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED, this);
}

DEPRECATED_ABR_PERSIST_FULL_MANIFEST_RETURNS AbrBridgeBase::persistFullManifest(const char *data, const int dataLength, const char *manifestUrl) {
    return execNonVoidCallback<CallbackInstance>("persistFullManifest", m_defaultCallbackReturnTimeExpectation, m_callbacks._download._persistFullManifest, DEPRECATED_ABR_PERSIST_FULL_MANIFEST_FAILED, this, data, dataLength, manifestUrl);
}

DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS AbrBridgeBase::persistFullSegment(const unsigned char *data, const unsigned long dataLength, const DEPRECATED_ABR_CHUNK_INFO *chunkInfo, DEPRECATED_ABR_SEGMENT_INFO *segmentInfo, DEPRECATED_ABR_DOWNLOAD_PROGRESS *downloadProgress) {  
    return execNonVoidCallback<CallbackInstance>("persistFullSegment", m_defaultCallbackReturnTimeExpectation, m_callbacks._download._persistFullSegment, DEPRECATED_ABR_PERSIST_FULL_SEGMENT_FAILED, this, data, dataLength, chunkInfo, segmentInfo, downloadProgress);
}

int AbrBridgeBase::checkUrlProximity(const char *url, int *localThreshold) {
    return execNonVoidCallback<CallbackInstance>("checkUrlProximity", m_defaultCallbackReturnTimeExpectation, m_callbacks._checkUrlProximity, 0, this, url, localThreshold);
}

DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_RETURNS AbrBridgeBase::handleProximityChange(const int oldProximity, const int newProximity) {
    return execNonVoidCallback<CallbackInstance>("handleProximityChange", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleProximityChange, DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK, this, oldProximity, newProximity);
}

DEPRECATED_ABR_HTTP_HANDLE AbrBridgeBase::createHttpContentDownload(const unsigned long maximumMemoryPoolSize) {
    return execNonVoidCallback<CallbackInstance>("AbrCreateHttpContentDownload", m_defaultCallbackReturnTimeExpectation, AbrCreateHttpContentDownload, static_cast<DEPRECATED_ABR_HTTP_HANDLE>(DEPRECATED_ABR_INVALID_HTTP_HANDLE), this, maximumMemoryPoolSize);
}

void AbrBridgeBase::destroyHttpContentDownload(DEPRECATED_ABR_HTTP_HANDLE downloadHandle) {
    execCallback<CallbackInstance>("AbrDestroyHttpContentDownload", m_defaultCallbackReturnTimeExpectation, AbrDestroyHttpContentDownload, downloadHandle);
}

void AbrBridgeBase::setRequestTimeout(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
    execCallback<CallbackInstance>("AbrSetRequestTimeout", m_defaultCallbackReturnTimeExpectation, AbrSetRequestTimeout, downloadHandle, millisecondTimeout);
}

#ifdef ABR_BYTE_RANGE_SUPPORTED
DEPRECATED_ABR_DOWNLOAD_STATUS AbrBridgeBase::downloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectUri, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength) {
    return execNonVoidCallback<CallbackInstance>("AbrDownloadCyclicObject", 0, AbrDownloadCyclicObject, DEPRECATED_ABR_DOWNLOAD_COMPLETE, downloadHandle, objectUri, objectData, byteRangeOffset, byteRangeLength);
}
#else
DEPRECATED_ABR_DOWNLOAD_STATUS AbrBridgeBase::downloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectUri, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData) {
    return execNonVoidCallback<CallbackInstance>("AbrDownloadCyclicObject", 0, AbrDownloadCyclicObject, DEPRECATED_ABR_DOWNLOAD_COMPLETE, downloadHandle, objectUri, objectData);
}
#endif

void AbrBridgeBase::freeCyclicObjectData(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {
    execCallback<CallbackInstance>("AbrFreeCyclicObjectData", m_defaultCallbackReturnTimeExpectation, AbrFreeCyclicObjectData, this, circular_buffer_entry);
}

DEPRECATED_ABR_DOWNLOAD_STATUS AbrBridgeBase::continueDownloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData, DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize) {
    return execNonVoidCallback<CallbackInstance>("AbrContinueDownloadCyclicObject", timeoutMs + m_defaultCallbackReturnTimeExpectation, AbrContinueDownloadCyclicObject, DEPRECATED_ABR_DOWNLOAD_COMPLETE, downloadHandle, timeoutMs, maximumTransferAmount, objectData, totalObjectSize);
}

int AbrBridgeBase::getPendingDownloadCyclicObjectSize(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return execNonVoidCallback<CallbackInstance>("AbrGetPendingDownloadCyclicObjectSize", m_defaultCallbackReturnTimeExpectation, AbrGetPendingDownloadCyclicObjectSize, -1, downloadHandle, objectSize);
}

int AbrBridgeBase::downloadObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectUri, char** objectData, unsigned long* objectDataLength) {
    const int reasonableDownloadTimeoutForPointerFileMs = 10000;
    return execNonVoidCallback<CallbackInstance>("AbrDownloadObject", reasonableDownloadTimeoutForPointerFileMs, AbrDownloadObject, static_cast<int>(DEPRECATED_ABR_DOWNLOAD_COMPLETE), downloadHandle, objectUri, objectData, objectDataLength);
}

void AbrBridgeBase::freeObjectData(char* objectData) {
    execCallback<CallbackInstance>("AbrFreeObjectData", m_defaultCallbackReturnTimeExpectation, AbrFreeObjectData, this, objectData);
}

void AbrBridgeBase::cancelDownload(DEPRECATED_ABR_HTTP_HANDLE downloadHandle) {
    execCallback<CallbackInstance>("AbrCancelDownload", m_defaultCallbackReturnTimeExpectation, AbrCancelDownload, downloadHandle);
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
DEPRECATED_ABR_HEADER_PARSE_STATUS AbrBridgeBase::getResponseHeader(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue) {
    return execNonVoidCallback<CallbackInstance>("DEPRECATED_AbrGetResponseHeader", m_defaultCallbackReturnTimeExpectation, DEPRECATED_AbrGetResponseHeader, DEPRECATED_ABR_HEADER_PARSING_NOT_SUPPORTED, downloadHandle, responseHeader, responseValue);
}
#endif

DEPRECATED_RETRIEVAL_ERROR_ACTION AbrBridgeBase::handleIndexingRetrievalError(const DEPRECATED_ABR_STATUS abrStatus) {
    return execNonVoidCallback<CallbackInstance>("handleIndexingRetrievalError", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleIndexingRetrievalError, DEPRECATED_ABR_DONT_RETRY, this, abrStatus);
}

void AbrBridgeBase::handleInitialContentUnavailable() {
    execCallback<CallbackInstance>("handleInitialContentUnavailable", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleInitialContentUnavailable, this);
}

void AbrBridgeBase::handleDeliveryModeChangeCompleteNotification(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode) {
    execCallback<CallbackInstance>("handleDeliveryModeChangeCompleteNotification", m_defaultCallbackReturnTimeExpectation, m_callbacks._handleDeliveryModeChangeCompleteNotification, this, oldDeliveryMode, newDeliveryMode);
}


void AbrBridgeBase::refreshSubchannelsCallback(DEPRECATED_ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const unsigned long chunkDurationMs){
    execCallback<CallbackInstance>("refreshSubchannelsCallback", m_defaultCallbackReturnTimeExpectation, m_callbacks._refreshSubchannels, this, subchanCollection, subchanCollectionSize, chunkDurationMs);
}

} // namespace legacy_abr
