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
 * $Id: IsSigned.h 5126 2012-10-05 12:26:38Z PittG $
 */
#ifndef ISSIGNED_H 
#define ISSIGNED_H

namespace legacy_abr {

/**
 * Compile time construct to indicate if a type is signed.
 * @param ValueType The type to check if signed.
 */
template<typename ValueType>
struct IsSigned {
    enum {
        /// Flag indicating if ValueType is signed.
        VALUE = static_cast<int>(static_cast<ValueType>(-1) < 0)
    };
};

} // namespace abr

#endif



