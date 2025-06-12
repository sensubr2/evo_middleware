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

#ifndef BYTERANGEURI_H
#define BYTERANGEURI_H

#include "Uri.h"

namespace legacy_abr {

    /// Container for offset and length for Byte-Range data
    class ByteRange {
        Primitive<abr_uint64_t, 0> m_length;
        Primitive<abr_uint64_t, 0> m_offset;
    public:
        /// Empty Constructor - no offset or length
        ByteRange() {}
        /**
         * Length Constructor - 0 offset
         * @param length Length
         */
        ByteRange(abr_uint64_t length) : m_length(length) {}
        /**
         * Offset and Length Constructor
         * @param length Length
         * @param offset Offset
         */
        ByteRange(abr_uint64_t length, abr_uint64_t offset) : m_length(length), m_offset(offset) {}
        /**
         * Copy Constructor
         * @param other ByteRange to copy from
         */
        ByteRange(const ByteRange& other) : m_length(other.m_length), m_offset(other.m_offset) {}
        /**
         * Asignment Operator
         * @param other ByteRange to copy from
         */
        ByteRange& operator=(const ByteRange& other) {
            m_length = other.m_length;
            m_offset = other.m_offset;
            return *this;
        }
        /// Equality operator
        bool operator==(const ByteRange& other) const {
            return (m_length == other.m_length) && (m_offset == other.m_offset);
        }
        /// Inequality operator
        bool operator!=(const ByteRange& other) const {
            return !(*this == other);
        }

        /// @returns length of this byte-range
        abr_uint64_t getLength() const { return m_length; }
        /// @returns starting offset of this byte-range
        abr_uint64_t getOffset() const { return m_offset; }
        
        /// @returns end position of this byte-range, following byte range should start from this offset
        abr_uint64_t getNextStart() const { return m_offset + m_length; }

        /// @param length New length for this byte-range
        void setLength(abr_uint64_t length) { m_length = length; }
        /// @param offset New offset for this byte-range
        void setOffset(abr_uint64_t offset) { m_offset = offset; }

        /// @returns true if this is a non-empty byte-range (length > 0)
        bool isValid() const {
            return m_length != 0;
        }
    };
    
    /// Container for Uri and ByteRange information
    class ByteRangeUri : public Allocatable {
    public:

        /**
         * default Uri Constructor - no uri,no byte range
         *
         */
        ByteRangeUri(){}

        /**
         * Uri Constructor - no byte range
         * @param uri Pair of absolute and relative uris
         */
        ByteRangeUri(const UriPair& uri) : m_uri(uri) {}
        /**
         * Uri + ByteRange Constructor
         * @param uri Pair of absolute and relative uris
         * @param byteRange Offset and length of data within the uri covered by this object 
         */
        ByteRangeUri(const UriPair& uri, const ByteRange& byteRange) : m_uri(uri), m_hasByteRange(true), m_byteRange(byteRange) {}

        /// @returns reference to Uri information
        const UriPair& getUri() const { return m_uri; }
        /// @returns true if this object has byte-range information
        bool hasByteRange() const { return m_hasByteRange; }
        /// @returns reference to ByteRange information
        const ByteRange& getByteRange() const { return m_byteRange; }

        /// @param uri Sets a new Uri
        void setUri(const UriPair& uri) {
            m_uri = uri;
        }
        /// @param byteRange Sets a new ByteRange
        void setByteRange(const ByteRange& byteRange) {
            m_hasByteRange = byteRange.isValid();
            m_byteRange = byteRange;
        }

        // quick access helpers

        /// @returns Absolute Uri stored in UriPair
        const Uri& getAbsoluteUri() const { return m_uri.absoluteUri; }
        /// @returns Relative Uri stored in UriPair
        const Uri& getRelativeUri() const { return m_uri.relativeUri; }
        /// @returns Length of byte-range stored in ByteRange
        abr_uint64_t getLength() const { return (m_hasByteRange ? m_byteRange.getLength() : 0); }
        /// @returns Offset of byte-range stored in ByteRange
        abr_uint64_t getOffset() const { return (m_hasByteRange ? m_byteRange.getOffset() : 0); }

    private:
        UriPair m_uri;
        Primitive<bool> m_hasByteRange;
        ByteRange m_byteRange;

    };
} // namespace abr

#endif // BYTERANGEURI_H
