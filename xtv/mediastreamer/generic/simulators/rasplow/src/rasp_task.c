
#include "porting.h"
#include "rasp_defs.h"
#include "rasp.h"
#include "raspfifo.h"
#include <stdlib.h>
#include <stdio.h>
/* 
objectives:

 1. maintain the fifo
 2. call the metadata (and ca drivers?) callbacks
 3. generate tick events

*/
extern RaspModule g_module;
extern RaspHandle g_rasps[RASP_MAX_XCONNS];
extern void* g_raspsSemaphores[RASP_MAX_XCONNS];
extern void* g_raspTaskCreationSemaphore;
static RASP_EVENT* xconns_buffers[RASP_MAX_XCONNS];

static void rasp_dispatch_events(int rasp_num);
static void rasp_task_buffer_overflow (int rasp_num);
static void rasp_task_start (int rasp_num);
static void rasp_task_stop (int rasp_num);

static unsigned long 	debug_event_counter = 0;
static double		debug_time_counter = 0;		
/*double getCpu();*/


void rasp_task(void* nothing)
{
  RaspMessage msg;	
  g_module.m_isActive = 1;
  X_NDS_OS_ReleaseSemaphore(g_raspTaskCreationSemaphore);
  while (! g_module.quit)
  {
    if (X_NDS_OS_STATUS_OK != X_NDS_OS_Get_MessageEx(g_module.rasp_task_handle, &msg, sizeof(RaspMessage)))
	continue;
		
    switch(msg.m_iMessageType)
    {
      case RASP_MSG_XCONN_EVENT:		
      {				
        rasp_dispatch_events(msg.m_iXConnectionOffset);
	  break;
      }	
      case RASP_MSG_XCONN_START:
      {
        rasp_task_start(msg.m_iXConnectionOffset);			
	  break;
      }
      case RASP_MSG_XCONN_STOP:
      {
	rasp_task_stop(msg.m_iXConnectionOffset);			
	break;
      }
      case RASP_MSG_XCONN_BUFFEROVERFLOW:
      {
	rasp_task_buffer_overflow(msg.m_iXConnectionOffset);
	break;			
      }
      case RASP_MSG_QUIT:
      {
	return;			
      }		
    }
  }
}

void rasp_task_buffer_overflow (int rasp_num)
{
	if (NULL != g_rasps[rasp_num].m_pfOverflowNotify)
		g_rasps[rasp_num].m_pfOverflowNotify(g_rasps[rasp_num].m_xconnection);
}

void rasp_dispatch_events(int rasp_num)
{
	int num_events = (g_rasps[rasp_num].m_eventThreshold ? g_rasps[rasp_num].m_eventThreshold : 1);
	
	if (!g_rasps[rasp_num].m_started)
		return;

	if (g_rasps[rasp_num].m_fifo.size >= g_rasps[rasp_num].m_eventThreshold)				
		rfifo_read (& g_rasps[rasp_num].m_fifo,xconns_buffers[rasp_num],& num_events);

	if (NULL != g_rasps[rasp_num].m_pfEventNotify)		
		g_rasps[rasp_num].m_pfEventNotify (	g_rasps[rasp_num].m_xconnection,
							num_events, 
							xconns_buffers[rasp_num]);

/* to test idle time */					
#if 0	
	if ( (++debug_event_counter) == 100)
	{
		printf ("\n Average last 100 events cpu idle = %lf \n",
			(double)debug_time_counter /(10));
		debug_time_counter = 0;
		debug_event_counter = 0;	
	}
	else if ((debug_event_counter % 10)==0)
	{
		/*double temp = getCpu();*/
		debug_time_counter += getCpu();
	}	

#endif

	

}

void rasp_task_start (int rasp_num)
{
	if (g_rasps[rasp_num].m_started)
		return;

	xconns_buffers[rasp_num] = 
		(RASP_EVENT*)malloc(sizeof(RASP_EVENT)*
								(g_rasps[rasp_num].m_eventThreshold ? g_rasps[rasp_num].m_eventThreshold : 1));

	g_rasps[rasp_num].m_started = 1;
	debug_event_counter = 0;
	debug_time_counter = 0;
}

void rasp_task_stop (int rasp_num)
{
	if (!g_rasps[rasp_num].m_started)
		return;	
	free (xconns_buffers[rasp_num]);
	g_rasps[rasp_num].m_started = 0;
  X_NDS_OS_ReleaseSemaphore(g_raspsSemaphores[rasp_num]);
}
