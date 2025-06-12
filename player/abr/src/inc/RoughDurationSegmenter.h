/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __ROUGH_DURATION_SEGMENTER_H__
#define __ROUGH_DURATION_SEGMENTER_H__

#include "BasePCRSegmenter.h"
#include "ScatterCursor.h"

namespace abr { 
namespace deliverer { 
namespace unpaced {
class SegmenterTest;

/**
 * Provides the ability to cut a Chunk into a TsSegment::LIST on roughly equal duration boundaries.
 */
class RoughDurationBasedSegmenter : public BasePCRSegmenter {
    friend class SegmenterTest;
public:
    /**
     * Constructor.
     * @param[in] startPoint The timestamp to use for the first segment (used to provide continuity from a previous time source).
     */
    RoughDurationBasedSegmenter(const iso13818_1::PCR &startPoint = iso13818_1::PCR());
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
     * Cut the entry specified according to duration specified approximately into pieces of duration specified.
     * @param[out] segments The TsSegment objects out.
     * @param[in] cursor The ScatterCursor holding the content.
     * @param[in] segmentDuration The duration of the segment.
     * @param[in] referenceTime The time to use for the segment (if no previous reference is available).
     * @param[in] targetCutDuration The target duration for each TsSegment out.
     */
    void cutBuffer(TsSegment::LIST &segments, const ScatterCursor& cursor, const DurationMs segmentDuration, const iso13818_1::PCR& referenceTime, const DurationMs targetCutDuration);

protected:
    /**
     * Helper function to generate a TsSegment instance.
     * @param[in] segments Collection to which to add the TsSegment.
     * @param[in] segmentStart Pointer to start of content.
     * @param[in] segmentLength Byte count of content in this piece.
     * @param[in] pcr Timestamp for this piece.
     * @param[in] gopBoundary Indicates whether the segment is the start of a GOP (deprecated).
     */
    void storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const iso13818_1::PCR &pcr, const bool gopBoundary = false, const bool bulkLocalised = false);
private:

    ///The timestamp of the next TsSegment.
    iso13818_1::PCR m_synthesisedClock;
    
    /// Handles PCR discontinuities in the reference time
    SoftwarePCR m_discontinuityHandler;

    /// The discontinuity tolerance when segmenting in this mode. set to 250ms on initialisation.
    static const iso13818_1::PCR m_discontinuityTolerance;
};

}
}
}

#endif // __ROUGH_DURATION_SEGMENTER_H__
