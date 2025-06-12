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
 * $Id: NumericLimits.h 5126 2012-10-05 12:26:38Z PittG $
 */
#ifndef NUMERIC_LIMITS_H
#define NUMERIC_LIMITS_H

#include "IsSigned.h"

namespace legacy_abr {
namespace porting {
/**
 * Numeric limits for unsigned types.
 */
template<typename T, bool>
struct numeric_limits_base {
  /**
   * Return the minimum value of this type.
   * @return Minimum value for type.
   */
  static T min() {
    return 0;
  }

  /**
   * Return the maximum value of this type.
   * @return Maximum value for type.
   */
  static T max() {
   return ~static_cast<T>(0);
  }
};

/**
 * Numeric limits for signed types.
 */
template<typename T>
struct numeric_limits_base<T, true> {
  /**
   * Return the minimum value of this type.
   * @return Minimum value for type.
   */
  static T min() {
    unsigned int shiftCount = sizeof(T) * 8 - 1;
    return static_cast<T>(1) << shiftCount;
  }

   /**
    * Return the maximum value of this type.
    * @return Maximum value for type.
    */
  static T max() {
    return ~min();
  }
};

/**
 * Unified numeric_limits interface for signed and unsigned types.
 */
template<typename T>
struct numeric_limits : public numeric_limits_base<T, legacy_abr::IsSigned<T>::VALUE> {};

} //namespace porting
} //namespace abr

#endif //NUMERIC_LIMITS_H
