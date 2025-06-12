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
 * $Id$
 */

#include "SubtitleSegmentSplitter.h"
#include "WebVTTSegment.h"
#include "DownloadableSegment.h"

namespace abr {

void SubtitleSegmentSplitter::generateSegments(Chunk &chunk) {

    if((chunk.getSegmentCursor().getRemainingBytes() > 0) && chunk.getDownloadableSegment()->hasValidSegmentReferencePts()) {
        // create a segment list containing a single segment with the PCR from above 
        const iso13818_1::PCR segmentPts = chunk.getDownloadableSegment()->getSegmentReferencePtsAsPcr();
        deliverer::unpaced::WebVTTSegment s(segmentPts, false, abr::deliverer::unpaced::Segment::WEBVTT_TIMEREF);
        
        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new deliverer::unpaced::WebVTTSegment::LIST);
        deliverer::unpaced::WebVTTSegment::LIST &segments = *static_cast<deliverer::unpaced::WebVTTSegment::LIST*>(anonymousTypedSegmentList.get());
        segments.push_back(s);

        // point our chunk at the segment list
        chunk.associateSegmentList<deliverer::unpaced::WebVTTSegment::LIST>(anonymousTypedSegmentList);
    } else {
        LOG_WARNING("No subtitle data in chunk " + chunk.getSegmentPath());
    }
}

} //namespace abr // LCOV_EXCL_LINE

