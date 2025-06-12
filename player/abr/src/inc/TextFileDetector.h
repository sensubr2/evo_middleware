/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef TEXTFILEDETECTOR_H
#define TEXTFILEDETECTOR_H

#include "AbrCommon.h"

namespace abr {
    /**
     * Incremental text file validator
     * Detects Unicode Byte-Order Marks and XML and M3U8 declarations, defaults to UTF8 if nothing else detected
     * Continues to validate character encoding, looking for invalid characters or embedded nulls
     * Stops further processing if binary data is detected
     */
    class TextFileDetector
    {
        // State for state-machine
        enum {
            UNKNOWN_LOOKING_FOR_BOM,
            UNKNOWN_NO_BOM,
            UNKNOWN,
            UTF32_BE,
            UTF32_LE,
            UTF16_BE,
            UTF16_LE,
            UTF8,
            BINARY
        } m_currentState;

        /**
         * Several steps require 4 bytes of data
         * Temporary buffer used to buffer data between calls
         */
        struct buffer4Bytes {
            static const int BUFFER_SIZE = 4;
            unsigned char buffer[BUFFER_SIZE];
            int bufferLen;

            buffer4Bytes() : bufferLen(0) {}
            void reset() { bufferLen = 0; }
            bool empty() const { return bufferLen == 0; }
            bool lengthIsAtLeast(int len) const { return bufferLen >= len; }

            void addByte(unsigned char ch);
            void removeBytesAtStart(int len);
            unsigned char takeByte();

            bool matchPattern(unsigned char byte1, unsigned char byte2) const;
            bool matchPattern(unsigned char byte1, unsigned char byte2, unsigned char byte3) const;
            bool matchPattern(unsigned char byte1, unsigned char byte2, unsigned char byte3, unsigned char byte4) const;
        } m_initialBuffer;

        /**
         * Specialised buffer for UTF8 decoding and validation
         */
        struct utf8State {
            int code_length;
            unsigned char str_data[4];
            int str_length;

            utf8State();

            void reset();

            void addByte(unsigned char ch);
            /**
             * @returns false if any of the continuation bytes have the wrong format
             */
            bool isValidChar();
            /**
             * @returns the unicode character formed from multiple UTF8 bytes, or 0 if invalid state
             */
            uint32_t getUnichar();
        } m_utf8State;

        /**
         * Byte position within processed data for error reporting
         */
        int m_position;

        const char * checkForBom(const char * const start, const char * const end);

        const char * detectKnownContentWithoutBom(const char * const start, const char * const end);

        unsigned char getNextUtf8Byte(const char * &pos);
        void validateUtf8(const char * const start, const char * const end);

        static bool isValidUtf16(const unsigned char * const buffer, int offset);
        void validateUtf16(const char * const start, const char * const end);

        static bool isValidUtf32_LE(const unsigned char * const buffer, int offset);
        static bool isValidUtf32_BE(const unsigned char * const buffer, int offset);
        bool isValidUtf32(const unsigned char * const buffer, int offset) const;
        void validateUtf32(const char * const start, const char * const end);

    public:
        /**
         * Constructor - default state
         */
        TextFileDetector()
            : m_currentState(UNKNOWN_LOOKING_FOR_BOM)
            , m_position(0)
        {}
        /**
         * Destructor
         */
        ~TextFileDetector() {}

        /**
         * Reset state to default
         */
        void reset() {
            m_currentState = UNKNOWN_LOOKING_FOR_BOM;
            m_position = 0;
            m_initialBuffer.reset();
            m_utf8State.reset();
        }
        /**
         * @returns true if the encoding has not yet been determined
         */
        bool isUnknown() const {
            return (m_currentState == UNKNOWN) || (m_currentState == UNKNOWN_NO_BOM) || (m_currentState == UNKNOWN_LOOKING_FOR_BOM);
        }
        /**
         * @returns true if the encoding is currently thought to not be Binary
         */
        bool isText() const {
            return !isUnknown() && !isBinary();
        }
        /**
         * @returns true if the encoding is currently thought to be UTF8
         */
        bool isText_UTF8() const {
            return m_currentState == UTF8;
        }
        /**
         * @returns true if the encoding is currently thought to be UTF16 (BE or LE)
         */
        bool isText_UTF16() const {
            return (m_currentState == UTF16_BE) || (m_currentState == UTF16_LE);
        }
        /**
         * @returns true if the encoding is currently thought to be UTF16-LE (little-endian)
         */
        bool isText_UTF16_LE() const {
            return (m_currentState == UTF16_LE);
        }
        /**
         * @returns true if the encoding is currently thought to be UTF16-BE (big-endian)
         */
        bool isText_UTF16_BE() const {
            return (m_currentState == UTF16_BE);
        }
        /**
         * @returns true if the encoding is currently thought to be UTF32 (BE or LE)
         */
        bool isText_UTF32() const {
            return (m_currentState == UTF32_BE) || (m_currentState == UTF32_LE);
        }
        /**
         * @returns true if the encoding is currently thought to be UTF32-LE (little-endian)
         */
        bool isText_UTF32_LE() const {
            return (m_currentState == UTF32_LE);
        }
        /**
         * @returns true if the encoding is currently thought to be UTF32-BE (big-endian)
         */
        bool isText_UTF32_BE() const {
            return (m_currentState == UTF32_BE);
        }
        /**
         * @returns true if the encoding is Binary (no more parsing will be performed until reset)
         */
        bool isBinary() const {
            return (m_currentState == BINARY);
        }
        /**
         * Analyzes data to decide if it is Binary or some kind of Unicode text
         * Works incrementally, provide as many bytes as you currently have,
         * then call again when more data is available.
         * @param start Pointer to start of some possible text data
         * @param end Pointer to one past the last character of some possible text data
         * @returns true if the encoding is Binary
         */
        bool addData(const char * const start, const char * const end);
        /**
         * Checks for trailing bytes or partial characters at the end of content
         * @returns true if the encoding is Binary
         */
        bool endOfData();
    };
} // namespace abr

#endif // TEXTFILEDETECTOR_H
