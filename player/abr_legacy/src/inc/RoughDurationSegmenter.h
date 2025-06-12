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
#ifndef __ROUGH_DURATION_SEGMENTER_H__
#define __ROUGH_DURATION_SEGMENTER_H__

#include "BasePCRSegmenter.h"

namespace legacy_abr { 
namespace deliverer { 
namespace paced {
class SegmenterTest;

/**
 * Provides the ability to cut a Chunk into a TsSegment::LIST on roughly equal duration boundaries.
 */
class RoughDurationBasedSegmenter : public BasePCRSegmenter {
    friend class legacy_abr::deliverer::paced::SegmenterTest;
public:
    /**
     * Constructor.
     * @param[in] startPoint The timestamp to use for the first segment (used to provide continuity from a previous time source).
     */
    RoughDurationBasedSegmenter(const legacy_iso13818_1::PCR &startPoint = legacy_iso13818_1::PCR());
    /**
     * @see BasePCRSegmenter::cut().
     * Generates TsSegment objects for fixed time periods assuming CBR.
     */
    virtual DurationMs cut(TsSegment::LIST &segments, Chunk &chunk);
    /**
     * @see BasePCRSegmenter::deriveStartAndEndSegmentTimes()
     */
    virtual void deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, legacy_iso13818_1::PCR &start, legacy_iso13818_1::PCR &end);
    /**
     * Cut the entry specified according to duration specified approximately into pieces of duration specified.
     * @param[out] segments The TsSegment objects out.
     * @param[in] entry The circular buffer holding the content.
     * @param[in] segmentDuration The duration of the segment.
     * @param[in] referenceTime The time to use for the segment (if no previous reference is available).
     * @param[in] targetCutDuration The target duration for each TsSegment out.
     */
    void cutBuffer(TsSegment::LIST &segments, const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY& entry, const DurationMs segmentDuration, const legacy_iso13818_1::PCR& referenceTime, const DurationMs targetCutDuration);

protected:
    /**
     * Helper function to generate a TsSegment instance.
     * @param[in] segments Collection to which to add the TsSegment.
     * @param[in] segmentStart Pointer to start of content.
     * @param[in] segmentLength Byte count of content in this piece.
     * @param[in] pcr Timestamp for this piece.
     * @param[in] gopBoundary Indicates whether the segment is the start of a GOP (deprecated).
     */
    static void storeSegment(TsSegment::LIST &segments, unsigned char *segmentStart, const unsigned long segmentLength, const legacy_iso13818_1::PCR &pcr, const bool gopBoundary = false);
private:

    ///The timestamp of the next TsSegment.
    legacy_iso13818_1::PCR m_synthesisedClock;
};

}
}
}

#endif // __ROUGH_DURATION_SEGMENTER_H__
