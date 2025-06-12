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
 * $Id: $
 */

/**
*******************************************************************************
 * Unit tests and control for the DASH ISO-BMFF File Deliverer
 *
 * @file IsoBmffFileDelivererTest.cpp
 * @date April 12, 2013
 * @author Bruce Osler (brosler@cisco.com)
 *
 * $Id: $
 *
*******************************************************************************
 */

#include "IsoBmffFileDelivererTest.h"
#include "IsoBmffSegmentParser.h"
#include "BandwidthPolicy.h"
#include "SegmentCount.h"
#include "DownloadableSegment.h"
#include "ChunkTsDemux.h"

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#ifdef DASH_ISOBMFF_CLASSES

namespace abr {

namespace deliverer {

namespace paced {

static abr::deliverer::demux::ChunkTsDemux dummy(iso13818_1::PCR().fromMilliseconds(0));

TEST_F(IsoBmffFileDelivererTest, testSegmentParser) {
    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-init.mp4"));

    porting::shared_ptr<porting::vector<char> > initSeg(
        new (porting::vector<char>)(m_data));

    IsoBmffSegmentParser isoBmffParser(initSeg, dummy);

    m_data.clear();

    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

    ABR_CIRCULAR_BUFFER_ENTRY circularBuff = {};
    ABR_CHUNK_INFO segmentInfo = {};
    bool isValid = false;

    circularBuff.p_buff = (char *)&m_data[0];
    circularBuff.buff_length = m_data.size();
    circularBuff.buff_aux_length = 0;
    isoBmffParser.parse(circularBuff, segmentInfo, isValid);
    EXPECT_TRUE(isValid);
}


TEST_F(IsoBmffFileDelivererTest, testChunkParserInterface) {
    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-init.mp4"));

    porting::shared_ptr<porting::vector<char> > initSeg(
        new (porting::vector<char>)(m_data));

    m_data.clear();

    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

    ABR_CIRCULAR_BUFFER_ENTRY circularBuff = {};

    circularBuff.p_buff = &m_data[0];
    circularBuff.buff_length = m_data.size();
    circularBuff.buff_aux_length = 0;

    porting::shared_ptr<SegmentCount> segmentCounter(
        new SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
    porting::shared_ptr<SegmentParserBase> segmentParser(
        new IsoBmffSegmentParser(initSeg, dummy));
    ByteRangeUri uriDetails(make_pair(Uri("TestData/dash-isobmff/video0-1.mp4v"),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(0,
                                segmentCounter,
                                uriDetails,
                                "",
                                0,
                                "1000", 
                                1000000,
                                segmentParser,
                                porting::shared_ptr<crypt::DecryptionKey>()));

    if ((segmentCounter.get() != NULL) &&
        (segmentParser.get() != NULL) &&
        (downloadableSegment.get() != NULL)) {    // MISRA

        downloadableSegment->setIsFirst();
    
        porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment,
                                                   Chunk::SEGMENT_VIDEO_END,
                                                   Chunk::REQUIRES_PACING,
                                                   circularBuff,
                                                   0,
                                                   1000000));

        if (chunk.get() != NULL) {                // MISRA
            // Simulate execution of chunkPreprocessor.parseFullSegment()
            chunk->parseSegment();
            EXPECT_TRUE(downloadableSegment->isValid());
        }
    }
}


TEST_F(IsoBmffFileDelivererTest, testVideoSegDelivery) {
    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-init.mp4"));

    porting::shared_ptr<porting::vector<char> > initSeg(
        new (porting::vector<char>)(m_data));

    m_data.clear();

    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

    ABR_CIRCULAR_BUFFER_ENTRY circularBuff = {};

    circularBuff.p_buff = (char *)&m_data[0];
    circularBuff.buff_length = m_data.size();
    circularBuff.buff_aux_length = 0;

    IsoBmffFileDelivererCallbackStub delivererCallback(*initSeg, m_data);
    m_deliveryQueue.setEstimatedSegmentDuration(2000);
    IsoBmffFileDeliverer isoBmffFileDeliverer(m_systemCounter,
                                              m_bandwidthPolicy,
                                              m_deliveryClock,
                                              m_deliveryQueue,
                                              m_streamStatistics,
                                              m_deliveryMode,
                                              delivererCallback);

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(
                Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(),
                ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStartOfData()));

    // ABR_STATUS_BUFFER_HAS_DATA == 7
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStatusNotification(
                Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStartOfChunk(
                Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), NULL)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStreamingReady(
                Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
                ABR_CHUNK_INFO(),
                false /* following flush */,
                false /* not following ecm/psi change */)));

    delivererCallback.addExpectation<Range<2, 2> >(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedPersistFullSegment(
                Param5Check<const unsigned char *,   CheckNonZero,
                            const unsigned long,     CheckNonZero,
                            const ABR_CHUNK_INFO *,  CheckNonZero,
                            ABR_SEGMENT_INFO *,      CheckNonZero,
                            ABR_DOWNLOAD_PROGRESS *, DontCheck   >(),
                NULL, 0, NULL, NULL, NULL)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleEndOfChunk()));

    // ABR_STATUS_BUFFER_IS_EMPTY == 6
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStatusNotification(
                Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)));

     delivererCallback.addExpectation<UptoOne>(
         abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
         new DelivererCallbackStub::ReceivedHandleEndOfData()));

    isoBmffFileDeliverer.start();

    // Move from discarding to running should not stop us!
    m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, true);

    porting::shared_ptr<SegmentCount> segmentCounter(
        new SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
    porting::shared_ptr<SegmentParserBase> segmentParser(
        new IsoBmffSegmentParser(initSeg, isoBmffFileDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri("TestData/dash-isobmff/video0-1.mp4v"),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(0,
                                segmentCounter,
                                uriDetails,
                                "",
                                0,
                                "1000", 
                                1000000,
                                segmentParser,
                                porting::shared_ptr<crypt::DecryptionKey>()));
    if ((segmentCounter.get() != NULL) &&
        (segmentParser.get() != NULL) &&
        (downloadableSegment.get() != NULL)) {    // MISRA

        downloadableSegment->setIsFirst();
    
        porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment,
                                                   Chunk::SEGMENT_VIDEO_END,
                                                   Chunk::REQUIRES_PACING,
                                                   circularBuff,
                                                   0,
                                                   1000000));

        if (chunk.get() != NULL) {
            // Simulate execution of chunkPreprocessor.parseFullSegment()
            chunk->parseSegment();
            EXPECT_TRUE(downloadableSegment->isValid());
            chunk->split();
            m_deliveryQueue.publish(chunk);
            EXPECT_EQ(delivererCallback.awaitExpectations(), 0);
        }
    }

    isoBmffFileDeliverer.shutdown();
}


TEST_F(IsoBmffFileDelivererTest, testVideoSegDeliveryWrapped) {
    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-init.mp4"));

    porting::shared_ptr<porting::vector<char> > initSeg(
        new (porting::vector<char>)(m_data));

    m_data.clear();

    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

    ABR_CIRCULAR_BUFFER_ENTRY circularBuff = {};

    size_t dataLen = m_data.size();
    circularBuff.p_buff = (char *)&m_data[0];
    circularBuff.buff_length = dataLen/3;
    circularBuff.p_buff_aux = (char *)&m_data[dataLen/3];
    circularBuff.buff_aux_length = m_data.size() - (dataLen/3);

    IsoBmffFileDelivererCallbackStub delivererCallback(*initSeg, m_data);
    m_deliveryQueue.setEstimatedSegmentDuration(2000);
    IsoBmffFileDeliverer isoBmffFileDeliverer(m_systemCounter,
                                              m_bandwidthPolicy,
                                              m_deliveryClock,
                                              m_deliveryQueue,
                                              m_streamStatistics,
                                              m_deliveryMode,
                                              delivererCallback);

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(
                Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(),
                ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStartOfData()));

    // ABR_STATUS_BUFFER_HAS_DATA == 7
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStatusNotification(
                Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStartOfChunk(
                Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), NULL)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStreamingReady(
                Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
                ABR_CHUNK_INFO(),
                false /* following flush */,
                false /* not following ecm/psi change */)));

    delivererCallback.addExpectation<Range<3, 3> >(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedPersistFullSegment(
                Param5Check<const unsigned char *,   CheckNonZero,
                            const unsigned long,     CheckNonZero,
                            const ABR_CHUNK_INFO *,  CheckNonZero,
                            ABR_SEGMENT_INFO *,      CheckNonZero,
                            ABR_DOWNLOAD_PROGRESS *, DontCheck   >(),
                NULL, 0, NULL, NULL, NULL)));

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleEndOfChunk()));

    // ABR_STATUS_BUFFER_IS_EMPTY == 6
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStatusNotification(
                Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)));

     delivererCallback.addExpectation<UptoOne>(
         abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
         new DelivererCallbackStub::ReceivedHandleEndOfData()));

     isoBmffFileDeliverer.start();

     // Move from discarding to running should not stop us!
     m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, true);

     porting::shared_ptr<SegmentCount> segmentCounter(
         new SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
     porting::shared_ptr<SegmentParserBase> segmentParser(
         new IsoBmffSegmentParser(initSeg, isoBmffFileDeliverer.getChunkSegmenter()));
     ByteRangeUri uriDetails(make_pair(Uri("TestData/dash-isobmff/video0-1.mp4v"),Uri("")));
     porting::shared_ptr<DownloadableSegment> downloadableSegment(
         new DownloadableSegment(0,
                                 segmentCounter,
                                 uriDetails,
                                 "",
                                 0,
                                 "1000", 
                                 1000000,
                                 segmentParser,
                                 porting::shared_ptr<crypt::DecryptionKey>()));

     if ((segmentCounter.get() != NULL) &&
         (segmentParser.get() != NULL) &&
         (downloadableSegment.get() != NULL)) { // MISRA
         downloadableSegment->setIsFirst();
    
         porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment,
                                                    Chunk::SEGMENT_VIDEO_END,
                                                    Chunk::REQUIRES_PACING,
                                                    circularBuff,
                                                    0,
                                                    1000000));

         if (chunk.get() != NULL) {                      // MISRA
             // Simulate execution of chunkPreprocessor.parseFullSegment()
             chunk->parseSegment();
             EXPECT_TRUE(downloadableSegment->isValid());
             chunk->split();
             m_deliveryQueue.publish(chunk);
             EXPECT_EQ(delivererCallback.awaitExpectations(), 0);
         }
     }
     isoBmffFileDeliverer.shutdown();
}



/************************************************************************
 *                          IsoBmffBoxParserTest                        *
 ************************************************************************/
/*
 * NAME ::
 *    IsoBmffFileDelivererTest::IsoBmffFileDelivererTest() base constructor
 *
 * DESCRIPTION ::
 *    Base initialization of an IsoBmffFileDelivererTest reference class
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBmffFileDelivererTest::IsoBmffFileDelivererTest()
    : m_deliveryQueue(),
      m_systemCounter(NULL),
      m_abrSessionConfig(),
      m_bandwidthPolicy(m_systemCounter,
                        m_deliveryClock,
                        m_abrSessionConfig.m_config,
                        false),
      m_deliveryClock(m_systemCounter),
      m_streamStatistics()
{};


/*
 * NAME ::
 *    IsoBmffFileDelivererTest::IsoBmffFileDelivererTest() base destructor
 *
 * DESCRIPTION ::
 *    Base destruction of an IsoBmffFileDelivererTest reference class
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBmffFileDelivererTest::~IsoBmffFileDelivererTest() {
}


/*
 * NAME ::
 *         importFragment()
 *
 * DESCRIPTION ::
 *    The ISO-BMFF parser unit-tests need to import a known-good fragment
 *  from memory (I guess one could also import known-bad fragments ... but
 *  the parser results would have to be known).This routine takes care of
 *  opening the file, pre-allocating the necessary space in m_data, then
 *  loading the file contents into that buffer.
 *
 * ARGUMENTS ::
 *  const char *fName - name and path of the file to be opened
 *
 * RETURN ::
 *  bool - true if the file loaded OK, false otherwise.
 */
bool IsoBmffFileDelivererTest::importFragment(const char *fileName) {
    std::ifstream f(fileName, std::ios::binary);
    bool loadOk = false;


    EXPECT_TRUE(f.good());
    if (f.good()) {
        f.tellg();

        f.seekg (0, std::ios::end);
        size_t length = (size_t)f.tellg();
        f.seekg (0, std::ios::beg);

        m_data.resize(length);
        f.read(reinterpret_cast<char *>(&m_data[0]), m_data.size());

        loadOk = true;
    }

    return loadOk;
}


/************************************************************************
 *                            Private Methods                           *
 ************************************************************************/


} //namespace paced

} //namespace deliverer

} //namespace abr

#endif    // DASH_ISOBMFF_CLASSES
#endif    // ABR_ENABLE_DASH_MPD_SUPPORT
