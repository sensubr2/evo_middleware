/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

 ==============================================================================
  Module Name					: prfagent.c
  Author						: Amatzia Tov
  Modified by					: Vasanthi Annamalai
  Orignal Version Date          : 8/12/2005
  Current Modified Version Date : 28/10/2011
  Orginial Version				: 5.0
  Current Version				: 25.2.1
 ==============================================================================
   
  Implementation Details:
 
  This module adds profiling capabilities to interactive applications and EPGs.

 ==============================================================================

  Define here:
   
  PRFA_DUMP_WHEN_FULL            For dumping trace buffer when full.
  PRFA_ACTIVE                    For activation upon startup.
  PRFA_ACTIVATE_CODE             Set the PRFA activation button.
  PRFA_TRACE_LENGTH              Default length for PRFA trace.
  PRFA_THREAD_PRIORITY           Set the priority of the trace dump thread
                                 (0-99 for XTV, 12-15 for verifier).
  PRFA_COMPACT_TRACE             Use base 81 for trace numbers.
  PRFA_VERTICAL_PROFILING        For profiling the application and XTV 
                                 code layers simultaneously.
  PRFA_ANALYZE_THRESHOLD         Default costly function threshold in msec
                                 (For post profiling trace analysis).
  PRFA_ANALYZE_CHANGE_RATE       Default threshold change rate
                                 (For post profiling trace analysis).

\******************************************************************************/

#define PRFA_ACTIVE                    PRFA_FALSE
#define PRFA_ACTIVATE_CODE             PRFA_KEY_BACK_UP
#define WINDOWS_OUT_FILE			   "D:\\Trace.log"
#define PRFA_TRACE_LENGTH				10
/******************************************************************************\
   INCLUDED FILES
\******************************************************************************/

#include "prfagent.h"

#ifdef THREAD_PRIORITY
	#define PRFA_THREAD_PRIORITY 99

#endif

#ifdef BUFFER
	#define PRFA_DUMP_WHEN_FULL
#endif

/******************************************************************************\
 INCLUDED FILES-SOCKET Progamming
\******************************************************************************/
// CQ 984890
// @author:Vasanthi
// @description:Included files for scoket
#ifdef SOCKET
#include "sys/socket.h"
#include "unistd.h"
#include "netinet/in.h"
#include "netinet/tcp.h"
#define MAX_RAM_SIZE 512000
int sockfd; 
#endif

/******************************************************************************\
 INCLUDED FILES-GENESIS
\******************************************************************************/

#ifdef PRFA_GENESIS
	#include "env.h"
	#include "mp.ih"
	#include "tmr.ih"
	#include "stdlib.h"
	#include <stdarg.h>
#endif
/******************************************************************************\
 INCLUDED FILES-LINUX
\******************************************************************************/

#if defined (PRFA_LINUX) || defined (PRFA_KERNEL_DRIVER)
	#include "xporting.h"
	#include "errno.h"
	#include "type.h"
	#include "coredbg.h"
	#include "stdio.h"
#endif
/******************************************************************************\
 INCLUDED FILES-XTV
\******************************************************************************/
#if defined (PRFA_XTV)
	//#include "opentvx.h"
	 #include "xporting.h"
	#include "malloc.h"
#endif
/******************************************************************************\
 INCLUDED FILES-WINDOWS
\******************************************************************************/
#ifdef PRFA_WINDOWS
	#include <time.h>
	#include <windows.h> 
	#include <stdio.h>
	#include <process.h>
	#include <string.h>
	#include <stdlib.h>
	#include <malloc.h>
#endif
/******************************************************************************\
 INCLUDED FILES-IENGINE
\******************************************************************************/
#ifdef PRFA_IENGINE
	#include "HtmlAPI.h"
#endif
/******************************************************************************\
 INCLUDED FILES-VERTICAL PROFILING
\******************************************************************************/
#ifdef PRFA_VERTICAL_PROFILING
	#include "xtv1_037.h"
#endif
/******************************************************************************\
 INCLUDED FILES-SKY
\******************************************************************************/
#ifdef PRFA_SKY
	#include "classes.h"
	#include "md.h"
#endif
/******************************************************************************\
 INCLUDED FILES-TRACER
\******************************************************************************/
#ifdef PRFA_TRACER
	#include "rip.h"
#endif

#ifndef EN2
	#define EN2
#endif /* EN2 */


/******************************************************************************\
 PLATFORM API DEFINITIONS 
\******************************************************************************/

/******************************************************************************\
 OPEN TV CODE DEFINTITION
\******************************************************************************/
#ifdef PRFA_OCODE
	#if defined (PRFA_GLUE)
		#define PRFA_GET_TICKS					O_ndsGetTicks()
		#define PRFA_GET_TICKS_PER_SEC			O_ndsGetTicksPerSec()
		#define PRFA_PROFILER_SET				O_ndsProfilerSet
	#else
		#define PRFA_GET_TICKS					0
		#define PRFA_GET_TICKS_PER_SEC			0
		#define PRFA_PROFILER_SET				profiler_set
	#endif /* PRFA_GLUE */

	#define PRFA_GET_THREAD_ID					1
	#define PRFA_DELAY                
	#define PRFA_MEMSET							O_memset
	#define PRFA_MEMCPY							O_memcpy
	#define PRFA_MALLOC							O_malloc
	#define PRFA_FREE							O_free
	#define PRFA_PRINT							O_debug
	#define PRFA_STRCPY							O_strcpy
	#define PRFA_SPRINTF						O_sprintf
	#define PRFA_ENTER_CRITICAL_SECTION
	#define PRFA_EXIT_CRITICAL_SECTION

/******************************************************************************\
 XTV CODE DEFINTITION
\******************************************************************************/
#elif defined (PRFA_XTV)
	#define PRFA_GET_TICKS                      X_NDS_OS_Get_Time_In_Ticks()
	#define PRFA_GET_TICKS_PER_SEC              X_NDS_OS_Time_Tick_Per_Sec()
	#define PRFA_PROFILER_SET					profiler_set
	#define PRFA_GET_THREAD_ID					DBPORT_CurrentTaskID()
	#define PRFA_DELAY							X_NDS_OS_Time_Delay
	#define PRFA_MEMSET							memset
	#define PRFA_MEMCPY							memcpy
	#define PRFA_MALLOC							malloc
	#define PRFA_FREE							free
	#define PRFA_PRINT							printf
	#define PRFA_STRCPY							strcpy
	#define PRFA_SPRINTF						sprintf
	#define PRFA_ENTER_CRITICAL_SECTION			X_NDS_OS_Enter_Critical()
	#define PRFA_EXIT_CRITICAL_SECTION			X_NDS_OS_Exit_Critical()

/******************************************************************************\
 DIRECT TV CODE DEFINTITION
\******************************************************************************/
#elif defined (PRFA_DIRECT)
	#define PRFA_GET_TICKS						X_NDS_OS_Get_Time_In_Ticks()
	#define PRFA_GET_TICKS_PER_SEC				X_NDS_OS_Time_Tick_Per_Sec()
	#define PRFA_PROFILER_SET					profiler_set
	#define PRFA_GET_THREAD_ID					DBPORT_CurrentTaskID()
	#define PRFA_DELAY							X_NDS_OS_Time_Delay
	#define PRFA_MEMSET							memset
	#define PRFA_MEMCPY							memcpy
	#define PRFA_MALLOC							malloc
	#define PRFA_FREE							free
	#define PRFA_PRINT							o_printf
	#define PRFA_STRCPY							strcpy
	#define PRFA_SPRINTF						sprintf
	#define PRFA_ENTER_CRITICAL_SECTION			X_NDS_OS_Enter_Critical()
	#define PRFA_EXIT_CRITICAL_SECTION			X_NDS_OS_Exit_Critical()

/******************************************************************************\
 LINUX CODE DEFINTITION
\******************************************************************************/
#elif defined (PRFA_LINUX) || defined (PRFA_KERNEL_DRIVER)
	#ifdef PRFA_LINUX
			/******************************************************************************\
			 xDEBUG
			\******************************************************************************/
			 #if defined (Xdebug)
				#include "stdarg.h"
				#include "apitype.h"
				#include "apixdbg.h"
				#define PRFA_PRINT(msg)              PRFDebug msg
				#define CORE_LOG_BUFFER_LENGTH  (256)
				extern UBYTE core_comp_id;
				extern LONG Corevsnprintf(char *s, unsigned int n, const char *format, va_list ap);
				void PRFDebug(const char *msg_str, ...);
				
				void PRFDebug(const char *msg_str, ...)
				{
						char msg_buffer[CORE_LOG_BUFFER_LENGTH];
						static int test_var=0;
						memset(msg_buffer, 0, CORE_LOG_BUFFER_LENGTH );
						va_list argptr;
						va_start(argptr, msg_str);
						vsprintf(msg_buffer, msg_str, argptr);
						va_end(argptr);
						APIDebug(core_comp_id, __FILE__, "xyz", __LINE__, (CORE_RAW_MSG_FLAG|4), (const char *)&msg_buffer);
				}
			/******************************************************************************\
			 COREDEBUG
			\******************************************************************************/
			#elif defined (Coredebug)
					#define PRFA_PRINT(msg)                    CoreDebug msg
			/******************************************************************************\
			 PRINTF
			\******************************************************************************/
			#elif defined (PRINTF)
					#define PRFA_PRINT(msg)                    printf msg

			#elif defined (SOCKET)
					#define PRFA_PRINT(msg)					   LogDataToSocket msg
					#include "stdarg.h"
					int sentByteLength;
				  
					int dataLength = 0;

					void LogDataToSocket(const char *msg_str, ... )
					{
						int length=strlen(msg_str);
						char error_buffer[256];

						va_list argptr;
						va_start(argptr, msg_str);
						vsprintf(error_buffer, msg_str, argptr);
						va_end(argptr);
						send(sockfd, error_buffer,strlen(error_buffer), 0);	
					}
			#endif

			#define PRFA_GET_TICKS						  X_NDS_OS_Get_Time_In_Ticks()
			#define PRFA_GET_TICKS_PER_SEC				  X_NDS_OS_Time_Tick_Per_Sec()
	
			#else
			#define PRFA_GET_TICKS						  ms_profiler_port_get_ticks()
			#define PRFA_GET_TICKS_PER_SEC                ms_profiler_get_ticks_per_second()
	#endif /* PRFA_LINUX */


		#define PRFA_PROFILER_SET						  profiler_set
		#define PRFA_GET_THREAD_ID						  getpid()
		#define PRFA_DELAY								  X_NDS_OS_Time_Delay
		#define PRFA_MEMSET								  memset
		#define PRFA_MEMCPY								  memcpy
		#define PRFA_MALLOC								  malloc
		#define PRFA_FREE								  free
		#define PRFA_STRCPY								  strcpy
		#define PRFA_SPRINTF							  sprintf
		#define PRFA_ENTER_CRITICAL_SECTION				  X_NDS_OS_Enter_Critical()
		#define PRFA_EXIT_CRITICAL_SECTION				  X_NDS_OS_Exit_Critical()

/******************************************************************************\
 WINDOWS CODE DEFINTITION
\******************************************************************************/
#elif defined (PRFA_WINDOWS)
		#define PRFA_GET_TICKS							  win_get_time()
		#define PRFA_GET_TICKS_PER_SEC					  win_ticks_per_sec()
		#define PRFA_PROFILER_SET						  profiler_set
		#define PRFA_GET_THREAD_ID						  getpid()
		#define PRFA_DELAY								  Sleep
		#define PRFA_MEMSET								  memset
		#define PRFA_MEMCPY								  memcpy
		#define PRFA_MALLOC								  malloc
		#define PRFA_FREE								  free
		#define PRFA_PRINT								  win_print
		#define PRFA_STRCPY								  strcpy
		#define PRFA_SPRINTF							  sprintf
		#define PRFA_ENTER_CRITICAL_SECTION				  EnterCriticalSection(&m_critical_section)
		#define PRFA_EXIT_CRITICAL_SECTION				  LeaveCriticalSection(&m_critical_section)
#endif /* PRFA_OCODE */

/******************************************************************************\
 Parameters definitions
\******************************************************************************/
/******************************************************************************\
 GENISIS
\******************************************************************************/
#ifdef PRFA_GENESIS
	#define PRFA_TIMER_PARAMS        void *ptr, o_message *msg
	#define PRFA_HANDLER_PARAMS      void *ptr, o_message *msg
/******************************************************************************\
 IENGINE
\******************************************************************************/
#elif defined (PRFA_IENGINE)
	#define PRFA_TIMER_PARAMS        TimerID timer_id, PageInstance *this_page
	#define PRFA_HANDLER_PARAMS      o_message *msg
#else
	#define PRFA_TIMER_PARAMS        void
	#define PRFA_HANDLER_PARAMS      void
#endif /* PRFA_GENESIS */
/******************************************************************************\
 WINDOWS
\******************************************************************************/
#ifdef PRFA_WINDOWS
	#define PRFA_THREAD_PARAMS       LPVOID data
	#define PRFA_THREAD_RETVAL       DWORD WINAPI
#else
	#define PRFA_THREAD_PARAMS       void* data
	#define PRFA_THREAD_RETVAL       void
#endif

/******************************************************************************\
  Constants
\******************************************************************************/

#define PRFA_TRUE                     1
#define PRFA_FALSE                    0

#define PRFA_SUCCESS                  0
#define PRFA_ERROR                    -1

#define MAX_NAME_SIZE                20
#define PRFA_OUTPUT_LINE_LENGTH      20

#define PRFA_KEY_NONE                -1
#define PRFA_KEY_HELP                 1
#define PRFA_KEY_INFO				  2
#define PRFA_KEY_LEFT                 8
#define PRFA_KEY_RIGHT                9
#define PRFA_KEY_DOWN                 10
#define PRFA_KEY_UP                   11
#define PRFA_KEY_SELECT               13
#define PRFA_KEY_BACK_UP              14
#define PRFA_KEY_STOP                 16
#define PRFA_KEY_PLAY                 17
#define PRFA_KEY_PAUSE                18
#define PRFA_KEY_REC                  19
#define PRFA_KEY_FAV_PLUS             20
#define PRFA_KEY_FAV_MINUS            21
#define PRFA_KEY_LNG                  22
#define PRFA_KEY_F1                   27
#define PRFA_KEY_RED                  28
#define PRFA_KEY_GREEN                29
#define PRFA_KEY_BLUE                 30
#define PRFA_KEY_YELLOW               31
#define PRFA_KEY_PP                   40
#define PRFA_KEY_AT                   41
#define PRFA_KEY_0                    48
#define PRFA_KEY_1                    49
#define PRFA_KEY_2                    50
#define PRFA_KEY_3                    51
#define PRFA_KEY_4                    52
#define PRFA_KEY_5                    53
#define PRFA_KEY_6                    54
#define PRFA_KEY_7                    55
#define PRFA_KEY_8                    56
#define PRFA_KEY_9                    57
#define PRFA_KEY_ASTERISK             66
#define PRFA_KEY_MATAV                144
#define PRFA_KEY_FAV                  145
#define PRFA_KEY_FF                   158
#define PRFA_KEY_RW                   159
#define PRFA_KEY_MOSAIC               512
#define PRFA_KEY_CHANNEL_DOWN         1280
#define PRFA_KEY_CHANNEL_UP           1281
#define PRFA_KEY_F2                   1282
#define PRFA_KEY_TV_GUIDE             1536
#define PRFA_KEY_VOOM                 1536
#define PRFA_KEY_BOX_OFFICE           1792
#define PRFA_KEY_SERVICES             1794
#define PRFA_KEY_WATCH                2049
#define PRFA_KEY_INTERACTIVE          2050

#define PRFA_TYPE_KEY_DOWN            7
#define PRFA_TYPE_KEY_UP              8
#define PRFA_TYPE_KEY_REPEAT          9

#define PRFA_SEED                     5645127


/******************************************************************************\
  LINUX
\******************************************************************************/
#ifdef PRFA_LINUX
	static int m_first_time = 1;
	static int linenum=1;
	int array[30000];
	static void dump_start();
#endif

/******************************************************************************\
  GENESIS
\******************************************************************************/
#ifdef  PRFA_GENESIS
	#define PRFA_CLASS_KEY             MP_CLASS_UIMS
	#define PRFA_CLASS_COMM            MP_CLASS_COMM
	#define PRFA_CLASS_SOCKET          MP_CLASS_SOCKET
#elif defined (PRFA_SKY)
	#define PRFA_CLASS_KEY             MD_CLASS_KEY
#else
	#define PRFA_CLASS_KEY             0
#endif /* PRFA_GENESIS */


/******************************************************************************\
  TRACE
\******************************************************************************/
#ifdef    PRFA_COMPACT_TRACE
	#define BASE_START_CHAR              '.'
	#define BASE_END_CHAR                '~'
#else
	#define BASE_START_CHAR              '0'
	#define BASE_END_CHAR                '9'
#endif /* PRFA_COMPACT_TRACE */

#define PRFA_MODE_PROFILER				  0
#define PRFA_MODE_DEBUGGER                1
#define PRFA_MODE_TRACER                  2

#define MIN_BUFFER_FLUSH				  200
#define MAX_BUFFER_FLUSH				  1000

#define MESSAGE_SUSPEND					  0xFE
#define MESSAGE_RESUME                    0xFD

#define DUMP_INTERVAL					  500
#define DUMP_RETRY_INTERVAL				  100

#define DUMP_THREAD_STACK_SIZE			  8000
#define DUMP_THREAD_QUEUE_SIZE			  100
#define DUMP_THREAD_MSG_SIZE			  4

#define CHARS_PER_LINE					  75
#define DECIMAL_BASE					  10
#define COMPACT_BASE					  81

/******************************************************************************\
  Global structures
\******************************************************************************/

typedef struct TRACE_ENTRY_ 
{
    int func_id;
    unsigned long seconds;
    unsigned long nanoseconds;
    unsigned int timestamp;
    unsigned int thread_id;
} TRACE_ENTRY;

typedef struct FUNC_DATA_
{
    int id;
    double net;
    double gross;
    int son_cnt;
    int biggest_son_id;
    double biggest_son_gross;
}    FUNC_DATA;

/******************************************************************************\
  Forward declarations
\******************************************************************************/
#ifdef USB
	static FILE *fp=NULL;
#endif
static void calc_runtime(FUNC_DATA *results, int line_cnt,FUNC_DATA *retval);

static void check_prfa_control_codes(PRFA_HANDLER_PARAMS);

static void periodical_buffer_flush(PRFA_TIMER_PARAMS);

static void flush_tracer_buffer(void);

static void prfa_reset(void);

static void set_trace_length(int trace_length);

static void register_handler(int otv_class, void *handler);

static unsigned char start_timer(void *timer_handler, unsigned int interval);

static void test_profiler_performance(void);

static void init_components(void);

static void create_dump_thread(void);

/******************************************************************************\
  Linux
\******************************************************************************/
#ifdef PRFA_LINUX
	extern int OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs);
#endif

/******************************************************************************\
 GLUE
\******************************************************************************/
#ifndef PRFA_GLUE
	static void profiler_set(unsigned int buffer, int length);
#endif
/******************************************************************************\
  TRACER
\******************************************************************************/
#ifdef PRFA_TRACER
	extern int uns_check_overload(void);
#endif

/******************************************************************************\
  NATIVE
\******************************************************************************/
#ifdef PRFA_NATIVE
	static void dump_trace(void);
	static void set_buffer_length(int buf_length);
	static void analyze_trace(int line_cnt);
	static char const* convert_signed(int dec);
	static char const* convert_unsigned(int unsigned dec);
	static void func_quick_sort(FUNC_DATA *data, int array_size);
	static void func_q_sort(FUNC_DATA *data, int left, int right);
	static PRFA_THREAD_RETVAL dump_thread_loop(PRFA_THREAD_PARAMS);
	extern unsigned int DBPORT_CurrentTaskID(void);
#endif
/******************************************************************************\
  WINDOWS
\******************************************************************************/
#ifdef PRFA_WINDOWS
	static void win_print(const char *str,...);
	static unsigned int win_get_time(void);
	static unsigned int win_ticks_per_sec(void);
#endif

/******************************************************************************\
  Macros
\******************************************************************************/

#ifdef PRFA_OCODE
	#define PRFADBG(str,args...)\
	{\
		PRFA_PRINT(("PRFA: "str, ## args));\
	}
#else 
	#define PRFADBG PRFA_PRINT(("PRFA: "));
#endif

/******************************************************************************\
  Global variables
\******************************************************************************/
static int m_critical_margin, m_lower_margin, m_upper_margin;
static int m_prfa_code = PRFA_ACTIVATE_CODE, m_prfa_enabled = PRFA_ACTIVE;
static int m_prfa_mode = PRFA_ERROR, m_data_cnt, m_dump_timer, m_thread_priority;
static int m_trace_index, m_func_cnt, m_trace_size, m_index;
static int m_trace_buffer_length = PRFA_TRACE_LENGTH, m_prfa_init;
static int m_prfa_overload, m_base = DECIMAL_BASE;
static double m_threshold, m_ticks_per_sec, m_overhead;
static char m_tracer_dummy, *m_tracer_max = &m_tracer_dummy;
static char *m_tracer_start = &m_tracer_dummy, *m_tracer_base = &m_tracer_dummy;
static char *m_tracer_next = &m_tracer_dummy;
static TRACE_ENTRY *m_buf;
static unsigned char m_prfa_timer_id;

/******************************************************************************\
  NATIVE
\******************************************************************************/
#ifdef PRFA_NATIVE
	static int m_dump_thread, m_dump_trace, m_lost_entries, m_buf_length;
	static unsigned int m_dump_time, m_trace_begin;
	static TRACE_ENTRY m_dummy, *m_prof_start = &m_dummy;
	static TRACE_ENTRY *m_prof_max = &m_dummy, *m_prof_next = &m_dummy;
#else
	static int m_th_change_rate = 1;
	static int m_th_up_code = PRFA_KEY_UP, m_th_down_code = PRFA_KEY_DOWN;
#endif

/******************************************************************************\
  TRACER
\******************************************************************************/
#ifdef PRFA_TRACER
	static int m_suspended;
	extern int m_rip_connected, m_rip_write_ok;
	extern int m_uns_received_code, m_uns_received_flag;
#endif
/******************************************************************************\
  WINDOWS
\******************************************************************************/
#ifdef PRFA_WINDOWS
	CRITICAL_SECTION m_critical_section;
	FILE *m_file;
#endif

/******************************************************************************\
  Implementation
\******************************************************************************/

/*============================================================================*\

  Description: Initialize data structures for the PRFA system.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void PRFA_Init(void)
{
	//CQ 984890 : 
	//CQ 984904 : 
	//@author: Vasanthi
	//@description: Set m_prfa_init variable=true 
		if(m_prfa_init)
		{
			return;
		}
	
		PRFA_PRINT(("PRFA: System initializing...\n"));
		m_prfa_init = PRFA_TRUE;
	#if defined (SERIAL)|| defined (USB) || defined (SOCKET)

		/******************************************************************************\
			COMPACT TRACE
		\******************************************************************************/
		#ifdef PRFA_COMPACT_TRACE
			m_base = COMPACT_BASE;
		#endif

	//CQ 984954  : Set the initialization varaibles for Buffer and Thread Priority
	#else
		/******************************************************************************\
			PLATFORM WINDOWS
		\******************************************************************************/
		#ifdef PRFA_WINDOWS
			m_file = fopen(WINDOWS_OUT_FILE,"w");
			InitializeCriticalSection(&m_critical_section);
		#endif

		/******************************************************************************\
			MODE
		\******************************************************************************/
		#ifdef PRFA_DEBUGGER
			m_prfa_mode = PRFA_MODE_DEBUGGER;
		#elif defined (PRFA_TRACER)
			m_prfa_mode = PRFA_MODE_TRACER;
		#else
			m_prfa_mode = PRFA_MODE_PROFILER;
		#endif /* PRFA_DEBUGGER */

		/******************************************************************************\
			THRESHOLD
		\******************************************************************************/
		#ifdef PRFA_ANALYZE_THRESHOLD
			m_threshold = PRFA_ANALYZE_THRESHOLD;
				#ifdef PRFA_ANALYZE_CHANGE_RATE
					m_th_change_rate = PRFA_ANALYZE_CHANGE_RATE;
				#endif /* PRFA_ANALYZE_CHANGE_RATE */
		#else
			m_threshold = 0;
		#endif /* PRFA_ANALYZE_THERSHOLD */

		/******************************************************************************\
			THREAD_PRIORITY
		\******************************************************************************/
		#ifdef  PRFA_THREAD_PRIORITY
			m_thread_priority = PRFA_THREAD_PRIORITY;
		#endif /* PRFA_THREAD_PRIORITY */

		/******************************************************************************\
			BUFFER
		\******************************************************************************/
		#ifdef PRFA_DUMP_WHEN_FULL
			m_thread_priority = -1;
		#endif /* PRFA_DUMP_WHEN_FULL */

		/******************************************************************************\
			COMPACT TRACE
		\******************************************************************************/
		#ifdef PRFA_COMPACT_TRACE
			m_base = COMPACT_BASE;
		#endif

		m_lower_margin = (int)(0.1 * PRFA_TRACE_LENGTH);
		m_upper_margin = (int)(0.4 * PRFA_TRACE_LENGTH);
		m_critical_margin = (int)(0.05 * PRFA_TRACE_LENGTH);
		if(m_prfa_mode == PRFA_MODE_TRACER)
		{
			m_prfa_code = PRFA_KEY_NONE;
			m_prfa_enabled = PRFA_TRUE;
		}
		else
		{
			register_handler(PRFA_CLASS_KEY,(void*)&check_prfa_control_codes);
		}

		if(m_trace_buffer_length <= 0)
		{
			return;
		}

		set_trace_length(m_trace_buffer_length);

		init_components();

		if(m_prfa_enabled)
		{
			m_prfa_enabled = PRFA_FALSE;

			PRFA_Start();
		}
	#endif 
}

static void dump_start()
{
	int int_value;	
	int_value = (int)m_overhead;
	//CQ 984904
	//@author:Vasanthi
	//@description: write the profiler header to USB
	#ifdef USB
		fputs("PRFA-LOG   Tick/sec  Overhead  Base   PRFA-LOG\n",fp);
		fputs("PRFA-LOG ---------------------------- PRFA-LOG\n",fp);
		fprintf(fp,"PRFA-LOG # %-7d   %d.%03d     %d     PRFA-LOG",100,int_value,(int)((m_overhead-int_value)*1000.0),m_base);
		fputs("\n",fp);
	//CQ 984890 : 
	//CQ 984904 : 
	//@author: Vasanthi
	//@description: write the profiler header Serial/socket use the below way
	#else
		PRFA_PRINT(("PRFA-LOG   Tick/sec  Overhead  Base   PRFA-LOG\n"));
		PRFA_PRINT(("PRFA-LOG ---------------------------- PRFA-LOG\n"));
		PRFA_PRINT(("PRFA-LOG # %-7d   %d.%03d     %d     PRFA-LOG",100,int_value,(int)((m_overhead-int_value)*1000.0),m_base));
		PRFA_PRINT(("\n"));
	#endif
}

/*============================================================================*\

  Description: Start tracing the profiled code.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void PRFA_Start(void)
{
	//CQ 984904 :
	//CQ 984909:
	//CQ 984890:
	//@author: Vasanthi
	//@description: Start the profiler 
	#if defined (SERIAL) || defined (USB)
			// for USB mode
			#ifdef USB
	
					if ((fp = fopen("Profilerlog", "a+")) == NULL)
					{
						fprintf(stdout,"Can't open \"Profilerlog\" file.\n");
						exit(1);
					}

					fputs("System initializing...\n",fp);

					printf("PRFA: Profiling is enabled\n");
					fputs("PRFA: Profiling is enabled\n",fp);
			 //for serial
			#else
					if(!m_prfa_init)
					{
							PRFA_PRINT(("PRFA: PRFA_Init was not called\n"));
							return;
					}
					PRFA_PRINT(("PRFA: Profiling is enabled\n"));
			#endif
			
			dump_start();
			m_prfa_enabled = PRFA_TRUE;			
	//CQ 984904 
	// @description: Create a socket with the particular inet_addr and PORT
	#elif defined (SOCKET)
				
				int tcp_no_delay_option_value = 1;
				struct sockaddr_in server_addr;  
				server_addr.sin_family = AF_INET;         
				server_addr.sin_port = htons(PORT);     
				server_addr.sin_addr.s_addr = inet_addr(INETAddress); 
				sockfd = socket(AF_INET, SOCK_STREAM, 0);
				if (sockfd  < 0)
				{
					  printf(("Socket creation failed"));
				}
				else
				{
					  setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, (const char *)&tcp_no_delay_option_value, sizeof(int));
					  printf(("Socket Creation Successful"));
				}
				if(connect(sockfd, (struct sockaddr *)&server_addr,sizeof(struct sockaddr)) < 0)
				{
					  printf(("Socket connection failed"));
				}
				else
				{
					  printf(("Socket Connection Successful"));
				}
				dump_start();
				m_prfa_enabled = PRFA_TRUE;		
				printf("PRFA: System initializing...\n");
				printf("PRFA: Profiling is enabled\n");
				PRFA_PRINT(("PRFA: Profiling is enabled\n"));
	//CQ 984954: 
	//@description: for buffer and Thread priority profiler stop is done in the below way.
	#else
		if(!m_prfa_init)
		{
				PRFA_PRINT(("PRFA: PRFA_Init was not called\n"));
				return;
		}
		
		if(m_prfa_enabled)
		{
			return;
		}

		m_prfa_enabled = PRFA_TRUE;
		prfa_reset();

		switch(m_prfa_mode)
		{
			/******************************************************************************\
				MODE - TRACER
			\******************************************************************************/
			case PRFA_MODE_TRACER:
				PRFA_PRINT(("Tracer is enabled\n"));
				if(!m_dump_timer)
				{
						m_prfa_timer_id = start_timer((void*)periodical_buffer_flush,DUMP_INTERVAL);
				}
			break;
			/******************************************************************************\
				MODE-DEBUGGER
			\******************************************************************************/
			case PRFA_MODE_DEBUGGER:
				m_index = 0;
				PRFA_PRINT(("Debugger is enabled\n"));
				PRFA_PRINT(("PRFA-LOG #   1  1  %d   PRFA-LOG\n",m_base));
			break;
			/******************************************************************************\
			   MODE -PROFILER
			\******************************************************************************/
			case PRFA_MODE_PROFILER:
				if(m_buf == 0)
				{
					PRFA_PRINT(("PRFA: Trace length not set, profiling is disabled\n"));
					return;
				}
				PRFA_PRINT(("PRFA: Profiling is enabled\n"));
				PRFA_MEMSET(m_buf,'\0',m_trace_size);
				PRFA_PROFILER_SET((int)m_buf,m_trace_size);

				#ifdef PRFA_VERTICAL_PROFILING
					XUTIL_SetProfilerState(PRFA_TRUE);
				#endif
		
		}
	#endif
}


/*============================================================================*\

  Description: Stop tracing the profiled code.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void PRFA_Stop(void)
{
	//CQ 984904 :
	//CQ 984909:
	//CQ 984890:
	//@author: Vasanthi
	//@description: set m_prfa_enabled=false and set back the array size to zero.
	#if defined (SERIAL) || defined (USB)
		#ifdef USB
			if(!m_prfa_init)
			{
					printf("PRFA: PRFA_Init was not called\n");
					fputs("PRFA: PRFA_Init was not called\n",fp);
					return;	
			}
			fputs("PRFA: Profiling is disabled\n",fp);
			if (fclose(fp) != 0)
		        fprintf(stderr,"Error closing file\n");
			fflush(fp);
			printf("PRFA: Profiling is disabled\n");

		#else
					if(!m_prfa_init)
					{
							PRFA_PRINT(("PRFA: PRFA_Init was not called\n"));
							return;
					}
				PRFA_PRINT(("PRFA: Profiling is disabled\n"));
		#endif
		m_prfa_enabled = PRFA_FALSE;
		linenum=1;
		memset(&array, 0, 30000);
	//CQ 984904 
	//@description: close the socket connection 
	#elif defined (SOCKET)
		 printf("PRFA: Profiling is disabled\n");
		 PRFA_PRINT(("PRFA: Profiling is disabled\n"));
		 close(sockfd);
		 m_prfa_enabled = PRFA_FALSE;
		 linenum=1;
		 memset(&array, 0, 30000);
	//CQ 984954: for thread and  buffer mode
	#else

		 if(!m_prfa_init)
		 {
			m_prfa_enabled = PRFA_FALSE;
			linenum=1;
			memset(&array, 0, 30000);
			PRFA_PRINT(("PRFA: PRFA_Init was not called\n"));
			return;
		 }
		
		if(!m_prfa_enabled)
		{
			return;
		}
		m_prfa_enabled = PRFA_FALSE;
		switch(m_prfa_mode)
		{
		/******************************************************************************\
				MODE - TRACER
		\******************************************************************************/
		case PRFA_MODE_TRACER:

			if(m_tracer_next != m_tracer_base)
			{
				flush_tracer_buffer();
			}

			PRFA_PRINT(("PRFA: Tracer is disabled\n"));
			break;
		/******************************************************************************\
				MODE-DEBUGGER
		\******************************************************************************/
		case PRFA_MODE_DEBUGGER:

			PRFA_PRINT(("PRFA: Debugger is disabled\n"));
			break;
		/******************************************************************************\
			   MODE -PROFILER
		\******************************************************************************/
		case PRFA_MODE_PROFILER:
			PRFA_PROFILER_SET((int)m_buf,0);
				PRFA_PRINT(("PRFA: Profiling is disabled\n"));
				#ifdef PRFA_VERTICAL_PROFILING
					XUTIL_SetProfilerState(PRFA_FALSE);
				#endif
		}
	#endif
}

/*============================================================================*\

  Description: Dump debug information to serial port.
  Returns    : void
  Paremeters : func_id - the id of the debugged function
\*============================================================================*/
void Debugger_log(int func_id)
{
    if(!m_prfa_init)
    {
        PRFA_PRINT(("PRFA: PRFA_Init was not called\n"));
        return;
    }
    
    if(!m_prfa_enabled)
    {
        return;
    }
    PRFA_PRINT(("\n!#!%d!%u %d 0!#!",++m_index,PRFA_GET_THREAD_ID,func_id));
}

/*============================================================================*\

  Description: Send function data to server.
  Returns    : void
  Paremeters : func_id - the id of the debugged function
\*============================================================================*/
void Send_log(int func_id)
{
    if(!m_prfa_init)
    {
        PRFA_PRINT(("PRFA: PRFA_Init was not called\n"));
        return;
    }
    /******************************************************************************\
			MODE - TRACER
	\******************************************************************************/
	#ifdef PRFA_TRACER
		int buffer_length;
		if(func_id < 0 || !m_rip_connected || !m_prfa_enabled)
		{
			return;
		}
		#ifdef NEVER_DEFINED
			PRFA_PRINT(("PRFA: Start=0, Max=%d, Send base=%d, Next=%d\n",
				m_tracer_max-m_tracer_start,
				m_tracer_base-m_tracer_start,
				m_tracer_next-m_tracer_start));
		#endif

			if(m_tracer_next >= m_tracer_base)
			{
				buffer_length = m_tracer_next - m_tracer_base;
			}
			else
			{
				buffer_length = m_trace_buffer_length - (m_tracer_base - m_tracer_next);
			}

			if(buffer_length > (m_trace_buffer_length - m_critical_margin))
			{
				PRFA_PRINT(("PRFA: Warning: Critical overload, aborting\n"));

				return;
			}

			if(buffer_length > MAX_BUFFER_FLUSH && m_rip_write_ok)
			{
				flush_tracer_buffer();
			}

			if(buffer_length > (m_trace_buffer_length - m_upper_margin))
			{
				m_prfa_overload = PRFA_TRUE;
			}

			if(buffer_length < m_lower_margin)
			{
				m_prfa_overload = PRFA_FALSE;
			}

			if(m_uns_received_flag)
			{
				m_uns_received_flag = PRFA_FALSE;
				*m_tracer_next = (char)0xFF;
				if(++m_tracer_next > m_tracer_max)
				{
					m_tracer_next = m_tracer_start;
				}
				*m_tracer_next = (char)0xFF;
				if(++m_tracer_next > m_tracer_max)
				{
					m_tracer_next = m_tracer_start;
				}
				*m_tracer_next = (char)(m_uns_received_code >> 8);
				if(++m_tracer_next > m_tracer_max)
				{
					m_tracer_next = m_tracer_start;
				}

				*m_tracer_next = (char)(m_uns_received_code & 0x00FF);
				if(++m_tracer_next > m_tracer_max)
				{
					m_tracer_next = m_tracer_start;
				}

			}

			*m_tracer_next = (char)(func_id >> 8);
			if(++m_tracer_next > m_tracer_max)
			{
				m_tracer_next = m_tracer_start;
			}

			*m_tracer_next = (char)(func_id & 0x00FF);
			if(++m_tracer_next > m_tracer_max)
			{
				m_tracer_next = m_tracer_start;
			}

	#endif /*PRFA_TRACER*/
}

/*============================================================================*\

  Description: Set length for profiler trace
  Returns    : void
  Paremeters : trace_length - requested length for profiler trace
\*============================================================================*/
static void set_trace_length(int trace_length)
{
    int trace_size, length = trace_length;

    switch(m_prfa_mode)
    {
		/******************************************************************************\
			MODE - DEBUGGER
		\******************************************************************************/
		case PRFA_MODE_DEBUGGER:
	        break;
		/******************************************************************************\
			MODE - TRACER
		\******************************************************************************/
		case PRFA_MODE_TRACER:

			if((trace_size = sizeof(char)*(trace_length)) == m_trace_size)
			{
				return;
			}

			m_trace_buffer_length = trace_length;
			if(m_tracer_start && m_tracer_start != &m_tracer_dummy)
			{
				PRFA_FREE(m_tracer_start);
			}

			m_tracer_start = (char*)PRFA_MALLOC(trace_length*sizeof(char));
			if(!m_tracer_start)
			{
				m_tracer_start = &m_tracer_dummy;
				PRFA_PRINT(("PRFA: Insufficient memory for trace buffer\n"));
				return;
			}

			PRFA_MEMSET(m_tracer_start,'\0',m_trace_buffer_length*sizeof(char));
			PRFA_PRINT(("PRFA: Trace length set to %d entries\n",length));
			m_tracer_max = m_tracer_start + m_trace_buffer_length - sizeof(char);
			m_tracer_next = m_tracer_start;
			m_tracer_base = m_tracer_start;

		break;
		/******************************************************************************\
			MODE - PROFILER
		\******************************************************************************/
		case PRFA_MODE_PROFILER:

			if((trace_size = sizeof(TRACE_ENTRY)*(++trace_length)) == m_trace_size)
			{
				return;
			}
			m_trace_buffer_length = trace_length;
			if(m_buf != 0)
			{
				PRFA_FREE(m_buf);
			}
			m_buf = (TRACE_ENTRY*)
				PRFA_MALLOC(m_trace_buffer_length * sizeof(TRACE_ENTRY));

			if(!m_buf)
			{
				PRFA_PRINT(("PRFA: Insufficient memory for profiler trace\n"));
				return;
			}

			PRFA_MEMSET(m_buf,'\0',m_trace_buffer_length * sizeof(TRACE_ENTRY));
			PRFA_PRINT(("PRFA: Trace length set to %d entries\n",length));
			m_trace_size = trace_size;
			test_profiler_performance();
    }
}

/*============================================================================*\

  Description: Flush the function id buffer periodically.

  Returns    : void

  Paremeters : PRFA timer parameters
\*============================================================================*/
static void periodical_buffer_flush(PRFA_TIMER_PARAMS)
{
	/******************************************************************************\
			MODE - TRACER
	\******************************************************************************/
	#ifdef PRFA_TRACER

		int uns_overload, interval = DUMP_INTERVAL;
		m_dump_timer = PRFA_FALSE;
		if(!m_prfa_enabled)
		{
			return;
		}

		if(!m_rip_connected)
		{
			m_prfa_timer_id = start_timer(periodical_buffer_flush,interval);

			return;
		}

		uns_overload = uns_check_overload();

		if((m_prfa_overload || uns_overload) && !m_suspended)
		{
			m_suspended = PRFA_TRUE;
			*m_tracer_next = (char)0xFF;
			if(++m_tracer_next > m_tracer_max)
			{
				m_tracer_next = m_tracer_start;
			}

			*m_tracer_next = (char)MESSAGE_SUSPEND;
			if(++m_tracer_next > m_tracer_max)
			{
				m_tracer_next = m_tracer_start;
			}

			PRFA_PRINT(("PRFA: Warning: Keystrokes reception suspended\n"));
		}

		if((!m_prfa_overload && !uns_overload) && m_suspended)
		{
			m_suspended = PRFA_FALSE;

			*m_tracer_next = (char)0xFF;

			if(++m_tracer_next > m_tracer_max)
			{
				m_tracer_next = m_tracer_start;
			}

			*m_tracer_next = (char)MESSAGE_RESUME;

			if(++m_tracer_next > m_tracer_max)
			{
				m_tracer_next = m_tracer_start;
			}

			PRFA_PRINT(("PRFA: Warning: Keystrokes reception resumed\n"));
		}

		if((m_tracer_next >= m_tracer_base) && 
			(m_tracer_next - m_tracer_base < MIN_BUFFER_FLUSH))
		{
			m_prfa_timer_id = start_timer(periodical_buffer_flush,interval);

			return;
		}

		if(m_rip_write_ok)
		{
			flush_tracer_buffer();
		}
		else
		{
			interval = DUMP_RETRY_INTERVAL;
		}

		m_dump_timer = PRFA_TRUE;
		m_prfa_timer_id = start_timer(periodical_buffer_flush,interval);

	#endif
}

/*============================================================================*\

  Description: Flush the function id buffer.

  Returns    : void

  Paremeters : void
\*============================================================================*/
static void flush_tracer_buffer(void)
{
	/******************************************************************************\
			MODE - TRACER
	\******************************************************************************/
	#ifdef PRFA_TRACER

		int length;
		if(m_tracer_next > m_tracer_base)
		{
			length = m_tracer_next - m_tracer_base;
		}
		else
		{
			length = m_tracer_max - m_tracer_base + 1;
		}

		if(length > MAX_BUFFER_FLUSH)
		{
			length = MAX_BUFFER_FLUSH;
		}

		RIP_Send(length,m_tracer_base);
		m_tracer_base += length;
		if(m_tracer_base > m_tracer_max)
		{
			m_tracer_base = m_tracer_start;
		}
	#endif
}

/*============================================================================*\

  Description: Check for control messages and execute control tasks.
  Returns    : void
  Paremeters : oTV message, private data

\*============================================================================*/
static void check_prfa_control_codes(PRFA_HANDLER_PARAMS)
{
#ifdef PRFA_OCODE

    int code = msg->INFO_KEY, type = O_msg_type(msg);

    if(!m_prfa_init)
    {
        return;
    }
    
    if(msg->INFO_DEVICE != KB_FRONT_PANEL)
    {
        return;
    }

    if(type != MSG_TYPE_KEY_DOWN)
    {
        return;
    }

    if(m_threshold == 0 || m_prfa_enabled)
    {
        if(code != m_prfa_code)
        {
            return;
        }
    }
    else
    {
        if(code != m_prfa_code
            && code != m_th_up_code
            && code != m_th_down_code)
        {
            return;
        }
    }

    O_ui_msg_used(msg);

    if(code == m_prfa_code)
    {
        if(m_prfa_enabled)
        {
            PRFA_Stop();
        }
        else
        {
            PRFA_Start();
        }

        return;
    }

    if(code == m_th_up_code)
    {
        m_threshold += m_th_change_rate;

        PRFADBG(("Deviation threshold = %.3f\n",m_threshold));

        return;
    }

    if(code == m_th_down_code)
    {
        m_threshold -= m_th_change_rate;

        if(m_threshold < 0)
        {
            m_threshold = 0;
        }
    
        PRFADBG(("Deviation threshold = %.3f\n",m_threshold));
    }
#endif
}

/*============================================================================*\
  
  Description: Reset all PRFA globals.

  Returns    : void

  Paremeters : void
\*============================================================================*/
static void prfa_reset(void)
{
    m_trace_index = 0;
    m_func_cnt = 0;
    m_data_cnt = 0;
    m_dump_timer = PRFA_FALSE;
    m_tracer_base = m_tracer_start;
    m_tracer_next = m_tracer_start;

    if(m_prfa_overload)
    {
        PRFA_PRINT(("PRFA: Warning: Keystrokes resumed upon recovery\n"));
        m_prfa_overload = PRFA_FALSE;
    }
}

/*============================================================================*\

  Description: Calculates function's net runtime.
  Returns    : void
  Paremeters : results - data array for costly functions
               line_cnt - number of rows in profiled trace
               retval - returned data for current function
\*============================================================================*/
static void calc_runtime(FUNC_DATA *results, int line_cnt, FUNC_DATA *retval)
{
    int entry = m_trace_index;
    double tare = 0;
    FUNC_DATA son_data;

    PRFA_MEMSET(retval,'\0',sizeof(FUNC_DATA));

    retval->id = m_buf[entry].func_id;

    while(++m_trace_index < line_cnt &&
        m_buf[entry].func_id + m_buf[m_trace_index].func_id != 0)
    {
        if(m_buf[m_trace_index].func_id > 0)
        {
            calc_runtime(results,line_cnt,&son_data);
            tare += son_data.gross;
            retval->son_cnt += (son_data.son_cnt + 1);
            if(son_data.gross > retval->biggest_son_gross)
            {
                retval->biggest_son_gross = son_data.gross;
                retval->biggest_son_id = son_data.id;
            }
        }
    }

    if(m_trace_index >= line_cnt)
    {
        return;
    }

    retval->gross = (int)(m_buf[m_trace_index].timestamp - m_buf[entry].timestamp);
    retval->gross -= (int)((2*retval->son_cnt+1)*m_overhead);
    retval->net = retval->gross - tare;
    if(retval->gross < 0)
    {
        retval->gross = 0;
    }

    if(retval->net < 0)
    {
        retval->net = 0;
    }

    if((retval->gross / (m_ticks_per_sec/1000.0)) > m_threshold)
    {
        PRFA_MEMCPY(&results[m_func_cnt],retval,sizeof(FUNC_DATA));
        m_func_cnt++;
    }
}

/*============================================================================*\

  Description: Register handler to oTV events of UIMS class.
  Returns    : void
  Paremeters : Handler function.

\*============================================================================*/
static void register_handler(int otv_class, void *handler)
{
#ifdef PRFA_GENESIS
    MP_HANDLE button_listener;
    MP_LISTENER_DATA  listener_data;

    listener_data.ComponentId = NON_COMPONENT_BASED_MSG;
    listener_data.ClassType = otv_class;
    listener_data.HandlerProc = handler;
    listener_data.pPrivateData = NULL;
    listener_data.Priority = MP_REGULAR_PRIORITY;

    button_listener = MP_Register(&listener_data);
#endif
#if ((defined PRFA_REGULAR_EPG) && !(defined IEPG_POPUP_BUILD))
    MD_DATA md_key_data;
    MD_HANDLE md_key_handle;

    md_key_data.ClassType = otv_class;
    md_key_data.HandlerType = MD_REGULAR_HANDLER;
    md_key_data.HandlerProc = (MD_HANDLER_PROC) handler;
    md_key_data.pPrivateData = NULL;

    md_key_handle = MD_Register(&md_key_data);

    assert(md_key_handle != MD_HANDLE_ERROR);
#endif
#ifdef PRFA_IENGINE
    register_handler_for_message_class(otv_class,handler);
#endif
}

/*============================================================================*\

  Description: Start a timer with a handler function
  Returns    : void
  Paremeters : Handler function, timer interval (in msec).

\*============================================================================*/
static unsigned char start_timer(void *timer_handler, unsigned int interval)
{
#ifdef PRFA_GENESIS
    TMR_Run(TMR_RUN_ONCE,interval,timer_handler,NULL,TMR_NO_TAG);
    return PRFA_SUCCESS;
#endif
#ifdef PRFA_SKY
    TIMER_create(PRFA_TIMER_ID,interval,FALSE,NULL,timer_handler);
    return PRFA_SUCCESS;
#endif
#ifdef PRFA_IENGINE
    return setTimeout(((TimerCallback)timer_handler),interval,"prfa",this_page);
#endif
    return 0;
}

/*============================================================================*\

  Description: Initialize the trace dump thread, init globals in glue module.
  Returns    : void
  Paremeters : void

\*============================================================================*/
static void init_components(void)
{
    if(m_thread_priority > 0)
    {
        create_dump_thread();
    }

	#ifdef PRFA_GLUE
		O_ndsProfilerInit((int)(m_overhead*1000),m_base,m_thread_priority);
	#endif
}

/******************************************************************************\
		OPENTV - GLUE
\******************************************************************************/
#ifndef PRFA_GLUE

	/*============================================================================*\

	  Description: Reset the trace buffer
	  Returns    : void
	  Paremeters : trace buffer, trace buffer length.
	\*============================================================================*/
	static void profiler_set(unsigned int buf, int buf_length)
	{
		#ifdef PRFA_NATIVE

			m_buf = (TRACE_ENTRY*)buf;
			if(buf_length == 0)
			{
				m_buf_length = 0;
				if(m_dump_thread == 1)
				{
					m_dump_trace = 1;
				}
				else
				{
					dump_trace();
				}
			}
			else
			{
				set_buffer_length(buf_length);
			}
			m_index = 1;
			m_lost_entries = 0;
			m_dump_time = 0;
		#endif
	}

#endif

/******************************************************************************\
			PLATFORM - WINDOWS
\******************************************************************************/

#ifdef PRFA_WINDOWS

	/*============================================================================*\

	  Description: Write given string to file (Windows)
	  Returns    : void
	  Paremeters : str - string to be written

	\*============================================================================*/
	static void win_print(const char *str,...)
	{
		va_list vl;

		if(!m_file)
		{
			return;
		}

		va_start(vl,str);

		vfprintf(m_file,str,vl);
		
		va_end(vl);

		fflush(m_file);
	}

	/*============================================================================*\

	  Description: Get current tick (Windows)
	  Returns    : current tick
	  Paremeters : void

	\*============================================================================*/
	static unsigned int win_get_time(void)
	{
		LARGE_INTEGER current_tick;

		QueryPerformanceCounter(&current_tick);

		return (unsigned int)current_tick.QuadPart;
	}

	/*============================================================================*\

	  Description: Get ticks per sec (Windows)
	  Returns    : ticks per sec
	  Paremeters : void

	\*============================================================================*/
	static unsigned int win_ticks_per_sec(void)
	{
		LARGE_INTEGER ticks_per_sec;

		QueryPerformanceFrequency(&ticks_per_sec);

		return (unsigned int)ticks_per_sec.QuadPart;
	}

#endif /*PRFA_WINDOWS*/

/******************************************************************************\
			PLATFORM - NATIVE (LINUX)
\******************************************************************************/
#ifdef PRFA_NATIVE

	/*============================================================================*\

	  Description: Log function's entry / exit to the trace buffer.
				   If buffer is full, count lost entries or dump trace.
	  Returns    : void
	  Paremeters : function's ID
	\*============================================================================*/
	void Profiler_log(int func_id)
	{
		//CQ 984909
		//@author:Vasanthi
		//@description: Using Serial write the logs 
		#if defined (SERIAL) || defined (USB) || defined(SOCKET)
			if(m_prfa_enabled == PRFA_TRUE)
			{
						ULONG sec = 0;
						ULONG nano_sec = 0;
						int res = OS_GetClockTime(&sec, &nano_sec);
					   //CQ 984909
					   //@description: if all the logs have to be written then directly print the logs
						if(LOGFREQUENCY==0)
						{
							   PRFA_ENTER_CRITICAL_SECTION;
							   //CQ 984904
							   //@descripiton: print the profiler log using the below way 
								#ifdef USB
								   fprintf(fp,"!#!%d!%d %d %d %d!#!\n",linenum++,(unsigned int)PRFA_GET_THREAD_ID,func_id,sec,nano_sec);
								#else
								//CQ 984909
								//@description: for socket/serial mode use the below mode to write logs
									 PRFA_PRINT(("!#!%d!%d %d %d %d!#!\n",linenum++,(unsigned int)PRFA_GET_THREAD_ID,func_id,sec,nano_sec));
								#endif
								PRFA_EXIT_CRITICAL_SECTION;
						}
						else
						PRFA_ENTER_CRITICAL_SECTION;
					   //CQ 984909
					   //@description: based on the frequency of logs print only those many logs
						{
						   int dup_func_id;
						   int val;
						   if(func_id<0)
						   {
								dup_func_id=(-1 * func_id)-1;
								val=array[dup_func_id];
								array[dup_func_id]= ++val;
							}
							else
							{
								val=array[func_id];
								array[func_id]= ++val;
							}
							//CQ 984909
							//@descripition: based on the number of logfrequency print only those many number of logs.
							if(val<=LOGFREQUENCY)
							{
								#ifdef USB
									fprintf(fp,"!#!%d!%d %d %d %d!#!\n",linenum++,(unsigned int)PRFA_GET_THREAD_ID,func_id,sec,nano_sec);
								#else
		  							PRFA_PRINT(("!#!%d!%d %d %d %d!#!\n",linenum++,(unsigned int)PRFA_GET_THREAD_ID,func_id,sec,nano_sec));
								#endif
							}
						}
						PRFA_EXIT_CRITICAL_SECTION;
			}
			//CQ 984954
			//@author:Vasanthi
			//@description: For Thread and Buffer mode of writing logs fill in the structure m_profnext
		#else
			if(m_prfa_enabled == PRFA_TRUE)
			{
				ULONG sec = 0;
				ULONG nano_sec = 0;
				int res = OS_GetClockTime(&sec, &nano_sec);
				if(m_prof_next < m_prof_max)
				{
					PRFA_ENTER_CRITICAL_SECTION;
						//m_prof_next->timestamp = (unsigned int)PRFA_GET_TICKS;
						m_prof_next->seconds = sec;
						m_prof_next->nanoseconds = nano_sec;
						m_prof_next->func_id = func_id;
						m_prof_next->thread_id = (unsigned int)PRFA_GET_THREAD_ID;
						m_prof_next++;
					PRFA_EXIT_CRITICAL_SECTION;
				}
				else if(m_prof_start != m_prof_max)
				{
					if(m_thread_priority == -1)
					{
						unsigned int begin_time = (unsigned int)PRFA_GET_TICKS;
						dump_trace();
						m_dump_time = (unsigned int)(PRFA_GET_TICKS - begin_time);
						PRFA_ENTER_CRITICAL_SECTION;
							//m_prof_next->timestamp = (unsigned int)PRFA_GET_TICKS;
							m_prof_next->seconds = sec;
							m_prof_next->nanoseconds = nano_sec;
							m_prof_next->func_id = func_id;
							m_prof_next->thread_id = (unsigned int)PRFA_GET_THREAD_ID;
							m_prof_next++;
						PRFA_EXIT_CRITICAL_SECTION;
					}
					else
					{
						m_lost_entries++;
					}
				}
			}
		#endif /*SERIAL_SPECIFIC*/
	}

/*============================================================================*\
  Description: Convert a signed integer from decimal base to requested base.
  Returns    : ptr to converted buffer
  Parameters : int to be converted
\*============================================================================*/
static char const* convert_signed(int dec) 
{
    /* Note that an unsigned int has at most 10 digits. Therefore 16 chars
     * are more than enough for the base-m_base string.
     */
    static char buf[16];
    int sign = (dec < 0) ? -1 : 1;
    
    /* Build the string backwards and then return a pointer to the first
     * character. */
    char* pBuf = buf + sizeof(buf) - 1;
    int div;
    dec *= sign; /* Make it positive if it is negative. */
    *pBuf-- = '\0';
    
    while (dec >= m_base) 
    {
        div = m_base * (dec / m_base);
        *pBuf-- = (char)(BASE_START_CHAR + (dec % div));
        dec /= m_base;
    }
    
    *pBuf = (char)(BASE_START_CHAR + dec);
    if (sign < 0) 
    {
        *--pBuf = '-';
    }
    return pBuf;
}

/*============================================================================*\
  
  Description: Convert an unsigned integer from decimal base to requested base.
  Returns    : ptr to converted buffer
  Paremeters : int to be converted
\*============================================================================*/
static char const* convert_unsigned(unsigned int dec) 
{
    /* Note that an unsigned int has at most 10 digits. Therefore 16 chars
     * are more than enough for the base-m_base string.
     */
    static char buf[16];
    /* Build the string backwards and then return a pointer to the first
     * character. */
    char* pBuf = buf + sizeof(buf) - 1;
    unsigned int div;
    *pBuf-- = '\0';
    while(dec >= ((unsigned int)m_base))
    {
        div = m_base * (dec / m_base);
        *pBuf-- = (char)(BASE_START_CHAR + (dec % div));
        dec /= m_base;
    }
    
    *pBuf = (char)(BASE_START_CHAR + dec);
    return pBuf;
}

/*============================================================================*\

  Description: Print the profiling data to the serial port.
  Returns    : void
  Paremeters : void
\*============================================================================*/
static void dump_trace(void)
{
    int int_value, index = 0, num_of_entries = m_prof_next - m_prof_start;
    int entryLength, lineLength, buf_length = m_buf_length;
    char secondsBuf[16],nanosecondsBuf[16];
    char funcIdBuf[16], timestampBuf[16], threadIdBuf[16];
    char lineNumBuf[16], lineBuf[80], entryBuf[48];
    double total_runtime;
    set_buffer_length(0);
    if(num_of_entries == 0)
    {
        PRFA_PRINT(("PRFA: No trace information\n"));
        return;
    }

    if(m_index == 1)
    {
        int_value = (int)m_overhead;
        PRFA_PRINT(("PRFA-LOG   Tick/sec  Overhead  Base   PRFA-LOG\n"));
        PRFA_PRINT(("PRFA-LOG ---------------------------- PRFA-LOG\n"));
        PRFA_PRINT(("PRFA-LOG # %-7d   %d.%03d     %d     PRFA-LOG",
            (int)(m_ticks_per_sec),int_value,
            (int)((m_overhead-int_value)*1000.0),m_base));

        m_trace_begin = m_prof_start[0].timestamp;
    }
    else if(m_dump_time != 0)
    {
        PRFA_PRINT(("PRFA-LOG * %d PRFA-LOG",m_dump_time));
    }

    PRFA_STRCPY(secondsBuf,convert_unsigned(m_prof_start[index].seconds));
    PRFA_STRCPY(nanosecondsBuf,convert_unsigned(m_prof_start[index].nanoseconds));
    PRFA_STRCPY(threadIdBuf,convert_unsigned(m_prof_start[index].thread_id));
    PRFA_STRCPY(funcIdBuf,convert_signed(m_prof_start[index].func_id));
    PRFA_STRCPY(timestampBuf,convert_unsigned(m_prof_start[index].timestamp));
    entryLength = PRFA_SPRINTF(entryBuf,"%s %s %s %s!",threadIdBuf,funcIdBuf,secondsBuf,nanosecondsBuf);


    while(index < num_of_entries)
    {
        PRFA_STRCPY(lineNumBuf,convert_signed(m_index++));
        lineLength = PRFA_SPRINTF(lineBuf,"\n!#!%s!",lineNumBuf);
        while(lineLength + entryLength < CHARS_PER_LINE && index < num_of_entries)
        {
            index++;
            PRFA_STRCPY(lineBuf+lineLength,entryBuf);
            lineLength += entryLength;
            PRFA_STRCPY(secondsBuf,convert_unsigned(m_prof_start[index].seconds));
            PRFA_STRCPY(nanosecondsBuf,convert_unsigned(m_prof_start[index].nanoseconds));
            PRFA_STRCPY(threadIdBuf,convert_unsigned(m_prof_start[index].thread_id));
            PRFA_STRCPY(funcIdBuf,convert_signed(m_prof_start[index].func_id));
            PRFA_STRCPY(timestampBuf,convert_unsigned(m_prof_start[index].timestamp));
            entryLength = PRFA_SPRINTF(entryBuf,"%s %s %s %s!",threadIdBuf,funcIdBuf,secondsBuf,nanosecondsBuf);
        }
        PRFA_STRCPY(lineBuf+lineLength,"#!");
        PRFA_PRINT((lineBuf));
        PRFA_DELAY(2);
    }
    
    PRFA_PRINT(("\nPRFA: End of trace dump.\n"));
    set_buffer_length(buf_length);
    if(m_threshold != 0)
    {
        analyze_trace(num_of_entries);
    }

    if(m_thread_priority == -1)
    {
        return;
    }

    total_runtime = (double)(m_buf[num_of_entries - 1].timestamp - m_trace_begin);
    int_value = (int)(total_runtime/m_ticks_per_sec);
    
    PRFADBG(("Gross profiling interval: %d minutes, %d.%03d seconds.\n",
    (int)(total_runtime/m_ticks_per_sec)/60,int_value%60,
    (int)((total_runtime/m_ticks_per_sec-int_value)*1000.0)));

    if(m_lost_entries > 0)
    {
        PRFA_PRINT(("\nPRFA :Warning: %d profiling entries were lost due to lack of trace memory\n",
            m_lost_entries));
    }
}

/*============================================================================*\

  Description: Reset buffer pointers and globals according to current 
               buffer length.
  Returns    : void
  Paremeters : void
\*============================================================================*/
static void set_buffer_length(int buf_length)
{
    m_buf_length = buf_length;
    m_prof_start = m_buf;
    m_prof_next = m_prof_start;
    if(m_prof_start && m_buf_length) 
    {
        m_prof_max = (TRACE_ENTRY*)(((char*)m_prof_start) +
            m_buf_length - (char*)sizeof(TRACE_ENTRY));
    }
    else
    {
        m_prof_max = m_prof_start;
    }
}

/*============================================================================*\

  Description: Print analized data to the serial port.
  Returns    : void
  Paremeters : number of trace lines.
\*============================================================================*/
static void analyze_trace(int line_cnt)
{
    int index;
    double tare, biggest_son_share, ticks_per_msec;
    FUNC_DATA *results, tmp;

    m_func_cnt = 0;
    m_trace_index = 0;

    results = (FUNC_DATA*)PRFA_MALLOC((line_cnt/2)*sizeof(FUNC_DATA));

    if(!results)
    {
        PRFA_PRINT(("PRFA: Insufficient memory for trace analysis\n"));
        return;
    }

    PRFA_MEMSET(results,'\0',(line_cnt/2)*sizeof(FUNC_DATA));

    while(m_trace_index < line_cnt)
    {
        if(m_buf[m_trace_index].func_id > 0)
        {
            calc_runtime(results,line_cnt,&tmp);
        }

        m_trace_index++;
    }

    if(!m_func_cnt)
    {
        PRFA_PRINT(("PRFA: No function exceeds current runtime threshold (%.1f msec.):\n",m_threshold));
        PRFA_FREE(results);
        return;
    }

    PRFA_PRINT(("PRFA: Costly functions (threshold=%.1f msec.):\n",m_threshold));

    func_quick_sort(results,m_func_cnt);

    PRFA_PRINT(("PRFA-PER ------------------------------------------  ------------------------ PRFA-PER\n"));
    PRFA_PRINT(("PRFA-PER Current function                            Biggest descendent       PRFA-PER\n"));
    PRFA_PRINT(("PRFA-PER ------------------------------------------  ------------------------ PRFA-PER\n"));
    PRFA_PRINT(("PRFA-PER ID    Gross     Net       Tare      Call#   ID    Gross     Share    PRFA-PER\n"));
    PRFA_PRINT(("PRFA-PER ------------------------------------------  ------------------------ PRFA-PER\n"));

    for (index=0;index<m_func_cnt;index++)
    {
        biggest_son_share = 0;
        tare = results[index].gross - results[index].net;
        if(tare)
        {
            biggest_son_share = (results[index].biggest_son_gross / tare)*100;
        }
        ticks_per_msec = m_ticks_per_sec/1000.0;
        PRFA_PRINT(("PRFA-PER %-5d %-9.3f %-9.3f %-9.3f %-5d   %-5d %-9.3f %-6.2f%%  PRFA-PER\n",
            results[index].id,
            results[index].gross / ticks_per_msec,
            results[index].net / ticks_per_msec,
            tare / ticks_per_msec,
            results[index].son_cnt,
            results[index].biggest_son_id,
            results[index].biggest_son_gross / ticks_per_msec,
            biggest_son_share));
    }

    PRFA_FREE(results);
}

/*============================================================================*\

  Description: Sort the given array
  Returns    : void
  Paremeters : data - data array
               array_size - size of data array.

\*============================================================================*/
static void func_quick_sort(FUNC_DATA *data, int array_size)
{
    func_q_sort(data, 0, array_size - 1);
}

/*============================================================================*\

  Description: Sort the given array
  Returns    : void
  Paremeters : data - data array
               left - left limit of the array
               right - right limit of the array

\*============================================================================*/
static void func_q_sort(FUNC_DATA *data, int left, int right)
{
    int l_hold, r_hold, pivot;
    FUNC_DATA tmp;
    l_hold = left;
    r_hold = right;
    pivot = (int)(data[left].gross);
    PRFA_MEMCPY(&tmp,&data[left],sizeof(FUNC_DATA));
    while(left < right)
    {
        while((data[right].gross <= pivot) && (left < right))
        {
            right--;
        }

        if(left != right)
        {
            PRFA_MEMCPY(&data[left],&data[right],sizeof(FUNC_DATA));
            left++;
        }

        while((data[left].gross >= pivot) && (left < right))
        {
            left++;
        }

        if(left != right)
        {
            PRFA_MEMCPY(&data[right],&data[left],sizeof(FUNC_DATA));
            right--;
        }
    }

    PRFA_MEMCPY(&data[left],&tmp,sizeof(FUNC_DATA));
    pivot = left;
    left = l_hold;
    right = r_hold;
    if(left < pivot)
    {
        func_q_sort(data,left,pivot-1);
    }

    if(right > pivot)
    {
        func_q_sort(data,pivot+1,right);
    }
}

/*============================================================================*\

  Description: The infinite loop of the "dump trace" thread.
  Returns    : void
  Paremeters : data passed to the thread.

\*============================================================================*/
static PRFA_THREAD_RETVAL dump_thread_loop(PRFA_THREAD_PARAMS)
{
    int dumping = 0;
    m_dump_thread = 1;
    PRFA_PRINT(("PRFA: Dump thread successfully initialized\n"));
    while(1)
    {
        if(m_dump_trace == 1 && dumping == 0)
        {
            dumping = 1;
            m_dump_trace = 0;
            dump_trace();
            dumping = 0;
        }
        PRFA_DELAY(100);
    }
}

#endif /*PRFA_NATIVE*/

/*============================================================================*\

  Description: Create the "dump trace" thread.
  Returns    : void
  Paremeters : void

\*============================================================================*/
static void create_dump_thread(void)
{
	/******************************************************************************\
		PLATFORM - XTV
	\******************************************************************************/
	#ifdef PRFA_XTV
		int result = 0;
		unsigned long handle = 0;
		result = X_NDS_OS_CreateProcess(
			"dump_trace",
			dump_thread_loop,
			m_thread_priority,
			DUMP_THREAD_STACK_SIZE,
			DUMP_THREAD_QUEUE_SIZE,
			DUMP_THREAD_MSG_SIZE,
			&handle);
	/******************************************************************************\
		PLATFORM - WINDOWS
	\******************************************************************************/
	#elif defined (PRFA_WINDOWS)
    
		HANDLE handle = CreateThread(
			NULL,
			DUMP_THREAD_STACK_SIZE,
			dump_thread_loop,
			NULL,
			0,
			NULL);
		/******************************************************************************\
		PLATFORM - OTHERS
	\******************************************************************************/
	#else
		int handle = 0;
	#endif

    if(handle == 0)
    {
        PRFA_PRINT(("PRFA: Dump thread initialization failed, consider thread priority change\n"));
    }
}

/*============================================================================*\

  Description: Measure and save the performance of the logging function.
  Returns    : void
  Paremeters : void
\*============================================================================*/
static void test_profiler_performance(void)
{
    unsigned int begin_time;

    int interval;

    m_ticks_per_sec = PRFA_GET_TICKS_PER_SEC;

    PRFA_PROFILER_SET((int)m_buf,m_trace_size);

    begin_time = (unsigned int)PRFA_GET_TICKS;

    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);
    PROFILER_LOG(1);

    interval = (unsigned int)(PRFA_GET_TICKS - begin_time);

    m_overhead = interval/100.0;

    PRFA_PROFILER_SET((int)m_buf,-1);
}

