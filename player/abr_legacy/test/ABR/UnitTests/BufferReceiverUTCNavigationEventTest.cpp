/*
 * Copyright (c) 2013: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: BufferReceiverTest.cpp 7309 2013-09-17 14:21:29Z casadoma $
 */

#include "BufferReceiverUTCNavigationEventTest.h"

namespace abr {
namespace network_tests {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT



TEST_F(BufferReceiverUTCNavigationEventTest, addingNewValidUTCNavigationEventShouldEndUpInAValidConfiguration) {
    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_NE(status,ABR_STATUS_EVENT_EXPIRED);
            EXPECT_NE(status,ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }
    };

    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*20*1000);// ten minutes later.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(BufferReceiverUTCNavigationEventTest, DISABLED_addingNewValidUTCNavigationEventShouldRemoveAnyPreviousInformationLinkedToTheCurrentEvent) {

    // "To be implemented for UTC notification checks"

}

TEST_F(BufferReceiverUTCNavigationEventTest, DISABLED_addingNewUTCNavigationEventWithIndefiniteValuesShouldRemoveAnyPreviousInformationLinkedToTheCurrentEvent) {

    // "To be implemented for UTC notification checks"

}



TEST_F(BufferReceiverUTCNavigationEventTest, addingNewUTCNavigationEventShouldResultInAnErrorIfPROGRAM_DATE_TIMEtagIsNotDefinedInThePlayList) {

    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{

        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(status,ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }
    };
    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*20*1000);// ten minutes later.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(BufferReceiverUTCNavigationEventTest, addingAnEventShouldResultInAnErrorForPtrFile) {

    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(status,ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }
    };
    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*20*1000);// ten minutes later.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.ptr", Playlist) <<
            "1.1\r\n"
            "XTVEncryptor/5.7.0.262/5588\r\n"
            "VOD\r\n"
            "1-6 5000\r\n"
            "0\r\n"
            "Wed, 23 Nov 2011 10:55:46 GMT 180145080000 6672040\r\n"
            "\r\n"
            "1000 1000 720 480\r\n"
            "1500 1500 720 480\r\n"
            "2000 2000 720 480\r\n"<<
        ExpectationDetail("http://unittest/master.bpr", Playlist) <<
            "00000001.ts\r\n"
            "00000002.ts\r\n"
            "00000003.ts\r\n"
            "00000004.ts\r\n"
            "00000005.ts\r\n"
            "00000006.ts\r\n" <<
        ExpectationDetail("http://unittest/1000/00000001.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000002.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000003.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000004.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000005.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000006.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.ptr"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
}


#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

TEST_F(BufferReceiverUTCNavigationEventTest, addingAnEventShouldResultInAnErrorForDASH) {

    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(ABR_STATUS_UNSUPPORTED_SEEK_OPERATION, status);
        }
    };
    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*20*1000);// ten minutes later.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.mpd", Playlist) <<
            "<MPD xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns=\"urn:mpeg:DASH:schema:MPD:2011\" "
                        "xsi:schemaLocation=\"urn:mpeg:DASH:schema:MPD:2011\" type=\"static\" profiles=\"urn:mpeg:profile:dash:m2ts-simple\" "
                        "maxSegmentDuration=\"PT7.28S\" mediaPresentationDuration=\"PT1H51M16.760000000053S\" minBufferTime=\"PT3.64S\">"
                "<Period id=\"345\">"
                    "<AdaptationSet mimeType=\"video/mp2t\" segmentAlignment=\"true\" subsegmentAlignment=\"false\" bitstreamSwitching=\"true\">"
                        "<SegmentList timescale=\"1\" startNumber=\"1\" duration=\"5.00507\"/>"
                            "<Representation id=\"/1000\" bandwidth=\"1000000\">"
                            "<SegmentList>"
                                "<SegmentURL media=\"1000/00000001.ts\"/>"
                                "<SegmentURL media=\"1000/00000002.ts\"/>"
                                "<SegmentURL media=\"1000/00000003.ts\"/>"
                                "<SegmentURL media=\"1000/00000004.ts\"/>"
                                "<SegmentURL media=\"1000/00000005.ts\"/>"
                                "<SegmentURL media=\"1000/00000006.ts\"/>"
                        "</SegmentList>"
                        "</Representation>"
                    "</AdaptationSet>"
                "</Period>"
            "</MPD>" <<
        ExpectationDetail("http://unittest/1000/00000001.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000002.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000003.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000004.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000005.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/1000/00000006.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.mpd"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();


}

#endif //ABR_ENABLE_DASH_MPD_SUPPORT


TEST_F(BufferReceiverUTCNavigationEventTest, addingAnEventWithEndBeforeStartShouldResultInAnError) {
    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(status,ABR_STATUS_EVENT_EXPIRED);
        }
    };
    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin-(60*20*1000);// ten minutes before start.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());


}



TEST_F(BufferReceiverUTCNavigationEventTest, addingAnEventWithStarbehindTheLowerBoundShouldResultInAnError) {
    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(status,ABR_STATUS_EVENT_EXPIRED);
        }
    };
    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*10*1000);// ten minutes before.
    begin -= (60*1000);//one minute before.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());


}



TEST_F(BufferReceiverUTCNavigationEventTest, addingAnEventWithStarafterThehigherBoundShouldResultInAnError) {
    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(status,ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }
    };
    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*10*1000);// ten minutes before.
    begin += (60*1000);//one minute before.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());


}



TEST_F(BufferReceiverUTCNavigationEventTest, addingAnEventShouldResultInAnErrorIfTheSystemIsNotStoped) {

    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_EQ(status,ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }
    };

    m_observableStatusNotificationCallbackHandler.m_StatusObserver.reset(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin+(60*20*1000);// ten minutes later.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_bufferReceiver->setSeekBounds(begin,end);
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());


}




TEST_F(BufferReceiverUTCNavigationEventTest, seekToDateSeekInAValidPositionShouldWorkWithLiveAssetTest) {
    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin+(30*1000);// 30 seconds later.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,30000,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(BufferReceiverUTCNavigationEventTest, seekToDateBeforeFirtSegmentShouldSeekAtFirstSegmentWithLiveAssetTest) {

    using namespace abr::mocks;
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin-(25*1000);// 25 seconds before.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_CLIPPED_START) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());


}



TEST_F(BufferReceiverUTCNavigationEventTest, seekToDateAfterLastSegmentShouldSeekAtLastSegmentWithLiveAssetTest) {

    using namespace abr::mocks;
    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin+(40*1000);// 40 seconds later.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,30000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}



TEST_F(BufferReceiverUTCNavigationEventTest, seekToDateSeekInAValidPositionShouldWorkWithVODAssetTest) {
    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin+(40*1000);// 40 seconds later.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXTINF:10,\n"
            "10.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,40000,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(20000) <<

        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(BufferReceiverUTCNavigationEventTest, seekToDateBeforeFirtSegmentShouldSeekAtFirstSegmentWithVODAssetTest) {
    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin - (40*1000);// 40 seconds before.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXTINF:10,\n"
            "10.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_CLIPPED_START) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(1000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(20000) <<

        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(BufferReceiverUTCNavigationEventTest, seekToDateAfterLastSegmentShouldSeekAtLastSegmentWithVODAssetTest) {

    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin + (110*1000);// 110 seconds later.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXTINF:10,\n"
            "10.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,90000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(20000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}



TEST_F(BufferReceiverUTCNavigationEventTest, seekBeforeEventBoundariesShouldBeClippedAtStart) {
    using namespace abr::mocks;

    struct StatusNotificationObserver:IStatusNotificationObserver{
        void  handleStatusNotification(const ABR_STATUS status){
            EXPECT_NE(status,ABR_STATUS_EVENT_EXPIRED);
            EXPECT_NE(status,ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }
    };

    porting::auto_ptr<IStatusNotificationObserver> statusNotificationObserver(static_cast<IStatusNotificationObserver*>(new StatusNotificationObserver()));
    m_observableStatusNotificationCallbackHandler.m_StatusObserver = statusNotificationObserver;

    UtcTimeInstant position("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant begin = position + (20 * 1000);
    UtcTimeInstant end   = position+(60*20*1000);// 20 minutes later.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,20000,ABR_SEEK_CLIPPED_START) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(20000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n" <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(30000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(BufferReceiverUTCNavigationEventTest, seekAfterEventBoundariesShouldBeClippedAtEnd) {

    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin + (40 * 1000); // 40 seconds
    UtcTimeInstant position   = begin + (80 * 1000);// 80 seconds later.

    m_bufferReceiver->setSeekBounds(begin,end);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXTINF:10,\n"
            "10.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,40000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<

        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());


}



TEST_F(BufferReceiverUTCNavigationEventTest, seekToIndefinetTimeShouldRaiseAnError) {//maybe only log and not seek

    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant end   = begin + (40 * 1000); // 40 seconds
    UtcTimeInstant position   = UtcTimeInstant::indefinite;


    m_bufferReceiver->setSeekBounds(begin,end);


    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<

        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}




TEST_F(BufferReceiverUTCNavigationEventTest, SeekToDateBeforeFistrSegementAnfterBeingIn5hShouldbeClippedToFirsSegment) {
    using namespace abr::mocks;

    UtcTimeInstant begin("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant position   = begin-(10 * 1000);

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
                            "#EXTINF:10,\n"
                            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        SeekToDate(position) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_CLIPPED_START) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n" <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n" <<
         ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}






#endif

}

}
