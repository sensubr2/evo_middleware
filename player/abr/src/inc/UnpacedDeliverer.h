/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef UNPACEDDELIVERER_H
#define UNPACEDDELIVERER_H

/*
unpaced deliverer

Unlike the paced deliverer infrastructure, this deliverer tries to push data downstream as fast as possible.
There are still a few cases where buffering is needed
1. When the delivery mode is not_delivering
2. When there is missing data, for the duration of the outage - once the duration has elapsed data can be pushed again - track per stream type?
*/

#include "AbrCommon.h"
#include "SystemCounter.h"
#include "BufferDeliverer.h"

#include "Segmenter.h"
#include "TsSegment.h"
#include "AccessUnitSegment.h"
#include "AudioSegment.h"
#include "WebVTTSegment.h"

#include "BufferManager.h"

namespace abr {
    class BufferManager;

    namespace deliverer {
        namespace unpaced {

            #define INTERVAL_WHEN_WAITING_FOR_FIRST_LDPTS 60
            #define INTERVAL_DEFAULT 100

            class UnpacedDeliverer;

            /**
             * Base for all segment delivery classes
             */
            struct SegmentHolderBase
            {
                Primitive<ABR_CHUNK_TOKEN, InvalidChunkToken> token;
                Primitive<ABR_STREAM_TYPE, ABR_STREAM_VIDEO> streamType;
                Primitive<abr_uint16_t, 0> streamId;
                Primitive<unsigned long, (unsigned long)-1> segmentId;
                Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> pts;
                Primitive<DurationMs, 0> duration;
                Primitive<bool, false> missing;
                Primitive<bool, false> discontinuity;

                virtual ~SegmentHolderBase() {}
                /**
                 * Called when this segment needs to be delivered.
                 * @param deliverer UnpacedDeliverer class for double dispatch
                 * @returns true when the END_OF_STREAM segment is delivered
                 */
                virtual bool deliverSegment(UnpacedDeliverer *deliverer) = 0;

                virtual Chunk* chunk() = 0;
                virtual const Chunk* chunk() const = 0;
            };

            /**
             * Templated segment delivery class, provides double-dispatch logic for segment types
             */
            template<typename S>
            class SegmentHolder : public SegmentHolderBase
            {
            private:
                S m_segment;
            public:
                SegmentHolder(const S& segment) : m_segment(segment.type, segment) {}

                virtual bool deliverSegment(UnpacedDeliverer *deliverer);

                virtual Chunk* chunk();
                virtual const Chunk* chunk() const;
            };

            class UnpacedDeliverer : public BufferDeliverer, public DeliveryModeChangeListener
            {
                template<typename S>
                friend class SegmentHolder;
                friend class UnpacedDelivererTest;
            public:
                UnpacedDeliverer(
                    ABR_SESSION session,
                    const ABR_CALLBACKS &callbacks,
                    const ABR_SESSION_CONFIG &config,
                    SystemCounterCallback& systemCounterCallback,
                    BaseSystemCounter &systemCounter,
                    DeliveryMode &deliveryMode,
                    BaseBandwidthPolicy &bandwidthPolicy,
                    DeliveryClock &deliveryClock,
                    BaseDeliveryQueue &deliveryQueue,
                    StreamStatistics &streamStatistics,
                    DelivererCallback &callback);

                ~UnpacedDeliverer();

                // @see BufferDeliverer::isUnpaced
                virtual bool isUnpaced();

                /**
                 * Return the chunk segmenter to use for this delivery type.
                 * @return The chunk segmenter to use for this delivery type.
                 */
                virtual ChunkSegmenter &getChunkSegmenter();

                /**
                 * Return combined duration of the data delivered so far in millisecond.
                 * @return Combined duration of the data delivered so far.
                 */
                virtual DeliveryPosition getPositionOfDeliveredData();

                // @see AbrHandleDecoderStart
                virtual void handleDecoderStarted();

                virtual void handleUnderflow();
                virtual void handleExpiredTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);

            protected:
                /**
                 * Ask the derived class to do some work.
                 * This should involve delivering TS data.
                 */
                virtual void work();

                /**
                 * Ask the derived class to go to sleep for an appropriate amount of time (according
                 * to its delivery schedule).
                 * @return did sleep or not
                 */
                virtual bool rest();

                /**
                 * Notify the derived class of a loop around the delivery thread (use for logging).
                 */
                virtual void tick();

                /**
                 * Handle a flush chunk from the receiver.
                 */
                virtual void flush();

                /**
                 * Ask the derived class to handle a change of asset.
                 */
                virtual void assetChanged();

                /**
                 * @see {DeliveryModeChangeListener::handleDeliveryModeChanged}.
                 */
                virtual bool handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode);

                /**
                 * @see {DeliveryModeChangeListener::notifyDeliveryModeUnchanged}.
                 */
                virtual void notifyDeliveryModeUnchanged(const ABR_DELIVERY_MODE deliveryMode);

                /**
                 * @see {DeliveryModeChangeListener::waitForDeliveryModeChangeCompletion}.
                 */
                virtual void waitForDeliveryModeChangeCompletion();

                /**
                 * Ask the derived class to do something useful with a chunk.
                 */
                virtual void handleChunk(const porting::shared_ptr<Chunk>& chunk);

                /**
                 * Allow the derived class to cleanup prior to thread exiting.
                 */
                virtual void handleThreadExit();

                /**
                 * Instruct the derived class to discard all data buffered in its collections immediately.
                 */
                virtual void discardEverything();

                /**
                 * Flush only the subtitle segments that are in the delivery queue.
                 */
                virtual void flushSubtitleSegments();

                virtual void prepareForNewDelivery();
                virtual void dispatchSegments(bool finishedWithChunk = false);
            private:

                /**
                 * Called when we are delivering a missing segment, logs and raises startOfChunk with null
                 * @param[in] segement belonging to the missing chunk, used for logging.
                 */
                void handleMissingSegment(Segment &segment);

                /**
                 * Performs the actual undeflow actions either if it's called
                 * externally or internally after a timeout has expired.
                 */
                void underflow();

                porting::mutex m_mutex;

                Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_lastDisplayedPts;
                typedef porting::shared_ptr<SegmentHolderBase> SegmentHolderPtr;
                porting::vector<SegmentHolderPtr> m_segmentQueue;

                Primitive<ABR_CHUNK_TOKEN, InvalidChunkToken> m_lastDeliveredToken;

                Primitive<bool, false> m_nextDeliveryQueued;
                Primitive<bool, false> m_underflowing;
                Primitive<bool, false> m_seenDataSinceUnderflow;
                Primitive<DurationMs, 0> m_advancePositionDurationMs;
                Primitive<DurationMs, 0> m_lastBufferLevelReported;

                void updateBufferLevel(const DurationMs bufferLevel, const DurationMs pendingToRemove = 0);

                BufferManager m_bufferManager;

                void deliverSegment(AbsoluteTimeValue now);

                bool deliverSegment(TsSegment &segment);
                bool deliverSegment(demux::AccessUnitSegment &segment);
                bool deliverSegment(AudioSegment &segment);
                bool deliverSegment(WebVTTSegment &segment);
                DurationMs getMinimumWakeupIntervalMs() {

                    if (m_lastDisplayedPts == ABR_PTS_90_KHZ_UNDEFINED &&
                       m_acknowledgedDeliveryMode == ABR_DELIVERY_MODE_DELIVERING){
                         return INTERVAL_WHEN_WAITING_FOR_FIRST_LDPTS;
                    }
                    return INTERVAL_DEFAULT;
                }

                Primitive<bool, false> m_hostHasHandledStartOfData;

                SystemCounterCallback& m_systemCounterCallback;
                BaseSystemCounter& m_systemCounter;

                /**
                 * Helper class for tracking how long it has been since the decoder signalled it had started
                 */
                class DecoderStart {
                    mutable porting::mutex m_mutex;
                    ElapsedSystemTimer m_startTimer;
                    Primitive<bool, false> m_decoderHasStarted;
                    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_lastElapsedTimeSinceDecoderStarted;
                public:
                    DecoderStart(BaseSystemCounter& counter) : m_startTimer(counter) {}

                    bool hasStarted() const {
                        porting::mutex::scoped_lock lock(m_mutex);
                        return m_decoderHasStarted;
                    }
                    void resetStart() {
                        porting::mutex::scoped_lock lock(m_mutex);
                        m_decoderHasStarted = false;
                    }
                    void resetTimeOffset() {
                        porting::mutex::scoped_lock lock(m_mutex);
                        m_lastElapsedTimeSinceDecoderStarted.initialise();
                    }
                    void start() {
                        porting::mutex::scoped_lock lock(m_mutex);
                        m_decoderHasStarted = true;
                        m_lastElapsedTimeSinceDecoderStarted.initialise();
                        m_startTimer.restart();
                    }
                    void setPtsByStartTime(ABR_PTS_90_KHZ& lastDisplayPts) {
                        porting::mutex::scoped_lock lock(m_mutex);
                        if (m_decoderHasStarted) {
                            // will estimate it
                            ABR_PTS_90_KHZ elapsedTimeSinceDecoderStarted = m_startTimer.elapsed();
                            lastDisplayPts = elapsedTimeSinceDecoderStarted;
                            if (m_lastElapsedTimeSinceDecoderStarted != ABR_PTS_90_KHZ_UNDEFINED) {
                                lastDisplayPts -= m_lastElapsedTimeSinceDecoderStarted;
                            }
                            m_lastElapsedTimeSinceDecoderStarted = elapsedTimeSinceDecoderStarted;
                        }
                    }
                };

                DecoderStart m_decoder;

                ElapsedSystemTimer m_deliveryDiscardTimer;
                ElapsedSystemTimer m_waitingForUnderflowTimer;

                porting::auto_ptr<ChunkSegmenter> m_segmenter;

                /**
                 * Ingests TS Segments from chunk and queues them for delivery
                 * Delivers streaming ready via checkAndDeliverTsStreamingReady() function
                 * @param chunk Chunk with segments
                 * @param streamType Type of stream
                 * @param streamId PID for stream
                 * @param token Token for segments from this chunk
                 * @param segmentId Segment id for this chunk
                 * @param pts First PTS for this chunk
                 * @param duration Duration of this chunk
                 */
                void handleTsSegmentedChunk(const porting::shared_ptr<Chunk>& chunk, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, ABR_CHUNK_TOKEN token, unsigned long segmentId, ABR_PTS_90_KHZ pts, DurationMs duration);
                /**
                 * Ingests AU Segments from chunk and queues them for delivery
                 * Delivers streaming ready via checkAndDeliverAuStreamingReady() function
                 * @param chunk Chunk with segments
                 * @param streamType Type of stream
                 * @param streamId PID for stream
                 * @param token Token for segments from this chunk
                 * @param segmentId Segment id for this chunk
                 * @param pts First PTS for this chunk
                 * @param duration Duration of this chunk
                 */
                void handleAuSegmentedChunk(const porting::shared_ptr<Chunk>& chunk, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, ABR_CHUNK_TOKEN token, unsigned long segmentId, ABR_PTS_90_KHZ pts, DurationMs duration);

                /**
                 * Deliver notification to the host app that TS data is ready.
                 * Only do this if the next segment is not END_OF_STREAM.
                 * @param[in] chunk Shared pointer to the chunk.
                 * @param[in] segments Segments ready for delivery.
                 */
                void checkAndDeliverTsStreamingReady(const porting::shared_ptr<Chunk>& chunk, const TsSegment::LIST &segments);

                /**
                 * Deliver notification to the host app that AU data is ready.
                 * Only do this if the next segment is not END_OF_STREAM.
                 * @param[in] chunk Shared pointer to the chunk.
                 * @param[in] segments Segments ready for delivery.
                 */
                void checkAndDeliverAuStreamingReady(const porting::shared_ptr<Chunk>& chunk, const demux::AccessUnitSegment::LIST &segments);

                void processEndOfChunk(Chunk* chunk);

                /**
                 * Checks if the buffer level should be updated at a certain point
                 * @param lastDisplayPtsCallbackExist true if the lastDisplayPts callback exist
                 * @param lastDisplayPts is either the given pts from the callback or
                 *        the elapsed time since the decoder started
                 * @return true if the buffer level should be updated. False otherwise.
                 */
                bool shouldUpdateBufferLevelFromPts(const bool lastDisplayPtsCallbackExist, const ABR_PTS_90_KHZ lastDisplayPts);

                /**
                 * @return true if the acknowledged delivery mode is
                 * either ABR_DELIVERY_MODE_NOT_DELIVERING or ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC
                 */
                bool acknowledgedDeliveryModeIsNotDelivering();

                Primitive<bool, true> m_needStreamingReady;
                Primitive<bool, true> m_streamingReadyFollowsFlush;

                /// A mutex for signalling m_deliveryModeChangedAcknowledgementCondition.
                porting::mutex m_deliveryModeChangedAcknowledgementMutex;
                /// A mutex to make the deliverer synchronous for delivery mode changes.
                porting::condition m_deliveryModeChangedAcknowledgementCondition;

                /**
                 * A reference to the sessions delivery mode as seen by the host app.
                 */
                const DeliveryMode &m_deliveryMode;

                Primitive<unsigned long> m_maxSizePerCallback;

                porting::shared_ptr<Chunk> m_previousChunk;

                enum PcrBaseRate {
                    return_90kHz_pcr,
                    return_27mHz_pcr
                };
                Primitive<PcrBaseRate, return_90kHz_pcr> m_returnPcrType;

                Primitive<ABR_SESSION_TYPE, ABR_SESSION_TYPE_PLAYBACK> m_sessionType;

                /// Flag to indicate that we are in the middle of handling missing data.
                Primitive<bool> m_handlingMissing;

                /**
                 * Flag to indicate we have seen a video segment and put it in the segment queue
                 * While buffering chunks, the video chunk raises streaming ready and then blocks
                 * further chunk ingest until delivery mode changes
                 */
                Primitive<bool> m_queuedVideoSegments;
                Primitive<DurationMs> m_discardVideoSegmentsTime;

                // On a missing segment, if we have not received an underflow notification by this point, we should trigger it ourselves.
                Primitive<DurationMs> m_forceUnderflowPoint;

                /**
                 * Helper to discard any segments in the segment queue
                 */
                void discardSegmentQueue();
                /**
                 * Helper to discard any chunks in the buffered/resync chunk queue
                 */
                void discardBufferedChunks();
            };

            template<typename S>
            bool SegmentHolder<S>::deliverSegment(UnpacedDeliverer *deliverer) {
                return deliverer->deliverSegment(m_segment);
            }
            template<typename S>
            Chunk* SegmentHolder<S>::chunk() {
                return m_segment.getChunk();
            }
            template<typename S>
            const Chunk* SegmentHolder<S>::chunk() const {
                return m_segment.getChunk();
            }

        } // namespace unpaced
    } // namespace deliverer
} // namespace abr

#endif // UNPACEDDELIVERER_H
