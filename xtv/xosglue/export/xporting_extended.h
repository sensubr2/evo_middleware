/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Extended for xporting.h. this extended is only for Hermes STB.
  The purpose of this API is to support IP stack (from media highway).

  ===========================================================================

\*****************************************************************************/

#ifndef _XPORTING_EXTENDED_H_
#define _XPORTING_EXTENDED_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/**************************************************
 *    X_NDS_OS_CreateProcessWithArgs
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbreviation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *			   argv					- arguments for the main function of the created task.	
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in bytes
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if task was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 */

int X_NDS_OS_CreateProcessWithArgs (
							 char		             *process_abbreviation,
                             X_NDS_OS_MAIN_FUNCTION  *task_main_function,
							 void					 *argv,
                             int			         priority_index,
                             unsigned long           stack_size,
                             unsigned long           queue_size,
                             int				     queue_item_size,
                             unsigned long           *process_handle);

/**************************************************
 *   X_NDS_OS_CreateSemaphoreExtended
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle.
 * Semaphores that are created using this API can be destroyed.
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *        
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphoreExtended (void **sem_handle, int  init_val);

/**************************************************
 *   X_NDS_OS_DestroySemaphoreExtended
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to destroyed semaphore.
 *        
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully destroyed
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not destroyed for any reason.
 */
int X_NDS_OS_DestroySemaphoreExtended (void *sem_handle);

#endif /* _XPORTING_EXTENDED_H_ */
