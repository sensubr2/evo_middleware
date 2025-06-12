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

#include "TextParser.h"

namespace abr {

const porting::string TextParser::UTF8_BOM = "\xEF\xBB\xBF";

TextParser::TextParser(const porting::vector<char> &doc) : m_doc(doc) {
}

bool TextParser::eof() const {
    return m_nextChar >= m_doc.size();
}

bool TextParser::moveForward(size_t newCharPosition) {
    bool moved = false;

    if (newCharPosition > m_nextChar) {
        while (m_nextChar < newCharPosition) {
            if (m_doc[m_nextChar] == '\n') {
                ++m_lineNo;
            }
            ++m_nextChar;
        }
        moved = true;
    }
    return moved;
}

bool TextParser::skipPastLine(const char* line) {
    const size_t targetLen = strlen(line);
    const size_t docSize = m_doc.size();
    bool skipped = false;
    size_t currentChar = (docSize - 1);
    size_t lineEndChar;
    size_t lineLen;

    // Work backwards through the document looking for a match
    while (currentChar > m_nextChar) {
        lineEndChar = currentChar;
        lineLen = 0;

        // Go back to the start of the current line
        while (currentChar > m_nextChar) {
            if (m_doc[currentChar - 1] == '\n') {
                break;
            } else {
                if (m_doc[currentChar - 1] != '\r') {
                    ++lineLen;
                }
            }
            --currentChar;
        }

        // Check if the current line matches and skip if so
        if ((lineLen == targetLen) &&
            (strncmp(&m_doc[currentChar], line, targetLen) == 0)) {
            skipped = moveForward(lineEndChar + 1);
            break;
        }

        // Move on to next line
        if (currentChar > 0) {
            --currentChar;
        }
    }
    return skipped;
}

StringOverlay TextParser::readline() {

    //
    // Find the end position, either end of document, new line or carriage return.
    // Accounts for UTF-8 encoding where file starts with a BOM.
    /// @todo check for any more special processing for UTF-8 content
    //

    // The UTF-8 format permits the use of a byte order mark at the start of the document
    // advance the character index past the UTF8 Byte Order Mark if it exists in UTF-8 format documents
    if ((m_lineNo == 0) && (m_encoding == ENCODING_UTF8)) {
        if ((m_doc.size() >= m_nextChar + UTF8_BOM.size()) && (!strncmp(&(m_doc[m_nextChar]), UTF8_BOM.c_str(), UTF8_BOM.size())) ) {
            // UTF-8 BOM matched the first three characters
            m_nextChar += UTF8_BOM.size();
        }
    }

    const size_t lineStart = m_nextChar;

    while (m_nextChar < m_doc.size() && m_doc[m_nextChar] != '\r' && m_doc[m_nextChar] != '\n' && m_doc[m_nextChar] != 0) {
        ++m_nextChar;
    }

    //
    // Reserve and copy the line contents.
    //
    StringOverlay outputStr(&m_doc[0] + lineStart, m_nextChar - lineStart);

    //
    // Discard any new line/carriage return characters, up to one lines worth.
    //
    bool carriageReturnDiscarded = false;
    bool newLineDiscarded = false;
    while (
        // Check we haven't read the entire document.
        m_nextChar < m_doc.size() &&
        // Check we haven't encountered a carriage return or we can discard it.
        ((m_doc[m_nextChar] == '\r' && !carriageReturnDiscarded && !newLineDiscarded) ||
        // Check we haven't encountered a new line or we can discard it.
         (m_doc[m_nextChar] == '\n' && !newLineDiscarded) ||
        // Check if the next character is a null character and discard this.
         (m_doc[m_nextChar] == 0))) {
        // If this is a carriage return then mark it as discarded.
        carriageReturnDiscarded |= m_doc[m_nextChar] == '\r';
        // If this is a new line then mark it as discarded.
        newLineDiscarded |= m_doc[m_nextChar] == '\n';
        ++m_nextChar;
    }

    // Increment the line counter.
    ++m_lineNo;

    return outputStr;
}

int TextParser::getLineNo() const {
    return m_lineNo;
}

porting::string TextParser::str() const {
    return porting::string(m_doc.begin(), m_doc.end());
}

} // namespace abr // LCOV_EXCL_LINE
