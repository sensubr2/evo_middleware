/*
 * Copyright (c) NDS Limited 2006-2009
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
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
** Component	   : HTTP
** Interface	   : http_mem.c
** Creation		   : 11 Jan 2007
** Author  		   : Jerome DUBOST
** Description  : Memory management
*/


#include <stdlib.h>
#include <string.h>

#include <http_mem.h>
#include <http_dbg.h>

#ifndef _USE_LIBC_ALLOC
#include <memman_api.h>

#ifndef _MEMMAN_DFLT_POOL
MEMMAN_API_MemoryPoolHandle *httpMemmanHandle;

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
MEMMAN_API_MemoryPoolHandle *httpRpMemmanHandle;
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */
#endif /* _MEMMAN_DFLT_POOL */

#endif /* _USE_LIBC_ALLOC */


#define MEMMAN_API_AllocStaticAlignP(a,b,c) MEMMAN_API_AllocStaticP(a,b)

/********************/
/* PUBLIC FUNCTIONS */
/********************/
#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL
#ifdef HTTP_MEMMAN_USE_MACRO
void *HTTP_MEMMAN_Malloc(size_t size)
{
    return (MEMMAN_API_AllocStaticP(httpMemmanHandle, (uint32_t)size));
}

void HTTP_MEMMAN_Free(void *ptr)
{
    (void)MEMMAN_API_FreeStaticP(httpMemmanHandle, ptr);
}

void *HTTP_MEMMAN_Realloc(void *ptr, size_t size)
{
    return (MEMMAN_API_ReallocStaticP(httpMemmanHandle, ptr, (uint32_t)size));
}
#else /* !HTTP_MEMMAN_USE_MACRO */
void *prvHTTP_MEMMAN_Malloc(size_t size)
{
    return (MEMMAN_API_AllocStaticP(httpMemmanHandle, (uint32_t)size));
}

void prvHTTP_MEMMAN_Free(void *ptr)
{
    (void)MEMMAN_API_FreeStaticP(httpMemmanHandle, ptr);
}

void *prvHTTP_MEMMAN_Realloc(void *ptr, size_t size)
{
    return (MEMMAN_API_ReallocStaticP(httpMemmanHandle, ptr, (uint32_t)size));
}
#endif /* !HTTP_MEMMAN_USE_MACRO */

void *prvHTTP_MEMMAN_Calloc(size_t nmemb, size_t size)
{
    void *p;

    p = MEMMAN_API_AllocStaticAlignP(httpMemmanHandle,(uint32_t)nmemb*size, 8U);

    if(NULL != p)
    {
        memset(p, 0, nmemb * size);
    }

    return p;
}

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH

#ifdef HTTP_MEMMAN_USE_MACRO
void *HTTP_RP_MEMMAN_Malloc(size_t size)
{
    return (MEMMAN_API_AllocStaticP(httpRpMemmanHandle, (uint32_t)size));
}

void HTTP_RP_MEMMAN_Free(void *ptr)
{
    (void)MEMMAN_API_FreeStaticP(httpRpMemmanHandle, ptr);
}

void *HTTP_RP_MEMMAN_Realloc(void *ptr, size_t size)
{
    return (MEMMAN_API_ReallocStaticP(httpRpMemmanHandle, ptr, (uint32_t)size));
}
#else /* !HTTP_MEMMAN_USE_MACRO */
void *prvHTTP_RP_MEMMAN_Malloc(size_t size)
{
    return (MEMMAN_API_AllocStaticP(httpRpMemmanHandle, (uint32_t)size));
}

void prvHTTP_RP_MEMMAN_Free(void *ptr)
{
    (void)MEMMAN_API_FreeStaticP(httpRpMemmanHandle, ptr);
}

void *prvHTTP_RP_MEMMAN_Realloc(void *ptr, size_t size)
{
    return (MEMMAN_API_ReallocStaticP(httpRpMemmanHandle, ptr, (uint32_t)size));
}
#endif /* !HTTP_MEMMAN_USE_MACRO */

void *prvHTTP_RP_MEMMAN_Calloc(size_t nmemb, size_t size)
{
    void *p;

    p = MEMMAN_API_AllocStaticAlignP(httpMemmanHandle,(uint32_t)nmemb*size, 8U);

    if(NULL != p)
    {
        memset(p, 0, nmemb * size);
    }

    return p;
}

#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */

#endif /* _MEMMAN_DFLT_POOL */
#endif /* _USE_LIBC_ALLOC */

