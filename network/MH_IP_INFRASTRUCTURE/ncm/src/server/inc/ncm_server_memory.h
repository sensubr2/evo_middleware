#ifndef _NCM_SERVER_MEMORY_H_
#define _NCM_SERVER_MEMORY_H_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

/**************************/
/*        Include         */
/**************************/

#include <memman_api.h>
#include <system_common.h>

#include <ncm_log.h>


extern MEMMAN_API_MemoryPoolHandle * NCM_SERVER_MAIN_MemoryPool;
extern MEMMAN_API_MemoryPoolHandle * NCM_SERVER_SYSTEMUTIL_MemoryPool;
extern MEMMAN_API_MemoryPoolHandle * NCM_SERVER_THREAD_MemoryPool;



/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_SERVER_ALLOC(SIZE)              MEMMAN_API_AllocStaticP(NCM_SERVER_MAIN_MemoryPool, SIZE)
#define NCM_SERVER_ELEMENT_ALLOC(ALLOCATOR) MEMMAN_API_AllocElementP(NCM_SERVER_MAIN_MemoryPool, ALLOCATOR)

#ifdef NCM_DEBUG
#define NCM_SERVER_FREE(HDL) \
    do { \
        SYSTEM_STATUS ll_memman_st = MEMMAN_API_FreeStaticP(NCM_SERVER_MAIN_MemoryPool, HDL); \
        if (!SYSTEM_STATUS_IS_OK(ll_memman_st)) \
        { \
            NCM_LOG_ERROR(("Failed to free the pointer %#lx: %#lx.", \
                        HDL, ll_memman_st)); \
        } \
    } while(0)
#define NCM_SERVER_ELEMENT_FREE(ALLOCATOR, HDL) \
    do { \
        SYSTEM_STATUS ll_memman_st = MEMMAN_API_FreeElementP(NCM_SERVER_MAIN_MemoryPool, ALLOCATOR, HDL); \
        if (!SYSTEM_STATUS_IS_OK(ll_memman_st)) \
        { \
            NCM_LOG_ERROR(("Failed to free the element %#lx: %#lx.", \
                        HDL, ll_memman_st)); \
        } \
    } while(0)
#else
#define NCM_SERVER_FREE(HDL)                    (void)MEMMAN_API_FreeStaticP(NCM_SERVER_MAIN_MemoryPool, HDL)
#define NCM_SERVER_ELEMENT_FREE(ALLOCATOR, HDL) (void)MEMMAN_API_FreeElementP(NCM_SERVER_MAIN_MemoryPool, ALLOCATOR, HDL)
#endif

#define NCM_SERVER_REALLOC(HDL, SIZE)   MEMMAN_API_ReallocStaticP(NCM_SERVER_MAIN_MemoryPool, HDL, SIZE)



/***************************************************************************
 *          Public functions - Static allocation
 ***************************************************************************/

SYSTEM_STATUS ncm_server_alloc_ex(
        void         ** addr,
        uint32_t        size,
        const char    * alloc_name,
        const char    * file,
        int32_t         line);

#define ncm_server_alloc( addr, size, alloc_name )  \
            ncm_server_alloc_ex( (void **)(addr), size, alloc_name, __FILE__, __LINE__ )


void ncm_server_free_ex(
        void         ** addr,
        const char    * alloc_name,
        const char    * file,
        int32_t         line);

#define ncm_server_free( addr, alloc_name )   \
            ncm_server_free_ex( (void **)(addr), alloc_name, __FILE__, __LINE__ )


SYSTEM_STATUS ncm_server_alloc_systemutil_ex(
        void         ** addr,
        uint32_t        size,
        const char    * alloc_name,
        const char    * file,
        int32_t         line);

#define ncm_server_alloc_systemutil( addr, size, alloc_name )  \
            ncm_server_alloc_systemutil_ex( (void **)(addr), size, alloc_name, __FILE__, __LINE__ )


void ncm_server_free_systemutil_ex(
        void         ** addr,
        const char    * alloc_name,
        const char    * file,
        int32_t         line);

#define ncm_server_free_systemutil( addr, alloc_name )   \
            ncm_server_free_systemutil_ex( (void **)(addr), alloc_name, __FILE__, __LINE__ )



/***************************************************************************
 *          Public functions - Allocator
 ***************************************************************************/

typedef struct {
    MEMMAN_API_Allocator          * allocator;
    MEMMAN_API_MemoryPoolHandle   * mem_pool;
    const char                    * element_name;
    uint32_t                        element_size;
#ifdef NCM_DEBUG_MEMORY
    uint32_t                        allocate_nb;
    uint32_t                        allocate_max_nb;
#endif
} ncm_server_allocator_t;


SYSTEM_STATUS ncm_server_allocator_create(
        ncm_server_allocator_t        * allocator,
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance,
        uint32_t                        element_size,
        const char                    * element_name);


SYSTEM_STATUS ncm_server_allocator_destroy(
        ncm_server_allocator_t        * allocator);


SYSTEM_STATUS ncm_server_alloc_element_ex(
        ncm_server_allocator_t    * allocator,
        void                     ** element_addr,
        const char                * file,
        int32_t                     line);

#define ncm_server_alloc_element( allocator, element_addr ) \
            ncm_server_alloc_element_ex( (allocator), (void **)(element_addr), __FILE__, __LINE__ )



void ncm_server_free_element_ex(
        ncm_server_allocator_t    * allocator,
        void                     ** element_addr,
        const char                * file,
        int32_t                     line);

#define ncm_server_free_element( allocator, element_addr )  \
            ncm_server_free_element_ex( (allocator), (void **)(element_addr), __FILE__, __LINE__ )




#endif /* !_NCM_SERVER_MEMORY_H_ */
