/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "TextFileDetector.h"

namespace abr {

    void TextFileDetector::buffer4Bytes::addByte(unsigned char ch) {
        if (bufferLen < BUFFER_SIZE) {
            buffer[bufferLen] = ch;
            ++bufferLen;
        }
    }

    void TextFileDetector::buffer4Bytes::removeBytesAtStart(int len) {
        if (len < bufferLen) {
            int toCopy = bufferLen - len;
            memmove(buffer, buffer + len, toCopy);
            bufferLen = toCopy;
        } else {
            bufferLen = 0;
        }
    }

    unsigned char TextFileDetector::buffer4Bytes::takeByte() {
        unsigned char result = 0;
        if (bufferLen != 0) {
            result = buffer[0];
            removeBytesAtStart(1);
        }
        return result;
    }

    bool TextFileDetector::buffer4Bytes::matchPattern(unsigned char byte1, unsigned char byte2) const {
        bool match = false;
        if (bufferLen >= 2) {
            match = (buffer[0] == byte1) && (buffer[1] == byte2);
        }
        return match;
    }
    bool TextFileDetector::buffer4Bytes::matchPattern(unsigned char byte1, unsigned char byte2, unsigned char byte3) const {
        bool match = false;
        if (bufferLen >= 3) {
            match = (buffer[0] == byte1) && (buffer[1] == byte2) && (buffer[2] == byte3);
        }
        return match;
    }
    bool TextFileDetector::buffer4Bytes::matchPattern(unsigned char byte1, unsigned char byte2, unsigned char byte3, unsigned char byte4) const {
        bool match = false;
        if (bufferLen >= 4) {
            match = (buffer[0] == byte1) && (buffer[1] == byte2) && (buffer[2] == byte3) && (buffer[3] == byte4);
        }
        return match;
    }

    TextFileDetector::utf8State::utf8State()
        : code_length(0)
        , str_length(0)
    {}

    void TextFileDetector::utf8State::reset() {
        code_length = 0;
        str_length = 0;
    }

    void TextFileDetector::utf8State::addByte(unsigned char ch) {
        if (str_length < 4) {
            str_data[str_length] = ch;
            ++str_length;
        }
    }

    bool TextFileDetector::utf8State::isValidChar() {
        bool isValid = false;
        if (code_length >= 2 && code_length <= 4) {
            if (str_length == code_length) {
                isValid = true;
                for (int i = 1; i < str_length; ++i) {
                    if ((str_data[i] & 0xC0) != 0x80) {
                        isValid = false;
                        break;
                    }
                }
            }
        }
        return isValid;
    }

    uint32_t TextFileDetector::utf8State::getUnichar() {
        uint32_t ch = 0;
        switch (str_length) {
        case 2:
            /* 2 bytes sequence: U+0080..U+07FF */
            ch = ((str_data[0] & 0x1f) << 6) + (str_data[1] & 0x3f);
            break;
        case 3:
            /* 3 bytes sequence: U+0800..U+FFFF */
            ch = ((str_data[0] & 0x0f) << 12) + ((str_data[1] & 0x3f) << 6) + (str_data[2] & 0x3f);
            break;
        case 4:
            /* 4 bytes sequence: U+10000..U+10FFFF */
            ch = ((str_data[0] & 0x07) << 18) + ((str_data[1] & 0x3f) << 12) +
                ((str_data[2] & 0x3f) << 6) + (str_data[3] & 0x3f);
            break;
        }
        return ch;
    }

    const char * TextFileDetector::checkForBom(const char * const start, const char * const end) {
        bool detectedBom = false;
        const char *pos = start;
        while (!m_initialBuffer.lengthIsAtLeast(4) && pos != end) {
            m_initialBuffer.addByte(*pos);
            ++pos;
        }
        if (!detectedBom && m_initialBuffer.lengthIsAtLeast(3)) {
            if (m_initialBuffer.matchPattern(0xEF, 0xBB, 0xBF)) {
                m_currentState = UTF8;
                m_initialBuffer.removeBytesAtStart(3);
                LOG_LOW("Found UTF8 BOM");
                m_position += 3;
                detectedBom = true;
            }
        }
        if (!detectedBom && m_initialBuffer.lengthIsAtLeast(4)) {
            if (m_initialBuffer.matchPattern(0x00, 0x00, 0xFE, 0xFF)) {
                m_currentState = UTF32_BE;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found UTF32-BE BOM");
                m_position += 4;
                detectedBom = true;
            } else if (m_initialBuffer.matchPattern(0xFF, 0xFE, 0x00, 0x00)) {
                m_currentState = UTF32_LE;
                m_initialBuffer.removeBytesAtStart(4);
                m_position += 4;
                LOG_LOW("Found UTF32-LE BOM");
                detectedBom = true;
            } else if (m_initialBuffer.matchPattern(0xFE, 0xFF)) {
                m_currentState = UTF16_BE;
                m_initialBuffer.removeBytesAtStart(2);
                LOG_LOW("Found UTF16-BE BOM");
                m_position += 2;
                detectedBom = true;
            } else if (m_initialBuffer.matchPattern(0xFF, 0xFE)) {
                m_currentState = UTF16_LE;
                m_initialBuffer.removeBytesAtStart(2);
                LOG_LOW("Found UTF16-LE BOM");
                m_position += 2;
                detectedBom = true;
            } else {
                m_currentState = UNKNOWN_NO_BOM;
                detectedBom = true;
            }
        }
        return pos;
    }

    const char * TextFileDetector::detectKnownContentWithoutBom(const char * const start, const char * const end) {
        const char *pos = start;
        while (!m_initialBuffer.lengthIsAtLeast(4) && pos != end) {
            m_initialBuffer.addByte(*pos);
            ++pos;
        }
        if (m_initialBuffer.lengthIsAtLeast(4)) {
            // Start of <?xml
            if (m_initialBuffer.matchPattern(0x00, 0x00, 0x00, '<')) {
                m_currentState = UTF32_BE;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found start of UTF32-BE xml header");
                m_position += 4;
            } else if (m_initialBuffer.matchPattern('<', 0x00, 0x00, 0x00)) {
                m_currentState = UTF32_LE;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found start of UTF32-LE xml header");
                m_position += 4;
            } else if (m_initialBuffer.matchPattern(0x00, '<', 0x00, '?')) {
                m_currentState = UTF16_BE;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found start of UTF16-BE xml header");
                m_position += 4;
            } else if (m_initialBuffer.matchPattern('<', 0x00, '?', 0x00)) {
                m_currentState = UTF16_LE;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found start of UTF16-LE xml header");
            } else if (m_initialBuffer.matchPattern('<', '?', 'x', 'm')) {
                m_currentState = UTF8;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found start of UTF8 xml header");
                m_position += 4;
            } // Start of #EXTM3U - must be in UTF-8 as HLS doesn't support anything else
            else if (m_initialBuffer.matchPattern('#', 'E', 'X', 'T')) {
                m_currentState = UTF8;
                m_initialBuffer.removeBytesAtStart(4);
                LOG_LOW("Found start of UTF8 m3u8 header");
                m_position += 4;
            } // No BOM, no recognised text
            else {
                m_currentState = UNKNOWN;
                LOG_LOW("Unable to find BOM or well-known header, assuming UTF8 content");
            }
        }
        return pos;
    }

    unsigned char TextFileDetector::getNextUtf8Byte(const char * &pos) {
        char next = 0;
        if (!m_initialBuffer.empty()) {
            next = m_initialBuffer.takeByte();
        } else {
            next = *pos;
            ++pos;
        }
        return static_cast<unsigned char>(next);
    }

    void TextFileDetector::validateUtf8(const char * const start, const char * const end) {
        const char *pos = start;
        while (pos != end) {
            unsigned char byte = getNextUtf8Byte(pos);
            ++m_position;
            switch (m_utf8State.code_length) {
            default:
                m_currentState = BINARY;
                break;
            case 0:
            {
                if (byte == 0x00) { // No embedded nulls
                    m_currentState = BINARY;
                    LOG_LOW("Found NUL in UTF8 at byte " + porting::lexical_cast<porting::string>(m_position - 1));
                    return;
                }
                if (byte <= 0x7F) {
                    // 1-byte sequence (ASCII)
                } else {
                    if (0xC2 <= byte && byte <= 0xDF) {
                        m_utf8State.code_length = 2;
                        m_utf8State.addByte(byte);
                    } else if (0xE0 <= byte && byte <= 0xEF) {
                        m_utf8State.code_length = 3;
                        m_utf8State.addByte(byte);
                    } else if (0xF0 <= byte && byte <= 0xF4) {
                        m_utf8State.code_length = 4;
                        m_utf8State.addByte(byte);
                    } else {
                        // invalid UTF8
                        m_currentState = BINARY;
                        break;
                    }
                }
            }
            break;
            case 2:
                m_utf8State.addByte(byte);
                if (!m_utf8State.isValidChar()) {
                    m_currentState = BINARY;
                    break;
                }
                m_utf8State.reset();
                break;
            case 3:
                m_utf8State.addByte(byte);
                if (m_utf8State.str_length == 3) {
                    if (!m_utf8State.isValidChar()) {
                        m_currentState = BINARY;
                        break;
                    }
                    uint32_t ch = m_utf8State.getUnichar();
                    /* 3 bytes sequence: U+0800..U+FFFF */
                    if (ch < 0x0800) {
                        m_currentState = BINARY;
                        break;
                    }
                    /* surrogates (U+D800-U+DFFF) are invalid in UTF-8:
                    test if (0xD800 <= ch && ch <= 0xDFFF) */
                    if ((ch >> 11) == 0x1B) {
                        m_currentState = BINARY;
                        break;
                    }
                    m_utf8State.reset();
                }
                break;
            case 4:
                m_utf8State.addByte(byte);
                if (m_utf8State.str_length == 4) {
                    if (!m_utf8State.isValidChar()) {
                        m_currentState = BINARY;
                        break;
                    }
                    uint32_t ch = m_utf8State.getUnichar();
                    /* 4 bytes sequence: U+10000..U+10FFFF */
                    if (ch < 0x10000 || (0x10FFFF < ch)) {
                        m_currentState = BINARY;
                        break;
                    }
                    m_utf8State.reset();
                }
                break;
            }
            if (m_currentState == BINARY) {
                LOG_LOW("Found invalid character in UTF8 at byte " + porting::lexical_cast<porting::string>(m_position - 1));
                break;
            }
        }
    }

    bool TextFileDetector::isValidUtf16(const unsigned char * const buffer, int offset) {
        // No embedded nulls
        if ((buffer[0] == 0x00) && (buffer[1] == 0x00)) {
            LOG_LOW("Found NUL character in UTF16 at byte " + porting::lexical_cast<porting::string>(offset));
            return false;
        }
        return true;
    }

    void TextFileDetector::validateUtf16(const char * const start, const char * const end) {
        const char *pos = start;
        while (!m_initialBuffer.empty() && pos != end) {
            while (!m_initialBuffer.lengthIsAtLeast(2) && pos != end) {
                m_initialBuffer.addByte(*pos);
                ++pos;
            }
            if (m_initialBuffer.lengthIsAtLeast(2)) {
                if (!isValidUtf16(m_initialBuffer.buffer, m_position)) {
                    m_currentState = BINARY;
                    return;
                }
                m_initialBuffer.removeBytesAtStart(2);
                m_position += 2;
            }
        }
        if (m_initialBuffer.empty()) {
            const char *nextPos = pos + 2;
            while (nextPos <= end) {
                if (!isValidUtf16(reinterpret_cast<const unsigned char* const>(pos), m_position)) {
                    m_currentState = BINARY;
                    return;
                }
                pos = nextPos;
                nextPos += 2;
                m_position += 2;
            }
        }
        while (!m_initialBuffer.lengthIsAtLeast(2) && pos != end) {
            m_initialBuffer.addByte(*pos);
            ++pos;
        }
    }

    bool TextFileDetector::isValidUtf32_LE(const unsigned char * const buffer, int offset) {
        // No embedded nulls
        if ((buffer[0] == 0x00) && (buffer[1] == 0x00)
            && (buffer[2] == 0x00) && (buffer[3] == 0x00)) {
            LOG_LOW("Found NUL character in UTF32 at byte " + porting::lexical_cast<porting::string>(offset));
            return false;
        } // All valid UTF-32 LE will have the last byte clear, only 21-bits used by unicode
        else if ((buffer[2] > 0x10) || (buffer[3] != 0x00)) {
            LOG_LOW("Found invalid character in UTF32 at byte " + porting::lexical_cast<porting::string>(offset));
            return false;
        }
        return true;
    }

    bool TextFileDetector::isValidUtf32_BE(const unsigned char * const buffer, int offset) {
        // No embedded nulls
        if ((buffer[0] == 0x00) && (buffer[1] == 0x00)
            && (buffer[2] == 0x00) && (buffer[3] == 0x00)) {
            LOG_LOW("Found NUL character in UTF32 at byte " + porting::lexical_cast<porting::string>(offset));
            return false;
        } // All valid UTF-32 BE will have the first byte clear, only 21-bits used by unicode
        else if ((buffer[0] != 0x00) || (buffer[1] > 0x10)) {
            LOG_LOW("Found invalid character in UTF32 at byte " + porting::lexical_cast<porting::string>(offset));
            return false;
        }
        return true;
    }

    bool TextFileDetector::isValidUtf32(const unsigned char * const buffer, int offset) const {
        bool isValid = false;
        switch (m_currentState) {
        case UTF32_BE:
            isValid = isValidUtf32_BE(buffer, offset);
            break;
        case UTF32_LE:
            isValid = isValidUtf32_LE(buffer, offset);
            break;
        default:
            isValid = false;
            break;
        }
        return isValid;
    }

    void TextFileDetector::validateUtf32(const char * const start, const char * const end) {
        const char *pos = start;
        if (!m_initialBuffer.empty()) {
            while (!m_initialBuffer.lengthIsAtLeast(4) && pos != end) {
                m_initialBuffer.addByte(*pos);
                ++pos;
            }
            if (m_initialBuffer.lengthIsAtLeast(4)) {
                if (!isValidUtf32(m_initialBuffer.buffer, m_position)) {
                    m_currentState = BINARY;
                    return;
                }
                m_initialBuffer.removeBytesAtStart(4);
                m_position += 4;
            }
        }
        if (m_initialBuffer.empty()) {
            const char *nextPos = pos + 4;
            while (nextPos <= end) {
                if (!isValidUtf32(reinterpret_cast<const unsigned char* const>(pos), m_position)) {
                    m_currentState = BINARY;
                    return;
                }
                pos = nextPos;
                nextPos += 4;
                m_position += 4;
            }
        }
        while (!m_initialBuffer.lengthIsAtLeast(4) && pos != end) {
            m_initialBuffer.addByte(*pos);
            ++pos;
        }
    }

    bool TextFileDetector::addData(const char * const start, const char * const end) {
        const char *pos = start;
        // First, check if there is a Byte-Order Mark
        if (m_currentState == UNKNOWN_LOOKING_FOR_BOM) {
            pos = checkForBom(start, end);
        }
        // If we have seen enough data to decide on BOM presence, continue parsing
        if (m_currentState != UNKNOWN_LOOKING_FOR_BOM && (!m_initialBuffer.empty() || pos != end)) {
            // Look for well-known starting characters
            if (m_currentState == UNKNOWN_NO_BOM) {
                pos = detectKnownContentWithoutBom(pos, end);
            }
            // Once we have decided on starting content, continue by looking for errors or false-positives:
            // * Finding an embedded null character (zero for 1-byte in UTF8, 2-bytes in UTF16 or 4 bytes in UTF-32)
            // * Finding an illegal or invalid character in the given unicode encoding
            // Will decide content is BINARY and stop processing
            // Most binary content will fail the initial checks and skip all this processing
            // HLS requires playlists with invalid UTF8 characters to be ignored
            switch (m_currentState) {
            case UNKNOWN_LOOKING_FOR_BOM: // handled by checkForBom
            case UNKNOWN_NO_BOM:          // handled by detectKnownContentWithoutBom
            case BINARY:                  // will stop processing now
            default:
                break;
            case UNKNOWN:
            case UTF8:
                validateUtf8(pos, end);
                break;
            case UTF16_BE:
            case UTF16_LE:
                validateUtf16(pos, end);
                break;
            case UTF32_BE:
            case UTF32_LE:
                validateUtf32(pos, end);
                break;
            }
        }
        return isBinary();
    }

    bool TextFileDetector::endOfData() {
        switch (m_currentState) {
        case BINARY:
            break;
        case UNKNOWN_LOOKING_FOR_BOM:
        case UNKNOWN_NO_BOM:
            LOG_LOW("Reached end before finding BOM or known content");
            m_currentState = BINARY;
            break;
        case UNKNOWN:
        case UTF8:
            if (!m_initialBuffer.empty()) {
                m_currentState = BINARY;
                LOG_LOW("Reached end with incomplete character, have " + porting::lexical_cast<porting::string>(m_initialBuffer.bufferLen) + " remaining bytes");
            } else if(m_utf8State.code_length != 0 || m_utf8State.str_length != 0) {
                m_currentState = BINARY;
                LOG_LOW("Reached end with incomplete character, have " + porting::lexical_cast<porting::string>(m_utf8State.str_length) + " remaining bytes");
            } else {
                // valid utf-8
            }
            break;
        case UTF16_BE:
        case UTF16_LE:
        case UTF32_BE:
        case UTF32_LE:
            if (!m_initialBuffer.empty()) {
                m_currentState = BINARY;
                LOG_LOW("Reached end with incomplete character, have " + porting::lexical_cast<porting::string>(m_initialBuffer.bufferLen) + " remaining bytes");
            }
            break;
        }
        return isBinary();
    }

} // namespace abr
