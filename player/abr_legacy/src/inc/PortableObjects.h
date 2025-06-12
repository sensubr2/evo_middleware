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
#endif

#ifdef ABR_NO_STL
#	include "PortableObjectsNoStl.h"
#else
#	include "PortableObjectsStl.h"
#endif

#ifdef ABR_NO_BOOST
#	include "PortableObjectsNoBoost.h"
void portableSleep(const unsigned long sleepyTime);
#else
#	include "PortableObjectsBoost.h"
#endif

#include <stdarg.h> 


namespace legacy_abr {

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
    portableSleep(static_cast<unsigned long>(sleepyTime));
#else
    boost::this_thread::sleep(porting::milliseconds(sleepyTime));
#endif
}

} // namespace porting

} // namespace abr

#ifdef __GNUC__
#define _stricmp strcasecmp
#endif

#endif
