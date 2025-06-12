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
#include "ABR.h"
#include "MemoryManagement.h"

#include <string.h>

#ifdef BOOST_VERSION
#  if BOOST_VERSION >= 103500
#    define ABR_BOOST_THREAD_NEW
#  endif
#else
#  define ABR_BOOST_THREAD_NEW
#endif


#if defined (ABR_DEBUG_BUILD) || !defined(NDEBUG)
#include <assert.h>
// Macro that fires assert in debug builds
#define ABR_ASSERT(x) assert(x)
#else
#define ABR_ASSERT(x)
#endif


#ifdef ABR_ENABLE_LOGGING

extern ABR_LOGGER abrLogger;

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
    if(abrLogger != 0) { abrLogger(basenamePtr(__FILE__), __LINE__, level, (abr::porting::string() + x + "\n").c_str()); }\
    }while(0);\

#define LOG_ERROR(x) USE_ABR_LOGGER(ABR_LOG_ERROR, x)
#define LOG_WARNING(x) USE_ABR_LOGGER(ABR_LOG_WARNING, x)
#define LOG_MILESTONE(x) USE_ABR_LOGGER(ABR_LOG_MILESTONE, x)
#define LOG_MESSAGE(x) USE_ABR_LOGGER(ABR_LOG_MESSAGE, x)
#define LOG_LOW(x) USE_ABR_LOGGER(ABR_LOG_TRACE, x)

#ifdef ABR_LOG_PRODUCTION
#define ABR_LOG_PRIORITY_PRODUCTION_FLAG 0x01000000 /** Used in LOG_*_PROD macros **/
#define LOG_PROD_ERROR(x) USE_ABR_LOGGER(ABR_LOG_ERROR | ABR_LOG_PRIORITY_PRODUCTION_FLAG, x)
#define LOG_PROD_WARNING(x) USE_ABR_LOGGER(ABR_LOG_WARNING | ABR_LOG_PRIORITY_PRODUCTION_FLAG, x)
#define LOG_PROD_MILESTONE(x) USE_ABR_LOGGER(ABR_LOG_MILESTONE | ABR_LOG_PRIORITY_PRODUCTION_FLAG, x)
#define LOG_PROD_MESSAGE(x) USE_ABR_LOGGER(ABR_LOG_MESSAGE | ABR_LOG_PRIORITY_PRODUCTION_FLAG, x)
#define LOG_PROD_LOW(x) USE_ABR_LOGGER(ABR_LOG_TRACE | ABR_LOG_PRIORITY_PRODUCTION_FLAG, x)
#else
#define LOG_PROD_ERROR(x) LOG_ERROR(x)
#define LOG_PROD_WARNING(x) LOG_WARNING(x)
#define LOG_PROD_MILESTONE(x) LOG_MILESTONE(x)
#define LOG_PROD_MESSAGE(x) LOG_MESSAGE(x)
#define LOG_PROD_LOW(x) LOG_LOW(x)
#endif

#define LOG_ASSERT(condition, x) if(!(condition)) { USE_ABR_LOGGER(ABR_LOG_ERROR, x); ABR_ASSERT( false && #condition ); };
#define LOG_ASSERT_ALWAYS(x) LOG_ASSERT(false, x);

namespace abr {
    /// Reasonable max line length for restricted log lines (STB limits the whole line with timing to around 500 chars)
    extern int MaxLogLength;
    /**
     * Some platforms restrict the length of log lines and make it difficult to see long messages like the config values
     * Split log message over multiple lines, splitting on space characters, to ensure important information is seen
     * @param filename Name of file, use __FILE__
     * @param line Log line, use __LINE__
     * @param level Log level, one of the ABR_LOG_* values
     * @param message Log message that will be processed
     * @param maxLength Amount to limit log lines by
     */
    void logWithLimit(const char *const filename, int line, int level, const porting::string& message, porting::uint32_t maxLength);

    /** Dump a BLOB (Binary Large OBject ?) of data to log file to be pulled out later.
     * The implementation is enabled only when the symbol ABR_ENABLE_DUMP_BLOB_TO_LOG is defined.
     * This zlib (to make the large object smaller) - so some work might be needed to enable it on a new platform.
     *
     * @param filePath A file name or some identifying string that in a log statement to mark the emission of the blob.
     * @param prefix A string, say like 'MPD', which would mark the base64 encoded contents.
     *               NOTE: The post processor might have also be aware of this string
     * @param source Data to be dumped.
     */
    void logBlob(const porting::string &filePath, const porting::string &prefix, const porting::vector<char> &source);

    /** @brief Log ABR_DATE_RANGE_INFO items.
     * As of writing this, its meant to be logged just before being sent to host via
     * handleStartofassetdownload or handleAssetdetailchange.
     * @param prefix A string to differentiate a particular point of logging.
     * @param dateRangeInfo Vector of ABR_DATE_RANGE_INFO to be logged.
     */
    void logDateRangeInfo(const porting::string& prefix, const porting::vector<ABR_DATE_RANGE_INFO>& dateRangeInfo);
    /**
     * Logging helper that converts enum to a string
     * @param type Enum to process
     * @returns string representation of type
     */
    porting::string to_string(ABR_STREAM_TYPE type);
    /**
     * Logging helper that converts enum to a string
     * @param type Enum to process
     * @returns string representation of type
     */
    porting::string to_string(ABR_POSITION_TYPE type);
    /**
     * Logging helper that converts enum to a string
     * @param type Enum to process
     * @returns string representation of type
     */
    porting::string to_string(ABR_SEEK_BOUNDARY_CLIPPING type);
    /**
     * Logging helper that converts enum to a string
     * @param type Enum to process
     * @returns string representation of type
     */
    porting::string to_string(ABR_DELIVERY_MODE type);
    /**
     * Logging helper that converts enum to a string
     * @param type Enum to process
     * @returns string representation of type
     */
    porting::string to_string(ABR_STATUS type);
    /**
     * Logging helper that converts enum to a string
     * @param type Enum to process
     * @returns string representation of type
     */
    porting::string to_string(ABR_ASSET_TYPE type);
}

#define LOG_LIMITED_ERROR(message) abr::logWithLimit(__FILE__, __LINE__, ABR_LOG_ERROR, message, abr::MaxLogLength)
#define LOG_LIMITED_WARNING(message) abr::logWithLimit(__FILE__, __LINE__, ABR_LOG_WARNING, message, abr::MaxLogLength)
#define LOG_LIMITED_MILESTONE(message) abr::logWithLimit(__FILE__, __LINE__, ABR_LOG_MILESTONE, message, abr::MaxLogLength)
#define LOG_LIMITED_MESSAGE(message) abr::logWithLimit(__FILE__, __LINE__, ABR_LOG_MESSAGE, message, abr::MaxLogLength)
#define LOG_LIMITED_LOW(message) abr::logWithLimit(__FILE__, __LINE__, ABR_LOG_TRACE, message, abr::MaxLogLength)

#else // ifdef ABR_ENABLE_LOGGING

#define LOG_ERROR(x)
#define LOG_WARNING(x)
#define LOG_MILESTONE(x)
#define LOG_MESSAGE(x)
#define LOG_LOW(x)

#define LOG_PROD_ERROR(x)
#define LOG_PROD_WARNING(x)
#define LOG_PROD_MILESTONE(x)
#define LOG_PROD_MESSAGE(x)
#define LOG_PROD_LOW(x)

#define LOG_ASSERT(condition, x)
#define LOG_ASSERT_ALWAYS(x)

#define LOG_LIMITED_ERROR(message)
#define LOG_LIMITED_WARNING(message)
#define LOG_LIMITED_MILESTONE(message)
#define LOG_LIMITED_MESSAGE(message)
#define LOG_LIMITED_LOW(message)

// versions of to_string that return empty strings, as logging is disabled
namespace abr {
    porting::string to_string(ABR_STREAM_TYPE type);
    porting::string to_string(ABR_POSITION_TYPE type);
    porting::string to_string(ABR_SEEK_BOUNDARY_CLIPPING type);
    porting::string to_string(ABR_DELIVERY_MODE type);
    porting::string to_string(ABR_STATUS type);
    porting::string to_string(ABR_ASSET_TYPE type);
}

namespace abr {
    // NOP versions of logging helper functions for 'release' mode.
    void logBlob(const porting::string &filePath, const porting::string &prefix, const porting::vector<char> &source);
    void logDateRangeInfo(const porting::string& prefix, const porting::vector<ABR_DATE_RANGE_INFO>& dateRangeInfo);
}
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

#ifndef ABR_USE_32BIT_TIME_TYPES
/** Type for all instantaneous time values */
typedef abr::porting::uint64_t AbsoluteTimeValue;
/** Type for almost all durations represented as milliseconds */
typedef abr::porting::int64_t DurationMs;
#else
/** Type for all instantaneous time values */
typedef abr::porting::uint32_t AbsoluteTimeValue;
/** Type for almost all durations represented as milliseconds */
typedef int DurationMs;
#endif


/** Type for all bitrates represents as bits per second */
typedef abr::porting::int64_t BitsPerSecond;
/** Type for all durations represented in nanoseconds */
typedef abr::porting::int64_t DurationNanos;

/** The number of bits in a byte. */
enum { BITS_IN_BYTE = 8 };

/** The number of milliseconds in a second. */
enum { MILLISECONDS_IN_SECOND = 1000,
        HOURS_IN_DAY = 24,
        MINUTES_IN_HOUR = 60,
        SECONDS_IN_MINUTE = 60,
        NRT_TIMEOUT_ONE_DAY = HOURS_IN_DAY * MINUTES_IN_HOUR * SECONDS_IN_MINUTE * MILLISECONDS_IN_SECOND,
        NANOSECONDS_IN_MILLISECOND = 1000 * 1000,
        NANOSECONDS_IN_HALF_MILLISECOND = 500 * 1000 // Used for rounding while getting ms values.
};

static const unsigned long TsSegmentationAlignment = 752; // minimum common multiple of 16 and 188

/// Token value that will never be used for real tokens
static const ABR_CHUNK_TOKEN InvalidChunkToken = -1;
static const int DefaultiFrameSkipCount = 1;
static const abr_uint64_t InvalidsegmentStartTime = -1;

namespace abr {
    /**
     * Helper to convert a number of bytes in a particular duration into a bitrate
     * @param bytes Number of Bytes
     * @param durationMs Time duration it took for bytes to be transferred (must be non-zero)
     * @returns bitrate in bits/sec
     */
    inline BitsPerSecond calculateBitrate(const porting::uint64_t& bytes, const DurationMs durationMs) {
        return static_cast<BitsPerSecond>((bytes * BITS_IN_BYTE * MILLISECONDS_IN_SECOND) / durationMs);
    }

    /**
     * Helper to convert a number of bytes at a particular bitrate into a duration
     * @param bytes Number of Bytes
     * @param bitrate Bitrate in bits/sec (must be non-zero)
     * @returns time it will take to transfer that many bytes
     */
    inline DurationMs calculateDuration(const porting::uint64_t& bytes, const BitsPerSecond bitrate) {
        return static_cast<DurationMs>((bytes * BITS_IN_BYTE * MILLISECONDS_IN_SECOND) / bitrate);
    }

    namespace DurationHelpers {
        inline DurationMs nanosToMillis(const DurationNanos durNano, bool round=true) {
            if (!round) {
                return static_cast<DurationMs>(durNano / NANOSECONDS_IN_MILLISECOND);
            }
            if (durNano < 0) {
                return static_cast<DurationMs>((durNano - NANOSECONDS_IN_HALF_MILLISECOND) / NANOSECONDS_IN_MILLISECOND);
            } else {
                return static_cast<DurationMs>((durNano + NANOSECONDS_IN_HALF_MILLISECOND) / NANOSECONDS_IN_MILLISECOND);
            }
        }
        template<typename T>
        DurationNanos Secs(T seconds) {
            return DurationNanos(1000000000) * seconds;
        }

        template<typename T>
        DurationNanos Ms(T milliseconds) {
            return DurationNanos(1000000) * milliseconds;
        }

        /// Traits for Duration types, to aid toString function
        struct DurationTraits {
            /// How large is 1 second
            abr::porting::int64_t OneSecond;
            /// How many decimal digits are there for the smallest value
            unsigned int NumDecimalDigits;
        };
        /// @returns traits for a DurationNanos duration
        DurationTraits getDurationNanosTraits();
        /// @returns traits for a DurationMs duration
        DurationTraits getDurationMsTraits();
        /**
         * @brief Helper to convert duration value to string containing decimal representation - without using floating point
         * Something like lexical_cast(duration/1000000000.0) gives inconsistent results due to the inability of floating-point
         * representation of exact decimal values, while this function avoids the conversion to a floating point value.
         * @param duration Duration value to convert to a string
         * @param traits Details of the duration type
         * @param minDecimalDigits minimum number of decimal digits to include
         * @param maxDecimalDigits maximum number of decimal digits to include
         * @return string containing representation of duration
         */
        porting::string toString(abr::porting::int64_t duration, DurationTraits traits, unsigned int minDecimalDigits, unsigned int maxDecimalDigits);
    }
    /**
     * Convert a DurationNanos value to a string (without floating-point inaccuracies)
     * eg. durationNanosToStringSeconds(DurationNanos(100000000), 0, 9) -> "0.1"
     * eg. durationNanosToStringSeconds(DurationNanos(100000000), 3, 9) -> "0.100"
     * eg. durationNanosToStringSeconds(DurationNanos(100000000), 0, 0) -> "0"
     * eg. durationNanosToStringSeconds(DurationNanos(100000000), 3, 0) -> "0.000"
     * @param duration Duration to convert
     * @param minDecimalDigits number of digits that will appear after decimal place
     * @param maxDecimalDigits number of digits to round result to, should usually be >= minDecimalDigits
     * @return string version of duration
     */
    porting::string durationNanosToStringSeconds(DurationNanos duration, unsigned int minDecimalDigits = 0, unsigned int maxDecimalDigits = 9);
    /**
     * Convert a DurationMs value to a string (without floating-point inaccuracies)
     * eg. durationMsToStringSeconds(DurationMs(100), 0, 9) -> "0.1"
     * eg. durationMsToStringSeconds(DurationMs(100), 3, 9) -> "0.100"
     * eg. durationMsToStringSeconds(DurationMs(100), 0, 0) -> "0"
     * eg. durationMsToStringSeconds(DurationMs(100), 3, 0) -> "0.000"
     * @param duration Duration to convert
     * @param minDecimalDigits number of digits that will appear after decimal place
     * @param maxDecimalDigits number of digits to round result to, should usually be >= minDecimalDigits
     * @return string version of duration
     */
    porting::string durationMsToStringSeconds(DurationMs duration, unsigned int minDecimalDigits = 0, unsigned int maxDecimalDigits = 3);

    /* Helper functions.  Logs warning if first is not less than second, or
    if being equal is permitted, when first is larger than second.
    Return bool on whether validation was passed. This will be ignored most of the time,
    but required as there is some cases we will need to take action.
    */
    template<typename T>
    bool validateThroughComparisonProvided(T first, T second, const abr::porting::string& msg, bool equalOk = false) {
        if (first < second || (!equalOk && first == second)) {
            LOG_WARNING("Warning: " + msg + ", " + abr::porting::lexical_cast<abr::porting::string>(first) +
                (equalOk ? "!<" : "!<=") + abr::porting::lexical_cast<abr::porting::string>(second));
            return false;
        }
        return true;
    }

    template<typename T>
    bool checkIsGreater(T first, T second, const abr::porting::string& msg) {
        return validateThroughComparisonProvided(first, second, msg, false);
    }

    template<typename T>
    bool checkisGreaterOrEqual(T first, T second, const abr::porting::string& msg) {
        return validateThroughComparisonProvided(first, second, msg, true);
    }
}

#endif

