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
#ifndef BITSTREAMSTRUCTURES_H
#define BITSTREAMSTRUCTURES_H

#ifdef WIN32
// Disable warning C4503: decorated name length exceeded, name was truncated.
#pragma warning(disable: 4503)
#endif

#include "BitstreamStructuresDetail.h"

namespace bitstream {

/**
 * Declare a structure with 1 field.
 * @param StoragePolicy The storage policy to use.
 * @param E The field enumeration type.
 * @param T1 The type of field 1.
 * @param e1 The value of field 1.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1>
struct Field1 : 
  detail::FieldEntry<StoragePolicy, E,
    detail::BeginList,
    T1, e1> {};

/**
 * Declare a structure with 2 fields.
 * @param StoragePolicy The storage policy to use.
 * @param E The field enumeration type.
 * @param T1 The type of field 1.
 * @param e1 The value of field 1.
 * @param T2 The type of field 2.
 * @param e2 The value of field 2.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2>
struct Field2 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field1<StoragePolicy, E, T1, e1>, T2, e2> {};

/**
 * Declare a structure with 3 fields.
 * @param StoragePolicy The storage policy to use.
 * @param E The field enumeration type.
 * @param T1 The type of field 1.
 * @param e1 The value of field 1.
 * @param T2 The type of field 2.
 * @param e2 The value of field 2.
 * @param T3 The type of field 3.
 * @param e3 The value of field 3.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3>
struct Field3 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field2<StoragePolicy, E, T1, e1, T2, e2>, T3, e3> {};

/**
 * Declare a structure with 4 fields.
 * @param StoragePolicy The storage policy to use.
 * @param E The field enumeration type.
 * @param T1 The type of field 1.
 * @param e1 The value of field 1.
 * @param T2 The type of field 2.
 * @param e2 The value of field 2.
 * @param T3 The type of field 3.
 * @param e3 The value of field 3.
 * @param T4 The type of field 4.
 * @param e4 The value of field 4.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4>
struct Field4 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field3<StoragePolicy, E, T1, e1, T2, e2, T3, e3>, T4, e4> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5>
struct Field5 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field4<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4>, T5, e5> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6>
struct Field6 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field5<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5>, T6, e6> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7>
struct Field7 : 
  detail::FieldEntry<StoragePolicy, E,
  Field6<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6>, T7, e7> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8>
struct Field8 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field7<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7>, T8, e8> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9>
struct Field9 : 
  detail::FieldEntry<StoragePolicy, E,
  Field8<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8>, T9, e9> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10>
struct Field10 :
  detail::FieldEntry<StoragePolicy, E, 
  Field9<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9>, T10, e10> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11>
struct Field11 : 
  detail::FieldEntry<StoragePolicy, E,
  Field10<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10>, T11, e11> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12>
struct Field12 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field11<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11>, T12, e12> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13>
struct Field13 : 
  detail::FieldEntry<StoragePolicy, E,
  Field12<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12>, T13, e13> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14>
struct Field14 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field13<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13>, T14, e14> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15>
struct Field15 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field14<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14>, T15, e15> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16>
struct Field16 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field15<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15>, T16, e16> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17>
struct Field17 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field16<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16>, T17, e17> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18>
struct Field18 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field17<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17>, T18, e18> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19>
struct Field19 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field18<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18>, T19, e19> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19,
  typename T20, E e20>
struct Field20 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field19<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18, T19, e19>, T20, e20> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19,
  typename T20, E e20,
  typename T21, E e21>
struct Field21 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field20<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18, T19, e19, T20, e20>, T21, e21> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19,
  typename T20, E e20,
  typename T21, E e21,
  typename T22, E e22>
struct Field22 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field21<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18, T19, e19, T20, e20, T21, e21>, T22, e22> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19,
  typename T20, E e20,
  typename T21, E e21,
  typename T22, E e22,
  typename T23, E e23>
struct Field23 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field22<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18, T19, e19, T20, e20, T21, e21, T22, e22>, T23, e23> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19,
  typename T20, E e20,
  typename T21, E e21,
  typename T22, E e22,
  typename T23, E e23,
  typename T24, E e24>
struct Field24 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field23<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18, T19, e19, T20, e20, T21, e21, T22, e22, T23, e23>, T24, e24> {};

/**
 * @see {Field4}.
 */
template<
  template<typename> class StoragePolicy,
  typename E,
  typename T1, E e1,
  typename T2, E e2,
  typename T3, E e3,
  typename T4, E e4,
  typename T5, E e5,
  typename T6, E e6,
  typename T7, E e7,
  typename T8, E e8,
  typename T9, E e9,
  typename T10, E e10,
  typename T11, E e11,
  typename T12, E e12,
  typename T13, E e13,
  typename T14, E e14,
  typename T15, E e15,
  typename T16, E e16,
  typename T17, E e17,
  typename T18, E e18,
  typename T19, E e19,
  typename T20, E e20,
  typename T21, E e21,
  typename T22, E e22,
  typename T23, E e23,
  typename T24, E e24,
  typename T25, E e25>
struct Field25 : 
  detail::FieldEntry<StoragePolicy, E, 
  Field24<StoragePolicy, E, T1, e1, T2, e2, T3, e3, T4, e4, T5, e5, T6, e6, T7, e7, T8, e8, T9, e9, T10, e10, T11, e11, T12, e12, T13, e13, T14, e14, T15, e15, T16, e16, T17, e17, T18, e18, T19, e19, T20, e20, T21, e21, T22, e22, T23, e23, T24, e24>, T25, e25> {};

} // namespace bitstream

#endif

