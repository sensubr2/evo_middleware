/*
 * Copyright (c) 2013: NDS Limited 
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
 * $Id: DeliveryQueueStub.cpp 9279 2014-05-12 08:36:29Z rutlandp $
 */

#include "DeliveryQueueStub.h"

namespace abr {
namespace stubs {

void DeliveryQueueStub::publish(abr::porting::shared_ptr<abr::Chunk> &chunk) {
}

bool DeliveryQueueStub::receive(abr::porting::shared_ptr<abr::Chunk> &segments, DurationMs &estimatedChunkDuration) {
    return false;
}

bool DeliveryQueueStub::waitForPublishedChunk(const DurationMs timeMs, const abr::Chunk *const assetChunk) {
    return false;
}

void DeliveryQueueStub::interruptWait() {
}

void DeliveryQueueStub::setEstimatedSegmentDuration(const DurationMs durationMs) {
    m_estimatedSegmentDuration = durationMs;
}

DurationMs DeliveryQueueStub::getEstimatedSegmentDuration() const {
    return m_estimatedSegmentDuration;
}

void DeliveryQueueStub::setDeliveryStatus(const ABR_STATUS status) {
    m_status = status;
}

ABR_STATUS DeliveryQueueStub::getDelivererStatus() {
    return m_status;
}

bool DeliveryQueueStub::getIsLive() const {
    return false;
}

void DeliveryQueueStub::setIsLive(const bool isLive) {
}

bool DeliveryQueueStub::getAudioBufferLow() const {
    return false;
}

void DeliveryQueueStub::setAudioBufferLow(bool) {
}

} //namespace stubs
} //namespace abr

