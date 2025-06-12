/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __ABR_HTTP_ASYNC_CONTENT_DOWNLOAD_H__
#define __ABR_HTTP_ASYNC_CONTENT_DOWNLOAD_H__

#include "ABR.h"
#include "HttpTypesAsync.h"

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
     * @param context The request context passed into the originating AbrAsyncIssueHttpRequest call through the DOWNLOAD_REQUEST_DETAIL structure
     * @param statusCode The http status code for the request
     * @returns the target download piece size, or 0 to cancel the request
     */
    size_t AbrAsyncHttpResponseReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode);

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
    ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue);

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
     * @param context The request context passed into the originating AbrAsyncIssueHttpRequest call through the DOWNLOAD_REQUEST_DETAIL structure
     * @param objectData A new piece of data.
     * @param statusCode The status of the download. The value can be one of the following:
     * - ABR_ASYNC_PROGRESS_IO_PENDING: will continue after this call
     * - ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME: expect another call with more data that should be timed with this call
     * - ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE: download will now block until more memory space is available
     */
    void AbrAsyncHttpDataReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);

    /**
     * Cancel the download request
     * Can be called multiple times for the same request, but once the request has been cancelled further cancellation calls are ignored
     * @param handle The ABR http handle for this request.
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_PENDING - the request was queued
     *      ABR_ASYNC_ACTION_INVALID_HANDLE the handle parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle);

    /**
     * Callback implemented by the library client, called after the download was completed or cancelled
     * There must be one, and only one, call of AbrAsyncTransferComplete for each successful call to AbrAsyncIssueHttpRequest
     * @param session The ABR session for this request.
     * @param handle The ABR http handle for this request.
     * @param context The request context passed into the originating AbrAsyncIssueHttpRequest call through the DOWNLOAD_REQUEST_DETAIL structure
     * @param reason Reason for the transfer completing (success or failure)
     */
    void AbrAsyncTransferComplete(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const ABR_ASYNC_RESULT reason);

    /**
     * Release the data allocated by AbrAsyncHttpDataReceived.
     * This call allows multiple pieces to be freed in a single call.
     * @param handle The ABR http handle for this request.
     * @param type The type of object for download.
     * @param objectData The details of the first piece of data to be freed
     * @param objectCount The number of objects referenced from objectData
     * @return The status of the request, can be one of the following:
     *      ABR_ASYNC_ACTION_PENDING - the request was queued, expect AbrAsyncObjectDataFreed callback
     *      ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY - the data was freed, there will not be an AbrAsyncObjectDataFreed callback
     *      ABR_ASYNC_ACTION_INVALID_HANDLE the handle parameter is invalid
     */
    ABR_ASYNC_ACTION_RESULT AbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount);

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



