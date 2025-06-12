#include "AccessUnitDelivererTest.h"
#include "SegmentDelivererTestFramework.h"

#include <fstream>

#include "AccessUnitDeliverer.h"
#include "BandwidthPolicy.h"
#include "ChunkTsDemux.h"
#include "DeliveryClock.h"
#include "DecryptionKey.h"
#include "DownloadableSegment.h"
#include "SystemCounter.h"

namespace abr {

void AccessUnitDelivererTest::deliverStreamingReady(deliverer::demux::AccessUnitDeliverer &deliverer, deliverer::demux::AccessUnitSegment::LIST &segList) {
    static_cast<deliverer::demux::AccessUnitDeliverer&>(deliverer).deliverStreamingReady(segList, segList.begin(), false, false);
}

void AccessUnitDelivererTest::selectStreams(abr::TSSegmentParser *parser) {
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

    struct AUtestcallback : public deliverer::paced::DelivererCallbackStub, PreprocessorCallback {
        virtual int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo){return 0;}
        virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                ABR_PREPROCESS_RESULT *const result){return 0;}
        virtual void handleKeyUriChange(const char *const keyUri){}
        virtual void handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable){}
    
        virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
            int video_index = -1;
            int audio_index = -1;

            /* Select last A/V indexes from list of streams */
            /* When a stream has more than one audio or video TS then picking the last
               fakes making a real decision about what we want to use
             */
            for (int i = 0; i < noOfStreams; i++){
                if (streams[i]._type == ABR_STREAM_VIDEO) {
                    video_index = i;
                } else if (streams[i]._type == ABR_STREAM_AUDIO) {
                    audio_index = i;
                }
            }

            if (audio_index > -1)
                streams[audio_index]._isSelected = USE_STREAM;
            if (video_index > -1)
                streams[video_index]._isSelected = USE_STREAM;
        }

        virtual void handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
            // The nals for SPS and PPS must be found
            for (unsigned int i=0; i < nalCount; ++i) {
                if (nals[i]._nalTypeByte == 0x67){
                    returns.spsFound = true;
                } else if (nals[i]._nalTypeByte == 0x68) {
                    returns.ppsFound = true;
                }
            }
            returns.configPopulated = audioSpecificConfig->byteLength!= 0;
        }
        struct details {
        bool spsFound;
        bool ppsFound;
        bool configPopulated;
        details(): spsFound(false), ppsFound(false), configPopulated(false) {}
        } returns;
    
    };

TEST_F(AccessUnitDelivererTest, testSimpleDemuxDataAvailable) {
    
    AUtestcallback callback;
    SystemCounter sysCounter(0);
    deliverer::DeliveryClock delClock(sysCounter);
    ABR_SESSION_CONFIG config;
    memset(&config, 0, sizeof(config));
    BandwidthPolicy bwp(sysCounter, delClock, config, true);
    DeliveryQueue delQ;
    StreamStatistics stats;
    DeliveryMode delMode;
    
    deliverer::demux::AccessUnitDeliverer deliverer(sysCounter, bwp, delClock, delQ, stats, delMode, true, callback);

    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0 ,sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    std::ifstream ifs;
    ifs.open("00000000.ts", std::ios::binary);
    if(ifs.is_open()){
        ifs.seekg(0, std::ios::end);
        const int size = static_cast<int>(ifs.tellg());
        std::filebuf *fileBuf = ifs.rdbuf();
        ifs.seekg(0, std::ios::beg);

        char* buf = new char[size];
        fileBuf->sgetn(buf, size);

        cbe.p_buff = buf;
        cbe.buff_length = size;


        ifs.close();

        deliverer::demux::ChunkTsDemux tsDemux(iso13818_1::PCR(0));
        tsDemux.setDemuxType(deliverer::demux::ChunkTsDemux::CHUNK_PES_DEMUX);

        abr::porting::shared_ptr<SegmentCount> segCounter(new SegmentCount(0, 0, 0));
        SegmentParserPersistContainer sppc;
        porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(sppc, tsDemux));
        ByteRangeUri uriDetails(make_pair(Uri("unreal"),Uri("")));
        abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0,segCounter,uriDetails,"",0,"1000",1000000,segmentParser,porting::shared_ptr<crypt::DecryptionKey>()));
        abr::porting::shared_ptr<Chunk> chunk(new Chunk (downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cbe, 0, 1000000));
        downloadableSegment->parse();
    
        selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
        
        tsDemux.generateSegments(*chunk);
        deliverer::demux::AccessUnitSegment::LIST segList;
        tsDemux.ingestSegments(chunk, chunk, segList);

        deliverStreamingReady(deliverer, segList);
        EXPECT_TRUE(callback.returns.ppsFound);
        EXPECT_TRUE(callback.returns.spsFound);
        EXPECT_TRUE(callback.returns.configPopulated);
    }
}

TEST_F(AccessUnitDelivererTest, testDeepDemuxDataAvailable) {
    
    AUtestcallback callback;
    SystemCounter sysCounter(0);
    deliverer::DeliveryClock delClock(sysCounter);
    ABR_SESSION_CONFIG config;
    memset(&config, 0, sizeof(config));
    BandwidthPolicy bwp(sysCounter, delClock, config, true);
    DeliveryQueue delQ;
    StreamStatistics stats;
    DeliveryMode delMode;
    
    deliverer::demux::AccessUnitDeliverer deliverer(sysCounter, bwp, delClock, delQ, stats, delMode, true, callback);

    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0 ,sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    std::ifstream ifs;
    ifs.open("00000000.ts", std::ios::binary);
    if(ifs.is_open()){
        ifs.seekg(0, std::ios::end);
        const int size = static_cast<int>(ifs.tellg());
        std::filebuf *fileBuf = ifs.rdbuf();
        ifs.seekg(0, std::ios::beg);

        char* buf = new char[size];
        fileBuf->sgetn(buf, size);

        cbe.p_buff = buf;
        cbe.buff_length = size;

        ifs.close();

        deliverer::demux::ChunkTsDemux tsDemux(iso13818_1::PCR(0));
        tsDemux.setDemuxType(deliverer::demux::ChunkTsDemux::CHUNK_AU_DEMUX);

        abr::porting::shared_ptr<SegmentCount> segCounter(new SegmentCount(0, 0, 0));
        SegmentParserPersistContainer sppc;
        porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(sppc, tsDemux));
        ByteRangeUri uriDetails(make_pair(Uri("test"),Uri("")));
        abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(0,segCounter,uriDetails,"",0,"1000",1000000,segmentParser,porting::shared_ptr<crypt::DecryptionKey>()));
        abr::porting::shared_ptr<Chunk> chunk(new Chunk (downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cbe, 0, 1000000));
        downloadableSegment->parse();
    
        selectStreams(static_cast<TSSegmentParser *>(segmentParser.get()));
        
        tsDemux.generateSegments(*chunk);
        deliverer::demux::AccessUnitSegment::LIST segList;
        tsDemux.ingestSegments(chunk, chunk, segList);

        deliverStreamingReady(deliverer, segList);
        EXPECT_TRUE(callback.returns.ppsFound);
        EXPECT_TRUE(callback.returns.spsFound);
        EXPECT_TRUE(callback.returns.configPopulated);
    }
}


}//abr
