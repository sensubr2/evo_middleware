/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef UNSEGMENTEDCHUNK_H
#define UNSEGMENTEDCHUNK_H

#include "GroupedSegmentList.h"
#include "TsSegment.h"

namespace legacy_abr {

namespace deliverer {
        
namespace paced {

class UnsegmentedChunkSegmenter;

/**
 * A segment that, for normal content segments, represents an entire chunks content, or one of the
 * other segment types for non-content segments.
 */
class UnsegmentedChunk : public TsSegment {
public:

    /**
     * Create an unsegmented chunk base on a TsSegment.
     * @param seg The TS segment to base everything else on.  It should logically not be a normal segment.
     * @param part1ofSplitSegment A flag indicating that this chunk is the first of two chunks created 
     *                            from a segment that was split on a circular buffer wrap point.
     */
    explicit UnsegmentedChunk(const TsSegment &seg, bool part1ofSplitSegment);
    
    /**
     * Access my isPart1ofSplitSegment flag
     * @return A flag indicating that this chunk is part 1 of a split segment (split because it wrapped the circular buffer)
     */
    bool isPart1ofSplitSegment() const;
    
    /// The type of list to hold unsegmented chunks.
    typedef GroupedSegmentList<UnsegmentedChunk> LIST;

    /// The type of generated to use for unsegmented chunk generation.
    typedef UnsegmentedChunkSegmenter GENERATOR;
    
private:

    /// A flag indicating that this chunk is the first of two chunks created from
    /// a segment that was split on a circular buffer wrap point.
    Primitive<bool> m_part1ofSplitSegment;
};

} // namespace paced

} // namespace deliverer

} // namespace abr

#endif
