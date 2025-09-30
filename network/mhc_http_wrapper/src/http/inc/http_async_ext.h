/*
 * Copyright (c) NDS Limited 2005-20010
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

#ifndef _HTTP_ASYNC_EXT_H
#define _HTTP_ASYNC_EXT_H

#include <memman_api.h>
#include <systemutil_ctx.h>
#include <systemutil_dlist.h>
#include <systemutil_thread.h>


/************************* external variables **************************/

extern MEMMAN_API_MemoryPoolHandle *gHTTP_ASYNC_MemmanHdl;

extern SYSTEMUTIL_CTX_Context gHTTP_ASYNC_SUCtx;

extern SYSTEMUTIL_DLIST_List_t gQueueHandleList;


/************************** public functions ***************************/

SYSTEM_STATUS HTTP_ASYNC_Init (void);

SYSTEM_STATUS HTTP_ASYNC_Term (void);


/* HTTP ASYNC MEMMAN functions */
#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL
#ifdef HTTP_MEMMAN_USE_MACRO

#define prvHTTP_ASYNC_MEMMAN_Malloc(size) \
    MEMMAN_API_AllocStaticP(gHTTP_ASYNC_MemmanHdl, (uint32_t)size)

#define prvHTTP_ASYNC_MEMMAN_Free(ptr) \
    (void)MEMMAN_API_FreeStaticP(gHTTP_ASYNC_MemmanHdl, ptr)

#define prvHTTP_ASYNC_MEMMAN_Realloc(ptr, size) \
    MEMMAN_API_ReallocStaticP(gHTTP_ASYNC_MemmanHdl, ptr, (uint32_t)size)

void *HTTP_ASYNC_MEMMAN_Malloc(size_t size);

void HTTP_ASYNC_MEMMAN_Free(void *ptr);

void *HTTP_ASYNC_MEMMAN_Realloc(void *ptr, size_t size);

#else /* !HTTP_MEMMAN_USE_MACRO */

void *prvHTTP_ASYNC_MEMMAN_Malloc(size_t size);

void prvHTTP_ASYNC_MEMMAN_Free(void *ptr);

void *prvHTTP_ASYNC_MEMMAN_Realloc(void *ptr, size_t size);

#endif /* !HTTP_MEMMAN_USE_MACRO */
#endif /* _MEMMAN_DFLT_POOL */
#endif /* _USE_LIBC_ALLOC */

void *prvHTTP_ASYNC_MEMMAN_Calloc(size_t nmemb, size_t size);

/* HTTP ASYNC CTX functions */
void *HTTP_ASYNC_CTX_Malloc(uint32_t size);

SYSTEM_STATUS HTTP_ASYNC_CTX_Free(void *ptr);

int HTTP_ASYNC_CTX_PrintMsg(char *msg);

int HTTP_ASYNC_CTX_PrintErr(char *msg);

#endif          /* _HTTP_ASYNC_EXT_H */
