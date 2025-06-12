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
#ifndef __PCR_SEGMENTER_H__
#define __PCR_SEGMENTER_H__

#include "BasePCRSegmenter.h"

namespace legacy_abr { 
namespace deliverer { 
namespace paced {
    class SegmenterTest;
/**
 * Provides the ability to cut a Chunk into a TsSegment::LIST on PCR boundaries.
 */
class PcrSegmenter: public BasePCRSegmenter {
    friend class legacy_abr::deliverer::paced::SegmenterTest;
public:
    /**
     * Constructor.
     */
    PcrSegmenter();

    /**
     * Calls the correctPcr method in softwarePCR, and passes this classes allocated discontinuity tolerance.
     */
    virtual void deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, legacy_iso13818_1::PCR &start, legacy_iso13818_1::PCR &end);
    /**
     * Used by algorithm to cut up chunk into packets.
     * A packet containing a PCR marks the point at which a new segment shall be created.
     * This function will generate segments based on PCR positioning.
     * @see forEachCircularBufferEntry<>() for interaction.
     * @param[in] pkt The next packet in which to search for a PCR.
     * @param[in] markerOffset Not used in this mode, defaulted to zero, but required to maintain consistancy in calling procedure.
     */
    void operator()(const legacy_iso13818_1::TSPacket &pkt);

    /**
     * Used by algorithm to mark end of buffer.
     * A segment must be created at this point even though it may not correspond with a PCR packet
     * else there will be a memory issue. If the circular buffer wraps, the next segment will have
     * the same PCR and so the discontinuity checking must be disabled.
     * @param[in] end   The position of the end of the buffer.
     */
    void operator()(const unsigned char *const end);
    /**
     * Cut the chunk provided into segments on PCR boundaries.
     * @param[out] segments     The segments generated for the given chunk.
     * @param[in] chunk The chunk to cut into segments.
     * @return The chunk duration in milliseconds.
     */
    virtual DurationMs cut(TsSegment::LIST &segments, Chunk &chunk);
protected:
    /**
     * Store the segment pointed to by m_lastSegment to the given length in the segments list.
     * The corrected software PCR will be store in the segment and the m_lastSegment member
     * unmodified.
     * @param segmentStart The start byte of the segment in the buffer.
     * @param segmentEnd The byte after the end of the segment in the buffer.
     * @param pcr The source pcr value of the segment.
     * @param gopBoundary True if this is the start of a new GOP, defaults to false.
     */
    void storeSegment(unsigned char *segmentStart, const unsigned char *segmentEnd, const legacy_iso13818_1::PCR &pcr, const bool gopBoundary = false);

    /// Position of last found PCR (or start of buffer if no PCR found)
    unsigned char *m_lastSegment;
    /// Value of last PCR found
    legacy_iso13818_1::PCR m_referencePcr;
    /// Target segment list (only valid during call to cut()).
    TsSegment::LIST *m_segments;
    /// Source chunk object (only valid during call to cut()).
    Chunk *m_chunk;
    /// Handles PCR discontinuities in the TS
    SoftwarePCR m_discontinuityHandler;
    /// At the end of the circular buffer, if we haven't seen a valid pcr then 
    /// postpone the storing of the segment until the next buffer.
    Primitive<bool> m_storeSegmentPostponed;
    /// The start byte of the postponed segment.
    unsigned char *m_postponedDataStart;
    /// The byte beyond the end of the postponed segment.
    const unsigned char *m_postponedDataEnd;

    /// The discontinuity tolerance when segmenting in this mode. set to 100Ms on initialisation.
    static const legacy_iso13818_1::PCR m_discontinuityTolerance;
    
};

} // namespace paced
} // namespace deliverer
} // namespace abr

#endif
