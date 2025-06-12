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

#ifndef __ISOBMFF_FILE_SEGMENTER_H__
#define __ISOBMFF_FILE_SEGMENTER_H__

#include "ChunkSegmenter.h"
#include "Segmenter.h"
#include "SoftwarePCR.h"
#include "IsoBmffFileChunk.h"

namespace legacy_abr {
namespace deliverer {
namespace paced {

class IsoBmffFileSegmenter;

/**
 * A "segmenter" that provides fits into the overall SW architecture, but which
 *  is actually used to restore pieces that comprise a complete IsoBmff file.
 *  In effect, this is an "unsegmenter" or an "anti-segmenter".  The IsoBmff
 *  file is delivered in at least two pieces - an initSeg and a content
 *  fragment.  These pieces were pulled appart for DASH delivery, and we need to
 *  put them back together.
 */
class IsoBmffFileSegmenter : public ChunkSegmenter, public legacy_abr::Allocatable {
public:
    /**
     * Create an IsoBmffFile segmenter
     * @param delayStart Not used for this segmenter type, delay start is not
     *                   useful for IsoBmffFile Delivery.
     */
    explicit IsoBmffFileSegmenter(legacy_iso13818_1::PCR delayStart);

    /**
     * @see {ChunkSegmenter::ingestSegments}.
     */
    bool ingestSegments(porting::shared_ptr<Chunk> chunk,
                        porting::shared_ptr<Chunk> previousChunk,
                        IsoBmffFileChunk::LIST &outputSegments);

    /**
     * @see {ChunkSegmenter::generateSegments}.
     */
    virtual void generateSegments(Chunk &chunk);

private:
    /**
     * The underlying segmenter we will use to analyse the chunk and generate
     *  plain TsSegments 
     */
    Segmenter m_segmenter;

    /**
     * Incremental PCR value used for timestamping.  Note that the
     *  UnsegmenterChunkSegmenter has a similar construct that isn't being used
     *  in that path (dunno why).
     */
    legacy_iso13818_1::PCR m_progressForFakePacing;
};

} // namespace paced
} // namespace deliverer
} // namespace abr

#endif
