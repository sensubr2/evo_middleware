/*
 * Copyright (c) 2014: NDS Limited 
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

#ifndef __SUBTITLE_SEGMENT_SPLITTER_H__
#define __SUBTITLE_SEGMENT_SPLITTER_H__

#include "ChunkSegmenter.h"

namespace abr {

/**
 * Class to cut WebVTT segments into a single paced delivery output piece.
 */
class SubtitleSegmentSplitter : public ChunkSegmenter {
public:
    /** 
     * @see ChunkSegmenter::generateSegments()
     */
    virtual void generateSegments(Chunk &chunk);

    virtual void flush() {}

    virtual porting::string getSegmenterName() const { return "SubtitleSegmentSplitter"; };
};

} //namespace abr

#endif //__SUBTITLE_SEGMENT_SPLITTER_H__
