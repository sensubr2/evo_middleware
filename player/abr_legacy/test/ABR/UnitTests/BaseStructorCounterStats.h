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
#ifndef BASESTRUCTORCOUNTERSTATS_H
#define BASESTRUCTORCOUNTERSTATS_H

#include <vector>

namespace abr {

namespace porting {

namespace test {

/**
 * A struct to hold and compare call statistics.  Base implementation only 
 * holds state.
 */
struct BaseStructorCounterStats {
	/** An enumeration of the various stl callable functions. */
	enum CallType {
		m_defaultConstruct,
		m_valueConstruct,
		m_copyConstruct,
		m_destruct,
		m_assign
	};

	/** Counter for default constructor calls. */
	int m_defaultConstructCount;
	/** Counter for value constructor calls. */
	int m_valueConstructCount;
	/** Counter for copy constructor calls. */
	int m_copyConstructCount;
	/** Counter for destructor calls. */
	int m_destructCount;
	/** Counter for assignment operator calls. */
	int m_assignCount;
	/** Stores map of call ordering. */
	std::vector<CallType> m_callOrder;

protected:
	/**
	 * Construct base stats object.  Zero its members.
	 */
	BaseStructorCounterStats();
};

} // namespace test

} // namespace porting

} // namespace abr

#endif
