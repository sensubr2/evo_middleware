/******************************************************/
/* DMV_UCOS.C File - OS Porting Layer for DMV UCOS OS */
/* ---------------                                    */
/******************************************************/


#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "ucos.h"
#include <nds_includes.h>

#if defined (ST20)
#	include "ucst20.h"
#	define	OSEnterCritical OS_ENTER_CRITICAL
#	define	OSExitCritical	OS_EXIT_CRITICAL
#else
	extern void OSEnterCritical (void);
	extern void OSExitCritical (void);
#endif



/* XOSGLUE is made dependent on xdebug to avoid duplicating assert code*/
//XDEBUG_DEFINE_FILE_INFO (E_XOS_FILE_ID_XPORTING, "x_dmv_os.c");
#define _FILE_NAME_		"Jungo_x_nds_if"

/* at the moment printing during task creation causes problems ... */
#define X_NDS_OS_PRINT

#define X_NDS_OS_TICKS_PER_SECOND (100)


#define JUNGO_STACK_SIZE 65536
static unsigned long JungoTaskStack[JUNGO_STACK_SIZE/4];


/**************************************************
 *    X_NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 **************************************************
 * Parameters  process_abbrivation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in bytes
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  X_OK - if task was successfully created
 *  X_ERROR               - if task was not created for any reason.
 */
int X_NDS_OS_CreateProcess (char                  *process_abbrivation,
							X_NDS_OS_MAIN_FUNCTION  *task_main_function,
							int                   priority_index,
							unsigned long         stack_size,
							unsigned long         queue_size,
							int                   queue_item_size,
							unsigned long         *process_handle)
{

	int j;
	int free_slot;
	int call_rslt;
    static int offset =0;


		call_rslt = OSAddTask (task_main_function, priority_index,
		                       &(JungoTaskStack[offset]),
		                       (unsigned short) stack_size);

        offset += (stack_size/4);

#ifdef X_NDS_OS_DEBUG
            {
                char prn_buf[128];

                    sprintf ( prn_buf, "X_NDS_OS_CreateProcess: abbr=%s, slot=%08X, priority=%d, stat=%d \n",
                            g_tasks[free_slot].process_abbrivation, free_slot,
                            priorities[priority_index], call_rslt );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
            }
#endif

		if (call_rslt != OS_NO_ERR)
		{
			assert(0);

			return (-1);
		}

		*process_handle = priority_index;

		return X_NDS_OS_STATUS_OK;
}


/**************************************************
 *   X_NDS_OS_CreateSemaphore
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************
 *  Return values:
 *  STATUS_OK    - if semaphore was successfully created
 *  STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	int result;

	*sem_handle = OSSemCreate ((unsigned short)init_val);

#ifdef X_NDS_OS_DEBUG
	{
		char prn_buf[128];
		sprintf ( prn_buf, "X_NDS_OS_CreateSemaphore: sem_handle=%p \n", *sem_handle);
		X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
	}
#endif


	if (*sem_handle == (OS_EVENT *)0)
		result = X_NDS_OS_STATUS_FAIL;
	else
		result = X_NDS_OS_STATUS_OK;

	return ( result );
}


/**************************************************
 *   X_NDS_OS_Release_Semaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  STATUS_OK    - on success.
 *  STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
    if (sem_handle)
    {
	return (OSSemPost (sem_handle));
}
    else
    {
        CoreDebug ("FATAL> X_NDS_OS_ReleaseSemaphore() got a (null)\n");
        return OK;
    }
}


/**************************************************
 *   X_NDS_OS_Request_Semaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  STATUS_OK    - on success.
 *  STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	unsigned char stat;

    if (sem_handle)
    {
	OSSemPend(sem_handle, 0, &stat);
    }
    else
    {
    	CoreDebug ("FATAL> X_NDS_OS_RequestSemaphore() got a (null)\n");
    }

	return ( stat );
}



int X_NDS_OS_RequestSemaphoreWithTimeout (void *sem_handle, unsigned long timeout)
{
    unsigned char stat = X_NDS_OS_STATUS_TIMEOUT;

    if (sem_handle)
    {
	OSSemPend(sem_handle, timeout, &stat);
        /*TODO: check if our assumption regarding the timeout error code is
         correct.*/
        if (stat == 10)
            return X_NDS_OS_STATUS_TIMEOUT;
    }
    else
    {
        CoreDebug ("FATAL> X_NDS_OS_RequestSemaphoreWithTimeout() got a (null)\n");
    }
	return ( stat );
}

/**************************************************
 *   X_NDS_OS_Enter_Critical, X_NDS_OS_Exit_Critical
 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */
void X_NDS_OS_Enter_Critical (void)
{
	OSEnterCritical ();
}

void X_NDS_OS_Exit_Critical (void)
{
	OSExitCritical ();
}


/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Time_Tick_Per_Sec (void)
{
  return (X_NDS_OS_TICKS_PER_SECOND);

}


/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void X_NDS_OS_Time_Delay (unsigned long delay)
{
	OSTimeDly ((unsigned short)delay);
}


/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Get_Time_In_Ticks (void)
{
	return ( OSTimeGet() );
}




/**************************************************
 *   X_NDS_OS_Get_Task_Handle
 **************************************************
 * Returns the task id of the current process
 * or 0 if the operating system does not support
 * task ID determination
 *
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Get_Task_Handle (void)
{
	unsigned long UL_TaskHandle = 0;

	UL_TaskHandle = OSGetTaskID();
	return UL_TaskHandle;
}

