/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __I_FRAME_SEGMENTER_H__
#define __I_FRAME_SEGMENTER_H__

#include "BasePCRSegmenter.h"

namespace abr { 
namespace deliverer { 
namespace unpaced {
class SegmenterTest;

/**
 * Provides the ability to create 4 segments for an I-Frame chunk, one for TS data and 3 dummy ones.
 */
class IFrameSegmenter : public BasePCRSegmenter {
    friend class SegmenterTest;
public:
    /**
     * Constructor.
     * @param[in] startPoint The timestamp to use for the first segment (used to provide continuity from a previous time source).
     */
    IFrameSegmenter(const iso13818_1::PCR &startPoint = iso13818_1::PCR());
    /**
     * @see BasePCRSegmenter::cut().
     * Generates TsSegment objects for fixed time periods assuming CBR.
     */
    virtual DurationMs cut(TsSegment::LIST &segments, Chunk &chunk);
    /**
     * @see BasePCRSegmenter::deriveStartAndEndSegmentTimes()
     */
    virtual void deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, iso13818_1::PCR &start, iso13818_1::PCR &end);
    /**
     * It's used for I-Frame segments. It creates one TS segment and 3 dummy ones.
     * @param[out] segments The TsSegment objects out.
     * @param[in] entry The circular buffer holding the content.
     * @param[in] segmentDuration The duration of the segment.
     * @param[in] referenceTime The time to use for the segment (if no previous reference is available).
     * @param[in] iFrameSkipCount to maintain pacing while iframe skipped
     */
    void produceIFrameSegments(TsSegment::LIST &segments, const ABR_CIRCULAR_BUFFER_ENTRY& entry, const DurationMs segmentDuration, const iso13818_1::PCR& referenceTime,const int iFrameSkipCount = 1);

protected:
    /**
     * Helper function to generate a TsSegment instance.
     * @param[in] segments Collection to which to add the TsSegment.
     * @param[in] segmentStart Pointer to start of content.
     * @param[in] segmentLength Byte count of content in this piece.
     * @param[in] pcr Timestamp for this piece.
     * @param[in] gopBoundary Indicates whether the segment is the start of a GOP (deprecated).
     */
    static void storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const iso13818_1::PCR &pcr, const bool gopBoundary = false, const bool bulkLocalised = false);
private:

    ///The timestamp of the next TsSegment.
    iso13818_1::PCR m_synthesisedClock;
};

}
}
}

#endif // __ROUGH_DURATION_SEGMENTER_H__
