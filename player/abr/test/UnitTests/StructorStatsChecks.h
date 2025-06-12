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
#ifndef STRUCTORSTATSCHECKS_H
#define STRUCTORSTATSCHECKS_H

#include "StructorCounterStats.h"

namespace abr {

namespace porting {

namespace test {

struct EndCheck {
	static bool equals(const BaseStructorCounterStats &left, const BaseStructorCounterStats &right) {
		return true;
	}
};

template<typename NextCheck = EndCheck>
struct CheckNoLeak {

	static bool equals(const BaseStructorCounterStats &left, const BaseStructorCounterStats &right) {
		
		const bool okay =
			constructBalanced(left) && constructBalanced(right);

		return okay && NextCheck::equals(left, right);
	}
private:
	static bool constructBalanced(const BaseStructorCounterStats &subject) {
		return 
			subject.m_defaultConstructCount +
			subject.m_valueConstructCount +
			subject.m_copyConstructCount ==
			subject.m_destructCount;
	}
};

template<typename NextCheck = EndCheck>
struct CheckCallCount {
	static bool equals(const BaseStructorCounterStats &left, const BaseStructorCounterStats &right) {
		const bool okay =
			left.m_defaultConstructCount == right.m_defaultConstructCount &&
			left.m_copyConstructCount == right.m_copyConstructCount &&
			left.m_destructCount == right.m_destructCount &&
			left.m_assignCount == right.m_assignCount;

		return okay && NextCheck::equals(left, right);
	}
};

template<typename NextCheck = EndCheck>
struct CheckCallOrdering {
	static bool equals(const BaseStructorCounterStats &left, const BaseStructorCounterStats &right) {
		const bool okay = left.m_callOrder == right.m_callOrder;

		return okay && NextCheck::equals(left, right);
	}
};

} // namespace test

} // namespace porting

} // namespace abr


#endif
