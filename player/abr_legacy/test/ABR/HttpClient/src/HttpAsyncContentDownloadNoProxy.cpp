/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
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

ABR_ASYNC_ACTION_RESULT AbrAsyncFreeObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE *objectData) {
    return DoAbrAsyncFreeObjectData(handle, type, objectData);
}
ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue) {
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    return DoAbrGetResponseHeader(downloadHandle, responseHeader, responseValue);
#else
    return ABR_HEADER_PARSING_NOT_SUPPORTED;
#endif
}

#endif
