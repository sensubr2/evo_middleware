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
#include "UnsegmentedChunk.h"

#include "Chunk.h"

namespace legacy_abr {

namespace deliverer {
        
namespace paced {

UnsegmentedChunk::UnsegmentedChunk(const TsSegment &seg, bool part1ofSplitSegment) : 
    TsSegment(seg),
    m_part1ofSplitSegment(part1ofSplitSegment) {
}

bool UnsegmentedChunk::isPart1ofSplitSegment() const {
    return m_part1ofSplitSegment;
}

} // namespace paced

} // namespace deliverer

} // namespace legacy_abr

