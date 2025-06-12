// Copyright (c) 2020 Synamedia. All rights reserved.

#ifndef BANDWIDTHPOLICYINLINE_H
#define BANDWIDTHPOLICYINLINE_H

#include "TypeSelect.h"
#include "IsSigned.h"

namespace abr {

// Highest significant bit position for given value.
template<typename T>
int sigBits (T v) {
    int sbits = static_cast<T>(-1) < 0 ? 1 : 0;
    int sz = static_cast<int>(sizeof(v))*8 - 1 - sbits;
    while (sz > 0) {
        if (v & (T(1)<<sz))
            return sz;
        sz --;
    }
    return 0;
}

// -1 if value is negative and 1 if its 0 or more.
template<typename T>
int sign_of(T v) {
    if (v == 0) return 1;
    return (v < 0 ? -1 : 1);
}

// Limits to given value to [0, max] unsigned or [min, max] for signed value.
template<typename T>
T limit_val(int sign) {
    if (sign < 0) {
        if (IsSigned<T>::VALUE)
            return porting::numeric_limits<T>::min();
        else
            return 0;
    } else {
        return porting::numeric_limits<T>::max();
    }
}

// sigbits(A) > sigBits(B)
template<typename A, typename B, typename C>
A divideThenMultiply64Bit(const A a, const B b, const C c, int sign_res) {
    typedef typename TypeSelect<IsSigned<A>::VALUE, int64_t, uint64_t>::Type BoostedType;
    BoostedType iv = (static_cast<BoostedType>(a) / (c*sign_res));
    BoostedType rv = iv * b;
    if (b == (rv/iv)) {
        if ((sign_res == -1) && (porting::numeric_limits<BoostedType>::min() == 0)) {
            return limit_val<A>(sign_res);
        }
        return static_cast<A>(rv*sign_res);
    } else {
        return limit_val<A>(sign_res);
    }
}

/**
 * On 64 platform with type A being 64bit saturating cast is ineffective as a postprocessing
 * step. We try figure out if the operation result in value overflow. First crudely based on
 * significant bits and later by checking the inverse.
 */
template<typename A, typename B, typename C>
A multiplyThenDivide64BitSaturating(const A a, const B b, const C c) {
    typedef typename TypeSelect<IsSigned<A>::VALUE, int64_t, uint64_t>::Type BoostedType;
    BoostedType iv = static_cast<BoostedType>(a) * b;
    BoostedType rv = static_cast<A>(iv / c);
    int sz = static_cast<int>(sizeof(a)*8 - 1 - (IsSigned<A>::VALUE ? 1 : 0));
    int sign_res = sign_of(a) * sign_of(b) * sign_of(c);
    int sa = sigBits(a), sb = sigBits(b), sc = sigBits(c);
    int logprod = (sa + sb);
    if (logprod > sz) { // Likely overflow
        int logres = logprod - sc;
        if (logres > sz) { // Definite overflow
            return limit_val<A>(sign_res);
        } else {
            if (sa > sb) {
                return static_cast<A>(divideThenMultiply64Bit<BoostedType,BoostedType,C>(static_cast<BoostedType>(a), static_cast<BoostedType>(b), c, sign_res));
            } else {
                return static_cast<A>(divideThenMultiply64Bit<BoostedType,BoostedType,C>(static_cast<BoostedType>(b), static_cast<BoostedType>(a), c, sign_res));
            }
        }
    }
    return static_cast<A>(rv);
}

/**
 * Use 64 bit maths for multiplying two values together and then dividing by a third.
 * The return type is the same as the type of A.
 * @return  a * b / c
 */
template<typename A, typename B, typename C>
typename TypeSelect<IsSigned<A>::VALUE, int64_t, uint64_t>::Type multiplyThenDivide64Bit(const A a, const B b, const C c) {
    // If the type A is pre-coerced to 64 bit the long-winded version of the function is used.
    // So the at point of usage, for say a 32bit type A, should not coerce it to 64. The result is 64 bit with
    // signedness matching type A.
    if (sizeof(a) >= sizeof(uint64_t))
        return multiplyThenDivide64BitSaturating(a, b, c);

    typedef typename TypeSelect<IsSigned<A>::VALUE, int64_t, uint64_t>::Type BoostedType;
    BoostedType ba = static_cast<BoostedType>(a);
    return static_cast<BoostedType>(ba * b / c);
}

} // namespace abr

#endif
