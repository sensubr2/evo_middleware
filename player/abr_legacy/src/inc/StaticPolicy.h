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
#ifndef STATICPOLICY_H 
#define STATICPOLICY_H

#include "AbrCommon.h"

#ifdef ABR_USE_LOCAL_STATICS
#define ABR_STATIC_POLICY legacy_abr::LocalStaticInitialisation
#else
#define ABR_STATIC_POLICY legacy_abr::GlobalStaticInitialisation
#endif

namespace legacy_abr {

/**
 * Static policy for local initialisation.
 * This policy requires that the compiler provide local static locking
 * initialisation.
 * @param T The type of the static.
 * @param F The initializer method to use for this static.
 */
template<typename T, typename F>
struct LocalStaticInitialisation {
  /**
   * Declare a global static that will use local initialisation.
   */
  LocalStaticInitialisation() : m_initialiser(0) {
  }

  /**
   * Declare a global static that will use local initialisation.
   * @param f The initializer to use.
   */
  LocalStaticInitialisation(F f) : m_initialiser(f) {
  }

  /**
   * Return the static instance.
   * @return the static instance.
   */
  T &instance() {
    // Localised storage.
    static T v = m_initialiser ? m_initialiser() : T();
    return v;
  }
 
  /**
   * Return the static instance.
   * @return the static instance.
   */
  const T &instance() const {
    // Stealing constness, but we'll give it back.
    return const_cast<LocalStaticInitialisation<T, F> *>(this)->instance();
  }

private:
  // Function stored for runtime initialisation.
  F m_initialiser;
};

/**
 * Static policy specialisation for local initialisation of objects that requires
 * no special initialization function.
 * This policy requires that the compiler provide local static locking
 * initialisation.
 * @param T The type of the static.
 */
template<typename T>
struct LocalStaticInitialisation<T, void> {
  /**
   * Return the static instance.
   * @return the static instance.
   */
  T &instance() {
    static T v;
    return v;
  }

  /**
   * Return the static instance.
   * @return the static instance.
   */
  const T &instance() const {
    // Stealing constness, but we'll give it back.
    return const_cast<LocalStaticInitialisation<T, void> *>(this)->instance();
  }
};

/**
 * Provide global static initialisation.
 * Since global static intialisation is single threaded, this initialisation 
 * method requires no compiler support for local static initialisation locking.
 */
template<typename T, typename F>
struct GlobalStaticInitialisation {
  /**
   * Default construct member.
   */
  GlobalStaticInitialisation() {
  }

  /**
   * Construct the member.
   */
  GlobalStaticInitialisation(F f) : m_instance(f()) {
  }

  /**
   * Return the static instance.
   * @return the static instance.
   */
  T &instance() {
    return m_instance;
  }

  /**
   * Return the static instance.
   * @return the static instance.
   */
  const T &instance() const {
    return m_instance;
  }

private:
  /// Global static instance.
  T m_instance;
};

/**
 * Encapsulate the static policy as a simple typename.
 * @param T The type of the static variable.
 * @param GlobalStaticPolicy The policy template to apply for static initialization.
 * @param F the function to use for static value initialization.
 */
template<typename T, template <typename, typename> class GlobalStaticPolicy, typename F = T(*)()>
struct Static : GlobalStaticPolicy<T, F>, NotAllocatable {
  /**
   * Static initialisation.
   */
  Static() {
  }

  /**
   * Construct the global static instance.
   * @param f The function to use for static value initialization.
   */
  explicit Static(F f) : GlobalStaticPolicy<T, F>(f) {
  }

  /**
   * @return Static instance.
   */
  operator T &() {
    return GlobalStaticPolicy<T, F>::instance();
  }

  /**
   * @return Static instance.
   */
  operator const T &() const {
    return GlobalStaticPolicy<T, F>::instance();
  }
};

} // namespace abr

#endif

