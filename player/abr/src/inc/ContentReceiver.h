/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CONTENTRECEIVER_H
#define CONTENTRECEIVER_H

#include "AbrCommon.h"
#include "MemoryManagement.h"
#include "HttpAsyncDownloadCallback.h"
#include "TransferHandler.h"
#include "WorkQueue.h"
#include "WorkThread.h"
#include "TimedWorkQueue.h"
#include "ProtocolSelector.h"
#include "Protocol.h"
#include "FixedTimeoutModel.h"
#include "AdaptiveTimeoutModel.h"
#include "FragmentRequesterCallbacks.h"
#include "IFragmentRequester.h"
#include "FragmentTransferHandler.h"
#include "IDocumentRequester.h"
#include "AsyncBridgeCallback.h"
#include "ContentDirector.h"
#include "ContentActions.h"
#include "ContentEvents.h"
#include "DeliveryQueue.h"
#include "BandwidthPolicy.h"
#include "DeliveryModeChangeListener.h"
#include "Uri.h"
#include "UtcTimeInstant.h"

namespace abr {

    struct AsyncInterfaceRequester : public IDelayedEventQueue
    {
        virtual AsyncBridgeCallbacks& getAsyncBridgeCallbacks() = 0;
        virtual IFragmentRequester& getFragmentRequester() = 0;
        virtual IDocumentRequester& getDocumentRequester() = 0;

        virtual const Uri& getLastPublishedUri() const = 0;
        virtual void setLastPublishedUri(const Uri& uri) = 0;
    };

    typedef CancellableWorkFunctor CancelTask;
    /// Replacement for BufferReceiver
    /// Manages Transfers and overall state machine
    class ContentReceiver
        : public Allocatable
        , public IFragmentRequester
        , public IDocumentRequester
        , public AsyncInterfaceRequester
        , public DeliveryModeChangeListener
    {
    public:

        /// Structure to set the MemoryPool sizes for different pools
        struct HttpMemoryPoolSize
        {
            const unsigned long videoPoolSize;
            const unsigned long audioPoolSize;
            const unsigned long subtitlePoolSize;

            const unsigned int videoPayloadThreshold;

            HttpMemoryPoolSize(const unsigned long& commonPoolSize, const unsigned int& payloadThreshold)
                : videoPoolSize(commonPoolSize)
                , audioPoolSize(commonPoolSize)
                , subtitlePoolSize(commonPoolSize)
                , videoPayloadThreshold(payloadThreshold)
            {
            }

            HttpMemoryPoolSize(const unsigned long& video, const unsigned long& audio, const unsigned long& subtitle, const unsigned int& payloadThreshold)
                : videoPoolSize(video)
                , audioPoolSize(audio)
                , subtitlePoolSize(subtitle)
                , videoPayloadThreshold(payloadThreshold)
            {
            }
        };

        ContentReceiver(ISessionData& sessionData,
                        HttpAsyncDownloadClient &client,
                        const HttpMemoryPoolSize& clientPoolSize,
                        SystemCounter& systemCounter,
                        BaseBandwidthPolicy& bandwidthPolicy,
                        TimeoutPolicy& timeoutPolicy,
                        DeliveryMode& deliveryMode,
                        BaseDeliveryQueue& deliveryQueue,
                        ChunkSegmenterProvider& segmenterProvider,
                        AsyncBridgeCallbacks& asyncBridgeCallback);
        ~ContentReceiver();

        /**
         * Stop all downloads and processing
         * @post State machine is in ShutdownState
         * @param callback Callback structure for notifying host that flush has completed
         */
        void shutdown(DelivererCallback& callback);

        /**
         * Stop all downloads and processing
         * @post State machine is in IdleState or SeekableIdleState
         * @param callback Callback structure for notifying host that flush has completed
         * @param flushContent Should flush deliverer buffer
         * @param discardMetadata Should flush playlist data, going to IdleState
         * @param asynchronous Should return from this function without waiting for stop to complete
         * @param flushContext Context for reporting that the flush has completed, possibly via deliverer callback (asynchronously)
         * @param arrivedTime the arrived time
         * @param usePendingSeek true if any pending seek must be used when it goes to idle state. Otherwise any pending seek will be cleared.
         */
        void stop(DelivererCallback& callback, const bool flushContent, const bool discardMetadata,
            const bool asynchronous, SyncContext flushContext, const AbsoluteTimeValue arrivedTime,
            const bool usePendingSeek);

        /// @see {HttpAsyncDownloadCallback::asyncObjectDataFreed}
        /// will enqueue a task for dong the work in the CR thread.
        void asyncObjectDataFreed(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed, const AbsoluteTimeValue arrivedTime);

        /**
         * @brief will enqueue a task for doing the work in the CR thread.
         * @param arrivedTime the arrived time
         * @param url New URL to tune to
         */
        void setSourceUri(const abr::porting::string& url, const AbsoluteTimeValue arrivedTime);

        /**
         * @param url New URL to tune to
         * @param arrivedTime the arrived time
         * will enqueue a task for doing the work in the CR thread.
         * Unlike setSourceUri(), after tuning we will end up in SeekableIdle state
         */
        void querySourceUri(const abr::porting::string& url, const AbsoluteTimeValue arrivedTime);

        /**
         * will enqueue a task for dong the work in the CR thread.
         * @param result the ABR_PREPROCESS_RESULT
         * @param preProcessingResultInfo the ABR_PREPROCESS_INFO
         * @param resultantDataLength the data length
         * @param arrivedTime the arrived time
         */
        void notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result,
                                            const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                            const unsigned long resultantDataLength,
                                            const AbsoluteTimeValue arrivedTime);

        /**
         * will enqueue a task for dong the work in the CR thread.
         * @param result the ABR_LICENSE_ACQUISITION_RESULT
         */
        void notifyLicenseAcquisitionComplete(const ABR_LICENSE_ACQUISITION_RESULT result);

        /**
         * @brief seek depending on the state of the protocol will do or not the seek.
         * @param seekPosition where to seek
         * @param positionMode relative to.
         * @param trickMode rate of playback after the seek completes
         * @param arrivedTime the arrived time
         */
        void seek(const int seekPosition, const ABR_POSITION_TYPE positionMode, const trick_mode::TrickModeConfiguration &trickMode, const AbsoluteTimeValue arrivedTime);

        /**
         * @brief set boundaries for subsequent seek
         * @param begin start boundary
         * @param end finish boundary
         */
        void setSeekBounds(const UtcTimeInstant begin, const UtcTimeInstant end);

        /**
         * @brief seek to UTC time
         * @param seekPosition where to seek (in milliseconds after the epoch)
         * @param trickMode rate of playback after the seek completes
         * @param arrivedTime the arrived time
         */
        void seekToDate(const abr_uint64_t seekPosition, const trick_mode::TrickModeConfiguration &trickMode, const AbsoluteTimeValue arrivedTime);
        /**
         * @brief gets the attained seek position.
         * @param boundaryClipping indicates if seek is clipped to the start or end of asset
         * @param arrivedTime the arrived time
         * @param timeLimit is the maximum amount of time that the query will block
         * @return the attained seek position
         */
        DurationMs getAttainedSeekPosition(ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping, const AbsoluteTimeValue arrivedTime, const int timeLimit);

        /**
         * @brief gets the iframe segment URI's
         * @param uriRequestInfo iframe segment info for which URI's are being requested.
         */
        void getIFrameDetails(ABR_URI_REQUEST_INFO* uriRequestInfo);

        /**
         * @brief gets the current position.
         * @param positionMode the position type
         * @param arrivedTime the arrived time
         * @return the current position
         */
        DurationMs getCurrentPosition(const ABR_POSITION_TYPE positionMode, const AbsoluteTimeValue arrivedTime);

        /**
         * @brief A callback to the host apps function that will filter the subchannels.
         * @param arrivedTime is the arrived time
         */
        void refreshSubchannels(const AbsoluteTimeValue arrivedTime);

        /**
         * @brief A callback to the host apps function that will refresh the streams.
         * @param arrivedTime is the arrived time
         */
        void refreshStreams(const AbsoluteTimeValue arrivedTime);

        /* Begins a transfer complete task
         * @param handler the transfer handler for a document or fragment transfer
         * @param handle the http handle
         * @param reason a result that indicated the reason for successful or failed transfer
         * @param arrivedTime the arrived time
         */
        void beginTransferComplete(ITransferHandler *handler, ABR_HTTP_HANDLE handle, const ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime);

        ConsumerStatusCallback* getStatusCallback();

        /**
         * @see {DeliveryModeChangeListener::handleDeliveryModeChanged}
         */
        virtual bool handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode);

        /**
         * @see {DeliveryModeChangeListener::notifyDeliveryModeUnchanged}
         */
        virtual void notifyDeliveryModeUnchanged(const ABR_DELIVERY_MODE deliveryMode) {
            // nothing to do here, handled by delivery thread
        }

        /**
         * @see {DeliveryModeChangeListener::waitForDeliveryModeChangeCompletion}
         */
        virtual void waitForDeliveryModeChangeCompletion() {
            // nothing to do here, handled by delivery thread
        }

        virtual AsyncBridgeCallbacks& getAsyncBridgeCallbacks() {
            return m_asyncBridgeCallback;
        }

        virtual IFragmentRequester& getFragmentRequester() {
            return *this;
        }

        virtual IDocumentRequester& getDocumentRequester() {
            return *this;
        }

        virtual const Uri& getLastPublishedUri() const;

        virtual void setLastPublishedUri(const Uri& uri);

    protected:
        ///Interfaces implementation

        ///IFragmentRequester
        ///////////////////////////////////////////////////////////////////////////////////////////////////
        /// can be implemented as direct calls (because they are in the CR thread) or as tasks, this time lets do them as a tasks
        ///
        /// @see {IFragmentRequester::beginFragmentTransfer}
        virtual void beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo,
            porting::string referenceId = porting::string(""));

        virtual porting::shared_ptr<CancellableWorkFunctor> deferredFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
            porting::string referenceId = porting::string(""));
        ///////////////////////////////////////////////////////////////////////////////////////////////////

        ///IDocumentRequester
        /// @see {IDocumentRequester::beginDocumentTransfer}
        virtual void beginDocumentTransfer(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                            IDocumentRequesterProgressNotificator* requesterProgressNotificator);

        /// @see {IDocumentRequester::reloadPlaylist}
        virtual void reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                    IDocumentRequesterProgressNotificator* requesterProgressNotificator);

        virtual porting::shared_ptr<CancellableWorkFunctor> delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
            const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator);
        ///////////////////////////////////////////////////////////////////////////////////////////////////

        /// IDeferredEventQueue

        virtual void queueEvent(const porting::shared_ptr<Event>& event);
        void queuePriorityEvent(const porting::shared_ptr<Event>& event);
        virtual porting::shared_ptr<CancellableWorkFunctor> queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event);

        virtual AbsoluteTimeValue getCurrentTime() const;
        virtual porting::shared_ptr<CancellableWorkFunctor> queueTimedEvent(AbsoluteTimeValue absoluteTime, const porting::shared_ptr<Event>& event);
        virtual void handleEvent(porting::shared_ptr<Event>& event);

    private:
        // the real work: Tasks

        void asyncTransferCompleteTask(ITransferHandler *handler, ABR_HTTP_HANDLE handle, const ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime);

        void asyncObjectDataFreedTask(const AbsoluteTimeValue arrivedTime,ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed);


        /**
         * Helper template for queuing an event and waiting for a future to be completed
         * Automatically logs a warning if the future is not completed within a given timelimit
         * @param name Event description for logging
         * @param e Event to queue
         * @param future Future that will be completed by the event processing
         * @param value Default value to replace with result of future
         * @param timelimit Time that we will wait before logging a warning, event should be processed before this limit is reached.
         * @param stopAfterTimeout true if it needs to stop waiting after the timeout has expired. False otherwise.
         */
        template< typename T>
        void queueEventAndWaitForCompletion(const porting::string& name, porting::shared_ptr<Event> e, porting::unique_future<T> future, T& value, const porting::milliseconds &timelimit, const bool stopAfterTimeout = false) {
            queueEvent(e);
            LOG_MESSAGE(name + " request queued, awaiting completion");
            if(m_workThread.isWorkThread()) {
                LOG_ERROR("Waiting for request completion on work thread - expect deadlock");
            }
#ifdef ABR_ENABLE_LOGGING
            const unsigned long startTime = porting::getMillisecondCounter();
#endif
            if(!future.timed_wait(timelimit)) {
                LOG_WARNING(name + " waited " + porting::lexical_cast<porting::string>(porting::getMillisecondCounter() - startTime) + "ms without completion");
            }
            if (!stopAfterTimeout) {
                future.wait();
                LOG_LOW(name + " took " + porting::lexical_cast<porting::string>(porting::getMillisecondCounter() - startTime) + "ms to complete");
            }
            if(future.has_value()) {
                value = future.get();
            } else {
                LOG_WARNING(name + " future failed to return a value");
            }
        }

        /// Specialisation for void futures
        void queueEventAndWaitForCompletion(const porting::string& name, porting::shared_ptr<Event> e, porting::unique_future<void> future, const porting::milliseconds &timelimit, const bool stopAfterTimeout = false) {
            queueEvent(e);
            LOG_MESSAGE(name + " request queued, awaiting completion");
#ifdef ABR_ENABLE_LOGGING
            const unsigned long startTime = porting::getMillisecondCounter();
#endif
            if(!future.timed_wait(timelimit)) {
                LOG_WARNING(name + " waited " + porting::lexical_cast<porting::string>(porting::getMillisecondCounter() - startTime) + "ms without completion");
            }
            if (!stopAfterTimeout) {
                future.wait();
                LOG_LOW(name + " took " + porting::lexical_cast<porting::string>(porting::getMillisecondCounter() - startTime) + "ms to complete");
            }
            if(future.has_value()) {
                // success, wait completed
            } else {
                LOG_WARNING(name + " future failed to return a value");
            }
        }

    private:
        /// Interface for making requests through Asynchronous HTTP Client
        HttpAsyncDownloadClient &m_httpClient;
        /// Common clock
        SystemCounter& m_systemCounter;

        /// Background thread for work to be performed
        WorkThreadTypes<CancelTask>::TimedWork m_workThread;

        /// State machine
        ContentDirector m_director;

        void createDownloader(MemoryPoolType pool, size_t maxSize, unsigned int payloadThreshold);

        /// callbacks defined in the owning bridge
        AsyncBridgeCallbacks& m_asyncBridgeCallback;

        DeliveryMode& m_deliveryMode;

        Uri m_lastPublishedUri;

        friend class StateOperationsTests;
    };
}

#endif // CONTENTRECEIVER_H
