/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "PandaAlgorithm.h"
#include "PandaSettings.h"
#include <math.h>

namespace abr {

    /// Settings that will be used with the next session
    porting::mutex g_pandaSettingsMutex;
    PandaSettings g_activeVodPandaSettings = PandaSettings::getDefaultVod();
    PandaSettings g_activeLivePandaSettings = PandaSettings::getDefaultLive();

    PandaSettings PandaSettings::getDefaultVod() {
        return PandaSettings(1400000, 0.8f, 0.15f, 0.1f, 0.8f);
    }
    PandaSettings PandaSettings::getDefaultLive() {
        return PandaSettings(700000, 0.8f, 0.15f, 0.1f, 0.15f);
    }

    PandaSettings PandaSettings::getVod() {
        porting::mutex::scoped_lock lock(g_pandaSettingsMutex);
        return g_activeVodPandaSettings;
    }
    PandaSettings PandaSettings::getLive() {
        porting::mutex::scoped_lock lock(g_pandaSettingsMutex);
        return g_activeLivePandaSettings;
    }

    void TestSetPandaSettings(PandaSettingsOptions appliesTo, const PandaSettings& settings) {
        if(settings.validate()) {
            switch (appliesTo) {
            case PANDA_APPLY_ALL:
            {
                LOG_MILESTONE("Updating PANDA settings");
                porting::mutex::scoped_lock lock(g_pandaSettingsMutex);
                g_activeVodPandaSettings = settings;
                g_activeLivePandaSettings = settings;
            }
            break;
            case PANDA_APPLY_VOD:
            {
                LOG_MILESTONE("Updating PANDA VOD settings");
                porting::mutex::scoped_lock lock(g_pandaSettingsMutex);
                g_activeVodPandaSettings = settings;

            }
            break;
            case PANDA_APPLY_LIVE:
            {
                LOG_MILESTONE("Updating PANDA LIVE settings");
                porting::mutex::scoped_lock lock(g_pandaSettingsMutex);
                g_activeLivePandaSettings = settings;
            }
            break;
            }
        } else {
            LOG_ERROR("Not using updated PANDA settings, invalid settings");
        }
    }

    PandaSettings::PandaSettings()
        : _probeBandwidth(700000)
        , _probeConvergenceRate(0.7f)
        , _smoothingConvergenceRate(0.4f)
        , _upshiftSafetyMargin(0.1f)
        , _bufferConvergenceRate(0.3f)
    {}

    PandaSettings::PandaSettings(BitsPerSecond probeBandwidth,
                  float probeConvergenceRate,
                  float smoothingConvergenceRate,
                  float upshiftSafetyMargin,
                  float bufferConvergenceRate)
        : _probeBandwidth(probeBandwidth)
        , _probeConvergenceRate(probeConvergenceRate)
        , _smoothingConvergenceRate(smoothingConvergenceRate)
        , _upshiftSafetyMargin(upshiftSafetyMargin)
        , _bufferConvergenceRate(bufferConvergenceRate)
    {}

    porting::string PandaSettings::toString() const {
        porting::string settings;
        settings += porting::string("_probeBandwidth=") + porting::lexical_cast<porting::string>(_probeBandwidth) + ", ";
        settings += porting::string("_probeConvergenceRate=") + porting::lexical_cast<porting::string>(_probeConvergenceRate) + ", ";
        settings += porting::string("_smoothingConvergenceRate=") + porting::lexical_cast<porting::string>(_smoothingConvergenceRate) + ", ";
        settings += porting::string("_upshiftSafetyMargin=") + porting::lexical_cast<porting::string>(_upshiftSafetyMargin) + ", ";
        settings += porting::string("_bufferConvergenceRate=") + porting::lexical_cast<porting::string>(_bufferConvergenceRate);
        return settings;
    }

    bool PandaSettings::validate() const {
        bool ok = true;
        if(_probeBandwidth < 0) {
            ok = false;
        }
        if(_probeConvergenceRate <= 0 || _probeConvergenceRate >= 1) {
            ok = false;
        }
        if(_smoothingConvergenceRate <= 0 || _smoothingConvergenceRate >= 1) {
            ok = false;
        }
        if(_upshiftSafetyMargin <= 0 || _upshiftSafetyMargin >= 1) {
            ok = false;
        }
        if(_bufferConvergenceRate <= 0 || _bufferConvergenceRate >= 1) {
            ok = false;
        }
        return ok;
    }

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
    PandaAlgorithm::constants::constants(const PandaSettings& settings)
        : w(settings._probeBandwidth)
        , K(settings._probeConvergenceRate)
        , a(settings._smoothingConvergenceRate)
        , e(settings._upshiftSafetyMargin)
        , b(settings._bufferConvergenceRate)
    {}

    PandaAlgorithm::PandaAlgorithm(const porting::vector<SubChannel>& subchannels, const DurationMs& targetBufferLevel, const PandaSettings& settingsLive, const PandaSettings& settingsVod)
        : m_subchannels(subchannels)
        , m_initializing(true)
        , live(settingsLive)
        , vod(settingsVod)
        , current(&vod)
        , B0(targetBufferLevel)
        , defaultSegmentDurationMs(2000)
    {
        LOG_MILESTONE("PANDA settings are: targetBufferLevel=" + porting::lexical_cast<porting::string>(targetBufferLevel) + ", live: " + settingsLive.toString() + ", vod: " + settingsVod.toString());
    }

    void PandaAlgorithm::setTargetBuffer(DurationMs targetBufferLevel, bool isLive) {
        if (isLive != m_isLive) {
            m_initializing = true;
        }
        m_isLive = isLive;
        current = m_isLive ? &live : &vod;
        if (targetBufferLevel != B0) {
            LOG_MESSAGE("Updating targetBufferLevel from=" + porting::lexical_cast<porting::string>(B0) + " to=" + porting::lexical_cast<porting::string>(targetBufferLevel));
            B0 = targetBufferLevel;
        }
    }

    SubchannelLabelAndInterRequestDelay PandaAlgorithm::getNextBitrateAndDelay(
        BitsPerSecond lastSubchannel,
        DurationMs chunkDuration,
        BitsPerSecond actualBandwidth,
        DurationMs bufferDuration,
        DurationMs downloadTime)
    {
        if(m_initializing) {
            m_initializing = false;
            // set reasonable starting conditions based on the last download
            m_previousDownload.m_subchannel = getMaxSubchannelBelowBitrate(lastSubchannel);
            m_previousDownload.m_BWt = actualBandwidth;
            m_previousDownload.m_BWtavg = actualBandwidth;
            m_previousDownload.m_Tt = 0;
            m_unfinalisedState = m_previousDownload;
        }

        LOG_MESSAGE(porting::string("PANDA (") + (m_isLive ? "live" : "vod") + ") r[n-1]=" + porting::lexical_cast<porting::string>(lastSubchannel)
            + " d=" + porting::lexical_cast<porting::string>(static_cast<double>(chunkDuration)/1000.0)
            + " BWa=" + porting::lexical_cast<porting::string>(static_cast<double>(actualBandwidth)/1000000.0)
            + " B=" + porting::lexical_cast<porting::string>(static_cast<double>(bufferDuration)/1000.0)
            + " T=" + porting::lexical_cast<porting::string>(static_cast<double>(downloadTime)/1000.0));

        SubchannelBitrateAndLabel lowestBitrate = getMaxSubchannelBelowBitrate(0);

        DurationMs Tactual = downloadTime;

        LOG_LOW("Tactual using value " + porting::lexical_cast<porting::string>(Tactual));

        // PANDA algorithm
        BitsPerSecond BWt = estimation(actualBandwidth, Tactual, chunkDuration);
        LOG_LOW("BWt post estimation= " + porting::lexical_cast<porting::string>(BWt));

        const BitsPerSecond minUsefulBitrate = static_cast<BitsPerSecond>(static_cast<double>(lowestBitrate.first) * (1 - current->e));
        // prevent target BW dropping too low
        if(BWt < minUsefulBitrate) {
            BWt = minUsefulBitrate;
            LOG_LOW("Adjusting BWt to " + porting::lexical_cast<porting::string>(BWt) + " as it was too low to be useful");
        }

        BitsPerSecond BWtavg = smoothing(Tactual, BWt, chunkDuration);
        if(BWtavg < minUsefulBitrate) {
            BWtavg = minUsefulBitrate;
            LOG_LOW("Adjusting BWt to " + porting::lexical_cast<porting::string>(BWtavg) + " as it was too low to be useful");
        }

        SubchannelBitrateAndLabel r = quantization(BWtavg);
        DurationMs Tt = scheduling(chunkDuration, bufferDuration, BWtavg, r.first);

        LOG_MESSAGE(porting::string("PANDA BWt=" + porting::lexical_cast<porting::string>(BWt)
            + " BWtavg=") + porting::lexical_cast<porting::string>(BWtavg)
            + " BWa=" + porting::lexical_cast<porting::string>(actualBandwidth)
            + " Tt=" + porting::lexical_cast<porting::string>(Tt));
        // record state for next iteration of algorithm
        m_unfinalisedState.m_BWt = BWt;
        m_unfinalisedState.m_BWtavg = BWtavg;
        m_unfinalisedState.m_subchannel = r;
        m_unfinalisedState.m_Tt = Tt;

        return SubchannelLabelAndInterRequestDelay(r.second, Tt);
    }

    DurationMs PandaAlgorithm::finaliseDecision() {
        m_previousDownload = m_unfinalisedState;
        return m_unfinalisedState.m_Tt;
    }

    BitsPerSecond PandaAlgorithm::estimation(BitsPerSecond BWa, DurationMs T, DurationMs d) {
        if (0 == d) {
            d = defaultSegmentDurationMs;
        }
        const BitsPerSecond lastBWt = m_previousDownload.m_BWt;
        
        float probeFactor = ((current->K * static_cast<float>(d)) / static_cast<float>(T)); // this differs from the original PANDA paper, which uses ((current->K * T) / d), where T is the actual delay between this download and the previous one. The formula was changed, as in some cases PANDA would not recover after a bandwidth drop (DE3791).
        LOG_LOW("Estimation: lastBWt=" + porting::lexical_cast<porting::string>(lastBWt) + ", BWa=" + porting::lexical_cast<porting::string>(BWa) + ", T=" + porting::lexical_cast<porting::string>(T) + ", d=" + porting::lexical_cast<porting::string>(d) + ", probeFactor=" + porting::lexical_cast<porting::string>(probeFactor));
        BitsPerSecond BWt = static_cast<BitsPerSecond>(
            static_cast<double>(lastBWt)
            + probeFactor * static_cast<double>(
                current->w - porting::max<BitsPerSecond>(0, lastBWt - BWa + current->w)
                )
            + 0.5f);

        if (BWt <= 0) {
            // This adjustment deviates from the original PANDA algorithm.
            // Set the estimation to the actual bandwidth.
            LOG_LOW("Estimation: replacing BWt=" + porting::lexical_cast<porting::string>(BWt) + " with BWa=" + porting::lexical_cast<porting::string>(BWa));
            BWt = BWa;
        }
        return BWt;
    }
    BitsPerSecond PandaAlgorithm::smoothing(DurationMs T, BitsPerSecond BWt, DurationMs d) {
        if (0 == d) {
            d = defaultSegmentDurationMs;
        }
        const BitsPerSecond lastBWtavg = m_previousDownload.m_BWtavg;
        float smoothFactor = ((current->a * static_cast<float>(T)) / static_cast<float>(d));
        if (lastBWtavg - BWt > current->w) {
            // if it looks like the smoothed average is more than the probe bandwidth above the latest measured bandwidth, converge faster
            // if the bandwidth is falling, prefer less history, if rising prefer more history in EWMA
            smoothFactor *= 3;
        }
        LOG_LOW("Smoothing: lastBWtavg=" + porting::lexical_cast<porting::string>(lastBWtavg) + ", a=" + porting::lexical_cast<porting::string>(current->a) + ", smoothFactor=" + porting::lexical_cast<porting::string>(smoothFactor));
        BitsPerSecond smoothedBW = static_cast<BitsPerSecond>(static_cast<double>(lastBWtavg) - smoothFactor * static_cast<double>(lastBWtavg - BWt) + 0.5f);
        if (smoothedBW <= 0) {
            // This adjustment deviates from the original PANDA algorithm.
            // Set the estimation to the actual bandwidth.
            LOG_LOW("Smoothing: replacing smoothedBW=" + porting::lexical_cast<porting::string>(smoothedBW) + " with BWt=" + porting::lexical_cast<porting::string>(BWt));
            smoothedBW = BWt;
        }
        return smoothedBW;
    }
    PandaAlgorithm::SubchannelBitrateAndLabel PandaAlgorithm::quantization(BitsPerSecond BWtavg) {
        SubchannelBitrateAndLabel r_up = getMaxSubchannelBelowBitrate(static_cast<BitsPerSecond>(((1 - current->e) * static_cast<double>(BWtavg)) + 0.5f));
        SubchannelBitrateAndLabel r_down = getMaxSubchannelBelowBitrate(BWtavg);
        if(m_previousDownload.m_subchannel.first < r_up.first) {
            return r_up;
        } else if(m_previousDownload.m_subchannel.first <= r_down.first) {
            return m_previousDownload.m_subchannel;
        } else {
            return r_down;
        }
    }
    DurationMs PandaAlgorithm::scheduling(DurationMs d, DurationMs B, BitsPerSecond BWtavg, BitsPerSecond r) {
        LOG_LOW("Scheduling: d=" + porting::lexical_cast<porting::string>(d) + " B=" + porting::lexical_cast<porting::string>(B)
            + " BWtavg=" + porting::lexical_cast<porting::string>(BWtavg) + " r=" + porting::lexical_cast<porting::string>(r));
        if (BWtavg <= 0) {
            return 0;
        }
        const float delayMs = static_cast<float>(static_cast<double>(d * r) / static_cast<double>(BWtavg)) + (current->b * static_cast<float>(B - B0 + d));
        LOG_LOW("Pre-clamped delay: " + porting::lexical_cast<porting::string>(delayMs));
        // clamp within range [0, Remaining Buffer - Segment Duration)
        // Delaying more than the remaining buffer is a bad idea
        return porting::max(DurationMs(0), porting::min(static_cast<DurationMs>(delayMs + 0.5f), B - d));
    }

    PandaAlgorithm::SubchannelBitrateAndLabel PandaAlgorithm::getMaxSubchannelBelowBitrate(BitsPerSecond bitrate) {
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

    PandaAlgorithm::StateInfo::StateInfo() {
        m_subchannel.first = 0;
    }

    PandaAlgorithm::StateInfo::StateInfo(const PandaAlgorithm::StateInfo& o)
        : m_BWt(o.m_BWt)
        , m_BWtavg(o.m_BWtavg)
        , m_subchannel(o.m_subchannel.first, o.m_subchannel.second)
        , m_Tt(o.m_Tt)
    {
    }

    PandaAlgorithm::StateInfo& PandaAlgorithm::StateInfo::operator=(const PandaAlgorithm::StateInfo& o) {
        m_BWt = o.m_BWt;
        m_BWtavg = o.m_BWtavg;
        m_subchannel = o.m_subchannel;
        m_Tt = o.m_Tt;
        return *this;
    }

} // namespace abr // LCOV_EXCL_LINE
