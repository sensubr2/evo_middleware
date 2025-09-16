
/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Header file for test auxiliaries. Test auxiliaries are functions
  intended to be used by test software on top of XTVFS APIs. 
  This file gives infrastructures for tests to use multi threads in MOR & Fusion.
  In MOR we could use porting layer but we experienced problem with waiting 
  for threads to finish.

  ===========================================================================
  VSS file:    $Workfile: multi_threads_auxiliaries.h $    $Revision: 1 $
  VSS last change:    $Author: nditur $    $Date: 27/9/2012 08:00 $   
  
\*****************************************************************************/

#ifndef H_MULTI_THREADS_AUXILIARIES
#define H_MULTI_THREADS_AUXILIARIES

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include <pthread.h> 

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/**********************************************\
DEFINITIONS
\**********************************************/
typedef void (X_NDS_OS_MAIN_FUNCTION)(void*); 

typedef struct {
  unsigned long queue_size;
  int queue_item_size;

  char ** queue ; 
  unsigned int queue_head ; 
  unsigned int queue_count ; 

  pthread_mutex_t mutex;
  pthread_cond_t wait ; 

} p_msq_t ; 

typedef struct{
  pthread_mutex_t mutex;
  pthread_cond_t wait ; 
  int semval ; 
} p_sema_t ; 


/**********************************************\
Function Prototypes
\**********************************************/
/**************************************************
 *	  MTTSTAUX_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbrivation	- Identifier of process
 *			   task_main_function	- Pointer to verifier task main function
 *									   If in used OS task entry point has another
 *									   format porting implementation has to create glue
 *									   that calls this function.
 *			   priority_index		- index of priority allows to avoid dependents of verifier
 *									   from the priorities scale used by OS.
 *			   stack_size			- stack_size in bytes
 *			   queue_size			- queue size in number of items.
 *			   queue_item_size		- length of each queue item.
 *			   process_handle		- pointer memory to store process handle.
 *
 **************************************************
 *	Return values:
 *	MTTSTAUX_STATUS_OK	  - if task was successfully created
 *	MTTSTAUX_STATUS_FAIL  - if task was not created for any reason.
 */
int MTTSTAUX_CreateProcess (
		char                  *process_abbrivation,
		X_NDS_OS_MAIN_FUNCTION  *task_main_function,
		int                   priority_index,
		unsigned long         stack_size,
		unsigned long         queue_size,
		int                   queue_item_size,
		unsigned long         *process_handle);

/**************************************************
 *   MTTSTAUX_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  MTTSTAUX_STATUS_OK    - on success.
 *  MTTSTAUX_STATUS_FAIL  - if semaphore handle is invalid.
 */
int MTTSTAUX_RequestSemaphore (void *sem_handle);

/**************************************************
 *   MTTSTAUX_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  MTTSTAUX_STATUS_OK    - on success.
 *  MTTSTAUX_STATUS_FAIL  - if semaphore handle is invalid.
 */
int MTTSTAUX_ReleaseSemaphore (void *sem_handle);

#endif /* H_MULTI_THREADS_AUXILIARIES*/
