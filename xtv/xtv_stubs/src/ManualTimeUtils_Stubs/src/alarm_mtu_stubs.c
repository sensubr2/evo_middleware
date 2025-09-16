/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 

/* project include files */
#include "alarm_mtu_stubs.h"
#include "xtv_stubs.h"
/*#include "xtvser_common.h"*/
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
/*#include "x37_ctlg.h"*/
#include "tdate.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, STUB)

#define MAX_ALARMS (10)

typedef struct _MY_ALARM_REL
{
	ALARM_REL	*alarm_rel;
	XULONG		alarm_set_time; /* Time in which alarm was set */
} MY_ALARM_REL; 

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XULONG system_current_time_in_sec; /* Used in TDATE simulator therefore not a static variable */


ALARM_ABS *abs_alarms[MAX_ALARMS];
int num_abs_alarms = 0;

MY_ALARM_REL rel_alarms[MAX_ALARMS];
int num_rel_alarms = 0;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/************************************************************************/
/* Alarm functionality simulators                                       */
/************************************************************************/
PUBFUNC XSTATUS ALARM_MTU_STUB_SetABS(ALARM_ABS *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetABS)

	XCATALOG_Lock(100);

	XDEBUG_ASSERT(num_abs_alarms < MAX_ALARMS);
	abs_alarms[num_abs_alarms] = pTimer;
	num_abs_alarms++;
	XCATALOG_Unlock(100);

	return X_OK;
}

PUBFUNC XSTATUS ALARM_MTU_STUB_ClearABS(ALARM_ABS *pTimer)
{
	int i;
	XSTATUS stat = X_ERROR;

	XCATALOG_Lock(100);

	for (i = 0; i < num_abs_alarms; ++i)
	{
		if (abs_alarms[i] == pTimer)
		{
			abs_alarms[i] = abs_alarms[num_abs_alarms - 1];
			num_abs_alarms--;
			stat = X_OK;
			break;
		}
	}
	XCATALOG_Unlock(100);

	return stat;
}

PUBFUNC XSTATUS ALARM_MTU_STUB_SetREL(ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetREL)

	XCATALOG_Lock(100);

	XDEBUG_ASSERT(num_rel_alarms < MAX_ALARMS);
	rel_alarms[num_rel_alarms].alarm_rel = pTimer;
	rel_alarms[num_rel_alarms].alarm_set_time = system_current_time_in_sec;
	num_rel_alarms++;
	
	XCATALOG_Unlock(100);
	return X_OK;
}

PUBFUNC XSTATUS ALARM_MTU_STUB_ClearREL(ALARM_REL *pTimer)
{
	int i;
	XSTATUS stat = X_ERROR;
	
	XCATALOG_Lock(100);

	for (i = 0; i < num_rel_alarms; ++i)
	{
		if (rel_alarms[i].alarm_rel == pTimer)
		{
			rel_alarms[i] = rel_alarms[num_rel_alarms - 1];
			num_rel_alarms--;
			stat = X_OK;
			break;
		}
	}
	XCATALOG_Unlock(100);

	return stat;
}


/************************************************************************/
/* Time functionality simulators                                        */
/************************************************************************/

/* Triggers alarms based on the variable system_current_time_in_sec */
PUBFUNC void ALARM_MTU_TriggerAlarms(void)
{
	XDEBUG_DEFINE_FUNC(ALARM_MTU_TriggerAlarms)
	int i;
	XTIME current_time;
	XTIME rel_alarm_time;

	ALARM_ABS *abs_alarm;
	MY_ALARM_REL rel_alarm;
	XSTATUS stat = X_OK;

	current_time.time = system_current_time_in_sec;
	current_time.milli = 0;

	/* Trigger abs alarms */
	i = 0;
	while (i < num_abs_alarms)
	{
		if ( (TDATE_Compare(abs_alarms[i]->time, current_time)) <= 0 )
		{
			abs_alarm = abs_alarms[i];

			/* Timer has expired - trigger it */
			stat = abs_alarm->timer_proc(abs_alarm);
			XDEBUG_ASSERT (stat == X_OK);
			
			/* Remove timer if it was not revoked by callback - advance to next timer */
			if (abs_alarm == abs_alarms[i])
			{
				abs_alarms[i] = abs_alarms[num_abs_alarms - 1];
				--num_abs_alarms;
			}
		}
		else
		{
			/* Advance to next timer */
			i++;
		}
	}

	/* Trigger rel alarms */
	i = 0;
	while (i < num_rel_alarms)
	{
		rel_alarm_time.time = rel_alarms[i].alarm_set_time;
		rel_alarm_time.milli = rel_alarms[i].alarm_rel->milli;

		if ( (TDATE_Compare(rel_alarm_time, current_time)) < 0 )
		{
			rel_alarm = rel_alarms[i];

			/* Timer has expired - trigger it */
			stat = rel_alarm.alarm_rel->timer_proc(rel_alarm.alarm_rel);
			XDEBUG_ASSERT (stat == X_OK);
			
			/* Remove timer if it was not revoked by callback - advance to next timer */
			if (rel_alarm.alarm_rel == rel_alarms[i].alarm_rel)
			{
				rel_alarms[i] = rel_alarms[num_rel_alarms - 1];
				--num_rel_alarms;
			}
		}
		else
		{
			/* Advance to next timer */
			i++;
		}
	}
}


