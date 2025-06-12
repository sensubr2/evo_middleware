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
#ifndef PATDECODINGPROFILE_H
#define PATDECODINGPROFILE_H

#include "Pat.h"

namespace legacy_iso13818_1 {

namespace pat {

/**
 * A profile for decoding a PAT.
 */
struct PatDecodingProfile {

    /**
     * A catch-all for pre-decoding most fields.
     * No pre-processing is done by default.
     * EVType is the structure index.
     * Parser is the parser type being used.
     * S is the type of the structure the index belongs to.
     * @return Always return true -- do not abort parsing.
     */
    template<typename EVType, typename Parser, typename S>
    bool preDecode(const EVType, Parser &, S &) {
        // Continue parsing.
        return true;
    } 

    /**
     * A catch-all for post-decoding most fields.
     * No post-processing is done by default.
     * EVType is the structure index.
     * Parser is the parser type being used.
     * S is the type of the structure the index belongs to.
     * @return Always return true -- do not abort parsing.
     */
    template<typename EVType, typename Parser, typename S>
    bool postDecode(const EVType evType, Parser &, S &) {
        // Continue parsing.
        return true;
    }

    /**
     * A catch-all for post-decoding vector entry fields.
     * No post-processing is done by default.
     * EVType is the structure index.
     * Parser is the parser type being used.
     * S is the type of the structure the index belongs to.
     * @return Always return true -- do not abort parsing.
     */
    template<typename EVType, typename Parser, typename S>
    bool postVectorEntryDecode(const EVType evType, Parser &, S &) {
        // Continue parsing.
        return true;
    }

    /**
     * A post-decode policy for PAT section length.
     * Upon decoding, size the program entries to be the correct size to
     * satisfy the section length.
     * @param IntType Structure index.
     * @param parser The parser being used.
     * @param s The PAT structure the index belongs to.
     * @return Returns true if the section length is valid.
     */
    template<typename Parser>
    bool postDecode(const IntType<SECTION_LENGTH>, Parser &parser, pat::Type &s) {
        enum {
            // The number of bytes in the structure that dont comprise program data.
            NUM_BYTES_MINUS_PROGRAM_DATA  = 9,
            // The number of bytes per program data entry.
            NUM_BYTES_PER_PROGRAM_ENTRY = 4
        };

        // Retrieve the section length field value.
        size_t sectionLength = s.get<SECTION_LENGTH>().m_data.m_value;

        // Is there enough data, does the structure fit the section length?
        const bool ok =
            // There must be at least one PROGRAM_ENTRY entry.
            (sectionLength > NUM_BYTES_MINUS_PROGRAM_DATA) &&
            // The remaining section data must fit the PROGRAM_ENTRY size.
            ((sectionLength - NUM_BYTES_MINUS_PROGRAM_DATA) % NUM_BYTES_PER_PROGRAM_ENTRY == 0);

        if (ok) {
            // Size the program entries vector to fill the remainder of the section.
            s.get<PROGRAM_ENTRIES>().m_data.resize((sectionLength - NUM_BYTES_MINUS_PROGRAM_DATA) / NUM_BYTES_PER_PROGRAM_ENTRY);
        }

        return ok;
    }
};

} // namespace pat

} // namespace iso13818_1

#endif
