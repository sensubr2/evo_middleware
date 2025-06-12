#include "AbrDeliverProxySingleton.h"

#ifdef ABR_USE_STREAM_FLAGS
void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags);
#else
void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);
#endif

#ifdef ABR_USE_STREAM_FLAGS
void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags) {
    AbrDeliverProxySingleton::instance().handleData(session, data, dataLength, streamFlags);
#else
void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    AbrDeliverProxySingleton::instance().handleData(session, data, dataLength);
#endif
}

#ifdef ABR_USE_STREAM_FLAGS
void proxyHandlePes(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
    AbrDeliverProxySingleton::instance().handlePes(session, pes, streamFlags);
#else
void proxyHandlePes(ABR_SESSION session, const ABR_PES *const pes) {
    AbrDeliverProxySingleton::instance().handlePes(session, pes);
#endif
}

AbrDeliverProxySingleton::AbrDeliverProxySingleton() { 
}

AbrDeliverProxySingleton &AbrDeliverProxySingleton::instance() {
    static AbrDeliverProxySingleton singleton;
    return singleton;
}

void AbrDeliverProxySingleton::addProxy(DeliverProxy *proxy) {
    m_proxies.push_back(proxy);
}

#ifdef ABR_USE_STREAM_FLAGS
void AbrDeliverProxySingleton::handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags) {

    for (DeliverProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        (*i)->handleData(session, data, dataLength, streamFlags);
    }

    if (m_finalDataCallback) {
        m_finalDataCallback(session, data, dataLength, streamFlags);
    }
}

void AbrDeliverProxySingleton::handlePes(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {

    for (DeliverProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        (*i)->handlePes(session, pes, streamFlags);
    }

    if (m_finalPesCallback) {
        m_finalPesCallback(session, pes, streamFlags);
    }
}
#else
void AbrDeliverProxySingleton::handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {

    for (DeliverProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        (*i)->handleData(session, data, dataLength);
    }

    if (m_finalDataCallback) {
        m_finalDataCallback(session, data, dataLength);
    }
}

void AbrDeliverProxySingleton::handlePes(ABR_SESSION session, const ABR_PES *const pes) {

    for (DeliverProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        (*i)->handlePes(session, pes);
    }

    if (m_finalPesCallback) {
        m_finalPesCallback(session, pes);
    }
}
#endif

void AbrDeliverProxySingleton::install(ABR_CALLBACKS &callbacks) {
    instance().m_finalDataCallback = callbacks._handleData;
    callbacks._handleData = proxyHandleData;
}
