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
#include <time.h>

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

namespace legacy_abr {

namespace porting {

unsigned long getMillisecondCounter() {
#ifndef __GNUC__
#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
    porting::uint64_t unbiasedTime;
    QueryUnbiasedInterruptTime(&unbiasedTime);
    // UnbiasedInterruptTime is in 100 ns units, so divide by 10000 to convert to ms
    unsigned long t = static_cast<unsigned long>(unbiasedTime / 10000);
#else
    unsigned long t = ::timeGetTime();
#endif
#else
    timeval tv;
    unsigned long t = gettimeofday(&tv, 0) == 0 ? tv.tv_sec * 1000 + tv.tv_usec / 1000 : 0;
#endif
    return t;
}

} // namespace porting

} // namespace legacy_abr

