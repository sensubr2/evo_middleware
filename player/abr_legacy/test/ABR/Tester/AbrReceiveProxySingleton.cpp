#include "AbrReceiveProxySingleton.h"
#include "HttpContentDownload.h"

#include "HttpContentDownloadInternal.h"

AbrReceiveProxySingleton &AbrReceiveProxySingleton::instance() {
    static AbrReceiveProxySingleton singleton;
    return singleton;
}

void AbrReceiveProxySingleton::addProxy(abr::porting::shared_ptr<ReceiveProxy> proxy) {
    m_proxies.push_back(proxy);
}

#ifdef ABR_BYTE_RANGE_SUPPORTED
ABR_DOWNLOAD_STATUS AbrReceiveProxySingleton::handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t* byteRangeOffset, const abr_uint64_t* byteRangeLength) {
    ABR_DOWNLOAD_STATUS returnValue = DoAbrDownloadCyclicObject(downloadHandle, objectURI, objectData, byteRangeOffset, byteRangeLength);

    for (ReceiveProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        returnValue = (*i)->handleAbrDownloadCyclicObject(downloadHandle, objectURI, objectData, returnValue, byteRangeOffset, byteRangeLength);
    }

    return returnValue;
}
#else
ABR_DOWNLOAD_STATUS AbrReceiveProxySingleton::handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData) {
    ABR_DOWNLOAD_STATUS returnValue = DoAbrDownloadCyclicObject(downloadHandle, objectURI, objectData);

    for (ReceiveProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        returnValue = (*i)->handleAbrDownloadCyclicObject(downloadHandle, objectURI, objectData, returnValue);
    }

    return returnValue;
}
#endif

ABR_DOWNLOAD_STATUS AbrReceiveProxySingleton::handleAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    ABR_DOWNLOAD_STATUS returnValue = DoAbrContinueDownloadCyclicObject(downloadHandle, timeoutMs, maximumTransferAmount, objectData, objectSize);

    for (ReceiveProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        returnValue = (*i)->handleAbrContinueDownloadCyclicObject(downloadHandle, timeoutMs, maximumTransferAmount, objectData, objectSize, returnValue);
    }

    return returnValue;
}

void AbrReceiveProxySingleton::handleAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {
    bool doContinue = true;
    for (ReceiveProxyContainer::iterator i = m_proxies.begin(); doContinue && i != m_proxies.end(); ++i) {
        doContinue = (*i)->handleAbrFreeCyclicObjectData(session, circular_buffer_entry);
    }

    if (doContinue) {
        DoAbrFreeCyclicObjectData(session, circular_buffer_entry);
    }
}

extern "C" {

ABR_HTTP_HANDLE AbrCreateHttpContentDownload(ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    return DoAbrCreateHttpContentDownload(session, maximumMemoryPoolSize);
}

void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
    DoAbrDestroyHttpContentDownload(downloadHandle);
}

void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
    DoAbrSetRequestTimeout(downloadHandle, millisecondTimeout);
}

enum ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return AbrReceiveProxySingleton::instance().handleAbrContinueDownloadCyclicObject(downloadHandle, timeoutMs, maximumTransferAmount, objectData, objectSize);
}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return DoAbrGetPendingDownloadCyclicObjectSize(downloadHandle, objectSize);
}

enum ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle,
                                                const char* const objectURI,
                                                ABR_CIRCULAR_BUFFER_ENTRY* objectData
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                , const abr_uint64_t *byteRangeOffset,
                                                const abr_uint64_t* byteRangeLength
#endif
                                                ) {
    
    int result = ABR_DOWNLOAD_MALFORMED_URI;

    if (memcmp(objectURI, "http", 4) == 0) {
        // Use proxy to resolve download request.
#ifdef ABR_BYTE_RANGE_SUPPORTED
        result = AbrReceiveProxySingleton::instance().handleAbrDownloadCyclicObject(downloadHandle, objectURI, objectData, byteRangeOffset, byteRangeLength);
#else
        result = AbrReceiveProxySingleton::instance().handleAbrDownloadCyclicObject(downloadHandle, objectURI, objectData);
#endif
    } else if (memcmp(objectURI, "file://", 7) == 0) {
        result = DoAbrLoadFileCyclicObject(downloadHandle, objectURI + 7, objectData);
    } else {
        result = DoAbrLoadFileCyclicObject(downloadHandle, objectURI, objectData);
    }
    
    return ABR_DOWNLOAD_STATUS(result);
}

void AbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    // Use proxy to resolve free request.
    AbrReceiveProxySingleton::instance().handleAbrFreeCyclicObjectData(session, objectData);
}

int AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {

    int result = ABR_DOWNLOAD_MALFORMED_URI;

    if (memcmp(objectURI, "http", 4) == 0) {
        result = DoAbrDownloadObject(downloadHandle, objectURI, objectData, objectDataLength);
    } else if (memcmp(objectURI, "file://", 7) == 0) {
        result = DoAbrLoadFileObject(downloadHandle, objectURI + 7, objectData, objectDataLength);
    } else {
        result = DoAbrLoadFileObject(downloadHandle, objectURI, objectData, objectDataLength);
    }

    return result;
}

void AbrFreeObjectData(ABR_SESSION session, char *objectData) {
    DoAbrFreeObjectData(session, objectData);
}

void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {
    DoAbrCancelDownload(downloadHandle);
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    return DoAbrGetResponseHeader(downloadHandle, responseHeader, responseValue);
}
#endif
}

