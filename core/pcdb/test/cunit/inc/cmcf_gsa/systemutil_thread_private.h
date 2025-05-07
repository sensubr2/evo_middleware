#ifndef _SYSTEMUTIL_THREAD_PRIVATE_H_
#define _SYSTEMUTIL_THREAD_PRIVATE_H_

/** \defgroup SYSTEMUTIL_THREAD_PRIV SYSTEMUTIL_THREAD_PRIV

  */

/** \addtogroup SYSTEMUTIL_THREAD_PRIV
  * \{
  */
/*!< \brief TaskId Invalid */
#define INVALID_TASK          (0xff)
/*!< \brief section name to be present in config file */
#define CFG_SECTION_NAME        "SYSTEMUTIL_THREAD"

#define SYSTEMUTIL_THR_STATE_JOINABLE_VALUE         (0x12001200U)
#define SYSTEMUTIL_THR_STATE_DETACHED_VALUE         (0x13001300U)
#define SYSTEMUTIL_THR_INITIALIZER_VALUE            {0, 0, NULL}
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE      {0, 0 ,0}

/*!< \brief Mutex attribute type*/
typedef uint32_t  __SYSTEMUTIL_THR_MutexAttr_t;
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
}SYSTEMUTIL_THR_Mutexinfo;

#define SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE SYSTEMUTIL_THR_Mutexinfo


/**
 * Thread structure
 */
typedef struct
{
    uint32_t prio;                     /*!< \brief priority range [0;255] */
    uint32_t stacksize;                /*!< \brief stack size range [2K;32K] */
    uint32_t *stackbase;               /*!< \brief stack base Value allocated in heap,
                                            not the real beginning of the stack */
}__SYSTEMUTIL_THR_Thread_t;

#define SYSTEMUTIL_THR_THREAD_OPAQUE_TYPE __SYSTEMUTIL_THR_Thread_t

/** \}
   */

#endif         /* _SYSTEMUTIL_THR_PTHREAD_H_ */

