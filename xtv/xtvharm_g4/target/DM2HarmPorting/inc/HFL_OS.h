#ifndef HFL_OS_H
#define HFL_OS_H
/**
 * @file HFL_OS.h
 * @brief OS Porting API used in the Harmonizer Framework Layer.
 * @par Copyright Notice:
 * Fusion OS Harmonizer
 * (c) NDS 2007
 *
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

#include <HFL_Common.h>

/* Platform specific header defining HFL_OS_ThreadFuncT and HFL_OS_ThreadIdT. */
#include <HFL_Thread_OSPorting.h>

/* Platform specific header defining HFL_OS_SemaphoreT. */
#include <HFL_Semaphore_OSPorting.h>

/* Platform specific header defining HFL_OS_SocketIdT. */
#include <HFL_Socket_OSPorting.h>

/* ISO Headers. */
#if defined (DVB_PLATFORM) || (DSS_PLATFORM)
	#include "xstdint.h"
#else
	#include <stdint.h>
#endif

#include <stdbool.h>
/* Shim headers. */
#include <HFL_OSGeneric_Semaphore_Shims.h>
#include <HFL_OSGeneric_Thread_Shims.h>
#include <HFL_OSGeneric_Socket_Shims.h>

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * The maximum number of task / threads allowed to run in the Framework.
 *
 * A thread for each TE thread is needed, plus:
 * @li An execution thread .
 * @li A DebugManager thread.
 * @li A UI Manager thread.
 *
 * @todo The define HFL_OS_MAX_TASKS needs to be used, and the list documenting it completed.
 */
#define HFL_OS_MAX_TASKS HFL_MAX_AUTOMATION_TEST_THREADS + 3

/**
 * The maximum number of queus in the Framework.
 *
 * Two queues for each TE thread is needed, plus:
 * @li One for the Debug Manager.
 * @li One for the UI Manager.
 *
 * @todo The define HFL_OS_MAX_QUEUES needs to be used, and the list documenting it completed.
 */
#define HFL_OS_MAX_QUEUES (HFL_MAX_AUTOMATION_TEST_THREADS*2) + 3

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Thread Priorities. Currently not in active use.
 * @todo Use Thread Pririties andFind out if _00 is highest or lowest priority.
 */

typedef enum HFL_OS_ThreadPriority_tag
{
   eOS_Priority_lowest = 0,					/**< Lowest Thread Priority (reserved for Watchdog). */
   eOS_Priority_low,						/**< Low Thread Priority. */
   eOS_Priority_medium,						/**< Medium Thread Priority. */
   eOS_Priority_high,						/**< High Thread Priority. */
   eOS_Priority_highest,					/**< Highest Thread Priority (reserved for Watchdog). */
   eOS_LastPriority = eOS_Priority_highest	/**< Highest enumeration. */
} HFL_OS_ThreadPriorityT;

/**
 * Thread function entry point.
 *
 * @param[in,out] tParam Parameter passed to thread. Guaranteed to be able to be cast to void.
 *
 * @return Any value that the thread wants to return. Currently not in use. Guaranteed to be able to cast to void.
 */
typedef HFL_OS_ThreadReturnValue (*HFL_OS_ThreadFuncT)(HFL_OS_ThreadParam tParam);

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Function defintion to create a new thread.
 *
 * @param[out] pidThread       The Id of the thread. Must not be NULL (trusted assumption).
 * @param[in]  kstrThreadName  Name of thread. Can be NULL.
 * @param[in]  pfThreadMain    Pointer to thread main function. Must not be NULL (trusted assumption).
 * @param[in]  ThreadPriority  Thread priority from the priorities scale used by HFL_OS_ThreadPriorityT.
 * @param[in]  szStack         Thread stack size in bytes. Must not be 0 (trusted assumption).
 * @param[in]  pvParam         Parameter to pass to thread. May be NULL.
 *
 * @return A result of the #eHFLRT_Success if task was successfully created. On failure a result of type
 * @n #eHFLRT_Error_Param if the thread priority is invalid, or #eHFLRT_Error_Resource if task was not created for
 * any OS specific/resource reason.
 */
HFL_ResultT HFL_OS_Thread_Create(HFL_OS_ThreadIdT* pidThread, const char* kstrThreadName,
                                 HFL_OS_ThreadFuncT pfThreadMain, HFL_OS_ThreadPriorityT ThreadPriority,
                                 unsigned long szStack, void* pvParam);

/*--------------------------------------------------------------------------------------------------------------------*/

/**
 * Function defintion to destroy a created thread. Must be called for each created thread.
 * All internally allocated stack for the thread will be freed as a result of this call.
 *
 * @param[in] idThread The Id of a previously created thread.
 *
 * @return A result of the #eHFLRT_Success if thread was successfully destroyed. On failure a result of type
 * @n #eHFLRT_Error_Exists if the thread does not exist, or #eHFLRT_Error_Resource if thread could not be terminated
 * for any OS specific/resource reason.
 */
HFL_ResultT HFL_OS_Thread_WaitForTermination(HFL_OS_ThreadIdT idThread);

/*--------------------------------------------------------------------------------------------------------------------*/

/**
 * Function defintion to create a queue.
 *
 * @param[in]  szQueue     Queue size in number of max items.
 * @param[in]  szQueueItem Length of each queue item.
 * @param[out] phQueue     Pointer to store queue handle.
 *
 * @return A result of the #eHFLRT_Success if queue was successfully created. On failure a result of type
 * @n #eHFLRT_Error_Resource if queue was not created for any reason.
 */
HFL_ResultT HFL_OS_Queue_Create(unsigned long szQueue, int szQueueItem, unsigned long* phQueue);

/**
 * Write to a queue.
 *
 * @param[in] hQueue Queue handle.
 * @param[in] szData Length of data.
 * @param[in] pvData Data to write.
 *
 * @return A result of the #eHFLRT_Success if message was successfully sent. On failure a result of type:
 * @n #eHFLRT_Error_Exists if queue with this handle does not exist.
 * @n #eHFLRT_Error_Internal if internal errors prevented write from completing.
 */
HFL_ResultT HFL_OS_Queue_Write(unsigned long hQueue, int szData, void* pvData);

/**
 * Read from a queue.
 *
 * @param[in]  hQueue    Queue handle.
 * @param[in]  szDataMax Length of data.
 * @param[out] pvData    Data to read.
 *
 * @return A result of the #eHFLRT_Success if message was successfully sent. On failure a result of type:
 * @n #eHFLRT_Error_Exists if queue with this handle does not exist.
 * @n #eHFLRT_Error_Internal if internal errors prevented read from completing.
 */
HFL_ResultT HFL_OS_Queue_Read(unsigned long hQueue, int szDataMax, void* pvData);

/**
 * Report whether a queue is empty.
 *
 * @param[in]  hQueue    Queue handle.
 * @param[out] pbIsEmpty Indication whether queue is empty.
 *
 * @return A result of the #eHFLRT_Success if call succeeded (and pbIsEmpty was set to true/false).
 * On failure a result of type:
 * @n #eHFLRT_Error_Exists if queue with this handle does not exist.
 * @n #eHFLRT_Error_Param if input parameters were bad (NULL).
 */
HFL_ResultT HFL_OS_Queue_IsEmpty(unsigned long hQueue, bool* pbIsEmpty);

/*--------------------------------------------------------------------------------------------------------------------*/

/**
 * Create a semaphore.
 *
 * @param[out] psem         Semaphore handle.
 * @param[in]  InitialValue Initial value of semaphore.
 *
 * @return A result of the #eHFLRT_Success if semaphore was successfully created. On failure a result of type
 * @n #eHFLRT_Error_Resource if semaphore was not created for any reason.
 */
HFL_ResultT HFL_OS_Semaphore_Create(HFL_OS_SemaphoreT* psem, int InitialValue);

/**
 * Function defintion to wait for a semaphore.
 *
 * @param[in,out] psem Semaphore handle.
 *
 * @return A result of the #eHFLRT_Success if semaphore was successfully waited for. On failure a result of type
 * @n #eHFLRT_Error_Parameter if the semaphore is invalid.
 * @n #eHFLRT_Error_Internal if operation failed.
 */
HFL_ResultT HFL_OS_Semaphore_Wait(HFL_OS_SemaphoreT* psem);

/**
 * Function defintion to post a semaphore.
 *
 * @param[in,out] psem Semaphore handle.
 *
 * @return A result of the #eHFLRT_Success if semaphore was successfully posted. On failure a result of type
 * @n #eHFLRT_Error_Parameter if the semaphore is invalid.
 * @n #eHFLRT_Error_Internal if operation failed.
 */
HFL_ResultT HFL_OS_Semaphore_Post(HFL_OS_SemaphoreT* psem);

/**
 * Function defintion to destroy a semaphore.
 *
 * @param[in] psem Semaphore handle.
 *
 * @return A result of the #eHFLRT_Success if semaphore was successfully destroyed. On failure a result of type
 * @n #eHFLRT_Error_Parameter if the semaphore is invalid.
 * @n #eHFLRT_Error_Internal if operation failed.
 */
HFL_ResultT HFL_OS_Semaphore_Destroy(HFL_OS_SemaphoreT* psem);

/**
 * Wait for or semaphore with timeout.
 *
 * @param[in] psem   Semaphore handle.
 * @param[in] WaitUs Microseconds to wait.
 *
 * @todo HFL_OS_Semaphore_TimedWait should have an error code specifying that operation timed out to distinguish
 *       this from a 'real' error.
 * 
 * @return A result of the #eHFLRT_Success if semaphore was successfully waited for. On failure a result of type
 * @n #eHFLRT_Error_Parameter if the semaphore is invalid.
 * @n #eHFLRT_Error_Internal if operation failed or if wait timed out.
 */

//HFL_ResultT HFL_OS_Semaphore_TimedWait(HFL_OS_SemaphoreT* psem, uint32_t WaitUs);

/*--------------------------------------------------------------------------------------------------------------------*/

/**
 * Get system time in milleseconds.
 *
 * @return system clock time.
 */
unsigned long HFL_OS_GetTimeInMilliSeconds(void);

/**
 * Suspend task execution for required number of miliseconds.
 *
 * @param[in] Delay Delay required in miliseconds.
 */
void HFL_OS_TimeDelayMilliSeconds(unsigned long Delay);

/*--------------------------------------------------------------------------------------------------------------------*/

/**
 * Function defintion to close a socket. Value returned form call to socket() can safely be used as argument for this function 
 *  .
 *
 * @param[in]  socket socket identificator
 *
 * @return A result of the #eHFLRT_Success if socket was successfully closed. On failure a result of type
 * @n #eHFLRT_Error_Resource if socket was not closed for any reason.
 */
HFL_ResultT HFL_OS_Socket_Close(HFL_OS_SocketIdT Socket);

#endif /* #ifndef HFL_OS_H. */

/*
 * EOF.
 */
