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
#include "AssetDetail.h"
#include "SeekRequest.h"
#include "SeekResponse.h"
#include "DeliveryClock.h"

namespace legacy_abr {

AssetDetail::AssetDetail(const bool enableVirtualLivePoint):
    m_enableVirtualLivePoint(enableVirtualLivePoint) {
}

AssetDetail::AssetDetail(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& subchanCollection, const bool enableVirtualLivePoint):
    m_enableVirtualLivePoint(enableVirtualLivePoint),
    m_subChanCollection(subchanCollection) {
    sortSubchannelDetails();
}

porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& AssetDetail::getSubchannelDetails() {
    return m_subChanCollection;
}

const porting::vector<ExtMediaStreamData>& AssetDetail::getExtMediaList() const {
	return m_extMediaList;
}

void AssetDetail::setSubchannelDetails(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subchans){
    m_subChanCollection = subchans;
    sortSubchannelDetails();
}

void AssetDetail::getNonTransientData(NonTransientData &nonTransientData) const {
    // Do nothing. 
}

void AssetDetail::restoreNonTransientData(const NonTransientData &nonTransientData) {
    // Do nothing. 
}

void AssetDetail::waitForDeliveryModeChangeCompletion() {
    // Do nothing.  We don't block here.
}

bool AssetDetail::handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode) {
    // Do nothing.

    // We're only interested in listening for state changes, not implementing them.
    return true;
}

bool AssetDetail::isAtVirtualLivePoint() {
    return m_isAtVirtualLivePoint;
}

void AssetDetail::sortSubchannelDetails() {
    // sort the vector. stl sort ?
    for (porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::iterator it1 = m_subChanCollection.begin(); it1 != m_subChanCollection.end(); ++it1) {
        for (porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::iterator it2 = it1; it2 != m_subChanCollection.end(); ++it2) {
            if (it1->_bitrate > it2->_bitrate ) {
                DEPRECATED_ABR_SUBCHANNEL_DETAIL tmp = *it2;
                *it2 = *it1;
                *it1 = tmp;
            }
        }
    }

}

} // namespace legacy_abr
