/********************************************************************
 * X_CNXT_KAL.C
 * ----------
 * Digital Verifier - Conexant related definitions in portable format
 *
 * (C)Copyright 1997 NDS plc - All Rights Reserved.
 *
 * Created by Aharon Rozenhauz, July 2005    ??????????????
 * Modifed for XTV by Danny Shavit, November 2005
*******************************************************************/
#include <stdio.h>
#include <string.h>
#include "xosglue_defs.h"
#include "xporting.h"
#include "xp_cnxt_kal.h"

/*
XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("xp_cnxt_kal.c", XOSGLUE_COMP)
*/

#define X_KAL_MESSAGE_SIZE 16
#define DEBUG_PRINT_LINE(S)          cnxt_kal_trace(CNXT_TRACE_LEVEL_ALWAYS ,"%s\n",(S));
/* #define DEBUG_PRINT_LINE(S)            CaDebugPrintLine(S); */


const static int priorities [] =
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

typedef struct
{
	int						status;
	char					process_abbreviation[X_NDS_MAX_PROC_NAME];
	X_NDS_OS_MAIN_FUNCTION	*task_main_function;
	int						priority;
	CNXT_THREAD_ID			task;
	CNXT_QUEUE_ID			queue;
	u_int8					*queue_buf;
	int						max_queue_count;
	int						queue_item_size; /* Bytes */
	int						queue_count;
	void					**queue_buf_handles;
	unsigned long			stack_base;
	unsigned long			stack_size;
} X_NDS_TASK;

static void *queue_buf_handles[X_MAX_XTV_MESSAGES];
static int queue_buf_handles_index = 0;

static u_int8 queue_buf[X_NDS_MAX_QUEUES_SIZE_IN_BYTES];
static int queue_index = 0;

static X_NDS_TASK        X_NDS_task[X_NDS_MAX_TASK];
/* Used as index to create unique task names for kal usage */
static int lasttask=0;
/* Used as index to create unique semaphore names for kal usage */
static int lastsem=0;
static CNXT_CRIT_STATE prev_int_level;
static int AllocMsgBuf(X_NDS_TASK *NDS_task_header, unsigned char **msg_buf);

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
#define X_NDS_FREE     0
#define X_NDS_IN_USE   1

void X_Default_main_function (int argc, void **data)
{
	int slot = (int)data;
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */
	{
		char prn_buf[128];
		sprintf((char *)prn_buf, "X_NDS_OS Task start [%d]: %s on %p", slot,
				X_NDS_task[slot].process_abbreviation,
				X_NDS_task[slot].task_main_function);
		DEBUG_PRINT_LINE(prn_buf);
	}
#endif
#endif
	X_NDS_task[slot].stack_base = (unsigned long)&slot;
	
	X_NDS_OS_ReleaseSemaphore( g_sem_handle );

	X_NDS_task[slot].task_main_function( NULL );

	X_NDS_task[slot].status = 0;
	cnxt_kal_qu_destroy(X_NDS_task[slot].queue);
	cnxt_kal_thread_terminate();
}


int X_NDS_OS_CreateProcess (char                  *process_abbreviation,
                          X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                          int                     priority_index,
                          unsigned long           stack_size,
                          unsigned long           queue_size,
                          int                     queue_item_size,
                          unsigned long           *process_handle)
{
	int            j;
	unsigned int   i, kal_task_num;
	int            free_slot;
	int            call_rslt;
	char           str[5];
	CNXT_STATUS    result;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;

#ifdef DEBUG_OUTPUT_ON         /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */
   char str[128];
#endif
#endif
   
   free_slot = -1;

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

   for (j = 0; j < X_NDS_MAX_TASK; j++)
   {
      if (X_NDS_task[j].status == X_NDS_FREE)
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
   
   if ( (free_slot != -1) && (queue_buf_handles_index < X_MAX_XTV_MESSAGES))
   {
      X_NDS_task[free_slot].status = X_NDS_IN_USE;
      
      strncpy (X_NDS_task[free_slot].process_abbreviation,
         process_abbreviation,
		min(X_NDS_MAX_PROC_NAME, strlen(process_abbreviation) - 1));
      /* create the kal process name. Size is 4 for competability purposes */
	
	  /* update process running index, to be used as kal process/queue number */
      X_NDS_OS_Enter_Critical();
      kal_task_num = lasttask++;
      X_NDS_OS_Exit_Critical();
	  sprintf(str, "XP%02x", kal_task_num);
	  str[4] = 0;
	  /* fill unused characters with dots */
      for (j=(strlen(process_abbreviation) - 1); j<X_NDS_MAX_PROC_NAME-5;j++)
            (X_NDS_task[free_slot].process_abbreviation)[j] = '.';
	  /* Overwrite the last 4 characters of process name with the kal process name */
	  strncpy (&(X_NDS_task[free_slot].process_abbreviation[X_NDS_MAX_PROC_NAME-5]), str, 4);
      X_NDS_task[free_slot].process_abbreviation[X_NDS_MAX_PROC_NAME-1] = 0;
 
	  X_NDS_task[free_slot].queue_buf = &queue_buf[queue_index];
      queue_index += (queue_size * queue_item_size);
      X_NDS_task[free_slot].queue_buf_handles = &queue_buf_handles[queue_buf_handles_index];
      queue_buf_handles_index += queue_size;

      for(i = 0; i < queue_size; i++)
      {
         X_NDS_task[free_slot].queue_buf_handles[i] =
            &X_NDS_task[free_slot].queue_buf[i * queue_item_size];
      }

      X_NDS_task[free_slot].queue_count = 0;
      X_NDS_task[free_slot].max_queue_count = (int)queue_size;
      X_NDS_task[free_slot].queue_item_size = queue_item_size;
      
      result = cnxt_kal_qu_create(queue_size, str, &X_NDS_task[free_slot].queue);

      if (result == CNXT_STATUS_OK)
         call_rslt = X_NDS_OS_STATUS_OK;
      else
	  {
         X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
         return (X_NDS_OS_STATUS_FAIL);
	  }
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */
      {
         sprintf((char *)str, "X_NDS_OS Task[%d] queue created: %s %lu", free_slot, X_NDS_task[free_slot].process_abbreviation, X_NDS_task[free_slot].task);
         DEBUG_PRINT_LINE(str);
      }
#endif
#endif

      X_NDS_task[free_slot].task_main_function = task_main_function;
	  X_NDS_task[free_slot].stack_size = stack_size;

	  XDEBUG_EXTBEFORE_4( 0u, "cnxt_kal_thread_create call, name = %s, task_param = %d, stack_size = %d, prioriti = %d",
							str, free_slot, X_NDS_task[free_slot].stack_size, priorities[priority_index] );
      result = cnxt_kal_thread_create( X_Default_main_function,
										0,
										(void**) free_slot,
										X_NDS_task[free_slot].stack_size,
										(u_int8)priorities[priority_index],
										str,
										&X_NDS_task[free_slot].task);
	  XDEBUG_EXTAFTER_2( 0u, "cnxt_kal_thread_create return stat = %d, task = 0x%08X", result, X_NDS_task[free_slot].task );

	  if (result == CNXT_STATUS_OK)
      {
         call_rslt = X_NDS_OS_STATUS_OK;
      }
      else
      {
         X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
         return X_NDS_OS_STATUS_FAIL;
      }


      *process_handle = free_slot;
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */
      {
         sprintf((char *)str, "X_NDS_OS Task[%d] created: %s %lu queue %lu", free_slot,
            X_NDS_task[free_slot].process_abbreviation, X_NDS_task[free_slot].task, X_NDS_task[free_slot].queue );
            DEBUG_PRINT_LINE(str);
      }
#endif
#endif
	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
      return X_NDS_OS_STATUS_OK;
   }
   else
   {
#ifdef DEBUG_OUTPUT_ON        /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */

	   if ( free_slot == -1)
	   {
			sprintf(str, "There is no more free slot for creating a process");
	   }
	   else /* queue_buf_handles_index >= X_MAX_XTV_MESSAGES */
	   {
		   sprintf(str, " queue_buf_handles_index = %d  >= X_MAX_XTV_MESSAGES %d"queue_buf_handles_index, X_MAX_XTV_MESSAGES);
	   }	
	   DEBUG_PRINT_LINE(str);
#endif
#endif
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
	   return X_NDS_OS_STATUS_FAIL;
   }
}

/**************************************************
*   AllocMsgBuf - Commit a pre allocated message buffer
**************************************************/
static int AllocMsgBuf(X_NDS_TASK *NDS_task_header, unsigned char **msg_buf)
{
   int rc;

   rc = X_NDS_OS_STATUS_FAIL;
   X_NDS_OS_Enter_Critical();
   if(NDS_task_header->queue_count < NDS_task_header->max_queue_count)
   {
	   /* Allocate next free message buffer */
      *msg_buf = NDS_task_header->queue_buf_handles[NDS_task_header->queue_count];
      NDS_task_header->queue_count++;
      rc = X_NDS_OS_STATUS_OK;
   }
   X_NDS_OS_Exit_Critical();
   return rc;
}

/**************************************************
*   FreeMsgBuf - Free a pre allocated message buffer
**************************************************/
static int FreeMsgBuf(X_NDS_TASK *NDS_task_header, unsigned char *msg_buf)
{
   int rc;

   rc = X_NDS_OS_STATUS_FAIL;
   X_NDS_OS_Enter_Critical();
   if(NDS_task_header->queue_count)
   {
      NDS_task_header->queue_count--;
      /* Save address of returned message buffer. Note: it is not ordered. */
	  NDS_task_header->queue_buf_handles[NDS_task_header->queue_count] = msg_buf;
      rc = X_NDS_OS_STATUS_OK;
   }
   X_NDS_OS_Exit_Critical();
   return rc;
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
   int sig_stat;
   
   sig_stat = X_NDS_OS_Send_MessageEx(process_handle, &message, sizeof(long));
   return sig_stat;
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
   int sig_stat;
   
   sig_stat = X_NDS_OS_Get_MessageEx(process_handle, message, sizeof(long));
   if (sig_stat != X_NDS_OS_STATUS_OK)
   { 
      *message = 0xffffffff;
   }
   return sig_stat;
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
   unsigned char  sig_stat;
   char           str[20];
   CNXT_STATUS    result;
   CNXT_SEM_ID    tmp_sem;
   unsigned int   kal_sem_num;
   
   sig_stat=X_NDS_OS_STATUS_FAIL;

   if (lastsem < X_NDS_MAX_SEM) {
	   /* Get the static semaphore counter and then increase it*/
	   X_NDS_OS_Enter_Critical();
      kal_sem_num = lastsem++;
      X_NDS_OS_Exit_Critical();

      sprintf(str, "X%03u", kal_sem_num);

	  XDEBUG_EXTBEFORE_2( 0u, "cnxt_kal_sem_create call, name = %s, init_val = %d",
							str, init_val );
	  result = cnxt_kal_sem_create(init_val, str, &tmp_sem);
	  XDEBUG_EXTAFTER_2( 0u, "cnxt_kal_sem_create return stat = %d, sem_handle = 0x%08X", result, tmp_sem );

	  if (result == CNXT_STATUS_OK)
      {
         sig_stat = X_NDS_OS_STATUS_OK;
      }
      *sem_handle = (void *)tmp_sem;
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */
      {
         char prn_buf[128];
         sprintf((char *)prn_buf, "X_NDS_OS_CreateSemaphore sem_handle %p\n", sem_handle);
         DEBUG_PRINT_LINE(prn_buf);
      }
#endif
#endif
   }
   return sig_stat;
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
*  X_NDS_OS_STATUS_OK    - on success.
*  X_NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
*/
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
   int sig_stat;
   CNXT_STATUS   result;
   
   sig_stat = X_NDS_OS_STATUS_FAIL;

   result = cnxt_kal_sem_put((CNXT_SEM_ID)sem_handle);
   
   if (result == CNXT_STATUS_OK)
   {
      sig_stat = X_NDS_OS_STATUS_OK;
   }
   return sig_stat;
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
	int stat;

	if( ( CNXT_KAL_WAIT_FOREVER != timeout ) && ( CNXT_KAL_NO_WAIT != timeout ) )
	{
		/* convert timeout from ticks of system clock to Ms */
		timeout = ( timeout * 1000 ) / X_NDS_OS_Time_Tick_Per_Sec();
		timeout = ( 0 == timeout ) ? 1 : timeout;
	}

	switch( cnxt_kal_sem_get( (CNXT_SEM_ID)sem_handle, timeout ) )
	{
	case CNXT_STATUS_OK:
        stat = X_NDS_OS_STATUS_OK;
		break;
	case CNXT_STATUS_TIMEOUT:
        stat = X_NDS_OS_STATUS_TIMEOUT;
		break;
	default:
        stat = X_NDS_OS_STATUS_FAIL;
		break;
	}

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
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
   return X_NDS_OS_RequestSemaphoreWithTimeout( sem_handle, CNXT_KAL_WAIT_FOREVER );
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
	cnxt_kal_critsec_begin(&prev_int_level);
}
void   X_NDS_OS_Exit_Critical (void)
{
	cnxt_kal_critsec_end(prev_int_level);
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
	cnxt_kal_thread_time_sleep(delay);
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
	u_int32 time;
   
	cnxt_kal_get_system_time(&time);
	return time;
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
			DEBUG_PRINT_LINE( prn_buf );
			sprintf((char *)prn_buf, "%s:%d %s > priority = %d, stack_base = 0x%08X, stack_size = %d",
				file, line, func_name, 
				X_NDS_task[process_slot].priority,
				X_NDS_task[process_slot].stack_base,
				X_NDS_task[process_slot].stack_size );
			DEBUG_PRINT_LINE( prn_buf );
		}
	}
#else
	#define dbg_check_queue(X,Y,L,F)
#endif

/**************************************************
*   X_NDS_OS_Send_MessageEx
**************************************************
* Sends variable length message to the process
* defined by process_handle
* The message is copied to the queue area within X_NDS_task.
* The pointer of the area is used as the message to the kal.
* Note: kal message is X_KAL_MESSAGE_SIZE bytes.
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
   int			   sig_stat;
   CNXT_STATUS	   result;
   unsigned char *msg_buf;  /* use to point to message buf un X_NDS_task */
   /* decalre a buffer to the message to be send to kal */
   unsigned char tmp_buf[X_KAL_MESSAGE_SIZE];
   
   sig_stat = X_NDS_OS_STATUS_FAIL;
   if (process_handle < X_NDS_MAX_TASK &&
      (X_NDS_task[process_handle].status == X_NDS_IN_USE))
   {
      if (X_NDS_task[process_handle].queue_count < X_NDS_task[process_handle].max_queue_count)
      {
		 dbg_check_queue( process_handle, "X_NDS_OS_Send_MessageEx", __LINE__, __FILE__ );
         AllocMsgBuf(&X_NDS_task[process_handle], &msg_buf);
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef OS_FLOW_CONTROL        /* Feature control level */
         {
            char prn_buf[128];
            sprintf((char *)prn_buf, "X_NDS_OS_Send_Message queue %lu, msg %lu", X_NDS_task[process_handle].queue, *((unsigned long *) item));
            DEBUG_PRINT_LINE(prn_buf);
         }
#endif
#endif
         memcpy (msg_buf, item, item_size);
         memcpy (tmp_buf, &msg_buf, sizeof(msg_buf));
         
		 result = cnxt_kal_qu_send(X_NDS_task[process_handle].queue, tmp_buf);
     
         if (result == CNXT_STATUS_OK)
         {
            sig_stat = X_NDS_OS_STATUS_OK;
         }
		 else
            sig_stat = X_NDS_OS_STATUS_FAIL;
      }
   }
   return (sig_stat);
}

/**************************************************
*   X_NDS_OS_Get_MessageEx
**************************************************
* Receives variable length message sent to the
* process defined by process_handle.
* It is a blocking call.
* The message is copied from the queue area within X_NDS_task.
* The pointer of the area is uses as the kal message.
* Note: kal will get X_KAL_MESSAGE_SIZE of bytes.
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
   CNXT_STATUS    result;
   unsigned char *msg_buf;  /* use to point to message buf un X_NDS_task */
   /* decalre a buffer to the message to be send to kal */
   unsigned char tmp_buf[X_KAL_MESSAGE_SIZE];
      
   if (process_handle < X_NDS_MAX_TASK)
   {
	   dbg_check_queue( process_handle, "X_NDS_OS_Get_MessageEx", __LINE__, __FILE__ );
		result = cnxt_kal_qu_receive(X_NDS_task[process_handle].queue,
									CNXT_KAL_WAIT_FOREVER, tmp_buf);
	if (result != CNXT_STATUS_OK) 
      {
         return X_NDS_OS_STATUS_FAIL;
      }
      memcpy (&msg_buf, tmp_buf, sizeof(msg_buf));
      memcpy (item, msg_buf, X_NDS_task[process_handle].queue_item_size);
      FreeMsgBuf(&X_NDS_task[process_handle], msg_buf);
      return X_NDS_OS_STATUS_OK;
   }
   return X_NDS_OS_STATUS_FAIL;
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
   CNXT_THREAD_ID task_id;
   int result;

   result = cnxt_kal_thread_id(&task_id);

   if( result != CNXT_STATUS_OK)
   {
      task_id = 0;
   }
   return ((unsigned long)task_id);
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

int X_NDS_OS_Print10(char* format,X10 parm)
{
		cnxt_kal_trace(CNXT_TRACE_LEVEL_ALWAYS | CNXT_TRACE_NO_TIMESTAMP,
			format,
			parm[0], parm[1], parm[2], parm[3], parm[4],
			parm[5], parm[6], parm[7], parm[8], parm[9] );

	return X_NDS_OS_STATUS_OK;
}

/******************************************************************************/
int IsEqualTask(unsigned long taskID1, unsigned long taskID2)
{
	return ( taskID1 == taskID2 );
}
/**********************************************************/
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
		if( X_NDS_task[ slot ].status == X_NDS_FREE )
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
		if( X_NDS_task[ slot ].status == X_NDS_FREE )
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
		stack_usage = (long)X_NDS_task[ slot ].stack_base - (long)&stack_usage;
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
