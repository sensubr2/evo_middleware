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
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include "stdbool.h"
/*lint -e652 -e10 -e49 -e101 -e601 -e19 -e129 -e132 */
#include <pthread.h>
/*lint +e652 +e10 +e49 +e101 +e601 +e19 +e129 +e132 */

/* Intramodule includes */
#include "ucos.h"
#include "ucos_ii.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_thread.h"

#define MTX_MSG_ERR 0U
#define MTX_MSG_OK  1U

/* Prototype of functions for debug traces */
static void SYSTEMUTIL_THR_P_print_mutex_msg(uint32_t type, const char *msg,
    const char *filename, int32_t line, const char *mutex);

#if ((defined DEBUG) || (defined RELEASE_DBG))

/* If specified, display full debug information */
#ifdef SYSTEMUTIL_MUTEX_DEBUG

/* In debug mode, always display error */
#define SYSTEMUTIL_THR_MUTEX_PRINT_ERROR(msg,file,line,mutex) \
    SYSTEMUTIL_THR_P_print_mutex_msg(MTX_MSG_ERR,msg,file,line,mutex);

#define SYSTEMUTIL_THR_MUTEX_PRINT_OK(msg,file,line,mutex) \
    SYSTEMUTIL_THR_P_print_mutex_msg(MTX_MSG_OK,msg,file,line,mutex);

#else          /* SYSTEMUTIL_MUTEX_DEBUG */

#define SYSTEMUTIL_THR_MUTEX_PRINT_ERROR(msg,file,line,mutex)
#define SYSTEMUTIL_THR_MUTEX_PRINT_OK(msg,file,line,mutex)

#endif         /* SYSTEMUTIL_MUTEX_DEBUG */

#else          /* (DEBUG || RELEASE) we're in release mode, no traces at all */

#define SYSTEMUTIL_THR_MUTEX_PRINT_ERROR(msg,file,line,mutex)
#define SYSTEMUTIL_THR_MUTEX_PRINT_OK(msg,file,line,mutex)

#endif         /* DEBUG || RELEASE_DBG */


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


/******************************************************************************
 * @brief       Initialize the mutex attributes object
 *
 * @param[in]   pmutex_attr   a mutex attributes  object
 *
 * @retval      SYSTEMUTIL_STATUS_OK : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED Insufficient memory exists to initialize the mutex attributes object.
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexAttrInit(SYSTEMUTIL_THR_MutexAttr_t * pmutex_attr)
{
    SYSTEM_STATUS retVal= SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pmutex_attr)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexAttrInit(pmutex_attr))
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/******************************************************************************
 * @brief       Destroy the mutex attributes object
 *
 * @param[in]   pmutex_attr   a mutex attributes object
 *
 * @retval      SYSTEMUTIL_STATUS_OK : Operation completed successfully
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 *              SYSTEMUTIL_STATUS_FAILED any other error
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexAttrDestroy(SYSTEMUTIL_THR_MutexAttr_t * pmutex_attr)
{
    SYSTEM_STATUS retVal= SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pmutex_attr)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexAttrDestroy(pmutex_attr))
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/******************************************************************************
 * @brief          Set the process-shared attribute
 *
 * @param[in/out]  pmutex_attr   a mutex  attributes  object
 * @param[in]      pshared       value of the process-shared attribute
 *
 * @retval         SYSTEMUTIL_STATUS_OK : Operation completed successfully
 *                 SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 *                 SYSTEMUTIL_STATUS_FAILED any other error
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexAttrSetPShared(SYSTEMUTIL_THR_MutexAttr_t * pmutex_attr, uint32_t pshared)
{
    SYSTEM_STATUS retVal= SYSTEMUTIL_STATUS_FAILED;

    if (NULL == pmutex_attr)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexAttrSetPShared(pmutex_attr , (int)pshared))
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/******************************************************************************/
/**
 * @brief          Get the system pthread_mutex_t mutex address
 *
 * @param[in]      pmutex_attr   a mutex  attributes  object
 * @param[in/out]  mutex         a mutex thread object pointer
 *
 * @retval         SYSTEMUTIL_STATUS_OK : Operation completed successfully
 *                 SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexGetInternal(SYSTEMUTIL_THR_Mutex_t* pmutex, pthread_mutex_t** mutex)
{
    if ((NULL == pmutex) || (NULL == mutex))
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    *mutex  = &(pmutex->mutex);
    return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************/
/**
 * @brief       The  mutex  object referenced by mutex shall be locked by
 *              this function in debug mode
 *
 * @param[in]   mutex       a mutex thread object pointer
 * @param[in]   filename    debug file name
 * @param[in]   line        line number in the file
 * @param[in]   mutexname   name of mutex
 *
 * @retval      SYSTEMUTIL_STATUS_OK : Operation completed successfully
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 *              SYSTEMUTIL_STATUS_FAILED any other error
******************************************************************************/
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexLockD(SYSTEMUTIL_THR_Mutex_t * pmutex, char *filename,
                                        int32_t line, char *mutexname)
{
    (void) filename;            /* resolve MISRA rule 16.7 */
    (void) mutexname;           /* resolve MISRA rule 16.7 */

    if (NULL == pmutex || NULL == filename || NULL == mutexname)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexLock(&pmutex->mutex))
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_OK("mutex locked", filename, line, mutexname);
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_ERROR("error while locking mutex", filename, line,
            mutexname);
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

/******************************************************************************
 * @brief       This function shall be equivalent to pthread_mutex_lock(), except
 *              that if the mutex object referenced by mutex is currently locked
 *              (by any thread, including current thread), the call shall return
 *              immediately.
 *
 * @param[in]   mutex       a mutex thread object pointer
 * @param[in]   filename    debug file name
 * @param[in]   line        line number in the file
 * @param[in]   mutexname   name of mutex
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexTrylockD(SYSTEMUTIL_THR_Mutex_t * pmutex, char *filename,
                                             int32_t line, char *mutexname)
{
    (void) filename;            /* resolve MISRA rule 16.7 */
    (void) mutexname;           /* resolve MISRA rule 16.7 */

    if (NULL == pmutex || NULL == filename || NULL == mutexname)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexTryLock(&pmutex->mutex))
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_OK("mutex locked", filename, line, mutexname);
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_ERROR("error while locking mutex", filename,
            line, mutexname);
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

/******************************************************************************
 * @brief       This function shall release the mutex object referenced by mutex in debug mode
 *
 * @param[in]   mutex       a mutex thread object pointer
 * @param[in]   filename    debug file name
 * @param[in]   line        line number in the file
 * @param[in]   mutexname   name of mutex
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexUnlockD(SYSTEMUTIL_THR_Mutex_t * pmutex, char *filename,
                                            int32_t line, char *mutexname)
{
    (void) filename;            /* resolve MISRA rule 16.7 */
    (void) mutexname;           /* resolve MISRA rule 16.7 */

    if (NULL == pmutex || NULL == filename || NULL == mutexname)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexUnlock(&pmutex->mutex))
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_OK("mutex unlocked", filename, line, mutexname);
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_ERROR("error while unlocking mutex", filename,
            line, mutexname);
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

/******************************************************************************
 * @brief       This function shall initialize the mutex referenced by mutex
 *              with attributes specified by attr in debug mode
 *
 * @param[in]   pmutex      Pointer to the Mutex object
 * @param[in]   attr        Pointer to the Mutex Attribute
 * @param[in]   ctx         Systemutil Context variable
 * @param[in]   filename    Debug file name
 * @param[in]   line        Line number in the file
 * @param[in]   mutexname   Name of mutex
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/

SYSTEM_STATUS __SYSTEMUTIL_THR_MutexInitD(SYSTEMUTIL_THR_Mutex_t * pmutex,
                                          SYSTEMUTIL_THR_MutexAttr_t * attr,
                                          SYSTEMUTIL_CTX_Context ctx, char *filename, int32_t line,
                                          char *mutexname)
{
    (void) filename;            /* resolve MISRA rule 16.7 */
    (void) mutexname;           /* resolve MISRA rule 16.7 */
    (void) attr;                /* resolve MISRA rule 16.7 */

    if (NULL == pmutex || NULL == filename || NULL == mutexname)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexInit(&pmutex->mutex, attr))
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_OK("mutex initialized", filename, line, mutexname);
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_ERROR("error while initializing mutex", filename,
            line, mutexname);
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

/******************************************************************************
 * @brief       This function shall destroy the mutex object referenced by mutex;
 *              the mutex object becomes, in effect, uninitialized in debug mode
 *
 * @param[in]   pmutex      Pointer to the Mutex object
 * @param[in]   filename    Debug file name
 * @param[in]   line        Line number in the file
 * @param[in]   mutexname   Name of mutex
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/

SYSTEM_STATUS __SYSTEMUTIL_THR_MutexDestroyD(SYSTEMUTIL_THR_Mutex_t *pmutex, char *filename,
                                             int32_t line, char *mutexname)
{
    (void) filename;            /* resolve MISRA rule 16.7 */
    (void) mutexname;           /* resolve MISRA rule 16.7 */

    if (NULL == pmutex || NULL == filename || NULL == mutexname)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (OS_NO_ERR == OSMutexDestroy(&pmutex->mutex))
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_OK("mutex destroyed", filename, line, mutexname);
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        SYSTEMUTIL_THR_MUTEX_PRINT_ERROR("error while destroying mutex", filename,
            line, mutexname);
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

/******************************************************************************
 * @brief       This function shall display info or erroe msgs in debug mode
 *
 * @param[in]   type        Info or Error msg
 * @param[in]   msg         Displayed msg
 * @param[in]   filename    Debug file name
 * @param[in]   line        Line number in the file
 * @param[in]   mutex       Name of mutex
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
static void SYSTEMUTIL_THR_P_print_mutex_msg(uint32_t type, const char *msg, const char *filename,
                                        int32_t line, const char *mutex)
{
    char    tmp[256];

    (void) snprintf(tmp, 255U, "%s @ %d %s (mutex = %s)", filename, line, msg, mutex);

    if (MTX_MSG_OK == type)
    {
        /* Information message (locked / unlocked) */
        printf("SYSTEMUTIL_MUTEX: Success : %s\n", tmp);
    }
    else
    {
        /* Error message */
        printf("SYSTEMUTIL_MUTEX: Error Msg : %s\n", tmp);
    }
}


