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
#ifndef TRICKMODECONFIGURATION_H
#define TRICKMODECONFIGURATION_H

#include "ABR_legacy.h"

namespace legacy_abr {

namespace trick_mode {

enum {
    /// The trick mode speed considered to be 1x speed.
    TRICK_MODE_SINGLE_SPEED_MULTIPLIER = 1000
};

/**
 * Groups all the data associated with a trick mode configuration.
 */
struct TrickModeConfiguration {
    /**
     * Default construction with 1x speed normal playback.
     */
    TrickModeConfiguration() {
    }

    /**
     * Trick mode configuration for any playback type.
     * @param trickModeSpeedDirection The speed and direction of the trick mode to perform.
     * @param trickModeType The type of trick mode being performed.
     */
    TrickModeConfiguration(const int trickModeSpeedDirection, const DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType) :
        m_trickModeSpeedDirection(trickModeSpeedDirection),
        m_trickModeType(trickModeType) {
    }

    /// The trick mode speed and direction.
    Primitive<int, TRICK_MODE_SINGLE_SPEED_MULTIPLIER> m_trickModeSpeedDirection;
    /// The trick mode type.
    Primitive<DEPRECATED_ABR_TRICK_MODE_TYPE, DEPRECATED_ABR_TRICK_MODE_TYPE_NONE> m_trickModeType;
};

} // namespace trick_mode

} // namespace abr

#endif
