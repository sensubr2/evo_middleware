/**
 * @file        systemutil_cond.c
 *
 * @verbatim
 *
 * Copyright (c) Cisco Systems 2015
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco Systems and may not be used except in accordance with the terms
 * of the licence that you have entered into with Cisco Systems.
 * Use of this material without an express licence from Cisco Systems
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @brief   CondVar wrapper API to use CLOCK_MONOTONIC
 */

#include <errno.h>
#include <string.h>

#include "systemutil_sync.h"

#ifdef DEBUG
#define LOG(msg) do {\
                        printf("%s:%u: ", __FILE__, __LINE__);\
                        printf msg;\
                        printf("\n");\
                        fflush(stdout);\
                    } while(0)
#else
#define LOG(msg)
#endif

#define COND_MAGIC (0x369F347AU) /* CRC32 for string "Magic Number" */
#define NANO_SEC   (1000*1000*1000UL)

/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/**
 * @brief Initialise a condition variable object.
 *
 * @param[in] cond  Condition variable to initialise.
 * @param[in] pshared If pshared is false, then the semaphore is shared between the
 *            threads of a process, and should be located at some address that is
 *            visible to all threads (e.g., a global variable, or a variable
 *            allocated dynamically on the heap).
 *            If pshared is true, then the semaphore is shared between
 *            processes, and should be located in a region of shared memory.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_ALREADY_DONE if detected that the condition variable was already initialised.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER cond parameter is a null pointer.
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondInit(SYSTEMUTIL_SYNC_Cond_t* cond, bool shared)
{
    SYSTEM_STATUS      l_status   = SYSTEMUTIL_STATUS_FAILED;
    pthread_condattr_t pcond_attr = {};

    if (NULL == cond)
    {
        LOG(("'cond' parameter is NULL"));
        l_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (COND_MAGIC == cond->magic)
    {
        LOG(("Double initialisation of the condition variable detected (%#08X / %#08X)", cond->magic, COND_MAGIC));
        l_status = SYSTEMUTIL_STATUS_ALREADY_DONE;
    }
#endif
    else if (0 != pthread_condattr_init(&pcond_attr))
    {
        LOG(("pthread_condattr_init() failed, error : %s", strerror(errno)));
    }
#ifndef MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED /* for new platforms this is not defined, so we will use monotonic! */
    else if (0 != pthread_condattr_setclock(&pcond_attr, CLOCK_MONOTONIC))
    {
        LOG(("pthread_condattr_setclock() failed, error : %s", strerror(errno)));
    }
#endif
    else if (0 != pthread_condattr_setpshared(&pcond_attr,
                    (shared == false)? PTHREAD_PROCESS_PRIVATE : PTHREAD_PROCESS_SHARED))
    {
        LOG(("pthread_condattr_setpshared() failed, error : %s", strerror(errno)));
    }
    else if (0 != pthread_cond_init(&cond->cond, &pcond_attr))
    {
        LOG(("pthread_cond_init() failed, error : %s", strerror(errno)));
    }
    else
    {
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
        cond->magic = COND_MAGIC;
#endif
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}


/**
 * @brief Destroy the specified condition variable.
 *
 * @param[in]  cond  Condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid condition variable.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondDestroy(SYSTEMUTIL_SYNC_Cond_t* cond)
{
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == cond)
    {
        LOG(("'cond' parameter is NULL"));
        l_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (COND_MAGIC != cond->magic)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", cond->magic, COND_MAGIC));
        l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else
    {
        /* best effort from now on */
        if (0 != pthread_cond_destroy(&cond->cond))
        {
            LOG(("pthread_cond_destroy() failed, error : %s", strerror(errno)));
        }

#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
        cond->magic = 0xDEADDEAD; /* Mark it as "dead" so it won't be accepted until next init */
#endif
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

/**
 * @brief Unblock at least one of the threads that are blocked on the specified condition.
 *
 * @param[in]  cond  Condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid condition variable.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondSignal(SYSTEMUTIL_SYNC_Cond_t* cond)
{
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == cond)
    {
        LOG(("'cond' parameter is NULL"));
        l_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (COND_MAGIC != cond->magic)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", cond->magic, COND_MAGIC));
        l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (0 != pthread_cond_signal(&cond->cond))
    {
        LOG(("pthread_cond_signal() failed, error : %s", strerror(errno)));
    }
    else
    {
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

/**
 * @brief Unblock all threads that are blocked on the specified condition.
 *
 * @param[in]  cond  Condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid condition variable.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondBroadcast(SYSTEMUTIL_SYNC_Cond_t* cond)
{
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == cond)
    {
        LOG(("'cond' parameter is NULL"));
        l_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (COND_MAGIC != cond->magic)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", cond->magic, COND_MAGIC));
        l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (0 != pthread_cond_broadcast(&cond->cond))
    {
        LOG(("pthread_cond_broadcast() failed, error : %s", strerror(errno)));
    }
    else
    {
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

/**
 * @brief Block on a condition variable and release mutex.
 *
 * @param[in]  cond  Condition variable.
 * @param[in]  mutex Mutex that will be locked after function returns.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex or condition variable
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondWait(SYSTEMUTIL_SYNC_Cond_t* cond,
                                              SYSTEMUTIL_THR_Mutex_t* mutex)
{
    SYSTEM_STATUS    l_status  = SYSTEMUTIL_STATUS_FAILED;
    pthread_mutex_t* int_mutex = NULL;

    if ((NULL == cond) || (NULL == mutex))
    {
        LOG(("input parameter is NULL"));
        l_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (COND_MAGIC != cond->magic)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", cond->magic, COND_MAGIC));
        l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (SYSTEMUTIL_THR_MutexGetInternal(mutex, &int_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        LOG(("SYSTEMUTIL_THR_MutexGetInternal() failed"));
    }
    else if (0 != pthread_cond_wait(&cond->cond, int_mutex))
    {
        LOG(("pthread_cond_wait() failed, error : %s", strerror(errno)));
    }
    else
    {
        l_status = SYSTEMUTIL_STATUS_OK;
    }

    return l_status;
}

/**
 * @brief Block on a condition variable and release mutex until an absolute time passes.
 *
 * @param[in]  cond  Condition variable.
 * @param[in]  mutex Mutex that will be locked after function returns.
 * @param[in]  abs_timeout Absolute time at which the function will stop waiting.
 *                         This value should be obtained by calling SYSTEMUTIL_SYNC_GetTime().
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_TIMEDOUT wait operation timed out.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex or condition variable
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondTimedWait(SYSTEMUTIL_SYNC_Cond_t* cond,
                                                   SYSTEMUTIL_THR_Mutex_t* mutex,
                                                   const SYSTEMUTIL_SYNC_timespec* abs_timeout)
{
    SYSTEM_STATUS    l_status  = SYSTEMUTIL_STATUS_FAILED;
    pthread_mutex_t* int_mutex = NULL;

    if ((NULL == cond) || (NULL == mutex) || (NULL == abs_timeout))
    {
        LOG(("input parameter is NULL"));
        l_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (COND_MAGIC != cond->magic)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", cond->magic, COND_MAGIC));
        l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (SYSTEMUTIL_THR_MutexGetInternal(mutex, &int_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        LOG(("SYSTEMUTIL_THR_MutexGetInternal() failed"));
    }
    else
    {
        switch (pthread_cond_timedwait(&cond->cond, int_mutex, (struct timespec*)abs_timeout))
        {
            case 0:
                l_status = SYSTEMUTIL_STATUS_OK;
                break;
            case ETIMEDOUT:
                l_status = SYSTEMUTIL_STATUS_TIMEDOUT;
                break;
            default:
                LOG(("pthread_cond_timedwait() failed, error : %s", strerror(errno)));
                l_status = SYSTEMUTIL_STATUS_FAILED;
                break;
        }
    }

    return l_status;
}

