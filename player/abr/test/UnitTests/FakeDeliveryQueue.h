/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FAKEDELIVERYQUEUE_H
#define FAKEDELIVERYQUEUE_H

#include "DeliveryQueue.h"
#include "BandwidthPolicy.h"
#include "StreamStatistics.h"
#include "ConsumerCallback.h"
#include "CsmLicense.h"
#include "AsyncEventTestFramework.h"
#include "TrickModeConfiguration.h"
#include "DeliveryPosition.h"

namespace abr {
    namespace test {
        class FakeDeliveryBuffer
        {
            struct chunkInfo {
                Primitive<unsigned long, -1> id;
                porting::string label;

                chunkInfo() {}
                chunkInfo(unsigned long id_, const porting::string& label_) : id(id_), label(label_) {}
                chunkInfo(const chunkInfo& o) : id(o.id), label(o.label) {}
                chunkInfo& operator=(const chunkInfo& o) {
                    id = o.id;
                    label = o.label;
                    return *this;
                }
                void clear() {
                    id.initialise();
                    label.clear();
                }
            };

            Primitive<DurationMs> m_currentPositionSinceAssetChange;
            Primitive<DurationMs> m_currentPositionSinceFlush;
            Primitive<DurationMs> m_currentPositionSinceChunkStart;
            chunkInfo m_currentChunkInfo;
            Primitive<bool> m_seenEndOfStream;

            typedef porting::list< porting::pair<DurationMs, chunkInfo> > DeliveryList;
            DeliveryList m_deliveryBuffer;
        public:
            void flush(bool assetChange);
            void addChunkToDeliveryBuffer(DurationMs chunkDuration, unsigned long chunkId, const porting::string& chunkLabel);
            void updateCurrentLabelAndId(porting::uint64_t segmentId, const porting::string &label);
            void removeDurationFromDeliveryBuffer(DurationMs duration, bool rewind = false);

            void addEndOfStream();
            bool reachedEndOfStream() const;

            DurationMs getDeliveryBufferLevel() const;

            DurationMs getCurrentPositionSinceAssetChange() const;
            DurationMs getCurrentPositionSinceFlush() const;
            DurationMs getCurrentPositionSinceChunkStart() const;
            unsigned long getCurrentChunkId() const;
            const porting::string& getCurrentChunkLabel() const;
        };
        /**
         * Delivery queue that acts like a basic deliverer
         * Fakes delivery by providing an interface to decrease the buffer level
         */
        class FakeDeliveryQueue : public BaseDeliveryQueue {
        private:
            BaseBandwidthPolicy& m_bandwidthPolicy;
            ConsumerStatusCallback& m_statusCallback;
            DelivererCallback& m_delivererCallback;

            Primitive<bool, false> m_firstChunkReceived;
            Primitive<bool, false> m_firstChunkIngested;
            Primitive<bool, false> m_deliveredStartOfStream;
            Primitive<bool, false> m_deliveredEndOfStream;

            Primitive<bool, true> m_validateFirstChunk;

            Primitive<DurationMs, 2000> m_estimatedSegmentDuration;

            porting::list< porting::shared_ptr<Chunk> > m_chunks;
            
            FakeDeliveryBuffer m_deliveryBuffer;

            StreamStatistics m_streamStatistics;
            porting::shared_ptr<CsmLicense> m_nextCsmLicense;
            trick_mode::TrickModeConfiguration m_trickModeConfiguration;

            DeliveryPositionStorageInterface* m_dpsi;
        public:
            FakeDeliveryQueue(BaseBandwidthPolicy &bandwidthPolicy, ConsumerStatusCallback& statusCallback, DelivererCallback& delivererCallback);
            
            void enableValidationOfFirstChunk(bool enabled = true);

            /**
             * @returns true if some chunks have been queued for ingest
             */
            bool hasChunks() const { return !m_chunks.empty(); }
            
            /**
             * Ingest chunks, simulating reception
             * Unlike waitForPublishedChunk/receive, this does not need a separate thread
             * @param now Current time
             * @param delivererTestCallbacks callbacks to let the test know what the deliverer is doing and when it does it
             * @returns list of ingested chunks
             */
            porting::list< porting::shared_ptr<Chunk> > ingestNextChunk(AbsoluteTimeValue now, IDelivererTestCallbacks& delivererTestCallbacks);

            /*
             * Check if we saw an end of stream notification
             */
            bool reachedEndOfStream();

            /**
             * Simulate paced delivery by updating the buffer level, typically by providing a negative value to be removed from the buffer level
             * @param changeBufferLevel Amount to modify the buffer level by, buffer level will be clipped to zero
             * @returns true if the buffer is now empty
             */
            bool updateBufferLevel(DurationMs changeBufferLevel);
            /**
             * Report the statistics to the host through the statistics callback
             */
            void exposeStats();

            /**
             * Adds chunk to queue, ready for ingest
             * Flushes and position queries are immediately acted upon, no separate thread needed
             */
            virtual void publish(porting::shared_ptr<Chunk> &chunk);
            virtual bool receive(porting::shared_ptr<Chunk> &segments, DurationMs &estimatedChunkDuration) { return false; }

            virtual bool waitForPublishedChunk(const DurationMs timeMs, const Chunk *const assetChunk) { return false; }
            virtual void interruptWait() {}

            virtual void setEstimatedSegmentDuration(const DurationMs durationMs) { m_estimatedSegmentDuration = durationMs; }
            virtual DurationMs getEstimatedSegmentDuration() const { return m_estimatedSegmentDuration; }

            virtual void setDeliveryStatus(const ABR_STATUS status) {}
            virtual ABR_STATUS getDelivererStatus() { return ABR_STATUS_NOT_A_PROBLEM; }

            virtual bool getIsLive() const { return false; }
            virtual void setIsLive(const bool isLive) {}

            virtual bool getAudioBufferLow() const { return false; }
            virtual void setAudioBufferLow(const bool audioBufferLow) {}

            void setDeliveryPositionStorageInterface(DeliveryPositionStorageInterface* dpsi);
            void updatePosition();
        };

    } // namespace test
} // namespace abr

#endif // FAKEDELIVERYQUEUE_H
