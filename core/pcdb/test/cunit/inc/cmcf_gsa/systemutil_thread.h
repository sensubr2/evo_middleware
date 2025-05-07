#ifndef SYSTEMUTIL_THREAD_H_
#define SYSTEMUTIL_THREAD_H_

#include "systemutil_common.h"
#include "system_common.h"
#include "systemutil_thread_private.h"
#include "systemutil_ctx.h"

/** \defgroup SYSTEMUTIL_THREAD SYSTEMUTIL_THREAD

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

/*!< \brief Minimum scheduling priority available */
#define SYSTEMUTIL_THR_PRIORITY_MIN         (0U)
/*!< \brief Maximum scheduling priority available. */
#define SYSTEMUTIL_THR_PRIORITY_MAX         (255U)
/*!< \brief Maximum thread name length. */
#define SYSTEMUTIL_THR_MAX_NAME_SIZE        (32U)
/*!< \brief Default stack size for threads. */
#define SYSTEMUTIL_THR_STACK_SIZE_DEFAULT   (2048U)

/*!< \brief Initializer value for SYSTEMUTIL_THR_Mutex_t. */
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER   SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE

/**
 * @brief Initializer value for SYSTEMUTIL_THR_Thread_t
 */
#define SYSTEMUTIL_THR_INITIALIZER         SYSTEMUTIL_THR_INITIALIZER_VALUE

/*!< \brief thread type */
typedef SYSTEMUTIL_THR_THREAD_OPAQUE_TYPE SYSTEMUTIL_THR_Thread_t;
/*!< \brief Mutex type */
typedef SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE SYSTEMUTIL_THR_Mutex_t;
/*!< \brief Mutex attribute type*/
typedef SYSTEMUTIL_THR_MUTEX_ATTR_OPAQUE_TYPE SYSTEMUTIL_THR_MutexAttr_t;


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

 /** \}
   */
#endif      /* SYSTEMUTIL_THREAD_H_ */

