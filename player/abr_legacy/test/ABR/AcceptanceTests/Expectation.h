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

#ifndef __EXPECTATION_H__
#define __EXPECTATION_H__

#include "HttpContentDownload.h"
#include <string.h>
#include <queue>

namespace abr {
namespace test {

class Interaction;
class Sequence;

/**
 * An expectation maps directly to an API call made from the ABR library.
 * The basic mechanism for comparing expectations is to see whether the underlying
 * function addresses are the same.
 * Extend this class to provide better expectation matching.
 */
class Expectation {
public:
    /** Expectation queue */
    typedef std::queue<const abr::test::Expectation *> Queue;
    /**
     * Constructor.
     * All expectations are matched to a function and this is specified here.
     */
    Expectation(const void *const func);
    virtual ~Expectation();
    /**
     * Indicates whether the expectation specified matches this object.
     * The base implementation checks for function pointer equality.
     * Derived classes should extend this as necessary.
     */
    virtual bool isMet(const Expectation &e) const;
    /**
     * Return the underlying function pointer.
     */
    operator const void *const() const;
    /**
     * Provide a useful description of this expectation.
     * The base implementation returns nothing.
     */
    virtual std::string describe() const;
    /**
     * Called when this expectation has been matched in the sequence specified.
     */
    virtual void completed(Sequence *const sequence) const;
private:
    const void *const m_func;
};

/**
 * Helper class that provides a default implementation of isMet() by calling operator==(l, r) if the base
 * implementation of isMet() returns true.
 */
template <class DERIVED, void* FUNC>
class ComparableExpectation : public Expectation {
public:
    /**
     * Provide a default constructor to minimise size of derived expectation.
     */
    ComparableExpectation() : Expectation(FUNC) {
    }
    virtual bool isMet(const Expectation &e) const {
        if(Expectation::isMet(e)) {
            return *static_cast<const DERIVED *const>(this) == *static_cast<const DERIVED *const>(&e);
        } else {
            return false;
        }
    }
};

void reportExpectationDifference();

#define DECLARE_EXPECTATION(E, F) class E : public ComparableExpectation<E, F>

} //namespace test
} //namespace abr

#endif //__EXPECTATION_H__
