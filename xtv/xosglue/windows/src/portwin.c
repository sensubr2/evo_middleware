/*igadiyan: for gcc compiler*/
#ifdef _MSC_VER
#include <windows.h>
#endif

#include "xosglue_defs.h"
#include "porting.h"
#include "xporting.h"
#include "portwin.h"

#include "mem_man.h"

XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("portwin.c", XOSGLUE_COMP)

static CRITICAL_SECTION crts;
static int number_processes = 0;

const static int priority_map[] = 
{
   X_NDS_OS_PRIORITY_LEVEL_00,
   X_NDS_OS_PRIORITY_LEVEL_01,
   X_NDS_OS_PRIORITY_LEVEL_02,
   X_NDS_OS_PRIORITY_LEVEL_03,
   X_NDS_OS_PRIORITY_LEVEL_04,
   X_NDS_OS_PRIORITY_LEVEL_05,
   X_NDS_OS_PRIORITY_LEVEL_06,
   X_NDS_OS_PRIORITY_LEVEL_07,
   X_NDS_OS_PRIORITY_LEVEL_08,
   X_NDS_OS_PRIORITY_LEVEL_09,
   X_NDS_OS_PRIORITY_LEVEL_10,
   X_NDS_OS_PRIORITY_LEVEL_11,
   X_NDS_OS_PRIORITY_LEVEL_12,
   X_NDS_OS_PRIORITY_LEVEL_13,
   X_NDS_OS_PRIORITY_LEVEL_14,
   X_NDS_OS_PRIORITY_LEVEL_15,
   X_NDS_OS_PRIORITY_LEVEL_16,
   X_NDS_OS_PRIORITY_LEVEL_17,
   X_NDS_OS_PRIORITY_LEVEL_18,
   X_NDS_OS_PRIORITY_LEVEL_19,
   X_NDS_OS_PRIORITY_LEVEL_20,
   X_NDS_OS_PRIORITY_LEVEL_21,
   X_NDS_OS_PRIORITY_LEVEL_22,
   X_NDS_OS_PRIORITY_LEVEL_23,
   X_NDS_OS_PRIORITY_LEVEL_24,
   X_NDS_OS_PRIORITY_LEVEL_25,
   X_NDS_OS_PRIORITY_LEVEL_26,
   X_NDS_OS_PRIORITY_LEVEL_27,
   X_NDS_OS_PRIORITY_LEVEL_28,
   X_NDS_OS_PRIORITY_LEVEL_29,
   X_NDS_OS_PRIORITY_LEVEL_30,
   X_NDS_OS_PRIORITY_LEVEL_31,
   X_NDS_OS_PRIORITY_LEVEL_32,
   X_NDS_OS_PRIORITY_LEVEL_33,
   X_NDS_OS_PRIORITY_LEVEL_34,
   X_NDS_OS_PRIORITY_LEVEL_35,
   X_NDS_OS_PRIORITY_LEVEL_36,
   X_NDS_OS_PRIORITY_LEVEL_37,
   X_NDS_OS_PRIORITY_LEVEL_38,
   X_NDS_OS_PRIORITY_LEVEL_39,
   X_NDS_OS_PRIORITY_LEVEL_40,
   X_NDS_OS_PRIORITY_LEVEL_41,
   X_NDS_OS_PRIORITY_LEVEL_42,
   X_NDS_OS_PRIORITY_LEVEL_43,
   X_NDS_OS_PRIORITY_LEVEL_44,
   X_NDS_OS_PRIORITY_LEVEL_45,
   X_NDS_OS_PRIORITY_LEVEL_46,
   X_NDS_OS_PRIORITY_LEVEL_47,
   X_NDS_OS_PRIORITY_LEVEL_48,
   X_NDS_OS_PRIORITY_LEVEL_49,
   X_NDS_OS_PRIORITY_LEVEL_50,
   X_NDS_OS_PRIORITY_LEVEL_51,
   X_NDS_OS_PRIORITY_LEVEL_52,
   X_NDS_OS_PRIORITY_LEVEL_53,
   X_NDS_OS_PRIORITY_LEVEL_54,
   X_NDS_OS_PRIORITY_LEVEL_55,
   X_NDS_OS_PRIORITY_LEVEL_56,
   X_NDS_OS_PRIORITY_LEVEL_57,
   X_NDS_OS_PRIORITY_LEVEL_58,
   X_NDS_OS_PRIORITY_LEVEL_59,
   X_NDS_OS_PRIORITY_LEVEL_60,
   X_NDS_OS_PRIORITY_LEVEL_61,
   X_NDS_OS_PRIORITY_LEVEL_62,
   X_NDS_OS_PRIORITY_LEVEL_63,
   X_NDS_OS_PRIORITY_LEVEL_64,
   X_NDS_OS_PRIORITY_LEVEL_65,
   X_NDS_OS_PRIORITY_LEVEL_66,
   X_NDS_OS_PRIORITY_LEVEL_67,
   X_NDS_OS_PRIORITY_LEVEL_68,
   X_NDS_OS_PRIORITY_LEVEL_69,
   X_NDS_OS_PRIORITY_LEVEL_70,
   X_NDS_OS_PRIORITY_LEVEL_71,
   X_NDS_OS_PRIORITY_LEVEL_72,
   X_NDS_OS_PRIORITY_LEVEL_73,
   X_NDS_OS_PRIORITY_LEVEL_74,
   X_NDS_OS_PRIORITY_LEVEL_75,
   X_NDS_OS_PRIORITY_LEVEL_76,
   X_NDS_OS_PRIORITY_LEVEL_77,
   X_NDS_OS_PRIORITY_LEVEL_78,
   X_NDS_OS_PRIORITY_LEVEL_79,
   X_NDS_OS_PRIORITY_LEVEL_80,
   X_NDS_OS_PRIORITY_LEVEL_81,
   X_NDS_OS_PRIORITY_LEVEL_82,
   X_NDS_OS_PRIORITY_LEVEL_83,
   X_NDS_OS_PRIORITY_LEVEL_84,
   X_NDS_OS_PRIORITY_LEVEL_85,
   X_NDS_OS_PRIORITY_LEVEL_86,
   X_NDS_OS_PRIORITY_LEVEL_87,
   X_NDS_OS_PRIORITY_LEVEL_88,
   X_NDS_OS_PRIORITY_LEVEL_89,
   X_NDS_OS_PRIORITY_LEVEL_90,
   X_NDS_OS_PRIORITY_LEVEL_91,
   X_NDS_OS_PRIORITY_LEVEL_92,
   X_NDS_OS_PRIORITY_LEVEL_93,
   X_NDS_OS_PRIORITY_LEVEL_94,
   X_NDS_OS_PRIORITY_LEVEL_95,
   X_NDS_OS_PRIORITY_LEVEL_96,
   X_NDS_OS_PRIORITY_LEVEL_97,
   X_NDS_OS_PRIORITY_LEVEL_98,
   X_NDS_OS_PRIORITY_LEVEL_99
};
PORTPROCESS X_NDS_task[X_NDS_MAX_TASK];
extern unsigned short NdcOsTicksPerSecond;
int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len);
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size);
/*
 * System dependent functions
 */

/**************************************************
 *    X_NDS_OS_CreateProcess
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
static DWORD WINAPI X_Default_main_function(void *data)
{
	XDEBUG_DEFINE_FUNC("X_Default_main_function")
	int slot = (int)data;

	X_NDS_task[ slot ].stack_base_addrs = (unsigned long)&slot;

	X_NDS_OS_ReleaseSemaphore( g_sem_handle );

	X_NDS_task[ slot ].task_main_function( data );
	return 1;
}

int X_NDS_OS_CreateProcess (char					*process_abbreviation,
							X_NDS_OS_MAIN_FUNCTION	*task_main_function,
							int						priority_index,
							unsigned long			stack_size,
							unsigned long			queue_size,
							int						queue_item_size,
							unsigned long			*process_handle)
{
	XDEBUG_DEFINE_FUNC("X_NDS_OS_CreateProcess")
	int	free_slot = -1;
	int j;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

	for( j = 0; j < sizeof (X_NDS_task) / sizeof (X_NDS_task[0]); j++ )
	{
		if( X_NDS_task[ j ].status == NDS_FREE )
		{
			free_slot = j;
			break;
		}
	}

	if( free_slot == -1 )
	{
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
		return X_NDS_OS_STATUS_FAIL;
	}

	/* for compilers that may optimize away variables that are not used */
	if( 0 == version_str ) return -1;

	strcpy( X_NDS_task[ free_slot ].process_abbreviation, process_abbreviation );
	
	X_NDS_task[ free_slot ].task_main_function = task_main_function;
	X_NDS_task[ free_slot ].stack_size = 2 * stack_size;

	XDEBUG_EXTBEFORE_2( 0u, "CreateThread call, stack_size = %d, free_slot = %d",
						X_NDS_task[ free_slot ].stack_size, free_slot );
	X_NDS_task[ free_slot ].proc = CreateThread((LPSECURITY_ATTRIBUTES) NULL,
									(DWORD)X_NDS_task[ free_slot ].stack_size,
									(LPTHREAD_START_ROUTINE)X_Default_main_function,
									(LPVOID)free_slot,
									(DWORD) CREATE_SUSPENDED,
									&(X_NDS_task[ free_slot ].proc_id) );
	XDEBUG_EXTAFTER_2( 0u, "CreateThread return task_handle = 0x%08X, taskID = 0x%08X",
						X_NDS_task[ free_slot ].proc, X_NDS_task[ free_slot ].proc_id );

	XDEBUG_EXTBEFORE_2( 0u, "SetThreadPriority call, task_handle = 0x%08X, priority = %d",
						X_NDS_task[ free_slot ].proc, priority_map[priority_index] );
	SetThreadPriority ( X_NDS_task[ free_slot ].proc, priority_map[priority_index] );
	XDEBUG_EXTAFTER_0( 0u, "SetThreadPriority" );

	XDEBUG_EXTBEFORE_1( 0u, "ResumeThread call, task_handle = 0x%08X",
						X_NDS_task[ free_slot ].proc );
	ResumeThread( X_NDS_task[ free_slot ].proc );
	XDEBUG_EXTAFTER_0( 0u, "ResumeThread" );

	X_NDS_task[ free_slot ].queue_size = queue_size;
	X_NDS_task[ free_slot ].queue_item_size = queue_item_size;
	X_NDS_task[ free_slot ].queue_head = 0;
	X_NDS_task[ free_slot ].queue_tail = 0;

	if ( queue_size )
	{
		X_NDS_task[ free_slot ].queue = core_malloc ( queue_size * queue_item_size );

		X_NDS_task[ free_slot ].queue_handle = CreateSemaphore ( NULL, 0, queue_size, NULL );
	}
	X_NDS_task[ free_slot ].status = NDS_IN_USE;
	*process_handle = (unsigned long)&X_NDS_task[ free_slot ];

	++number_processes;

	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
	return ( X_NDS_OS_STATUS_OK );

}
									  
/**************************************************
 *   X_NDS_OS_Send_Message
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was successfully sent
 *  X_NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int X_NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
	return ( X_NDS_OS_Send_MessageEx (process_handle, &message, sizeof(unsigned long)) );
}

/**************************************************
 *   X_NDS_OS_Get_Message
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was received
 *  X_NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_Message  (unsigned long process_handle, unsigned long *message)
{
	return ( X_NDS_OS_Get_MessageEx (process_handle, message, sizeof(unsigned long)) );
}
									  
 /**************************************************
 *   X_NDS_OS_Send_MessageEx
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if message was successfully sent
 *  X_NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
	PORTPROCESS *tmp;
	char *q_item;

	tmp = (PORTPROCESS *)process_handle;
	
	if ( tmp && !(item_size > tmp->queue_item_size) && 
		(tmp->queue_tail+1)%tmp->queue_size != tmp->queue_head) {

		q_item = (char *) tmp->queue;

		q_item += (tmp->queue_item_size * tmp->queue_tail);
	

		memcpy(q_item, item, item_size);
		
		++tmp->queue_tail;
		
		if ( tmp->queue_tail >= tmp->queue_size )
		{
			tmp->queue_tail = 0;
		}

		ReleaseSemaphore ( tmp->queue_handle, 1, NULL );
	
		return ( X_NDS_OS_STATUS_OK );
	
	}
	else
	{
		return ( X_NDS_OS_STATUS_FAIL );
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
 *  X_NDS_OS_STATUS_OK    - if message was received
 *  X_NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{

	PORTPROCESS *tmp;
	char *q_item;

	tmp = (PORTPROCESS *)process_handle;
	
	if ( tmp ) {

		if ( tmp->queue_item_size > max_len )
		{
			return ( X_NDS_OS_STATUS_FAIL );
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

		return ( X_NDS_OS_STATUS_OK );
	
	}
	else
	{
		return ( X_NDS_OS_STATUS_FAIL );
	}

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
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	XDEBUG_DEFINE_FUNC("X_NDS_OS_CreateSemaphore")
	XDEBUG_EXTBEFORE_1( 0u, "CreateSemaphore call, init_val = %d", init_val );
	*sem_handle = CreateSemaphore ( NULL, init_val, 999999, NULL );
	XDEBUG_EXTAFTER_1( 0u, "CreateSemaphore return sem_handle = 0x%08X", *sem_handle );

	if ( !*sem_handle )
	{
		return ( X_NDS_OS_STATUS_FAIL );
	}
	else
	{
		return ( X_NDS_OS_STATUS_OK );
	}
}

/**************************************************
 *   X_NDS_OS_DestroySemaphore
 **************************************************
 * Is called to destroy semaphore
 **************************************************
 * Parameters: sem_handle - pointer to semaphore.
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully destroyed
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_DestroySemaphore(void *sem_handle)
{
	sem_handle = sem_handle; /* no warn */
	return X_NDS_OS_STATUS_OK;
}

/**************************************************
 *   X_NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - on success.
 *  X_NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	if ( ReleaseSemaphore ( (HANDLE) sem_handle, 1, NULL ) )
	{
		return ( X_NDS_OS_STATUS_OK );
	}
	else
	{
		return ( X_NDS_OS_STATUS_FAIL );
	}
}

/**************************************************
 *   X_NDS_OS_RequestSemaphoreWithTimeout
 **************************************************
 * Stops task execution until semaphore is released.
 * On exit semaphore is locked for causing task,
 * if the time-out interval not elapses. Otherwise other
 * task did not return semaphore (time-out interval
 * elapses)!!!
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 *             timeout    - timeout, in ticks of system clock.
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK      - on success.
 *  X_NDS_OS_STATUS_FAIL    - if semaphore handle is invalid.
 *  X_NDS_OS_STATUS_TIMEOUT - if time-out interval elapses.
 */
int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem_handle, unsigned long timeout)
{
	int		stat;

	switch( WaitForSingleObject( (HANDLE)sem_handle, (DWORD)timeout ) )
	{
	case WAIT_OBJECT_0:
		stat = X_NDS_OS_STATUS_OK;
		break;
	case WAIT_TIMEOUT:
		stat = X_NDS_OS_STATUS_TIMEOUT;
		break;
	default:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
	return ( stat );
}

/**************************************************
 *   NDS_OS_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - on success.
 *  X_NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	return X_NDS_OS_RequestSemaphoreWithTimeout( sem_handle, INFINITE );
}

/**************************************************
 *   X_NDS_OS_Enter_Critical, X_NDS_OS_Exit_Critical
 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */
void   X_NDS_OS_Enter_Critical (void)
{
	static int first_time = 0;

	if ( !first_time )
	{
		InitializeCriticalSection(&crts);
		first_time = 1;		
	}

	EnterCriticalSection ( &crts );
}

void   X_NDS_OS_Exit_Critical (void)
{
	LeaveCriticalSection ( &crts );
}


/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  X_NDS_OS_Time_Tick_Per_Sec (void)
{
	return ( 1000 ); /*NdcOsTicksPerSecond );*/
}

/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void   X_NDS_OS_Time_Delay (unsigned long delay)
{
	Sleep(delay);
}

/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  X_NDS_OS_Get_Time_In_Ticks (void)
{
	return ( (unsigned long)GetTickCount() );
}


/* Extended portion for XSI engine timer service implementation */

/**************************************************
 *   X_NDS_OS_Create_Timer_Object
 **************************************************
 * Creates new timer object.
 **************************************************
 * Parameters: none
 **************************************************
 */
void *X_NDS_OS_Create_Timer_Object(void)
{
	HANDLE obj;
	
	obj = CreateEvent ( (LPSECURITY_ATTRIBUTES) 0, FALSE, FALSE, (LPCTSTR) 0);

	return ( (void *) obj );
}

/**************************************************
 *   X_NDS_OS_Get_Time_In_Mseconds
 **************************************************
 * Returns current number of miliseconds since 
 * the system startup. Wraps around every 49.7 days.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Get_Time_In_Mseconds(void)
{
	return ( (unsigned long) GetTickCount() );
}

/**************************************************
 *   X_NDS_OS_Wait_On_Timer_Object
 **************************************************
 * Waits for requested period of time on specified
 * timer object.
 **************************************************
 * Parameters: timer object id and requested time
 **************************************************
 */
int X_NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period)
{
	DWORD time, stat;

	if ( period == X_NDS_OS_TIMER_WAIT_FOREVER )
		time = INFINITE;
	else
		time = (DWORD)period;

	stat = WaitForSingleObject((HANDLE) tobj, time);

	if ( stat == WAIT_TIMEOUT )
		return ( X_NDS_OS_STATUS_OK );
	else
		return ( X_NDS_OS_STATUS_FAIL );
}

/**************************************************
 *   X_NDS_OS_Abort_Timer_Object
 **************************************************
 * Terminates waiting on specified timer object.
 **************************************************
 * Parameters: timer object id and requested time
 **************************************************
 */
int X_NDS_OS_Abort_Timer_Object(void *tobj)
{

	if ( SetEvent((HANDLE) tobj) )
		return ( X_NDS_OS_STATUS_OK );
	else
		return ( X_NDS_OS_STATUS_FAIL );
}

int X_NDS_OS_GetWinThreadId()
{
	return (int) GetCurrentThreadId();
}

unsigned long X_NDS_OS_Get_Task_Handle (void)
{
	return (long) GetCurrentThreadId();
}

/*****************************************************************************/
/***********************		porting.h stubs 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
int NDS_OS_CreateProcess (char					*process_abbreviation,
                          NDS_OS_MAIN_FUNCTION	*task_main_function,
                          int                   priority_index,
                          unsigned long			stack_size,
                          unsigned long			queue_size,
                          int                   queue_item_size,
                          unsigned long			*process_handle)
{
	return(X_NDS_OS_CreateProcess(process_abbreviation,
								  (X_NDS_OS_MAIN_FUNCTION*) task_main_function,
								  priority_index,
								  stack_size,
								  queue_size,
								  queue_item_size,
								  process_handle));
}

/*===========================================================================*/
int NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
	return(X_NDS_OS_Send_Message(process_handle, message));
}

/*===========================================================================*/
int NDS_OS_Get_Message  (unsigned long process_handle, unsigned long *message)
{
	return(X_NDS_OS_Get_Message(process_handle, message));
}


/*===========================================================================*/
int NDS_OS_CreateSemaphore(void **sem_handle, int  init_val)
{
	return(X_NDS_OS_CreateSemaphore(sem_handle, init_val));
}

/*===========================================================================*/
int NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	return(X_NDS_OS_ReleaseSemaphore(sem_handle));
}

/*===========================================================================*/
int NDS_OS_RequestSemaphore (void *sem_handle)
{
	return(X_NDS_OS_RequestSemaphore(sem_handle));
}

/*===========================================================================*/
void   NDS_OS_Enter_Critical (void)
{
	X_NDS_OS_Enter_Critical();
}

/*===========================================================================*/
void   NDS_OS_Exit_Critical (void)
{
	X_NDS_OS_Exit_Critical();
}

/*===========================================================================*/
unsigned long  NDS_OS_Time_Tick_Per_Sec (void)
{
	return(X_NDS_OS_Time_Tick_Per_Sec());
}

/*===========================================================================*/
void   NDS_OS_Time_Delay (unsigned long delay)
{
	X_NDS_OS_Time_Delay(delay);
}

/*===========================================================================*/
unsigned long  NDS_OS_Get_Time_In_Ticks (void)
{
	return(X_NDS_OS_Get_Time_In_Ticks());
}

/*===========================================================================*/
int NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
	return(X_NDS_OS_Send_MessageEx(process_handle, item, item_size));
}

/*===========================================================================*/
int NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{
	return(X_NDS_OS_Get_MessageEx(process_handle, item, max_len));
}

/*===========================================================================*/
void *NDS_OS_Create_Timer_Object(void)
{
	return(X_NDS_OS_Create_Timer_Object());
}

/*===========================================================================*/
unsigned long NDS_OS_Get_Time_In_Mseconds(void)
{
	return(X_NDS_OS_Get_Time_In_Mseconds());
}

/*===========================================================================*/
int NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period)
{
	return(X_NDS_OS_Wait_On_Timer_Object(tobj, period));
}

/*===========================================================================*/
int NDS_OS_Abort_Timer_Object(void *tobj)
{
	return(X_NDS_OS_Abort_Timer_Object(tobj));
}
/******************************************************************************/
int IsEqualTask(unsigned long taskID1, unsigned long taskID2)
{
	return ( taskID1 == taskID2 );
}
/******************************************************************************/
int XOSGLUE_GetTaskInfo(unsigned long *p_task_id, char **pp_task_name)
{
	int	slot;

	if( ( XNULL == p_task_id ) || ( XNULL == pp_task_name ) )
	{
		return X_NDS_OS_STATUS_FAIL;
	}
	*p_task_id = X_NDS_OS_Get_Task_Handle();

	*pp_task_name = XNULL;
	for( slot = 0; slot < X_NDS_MAX_TASK; slot++ )
	{
		if( X_NDS_task[ slot ].status == NDS_FREE )
		{
			return X_NDS_OS_STATUS_OK;
		}
		if( IsEqualTask( (unsigned long)X_NDS_task[ slot ].proc_id, *p_task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_MAX_TASK )
	{
		*pp_task_name = X_NDS_task[ slot ].process_abbreviation;
	}
	return X_NDS_OS_STATUS_OK;
}
/******************************************************************************/
int X_NDS_OS_GetStackInfo(unsigned long *p_stack_usage_bytes, unsigned long *p_total_stack_size_bytes)
{
    int				stack_usage = 0;
	unsigned long	task_id = X_NDS_OS_Get_Task_Handle();
	int	slot;

	if( ( XNULL == p_stack_usage_bytes ) || ( XNULL == p_total_stack_size_bytes ) )
	{
		return X_NDS_OS_STATUS_FAIL;
	}
	for( slot = 0; slot < X_NDS_MAX_TASK; slot++ )
	{
		if( X_NDS_task[ slot ].status == NDS_FREE )
		{
			continue;
		}
		if( IsEqualTask( (unsigned long)X_NDS_task[ slot ].proc_id, task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_MAX_TASK )
	{
		*p_total_stack_size_bytes = X_NDS_task[ slot ].stack_size;
		stack_usage = (long)X_NDS_task[ slot ].stack_base_addrs - (long)&stack_usage;
		if( stack_usage < 0 )
		{
			stack_usage = -stack_usage;
		}
		*p_stack_usage_bytes = stack_usage + OS_CONSUME_STACK_SIZE;
	}
	else
	{
		return X_NDS_OS_STATUS_FAIL;
	}
	return X_NDS_OS_STATUS_OK;
}
/******************************************************************************/
int X_NDS_OS_Init(void)
{
	int stat = X_NDS_OS_STATUS_OK;
//	XDEBUG_DEFINE_FUNC("X_NDS_OS_Init")
	
	switch( g_init )
	{
	case E_XOSGLUE_NOT_INIT:
		memset( (void*)X_NDS_task, 0, sizeof(X_NDS_task) );
		number_processes = 0;
		g_init = E_XOSGLUE_INIT_STEP_1;
		/* without break !!! */
	case E_XOSGLUE_INIT_STEP_1:
		stat = X_NDS_OS_CreateSemaphore( &g_sem_handle, 1 );
		if( 0 == stat )
		{
			g_init = E_XOSGLUE_INIT_STEP_2;
		}
		else
		{
			break;
		}
		/* without break !!! */
	case E_XOSGLUE_INIT_STEP_2:
//		XOSGLUE_XDEBUG_REGISTER(stat,XOSGLUE_VersionString);
//		if( 0 == stat )
//		{
			g_init = E_XOSGLUE_FULL_INIT;
//		}
		break; /* break !!! */
	case E_XOSGLUE_FULL_INIT:
//		XDEBUG_WARN_0(0u,"OS already fully initiated");
		break;
	default:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
	return stat;
}
/******************************************************************************/
int X_NDS_OS_Term(void)
{
	int stat = X_NDS_OS_STATUS_OK;

	switch( g_init )
	{
	case E_XOSGLUE_INIT_STEP_2:
	case E_XOSGLUE_FULL_INIT:
		X_NDS_OS_DestroySemaphore( g_sem_handle );
		g_sem_handle = NULL;
		break;
	case E_XOSGLUE_INIT_STEP_1:
		break;
	case E_XOSGLUE_NOT_INIT:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
	return stat;
}
