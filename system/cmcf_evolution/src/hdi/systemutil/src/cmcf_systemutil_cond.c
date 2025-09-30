/**
 * @file        systemutil_thread.c
 *
 * @verbatim
 *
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
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief   wrapper API for condition variables...(specific to hdi)
 */


/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
/*lint -e652 -e10 -e49 -e101 -e601 -e19 -e129 -e132 */
#include <pthread.h>
/*lint +e652 +e10 +e49 +e101 +e601 +e19 +e129 +e132 */
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <semaphore.h>
#include <unistd.h>

#include "systemutil_thread.h"


/*
*Below defines are done purposefully taken in consideration that
*presently condition module is not needed in evolution
*/

#define pthread_cond_destroy(X__) 0
#define pthread_cond_timedwait(X__,Y__,Z__) 0
#define pthread_cond_wait(X__,Y__) 0
#define pthread_cond_broadcast(X__) 0
#define pthread_cond_signal(X__) 0
#define pthread_cond_init(X__,Y__) 0
#define SYSTEMUTIL_THR_TRUSTED_CLIENT

/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/**
 * @brief Initialize a condition variable.
 */
SYSTEM_STATUS SYSTEMUTIL_THR_CondInit(SYSTEMUTIL_THR_Cond_t * pcond,
                                      SYSTEMUTIL_THR_CondAttr_t * pcond_attr)
{

    (void) pcond_attr;                /* resolve MISRA rule 16.7 */
#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
    if (NULL == pcond)
        return SYSTEMUTIL_STATUS_NULL_POINTER;
#endif

    if (0 == pthread_cond_init(&pcond->cond, pcond_attr))
    {
#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
        pcond->magic = SYSTEMUTIL_COND_INITIALIZED;
#endif
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

/**
 * @brief Unblock at least one of the threads that are blocked on the specified condition.
 */
SYSTEM_STATUS SYSTEMUTIL_THR_CondSignal(SYSTEMUTIL_THR_Cond_t * pcond)
{

#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
    if (NULL == pcond)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (SYSTEMUTIL_COND_INITIALIZED != pcond->magic)
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif

    switch (pthread_cond_signal(&pcond->cond))
    {
            case 0:
                return SYSTEMUTIL_STATUS_OK;

            default:
                /* according to POSIX only EINVAL is possible */
                return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

/**
 * @brief Unblock all threads that are blocked on the specified condition.
 */
SYSTEM_STATUS SYSTEMUTIL_THR_CondBroadcast(SYSTEMUTIL_THR_Cond_t * pcond)
{

 #ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
    if (NULL == pcond)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (SYSTEMUTIL_COND_INITIALIZED != pcond->magic)
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif

    switch (pthread_cond_broadcast(&pcond->cond))
    {
            case 0:
                return SYSTEMUTIL_STATUS_OK;

            default:
                /* according to POSIX only EINVAL is possible */
                return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

/**
 * @brief Block on a condition variable and release pmutex.
 */
SYSTEM_STATUS SYSTEMUTIL_THR_CondWait(SYSTEMUTIL_THR_Cond_t * pcond,
                                      SYSTEMUTIL_THR_Mutex_t * pmutex)
{

#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
    if ((NULL == pcond) || (NULL == pmutex))
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if ((SYSTEMUTIL_COND_INITIALIZED != pcond->magic) ||
        (SYSTEMUTIL_MUTEX_INITIALIZED != pmutex->magic))
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif

    switch (pthread_cond_wait(&pcond->cond, &pmutex->mutex))
    {
            case 0:
                return SYSTEMUTIL_STATUS_OK;

            default:
                return SYSTEMUTIL_STATUS_FAILED;
    }
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

/**
 * @brief Destroy the specified condition.
 */
SYSTEM_STATUS SYSTEMUTIL_THR_CondDestroy(SYSTEMUTIL_THR_Cond_t * pcond)
{

#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
    if (NULL == pcond)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (SYSTEMUTIL_COND_INITIALIZED != pcond->magic)
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
#endif

    switch (pthread_cond_destroy(&pcond->cond))
    {
            case 0:
#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT
                pcond->magic = 0;
#endif
                return SYSTEMUTIL_STATUS_OK;

            case EINVAL:
                return SYSTEMUTIL_STATUS_INVALID_PARAMETER;

            default:
                return SYSTEMUTIL_STATUS_FAILED;
    }
}

