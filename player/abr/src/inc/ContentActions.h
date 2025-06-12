/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTACTIONS_H
#define CONTENTACTIONS_H

#include "ContentCommonTypes.h"
#include "PortableObjects.h"
#include "Protocol.h"
#include "ProtocolSelector.h"
#include "FragmentRequesterCallbacks.h"
#include "TransferContext.h"
#include "DeliveryQueue.h"
#include "SegmentParserBase.h"
#include "ContentStateContext.h"
#include "SeekPosition.h"

namespace abr {
    struct AsyncInterfaceRequester;
    struct IDelayedEventQueue;

    struct Action : public Allocatable
    {
        virtual const porting::string getName() const { return "Unknown"; }

        virtual ~Action() {}
        // Operator for actions that need access to callbacks
        virtual void operator()(AsyncInterfaceRequester* air);
        // Default operator, for actions that only need to generate new events
        virtual void operator()(IDelayedEventQueue* eq);
    };

    struct ARetrySetUrl : public Action
    {
        DurationMs m_delay;
        int m_retryCount;

        ARetrySetUrl(DurationMs delayBeforeRetry, int retryCount) : m_delay(delayBeforeRetry), m_retryCount(retryCount)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "RetrySetUrl"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ADownloadForTune : public Action
    {
        porting::auto_ptr<ProtocolSelector>& m_refToProtocolSelector;
        ABR_SESSION m_session;
        const ABR_SESSION_CONFIG& m_sessionConfig;
        UriRedirection m_urlState;
        TransferContext& m_context;
        BaseDeliveryQueue& m_deliveryQueue;
        ChunkSegmenterProvider& m_segmenterProvider;
        BaseBandwidthPolicy& m_bandwidthPolicy;
        porting::shared_ptr<porting::vector<porting::string> > m_requestedPrivateHeaders;

        ADownloadForTune(porting::auto_ptr<ProtocolSelector>& ptrToProtocolSelector,
                            ABR_SESSION session,
                            const ABR_SESSION_CONFIG& sessionConfig,
                            const UriRedirection& urlState,
                            TransferContext& context,
                            BaseDeliveryQueue& deliveryQueue,
                            ChunkSegmenterProvider& segmenterProvider,
                            BaseBandwidthPolicy& bandwidthPolicy,
                            porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders)
            : m_refToProtocolSelector(ptrToProtocolSelector)
            , m_session(session)
            , m_sessionConfig(sessionConfig)
            , m_urlState(urlState)
            , m_context(context)
            , m_deliveryQueue(deliveryQueue)
            , m_segmenterProvider(segmenterProvider)
            , m_bandwidthPolicy(bandwidthPolicy)
            , m_requestedPrivateHeaders(requestedPrivateHeaders)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "DownloadForTune"; }

        void operator()(AsyncInterfaceRequester* air);
    };

    struct AFollowRedirect: public Action
    {
        HttpHandleWrapper::Ptr m_handle;
        TransferHandler* m_handler;

        AFollowRedirect(const HttpHandleWrapper::Ptr& handle, TransferHandler* handler)
            : m_handle(handle)
            , m_handler(handler)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "FollowRedirect"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ARedirectionFailure: public Action
    {
        HttpHandleWrapper::Ptr m_handle;
        TransferHandler* m_handler;

        ARedirectionFailure(const HttpHandleWrapper::Ptr& handle, TransferHandler* handler)
            : m_handle(handle)
            , m_handler(handler)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "RedirectionFailure"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct AProtocolSelection : public Action
    {
    private:
        const porting::string m_url;
        const porting::vector<char> m_document;
        porting::auto_ptr<ProtocolSelector> m_protocolSelector;
        const porting::string m_responseTime;
    public:

        AProtocolSelection(const porting::string& url, 
                            const porting::vector<char>& document, 
                            porting::auto_ptr<ProtocolSelector> protocolSelector, 
                            const porting::string& utcTime)
            : m_url(url)
            , m_document(document)
            , m_protocolSelector(protocolSelector)
            , m_responseTime(utcTime)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "ProtocolSelection"; }

        void operator()(IDelayedEventQueue* eq);

        const porting::string& getUrl() const { return m_url;}
        const porting::vector<char>& getDoc() const {return m_document;}
        const porting::string& getResponseTime() const {return m_responseTime;}
    };

    struct ATune : public Action
    {
        porting::shared_ptr<Protocol> m_protocol;
        const ABR_DELIVERY_MODE m_deliveryMode;
        const Primitive<bool, false> m_queryOnlyTune; 

        ATune(porting::shared_ptr<Protocol>& protocol, ABR_DELIVERY_MODE deliveryMode, bool queryOnlyTune=false)
            : m_protocol(protocol)
            , m_deliveryMode(deliveryMode)
            , m_queryOnlyTune(queryOnlyTune)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "Tune"; }

        void operator()(IDelayedEventQueue* cr);
    };

    struct ATuningFailed : public Action
    {
        porting::string m_url;
        ABR_STATUS m_status;
        int m_httpStatus;
        int m_httpClientReason;
        int m_retryCount;
        OptionalPromise<AttainedSeekPosition> m_queryAttainedPosition;
        OptionalPositionRequest m_queryCurrentPosition;

        ATuningFailed(const porting::string& url, ABR_STATUS status, int httpStatus, int httpClientReason, int retryCount) 
            : m_url(url)
            , m_status(status)
            , m_httpStatus(httpStatus)
            , m_httpClientReason(httpClientReason)
            , m_retryCount(retryCount) {

            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "TuningFailed"; }

        void operator()(AsyncInterfaceRequester* air);
    };

    struct APositionFailed : public Action
    {
        porting::string m_url;
        porting::shared_ptr<StateContext> m_stateContext;
        porting::shared_ptr<Protocol> m_protocol;
        int m_httpStatus;
        int m_httpClientReason;
        OptionalPromise<AttainedSeekPosition> m_queryAttainedPosition;
        OptionalPositionRequest m_queryCurrentPosition;


        APositionFailed(const porting::string& url,
                        porting::shared_ptr<StateContext>& stateContext,
                        porting::shared_ptr<Protocol>& protocol, 
                        int httpStatus,
                        int httpClientReason)
            : m_url(url)
            , m_stateContext(stateContext)
            , m_protocol(protocol)
            , m_httpStatus(httpStatus)
            , m_httpClientReason(httpClientReason) {

            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "PositionFailed"; }

        void operator()(AsyncInterfaceRequester* air);
    };

    struct APosition : public Action
    {
        porting::shared_ptr<Protocol> m_protocol;
        SeekPosition m_position;
        bool m_seekSkipFlush;
        trick_mode::TrickModeConfiguration m_trickMode;
        UtcTimeBounds m_seekBounds;
        Primitive<bool> m_seekToDate;

        APosition(porting::shared_ptr<Protocol>& protocol,
                  SeekPosition seekPosition,
                  bool skipFlush,
                  const trick_mode::TrickModeConfiguration& trickMode,
                  UtcTimeBounds& seekBounds,
                  bool seekToDate = false)
            : m_protocol(protocol)
            , m_position(seekPosition)
            , m_seekSkipFlush(skipFlush)
            , m_trickMode(trickMode)
            , m_seekBounds(seekBounds)
            , m_seekToDate(seekToDate)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "Position"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ARestartPositioning : public Action
    {
        porting::shared_ptr<Protocol> m_protocol;

        ARestartPositioning(const porting::shared_ptr<Protocol>& protocol) : m_protocol(protocol)
        {
            LOG_ASSERT(m_protocol, "Can't restart positioning without an active protocol")
        }

        virtual const porting::string getName() const { return "RestartPositioning"; }

        virtual void operator()(IDelayedEventQueue *eq);
    };

    struct ADownloadDocument : public Action
    {
        UriRedirection m_urlState;
        TransferContext& m_context;
        IDocumentRequesterProgressNotificator *m_notificator;
        porting::uint64_t m_maximumDocumentSize;
        ABR_SESSION_TYPE m_sessionType;
        porting::shared_ptr<porting::vector<porting::string> > m_RequestedPrivateHeaders;

        ADownloadDocument(const UriRedirection& urlState, TransferContext& context, IDocumentRequesterProgressNotificator* notifier, const porting::uint64_t maximumDocumentSize, ABR_SESSION_TYPE sessionType, porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders)
            : m_urlState(urlState)
            , m_context(context)
            , m_notificator(notifier)
            , m_maximumDocumentSize(maximumDocumentSize)
            , m_sessionType(sessionType)
            , m_RequestedPrivateHeaders(requestedPrivateHeaders)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "DownloadDocument"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ADocumentTransferFinished : public Action
    {
    protected:
        const porting::string m_url;
        const AbsoluteTimeValue m_completionTime;
        IDocumentRequesterProgressNotificator* m_progressNotificator;
        porting::shared_ptr<AfterFinishTask> m_afterFinishTask;

        ADocumentTransferFinished(
            const porting::string& url,
            const AbsoluteTimeValue completionTime,
            IDocumentRequesterProgressNotificator* notifier,
            porting::shared_ptr<AfterFinishTask>& afterFinishTask)
            : m_url(url)
            , m_completionTime(completionTime)
            , m_progressNotificator(notifier)
            , m_afterFinishTask(afterFinishTask)
        {
        }

        void afterFinish(IDelayedEventQueue* eq) {
            if (m_afterFinishTask) {
                EventResult er;
                m_afterFinishTask->runTask(er);
                LOG_ASSERT(!er.hasNewState(), "Not possible to change state from after finish task")
                if (er.hasPostEventAction()) {
                    (*er.getPostEventAction())(eq);
                }
            }
        }
    public:

    };

    struct ADocumentTransferComplete : public ADocumentTransferFinished
    {
        porting::vector<char> m_document;
        const porting::string m_responseTime;
        const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > m_customPrivateHeaders;

        ADocumentTransferComplete(
            const porting::string& url,
            const AbsoluteTimeValue completionTime,
            IDocumentRequesterProgressNotificator* notifier,
            porting::shared_ptr<AfterFinishTask>& afterFinishTask,
            const porting::vector<char>& doc,
            const porting::string& responseTime,
            const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders)
            : ADocumentTransferFinished(url, completionTime, notifier, afterFinishTask)
            , m_document(doc)
            , m_responseTime(responseTime)
            , m_customPrivateHeaders(customPrivateHeaders)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "DocumentTransferComplete"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ADocumentTransferFailed : public ADocumentTransferFinished
    {
        ABR_ASYNC_RESULT m_reason;
        int m_statusCode;

        ADocumentTransferFailed(
            const porting::string& url,
            const AbsoluteTimeValue completionTime,
            IDocumentRequesterProgressNotificator* notifier,
            porting::shared_ptr<AfterFinishTask>& afterFinishTask,
            ABR_ASYNC_RESULT reason,
            int statusCode)
            : ADocumentTransferFinished(url, completionTime, notifier, afterFinishTask)
            , m_reason(reason)
            , m_statusCode(statusCode)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "DocumentTransferFailed"; }

        void operator()(IDelayedEventQueue* cr);
    };

    struct ADownloadFragment : public Action
    {
        UriRedirection m_urlState;
        TransferContext& m_context;
        IFragmentRequesterProgressNotificator *m_notificator;
        PreprocessInfo m_preprocess;
        TimeoutPolicy& m_timeoutPolicy;
        trick_mode::TrickModeConfiguration m_trickmode;
        DurationMs m_minTimeBetweenIframes;
        ABR_DELIVERY_MODE m_currentDeliveryMode;
        DurationMs m_minimumGapBetweenRateUpdatesMs; 

        ADownloadFragment(const UriRedirection& urlState,
                            TransferContext& context,
                            IFragmentRequesterProgressNotificator* notifier,
                            PreprocessInfo& preprocess,
                            TimeoutPolicy& timeoutPolicy,
                            trick_mode::TrickModeConfiguration& trickmode,
                            DurationMs minTimeBetweenIframes,
                            ABR_DELIVERY_MODE deliveryMode,
                            DurationMs minimumGapBetweenRateUpdatesMs)

            : m_urlState(urlState)
            , m_context(context)
            , m_notificator(notifier)
            , m_preprocess(preprocess)
            , m_timeoutPolicy(timeoutPolicy)
            , m_trickmode(trickmode)
            , m_minTimeBetweenIframes(minTimeBetweenIframes)
            , m_currentDeliveryMode(deliveryMode)
            , m_minimumGapBetweenRateUpdatesMs(minimumGapBetweenRateUpdatesMs)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "DownloadFragment"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ACancelSingleTransfer : public Action
    {
        TransferContext& m_context;

        ACancelSingleTransfer(TransferContext &context)
            : m_context(context)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "CancelTransfer"; }

        void operator()(IDelayedEventQueue* cr);
    };

    struct ATriggerStoredEvent : public Action
    {
        porting::shared_ptr<Event> m_event;

        ATriggerStoredEvent(const porting::shared_ptr<Event> &event)
            : m_event(event)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "TriggerStoredEvent"; }

        void operator()(IDelayedEventQueue* eq) {
            eq->queueEvent(m_event);
        }
    };

    struct AStartPreprocessCall : public Action
    {
        PreprocessContext& m_context;
        porting::shared_ptr<Protocol> m_protocol;

        AStartPreprocessCall(porting::shared_ptr<Protocol>& protocol, PreprocessContext& context) : m_context(context), m_protocol(protocol)
        {
            // very common action, don't log action creation
        }

        virtual const porting::string getName() const { return "StartPreprocessCall"; }

        void operator()(AsyncInterfaceRequester* air);
    };

    struct AStream : public Action
    {
        porting::shared_ptr<Protocol> m_protocol;
        OptionalPromise<AttainedSeekPosition> m_queryAttainedPosition;
        OptionalPositionRequest m_queryCurrentPosition;

        AStream(porting::shared_ptr<Protocol>& protocol) 
            : m_protocol(protocol)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "Stream"; }

        void operator()(IDelayedEventQueue* cr);
    };

    struct AHandleEndOfStream : public Action
    {
        porting::shared_ptr<StateContext> m_stateContext;
        porting::shared_ptr<Protocol> m_protocol;

        AHandleEndOfStream(const porting::shared_ptr<StateContext>& stateContext)
            : m_stateContext(stateContext), m_protocol(stateContext->m_protocol)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "HandleEndOfStream"; }

        void operator()(AsyncInterfaceRequester* air);
    };

    /**
     * Cancel associated protocol and queue a delayed event to check that cancellation completes successfully.
     */
    struct AEnsureCancelled : public Action
    {
        porting::shared_ptr<StateContext> m_stateContext;
        porting::shared_ptr<Protocol> m_protocol;

        AEnsureCancelled(const porting::shared_ptr<StateContext>& stateContext) :
            m_stateContext(stateContext), m_protocol(stateContext->m_protocol)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "AEnsureCancelled"; }

        virtual void operator()(IDelayedEventQueue *eq);
    };

    /**
     * Action that queues an initial ECancelAllTransfers event
     */
    struct AInitialCancel : public Action
    {
    private:
        porting::shared_ptr<Protocol> m_protocol;
    public:
        AInitialCancel(const porting::shared_ptr<Protocol> &protocol) : m_protocol(protocol) {}

        virtual const porting::string getName() const { return "InitialCancel"; }

        virtual void operator()(IDelayedEventQueue *eq) {
            porting::shared_ptr<ECancelAllTransfers> ev(new ECancelAllTransfers(m_protocol));
            eq->queueEvent(ev);
        }
    };

    /**
     * Action that queues a deferred ECancelAllTransfers event
     * Writes the CancellableWorkFunctor back to reference given on construction
     */
    struct ARetryCancel : public Action
    {
    private:
        const DurationMs m_delay;
        porting::shared_ptr<CancellableWorkFunctor> &m_parent;
        porting::shared_ptr<Protocol> m_protocol;
    public:
        ARetryCancel(DurationMs delay, porting::shared_ptr<CancellableWorkFunctor> &parent, const porting::shared_ptr<Protocol> &protocol)
            : m_delay(delay)
            , m_parent(parent)
            , m_protocol(protocol)
        {}

        virtual const porting::string getName() const { return "RetryCancel"; }

        virtual void operator()(IDelayedEventQueue *eq) {
            porting::shared_ptr<ECancelAllTransfers> ev(new ECancelAllTransfers(m_protocol));
            m_parent = eq->queueDelayedEvent(m_delay, ev);
        }
    };

    /// Re-queues a Graceful stop for processing again
    struct AQueueGracefulStop : public Action
    {
        porting::shared_ptr<ExGracefulStop> m_stopEvent;

        AQueueGracefulStop(porting::shared_ptr<ExGracefulStop> stopEvent) : m_stopEvent(stopEvent)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "QueueStop"; }

        virtual void operator()(IDelayedEventQueue *eq) {
            eq->queueEvent(m_stopEvent);
        }
    };

    struct ACheckTimeout : public Action
    {
    private:
        const MemoryPoolType m_pool;
        TransferContext& m_context;
        const bool m_repeatingCheck;
    public:
        ACheckTimeout(MemoryPoolType pool, TransferContext& context, bool repeatingCheck)
            : m_pool(pool), m_context(context), m_repeatingCheck(repeatingCheck)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "CheckTimeout"; }

        virtual void operator()(IDelayedEventQueue *cr);
    };

    struct AReload : public Action
    {
        UriRedirection m_urlState;
        TransferContext& m_context;
        BaseDeliveryQueue& m_deliveryQueue;
        ChunkSegmenterProvider& m_segmenterProvider;
        IDocumentRequesterProgressNotificator *m_notificator;
        porting::uint64_t m_maximumDocumentSize;
        ABR_SESSION_TYPE m_sessionType;
        porting::shared_ptr<porting::vector<porting::string> > m_RequestedPrivateHeaders;


        AReload(const UriRedirection& urlState,
                TransferContext& context,
                porting::shared_ptr<StateContext>& stateContext,
                IDocumentRequesterProgressNotificator* notifier,
                const porting::uint64_t maximumDocumentSize,
                const porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders)
            : m_urlState(urlState)
            , m_context(context)
            , m_deliveryQueue(stateContext->m_deliveryQueue)
            , m_segmenterProvider(stateContext->m_segmenterProvider)
            , m_notificator(notifier)
            , m_maximumDocumentSize(maximumDocumentSize)
            , m_sessionType(stateContext->getSessionConfig()._sessionType)
            , m_RequestedPrivateHeaders(requestedPrivateHeaders)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "Reload"; }

        virtual void operator()(IDelayedEventQueue* eq);
    };

    struct ARefreshSubchannels : public Action {
        porting::shared_ptr<Protocol> m_protocol;

        ARefreshSubchannels(porting::shared_ptr<Protocol>& protocol) : m_protocol(protocol) {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "RefreshSubchannels"; }
            
        void operator()(IDelayedEventQueue* eq);
    };

    struct ANetworkOffPeriod : public Action {
        porting::shared_ptr<Protocol> m_protocol;

        ANetworkOffPeriod(porting::shared_ptr<Protocol>& protocol) : m_protocol(protocol) {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "NetworkOffPeriod"; }
            
        void operator()(IDelayedEventQueue* eq);
    };

    struct ADeliveryModeChange : public Action {
        porting::shared_ptr<Protocol> m_protocol;
        const ABR_DELIVERY_MODE m_deliveryMode;

        ADeliveryModeChange(porting::shared_ptr<Protocol>& protocol, ABR_DELIVERY_MODE mode)
            : m_protocol(protocol)
            , m_deliveryMode(mode)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "DeliveryModeChange"; }
            
        void operator()(IDelayedEventQueue* eq);
    };

    struct ADispatchFrame : public Action {
        porting::shared_ptr<Protocol> m_protocol;
        const HttpHandleWrapper::Ptr& m_handle;

        ADispatchFrame(porting::shared_ptr<Protocol>& protocol, const HttpHandleWrapper::Ptr& h)
            : m_protocol(protocol),
            m_handle(h)
        { 
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "ADispatchFrame"; }

        void operator()(IDelayedEventQueue* eq);
    };

    struct ARaiseStatus: public Action {
        ABR_STATUS m_status;
        ARaiseStatus(ABR_STATUS status) : m_status(status) {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "ARaiseStatus"; }

        void operator()(AsyncInterfaceRequester* air);
    };

    struct AQueuePendingSeek : public Action
    {
        porting::shared_ptr<ExSeekRequest> m_seekRequest;

        AQueuePendingSeek(porting::shared_ptr<ExSeekRequest> seekRequest) : m_seekRequest(seekRequest)
        {
            LOG_LOW("Created Action " + getName());
        }

        virtual const porting::string getName() const { return "QueuePendingSeek"; }

        virtual void operator()(IDelayedEventQueue *eq) {
            eq->queueEvent(m_seekRequest);
        }
    };
}

#endif // CONTENTACTIONS_H
