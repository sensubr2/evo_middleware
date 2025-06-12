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
#include "HttpContentDownload.h"

/**
 * If you don't want to use the synchronous HTTP API but have compiled agains a library that does (like Consumer)
 * This header implements stub functions to allow compilation but not downloads
 */

ABR_HTTP_HANDLE AbrCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    return ABR_INVALID_HTTP_HANDLE;
}

void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {}

void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {}

ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle,
                                                const char* const objectURI,
                                                ABR_CIRCULAR_BUFFER_ENTRY *objectData
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                , const abr_uint64_t* byteRangeOffset,
                                                const abr_uint64_t* byteRangeLength
#endif
                                                )
{
    return ABR_DOWNLOAD_BAD_HTTP_HANDLE;
}

void AbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {}

ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle,
                                                         const int timeoutMs,
                                                         const unsigned long maximumTransferAmount,
                                                         ABR_CIRCULAR_BUFFER_ENTRY *objectData,
                                                         ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize)
{
    return ABR_DOWNLOAD_BAD_HTTP_HANDLE;
}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) { 
    return -1;
}

int AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength) { 
    return ABR_DOWNLOAD_BAD_HTTP_HANDLE;
}

void AbrFreeObjectData(ABR_SESSION session, char* objectData) {}

void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {}


#endif
