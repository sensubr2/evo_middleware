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
 * $Id: IntType.h 5126 2012-10-05 12:26:38Z PittG $
 */
#ifndef INTTYPE_H
#define INTTYPE_H

/**
 * Represent an int as a type.
 */
template<int v>
struct IntType {
    
    enum {
        /// Allow access to the types associated value.
        VALUE = v
    };
};

#endif

