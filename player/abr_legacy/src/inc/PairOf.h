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
#ifndef PAIROF_H
#define PAIROF_H

#include "AbrCommon.h"

namespace legacy_abr {

/**
 * A pair of two values of the same type.
 * T is the type of both the left and right values held in the pair.
 */
template<typename T>
struct PairOf : public porting::pair<T, T> {
    /**
     * Construct a new pair.
     * @param v1 First value.
     * @param v2 Second value.
     */
    PairOf(const T &v1, const T &v2) : porting::pair<T, T>(v1, v2) {
    }
};

} // namespace abr

#endif // #ifdef PAIROF_H
