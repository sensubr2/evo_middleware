/*
 * Copyright (c) 2013: Cisco Systems Ltd
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "ChunkTsDemuxTest.h"
#include "DownloadableSegment.h"
#include "Segment.h"
#include "TSSegmentParser.h"

#include <fstream>

namespace abr {

namespace deliverer {

namespace demux {

ChunkTsDemuxTest::ChunkTsDemuxTest() : m_circularBuf () {
    FillCircularBuffer(18800);
}


void ChunkTsDemuxTest::FillCircularBuffer(int buf_len) {
    delete [] m_circularBuf.p_buff;
    m_circularBuf.p_buff = NULL;
    m_circularBuf.buff_length = 0;
    delete [] m_circularBuf.p_buff_aux;
    m_circularBuf.p_buff_aux = NULL;
    m_circularBuf.buff_aux_length = 0;

    std::ifstream ifs;
    ifs.open("00000000.ts", std::ios::binary);
    ASSERT_TRUE(ifs.is_open()) << " need file input to populate test data";

    if(ifs.is_open()){

        ifs.seekg(0, std::ios::end);
        const int size = static_cast<int>(ifs.tellg());
        static const int expectedSize = 804828;
        ASSERT_EQ(size, expectedSize) << " this is not the file we were looking for";
        std::filebuf *fileBuf = ifs.rdbuf();
        ifs.seekg(0, std::ios::beg);

        int bufferLen = buf_len > 0 ? buf_len : size;
        int auxLen = buf_len > 0 ? size - buf_len : 0;

        char *c1 = new char[bufferLen];
        char *c2 = new char[auxLen];

        fileBuf->sgetn(c1, bufferLen);
        if (auxLen) {
            fileBuf->pubseekpos(bufferLen);
            fileBuf->sgetn(c2, auxLen);
        }
        m_circularBuf.p_buff = c1;
        m_circularBuf.buff_length = bufferLen;
        m_circularBuf.p_buff_aux = c2;
        m_circularBuf.buff_aux_length = auxLen;
        m_circularBuf.user_data = 0;
    }
}

void ChunkTsDemuxTest::selectStreams(abr::TSSegmentParser *parser) {
    porting::vector<ABR_STREAM_DETAIL> streams(parser->getMultipleStreamContext()->getDetails());
    bool gotVid = false;
    bool gotAud = false;
    for (porting::vector<ABR_STREAM_DETAIL>::iterator i = streams.begin(); i != streams.end(); i++){
        if (i->_type == ABR_STREAM_VIDEO && !gotVid) {
            i->_isSelected = true;
            gotVid = true;
        } else if (i->_type == ABR_STREAM_AUDIO && !gotAud) {
            i->_isSelected = true;
            gotAud = true;
        }
    }
    parser->getMultipleStreamContext()->setDetails(streams);
}

struct myPreprocessorCallback : PreprocessorCallback {
    myPreprocessorCallback() : m_refreshStreamsWasCalled(false) { };

    int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) {
        return 0;
    }

    int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                            const unsigned char *const sourceData,
                            unsigned char *const intermediateBuffer,
                            unsigned char *const destinationBuffer,
                            const unsigned long dataLength,
                            ABR_PREPROCESS_RESULT *const result) {
        return 0;
    }

    void handleKeyUriChange(const char *const keyUri) {
    }

    void handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
    }

    void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
        int videoIndex = -1;
        int audioIndex = -1;

        for (int i = 0; i < noOfStreams; ++i) {
            if (streams[i]._type == ABR_STREAM_VIDEO) {
                videoIndex = i;
            } else if (streams[i]._type == ABR_STREAM_AUDIO) {
                audioIndex = i;
            }
        }
        if (videoIndex > -1) {
            streams[videoIndex]._isSelected = USE_STREAM;
        }
        if (audioIndex > -1) {
            streams[audioIndex]._isSelected = USE_STREAM;
        }
        m_refreshStreamsWasCalled = true;
    }

    bool getRefreshStreamsWasCalled() {
        return m_refreshStreamsWasCalled;
    }

private:
    bool m_refreshStreamsWasCalled;
};

// Exercise functions update() and generateSegments() using CHUNK_AU_DEMUX.
// Check what PIDs were set, how how many segments were generated, and that a START_OF_CHUNK is present (downloadable segment is FIRST).
TEST_F(ChunkTsDemuxTest, updateAndGenerateSegmentsAUTest) {

    ChunkTsDemux demux(iso13818_1::PCR(0));

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/1000/0.ts");
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        0,
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>()));

    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    abr_uint16_t audioPidCorrect = 2068;
    abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPid, audioPidCorrect);
    EXPECT_EQ(videoPid, videoPidCorrect);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk, previousChunk);
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    int countStartOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
        if (i->type == paced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
    }
    EXPECT_EQ(countAll, 209); // as long as we are using 00000000.ts
    EXPECT_EQ(countStartOfChunk, 1);
}


// Exercise functions update() and generateSegments() using CHUNK_PES_DEMUX.
// Check what PIDs were set, how how many segments were generated, and that a START_OF_CHUNK is present (downloadable segment is FIRST).
TEST_F(ChunkTsDemuxTest, updateAndGenerateSegmentsPESTest) {

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/1000/0.ts");
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        0,
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>()));

    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    abr_uint16_t audioPidCorrect = 2068;
    abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPid, audioPidCorrect);
    EXPECT_EQ(videoPid, videoPidCorrect);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk, previousChunk);
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    int countStartOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
        if (i->type == paced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
    }
    EXPECT_EQ(countAll, 209); // as long as we are using 00000000.ts
    EXPECT_EQ(countStartOfChunk, 1);
}


// Ingest segments using CHUNK_AU_DEMUX.
// Check that we get the right segments back - check the number of segments and that an END_OF_STREAM is present (downloadable segment is LAST).
TEST_F(ChunkTsDemuxTest, ingestSegmentsAUTest) {

    ChunkTsDemux demux(iso13818_1::PCR(0));

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/1000/0.ts");
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        0,
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>()));

    downloadableSegment->setIsLast();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));

    chunk->split();
    //Confirm that the demux was configured with the correct PIDs
    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    abr_uint16_t audioPidCorrect = 2068;
    abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPid, audioPidCorrect);
    EXPECT_EQ(videoPid, videoPidCorrect);

    AccessUnitSegment::LIST outputSegments;
    demux.ingestSegments(chunk, previousChunk, outputSegments);

    int countAll = 0;
    int countEndOfStream = 0;
    for (AccessUnitSegment::LIST::iterator i = outputSegments.begin(); i != outputSegments.end(); ++i) {
        countAll++;
        if (i->type == paced::Segment::END_OF_STREAM) {
            countEndOfStream++;
        }
    }
    EXPECT_EQ(countAll, 209); // as long as we are using 00000000.ts
    EXPECT_EQ(countEndOfStream, 1);
}


// Ingest segments using CHUNK_PES_DEMUX.
// Check that we get the right segments back - check the number of segments and that an END_OF_STREAM is present (downloadable segment is LAST).
TEST_F(ChunkTsDemuxTest, ingestSegmentsPESTest) {

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/1000/0.ts");
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        0,
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>()));

    downloadableSegment->setIsLast();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    abr_uint16_t audioPidCorrect = 2068;
    abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPid, audioPidCorrect);
    EXPECT_EQ(videoPid, videoPidCorrect);

    AccessUnitSegment::LIST outputSegments;
    demux.ingestSegments(chunk, previousChunk, outputSegments);

    int countAll = 0;
    int countEndOfStream = 0;
    for (AccessUnitSegment::LIST::iterator i = outputSegments.begin(); i != outputSegments.end(); ++i) {
        countAll++;
        if (i->type == paced::Segment::END_OF_STREAM) {
            countEndOfStream++;
        }
    }
    EXPECT_EQ(countAll, 209); // as long as we are using 00000000.ts
    EXPECT_EQ(countEndOfStream, 1);
}

}
}
}
