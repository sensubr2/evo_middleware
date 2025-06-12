/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCNETWORKFACINGINTERFACE_H
#define ASYNCNETWORKFACINGINTERFACE_H

#include "WorkThread.h"
#include "AsyncEventTestFramework.h"
#include "ContentEventQueue.h"

#include "AsyncBridgeCallback.h"
#include "ContentReceiver.h"
#include "IFragmentRequester.h"
#include "IDocumentRequester.h"

#include "MockCallbacks.h"

namespace abr {
    namespace test {

        enum AssetType { HLS, DASH };

        /**
         * Interface to useful functions in the AsyncNetworkFacingTest Fixture/Singleton
         * Links processing of Events from Consumer lib to test event loop
         * Links preprocessing callback to PTS values
         */
        struct IAsyncTestSingleton
        {
            virtual ~IAsyncTestSingleton() {}

            /**
             * Called to set the active PTS value for new preprocess callbacks for the given type
             * Links webserver to preprocessing
             * @param type The stream type to set a PTS value for
             * @param pts The PTS value to use
             */
            virtual void setStreamPts(ABR_STREAM_TYPE type, ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED) = 0;
            /**
             * Called to process an event
             * @param e Event from Consumer
             */
            virtual void handleEvent(::abr::Event& e) = 0;

            /**
             * Sets the delivery mode, not identical to Deliverer thread because we start in delivering mode
             * No streaming ready callback needed!
             * @param mode New mode
             */
            virtual void setDeliveryMode(ABR_DELIVERY_MODE mode) = 0;

            virtual void setStreamSelection(ABR_STREAM_TYPE type, const std::string& language) = 0;
        };

        void SetAsyncTestSingleton(IAsyncTestSingleton* test);
        IAsyncTestSingleton* GetAsyncTestSingleton();

        /**
         * Bridge between test::Event and Event
         */
        class AsyncEvent : public Event, public CancellableWorkFunctor
        {
            AsyncEvent(const AsyncEvent& o);
        protected:
            porting::shared_ptr< ::abr::Event > m_event;
        public:
            AsyncEvent(porting::shared_ptr< ::abr::Event > e, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_event(e)
            {
            }

            virtual void doWork() {
                IAsyncTestSingleton* asyncTestSingleton = GetAsyncTestSingleton();
                if(m_event && asyncTestSingleton != NULL) {
                    asyncTestSingleton->handleEvent(*m_event);
                    m_event.reset();
                }
            }

            virtual void operator()() {
                CancellableWorkFunctor::operator()();
            }
        };

        class AsyncCallbackBridge
            : public ::abr::AsyncInterfaceRequester
            , public ::abr::IFragmentRequester
            , public ::abr::IDocumentRequester
            , public ::abr::AsyncBridgeCallbacks
        {
            MockAbrCallbacks& m_callbacks;
            EventExecutor& m_executor;
            Uri m_lastPublishedUri; 
            DeliveryPositionStorage m_deliveryPosition;
        public:
            AsyncCallbackBridge(MockAbrCallbacks& callbacks, EventExecutor& executor)
                : m_callbacks(callbacks)
                , m_executor(executor)
                , m_lastPublishedUri()
            {}

            virtual AbsoluteTimeValue getCurrentTime() const { return m_executor.get(); }

            virtual void queueEvent(const porting::shared_ptr< ::abr::Event >& event);
            virtual porting::shared_ptr<CancellableWorkFunctor> queueDelayedEvent(DurationMs delay, const porting::shared_ptr< ::abr::Event >& event);
            virtual porting::shared_ptr<CancellableWorkFunctor> queueTimedEvent(AbsoluteTimeValue absoluteTime, const porting::shared_ptr< ::abr::Event >& event);

            virtual AsyncBridgeCallbacks& getAsyncBridgeCallbacks() { return *this; }
            virtual IFragmentRequester& getFragmentRequester() { return *this; }
            virtual IDocumentRequester& getDocumentRequester() { return *this; }
            virtual const Uri& getLastPublishedUri() const {return m_lastPublishedUri;}
            virtual void setLastPublishedUri(const Uri& uri) {m_lastPublishedUri = uri;}

            virtual void beginDocumentTransfer(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                IDocumentRequesterProgressNotificator* requesterProgressNotificator);

            virtual void reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                IDocumentRequesterProgressNotificator* requesterProgressNotificator);

            virtual porting::shared_ptr<CancellableWorkFunctor> delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
                const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator);

            virtual void beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
                IFragmentRequesterProgressNotificator* requesterProgressNotificator,
                const PreprocessInfo& preprocessInfo,
                porting::string referenceId = porting::string(""));

            virtual porting::shared_ptr<CancellableWorkFunctor> deferredFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
                IFragmentRequesterProgressNotificator* requesterProgressNotificator,
                const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
                porting::string referenceId = porting::string(""));

            virtual void handleStatusNotification(const ABR_STATUS status) { m_callbacks.handleStatusNotification(status); }
            virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) { m_callbacks.handleStatistics(feedback); }
            virtual int checkUrlProximity(const char *url, int *localThreshold) { return m_callbacks.checkUrlProximity(url, localThreshold); }
            virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) { return m_callbacks.handleProximityChange(oldProximity, newProximity); }
            virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) { m_callbacks.selectionStateChangeNotification(oldState, newState); }
            virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) { m_callbacks.handleStartOfAssetDownload(assetInfo); }
            virtual void handleEndOfAssetDownload() { m_callbacks.handleEndOfAssetDownload(); }
            virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) { m_callbacks.refreshSubchannelsCallback(subchanCollection, subchanCollectionSize, chunkDurationMs); }
            virtual void handleReviewBufferExpiring(const DurationMs expiringInMs) { m_callbacks.handleReviewBufferExpiring(expiringInMs); }
            virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) { return m_callbacks.handleIndexingRetrievalError(abrStatus); }
            virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) { return m_callbacks.handleContentRetrievalError(abrStatus); }
            virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) { return m_callbacks.handleContentRetrievalErrorEx(abrStatus, downloadStatusInfo); }
            virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo) { return m_callbacks.handleIndexingRetrievalErrorEx(abrStatus, downloadStatusInfo); }
            virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo) { m_callbacks.handleAssetDetailChange(assetInfo); }
            virtual ABR_PERIOD_TRANSITION_OPTION handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId) { return m_callbacks.handlePeriodTransition(streamType, previousPeriodId, periodId); }
            virtual void handleSegmentUriDetails(const ABR_URI_LIST* uriList) { m_callbacks.handleSegmentUriDetails(uriList); }

            virtual int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) { return m_callbacks.preProcessChunk(chunk, preProcessInfo); }
            virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                const unsigned char *const sourceData,
                unsigned char *const intermediateBuffer,
                unsigned char *const destinationBuffer,
                const unsigned long dataLength,
                ABR_PREPROCESS_RESULT *const result) { return m_callbacks.preProcessAsync(preProcessInfo, sourceData, intermediateBuffer, destinationBuffer, dataLength, result); }
            virtual void handleKeyUriChange(const char *const keyUri) { m_callbacks.handleKeyUriChange(keyUri); }
            virtual ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo) { return m_callbacks.licenseAcquisition(preProcessInfo, numberOfPreProcessInfo); }
            virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) { m_callbacks.refreshStreamsCallback(streams, noOfStreams); }
            virtual SyncContext newContext() { return SyncContext(); }
            virtual SyncContext nullContext() { return SyncContext(); }
            virtual void goToIdleState(bool seekable, bool usePendingSeek = true);
            virtual bool delivererIsUnpaced(){return true;}
            virtual void changeDeliveryMode(const ABR_DELIVERY_MODE newDeliveryMode) {}
            virtual void seekComplete(const ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const DurationMs lastSeekPosition) { m_callbacks.seekComplete(boundaryClipping, lastSeekPosition); }

            virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() { return &m_deliveryPosition; }
        };
    } // namespace test
} // namespace abr

#endif // ASYNCNETWORKFACINGINTERFACE_H
