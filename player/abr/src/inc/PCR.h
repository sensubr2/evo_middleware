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
#ifndef PCR_H
#define PCR_H
/**
 * @file
 */

#include "AbrCommon.h"

#ifdef __GNUC__
#include <inttypes.h>
#endif

namespace iso13818_1 {
/**
 * Handy little class which takes care of the modulo-arithmetic necessary when
 * manipulating PCR and PTS values (i.e. 42 bits @ 27MHz).
 */
class PCR : private abr::NotAllocatable {
public:
#ifdef __GNUC__
    typedef uint64_t PCR_BASE_TYPE;
    typedef int64_t PCR_DELTA_TYPE;
#else
    typedef unsigned __int64 PCR_BASE_TYPE;
    typedef signed __int64 PCR_DELTA_TYPE;
#endif

    ///@{
    ///@name Conversions
    /**
     * Convert the PCR into millisecond units (assuming zero is fixed reference).
     */
    DurationMs toMilliseconds() const;
    /**
     * Convert the PCR from millisecond units (assuming zero is fixed reference).
     */
    PCR &fromMilliseconds(const DurationMs millis);
    /**
     * Convert the PCR from microsecond units (assuming zero is fixed reference).
     */
    PCR &fromMicroseconds(const int64_t micros);
    /**
     * 
     */
    PCR_BASE_TYPE getBase() const;
    abr::porting::uint16_t getExt(const PCR_BASE_TYPE& base) const;
    ///@}

    /**
     * Indicates whether the PCR is valid.
     */
    bool isValid() const;
    /**
     * Make the PCR invalid.
     */
    void invalidate();
    /**
     * Get absolute value of PCR.
     */
    const PCR_BASE_TYPE& getValue() const;
    /**
     * Get signed value of PCR (with reference to PCR value zero).
     */
    PCR_DELTA_TYPE getSignedValue() const;
    /**
     * Convert from signed value of PCR (with reference to PCR value zero) to an absolute PCR value.
     */
    PCR& fromSignedValue(const PCR_DELTA_TYPE value);
    /**
     * Return the PCR value as a hex string, prefixed with 0x.
     * @return A string containing the hex valu of the PCR, prefixed with 0x.
     */
    abr::porting::string toHexString() const;
    ///@{
    ///@name Windowed functions
    ///
    ///Operators use a "sliding" window (that moves with the current value)
    ///The window allows for the wrapping at PCR_MODULO such that, effectively 0xffff... 
    ///is the tick immediately before 0x00 (not 26 hours later!).
    friend bool operator ==(const PCR& lhs, const PCR& rhs);
    friend bool operator !=(const PCR& lhs, const PCR& rhs);
    friend bool operator >(const PCR& lhs, const PCR& rhs);
    friend bool operator <(const PCR& lhs, const PCR& rhs);
    friend bool operator <=(const PCR& lhs, const PCR& rhs);
    friend bool operator >=(const PCR& lhs, const PCR& rhs);
    friend PCR operator +(const PCR& lhs, const PCR& rhs);
    friend PCR operator -(const PCR& lhs, const PCR& rhs);
    PCR &operator =(const PCR& pcr);
    PCR &operator -=(const PCR& pcr);
    PCR &operator +=(const PCR& pcr);
    ///@}

    /**
     * Return true if the PTS value provided is in the valid range for PTS.
     * @param value The PTS value to check.
     * @return True if the value provided is a valid PTS, else false.
     */
    static bool isValidBase(const PCR_BASE_TYPE &value);

    PCR(const PCR& pcr);
    /* Create a PCR from a given base & extension */
    PCR(const PCR_BASE_TYPE& base, const PCR_BASE_TYPE& extension);
    explicit PCR(const PCR_BASE_TYPE& uiTime);
    PCR();
    ~PCR();

private:
    ///The absolute PCR value
    PCR_BASE_TYPE m_val;
};

/**
 * Comparision function that implements ordering taking invalid PCR values into account
 * Every valid PCR value compares "less-than" an invalid value, two invalid values compare equal
 * @param A
 * @param B
 * @returns ((A < B) ? A : B) with special handling of invalid values
 */
iso13818_1::PCR getEarliestTime(const iso13818_1::PCR& A, const iso13818_1::PCR& B);
/**
 * Returns earliest value from a triplet, using same ordering as getEarliestTime(A, B)
 * @param A
 * @param B
 * @param C
 * @returns ((A < B) ? ((A < C) ? A : C) : ((B < C)? B : C)) with special handling of invalid values
 */
iso13818_1::PCR getEarliestTime(const iso13818_1::PCR& A, const iso13818_1::PCR& B, const iso13818_1::PCR& C);

}

#endif //PCR_H

