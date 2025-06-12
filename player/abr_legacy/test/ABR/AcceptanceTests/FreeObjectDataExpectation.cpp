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

#include "FreeObjectDataExpectation.h"

namespace abr {
namespace test {

FreeObjectDataExpectation::FreeObjectDataExpectation(const char *const data)
: m_data(data) {
}

FreeObjectDataExpectation::~FreeObjectDataExpectation() {
}

bool operator == (const FreeObjectDataExpectation &l, const FreeObjectDataExpectation &r) {
    return l.m_data == r.m_data;
}

std::string FreeObjectDataExpectation::describe() const {
    std::string r(m_data, m_data + 4);
    return r;
}

} //namespace test
} //namespace abr

