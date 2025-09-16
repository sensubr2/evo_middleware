/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XTV Porting layer for VXWorks

  ===========================================================================
  VSS file:    $Workfile: xp_vxwork.c $    $Revision: 2 $
  VSS last change:    $Author: Shrosenb $    $Date: 4/18/05 12:36p $    $Modtime: 4/18/05 12:36p $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <tasklib.h>  /* to handle taskIdSelf */
#include <trclib.h>  /* to handle trcStack */
#ifdef XTVSER_CONFIG_CPU_MIPS
#include <arch/mips/esfMips.h>
#include <arch/mips/regsMips.h>
#endif
#include <errnoLib.h>
/* #include    "compile.h" */

/* project include files */

#include	"xosglue_defs.h"
#include    "xporting.h"
#include    "xp_vxwork.h"

/*****************************************************************************\
  \External functions
\*****************************************************************************/
extern int o_printf (const char *format, ...);
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("xp_vxwork.c", XOSGLUE_COMP)

/* #define X_NDS_MAX_TASK 16 */
#define X_NDS_MAX_PROC_NAME 16
#define X_FIRST_PROCESS_HANDLE	100
/*****************************************************************************\
  \Constants
\*****************************************************************************/


static const int priorities [] =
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
   X_NDS_OS_PRIORITY_LEVEL_99,
   X_NDS_OS_PRIORITY_LEVEL_100,
   X_NDS_OS_PRIORITY_LEVEL_101   
 };


/*****************************************************************************\
  \Variables
\*****************************************************************************/

typedef struct
{
	int						status;
	char					process_abbreviation[X_NDS_MAX_PROC_NAME];
	X_NDS_OS_MAIN_FUNCTION	*task_main_function;
	int						priority;
	MSG_Q_ID				queue;
	int						max_queue_count;
	int						queue_count;
	int						task;
	unsigned long			stack_base_addrs;
	unsigned long			stack_size;
} X_NDS_TASK;

#define NDS_FREE                0
#define NDS_IN_USE              1

#if defined(XTVSER_CONFIG_WATCHDOG_ON)
/* Size of the array we'll use. We don't use the X_NDS_task array, since we want to track non-XOSGlue-created tasks */
#define X_NDS_MAX_TASK_WATCHABLE (200)
/* Values for the status parameter to indicate what the task is doing */
#define PENDING_SEMAPHORE		2
#define PENDING_DELAY			3
#define PENDING_MESSAGE			4


typedef struct
{
	unsigned long       task_handle;
	unsigned long		sem_counter;
	unsigned long		sleep_counter;
	unsigned long		msg_counter;
	unsigned char		status;
	char				process_abbreviation[X_NDS_MAX_PROC_NAME];
	XBOOL				called_from_xosglue; // Avoid duplicate updates when called to hooked functions
	SEM_ID				last_semaphore;
	SEM_ID				pending_semaphore;
	unsigned long		priority;
} X_NDS_WATCHDOG;

extern int wdtid, lowtid, inttid;
/* Actual array to hold out information */
static X_NDS_WATCHDOG X_NDS_watchdog[X_NDS_MAX_TASK_WATCHABLE];
void X_NDS_OS_Watchdog_Task(void *v);
void X_NDS_OS_Watchdog_Low(void *v);
int FindTaskInWatchdog(unsigned long task_handle);
#endif /* XTVSER_CONFIG_WATCHDOG_ON */


typedef struct
{
   char *abbreviation;
   void *stack;
   void *queue;
} NDS_TASK_DEF;

static X_NDS_TASK       X_NDS_task[X_NDS_MAX_TASK];
static int            lockKey;

#if defined(XTVSER_CONFIG_WATCHDOG_ON)

void taskSwitch(WIND_TCB * pOldTcb, WIND_TCB * pNewTcb)
{
	XDEBUG_DEFINE_FUNC("taskSwitch")

	if (pNewTcb == inttid || pOldTcb == inttid)
		return;

	if (pNewTcb == wdtid)
	{
		/* | XDEBUG_RAW_MSG_FLAG */
		XDEBUG_ERROR_1(XDEBUG_KERNEL_CONTEXT_FLAG, "Watchdog replaced 0x%X", pOldTcb);
		//xxxTrace(pNewTcb);
		return;
	}
	if (pOldTcb == wdtid)
	{
		XDEBUG_ERROR_1(XDEBUG_KERNEL_CONTEXT_FLAG, "0x%X replaced Watchdog", pOldTcb);
		//xxxTrace(pOldTcb);
		return;
	}
	return;
}

static DEADLOCK_STATE deadlockState = DEADLOCK_HANDLING_DISABLED;
void X_NDS_OS_SetDeadLockState(DEADLOCK_STATE state)
{
	deadlockState = state;
}

/* High priority watchdog task */
void X_NDS_OS_Watchdog_Task(void *v)
{
	XDEBUG_DEFINE_FUNC("X_NDS_OS_Watchdog_Task")
	int slot;
	while (XTRUE) {
		/* Print out our nice table */
		// trace does not like \t chars, so spaces it is
		XDEBUG_LOW_REPORT_0(0u, "Task  ID            Name                     Delays     Msgs      SemReqs  pendSem       lastSem");
		for (slot = 1; slot < (sizeof(X_NDS_watchdog)/sizeof(X_NDS_watchdog[0])); slot++) {
			if (X_NDS_watchdog[slot].status != NDS_FREE)  
			{
				if (((X_NDS_watchdog[slot].msg_counter   == 0) && 
					(X_NDS_watchdog[slot].sleep_counter == 0) &&
					(X_NDS_watchdog[slot].sem_counter   == 0)))
				{
					XDEBUG_LOW_REPORT_8(0u, "%03d    0x%08X    %-20s      ---%s      ---%s      ---%s    0x%08X    0x%08X",
						slot,
						X_NDS_watchdog[slot].task_handle,
						X_NDS_watchdog[slot].process_abbreviation, 
						(X_NDS_watchdog[slot].status == PENDING_DELAY) ? "P" : " ", 
						(X_NDS_watchdog[slot].status == PENDING_MESSAGE) ? "P" : " ",
						(X_NDS_watchdog[slot].status == PENDING_SEMAPHORE) ? "P" : " ",
						X_NDS_watchdog[slot].last_semaphore,
						X_NDS_watchdog[slot].pending_semaphore);
#ifdef(XTVSER_CONFIG_WATCHDOG_HANDLE_DEADLOCK)
					if (X_NDS_watchdog[slot].task_handle == lowtid &&
						deadlockState == DEADLOCK_HANDLING_ENABLED)
					{
						// Enter post deadlock state
#define E_RUNTIME_CONFIG_OFF 2
						RUNTIME_SetAllCompStatus (E_RUNTIME_CONFIG_OFF);
						if (deadlockState != TASK_SWITCH_HOOK_ADDED)
						{
							deadlockState = TASK_SWITCH_HOOK_ADDED;
							XDEBUG_ASSERT(taskSwitchHookAdd(taskSwitch) == OK);
						}
					}
#endif // XTVSER_WATCHDOG_HANDLE_DEADLOCK
				} 
				else 
				{
					XDEBUG_LOW_REPORT_10(0u, "%03d    0x%08X    %-20s    %5lu%s    %5lu%s    %5lu%s    0x%08X",
						slot,X_NDS_watchdog[slot].task_handle, 
						X_NDS_watchdog[slot].process_abbreviation, 
						X_NDS_watchdog[slot].sleep_counter, (X_NDS_watchdog[slot].status == PENDING_DELAY) ? "P" : " ", 
						X_NDS_watchdog[slot].msg_counter,   (X_NDS_watchdog[slot].status == PENDING_MESSAGE) ? "P" : " ", 
						X_NDS_watchdog[slot].sem_counter,   (X_NDS_watchdog[slot].status == PENDING_SEMAPHORE) ? "P" : " ",
						X_NDS_watchdog[slot].pending_semaphore);

					X_NDS_watchdog[slot].sem_counter   = 0;
					X_NDS_watchdog[slot].sleep_counter = 0;
					X_NDS_watchdog[slot].msg_counter   = 0;
				}
			}
		}
		XDEBUG_LOW_REPORT_0(0u, "\n\n ");
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
}

/* Low priority task that does nothing but wait. Can identify starvation (if it doesn't do 10 delays per second...) */
void X_NDS_OS_Watchdog_Low(void *v)
{
	while (XTRUE) {
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()/10);
	}
}

#endif /* XTVSER_CONFIG_WATCHDOG_ON */ 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

int X_Default_main_function (int slot, int b, int c, int d, int e, int f,
			int g, int h, int w, int z);

extern void XTV_Harm_trace(const char *format,...);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/**************************************************
*    X_NDS_OS_ChangePriority
***************************************************/
#ifdef PDM_SIMULATION
unsigned char X_NDS_OS_ChangePriority(unsigned long process_handle,
                                      unsigned char priority)
{
    return taskPrioritySet( &(X_NDS_task[process_handle - X_FIRST_PROCESS_HANDLE].task), priority );
}
#endif

int X_Default_main_function (int slot, int b, int c, int d, int e, int f,
							 int g, int h, int w, int z)
{
	unsigned long data;

#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	/* Roee: Is it not redundant on VxWorks on which there is very easy way to get it? */
	/* We need to save the task_handle and name at creation time, since otherwise, there appears to be no easy way to get it */
	unsigned long task_handle = (unsigned long) taskIdSelf();
	int cur_slot;
	/* Find a free slot */
	for (cur_slot = 1; cur_slot < X_NDS_MAX_TASK_WATCHABLE; cur_slot++) {
		if (X_NDS_watchdog[cur_slot].status == NDS_FREE) {
			X_NDS_watchdog[cur_slot].status = NDS_IN_USE;
			X_NDS_watchdog[cur_slot].sleep_counter = 0;
			X_NDS_watchdog[cur_slot].msg_counter = 0;
			X_NDS_watchdog[cur_slot].sem_counter = 0;
			strncpy(X_NDS_watchdog[cur_slot].process_abbreviation, X_NDS_task[slot].process_abbreviation, sizeof(X_NDS_watchdog[cur_slot].process_abbreviation) - 1);
			X_NDS_watchdog[cur_slot].task_handle = task_handle;
			X_NDS_watchdog[cur_slot].called_from_xosglue = XFALSE;
			X_NDS_watchdog[cur_slot].priority = X_NDS_task[slot].priority;
			break;
		}
	}
#endif /* XTVSER_CONFIG_WATCHDOG_ON */

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL          /* Debug output enabled */
	{
		char prn_buf[128];
		sprintf((char *)prn_buf, "NDS. OS Task start [%d]: %s on %p", slot,
			X_NDS_task[slot].process_abbreviation,
			X_NDS_task[slot].task_main_function);
		CaDebugPrintLine(prn_buf);
	}
#endif
	data = b + c + d + e + f + g + h + w + z; /* no warnings */
	X_NDS_task[slot].stack_base_addrs = (unsigned long)&data;

	X_NDS_OS_ReleaseSemaphore( g_sem_handle );

	(X_NDS_task[slot].task_main_function) (&data);
	return(0);
}

/**************************************************
 *    X_NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * ???discuss??? priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbreviation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in chars
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if task was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 */

int X_NDS_OS_CreateProcess (char                    *process_abbreviation,
                            X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                            int                     priority_index,
                            unsigned long           stack_size,
                            unsigned long           queue_size,
                            int                     queue_item_size,
                            unsigned long           *process_handle)
{
	int				j;
	int				free_slot, ProcessHandle;
	int				call_rslt;
	int				task;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_CreateProcess)

	free_slot = -1;

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

	for (j = 0; j < (int)(sizeof(X_NDS_task)/sizeof(X_NDS_task[0])); j++)
	{
	  if (X_NDS_task[j].status == NDS_FREE)
	  {
		 free_slot = j;
		 break;
	  }
	}
	/* for compilers that may optimize away variables that are not used */
   if( 0 == version_str )
   {
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return -1;
   }
   if (free_slot == -1)
   {
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return -1;
   }

	/* Check unic task priorities for ucos and vxworks */
	for( j = 0; j < (int)(sizeof(X_NDS_task)/sizeof(X_NDS_task[0])); j++ )
	{
		if( X_NDS_task[ j ].status == NDS_FREE )
		{
			continue;
		}
		if( X_NDS_task[ j ].priority == (int)priorities[ priority_index ] )
		{
			X_NDS_OS_ReleaseSemaphore( g_sem_handle );
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL          /* Debug output enabled */
			{
				char prn_buf[128];
				sprintf((char *)prn_buf, "NDS. priority = %d, priority_index = %d not unic!!!",
						(int)priorities[ priority_index ], priority_index );
				CaDebugPrintLine(prn_buf);
			}
#endif
		    return -1;
		}
	}

      ProcessHandle = free_slot + X_FIRST_PROCESS_HANDLE;
    /* Allocate queue */
	  XDEBUG_EXTBEFORE_2( 0u, "msgQCreate call, queue_size = %d, queue_item_size = %d", 
						queue_size, queue_item_size );
      X_NDS_task[free_slot].queue = msgQCreate((int)queue_size, (int)queue_item_size, MSG_Q_FIFO);
	  XDEBUG_EXTAFTER_1( 0u, "msgQCreate return queue = 0x%08X", X_NDS_task[free_slot].queue );

      if (X_NDS_task[free_slot].queue == NULL)
         call_rslt = X_NDS_OS_STATUS_FAIL;
      else
         call_rslt = X_NDS_OS_STATUS_OK;

      if (call_rslt != 0)
      {
        X_NDS_task[free_slot].status = NDS_FREE;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return (-1);
      }

      X_NDS_task[free_slot].queue_count = 0;
      X_NDS_task[free_slot].max_queue_count = (int)queue_size;
      *process_handle = ProcessHandle;

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL          /* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Task[%d]: %s %p queue %p", free_slot,
                    X_NDS_task[free_slot].process_abbreviation, task, X_NDS_task[free_slot].queue );
			CaDebugPrintLine(prn_buf);
		}
#endif

      X_NDS_task[free_slot].status = NDS_IN_USE;
      X_NDS_task[free_slot].task_main_function = task_main_function;
	  X_NDS_task[free_slot].priority = (int)priorities[priority_index];
      strncpy (X_NDS_task[free_slot].process_abbreviation,
         process_abbreviation,
         sizeof (X_NDS_task[free_slot].process_abbreviation) - 1);

	  X_NDS_task[free_slot].stack_size = ( MIN_STACK_SIZE <= stack_size ) ? stack_size : MIN_STACK_SIZE;
        /*  Spawn task */
	  XDEBUG_EXTBEFORE_4( 0u, "taskSpawn call, name %s, priority = %d, stack_size = %d, free_slot = %d", 
						process_abbreviation, priorities[priority_index], X_NDS_task[free_slot].stack_size, free_slot );
      task = taskSpawn(process_abbreviation, /* name of new task (stored at pStackBase) */
						(int)priorities[priority_index], /* priority of new task */
						0, /* task option word */
						(int)X_NDS_task[free_slot].stack_size, /* size (bytes) of stack needed plus name */
						(FUNCPTR)X_Default_main_function, /* entry point of new task */
						free_slot, /* 1st of 10 req’d task args to pass to func */
						0, 0, 0, 0, 0, 0, 0, 0, 0);
		XDEBUG_EXTAFTER_1( 0u, "taskSpawn return task = 0x%08X", task );
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
            sprintf((char *)prn_buf, "NDS. OS Task[%d]: %s %d", free_slot, X_NDS_task[free_slot].process_abbreviation, task );
			CaDebugPrintLine(prn_buf);
		}
#endif

	X_NDS_task[free_slot].task = task;
	if ( task == (int)NULL ) {
         call_rslt = X_NDS_OS_STATUS_FAIL;
      }
      else {
         call_rslt = X_NDS_OS_STATUS_OK;
      }

      if (call_rslt != X_NDS_OS_STATUS_OK)
      {
        X_NDS_task[free_slot].status = NDS_FREE;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return (-1);
      }

	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
      return 0;
}

#ifdef XOSGLUE_CHECK_QUEUE /* Debug output enabled */
	void dbg_check_queue(int process_slot, char* func_name, int line, char* file )
	{
		char prn_buf[128];
		if( ( ( X_NDS_task[process_slot].queue_count >= 10 ) && ( 0 == X_NDS_task[process_slot].queue_count%5 ) ) ||
			( X_NDS_task[process_slot].queue_count >= ( X_NDS_task[process_slot].max_queue_count / 2 ) ) )
		{
			sprintf((char *)prn_buf, "%s:%d %s > task ID=0x%08X %s(0x%08X), queue = 0x%08X counter %d/%d",
				file, line, func_name, 
				X_NDS_task[process_slot].task,
				X_NDS_task[process_slot].process_abbreviation,
				X_NDS_task[process_slot].task_main_function,
				X_NDS_task[process_slot].queue,
				X_NDS_task[process_slot].queue_count,
				X_NDS_task[process_slot].max_queue_count );
			CaDebugPrintLine( prn_buf );
			sprintf((char *)prn_buf, "%s:%d %s > priority = %d, stack_base_addrs = 0x%08X, stack_size = %d",
				file, line, func_name, 
				X_NDS_task[process_slot].priority,
				X_NDS_task[process_slot].stack_base_addrs,
				X_NDS_task[process_slot].stack_size );
			CaDebugPrintLine( prn_buf );
		}
	}
#else
	#define dbg_check_queue(X,Y,L,F)
#endif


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
   int sig_stat;
   int						process_slot;

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;

   if ((process_slot < (int)(sizeof (X_NDS_task)/sizeof(X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Send_Message", __LINE__, __FILE__ );
      if (X_NDS_task[process_slot].queue_count < X_NDS_task[process_slot].max_queue_count)
      {
         X_NDS_task[process_slot].queue_count++;
         msgQSend((MSG_Q_ID)X_NDS_task[process_slot].queue, /* message queue on which to send */
            (char *)&message, /* message to send */
            (UINT)4, /* length of message */
            NO_WAIT,
            MSG_PRI_NORMAL
        );

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Send_Message queue %p, msg %d", X_NDS_task[process_slot].queue, message);
			CaDebugPrintLine(prn_buf);
		}
#endif
         sig_stat = X_NDS_OS_STATUS_OK;
         return (sig_stat);
      }
   }
   return 1;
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
int X_NDS_OS_Get_Message (unsigned long process_handle, unsigned long *message)
{
   unsigned char sig_stat;
   int						process_slot;
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	unsigned long task_handle = (unsigned long) taskIdSelf();
	int slot;
#endif /* XTVSER_CONFIG_WATCHDOG */

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;

   if ((process_slot < (int)(sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   	   dbg_check_queue( process_slot, "X_NDS_OS_Get_Message", __LINE__, __FILE__ );

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Get_Message queue %p", X_NDS_task[process_slot].queue);
			CaDebugPrintLine(prn_buf);
		}
#endif
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
		slot = FindTaskInWatchdog(task_handle);
		X_NDS_watchdog[slot].msg_counter++;
		X_NDS_watchdog[slot].status = PENDING_MESSAGE;
#endif /* XTVSER_CONFIG_WATCHDOG_ON */
        msgQReceive(X_NDS_task[process_slot].queue, /* message queue from which to receive */
            (char *)message, /* buffer to receive message */
            (UINT)4, /* length of buffer */
            WAIT_FOREVER
        );

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Get_Message msg %d", *message);
			CaDebugPrintLine(prn_buf);
        };
#endif
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
		/* Mark this task as running again */
		X_NDS_watchdog[slot].status = NDS_IN_USE;
#endif
      X_NDS_task[process_slot].queue_count--;
      sig_stat = X_NDS_OS_STATUS_OK;
      return 0;
   }
   *message = 0xffffffff;
   return 1;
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
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item,
                             int item_size)
{
   int sig_stat;
   int						process_slot;

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;

   if ((process_slot < (int)(sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Send_MessageEx", __LINE__, __FILE__ );
      if (X_NDS_task[process_slot].queue_count < X_NDS_task[process_slot].max_queue_count)
      {
         X_NDS_task[process_slot].queue_count++;
         msgQSend((MSG_Q_ID)X_NDS_task[process_slot].queue, /* message queue on which to send */
            (char *)item, /* message to send */
            (UINT)item_size, /* length of message */
            NO_WAIT,
            MSG_PRI_NORMAL
        );

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Send_Message queue %p, msg %d", X_NDS_task[process_slot].queue, message);
			CaDebugPrintLine(prn_buf);
		}
#endif
/*         message_send(X_NDS_task[process_slot].queue, (void *) msg_p);*/
         sig_stat = X_NDS_OS_STATUS_OK;
         return (sig_stat);
      }
   }
   return 1;
}


/**************************************************
 *   X_NDS_OS_Get_MessageEx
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
int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item,
                           int max_len)
{
   unsigned char sig_stat;
   int				process_slot;
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	unsigned long task_handle = (unsigned long) taskIdSelf();
	int slot;
#endif /* XTVSER_CONFIG_WATCHDOG_ON */

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;

   if ((process_slot < (int)(sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Get_MessageEx", __LINE__, __FILE__ );
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Get_Message queue %p", X_NDS_task[process_slot].queue);
			CaDebugPrintLine(prn_buf);
		}
#endif
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
		slot = FindTaskInWatchdog(task_handle);
		X_NDS_watchdog[slot].msg_counter++;
		X_NDS_watchdog[slot].status = PENDING_MESSAGE;
#endif /* XTVSER_CONFIG_WATCHDOG_ON */
        msgQReceive(X_NDS_task[process_slot].queue, /* message queue from which to receive */
            (char *)item, /* buffer to receive message */
            (UINT)max_len, /* length of buffer */
            WAIT_FOREVER
        );

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL	      /* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Get_Message msg %d", *message);
			CaDebugPrintLine(prn_buf);
		}
#endif
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
		X_NDS_watchdog[slot].status = NDS_IN_USE;
#endif /* XTVSER_CONFIG_WATCHDOG_ON */

      X_NDS_task[process_slot].queue_count--;
      sig_stat = X_NDS_OS_STATUS_OK;
      return 0;
   }
   return 1;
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
   int result;
   SEM_ID sem_id;

	XDEBUG_EXTBEFORE_1( 0u, "semCCreate call, init_val = %d", init_val );
   sem_id = semCCreate((int)SEM_Q_PRIORITY, init_val);
	XDEBUG_EXTAFTER_1( 0u, "semCCreate return sem_handle = 0x%08X", sem_id );
   *sem_handle = (void *)sem_id;

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS CreateSemaphore sem_handle %p", sem_handle);
			CaDebugPrintLine(prn_buf);
		}
#endif
   if (sem_id == NULL)
      result = 1;
   else
      result = 0;
   return result;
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


#define OS_FLOW_CONTROL        /* Feature control level */

/**************************************************
 *   X_NDS_OS_Release_Semaphore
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
   int stat;

   stat = semGive(sem_handle);

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
   if (stat != 0) {

      char prn_buf[128];

      sprintf(prn_buf,
              "NDS. Releasing semaphore failed, stat %d\n", stat);
      CaDebugPrintLine(prn_buf);
   }
#endif

   return stat;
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
#ifndef SEM_DEBUG
int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem_handle, unsigned long timeout)
#else
int DEBUG_X_NDS_OS_RequestSemaphoreWithTimeout(char * File, long Line,
											   void *sem_handle,
											   unsigned long timeout)
#endif /* SEM_DEBUG */
{
	int stat;
	int err_code;
	int err;

	#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	unsigned long task_handle = (unsigned long) taskIdSelf();
	int slot;

	slot = FindTaskInWatchdog(task_handle);
	X_NDS_watchdog[slot].sem_counter++;
	X_NDS_watchdog[slot].status = PENDING_SEMAPHORE;
	X_NDS_watchdog[slot].called_from_xosglue = XTRUE;
	X_NDS_watchdog[slot].pending_semaphore = sem_handle;

#endif /* XTVSER_CONFIG_WATCHDOG_ON */

	err_code = semTake( (SEM_ID)sem_handle, (int)timeout );
	if( 0 == err_code ) 
	{
		stat = X_NDS_OS_STATUS_OK;
	}
	else
	{
		err = (int)errnoGet();
		if( err == S_objLib_OBJ_TIMEOUT )
		{
			stat = X_NDS_OS_STATUS_TIMEOUT;
		}
		else
		{
            stat = X_NDS_OS_STATUS_FAIL;
		}
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL			/* Debug output enabled */
		{
			char prn_buf[128];
			sprintf( prn_buf,
#ifndef SEM_DEBUG
					"NDS. Getting semaphore failed, errno=%d, stat=%d\n",
					err, stat
#else
					"NDS. Getting semaphore failed, errno=%d, stat=%d, File=%s, Line=%d\n",
					err, stat, File, Line
#endif /* SEM_DEBUG */
					);
			CaDebugPrintLine(prn_buf);
		}
#endif /* XOSGLUE_CONFIG_OS_FLOW_CONTROL */
	}
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	if( ( X_NDS_OS_STATUS_OK == stat ) || ( X_NDS_OS_STATUS_TIMEOUT == stat ) )
	{
		X_NDS_watchdog[slot].status = NDS_IN_USE;
		X_NDS_watchdog[slot].pending_semaphore = NULL;
		X_NDS_watchdog[slot].last_semaphore = sem_handle;
	}
#endif
	return stat;
}
/**************************************************
 *   X_NDS_OS_Request_Semaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - on success.
 *  X_NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
#ifndef SEM_DEBUG
int X_NDS_OS_RequestSemaphore (void *sem_handle)
#else
int DEBUG_X_NDS_OS_RequestSemaphore (char * File, long Line, void *sem_handle)
#endif
{
#ifndef SEM_DEBUG
	return X_NDS_OS_RequestSemaphoreWithTimeout( sem_handle, WAIT_FOREVER );
#else
	return DEBUG_X_NDS_OS_RequestSemaphoreWithTimeout( File, Line, sem_handle, WAIT_FOREVER );
#endif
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
   lockKey = intLock();
}
void   X_NDS_OS_Exit_Critical (void)
{
   intUnlock(lockKey);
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
  return (unsigned long)sysClkRateGet();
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
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	unsigned long task_handle = (unsigned long) taskIdSelf();
	int slot;

	slot = FindTaskInWatchdog(task_handle);
	X_NDS_watchdog[slot].sleep_counter++;
	X_NDS_watchdog[slot].status = PENDING_DELAY;

#ifdef XTVSER_CONFIG_WATCHDOG_HOOK_PACE_ON
	X_NDS_watchdog[slot].called_from_xosglue = XTRUE;
#endif /* XTVSER_CONFIG_WATCHDOG_HOOK_PACE_ON */

#endif /* XTVSER_CONFIG_WATCHDOG_ON */
   taskDelay((int)delay);

#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	X_NDS_watchdog[slot].status = NDS_IN_USE;
#endif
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
   unsigned long time;

   time = tickGet();
   return time;
}


/******************* PORTING FUNCTIONS FOR XTV *******************/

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
unsigned long X_NDS_OS_Get_Task_Handle()
{
	return taskIdSelf(); 	
}

/**************************************************
 *   X_NDS_OS_Print10
 **************************************************
 * Prints to the debug console using up to 10 arguments
 **************************************************
 * Parameters  format - format of what to be printed
 *             parm   - list of arguments
 **************************************************
 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if function was successful
 *  X_NDS_OS_STATUS_FAIL  - if function was not successful
 */
#ifdef XTVSER_CONFIG_OTV_ENV
int X_NDS_OS_Print10(char* format,X10 parm)
{
    /* char debug_string[400]; */
    o_printf (
		format,
		parm[0], parm[1], parm[2], parm[3], parm[4],
		parm[5], parm[6], parm[7], parm[8], parm[9] );

	return X_NDS_OS_STATUS_OK;
}

#else /* not XTVSER_CONFIG_OTV_ENV */
int X_NDS_OS_Print10(char* format, X10 parm)
{
	XTV_Harm_trace(format, parm[0], parm[1], parm[2], parm[3], parm[4],
                         parm[5], parm[6], parm[7], parm[8], parm[9]);

	return X_NDS_OS_STATUS_OK;
}

#endif /* not XTVSER_CONFIG_OTV_ENV */

#if defined(XTVSER_CONFIG_WATCHDOG_ON)
int FindTaskInWatchdog(unsigned long task_handle) 
{
	XDEBUG_DEFINE_FUNC("FindTaskInWatchdog")

	int slot, first_free_slot = 0;
	TASK_DESC task_desc;

	// Dynamic task creation support
	for (slot = 1; slot < X_NDS_MAX_TASK_WATCHABLE; slot++) 
	{
		if (X_NDS_watchdog[slot].status == NDS_FREE)
		{
			if (first_free_slot == 0) 
			{
				// Save the first free slot, and loop on
				X_NDS_watchdog[slot].status = NDS_IN_USE;
				first_free_slot = slot;
			}
			continue;
		}
		// Status is not NDS_FREE, check the task handle
		if(X_NDS_watchdog[slot].task_handle == task_handle)
		{
			// The task already exists, free the temp slot, and return the real slot
			// In case there were no free entries, first_free_slot is 0 and no harm done
			X_NDS_watchdog[first_free_slot].status = NDS_FREE;
			return slot;
		}
	}

	// If arrived here, we did not find the task handle in the table
	// Set the properties
	XDEBUG_CAUTION_2(0u, "Found an empty slot for task 0x%X at %d.",task_handle, first_free_slot)
		X_NDS_watchdog[first_free_slot].task_handle = task_handle;
	X_NDS_watchdog[first_free_slot].sleep_counter = 0;
	X_NDS_watchdog[first_free_slot].msg_counter = 0;
	X_NDS_watchdog[first_free_slot].sem_counter = 0;
	X_NDS_watchdog[first_free_slot].last_semaphore = 0;
	X_NDS_watchdog[first_free_slot].pending_semaphore = 0;
	taskInfoGet(task_handle, &task_desc);
	strcpy(X_NDS_watchdog[first_free_slot].process_abbreviation,task_desc.td_name);
	X_NDS_watchdog[first_free_slot].priority = task_desc.td_priority;

	return first_free_slot;
}
#ifdef XTVSER_CONFIG_WATCHDOG_HOOK_PACE_ON
// On Broadcom platforms, dynamic tasks are created.
// So we'll monitor only the relevant tasks, we have to hook taskDelete
// and update the watchdog table as needed.
int taskDelete(int tid)
{
	XDEBUG_DEFINE_FUNC("taskDelete")

	int status, slot;
	slot = FindTaskInWatchdog(tid);
	status = paceTaskDelete(tid);
	X_NDS_watchdog[slot].status = NDS_FREE;
	XDEBUG_ERROR_2(0u, "Cleared 0x%X at %d.",tid, slot)
	return status;
}

int taskDelay(int ticks)
{
	int slot,status;
	slot = FindTaskInWatchdog(taskIdSelf());
	if (X_NDS_watchdog[slot].called_from_xosglue == XFALSE)
	{
		X_NDS_watchdog[slot].sleep_counter++;
		X_NDS_watchdog[slot].status = PENDING_DELAY;
	}
	X_NDS_watchdog[slot].called_from_xosglue = XFALSE;

	status = paceTaskDelay(ticks);

	// no need to if again, at most we'll be written on X_NDS...
	X_NDS_watchdog[slot].status = NDS_IN_USE;

	return status;
}

int semTake(SEM_ID id, int timeout)
{
	int slot,status;
	slot = FindTaskInWatchdog(taskIdSelf());
	if (X_NDS_watchdog[slot].called_from_xosglue == XFALSE)
	{
		X_NDS_watchdog[slot].sleep_counter++;
		X_NDS_watchdog[slot].status = PENDING_SEMAPHORE;
	}
	X_NDS_watchdog[slot].called_from_xosglue = XFALSE;

	status = paceSemTake(id, timeout);

	// no need to if again, at most we'll be written on X_NDS...
	X_NDS_watchdog[slot].status = NDS_IN_USE;

	return status;
}

int msgQReceive(MSG_Q_ID	msgQId,       /* message queue from which to receive */
				char *      buffer,       /* buffer to receive message */
				UINT        maxNBytes,    /* length of buffer */
				int         timeout       /* ticks to wait */)
{
	int slot,status;
	slot = FindTaskInWatchdog(taskIdSelf());
	if (X_NDS_watchdog[slot].called_from_xosglue == XFALSE)
	{
		X_NDS_watchdog[slot].sleep_counter++;
		X_NDS_watchdog[slot].status = PENDING_MESSAGE;
	}
	X_NDS_watchdog[slot].called_from_xosglue = XFALSE;

	status = paceMsgQReceive(msgQId, buffer, maxNBytes, timeout);

	// no need to if again, at most we'll be written on X_NDS...
	X_NDS_watchdog[slot].status = NDS_IN_USE;

	return status;
}
#endif /* XTVSER_CONFIG_WATCHDOG_HOOK_PACE_ON */
#endif /* XTVSER_CONFIG_WATCHDOG_ON */

#ifdef XTVSER_CONFIG_CPU_MIPS


/*******************************************************************************
*
* X_NDS_OS_DumpStackLow - print function name and argument, registered with 
* vxworks in X_NDS_OS_DumpStack 
*
* RETURNS: OK or ERROR
*/
static void X_NDS_OS_DumpStackLow ( INSTR *caller, int func, int nargs,  int *args)
{
	XDEBUG_DEFINE_FUNC("DumpStackLow")

	char buf [250];
	int ix;
	int len = 0;

	len += sprintf (&buf [len], "caller: %#10x: func: %#10x args: (%d)(", (int)caller, func, nargs);
	for (ix = 0; ix < nargs; ix++)
	{
		if (ix != 0)
			len += sprintf (&buf [len], ", ");
		len += sprintf (&buf [len], "%#x", args [ix]);
	}

	len += sprintf (&buf [len], ")\n");

	XDEBUG_ERROR_1( 0u,"%s", buf);
}


/*******************************************************************************
*
* X_NDS_OS_DumpStack - stack trace
*
* RETURNS: OK or ERROR
*/

int X_NDS_OS_DumpCallStack(WIND_TCB *pTcb)
{
	REG_SET regs;

	if (pTcb == NULL)
		return (ERROR);

	taskRegsGet ((int)pTcb, &regs);
	trcStack (&regs, (FUNCPTR) X_NDS_OS_DumpStackLow, (int)pTcb);

	return (OK);
}


/* See 'See MIPS run' for an explanation */
char *causeStrings[] = {
  "INT", "MOD", "TLBL", "TLBS", "ADEL", "ADES", "IBE", "DBE", "SYSCALL", "BP", "RI", "CpU", "OV", "TRAP", "NONE", "FPE", 
"CUST1", "CUST2", "C2E", "RES", "RES", "MDMX", "WATCH", "MCHECK", "THREAD", "DSP", "RES", "RES", "CACHE", "RES" };   

void X_NDS_OS_MipsExceptionHandler( int      task,    /* ID of offending task             */
                                    int      vecNum,  /* exception vector number          */
                                    ESFMIPS *pEsf )   /* pointer to exception stack frame */
{
    unsigned int 	*sp      = 0x00000000,
					*currsp  = 0x00000000,
					stackLen = 0, 
/*					cause    = 0, */
					i        = 0;
    WIND_TCB *exceptedTaskControlBlock = NULL;
/*    char causeString[256]; */
    
    XDEBUG_DEFINE_FUNC("EXCEPTION")
    XDEBUG_ERROR_0(0u, "#########################################################################################################");
    XDEBUG_ERROR_0(0u, "#########################################################################################################");
    XDEBUG_ERROR_0(0u, "#########################################################################################################");

    XDEBUG_ERROR_2(0u, "EXCEPTION! in task 0x%08x VECTOR 0x%08x", task, vecNum);
	XDEBUG_ERROR_4(0u, "P1: 0x%08x P2: 0x%08x P3: 0x%08x P4: 0x%08x", 
                    pEsf->param1,
                    pEsf->param2,
                    pEsf->param3,
                    pEsf->param4);

	XDEBUG_ERROR_5(0u, "ERRNO: 0x%08x CAUSE: 0x%08x CNTXT: 0x%08x FPCSR: 0x%08x BADVA: 0x%08x", 
                    pEsf->_errno,
                    pEsf->cause,
                    pEsf->cntxt,
                    pEsf->fpcsr,
                    pEsf->badva);    
    
	XDEBUG_ERROR_0(0u, "REGISTERS");
	XDEBUG_ERROR_4(0u, "STATUS: 0x%08x PC: 0x%08x DIV_LO: 0x%08x DIV_HI: 0x%08x", 
                    pEsf->esfRegs.sr,
                    pEsf->esfRegs.pc,
                    pEsf->esfRegs.lo,
                    pEsf->esfRegs.hi);

	XDEBUG_ERROR_4(0u, "R0 : 0x%08x R8 : 0x%08x R16: 0x%08x R24: 0x%08x",
                    pEsf->esfRegs.gpreg[0],
                    pEsf->esfRegs.gpreg[8],
                    pEsf->esfRegs.gpreg[16],
                    pEsf->esfRegs.gpreg[24]);

	XDEBUG_ERROR_4(0u, "R1 : 0x%08x R9 : 0x%08x R17: 0x%08x R25: 0x%08x",
                    pEsf->esfRegs.gpreg[1],
                    pEsf->esfRegs.gpreg[9],
                    pEsf->esfRegs.gpreg[17],
                    pEsf->esfRegs.gpreg[25]);
    
	XDEBUG_ERROR_4(0u, "R2 : 0x%08x R10: 0x%08x R18: 0x%08x R26: 0x%08x",
                    pEsf->esfRegs.gpreg[2],
                    pEsf->esfRegs.gpreg[10],
                    pEsf->esfRegs.gpreg[18],
                    pEsf->esfRegs.gpreg[26]);
    
	XDEBUG_ERROR_4(0u, "R3 : 0x%08x R11: 0x%08x R19: 0x%08x R27: 0x%08x",
                    pEsf->esfRegs.gpreg[3],
                    pEsf->esfRegs.gpreg[11],
                    pEsf->esfRegs.gpreg[19],
                    pEsf->esfRegs.gpreg[27]);
    
	XDEBUG_ERROR_4(0u, "R4 : 0x%08x R12: 0x%08x R20: 0x%08x R28: 0x%08x",
                    pEsf->esfRegs.gpreg[4],
                    pEsf->esfRegs.gpreg[12],
                    pEsf->esfRegs.gpreg[20],
                    pEsf->esfRegs.gpreg[28]);
    
	XDEBUG_ERROR_4(0u, "R5 : 0x%08x R13: 0x%08x R21: 0x%08x R29: 0x%08x",
                    pEsf->esfRegs.gpreg[5],
                    pEsf->esfRegs.gpreg[13],
                    pEsf->esfRegs.gpreg[21],
                    pEsf->esfRegs.gpreg[29]);
    
	XDEBUG_ERROR_4(0u, "R6 : 0x%08x R14: 0x%08x R22: 0x%08x R30: 0x%08x",
                    pEsf->esfRegs.gpreg[6],
                    pEsf->esfRegs.gpreg[14],
                    pEsf->esfRegs.gpreg[22],
                    pEsf->esfRegs.gpreg[30]);
    
	XDEBUG_ERROR_4(0u, "R7 : 0x%08x R15: 0x%08x R23: 0x%08x R31: 0x%08x",
                    pEsf->esfRegs.gpreg[7],
                    pEsf->esfRegs.gpreg[15],
                    pEsf->esfRegs.gpreg[23],
                    pEsf->esfRegs.gpreg[31]);

    /* Try and print out what was in the stack */
    /* This next bit might well cause another exception if the stack pointer was broken !! */

    /* Start from the current sp, this is held in general purpose register 29 (r29 for short) */     
    currsp = (unsigned int*)pEsf->esfRegs.gpreg[29];
    /* Find out where the base of the stack is by getting the task control block for the excepted task */
    exceptedTaskControlBlock = taskTcb(task);
    if(exceptedTaskControlBlock)
    {
        /* SIZE OF STACK IN bytes! */
        stackLen = (exceptedTaskControlBlock->pStackBase) - (exceptedTaskControlBlock->pStackEnd);
		/* Size of stack in words */
		stackLen =  stackLen / sizeof(unsigned int);

        XDEBUG_ERROR_1(0u, "TASK \"%s\"", exceptedTaskControlBlock->objCore.name);
        XDEBUG_ERROR_3(0u, "STACK PTR: 0x%08x STACK BASE: 0x%08x STACK END : 0x%08x", 
            currsp, 
            exceptedTaskControlBlock->pStackBase, 
            exceptedTaskControlBlock->pStackEnd);

        XDEBUG_ERROR_3(0u, "STACK PTR: 0x%08x EXC STACK BASE: 0x%08x EXC STACK END : 0x%08x", 
            currsp, 
            exceptedTaskControlBlock->pExcStackBase, 
            exceptedTaskControlBlock->pExcStackEnd);

        /* There's always a chance that the stack pointer is corrupted */
        if((currsp > (unsigned int*)exceptedTaskControlBlock->pStackBase) ||
           (currsp < (unsigned int*)exceptedTaskControlBlock->pStackEnd))
        {
            XDEBUG_ERROR_0(0u, "CHECK FOR STACK UNDER/OVERFLOW, SP APPEARS TO BE OUTSIDE OF RANGE FOR STACK");
        }

		/* Print the callstack first to make sure it doesn't get lost in the debug. Sometimes the exception
		   handler seems to exit before it prints the whole stack. So this is why the callstack printing 
		   was moved earlier. */
		XDEBUG_ERROR_0(0u, "CALLSTACK:");
        X_NDS_OS_DumpCallStack(exceptedTaskControlBlock);        

		XDEBUG_ERROR_0(0u, "END OF STACK");
		sp = (unsigned int*)exceptedTaskControlBlock->pStackEnd;
		/* Go round number of words in stack / 4 as we print 4 words at a time */
        for(i = 0; i < (stackLen/4); i++)
        {
			if( (currsp >= (sp+3)) && 
			    (currsp <= (sp  )) )
			{
				XDEBUG_ERROR_5(0u, "STACK DATA: 0x%08x: 0x%08x 0x%08x 0x%08x 0x%08x <--SP", sp, *sp, *(sp+1), *(sp+2), *(sp+3));
			} 
			else
        {
				XDEBUG_ERROR_5(0u, "STACK DATA: 0x%08x: 0x%08x 0x%08x 0x%08x 0x%08x", sp, *sp, *(sp+1), *(sp+2), *(sp+3));
			}
			sp++; /* 4 bytes */
			sp++; /* 4 bytes */
			sp++; /* 4 bytes */
			sp++; /* 4 bytes */
        }
		XDEBUG_ERROR_0(0u, "START OF STACK");
    }
    
    /* Display what the cause register held */
 /*   cause = pEsf->cause & 0x1f;
    XDEBUG_ERROR_1(0u, "CAUSE Register indicates : %s ", causeString[cause]);*/
    
    /* Tell VXworks to stop this task - not sure about this because we may well be in the exception task now*/
    taskSuspend(0);
    /* Should never get here - but don't hog the CPU if it does as we want to give xdebug a chance to run*/
    while(1)
    {
		vecNum = vecNum; /* compilation without warnings! */
		taskDelay((int)1000);
    }
}
#endif

/**************************************************
 *   X_NDS_OS_AddExceptionHook
 **************************************************
 * Override the VxWorks exception handler with 
 * a function that can output via XDebug
 **************************************************
 * Parameters  void
 **************************************************
 *  Return values: void
 */
#ifdef XTVSER_CONFIG_CPU_MIPS
		void X_NDS_OS_AddExceptionHook(void)
			{ excHookAdd((FUNCPTR)X_NDS_OS_MipsExceptionHandler); };
#endif
/******************************************************************************/
int IsEqualTask(unsigned long taskID1, unsigned long taskID2)
{
	return ( taskID1 == taskID2 );
}
/********************************************************************************/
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
		if( IsEqualTask( (unsigned long)X_NDS_task[ slot ].task, *p_task_id ) )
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
		if( IsEqualTask( (unsigned long)X_NDS_task[ slot ].task, task_id ) )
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
	XDEBUG_DEFINE_FUNC("X_NDS_OS_Init")
	
	switch( g_init )
	{
	case E_XOSGLUE_NOT_INIT:
		memset( (void*)X_NDS_task, 0, sizeof(X_NDS_task) );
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
		XOSGLUE_XDEBUG_REGISTER(stat,XOSGLUE_VersionString);
		if( 0 == stat )
		{
			g_init = E_XOSGLUE_FULL_INIT;
		}
		break; /* break !!! */
	case E_XOSGLUE_FULL_INIT:
		XDEBUG_WARNING_0(0u,"OS already fully initiated");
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Term)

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
