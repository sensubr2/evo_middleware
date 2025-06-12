#ifndef RECEIVEPROXY_H
#define RECEIVEPROXY_H

#include "AbrCommon.h"
#include "HttpContentDownload.h"

class ReceiveProxy : private abr::porting::noncopyable {
public:
#ifdef ABR_BYTE_RANGE_SUPPORTED
    virtual ABR_DOWNLOAD_STATUS handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_STATUS lastReturnValue, const abr_uint64_t *byteRangeOffset = NULL, const abr_uint64_t *byteRangeLength = NULL) = 0;
#else
    virtual ABR_DOWNLOAD_STATUS handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_STATUS lastReturnValue) = 0;
#endif
    virtual ABR_DOWNLOAD_STATUS handleAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandme, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize, ABR_DOWNLOAD_STATUS lastReturnValue) = 0;
    virtual bool handleAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) = 0;

    virtual ~ReceiveProxy() {}
};

#endif

