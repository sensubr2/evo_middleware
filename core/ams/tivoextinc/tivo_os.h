/******************************************************************************
 *
 * tivo_os.h -- HPK / POSIX subset implementation
 *
 * This file contains OS support functions used within the XTV Services
 * components.
 *
 * Copyright (C) 2009 NDS.  All rights reserved.
 *
 ******************************************************************************/

#ifndef H_TIVO_HR
#define H_TIVO_HR


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef  void*  TIVO_TIMER_HANDLE;
typedef  void  (*TIVO_THREAD_FUNCTION) (void *);
typedef  void  (*TIVO_TIMER_FUNCTION)  (TIVO_TIMER_HANDLE);


#define TIVO_NDS_STATUS_OK   0
#define TIVO_NDS_STATUS_FAIL 1

typedef enum {
    TIVO_LOG_ERROR = 0,  /**< An error condition.     */
    TIVO_LOG_WARNING,    /**< A warning condition.    */
    TIVO_LOG_INFO,       /**< An informative message. */
} TIVO_LogLevel;


/*! Structure defines the time in the system */
typedef struct TIVO_TIME_tag
{
    unsigned long time;    /*!< The standard ANSI time in seconds (from Jan 1970) */
    unsigned long milli;   /*!< The number of milliseconds, if the TOD clock supports it, 0 otherwise.*/
} TIVO_TIME;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*************************************************
*   TIVO_SpawnThread
**************************************************
* Description: Spawns a new thread that starts running in the specified function.
**************************************************
* Parameters: thread_abbreviation  - ASCII identifier of thread.
*             task_main_function   - Pointer to task main function
*             priority             - priority of the thread.
*             stack_size           - Stack_size in chars
*             pid                  - Pointer to the thread identifier.
*
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK    - if thread was successfully created
*  TIVO_NDS_STATUS_FAIL  - if thread was not created for any reason.
*/

int        TIVO_SpawnThread (char                           *thread_abbreviation,
                             TIVO_THREAD_FUNCTION            task_main_function,
                             int                             priority,
                             unsigned long                   stack_size,
                             void                          **pid);


/**************************************************
*   TIVO_GetCurrentThreadId
**************************************************
* Description: Retrives thread identifier of the calling thread.
**************************************************
* Parameters: pid - Thread identifier.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - Thread identifier available.
*  TIVO_NDS_STATUS_FAIL - Unable to obtain thread identifier.
*/

int       TIVO_GetCurrentThreadId(void  **pid);


/**************************************************
*   TIVO_PrintBuffer
**************************************************
* Description: Adds a message to the system log files.
**************************************************
* Parameters: log_level - Specifies the message level.
*             print_buf - The message to add to the log.
**************************************************
*  Return values: None
*/

void      TIVO_PrintBuffer(TIVO_LogLevel log_level, char* print_buf);


/**************************************************
*   TIVO_CreateSemaphore
**************************************************
* Description: Creates a semaphore at the address pointed to by sem_handle.  
*              The value argument specifies the initial value for the semaphore.
**************************************************
* Parameters: sem_handle - Pointer to created semaphore.
*             init_val   - Value of semaphore in init time.
*                          0 - create semaphore as locked.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - if semaphore was successfully created
*  TIVO_NDS_STATUS_FAIL - if semaphore was not created for any reason.
*/

int       TIVO_CreateSemaphore(void **sem_handle, int  init_val);


/**************************************************
*   TIVO_ReleaseSemaphore
**************************************************
* Description: Releases semaphore.
**************************************************
* Parameters: sem_handle - handle of semaphore
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if semaphore handle is invalid.
*/

int       TIVO_ReleaseSemaphore(void *sem_handle);


/**************************************************
*   TIVO_RequestSemaphore
**************************************************
* Description: Stops task execution until semaphore is obtained.
**************************************************
* Parameters: sem_handle - handle of semaphore
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if semaphore handle is invalid.
*/

int       TIVO_RequestSemaphore(void *sem_handle);


/**************************************************
*  TIVO_MutexLock
**************************************************
* Description: Lock the 'crit_mutex' mutex.
**************************************************
* Parameters: None
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - If mutex was not locked for any reason.
*/

int       TIVO_MutexLock(void);


/**************************************************
*  TIVO_MutexUnlock
**************************************************
* Description: Unlock the 'crit_mutex' mutex.
**************************************************
* Parameters: None
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if mutex lock was not released for any reason.
*/

int       TIVO_MutexUnlock(void);


/**************************************************
*  TIVO_TimerStart
**************************************************
* Description: Arms a timer to call the specified callback in the specified number of seconds.
**************************************************
* Parameters: callback_func  - Callback function.
*             seconds        - Timer duration.
*             p_timer_handle - Pointer to the resulting timer handle.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if timer was not started for any reason.
*/

int  TIVO_TimerStart(TIVO_TIMER_FUNCTION  callback_func,
                     int                  seconds,
                     TIVO_TIMER_HANDLE   *p_timer_handle);


/**************************************************
*  TIVO_TimerStop
**************************************************
* Description: Abort the timer.
**************************************************
* Parameters: timer_handle - the timer handle.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - On success.
*  TIVO_NDS_STATUS_FAIL - if timer was not stopped for any reason.
*/

int       TIVO_TimerStop(TIVO_TIMER_HANDLE  timer_handle);


/**************************************************
*  TIVO_GetCurrentTime
**************************************************
* Description: Get the current GMT (UTC) time.
**************************************************
* Parameters: pDate_time - Pointer to current time.
**************************************************
*  Return values:
*  STATUS_OK    - on success.
*  STATUS_FAIL  - if failed to get the current time.
*/

int       TIVO_GetCurrentTime(TIVO_TIME  *pDate_time);


/**************************************************
*   TIVO_GetUserPartitionFreeSpaceKb
**************************************************
* Description: Returns the available free space in Kb of the TiVo User partition.
**************************************************
* Parameters: pUserFreeSpace - User free space in Kb
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if failed to get the user free space.
*/
int  TIVO_GetUserPartitionFreeSpaceKb(long long* pUserFreeSpace);


/**************************************************
*   TIVO_GetUserPartitionTotalSpaceKb
**************************************************
* Description: Returns the total size in Kb of the TiVo User partition.
**************************************************
* Parameters: pUserTotalSpace - User total size in Kb.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if failed to get the total user space.
*/
int  TIVO_GetUserPartitionTotalSpaceKb(long long* pUserTotalSpace);

 
/**************************************************
*   TIVO_GetReservedPartitionFreeSpaceKb
**************************************************
* Description: Returns the available free space in Kb of the TiVo Reserved partition. 
* Note:        This partition has not been implemented yet but is targeted
*              for DirecTV's speculative PPV.
**************************************************
* Parameters:  pReservedFreeSpace- Resereved free size in Kb.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if failed to get the resereved free size.
*/
int  TIVO_GetReservedPartitionFreeSpaceKb(long long* pReservedFreeSpace);


/**************************************************
*   TIVO_GetReservedPartitionTotalSpaceKb
**************************************************
* Description: Returns the total size in Kb of the TiVo Reserved partition. 
* Note:        This partition has not been implemented yet but is targeted
*              for DirecTV's speculative PPV.
**************************************************
* Parameters: pReservedTotalSpace - Resereved total size in Kb.
**************************************************
*  Return values:
*  TIVO_NDS_STATUS_OK   - on success.
*  TIVO_NDS_STATUS_FAIL - if failed to get the resereved total size.
*/
int  TIVO_GetReservedPartitionTotalSpaceKb(long long* pReservedTotalSpace);


#endif /* H_TIVO_HR */


