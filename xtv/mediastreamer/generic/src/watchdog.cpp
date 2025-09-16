/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup watchdog watchdog
 * @{
 */
/**
 *
 * @file   watchdog.c
 * @author Ariel Zentner
 * @date   Mon Dec 31 13:57:10 2007
 *
 * @brief  Implementation of the watchdog module, see description in
 * watchdog.h.
 *
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>	  	/*!< @brief for memset */

/* project include files */
extern "C"
{
#include "ms_xdebug.h"		/*!< @brief for debug prints */
#include "ms_types.h"		/*!< @brief for types */
#include "ms_port.h"		/*!< @brief for porting layer functions */
#include "config_mgr.h"         /*!< @brief for getting WatchdogAssertsActive
				  from MS.CFG */
}
#include "event_mgr.hpp"		/*!< @brief for the event manager polling  */
#include "ms_utils.hpp"		/*!< @brief for MIN macro */

#include "watchdog.hpp"		/*!< @brief obvious */
#include "ms_common.hpp"

using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_EXPONENTIAL_PERIOD  60000 /* the period grows exponentially, up to this limit */

/*****************************************************************************\
  \Constants
\*****************************************************************************/


XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_WATCHDOG_FILE_ID, "WATCHDOG");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

int WATCHDOG::PollingInterval = -1; /*!< @brief holds the time period that the
				   event manager uses between polls */

XULONG WATCHDOG::WatchdogEventMgrHandle; /*!< @brief handle of event manager
					registration */

XBOOL  WATCHDOG::WatchdogAssertsActive; /*!< @brief loaded from MS.CFG, if equals
				      false watchdog will warn instead of assert */

WATCHDOG::WATCHDOG_ENTRY WATCHDOG::Entries[MAX_WATCHDOG_ENTRIES]; /*!< @brief  array of all
						       thread entries  */

uint32_t WATCHDOG::LastEventMgrPrintTime = 0; /*!< @brief records last printout
					    of event_mgr "I'm alive" message */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS WATCHDOG::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_Init");
    XDEBUG_TRACE1_0("-MS_WATCHDOG-");

    /* nullify array */
    memset(Entries, 0, sizeof(Entries));

    /* KTAL @hack for release builds - must use the
       XDEBUG_DEFINE_FUNC_INFO_STATIC.. */
    MS_ASSERT(1);

    return MS_STATUS_OK;
}

/*===========================================================================*/
void WATCHDOG::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_Term");
    XDEBUG_TRACE1_0("-MS_WATCHDOG-");

    /* nullify array */
    memset(Entries, 0, sizeof(Entries));

    /* KTAL @hack for release builds - must use the
       XDEBUG_DEFINE_FUNC_INFO_STATIC.. */
    MS_ASSERT(1);

    return;
}


/*===========================================================================*/
int WATCHDOG::RegisterThread(_in_ MS_PORT_THREAD_TYPE thread_type,
				    _in_ int op_timeout_warning,
				    _in_ int op_timeout_assert)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_RegisterThread");
    int i;
    int handle = -1;

    /* sanity checks */
    MS_ASSERT(op_timeout_warning <= op_timeout_assert);
    MS_ASSERT(op_timeout_warning > 0);
    /* check that we don't wake up the EventMgr too often */
    MS_ASSERT(op_timeout_warning >=  MIN_TIME_BETWEEN_POLLS);


    for (i=0; i<MAX_WATCHDOG_ENTRIES; ++i)
    {
	if (Entries[i].p_thread_name == NULL)
	{
	    handle=i;
	    break;
	}
    }

    if (handle != -1)
    {
	Entries[handle].p_thread_name = MS_COMMON::ThreadTypeToString(thread_type);
	Entries[handle].op_timeout_warning = op_timeout_warning;
	Entries[handle].op_timeout_assert = op_timeout_assert;

        /* save the thread id for debug prints
	 *  Note: we rely on the fact that this function
         *   is called from the caller's working thread, same as BeginOp */
	Entries[handle].thread_id = MS_PORT_GetThreadID();

	XDEBUG_TRACE1_4("-MS_WATCHDOG- added thread %s, "
			"op_timeout_warning = %d,"
			" op_timeout_error = %d, handle = %d",
			Entries[handle].p_thread_name,
			Entries[handle].op_timeout_warning,
			Entries[handle].op_timeout_assert,
			handle);
    }
    else
    {
	XDEBUG_ERR1_1("-MS_WATCHDOG- Failed to register thread %s, "
		      "no more room in array",
		      MS_COMMON::ThreadTypeToString(thread_type));
	MS_ASSERT_ZERO("-MS_WATCHDOG- can't register thread, "
		       "need to enlarge watchdog array");
    }

    return handle;
}

/*===========================================================================*/
void WATCHDOG::UnRegisterThread(_in_ int handle )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UnRegisterThread");

    /* check that handle is in range */
    MS_ASSERT ((handle >= 0) && (handle < MAX_WATCHDOG_ENTRIES));

    /* sanity check that entry is allocated */
    MS_ASSERT(Entries[handle].p_thread_name != NULL);

    /* check if any pending BeginOp */
    MS_ASSERT(Entries[handle].op_start_time == 0);

    if(Entries[handle].p_thread_name != NULL)
    {
        Entries[handle].p_thread_name = NULL;
    }
    else
    {
        XDEBUG_ERR1_1("-MS_WATCHDOG- Failed to unregister thread %d, "
                                       "No valid entried for this handle",
                                       handle );
    }
}
/*===========================================================================*/
void WATCHDOG::Run(void)
{
#ifndef DISABLE_WATCHDOG
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_Run");

    int        i;
    int        min = 0;
    MS_STATUS  status;

    /* Load WatchdogAssertsActive. Cannot be called on Init as the config
       manager initialises after the watchdog */
    status = CONFIG_MGR_GetValueBool("WatchdogAssertsActive",
				     &WatchdogAssertsActive);
    MS_ASSERT(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("WatchdogAssertsActive=%d",
		    WatchdogAssertsActive);

    /* calculate interval to sleep */
    for (i=0; ((i<MAX_WATCHDOG_ENTRIES) &&
	       (Entries[i].p_thread_name != NULL)); ++i)
    {
	if (min == 0) /* first value seen */
	{
	    min = Entries[i].op_timeout_warning;
	}
	else
	{
	    min = MIN(min, Entries[i].op_timeout_warning);
	}
    }

    if (min > 0)
    {
	/* set polling interval to half of the minimum interval */
	PollingInterval = min/2;
    }
    else
    {
	MS_ASSERT_ZERO("-MS_WATCHDOG- no values for op_timeout_warning");
	/* set default value */
	PollingInterval = MIN_TIME_BETWEEN_POLLS;
    }

    /* check that we don't wake up the EventMgr too often */
    if (PollingInterval <  MIN_TIME_BETWEEN_POLLS)
    {
	XDEBUG_TRACE1_2("-MS_WATCHDOG- calculated poll interval %d "
			"is too short. "
			"So we're setting to min acceptable time %d",
			PollingInterval, MIN_TIME_BETWEEN_POLLS);
	/* update PollingInterval */
	PollingInterval = MIN_TIME_BETWEEN_POLLS;
    }

    XDEBUG_TRACE1_1("-MS_WATCHDOG- running watchdog, time between polls is %d",
		    PollingInterval);


    EVENTMGR::RegisterEventNfyFunc(
	WatchdogEventMgrCb, /* callback */
	-1, /* no fd */
	0, /* no events */
	PollingInterval, /* timeout */
	0, /* user data */
	&WatchdogEventMgrHandle /* registration handle */
	);
#endif
}

/*===========================================================================*/
void WATCHDOG::Stop(void)
{
#ifndef DISABLE_WATCHDOG
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_Stop");

    XDEBUG_TRACE1_0("-MS_WATCHDOG-");

    /* unregister from event manager */
    EVENTMGR::UnregisterEventNfyFunc(WatchdogEventMgrHandle);

    /* KTAL @hack for release builds - must use the
       XDEBUG_DEFINE_FUNC_INFO_STATIC.. */
    MS_ASSERT(1);
#endif
}

/*===========================================================================*/
void WATCHDOG::BeginOp(_in_ int   	 handle,
			      _in_ const char  	*p_op_name)
{
#ifndef DISABLE_WATCHDOG
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_BeginOp");
    uint32_t current_time;

    /* check that handle is in range */
    MS_ASSERT ((handle >= 0) && (handle < MAX_WATCHDOG_ENTRIES));

    /* sanity check that entry is allocated */
    MS_ASSERT(Entries[handle].p_thread_name != NULL);

    /* only the declared thread is permitted to call BeginOp */
    MS_ASSERT(MS_PORT_GetThreadID() == Entries[handle].thread_id);

    /* sanity check that entry is allocated */
    MS_ASSERT(p_op_name != NULL);

    /* keep operation name */
    strncpy(Entries[handle].op_name, p_op_name, MAX_OP_NAME-1);
    Entries[handle].op_name[MAX_OP_NAME-1] = '\0';

    /* get current time, but set last bit to 0. We set the last
     bit to zero because we want to make sure that all 32 bits of
     the time are written to the array before the event manager
     looks at the value. */
    current_time = MS_PORT_GetTimeInMilli() & ~(uint32_t)(0x00000001);

    /* copy current time into array */
    Entries[handle].op_start_time = current_time;

    /* set last bit to one to signal that it is valid */
    Entries[handle].op_start_time |=  (uint32_t)0x00000001;

    /* initially don't limit the prints */
    Entries[handle].op_current_timeout_factor = 1;

    XDEBUG_TRACE2_5("thread %s, pid = %d, thread_id = %d,"
		    " started operation %s at time %u",
		    Entries[handle].p_thread_name,
		    MS_PORT_GetProcessID(),
		    Entries[handle].thread_id,
		    Entries[handle].op_name,
		    Entries[handle].op_start_time);
#endif
}


/*===========================================================================*/
void WATCHDOG::EndOp(_in_ int   handle)
{
#ifndef DISABLE_WATCHDOG
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WATCHDOG_EndOp");

    XDEBUG_TRACE2_6("thread %s, pid=%d, thread_id=%d, "
		    "ended operation %s at time %u (start=%u)",
		    (Entries[handle].p_thread_name ?
		     Entries[handle].p_thread_name : "null"),
		    MS_PORT_GetProcessID(),
		    Entries[handle].thread_id,
		    (Entries[handle].op_name[0] ?
		     Entries[handle].op_name : "null"),
		    MS_PORT_GetTimeInMilli(),
		    Entries[handle].op_start_time);

    /* sanity checks */
    MS_ASSERT((handle >= 0) && (handle < MAX_WATCHDOG_ENTRIES));
    MS_ASSERT(Entries[handle].p_thread_name != NULL);
    MS_ASSERT(Entries[handle].op_name[0] != '\0');
    MS_ASSERT((Entries[handle].op_start_time & (uint32_t)(0x00000001)) != 0);
    /* remove the timeout by lowering the rightmost bit, to invalidate time */
    Entries[handle].op_start_time &=  ~(uint32_t)(0x00000001);
    /* reset fields */
    Entries[handle].op_name[0] = '\0';
    Entries[handle].op_start_time = 0;
    Entries[handle].op_current_timeout_factor = 0;
#endif
}


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/**
 * @brief Event manager callback. This function is called periodically
 * it runs over the array, and searches for unfinished operations. An unfinished
 * operation can be identified by looking at the right-most bit of the
 * op_start_time field. If this bit is 1, the operation has started and the time
 * in op_start_time is valid. It then calculates the time that has elapsed
 * since the operation start time, if the elapsed time is longer than
 * op_timeout_warning a warning will be printed, if time is longer than
 * op_timeout_assert an Assert is raised.
 *
 * @param data event manager notification data. Used to decide if this is a
 * regular timeout, or a registeration cancellation.
 */
void WATCHDOG::WatchdogEventMgrCb(EVENTMGR_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WatchdogEventMgrCb");
    int i = 0;
    uint32_t current_time = MS_PORT_GetTimeInMilli();
    uint32_t time_diff = 0;

    if (data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
	for (i=0; ((i<MAX_WATCHDOG_ENTRIES) &&
		   (Entries[i].p_thread_name != NULL)); ++i)
	{
	    /* copy the entry to prevent race condition from EndOp() which runs on WT */
	    WATCHDOG_ENTRY entry = Entries[i];

	    /* check if operation has started */
	    if ((entry.op_start_time & (uint32_t)0x00000001) != 0)
	    {
		/* Fusion CQ197045 take a new current time inside the loop,
		   otherwise a new operation (on different thread) could have
		   been started and its start time is gt than the current */
		current_time = MS_PORT_GetTimeInMilli();

		/* calculate time diff, taking into consideration wrap around,
		   and dividing into two as the least-significant bit is
		   double-used to mark an active entry. */
		time_diff =
		    (MSUTILS::CalcualateTimeDiff(
				  (entry.op_start_time>>1), (current_time>>1))
			      * 2);

		/* check if time diff is too big */
		if (time_diff >
		    (uint32_t)(entry.op_timeout_warning * entry.op_current_timeout_factor))
		{
		    /* if time diff is bigger than assert timeout, print err and assert */
		    if (time_diff > (uint32_t)entry.op_timeout_assert)
		    {
			/* - check again if we're still in the same operation,
			      because meantime the entry may be reset for another operation
			   - period grows exponentially only up to MAX_EXPONENTIAL_PERIOD.
			*/
			if (entry.op_start_time == Entries[i].op_start_time)
			{
			    if (MAX_EXPONENTIAL_PERIOD > time_diff)
			    {
				/* beginning from the first error print,
				   we enlarge timeout exponentially */
				Entries[i].op_current_timeout_factor *= 2;
			    }
			    else
			    {
				/* once reached MAX_EXPONENTIAL_PERIOD, factor grows linearly */
				Entries[i].op_current_timeout_factor +=
				    (uint32_t)(MAX_EXPONENTIAL_PERIOD / entry.op_timeout_warning);
			    }
			}

			XDEBUG_ERR2_7("-MS_WATCHDOG- thread %s, "
				      "pid = %d, tid = %d, "
				      "called %s at time %u, "
				      "time diff = %u, "
				      "halt value %u",
				      entry.p_thread_name,
				      MS_PORT_GetProcessID(),
				      entry.thread_id,
				      entry.op_name,
				      entry.op_start_time,
				      time_diff,
				      entry.op_timeout_assert);

			/* print for release builds */
			MS_PRINT(("-MS_WATCHDOG- thread %s started "
				  "pid = %d, thread_id = %d, started "
				  "operation %s at "
				  "time %u, it hasn't ended by time %u.\n",
				  entry.p_thread_name,
				  MS_PORT_GetProcessID(),
				  entry.thread_id,
				  entry.op_name,
				  entry.op_start_time,
				  current_time));

			if (WatchdogAssertsActive)
			{
			    MS_ASSERT_ZERO("-MS_WATCHDOG- Worker thread is taking too long"
					   " to complete operation!!!");
			}

			/* print for release builds */
			MS_PRINT(("-MS_WATCHDOG- Worker thread is "
				  "taking too long"
				  " to complete operation!!!\n"));
		    }
		    else /* if time diff is smaller than assert timeout, just print warn */
		    {
			XDEBUG_WARN1_7("-MS_WATCHDOG- thread %s, "
				       "pid = %d,tid = %d, "
				       "called %s at time %u, "
				       "time diff = %u, "
				       "warn value %u",
				       entry.p_thread_name,
				       MS_PORT_GetProcessID(),
				       entry.thread_id,
				       entry.op_name,
				       entry.op_start_time,
				       time_diff,
				       entry.op_timeout_warning);
		    } /* (else) check assert */
		} /* check warning */
	    } /* op_start_time valid */
	}

	/* request eventmgr to poll again */
	EVENTMGR::RegisterEventNfyFunc(
	    WatchdogEventMgrCb, /* callback */
	    -1, /* no fd */
	    0, /* no events */
	    PollingInterval, /* timeout */
	    0, /* user data */
	    &WatchdogEventMgrHandle /* registration handle */
	    );


	/* Since event manager itself is not guarded by the watch dog,
	   we'll print a periodic printout so we can see it's alive */
	if (MSUTILS::CalcualateTimeDiff(LastEventMgrPrintTime, current_time) >
	    TIME_BETWEEN_EVENT_MGR_PRINTS)
	{
	    XDEBUG_TRACE1_1("Event Manager Thread is alive, time = %u",
			    current_time);
	    /* keep record of last print time */
	    LastEventMgrPrintTime = current_time;
	}
    }
    else /* data type */
    {
	MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
    }
}

extern "C"
{

    PUBFUNC int WATCHDOG_RegisterThread(
	_in_ MS_PORT_THREAD_TYPE    thread_type,
	_in_ int                    op_timeout_warning,
	_in_ int                    op_timeout_assert)
    {
	return WATCHDOG::RegisterThread(thread_type,op_timeout_warning,op_timeout_assert);
    }

    PUBFUNC void WATCHDOG_UnRegisterThread(_in_ int      handle)
    {
        WATCHDOG::UnRegisterThread(handle);
    }

    PUBFUNC void WATCHDOG_BeginOp(_in_ int           handle,
				  _in_ const char   *p_op_name)
    {
	return WATCHDOG::BeginOp(handle,p_op_name);
    }

    PUBFUNC void WATCHDOG_EndOp(_in_ int   handle)
    {
	return WATCHDOG::EndOp(handle);
    }

}
/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup watchdog
 */
