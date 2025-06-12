/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ABRBridgeCommon.h"
#include "ExecCallback.h"

namespace abr {

const int AbrBridgeCommon::m_defaultCallbackReturnTimeExpectation = 250;

AbrBridgeCommon::AbrBridgeCommon(const ABR_CALLBACKS &callbacks,
                                 const ABR_SESSION_CONFIG &config,
                                 SessionLogGuard& logGuard) :
    m_systemCounter(this),
    m_sessionConfig(config),
    m_callbacks(callbacks),
    m_userData(config._userData) {
    logGuard.setNewSession(getSession());
    // Create the list of user requested private headers
    porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders(new porting::vector<porting::string>);

    for (unsigned int ctr = 0; ctr < config._numberOfAdditionalPrivateHeaders; ctr++) {
        porting::string privateHeader(config._additionalPrivateHeaders[ctr]);
        requestedPrivateHeaders->push_back(privateHeader);
    }
    m_requestedPrivateHeaders = requestedPrivateHeaders;
}

const ABR_SESSION_CONFIG * const AbrBridgeCommon::getSessionConfig() const {
    return &m_sessionConfig;
}

ABR_USER_DATA AbrBridgeCommon::getUserData() const {
    return m_userData;
}

void AbrBridgeCommon::setUserData(ABR_USER_DATA userData) {
    m_userData = userData;
}

porting::shared_ptr<porting::vector<porting::string> > AbrBridgeCommon::getRequestedPrivateHeaders() const {
    return m_requestedPrivateHeaders;
}

void AbrBridgeCommon::handleDecoderStart() {
    LOG_MILESTONE("Decoder has started.");
}

void AbrBridgeCommon::handleDecoderUnderflow() {
    LOG_MILESTONE("Decoder has underflowed.");
}

void AbrBridgeCommon::handleStatusNotification(const ABR_STATUS status) {
    execCallback<CallbackInstance>("handleStatusNotification", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._statusCatcher, getSession(), status);
}

void AbrBridgeCommon::handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
    execCallback<CallbackInstance>("handleStatistics", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleStatistics, getSession(), &feedback);
}

int AbrBridgeCommon::checkUrlProximity(const char *url, int *localThreshold) {
    return execNonVoidCallback<CallbackInstance>("checkUrlProximity", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._checkUrlProximity, 0, getSession(), LogCharPtrAsString(url), localThreshold);
}

ABR_HANDLE_PROXIMITY_CHANGE_RETURNS AbrBridgeCommon::handleProximityChange(const int oldProximity, const int newProximity) {
    return execNonVoidCallback<CallbackInstance>("handleProximityChange", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleProximityChange, ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK, getSession(), oldProximity, newProximity);
}

void AbrBridgeCommon::selectionStateChangeNotification(enum SelectionState oldState, enum SelectionState newState) {
    execCallback<CallbackInstance>("selectionStateChangeNotification", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._stateChangeNotification, getSession(), oldState, newState);
}

void AbrBridgeCommon::handleAudio(const ABR_PES *const pes, const unsigned int streamFlags) {
    execCallback<CallbackInstance>("handleAudio", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
#ifdef ABR_USE_STREAM_FLAGS
        m_callbacks._demux._handleAudioPes, getSession(), pes, streamFlags);
#else
        m_callbacks._demux._handleAudioPes, getSession(), pes);
#endif
}

void AbrBridgeCommon::handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    execCallback<CallbackInstance>("handleDemuxDataAvailable", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._demux._handleReady, getSession(), nals, nalCount, audioSpecificConfig);
}

void AbrBridgeCommon::handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    execCallback<CallbackInstance>("handleH264Video", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._demux._handleH264Video, getSession(), pes, nals, nalCount);
}

void AbrBridgeCommon::handleTick(const ABR_PTS_90_KHZ tick) {
    execCallback<CallbackInstance>("handleTick", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._demux._handleTick, getSession(), tick);
}

void AbrBridgeCommon::handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
    execCallback<CallbackInstance>("handleAllPes", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
#ifdef ABR_USE_STREAM_FLAGS
        m_callbacks._demux._handleAllPes, getSession(), pes, streamFlags);
#else
        m_callbacks._demux._handleAllPes, getSession(), pes);
#endif
}

void AbrBridgeCommon::handleStartOfData() {
    execCallback<CallbackInstance>("handleStartOfData", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._startOfContent, getSession());
}

void AbrBridgeCommon::handleStartOfChunk(const ABR_CHUNK_INFO* segmentInfo) {
    execCallback<CallbackInstance>("handleStartOfChunk", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._startOfChunk, getSession(), segmentInfo);
}

void AbrBridgeCommon::handleData(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags) {
    execCallback<CallbackInstance>("handleData", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
#ifdef ABR_USE_STREAM_FLAGS
        m_callbacks._handleData, getSession(), reinterpret_cast<const char *const>(ts), tsLength, streamFlags);
#else
        m_callbacks._handleData, getSession(), reinterpret_cast<const char *const>(ts), tsLength);
#endif
}

void AbrBridgeCommon::renderData(const ABR_RENDER_TYPE data) {
    execCallback<CallbackInstance>("renderData", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._renderData, getSession(), data);
}

void AbrBridgeCommon::handleEndOfChunk() {
    execCallback<CallbackInstance>("handleEndOfChunk", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._endOfChunk, getSession());
}

void AbrBridgeCommon::handleEndOfData() {
    execCallback<CallbackInstance>("handleEndOfData", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._endOfContent, getSession());
}

void AbrBridgeCommon::handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange) {
    execCallback<CallbackInstance>("handleStreamingReady", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleStreamingReady, getSession(), &chunkInfo, followingFlush, followingEcmPsiChange);
}

void AbrBridgeCommon::handleInitialContentUnavailable() {
    execCallback<CallbackInstance>("handleInitialContentUnavailable", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleInitialContentUnavailable, getSession());
}

void AbrBridgeCommon::handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
    execCallback<CallbackInstance>("handleDeliveryModeChangeCompleteNotification", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleDeliveryModeChangeCompleteNotification, getSession(), oldDeliveryMode, newDeliveryMode);
}

void AbrBridgeCommon::handleFlushCompleteNotification() {
    execCallback<CallbackInstance>("handleFlushCompleteNotification", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleFlushCompleteNotification, getSession());
}

bool AbrBridgeCommon::handleDelayStart(const ABR_CHUNK_INFO &chunkInfo) {
    execCallback<CallbackInstance>("handleDelayStart", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleDelayStart, getSession(), &chunkInfo);
    return m_callbacks._handleDelayStart != 0;
}

void AbrBridgeCommon::handleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {
    execCallback<CallbackInstance>("handleFlushChunkTokens", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._flushChunkTokens, getSession(), tokens, tokenCount);
}

int AbrBridgeCommon::preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                ABR_PREPROCESS_RESULT *const result)
{
    return execNonVoidCallback<CallbackInstance>("preProcessAsync", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._network._preProcessAsync, PREPROCESSING_NO_CALLBACK,
                                               getSession(),
                                               preProcessInfo,
                                               sourceData,
                                               intermediateBuffer,
                                               destinationBuffer,
                                               dataLength,
                                               result);
}

void AbrBridgeCommon::handleKeyUriChange(const char *const keyUri) {
    execCallback<CallbackInstance>("handleKeyUriChange", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._network._handleKeyUriChange, getSession(), LogCharPtrAsString(keyUri));
}

void AbrBridgeCommon::refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    execCallback<CallbackInstance>("refreshStreamsCallback", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._refreshStreams, getSession(), streams, noOfStreams);
}

ABR_LICENSE_ACQUISITION_STATUS AbrBridgeCommon::licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo) {
    return execNonVoidCallback<CallbackInstance>("licenseAcquisitionCallback", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._licenseAcquisition, ABR_LICENSE_ACQUISITION_NOT_NEEDED, getSession(), preProcessInfo, numberOfPreProcessInfo);
}

void AbrBridgeCommon::seekComplete(enum ABR_SEEK_BOUNDARY_CLIPPING const boundaryClipping, const DurationMs lastSeekPosition) {
    execCallback<CallbackInstance>("seekComplete", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._seekComplete, getSession(), boundaryClipping, static_cast<int>(lastSeekPosition));
}

void AbrBridgeCommon::handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) {
    execCallback<CallbackInstance>("handleStartOfAssetDownload", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._network._startOfAssetDownload, getSession(), &assetInfo);
}

void AbrBridgeCommon::handleEndOfAssetDownload() {
    execCallback<CallbackInstance>("handleEndOfAssetDownload", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._network._endOfAssetDownload, getSession());
}

void AbrBridgeCommon::refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs){
    execCallback<CallbackInstance>("refreshSubchannelsCallback", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._refreshSubchannels, getSession(), subchanCollection, subchanCollectionSize, static_cast<unsigned int>(chunkDurationMs));
}

void AbrBridgeCommon::handleReviewBufferExpiring(const DurationMs expiringInMs) {
    execCallback<CallbackInstance>("handleReviewBufferExpiring", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleReviewBufferExpiring, getSession(), static_cast<unsigned long>(expiringInMs));
}

RETRIEVAL_ERROR_ACTION AbrBridgeCommon::handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
    return execNonVoidCallback<CallbackInstance>("handleIndexingRetrievalError", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleIndexingRetrievalError, ABR_RETRIEVAL_ERROR_CALLBACK_UNSET, getSession(), abrStatus);
}

RETRIEVAL_ERROR_ACTION AbrBridgeCommon::handleContentRetrievalError(const ABR_STATUS abrStatus) {
    return execNonVoidCallback<CallbackInstance>("handleContentRetrievalError", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleContentRetrievalError, ABR_RETRIEVAL_ERROR_CALLBACK_UNSET, getSession(), abrStatus);
}

RETRIEVAL_ERROR_ACTION AbrBridgeCommon::handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) {
    return execNonVoidCallback<CallbackInstance>("handleContentRetrievalErrorEx", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleContentRetrievalErrorEx, ABR_RETRIEVAL_ERROR_CALLBACK_UNSET, getSession(), abrStatus, downloadStatusInfo);
}

RETRIEVAL_ERROR_ACTION AbrBridgeCommon::handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadPlaylistInfo) {
    return execNonVoidCallback<CallbackInstance>("handleIndexingRetrievalErrorEx", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleIndexingRetrievalErrorEx, ABR_RETRIEVAL_ERROR_CALLBACK_UNSET, getSession(), abrStatus, downloadPlaylistInfo);
}

void AbrBridgeCommon::handleAssetDetailChange(ABR_ASSET_INFO assetInfo) {
    execCallback<CallbackInstance>("handleAssetDetailChange", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._network._handleAssetDetailChange, getSession(), &assetInfo);
}

bool AbrBridgeCommon::getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) {
    lastDisplayPts = execNonVoidCallback<NullCallbackInstance>("getLastDisplayPts", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._getLastDisplayPts, ABR_PTS_90_KHZ_UNDEFINED, getSession());
    return (m_callbacks._getLastDisplayPts != 0);
}

ABR_PERIOD_TRANSITION_OPTION AbrBridgeCommon::handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId) {
    ABR_PERIOD_TRANSITION_INFO lPeriodTransitionInfo = {
        reinterpret_cast<unsigned char*>(const_cast<char*>(previousPeriodId.c_str())),
        static_cast<unsigned int>(previousPeriodId.length()),
        reinterpret_cast<unsigned char*>(const_cast<char*>(periodId.c_str())),
        static_cast<unsigned int>(periodId.length()),
        streamType,
        ABR_PERIOD_TRANSITION_CONTINUE // Default if callback is not set.
    };

    if (!periodId.empty()) {
        execCallback<CallbackInstance>("handlePeriodTransition", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
                                       m_callbacks._handlePeriodTransition, getSession(), &lPeriodTransitionInfo);
    }
    return static_cast<ABR_PERIOD_TRANSITION_OPTION>(lPeriodTransitionInfo._periodHandling);
}

void AbrBridgeCommon::handleSegmentUriDetails(const ABR_URI_LIST* uriList) {
    execCallback<CallbackInstance>("handleSegmentUriDetails", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
        m_callbacks._handleSegmentUriDetails, getSession(), uriList);
}
} // namespace abr // LCOV_EXCL_BR_LINE
