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
#include "stdbool.h"
#ifdef ENABLE_CD_SUPPORT
/*lint -e652 -e10 -e49 -e101 -e601 -e19 -e129 -e132 */
#include <pthread.h>
/*lint +e652 +e10 +e49 +e101 +e601 +e19 +e129 +e132 */
#endif

/* Intramodule includes */
#include "ucos.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_thread.h"

#ifndef ENABLE_CD_SUPPORT

#ifndef CMCF_MUTEX_FREE_LIST_SIZE
#define CMCF_MUTEX_FREE_LIST_SIZE (100)
#endif /*CMCF_MUTEX_FREE_LIST_SIZE*/

static uint32_t f_mutex_free_list[CMCF_MUTEX_FREE_LIST_SIZE];
static uint16_t f_free_list_top = 0;
static uint16_t f_mutex_counter = 0;
static OS_EVENT* f_free_list_sem = NULL;
void MUTEX_FreeList_Statitics(void);

#define FREE_LIST_PRINT(_XY_) /* printf _XY_; printf("\n"); */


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
    static bool  free_list_initialised = false;
    uint8_t  sem_error = 0;
    bool    found_in_free_list = false;

    (void) attr;                /* resolve MISRA rule 16.7 */
    (void) ctx;                 /* resolve MISRA rule 16.7 */

    /* Added for free mutex pool handling */
    if(!free_list_initialised)
    {
        f_free_list_sem = OSSemCreate(1);
        if(NULL == f_free_list_sem)
        {
            FREE_LIST_PRINT(("SYSTEMUTIL_THR_MutexInit::f_free_list_sem failed[%p]\n"\
                , f_free_list_sem));
        }
        free_list_initialised = true;
    }

    OSSemPend(f_free_list_sem, 0, &sem_error);
    if((NULL != pmutex) && (f_mutex_counter < CMCF_MUTEX_FREE_LIST_SIZE))
    {
        pmutex->os_event = 0;

        /* Search first in free list, if not found then create from OS */
        if((f_free_list_top != 0)
            && (f_free_list_top < CMCF_MUTEX_FREE_LIST_SIZE))
        {
            f_free_list_top--;
            pmutex->os_event = f_mutex_free_list[f_free_list_top];
            f_mutex_free_list[f_free_list_top] = 0;
            found_in_free_list = true;
            FREE_LIST_PRINT(("MutexInit Request Passed to FreeList os_event[0x%X]\n"\
                                , pmutex->os_event));
        }
        if(found_in_free_list == false)
    {
        pmutex->os_event = (uint32_t)OSSemCreate(1);
            FREE_LIST_PRINT(("MutexInit Request Passed to UCOS os_event[0x%X]\n"\
                                , pmutex->os_event));
        }
        if(pmutex->os_event != 0)
        {
            f_mutex_counter++;
        pmutex->task_id = INVALID_TASK;
        pmutex->locked_count = 0U;
        return_status = SYSTEMUTIL_STATUS_OK;
    }

    }
    OSSemPost(f_free_list_sem);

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
        /*This is if the task is already entered once, just increment
                          the count*/
        task_id = OSGetTaskID();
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
    }
    else
    {
        return_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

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
    }
    else
    {
        return_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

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
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;
    uint8_t  sem_error = 0;

    if(NULL != MutexInfo)
    {
        OSSemPend(f_free_list_sem, 0, &sem_error);
        if((MutexInfo->os_event != 0)
            && (f_free_list_top < CMCF_MUTEX_FREE_LIST_SIZE))
        {
            f_mutex_free_list[f_free_list_top] = MutexInfo->os_event;
            f_free_list_top++;
            status = SYSTEMUTIL_STATUS_OK;
            f_mutex_counter--;

            FREE_LIST_PRINT(("SYSTEMUTIL_THR_MutexDestroy Pushed to FreeList\n"));
        }
        OSSemPost(f_free_list_sem);

    }
    return (status);
}

void MUTEX_FreeList_Statitics(void)
{
    uint16_t free_list_ptr = 0;

    FREE_LIST_PRINT(("f_free_list_top[%u]\n", f_free_list_top));
    FREE_LIST_PRINT(("f_mutex_counter[%u]\n", f_mutex_counter));
    FREE_LIST_PRINT(("f_free_list_sem[%p]\n", f_free_list_sem));

    for(; free_list_ptr < CMCF_MUTEX_FREE_LIST_SIZE; free_list_ptr++)
    {
        FREE_LIST_PRINT(("free_list[%u] = 0x%X\n",
            free_list_ptr, f_mutex_free_list[free_list_ptr]));
    }
}

#else   /* POSIX PThread API Implementation */

/******************************************************************************
 * @brief       This function shall initialize the mutex referenced by mutex 
 *              with attributes specified by attr.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *              SYSTEMUTIL_THR_MutexAttr_t*   : Pointer to the Mutex Attribute  
 *              SYSTEMUTIL_CTX_Context        : Systemutil Context variable
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL 
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit ( SYSTEMUTIL_THR_Mutex_t* pmutex,
                                         SYSTEMUTIL_THR_MutexAttr_t* pmutex_attr,
                                         SYSTEMUTIL_CTX_Context ctx )
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED; 

    (void) ctx;                 /* To resolve PCLint warnings */
    
    if (NULL == pmutex)
    {
       return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexInit(&pmutex->mutex, pmutex_attr))      
    {          
        retVal = SYSTEMUTIL_STATUS_OK;      
    }        

    return retVal;
}


/******************************************************************************
 * @brief       This function shall destroy the mutex object referenced by mutex; 
 *              the mutex object becomes, in effect, uninitialized.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *                          
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL 
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexDestroy( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED; 

    if (NULL == pmutex)
    {
       return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexDestroy(&pmutex->mutex))      
    {          
        retVal = SYSTEMUTIL_STATUS_OK;      
    }        

    return retVal;
}


/******************************************************************************
 * @brief       The  mutex  object referenced by mutex shall be locked by this function.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *                          
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL 
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock ( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED; 

    if (NULL == pmutex)
    {
       return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexLock(&pmutex->mutex))      
    {          
        retVal = SYSTEMUTIL_STATUS_OK;      
    }        

    return retVal;
}


/******************************************************************************
 * @brief       This function shall release the mutex object referenced by mutex.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *                          
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL 
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock ( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED; 

    if (NULL == pmutex)
    {
       return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexUnlock(&pmutex->mutex))      
    {          
        retVal = SYSTEMUTIL_STATUS_OK;      
    }        

    return retVal;
}


/******************************************************************************
 * @brief       This function shall be equivalent to pthread_mutex_lock(), except 
 *              that if the mutex object referenced by mutex is currently locked 
 *              (by any thread, including current thread), the call shall return 
 *              immediately. 
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *                          
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL 
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexTrylock( SYSTEMUTIL_THR_Mutex_t * pmutex )
{
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED; 

    if (NULL == pmutex)
    {
       return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexTryLock(&pmutex->mutex))      
    {          
        retVal = SYSTEMUTIL_STATUS_OK;      
    }
    
    return retVal ;
}

#endif
