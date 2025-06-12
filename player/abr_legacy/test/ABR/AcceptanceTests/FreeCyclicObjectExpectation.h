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

#ifndef __FREE_CYCLIC_OBJECT_EXPECTATION_H__
#define __FREE_CYCLIC_OBJECT_EXPECTATION_H__

#include "Expectation.h"

namespace abr {
namespace test {

DECLARE_EXPECTATION(FreeCyclicObjectExpectation, AbrFreeCyclicObjectData) {
public:
    FreeCyclicObjectExpectation(const ABR_CIRCULAR_BUFFER_ENTRY &entry);
    ~FreeCyclicObjectExpectation();
    friend bool operator == (const FreeCyclicObjectExpectation &l, const FreeCyclicObjectExpectation &r);
    virtual std::string describe() const;
private:
    ABR_CIRCULAR_BUFFER_ENTRY m_data;
};

} //namespace test
} //namespace abr

#endif //__FREE_CYCLIC_OBJECT_EXPECTATION_H__
