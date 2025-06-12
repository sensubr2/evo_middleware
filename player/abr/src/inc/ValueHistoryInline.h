/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef VALUEHISTORYINLINE_H
#define VALUEHISTORYINLINE_H

#include "ValueHistory.h"

#include "IntType.h"
#include "IsSigned.h"
#include "TypeSelect.h"

namespace abr {

/**
 * Helper function which clears to a minimum set of values using a given value.
 * @param T The container type.
 * @param IntT The integral type indicating the new container size.
 * @param c The container.
 * @param v The value to populate the container value with.
 */
template<typename T, typename IntT>
static inline void clearHelper(T &c, const typename T::value_type &v, IntT) {
    c.resize(IntT::VALUE);
    porting::fill(c.begin(), c.end(), v);
}

/**
 * Function overload which clears a container to contain zero values.
 * @param T The container type.
 * @param c The container.
 */
template<typename T>
static inline void clearHelper(T &c, const typename T::value_type &, IntType<0>) {
    c.clear();
}

template<typename ValueType, size_t maxValues, size_t minValues>
ValueHistory<ValueType, maxValues, minValues>::ValueHistory() {
    // This constructor can only be used where minValues == 0.
    CompilerAssertion<minValues == 0>();
}

template<typename ValueType, size_t maxValues, size_t minValues>
ValueHistory<ValueType, maxValues, minValues>::ValueHistory(const ValueType &defaultValue) : m_values(minValues, defaultValue) {
    // This constructor can only be used where minValues != 0.
    CompilerAssertion<minValues != 0>();
}

template<typename ValueType, size_t maxValues, size_t minValues>
bool ValueHistory<ValueType, maxValues, minValues>::add(const ValueType &v) {
    if (m_values.size() == maxValues) {
        m_values.pop_front();
    }

    m_values.push_back(v);

    return m_values.size() == maxValues;
}

template<typename ValueType, size_t maxValues, size_t minValues>
const ValueType &ValueHistory<ValueType, maxValues, minValues>::mostRecent(const ValueType &noSamplesValue) const {
    return empty() ? noSamplesValue : m_values.back();
}

template<typename ValueType, size_t maxValues, size_t minValues>
void ValueHistory<ValueType, maxValues, minValues>::clear(const ValueType defaultValue) {
    clearHelper(m_values, defaultValue, IntType<static_cast<int>(minValues)>());
}

template<typename ValueType, size_t maxValues, size_t minValues>
bool ValueHistory<ValueType, maxValues, minValues>::empty() const {
    return (minValues == 0) && m_values.empty();
}

template<typename ValueType, size_t maxValues, size_t minValues>
ValueType ValueHistory<ValueType, maxValues, minValues>::getAverage(const ValueType &noSamplesValue) const {
    typedef typename TypeSelect<IsSigned<ValueType>::VALUE, porting::int64_t, porting::uint64_t>::Type AccumulatorType;
    ValueType res = 
        static_cast<ValueType>(
            ((minValues == 0) && m_values.empty()) ?
                noSamplesValue : // Avoid divide by zero -- no samples.
                porting::accumulate(m_values.begin(), m_values.end(), static_cast<AccumulatorType>(0)) / m_values.size());

    return res;
}

} // namespace abr

#endif

