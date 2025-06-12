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

#include "StartOfChunkExpectation.h"

namespace abr {
namespace test {

StartOfChunkExpectation::StartOfChunkExpectation(const ABR_CHUNK_INFO *const chunkInfo)
: m_chunkInfo(chunkInfo) {
}

StartOfChunkExpectation::~StartOfChunkExpectation() {
}

bool operator==(const StartOfChunkExpectation &l, const StartOfChunkExpectation &r) {
    return l.m_chunkInfo != 0 && r.m_chunkInfo != 0 || l.m_chunkInfo == 0 && r.m_chunkInfo == 0;
}

std::string StartOfChunkExpectation::describe() const {
    return m_chunkInfo != 0 ? "" : "missing";
}

} //namespace test
} //namespace abr

