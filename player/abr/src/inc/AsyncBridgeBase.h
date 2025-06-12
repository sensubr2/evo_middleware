/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCBRIDGEBASE_H
#define ASYNCBRIDGEBASE_H


#include "ABRBridgeCommon.h"
#include "HttpAsyncDownloadCallback.h"

#include "ITransferHandler.h"

#include "DeliveryMode.h"
#include "AsyncBridgeCallback.h"
#include "TrickModeConfiguration.h"

#include "BufferDeliverer.h"

namespace abr {

    class ContentReceiver;

    struct ChangeDeliveryState {
        virtual ~ChangeDeliveryState() {}

        virtual void operator()(const ABR_DELIVERY_MODE newDeliveryMode, bool enableDecoderClock, const bool synchronous) = 0;
    };

    struct DecoderClockController {
        virtual ~DecoderClockController() {}
        virtual void operator()(SystemCounter&, bool) = 0;
    };

    /// Basic interface for ContentReceiver to connect with rest of world

    /// @TODO_TechDebt: inherit from (subset of) AbrBridgeBase and allow use of ABR.h functions to construct

    class AsyncBridgeBase : public AbrBridgeCommon
                            , public AsyncBridgeCallbacks
                            , public HttpAsyncDownloadClient
                            , public ChunkSegmenterProvider
    {
    friend class AbrTest;
    public:
        /**
         * Ensure the configuration options are valid for use in the Async mode.
         * Note: We will not create the session if validation is failed
         * @param[in] callbacks The callbacks set up for this session
         * @param[in] config The configuration options for this session
         * @ return True if the session passed validation checks
         */
        static bool ValidateParams(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config);
        
        AsyncBridgeBase(const ABR_CALLBACKS &callbacks,const ABR_SESSION_CONFIG & config, SessionLogGuard& logGuard);
        ~AsyncBridgeBase();

        /////////////////////////////////////////////////////////////////////////////////

        size_t asyncHttpResponseReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode);

        void asyncHttpDataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);

        void asyncTransferComplete(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const ABR_ASYNC_RESULT reason);


        void asyncObjectDataFreed(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed);

        //////////////////////////////////////////////////////////////////////////


        /**
         * Selects channel for download/playback
         * @param uri Uri of master playlist to start downloading
         */
        void setSourceUri(const abr::porting::string& uri);

        /// @see {AsyncBridgeCallbacks::handleStartOfAssetDownload}
        virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) {
            AbrBridgeCommon::handleStartOfAssetDownload(assetInfo);
        }

        /// @see {AsyncBridgeCallbacks::handleEndOfAssetDownload}
        virtual void handleEndOfAssetDownload() {
            AbrBridgeCommon::handleEndOfAssetDownload();
        }

        /// @see {AsyncBridgeCallbacks::refreshSubchannelsCallback}
        virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {
            AbrBridgeCommon::refreshSubchannelsCallback(subchanCollection, subchanCollectionSize, chunkDurationMs);
        }

        /// @see {AsyncBridgeCallbacks::handleReviewBufferExpiring}
        virtual void handleReviewBufferExpiring(const DurationMs expiringInMs) {
            AbrBridgeCommon::handleReviewBufferExpiring(expiringInMs);
        }

        /// @see {AsyncBridgeCallbacks::handleIndexingRetrievalError}
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
            return AbrBridgeCommon::handleIndexingRetrievalError(abrStatus);
        }

        /// @see {AsyncBridgeCallbacks::handleContentRetrievalError}
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) {
            return AbrBridgeCommon::handleContentRetrievalError(abrStatus);
        }

        /// @see {AsyncBridgeCallbacks::handleContentRetrievalErrorEx}
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) {
            return AbrBridgeCommon::handleContentRetrievalErrorEx(abrStatus, downloadStatusInfo);
        }

        /// @see {AsyncBridgeCallbacks::handleIndexingRetrievalErrorEx}
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadedPlaylistInfo) {
            return AbrBridgeCommon::handleIndexingRetrievalErrorEx(abrStatus, downloadedPlaylistInfo);
        }

        /// @see {AsyncBridgeCallbacks::handleAssetDetailChange}
        virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo) {
            AbrBridgeCommon::handleAssetDetailChange(assetInfo);
        }

        /// @see {AsyncBridgeCallbacks::handlePeriodTransition}
        virtual ABR_PERIOD_TRANSITION_OPTION handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId) {
            return AbrBridgeCommon::handlePeriodTransition(streamType, previousPeriodId, periodId);
        }

        /// @see {AsyncBridgeCallbacks::handleSegmentUriDetails}
        virtual void handleSegmentUriDetails(const ABR_URI_LIST* uriList) {
            return AbrBridgeCommon::handleSegmentUriDetails(uriList);
        }

        /// @see {AsyncBridgeCallbacks::refreshStreamsCallback}
        virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams);

        /// @see {AsyncBridgeCallbacks::preProcessAsync}
        virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                    const unsigned char *const sourceData,
                                    unsigned char *const intermediateBuffer,
                                    unsigned char *const destinationBuffer,
                                    const unsigned long dataLength,
                                    ABR_PREPROCESS_RESULT *const result)
        {
            return AbrBridgeCommon::preProcessAsync(preProcessInfo, sourceData, intermediateBuffer, destinationBuffer, dataLength, result);
        }

        /// @see {AsyncBridgeCallbacks::handleKeyUriChange}
        virtual void handleKeyUriChange(const char *const keyUri) {
            AbrBridgeCommon::handleKeyUriChange(keyUri);
        }

        /// @see {AsyncBridgeCallbacks::licenseAcquisition}
        virtual ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo) {
            return AbrBridgeCommon::licenseAcquisition(preProcessInfo, numberOfPreProcessInfo);
        }

        /// @see {AsyncBridgeCallbacks::handleKeyUriChange}
        virtual void handleStatusNotification(const ABR_STATUS status) {
            AbrBridgeCommon::handleStatusNotification(status);
        }

        /// @see {AsyncBridgeCallbacks::handleKeyUriChange}
        virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
            AbrBridgeCommon::handleStatistics(feedback);
        }

        /// @see {AsyncBridgeCallbacks::handleKeyUriChange}
        virtual int checkUrlProximity(const char *url, int *localThreshold) {
            return AbrBridgeCommon::checkUrlProximity(url, localThreshold);
        }

        /// @see {AsyncBridgeCallbacks::handleKeyUriChange}
        virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
            return AbrBridgeCommon::handleProximityChange(oldProximity, newProximity);
        }

        virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {
            return AbrBridgeCommon::selectionStateChangeNotification(oldState, newState);
        }


        /// @see {AsyncBridgeCallbacks::goToIdleState}
        virtual void goToIdleState(bool seekable = true, bool usePendingSeek = true);

        /// @see {AsyncBridgeCallbacks::delivererIsUnpaced}
        virtual bool delivererIsUnpaced();

        /// @see {AsyncBridgeCallbacks::changeDeliveryMode}
        virtual void changeDeliveryMode(const ABR_DELIVERY_MODE newDeliveryMode);

        /// @see {AsyncBridgeCallbacks::seekComplete}
        virtual void seekComplete(enum ABR_SEEK_BOUNDARY_CLIPPING const boundaryClipping, const DurationMs lastSeekPosition) {
            AbrBridgeCommon::seekComplete(boundaryClipping, lastSeekPosition);
        }
    private:
        virtual int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) {
            return PREPROCESSING_NO_CALLBACK;
        }

    protected:

        /// @see {AbrBridgeBase::start}
        virtual void start();

        /// @see {AbrBridgeBase::stop}
        virtual void stop(const int stopMode);

        /// @see {AbrBridgeBase::pause}
        virtual void pause();

        /// @see {AbrBridgeBase::resume}
        virtual void resume();

        /// @see {AbrBridgeBase::setSource}
        virtual void setSource(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode);

        /// @see {AbrBridgeBase::setNextSource}
        virtual void setNextSource(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode, bool flushBuffer);

        /// @see {AbrBridgeBase::querySourceUri}
        virtual bool querySourceUri(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode);

        /// @see {AbrBridgeBase::seek}
        virtual void seek(const int seekPosition, const ABR_POSITION_TYPE positionMode);

        /// @see {AbrBridgeBase::getAttainedSeekPosition}
        virtual DurationMs getAttainedSeekPosition(ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping, const int timeLimit);

        /// @see {AbrBridgeBase::getIFrameDetails}
        void getIFrameDetails(ABR_URI_REQUEST_INFO* uriRequestInfo);

        /// @see {AbrBridgeBase::getCurrentPosition}
        virtual DurationMs getCurrentPosition(const ABR_POSITION_TYPE positionMode);

        /// @see {AbrBridgeBase::refreshSubchannels}
        virtual void refreshSubchannels();

        /// @see {AbrBridgeBase::refreshStreams}
        virtual void refreshStreams();

        /// @see {AbrBridgeBase::notifyPreProcessingComplete}
        virtual void notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result,
                                            const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                            const unsigned long resultantDataLength);

        /// @see {AbrBridgeBase::serialiseSession}
        virtual  ABR_SERIALISE_SESSION_RETURNS serialiseSession(char * buffer, int * bufferLength);

        /// @see {AbrBridgeBase::restoreSession}
        virtual ABR_SERIALISE_SESSION_RETURNS restoreSession(const char * buffer, const int * bufferLength);

        /// @see {AbrBridgeBase::setSeekBounds}
        virtual void setSeekBounds(const abr_uint64_t begin, const abr_uint64_t end);

        /// @see {AbrBridgeBase::seekToDate}
        virtual void seekToDate(const abr_uint64_t seekTime);

        /// @see {AbrBridgeBase::setTrickSpeed}
        virtual ABR_SET_TRICK_SPEED_RESULT setTrickSpeed(const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection);

        /// @see {AbrBridgeBase::notifyFlushChunkTokensExpired}
        virtual void notifyFlushChunkTokensExpired(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);


        virtual void notifyLicenseAcquisitionComplete(const ABR_LICENSE_ACQUISITION_RESULT result);

        ////////////////////////////////////////////////////////////////////////////////////////////////


        virtual SyncContext newContext();

        virtual SyncContext nullContext();

        virtual ChunkSegmenter &getSplitter();

        virtual void handleDecoderStart();

        virtual void handleDecoderUnderflow();

        virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface();
    private:
        // SECDEV-25273[HIP] Intermittent crash while destroying ProtocolCommon
        // Moving m_deliveryQueue to before content receiver(m_contentReceiver)
        // so it is constructed before and destroyed after the ContentReceiver object
        /// The delivery queue between the receiver and deliverer for this session.
        DeliveryQueue m_deliveryQueue;
        
    protected:

        /**
         * @brief m_deliveryMode
         */
        DeliveryMode m_deliveryMode;


        /**
         * @brief m_contentReceiver
         */
        porting::auto_ptr<ContentReceiver> m_contentReceiver;


        /**
         * @brief m_trickModeConfiguration
         */
        trick_mode::TrickModeConfiguration m_trickModeConfiguration;


        DeliveryPositionStorage m_deliveryPositionStorage;

        ////////////////////////////////////////////////////////////////////////////////////////////////

    private:

        /// @see {HttpAsyncDownloadClient::createAsyncHttpContentDownload}
        virtual ABR_HTTP_HANDLE createAsyncHttpContentDownload(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage);

        /// @see {HttpAsyncDownloadClient::destroyAsyncHttpContentDownload}
        virtual ABR_ASYNC_ACTION_RESULT destroyAsyncHttpContentDownload(ABR_HTTP_HANDLE downloadHandle);

        /// @see {HttpAsyncDownloadClient::issueAsyncHttpRequest}
        virtual ABR_ASYNC_ACTION_RESULT issueAsyncHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);

        /// @see {HttpAsyncDownloadClient::getResponseHeader}
        virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue);

        /// @see {HttpAsyncDownloadClient::updateAsyncDataReceived}
        virtual ABR_ASYNC_ACTION_RESULT updateAsyncDataReceived(ABR_HTTP_HANDLE handle);

        /// @see {HttpAsyncDownloadClient::cancelAsyncHttpRequest}
        virtual ABR_ASYNC_ACTION_RESULT cancelAsyncHttpRequest(ABR_HTTP_HANDLE handle);

        /// @see {HttpAsyncDownloadClient::freeAsyncMultipleObjectData}
        virtual ABR_ASYNC_ACTION_RESULT freeAsyncMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount);

    private:
        /**
         * A method called during construction to initialise the receiver depending on the session type.
         * @param[in] callbacks The library callbacks to use
         * @param[in] config A structure containing session configuration parameters. 
         */
        void initialiseReceiver(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config);

        /**
         * A method called during construction to initialise the deliverer, depending on the session type.
         * @param[in] callbacks The library callbacks to use
         * @param[in] config A structure containing the session configuration parameters
         */
        void initialiseDeliverer(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config);

        /**
         * Send the statistics publication when the bandwidth is restored
         */
        void requestStatisticsPublication();
    private:
        /// Factory for creating flush contexts
        SyncContextFactory m_flushContextFactory;

        /// The clock that will be used for pacing delivery.
        deliverer::DeliveryClock m_deliveryClock;

        /// The stream statistics publication point for this session.
        StreamStatistics m_streamStatistics;

        /// The bandwidth policy for this session.
        BandwidthPolicy m_bandwidthPolicy;

        /// The time you have to get the first chunk after a channel change, altered by setNewTuneTime. Negative values are not supported.
        /// If the value is ABR_CONFIG_PARAMETER_NOT_SET, use behaviour specified in m_behaviourWithoutObservedThroughput instead.
        DurationMs m_afterChangeTuneTimeMs;


        /// An auto pointer to the deliverer implementation.
        /// Ensure that deliverer is destroyed first so that the TS is released back to the receiver.
        porting::auto_ptr<abr::deliverer::BufferDeliverer> m_bufferDeliverer;

        porting::auto_ptr<ChangeDeliveryState> m_changeDeliveryState;
        porting::auto_ptr<DecoderClockController> m_decoderClockController;

        porting::auto_ptr<ChangeDeliveryState> getChangeDeliveryState();
        porting::auto_ptr<DecoderClockController> getDecoderClockController();
    };

}

#ifdef ABR_ENABLE_LOGGING

template<>
inline abr::porting::string paramToStr<MemoryPoolType>(MemoryPoolType t) {
    switch (t) {
    case VideoMemoryPool: return abr::porting::string("VideoMemoryPool"); break;
    case AudioMemoryPool: return abr::porting::string("AudioMemoryPool"); break;
    case SubtitleMemoryPool: return abr::porting::string("SubtitleMemoryPool"); break;
    default: return abr::porting::string("Unknown MemoryPool ") + abr::porting::lexical_cast<abr::porting::string>(t); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_ASYNC_ACTION_RESULT>(ABR_ASYNC_ACTION_RESULT t) {
    switch (t) {
    case ABR_ASYNC_ACTION_PENDING: return abr::porting::string("ABR_ASYNC_ACTION_PENDING"); break;
    case ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY: return abr::porting::string("ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY"); break;
    case ABR_ASYNC_ACTION_INVALID_HANDLE: return abr::porting::string("ABR_ASYNC_ACTION_INVALID_HANDLE"); break;
    default: return abr::porting::lexical_cast<abr::porting::string>(t); break;
    }
}

template<>
inline abr::porting::string paramToStr<OBJECT_TYPE>(OBJECT_TYPE t) {
    switch (t) {
    case MEMORY_POOL: return abr::porting::string("MEMORY_POOL"); break;
    case INTERMEDIATE_BUFFER: return abr::porting::string("INTERMEDIATE_BUFFER"); break;
    default: return abr::porting::lexical_cast<abr::porting::string>(t); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_ASYNC_TRANSFER_PROGRESS>(ABR_ASYNC_TRANSFER_PROGRESS t) {
    switch (t) {
    case ABR_ASYNC_PROGRESS_IO_PENDING: return abr::porting::string("ABR_ASYNC_PROGRESS_IO_PENDING"); break;
    case ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME: return abr::porting::string("ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME"); break;
    case ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE: return abr::porting::string("ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE"); break;
    default: return abr::porting::lexical_cast<abr::porting::string>(t); break;
    }
}

template<>
inline abr::porting::string paramToStr<ABR_HTTP_TRANSFER_PIECE>(ABR_HTTP_TRANSFER_PIECE t) {
    return 
        abr::porting::string("{") +
            "data=" + paramToStr(reinterpret_cast<void*>(t.data)) + ", "
            "dataByteCount=" + paramToStr(t.dataByteCount) + "}";
}

template<>
inline abr::porting::string paramToStr<ABR_HTTP_TRANSFER_PIECE*>(ABR_HTTP_TRANSFER_PIECE* t) {
    return ParamToStrDereference(t);
}

template<>
inline abr::porting::string paramToStr<const ABR_HTTP_TRANSFER_PIECE*>(const ABR_HTTP_TRANSFER_PIECE* t) {
    return ParamToStrDereference(t);
}

template<>
inline abr::porting::string paramToStr<ABR_ASYNC_RESULT>(ABR_ASYNC_RESULT t) {
    switch (t) {
    case ABR_ASYNC_RESULT_COMPLETE: return abr::porting::string("ABR_ASYNC_RESULT_COMPLETE"); break;
    case ABR_ASYNC_RESULT_CANCELLED: return abr::porting::string("ABR_ASYNC_RESULT_CANCELLED"); break;
    case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE: return abr::porting::string("ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE"); break;
    case ABR_ASYNC_RESULT_SERVER_UNREACHABLE: return abr::porting::string("ABR_ASYNC_RESULT_SERVER_UNREACHABLE"); break;
    case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED: return abr::porting::string("ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED"); break;
    case ABR_ASYNC_RESULT_PROXY_UNREACHABLE: return abr::porting::string("ABR_ASYNC_RESULT_PROXY_UNREACHABLE"); break;
    default: return abr::porting::lexical_cast<abr::porting::string>(t); break;
    }
}

#endif // ABR_ENABLE_LOGGING

#endif // ASYNCBRIDGEBASE_H
