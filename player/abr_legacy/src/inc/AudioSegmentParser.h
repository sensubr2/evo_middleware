/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef __AUDIO_SEGMENT_PARSER_H__
#define __AUDIO_SEGMENT_PARSER_H__

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AudioSegmentSplitter.h"
#include "PCR.h"
#include "SegmentParserBase.h"

namespace legacy_abr {

/**
 * Segment Parser instance for audio.  This class
 * contains methods and definitions necessary to parse this data and to make the
 * extracted information available to the surrounding code in suitable ways.
 */
class AudioSegmentParser : public SegmentParserBase {
public:
    AudioSegmentParser(legacy_abr::ChunkSegmenter &delivererSplitter, bool ID3HeaderStripped);

    /// @return this instances parser type.
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() {
        return AUDIO_PAYLOAD;
    }

    /**
     * Virtual method to construct a per-segment-type persistent data object
     * @return shared_ptr to the persistent data block associated with the
     *         AudioSegmentParser class objects
     */
    virtual porting::shared_ptr<SegmentParserPersistBase> constructPersistData()
        { return porting::shared_ptr<SegmentParserPersistBase>(); } // return an empty shared pointer

    /**
     * Parses a segment in the audioBuffer.
     * @param audioBuffer the audio buffer contained in this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     */
    virtual void parse(const porting::vector<char> &audioBuffer,
                       DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid);

    /**
     * @return returns the alignment requirement for this payload type - which
     * for TS Packets is the TS_PACKET_SIZE - or 188 bytes.
     */
    virtual unsigned long getPayloadAlignmentLen() { return 0; }

    /**
     * @return the calulated Program Clock Reference of the first audio segment
     */
    virtual legacy_iso13818_1::PCR getFirstPtsFromParsing();

    /**
     * Provide a splitter that cuts audio into segments.
     * The default behaviour only knows how to handle video based TS so this is
     * needed to handle alternate audio packaging.
     */
    virtual ChunkSegmenter &getSplitter();
private:
    /// the first PTS of the segment
    legacy_iso13818_1::PCR m_firstPTS; // initialised to INVALID_TIME by default
    /// An audio specific splitter
    AudioSegmentSplitter m_splitter;
};

}

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // #ifndef __AUDIO_SEGMENT_PARSER_H__
