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
 * $Id: $
 */

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "IsoBmffFileDeliverer.h"
#include "ChunkDownloadInitialiser.h"
#include "DownloadReceiver.h"
#include "SegmentDeliverer.h"

namespace legacy_abr { 

namespace deliverer { 

namespace paced {

bool markSegmentDiscontinuity(IsoBmffFileChunk& f) {
    return true;
}

IsoBmffFileDeliverer::IsoBmffFileDeliverer(SystemCounter &systemCounter,
                                           BandwidthPolicy &bandwidthPolicy,
                                           DeliveryClock &deliveryClock,
                                           DeliveryQueue &deliveryQueue,
                                           StreamStatistics &streamStatistics,
                                           DeliveryMode &deliveryMode,
                                           DelivererCallback &callback) :
    PacedDeliverer<IsoBmffFileDeliverer,
                   IsoBmffFileChunk,
                   SimpleFlowController<IsoBmffFileChunk> >(systemCounter,
                                                            bandwidthPolicy,
                                                            deliveryClock,
                                                            deliveryQueue,
                                                            streamStatistics,
                                                            deliveryMode,
                                                            callback, 
                                                            0,
                                                            legacy_iso13818_1::PCR(0)) {}

IsoBmffFileDeliverer::~IsoBmffFileDeliverer() {
}


void IsoBmffFileDeliverer::dispatchSegments() {
    // Nothing to do here.
}

unsigned long IsoBmffFileDeliverer::deliverSegment(const IsoBmffFileChunk &s) {
    
    //Find the media attribute at the current SegmentURL
    const Chunk *chunk = s.getChunk();
    const porting::string &segmentURL = chunk->getSegmentPath();
    if (!segmentURL.empty()) {

        // Check our URL length does not exceed the buffer
        if (segmentURL.length() < DEPRECATED_ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {

            // Setup a segment info structure for the persistFullSegment call
            DEPRECATED_ABR_SEGMENT_INFO segmentInfo = {};
            (void)segmentURL.copy(segmentInfo._segmentURL, DEPRECATED_ABR_SEGMENT_INFO_URL_BUFFER_SIZE - 1);

            segmentInfo._segmentIndex = chunk->getSegmentId();

            // Setup a download progress structure for the persistFullSegment call
            DEPRECATED_ABR_DOWNLOAD_PROGRESS abrDownloadProgress = {};

            // Get the chunk information
            const DEPRECATED_ABR_CHUNK_INFO &chunkInfo = *chunk;
            
            // Ask the host app to persist this segment
            // segmentInfo should return with new segment URL
            DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS persistOK =
                m_callback.persistFullSegment(s.getData(),
                                              (uint32_t)s.getLength(),
                                              &chunkInfo,
                                              &segmentInfo,
                                              &abrDownloadProgress);
            if (persistOK == DEPRECATED_ABR_PERSIST_FULL_SEGMENT_FAILED) {
                LOG_ERROR("IsoBmffFile Deliverer - Host app was unable to store"
                          " the segment locally");
                m_callback.handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT);
            }
        } else {
            LOG_ERROR("Download Deliverer - Segment URL exceeds buffer limit");
        }
    } else {
        LOG_ERROR("Download Deliverer - Unable to find SegmentURL@media attribute");
    }

    return (uint32_t)s.getLength();
}

void IsoBmffFileDeliverer::initialiseDeliveryClock(const IsoBmffFileChunk &s,
                                                   const legacy_iso13818_1::PCR &flowTransitionPoint,
                                                   const legacy_iso13818_1::PCR &totalFirstBurstPcr) {
    m_deliveryClock.initialiseDeliveryTime(s.pcr, totalFirstBurstPcr);
}


void IsoBmffFileDeliverer::deliverStreamingReady(const IsoBmffFileChunk::LIST &s,
                                                 const IsoBmffFileChunk::LIST::iterator &i,
                                                 const bool followingFlush,
                                                 const bool followingEcmPsiChange) {
    IsoBmffFileChunk::LIST::const_iterator n = i;
    while (n != s.end()) {
        if(n->getChunk()->isSegmentDownloaded()) {
            m_callback.handleStreamingReady(*n->getChunk(), followingFlush, followingEcmPsiChange);
            n = s.end();
            m_streamingReadyRaised = true;
        } else {
            ++n.ByChunk;
        }
    }
}

} // namspace paced

} // namespace deliverer

} // namespace legacy_abr

#endif
