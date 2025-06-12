/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef STATEOPERATIONSTESTS_H
#define STATEOPERATIONSTESTS_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "gtest/gtest.h"
#include "PortableObjects.h"
#include "AsyncCallbackHelper.h"
#include "ContentEventVisitor.h"
#include "SystemCounter.h"
#include "ContentStateContext.h"
#include "ContentActions.h"
#include "ContentStateIdle.h"
#include "ContentStatePositioning.h"
#include "ContentStateStreaming.h"
#include "ContentStateTuning.h"
#include "ContentStateCancelling.h"
#include "ContentStateReload.h"
#include "ContentStateStopping.h"
#include "ContentStateSeekableIdle.h"
#include "ContentStateShutdown.h"
#include "ContentReceiver.h"
#include "TestUrlBuilder.h"
#include "HlsProtocol.h"
#include "ProtocolSelector.h"
#include "MockCallbacks.h"

namespace abr {

    class TestContentReceiver : public ContentReceiver {
    public:
        TestContentReceiver(HttpAsyncDownloadClient &client,
                            SystemCounter &systemCounter,
                            DeliveryMode& deliveryMode,
                            BaseDeliveryQueue& deliveryQueue,
                            ChunkSegmenterProvider& segmenterProvider,
                            AsyncBridgeCallbacks& asyncBridgeCallback,
                            ISessionData& config)

            : ContentReceiver(config,
                                client,
                                HttpMemoryPoolSize(10000000, 0),
                                systemCounter,
                                m_nullBandwidthPolicy,
                                m_nullTimeoutPolicy,
                                deliveryMode,
                                deliveryQueue,
                                segmenterProvider,
                                asyncBridgeCallback)
        {
        }

        porting::shared_ptr<CancellableWorkFunctor> queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event) {
            m_delay = delay;
            m_lastEventNameQueued = event->getName();
            m_eventsQueued++;
            porting::shared_ptr<CancellableWorkFunctor> dummyFunctor;
            dummyFunctor.reset(new TestCancellableWorkFunctor);
            return dummyFunctor;
        }

        void queueEvent(const porting::shared_ptr<Event>& event) {
            ContentReceiver::queueEvent(event);
            m_lastEventNameQueued = event->getName();
            m_eventsQueued++;
            m_nextEvent = event;
        }

        void handleEvent(porting::shared_ptr<Event>& event) {
            if(event->getName() != "ExQueryIframeDetails") {
              ContentReceiver::handleEvent(event);
              isBaseHandleEventCalled = true;
            }
        }

        Primitive<bool,false> isBaseHandleEventCalled;
        porting::string m_lastEventNameQueued;
        DurationMs m_delay;
        Primitive<int> m_eventsQueued;
        NullBaseBandwidthPolicy m_nullBandwidthPolicy;
        NullTimeoutPolicy m_nullTimeoutPolicy;
        porting::shared_ptr<Event> m_nextEvent;
    };

    class TestDocumentRequesterProgressNotificator : public IDocumentRequesterProgressNotificator {
    public:
        Primitive<bool, false> notificatorCalled;
        Primitive<bool, false> requestFailed;

        void documentTransferStarting(const AbsoluteTimeValue startTime) {
        }
        void documentTransferComplete(const AbsoluteTimeValue completionTime, const porting::vector<char>& document, const porting::string& responseTime, const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders) {
            notificatorCalled = true;
        }
        void documentTransferFailed(const AbsoluteTimeValue completionTime, ABR_ASYNC_RESULT reason, int statusCode) {
            notificatorCalled = true;
            requestFailed = true;
        }
    };

    class HlsProtocolDocumentRequesterProgressNotificator : public IDocumentRequesterProgressNotificator {
    public:
        HlsProtocolDocumentRequesterProgressNotificator(porting::shared_ptr<HlsProtocol>& protocol)
            : m_protocol(protocol) {
        }
        void documentTransferStarting(const AbsoluteTimeValue startTime) {
            m_protocol->documentTransferStarting(startTime, ABR_STREAM_VIDEO);
        }
        void documentTransferComplete(const AbsoluteTimeValue completionTime, const porting::vector<char>& document, const porting::string& responseTime, const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders) {
            m_protocol->documentTransferComplete(completionTime, document, ABR_STREAM_VIDEO, responseTime, customPrivateHeaders);
        }
        void documentTransferFailed(const AbsoluteTimeValue completionTime, ABR_ASYNC_RESULT reason, int statusCode) {
            m_protocol->documentTransferFailed(completionTime, reason, statusCode, ABR_STREAM_VIDEO);
        }
        porting::shared_ptr<HlsProtocol> m_protocol;
    };

    struct HlsProtocolFragmentNotificator: public IFragmentRequesterProgressNotificator {
    public:
        HlsProtocolFragmentNotificator(porting::shared_ptr<HlsProtocol>& protocol)
            : m_protocol(protocol) {
        }
        virtual porting::shared_ptr<SegmentCount> getSegmentCount() const {
            return porting::shared_ptr<SegmentCount>(new SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
        }

        void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime) {
            m_protocol->fragmentTransferStarting(arrivedTime, ABR_STREAM_VIDEO);
        }

        bool handleNextPiece(const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo, const Pts90KHzValue referencePts, const int preprocessResult) {
            return m_protocol->handleNextPiece(arrivedTime, preProcessingInfo, referencePts, ABR_STREAM_VIDEO, preprocessResult);
        }

        void fragmentTransferComplete(const AbsoluteTimeValue arrivedTime, const HttpHandleWrapper::Ptr& handle,
            const porting::vector<ABR_HTTP_TRANSFER_PIECE>& fragment, const BitsPerSecond transferRate, const BitsPerSecond xBitrate,
            const Padding& padding, const porting::shared_ptr<CsmLicense>& csmLicense, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised) {

            m_protocol->handleCsmLicence(arrivedTime, ABR_STREAM_VIDEO, csmLicense);
            m_protocol->fragmentTransferComplete(arrivedTime, handle, fragment, ABR_STREAM_VIDEO, transferRate, xBitrate, padding, ivOverride);
        }

        void fragmentTransferFailed(const AbsoluteTimeValue arrivedTime, const HttpHandleWrapper::Ptr& handle, ABR_ASYNC_RESULT reason, int statusCode, const porting::shared_ptr<CsmLicense>& csmLicense, bool fragmentSizeIssue = false) {

            m_protocol->handleCsmLicence(arrivedTime, ABR_STREAM_VIDEO, csmLicense);
            m_protocol->fragmentTransferFailed(arrivedTime, handle, reason, statusCode, ABR_STREAM_VIDEO);
        }

        virtual bool requestUpdatesObservedTransferRate() const {
            return m_protocol->requestUpdatesObservedTransferRate(ABR_STREAM_VIDEO);
        }
        virtual DurationMs requestFixedTimeoutDuration() const {
            return m_protocol->requestFixedTimeoutDuration(ABR_STREAM_VIDEO);
        }

        virtual void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) {
            m_protocol->addStreamDetails(streamDetails);
        }

        porting::shared_ptr<HlsProtocol> m_protocol;
    };

    struct ActionExpectation {
        ABR_ASYNC_RESULT failureReason;
        int eventsQueued;
        int statusCode;
        ABR_STATUS status;
        DurationMs delay;
        porting::string lastEventNameQueued;

        ActionExpectation(ABR_ASYNC_RESULT _failureReason, int _eventsQueued, int _statusCode, ABR_STATUS _status, DurationMs _delay, porting::string _lastEventNameQueued)
            : failureReason(_failureReason), eventsQueued(_eventsQueued), statusCode(_statusCode) , status(_status), delay(_delay), lastEventNameQueued(_lastEventNameQueued) {
        }
    };

    class TestDeliveryQueue : public NullDeliveryQueue {
    public:
        virtual void publish(porting::shared_ptr<Chunk> &chunk) {
            if(chunk->isFlushTrigger()) {
                // Retrieve the flushing chunk specifics
                SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
                flushContext.notifyComplete();
            } else if(chunk->isSendInfoType()) {
                // don't store these
            } else {
                m_chunk = chunk;
            }
        }
        porting::shared_ptr<Chunk> m_chunk;
    };

    class TestFragmentRequester: public NullFragmentRequester {
    public:
        virtual void beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo,
            porting::string referenceId)
        {
            m_preprocessInfo.clone(preprocessInfo);
        }

        virtual porting::shared_ptr<CancellableWorkFunctor> deferredFragmentTransfer(MemoryPoolType pool,const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
            porting::string referenceId)
        {
            m_preprocessInfo.clone(preprocessInfo);
            return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
        }

        PreprocessInfo m_preprocessInfo;
    };

    class StateOperationsTests
        : public ::testing::Test
        , public NullAsyncBridge
        , public NullAsyncDownloadClient
        , public TestDeliveryQueue
        , public NullChunkSegmenterProvider
        , public TestFragmentRequester
        , public NullDocumentRequester
        , public NullEventQueue
        , public TestDocumentRequesterProgressNotificator
        , public NullBaseBandwidthPolicy
        , public NullTimeoutPolicy
    {
    public:

        int m_countReceived;
        porting::shared_ptr<abr::CancellableWorkFunctor> m_item;
        StateOperationsTests();
        void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {}
        void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {}
        RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus);
        void checkQueuedAction(const porting::shared_ptr<ActionExpectation>& actionExpectation);

        void receiveWorkThreadItems() {
            porting::shared_ptr<abr::CancellableWorkFunctor> item;
            m_countReceived = 0;
            m_cr.m_workThread.receive(item);
            m_item = item;
            ++m_countReceived;
            while(m_cr.m_workThread.receive(item)) {
                ++m_countReceived;
            }
        }
        void pauseWorkThread() {
            m_cr.m_workThread.pause();
        }

        void checkResults(){
            EXPECT_EQ(3, m_countReceived);
            (*m_item)();
            EXPECT_FALSE(m_cr.isBaseHandleEventCalled);
        }

        NullChunkSegmenterProvider m_segmenterProvider;
        porting::shared_ptr<StateContext> m_dummyCtx;
        porting::shared_ptr<ContentDirector> m_contentDirector;
        SystemCounter m_systemCounter;
        ConfigStruct m_config;
        DeliveryMode m_deliveryMode;
        TestContentReceiver m_cr;
        TestUrlBuilder::Helper m_helper;
        porting::shared_ptr<Protocol> m_protocol;
        DeliveryPositionStorage m_deliveryPosition;
        ABR_URI_LIST m_uriList;
        Primitive<int, 0> m_uriDetailsCallbackCount;

        EventResult startDownload(IdleState *idleState);

        void handleSegmentUriDetails(const ABR_URI_LIST* uriList) {
            m_uriList._uriList = uriList->_uriList;
            m_uriList._uriListCount = uriList->_uriListCount;
            m_uriDetailsCallbackCount++;
        }

	void checkEmptyUriCallbackResult(ContentState& contentState, int expectedUriDetailsCallbackCount) {

            ExQueryIframeDetails queryIframeDetails;
            contentState.visit(queryIframeDetails);
            EXPECT_EQ(expectedUriDetailsCallbackCount, m_uriDetailsCallbackCount);
            EXPECT_TRUE(m_uriList._uriList == NULL);
            EXPECT_EQ(0UL, m_uriList._uriListCount);
        }

        DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() { return &m_deliveryPosition; }

        SyncContextFactory m_flushContextFactory;
    };

}

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // STATEOPERATIONSTESTS_H
