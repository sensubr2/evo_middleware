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
#ifndef SEGMENTER_H
#define SEGMENTER_H

#include "ChunkSegmenter.h"
#include "GroupedSegmentList.h"
#include "RoughDurationSegmenter.h"
#include "IFrameSegmenter.h"
#include "PortableObjects.h"

namespace abr {

class Chunk;
    
namespace deliverer {
namespace unpaced {
class SegmenterTest;
/** Enumerated type for tracking the type of cutter currently in use.
 */
typedef enum {
    CUTTER_TYPE_NONE,     ///< No cutter currently assigned.
    CUTTER_TYPE_PCR,      ///< PCR based cutter currently assigned.
    CUTTER_TYPE_DURATION, ///< Duration based cutter currently assigned.
    CUTTER_TYPE_PTS,      ///< Pts based cutter currently assigned.
    CUTTER_TYPE_IFRAME    ///< IFrame based cutter currently assigned.
} CUTTER_TYPE;

/**
 * Provides the capability to split a Chunk into multiple segments.
 * The work of deciding how to cut the Chunk into segments is delegated to another class.
 * Having generated the segment list, this class inserts additional segment "delimiters"
 * which helps the SegmentDeliverer control output and generate callbacks.
 */
class Segmenter : public ChunkSegmenter, public abr::Allocatable {
friend class SegmenterTest;
public:
    /**
     * Constructor.
     * @param[in] delayStart If valid, the amount of time ahead of this chunk to announce ECM changes.
     */
    Segmenter(const iso13818_1::PCR &delayStart);
    /**
     * Destructor.
     */
    ~Segmenter();
    /**
     * Release the segments from the provided chunk and move them to thegiven 
     * segment list.
     * @param chunk The chunk to consume the segments from.
     * @param segments The segment list to append the chunks from the segment to.
     */
    bool ingestSegments(porting::shared_ptr<Chunk> chunk, porting::shared_ptr<Chunk> previousChunk, TsSegment::LIST &segments);

    /**
     * @see {ChunkSegmenter::generateSegments}.
     */
    virtual void generateSegments(Chunk &chunk);

    virtual porting::string getSegmenterName() const { return "Segmenter"; };
private:

    ///Track ECM polarity of encrypted content (pointer will be 0 if stream is clear or delay start simulation is not required).
    Primitive<unsigned char> m_lastEcmTableId;
    ///The cutter
    porting::auto_ptr<BasePCRSegmenter> m_cutter;
    ///Track the type of cutter, in case we need to re-evaluate the type we need.
    Primitive<CUTTER_TYPE, CUTTER_TYPE_NONE> m_cutterType;
    ///Delay start value
    const iso13818_1::PCR m_delayStart;
    /// The last seen pcr value.
    iso13818_1::PCR m_lastPcr;
    /// A flag to indicate if we have previously seen chunks which contain clear content.
    Primitive<bool> m_clearContentSeen;
};

} // namespace unpaced
} // namespace deliverer
} // namespace abr

#endif
