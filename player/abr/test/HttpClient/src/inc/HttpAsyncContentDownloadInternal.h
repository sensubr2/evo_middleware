/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __ABR_HTTP_ASYNC_CONTENT_DOWNLOAD_INTERNAL_H__
#define __ABR_HTTP_ASYNC_CONTENT_DOWNLOAD_INTERNAL_H__

#include "HttpAsyncContentDownload.h"

/**
 * These are the internal functions that implement the asynchronous HTTPClient API
 * Documented here to allow tests to replace the public API functions to record or
 * modify behaviour while accessing these functions for the default behaviour
 */

extern "C" {

    ABR_HTTP_HANDLE DoAbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage);
    ABR_ASYNC_ACTION_RESULT DoAbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle);
    ABR_ASYNC_ACTION_RESULT DoAbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);
    ABR_ASYNC_ACTION_RESULT DoAbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle);
    ABR_ASYNC_ACTION_RESULT DoAbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle);
    ABR_ASYNC_ACTION_RESULT DoAbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount);

    // Async version of DoAbrGetResponseHeader, but always available
    ABR_HEADER_PARSE_STATUS DoAbrAsyncGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue);

    ABR_ASYNC_ACTION_RESULT DoAbrAsyncIssueLocalHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);
} // extern "C"

#endif // __ABR_HTTP_CONTENT_DOWNLOAD_INTERNAL_H__
