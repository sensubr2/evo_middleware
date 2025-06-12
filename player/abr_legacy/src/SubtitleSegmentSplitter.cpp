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
 * $Id: SubtitleSegmentSplitter.cpp 9279 2014-05-12 08:36:29Z rutlandp $
 */

#include "SubtitleSegmentSplitter.h"
#include "WebVTTSegment.h"

namespace legacy_abr {

void SubtitleSegmentSplitter::generateSegments(Chunk &chunk) {
    const unsigned long bufferLength = chunk.getSubtitleBuffer().size();
    if(bufferLength > 0) {
        // create a segment list containing a single segment with the PCR from above
        deliverer::paced::WebVTTSegment s(chunk.getSegmentParser()->getFirstPtsFromParsing(), false, legacy_abr::deliverer::paced::Segment::WEBVTT_TIMEREF);
        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new deliverer::paced::WebVTTSegment::LIST);
        deliverer::paced::WebVTTSegment::LIST &segments = *static_cast<deliverer::paced::WebVTTSegment::LIST*>(anonymousTypedSegmentList.get());
        segments.push_back(s);

        // point our chunk at the segment list
        chunk.associateSegmentList<deliverer::paced::WebVTTSegment::LIST>(anonymousTypedSegmentList);
    } else {
        LOG_WARNING("No subtitle data in chunk " + chunk.getSegmentPath());
    }
}

} //namespace legacy_abr

