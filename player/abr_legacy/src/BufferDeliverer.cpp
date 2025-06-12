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
#include "ABRBridgeNDS.h"
#include "BandwidthPolicy.h"
#include "ChunkFlushTrigger.h"
#include "ChunkSendInfo.h"
#include "SystemCounter.h"
#include "Chunk.h"
#include "DelivererContextLoop.h"

#include <stdlib.h>

namespace legacy_abr { namespace deliverer {

BufferDeliverer::BufferDeliverer(
    BaseBandwidthPolicy &bandwidthPolicy,
    DeliveryClock &deliveryClock,
    BaseDeliveryQueue &deliveryQueue,
    StreamStatistics &streamStatistics,
    DelivererCallback &callback) :
//protected members
    m_deliveryQueue(deliveryQueue),
    m_streamStatistics(streamStatistics),
    m_callback(callback),
    m_deliveryClock(deliveryClock),
    m_bandwidthPolicy(bandwidthPolicy),
//private members
    m_moribund(false),
    m_chunkDeliveryMode(Chunk::DELIVER) {

}

BufferDeliverer::~BufferDeliverer() {
    shutdown();
}

void BufferDeliverer::start() {
    ThreadObject<BufferDeliverer>::start(*this);
}

void BufferDeliverer::shutdown() {
    if (!m_moribund) {
        m_moribund = true;
        m_deliveryQueue.interruptWait();
        ThreadObject<BufferDeliverer>::join();
    }
}

void BufferDeliverer::updateDeliveryTime() {
    if(m_deliveryClock.updateDeliveryTime()) {
        //perform some diagnostics
        //if 1s has elapsed since the last exposure, expose the performance stats again
        m_streamStatistics.exposeStats(&m_callback);
        tick();
    }
}



void BufferDeliverer::operator()() {
    while(!m_moribund) {
        {
        DelivererContextLoop ctx;
        //take segments (possibly from multiple chunks) for delivery
        receiveChunks();
        //do some work ... this will have some cost
        work();
        //work out how long has elapsed
        updateDeliveryTime();

        }
        //go to sleep
        if(rest()) {
            //if it did sleep, work out how long has elapsed
            updateDeliveryTime();
        }
    }
    setBufferDuration(0);
    handleThreadExit();
	m_streamStatistics.reset(&m_callback);

    LOG_MILESTONE("BufferDeliverer thread exiting.");
}

void BufferDeliverer::receiveChunks() {
	porting::shared_ptr<Chunk> chunk;
    DurationMs estimatedChunkDuration = 2000;

    while(m_deliveryQueue.receive(chunk, estimatedChunkDuration)) {
        receiveOneChunk(chunk);
    }
}

void BufferDeliverer::receiveOneChunk(porting::shared_ptr<Chunk> &chunk) {
    
    // Handle a flushing chunk
    if (chunk->isFlushTrigger()) {
        // Retrieve the flushing chunk specifics
        const bool isAssetChange = static_cast<ChunkFlushTrigger*>(chunk.get())->isAssetChange();
        SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
        m_trickModeConfiguration = static_cast<ChunkFlushTrigger*>(chunk.get())->getTrickModeConfiguration();

        const int trickModeSpeed = abs(m_trickModeConfiguration.m_trickModeSpeedDirection);
        LOG_MILESTONE("Flushing, configuring delivery clock speed of " + porting::lexical_cast<porting::string>(trickModeSpeed));
        discardEverything();
        m_deliveryClock.invalidateDeliveryTime();
        m_deliveryClock.setDeliveryRate(trickModeSpeed, legacy_iso13818_1::PCR());
        flush();
        flushContext.notifyComplete(m_callback);

        if (isAssetChange) {
            LOG_MILESTONE("Asset has been changed.");
            assetChanged();
        }
    // Handle a sendInfo chunk
    } else if (chunk->isSendInfoType()) {

        if (!chunk->isSendStatsType()) {
            m_chunkDeliveryMode = static_cast<ChunkSendInfo*>(chunk.get())->getChunkDeliveryMode();
            LOG_MILESTONE("Changing the delivery mode to  " + ((Chunk::DELIVER == m_chunkDeliveryMode) ? "DELIVER." : "NOT_DELIVER."));

            discardEverything();
        } else {
            // bandwidthPolicy has asked to publish the stats, so lets do it
            m_streamStatistics.exposeStats(&m_callback);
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
} // namespace legacy_abr
