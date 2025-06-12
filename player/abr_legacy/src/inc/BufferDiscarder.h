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
#ifndef BUFFERDISCARDER_H
#define BUFFERDISCARDER_H

namespace legacy_abr {

/**
 * Discard some data from a buffer.
 */
template<typename ParserType>
class BufferDiscarder {
public:
        /**
         * Construct a new discarder to discard content from the given parser.
         * @param parser The parser to discard from.
         */
	explicit BufferDiscarder(ParserType &parser);

        /**
         * Mark the start of a discard point.
         * @return Always true.
         */
	bool markStart();

        /**
         * Mark the end of a discard point, discarding any extra bits to fulfil a given bitspan.
         * @param requiredBitSpan The number of bits to guarantee to consume between start and end point.
         * @return True if the discard was successful.
         */
	bool markEnd(const unsigned int requiredBitSpan);

private:
        /// The start offset bit from the start mark.
	unsigned int m_bitOffset;
        /// The parser to discard from.
	ParserType &m_parser;
};

} // namespace abr

#include "BufferDiscarderInline.h"

#endif
