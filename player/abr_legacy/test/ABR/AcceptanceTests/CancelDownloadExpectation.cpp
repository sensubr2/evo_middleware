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

#include "CancelDownloadExpectation.h"

namespace abr {
namespace test {

CancelDownloadExpectation::CancelDownloadExpectation() {
}

CancelDownloadExpectation::~CancelDownloadExpectation() {
}

bool operator == (const CancelDownloadExpectation &l, const CancelDownloadExpectation &r) {
    return true;
}

} //namespace test
} //namespace abr

