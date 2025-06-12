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
#ifndef STRUCTORCOUNTERINLINE_H
#define STRUCTORCOUNTERINLINE_H
#include "StructorCounter.h"

namespace abr {

namespace porting {

namespace test {

template<typename EqualityPolicy>
StructorCounterStats<EqualityPolicy> StructorCounter<EqualityPolicy>::m_stats;

template<typename EqualityPolicy>
StructorCounter<EqualityPolicy>::StructorCounter() : m_value(0) {
	++m_stats.m_defaultConstructCount;
	m_stats.m_callOrder.push_back(BaseStructorCounterStats::m_defaultConstruct);
}

template<typename EqualityPolicy>
StructorCounter<EqualityPolicy>::StructorCounter(int value) : m_value(value) {
	++m_stats.m_valueConstructCount;
	m_stats.m_callOrder.push_back(BaseStructorCounterStats::m_valueConstruct);
}

template<typename EqualityPolicy>
StructorCounter<EqualityPolicy>::StructorCounter(const StructorCounter &counter) : m_value(counter.m_value) {
	++m_stats.m_copyConstructCount;
	m_stats.m_callOrder.push_back(BaseStructorCounterStats::m_copyConstruct);
}

template<typename EqualityPolicy>
StructorCounter<EqualityPolicy>::~StructorCounter() {
	++m_stats.m_destructCount;
	m_stats.m_callOrder.push_back(BaseStructorCounterStats::m_destruct);
}

template<typename EqualityPolicy>
StructorCounter<EqualityPolicy> &StructorCounter<EqualityPolicy>::operator=(const StructorCounter &value) {
	m_value = value.m_value;
	++m_stats.m_assignCount;
	m_stats.m_callOrder.push_back(BaseStructorCounterStats::m_assign);
	return *this;
}

template<typename T1, typename T2>
bool operator<(const StructorCounter<T1> &lvalue, const StructorCounter<T2> &rvalue) {
	return lvalue.m_value < rvalue.m_value;
}


template<typename T1, typename T2>
bool operator==(const StructorCounter<T1> &left, const StructorCounter<T2> &right) {
	return left.m_value == right.m_value;
}

template<typename T1, typename T2>
bool operator!=(const StructorCounter<T1> &left, const StructorCounter<T2> &right) {
	return !operator==(left, right);
}


} // namespace test

} // namespace porting

} // namespace abr

#endif
