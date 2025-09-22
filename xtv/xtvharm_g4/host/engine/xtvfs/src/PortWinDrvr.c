
#include <wdm.h>

#include "XtvPorting.h"
//#include "portwin.h"

#define NDS_MAX_SEM	20
static KSEMAPHORE	NDS_sem[NDS_MAX_SEM];
static int lastsem=0;

/**************************************************
 *   NDS_OS_CreateSemaphore
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	if (lastsem >= NDS_MAX_SEM) 
	   return NDS_OS_STATUS_FAIL;
 
	KeInitializeSemaphore(&NDS_sem[lastsem], init_val, 10);
    *sem_handle = &NDS_sem[lastsem++];

	return ( NDS_OS_STATUS_OK );
}


/**************************************************
 *   NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	KeReleaseSemaphore((PRKSEMAPHORE)  sem_handle, 0, 1, 0);
	return ( NDS_OS_STATUS_OK );
}


/**************************************************
 *   NDS_OS_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int NDS_OS_RequestSemaphore (void *sem_handle)
{
	KPROCESSOR_MODE mode = ExGetPreviousMode();
	KeWaitForSingleObject ( sem_handle, mode, KernelMode, FALSE, 0);

	return ( NDS_OS_STATUS_OK );

}

unsigned long NDS_OS_Get_Task_Handle()
{
	return 0; //GetCurrentThreadId();
}

int NDS_OS_Print10(char* format, V10 parm)
{
			KdPrint (( 
				format, 
				parm[0], parm[1], parm[2], parm[3], parm[4], 
				parm[5], parm[6], parm[7], parm[8], parm[9] ));
		return 0;

}


