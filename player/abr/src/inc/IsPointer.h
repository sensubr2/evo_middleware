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
#ifndef ISPOINTER_H
#define ISPOINTER_H

#include "CompilerAssertion.h"
#include "MakeType.h"

namespace detail {

/**
 * Compile time type selection.
 */
template<typename T>
char deduceIsPointer(int, const T *const);

/**
 * Catch non-matching fallout without errors.
 */
int deduceIsPointer(int, ...);

} // namespace detail

/**
 * Determines if a given type is a pointer type.
 * @param T The type to test if it is a pointer type.
 */
template<typename T>
struct IsPointer : CompilerAssertion<(sizeof(char) != sizeof(int))> {
  /// If a type is a pointer, then set VALUE to true.
  static const bool VALUE = (sizeof(::detail::deduceIsPointer(0, ::detail::makeType<T>())) == sizeof(char));
};

#endif

