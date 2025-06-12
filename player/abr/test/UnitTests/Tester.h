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
#ifndef TESTER_H
#define TESTER_H

#include "StructorCounter.h"
#include "StructorStatsChecks.h"

namespace abr {

namespace porting {

namespace test {

/**
 * Providing a simple way of testing a class implementation against a given 
 * @param RefType The reference STL type used for verification.
 * @param ImplType The implementation type being tested.
 */
template<typename RefType, typename ImplType, typename EqualityPolicy>
struct Tester {
	/** The reference type to compare against. */
	typedef RefType reference_type;

	/** The implementation being tested. */
	typedef ImplType implementation_type;

	/**
	 * Sets the reference struct counter statistics.
	 */
	void setReferenceStats();

	/**
	 * Sets the implementation struct counter statistics.
	 */
	void setImplStats();

	/** The reference stats to compare. */
	StructorCounterStats<EqualityPolicy> m_refStats;
	/** The implementation stats to compare. */
	StructorCounterStats<EqualityPolicy> m_implStats;
};

} // namespace test

} // namespace porting

} // namespace abr

#include "TesterInline.h"

#endif
