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
 */

#ifndef __ISOBMFF_SEGMENT_SPLITTERS_H__
#define __ISOBMFF_SEGMENT_SPLITTERS_H__

#include "ChunkSegmenter.h"
#include "SoftwarePCR.h"

namespace abr {

/**
 * Class used to split IsoBmff audio segments into pieces for paced delivery.
 */
class IsoBmffAudioSegmentSplitter : public ChunkSegmenter {
public:
    IsoBmffAudioSegmentSplitter(SoftwarePCR& softPcr) : m_softPcr(softPcr) {}
    /**
     * @see ChunkSegmenter::generateSegments()
     */ 
    virtual void generateSegments(Chunk &chunk);

    virtual void flush() {}

    virtual porting::string getSegmenterName() const { return "IsoBmffAudioSegmentSplitter"; };

private:
    void addContiguousBlocks(iso14496_12::AccessUnitSample &auSamp,
                             iso13818_1::TS_PAYLOAD_PORTIONS &data,
                             iso23001_7::CENC* cenc);

    /// reference to parsers software pcr
    SoftwarePCR &m_softPcr;
};

class IsoBmffSubtitleSegmentSplitter : public ChunkSegmenter {
public:
    IsoBmffSubtitleSegmentSplitter(SoftwarePCR& softPcr) : m_softPcr(softPcr) {}
    /**
    * @see ChunkSegmenter::generateSegments()
    */
    virtual void generateSegments(Chunk &chunk);

    virtual void flush() {}

    virtual porting::string getSegmenterName() const { return "IsoBmffSubtitleSegmentSplitter"; };

private:
    void addContiguousBlocks(iso14496_12::AccessUnitSample &auSamp,
                             iso13818_1::TS_PAYLOAD_PORTIONS &data);
    /// reference to parsers software pcr
    SoftwarePCR &m_softPcr;
};

} //namespace abr

#endif //__ISOBMFF_SEGMENT_SPLITTERS_H__
