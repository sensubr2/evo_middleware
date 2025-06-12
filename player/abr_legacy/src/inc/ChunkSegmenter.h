/*
 * Copyright (c) 2013: NDS Limited 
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
#ifndef CHUNKSEGMENTER_H
#define CHUNKSEGMENTER_H

#include "IndexManagerStructures.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "TrickModeConfiguration.h"
#include "SegmentParserBase.h"
#include "ConsumerCallback.h"
#include "Chunk.h"

namespace legacy_abr {

/**
 * Interface for segmenting a chunk.
 */
class ChunkSegmenter {
public:
    /**
     * Generate segments for the given chunk and associate them with the chunk.
     * @param chunk The chunk to segment.
     * @param indexes The indices to use for segmentation if available.
     */
    virtual void generateSegments(Chunk &chunk) = 0;

    /**
     * @returns true for AccessUnitSegmenter, otherwise false
     *
     * RE GB review comments. "Add a note in comment to consider refactoring later"
     */
    virtual bool usesSoftwareDemux() { return false; }

protected:
    /**
     * A virtual destructor to stop GCC whining.
     */
    virtual ~ChunkSegmenter() {}
};

} // namespace abr

#endif // #ifndef CHUNKSEGMENTER_H
