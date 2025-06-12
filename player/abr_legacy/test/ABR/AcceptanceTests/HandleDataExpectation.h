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

#ifndef __HANDLE_DATA_EXPECTATION_H__
#define __HANDLE_DATA_EXPECTATION_H__

#include "Expectation.h"
#include "MockCallbacks.h"
#include "PCR.h"

namespace abr {
namespace test {

DECLARE_EXPECTATION(HandleDataExpectation, mockHandleData) {
public:
    HandleDataExpectation(const iso13818_1::PCR &pcr, const int packetCount);
    ~HandleDataExpectation();
    friend bool operator == (const HandleDataExpectation &l, const HandleDataExpectation &r);
    virtual std::string describe() const;
    virtual void completed(Sequence *const sequence) const;
private:
    const iso13818_1::PCR m_pcr;
    const int m_packetCount;
};

} //namespace test
} //namespace abr

#endif //__HANDLE_DATA_EXPECTATION_H__
