/*
 * Copyright (c) 2012: NDS Limited 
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
#include "TextParser.h"
#include "StringOverlay.h"
#include "PCR.h"

namespace legacy_abr {

// useful strings for parsing
const porting::string WEBVTT_HEADER = "WEBVTT"; ///< Header used to start all valid WebVTT files
const porting::string X_TIMESTAMP_MAP_HEADER = "X-TIMESTAMP-MAP="; ///< Apple's cue time to video time header
const porting::string X_TIMESTAMP_MAP_PTS_ID = "MPEGTS:"; ///< the video time entry in the X-TIMESTAMP-MAP
const porting::string X_TIMESTAMP_MAP_CUE_TIME_ID = "LOCAL:"; ///< the cue time entry in the X-TIMESTAMP-MAP
const porting::string X_TIMESTAMP_CUE_OPERATOR = "-->"; ///< All cues start with this in the form starttime --> endtime

/// Enum of different time formats allowed in WebVTT
typedef enum {
    HOURS_MINUTES_SECONDS,
    MINUTES_SECONDS,
    SECONDS_ONLY,
    INVALID
} WEBVTT_TIME_TYPE;

WebVTTSubtitleParser::WebVTTSubtitleParser(const porting::vector<char> &text) : TextParser(text) {
}

bool WebVTTSubtitleParser::isValidWebVTT() {
    bool subtitles_good = false;

    // check that there's anything there at all
    if (eof()) {
        LOG_WARNING("Subtitles had no content");
    } else {
        // the TextParser base class will have removed initial UTF-8 BOM bytes if they were there
        StringOverlay line = readline();
        // check the initial header
        StringOverlay::const_iterator startOfHeader = line.begin();
        StringOverlay::const_iterator endOfHeader = startOfHeader + 6;
        if ( (line.substr(startOfHeader, endOfHeader) != WEBVTT_HEADER) || 
             (line.size() > 6 && !((line[6] == ' ') || (line[6] == '\t'))) ) {
            LOG_WARNING("Failed to find valid WEBVTT header in subtitles");
        } else {
            subtitles_good = true;
            LOG_LOW("Found valid WEBVTT header");
        }
    }
    LOG_MESSAGE("isValidWebVTT returns: " + porting::lexical_cast<porting::string>(subtitles_good));
    return subtitles_good;
}

bool WebVTTSubtitleParser::getTimeMapping(legacy_iso13818_1::PCR &pcr, DurationMs &timeStampInMs) {
    bool subtitles_good = false;

    // ignore any other metadata headers for now - we're only interested in the time mapping one at the moment
    while (!eof()) {

        // Some codecs add spaces in the tag, so let's get rid of all the spaces first.
        porting::string lineString = readline().str();
        size_t posSpace = lineString.find(' ');
        while (posSpace != porting::string::npos) {
            lineString = lineString.substr(0, posSpace) + lineString.substr(posSpace + 1);
            posSpace = lineString.find(' ');
        }
        StringOverlay line(lineString.c_str(), lineString.length());

        if (line.size() < X_TIMESTAMP_MAP_HEADER.length()) {
            continue;
        }
        StringOverlay::const_iterator endOfHeader = line.begin() + X_TIMESTAMP_MAP_HEADER.length();

        if (line.substr(line.begin(), endOfHeader) == X_TIMESTAMP_MAP_HEADER) {
            LOG_LOW("Found header. Going to extract it and check for PTS_ID and CUE_TIME_ID");

            // if first is X_TIMESTAMP_MAP_PTS_ID, the X_TIMESTAMP_MAP_CUE_TIME_ID is following
            if (strlen(endOfHeader) < X_TIMESTAMP_MAP_PTS_ID.length()) {
                continue;
            }
            if (line.substr(endOfHeader, endOfHeader+X_TIMESTAMP_MAP_PTS_ID.length()) == X_TIMESTAMP_MAP_PTS_ID) {
                StringOverlay::const_iterator endOfPtsId = endOfHeader + X_TIMESTAMP_MAP_PTS_ID.length();
                if (parsePtsID(line, endOfPtsId, pcr)) {
                    StringOverlay::const_iterator startOfCueTimeId = line.find(',', endOfPtsId) + 1;
                    StringOverlay::const_iterator endOfCueTimeId = startOfCueTimeId + X_TIMESTAMP_MAP_CUE_TIME_ID.length();
                    if (parseCueTimeID(line, endOfCueTimeId, timeStampInMs)) {
                        subtitles_good = true;
                    }
                }
            // if first is X_TIMESTAMP_MAP_CUE_TIME_ID, the X_TIMESTAMP_MAP_PTS_ID is following
            } else {
                if (strlen(endOfHeader) < X_TIMESTAMP_MAP_CUE_TIME_ID.length()) {
                    continue;
                }
                if (line.substr(endOfHeader, endOfHeader+X_TIMESTAMP_MAP_CUE_TIME_ID.length()) == X_TIMESTAMP_MAP_CUE_TIME_ID) {
                    StringOverlay::const_iterator endOfCueTimeId = endOfHeader + X_TIMESTAMP_MAP_CUE_TIME_ID.length();
                    if (parseCueTimeID(line, endOfCueTimeId, timeStampInMs)) {
                        StringOverlay::const_iterator startOfPtsId = line.find(',', endOfCueTimeId) + 1;
                        StringOverlay::const_iterator endOfPtsId = startOfPtsId + X_TIMESTAMP_MAP_PTS_ID.length();
                        if (parsePtsID(line, endOfPtsId, pcr)) {
                            subtitles_good = true;
                        }
                    }
                }
            }
            if (subtitles_good) {
                break;
            }
        }
    }
    LOG_MESSAGE("getTimeMapping returns: " + porting::lexical_cast<porting::string>(subtitles_good));
    return subtitles_good;
}

bool WebVTTSubtitleParser::parsePtsID(const StringOverlay& line, 
                                      StringOverlay::const_iterator& endOfPtsId,
                                      legacy_iso13818_1::PCR &pcr) {

    StringOverlay::const_iterator endOfPtsValue = line.find(',', endOfPtsId);
    StringOverlay ptsString = line.substr(endOfPtsId, endOfPtsValue);
    // try converting the PTS into a value then assign it into a PCR
    legacy_iso13818_1::PCR::PCR_BASE_TYPE ptsValue = 0;
    legacy_iso13818_1::PCR::PCR_BASE_TYPE ptsExtValue = 0;
    if (ptsString.asUnsigned<legacy_iso13818_1::PCR::PCR_BASE_TYPE>(ptsValue)) {
        LOG_LOW("Updating PCR");
        // update the PCR if all went well
        pcr = legacy_iso13818_1::PCR(ptsValue, ptsExtValue);
        return true;
    }
    return false;
}

bool WebVTTSubtitleParser::parseCueTimeID(const StringOverlay& line,
                                          StringOverlay::const_iterator& endOfCueTimeId, 
                                          DurationMs &timeStampInMs) {

    if (cueTimestampToMs(line.substr(endOfCueTimeId), timeStampInMs)) {
        LOG_LOW("Timestamp was successfully obtained");
        return true;
    }
    return false;
}

bool WebVTTSubtitleParser::getNextCueTimeStampInMs(DurationMs &firstCueTimeStamp) {
    bool timestamp_good = false;
    while (!timestamp_good && !eof()) {
        StringOverlay line = readline();

        StringOverlay::const_iterator timeStampOperatorStart = line.find('-');
        StringOverlay::const_iterator timeStampOperatorEnd = timeStampOperatorStart + 3;
        LOG_LOW("Looking for a cue timestamp");
        // look for a cue timestamp operator
        if (timeStampOperatorStart != line.end()) {
            LOG_LOW("Found timestamp operator");
            if (line.end() >= timeStampOperatorEnd &&
                line.substr(timeStampOperatorStart, timeStampOperatorEnd) == X_TIMESTAMP_CUE_OPERATOR) {
                LOG_LOW("Pasring timestamp");
                // try parsing it for a time
                timestamp_good = cueTimestampToMs(line, firstCueTimeStamp);
                LOG_LOW("Parsing result: " + porting::lexical_cast<porting::string>(timestamp_good));
            }
        }
    }
    LOG_MESSAGE("getNextCueTimeStampInMs returns: " + porting::lexical_cast<porting::string>(timestamp_good));
    return timestamp_good;
}

bool WebVTTSubtitleParser::cueTimestampToMs(StringOverlay WebVTT_TimeStamp, DurationMs &timeStampInMs) {
    /* there are three possible formats for WebVTT timestamps according to http://dev.w3.org/html5/webvtt/#dfn-webvtt-timestamp
     *
     * format 1: ???hh:mm:ss.sss there may be more than two hour digits
     * format 2: mm:ss.sss
     * format 3: ???ss.sss       there may be more than two second digits
     *
     * in formats 1 and 2: the minutes and the integer part of the seconds must be in the range 0 -> 59 but hours are unconstrained
     * in format 3: the integer part of seconds is also unconstrained
     */
    bool timestamp_good = true;
    bool seconds_only_format = false;

    StringOverlay::const_iterator start = WebVTT_TimeStamp.begin();

    const unsigned int numMinDigits = 2;
    const unsigned int numSecDigits = 2;
    const unsigned int numMsDigits = 3;

    unsigned int hoursColon;
    unsigned int minutesColon;
    unsigned int secondsDecimalPoint;

    int hours = 0;
    int minutes = 0;
    int seconds = 0;
    int milliseconds = 0;

    // find some timestamp markers
    StringOverlay::const_iterator firstColonPtr = WebVTT_TimeStamp.find(':');
    StringOverlay::const_iterator decimalPointPtr = WebVTT_TimeStamp.find('.');
    StringOverlay::const_iterator arrowMarkerPtr = WebVTT_TimeStamp.find('-');

    // a decimal point will appear in all three formats (before the arrow marker if it exists)
    if ((decimalPointPtr == WebVTT_TimeStamp.end()) || (decimalPointPtr > arrowMarkerPtr)) {
        LOG_LOW("A decimal point will appear in all three formats");
        timestamp_good = false;
    }

    // all three formats must have exactly three numerical digits following the decimal point
    if (timestamp_good &&
        (WebVTT_TimeStamp.substr(decimalPointPtr + 1).numDigits() != numMsDigits)) {
        LOG_LOW("All three formats don't have three numerical digits following the decimal point");
        timestamp_good = false;
    }

    // at least one colon will appear in the first two formats (before the arrow marker if it exists)
    if (timestamp_good &&
        (firstColonPtr != WebVTT_TimeStamp.end()) && (firstColonPtr < arrowMarkerPtr))
    {
        LOG_LOW("At least one colon appears in the first two formats");
        const int firstColon = firstColonPtr - WebVTT_TimeStamp.begin();

        // check for hours, minutes and seconds format
        hoursColon = firstColon;
        minutesColon = hoursColon + numMinDigits + 1;
        secondsDecimalPoint = minutesColon + numSecDigits + 1;
        if ((WebVTT_TimeStamp[minutesColon] == ':') && (WebVTT_TimeStamp[secondsDecimalPoint] == '.')) {
            LOG_LOW("Continue parsing");
            //timestamp_good = (timestamp_good && (WebVTT_TimeStamp.substr(firstColonPtr + 1).numDigits() == numMinDigits));
            timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start, start + hoursColon).asInt(hours));
            timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start + hoursColon + 1, start + minutesColon).asInt(minutes));
            timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start + minutesColon + 1, start + secondsDecimalPoint).asInt(seconds));
            timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start + secondsDecimalPoint + 1, start + secondsDecimalPoint + 1 + numMsDigits).asInt(milliseconds));
        } else {
            // check for minutes and seconds format
            LOG_LOW("Check for minutes and seconds format");
            minutesColon = firstColon;
            secondsDecimalPoint = minutesColon + numSecDigits + 1;
            if ((minutesColon == numMinDigits) && WebVTT_TimeStamp[secondsDecimalPoint] == '.') {
                LOG_LOW("Continue parsing");
                timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start, start + numMinDigits).asInt(minutes));
                timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start + minutesColon + 1, start + secondsDecimalPoint).asInt(seconds));
                timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start + secondsDecimalPoint + 1, start + secondsDecimalPoint + 1 + numMsDigits).asInt(milliseconds));
            } else {
                // this string doesn't match any of the formats
                LOG_LOW("String doesn't match any of the formats");
                timestamp_good = false;
            }
        }
    } else { // this must be the seconds only format
        LOG_LOW("This must be the seconds only format");
        seconds_only_format = true;

        secondsDecimalPoint = decimalPointPtr - start;
        timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start, start + secondsDecimalPoint).asInt(seconds));
        timestamp_good = (timestamp_good && WebVTT_TimeStamp.substr(start + secondsDecimalPoint + 1, start + secondsDecimalPoint + 1 + numMsDigits).asInt(milliseconds));
    }

    // do some range checking
    // seconds must be between 0 and 59 except in the seconds only format where they are unconstrained
    timestamp_good = ((timestamp_good) &&
                        (seconds_only_format || ((seconds >= 0) && (seconds <= 59))) );
    LOG_LOW("Checking seconds (0-59): " + porting::lexical_cast<porting::string>(timestamp_good));
    // minutes must be between 0 and 59 in all formats
    timestamp_good = (timestamp_good && (minutes >= 0) && (minutes <= 59));
    LOG_LOW("Checking minutes (0-59): " + porting::lexical_cast<porting::string>(timestamp_good));
    // hours are unconstrained

    // get the answer in milliseconds
    if (timestamp_good) {
        const int milliseconds_in_a_second = 1000;
        const int seconds_in_a_minute = 60;
        const int minutes_in_a_hour = 60;
        timeStampInMs = (((((hours * minutes_in_a_hour) + minutes) * seconds_in_a_minute) + seconds) * milliseconds_in_a_second) + milliseconds;
        LOG_LOW("timeStampInMs = " + porting::lexical_cast<porting::string>(timeStampInMs));
    } else {
        timeStampInMs = 0;
        LOG_WARNING("Invalid WebVTT timestamp: returning 0 milliseconds");
    }
    LOG_MESSAGE("getNextCueTimeStampInMs returns: " + porting::lexical_cast<porting::string>(timestamp_good));
    return timestamp_good;
}

} // namespace legacy_abr

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
