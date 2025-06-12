/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BASE64_STRING_H
#define BASE64_STRING_H

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "ScatterCursor.h"

namespace abr {

    
    class Base64Decoder
    {
        porting::vector<char>& m_destination;
        unsigned char m_buffer[4];
        int m_bufferUsed;
        bool m_finalized;
        bool m_invalid;

        void clearBuffer();
        void convert();
    public:
        Base64Decoder(porting::vector<char>& outputBuffer)
            : m_destination(outputBuffer)
            , m_bufferUsed(0)
            , m_finalized(false)
            , m_invalid(false)
        {
            clearBuffer();
        }
        void addData(const char* const str, size_t len);

        void finalize();

        static porting::vector<char> fromString(const porting::string& str);
    };

    class Base64Encoder
    {
        porting::string& m_str;
        unsigned char m_buffer[2];
        int m_bufferUsed;
        bool m_finalized;
    public:
        /**
         * Constructor for incremental encoding of data into a string
         * @param outputStr String to write base64 encoded characters to
         * @returns base64-encoded string
         */
        Base64Encoder(porting::string& outputStr)
            : m_str(outputStr)
            , m_bufferUsed(0)
            , m_finalized(false)
        {}
        /**
         * Adds base64-encoded version of the data within the ScatterCursor to the output string
         * Buffers data if there is not a multiple of 3 bytes available
         * @param cursor Input data
         * @note has no effect after finalize has been called
         */
        void addData(ScatterCursor cursor);
        /**
         * Finishes the base64-encoded string, flushing any buffered data and adding padding if necessary
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         */
        void finalize(bool includePadding);

        static porting::string fromSC(const ScatterCursor& cursor, bool includePadding = true);

        /**
         * Converts the byte array [bytes, bytes + length) to a base64-encoded string
         * @param bytes Array of bytes to convert to base64 characters
         * @param length Length of array pointed to by bytes
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         * @returns base64-encoded string
         */
        static porting::string fromArray(const unsigned char* const bytes, const int length, bool includePadding = true);

        /**
         * Converts the byte array [bytes, bytes + length) to a base64-encoded string
         * @param bytes Array of bytes to convert to base64 characters
         * @param length Length of array pointed to by bytes
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         * @returns base64-encoded string
         */
        static porting::string fromArray(const char* const bytes, const int length, bool includePadding = true);

        /**
         * Converts the nul-terminated string to a base64-encoded string
         * @param str Nul-terminated string
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         * @returns base64-encoded string
         */
        static porting::string fromString(const char* const str, bool includePadding = true);
        /**
         * Converts the string to a base64-encoded string
         * @param str string
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         * @returns base64-encoded string
         */
        static porting::string fromString(const porting::string& str, bool includePadding = true);
        
        /**
         * Converts the vector to a base64-encoded string
         * @param vec vector
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         * @returns base64-encoded string
         */
        static porting::string fromVector(const porting::vector<unsigned char>& vec, bool includePadding = true);
        /**
         * Converts the vector to a base64-encoded string
         * @param vec vector
         * @param includePadding Set to true to add the pad character '=' at the end of the string to align with base64
         * @returns base64-encoded string
         */
        static porting::string fromVector(const porting::vector<char>& vec, bool includePadding = true);
    };

} // namespace abr

#endif // BASE64_STRING_H
