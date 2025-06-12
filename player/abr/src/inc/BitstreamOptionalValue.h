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
#ifndef BITSTREAMOPTIONALVALUE_H
#define BITSTREAMOPTIONALVALUE_H 

#include "PortableObjects.h"
#include "Primitive.h"

namespace bitstream {

struct OptionalValueType {};

/**
 * A class to wrap values which are optional in a bitstream structure.
 */
template<typename T>
struct OptionalValue : OptionalValueType {
public:
    /// A typedef for the configured data type for the optional value.
    typedef T DataType;
    /**
     * Default constructor.
     */
    OptionalValue();

    /**
     * Copy constructor to allow object copying of bitstream structures.
     * Implemented in terms of assignment operator.
     * @param r The optional value to copy.
     */
    OptionalValue(const OptionalValue &r);

    /**
     * Assignment operator which assigns an optional value.
     * @param value The value to set.
     */
    T &operator=(const T &value);

    /**
     * Assignment operator which copies the value of another optional value.
     * @param value The optional value to assign.
     */
    OptionalValue<T> &operator=(const OptionalValue<T> &value);

    /**
     * Parse value from a parser if the isPresent flag is set.
     * @param parser The parser to consume from.
     * @param isPresent Whether to set the optional value.
     * @return True if parsed successfully.
     */
    template<typename ParserType>
    bool parse(ParserType &parser, bool isPresent);

    /**
     * Return a pointer to the underlying value.
     * @return A pointer to the underlying value, or null if not set.
     */
    const T *get() const;

    /**
     * Deference operator with implementation deferred to auto_ptr.
     * @return Pointer to value, or null if not set.
     */
    const T *operator->() const;

    /**
     * Deference operator with implementation deferred to auto_ptr.
     * @return Reference to value.
     */
    const T &operator*() const;

    /**
     * Deference operator with implementation deferred to auto_ptr.
     * @return Pointer to value, or null if not set.
     */
    T *operator->();

    /**
     * Deference operator with implementation deferred to auto_ptr.
     * @return Reference to value.
     */
    T &operator*();

    /**
     * Clear the optional value.
     */
    void clear();

    /**
     * Populate the optional value with a default T if it is not cleared.
     */
    void set();

    /**
     * Return the size of the contained value in bits.
     * @return The size of the contained value, or 0 if not set.
     */
    int getSizeBits() const;

private:
    /// The optional value.
    T m_value;
    /// A flag to indicate if the optional value is set.
    Primitive<bool> m_valueIsSet;
};

} // namespace bitstream

#include "BitstreamOptionalValueInline.h"

#endif

