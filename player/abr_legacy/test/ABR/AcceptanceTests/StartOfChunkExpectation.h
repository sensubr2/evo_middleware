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

#ifndef __START_OF_CHUNK_EXPECTATION_H__
#define __START_OF_CHUNK_EXPECTATION_H__

#include "Expectation.h"
#include "MockCallbacks.h"

namespace abr {
namespace test {

DECLARE_EXPECTATION(StartOfChunkExpectation, mockStartOfChunk) {
public:
    StartOfChunkExpectation(const ABR_CHUNK_INFO *const chunkInfo);
    ~StartOfChunkExpectation();
    friend bool operator == (const StartOfChunkExpectation &l, const StartOfChunkExpectation &r);
    virtual std::string describe() const;
private:
    const ABR_CHUNK_INFO *const m_chunkInfo;
};

} //namespace test
} //namespace abr

#endif //__START_OF_CHUNK_EXPECTATION_H__
