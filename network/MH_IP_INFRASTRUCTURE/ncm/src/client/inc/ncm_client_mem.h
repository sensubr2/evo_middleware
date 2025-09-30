#ifndef _NCM_CLIENT_MEM_H_
#define _NCM_CLIENT_MEM_H_
/*
Copyright (c) NDS Limited 2008-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#include <memman_api.h>

#include <ncm_log.h>

extern MEMMAN_API_MemoryPoolHandle * G_NCM_CLIENT_MemoryPool;
#define NCM_CLIENT_ALLOC(SIZE)          MEMMAN_API_AllocStaticP(G_NCM_CLIENT_MemoryPool, SIZE)
#ifdef NCM_DEBUG
#define NCM_CLIENT_FREE(HDL) \
    do { \
        SYSTEM_STATUS ll_memman_st = MEMMAN_API_FreeStaticP(G_NCM_CLIENT_MemoryPool, HDL); \
        if (!SYSTEM_STATUS_IS_OK(ll_memman_st)) \
        { \
            NCM_LOG_ERROR(("Failed to free the pointer %#lx: %#lx.", \
                        HDL, ll_memman_st)); \
        } \
    } while(0)
#else
#define NCM_CLIENT_FREE(HDL)            (void)MEMMAN_API_FreeStaticP(G_NCM_CLIENT_MemoryPool, HDL)
#endif

#define NCM_CLIENT_REALLOC(HDL, SIZE)   MEMMAN_API_ReallocStaticP(G_NCM_CLIENT_MemoryPool, HDL, SIZE);


#endif /* _NCM_CLIENT_MEM_H_ */
