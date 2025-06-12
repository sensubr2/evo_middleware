/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ChunkTsDemuxTest.h"
#include "DownloadableSegment.h"
#include "Segment.h"
#include "TSSegmentParser.h"
#include "SegmentDelivererTestFramework.h"
#include "AccessUnitDispatcher.h"
#include "UnitTestCommon.h"
#include "TsSegment.h"
#include <fstream>

namespace abr {

namespace deliverer {

namespace demux {

ChunkTsDemuxTest::ChunkTsDemuxTest() : m_circularBuf () {
    FillCircularBuffer(18800);
}

ChunkTsDemuxTest::~ChunkTsDemuxTest() {
    delete [] m_circularBuf.p_buff;
    m_circularBuf.p_buff = NULL;
    m_circularBuf.buff_length = 0;
    delete [] m_circularBuf.p_buff_aux;
    m_circularBuf.p_buff_aux = NULL;
    m_circularBuf.buff_aux_length = 0;
}

void ChunkTsDemuxTest::FillCircularBuffer(int buf_len) {
    delete [] m_circularBuf.p_buff;
    m_circularBuf.p_buff = NULL;
    m_circularBuf.buff_length = 0;
    delete [] m_circularBuf.p_buff_aux;
    m_circularBuf.p_buff_aux = NULL;
    m_circularBuf.buff_aux_length = 0;

    std::ifstream ifs;
    ifs.open("TestData/00000000.ts", std::ios::binary);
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
    porting::vector<ABR_STREAM_DETAIL> streams(parser->getDetails());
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
    parser->setDetails(streams);
}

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
    inFile.close();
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

    void handleAssetDetailChange(ABR_ASSET_INFO assetInfo) {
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
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    const abr_uint16_t audioPidCorrect = 2068;
    const abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk, previousChunk);
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    int countStartOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
        if (i->type == unpaced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
    }
    EXPECT_EQ(209, countAll); // as long as we are using 00000000.ts
    EXPECT_EQ(1, countStartOfChunk);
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
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    const abr_uint16_t audioPidCorrect = 2068;
    const abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk, previousChunk);
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    int countStartOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
        if (i->type == unpaced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
    }
    EXPECT_EQ(209, countAll); // as long as we are using 00000000.ts
    EXPECT_EQ(1, countStartOfChunk);
}


// Ingest segments using CHUNK_AU_DEMUX.
// Check that we get the right segments back - check the number of segments and that an END_OF_CHUNK is present (downloadable segment is LAST).
TEST_F(ChunkTsDemuxTest, ingestSegmentsAUTest) {

    ChunkTsDemux demux(iso13818_1::PCR(0));

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/1000/0.ts");
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    downloadableSegment->setIsLast();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));

    chunk->split();
    //Confirm that the demux was configured with the correct PIDs
    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    const abr_uint16_t audioPidCorrect = 2068;
    const abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    AccessUnitSegment::LIST outputSegments;
    demux.ingestSegments(chunk, previousChunk, outputSegments);

    int countAll = 0;
    int countEndOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = outputSegments.begin(); i != outputSegments.end(); ++i) {
        countAll++;
        if (i->type == unpaced::Segment::END_OF_CHUNK) {
            countEndOfChunk++;
        }
    }
    EXPECT_EQ(209, countAll); // as long as we are using 00000000.ts
    EXPECT_EQ(1, countEndOfChunk);
}


// Ingest segments using CHUNK_PES_DEMUX.
// Check that we get the right segments back - check the number of segments and that an END_OF_CHUNK is present (downloadable segment is LAST).
TEST_F(ChunkTsDemuxTest, ingestSegmentsPESTest) {

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/1000/0.ts");
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    downloadableSegment->setIsLast();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, this->m_circularBuf, NULL, 0, 1000000));

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    // as long as we are using 00000000.ts
    const abr_uint16_t audioPidCorrect = 2068;
    const abr_uint16_t videoPidCorrect = 2064;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    AccessUnitSegment::LIST outputSegments;
    demux.ingestSegments(chunk, previousChunk, outputSegments);

    int countAll = 0;
    int countEndOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = outputSegments.begin(); i != outputSegments.end(); ++i) {
        countAll++;
        if (i->type == unpaced::Segment::END_OF_CHUNK) {
            countEndOfChunk++;
        }
    }
    EXPECT_EQ(209, countAll); // as long as we are using 00000000.ts
    EXPECT_EQ(1, countEndOfChunk);
}

porting::shared_ptr<Chunk> getThunkIsoChunk() {
    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);
    porting::shared_ptr<porting::vector<char> > initSeg;
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, demux));
    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING));
    return chunk;
}

TEST_F(ChunkTsDemuxTest, testCencStructure) {

    const unsigned char keyId[16] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
    const unsigned char iv[16] = { 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };

    iso14496_12::SampleEntry sampleEntry;
    sampleEntry.m_flags = 1;

    sampleEntry.keyId.insert(sampleEntry.keyId.begin(), keyId, keyId + sizeof(keyId));

    sampleEntry.ivSize = 16;
    sampleEntry.sencSample.m_initializationVector.insert(sampleEntry.sencSample.m_initializationVector.begin(), iv, iv + sizeof(iv));

    iso23001_7::SencSubSampleEntry subSample1, subSample2;
    subSample1._bytesOfClearData = 1;
    subSample1._bytesOfEncryptedData = 10;
    subSample2._bytesOfClearData = 2;
    subSample2._bytesOfEncryptedData = 20;

    sampleEntry.sencSample._entries.push_back(subSample1);
    sampleEntry.sencSample._entries.push_back(subSample2);
    sampleEntry.sencSample.m_sampleSize = 2;

    sampleEntry.m_encryptedByteBlocks = 100;
    sampleEntry.m_skipByteBlocks = 5;

//    ChunkTsDemux demux(iso13818_1::PCR(0));
    iso23001_7::CENC cenc = *(sampleEntry.sampleToCenc());

    EXPECT_EQ(0x01, cenc._flags);
    EXPECT_EQ(0, memcmp(cenc._keyId._data, &keyId[0], sizeof(keyId)));
    EXPECT_EQ(16, cenc._ivSize);
    EXPECT_EQ(0, memcmp(&cenc._iv[0], &iv[0], sizeof(iv)));
    EXPECT_EQ(2u, cenc.subSamples.size());
    porting::list<iso23001_7::CENC::SubSample>::iterator it = cenc.subSamples.begin();
    EXPECT_EQ(1, it->_clearByteCount);
    EXPECT_EQ(10u, it->_encryptedByteCount);
    it++;
    EXPECT_EQ(2, it->_clearByteCount);
    EXPECT_EQ(20u, it->_encryptedByteCount);
    EXPECT_EQ(100, cenc._encryptedBlockCount);
    EXPECT_EQ(5, cenc._skipBlockCount);
    EXPECT_EQ(100, cenc._encryptedBlockCount);

    // Now check handleAllPes callback
    class DelivererWithHandleAllPesCallback : public unpaced:: DelivererCallbackStub {
    public:
        DelivererWithHandleAllPesCallback(const unsigned char* keyId, const unsigned char* iv)
            : m_keyId(keyId)
            , m_iv(iv) {}

        void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
            EXPECT_EQ(1u, pes->_cencCount);
            EXPECT_EQ(0x01, pes->_cenc->_flags);
            EXPECT_EQ(0, memcmp(pes->_cenc->_keyId, m_keyId, 16));
            EXPECT_EQ(16, pes->_cenc->_ivSize);
            EXPECT_EQ(0, memcmp(pes->_cenc->_iv, m_iv, 16));
            EXPECT_EQ(2, pes->_cenc->_subsampleCount);
            EXPECT_EQ(2u, pes->_nalLengthCount);
            EXPECT_EQ(1, pes->_cenc->subsamples[0]._clearByteCount);
            EXPECT_EQ(10u, pes->_cenc->subsamples[0]._encryptedByteCount);
            EXPECT_EQ(11u,pes->_nalLengths[0]._nalLength);
            EXPECT_EQ(2u, pes->_cenc->subsamples[1]._clearByteCount);
            EXPECT_EQ(20u, pes->_cenc->subsamples[1]._encryptedByteCount);
            EXPECT_EQ(22u, pes->_nalLengths[1]._nalLength);
            EXPECT_EQ(100, pes->_cenc->_encryptedBlockCount);
            EXPECT_EQ(5, pes->_cenc->_skipBlockCount);
            EXPECT_EQ(100, pes->_cenc->_encryptedBlockCount);
        }

        void handleTick(const ABR_PTS_90_KHZ tick) {}

        const unsigned char* m_keyId;
        const unsigned char* m_iv;
    };

    DelivererWithHandleAllPesCallback callback(&keyId[0], &iv[0]);
    AccessUnitDispatcher dispatcher((DelivererCallback&)callback);
    iso13818_1::PCR now(0);
    AccessUnitSegment s(now);
    porting::shared_ptr<Chunk> chunk = getThunkIsoChunk();
    s.setChunk(chunk);
    unsigned char dummy[6] = { 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
    ABR_DATA_PARTICLE dummyData;
    dummyData._data = &dummy[0];
    dummyData._dataLength = 6;

    iso13818_1::PES pes;
    pes.m_data.push_back(dummyData);
    pes.m_cenc.reset(new iso23001_7::CENC(cenc));
    s.m_demuxed->m_pes.push_back(pes);

    abr_uint16_t videoPid = 0;
    abr_uint16_t audioPid = 0;
    ABR_TRICK_MODE_TYPE trickModeType = ABR_TRICK_MODE_TYPE_NONE;
    dispatcher.deliverSegment(s, videoPid, audioPid, trickModeType);
}

typedef struct _SubSampleExpectation {
    unsigned short m_subSampleClearBytes;
    unsigned int m_subSampleEncryptedBytes;

    _SubSampleExpectation(unsigned short subSampleClearBytes, unsigned int subSampleEncryptedBytes)
        : m_subSampleClearBytes(subSampleClearBytes)
        , m_subSampleEncryptedBytes(subSampleEncryptedBytes) {}
} SubSampleExpectation;

typedef struct _NalLengthExpectation {
    unsigned int m_nalLength;
    uint8_t m_nalType;

    _NalLengthExpectation(unsigned int nalLength, uint8_t nalType)
        : m_nalLength(nalLength)
        , m_nalType(nalType) {}
} NalLengthExpectation;

typedef porting::vector<SubSampleExpectation> SubSampleExpectations;
typedef porting::vector<NalLengthExpectation> NalLengthExpectations;

// Check handleAllPes callback
class DelivererWithHandleAllPesCallback : public unpaced::DelivererCallbackStub {
public:
    DelivererWithHandleAllPesCallback(bool verbose, porting::vector<SubSampleExpectations>& sampleExpectations, porting::vector<NalLengthExpectations>& nalLengthExpectations)
        : m_verbose(verbose)
        , m_sampleExpectations(sampleExpectations)
        , m_nalLengthExpectations(nalLengthExpectations)
    {
        if (m_verbose) {
            LOG_MESSAGE("Expectations for sample " + porting::lexical_cast<porting::string>(m_sampleExpectations.size()));
            LOG_MESSAGE("Expectations for nal " + porting::lexical_cast<porting::string>(m_nalLengthExpectations.size()));
        }
    }

    DelivererWithHandleAllPesCallback(bool verbose, unsigned int videoPid, unsigned int audioPid)
        : m_verbose(verbose)
        , m_sampleExpectations(m_emptySampleExpectations)
        , m_nalLengthExpectations(m_emptyNalLengthExpectations)
        , m_videoPid(videoPid)
        , m_audioPid(audioPid)
    {
        if (m_verbose) {
            LOG_MESSAGE("Simple checker with empty sample or NAL length expectations.");
            LOG_MESSAGE("Pids set to: video = " + porting::lexical_cast<porting::string>(m_videoPid) + ", audio = " + porting::lexical_cast<porting::string>(m_audioPid));
        }
    }

    void handleAllPes(const ABR_PES* const pes, const unsigned int streamFlags) {
        if (m_verbose) {
            LOG_MESSAGE("Got pes (stream = " + porting::lexical_cast<porting::string>(pes->_id) + ") " + porting::lexical_cast<porting::string>(m_handlePesCount));
            LOG_MESSAGE("Pes cenc count = " + porting::lexical_cast<porting::string>(pes->_cencCount));
            for (unsigned long i = 0; i < pes->_cencCount; ++i) {
                LOG_MESSAGE("[" + porting::lexical_cast<porting::string>(i) + "] subsample count = " + porting::lexical_cast<porting::string>(pes->_cenc[i]._subsampleCount));
                for (int j = 0; j < pes->_cenc[i]._subsampleCount; ++j) {
                    LOG_MESSAGE("  [" + porting::lexical_cast<porting::string>(j) + "] clear = " + porting::lexical_cast<porting::string>(pes->_cenc[i].subsamples[j]._clearByteCount)
                        + ", enc = " + porting::lexical_cast<porting::string>(pes->_cenc[i].subsamples[j]._encryptedByteCount));
                }
            }
            LOG_MESSAGE("nal count = " + porting::lexical_cast<porting::string>(pes->_nalLengthCount));
            for (unsigned long i = 0; i < pes->_nalLengthCount; ++i) {
                LOG_MESSAGE(" [" + porting::lexical_cast<porting::string>(i) + "] nal len = " + porting::lexical_cast<porting::string>(pes->_nalLengths[i]._nalLength)
                    + ", type = " + porting::lexical_cast<porting::string>((int)(pes->_nalLengths[i]._nalType)));
            }
        }
        if (m_handlePesCount < m_sampleExpectations.size()) {
            if (m_verbose) {
                LOG_MESSAGE("Checking expectations for pes " + porting::lexical_cast<porting::string>(m_handlePesCount));
            }
            if (m_sampleExpectations[m_handlePesCount].size() == 0) {
                EXPECT_TRUE(pes->_cenc == NULL);
                EXPECT_EQ(0u, pes->_cencCount);
            } else {
                EXPECT_EQ(1u, pes->_cencCount);
                EXPECT_EQ(m_sampleExpectations[m_handlePesCount].size(), pes->_cenc->_subsampleCount);
                for (size_t i = 0; i < m_sampleExpectations[m_handlePesCount].size(); ++i) {
                    EXPECT_EQ(m_sampleExpectations[m_handlePesCount][i].m_subSampleClearBytes, pes->_cenc->subsamples[i]._clearByteCount);
                    EXPECT_EQ(m_sampleExpectations[m_handlePesCount][i].m_subSampleEncryptedBytes, pes->_cenc->subsamples[i]._encryptedByteCount);
                }

                EXPECT_EQ(m_nalLengthExpectations[m_handlePesCount].size(), pes->_nalLengthCount);
                for (size_t i = 0; i < m_nalLengthExpectations[m_handlePesCount].size(); ++i) {
                    EXPECT_EQ(m_nalLengthExpectations[m_handlePesCount][i].m_nalLength, pes->_nalLengths[i]._nalLength);
                    EXPECT_EQ(m_nalLengthExpectations[m_handlePesCount][i].m_nalType, pes->_nalLengths[i]._nalType);
                }
            }
        } else {
            if (m_verbose) {
                LOG_WARNING("Too many pes for test " + porting::lexical_cast<porting::string>(m_handlePesCount)
                            + " for " + porting::lexical_cast<porting::string>(m_sampleExpectations.size()) + " expectations.");
            }
        }

        if (pes->_cencCount > 0) {
            m_pesWithCencCount++;
        }

        if (pes->_id == m_videoPid) {
            m_handlePesCountVideo++;
            if (pes->_cencCount > 0) {
                m_pesWithCencCountVideo++;
            }
            //Store Video PES' PTS delivery order
            m_videoPtsOrder.push_back(pes->_pts);
        }

        if (pes->_id == m_audioPid) {
            m_handlePesCountAudio++;
            if (pes->_cencCount > 0) {
                m_pesWithCencCountAudio++;
            }
            //Store Audio PES' PTS delivery order
            m_audioPtsOrder.push_back(pes->_pts);
        }

        m_handlePesCount++;
    }

    void handleTick(const ABR_PTS_90_KHZ tick) {}
    unsigned int getPesCount() { return m_handlePesCount; }
    unsigned int getPesWithCencCount() { return m_pesWithCencCount; }
    unsigned int getPesCountAudio() { return m_handlePesCountAudio; }
    unsigned int getPesWithCencCountAudio() { return m_pesWithCencCountAudio; }
    unsigned int getPesCountVideo() { return m_handlePesCountVideo; }
    unsigned int getPesWithCencCountVideo() { return m_pesWithCencCountVideo; }
    void getPtsOrder(unsigned int pid,porting::vector<abr_uint64_t>& ptsOrder) {
        if(pid == m_audioPid) {
            ptsOrder = m_audioPtsOrder;
        }
        else if(pid == m_videoPid) {
            ptsOrder = m_videoPtsOrder;
        }
        else {
            LOG_ERROR("Invalid PID" );
        }
    }
private:
    Primitive<bool, false> m_verbose;
    porting::vector<SubSampleExpectations> m_emptySampleExpectations;
    porting::vector<NalLengthExpectations> m_emptyNalLengthExpectations;
    porting::vector<SubSampleExpectations>& m_sampleExpectations;
    porting::vector<NalLengthExpectations>& m_nalLengthExpectations;

    Primitive<unsigned int, 0> m_handlePesCount;
    Primitive<unsigned int, 0> m_pesWithCencCount;
    Primitive<unsigned int, 0> m_handlePesCountAudio;
    Primitive<unsigned int, 0> m_pesWithCencCountAudio;
    Primitive<unsigned int, 0> m_handlePesCountVideo;
    Primitive<unsigned int, 0> m_pesWithCencCountVideo;
    Primitive<unsigned int, 8192> m_videoPid;
    Primitive<unsigned int, 8192> m_audioPid;
    porting::vector<abr_uint64_t> m_audioPtsOrder;
    porting::vector<abr_uint64_t> m_videoPtsOrder;
};

TEST_F(ChunkTsDemuxTest, testCencSubSamplesAndNalLengths) {

    porting::vector<char> data;
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<char> > initSeg(new (porting::vector<char>)(data));
    data.clear();

    // has default size in tfhd box, no size in trun, single entry in trun
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", data)) << "Failed to load  file";

    //prepare data as a circularBufferEntry
    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = &data[0];
    cbe.buff_length = data.size();

    //prepare as a chunk
    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, demux));
    ABR_CHUNK_INFO info = { 0 };
    info._streamType = ABR_STREAM_VIDEO;
    bool b = true;
    segParser->parse(cbe, info, b, b);
    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000));

    demux.generateSegments(*chunk);

    porting::shared_ptr<Chunk> previousChunkPointer;
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<abr::deliverer::unpaced::TsSegment::LIST>(chunk, previousChunkPointer, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity());

    EXPECT_TRUE(chunkSegments.get() != NULL);
    abr::deliverer::demux::AccessUnitSegment::LIST &segments = *static_cast<abr::deliverer::demux::AccessUnitSegment::LIST*>(chunkSegments.get());
    abr::deliverer::demux::AccessUnitSegment::LIST::const_iterator seg = segments.begin();

    // Expectations for first sample
    porting::vector<SubSampleExpectations> sampleExpectations;
    porting::vector<NalLengthExpectations> totalNalLengthExpectations;
    SubSampleExpectations subSampleExpectations1;
    sampleExpectations.push_back(subSampleExpectations1);  // add an empty vector of subSamples for first sample
    NalLengthExpectations nalLengthExpectations1;
    totalNalLengthExpectations.push_back(nalLengthExpectations1);

    // Expectations for second sample
    SubSampleExpectations subSampleExpectations2;
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(52U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(5U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(72U, 0U));
    sampleExpectations.push_back(subSampleExpectations2);  // add a vector of 6 subSamples for second sample

    NalLengthExpectations nalLengthExpectations2;
    nalLengthExpectations2.push_back(NalLengthExpectation(56U, 7));
    nalLengthExpectations2.push_back(NalLengthExpectation(9U, 8));
    nalLengthExpectations2.push_back(NalLengthExpectation(76U, 5));
    totalNalLengthExpectations.push_back(nalLengthExpectations2);

    // Expectations for third sample
    SubSampleExpectations subSampleExpectations3;
    subSampleExpectations3.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations3.push_back(SubSampleExpectation(16U, 0U));
    sampleExpectations.push_back(subSampleExpectations3);  // add a vector of 2 subSamples for third sample

    NalLengthExpectations nalLengthExpectations3;
    nalLengthExpectations3.push_back(NalLengthExpectation(20U, 1));
    totalNalLengthExpectations.push_back(nalLengthExpectations3);

    // Expectations for fourth sample
    SubSampleExpectations subSampleExpectations4;
    subSampleExpectations4.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations4.push_back(SubSampleExpectation(13U, 0U));
    sampleExpectations.push_back(subSampleExpectations4);  // add a vector of 2 subSamples for fourth sample

    NalLengthExpectations nalLengthExpectations4;
    nalLengthExpectations4.push_back(NalLengthExpectation(17U, 1));
    totalNalLengthExpectations.push_back(nalLengthExpectations4);

    // Create callback
    const bool verbose = false;
    DelivererWithHandleAllPesCallback callback(verbose, sampleExpectations, totalNalLengthExpectations);
    AccessUnitDispatcher dispatcher(callback);
    abr_uint16_t videoPid = 0, audioPid = 0;
    ABR_TRICK_MODE_TYPE trickModeType = ABR_TRICK_MODE_TYPE_NONE;;
    dispatcher.deliverSegment(*seg, videoPid, audioPid, trickModeType);

}



TEST_F(ChunkTsDemuxTest, testH265CencSubSamplesAndNalLengths) {

    porting::vector<char> data;
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/enc_h265_init.mp4", data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<char> > initSeg(new (porting::vector<char>)(data));
    data.clear();

    // has default size in tfhd box, no size in trun, single entry in trun
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/enc_h265_0.m4f", data)) << "Failed to load  file";

    //prepare data as a circularBufferEntry
    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = &data[0];
    cbe.buff_length = data.size();

    //prepare as a chunk
    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, demux));
    ABR_CHUNK_INFO info = {0};
    info._streamType = ABR_STREAM_VIDEO;
    bool b = true;
    segParser->parse(cbe, info, b, b);
    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000));

    demux.generateSegments(*chunk);

    porting::shared_ptr<Chunk> previousChunkPointer;
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<abr::deliverer::unpaced::TsSegment::LIST>(chunk, previousChunkPointer, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity());

    EXPECT_TRUE(chunkSegments.get() != NULL);
    abr::deliverer::demux::AccessUnitSegment::LIST& segments = *static_cast<abr::deliverer::demux::AccessUnitSegment::LIST*>(chunkSegments.get());
    abr::deliverer::demux::AccessUnitSegment::LIST::const_iterator seg = segments.begin();

    // Expectations for first sample
    porting::vector<SubSampleExpectations> sampleExpectations;
    porting::vector<NalLengthExpectations> totalNalLengthExpectations;
    SubSampleExpectations subSampleExpectations1;
    sampleExpectations.push_back(subSampleExpectations1);  // add an empty vector of subSamples for first sample
    NalLengthExpectations nalLengthExpectations1;
    totalNalLengthExpectations.push_back(nalLengthExpectations1);

    // Expectations for second sample
    SubSampleExpectations subSampleExpectations2;
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(3U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(55U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(7U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(34U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(55U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(7U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(6U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(23U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations2.push_back(SubSampleExpectation(8U, 93168U));
    sampleExpectations.push_back(subSampleExpectations2);  // add a vector of 18 subSamples for second sample

    NalLengthExpectations nalLengthExpectations2;
    nalLengthExpectations2.push_back(NalLengthExpectation(7U, 35)); // AUD
    nalLengthExpectations2.push_back(NalLengthExpectation(59U, 33)); // SPS
    nalLengthExpectations2.push_back(NalLengthExpectation(11U, 34)); // PPS
    nalLengthExpectations2.push_back(NalLengthExpectation(38U, 32)); // VPS
    nalLengthExpectations2.push_back(NalLengthExpectation(59U, 33)); // SPS
    nalLengthExpectations2.push_back(NalLengthExpectation(11U, 34)); // PPS
    nalLengthExpectations2.push_back(NalLengthExpectation(10U, 39));
    nalLengthExpectations2.push_back(NalLengthExpectation(27U, 39));
    nalLengthExpectations2.push_back(NalLengthExpectation(93180U, 20)); // IDR
    totalNalLengthExpectations.push_back(nalLengthExpectations2);

    // Expectations for third sample
    SubSampleExpectations subSampleExpectations3;
    subSampleExpectations3.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations3.push_back(SubSampleExpectation(3U, 0U));
    subSampleExpectations3.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations3.push_back(SubSampleExpectation(11U, 0U));
    subSampleExpectations3.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations3.push_back(SubSampleExpectation(15U, 62992U));
    sampleExpectations.push_back(subSampleExpectations3);  // add a vector of 6 subSamples for third sample

    NalLengthExpectations nalLengthExpectations3;
    nalLengthExpectations3.push_back(NalLengthExpectation(7U, 35));
    nalLengthExpectations3.push_back(NalLengthExpectation(15U, 39));
    nalLengthExpectations3.push_back(NalLengthExpectation(63011U, 1));
    totalNalLengthExpectations.push_back(nalLengthExpectations3);

    // Expectations for fourth sample
    SubSampleExpectations subSampleExpectations4;
    subSampleExpectations4.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations4.push_back(SubSampleExpectation(3U, 0U));
    subSampleExpectations4.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations4.push_back(SubSampleExpectation(11U, 0U));
    subSampleExpectations4.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations4.push_back(SubSampleExpectation(20U, 68400U));
    sampleExpectations.push_back(subSampleExpectations4);  // add a vector of 6 subSamples for fourth sample

    NalLengthExpectations nalLengthExpectations4;
    nalLengthExpectations4.push_back(NalLengthExpectation(7U, 35));
    nalLengthExpectations4.push_back(NalLengthExpectation(15U, 39));
    nalLengthExpectations4.push_back(NalLengthExpectation(68424U, 0));
    totalNalLengthExpectations.push_back(nalLengthExpectations4);

    // Expectations for fifth sample
    SubSampleExpectations subSampleExpectations5;
    subSampleExpectations5.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations5.push_back(SubSampleExpectation(3U, 0U));
    subSampleExpectations5.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations5.push_back(SubSampleExpectation(10U, 0U));
    subSampleExpectations5.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations5.push_back(SubSampleExpectation(13U, 78496U));
    sampleExpectations.push_back(subSampleExpectations5);  // add a vector of 6 subSamples for fourth sample

    NalLengthExpectations nalLengthExpectations5;
    nalLengthExpectations5.push_back(NalLengthExpectation(7U, 35));
    nalLengthExpectations5.push_back(NalLengthExpectation(14U, 39));
    nalLengthExpectations5.push_back(NalLengthExpectation(78513U, 0));
    totalNalLengthExpectations.push_back(nalLengthExpectations5);

    // Expectations for sixth sample
    SubSampleExpectations subSampleExpectations6;
    subSampleExpectations6.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations6.push_back(SubSampleExpectation(3U, 0U));
    subSampleExpectations6.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations6.push_back(SubSampleExpectation(10U, 0U));
    subSampleExpectations6.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations6.push_back(SubSampleExpectation(9U, 112832U));
    sampleExpectations.push_back(subSampleExpectations6);  // add a vector of 6 subSamples for fourth sample

    NalLengthExpectations nalLengthExpectations6;
    nalLengthExpectations6.push_back(NalLengthExpectation(7U, 35));
    nalLengthExpectations6.push_back(NalLengthExpectation(14U, 39));
    nalLengthExpectations6.push_back(NalLengthExpectation(112845U, 1));
    totalNalLengthExpectations.push_back(nalLengthExpectations6);

    // Expectations for seventh sample
    SubSampleExpectations subSampleExpectations7;
    subSampleExpectations7.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations7.push_back(SubSampleExpectation(3U, 0U));
    subSampleExpectations7.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations7.push_back(SubSampleExpectation(10U, 0U));
    subSampleExpectations7.push_back(SubSampleExpectation(4U, 0U));
    subSampleExpectations7.push_back(SubSampleExpectation(14U, 71696U));
    sampleExpectations.push_back(subSampleExpectations7);  // add a vector of 6 subSamples for fourth sample

    NalLengthExpectations nalLengthExpectations7;
    nalLengthExpectations7.push_back(NalLengthExpectation(7U, 35));
    nalLengthExpectations7.push_back(NalLengthExpectation(14U, 39));
    nalLengthExpectations7.push_back(NalLengthExpectation(71714U, 0));
    totalNalLengthExpectations.push_back(nalLengthExpectations7);

    // Create callback
    const bool verbose = false;
    DelivererWithHandleAllPesCallback callback(verbose, sampleExpectations, totalNalLengthExpectations);
    AccessUnitDispatcher dispatcher(callback);
    abr_uint16_t videoPid = 0, audioPid = 0;
    ABR_TRICK_MODE_TYPE trickModeType = ABR_TRICK_MODE_TYPE_NONE;
    dispatcher.deliverSegment(*seg, videoPid, audioPid, trickModeType);

}

// Exercise functions update() and generateSegments() using CHUNK_PES_DEMUX.
// Check what PIDs were set, how many segments were generated, and that a START_OF_CHUNK,END_OF_CHUNK is present (downloadable segment is FIRST).
TEST_F(ChunkTsDemuxTest, testCheckStartAndEndchunkFromSegmentList) {

    ABR_CIRCULAR_BUFFER_ENTRY entry;
    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/TestContent_0.ts");
    loadFile("TestData/TestContent_0.ts", entry);
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entry, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk;

    downloadableSegment->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    const abr_uint16_t audioPidCorrect = 257;
    const abr_uint16_t videoPidCorrect = 256;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk,previousChunk);
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    int countStartOfChunk = 0;
    int countEndOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
        if (i->type == unpaced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
        else if(i->type == unpaced::Segment::END_OF_CHUNK) {
            countEndOfChunk++;
        }
    }
    EXPECT_EQ(38, countAll);
    EXPECT_EQ(1, countStartOfChunk);
    EXPECT_EQ(1, countEndOfChunk);
    // free the malloc data
    if(entry.p_buff !=NULL) {
        free(entry.p_buff);
    }
}

// Exercise functions update() and generateSegments() using CHUNK_PES_DEMUX.
// Check what PIDs were set, how many segments were generated, and that a START_OF_CHUNK,END_OF_CHUNK is present (downloadable segment is FIRST).
// This test creates two chunks with two different segmetns,after 1st segment processing few video frames still let,
// and same wil processed during 2nd Ts segment processing
// in this scenario test check whether start and end of chunk notifications are added or not
TEST_F(ChunkTsDemuxTest, testCheckStartAndEndChunkPresenceWithTwoSegmets) {
    ABR_CIRCULAR_BUFFER_ENTRY entry[2];
    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
    porting::string pathName = porting::string("TestData/TestContent_1.ts");
    loadFile("TestData/TestContent_1.ts", entry[0]);
    loadFile("TestData/TestContent_2.ts", entry[1]);
    ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    pathName = porting::string("TestData/TestContent_2.ts");
    ByteRangeUri uriDetails1(make_pair(Uri(pathName),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment1(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetails1,
                                                        "",
                                                        0,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));

    downloadableSegment->setIsFirst();

    porting::shared_ptr<Chunk> chunk1(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entry[0], NULL, 0, 1000000));
    porting::shared_ptr<Chunk> chunk2(new Chunk(downloadableSegment1, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entry[1], NULL, 0, 1000000));

    downloadableSegment->parse();
    downloadableSegment1->parse();

    selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
    chunk1->split();
    chunk2->split();

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    const abr_uint16_t audioPidCorrect = 257;
    const abr_uint16_t videoPidCorrect = 256;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk2->releaseSegmentsList<AccessUnitSegment::LIST>(chunk2,chunk1);
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    int countStartOfChunk = 0;
    int countEndOfChunk = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
        if (i->type == unpaced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
        else if(i->type == unpaced::Segment::END_OF_CHUNK) {
            countEndOfChunk++;
        }
    }
    EXPECT_EQ(56, countAll);
    EXPECT_EQ(1, countStartOfChunk);
    EXPECT_EQ(1, countEndOfChunk);
    // free the malloc data
    if(entry[0].p_buff !=NULL) {
        free(entry[0].p_buff);
    }
    if(entry[1].p_buff !=NULL) {
        free(entry[1].p_buff);
    }
}

// Exercise functions update() and generateSegments() using CHUNK_PES_DEMUX.
// Check what PIDs were set, how how many segments were generated, whether with discontinuity video is being delivered.
TEST_F(ChunkTsDemuxTest, generateSegmentsWithTSDiscontinuityPES) {

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));

    // Following two segements are part of a playlist which exhibits EXT-X-DISCONTINUITY TAG between these two segments
    // Also these two segments have PTS discontinuity also
    porting::string pathNamePrevious = porting::string("TestData/ultra_namastelondon_00_240p_065.ts");
    porting::string pathNameCurrent = porting::string("TestData/ultra_namastelondon_01_240p_000.ts");
    ByteRangeUri uriDetailsPrevious(make_pair(Uri(pathNamePrevious),Uri("")));
    ByteRangeUri uriDetailsCurrent(make_pair(Uri(pathNameCurrent),Uri("")));

    porting::shared_ptr<DownloadableSegment> downloadableSegmentPrevious(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetailsPrevious,
                                                        "",
                                                        0,
                                                        "250000",
                                                        250000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));
    porting::shared_ptr<DownloadableSegment> downloadableSegmentCurrent(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetailsCurrent,
                                                        "",
                                                        0,
                                                        "250000",
                                                        250000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));
    ABR_CIRCULAR_BUFFER_ENTRY entryPrevious;
    loadFile(pathNamePrevious, entryPrevious);

    ABR_CIRCULAR_BUFFER_ENTRY entryCurrent;
    loadFile(pathNameCurrent, entryCurrent);

    downloadableSegmentPrevious->setIsFirst();
    downloadableSegmentCurrent->setFirstSegmentAfterDiscontinuity();

    porting::shared_ptr<Chunk> chunkCurrent(new Chunk(downloadableSegmentCurrent, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entryCurrent, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegmentPrevious, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entryPrevious, NULL, 0, 1000000));

    previousChunk->parseSegment();
    if (downloadableSegmentPrevious->isValid()) {
        selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
        previousChunk->split();
    }

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    const abr_uint16_t audioPidCorrect = 257;
    const abr_uint16_t videoPidCorrect = 256;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = previousChunk->releaseSegmentsList<AccessUnitSegment::LIST>(previousChunk, porting::shared_ptr<Chunk>());
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
    }
    EXPECT_EQ(18, countAll);

    chunkCurrent->parseSegment();
    if (downloadableSegmentCurrent->isValid()) {
        chunkCurrent->split();
    }

    porting::shared_ptr<GroupedSegmentListBase> segmentList2 = chunkCurrent->releaseSegmentsList<AccessUnitSegment::LIST>(chunkCurrent, previousChunk, downloadableSegmentCurrent->isFirstSegmentAfterDiscontinuity());
    AccessUnitSegment::LIST &typedSegmentList2 = *static_cast<AccessUnitSegment::LIST*>(segmentList2.get());

    countAll = 0;
    bool videoOnlyStatus = false;
    int countStartOfChunk = 0;
    int countEndOfChunk = 0;

    // Now check handleAllPes callback
    class DelivererWithHandleAllPesCallback : public unpaced::DelivererCallbackStub {
    public:
        unsigned int m_streamFlags;
        int m_counter;
        int m_internalCounter;
        abr_uint16_t m_pid;
        DelivererWithHandleAllPesCallback():
        m_streamFlags(0) ,
        m_counter(0) ,
        m_pid(0)
        {}

        void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
            ++m_internalCounter;
            if(m_counter == m_internalCounter) {
                m_streamFlags = streamFlags;
                m_pid = pes->_id;
            }
        }

        void handleTick(const ABR_PTS_90_KHZ tick) {}
    };

    DelivererWithHandleAllPesCallback callback;
    AccessUnitDispatcher dispatcher((DelivererCallback&)callback);

    ABR_TRICK_MODE_TYPE trickModeType = ABR_TRICK_MODE_TYPE_NONE;

    for (AccessUnitSegment::LIST::iterator i = typedSegmentList2.begin(); i != typedSegmentList2.end(); ++i) {
        countAll++;
        callback.m_counter = -1;

        if ((i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL)){
            videoOnlyStatus = true;
            callback.m_counter = 9;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x02U, callback.m_streamFlags);  // Checking ABR_STREAM_INFO_AT_END_OF_CHUNK for video.
            EXPECT_EQ(videoPid, callback.m_pid);
        }

        if (!(i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL) && (i->m_demuxed->m_pes.size() == 1)){
            callback.m_counter = 1;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x05U, callback.m_streamFlags); // Checking ABR_STREAM_INFO_AT_START_OF_CHUNK and ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY for audio.
            EXPECT_EQ(audioPid, callback.m_pid);
        }

        if (!(i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL) && (countAll == 5)){
            callback.m_counter = 2;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x05U, callback.m_streamFlags); // Checking ABR_STREAM_INFO_AT_START_OF_CHUNK and ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY for video.
            EXPECT_EQ(videoPid, callback.m_pid);
        }

        if (!(i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL) && (countAll == 21)){
            callback.m_counter = 1;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x02U, callback.m_streamFlags);
            EXPECT_EQ(audioPid, callback.m_pid); // Checking ABR_STREAM_INFO_AT_END_OF_CHUNK for audio.
        }

        if (i->type == unpaced::Segment::START_OF_CHUNK) {
            countStartOfChunk++;
        }
        else if(i->type == unpaced::Segment::END_OF_CHUNK) {
            countEndOfChunk++;
        }
    }

    EXPECT_EQ(1, countStartOfChunk);
    EXPECT_EQ(1, countEndOfChunk);
    EXPECT_EQ(true, videoOnlyStatus);
    EXPECT_EQ(21, countAll);

    // free circular buffer entries.
    if(entryCurrent.p_buff != NULL) {
        free(entryCurrent.p_buff);
    }

    if(entryPrevious.p_buff != NULL) {
        free(entryPrevious.p_buff);
    }
}

// Exercise functions update() and generateSegments() using CHUNK_PES_DEMUX.
// Check what PIDs were set, how how many segments were generated, whether with discontinuity video is being delivered.
TEST_F(ChunkTsDemuxTest, generateSegmentsWithTSDiscontinuityButNoRemainingVideoframesPES) {

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);

    SegmentParserPersistContainer persistContainer;
    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(persistContainer, demux));

    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));

    // Following two segements are part of a playlist which exhibits EXT-X-DISCONTINUITY TAG between these two segments
    // Also these two segments have PTS discontinuity too.
    porting::string pathNamePrevious = porting::string("TestData/001_720p_012.ts");
    porting::string pathNameCurrent = porting::string("TestData/001_720p_013.ts");
    ByteRangeUri uriDetailsPrevious(make_pair(Uri(pathNamePrevious),Uri("")));
    ByteRangeUri uriDetailsCurrent(make_pair(Uri(pathNameCurrent),Uri("")));

    porting::shared_ptr<DownloadableSegment> downloadableSegmentPrevious(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetailsPrevious,
                                                        "",
                                                        0,
                                                        "250000",
                                                        250000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));
    porting::shared_ptr<DownloadableSegment> downloadableSegmentCurrent(new DownloadableSegment(
                                                        segmentCount,
                                                        uriDetailsCurrent,
                                                        "",
                                                        0,
                                                        "250000",
                                                        250000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>(),
                                                        ABR_STREAM_VIDEO));
    ABR_CIRCULAR_BUFFER_ENTRY entryPrevious;
    loadFile(pathNamePrevious, entryPrevious);

    ABR_CIRCULAR_BUFFER_ENTRY entryCurrent;
    loadFile(pathNameCurrent, entryCurrent);

    porting::shared_ptr<Chunk> chunkCurrent(new Chunk(downloadableSegmentCurrent, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entryCurrent, NULL, 0, 1000000));
    porting::shared_ptr<Chunk> previousChunk(new Chunk(downloadableSegmentPrevious, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entryPrevious, NULL, 0, 1000000));

    previousChunk->parseSegment();
    if (downloadableSegmentPrevious->isValid()) {
        selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
        previousChunk->split();
    }

    abr_uint16_t audioPid = demux.getAudioPid();
    abr_uint16_t videoPid = demux.getVideoPid();

    const abr_uint16_t audioPidCorrect = 257;
    const abr_uint16_t videoPidCorrect = 256;

    EXPECT_EQ(audioPidCorrect, audioPid);
    EXPECT_EQ(videoPidCorrect, videoPid);

    porting::shared_ptr<GroupedSegmentListBase> segmentList = previousChunk->releaseSegmentsList<AccessUnitSegment::LIST>(previousChunk, porting::shared_ptr<Chunk>());
    AccessUnitSegment::LIST &typedSegmentList = *static_cast<AccessUnitSegment::LIST*>(segmentList.get());

    int countAll = 0;
    for (AccessUnitSegment::LIST::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
        countAll++;
    }
    EXPECT_EQ(36, countAll);

    chunkCurrent->parseSegment();
    if (downloadableSegmentCurrent->isValid()) {
        chunkCurrent->split();
    }

    porting::shared_ptr<GroupedSegmentListBase> segmentList2 = chunkCurrent->releaseSegmentsList<AccessUnitSegment::LIST>(chunkCurrent, previousChunk, downloadableSegmentCurrent->isFirstSegmentAfterDiscontinuity());
    AccessUnitSegment::LIST &typedSegmentList2 = *static_cast<AccessUnitSegment::LIST*>(segmentList2.get());

    countAll = 0;
    bool videoOnlyStatus = false;

    // Now check handleAllPes callback
    class DelivererWithHandleAllPesCallback : public unpaced::DelivererCallbackStub {
    public:
        unsigned int m_streamFlags;
        int m_counter;
        int m_internalCounter;
        abr_uint16_t m_pid;
        DelivererWithHandleAllPesCallback():
        m_streamFlags(0) ,
        m_counter(0) ,
        m_pid(0)
        {}

        void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
            ++m_internalCounter;
            if(m_counter == m_internalCounter) {
                m_streamFlags = streamFlags;
                m_pid = pes->_id;
            }
        }

        void handleTick(const ABR_PTS_90_KHZ tick) {}
    };

    DelivererWithHandleAllPesCallback callback;
    AccessUnitDispatcher dispatcher(callback);

    ABR_TRICK_MODE_TYPE trickModeType = ABR_TRICK_MODE_TYPE_NONE;

    for (AccessUnitSegment::LIST::iterator i = typedSegmentList2.begin(); i != typedSegmentList2.end(); ++i) {
        countAll++;
        callback.m_counter = -1;

        if ((i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL)){
            videoOnlyStatus = true;
            callback.m_counter = 3;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x02U, callback.m_streamFlags);  // Checking ABR_STREAM_INFO_AT_END_OF_CHUNK for video.
            EXPECT_EQ(videoPid, callback.m_pid);
        }

        if (!(i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL) && (i->m_demuxed->m_pes.size() == 1)){
            callback.m_counter = 1;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x01U, callback.m_streamFlags); // Checking ABR_STREAM_INFO_AT_START_OF_CHUNK audio.
            EXPECT_EQ(audioPid, callback.m_pid);
        }

        if (!(i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL) && (countAll == 5)){
            callback.m_counter = 2;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x01U, callback.m_streamFlags); // Checking ABR_STREAM_INFO_AT_START_OF_CHUNK video.
            EXPECT_EQ(videoPid, callback.m_pid);
        }

        if (!(i->m_videoOnly) && (i->type == unpaced::Segment::NORMAL) && (countAll == 18)){
            callback.m_counter = 1;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x02U, callback.m_streamFlags);
            EXPECT_EQ(audioPid, callback.m_pid); // Checking ABR_STREAM_INFO_AT_END_OF_CHUNK for audio.

            callback.m_counter = 6;
            callback.m_internalCounter = 0;
            dispatcher.deliverSegment(*i, videoPid, audioPid, trickModeType);
            EXPECT_EQ(0x02U, callback.m_streamFlags);
            EXPECT_EQ(videoPid, callback.m_pid); // Checking ABR_STREAM_INFO_AT_END_OF_CHUNK for video.
        }
    }

    EXPECT_EQ(true, videoOnlyStatus);
    EXPECT_EQ(18, countAll);

    // free circular buffer entries.
    if(entryCurrent.p_buff != NULL) {
        free(entryCurrent.p_buff);
    }

    if(entryPrevious.p_buff != NULL) {
        free(entryPrevious.p_buff);
    }
}

// When a downloaded segment has multiple moofs, the cenc entries were missed for all but the samples
// from first 'sub-fragment'. This checks, given a sample encrypted downloadable segment, if all the
// delivered ABR_PES entries have cenc data populated. This does not check anything deeper (nal
// lengths, say).
TEST_F(ChunkTsDemuxTest, testCencEntriesForMultiMoofFragment) {
    const char* init_seg_file = "TestData/dash-isobmff/CENC/cenc_multi_moof_init.mp4";
    const char* seg_file = "TestData/dash-isobmff/CENC/cenc_multi_moof_seg.mp4";

    LOG_LOW("Reading init segment = " + init_seg_file);
    porting::vector<char> data;
    ASSERT_TRUE(abr::test::importFragment(init_seg_file, data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<char> > initSeg(new (porting::vector<char>)(data));
    data.clear();
    LOG_LOW("Reading media segment = " + seg_file);
    ASSERT_TRUE(abr::test::importFragment(seg_file, data)) << "Failed to load  file";

    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = &data[0];
    cbe.buff_length = data.size();

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, demux));
    ABR_CHUNK_INFO info = { 0 };
    info._streamType = ABR_STREAM_VIDEO;
    bool b = true;
    segParser->parse(cbe, info, b, b);

    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000));

    demux.generateSegments(*chunk);

    porting::shared_ptr<Chunk> previousChunkPointer;
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<abr::deliverer::unpaced::TsSegment::LIST>(chunk, previousChunkPointer, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity());

    EXPECT_TRUE(chunkSegments.get() != NULL);
    abr::deliverer::demux::AccessUnitSegment::LIST &segments = *static_cast<abr::deliverer::demux::AccessUnitSegment::LIST*>(chunkSegments.get());

    unsigned int audioPid = 200, videoPid = 100;
    DelivererWithHandleAllPesCallback callback(false, videoPid, audioPid);
    AccessUnitDispatcher dispatcher(callback);
    // Send all out.
    for (AccessUnitSegment::LIST::iterator seg = segments.begin(); seg != segments.end(); ++ seg) {
        dispatcher.deliverSegment(*seg, videoPid, audioPid, ABR_TRICK_MODE_TYPE_NONE);
    }
    EXPECT_EQ(callback.getPesCountVideo(), callback.getPesWithCencCountVideo());
    LOG_LOW("PES (V) count = " + porting::lexical_cast<porting::string>(callback.getPesCountVideo()) + ", with cenc = " + porting::lexical_cast<porting::string>(callback.getPesWithCencCountVideo()));
}

// Samples form CMAF packaging has CTO swinging in -ve direction. This test to assertain PTS in such cases.
// PTS derivation of such content was correct in x86_84 arch machines, but NOT in arm64 machines.
// Commit 7aca8b8d5e derives PTS correctly irrespective of arch.
// Hence CI run of the test wont help much to verify the changes. It has to be run on aarch64 h/w or emulator.
TEST_F(ChunkTsDemuxTest, testCTONegativeSwing) {
    const char* init_seg_file = "TestData/dash-cmaf/cto_negative_init.mp4";
    const char* seg_file = "TestData/dash-cmaf/cto_negative_segment_0.m4s";

    LOG_LOW("Reading init segment = " + init_seg_file);
    porting::vector<char> data;
    ASSERT_TRUE(abr::test::importFragment(init_seg_file, data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<char> > initSeg(new (porting::vector<char>)(data));
    data.clear();
    LOG_LOW("Reading media segment = " + seg_file);
    ASSERT_TRUE(abr::test::importFragment(seg_file, data)) << "Failed to load  file";

    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = &data[0];
    cbe.buff_length = data.size();

    ChunkTsDemux demux(iso13818_1::PCR(0));
    demux.setDemuxType(ChunkTsDemux::CHUNK_PES_DEMUX);
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, demux));
    ABR_CHUNK_INFO info = { 0 };
    info._streamType = ABR_STREAM_VIDEO;
    bool b = true;
    segParser->parse(cbe, info, b, b);

    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000));

    demux.generateSegments(*chunk);

    porting::shared_ptr<Chunk> previousChunkPointer;
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
    chunk->releaseSegmentsList<abr::deliverer::unpaced::TsSegment::LIST>(chunk, previousChunkPointer, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity());

    EXPECT_TRUE(chunkSegments.get() != NULL);
    abr::deliverer::demux::AccessUnitSegment::LIST &segments = *static_cast<abr::deliverer::demux::AccessUnitSegment::LIST*>(chunkSegments.get());

    unsigned int audioPid = 200, videoPid = 100;
    DelivererWithHandleAllPesCallback callback(false, videoPid, audioPid);
    AccessUnitDispatcher dispatcher(callback);
    // Send all out.
    for (AccessUnitSegment::LIST::iterator seg = segments.begin(); seg != segments.end(); ++ seg) {
        dispatcher.deliverSegment(*seg, videoPid, audioPid, ABR_TRICK_MODE_TYPE_NONE);
    }

    // Assertain PTS order for given video segment
    porting::vector<abr_uint64_t> ptsOrderExpected = porting::list_of<uint64_t> (0)(14400)(7200)        \
                                                                                 (0)(14400)(7200)(3600) \
                                                                                 (10800)(28800)(21600)  \
                                                                                 (18000)(25200)(43200);
    porting::vector<abr_uint64_t> ptsOrderActual;
    callback.getPtsOrder(videoPid,ptsOrderActual);
    for (size_t i = 0; i < ptsOrderExpected.size(); ++i) {
        LOG_LOW("Expected PTS = " + porting::lexical_cast<porting::string>(ptsOrderExpected[i]) + ", Actual PTS = " + porting::lexical_cast<porting::string>(ptsOrderActual[i]));
        EXPECT_EQ(ptsOrderExpected[i], ptsOrderActual[i]);
    }
}

}
}
}
