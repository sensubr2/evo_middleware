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
#ifndef ABRCOMMON_H
#define ABRCOMMON_H
// AbrCommon.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//
#include "EnableLogging.h"
#include "PortableObjects.h"
#include "ABR_legacy.h"
#include "MemoryManagement.h"

#include <string.h>

#ifdef BOOST_VERSION
#  if BOOST_VERSION >= 103500
#    define ABR_BOOST_THREAD_NEW
#  endif
#else
#  define ABR_BOOST_THREAD_NEW
#endif


#ifdef ABR_ENABLE_LOGGING

extern DEPRECATED_ABR_LOGGER deprecatedAbrLogger;

/**
 * Return a pointer to a filename character array which excluded any prepended
 * directory information.  The input string is unmodified, but a pointer is
 * returned to the portion of the input string that begins with the filename.
 * For instance:
 *  - BufferReceiver.cpp            => BufferReceiver.cpp
 *  - /ABR/src/BufferReceiver.cpp   => BufferReceiver.cpp
 *  - C:/ABR/src/BufferReceiver.cpp => BufferReceiver.cpp
 * @param filename The filename (and path) to remove directory information from.
 * @return A pointer within param filename where the filename without dir starts.
 */
inline const char *basenamePtr(const char *const filename) {
    const char *pos = filename + strlen(filename);

    while (*pos != '/' && *pos != '\\' && pos != filename) {
        --pos;
    }

    if (*pos == '/' || *pos == '\\') {
        ++pos;
    }

    return pos;
}

#define USE_ABR_LOGGER(level, x) \
    do { \
    if(deprecatedAbrLogger != 0) { deprecatedAbrLogger(basenamePtr(__FILE__), __LINE__, level, (legacy_abr::porting::string() + x + "\n").c_str()); }\
    }while(0);\


#define LOG_WARNING(x) USE_ABR_LOGGER(DEPRECATED_ABR_LOG_WARNING, x)
#define LOG_MILESTONE(x) USE_ABR_LOGGER(DEPRECATED_ABR_LOG_MILESTONE, x)
#define LOG_LOW(x) USE_ABR_LOGGER(DEPRECATED_ABR_LOG_TRACE, x)
#define LOG_ERROR(x) USE_ABR_LOGGER(DEPRECATED_ABR_LOG_ERROR, x)
#define LOG_MESSAGE(x) USE_ABR_LOGGER(DEPRECATED_ABR_LOG_MESSAGE, x)

#else // ifdef ABR_ENABLE_LOGGING

#define LOG_WARNING(x)
#define LOG_MILESTONE(x)
#define LOG_LOW(x)
#define LOG_ERROR(x)
#define LOG_MESSAGE(x)

#endif

/*
   Converts a value from one type to another by converting the source to an unsigned
   hex c-string and using a c-string constructor with the destination type.
   Unlike lexical_cast which requires an "operator >>" member (stream extraction) in
   the destination type, this requires that the destination type has a c-string
   constructor.
 */
template<typename ToType, typename FromType>
ToType formatSegmentNumber(const FromType &v) {
    static const char c_tohex [] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
    unsigned value = static_cast<unsigned>(v);
    char buf[32];
    char *ptr=&buf[32];
    *(--ptr)='\0';
    if (value) {
        while(value && ptr > buf) {
            *(--ptr) = c_tohex [value & 0xf];
            value >>= 4;
        }
    } else {
        *(--ptr) = '0';
    }
    return ToType(ptr);
}



/** Type for all instantaneous time values */
typedef legacy_abr::porting::uint32_t AbsoluteTimeValue;
/** Type for all durations represented as milliseconds */
typedef int DurationMs;
/** Type for all bitrates represents as bits per second */
typedef legacy_abr::porting::int64_t BitsPerSecond;

// The number of bits in a byte. */
enum { BITS_IN_BYTE = 8 };

#endif

