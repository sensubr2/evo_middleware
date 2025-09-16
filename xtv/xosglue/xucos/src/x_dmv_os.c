/******************************************************/
/* DMV_UCOS.C File - OS Porting Layer for DMV UCOS OS */
/* ---------------                                    */
/******************************************************/
#include <string.h>
#include <stdio.h>
#ifdef SET_TIME_IN_KERNEL
#include <time.h>
#endif
#include "xosglue_defs.h"
#include "xporting.h"
#include "ndstypes.h"
#include "xtvtypes.h"
#ifdef XOSGLUE_FOR_DIRECTV
#include "x_dmv_os_dtv.h"
#ifndef DIGIBOX_MODE  /* not DIGIBOX_MODE */
#include "xt_t048.h"
#include "xtvser_common.h"
#else /* DIGIBOX_MODE */
#define XMW_Printf(string) 	 ((void) 0)
#if defined XTVSER_CONFIG_PLATFORM_HUMAX
#define XTVSER_CONFIG_CPU_NAME		"ST5528"
#elif defined XTVSER_CONFIG_PLATFORM_CNXNT
#define XTVSER_CONFIG_CPU_NAME      "CX24167"
#else
#error "XTVSER_CONFIG_PLATFORM not defined"
#endif

#define VERSION_STRING(component_str, version_str) \
	"@@ XTVSer: " component_str " @ObjectVer@" version_str "@" XTVSER_CONFIG_CPU_NAME "@DBOX@" __DATE__ "@"

#define XDEBUG_DEFINE_GROUP_INFO(groupId, groupName) 	 typedef int XXX_un_used_group
#define XDEBUG_DEFINE_FILE_INFO(fileId, fileName) 		 typedef int XXX_un_used_file
#define XDEBUG_DEFINE_FUNC_INFO(funcName) 				 typedef int XXX_un_used_func
#define XDEBUG_ASSERT(expression) 						 ((void) 0)
#define XDEBUG_ASSERT_ZERO(message) 					 ((void) 0)
#endif /* DIGIBOX_MODE */

#else /* XOSGLUE_FOR_DIRECTV */
#include "x_dmv_os.h"
#include "xt_t048.h"
#endif /* XOSGLUE_FOR_DIRECTV */

#ifdef SET_TIME_IN_KERNEL
/* Number of system ticks per second assuming clock tick time is 10 MS. */
#define CLOCK_TICKS_PER_SEC     (100UL)
#define CLOCK_TICK_IN_NS        (1000000000UL / CLOCK_TICKS_PER_SEC)
#endif


#if defined (ST20)
#	include "ucst20.h"
#	define	OSEnterCritical OS_ENTER_CRITICAL
#	define	OSExitCritical	OS_EXIT_CRITICAL
#else
	extern void OSEnterCritical (void);
	extern void OSExitCritical (void);
#endif

XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("x_dmv_os.c", XOSGLUE_COMP)
/* at the moment printing during task creation causes problems ... */
#define X_NDS_OS_PRINT(X)
#define X_NDS_OS_INVALID_SLOT (-1)

/* here is another great one: under windows snprintf is called _snprintf ... great ! */
#ifdef XTVSER_CONFIG_PLATFORM_PC
#define snprintf _snprintf
#endif

int IsEqualTask(unsigned long taskID1, unsigned long taskID2);
/* number of XTV tasks in Directv:

======
cperel 21/1:
  1 for PSC message loop (XMWInit.c)
  1 for XPUSH (seq.c)
  1 for XSEG (xseg_task.c)
  1 for filesystem background delete task (NdsTask.c)
  1 for database flush (xdb.c)
  1 for xdebug (xdebug.c)
 --
  6 task without RPC
+
  5 for jungo usage
 --
 11 tasks with jungo

(for RPC add 4 tasks)

(in DIGIBOX_MODE we need only for jungo so we need 5)
======

*/
#ifdef XOSGLUE_FOR_DIRECTV
#ifndef DIGIBOX_MODE /* not DIGIBOX_MODE */

#if defined XTVSER_CONFIG_RPC_ON
#define X_NDS_OS_MAX_TASK      16  /* KTAL: instead of 7, the MS need another 8 tasks, 1 -- ULive00053289 */
#else
#define X_NDS_OS_MAX_TASK      11
#endif /* XTVSER_CONFIG_RPC_ON */

#else /* DIGIBOX_MODE */

#if defined XTVSER_CONFIG_RPC_ON
#define X_NDS_OS_MAX_TASK      9
#else
#define X_NDS_OS_MAX_TASK      5
#endif /* XTVSER_CONFIG_RPC_ON */

#endif /* end:DIGIBOX_MODE */

#define X_NDS_OS_MAX_PROC_NAME 16

#define X_NDS_OS_STACK_SIZE      (12 * 1024)
#define X_NDS_OS_QUEUE_SIZE      50
#define METADATA_QUEUE_SIZE		 (500 - X_NDS_OS_QUEUE_SIZE)
#define XTVFS_QUEUE_SIZE		 (256 - X_NDS_OS_QUEUE_SIZE)


#ifndef DIGIBOX_MODE /* not DIGIBOX_MODE */

#define X_NDS_OS_MAX_QUEUES_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_QUEUE_SIZE) + METADATA_QUEUE_SIZE + XTVFS_QUEUE_SIZE
#define X_NDS_OS_MAX_STACKS_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_STACK_SIZE)

#else /* DIGIBOX_MODE */

#define X_NDS_OS_MAX_QUEUES_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_QUEUE_SIZE) //for 5 tasks = 250
#define X_NDS_OS_MAX_STACKS_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_STACK_SIZE) //for 5 tasks = 61440

#endif /* DIGIBOX_MODE */

/* cperel: all of this should be here after all other defines */
#define STR_DEF(x) STR_HELPER(x)
#define STR_HELPER(x) #x

#ifndef DIGIBOX_MODE /* not DIGIBOX_MODE */
char X_DMV_OS_ver[] = XTVSER_VERSION_STRING ("XOSGLUE tasks:" STR_DEF(X_NDS_OS_MAX_TASK),"0.30.1");
#else /* DIGIBOX_MODE */
char X_DMV_OS_ver[] = VERSION_STRING ("XOSGLUE tasks:" STR_DEF(X_NDS_OS_MAX_TASK),"0.30.1d");
#endif /* DIGIBOX_MODE */

#else /* XOSGLUE_FOR_DIRECTV */
/*
This if-def ladder is not required as this code base is only for CDI STBs now. Changing to a single definition of X_NDS_OS_MAX_TASK_DEFAULT of 40.
This will increase the data memory by a few bytes. Previously, this component used to allocate the entire stack memory for each thread based on this definition of
number of tasks, that is when the MAX_TASKs had to be carefully managed. Now, for all evolution projects it can be 40. There's no need to differentiate different profiles.
*/

#define X_NDS_OS_MAX_TASK_DEFAULT	50

#ifndef XTVSER_CONFIG_RPC_ON
#define X_NDS_OS_MAX_TASK			X_NDS_OS_MAX_TASK_DEFAULT
#else
#define X_NDS_OS_MAX_TASK_FOR_RPC	5  /* number of tasks needed by RPC */
#define X_NDS_OS_MAX_TASK			(X_NDS_OS_MAX_TASK_DEFAULT + X_NDS_OS_MAX_TASK_FOR_RPC)
#endif /* XTVSER_CONFIG_RPC_ON */

#define X_NDS_OS_MAX_PROC_NAME 16

#define X_NDS_OS_STACK_SIZE      (12 * 1024)
#define X_NDS_OS_QUEUE_SIZE      50
#define METADATA_QUEUE_SIZE		 (500 - X_NDS_OS_QUEUE_SIZE)
#define XTVFS_QUEUE_SIZE		 (256 - X_NDS_OS_QUEUE_SIZE)
#define PSC_QUEUE_SIZE			 (255)
#define PUSH_QUEUE_SIZE			 (200)


//#define X_NDS_OS_MAX_QUEUES_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_QUEUE_SIZE) + METADATA_QUEUE_SIZE + XTVFS_QUEUE_SIZE + PSC_QUEUE_SIZE + PUSH_QUEUE_SIZE
#define X_NDS_OS_MAX_QUEUES_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_QUEUE_SIZE) + METADATA_QUEUE_SIZE + XTVFS_QUEUE_SIZE
#define X_NDS_OS_MAX_STACKS_SIZE    (X_NDS_OS_MAX_TASK*X_NDS_OS_STACK_SIZE)

#endif /* XOSGLUE_FOR_DIRECTV */

#define X_NDS_OS_FREE		 0
#define X_NDS_OS_IN_USE		 1
#define X_NDS_OS_CONST_EVENT 0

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
   X_NDS_OS_PRIORITY_LEVEL_99,
   X_NDS_OS_PRIORITY_LEVEL_100,
   X_NDS_OS_PRIORITY_LEVEL_101,
   X_NDS_OS_PRIORITY_LEVEL_102,
   X_NDS_OS_PRIORITY_LEVEL_103
};

typedef struct
{
	int						status;
	char					process_abbreviation[X_NDS_OS_MAX_PROC_NAME];
	X_NDS_OS_MAIN_FUNCTION	*task_main_function;
	int						priority;
	void					*queue;
	XUCHAR					tag;
	unsigned char			*stack;
	unsigned long			stack_base; /* for X_NDS_OS_GetStackInfo ONLY!!! */
	unsigned long			stack_size;
	unsigned long			task;
	void					**queue_buf;
} X_NDS_OS_TASK;


/* varaibles */

static void*			g_queue_buf[X_NDS_OS_MAX_QUEUES_SIZE];
static int				g_queue_index = 0;

#ifndef XOSGLUE_DOES_NOT_PASS_STACK_BUFFER

static unsigned char	g_stack_buf[X_NDS_OS_MAX_STACKS_SIZE];

#else

static unsigned char	g_stack_buf[X_NDS_OS_MAX_TASK];

#endif

static int				g_stack_index = 0;
static X_NDS_OS_TASK    g_tasks[X_NDS_OS_MAX_TASK];
/*********************/
/* Debug Definitions */
/*********************/

#if defined  X_NDS_OS_DEBUG || defined (X_NDS_OS_DEBUG_MSG)

typedef struct
{
   volatile XULONG  post_msg_count;
   volatile XUSHORT post_msg_fail_count;
   XULONG  get_msg_count;
   XUSHORT get_msg_fail_count;
} TASK_DEBUG_DATA;

static TASK_DEBUG_DATA g_tasks_debug_data[X_NDS_OS_MAX_TASK];

#ifndef XOSGLUE_FOR_DIRECTV /* not XOSGLUE_FOR_DIRECTV */
typedef struct XMSG_
{
	XUSHORT	class;
	XUSHORT	type;
	XCHAR	c[8];
} XMSG;
#endif /* not XOSGLUE_FOR_DIRECTV */

#endif

static void Default_main_function(void* data)
{
	int slot = (int)data;

	g_tasks[ slot ].task = X_NDS_OS_Get_Task_Handle();
	g_tasks[ slot ].stack_base = (unsigned long)&slot;

	if( g_tasks[slot].task_main_function != NULL )
	{
		g_tasks[slot].task_main_function( NULL );
	}
}

static void f0(void* p) { Default_main_function( (void*)0 ); }
static void f1(void* p) { Default_main_function( (void*)1 ); }
static void f2(void* p) { Default_main_function( (void*)2 ); }
static void f3(void* p) { Default_main_function( (void*)3 ); }
static void f4(void* p) { Default_main_function( (void*)4 ); }
static void f5(void* p) { Default_main_function( (void*)5 ); }
static void f6(void* p) { Default_main_function( (void*)6 ); }
static void f7(void* p) { Default_main_function( (void*)7 ); }
static void f8(void* p) { Default_main_function( (void*)8 ); }
static void f9(void* p) { Default_main_function( (void*)9 ); }

static void f10(void* p) { Default_main_function( (void*)10 ); }
static void f11(void* p) { Default_main_function( (void*)11 ); }
static void f12(void* p) { Default_main_function( (void*)12 ); }
static void f13(void* p) { Default_main_function( (void*)13 ); }
static void f14(void* p) { Default_main_function( (void*)14 ); }
static void f15(void* p) { Default_main_function( (void*)15 ); }
static void f16(void* p) { Default_main_function( (void*)16 ); }
static void f17(void* p) { Default_main_function( (void*)17 ); }
static void f18(void* p) { Default_main_function( (void*)18 ); }
static void f19(void* p) { Default_main_function( (void*)19 ); }

static void f20(void* p) { Default_main_function( (void*)20 ); }
static void f21(void* p) { Default_main_function( (void*)21 ); }
static void f22(void* p) { Default_main_function( (void*)22 ); }
static void f23(void* p) { Default_main_function( (void*)23 ); }
static void f24(void* p) { Default_main_function( (void*)24 ); }
static void f25(void* p) { Default_main_function( (void*)25 ); }
static void f26(void* p) { Default_main_function( (void*)26 ); }
static void f27(void* p) { Default_main_function( (void*)27 ); }
static void f28(void* p) { Default_main_function( (void*)28 ); }
static void f29(void* p) { Default_main_function( (void*)29 ); }

static void f30(void* p) { Default_main_function( (void*)30 ); }
static void f31(void* p) { Default_main_function( (void*)31 ); }
static void f32(void* p) { Default_main_function( (void*)32 ); }
static void f33(void* p) { Default_main_function( (void*)33 ); }
static void f34(void* p) { Default_main_function( (void*)34 ); }
static void f35(void* p) { Default_main_function( (void*)35 ); }
static void f36(void* p) { Default_main_function( (void*)36 ); }
static void f37(void* p) { Default_main_function( (void*)37 ); }
static void f38(void* p) { Default_main_function( (void*)38 ); }
static void f39(void* p) { Default_main_function( (void*)39 ); }

static void f40(void* p) { Default_main_function( (void*)40 ); }
static void f41(void* p) { Default_main_function( (void*)41 ); }
static void f42(void* p) { Default_main_function( (void*)42 ); }
static void f43(void* p) { Default_main_function( (void*)43 ); }
static void f44(void* p) { Default_main_function( (void*)44 ); }
static void f45(void* p) { Default_main_function( (void*)45 ); }
static void f46(void* p) { Default_main_function( (void*)46 ); }
static void f47(void* p) { Default_main_function( (void*)47 ); }
static void f48(void* p) { Default_main_function( (void*)48 ); }
static void f49(void* p) { Default_main_function( (void*)49 ); }

/**************************************************
 *    X_NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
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
 *  X_OK - if task was successfully created
 *  X_ERROR               - if task was not created for any reason.
 */
int X_NDS_OS_CreateProcess (char                  *process_abbreviation,
							X_NDS_OS_MAIN_FUNCTION  *task_main_function,
							int                   priority_index,
							unsigned long         stack_size,
							unsigned long         queue_size,
							int                   queue_item_size,
							unsigned long         *process_handle)
{
	int j;
	int free_slot;
	NDS_STATUS call_rslt;
	XUCHAR	buCos_queue_size;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;
	X_NDS_OS_MAIN_FUNCTION  *fu = NULL;
	XDEBUG_DEFINE_FUNC("X_NDS_OS_CreateProcess")

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	/*
		the smart thing to do is to cast the queue size to byte here and use
		the new value throughout. the casting is done since uCos interface for
		queue size is a byte.

	*/


	/* NOTE:			uCos to ST20 wrapper implementation is discarding the message buffer
						pointer passed in as the first parameter to OSQCreate(). this basically means
						that the whole queue buffer implemented in X_DMV_OS is not used!
	*/


	/* X_NDS_OS_ASSERT(queue_size <= 0xFF); */

	/* Shai: patch for the metadata */
	if (queue_size >= 0xFF) {
		queue_size = 0xFF;
	}


	XDEBUG_ASSERT(stack_size < 0xFFFF);
	buCos_queue_size = (XUCHAR)queue_size;

	free_slot = -1;
	for (j = 0; j < sizeof (g_tasks) / sizeof (g_tasks[0]); j++)
	{
		if (g_tasks[j].status == X_NDS_OS_FREE)
		{
			free_slot = j;
			break;
		}
	}

	/* for compilers that may optimize away variables that are not used */
	if( 0 == version_str )
	{
		return -1;
	}

	if (free_slot != -1)
	{

/* In CDI evolution boxes, the call sequence is like this : X_NDS_OS_CreateProcess -> OSAddTaskEx -> pthread create.
   Linux allow us to create thread with same priority, so removing the restriction which does not allow to create thread with same priority.
*/

#ifndef XOSGLUE_DOES_NOT_PASS_STACK_BUFFER
		/* Check unic task priorities for ucos and vxworks */
		for( j = 0; j < (int)(sizeof(g_tasks)/sizeof(g_tasks[0])); j++ )
		{
			if( g_tasks[ j ].status == X_NDS_OS_FREE )
			{
				continue;
			}
			if( g_tasks[ j ].priority == (int)priorities[ priority_index ] )
			{
#ifdef XOSGLUE_CONFIG_OS_FLOW_CONTROL          /* Debug output enabled */
				{
					char prn_buf[128];
					sprintf((char *)prn_buf, "NDS. priority = %d, priority_index = %d not unic!!!",
							(int)priorities[ priority_index ], priority_index );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
					XDEBUG_ASSERT(0);
				}
#endif
				return -1;
			}
		}
#endif /*XOSGLUE_DOES_NOT_PASS_STACK_BUFFER */
		g_tasks[free_slot].status = X_NDS_OS_IN_USE;

		/* Create Queue */
		/* ------------ */
        /*   Make sure that task allocation does not exceed maximum queue size */
        if ( (g_queue_index+buCos_queue_size) > X_NDS_OS_MAX_QUEUES_SIZE)
        {
#ifdef X_NDS_OS_DEBUG
            {
					char prn_buf[128];
                    sprintf ( prn_buf, "X_NDS_OS_CreateProcess: failed! Task:%s exceeded max. queues, Queues Req: %d \n",
                            process_abbreviation, buCos_queue_size );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
					XDEBUG_ASSERT(0);

            }
#endif
			g_tasks[free_slot].status = X_NDS_OS_FREE;
			return ( X_ERROR );
        }
/*
In CDI evolution boxes, the call sequence is like this : X_NDS_OS_CreateProcess -> OSAddTaskEx -> pthread create.
During pthread create we are passing the stack size which is much bigger than the one which is passed, so it does make sense to check stack size, as we are not allocating any memory.
*/
#ifndef XOSGLUE_DOES_NOT_PASS_STACK_BUFFER
        /*   Make sure that task allocation does not exceed maximum stack size */
        if ((g_stack_index + stack_size) > X_NDS_OS_MAX_STACKS_SIZE)
        {

#ifdef X_NDS_OS_DEBUG
            {
					char prn_buf[128];
                    sprintf ( prn_buf, "X_NDS_OS_CreateProcess: failed! Task:%s exceeded max. stack, Stack Req: %u \n",
                            process_abbreviation, stack_size );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
					XDEBUG_ASSERT(0);

            }
#endif

			g_tasks[free_slot].status = X_NDS_OS_FREE;
			return X_ERROR;
        }

/* In CDI evolution boxes, the call sequence is like this : X_NDS_OS_CreateProcess -> OSAddTaskEx -> pthread create.
	OSAddTaskEx takes an pointer called "stack_start" which is supposed to be pointing to memory allocated by the client.
	In ucos wrapper, there is no use for this buffer as of today. (vresion _CI_0004 , 23/08/2012). So instead of passing the a bufer to the allocated
	g_stack_buf of size X_NDS_OS_MAX_STACKS_SIZE I am declaring it to be of size X_NDS_OS_MAX_TASK so that I will have a unique pointer,
	pointing to a single byte for each task that is created using XOSGLUE. This is not really needed, but is left in place only as a convenience - in case
	if we have to identify tasks based on stack_Start pointer, if at all.
*/
        g_tasks[free_slot].stack = &g_stack_buf[g_stack_index];
#else
		g_tasks[free_slot].stack = &g_stack_buf[free_slot];
#endif /* XOSGLUE_DOES_NOT_PASS_STACK_BUFFER */
		g_tasks[free_slot].stack_size = stack_size;
        g_stack_index += (int)stack_size;

        g_tasks[free_slot].queue_buf = &g_queue_buf[g_queue_index];
        g_queue_index += (int)buCos_queue_size;

		g_tasks[free_slot].tag = (free_slot + 1) * 2;

		XDEBUG_EXTBEFORE_2( 0u, "OSQCreate call, pQueue = 0X%08x, buCos_queue_size = %d",
						g_tasks[free_slot].queue_buf, buCos_queue_size );
		g_tasks[free_slot].queue = OSQCreate (g_tasks[free_slot].queue_buf,
		                                      buCos_queue_size);
		XDEBUG_EXTAFTER_1( 0u, "OSQCreate return queue = 0x%08X", g_tasks[free_slot].queue );

#if defined (X_NDS_OS_DEBUG)	|| defined (X_NDS_OS_DEBUG_MSG)
            {
					char prn_buf[128];
                    sprintf ( prn_buf, "X_NDS_OS_CreateProcess: slot=%08X, queue=%p \n",
                            free_slot, g_tasks[free_slot].queue );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );

					/* check if the queue creation failed ! */
					XDEBUG_ASSERT(g_tasks[free_slot].queue);

                    g_tasks_debug_data[free_slot].post_msg_count = 0;
                    g_tasks_debug_data[free_slot].post_msg_fail_count = 0;
                    g_tasks_debug_data[free_slot].get_msg_count = 0;
                    g_tasks_debug_data[free_slot].get_msg_fail_count = 0;
            }
#endif

		/* Create Task */
		/* ----------- */
		g_tasks[free_slot].task_main_function = task_main_function;
		g_tasks[free_slot].priority = (int)priorities[ priority_index ];
		strncpy (g_tasks[free_slot].process_abbreviation,
		         process_abbreviation,
		         X_NDS_OS_MAX_PROC_NAME - 1);

		switch( free_slot )
		{
		case 0: fu = (X_NDS_OS_MAIN_FUNCTION*)f0; break;
		case 1: fu = (X_NDS_OS_MAIN_FUNCTION*)f1; break;
		case 2: fu = (X_NDS_OS_MAIN_FUNCTION*)f2; break;
		case 3: fu = (X_NDS_OS_MAIN_FUNCTION*)f3; break;
		case 4: fu = (X_NDS_OS_MAIN_FUNCTION*)f4; break;
		case 5: fu = (X_NDS_OS_MAIN_FUNCTION*)f5; break;
		case 6: fu = (X_NDS_OS_MAIN_FUNCTION*)f6; break;
		case 7: fu = (X_NDS_OS_MAIN_FUNCTION*)f7; break;
		case 8: fu = (X_NDS_OS_MAIN_FUNCTION*)f8; break;
		case 9: fu = (X_NDS_OS_MAIN_FUNCTION*)f9; break;

		case 10: fu = (X_NDS_OS_MAIN_FUNCTION*)f10; break;
		case 11: fu = (X_NDS_OS_MAIN_FUNCTION*)f11; break;
		case 12: fu = (X_NDS_OS_MAIN_FUNCTION*)f12; break;
		case 13: fu = (X_NDS_OS_MAIN_FUNCTION*)f13; break;
		case 14: fu = (X_NDS_OS_MAIN_FUNCTION*)f14; break;
		case 15: fu = (X_NDS_OS_MAIN_FUNCTION*)f15; break;
		case 16: fu = (X_NDS_OS_MAIN_FUNCTION*)f16; break;
		case 17: fu = (X_NDS_OS_MAIN_FUNCTION*)f17; break;
		case 18: fu = (X_NDS_OS_MAIN_FUNCTION*)f18; break;
		case 19: fu = (X_NDS_OS_MAIN_FUNCTION*)f19; break;

		case 20: fu = (X_NDS_OS_MAIN_FUNCTION*)f20; break;
		case 21: fu = (X_NDS_OS_MAIN_FUNCTION*)f21; break;
		case 22: fu = (X_NDS_OS_MAIN_FUNCTION*)f22; break;
		case 23: fu = (X_NDS_OS_MAIN_FUNCTION*)f23; break;
		case 24: fu = (X_NDS_OS_MAIN_FUNCTION*)f24; break;
		case 25: fu = (X_NDS_OS_MAIN_FUNCTION*)f25; break;
		case 26: fu = (X_NDS_OS_MAIN_FUNCTION*)f26; break;
		case 27: fu = (X_NDS_OS_MAIN_FUNCTION*)f27; break;
		case 28: fu = (X_NDS_OS_MAIN_FUNCTION*)f28; break;
		case 29: fu = (X_NDS_OS_MAIN_FUNCTION*)f29; break;

		case 30: fu = (X_NDS_OS_MAIN_FUNCTION*)f30; break;
		case 31: fu = (X_NDS_OS_MAIN_FUNCTION*)f31; break;
		case 32: fu = (X_NDS_OS_MAIN_FUNCTION*)f32; break;
		case 33: fu = (X_NDS_OS_MAIN_FUNCTION*)f33; break;
		case 34: fu = (X_NDS_OS_MAIN_FUNCTION*)f34; break;
		case 35: fu = (X_NDS_OS_MAIN_FUNCTION*)f35; break;
		case 36: fu = (X_NDS_OS_MAIN_FUNCTION*)f36; break;
		case 37: fu = (X_NDS_OS_MAIN_FUNCTION*)f37; break;
		case 38: fu = (X_NDS_OS_MAIN_FUNCTION*)f38; break;
		case 39: fu = (X_NDS_OS_MAIN_FUNCTION*)f39; break;

		case 40: fu = (X_NDS_OS_MAIN_FUNCTION*)f40; break;
		case 41: fu = (X_NDS_OS_MAIN_FUNCTION*)f41; break;
		case 42: fu = (X_NDS_OS_MAIN_FUNCTION*)f42; break;
		case 43: fu = (X_NDS_OS_MAIN_FUNCTION*)f43; break;
		case 44: fu = (X_NDS_OS_MAIN_FUNCTION*)f44; break;
		case 45: fu = (X_NDS_OS_MAIN_FUNCTION*)f45; break;
		case 46: fu = (X_NDS_OS_MAIN_FUNCTION*)f46; break;
		case 47: fu = (X_NDS_OS_MAIN_FUNCTION*)f47; break;
		case 48: fu = (X_NDS_OS_MAIN_FUNCTION*)f48; break;
		case 49: fu = (X_NDS_OS_MAIN_FUNCTION*)f49; break;

		default: XDEBUG_ASSERT(0); break;
		}

		XDEBUG_EXTBEFORE_4( 0u, "OSAddTask call, priority = %d, stack = 0X%08x, stack_size = %d, free_slot = %d",
						priorities[priority_index], g_tasks[free_slot].stack, stack_size, free_slot );
		call_rslt = OSAddTask(	fu,
								(XUCHAR)priorities[priority_index],
								(XULONG*)g_tasks[free_slot].stack,
								(XUSHORT)stack_size);
		XDEBUG_EXTAFTER_1( 0u, "OSAddTask return call_rslt = %d", call_rslt );

#ifdef X_NDS_OS_DEBUG
            {
                char prn_buf[128];

                    sprintf ( prn_buf, "X_NDS_OS_CreateProcess: abbr=%s, slot=%08X, priority=%d, stat=%d \n",
                            g_tasks[free_slot].process_abbreviation, free_slot,
                            priorities[priority_index], call_rslt );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
            }
#endif

		if (call_rslt != OS_NO_ERR)
		{
			g_tasks[free_slot].status = X_NDS_OS_FREE;
			XDEBUG_ASSERT(0);

			return (-1);
		}

		*process_handle = free_slot;
		return X_OK;
	}

	XDEBUG_ASSERT_ZERO("No free lost was found");
	return (-1);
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
 * X_OK    - if message was successfully sent
 * X_ERROR  - if message was not send for any reason.
 */
int X_NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
	XDEBUG_DEFINE_FUNC("X_NDS_OS_Send_Message")
	int       sig_stat;
	XUCHAR msg_stat;
	OSMsg *msg_p;

	if ((process_handle < (sizeof (g_tasks) / sizeof (g_tasks[0]))) &&
	    (g_tasks[process_handle].status == X_NDS_OS_IN_USE))
	{
	   msg_p = (OSMsg *) OSGetMsgBuffer(0, &msg_stat);

		if (msg_stat == OS_NO_ERR)
		{
			XUCHAR task_id;

			task_id = OSGetTaskID();

#ifdef X_NDS_OS_DEBUG

            X_NDS_OS_Enter_Critical ();
			g_tasks_debug_data[process_handle].post_msg_count++;
            X_NDS_OS_Exit_Critical ();
			/* Output debug message only for ECM task.. */
			if ( process_handle == 0 )
			{
				char prn_buf[128];
				sprintf ( prn_buf, "X_NDS_OS_Send_Message: hdle=%08lX, msg=%08lX, cnt=%08lX, fail_cnt=%04X \n",
				          process_handle, message,
				          g_tasks_debug_data[0].post_msg_count,
				          g_tasks_debug_data[0].post_msg_fail_count );
				X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
			}

#endif

			sig_stat = OSQPost (g_tasks[process_handle].queue, msg_p,
			                    task_id, g_tasks[process_handle].tag, message);

			if (sig_stat != OS_NO_ERR)
			{
				OSFreeMsgBuffer(msg_p);

#ifdef X_NDS_OS_DEBUG

                            {
                            char prn_buf[128];

                                    X_NDS_OS_Enter_Critical ();
                                    g_tasks_debug_data[process_handle].post_msg_fail_count++;
                                    X_NDS_OS_Exit_Critical ();

                                    sprintf ( prn_buf, "X_NDS_OS_Send_Message: *** OSQPost FAIL ***: st=%02X, tag=%02X, queue=%p, hdle=%08lX, msg=%08lX, fail_cnt=%04X \n",
                                            sig_stat, g_tasks[process_handle].tag,
                                            g_tasks[process_handle].queue, process_handle, message,
                                            g_tasks_debug_data[process_handle].post_msg_fail_count );
                                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
                        }
#endif

				XDEBUG_ASSERT_ZERO("error posting message");
				return X_ERROR;
			}

			return X_OK;
		}
#ifdef X_NDS_OS_DEBUG

		else
			{
			char prn_buf[128];
			sprintf ( prn_buf, "X_NDS_OS_Send_Message: *** OSGetMsgBuffer FAIL ***: hdle=%08lX, msg=%08lX \n",
			          process_handle, message );
			X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
			}
#endif
		}
#ifdef X_NDS_OS_DEBUG
	else
	{
		char prn_buf[128];
		sprintf ( prn_buf, "X_NDS_OS_Send_Message *** FAIL ***: st=%d, hdle=%08lX, msg=%08lX \n",
		          g_tasks[process_handle].status, process_handle, message );
		X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
	}
#endif
	XDEBUG_ASSERT_ZERO("error sending message");
	return X_ERROR;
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
 *  X_OK    - if message was received
 *  X_ERROR  - if process_handle is invalid.
 */
int X_NDS_OS_Get_Message (unsigned long process_handle, unsigned long *message)
{
	unsigned char sig_stat;
	OSMsg         *msg_p ;

	if ((process_handle < (sizeof (g_tasks) / sizeof (g_tasks[0]))) &&
	    (g_tasks[process_handle].status == X_NDS_OS_IN_USE))
	{

	   	#ifdef DEBUG_OUTPUT_ON
		#ifdef OS_FLOW_CONTROL
		/* Output debug message only for ECM task.. */
                if ( process_handle == 0 )
                {
                    char prn_buf[128];
                    sprintf ( prn_buf, "X_NDS_OS_Get_Message: queue=%p \n", g_tasks[0].queue );
                    X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
                }
        #endif
        #endif

		msg_p = OSQPend (g_tasks[process_handle].queue, 0, &sig_stat);

		if (sig_stat == OS_NO_ERR)
		{
		*message = (XULONG)msg_p->msg_ev;

#ifdef X_NDS_OS_DEBUG
			g_tasks_debug_data[process_handle].get_msg_count++;
			/* Output debug message only for ECM task.. */
			if ( process_handle == 0 )
                {
                    char prn_buf[128];
                            sprintf ( prn_buf, "X_NDS_OS_Get_Message:  hdle=%08lX, msg=%08lX, cnt=%08lX, fail_cnt=%04X \n",
                                    process_handle, *message, g_tasks_debug_data[0].get_msg_count,
                                    g_tasks_debug_data[0].get_msg_fail_count );
                            X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
                }
#endif

			OSFreeMsgBuffer(msg_p);

			return X_OK;
		}
#ifdef X_NDS_OS_DEBUG
		else
		{
			char prn_buf[128];
			g_tasks_debug_data[process_handle].get_msg_fail_count++;
			sprintf ( prn_buf, "X_NDS_OS_Get_Message: *** OSQPend FAIL ***: st=%d, hdle=%08lX, queue=%p, fail_cnt=%04X \n",
			          sig_stat, process_handle, g_tasks[process_handle].queue,
			          g_tasks_debug_data[process_handle].get_msg_fail_count );
			X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
	}
#endif
	}
#ifdef X_NDS_OS_DEBUG
	else
	{
		char prn_buf[128];
		sprintf ( prn_buf, "X_NDS_OS_Get_Message *** FAIL ***: st=%d, hdle=%08lX \n",
		          g_tasks[process_handle].status, process_handle );
		X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
	}
#endif

	*message = 0xffffffff;

	return X_ERROR;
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

	XDEBUG_EXTBEFORE_1( 0u, "OSSemCreate call, init_val = %d", init_val );
	*sem_handle = OSSemCreate((unsigned short)init_val);
	XDEBUG_EXTAFTER_1( 0u, "OSSemCreate return sem_handle = 0x%08X", *sem_handle );

#ifdef X_NDS_OS_DEBUG
	{
		char prn_buf[128];
		sprintf ( prn_buf, "X_NDS_OS_CreateSemaphore: sem_handle=%p \n", *sem_handle);
		X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
	}
#endif


	if (*sem_handle == (OS_EVENT *)0)
		result = X_ERROR;
	else
		result = X_OK;

	return ( result );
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
int X_NDS_OS_DestroySemaphore (void *sem_handle)
{
	return (OSSemDestroy (sem_handle));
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
	return (OSSemPost (sem_handle));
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
#endif
{
	unsigned char	err;
	int				stat;

	OSSemPend(sem_handle, (unsigned short)timeout, &err);
	switch( err )
	{
	case OS_NO_ERR:
		stat = X_NDS_OS_STATUS_OK;
		break;
	case OS_TIMEOUT:
		stat = X_NDS_OS_STATUS_TIMEOUT;
		break;
	default:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
#ifdef SEM_DEBUG
	o_printf("OS::SemPend: sem_handle 0x%08X, timeout=%d, stat=%d, err=%d, File=%s, Line=%d\n",
			*sem_handle, timeout, stat, err, File, Line);
#endif
	return ( stat );
}
/**************************************************
 *   X_NDS_OS_RequestSemaphore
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
int DEBUG_X_NDS_OS_RequestSemaphore(char * File, long Line, void *sem_handle)
#endif
{
#ifndef SEM_DEBUG
	return X_NDS_OS_RequestSemaphoreWithTimeout( sem_handle, 0 );
#else
	return DEBUG_X_NDS_OS_RequestSemaphoreWithTimeout( File, Line, sem_handle, 0 );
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
	return ( X_NDS_OS_TICKS_PER_SECOND );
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
    unsigned long   ticks = 0;
#ifdef SET_TIME_IN_KERNEL
    struct  timespec ts;
    int     res;
    res = clock_gettime(CLOCK_MONOTONIC, &ts);
    if (res != -1)
    {
        ticks  = ts.tv_sec * CLOCK_TICKS_PER_SEC;
        ticks += ts.tv_nsec / CLOCK_TICK_IN_NS;
    }
#else
    ticks = OSTimeGet();
#endif
    return ticks;
}


/**************************************************
 *   X_NDS_OS_Send_MessageEx
 **************************************************
 * Sends variable length message to the process
 * defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             item           - pointer to data to send
 *             item_size      - size of the data to send
 **************************************************
 *  Return values:
 *  X_OK    - if message was successfully sent
 *  X_ERROR  - if message was not send for any reason.
 */
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
	XDEBUG_DEFINE_FUNC("X_NDS_OS_Send_MessageEx")
	int       sig_stat;
	XUCHAR msg_stat;
	OSMsg *msg_p;

	if ((process_handle < (sizeof (g_tasks) / sizeof (g_tasks[0]))) &&
	    (g_tasks[process_handle].status == X_NDS_OS_IN_USE))
	{
			msg_p = (OSMsg *) OSGetMsgBuffer(item_size, &msg_stat);

		if (msg_stat == OS_NO_ERR)
			{
			XUCHAR task_id;

			task_id = OSGetTaskID();
#ifdef X_NDS_OS_DEBUG_MSG

            //X_NDS_OS_Enter_Critical ();
			g_tasks_debug_data[process_handle].post_msg_count++;
            //X_NDS_OS_Exit_Critical ();
			/* Output debug message only for ECM task.. */
			if ( process_handle == 0 || process_handle == 1)
			{
				char prn_buf[128];
				XMSG *xmsg = (XMSG *)item;

				sprintf ( prn_buf, "hdle=%u _X_NDS_OS_Send_MessageEx: msg=[%u,%u], cnt=%03u, fail_cnt=%u \n",
				          process_handle,
						  xmsg->class, xmsg->type,
				          g_tasks_debug_data[process_handle].post_msg_count,
				          g_tasks_debug_data[process_handle].post_msg_fail_count );
				XDEBUG_LOW_REPORT_0(0u, prn_buf);
				//X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
				prn_buf[0]='\0';
			}

#endif

				memcpy(msg_p->msg_pl,item,item_size);
				msg_p->msg_len=item_size;

				sig_stat = OSQPost(g_tasks[process_handle].queue, msg_p,
				                   task_id, g_tasks[process_handle].tag,
				                   X_NDS_OS_CONST_EVENT);

			if (sig_stat != OS_NO_ERR)
				{
					OSFreeMsgBuffer(msg_p);
#ifdef X_NDS_OS_DEBUG_MSG
                     {
                            char prn_buf[128];
							XMSG *xmsg = (XMSG *)item;

                            X_NDS_OS_Enter_Critical ();
                            g_tasks_debug_data[process_handle].post_msg_fail_count++;
                            X_NDS_OS_Exit_Critical ();

                            sprintf ( prn_buf, "X_NDS_OS_Send_Message: *** OSQPost FAIL ***: st=%02X, tag=%02X, queue=%p, hdle=%08lX, msg=[%u,%u], fail_cnt=%04X \n",
                                    sig_stat, g_tasks[process_handle].tag,
                                    g_tasks[process_handle].queue, process_handle, xmsg->class, xmsg->type,
                                    g_tasks_debug_data[process_handle].post_msg_fail_count );
                            XDEBUG_LOW_REPORT_0(0u,  prn_buf );
                     }
#endif


					XDEBUG_ASSERT_ZERO("error posting message");
					return X_ERROR;
				}

			return X_OK;
			}
#ifdef X_NDS_OS_DEBUG_MSG
		else
		{
			char prn_buf[128];
			XMSG *xmsg = (XMSG *)item;

			sprintf ( prn_buf, "X_NDS_OS_Send_Message: *** OSGetMsgBuffer FAIL ***: hdle=%08lX, msg=[%u,%u] \n",
			          process_handle, xmsg->class, xmsg->type );
			XDEBUG_LOW_REPORT_0(0u,  prn_buf );
		}
#endif
		}
#ifdef X_NDS_OS_DEBUG_MSG
	else
	{
		char prn_buf[128];
		XMSG *xmsg = (XMSG *)item;

		sprintf ( prn_buf, "X_NDS_OS_Send_Message *** FAIL ***: st=%d, hdle=%08lX, msg=[%u,%u] \n",
		          g_tasks[process_handle].status, process_handle, xmsg->class, xmsg->type );
		XDEBUG_LOW_REPORT_0(0u,  prn_buf );
	}
#endif
	XDEBUG_ASSERT_ZERO("error sending message");
	return X_ERROR;
}


/**************************************************
 *   X_NDS_OS_Get_MessageEx
 **************************************************
 * Receives variable length message sent to the
 * process defined by process_handle.
 * It is a blocking call.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             item           - pointer to memory to receive data
 *             max_len        - the maximum memory size allowed
 **************************************************
 *  Return values:
 * X_OK    - if message was received
 * X_ERROR  - if process_handle is invalid.
 */
int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{
	XDEBUG_DEFINE_FUNC("X_NDS_OS_Get_MessageEx")

	unsigned char sig_stat;
	OSMsg *msg_p ;

	if ((process_handle < (sizeof (g_tasks) / sizeof (g_tasks[0]))) &&
	    (g_tasks[process_handle].status == X_NDS_OS_IN_USE))
	{
		msg_p = OSQPend (g_tasks[process_handle].queue, 0, &sig_stat);
		if (sig_stat == OS_NO_ERR )
		{
		if (msg_p->msg_len > max_len)
			{
				return X_ERROR;
			}

		memcpy(item,msg_p->msg_pl,msg_p->msg_len);

		#ifdef X_NDS_OS_DEBUG_MSG
			g_tasks_debug_data[process_handle].get_msg_count++;
			/* Output debug message only for ECM task.. */
			if ( process_handle == 0  || process_handle == 1)
                {
                    char prn_buf[128];
					XMSG *xmsg = (XMSG *)item;

					sprintf ( prn_buf, "hdle=%u _X_NDS_OS_Get_MessageEx:  msg=[%u,%u], cnt=%03u, fail_cnt=%u \n",
                              process_handle,
							  xmsg->class, xmsg->type,
							  g_tasks_debug_data[process_handle].get_msg_count,
                              g_tasks_debug_data[process_handle].get_msg_fail_count );

					XDEBUG_LOW_REPORT_0(0u, prn_buf);
                    //X_NDS_OS_PRINT ( (XUCHAR *) prn_buf );
					prn_buf[0]='\0';
                }
		#endif

		OSFreeMsgBuffer(msg_p);

			return X_OK;
		}
	}

	return X_ERROR;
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
	unsigned char UC_TaskHandle = 0;

	UC_TaskHandle = OSGetTaskID();
	UL_TaskHandle = (unsigned long)UC_TaskHandle;

	return UL_TaskHandle;
}


/* NOTE: X_NDS_OS_Print10 MUST GO AWAY ! only the filesystem and the metadata is using it !*/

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
	unsigned char debug_string[255];
	unsigned char cr[]= "\r";

	snprintf((char*)debug_string,254, format,
				parm[0], parm[1], parm[2], parm[3], parm[4],
				parm[5], parm[6], parm[7], parm[8], parm[9] );

	XMW_Printf(debug_string);
	XMW_Printf(cr);
	return X_OK;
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
	for( slot = 0; slot < X_NDS_OS_MAX_TASK; slot++ )
	{
		if( g_tasks[ slot ].status == X_NDS_OS_FREE )
		{
			return X_NDS_OS_STATUS_OK;
		}
		if( IsEqualTask( g_tasks[ slot ].task, *p_task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_OS_MAX_TASK )
	{
		*pp_task_name = g_tasks[ slot ].process_abbreviation;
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
		if( g_tasks[ slot ].status == X_NDS_OS_FREE )
		{
			continue;
		}
		if( IsEqualTask( g_tasks[ slot ].task, task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_MAX_TASK )
	{
		*p_total_stack_size_bytes = g_tasks[ slot ].stack_size;
		stack_usage = (long)g_tasks[ slot ].stack_base - (long)&stack_usage; /* real head of stack! */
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
		memset( (void*)g_tasks, 0, sizeof(g_tasks) );
		g_init = E_XOSGLUE_INIT_STEP_1;
		g_sem_handle = NULL; /* no warn */
		/* without break !!! */
	case E_XOSGLUE_INIT_STEP_1:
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
	case E_XOSGLUE_INIT_STEP_1:
	case E_XOSGLUE_FULL_INIT:
		g_sem_handle = NULL; /* no warn */
		g_init = E_XOSGLUE_NOT_INIT;
		break;
	case E_XOSGLUE_NOT_INIT:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
	return stat;
}
