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

#include "CallbackProxySingleton.h"

namespace abr {

template <typename callbackType, typename T1>
void CallbackProxySingleton1::execute(T1 t1) {
    for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        (*i)->execute(t1);
    }
}

}

