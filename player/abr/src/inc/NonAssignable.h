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
#ifndef NONASSIGNABLE_H
#define NONASSIGNABLE_H

namespace abr {

/**
 * Allow compiler generated copy and assignment operators to be used where
 * there are noncopyable members.
 *
 * For instance, assume we have a class we want to make copyable so that we can
 * store them in a standard container.  Now assume that all of the members we 
 * have added are also copyable, except for a single mutex instance which is
 * noncopyable.  It would make sense to use the compiler generated copy 
 * constructor for this purpose, but since the compiler knows that one of the
 * members is not copyable it will not create an implicit copy constructor.
 * 
 * Using this class we can wrap the noncopyable member and allow a copy to 
 * result in the creation of a new instance of the otherwise noncopyable 
 * member.  For our noncopyable mutex this will result in a new mutex for
 * the new instance of the class, which is what we intend.  This saves us
 * creating and maintaining forever more a hand-rolled copy constructor.
 */
template<typename T>
class NonAssignable {
public:
    /**
     * Default construct.
     */
    NonAssignable() : m_value() {}

    /**
     * Copy construction will result in default construct.
     */
    NonAssignable(const NonAssignable<T> &) : m_value() {}

    /**
     * Construct from copy value.
     */
    template<typename T2>
    explicit NonAssignable(const T2 &v1) : m_value(v1) {}

    /**
     * Assignment has no effect
     */
    // cppcheck-suppress operatorEqVarError
    NonAssignable<T> &operator=(const NonAssignable<T> &) {
        return *this;
    }

    /**
     * Assignment from non-copy is okay.
     * @param v1 Value to assign.
     */
    template<typename T2>
    T &operator=(const T2 &v1) {
        m_value = v1;
        return m_value;
    }

    /**
     * Non-const access to underlying value.
     * @return Underlying value.
     */
    operator T&() {
        return m_value;
    }

    /**
     * Const access to underlying value.
     * @return Underlying value.
     */
    operator const T&() const {
        return m_value;
    }
private:
    /** Underlying value. */
    T m_value;
};

} // namespace abr

#endif

