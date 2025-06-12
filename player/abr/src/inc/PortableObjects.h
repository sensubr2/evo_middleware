/*
 * Copyright (c) 2011: NDS Limited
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
#ifndef __PORTABLE_OBJECTS__
#define __PORTABLE_OBJECTS__

//I want to be able to use min and max from the std namespace without the Windows define interfering
#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifdef WIN32
// Disable warning C4503: decorated name length exceeded, name was truncated.
#pragma warning(disable: 4503)
#else
#include <stdio.h>
#endif

#include "PortableObjectsPredicateHelpers.h"
// detect shared_ptr support
#include "PortableSharedPtrSupport.h"

#include "PortableObjectsStl.h"

#ifdef ABR_NO_BOOST
#	include "PortableObjectsNoBoost.h"
#else
#	include "PortableObjectsBoost.h"
#endif

#include <stdarg.h>

namespace abr {

namespace porting {

/**
 * Return system time in millisecond units.
 * This counter is only suitable for use in measuring elapsed time (i.e. measuring the delta
 * between two return values). The absolute value is meaningless and may vary between platforms.
 */
unsigned long getMillisecondCounter();

/**
 * A wrapper function to use instead of sprintf/snprintf. Buffer size is calculated automatically.
 * @param buffer Pointer to a buffer where the resulting C-string is stored.
 * @param format Format string.
 * @param ... Additional arguments to be used with the format string.
 * @return The number of characters written in case of success or a negative number for failure.
 */
template <size_t maxBytes>
int abr_sprintf(char (&buffer)[maxBytes], const char * format, ...) {
    int result;
    va_list args;
    va_start(args, format);

#ifdef WINDOWS_SPECIFIC_BUILD
    // Returns the number of characters written if the number of characters to write is less than or equal to maxBytes, or -1 otherwise.
    // The return value does not include the terminating null, if one is written.
    result = vsnprintf(buffer, maxBytes - 1, format, args); // Subtracting 1 to make sure that a null character is written. If not possible, treat as error.
#else
    // Returns the number of characters that would have been written if maxBytes had been sufficiently large, not counting the terminating null character.
    // If an encoding error occurs, a negative number is returned.
    result = vsnprintf(buffer, maxBytes, format, args);

    if (result >= static_cast<int>(maxBytes)) { // Only when the returned value is non-negative and less than maxBytes, the string has been completely written.
        result = -1;
    }
#endif
    va_end(args);
    return result;
}

template<typename T>
void sleep(const T sleepyTime) {
#ifdef ABR_NO_BOOST
    sleepNoBoost(static_cast<unsigned long>(sleepyTime));
#else
    boost::this_thread::sleep(porting::milliseconds(sleepyTime));
#endif

}

/**
 * Converts the byte array [bytes, bytes + length) to a hexadecimal string
 * @param bytes Array of bytes to convert to hex characters
 * @param length Length of array pointed to by bytes
 * @param hexStr String to append the hex characters on to
 * @param uppercase Set to true for uppercase hex digits or false for lowercase
 */
void bytesToHexString(const unsigned char* const bytes, const size_t length, porting::string& hexStr, bool uppercase = true);
/**
 * Converts the hexadecimal string to a byte vector
 * @param hexStr String to convert to bytes
 * @param bytes Array of bytes to append values to
 */
bool hexStringToBytes(const porting::string& hexStr, porting::vector<unsigned char>& bytes);
/**
 * Converts the byte array [bytes, bytes + length) to a hexadecimal string
 * @param bytes Array of bytes to convert to hex characters
 * @param length Length of array pointed to by bytes
 * @returns data in hex format
 */
porting::string formatHex(const unsigned char* const bytes, const size_t length);
/**
 * Converts the byte array [bytes, bytes + length) to a UUID string
 * @param bytes Array of bytes to convert to UUID string
 * @param length Length of array pointed to by bytes - must be 16
 * @returns data in UUID format like "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"
 */
porting::string formatUUID(const unsigned char* const bytes, const size_t length);
/**
 * Converts the UUID string into a byte array
 * @param str String data in UUID format like "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"
 * @param length Length of str
 * @returns Array of bytes from parsing string, or empty if parsing fails
 */
porting::vector<unsigned char> parseUUID(const char * const str, const size_t length);

/*
 * Simple PRNG for use with spreading adding some jitter to agressive
 * 'downloads' that can get start to resonate.
 *
 * TODO: Replace with random(), drand48 etc with fallback based on purpose appropriately signalled.
 *
 * Semantics are that of old rand_r() function from POSIX. Except we
 * have names ABR_RAND_MAX and abr_rand_r corresponding to RAND_MAX
 * and rand_r respectively. And the integer type is aliased as abr_rand_int
 */
typedef int32_t abr_rand_int;
const abr_rand_int ABR_RAND_MAX = 0x7FFFFFFF;
/**
 * Get a random number in [1, ABR_RAND_MAX] and update the which
 * doubles as the state.
 * @param seedp Pointer to state storage, prefilled with preferred seed.
 * @return pseudo random in the range [1, ABR_RAND_MAX]
 */
abr_rand_int abr_rand_r(abr_rand_int *seedp);

} // namespace porting

} // namespace abr

#ifdef __GNUC__
#include <strings.h> // for strcasecmp
#define _stricmp strcasecmp
#endif

#endif
