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
#include "SeekResponse.h"

namespace legacy_abr {

SeekResponse::SeekResponse() {
}

SeekResponse::SeekResponse(const long attainedSeekPosition, const DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, unsigned long seekSegmentId, const bool isVirtualLivePoint) :
	m_attainedSeekPosition(attainedSeekPosition),
	m_boundaryClipping(boundaryClipping),
	m_seekSegmentId(seekSegmentId),
    m_isVirtualLivePoint(isVirtualLivePoint) {
}

long SeekResponse::getAttainedSeekPosition() const {
	return m_attainedSeekPosition;
}

DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING SeekResponse::getBoundaryClipping() const {
	return m_boundaryClipping;
}

unsigned long SeekResponse::getSegmentId() const {
	return m_seekSegmentId;
}

bool SeekResponse::getIsVirtualLivePoint() const {
    return m_isVirtualLivePoint;
}

} // namespace legacy_abr

