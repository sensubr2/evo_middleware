/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
Implements event profiling for XTV tasks.

To event profile a task, following steps to be followed:
xtv_event_profiling.c
- Check if it is already part of the array profile_list[]
- If not, define the EVENT_NODE and EVENT_PROFILE structures for the task to be added with required parameters and update profile_list[]

task source file
- In the task source file, you need a refernce to the EVENT_PROFILE structure defined in xtv_event_profiling.c.
   Declare as per example below: 
   	#ifdef ENABLE_XTV_EVENT_PROFILING
		extern EVENT_PROFILE PSC_EventProfile;
	#endif
- Include xtv_event_profiling.h
- In the task message loop, use macros EVENT_PROFILE_SET_IN_TIME & EVENT_PROFILE_SET_OUT_TIME
  ===========================================================================
  \File       : xtv_event_profiling.c
  \Created    : April 24, 2013 11:16:25
  \Author     : Nataraja KN
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>

/* project include files */
#include "xtv_event_profiling.h"

#define MAX_TASKS 4

EVENT_NODE PSC_TASK_Events[PSC_MAX_EVENTS]={{0,0,0}};
EVENT_PROFILE PSC_EventProfile = {"PSC_Task", PSC_MAX_EVENTS, 0, PSC_TASK_Events};

EVENT_NODE XDEVMAN_TASK_Events[XDEVMAN_TASK_MAX_EVENTS]={{0,0,0}};
EVENT_PROFILE XDEVMAN_EventProfile = {"XDEVMAN_TASK", XDEVMAN_TASK_MAX_EVENTS, 0, XDEVMAN_TASK_Events};

EVENT_NODE XDEVDISCOVERY_TASK_Events[XDEVDISCOVERY_TASK_MAX_EVENTS]={{0,0,0}};
EVENT_PROFILE XDEVDISCOVERY_EventProfile = {"XDEVDISCOVERY_TASK", XDEVDISCOVERY_TASK_MAX_EVENTS, 0, XDEVDISCOVERY_TASK_Events};

EVENT_NODE XINITBG_Events[XINITBG_MAX_Events]={{0,0,0}};
EVENT_PROFILE XINITBG_EventProfile = {"XINITBG_Task", XINITBG_MAX_Events, 0, XINITBG_Events};



/* IMP: Increase MAX_TASKS when adding a new task for profiling*/
EVENT_PROFILE *profile_list[MAX_TASKS] = 
{
	&PSC_EventProfile,
	&XDEVMAN_EventProfile,
	&XDEVDISCOVERY_EventProfile,
	&XINITBG_EventProfile
};

PRVFUNC void PrintEventProfilingInfo(EVENT_PROFILE *event_profile)
{
	
	XLONG i = 0, start=0;

	if (event_profile->max_event == 0)
	{
		printf("\nPrintXTVEventProfilingInfo: Event profiling is disabled for %s (Update xutil_event_profiling.h to enable the event profiling)\n",
					event_profile->task_name);
		return;
	}


	printf("\nPrintXTVEventProfilingInfo: Task name %s Circular buffer current index: %lu, maximum index value: %lu",
					event_profile->task_name,
					event_profile->event_index,
					event_profile->max_event);

	/*no wrap around happened yet*/
	if(event_profile->event_list[event_profile->event_index].event == 0)
	{
		start = event_profile->event_index-1;
	}
	else 	/*wrap around has happened */
	{
		if(event_profile->event_list[event_profile->event_index].time_out == 0) /*event processing underway */
			start = event_profile->event_index;
		else
			start = event_profile->event_index-1;
	}
	
	i=start;

	/*prints events from latest to oldest*/
	do
	{
		if (i<0)
			i = event_profile->max_event-1;

		if (event_profile->event_list[i].event != 0)
		{
			printf("\nPrintXTVEventProfilingInfo: Task name %s: EVENTS[%d]: Evt 0x%lX in %lu out %lu Diff: %d",
			event_profile->task_name,
			i,
			event_profile->event_list[i].event,
			event_profile->event_list[i].time_in,
			event_profile->event_list[i].time_out,
			(int)(event_profile->event_list[i].time_out - event_profile->event_list[i].time_in));
		}
		else
		{
			break;
		}
		
		i--;
		
	}while (i!=start);

	printf("\nPrintEventProfilingInfo: Task name %s completed \n", event_profile->task_name);
}


PRVFUNC void CheckEventProfileThresholdCrossed(EVENT_PROFILE *event_profile)
{
	XULONG last_event_idx=0;

	if (event_profile->max_event == 0)
	{
		printf("\nCheckEventProfileThresholdCrossed: Event profiling is disabled for %s (Update xutil_event_profiling.h to enable the event profiling)\n",
					event_profile->task_name);
		return;
	}


	//edge case when buffer became full and index was pointing to 0th item
	if((event_profile->event_index == 0) && (event_profile->event_list[event_profile->max_event-1].event != 0))
		last_event_idx = event_profile->max_event - 1;
	else 
		last_event_idx = event_profile->event_index - 1;

	if(event_profile->event_list[last_event_idx].time_in != 0 &&
		event_profile->event_list[last_event_idx].time_out == 0 && /*time_out '0' indicates processing still not completed*/
		((EVENT_TRACE_TIME - event_profile->event_list[last_event_idx].time_in) > EVENT_PROFILE_WARNING_THRESHOLD))
	{

		printf("CheckEventProfileThresholdCrossed: ################# WARNING - THRESHOLD CROSSED !!!!!!!!! #################\n");
		printf("CheckEventProfileThresholdCrossed: Task [%s] crossed threshold of 0x%d msec to process event 0x%lX, time elapsed %lu, event index = %lu \n",
				event_profile->task_name, 
				EVENT_PROFILE_WARNING_THRESHOLD, 
				event_profile->event_list[last_event_idx].event,
				(EVENT_TRACE_TIME - event_profile->event_list[last_event_idx].time_in),
				last_event_idx);

		/*Dump the event profiling info for the task*/
		PrintEventProfilingInfo(event_profile);
	}

}


void DumpXTVEventProfilingData(void)
{
	XULONG i = 0;

	printf("\nDumpXTVEventProfilingData: Printing task wise event data...");

	for(i=0; i<MAX_TASKS;i++)
		PrintEventProfilingInfo(profile_list[i]);

	printf("\nDumpXTVEventProfilingData: Printing completed");
}

void CheckXTVEventThresholdLimitCrossed(void)
{
	XULONG i = 0;

	printf("\nCheckXTVEventProfileWarningLimitCrossed: Checking to print WARNING if threshold crossed ...");

	for(i=0; i<MAX_TASKS;i++)
		CheckEventProfileThresholdCrossed(profile_list[i]);

	printf("\nCheckXTVEventProfileWarningLimitCrossed: Checking completed");
}

