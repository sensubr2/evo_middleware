
#include <windows.h>

#include "XtvPorting.h"
#include "portwin.h"

#include "mem_man.h"

static CRITICAL_SECTION crts;
static int number_processes = 0;

static int priority_map[] = 
{
	THREAD_PRIORITY_ABOVE_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_NORMAL,
	THREAD_PRIORITY_BELOW_NORMAL
};

extern unsigned short NdcOsTicksPerSecond;

/*
 * System dependent functions
 */

/**************************************************
 *    NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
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
 *  NDS_OS_STATUS_OK    - if task was successfully created
 *  NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 */

int NDS_OS_CreateProcess (		char							*process_abbrivation,
										NDS_OS_MAIN_FUNCTION		*task_main_function,
										int							priority_index,
										unsigned long				stack_size,
										unsigned long				queue_size,
										int							queue_item_size,
										unsigned long				*process_handle)
{
	PORTPROCESS *tmp;

	if ( priority_index >= ( sizeof(priority_map) / sizeof(priority_map[0]) ) )
	{
		return ( NDS_OS_STATUS_FAIL );
	}

	tmp = (PORTPROCESS *)core_malloc ( strlen(process_abbrivation) + sizeof(PORTPROCESS) );

	if ( !tmp )
	{
		return ( NDS_OS_STATUS_FAIL );
	}

	strcpy ( tmp->proc_name, process_abbrivation );

	tmp->proc = CreateThread((LPSECURITY_ATTRIBUTES) NULL,
					(DWORD) (2 * stack_size),
					(LPTHREAD_START_ROUTINE) task_main_function,
					(LPVOID) 0,
					(DWORD) CREATE_SUSPENDED,
					&(tmp->proc_id) );

	SetThreadPriority ( tmp->proc, priority_map[priority_index] );
	ResumeThread ( tmp->proc );

	tmp->queue_size = queue_size;
	tmp->queue_item_size = queue_item_size;
	tmp->queue_head = 0;
	tmp->queue_tail = 0;

	if ( queue_size )
	{
		tmp->queue = core_malloc ( queue_size * queue_item_size );

		tmp->queue_handle = CreateSemaphore ( NULL, 0, queue_size, NULL );
	}

	*process_handle = (unsigned long) tmp;

	++number_processes;

	return ( NDS_OS_STATUS_OK );

}
									  
/**************************************************
 *   NDS_OS_Send_Message
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
	return ( NDS_OS_Send_MessageEx (process_handle, &message, sizeof(unsigned long)) );
}

/**************************************************
 *   NDS_OS_Get_Message
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int NDS_OS_Get_Message  (unsigned long process_handle, unsigned long *message)
{
	return ( NDS_OS_Get_MessageEx (process_handle, message, sizeof(unsigned long)) );
}
									  
 /**************************************************
 *   NDS_OS_Send_MessageEx
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
	PORTPROCESS *tmp;
	char *q_item;

	tmp = (PORTPROCESS *)process_handle;
	
	if ( tmp ) {

		q_item = (char *) tmp->queue;

		q_item += (tmp->queue_item_size * tmp->queue_tail);
	
		if ( item_size > tmp->queue_item_size )
		{
			return ( NDS_OS_STATUS_FAIL );
		}

		memcpy(q_item, item, item_size);
		
		++tmp->queue_tail;
		
		if ( tmp->queue_tail >= tmp->queue_size )
		{
			tmp->queue_tail = 0;
		}

		ReleaseSemaphore ( tmp->queue_handle, 1, NULL );
	
		return ( NDS_OS_STATUS_OK );
	
	}
	else
	{
		return ( NDS_OS_STATUS_FAIL );
	}


}

/**************************************************
 *   NDS_OS_Get_MessageEx
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{

	PORTPROCESS *tmp;
	char *q_item;

	tmp = (PORTPROCESS *)process_handle;
	
	if ( tmp ) {

		if ( tmp->queue_item_size > max_len )
		{
			return ( NDS_OS_STATUS_FAIL );
		}

		WaitForSingleObject(tmp->queue_handle, INFINITE);

		q_item = (char *) tmp->queue;

		q_item += (tmp->queue_item_size * tmp->queue_head);
	
		memcpy(item, q_item, tmp->queue_item_size);

		++tmp->queue_head;

		if ( tmp->queue_head >= tmp->queue_size )
		{
			tmp->queue_head = 0;
		}

		return ( NDS_OS_STATUS_OK );
	
	}
	else
	{
		return ( NDS_OS_STATUS_FAIL );
	}

}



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
	*sem_handle = CreateSemaphore ( NULL, init_val, 999999, NULL );

	if ( !*sem_handle )
	{
		return ( NDS_OS_STATUS_FAIL );
	}
	else
	{
		return ( NDS_OS_STATUS_OK );
	}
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
	if ( ReleaseSemaphore ( (HANDLE) sem_handle, 1, NULL ) )
	{
		return ( NDS_OS_STATUS_OK );
	}
	else
	{
		return ( NDS_OS_STATUS_FAIL );
	}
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
	WaitForSingleObject ( (HANDLE) sem_handle, INFINITE );

	return ( NDS_OS_STATUS_OK );

}


/**************************************************
 *   NDS_OS_Enter_Critical, NDS_OS_Exit_Critical
 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */
void   NDS_OS_Enter_Critical (void)
{
	static int first_time = 0;

	if ( !first_time )
	{
		InitializeCriticalSection(&crts);
		first_time = 1;		
	}

	EnterCriticalSection ( &crts );
}

void   NDS_OS_Exit_Critical (void)
{
	LeaveCriticalSection ( &crts );
}


/**************************************************
 *   NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  NDS_OS_Time_Tick_Per_Sec (void)
{
	return ( 1000 ); /*NdcOsTicksPerSecond );*/
}

/**************************************************
 *   NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void   NDS_OS_Time_Delay (unsigned long delay)
{
	Sleep(delay);
}

/**************************************************
 *   NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  NDS_OS_Get_Time_In_Ticks (void)
{
	return ( (unsigned long)GetTickCount() );
}


/* Extended portion for XSI engine timer service implementation */

/**************************************************
 *   NDS_OS_Create_Timer_Object
 **************************************************
 * Creates new timer object.
 **************************************************
 * Parameters: none
 **************************************************
 */
void *NDS_OS_Create_Timer_Object(void)
{
	HANDLE obj;
	
	obj = CreateEvent ( (LPSECURITY_ATTRIBUTES) 0, FALSE, FALSE, (LPCTSTR) 0);

	return ( (void *) obj );
}

/**************************************************
 *   NDS_OS_Get_Time_In_Mseconds
 **************************************************
 * Returns current number of miliseconds since 
 * the system startup. Wraps around every 49.7 days.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long NDS_OS_Get_Time_In_Mseconds(void)
{
	return ( (unsigned long) GetTickCount() );
}

/**************************************************
 *   NDS_OS_Wait_On_Timer_Object
 **************************************************
 * Waits for requested period of time on specified
 * timer object.
 **************************************************
 * Parameters: timer object id and requested time
 **************************************************
 */
int NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period)
{
	DWORD time, stat;

	if ( period == NDS_OS_TIMER_WAIT_FOREVER )
		time = INFINITE;
	else
		time = (DWORD)period;

	stat = WaitForSingleObject((HANDLE) tobj, time);

	if ( stat == WAIT_TIMEOUT )
		return ( NDS_OS_STATUS_OK );
	else
		return ( NDS_OS_STATUS_FAIL );
}

/**************************************************
 *   NDS_OS_Abort_Timer_Object
 **************************************************
 * Terminates waiting on specified timer object.
 **************************************************
 * Parameters: timer object id and requested time
 **************************************************
 */
int NDS_OS_Abort_Timer_Object(void *tobj)
{

	if ( SetEvent((HANDLE) tobj) )
		return ( NDS_OS_STATUS_OK );
	else
		return ( NDS_OS_STATUS_FAIL );
}

unsigned long NDS_OS_Get_Task_Handle()
{
	return GetCurrentThreadId();
}
