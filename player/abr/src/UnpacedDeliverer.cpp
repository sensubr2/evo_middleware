/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "UnpacedDeliverer.h"
#include "WorkThreadUtils.h"
#include "Chunk.h"
#include "DownloadableSegment.h"
#include "ChunkTsDemux.h"
#include "Casts.h"

#include "TsSegmentDispatcher.h"
#include "AccessUnitDispatcher.h"

namespace abr {
    namespace deliverer {
        namespace unpaced {

            UnpacedDeliverer::UnpacedDeliverer(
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
                    DelivererCallback &callback)
            : BufferDeliverer(
                    session,
                    bandwidthPolicy,
                    deliveryClock,
                    deliveryQueue,
                    streamStatistics,
                    callback,
                    config._onChangeStatsReportPeriod)
            , m_bufferManager(callbacks._getLastDisplayPts != NULL, callbacks._flushChunkTokens != NULL, config._flushCapabilities, callback, config._sessionType)
            , m_systemCounterCallback(systemCounterCallback)
            , m_systemCounter(systemCounter)
            , m_decoder(m_systemCounter)
            , m_deliveryDiscardTimer(m_systemCounter)
            , m_waitingForUnderflowTimer(m_systemCounter)
            , m_deliveryMode(deliveryMode)
            , m_maxSizePerCallback(config._maxDeliveryPerHandleData - config._maxDeliveryPerHandleData % TsSegmentationAlignment)
            , m_sessionType(config._sessionType)
            {
                LOG_MILESTONE("Using unpaced delivery, minimal internal buffering");
                if(callbacks._demux._handleTick != 0) {
                    LOG_MESSAGE("Using demuxed delivery");
                    m_segmenter.reset(new demux::ChunkTsDemux(iso13818_1::PCR().fromMilliseconds(static_cast<DurationMs>(config._delayStartMs))));
                    static_cast<demux::ChunkTsDemux*>(m_segmenter.get())->setDemuxType(
                        (callbacks._demux._handleAllPes != 0) ? demux::ChunkTsDemux::CHUNK_PES_DEMUX : demux::ChunkTsDemux::CHUNK_AU_DEMUX);

                } else {
                    LOG_MESSAGE("Using TS delivery");
                    m_segmenter.reset(new Segmenter(iso13818_1::PCR().fromMilliseconds(static_cast<DurationMs>(config._delayStartMs))));
                }
                m_bandwidthPolicy.setIsUnpaced(true);
                deliveryMode.addListener(*this);
            }

            UnpacedDeliverer::~UnpacedDeliverer() {
            }

            bool UnpacedDeliverer::isUnpaced() {
                return true;
            }

            void UnpacedDeliverer::handleThreadExit() {
                {
                    porting::mutex::scoped_lock lock(m_mutex);
                    if (m_hostHasHandledStartOfData) {
                        m_hostHasHandledStartOfData = false;
                        lock.unlock();
                        m_callback.handleEndOfData();
                    }
                }
                flush();
            }

            ChunkSegmenter& UnpacedDeliverer::getChunkSegmenter() {
                return *m_segmenter;
            }

            bool UnpacedDeliverer::handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
                return true;
            }

            void UnpacedDeliverer::notifyDeliveryModeUnchanged(const ABR_DELIVERY_MODE deliveryMode) {
                m_pendingUnchangedDeliveryMode = deliveryMode;
                m_deliveryQueue.interruptWait();
            }

            void UnpacedDeliverer::waitForDeliveryModeChangeCompletion() {
                porting::mutex::scoped_lock changeLock(m_deliveryModeChangedAcknowledgementMutex);

                struct predicate : public porting::ConditionPredicate::Predicate {
                    const UnpacedDeliverer& self;
                    predicate(const UnpacedDeliverer& _self) :self(_self) {}
                    bool operator ()() {
                        return self.m_acknowledgedDeliveryMode == self.m_deliveryMode;
                    }
                };
                predicate p(*this);
                LOG_LOW("Waiting for change completion notification.");
                m_deliveryModeChangedAcknowledgementCondition.wait(changeLock, porting::ConditionPredicate(p));
                LOG_MILESTONE("Change completion notification received.");
            }

            void UnpacedDeliverer::work() {
                //
                // Acknowledge any delivery mode changes.
                //
                if (m_pendingUnchangedDeliveryMode != ABR_DELIVERY_MODE_INVALID) {
                    LOG_LOW("Delivery state unchanged, signalling it is still " + DeliveryMode::toString(m_pendingUnchangedDeliveryMode));
                    m_callback.handleDeliveryModeChangeCompleteNotification(m_pendingUnchangedDeliveryMode, m_pendingUnchangedDeliveryMode);
                    m_pendingUnchangedDeliveryMode = ABR_DELIVERY_MODE_INVALID;
                    //
                    // Notify any threads blocked on delivery mode change that the
                    // transition is now complete.
                    //
                    m_deliveryModeChangedAcknowledgementCondition.notify_all();
                }
                if (m_deliveryMode != m_acknowledgedDeliveryMode) {
                    porting::mutex::scoped_lock changeLock(m_deliveryModeChangedAcknowledgementMutex);

                    const ABR_DELIVERY_MODE previousDeliveryMode = m_acknowledgedDeliveryMode;
                    m_acknowledgedDeliveryMode = m_deliveryMode;
                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_acknowledgedDeliveryMode) {
                        porting::mutex::scoped_lock lock(m_mutex);
                        m_needStreamingReady = true;
                    }

                    //
                    // If we've moved to discarding, then prepare for new delivery.
                    //
                    if (acknowledgedDeliveryModeIsNotDelivering()) {
                        prepareForNewDelivery();
                    }

                    //
                    // If we've moved to discarding or paused, then deliver all content
                    // queued for dispatch.
                    //
                    if (acknowledgedDeliveryModeIsNotDelivering() || m_acknowledgedDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
                        // should drop data as undeliverable?
                        dispatchSegments();
                    }

                    //
                    // Notify any threads blocked on delivery mode change that the
                    // transition is now complete.
                    //
                    m_deliveryModeChangedAcknowledgementCondition.notify_all();

                    LOG_LOW("Delivery state change acknowledged, new state is " + DeliveryMode::toString(m_acknowledgedDeliveryMode));
                    m_callback.handleDeliveryModeChangeCompleteNotification(previousDeliveryMode, m_acknowledgedDeliveryMode);

                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_acknowledgedDeliveryMode) {
                        porting::mutex::scoped_lock lock(m_mutex);
                        if (m_underflowing || m_handlingMissing) {
                            if (m_bufferManager.remainingMissingData() == 0) {
                                LOG_LOW("Clearing underflow with no more missing data on start of resync");
                            } else {
                                LOG_LOW("Clearing underflow with more missing data on start of resync");
                            }
                            m_handlingMissing = false;
                            m_underflowing = false;
                        }
                    }

                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == previousDeliveryMode) {
                        porting::mutex::scoped_lock lock(m_mutex);
                        porting::vector<BufferedChunk> bufferedChunks;
                        bufferedChunks.swap(m_bufferedChunksDuringResync);
                        lock.unlock();
                        for (porting::vector<BufferedChunk>::const_iterator chunk = bufferedChunks.begin(); chunk != bufferedChunks.end(); ++chunk) {
                            handleChunk(*chunk);
                        }
                    }
                }

                {
                    porting::mutex::scoped_lock lock(m_mutex);
                    if (m_deliveryQueue.getIsLive() && acknowledgedDeliveryModeIsNotDelivering() && m_queuedVideoSegments) {
                        const DurationMs elapsed = m_deliveryDiscardTimer.elapsed();
                        if (elapsed >= m_discardVideoSegmentsTime) {
                            LOG_MESSAGE("After " + porting::lexical_cast<porting::string>(elapsed) + "ms without streaming ready, discarding data");
                            // waited whole segment duration for delivery to start, no signal so discarding data
                            discardSegmentQueue();
                            m_queuedVideoSegments = false;
                            // Paced deliverer only raises new streaming ready on change of ECM packet
                            // We are raising it for each new segment
                            // Can we detect if the DRM information has changed?
                            m_needStreamingReady = true;
                        }
                    }

                    if (!m_queuedVideoSegments && !m_bufferedChunksDuringResync.empty()) {
                        // we need to move some chunks from the bufferedChunks queue into the segment queue
                        if (ABR_DELIVERY_MODE_NOT_DELIVERING == m_acknowledgedDeliveryMode ||
                            ABR_DELIVERY_MODE_DELIVERING == m_acknowledgedDeliveryMode) {
                            // retry ingest
                            porting::vector<BufferedChunk> bufferedChunks;
                            bufferedChunks.swap(m_bufferedChunksDuringResync);
                            lock.unlock();
                            LOG_LOW("Retrying ingest for " + porting::lexical_cast<porting::string>(bufferedChunks.size()) + " chunks");
                            for (porting::vector<BufferedChunk>::const_iterator chunk = bufferedChunks.begin(); chunk != bufferedChunks.end(); ++chunk) {
                                handleChunk(*chunk);
                            }
                        } else {
                            // if we are paused, we keep the chunks where they are until we resume - we will then raise streaming ready if needed
                            // if we are resyncing, we don't move the chunks until the resync ends
                        }
                    }
                }
            }

            void UnpacedDeliverer::prepareForNewDelivery() {
                porting::mutex::scoped_lock lock(m_mutex);
                m_lastDisplayedPts.initialise();
                m_decoder.resetTimeOffset();
                m_advancePositionDurationMs.initialise();
            }

            void UnpacedDeliverer::dispatchSegments(bool finishedWithChunk) {
                {
                    porting::mutex::scoped_lock lock(m_mutex);
                    if (acknowledgedDeliveryModeIsNotDelivering()) {
                        // @TODO Why would we want to dispatch segments if we are not delivering?
                        // We should check if this ever happens. It shouldn't. Maybe this check can be removed.
                        if (!m_segmentQueue.empty()) {
                            LOG_WARNING("Asked to dispatch segments, but we are not delivering.");
                        }
                    }
                }
                deliverSegment(m_systemCounter.get());
            }

            bool UnpacedDeliverer::rest() {

                DurationMs minimumWakeupIntervalMs = getMinimumWakeupIntervalMs();
                m_systemCounter.updateConfigParameter(&minimumWakeupIntervalMs);
                deliverSegment(m_systemCounter.get());

                abr::deliverySleep(
                    m_deliveryQueue,
                    minimumWakeupIntervalMs,
                    false);

                return true;
            }

            void UnpacedDeliverer::tick() {
            }

            void UnpacedDeliverer::flush() {
                porting::mutex::scoped_lock lock(m_mutex);

                if(m_bufferManager.canFlushEverything()) {
                    // note - flush callback will be made while we hold the mutexes locked
                    m_bufferManager.flushEverything();
                }
                m_needStreamingReady = true;
                m_decoder.resetStart();
                m_streamingReadyFollowsFlush = true;
                m_underflowing = false;
                m_handlingMissing = false;
                discardSegmentQueue();
                discardBufferedChunks();
                m_previousChunk.reset();
                m_lastDeliveredToken.initialise();

                updateBufferLevel(m_bufferManager.getBufferDuration());

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }
            }

            DeliveryPosition UnpacedDeliverer::getPositionOfDeliveredData() {
                porting::mutex::scoped_lock lock(m_mutex);
                return m_bufferManager.getCurrentPosition();
            }

            void UnpacedDeliverer::assetChanged() {
                porting::mutex::scoped_lock lock(m_mutex);

                m_bufferManager.assetChanged();
                m_needStreamingReady = true;
                m_decoder.resetStart();
                m_streamingReadyFollowsFlush = true;

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }

                if (m_hostHasHandledStartOfData) {
                    m_hostHasHandledStartOfData = false;
                    lock.unlock();
                    m_callback.handleEndOfData();
                }
            }

            void UnpacedDeliverer::flushSubtitleSegments() {
                porting::mutex::scoped_lock lock(m_mutex);

                if(m_bufferManager.canFlushStream()) {
                    unsigned int segmentId = -1;
                    m_bufferManager.flushStream(ABR_STREAM_SUBTITLE, segmentId);
                    // filter out subtitle tokens
                    porting::set<ABR_CHUNK_TOKEN> processedTokens;
                    for(porting::vector<SegmentHolderPtr>::iterator it = m_segmentQueue.begin(); it != m_segmentQueue.end();) {
                        if((*it)->streamType == ABR_STREAM_SUBTITLE) {
                            if (processedTokens.count((*it)->token) == 0) {
                                LOG_MESSAGE("Discarding chunk: " + (*it)->chunk()->getIdentifyingString());
                                processedTokens.insert((*it)->token);
                            }
                            it = m_segmentQueue.erase(it);
                        } else {
                            ++it;
                        }
                    }
                    for (porting::vector<BufferedChunk>::iterator chunk = m_bufferedChunksDuringResync.begin(); chunk != m_bufferedChunksDuringResync.end();) {
                        if ((*chunk)->getChunkType() == Chunk::SEGMENT_SUBTITLE) {
                            LOG_MESSAGE("Discarding chunk: " + (*chunk)->getIdentifyingString());
                            chunk = m_bufferedChunksDuringResync.erase(chunk);
                        } else {
                            ++chunk;
                        }
                    }
                } else {
                    if(m_bufferManager.canFlushEverything()) {
                        m_bufferManager.flushEverything();
                    }
                    // We are throwing away everything because we can't flush only subtitles
                    discardSegmentQueue();
                    discardBufferedChunks();

                    m_needStreamingReady = true;

                    m_decoder.resetStart();
                }
                updateBufferLevel(m_bufferManager.getBufferDuration());

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }
            }

            void UnpacedDeliverer::discardSegmentQueue() {
                porting::set<ABR_CHUNK_TOKEN> processedTokens;
                for (porting::vector<SegmentHolderPtr>::const_iterator seg = m_segmentQueue.begin(); seg != m_segmentQueue.end(); ++seg) {
                    // The first time we see a segment from a particular chunk, we will log that it is being discarded
                    // and subtrack any video data from the pending buffer (not quite right if we have already started delivering, but close enough)
                    if (processedTokens.count((*seg)->token) == 0) {
                        LOG_MESSAGE("Discarding chunk: " + (*seg)->chunk()->getIdentifyingString());
                        processedTokens.insert((*seg)->token);
                        if ((*seg)->streamType == ABR_STREAM_VIDEO) {
                            DurationMs duration = 0;
                            // Take into account any skipped Iframes in trickmodes in the duration of
                            // the downloadable segment.
                            (*seg)->chunk()->getDownloadableSegment()->getSegmentDurationMs(duration);
                            duration *= (*seg)->chunk()->getDownloadableSegment()->getIframeSkipCountWhileTrickPlay();
                            updateBufferLevel(m_bufferManager.getBufferDuration(), duration);
                        }

                    }
                }
                m_segmentQueue.clear();

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }
            }
            void UnpacedDeliverer::discardBufferedChunks() {
                // remove pending data for any chunk we never ingest successfully
                for (porting::vector<BufferedChunk>::const_iterator chunk = m_bufferedChunksDuringResync.begin(); chunk != m_bufferedChunksDuringResync.end(); ++chunk) {
                    LOG_MESSAGE("Discarding chunk: " + (*chunk)->getIdentifyingString());
                    switch ((*chunk)->getChunkType()) {
                    case Chunk::SEGMENT_VIDEO_START:
                    case Chunk::SEGMENT_VIDEO_MIDDLE:
                    case Chunk::SEGMENT_VIDEO_END:
                    case Chunk::VIDEO_IFRAME:
                    {
                        DurationMs duration = 0;
                        // Take into account any skipped Iframes in trickmodes in the duration of
                        // the downloadable segment.
                        (*chunk)->getDownloadableSegment()->getSegmentDurationMs(duration);
                        duration *= (*chunk)->getDownloadableSegment()->getIframeSkipCountWhileTrickPlay();
                        updateBufferLevel(m_bufferManager.getBufferDuration(), duration);
                        break;
                    }
                    default:
                        // not subtracting this segment from the buffer calculations
                        break;
                    }
                }
                m_bufferedChunksDuringResync.clear();
                m_queuedVideoSegments = false;

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }
            }

            void UnpacedDeliverer::discardEverything() {
                porting::mutex::scoped_lock lock(m_mutex);
                /// @TODO Any more state to discard?
                m_previousChunk.reset();
                discardSegmentQueue();
                discardBufferedChunks();

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }
            }

            void UnpacedDeliverer::handleChunk(const porting::shared_ptr<Chunk>& chunk) {
                porting::mutex::scoped_lock lock(m_mutex);

                if (chunk) {
                    // only process if no segments queued
                    // record time to discard current queued segment if no AbrStart
                    // once discarded, try handling chunk again

                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_acknowledgedDeliveryMode) {
                        m_bufferedChunksDuringResync.push_back(chunk);
                        return;
                    }
                    // if we have some buffered chunks, all later chunks must also be buffered to preserve the chunk order
                    if (m_queuedVideoSegments || !m_bufferedChunksDuringResync.empty()) {
                        m_bufferedChunksDuringResync.push_back(chunk);
                        LOG_LOW("Deferring ingest for " + chunk->getDownloadableSegment()->getLoggingId());
                        return;
                    }
                    if (chunk->isFirstSegment()) {
                        //if this is the first chunk then notify the host
                        if (!m_hostHasHandledStartOfData) {
                            m_callback.handleStartOfData();
                            m_hostHasHandledStartOfData = true;
                        }
                    }
                    porting::shared_ptr<DownloadableSegment> downloadableSegment(chunk->getDownloadableSegment());
                    // Take into account any skipped Iframes in trickmodes in the duration of
                    // the downloadable segment.
                    DurationMs duration = 0;
                    downloadableSegment->getSegmentDurationMs(duration);
                    duration *= downloadableSegment->getIframeSkipCountWhileTrickPlay();
                    ABR_STREAM_TYPE type;
                    abr_uint16_t streamId = static_cast<abr_uint16_t>(downloadableSegment->getSegmentInfo()._info.streamId);

                    bool isDiscontinuity =
                        (downloadableSegment->isFirstSegmentAfterDiscontinuity() ||
                            downloadableSegment->isFirstSegmentAfterInternalDiscontinuity());

                    LOG_MESSAGE("Ingesting chunk: " + downloadableSegment->getLoggingId());
                    downloadableSegment->addCsmLicense(m_nextCsmLicense);

                    ABR_CHUNK_TOKEN token = m_bufferManager.getNewToken();

                    if (m_bufferManager.canUseRealTokens() || m_sessionType == ABR_SESSION_TYPE_NRTRECORDING) {
                        chunk->setChunkToken(token);
                    }
                    else {
                        chunk->setChunkToken(streamId);
                    }

                    porting::shared_ptr<Chunk> previousChunkPointer;
                    switch (chunk->getChunkType())
                    {
                    case Chunk::MISSING_VIDEO:
                        type = ABR_STREAM_VIDEO;
                        downloadableSegment->invalidate();
                        if (m_segmenter->usesSoftwareDemux()) {
                            iso13818_1::PCR nullTime;
                            demux::AccessUnitSegment segment(nullTime, demux::AccessUnitSegment::START_OF_CHUNK);
                            segment.setChunk(chunk);
                            SegmentHolder<demux::AccessUnitSegment>* nextSegment = new SegmentHolder<demux::AccessUnitSegment>(segment);
                            nextSegment->streamId = streamId;
                            nextSegment->streamType = type;
                            nextSegment->duration = duration;
                            nextSegment->missing = true;
                            nextSegment->token = token;
                            nextSegment->discontinuity = isDiscontinuity;
                            m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                        }
                        else {
                            unsigned char* nullSegment = NULL;
                            unsigned long nullLength = 0;
                            TsSegment::Timestamp nullTime;
                            TsSegment segment(nullSegment, nullLength, nullTime, true, false, TsSegment::START_OF_CHUNK);
                            segment.setChunk(chunk);
                            SegmentHolder<TsSegment>* nextSegment = new SegmentHolder<TsSegment>(segment);
                            nextSegment->streamId = streamId;
                            nextSegment->streamType = type;
                            nextSegment->duration = duration;
                            nextSegment->missing = true;
                            nextSegment->token = token;
                            nextSegment->discontinuity = isDiscontinuity;
                            m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                        }
                        break;
                    case Chunk::SEGMENT_VIDEO_START:
                    case Chunk::SEGMENT_VIDEO_MIDDLE:
                    case Chunk::SEGMENT_VIDEO_END:
                    case Chunk::VIDEO_IFRAME:
                    {
                        type = ABR_STREAM_VIDEO;
                        m_streamStatistics.setDownloadedChunkInfo(chunk->getSegmentId(), chunk->getSegmentBufferUsage(), saturating_cast<unsigned long>(chunk->getDownloadableSegment()->getBitrate()));
                        if (m_segmenter->usesSoftwareDemux()) {
                            handleAuSegmentedChunk(chunk, type, streamId, token, chunk->getSegmentId(), chunk->getFirstPts().getBase(), duration);
                        }
                        else {
                            handleTsSegmentedChunk(chunk, type, streamId, token, chunk->getSegmentId(), chunk->getFirstPts().getBase(), duration);
                        }
                        if (duration > 0) {
                            m_queuedVideoSegments = true;
                            m_deliveryDiscardTimer.restart();
                            // we will wait for at least the current segment duration before discarding it
                            // and moving on to the next segment, for really tiny segments we will wait at least 1 second
                            m_discardVideoSegmentsTime = porting::max(duration, DurationMs(1000));
                        }
                    }
                    break;
                    case Chunk::SEGMENT_SUBTITLE:
                        type = ABR_STREAM_SUBTITLE;
                        {
                            porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
                                chunk->releaseSegmentsList<WebVTTSegment::LIST>(chunk, previousChunkPointer,
                                    downloadableSegment->isFirstSegmentAfterDiscontinuity(), downloadableSegment->isFirstSegmentAfterInternalDiscontinuity());
                            if (chunkSegments.get() != NULL) {
                                WebVTTSegment::LIST &segments = *static_cast<WebVTTSegment::LIST*>(chunkSegments.get());

                                for (WebVTTSegment::LIST::iterator segment = segments.begin(); segment != segments.end(); ++segment) {
                                    // check segment length and merge
                                    SegmentHolder<WebVTTSegment>* nextSegment = new SegmentHolder<WebVTTSegment>(*segment);
                                    nextSegment->streamId = streamId;
                                    nextSegment->streamType = type;
                                    nextSegment->segmentId = chunk->getSegmentId();
                                    nextSegment->pts = chunk->getFirstPts().getBase();
                                    nextSegment->duration = duration;
                                    nextSegment->token = token;
                                    nextSegment->discontinuity = isDiscontinuity && segment == segments.begin();
                                    m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                                }
                            }
                            else {
                                LOG_ERROR("No segments available for: " + downloadableSegment->getLoggingId());
                            }
                        }
                        break;
                    case Chunk::MISSING_AUDIO:
                        type = ABR_STREAM_AUDIO;
                        downloadableSegment->invalidate();
                        {
                            iso13818_1::TS_PAYLOAD_PORTIONS nullData;
                            iso13818_1::PCR nullTime;
                            AudioSegment segment(nullData, nullTime, true);
                            segment.setChunk(chunk);
                            SegmentHolder<AudioSegment>* nextSegment = new SegmentHolder<AudioSegment>(segment);
                            nextSegment->streamId = streamId;
                            nextSegment->streamType = type;
                            nextSegment->duration = duration;
                            nextSegment->missing = true;
                            nextSegment->token = token;
                            nextSegment->discontinuity = isDiscontinuity;
                            m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                        }
                        break;
                    case Chunk::SEGMENT_AUDIO:
                        type = ABR_STREAM_AUDIO;
                        {
                            porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
                                chunk->releaseSegmentsList<AudioSegment::LIST>(chunk, previousChunkPointer,
                                    downloadableSegment->isFirstSegmentAfterDiscontinuity(), downloadableSegment->isFirstSegmentAfterInternalDiscontinuity());
                            if (chunkSegments.get() != NULL) {
                                AudioSegment::LIST &segments = *static_cast<AudioSegment::LIST*>(chunkSegments.get());
                                if (!segments.empty()) {
                                    for (AudioSegment::LIST::iterator segment = segments.begin(); segment != segments.end(); ++segment) {
                                        // check segment length and merge
                                        SegmentHolder<AudioSegment>* nextSegment = new SegmentHolder<AudioSegment>(*segment);
                                        nextSegment->streamId = streamId;
                                        nextSegment->streamType = type;
                                        nextSegment->segmentId = chunk->getSegmentId();
                                        nextSegment->pts = chunk->getFirstPts().getBase();
                                        nextSegment->duration = duration;
                                        nextSegment->token = token;
                                        nextSegment->discontinuity = isDiscontinuity && segment == segments.begin();
                                        m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                                    }
                                }
                                else {
                                    LOG_ERROR("No segments available for: " + downloadableSegment->getLoggingId());
                                }
                            }
                            else {
                                LOG_ERROR("No segments available for: " + downloadableSegment->getLoggingId());
                            }
                        }
                        break;
                    case Chunk::BUFFER_RECEIVER_IS_STUCK:
                    case Chunk::FLUSH:
                    case Chunk::ASSET_CHANGE:
                    case Chunk::DOWNLOAD_INITIALISER:
                    case Chunk::ABANDON_CURRENT_SEGMENT:
                    case Chunk::SEND_INFO:
                    case Chunk::FLUSH_SUBS_ONLY:
                        LOG_ASSERT_ALWAYS("Unexpected chunk type: " + porting::lexical_cast<porting::string>(chunk->getChunkType()));
                        break;
                    }
                }
            }

            void UnpacedDeliverer::handleTsSegmentedChunk(const porting::shared_ptr<Chunk>& chunk, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, ABR_CHUNK_TOKEN token, unsigned long segmentId, ABR_PTS_90_KHZ pts, DurationMs duration) {
                bool storeThisChunk = false;
                Segmenter* segmenter = static_cast<Segmenter*>(m_segmenter.get());
                TsSegment::LIST segments;
                if(segmenter->ingestSegments(chunk, m_previousChunk, segments)) {
                    // ++m_streamCount;
                }

                checkAndDeliverTsStreamingReady(chunk, segments);

                TsSegmentDispatcher dispatcher(m_maxSizePerCallback);
                for(TsSegment::LIST::iterator segment = segments.begin(); segment != segments.end(); ++segment) {
                    if (segment->storeThisChunk()) {
                        storeThisChunk = true;
                    }
                    dispatcher.addSegment(*segment);
                }
                if (!dispatcher.empty()) {
                    TsSegmentDispatcher::iterator i = dispatcher.begin();
                    bool segmentPushed = false;
                    while (i != dispatcher.end()) {
                        TsSegment s = dispatcher.getSegmentForDelivery(i);
                        // In case IFrame chunks have been segmented, there will be 3 empty segments with non empty length.
                        // These are not going to be delivered.
                        if((s.type != TsSegment::NORMAL) || (s.tsLength != 0 && s.ts != NULL)) {
                            SegmentHolder<TsSegment>* nextSegment = new SegmentHolder<TsSegment>(s);
                            nextSegment->streamId = streamId;
                            nextSegment->streamType = streamType;
                            nextSegment->segmentId = segmentId;
                            nextSegment->pts = pts;
                            nextSegment->duration = duration;
                            nextSegment->token = token;
                            // Flag a discontinuity if this is the first segment from this chunk and the chunk is the
                            // first after a discontinuity.
                            nextSegment->discontinuity = (chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity() ||
                                    chunk->getDownloadableSegment()->isFirstSegmentAfterInternalDiscontinuity()) &&
                                !segmentPushed;
                            segmentPushed = true;
                            m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                        }
                    }
                }
                if (storeThisChunk) {
                    m_previousChunk = chunk;
                } else {
                    m_previousChunk.reset();
                }
            }

            void UnpacedDeliverer::checkAndDeliverTsStreamingReady(const porting::shared_ptr<Chunk>& chunk, const TsSegment::LIST &segments) {
                if (!segments.empty() && m_needStreamingReady &&
                    segments.front().type != TsSegment::END_OF_STREAM) { // no point to deliver streaming ready if this is an end of stream

                    LOG_LOW("Performing streaming ready (ts)");
                    const ABR_CHUNK_INFO info = *chunk;
                    m_callback.handleStreamingReady(info, m_streamingReadyFollowsFlush, false);
                    m_needStreamingReady = false;
                    m_streamingReadyFollowsFlush = false;
                }
            }

            void UnpacedDeliverer::checkAndDeliverAuStreamingReady(const porting::shared_ptr<Chunk>& chunk, const demux::AccessUnitSegment::LIST &segments) {
                if (!segments.empty() && m_needStreamingReady &&
                    segments.front().type != demux::AccessUnitSegment::END_OF_STREAM) { // no point to deliver streaming ready if this is an end of stream

                    LOG_LOW("Performing streaming ready (au)");
                    demux::AccessUnitDispatcher dispatcher(m_callback);
                    if(dispatcher.deliverDemuxDataAvailable(segments)) {
                        m_needStreamingReady = false;
                    }
                }
            }

            void UnpacedDeliverer::handleAuSegmentedChunk(const porting::shared_ptr<Chunk>& chunk, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, ABR_CHUNK_TOKEN token, unsigned long segmentId, ABR_PTS_90_KHZ pts, DurationMs duration) {
                bool storeThisChunk = false;
                demux::ChunkTsDemux* segmenter = static_cast<demux::ChunkTsDemux*>(m_segmenter.get());
                demux::AccessUnitSegment::LIST segments;
                if(segmenter->ingestSegments(chunk, m_previousChunk, segments)) {
                    // ++m_streamCount;
                }

                checkAndDeliverAuStreamingReady(chunk, segments);

                for(demux::AccessUnitSegment::LIST::iterator segment = segments.begin(); segment != segments.end(); ++segment) {
                    if (segment->storeThisChunk()) {
                        storeThisChunk = true;
                    }
                    SegmentHolder<demux::AccessUnitSegment>* nextSegment = new SegmentHolder<demux::AccessUnitSegment>(*segment);
                    nextSegment->streamId = streamId;
                    nextSegment->streamType = streamType;
                    nextSegment->segmentId = segmentId;
                    nextSegment->pts = pts;
                    nextSegment->duration = duration;
                    nextSegment->token = token;
                    // Flag a discontinuity if this is the first segment from this chunk and the chunk is the
                    // first after a discontinuity.
                    nextSegment->discontinuity = (chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity() ||
                            chunk->getDownloadableSegment()->isFirstSegmentAfterInternalDiscontinuity()) &&
                        segment == segments.begin();
                    m_segmentQueue.push_back(SegmentHolderPtr(nextSegment));
                }
                if (storeThisChunk) {
                    m_previousChunk = chunk;
                } else {
                    m_previousChunk.reset();
                }
            }

            void UnpacedDeliverer::handleDecoderStarted() {
                m_decoder.start();
            }

            void UnpacedDeliverer::handleUnderflow() {
                porting::mutex::scoped_lock lock(m_mutex);
                underflow();
            }

            void UnpacedDeliverer::underflow() {
                AbsoluteTimeValue now = m_systemCounter.get();
                LOG_MESSAGE("Received underflow notification, will resume delivery after missing segment's duration");
                {
                    // Decoder underflow is how we know the middleware has reached the point of delivering a missing segment, so reset bool.
                    m_handlingMissing = false;
                    // underflow, next pts should be last pts before underflow started
                    // get last pts
                    ABR_PTS_90_KHZ lastDisplayPts;
                    bool lastDisplayPtsCallbackExist = m_systemCounterCallback.getLastDisplayPts(lastDisplayPts);
                    if (!lastDisplayPtsCallbackExist) {
                        m_decoder.setPtsByStartTime(lastDisplayPts);
                    }

                    // tell buffer manager this is the start point for underflow
                    if(shouldUpdateBufferLevelFromPts(lastDisplayPtsCallbackExist, lastDisplayPts)) {
                        m_bufferManager.updateBufferLevelFromPts(now, lastDisplayPts);
                        m_lastDisplayedPts = lastDisplayPts;
                    }

                    if (m_bufferManager.underflowed(now, lastDisplayPts)) {
                        // have missing data range
                        // need to stop delivering data
                        // queue up delayed wait
                        m_underflowing = true;
                        m_seenDataSinceUnderflow = false;
                    }
                    updateBufferLevel(m_bufferManager.getBufferDuration());

                    if (m_deliveryPositionStorage != NULL) {
                        m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                    }
                }
            }

            void UnpacedDeliverer::handleExpiredTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {
                porting::mutex::scoped_lock lock(m_mutex);
                m_bufferManager.discardTokens(tokens, tokenCount);
                updateBufferLevel(m_bufferManager.getBufferDuration());

                if (m_deliveryPositionStorage != NULL) {
                    m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                }
            }

            void UnpacedDeliverer::updateBufferLevel(const DurationMs bufferLevel, const DurationMs pendingToRemove) {
                if(pendingToRemove) {
                    LOG_LOW("Updating buffer duration: " + porting::lexical_cast<porting::string>(bufferLevel) + "ms"
                        + " (removing " + porting::lexical_cast<porting::string>(pendingToRemove) + "ms of pending data");
                    m_lastBufferLevelReported = bufferLevel;
                } else if(m_lastBufferLevelReported != bufferLevel) {
                    LOG_LOW("Updating buffer duration: " + porting::lexical_cast<porting::string>(bufferLevel) + "ms");
                    m_lastBufferLevelReported = bufferLevel;
                } else {
                    // nothing to report
                }
                setBufferDuration(bufferLevel, pendingToRemove);
            }

            void UnpacedDeliverer::deliverSegment(AbsoluteTimeValue now) {
                bool keepGoing = true;
                bool reachedEndOfStream = false;
                while(keepGoing) {
                    SegmentHolderPtr nextSegment;
                    {
                        porting::mutex::scoped_lock lock(m_mutex);

                        ABR_PTS_90_KHZ lastDisplayPts;
                        bool lastDisplayPtsCallbackExist = m_systemCounterCallback.getLastDisplayPts(lastDisplayPts);
                        if (!lastDisplayPtsCallbackExist) {
                            m_decoder.setPtsByStartTime(lastDisplayPts);
                        }
                        if(!m_underflowing) {
                            if (shouldUpdateBufferLevelFromPts(lastDisplayPtsCallbackExist, lastDisplayPts)) {
                                LOG_LOW("lastDisplayPts= " + porting::lexical_cast<porting::string>(lastDisplayPts) +" m_lastDisplayedPts= " + porting::lexical_cast<porting::string>(m_lastDisplayedPts));
                                m_bufferManager.updateBufferLevelFromPts(now, lastDisplayPts);
                                m_lastDisplayedPts = lastDisplayPts;
                            }
                        } else {
                            if(!m_bufferManager.updateMissingData(now)) {
                                m_underflowing = false;
                            } else {
                                LOG_LOW("Still " + porting::lexical_cast<porting::string>(m_bufferManager.remainingMissingData()) + " of missing data");
                            }
                        }

                        DurationMs pendingDuration = 0;

                        if(m_handlingMissing && m_waitingForUnderflowTimer.elapsed() >= m_forceUnderflowPoint) {
                            // we waited for an undeflow. Since it didn't come, force undeflow
                            LOG_LOW("Waited for " + porting::lexical_cast<porting::string>(m_forceUnderflowPoint) + "ms but no underflow. Will force undeflow.");
                            underflow();
                        }

                        if(!m_segmentQueue.empty() && !m_underflowing && (m_acknowledgedDeliveryMode == ABR_DELIVERY_MODE_DELIVERING) && !m_handlingMissing) {
                            nextSegment = m_segmentQueue.front();
                            m_segmentQueue.erase(m_segmentQueue.begin());

                            if(m_lastDeliveredToken != nextSegment->token) {
                                LOG_MESSAGE("Now delivering " + (nextSegment->missing ? "Missing " : "") + "chunk with token "
                                            + porting::lexical_cast<porting::string>(nextSegment->token) + ", id="
                                            + porting::lexical_cast<porting::string>(nextSegment->segmentId) + ", dur="
                                            + porting::lexical_cast<porting::string>(nextSegment->duration)
                                            + " and " + nextSegment->chunk()->getIdentifyingString());
                                m_lastDeliveredToken = nextSegment->token;

                                if(nextSegment->streamType == ABR_STREAM_VIDEO && !nextSegment->missing) {
                                    m_queuedVideoSegments = false;
                                    if(nextSegment->chunk() != NULL) {
                                        if(nextSegment->chunk()->getDownloadableSegment() &&
                                           nextSegment->chunk()->getDownloadableSegment()->IsIFrame()) {
                                            // advance position by segment duration to ensure we track our position accurately - even when there is a
                                            // getLastDisplayPts callback supplied we don't want to rely on it as it doesn't get updated immediately the
                                            // frame is delivered, and may give us weird values if there are discontinuities in the content.
                                            m_advancePositionDurationMs = nextSegment->duration;

                                            //getCurrentPosition for Live is based on "timeFromStartOfBuffer + TimeSinceStartOfChunk". Iframe trick play delivery does not go through buffer management so TimeSinceStartOfChunk is not updated. Due to this position jumps as per segment duration.
                                            //To handle this if playing in same segment then update TimeSinceStartOfChunk by m_advancePosition value else reset to 0 on segment change.
                                            //This is not same as advancePosition() becasue advancePosition() call updates only timeSinceFlush value.
                                            if( m_deliveryQueue.getIsLive()){
                                                if(m_bufferManager.getLatestSegmentId() != nextSegment->chunk()->getSegmentId()){
                                                    m_bufferManager.resetTimeSinceStartOfChunk();
                                                }
                                                else{
                                                    if (getTrickModeConfiguration().m_trickModeSpeedDirection > 0) {
                                                        m_bufferManager.advanceTimeSinceStartOfChunk(m_advancePositionDurationMs);
                                                    }else{
                                                        m_bufferManager.advanceTimeSinceStartOfChunk(-m_advancePositionDurationMs);
                                                    }
                                                }
                                            }
                                            // in any case, the last delivered iframe is stored without waiting for its last displayed pts
                                            m_bufferManager.setLatestSegmentId(nextSegment->chunk()->getSegmentId(), nextSegment->chunk()->getLabelledBitrate());

                                            if (getTrickModeConfiguration().m_trickModeSpeedDirection > 0) {
                                                m_bufferManager.advancePosition(m_advancePositionDurationMs);
                                                LOG_MESSAGE("Advancing by " + porting::lexical_cast<porting::string>(m_advancePositionDurationMs) + "ms for " + nextSegment->chunk()->getIdentifyingString());
                                            } else {
                                                m_bufferManager.advancePosition(-m_advancePositionDurationMs);
                                                LOG_MESSAGE("Reversing by " + porting::lexical_cast<porting::string>(-m_advancePositionDurationMs) + "ms for " + nextSegment->chunk()->getIdentifyingString());
                                            }
                                            //reset the value
                                            m_advancePositionDurationMs = 0;
                                        }
                                        m_streamStatistics.setDecoderChunkInfo(nextSegment->segmentId, nextSegment->chunk()->getSegmentBufferUsage(),
                                            saturating_cast<unsigned long>(nextSegment->chunk()->getDownloadableSegment()->getBitrate()),
                                            saturating_cast<unsigned long>(nextSegment->chunk()->getDownloadableSegment()->getLabelledBitrateAsBitsPerSecond()));
                                    } else {
                                        LOG_WARNING("Chunk with token " + porting::lexical_cast<porting::string>(nextSegment->token) + " is NULL");
                                    }
                                }
                            }

                            // is first delivery for this token?
                            // is segment missing?
                            if(nextSegment->missing) {
                                pendingDuration = m_bufferManager.deliveredMissingSegment(nextSegment->token, nextSegment->streamType, nextSegment->streamId, nextSegment->duration);
                            } else {
                                porting::string label;
                                if (nextSegment->chunk() != NULL) {
                                    label = nextSegment->chunk()->getLabelledBitrate();
                                }
                                pendingDuration = m_bufferManager.deliveredSegment(nextSegment->token, nextSegment->streamType, nextSegment->streamId,
                                    nextSegment->segmentId, label, nextSegment->pts, nextSegment->duration, nextSegment->discontinuity);
                            }
                            if(nextSegment->streamType != ABR_STREAM_VIDEO) {
                                pendingDuration = 0;
                            }
                        }

                        m_nextDeliveryQueued = false;

                        updateBufferLevel(m_bufferManager.getBufferDuration(), pendingDuration);

                        if(m_deliveryPositionStorage != NULL) {
                            m_deliveryPositionStorage->setDeliveryPosition(m_bufferManager.getCurrentPosition());
                        }

                        keepGoing = !m_segmentQueue.empty() && !m_underflowing && (m_acknowledgedDeliveryMode == ABR_DELIVERY_MODE_DELIVERING) && !m_handlingMissing;
                    }

                    if(nextSegment) {
                        reachedEndOfStream |= nextSegment->deliverSegment(this);
                    }
                }

                if(reachedEndOfStream) {
                    {
                        porting::mutex::scoped_lock lock(m_mutex);
                        if (m_hostHasHandledStartOfData) {
                            m_hostHasHandledStartOfData = false;
                            lock.unlock();
                            m_callback.handleEndOfData();
                        }
                    }
                    prepareForNewDelivery();
                }
            }

            bool UnpacedDeliverer::deliverSegment(TsSegment &segment) {
                bool endOfStream = false;
                switch(segment.type)
                {
                case TsSegment::START_OF_CHUNK:
                    if (segment.getChunk()->isSegmentDownloaded()) {
                        LOG_MESSAGE("Now delivering from chunk " + segment.getChunk()->getIdentifyingString());
                        segment.getChunk()->deliverStartOfChunk(m_callback);
                        m_seenDataSinceUnderflow = true;
                    } else {
                        handleMissingSegment(segment);
                    }
                    break;
                case TsSegment::NORMAL:
                    m_callback.handleData(segment.ts, segment.tsLength, segment.m_streamInfo);
                    break;
                case TsSegment::END_OF_CHUNK:
                    LOG_MESSAGE("Now delivering ts END OF chunk " + segment.getChunk()->getIdentifyingString());
                    if (m_sessionType == ABR_SESSION_TYPE_NRTRECORDING) {
                        // This is an NRTR session, it will be persisted, not buffered, so once it has left, we are done with it.
                        ABR_CHUNK_TOKEN_ENTRY entry;
                        entry.value = segment.getChunk()->getChunkToken();
                        handleExpiredTokens(&entry, 1);
                    }
                    processEndOfChunk(segment.getChunk());
                    break;
                case TsSegment::RENDER_TRIGGER:
                    if (getTrickModeConfiguration().m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) {
                        m_callback.renderData(ABR_RENDER_TYPE_STEP);
                    }
                    break;
                case TsSegment::END_OF_STREAM:
                    LOG_LOW("End of video stream");
                    endOfStream = true;
                    break;
                case TsSegment::STREAM_RETUNE:
                case TsSegment::ECM_SWITCH:
                case TsSegment::WEBVTT_TIMEREF:
                    LOG_WARNING("Unhandled segment type: " + porting::lexical_cast<porting::string>(segment.type));
                    break;
                }
                return endOfStream;
            }

            bool UnpacedDeliverer::deliverSegment(demux::AccessUnitSegment &segment) {
                bool endOfStream = false;
                switch(segment.type)
                {
                case demux::AccessUnitSegment::START_OF_CHUNK:
                    if (segment.getChunk()->isSegmentDownloaded()) {
                        LOG_MESSAGE("Now delivering from chunk " + segment.getChunk()->getIdentifyingString());
                        segment.getChunk()->deliverStartOfChunk(m_callback);
                        m_seenDataSinceUnderflow = true;
                    } else {
                        handleMissingSegment(segment);
                    }
                    break;
                case demux::AccessUnitSegment::NORMAL:
                    {
                        demux::AccessUnitDispatcher dispatcher(m_callback);
                        dispatcher.deliverSegment(segment, m_segmenter->getVideoPid(), m_segmenter->getAudioPid(), getTrickModeConfiguration().m_trickModeType);
                    }
                    break;
                case demux::AccessUnitSegment::END_OF_CHUNK:
                    if (m_sessionType == ABR_SESSION_TYPE_NRTRECORDING) {
                        // This is an NRTR session, it will be persisted, not buffered, so once it has left, we are done with it.
                        ABR_CHUNK_TOKEN_ENTRY entry;
                        entry.value = segment.getChunk()->getChunkToken();
                        handleExpiredTokens(&entry, 1);
                    }
                    processEndOfChunk(segment.getChunk());
                    break;
                case demux::AccessUnitSegment::RENDER_TRIGGER:
                    if (getTrickModeConfiguration().m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) {
                        m_callback.renderData(ABR_RENDER_TYPE_STEP);
                    }
                    break;
                case demux::AccessUnitSegment::END_OF_STREAM:
                    LOG_LOW("End of video stream");
                    endOfStream = true;
                    break;
                case demux::AccessUnitSegment::STREAM_RETUNE:
                case demux::AccessUnitSegment::ECM_SWITCH:
                case demux::AccessUnitSegment::WEBVTT_TIMEREF:
                    LOG_WARNING("Unhandled segment type: " + porting::lexical_cast<porting::string>(segment.type));
                    break;
                }
                return endOfStream;
            }

            bool UnpacedDeliverer::deliverSegment(AudioSegment &segment) {
                bool endOfStream = false;
                switch(segment.type)
                {
                case AudioSegment::START_OF_CHUNK:
                    if (segment.getChunk()->isSegmentDownloaded()) {
                        LOG_MESSAGE("Now delivering Audio from chunk " + segment.getChunk()->getIdentifyingString());
                        segment.getChunk()->deliverStartOfChunk(m_callback);
                    } else {
                        handleMissingSegment(segment);
                    }
                    break;
                case AudioSegment::NORMAL:
                    segment.deliverSegment(m_callback);
                    break;
                case AudioSegment::END_OF_CHUNK:
                    LOG_MESSAGE("Now delivering audio END OF chunk " + segment.getChunk()->getIdentifyingString());
                    m_callback.handleEndOfChunk();
                    break;
                case AudioSegment::END_OF_STREAM:
                    LOG_LOW("End of audio stream");
                    endOfStream = true;
                    break;
                case AudioSegment::STREAM_RETUNE:
                case AudioSegment::ECM_SWITCH:
                case AudioSegment::WEBVTT_TIMEREF:
                case AudioSegment::RENDER_TRIGGER:
                    LOG_WARNING("Unhandled segment type: " + porting::lexical_cast<porting::string>(segment.type));
                    break;
                }
                return endOfStream;
            }
            bool UnpacedDeliverer::deliverSegment(WebVTTSegment &segment) {
                bool endOfStream = false;
                switch(segment.type)
                {
                case WebVTTSegment::WEBVTT_TIMEREF:
                    LOG_MESSAGE("Now delivering WebVTT subtitles from chunk " + segment.getChunk()->getIdentifyingString());
                    segment.getChunk()->deliverStartOfChunk(m_callback);
                    segment.deliverSegment(m_callback);
                    break;
                case WebVTTSegment::END_OF_STREAM:
                    LOG_LOW("End of subtitle stream");
                    endOfStream = true;
                    break;
                case WebVTTSegment::START_OF_CHUNK:
                case WebVTTSegment::NORMAL:
                case WebVTTSegment::END_OF_CHUNK:
                case WebVTTSegment::STREAM_RETUNE:
                case WebVTTSegment::ECM_SWITCH:
                case WebVTTSegment::RENDER_TRIGGER:
                    LOG_WARNING("Unhandled segment type: " + porting::lexical_cast<porting::string>(segment.type));
                    break;
                }
                return endOfStream;
            }

            void UnpacedDeliverer::processEndOfChunk(Chunk* chunk) {
                m_streamStatistics.adjustBufferLevel(-static_cast<long>(chunk->getDownloadableSegment()->getSize()));
                LOG_MESSAGE("Now delivering END OF chunk " + chunk->getIdentifyingString());
                m_callback.handleEndOfChunk();
            }

            bool UnpacedDeliverer::shouldUpdateBufferLevelFromPts(const bool lastDisplayPtsCallbackExist, const ABR_PTS_90_KHZ lastDisplayPts) {
                // m_mutex and m_decoderStartMutex should be locked when calling this
                bool shouldUpdate =
                    ((lastDisplayPtsCallbackExist && (lastDisplayPts != m_lastDisplayedPts)) || (!lastDisplayPtsCallbackExist && m_decoder.hasStarted()));
                return shouldUpdate;
            }

            bool UnpacedDeliverer::acknowledgedDeliveryModeIsNotDelivering() {
                return (m_acknowledgedDeliveryMode == ABR_DELIVERY_MODE_NOT_DELIVERING || m_acknowledgedDeliveryMode == ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
            }

            void UnpacedDeliverer::handleMissingSegment(Segment &segment) {
                LOG_MESSAGE("Now delivering missing chunk " + segment.getChunk()->getIdentifyingString());
                m_callback.handleStartOfChunk(NULL);

                if (m_sessionType == ABR_SESSION_TYPE_NRTRECORDING) {
                    // This is an NRTR session (demuxed) all the data is cached by the client on the download side
                    // of things, and we throw the data away internally so we will not be uderflowing (as we are not
                    // really delivering...) We still need to reduce the buffer size by the chunk duration though so
                    // we know we're not filling up the circular buffer...
                    ABR_CHUNK_TOKEN_ENTRY entry;
                    entry.value = segment.getChunk()->getChunkToken();
                    handleExpiredTokens(&entry, 1);
                    m_streamStatistics.adjustBufferLevel(-static_cast<long>(segment.getChunk()->getDownloadableSegment()->getSize()));
                } else {
                    m_handlingMissing = true;
                    // start the timer to wait for undeflow. If it's not received in 10s, deliverer will unblock
                    m_waitingForUnderflowTimer.restart();

                    // how long until this segment would have been needed? (and thus, when we'd expect the decoder underflow)
                    // taking into account any skipped frames in trickmodes
                    DurationMs missingSegDur = 0;
                    segment.getChunk()->getDownloadableSegment()->getSegmentDurationMs(missingSegDur);
                    missingSegDur *= segment.getChunk()->getDownloadableSegment()->getIframeSkipCountWhileTrickPlay();
                    m_forceUnderflowPoint = porting::max(DurationMs(500), m_bufferManager.getBufferDuration() - missingSegDur);

                    // If we are already underflowing, we will not receive the underflow notification when desired, so do it ourselves now
                    if (!m_seenDataSinceUnderflow) {
                        LOG_LOW("Already underflowing so wont receive external call, trigger ourselves");
                        handleUnderflow();
                    }
                }
            }

        } // namespace unpaced
    } // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
