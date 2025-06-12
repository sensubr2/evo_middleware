/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "FakeDeliveryQueue.h"
#include "Chunk.h"
#include "ChunkFlushTrigger.h"
#include "ChunkSendInfo.h"
#include "ChunkCsmLicense.h"
#include "DownloadableSegment.h"
#include "TsSegment.h"
#include "Segmenter.h"
#include "AccessUnitDispatcher.h"
#include "Casts.h"

namespace abr {
    namespace test {

        void FakeDeliveryBuffer::flush(bool assetChange) {
            if(assetChange) {
                m_currentPositionSinceAssetChange = 0;
            }
            m_currentPositionSinceFlush = 0;
            m_currentPositionSinceChunkStart = 0;
            m_deliveryBuffer.clear();
        }

        void FakeDeliveryBuffer::addChunkToDeliveryBuffer(DurationMs chunkDuration, unsigned long chunkId, const porting::string& chunkLabel) {
            if(chunkDuration > 0) {
                m_deliveryBuffer.push_back(porting::make_pair(chunkDuration, chunkInfo(chunkId, chunkLabel)));
            }
        }

        void FakeDeliveryBuffer::updateCurrentLabelAndId(porting::uint64_t segmentId, const porting::string &label) {
            m_currentChunkInfo.label = label;
            m_currentChunkInfo.id = segmentId;
        }

        void FakeDeliveryBuffer::removeDurationFromDeliveryBuffer(DurationMs duration, bool rewind) {
            DurationMs durationToRemove = duration;
            while(!m_deliveryBuffer.empty() && durationToRemove > 0) {
                DurationMs frontChunk = m_deliveryBuffer.front().first;
                DurationMs remainder = frontChunk - duration;
                if(remainder > 0) {
                    m_deliveryBuffer.front().first = remainder;
                    m_currentChunkInfo = m_deliveryBuffer.front().second;
                    m_currentPositionSinceChunkStart += duration;
                    m_currentPositionSinceFlush += rewind ? -duration : duration;
                    m_currentPositionSinceAssetChange += rewind ? -duration : duration;
                    durationToRemove -= duration;
                } else {
                    m_currentPositionSinceChunkStart = 0;
                    m_currentPositionSinceFlush += rewind ? -frontChunk : frontChunk;
                    m_currentPositionSinceAssetChange += rewind ? -frontChunk : frontChunk;
                    durationToRemove -= frontChunk;

                    m_deliveryBuffer.pop_front();
                    if(!m_deliveryBuffer.empty()) {
                        m_currentChunkInfo = m_deliveryBuffer.front().second;
                    }
                }
            }
        }

        DurationMs FakeDeliveryBuffer::getDeliveryBufferLevel() const {
            DurationMs duration = 0;
            for(DeliveryList::const_iterator it = m_deliveryBuffer.begin(); it != m_deliveryBuffer.end(); ++it) {
                duration += it->first;
            }
            return duration;
        }

        DurationMs FakeDeliveryBuffer::getCurrentPositionSinceAssetChange() const { return m_currentPositionSinceAssetChange; }
        DurationMs FakeDeliveryBuffer::getCurrentPositionSinceFlush() const { return m_currentPositionSinceFlush; }
        DurationMs FakeDeliveryBuffer::getCurrentPositionSinceChunkStart() const { return m_currentPositionSinceChunkStart; }
        unsigned long FakeDeliveryBuffer::getCurrentChunkId() const { return m_currentChunkInfo.id; }
        const porting::string& FakeDeliveryBuffer::getCurrentChunkLabel() const { return m_currentChunkInfo.label; }

        void FakeDeliveryBuffer::addEndOfStream() { m_seenEndOfStream = true; }
        bool FakeDeliveryBuffer::reachedEndOfStream() const { return m_deliveryBuffer.empty() && m_seenEndOfStream; }

        FakeDeliveryQueue::FakeDeliveryQueue(BaseBandwidthPolicy &bandwidthPolicy, ConsumerStatusCallback& statusCallback, DelivererCallback& delivererCallback)
            : m_bandwidthPolicy(bandwidthPolicy)
            , m_statusCallback(statusCallback)
            , m_delivererCallback(delivererCallback)
            , m_dpsi (NULL)
        {
        }

        void FakeDeliveryQueue::setDeliveryPositionStorageInterface(DeliveryPositionStorageInterface* dpsi) {
            m_dpsi = dpsi;
        }
        void FakeDeliveryQueue::updatePosition() {
            if (m_dpsi != NULL) {
                DeliveryPosition position;
                position.timeSinceAssetChange = m_deliveryBuffer.getCurrentPositionSinceAssetChange();
                position.timeSinceFlush = m_deliveryBuffer.getCurrentPositionSinceFlush();
                position.timeSinceStartOfChunk = m_deliveryBuffer.getCurrentPositionSinceChunkStart();
                position.sequenceId = m_deliveryBuffer.getCurrentChunkId();
                position.label = m_deliveryBuffer.getCurrentChunkLabel();
                m_dpsi->setDeliveryPosition(position);
            }

        }

        void FakeDeliveryQueue::enableValidationOfFirstChunk(bool enabled) {
            m_validateFirstChunk = enabled;
        }

        void FakeDeliveryQueue::publish(porting::shared_ptr<Chunk> &chunk) {
            if(chunk->isFlushTrigger()) {
                if(chunk->isSubOnlyFlush()) {
                    porting::list< porting::shared_ptr<Chunk> > tmpList;
                    for (porting::list< porting::shared_ptr<Chunk> >::iterator iter = m_chunks.begin(); iter != m_chunks.end(); ++iter) {
                        if(iter->get()->getChunkType() != Chunk::SEGMENT_SUBTITLE) {
                            tmpList.push_back(*iter);
                        }
                    }
                    m_chunks.clear();
                    m_chunks = tmpList;
                } else {
                    // Retrieve the flushing chunk specifics
                    SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
                    m_trickModeConfiguration = static_cast<ChunkFlushTrigger*>(chunk.get())->getTrickModeConfiguration();

                    m_bandwidthPolicy.resetBufferDurationMs();
                    m_streamStatistics.setBufferDuration(0);

                    if(m_deliveryBuffer.getDeliveryBufferLevel() != 0) {
                        m_statusCallback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                    }
                    m_deliveryBuffer.flush(chunk->getChunkType() == Chunk::ASSET_CHANGE);
                    if (m_deliveredStartOfStream && chunk->getChunkType() == Chunk::ASSET_CHANGE) {
                        m_deliveryBuffer.addEndOfStream();
                    }
                    updatePosition();
                    flushContext.notifyComplete();

                    m_chunks.clear();
                    m_firstChunkReceived = false;
                    m_firstChunkIngested = false;

                    if(chunk->getChunkType() == Chunk::ASSET_CHANGE) {
                        m_nextCsmLicense.reset();
                    }
                }
            } else if(chunk->isSendInfoType()) {
                // perform operations that real BufferDeliverer does
                // note that tests that expect these things to happen are not really testing ABR Client, just the test infrastructure
                if (chunk->isSendStatsType()) {
                    bool labelledBitrateChanged = false;
                    const ChunkSendInfo* const statsChunk = static_cast<ChunkSendInfo*>(chunk.get());
                    if(statsChunk->hasObservedBitrate()) {
                        m_streamStatistics.setObservedBitrate(statsChunk->getObservedBitrate());
                    }
                    if(statsChunk->hasLabelledBitrate()) {
                        labelledBitrateChanged = m_streamStatistics.setLastSegmentBitrate(statsChunk->getLabelledBitrate());
                    }
                    if(statsChunk->hasDownloadSize()) {
                        m_streamStatistics.adjustBufferLevel(statsChunk->getDownloadSize());
                    }
                    if(statsChunk->hasAcquiredBytes()) {
                        m_streamStatistics.setAcquiredByteCount(statsChunk->getAcquiredBytes());
                    }
                    if(statsChunk->hasActiveUri()) {
                        if(statsChunk->getActiveUri().empty()) {
                            m_streamStatistics.clearActiveUri(statsChunk->getActiveUriStreamType());
                        } else {
                            m_streamStatistics.setActiveUri(statsChunk->getActiveUri(), statsChunk->getActiveUriStreamType(), statsChunk->getActiveUriStreamId());
                        }
                    }

                    if(statsChunk->getChunkDeliveryMode() == Chunk::DELIVER || labelledBitrateChanged) {
                        // bandwidthPolicy has asked to publish the stats, so lets do it
                        m_streamStatistics.exposeStats(&m_statusCallback);
                    }
                } else if(chunk->isCsmLicenseType()) {
                    m_nextCsmLicense = static_cast<ChunkCsmLicense*>(chunk.get())->getLicense();
                } else {
                }
            } else {
                m_deliveryBuffer.updateCurrentLabelAndId(chunk->getSegmentId(), chunk->getLabelledBitrate());
                updatePosition();
                chunk->getDownloadableSegment()->addCsmLicense(m_nextCsmLicense);
                m_chunks.push_back(chunk);
                m_firstChunkReceived = true;
            }
        }

        void FakeDeliveryQueue::exposeStats() {
            m_streamStatistics.exposeStats(&m_statusCallback);
        }

        porting::list< porting::shared_ptr<Chunk> > FakeDeliveryQueue::ingestNextChunk(AbsoluteTimeValue now, IDelivererTestCallbacks& delivererTestCallbacks)
        {
            porting::list< porting::shared_ptr<Chunk> > ingestedChunks;

            while(!m_chunks.empty()) {
                porting::shared_ptr<Chunk> chunk = m_chunks.front();
                m_chunks.pop_front();

                ABR_STREAM_TYPE type;
                switch (chunk->getChunkType())
                {
                case Chunk::MISSING_VIDEO:
                case Chunk::SEGMENT_VIDEO_START:
                case Chunk::SEGMENT_VIDEO_MIDDLE:
                case Chunk::SEGMENT_VIDEO_END:
                case Chunk::VIDEO_IFRAME:
                    type = ABR_STREAM_VIDEO;
                    break;
                case Chunk::SEGMENT_SUBTITLE:
                    type = ABR_STREAM_SUBTITLE;
                    break;
                case Chunk::MISSING_AUDIO:
                case Chunk::SEGMENT_AUDIO:
                    type = ABR_STREAM_AUDIO;
                    break;
                default:
                    type = ABR_STREAM_VIDEO;
                    break;
                };

                // act a bit like the deliverer, make pending data be no longer pending
                if(chunk->getChunkType() == Chunk::SEGMENT_VIDEO_END) {
                    DurationMs pendingBuffer;
                    if (chunk->getDownloadableSegment()->getSegmentDurationMs(pendingBuffer) != DownloadableSegment::UnknownDuration) {
                        m_bandwidthPolicy.setObservedChunkDurationMs(pendingBuffer);
                    }
                    m_streamStatistics.setDownloadedChunkInfo(chunk->getSegmentId(), chunk->getSegmentBufferUsage(), saturating_cast<unsigned long>(chunk->getDownloadableSegment()->getBitrate()));

                    if(m_deliveryBuffer.getDeliveryBufferLevel() == 0) {
                        m_statusCallback.handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA);
                    }
                    LOG_MESSAGE("Simulate ingest of: " + chunk->getIdentifyingString());
                    chunk->deliverStartOfChunk(m_delivererCallback);
                    m_deliveryBuffer.addChunkToDeliveryBuffer(pendingBuffer, chunk->getSegmentId(), chunk->getLabelledBitrate());

                    const DurationMs bufferLevel = m_deliveryBuffer.getDeliveryBufferLevel();
                    m_bandwidthPolicy.setBufferDurationMs(bufferLevel, pendingBuffer);
                    m_streamStatistics.setBufferDuration(bufferLevel);

                    // check for end of stream
                    {
                        porting::shared_ptr<Chunk> previousChunk;
                        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList = chunk->releaseSegmentsList<abr::deliverer::unpaced::TsSegment::LIST>(chunk, previousChunk);
                        if(anonymousTypedSegmentList) {
                            abr::deliverer::unpaced::TsSegment::LIST &segments = *static_cast<abr::deliverer::unpaced::TsSegment::LIST*>(anonymousTypedSegmentList.get());
                            if(!segments.empty()) {
                                if(segments.front().type == abr::deliverer::unpaced::TsSegment::END_OF_STREAM) {
                                    LOG_MESSAGE("Recording end of stream for later notification");
                                    m_deliveryBuffer.addEndOfStream();
                                    break;
                                }
                            }
                        }
                    }
                    // notify test we got a chunk
                    delivererTestCallbacks.chunkReceived(now, type, chunk->getSegmentId(), chunk->getFirstPts().getBase());

                    if(chunk->isFirstSegment()) {
                        if (m_validateFirstChunk) {
                            EXPECT_FALSE(m_firstChunkIngested) << "Unexpected First Segment";
                        }
                        m_firstChunkIngested = true;
                    }
                    if (m_validateFirstChunk) {
                        EXPECT_TRUE(m_firstChunkIngested) << "Expected Chunk to be First Segment";
                    }
                    if (!m_deliveredStartOfStream) {
                        m_delivererCallback.handleStartOfData();
                        m_deliveredStartOfStream = true;
                        m_deliveredEndOfStream = false;
                    }
                } else if(chunk->getChunkType() == Chunk::MISSING_VIDEO) {
                    DurationMs pendingBuffer;
                    chunk->getDownloadableSegment()->getSegmentDurationMs(pendingBuffer);

                    LOG_MESSAGE("Simulate ingest of: " + chunk->getIdentifyingString());
                    m_delivererCallback.handleStartOfChunk(NULL);
                    m_deliveryBuffer.addChunkToDeliveryBuffer(pendingBuffer, chunk->getSegmentId(), chunk->getLabelledBitrate());

                    const DurationMs bufferLevel = m_deliveryBuffer.getDeliveryBufferLevel();
                    m_bandwidthPolicy.setBufferDurationMs(bufferLevel, pendingBuffer);
                    m_streamStatistics.setBufferDuration(bufferLevel);

                    // notify test we got a missing chunk
                    delivererTestCallbacks.missingChunkReceived(now, type, chunk->getSegmentId());
                } else if (chunk->getChunkType() == Chunk::VIDEO_IFRAME) {

                    DurationMs pendingBuffer;
                    if (chunk->getDownloadableSegment()->getSegmentDurationMs(pendingBuffer) != DownloadableSegment::UnknownDuration) {
                        m_bandwidthPolicy.setObservedChunkDurationMs(pendingBuffer);
                    }
                    m_streamStatistics.setDownloadedChunkInfo(chunk->getSegmentId(), chunk->getSegmentBufferUsage(), saturating_cast<unsigned long>(chunk->getDownloadableSegment()->getBitrate()));

                    LOG_MESSAGE("Simulate I-frame ingest of: " + chunk->getIdentifyingString() + " PTS = " + porting::lexical_cast<porting::string>(chunk->getFirstPts().getBase()));
                    {
                        porting::shared_ptr<Chunk> previousChunk;
                        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList = chunk->releaseSegmentsList<abr::deliverer::demux::AccessUnitSegment::LIST>(chunk, previousChunk);
                        if (anonymousTypedSegmentList) {
                            abr::deliverer::demux::AccessUnitSegment::LIST &segments = *static_cast<abr::deliverer::demux::AccessUnitSegment::LIST*>(anonymousTypedSegmentList.get());
                            if (!segments.empty()) {
                                LOG_MESSAGE("Seg pts " + porting::lexical_cast<porting::string>(segments.front().pcr.getBase()));
                            }
                        }
                    }

                    chunk->deliverStartOfChunk(m_delivererCallback);
                    // during trick-modes we maintain a zero buffer
                    m_deliveryBuffer.addChunkToDeliveryBuffer(pendingBuffer, chunk->getSegmentId(), chunk->getLabelledBitrate());
                    m_deliveryBuffer.removeDurationFromDeliveryBuffer(pendingBuffer, (m_trickModeConfiguration.m_trickModeSpeedDirection < 0));
                    m_bandwidthPolicy.setBufferDurationMs(0, pendingBuffer);
                    m_streamStatistics.setBufferDuration(0);
                } else if (chunk->getChunkType() == Chunk::SEGMENT_AUDIO) {
                    // notify test we got a chunk
                    LOG_MESSAGE("Simulate ingest of: " + chunk->getIdentifyingString());
                    delivererTestCallbacks.chunkReceived(now, type, chunk->getSegmentId(), chunk->getFirstPts().getBase());
                } else {
                    // Nothing
                }

                ingestedChunks.push_back(chunk);
            }
            updatePosition();
            return ingestedChunks;
        }

        bool FakeDeliveryQueue::reachedEndOfStream() {
            return m_deliveryBuffer.reachedEndOfStream();
        }

        bool FakeDeliveryQueue::updateBufferLevel(DurationMs changedBufferLevel) {
            bool bufferEmpty = false;
            const DurationMs bufferLevel = m_deliveryBuffer.getDeliveryBufferLevel();
            if(bufferLevel > 0 && changedBufferLevel < 0) {
                LOG_MESSAGE("Simulate delivery of: " + porting::lexical_cast<porting::string>(-changedBufferLevel) + "ms");
                m_deliveryBuffer.removeDurationFromDeliveryBuffer(-changedBufferLevel);
                const DurationMs newBufferLevel = m_deliveryBuffer.getDeliveryBufferLevel();
                m_bandwidthPolicy.setBufferDurationMs(newBufferLevel);
                m_streamStatistics.setBufferDuration(newBufferLevel);

                if(m_deliveryBuffer.reachedEndOfStream()) {
                    if (m_deliveredStartOfStream && !m_deliveredEndOfStream) {
                        m_delivererCallback.handleEndOfData();
                        m_deliveredStartOfStream = false;
                        m_deliveredEndOfStream = true;
                    }
                } else if(newBufferLevel == 0) {
                    m_statusCallback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                }
            } else {
                bufferEmpty = true;
                if (m_deliveryBuffer.reachedEndOfStream()) {
                    if (m_deliveredStartOfStream && !m_deliveredEndOfStream) {
                        m_delivererCallback.handleEndOfData();
                        m_deliveredStartOfStream = false;
                        m_deliveredEndOfStream = true;
                    }
                }
            }
            updatePosition();
            return bufferEmpty;
        }

    } // namespace test
} // namespace abr
