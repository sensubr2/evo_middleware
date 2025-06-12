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
// PCR.cpp: implementation of the PCR class.
//
//////////////////////////////////////////////////////////////////////

#include "PCR.h"

#ifndef PCR_MODULO
#define PCR_MODULO 0x25800000000ULL
#endif

#ifndef HALF_PCR_MODULO
#define HALF_PCR_MODULO 0x12C00000000ULL
#endif

#ifndef PCR_UNITS
#define PCR_UNITS        27000000ULL
#endif

#ifndef INVALID_TIME
#define INVALID_TIME 0xFFFFFFFFFFFFFFFFULL
#endif

namespace iso13818_1 {
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

PCR::PCR()
: m_val(INVALID_TIME) {
}

PCR::PCR(const PCR_BASE_TYPE& uiTime)
: m_val (uiTime) {
}

PCR::PCR(const PCR& pcr)
: m_val(pcr.m_val) {
}

PCR::PCR(const PCR_BASE_TYPE& base, const PCR_BASE_TYPE& extension)
: m_val( base != INVALID_TIME ? (base * 300ULL) + extension : INVALID_TIME) {
}

PCR::~PCR(){
}

PCR::PCR_BASE_TYPE PCR::getBase() const {
    if(isValid()) {
        return m_val / 300ULL;
    } else {
        return INVALID_TIME;
    }
}

abr::porting::uint16_t PCR::getExt(const PCR_BASE_TYPE& base) const {
    if(isValid()) {
        return static_cast<abr::porting::uint16_t>(m_val - (300ULL * base));
    } else {
        return 0xFFFF;
    }
}

const PCR::PCR_BASE_TYPE& PCR::getValue() const {
    return m_val;
}

PCR::PCR_DELTA_TYPE PCR::getSignedValue() const {
    PCR_DELTA_TYPE signedValue = 0LL;
    if(m_val > HALF_PCR_MODULO) {
        signedValue = -static_cast<PCR_DELTA_TYPE>(PCR_MODULO - m_val);
    } else {
        signedValue = static_cast<PCR_DELTA_TYPE>(m_val);
    }
    return signedValue;
}

PCR& PCR::fromSignedValue(const PCR::PCR_DELTA_TYPE value) {
    if(value >= 0LL) {
        m_val = static_cast<PCR_BASE_TYPE>(value);
    } else {
        m_val = static_cast<PCR_BASE_TYPE>(PCR_MODULO + value);
    }

    while (m_val >= PCR_MODULO) {
        m_val -= PCR_MODULO;
    }

    return *this;
}

abr::porting::string PCR::toHexString() const {
    // almost, but not quite the same as formatSegmentNumber() from AbrCommon
    static const size_t HEX_STR_START = 2; // 2 bytes for the "0x"
    static const size_t PCR_HEX_CHARS = sizeof(PCR_BASE_TYPE) * 2; // number of bytes in hex string version of this type
    static const char c_tohex [] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
    // set up buffer with "0x000..0" depending on size of base type
    char buffer[HEX_STR_START + PCR_HEX_CHARS + 1] = "0x";
    memset(buffer + HEX_STR_START, '0', PCR_HEX_CHARS);
    buffer[HEX_STR_START + PCR_HEX_CHARS] = 0;
    // fill in actual value in buffer
    PCR_BASE_TYPE v = getValue();
    for (size_t count = 0; (count < PCR_HEX_CHARS) && (v != 0); ++count) {
        buffer[HEX_STR_START + PCR_HEX_CHARS - 1 - count] = c_tohex[v & 0xf];
        v >>= 4;
    }
    return abr::porting::string(buffer, HEX_STR_START + PCR_HEX_CHARS);
}

PCR& PCR::operator +=(const PCR &pcr1) {
    if(isValid() && pcr1.isValid()) {
        m_val += pcr1.m_val;
        if(m_val >= PCR_MODULO) {
            m_val -= PCR_MODULO;
        }
    } else {
        invalidate();
    }
    return *this;
}

PCR operator+(const PCR& lhs, const PCR& rhs) {
    PCR t(lhs);
    return t += rhs;
}

PCR operator-(const PCR& lhs, const PCR& rhs) {
    PCR t(lhs);
    return t -= rhs;
}

PCR& PCR::operator -=(const PCR &pcr) {
    if(isValid() && pcr.isValid()) {
        m_val = m_val >= pcr.m_val ? m_val - pcr.m_val : PCR_MODULO + m_val - pcr.m_val;
    } else {
        invalidate();
    }
    return *this;
}

bool operator <(const PCR& lhs, const PCR& rhs) {
    bool result = false;

    if(lhs.isValid() && rhs.isValid()) {
        if((lhs - rhs).getValue() > HALF_PCR_MODULO){
            result = true;
        }
    }

    return result;
}

bool operator >(const PCR& lhs, const PCR& rhs) {
    bool result = false;

    if(lhs.isValid() && rhs.isValid()) {
        if((rhs - lhs).getValue() > HALF_PCR_MODULO) {
            result = true;
        }
    }

    return result;
}

bool operator >=(const PCR& lhs, const PCR& rhs) {
    return (lhs == rhs) || (lhs > rhs);
}

bool operator <=(const PCR& lhs, const PCR& rhs) {
    return (lhs == rhs) || (lhs < rhs);
}

PCR& PCR::operator =(const PCR& pcr) {
    m_val = pcr.m_val;

    return *this;
}

bool operator== (const PCR& lhs, const PCR& rhs) {
    return lhs.m_val == rhs.m_val;
}

bool operator!= (const PCR& lhs, const PCR& rhs) {
    return lhs.m_val != rhs.m_val;
}

////////////////////////////////////////
//
// Modulo arithmetic
//
////////////////////////////////////////

DurationMs PCR::toMilliseconds() const {
    return static_cast<DurationMs>(getSignedValue() * 1000LL / static_cast<PCR_DELTA_TYPE>(PCR_UNITS));
}

PCR& PCR::fromMilliseconds(const DurationMs millis) {
    fromSignedValue(static_cast<PCR_DELTA_TYPE>(millis) * static_cast<PCR_DELTA_TYPE>(PCR_UNITS) / 1000LL);
    return *this;
}

PCR& PCR::fromMicroseconds(const int64_t micros) {
    fromSignedValue(static_cast<PCR_DELTA_TYPE>(micros) * static_cast<PCR_DELTA_TYPE>(PCR_UNITS) / 1000000LL);
    return *this;
}

bool PCR::isValid() const {
    return m_val != INVALID_TIME;
}

bool PCR::isValidBase(const PCR_BASE_TYPE &value) {
    const PCR_BASE_TYPE maxPtsValue = 0x1FFFFFFFFULL;
    return value <= maxPtsValue;
}

void PCR::invalidate() {
    m_val = INVALID_TIME;
}

iso13818_1::PCR getEarliestTime(const iso13818_1::PCR& A, const iso13818_1::PCR& B) {
    iso13818_1::PCR result;
    if(A.isValid()) {
        if(B.isValid()) {
            if(A < B) {
                result = A;
            } else {
                result = B;
            }
        } else {
            result = A;
        }
    } else {
        if(B.isValid()) {
            result = B;
        }
    }
    return result;
}

iso13818_1::PCR getEarliestTime(const iso13818_1::PCR& A, const iso13818_1::PCR& B, const iso13818_1::PCR& C) {
    iso13818_1::PCR AB = getEarliestTime(A, B);
    iso13818_1::PCR BC = getEarliestTime(B, C);
    return getEarliestTime(AB, BC);
}

} // namespace iso13818_1 // LCOV_EXCL_LINE
