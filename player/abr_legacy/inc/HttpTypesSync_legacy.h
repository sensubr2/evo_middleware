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

/* Sync types */
#ifndef __ABR_HTTP_TYPES_SYNC_LEGACY_H__
#define __ABR_HTTP_TYPES_SYNC_LEGACY_H__

///Constant that indicates no timeout is required.
#define ABR_TIMEOUT_NOT_SET 0

typedef enum DEPRECATED_ABR_DOWNLOAD_STATUS {
    DEPRECATED_ABR_DOWNLOAD_IO_PENDING = 1,
    DEPRECATED_ABR_DOWNLOAD_COMPLETE = 0,
    DEPRECATED_ABR_DOWNLOAD_TIMEOUT = -1,
    DEPRECATED_ABR_DOWNLOAD_CANCELLED = -2,
    DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED = -3,
    DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND = -4,
    DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI = -5,
    DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY = -6,
    DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE = -7,
    DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE = -8,
    DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR = -9,
    DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR = -10,
    DEPRECATED_ABR_DOWNLOAD_REDIRECTED = -11,
    DEPRECATED_ABR_DOWNLOAD_SERVER_ERROR = -12,
    DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY = -13
} DEPRECATED_ABR_DOWNLOAD_STATUS;

typedef abr_uint64_t DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE;

#endif // __ABR_HTTP_TYPES_SYNC_H__
