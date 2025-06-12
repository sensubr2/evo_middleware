/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNC_CALLBACK_HELPER_H
#define ASYNC_CALLBACK_HELPER_H

#include "HttpAsyncDownloadCallback.h"
#include "AsyncBridgeCallback.h"
#include "AbrCommon.h"
#include "IFragmentRequester.h"
#include "IDocumentRequester.h"
#include "ContentEventQueue.h"
#include "TimedWorkQueue.h"
#include "DeliveryQueue.h"
#include "SegmentParserBase.h"
#include "ChunkSegmenter.h"
#include "ChunkFlushTrigger.h"
#include "DownloadableSegment.h"

#include "BandwidthPolicy.h"
#include "ISessionData.h"

namespace abr {

    class TestCancellableWorkFunctor : public CancellableWorkFunctor
    {
        void cancel() {}
        void doWork() {}
    };

    struct ConfigStruct : public ISessionData {
        ABR_SESSION_CONFIG config;
        porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders;

        ConfigStruct(const int startBehaviour = 0, const int targetTuneTime = 0) {
            memset(&config, 0, sizeof(config));
            config._decrypt._blockSizeMax = 752000;
            config._decrypt._blockSizeMin = 752;
            config._decrypt._blockSizeStep = 752;
            config._strategyType = ABR_STRATEGY_SELFISH;
            config._cappedBufferLevelMs = 30000;
            config._selection._transitionPoints._maxBufferMs = 30000;
            config._cappedIframeToDeliver = 2;
            config._maxConsecutiveRedirections = 10;
            config._defaultSegmentDurationMs = 2000;
            config._maximumDownloadManifestSize = 50 * 1024 * 1024;
            config._minimumGapBetweenRateUpdatesMs = 500;
            config._behaviourWithoutObservedThroughput = startBehaviour;
            config._selection._tune._targetDeadlineMs = targetTuneTime;
            config._selection._seek._targetDeadlineMs = targetTuneTime;
            config._selection._underflow._targetDeadlineMs = targetTuneTime;
            config._thumbnailPreferredIntervalMs = 10000;
        }

        operator const ABR_SESSION_CONFIG&() const  {
            return config;
        }
        virtual ABR_SESSION getSession() const {
            return NULL;
        }
        virtual ABR_USER_DATA getUserData() const {
            return NULL;
        }
        virtual const ABR_SESSION_CONFIG * const getSessionConfig() const {
            return &config;
        }
        virtual porting::shared_ptr<porting::vector<porting::string> > getRequestedPrivateHeaders() const {
            return requestedPrivateHeaders;
        }
    };

    class NullBaseBandwidthPolicy : public BaseBandwidthPolicy
    {
        SubChannel m_activeSubchannel;
    public:
        virtual void addPendingBufferContent(const DurationMs durationMs) {}
        virtual void beginNextSegment() {}
        virtual DurationMs calculateDurationMs(const BitsPerSecond bitrateBitsPerSecond, const long contentLength) { return 0; }
        virtual void dropToLowest() {}
        virtual DurationMs getBufferDuration() const { return 0; }
        virtual void setContentBitrate(const porting::string &theSubchannel, const BitsPerSecond theObservedBitrate) {}
        virtual BitsPerSecond getContentBitrate(const porting::string &labelledBitrate) const { return 0; }
        virtual unsigned long getCurrentBitrateEstimatedSegmentSizeBytes() const { return 0; }
        virtual SubChannel getSubchannel(const bool channelChanged, const SegmentCount &segmentCount, DurationMs &targetInterRequestTime) {
            return m_activeSubchannel;
        }
        virtual SubChannel dropDownOneBitrate() {
            return m_activeSubchannel;
        }
        virtual void notifyInternalSeek() {}
        virtual bool isLowestBitrate() const { return true; }
        virtual void notifyTimeout() {}
        virtual void externallyTriggeredTimeout() {}
        virtual bool onValidSubchannel() const { return true; }

        virtual void removeSubchannel(const porting::string &subchanLabel) {}
        virtual void setObservedChunkDurationMs(const DurationMs durationMs) {}
        virtual void setBufferDurationMs(const DurationMs bufferDurationMs, const DurationMs pendingBufferDurationToRemoveMs = 0) {}
        virtual void resetBufferDurationMs() {}
        virtual void setIsLive(bool isLive) {}
        virtual bool isLive() { return false; }
        virtual void setSubchannelBitrates(const porting::vector<ABR_SUBCHANNEL_DETAIL> &channelBandwidths, bool needsSeperateMetadata) {}
        virtual void setEstimatedSegmentDuration(const DurationMs chunkDurationMs) {}
        virtual DurationMs getEstimatedSegmentDuration() const { return 0; }
        virtual void setSegmentDurationMs(const DurationMs chunkDurationMs, const bool durationIsPrescribed) {}
        virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier, DurationMs latency = 0, bool finalUpdate = false) {}

        virtual bool wasEarlyTimeout() const { return false; }
        virtual void resetEarlyTimeout() {}
        virtual TimeoutReason getTimeoutReason() { return TIMEOUT_NONE; }

        virtual DurationMs getLowestEstimatedDLTimeMs() { return 0; }
        virtual DurationMs getMaximumDelayWithoutTimeout() { return 0; }

        virtual void setChannelChangeTime() {}
        virtual bool isStrategyPandaAlgorithm() const { return false; }
        virtual void setIsUnpaced(bool isUnpaced) {}

        void setActiveSubchannel(SubChannel& subchannel) { m_activeSubchannel = subchannel; }
        void setAlternateStreamRate(const uint64_t maxAlternateStreamRate){}
        void setFlowTransitionPointFromAVGap(iso13818_1::PCR avGap) {}
        void setExpectedRequests(int requestsPerSegment, ABR_TRICK_MODE_TYPE tmType) {}
        void notifyIndexSize(int size){}
        void notifyInitSize(int size){}

        virtual DurationMs startingSegmentDownload() { return 0; }
        virtual void finishedSegmentDownload() {}
        virtual void setLiveTargetBuffer(DurationMs) {}
        virtual void setFirstBitrateBad() {}
        virtual void setFirstBitrateOk() {}
        virtual porting::string getFirstSubchannelLabel() { return ""; }

        virtual void validateScenario(DurationMs tuneDistanceFromLive, const ABR_SELECTION_CRITERIA* criteria) const {}
        virtual DurationMs notifyDistanceFromLiveForValidation(DurationMs tuneDistanceFromLive) const { return tuneDistanceFromLive; }
    };

    class NullTimeoutPolicy : public TimeoutPolicy {

        virtual bool isTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime,
            const unsigned long expectedTransferSize, const DurationMs totalTimeout, const SegmentCount &segmentCount) { return false; }
        virtual DurationMs getDownloadTimeout() { return 0; }
        virtual DurationMs getUpdatedDownloadTimeout(const DurationMs elapsedDurationMs) const { return 0; }
        virtual bool wasEarlyTimeout() const { return false; }
        virtual void resetEarlyTimeout() {}
        virtual DurationMs getBufferDuration() const { return 0; }
        virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs,
            ConsumerStatusCallback *const statusNotifier, DurationMs latency = 0, bool finalUpdate = false) {};
    };

    class NullAsyncDownloadClient : public HttpAsyncDownloadClient
    {
        Primitive<int> counter;
        Primitive<int> usage;
    public:
        virtual ABR_HTTP_HANDLE createAsyncHttpContentDownload(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage) {
            *supportedUsage = usage;
            // Not a real HTTP Client, but not an invalid handle
            return reinterpret_cast<ABR_HTTP_HANDLE>(++counter);
        }

        virtual ABR_ASYNC_ACTION_RESULT destroyAsyncHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
            return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }

        virtual ABR_ASYNC_ACTION_RESULT issueAsyncHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
            return ABR_ASYNC_ACTION_PENDING;
        }

        virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue) {
            return ABR_HEADER_PARSING_NOT_SUPPORTED;
        }

        virtual ABR_ASYNC_ACTION_RESULT updateAsyncDataReceived(ABR_HTTP_HANDLE handle)  {
            return ABR_ASYNC_ACTION_PENDING;
        }

        virtual ABR_ASYNC_ACTION_RESULT cancelAsyncHttpRequest(ABR_HTTP_HANDLE handle)  {
            return ABR_ASYNC_ACTION_PENDING;
        }

        virtual ABR_ASYNC_ACTION_RESULT freeAsyncMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount)  {
            return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }
        void overrideUsage(int newVal) {usage = newVal;}
    };

    /// Class like the NullAsyncDownloadClient, but has memory allocation/deallocation functionality
    class AllocatingDummyAsyncDownloadClient : public NullAsyncDownloadClient
    {
        Primitive<size_t> m_allocatedData;
    public:
        virtual ABR_ASYNC_ACTION_RESULT freeAsyncMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount)  {
            if(objectData != NULL && objectCount > 0) {
                for(size_t i = 0; i < objectCount; ++i) {
                    freeDummyData(objectData[i]);
                }
            }
            return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }

        /**
         * Creates a transfer piece that can be deallocated through the freeAsyncObjectData call
         * @param length Size of data to allocate
         * @returns ABR_HTTP_TRANSFER_PIECE containing the allocated amount of data
         */
        ABR_HTTP_TRANSFER_PIECE allocateDummyData(size_t length) {
            ABR_HTTP_TRANSFER_PIECE piece;
            piece.data = new unsigned char[length];
            piece.dataByteCount = length;
            memset(piece.data, 0xAB, length);
            m_allocatedData += length;
            return piece;
        }
        /**
         * Deallocates memory allocated through a call to allocateDummyData
         * @param piece ABR_HTTP_TRANSFER_PIECE containing the data to free
         */
        void freeDummyData(ABR_HTTP_TRANSFER_PIECE piece) {
            assert(m_allocatedData >= piece.dataByteCount);
            assert(m_allocatedData > 0);
            assert(piece.data != NULL);
            assert(piece.dataByteCount > 0);
            memset(piece.data, 0xDE, piece.dataByteCount);
            delete [] piece.data;
            m_allocatedData -= piece.dataByteCount;
        }

        size_t getAllocatedData() const { return m_allocatedData; }
    };

    class NullAsyncBridge : public AsyncBridgeCallbacks
    {
    protected:
        DeliveryMode m_deliveryMode;
    public:
        virtual void handleStatusNotification(const ABR_STATUS status) {}
        virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {}
        virtual int checkUrlProximity(const char *url, int *localThreshold) { return 0; }
        virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) { return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK; }
        virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {}
        virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) {}
        virtual void handleEndOfAssetDownload() {}
        virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {}
        virtual void handleReviewBufferExpiring(const DurationMs expiringInMs) {}
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) { return ABR_RETRY; }
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) { return ABR_RETRY; }
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) { return ABR_RETRIEVAL_ERROR_CALLBACK_UNSET; }
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo) { return ABR_RETRIEVAL_ERROR_CALLBACK_UNSET; }
        virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo) {}
        virtual ABR_PERIOD_TRANSITION_OPTION handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId) { return ABR_PERIOD_TRANSITION_CONTINUE; }
        virtual void handleSegmentUriDetails(const ABR_URI_LIST* uriList) {}
        //virtual int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) { return PREPROCESSING_NO_CALLBACK; }
        virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                ABR_PREPROCESS_RESULT *const result) { return PREPROCESSING_NO_CALLBACK; }
        virtual void handleKeyUriChange(const char *const keyUri) {}
        virtual ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo) { return ABR_LICENSE_ACQUISITION_NOT_NEEDED; }
        virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {}
        virtual SyncContext newContext() { return SyncContext(); }
        virtual SyncContext nullContext() { return SyncContext(); }
        virtual void goToIdleState(bool seekable, bool usePendingSeek = true) {}
        virtual bool delivererIsUnpaced() {return false;}
        virtual void changeDeliveryMode(const ABR_DELIVERY_MODE newDeliveryMode) {}
        virtual void seekComplete(const ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const DurationMs lastSeekPosition) {}

        virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() { return NULL; }
    };

    class NullFragmentRequester: public IFragmentRequester {
    public:
        virtual void beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo,
            porting::string referenceId) {}

        virtual porting::shared_ptr<CancellableWorkFunctor> deferredFragmentTransfer(MemoryPoolType pool,const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
            porting::string referenceId) {
            return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
        }
    };


    class NullDocumentRequester: public IDocumentRequester {
    public:
        virtual void beginDocumentTransfer(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                                    IDocumentRequesterProgressNotificator* requesterProgressNotificator) {}

        virtual void reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                                    IDocumentRequesterProgressNotificator* requesterProgressNotificator) {}

        virtual porting::shared_ptr<CancellableWorkFunctor> delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
                const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator) {
            return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
        }
    };


    class NullEventQueue: public IDelayedEventQueue {
    public:
        virtual void queueEvent(const porting::shared_ptr<Event>& event) {
            lastQueuedEvent = event;
        }
        virtual porting::shared_ptr<CancellableWorkFunctor> queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event) {
            return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
        }

        virtual AbsoluteTimeValue getCurrentTime() const { return 0; }
        virtual porting::shared_ptr<CancellableWorkFunctor> queueTimedEvent(AbsoluteTimeValue absoluteTime, const porting::shared_ptr<Event>& event) {
            return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
        }
        porting::shared_ptr<Event> lastQueuedEvent;
    };

    class NullDeliveryQueue : public BaseDeliveryQueue {
    public:
        virtual void publish(porting::shared_ptr<Chunk> &chunk) {
            if(chunk->isFlushTrigger()) {
                // Retrieve the flushing chunk specifics
                SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
                flushContext.notifyComplete();
            }
        }
        virtual bool receive(porting::shared_ptr<Chunk> &segments, DurationMs &estimatedChunkDuration) { return false; }

        virtual bool waitForPublishedChunk(const DurationMs timeMs, const Chunk *const assetChunk) { return false; }
        virtual void interruptWait() {}

        virtual void setEstimatedSegmentDuration(const DurationMs durationMs) {}
        virtual DurationMs getEstimatedSegmentDuration() const { return 2000; }

        virtual void setDeliveryStatus(const ABR_STATUS status) {}
        virtual ABR_STATUS getDelivererStatus() { return ABR_STATUS_NOT_A_PROBLEM; }

        virtual bool getIsLive() const { return false; }
        virtual void setIsLive(const bool isLive) {}

        virtual bool getAudioBufferLow() const { return false; }
        virtual void setAudioBufferLow(const bool audioBufferLow) {}
    };

    class NullChunkSegmenter : public ChunkSegmenter
    {
        iso13818_1::PCR refPcr;
    public:
        NullChunkSegmenter() : refPcr(0) {}
        virtual void generateSegments(Chunk &chunk) {
            if(chunk.getChunkType() == Chunk::SEGMENT_VIDEO_END) {
                // video segmenter should set the reference PCR
                // reference PCR always increases so paced delivery works
                // simulated here so tests can check value linked to audio/subtitle PCR correctly
                chunk.setReferencePcr(refPcr);
                DurationMs duration = 0;
                chunk.getDownloadableSegment()->getSegmentDurationMs(duration);
                refPcr += iso13818_1::PCR().fromMilliseconds(duration);
            }
        }
        virtual bool usesSoftwareDemux() { return false; }
        virtual porting::string getSegmenterName() const { return "NullChunkSegmenter"; };
    };

    class NullChunkSegmenterProvider : public ChunkSegmenterProvider {
        NullChunkSegmenter segmenter;
    public:
        virtual ChunkSegmenter &getSplitter() { return segmenter; }
    };
}

#endif // ASYNC_CALLBACK_HELPER_H
