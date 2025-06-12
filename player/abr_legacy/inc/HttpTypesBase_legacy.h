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

/* Base types */
#ifndef __ABR_HTTP_TYPES_BASE_LEGACY_H__
#define __ABR_HTTP_TYPES_BASE_LEGACY_H__

#include <stddef.h>

/** An opaque pointer which will hold details of an ABR session. */
typedef void* DEPRECATED_ABR_SESSION;

/** Handle for a HTTP content downloader */
typedef void* DEPRECATED_ABR_HTTP_HANDLE;

/** An invalid handle */
#define DEPRECATED_ABR_INVALID_HTTP_HANDLE 0
/** Check if the handle specified is valid */
#define DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(handle) ((handle) != DEPRECATED_ABR_INVALID_HTTP_HANDLE)

/** possible status values for AbrGetResponseHeader calls */
typedef enum DEPRECATED_ABR_HEADER_PARSE_STATUS {
    DEPRECATED_ABR_HEADER_PRESENT,
    DEPRECATED_ABR_HEADER_MISSING,
    DEPRECATED_ABR_HEADER_PARSING_NOT_SUPPORTED
} DEPRECATED_ABR_HEADER_PARSE_STATUS;

#ifdef __GNUC__
#include <stdint.h>
typedef uint64_t abr_uint64_t;
#else
typedef unsigned __int64 abr_uint64_t;
#endif
#endif // __ABR_HTTP_TYPES_BASE_H__
