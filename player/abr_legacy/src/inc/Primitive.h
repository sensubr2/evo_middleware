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
#ifndef PRIMITIVE_H
#define PRIMITIVE_H

/**
 * A wrapper for built-in primitive types to ensure that they are 
 * implicitly zero-initialized.
 */
template<typename T, T V = T()>
class Primitive {
public:
    /// Encapsulated type.
    typedef T Type;

    /**
     * Default constructor which zero initializes storage.
     */
    Primitive();

    /**
     * Construct which intializes storage with a value.
     * @param v The value to initialize m_storage with.
     */
    template<typename T2>
    Primitive(const T2 &v);

    /**
     * Assignment operator.
     * @param v The value to assign.
     */
    template<typename T2>
    T &operator=(const T2 &v);

    /**
     * Conversion operator.
     * @return storage.
     */
    operator T&();

    /**
     * Const conversion operator.
     * @return storage.
     */
    operator const T&() const;

    /**
     * Returns stored value, removing need for cast.
     * @return Stored value.
     */
    const T &value() const;

    /**
     * Returns stored value, removing need for cast.
     * @return Stored value.
     */
    T &value();

private:
    /** Underlying storage for this primitive. */
    T m_storage;
};

#include "PrimitiveInline.h"

#endif
