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
#ifndef __ABR_HTTP_CONTENT_DOWNLOAD_INTERNAL_H__
#define __ABR_HTTP_CONTENT_DOWNLOAD_INTERNAL_H__

#include "HttpContentDownload.h"

/**
 * These are the internal functions that implement the synchronous HTTPClient API
 * Documented here to allow tests to replace the public API functions to record or
 * modify behaviour while accessing these functions for the default behaviour
 */

extern "C" {

ABR_HTTP_HANDLE DoAbrCreateHttpContentDownload(ABR_SESSION session, const unsigned long maximumMemoryPoolSize);
void DoAbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle);
void DoAbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout);
ABR_DOWNLOAD_STATUS DoAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize);
int DoAbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize);
#ifdef ABR_BYTE_RANGE_SUPPORTED
ABR_DOWNLOAD_STATUS DoAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData, const abr_uint64_t *byteRangeOffset = NULL, const abr_uint64_t *byteRangeLength = NULL);
#else
ABR_DOWNLOAD_STATUS DoAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData);
#endif
void DoAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData);
int DoAbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength);
void DoAbrFreeObjectData(ABR_SESSION session, char *objectData);
void DoAbrCancelDownload(ABR_HTTP_HANDLE downloadHandle);
ABR_DOWNLOAD_STATUS DoAbrLoadFileObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength);
ABR_DOWNLOAD_STATUS DoAbrLoadFileCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* entry);
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
ABR_HEADER_PARSE_STATUS DoAbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue);
#endif

} // extern "C"

#endif // __ABR_HTTP_CONTENT_DOWNLOAD_INTERNAL_H__
