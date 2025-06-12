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
#ifndef SCOPEDEVENTLISTENERREGISTRATIONINLINE_H
#define SCOPEDEVENTLISTENERREGISTRATIONINLINE_H

#include "ScopedEventListenerRegistration.h"

namespace legacy_abr {

template<typename EventType, typename TargetingPolicy, typename EventListenableType>
ScopedEventListenerRegistration<EventType, TargetingPolicy, EventListenableType>::ScopedEventListenerRegistration(
    EventListenableType &listenable) :
    _listenable(listenable) {
    _listenable.addListener(TargetingPolicy::getTarget());
}

template<typename EventType, typename TargetingPolicy, typename EventListenableType>
ScopedEventListenerRegistration<EventType, TargetingPolicy, EventListenableType>::ScopedEventListenerRegistration(
    EventListenableType &listenable,
    EventType &target) :
    TargetingPolicy(target),
    _listenable(listenable) {
    _listenable.addListener(TargetingPolicy::getTarget());
}

template<typename EventType, typename TargetingPolicy, typename EventListenableType>
ScopedEventListenerRegistration<EventType, TargetingPolicy, EventListenableType>::~ScopedEventListenerRegistration() {
    _listenable.removeListener(TargetingPolicy::getTarget());
}

template<typename EventType>
ScopedEventSpecifiedObjectTarget<EventType>::ScopedEventSpecifiedObjectTarget(EventType &target) : _target(target) {
}

template<typename EventType>
EventType &ScopedEventSpecifiedObjectTarget<EventType>::getTarget() {
    return _target;
}

template<typename EventType>
EventType &ScopedEventInheritanceTarget<EventType>::getTarget() {
    return *this;
}

} // namespace abr

#endif

