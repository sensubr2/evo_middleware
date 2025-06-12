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
 * $Id$
 */

#include "BandwidthPolicySnooper.h"

namespace abr {
namespace stubs {

BandwidthPolicySnooper::BandwidthPolicySnooper(BaseSystemCounter &systemCounter, 
                                 deliverer::DeliveryClock &deliveryClock, 
                                 const ABR_SESSION_CONFIG &config,
                                 Callback &callback) 
: abr::BandwidthPolicy(systemCounter, deliveryClock, config, m_abrCallbacks)
, m_callback(callback) {
}

abr::SubChannel BandwidthPolicySnooper::getSubchannel(const bool channelChanged, const abr::SegmentCount &segmentCount, DurationMs &targetInterRequestTime) {
    //Get in here and notify the tester that the sub channel has been requested (this is a good point to capture stats).
    m_callback.snoopedSubchannelRequested();
    return abr::BandwidthPolicy::getSubchannel(channelChanged, segmentCount, targetInterRequestTime);
}

void BandwidthPolicySnooper::setBufferDurationMs(const DurationMs bufferDuration, const DurationMs pendingToRemove) {
    m_callback.snoopedSetBufferDuration(bufferDuration);
    abr::BandwidthPolicy::setBufferDurationMs(bufferDuration, pendingToRemove);
}

} //namespace stubs
} //namespace abr

