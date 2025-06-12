/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TESTER_ENABLE_RECEIVE_PROXY

#include "ABR.h"
#include "HttpAsyncContentDownload.h"
#include "HttpAsyncContentDownloadInternal.h"

ABR_HTTP_HANDLE AbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage) {
    return DoAbrAsyncCreateHttpContentDownload(session, maximumMemoryPoolSize, memoryPoolType, supportedUsage);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
    return DoAbrAsyncDestroyHttpContentDownload(downloadHandle);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
    return DoAbrAsyncIssueHttpRequest(handle, type, requestDetails);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle) {
    return DoAbrAsyncUpdateDataReceived(handle);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle) {
    return DoAbrAsyncCancelHttpRequest(handle);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
    return DoAbrAsyncFreeMultipleObjectData(handle, type, objectData, objectCount);
}

ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    return DoAbrAsyncGetResponseHeader(downloadHandle, responseHeader, responseValue);
}

#endif // TESTER_ENABLE_RECEIVE_PROXY
