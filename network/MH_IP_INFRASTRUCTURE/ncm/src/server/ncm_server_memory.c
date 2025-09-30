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
#include <string.h> /* memset */

#include <ncm.h>
#include <ncm_common.h>
#include <ncm_server_memory.h>


/***************************************************************************
 *          Public functions - Static allocation
 ***************************************************************************/

SYSTEM_STATUS ncm_server_alloc_ex(
        void         ** addr,
        uint32_t        size,
        const char    * alloc_name,
        const char    * file,
        int32_t         line)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    void * l_addr = NULL;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_alloc_ex");
    NCM_COMMON_ASSERT(NULL != addr);
    NCM_COMMON_ASSERT(0U != size);
    NCM_COMMON_ASSERT(NULL != alloc_name);

    l_addr = NCM_SERVER_ALLOC(size);
    if (NULL == l_addr)
    {
        if (NULL != file) {
            NCM_LOG_ERROR(("%s@L:%d Failed to allocate memory for \"%s\".", file, line, alloc_name));
        }
        else {
            NCM_LOG_ERROR(("Failed to allocate memory for \"%s\".", alloc_name));
        }
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }
    memset(l_addr, 0, size);

#ifdef NCM_DEBUG_MEMORY
    if (NULL != file) {
        NCM_LOG_INFO(("%s@L:%d Allocated \"%s\" (size=%u bytes) at address %#x.",
                file, line,
                alloc_name, size, l_addr));
    }
    else {
        NCM_LOG_INFO(("Allocated \"%s\" (size=%u bytes) at address %#x.",
                alloc_name, size, l_addr));
    }
#endif

Error:
    *addr = l_addr;
    return l_status;
}


void ncm_server_free_ex(
        void         ** addr,
        const char    * alloc_name,
        const char    * file,
        int32_t         line)
{
    void * l_addr = NULL;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_free_ex");
    NCM_COMMON_ASSERT( NULL != addr );
    NCM_COMMON_ASSERT( NULL != alloc_name );

    /* Exit with success if no alloc was done. */
    l_addr = *addr;

    if (NULL != l_addr)
    {
#ifdef NCM_DEBUG_MEMORY
        if (NULL != file) {
            NCM_LOG_INFO(("%s@L:%d Freeing \"%s\" at address %#x.",
                    file, line,
                    alloc_name, l_addr));
        }
        else {
            NCM_LOG_INFO(("Freeing \"%s\" at address %#x.",
                    alloc_name, l_addr));
        }
#endif
        NCM_SERVER_FREE(l_addr);

        /* Erase the pointer. */
        *addr = NULL;
    }
}


SYSTEM_STATUS ncm_server_alloc_systemutil_ex(
        void         ** addr,
        uint32_t        size,
        const char    * alloc_name,
        const char    * file,
        int32_t         line)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    void * l_addr = NULL;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_alloc_systemutil_ex");
    NCM_COMMON_ASSERT(NULL != addr);
    NCM_COMMON_ASSERT(0U != size);
    NCM_COMMON_ASSERT(NULL != alloc_name);

    l_addr = MEMMAN_API_AllocStaticP(NCM_SERVER_SYSTEMUTIL_MemoryPool, size);
    if (NULL == l_addr)
    {
        if (NULL != file) {
            NCM_LOG_ERROR(("%s@L:%d Failed to allocate memory for \"%s\".", file, line, alloc_name));
        }
        else {
            NCM_LOG_ERROR(("Failed to allocate memory for \"%s\".", alloc_name));
        }
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }
    memset(l_addr, 0, size);

#ifdef NCM_DEBUG_MEMORY
    if (NULL != file) {
        NCM_LOG_INFO(("%s@L:%d Allocated \"%s\" (size=%u bytes) at address %#x.",
                file, line,
                alloc_name, size, l_addr));
    }
    else {
        NCM_LOG_INFO(("Allocated \"%s\" (size=%u bytes) at address %#x.",
                alloc_name, size, l_addr));
    }
#endif

Error:
    *addr = l_addr;
    return l_status;
}


void ncm_server_free_systemutil_ex(
        void         ** addr,
        const char    * alloc_name,
        const char    * file,
        int32_t         line)
{
    void * l_addr = *addr;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_free_sytemutil_ex");
    NCM_COMMON_ASSERT( NULL != addr );
    NCM_COMMON_ASSERT( NULL != alloc_name );

    /* Exit with success if no config was set. */
    if (NULL != l_addr)
    {
#ifdef NCM_DEBUG_MEMORY
        if (NULL != file) {
            NCM_LOG_INFO(("%s@L:%d Freeing \"%s\" at address %#x.",
                    file, line,
                    alloc_name, l_addr));
        }
        else {
            NCM_LOG_INFO(("Freeing \"%s\" at address %#x.",
                    alloc_name, l_addr));
        }
#endif
        MEMMAN_API_FreeStaticP(NCM_SERVER_SYSTEMUTIL_MemoryPool, l_addr);


        /* Erase the pointer. */
        *addr = NULL;
    }
}



/***************************************************************************
 *          Public functions - Allocator
 ***************************************************************************/


SYSTEM_STATUS ncm_server_allocator_create(
        ncm_server_allocator_t        * allocator,
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance,
        uint32_t                        element_size,
        const char                    * element_name)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_allocator_create"));
    NCM_COMMON_ASSERT( NULL != allocator );


#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_FATAL(("sizeof(%s)=%u bytes.", element_name, element_size));
#endif

    /* If FW functionality is not requested by a project, do not create an allocator. */
    if (max_instance == 0U)
    {
       NCM_LOG_INFO(("No allocator of \"%s\" elements has been created (max_instance == 0U).",
               element_name));
       goto Error;
    }

    allocator->allocator = MEMMAN_API_CreateAllocatorP(
            memory_pool,
            element_size,
            max_instance,
            0U);
    if (NULL == allocator->allocator)
    {
       NCM_LOG_ERROR(("Failed to create the allocator of \"%s\" elements (max_instance = %u).",
               element_name,
               max_instance));
       l_status = NCM_STATUS_FAILURE;
       goto Error;
    }

    /* Fill the rest of the parameters. */
    allocator->mem_pool = memory_pool;
    allocator->element_name = element_name;
    allocator->element_size = element_size;
#ifdef NCM_DEBUG_MEMORY
    allocator->allocate_nb = 0U;
    allocator->allocate_max_nb = 0U;
#endif

    NCM_LOG_INFO(("The allocator of \"%s\" elements (max_instance = %u) has been created: %p.",
            allocator->element_name,
            max_instance,
            allocator->allocator));

Error:
   NCM_LOG_FN_EXIT(l_status);
   return l_status;
}


SYSTEM_STATUS ncm_server_allocator_destroy(
        ncm_server_allocator_t        * allocator)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_allocator_destroy"));
    NCM_COMMON_ASSERT( NULL != allocator );


    /* Allocator may not be created when a functionality is not enabled in a project. */
    if (NULL == allocator->allocator)
    {
        NCM_LOG_INFO(("Allocator was not created."));
        goto Error;
    }

    l_status = MEMMAN_API_DestroyAllocatorP(
            allocator->mem_pool,
            allocator->allocator);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to destroy the allocator of \"%s\" elements: %#x.",
                allocator->element_name,
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Erase the pointer. */
    allocator->allocator = NULL;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_alloc_element_ex(
        ncm_server_allocator_t    * allocator,
        void                     ** element_addr,
        const char                * file,
        int32_t                     line)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    void * l_element_addr = NULL;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_alloc_element_ex");
    /*NCM_COMMON_ASSERT( NULL != allocator );
    NCM_COMMON_ASSERT( NULL != element_addr );*/
    if ((NULL == element_addr) || (NULL == allocator))
    {
        NCM_LOG_ERROR(("element_addr = %#x  allocator = %#x.",
                        element_addr, allocator));
        goto Error;
    }
    if (NULL == allocator->allocator)
    {
        NCM_LOG_ERROR(("allocator->allocator = %#x.",
                        allocator->allocator));
        goto Error;
    }

    l_element_addr = NCM_SERVER_ELEMENT_ALLOC(allocator->allocator);

    if (NULL == l_element_addr)
    {
        if (NULL != file)
        {
            NCM_LOG_ERROR(("%s@L:%d Failed to allocate element \"%s\" in allocator.",
                    file, line, allocator->element_name));
        }
        else
        {
            NCM_LOG_ERROR(("Failed to allocate element \"%s\" in allocator.",
                    allocator->element_name));
        }
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }

    /* Memset the memory to zero. */
    memset(l_element_addr, 0, allocator->element_size);

#ifdef NCM_DEBUG_MEMORY
    /* Print info about the newly allocated element. */
    if (NULL != file)
    {
        NCM_LOG_INFO(("%s@L:%d Allocated element \"%s\" (size=%u bytes) at address %#x in allocator.",
                file, line,
                allocator->element_name, allocator->element_size, l_element_addr));
    }
    else
    {
        NCM_LOG_INFO(("Allocated element \"%s\" (size=%u bytes) at address %#x in allocator.",
                allocator->element_name, allocator->element_size, l_element_addr));
    }

    /* Print info about the allocator. */
    allocator->allocate_nb++;
    if (allocator->allocate_nb > allocator->allocate_max_nb)
    {
        allocator->allocate_max_nb = allocator->allocate_nb;
    }
    NCM_LOG_INFO(("Number of allocated elements \"%s\" in allocator = %u  (max number reached = %u).",
            allocator->element_name,
            allocator->allocate_nb,
            allocator->allocate_max_nb));
#endif


Error:
    /* Return the pointer. */
    *element_addr = l_element_addr;
    return l_status;
}


void ncm_server_free_element_ex(
        ncm_server_allocator_t    * allocator,
        void                     ** element_addr,
        const char                * file,
        int32_t                     line)
{
    void * l_element_addr = NULL;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_free_element");
    /*NCM_COMMON_ASSERT( NULL != allocator );
    NCM_COMMON_ASSERT( NULL != element_addr );*/
    if ((NULL == element_addr) || (NULL == allocator))
    {
        NCM_LOG_ERROR(("element_addr = %#x  allocator = %#x.",
                element_addr, allocator));
        goto Error;
    }
    if (NULL == allocator->allocator)
    {
        NCM_LOG_ERROR(("allocator->allocator = %#x.",
                allocator->allocator));
        goto Error;
    }

    l_element_addr = *element_addr;

    /* Exit silently if no alloc was done. */
    if (NULL != l_element_addr)
    {
#ifdef NCM_DEBUG_MEMORY
        /* Print info about the freed element. */
        if (NULL != file)
        {
            NCM_LOG_INFO(("%s@L:%d Freeing element \"%s\" at address %#x from allocator.",
                    file, line,
                    allocator->element_name, l_element_addr));
        }
        else
        {
            NCM_LOG_INFO(("Freeing element \"%s\" at address %#x from allocator.",
                    allocator->element_name, l_element_addr));
        }
#endif
        NCM_SERVER_ELEMENT_FREE(allocator->allocator, l_element_addr);

#ifdef NCM_DEBUG_MEMORY
        /* Print info about the allocator. */
        NCM_LOG_INFO(("Number of allocated elements \"%s\" in allocator = %u  (max number reached = %u).",
                allocator->element_name,
                --(allocator->allocate_nb),
                allocator->allocate_max_nb));
#endif

        /* Erase the pointer. */
        *element_addr = NULL;
    }
Error:
    return;
}




