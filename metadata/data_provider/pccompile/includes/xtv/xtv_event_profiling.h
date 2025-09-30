#ifndef __XTV_EVENT_PROFILING_
#define __XTV_EVENT_PROFILING_

#ifdef ENABLE_XTV_EVENT_PROFILING

#include "xtvser_common.h"
#include "xporting.h"

typedef struct _EVENT_NODE
{
    XULONG event;           /* Event code                                       */
    XULONG time_in;          /* Time in OS ticks when the event was fetched from the queue   */
    XULONG time_out;   		/* Time in OS ticks when the event was processed                */
}EVENT_NODE;


typedef struct _EVENT_PROFILE
{
    XUCHAR task_name[20];            /* Name of the task                         */
    XULONG max_event;                /* Maximum number of events to be captured  */
    XULONG event_index;              /* Current event index                      */
    EVENT_NODE *event_list;    		 /* Pointer to event list                    */
}EVENT_PROFILE;


//typedef _EVENT_PROFILE EVENT_PROFILE;

/*
1. Maximum number of events tracked per task, rollback will happen on reaching the max count.
2. Set the value to '0' to disable trace for a particular task.
*/
#define PSC_MAX_EVENTS    (100)  /* TaskXTVServices - xmwinit.c*/
#define XDEVMAN_TASK_MAX_EVENTS (100)  /*XDEVMAN Task - Xdevman_task.c*/
#define XDEVDISCOVERY_TASK_MAX_EVENTS (100)  /*XdevDiscovery task*/
#define XINITBG_MAX_Events (100)  /*XinitBG task*/



#define EVENT_PROFILE_WARNING_THRESHOLD 100		/*time in msec - prints a warning message, can be changed to ASSERT when needed*/

/* Function used to get timeing information */
#define EVENT_TRACE_TIME X_NDS_OS_Get_Time_In_Ticks()

/* Macro to set event and start time */
#define EVENT_PROFILE_SET_IN_TIME(event_profile, data) \
                    if (event_profile.max_event > 0) { \
                        event_profile.event_list[event_profile.event_index].event = data; \
                        event_profile.event_list[event_profile.event_index].time_in = EVENT_TRACE_TIME; \
                        event_profile.event_list[event_profile.event_index].time_out = 0; \
                    }

/* Macro to set out time */
#define EVENT_PROFILE_SET_OUT_TIME(event_profile) \
                    if (event_profile.max_event > 0) \
					{ \
                        event_profile.event_list[event_profile.event_index].time_out = EVENT_TRACE_TIME; \
						if((event_profile.event_list[event_profile.event_index].time_out-event_profile.event_list[event_profile.event_index].time_in) \
							>= EVENT_PROFILE_WARNING_THRESHOLD) { \
								printf("################# WARNING - THRESHOLD CROSSED !!!!!!!!! #################\n"); \
								printf("Task [%s] crossed threshold of 0x%lu msec to process event 0x%lX, time elapsed %lu, event index = %lu \n", \
									event_profile.task_name, \
									EVENT_PROFILE_WARNING_THRESHOLD, \
									event_profile.event_list[event_profile.event_index].event, \
									(EVENT_TRACE_TIME - event_profile.event_list[event_profile.event_index].time_in), \
									event_profile.event_index); \
							}  /*end of if(time_out - time-in > threshold)*/ \
                        event_profile.event_index++; \
                        if(event_profile.event_index == event_profile.max_event){ \
                            event_profile.event_index = 0; \
                        	} \
                    }
					
void DumpXTVEventProfilingData(void);
void CheckXTVEventThresholdLimitCrossed(void);

#else /*ENABLE_XTV_EVENT_PROFILING*/

#define EVENT_PROFILE_SET_IN_TIME(event_profile, data) 
#define EVENT_PROFILE_SET_OUT_TIME(event_profile)	

#endif /*ENABLE_XTV_EVENT_PROFILING*/

#endif /*__XTV_EVENT_PROFILING_*/
