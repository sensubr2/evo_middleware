/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FRAGMENTTRANSFERHANDLERTEST_H
#define FRAGMENTTRANSFERHANDLERTEST_H

#include "gtest/gtest.h"
#include "PortableObjects.h"
#include "AsyncCallbackHelper.h"
#include "FragmentTransferHandler.h"
#include "ContentEventVisitor.h"

#include "SystemCounter.h"

namespace abr {

    class FragmentTransferAsyncDownloadClient : public NullAsyncDownloadClient {
    public:
        virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue) {
            porting::map<porting::string, porting::string>::iterator it = m_headerMap.find(headerField);
            if(it != m_headerMap.end()) {
                if(responseValue != NULL) {
                    *responseValue = it->second.c_str();
                }
                return ABR_HEADER_PRESENT;
            }
            return ABR_HEADER_MISSING;
        }

    protected:
        porting::map<porting::string, porting::string> m_headerMap;
    };

    class FragmentTransferHandlerTest: public ::testing::Test,
            public SystemCounterCallback,
            public FragmentTransferAsyncDownloadClient,
            public IEventQueue,
            public EventVisitor
    {
        public:

        SystemCounter m_systemCounter;
        porting::auto_ptr<IFragmentRequesterProgressNotificator> m_requesterProgressNotificator;
        PreprocessInfo m_preprocesInfo;
        Primitive<ABR_PTS_90_KHZ> m_time;

        porting::auto_ptr<TimeoutModel> m_timeoutModel;

        virtual bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) {
            lastDisplayPts = m_time;
            return true;
        }

        AbsoluteTimeValue now() {
            return m_systemCounter.get();
        }

        porting::auto_ptr<IFragmentRequesterProgressNotificator> getRequesterProgressNotificator();
        porting::auto_ptr<TimeoutModel> getTimeoutModel();

        porting::shared_ptr<TransferHandler> m_handler;
        ABR_HTTP_HANDLE m_handle;

        Primitive<bool, false> m_transferCompleted;
        Primitive<bool, false> m_transferFailed;
        Primitive<bool, false> m_transferCancelled;
        Primitive<bool, false> m_continueAfterNextSegmentCalled;

        porting::vector<ABR_HTTP_TRANSFER_PIECE> m_currentFragment;

        FragmentTransferHandlerTest();

        virtual EventResult unhandled(Event& event);

        void check(EFragmentPieceReceived& event);
        void check(EFragmentTransferComplete& event);
        void check(EFragmentTransferFailed& event);

        virtual EventResult visit(EFragmentPieceReceived& event);
        virtual EventResult visit(EFragmentTransferComplete& event);
        virtual EventResult visit(EFragmentTransferFailed& event);

        virtual void queueEvent(const porting::shared_ptr<Event>& event);
        virtual void queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event) {
            queueEvent(event);
        };

        // Events we don't expect in this test

        virtual EventResult visit(ExSetUrl& event) { return unhandled(event); }
        virtual EventResult visit(ExSeekRequest& event) { return unhandled(event); }
        virtual EventResult visit(ExQueryAttainedPosition& event) { return unhandled(event); }
        virtual EventResult visit(ExQueryCurrentPosition& event) { return unhandled(event); }
        virtual EventResult visit(ExGracefulStop& event) { return unhandled(event); }
        virtual EventResult visit(ERetrySetUrl& event) { return unhandled(event); }
        virtual EventResult visit(ECancelAllTransfers& event) { return unhandled(event); }
        virtual EventResult visit(ExRefreshSubchannels& event) { return unhandled(event); }
        virtual EventResult visit(ExRefreshStreams& event) { return unhandled(event); }
        virtual EventResult visit(EProtocolSelectionComplete& event) { return unhandled(event); }
        virtual EventResult visit(ETuneComplete& event) { return unhandled(event); }
        virtual EventResult visit(ExLicenseAcquired& event) { return unhandled(event); }
        virtual EventResult visit(EPositionComplete& event) { return unhandled(event); }
        virtual EventResult visit(EEndOfStream& event) { return unhandled(event); }
        virtual EventResult visit(EStartDocumentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(EStartFragmentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(ETransferRedirected& event) { return unhandled(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return unhandled(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return unhandled(event); }
        virtual EventResult visit(EDocumentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EDocumentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return unhandled(event); }
        virtual EventResult visit(EReloadPlaylist& event) { return unhandled(event); }
        virtual EventResult visit(ENetworkOffPeriod& event) { return unhandled(event); }
        virtual EventResult visit(ECheckCancelCompletion& event) { return unhandled(event); }
        virtual EventResult visit(EDispatchFrame& event) { return unhandled(event); }
        virtual EventResult visit(ExDeliveryModeChange & event) { return unhandled(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return unhandled(event); }
        virtual EventResult visit(EResetRedirection& event) { return unhandled(event); }
        virtual EventResult visit(ExQueryIframeDetails& event) { return unhandled(event); }

        void addHeader(const std::string& header, const std::string& value);

        void checkContentLengthInResponseHeader(const uint64_t& expectedValue);
        void checkBitrateInResponseHeader(const BitsPerSecond expectedValue);
        void checkVgdrmLicenseInResponseHeader(const std::string& expectedValue);
        void checkPtsInResponseHeader(const ABR_PTS_90_KHZ expectedValue);
        void checkIvOverrideInResponseHeader(const std::string& expectedValue);
        void checkDiscontinuityRaisedInResponseHeader(const bool expectedValue);
        void checkInternalCancelFragmentSizeIssue(const bool expectedValue);

        void updateHttpHandler(size_t maxSize, unsigned int payloadThreshold);
    };

}
#endif // FRAGMENTTRANSFERHANDLERTEST_H
