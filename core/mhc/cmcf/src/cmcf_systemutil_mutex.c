/*****************************************************************************
* Copyright (c) NDS Limited 2005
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
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemutil_mutex.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Mutex Interface for thread synchronization.
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <pthread.h>

/* Intramodule includes */
#include "ucos.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_thread.h"

/*===========================================================================*/
/**
 * \brief Initialize a mutex object.
 * \param[in] mutex Mutex object.
 * \param[in] attr  Mutex attributes.
 * \param[in] ctx   SystemUtil Context.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_FAILED failed to init mutex.
 *
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        SYSTEMUTIL_THR_Mutex_t* mutex,
                        SYSTEMUTIL_THR_MutexAttr_t* p_attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
    pthread_mutex_t  *p_mutex;
    SYSTEM_STATUS  return_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    pthread_mutexattr_t attr;
    int            retval;

    (void) p_attr;                /* resolve MISRA rule 16.7 */
    (void) ctx;                 /* resolve MISRA rule 16.7 */

    if( NULL != mutex)
    {
        retval = pthread_mutexattr_init(&attr);
        if (0 == retval)
        {
            retval = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
            if (0 == retval)
            {
                p_mutex = malloc(sizeof(pthread_mutex_t));
                if (NULL != p_mutex)
                {
                    retval = pthread_mutex_init(p_mutex,
                                                &attr);
                    if (retval == 0)
                    {
                        mutex->os_event = (uint32_t)p_mutex;
                        return_status = SYSTEMUTIL_STATUS_OK;
                    }
                }
            }
        }
        (void)pthread_mutexattr_destroy(&attr);
    }

    return (return_status);
}

/*===========================================================================*/
/**
 * \brief Lock a mutex object.
 * \param[in] mutex Mutex object
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock (
                        SYSTEMUTIL_THR_Mutex_t* MutexInfo )
{
    SYSTEM_STATUS    return_status = SYSTEMUTIL_STATUS_OK;
    pthread_mutex_t  *p_mutex;
    int              retval;

    if( NULL != MutexInfo )
    {
        p_mutex = (pthread_mutex_t *)MutexInfo->os_event;
        if (NULL != p_mutex)
        {
            retval = pthread_mutex_lock(p_mutex);
            if (0 != retval)
            {
                printf("pthread_mutex_lock() failed = %d\n", retval);
                return_status = SYSTEMUTIL_STATUS_FAILED;
            }
        }
    }
    else
    {
        return_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    //printf("SYSTEMUTIL_THR_MutexLock() return_status: %ld\n", return_status);
    return (return_status);
}

/*===========================================================================*/
/**
 * \brief Unlock a mutex object.
 * \param[in] mutex Mutex object.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock (
                        SYSTEMUTIL_THR_Mutex_t* MutexInfo )
{
    pthread_mutex_t  *p_mutex;
    SYSTEM_STATUS  return_status = SYSTEMUTIL_STATUS_OK;
    int            retval;

    if( NULL != MutexInfo )
    {
        p_mutex = (pthread_mutex_t *)MutexInfo->os_event;
        if (NULL != p_mutex)
        {
            retval = pthread_mutex_unlock(p_mutex);
            if (0 != retval)
            {
                printf("pthread_mutex_unlock() failed = %d\n", retval);
                return_status = SYSTEMUTIL_STATUS_FAILED;
            }
        }
    }
    else
    {
        return_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    //printf("SYSTEMUTIL_THR_MutexUnlock() return_status: %ld\n", return_status);
    return (return_status);
}

/*===========================================================================*/
/**
 * \brief Destroy a mutex object.
 * \param[in] mutex Mutex object.
 *
 * \retval #SYSTEMUTIL_STATUS_OK    mutex successfully destroyed.
 * \retval #SYSTEMUTIL_STATUS_FAILED    internal error.
 *
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexDestroy(
                        SYSTEMUTIL_THR_Mutex_t* MutexInfo )
{
    pthread_mutex_t  *p_mutex;
    int               retval;

    p_mutex = (pthread_mutex_t *)MutexInfo->os_event;
    if (NULL != p_mutex)
    {
        retval = pthread_mutex_destroy(p_mutex);
        if (0 != retval)
        {
            printf("pthread_mutex_destroy() failed. Status = %d\n", retval);
        }
        else
        {
            free(p_mutex);
            MutexInfo->os_event = 0u;
        }
    }

    return (SYSTEMUTIL_STATUS_OK);
}


