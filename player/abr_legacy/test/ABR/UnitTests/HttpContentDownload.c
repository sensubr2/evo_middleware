/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "HttpContentDownload.h"

ABR_HTTP_HANDLE AbrCreateHttpContentDownload(ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    return 0;
}

void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
}

void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
}

#ifdef ABR_BYTE_RANGE_SUPPORTED
enum ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength) {
    return ABR_DOWNLOAD_COMPLETE;
}
#else
enum ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    return ABR_DOWNLOAD_COMPLETE;
}
#endif

void AbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
}

int AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {
    return 0;
}

void AbrFreeObjectData(ABR_SESSION session, char *objectData) {

}

void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {

}

enum ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return ABR_DOWNLOAD_BAD_HTTP_HANDLE;
}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return 0;
}

ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue) {
    return ABR_HEADER_PARSING_NOT_SUPPORTED;
}
