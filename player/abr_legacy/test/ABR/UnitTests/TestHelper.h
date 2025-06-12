/*
 * Copyright (c) 2013: NDS Limited 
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
 * $Id: TestHelper.h 7269 2013-09-06 14:11:20Z boweng $
 */

#ifndef __TEST_HELPER_H__
#define __TEST_HELPER_H__

namespace abr {
namespace test {

bool isDebugging();

template<typename T, typename C, typename M, typename F>
void chattyWait(T t, C &c, M &l, F f) {
    const bool loopForever = isDebugging();

    for(int x=0;f() > 0 && (loopForever || (x<20 && !loopForever));++x) {
        if(c.timed_wait(l, t)) {
            break;
        } else {
            LOG_WARNING("Still waiting for status notification ...");
        }
    }
}

template<typename F, typename T>
struct bind0 {
  bind0(F f, T p) : m_f(f), m_p(p) {
  }

  int operator()() {
    return (m_p->*m_f)();
  }

private:
  F m_f;
  T m_p;
};

template<typename F, typename T>
bind0<F, T> bind(F f, T p) {
  return bind0<F, T>(f, p);
}

} //namespace test
} //namespace abr

#endif //__TEST_HELPER_H__
