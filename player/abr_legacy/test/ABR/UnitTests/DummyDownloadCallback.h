#ifndef DUMMYDOWNLOADCALLBACK_H
#define DUMMYDOWNLOADCALLBACK_H

#include "ConsumerCallback.h"
#include "ContentDownloader.h"

namespace abr {

struct DummyDownloadCallback : HttpDownloadCallback {
public:
    virtual ABR_HTTP_HANDLE createHttpContentDownload(const unsigned long maximumMemoryPoolSize) { return 0; }
    virtual void destroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {}
    virtual void setRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {}
#ifdef ABR_BYTE_RANGE_SUPPORTED
    virtual ABR_DOWNLOAD_STATUS downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength) { return (ABR_DOWNLOAD_STATUS)0; }
#else
    virtual ABR_DOWNLOAD_STATUS downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData) { return (ABR_DOWNLOAD_STATUS)0; }
#endif
    virtual void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {}
    virtual ABR_DOWNLOAD_STATUS continueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize) { return (ABR_DOWNLOAD_STATUS)0; }
    virtual int getPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) { return 0; }
    virtual int downloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength) { return 0; }
    virtual void freeObjectData(char* objectData) {}
    virtual void cancelDownload(ABR_HTTP_HANDLE downloadHandle) {}
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue) { return ABR_HEADER_PARSING_NOT_SUPPORTED; }
#endif
};

} // namespace abr

#endif // #ifndef DUMMYDOWNLOADCALLBACK_H
