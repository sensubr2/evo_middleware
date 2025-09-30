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

#include <string.h>

#include <systemutil_thread.h>

#include <ncm.h>
#include <ncm_server_util.h>
#include <ncm_server_thread.h>
#include <ncm_config.h>

/*
 * LOCAL STRUCTURE DEFINITION
 */
struct ncm_server_thread_st {
    ncm_itc_t               * itc;
    SYSTEMUTIL_THR_Thread_t thr;
};

#define MAX_THREAD_NAME_CONFIG_LENGTH   32U
#define THREAD_NAME_EXTENTION           "_THREAD"
/*
 * STATIC VARIABLES
 */
static uint32_t     g_ncm_server_thread_nb = 0U;
#if 0
static MEMMAN_API_Allocator *s_ncm_server_thread_stack_allocator = NULL;
static MEMMAN_API_Allocator *s_ncm_server_thread_struct_allocator = NULL;

void ncm_server_thread_allocator_create(
        MEMMAN_API_MemoryPoolHandle *memory_pool,
        uint32_t               max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY(("ncm_server_thread_allocator_create"));

    s_ncm_server_thread_stack_allocator =
        MEMMAN_API_CreateAllocatorP(memory_pool,
                elemSize,
                max_instance,
                0U);
    if (s_ncm_server_thread_stack_allocator != NULL)
    {
        NCM_LOG_INFO(("The allocator of ncm_server_thread stack has been created."));
        s_ncm_server_thread_struct_allocator =
            MEMMAN_API_CreateAllocatorP(memory_pool,
                    sizeof(struct ncm_server_thread_st),
                    max_instance,
                    0U);
        if (s_ncm_server_thread_struct_allocator == NULL)
        {
            SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Failed to create the allocator of ncm_server_thread structures."));
            l_ret = MEMMAN_API_DestroyAllocatorP(
                                    memory_pool,
                                    s_ncm_server_thread_struct_allocator);
#ifndef DIAG_RELEASE
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(("Failed to destroy the allocator of ncm_server_thread stack: %#lx.",
                        l_ret));
            }
#endif /* DIAG_RELEASE */
        }
        else
        {
            NCM_LOG_INFO(("The allocator of ncm_server_thread structures has been created."));
            l_status = NCM_STATUS_OK;
        }
    }
#ifndef DIAG_RELEASE
    else
    {
        NCM_LOG_ERROR(("Failed to create the allocator of ncm_server_thread stack."));
    }
#endif /* DIAG_RELEASE */

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_thread_allocator_destroy(
        MEMMAN_API_MemoryPoolHandle *memory_pool)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY(("ncm_server_thread_allocator_create"));

    l_ret = MEMMAN_API_DestroyAllocatorP(
                            memory_pool,
                            s_ncm_server_thread_stack_allocator);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to destroy the allocator of ncm_server_thread stack: %#lx.",
                    l_ret));
        l_status = l_ret;
    }
    l_ret = MEMMAN_API_DestroyAllocatorP(
                            memory_pool,
                            s_ncm_server_thread_struct_allocator);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to destroy the allocator of ncm_server_thread structures: %#lx.",
                    l_ret));
        l_status = l_ret;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

int ncm_server_thread_get_itc_fd(
    const ncm_server_thread_t * thread )
{
    SYSTEM_STATUS       l_status = NCM_STATUS_FAILURE;
    int                 l_fd = -1;
    DIAG_DECLARE_FUNCTION("ncm_server_thread_get_itc_fd");

    NCM_COMMON_ASSERT(NULL != thread);

    l_status = ncm_itc_get_read_fd( thread->itc, &l_fd );
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve the file descriptor of the ITC queue: %#x",
                    l_status));
        l_fd = -1;
    }
    NCM_LOG_INFO(("Returned fd: %li.", l_fd));

    return l_fd;
}

SYSTEM_STATUS ncm_server_thread_create(
    const SYSTEMUTIL_CTX_Context     * ctx,
    const char                       * thread_name,
    void                             * (*start_routine) (void *arg),
    void                             * args,
    ncm_server_thread_t             ** thr )
{
    SYSTEM_STATUS       l_status = NCM_STATUS_FAILURE;
    ncm_server_thread_t * l_ncm_thr = NULL;
    
    NCM_LOG_FN_ENTRY(("ncm_server_thread_create"));

    l_ncm_thr = NCM_SERVER_ALLOC(sizeof(*l_ncm_thr));

    if (l_ncm_thr == NULL)
    {
        NCM_LOG_ERROR(("Failed to allocate the ncm structure "
                    "of the thread \"%s\".", thread_name));
        *thr = NULL;
    }
    else
    {
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated thread (sizeof(ncm_server_thread_t)=%u) at address %#x.",
                sizeof(ncm_server_thread_t),
                l_ncm_thr));
#endif

        if (g_ncm_server_thread_nb == 0U)
        {
            l_status = SYSTEMUTIL_THR_Init();
            if ( ! SYSTEM_STATUS_IS_OK(l_status) )
            {
                NCM_LOG_ERROR(("Failed to initialize SYSTEMUTIL thread API: %#lx",
                            l_status));
                NCM_SERVER_FREE(l_ncm_thr);
#ifdef DEBUG
                l_ncm_thr = NULL;
#endif
            }
            else
            {
                g_ncm_server_thread_nb = 1U;
            }
        }
        else
        {
            l_status = SYSTEMUTIL_STATUS_OK;
            g_ncm_server_thread_nb++;
        }
        if ( SYSTEM_STATUS_IS_OK(l_status) )
        {
            ncm_itc_t   *l_ncm_itc = NULL;

            l_status = ncm_itc_create(&l_ncm_itc,NCM_SERVER_MAIN_MemoryPool);
            if ( ! SYSTEM_STATUS_IS_OK( l_status ) )
            {
                NCM_LOG_ERROR(("Failed to create the ITC channel "
                            "for the thread \"%s\": %#lx.",
                            thread_name, l_status));
            }
            else
            {
                char l_config_name[MAX_THREAD_NAME_CONFIG_LENGTH] = "";
                strncpy(l_config_name,
                        thread_name,
                        MAX_THREAD_NAME_CONFIG_LENGTH);
                strncat(l_config_name,
                        THREAD_NAME_EXTENTION,
                        MAX_THREAD_NAME_CONFIG_LENGTH);
                l_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                        &(l_ncm_thr->thr),
                        NCM_COMPONENT_CONFIG_FILE_NAME,
                        l_config_name);
                if ( l_status != SYSTEMUTIL_STATUS_OK )
                {
                    NCM_LOG_ERROR(("Unable to configure "
                                "the thread \"%s\": %#lx",
                                l_config_name, l_status));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    ncm_server_thread_arg_t * l_ncm_thr_args =
                        NCM_SERVER_ALLOC(sizeof(*l_ncm_thr_args));
                    if (l_ncm_thr_args == NULL)
                    {
                        NCM_LOG_ERROR(("Failed to allocate the ncm arguments "
                                    "of the thread \"%s\".", thread_name));
                        l_status = NCM_STATUS_FAILURE;
                    }
                    else
                    {
#ifdef NCM_DEBUG_MEMORY
                        NCM_LOG_INFO(("Allocated thread (sizeof(ncm_server_thread_arg_t)=%u) at address %#x.",
                                sizeof(ncm_server_thread_arg_t),
                                l_ncm_thr_args));
#endif

                        l_ncm_thr_args->args = args;
                        l_ncm_thr_args->itc = l_ncm_itc;
                        l_ncm_thr->itc = l_ncm_itc;
                        /*
                         * The ncm_server_thread could be a argument of the thread.
                         * So, field the pointer to be sure that it can be used
                         * in the main function of the thread.
                         */
                        *thr = l_ncm_thr;
                        l_status = SYSTEMUTIL_THR_Create(
                                &(l_ncm_thr->thr),
                                thread_name, 
                                start_routine,
                                (void *)l_ncm_thr_args,
                                *ctx);
                        if ( l_status != SYSTEMUTIL_STATUS_OK)
                        {
                            NCM_LOG_ERROR(("Unable to start the thread \"%s\": %#lx",
                                        thread_name, l_status));
                            l_status = NCM_STATUS_FAILURE;
#ifdef DEBUG
                            memset(l_ncm_thr_args, 0 , sizeof(*l_ncm_thr_args));
#endif
                            NCM_SERVER_FREE(l_ncm_thr_args);
#ifdef DEBUG
                            l_ncm_thr_args = NULL;
#endif
                            *thr = NULL;
                        }
                        else
                        {
                            l_status = NCM_STATUS_OK;
                            NCM_LOG_INFO(("Creating the NCM SERVER THREAD "
                                        "implementation has succeeded (%lu thread%s).",
                                        g_ncm_server_thread_nb,
                                        ((g_ncm_server_thread_nb>1U)?"s":"")));
                            /*
                             * The arguments l_ncm_thr_args will be freed
                             * by the thread function.
                             */
                        }
                    }
                }
                if ( !SYSTEM_STATUS_IS_OK(l_status) )
                {
		    SYSTEM_STATUS l_st = ncm_itc_destroy(l_ncm_itc,NCM_SERVER_MAIN_MemoryPool);
                    if ( !SYSTEM_STATUS_IS_OK(l_st) )
                    {
                        NCM_LOG_ERROR(("Failed to destroy "
                                    "the ITC channel of the "
                                    "thread \"%s\": %#lx.",
                                    thread_name, l_st));
                    }
                    l_ncm_itc = NULL;
                }
            }
            if ( !SYSTEM_STATUS_IS_OK(l_status) )
            {
                /* g_ncm_server_thread_nb can not be 0U */
                if (g_ncm_server_thread_nb == 1U)
                {
                    SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_Term();
                    if ( ! SYSTEM_STATUS_IS_OK(l_ret) )
                    {
                        NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL thread API: %#lx",
                                    l_ret));
                    }
                    g_ncm_server_thread_nb = 0U;
                }
                else
                {
                    g_ncm_server_thread_nb--;
                }
                NCM_SERVER_FREE(l_ncm_thr);
#ifdef DEBUG
                l_ncm_thr = NULL;
#endif
                *thr = NULL;

            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_thread_destroy(ncm_server_thread_t *thr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    SYSTEM_STATUS l_return = NCM_STATUS_OK;
    void *l_thread_return = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_thread_destroy");

    l_status = SYSTEMUTIL_THR_Join (
                                &(thr->thr),
                                &l_thread_return);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_FATAL(("Failed to join the NCM SERVER THREAD: %#lx.",
                    l_status));
        l_return = l_status;
    }
    else
    {
        NCM_LOG_INFO(("The NCM SERVER THREAD returns %#lx.",
                    l_thread_return));
    }
    l_status = ncm_itc_destroy( thr->itc,NCM_SERVER_MAIN_MemoryPool );
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_FATAL(("Failed to destroy the NCM SERVER THREAD: %#lx.",
                    l_status));
        l_return = l_status;
    }
    if (g_ncm_server_thread_nb <= 1U)
    {
        l_status = SYSTEMUTIL_THR_Term();
        if ( ! SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL thread api : %#lx", l_status));
            l_return = l_status;
        }
        else
        {
            NCM_LOG_INFO(("The thread has been successfully "
                        "destroyed (%lu thread%s left).",
                        g_ncm_server_thread_nb,
                        ((g_ncm_server_thread_nb>1U)?"s":"")));
        }
        g_ncm_server_thread_nb = 0U;
    }
    else
    {
        g_ncm_server_thread_nb--;
        NCM_LOG_INFO(("The thread has been successfully destroyed (%lu thread%s left).",
                    g_ncm_server_thread_nb, ((g_ncm_server_thread_nb>1U)?"s":"")));
    }
#ifdef DEBUG
    memset(thr,
            0,
            sizeof(*thr));
#endif
    NCM_SERVER_FREE(thr);
#ifdef DEBUG
    thr = NULL;
#endif

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}

