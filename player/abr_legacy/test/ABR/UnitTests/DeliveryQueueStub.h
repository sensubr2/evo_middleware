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
 * $Id: DeliveryQueueStub.h 9514 2014-06-04 14:54:31Z casadoma $
 */

#include "Primitive.h"
#include "DeliveryQueue.h"

#ifndef __DELIVERY_QUEUE_STUB_H__
#define __DELIVERY_QUEUE_STUB_H__

namespace abr {
namespace stubs {

class DeliveryQueueStub : public abr::BaseDeliveryQueue {
private:
    Primitive<DurationMs> m_estimatedSegmentDuration;
    Primitive<ABR_STATUS, ABR_STATUS_NOT_A_PROBLEM> m_status;
public:
    virtual void publish(abr::porting::shared_ptr<abr::Chunk> &chunk);
    virtual bool receive(abr::porting::shared_ptr<abr::Chunk> &segments, DurationMs &estimatedChunkDuration);
    virtual bool waitForPublishedChunk(const DurationMs timeMs, const abr::Chunk *const assetChunk = 0);
    virtual void interruptWait();
    virtual void setEstimatedSegmentDuration(const DurationMs durationMs);
    virtual DurationMs getEstimatedSegmentDuration() const;
    virtual void setDeliveryStatus(const ABR_STATUS status);
    virtual ABR_STATUS getDelivererStatus();
    virtual bool getIsLive() const;
    virtual void setIsLive(const bool isLive);
    virtual bool getAudioBufferLow() const;
    virtual void setAudioBufferLow(const bool);
};

} //namespace stubs
} //namespace abr

#endif //__DELIVERY_QUEUE_STUB_H__
