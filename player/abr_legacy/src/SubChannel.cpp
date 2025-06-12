/*
 * Copyright (c) 2011: NDS Limited 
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

#include "SubChannel.h"
#include "LabelStreams.h"

namespace legacy_abr {

SubChannel::SubChannel() : 
    m_labelledBitrate(""), 
    m_labelledBitrateAsbps(1)
{
}

SubChannel::SubChannel(const porting::string &name, const BitsPerSecond bitrateMultiplier, const int canBeSelected) :
   m_canBeSelected(canBeSelected) {

    if (name.empty()) {
        m_labelledBitrate.clear();
        m_labelledBitrateAsbps = 0;
    } else {
        m_labelledBitrateAsbps = porting::lexical_cast<long>(name) * bitrateMultiplier;
        m_labelledBitrate = Label::fromBitrate(m_labelledBitrateAsbps);
    }
}

SubChannel::SubChannel(const porting::string &labelledBitrate, const int canBeSelected) :
    m_labelledBitrate(labelledBitrate),
    m_canBeSelected(canBeSelected) {
    m_labelledBitrateAsbps = Label::getBitrate(m_labelledBitrate);
}

SubChannel::SubChannel(const DEPRECATED_ABR_SUBCHANNEL_DETAIL &subChannelDetail, const BitsPerSecond bitrateMultiplier) :
    m_labelledBitrateAsbps(subChannelDetail._bitrate * bitrateMultiplier) {

    m_labelledBitrate = Label::fromBitrate(m_labelledBitrateAsbps);
}

const porting::string &SubChannel::getLabelledBitrate() const {
   return m_labelledBitrate;
}

BitsPerSecond SubChannel::getObservedBitrate() const {
    return m_observedTransferRates.getAverage(m_labelledBitrateAsbps);
}

void SubChannel::addObservedBitrate(const BitsPerSecond observedBitrate) {
    m_observedTransferRates.add(observedBitrate);
}


BitsPerSecond SubChannel::getLabelledBitrateAsbps() const {
    return m_labelledBitrateAsbps;
}

bool SubChannel::shouldOnlyUseIfLocal() const {
    return (m_canBeSelected & 0x2) == 0x2;
}
} //abr
