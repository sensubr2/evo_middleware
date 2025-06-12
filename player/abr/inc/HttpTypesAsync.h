/*
 * Copyright (c) Synamedia. All rights reserved
 */

/* Set of typedefs and defines used by HttpClient API */

#include "HttpTypesBase.h"

/* Async types */
#ifndef __ABR_HTTP_TYPES_ASYNC_H__
#define __ABR_HTTP_TYPES_ASYNC_H__

/** Usage flag specifying memory layout, adjacent memory blocks can be coalesced and freed as one */
#define ABR_HTTP_POOL_IS_CIRCULAR 1

/** Type of memory to be allocated for the HTTP client instance*/
typedef enum _MemoryPoolType {
    InvalidMemoryPool = -1,
    VideoMemoryPool = 0,
    AudioMemoryPool,
    SubtitleMemoryPool
} MemoryPoolType;

/** result value for async commands */
typedef enum _ABR_ASYNC_ACTION_RESULT {
    /** The HTTP client handle specified is invalid */
    ABR_ASYNC_ACTION_INVALID_HANDLE = -1,
    /** The request was successfully queued and the caller can expect an asynchronous callback */
    ABR_ASYNC_ACTION_PENDING,
    /** The request completed synchronously and the caller should not expect an asynchronous callback (function documentation will specify if this value is allowed) */
    ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY
} ABR_ASYNC_ACTION_RESULT;

/** type of pool to use for download requests */
typedef enum _OBJECT_TYPE {
    /** Uses the main pool, no need to copy in AbrAsyncHttpDataReceived call, must be freed, used for segment downloads */
    MEMORY_POOL,
    /** Uses a temporary buffer that is not available after each AbrAsyncHttpDataReceived call, must be copied, used for playlists */
    INTERMEDIATE_BUFFER
} OBJECT_TYPE;

/** Hint to HTTP client to request compressed content (and decompress internally) */
typedef enum _HttpCompressionRequirement {
    HttpCompressionIdentity,    ///< Request no compression during transfer
    HttpCompressionGzip         ///< Request gzip compressed data from server, decompressed automatically inside HTTP client (depends on server and client capabilities)
} HttpCompressionRequirement;

/** Handle for a HTTP content downloader */
typedef void* ABR_HTTP_REQUEST_CONTEXT;

/** Different types of request */
typedef enum _ABR_DOWNLOAD_REQUEST_TYPE {
    ABR_DOWNLOAD_OTHER,
    ABR_DOWNLOAD_MEDIA_SEGMENT,           /** Requesting either a DASH or HLS media segment.*/
    ABR_DOWNLOAD_MANIFEST        /** Requesting either a playlist or manifest.*/
}ABR_DOWNLOAD_OBJECT_TYPE;

/** structure to hold all the data needed for issuing an http request */
typedef struct _DOWNLOAD_REQUEST_DETAIL {
    /** the context to pass back to requestor with each callback for this request */
    ABR_HTTP_REQUEST_CONTEXT context;
    /** the request url */
    const char *objectUrl;
    /** the byte offset to use for a ranged HTTP request */
    abr_uint64_t startPosition;
    /** the number of bytes from that offset to request */
    abr_uint64_t requestSize;
    /** the number of bytes from the byte offset that will not be used for packet alignment,
     * startPosition + initialPadding will be the start of a TS packet for TS content,
     * affects circular buffer users that expect downloads to be packet aligned
    */
    abr_uint32_t initialPadding;
    /** encoding to be requested by the HTTP client for this request */
    HttpCompressionRequirement contentEncoding;
    /** a unique reference ID for the request with the fomat (space separated):
     *  <request time pos> <Representation> <Segment No.> <Key Id>
     */
    const char *referenceId;

    ABR_DOWNLOAD_OBJECT_TYPE requestType;
} DOWNLOAD_REQUEST_DETAIL;

/** One block of data received for HTTP request */
typedef struct _ABR_HTTP_TRANSFER_PIECE {
    unsigned char *data;
    size_t dataByteCount;
} ABR_HTTP_TRANSFER_PIECE;

/** possible status values for AbrAsyncHttpDataReceived calls */
typedef enum _ABR_ASYNC_TRANSFER_PROGRESS  {
    ABR_ASYNC_PROGRESS_IO_PENDING,          /** Usual case, another call to AbrAsyncHttpDataReceived or AbrAsyncTransferComplete will follow */
    ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME,   /** Implies this data and the data in the next AbrAsyncHttpDataReceived call should be treated as arriving together */
    ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE    /** Transfer blocked waiting for memory to be freed */
} ABR_ASYNC_TRANSFER_PROGRESS;

/** status return values for http requests */
typedef enum _ABR_ASYNC_RESULT {
    ABR_ASYNC_RESULT_COMPLETE = 0,
    ABR_ASYNC_RESULT_CANCELLED = -1,
    ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE = -2,
    ABR_ASYNC_RESULT_SERVER_UNREACHABLE = -3,
    ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED = -4,
    ABR_ASYNC_RESULT_PROXY_UNREACHABLE = -5
} ABR_ASYNC_RESULT;

#endif // __ABR_HTTP_TYPES_ASYNC_H__
