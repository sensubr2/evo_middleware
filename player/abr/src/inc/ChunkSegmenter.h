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
#ifndef CHUNKSEGMENTER_H
#define CHUNKSEGMENTER_H

#include "PortableObjects.h"
#include "Primitive.h"
#include "TrickModeConfiguration.h"
#include "SegmentParserBase.h"
#include "ConsumerCallback.h"
#include "IsoBmffBoxDefs.h"
#include "Chunk.h"
#include "AudioSegment.h"
#include "AudioFrameHeaderParser.h"

namespace abr {

/**
 * Interface for segmenting a chunk.
 */
class ChunkSegmenter {
public:
    /**
     * Generate segments for the given chunk and associate them with the chunk.
     * @param chunk The chunk to segment.
     * @param indexes The indices to use for segmentation if available.
     */
    virtual void generateSegments(Chunk &chunk) = 0;

    /**
     * @returns true for AccessUnitSegmenter, otherwise false
     *
     * RE GB review comments. "Add a note in comment to consider refactoring later"
     */
    virtual bool usesSoftwareDemux() { return false; }

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    /**
     * Generate a list containing one subtitle delivery segment for the given chunk
     * and associates it with the chunk.
     * @param chunk The chunk to segment.
     * @param pcr The calulated Program Clock Reference of the first cue time
     */
    void generateSubtitleSegment(Chunk &chunk, iso13818_1::PCR pcr);
    /**
     * TS-Specific version of generateAudioSegments()
     * Generate a list of audio delivery segments for the given chunk
     * and associates it with the chunk.
     * @param chunk The chunk to segment.
     */
    void TSGenerateAudioSegments(Chunk &chunk);
#endif
    /**
     * DASH-IsoBmff specific routine to accumulate all the contiguous blocks of
     * an audio AU into a single TS_PAYLOAD_PORTIONS vector.
     * @param[in] reference to an Iso AccessUnitSegment class instance
     * @param[in] reference to a TS_PAYLOAD_PORTIONS vector.
     */
    void ISOAddContigBlks(iso14496_12::AccessUnitSample &auSamp,
                          iso13818_1::TS_PAYLOAD_PORTIONS &segBatch);
    /**
     * DASH-IsoBmff specific version of generateAudioSegments()
     * Generate a list of audio delivery segments for the given chunk
     * and associates it with the chunk.
     * @param chunk The chunk to segment.
     */
    void ISOGenerateAudioSegments(Chunk &chunk);
    /**
     * Generate a list of audio delivery segments for the given chunk
     * and associates it with the chunk.
     * @param chunk The chunk to segment.
     */
    void generateAudioSegments(Chunk &chunk);

    virtual void setPids(uint16_t videoPid, uint16_t audioPid) {};

    // Getters for the selected pids.
    virtual uint16_t getAudioPid() const { return 0; }
    virtual uint16_t getVideoPid() const { return 0; }

    virtual porting::string getSegmenterName() const = 0;

    /**
     * A virtual destructor
     */
    virtual ~ChunkSegmenter() {}
};

} // namespace abr

#endif // #ifndef CHUNKSEGMENTER_H
