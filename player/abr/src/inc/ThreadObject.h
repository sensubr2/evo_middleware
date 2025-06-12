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
#ifndef THREADOBJECT_H
#define THREADOBJECT_H

#include "AbrCommon.h"

namespace abr {

/**
 * Provides a separate processing thread for a class.
 */
template<typename T>
class ThreadObject : private porting::noncopyable {
public:
  /**
   * Start the thread, binding the thread operator to
   * T::operator()().
   * @param instance The instance to bind.
   */
  void start(T &instance);

  /**
   * Join the thread object.
   */
  void join();

  /// alternative to joining
  void detach();

  /// get the id of the delivery thread member
  porting::thread::id get_id();
private:
#ifdef ABR_BOOST_THREAD_NEW
  /// Thread object.
  porting::thread m_deliveryThread;
#else
  /// Thread object.
  std::auto_ptr<porting::thread> m_deliveryThread;
#endif
};

/**
 * Provide condition.timed_wait across the various implementations (no-boost,
 * boost < 1.35.0, boost >= 1.35.0).
 * @param condition The condition.
 * @param lock The lock to obtain on condition.
 * @param sleepyTime The time to sleep.
 */
template<typename T1, typename T2, typename T3>
bool doTimedWait(T1 &condition, T2 &lock, const T3 sleepyTime);


template<typename T1, typename T2, typename T3, typename Predicate>
bool doTimedWait(T1 &condition, T2 &lock, const T3 sleepyTime, Predicate pred);


} // namespace abr

#include "ThreadObjectInline.h"

#endif

