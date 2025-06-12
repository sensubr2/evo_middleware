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
 * $Id: $
 */
#ifndef __BASE_PCR_SEGMENTER_H__
#define __BASE_PCR_SEGMENTER_H__

#include "NonAssignable.h"
#include "Primitive.h"
#include "TsSegment.h"
#include "TSPacket.h"
#include "SoftwarePCR.h"
#include "IndexReadingManager.h"

namespace legacy_abr { 
namespace deliverer { 
namespace paced {
class SegmenterTest;

/**
 * Provides the ability to cut a Chunk into a TsSegment::LIST.
 */
class BasePCRSegmenter : public Allocatable {
    friend class legacy_abr::deliverer::paced::SegmenterTest;
public:
    /**
     * Cut the chunk specified into TsSegment objects.
     * @param[out] segments The TsSegment objects.
     * @param[in] chunk The chunk to cut up.
     * @return the duration of the segment
     */
    virtual DurationMs cut(TsSegment::LIST &segments, Chunk &chunk) = 0;
    /**
     * Derive start and end timestamps for the missing segment duration specified.
     * If discontinuity handling is used by the derived class, it must be assumed that the first chunk could be missing.
     * @param[in] missingSegmentDuration The amount of data missing.
     * @param[in,out] start On input, this is the last PCR of the previous segment (invalid for first chunk). On return, the start time of the missing data.
     * @param[out] end The end time of the missing data.
     */
    virtual void deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, legacy_iso13818_1::PCR &start, legacy_iso13818_1::PCR &end) = 0;

    /**
     * A virtual destructor.
     */
    virtual ~BasePCRSegmenter() {
    }

};

} // namespace paced
} // namespace deliverer
} // namespace legacy_abr

#endif
