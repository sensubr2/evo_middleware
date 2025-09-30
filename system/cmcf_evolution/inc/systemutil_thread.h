#ifndef SYSTEMUTIL_THREAD_H_
#define SYSTEMUTIL_THREAD_H_

#include "systemutil_common.h"
#include "system_common.h"
#include "systemutil_thread_private.h"
#include "systemutil_ctx.h"

/**
  * @addtogroup SYSTEMUTIL
  * \{
  */


/** \defgroup SYSTEMUTIL_THREAD

  */

/** \addtogroup SYSTEMUTIL_THREAD
  * \{
  */

/**
 * \brief Thread creation parameter to indicate that the thread will be joinable
 */
#define SYSTEMUTIL_THR_STATE_JOINABLE  SYSTEMUTIL_THR_STATE_JOINABLE_VALUE

/**
 * \brief Thread creation parameter to indicate that the thread will be detached
 */
#define SYSTEMUTIL_THR_STATE_DETACHED  SYSTEMUTIL_THR_STATE_DETACHED_VALUE

/**
 * \brief Thread creation parameter to indicate that the thread will use the state by default
 */
#define SYSTEMUTIL_THR_STATE_DEFAULT   SYSTEMUTIL_THR_STATE_JOINABLE

/** \brief Minimum scheduling priority available */
#define SYSTEMUTIL_THR_PRIORITY_MIN         (0U)
/** \brief Maximum scheduling priority available. */
#define SYSTEMUTIL_THR_PRIORITY_MAX         (255U)
/** \brief Maximum thread name length. */
#define SYSTEMUTIL_THR_MAX_NAME_SIZE        (32U)
/** \brief Default stack size for threads. */
#define SYSTEMUTIL_THR_STACK_SIZE_DEFAULT   (2048U)

/** \brief Initializer value for SYSTEMUTIL_THR_Cond_t */
#define SYSTEMUTIL_THR_COND_INITIALIZER    SYSTEMUTIL_THR_COND_INITIALIZER_VALUE

/** \brief Initializer value for SYSTEMUTIL_THR_Mutex_t. */
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER   SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE

/**
 * @brief Initializer value for SYSTEMUTIL_THR_Thread_t
 */
#define SYSTEMUTIL_THR_INITIALIZER         SYSTEMUTIL_THR_INITIALIZER_VALUE

/**
 * @brief to permit a condition variable to be
 * operated upon by any thread that has access to the memory  where  the
 * condition variable  is allocated, even if the condition variable is
 * allocated in memory that is shared by multiple processes.
*/
#define SYSTEMUTIL_THR_PROCESS_SHARED SYSTEMUTIL_THR_PROCESS_SHARED_VALUE

/**
 * @brief  If the process-shared attribute is SYSTEMUTIL_THR_PROCESS_PRIVATE, the
 * condition variable shall only be operated upon by threads created
 *  within the same process as the thread that initialized the condition variable;
 *  if threads of differing  processes attempt to operate on such a condition
 *  variable, the behavior is undefined.
 */
#define SYSTEMUTIL_THR_PROCESS_PRIVATE SYSTEMUTIL_THR_PROCESS_PRIVATE_VALUE

/**
 * @brief Maximum length for a process name string
 */
#define SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN (32U)

/** \brief thread type */
typedef SYSTEMUTIL_THR_THREAD_OPAQUE_TYPE SYSTEMUTIL_THR_Thread_t;
/** \brief Mutex type */
typedef SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE SYSTEMUTIL_THR_Mutex_t;
/** \brief Mutex attribute type*/
typedef SYSTEMUTIL_THR_MUTEX_ATTR_OPAQUE_TYPE SYSTEMUTIL_THR_MutexAttr_t;
/** \brief Condition type.*/
typedef SYSTEMUTIL_THR_COND_OPAQUE_TYPE SYSTEMUTIL_THR_Cond_t;
/** \brief Condition attributes type. */
typedef SYSTEMUTIL_THR_COND_ATTR_OPAQUE_TYPE SYSTEMUTIL_THR_CondAttr_t;

/*===========================================================================*/
/**
 * \brief Initialize an object thread from a configuration file.
 * \param[in] thread            New thread object.
 * \param[in] filename          Name of the configuration file.
 * \param[in] thread_name       Name of the thread to be initialized.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid or incorrect configuration file.
 *
 * \code
 *
 * SYSTEMUTIL_CTX_Context gContext;
 * SYSTEMUTIL_THR_Thread_t my_thread;
 * const char * cfg_file  = "my_config_file.cfg";
 *
 * // The configuration file should have a section named [SYSTEMUTIL_THREAD]
 * // To set thread priority, the pattern is <thread_name>_PRIO=[0-255];
 * // To set stack size, the pattern is <thread_name>_STACKSIZE=4096;
 * // None of these entries are mandatory
 * //
 * // Example:
 * //
 * // [SYSTEMUTIL_THREAD]
 * // my_thread_name_PRIO=0;
 * // my_thread_name_STACKSIZE=32768;
 * // my_other_thread_PRIO=16;
 * //
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&my_thread,cfg_file,"my_thread_name"))
 * {
 *    //handle error
 * }
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&my_thread, "my_thread_name", my_thread_routine, NULL, gContext))
 * {
 *    //handle error
 * }
 *
 * \endcode
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                        SYSTEMUTIL_THR_Thread_t * thread,
                        const char *filename,
                        const char *thread_name );

/*===========================================================================*/
/**
 * \brief Set thread creation priority. Must be called _before_ creation.
 * \param[in]  thread         Initialized thread object.
 * \param[in]  priority         Value in the range [ 0 ; 255 ] included.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid priority.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetPriority(
                        SYSTEMUTIL_THR_Thread_t * thread,
                        uint32_t priority);


/*===========================================================================*/
/**
 * \brief Set thread creation stack. Must be called _before_ creation. This function has no effect if thread is detached.
 * \param[in]  thread           Initialized thread object.
 * \param[in]  stacksize        Stack size in bytes.
 * \param[in]  stackaddr        Stack address (lowest addressable byte). This address shall be aligned on 8 bytes.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetStack(
                            SYSTEMUTIL_THR_Thread_t * thread,
                            uint32_t stacksize,
                            void *stackaddr);

/*===========================================================================*/
/**
 * \brief Create a named thread with default parameters
 *       (detached state, stack & scheduling priority).
 * \param[out] thread           New thread object.
 * \param[in]  start_routine    Routine that will be executed after the thread creation.
 * \param[in]  arg              Argument passed to start_routine.
 * \param[in]  thread_name      Name of the thread.
 * \param[in]  ctx              System Util Context.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid context.
 * \retval #SYSTEMUTIL_STATUS_FAILED thread creation failed.
 *
 * The following code presents an example to create a simple thread :
 * \code
 * SYSTEMUTIL_THR_Thread_t my_thread = SYSTEMUTIL_THR_INITIALIZER;
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&my_thread, "CMPxyz_thread_listener", my_thread_routine, NULL, gContext))
 * {
 *    //handle error
 * }
 * \endcode
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_Create (
                        SYSTEMUTIL_THR_Thread_t * thread,
                        const char *thread_name,
                        void *(*start_routine) (void *arg),
                        void *arg,
                        SYSTEMUTIL_CTX_Context ctx );

/*===========================================================================*/
/**
 * \brief Set thread creation state. Must be called _before_ creation.
 * \param[in]  thread         Initialized thread object.
 * \param[in]  state          #SYSTEMUTIL_THR_STATE_JOINABLE or
 *                            #SYSTEMUTIL_THR_STATE_DETACHED.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER state is invalid.
 * \retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 * The following code presents an example to create a thread with detached state:
 * \code
 * SYSTEMUTIL_THR_Thread_t my_thread = SYSTEMUTIL_THR_INITIALIZER;
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&my_thread,
 *                                              SYSTEMUTIL_THR_STATE_DETACHED))
 * {
 *    //handle error
 * }
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&my_thread,
 *                                      "CMPX_thread_listener",
 *                                       my_thread_routine,
 *                                       NULL, gContext))
 * {
 *    //handle error
 * }
 * \endcode
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetDetachState(SYSTEMUTIL_THR_Thread_t * thread,
                                                       uint32_t state);

/*===========================================================================*/
/**
 * \brief Wait for thread termination
 *       (only when thread was created with SYSTEMUTIL_THR_STATE_JOINABLE).
 * \param[in]  thread           Thread object.
 * \param[out] thread_return    Value passed to SYSTEMUTIL_THR_Exit.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER thread is
 *         either not initialised or not started.
 * \retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_Join(SYSTEMUTIL_THR_Thread_t * thread,
                                             void **thread_return);

/*===========================================================================*/
/**
 * \brief Initialize a mutex object.
 * \param[in] pmutex Mutex object.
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
                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                        SYSTEMUTIL_THR_MutexAttr_t * attr,
                        SYSTEMUTIL_CTX_Context ctx );

/*===========================================================================*/
/**
 * \brief Lock a mutex object.
 * \param[in] pmutex Mutex object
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
                        SYSTEMUTIL_THR_Mutex_t * pmutex );

/*===========================================================================*/
/**
 * \brief Unlock a mutex object.
 * \param[in] pmutex Mutex object.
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
                        SYSTEMUTIL_THR_Mutex_t * pmutex );

#ifdef CDI
/*===========================================================================*/
/**
 * \brief       This function shall be equivalent to pthread_mutex_lock(), except
 *              that if the mutex object referenced by mutex is currently locked
 *              (by any thread, including current thread), the call shall return
 *              immediately.
 *
 * \param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *
 *
 * \retval      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 * \retval      SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 * \retval      SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexTrylock(
                        SYSTEMUTIL_THR_Mutex_t * pmutex );
#endif

/*===========================================================================*/
/**
 * \brief Destroy a mutex object.
 * \param[in] pmutex Mutex object.
 *
 * \retval #SYSTEMUTIL_STATUS_OK    mutex successfully destroyed.
 * \retval #SYSTEMUTIL_STATUS_FAILED    internal error.
 *
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexDestroy(
                        SYSTEMUTIL_THR_Mutex_t * pmutex );

/*===========================================================================*/
/**
* \brief Return an identifier corresponding to the calling process.
*
* \retval #uint32_t identifier of called process.
*/
/*===========================================================================*/
uint32_t SYSTEMUTIL_THR_GetTid(void);

/*===========================================================================*/
/**
 * @brief Init function.
 *
 * @warning It is not mandatory to call this function before any other function of the API.
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_Init(void);
/*===========================================================================*/
/**
 * @brief Term function.
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_Term(void);
/*===========================================================================*/
/**
 * @brief Initialize a condition variable.
 * @param[in]  cond         Condition variable.
 * @param[in]  cond_attr    Condition variable attributes.
 *
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_CondInit(SYSTEMUTIL_THR_Cond_t * cond,
                                                 SYSTEMUTIL_THR_CondAttr_t * cond_attr);
/*===========================================================================*/
/**
 * @brief Unblock at least one of the threads that are blocked on the specified condition.
 * @param[in]  cond         Condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_CondSignal(SYSTEMUTIL_THR_Cond_t * cond);
/*===========================================================================*/
/**
 * @brief Unblock all threads that are blocked on the specified condition.
 * @param[in]  cond         Condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_CondBroadcast(SYSTEMUTIL_THR_Cond_t * cond);
/*===========================================================================*/
/**
 * @brief Block on a condition variable and release mutex.
 * @param[in]  cond         Condition variable.
 * @param[in]  mutex        Mutex that will be locked after function returns.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid mutex or condition variable
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_CondWait(SYSTEMUTIL_THR_Cond_t * cond,
                                                SYSTEMUTIL_THR_Mutex_t * mutex);

#ifdef CDI
/*===========================================================================*/
/**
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
 * @retval      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 * @retval      SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 * @retval      SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * @retval      SYSTEMUTIL_STATUS_TIMEDOUT: Timeout event occurred before operation completion.
 */
/*===========================================================================*/
  extern SYSTEM_STATUS SYSTEMUTIL_THR_CondTimedWait(SYSTEMUTIL_THR_Cond_t * pcond,
                                                    SYSTEMUTIL_THR_Mutex_t * pmutex,
                                                    const struct timespec *abstime);
#endif

/*===========================================================================*/
/**
 * @brief Destroy the specified condition variable.
 * @param[in]  cond         Condition variable.
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid condition variable.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer
 *         (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 */
/*===========================================================================*/
extern SYSTEM_STATUS SYSTEMUTIL_THR_CondDestroy(SYSTEMUTIL_THR_Cond_t * cond);

#ifdef CDI
/*===========================================================================*/
/**
 * \brief Initialize a thread attributes object with default values
 *
 * \param[in] thread            thread object.
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER : Passed argument is NULL
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER : invalid param
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParam (SYSTEMUTIL_THR_Thread_t * thread );


/*===========================================================================*/
/**
 * \brief Set the thread stack size. Must be called _before_ creation.
 *
 * \param[in]  thread           Initialized thread object.
 * \param[in]  stacksize        Stack size in bytes.
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER : Passed argument is NULL
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER : invalid param
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetStackSize( SYSTEMUTIL_THR_Thread_t * thread,
                                           uint32_t stacksize);


/*===========================================================================*/
/*
 * \brief   This function returns self information of the calling thread.
 *          Note: Stack information is not maintained at SysUtil/UCOS-Wrapper.
 *          Hence default values will be returned.
 *
 * \param[in]   None
 *
 * \retval #SYSTEMUTIL_THR_Thread_t Calling thread's information/details
 */
/*============================================================================*/
SYSTEMUTIL_THR_Thread_t SYSTEMUTIL_THR_Self(void);


/*===========================================================================*/
/*
 * \brief   This Terminates the calling thread.
 *
 * \param[in] ret_val   Value that will be available to any successful SYSTEMUTIL_THR_Join().
 *
 */
/*============================================================================*/
void SYSTEMUTIL_THR_Exit(void * ret_val);


/*===========================================================================*/
/**
 * \brief   Initialize the mutex attributes object
 *
 * \param[in]  pmutex_attr   a mutex  attributes  object
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_FAILED Insufficient memory exists to initialize the mutex attributes object.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexAttrInit(SYSTEMUTIL_THR_MutexAttr_t * pmutex_attr);


/*===========================================================================*/
/**
 * \brief   Destroy the mutex attributes object
 *
 * \param[in]  pmutex_attr   a mutex  attributes  object
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * \retval #SYSTEMUTIL_STATUS_FAILED any other error
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexAttrDestroy(SYSTEMUTIL_THR_MutexAttr_t * pmutex_attr);


/*===========================================================================*/
/**
 * \brief   Set the process-shared  attribute
 *
 * \param[in/out]  pmutex_attr   a mutex  attributes  object
 * \param[in]      pshared       value of the process-shared attribute
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * \retval #SYSTEMUTIL_STATUS_FAILED any other error
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexAttrSetPShared(SYSTEMUTIL_THR_MutexAttr_t * pmutex_attr, uint32_t pshared);


/*===========================================================================*/
/**
 * \brief   Get the system pthread_mutex_t mutex address
 *
 * \param[in]       pmutex_attr   a mutex  attributes  object
 * \param[in/out]   mutex       a mutex thread object pointer
 *
 * \retval  #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval  #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexGetInternal(SYSTEMUTIL_THR_Mutex_t* pmutex, pthread_mutex_t** mutex);


/*===========================================================================*/
/**
 * \brief   Initializes the condition variable attributes object
 *
 * \param[in]  pcond_attr    a condition  variable  attributes  object
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_FAILED Insufficient memory exists to initialize the condition variable attributes object.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_CondAttrInit(SYSTEMUTIL_THR_CondAttr_t * pcond_attr);


/*===========================================================================*/
/**
 * \brief   Destroy the condition variable attributes object
 *
 * \param[in]  pcond_attr    a condition  variable  attributes  object
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * \retval #SYSTEMUTIL_STATUS_FAILED any other error
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_CondAttrDestroy(SYSTEMUTIL_THR_CondAttr_t * pcond_attr);


/*===========================================================================*/
/**
 * \brief   Set the process-shared condition variable attributes
 *
 * \param[in/out]  pcond_attr    a condition  variable  attributes  object
 * \param[in]      pshared       value of the process-shared attribute
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 * \retval #SYSTEMUTIL_STATUS_FAILED any other error
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_CondAttrSetPShared(SYSTEMUTIL_THR_CondAttr_t * pcond_attr, uint32_t pshared);


/*===========================================================================*/
/**
 * \brief   Set the name of the current process.
 *
 * \param[in]   name    process name. Null-terminated string of maximum length #SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN.
 * \param[in]   length  process name length, not including the terminating null character.
 *
 * \note This function may only be called once in each process.
 *
 * \warning Spaces within pool name are substituted with underscores ('_').
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER length is 0.
 */
/*===========================================================================*/
    extern SYSTEM_STATUS SYSTEMUTIL_THR_SetProcessName(const char *name, uint32_t length);


/*===========================================================================*/
/**
 * \brief   Get a null-terminated string giving the name of the current process.
 *
 * \param[in]       buffer  buffer to store the process name in.
 * \param[in/out]   length  length of the buffer (in) and number of bytes written to the buffer (out).
 *
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER length is 0.
 */
/*===========================================================================*/
    extern SYSTEM_STATUS SYSTEMUTIL_THR_GetProcessName(char* buffer, uint32_t *length);

	

/*===========================================================================*/
/**
 * \brief   check whether the thread objects are same.
 *
 * \param[in]       thread1,thread2   thread object .
 *
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Thread ids are equal
 * \retval #SYSTEMUTIL_STATUS_FAILED : Thread ids are not equal
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER : Atleast one of the input parameter is NULL pointer
 */
/*===========================================================================*/

SYSTEM_STATUS SYSTEMUTIL_THR_Equal(SYSTEMUTIL_THR_Thread_t * thread1, SYSTEMUTIL_THR_Thread_t * thread2);

	

#endif

/**
   * \}
   */

/**
   * \}
   */

#endif      /* SYSTEMUTIL_THREAD_H_ */

