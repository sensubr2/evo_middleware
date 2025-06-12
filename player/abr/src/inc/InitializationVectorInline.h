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
#ifndef INITIALIZATIONVECTORINLINE_H
#define INITIALIZATIONVECTORINLINE_H

#include "InitializationVector.h"

#include "BitstreamCommon.h"
#include "M3u8Types.h"
#include "StringOverlay.h"

namespace abr {

namespace crypt {

namespace detail {

template<InitializationVector::IvEncoding e>
struct IvDecodeAndCopy {};

template<>
struct IvDecodeAndCopy<InitializationVector::IV_ENCODING_RAW> {
    IvDecodeAndCopy(porting::vector<unsigned char> &dest, const porting::pair<const unsigned char *, size_t> data, InitializationVector::IvParseStatus &ivParseStatus) {
        porting::copy(data.first, data.first + data.second, &dest[0]);
    }

    static size_t getTargetSize(const porting::pair<const unsigned char *, size_t> &data) {
        return data.second;
    }
};

template<>
struct IvDecodeAndCopy<InitializationVector::IV_ENCODING_HEX> {
    enum { EXPECTED_IV_SIZE_BYTES = 16 };
    IvDecodeAndCopy(porting::vector<unsigned char> &dest, const porting::pair<const unsigned char *, size_t> data, InitializationVector::IvParseStatus &ivParseStatus)
    {
        const size_t &length = data.second;
        const unsigned char *const src = data.first;
        bool upperMask = (length % 2 != 0);
        unsigned char v = 0;

        size_t idx = 0;

        size_t count = 0;

        static porting::string hex0xPrefix("0x");
        static porting::string hex0XPrefix("0X");

        if (length >= hex0xPrefix.size() &&
            (StringOverlay(reinterpret_cast<const char *>(src), 2) == hex0xPrefix ||
             StringOverlay(reinterpret_cast<const char *>(src), 2) == hex0XPrefix)) {
            // Strip the 0x bytes from the IV string.
            count += hex0xPrefix.size();
            dest.resize(dest.size() - 1);
        } else {
            LOG_WARNING("Hex encoded IV should be prefixed with 0x or 0X");
            ivParseStatus = InitializationVector::IV_PARSE_WARNING;
        }

        if (dest.size() != EXPECTED_IV_SIZE_BYTES) {
            LOG_WARNING("IV is not a 16 byte octet.");
            ivParseStatus = InitializationVector::IV_PARSE_WARNING;
        }

        for (; count < length; ++count) {
           upperMask = !upperMask;

           v = static_cast<unsigned char>(v << (BITS_IN_BYTE >> 1));

           if (src[count] >= '0' && src[count] <= '9') {
               v = static_cast<unsigned char>(v | (src[count] - '0'));
           } else if (src[count] >= 'a' && src[count] <= 'f') {
               v = static_cast<unsigned char>(v | (src[count] - 'a' + 0xa));
           } else if (src[count] >= 'A' && src[count] <= 'F') {
               v = static_cast<unsigned char>(v | (src[count] - 'A' + 0xa));
           } else {
               LOG_ERROR("Unexpected character '" + StringOverlay(reinterpret_cast<const char *>(&src[count]), 1).str() + "' in IV hex value '" + StringOverlay(reinterpret_cast<const char *>(src), length).str() + "'");
               ivParseStatus = InitializationVector::IV_PARSE_ERROR;
           }

           if (!upperMask) {
             dest[idx++] = v;
           }
        }
    }

    static size_t getTargetSize(const porting::pair<const unsigned char*, size_t> data) {
        return data.second / 2 + (data.second % 2);
    }
};


#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

template<>
struct IvDecodeAndCopy<InitializationVector::IV_ENCODING_SEQUENCE_NUMBER> {
    enum { IV_SIZE_BYTES = 16 };
    IvDecodeAndCopy(porting::vector<unsigned char> &dest, MediaSequenceType data, InitializationVector::IvParseStatus &parseStatus) {
        // Derive IV from media sequence number.
        const int bytesToCopy = porting::min<MediaSequenceType>(IV_SIZE_BYTES, sizeof(MediaSequenceType));
        const size_t byteOffset = dest.size() - bytesToCopy;

        for (int count = bytesToCopy - 1; count >= 0; --count) {
            dest[byteOffset + count] = static_cast<unsigned char>(data & porting::numeric_limits<unsigned char>::max());
            data >>= BITS_IN_BYTE;
        }
    }

    static size_t getTargetSize(const int data) {
        return IV_SIZE_BYTES;
    }
};

#endif

} // namespace detail

//const unsigned char *const content, const size_t contentLength);
template<typename T1, typename T2>
InitializationVector::InitializationVector(const T1 encoding, const T2 &payload) :
    porting::vector<unsigned char>(detail::IvDecodeAndCopy<static_cast<IvEncoding>(T1::VALUE)>::getTargetSize(payload)) {
    detail::IvDecodeAndCopy<static_cast<IvEncoding>(T1::VALUE)>(*this, payload, m_parseStatus);
}

} // crypt

} // namespace abr



#endif

