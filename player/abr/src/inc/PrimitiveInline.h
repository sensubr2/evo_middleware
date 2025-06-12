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
#ifndef PRIMITIVEINLINE_H
#define PRIMITIVEINLINE_H

#include "Primitive.h"

template<typename T, T V>
Primitive<T, V>::Primitive() : m_storage(V) {
}

template<typename T, T V>
template<typename T2>
Primitive<T, V>::Primitive(const T2 &v) : m_storage(v) {
}

template<typename T, T V>
template<typename T2>
T &Primitive<T, V>::operator=(const T2 &v) {
    m_storage = v;
    return m_storage;
}

template<typename T, T V>
Primitive<T, V>::operator T&() {
    return m_storage;
}

template<typename T, T V>
Primitive<T, V>::operator const T&() const {
    return m_storage;
}

template<typename T, T V>
const T &Primitive<T, V>::value() const {
    return m_storage;
}

template<typename T, T V>
T &Primitive<T, V>::value() {
    return m_storage;
}

template<typename T, T V>
void Primitive<T, V>::initialise() {
    m_storage = V;
}

template<typename T, T V>
T Primitive<T, V>::defaultValue() {
    return V;
}
   
template<typename T, T V>
bool Primitive<T, V>::isDefault() const {
    return m_storage == V;
}

#endif

