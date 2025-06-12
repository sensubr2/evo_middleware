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
* $Id$
*/

#ifndef __CASTS_H__
#define __CASTS_H__

#include "IsSigned.h"
#include "TypeSelect.h"
#include "PortableObjects.h"

namespace abr {

/**
 * Compile time analysis of a type to see if the size of a type is equal or 
 * greater in size than a given number of bytes.
 */
template<typename ValueType, int SIZE>
struct ByteLengthIsAtLeast {
    
    enum {
        /// Flag indicating if ValueType is signed.
        VALUE = static_cast<int>(sizeof(ValueType) >= SIZE)
    };
};

/**
 * Return the maximum supported value for the input type, capped at the maximum supported value of a specified output type.
 */
template<typename To, typename From>
To saturated_max() {
    typedef typename TypeSelect<(ByteLengthIsAtLeast<To, 4>::VALUE || ByteLengthIsAtLeast<From, 4>::VALUE), porting::uint64_t, unsigned int>::Type UnsignedComparisonType;
    return (static_cast<UnsignedComparisonType>(porting::numeric_limits<To>::max()) < static_cast<UnsignedComparisonType>(porting::numeric_limits<From>::max()))
        ? porting::numeric_limits<To>::max()
        : static_cast<To>(porting::numeric_limits<From>::max());
}

/**
 * Return the minimum supported value for the input type, capped at the minimum supported value of a specified output type.
 */
template<typename To, typename From>
To saturated_min() {
    typedef typename TypeSelect<(ByteLengthIsAtLeast<To, 4>::VALUE || ByteLengthIsAtLeast<From, 4>::VALUE), porting::int64_t, int>::Type SignedComparisonType;
    if(!IsSigned<To>::VALUE) {
        return 0;
    } else {
        return (static_cast<SignedComparisonType>(porting::numeric_limits<To>::min()) > static_cast<SignedComparisonType>(porting::numeric_limits<From>::min()))
            ? porting::numeric_limits<To>::min()
            : static_cast<To>(porting::numeric_limits<From>::min());
    }
}

/**
 * Return an input value, capped at the maximum supported value of a specified output type.
 * @param value The value to return.
 */
template<typename To, typename From>
To saturating_cast(const From value) {
    typedef typename TypeSelect<ByteLengthIsAtLeast<To, 4>::VALUE, porting::int64_t, int>::Type SignedComparisonType;
    typedef typename TypeSelect<ByteLengthIsAtLeast<To, 4>::VALUE, porting::uint64_t, unsigned int>::Type UnsignedComparisonType;
    typedef typename TypeSelect<IsSigned<From>::VALUE, SignedComparisonType, UnsignedComparisonType>::Type ComparisonType;

    return static_cast<To>(
                porting::min(saturated_max<ComparisonType, To>(),
                porting::max(saturated_min<ComparisonType, To>(), static_cast<ComparisonType>(value)))
                );
}

/**
 * Support type conversion between otherwise unconvertable types.
 * The assumption is that both types are simple built in types, else expect
 * garbage and crashes.
 * @param f The value to convert from.
 * @return The value converted to.
 */
template<typename To, typename From>
inline To union_cast(From f) {
    // For when reinterpet_cast just isn't enough :(
    union { From f; To t; } conv;
    memset(&conv, 0, sizeof(conv));
    conv.f = f;
    return conv.t;
}

} //namespace abr

#endif //__H__
