/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ChunkTest.h"
#include "TSSegmentParser.h"
#include "IsoBmffSegmentParser.h"
#include "AsyncCallbackHelper.h"
#include <fstream>

namespace abr {

    void loadFile(std::string path, ABR_CIRCULAR_BUFFER_ENTRY& entry) {
        std::ifstream inFile;
        inFile.open(path.c_str(), std::ios::binary);
        EXPECT_TRUE(inFile.good());
        if (inFile.good()) {
            inFile.seekg(0, std::ios::end);
            int length = static_cast<int>(inFile.tellg());
            inFile.seekg(0, std::ios::beg);

            iso13818_1::PCR invalidPcr;
            entry.buff_aux_length = 0;
            entry.buff_length = length;
            entry.p_buff = reinterpret_cast<char*>(malloc(length));
            entry.p_buff_aux = 0;
            inFile.read(entry.p_buff, length);
        }
        else {
            LOG_ASSERT_ALWAYS("Could not load test file");
        }
        inFile.close();
    }


TEST_F(ChunkTest, checkForSyncByte) {

    porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 10, 10));
    ByteRangeUri uri;
    ABR_CIRCULAR_BUFFER_ENTRY entry;
    ChunkSegmenter* segmenter(new NullChunkSegmenter());
    porting::shared_ptr<SegmentParserBase> tsSegParser(new TSSegmentParser(*segmenter));
    loadFile("TestData/dash-isobmff/Transformers_750-Init.mp4", entry);
    porting::shared_ptr<porting::vector<char> > initSeg(new porting::vector<char>);
    initSeg->assign(entry.p_buff, entry.p_buff + entry.buff_length);
    porting::shared_ptr<SegmentParserBase> isoSegParser(new IsoBmffSegmentParser(initSeg, *segmenter));

    crypt::InitializationVector iv;
    porting::shared_ptr<crypt::DecryptionKey> decKey(new crypt::DecryptionKey(crypt::ENCRYPTION_METHOD_NONE, Uri(), iv));
    porting::string s("str");
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(segmentCounter, uri, s, 0, s, 1000000, tsSegParser, decKey, ABR_STREAM_VIDEO));
    
    loadFile("TestData/1000/00000000.ts", entry);

    Chunk chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_START, Chunk::REQUIRES_PACING, entry, NULL, 0, 1000000);

    // Check TS
    EXPECT_TRUE(chunk.containsSegmentData());
    EXPECT_FALSE(chunk.isIsoBmffSegment());
    EXPECT_EQ(0u, chunk.getCircularBufferWrapBytes());
    EXPECT_TRUE(chunk.tsDataContainsSyncByte(chunk.getChunkBuffer()));
    ScatterCursor sc(ScatterCursor::makeCursor(chunk.getChunkBuffer()));
    EXPECT_TRUE(chunk.tsDataContainsSyncByte(sc));

    // Check ISO-BMFF
    loadFile("TestData/dash-isobmff/Transformers_750_1.mp4", entry);
    downloadableSegment.reset(new DownloadableSegment(segmentCounter, uri, s, 0, s, 1000000, isoSegParser, decKey, ABR_STREAM_VIDEO));
    Chunk isoChunk(downloadableSegment, Chunk::SEGMENT_VIDEO_START, Chunk::REQUIRES_PACING, entry, NULL, 0, 1000000);
    EXPECT_TRUE(isoChunk.containsSegmentData());
    EXPECT_TRUE(isoChunk.isIsoBmffSegment());
    EXPECT_FALSE(isoChunk.isoDataIsEncrypted());
}

}
