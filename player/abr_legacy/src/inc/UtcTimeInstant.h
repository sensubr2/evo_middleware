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
#ifndef UTCTIMEINSTANT_H
#define UTCTIMEINSTANT_H

#include "ABR_legacy.h"
#include "PortableObjects.h"

namespace legacy_abr{

/**
 * @brief The UtcTimeInstant class
 * class to represent a epoch time with milliseconds precision.
 *
 */
class UtcTimeInstant{
public:
    static const legacy_abr::porting::uint64_t indefinite = DEPRECATED_UTC_INSTANT_INDEFINITE;
    static const char* FORMAT;
    static UtcTimeInstant fromString(porting::string time_str);

    UtcTimeInstant();
    UtcTimeInstant(const porting::string& datetime);
    UtcTimeInstant(const char* datetime);
    UtcTimeInstant(legacy_abr::porting::uint64_t instant);
    UtcTimeInstant(const UtcTimeInstant& otherUtcInstant);

    UtcTimeInstant& operator = (const UtcTimeInstant& otherUtcInstant);

    bool isValid() const;

    bool operator>(const UtcTimeInstant& otherUtcInstant) const ;
    bool operator<(const UtcTimeInstant& otherUtcInstant) const ;
    bool operator>=(const UtcTimeInstant& otherUtcInstant) const ;
    bool operator<=(const UtcTimeInstant& otherUtcInstant) const ;
    bool operator==(const UtcTimeInstant& otherUtcInstant) const ;
    bool operator!=(const UtcTimeInstant& otherUtcInstant) const ;

    UtcTimeInstant& operator+=(const UtcTimeInstant& otherUtcInstant);
    UtcTimeInstant operator+(const UtcTimeInstant& otherUtcInstant) const ;
    UtcTimeInstant operator- (const UtcTimeInstant& otherUtcInstant) const ;
    UtcTimeInstant& operator-=(const UtcTimeInstant& otherUtcInstant);

    friend bool operator>(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend bool operator<(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend bool operator>=(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend bool operator<=(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend bool operator==(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend bool operator!=(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);

    friend bool operator> (const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant);
    friend bool operator< (const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant);
    friend bool operator>=(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant);
    friend bool operator<=(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant);
    friend bool operator==(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant);
    friend bool operator!=(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant);


    friend UtcTimeInstant& operator+=(UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend UtcTimeInstant operator+(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend UtcTimeInstant operator-(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);
    friend UtcTimeInstant& operator-=( UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant);

    legacy_abr::porting::uint64_t operator()() const ;

    operator porting::string()const{
        return toString();
    }

    porting::string toString() const;

private:
    void construct(const char* datetime);
    legacy_abr::porting::uint64_t m_theInstant;

};

}

#endif // UTCTIMEINSTANT_H
