/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef DOCTYPESNIFFER_H
#define DOCTYPESNIFFER_H

#include "TextParser.h"
#include "PortableObjects.h"

namespace abr {
    /// Helper class to determine the type of a text document from its first line
    struct DocTypeSniffer {
        friend class DocTypeSnifferTest;
        /// Selection of known types
        enum DocType {
            UNKNOWN,
            XML,
            M3U8,
            WEBVTT
        };

        /**
         * Extracts first line from document and detects type
         * @param document Document to process
         * @returns DocType::UNKNOWN if HLS support is compiled out, otherwise returns type based on first line
         */
        static DocType sniffFirstLine(const porting::vector<char>& document) {
            DocType result = UNKNOWN;
            TextParser parser(document);
            if(!parser.eof()) {
                StringOverlay firstLine = parser.readline();
                if(!firstLine.empty()) {
                    switch(firstLine[0])
                    {
                    case '#':
                        // All M3U8 documents MUST start with #EXTM3U on the first line
                        // http://tools.ietf.org/html/draft-pantos-http-live-streaming-13#section-3.3.1
                        if(firstLine.str() == "#EXTM3U") {
                            result = M3U8;
                        }
                        break;
                    case '<':
                        // All xml documents start with the the beginning of an element or a comment
                        result = XML;
                        // maybe DASH MPD
                        // maybe SmoothStreaming
                        // create xml parser if you need to know more
                        break;
                    case 'W':
                        // WebVTT file header consists of:
                        // 1. An optional U+FEFF BYTE ORDER MARK (BOM) character.
                        // 2. The string "WEBVTT".
                        // 3. Optionally, either a U+0020 SPACE character or a U+0009 CHARACTER TABULATION (tab) character followed by any number of characters that are not U+000A LINE FEED (LF) or U+000D CARRIAGE RETURN (CR) characters.
                        // 4. Exactly one WebVTT line terminators to terminate the line with the file magic and separate it from the rest of the body.
                        // From http://dev.w3.org/html5/webvtt/#webvtt-file-structure
                        if(firstLine.str().find("WEBVTT") == 0) {
                            if(firstLine.size() > 6 && firstLine[6] != ' ' && firstLine[6] != '\t') {
                                result = UNKNOWN;
                            } else {
                                result = WEBVTT;
                            }
                        }
                        break;
                    default:
                        // unknown
                        break;
                    }
                }
            }
            return result;
        }
    };
};

#endif // DOCTYPESNIFFER_H
