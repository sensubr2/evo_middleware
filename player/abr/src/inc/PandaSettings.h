/*
 * Copyright (c) 2015: NDS Limited 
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

#ifndef PANDASETTINGS_H
#define PANDASETTINGS_H

#include "AbrCommon.h"

namespace abr {
    struct PandaSettings
    {
        /// Probing additive increase bitrate
        BitsPerSecond _probeBandwidth;
        /// Probing convergence rate
        float _probeConvergenceRate;
        /// Smoothing convergence rate
        float _smoothingConvergenceRate;
        /// Upshift safety margin
        float _upshiftSafetyMargin;
        /// Buffer convergence rate
        float _bufferConvergenceRate;

        PandaSettings();
        PandaSettings(BitsPerSecond probeBandwidth,
                      float probeConvergenceRate,
                      float smoothingConvergenceRate,
                      float upshiftSafetyMargin,
                      float bufferConvergenceRate);

        /**
         * @returns a string representation of these settings
         */
        porting::string toString() const;
        
        /**
         * Check for insane values
         * @return false if any value should be adjusted
         */
        bool validate() const;

        static PandaSettings getVod();
        static PandaSettings getLive();

        static PandaSettings getDefaultVod();
        static PandaSettings getDefaultLive();
    };
    enum PandaSettingsOptions { PANDA_APPLY_ALL, PANDA_APPLY_LIVE, PANDA_APPLY_VOD };
    /**
     * @param settings New settings that should be used for the PANDA algorithm
     */
    void TestSetPandaSettings(PandaSettingsOptions appliesTo, const PandaSettings& settings);

} // namespace abr

#endif
