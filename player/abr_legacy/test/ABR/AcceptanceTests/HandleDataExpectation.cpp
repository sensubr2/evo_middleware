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

#include "HandleDataExpectation.h"
#include "Sequence.h"

namespace abr {
namespace test {

HandleDataExpectation::HandleDataExpectation(const iso13818_1::PCR &pcr, const int packetCount)
: m_pcr(pcr)
, m_packetCount(packetCount) {
}

HandleDataExpectation::~HandleDataExpectation() {
}

bool operator == (const HandleDataExpectation &l, const HandleDataExpectation &r) {
    return l.m_packetCount == r.m_packetCount && l.m_pcr == r.m_pcr;
}

std::string HandleDataExpectation::describe() const {
    char tmp[64];
    ::sprintf(tmp, "%I64u: %u packets", m_pcr.getValue(), m_packetCount);
    return std::string(tmp);
}

void HandleDataExpectation::completed(Sequence *const sequence) const {
    Expectation::completed(sequence);
}

} //namespace test
} //namespace abr

