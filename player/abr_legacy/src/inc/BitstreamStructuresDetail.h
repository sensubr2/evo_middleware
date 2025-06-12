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
#ifndef BITSTREAMSTRUCTURESDETAIL_H
#define BITSTREAMSTRUCTURESDETAIL_H

#include "BitstreamTypes.h"
#include "BitstreamOptionalValue.h"
#include "CompilerAssertion.h"
#include "EmptyDecodingProfile.h"
#include "IntType.h"
#include "IsDerivative.h"
#include "TypeSelect.h"

namespace bitstream {

namespace detail {

/**
 * A compile-time only struct for meaningful error messages.
 */
struct IndexNotFound {};

/**
 * Token for beginning data field lists.
 */
struct BeginList {
  /** The index is one before the 0th entry. */
  enum { INDEX = -1 };
  /** The type of the data is undefined. */
  typedef IndexNotFound DataType;
  /** There is no base type for the beginning. */
  typedef IndexNotFound BaseType;

  /**
   * The offset of the beginning is 0.
   * @return 0.
   */
  int offsetBits() const {
    return 0;
  }

  /**
   * The size of the beginning is 0.
   * @return 0.
   */
  int sizeBits() const {
    return 0;
  }

  /**
   * Parsing terminator.
   * @param parser Not used for terminator.
   * @param structure Not used for terminator.
   * @param decodingProfile Not used for terminator.
   */
  template<typename Parser, typename Structure, typename DecodingProfile>
  bool parseAll(Parser &parser, Structure &structure, DecodingProfile &decodingProfile) {
    return true;
  }
};

/**
 * An enumeration type indicating the type of a field entry.
 */
enum FieldType {
    /// The field is a compound structure.
    FIELD_TYPE_COMPOUND_STRUCTURE,
    /// The field is a simple basic storage type.
    FIELD_TYPE_BASIC_STORAGE_TYPE,
    /// The field is an optional value containing either a compound structure
    /// or basic storage type.
    FIELD_TYPE_OPTIONAL_VALUE,
    /// The field is a vector.
    FIELD_TYPE_VECTOR
};

/**
 * Compile time deduction of presented field types.
 * TypeOfField<T>::Type is set to one of the following depending on the type of T:
 *  - IntType<FIELD_TYPE_COMPOUND_STRUCTURE>
 *  - IntType<FIELD_TYPE_BASIC_STORAGE_TYPE>
 *  - IntType<FIELD_TYPE_OPTIONAL_VALUE>
 *  - IntType<FIELD_TYPE_VECTOR>
 */
template<typename T>
struct TypeOfField {
    typedef typename TypeSelect<
                IsDerivative<BasicStorageType, T>::VALUE,
                IntType<FIELD_TYPE_BASIC_STORAGE_TYPE>,
                typename TypeSelect<
                    IsDerivative<OptionalValueType, T>::VALUE,
                    IntType<FIELD_TYPE_OPTIONAL_VALUE>,
                    typename TypeSelect<
                        IsDerivative<detail::BeginList, T>::VALUE,
                        IntType<FIELD_TYPE_COMPOUND_STRUCTURE>,
                        IntType<FIELD_TYPE_VECTOR>
                    >::Type
                >::Type
            >::Type Type;
};

/**
 * Resolve the actual type of a value from its field index.
 * @param T The hierarchical field type containing field index i.
 * @param i The index in the field hierarchy to resolve the type for.
 */
template<typename T, int i>
struct DataTypeOf {
  typedef
    typename TypeSelect<
      (i == T::INDEX),
      typename T::DataType,
      typename DataTypeOf<typename T::BaseType, i>::Type
    >::Type Type;
};

/**
 * Specialisation for compiler pacification during type select expansion only.
 * This type will never be instantiated, but since it can theoretically be 
 * referenced it must be declared to exist.
 */
template<int i>
struct DataTypeOf<BeginList, i> {
  typedef IndexNotFound Type;
};

/**
 * A compile-time only struct required for accessing field 0.
 * Since each element references the element before it, either element 0 or 
 * element -1 must be specialised to terminate the type lookup.  Sepcialisation
 * of element 0 requires the complete re-declaration of all member functions, 
 * so this is much less effort with exactly the same results.
 */
template<typename T>
struct DataTypeOf<T, -1> {
  typedef IndexNotFound Type;
};

/**
 * Declares a field in relation to all fields that precede it.
 * @param StoragePolicy The storage policy to use for storage.
 * @param E The field enumeration type.
 * @param Prev The accumulated type of all previous fields.
 * @param T The type of this field.
 * @param E The index of this field.
 */
template<template<typename> class StoragePolicy, typename E, typename Prev, typename T, E index> 
struct FieldEntry : Prev {
  /// Addressable index for this field.
  enum { INDEX = static_cast<int>(index) };
  /// The field enumerated type.
  typedef E IndexType;
  /// The accumulated type of all previous fields.
  typedef Prev BaseType;
  /// The type of *this.
  typedef FieldEntry DataType;
  /// The type of the underlying storage.
  typedef T EncapsulatedType;

  /**
   * Constructor.
   */
  FieldEntry() {
    // Make sure that everything was declared in order.
    CompilerAssertion<index == Prev::INDEX + 1>();
  }

  /**
   * Return the field preceding this in a typesafe way.
   * @return The field before this.
   */
  typename DataTypeOf<FieldEntry, index - 1>::Type &prev() {
    return *this;
  }

  /**
   * Return the field following this in a typesafe way.
   * @return The field following this in a typesafe way.
   */
  template<typename SuperType>
  typename DataTypeOf<SuperType, index + 1>::Type &next(SuperType &superType) {
    // Make sure that the index requested is in the same field enumeration.
    CompilerAssertion<(IsDerivative<DataType, SuperType>::VALUE > 0)>();
    return superType;
  }

  /**
   * Return the field at a given index in a typesafe way.
   * @param i The index to retrieve.
   * @return The field at a given index in a typesafe way.
   */
  template<E i>
  typename DataTypeOf<FieldEntry, i>::Type &get() {
    return *this;
  }

  /**
   * Return the field at a given index in a typesafe way.
   * @param i The index to retrieve.
   * @return The field at a given index in a typesafe way.
   */
  template<E i>
  const typename DataTypeOf<FieldEntry, i>::Type &get() const {
    return *this;
  }

  /**
   * Return the offset of this field through the structure in bits.
   * @return The offset of this field through the structure in bits.
   */
  int offsetBits() const {
    return Prev::offsetBits() + Prev::sizeBits();
  }

  /**
   * Return the size of this field in the structure in bits.
   * @return The size of this field in the structure in bits.
   */
  int sizeBits() const {
    return sizeBits(typename TypeOfField<EncapsulatedType>::Type());
  }
  
private:
  /**
   * Return the size of this field in the structure in bits.
   * This is the default implementation which queries the stored data type to
   * retrieve the size in bits.
   */
  template<typename PType>
  int sizeBits(const PType &) const {
    return m_data.getSizeBits();
  }

  /**
   * Return the size of this field in the structure in bits.
   * This provides an implementation capable of querying the stored data type
   * where the stored type is a vector of values.
   * If the type held by the vector is statically deducible then the static
   * entry size is multiplied by the vector size to determine the total size.
   * If the type held by the vector is not statically deducible then each entry
   * in the vector is queried for its size and the result is summed.
   * @return The summed size of the entries stored in the vector in bits.
   */
  int sizeBits(const IntType<FIELD_TYPE_VECTOR> &) const {
    int size = 0;

    if (!m_data.empty()) {
        if (EncapsulatedType::value_type::SIZE_IS_STATICALLY_DEDUCIBLE) {
            return m_data.front().totalSizeBits() * m_data.size();
        } else {
            for (typename EncapsulatedType::const_iterator i = m_data.begin(); i != m_data.end(); ++i) {
                size += i->totalSizeBits();
            }
        }
    }

    return size;
  }

public:
  /**
   * Return the total size of this field and all fields preceding it.
   * @return The total size of this field and all fields preceing it.
   */
  int totalSizeBits() const {
    return sizeBits() + offsetBits();
  }

  /**
   * Return the underlying data storage for reading.
   * @return The underlying data storage.
   */
  StoragePolicy<T> &operator()() {
    return m_data;
  }

  /**
   * Return the underlying data storage for reading.
   * @return The underlying data storage.
   */
  const StoragePolicy<T> &operator()() const {
    return m_data;
  }

//private:
  /// Storage for the underlying data.
  StoragePolicy<T> m_data;
};

} // namespace detail

} // namespace bitstream

#endif

