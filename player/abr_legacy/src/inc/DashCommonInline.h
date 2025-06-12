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

#include "DashConstants.h"

namespace legacy_abr {

namespace dash {

template<typename TypeTo, typename TypeFrom>    
TypeTo DashCommon::convertToInternalTimeUnits(const TypeFrom value, const porting::uint64_t &timescale) {
    // The calculation has to be done as doubles because the time values in a DASH MPD may be fractional
    return static_cast<TypeTo>((static_cast<double>(value) * static_cast<double>(constants::m_durationTimescale)) / static_cast<double>(timescale));
}

template<typename TypeTo, typename TypeFrom>    
TypeTo DashCommon::convertInternalTimeUnitsToMs(const TypeFrom value) {
    return static_cast<TypeTo>(value * static_cast<TypeFrom>(constants::m_millisecondsInOneSecond) / static_cast<TypeFrom>(constants::m_durationTimescale));
}

template<typename TypeTo, typename TypeFrom>    
TypeTo DashCommon::convertTimescales(const TypeFrom value, const porting::uint64_t &timescaleFrom, const porting::uint64_t &timescaleTo) {
    return static_cast<TypeTo>(value * static_cast<TypeFrom>(timescaleTo) / static_cast<TypeFrom>(timescaleFrom));
}

} // namespace dash

} // namespace abr

#endif
