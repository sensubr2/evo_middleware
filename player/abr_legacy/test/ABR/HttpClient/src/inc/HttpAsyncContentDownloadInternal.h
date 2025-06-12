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
    ABR_ASYNC_ACTION_RESULT DoAbrAsyncFreeObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE *objectData);

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    ABR_HEADER_PARSE_STATUS DoAbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue);
#endif
} // extern "C"

#endif // __ABR_HTTP_CONTENT_DOWNLOAD_INTERNAL_H__
