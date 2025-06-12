/*
 * Copyright (c) 2011: NDS Limited 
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
#include "SegmentDelivererTest.h"
#include "SystemCounterMock.h"

#include "SegmentDelivererTestFramework.h"

#include "ChunkFlushTrigger.h"
#include "DecryptionKey.h"
#include "DownloadableSegment.h"
#include "SyncContext.h"
#include "SyncContextFactory.h"
#include "SegmentDeliverer.h"

#include "TsPacketHeaderTypes.h"
#include "PesHeaderTypes.h"

#include "BitstreamTypes.h"

#include "ChunkSendInfo.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <typeinfo>

namespace abr {

namespace deliverer {

namespace paced {

bool operator==(const ABR_CHUNK_INFO &l, const ABR_CHUNK_INFO &r) {
    return 
        l._pat == r._pat &&
        l._patLength == r._patLength &&
        l._pmt == r._pmt &&
        l._pmtLength == r._pmtLength &&
        l._ecms == r._ecms &&
        l._ecmLengths == r._ecmLengths &&
        l._ecmCount == r._ecmCount &&
        l._psiChangedFlag == r._psiChangedFlag &&
        l._firstPTS == r._firstPTS;
}


struct StopExecutionFunctor: public Functor{
    StopExecutionFunctor():m_alreadyStoped(false){}
    inline void operator()(){
        porting::mutex::scoped_lock lock(m_mutex);
        if (!m_alreadyStoped ){
            abr::test::stopExecution();
            m_alreadyStoped = true;
        }
    }
private:
    bool m_alreadyStoped;
    porting::mutex m_mutex;

};



struct SetTimeIncrementsFunctor: public Functor{
    SetTimeIncrementsFunctor(porting::shared_ptr<porting::vector<DurationMs> > timesInc):_timesInc(timesInc){
    }
    inline void operator()(){
         abr::test::setTimeIncrements(_timesInc);
    }
    porting::shared_ptr<porting::vector<DurationMs> > _timesInc;
};




ConfigStruct::ConfigStruct() : m_config() {
    memset(&m_config, 0, sizeof(m_config));
    m_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
}


SegmentDelivererTest::SegmentDelivererTest() :
    m_systemCounter(0),
    m_deliveryClock(m_systemCounter),
    m_bandwidthPolicy(m_systemCounter, m_deliveryClock, m_config.m_config, false)
{
    m_deliveryQueue.setEstimatedSegmentDuration(2000);
}

void SegmentDelivererTest::fakeTSPacket(char * pPkt, 
                                        unsigned short pid, 
                                        iso13818_1::PCR pcr, 
                                        iso13818_1::PCR pts) {
    bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, iso13818_1::ts_packet::Type> accessor(bitstream::BitstreamBuffer<char *>(pPkt, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE));
    unsigned char afLength = 0;

    memset(pPkt, 0, iso13818_1::TS_PACKET_SIZE);
    accessor.get<iso13818_1::ts_packet::SYNC_BYTE>() = iso13818_1::SYNC_BYTE;
    if (pts.isValid()) { 
        accessor.get<iso13818_1::ts_packet::PAYLOAD_UNIT_START_INDICATOR>() = 1;
    }
    accessor.get<iso13818_1::ts_packet::PID>() = pid;
    if (pcr.isValid()) {
        afLength = 8;
        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD_CONTROL>() = 3;

        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
            ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_LENGTH>() = afLength;
        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
            ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
            ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR_FLAG>() = 1;
        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
            ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
            ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR>()
            ->get<iso13818_1::ts_packet::adaptation_field::payload::pcr::PROGRAM_CLOCK_REFERENCE_BASE>() = pcr.getBase();
    } 

    bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, iso13818_1::pes::Type>
        pesData(bitstream::BitstreamBuffer<char *>(pPkt + iso13818_1::TS_HEADER_SIZE + afLength + 1, (iso13818_1::TS_PAYLOAD_SIZE - (afLength + 1)) * BITS_IN_BYTE));

#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    pesData.get<iso13818_1::pes::PACKET_START_CODE_PREFIX>() = 0x01000000;
#else
    pesData.get<iso13818_1::pes::PACKET_START_CODE_PREFIX>() = 0x00000001;
#endif
    pesData.get<iso13818_1::pes::STREAM_ID>() = 0xe0;

    if (pts.isValid()) {
        bitstream::LocalStorage<bitstream::Uimsbf<3> > pts32_30((pts.getBase() >> 30) & 0x7);
        pts32_30.preCommit(pts32_30.m_value);
        bitstream::LocalStorage<bitstream::Uimsbf<15> > pts29_15((pts.getBase() >> 15) & 0x7FFF);
        pts29_15.preCommit(pts29_15.m_value);
        bitstream::LocalStorage<bitstream::Uimsbf<15> > pts14_0(pts.getBase() & 0x7FFF);
        pts14_0.preCommit(pts14_0.m_value);

        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_FLAGS>() = 0x2;
        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()
            ->get<iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_32_30>() = pts32_30.m_value;
        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()
            ->get<iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_29_15>() = pts29_15.m_value;
        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()
            ->get<iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_14_0>() = pts14_0.m_value; 
    }
}

void SegmentDelivererTest::generateSegments(CircularBufferTestCleanup &cbCleaner, 
                                            abr::porting::shared_ptr<DownloadableSegment> &downloadableSegment,
                                            abr::porting::shared_ptr<Chunk> &chunk, 
                                            const DurationMs estimatedChunkDuration, 
                                            iso13818_1::PCR pcr, 
                                            iso13818_1::PCR pts, 
                                            const bool isFirst,
                                            const bool addEcmSwitch) {

    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new TsSegment::LIST);
    TsSegment::LIST &segments = *static_cast<TsSegment::LIST*>(anonymousTypedSegmentList.get());


    // We're going to build a segment list and associate it with the chunk, which we will be associated with the segment.
    long bufferLength = ((estimatedChunkDuration / 8) * 1000);
    bufferLength -= bufferLength % iso13818_1::TS_PACKET_SIZE;
    ABR_CIRCULAR_BUFFER_ENTRY &buf = cbCleaner;
    buf.buff_aux_length = 0;
    buf.buff_length = bufferLength;
    buf.p_buff = reinterpret_cast<char*>(malloc(bufferLength));
    buf.p_buff_aux = 0;

    for (int i = 0; i < bufferLength; i += iso13818_1::TS_PACKET_SIZE) {
        // Build a bunch of dummy TS packets inside our buffer - they will all have the 
        // same PCR and PTS so will not be representative data, but they will be "correct"
        // enough for the library to be able to calculate a PCR-PTS gap.
        fakeTSPacket(buf.p_buff + i, 0x31, pcr, pts);
    }

    chunk.reset(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, buf, 0, 1000000));
    if (isFirst) {
        downloadableSegment->setIsFirst();
    }

    TsSegment s(reinterpret_cast<unsigned char *>(buf.p_buff), bufferLength, TsSegment::Timestamp(true, pcr), true);
    segments.push_back(s);

    TsSegment startOfChunk(Segment::START_OF_CHUNK, segments.front());
    segments.push_front(startOfChunk);

    downloadableSegment->setSegmentDurationMs(estimatedChunkDuration, DownloadableSegment::EstimatedDuration);

    if (addEcmSwitch) {
        const TsSegment ecmSwitch(reinterpret_cast<unsigned char *>(buf.p_buff), iso13818_1::TS_PACKET_SIZE, TsSegment::Timestamp(true, pcr), false, Segment::ECM_SWITCH);
        segments.push_front(ecmSwitch);
    }
    const TsSegment endOfChunk(
        !chunk->isLastSegment() ? Segment::END_OF_CHUNK : Segment::END_OF_STREAM,
        segments.back());
    segments.push_back(endOfChunk);

    if (chunk->isFirstSegment()) {
        TsSegment tuningSegment(Segment::STREAM_RETUNE, segments.front());
        tuningSegment.pcr.invalidate();
        segments.push_front(tuningSegment);
    } 

    //copy the last segment to ensure that it takes the same timestamp (it's not a reference)
    //this segment triggers the destruction of the underlying chunk

    chunk->associateSegmentList<TsSegment::LIST>(anonymousTypedSegmentList);
}



porting::string SegmentDelivererTest::makePath(short segmentId) {
    return makePath(abr::porting::string("TestData/1000/"), segmentId);
}

porting::string SegmentDelivererTest::makePath(porting::string baseUrl, short segmentId) {
    porting::string chunkStr = formatSegmentNumber<porting::string>(segmentId);

    while (chunkStr.size() < 8) {
        chunkStr = abr::porting::string("0") + chunkStr;
    }
    porting::string pathName = baseUrl + chunkStr + ".ts";

    return pathName;
}

TEST_F(SegmentDelivererTest, checkDeliveryModeFailureScenario) {
    DeliveryMode dm;
    struct HappyToAcceptChange : DeliveryModeChangeListener {
        virtual bool handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
            return true;
        }
        virtual void waitForDeliveryModeChangeCompletion() {
        }
    };
    struct GrumpyAboutChange : DeliveryModeChangeListener {
        virtual bool handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
            return false;
        }
        virtual void waitForDeliveryModeChangeCompletion() {
        }
    };
    HappyToAcceptChange happy;
    GrumpyAboutChange grumpy;
    dm.addListener(happy);
    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_UNMODIFIED, dm.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true));
    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED, dm.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, true));
    dm.addListener(grumpy);
    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_UNMODIFIED, dm.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, true));
    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_CHANGE_REJECTED, dm.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, true));
    dm.removeListener(grumpy);
    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED, dm.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, true));
}

TEST_F(SegmentDelivererTest, testWaitForContentAndShutdown) {
    //
    // Test scenario:
    // 1) Create deliverer, start thread and shutdown without delivery.
    // 2) Create deliverer, start thread, transition to delivering and shutdown.
    //

    {
        DelivererCallbackStub delivererCallback;

        DeliveryMode deliveryMode;
        SegmentDeliverer segmentDeliverer(
            m_systemCounter,
            m_bandwidthPolicy,
            m_deliveryClock,
            m_deliveryQueue,
            m_streamStatistics,
            deliveryMode,
            delivererCallback,
            0 /* pts burst adaptation ms */,
            iso13818_1::PCR(0) /* delay start */,
            0 /* no transfer limit */);
        segmentDeliverer.start();
        // And shutdown happily.
        segmentDeliverer.shutdown();
    }

    {
        DelivererCallbackStub delivererCallback;

        DeliveryMode deliveryMode;
        SegmentDeliverer segmentDeliverer(
            m_systemCounter,
            m_bandwidthPolicy,
            m_deliveryClock,
            m_deliveryQueue,
            m_streamStatistics,
            deliveryMode,
            delivererCallback,
            0 /* pts burst adaptation ms */,
            iso13818_1::PCR(0) /* delay start */,
            0 /* no transfer limit */);

        delivererCallback.addExpectation<ExactlyOne>(
            abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
            )
        );

        segmentDeliverer.start();
        
        // Move from discarding to running should not stop us!
        deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, true);
        
        EXPECT_EQ(delivererCallback.awaitExpectations(),0);
        segmentDeliverer.shutdown();
    }
}

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
TEST_F(SegmentDelivererTest, testDeliverWebVTT) {

    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        ABR_DISABLE_BURST /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );
    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
            stopExecutionFunctor1)
        )
        );


    abr::porting::shared_ptr<SegmentCount> segmentCounterTs(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParserTs(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegmentTs(
        new DownloadableSegment(
        0,
        segmentCounterTs,
        uriDetails1,
        "",
        0,
        "1000", 
        1000000,
        segmentParserTs,
        porting::shared_ptr<crypt::DecryptionKey>()));

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<abr::Chunk> chunkTs;
    loadChunk(cb1, downloadableSegmentTs, segmentDeliverer, chunkTs, true, 2000);
    chunkTs->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);

    abr::porting::shared_ptr<SegmentCount> segmentCounterVtt(new SegmentCount(0, 5, 0));

    abr::porting::shared_ptr<SegmentParserBase> segmentParserVtt(new SubtitleSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails2(make_pair(Uri( "TestData/m3u8/WebVTTSubs/subs1.webvtt"),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegmentVtt(
        new DownloadableSegment(0, segmentCounterVtt, uriDetails2, "", 0,
                                "1000", 1000000, segmentParserVtt, porting::shared_ptr<crypt::DecryptionKey>(), 1));

    abr::porting::shared_ptr<abr::Chunk> chunkVtt;
    chunkVtt.reset(new Chunk(downloadableSegmentVtt, Chunk::SEGMENT_SUBTITLE, Chunk::DOWNLOAD_ONLY));

    std::ifstream inFile(downloadableSegmentVtt->getAbsolutePath().c_str());
    std::string inFileStr((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
    porting::vector<char> subtitleBuffer(inFileStr.begin(), inFileStr.end());
    downloadableSegmentVtt->setSubtitleBuffer(subtitleBuffer);

    downloadableSegmentVtt->parse();

    if (chunkVtt->getDownloadableSegment()->isValid()) {
        chunkVtt->split();
    }

    chunkVtt->setReferencePcr(iso13818_1::PCR(0)); // no delta to Ts pcr for VTT pcr
    
    m_deliveryQueue.publish(chunkVtt);
    m_deliveryQueue.publish(chunkTs);

    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    delivererCallback.addExpectation<ExactlyOne>(abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(
            Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, DontCheck, DontCheck>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
    );

        SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );
    
    
    // AbrStart
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long,
        CheckNonZero,
        CheckNonZero>(),
        0,
        0)
        )
        );
    
    ABR_PES pes;
    memset(&pes, 0, sizeof(ABR_PES));

    delivererCallback.addExpectation<AtLeastOne>(abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleAllPes(
            Param1Check<const ABR_PES *const, DontCheck>(), static_cast<const ABR_PES*>(&pes))
        )
    );
        
    delivererCallback.addExpectation<AnyAmount>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long,
        CheckNonZero,
        CheckNonZero>(),
        0,
        0, 
        stopExecutionFunctor2)
        )
        );
    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    //  - handle Pes callback for subtitles.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();
    
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );
    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor3)
        )
        );

    // Wait for data delivery to complete.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();
    
    StopExecutionFunctor stopExecutionFunctor4;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor4)
        )
        );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);

}
#endif

TEST_F(SegmentDelivererTest, testPlayoutContentWithoutFirstBurst) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, get streaming ready, 
    // receive content, shutdown.
    // Delivery should not contain any burst.
    //

    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        ABR_DISABLE_BURST /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );
    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(
        0,
        segmentCounter,
        uriDetails,
        "",
        0,
        "1000", 
        1000000,
        segmentParser,
        porting::shared_ptr<crypt::DecryptionKey>()));

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    const int chunkSize = chunk->getSegmentBufferUsage();
    m_deliveryQueue.publish(chunk);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - Buffer not empty status notification callback.
    //  - streaming ready callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long,
        CheckNonZero,
        CheckNonZero>(),
        0,
        0,
        stopExecutionFunctor2)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );
    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor3)
        )
        );

    // Wait for data delivery to complete.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();

    StopExecutionFunctor stopExecutionFunctor4;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor4)
        )
        );

    // And shutdown happily.
    abr::test::resumeExecution();
    segmentDeliverer.shutdown();
    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor4();


    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = 
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();


    int receivedDataSize = 0;
    int count = 0;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {

            SCOPED_TRACE(testing::Message() << "callback no = " << count);

            receivedDataSize += (*i)->m_param2;

            // Make sure that no segment is greater than 25k.  There should be no burst!
            EXPECT_LT((*i)->m_param2, 25000U);
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    abr::test::resumeExecution();

}


TEST_F(SegmentDelivererTest, testPlayoutContentWithFirstBurst) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, get streaming ready, 
    // receive first burst and content, shutdown.
    // Delivery should not contain first burst.
    //

    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        1000 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );


    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(
        0,
        segmentCounter,
        uriDetails,
        "",
        0,
        "1000", 
        1000000,
        segmentParser,
        porting::shared_ptr<crypt::DecryptionKey>()));

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    const int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);

    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - Buffer not empty status notification callback.
    //  - streaming ready callback.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );


    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );
    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );



    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Once we have underflowed we expect:
    //  - end of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();


    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );



    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();
    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();



    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = 
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int receivedDataSize = 0;
    int count = 0;
    bool firstBurstHandled = false;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;

            SCOPED_TRACE(testing::Message() << "callback no = " << count);

            if (!firstBurstHandled) {
                // First burst should be at least pcr->pts gap + 1000ms.

                // According to overviewer, we should deliver up to the PTS
                // 0x337F980 (54000000) + 1000MS (27000000) = 4D3F640.
                // The PCR for segment starting at packet offset 1716 is 0x4D5D46E.
                // We should deliver the first burst of packets 0-1715.
                // 1716 packets * 188 bytes = 
                EXPECT_GE((*i)->m_param2, 322608U);
                firstBurstHandled = true;
            } else {
                // If this isnt the first delivery, then make sure no segment is 
                // greater than 20k.  There should be no burst!
                EXPECT_LT((*i)->m_param2, 20000U);
            }
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    abr::test::resumeExecution();

}

TEST_F(SegmentDelivererTest, testPlayoutContentWithFirstBurstCapped) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, get streaming ready, 
    // receive first burst and content, shutdown.
    // Delivery should not contain first burst.  First burst should not 
    // exceed 1.5 chunks.
    //
    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        missing_chunk_vector(new porting::vector<DurationMs>()),
        chunk3_vector(new porting::vector<DurationMs>());
    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        2000 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );
    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual,CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(
        0,
        segmentCounter,
        uriDetails,
        "",
        0,
        "1000", 
        1000000,
        segmentParser,
        porting::shared_ptr<crypt::DecryptionKey>()));

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    const int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);

    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - Buffer not empty status notification callback.
    //  - streaming ready callback.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    //  - end of chunk callback.
    //  - lots of handle data callback(s).

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();

    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();

    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();



    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = 
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();


    int receivedDataSize = 0;
    int count = 0;
    bool firstBurstHandled = false;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;

            SCOPED_TRACE(testing::Message() << "callback no = " << count);

            if (!firstBurstHandled) {
                // First burst should be capped at 1.5x chunk duration.
                // First PCR is 0x42B8C + 27000000 * 3 (1.5 chunks) = 0x4D821CC.
                // The PCR for segment starting at packet offset 1751 is 0x4E51EC8.
                // We should deliver the first burst of packets 0-1750.
                // 1751 packets * 188 bytes = 329188
                EXPECT_GE((*i)->m_param2, 329188U);
                firstBurstHandled = true;
            } else {
                // If this isnt the first delivery, then make sure no segment is 
                // greater than 20k.  There should be no burst!
                EXPECT_LT((*i)->m_param2, 20000U);

            }
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    abr::test::resumeExecution();

}


TEST_F(SegmentDelivererTest, testInitialMissingChunk) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue missing chunk, queue content,
    // get initial content unavailable, get streaming ready, receive first 
    // burst and content, shutdown.
    //
    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        0 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);
    abr::test::stopExecution();
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), 
        ABR_STATUS_BUFFER_HAS_DATA,
        stopExecutionFunctor1)
        )
        );

    // Publish a missing chunk.
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(
        0,
        segmentCounter,
        uriDetails,
        "",
        0,
        "1000", 
        1000000,
        segmentParser,
        porting::shared_ptr<crypt::DecryptionKey>()));
    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    m_deliveryQueue.publish(chunk);

    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // From a missing chunk we expect:
    //  - Buffer empty status notification callback.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)
        )
        );

    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleInitialContentUnavailable()
        )
        );

    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(), 
        ABR_CHUNK_INFO(), 
        false /* not following flush */, 
        false /* not following ecm/psi change */,
        stopExecutionFunctor2)
        )
        );

    // Publish some content.
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(1)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", 1, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    CircularBufferTestCleanup cb1;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - streaming ready callback.
    //  - Buffer not empty status notification callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), 
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor3)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    //  - end of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData()
        )
        );

    // And shutdown happily.
    abr::test::resumeExecution();
    segmentDeliverer.shutdown();

    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    abr::test::resumeExecution();
}


TEST_F(SegmentDelivererTest, testMultipleInitialMissingChunks) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue several missing chunks, queue
    // content, get initial content unavailable, get streaming ready, receive 
    // first burst and content, shutdown.
    //

    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > missing_chunk1_vector(new porting::vector<DurationMs>()),
                                      missing_chunk2_vector(new porting::vector<DurationMs>()),
                                      missing_chunk3_vector(new porting::vector<DurationMs>()),
                                      chunk3_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        0 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
            0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
    );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
    );

    // Actually, we always expect 3, but one will do and we don't want to wait
    // on the expectation of 3 before continuing, else we'll get a buffer empty
    // notification before the 3rd callback.
    // first Callback stops execution and resumes test updates to deliver real chunk
    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleInitialContentUnavailable(stopExecutionFunctor1)
        )
    );
    // Should get another 2 notifications, but ok if they don't arrive
    delivererCallback.addExpectation<Range<0,2> >(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleInitialContentUnavailable()
        )
    );

    // Publish a missing chunk.
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
                                                new DownloadableSegment(
                                                    0,
                                                    segmentCounter,
                                                    uriDetails,
                                                    "",
                                                    0,
                                                    "1000", 
                                                    1000000,
                                                    segmentParser,
                                                    porting::shared_ptr<crypt::DecryptionKey>()));
    downloadableSegment->setIsFirst();
    abr::porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk1_vector);
    m_deliveryQueue.publish(chunk);

    ByteRangeUri uriDetails1(make_pair(Uri(makePath(1)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", 1, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk2_vector);
    m_deliveryQueue.publish(chunk);

    ByteRangeUri uriDetails2(make_pair(Uri(makePath(2)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails2, "", 2, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk3_vector);
    m_deliveryQueue.publish(chunk);

    ABR_CHUNK_INFO segmentInfo;
    memset(&segmentInfo, 0, sizeof(ABR_CHUNK_INFO));

    // From a missing chunk we expect:
    //  - Buffer empty status notification callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
                                                                    ABR_CHUNK_INFO(),
                                                                    false /* not following flush */,
                                                                    false /* not following flush */,
                                                                    stopExecutionFunctor2)
        )
    );

    // Publish some content.
    ByteRangeUri uriDetails3(make_pair(Uri(makePath(3)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter,uriDetails3, "", 3, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    CircularBufferTestCleanup cb1;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk3_vector);
    m_deliveryQueue.publish(chunk);

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - streaming ready callback.
    //  - Buffer not empty status notification callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();
    

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
    );

    // Chunk 3.
    SetTimeIncrementsFunctor chunk3_functor(chunk3_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), static_cast<const ABR_CHUNK_INFO*>(&segmentInfo),chunk3_functor)
        )
    );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
    );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
    );


    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
                                                                        ABR_STATUS_BUFFER_IS_EMPTY,
                                                                        stopExecutionFunctor3)
        )
    );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - end of chunk callback (for missing chunk).
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    //  - end of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleEndOfData()
        )
    );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();
    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
}

TEST_F(SegmentDelivererTest, testMissingChunkDuringPlayback) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, missing chunk and more
    // content, get streaming ready, data delivery, null start of chunk, 
    // data delivery, shutdown.
    //

    DelivererCallbackStub delivererCallback;
    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        ABR_DISABLE_BURST /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(0, segmentCounter, uriDetails, "", 0, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    abr::porting::shared_ptr<abr::Chunk> chunk;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        missing_chunk_vector(new porting::vector<DurationMs>()),
        chunk3_vector(new porting::vector<DurationMs>());

    abr::test::stopExecution();
    segmentDeliverer.start();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    CircularBufferTestCleanup cb1;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);


    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - streaming ready callback.
    //  - Buffer not empty status notification callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    // Publish a missing chunk.
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(1)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", 1, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));

    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk_vector);
    m_deliveryQueue.publish(chunk);

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    //
    // Chunk 1.
    //
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    ByteRangeUri uriDetails2(make_pair(Uri(makePath(2)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails2, "", 2, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    CircularBufferTestCleanup cb2;
    loadChunk(cb2, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunkSize += chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk3_vector);
    m_deliveryQueue.publish(chunk);

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );


    //
    // Chunk 2.
    //
    SetTimeIncrementsFunctor missing_chunk_functor(missing_chunk_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, missing_chunk_functor)
        )
        );


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );


    //
    // Chunk 3.
    //
    SetTimeIncrementsFunctor chunk3_functor(chunk3_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk3_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );
    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).



    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();

    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();


    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();


    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = 
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int receivedDataSize = 0;
    int count = 0;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;

            SCOPED_TRACE(testing::Message() << "callback no = " << count);

            // Make sure that no segment is greater than 20k.  There should be no burst!
            EXPECT_LT((*i)->m_param2, 20000U);
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    //abr::test::resumeExecution();
}

TEST_F(SegmentDelivererTest, testMissingChunkDuringPlaybackWithStopStart) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, missing chunk and more
    // content, get streaming ready, data delivery, null start of chunk, issue
    // stop, get streaming ready, issue start, data delivery, shutdown.
    //


    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        missing_chunk_vector(new porting::vector<DurationMs>()),
        chunk3_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        0 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();


    delivererCallback.addExpectation<ExactlyOne>(//1
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(//3
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0, segmentCounter, uriDetails, "", 0, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);


    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - start of data callback.
    //  - Buffer has data status notification callback.
    //  - streaming ready callback.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    delivererCallback.addExpectation<ExactlyOne>(//4
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );


    //
    // Chunk 1
    //
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(//5
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, CheckNotEqual>(), &chunkInfo, chunk1_functor)
        )
        );


    delivererCallback.addExpectation<AnyAmount>(//6
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );


    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    //
    // Chunk 1
    //
    delivererCallback.addExpectation<ExactlyOne>(//7
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    //
    // Chunk 2 - Missing chunk 
    //

    // Publish a missing chunk.

    ByteRangeUri uriDetails1(make_pair(Uri(makePath(1)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", 1, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk_vector);
    m_deliveryQueue.publish(chunk);


    SetTimeIncrementsFunctor missing_chunk_functor(missing_chunk_vector);
    delivererCallback.addExpectation<ExactlyOne>(//8
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, missing_chunk_functor)
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(//9
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk(stopExecutionFunctor2)
        )
        );

    // Publish another chunk.
    CircularBufferTestCleanup cb2;
    ByteRangeUri uriDetails2(make_pair(Uri(makePath(2)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails2, "", 2, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    loadChunk(cb2, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunkSize += chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk3_vector);
    m_deliveryQueue.publish(chunk);

    // We expect:
    // Pre-process for chunk 3
    // The remainder of the handle data callbacks for chunk 1
    // The End of chunk callback for chunk 1
    // The start of chunk for missing chunk 2

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();



    delivererCallback.addExpectation<ExactlyOne>(//10
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING)
        )
        );

    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(//11
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor3)
        )
        );

    // AbrStop. :(
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, false);

    // We expect a streaming ready callback next.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();



    delivererCallback.addExpectation<ExactlyOne>(//12
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    //
    // Chunk 3.
    //
    SetTimeIncrementsFunctor chunk3_functor(chunk3_vector);
    delivererCallback.addExpectation<ExactlyOne>(//13
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk3_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(//14
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//15
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor4;
    delivererCallback.addExpectation<ExactlyOne>(//16
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor4)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor4();



    delivererCallback.addExpectation<ExactlyOne>(//17
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData()
        )
        );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();

    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.

    EXPECT_EQ(delivererCallback.awaitExpectations(),0);

}


TEST_F(SegmentDelivererTest, testStopWithTrailingMissingChunk) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, missing chunk get
    // streaming ready, data delivery, null start of chunk, issue stop, publish
    // content, get streaming ready, issue start, data delivery, shutdown.
    //


    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        chunk2_vector(new porting::vector<DurationMs>()),
        missing_chunk_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        0 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);
    segmentDeliverer.start();
    abr::test::stopExecution();

    delivererCallback.addExpectation<ExactlyOne>(//1
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(//3
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0, segmentCounter, uriDetails, "", 0, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);


    ABR_CHUNK_INFO emptyChunkInfo;
    memset(&emptyChunkInfo, 0, sizeof(ABR_CHUNK_INFO));
    emptyChunkInfo._info.referencePts = ABR_PTS_90_KHZ_UNDEFINED;

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - Buffer has data status notification callback.
    //  - streaming ready callback.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    delivererCallback.addExpectation<ExactlyOne>(//4
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    //
    // Chunk 1
    //
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(//5
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, CheckContentsNotEqual>(), &emptyChunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<AnyAmount>(//6
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    delivererCallback.addExpectation<ExactlyOne>(//7
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    CircularBufferTestCleanup cb2;
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(1)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", 1, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    loadChunk(cb2, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk2_vector);
    m_deliveryQueue.publish(chunk);

    // Publish a missing chunk.
    ByteRangeUri uriDetails2(make_pair(Uri(makePath(2)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails2, "", 2, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk_vector);
    m_deliveryQueue.publish(chunk);

    //
    // Chunk 2
    //
    SetTimeIncrementsFunctor chunk2_functor(chunk2_vector);
    delivererCallback.addExpectation<ExactlyOne>(//8
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, CheckContentsNotEqual>(), &emptyChunkInfo, chunk2_functor)
        )
        );


    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<AnyAmount>(//9
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(),
        0,
        0,
        stopExecutionFunctor2)
        )
        );


    // We expect:
    // Pre-process for chunk 3
    // The remainder of the handle data callbacks for chunk 1
    // The End of chunk callback for chunk 1
    // The start of chunk for missing chunk 2
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();



    delivererCallback.addExpectation<ExactlyOne>(//10
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING)
        )
        );

    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(//11
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor3)
        )
        );

    // AbrStop. :(
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, false);

    // We expect a streaming ready callback next.
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();



    delivererCallback.addExpectation<UptoOne>(//12
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(), 
        ABR_CHUNK_INFO(), 
        false /* not following flush */, 
        false /* not following ecm/psi change */,
        NullFunctor)
        )
        );



    delivererCallback.addExpectation<ExactlyOne>(//13
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    //
    // Chunk 2
    //
    delivererCallback.addExpectation<AnyAmount>(//14
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//15
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    //
    // Chunk 3.
    //
    SetTimeIncrementsFunctor missing_chunk_functor(missing_chunk_vector);
    delivererCallback.addExpectation<ExactlyOne>(//16
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, CheckNull>(), NULL,missing_chunk_functor)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//17
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor4;
    delivererCallback.addExpectation<UptoOne>(//18
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor4)
        )
        );


    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor4();

    delivererCallback.addExpectation<ExactlyOne>(//19
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData()
        )
        );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();

    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);

}



TEST_F(SegmentDelivererTest, testMultipleMissingChunksDuringPlayback) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, multiple missing chunks, 
    // get streaming ready, data delivery, null start of chunk, issue stop, publish
    // content, get streaming ready, issue start, data delivery, shutdown.
    //

    short currentSegmentNo = 0;
    DelivererCallbackStub delivererCallback;

    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        missing_chunk1_vector(new porting::vector<DurationMs>()),
        missing_chunk2_vector(new porting::vector<DurationMs>()),
        missing_chunk3_vector(new porting::vector<DurationMs>()),
        chunk2_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        ABR_DISABLE_BURST /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>( // 1
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>( //2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(//3
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0, segmentCounter, uriDetails, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    currentSegmentNo++;
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);


    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - streaming ready callback.
    //  - Buffer not empty status notification callback.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    // Publish missing chunks.
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    currentSegmentNo++;
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk1_vector);
    m_deliveryQueue.publish(chunk);

    ByteRangeUri uriDetails2(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails2, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    currentSegmentNo++;
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk2_vector);
    m_deliveryQueue.publish(chunk);

    ByteRangeUri uriDetails3(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails3, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    currentSegmentNo++;
    chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING));
    downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::GuesstimatedDuration);
    chunk->split();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*missing_chunk3_vector);
    m_deliveryQueue.publish(chunk);


    delivererCallback.addExpectation<ExactlyOne>(//4
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    //
    // Chunk 1.
    //
    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(//5
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(//6
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//7
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    //
    // Chunk 2.
    //
    SetTimeIncrementsFunctor missing_chunk1_functor(missing_chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(//8
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, missing_chunk1_functor)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//9
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    //
    // Chunk 3.
    //
    struct SetTimeIncrementsAndStopFunctor: public Functor{
        SetTimeIncrementsAndStopFunctor(porting::shared_ptr<porting::vector<DurationMs> > timesInc):_timesInc(timesInc),m_alreadyStoped(false){
        }
        inline void operator()(){
            porting::mutex::scoped_lock lock(m_mutex);
            abr::test::setTimeIncrements(_timesInc);
            if (!m_alreadyStoped ){
                abr::test::stopExecution();
                m_alreadyStoped = true;
            }
        }
        void stop(){
            porting::mutex::scoped_lock lock(m_mutex);
            if (!m_alreadyStoped ){
                abr::test::stopExecution();
                m_alreadyStoped = true;
            }
        }
        porting::shared_ptr<porting::vector<DurationMs> > _timesInc;
    private:
        bool m_alreadyStoped;
        porting::mutex m_mutex;
    }setTimeIncrementsAndStopFunctor(missing_chunk2_vector);


    delivererCallback.addExpectation<ExactlyOne>(//10
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, setTimeIncrementsAndStopFunctor)
        )
        );



    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    setTimeIncrementsAndStopFunctor.stop();




    delivererCallback.addExpectation<AnyAmount>(//11
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );


    delivererCallback.addExpectation<ExactlyOne>(//12
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );


    //
    // Chunk 4.
    //
    SetTimeIncrementsFunctor missing_chunk3_functor(missing_chunk3_vector);
    delivererCallback.addExpectation<ExactlyOne>(//13
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, missing_chunk3_functor)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//14
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );


    CircularBufferTestCleanup cb2;
    ByteRangeUri uriDetails4(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails4, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    loadChunk(cb2, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunkSize += chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk2_vector);
    m_deliveryQueue.publish(chunk);


    //
    // Chunk 5.
    //
    SetTimeIncrementsFunctor chunk2_functor(chunk2_vector);
    delivererCallback.addExpectation<ExactlyOne>(//15
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk2_functor)
        )
        );


    delivererCallback.addExpectation<AtLeastOne>(//16
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//17
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(//18
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();


    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(//19
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );

    // And shutdown happily.
    abr::test::resumeExecution();
    segmentDeliverer.shutdown();
    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    //abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();


    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int receivedDataSize = 0;
    int count = 0;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;

            SCOPED_TRACE(testing::Message() << "callback no = " << count);
            // Make sure that no segment is greater than 20k.  There should be no burst!
            EXPECT_LT((*i)->m_param2, 25000U);
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    abr::test::resumeExecution();

}

TEST_F(SegmentDelivererTest, testMultipleMissingChunksWithECMSWITCHDuringPlayback) {


    //
    // Test scenario:
    // Create deliverer, start thread, queue content, multiple missing chunks, 
    // get streaming ready, data delivery, null start of chunk, issue stop, publish
    // content, get streaming ready, issue start, data delivery, shutdown.
    //

    short currentSegmentNo = 0;
    DelivererCallbackStub delivererCallback;

    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        missing_chunk1_vector(new porting::vector<DurationMs>()),
        missing_chunk2_vector(new porting::vector<DurationMs>()),
        missing_chunk3_vector(new porting::vector<DurationMs>()),
        chunk2_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        0 /* pts burst adaptation ms */,
        iso13818_1::PCR(1000) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>( // 1
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>( //2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );
        
    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>( //2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY, stopExecutionFunctor1)
        )
        );
 

    // Publish an ECM switch chunk that fills up the queue and has an unsatisfiable PCR-PTS gap
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0, segmentCounter, uriDetails, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    currentSegmentNo++;
    abr::porting::shared_ptr<abr::Chunk> chunk;
    CircularBufferTestCleanup cb1;
    generateSegments(cb1, 
                     downloadableSegment,
                     chunk, 
                     2000, 
                     iso13818_1::PCR(0x10000000), 
                     iso13818_1::PCR(0x1F000000), 
                     true,
                     true);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);
    
    chunk.reset();
    downloadableSegment.reset();

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();

    // Now add another segment (a valid one this time) and check that it is delivered correctly.
    CircularBufferTestCleanup cb2;
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(currentSegmentNo)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", currentSegmentNo, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    generateSegments(cb2, 
                     downloadableSegment,
                     chunk, 
                     2000, 
                     iso13818_1::PCR(0x20000000), 
                     iso13818_1::PCR(0x20000000), 
                     true,
                     true);
    int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk2_vector);
    m_deliveryQueue.publish(chunk);

    delivererCallback.addExpectation<ExactlyOne>( //2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );
 
    delivererCallback.addExpectation<ExactlyOne>(//4
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );


    delivererCallback.addExpectation<ExactlyOne>(//3
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* following ecm/psi change */)
        )
        );


    //
    // Chunk 2.
    //
    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    delivererCallback.addExpectation<ExactlyOne>(//15
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDelayStart(Param1Check<ABR_CHUNK_INFO, DontCheck>(), chunkInfo)
        )
        );

    SetTimeIncrementsFunctor chunk2_functor(chunk2_vector);
    delivererCallback.addExpectation<ExactlyOne>(//15
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk2_functor)
        )
        );


    delivererCallback.addExpectation<AtLeastOne>(//16
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//17
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );



    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(//18
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();


    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(//19
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );

    // And shutdown happily.
    abr::test::resumeExecution();
    segmentDeliverer.shutdown();
    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    //abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();


    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int receivedDataSize = 0;
    int count = 0;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    abr::test::resumeExecution();

}


TEST_F(SegmentDelivererTest, testAssetChange) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, get streaming ready, start,
    // data delivery, stop, flush, publish content, get streaming ready, start,
    // data delivery, stop, shutdown.
    //


    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>()), 
        chunk2_vector(new porting::vector<DurationMs>()),
        chunk3_vector(new porting::vector<DurationMs>()),
        chunk4_vector(new porting::vector<DurationMs>()),
        chunk5_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        0 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0, segmentCounter, uriDetails, "", 0, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);
    m_deliveryQueue.publish(chunk);

    CircularBufferTestCleanup cb2;
    ByteRangeUri uriDetails1(make_pair(Uri(makePath(1)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails1, "", 1, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    loadChunk(cb2, downloadableSegment, segmentDeliverer, chunk, false, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk2_vector);
    m_deliveryQueue.publish(chunk);


    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - Buffer not empty status notification callback.
    //  - streaming ready callback.

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    struct StopDeliveringFunctor: public Functor{
        StopDeliveringFunctor(DeliveryMode& deliveryMode):m_deliveryMode(deliveryMode),m_maxExecutions(10),m_counter(0){
        }
        inline void operator()(){
            if (m_counter == m_maxExecutions){
                m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, false);
            }
            m_counter++;
        }
        DeliveryMode& m_deliveryMode;
        int	m_maxExecutions,m_counter;
    }stopDeliveringFunctor(deliveryMode);


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );


    // Chunk 2.
    SetTimeIncrementsFunctor chunk2_functor(chunk2_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk2_functor)
        )
        );


    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, DontCheck, DontCheck>(), 0, 0,stopDeliveringFunctor)
        )
        );


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(),
        ABR_DELIVERY_MODE_DELIVERING,
        ABR_DELIVERY_MODE_NOT_DELIVERING
        )
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor2)
        )
        );


    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData()
        )
        );

    SyncContextFactory fcf;
    SyncContext fc = fcf.newContext();
    //deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, false);

    downloadableSegment = abr::porting::shared_ptr<DownloadableSegment>();
    chunk.reset(new ChunkFlushTrigger(downloadableSegment, Chunk::ASSET_CHANGE, fc, Chunk::REQUIRES_PACING, trick_mode::TrickModeConfiguration()));
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk3_vector);
    m_deliveryQueue.publish(chunk);


    // Set the flush context to notify host of flush completion - in which case we expect the appropriate callback
    fc.setNotifyHost();
    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleFlushCompleteNotification(stopExecutionFunctor3)
        )
        );

    chunk.reset(new ChunkFlushTrigger(downloadableSegment, Chunk::FLUSH, fc, Chunk::REQUIRES_PACING, trick_mode::TrickModeConfiguration()));
    SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk4_vector);
    m_deliveryQueue.publish(chunk);


    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();
    flushContext.waitForCompletion();



    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor4;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        true /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor4)
        )
        );

    CircularBufferTestCleanup cb3;
    ByteRangeUri uriDetails2(make_pair(Uri(makePath(0)),Uri("")));
    downloadableSegment.reset(new DownloadableSegment(0, segmentCounter, uriDetails2, "", 0, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    loadChunk(cb3, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk5_vector);
    m_deliveryQueue.publish(chunk);

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - streaming ready callback.


    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor4();


    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    SetTimeIncrementsFunctor chunk5_functor(chunk5_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk5_functor)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor5;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor5)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Once we have underflowed we expect:
    //  - end of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor5();

    StopExecutionFunctor stopExecutionFunctor6;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor6)
        )
        );

    abr::test::resumeExecution();
    // And shutdown happily.
    segmentDeliverer.shutdown();

    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor6();


    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = 
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int firstBurstAppliedAfterChannelChange = 0;

    porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
    // Discard the first entry.
    for (++i; i != callbacks.end(); ++i) {
        if ((*i)->m_param2 > 100000) {
            ++firstBurstAppliedAfterChannelChange;
        }
    }

    EXPECT_EQ(firstBurstAppliedAfterChannelChange, 1);
    abr::test::resumeExecution();

}

TEST_F(SegmentDelivererTest, testPauseResume) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue content, get streaming ready, start,
    // data delivery, pause, wait, resume, data delivery, stop, shutdown.
    //


    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        ABR_DISABLE_BURST /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();


    delivererCallback.addExpectation<ExactlyOne>(//1
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(//2
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(//3
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* not following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    CircularBufferTestCleanup cb1;
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0, segmentCounter, uriDetails, "", 0, "1000", 1000000, segmentParser, porting::shared_ptr<crypt::DecryptionKey>()));
    abr::porting::shared_ptr<abr::Chunk> chunk;
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);
    const int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);


    m_deliveryQueue.publish(chunk);

    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
    //  - start of data callback.
    //  - Buffer not empty status notification callback.
    //  - streaming ready callback.


    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor1();


    delivererCallback.addExpectation<ExactlyOne>(//4
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(//5
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    struct PauseAndCheckForCallbacksFunctor: public Functor{
        PauseAndCheckForCallbacksFunctor(DeliveryMode& deliveryMode,DelivererCallbackStub& delivererCallback):
            m_deliveryMode(deliveryMode),_delivererCallback(delivererCallback),m_maxExecutions(10),m_counter(0),m_alreadyStoped(false){
        }
        inline void operator()(){
            porting::mutex::scoped_lock lock(m_mutex);
            if (m_counter == m_maxExecutions){
                m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false);
                // callback lock already held since we are in the middle of a callback
                m_initialCallbackCount = _delivererCallback.getCallbackRecordsWithoutLock<DelivererCallbackStub::ReceivedHandleData>().size();
                if (!m_alreadyStoped ){
                    abr::test::stopExecution();
                    m_alreadyStoped = true;
                }
            }
            m_counter++;
        }
        void stopExecution(){
            porting::mutex::scoped_lock lock(m_mutex);
            if (!m_alreadyStoped ){
                abr::test::stopExecution();
                m_alreadyStoped = true;
            }
        }

        DeliveryMode& m_deliveryMode;
        DelivererCallbackStub& _delivererCallback;
        int	m_maxExecutions,m_counter;
        int m_initialCallbackCount;
        bool m_alreadyStoped;
        porting::mutex m_mutex;
    }pauseAndCheckForCallbacksFunctor(deliveryMode,delivererCallback);


    delivererCallback.addExpectation<AtLeastOne>(//6
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(),
        0,
        0,
        pauseAndCheckForCallbacksFunctor)
        )
        );

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Now the deliverer has started, we expected:
    //  - start of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    pauseAndCheckForCallbacksFunctor.stopExecution();



    delivererCallback.addExpectation<ExactlyOne>(//7
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(),
        ABR_DELIVERY_MODE_DELIVERING,
        ABR_DELIVERY_MODE_PAUSED)
        )
        );


    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    //
    // Ensure there are no data deliveries whilst paused.
    //
    abr::porting::sleep(1000);
    EXPECT_EQ(delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>().size(), 
        static_cast<size_t>(pauseAndCheckForCallbacksFunctor.m_initialCallbackCount));
    abr::test::stopExecution();

    delivererCallback.addExpectation<ExactlyOne>(//8
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    // Once we have started delivery, we can expect data delivery to begin immediately.
    delivererCallback.addExpectation<AnyAmount>(//9
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, DontCheck, DontCheck>(), 0, 0)
        )
        );

    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    delivererCallback.addExpectation<ExactlyOne>(//10
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<ExactlyOne>(//11
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(),
        ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );

    // Once we have underflowed we expect:
    //  - end of chunk callback.
    //  - lots of handle data callback(s).
    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor2();


    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(//12
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );

    // And shutdown happily.
    abr::test::resumeExecution();
    segmentDeliverer.shutdown();
    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.

    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();


    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks = 
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int receivedDataSize = 0;
    int count = 0;
    for (
        porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;

            SCOPED_TRACE(testing::Message() << "callback no = " << count);

            // Make sure that no segment is greater than 50k.  There should be no burst!
            EXPECT_LT((*i)->m_param2, 50000U);
    }

    EXPECT_EQ(receivedDataSize, chunkSize);
    abr::test::resumeExecution();

}

TEST_F(SegmentDelivererTest, testPMTDiscontinuity) {
    //
    // Test scenario:
    // Create deliverer, start thread, queue 2 discontinuous segments of content up
    // Get streaming ready
    // Receive first burst
    // Recieve 1st chunk of content
    // Recieve 2nd chunk of content with the _psiChangedFlag set in the chunk info
    // Shutdown
    // Delivery should not contain first burst.
    //

    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());
    porting::shared_ptr<porting::vector<DurationMs> > chunk2_vector(new porting::vector<DurationMs>());

    // default value is ABR_DELIVERY_MODE_NOT_DELIVERING
    DeliveryMode deliveryMode;

    // create a new segmentDeliverer to test
    SegmentDeliverer segmentDeliverer(
        m_systemCounter,
        m_bandwidthPolicy,
        m_deliveryClock,
        m_deliveryQueue,
        m_streamStatistics,
        deliveryMode,
        delivererCallback,
        1000 /* pts burst adaptation ms */,
        iso13818_1::PCR(0) /* delay start */,
        0 /* no transfer limit */);

    // stop the system counter mock
    abr::test::stopExecution();
    // start the segmentDeliverer thread
    segmentDeliverer.start();

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfData()
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_HAS_DATA)
        )
        );

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
        ABR_CHUNK_INFO(),
        false /* not following flush */,
        false /* following ecm/psi change */,
        stopExecutionFunctor1)
        )
        );

    // note the last expectation fills in the optional functor parameter which is used to stop the system counter mock

    // create a new segment counter
    abr::porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));

    // create the first down-loaded segment object with an empty path
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(
            0,
            segmentCounter,
            uriDetails,
            "",
            0,
            "1000",
            1000000,
            segmentParser,
            porting::shared_ptr<crypt::DecryptionKey>()));

    // create a new chunk object - to hold a downloaded segment
    abr::porting::shared_ptr<abr::Chunk> chunk;

    CircularBufferTestCleanup cb1;
    // this loads segment 0 from TestData/1000/ into the segment Deliverer
    loadChunk(cb1, downloadableSegment, segmentDeliverer, chunk, true, 2000);

    const int chunkSize = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk1_vector);

    // publish this new segment onto the delivery queue of the segment deliverer
    // (just as the processor thread would have done)
    m_deliveryQueue.publish(chunk);

    // create a new segment counter
    abr::porting::shared_ptr<SegmentCount> segmentCounter2(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParser2(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));

    // create the 2nd down-loaded segment object with an empty path
    ByteRangeUri uriDetails4(make_pair(Uri(makePath(4)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment2(
        new DownloadableSegment(
            0,
            segmentCounter2,
            uriDetails4,
            "",
            4,
            "1000",
            1000000,
            segmentParser2,
            porting::shared_ptr<crypt::DecryptionKey>()));

    CircularBufferTestCleanup cb2;
    // this loads segment 4 from TestData/1000/ into the segment Deliverer
    loadChunk(cb2, downloadableSegment2, segmentDeliverer, chunk, false, 2000);

    const int chunkSize2 = chunk->getSegmentBufferUsage();
    chunk->getSegmentsPCRInMilliseconds<TsSegment::LIST>(*chunk2_vector);

    // publish this new segment onto the delivery queue of the segment deliverer
    // (just as the processor thread would have done)
    m_deliveryQueue.publish(chunk);

    ABR_CHUNK_INFO chunkInfo;
    memset(&chunkInfo, 0, sizeof(ABR_CHUNK_INFO));

    // Now the deliverer has content, we expect:
    //  - preprocess chunk callback.
     //  - start of data callback.
    //  - Buffer not empty status notification callback.
    //  - streaming ready callback.

    // kick off the system counter mock to drive the test forwards to acheive this first stage
    // this will provide the deliverer with content and trigger a call to the streaming ready call back
    // but will not yet start to deliver content (until we set the delivery mode to ABR_DELIVERY_MODE_DELIVERING)
    abr::test::resumeExecution();

    // the expectations set up above should all have been met
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);

    // the functor used to stop the system counter mock is called again just in case
    stopExecutionFunctor1();

    // next the delivery mode is going to be changed to delivering - set some expectations up around that event

    // add some more expectations around that

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
        );

    SetTimeIncrementsFunctor chunk1_functor(chunk1_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, DontCheck>(), &chunkInfo, chunk1_functor)
        )
        );

    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    // expect the _psiChangedFlag to be set in the chunk info after a callback with discontinuous content
    chunkInfo._psiChangedFlag = 1;
    SetTimeIncrementsFunctor chunk2_functor(chunk2_vector);
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStartOfChunk(Param1Check<const ABR_CHUNK_INFO *const, CheckPsiChangedFlag>(), &chunkInfo, chunk2_functor)
        )
        );

    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY)
        )
        );

    delivererCallback.addExpectation<AtLeastOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long, CheckNonZero, CheckNonZero>(), 0, 0)
        )
        );

    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfChunk()
        )
        );

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<UptoOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleStatusNotification(Param1Check<ABR_STATUS, CheckEqual>(), ABR_STATUS_BUFFER_IS_EMPTY,
        stopExecutionFunctor2)
        )
        );

    // note the last expectation will also stop the system counter

    // AbrStart. :)
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    // Once we have underflowed we expect:
    //  - end of chunk callback.
    //  - lots of handle data callback(s).

    // set the system counter mock off again
    abr::test::resumeExecution();

    // check that we met the correct expectations
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);

    // make an extra call to stop the system counter mock just in case
    stopExecutionFunctor2();

    // expect an End of data
    StopExecutionFunctor stopExecutionFunctor3;
    delivererCallback.addExpectation<ExactlyOne>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleEndOfData(stopExecutionFunctor3)
        )
        );

    // start time going forwards again to get the last expectation
    abr::test::resumeExecution();

    // And shutdown happily.
    segmentDeliverer.shutdown();

    // Since we've handled start of data, on shutdown we expect
    //  - handle end of data callback.
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);
    stopExecutionFunctor3();

    // Examine the callback records to make sure that we received all the data.
    porting::vector<const DelivererCallbackStub::ReceivedHandleData*> callbacks =
        delivererCallback.getCallbackRecordsWithLock<DelivererCallbackStub::ReceivedHandleData>();

    int receivedDataSize = 0;
    int count = 0;
    bool firstBurstHandled = false;
    for (porting::vector<const DelivererCallbackStub::ReceivedHandleData*>::const_iterator i = callbacks.begin();
        i != callbacks.end(); ++i, ++count) {
            receivedDataSize += (*i)->m_param2;

            SCOPED_TRACE(testing::Message() << "callback no = " << count);

            if (!firstBurstHandled) {
                // First burst should be at least pcr->pts gap + 1000ms.

                // According to overviewer, we should deliver up to the PTS
                // 0x337F980 (54000000) + 1000MS (27000000) = 4D3F640.
                // The PCR for segment starting at packet offset 1716 is 0x4D5D46E.
                // We should deliver the first burst of packets 0-1715.
                // 1716 packets * 188 bytes =
                EXPECT_GE((*i)->m_param2, 322608U);
                firstBurstHandled = true;
            } else {
                // If this isnt the first delivery, then make sure no segment is
                // greater than 20k.  There should be no burst!
                EXPECT_LT((*i)->m_param2, 20000U);
            }
    }

    EXPECT_EQ(chunkSize+chunkSize2, receivedDataSize);
    abr::test::resumeExecution();
}

// Using a sendInfoChunk, this test checks that nothing is being delivered
TEST_F(SegmentDelivererTest, testSendInfoChunk) {

    DelivererCallbackStub delivererCallback;
    porting::shared_ptr<porting::vector<DurationMs> > chunk1_vector(new porting::vector<DurationMs>());

    DeliveryMode deliveryMode;
    SegmentDeliverer segmentDeliverer(m_systemCounter, m_bandwidthPolicy, m_deliveryClock, m_deliveryQueue,
                                      m_streamStatistics, deliveryMode, delivererCallback,
                                      ABR_DISABLE_BURST /* pts burst adaptation ms */,
                                      iso13818_1::PCR(0) /* delay start */,
                                      0 /* no transfer limit */);

    abr::test::stopExecution();
    segmentDeliverer.start();

    StopExecutionFunctor stopExecutionFunctor1;
    delivererCallback.addExpectation<None>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleStreamingReady(Param3Check<ABR_CHUNK_INFO, bool, bool, DontCheck, CheckEqual, CheckEqual>(),
                ABR_CHUNK_INFO(),
                false /* not following flush */,
                false /* not following ecm/psi change */,
                stopExecutionFunctor1)
        )
    );

    abr::porting::shared_ptr<SegmentCount> segmentCounterTs(new SegmentCount(0, 5, 0));
    abr::porting::shared_ptr<SegmentParserBase> segmentParserTs(new TSSegmentParser(segmentDeliverer.getChunkSegmenter()));
    ByteRangeUri uriDetails(make_pair(Uri(makePath(0)),Uri("")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegmentTs(
        new DownloadableSegment(0, segmentCounterTs, uriDetails, "", 0, "1000", 1000000,
                                segmentParserTs, porting::shared_ptr<crypt::DecryptionKey>()
        )
    );

    // Create sendInfo chunk to trigger NOT_DELIVER mode
    CircularBufferTestCleanup cb1;
    porting::shared_ptr<Chunk> sendInfoChunk(
        new ChunkSendInfo(downloadableSegmentTs, 
                          Chunk::SEND_INFO,
                          Chunk::NOTIFICATION_ONLY,
                          Chunk::NOT_DELIVER,
                          false));

    // Publish sendInfo chunk
    m_deliveryQueue.publish(sendInfoChunk);

    // Create TS chunk
    abr::porting::shared_ptr<abr::Chunk> chunkTs;
    loadChunk(cb1, downloadableSegmentTs, segmentDeliverer, chunkTs, true, 2000);

    // Publish chunk
    m_deliveryQueue.publish(chunkTs);

    // Resume
    abr::test::resumeExecution();
    EXPECT_EQ(0, delivererCallback.awaitExpectations());
    stopExecutionFunctor1();

    // Add expectations
    delivererCallback.addExpectation<ExactlyOne>(abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
        new DelivererCallbackStub::ReceivedHandleDeliveryModeChangeCompleteNotification(
            Param2Check<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE, DontCheck, DontCheck>(), ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)
        )
    );

    // AbrStart
    deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);

    StopExecutionFunctor stopExecutionFunctor2;
    delivererCallback.addExpectation<None>(
        abr::porting::shared_ptr<DelivererCallbackStub::ReceivedCallback>(
            new DelivererCallbackStub::ReceivedHandleData(Param2Check<const unsigned char *const, const unsigned long,
                                                          CheckNonZero, CheckNonZero>(), 0, 0)
        )
    );

    abr::test::resumeExecution();
    EXPECT_EQ(delivererCallback.awaitExpectations(), 0);
    stopExecutionFunctor2();

    // Shutdown
    abr::test::resumeExecution();
    segmentDeliverer.shutdown();
    EXPECT_EQ(delivererCallback.awaitExpectations(),0);

}

#ifdef WIN32
#pragma warning ( disable: 4996 )
#endif

void SegmentDelivererTest::loadChunk(SegmentDelivererTest::CircularBufferTestCleanup &cbCleaner, 
                                     abr::porting::shared_ptr<DownloadableSegment> &downloadableSegment,
                                     paced::SegmentDeliverer &segmentDeliverer, 
                                     abr::porting::shared_ptr<Chunk> &chunk, 
                                     const bool isFirst,
                                     const DurationMs durationMs) {
    std::ifstream inFile;
    
    inFile.open(downloadableSegment->getAbsolutePath().c_str(), std::ios::binary);

    EXPECT_TRUE(inFile.good());
    
    if (inFile.good()) {
        inFile.seekg(0, std::ios::end);
        int length = static_cast<int>(inFile.tellg());
        inFile.seekg(0, std::ios::beg);

        iso13818_1::PCR invalidPcr;
        abr::deliverer::paced::Segmenter segmenter(invalidPcr);

        ABR_CIRCULAR_BUFFER_ENTRY &buf = cbCleaner;
        buf.buff_aux_length = 0;
        buf.buff_length = length;
        buf.p_buff = reinterpret_cast<char*>(malloc(length));
        buf.p_buff_aux = 0;
        inFile.read(buf.p_buff, length);
        chunk.reset(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, buf, 0, 1000000));
        if (isFirst) {
            downloadableSegment->setIsFirst();
        }

        downloadableSegment->setSegmentDurationMs(durationMs, DownloadableSegment::GuesstimatedDuration);

        chunk->parseSegment();
        chunk->split();
    }
}

} // namespace paced

} // namespace deliverer

} // namespace abr

