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
#ifndef ID3_TAG_PARSER_H
#define ID3_TAG_PARSER_H

#include "AbrCommon.h"
#include "PCR.h"
#include "Primitive.h"

namespace legacy_abr { namespace id3 {
    
    /// @returns true if buffer starts with the "ID3" marker
    bool hasID3Tag(const char* buffer, size_t len);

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
     *
     * @note Parser assumes bitstream functions will work at start of circular buffer, 
     * wrap point handling is not implemented in bitstream functions and large ID3 headers will break or crash parser
     */
    class ID3v2Parser
    {
        legacy_iso13818_1::PCR m_pts;
        Primitive<unsigned long> m_endOfID3DataOffset;
    public:
        /**
         * Checks start of buffer for ID3 header and extracts PTS information from frames
         * @param buffer Circular buffer entry containing ID3 data
         * @returns true if buffer had a valid ID3 header and every frame was valid
         */
        bool parse(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY& buffer);

        /// @returns PTS value extracted during parse call from Apple specific ID3 frame
        legacy_iso13818_1::PCR getPTS() const {
            return  m_pts;
        }
        
        /// @returns offset from start of buffer to point after the ID3 data
        unsigned long getOffset() const { 
            return m_endOfID3DataOffset;
        }
    };
}
}

#endif // ID3_TAG_PARSER_H
