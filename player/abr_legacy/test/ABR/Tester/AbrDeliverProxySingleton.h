#ifndef ABRDELIVERPROXYSINGLETON_H
#define ABRDELIVERPROXYSINGLETON_H

#include "DeliverProxy.h"

#include <vector>

class AbrDeliverProxySingleton {
public:
    static AbrDeliverProxySingleton &instance();
    void addProxy(DeliverProxy *proxy);
    void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);
    void handlePes(ABR_SESSION session, const ABR_PES *const pes);
    static void install(ABR_CALLBACKS &callbacks);
private:
    typedef std::vector<DeliverProxy *> DeliverProxyContainer;
    DeliverProxyContainer m_proxies;
    ABR_HANDLE_DATA m_finalDataCallback;
    ABR_HANDLE_PES m_finalPesCallback;
};

void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);

#endif
