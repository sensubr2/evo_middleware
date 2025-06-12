#ifndef ABRDELIVERPROXYSINGLETON_H
#define ABRDELIVERPROXYSINGLETON_H

#include "DeliverProxy.h"
#include "AbrCommon.h"
#include <vector>

class AbrDeliverProxySingleton : private abr::porting::noncopyable {
public:
    static AbrDeliverProxySingleton &instance();
    void addProxy(DeliverProxy *proxy); 
#ifdef ABR_USE_STREAM_FLAGS
    void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags);
    void handlePes(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags);
#else
    void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);
    void handlePes(ABR_SESSION session, const ABR_PES *const pes);
#endif
    static void install(ABR_CALLBACKS &callbacks);
private:
    AbrDeliverProxySingleton();
    typedef std::vector<DeliverProxy *> DeliverProxyContainer;
    DeliverProxyContainer m_proxies;
    ABR_HANDLE_DATA m_finalDataCallback;
    ABR_HANDLE_PES m_finalPesCallback;
};

#endif
