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
#ifndef WEBVTTSUBTITLEPARSER_H
#define WEBVTTSUBTITLEPARSER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PCR.h"
#include "TextParser.h"
#include "StringOverlay.h"

namespace legacy_abr {

/**
 * Support operations on subtitle text
 */
class WebVTTSubtitleParser : public TextParser {
public:
    /**
     * Construct a new parser to parse some WebVTT text.
     * @param text The subtitle text contents to parse.
     */
    WebVTTSubtitleParser(const porting::vector<char> &text);

    /**
     * Check the WebVTT header
     * @return True if the formatting checks out
     */
    bool isValidWebVTT();

    /**
     * Retrieve a PCR mapping of the first subtitle entry in the text
     * @param [out] pcr The presentation time stamp value in X-TimeStamp metadata header
     * @param [out] timeStamp Time in milliseconds of the WebVTT timestamp
     * @return True if the file is in the valid format and the information was successfully obtained
     */
    bool getTimeMapping(legacy_iso13818_1::PCR &pcr, DurationMs &timeStamp);

    /**
      * Parse a line to find the PTS ID
      * @param [in] line the line to parse
      * @param [in] endOfPtsId is the end of the PTS ID
      * @param [out] pcr The presentation time stamp value in X-TimeStamp metadata header
      */ 
    bool parsePtsID(const StringOverlay& line, StringOverlay::const_iterator& endOfPtsId, legacy_iso13818_1::PCR &pcr);

    /**
      * Parse a line to find the CUE TIME ID
      * @param [in] line the line to parse
      * @param [in] endOfCueTimeId is the end of the CUE TIME ID
      * @param [out] timeStamp Time in milliseconds of the WebVTT timestamp
      */ 
    bool parseCueTimeID(const StringOverlay& line, StringOverlay::const_iterator& endOfCueTimeId, DurationMs &timeStampInMs);

    /**
     * Get the subtitle cue timestamp from the current line of text
     * This method will return the next valid timestamp it finds in the subtitle text
     * @param [out] firstCueTimeStamp The next cue timestamp in milliseconds
     * @return True if the timestamp was successfully obtained
     */
    bool getNextCueTimeStampInMs(DurationMs &firstCueTimeStamp);

private:
    /**
     * Calculates a time in milliseconds of a provided WebVTT timestamp string
     * @param [in] WebVTT_TimeStamp The presentation time stamp of the first cue time
     * @param [out] Time in milliseconds of the provided WebVTT timestamp
     * @return true if the time was parsed successfully
     */
    bool cueTimestampToMs(StringOverlay WebVTT_TimeStamp, DurationMs &timeStamp);
};

} // namespace abr

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // #ifndef WEBVTTSUBTITLEPARSER_H
