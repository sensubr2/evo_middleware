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
#ifndef SEGMENT_H
#define SEGMENT_H

#include "AbrCommon.h"
#include "TSPacket.h"
#include "Primitive.h"

namespace legacy_abr {

class Chunk;

namespace deliverer {
namespace paced {

/// rough (target) size of segments in ms
static const DurationMs RoughRateOfSegments = 200;

/**
 * Represents a single segment in a chunk.
 */
struct Segment {
    enum TYPE 
    {
        /* These are state transitions that don't result in the delivery thread exiting */
        NORMAL = 0,
        START_OF_CHUNK = 1,
        END_OF_CHUNK = 2,
        STREAM_RETUNE = 3,
        ECM_SWITCH = 4,
        WEBVTT_TIMEREF = 5,
        RENDER_TRIGGER = 6,
    
        /*These do result in the thread exiting ... */
        END_OF_STREAM = 100
    } type;

    /**
     * Construct a segment.
     * @param[in] thePCR The segment's internal timestamp.
     * @param[in] theType The segment type.
     * @param[in] theGopBoundary Indicates if this segment is the start of a new GOP.
     */
    Segment(const legacy_iso13818_1::PCR &thePcr, const TYPE theType, bool theGopBoundary = false);

    Segment(const Segment &s, const TYPE theType);

    ~Segment();

    void setChunk(const porting::shared_ptr<Chunk> &chunk);

    Chunk *getChunk();

    const Chunk *getChunk() const;
    
    void clearChunkDependencies();

    Segment &operator=(const Segment &other);

    bool needPreviousChunk() const;

    void setPreviousChunkRequirement(bool doesNeedPreviousChunk);

    legacy_iso13818_1::PCR pcr;
    legacy_iso13818_1::PCR originalPcr;
    Primitive<bool> gopBoundary;
private:
    mutable porting::vector<porting::shared_ptr<Chunk> > m_chunkPointers;
    bool m_needPreviousChunk;
};


} // namespace paced
} // namespace deliverer
} // namespace abr

#endif

