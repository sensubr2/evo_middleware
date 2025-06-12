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

namespace legacy_abr {

DeliveryQueue::DeliveryQueue() :
    m_estimatedChunkDurationMs(0),
    m_errorStatus(DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {
}

DeliveryQueue::~DeliveryQueue() {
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

    if (m_chunks.empty() && (!assetChunk || assetChunk->canDownloadSegment())) {
        if (timeMs != 0) {
            doTimedWait(m_chunkQueuedCondition, lock, timeMs);
        } else {
            m_chunkQueuedCondition.wait(lock);
        }
    }

    return !m_chunks.empty();
}

void DeliveryQueue::interruptWait() {
	porting::mutex::scoped_lock lock(m_mutex);
    m_chunkQueuedCondition.notify_one();
}


void DeliveryQueue::setEstimatedSegmentDuration(const DurationMs durationMs) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_estimatedChunkDurationMs = durationMs;
}

DurationMs DeliveryQueue::getEstimatedSegmentDuration() const {
    porting::mutex::scoped_lock lock(m_mutex);
    return m_estimatedChunkDurationMs;
}

void DeliveryQueue::setDeliveryStatus(const DEPRECATED_ABR_STATUS status) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_errorStatus = status;
}
DEPRECATED_ABR_STATUS DeliveryQueue::getDelivererStatus() {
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

} // namespace legacy_abr
