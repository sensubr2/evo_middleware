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

#include "SegmentDeliverer.h"
#include "Chunk.h"
#include "TsSegment.h"
#include "PCR.h"

namespace legacy_abr { namespace deliverer {
    // instantiate the empty callback object to swallow list empty/populated status updates
    NullConsumerStatusCallback emptyPacedDelivererQueueCallback;

    namespace paced {

SegmentDeliverer::SegmentDeliverer(
	BaseSystemCounter &systemCounter,
	BaseBandwidthPolicy &bandwidthPolicy,
    DeliveryClock &deliveryClock,
	BaseDeliveryQueue &deliveryQueue,
	StreamStatistics &streamStatistics,
    DeliveryMode &deliveryMode,
    DelivererCallback &callback,
    const short ptsBurstAdaptationMs,
    const legacy_iso13818_1::PCR delayStart,
    const unsigned long maxSizePerCallback) :
    PacedDeliverer<SegmentDeliverer, TsSegment, TSFlowController>(
        systemCounter,
        bandwidthPolicy,
        deliveryClock,
        deliveryQueue,
        streamStatistics,
        deliveryMode,
        callback,
        ptsBurstAdaptationMs,
        delayStart),
    m_ptsBurstAdaptationMs(ptsBurstAdaptationMs),
    m_delayStart(delayStart),
    m_maxSizePerCallback(maxSizePerCallback) {
}

SegmentDeliverer::~SegmentDeliverer() {
}

unsigned long SegmentDeliverer::deliverSegment(const TsSegment &s) {

    //if the queue is empty, simply put the new item inside
    if (m_dispatchQueue.empty()) {
        m_dispatchQueue.push_back(s);
    } else {
        TsSegment &previous = m_dispatchQueue.back();
        //if there is a previous item, see if the new segment is a continuation
        //in memory. If it is, adjust the previous item's length and "discard" this segment object
        //(its data will be delivered as part of the previous segment).
        if (previous.ts + previous.tsLength == s.ts) {
            previous.tsLength += s.tsLength;
        } else {
            //not a continuation, create new segment entry in dispatch queue.
            m_dispatchQueue.push_back(s);
        }
    }
    return s.tsLength;
}

void SegmentDeliverer::deliverStreamingReady(const TsSegment::LIST &s, const TsSegment::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
    TsSegment::LIST::const_iterator n = i;
    while (n != s.end()) {
        if(n->getChunk()->isSegmentDownloaded()) {
            m_callback.handleStreamingReady(*n->getChunk(), followingFlush, followingEcmPsiChange);
            BaseType::deliverStreamingReady(s, n, followingFlush, followingEcmPsiChange);
            n = s.end();
        } else {
            ++n.ByChunk;
        }
    }
}

void SegmentDeliverer::dispatchSegments() {
    if (!m_dispatchQueue.empty()) {
        for (DispatchQueueType::iterator i = m_dispatchQueue.begin(); i != m_dispatchQueue.end() && getAcknowledgedDeliveryMode() != DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING; ++i) {
            while (i->tsLength != 0) {
                using legacy_abr::porting::min;
                const unsigned long sizeToPass = m_maxSizePerCallback == 0 ? i->tsLength : min(m_maxSizePerCallback, i->tsLength);       

                m_callback.handleData(i->ts, sizeToPass);

                i->tsLength -= sizeToPass;
                i->ts += sizeToPass;
            }
        }
        m_dispatchQueue.clear();

        if (getTrickModeConfiguration().m_trickModeType == DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME) {
            m_callback.renderData(DEPRECATED_ABR_RENDER_TYPE_STEP);
        }
    }
}

void SegmentDeliverer::initialiseDeliveryClock(const TsSegment &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr) {
    if(m_ptsBurstAdaptationMs != DEPRECATED_ABR_DISABLE_BURST){
        m_deliveryClock.initialiseDeliveryTime(flowTransitionPoint, totalFirstBurstPcr);
    } else {
        m_deliveryClock.initialiseDeliveryTime(s.pcr, totalFirstBurstPcr);
    }
}

void SegmentDeliverer::discardEverything() {
    
    // Make sure my dispatch queue is cleared first. This ensures that:
    // a) No segments are left in the dispatch queue after a flush
    // b) The related Chunks & DownloadableSegments queued for delivery are freed in the
    //    order that they were allocated (before those at the receiver and preprocessor)
    m_dispatchQueue.clear();
    
    // Now discard everything else in the usual fashion
    PacedDeliverer<SegmentDeliverer, TsSegment, TSFlowController>::discardEverything();
}

bool markSegmentDiscontinuity(TsSegment& f) {
    bool hasSetPcrDiscontinuity = false;
    for(unsigned long x=0;x<f.tsLength;x+=legacy_iso13818_1::TS_PACKET_SIZE) {
        legacy_iso13818_1::TSPacket p(f.ts + x);
        const legacy_iso13818_1::PCR now(p.getPcr());
        if(now.isValid()) {
            LOG_LOW("Setting setPcrDiscontinuity for x " + porting::lexical_cast<porting::string>(x));
            p.setPcrDiscontinuity(true);
            hasSetPcrDiscontinuity = true;
            break;
        }
    }
    return hasSetPcrDiscontinuity;
}

} // namespace paced
} // namespace deliverer
} // namespace legacy_abr
