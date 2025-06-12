/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "Chunk.h"
#include "DownloadableSegment.h"
#include "TsSegment.h"
#include "AbrCommon.h"
#include "SubtitleSegmentParser.h"
#include "TrickModeConfiguration.h"
#include "ChunkSegmenter.h"
#include "TextParser.h"
#include "GtestHelper.h"
#include "SegmentDelivererTestFramework.h"

#include <string.h>

#include "AudioSegmentTest.h"

namespace abr {

struct SubSampleExpectation {
    unsigned short subSampleClearBytes;
    unsigned int subSampleEncryptedBytes;

    SubSampleExpectation(unsigned short _subSampleClearBytes, unsigned int _subSampleEncryptedBytes)
        : subSampleClearBytes(_subSampleClearBytes)
        , subSampleEncryptedBytes(_subSampleEncryptedBytes) {}
};

typedef porting::vector<SubSampleExpectation> CencExpectations;
typedef porting::vector<CencExpectations> AudioSegmentExpectations;

class AudioSegmentTestWithHandleAllPesCallback : public abr::deliverer::unpaced::DelivererCallbackStub {
public:
    AudioSegmentTestWithHandleAllPesCallback(AudioSegmentExpectations& audioSegmentExpectations)
        : m_audioSegmentExpectations(audioSegmentExpectations) {}

    void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
        if (m_audioSegmentExpectations.empty()) {
            EXPECT_TRUE(pes->_cenc == NULL);
            EXPECT_EQ(pes->_cencCount, 0U);
        }
        else {
            EXPECT_EQ(pes->_cencCount, m_audioSegmentExpectations.size());
            int totalSubSampleNumber = 0;
            for (size_t i = 0; i < m_audioSegmentExpectations.size(); ++i) {
                totalSubSampleNumber += pes->_cenc[i]._subsampleCount;
                EXPECT_EQ(pes->_cenc[i]._subsampleCount, m_audioSegmentExpectations[i].size());
                for (size_t j = 0; j < m_audioSegmentExpectations[i].size(); ++j) {
                    EXPECT_EQ(pes->_cenc[i].subsamples[j]._clearByteCount, m_audioSegmentExpectations[i][j].subSampleClearBytes);
                    EXPECT_EQ(pes->_cenc[i].subsamples[j]._encryptedByteCount, m_audioSegmentExpectations[i][j].subSampleEncryptedBytes);
                }
            }
            EXPECT_EQ(pes->_nalLengthCount, 0U);
            EXPECT_TRUE(pes->_nalLengths == NULL);
        }
    }

    void handleTick(const ABR_PTS_90_KHZ tick) {}
private:
    AudioSegmentExpectations m_audioSegmentExpectations;
};

porting::shared_ptr<GroupedSegmentListBase> AudioSegmentTest::loadAudioSegment(const char* initAudioSegmentFile, const char* audioSegmentFile) {
    porting::vector<char> data;
    if (!abr::test::importFragment(initAudioSegmentFile, data)) {
        return porting::shared_ptr<GroupedSegmentListBase>();
    }
    porting::shared_ptr<porting::vector<char> > initSeg(new (porting::vector<char>)(data));
    data.clear();

    // has default size in tfhd box, no size in trun, single entry in trun
    if (!abr::test::importFragment(audioSegmentFile, data)) {
        return porting::shared_ptr<GroupedSegmentListBase>();
    }

    //prepare data as a circularBufferEntry
    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = &data[0];
    cbe.buff_length = data.size();

    //prepare as a chunk
    SoftwarePCR pcr;
    IsoBmffAudioSegmentSplitter splitter(pcr);
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, splitter));
    ABR_CHUNK_INFO info;
    bool b = true;
    segParser->parse(cbe, info, b, b);
    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_AUDIO));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_AUDIO, Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000));

    splitter.generateSegments(*chunk);

    porting::shared_ptr<Chunk> previousChunkPointer;
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<abr::deliverer::unpaced::AudioSegment::LIST>(chunk, previousChunkPointer, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity());

    return chunkSegments;
}

TEST_F(AudioSegmentTest, testHandlePesWithCencWithoutEncryptedData) {

    porting::shared_ptr<GroupedSegmentListBase> chunkSegments = 
        loadAudioSegment("TestData/dash-isobmff/bbc_bunny_audio/IS.mp4", "TestData/dash-isobmff/bbc_bunny_audio/000017.m4s");
    ASSERT_TRUE(chunkSegments.get() != NULL);

    abr::deliverer::unpaced::AudioSegment::LIST &segments = *static_cast<abr::deliverer::unpaced::AudioSegment::LIST*>(chunkSegments.get());
    abr::deliverer::unpaced::AudioSegment::LIST::const_iterator seg = segments.begin();

    AudioSegmentExpectations audioSegmentExpectations;

    AudioSegmentTestWithHandleAllPesCallback callback1(audioSegmentExpectations);
    seg->deliverSegment(callback1);
    ++seg;

    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(419, 0));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(378, 0));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(379, 0));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(385, 0));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(406, 0));
        audioSegmentExpectations.push_back(cencExpectations);
    }

    AudioSegmentTestWithHandleAllPesCallback callback2(audioSegmentExpectations);
    seg->deliverSegment(callback2);
}

TEST_F(AudioSegmentTest, testHandlePesWithCencAndEncryptedData) {

    porting::shared_ptr<GroupedSegmentListBase> chunkSegments = 
        loadAudioSegment("TestData/dash-isobmff/CENC/encrypted_audio_init.uva", "TestData/dash-isobmff/CENC/encrypted_audio_0.uva");
    ASSERT_TRUE(chunkSegments.get() != NULL);

    abr::deliverer::unpaced::AudioSegment::LIST &segments = *static_cast<abr::deliverer::unpaced::AudioSegment::LIST*>(chunkSegments.get());
    // all of the normal segments should include cenc data
    for (abr::deliverer::unpaced::AudioSegment::LIST::const_iterator s = segments.begin(); s != segments.end(); ++s) {
        if (s->type == abr::deliverer::unpaced::AudioSegment::NORMAL) {
            EXPECT_FALSE(s->m_cenc.empty());
        }
    }
    
    abr::deliverer::unpaced::AudioSegment::LIST::const_iterator seg = segments.begin();

    AudioSegmentExpectations audioSegmentExpectations;

    AudioSegmentTestWithHandleAllPesCallback callback1(audioSegmentExpectations);
    seg->deliverSegment(callback1);
    ++seg;

    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(0, 10));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(0, 283));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(0, 466));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(0, 295));
        audioSegmentExpectations.push_back(cencExpectations);
    }
    {
        CencExpectations cencExpectations;
        cencExpectations.push_back(SubSampleExpectation(7, 0));
        cencExpectations.push_back(SubSampleExpectation(0, 267));
        audioSegmentExpectations.push_back(cencExpectations);
    }

    AudioSegmentTestWithHandleAllPesCallback callback2(audioSegmentExpectations);
    seg->deliverSegment(callback2);
}

}   // namespace abr

