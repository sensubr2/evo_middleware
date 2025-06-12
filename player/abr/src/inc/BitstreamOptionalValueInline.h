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
#ifndef BITSTREAMOPTIONALVALUEINLINE_H
#define BITSTREAMOPTIONALVALUEINLINE_H

#include "BitstreamOptionalValue.h"

namespace bitstream {

template<typename T>
OptionalValue<T>::OptionalValue() : m_value() {
}

template<typename T>
OptionalValue<T>::OptionalValue(const OptionalValue<T> &r) {
    *this = r;
}

template<typename T>
T &OptionalValue<T>::operator=(const T &value) {
    m_value = value;
    m_valueIsSet = true;
    return m_value;
}

template<typename T>
OptionalValue<T> &OptionalValue<T>::operator=(const OptionalValue<T> &value) {
    if (this != &value) {
       *this = value.m_value;
       m_valueIsSet = value.m_valueIsSet;
    }
    return *this;
}

template<typename T>
void OptionalValue<T>::clear() {
    m_valueIsSet = false;
}

template<typename T>
void OptionalValue<T>::set() {
    m_valueIsSet = true;
}

template<typename T>
template<typename ParserType>
bool OptionalValue<T>::parse(ParserType &parser, bool isPresent) {
    bool ok = true;

    if (isPresent) {
        m_valueIsSet = true;
        ok = m_value->parse(parser);
    } else {
        m_valueIsSet = false;
    }

    return ok;
}

template<typename T>
const T *OptionalValue<T>::get() const {
    return m_valueIsSet ? &m_value : 0;
}

template<typename T>
const T *OptionalValue<T>::operator->() const {
    return m_valueIsSet ? &m_value : 0;   
}

template<typename T>
const T &OptionalValue<T>::operator*() const {
    return m_value;
}

template<typename T>
T *OptionalValue<T>::operator->() {
    return m_valueIsSet ? &m_value : 0;
}

template<typename T>
T &OptionalValue<T>::operator*() {
    return m_value;
}

template<typename T>
int OptionalValue<T>::getSizeBits() const {
    return m_valueIsSet ? m_value.totalSizeBits() : 0;
}

} // namespace bitstream

#endif

