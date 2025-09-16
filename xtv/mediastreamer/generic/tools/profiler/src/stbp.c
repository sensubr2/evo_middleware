/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

 ==============================================================================
  Module Name   : stbp.c
  Author		: Amatzia Tov
  Date			: 26/01/2005
  Version	    : 3.0
 ==============================================================================
  Implementation Details:

  This module adds profiling capabilities to interactive applications and EPGs.

\******************************************************************************/

/******************************************************************************\
  Definitions
\******************************************************************************/

#define STBP_MODE_PROFILER			0
#define STBP_MODE_DEBUGGER			1
#define STBP_MODE_TRACER			2

#define MIN_BUFFER_FLUSH			200
#define MAX_BUFFER_FLUSH			1000

#define	MESSAGE_SUSPEND				0xFE
#define MESSAGE_RESUME				0xFD

#define DUMP_INTERVAL				500
#define DUMP_RETRY_INTERVAL			100

/******************************************************************************\
  Included files
\******************************************************************************/

#include "tex.h"

#include "stbp.h"

#include "porting.h"

#ifdef TEX_GENESIS

#include "env.h"
#include "mp.ih"
#include <stdlib.h>

#endif

#ifdef TEX_IENGINE

#include "HtmlAPI.h"

#endif

#ifdef STBP_PSC_CONTROL

#include "xtv1_037.h"

#endif

#ifdef TEX_PSC

#include "PSC_common.h"

#endif

#ifdef TEX_SKY

#include "classes.h"
#include "md.h"

#endif

#ifdef STBP_TRACER

#include "rip.h"

#endif

/******************************************************************************\
  Global structures
\******************************************************************************/

typedef struct
{
	int id;
	double net;
	double gross;
	int son_cnt;
	int biggest_son_id;
	double biggest_son_gross;
}	func_data;

/******************************************************************************\
  Forward declarations
\******************************************************************************/

void dump_trace(void);

void calc_runtime(func_data *results, int line_cnt,func_data *retval);

void analyze_trace(int line_cnt);

int profiler_set(NDS_PROFILER_ENTRY *buffer, long length);

void test_profiler_performance(void);

void init_components(void);

void func_quick_sort(func_data *data, int array_size);

void func_q_sort(func_data *data, int left, int right);

void check_stbp_control_codes(TEX_HANDLER_PARAMS);

void periodical_buffer_flush(TEX_TIMER_PARAMS);

void flush_tracer_buffer(void);

void stbp_reset(void);

#ifdef STBP_TRACER

extern int uns_check_overload(void);

#endif

/******************************************************************************\
  Macros
\******************************************************************************/

#ifdef TEX_OCODE

#define STBPDBG(str,args...)\
{\
	TEX_PRINT("STBP: "str, ## args);\
	TEX_PRINT("\n");\
}

#else

#define STBPDBG TEX_PRINT("STBP (PSC): ");TEX_PRINT

#endif

/******************************************************************************\
  Global variables
\******************************************************************************/

int m_stbp_code = STBP_ACTIVATE_CODE, m_stbp_enabled = STBP_ACTIVE;

int m_trace_buffer_length = STBP_TRACE_LENGTH, m_stbp_init = TEX_FALSE;
int m_threshold_up_code = TEX_KEY_UP, m_threshold_down_code = TEX_KEY_DOWN;
int m_trace_index = 0, m_func_cnt = 0, m_trace_size = 0, m_stbp_log_cnt = 0;
int m_stbp_mode = TEX_ERROR, m_data_cnt = 0, m_dump_timer = TEX_FALSE;
int m_stbp_overload = TEX_FALSE, m_suspended = TEX_FALSE;
int m_critical_margin, m_lower_margin, m_upper_margin, m_preproc_id = TEX_ERROR;

NDS_PROFILER_ENTRY *m_trace = 0, m_prof_dummy, *m_prof_start = &m_prof_dummy;
NDS_PROFILER_ENTRY *m_prof_max = &m_prof_dummy,*m_prof_next = &m_prof_dummy;

char m_log_dummy, *m_log_start = &m_log_dummy, *m_log_base = &m_log_dummy;
char *m_log_next = &m_log_dummy, *m_log_max = &m_log_dummy;

unsigned char m_stbp_timer_id = 0;

unsigned int m_stack_baseline = 0;

double m_threshold = STBP_THRESHOLD, m_ticks_per_msec, m_profiler_overhead;

#ifdef STBP_TRACER

extern int m_rip_connected, m_rip_write_ok;
extern int m_uns_received_code, m_uns_received_flag;

#endif

/******************************************************************************\
  Implementation
\******************************************************************************/

/*============================================================================*\

  Description: Initialize data structures for the STBP system.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void STBP_Init(void)
{
	STBPDBG("System initializing...");

#ifdef STBP_DEBUGGER

	m_stbp_mode = STBP_MODE_DEBUGGER;

#elif defined (STBP_TRACER)

	m_stbp_mode = STBP_MODE_TRACER;

#else

	m_stbp_mode = STBP_MODE_PROFILER;

#endif

#ifdef STBP_PREPROCESS_ID

	m_preproc_id = STBP_PREPROCESS_ID;

#endif

	STBP_INIT_CRITICAL_SECTION;

	m_lower_margin = 0.1 * STBP_TRACE_LENGTH;
	
	m_upper_margin = 0.4 * STBP_TRACE_LENGTH;

	m_critical_margin = 0.05 * STBP_TRACE_LENGTH;
	
	if(m_stbp_mode == STBP_MODE_TRACER)
	{
		m_stbp_code = TEX_KEY_NONE;
		
		m_stbp_enabled = TEX_TRUE;
	}
	else
	{
		TEX_Register_handler(TEX_CLASS_KEY,(void*)&check_stbp_control_codes);
	}

	if(m_trace_buffer_length == 0)
	{
		return;
	}

	STBP_Set_trace_length(m_trace_buffer_length);

	m_stbp_enabled = 1 - m_stbp_enabled;

	if(m_stbp_enabled)
	{
		init_components();
	}
	else
	{
		STBP_Start();
	}
}

/*============================================================================*\

  Description: Log the entry / exit from the function
  Returns    : void
  Paremeters : func_id - the executed function
\*============================================================================*/
void Profiler_log(int func_id)
{
	STBP_ENTER_CRITICAL_SECTION;

	if(m_prof_next < m_prof_max)
	{
		m_prof_next->func_id = func_id;

		m_prof_next->timestamp = STBP_GET_TICKS;

		m_prof_next->thread_id = STBP_GET_THREAD_ID;

		m_prof_next++;
	}
	else if(m_prof_start != m_prof_max)
	{
		m_prof_next->func_id++;
	}

	STBP_EXIT_CRITICAL_SECTION;
}

/*============================================================================*\

  Description: Set length for profiler trace
  Returns    : void
  Paremeters : trace_length - requested length for profiler trace
\*============================================================================*/
void STBP_Set_trace_length(int trace_length)
{
	int rc, trace_size, length = trace_length;

	switch(m_stbp_mode)
	{
	case STBP_MODE_DEBUGGER:

		break;

	case STBP_MODE_TRACER:

		if((trace_size = sizeof(char)*(trace_length)) == m_trace_size)
		{
			return;
		}

		m_trace_buffer_length = trace_length;

		if(m_log_start && m_log_start != &m_log_dummy)
		{
			TEX_FREE(m_log_start);
		}

		m_log_start = (char*)TEX_MALLOC(trace_length*sizeof(char));

		if(!m_log_start)
		{
			m_log_start = &m_log_dummy;
		
			STBPDBG("Insufficient memory for trace buffer");

			return;
		}

		TEX_MEMSET(m_log_start,'\0',m_trace_buffer_length*sizeof(char));

		STBPDBG("Trace length set to %d entries",length);

		m_log_max = m_log_start + m_trace_buffer_length - sizeof(char);

		m_log_next = m_log_start;

		m_log_base = m_log_start;

		break;

	case STBP_MODE_PROFILER:

		if((trace_size = sizeof(NDS_PROFILER_ENTRY)*(++trace_length)) == m_trace_size)
		{
			return;
		}

		m_trace_buffer_length = trace_length;

		if(m_trace != 0)
		{
			TEX_FREE(m_trace);
		}

		m_trace = (NDS_PROFILER_ENTRY*)
			TEX_MALLOC(m_trace_buffer_length*sizeof(NDS_PROFILER_ENTRY));

		if(!m_trace)
		{
			STBPDBG("Insufficient memory for profiler trace");

			return;
		}

		TEX_MEMSET(m_trace,'\0',m_trace_buffer_length*sizeof(NDS_PROFILER_ENTRY));

		STBPDBG("Trace length set to %d entries",length);

		rc = STBP_PROFILER_SET(m_trace,0);

		if(rc > 0)
		{
			STBPDBG("Warning: %d profiling entries lost due to trace length resetting",rc);
		}

		m_trace_size = trace_size;
	}
}

/*============================================================================*\

  Description: Start tracing the profiled code.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void STBP_Start(void)
{
	if(m_stbp_enabled)
	{
		return;
	}

	m_stbp_enabled = TEX_TRUE;

	stbp_reset();

	switch(m_stbp_mode)
	{

	case STBP_MODE_TRACER:

		STBPDBG("Tracer is enabled");

		if(!m_dump_timer)
		{
			m_stbp_timer_id = TEX_Start_timer((void*)periodical_buffer_flush,DUMP_INTERVAL);
		}
		
		break;

	case STBP_MODE_DEBUGGER:

		m_stbp_log_cnt = 0;

		STBPDBG("\nDebugger is enabled");

		TEX_PRINT("\nSTBP-LOG 0       1     0 STBP-LOG\n");

		break;

	case STBP_MODE_PROFILER:

		if(m_trace == 0)
		{
			STBPDBG("Trace length not set, profiling is disabled");
			return;
		}

		STBPDBG("Profiling is enabled");

		if(!m_stbp_init)
		{
			test_profiler_performance();
		}

		TEX_MEMSET(m_trace,'\0',m_trace_size);

		STBP_PROFILER_SET(m_trace,m_trace_size);

#ifdef STBP_PSC_CONTROL

		XUTIL_SetProfilerState(TEX_TRUE);

#endif

	}
}

/*============================================================================*\

  Description: Start tracing the profiled code.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void STBP_Stop(void)
{
	if(!m_stbp_enabled)
	{
		return;
	}

	m_stbp_enabled = TEX_FALSE;

	switch(m_stbp_mode)
	{
	case STBP_MODE_TRACER:

		STBPDBG("Tracer is disabled");

		if(m_log_next != m_log_base)
		{
			flush_tracer_buffer();
		}

		break;

	case STBP_MODE_DEBUGGER:

		STBPDBG("\nDebugger is disabled");

		break;

	case STBP_MODE_PROFILER:

		STBPDBG("Profiling is disabled");

		dump_trace();

#ifdef STBP_PSC_CONTROL

		XUTIL_SetProfilerState(TEX_FALSE);

#endif
	}
}

/*============================================================================*\

  Description: Set baseline for stack size measurement.
  Returns    : void
  Paremeters : void
\*============================================================================*/
void STBP_Set_stack_baseline(void)
{
	char base;

	m_stack_baseline = (unsigned int)&base;
}

/*============================================================================*\

  Description: Get the current stack size, from last baseline set.
  Returns    : Current stack size.
  Paremeters : void
\*============================================================================*/
int STBP_Get_stack_size(void)
{
	char current;

	unsigned int stack_size = m_stack_baseline - (unsigned int)&current;

	STBPDBG("Stack size: %d bytes",stack_size);

	return stack_size;
}

/*============================================================================*\

  Description: Dump debug information to serial port.
  Returns    : void
  Paremeters : func_id - the id of the debugged function
\*============================================================================*/
void Debugger_log(int func_id)
{
	if(!m_stbp_enabled)
	{
		return;
	}

#ifdef TEX_FAST_STB

		TEX_DELAY;
#endif

	TEX_PRINT("\nSTBP-LOG %-6d % -6d % -6d 0 STBP-LOG\n",
		++m_stbp_log_cnt,STBP_GET_THREAD_ID,func_id);
}

/*============================================================================*\

  Description: Send function data to server.
  Returns    : void
  Paremeters : func_id - the id of the debugged function
\*============================================================================*/
void Send_log(int func_id)
{
#ifdef STBP_TRACER

	int buffer_length;

	if(func_id < 0 || !m_rip_connected || !m_stbp_enabled)
	{
		return;
	}

#ifdef NEVER_DEFINED

	STBPDBG("Start=0, Max=%d, Send base=%d, Next=%d\n",
		m_log_max-m_log_start,m_log_base-m_log_start,m_log_next-m_log_start);
#endif

	if(m_log_next >= m_log_base)
	{
		buffer_length = m_log_next - m_log_base;
	}
	else
	{
		buffer_length = m_trace_buffer_length - (m_log_base - m_log_next);
	}

	if(buffer_length > (m_trace_buffer_length - m_critical_margin))
	{
		STBPDBG("Warning: Critical overload, aborting");

		return;
	}

	if(buffer_length > MAX_BUFFER_FLUSH && m_rip_write_ok)
	{
		flush_tracer_buffer();
	}

	if(buffer_length > (m_trace_buffer_length - m_upper_margin))
	{
		m_stbp_overload = TEX_TRUE;
	}

	if(buffer_length < m_lower_margin)
	{
		m_stbp_overload = TEX_FALSE;
	}

	if(m_uns_received_flag)
	{
		m_uns_received_flag = TEX_FALSE;

		*m_log_next = (char)0xFF;

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		*m_log_next = (char)0xFF;
			
		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		*m_log_next = (char)(m_uns_received_code >> 8);

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		*m_log_next = (char)(m_uns_received_code & 0x00FF);

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

	}

	*m_log_next = (char)(func_id >> 8);

	if(++m_log_next > m_log_max)
	{
		m_log_next = m_log_start;
	}

	*m_log_next = (char)(func_id & 0x00FF);

	if(++m_log_next > m_log_max)
	{
		m_log_next = m_log_start;
	}

#endif
}

/*============================================================================*\

  Description: Initialize components who are disabled on startup.

  Returns    : void

  Paremeters : void
\*============================================================================*/
void init_components(void)
{
	switch(m_stbp_mode)
	{
	case STBP_MODE_PROFILER:

		STBP_PROFILER_SET(m_trace,0);

		break;

	case STBP_MODE_TRACER:

		break;
	}

	m_stbp_enabled = TEX_FALSE;
}

/*============================================================================*\

  Description: Flush the function id buffer periodically.

  Returns    : void

  Paremeters : TEX timer parameters
\*============================================================================*/
void periodical_buffer_flush(TEX_TIMER_PARAMS)
{
#ifdef STBP_TRACER

	int uns_overload, interval = DUMP_INTERVAL;

	TEX_Stop_timer(m_stbp_timer_id);

	m_dump_timer = TEX_FALSE;

	if(!m_stbp_enabled)
	{
		return;
	}

	if(!m_rip_connected)
	{
		m_stbp_timer_id = TEX_Start_timer(periodical_buffer_flush,interval);

		return;
	}

	uns_overload = uns_check_overload();

	if((m_stbp_overload || uns_overload) && !m_suspended)
	{
		m_suspended = TEX_TRUE;

		*m_log_next = (char)0xFF;

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		*m_log_next = (char)MESSAGE_SUSPEND;

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		STBPDBG("Warning: Keystrokes reception suspended");
	}

	if((!m_stbp_overload && !uns_overload) && m_suspended)
	{
		m_suspended = TEX_FALSE;

		*m_log_next = (char)0xFF;

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		*m_log_next = (char)MESSAGE_RESUME;

		if(++m_log_next > m_log_max)
		{
			m_log_next = m_log_start;
		}

		STBPDBG("Warning: Keystrokes reception resumed");
	}

	if((m_log_next >= m_log_base) && (m_log_next - m_log_base < MIN_BUFFER_FLUSH))
	{
		m_stbp_timer_id = TEX_Start_timer(periodical_buffer_flush,interval);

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

	m_dump_timer = TEX_TRUE;

	m_stbp_timer_id = TEX_Start_timer(periodical_buffer_flush,interval);

#endif
}

/*============================================================================*\

  Description: Flush the function id buffer.

  Returns    : void

  Paremeters : void
\*============================================================================*/
void flush_tracer_buffer(void)
{
#ifdef STBP_TRACER

	int length;
	
	if(m_log_next > m_log_base)
	{
		length = m_log_next - m_log_base;
	}
	else
	{
		length = m_log_max - m_log_base + 1;
	}

	if(length > MAX_BUFFER_FLUSH)
	{
		length = MAX_BUFFER_FLUSH;
	}

	RIP_Send(length,m_log_base);
		
	m_log_base += length;

	if(m_log_base > m_log_max)
	{
		m_log_base = m_log_start;
	}
#endif
}

/*============================================================================*\

  Description: Check for control messages and execute control tasks.
  Returns    : void
  Paremeters : oTV message, private data (EPG mode only)

\*============================================================================*/

void check_stbp_control_codes(TEX_HANDLER_PARAMS)
{
#ifdef TEX_OCODE

	int code = msg->INFO_KEY, type = O_msg_type(msg);

	if(msg->INFO_DEVICE != KB_FRONT_PANEL)
	{
		return;
	}

	if(type != MSG_TYPE_KEY_DOWN)
	{
		return;
	}

	if(code != m_stbp_code
		&& code != m_threshold_up_code
		&& code != m_threshold_down_code)
	{
		return;
	}

	if(code != m_threshold_up_code && code != m_threshold_down_code)
	{
		O_ui_msg_used(msg);
	}

	if(type != MSG_TYPE_KEY_DOWN)
	{
		return;
	}

	if(code == m_stbp_code)
	{
		if(m_stbp_enabled)
		{
			STBP_Stop();
		}
		else
		{
			STBP_Start();
		}
	}

	if(!m_stbp_init || m_stbp_enabled)
	{
		return;
	}

	if(code == m_threshold_up_code)
	{
		O_ui_msg_used(msg);

		m_threshold += STBP_THRESHOLD_CHANGE_RATE;

		STBPDBG("Deviation threshold = %.3f",m_threshold);
	}

	if(code == m_threshold_down_code && m_threshold > 0)
	{
		O_ui_msg_used(msg);

		m_threshold -= STBP_THRESHOLD_CHANGE_RATE;

		if(m_threshold < 0)
		{
			m_threshold = 0;
		}
		else
		{
			STBPDBG("Deviation threshold = %.3f",m_threshold);
		}
	}
#endif
}

/*============================================================================*\
  
  Description: Reset all STBP globals.

  Returns    : void

  Paremeters : void
\*============================================================================*/
void stbp_reset(void)
{
	m_trace_index = 0;
	m_func_cnt = 0;
	m_stbp_log_cnt = 0;
	m_data_cnt = 0;
	m_dump_timer = TEX_FALSE;
	m_prof_next = m_prof_start;
	m_log_base = m_log_start;
	m_log_next = m_log_start;
	m_stack_baseline = 0;

	if(m_stbp_overload)
	{
		STBPDBG("Warning: Keystrokes resumed upon recovery");
		m_stbp_overload = TEX_FALSE;
	}
}

/*============================================================================*\

  Description: Print the profiling data to the serial port.
  Returns    : void
  Paremeters : void
\*============================================================================*/

void dump_trace(void)
{
	unsigned int i, rc;
	double int_value, total_runtime = 0;

	rc = STBP_PROFILER_SET(m_trace,0);

	if(rc == 0)
	{
		STBPDBG("No trace information");

		return;
	}

	if(m_preproc_id == TEX_ERROR)
	{
		STBPDBG("Preprocess ID is not set");

		return;
	}

	int_value = (long)m_profiler_overhead;

	STBPDBG("Dumping trace information...");

	TEX_PRINT("STBP-LOG #  ID     Ticks/second   Overhead    STBP-LOG\n");
	TEX_PRINT("STBP-LOG ------------------------------------ STBP-LOG\n");
	TEX_PRINT("STBP-LOG 0         %-6d         %d.%03d       STBP-LOG\n",
		(long)(m_ticks_per_msec*1000.0),(long)(int_value),
		(long)((m_profiler_overhead-int_value)*1000.0));

	TEX_PRINT("STBP-LOG ------------------------------------ STBP-LOG\n");
	TEX_PRINT("STBP-LOG #     Thread      Func    Timestamp  STBP-LOG\n");
	TEX_PRINT("STBP-LOG ------------------------------------ STBP-LOG\n");

	for (i=0;i<rc;i++)
	{
		TEX_PRINT("STBP-LOG %-5d %- 10u %- 8d %-9u  STBP-LOG\n",
			(i+1),m_trace[i].thread_id,m_trace[i].func_id,m_trace[i].timestamp);

#ifdef TEX_FAST_STB

		TEX_DELAY;
#endif

	}

	total_runtime = m_trace[rc - 1].timestamp -
		(m_trace[0].timestamp + (rc - 1)*m_profiler_overhead);

	int_value = (int)(total_runtime/m_ticks_per_msec);

	STBPDBG("Total profiling interval = %d.%0d msec.",(int)int_value,
		(int)((total_runtime/m_ticks_per_msec-int_value)*1000.0));

	if(rc + 1 == m_trace_buffer_length)
	{
		STBPDBG("Warning: %d profiling entries were lost due to lack of trace memory",
			m_trace[rc].func_id);
	}

#ifdef STBP_ANALYZE

	analyze_trace(rc);

#endif

}

/*============================================================================*\

  Description: Calculates function's net runtime.
  Returns    : void
  Paremeters : results - data array for costly functions
			   line_cnt - number of rows in profiled trace
			   retval - returned data for current function
\*============================================================================*/
void calc_runtime(func_data *results, int line_cnt, func_data *retval)
{
	int entry = m_trace_index;
	double tare = 0;
	func_data son_data;

	TEX_MEMSET(retval,'\0',sizeof(func_data));

	retval->id = m_trace[entry].func_id;

	while(++m_trace_index < line_cnt &&
		m_trace[entry].func_id + m_trace[m_trace_index].func_id != 0)
	{
		if(m_trace[m_trace_index].func_id > 0)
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

	retval->gross = m_trace[m_trace_index].timestamp - m_trace[entry].timestamp;

	retval->gross -= (2*retval->son_cnt+1)*m_profiler_overhead;

	retval->net = retval->gross - tare;

	if(retval->gross < 0)
	{
		retval->gross = 0;
	}

	if(retval->net < 0)
	{
		retval->net = 0;
	}

	if((retval->gross / m_ticks_per_msec) > m_threshold)
	{
		TEX_MEMCPY(&results[m_func_cnt],retval,sizeof(func_data));
		m_func_cnt++;
	}
}

/*============================================================================*\

  Description: Print analized data to the serial port.
  Returns    : void
  Paremeters : void
\*============================================================================*/

void analyze_trace(int line_cnt)
{
	int index;
	double tare, biggest_son_share;
	func_data *results, tmp;

	m_func_cnt = 0;
	m_trace_index = 0;

	results = (func_data*)TEX_MALLOC((line_cnt/2)*sizeof(func_data));

	if(!results)
	{
		STBPDBG("Insufficient memory for trace analysis");
		return;
	}

	TEX_MEMSET(results,'\0',(line_cnt/2)*sizeof(func_data));

	while(m_trace_index < line_cnt)
	{
		if(m_trace[m_trace_index].func_id > 0)
		{
			calc_runtime(results,line_cnt,&tmp);
		}

		m_trace_index++;
	}

	if(!m_func_cnt)
	{
		STBPDBG("No function exceeds current runtime threshold (%.1f msec.):",m_threshold);
		TEX_FREE(results);
		return;
	}

	STBPDBG("Costly functions (threshold=%.1f msec.):",m_threshold);

	func_quick_sort(results,m_func_cnt);

	TEX_PRINT("STBP-PER ------------------------------------------  ------------------------ STBP-PER\n");
	TEX_PRINT("STBP-PER Current function                            Biggest descendent       STBP-PER\n");
	TEX_PRINT("STBP-PER ------------------------------------------  ------------------------ STBP-PER\n");
	TEX_PRINT("STBP-PER ID    Gross     Net       Tare      Call#   ID    Gross     Share    STBP-PER\n");
	TEX_PRINT("STBP-PER ------------------------------------------  ------------------------ STBP-PER\n");

	for (index=0;index<m_func_cnt;index++)
	{
		biggest_son_share = 0;

		tare = results[index].gross - results[index].net;

		if(tare)
		{
			biggest_son_share = (results[index].biggest_son_gross / tare)*100;
		}

		TEX_PRINT("STBP-PER %-5d %-9.3f %-9.3f %-9.3f %-5d   %-5d %-9.3f %-6.2f%%  STBP-PER\n",
			results[index].id,
			results[index].gross / m_ticks_per_msec,
			results[index].net / m_ticks_per_msec,
			tare / m_ticks_per_msec,
			results[index].son_cnt,
			results[index].biggest_son_id,
			results[index].biggest_son_gross / m_ticks_per_msec,
			biggest_son_share);
	}

	TEX_FREE(results);
}

/*============================================================================*\

  Description: Test the performance of the logging function.
  Returns    : void
  Paremeters : void
\*============================================================================*/

void test_profiler_performance(void)
{
	unsigned long begin_time;

	long interval;

	STBP_PROFILER_SET(m_trace,m_trace_size);

	begin_time = STBP_GET_TICKS;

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

	interval = STBP_GET_TICKS - begin_time;

	m_profiler_overhead = interval/100.0;

	m_ticks_per_msec = STBP_GET_TICKS_PER_SEC/1000.0;

	m_stbp_init = TEX_TRUE;
}

/*============================================================================*\

  Description: Initializes and activates the STBP system.
  Returns    : void
  Paremeters : void

\*============================================================================*/
int profiler_set(NDS_PROFILER_ENTRY *buffer, long length)
{
	int rc;

	rc = m_prof_next - m_prof_start;

	m_prof_start = buffer;

	m_prof_next = m_prof_start;

	if(m_prof_start && length)
	{
		m_prof_max = (NDS_PROFILER_ENTRY *)(((char *)m_prof_start) +
			length - (char *)sizeof(NDS_PROFILER_ENTRY));
	}
	else
	{
		m_prof_max = m_prof_start;
	}

	return rc;
}

/*============================================================================*\

  Description: Sort the given array
  Returns    : void
  Paremeters : data - data array
               array_size - size of data array.

\*============================================================================*/
void func_quick_sort(func_data *data, int array_size)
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
void func_q_sort(func_data *data, int left, int right)
{
	int l_hold, r_hold;
	double pivot;
	func_data tmp;

	l_hold = left;
	r_hold = right;

	pivot = data[left].gross;

	TEX_MEMCPY(&tmp,&data[left],sizeof(func_data));

	while(left < right)
	{
	    while((data[right].gross <= pivot) && (left < right))
		{
			right--;
		}

		if(left != right)
		{
			TEX_MEMCPY(&data[left],&data[right],sizeof(func_data));
			left++;
		}

	    while((data[left].gross >= pivot) && (left < right))
		{
			left++;
		}

	    if(left != right)
	    {
			TEX_MEMCPY(&data[right],&data[left],sizeof(func_data));
			right--;
		}
	}

	TEX_MEMCPY(&data[left],&tmp,sizeof(func_data));

	pivot = left;
	left = l_hold;
	right = r_hold;

	if(left < pivot)
	{
	    func_q_sort(data, left, pivot-1);
	}

	if(right > pivot)
	{
		func_q_sort(data, pivot+1, right);
	}
}
