#include <stdio.h>
#include <string.h>

/*#include    "compile.h"*/
#include	"xosglue_defs.h"
#include    "xtvser_common.h"
#include    "xporting.h"
#include    "xnecnucl.h"
#include    "types.h"
#include    "rtos.h"
#include    "rtos_ticks.h"

/*
XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("xnecnucl.c", XOSGLUE_COMP)
*/

#ifdef XTVSER_CONFIG_MW_OPENTV
#define CaDebugPrintLine(text_pointer) o_printf("%s\n",text_pointer)
#endif /* XTVSER_CONFIG_MW_OPENTV */

#define X_NDS_MAX_PROC_NAME 8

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

#define STACK_SIZE      8192
#define Q_SIZE          15
#define MAX_QUEUE_ITEM_SIZE 64
typedef struct
{
   int                    status;
   char                   process_abbreviation[X_NDS_MAX_PROC_NAME];
   X_NDS_OS_MAIN_FUNCTION *task_main_function;
   int                    priority;
   NU_TASK                task;
   char                   stack[STACK_SIZE];
   unsigned long		  stack_size;
   MMAC_RTOS_MSG_QUEUE    queue;
   int                    max_queue_count;
   int                    queue_item_size; /* in bytes */
   int                    queue_count;
} X_NDS_TASK;

#ifdef SEM_DEBUG

#define SEM_DEBUG_MAX_FILE_PATH_NAME	255
#define SEM_DEBUG_MAX_SEM_NAME			20
#define SEM_DEBUG_MAX_TASK_NAME			50

typedef struct
{
	int						status;
	int						line;
	char					file[SEM_DEBUG_MAX_FILE_PATH_NAME];
	int						count;
	int						wait;
	char					sem_name[SEM_DEBUG_MAX_SEM_NAME];
	char					wait_task_name[SEM_DEBUG_MAX_TASK_NAME];
	int						wait_line;
	char					wait_file[SEM_DEBUG_MAX_FILE_PATH_NAME];
	char					acquire_task_name[SEM_DEBUG_MAX_TASK_NAME];
	char					creatorName[SEM_DEBUG_MAX_TASK_NAME];
	unsigned long			db_handle;
} XinfoLockDebug;

typedef enum{
	STAT_DEF	=0,
	STAT_CREATE	=1,
	STAT_REQ	=2,
	STAT_RELEASE=3
}E_SEM_STAT;

typedef struct
{
	int						status;
	int						line;
	char					file[SEM_DEBUG_MAX_FILE_PATH_NAME];
	int						count;
	int						wait;
	char					sem_name[SEM_DEBUG_MAX_SEM_NAME];
	char					wait_task_name[SEM_DEBUG_MAX_TASK_NAME];
	int						wait_line;
	char					wait_file[SEM_DEBUG_MAX_FILE_PATH_NAME];
	char					acquire_task_name[SEM_DEBUG_MAX_TASK_NAME];
	char					creatorName[SEM_DEBUG_MAX_TASK_NAME];
	MMAC_RTOS_SEMAPHORE		X_NDS_sem_Handle;
} arrTaskDebug;

static	arrTaskDebug	arrSemDebug[X_NDS_MAX_SEM];
static	int FirstSemInitDebug=0;
static	XinfoLockDebug	XinfoLockStat;

static int nds_lastsem=X_NDS_MAX_SEM-1;

#endif


static X_NDS_TASK       X_NDS_task[X_NDS_MAX_TASK];
static int lastsem=0;
static MMAC_RTOS_SEMAPHORE	X_NDS_sem[X_NDS_MAX_SEM];
static INT prev_int_level;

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

static void Default_main_function (UNSIGNED argc, void *data)
{
	int slot = (int)data;
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL
	{
		char prn_buf[128];
		sprintf((char *)prn_buf, "NDS. OS Task start [%d]: %s on %p", slot,
				X_NDS_task[slot].process_abbreviation,
				X_NDS_task[slot].task_main_function);
		CaDebugPrintLine(prn_buf);
	}
#endif
	X_NDS_OS_ReleaseSemaphore( g_sem_handle );

	if (X_NDS_task[slot].task_main_function != NULL)
	{
		X_NDS_task[slot].task_main_function(NULL);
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
	int						j;
	int						free_slot, ProcessHandle;
	int						call_rslt;
	char						Str[8];
	STATUS					result;
	MMAC_RTOS_RESULT_CODE	mmacResult;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;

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
      strncpy (X_NDS_task[free_slot].process_abbreviation,
         process_abbreviation,
         sizeof (X_NDS_task[free_slot].process_abbreviation) - 1);

      strncpy (Str, process_abbreviation,6);

	XDEBUG_EXTBEFORE_3( 0u, "MMAC_RTOS_CreateMessageQueue call, name = %s, queue_size = %d, queue_item_size = %d",
						Str, queue_size, (queue_item_size + 3)/4 );
      mmacResult = MMAC_RTOS_CreateMessageQueue(Str,
												queue_size, (queue_item_size + 3)/4, &X_NDS_task[free_slot].queue);
	XDEBUG_EXTAFTER_2( 0u, "MMAC_RTOS_CreateMessageQueue return stat = %d, queue = 0x%08X", mmacResult, X_NDS_task[free_slot].queue );

      if (mmacResult == MMAC_RTOS_OK)
         call_rslt = X_NDS_OS_STATUS_OK;
      else
         call_rslt = X_NDS_OS_STATUS_FAIL;

      if (call_rslt != 0)
      {
         X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
         return (-1);
      }

      X_NDS_task[free_slot].queue_count = 0;
      X_NDS_task[free_slot].queue_item_size = queue_item_size;
      X_NDS_task[free_slot].max_queue_count = (int)queue_size;
	  X_NDS_task[free_slot].stack_size = STACK_SIZE - 16; /* stack_size ignored... */

	XDEBUG_EXTBEFORE_5( 0u, "NU_Create_Task call, name = %s, free_slot = %d, pstack = 0x%08X, stack_size = %d, priority = %d",
						Str, free_slot, X_NDS_task[free_slot].stack, X_NDS_task[free_slot].stack_size, priorities[priority_index] );
      result = NU_Create_Task(	&X_NDS_task[free_slot].task,
								Str,
								Default_main_function,
								0,
								(void *) free_slot,
								&X_NDS_task[free_slot].stack,
								X_NDS_task[free_slot].stack_size,
								priorities[priority_index],
								0,
								NU_PREEMPT,
								NU_START);
	XDEBUG_EXTAFTER_2( 0u, "NU_Create_Task return stat = %d, task = 0x%08X", result, X_NDS_task[free_slot].task );

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL
      {
         char prn_buf[128];
         sprintf((char *)prn_buf, "NDS. OS Task[%d]: %10s %p", free_slot, X_NDS_task[free_slot].process_abbreviation, task );
         CaDebugPrintLine(prn_buf);
      }
#endif
      if ( result == NU_SUCCESS ) {
         call_rslt = X_NDS_OS_STATUS_OK;
      }
      else {
         call_rslt = X_NDS_OS_STATUS_FAIL;
      }


      if (call_rslt != 0)
      {
         X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
         return (-1);
      }

      *process_handle = ProcessHandle;
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL
      {
         char prn_buf[128];
         sprintf((char *)prn_buf, "NDS. OS Task[%d]: %s %p queue %p handle %p", free_slot,
            X_NDS_task[free_slot].process_abbreviation, task, X_NDS_task[free_slot].queue, ProcessHandle );
         CaDebugPrintLine(prn_buf);
      }
#endif
	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
      return 0;
   }
   else
   {
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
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
				&(X_NDS_task[process_slot].stack[0]),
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
   int						sig_stat=1;
   MMAC_RTOS_RESULT_CODE	result;
   UNSIGNED					msg;
   int						process_slot;


   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;
   
   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
      (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Send_Message", __LINE__, __FILE__ );
      if (X_NDS_task[process_slot].queue_count < X_NDS_task[process_slot].max_queue_count)
      {
         X_NDS_task[process_slot].queue_count++;
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL 
         {
            char prn_buf[128];
            sprintf((char *)prn_buf, "NDS. OS Send_Message queue %p, msg %d", X_NDS_task[process_slot].queue, message);
            CaDebugPrintLine(prn_buf);
         }
#endif
         msg = message;
         result = MMAC_RTOS_SendMessageQueue(X_NDS_task[process_slot].queue,
											MMAC_RTOS_MSG_QUEUE_NON_BLOCKING, &msg);
         if (result == MMAC_RTOS_OK)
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
   unsigned char			sig_stat=1;
   MMAC_RTOS_RESULT_CODE	result;
   UNSIGNED					msg;
   int						process_slot;


   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;
   
   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
      (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL        /* Feature control level */
      {
         char prn_buf[128];
         sprintf((char *)prn_buf, "NDS. OS Get_Message queue %p", X_NDS_task[process_slot].queue);
         CaDebugPrintLine(prn_buf);
      }
#endif
      
	   dbg_check_queue( process_slot, "X_NDS_OS_Get_Message", __LINE__, __FILE__ );
      result = MMAC_RTOS_ReceiveMessageQueue(X_NDS_task[process_slot].queue,
						         MMAC_RTOS_MSG_QUEUE_BLOCKING, message);
     
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL        /* Feature control level */
      {
         char prn_buf[128];
         sprintf((char *)prn_buf, "NDS. OS Get_Message msg %d", *message);
         CaDebugPrintLine(prn_buf);
      }
#endif
      X_NDS_task[process_slot].queue_count--;
      if (result == MMAC_RTOS_OK)
      {
         sig_stat = X_NDS_OS_STATUS_OK;
      }
      return sig_stat;
   }
   *message = 0xffffffff;
   return 1;
}

/**************************************************
*   X_NDS_OS_CreateSemaphore
*************************************************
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
#ifndef SEM_DEBUG
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
#else
int DEBUG_X_NDS_OS_CreateSemaphore (char * File, long Line,void **sem_handle,int  init_val, char * creatorName)
#endif

{
   unsigned char sig_stat=X_NDS_OS_STATUS_FAIL;
   char           Str[8]="XSem0";
   MMAC_RTOS_RESULT_CODE     result;

#ifdef	SEM_DEBUG
	X_NDS_OS_InitSemDisp ();
#endif
   
   if (lastsem < X_NDS_MAX_SEM) {
#ifndef	SEM_DEBUG
	  Str[4] = '0'+lastsem;
#else
	  X_NDS_OS_SetSemName (Str,lastsem);
#endif

	XDEBUG_EXTBEFORE_2( 0u, "MMAC_RTOS_CreateSemaphore call, name = %s, init_val = %d",
						Str, init_val );
      result = MMAC_RTOS_CreateSemaphore(Str, init_val, &X_NDS_sem[lastsem]);
	XDEBUG_EXTAFTER_2( 0u, "MMAC_RTOS_CreateSemaphore return stat = %d, sem_handle = 0x%08X", result, X_NDS_sem[lastsem] );

      if (result == MMAC_RTOS_OK)
      {
         sig_stat = X_NDS_OS_STATUS_OK;
      }
      *sem_handle = X_NDS_sem[lastsem];
#ifdef	SEM_DEBUG
		o_printf("OS::CreateSem %s: sem_handle %x , File=%s, Line=%d \n", Str, *sem_handle, File, Line);
		strcpy((char *)(arrSemDebug[lastsem].file),(char *)File);		
		strcpy((char *)arrSemDebug[lastsem].sem_name, (char *)Str);
		strcpy((char *)(arrSemDebug[lastsem].creatorName),(char *)creatorName);
		strcpy((char *)(arrSemDebug[lastsem].acquire_task_name),(char *)DebugCurrentThread());		
		strcpy((char *)(arrSemDebug[lastsem].wait_task_name),(char *)DebugCurrentThread());		
		arrSemDebug[lastsem].line				= Line;
		arrSemDebug[lastsem].status				= STAT_CREATE;
		arrSemDebug[lastsem].count				= 0;
		arrSemDebug[lastsem].X_NDS_sem_Handle	= (MMAC_RTOS_SEMAPHORE*) *sem_handle;
#endif

      lastsem++;

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL        /* Feature control level */
      {
         char prn_buf[128];
         sprintf((char *)prn_buf, "NDS. OS CreateSemaphore sem_handle %p", sem_handle);
         CaDebugPrintLine(prn_buf);
      }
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
*  STATUS_OK    - on success.
*  STATUS_FAIL  - if semaphore handle is invalid.
*/
#ifndef SEM_DEBUG
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
#else
int DEBUG_X_NDS_OS_ReleaseSemaphore (char * File, long Line,void *sem_handle)
#endif

{
   unsigned char sig_stat=X_NDS_OS_STATUS_FAIL;
   MMAC_RTOS_RESULT_CODE     result;
#ifdef	SEM_DEBUG
   int i =0;
#endif

   result = MMAC_RTOS_ReleaseSemaphore(sem_handle);

   if (result == MMAC_RTOS_OK)
   {
      sig_stat = X_NDS_OS_STATUS_OK;
#ifdef	SEM_DEBUG
		i=FindDebugArrIndex(sem_handle);
//		o_printf("OS::ReLSem %s:sem_handle %x , Line=%d \n", arrSemDebug[i].sem_name, &sem_handle,Line);
		strcpy((char *)(arrSemDebug[i].file),(char *)File);
		arrSemDebug[i].line				= Line;
		arrSemDebug[i].status			= STAT_RELEASE;
		arrSemDebug[i].X_NDS_sem_Handle = (MMAC_RTOS_SEMAPHORE *)(sem_handle);
		arrSemDebug[i].count--;
		if (arrSemDebug[i].count  < 0)
		{
			o_printf("OS::ReLSem !!!!! count=%d, %s:sem_handle %x , Line=%d \n", arrSemDebug[i].count, arrSemDebug[i].sem_name, &sem_handle,Line);
			arrSemDebug[i].count = 0;		
		}

#endif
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
#ifndef SEM_DEBUG
int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem_handle, unsigned long timeout)
#else
int DEBUG_X_NDS_OS_RequestSemaphoreWithTimeout(char * File, long Line,
											   void *sem_handle,
											   unsigned long timeout)
#endif /* SEM_DEBUG */
{
#ifdef SEM_DEBUG
	o_printf( "ERROR: OS:RequestSemaphoreWithTimeout: file %s, line %d\n", File, Line );
#endif /* SEM_DEBUG */
	o_printf( "ERROR: OS:RequestSemaphoreWithTimeout: Not implemented!!!\n" );

	return ( X_NDS_OS_STATUS_FAIL );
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
#ifndef SEM_DEBUG
int X_NDS_OS_RequestSemaphore (void *sem_handle)
#else
int DEBUG_X_NDS_OS_RequestSemaphore (char * File, long Line,void *sem_handle)
#endif

{
   unsigned char sig_stat=X_NDS_OS_STATUS_FAIL;
   MMAC_RTOS_RESULT_CODE     result;

#ifdef SEM_DEBUG 
		int i=0;

		i=FindDebugArrIndex(sem_handle);
//		o_printf("OS::ReqSem.1 %s:sem_handle %x , Line=%d \n",arrSemDebug[i].sem_name, (MMAC_RTOS_SEMAPHORE*)sem_handle,Line);
		arrSemDebug[i].wait_line	= Line;
		arrSemDebug[i].wait			=1;
		strcpy((char *)(arrSemDebug[i].wait_file),(char *)File);
		strcpy((char *)(arrSemDebug[i].wait_task_name),(char *)DebugCurrentThread());		
#endif

	result = MMAC_RTOS_AcquireSemaphore(sem_handle, NU_SUSPEND);
   
   if (result == MMAC_RTOS_OK)
   {
      sig_stat = X_NDS_OS_STATUS_OK;
#ifdef	SEM_DEBUG
//		o_printf("OS::ReqSem.2 %s:sem_handle %x , Line=%d \n", arrSemDebug[i].sem_name,(MMAC_RTOS_SEMAPHORE*)sem_handle,Line);	
		strcpy((char *)(arrSemDebug[i].file),(char *)File);
		strcpy((char *)(arrSemDebug[i].acquire_task_name),(char *)DebugCurrentThread());		
		arrSemDebug[i].line				= Line;
		arrSemDebug[i].status			= STAT_REQ;
		arrSemDebug[i].X_NDS_sem_Handle = (MMAC_RTOS_SEMAPHORE*)sem_handle;
		arrSemDebug[i].wait				=0;	
		arrSemDebug[i].count++;
#endif
   }
   return sig_stat;
}

#ifdef SEM_DEBUG
int DEBUG_NDS_OS_CreateSemaphore (char * File, long Line,void **sem_handle,int  init_val,char * creatorName){
   unsigned char sig_stat=X_NDS_OS_STATUS_FAIL;
   char           Str[8]="XSem0";

	X_NDS_OS_InitSemDisp ();

	if (nds_lastsem < X_NDS_MAX_SEM) {
		X_NDS_OS_SetSemName (Str,nds_lastsem);

		sig_stat=NDS_OS_CreateSemaphore (sem_handle,init_val);

		sig_stat = X_NDS_OS_STATUS_OK;

		X_NDS_sem[nds_lastsem] = *sem_handle;
		o_printf("OS::CreateSem %s: sem_handle %x , File=%s, Line=%d \n", Str, *sem_handle, File, Line);	
		arrSemDebug[nds_lastsem].line				= Line;		
		arrSemDebug[nds_lastsem].status				= STAT_CREATE;
		arrSemDebug[nds_lastsem].count				= 0;
		arrSemDebug[nds_lastsem].X_NDS_sem_Handle	= (MMAC_RTOS_SEMAPHORE*) *sem_handle;
		strcpy((char *)(arrSemDebug[nds_lastsem].file),(char *)File);
		strcpy((char *)arrSemDebug[nds_lastsem].sem_name, (char *)Str);
		strcpy((char *)(arrSemDebug[nds_lastsem].creatorName),(char *)creatorName);
		strcpy((char *)(arrSemDebug[nds_lastsem].acquire_task_name),(char *)DebugCurrentThread());		
		strcpy((char *)(arrSemDebug[nds_lastsem].wait_task_name),(char *)DebugCurrentThread());		

		nds_lastsem--;

   }
   return sig_stat;
}

int DEBUG_NDS_OS_ReleaseSemaphore (char * File, long Line,void *sem_handle)
{
   unsigned char sig_stat=X_NDS_OS_STATUS_FAIL;
   int i =0;

	sig_stat=NDS_OS_ReleaseSemaphore (sem_handle);

	sig_stat = X_NDS_OS_STATUS_OK;

	i=FindDebugArrIndex(sem_handle);
//	o_printf("OS::ReLSem %s:sem_handle %x , Line=%d \n", arrSemDebug[i].sem_name, &sem_handle,Line);
	strcpy((char *)(arrSemDebug[i].file),(char *)File);
	arrSemDebug[i].line				= Line;
	arrSemDebug[i].status			= STAT_RELEASE;
	arrSemDebug[i].X_NDS_sem_Handle = (MMAC_RTOS_SEMAPHORE *)(sem_handle);
	arrSemDebug[i].count--;

	if (arrSemDebug[i].count < 0){
		o_printf("OS::ReLSem !!!!! count=%d, %s:sem_handle %x , Line=%d \n", arrSemDebug[i].count, arrSemDebug[i].sem_name, &sem_handle,Line);
		arrSemDebug[i].count = 0;		
	}

	return sig_stat;
}

int DEBUG_NDS_OS_RequestSemaphore (char * File, long Line,void *sem_handle)
{
   unsigned char sig_stat=X_NDS_OS_STATUS_FAIL;
   int i=0;

	i=FindDebugArrIndex(sem_handle);

//	o_printf("OS::ReqSem.1 %s:sem_handle %x , Line=%d \n",arrSemDebug[i].sem_name, (MMAC_RTOS_SEMAPHORE*)sem_handle,Line);
	arrSemDebug[i].wait=1;
	strcpy((char *)(arrSemDebug[i].wait_file),(char *)File);
	strcpy((char *)(arrSemDebug[i].wait_task_name),(char *)DebugCurrentThread());		
	arrSemDebug[i].wait_line = Line;

	sig_stat = NDS_OS_RequestSemaphore (sem_handle);

	sig_stat = X_NDS_OS_STATUS_OK;

//   o_printf("OS::ReqSem.2 %s:sem_handle %x , Line=%d \n", arrSemDebug[i].sem_name,(MMAC_RTOS_SEMAPHORE*)sem_handle,Line);	
	strcpy((char *)(arrSemDebug[i].file),(char *)File);
	strcpy((char *)(arrSemDebug[i].acquire_task_name),(char *)DebugCurrentThread());		
	arrSemDebug[i].wait				=0;
	arrSemDebug[i].count++;
	arrSemDebug[i].line				= Line;
	arrSemDebug[i].status=STAT_REQ;
	arrSemDebug[i].status=STAT_REQ;
	arrSemDebug[i].X_NDS_sem_Handle = (MMAC_RTOS_SEMAPHORE*)sem_handle;

	return sig_stat;
}

#endif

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
   prev_int_level = NU_Control_Interrupts(NU_DISABLE_INTERRUPTS);
}
void   X_NDS_OS_Exit_Critical (void)
{
   NU_Control_Interrupts(prev_int_level);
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
   return (1000 / MMAC_RTOS_MSEC_PER_TICK);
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
   MMAC_RTOS_Sleep( delay );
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
   MMAC_RTOS_RESULT_CODE result;
   unsigned long time;
   
   result = MMAC_RTOS_GetTick(&time);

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
*  STATUS_OK    - if message was successfully sent
*  STATUS_FAIL  - if message was not send for any reason.
*/
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
   int						sig_stat;
   MMAC_RTOS_RESULT_CODE	result;
   unsigned int				tmp_item[MAX_QUEUE_ITEM_SIZE/4];
   int						process_slot;


   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;
 
   sig_stat = 1;
   if ((process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
      (X_NDS_task[process_slot].status == NDS_IN_USE))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Send_MessageEx", __LINE__, __FILE__ );
      if (X_NDS_task[process_slot].queue_count < X_NDS_task[process_slot].max_queue_count)
      {
         if (item_size <= X_NDS_task[process_slot].queue_item_size)
         {
            X_NDS_task[process_slot].queue_count++;

#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL
            {
               char prn_buf[128];
               sprintf((char *)prn_buf, "NDS. OS Send_Message queue %p, msg %d", X_NDS_task[process_slot].queue, *((UNSIGNED *) item));
               CaDebugPrintLine(prn_buf);
            }
#endif
            memcpy (tmp_item, item, item_size);
            result = MMAC_RTOS_SendMessageQueue(X_NDS_task[process_slot].queue,
												MMAC_RTOS_MSG_QUEUE_NON_BLOCKING, tmp_item);
            
            if (result == MMAC_RTOS_OK)
            {
               sig_stat = X_NDS_OS_STATUS_OK;
            }
         }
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
*
* This function was implemented, for test purposes only, by Eric Goldstein.
* It simply calls X_NDS_OS_Get_Message to do the actual work.  Based on
* a quick glance at the code, I hope that it will work.
*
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
   int				Rc;
   unsigned long	tmp_item[MAX_QUEUE_ITEM_SIZE/4];
   int				process_slot;


   process_slot = process_handle - X_FIRST_PROCESS_HANDLE;
 
   if (process_slot < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0])))
   {
	   dbg_check_queue( process_slot, "X_NDS_OS_Get_MessageEx", __LINE__, __FILE__ );
      Rc = X_NDS_OS_Get_Message(process_handle, &tmp_item[0]);
      if (max_len >= X_NDS_task[process_slot].queue_item_size)
      {
         memcpy (item, tmp_item, X_NDS_task[process_slot].queue_item_size);
         return Rc;
      }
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
  	return (unsigned long) NU_Current_Task_Pointer();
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

#ifdef XTVSER_CONFIG_MW_OPENTV
int X_NDS_OS_Print10(char* format, X10 parm)
{
	o_printf (
		format,
		parm[0], parm[1], parm[2], parm[3], parm[4],
		parm[5], parm[6], parm[7], parm[8], parm[9] );

	return X_NDS_OS_STATUS_OK;
}

#else /* not XTVSER_CONFIG_MW_OPENTV */
int X_NDS_OS_Print10(char* format, X10 parm)
{
	MMAC_DEBUG_Print(0x20, format,
	 	parm[0], parm[1], parm[2], parm[3], parm[4],
		parm[5], parm[6], parm[7], parm[8], parm[9]);
	
	return X_NDS_OS_STATUS_OK;
}
#endif

#ifdef SEM_DEBUG
int FindDebugArrIndex(void *sem_handle)
{
	int		i=0;

	for (i=0 ; i < X_NDS_MAX_SEM && arrSemDebug[i].X_NDS_sem_Handle != (MMAC_RTOS_SEMAPHORE *)sem_handle ; i++);

	if (i >= X_NDS_MAX_SEM)
		i=-1;

	return i;
}

int X_NDS_OS_DisplaySemStat ()
{
	void *sem_handle;
	int i;

	o_printf("------------SEM DISPLAY------------\n");

	for (i=0 ; i < X_NDS_MAX_SEM ; i++){
		if (arrSemDebug[i].status != STAT_DEF){
			o_printf("OS::DispSem %s: SemName-%s, TaskName-%s, sem_stat=%x , count=%d, wait=%d, Line=%d \n", arrSemDebug[i].sem_name, arrSemDebug[i].creatorName, arrSemDebug[i].acquire_task_name, arrSemDebug[i].status ,arrSemDebug[i].count , arrSemDebug[i].wait ,arrSemDebug[i].line);
		}
	}

   return 0;
}

int  X_NDS_OS_InitSemDisp ()
{
	int i;

	if (!FirstSemInitDebug)
	{
		for (i=0 ; i < X_NDS_MAX_SEM ; i++){
			arrSemDebug[i].status			= STAT_DEF;
			arrSemDebug[i].line				= -1;			
			arrSemDebug[i].count			=0;
			arrSemDebug[i].wait				=0;			
			arrSemDebug[i].wait_line		=0;			
			arrSemDebug[i].X_NDS_sem_Handle	=(MMAC_RTOS_SEMAPHORE *)0;
			strcpy((char*)arrSemDebug[i].file,"");
			strcpy((char *)arrSemDebug[i].sem_name,"");
			strcpy((char*)arrSemDebug[i].wait_task_name,"");
			strcpy((char*)arrSemDebug[i].acquire_task_name,"");
			strcpy((char *)arrSemDebug[i].wait_file,"");
			strcpy((char *)arrSemDebug[i].creatorName,"");			
		}

		strcpy((char*)XinfoLockStat.acquire_task_name ,"");
		strcpy((char*)XinfoLockStat.creatorName ,"");
		strcpy((char*)XinfoLockStat.sem_name ,"");
		strcpy((char*)XinfoLockStat.wait_task_name ,"");
		strcpy((char*)XinfoLockStat.file ,"");
		strcpy((char*)XinfoLockStat.wait_file ,"");
		XinfoLockStat.count		= 0;
		XinfoLockStat.db_handle = 0;
		XinfoLockStat.line		= 0;
		XinfoLockStat.status	= 0;
		XinfoLockStat.wait		= 0;
		XinfoLockStat.wait_line = 0;
		
		FirstSemInitDebug=1;
	}

   return 0;
}

int  X_NDS_OS_SetSemName (char * SemName,int SemIndex)
{

    if (SemIndex < 10){
		SemName[4] = '0'+SemIndex;
    }
    else if (SemIndex < 20){
		SemName[4] = '1';
		SemName[5] = '0'+	SemIndex - 10;
    }
    else if (SemIndex < 30){
		SemName[4] = '2';
		SemName[5] = '0'+	SemIndex - 20;
    }
    else if (SemIndex < 40){
		SemName[4] = '3';
		SemName[5] = '0'+	SemIndex - 30;
    }

   return 0;
}

static char *DebugCurrentThread()
{
	//extern char *X_NDS_DBG_Get_Current_Thread_Name();
	//extern int MMAC_RTOS_GetTaskId(char *name);

	static char name[50];

	MMAC_RTOS_GetTaskId(name);
	strcat(name,":");
	//strcat((char *)name,(char *)X_NDS_DBG_Get_Current_Thread_Name());
	return (name);
}

int SaveLockStat(char * File,int Line,unsigned long	db_handle,int HandleNumLocks ,int stat, int wait)
{
	XinfoLockStat.count		= HandleNumLocks;
	XinfoLockStat.line		= Line;
	XinfoLockStat.status	= stat;
	XinfoLockStat.wait		= wait;
	XinfoLockStat.db_handle = db_handle;
	strcpy((char *)XinfoLockStat.file, (char *)File);
	strcpy((char*)XinfoLockStat.acquire_task_name, (char*)DebugCurrentThread());
	
	return 0;
}


#endif /* not XTVSER_CONFIG_MW_OPENTV */
/******************************************************************************/
int IsEqualTask(unsigned long taskID1, unsigned long taskID2)
{
	NU_TASK*	p0 = (NU_TASK*)taskID1;
	NU_TASK*	p1 = (NU_TASK*)taskID2;
	int			i;
	for( i = 0; i < NU_TASK_SIZE; i++ )
	{
		if( p0->words[ i ] != p1->words[ i ] )
			return 0;
	}
	return 1;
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
		if( IsEqualTask( (unsigned long)(&X_NDS_task[ slot ].task), (*p_task_id) ) )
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
		if( IsEqualTask( (unsigned long)(&X_NDS_task[ slot ].task), task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_MAX_TASK )
	{
		*p_total_stack_size_bytes = X_NDS_task[ slot ].stack_size;
		stack_usage = (long)X_NDS_task[ slot ].stack - (long)&stack_usage; /* real head of stack! */
		if( stack_usage < 0 )
		{
			stack_usage = -stack_usage;
		}
		*p_stack_usage_bytes = stack_usage;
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
