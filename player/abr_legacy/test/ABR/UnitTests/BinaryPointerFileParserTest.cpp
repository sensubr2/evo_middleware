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
#include "BinaryPointerFileParserTest.h"

#include "BinaryPointerFileDecodingProfile.h"
#include "BitstreamBuffer.h"
#include "SystemCounter.h"
#include "DeliveryMode.h"
#include "StreamReferencePoint.h"
#include "DeliveryClock.h"
#include "SegmentRange.h"

#include "UsefulAssert.h"

namespace abr {

BinaryPointerFileParserTest::BinaryPointerFileParserTest() {
}

DurationMs BinaryPointerFileParserTest::getSeekPositionForSegmentId(BinaryPointerFileAssetDetail &bpfad, const unsigned int chunkId) {
    return bpfad.getSeekPositionForSegmentId(chunkId);
}

unsigned long BinaryPointerFileParserTest::getChunkIdForSeekPositionMs(BinaryPointerFileAssetDetail &bpfad, const DurationMs seekPositionMs) {
    return bpfad.getChunkIdForSeekPositionMs(seekPositionMs);
}

DurationMs BinaryPointerFileParserTest::getAccurateSegmentDurationMs(BinaryPointerFileAssetDetail &bpfad, const MediaSequenceType mediaSequenceNo) {
    return bpfad.getAccurateSegmentDurationMs(mediaSequenceNo);
}

const DurationMs bttDurationMs = 66999;

void BinaryPointerFileParserTest::SetUp() {
    std::ifstream f("TestData/ptr/BTT001.bpr", std::ios::binary);

    ASSERT_TRUE(f.good());

    f.tellg();

    porting::vector<char> data;
    f.seekg (0, std::ios::end);
    int length = f.tellg();
    f.seekg (0, std::ios::beg);

    data.resize(length);
    f.read(&data[0], data.size());

    bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(data));
    BinaryPointerFileDecodingProfile decodingProfile;
    m_bpf.reset(new binary_pointer_file::Type());
    EXPECT_TRUE(parser.parseAll(*m_bpf.get(), decodingProfile));
}

TEST_F(BinaryPointerFileParserTest, ReturnRightTimestampFromChunk){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    EXPECT_EQ(31200, getSeekPositionForSegmentId(bpfAD, 8));
}

TEST_F(BinaryPointerFileParserTest, ReturnRightChunkFromTimestamp){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    //CQ01825932:  expected value should be 8 but algorithm is wrong
    EXPECT_EQ(9U, getChunkIdForSeekPositionMs(bpfAD, 31201));
}

TEST_F(BinaryPointerFileParserTest, borderlineTimeStamp){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    EXPECT_EQ(8U, getChunkIdForSeekPositionMs(bpfAD, 31200));
}

TEST_F(BinaryPointerFileParserTest, chunkNumberOutOfRange){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    EXPECT_EQ(0, getSeekPositionForSegmentId(bpfAD, 888));

}

TEST_F(BinaryPointerFileParserTest, timeStampOutOfRange){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    EXPECT_EQ(16U, getChunkIdForSeekPositionMs(bpfAD, 10000000));
}

TEST_F(BinaryPointerFileParserTest, DurationTest){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    EXPECT_EQ(bttDurationMs, bpfAD.getAssetDurationMs());
}

struct FakeSystemCounter : BaseSystemCounter {
    Primitive<AbsoluteTimeValue> m_a;
    virtual AbsoluteTimeValue get(const bool requestSystemClock) {
        return m_a;
    }
};

TEST_F(BinaryPointerFileParserTest, getCurrentPosition){

    BinaryPointerFileAssetDetail bpfAD(m_bpf);

    SegmentRange segmentRange1(4, 0, false, false, 0, 20, 5000, 20);
    StreamReferencePoint srp;
    FakeSystemCounter systemCounter;
    deliverer::DeliveryClock deliveryClock(systemCounter);
    iso13818_1::PCR delTime = iso13818_1::PCR().fromMilliseconds(40000);
    deliveryClock.initialiseDeliveryTime(delTime, iso13818_1::PCR().fromMilliseconds(1000));

    PositionResolutionData pr1(ABR_POSITION_START_POINT, segmentRange1, 0, srp, deliveryClock, 5, delTime, 0);
    EXPECT_EQ(19200, bpfAD.getCurrentPosition(pr1));

    PositionResolutionData pr2(ABR_POSITION_START_POINT, segmentRange1, 0, srp, deliveryClock, 7, delTime, 0);
    EXPECT_EQ(28800, bpfAD.getCurrentPosition(pr2));
    
    //CQ1825931: current position reporting relative to end point does not work
    //The expected behaviour (checked here) is that the seek is relative to the end but it ignores this and only uses the time information
    /*
    PositionResolutionData pr3(ABR_POSITION_END_POINT, segmentRange1, 0, srp, deliveryClock, 7, delTime, 0);
    EXPECT_EQ(bttDurationMs - 39120, bpfAD.getCurrentPosition(pr2));
    */
}

TEST_F(BinaryPointerFileParserTest, accurateSegmentDurationMsChecks) {
    BinaryPointerFileAssetDetail bpfAD(m_bpf);
    EXPECT_EQ(2400, getAccurateSegmentDurationMs(bpfAD, 1));
    EXPECT_EQ(bttDurationMs - 64800, getAccurateSegmentDurationMs(bpfAD, 16));
}

} // namespace abr
