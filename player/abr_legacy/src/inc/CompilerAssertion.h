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
 * $Id: CompilerAssertion.h 5126 2012-10-05 12:26:38Z PittG $
 */
#ifndef COMPILERASSERTION_H
#define COMPILERASSERTION_H

/**
 * No more assertions to provide.
 */
struct EndAssertionList {};

/**
 * Assert that a condition is true at compile time.
 * @param c The condition to assert.
 */
template<bool c, typename NextAssertion = EndAssertionList>
struct CompilerAssertion : NextAssertion {
    enum {
        /// Assert a complile time condition is true, else stop compilation.
        Assert = 1 / static_cast<int>(c)
    };
};

#endif

