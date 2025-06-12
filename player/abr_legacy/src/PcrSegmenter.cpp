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
#include "PcrSegmenter.h"
#include "ForEachCircularBufferEntry.h"
#include "AbrCommon.h"
#include "Chunk.h"
#include "Segment.h"

namespace legacy_abr { 
namespace deliverer { 
namespace paced {

const legacy_iso13818_1::PCR PcrSegmenter::m_discontinuityTolerance(legacy_iso13818_1::PCR().fromMilliseconds(250));

PcrSegmenter::PcrSegmenter()
    : m_lastSegment(0)
    , m_referencePcr()
    , m_segments(0)
    , m_chunk()
    , m_discontinuityHandler()
    , m_postponedDataStart(0)
    , m_postponedDataEnd(0) {
}

void PcrSegmenter::operator()(const legacy_iso13818_1::TSPacket &pkt){
    if(m_lastSegment == 0) {
        m_lastSegment = pkt.getData();
    }
    if(pkt.checkSyncByte()) {
        const legacy_iso13818_1::PCR pcr(pkt.getPcr());
        if(pcr.isValid()) {

            if (m_storeSegmentPostponed) {
              storeSegment(m_postponedDataStart, m_postponedDataEnd, pcr);
            }

            if (m_referencePcr.isValid()) {
                // in the first chunk we have to save the buffer details in order to be able release it later
                storeSegment(m_lastSegment, pkt.getData(), m_referencePcr);
                m_lastSegment = pkt.getData();
            }
            m_referencePcr = pcr;
        }
    }
}


void PcrSegmenter::operator()(const unsigned char *const end) {
    if (m_referencePcr.isValid()) {

        storeSegment(m_lastSegment, end, m_referencePcr);
    } else {
        m_storeSegmentPostponed = true;
        m_postponedDataStart = m_lastSegment;
        m_postponedDataEnd = end;
    }
    m_lastSegment = 0;
}

DurationMs PcrSegmenter::cut(TsSegment::LIST &segments, Chunk &chunk) {
    m_segments = &segments;
    m_chunk = &chunk;
    m_referencePcr.invalidate();
    forEachCircularBufferEntry(chunk.getSegmentBuffer(), *this, *this);
    m_chunk = 0;

    return 
        segments.empty() ? 0 : (segments.back().pcr - segments.front().pcr).toMilliseconds();
}

void PcrSegmenter::storeSegment(unsigned char *segmentStart, const unsigned char *segmentEnd, const legacy_iso13818_1::PCR &pcr, const bool gopBoundary) {
    
    // Watch out for zero segmentStart or SegmentEnd - this shouldn't happen and implies a zero-sized segment has made it this far.
    // Zero sized segments should be caught and treated as a missing chunk. If we come across this then then log an error and make sure
    // we can continue safely
    unsigned long segmentLength = 0;
    if (!segmentStart || !segmentEnd) {
        LOG_ERROR("Null pointer encountered when attempting to store segment! Continuing with segmentLength = 0");
    } else {
        segmentLength = segmentEnd - segmentStart;
    }
    
    // if m_segments is empty, this is the first segment from a new chunk, and should be marked as an iframe start.
    bool iFrameStart = m_segments->empty();
    
    TsSegment s(segmentStart, segmentLength, TsSegment::Timestamp(true, pcr), iFrameStart);

    //Note that this is corrected as an afterthought so that the original pcr is stored in the segment constructor
    s.pcr = m_discontinuityHandler.convertPCR(pcr, PcrSegmenter::m_discontinuityTolerance);
    LOG_LOW(
        "Storing segment with pcr " + 
        porting::lexical_cast<porting::string>(s.pcr.toMilliseconds()) + 
        " from " + 
        porting::lexical_cast<porting::string>(pcr.toMilliseconds())
        );
    
    m_segments->push_back(s);
    m_storeSegmentPostponed = false;
}

void PcrSegmenter::deriveStartAndEndSegmentTimes(const DurationMs missingSegmentDuration, legacy_iso13818_1::PCR &start, legacy_iso13818_1::PCR &end) {
    if(!m_referencePcr.isValid() || !start.isValid()) {
        // Chunk loss at the very start of the stream. Start with an initial PCR of 0 and let the proven and bug free discontinuity handling fix everything.
        m_referencePcr = m_discontinuityHandler.convertPCR(legacy_iso13818_1::PCR(0), PcrSegmenter::m_discontinuityTolerance);
        start = m_referencePcr;
    } else {
        //The last used PCR value specified is valid so use it
    }
    end = start + legacy_iso13818_1::PCR().fromMilliseconds(missingSegmentDuration);
    m_discontinuityHandler.notifyChunksLost(1, missingSegmentDuration);
}


} // namespace paced
} // namespace deliverer
} // namespace legacy_abr
