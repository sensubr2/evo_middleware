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

/* Set of typedefs and defines used by HttpClient API */

#include "HttpTypesBase_legacy.h"
/* Async types */
#ifndef __ABR_HTTP_TYPES_ASYNC_LEGACY_H__
#define __ABR_HTTP_TYPES_ASYNC_LEGACY_H__
#if 0  /*Not required becuase async interface is out of scope of legacy abr*/

/** Usage flag specifying memory layout, adjacent memory blocks can be coalesced and freed as one */
#define ABR_HTTP_POOL_IS_CIRCULAR 1

/** Type of memory to be allocated for the HTTP client instance*/
typedef enum _MemoryPoolType {
    VideoMemoryPool,
    AudioMemoryPool,
    SubtitleMemoryPool
} MemoryPoolType;

/** result value for async commands */
typedef enum _ABR_ASYNC_ACTION_RESULT {
    ABR_ASYNC_ACTION_PENDING,                   ///< The request was successfully queued and the caller can expect an asynchronous callback
    ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY,     ///< The request completed synchronously and the caller should not expect an asynchronous callback (function documentation will specify if this value is allowed)
    ABR_ASYNC_ACTION_INVALID_HANDLE = -1        ///< The HTTP client handle specified is invalid
} ABR_ASYNC_ACTION_RESULT;

/** type of pool to use for download requests */
typedef enum _OBJECT_TYPE {
    MEMORY_POOL,                ///< Uses the main pool, no need to copy in AbrAsyncHttpDataReceived call, must be freed, used for segment downloads
    INTERMEDIATE_BUFFER         ///< Uses a temporary buffer that is not available after each AbrAsyncHttpDataReceived call, must be copied, used for playlists
} OBJECT_TYPE;

/** Hint to HTTP client to request compressed content (and decompress internally) */
typedef enum _HttpCompressionRequirement {
    HttpCompressionIdentity,
    HttpCompressionGzip
} HttpCompressionRequirement;

/** structure to hold all the data needed for issuing an http request */
typedef struct _DOWNLOAD_REQUEST_DETAIL {
    const char *objectUrl;          /* the request url */
    abr_uint64_t startPosition;     /* the byte offset to use for a ranged HTTP request */
    abr_uint64_t requestSize;       /* the number of bytes from that offset to request */
    HttpCompressionRequirement contentEncoding; /*encoding to be requested by the HTTP client for this request */
} DOWNLOAD_REQUEST_DETAIL;

typedef struct _ABR_HTTP_TRANSFER_PIECE {
    unsigned char *data;
    size_t dataByteCount;
} ABR_HTTP_TRANSFER_PIECE;

/** possible status values for AbrAsyncHttpDataReceived calls */
typedef enum _ABR_ASYNC_TRANSFER_PROGRESS  {
    ABR_ASYNC_PROGRESS_IO_PENDING,          ///< Usual case, another call to AbrAsyncHttpDataReceived or AbrAsyncTransferComplete will follow
    ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME,   ///< Implies this data and the data in the next AbrAsyncHttpDataReceived call should be treated as arriving together
    ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE    ///< Transfer blocked waiting for memory to be freed
} ABR_ASYNC_TRANSFER_PROGRESS;

/** status return values for http requests */
typedef enum _ABR_ASYNC_RESULT {
    ABR_ASYNC_RESULT_COMPLETE = 0,
    ABR_ASYNC_RESULT_CANCELLED = -1,
    ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE = -2,
    ABR_ASYNC_RESULT_SERVER_UNREACHABLE = -3,
    ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED = -4
} ABR_ASYNC_RESULT;
#endif
#endif // __ABR_HTTP_TYPES_ASYNC_H__
