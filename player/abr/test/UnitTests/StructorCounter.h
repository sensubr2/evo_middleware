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
#ifndef STRUCTORCOUNTER_H
#define STRUCTORCOUNTER_H

#include "StructorCounterStats.h"

namespace abr {

namespace porting {

namespace test {

/**
 * A simple class which counts constructor, destructor and assignment calls
 * and records their ordering.
 * @param EqualityPolicy The policy to apply to test for equality in structor calls.
 */
template<typename EqualityPolicy>
class StructorCounter {
public:
	/** A typedef for the equality policy type. */
	typedef EqualityPolicy EqualityPolicyType;

	/**
	 * Counts a call to the default constructor.
	 */
	StructorCounter();

	/**
	 * Counts a call to the value based constructor.  Only callable by the user.
	 * @param value A value for this class.
	 */
	explicit StructorCounter(const int value);

	/**
	 * Counts a call to the copy constructor.
	 * @param counter The operand.
	 */
	StructorCounter(const StructorCounter &counter);

	/**
	 * Counts a call to the destructor.
	 */
	~StructorCounter();

	/**
	 * Counts a call to the assignment operator.
	 * @param other The rvalue to assign.
	 */
	StructorCounter &operator=(const StructorCounter &rvalue);

	/** A value for this class so we can identify it. */
	int m_value;

	/** Statistics for this class. */
	static StructorCounterStats<EqualityPolicy> m_stats;
};

template<typename T1, typename T2>
bool operator<(const StructorCounter<T1> &lvalue, const StructorCounter<T2> &rvalue);

template<typename T1, typename T2>
bool operator==(const StructorCounter<T1> &, const StructorCounter<T2> &);

template<typename T1, typename T2>
bool operator!=(const StructorCounter<T1> &, const StructorCounter<T2> &);

} // namespace test

} // namespace porting

} // namespace abr

#include "StructorCounterInline.h"

#endif
