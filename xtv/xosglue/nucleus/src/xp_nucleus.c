#include <stdio.h>
#include <string.h>
/* #include    "compile.h" */
#include	"xosglue_defs.h"
#include    "xtvser_common.h"
#include    "xporting.h"
#include    "xporting_extended.h"
#include    "xp_nucl.h"
#include    "types.h"

XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("xp_nucleus.c", XOSGLUE_COMP)

#ifdef XTVSER_CONFIG_OTV_ENV
#define CaDebugPrintLine(text_pointer) o_printf("%s\n",text_pointer)
#endif /* XTVSER_CONFIG_OTV_ENV */

#define X_NDS_MAX_PROC_NAME 8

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

#define MSG_UNIT_SIZE           sizeof (UNSIGNED) /* Bytes */

#define X_FIRST_PROCESS_HANDLE	100

#define STACK_SIZE              2*8192                      /* Bytes */


#ifdef XTVSER_CONFIG_MS_ON
#define MAX_QUEUE_ITEM_SIZE     272
#else
#define MAX_QUEUE_ITEM_SIZE     64
#endif


#define MAX_NUM_OF_MESSAGES     255                       /* Messages */
#define Q_SIZE                  MAX_NUM_OF_MESSAGES*MAX_QUEUE_ITEM_SIZE   /* Bytes */

#define X_NDS_MAX_PROC_NAME     8
#define NDS_FREE                0
#define NDS_IN_USE              1

typedef struct
{
   int                      status;
   char                     process_abbreviation[X_NDS_MAX_PROC_NAME];
   X_NDS_OS_MAIN_FUNCTION   *task_main_function;
   int                      priority;
   NU_TASK                  task;
   char                     stack[STACK_SIZE];
	unsigned long		  stack_size;
   NU_QUEUE                 queue;
   UNSIGNED                 qbuffer[Q_SIZE/MSG_UNIT_SIZE];
   int                      max_queue_count;
   int                      queue_item_size; /* in bytes */
   int                      queue_count;
} X_NDS_TASK;

/* Represents a semphore and if it is in use */
typedef struct _X_NDS_SEM
{
    enum { SEM_FREE = 0, SEM_IN_USE = 1 } status;
    NU_SEMAPHORE	sem;
}
X_NDS_SEM;

static X_NDS_TASK       X_NDS_task[X_NDS_MAX_TASK];
static int              lastsem=0;
static NU_SEMAPHORE	    X_NDS_sem[X_NDS_MAX_SEM];

static X_NDS_SEM	    X_NDS_sem_extended[X_NDS_MAX_SEM];
static INT              PrevCriticalLevel;

static void X_Default_main_function (UNSIGNED argv, void *data)
{
	int slot = (int)data;

	X_NDS_OS_ReleaseSemaphore( g_sem_handle );

	X_NDS_task[slot].task_main_function((void*) argv);
}

static void InitSemaphores (void);

/**************************************************
*    X_NDS_OS_ChangePriority
***************************************************/
#ifdef PDM_SIMULATION
unsigned char X_NDS_OS_ChangePriority(unsigned long process_handle,
                                      unsigned char priority)
{
    return NU_Change_Priority(&(X_NDS_task[process_handle - X_FIRST_PROCESS_HANDLE].task),priority);
}
#endif
/**************************************************
*    X_NDS_OS_CreateProcess
***************************************************/

int X_NDS_OS_CreateProcess (char                    *process_abbreviation,
                            X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                            int                     priority_index,
                            unsigned long           stack_size,
                            unsigned long           queue_size,
                            int                     queue_item_size,
                            unsigned long           *process_handle)
{
    int			j;
    int         ProcessHandle, free_slot = -1;
    char        str[8];
    STATUS		result;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_CreateProcess)

	/* Check function arguments */
	if (stack_size > STACK_SIZE)
	{
		XDEBUG_ERROR_2(0u, "Stack size > STACK_SIZE stack_size = %d MAX_STACK_SIZE = %d",stack_size, STACK_SIZE);
		XDEBUG_ASSERT_ZERO("Stack size > STACK_SIZE");
		return X_NDS_OS_STATUS_FAIL;
	}

	/* Check that message size is a multiply of MSG_UNIT_SIZE bytes */
	if ( queue_item_size%MSG_UNIT_SIZE )
	{
		XDEBUG_ERROR_2(0u, "queue_item_size % MSG_UNIT_SIZE !=0 queue_item_size = %d MSG_UNIT_SIZE = %d", queue_item_size, MSG_UNIT_SIZE);
		XDEBUG_ASSERT_ZERO("queue_item_size % MSG_UNIT_SIZE != 0 ");
		return X_NDS_OS_STATUS_FAIL;
	}

	if (queue_size*queue_item_size > Q_SIZE ) {
	    XDEBUG_ERROR_2(0u, "queue_size*queue_item_size > Q_SIZE queue_size*queue_item_size = %d Q_SIZE = %d",queue_size*queue_item_size, Q_SIZE);
		XDEBUG_ASSERT_ZERO("queue_size*queue_item_size > Q_SIZE ");
		return X_NDS_OS_STATUS_FAIL;
	}

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

    /* Find a free task slot */
    for (j = 0; j < sizeof(X_NDS_task) / sizeof(X_NDS_task[0]); j++) {
        if (X_NDS_task[j].status == NDS_FREE) {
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

    /* if slot not found return error */
    if (free_slot == -1){
		XDEBUG_ASSERT_ZERO("No free lost was found");
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return X_NDS_OS_STATUS_FAIL;
	}

	/* To prevent having 2 processes with same handle (1 from the Verifer porting 
	     layer and the other is from this porting layer) we will use different numbers 
		 of handles */
	ProcessHandle = free_slot + X_FIRST_PROCESS_HANDLE;

    X_NDS_task[free_slot].status = NDS_IN_USE;
    X_NDS_task[free_slot].task_main_function = task_main_function;
    strncpy(X_NDS_task[free_slot].process_abbreviation, process_abbreviation, sizeof(X_NDS_task[free_slot].process_abbreviation) - 1);
    strncpy(str, process_abbreviation, 6);
	str[6] = '\0';
	X_NDS_task[free_slot].stack_size = STACK_SIZE - 16; /* stack_size ignored... */

    /* Create the task */
	XDEBUG_EXTBEFORE_5( 0u, "NU_Create_Task call, name = %s, free_slot = %d, pstack = 0x%08X, stack_size = %d, priority = %d",
						str, free_slot, X_NDS_task[free_slot].stack, X_NDS_task[free_slot].stack_size, priorities[priority_index] );
    result = NU_Create_Task(&X_NDS_task[free_slot].task, 
                            str,
                            X_Default_main_function,
                            0, 
                            (void *) free_slot,
                            &X_NDS_task[free_slot].stack,
                            X_NDS_task[free_slot].stack_size,
                            priorities[priority_index],
                            X_NDS_OS_TIME_SLICE, 
                            NU_PREEMPT, 
                            NU_START);
	XDEBUG_EXTAFTER_2( 0u, "NU_Create_Task return stat = %d, task = 0x%08X", result, X_NDS_task[free_slot].task );

    /* if task creation failed return error */
    if (result != NU_SUCCESS)
    {
        X_NDS_task[free_slot].status = 0;
		XDEBUG_ASSERT_ZERO("NU_Create_Task was failed ");
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return X_NDS_OS_STATUS_FAIL;
    }

    /* Create a queue for the task */
	XDEBUG_EXTBEFORE_3( 0u, "NU_Create_Queue call, name = %s, queue_size_bytes = %d, queue_item_size = %d",
						str,
						(queue_size*queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE,
						(queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE );
    result = NU_Create_Queue(   &X_NDS_task[free_slot].queue, 
                                str,
                                &X_NDS_task[free_slot].qbuffer,
                                (queue_size*queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE, 
                                NU_FIXED_SIZE, 
                                (queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE,
                                NU_PRIORITY);
	XDEBUG_EXTAFTER_2( 0u, "NU_Create_Queue return stat = %d, queue = 0x%08X", result, X_NDS_task[free_slot].queue );


    /* if queue creation failed return error */
    if (result != NU_SUCCESS)
    {
        X_NDS_task[free_slot].status = 0;
		XDEBUG_ASSERT_ZERO("NU_Create_Queue was failed ");
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return X_NDS_OS_STATUS_FAIL;
    }

    X_NDS_task[free_slot].queue_count = 0;
    X_NDS_task[free_slot].max_queue_count = (int)queue_size;
    X_NDS_task[free_slot].queue_item_size = queue_item_size;
    *process_handle = ProcessHandle; 

	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
	return X_NDS_OS_STATUS_OK;
}
                     
/**************************************************
*    X_NDS_OS_CreateProcessWithArgs
**************************************************/
int X_NDS_OS_CreateProcessWithArgs(
								    char             *process_abbreviation,
									X_NDS_OS_MAIN_FUNCTION  *task_main_function,
									void					*argv,
									int                     priority_index,
									unsigned long           stack_size,
									unsigned long           queue_size,
									int                     queue_item_size,
									unsigned long           *process_handle)
{
    int			j;
    int         ProcessHandle, free_slot = -1;
    char        str[8];
    STATUS		result;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_CreateProcessWithArgs)

	/* Check function arguments */
	if (stack_size > STACK_SIZE)
	{
		XDEBUG_ERROR_2(0u, "Stack size > STACK_SIZE stack_size = %d MAX_STACK_SIZE = %d",stack_size, STACK_SIZE);
		XDEBUG_ASSERT_ZERO("Stack size > STACK_SIZE");
		return X_NDS_OS_STATUS_FAIL;
	}

	/* Check that message size is a multiply of MSG_UNIT_SIZE bytes */
	if ( queue_item_size%MSG_UNIT_SIZE )
	{
		XDEBUG_ERROR_2(0u, "queue_item_size % MSG_UNIT_SIZE !=0 queue_item_size = %d MSG_UNIT_SIZE = %d", queue_item_size, MSG_UNIT_SIZE);
		XDEBUG_ASSERT_ZERO("queue_item_size % MSG_UNIT_SIZE != 0 ");
		return X_NDS_OS_STATUS_FAIL;
	}

	if (queue_size*queue_item_size > Q_SIZE ) {
	    XDEBUG_ERROR_2(0u, "queue_size*queue_item_size > Q_SIZE queue_size*queue_item_size = %d Q_SIZE = %d",queue_size*queue_item_size, Q_SIZE);
		XDEBUG_ASSERT_ZERO("queue_size*queue_item_size > Q_SIZE ");
		return X_NDS_OS_STATUS_FAIL;
	}

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

	/* Find a free task slot */
    for (j = 0; j < sizeof(X_NDS_task) / sizeof(X_NDS_task[0]); j++) {
        if (X_NDS_task[j].status == NDS_FREE) {
            free_slot = j;
            break;
        }
    }

    /* if slot not found return error */
    if (free_slot == -1)
	{
		XDEBUG_ASSERT_ZERO("No free lost was found");
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return X_NDS_OS_STATUS_FAIL;
	}

	/* To prevent having 2 processes with same handle (1 from the Verifer porting 
	     layer and the other is from this porting layer) we will use different numbers 
		 of handles */
	ProcessHandle = free_slot + X_FIRST_PROCESS_HANDLE;

    X_NDS_task[free_slot].status = NDS_IN_USE;
    X_NDS_task[free_slot].task_main_function = task_main_function;
    strncpy(X_NDS_task[free_slot].process_abbreviation, process_abbreviation, sizeof(X_NDS_task[free_slot].process_abbreviation) - 1);
    strncpy(str, process_abbreviation, 6);
	str[6] = '\0';
	X_NDS_task[free_slot].stack_size = STACK_SIZE - 16; /* stack_size ignored... */

    /* Create the task */

	XDEBUG_EXTBEFORE_6( 0u, "NU_Create_Task call, name = %s, argv = 0x%08X, free_slot = %d, pstack = 0x%08X, stack_size = %d, priority = %d",
						str, argv, free_slot, X_NDS_task[free_slot].stack, X_NDS_task[free_slot].stack_size, priorities[priority_index] );
    result = NU_Create_Task(&X_NDS_task[free_slot].task, 
                            str,
                            X_Default_main_function,
                            (unsigned int) argv, 
                            (void *) free_slot,
                            &X_NDS_task[free_slot].stack,
                            X_NDS_task[free_slot].stack_size,
                            priorities[priority_index],
                            X_NDS_OS_TIME_SLICE, 
                            NU_PREEMPT, 
                            NU_START);
	XDEBUG_EXTAFTER_2( 0u, "NU_Create_Task return stat = %d, task = 0x%08X", result, X_NDS_task[free_slot].task );

    /* if task creation failed return error */
    if (result != NU_SUCCESS)
    {
        X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
        return X_NDS_OS_STATUS_FAIL;
    }

    /* Create a queue for the task */
	XDEBUG_EXTBEFORE_3( 0u, "NU_Create_Queue call, name = %s, queue_size_bytes = %d, queue_item_size = %d",
						str,
						(queue_size*queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE,
						(queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE );
    result = NU_Create_Queue(   &X_NDS_task[free_slot].queue, 
                                str,
                                &X_NDS_task[free_slot].qbuffer,
                                (queue_size*queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE, 
                                NU_FIXED_SIZE, 
                                (queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE,
                                NU_PRIORITY);
	XDEBUG_EXTAFTER_2( 0u, "NU_Create_Queue return stat = %d, queue = 0x%08X", result, X_NDS_task[free_slot].queue );

    /* if queue creation failed return error */
    if (result != NU_SUCCESS)
    {
        X_NDS_task[free_slot].status = 0;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
		return X_NDS_OS_STATUS_FAIL;
    }

    X_NDS_task[free_slot].queue_count = 0;
    X_NDS_task[free_slot].max_queue_count = (int)queue_size;
    X_NDS_task[free_slot].queue_item_size = queue_item_size;
    *process_handle = ProcessHandle; 

	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */
    return X_NDS_OS_STATUS_OK;
}
     
#ifdef XOSGLUE_CHECK_QUEUE /* Debug output enabled */
	void dbg_check_queue(int process_slot, char* func_name, int line, char* file )
	{
		XDEBUG_DEFINE_FUNC(dbg_check_queue)

		if( ( ( X_NDS_task[process_slot].queue_count >= 10 ) && ( 0 == X_NDS_task[process_slot].queue_count%5 ) ) ||
			( X_NDS_task[process_slot].queue_count >= ( X_NDS_task[process_slot].max_queue_count / 2 ) ) )
		{
			XDEBUG_WARNING_9(0u,"%s:%d %s > task ID=0x%08X %s(0x%08X), queue = 0x%08X counter %d/%d",
							file, line, func_name, 
							X_NDS_task[process_slot].task,
							X_NDS_task[process_slot].process_abbreviation,
							X_NDS_task[process_slot].task_main_function,
							X_NDS_task[process_slot].queue,
							X_NDS_task[process_slot].queue_count,
							X_NDS_task[process_slot].max_queue_count );
			XDEBUG_WARNING_6(0u,"%s:%d %s > priority = %d, stack_base_addrs = 0x%08X, stack_size = %d",
						file, line, func_name, 
						X_NDS_task[process_slot].priority,
						&(X_NDS_task[process_slot].stack[0]),
						X_NDS_task[process_slot].stack_size );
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Send_Message)

    STATUS  result;
    UNSIGNED    msg;

    /* Check that the process handle is valid */
	process_handle -= X_FIRST_PROCESS_HANDLE;
    if ((process_handle >= (sizeof(X_NDS_task) / sizeof (X_NDS_task[0]))) ||
        (X_NDS_task[process_handle].status == NDS_FREE))
	{
		XDEBUG_ERROR_1(0u, "process_handle is not valid process_handle = %d", process_handle);
		XDEBUG_ASSERT_ZERO("process_handle is not valid");
        return X_NDS_OS_STATUS_FAIL;
	}

	dbg_check_queue( process_handle, "X_NDS_OS_Send_Message", __LINE__, __FILE__ );
    /* if queue is full return error */
    if (X_NDS_task[process_handle].queue_count >= X_NDS_task[process_handle].max_queue_count)
	{
		XDEBUG_ERROR_2(0u, "Message queue is full queue_count = %d max_queue_count = %d", X_NDS_task[process_handle].queue_count, X_NDS_task[process_handle].max_queue_count);
		XDEBUG_ASSERT_ZERO("Message queue is full");
        return X_NDS_OS_STATUS_FAIL;
	}

    X_NDS_task[process_handle].queue_count++;
    msg = message;

    /* Send the message */
	result = NU_Send_To_Queue(  &X_NDS_task[process_handle].queue,
                                &msg, 
                                (X_NDS_task[process_handle].queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE, 
                                NU_SUSPEND);
    /* if send failed return error */
    if (result != NU_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("NU_Send_To_Queue was failed");
        return X_NDS_OS_STATUS_FAIL;
	}
   
    return X_NDS_OS_STATUS_OK;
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Get_Message)

    STATUS       result;
    UNSIGNED         msg;

	process_handle -= X_FIRST_PROCESS_HANDLE;
    /* Check that the process handle is valid */
    if ((process_handle >= (sizeof(X_NDS_task) / sizeof (X_NDS_task[0]))) ||
        (X_NDS_task[process_handle].status == NDS_FREE))
	{
		XDEBUG_ERROR_1(0u, "process_handle is not valid process_handle = %d", process_handle);
		XDEBUG_ASSERT_ZERO("process_handle is not valid");
        return X_NDS_OS_STATUS_FAIL;
	}

	dbg_check_queue( process_handle, "X_NDS_OS_Get_Message", __LINE__, __FILE__ );
    /* Receive msg from task's queue */
	result = NU_Receive_From_Queue( &X_NDS_task[process_handle].queue,
                                    message, 
                                    (X_NDS_task[process_handle].queue_item_size+(MSG_UNIT_SIZE-1))/MSG_UNIT_SIZE,
                                    &msg, 
                                    NU_SUSPEND);
    /* if receive failed return error */
    if (result != NU_SUCCESS) {
        *message = 0xffffffff;
		XDEBUG_ASSERT_ZERO("NU_Receive_From_Queue was failed");
        return X_NDS_OS_STATUS_FAIL;
    }

    X_NDS_task[process_handle].queue_count--;

    return X_NDS_OS_STATUS_OK;
}

/**************************************************
*   X_NDS_OS_CreateSemaphore
**************************************************/

int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_CreateSemaphore)

    char       str[8] = "XSem0";
    STATUS     result;

    /* Check if we have semaphores to create */
    if (lastsem >= X_NDS_MAX_SEM)
	{
		XDEBUG_ERROR_2(0u, "lastsem > X_NDS_MAX_SEM lastsem = %d X_NDS_MAX_SEM = %d",lastsem, X_NDS_MAX_SEM);
		XDEBUG_ASSERT_ZERO("No more semaphre can be create");
        return X_NDS_OS_STATUS_FAIL;
	}

    /* Update semaphore's name */
    str[4] = '0' + lastsem;

    /* Create the semaphore */
	XDEBUG_EXTBEFORE_2( 0u, "NU_Create_Semaphore call, name = %s, init_val = %d",
						str, init_val );
    result = NU_Create_Semaphore(   &X_NDS_sem[lastsem], 
                                    str, 
                                    init_val, 
                                    NU_PRIORITY);
	XDEBUG_EXTAFTER_2( 0u, "NU_Create_Semaphore return stat = %d, sem_handle = 0x%08X", result, X_NDS_sem[lastsem] );

    /* if semaphore creation failed return error */
    if (result != NU_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("NU_Create_Semaphore was failed");
        return X_NDS_OS_STATUS_FAIL;
	}

    *sem_handle = &X_NDS_sem[lastsem++];

    return X_NDS_OS_STATUS_OK;
}

/**************************************************
*   X_NDS_OS_DestroySemaphore
**************************************************/
int X_NDS_OS_DestroySemaphore (void *sem_handle)
{
    STATUS		   result;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_DestroySemaphore)

    /* Destroy the semaphore */
	XDEBUG_EXTBEFORE_1( 0u, "NU_Delete_Semaphore call, sem_handle = 0x%08X", sem_handle );
    result = NU_Delete_Semaphore(sem_handle);
	XDEBUG_EXTAFTER_1( 0u, "NU_Delete_Semaphore return stat = %d", result );
                                    
    /* if semaphore detruction was failed return error */
    if (result != NU_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("NU_Delete_Semaphore was failed");
        return X_NDS_OS_STATUS_FAIL;
	}

    return X_NDS_OS_STATUS_OK;
}

/**************************************************
*   X_NDS_OS_CreateSemaphoreExtended
**************************************************/

int X_NDS_OS_CreateSemaphoreExtended (void **sem_handle, int  init_val)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_CreateSemaphoreExtended)

    char			str[8] = "XSem0";
	STATUS			stat = X_NDS_OS_STATUS_OK;			
	static	int		first_time = 1;
	NU_SEMAPHORE	*p_sem = NULL;
	int				i = 0;

	X_NDS_OS_Enter_Critical();
	if ( first_time == 1)
	{
		InitSemaphores();
		first_time = 0;
	}
	
	for ( i = 0; i < X_NDS_MAX_SEM; ++i)
	{
		if (X_NDS_sem_extended[i].status == SEM_FREE)
		{
			p_sem = &X_NDS_sem_extended[i].sem;
			*sem_handle = p_sem;

			/* Update semaphore's name */
			str[4] = '0' + i;

			/* Create the semaphore */

			XDEBUG_EXTBEFORE_2( 0u, "NU_Create_Semaphore call, name = %s, init_val = %d",
								str, init_val );
			stat = NU_Create_Semaphore(   p_sem, 
					                        str, 
							                init_val, 
									        NU_PRIORITY);
			XDEBUG_EXTAFTER_2( 0u, "NU_Create_Semaphore return stat = %d, sem_handle = 0x%08X", result, p_sem );
	
			/* if semaphore creation failed return error */
			if (stat != NU_SUCCESS)
			{
				XDEBUG_ASSERT_ZERO("NU_Create_Semaphore was failed");
				stat =  X_NDS_OS_STATUS_FAIL;
			}
			else
			{
				X_NDS_sem_extended[i].status = SEM_IN_USE;
			}
			break;
		}
	}

	/* If all semaphores are in use */
	if (p_sem == NULL)
	{
			XDEBUG_ERROR_1(0u, "There are no more semaphores in the system  max_sem = %d",  X_NDS_MAX_SEM);
			stat = X_NDS_OS_STATUS_FAIL;
	}
	
	X_NDS_OS_Exit_Critical();
    return stat;
}

/**************************************************
*   X_NDS_OS_DestroySemaphoreExtended
**************************************************/

int X_NDS_OS_DestroySemaphoreExtended (void *sem_handle)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_DestroySemaphoreExtended)

    STATUS			stat = X_NDS_OS_STATUS_OK;
	int				i = 0;
	NU_SEMAPHORE	*p_sem= NULL;

	p_sem = (NU_SEMAPHORE*)sem_handle;

	X_NDS_OS_Enter_Critical();
	for ( i = 0; i < X_NDS_MAX_SEM; ++i)
	{
		if (&X_NDS_sem_extended[i].sem == p_sem)
		{
			/* Destroy the semaphore */
			XDEBUG_EXTBEFORE_1( 0u, "NU_Delete_Semaphore call, sem_handle = 0x%08X", p_sem );
			stat = NU_Delete_Semaphore(p_sem);			                                    
			XDEBUG_EXTAFTER_1( 0u, "NU_Delete_Semaphore return stat = %d", stat );
			/* if semaphore detruction was failed return error */
			if (stat != NU_SUCCESS)
			{
				XDEBUG_ASSERT_ZERO("NU_Delete_Semaphore was failed");
				stat =  X_NDS_OS_STATUS_FAIL;
			}
			else
			{
				X_NDS_sem_extended[i].status = SEM_FREE;
			}
			break;
		}
	}

	if ( X_NDS_MAX_SEM == i )
	{
		XDEBUG_ASSERT_ZERO("The required semaphore was not found");
		stat =  X_NDS_OS_STATUS_FAIL;
	}
		
	X_NDS_OS_Exit_Critical();

    return stat;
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Release_Semaphore)

    STATUS     result;

    /* Release the semaphore */
    result = NU_Release_Semaphore(sem_handle);

    /* if semaphore release failed return error */
    if (result != NU_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("NU_Release_Semaphore was failed");
        return X_NDS_OS_STATUS_FAIL;
	}

    return X_NDS_OS_STATUS_OK;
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_RequestSemaphoreWithTimeout)

#ifdef SEM_DEBUG
	XDEBUG_ERROR_2(0u, "file %s, line %d", File, Line);
#endif /* SEM_DEBUG */
	XDEBUG_ASSERT_ZERO("Not implemented!!!");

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
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Request_Semaphore)

    STATUS     result;

    result = NU_Obtain_Semaphore(sem_handle, NU_SUSPEND);

    /* if semaphore request failed return error */
    if (result != NU_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("NU_Obtain_Semaphore was failed");
        return X_NDS_OS_STATUS_FAIL;
	}

    return X_NDS_OS_STATUS_OK;
}

/**************************************************
*   X_NDS_OS_Enter_Critical
**************************************************
* Control entering a critical section of program.
**************************************************
* Parameters: none
**************************************************
*/
void X_NDS_OS_Enter_Critical (void)
{
   PrevCriticalLevel = NU_Control_Interrupts(NU_DISABLE_INTERRUPTS);
}

/**************************************************
*   X_NDS_OS_Exit_Critical
**************************************************
* Control exiting from a critical section of program.
**************************************************
* Parameters: none
**************************************************
*/
void X_NDS_OS_Exit_Critical (void)
{
    NU_Control_Interrupts(PrevCriticalLevel);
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
	NU_Sleep( delay );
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
   return NU_Retrieve_Clock();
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Send_MessageEx)

    STATUS      result;
    unsigned int    tmp_item[MAX_QUEUE_ITEM_SIZE/MSG_UNIT_SIZE];

	process_handle -= X_FIRST_PROCESS_HANDLE;
    /* Check that the process handle is valid */
    if ((process_handle >= (sizeof(X_NDS_task) / sizeof (X_NDS_task[0]))) ||
        (X_NDS_task[process_handle].status == NDS_FREE))
	{
		XDEBUG_ERROR_1(0u, "process_handle is not valid process_handle = %d", process_handle);
		XDEBUG_ASSERT_ZERO("process_handle is not valid");
        return X_NDS_OS_STATUS_FAIL;
	}

	dbg_check_queue( process_handle, "X_NDS_OS_Send_MessageEx", __LINE__, __FILE__ );
    /* if queue is full return error */
    if (X_NDS_task[process_handle].queue_count >= X_NDS_task[process_handle].max_queue_count)
	{
		XDEBUG_ERROR_2(0u, "Queue is full! queue count = %d max_queue_count = %d",X_NDS_task[process_handle].queue_count, X_NDS_task[process_handle].max_queue_count);
		XDEBUG_ASSERT_ZERO("Queue is full");
        return X_NDS_OS_STATUS_FAIL;
	}

    X_NDS_task[process_handle].queue_count++;
    memcpy (tmp_item, item, item_size);

    /* Send the message */
    result = NU_Send_To_Queue(  &X_NDS_task[process_handle].queue,
                                tmp_item, 
                                item_size/MSG_UNIT_SIZE, 
                                NU_SUSPEND);
     
    /* if send failed return error */
    if (result != NU_SUCCESS)
	{	
		XDEBUG_ASSERT_ZERO("NU_Send_To_Queue was failed");
        return X_NDS_OS_STATUS_FAIL;
	}
   
    return X_NDS_OS_STATUS_OK;
}

/**************************************************
*   X_NDS_OS_Get_MessageEx
**************************************************
* Receives variable length message sent to the
* process defined by process_handle.
* It is a blocking call.
*
* This function was implemented, for test purposes only, by Eric Goldstein.
* It simply calls NDS_OS_Get_Message to do the actual work.  Based on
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
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Get_MessageEx)

   STATUS  		result;
   unsigned long	tmp_item[MAX_QUEUE_ITEM_SIZE/MSG_UNIT_SIZE];
   UNSIGNED RecvLen	= 0;				

   process_handle -= X_FIRST_PROCESS_HANDLE;
    /* Check that the process handle is valid */
    if ((process_handle >= (sizeof(X_NDS_task) / sizeof (X_NDS_task[0]))) ||
        (X_NDS_task[process_handle].status == NDS_FREE))
	{
		XDEBUG_ERROR_1(0u, "process_handle is not valid process_handle = %d", process_handle);
		XDEBUG_ASSERT_ZERO("process_handle is not valid");
		return X_NDS_OS_STATUS_FAIL;
	}

	dbg_check_queue( process_handle, "X_NDS_OS_Get_MessageEx", __LINE__, __FILE__ );
    /* Receive msg */
    result = NU_Receive_From_Queue(
	                        &X_NDS_task[process_handle].queue,
				tmp_item,
				max_len/MSG_UNIT_SIZE,
				&RecvLen,
				NU_SUSPEND
				);

    /* if receive failed return error */
    if (result != NU_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("NU_Receive_From_Queue was failed");
        return X_NDS_OS_STATUS_FAIL;
	}

	X_NDS_task[process_handle].queue_count--;
    
     /* Copy the message */
   memcpy (item, tmp_item, RecvLen*MSG_UNIT_SIZE);
    
    return X_NDS_OS_STATUS_OK;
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

int X_NDS_OS_Print10(char* format, X10 parm)
{
	o_printf (
		format,
		parm[0], parm[1], parm[2], parm[3], parm[4],
		parm[5], parm[6], parm[7], parm[8], parm[9] );

	return X_NDS_OS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static void InitSemaphores (void)
/*!<
  \Description: Initalize the array of semaphores
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	int i = 0;

	for ( i = 0; i < X_NDS_MAX_SEM; ++i )
	{
		X_NDS_sem_extended[i].status = SEM_FREE;
	}

}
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
		if( X_NDS_task[ slot ].status == NDS_FREE )
		{
			return X_NDS_OS_STATUS_OK;
		}
		if( IsEqualTask( (unsigned long)(&X_NDS_task[ slot ].task), *p_task_id ) )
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
