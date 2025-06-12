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
#ifndef TEXTPARSER_H
#define TEXTPARSER_H

#include "AbrCommon.h"
#include "StringOverlay.h"
#include "Primitive.h"

namespace abr {

/**
 * Parse a text document stored in a vector and return the contents a single
 * line at a time.
 */
class TextParser {
public:
    /// The byte order mark in UTF-8 format
    static const porting::string UTF8_BOM;

    /// An enumeration declaring the encoding types supported (as specified by HLS).
    enum Encoding {
        /// The document is UTF8 encoded.
        ENCODING_UTF8,
        /// The document is US-ASCII encoded.
        ENCODING_US_ASCII
    };

    /**
     * Construct a new parser to parse a given document.
     * @param doc The document contents to parse.
     */
    TextParser(const porting::vector<char> &doc);

    /**
     * Return whether we have reached EOF for this document.
     * @return True if we are out of content.
     */
    bool eof() const;

    /**
     * Return a single line from the document, advancing the current position.
     * @return The next text line in the document.
     */
    StringOverlay readline();

    /**
     * Return the next (0-based) line number in the document.
     * @return The next line number in the document.
     */
    int getLineNo() const;

    /**
     * Return copy the contents of the underlying buffer.
     * @return A copy of the underlying buffer encapsulated in a string.
     */
    porting::string str() const;

    /**
     * Attempt to skip the parser ahead to the line that follows the given string.
     * Starts from end of document working backwards. Matches last matching line
     * in document if there are multiple lines which match.
     * @param line line to look for
     * @return true on success
     */
    bool skipPastLine(const char* line);

private:
    /// The contents of the document being read.
    const porting::vector<char> &m_doc;

    /// The encoding of the document being read.
    const Primitive<Encoding, ENCODING_UTF8> m_encoding;

    /// The character index into the document of the next character.
    Primitive<size_t>  m_nextChar;

    /// The current line number in the document.
    Primitive<int> m_lineNo;

    /**
     * Move the parser forward to the given character position
     * @return True if moved, false if not
     */
    bool moveForward(size_t newCharPosition);
};

} // namespace abr

#endif
