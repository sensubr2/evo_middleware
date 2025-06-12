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
#ifndef SEGMENTIDANDOFFSETMSDETAILINLINE_H
#define SEGMENTIDANDOFFSETMSDETAILINLINE_H

#include "SegmentIdAndOffsetMs.h"

namespace legacy_abr{
    
template<typename ImplType, typename T>
SegmentIdAndOffsetMsBaseType<ImplType, T>::SegmentIdAndOffsetMsBaseType(SegmentIdAndOffsetMs &owner, T value)
:m_owner(owner),
m_value(value)
{
}

template<typename ImplType, typename T>
ImplType& SegmentIdAndOffsetMsBaseType<ImplType, T>::operator +=(const T value) {
    m_owner.add(value);
    return *static_cast<ImplType*>(this);
}

template<typename ImplType, typename T>
ImplType& SegmentIdAndOffsetMsBaseType<ImplType, T>::operator -=(const T value) {
    m_owner.subtract(value);
    return *static_cast<ImplType*>(this);
}

template<typename ImplType, typename T>
SegmentIdAndOffsetMsBaseType<ImplType, T>::operator T() const {
    return m_value;    
}

template<typename ImplType, typename T>
SegmentIdAndOffsetMsBaseType<ImplType, T>& SegmentIdAndOffsetMsBaseType<ImplType, T>::operator=(const SegmentIdAndOffsetMsBaseType<ImplType, T> &r) {
    m_value = r.m_value;
    return *this;
}

template<typename ImplType, typename T>
SegmentIdAndOffsetMsBaseType<ImplType, T>::SegmentIdAndOffsetMsBaseType(const SegmentIdAndOffsetMsBaseType<ImplType, T> &r):
m_owner(r.m_owner),
m_value(r.m_value) {
}

}//abr

#endif
