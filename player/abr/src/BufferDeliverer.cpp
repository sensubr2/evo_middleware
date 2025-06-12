/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "BufferDeliverer.h"

#include "AbrCommon.h"
#include "BandwidthPolicy.h"
#include "ChunkFlushTrigger.h"
#include "ChunkSendInfo.h"
#include "DeliveryPosition.h"
#include "ChunkCsmLicense.h"
#include "SystemCounter.h"
#include "Chunk.h"
#include "DelivererContextLoop.h"
#include "SessionLogGuard.h"

#include <stdlib.h>

namespace abr { namespace deliverer {

BufferDeliverer::BufferDeliverer(ABR_SESSION session,
    BaseBandwidthPolicy &bandwidthPolicy,
    DeliveryClock &deliveryClock,
    BaseDeliveryQueue &deliveryQueue,
    StreamStatistics &streamStatistics,
    DelivererCallback &callback,
    const unsigned int onChangeStatsReportPeriod) :
//protected members
    m_session(session),
    m_deliveryQueue(deliveryQueue),
    m_streamStatistics(streamStatistics),
    m_callback(callback),
    m_deliveryClock(deliveryClock),
    m_bandwidthPolicy(bandwidthPolicy),
    m_deliveryPositionStorage(NULL),
//private members
    m_chunkDeliveryMode(Chunk::DELIVER),
    m_moribund(false) {
    m_deliveryClock.setOnChangeStatsReportPeriod(onChangeStatsReportPeriod);
}

BufferDeliverer::~BufferDeliverer() {
    LOG_LOW("BufferDeliverer Destructor");
    shutdown();
}

bool BufferDeliverer::isMoribund() {
    porting::mutex::scoped_lock lock(m_moribundMutex);
    return m_moribund;
}

void BufferDeliverer::start() {
    ThreadObject<BufferDeliverer>::start(*this);
}

void BufferDeliverer::shutdown() {
#ifdef ABR_ENABLE_LOGGING
    const unsigned long startTime = porting::getMillisecondCounter();
#endif
    porting::mutex::scoped_lock lock(m_moribundMutex);
    if (!m_moribund) {
        m_moribund = true;
        // unlock, so other threads can see the change in status
        lock.unlock();
        m_deliveryQueue.interruptWait();
        LOG_LOW("Waiting for Deliverer thread to exit");
        ThreadObject<BufferDeliverer>::join();
        LOG_LOW("Shutdown took " + porting::lexical_cast<porting::string>(porting::getMillisecondCounter() - startTime) + "ms to complete");
        LOG_MILESTONE("BufferDeliverer shut down");
    }
}

void BufferDeliverer::updateDeliveryTime() {
    if(m_deliveryClock.updateDeliveryTime()) {
        tick();
    }

    if(m_deliveryClock.updateStatsTime(false)) {
        m_streamStatistics.exposeStats(&m_callback);
    }
}

void BufferDeliverer::operator()() {
    const SessionLogGuard logGuard(m_session, "Deliverer");
    while(true) {
        if (!isMoribund()) {
            DelivererContextLoop ctx;
            //take segments (possibly from multiple chunks) for delivery
            receiveChunks();
            //do some work ... this will have some cost
            work();
            //work out how long has elapsed
            updateDeliveryTime();
        } else {
            // dead, break out of loop
            break;
        }
        //go to sleep
        if (isMoribund()) {
            // state changed while we were working
            // dead, break out of loop
            break;
        } else if (rest()) {
            //if it did sleep, work out how long has elapsed
            updateDeliveryTime();
        } else {
            // no sleep, and not dead yet
        }
    }
    LOG_LOW("BufferDeliverer thread exiting...");
    setBufferDuration(0);
    handleThreadExit();
    m_streamStatistics.reset(&m_callback);
    LOG_MILESTONE("BufferDeliverer thread exited");
}

void BufferDeliverer::receiveChunks() {
    porting::shared_ptr<Chunk> chunk;
    DurationMs estimatedChunkDuration = 2000;

    while(!isMoribund() && m_deliveryQueue.receive(chunk, estimatedChunkDuration)) {
        receiveOneChunk(chunk);
    }
}

void BufferDeliverer::receiveOneChunk(porting::shared_ptr<Chunk> &chunk) {
    // Handle a flushing chunk
    if (chunk->isFlushTrigger()) {

        if (chunk->isSubOnlyFlush()) { 
            flushSubtitleSegments();
        } else {

            // Retrieve the flushing chunk specifics
            const bool isAssetChange = static_cast<ChunkFlushTrigger*>(chunk.get())->isAssetChange();
            SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
            m_trickModeConfiguration = static_cast<ChunkFlushTrigger*>(chunk.get())->getTrickModeConfiguration();

            const int trickModeSpeed = m_trickModeConfiguration.m_trickModeSpeedDirection;
            LOG_MILESTONE("Flushing, configuring delivery clock speed of " + porting::lexical_cast<porting::string>(trickModeSpeed));
            discardEverything();
            m_deliveryClock.invalidateDeliveryTime();
            m_deliveryClock.setDeliveryRate(trickModeSpeed, iso13818_1::PCR());
            flush();
            // want buffer level in bandwidth policy to reflect delivery queue buffer, reset to zero on flush
            m_bandwidthPolicy.resetBufferDurationMs();
            m_streamStatistics.setBufferDuration(0);
            m_streamStatistics.setAttainedPlaybackSpeed(trickModeSpeed);

            flushContext.notifyComplete(m_callback);

            if (isAssetChange) {
                m_nextCsmLicense.reset();
                LOG_MILESTONE("Asset has been changed.");
                assetChanged();
            }
        }
    // Handle a sendInfo chunk
    } else if (chunk->isSendInfoType()) {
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

            if(statsChunk->hasPrivateHeader()) {
                m_streamStatistics.addPrivateHeader(statsChunk->getActiveUriStreamType(), statsChunk->getPrivateHeader(), statsChunk->getHeaderValue());
            }

            if (statsChunk->hasCurrentSegmentRange(ABR_STREAM_VIDEO)||
                statsChunk->hasCurrentSegmentRange(ABR_STREAM_AUDIO)||
                statsChunk->hasCurrentSegmentRange(ABR_STREAM_SUBTITLE)) {
                m_streamStatistics.setCurrentSegmentRange(statsChunk->getCurrentSegmentRange(),ABR_STREAM_TYPE_MAX);
            }

            if (statsChunk->hasDownloadElapsedTimePerStream(ABR_STREAM_VIDEO)) {
                m_streamStatistics.setDownloadElapsedTimePerStream(ABR_STREAM_VIDEO, statsChunk->getDownloadElapsedTimePerStream(ABR_STREAM_VIDEO));
            }
            if (statsChunk->hasDownloadElapsedTimePerStream(ABR_STREAM_AUDIO)) {
                m_streamStatistics.setDownloadElapsedTimePerStream(ABR_STREAM_AUDIO, statsChunk->getDownloadElapsedTimePerStream(ABR_STREAM_AUDIO));
            }
            if (statsChunk->hasDownloadElapsedTimePerStream(ABR_STREAM_SUBTITLE)) {
                m_streamStatistics.setDownloadElapsedTimePerStream(ABR_STREAM_SUBTITLE, statsChunk->getDownloadElapsedTimePerStream(ABR_STREAM_SUBTITLE));
            }

            if (statsChunk->hasPlaylistStats()) {
                m_streamStatistics.setPlaylistStats(statsChunk->getPlaylistStats());
            }

            if(statsChunk->getChunkDeliveryMode() == Chunk::DELIVER || labelledBitrateChanged) {
                // bandwidthPolicy or a protocol has asked to publish the stats right now, so let's do it
                m_streamStatistics.exposeStats(&m_callback);
            }
            else {
                if (m_streamStatistics.hasObservedBitrateChanged() && m_deliveryClock.updateStatsTime(true))
                {
                    m_streamStatistics.exposeStats(&m_callback);
                }
            }
        } else if (chunk->isCsmLicenseType()) {
            porting::shared_ptr<CsmLicense> license = static_cast<ChunkCsmLicense*>(chunk.get())->getLicense();
            if(license) {
                // got new license to send in a start of chunk callback
                // when we next get some chunks to deliver we will assign the license to them
                // if we get two licenses with no chunks to deliver inbetween then the first license is lost (but not needed so it's ok)
                m_nextCsmLicense = license;
            } else {
                // no new license, if we have already sent this license we can discard it
                if(m_nextCsmLicense && m_nextCsmLicense->used()) {
                    m_nextCsmLicense.reset();
                }
            }
        }
        else {
            m_chunkDeliveryMode = static_cast<ChunkSendInfo*>(chunk.get())->getChunkDeliveryMode();
            LOG_MILESTONE("Changing the delivery mode to  " + ((Chunk::DELIVER == m_chunkDeliveryMode) ? "DELIVER." : "NOT_DELIVER."));

            discardEverything();
        }
    // Handle other chunk types
    } else {
        if (Chunk::NOT_DELIVER == m_chunkDeliveryMode) {
            LOG_MILESTONE("the delivery mode is NOT_DELIVER. The chunk " + 
                          porting::lexical_cast<porting::string>(chunk->getSegmentId()) + 
                          " will be discarded.");
            discardEverything();
        } else {  
            // Deliver it
            handleChunk(chunk);
        }
    }
}

void BufferDeliverer::setBufferDuration(const DurationMs duration, const DurationMs pendingBufferDurationToRemoveMs) {
    m_streamStatistics.setBufferDuration(duration);
    m_bandwidthPolicy.setBufferDurationMs(duration, pendingBufferDurationToRemoveMs);
}

const trick_mode::TrickModeConfiguration &BufferDeliverer::getTrickModeConfiguration() const {
    return m_trickModeConfiguration;
}

} // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
