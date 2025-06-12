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
#include "AbrCommon.h"

#include "Chunk.h"
#include "DeliveryQueue.h"
#include "ThreadObject.h"

namespace abr {

DeliveryQueue::DeliveryQueue() :
    m_estimatedChunkDurationMs(0),
    m_errorStatus(ABR_STATUS_NOT_A_PROBLEM) {
}

DeliveryQueue::~DeliveryQueue() {
    //SECDEV-25273[HIP] Intermittent crash while destroying ProtocolCommon
    //adding the lock for synchronization,without lock there might be be a chance to call the destructor
    //while executing receive function
    porting::mutex::scoped_lock lock(m_mutex);
    LOG_LOW("DeliveryQueue Destructor");
    m_chunks.clear();
}

void DeliveryQueue::publish(porting::shared_ptr<Chunk> &chunk) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_chunks.push_back(chunk);
    m_chunkQueuedCondition.notify_one();
}

bool DeliveryQueue::receive(porting::shared_ptr<Chunk> &chunk, DurationMs &estimatedChunkDuration) {
    porting::mutex::scoped_lock lock(m_mutex);

    const bool hadSegment = !m_chunks.empty();

    if(!m_chunks.empty()) {
        chunk = m_chunks.front();
        m_chunks.pop_front();
    }

    estimatedChunkDuration = m_estimatedChunkDurationMs;

    return hadSegment;
}

bool DeliveryQueue::waitForPublishedChunk(const DurationMs timeMs, const Chunk *const assetChunk) {
    porting::mutex::scoped_lock lock(m_mutex);
    if (!m_interrupted) {
        if (!assetChunk || assetChunk->canDownloadSegment()) {
            if (timeMs != 0) {
                doTimedWait(m_chunkQueuedCondition, lock, static_cast<int>(timeMs), porting::make_until_not_empty(m_chunks));
            } else {
                m_chunkQueuedCondition.wait(lock, porting::make_until_not_empty(m_chunks));
            }
        }
    }
    m_interrupted = false;
    return !m_chunks.empty();
}

void DeliveryQueue::interruptWait() {
    porting::mutex::scoped_lock lock(m_mutex);
    m_chunkQueuedCondition.notify_one();
    m_interrupted = true;
}


void DeliveryQueue::setEstimatedSegmentDuration(const DurationMs durationMs) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_estimatedChunkDurationMs = durationMs;
}

DurationMs DeliveryQueue::getEstimatedSegmentDuration() const {
    porting::mutex::scoped_lock lock(m_mutex);
    return m_estimatedChunkDurationMs;
}

void DeliveryQueue::setDeliveryStatus(const ABR_STATUS status) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_errorStatus = status;
}
ABR_STATUS DeliveryQueue::getDelivererStatus() {
    porting::mutex::scoped_lock lock(m_mutex);
    return m_errorStatus;
}

bool DeliveryQueue::getIsLive() const {
    return m_isLive;
}

void DeliveryQueue::setIsLive(const bool isLive) {
    m_isLive = isLive;
}

bool DeliveryQueue::getAudioBufferLow() const{
    porting::mutex::scoped_lock lock(m_mutex);
     return m_audioBufferLow;
}
void DeliveryQueue::setAudioBufferLow(const bool audioBufferLow){
    porting::mutex::scoped_lock lock(m_mutex);
    m_audioBufferLow = audioBufferLow;
}

} // namespace abr // LCOV_EXCL_LINE
