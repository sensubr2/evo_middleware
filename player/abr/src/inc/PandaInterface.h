/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef PANDAINTERFACE_H
#define PANDAINTERFACE_H

#include "AbrCommon.h"
#include "SubChannel.h"

namespace abr {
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

        virtual void setTargetBuffer(DurationMs targetBufferLevel, bool isLive) =0;
        virtual DurationMs finaliseDecision() = 0;
        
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
} // namespace abr

#endif // PANDAINTERFACE_H
