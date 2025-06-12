/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "UnpacedDeliverer.h"

#include "MockCallbacks.h"
#include "FakeDeliveryQueue.h"

#include "StreamStatistics.h"
#include "TSSegmentParser.h"
#include "AudioSegmentParser.h"
#include "DownloadableSegment.h"
#include "IsoBmffSegmentParser.h"


namespace abr {
    namespace deliverer {
        namespace unpaced {

            struct Catcher : public ConsumerStatusCallback {
                virtual void handleStatusNotification(const ABR_STATUS status) {
                    m_last = status;
                }
                virtual void handleStatistics(ABR_FEEDBACK_DETAIL& feedback) {
                }
                virtual int checkUrlProximity(const char* url, int* localThreshold) {
                    return 0;
                }
                virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
                    return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
                }
                ABR_STATUS m_last;
                Catcher() : m_last(ABR_STATUS_NOT_A_PROBLEM) {
                }
                virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {}
            } myCatcher;

            /// No test will take longer than this duration
            static const DurationMs TestWaitTimeout = 10 * MILLISECONDS_IN_SECOND;

            /// Helper to provide the last display pts
            class TestSystemCounter : public SystemCounterCallback, public BaseSystemCounter
            {
                ABR_PTS_90_KHZ m_pts;
                AbsoluteTimeValue m_clock;
                bool m_getLastPtsCallbackAvailable;
            public:
                TestSystemCounter(bool getLastPtsCallbackAvailable = true)
                    : m_pts(ABR_PTS_90_KHZ_UNDEFINED)
                    , m_clock(0)
                    , m_getLastPtsCallbackAvailable(getLastPtsCallbackAvailable) {}

                bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) {
                    lastDisplayPts = m_pts;
                    return m_getLastPtsCallbackAvailable;
                }

                void setLastDisplayPts(ABR_PTS_90_KHZ pts) { m_pts = pts; }

                /// @see {BaseSystemCounter::get}
                AbsoluteTimeValue get(const bool requestSystemClock = false) {
                    return m_clock;
                }

                void set(AbsoluteTimeValue clockVal) { m_clock = clockVal; }

                void setLastPtsCallbackAvailable(bool available) {
                    m_getLastPtsCallbackAvailable = available;
                }

                bool getLastPtsCallbackAvailable() {
                    return m_getLastPtsCallbackAvailable;
                }
            };

            /// helper that frees the circular buffer data
            class CircularBufferTestCleanup
            {
            public:
                CircularBufferTestCleanup() : m_buf() {}
                CircularBufferTestCleanup(ABR_CIRCULAR_BUFFER_ENTRY buffer) : m_buf(buffer) {}
                ~CircularBufferTestCleanup() {
                    free(m_buf.p_buff);
                    m_buf.p_buff = NULL;
                    free(m_buf.p_buff_aux);
                    m_buf.p_buff_aux = NULL;
                }
                operator ABR_CIRCULAR_BUFFER_ENTRY&() { return m_buf; }
            private:
                ABR_CIRCULAR_BUFFER_ENTRY m_buf;

                CircularBufferTestCleanup(const CircularBufferTestCleanup&);
                CircularBufferTestCleanup& operator=(const CircularBufferTestCleanup&);
            };

            /// Helper that pauses the test until the functor is signalled
            class WaitUntilExecuted
            {
                class SignalDetails : private porting::noncopyable
                {
                    porting::mutex m_mutex;
                    porting::condition m_condition;
                    Primitive<bool> m_signalled;
                public:
                    void signal() {
                        porting::mutex::scoped_lock lock(m_mutex);
                        m_signalled = true;
                        m_condition.notify_all();
                    }
                    bool wait(DurationMs timeout = 0) {
                        porting::mutex::scoped_lock lock(m_mutex);
                        bool completed = false;
                        if (timeout == 0) {
                            m_condition.wait(lock, porting::make_until_true(m_signalled));
                            completed = true;
                        }
                        else {
                            completed = m_condition.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(m_signalled));
                        }
                        return completed;
                    }

                    bool isSignalled() {
                        porting::mutex::scoped_lock lock(m_mutex);
                        return m_signalled;
                    }
                };

                porting::shared_ptr<SignalDetails> m_details;
            public:
                WaitUntilExecuted() : m_details(new SignalDetails) {}
                ~WaitUntilExecuted() {}
                WaitUntilExecuted(const WaitUntilExecuted& o) : m_details(o.m_details) {}

                void operator()() {
                    m_details->signal();
                }

                bool timedWait(DurationMs timeout = 0) {
                    return m_details->wait(timeout);
                }

                bool isSignalled() {
                    return m_details->isSignalled();
                }
            };

            /// Functor that changes the delivery mode when called
            class DeliveryChanger
            {
                DeliveryMode& m_dm;
                ABR_DELIVERY_MODE m_newMode;
            public:
                DeliveryChanger(DeliveryMode &deliveryMode, ABR_DELIVERY_MODE newMode)
                    : m_dm(deliveryMode)
                    , m_newMode(newMode) {}

                void operator()() {
                    // Move from discarding to running should not stop us!
                    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED, m_dm.setDeliveryMode(m_newMode, false));
                }
            };

            class startDecoder{
                UnpacedDeliverer& m_ud;
            public:
                startDecoder(UnpacedDeliverer& ud) :
                    m_ud(ud) {
                }
                void operator()() {
                    LOG_MESSAGE("Triggering decoder start");
                    m_ud.handleDecoderStarted();
                }

            };

            class BufferLevelChecker {
                BandwidthPolicy& m_bwp;
                DurationMs m_expectedBufferDuration;
            public:
                BufferLevelChecker(BandwidthPolicy& bandwidthPolicy, DurationMs expectedBufferDuration):
                    m_bwp(bandwidthPolicy),
                    m_expectedBufferDuration(expectedBufferDuration){
                }
                void operator()() {
                    EXPECT_EQ(m_expectedBufferDuration, m_bwp.getBufferDuration());
                }
            };

            class moveTimeOneSecond {
                TestSystemCounter& m_sc;
            public:
                moveTimeOneSecond(TestSystemCounter& sc) : m_sc(sc) {}
                void operator()() {
                    m_sc.set(m_sc.get() + 1000);
                }

            };

            class MoveTimeThroughValues {
            public:
                class Cursor {
                public:
                    Cursor(TestSystemCounter& sc,
                           porting::vector<AbsoluteTimeValue>::const_iterator &begin,
                           porting::vector<AbsoluteTimeValue>::const_iterator &end) : m_sc(sc), m_it(begin), m_end(end) {}
                    void update(porting::vector<AbsoluteTimeValue>::const_iterator s,
                                porting::vector<AbsoluteTimeValue>::const_iterator e) { m_it = s, m_end = e; }
                    void setValue(porting::uint64_t v) { }; // For compatibility with many other functors.
                    void operator()() {
                        if (m_it != m_end) {
                            m_sc.set(*m_it);
                            ++m_it;
                        } else {
                            LOG_WARNING("moveTimeThroughValues: running off the edge.");
                        }
                    }

                private:
                    TestSystemCounter& m_sc;
                    porting::vector<AbsoluteTimeValue>::const_iterator& m_it;
                    porting::vector<AbsoluteTimeValue>::const_iterator& m_end;
                };

                MoveTimeThroughValues(TestSystemCounter& sc, const porting::vector<AbsoluteTimeValue> &timeValues)
                    : m_it(timeValues.begin()), m_end(timeValues.end()), m_callable(sc, m_it, m_end) {}

                Cursor& cursor() {
                    return m_callable;
                }

            private:
                porting::vector<AbsoluteTimeValue>::const_iterator m_it;
                porting::vector<AbsoluteTimeValue>::const_iterator m_end;
                Cursor m_callable;
            };

            class SetLastDisplayedPts
            {
                TestSystemCounter& m_sc;
                DeliveryMode& m_deliveryMode;
                Primitive<bool, false> m_resync;
                ABR_PTS_90_KHZ m_pts;
            public:
                SetLastDisplayedPts(TestSystemCounter &sc, DeliveryMode& deliveryMode, bool resync = false)
                    : m_sc(sc), m_deliveryMode(deliveryMode), m_resync(resync) {}

                void setValue(ABR_PTS_90_KHZ pts) { m_pts = pts; }

                void operator()() {
                    m_sc.setLastDisplayPts(m_pts);
                    if (m_resync) {
                        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, false);
                    }
                }
            };

            /// Functor that sets the clock
            class SetClock
            {
                TestSystemCounter& m_sc;
                DeliveryMode& m_deliveryMode;
                Primitive<bool, false> m_resync;
                AbsoluteTimeValue m_clock;
            public:
                SetClock(TestSystemCounter &sc, DeliveryMode& deliveryMode, bool resync = false)
                    : m_sc(sc), m_deliveryMode(deliveryMode), m_resync(resync) {}

                void setValue(AbsoluteTimeValue clock) { m_clock = clock; }

                void operator()() {
                    // m_sc.set(m_clock);
                    if (m_resync) {
                        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, false);
                    }
                }
            };

            /// Helper for constructing segments
            struct SegmentDetails
            {
                int id;
                DurationMs duration;
                bool missing;
                ABR_PTS_90_KHZ pts;
                ABR_STREAM_TYPE stream_type;

                SegmentDetails() : id(-1), duration(0), missing(true), pts(ABR_PTS_90_KHZ_UNDEFINED),stream_type(ABR_STREAM_VIDEO) {}

                SegmentDetails(int segId, DurationMs segDuration, ABR_PTS_90_KHZ segPts) : id(segId), duration(segDuration), missing(false), pts(segPts),stream_type(ABR_STREAM_VIDEO) {}
                SegmentDetails(int segId, DurationMs segDuration) : id(segId), duration(segDuration), missing(true), pts(ABR_PTS_90_KHZ_UNDEFINED),stream_type(ABR_STREAM_VIDEO) {}
                SegmentDetails(int segId, DurationMs segDuration, ABR_PTS_90_KHZ segPts,ABR_STREAM_TYPE streamtype) : id(segId), duration(segDuration), missing(false), pts(segPts),stream_type(streamtype) {}
            };

            struct UnpacedSessionConfig {
                ABR_SESSION_CONFIG sessionConfig;

                UnpacedSessionConfig() {
                    memset(&sessionConfig, 0, sizeof(ABR_SESSION_CONFIG));

                    sessionConfig._strategyType = ABR_STRATEGY_SELFISH;
                    sessionConfig._flushCapabilities = ABR_SESSION_CONFIG::FlushPartialMedia;
                    sessionConfig._maximumDownloadManifestSize = 50 * 1024 * 1024;
                }

                operator ABR_SESSION_CONFIG() {
                    return sessionConfig;
                }
            };

            /// Fixture for unpaced delivery tests
            class UnpacedDelivererTest : public ::testing::Test
            {
            public:
                UnpacedDelivererTest()
                    : deliveryClock(testSystemCounter)
                    , bandwidthPolicy(testSystemCounter, deliveryClock, sessionConfig, myCatcher)
                {
                    memset(&callbacks, 0, sizeof(ABR_CALLBACKS));

                    // enable enough config to enable the full unpaced deliverer
                    callbacks._flushChunkTokens = (ABR_FLUSH_CHUNK_TOKENS)1;
                    callbacks._getLastDisplayPts = (ABR_LAST_DISPLAYED_VIDEO_PTS)1;
                }

                ~UnpacedDelivererTest() {}

                /// we have noticed the end of the asset has been reached, let's tell the deliverer
                void publishEndOfStream() {
                    // create a dummy chunk with an END_OF_STREAM segment
                    porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 0));
                    porting::shared_ptr<DownloadableSegment> endSegment(new DownloadableSegment(segmentCount));
                    porting::shared_ptr<Chunk> endChunk(new Chunk(endSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING));

                    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new TsSegment::LIST);
                    TsSegment::LIST &segments = *static_cast<TsSegment::LIST*>(anonymousTypedSegmentList.get());

                    TsSegment::Timestamp timestamp(false, iso13818_1::PCR());
                    const TsSegment endOfChunk(static_cast<unsigned char*>(NULL), 0, timestamp, true, true, Segment::END_OF_STREAM);
                    segments.push_back(endOfChunk);

                    endChunk->associateSegmentList<TsSegment::LIST>(anonymousTypedSegmentList);


                    deliveryQueue.publish(endChunk);
                }

                DeliveryPosition makeDeliveryPosition(unsigned long sequenceId, DurationMs timeSinceAssetChange,
                                                      DurationMs timeSinceFlush, DurationMs timeSinceStartOfChunk) {
                    DeliveryPosition position;
                    position.sequenceId = sequenceId;
                    position.timeSinceAssetChange = timeSinceAssetChange;
                    position.timeSinceFlush = timeSinceFlush;
                    position.timeSinceStartOfChunk = timeSinceStartOfChunk;
                    position.label = "";
                    return position;
                }

                void checkPosition(DeliveryPosition position, unsigned long sequenceId, DurationMs timeSinceAssetChange, DurationMs timeSinceFlush, DurationMs timeSinceStartOfChunk) {
                    EXPECT_EQ(sequenceId, position.sequenceId);
                    EXPECT_EQ(timeSinceAssetChange, position.timeSinceAssetChange);
                    EXPECT_EQ(timeSinceFlush, position.timeSinceFlush);
                    EXPECT_EQ(timeSinceStartOfChunk, position.timeSinceStartOfChunk);
                }

                void checkPosition(DeliveryPosition position, DeliveryPosition expectedPosition) {
                    checkPosition(position, expectedPosition.sequenceId,
                                  expectedPosition.timeSinceAssetChange,
                                  expectedPosition.timeSinceFlush,
                                  expectedPosition.timeSinceStartOfChunk);
                }

                /// Creates a circular buffer entry with a lot of null TS packets
                ABR_CIRCULAR_BUFFER_ENTRY& createTsChunkData(CircularBufferTestCleanup& cbtc, size_t tsPacketCount) {
                    using namespace iso13818_1;
                    ABR_CIRCULAR_BUFFER_ENTRY& buf = cbtc;
                    buf.buff_aux_length = 0;
                    buf.buff_length = TS_PACKET_SIZE * tsPacketCount;
                    buf.p_buff = reinterpret_cast<char*>(calloc(tsPacketCount, TS_PACKET_SIZE));
                    buf.p_buff_aux = 0;
                    for (size_t i = 0; i < tsPacketCount; ++i) {
                        TSPacket pkt(reinterpret_cast<unsigned char*>(buf.p_buff + (TS_PACKET_SIZE * i)));
                        pkt.getData()[0] = SYNC_BYTE;
                        pkt.setContinuityCounter(i % 16);
                        pkt.setPID(0x1FFF);
                        pkt.setAdaptationFieldControl(TSPacket::AF_PayloadOnly);
                    }
                    return buf;
                }

                /// gets deliverer's mode
                const DeliveryMode& getDeliveryMode(const UnpacedDeliverer& deliverer) const;

                /// calls handleMissingSegment on the given deliverer
                void handleMissingSegment(UnpacedDeliverer& deliverer, Segment &missingSegment);

                /// create a chunk
                porting::shared_ptr<Chunk> makeChunk(const SegmentDetails& segment, const porting::shared_ptr<SegmentCount>& segmentCounter, const porting::shared_ptr<SegmentParserBase>& segmentParser, CircularBufferTestCleanup* circularBuffer, BitsPerSecond bitrate, bool isFirst, ABR_STREAM_TYPE streamType, Chunk::ChunkType chunkType);

                /// tests chunk delivery 
                template<typename T> void testChunkDelivery(T& invokedFunctor, bool startDecoder);

                /// tests missing chunk delivery
                template<typename T>void testMissingChunksDelivery(T& invokedFunctor, const porting::vector<SegmentDetails>& segments,
                    CircularBufferTestCleanup* cb, Chunk::ChunkType chunkType = Chunk::SEGMENT_VIDEO_END);
                template<typename T>void publishDataWithMissingChunks(T& invokedFunctor, Chunk::ChunkType chunkType,
                    UnpacedDeliverer& deliverer, const porting::vector<SegmentDetails>& segments, CircularBufferTestCleanup* circularBuffer);

                /// tests re-synchronisation
                template<typename T> void testResync(T& invokedNormalFunctor, T& invokedResyncFunctor, bool startDecoder);

                /// tests chunk discard
                template<typename T> void testChunkDiscardWithoutAbrStart(T& invokedFunctor, bool startDecoder);

                /// tests demux chunk delivery
                template<typename T> void testdemuxChunkDelivery(T& invokedFunctor, bool startDecoder, bool pesDemux=false, unsigned int extraStreamFlags=0);
                /// tests demux chunk delivery
                template<typename T> void testdemuxChunkDeliveryWithvideoaudiosubtitles(T& invokedFunctor, bool startDecoder, bool pesDemux, unsigned int extraStreamFlags=0);

                template<typename T>
                void testPostionOfDeliveredChunk(T& invokedFunctor, const porting::vector<SegmentDetails> &segments,
                                                 DeliveryPosition expectedPosition, bool useLDPts);
                /// tests missing chunk delivery
                template<typename T> void testdemuxMissingChunkDelivery(T& invokedFunctor, bool startDecoder, Chunk::ChunkType chunkType = Chunk::SEGMENT_VIDEO_END);

                /// create a isobmff chunk
                porting::shared_ptr<Chunk> makeChunkforisobmff(const SegmentDetails& segment, const porting::shared_ptr<SegmentCount>& segmentCounter, const porting::shared_ptr<SegmentParserBase>& segmentParser, BitsPerSecond bitrate, bool isFirst, ABR_STREAM_TYPE streamType, Chunk::ChunkType chunkType, unsigned int extraStreamFlags);

            public:
                ABR_CALLBACKS callbacks;
                UnpacedSessionConfig sessionConfig;

                MockAbrCallbacks mockCallbacks;

                TestSystemCounter testSystemCounter;
                deliverer::DeliveryClock deliveryClock;
                BandwidthPolicy bandwidthPolicy;
                StreamStatistics streamStatistics;

                DeliveryQueue deliveryQueue;
                DeliveryMode dm;

                WaitUntilExecuted waiter;
            };

        } // namespace abr
    } // namespace deliverer
} // namespace unpaced

