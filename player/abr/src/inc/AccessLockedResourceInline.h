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
#ifndef ACCESSLOCKEDRESOURCEINLINE_H
#define ACCESSLOCKEDRESOURCEINLINE_H

#include "AccessLockedResource.h"

namespace abr {

template<typename T>
AccessLockedResource<T>::ReadAccess::ReadAccess(const AccessLockedResource<T> &t) : m_accessLock(t) {
    porting::mutex::scoped_lock lock(m_accessLock.m_lockMutex);

    struct predicate : public porting::ConditionPredicate::Predicate {
        const typename AccessLockedResource<T>::ReadAccess& self;
        predicate(const typename AccessLockedResource<T>::ReadAccess& _self):self(_self) {}
        bool operator ()() {
            return self.m_accessLock.m_writeLocks == 0;
        }
    };
    predicate p(*this);

    m_accessLock.m_lockFreedCondition.wait(lock, porting::ConditionPredicate(p));

    ++m_accessLock.m_readLocks;
}

template<typename T>
AccessLockedResource<T>::ReadAccess::~ReadAccess() {
    porting::mutex::scoped_lock lock(m_accessLock.m_lockMutex);
    --m_accessLock.m_readLocks;
    m_accessLock.m_lockFreedCondition.notify_all();
}

template<typename T>
AccessLockedResource<T>::ReadAccess::operator const T&() const {
    return m_accessLock.m_resource;
}

template<typename T>
AccessLockedResource<T>::WriteAccess::WriteAccess(AccessLockedResource<T> &t) : m_accessLock(t) {
    porting::mutex::scoped_lock lock(m_accessLock.m_lockMutex);

    struct predicate : public porting::ConditionPredicate::Predicate {
        const typename AccessLockedResource<T>::WriteAccess& self;
        predicate(const typename AccessLockedResource<T>::WriteAccess& _self):self(_self) {}
        bool operator ()() {
            return (self.m_accessLock.m_writeLocks == 0 && self.m_accessLock.m_readLocks == 0 );
        }
    };
    predicate p(*this);

    m_accessLock.m_lockFreedCondition.wait(lock, porting::ConditionPredicate(p));

    ++m_accessLock.m_writeLocks;
}

template<typename T>
AccessLockedResource<T>::WriteAccess::~WriteAccess() {
    porting::mutex::scoped_lock lock(m_accessLock.m_lockMutex);

    --m_accessLock.m_writeLocks;
    m_accessLock.m_lockFreedCondition.notify_all();
}

template<typename T>
AccessLockedResource<T>::WriteAccess::operator T&() {
    return m_accessLock.m_resource;
}

} // namespace abr

#endif
