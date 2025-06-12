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
#ifndef ISDERIVATIVE_H
#define ISDERIVATIVE_H

#include "CompilerAssertion.h"
#include "MakeType.h"

namespace detail {

/**
 * Compile time type selection.
 */
template<typename T1>
char deduceIsDerivative(int, const T1 &);

/**
 * Catch non-matching fallout without errors.
 */
template<typename T1>
int deduceIsDerivative(int, ...);

} // namespace detail

/**
 * Determines if a given type is a derivative of another type.
 * @param BaseType The type to test as the base type.
 * @param TestType The type to test as the derived type.
 */
template<typename BaseType, typename TestType>
struct IsDerivative : CompilerAssertion<(sizeof(char) != sizeof(int))> {
  enum {
    /// If a type is a derivative of another, then set VALUE to 1.
      VALUE = static_cast<int>(sizeof(::detail::deduceIsDerivative<BaseType>(0, ::detail::makeType<TestType>())) == sizeof(char))
  };
};

#endif

