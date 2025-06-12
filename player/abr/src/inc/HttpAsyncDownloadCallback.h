/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef HTTP_ASYNC_DOWNLOAD_CALLBACK_H
#define HTTP_ASYNC_DOWNLOAD_CALLBACK_H

#include "HttpTypesAsync.h"
/**
 * A callback interface for requesting download events from the client.
 */
struct HttpAsyncDownloadClient {
    
    /**
     * @see {AbrAsyncCreateHttpContentDownload}.
     */
    virtual ABR_HTTP_HANDLE createAsyncHttpContentDownload(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage) = 0;
    
    /**
     * @see {AbrAsyncDestroyHttpContentDownload}.
     */
    virtual ABR_ASYNC_ACTION_RESULT destroyAsyncHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) = 0;
    
    /**
     * @see {AbrAsyncIssueHttpRequest}.
     */
    virtual ABR_ASYNC_ACTION_RESULT issueAsyncHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) = 0;
    
    /**
     * @see {AbrGetResponseHeader}.
     */
    virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue) = 0;
    
    /**
     * @see {AbrAsyncUpdateDataReceived}.
     */
    virtual ABR_ASYNC_ACTION_RESULT updateAsyncDataReceived(ABR_HTTP_HANDLE handle) = 0;
    
    /**
     * @see {AbrAsyncCancelHttpRequest}.
     */
    virtual ABR_ASYNC_ACTION_RESULT cancelAsyncHttpRequest(ABR_HTTP_HANDLE handle) = 0;
        
    /**
     * @see {AbrAsyncFreeMultipleObjectData}.
     */
    virtual ABR_ASYNC_ACTION_RESULT freeAsyncMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) = 0;

protected:
    /**
     * Prohibit deletion of interface instance from base class.
     */
    virtual ~HttpAsyncDownloadClient() {}
};

/**
 * A callback interface for http responses to be returned through.
 * Needs forwarding functions for AbrAsyncHttpResponseReceived, etc
 * Assuming ABR_SESSION can be cast to this interface.
 */
struct HttpAsyncDownloadCallback {
    
    /**
     * @see {AbrAsyncHttpResponseReceived}.
     */
    virtual size_t asyncHttpResponseReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode) = 0;

    /**
     * @see {AbrAsyncHttpResponseReceived}.
     */
    virtual void asyncHttpDataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) = 0;
    
    /**
     * @see {AbrAsyncTransferComplete}.
     */
    virtual void asyncTransferComplete(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const ABR_ASYNC_RESULT reason) = 0;
    
    /**
     * @see {AbrAsyncObjectDataFreed}.
     */
    virtual void asyncObjectDataFreed(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed) = 0;

protected:
    /**
     * Prohibit deletion of interface instance from base class.
     */
    virtual ~HttpAsyncDownloadCallback() {}
};

#endif // HTTP_ASYNC_DOWNLOAD_CALLBACK_H
