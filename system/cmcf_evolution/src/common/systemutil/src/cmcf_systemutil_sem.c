/**
 * @file        systemutil_sem.c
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
 * @brief   Sem API implementation using CLOCK_MONOTONIC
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

#define SEM_MAGIC (0xB9808A39U) /* CRC32 for string "Sem Magic Number" */
#define NANO_SEC  (1000*1000*1000LU)

/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/*
 * @brief Function that can be used to check the presence of libclocks.a for the platform being compiled.
 *
 * @retval #true  if libclocks.a was removed for the platform being compiled.
 * @retval #false if libclocks.a is still being used for the platform being compiled.
 */
bool SYSTEMUTIL_SYNC_IsClockMonotonicNativelySupported(void)
{
#ifndef MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED /* for new platforms this is not defined, so monotonic is supported! */
    return true;
#else
    return false;
#endif
}

/*
 * @brief Calls internally clock_gettime() with the following consideration:
 *  - if FFF_USE_MONOTONIC is defined, it will use CLOCK_MONOTONIC as feed;
 *  - else it will use CLOCK_REALTIME as the feed.
 *
 * @param[in] ts Semaphore object to initialise
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER timespec parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_GetTime(SYSTEMUTIL_SYNC_timespec* ts)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (ts == NULL)
    {
        LOG(("'ts' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED /* for new platforms this is not defined, so we will use monotonic! */
    else if (clock_gettime(CLOCK_MONOTONIC, (struct timespec*)ts) != 0)
#else
    else if (clock_gettime(CLOCK_REALTIME,  (struct timespec*)ts) != 0)
#endif
    {
        LOG(("clock_gettime() failed: %s", strerror(errno)));
    }
    else
    {
        ret = SYSTEMUTIL_STATUS_OK;
    }

    return ret;
}

/**
 * @brief Initialise the semaphore object.
 *
 * @param[in] sem Semaphore object to initialise.
 * @param[in] pshared If pshared is false, then the semaphore is shared between the
 *            threads of a process, and should be located at some address that is
 *            visible to all threads (e.g., a global variable, or a variable
 *            allocated dynamically on the heap).
 *            If pshared is true, then the semaphore is shared between
 *            processes, and should be located in a region of shared memory.
 * @param[in] initial_value The initial value for the semaphore
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_ALREADY_DONE if detected that the semaphore was already initialised.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemInit(SYSTEMUTIL_SYNC_Sem_t* sem,
                                      bool shared,
                                      uint32_t initial_value)
{
    SYSTEM_STATUS       ret         = SYSTEMUTIL_STATUS_FAILED;
    pthread_condattr_t  pcond_attr  = {};
    pthread_mutexattr_t pmutex_attr = {};
    int                 pshared     = (shared == false) ? PTHREAD_PROCESS_PRIVATE : PTHREAD_PROCESS_SHARED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic == SEM_MAGIC)
    {
        LOG(("Double initialisation of the SEM detected (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_ALREADY_DONE;
    }
#endif
    /* -------- handle the cond-var ------- */
    else if (pthread_condattr_init(&pcond_attr) != 0)
    {
        LOG(("pthread_condattr_init() failed: %s", strerror(errno)));
    }
#ifndef MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED /* for new platforms this is not defined, so we will use monotonic! */
    else if (pthread_condattr_setclock(&pcond_attr, CLOCK_MONOTONIC) != 0)
    {
        LOG(("pthread_condattr_setclock() failed: %s", strerror(errno)));
    }
#endif
    else if (0 != pthread_condattr_setpshared(&pcond_attr, pshared))
    {
        LOG(("pthread_condattr_setpshared() failed: %s", strerror(errno)));
    }
    else if (0 != pthread_cond_init(&sem->condvar, &pcond_attr))
    {
        LOG(("pthread_cond_init() failed: %s", strerror(errno)));
    }
    else if (0 != pthread_condattr_destroy(&pcond_attr))
    {
        LOG(("pthread_condattr_destroy() failed: %s", strerror(errno)));
    }
    /* -------- handle the mutex ------- */
    else if (0 != pthread_mutexattr_init(&pmutex_attr))
    {
        LOG(("pthread_mutexattr_init() failed: %s", strerror(errno)));
    }
    else if (0 != pthread_mutexattr_setpshared(&pmutex_attr, pshared))
    {
        LOG(("pthread_mutexattr_setpshared() failed: %s", strerror(errno)));
    }
    else if (0 != pthread_mutex_init(&sem->mutex, &pmutex_attr))
    {
        LOG(("pthread_mutex_init() failed: %s", strerror(errno)));
    }
    else if (0 != pthread_mutexattr_destroy(&pmutex_attr))
    {
        LOG(("pthread_mutexattr_destroy() failed: %s", strerror(errno)));
    }
    else
    {
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
        sem->magic = SEM_MAGIC;
#endif
        sem->value = initial_value;

        ret = SYSTEMUTIL_STATUS_OK;
    }

    return ret;
}

/**
 * @brief Destroy the semaphore object.
 *
 * @param[in] sem Semaphore object to destroy
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemDestroy(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic != SEM_MAGIC)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else
    {
        /* best effort from now on */
        ret = SYSTEMUTIL_STATUS_OK;

        if (0 != pthread_cond_destroy(&sem->condvar))
        {
            LOG(("pthread_cond_destroy() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }

        if (0 != pthread_mutex_destroy(&sem->mutex))
        {
            LOG(("pthread_mutex_destroy() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }

#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
        sem->magic = 0xDEADDEAD; /* Mark it as "dead" so it won't be accepted until next init */
#endif
    }

    return ret;
}

/**
 * @brief Increment (unlock) the semaphore (V operation).
 *
 * @param[in] sem Semaphore object
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemPost(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic != SEM_MAGIC)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (pthread_mutex_lock(&sem->mutex) != 0)
    {
        LOG(("pthread_mutex_lock() failed: %s", strerror(errno)));
    }
    else
    {
        /* NOTE: we are using _broadcast_ instead of _signal_ because from the SIGNAL MAN page there is no guarantee that if 2 _signal_ are done in
         * a row (not giving time to a wait to wake-up yet) there is no guarantee that the same _wait_ won't consume the 2 _signals_.
         * This is a problem as the _value_ is increased twice, but only one _wait_/thread will wake up and consume only one of the increments;
         * the other thread will be blocked until a 3rd signal comes, although the _value_ was not zero!
         *
         * We could however increase the complexity here doing a _signal_ if "value is 0" or a _broadcast_ "if value is bigger than 0".
         * However this increases the complexity and might prevent true-concurrency in what thread to wake up (possibly making our code slower).
         * On the draw-back we are causing "spurious-wake-ups" on the waiting threads (that will use little cycles checking the condition
         * and going to sleep again). Nevertheless this option is safe and less complex.
         */
        if (0 != pthread_cond_broadcast(&sem->condvar))
        {
            LOG(("pthread_cond_broadcast() failed: %s", strerror(errno)));
        }
        else
        {
            sem->value++;
            ret = SYSTEMUTIL_STATUS_OK;
        }

        if (pthread_mutex_unlock(&sem->mutex) != 0)
        {
            LOG(("pthread_mutex_unlock() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return ret;
}

/**
 * @brief Decrement the semaphore (P operation), blocking indefinitely.
 *
 * @param[in] sem Semaphore object
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemWait(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic != SEM_MAGIC)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (pthread_mutex_lock(&sem->mutex) != 0)
    {
        LOG(("pthread_mutex_lock() failed: %s", strerror(errno)));
    }
    else
    {
        if (sem->value == 0) /* we need to wait for a post to be done */
        {
            int status = 0;

            /* Wait for the condition */
            while ((status == 0) && (sem->value == 0))
            {
                status = pthread_cond_wait(&sem->condvar, &sem->mutex);
            }
            if (status == 0)
            {
                sem->value--;
                ret = SYSTEMUTIL_STATUS_OK;
            }
            else
            {
                LOG(("pthread_cond_wait() failed: %s", strerror(errno)));
            }
        }
        else /* there is already a post for this wait --> no sleep needed */
        {
            sem->value--;
            ret = SYSTEMUTIL_STATUS_OK;
        }

        if (pthread_mutex_unlock(&sem->mutex) != 0)
        {
            LOG(("pthread_mutex_unlock() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return ret;
}

/**
 * @brief Decrement the semaphore (P operation) immediately or return
 * IN_USE if impossible.
 *
 * @param[in] sem Semaphore object
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_IN_USE semaphore is at 0.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemTryWait(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic != SEM_MAGIC)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (pthread_mutex_lock(&sem->mutex) != 0)
    {
        LOG(("pthread_mutex_lock() failed: %s", strerror(errno)));
    }
    else
    {
        if (sem->value == 0) /* we need to wait for a post to be done */
        {
            ret = SYSTEMUTIL_STATUS_IN_USE;
        }
        else /* there is already a post for this wait --> no sleep needed */
        {
            sem->value--;
            ret = SYSTEMUTIL_STATUS_OK;
        }

        if (pthread_mutex_unlock(&sem->mutex) != 0)
        {
            LOG(("pthread_mutex_unlock() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return ret;
}

/**
 * @brief Decrement the semaphore (P operation), blocking only
 * until the absolute timeout is reached.
 *
 * The user should use #clock_gettime(, CLOCK_MONOTONIC ) to calculate a
 * time suitable for this function.
 *
 * @param[in] sem Semaphore object
 * @param[in] abs_timeout Absolute time at which the function will stop waiting.
 *                        This value should be obtained by calling SYSTEMUTIL_SYNC_GetTime().
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_TIMEDOUT wait operation timed out.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemTimedWait(SYSTEMUTIL_SYNC_Sem_t* sem,
                                           const SYSTEMUTIL_SYNC_timespec* abs_timeout)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else if (abs_timeout == NULL)
    {
        LOG(("'abs_timeout' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic != SEM_MAGIC)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (pthread_mutex_lock(&sem->mutex) != 0)
    {
        LOG(("pthread_mutex_lock() failed: %s", strerror(errno)));
    }
    else
    {
        if (sem->value == 0) /* we need to wait for a post to be done */
        {
            int status = 0;

            /* Wait for the condition */
            while ((status == 0) && (sem->value == 0))
            {
                status = pthread_cond_timedwait(&sem->condvar, &sem->mutex, (struct timespec*)abs_timeout);
            }
            if (status == 0)
            {
                sem->value--;
                ret = SYSTEMUTIL_STATUS_OK;
            }
            else if (status == ETIMEDOUT)
            {
                ret = SYSTEMUTIL_STATUS_TIMEDOUT;
            }
            else
            {
                LOG(("pthread_cond_timedwait() failed: %s", strerror(errno)));
                ret = SYSTEMUTIL_STATUS_FAILED;
            }
        }
        else /* there is already a post for this wait --> no sleep needed */
        {
            sem->value--;
            ret = SYSTEMUTIL_STATUS_OK;
        }

        if (pthread_mutex_unlock(&sem->mutex) != 0)
        {
            LOG(("pthread_mutex_unlock() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return ret;
}

/**
 * @brief Decrement the semaphore (P operation), blocking only
 * until the relative timeout is reached. Use SYSTEMUTIL_SYNC_SemRelTimedWait
 * as you would use SYSTEMUTIL_SYNC_SemTimedWait, except that
 * SYSTEMUTIL_SYNC_SemTimedWait takes a relative time interval rather
 * than an absolute future time of day as the value of its last argument.
 *
 * @param[in] sem Semaphore object
 * @param[in] msec Number of milliseconds to wait.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_TIMEDOUT wait operation timed out.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemRelTimedWait(SYSTEMUTIL_SYNC_Sem_t* sem,
                                              uint32_t msec)
{
    SYSTEMUTIL_SYNC_timespec abs_timeout = {};

    (void)SYSTEMUTIL_SYNC_GetTime(&abs_timeout);
    abs_timeout.tv_sec  += (msec / 1000U);
    abs_timeout.tv_nsec += (msec % 1000U) * 1000LU * 1000LU;

    /* handle overflow in nano_secs field */
    if (abs_timeout.tv_nsec >= NANO_SEC)
    {
        abs_timeout.tv_sec  += 1;
        abs_timeout.tv_nsec -= NANO_SEC;
    }

    return SYSTEMUTIL_SYNC_SemTimedWait(sem, &abs_timeout);
}

/**
 * @brief Gets the semaphore value.
 *
 * @param[in]  sem Semaphore object
 * @param[out] value address of a variable to store the current value of the semaphore pointed by sem
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid semaphore.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER sem parameter is a null pointer.
 */
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemGetValue(SYSTEMUTIL_SYNC_Sem_t* sem,
                                          uint32_t* value)
{
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_FAILED;

    if (sem == NULL)
    {
        LOG(("'sem' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else if (value == NULL)
    {
        LOG(("'value' parameter is NULL"));
        ret = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    else if (sem->magic != SEM_MAGIC)
    {
        LOG(("Magic Number check failed (%#08X / %#08X)", sem->magic, SEM_MAGIC));
        ret = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif
    else if (pthread_mutex_lock(&sem->mutex) != 0)
    {
        LOG(("pthread_mutex_lock() failed: %s", strerror(errno)));
    }
    else
    {
        *value = sem->value;
        ret = SYSTEMUTIL_STATUS_OK;

        if (pthread_mutex_unlock(&sem->mutex) != 0)
        {
            LOG(("pthread_mutex_unlock() failed: %s", strerror(errno)));
            ret = SYSTEMUTIL_STATUS_FAILED;
        }
    }

    return ret;
}

