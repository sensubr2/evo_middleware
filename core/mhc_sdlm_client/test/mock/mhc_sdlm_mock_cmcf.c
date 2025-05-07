#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <semaphore.h>
#include <pthread.h>
#include <ucos.h>
#include <time.h>
#include <errno.h>

#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"

#include "cmcf_heap.h"
#include "mem_defs.h"
//#include "cmm_int.h"
#include "api_cmm.h"
#include "x37_init.h"
#include "deviceman.h"
#include "vgc_ai.h"

#include "x37_init.h"
#include "deviceman.h"

OS_EVENT *task_sync_sem;

typedef void (*ALARM_CALLBACK_FN)(void *);

OS_STATUS OSAddTask(void (* task)(void * pd), UBYTE priority, ULONG * stack_start, USHORT stack_size)
{
    pthread_attr_t attr;
    pthread_t thread1;
    int pthread_status = 0;
    pthread_status = pthread_attr_init(&attr);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_attr_init() ==> %d\n", pthread_status);
    pthread_status = pthread_create(&thread1, &attr, (void * (*)(void *))task, 0);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_create() ==> %d\n", pthread_status);
    return (0);
}

OS_STATUS OSTaskCreate ( void (*task)(void *pd),
                        pthread_t *ThreadId,
                        UBYTE priority,
                        void *arg,
                        ULONG *stack_start,
                        ULONG stack_size)
{
    pthread_attr_t attr;
    pthread_t thread1;
    int pthread_status = 0;
    pthread_status = pthread_attr_init(&attr);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_attr_init() ==> %d\n", pthread_status);
    pthread_status = pthread_create(&thread1, &attr, (void * (*)(void *))task, arg);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_create() ==> %d\n", pthread_status);
    return (0);
}

OS_STATUS OSThreadJoin(pthread_t thread, void **value_ptr)
{
    OS_STATUS retVal = OS_FAILURE;
    int result = -1;
    int count = 0;

    result = pthread_join(thread, value_ptr);

    if(0 != result)
    {
        /* Failed to initialize Mutex Variable */
        printf("Failed to perform PThread Join [result:%d errno:%d - %s]",
        result, errno, strerror(errno));
    }
    else
    {
        retVal = OS_NO_ERR;
    }

    return retVal;
}

OS_STATUS OSThreadExit( pthread_t thread_id,void*  value_ptr)
{
    int count;
    OS_STATUS status = OS_NO_ERR;

    pthread_exit(value_ptr);

    return status;
}

pthread_t OSThreadSelf(void)
{
    pthread_t tid = -1;

    tid =  pthread_self();

    return tid;
}

OS_STATUS OSCondInit(pthread_cond_t * cond, const pthread_condattr_t * attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != cond)
   {
      result = pthread_cond_init(cond, attr);

      if(0 != result)
      {/* Failed to initialize Conditional Variable */
          printf("Failed to initialize Conditional Variable [result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }

   return retVal;
}

OS_STATUS OSCondBroadcast(pthread_cond_t *cond)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;


  if(NULL != cond)
  {
    result = pthread_cond_broadcast(cond);

    if(0 != result)
    {
        printf("Failed to broadcast the Threads using Conditional Variable [result:%d errno:%d - %s]",
            result, errno, strerror(errno));
    }
    else
    {
        retVal = OS_NO_ERR;
    }
  }

  return retVal;
}

OS_STATUS OSCondWait(pthread_cond_t * cond, pthread_mutex_t * mutex)
{
    OS_STATUS retVal = OS_FAILURE;
    int result = -1;


    if((NULL != cond) && (NULL != mutex))
    {
      result = pthread_cond_wait(cond, mutex);

      if(0 != result)
      {
          printf("Failed to perform conditional-wait using Conditional Variable [result:%d errno:%d - %s]",
              result, errno, strerror(errno));
      }
      else
      {
        retVal = OS_NO_ERR;
      }
    }

    return retVal;
}

OS_STATUS OSCondTimedWait(pthread_cond_t * cond, pthread_mutex_t * mutex, const struct timespec *abstime)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;

  if((NULL != cond) && (NULL != mutex) && (NULL != abstime))
  {
      result = pthread_cond_timedwait(cond, mutex, abstime);

      if(0 == result)
      {/* Operation Success */

          retVal = OS_NO_ERR;
      }
      else
      {/* Operation Failed */
         if(ETIMEDOUT == result)
         {/* Timed out */
            printf("Configured Timer is expired/timedout with Conditional Variables [result:%d - errno:%d - %s]",
                  result, errno, strerror(errno));
            retVal = OS_TIMEOUT;
         }
         else
         {
            printf("Failed to perform Timed conditional-wait using Conditional Variable [result:%d errno:%d - %s]",
                  result, errno, strerror(errno));

            retVal = OS_FAILURE;
         }
      }
  }

  return retVal;
}

OS_STATUS OSCondAttrInit( pthread_condattr_t * attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != attr)
   {
      result = pthread_condattr_init(attr);

      if(0 != result)
      {
          printf("Failed to initialize Condition Variable attribute[result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }

   return retVal;
}

OS_STATUS OSCondSignal(pthread_cond_t *cond)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;

  if(NULL != cond)
  {
      result = pthread_cond_signal(cond);

      if(0 != result)
      {
         printf("Failed to Signal the Thread using Conditional Variable [result:%d errno:%d - %s]",
            result, errno, strerror(errno));
      }
      else
     {
        retVal = OS_NO_ERR;
      }
  }

  return retVal;
}

OS_STATUS OSCondDestroy(pthread_cond_t *cond)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;

  if(NULL != cond)
  {
      result = pthread_cond_destroy(cond);

      if(0 != result)
      {
          printf("Failed to Destroy the Conditional Variable [result:%d errno:%d - %s]",
              result, errno, strerror(errno));
      }
      else
      {
        retVal = OS_NO_ERR;
      }
  }

  return retVal;
}

OS_STATUS OSCondAttrDestroy( pthread_condattr_t * attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != attr)
   {
      result = pthread_condattr_destroy(attr);

      if(0 != result)
      {
          printf("Failed to destroy Condition Variable attribute[result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }

   return retVal;
}

OS_STATUS OSCondAttrSetPShared(pthread_condattr_t *attr,int pshared)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != attr)
   {
      if(pshared != PTHREAD_PROCESS_SHARED
        && pshared != PTHREAD_PROCESS_PRIVATE)
      {
        printf("pshared is invalid! status : %d", retVal);
        return retVal;
      }

      result = pthread_condattr_setpshared(attr, pshared);

      if(0 != result)
      {
          printf("Failed to set process shared attribute in an initialized Condition Variable result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }

   return retVal;
}

UBYTE OSGetTaskID (void)
{
    int i = (int)pthread_self();
    return ((UBYTE)(i & 0xFF));
}

/*****************************************************************************/
/*** POSIX PTHREAD MUTEX *****************************************************/
/*****************************************************************************/

/******************************************************************************
 * @brief       This function shall initialize the mutex referenced by mutex
 *              with attributes specified by attr.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object
 *              pthread_mutexattr_t *: Pointer to the Mutex attribute parameters
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexInit(pthread_mutex_t * pmutex, const pthread_mutexattr_t *pmutex_attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != pmutex)
   {
       result = pthread_mutex_init(pmutex, pmutex_attr);

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           printf("Failed to initialize Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno));
       }
       else
       {
            retVal = OS_NO_ERR;
       }
   }

   return retVal;
}


/******************************************************************************
 * @brief       This function shall destroy the mutex object referenced by mutex;
 *              the mutex object becomes, in effect, uninitialized.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object
 *
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexDestroy(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != pmutex)
   {
       result = pthread_mutex_destroy(pmutex);

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           printf("Failed to destroy Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno));
       }
       else
       {
           retVal = OS_NO_ERR;
       }
   }

   return retVal;
}


/******************************************************************************
 * @brief       The  mutex  object referenced by mutex shall be locked by this function.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object
 *
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexLock(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != pmutex)
   {
       result = pthread_mutex_lock(pmutex);

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           printf("Failed to Lock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno));
       }
       else
       {
            retVal = OS_NO_ERR;
       }
   }


   return retVal;
}

/******************************************************************************
 * @brief       This function shall release the mutex object referenced by mutex.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object
 *
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexUnlock(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
    int result = -1;

   if(NULL != pmutex)
   {
       result = pthread_mutex_unlock(pmutex);

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           printf("Failed to Unlock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno));
       }
       else
       {
            retVal = OS_NO_ERR;
       }
   }

   return retVal;
}


/******************************************************************************
 * @brief       This function shall be equivalent to pthread_mutex_lock(),
 *              except that if the mutex object referenced by mutex is currently
 *              locked (by any thread, including current thread), the call shall
 *              return immediately.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object
 *
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexTryLock(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != pmutex)
   {
       result = pthread_mutex_trylock(pmutex);

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           printf("Failed to TryLock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno));
       }
       else
        {
            retVal = OS_NO_ERR;
       }
   }


   return retVal;
}


/******************************************************************************
 * @brief        The   pthread_mutexattr_init()	function   shall  initialize  a	 mutex attributes object attr with the default value for all of the *              attributes defined by the implementation.
 *              Results	are undefined if pthread_mutexattr_init() is called specifying an already initialized attr attributes object.
 *
 * @param[in]   pthread_mutexattr_t * : Pointer to condition variable attribute
 *
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexAttrInit( pthread_mutexattr_t * attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != attr)
   {
      result = pthread_mutexattr_init(attr);

      if(0 != result)
      {
          printf("Failed to initialize mutex attribute object[result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }


   return retVal;
}


/******************************************************************************
 * @brief       The pthread_mutexattr_destroy() function shall destroy a mutex attributes object;
 *
 *
 * @param[in]   pthread_mutexattr_t * : Pointer to condition variable attribute
 *
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexAttrDestroy( pthread_mutexattr_t * attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != attr)
   {
      result = pthread_mutexattr_destroy(attr);

      if(0 != result)
      {
          printf("Failed to destroy mutex attribute object[result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }


   return retVal;
}

/******************************************************************************
 * @brief       The pthread_mutexattr_setpshared() function shall set the process-shared attribute in an initialized attributes object referenced by *              attr.
 *
 * @param[in]   pthread_mutexattr_t * : Pointer to mutex variable attribute
 *              integer :  process-shared attribute is set to either PTHREAD_PROCESS_SHARED or PTHREAD_PROCESS_PRIVATE
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/

OS_STATUS OSMutexAttrSetPShared(pthread_mutexattr_t *attr,int pshared)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

   if(NULL != attr)
   {
	  if(pshared != PTHREAD_PROCESS_SHARED
		&& pshared != PTHREAD_PROCESS_PRIVATE)
	  {
		printf("pshared is invalid! status : %d", retVal);

		return retVal;
	  }

      result = pthread_mutexattr_setpshared(attr, pshared);

      if(0 != result)
      {
          printf("Failed to set process shared attribute in an initialized mutex Variable result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }


   return retVal;
}

/******************************************************************************
 * @brief       The pthread_mutexattr_getpshared() function shall obtain the value of the process-shared attribute from the attributes object *              referenced by attr.
 *
 * @param[in]   pthread_mutexattr_t * : Pointer to mutex variable attribute
 *              integer :  output variable to obtain the value of process-shared attribute from the attributes object referenced by attr
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function
 *                          argument is NULL.
 ******************************************************************************/

OS_STATUS OSMutexAttrGetPShared(pthread_mutexattr_t *attr,int *pshared)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;

#ifndef STBS
   if(NULL != attr)
   {
      result = pthread_mutexattr_getpshared(attr, pshared);

      if(0 != result)
      {
          printf("Failed to get process shared attribute in an initialized mutex Variable result:%d errno:%d - %s]",
           result, errno, strerror(errno));
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }
#endif  /* #ifndef STBS */

   return retVal;
}

OS_EVENT * OSSemCreate(USHORT cnt)
{
    sem_t * new_sema = (sem_t *)malloc(sizeof(sem_t));
    int sem_status = sem_init(new_sema, 0, cnt);
    if (sem_status != 0) printf("ERROR: OSSemCreate(): sem_init() ==> %d\n", sem_status);
    return (OS_EVENT *)new_sema;
}
OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    int sem_status = sem_post((sem_t *)pevent);
    if (sem_status != 0) printf("ERROR: OSSemPost(): sem_post() ==> %d\n", sem_status);
    return((OS_STATUS)sem_status);
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    int sem_status;
    int loop_timeout = timeout;
    if (timeout == 0)
    {
        sem_status = sem_wait((sem_t *)pevent);
    }
    else
    {
        while (loop_timeout >= 0)
        {
            OSTimeDly(5);
            sem_status = sem_trywait((sem_t *)pevent);
            if (0 == sem_status) break;
            loop_timeout -= 5;
        }
    }
    if (sem_status != 0) printf("ERROR: OSSemPend(): sem_wait() ==> %d\n", sem_status);
    *err = (UBYTE)sem_status;
}

void OSFreeMsgBuffer (OSMsg *msg)
{
}

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void * msg = NULL;
    return(msg);
}

void OSTimeDly(USHORT ticks)
{
    usleep(ticks * 10000);
}

void OSEnterCritical(void)
{
	return;

}
void OSExitCritical(void)
{
	 return;
}

ULONG OSTimeGet(void)
{
	return 0;
}

STATUS APIPartitionRequest(PARTITION_TAG * p_tag, size_t  size, void *base_addr)
{
    STATUS status  = OK;
    return status;
}
STATUS APIPartitionRelease(PARTITION_TAG p_tag)
{
    STATUS status  = OK;
   return status;
}
STATUS APIMemoryRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, UBYTE   discard,  size_t  size)
{
   STATUS status = OK;
   *m_tag = malloc(size);
   //printf("APIMemoryRequestInPartition() for size: %d *m_tag: %p\n", size, *m_tag);
   return status;
}

void *APIPseudoMallocInPartition(PARTITION_TAG p_tag, size_t size)
{
   STATUS status = OK;
   void *m_tag;

   m_tag = malloc(size);
   //printf("APIMemoryRequestInPartition() for size: %d *m_tag: %p\n", size, *m_tag);
   return m_tag;
}

MEMORY_TAG *APIMemoryReRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, size_t  size)
{
   STATUS status = OK;
   MEMORY_TAG *r_tag;

   *r_tag = realloc(m_tag, size);
   //printf("APIMemoryRequestInPartition() for size: %d *m_tag: %p\n", size, *m_tag);
   return r_tag;
}

STATUS APIMemoryLockInPartition(PARTITION_TAG p_tag, MEMORY_TAG tag_in, void **point)
{
    STATUS status  = OK;
    *point = tag_in;
    //printf("APIMemoryLockInPartition() for tag_in: %p *point: %p\n", tag_in, *point);
    return status;
}
STATUS APIMemoryUnlockInPartition( PARTITION_TAG p_tag, MEMORY_TAG tag_in)
{
    STATUS status  = OK;
    return status;
}
STATUS APIMemoryReleaseInPartition(PARTITION_TAG p_tag,  MEMORY_TAG m_tag)
{
    STATUS status  = OK;
    //printf("APIMemoryReleaseInPartition() for m_tag: %p\n", m_tag);
    free(m_tag);
    return status;
}
void *APIPseudoMalloc(size_t size)
{
    return(malloc(size));
}
void APIPseudoFree(void *ptr)
{
    free(ptr);
}

STATUS APIGetXConnectionByType(uint32_t *xconnection, uint32_t conn_type)
{
    STATUS status;

    *xconnection = 1;
    return status;
}

#define ISDIGIT(c) (((c) >= '0') && ((c) <= '9'))

#define BREAK_EVEN_POINT ((size_t)6)

#define FAST_MEMCPY(d,s,n) \
    do { register size_t nn = (size_t)(n); \
        if (nn >= BREAK_EVEN_POINT) { memcpy((d), (s), nn); } \
        else if (nn >(size_t) 0) {\
            register char *dd; register const char *ss; \
            for ((ss=(s)), (dd=(d)); nn>(size_t)0; nn--) { *(dd++) = *(ss++); } } else { /*Nothing to do */ } } while(0)

#define FAST_MEMSET(d,c,n) \
    do { register size_t nn = (size_t)(n); \
        if (nn >= BREAK_EVEN_POINT) { memset((d), (int)(c), nn); } \
        else if (nn > (size_t)0) {\
            register char *dd; register const int cc=(int)(c); \
            for (dd=(d); nn>(size_t)0; nn--) { *(dd++) = cc;} } else {/*Nothing to do */} } while(0)

#define MIN(a,b) (((a)<(b))?(a):(b))

USHORT CMCF_Corestrnlen(const char *s, int count)
{
    const char     *p = s;
    while (*p && (count > 0)) {
        p++;
        count--;
    }
    return p - s;
}

LONG CMCF_Corevsnprintf(char *s, size_t max_len, const char *format, va_list args)
{
    size_t          str_len = (size_t) 0;
    const char     *p = format;

    if (!p) {
        p = "";
    }
    while (*p) {
        if (*p != '%') {
            const char     *q = strchr(p + 1, '%');
            size_t          n = !q ? CMCF_Corestrnlen(p, max_len) : ((size_t) q - (size_t) p);
            if (str_len < max_len) {
                size_t          avail = max_len - str_len;
                FAST_MEMCPY(s + str_len, p, MIN(n, avail));
            }
            p += n;
            str_len += n;
        } else {
            size_t          min_field_width = (size_t) 0;
            size_t          precision = (size_t) 0;
            int             zero_padding = 0;
            int             precision_specified = 0;
            int             justify_left = 0;
            int             alternate_form = 0;
            int             force_sign = 0;
            int             space_for_positive = 1;
            char            length_modifier = '\0';
            char            tmp[32];
            const char     *str_arg;
            size_t          str_arg_len;
            unsigned char   uchar_arg;
            size_t          number_of_zeros_to_pad = (size_t) 0;
            size_t          zero_padding_insertion_ind = (size_t) 0;
            char            format_spec = '\0';

            str_arg = NULL;
            p++;
            while ((*p == '0') || (*p == '-') || (*p == '+') || (*p == ' ') || (*p == '#') || (*p == '\'')) {
                switch (*p) {
                case '0':
                    zero_padding = 1;
                    break;
                case '-':
                    justify_left = 1;
                    break;
                case '+':
                    force_sign = 1;
                    space_for_positive = 0;
                    break;
                case ' ':
                    force_sign = 1;
                    break;
                case '#':
                    alternate_form = 1;
                    break;
                case '\'':
                    break;
                default:
                    break;
                }
                p++;
            }

            if (*p == '*') {
                int             j;
                p++;
                /*lint -save -e* */
                j = va_arg(args, int);
                /*lint -restore */
                if (j >= 0) {
                    min_field_width = (size_t) j;
                } else {
                    min_field_width = (size_t) - j;
                    justify_left = 1;
                }
            } else if (ISDIGIT((int) (*p))) {
                unsigned int    uj = (unsigned int) *(p++) - (unsigned int) '0';
                while (ISDIGIT((int) (*p))) {
                    uj = ((10u * uj) + (unsigned int) *(p++)) - (unsigned int) '0';
                }
                min_field_width = (size_t) uj;
            } else {
                /* Nothing to do here */
            }

            if (*p == '.') {
                p++;
                precision_specified = 1;
                if (*p == '*') {
                    /*lint -save -e* */
                    int             j = va_arg(args, int);
                    /*lint -restore */
                    p++;
                    if (j >= 0) {
                        precision = (size_t) j;
                    } else {
                        precision_specified = 0;
                        precision = (size_t) 0;
                    }
                } else if (ISDIGIT((int) (*p))) {
                    unsigned int    uj = (unsigned int) (*p++ - '0');
                    while (ISDIGIT((int) (*p))) {
                        uj = (10u * uj) + (unsigned int) (*p++ - '0');
                    }
                    precision = (size_t) uj;
                } else {
                }
            }
            if ((*p == 'h') || (*p == 'l')) {
                length_modifier = *p;
                p++;
                if ((length_modifier == 'l') && (*p == 'l')) {
                    p++;
                }
            }
            format_spec = *p;
            switch (format_spec) {
            case 'i':
                format_spec = 'd';
                break;
            case 'D':
                format_spec = 'd';
                length_modifier = 'l';
                break;
            case 'U':
                format_spec = 'u';
                length_modifier = 'l';
                break;
            case 'O':
                format_spec = 'o';
                length_modifier = 'l';
                break;
            default:
                break;
            }
            switch (format_spec) {
            case '%':
            case 'c':
            case 's':
                length_modifier = '\0';
                str_arg_len = (size_t) 1;
                switch (format_spec) {
                case '%':
                    str_arg = p;
                    break;
                case 'c':{
                    /*lint -save -e* */
                    int             j = va_arg(args, int);
                    /*lint -restore */
                    uchar_arg = (unsigned char) j;
                    str_arg = (const char *) &uchar_arg;
                    break;
                }
                case 's':
                    /*lint -save -e* */
                    str_arg = va_arg(args, const char *);
                    /*lint -restore */
                    if (!str_arg) {
                        str_arg_len = (size_t) 0;
                    } else if (!precision_specified) {
                        str_arg_len = CMCF_Corestrnlen(str_arg, max_len);
                    } else if (precision == (size_t) 0) {
                        str_arg_len = (size_t) 0;
                    } else {
                        const char     *q = memchr(str_arg, '\0', MIN(precision, 0x7fffffff));
                        str_arg_len = !q ? (size_t) precision : ((size_t) q - (size_t) str_arg);
                    }
                    break;
                default:
                    break;
                }
                break;
            case 'd':
            case 'u':
            case 'o':
            case 'x':
            case 'X':
            case 'p':{
                int             arg_sign = 0;
                int             int_arg = 0;
                unsigned int    uint_arg = 0u;
                long int        long_arg = 0L;
                unsigned long int ulong_arg = 0uL;
                void           *ptr_arg = NULL;
                if (format_spec == 'p') {
                    length_modifier = '\0';
                    /*lint -save -e* */
                    ptr_arg = va_arg(args, void *);
                    /*lint -restore */
                    if (ptr_arg != NULL) {
                        arg_sign = 1;
                    }
                } else if (format_spec == 'd') {
                    switch (length_modifier) {
                    case '\0':
                    case 'h':
                        /*lint -save -e* */
                        int_arg = va_arg(args, int);
                        /*lint -restore */
                        if (int_arg > 0) {
                            arg_sign = 1;
                        } else if (int_arg < 0) {
                            arg_sign = -1;
                        } else {
                            /* Nothing to do */
                        }
                        break;
                    case 'l':
                        /*lint -save -e* */
                        long_arg = va_arg(args, long int);
                        /*lint -restore */
                        if (long_arg > 0) {
                            arg_sign = 1;
                        } else if (long_arg < 0) {
                            arg_sign = -1;
                        } else {
                            /* Nothing to do */
                        }
                        break;
                    default:
                        break;
                    }
                } else {
                    switch (length_modifier) {
                    case '\0':
                    case 'h':
                        /*lint -save -e* */
                        uint_arg = va_arg(args, unsigned int);
                        /*lint -restore */
                        if (uint_arg) {
                            arg_sign = 1;
                        }
                        break;
                    case 'l':
                        /*lint -save -e* */
                        ulong_arg = va_arg(args, unsigned long int);
                        /*lint -restore */
                        if (ulong_arg) {
                            arg_sign = 1;
                        }
                        break;
                    default:
                        break;
                    }
                }
                str_arg = tmp;
                str_arg_len = (size_t) 0;
                if (format_spec == 'd') {
                    if (force_sign && (arg_sign >= 0)) {
                        tmp[str_arg_len++] = space_for_positive ? ' ' : '+';
                    }
                } else if (alternate_form) {
                    if ((arg_sign != 0) && ((format_spec == 'x') || (format_spec == 'X'))) {
                        tmp[str_arg_len++] = '0';
                        tmp[str_arg_len++] = format_spec;
                    }
                } else {
                    /* Nothing to do */
                }
                zero_padding_insertion_ind = str_arg_len;
                if (!precision_specified) {
                    precision = 1u;
                }
                if ((precision == 0u) && (arg_sign == 0)) {
                } else {
                    char            f[5];
                    int             f_l = 0;
                    f[f_l++] = '%';
                    if (!length_modifier) {
                    } else if (length_modifier == '2') {
                        f[f_l++] = 'l';
                        f[f_l++] = 'l';
                    } else {
                        f[f_l++] = length_modifier;
                    }
                    f[f_l++] = format_spec;
                    f[f_l++] = '\0';
                    if (format_spec == 'p') {
                        str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, ptr_arg);
                    } else if (format_spec == 'd') {
                        switch (length_modifier) {
                        case '\0':
                        case 'h':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, int_arg);
                            break;
                        case 'l':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, long_arg);
                            break;
                        default:
                            break;
                        }
                    } else {
                        switch (length_modifier) {
                        case '\0':
                        case 'h':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, uint_arg);
                            break;
                        case 'l':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, ulong_arg);
                            break;
                        default:
                            break;
                        }
                    }
                    if ((zero_padding_insertion_ind < str_arg_len) && (tmp[zero_padding_insertion_ind] == '-')) {
                        zero_padding_insertion_ind++;
                    }
                    if (((zero_padding_insertion_ind + 1) < str_arg_len) && (tmp[zero_padding_insertion_ind] == '0') && ((tmp[zero_padding_insertion_ind + 1] == 'x') || (tmp[zero_padding_insertion_ind + 1] == 'X'))) {
                        zero_padding_insertion_ind += (size_t) 2;
                    }
                }
                {
                    size_t          num_of_digits = str_arg_len - zero_padding_insertion_ind;
                    if (alternate_form && (format_spec == 'o') && !((zero_padding_insertion_ind < str_arg_len) && (tmp[zero_padding_insertion_ind] == '0'))) {
                        if (!precision_specified || (precision < (num_of_digits + 1))) {
                            precision = num_of_digits + 1;
                            precision_specified = 1;
                        }
                    }
                    if (num_of_digits < precision) {
                        number_of_zeros_to_pad = precision - num_of_digits;
                    }
                }
                if (!justify_left && zero_padding) {
                    int             n = min_field_width - (str_arg_len + number_of_zeros_to_pad);
                    if (n > 0) {
                        number_of_zeros_to_pad += n;
                    }
                }
                break;
            }
            default:
                zero_padding = 0;
                justify_left = 1;
                min_field_width = 0;
                str_arg = p;
                str_arg_len = 0;
                if (*p) {
                    str_arg_len++;
                }
                break;
            }
            if (*p) {
                p++;
            }
            if (!justify_left) {
                int             n = min_field_width - (str_arg_len + number_of_zeros_to_pad);
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMSET(s + str_len, (zero_padding ? '0' : ' '), MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            }
            if (number_of_zeros_to_pad != 0) {
                int             n = (int) zero_padding_insertion_ind;
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMCPY(s + str_len, str_arg, MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
                n = number_of_zeros_to_pad;
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMSET(s + str_len, '0', MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            } else {
                zero_padding_insertion_ind = (size_t) 0;
            }
            {
                int             n = str_arg_len - (int) zero_padding_insertion_ind;
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMCPY(s + str_len, str_arg + zero_padding_insertion_ind, MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            }
            if (justify_left) {
                int             n = min_field_width - (str_arg_len + number_of_zeros_to_pad);
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMSET(s + str_len, ' ', MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            }
        }
    }
    if (max_len > 0) {
        s[(str_len <= (max_len - 1)) ? str_len : (max_len - 1)] = '\0';
    }
    return (int) str_len;
}
LONG CMCF_Coresnprintf(char *s, size_t n, const char *format, ...)
{
    va_list         args;
    int             ret;

    va_start(args, format);
    ret = CMCF_Corevsnprintf(s, n, format, args);
    va_end(args);
    return ret;
}

#define CORE_LOG_BUFFER_LENGTH      (10240)
#define CORE_LOG_HEADER_LENGTH      (300)
#define CORE_XDBG_MAX_LEVELS        (16)
#define CORE_XDBG_MAX_LOG_COUNT     (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT     (10000)
/* Xdebug_levels */
UBYTE *CORE_XDBG_levels[CORE_XDBG_MAX_LEVELS] = {
                                             (UBYTE *)"FTL",     /* CORE_SEVERITY_FATAL          */
                                             (UBYTE *)"ERR",     /* CORE_SEVERITY_CRITICAL       */
                                             (UBYTE *)"WRN",     /* CORE_SEVERITY_WARNING        */
                                             (UBYTE *)"CTN",     /* CORE_SEVERITY_CAUTION        */
                                             (UBYTE *)"MIL",     /* CORE_SEVERITY_MILESTONE      */
                                             (UBYTE *)"LOW",     /* CORE_SEVERITY_LOW_REPORT     */
                                             (UBYTE *)"HI ",     /* CORE_SEVERITY_HIGH_REPORT    */
                                             (UBYTE *)"OLD",     /* CORE_SEVERITY_LEVEL_ALL_OLD  */
                                             (UBYTE *)"MSG",     /* CORE_SEVERITY_LEVEL_MSG      */
                                             (UBYTE *)"API",     /* CORE_SEVERITY_LEVEL_API      */
                                             (UBYTE *)"EVN"      /* CORE_SEVERITY_LEVEL_EVN      */
                                             };

STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
    STATUS status = OK;
    static UBYTE index_loc = 0;

    *comp_id = index_loc++;

    return status;
}

STATUS APIDebug (UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG flags, const char *format, ...)
{
    char            core_log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};
    va_list         argptr;
    USHORT          header_length = 0;
    static USHORT   msg_no = 0;
    ULONG           severity = (flags & 0x0000FFFF);
    ULONG           ticks = 0;
    UBYTE           err;
    UBYTE           task_id;

    /* CQ: 898656 */
    task_id = OSGetTaskID();

    header_length = CMCF_Coresnprintf(core_log_buffer, CORE_LOG_BUFFER_LENGTH, "%04u NDS:^%ld 0x%02X !%s -%s <M: %s F: %s L: %ld>", msg_no, ticks,task_id, CORE_XDBG_levels[severity], "DSA-MOCK", file_name, func_name, line);
    msg_no += 1;
    if(msg_no == CORE_XDBG_MAX_LOG_COUNT)
    {
        msg_no = 0;
    }

    /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
    if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
    {
        header_length = CORE_LOG_HEADER_LENGTH - 1;
    }
    core_log_buffer[header_length] = ' ';
    header_length += 1;

    va_start(argptr, format);
    (void)CMCF_Corevsnprintf(core_log_buffer + header_length, (CORE_LOG_BUFFER_LENGTH - header_length), format, argptr);
    va_end(argptr);

    printf("%s\n", core_log_buffer);

    return (OK);
}

xuint64_t xuint64_t_sub(const xuint64_t * const a, const xuint64_t * const b)
{
    return (storage_ull_sub(*a, *b));
}

xuint64_t u32_to_xuint64_t(uint32_t origin_high, uint32_t origin_low)
{
    return (storage_uintuint2ull(origin_high, origin_low));
}

uint32_t xuint64_t_low(const xuint64_t * origin)
{
    return (storage_ull_low(*origin));
}

XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName/* \XRPC IN */, _in_ XINIT_COMMAND_FUNCS command_funcs, _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* phXinitUser/* \XRPC OUT */)
{

}

PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
                                         _in_ XULONG notifyDevices,
                                         _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc        /* \XRPC CALLBACK(10) */ ,
                                         _in_ void * clientData                           /* \XRPC IN */ ,
                                         _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ )
{

}

PUBFUNC XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{

}

XSTATUS XINIT_UnregisterCommandFuncs(_in_ XINIT_USER_HANDLE hXinitUser)
{

}

PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
                                                   _in_ DEVICEMAN_DEVICE device,
                                                   _in_ XBOOL isPowerNeeded)
{

}

PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
                                                   _in_ DEVICEMAN_DEVICE device,
                                                   _in_ XBOOL isPowerSaving)
{

}

VGC_AI_STATUS VGC_AI_Init()
{
    return VGC_AI_STATUS_OK;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_CreateObject(VGC_AI_Handle* obj_handle)
{
    return VGC_AI_STATUS_OK;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_SetInfo(VGC_AI_Handle obj_handle, uint32_t num_chunks, uint8_t *security_field, uint32_t security_field_size)
{
    return VGC_AI_STATUS_OK;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_SetChunk(VGC_AI_Handle obj_handle, uint32_t chunk_index, uint8_t *chunk_data, uint32_t chunk_data_size)
{
    return VGC_AI_STATUS_OK;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_CheckSignature(VGC_AI_Handle obj_handle)
{
    return VGC_AI_STATUS_OK;
}

VGC_AI_STATUS VGC_AI_SoftwareDownload_DestroyObject(VGC_AI_Handle obj_handle)
{
    return VGC_AI_STATUS_OK;
}
