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

namespace abr {

class Chunk;

namespace deliverer {
namespace unpaced {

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
    Segment(const iso13818_1::PCR &thePcr, const TYPE theType, bool theGopBoundary = false);

    Segment(const Segment &s, const TYPE theType);

    ~Segment();

    void setChunk(const porting::shared_ptr<Chunk> &chunk);

    Chunk *getChunk();

    const Chunk *getChunk() const;

    Segment &operator=(const Segment &other);
    
    enum CHUNK_REQUIREMENTS {
        DISCARD_PREVIOUS_CHUNK, // never need previous chunk
        STORE_THIS_CHUNK, // next chunk might need this one, keep hold of it, just in case
        NEED_PREVIOUS_CHUNK, // needs previous chunk, implies STORE_THIS_CHUNK
    };

    /**
     * Controls which chunk is used by Chunk::releaseSegmentsList()
     * @returns true if the previous chunk must be kept in memory to deliver this segment
     */
    bool needPreviousChunk() const; // NEED_PREVIOUS_CHUNK
    /**
     * Controls if the deliverer should store the parent chunk for this segment
     * @returns true if the previous chunk must be kept in memory for the next ingest
     */
    bool storeThisChunk() const; // not DISCARD_PREVIOUS_CHUNK
    /**
     * Sets the chunk requirements to NEED_PREVIOUS_CHUNK
     */
    void setThisSegmentRequiresPreviousChunk();

    iso13818_1::PCR pcr;
    iso13818_1::PCR originalPcr;
    Primitive<bool> gopBoundary;
    Primitive<unsigned int, ABR_STREAM_INFO_CLEAR_FLAGS> m_streamInfo;
    /// Used to not send EOC stream flag signal if enabled.
    Primitive<bool, false> m_remainingVideoFramesStatus;
    /// Indicates if this segment has only video frames.
    Primitive<bool, false> m_videoOnly;
protected:
    void setChunkRequirements(CHUNK_REQUIREMENTS value);
private:
    mutable porting::vector<porting::shared_ptr<Chunk> > m_chunkPointers;
    Primitive<CHUNK_REQUIREMENTS, DISCARD_PREVIOUS_CHUNK> m_chunkRequirements;
};


} // namespace unpaced
} // namespace deliverer
} // namespace abr

#endif

