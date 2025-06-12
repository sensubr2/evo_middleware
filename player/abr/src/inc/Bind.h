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
#ifndef BIND_H
#define BIND_H

/**
 * This class includes a rubbish implementation of an extreme subset of
 * boost::bind.  I think we should consider compiling against boost for
 * the parts that are header-only libraries.
 *
 * This implementation supports binding to a member function, with the
 * second parameter as the member to bind to.
 */

enum Placement_1 { _1 = 1 };
enum Placement_2 { _2 = 2 };
enum Placement_3 { _3 = 3 };
enum Placement_4 { _4 = 4 };
enum Placement_5 { _5 = 5 };

namespace abr {

namespace porting {

template<typename F>
struct bind1 {
  bind1(F f, Placement_1 p1) : m_f(f) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)();
  }

private:
  F m_f;
};

template<typename F, typename T2>
struct bind2 {
  bind2(F f, Placement_1 p1, T2 p2) : m_f(f), m_p2(p2) {
  }

  bind2(F f, T2 p1, Placement_1 p2, Placement_2 p3, Placement_3 p4, Placement_4 p5) : m_f(f), m_p2(p1) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)(m_p2);
  }

  template<typename A1, typename A2, typename A3, typename A4>
  void operator()(A1 a1, A2 a2, A3 a3, A4 a4) {
    (m_p2->*m_f)(a1, a2, a3, a4);
  }
private:
  F m_f;
  T2 m_p2;
};

template<typename F, typename T2, typename T3>
struct bind3 {
  bind3(F f, Placement_1 p1, T2 p2, T3 p3) : m_f(f), m_p2(p2), m_p3(p3) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)(m_p2, m_p3);
  }
private:
  F m_f;
  T2 m_p2;
  T3 m_p3;
};

template<typename F, typename T2, typename T3, typename T4>
struct bind4 {
  bind4(F f, Placement_1 p1, T2 p2, T3 p3, T4 p4) : m_f(f), m_p2(p2), m_p3(p3), m_p4(p4) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)(m_p2, m_p3, m_p4);
  }
private:
  F m_f;
  T2 m_p2;
  T3 m_p3;
  T4 m_p4;
};

template<typename F, typename T2, typename T3, typename T4, typename T5>
struct bind5 {
  bind5(F f, Placement_1 p1, T2 p2, T3 p3, T4 p4, T5 p5) : m_f(f), m_p2(p2), m_p3(p3), m_p4(p4), m_p5(p5) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)(m_p2, m_p3, m_p4, m_p5);
  }
private:
  F m_f;
  T2 m_p2;
  T3 m_p3;
  T4 m_p4;
  T5 m_p5;
};

template<typename F, typename T2, typename T3, typename T4, typename T5, typename T6>
struct bind6 {
  bind6(F f, Placement_1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6) : m_f(f), m_p2(p2), m_p3(p3), m_p4(p4), m_p5(p5), m_p6(p6) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)(m_p2, m_p3, m_p4, m_p5, m_p6);
  }
private:
  F m_f;
  T2 m_p2;
  T3 m_p3;
  T4 m_p4;
  T5 m_p5;
  T6 m_p6;
};

template<typename F, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
struct bind7 {
    bind7(F f, Placement_1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7) : m_f(f), m_p2(p2), m_p3(p3), m_p4(p4), m_p5(p5), m_p6(p6), m_p7(p7) {
  }

  template<typename T1>
  void operator()(T1 p1) {
    (p1->*m_f)(m_p2, m_p3, m_p4, m_p5, m_p6, m_p7);
  }
private:
  F m_f;
  T2 m_p2;
  T3 m_p3;
  T4 m_p4;
  T5 m_p5;
  T6 m_p6;
  T7 m_p7;
};


template<typename F>
bind1<F> bind(F f, Placement_1 p1) {
  return bind1<F>(f, p1);
}

template<typename F, typename T2>
bind2<F, T2> bind(F f, Placement_1 p1, T2 t2) {
  return bind2<F, T2>(f, p1, t2);
}

template<typename F, typename T2, typename T3>
bind3<F, T2, T3> bind(F f, Placement_1 p1, T2 t2, T3 t3) {
  return bind3<F, T2, T3>(f, p1, t2, t3);
}

template<typename F, typename T1>
bind2<F, T1> bind(F f, T1 p1, Placement_1 p2, Placement_2 p3, Placement_3 p4, Placement_4 p5) {
  return bind2<F, T1>(f, p1, p2, p3, p4, p5);
}

template<typename F, typename T2, typename T3, typename T4>
bind4<F, T2, T3, T4> bind(F f, Placement_1 p1, T2 t2, T3 t3, T4 t4) {
  return bind4<F, T2, T3, T4>(f, p1, t2, t3, t4);
}

template<typename F, typename T2, typename T3, typename T4, typename T5>
bind5<F, T2, T3, T4, T5> bind(F f, Placement_1 p1, T2 t2, T3 t3, T4 t4, T5 t5) {
  return bind5<F, T2, T3, T4, T5>(f, p1, t2, t3, t4, t5);
}

template<typename F, typename T2, typename T3, typename T4, typename T5, typename T6>
bind6<F, T2, T3, T4, T5, T6> bind(F f, Placement_1 p1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6) {
  return bind6<F, T2, T3, T4, T5, T6>(f, p1, t2, t3, t4, t5, t6);
}

template<typename F, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
bind7<F, T2, T3, T4, T5, T6, T7> bind(F f, Placement_1 p1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6, T7 t7) {
  return bind7<F, T2, T3, T4, T5, T6, T7>(f, p1, t2, t3, t4, t5, t6, t7);
}



} // namespace porting

} // namespace abr

#endif

