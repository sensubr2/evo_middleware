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
#include "StreamReferencePoint.h"

namespace legacy_abr {

StreamReferencePoint::StreamReferencePoint(const StreamReferencePoint &other)  :
    m_referenceSegment(other.m_referenceSegment),
    m_referencePcr(other.m_referencePcr) {
}

StreamReferencePoint &StreamReferencePoint::operator=(StreamReferencePoint &other) {
    m_referenceSegment = other.m_referenceSegment;
    m_referencePcr = other.m_referencePcr;
    return *this;
}

void StreamReferencePoint::setReferenceSegmentAndStartPcr(const unsigned long referenceSegment, const legacy_iso13818_1::PCR &referencePcr) {
    porting::mutex::scoped_lock detailLock(m_detailMutex);
    m_referenceSegment = referenceSegment;
    m_referencePcr = referencePcr;
    static_cast<porting::condition&>(m_detailPublicationCondition).notify_all();
}

void StreamReferencePoint::reset() {
    porting::mutex::scoped_lock detailLock(m_detailMutex);
    m_referencePcr.invalidate();
    m_referenceSegment = PositionResolutionData::m_firstTunedSegmentNumberNotSet;
}

bool StreamReferencePoint::isReferencePointSet() const {
    porting::mutex::scoped_lock detailLock(m_detailMutex);
    return m_referencePcr.isValid();
}

unsigned long StreamReferencePoint::getReferenceSegment() const {
    porting::mutex::scoped_lock detailLock(m_detailMutex);
    while (m_referenceSegment == PositionResolutionData::m_firstTunedSegmentNumberNotSet) {
        static_cast<porting::condition&>(m_detailPublicationCondition).wait(detailLock);
    }
    return m_referenceSegment;
}

legacy_iso13818_1::PCR StreamReferencePoint::getReferencePcr() const {
    porting::mutex::scoped_lock detailLock(m_detailMutex);
    while (!m_referencePcr.isValid()) {
        static_cast<porting::condition&>(m_detailPublicationCondition).wait(detailLock);
    }
    return m_referencePcr;
}

} // namespace legacy_abr
