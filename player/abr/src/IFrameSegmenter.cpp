/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "IFrameSegmenter.h"
#include "AbrCommon.h"
#include "Chunk.h"
#include "Segment.h"

#include "DownloadableSegment.h"

namespace abr {
namespace deliverer {
namespace unpaced {

IFrameSegmenter::IFrameSegmenter(const iso13818_1::PCR &startPoint) : m_synthesisedClock(startPoint) {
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
    produceIFrameSegments(segments, *chunk.getSegmentBuffer(), durationMs, chunk.getDownloadableSegment()->getSegmentReferencePtsAsPcr(), chunk.getIframeSkipCountWhileTrickPlay());
    return durationMs;
}

void IFrameSegmenter::produceIFrameSegments(TsSegment::LIST &segments,
                                            const ABR_CIRCULAR_BUFFER_ENTRY& entry,
                                            const DurationMs segmentDuration,
                                            const iso13818_1::PCR& referenceTime,
                                            const int iframeSkipCount) {

    ContiguousBuffer actualCb(entry);
    const size_t segmentSize = actualCb.getSize();
    LOG_LOW("iframeSkipCount" +  porting::lexical_cast<porting::string>(iframeSkipCount));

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

        const iso13818_1::PCR startPoint = m_synthesisedClock;

        for(size_t pieceCounter = 0; pieceCounter < 4; ++pieceCounter) {
            if(pieceCounter == 0) {
                if(actualCb.hasWrapPoint(0, segmentSize)) {
                    const size_t contiguousByteCount = actualCb.getContiguousByteCountFromOffset(0);
                    //add two segments
                    IFrameSegmenter::storeSegment(segments,
                                                  reinterpret_cast<unsigned char*>(&actualCb.at(0)),
                                                  contiguousByteCount,
                                                  m_synthesisedClock,
                                                  false);

                    /*lable the more_date_to_come in Iframe segement with chunk position flag,
                      this is requried to handle circular buffer wraparound when two segments created for one iframe */
                    segments.back().m_streamInfo |= ABR_STREAM_INFO_MORE_DATA_TO_COME;

                    IFrameSegmenter::storeSegment(segments,
                                                  reinterpret_cast<unsigned char*>(&actualCb.at(contiguousByteCount)),
                                                  segmentSize - contiguousByteCount,
                                                  m_synthesisedClock,
                                                  false);
                } else {
                    unsigned char *segmentStart = reinterpret_cast<unsigned char*>(&actualCb.at(0));
                    IFrameSegmenter::storeSegment(segments,
                                                  segmentStart,
                                                  segmentSize,
                                                  m_synthesisedClock,
                                                  false);
                }
            } else { // pieceCounter != 0
                IFrameSegmenter::storeSegment(segments,
                                              NULL,
                                              segmentSize,
                                              m_synthesisedClock,
                                              false);
            }
            m_synthesisedClock = startPoint + iso13818_1::PCR().fromMilliseconds(iframeSkipCount * ((1 + static_cast<int>(pieceCounter)) * segmentDuration / 4));
        }
    }
}

void IFrameSegmenter::deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, iso13818_1::PCR &start, iso13818_1::PCR &end) {
    if(!m_synthesisedClock.isValid()) {
        m_synthesisedClock.fromMilliseconds(0);
    }
    start = m_synthesisedClock;
    m_synthesisedClock += iso13818_1::PCR().fromMilliseconds(missingSegmentDuration);
    end = m_synthesisedClock;
}

void IFrameSegmenter::storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const iso13818_1::PCR &pcr, const bool gopBoundary, const bool bulkLocalised) {
    bool iFrameStart = segments.empty();
    
    TsSegment s(segmentStart, segmentLength, TsSegment::Timestamp(false, pcr), iFrameStart, bulkLocalised);

    LOG_LOW("Storing segment (len: " + porting::lexical_cast<porting::string>(segmentLength) + ") with pcr " + porting::lexical_cast<porting::string>(pcr.toMilliseconds()));
    segments.push_back(s);
}

} // namespace unpaced
} // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
