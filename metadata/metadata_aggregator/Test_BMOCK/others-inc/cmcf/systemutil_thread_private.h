#ifndef _SYSTEMUTIL_THREAD_PRIVATE_H_
#define _SYSTEMUTIL_THREAD_PRIVATE_H_
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#ifdef CDI
#include <pthread.h>
#endif

#include "systemutil_ctx.h"

/*lint +e129 +e745 +e578 +e10 +e101 +e132 */
/** \defgroup SYSTEMUTIL_THREAD_PRIV SYSTEMUTIL_THREAD_PRIV

  */
#ifdef __cplusplus
extern "C" {
#endif
/** \addtogroup SYSTEMUTIL_THREAD_PRIV
  * \{
  */
/*!< \brief TaskId Invalid */
#define INVALID_TASK          (0xff)
/*!< \brief section name to be present in config file */
#define CFG_SECTION_NAME        "SYSTEMUTIL_THREAD"

#define SYSTEMUTIL_THR_STATE_JOINABLE_VALUE         (0x12001200U)
#define SYSTEMUTIL_THR_STATE_DETACHED_VALUE         (0x13001300U)

#ifdef CDI
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE      {0, 0 ,0, PTHREAD_MUTEX_INITIALIZER}
/* ULIVE01459512-STBS: Observing a crash in STBS platform. */
#define SYSTEMUTIL_THR_COND_INITIALIZER_VALUE       {0, PTHREAD_COND_INITIALIZER}
#define SYSTEMUTIL_THR_INITIALIZER_VALUE            {0, 0, NULL, 0}

#define SYSTEMUTIL_THR_PROCESS_SHARED_VALUE         (uint32_t)PTHREAD_PROCESS_SHARED
#define SYSTEMUTIL_THR_PROCESS_PRIVATE_VALUE        (uint32_t)PTHREAD_PROCESS_PRIVATE

#else
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE      {0, 0 ,0}
#define SYSTEMUTIL_THR_COND_INITIALIZER_VALUE       {0, 0}
#define SYSTEMUTIL_THR_INITIALIZER_VALUE            {0, 0, NULL}
#endif

#define SYSTEMUTIL_COND_INITIALIZED                 (0x0b57ac1eU)
#define SYSTEMUTIL_MUTEX_INITIALIZED                (0xdecea5edU)

/*!< \brief Mutex attribute type*/
#ifdef CDI
typedef pthread_mutexattr_t __SYSTEMUTIL_THR_MutexAttr_t;
#else
typedef uint32_t  __SYSTEMUTIL_THR_MutexAttr_t;
#endif

#define SYSTEMUTIL_THR_MUTEX_ATTR_OPAQUE_TYPE __SYSTEMUTIL_THR_MutexAttr_t

/**
 * \brief Mutex Information.
 *
 */
typedef struct __SYSTEMUTIL_THR_Mutexinfo_t
{
    uint32_t   os_event;          /*!< \brief Pointer to Event control structure */
    uint8_t    task_id;           /*!< \brief Thread Id which locked the mutex */
    uint16_t   locked_count;      /*!< \brief To support recursive mutex */

#ifdef CDI
    pthread_mutex_t mutex;
#endif
}SYSTEMUTIL_THR_Mutexinfo;

#define SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE SYSTEMUTIL_THR_Mutexinfo


/**
 * Thread structure
 */
typedef struct __SYSTEMUTIL_THR_Thread
{
    uint32_t prio;                     /*!< \brief priority range [0;255] */
    uint32_t stacksize;                /*!< \brief stack size range [2K;Maximum of ULONG] */
    uint32_t *stackbase;               /*!< \brief stack base Value allocated in heap,
                                            not the real beginning of the stack */
#ifdef CDI
    pthread_t oThreadId;
#endif
}__SYSTEMUTIL_THR_Thread_t;

#define SYSTEMUTIL_THR_THREAD_OPAQUE_TYPE __SYSTEMUTIL_THR_Thread_t

/** \}
   */
typedef struct __SYSTEMUTIL_THR_cond
{
#ifndef SYSTEMUTIL_THR_TRUSTED_CLIENT /* no magic */
    uint32_t magic;
#endif
#ifdef CDI
    pthread_cond_t cond;
#else
    /*pthread_cond_t*/uint32_t cond; /* pthread_cond_t can't be implemeted in evolution
                                      * so it is replaced with uint32_t for porting purposefully
                                      */
#endif
} __SYSTEMUTIL_THR_cond_t;

#define SYSTEMUTIL_THR_COND_OPAQUE_TYPE __SYSTEMUTIL_THR_cond_t

/**
 * Condition attributes type
 */
/* pthread_condattr_t can't be implemeted in evolution
 * so it is replaced with uint32_t for porting purposefully
 */
#ifdef CDI
#define SYSTEMUTIL_THR_COND_ATTR_OPAQUE_TYPE pthread_condattr_t
#else
#define SYSTEMUTIL_THR_COND_ATTR_OPAQUE_TYPE uint32_t
#endif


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
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexLockD(SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE * pmutex, char *filename,
                                          int32_t line, char *mutexname);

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
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexTrylockD(SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE * pmutex, char *filename,
                                             int32_t line, char *mutexname);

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
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexUnlockD(SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE * pmutex, char *filename,
                                            int32_t line, char *mutexname);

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
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexInitD(SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE * pmutex,
                                          SYSTEMUTIL_THR_MUTEX_ATTR_OPAQUE_TYPE * attr,
                                          SYSTEMUTIL_CTX_Context ctx, char *filename, int32_t line,
                                          char *mutexname);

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
SYSTEM_STATUS __SYSTEMUTIL_THR_MutexDestroyD(SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE * pmutex, char *filename,
                                             int32_t line, char *mutexname);

#ifdef __cplusplus
};
#endif
#endif         /* _SYSTEMUTIL_THR_PTHREAD_H_ */

