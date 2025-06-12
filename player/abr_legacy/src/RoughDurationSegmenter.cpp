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

#include "RoughDurationSegmenter.h"
#include "AbrCommon.h"
#include "Chunk.h"
#include "Segment.h"

#include "DownloadableSegment.h"

namespace legacy_abr { 
namespace deliverer { 
namespace paced {

RoughDurationBasedSegmenter::RoughDurationBasedSegmenter(const legacy_iso13818_1::PCR &startPoint) : m_synthesisedClock(startPoint) {
}

DurationMs RoughDurationBasedSegmenter::cut(TsSegment::LIST &segments, Chunk &chunk) {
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
    cutBuffer(segments, *chunk.getSegmentBuffer(), durationMs, legacy_iso13818_1::PCR(chunk.getDownloadableSegment()->getSegmentInfo()._info.referencePts, 0), RoughRateOfSegments);
    return durationMs;
}
    
void RoughDurationBasedSegmenter::cutBuffer(TsSegment::LIST &segments, const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY& entry, const DurationMs segmentDuration, const legacy_iso13818_1::PCR& referenceTime, const DurationMs targetCutDuration) {
    ContiguousBuffer cb(entry);
    const size_t segmentSize = cb.getSize();

    //split the input into equal pieces assuming CBR
    const int piecesPerSegment = segmentDuration / targetCutDuration;

    if(piecesPerSegment > 0) {
        static const unsigned long segmentationAlignment = 752; // minimum common multiple of 16 and 188
        const size_t bytesPerPiece = segmentSize / piecesPerSegment;
        const size_t residue = bytesPerPiece % segmentationAlignment;
        // segments must be 16 and 188 byte aligned
        size_t tsBytesPerPiece = bytesPerPiece + (residue > 0 ? segmentationAlignment - residue : 0);

        if(tsBytesPerPiece > 0) {
            if(!m_synthesisedClock.isValid()) {
                if(referenceTime.isValid()) {
                    m_synthesisedClock = referenceTime;
                } else {
                    LOG_WARNING("Attempting to using Duration segmenter with invalid PTS reference");
                    m_synthesisedClock.fromMilliseconds(0);
                }
            }
            const legacy_iso13818_1::PCR startPoint = m_synthesisedClock;
            const int tsPiecesPerSegment = segmentSize / tsBytesPerPiece + (((segmentSize % tsBytesPerPiece) > 0) ? 1 : 0);

            for(int pieceCounter = 0; pieceCounter < tsPiecesPerSegment; ++pieceCounter) {

                // Initial calculation of segment's length
                size_t bytesThisTime = cb.remainingSize();
                if(bytesThisTime > tsBytesPerPiece) {
                    bytesThisTime = tsBytesPerPiece;
                }

                // Create the segments
                if(cb.hasWrapPoint(0, bytesThisTime)) {
                    const size_t contiguousByteCount = cb.getContiguousByteCountFromOffset(0);
                    //add two segments
                    RoughDurationBasedSegmenter::storeSegment(segments,
                        reinterpret_cast<unsigned char*>(&cb.at(0)), 
                        contiguousByteCount, 
                        m_synthesisedClock);
                    RoughDurationBasedSegmenter::storeSegment(segments,
                        reinterpret_cast<unsigned char*>(&cb.at(contiguousByteCount)), 
                        bytesThisTime - contiguousByteCount, 
                        m_synthesisedClock);
                } else {
                    RoughDurationBasedSegmenter::storeSegment(segments,
                        reinterpret_cast<unsigned char*>(&cb.at(0)), 
                        bytesThisTime, 
                        m_synthesisedClock);
                }
                cb += bytesThisTime;
                //avoid integer round down error by recalculating each time
                m_synthesisedClock = startPoint + legacy_iso13818_1::PCR().fromMilliseconds((1 + pieceCounter) * segmentDuration / tsPiecesPerSegment);
            }
            m_synthesisedClock = startPoint + legacy_iso13818_1::PCR().fromMilliseconds(segmentDuration);
        }
    }
}

void RoughDurationBasedSegmenter::deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, legacy_iso13818_1::PCR &start, legacy_iso13818_1::PCR &end) {
    if(!m_synthesisedClock.isValid()) {
        m_synthesisedClock.fromMilliseconds(0);
    }
    start = m_synthesisedClock;
    m_synthesisedClock += legacy_iso13818_1::PCR().fromMilliseconds(missingSegmentDuration);
    end = m_synthesisedClock;
}

void RoughDurationBasedSegmenter::storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const legacy_iso13818_1::PCR &pcr, const bool gopBoundary) {
    bool iFrameStart = segments.empty();
    
    TsSegment s(segmentStart, segmentLength, TsSegment::Timestamp(false, pcr), iFrameStart);
    
    LOG_LOW("Storing segment with pcr " + porting::lexical_cast<porting::string>(pcr.toMilliseconds()));
    segments.push_back(s);
}

}
}
}
