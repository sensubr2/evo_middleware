/*
 * Copyright (c) 2013: NDS Limited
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
 */

#include "PortableObjects.h"
#include "BitScatterCursor.h"
#include <time.h>

#define MS_PER_SEC (1000U)
#define NS_PER_MS  (1000000U)

#ifdef WIN32
#include <windows.h>

#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
#include <synchapi.h> // Needed for Windows 8 App syncing
#else
#pragma warning(push)
#pragma warning(disable: 4201)
#include <mmsystem.h>
#pragma warning(pop)
#endif
#endif

namespace abr {

namespace porting {

unsigned long getMillisecondCounter() {
#ifndef __GNUC__
#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
    porting::uint64_t unbiasedTime;
    QueryUnbiasedInterruptTime(&unbiasedTime);
    // UnbiasedInterruptTime is in 100 ns units, so divide by 10000 to convert to ms
    unsigned long t = static_cast<unsigned long>(unbiasedTime / 10000);
#else
    unsigned long t = static_cast<unsigned long>(::timeGetTime());
#endif
#else // #ifndef __GNUC__

    unsigned long t;
    static unsigned long last_t = 0;

// On Mac OS X clock_gettime and CLOCK_REALTIME/CLOCK_MONOTONIC do not exist
// Full monotonic implementation would use mach_absolute_time (see https://developer.apple.com/library/mac/qa/qa1398/_index.html)
//
// on some platform builds there is a bad clock implementation
// clock_gettime returns a CLOCK_REALTIME value when a CLOCK_MONOTONIC value was requested
// the pre-processor directive MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED is used to identify and work around this problem on those platforms
#if defined(__APPLE__) || defined(MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED)

    timeval tv;
    t = static_cast<unsigned long>(gettimeofday(&tv, 0) == 0 ? tv.tv_sec * 1000 + tv.tv_usec / 1000 : 0);

#else

    struct timespec ts;

    // use CLOCK_MONOTONIC if it's available
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == -1)
    {
        // otherwise use CLOCK_REALTIME
        if (errno == EINVAL) {
            clock_gettime(CLOCK_REALTIME, &ts);
        }
    }

    t = static_cast<unsigned long>(((uint64_t)ts.tv_sec * MS_PER_SEC) + ts.tv_nsec / NS_PER_MS);

#endif  // #if defined(__APPLE__) || defined(MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED)

    // Even with CLOCK_MONOTONIC some platforms have been seen to not actually be monotonic and have gone
    // back in time, so we add some checking here to ensure that what we return actually is a monotonic value.
    if(static_cast<long>(t - last_t) < 0) {
        t = last_t;
    } else {
        last_t = t;
    }

#endif // #else of #ifndef __GNUC__
    return t;
}

    void bytesToHexString(const unsigned char* const bytes, const size_t length, porting::string& hexStr, bool uppercase) {
        static const char c_tohexUpper[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
        static const char c_tohexLower[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
        const char *c_tohex = (uppercase ? c_tohexUpper : c_tohexLower);
        hexStr.reserve(hexStr.size() + length * 2);
        for (size_t i = 0; i < length; ++i) {
            hexStr.push_back(c_tohex[(bytes[i] >> 4) & 0xf]);
            hexStr.push_back(c_tohex[(bytes[i]) & 0xf]);
        }
    }

    // Internal helper for hexStringToBytes and parseUUID that operates directly on a char string, instead of needing a string constructed
    static bool hexStringToBytes(const char * const hexStr, const size_t length, porting::vector<unsigned char>& bytes) {
        bool parseOk = true;
        const size_t originalSize = bytes.size();
        bytes.reserve(bytes.size() + length);
        bool upperMask = (length % 2 != 0);
        unsigned char v = 0;
        for (size_t count = 0; count < length; ++count) {
            upperMask = !upperMask;

            v = static_cast<unsigned char>(v << (BITS_IN_BYTE / 2));

            if (hexStr[count] >= '0' && hexStr[count] <= '9') {
                v = static_cast<unsigned char>(v | (hexStr[count] - '0'));
            } else if (hexStr[count] >= 'a' && hexStr[count] <= 'f') {
                v = static_cast<unsigned char>(v | (hexStr[count] - 'a' + 0xa));
            } else if (hexStr[count] >= 'A' && hexStr[count] <= 'F') {
                v = static_cast<unsigned char>(v | (hexStr[count] - 'A' + 0xa));
            }
            else {
                parseOk = false;
                bytes.resize(originalSize);
                break;
            }

            if (!upperMask) {
                bytes.push_back(v);
            }
        }
        return parseOk;
    }

    bool hexStringToBytes(const porting::string& hexStr, porting::vector<unsigned char>& bytes) {
        size_t count = 0;
        if (hexStr.find("0x") == 0 || hexStr.find("0X") == 0) {
            // skip hex identifier
            count = 2;
        }
        const size_t length = hexStr.size();
        return hexStringToBytes(hexStr.c_str() + count, length - count, bytes);
    }

    porting::string formatHex(const unsigned char* const bytes, const size_t length) {
        porting::string hexStr;
        bytesToHexString(bytes, length, hexStr);
        return hexStr;
    }

    porting::vector<unsigned char> parseUUID(const char * const str, const size_t length) {
        static const size_t hexOctet = 2;
        static const size_t uuidStart = 0;
        // TimeLow 4 octets
        static const size_t uuidDash1 = 4 * hexOctet;
        // TimeMod 2 octets
        static const size_t uuidDash2 = 4 * hexOctet + 1 + 2 * hexOctet;
        // VersionAndTimeHigh 2 octets
        static const size_t uuidDash3 = 4 * hexOctet + 1 + 2 * hexOctet + 1 + 2 * hexOctet;
        // VariantAndClockSeqHigh 1 octet
        // ClockSeqLow 1 octet
        static const size_t uuidDash4 = 4 * hexOctet + 1 + 2 * hexOctet + 1 + 2 * hexOctet + 1 + 2 * hexOctet;
        // Node 6 octets
        static const size_t uuidEnd = 16 * hexOctet + 4;

        porting::vector<unsigned char> uuid;
        if (static_cast<size_t>(length) >= uuidEnd) {
            // check dashes are present in the right places
            if (str[uuidDash1] == '-' &&
                str[uuidDash2] == '-' &&
                str[uuidDash3] == '-' &&
                str[uuidDash4] == '-')
            {
                uuid.reserve(16);
                if (!(hexStringToBytes(str + uuidStart, uuidDash1 - uuidStart, uuid) &&
                    hexStringToBytes(str + uuidDash1 + 1, uuidDash2 - (uuidDash1 + 1), uuid) &&
                    hexStringToBytes(str + uuidDash2 + 1, uuidDash3 - (uuidDash2 + 1), uuid) &&
                    hexStringToBytes(str + uuidDash3 + 1, uuidDash4 - (uuidDash3 + 1), uuid) &&
                    hexStringToBytes(str + uuidDash4 + 1, uuidEnd - (uuidDash4 + 1), uuid)))
                {
                    uuid.clear();
                }
            }
        }
        return uuid;
    }

    porting::string formatUUID(const unsigned char* const bytes, const size_t length) {
        // Based on ITU-T Rec. X.667 (09/2004)
        // https://www.itu.int/ITU-T/studygroups/com17/oid/X.667-E.pdf
        const bool lowercase = false;
        abr::porting::string uuid;
        if (length == 16) {
            uuid.reserve(length * 2 + 4);
            int pos = 0;
            // TimeLow 4 octets
            abr::porting::bytesToHexString(&bytes[pos], 4, uuid, lowercase);
            pos += 4;
            // "-"
            uuid.push_back('-');
            // TimeMod 2 octets
            abr::porting::bytesToHexString(&bytes[pos], 2, uuid, lowercase);
            pos += 2;
            // "-"
            uuid.push_back('-');
            // VersionAndTimeHigh 2 octets
            abr::porting::bytesToHexString(&bytes[pos], 2, uuid, lowercase);
            pos += 2;
            // "-"
            uuid.push_back('-');
            // VariantAndClockSeqHigh 1 octet
            // ClockSeqLow 1 octet
            abr::porting::bytesToHexString(&bytes[pos], 2, uuid, lowercase);
            pos += 2;
            // "-"
            uuid.push_back('-');
            // Node 6 octets
            abr::porting::bytesToHexString(&bytes[pos], 6, uuid, lowercase);
            pos += 6;
        }
        return uuid;
    }

    // TODO: Update this with one or more of the newer recommended
    // functions with option to state the intention (speed, quality).
    // Never roll your own, etc.. just a snappy one if the
    // posix one with state pointer is not available, not meant for crypto
    // xorshift32.
    abr_rand_int abr_rand_r(abr_rand_int *seedp) {
        if (!seedp) return -1;
        abr_rand_int x = *seedp;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
        *seedp = x;
        return x;
    }

} // namespace porting

} // namespace abr // LCOV_EXCL_LINE

