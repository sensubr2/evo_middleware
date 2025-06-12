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
#ifndef THREADOBJECTINLINE_H
#define THREADOBJECTINLINE_H

#include "ThreadObject.h"

#include <errno.h>

namespace abr {

template<typename T>
void ThreadObject<T>::start(T &instance) {
#ifdef ABR_BOOST_THREAD_NEW
    porting::thread newThread(&T::operator(), &instance);
    m_deliveryThread.swap(newThread);
#else
    m_deliveryThread.reset(new porting::thread(porting::bind(&T::operator(), &instance)));
#endif
}

template<typename T>
void ThreadObject<T>::join() {
#ifdef ABR_BOOST_THREAD_NEW
    m_deliveryThread.join();
#else
    if (m_deliveryThread.get()) {
        m_deliveryThread->join();
    }
#endif
}

template<typename T>
void ThreadObject<T>::detach() {
#ifdef ABR_BOOST_THREAD_NEW
    m_deliveryThread.detach();
#else
    if (m_deliveryThread.get()) {
        m_deliveryThread->detach();
    }
#endif
}

template<typename T>
porting::thread::id ThreadObject<T>::get_id() {
#ifdef ABR_BOOST_THREAD_NEW
    return m_deliveryThread.get_id();
#else
    if (m_deliveryThread.get()) {
        return m_deliveryThread->get_id();
    }
    else {
        return -1;
    }
#endif
}

template<typename T1, typename T2, typename T3, typename Predicate>
bool doTimedWait(T1 &condition, T2 &lock, const T3 sleepyTime, Predicate pred) {
#ifdef ABR_NO_BOOST
    return !condition.timed_wait(lock, sleepyTime, pred);
#else
#if defined ABR_BOOST_THREAD_NEW
    return !condition.timed_wait(lock, porting::milliseconds(sleepyTime), pred);
#else
    enum {
        NS_IN_MS = 1000000,
        NS_IN_SEC = NS_IN_MS * 1000,
    };
    porting::xtime t;
    porting::xtime_get(&t, porting::TIME_UTC);
    t.nsec += sleepyTime * NS_IN_MS;
    t.sec += t.nsec / NS_IN_SEC;
    t.nsec %= NS_IN_SEC;
    return !condition.timed_wait(lock, t, pred);
#endif
#endif
}

} // namespace abr

#endif

