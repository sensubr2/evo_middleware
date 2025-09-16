#ifndef PUSHSEM_H
#define PUSHSEM_H

typedef void* PushSem;

/**************************************************
 *   PushSemCreate
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************
 *  Return values:
 *  1    - if semaphore was successfully created
 *  0  - if semaphore was not created for any reason.
 */
int PushSemCreate(PushSem *psemHandle);
/**************************************************
 *   PushSemRelease
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  1    - on success.
 *  0  - if semaphore handle is invalid.
 */
int PushSemRelease (PushSem sem_handle);

/**************************************************
 *   PushSemRequest
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  1    - on success.
 *  0  - if semaphore handle is invalid.
 */
int PushSemRequest (PushSem sem_handle);


#endif /* PUSHSEM_H */

