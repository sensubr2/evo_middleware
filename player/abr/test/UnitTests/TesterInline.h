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
#include "Tester.h"

#include <cassert>

namespace abr {

namespace porting {

namespace test {

template<typename RefType, typename ImplType, typename EqualityPolicy>
void Tester<RefType, ImplType, EqualityPolicy>::setReferenceStats() {
	m_refStats = StructorCounter<EqualityPolicy>::m_stats;
	StructorCounter<EqualityPolicy>::m_stats.reset();
}

template<typename RefType, typename ImplType, typename EqualityPolicy>
void Tester<RefType, ImplType, EqualityPolicy>::setImplStats() {
	m_implStats = StructorCounter<EqualityPolicy>::m_stats;
	StructorCounter<EqualityPolicy>::m_stats.reset();
}

} // namespace test

} // namespace porting

} // namespace abr

