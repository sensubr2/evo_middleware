#ifndef ABRSESSIONFACTORYINLINE_H
#define ABRSESSIONFACTORYINLINE_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "AbrSessionFactory.h"

template<typename T>
void AbrSessionFactory::apply(const std::string &sessionName, T &operation) {
    AbrSessionPtr sessionPtr;

    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);

        SessionMapType::const_iterator i = m_sessionMap.find(sessionName);

        if (i != m_sessionMap.end()) {
            sessionPtr = i->second;
        }
    }

    if (sessionPtr.get()) {
        operation(*sessionPtr);
    }
}

template<typename RT, typename F>
static RT AbrSessionFactory::mapCallbackR(F f, ABR_SESSION session) {
    return instance().doMapCallbackR<RT>(f, session);
}

template<typename RT, typename F, typename P1>
static RT AbrSessionFactory::mapCallbackR(F f, ABR_SESSION session, P1 p1) {
    return instance().doMapCallbackR<RT>(f, session, p1);
}

template<typename RT, typename F, typename P1, typename P2>
static RT AbrSessionFactory::mapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2) {
    return instance().doMapCallbackR<RT>(f, session, p1, p2);
}

template<typename RT, typename F, typename P1, typename P2, typename P3, typename P4, typename P5, typename P6>
static RT AbrSessionFactory::mapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3, P4 p4, P5 p5, P6 p6) {
    return instance().doMapCallbackR<RT>(f, session, p1, p2, p3, p4, p5, p6);
}

template<typename F>
static void AbrSessionFactory::mapCallback(F f, ABR_SESSION session) {
    instance().doMapCallback(f, session);
}

template<typename F, typename P1>
static void AbrSessionFactory::mapCallback(F f, ABR_SESSION session, P1 p1) {
    instance().doMapCallback(f, session, p1);
}

template<typename F, typename P1, typename P2>
static void AbrSessionFactory::mapCallback(F f, ABR_SESSION session, P1 p1, P2 p2) {
    instance().doMapCallback(f, session, p1, p2);
}

template<typename F, typename P1, typename P2, typename P3>
static void AbrSessionFactory::mapCallback(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3) {
    instance().doMapCallback(f, session, p1, p2, p3);
}

template<typename T1, typename T2>
bool equalsDerefT1(T1 t1, T2 t2) {
    return *t1 == t2;
}

template<typename RT, typename F>
RT AbrSessionFactory::doMapCallbackR(F f, ABR_SESSION session) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        AbrSession *const sPtr = findSession(lock, session);
    }
    return sPtr ? (sPtr->*f)() : RT();
}

template<typename RT, typename F, typename P1>
RT AbrSessionFactory::doMapCallbackR(F f, ABR_SESSION session, P1 p1) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }
    return sPtr ? (sPtr->*f)(p1) : RT();
}

template<typename RT, typename F, typename P1, typename P2>
RT AbrSessionFactory::doMapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }
    return sPtr ? (sPtr->*f)(p1, p2) : RT();
}

template<typename RT, typename F, typename P1, typename P2, typename P3, typename P4, typename P5, typename P6>
RT AbrSessionFactory::doMapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3, P4 p4, P5 p5, P6 p6) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }
    return sPtr ? (sPtr->*f)(p1, p2, p3, p4, p5, p6) : RT();
}

template<typename F>
void AbrSessionFactory::doMapCallback(F f, ABR_SESSION session) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }

    if (sPtr) {
        (sPtr->*f)();
    }
}

template<typename F, typename P1>
void AbrSessionFactory::doMapCallback(F f, ABR_SESSION session, P1 p1) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }

    if (sPtr) {
        (sPtr->*f)(p1);
    }
}

template<typename F, typename P1, typename P2>
void AbrSessionFactory::doMapCallback(F f, ABR_SESSION session, P1 p1, P2 p2) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }

    if (sPtr) {
        (sPtr->*f)(p1, p2);
    }
}

template<typename F, typename P1, typename P2, typename P3>
void AbrSessionFactory::doMapCallback(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3) {
    AbrSession *sPtr = 0;
    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        sPtr = findSession(lock, session);
    }

    if (sPtr) {
        (sPtr->*f)(p1, p2, p3);
    }
}

#endif TESTER_ENABLE_WEB_INTERFACE

#endif
