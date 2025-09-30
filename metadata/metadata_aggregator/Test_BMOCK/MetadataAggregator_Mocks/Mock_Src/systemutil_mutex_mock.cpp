/*
@Author :- Srinivasa raghavan
@ Orginally written for cmcf_mutex.
@ added bmock support
*/

#include "stdafx.h"
/* ANSI includes */
#include <string.h>
#include <stdint.h>
#include "stdbool.h"
/*lint -e652 -e10 -e49 -e101 -e601 -e19 -e129 -e132 */
#include <pthread.h>
/*lint +e652 +e10 +e49 +e101 +e601 +e19 +e129 +e132 */

/* Intramodule includes */

#include "ucos.h"

extern "C" {
#include "ucos_ii.h"
};

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_thread.h"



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

