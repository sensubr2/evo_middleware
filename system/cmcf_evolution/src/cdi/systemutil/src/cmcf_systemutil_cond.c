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
 * @brief   wrapper api for condition variables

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
#include "ucos.h"
#include "ucos_ii.h"


/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/******************************************************************************
 * @brief       This function shall initialize the condition variable referenced
 *              by cond with attributes referenced by attr.
 *
 * @param[in]   SYSTEMUTIL_THR_Cond_t *     : Pointer to conditional variable
 * @param[in]   SYSTEMUTIL_THR_CondAttr_t * : Pointer to conditional attr variable
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Conditional variable initialized successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to initialize conditional variable
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondInit(SYSTEMUTIL_THR_Cond_t * pcond,
                                    SYSTEMUTIL_THR_CondAttr_t * pcond_attr)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pcond)
    {
      return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSCondInit(&pcond->cond, pcond_attr))
    {
      retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/******************************************************************************
 * @brief       This function shall unblock at least one of the threads that are
 *              blocked on the  specified  condition variable cond.
 *              (if any threads are blocked on cond)
 *
 * @param[in]   SYSTEMUTIL_THR_Cond_t *     : Pointer to conditional variable
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondSignal(SYSTEMUTIL_THR_Cond_t * pcond)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_OK;

    if (NULL == pcond)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if(OS_NO_ERR != OSCondSignal(&pcond->cond))
    {
        retVal = SYSTEMUTIL_STATUS_FAILED;
    }

    return retVal;
}


/******************************************************************************
 * @brief       This function shall unblock all threads currently blocked on
 *              the specified condition variable cond.
 *
 * @param[in]   SYSTEMUTIL_THR_Cond_t *     : Pointer to conditional variable
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondBroadcast(SYSTEMUTIL_THR_Cond_t * pcond)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_OK;

    if (NULL == pcond)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if(OS_NO_ERR != OSCondBroadcast(&pcond->cond))
    {
        retVal = SYSTEMUTIL_STATUS_FAILED;
    }

    return retVal;
}


/******************************************************************************
 * @brief       This function shall block on a condition variable. This should be
 *              called with mutex locked by the calling thread. Else, results in
 *              undefined behavior.
 *
 * @param[in]   SYSTEMUTIL_THR_Cond_t *     : Pointer to conditional variable
 *              SYSTEMUTIL_THR_Mutex_t *    : Pointer to mutex created by the caller
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondWait(SYSTEMUTIL_THR_Cond_t * pcond,
                                    SYSTEMUTIL_THR_Mutex_t * pmutex)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_OK;

    if ((NULL == pcond) || (NULL == pmutex))
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if(OS_NO_ERR != OSCondWait(&pcond->cond, &pmutex->mutex))
    {
        retVal = SYSTEMUTIL_STATUS_FAILED;
    }

    return retVal;
}

/******************************************************************************
 * @brief       This function blocks on the specified condition variable, which
 *              atomically releases the specified mutex and causes the calling
 *              thread to block on the condition variable. The blocked thread may
 *              be awakened by a call to pthread_cond_signal() or
 *              pthread_cond_broadcast(), or if the time specified by abstime is reached
 *
 *
 * @param[in]   SYSTEMUTIL_THR_Cond_t *     : Pointer to conditional variable
 *              SYSTEMUTIL_THR_Mutex_t *    : Pointer to mutex created by the caller
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 *              SYSTEMUTIL_STATUS_TIMEDOUT: Timeout event occurred before operation completion.
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondTimedWait(SYSTEMUTIL_THR_Cond_t * pcond,
                                         SYSTEMUTIL_THR_Mutex_t * pmutex,
                                         const struct timespec *abstime)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_OK;
    OS_STATUS osRetVal = OS_NO_ERR;

    if ((NULL == pcond) || (NULL == pmutex) || (NULL == abstime))
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    osRetVal = OSCondTimedWait(&pcond->cond, &pmutex->mutex, abstime);

    if(OS_TIMEOUT == osRetVal)
    {
        retVal = SYSTEMUTIL_STATUS_TIMEDOUT;
    }
    else if(OS_NO_ERR != osRetVal)
    {
         retVal = SYSTEMUTIL_STATUS_FAILED;
    }

    return retVal;
}

/******************************************************************************
 * @brief       This function shall destroy the given condition variable
 *              specified by cond; the object becomes, in effect, uninitialized.
 *
 * @param[in]   SYSTEMUTIL_THR_Cond_t * : Pointer to conditional variable
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondDestroy(SYSTEMUTIL_THR_Cond_t * pcond)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED;

    if(NULL == pcond)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if(OS_NO_ERR == OSCondDestroy(&pcond->cond))
    {
       retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}


/******************************************************************************
 * @brief       Initializes the condition variable attributes object
 *
 * @param[in]   pcond_attr    a condition  variable  attributes  object
 *
 * @retval      SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * @retval      SYSTEMUTIL_STATUS_FAILED Failed to perform the given operation
 * @retval      SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondAttrInit(SYSTEMUTIL_THR_CondAttr_t *pcond_attr)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pcond_attr)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSCondAttrInit(pcond_attr))
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/******************************************************************************
 * @brief       Destroy the condition variable attributes object
 *
 * @param[in]   pcond_attr    a condition  variable  attributes  object
 *
 * @retval      SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * @retval      SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * @retval      SYSTEMUTIL_STATUS_FAILED Failed to perform the given operation
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondAttrDestroy(SYSTEMUTIL_THR_CondAttr_t * pcond_attr)
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pcond_attr)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSCondAttrDestroy(pcond_attr))
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/******************************************************************************
 * @brief   Set the process-shared condition variable attributes
 *
 * @param[in/out]  pcond_attr    a condition  variable  attributes  object
 * @param[in]      pshared       value of the process-shared attribute
 *
 * @retval         SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * @retval         SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * @retval         SYSTEMUTIL_STATUS_FAILED Failed to perform the given operation
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_CondAttrSetPShared(SYSTEMUTIL_THR_CondAttr_t * pcond_attr, uint32_t pshared)
{
    SYSTEM_STATUS retVal= SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pcond_attr)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSCondAttrSetPShared(pcond_attr , pshared))
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}


