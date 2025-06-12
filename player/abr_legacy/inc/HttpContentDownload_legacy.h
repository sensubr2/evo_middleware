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
#ifndef __ABR_HTTP_CONTENT_DOWNLOAD_LEGACY_H__
#define __ABR_HTTP_CONTENT_DOWNLOAD_LEGACY_H__

#include "ABR_legacy.h"
#include "HttpTypesSync_legacy.h"

/**
 * C interface for client to implement download functionality for the ABR library.
 */
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Create a HTTP content downloader.
 * @param session The ABR session that this download is being created for.
 * @param maximumMemoryPoolSize The maximum size of the memory pool in bytes.
 * @return A handle to a downloader or ABR_INVALID_HTTP_HANDLE if such a handle cannot be created.
 */
DEPRECATED_ABR_HTTP_HANDLE AbrCreateHttpContentDownload(const DEPRECATED_ABR_SESSION session, const unsigned long maximumMemoryPoolSize);
/**
 * Destroys a HTTP content downloader.
 * @param[in] downloadHandle Handle to a downloader.
 */
void AbrDestroyHttpContentDownload(DEPRECATED_ABR_HTTP_HANDLE downloadHandle);

/**
 * Set the timeout (in milliseconds) for any subsequent requests.
 * The timeout is measured from the point the request is issued. If the complete request (response and body) is
 * not received within the timeout period, the request shall abort.
 * @param[in] downloadHandle        Handle to a downloader.
 * @param[in] millisecondTimeout    Number of milliseconds.
 */
void AbrSetRequestTimeout(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout);

/**
 * Download the object from the URI specified.
 *
 * Where blocking semantics are used, this function shall block until either:
 * - the transfer completes.
 * - the timeout expires.
 * - another thread cancels the download using AbrCancelDownload().
 *
 * For non-blocking calls, this function shall return immediately and the contents of objectData shall
 * not be modified.
 *
 * This function shall allocate the memory into which the object is stored.
 *
 * @param[in] downloadHandle        Handle to a downloader.
 * @param[in] objectURI             URI of the object to download or 0 if used to continue a transfer.
 * @param[out] objectData           The object downloaded.
 */
#ifdef ABR_BYTE_RANGE_SUPPORTED
/* 
 * @param[in] byteRangeOffset       The start of the byte range for the object. If byte range is not specified, should be NULL (then byteRangeLength should also be NULL).
 * @param[in] byteRangeLength       The length of the byte range for the object. If byte range is not specified, should be NULL (then byteRangeOffset should also be NULL).
*/
#endif
/*
 * @return This function shall return one of the following values:
 * - ABR_DOWNLOAD_COMPLETE: the requested object was received successfully.
 * - ABR_DOWNLOAD_TIMEOUT: the request did not complete in time.
 * - ABR_DOWNLOAD_CANCELLED: the request was cancelled from another thread.
 * - ABR_DOWNLOAD_NOT_CONNECTED: the request could not be made because no connection is available to the server.
 * - ABR_DOWNLOAD_OBJECT_NOT_FOUND: the requested object is not available on the server (HTTP 404).
 * - ABR_DOWNLOAD_MALFORMED_URI: the URI specified is mal-formed.
 * - ABR_DOWNLOAD_INSUFFICIENT_MEMORY: there is insufficient memory in the pool to download the file
 * - ABR_DOWNLOAD_NETWORK_UNAVAILABLE: the object reception failed because the network was not available.
 * - ABR_DOWNLOAD_IO_PENDING: the transfer request has started but hasn't completed.
 */
DEPRECATED_ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle,
                                                const char* const objectURI,
                                                DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                , const abr_uint64_t* byteRangeOffset,
                                                const abr_uint64_t* byteRangeLength
#endif
                                                );

/**
 * Release the data allocated by AbrDownloadObject().
 * @param session The ABR session that this download was created for.
 */
void AbrFreeCyclicObjectData(DEPRECATED_ABR_SESSION session, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);

/**
 * Use this function to block until more content is available (up to maximumTransferAmount)
 * or the timeout expires where AbrDownloadCyclicObject() returns ABR_DOWNLOAD_IO_PENDING.
 * The caller may read the values written into objectData to see how the transfer is progressing.
 *
 * @param[in] downloadHandle        Handle to a downloader.
 * @param[in] timeoutMs             The amount of time (ms) to block before returning even if no data is ready.
 * @param[in] maximumTransferAmount The maximum amount of data (bytes) to acquire before returning.
 * @param[out] objectData           The object downloaded.
 * @param[out] totalObjectSize      The total size of the object being acquired.
 * @return This function shall return one of the following values:
 *
 * - ABR_DOWNLOAD_COMPLETE: the requested object was received successfully.
 * - ABR_DOWNLOAD_TIMEOUT: the request has not completed in the time specified but is still running.
 * - ABR_DOWNLOAD_CANCELLED: the request was cancelled from another thread.
 * - ABR_DOWNLOAD_NOT_CONNECTED: the request could not be made because no connection is available to the server.
 * - ABR_DOWNLOAD_OBJECT_NOT_FOUND: the requested object is not available on the server (HTTP 404).
 * - ABR_DOWNLOAD_MALFORMED_URI: the URI specified is mal-formed.
 * - ABR_DOWNLOAD_INSUFFICIENT_MEMORY: there is insufficient memory in the pool to download the file
 * - ABR_DOWNLOAD_IO_PENDING: the transfer request has progressed further but isn't yet complete.
 */
DEPRECATED_ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle,
                                                         const int timeoutMs,
                                                         const unsigned long maximumTransferAmount,
                                                         DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData,
                                                         DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize);

/**
 * Use this function to get the size of the pending download object.
 * @param[in] downloadHandle        Handle to a downloader.
 * @param[out] objectSize           The size of the object in bytes.
 * @return A positive return value indicates the size is known.
 */
int AbrGetPendingDownloadCyclicObjectSize(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE *objectSize);

/**
 * Download a non-circular buffer based object.
 * As an example, pointer files are not aligned to 188 bytes and do not need to come from a circular buffer.
 * This type of object shall be downloaded using this API.
 * @see AbrDownloadCyclicObject() for general usage.
 */
int AbrDownloadObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength);

/**
 * Release the data allocated by AbrDownloadObject().
 * @param session The ABR session that this download was created for.
 */
void AbrFreeObjectData(DEPRECATED_ABR_SESSION session, char* objectData);

/**
 * Cancel any threads currently calling AbrDownloadObject().
 * @param downloadHandler The handle of the http session to cancel.
 */
void AbrCancelDownload(DEPRECATED_ABR_HTTP_HANDLE downloadHandle);

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
/**
 * Query the response for the header specified.
 * 
 * The caller must copy the data returned from this function if it is used immediately.
 * @param[in] handle HTTP handle against which request was sent (response is linked to last request).
 * @param[in] responseHeader The header to parse
 * @param[out] responseValue If the header was present in the response, this is its value. MUST be NULL terminated
 * @return 
 * - If the header requested is available: ABR_HEADER_PRESENT.
 * - If the header requested is not available: ABR_HEADER_MISSING.
 * - If the function does not support parsing of the header specified: ABR_HEADER_PARSING_NOT_SUPPORTED.
 */
DEPRECATED_ABR_HEADER_PARSE_STATUS DEPRECATED_AbrGetResponseHeader(DEPRECATED_ABR_HTTP_HANDLE handle, const char *const responseHeader, const char ** const responseValue);
#endif

#ifdef __cplusplus
}
#endif

#endif
