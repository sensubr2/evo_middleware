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
 * $Id: $
 */

#ifndef PANDAALGORITHM_H
#define PANDAALGORITHM_H

#include "PandaInterface.h"
#include "PandaSettings.h"

namespace abr {

    /**
     * Class implementing PANDA algorithm
     * Constants
     *  w - Probing additive increase bitrate in bit per second (e.g., w = 700000 bps)
     *  K - Probing convergence rate (e.g., K = 0.7)
     *  b - Buffer convergence rate (e.g., b = 0.3)
     *  a - Smoothing convergence rate (e.g., a = 0.4)
     *  e - Upshift safety margin (e.g., e = 0.1)
     *  B0 - Reference buffer duration in milli-seconds (e.g. B0=30000 ms, equal to 3 10-second segments)
     * Algorithm variables
     *  BWt - Target bandwidth in bps
     *  BWtavg - Averaged target bandwidth in bps
     *  BWa - Actual bandwidth in bps
     *  T - Actual inter-request time in ms
     *  Tt - Target inter-request time in ms
     *  r - selected bitrate in bps
     *  d - segment duration in ms (e.g., d = 10000 ms)
     *  B - Buffer duration in ms
     *
     * The PANDA algorithm:
     *
     * =========================================================
     * Step 1, estimation:
     * BWt[n] = BWt[n-1] + T[n-1]/d.K.( w - max( 0, BWt[n-1] - Bwa[n-1] + w ) )
     * 
     * Step 2, smoothing using EWMA:
     * BWtavg[n] = BWtavg[n-1] - T[n-1]/d.a.( BWtavg[n-1] - BWt[n] )
     *
     * Step 3, quantization:
     * Let R be the set of available video bitrates (all in bps), for example,
     * R={2000000, 4000000, 6000000, 8000000 bps}.
     * Define:
     *  rup = the maximum rate in R, satisfying rup <= (1-e).BWtavg[n]
     *  rdown = the maximum rate in R, satisfying rdown <= BWtavg[n]
     * Select r[n] as
     *  r[n]=:
     *   Case i: rup, if r[n-1] < rup;
     *   Case ii: r[n-1], if rup <= r[n-1] <= rdown;
     *   Case iii: rdown, otherwise.
     *
     * Step 4, scheduling:
     * Tt[n] = d.r[n] / BWtavg[n] + b.( B[n-1] - B0 + d )
     * =========================================================
     */

    class PandaAlgorithm : public PandaInterface
    {
        typedef porting::pair<BitsPerSecond, porting::string> SubchannelBitrateAndLabel;

        struct StateInfo
        {  
            /// Target bandwidth
            Primitive<BitsPerSecond> m_BWt;
            /// Averaged target bandwidth
            Primitive<BitsPerSecond> m_BWtavg;
            /// Selected subchannel
            SubchannelBitrateAndLabel m_subchannel;
            /// Target inter-request time
            Primitive<DurationMs> m_Tt;

            StateInfo();

            StateInfo(const StateInfo& o);

            StateInfo& operator=(const StateInfo& o);
        };
    public:
        PandaAlgorithm(const porting::vector<SubChannel>& subchannels, const DurationMs& targetBufferLevel, const PandaSettings& settingsLive, const PandaSettings& settingsVod);

        void reset() {
            m_initializing = true;
        }

        virtual bool isInitialising() const { return m_initializing; }

        void setTargetBuffer(DurationMs targetBufferLevel, bool isLive);

        DurationMs finaliseDecision();

        virtual SubchannelLabelAndInterRequestDelay getNextBitrateAndDelay(
            BitsPerSecond lastSubchannel, 
            DurationMs chunkDuration, 
            BitsPerSecond actualBandwidth, 
            DurationMs bufferDuration,
            DurationMs downloadTime);
    private:
        BitsPerSecond estimation(BitsPerSecond BWa, DurationMs T, DurationMs d);
        BitsPerSecond smoothing(DurationMs T, BitsPerSecond BWt, DurationMs d);
        SubchannelBitrateAndLabel quantization(BitsPerSecond BWtavg);
        DurationMs scheduling(DurationMs d, DurationMs B, BitsPerSecond BWtavg, BitsPerSecond r);

        SubchannelBitrateAndLabel getMaxSubchannelBelowBitrate(BitsPerSecond bitrate);

        /// sorted Subchannel information owned by BandwidthPolicy
        const porting::vector<SubChannel>& m_subchannels;
        
        /// Flag to set inital conditions after a reset
        Primitive<bool, true> m_initializing;

        Primitive<bool> m_isLive;

        // PANDA values from previous download

        StateInfo m_unfinalisedState;
        StateInfo m_previousDownload;

        // PANDA constants
        struct constants
        {
            /// Probing additive increase bitrate
            BitsPerSecond w;
            /// Probing convergence rate
            float K;
            /// Smoothing convergence rate
            float a;
            /// Upshift safety margin
            float e;
            /// Buffer convergence rate
            float b;

            constants(const PandaSettings& settings);
        };

        const constants live;
        const constants vod;
        
        const constants *current;

        /// Reference buffer duration
         DurationMs B0;

        // Default Segment Duration - used in case d = 0
        const DurationMs defaultSegmentDurationMs;
    };
} // namespace abr

#endif
