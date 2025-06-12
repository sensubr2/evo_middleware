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

#include "StatusCatcherExpectation.h"

namespace abr {
namespace test {

StatusCatcherExpectation::StatusCatcherExpectation(const int status) : m_status(status) {
}

StatusCatcherExpectation::~StatusCatcherExpectation() {
}

bool operator == (const StatusCatcherExpectation &l, const StatusCatcherExpectation &r) {
    return l.m_status == r.m_status;
}

std::string StatusCatcherExpectation::describe() const {
    char tmp[8];
    std::string r(::_ultoa(m_status, tmp, 10));
    return r;
}


} //namespace test
} //namespace abr

