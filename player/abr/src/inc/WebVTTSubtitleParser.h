/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef WEBVTTSUBTITLEPARSER_H
#define WEBVTTSUBTITLEPARSER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PCR.h"
#include "TextParser.h"
#include "StringOverlay.h"

#include "TextScatterCursor.h"

namespace abr {
    
/**
 * Support operations on subtitle text
 */
class WebVTTSubtitleParser {
    TextScatterCursor m_cursor;
    TextScatterCursor::LineIterator m_timeMappingIter;
public:
    /**
     * Construct a new parser to parse some WebVTT text.
     * @param cursor The subtitle text contents to parse.
     */
    explicit WebVTTSubtitleParser(const ScatterCursor& cursor);
    
    /**
     * Check the WebVTT header
     * @return True if the formatting checks out
     */
    bool isValidWebVTT();

    /**
     * Check if someone passed us xml to the WebVTT parser
     */
    bool isXml();

    /**
     * Retrieve a PCR mapping of the first subtitle entry in the text
     * @param [out] pcr The presentation time stamp value in X-TimeStamp metadata header
     * @param [out] timeStamp Time in milliseconds of the WebVTT timestamp
     * @return True if the file is in the valid format and the information was successfully obtained
     */
    bool getTimeMapping(iso13818_1::PCR &pcr, DurationMs &timeStamp);
    
    /**
     * Get the subtitle cue timestamp from the current line of text
     * This method will return the next valid timestamp it finds in the subtitle text
     * @param [out] firstCueTimeStamp The next cue timestamp in milliseconds
     * @return True if the timestamp was successfully obtained
     */
    bool getNextCueTimeStampInMs(DurationMs &firstCueTimeStamp);
};

} // namespace abr

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // #ifndef WEBVTTSUBTITLEPARSER_H
