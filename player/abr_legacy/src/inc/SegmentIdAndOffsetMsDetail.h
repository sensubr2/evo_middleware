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
#ifndef SEGMENTIDANDOFFSETMSDETAIL_H
#define SEGMENTIDANDOFFSETMSDETAIL_H

#include "AbrCommon.h"

namespace legacy_abr {

/// Forward declaration, used by detail classes to reference container.
struct SegmentIdAndOffsetMs;

/**
 * A template base class for segment id and offset ms members of SegmentIdAndOffsetMs.
 * Instances behave like a limited integer type, with += and -= operators and a 
 * conversion operator to return the current value.  Modifying operators are 
 * delegated to the owning SegmentIdAndOffsetMs instance to ensure that the offset
 * wraps at the segment duration and modifies the segment id.
 * @param ImplType The instantiated type of 
 */
template<typename ImplType, typename T>
struct SegmentIdAndOffsetMsBaseType {
    /// We need to provide private access to allow the owner to modify the 
    /// underlying value.
    friend struct SegmentIdAndOffsetMs;
    friend SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &, const porting::int64_t &);
    friend SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &, const SegmentIdAndOffsetMs &);
    friend SegmentIdAndOffsetMs operator-(const SegmentIdAndOffsetMs &, const porting::uint64_t &);

public:
    /** 
     * User interface to increment this field by the given value.
     * Implementation is delegated to the owning container.
     * @param value The amount to increment by.
     */
    ImplType &operator+=(const T value);

    /** 
     * User interface to decrement this field by the given value.
     * Implementation is delegated to the owning container.
     * @param value The amount to decrement by.
     */
    ImplType &operator-=(const T value);

    /**
     * A conversion operator returning the underlying value.
     * @return This fields current value.
     */
    operator T() const;

protected:
    /**
     * Constructor which takes a reference to the owning SegmentIdAndOffsetMs and
     * an initial value to use.
     * @param owner A reference to the SegmentIdAndOffsetMs this is a member of.
     * @param value The initial value to assign to this instance.
     */
    SegmentIdAndOffsetMsBaseType(SegmentIdAndOffsetMs &owner, T value);

    /** 
     * Copy constructor.
     */
    SegmentIdAndOffsetMsBaseType(const SegmentIdAndOffsetMsBaseType<ImplType, T> &r);

    /** 
     * Assignment operator.
     * Takes a copy of the value of the second instance.
     */
    SegmentIdAndOffsetMsBaseType &operator=(const SegmentIdAndOffsetMsBaseType<ImplType, T> &r);

private:
    /// A reference to the owning container.
    SegmentIdAndOffsetMs &m_owner;

    /// The current value of this field.
    T m_value;
};

/**
 * A segment id field providing limited manipulation of the segment id values.
 */
struct SegmentId : public SegmentIdAndOffsetMsBaseType<SegmentId, unsigned long> {
    /// Friend owning class to allow compiler generated assignment operator.
    friend struct SegmentIdAndOffsetMs;
private:
    /**
     * Create a new segment id field with the given owner and initial value.
     * @param owner The owner of this segment id field.
     * @param value The initial value of this field.
     */
    SegmentId(SegmentIdAndOffsetMs &owner, const unsigned long value = 0);

    /**
     * Private copy constructor.
     */
    SegmentId(const SegmentId &segmentId) : SegmentIdAndOffsetMsBaseType<SegmentId, unsigned long>(segmentId) {}
};

/**
 * An offset ms field providing limited manipulation of the offset ms values.
 */
struct OffsetMs : public SegmentIdAndOffsetMsBaseType<OffsetMs, long> {
    /// Friend owning class to allow compiler generated assignment operator.
    friend struct SegmentIdAndOffsetMs;
private:
    /**
     * Create a new offset ms field with the given owner and initial value.
     * @param owner The owner of this offset ms field.
     * @param value The initial value of this field.
     */
    OffsetMs(SegmentIdAndOffsetMs &owner, const long value = 0);
    
    /**
     * Private copy constructor.
     */
    OffsetMs(const OffsetMs &offsetMs) : SegmentIdAndOffsetMsBaseType<OffsetMs, long>(offsetMs) {}
};

} // namespace abr

#endif
