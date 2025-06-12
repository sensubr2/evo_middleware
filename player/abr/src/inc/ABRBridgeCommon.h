/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ABRBRIDGECOMMON_H
#define ABRBRIDGECOMMON_H

#include "ABR.h"
#include "ABRBridgeBase.h"
#include "ConsumerCallback.h"
#include "SystemCounter.h"
#include "PreprocessInfo.h"
#include "SessionLogGuard.h"

namespace abr {
    /**
     * Provides a bridge between C++ callbacks and ABR C callback interface.
     * Every callback gets logged with its parameters.
     * Does not implement HTTP callbacks.
     */
    class AbrBridgeCommon :
        public AbrBridgeBase,
        public ReceiverCallback,
        public SystemCounterCallback,
        public DelivererCallback,
        public PreprocessorCallback
    {
    public:
        virtual ~AbrBridgeCommon() {}

        // AbrBridgeBase

        /// @see {AbrBridgeBase::getSessionConfig}
        virtual const ABR_SESSION_CONFIG * const getSessionConfig() const;

        /// @see {AbrBridgeBase::SetUserData}
        virtual void setUserData(ABR_USER_DATA userData);

        /// @see {AbrBridgeBase::getUserData}
        virtual ABR_USER_DATA getUserData() const;

        /// @see {AbrBridgeBase::getRequestedPrivateHeaders}
        virtual porting::shared_ptr<porting::vector<porting::string> > getRequestedPrivateHeaders() const;

        /// @see {AbrBridgeBase::handleDecoderStart}
        virtual void handleDecoderStart();

        /// @see {AbrBridgeBase::handleDecoderUnderflow}
        virtual void handleDecoderUnderflow();

        // ConsumerStatusCallback

        /// @see {ConsumerStatusCallback::handleStatusNotification}
        virtual void handleStatusNotification(const ABR_STATUS status);

        /// @see {ConsumerStatusCallback::handleStatistics}
        virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback);

        /// @see {ConsumerStatusCallback::checkUrlProximity}
        virtual int checkUrlProximity(const char *url, int *localThreshold);

        /// @see {ConsumerStatusCallback::handleProximityChange}
        virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity);

        /// @see {ConsumerStatusCallback::selectionStateChangeNotification}
        virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState);

        // DemuxDelivererCallback

        /// @see {DemuxDelivererCallback::handleAudio}
        virtual void handleAudio(const ABR_PES *const pes, const unsigned int streamFlags);

        /// @see {DemuxDelivererCallback::handleDemuxDataAvailable}
        virtual void handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);

        /// @see {DemuxDelivererCallback::handleH264Video}
        virtual void handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount);

        /// @see {DemuxDelivererCallback::handleTick}
        virtual void handleTick(const ABR_PTS_90_KHZ tick);

        /// @see {DemuxDelivererCallback::handleAllPes}
        virtual void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags);
        // DelivererCallback

        /// @see {DelivererCallback::handleStartOfData}
        virtual void handleStartOfData();

        /// @see {DelivererCallback::handleStartOfChunk}
        virtual void handleStartOfChunk(const ABR_CHUNK_INFO* segmentInfo);

        /// @see {DelivererCallback::handleData}
        virtual void handleData(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags);

        /// @see {DelivererCallback::renderData}
        virtual void renderData(const ABR_RENDER_TYPE data);

        /// @see {DelivererCallback::handleEndOfChunk}
        virtual void handleEndOfChunk();

        /// @see {DelivererCallback::handleEndOfData}
        virtual void handleEndOfData();

        /// @see {DelivererCallback::handleStreamingReady}
        virtual void handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange);

        /// @see {DelivererCallback::handleInitialContentUnavailable}
        virtual void handleInitialContentUnavailable();

        /// @see {DelivererCallback::handleDeliveryModeChangeCompleteNotification}
        virtual void handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode);

        /// @see {DelivererCallback::handleFlushCompleteNotification}
        virtual void handleFlushCompleteNotification();

        /// @see {DelivererCallback::handleDelayStart}
        virtual bool handleDelayStart(const ABR_CHUNK_INFO &chunkInfo);
        
        /// @see {DelivererCallback::handleFlushChunkTokens}
        virtual void handleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);

        // PreprocessorCallback
        
        /// @see {PreprocessorCallback::preProcessAsync}
        virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                ABR_PREPROCESS_RESULT *const result);

        /// @see {PreprocessorCallback::handleKeyUriChange}
        virtual void handleKeyUriChange(const char *const keyUri);

        /// @see {PreprocessorCallback::refreshStreamsCallback}
        virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams);

        /// @see {PreprocessorCallback::licenseAcquisition}
        virtual ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo);

        // ReceiverCallback

        /// @see {ReceiverCallback::handleStartOfAssetDownload}
        virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo);

        /// @see {ReceiverCallback::handleEndOfAssetDownload}
        virtual void handleEndOfAssetDownload();

        /// @see {ReceiverCallback::refreshSubchannelsCallback}
        virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs);

        /// @see {ReceiverCallback::handleReviewBufferExpiring}
        virtual void handleReviewBufferExpiring(const DurationMs expiringInMs);

        /// @see {ReceiverCallback::handleIndexingRetrievalError}
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus);

        /// @see {ReceiverCallback::handleContentRetrievalError}
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus);

        /// @see {ReceiverCallback::handleContentRetrievalErrorEx}
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo);

        /// @see {ReceiverCallback::handleIndexingRetrievalErrorEx}
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadPlaylistInfo);

        /// @see {ReceiverCallback::handleAssetDetailChange}
        virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo);

        /// @see {ReceiverCallback::handlePeriodTransition}
        virtual ABR_PERIOD_TRANSITION_OPTION handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId);

        /// @see {ReceiverCallback::handleSegmentUriDetails}
        virtual void handleSegmentUriDetails(const ABR_URI_LIST* uriList);

        // SystemCounterCallback

        /// @see {SystemCounterCallback::getLastDisplayPts}
        bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts);

        /// @see {PreprocessorCallback::seekComplete}
        virtual void seekComplete(enum ABR_SEEK_BOUNDARY_CLIPPING const boundaryClipping, const DurationMs lastSeekPosition);

    protected:
        AbrBridgeCommon(const ABR_CALLBACKS &callbacks,
                        const ABR_SESSION_CONFIG &config,
                        SessionLogGuard& logGuard);

        /// The system counter instance - used in the base class for timeouts on callbacks.
        mutable SystemCounter m_systemCounter;

        /// The default tolerance for callbacks to return in before complaining.
        static const int m_defaultCallbackReturnTimeExpectation;

        /// Session configuration parameters
        ABR_SESSION_CONFIG m_sessionConfig;

        /// The callbacks configured for this session.
        ABR_CALLBACKS m_callbacks;

        /// The user data associated to this session.
        ABR_USER_DATA m_userData;

        /// The user requested private headers associated to this session.
        porting::shared_ptr<porting::vector<porting::string> > m_requestedPrivateHeaders;
    };
} // namespace abr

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

#ifdef ABR_ENABLE_LOGGING

/**
 * Unlike other functions here, this is a direct override of the template, not a specialisation
 * Using the template specialisation form failed to work correctly for unknown reasons
 * Some recommendations online to avoid function template specialisation
 */
inline abr::porting::string paramToStr(ABR_STATUS v) {
    switch (v) {
        case (ABR_STATUS_NOT_A_PROBLEM) : return abr::porting::string("ABR_STATUS_NOT_A_PROBLEM") ; break;
        case (ABR_STATUS_BANDWIDTH_TOO_LOW) : return abr::porting::string("ABR_STATUS_BANDWIDTH_TOO_LOW") ; break;
        case (ABR_STATUS_BANDWIDTH_OK) : return abr::porting::string("ABR_STATUS_BANDWIDTH_OK") ; break;
        case (ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT) : return abr::porting::string("ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT") ; break;
        case (ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION) : return abr::porting::string("ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION") ; break;
        case (ABR_STATUS_POINTER_NOT_FOUND) : return abr::porting::string("ABR_STATUS_POINTER_NOT_FOUND") ; break;
        case (ABR_STATUS_MALFORMED_URI) : return abr::porting::string("ABR_STATUS_MALFORMED_URI") ; break;
        case (ABR_STATUS_BUFFER_IS_EMPTY) : return abr::porting::string("ABR_STATUS_BUFFER_IS_EMPTY") ; break;
        case (ABR_STATUS_BUFFER_HAS_DATA) : return abr::porting::string("ABR_STATUS_BUFFER_HAS_DATA") ; break;
        case (ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE) : return abr::porting::string("ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE") ; break;
        case (ABR_STATUS_CONTENT_NOT_DECRYPTED) : return abr::porting::string("ABR_STATUS_CONTENT_NOT_DECRYPTED") ; break;
        case (ABR_STATUS_BANDWIDTH_STARVATION) : return abr::porting::string("ABR_STATUS_BANDWIDTH_STARVATION") ; break;
        case (ABR_STATUS_POINTER_FILE_CORRUPT) : return abr::porting::string("ABR_STATUS_POINTER_FILE_CORRUPT") ; break;
        case (ABR_STATUS_DOWNLOAD_COMPLETE) : return abr::porting::string("ABR_STATUS_DOWNLOAD_COMPLETE") ; break;
        case (ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST) : return abr::porting::string("ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST") ; break;
        case (ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT) : return abr::porting::string("ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT") ; break;
        case (ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT) : return abr::porting::string("ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT") ; break;
        case (ABR_STATUS_OBJECT_NOT_AVAILABLE) : return abr::porting::string("ABR_STATUS_OBJECT_NOT_AVAILABLE") ; break;
        case (ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE) : return abr::porting::string("ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE") ; break;
        case (ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED) : return abr::porting::string("ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED") ; break;
        case (ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED) : return abr::porting::string("ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED") ; break;
        case (ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED) : return abr::porting::string("ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED") ; break;
        case (ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED) : return abr::porting::string("ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED") ; break;
        case (ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT) : return abr::porting::string("ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT") ; break;
        case (ABR_STATUS_EVENT_EXPIRED) : return abr::porting::string("ABR_STATUS_EVENT_EXPIRED") ; break;
        case (ABR_STATUS_UNSUPPORTED_SEEK_OPERATION) : return abr::porting::string("ABR_STATUS_UNSUPPORTED_SEEK_OPERATION") ; break;
        case (ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY) : return abr::porting::string("ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY") ; break;
        case (ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA) : return abr::porting::string("ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA") ; break;
        default: return abr::porting::string("(ABR_STATUS)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_HTTP_API_TYPE>(ABR_HTTP_API_TYPE v) {
    switch (v) {
        case (ABR_HTTP_SYNC_TYPE) : return abr::porting::string("ABR_HTTP_SYNC_TYPE") ; break;
        case (ABR_HTTP_ASYNC_TYPE) : return abr::porting::string("ABR_HTTP_ASYNC_TYPE") ; break;
        default: return abr::porting::string("(ABR_HTTP_API_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_SESSION_TYPE>(ABR_SESSION_TYPE v) {
    switch (v) {
        case (ABR_SESSION_TYPE_PLAYBACK) : return abr::porting::string("ABR_SESSION_TYPE_PLAYBACK"); break;
        case (ABR_SESSION_TYPE_DOWNLOAD) : return abr::porting::string("ABR_SESSION_TYPE_DOWNLOAD"); break;
        case (ABR_SESSION_TYPE_NRTRECORDING) : return abr::porting::string("ABR_SESSION_TYPE_NRTRECORDING"); break;
        default: return abr::porting::string("(ABR_SESSION_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_DELIVERY_MODE>(ABR_DELIVERY_MODE v) {
    switch (v) {
        case (ABR_DELIVERY_MODE_NOT_DELIVERING) : return abr::porting::string("ABR_DELIVERY_MODE_NOT_DELIVERING") ; break;
        case (ABR_DELIVERY_MODE_PAUSED) : return abr::porting::string("ABR_DELIVERY_MODE_PAUSED") ; break;
        case (ABR_DELIVERY_MODE_DELIVERING) : return abr::porting::string("ABR_DELIVERY_MODE_DELIVERING") ; break;
        default: return abr::porting::string("(ABR_DELIVERY_MODE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_PERSIST_FULL_MANIFEST_RETURNS>(ABR_PERSIST_FULL_MANIFEST_RETURNS v) {
    switch (v) {
        case (ABR_PERSIST_FULL_MANIFEST_FAILED) : return abr::porting::string("ABR_PERSIST_FULL_MANIFEST_FAILED") ; break;
        case (ABR_PERSIST_FULL_MANIFEST_SUCCESS) : return abr::porting::string("ABR_PERSIST_FULL_MANIFEST_SUCCESS") ; break;
        default: return abr::porting::string("(ABR_PERSIST_FULL_MANIFEST_RETURNS)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_PERSIST_FULL_SEGMENT_RETURNS>(ABR_PERSIST_FULL_SEGMENT_RETURNS v) {
    switch (v) {
        case (ABR_PERSIST_FULL_SEGMENT_FAILED) : return abr::porting::string("ABR_PERSIST_FULL_SEGMENT_FAILED") ; break;
        case (ABR_PERSIST_FULL_SEGMENT_SUCCESS) : return abr::porting::string("ABR_PERSIST_FULL_SEGMENT_SUCCESS") ; break;
        default: return abr::porting::string("(ABR_PERSIST_FULL_SEGMENT_RETURNS)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_HANDLE_PROXIMITY_CHANGE_RETURNS>(ABR_HANDLE_PROXIMITY_CHANGE_RETURNS v) {
    switch (v) {
        case (ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK) : return abr::porting::string("ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK") ; break;
        case (ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK) : return abr::porting::string("ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK") ; break;
        default: return abr::porting::string("(ABR_HANDLE_PROXIMITY_CHANGE_RETURNS)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_PROTOCOL_TYPE>(ABR_PROTOCOL_TYPE v) {
    switch (v) {
        case (ABR_PROTOCOL_TYPE_NDS) : return abr::porting::string("ABR_PROTOCOL_TYPE_NDS") ; break;
        case (ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) : return abr::porting::string("ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING") ; break;
        case (ABR_PROTOCOL_TYPE_HLS) : return abr::porting::string("ABR_PROTOCOL_TYPE_HLS") ; break;
        case (ABR_PROTOCOL_TYPE_DASH) : return abr::porting::string("ABR_PROTOCOL_TYPE_DASH") ; break;
        default: return abr::porting::string("(ABR_PROTOCOL_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_POSITION_TYPE>(ABR_POSITION_TYPE v) {
    switch (v) {
        case (ABR_POSITION_START_POINT) : return abr::porting::string("ABR_POSITION_START_POINT") ; break;
        case (ABR_POSITION_END_POINT) : return abr::porting::string("ABR_POSITION_END_POINT") ; break;
        case (ABR_POSITION_RELATIVE) : return abr::porting::string("ABR_POSITION_RELATIVE") ; break;
        case (ABR_POSITION_REVIEW_BUFFER_START) : return abr::porting::string("ABR_POSITION_REVIEW_BUFFER_START") ; break;
        case (ABR_POSITION_RESTART) : return abr::porting::string("ABR_POSITION_RESTART") ; break;
        case (ABR_POSITION_EPOCH) : return abr::porting::string("ABR_POSITION_EPOCH") ; break;
        default: return abr::porting::string("(ABR_POSITION_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_SEEK_BOUNDARY_CLIPPING>(ABR_SEEK_BOUNDARY_CLIPPING v) {
    switch (v) {
        case (ABR_SEEK_NOT_CLIPPED) : return abr::porting::string("ABR_SEEK_NOT_CLIPPED") ; break;
        case (ABR_SEEK_CLIPPED_START) : return abr::porting::string("ABR_SEEK_CLIPPED_START") ; break;
        case (ABR_SEEK_CLIPPED_END) : return abr::porting::string("ABR_SEEK_CLIPPED_END") ; break;
        case (ABR_SEEK_TIMEOUT): return abr::porting::string("ABR_SEEK_TIMEOUT"); break;
        case (ABR_SEEK_FAILED): return abr::porting::string("ABR_SEEK_FAILED"); break;
        default: return abr::porting::string("(ABR_SEEK_BOUNDARY_CLIPPING)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_TRICK_MODE_TYPE>(ABR_TRICK_MODE_TYPE v) {
    switch (v) {
        case (ABR_TRICK_MODE_TYPE_NONE) : return abr::porting::string("ABR_TRICK_MODE_TYPE_NONE") ; break;
        case (ABR_TRICK_MODE_TYPE_SMOOTH) : return abr::porting::string("ABR_TRICK_MODE_TYPE_SMOOTH") ; break;
        case (ABR_TRICK_MODE_TYPE_IFRAME) : return abr::porting::string("ABR_TRICK_MODE_TYPE_IFRAME") ; break;
        default: return abr::porting::string("(ABR_TRICK_MODE_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_SET_TRICK_SPEED_RESULT>(ABR_SET_TRICK_SPEED_RESULT v) {
    switch (v) {
        case (ABR_SET_TRICK_SPEED_OK) : return abr::porting::string("ABR_SET_TRICK_SPEED_OK") ; break;
        case (ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION) : return abr::porting::string("ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION") ; break;
        default: return abr::porting::string("(ABR_SET_TRICK_SPEED_RESULT)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_SERIALISE_SESSION_RETURNS>(ABR_SERIALISE_SESSION_RETURNS v) {
    switch (v) {
        case (ABR_SERIALISE_SESSION_SUCCESS) : return abr::porting::string("ABR_SERIALISE_SESSION_SUCCESS") ; break;
        case (ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE) : return abr::porting::string("ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE") ; break;
        case (ABR_SERIALISE_SESSION_FAILED) : return abr::porting::string("ABR_SERIALISE_SESSION_FAILED") ; break;
        case (ABR_SERIALISE_SESSION_INCORRECT_SESSION_TYPE) : return abr::porting::string("ABR_SERIALISE_SESSION_INCORRECT_SESSION_TYPE") ; break;
        default: return abr::porting::string("(ABR_SERIALISE_SESSION_RETURNS)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_STREAM_TYPE>(ABR_STREAM_TYPE v) {
    switch (v) {
    case (ABR_STREAM_VIDEO): return abr::porting::string("ABR_STREAM_VIDEO"); break;
    case (ABR_STREAM_AUDIO): return abr::porting::string("ABR_STREAM_AUDIO"); break;
    case (ABR_STREAM_SUBTITLE): return abr::porting::string("ABR_STREAM_SUBTITLE"); break;
    default: return abr::porting::string("(ABR_STREAM_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_ENCRYPTION_FLAGS>(ABR_ENCRYPTION_FLAGS t) {
    return abr::EncryptionFlags::toString(t);
}

template<>
inline abr::porting::string paramToStr<ABR_PREPROCESS_INFO>(ABR_PREPROCESS_INFO pi) {
    return 
        abr::porting::string("{") +
#ifdef ABR_INTERNAL_DRM_HANDLING
            "ecmPolarity=" + paramToStr(static_cast<int>(pi.ecmPolarity)) + ", "
#endif
            "sectionInfoFlag=" + paramToStr(static_cast<ABR_ENCRYPTION_FLAGS>(pi.sectionInfoFlag)) + ", "
            "streamId=" + paramToStr(pi.streamId) + "}";
}

template<>
inline abr::porting::string paramToStr<ABR_PREPROCESS_INFO const *>(const ABR_PREPROCESS_INFO * t) {
    return ParamToStrDereference(t);
}

template<>
inline abr::porting::string paramToStr<ABR_SESSION_CONFIG::FlushCapability>(ABR_SESSION_CONFIG::FlushCapability v) {
    switch (v) {
    case (ABR_SESSION_CONFIG::FlushAllMedia) : return abr::porting::string("FlushAllMedia") ; break;
    case (ABR_SESSION_CONFIG::FlushPerMedia) : return abr::porting::string("FlushPerMedia") ; break;
    case (ABR_SESSION_CONFIG::FlushPartialMedia) : return abr::porting::string("FlushPartialMedia") ; break;
    default: return abr::porting::string("(ABR_SESSION_CONFIG::FlushCapability)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_CHUNK_TOKEN_ENTRY const *>(const ABR_CHUNK_TOKEN_ENTRY* te) {
    return 
        abr::porting::string("{") +
            "value=" + paramToStr(static_cast<ABR_ENCRYPTION_FLAGS>(te->value)) + ", "
            "flushResult=" + paramToStr(static_cast<int>(te->flushResult)) + "}";
}

template<>
inline abr::porting::string paramToStr<ABR_STRATEGY_TYPE>(ABR_STRATEGY_TYPE v) {
    switch (v) {
    case (ABR_STRATEGY_DEFAULT_ADAPTIVE) : return abr::porting::string("ABR_STRATEGY_DEFAULT_ADAPTIVE") ; break;
    case (ABR_STRATEGY_COOPERATIVE) : return abr::porting::string("ABR_STRATEGY_COOPERATIVE") ; break;
    case (ABR_STRATEGY_SELFISH) : return abr::porting::string("ABR_STRATEGY_SELFISH") ; break;
    default: return abr::porting::string("(ABR_STRATEGY_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_LICENSE_ACQUISITION_STATUS>(ABR_LICENSE_ACQUISITION_STATUS v) {
    switch (v) {
    case (ABR_LICENSE_ACQUISITION_NOT_NEEDED): return abr::porting::string("ABR_LICENSE_ACQUISITION_NOT_NEEDED"); break;
    case (ABR_LICENSE_ACQUISITION_WAIT): return abr::porting::string("ABR_LICENSE_ACQUISITION_WAIT"); break;
    default: return abr::porting::string("(ABR_LICENSE_ACQUISITION_STATUS)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_LICENSE_ACQUISITION_RESULT>(ABR_LICENSE_ACQUISITION_RESULT v) {
    switch (v) {
    case (ABR_LICENSE_ACQUISITION_SUCCESSFUL): return abr::porting::string("ABR_LICENSE_ACQUISITION_SUCCESSFUL"); break;
    case (ABR_LICENSE_ACQUISITION_FAILED): return abr::porting::string("ABR_LICENSE_ACQUISITION_FAILED"); break;
    default: return abr::porting::string("(ABR_LICENSE_ACQUISITION_RESULT)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_ASSET_TYPE>(ABR_ASSET_TYPE v) {
    switch (v) {
    case ABR_ASSET_TYPE_LIVE: return abr::porting::string("ABR_ASSET_TYPE_LIVE"); break;
    case ABR_ASSET_TYPE_VOD: return abr::porting::string("ABR_ASSET_TYPE_VOD"); break;
    case ABR_ASSET_TYPE_GROWING_VOD: return abr::porting::string("ABR_ASSET_TYPE_GROWING_VOD"); break;
    default: return abr::porting::string("(ABR_ASSET_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_ASSET_INFO>(ABR_ASSET_INFO ai) {
    return
        abr::porting::string("ABR_ASSET_INFO {") +
        "assetType=" + paramToStr(ai._assetType) + ", "
        "assetDurationMs=" + paramToStr(ai._assetDurationMs) + ", "
        "trickModeAvailable=" + paramToStr(ai._trickModeAvailable) + "}";
}

template<>
inline abr::porting::string paramToStr<ABR_ASSET_INFO *>(ABR_ASSET_INFO * t) {
    return ParamToStrDereference(t);
}

template<>
inline abr::porting::string paramToStr<ABR_URI_REQUEST_TYPE>(ABR_URI_REQUEST_TYPE reqType) {
    switch (reqType) {
        case ABR_URI_RANGE_REQUEST: return abr::porting::string("ABR_URI_RANGE_REQUEST"); break;
        case ABR_URI_INDEX_LIST_REQUEST: return abr::porting::string("ABR_URI_INDEX_LIST_REQUEST"); break;
        default: return abr::porting::string("Unknown"); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_URI_REQUEST_INFO *>(ABR_URI_REQUEST_INFO * req) {
    return abr::porting::string("ABR_URI_REQUEST_INFO {") +
           "requestType=" + paramToStr(req->_requestType) +
           "{" + ((req->_requestType == ABR_URI_RANGE_REQUEST)?
            ("segmentStart=" + paramToStr(req->requestInfo._segmentRangeRequest._segmentStart) + " count=" + paramToStr(req->requestInfo._segmentRangeRequest._count)):
            ("segmentList=" + abr::porting::lexical_cast<abr::porting::string>(req->requestInfo._listRequest._segmentList) + " count=" + paramToStr(req->requestInfo._listRequest._segmentListCount))) + "}}";
}

#endif // ABR_ENABLE_LOGGING
#endif // ABRBRIDGECOMMON_H
