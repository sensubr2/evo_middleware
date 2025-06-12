/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CALLBACKPROXY_H
#define CALLBACKPROXY_H

#include "AbrCommon.h"

#include "HttpTypesAsync.h"

namespace abr {

class CallbackProxy {
public:
    void addProxy(porting::shared_ptr<CallbackProxy>proxy) {
        m_proxies.push_back(proxy);
    }

    virtual ~CallbackProxy() {}

    typedef porting::list<porting::shared_ptr<CallbackProxy> > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1>
class CallbackProxy1 : public CallbackProxy {
public:
    virtual void execute(T1 t1) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy1<callbackType, T1> *>(i->get())->execute(t1);
        }
    }

    virtual ~CallbackProxy1() {}
};

template <typename callbackType, typename T1, typename T2>
class CallbackProxy2 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy2<callbackType, T1, T2> *>(i->get())->execute(t1, t2);
        }
    }

    virtual ~CallbackProxy2() {}
};

template <typename callbackType, typename T1, typename T2, typename T3>
class CallbackProxy3 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy3<callbackType, T1, T2, T3> *>(i->get())->execute(t1, t2, t3);
        }
    }

    virtual ~CallbackProxy3() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4>
class CallbackProxy4 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy4<callbackType, T1, T2, T3, T4> *>(i->get())->execute(t1, t2, t3, t4);
        }
    }

    virtual ~CallbackProxy4() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5>
class CallbackProxy5 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy5<callbackType, T1, T2, T3, T4, T5> *>(i->get())->execute(t1, t2, t3, t4, t5);
        }
    }

    virtual ~CallbackProxy5() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
class CallbackProxy6 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy6<callbackType, T1, T2, T3, T4, T5, T6> *>(i->get())->execute(t1, t2, t3, t4, t5, t6);
        }
    }

    virtual ~CallbackProxy6() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
class CallbackProxy7 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6, T7 t7) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy7<callbackType, T1, T2, T3, T4, T5, T6, T7> *>(i->get())->execute(t1, t2, t3, t4, t5, t6, t7);
        }
    }

    virtual ~CallbackProxy7() {}
};

} // namespace abr

#endif

