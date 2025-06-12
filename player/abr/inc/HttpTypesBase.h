/*
 * Copyright (c) Synamedia. All rights reserved
 */

/* Set of typedefs and defines used by HttpClient API */

/* Base types */
#ifndef __ABR_HTTP_TYPES_BASE_H__
#define __ABR_HTTP_TYPES_BASE_H__

#include <stddef.h>

/** An invalid handle */
#define ABR_INVALID_HTTP_HANDLE 0
/** Check if the handle specified is valid */
#define ABR_IS_VALID_HTTP_HANDLE(handle) ((handle) != ABR_INVALID_HTTP_HANDLE)

#ifdef __GNUC__
#include <stdint.h>
typedef uint32_t abr_uint32_t;
typedef uint64_t abr_uint64_t;
#else
typedef unsigned int abr_uint32_t;
typedef unsigned __int64 abr_uint64_t;
#endif

/** An opaque pointer which will hold details of an ABR session. */
typedef void* ABR_SESSION;

/** Handle for a HTTP content downloader */
typedef void* ABR_HTTP_HANDLE;

/** possible status values for AbrGetResponseHeader calls */
typedef enum _ABR_HEADER_PARSE_STATUS {
    ABR_HEADER_PRESENT,
    ABR_HEADER_MISSING,
    ABR_HEADER_PARSING_NOT_SUPPORTED
} ABR_HEADER_PARSE_STATUS;

#endif // __ABR_HTTP_TYPES_BASE_H__
