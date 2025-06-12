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

#include <math.h>
#include "AbrCommon.h"

namespace legacy_abr {
    typedef porting::pair<porting::string, DurationMs> SubchannelLabelAndInterRequestDelay;
    /**
     * Interface for Probe AND Adapt (PANDA) algorithm, designed to allow multiple clients to co-exist on the same network without fighting over available bandwidth
     */
    struct PandaInterface {
        virtual ~PandaInterface() {}

        /**
         * @returns true if getNextBitrateAndDelay() has not been called yet
         */
        virtual bool isInitialising() const =0;
        /**
         * resets state to initial settings, isInitialising() will return true after calling this
         */
        virtual void reset() =0;
        
        /**
         * @returns The subchannel label to use for the next download and the delay before starting the next download, measured from the start of the last download
         * @param[in] lastSubchannel The bitrate of the subchannel used for the last download
         * @param[in] chunkDuration The duration of the last chunk downloaded
         * @param[in] actualBandwidth The measured bandwidth of the last download
         * @param[in] bufferDuration The current available buffer level
         * @param[in] downloadTime How long the last download took
         */
        virtual SubchannelLabelAndInterRequestDelay getNextBitrateAndDelay(
            BitsPerSecond lastSubchannel,
            DurationMs chunkDuration,
            BitsPerSecond actualBandwidth,
            DurationMs bufferDuration,
            DurationMs downloadTime) = 0;
    };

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
    public:
        PandaAlgorithm(const DEPRECATED_ABR_SESSION_CONFIG::PANDA& config, const porting::vector<SubChannel>& subchannels)
            : m_subchannels(subchannels)
            , m_initializing(true)
            , m_BWt(0)
            , m_BWtavg(0) 
            , m_Tt(0)
            , w(config._probeBandwidth)
            , K(config._probeConvergenceRate/100.0f)
            , B0(config._targetBufferLevel)
            , a(config._smoothingConvergenceRate/100.0f)
            , e(config._upshiftSafetyMargin/100.0f)
            , b(config._bufferConvergenceRate/100.0f)
            , defaultSegmentDurationMs(2000)
        {
        }

        void reset() {
            m_initializing = true;
            m_BWt = 0;
            m_BWtavg = 0;
            m_Tt = 0;
        }

        virtual bool isInitialising() const { return m_initializing; }

        virtual SubchannelLabelAndInterRequestDelay getNextBitrateAndDelay(
            BitsPerSecond lastSubchannel, 
            DurationMs chunkDuration, 
            BitsPerSecond actualBandwidth, 
            DurationMs bufferDuration,
            DurationMs downloadTime)
        {
            if(m_initializing) {
                // set reasonable starting conditions based on the last download
                m_subchannel = getMaxSubchannelBelowBitrate(lastSubchannel);
                m_BWt = lastSubchannel;
                m_BWtavg = lastSubchannel;
                m_initializing = false;
                m_Tt = chunkDuration;
            }

            LOG_MESSAGE(legacy_abr::porting::string("PANDA r[n-1]=") + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(lastSubchannel)
                + " d=" + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(chunkDuration/1000.0f)
                + " BWa=" + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(actualBandwidth/1000000.0f)
                + " B=" + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(bufferDuration/1000.0f)
                + " T=" + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(downloadTime/1000.0f));

            SubchannelBitrateAndLabel lowestBitrate = getMaxSubchannelBelowBitrate(0);

            DurationMs Tactual = porting::max(downloadTime,m_Tt);
            
            // PANDA algorithm
            BitsPerSecond BWt = estimation(actualBandwidth, Tactual, chunkDuration);

            // prevent target BW dropping too low
            if(BWt < static_cast<BitsPerSecond>(lowestBitrate.first/(1-e))) {
                BWt = static_cast<BitsPerSecond>(lowestBitrate.first/(1-e));
            }

            BitsPerSecond BWtavg = smoothing(Tactual, BWt, chunkDuration);

            SubchannelBitrateAndLabel r = quantization(BWtavg);
            DurationMs Tt = scheduling(chunkDuration, bufferDuration, BWtavg, r.first);
            
            LOG_MESSAGE(legacy_abr::porting::string("PANDA BWtavg=") + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(BWtavg));
            // record state for next iteration of algorithm
            m_BWt = BWt;
            m_BWtavg = BWtavg;
            m_subchannel = r;
            m_Tt = Tt;
            
            return SubchannelLabelAndInterRequestDelay(r.second, Tt);
        }
    private:
        BitsPerSecond estimation(BitsPerSecond BWa, DurationMs T, DurationMs d) {
            if (0 == d) {
                d = defaultSegmentDurationMs;
            }
            return static_cast<BitsPerSecond>(m_BWt + K * T/d * (w - legacy_abr::porting::max<BitsPerSecond>(0, m_BWt - BWa + w)) + 0.5f);
        }
        BitsPerSecond smoothing(DurationMs T, BitsPerSecond BWt, DurationMs d) {
            if (0 == d) {
                d = defaultSegmentDurationMs;
            }
            return static_cast<BitsPerSecond>(m_BWtavg - a * T/d * (m_BWtavg - BWt) + 0.5f);
        }
        SubchannelBitrateAndLabel quantization(BitsPerSecond BWtavg) {
            SubchannelBitrateAndLabel r_up = getMaxSubchannelBelowBitrate(static_cast<BitsPerSecond>(((1-e) * BWtavg) + 0.5f));
            SubchannelBitrateAndLabel r_down = getMaxSubchannelBelowBitrate(static_cast<BitsPerSecond>(static_cast<float>(BWtavg) + 0.5f));
            if(m_subchannel.first < r_up.first) {
                return r_up;
            } else if(m_subchannel.first <= r_down.first) {
                return m_subchannel;
            } else {
                return r_down;
            }
        }
        DurationMs scheduling(DurationMs d, DurationMs B, BitsPerSecond BWtavg, BitsPerSecond r) {
            if (0 == BWtavg) {
                return 0;
            }
            return static_cast<DurationMs>(porting::max(0.0f, d * r / BWtavg + b * (B - B0 + d) + 0.5f));
        }

        SubchannelBitrateAndLabel getMaxSubchannelBelowBitrate(BitsPerSecond bitrate) {
            SubchannelBitrateAndLabel result;
            if(!m_subchannels.empty()) {
                porting::vector<SubChannel>::const_iterator chan = m_subchannels.begin();
                BitsPerSecond chanBitrate = porting::max(chan->getObservedBitrate(), chan->getLabelledBitrateAsbps());
                result.first = chanBitrate;
                result.second = chan->getLabelledBitrate();
                ++chan;
                while(chan != m_subchannels.end()) {
                    chanBitrate = porting::max(chan->getObservedBitrate(), chan->getLabelledBitrateAsbps());
                    if(chanBitrate <= bitrate) {
                        result.first = chanBitrate;
                        result.second = chan->getLabelledBitrate();
                    } else {
                        break;
                    }
                    ++chan;
                }
            }
            return result;
        }

        /// sorted Subchannel information owned by BandwidthPolicy
        const porting::vector<SubChannel>& m_subchannels;
        
        /// Flag to set inital conditions after a reset
        Primitive<bool, true> m_initializing;

        // PANDA values from previous download
        Primitive<BitsPerSecond> m_BWt;
        Primitive<BitsPerSecond> m_BWtavg;
        SubchannelBitrateAndLabel m_subchannel;
        DurationMs m_Tt;

        // PANDA constants
        const BitsPerSecond w;
        const float K;
        const DurationMs B0;
        const float a;
        const float e;
        const float b;

        // Default Segment Duration - used in case d = 0
        const DurationMs defaultSegmentDurationMs;
    };
} // namespace abr

#endif
