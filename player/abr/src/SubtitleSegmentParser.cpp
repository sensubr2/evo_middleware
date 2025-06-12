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

namespace abr {

SubtitleSegmentParser::SubtitleSegmentParser(abr::ChunkSegmenter &segmenter) :
    SegmentParserBase(segmenter) {
}

SubtitleSegmentParser::SubtitleSegmentParser(abr::ChunkSegmenter &segmenter, porting::shared_ptr<porting::vector<char> > initSeg) :
    SegmentParserBase(segmenter),
    m_initSeg(initSeg) {
}

void SubtitleSegmentParser::parse(const ScatterCursor &cursor,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid,
                       bool &cueIsValid,
                       bool isFirstSegment)
{
    // we're going to examine the data with a WebVTT subtitle parser
    ScatterCursor cursorWithInitSection;
    if (NULL != m_initSeg.get() && !m_initSeg->empty()) {
        cursorWithInitSection.addBuffer(reinterpret_cast<const unsigned char*>(&(*m_initSeg)[0]), m_initSeg->size());
    }
    cursorWithInitSection.addBuffers(cursor, cursor.getLength());
    cursorWithInitSection.activate();
    WebVTTSubtitleParser subParser(cursorWithInitSection);

    isValid = false;
    cueIsValid = false;
    // check that the initial WebVTT header is there
    if (subParser.isValidWebVTT()) {
        isValid = true;

        // extract the PCR mapping from the X-TIMESTAMP-MAP metadata header
        iso13818_1::PCR TimeMappingPcr;
        DurationMs xtimeStamp = -1;
        isValid = (isValid && subParser.getTimeMapping(TimeMappingPcr, xtimeStamp));

        if (isValid) {
            // update the first PTS in segment info
            // this is the PTS from the X-TIMESTAMP-MAP header
            segmentInfo._firstPTS = TimeMappingPcr.getBase();
        }

        // find the first cue time
        DurationMs firstCueTime = -1;
        cueIsValid = subParser.getNextCueTimeStampInMs(firstCueTime);
        if (isValid && cueIsValid) {
            // calculate the resulting PCR value of the first cue time
            // it's the difference of the two time stamps in PCR added to the PTS time
            DurationMs diff = firstCueTime - xtimeStamp;
            m_firstCueTimePcr.fromMilliseconds(diff);
            m_firstCueTimePcr += TimeMappingPcr;

            // update the reference PTS in segment info
            // this is the PTS used for synchronising with other streams
            segmentInfo._info.referencePts = m_firstCueTimePcr.getBase();
        }
    } else {
        if (subParser.isXml()) {
            // not validating that it is really xml
            isValid = true;
            // should we even try to synchronise ttml subtitle data with video?
            // I think this will be good enough for DASH delivery, HLS positioning logic would be upset but HLS uses WebVTT
            segmentInfo._info.referencePts = 0;
            m_firstCueTimePcr.fromMilliseconds(0);
        }
    }
}

iso13818_1::PCR SubtitleSegmentParser::getFirstPtsFromParsing() {
    return m_firstCueTimePcr;
}

ChunkSegmenter &SubtitleSegmentParser::getSplitter() {
    return m_splitter;
}

} // namespace abr // LCOV_EXCL_LINE

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

