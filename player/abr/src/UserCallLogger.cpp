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
#include "EnableLogging.h"
#ifdef ABR_ENABLE_LOGGING

#include "AbrCommon.h"
#include "Casts.h"
#include "UserCallLogger.h"

const char *const UserCall::m_logPrefix = "Received call";
const char *const UserCallProd::m_logPrefix = "Received call";
const char *const FrequentUserCall::m_logPrefix = "Received call";
const char *const Callback::m_logPrefix = "Making callback";

void UserCall::doLog(abr::porting::string logMessage) const {
    LOG_MILESTONE(logMessage);
}

void UserCallProd::doLog(abr::porting::string logMessage) const {
    LOG_PROD_MILESTONE(logMessage);
}

void FrequentUserCall::doLog(abr::porting::string logMessage) const {
    LOG_LOW(logMessage);
}

void Callback::doLog(abr::porting::string logMessage) const {
    LOG_LOW(logMessage);
}

#ifdef ABR_ENABLE_LOGGING
template<>
abr::porting::string paramToStrArray<unsigned int, char **>(unsigned int n, char **v) {
    abr::porting::string ret("");

    for (unsigned int ctr = 0; ctr < n; ctr++) {
        ret += (abr::porting::string(v[ctr]) + abr::porting::string(":"));
    }

    return ret;
}

template<>
abr::porting::string paramToStr<ABR_CALLBACKS>(ABR_CALLBACKS v) {
    return
        abr::porting::string("abr_callbacks_t {") +
            "_startOfContent=" + paramToStr(abr::union_cast<void*>(v._startOfContent)) + ", "
            "_endOfContent=" + paramToStr(abr::union_cast<void*>(v._endOfContent)) + ", "
            "_startOfChunk=" + paramToStr(abr::union_cast<void*>(v._startOfChunk)) + ", "
            "_endOfChunk=" + paramToStr(abr::union_cast<void*>(v._endOfChunk)) + ", "
            "_handleData=" + paramToStr(abr::union_cast<void*>(v._handleData)) + ", "
            "_renderData=" + paramToStr(abr::union_cast<void*>(v._renderData)) + ", "
            "_statusCatcher=" + paramToStr(abr::union_cast<void*>(v._statusCatcher)) + ", "
            "_handleStatistics=" + paramToStr(abr::union_cast<void*>(v._handleStatistics)) + ", "
            "_handleStreamingReady=" + paramToStr(abr::union_cast<void*>(v._handleStreamingReady)) + ", "
            "_refreshSubchannels=" + paramToStr(abr::union_cast<void*>(v._refreshSubchannels)) + ", "
            "_getLastDisplayPts=" + paramToStr(abr::union_cast<void*>(v._getLastDisplayPts)) + ", "
            "_handleReviewBufferExpiring=" + paramToStr(abr::union_cast<void*>(v._handleReviewBufferExpiring)) + ", "
            "_handleInitialContentUnavailable=" + paramToStr(abr::union_cast<void*>(v._handleInitialContentUnavailable)) + ", "
            "_handleDeliveryModeChangeCompleteNotification=" + paramToStr(abr::union_cast<void*>(v._handleDeliveryModeChangeCompleteNotification)) + ", "
            "_handleFlushCompleteNotification=" + paramToStr(abr::union_cast<void*>(v._handleFlushCompleteNotification)) + ", "
            "_handleIndexingRetrievalError=" + paramToStr(abr::union_cast<void*>(v._handleIndexingRetrievalError)) + ", "
            "_handleContentRetrievalError=" + paramToStr(abr::union_cast<void*>(v._handleContentRetrievalError)) + ", "
            "_handleContentRetrievalErrorEx=" + paramToStr(abr::union_cast<void*>(v._handleContentRetrievalErrorEx)) + ", "
            "_handleIndexingRetrievalErrorEx=" + paramToStr(abr::union_cast<void*>(v._handleIndexingRetrievalErrorEx)) + ", "
            "_checkUrlProximity=" + paramToStr(abr::union_cast<void*>(v._checkUrlProximity)) + ", "
            "_handleProximityChange=" + paramToStr(abr::union_cast<void*>(v._handleProximityChange)) + ", "
            "_refreshStreams=" + paramToStr(abr::union_cast<void*>(v._refreshStreams)) + ", "
            "Demux { "
                "_handleReady=" + paramToStr(abr::union_cast<void*>(v._demux._handleReady)) + ", "
                "_handleTick=" + paramToStr(abr::union_cast<void*>(v._demux._handleTick)) + ", "
                "_handleAudioPes=" + paramToStr(abr::union_cast<void*>(v._demux._handleAudioPes)) + ", "
                "_handleH264Video=" + paramToStr(abr::union_cast<void*>(v._demux._handleH264Video)) + ", "
                "_handleAllPes=" + paramToStr(abr::union_cast<void*>(v._demux._handleAllPes)) + ", "
            "}, "
            "Network { "
                "_startOfAssetDownload=" + paramToStr(abr::union_cast<void*>(v._network._startOfAssetDownload)) + ", "
                "_endOfAssetDownload=" + paramToStr(abr::union_cast<void*>(v._network._endOfAssetDownload)) + ", "
                "_preProcessChunk=" + paramToStr(abr::union_cast<void*>(v._network._preProcessChunk)) + ", "
                "_preProcessAsync=" + paramToStr(abr::union_cast<void*>(v._network._preProcessAsync)) + ", "
                "_handleKeyUriChange=" + paramToStr(abr::union_cast<void*>(v._network._handleKeyUriChange)) + ", "
                "_handleAssetDetailChange=" + paramToStr(abr::union_cast<void*>(v._network._handleAssetDetailChange)) + ", "
            "}, "
            "Download { "
                "_persistFullManifest=" + paramToStr(abr::union_cast<void*>(v._download._persistFullManifest)) + ", "
                "_persistFullSegment=" + paramToStr(abr::union_cast<void*>(v._download._persistFullSegment)) + " "
            "}, "
            "_handleDelayStart=" + paramToStr(abr::union_cast<void*>(v._handleDelayStart)) + ", "
            "_flushChunkTokens=" + paramToStr(abr::union_cast<void*>(v._flushChunkTokens)) + ", "
            "_seekComplete=" + paramToStr(abr::union_cast<void*>(v._seekComplete)) + ", "
            "_licenseAcquisition=" + paramToStr(abr::union_cast<void*>(v._licenseAcquisition)) + ", "
           "_stateChangeNotification=" + paramToStr(abr::union_cast<void*>(v._stateChangeNotification)) + ", "
           "_handlePeriodTransition=" + paramToStr(abr::union_cast<void*>(v._handlePeriodTransition)) +
        "}";
}

template<>
abr::porting::string paramToStr<ABR_SESSION_CONFIG>(ABR_SESSION_CONFIG v) {
    return
        abr::porting::string("abr_session_config_t {") +
            "_protocolType=" + paramToStr(v._protocolType) + ", "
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
            "Decrypt { "
                "_blockSizeMax=" + paramToStr(v._decrypt._blockSizeMax) + ", "
                "_blockSizeMin=" + paramToStr(v._decrypt._blockSizeMin) + ", "
                "_blockSizeStep=" + paramToStr(v._decrypt._blockSizeStep) + ", "
                "_blockAddressAlignment=" + paramToStr(v._decrypt._blockAddressAlignment) + ", "
                "_destBuff=" + paramToStr(abr::union_cast<void*>(v._decrypt._destBuff)) + ", "
                "_destBuffLength=" + paramToStr(v._decrypt._destBuffLength) + ", "
                "_inPlace=" + paramToStr(v._decrypt._inPlace) + ", "
                "_drm_license_id=" + paramToStr(abr::union_cast<void*>(v._decrypt._drm_license_id)) + ", "
                "_drm_license_id_len=" + paramToStr(v._decrypt._drm_license_id_len) + ", "
                "_drm_decrypt_buffer=" + paramToStr(abr::union_cast<void*>(v._decrypt._drm_decrypt_buffer)) + ", "
                "_drm_decrypt_buffer_len=" + paramToStr(v._decrypt._drm_decrypt_buffer_len) + ", "
                "_drm_decrypt_video_buffer_len=" + paramToStr(v._decrypt._drm_decrypt_video_buffer_len) + ", "
            "}, "
            "_systemBuffer=" + paramToStr(v._systemBuffer) + ", "
            "_systemBufferLength=" + paramToStr(v._systemBufferLength) + ", "
            "_strategyType=" + paramToStr(v._strategyType) + ", "
            "_maxConsecutiveRedirections=" + paramToStr(v._maxConsecutiveRedirections) + ", "
            "_metadataParsingControl=" + paramToStr(v._metadataParsingControl) + ", "
            "_defaultSegmentDurationMs=" + paramToStr(v._defaultSegmentDurationMs) + ", "
            "_maximumAudioMemoryPoolSize=" + paramToStr(v._maximumAudioMemoryPoolSize) + ", "
            "_maximumSubtitleMemoryPoolSize=" + paramToStr(v._maximumSubtitleMemoryPoolSize) + ", "
            "_cappedBufferLevelMs=" + paramToStr(v._cappedBufferLevelMs) + ", "
            "_flushCapabilities=" + paramToStr(v._flushCapabilities) + ", "
            "_cappedIframeToDeliver=" + paramToStr(v._cappedIframeToDeliver) + ", "
            "_onChangeStatsReportPeriod=" + paramToStr(v._onChangeStatsReportPeriod) + ", "
            "_maximumDownloadManifestSize=" + paramToStr(v._maximumDownloadManifestSize) + ", "
            "_numberOfAdditionalPrivateHeaders=" + paramToStr(v._numberOfAdditionalPrivateHeaders) + ", "
            "_additionalPrivateHeaders=" + paramToStrArray(v._numberOfAdditionalPrivateHeaders, v._additionalPrivateHeaders) + ", "
            "_minimumGapBetweenRateUpdatesMs=" + paramToStr(v._minimumGapBetweenRateUpdatesMs) + ", "
            "_numConsecutiveLowBitratesToClearAvgBitrate=" + paramToStr(v._numConsecutiveLowBitratesToClearAvgBitrate) + ", "
            "_behaviourWithoutObservedThroughput=" + paramToStr(v._behaviourWithoutObservedThroughput) + ", "
            "_abrDashTrickModeType=" + paramToStr(v._abrDashTrickModeType) + ", "
            "_allowStartDownloadFromLatestSegmentInManifest=" + paramToStr(v._allowStartDownloadFromLatestSegmentInManifest) + ", "
            "_suggestedPresentationDelayInMs=" + paramToStr(v._suggestedPresentationDelayInMs) + ", "
            "_assetTypeHint=" + paramToStr(v._assetTypeHint) + ", "
            "_payloadThresholdPercentage=" + paramToStr(v._payloadThresholdPercentage) + ", "
            "_maximumPresentationDelayInMs=" + paramToStr(v._maximumPresentationDelayInMs) + ", "
            "Selection { "
                "_tune {"
                    "_lowerBoundBps=" + paramToStr(v._selection._tune._lowerBoundBps) + ", "
                    "_minContentBufferedMs=" + paramToStr(v._selection._tune._minContentBufferedMs) + ", "
                    "_targetDeadlineMs=" + paramToStr(v._selection._tune._targetDeadlineMs) + ", "
                "}, "
                "_seek {"
                    "_lowerBoundBps=" + paramToStr(v._selection._seek._lowerBoundBps) + ", "
                    "_minContentBufferedMs=" + paramToStr(v._selection._seek._minContentBufferedMs) + ", "
                    "_targetDeadlineMs=" + paramToStr(v._selection._seek._targetDeadlineMs) + ", "
                "}, "
                "_underflow {"
                    "_lowerBoundBps=" + paramToStr(v._selection._underflow._lowerBoundBps) + ", "
                    "_minContentBufferedMs=" + paramToStr(v._selection._underflow._minContentBufferedMs) + ", "
                    "_targetDeadlineMs=" + paramToStr(v._selection._underflow._targetDeadlineMs) + ", "
                "}, "
                "TransitionPoints { "
                    "_fillToLookaheadMs=" + paramToStr(v._selection._transitionPoints._fillToLookaheadMs) + ", "
                    "_lookaheadToFillMs=" + paramToStr(v._selection._transitionPoints._lookaheadToFillMs) + ", "
                    "_maximumBufferMs=" + paramToStr(v._selection._transitionPoints._maxBufferMs) + ", "
                "}, "
            "}, "
        "}";
}

template<>
abr::porting::string paramToStr<ABR_CONFIG_QUIRKS>(ABR_CONFIG_QUIRKS v) {
    return abr::porting::string("abr_session_config_t -> quirks {") +
        "_quirkDashInitialAudioSelectionSnapThresholdMs " = paramToStr(v._quirkDashInitialAudioSelectionSnapThresholdMs) + ", "
        "_quirkDashInitialAudioSelectionSnapThresholdPct " = paramToStr(v._quirkDashInitialAudioSelectionSnapThresholdPct) + ", "
        "_dashOotMpdReloadThresholdMs=" + paramToStr(v._dashMpdOotReloadBufLowThresholdInMs) + ", "
        "_dashOotMpdReloadThresholdMsPct=" + paramToStr(v._dashMpdOotReloadBufLowThresholdInSegDurPercent) + ", "
        "}";
}

template<>
abr::porting::string paramToStr<ABR_SEEK_BOUNDARY_CLIPPING *>(ABR_SEEK_BOUNDARY_CLIPPING *v) {
    return ParamToStrDereference(v);
}
#endif

namespace detail {
    
    abr::porting::string quoteString(const abr::porting::string& str) {
        const abr::porting::string quote("\"");
        abr::porting::string output;
        output.reserve(str.size() + 2);
        output += quote;
        output += str;
        output += quote;
        return output;
    }
    abr::porting::string quoteString(const char* str) {
        const abr::porting::string quote("\"");
        abr::porting::string output;
        output += quote;
        output += str;
        output += quote;
        return output;
    }

}

/**
 * Represent a 64-bit integer type as a hex string.
 * @param v The pointer value to display as a string.
 * @return String representation of v.
 */
abr::porting::string detail::printAsHex(const abr::porting::uint64_t& v) {
    char buf[33] = { 0 };
    buf[0] = '0';
    buf[1] = 'x';

#ifdef IS_BIG_ENDIAN
    const unsigned char *vPtr = reinterpret_cast<const unsigned char *>(&v);
#else
    const unsigned char *vPtr = reinterpret_cast<const unsigned char *>(&v) + sizeof(v) -1;
#endif

    const char *hexChars = "0123456789abcdef";
    for (size_t count = 0; count < sizeof(v); ++count) {
        buf[count * 2 + 2 /* 0x */] = hexChars[(*vPtr) >> 4];
        buf[count * 2 + 3 /* 0x + upper nibble */] = hexChars[(*vPtr) & 0xF];
#ifdef IS_BIG_ENDIAN
        ++vPtr;
#else
        --vPtr;
#endif

    }

    return abr::porting::string(buf);
}


#endif // ifdef ABR_ENABLE_LOGGING
