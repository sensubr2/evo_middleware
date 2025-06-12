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
#include "PortableObjectsXML.h"

namespace abr {

// useful strings for parsing
const porting::string WEBVTT_HEADER = "WEBVTT"; ///< Header used to start all valid WebVTT files
const porting::string X_TIMESTAMP_MAP_HEADER = "X-TIMESTAMP-MAP"; ///< Apple's cue time to video time header
const porting::string X_TIMESTAMP_MAP_PTS_ID = "MPEGTS"; ///< the video time entry in the X-TIMESTAMP-MAP
const porting::string X_TIMESTAMP_MAP_CUE_TIME_ID = "LOCAL"; ///< the cue time entry in the X-TIMESTAMP-MAP
const porting::string X_TIMESTAMP_CUE_OPERATOR = "-->"; ///< All cues start with this in the form starttime --> endtime

/// Enum of different time formats allowed in WebVTT
typedef enum {
    HOURS_MINUTES_SECONDS,
    MINUTES_SECONDS,
    SECONDS_ONLY,
    INVALID
} WEBVTT_TIME_TYPE;

StringScatterCursor getTextAfterMatch(const StringScatterCursor& text, const porting::string& str);
StringScatterCursor getTextAfterMatch(const StringScatterCursor& text, const char ch);

struct SplitResult
{
    StringScatterCursor left;
    StringScatterCursor right;
    Primitive<bool> matchedSplitChar;
};

SplitResult splitText(const StringScatterCursor& text, const char splitter);
bool parseSeconds(const StringScatterCursor& text, bool limitSecondLen, DurationMs& seconds, DurationMs& milliseconds);
bool parseTimestamp(const StringScatterCursor& text, DurationMs &timeStamp);
StringScatterCursor skipUtf8BOM(const StringScatterCursor& text);

WebVTTSubtitleParser::WebVTTSubtitleParser(const ScatterCursor& cursor)
    : m_cursor(cursor)
    , m_timeMappingIter(m_cursor.end()) 
{}

StringScatterCursor skipUtf8BOM(const StringScatterCursor& text) {
    const porting::string UTF8_BOM = "\xEF\xBB\xBF";
    if(text.beginsWith(UTF8_BOM)) {
        return text.substring(UTF8_BOM.size());
    }
    return text;
}

bool WebVTTSubtitleParser::isValidWebVTT() {

    bool subtitles_good = false;
    TextScatterCursor::LineIterator firstLine = m_cursor.begin();
    if (firstLine == m_cursor.end()) {
        LOG_WARNING("Subtitles had no content");
    } else {
        StringScatterCursor text = skipUtf8BOM(*firstLine);
        if(!text.beginsWith(WEBVTT_HEADER) || (text.size() > 6 && !((text[6] == ' ') || (text[6] == '\t'))) ) {
            LOG_WARNING("Failed to find valid WEBVTT header in subtitles");
        } else {
            subtitles_good = true;
            LOG_LOW("Found valid WEBVTT header");
        }
    }
    LOG_MESSAGE("isValidWebVTT returns: " + porting::lexical_cast<porting::string>(subtitles_good));
    return subtitles_good;
}
bool WebVTTSubtitleParser::isXml() {
    bool isxml = false;
    TextScatterCursor::LineIterator firstLine = m_cursor.begin();
    if (firstLine != m_cursor.end()) {
        StringScatterCursor text = skipUtf8BOM(*firstLine);
        if ((text.size() > 0) && (text[0] == '<')) {
            const bool deepXmlValidation = false;
            // Validating that it is really xml is more work
            if (deepXmlValidation) {
                porting::vector<char> document;
                ScatterCursor sc(m_cursor.getOriginalCursor());
                if (sc.getBytesAsVector(document)) {
                    porting::XMLDocument xmlDocument;
                    // Using loadBuffer as document is probably not null-terminated
                    if (xmlDocument.loadBuffer(&document[0], document.size()) && !xmlDocument.empty()) {
                        // not validating that it is really ttml
                        isxml = true;
                    }
                }
            } else {
                isxml = true;
            }
        }
    }
    LOG_MESSAGE("isXml returns: " + porting::lexical_cast<porting::string>(isxml));
    return isxml;
}

StringScatterCursor getTextAfterMatch(const StringScatterCursor& text, const porting::string& str) {
    StringScatterCursor result;
    int64_t offset = text.find(str);
    if(offset >= 0) {
        result = text.substring(offset + str.size());
    }
    return result;
}
StringScatterCursor getTextAfterMatch(const StringScatterCursor& text, const char ch) {
    StringScatterCursor result;
    int64_t offset = text.find(ch);
    if(offset >= 0) {
        result = text.substring(offset + 1);
    }
    return result;
}

SplitResult splitText(const StringScatterCursor& text, const char splitter) {
    int64_t offset = text.find(splitter);
    SplitResult result;
    if(offset >= 0) {
        result.matchedSplitChar = true;
        result.left = StringScatterCursor(text, offset);
        result.right = text.substring(offset + 1);
    } else {
        result.left = text;
    }
    return result;
}

bool parseSeconds(const StringScatterCursor& text, bool limitSecondLen, DurationMs& seconds, DurationMs& milliseconds) {
    bool valid = true;
    // Input is 'ss.mmm' split on dot
    const SplitResult sr = splitText(text, '.');
    int sscDuration = 0;
    if(sr.matchedSplitChar) {
        // remove any data after the milliseconds separated by a space
        const SplitResult srExtra = splitText(sr.right, ' ');
        if(srExtra.left.size() != 3) {
            // bad millisecond digits;
            LOG_LOW("Requires 3 digits for milliseconds");
            valid = false;
        } else {
            valid &= srExtra.left.asInt(sscDuration);
            milliseconds = sscDuration;
        }
    } else {
        milliseconds = 0;
    }
    if(sr.left.empty() || (limitSecondLen && sr.left.size() != 2)) {
        // bad seconds
        LOG_LOW("Requires 2 digits for seconds");
        valid = false;
    } else {
        valid &= sr.left.asInt(sscDuration);
        seconds = sscDuration;
    }
    return valid;
}

bool parseTimestamp(const StringScatterCursor& text, DurationMs &timeStamp) {
    bool valid = false;
    /* there are three possible formats for WebVTT timestamps according to http://dev.w3.org/html5/webvtt/#dfn-webvtt-timestamp
     *
     * format 1: ???hh:mm:ss.sss there may be more than two hour digits
     * format 2: mm:ss.sss
     * format 3: ???ss.sss       there may be more than two second digits
     *
     * in formats 1 and 2: the minutes and the integer part of the seconds must be in the range 0 -> 59 but hours are unconstrained
     * in format 3: the integer part of seconds is also unconstrained
     *
     * Later versions of the WebVTT spec have removed format 3
     */
    const int seconds_in_a_minute = 60;
    const int minutes_in_a_hour = 60;

    if(text.find('.') < 0) {
        LOG_LOW("Missing decimal point");
    } else {
        const SplitResult sr1 = splitText(text, ':');
        const SplitResult sr2 = splitText(sr1.right, ':');
        const StringScatterCursor& left = sr1.left;
        const StringScatterCursor& mid = sr2.left;
        const StringScatterCursor& right = sr2.right;
        if(right.size() > 0) {
            // format 1
            if(mid.size() != 2) {
                LOG_LOW("Requires 2 digits for minutes");
            } else {

                int hours;
                int minutes;
                DurationMs seconds;
                DurationMs millisecs;
                if(left.asInt(hours) && mid.asInt(minutes) && parseSeconds(right, true, seconds, millisecs)) {
                    if(minutes >= 0 && minutes < minutes_in_a_hour) {
                        if(seconds >= 0 && seconds < seconds_in_a_minute) {
                            timeStamp = ((((hours * minutes_in_a_hour) + minutes) * seconds_in_a_minute) + seconds) * MILLISECONDS_IN_SECOND + millisecs;
                            LOG_LOW("timeStampInMs (hh:mm:ss.mmm) = " + porting::lexical_cast<porting::string>(timeStamp));
                            valid = true;
                        }
                    }
                }
            }
        } else if(mid.size() > 0) {
            // format 2
            int minutes;
            DurationMs millisecs;
            DurationMs seconds;
            if(left.asInt(minutes) && parseSeconds(mid, true, seconds, millisecs)) {
                if(minutes >= 0 && minutes < minutes_in_a_hour) {
                    if(seconds >= 0 && seconds < seconds_in_a_minute) {
                        timeStamp = ((minutes * seconds_in_a_minute) + seconds) * MILLISECONDS_IN_SECOND + millisecs;
                        LOG_LOW("timeStampInMs (mm:ss.mmm) = " + porting::lexical_cast<porting::string>(timeStamp));
                        valid = true;
                    }
                }
            }
        } else {
            // format 3
            DurationMs millisecs;
            DurationMs seconds;
            if(parseSeconds(text, false, seconds, millisecs)) {
                timeStamp = seconds * MILLISECONDS_IN_SECOND + millisecs;
                LOG_LOW("timeStampInMs (ssss.mmm) = " + porting::lexical_cast<porting::string>(timeStamp));
                valid = true;
            }
        }
    }
    if(!valid) {
        LOG_WARNING("Invalid WebVTT timestamp: returning 0 milliseconds");
        timeStamp = 0;
    }
    return valid;
}

bool WebVTTSubtitleParser::getTimeMapping(iso13818_1::PCR &pcr, DurationMs &timeStamp) {

    bool subtitles_good = false;
    bool inHeader = true;
    TextScatterCursor::LineIterator line = m_cursor.begin();
    // first line is the WebVTT header, we can skip it
    ++line;
    for(; line != m_cursor.end(); ++line) {
        if(inHeader && line->size() == 0) {
            inHeader = false;
        }
        StringScatterCursor restOfText = getTextAfterMatch(*line, X_TIMESTAMP_MAP_HEADER);
        if(restOfText.size() > 0) {
            StringScatterCursor afterEquals = getTextAfterMatch(restOfText, '=');
            if(afterEquals.size() > 0) {
                const SplitResult sr = splitText(afterEquals, ',');
                // values can be in both orders (MPEGTS, LOCAL) and (LOCAL, MPEGTS)
                // try parsing both ways and see which gives results
                const StringScatterCursor mpegTsLeft = getTextAfterMatch(sr.left, X_TIMESTAMP_MAP_PTS_ID);
                const StringScatterCursor mpegTsRight = getTextAfterMatch(sr.right,X_TIMESTAMP_MAP_PTS_ID);
                const StringScatterCursor localLeft = getTextAfterMatch(sr.left, X_TIMESTAMP_MAP_CUE_TIME_ID);
                const StringScatterCursor localRight = getTextAfterMatch(sr.right, X_TIMESTAMP_MAP_CUE_TIME_ID);

                const StringScatterCursor& mpegTs = (mpegTsLeft.size() > 0) ? mpegTsLeft : mpegTsRight;
                const StringScatterCursor& local = (localLeft.size() > 0) ? localLeft : localRight;
                if(mpegTs.size() > 0) {
                    StringScatterCursor tsTimestamp = getTextAfterMatch(mpegTs, ':').trim();
                    ABR_PTS_90_KHZ number = porting::lexical_cast<ABR_PTS_90_KHZ>(tsTimestamp.asString());
                    pcr = iso13818_1::PCR(number, 0);
                } else {
                    LOG_WARNING("Invalid WebVTT X-TIMESTAMP-MAP: no MPEGTS entry");
                }
                if(local.size() > 0) {
                    StringScatterCursor localTimestamp = getTextAfterMatch(local, ':').trim();
                    subtitles_good = parseTimestamp(localTimestamp, timeStamp);
                } else {
                    LOG_WARNING("Invalid WebVTT X-TIMESTAMP-MAP: no LOCAL entry");
                }
            }
            m_timeMappingIter = line;
            break;
        } else {
            /*if(!inHeader) {
                if(line->find(X_TIMESTAMP_CUE_OPERATOR) >= 0) {
                    // this should end our search for the timestamp map header, since we have reached a cue entry
                    // unfortunately one of our unit tests assumes we can find a timestamp map after a cue entry
                    // we then find the next cue entry after the timestamp map, this seems like broken content
                    // but I don't know if we will see that in the real world so the logic has been preserved
                    // after refactoring. If we want to follow the W3C parsing logic more closely we could tighten
                    // up the parser here.
                    break;
                }
            }*/
        }
    }
    return subtitles_good;
}

bool WebVTTSubtitleParser::getNextCueTimeStampInMs(DurationMs &firstCueTimeStamp) {

    bool timestamp_good = false;
    bool inHeader = true;
    for(TextScatterCursor::LineIterator line = m_timeMappingIter; line != m_cursor.end(); ++line) {
        if(inHeader && line->size() == 0) {
            inHeader = false;
        }
        if(!inHeader) {
            int64_t cueStart = line->find(X_TIMESTAMP_CUE_OPERATOR);
            if(cueStart >= 0) {
                const porting::string note("NOTE");
                int64_t noteStart = line->find(note);
                if(noteStart >= 0 && noteStart < cueStart) {
                    LOG_LOW("Found NOTE with (invalid) cue marker");
                } else {
                    LOG_LOW("Found timestamp operator");
                    StringScatterCursor localTimestamp(*line, cueStart);
                    timestamp_good = parseTimestamp(localTimestamp, firstCueTimeStamp);
                    if(timestamp_good) {
                        break;
                    }
                }
            }
        }
    }
    LOG_MESSAGE("getNextCueTimeStampInMs returns: " + porting::lexical_cast<porting::string>(timestamp_good));
    return timestamp_good;
}

} // namespace abr // LCOV_EXCL_LINE

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
