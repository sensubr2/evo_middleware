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

#include "SetRequestTimeoutExpectation.h"

namespace abr {
namespace test {

SetRequestTimeoutExpectation::SetRequestTimeoutExpectation(const unsigned long timeout)
: m_timeout(timeout) {
}

SetRequestTimeoutExpectation::~SetRequestTimeoutExpectation() {
}

bool operator == (const SetRequestTimeoutExpectation &l, const SetRequestTimeoutExpectation &r) {
    return l.m_timeout == r.m_timeout;
}

std::string SetRequestTimeoutExpectation::describe() const {
    char tmp[8];
    std::string r(::_itoa(m_timeout, tmp, 10));
    return r;
}

} //namespace test
} //namespace abr

