/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "IFrameSegmenter.h"
#include "AbrCommon.h"
#include "Chunk.h"
#include "Segment.h"

#include "DownloadableSegment.h"

namespace legacy_abr { 
namespace deliverer { 
namespace paced {

IFrameSegmenter::IFrameSegmenter(const legacy_iso13818_1::PCR &startPoint) : m_synthesisedClock(startPoint) {
}

DurationMs IFrameSegmenter::cut(TsSegment::LIST &segments, Chunk &chunk) {
    DurationMs durationMs = 0;
    DownloadableSegment::DurationAccuracy durationAccuracy = chunk.getDownloadableSegment()->getSegmentDurationMs(durationMs);

    switch(durationAccuracy) {
    case DownloadableSegment::PrescribedDuration:
    case DownloadableSegment::ObservedDuration:
        break;
    default:
        LOG_WARNING("Attempting to cut segment with possible duration inaccuracy");
        break;
    }
    
    //split the input into equal pieces assuming CBR
    produceIFrameSegments(segments, *chunk.getSegmentBuffer(), durationMs, legacy_iso13818_1::PCR(chunk.getDownloadableSegment()->getSegmentInfo()._info.referencePts, 0));
    return durationMs;
}

void IFrameSegmenter::produceIFrameSegments(TsSegment::LIST &segments, 
                                            const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY& entry, 
                                            const DurationMs segmentDuration, 
                                            const legacy_iso13818_1::PCR& referenceTime) {
    
    ContiguousBuffer actualCb(entry);
    const size_t segmentSize = actualCb.getSize();

    if(segmentSize > 0) {
        if(!m_synthesisedClock.isValid()) {
            if(referenceTime.isValid()) {
                m_synthesisedClock = referenceTime;
            } else {
                LOG_WARNING("Attempting to using Duration segmenter with invalid PTS reference");
                m_synthesisedClock.fromMilliseconds(0);
            }
        }
        // Create the first segment containing the actual TS payload and also
        // 3 dummy segments so that the buffer duration will be reported approximately
        const legacy_iso13818_1::PCR startPoint = m_synthesisedClock;

        for(size_t pieceCounter = 0; pieceCounter < 4; ++pieceCounter) {

            if(pieceCounter == 0) {  
                if(actualCb.hasWrapPoint(0, segmentSize)) {
                    const size_t contiguousByteCount = actualCb.getContiguousByteCountFromOffset(0);
                    //add two segments
                    IFrameSegmenter::storeSegment(segments,
                        reinterpret_cast<unsigned char*>(&actualCb.at(0)), 
                        contiguousByteCount, 
                        m_synthesisedClock);
                    IFrameSegmenter::storeSegment(segments,
                        reinterpret_cast<unsigned char*>(&actualCb.at(contiguousByteCount)), 
                        segmentSize - contiguousByteCount, 
                        m_synthesisedClock);
                } else {
                    unsigned char *segmentStart = reinterpret_cast<unsigned char*>(&actualCb.at(0));
                    IFrameSegmenter::storeSegment(segments,
                        segmentStart, 
                        segmentSize, 
                        m_synthesisedClock);
                }
            } else { // pieceCounter != 0
                IFrameSegmenter::storeSegment(segments,
                    NULL, 
                    segmentSize, 
                    m_synthesisedClock);
            }
            m_synthesisedClock = startPoint + legacy_iso13818_1::PCR().fromMilliseconds((1 + pieceCounter) * segmentDuration / 4);
        }
    }
}

void IFrameSegmenter::deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, legacy_iso13818_1::PCR &start, legacy_iso13818_1::PCR &end) {
    if(!m_synthesisedClock.isValid()) {
        m_synthesisedClock.fromMilliseconds(0);
    }
    start = m_synthesisedClock;
    m_synthesisedClock += legacy_iso13818_1::PCR().fromMilliseconds(missingSegmentDuration);
    end = m_synthesisedClock;
}

void IFrameSegmenter::storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const legacy_iso13818_1::PCR &pcr, const bool gopBoundary) {
    bool iFrameStart = segments.empty();
    
    TsSegment s(segmentStart, segmentLength, TsSegment::Timestamp(false, pcr), iFrameStart);
    
    LOG_LOW("Storing segment with pcr " + porting::lexical_cast<porting::string>(pcr.toMilliseconds()));
    segments.push_back(s);
}

}
}
}
