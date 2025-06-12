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

#ifndef __AUDIO_SEGMENT_SPLITTER_H__
#define __AUDIO_SEGMENT_SPLITTER_H__

#include "ChunkSegmenter.h"

namespace abr {

/**
 * Class used to split audio into pieces for paced delivery.
 */
class AudioSegmentSplitter : public ChunkSegmenter {
public:
    AudioSegmentSplitter(bool ID3HeaderStripped);
    /**
     * @see ChunkSegmenter::generateSegments()
     */ 
    virtual void generateSegments(Chunk &chunk);

    virtual void flush() {}

    virtual porting::string getSegmenterName() const { return "AudioSegmentSplitter"; };

private:
    // True if the ID3 header is going to be stripped.
    // False if it's going to be passed through the handleAllPes callback.
    Primitive<bool,true> m_ID3HeaderStripped;
};

} //namespace abr

#endif //__AUDIO_SEGMENT_SPLITTER_H__
