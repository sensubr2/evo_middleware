/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "Base64String.h"
#include "BitScatterCursor.h"

namespace abr {
    namespace {
        static const char c_tobase64[] = {
            'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q',
            'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h',
            'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y',
            'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'
        };
        static const char padding = '=';

        porting::map<char, unsigned char> reverseBase64Mapping() {
            porting::map<char, unsigned char> result;
            for (int i = 0; i < 64; ++i) {
                result[c_tobase64[i]] = static_cast<unsigned char>(i);
            }
            return result;
        }

        static const porting::map<char, unsigned char> frombase64 = reverseBase64Mapping();
    }

    void Base64Decoder::clearBuffer() {
        for (int i = 0; i < 4; ++i) {
            m_buffer[i] = 0xFFu;
        }
        m_bufferUsed = 0;
    }

    void Base64Decoder::convert() {
        if (m_buffer[3] == 0xFFu && m_buffer[2] == 0xFFu) {
            // last byte
            unsigned char v = static_cast<unsigned char>((m_buffer[0] << 2) | ((m_buffer[1] >> 4) & 0x3));
            m_destination.push_back(v);
        } else if (m_buffer[3] == 0xFFu) {
            // convert 3 entries to 2 values
            unsigned char v[2];
            v[0] = static_cast<unsigned char>((m_buffer[0] << 2) | ((m_buffer[1] >> 4) & 0x3));
            v[1] = static_cast<unsigned char>(((m_buffer[1] & 0xF) << 4) | ((m_buffer[2] >> 2) & 0xF));
            m_destination.push_back(v[0]);
            m_destination.push_back(v[1]);
        } else {
            // convert 4 entries to 3 values
            unsigned char v[3];
            v[0] = static_cast<unsigned char>((m_buffer[0] << 2) | ((m_buffer[1] >> 4) & 0x3));
            v[1] = static_cast<unsigned char>(((m_buffer[1] & 0xF) << 4) | ((m_buffer[2] >> 2) & 0xF));
            v[2] = static_cast<unsigned char>(((m_buffer[2] & 0x3) << 6) | (m_buffer[3] & 0x3F));
            m_destination.push_back(v[0]);
            m_destination.push_back(v[1]);
            m_destination.push_back(v[2]);
        }
    }

    void Base64Decoder::addData(const char* const str, size_t len) {
        if (!m_invalid && !m_finalized) {
            for (size_t j = 0; j < len; ++j) {
                if (str[j] == padding || str[j] == ' ' || str[j] == '\t' || str[j] == '\r' || str[j] == '\n') {
                    // ignore padding characters and whitespace
                } else {
                    porting::map<char, unsigned char>::const_iterator lookup = frombase64.find(str[j]);
                    if (lookup != frombase64.end()) {
                        m_buffer[m_bufferUsed++] = lookup->second;
                    } else {
                        m_buffer[m_bufferUsed++] = 0xFFu;
                        m_invalid = true;
                        break;
                    }
                }

                if (m_bufferUsed == 4) {
                    convert();
                    clearBuffer();
                }
            }
        }
    }

    void Base64Decoder::finalize() {
        if (!m_finalized) {
            m_finalized = true;

            if (!m_invalid && m_bufferUsed != 0) {
                convert();
                clearBuffer();
            }
        }
    }

    porting::vector<char> Base64Decoder::fromString(const porting::string& str) {
        porting::vector<char> result;
        Base64Decoder dec(result);
        dec.addData(str.c_str(), str.size());
        dec.finalize();
        return result;
    }

    void Base64Encoder::addData(ScatterCursor cursor) {
        if (!m_finalized) {
            if (cursor.getLength() > 0) {
                ScatterCursor sc;
                if (m_bufferUsed > 0) {
                    sc.addBuffer(m_buffer, m_bufferUsed);
                }
                sc.addBuffers(cursor, cursor.getRemainingBytes());
                sc.activate();

                m_str.reserve(static_cast<size_t>(m_str.size() + (sc.getLength() / 3) * 4));
                BitScatterCursor bitSC(sc);

                while (bitSC.getRemainingBytes() >= 3) {
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                }

                m_bufferUsed = static_cast<int>(bitSC.getRemainingBytes());
                for (int i = 0; i < m_bufferUsed; ++i) {
                    m_buffer[i] = BitCursorReader<8>(bitSC);
                }
            }
        }
    }
    void Base64Encoder::finalize(bool includePadding) {
        if (!m_finalized) {
            m_finalized = true;
            if (m_bufferUsed != 0) {
                ScatterCursor sc;
                sc.addBuffer(m_buffer, m_bufferUsed);
                m_str.reserve(static_cast<size_t>(m_str.size() + 4));

                BitScatterCursor bitSC(sc);

                if (bitSC.getRemainingBytes() == 2) {
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    if (includePadding) {
                        m_str.push_back(padding);
                    }
                } else if (bitSC.getRemainingBytes() == 1) {
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    m_str.push_back(c_tobase64[BitCursorReader<6>(bitSC)]);
                    if (includePadding) {
                        m_str.push_back(padding);
                        m_str.push_back(padding);
                    }
                }
            }
        }
    }

    porting::string Base64Encoder::fromSC(const ScatterCursor& cursor, bool includePadding) {
        porting::string strbase64;
        Base64Encoder enc(strbase64);
        enc.addData(cursor);
        enc.finalize(includePadding);
        return strbase64;
    }

    porting::string Base64Encoder::fromArray(const unsigned char* const bytes, const int length, bool includePadding) {
        return fromSC(ScatterCursor::makeCursor(bytes, length), includePadding);
    }

    porting::string Base64Encoder::fromArray(const char* const bytes, const int length, bool includePadding) {
        return fromSC(ScatterCursor::makeCursor(bytes, length), includePadding);
    }

    porting::string Base64Encoder::fromString(const char* const str, bool includePadding) {
        return fromSC(ScatterCursor::makeCursor(str, ((str != NULL) ? strlen(str) : 0)), includePadding);
    }

    porting::string Base64Encoder::fromString(const porting::string& str, bool includePadding) {
        return fromSC(ScatterCursor::makeCursor(str.data(), str.size()), includePadding);
    }

    porting::string Base64Encoder::fromVector(const porting::vector<unsigned char>& vec, bool includePadding) {
        return fromSC(ScatterCursor::makeCursor((!vec.empty() ? &vec[0] : NULL), vec.size()), includePadding);
    }

    porting::string Base64Encoder::fromVector(const porting::vector<char>& vec, bool includePadding) {
        return fromSC(ScatterCursor::makeCursor((!vec.empty() ? &vec[0] : NULL), vec.size()), includePadding);
    }

} // namespace abr // LCOV_EXCL_LINE
