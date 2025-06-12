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
 * $Id: TypeSelect.h 5470 2012-11-29 16:27:08Z PittG $
 */
#ifndef TYPESELECT_H
#define TYPESELECT_H

/**
 * Compile time conditional type selection.
 * @param useFirst Conditional flag.
 * @param T1 Type to use if condition evaluates to 1.
 * @param T0 Type to use if condition evaluates to 0.
 */
template<bool useFirst, typename T1, typename T0>
struct TypeSelect {
    /// Expose type.
    typedef T1 Type;
};

/**
 * Partial specialisation of compile time type selection.
 * @see {TypeSelect<useFirst, T1, T0>
 */
template<typename T1, typename T0>
struct TypeSelect<false, T1, T0> {
    /// Expose type.
    typedef T0 Type;
};

#endif


