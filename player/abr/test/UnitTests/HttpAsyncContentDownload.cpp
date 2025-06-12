/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "HttpAsyncContentDownload.h"

/// Stubs for Unit tests

#ifdef __cplusplus
extern "C" {
#endif

    ABR_HTTP_HANDLE AbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, 
        const MemoryPoolType memoryPoolType, int *supportedUsage)
    {
        return ABR_INVALID_HTTP_HANDLE;
    }

    ABR_ASYNC_ACTION_RESULT AbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
        return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
    }

    ABR_ASYNC_ACTION_RESULT AbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
        return ABR_ASYNC_ACTION_PENDING;
    }

    ABR_ASYNC_ACTION_RESULT AbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle) {
        return ABR_ASYNC_ACTION_PENDING;
    }

    ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle) {
        return ABR_ASYNC_ACTION_PENDING;
    }
    
    ABR_ASYNC_ACTION_RESULT AbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
        return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
    }

    ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue) {
        return ABR_HEADER_PARSING_NOT_SUPPORTED;
    }

#ifdef __cplusplus
};
#endif

