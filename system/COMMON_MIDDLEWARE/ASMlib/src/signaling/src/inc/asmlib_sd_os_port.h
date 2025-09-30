/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup sd_os_port sd_os_port
 * @{
 */
/**
 * 
 * @file   sd_os_port.h
 * @author Keren Tal
 * @date   Tue Dec  9 19:55:45 2008
 * 
 * @brief porting layer for OS functions 
 */

#ifndef SD_OS_PORT_H
#define SD_OS_PORT_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "asmlib_sd.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
/* SIVA => To resolve asmlib_sd_os_port.h:198:2: error: unknown type name 'sem_t'*/
#include <semaphore.h>

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

typedef SYSTEMITC_API_QUEUE SD_QUEUE_HANDLE;

/* definition of the thread entry function */
typedef void *(*SD_OS_PORT_THREAD_START_FUNC)(void *p_arg);

/* illegal thread handle */
#define SD_OS_PORT_ILLEGAL_THREAD_HANDLE 0xFFFFFFFF

/* SD threads types */
typedef enum _SD_OS_PORT_THREAD_TYPE
{
    E_SD_OS_PORT_THREAD_TYPE_INVALID,

    E_SD_OS_PORT_THREAD_TYPE_REACTOR,
    E_SD_OS_PORT_THREAD_TYPE_CLIENT_NFY,
	E_SD_OS_PORT_THREAD_TYPE_PLAYBACK,
	E_SD_OS_PORT_THREAD_TYPE_RECORD,

    E_SD_OS_PORT_THREAD_TYPE_LAST
} SD_OS_PORT_THREAD_TYPE;


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Init OS module 
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
SYSTEM_STATUS SD_OS_PORT_Init(SYSTEMCONFIG_HANDLE	cfg_handle);

/** 
 * @brief Terminate module
 * @pre SD_OS_PORT_Init
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
SYSTEM_STATUS SD_OS_PORT_Term(void);

/** 
 * @brief Create new thread in the OS
 * 
 * @param p_thread_name thread name
 * @param thread_start_func pointer to thread main function
 * @param thread_type SD type of thread
 * @param p_msg_q_handle handle to message queue of thread
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_OS_PORT_GetThreadID
 */
SYSTEM_STATUS SD_OS_PORT_CreateThread(
     const char                         *p_thread_name,
     SD_OS_PORT_THREAD_START_FUNC  thread_start_func,
     SD_OS_PORT_THREAD_TYPE        thread_type,
	 uint32_t							msgSize,
     SD_QUEUE_HANDLE               *p_msg_q_handle,
    	SYSTEMUTIL_CTX_Context		*ContextHandle,
    	SYSTEMUTIL_THR_Thread_t		*ThreadT);

/** 
 * @brief Destroy thread in the OS
 * 
 * @param p_msg_q_handle handle to message queue of thread
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_OS_PORT_GetThreadID
 */
SYSTEM_STATUS SD_OS_PORT_DestroyThread(const SD_QUEUE_HANDLE *p_msg_q_handle,
											   const SYSTEMUTIL_THR_Thread_t *ThreadT,
											   const SYSTEMUTIL_CTX_Context  *ContextHandle);

/** 
 * @brief Get the ID of an existing thread
 * @pre SD_OS_PORT_CreateThread
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_OS_PORT_CreateThread
 */
uint32_t SD_OS_PORT_GetThreadID(void);

/** 
 * @brief Send message to threas queue
 * @pre SD_OS_PORT_CreateThread
 * 
 * @param thread_handle handle to thread's queue
 * @param p_msg pointer to message to send
 * @param msg_size message size
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, long 
 * @sa SD_OS_PORT_GetMessage
 */
SYSTEM_STATUS SD_OS_PORT_SendMessage(
     const SD_QUEUE_HANDLE  *thread_handle, 
     const void     *p_msg,
     uint32_t    msg_size);

/** 
 * @brief Get message from thread's queue
 * @pre SD_OS_PORT_CreateThread
 * 
 * @param thread_handle handle to thread's queue
 * @param p_msg pointer to message to send
 * @param msg_size message size
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, long 
 * @sa SD_OS_PORT_SendMessage
 */
SYSTEM_STATUS SD_OS_PORT_GetMessage(
	SD_QUEUE_HANDLE  *thread_handle,
     void     *p_msg,
     uint32_t  msg_size);
    
/** 
 * @brief Create a semaphore in the OS
 * 
 * @param pmutex handle to created semaphore
 * @param init_val 0 - locked, 1 - free
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate 
 * @sa SD_OS_PORT_DestroySemaphore
 */
SYSTEM_STATUS SD_OS_PORT_CreateSemaphore(
	sem_t *pmutex,
    uint32_t    init_val);

/** 
 * @brief Destroy a semaphore 
 * @pre SD_OS_PORT_CreateSemaphore
 * 
 * @param pmutex handle to semaphore to destroy
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate 
 * @sa SD_OS_PORT_CreateSemaphore
 */
SYSTEM_STATUS SD_OS_PORT_DestroySemaphore(
	sem_t *pmutex);

/** 
 * @brief Acquire semaphore
 * @pre SD_OS_PORT_CreateSemaphore
 * 
 * @param pmutex semaphore handle to acquire
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, long
 * @sa SD_OS_PORT_ReleaseSemaphore, SD_OS_PORT_CreateSemaphore
 */
SYSTEM_STATUS SD_OS_PORT_AcquireSemaphore(
	sem_t *pmutex);

/** 
 * @brief Release semaphore
 * @pre SD_OS_PORT_CreateSemaphore
 * 
 * @param pmutex semaphore handle to acquire
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, long
 * @sa SD_OS_PORT_AcquireSemaphore, SD_OS_PORT_CreateSemaphore
 */
SYSTEM_STATUS SD_OS_PORT_ReleaseSemaphore(
	sem_t *pmutex);

/** 
 * @brief Returns a handle to the DSD memory pool
 * 
 * @return handle to the DSD memory pool
 * 
 * @temporal synchronous, immediate 
 */
MEMMAN_API_MemoryPoolHandle *GetDsdMemoryPoolHandle(void);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_OS_PORT_H */

/** @} end addtogroup sd_os_port
 */


