/**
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
 */

#ifndef __SYSTEMUTIL_SYNC_H_
#define __SYSTEMUTIL_SYNC_H_

#include <time.h>
#include <stdbool.h>

#include <system_common.h>
#include <systemutil_thread.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************/
/***  P U B L I C  ***********************************************************/
/*****************************************************************************/

/**
 * @brief type returned by the SYSTEMUTIL_SYNC_GetTime()
 *        to be used in timedwait functions of SYNC_SEM and SYNC_COND.
 */
typedef struct timespec SYSTEMUTIL_SYNC_timespec;

/*
 * @brief Function that can be used to check the presence of libclocks.a for the platform being compiled.
 *
 * @retval #true  if libclocks.a was removed for the platform being compiled.
 * @retval #false if libclocks.a is still being used for the platform being compiled.
 */
bool SYSTEMUTIL_SYNC_IsClockMonotonicNativelySupported(void);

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
SYSTEM_STATUS SYSTEMUTIL_SYNC_GetTime(SYSTEMUTIL_SYNC_timespec * ts);

/**
 * The SYSTEMUTIL_SYNC_Sem* functions implement a simple semaphore (either binary
 * or counting) that might be used for synchronisation between threads and processes.
 *
 * The interface is nearly identical to the familiar unnamed POSIX semaphores,
 * but they differ in an important way: SYSTEMUTIL semaphores use CLOCK_MONOTONIC
 * to implement timed wait, and thus should be used in Fusion in preference to
 * POSIX (or SYSV) semaphores.
 *
 * For a more flexible synchronisation mechanism, you can use SYSTEMUTIL
 * condition variables, set up to use CLOCK_MONOTONIC.
 */

/**
 * @brief Semaphore type.
 */
typedef struct
{
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    uint32_t        magic;    /** <!@brief used to detect non initialised structure usage (or possible memory corruption) */
#endif
    pthread_mutex_t mutex;    /** <!@brief mutex to be used with the condvar */
    pthread_cond_t  condvar;  /** <!@brief condvar used to emulate sem APIs */
    uint32_t        value;    /** <!@brief var used for emulation of the inner value/counter of the semaphore */
} SYSTEMUTIL_SYNC_Sem_t;

/**
 * @brief Initialise the semaphore object.
 *
 * @param[in] sem Semaphore object to initialise.
 * @param[in] shared If shared is false, then the semaphore is shared between the
 *            threads of a process, and should be located at some address that is
 *            visible to all threads (e.g., a global variable, or a variable
 *            allocated dynamically on the heap).
 *            If shared is true, then the semaphore is shared between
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
                                      uint32_t initial_value);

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
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemDestroy(SYSTEMUTIL_SYNC_Sem_t* sem);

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
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemPost(SYSTEMUTIL_SYNC_Sem_t* sem);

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
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemWait(SYSTEMUTIL_SYNC_Sem_t* sem);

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
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemTryWait(SYSTEMUTIL_SYNC_Sem_t* sem);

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
                                           const SYSTEMUTIL_SYNC_timespec* abs_timeout);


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
                                              uint32_t msec);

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
                                          uint32_t* value);

/* ======================================================================================== */

/**
 * The SYSTEMUTIL_SYNC_Cond* functions implement a simple conditional variable
 * that might be used for synchronisation between threads and processes.
 *
 * The interface is nearly identical to the familiar POSIX pthread conditional variables,
 * but they differ in an important way: SYSTEMUTIL conditional variable use CLOCK_MONOTONIC
 * to implement timed wait, and thus should be used in Fusion in preference to
 * POSIX pthread conditional variables.
 */

/**
 * @brief Conditional variable type.
 */
typedef struct
{
#ifndef SYSTEMUTIL_SYNC_TRUSTED_CLIENT
    uint32_t magic;         /** <!@brief used to detect non initialised structure usage (or possible memory corruption) */
#endif
    pthread_cond_t cond;    /** <!@brief the real condvar being passed to the posix functions */
}  SYSTEMUTIL_SYNC_Cond_t;

/**
 * @brief Initialise a condition variable object.
 *
 * @param[in] cond  Condition variable to initialise.
 * @param[in] shared If shared is false, then the semaphore is shared between the
 *            threads of a process, and should be located at some address that is
 *            visible to all threads (e.g., a global variable, or a variable
 *            allocated dynamically on the heap).
 *            If shared is true, then the semaphore is shared between
 *            processes, and should be located in a region of shared memory.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_ALREADY_DONE if detected that the semaphore was already initialised.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER cond parameter is a null pointer.
 */
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondInit(SYSTEMUTIL_SYNC_Cond_t* cond, bool shared);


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
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondDestroy(SYSTEMUTIL_SYNC_Cond_t* cond);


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
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondSignal(SYSTEMUTIL_SYNC_Cond_t* cond);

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
extern SYSTEM_STATUS SYSTEMUTIL_SYNC_CondBroadcast(SYSTEMUTIL_SYNC_Cond_t* cond);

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
                                              SYSTEMUTIL_THR_Mutex_t* mutex);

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
                                                   const SYSTEMUTIL_SYNC_timespec* abs_timeout);

#ifdef __cplusplus
}
#endif

#endif /* __SYSTEMUTIL_SYNC_H_ */

