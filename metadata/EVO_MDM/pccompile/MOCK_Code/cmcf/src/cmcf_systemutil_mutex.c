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
#include "stdbool.h"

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
                        SYSTEMUTIL_THR_Mutex_t* pmutex,
                        SYSTEMUTIL_THR_MutexAttr_t* attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
    SYSTEM_STATUS  return_status = SYSTEMUTIL_STATUS_NULL_POINTER;
    (void) attr;                /* resolve MISRA rule 16.7 */
    (void) ctx;                 /* resolve MISRA rule 16.7 */

    if( NULL != pmutex )
    {
        pmutex->os_event = (uint32_t)OSSemCreate(1);
        pmutex->task_id = INVALID_TASK;
        pmutex->locked_count = 0U;
        return_status = SYSTEMUTIL_STATUS_OK;
        //printf("SYSTEMUTIL_THR_MutexInit() pmutex: %p task_id: %d locked_count: %d pmutex->os_event: %ld\n", pmutex, pmutex->task_id, pmutex->locked_count, pmutex->os_event);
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
    SYSTEM_STATUS    return_status = SYSTEMUTIL_STATUS_FAILED;
    uint8_t          sem_error;
    uint8_t          task_id;

    if( NULL != MutexInfo )
    {
        /* This is if the task is already entered once, just increment the count */
        task_id = OSGetTaskID();
        //printf("SYSTEMUTIL_THR_MutexLock() task_id: %d MutexInfo->task_id: %d MutexInfo->os_event: %ld\n", task_id, MutexInfo->task_id, MutexInfo->os_event);

        if( MutexInfo->task_id == task_id )
        {
            MutexInfo->locked_count++;
            return_status = SYSTEMUTIL_STATUS_OK;
        }
        /*This is expected to execute only when the task is newly entered
                         for mutex lock*/
        else /* MutexInfo->task_id == INVALID_TASK */
        {
            OSSemPend((OS_EVENT *)MutexInfo->os_event, 0, &sem_error);
            if(OS_NO_ERR == sem_error)
            {
                MutexInfo->locked_count++;
                MutexInfo->task_id = task_id;
                return_status = SYSTEMUTIL_STATUS_OK;
            }

        }
        //printf("SYSTEMUTIL_THR_MutexLock() MutexInfo: %p task_id: %d locked_count: %d\n", MutexInfo, MutexInfo->task_id, MutexInfo->locked_count);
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
    SYSTEM_STATUS  return_status = SYSTEMUTIL_STATUS_FAILED;
    uint8_t        task_id;

    if( NULL != MutexInfo )
    {
        task_id = OSGetTaskID();
        //printf("SYSTEMUTIL_THR_MutexUnlock() task_id: %d MutexInfo->os_event: %ld\n", task_id, MutexInfo->os_event);

        if (task_id == MutexInfo->task_id)
        {
            if( 0 != MutexInfo->locked_count)
            {
                MutexInfo->locked_count--;
                /* Post only if locked count is zero */
                if(0 == MutexInfo->locked_count)
                {
                    MutexInfo->task_id = INVALID_TASK;
                    OSSemPost((OS_EVENT *)MutexInfo->os_event);
                    return_status = SYSTEMUTIL_STATUS_OK ;
                }
                else
                {
                    return_status = SYSTEMUTIL_STATUS_OK ;
                }
            }
        }
        //printf("SYSTEMUTIL_THR_MutexUnlock() MutexInfo: %p task_id: %d locked_count: %d\n", MutexInfo, MutexInfo->task_id, MutexInfo->locked_count);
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
    (void)MutexInfo;
    return (SYSTEMUTIL_STATUS_OK);
}


