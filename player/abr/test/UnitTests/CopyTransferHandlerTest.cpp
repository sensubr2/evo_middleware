/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "gtest/gtest.h"

#include "CopyTransferHandler.h"

#include "AsyncCallbackHelper.h"

#include "SystemCounter.h"

#include "ContentEvents.h"
#include "ContentEventVisitor.h"

namespace abr {

class NullTimeoutModel : public TimeoutModel
{
    virtual bool internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize) { return false; }
    virtual DurationMs internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) { return 1000000; }
public:
    NullTimeoutModel(const AbsoluteTimeValue& startTime) : TimeoutModel(startTime) {}
};

class CopyTransferHandlerTest 
    : public ::testing::Test
    , public NullAsyncDownloadClient
    , public SystemCounterCallback
    , public IEventQueue
    , public EventVisitor
{
public:
    CopyTransferHandlerTest();
    ~CopyTransferHandlerTest();
    
    virtual bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) { 
        lastDisplayPts = ABR_PTS_90_KHZ_UNDEFINED;
        return true;
    }
    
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
    

    virtual void queueEvent(const porting::shared_ptr<Event>& event) {
        event->accept(*this);
    }

    virtual EventResult unhandled(Event& event) {
        // ignore or fail test?
        return EventResult();
    }

    void checkEvent(ETransferRedirected& event) {
        ASSERT_TRUE(m_expectRedirect);
        EXPECT_EQ(m_expectedRedirectionUrl, event.m_newLocation);
        m_calledRequestRedirected = true;
    }
    void checkEvent(EDocumentTransferComplete& event) {
        ASSERT_FALSE(m_expectRedirect);
        EXPECT_TRUE(m_expectedDownload.size() == event.getDocument().size());
        EXPECT_TRUE(m_expectedDownload == event.getDocument());
        m_calledDocumentTransferComplete = true;
    }
    void checkEvent(EDocumentTransferFailed& event) {
        ASSERT_FALSE(m_expectRedirect);
        EXPECT_TRUE(m_expectedDownload.empty());
        EXPECT_EQ(m_expectedFailureReason, event.getCompletionReason());
        m_calledDocumentTransferFailed = true;
    }
    
    virtual EventResult visit(ETransferRedirected& event) {
        checkEvent(event);
        return EventResult();
    }

    virtual EventResult visit(EDocumentTransferComplete& event) {
        checkEvent(event);
        return EventResult();
    }
    
    virtual EventResult visit(EDocumentTransferFailed& event) {
        checkEvent(event);
        return EventResult();
    }

    virtual void queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event) {
        queueEvent(event);
    };

    AbsoluteTimeValue now() {
        return m_systemCounter.get();
    }
    
    // Events we don't expect in this test

    virtual EventResult visit(ExSetUrl& event) { return unhandled(event); }
    virtual EventResult visit(ExSeekRequest& event) { return unhandled(event); }
    virtual EventResult visit(ExQueryAttainedPosition& event) { return unhandled(event); }
    virtual EventResult visit(ExQueryCurrentPosition& event) { return unhandled(event); }
    virtual EventResult visit(ExGracefulStop& event) { return unhandled(event); }
    virtual EventResult visit(ERetrySetUrl& event) { return unhandled(event); }
    virtual EventResult visit(ECancelAllTransfers& event) { return unhandled(event); }
    virtual EventResult visit(EProtocolSelectionComplete& event) { return unhandled(event); }
    virtual EventResult visit(ETuneComplete& event) { return unhandled(event); }
    virtual EventResult visit(ExLicenseAcquired& event) { return unhandled(event); }
    virtual EventResult visit(EPositionComplete& event) { return unhandled(event); }
    virtual EventResult visit(EEndOfStream& event) { return unhandled(event); }
    virtual EventResult visit(EStartDocumentTransfer& event) { return unhandled(event); }
    virtual EventResult visit(EStartFragmentTransfer& event) { return unhandled(event); }
    virtual EventResult visit(ETimeoutCheck& event) { return unhandled(event); }
    virtual EventResult visit(ECancelSingleTransfer& event) { return unhandled(event); }
    virtual EventResult visit(EPreprocessComplete& event) { return unhandled(event); }
    virtual EventResult visit(ExRefreshSubchannels& event) { return unhandled(event); }
    virtual EventResult visit(ExRefreshStreams& event) { return unhandled(event); }
    virtual EventResult visit(EReloadPlaylist& event) { return unhandled(event); }
    virtual EventResult visit(ENetworkOffPeriod& event) { return unhandled(event); }

    virtual EventResult visit(EFragmentPieceReceived& event) { return unhandled(event); }
    virtual EventResult visit(EFragmentTransferComplete& event) { return unhandled(event); }
    virtual EventResult visit(EFragmentTransferFailed& event) { return unhandled(event); }
    virtual EventResult visit(ECheckCancelCompletion& event) { return unhandled(event); }
    virtual EventResult visit(EDispatchFrame& event) { return unhandled(event); }
    virtual EventResult visit(ExDeliveryModeChange & event) { return unhandled(event); }
    virtual EventResult visit(ExSetSeekBounds& event) { return unhandled(event); }
    virtual EventResult visit(EResetRedirection& event) { return unhandled(event); }
    virtual EventResult visit(ExQueryIframeDetails& event) { return unhandled(event); }

protected:
    porting::shared_ptr<TransferHandler> m_handler;
    ABR_HTTP_HANDLE m_handle;
    SystemCounter m_systemCounter;

    porting::map<porting::string, porting::string> m_headerMap;
    Primitive<bool> m_expectRedirect;
    porting::string m_expectedRedirectionUrl;
    porting::vector<char> m_expectedDownload;
    Primitive<ABR_ASYNC_RESULT, ABR_ASYNC_RESULT_COMPLETE> m_expectedFailureReason;

    Primitive<bool> m_calledRequestRedirected;
    Primitive<bool> m_calledDocumentTransferComplete;
    Primitive<bool> m_calledDocumentTransferFailed;
};

CopyTransferHandlerTest::CopyTransferHandlerTest() : m_handle(ABR_INVALID_HTTP_HANDLE), m_systemCounter(this) {
    porting::auto_ptr<TimeoutModel> timeout(new NullTimeoutModel(0));
    porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders(new porting::vector<porting::string>);
    HttpHandleWrapper::Ptr httpHandle = HttpHandleWrapper::create(*this, VideoMemoryPool, 10000000, 0);
    m_handler = porting::shared_ptr<TransferHandler>(new CopyTransferHandler(httpHandle, timeout, *this, NULL, -1, requestedPrivateHeaders));
    m_handle = httpHandle->getHttpHandle();
}

CopyTransferHandlerTest::~CopyTransferHandlerTest() {
}

// handle various response codes
TEST_F(CopyTransferHandlerTest, GotHeaders) {
    // errors, abort request
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 500, 0));
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 404, 0));
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 401, 0));
    
    // success, continue request
    EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, 0));
    EXPECT_NE(0u, m_handler->responseReceived(m_handle, 206, 0));
    
    // redirects, abort request
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 302, 0));
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 307, 0));
}

// check redirect callback is called with correct url
TEST_F(CopyTransferHandlerTest, DoRedirect) {
    m_handler->beginTransfer(now());
    m_expectRedirect = true;
    m_expectedRedirectionUrl = "http://new.example.com";
    m_headerMap["Location"] = m_expectedRedirectionUrl;
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 307, 0));
    m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_CANCELLED, now());
    EXPECT_EQ(true, m_calledRequestRedirected);
}

// successful download with no data
TEST_F(CopyTransferHandlerTest, EmptyDownload) {
    m_handler->beginTransfer(now());
    EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, 0));
    m_expectedDownload.clear();
    m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_COMPLETE, now());
    EXPECT_EQ(true, m_calledDocumentTransferComplete);
}

// successful download, in pieces
TEST_F(CopyTransferHandlerTest, SuccessfulDownload) {
    m_handler->beginTransfer(now());

    unsigned char line1[] = "Test Document\n";
    unsigned char line2[] = "Line 2\n";
    unsigned char line3[] = "Third line\n";
    unsigned char line4[] = "Last line";

    porting::string doc = porting::string(reinterpret_cast<char*>(line1))
        + reinterpret_cast<char*>(line2)
        + reinterpret_cast<char*>(line3)
        + reinterpret_cast<char*>(line4);
    EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, 0));
    ABR_HTTP_TRANSFER_PIECE piece1 = {line1, strlen(reinterpret_cast<char*>(line1))};
    ABR_HTTP_TRANSFER_PIECE piece2 = {line2, strlen(reinterpret_cast<char*>(line2))};
    ABR_HTTP_TRANSFER_PIECE piece3 = {line3, strlen(reinterpret_cast<char*>(line3))};
    ABR_HTTP_TRANSFER_PIECE piece4 = {line4, strlen(reinterpret_cast<char*>(line4))};

    m_handler->dataReceived(m_handle, &piece1, ABR_ASYNC_PROGRESS_IO_PENDING, 0);
    m_handler->dataReceived(m_handle, &piece2, ABR_ASYNC_PROGRESS_IO_PENDING, 0);
    m_handler->dataReceived(m_handle, &piece3, ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME, 0);
    m_handler->dataReceived(m_handle, &piece4, ABR_ASYNC_PROGRESS_IO_PENDING, 0);

    m_expectedDownload.assign(doc.begin(), doc.end());
    m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_COMPLETE, now());
    EXPECT_EQ(true, m_calledDocumentTransferComplete);
}

// failed download calls failure callback
TEST_F(CopyTransferHandlerTest, FailedDnsLookup) {
    m_handler->beginTransfer(now());

    m_expectedFailureReason = ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED;
    m_handler->transferComplete(m_handle, m_expectedFailureReason, now());
    EXPECT_EQ(true, m_calledDocumentTransferFailed);
}

// failed download calls failure callback
TEST_F(CopyTransferHandlerTest, FailedServerError) {
    m_handler->beginTransfer(now());

    m_expectedFailureReason = ABR_ASYNC_RESULT_SERVER_UNREACHABLE;
    EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 404, 0));
    m_handler->transferComplete(m_handle, m_expectedFailureReason, now());
    EXPECT_EQ(true, m_calledDocumentTransferFailed);
}

}
