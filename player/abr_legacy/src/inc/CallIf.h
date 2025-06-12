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
 * $Id: TypeSelect.h 4696 2012-06-27 15:34:37Z boweng $
 */
#ifndef CALLIF_H 
#define CALLIF_H

namespace legacy_abr {

/**
 * Call a member function if a compile time condition is true.
 */
template<bool cond>
struct CallIf {
    /**
     * Implementation of caller which doesn't call (condition is false).
     */
    template<typename M, typename F>
    CallIf(M, F) {
    }
};

/**
 * Specialisation of CallIf which calls the member function.
 */
template<>
struct CallIf<true> {
    /**
     * Implementation of caller which does call (condition is true).
     * @param m The instance to call the member function on.
     * @param f The member function pointer to call.
     */
    template<typename M, typename F>
    CallIf(M m, F f) {
        (m.*f)();
    }
};

} // namespace abr

#endif

