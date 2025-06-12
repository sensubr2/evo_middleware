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
#ifndef __ABR_HTTP_ASYNC_CONTENT_DOWNLOAD_LEGACY_H__
#define __ABR_HTTP_ASYNC_CONTENT_DOWNLOAD_LEGACY_H__

#include "HttpTypesAsync_legacy.h"
#if 0 /*Not required becuase async interface is out of scope of legacy abr*/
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
     * @param memoryPoolType Type of memory to be allocated by the http client for this download.
     * @param supportedUsage The bitmask capabilities of the http client
     * @return A handle to a downloader or ABR_INVALID_HTTP_HANDLE if such a handle cannot be created.
     */
    ABR_HTTP_HANDLE AbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, 
        const MemoryPoolType memoryPoolType, int *supportedUsage);

    /**
     * Destroys a HTTP content downloader.
     * @param[in] downloadHandle Handle to a downloader.
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY - the downloader has been destroyed and should not be used again
     *      ABR_ASYNC_ACTION_INVALID_HANDLE - the handle parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle);

    /**
     * Trigger and http request with the given parameters. The call is non blocking.
     * @param handle The ABR http handle for this request.
     * @param type The type of object for download.
     * @param requestDetails The details of the download request
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_PENDING - the request was queued
     *      ABR_ASYNC_ACTION_INVALID_HANDLE the session parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);

    /**
     * Callback implemented by the library client, called when the HTTP response was successfully received and headers are available
     * @param session The ABR session for this request.
     * @param handle The ABR http handle for this request.
     * @param statusCode The http status code for the request
     * @returns the target download piece size, or 0 to cancel the request
     */
    size_t AbrAsyncHttpResponseReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, const int statusCode);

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
    ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char **responseValue);

    /**
     * Force a call to AbrAsyncHttpDataReceived to be triggered
     * 
     * @param[in] handle HTTP handle against which request was sent.
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_PENDING - the request was queued
     *      ABR_ASYNC_ACTION_INVALID_HANDLE the session parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle);

    /**
     * Callback implemented by the library client, called when data was downloaded
     * @param session The ABR session for this request.
     * @param handle The ABR http handle for this request.
     * @param objectData A new piece of data.
     * @param statusCode The status of the download. The value can be one of the following:
     * - ABR_ASYNC_PROGRESS_IO_PENDING: will continue after this call
     * - ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME: expect another call with more data that should be timed with this call
     * - ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE: download will now block until more memory space is available
     */
    void AbrAsyncHttpDataReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);

    /**
     * Cancel the download request
     * @param handle The ABR http handle for this request.
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_PENDING - the request was queued
     *      ABR_ASYNC_ACTION_INVALID_HANDLE the handle parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle);

    /**
     * Callback implemented by the library client, called after the download was completed or cancelled
     * @param session The ABR session for this request.
     * @param handle The ABR http handle for this request.
     * @param reason Reason for the transfer completing (success or failure)
     */
    void AbrAsyncTransferComplete(ABR_SESSION session, ABR_HTTP_HANDLE handle, const ABR_ASYNC_RESULT reason);

    /**
     * Release the data allocated by AbrAsyncHttpDataReceived.
     * @param handle The ABR http handle for this request.
     * @param type The type of object for download.
     * @param objectData The details of the data to be freed
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_PENDING - the request was queued, expect AbrAsyncObjectDataFreed callback
     *      ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY - the data was freed, there will not be an AbrAsyncObjectDataFreed callback
     *      ABR_ASYNC_ACTION_INVALID_HANDLE the handle parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncFreeObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE *objectData);

    /**
     * Release the data allocated by AbrAsyncHttpDataReceived.
     * @param session The ABR session that this download was created for.
     * @param handle The ABR http handle for this request.
     * @param type The type of object for download.
     * @param sizeFreed The amount of data that was freed.
     */
    void AbrAsyncObjectDataFreed(ABR_SESSION session, ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed);

#ifdef __cplusplus
};
#endif
#endif

#endif



