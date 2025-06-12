/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ContentReceiver.h"
#include "HlsProtocol.h"

#include "ContentEvents.h"
#include "ContentState.h"

#include "WorkThreadUtils.h"

namespace abr {

    static const porting::milliseconds QueryWaitLimit(60000);
    static const porting::milliseconds StopWaitLimit(30000);

    ContentReceiver::ContentReceiver(ISessionData& sessionData,
                                        HttpAsyncDownloadClient &client,
                                        const HttpMemoryPoolSize& clientPoolSize,
                                        SystemCounter& systemCounter,
                                        BaseBandwidthPolicy& bandwidthPolicy,
                                        TimeoutPolicy& timeoutPolicy,
                                        DeliveryMode& deliveryMode,
                                        BaseDeliveryQueue& deliveryQueue,
                                        ChunkSegmenterProvider& segmenterProvider,
                                        AsyncBridgeCallbacks &asyncBridgeCallback)
        : m_httpClient(client)
        , m_systemCounter(systemCounter)
        , m_director(sessionData, deliveryQueue, segmenterProvider, bandwidthPolicy, timeoutPolicy, asyncBridgeCallback)
        , m_asyncBridgeCallback(asyncBridgeCallback)
        , m_deliveryMode(deliveryMode)
        , m_lastPublishedUri()
    {
        LOG_LOW("ContentReceiver Constructor");
        createDownloader(VideoMemoryPool, clientPoolSize.videoPoolSize, clientPoolSize.videoPayloadThreshold);
        createDownloader(AudioMemoryPool, clientPoolSize.audioPoolSize, 0U);
        createDownloader(SubtitleMemoryPool, clientPoolSize.subtitlePoolSize, 0U);
        m_workThread.setSystemCounter(systemCounter);
        m_workThread.setSessionAndName(sessionData.getSession(), "Receiver");

        m_deliveryMode.addListener(*this);

        m_workThread.start();
    }

    ContentReceiver::~ContentReceiver() {
        LOG_LOW("ContentReceiver Destructor");

        m_workThread.shutdown();

        m_deliveryMode.removeListener(*this);

        if(m_director.getState()->isShutdownState()) {
            LOG_LOW("State machine has been shut down before ContentReceiver destructor");
        } else {
            LOG_ERROR("State machine has NOT been shut down before ContentReceiver destructor");
        }

        // Unlink HTTP handles, want Http client to be destroyed before ContentReceiver is.
        // all active transfer should already have been stopped.
        // have all chunks been freed yet?
        for(MemoryPoolList::const_iterator pool = MemoryPoolTypes.begin(); pool != MemoryPoolTypes.end(); ++pool) {
            HttpHandleWrapper::Ptr nullHandle;
            m_director.linkHttpHandleToPool(nullHandle, *pool);
        }
    }

    void ContentReceiver::shutdown(DelivererCallback& callback) {
        // state machine will switch to shutting down state and update this promise when it is complete
        porting::shared_ptr<ExGracefulStop> event = ExGracefulStop::makeShutdownRequest(callback);
        queueEventAndWaitForCompletion("Shutdown", event, event->getFuture(), StopWaitLimit);
        m_workThread.waitUntilDrained();
        LOG_MILESTONE("ContentReceiver shut down");
    }

    void ContentReceiver::stop(DelivererCallback& callback,
                               const bool flushContent,
                               const bool discardMetadata,
                               const bool asynchronous,
                               SyncContext flushContext,
                               const AbsoluteTimeValue arrivedTime,
                               const bool usePendingSeek) {

        // state machine will switch to cancelling state and update this promise when it is complete
        porting::shared_ptr<ExGracefulStop> event = ExGracefulStop::makeStopRequest(callback,
            flushContent, // flush deliverer
            discardMetadata,  // end up in idle state instead of seekable idle state
            flushContext, // ask deliverer to notify host
            usePendingSeek);

        if(asynchronous) {
            LOG_MILESTONE("ContentReceiver stopping asynchronously");
            queueEvent(event);
        } else {
            queueEventAndWaitForCompletion("Stop", event, event->getFuture(), StopWaitLimit);
            LOG_MILESTONE("ContentReceiver stopped");
        }
    }

    void ContentReceiver::beginDocumentTransfer(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                                IDocumentRequesterProgressNotificator* requesterProgressNotificator)
    {
        porting::shared_ptr<EStartDocumentTransfer> event(new EStartDocumentTransfer(pool, source, parent, requesterProgressNotificator));
        queueEvent(event);
    }

    void ContentReceiver::reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                            IDocumentRequesterProgressNotificator* requesterProgressNotificator)
    {
        porting::shared_ptr<EReloadPlaylist> event(new EReloadPlaylist(pool, source, parent, requesterProgressNotificator));
        queueEvent(event);
    }

    porting::shared_ptr<CancellableWorkFunctor> ContentReceiver::delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
        const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator)
    {
        porting::shared_ptr<EReloadPlaylist> event(new EReloadPlaylist(pool, source, parent, requesterProgressNotificator));
        return queueTimedEvent(reloadTime, event);
    }

    void ContentReceiver::beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
        IFragmentRequesterProgressNotificator* requesterProgressNotificator,
        const PreprocessInfo& preprocessInfo,
        porting::string referenceId)
    {
        porting::shared_ptr<EStartFragmentTransfer> event(new EStartFragmentTransfer(pool, requesterProgressNotificator));
        event->parentUrl = parent;
        event->requestUrl = source;
        event->uniqueIdString.assign(referenceId);
        event->preprocess.clone(preprocessInfo);

        queueEvent(event);
    }

    porting::shared_ptr<CancellableWorkFunctor> ContentReceiver::deferredFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
        IFragmentRequesterProgressNotificator* requesterProgressNotificator,
        const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
        porting::string referenceId)
    {
        porting::shared_ptr<EStartFragmentTransfer> event(new EStartFragmentTransfer(pool, requesterProgressNotificator));
        event->parentUrl = parent;
        event->requestUrl = source;
        event->uniqueIdString.assign(referenceId);
        event->preprocess.clone(preprocessInfo);

        return queueDelayedEvent(delayBeforeTransfer, event);
    }

    void ContentReceiver::notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result,
                                                const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                                const unsigned long resultantDataLength,
                                                const AbsoluteTimeValue arrivedTime)
    {
        porting::shared_ptr<EPreprocessComplete> event(new EPreprocessComplete);
        LOG_ASSERT(preProcessingResultInfo != NULL, "notifyPreProcessingComplete has NULL preProcessingResultInfo");
        // ChunkPreprocessor has code to defend against a null ABR_PREPROCESS_INFO pointer
        // Is that necessary here? Lets hope not
        event->initialise(preProcessingResultInfo, resultantDataLength);
        event->setStatus(result, PREPROCESSING_SUCCESSFUL);
        queueEvent(event);
    }

    void ContentReceiver::notifyLicenseAcquisitionComplete(const ABR_LICENSE_ACQUISITION_RESULT result) {
        porting::shared_ptr<ExLicenseAcquired> event(new ExLicenseAcquired(result, m_systemCounter.get()));
        queueEvent(event);
    }

    void ContentReceiver::asyncObjectDataFreed(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed, const AbsoluteTimeValue arrivedTime) {
        callOnBackgroundThread(m_workThread, this, porting::bind(&ContentReceiver::asyncObjectDataFreedTask, _1, arrivedTime,handle,type,sizeFreed),"asyncObjectDataFreedTask");
    }

    void ContentReceiver::asyncObjectDataFreedTask(const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed) {
        /// FIXME: do we need to do anything? If not, we don't need to queue the asyncObjectDataFreedTask at all
    }

    void ContentReceiver::beginTransferComplete(ITransferHandler *handler, ABR_HTTP_HANDLE handle, const ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) {
        callOnBackgroundThread(m_workThread, this, porting::bind(&ContentReceiver::asyncTransferCompleteTask, _1, handler, handle, reason, arrivedTime),"asyncTransferCompleteTask");
    }

    void ContentReceiver::asyncTransferCompleteTask(ITransferHandler *handler, ABR_HTTP_HANDLE handle, const ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) {
        // transferComplete is called on background thread to allow events to be created that trigger destruction of the transfer handler
        // Since we are on the event processing thread the destruction can not occur until after the function has completed
        handler->transferComplete(handle, reason, arrivedTime);
    }

    void ContentReceiver::createDownloader(MemoryPoolType pool, size_t maxSize, unsigned int payloadThreshold) {
        if(maxSize > 0) {
            porting::shared_ptr<HttpHandleWrapper> handle = HttpHandleWrapper::create(m_httpClient, pool, maxSize, payloadThreshold);
            if(handle.get() != NULL) {
                m_director.linkHttpHandleToPool(handle, pool);
            }
        } else {
            LOG_MESSAGE("Not creating Http Handle for Pool = " + porting::lexical_cast<porting::string>(pool));
        }
    }

    void ContentReceiver::setSourceUri(const abr::porting::string& url, const AbsoluteTimeValue arrivedTime) {
        LOG_LOW("setSourceUri: " + url);
        porting::shared_ptr<ExSetUrl> event(new ExSetUrl(url, ExSetUrl::FULL_TUNE));
        queueEvent(event);
    }

    void ContentReceiver::querySourceUri(const abr::porting::string& url, const AbsoluteTimeValue arrivedTime) {
        LOG_LOW("querySourceUri: " + url);
        porting::shared_ptr<ExSetUrl> event(new ExSetUrl(url, ExSetUrl::QUERY_ONLY));
        queueEvent(event);
    }

    void ContentReceiver::seek(const int seekPosition, const ABR_POSITION_TYPE positionMode, const trick_mode::TrickModeConfiguration &trickMode, const AbsoluteTimeValue arrivedTime) {
        LOG_LOW("seek: " + porting::lexical_cast<porting::string>(seekPosition) + " mode: " + porting::lexical_cast<porting::string>(positionMode));
        porting::shared_ptr<ExSeekRequest> event(new ExSeekRequest(seekPosition, positionMode, trickMode));
        queueEvent(event);
    }

    void ContentReceiver::setSeekBounds(const UtcTimeInstant begin, const UtcTimeInstant end) {
        UtcTimeInstant b = begin;
        UtcTimeInstant e = end;
        if(b.isValid() && e.isValid() && (b >= e)) {
            LOG_ERROR("SeekBounds invalid range - clearing bounds");
            b = UtcTimeInstant();
            e = UtcTimeInstant();
        }
        porting::shared_ptr<ExSetSeekBounds> event(new ExSetSeekBounds(b, e));
        queueEvent(event);
    }

    void ContentReceiver::seekToDate(const abr_uint64_t seekPosition, const trick_mode::TrickModeConfiguration& trickMode, const AbsoluteTimeValue arrivedTime) {
        LOG_LOW("seek to UTC: " + porting::lexical_cast<porting::string>(seekPosition));
        porting::shared_ptr<ExSeekRequest> event(new ExSeekRequest(seekPosition, trickMode, true));
        queueEvent(event);
    }

    DurationMs ContentReceiver::getAttainedSeekPosition(ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping, const AbsoluteTimeValue arrivedTime, const int timeLimit) {
        // state machine will update this promise when it has positioned
        porting::shared_ptr<ExQueryAttainedPosition> event(new ExQueryAttainedPosition);
        AttainedSeekPosition attainedSeek;
        attainedSeek.setSeekPosition(ABR_POSITION_START_POINT, -1, ABR_SEEK_TIMEOUT, false); // to detect timeout case
        queueEventAndWaitForCompletion("QueryAttainedPosition", event, event->attainedPosition.get_future(), attainedSeek,
            (timeLimit >= 0) ? porting::milliseconds(timeLimit) : QueryWaitLimit, (timeLimit >= 0) ? true : false);

        boundaryClipping = attainedSeek.getClipping();
        if(attainedSeek.isValid()) {
            LOG_MILESTONE("Last Attained Seek at " + porting::lexical_cast<porting::string>(attainedSeek.getPosition())
                + "ms using mode " + porting::lexical_cast<porting::string>(attainedSeek.getMode())
                + " and clipping " + porting::lexical_cast<porting::string>(attainedSeek.getClipping()));
            // Lossy cast before the below bridge layer.
            return attainedSeek.getPosition();
        } else {
            switch (attainedSeek.getClipping()) {
            case ABR_SEEK_FAILED:
                LOG_WARNING("Seek failed, returning -1ms with clipping ABR_SEEK_FAILED");
                break;
            case ABR_SEEK_TIMEOUT:
                LOG_WARNING("Last Attained Seek Query timed out after " + porting::lexical_cast<porting::string>(timeLimit)
                            + ", returning -1ms with clipping ABR_SEEK_TIMEOUT");
                break;
            default:
                // we shouldn't get here at attainedSeek is not valid
                break;
            }
            return -1;
        }
    }

    void ContentReceiver::getIFrameDetails(ABR_URI_REQUEST_INFO* uriRequestInfo) {
        porting::shared_ptr<ExQueryIframeDetails> event(new ExQueryIframeDetails);
        event->m_uriRequestInfo = *uriRequestInfo;
        if(event->m_uriRequestInfo._requestType == ABR_URI_INDEX_LIST_REQUEST) {
            // Copy segment list over.
            event->m_segmentQueryList.insert(event->m_segmentQueryList.begin(),
                                             &(event->m_uriRequestInfo.requestInfo._listRequest._segmentList[0]),
                                             &(event->m_uriRequestInfo.requestInfo._listRequest._segmentList[0]) +
                                             event->m_uriRequestInfo.requestInfo._listRequest._segmentListCount);
            // Update the list address in request info.
            event->m_uriRequestInfo.requestInfo._listRequest._segmentList = &(event->m_segmentQueryList[0]);
        }
        queuePriorityEvent(event);
    }

    DurationMs ContentReceiver::getCurrentPosition(const ABR_POSITION_TYPE positionMode, const AbsoluteTimeValue arrivedTime) {
        // state machine will update this promise when it has positioned
        porting::shared_ptr<ExQueryCurrentPosition> event(new ExQueryCurrentPosition(positionMode));
        PositionResponse currentPosition(positionMode);
        queueEventAndWaitForCompletion("QueryCurrentPosition", event, event->requestPosition.getResponse(), currentPosition, QueryWaitLimit);

        if(currentPosition.isValid()) {
            LOG_MILESTONE("Current position is " + porting::lexical_cast<porting::string>(currentPosition.getPosition())
                + "ms using mode " + porting::lexical_cast<porting::string>(currentPosition.getMode()) );
        } else {
            LOG_MILESTONE("Unable to determine Current position, returning " + porting::lexical_cast<porting::string>(currentPosition.getPosition())
                + "ms using mode " + porting::lexical_cast<porting::string>(currentPosition.getMode()) );
        }
        return currentPosition.getPosition();
    }

    void ContentReceiver::queueEvent(const porting::shared_ptr<Event>& event) {
        porting::string taskName = "handleEvent ";
        taskName += event->getName();
        callOnBackgroundThread(m_workThread, this, porting::bind(&ContentReceiver::handleEvent, _1, event), taskName);
    }

    void ContentReceiver::queuePriorityEvent(const porting::shared_ptr<Event>& event) {
        porting::string taskName = "handleEvent ";
        taskName += event->getName();
        callOnBackgroundThread(m_workThread, this, porting::bind(&ContentReceiver::handleEvent, _1, event), taskName, PriorityQueue::PRIO_HIGH);
    }

    porting::shared_ptr<CancellableWorkFunctor> ContentReceiver::queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event) {
        porting::string taskName = "handleEvent(delayed) ";
        taskName += event->getName();
        return queueTimedActionDeferredBy(m_workThread, this, porting::bind(&ContentReceiver::handleEvent, _1, event), taskName, delay);
    }

    AbsoluteTimeValue ContentReceiver::getCurrentTime() const {
        return m_systemCounter.get();
    }

    porting::shared_ptr<CancellableWorkFunctor> ContentReceiver::queueTimedEvent(AbsoluteTimeValue absoluteTime, const porting::shared_ptr<Event>& event) {
        porting::string taskName = "handleEvent(absolute) ";
        taskName += event->getName();
        return queueTimedActionDeferredTo(m_workThread, this, porting::bind(&ContentReceiver::handleEvent, _1, event), taskName, absoluteTime);
    }

    void ContentReceiver::handleEvent(porting::shared_ptr<Event>& event) {
#ifdef DEBUG_TASKS
        LOG_LOW("Handle event " + event->getName());
#endif
        porting::auto_ptr<Action> nextTask = m_director.dispatchEvent(*event);
        if(nextTask.get() != NULL) {
            LOG_LOW("performing task " + nextTask->getName());
            (*nextTask)(this);
#ifdef DEBUG_TASKS
            LOG_LOW("Completed task " + nextTask->getName());
#endif
        }
#ifdef DEBUG_TASKS
        LOG_LOW("Handled event " + event->getName());
#endif
    }

    void ContentReceiver::refreshSubchannels(const AbsoluteTimeValue arrivedTime) {

        porting::shared_ptr<ExRefreshSubchannels> event(new ExRefreshSubchannels);
        queueEvent(event);
    }

    void ContentReceiver::refreshStreams(const AbsoluteTimeValue arrivedTime) {

        porting::shared_ptr<ExRefreshStreams> event(new ExRefreshStreams);
        queueEvent(event);
    }

    ConsumerStatusCallback* ContentReceiver::getStatusCallback() {
        return &m_asyncBridgeCallback;
    }

    bool ContentReceiver::handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {

        porting::shared_ptr<ExDeliveryModeChange> event(new ExDeliveryModeChange(newDeliveryMode));
        queueEvent(event);
        // allow everything
        return true;
    }

    const Uri& ContentReceiver::getLastPublishedUri() const {
        return m_lastPublishedUri;
    }

    void ContentReceiver::setLastPublishedUri(const Uri& uri){
        m_lastPublishedUri = uri;
    }
} // namespace abr // LCOV_EXCL_LINE
