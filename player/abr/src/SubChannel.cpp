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

namespace abr {

SubChannel::SubChannel() : 
    m_labelledBitrate(""), 
    m_labelledBitrateAsbps(1)
{
}

SubChannel::SubChannel(const porting::string &labelledBitrate, bool needsSeperateMetadata, bool firstInPlaylist) :
    m_labelledBitrate(labelledBitrate),
    m_stillNeedsMetadata(needsSeperateMetadata),
    m_startFromThis(firstInPlaylist) {
    m_labelledBitrateAsbps = Label::getBitrate(m_labelledBitrate);
}

SubChannel::SubChannel(const porting::string &labelledBitrate, int &horizontalRes,int &verticalRes,bool needsSeperateMetadata, bool firstInPlaylist) :
    m_labelledBitrate(labelledBitrate),
    m_horizontalResolution(horizontalRes),
    m_verticalResolution(verticalRes),
    m_stillNeedsMetadata(needsSeperateMetadata),
    m_startFromThis(firstInPlaylist){
    m_labelledBitrateAsbps = Label::getBitrate(m_labelledBitrate);
}

const porting::string &SubChannel::getLabelledBitrate() const {
   return m_labelledBitrate;
}

int SubChannel::getHorizontalResolution() const {
   return m_horizontalResolution;
}

int SubChannel::getVerticalResolution() const {
   return m_verticalResolution;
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

bool SubChannel::stillNeedsMetadata() const{
    return m_stillNeedsMetadata;
}

void SubChannel::setHasMetadata(){
    m_stillNeedsMetadata = false;
}

bool SubChannel::startFromThis() {
    return m_startFromThis;
}

} // namespace abr // LCOV_EXCL_LINE
