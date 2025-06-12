/*
 * Copyright (c) 2012: NDS Limited 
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
#include "InitializationVector.h"

#include "StringOverlay.h"
#include "PortableObjects.h"

namespace abr {

namespace crypt {

InitializationVector::InitializationVector() : porting::vector<unsigned char>(0) {
}

InitializationVector::IvParseStatus InitializationVector::getParseStatus() const {
    return m_parseStatus;
}

porting::string InitializationVector::toString() const {
    porting::string hex_vector = "0x";

    for (porting::vector<unsigned char>::const_iterator it = begin();it !=end();++it) {
        char v[8] = "";
        porting::abr_sprintf(v,"%02x", int(*it));
        hex_vector+=v;
    }
    return hex_vector;
}

} // namespace crypt

} // namespace abr // LCOV_EXCL_LINE


