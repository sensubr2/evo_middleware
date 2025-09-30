/*
 * Copyright (c) NDS Limited 2005
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#ifndef _HTTP_INT_H
#define _HTTP_INT_H

#include <systemutil_thread.h>
#include <xstd.h>

/* Structure to handle default headers */
typedef struct HTTP_Default_Headers_Info {
  HTTP_API_Slist_t * hdrArray;    /* Chained list whose elements are stored in an array, for memory efficiency */
  HTTP_API_Slist_t * hdrList;     /* Address of the first element of the list */
  bool               hdrSet;      /* Specifies if default headers are set or not */
} HTTP_Default_Headers_Info_t;

/* Return the mutex that protects the HTTP handle. */
SYSTEMUTIL_THR_Mutex_t * HTTP_MutexGet(HTTP_API_Handle_t *handle);

/* Associate the mutex used to protect the handle to the handle. */
SYSTEM_STATUS HTTP_MutexSet(HTTP_API_Handle_t *handle, SYSTEMUTIL_THR_Mutex_t *mutex);

/* If a list of custom headers has been set, returns it, otherwise NULL */
HTTP_API_Slist_t * HTTP_CustomHeadersGet(HTTP_API_Handle_t *);

/* If info on default headers has been set, returns it, otherwise NULL */
HTTP_Default_Headers_Info_t * HTTP_DefaultHeadersInfoGet(HTTP_API_Handle_t *);

/* Associate list of default headers with session handle */
SYSTEM_STATUS HTTP_DefaultHeadersInfoSet(HTTP_API_Handle_t *, HTTP_Default_Headers_Info_t *);

/* Add default headers to the custom header list */
void  HTTP_DefaultHeadersAppend(HTTP_API_Handle_t *);

/* Remove default headers from custom header list */
SYSTEM_STATUS HTTP_DefaultHeadersRemove(HTTP_API_Handle_t *);

/* Make list of default headers, removing possible duplicate headers by comparing
   with custom headers (custom headers prevail) */
void HTTP_DefaultHeadersListMake (HTTP_API_Handle_t *);

/* Read default headers from configuration file */
SYSTEM_STATUS HTTP_DefaultHeadersReadFromConfigFile (void);

#ifndef HTTP_CURL_SGW
/* Process range option */
SYSTEM_STATUS HTTP_Process_Range_Option(HTTP_API_Handle_t * handle,
                                        char * range);
#endif

#endif                          /* _HTTP_INT_H */
