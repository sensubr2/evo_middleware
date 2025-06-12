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
 * $Id: $
 */
 
#ifndef SCOPEDEVENTLISTENERREGISTRATION_H
#define SCOPEDEVENTLISTENERREGISTRATION_H

#include "EventListenable.h"

namespace legacy_abr {

/**
 * An event listener which automatically registers and deregisters an object as
 * a listener to a listenable type when the instance enters and leaves a scope.
 * @param EventType The type of event to register and deregister a listener for.
 * @param TargetingPolicy The targeting policy to use for deriving the target.
 */
template<typename EventType, typename TargetingPolicy, typename EventListenableType = EventListenable<EventType> >
class ScopedEventListenerRegistration : public TargetingPolicy {
public:
    /**
     * A simple constructor which registers a listenable type for targeting
     * policies that take 0 parameters.
     * @param listenable The target listenable object.
     */
    explicit ScopedEventListenerRegistration(EventListenableType &listenable);

    /**
     * A simple constructor which registers a listenable type for targeting
     * policies that take 1 parameter of event type.
     * @param listenable The target listenable object.
     * @param target The target listener object to pass to the targeting policy.
     */
    ScopedEventListenerRegistration(EventListenableType &listenable, EventType &target);

    /**
     * A destructor which deregisters the registered listener.
     */
    virtual ~ScopedEventListenerRegistration();
private:
    /** The target event listenable. */
    EventListenableType &_listenable;
};

/**
 * Scope the registration of an event listener based on a target object.
 * When this policy is used in conjunction with ScopedEventListenerRegistration
 * the object registered with the listener will be the object provided during
 * construction.
 * @param EventType The event to register to.
 */
template<typename EventType>
class ScopedEventSpecifiedObjectTarget {
protected:
    /**
     * Construct the policy, specifying the target to register.
     * @param target The target object to register as the listener.
     */
    ScopedEventSpecifiedObjectTarget(EventType &target);

    /**
     * Return the target specified at construction.
     * @return the target specified at construction.
     */
    EventType &getTarget();

private:
    /// The target listener to register with the listenable interface.
    EventType &_target;
};

/**
 * Scope the registration of an event listener based on class inheritance.
 * When this policy is used in conjunction with ScopedEventListenerRegistration
 * the object registered with the listener will be *this, where *this will be a
 * base class another object which implements the methods of the listener
 * interface.
 * @param EventType The event to register to.
 */
template<typename EventType>
class ScopedEventInheritanceTarget : public EventType {
public:
    /**
     * Return *this for registering with the listenable interface.
     * @return Always returns *this.
     */
    EventType &getTarget();
};

} // namespace abr

#include "ScopedEventListenerRegistrationInline.h"

#endif

