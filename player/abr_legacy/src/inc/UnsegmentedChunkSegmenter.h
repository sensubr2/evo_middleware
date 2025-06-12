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
#ifndef UNSEGMENTEDCHUNKSEGMENTER_H
#define UNSEGMENTEDCHUNKSEGMENTER_H

#include "ChunkSegmenter.h"
#include "Segmenter.h"
#include "SoftwarePCR.h"
#include "UnsegmentedChunk.h"

namespace legacy_abr {

namespace deliverer {
        
namespace paced {

class UnsegmentedChunkSegmenter;

/**
 * A segmenter that provides all the great functionality of the normal 
 * segmenter, but without providing any content segmentation.
 */
class UnsegmentedChunkSegmenter : public ChunkSegmenter, public legacy_abr::Allocatable {
public:
    /**
     * Create an unsegmented chunk segmenter.
     * @param delayStart Not used for this segmenter type, delay start is not
     *                   useful for download.
     */
    explicit UnsegmentedChunkSegmenter(legacy_iso13818_1::PCR delayStart);

    /**
     * @see {ChunkSegmenter::ingestSegments}.
     */
    bool ingestSegments(porting::shared_ptr<Chunk> chunk, porting::shared_ptr<Chunk> previousChunk, UnsegmentedChunk::LIST &outputSegments);

    /**
     * @see {ChunkSegmenter::generateSegments}.
     */
    virtual void generateSegments(Chunk &chunk);

private:
    /// The underlying segmenter we will use to analyse the chunk and generate 
    /// plain TsSegments 
    Segmenter m_segmenter;

    /// Incremental PCR value used for timestamping
    legacy_iso13818_1::PCR m_progressForFakePacing;
};

} // namespace paced

} // namespace deliverer

} // namespace abr

#endif
