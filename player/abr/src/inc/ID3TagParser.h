/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ID3_TAG_PARSER_H
#define ID3_TAG_PARSER_H

#include "AbrCommon.h"
#include "PCR.h"
#include "Primitive.h"
#include "ScatterCursor.h"

namespace abr { namespace id3 {
    
    /**
     * Parser for files starting with ID3v2 headers following http://id3.org/id3v2.4.0-structure
     *
     * Overall tag structure:
     *  +-----------------------------+
     *  |      Header (10 bytes)      |
     *  +-----------------------------+
     *  |       Extended Header       |
     *  | (variable length, OPTIONAL) |
     *  +-----------------------------+
     *  |   Frames (variable length)  |
     *  +-----------------------------+
     *  |           Padding           |
     *  | (variable length, OPTIONAL) |
     *  +-----------------------------+
     *  | Footer (10 bytes, OPTIONAL) |
     *  +-----------------------------+
     */
    class ID3v2Parser
    {
        iso13818_1::PCR m_pts;
        Primitive<unsigned long> m_endOfID3DataOffset;
    public:
        /**
         * Checks start of buffer for ID3 header and extracts PTS information from frames
         * @param buffer Buffer containing ID3 data
         * @returns true if buffer had a valid ID3 header and every frame was valid
         */
        bool parse(const ScatterCursor& buffer);

        /// @returns PTS value extracted during parse call from Apple specific ID3 frame
        iso13818_1::PCR getPTS() const {
            return  m_pts;
        }
        
        /// @returns offset from start of buffer to point after the ID3 data
        unsigned long getOffset() const { 
            return m_endOfID3DataOffset;
        }
        
        /**
         * @param buffer Buffer entry containing possible ID3 data
         * @returns true if buffer starts with the "ID3" marker
         */
        static bool hasID3Tag(const ScatterCursor& buffer);
    };
}
}

#endif // ID3_TAG_PARSER_H
