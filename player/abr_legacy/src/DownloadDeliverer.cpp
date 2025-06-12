/*
 * Copyright (c) 2012: NDS Limited 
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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DownloadDeliverer.h"
#include "ChunkDownloadInitialiser.h"
#include "DashConstants.h"
#include "DownloadReceiver.h"
#include "PortableObjectsXML.h"
#include "SegmentDeliverer.h"

namespace legacy_abr { 

namespace deliverer { 

namespace paced {

bool markSegmentDiscontinuity(UnsegmentedChunk& f) {
    // For download, we shouldn't make any bitrate changes, but if we do, then log and mark discontinuity.
    return markSegmentDiscontinuity(static_cast<TsSegment&>(f));
}


DownloadDeliverer::DownloadDeliverer(
        BaseSystemCounter &systemCounter,
        BaseBandwidthPolicy &bandwidthPolicy,
        DeliveryClock &deliveryClock,
        BaseDeliveryQueue &deliveryQueue,
        StreamStatistics &streamStatistics,
        DeliveryMode &deliveryMode,
        DelivererCallback &callback) : 
    PacedDeliverer<DownloadDeliverer, UnsegmentedChunk, SimpleFlowController<UnsegmentedChunk> >(
        systemCounter,
        bandwidthPolicy,
        deliveryClock,
        deliveryQueue,
        streamStatistics,
        deliveryMode,
        callback, 
        0,
        legacy_iso13818_1::PCR(0)) {

}

void DownloadDeliverer::dispatchSegments() {
    // Nothing to do here.
}

#ifdef WIN32
#pragma warning ( disable: 4996 )
#endif



unsigned long DownloadDeliverer::deliverSegment(const UnsegmentedChunk &s) {
   return DownloadImpl::deliverSegment(s);
}

void DownloadDeliverer::initialiseDeliveryClock(const UnsegmentedChunk &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr) {
    DownloadImpl::initialiseDeliveryClock(s, flowTransitionPoint, totalFirstBurstPcr);
}

void DownloadDeliverer::deliverStreamingReady(const UnsegmentedChunk::LIST &s, const UnsegmentedChunk::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
    DownloadImpl::deliverStreamingReady(s, i, followingFlush, followingEcmPsiChange);
}

bool DownloadDeliverer::isReadyToDeliverSegment(const UnsegmentedChunk::LIST::iterator &s) {
    return DownloadImpl::isReadyToDeliverSegment(s);
}

void DownloadDeliverer::receiveOneChunk(porting::shared_ptr<Chunk> &chunk) {
    DownloadImpl::receiveOneChunk(chunk);
}

/***********************************************************************/


void DownloadDeliverer::doDeliverStreamingReady(const UnsegmentedChunk::LIST &s, const UnsegmentedChunk::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
    BaseType::deliverStreamingReady(s, i, followingFlush, followingEcmPsiChange);
}

bool DownloadDeliverer::doIsReadyToDeliverSegment(const UnsegmentedChunk::LIST::iterator &s) {
    return BaseType::isReadyToDeliverSegment(s);
}

void DownloadDeliverer::doReceiveOneChunk(porting::shared_ptr<Chunk> &chunk) {
    //
    // ok, overwrite the prvious generated segment.
    //
    if (chunk->getChunkType() == legacy_abr::Chunk::SEGMENT_AUDIO || chunk->getChunkType() == legacy_abr::Chunk::SEGMENT_SUBTITLE){
        m_segmenter.generateSegments(*chunk);
    }
    BufferDeliverer::receiveOneChunk(chunk);
}

} // namspace paced

} // namespace deliverer

} // namespace legacy_abr

#endif
