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
#ifndef BUFFERDISCARDERINLINE_H
#define BUFFERDISCARDERINLINE_H

#include "BufferDiscarder.h"

namespace legacy_abr {

template<typename ParserType>
BufferDiscarder<ParserType>::BufferDiscarder(ParserType &parser) : m_bitOffset(0), m_parser(parser) {
}

template<typename ParserType>
bool BufferDiscarder<ParserType>::markStart() {
	m_bitOffset = m_parser.getCurrentOffset();
	return true;
}

template<typename ParserType>
bool BufferDiscarder<ParserType>::markEnd(const unsigned int requiredBitSpan) {
	const int bitsToDiscard = requiredBitSpan - (m_parser.getCurrentOffset() - m_bitOffset);

	bool ok = bitsToDiscard >= 0;

	if (bitsToDiscard > 0) {
		ok = m_parser.discard(bitsToDiscard);
	}

	return ok;
}

} // namespace abr


#endif
