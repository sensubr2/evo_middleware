#ifndef ABRRECEIVEPROXYSINGLETON_H
#define ABRRECEIVEPROXYSINGLETON_H

#include "ReceiveProxy.h"

#include <list>

class AbrReceiveProxySingleton {
public:
    static AbrReceiveProxySingleton &instance();
    void addProxy(abr::porting::shared_ptr<ReceiveProxy> proxy);

#ifdef ABR_BYTE_RANGE_SUPPORTED
    ABR_DOWNLOAD_STATUS handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength);
#else
    ABR_DOWNLOAD_STATUS handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData);
#endif
    ABR_DOWNLOAD_STATUS handleAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize);
    void handleAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);
private:
    typedef std::list<abr::porting::shared_ptr<ReceiveProxy> > ReceiveProxyContainer;
    ReceiveProxyContainer m_proxies;
};

#endif
