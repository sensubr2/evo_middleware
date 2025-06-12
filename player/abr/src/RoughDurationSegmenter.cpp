/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "RoughDurationSegmenter.h"
#include "AbrCommon.h"
#include "Chunk.h"
#include "Segment.h"

#include "DownloadableSegment.h"

namespace abr {
namespace deliverer {
namespace unpaced {

const iso13818_1::PCR RoughDurationBasedSegmenter::m_discontinuityTolerance(iso13818_1::PCR().fromMilliseconds(250));

RoughDurationBasedSegmenter::RoughDurationBasedSegmenter(const iso13818_1::PCR &startPoint) : m_synthesisedClock(startPoint) {
    // initialise discontinuity handler with our start point
    // if the first chunk we get has a different PTS to this start point then we will reset the synthesised clock and note the discontinuity
    m_discontinuityHandler.convertPCR(m_synthesisedClock, m_discontinuityTolerance);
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
    cutBuffer(segments, ScatterCursor::makeCursor(*chunk.getSegmentBuffer()), durationMs, chunk.getDownloadableSegment()->getSegmentReferencePtsAsPcr(), RoughRateOfSegments);
    return durationMs;
}

void RoughDurationBasedSegmenter::cutBuffer(TsSegment::LIST &segments, const ScatterCursor& cursor, const DurationMs segmentDuration, const iso13818_1::PCR& referenceTime, const DurationMs targetCutDuration) {
    const size_t segmentSize = static_cast<size_t>(cursor.getRemainingBytes());

    //split the input into equal pieces assuming CBR
    const size_t piecesPerSegment = static_cast<size_t>(segmentDuration / targetCutDuration);

    if(piecesPerSegment > 0) {
        const size_t bytesPerPiece = segmentSize / piecesPerSegment;
        const size_t residue = bytesPerPiece % TsSegmentationAlignment;
        // segments must be 16 and 188 byte aligned
        size_t tsBytesPerPiece = bytesPerPiece + (residue > 0 ? TsSegmentationAlignment - residue : 0);

        if(tsBytesPerPiece > 0) {
            if(!m_synthesisedClock.isValid()) {
                if(referenceTime.isValid()) {
                    m_synthesisedClock = referenceTime;
                } else {
                    LOG_WARNING("Attempting to using Duration segmenter with invalid PTS reference");
                    m_synthesisedClock.fromMilliseconds(0);
                }
            } else {
                if(referenceTime.isValid()) {
                    // check if the duration of the previous chunk matches up with the new reference time
                    DurationMs delta = static_cast<DurationMs>((referenceTime - m_synthesisedClock).toMilliseconds());
                    DurationMs absDelta = (delta < 0) ? -delta : delta;
                    if(absDelta < segmentDuration/2) {
                        if(delta != 0) {
                            LOG_LOW("Adjusting synthetic PCR by " + porting::lexical_cast<porting::string>(delta) + "ms based on reference PTS");
                        }
                    } else {
                        LOG_WARNING("Synthetic clock differs from reference PTS by " + porting::lexical_cast<porting::string>(-delta) + "ms, resetting");
                        // Discontinuity handler should correct for this jump
                    }
                    m_synthesisedClock = referenceTime;
                }
            }
            const iso13818_1::PCR startPoint = m_synthesisedClock;
            const size_t tsPiecesPerSegment = (segmentSize / tsBytesPerPiece) + (((segmentSize % tsBytesPerPiece) > 0) ? 1 : 0);

            ScatterCursor sc(cursor);
            for(size_t pieceCounter = 0; pieceCounter < tsPiecesPerSegment; ++pieceCounter) {

                size_t bytesThisTime = tsBytesPerPiece;
                while(bytesThisTime > 0) {
                    // Initial calculation of segment's length
                    ScatterListEntry entry = sc.getContiguousBlock(bytesThisTime);
                    if(entry.m_basePointer == NULL || entry.m_length == 0) {
                        break;
                    }
                    bytesThisTime -= static_cast<size_t>(entry.m_length);
                    sc.move(entry.m_length);

                    RoughDurationBasedSegmenter::storeSegment(segments,
                        const_cast<uint8_t*>(entry.m_basePointer),
                        static_cast<size_t>(entry.m_length),
                        m_synthesisedClock,
                        false);
                }
                //avoid integer round down error by recalculating each time
                m_synthesisedClock = startPoint + iso13818_1::PCR().fromMilliseconds(static_cast<DurationMs>((1 + pieceCounter) * segmentDuration / tsPiecesPerSegment));
            }
            m_synthesisedClock = startPoint + iso13818_1::PCR().fromMilliseconds(segmentDuration);
        }
    }
}

void RoughDurationBasedSegmenter::deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, iso13818_1::PCR &start, iso13818_1::PCR &end) {
    if(!m_synthesisedClock.isValid()) {
        m_synthesisedClock.fromMilliseconds(0);
    }
    start = m_discontinuityHandler.convertPCR(m_synthesisedClock, m_discontinuityTolerance);
    end = start + iso13818_1::PCR().fromMilliseconds(missingSegmentDuration);
    m_synthesisedClock += iso13818_1::PCR().fromMilliseconds(missingSegmentDuration);
    m_discontinuityHandler.notifyChunksLost(1, missingSegmentDuration);
}

void RoughDurationBasedSegmenter::storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const iso13818_1::PCR &pcr, const bool gopBoundary, const bool bulkLocalised) {
    bool iFrameStart = segments.empty();

    TsSegment s(segmentStart, segmentLength, TsSegment::Timestamp(false, pcr), iFrameStart, bulkLocalised);

    //Note that this is corrected as an afterthought so that the original pcr is stored in the segment constructor
    s.pcr = m_discontinuityHandler.convertPCR(pcr, m_discontinuityTolerance);
    LOG_LOW(
        "Storing segment (len: " +
        porting::lexical_cast<porting::string>(segmentLength) +
        ") with pcr " +
        porting::lexical_cast<porting::string>(s.pcr.toMilliseconds()) +
        " from " +
        porting::lexical_cast<porting::string>(pcr.toMilliseconds())
        );
    segments.push_back(s);
}

} // namespace unpaced
} // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
