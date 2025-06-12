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
#ifndef BITLENGTHPREDICATE_H
#define BITLENGTHPREDICATE_H

namespace legacy_abr {

/**
 * A simple predicate class that returns true until a given bit length has 
 * passed between the first and last call in a parser.
 */
template<typename ParserType>
class BitLengthPredicate {
public:
	/**
	 * Constructor taking a parser to work with.
	 * @param parser The parser to work with.
	 */
	explicit BitLengthPredicate(const ParserType &parser);

	/**
	 * Sets the target number of bits to ensure have been consumed.
	 * @param targetBits The number of bits to consume.
	 * @return Always returns true, indicating success.
	 */
	bool setTargetBits(const int targetBits);

	/**
	 * Predicate function.
	 * @return True if the predicate was able to complete successfully (i.e. there was sufficient data).
	 */
	bool operator()();
private:
	/** If the predicate has been called before. */
	bool m_isInitialized;

	/** The start bit recorded on first call. */
	int m_startBit;

	/** The number of target bits set to consume from the parser. */
	int m_targetBits;

	/** The parser to work with. */
	const ParserType &m_parser;
};

} // namespace abr

#include "BitLengthPredicateInline.h"

#endif
