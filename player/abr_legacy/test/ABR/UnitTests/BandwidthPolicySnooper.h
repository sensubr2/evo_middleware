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
 * $Id: BandwidthPolicySnooper.h 7678 2013-10-24 11:55:48Z rutlandp $
 */

#ifndef __BANDWIDTH_POLICY_STUB_H__
#define __BANDWIDTH_POLICY_STUB_H__

#include "BandwidthPolicy.h"
#include "SubChannel.h"

namespace abr {
namespace stubs {

class BandwidthPolicySnooper : public abr::BandwidthPolicy {
public:
    struct Callback {
        /**
         * Receive notification of a call to getSubchannel()
         */
        virtual void snoopedSubchannelRequested() = 0;
        /**
         *
         */
        virtual void snoopedSetBufferDuration(const DurationMs bufferDuration) = 0;
    };
    BandwidthPolicySnooper(BaseSystemCounter &systemCounter, deliverer::DeliveryClock &deliveryClock, const ABR_SESSION_CONFIG &config, bool demuxDeliveryMode, Callback &callback);
    virtual abr::SubChannel getSubchannel(const bool channelChanged, const abr::SegmentCount &segmentCount, DurationMs &targetInterRequestTime);
    virtual void setBufferDurationMs(const DurationMs bufferDuration, const DurationMs pendingToRemove);

    bool usedPandaAlgorithm() { return abr::BandwidthPolicy::usedPandaAlgorithm(); }
private:
    Callback &m_callback;
};

} //namespace stubs
} //namespace abr

#endif //__BANDWIDTH_POLICY_STUB_H__
