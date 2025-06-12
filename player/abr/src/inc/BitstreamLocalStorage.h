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
#ifndef BITSTREAMLOCALSTORAGE_H
#define BITSTREAMLOCALSTORAGE_H

#include "BitstreamTypes.h"
#include "CompilerAssertion.h"
#include "IsDerivative.h"
#include "PortableObjects.h"
#include "TypeSelect.h"

namespace bitstream {

/**
 * Provide a bit fat error message for types above 64 bit (for now).
 */
template<typename T>
struct TooBigForLocalStorage : CompilerAssertion<(T::SIZE_BITS <= 64)> {
};

/**
 * Provision storage for a given type.
 */
template<typename T, bool requireStorage>
struct LocalStorageProvision {
  /// Select an appropriately large storage type.
  typedef
      typename TypeSelect<(T::SIZE_BITS <= 8),
        abr::porting::uint8_t,
        typename TypeSelect<(T::SIZE_BITS <= 16),
          abr::porting::uint16_t,
          typename TypeSelect<(T::SIZE_BITS <= 32),
            abr::porting::uint32_t,
            typename TypeSelect<(T::SIZE_BITS <= 64),
              abr::porting::uint64_t,
              TooBigForLocalStorage<T>
            >::Type
          >::Type
        >::Type
      >::Type LocalStorageType;

  /// A member to provide the actual storage.
  LocalStorageType m_value;

  /** 
   * Zero initialize the storage.
   */
  LocalStorageProvision() : m_value() {
  }

  /**
   * Value initialize the storage.
   * @param v The initialization value.
   */
  LocalStorageProvision(const LocalStorageType &v) : m_value(v) {
  }
};

/**
 * Specialisation for types that don't require local storage provision.
 */
template<typename T>
struct LocalStorageProvision<T, false> {};

/**
 * Provide local appropriate storage for any local type.
 */
template<typename T>
struct LocalStorage : T, LocalStorageProvision<T, IsDerivative<BasicStorageType, T>::VALUE> {
  typedef T EncapsulatedType;

  LocalStorage() {
  }

  template<typename T2>
  explicit LocalStorage(const T2 v) :
      LocalStorageProvision<T, IsDerivative<BasicStorageType, T>::VALUE>
      (static_cast<typename LocalStorageProvision<T, IsDerivative<BasicStorageType, T>::VALUE>::LocalStorageType>(v)) {
  }
};

} // namespace bitstream

#endif

