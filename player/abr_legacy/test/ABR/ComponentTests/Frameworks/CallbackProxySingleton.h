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
#ifndef CALLBACKPROXYSINGLETON_H
#define CALLBACKPROXYSINGLETON_H

#include "AbrCommon.h"
#include "CallbackProxy.h"

#include <iostream> // For making pretty colours.
#include <cstdlib>


namespace abr {

template <typename callbackType, typename T1>
class CallbackProxySingleton1 {
public:
    static CallbackProxySingleton1 &instance() {
        static CallbackProxySingleton1 singleton;
        return singleton;
    }
    void addProxy(porting::shared_ptr<CallbackProxy1<callbackType, T1> > proxy) {
        m_proxies.push_back(proxy);
    }

    void execute(T1 t1) {
        for (typename CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            (*i)->execute(t1);
        }
    }
private:
    typedef porting::list<porting::shared_ptr<CallbackProxy1<callbackType, T1> > > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1, typename T2>
class CallbackProxySingleton2 {
public:
    static CallbackProxySingleton2 &instance() {
        static CallbackProxySingleton2 singleton;
        return singleton;
    }
    void addProxy(porting::shared_ptr<CallbackProxy2<callbackType, T1, T2> > proxy) {
        m_proxies.push_back(proxy);
    }

    void execute(T1 t1, T2 t2) {
        for (typename CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            (*i)->execute(t1, t2);
        }
    }
private:
    typedef porting::list<porting::shared_ptr<CallbackProxy2<callbackType, T1, T2> > > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1, typename T2, typename T3>
class CallbackProxySingleton3 {
public:
    static CallbackProxySingleton3 &instance() {
        static CallbackProxySingleton3 singleton;
        return singleton;
    }
    void addProxy(porting::shared_ptr<CallbackProxy3<callbackType, T1, T2, T3> > proxy) {
        m_proxies.push_back(proxy);
    }

    void execute(T1 t1, T2 t2, T3 t3) {
        for (typename CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            (*i)->execute(t1, t2, t3);
        }
    }
private:
    typedef porting::list<porting::shared_ptr<CallbackProxy3<callbackType, T1, T2, T3> > > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4>
class CallbackProxySingleton4 {
public:
    static CallbackProxySingleton4 &instance() {
        static CallbackProxySingleton4 singleton;
        return singleton;
    }
    void addProxy(porting::shared_ptr<CallbackProxy4<callbackType, T1, T2, T3, T4> > proxy) {
        m_proxies.push_back(proxy);
    }

    void execute(T1 t1, T2 t2, T3 t3, T4 t4) {
        for (typename CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            (*i)->execute(t1, t2, t3, t4);
        }
    }
private:
    typedef porting::list<porting::shared_ptr<CallbackProxy4<callbackType, T1, T2, T3, T4> > >CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5>
class CallbackProxySingleton5 {
public:
    static CallbackProxySingleton5 &instance() {
        static CallbackProxySingleton5 singleton;
        return singleton;
    }
    void addProxy(porting::shared_ptr<CallbackProxy5<callbackType, T1, T2, T3, T4, T5> > proxy) {
        m_proxies.push_back(proxy);
    }

    void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) {
        for (typename CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            (*i)->execute(t1, t2, t3, t4, t5);
        }
    }
private:
    typedef porting::list<porting::shared_ptr<CallbackProxy5<callbackType, T1, T2, T3, T4, T5> > > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
class CallbackProxySingleton6 {
public:
    static CallbackProxySingleton6 &instance() {
        static CallbackProxySingleton6 singleton;
        return singleton;
    }

    void addProxy(porting::shared_ptr<CallbackProxy6<callbackType, T1, T2, T3, T4, T5, T6> > proxy) {
        m_proxies.push_back(proxy);
    }

    void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6) {
        for (typename CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            (*i)->execute(t1, t2, t3, t4, t5, t6);
        }
    }

private:
    typedef porting::list<porting::shared_ptr<CallbackProxy6<callbackType, T1, T2, T3, T4, T5, T6> > > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};



};

#endif
