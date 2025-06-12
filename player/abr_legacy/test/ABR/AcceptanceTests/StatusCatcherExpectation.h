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

#ifndef __STATUS_CATCHER_EXPECTATION_H__
#define __STATUS_CATCHER_EXPECTATION_H__

#include "Expectation.h"
#include "MockCallbacks.h"

namespace abr {
namespace test {

DECLARE_EXPECTATION(StatusCatcherExpectation, mockStatusCatcher) {
public:
    StatusCatcherExpectation(const int status);
    ~StatusCatcherExpectation();
    friend bool operator == (const StatusCatcherExpectation &l, const StatusCatcherExpectation &r);
    virtual std::string describe() const;
private:
    const int m_status;
};

} //namespace test
} //namespace abr

#endif //__STATUS_CATCHER_EXPECTATION_H__
