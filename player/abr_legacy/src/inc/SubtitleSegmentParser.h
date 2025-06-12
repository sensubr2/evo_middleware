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

#ifndef __SUBTITLE_SEGMENT_PARSER_H__
#define __SUBTITLE_SEGMENT_PARSER_H__

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PCR.h"
#include "SegmentParserBase.h"
#include "SubtitleSegmentSplitter.h"

namespace legacy_abr {

/**
 * Segment Parser instance for subtitles.  This class
 * contains methods and definitions necessary to parse this data and to make the
 * extracted information available to the surrounding code in suitable ways.
 */
class SubtitleSegmentParser : public SegmentParserBase {
public:

    SubtitleSegmentParser(legacy_abr::ChunkSegmenter &segmenter);

    /// @return this instances parser type.
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() {
        return SUBTITLE_TEXT;
    }

    /**
     * Virtual method to construct a per-segment-type persistent data object
     * @return shared_ptr to the persistent data block associated with the
     *         TSSegmentParser class objects
     */
    virtual porting::shared_ptr<SegmentParserPersistBase> constructPersistData()
        { return porting::shared_ptr<SegmentParserPersistBase>(); } // return an empty shared pointer

    /**
     * Parses a segment in the subtitleBuffer.
     * @param subtitleBuffer the subtitles buffer contained in this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     */
    virtual void parse(const porting::vector<char> &subtitleBuffer,
                       DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid);

    /**
     * @return returns the alignment requirement for this payload type - which
     * for TS Packets is the TS_PACKET_SIZE - or 188 bytes.
     */
    virtual unsigned long getPayloadAlignmentLen() { return 0; }

    /**
     * @return the calulated Program Clock Reference of the first cue time
     */
    virtual legacy_iso13818_1::PCR getFirstPtsFromParsing();

    /**
     * Provide a trivial splitter that handles WebVTT segments.
     */
    virtual ChunkSegmenter &getSplitter();
private:
    /// the PCR of the first subtitle cue timeStamp
    legacy_iso13818_1::PCR m_firstCueTimePcr; // initialised to INVALID_TIME by default
    /// Splitter for WebVTT segments
    SubtitleSegmentSplitter m_splitter;
};

}

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // #ifndef __SUBTITLE_SEGMENT_PARSER_H__
