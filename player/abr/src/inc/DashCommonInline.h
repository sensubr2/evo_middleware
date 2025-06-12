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
#ifndef DASHCOMMONINLINE_H
#define DASHCOMMONINLINE_H

#include "AbrCommon.h"

namespace abr {

namespace dash {

template<typename TypeFrom, typename TypeTimescale>    
porting::uint64_t DashCommon::convertTimescaleToMs(const TypeFrom value, const TypeTimescale &timescale, bool round) {
    double d_ts = static_cast<double>(timescale);
    double d_half_ts = 0;
    double numer = static_cast<double>(value) * static_cast<double>(MILLISECONDS_IN_SECOND);

    if (round && (timescale >= MILLISECONDS_IN_SECOND)) {
        d_half_ts = d_ts/2;
    }

    // The calculation has to be done as doubles because the time values in a DASH MPD may be fractional
    return static_cast<uint64_t>((numer + d_half_ts) / d_ts);
}

template<typename TypeFrom, typename TypeTimescale>    
porting::uint64_t DashCommon::convertMsToTimescale(const TypeFrom value, const TypeTimescale &timescale, bool round) {
    // The calculation has to be done as doubles because the time values in a DASH MPD may be fractional
    return static_cast<uint64_t>(((static_cast<double>(value) * static_cast<double>(timescale)) / static_cast<double>(MILLISECONDS_IN_SECOND))+(round ? 0.5 : 0.0));
}

template<typename TypeFrom, typename TypeTimescale>
porting::uint64_t DashCommon::convertTimescaleToMsWithErrorDiffusion(const TypeFrom value, const TypeTimescale &timescale, double& errorAccumulator) {
    double durationMs = (static_cast<double>(value) * static_cast<double>(MILLISECONDS_IN_SECOND)) / static_cast<double>(timescale);
    porting::uint64_t duration = static_cast<porting::uint64_t>(durationMs); // down towards zero
    errorAccumulator += (durationMs - static_cast<double>(duration));
    if (errorAccumulator > 1) {
        errorAccumulator -= 1.0;
        duration += 1;
    }
    return duration;
}

} // namespace dash

} // namespace abr

#endif
