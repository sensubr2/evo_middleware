#include "AbrDeliverProxySingleton.h"

void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    AbrDeliverProxySingleton::instance().handleData(session, data, dataLength);
}

void proxyHandlePes(ABR_SESSION session, const ABR_PES *const pes) {
    AbrDeliverProxySingleton::instance().handlePes(session, pes);
}


AbrDeliverProxySingleton &AbrDeliverProxySingleton::instance() {
    static AbrDeliverProxySingleton singleton;
    return singleton;
}

void AbrDeliverProxySingleton::addProxy(DeliverProxy *proxy) {
    m_proxies.push_back(proxy);
}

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

void AbrDeliverProxySingleton::install(ABR_CALLBACKS &callbacks) {
    instance().m_finalDataCallback = callbacks._handleData;
    callbacks._handleData = proxyHandleData;
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
    instance().m_finalPesCallback = callbacks._smoothStreaming._handlePes;
    callbacks._smoothStreaming._handlePes = proxyHandlePes;
#endif
}
