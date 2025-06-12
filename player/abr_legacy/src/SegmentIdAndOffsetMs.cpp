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

#include "SegmentIdAndOffsetMs.h"

namespace legacy_abr {

SegmentId::SegmentId(SegmentIdAndOffsetMs &owner, const unsigned long value) : SegmentIdAndOffsetMsBaseType<SegmentId, unsigned long>(owner, value)
{
}

OffsetMs::OffsetMs(SegmentIdAndOffsetMs &owner, const long value) : SegmentIdAndOffsetMsBaseType<OffsetMs, long>(owner, value)
{
}

#ifdef WIN32
// Disable warning C4355: 'this' used in base member initializer list.
#pragma warning( disable: 4355 )
#endif

SegmentIdAndOffsetMs::SegmentIdAndOffsetMs(const unsigned long segmentDurationMs) :
    m_segmentId(SegmentId(*this)),
    m_offsetMs(OffsetMs(*this)),
    m_segmentDurationMs(segmentDurationMs) {
}

SegmentIdAndOffsetMs::SegmentIdAndOffsetMs(const porting::uint64_t offsetMs, const unsigned long segmentDurationMs) :
    m_segmentId(SegmentId(*this, static_cast<unsigned long>(offsetMs/segmentDurationMs))),
    m_offsetMs(OffsetMs(*this, static_cast<long>(offsetMs % segmentDurationMs))),
    m_segmentDurationMs(segmentDurationMs) {
}

SegmentIdAndOffsetMs::SegmentIdAndOffsetMs(const unsigned long segmentId, const long offsetMs, const unsigned long segmentDurationMs) :
    m_segmentId(SegmentId(*this, (offsetMs % static_cast<long>(segmentDurationMs) < 0) ? segmentId + (offsetMs/static_cast<long>(segmentDurationMs)) -1 : segmentId + (offsetMs/static_cast<long>(segmentDurationMs)))),
    m_offsetMs(OffsetMs(*this, (offsetMs % static_cast<long>(segmentDurationMs) < 0) ? (static_cast<long>(segmentDurationMs) + (offsetMs % static_cast<long>(segmentDurationMs))): offsetMs % static_cast<long>(segmentDurationMs))),
    m_segmentDurationMs(segmentDurationMs)
{
}

porting::uint64_t SegmentIdAndOffsetMs::toMilliseconds() const {
    porting::uint64_t totalOffsetMs = (static_cast<porting::uint64_t>(m_segmentId) * m_segmentDurationMs) + m_offsetMs;
    return totalOffsetMs;
}

void SegmentIdAndOffsetMs::add(const unsigned long segmentOffset) {
    m_segmentId.m_value += segmentOffset;

}

void SegmentIdAndOffsetMs::add(const long offset) {
    SegmentIdAndOffsetMs result = *this + offset;
    *this = result;
}

void SegmentIdAndOffsetMs::subtract(const unsigned long segmentOffset) {
        m_segmentId.m_value -= segmentOffset;
}

void SegmentIdAndOffsetMs::subtract(const long offset) {
    SegmentIdAndOffsetMs result = *this - offset;
    *this = result;
}

bool operator<(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r) {

    return static_cast<porting::uint64_t>(l.toMilliseconds())
        < static_cast<porting::uint64_t>(r.toMilliseconds());
}

bool operator>(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r) {
    return static_cast<porting::uint64_t>(l.toMilliseconds())
        > static_cast<porting::uint64_t>(r.toMilliseconds());
}

#ifdef WIN32
#pragma warning( disable: 4244 )
#endif

SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &v, const porting::int64_t &distanceMs) {

    SegmentIdAndOffsetMs tempInfo(v);
    tempInfo.m_offsetMs.m_value += distanceMs % static_cast<long>(tempInfo.m_segmentDurationMs);
    if(tempInfo.m_offsetMs.m_value > static_cast<long>(v.m_segmentDurationMs)) {
        tempInfo.m_offsetMs.m_value -= v.m_segmentDurationMs;
        ++tempInfo.m_segmentId.m_value;
    }

    tempInfo.m_segmentId.m_value += distanceMs / static_cast<long>(tempInfo.m_segmentDurationMs);
    return tempInfo;
}


SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r) {

    SegmentIdAndOffsetMs tempInfo(l);
    tempInfo.m_segmentId.m_value += r.toMilliseconds() / tempInfo.m_segmentDurationMs;
    tempInfo.m_offsetMs.m_value += r.toMilliseconds() % tempInfo.m_segmentDurationMs;  
    return tempInfo;
}


SegmentIdAndOffsetMs operator-(const SegmentIdAndOffsetMs &v, const porting::uint64_t &distanceMs) {
    return SegmentIdAndOffsetMs(static_cast<porting::uint64_t>(v.toMilliseconds() - static_cast<porting::uint64_t>(distanceMs)), v.m_segmentDurationMs);
}

long operator-(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r) {
    return l.toMilliseconds() - r.toMilliseconds();
}

bool operator==(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r) {
    return l.toMilliseconds() == r.toMilliseconds();
}

} // abr

