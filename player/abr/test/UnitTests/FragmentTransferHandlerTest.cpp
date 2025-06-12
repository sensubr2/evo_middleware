/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "FragmentTransferHandlerTest.h"
#include "ContentEvents.h"
#include "TrickModeConfiguration.h"

namespace abr {

    FragmentTransferHandlerTest::FragmentTransferHandlerTest() : m_systemCounter(this), m_handle(ABR_INVALID_HTTP_HANDLE) {

        m_preprocesInfo.applySectionInfoFlag(ABR_FIRST_ENCRYPTED_SECTION);
        m_requesterProgressNotificator = getRequesterProgressNotificator();
        m_timeoutModel = getTimeoutModel();
        HttpHandleWrapper::Ptr handle = HttpHandleWrapper::create(*this, VideoMemoryPool, 10000000, 0);
        trick_mode::TrickModeConfiguration tm;
        m_handler = porting::shared_ptr<TransferHandler>(new FragmentTransferHandler(handle, m_timeoutModel, *this, m_requesterProgressNotificator.get(), m_preprocesInfo, tm, 1000, ABR_DELIVERY_MODE_DELIVERING));
        m_handle = handle->getHttpHandle();
    }

    void FragmentTransferHandlerTest::queueEvent(const porting::shared_ptr<Event>& event) {
        event->accept(*this);
    }

    EventResult FragmentTransferHandlerTest::unhandled(Event& event) {
        // ignore or fail test?
        return EventResult();
    }

    void FragmentTransferHandlerTest::check(EFragmentPieceReceived& event) {
        
        // check that the first fragment piece gets the ABR_FIRST_ENCRYPTED_SECTION flag sent through and other fragment pieces get the ABR_MIDDLE_ENCRYPTED_SECTION flag
        // the state machine is responsible for setting the ABR_LAST_ENCRYPTED_SECTION flag for the last piece once the transfer has finished
        if(m_currentFragment.size() == 1) {
            EXPECT_EQ(ABR_FIRST_ENCRYPTED_SECTION, event.m_context.m_preProcessingInfo.getSectionInfoFlag());
        } else {
            EXPECT_EQ(ABR_MIDDLE_ENCRYPTED_SECTION, event.m_context.m_preProcessingInfo.getSectionInfoFlag());
        }

        if (!event.m_context.m_notificator->handleNextPiece(event.m_context.m_arriveTime,
                                                          event.m_context.m_preProcessingInfo,
                                                          Pts90KHzValue(),
                                                          PREPROCESSING_SUCCESSFUL)) {
        //    cancelAsyncHttpRequest(event.m_context.m_handle);
        }
    }

    void FragmentTransferHandlerTest::check(EFragmentTransferComplete& event) {
        ASSERT_EQ(m_currentFragment.size(),event.getFragment().size());
        for (unsigned i = 0; i < event.getFragment().size(); ++i) {
            ASSERT_EQ(m_currentFragment[i].dataByteCount,event.getFragment()[i].dataByteCount);
            EXPECT_EQ(0,memcmp(m_currentFragment[i].data, event.getFragment()[i].data,event.getFragment()[i].dataByteCount));
        }
        m_transferCompleted = true;
    }

    void FragmentTransferHandlerTest::check(EFragmentTransferFailed& event) {
        EXPECT_NE(ABR_ASYNC_RESULT_COMPLETE,event.getCompletionReason());
        ASSERT_EQ(m_currentFragment.size(),event.getFragment().size());
        for (unsigned i = 0; i < event.getFragment().size(); ++i) {
            ASSERT_EQ(m_currentFragment[i].dataByteCount,event.getFragment()[i].dataByteCount);
            EXPECT_EQ(0,memcmp(m_currentFragment[i].data, event.getFragment()[i].data,event.getFragment()[i].dataByteCount));
        }
        if (event.getCompletionReason() == ABR_ASYNC_RESULT_CANCELLED ) {
            m_transferCancelled = true;
        } else {
            m_transferFailed = true;
        }
    }

    EventResult FragmentTransferHandlerTest::visit(EFragmentPieceReceived& event) {
        check(event);
        return EventResult();
    }

    EventResult FragmentTransferHandlerTest::visit(EFragmentTransferComplete& event) {
        check(event);
        return EventResult();
    }

    EventResult FragmentTransferHandlerTest::visit(EFragmentTransferFailed& event) {
        check(event);
        return EventResult();
    }

    void FragmentTransferHandlerTest::addHeader(const std::string& header, const std::string& value) {
        m_headerMap[header] = value;
    }

    void FragmentTransferHandlerTest::checkContentLengthInResponseHeader(const uint64_t& expectedValue) {
        EXPECT_EQ(m_handler->m_contentLength, expectedValue);
    }

    void FragmentTransferHandlerTest::checkBitrateInResponseHeader(const BitsPerSecond expectedValue) {
        EXPECT_EQ(static_cast<FragmentTransferHandler*>(m_handler.get())->m_xbitrate, expectedValue);
    }

    void FragmentTransferHandlerTest::checkVgdrmLicenseInResponseHeader(const std::string& expectedValue) {
        bool licenseUsed;
        EXPECT_EQ(static_cast<FragmentTransferHandler*>(m_handler.get())->m_vgdrm_license->getLicenseForStartOfChunk(licenseUsed), expectedValue);
    }

    void FragmentTransferHandlerTest::checkPtsInResponseHeader(const ABR_PTS_90_KHZ expectedValue) {
        EXPECT_EQ(static_cast<FragmentTransferHandler*>(m_handler.get())->m_preProcessInfo.getReferencePts(), expectedValue);
    }

    void FragmentTransferHandlerTest::checkIvOverrideInResponseHeader(const std::string& expectedValue) {
        EXPECT_EQ(static_cast<FragmentTransferHandler*>(m_handler.get())->m_ivOverride.toString(), expectedValue);
    }

    void FragmentTransferHandlerTest::checkDiscontinuityRaisedInResponseHeader(const bool expectedValue) {
        EXPECT_EQ(static_cast<FragmentTransferHandler*>(m_handler.get())->m_httpDiscontinuityRaised, expectedValue);
    }

    void FragmentTransferHandlerTest::checkInternalCancelFragmentSizeIssue(const bool expectedValue) {
        EXPECT_EQ(m_handler->m_internalCancelFragmentSizeIssue, expectedValue);
    }

    void FragmentTransferHandlerTest::updateHttpHandler(size_t maxSize, unsigned int payloadThreshold) {
        HttpHandleWrapper::Ptr handle = HttpHandleWrapper::create(*this, VideoMemoryPool, maxSize, payloadThreshold);
        m_handler->m_httpClientHandle = handle;
        m_handle = handle->getHttpHandle();
        EXPECT_EQ(m_handler->m_httpClientHandle->getPayloadThreshold(), payloadThreshold);
    }

    porting::auto_ptr<IFragmentRequesterProgressNotificator> FragmentTransferHandlerTest::getRequesterProgressNotificator() {
        class Notificator: public IFragmentRequesterProgressNotificator {
            FragmentTransferHandlerTest& self;
        public:
            Notificator(FragmentTransferHandlerTest& test):self(test){}

            virtual porting::shared_ptr<SegmentCount> getSegmentCount() const {
                return porting::shared_ptr<SegmentCount>(new SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
            }

            virtual void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime) {}

            bool handleNextPiece(const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo, const Pts90KHzValue referencePts, const int preprocessResult) {
                return self.m_continueAfterNextSegmentCalled;
            }

            void fragmentTransferComplete(const AbsoluteTimeValue arrivedTime, const HttpHandleWrapper::Ptr& handle, 
                const porting::vector<ABR_HTTP_TRANSFER_PIECE>& fragment, const BitsPerSecond transferRate, const BitsPerSecond xBitrate, const Padding& padding, const porting::shared_ptr<CsmLicense>& csmLicense, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised) {

            }

            void fragmentTransferFailed(const AbsoluteTimeValue arrivedTime, const HttpHandleWrapper::Ptr& handle, ABR_ASYNC_RESULT reason, int statusCode, const porting::shared_ptr<CsmLicense>& csmLicense, bool fragmentSizeIssue = false) {

            }

            virtual bool requestUpdatesObservedTransferRate() const { return true; }
            virtual DurationMs requestFixedTimeoutDuration() const { return 30 * MILLISECONDS_IN_SECOND; }
            
            virtual void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) {}
        };
        return porting::auto_ptr<IFragmentRequesterProgressNotificator>(new Notificator(*this));
    }

    porting::auto_ptr<TimeoutModel> FragmentTransferHandlerTest::getTimeoutModel() {
        class NullTimeoutModel : public TimeoutModel
        {
            virtual bool internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize) { return false; }
            virtual DurationMs internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) { return 1000000; }
        public:
            NullTimeoutModel(const AbsoluteTimeValue& startTime) : TimeoutModel(startTime) {}
        };
        return porting::auto_ptr<TimeoutModel>(new NullTimeoutModel(0));
    }

    TEST_F(FragmentTransferHandlerTest, happyPathTransfer) {

        m_handler->beginTransfer(now());

        addHeader(TransferHandler::X_BITRATE, "1000");
        addHeader(TransferHandler::X_VGDRM_License, "fakeLicense");
        addHeader(TransferHandler::X_VGDRM_PTS, "50000");
        addHeader(TransferHandler::X_VGConnect_IV, "0x0123456789ABCDEF");
        addHeader(TransferHandler::X_HN_Discontinuity, "true");

        unsigned char line1[] = "this is the begining of a fake video segment";
        unsigned char line2[] = "another block of data for the same video segment";
        unsigned char line3[] = "this block will be spit";
        unsigned char line4[] = "in two calls but treated as one block";
        unsigned char line5[] = "this is the end of the video segment";

        ABR_HTTP_TRANSFER_PIECE fragment[] = {
            {line1, strlen(reinterpret_cast<char*>(line1))},
            {line2, strlen(reinterpret_cast<char*>(line2))},
            {line3, strlen(reinterpret_cast<char*>(line3))},
            {line4, strlen(reinterpret_cast<char*>(line4))},
            {line5, strlen(reinterpret_cast<char*>(line5))},
        };
        size_t size = 0;
        for (int i = 0 ; i < 5; ++i) {
            size += fragment[i].dataByteCount;
        }
        
        EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, now()));

        checkContentLengthInResponseHeader(0);
        checkBitrateInResponseHeader(1000);
        checkVgdrmLicenseInResponseHeader("X-VGDRM-License:fakeLicense");
        checkPtsInResponseHeader(50000);
        checkIvOverrideInResponseHeader("0x0123456789abcdef");
        checkDiscontinuityRaisedInResponseHeader(true);

        // call to IFragmentRequesterProgressNotificator can return true if it want to continue the transfer
        // or false if it want to cancel it.
        // in this test we dont want it to cancel the transfer
        m_continueAfterNextSegmentCalled = true;
        for (int i =0 ; i < 5; ++i) {
            ABR_HTTP_TRANSFER_PIECE piece = fragment[i];
            m_currentFragment.push_back(piece);
            if (i != 2) {
                m_handler->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_IO_PENDING, now());
            } else {
                m_handler->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME, now());
            }

        }
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_COMPLETE, now());
        EXPECT_TRUE(m_transferCompleted);

    }

    TEST_F(FragmentTransferHandlerTest, FragmentRequesterProgressNotificatorCancellingTranfer) {
        
        m_handler->beginTransfer(now());

        unsigned char line1[] = "this is the begining of a fake video segment";
        unsigned char line2[] = "another block of data for the same video segment";
        unsigned char line3[] = "this block will be spit";
        unsigned char line4[] = "in two calls but treated as one block";
        unsigned char line5[] = "this is the end of the video segment";

        ABR_HTTP_TRANSFER_PIECE fragment[] = {
            {line1, strlen(reinterpret_cast<char*>(line1))},
            {line2, strlen(reinterpret_cast<char*>(line2))},
            {line3, strlen(reinterpret_cast<char*>(line3))},
            {line4, strlen(reinterpret_cast<char*>(line4))},
            {line5, strlen(reinterpret_cast<char*>(line5))},
        };
        size_t size = 0;
        for (int i = 0 ; i < 5; ++i) {
            size += fragment[i].dataByteCount;
        }
        
        EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, now()));

        // call to IFragmentRequesterProgressNotificator can return true if it want to continue the transfer
        // or false if it want to cancel it.
        // in this test we dont want it to cancel the transfer
        m_continueAfterNextSegmentCalled = true;
        for (int i =0 ; i < 5; ++i) {
            ABR_HTTP_TRANSFER_PIECE piece = fragment[i];
            m_currentFragment.push_back(piece);
            if (i != 2) {
                m_handler->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_IO_PENDING, now());
            } else {
                //
                // force the IFragmentRequesterProgressNotificator to return false;
                //
                m_continueAfterNextSegmentCalled = false;
                m_handler->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME, now());
            }

        }
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_CANCELLED, now());
        EXPECT_FALSE(m_transferCompleted);
        EXPECT_TRUE(m_transferCancelled);

    }

    TEST_F(FragmentTransferHandlerTest, HttClientCancellingTransfer) {

        m_handler->beginTransfer(now());

        unsigned char line1[] = "this is the begining of a fake video segment";
        unsigned char line2[] = "another block of data for the same video segment";
        unsigned char line3[] = "this block will be spit";
        unsigned char line4[] = "in two calls but treated as one block";
        unsigned char line5[] = "this is the end of the video segment";

        ABR_HTTP_TRANSFER_PIECE fragment[] = {
            {line1, strlen(reinterpret_cast<char*>(line1))},
            {line2, strlen(reinterpret_cast<char*>(line2))},
            {line3, strlen(reinterpret_cast<char*>(line3))},
            {line4, strlen(reinterpret_cast<char*>(line4))},
            {line5, strlen(reinterpret_cast<char*>(line5))},
        };
        size_t size = 0;
        for (int i = 0 ; i < 5; ++i) {
            size += fragment[i].dataByteCount;
        }
        
        EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, now()));

        m_currentFragment.push_back(fragment[0]);
        m_handler->dataReceived(m_handle, &fragment[0], ABR_ASYNC_PROGRESS_IO_PENDING, now());
        m_currentFragment.push_back(fragment[1]);
        m_handler->dataReceived(m_handle, &fragment[1], ABR_ASYNC_PROGRESS_IO_PENDING, now());
        m_handler->dataReceived(m_handle, NULL, ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE, now());
        m_handler->dataReceived(m_handle, NULL, ABR_ASYNC_PROGRESS_IO_PENDING, now());
        // cancellation comes from host
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_CANCELLED, now());

        EXPECT_FALSE(m_transferCompleted);
        EXPECT_TRUE(m_transferCancelled);

    }

    TEST_F(FragmentTransferHandlerTest, transferNotComplete) {

        m_handler->beginTransfer(now());

        addHeader(TransferHandler::CONTENT_LENGTH, "33"); // this will fail the transfer as the compression for FragmentTransferHandler is HttpCompressionIdentity
        addHeader(TransferHandler::X_BITRATE, "1000");
        addHeader(TransferHandler::X_VGDRM_License, "fakeLicense");
        addHeader(TransferHandler::X_VGDRM_PTS, "50000");
        addHeader(TransferHandler::X_VGConnect_IV, "0x0123456789ABCDEF");
        addHeader(TransferHandler::X_HN_Discontinuity, "true");

        unsigned char line1[] = "this is the begining of a fake video segment";
        unsigned char line2[] = "another block of data for the same video segment";
        unsigned char line3[] = "this block will be spit";
        unsigned char line4[] = "in two calls but treated as one block";
        unsigned char line5[] = "this is the end of the video segment";

        ABR_HTTP_TRANSFER_PIECE fragment[] = {
            {line1, strlen(reinterpret_cast<char*>(line1))},
            {line2, strlen(reinterpret_cast<char*>(line2))},
            {line3, strlen(reinterpret_cast<char*>(line3))},
            {line4, strlen(reinterpret_cast<char*>(line4))},
            {line5, strlen(reinterpret_cast<char*>(line5))},
        };
        size_t size = 0;
        for (int i = 0 ; i < 5; ++i) {
            size += fragment[i].dataByteCount;
        }

        EXPECT_EQ(2048u, m_handler->responseReceived(m_handle, 200, now()));

        checkContentLengthInResponseHeader(33);
        checkBitrateInResponseHeader(1000);
        checkVgdrmLicenseInResponseHeader("X-VGDRM-License:fakeLicense");
        checkPtsInResponseHeader(50000);
        checkIvOverrideInResponseHeader("0x0123456789abcdef");
        checkDiscontinuityRaisedInResponseHeader(true);

        // call to IFragmentRequesterProgressNotificator can return true if it want to continue the transfer
        // or false if it want to cancel it.
        // in this test we dont want it to cancel the transfer
        m_continueAfterNextSegmentCalled = true;
        for (int i =0 ; i < 5; ++i) {
            ABR_HTTP_TRANSFER_PIECE piece = fragment[i];
            m_currentFragment.push_back(piece);
            if (i != 2) {
                m_handler->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_IO_PENDING, now());
            } else {
                m_handler->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME, now());
            }

        }
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_COMPLETE, now());
        EXPECT_FALSE(m_transferCompleted);

    }

    TEST_F(FragmentTransferHandlerTest, payloadThresholdCheck) {
        // 100 % payload threshold
        updateHttpHandler(100, 100U);
        m_handler->beginTransfer(now());
        addHeader(TransferHandler::CONTENT_LENGTH, "101");
        EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 200, now()));
        checkInternalCancelFragmentSizeIssue(true);
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_CANCELLED, now());

        // 90 % payload threshold
        updateHttpHandler(100, 90U);
        m_handler->beginTransfer(now());
        addHeader(TransferHandler::CONTENT_LENGTH, "91");
        EXPECT_EQ(0u, m_handler->responseReceived(m_handle, 200, now()));
        checkInternalCancelFragmentSizeIssue(true);
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_CANCELLED, now());

        // 100 % payload threshold
        updateHttpHandler(100, 100U);
        m_handler->beginTransfer(now());
        addHeader(TransferHandler::CONTENT_LENGTH, "100");
        EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, now()));
        checkInternalCancelFragmentSizeIssue(false);
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_COMPLETE, now());

        // 100 % payload threshold
        updateHttpHandler(100, 100U);
        m_handler->beginTransfer(now());
        addHeader(TransferHandler::CONTENT_LENGTH, "90");
        EXPECT_NE(0u, m_handler->responseReceived(m_handle, 200, now()));
        checkInternalCancelFragmentSizeIssue(false);
        m_handler->transferComplete(m_handle, ABR_ASYNC_RESULT_COMPLETE, now());
    }

}
