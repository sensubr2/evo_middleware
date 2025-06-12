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
#ifndef BITLENGTHPREDICATEINLINE_H
#define BITLENGTHPREDICATEINLINE_H

#include "BitLengthPredicate.h"

/**
 * Implementation of inline methods of BitLengthPredicate.
 */
namespace legacy_abr {

template<typename ParserType>
BitLengthPredicate<ParserType>::BitLengthPredicate(const ParserType &parser) :
	m_isInitialized(false),
	m_startBit(0),
	m_targetBits(0),
	m_parser(parser) {
}

template<typename ParserType>
bool BitLengthPredicate<ParserType>::setTargetBits(const int targetBits) {
  m_targetBits = targetBits;
  return true;
}

template<typename ParserType>
bool BitLengthPredicate<ParserType>::operator()() {
	if (!m_isInitialized) {
		m_startBit = m_parser.getCurrentOffset();
		m_isInitialized = true;
	}

	return m_startBit + m_targetBits > m_parser.getCurrentOffset();
}

} // namespace abr

#endif
