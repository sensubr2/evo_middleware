#include <stdio.h>
#include <string.h>

#include	"xosglue_defs.h"
#include    "xporting.h"
#include    "xp_os20.h"
#include    "xtvser_common.h"

XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("xp_os20.c", XOSGLUE_COMP)

void            trace (const char *format,...);
#define Trace(x) trace x

#if (defined XTVSER_CONFIG_OTV_ENV) && (defined XTVSER_CONFIG_OPENTV_CORE11)
#define CaDebugPrintLine(text_pointer) trace(text_pointer)
#elif defined XTVSER_CONFIG_OTV_ENV
#define CaDebugPrintLine(text_pointer) o_printf("%s\n",text_pointer)
#endif /* XTVSER_CONFIG_OTV_ENV */

#define X_NDS_MAX_PROC_NAME 10

const static priorities [] =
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

#define X_FIRST_PROCESS_HANDLE	100

typedef struct
{
	int						status;
	char					process_abbreviation[X_NDS_MAX_PROC_NAME];
	X_NDS_OS_MAIN_FUNCTION	*task_main_function;
	task_t					*task;
	int						priority;
	void					*queue;
	int						max_queue_count;
	int						queue_count;
	void					*argv;
	unsigned long			stack_base_addrs;
	unsigned long			stack_size;
} X_NDS_TASK;

typedef struct
{
   char *abbrivation;
   void *stack;
   void *queue;
} NDS_TASK_DEF;

static X_NDS_TASK       X_NDS_task[X_NDS_MAX_TASK];
static int lastsem=0;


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
 *  STATUS_OK    - if task was successfully created
 *  STATUS_FAIL  - if task was not created for any reason.
 */
#define NDS_FREE     0
#define NDS_IN_USE   1

static void Default_main_function (void *data)
{
	int slot = (int)data;
	X_NDS_task[slot].stack_base_addrs = (unsigned long)&slot;

#ifdef XOSGLUE_CONFIG_DEBUG_ON
	{
		char prn_buf[128];
		sprintf((char *)prn_buf, "NDS. XOS Task start [%d]: %s on %p", slot,
				X_NDS_task[slot].process_abbreviation,
				X_NDS_task[slot].task_main_function);
		CaDebugPrintLine(prn_buf);
	}
#endif
	X_NDS_OS_ReleaseSemaphore( g_sem_handle );
	if (X_NDS_task[slot].task_main_function != NULL)
	{
		X_NDS_task[slot].task_main_function( X_NDS_task[slot].argv );
	}
}

int X_NDS_OS_CreateProcess (char                    *process_abbreviation,
                            X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                            int                     priority_index,
                            unsigned long           stack_size,
                            unsigned long           queue_size,
                            int                     queue_item_size,
                            unsigned long           *process_handle)
{
	int            j;
	int            free_slot, ProcessHandle;
	int            call_rslt;
	char           Str[100];
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;
	XDEBUG_DEFINE_FUNC("X_NDS_OS_CreateProcess")

   free_slot = -1;

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

	for (j = 0; j < sizeof (X_NDS_task) / sizeof (X_NDS_task[0]); j++)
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

	if (free_slot != -1)
   {
	  /* To prevent having 2 processes with same handle (1 from the Verifer porting 
	     layer and the other is from this porting layer) we will use different numbers 
		 of handles */
	  ProcessHandle = free_slot + X_FIRST_PROCESS_HANDLE;

      X_NDS_task[free_slot].status = NDS_IN_USE;
      X_NDS_task[free_slot].task_main_function = task_main_function;
	  X_NDS_task[free_slot].argv = NULL;
      strncpy (X_NDS_task[free_slot].process_abbreviation,
         process_abbreviation,
         sizeof (X_NDS_task[free_slot].process_abbreviation) - 1);

      strcpy (Str, process_abbreviation);
      strcat (Str, "_task_main_function");
	  X_NDS_task[free_slot].stack_size = stack_size;

	  XDEBUG_EXTBEFORE_3( 0u, "process_create call, free_slot = %d, stack_size = %d, priority = %d",
							free_slot, X_NDS_task[free_slot].stack_size, priorities[priority_index] );
      X_NDS_task[free_slot].task = process_create( Default_main_function,
												 (void *) free_slot,
												 (void   *) 0,
												 (size_t)X_NDS_task[free_slot].stack_size,
												 priorities[priority_index]);
	  XDEBUG_EXTAFTER_1( 0u, "process_create return task = 0x%08X", X_NDS_task[free_slot].task );
/*
      task = task_create(Default_main_function, (void *) free_slot,
         stack_size, priorities[priority_index],
         Str, (task_flags_t) 0);
*/
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Task[%d]: %10s %p", free_slot, X_NDS_task[free_slot].process_abbreviation, X_NDS_task[free_slot].task );
			CaDebugPrintLine(prn_buf);
		}
#endif
      if ( X_NDS_task[free_slot].task == NULL ) {
         call_rslt = X_NDS_OS_STATUS_FAIL;
      }
      else {
         call_rslt = X_NDS_OS_STATUS_OK;
      }


      if (call_rslt != 0)
      {
         X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
         return (-1);
      }
	  XDEBUG_EXTBEFORE_2( 0u, "message_create_queue call, queue_item_size = %d, queue_size = %d",
							queue_item_size, queue_size );
      X_NDS_task[free_slot].queue =
					message_create_queue((size_t)queue_item_size,(unsigned int)queue_size);
	  XDEBUG_EXTAFTER_1( 0u, "message_create_queue return queue = 0x%08X", X_NDS_task[free_slot].queue );

      if (X_NDS_task[free_slot].queue == 0)
         call_rslt = X_NDS_OS_STATUS_FAIL;
      else
         call_rslt = X_NDS_OS_STATUS_OK;

      if (call_rslt != 0)
      {
         X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
         return (-1);
      }

      X_NDS_task[free_slot].queue_count = 0;
      X_NDS_task[free_slot].max_queue_count = (int)queue_size;

      *process_handle = ProcessHandle;
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Task[%d]: %s %p queue %p handle %p", free_slot,
					X_NDS_task[free_slot].process_abbreviation, X_NDS_task[free_slot].task, X_NDS_task[free_slot].queue, ProcessHandle );
			CaDebugPrintLine(prn_buf);
		}
#endif
	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
	  XDEBUG_LOW_REPORT_2(0u, "Task %s task handle = %d",*process_abbreviation, process_handle);	
      return 0;
   }
   else
   {
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
      return (-1);
   }
}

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
int X_NDS_OS_CreateProcessWithArgs(
								    char                    *process_abbreviation,
									X_NDS_OS_MAIN_FUNCTION  *task_main_function,
									void					*argv,
									int                     priority_index,
									unsigned long           stack_size,
									unsigned long           queue_size,
									int                     queue_item_size,
									unsigned long           *process_handle)
{
	XDEBUG_DEFINE_FUNC ("X_NDS_OS_CreateProcessWithArgs")
	int		j;
	int		free_slot;
	int		ProcessHandle;
	int		call_rslt;
	char	Str[100];

	free_slot = -1;
	for (j = 0; j < sizeof (X_NDS_task) / sizeof (X_NDS_task[0]); j++)
	{
		if (X_NDS_task[j].status == NDS_FREE)
		{
			free_slot = j;
			break;
		}
	}

	if (free_slot != -1)
	{
		/* To prevent having 2 processes with same handle (1 from the Verifer porting 
			layer and the other is from this porting layer) we will use different numbers 
			of handles */
		ProcessHandle = free_slot + X_FIRST_PROCESS_HANDLE;

		X_NDS_task[free_slot].status = NDS_IN_USE;
		X_NDS_task[free_slot].task_main_function = task_main_function;
		X_NDS_task[free_slot].argv = argv;
		strncpy (X_NDS_task[free_slot].process_abbreviation,
				process_abbreviation,
				sizeof (X_NDS_task[free_slot].process_abbreviation) - 1);

		strcpy (Str, process_abbreviation);
		strcat (Str, "_task_main_function");
		X_NDS_task[free_slot].stack_size = stack_size;

	  XDEBUG_EXTBEFORE_3( 0u, "process_create call, free_slot = %d, stack_size = %d, priority = %d",
							free_slot, X_NDS_task[free_slot].stack_size, priorities[priority_index] );
        X_NDS_task[free_slot].task = process_create( Default_main_function,
													(void*) free_slot,
													(void*) 0,
													(size_t)X_NDS_task[free_slot].stack_size,
													priorities[priority_index] );
	  XDEBUG_EXTAFTER_1( 0u, "process_create return task = 0x%08X", X_NDS_task[free_slot].task );
/*
      task = task_create(Default_main_function, (void *) free_slot,
         stack_size, priorities[priority_index],
         Str, (task_flags_t) 0);
*/
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Task[%d]: %10s %p", free_slot, X_NDS_task[free_slot].process_abbreviation, X_NDS_task[free_slot].task );
			CaDebugPrintLine(prn_buf);
		}
#endif
      if ( X_NDS_task[free_slot].task == NULL ) {
         call_rslt = X_NDS_OS_STATUS_FAIL;
      }
      else {
         call_rslt = X_NDS_OS_STATUS_OK;
      }


      if (call_rslt != 0)
      {
         X_NDS_task[free_slot].status = 0;
         return (-1);
      }
	  XDEBUG_EXTBEFORE_2( 0u, "message_create_queue call, queue_item_size = %d, queue_size = %d",
							queue_item_size, queue_size );
      X_NDS_task[free_slot].queue =
			       message_create_queue((size_t)queue_item_size,(unsigned int)queue_size);
	  XDEBUG_EXTAFTER_1( 0u, "message_create_queue return queue = 0x%08X", X_NDS_task[free_slot].queue );

      if (X_NDS_task[free_slot].queue == 0)
         call_rslt = X_NDS_OS_STATUS_FAIL;
      else
         call_rslt = X_NDS_OS_STATUS_OK;

      if (call_rslt != 0)
      {
         X_NDS_task[free_slot].status = 0;
         return (-1);
      }

      X_NDS_task[free_slot].queue_count = 0;
      X_NDS_task[free_slot].max_queue_count = (int)queue_size;

      *process_handle = ProcessHandle;
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Task[%d]: %s %p queue %p handle %p", free_slot,
					X_NDS_task[free_slot].process_abbreviation, X_NDS_task[free_slot].task, X_NDS_task[free_slot].queue, ProcessHandle );
			CaDebugPrintLine(prn_buf);
		}
#endif
	  XDEBUG_LOW_REPORT_2(0u, "Task %s task handle = %d",*process_abbreviation, process_handle);	
      return 0;
   }
   else
   {
      return (-1);
   }
}

#ifdef XOSGLUE_CHECK_QUEUE /* Debug output enabled */
	void dbg_check_queue(int process_slot, char* func_name, int line, char* file )
	{
		char prn_buf[128];

		if( ( ( X_NDS_task[process_slot].queue_count >= 10 ) && ( 0 == X_NDS_task[process_slot].queue_count%5 ) ) ||
			( X_NDS_task[process_slot].queue_count >= ( X_NDS_task[process_slot].max_queue_count / 2 ) ) )
		{
			sprintf((char *)prn_buf, "%s:%d %s > task ID=0x%08X %s(%p), queue = %p counter %d/%d",
				file, line, func_name, 
				X_NDS_task[process_slot].task,
				X_NDS_task[process_slot].process_abbreviation,
				X_NDS_task[process_slot].task_main_function,
				X_NDS_task[process_slot].queue,
				X_NDS_task[process_slot].queue_count,
				X_NDS_task[process_slot].max_queue_count );
			CaDebugPrintLine( prn_buf );
			sprintf((char *)prn_buf, "%s:%d %s > priority = %d, stack_base_addrs = %p, stack_size = %d",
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
 *  STATUS_OK    - if message was successfully sent
 *  STATUS_FAIL  - if message was not send for any reason.
 */
int X_NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
   int sig_stat;
   unsigned long *msg_p;
   unsigned long process_slot;

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;
   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Send_Message", __LINE__, __FILE__ );
      if (X_NDS_task[process_slot].queue_count < X_NDS_task[process_slot].max_queue_count)
      {
         X_NDS_task[process_slot].queue_count++;
         msg_p = (unsigned long *) message_claim(X_NDS_task[process_slot].queue);
         *msg_p = message;
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Send_Message queue %p, msg %d", X_NDS_task[process_slot].queue, message);
			CaDebugPrintLine(prn_buf);
		}
#endif
         message_send(X_NDS_task[process_slot].queue, (void *) msg_p);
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
 *  STATUS_OK    - if message was received
 *  STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_Message (unsigned long process_handle, unsigned long *message)
{
   unsigned char sig_stat;
   unsigned long *msg_p;
   unsigned long process_slot;

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;

   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Get_Message queue %p", X_NDS_task[process_slot].queue);
			CaDebugPrintLine(prn_buf);
		}
#endif
	   dbg_check_queue( process_slot, "X_NDS_OS_Get_Message", __LINE__, __FILE__ );
      msg_p = (unsigned long *) message_receive(X_NDS_task[process_slot].queue);
      *message = *msg_p;
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Get_Message msg %d", *message);
			CaDebugPrintLine(prn_buf);
		}
#endif
      message_release(X_NDS_task[process_slot].queue, (void *) msg_p);
      X_NDS_task[process_slot].queue_count--;
      sig_stat = X_NDS_OS_STATUS_OK;
      return 0;
   }
   *message = 0xffffffff;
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
 *  STATUS_OK    - if semaphore was successfully created
 *  STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	int status;
	semaphore_t *sem;

	status = X_NDS_OS_STATUS_OK;

	if( lastsem < X_NDS_MAX_SEM )
	{
		XDEBUG_EXTBEFORE_1( 0u, "semaphore_create_priority_timeout call, init_val = %d",
							init_val );
		sem = semaphore_create_priority_timeout(init_val);
		XDEBUG_EXTAFTER_1( 0u, "semaphore_create_priority_timeout return sem_handle = 0x%08X", sem );

		if (!sem) 
		{
			status = X_NDS_OS_STATUS_FAIL;
		}

		if (status == X_NDS_OS_STATUS_OK)
		{
			*sem_handle = (void *)sem;
		lastsem++;
		}
    }
	else
	{
		*sem_handle = 0;
		status = X_NDS_OS_STATUS_FAIL;
	}

#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS CreateSemaphore status %d, sem_handle %p", status, sem_handle);
			CaDebugPrintLine(prn_buf);
		}
#endif

    return (status);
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
	semaphore_signal(sem_handle);
   return 0;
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
int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem, unsigned long timeout)
{
    clock_t ct;
    semaphore_t *tt;
    int result;
	int status;

	status = X_NDS_OS_STATUS_OK;

    tt = (semaphore_t *)sem;

    if (timeout)
    {
        ct = time_plus(time_now(), (clock_t)timeout);
        result = semaphore_wait_timeout(tt, &ct);
    }
    else
    {
        result = semaphore_wait_timeout(tt, TIMEOUT_INFINITY);
    }

    if (result)
    {
		status = X_NDS_OS_STATUS_TIMEOUT;
	}

#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "X_NDS_OS_RequestSemaphoreWithTimeout timeout %d, status %d", timeout, status);
			CaDebugPrintLine(prn_buf);
		}
#endif

    return status;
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
   return X_NDS_OS_RequestSemaphoreWithTimeout( sem_handle, (unsigned long)TIMEOUT_INFINITY );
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
   interrupt_lock();
}
void   X_NDS_OS_Exit_Critical (void)
{
   interrupt_unlock();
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
  return X_NDS_OS_TICKS_PER_SECOND;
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
   task_delay ( (unsigned int)delay );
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

   time = time_now();
   return time;
}

/**************************************************
 *   X_NDS_OS_Send_MessageEx
 **************************************************
 * Sends variable length message to the process
 * defined by process_handle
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
   int sig_stat;
   void *msg_p;
   unsigned long process_slot;

   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;
   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Send_MessageEx", __LINE__, __FILE__ );
      if (X_NDS_task[process_slot].queue_count < X_NDS_task[process_slot].max_queue_count)
      {
         X_NDS_task[process_slot].queue_count++;
         msg_p = (void *) message_claim(X_NDS_task[process_slot].queue);
         memcpy(msg_p,item,item_size);
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
      /*-----------------09/03/2000 10:14PM---------------
       * Should be implemented but skiped for now
       * --------------------------------------------------*/
/*      char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Send_Message queue %p, msg %d", NDS_task[process_handle].queue, message);
      CaDebugPrintLine(prn_buf);*/
		}
#endif
         message_send(X_NDS_task[process_slot].queue, (void *) msg_p);
         sig_stat = X_NDS_OS_STATUS_OK;
         return (sig_stat);
      }
   }
   return 1;
}

/**************************************************
 *   X_NDS_OS_Get_MessageEx
 **************************************************
 * Receives variable length message sent to the
 * process defined by process_handle.
 * It is a blocking call.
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
   unsigned char sig_stat;
   void *msg_p;
   unsigned long process_slot;


   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;


   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
       (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
			char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. XOS Get_Message queue %p", X_NDS_task[process_slot].queue);
			CaDebugPrintLine(prn_buf);
		}
#endif
	   dbg_check_queue( process_slot, "X_NDS_OS_Get_MessageEx", __LINE__, __FILE__ );
      msg_p = (void*) message_receive(X_NDS_task[process_slot].queue);
      memcpy(item,msg_p,max_len);
#ifdef XOSGLUE_CONFIG_DEBUG_ON
		{
/*-----------------09/03/2000 10:12PM---------------
 * should be implemented, Skiped for now      AL
 * --------------------------------------------------*/
/*      char prn_buf[128];
			sprintf((char *)prn_buf, "NDS. OS Get_Message msg %d", *message);
      CaDebugPrintLine(prn_buf);*/
		}
#endif
      message_release(X_NDS_task[process_slot].queue, (void *) msg_p);
      X_NDS_task[process_slot].queue_count--;
      sig_stat = X_NDS_OS_STATUS_OK;
      return 0;
   }
   return 1;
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

   task_t *t;
   t = task_id();

   return (unsigned long)t;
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
	o_printf (
		format,
		parm[0], parm[1], parm[2], parm[3], parm[4],
		parm[5], parm[6], parm[7], parm[8], parm[9] );

	return X_NDS_OS_STATUS_OK;
}

#else /* not XTVSER_CONFIG_OTV_ENV */
int X_NDS_OS_Print10(char* format, X10 parm)
{
	char debug_string[400];

	sprintf((void*)debug_string, format,
				parm[0], parm[1], parm[2], parm[3], parm[4],
				parm[5], parm[6], parm[7], parm[8], parm[9] );

	Trace((debug_string));
	Trace(("\n\r"));

	return X_NDS_OS_STATUS_OK;
}

#endif /* not XTVSER_CONFIG_OTV_ENV */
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
		stack_usage = (int)((long)X_NDS_task[ slot ].stack_base_addrs - (long)&stack_usage);
		if( stack_usage < 0 )
		{
			stack_usage = -stack_usage;
		}
		*p_stack_usage_bytes = (unsigned long)(stack_usage + (int)OS_CONSUME_STACK_SIZE);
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
		XDEBUG_WARN_0(0u,"OS already fully initiated");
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
