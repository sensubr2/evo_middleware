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

#include "SegmenterTest.h"

#include <fstream>

#include "Chunk.h"
#include "DownloadableSegment.h"
#include "Segmenter.h"

namespace abr { namespace deliverer { namespace unpaced {

void SegmenterTest::SetUp() {
    LoadContent("../UnitTests/TestData/00000000.ts");
}

void SegmenterTest::LoadContent(const char* fileName) {
    //Populate a circular buffer entry with a complete TS segment
    ::memset(&m_cb, 0, sizeof(m_cb));
    std::ifstream ifs;
    ifs.open(fileName, std::ios::binary);
    if (ifs.is_open()) {
        ifs.seekg(0, std::ios::end);
        const int size = static_cast<int>(ifs.tellg());
        std::filebuf *fileBuf = ifs.rdbuf();
        ifs.seekg(0, std::ios::beg);

        char* buf = new char[size];
        fileBuf->sgetn(buf, size);

        m_cb.p_buff = buf;
        m_cb.buff_length = size;

        ifs.close();
    }
    //Pick some arbitrary values, doesn't matter
    m_segmentCounter.reset(new SegmentCount(0, 5, 5));
    //No delay start
    m_segmenter.reset(new Segmenter(iso13818_1::PCR()));
    //A TS parser is needed
    m_parser.reset(new TSSegmentParser(*m_segmenter));
    createNewSegmentInstances();
}

void SegmenterTest::createNewSegmentInstances(bool isIframe) {
    //Provide a default segment
    ByteRangeUri uriDetails(make_pair(Uri("test"),Uri("")));
    m_downloadableSegment.reset(new DownloadableSegment(m_segmentCounter, uriDetails, "", 0, "1000", 1000000, m_parser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO, false, 0, isIframe));
    if(m_chunk.get() != 0) {
        m_chunk->releaseSegmentsList<TsSegment::LIST>(m_chunk, m_chunk);
    }
    //Put that segment in a default chunk
    m_chunk.reset(new Chunk(m_downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, m_cb, NULL, 0, 1000000));
}

void SegmenterTest::TearDown() {
    delete[] m_cb.p_buff;
}

CUTTER_TYPE SegmenterTest::inspectCutterType() {
    return m_segmenter->m_cutterType;
}

TEST_F(SegmenterTest, ptrContentUsesDuration) {
    //Duration based segmenter is use for PTR content as well.
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    //Duration should be the same as before
    EXPECT_EQ(3000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_GT(segments.frontGop().size(), 2U);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    EXPECT_FALSE(segments.front().dataIsBulkLocalised);
}

TEST_F(SegmenterTest, ptrContentWithoutPacketAlignmentWillBeCut) {
    //Duration based segmenter will cut the ptr Content even content not PacketAlignment
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    //Simulate buffer with encryption padding by trimming part of last packet
    m_chunk->trimBuffer(Padding(0, 160));
    //Duration based segmenter should accept buffer that is not packet aligned
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    //Duration should be the same as before
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(3000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_GT(segments.frontGop().size(), 2U);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    EXPECT_FALSE(segments.front().dataIsBulkLocalised);
}

TEST_F(SegmenterTest, obscuredPtsUsesDuration) {
    //If content is encrypted (or any other reason PTS isn't visible), use the duration whether
    //accurate or not to cut the segment up.
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    // Set bulk localised flag to prevent PTS parsing.
    m_downloadableSegment->setBulkLocalised(true);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(3000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_GT(segments.frontGop().size(), 2U);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    EXPECT_TRUE(segments.front().dataIsBulkLocalised);
}

TEST_F(SegmenterTest, obscuredPtsAndPaddedUsesDuration) {
    //If content is encrypted (or any other reason PTS isn't visible), use the duration whether
    //accurate or not to cut the segment up.
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    //Simulate buffer with encryption padding by trimming part of last packet
    m_chunk->trimBuffer(Padding(0, 160));
    // Set bulk localised flag to prevent PTS parsing.
    m_downloadableSegment->setBulkLocalised(true);
    m_chunk->parseSegment();
    //Duration based segmenter should accept buffer that is not packet aligned
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(3000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_GT(segments.frontGop().size(), 2U);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    EXPECT_TRUE(segments.front().dataIsBulkLocalised);
}

TEST_F(SegmenterTest, accurateDurationUsesDuration) {
    //If duration specified in playlist is accurate, use the duration to cut the segment up.
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::PrescribedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::PrescribedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(6000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
}

TEST_F(SegmenterTest, allDurationAccuracyTypesUsesDuration) {
    //unpaced deliverer always uses the duration based segmeneter
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::ObservedDuration);
    m_chunk->parseSegment();
    m_chunk->setChunkType(Chunk::ASSET_CHANGE);
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    createNewSegmentInstances();
    //go back to PTR source, this works because it is an asset change
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::EstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->setChunkType(Chunk::ASSET_CHANGE);
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
}

TEST_F(SegmenterTest, changeOfDurationAccuracyHasNoSegmenterReset) {
    //No segmenter reset because unpaced deliverer uses duration segmenter only
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::PrescribedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
}

TEST_F(SegmenterTest, reductionOfAccuracyDoesNotChoosePcr) {
    //A reduction in duration accuracy sticks with the duration segmenter
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::PrescribedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
}

TEST_F(SegmenterTest, firstInsertsTuningSegment) {
    //A chunk marked as first will generate a tuning segment
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::PrescribedDuration);
    m_downloadableSegment->setIsFirst();
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::PrescribedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(6000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::STREAM_RETUNE, segments.front().type);
    EXPECT_TRUE(!segments.front().pcr.isValid());
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
}

TEST_F(SegmenterTest, missingExtrapolatesFromDuration) {
    //First segment missing
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->invalidateSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(6000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(iso13818_1::PCR().fromMilliseconds(0), segments.front().pcr);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_EQ(iso13818_1::PCR().fromMilliseconds(6000), segments.back().pcr);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);

    //Mid-stream segment missing
    //First insert a valid one
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    //Duration should be the same as before
    EXPECT_EQ(6000, resultantDuration);
    //discard the last set of segments
    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    //Base pcr value is 6000 in milliseconds
    EXPECT_EQ(6000L, segments.front().pcr.toMilliseconds());
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    //duration accuracy is GuesstimatedDuraton thats how expected segment
    //duration set to 6s but actual data is not exactly 6s
    EXPECT_EQ(11800L, segments.back().pcr.toMilliseconds());
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    //now invalidate one
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->invalidateSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(6000, resultantDuration);
    //discard the last set of segments
    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    //Base pcr value is 6000 in milliseconds
    EXPECT_EQ(12000L, segments.front().pcr.toMilliseconds());
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_EQ(18000L, segments.back().pcr.toMilliseconds());
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    //Flip to duration driven after missing chunk (ooh, evil)
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::PrescribedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    //discard the last set of segments
    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(18200L, segments.front().pcr.toMilliseconds());
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_EQ(24000L, segments.back().pcr.toMilliseconds());
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::PrescribedDuration);
    m_chunk->invalidateSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    //discard the last set of segments
    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(24200L, segments.front().pcr.toMilliseconds());
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_EQ(30200L, segments.back().pcr.toMilliseconds());
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
}

TEST_F(SegmenterTest, IFrameSegmenterTest) {
    createNewSegmentInstances(true);
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_IFRAME, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(3000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);

    // We should have 7 segments:
    // START_OF_CHUNK, 4 NORMAL TS, RENDER_TRIGGER and END_OF_CHUNK.
    TsSegment::LIST::const_iterator seg = segments.begin();
    size_t segmentsSize = 0;
    // calculate the size because there is no size() method.
    while(seg != segments.end()) {
        segmentsSize++;
        ++seg;
    }
    seg = segments.begin();
    ASSERT_EQ(7U, segmentsSize);
    EXPECT_EQ(Segment::START_OF_CHUNK, seg->type);
    ++seg;
    EXPECT_EQ(Segment::NORMAL, seg->type);
    EXPECT_EQ(2000L, seg->pcr.toMilliseconds());
    ++seg;
    EXPECT_EQ(Segment::NORMAL, seg->type);
    EXPECT_EQ(2750L, seg->pcr.toMilliseconds());
    ++seg;
    EXPECT_EQ(Segment::NORMAL, seg->type);
    EXPECT_EQ(3500L, seg->pcr.toMilliseconds());
    ++seg;
    EXPECT_EQ(Segment::NORMAL, seg->type);
    EXPECT_EQ(4250L, seg->pcr.toMilliseconds());
    ++seg;
    EXPECT_EQ(Segment::RENDER_TRIGGER, seg->type);
    ++seg;
    EXPECT_EQ(Segment::END_OF_CHUNK, seg->type);
}

class TsSegmentParserManipulator : public TSSegmentParser {
public:
    TsSegmentParserManipulator(abr::ChunkSegmenter &segmenter, const unsigned char tableId) : TSSegmentParser(segmenter), 
        m_ecmTableIdManipulated(tableId) {
    }
    virtual unsigned char getEcmTableId() const {
        return m_ecmTableIdManipulated;
    }
    void parse(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry, ABR_CHUNK_INFO &segmentInfo, bool &isValid, bool isFirstSegment) {
        TSSegmentParser::parse(circularBufferEntry, segmentInfo, isValid, isFirstSegment);
        //There's no need to put real ECMs in, just mock up the data needed to satisfy the segmenter
        segmentInfo._ecmCount = 1;
        segmentInfo._ecms = new unsigned char*[1];
        segmentInfo._ecmLengths = new unsigned long[1];
        segmentInfo._ecms[0] = (unsigned char*)m_packet;
        segmentInfo._ecmLengths[0] = iso13818_1::TS_PACKET_SIZE;
    }
private:
    const unsigned char m_ecmTableIdManipulated;
    unsigned char m_packet[iso13818_1::TS_PACKET_SIZE];
};

class SegmenterDelayStartTest : public SegmenterTest {
public:
    void SetUp() {
        SegmenterTest::SetUp();
        m_segmenter.reset(new Segmenter(iso13818_1::PCR().fromMilliseconds(1000)));
        changePolarity(0);
    }
protected:
    void changePolarity(const unsigned char polarity) {
        m_parser.reset(new TsSegmentParserManipulator(*m_segmenter, polarity));
        createNewSegmentInstances();
    }
};

TEST_F(SegmenterDelayStartTest, checkBasicCapability) {
    changePolarity(0x80);
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    //As the content is encrypted from the outset, there is no ECM_SWITCH segment at the start
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(0x80, segments.front().getChunk()->getSegmentEcmTableId());

    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);

    changePolarity(0x81);
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::ECM_SWITCH, segments.front().type);
    EXPECT_EQ(0x81, segments.front().getChunk()->getSegmentEcmTableId());

    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);

    changePolarity(0x80);
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::ECM_SWITCH, segments.front().type);
    EXPECT_EQ(0x80, segments.front().getChunk()->getSegmentEcmTableId());
}

TEST_F(SegmenterDelayStartTest, checkClearTransitions) {
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    //As the content is encrypted from the outset, there is no ECM_SWITCH segment at the start
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(0, segments.front().getChunk()->getSegmentEcmTableId());

    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);

    changePolarity(0x81);
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::ECM_SWITCH, segments.front().type);
    EXPECT_EQ(0x81, segments.front().getChunk()->getSegmentEcmTableId());

    createNewSegmentInstances();
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);

    changePolarity(0x80);
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::ECM_SWITCH, segments.front().type);
    EXPECT_EQ(0x80, segments.front().getChunk()->getSegmentEcmTableId());

    changePolarity(0);
    m_downloadableSegment->setSegmentDurationMs(6000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();

    segments.clear();
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
}

class SegmenterLumpyTest : public SegmenterTest {
public:
    void SetUp() {
        LoadContent("../UnitTests/TestData/LumpyContent_0.ts");
   }
};

TEST_F(SegmenterLumpyTest, ptrContentUsesDurationSegmenter) {
    m_downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::GuesstimatedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(3000, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_GT(segments.frontGop().size(), 2U);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
    EXPECT_FALSE(segments.front().dataIsBulkLocalised);
}

TEST_F(SegmenterLumpyTest, lumpyContentUsesDurationSegmenter) {
    // First segment is slightly lumpy but we use UnpacedDeliverer, 
    // so we expect to use the duration segmenter.
    m_downloadableSegment->setSegmentDurationMs(9900, DownloadableSegment::PrescribedDuration);
    m_chunk->parseSegment();
    m_chunk->split();
    EXPECT_EQ(CUTTER_TYPE_DURATION, inspectCutterType());
    DurationMs resultantDuration = 0;
    EXPECT_EQ(DownloadableSegment::PrescribedDuration, m_downloadableSegment->getSegmentDurationMs(resultantDuration));
    EXPECT_EQ(9900, resultantDuration);

    TsSegment::LIST segments;
    m_segmenter->ingestSegments(m_chunk, m_chunk, segments);
    EXPECT_EQ(Segment::START_OF_CHUNK, segments.front().type);
    EXPECT_NE(0u, segments.front().tsLength);
    EXPECT_EQ(Segment::END_OF_CHUNK, segments.back().type);
    EXPECT_NE(0u, segments.back().tsLength);
    EXPECT_FALSE(segments.front().pacingIsDerivedFromPcr);
}

} // paced
} // deliverer
} //abr

