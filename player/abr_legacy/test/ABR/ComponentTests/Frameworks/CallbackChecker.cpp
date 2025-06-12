/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "CallbackChecker.h"
#include "CallbackProxySingleton.h"

namespace abr {

template<>
std::string toString<int>(const int &v) {
    return toStandardString(v);
}

template<>
std::string toString<unsigned long>(const unsigned long &v) {
    return toStandardString(v);
}

template<>
std::string toString<ABR_STATUS>(const ABR_STATUS &v) {
    return toStandardString(v);
}

template<>
std::string toString<ABR_DELIVERY_MODE>(const ABR_DELIVERY_MODE &v) {
    return toStandardString(v);
}

template<>
std::string toString<ABR_RENDER_TYPE>(const ABR_RENDER_TYPE &v) {
    return toStandardString(v);
}

}
