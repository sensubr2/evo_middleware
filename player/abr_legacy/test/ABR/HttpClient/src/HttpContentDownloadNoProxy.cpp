#ifndef TESTER_ENABLE_RECEIVE_PROXY

#include "ABR.h"
#include "HttpContentDownload.h"
#include "HttpContentDownloadInternal.h"

ABR_HTTP_HANDLE AbrCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    return DoAbrCreateHttpContentDownload(session, maximumMemoryPoolSize);
}

void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
    DoAbrDestroyHttpContentDownload(downloadHandle);
}

void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
    DoAbrSetRequestTimeout(downloadHandle, millisecondTimeout);
}

ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return DoAbrContinueDownloadCyclicObject(downloadHandle, timeoutMs, maximumTransferAmount, objectData, objectSize);
}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return DoAbrGetPendingDownloadCyclicObjectSize(downloadHandle, objectSize);
}

#ifdef ABR_BYTE_RANGE_SUPPORTED
ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength) {
    return DoAbrDownloadCyclicObject(downloadHandle, objectURI, objectData, byteRangeOffset, byteRangeLength);
}
#else
ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    return DoAbrDownloadCyclicObject(downloadHandle, objectURI, objectData);
}
#endif

void AbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    DoAbrFreeCyclicObjectData(session, objectData);
}

int AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {
    return DoAbrDownloadObject(downloadHandle, objectURI, objectData, objectDataLength);
}

void AbrFreeObjectData(ABR_SESSION session, char *objectData) {
    DoAbrFreeObjectData(session, objectData);
}

void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {
    DoAbrCancelDownload(downloadHandle);
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue) {
    return DoAbrGetResponseHeader(downloadHandle, responseHeader, responseValue);
}
#endif

#endif

