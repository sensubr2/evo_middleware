/*
 * Copyright (c) NDS Limited 2006-2009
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
/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/*
** Component       : HTTP
** Interface       : http_mem.h
** Creation        : 11 Jan 2007
** Author          : Jerome DUBOST
** Description     : Exported functions for memory mgr
*/

#ifndef _HTTP_MEM_H_
#define _HTTP_MEM_H_

#include <stdint.h>
#include <sys/types.h>

#ifndef _USE_LIBC_ALLOC
#include <memman_api.h>

#ifndef _MEMMAN_DFLT_POOL
extern MEMMAN_API_MemoryPoolHandle *httpMemmanHandle;
#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
extern MEMMAN_API_MemoryPoolHandle *httpRpMemmanHandle;
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */
#endif /* _MEMMAN_DFLT_POOL */
#endif /* _USE_LIBC_ALLOC */


#ifdef __cplusplus
extern "C"
{
#endif

#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL

#ifdef HTTP_MEMMAN_USE_MACRO
#define prvHTTP_MEMMAN_Malloc(size) \
    MEMMAN_API_AllocStaticP(httpMemmanHandle, (uint32_t)size)

#define prvHTTP_MEMMAN_Free(ptr) \
    (void)MEMMAN_API_FreeStaticP(httpMemmanHandle, ptr)

#define prvHTTP_MEMMAN_Realloc(ptr, size) \
    MEMMAN_API_ReallocStaticP(httpMemmanHandle, ptr, (uint32_t)size)

    void *HTTP_MEMMAN_Malloc(size_t size);
    void  HTTP_MEMMAN_Free(void *ptr);
    void *HTTP_MEMMAN_Realloc(void *ptr, size_t size);
#else /* HTTP_MEMMAN_USE_MACRO */
    void *prvHTTP_MEMMAN_Malloc(size_t size);
    void  prvHTTP_MEMMAN_Free(void *ptr);
    void *prvHTTP_MEMMAN_Realloc(void *ptr, size_t size);
#endif /* HTTP_MEMMAN_USE_MACRO */
    void *prvHTTP_MEMMAN_Calloc(size_t nmemb, size_t size);

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
#ifdef HTTP_MEMMAN_USE_MACRO
#define prvHTTP_RP_MEMMAN_Malloc(size) \
    MEMMAN_API_AllocStaticP(httpRpMemmanHandle, (uint32_t)size)

#define prvHTTP_RP_MEMMAN_Free(ptr) \
    (void)MEMMAN_API_FreeStaticP(httpRpMemmanHandle, ptr)

#define prvHTTP_RP_MEMMAN_Realloc(ptr, size) \
    MEMMAN_API_ReallocStaticP(httpRpMemmanHandle, ptr, (uint32_t)size)

    void *HTTP_RP_MEMMAN_Malloc(size_t size);
    void  HTTP_RP_MEMMAN_Free(void *ptr);
    void *HTTP_RP_MEMMAN_Realloc(void *ptr, size_t size);
#else /* HTTP_MEMMAN_USE_MACRO */
    void *prvHTTP_RP_MEMMAN_Malloc(size_t size);
    void  prvHTTP_RP_MEMMAN_Free(void *ptr);
    void *prvHTTP_RP_MEMMAN_Realloc(void *ptr, size_t size);
#endif /* HTTP_MEMMAN_USE_MACRO */
    void *prvHTTP_RP_MEMMAN_Calloc(size_t nmemb, size_t size);
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */

#endif /* _MEMMAN_DFLT_POOL */
#endif /* _USE_LIBC_ALLOC */

#ifdef __cplusplus
}
#endif

#endif                          /* _HTTP_MEM_H_ */
