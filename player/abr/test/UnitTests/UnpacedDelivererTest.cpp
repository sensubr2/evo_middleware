/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "UnpacedDelivererTest.h"
#include <fstream>

namespace abr {
    namespace deliverer {
        namespace unpaced {

            const DeliveryMode& UnpacedDelivererTest::getDeliveryMode(const UnpacedDeliverer& deliverer) const {
                return deliverer.m_deliveryMode;
            }

            void UnpacedDelivererTest::handleMissingSegment(UnpacedDeliverer& deliverer, Segment &missingSegment) {
                deliverer.handleMissingSegment(missingSegment);
            }
            void handleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick)
            {
                LOG_LOW("tick is currently " + abr::porting::lexical_cast<abr::porting::string>(tick));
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
                else {
                    LOG_ASSERT_ALWAYS("Could not load test file");
                }
                inFile.close();
            }

porting::shared_ptr<Chunk> UnpacedDelivererTest::makeChunkforisobmff(const SegmentDetails& segment,
                                                                     const porting::shared_ptr<SegmentCount>& segmentCounter,
                                                                     const porting::shared_ptr<SegmentParserBase>& segmentParser,
                                                                     BitsPerSecond bitrate,
                                                                     bool isFirst,
                                                                     ABR_STREAM_TYPE streamType = ABR_STREAM_VIDEO,
                                                                     Chunk::ChunkType chunkType = Chunk::SEGMENT_VIDEO_END,
                                                                     unsigned int extraStreamFlags = ABR_STREAM_INFO_CLEAR_FLAGS)
{
    porting::shared_ptr<Chunk> chunk;
    ABR_CIRCULAR_BUFFER_ENTRY entry;
    ByteRangeUri uriDetails(make_pair(Uri(porting::lexical_cast<porting::string>(segment.id)), Uri("")));

    porting::shared_ptr<DownloadableSegment> downloadableSegment(
        new DownloadableSegment(
            segmentCounter,
            uriDetails,
            "",
            segment.id,
            "",
            bitrate,
            segmentParser,
            porting::shared_ptr<crypt::DecryptionKey>(),
            segment.stream_type));

    if (isFirst) {
        downloadableSegment->setIsFirst();
        isFirst = false;
    }

    PreprocessInfo preprocessInfo;
    preprocessInfo.setReferencePts(segment.pts);
    downloadableSegment->setPreprocessInfo(preprocessInfo);
    downloadableSegment->setSegmentDurationMs(segment.duration, DownloadableSegment::ObservedDuration);
    bandwidthPolicy.addPendingBufferContent(segment.duration);
    
    if (segment.missing) {
        if (chunkType == Chunk::SEGMENT_AUDIO) {
            // The chunk constructor will set the chunk type to MISSING_VIDEO if the supplied buffer is NULL, so 
            // we need to supply a buffer here in order to ensure that we get a chunk of type MISSING_AUDIO.
            loadFile("TestData/dash-isobmff/bbc_bunny_audio/000017.m4s", entry);
            chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_AUDIO, Chunk::REQUIRES_PACING, entry, NULL, 0, bitrate));
        } else {
            downloadableSegment->invalidate();
            ABR_CIRCULAR_BUFFER_ENTRY buf = { 0 };
            chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING, buf, NULL, 0, bitrate));
        }
    }
    else
    {
        //load the same file for all the segments
        LOG_LOW("creating chunk for isobmff");
        if(segment.stream_type == ABR_STREAM_VIDEO){
            loadFile("TestData/dash-isobmff/HeatCelticsGame7_5000_1.mp4", entry);
            chunkType = Chunk::SEGMENT_VIDEO_END;
        }
        if(segment.stream_type == ABR_STREAM_AUDIO){
            loadFile("TestData/dash-isobmff/bbc_bunny_audio/000017.m4s", entry);
            chunkType = Chunk::SEGMENT_AUDIO;
            // Set up some audio data to be segmented,calling "setSegmentData" to make "m_downloadComplete" to true
            porting::vector<char> audioBuffer;
            audioBuffer.assign(entry.p_buff, entry.p_buff+entry.buff_length);
            HttpHandleWrapper::Ptr nullHandle;
            ABR_HTTP_TRANSFER_PIECE piece = { reinterpret_cast<unsigned char*>(&audioBuffer[0]), audioBuffer.size() };
            Fragment fragment = porting::list_of<ABR_HTTP_TRANSFER_PIECE>(piece);
            downloadableSegment->setSegmentData(fragment, nullHandle);
        }
        if(segment.stream_type == ABR_STREAM_SUBTITLE){
            loadFile("TestData/dash-isobmff/subtitles/1.m4s", entry);
            chunkType = Chunk::SEGMENT_SUBTITLE;
        }
        chunk.reset(new Chunk(downloadableSegment, chunkType, Chunk::REQUIRES_PACING, entry, NULL, 0, bitrate));
    }
    chunk->setFlags(extraStreamFlags);
    chunk->parseSegment();
    chunk->split();

    return chunk;
}

            porting::shared_ptr<Chunk> UnpacedDelivererTest::makeChunk(const SegmentDetails& segment, const porting::shared_ptr<SegmentCount>& segmentCounter, const porting::shared_ptr<SegmentParserBase>& segmentParser, CircularBufferTestCleanup* circularBuffer, BitsPerSecond bitrate, bool isFirst, ABR_STREAM_TYPE streamType = ABR_STREAM_VIDEO, Chunk::ChunkType chunkType = Chunk::SEGMENT_VIDEO_END ) {
                porting::shared_ptr<Chunk> chunk;
                ByteRangeUri uriDetails(make_pair(Uri(porting::lexical_cast<porting::string>(segment.id)), Uri("")));
                porting::shared_ptr<DownloadableSegment> downloadableSegment(
                    new DownloadableSegment(
                        segmentCounter,
                        uriDetails,
                        "",
                        segment.id,
                        "1000",
                        bitrate,
                        segmentParser,
                        porting::shared_ptr<crypt::DecryptionKey>(),
                        streamType));

                if (isFirst) {
                    downloadableSegment->setIsFirst();
                    isFirst = false;
                }
                PreprocessInfo preprocessInfo;
                preprocessInfo.setReferencePts(segment.pts);
                downloadableSegment->setPreprocessInfo(preprocessInfo);
                downloadableSegment->setSegmentDurationMs(segment.duration, DownloadableSegment::ObservedDuration);
                bandwidthPolicy.addPendingBufferContent(segment.duration);


                if (segment.missing) {
                    downloadableSegment->invalidate();

                    if (chunkType == Chunk::SEGMENT_AUDIO) {
                        // The chunk constructor will set the chunk type to MISSING_VIDEO if the supplied buffer is NULL, so 
                        // we need to supply a buffer here in order to ensure that we get a chunk of type MISSING_AUDIO.
                        ABR_CIRCULAR_BUFFER_ENTRY &buf = createTsChunkData(*circularBuffer, 1000);
                        chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_AUDIO, Chunk::REQUIRES_PACING, buf, NULL, 0, bitrate));
                    } else {
                        ABR_CIRCULAR_BUFFER_ENTRY buf = { 0 };
                        chunk.reset(new Chunk(downloadableSegment, Chunk::MISSING_VIDEO, Chunk::REQUIRES_PACING, buf, NULL, 0, bitrate));
                    }
                }
                else {
                    ABR_CIRCULAR_BUFFER_ENTRY &buf = createTsChunkData(*circularBuffer, 1000);
                    chunk.reset(new Chunk(downloadableSegment, chunkType, Chunk::REQUIRES_PACING, buf, NULL, 0, bitrate));
                }
                chunk->parseSegment();
                chunk->split();

                return chunk;
            }

            ////Common function for publishing missing chunks
            template<typename T>
            void UnpacedDelivererTest::publishDataWithMissingChunks(T& invokedFunctor, Chunk::ChunkType chunkType,
                UnpacedDeliverer& deliverer, const porting::vector<SegmentDetails>& segments, CircularBufferTestCleanup* circularBuffer)
            {
                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;

                if (chunkType != Chunk::SEGMENT_AUDIO) {
                    // first, we get a start-of-data callback
                    EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                    // then streaming ready
                    // change delivery mode when we get the streaming ready callback
                    EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
                    // then delivery mode changes
                    EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);


                    // then data
                    for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                        if (seg->missing) {
                            EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                        }
                        else {
                            EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                            invokedFunctor.setValue(seg->pts);
                            EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(invokedFunctor));
                            EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                        }
                    }
                    // then end of data - ends test
                    invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
                    EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));
                }
                if (!testSystemCounter.getLastPtsCallbackAvailable()) {
                    deliverer.handleDecoderStarted();
                }

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser;
                ABR_STREAM_TYPE streamType;
                if (chunkType == Chunk::SEGMENT_AUDIO) {
                    streamType = ABR_STREAM_AUDIO;
                    segmentParser.reset(new AudioSegmentParser(deliverer.getChunkSegmenter(), true));
                }
                else {
                    streamType = ABR_STREAM_VIDEO;
                    segmentParser.reset(new TSSegmentParser(deliverer.getChunkSegmenter()));
                }

                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst, streamType, chunkType);
                    isFirst = false;
                    deliveryQueue.publish(chunk);
                }

                publishEndOfStream();
                // wait for delivery to complete
            }

            /**
             * Helper to allow multiple handleData calls to be mocked while still only calling a functor once
             * Don't copy into multiple locations because invoked flag will not be updated between separate instances
             */
            template<typename T>
            struct InvokeOnce
            {
                bool invoked;
                T& functor;

                InvokeOnce(T& invokedFunctor) : invoked(false), functor(invokedFunctor) {}
                InvokeOnce(const InvokeOnce& other) : invoked(other.invoked), functor(other.functor) {}
                InvokeOnce& operator=(const InvokeOnce& other)
                {
                    invoked = other.invoked;
                    functor = other.functor;
                    return *this;
                }

                void operator()() {
                    if (!invoked) {
                        invoked = true;
                        functor();
                    }
                }
            };

/// Starts delivery thread, adds 3 chunks, changes delivery mode and waits for end of data
/// signalUnpacedDeliverer deliverer
/// \param invokedFunctor is a callable which can be hooked to mocks to advance a related value.
/// \param startDecoder When set to true, causes the handleDecoderStarted to be called. Emulating AbrHandleDecoderStart.
/// \param pesDemux When set to true, puts the deliverer to PES demux mode as opposed to AU demux (by setting the
///                 callback pointers).
/// \param extraStreamFlags Additional bits of stream flags to be while setting up Chunk to be cut up. It is expected to
///                         show up in the related handleAllPes() callbacks.
    template<typename T>
void UnpacedDelivererTest::testdemuxChunkDelivery(T& invokedFunctor, bool startDecoder, bool pesDemux, unsigned int extraStreamFlags) {
    ABR_CIRCULAR_BUFFER_ENTRY entry;
    const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
        (SegmentDetails(1, 10000, 90 * 10000))
        (SegmentDetails(2, 10000, 90 * 20000))
        (SegmentDetails(3, 10000, 90 * 30000));

    using namespace ::testing;
    EXPECT_CALL(mockCallbacks, handleTick(_)).Times(AnyNumber());
    EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

    ::testing::Sequence streamingSequence;

    // expect the below callbacks in sequential order
    EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);
    EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
    EXPECT_CALL(mockCallbacks, handleDemuxDataAvailable(_,_,_)).InSequence(streamingSequence);
    EXPECT_CALL(mockCallbacks, handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA)).InSequence(streamingSequence);
    // then data
    for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
        EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
        invokedFunctor.setValue(seg->pts);
        // first handleData will trigger value set on invokedFunction
        // if amount of data delivered is restricted then more calls will be made which do not invoke function
        if (pesDemux) {
            // Stream flags in handleAllPes for PES demux follows the following pattern: There is an empty audio PES
            // incerted every few video PES delivery. That does not carry the position marker bits. So if A=Audio
            // (empty), V=Video, SoC=Start of chunk marker, EoC=End of chunk marker, A or V with flags in ()
            // 'extra' indictes additional bits set in the chunk, subsequently associated with the segments and the
            // finally PES units delivered.
            // -> A(extra), V(SoC, extra), V(extra), V(extra), ..., A(extra), V(extra), V(extra), V(EoC, extra)
            EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_CLEAR_FLAGS | extraStreamFlags))).Times(1).InSequence(streamingSequence);
            EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_AT_START_OF_CHUNK | extraStreamFlags))).Times(1).InSequence(streamingSequence);
            EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_CLEAR_FLAGS | extraStreamFlags))).Times(AtLeast(1)).InSequence(streamingSequence);
            EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_AT_END_OF_CHUNK | extraStreamFlags))).Times(1).InSequence(streamingSequence).WillRepeatedly(InvokeWithoutArgs(InvokeOnce<T>(invokedFunctor)));
        }
        else {
            // AU demux - Currently h264 video handler does not carry streamflags.
            EXPECT_CALL(mockCallbacks, handleH264Video(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence).WillRepeatedly(InvokeWithoutArgs(InvokeOnce<T>(invokedFunctor)));
            EXPECT_CALL(mockCallbacks, handleAllPes(_, _)).Times(AnyNumber());
        }
        EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
    }
    // then end of data - ends test
    invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
    EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));
    callbacks._demux._handleTick = &handleDemuxTick;
    if (pesDemux) {
        callbacks._demux._handleAllPes = (ABR_HANDLE_PES) 1;
        callbacks._demux._handleH264Video = (ABR_HANDLE_H264_PICTURE) 0;
    }

    UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
        dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

    if (startDecoder) {
        deliverer.handleDecoderStarted();
    }

    checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

    deliverer.start();

    porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));

    loadFile("TestData/dash-isobmff/HeatCelticsGame7_5000-Init.mp4", entry);
    porting::shared_ptr<porting::vector<char> > initSeg(new porting::vector<char>);
    initSeg->assign(entry.p_buff, entry.p_buff + entry.buff_length);
    porting::shared_ptr<SegmentParserBase> segmentParser(new IsoBmffSegmentParser(initSeg, deliverer.getChunkSegmenter()));
    ASSERT_EQ(3u, segments.size());
    bool isFirst = true;
    const BitsPerSecond bitrate = 1000000;
    deliveryQueue.setEstimatedSegmentDuration(2000);
        
    // Change the mode to DELIVERING to complete the delivery of the remaining segments
    const_cast<DeliveryMode&>(getDeliveryMode(deliverer)).setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
    for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
        porting::shared_ptr<Chunk> chunk = makeChunkforisobmff(*seg, segmentCounter, segmentParser, bitrate, isFirst,
                                                               ABR_STREAM_VIDEO, Chunk::SEGMENT_VIDEO_END, extraStreamFlags);
        isFirst = false;
        deliveryQueue.publish(chunk);
    }

    publishEndOfStream();
    // wait for delivery to complete
    EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));

    // And shutdown happily.
    deliverer.shutdown();
}

            /// Starts delivery thread, adds 1 video,1 audio,1 subtitle chunk, changes delivery mode and waits for end of data signalUnpacedDeliverer deliverer
                template<typename T>
                void UnpacedDelivererTest::testdemuxChunkDeliveryWithvideoaudiosubtitles(T& invokedFunctor, bool startDecoder,
                                                                                         bool pesDemux, unsigned int extraStreamFlags) {
                ABR_CIRCULAR_BUFFER_ENTRY entry[3];
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 90 * 10000, ABR_STREAM_VIDEO))
                    (SegmentDetails(2, 10000, 90 * 10000, ABR_STREAM_AUDIO))
                    (SegmentDetails(3, 10000, 90 * 10000, ABR_STREAM_SUBTITLE));

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleTick(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;
                // expect the below callbacks in sequential order
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleDemuxDataAvailable(_,_,_)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA)).InSequence(streamingSequence);

                // then data --------------------------------
                invokedFunctor.setValue(segments[0].pts);

                // Video
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                // first handleData will trigger value set on invokedFunction
                // if amount of data delivered is restricted then more calls will be made which do not invoke function
                if (pesDemux) {
                    // PES DEMUX: Deliveries made of groups of one audio followed by many video. i.e. [A, V, V, V], [A, V, V, V],..
                    // In the entire sequence first audio would not carry any SoC flags, only the first video. The last
                    // video PES would have 'endofchunk'.
                    EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_CLEAR_FLAGS | extraStreamFlags))).Times(1).InSequence(streamingSequence);
                    EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_AT_START_OF_CHUNK | extraStreamFlags))).Times(1).InSequence(streamingSequence);
                    EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_CLEAR_FLAGS | extraStreamFlags))).Times(AtLeast(1)).InSequence(streamingSequence);
                    EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_AT_END_OF_CHUNK | extraStreamFlags))).Times(1).InSequence(streamingSequence);
                } else {
                    // AU DEMUX
                    for (int i=0; i<20; i++) { // 20 'deliveries' made of 3 handleH264Video followed by 1 handleAllPes
                        EXPECT_CALL(mockCallbacks, handleH264Video(_, _, _)).Times(2).InSequence(streamingSequence);
                        Expectation handleH264Video_calls = EXPECT_CALL(mockCallbacks, handleH264Video(_, _, _)).Times(1).InSequence(streamingSequence);
                        EXPECT_CALL(mockCallbacks, handleAllPes(_, _)).Times(AtLeast(1)).After(handleH264Video_calls);
                    }
                }
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);

                // Audio.
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                if (pesDemux) {
                    // This generates only one 'real' segment. So both SoC and EoC are set on the same delivery :o)
                    EXPECT_CALL(mockCallbacks,
                                handleAllPes(_,Eq(ABR_STREAM_INFO_AT_START_OF_CHUNK
                                                  | ABR_STREAM_INFO_AT_END_OF_CHUNK
                                                  | extraStreamFlags))).Times(1).InSequence(streamingSequence);
                } else {
                    EXPECT_CALL(mockCallbacks, handleAllPes(_, _)).Times(AnyNumber()).InSequence(streamingSequence);
                }
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);

                // Subtitle
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleAllPes(_, Eq(ABR_STREAM_INFO_AT_START_OF_CHUNK
                                                  | ABR_STREAM_INFO_AT_END_OF_CHUNK
                                                  | extraStreamFlags))).Times(1).InSequence(streamingSequence);
                // EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);

                // then end of data - ends test --------------------------------

                invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
                EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));

                callbacks._demux._handleTick = &handleDemuxTick;
                if (pesDemux) {
                    callbacks._demux._handleAllPes = (ABR_HANDLE_PES) 1;
                    callbacks._demux._handleH264Video = (ABR_HANDLE_H264_PICTURE) 0;
                }

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                if (startDecoder) {
                    deliverer.handleDecoderStarted();
                }
                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();
                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));

                loadFile("TestData/dash-isobmff/HeatCelticsGame7_5000-Init.mp4", entry[0]);
                porting::shared_ptr<porting::vector<char> > initSeg(new porting::vector<char>);
                initSeg->assign(entry[0].p_buff, entry[0].p_buff + entry[0].buff_length);
                porting::shared_ptr<SegmentParserBase> segmentParser(new IsoBmffSegmentParser(initSeg, deliverer.getChunkSegmenter()));
                loadFile("TestData/dash-isobmff/bbc_bunny_audio/IS.mp4", entry[1]);
                porting::shared_ptr<porting::vector<char> > audinitSeg(new porting::vector<char>);  
                audinitSeg->assign(entry[1].p_buff, entry[1].p_buff + entry[1].buff_length);  
                porting::shared_ptr<SegmentParserBase> audsegmentParser(new IsoBmffSegmentParser(audinitSeg, deliverer.getChunkSegmenter()));
                loadFile("TestData/dash-isobmff/subtitles/init.mp4", entry[2]);
                porting::shared_ptr<porting::vector<char> > subinitSeg(new porting::vector<char>);
                subinitSeg->assign(entry[2].p_buff, entry[2].p_buff + entry[2].buff_length);
                porting::shared_ptr<SegmentParserBase> subsegmentParser(new IsoBmffSegmentParser(subinitSeg, deliverer.getChunkSegmenter()));
                ASSERT_EQ(3u, segments.size());
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                deliveryQueue.setEstimatedSegmentDuration(2000);

                porting::vector<porting::shared_ptr<SegmentParserBase> > parsers
                    = porting::list_of<porting::shared_ptr<SegmentParserBase> > (audsegmentParser) (segmentParser) (subsegmentParser);

                // Change the mode to DELIVERING to complete the delivery of the remaining segments
                const_cast<DeliveryMode&>(getDeliveryMode(deliverer)).setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    if ((seg->stream_type >= ABR_STREAM_AUDIO)
                        && (seg->stream_type <= ABR_STREAM_SUBTITLE)) {
                        porting::shared_ptr<Chunk> chunk = makeChunkforisobmff(*seg, segmentCounter, parsers[seg->stream_type], bitrate, isFirst,
                                                                               seg->stream_type, Chunk::SEGMENT_VIDEO_END, extraStreamFlags);
                        deliveryQueue.publish(chunk);
                    }
                }
                publishEndOfStream();
                // wait for delivery to complete
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));

                // And shutdown happily.
                deliverer.shutdown();
              }

            /// Starts delivery thread, adds 3 chunks, changes delivery mode and waits for end of data signal and then check for the position of the delivered chunk
            template<typename T>
            void UnpacedDelivererTest::testPostionOfDeliveredChunk(T& invokedFunctor,
                                                                   const porting::vector<SegmentDetails> &segments,
                                                                   DeliveryPosition expectedFinalPosition,
                                                                   bool useLDPts) {
                if (!useLDPts) {
                    callbacks._getLastDisplayPts = 0;
                }

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA)).Times(1);
                EXPECT_CALL(mockCallbacks, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY)).Times(1);
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;

                // first, we get a start-of-data callback
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready
                // change delivery mode when we get the streaming ready callback
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
                // then delivery mode changes
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);

                // then data
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    if (seg->missing) {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                    }
                    else {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                        invokedFunctor.setValue(seg->pts);
                        // first handleData will trigger value set on invokedFunction
                        // if amount of data delivered is restricted then more calls will be made which do not invoke function
                        EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(invokedFunctor));

                        EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence).WillOnce(Invoke(waiter));
                    }
                }
                // then end of data - ends test
                invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration );

                EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));
                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                if (!useLDPts) {
                    deliverer.handleDecoderStarted();
                }

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                ASSERT_EQ(3u, segments.size());
                CircularBufferTestCleanup cb[4];
                CircularBufferTestCleanup* circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    if (seg->missing) {
                        ++circularBuffer;
                    }

                    deliveryQueue.publish(chunk);
                }
                publishEndOfStream();

                porting::sleep(1000);

                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));
                }
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));

                // Check the postion of delivered data
                checkPosition(deliverer.getPositionOfDeliveredData(), expectedFinalPosition);

                // And shutdown happily.
                deliverer.shutdown();
            }

            /// Starts delivery thread, adds 3 chunks, changes delivery mode and waits for end of data signalUnpacedDeliverer deliverer
            template<typename T>
            void UnpacedDelivererTest::testChunkDelivery(T& invokedFunctor, bool startDecoder) {
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 90 * 10000))
                    (SegmentDetails(2, 10000, 90 * 20000))
                    (SegmentDetails(3, 10000, 90 * 30000));

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;

                // first, we get a start-of-data callback
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready
                // change delivery mode when we get the streaming ready callback
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
                // then delivery mode changes
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);

                // then data
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    if (seg->missing) {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                    }
                    else {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                        invokedFunctor.setValue(seg->pts);
                        // first handleData will trigger value set on invokedFunction
                        // if amount of data delivered is restricted then more calls will be made which do not invoke function
                        EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence).WillRepeatedly(InvokeWithoutArgs(InvokeOnce<T>(invokedFunctor)));
                        EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                    }
                }
                // then end of data - ends test
                invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
                EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                if (startDecoder) {
                    deliverer.handleDecoderStarted();
                }

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                ASSERT_EQ(3u, segments.size());
                CircularBufferTestCleanup cb[4];
                CircularBufferTestCleanup *circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    if (seg->missing) {
                        ++circularBuffer;
                    }

                    deliveryQueue.publish(chunk);
                }

                publishEndOfStream();
                // wait for delivery to complete
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));

                // And shutdown happily.
                deliverer.shutdown();
            }

            /// Starts delivery thread, adds chunks (with consecitive missing), changes delivery mode and waits for end of data signal
            template<typename T>
            void UnpacedDelivererTest::testMissingChunksDelivery(T& invokedFunctor, const porting::vector<SegmentDetails>& segments, CircularBufferTestCleanup* cb, Chunk::ChunkType chunkType) {

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                publishDataWithMissingChunks(invokedFunctor, chunkType, deliverer, segments, cb);

                waiter.timedWait(TestWaitTimeout);
                // We are now at the end of the 1st segment, time to cue the decoder underflow.
                deliverer.handleUnderflow();

                int missingChunkCount = 0;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    if (seg->missing)
                    {
                        missingChunkCount++;
                    }
                }

                for (int i = 0; i < 20* missingChunkCount; ++i) {
                    testSystemCounter.set(testSystemCounter.get() + 500);
                    waiter.timedWait(5);
                }

                if (chunkType == Chunk::SEGMENT_AUDIO) {
                    waiter.timedWait(TestWaitTimeout);
                } else {
                    EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));
                }

                // And shutdown happily.
                deliverer.shutdown();

            }

            /// Tests re-synchronisation
            template<typename T>
            void UnpacedDelivererTest::testResync(T& invokedNormalFunctor, T& invokedResyncFunctor, bool startDecoder) {
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 90 * 10000))
                    (SegmentDetails(2, 10000, 90 * 20000))
                    (SegmentDetails(3, 10000, 90 * 30000))
                    (SegmentDetails(4, 10000, 90 * 30000));

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;

                // first, we get a start-of-data callback
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready
                // change delivery mode when we get the streaming ready callback
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
             
                // First 2 segments should be deliverered normally. When the second is delivered change the mode to NOT_DELIVERING
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.begin() + 2; ++seg) {
                    if (seg->missing) {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                    }
                    else {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                        invokedNormalFunctor.setValue(seg->pts);
                        if (seg == segments.begin() + 1) {
                            EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(invokedResyncFunctor));
                            EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                        }
                        else {
                            EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(invokedNormalFunctor));
                            EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                        }
                    }
                }

                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence);

                // Now we should deliver the last 2 segments that were kept in a temporary list
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin() + 2; seg != segments.end(); ++seg) {
                    if (seg->missing) {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                    }
                    else {
                        EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                        invokedNormalFunctor.setValue(seg->pts);
                        EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(invokedNormalFunctor));
                        EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                    }
                }

                // then end of data - ends test
                invokedNormalFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
                EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedNormalFunctor), Invoke(waiter)));

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                if (startDecoder) {
                    deliverer.handleDecoderStarted();
                }

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                ASSERT_EQ(4u, segments.size());
                CircularBufferTestCleanup cb[4];
                CircularBufferTestCleanup *circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    if (seg->missing) {
                        ++circularBuffer;
                    }

                    deliveryQueue.publish(chunk);
                }

                publishEndOfStream();
                // wait for all the segments to be handled
                porting::sleep(10000);

                // Change the mode to NOT_DELIVERING in order for the deliverer to receive the streaming ready callback
                // and copy the segments that are currently being kept in temporary list to the normal queue
                const_cast<DeliveryMode&>(deliverer.m_deliveryMode).setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, false);
                // wait for deliverer to handle the delivery mode change and raise the streaming ready callback
                porting::sleep(5000);

                // Change the mode to DELIVERING to complete the delivery of the remaining segments
                const_cast<DeliveryMode&>(deliverer.m_deliveryMode).setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
                // wait for delivery to complete
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));

                // And shutdown happily.
                deliverer.shutdown();
            }

            /// Starts delivery thread, adds 5 chunks, does not change delivery mode, waits for chunks to be discarded and new streaming ready calls to be made
            template<typename T>
            void UnpacedDelivererTest::testChunkDiscardWithoutAbrStart(T& invokedFunctor, bool startDecoder) {
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 90 * 10000))
                    (SegmentDetails(2, 10000, 90 * 20000))
                    (SegmentDetails(3, 10000, 90 * 30000))
                    (SegmentDetails(4, 10000, 90 * 40000))
                    (SegmentDetails(5, 10000, 90 * 50000));

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;

                // first, we get a start-of-data callback
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready
                // will not change mode for first 2 calls
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence);
                // change delivery mode when we get the third streaming ready callback
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
                // then delivery mode changes
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);

                // then data
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    if (seg->id >= 3) {
                        if (seg->missing) {
                            EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                        } else {
                            EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                            invokedFunctor.setValue(seg->pts);
                            EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(invokedFunctor));
                            EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                        }
                    }
                }
                // then end of data - ends test
                invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
                EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));

                // segments are only discarded for LIVE streams
                deliveryQueue.setIsLive(true);

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                                                               dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                if (startDecoder) {
                    deliverer.handleDecoderStarted();
                }

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                ASSERT_EQ(5u, segments.size());
                CircularBufferTestCleanup cb[6];
                CircularBufferTestCleanup *circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    if (seg->missing) {
                        ++circularBuffer;
                    }

                    deliveryQueue.publish(chunk);
                }

                publishEndOfStream();
                // wait for delivery to complete, while advancing time at four times real speed
                int counter = 0;
                while (++counter < 30) {
                    this->testSystemCounter.set(4 * counter * MILLISECONDS_IN_SECOND);
                    if (waiter.timedWait(MILLISECONDS_IN_SECOND)) {
                        break;
                    }
                }
                EXPECT_TRUE(waiter.isSignalled());

                // And shutdown happily.
                deliverer.shutdown();
            }
            
            /// Starts delivery thread, adds 3 chunks (1 missing), changes delivery mode and waits for end of data signal
            template<typename T>
            void UnpacedDelivererTest::testdemuxMissingChunkDelivery(T& invokedFunctor, bool startDecoder, Chunk::ChunkType chunkType) {
                ABR_CIRCULAR_BUFFER_ENTRY entry[2];
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleTick(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));
                EXPECT_CALL(mockCallbacks, handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA)).Times(2);
                /*For missing chunk empty buffer notification will be called*/
                EXPECT_CALL(mockCallbacks, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY)).Times(1);

                ::testing::Sequence streamingSequence;
                
                // expect the below callbacks in sequential order
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleDemuxDataAvailable(_,_,_)).InSequence(streamingSequence);

                if (chunkType != Chunk::SEGMENT_AUDIO) {
                    // then data
                    for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                        if (seg->missing) {
                            EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);
                        }
                        else {
                            EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                            invokedFunctor.setValue(seg->pts);
                            // first handleData will trigger value set on invokedFunction
                            // if amount of data delivered is restricted then more calls will be made which do not invoke function
                            EXPECT_CALL(mockCallbacks, handleH264Video(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence).WillRepeatedly(InvokeWithoutArgs(InvokeOnce<T>(invokedFunctor)));
                            EXPECT_CALL(mockCallbacks, handleAllPes(_, _)).Times(AnyNumber());
                            EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                        }
                    }
                    // then end of data - ends test
                    invokedFunctor.setValue(segments.back().pts + 90 * segments.back().duration);
                    EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(invokedFunctor), Invoke(waiter)));
                }
                callbacks._demux._handleTick = &handleDemuxTick;

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                if (startDecoder) {
                    deliverer.handleDecoderStarted();
                }

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                loadFile("TestData/dash-isobmff/HeatCelticsGame7_5000-Init.mp4", entry[0]);
                porting::shared_ptr<porting::vector<char> > initSeg(new porting::vector<char>);
                initSeg->assign(entry[0].p_buff, entry[0].p_buff + entry[0].buff_length);
                porting::shared_ptr<SegmentParserBase> segmentParser(new IsoBmffSegmentParser(initSeg, deliverer.getChunkSegmenter()));

                ASSERT_EQ(3u, segments.size());
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                // Change the mode to DELIVERING to complete the delivery of the remaining segments
                const_cast<DeliveryMode&>(getDeliveryMode(deliverer)).setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunkforisobmff(*seg, segmentCounter, segmentParser, bitrate, isFirst);
                    isFirst = false;
                    deliveryQueue.publish(chunk);
                }

                publishEndOfStream();
                // wait for delivery to complete

                waiter.timedWait(TestWaitTimeout);
                // We are now at the end of the 1st segment, time to cue the decoder underflow.
                deliverer.handleUnderflow();

                for (int i = 0; i < 20; ++i) {
                    testSystemCounter.set(testSystemCounter.get()+500);
                    waiter.timedWait(5);
                }

                if (chunkType == Chunk::SEGMENT_AUDIO) {
                    waiter.timedWait(TestWaitTimeout);
                } else {
                    EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));
                }
                // And shutdown happily.
                deliverer.shutdown();
            }

            /// These are ported test Scenario from PacedDelivererTest::checkDurationOfDeliveredData
            ////CheckTimeDuration of chunks

            TEST_F(UnpacedDelivererTest, testCheckPositionOfDeliveredChunkWithLastDisplayedPts) {
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(100, 10000, 90 * 10000))
                    (SegmentDetails(200, 10000, 90 * 20000))
                    (SegmentDetails(150, 10000, 90 * 30000));
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                DeliveryPosition finalPos = makeDeliveryPosition(150, 3*10000, 3*10000, 0);

                testPostionOfDeliveredChunk(setLastDisplayedPts, segments, finalPos, true);
            }

            TEST_F(UnpacedDelivererTest, testCheckPositionOfDeliveredChunkWithoutLastDisplayedPts) {
                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(100, 10000, 90 * 10000))
                    (SegmentDetails(200, 10000, 90 * 20000))
                    (SegmentDetails(150, 10000, 90 * 30000));
                const porting::vector<AbsoluteTimeValue> timeUpdates = porting::list_of<AbsoluteTimeValue>
                    (0) (10000) (20000) (30000) (40000);

                MoveTimeThroughValues timeListExcursion(testSystemCounter, timeUpdates);
                DeliveryPosition finalPos = makeDeliveryPosition(150, 3*10000, 3*10000, 0);

                testSystemCounter.setLastPtsCallbackAvailable(false);
                testPostionOfDeliveredChunk(timeListExcursion.cursor(), segments, finalPos, false);
            }

            /// Starts delivery thread and stops it
            TEST_F(UnpacedDelivererTest, testStartAndShutdown) {

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_));
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter, dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                // And shutdown happily.
                deliverer.shutdown();
            }

            /// Starts delivery thread, changes delivery mode and stops
            TEST_F(UnpacedDelivererTest, testStartWaitForContentAndShutdown) {

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_));
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).Times(1).WillOnce(InvokeWithoutArgs(waiter));
                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter, dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                // Move from discarding to running should not stop us!
                EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED, dm.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, true));

                // delivery mode change notification is asynchronous, wait for it to be signalled
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));
                // And shutdown happily.
                deliverer.shutdown();
            }

            TEST_F(UnpacedDelivererTest, testChunkDeliveryWithLastDisplayedPts) {

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testChunkDelivery(setLastDisplayedPts, false);
            }

            TEST_F(UnpacedDelivererTest, testChunkDeliveryWithoutLastDisplayedPts) {
                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testChunkDelivery(setClock, true);
            }

            TEST_F(UnpacedDelivererTest, testChunkDeliveryWithRestrictedDeliverySizeWithLastDisplayedPts) {
                sessionConfig.sessionConfig._maxDeliveryPerHandleData = 188 * 10;
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testChunkDelivery(setLastDisplayedPts, false);
            }

            TEST_F(UnpacedDelivererTest, testChunkDeliveryWithRestrictedDeliverySizeWithoutLastDisplayedPts) {
                sessionConfig.sessionConfig._maxDeliveryPerHandleData = 188 * 10;
                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testChunkDelivery(setClock, true);
            }

            /// These are ported test Scenario from SegmentDelivererTest
            ////Check InitialMissingChunk
            TEST_F(UnpacedDelivererTest, testInitialMissingChunkDeliveryWithLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000))
                    (SegmentDetails(2, 10000, 90 * 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[3];

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testMissingChunksDelivery(setLastDisplayedPts, segments, cb);
            }

            TEST_F(UnpacedDelivererTest, testInitialMissingChunkDeliveryWithoutLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000))
                    (SegmentDetails(2, 10000, 90 * 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[3];

                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testMissingChunksDelivery(setClock, segments, cb);
            }

            ////Check MultipleInitialMissingChunk
            TEST_F(UnpacedDelivererTest, testMultipleInitialMissingChunksDeliveryWithLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000, 90 * 10000))
                    (SegmentDetails(4, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[4];

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testMissingChunksDelivery(setLastDisplayedPts, segments, cb);
            }

            TEST_F(UnpacedDelivererTest, testMultipleInitialMissingChunksDeliveryWithoutLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000, 90 * 10000))
                    (SegmentDetails(4, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[4];

                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testMissingChunksDelivery(setClock, segments, cb);
            }

            ////Check MissingChunk
            TEST_F(UnpacedDelivererTest, testMissingChunkDeliveryWithLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[3];

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testMissingChunksDelivery(setLastDisplayedPts, segments, cb);
            }

            TEST_F(UnpacedDelivererTest, testMissingChunkDeliveryWithoutLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[3];

                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testMissingChunksDelivery(setClock, segments, cb);
            }

            ////Check MultipleMissingChunk
            TEST_F(UnpacedDelivererTest, testMultipleMissingChunksDeliveryWithLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000))
                    (SegmentDetails(4, 10000, 90 * 30000));
                CircularBufferTestCleanup cb[4];

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testMissingChunksDelivery(setLastDisplayedPts, segments, cb);
            }

            TEST_F(UnpacedDelivererTest, testMultipleMissingChunksDeliveryWithoutLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000))
                    (SegmentDetails(4, 10000, 90 * 30000));
                CircularBufferTestCleanup cb[4];

                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testMissingChunksDelivery(setClock, segments, cb);
            }

            TEST_F(UnpacedDelivererTest, testMissingAudioChunkDeliveryWithLastDisplayedPts) {

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                CircularBufferTestCleanup cb[3];

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testMissingChunksDelivery(setLastDisplayedPts, segments,cb, Chunk::SEGMENT_AUDIO);
            }

            TEST_F(UnpacedDelivererTest, testChunkDeliveryWithLastDisplayedPtsAndResync) {

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                SetLastDisplayedPts setLastDisplayedPtsAndResync(testSystemCounter, dm, true);
                testResync(setLastDisplayedPts, setLastDisplayedPtsAndResync, false);
            }

            TEST_F(UnpacedDelivererTest, testChunkDeliveryWithoutLastDisplayedPtsAndResync) {
                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                SetClock setClockAndResync(testSystemCounter, dm, true);
                testResync(setClock, setClockAndResync, true);
            }

            TEST_F(UnpacedDelivererTest, testChunkDiscardWithoutAbrStart) {

                testSystemCounter.setLastPtsCallbackAvailable(false);
                SetClock setClock(testSystemCounter, dm);
                testChunkDiscardWithoutAbrStart(setClock, true);
            }

            TEST_F(UnpacedDelivererTest, testResyncWithMissingChunk) {

                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                SetLastDisplayedPts setLastDisplayedPtsAndResync(testSystemCounter, dm, true);

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 90 * 10000))
                    (SegmentDetails(2, 10000, 90 * 20000))
                    (SegmentDetails(3, 10000, 90 * 30000))
                    (SegmentDetails(4, 10000, 90 * 30000));

                using namespace ::testing;
                EXPECT_CALL(mockCallbacks, handleStatistics(_)).Times(AnyNumber());
                EXPECT_CALL(mockCallbacks, handleFlushChunkTokens(NULL, 0)).Times(AtMost(1));

                ::testing::Sequence streamingSequence;

                // first, we get a start-of-data callback
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready
                // change delivery mode when we get the streaming ready callback
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));

                // First 2 segments should be deliverered normally. When the second is delivered change the mode to NOT_DELIVERING
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.begin() + 2; ++seg) {
                    EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                    setLastDisplayedPts.setValue(seg->pts);
                    EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(setLastDisplayedPts));
                    EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                }

                // then expect startOfChunk for the missing chunk
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(NULL)).InSequence(streamingSequence);

                // now handleStreamingReady because of the end of the resync mode
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence);

                // Now we should deliver the last 2 segments that were kept in a temporary list
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin() + 2; seg != segments.end(); ++seg) {
                    EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                    setLastDisplayedPts.setValue(seg->pts);
                    EXPECT_CALL(mockCallbacks, handleData(_, _, _)).InSequence(streamingSequence).WillOnce(InvokeWithoutArgs(setLastDisplayedPts));
                    EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);
                }

                // then end of data - ends test
                setLastDisplayedPts.setValue(segments.back().pts + 90 * segments.back().duration);
                EXPECT_CALL(mockCallbacks, handleEndOfData()).InSequence(streamingSequence).WillOnce(DoAll(InvokeWithoutArgs(setLastDisplayedPts), Invoke(waiter)));

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);

                deliverer.start();

                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                ASSERT_EQ(4u, segments.size());
                CircularBufferTestCleanup cb[5];
                CircularBufferTestCleanup *circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;

                // only publish the first 2 chunks
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.begin() + 2; ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    deliveryQueue.publish(chunk);
                }

                // wait for the first 2 segments to be handled
                porting::sleep(5000);

                // handle a missing chunk
                SegmentDetails missingSegmentDetails(5, 10000); // create a missing one
                porting::shared_ptr<Chunk> missingChunk = makeChunk(missingSegmentDetails, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                TsSegment missingSegment(0, 0, TsSegment::Timestamp(true, iso13818_1::PCR(100)), 
                    true, false, Segment::NORMAL);
                missingSegment.setChunk(missingChunk);
                handleMissingSegment(deliverer, missingSegment);

                // change delivery mode to resync
                const_cast<DeliveryMode&>(getDeliveryMode(deliverer)).setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, false);

                // wait a little bit so resync state in deliverer can handle the handling of missing chunk
                porting::sleep(5000);

                // now publish the last 2 chunks
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin() + 2; seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    deliveryQueue.publish(chunk);
                }

                publishEndOfStream();

                // Change the mode to NOT_DELIVERING in order for the deliverer to receive the streaming ready callback
                // and copy the segments that are currently being kept in temporary list to the normal queue
                const_cast<DeliveryMode&>(getDeliveryMode(deliverer)).setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, false);
                // wait for deliverer to handle the delivery mode change and raise the streaming ready callback
                porting::sleep(5000);

                // Change the mode to DELIVERING to complete the delivery of the remaining segments
                const_cast<DeliveryMode&>(getDeliveryMode(deliverer)).setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false);
                // wait for delivery to complete
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));

                // And shutdown happily.
                deliverer.shutdown();
            }

            /**
             * Two tests, one with Last displayed PTS (like STB), one without (like desktop).
             * Ensure that we dont class content as being consumed until we either receive:
             *  i) the HandleDecoderStarted API call
             *  i) Changing PTS values.
             */

            // Buffer level should not drain until decoderStart is called
            TEST_F(UnpacedDelivererTest, NoPTSDelayedStart) {
                callbacks._getLastDisplayPts = 0;
                testSystemCounter.setLastPtsCallbackAvailable(false);
                using namespace ::testing;
                Sequence streamingSequence;

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);
                deliverer.start();

                // Mimic start of content fetching
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready which will fake the trigger of AbrStart by 
                // changing the  delivery mode to delivering
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence)
                    .WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
                // ...which then triggers the status notification:
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);

                // Deliver some data out
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                // first handleData will trigger value set on invokedFunction
                // if amount of data delivered is restricted then more calls will be made which do not invoke function
                EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence)
                    .WillOnce(DoAll(InvokeWithoutArgs(BufferLevelChecker(bandwidthPolicy, 10000))
                    , InvokeWithoutArgs(moveTimeOneSecond(testSystemCounter))));

                // deliver another segment after a delay, and ensure both segments are fully in the buffer
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                // first handleData will trigger value set on invokedFunction
                // if amount of data delivered is restricted then more calls will be made which do not invoke function
                EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence)
                    .WillOnce(DoAll(InvokeWithoutArgs(BufferLevelChecker(bandwidthPolicy, 20000))
                    // mimic the prefill buffer being satisfied, and state that the decoders have been started!
                    ,Invoke(startDecoder(deliverer))
                    ,InvokeWithoutArgs(moveTimeOneSecond(testSystemCounter)))); // this will allow the buffer to drain, as we have now started


                // call start, and receive data
                // deliver another segment after a delay, and ensure both segments are fully in the buffer
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence)
                    .WillOnce(DoAll(InvokeWithoutArgs(BufferLevelChecker(bandwidthPolicy, 29000))
                    , InvokeWithoutArgs(waiter)));
                EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000, 90 * 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                CircularBufferTestCleanup cb[3];
                CircularBufferTestCleanup* circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    deliveryQueue.publish(chunk);

                    // mimic some download time
                    porting::sleep(1000);
                }

                // wait for test to complete
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));
                deliverer.shutdown();
            }

            // Buffer level should not drain until we recieve changing PTS's from the callback.
            TEST_F(UnpacedDelivererTest, LDPTSpresentDelayedStart) {
                using namespace ::testing;
                Sequence streamingSequence;

                UnpacedDeliverer deliverer(NULL, callbacks, sessionConfig, testSystemCounter, testSystemCounter,
                    dm, bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, mockCallbacks);

                checkPosition(deliverer.getPositionOfDeliveredData(), -1, 0, 0, 0);
                deliverer.start();

                // Mimic start of content fetching
                EXPECT_CALL(mockCallbacks, handleStartOfData()).InSequence(streamingSequence);
                // then streaming ready which will fake the trigger of AbrStart by 
                // changing the  delivery mode to delivering
                EXPECT_CALL(mockCallbacks, handleStreamingReady(_, _, _)).InSequence(streamingSequence)
                    .WillOnce(InvokeWithoutArgs(DeliveryChanger(dm, ABR_DELIVERY_MODE_DELIVERING)));
                // ...which then triggers the status notification:
                EXPECT_CALL(mockCallbacks, handleDeliveryModeChangeCompleteNotification(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING)).InSequence(streamingSequence);

                SetLastDisplayedPts ldpts(testSystemCounter, dm);
                ldpts.setValue(0);

                // Deliver some data out
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                // first handleData will trigger value set on invokedFunction
                // if amount of data delivered is restricted then more calls will be made which do not invoke function
                EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence)
                    .WillOnce(DoAll(InvokeWithoutArgs(ldpts), InvokeWithoutArgs(BufferLevelChecker(bandwidthPolicy, 10000))));

                ldpts.setValue(90000);
                // deliver another segment after a delay, and ensure both segments are fully in the buffer
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence);
                // first handleData will trigger value set on invokedFunction
                // if amount of data delivered is restricted then more calls will be made which do not invoke function
                EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence)
                    .WillOnce(DoAll(InvokeWithoutArgs(BufferLevelChecker(bandwidthPolicy, 20000))
                        // mimic the prefill buffer being satisfied, and state that the decoders have been started!
                        , InvokeWithoutArgs(ldpts))); // this will allow the buffer to drain, as we have now started


                    // call start, and receive data
                    // deliver another segment after a delay, and ensure both segments are fully in the buffer
                EXPECT_CALL(mockCallbacks, handleStartOfChunk(_)).InSequence(streamingSequence)
                    .WillOnce(DoAll(InvokeWithoutArgs(BufferLevelChecker(bandwidthPolicy, 29000))
                        , InvokeWithoutArgs(waiter)));
                EXPECT_CALL(mockCallbacks, handleData(_, _, _)).Times(AtLeast(1)).InSequence(streamingSequence);
                EXPECT_CALL(mockCallbacks, handleEndOfChunk()).InSequence(streamingSequence);

                const porting::vector<SegmentDetails> segments = porting::list_of<SegmentDetails>
                    (SegmentDetails(1, 10000, 0))
                    (SegmentDetails(2, 10000, 90 * 10000))
                    (SegmentDetails(3, 10000, 90 * 20000));
                porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 1, 0));
                porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(deliverer.getChunkSegmenter()));
                CircularBufferTestCleanup cb[3];
                CircularBufferTestCleanup* circularBuffer = cb;
                bool isFirst = true;
                const BitsPerSecond bitrate = 1000000;
                for (porting::vector<SegmentDetails>::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                    porting::shared_ptr<Chunk> chunk = makeChunk(*seg, segmentCounter, segmentParser, circularBuffer++, bitrate, isFirst);
                    isFirst = false;
                    deliveryQueue.publish(chunk);

                    // mimic some download time
                    porting::sleep(1000);
                }

                // wait for test to complete
                EXPECT_TRUE(waiter.timedWait(TestWaitTimeout));
                deliverer.shutdown();
            }

            TEST_F(UnpacedDelivererTest, testdemuxChunkDeliveryWithLastDisplayedPtsPES) {
                // Additionally checks propogation of stream flag bits set in a Chunk object down
                // to the PES objects made from it.
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testdemuxChunkDelivery(setLastDisplayedPts, false, true, ABR_STREAM_INFO_LAST_OF_A_PERIOD);
            }

            TEST_F(UnpacedDelivererTest, testdemuxChunkDeliveryWithLastDisplayedPtsAU) {
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testdemuxChunkDelivery(setLastDisplayedPts, false, false);
            }
            
            TEST_F(UnpacedDelivererTest, testdemuxChunkDeliveryWithvideoaudiosubtitlePES) {
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testdemuxChunkDeliveryWithvideoaudiosubtitles(setLastDisplayedPts, false, true, ABR_STREAM_INFO_LAST_OF_A_PERIOD);
            }
            
            TEST_F(UnpacedDelivererTest, testdemuxChunkDeliveryWithvideoaudiosubtitleAU) {
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testdemuxChunkDeliveryWithvideoaudiosubtitles(setLastDisplayedPts, false, false);
            }

            TEST_F(UnpacedDelivererTest, testdemuxMissingChunkDeliveryWithLastDisplayedPts) {
                SetLastDisplayedPts setLastDisplayedPts(testSystemCounter, dm);
                testdemuxMissingChunkDelivery(setLastDisplayedPts, false);
            }

        } // namespace unpaced
    } // namespace deliverer
} // namespace abr

