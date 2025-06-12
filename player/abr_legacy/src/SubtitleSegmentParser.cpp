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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "WebVTTSubtitleParser.h"
#include "Chunk.h"
#include "PCR.h"
#include "DownloadableSegment.h"

#include "SubtitleSegmentParser.h"

namespace legacy_abr {

SubtitleSegmentParser::SubtitleSegmentParser(legacy_abr::ChunkSegmenter &segmenter) : 
    SegmentParserBase(segmenter) {
}

void SubtitleSegmentParser::parse(const porting::vector<char> &subtitleBuffer,
                                  DEPRECATED_ABR_CHUNK_INFO &downloadableSegmentInfo,
                                  bool &isValid) {
    // we're going to examine the data with a WebVTT subtitle parser
    WebVTTSubtitleParser subParser(subtitleBuffer);

    // check that the initial WebVTT header is there
    isValid = subParser.isValidWebVTT();

    // extract the PCR mapping from the X-TIMESTAMP-MAP metadata header
    legacy_iso13818_1::PCR TimeMappingPcr;
    DurationMs xtimeStamp;
    isValid = (isValid && subParser.getTimeMapping(TimeMappingPcr, xtimeStamp));

    // find the first cue time
    DurationMs firstCueTime;
    isValid = (isValid && subParser.getNextCueTimeStampInMs(firstCueTime));

    if (isValid) {
        // calculate the resulting PCR value of the first cue time
        // it's the difference of the two time stamps in PCR added to the PTS time
        DurationMs diff = firstCueTime - xtimeStamp;
        m_firstCueTimePcr.fromMilliseconds(diff);
        m_firstCueTimePcr += TimeMappingPcr;

        // update the first PTS in segment info
        downloadableSegmentInfo._firstPTS = m_firstCueTimePcr.getBase();
        // assume
        downloadableSegmentInfo._info.referencePts = m_firstCueTimePcr.getBase();
    }
}

legacy_iso13818_1::PCR SubtitleSegmentParser::getFirstPtsFromParsing() {
    return m_firstCueTimePcr;
}

ChunkSegmenter &SubtitleSegmentParser::getSplitter() {
    return m_splitter;
}

} // namespace legacy_abr {

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

