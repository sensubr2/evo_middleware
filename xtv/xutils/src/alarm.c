/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
	This alarm module improves the portability of alarms by:
	1) Using standard time units
	2) Requires only a single "system" timer
	3) Support both absolute and repeating relative alarms
	4) Support for relative timers when TOD is unavailable

	Module Options:

	- Define MULTI_THREADif the alarm module is going to be uses by more than one thread.
	Thread safeness will be provided by a NDS OS port layer semaphore, created at module
	initialization using ALARM_Init().
	NOTE: MULTI_THREAD support has not been well tested. A strong multi-threaded test should
	be written to throughly exercise this module.

    CODE STANDARDS - for developer to do:
    1. Add implementation details above
    2. Fill in function headers
    3. Move public functions to beginning, statics to end
    4. Write comments for lines with "????"
    5. Fix logic in AlarmSetREL and AlarmSetABS not to use list size to check
       if element (not) found.
    6. Create ALARM_Shut routine
    7. Get rid of compilation warnings like:
        line 338: warning: Illegal combination of two pointers, when casting
                  struct _ALARM_ABS* to struct _ALARM_REL*
    8. ALARM_Test() is not declared in any header file.

  ===========================================================================
  VSS file:    $Workfile: alarm.c $    $Revision: 31 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 12:32p $    $Modtime: 3/28/04 10:35a $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/* project include files */
#include "xutils_common.h"
#include "xutils.h"
#include "xporting.h"
#include "tdate.h"
#include "xmwinit.h"
#include "xt_t048.h"
#include "pscser_common.h"

#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("ALARM", XUTL)

#if XDEBUG_CONFIG_COMPILE_LEVEL+1 > XDEBUG_LEVEL_NONE+1
extern XULONG		holding_thread;
extern XTIME		acquisition_time;
#endif


extern  XSTATUS XMW_ALARM_SetTicksAlarm(_in_ const XDURATION time_offset,_in_ MW_ALARM_CALLBACK *pCb_function,_out_ MW_ALARM_TAG *pAlarm_tag);
//extern  XSTATUS XMW_ALARM_Ticks_Cancel(_in_ MW_ALARM_TAG alarm_tag);
//extern  XSTATUS XMW_ALARM_Ticks_CancelAll(void);
//extern  XSTATUS XMW_ALARM_Ticks_Query(_in_ MW_ALARM_TAG alarm_tag,_out_ XDURATION *duration,_out_ MW_ALARM_CALLBACK **ppCb_function);


#define MULTI_THREAD

#ifdef MULTI_THREAD
#   define GET_SEM(x)		GetSem(x)
#   define RELEASE_SEM(x)	ReleaseSem(x)
#else
#   define GET_SEM(x)
#   define RELEASE_SEM(x)
#endif

#define  XELEMENTS(a)         (sizeof(a)/sizeof(*(a)))

#define LONG_MAX			(0x7fffffffL)
#define NUMTIMERS			(30) /*  declare this many relative and absolute alarms */
#define RETRYOERROR			(5)  /*  keep on trying to set the timer every N seconds */

#define MAX_LOCK_DEPTH		10
#define MIN_LOCK_DEPTH		0

typedef struct _INTERN_REL_TIMERS
{
	XBOOL		fired;
	ALARM_REL	*pRel_timer;     /* pointer to relative timer struct */
	ALARM_ABS	abs_timer;      /* an absolute equivalent */
	XLONG		hundreths_remaining;
} INTERN_REL_TIMERS ;

typedef enum E_ALARM_MSG_TYPE_ {
	E_ALARM_MSG_TYPE_ALARM_ASYNC = E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START,   /* Asynchronous Alarm expiry */
	E_ALARM_MSG_TYPE_TICKS_ALARM_ASYNC                                           /* Asynchronous ticks alarm expiry */

}E_ALARM_MSG_TYPE;

#define UNUSED_ARG(a) { (void)(a);}

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static INTERN_REL_TIMERS InternRelTimers[NUMTIMERS];

static void      *pSemaphore = NULL;

static XUSHORT   NextTimer = 0;
static ALARM_ABS *TimerPtrs[NUMTIMERS];

static ALARM_REL  AlarmRelByTicks;

/* These variables are used to create a clock based on timer expirations
   in case a real-time-clock is not yet available */

static XTIME AccumulatedTime = { 0, 0 };
static XLONG NextTimerMilli = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void EventHandler(MW_ALARM_TAG alarm_tag);
static void EventHandlerByTicks(MW_ALARM_TAG alarm_tag);

static void AsynchronousEventHandler(MW_ALARM_TAG alarm_tag);
#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__)
static void AsynchronousEventHandlerByTicks(MW_ALARM_TAG alarm_tag) ;
#endif

static XSTATUS ResetTimer(_in_out_ XSHORT *pLock_count);
static XSTATUS TimeDateGetCurrent(_out_ XTIME *pDate_time);
static XSTATUS AlarmSetREL(_in_     ALARM_REL *pTimer,
                           _in_out_ XSHORT    *pLock_count);
static XSTATUS AlarmSetABS(_in_     ALARM_ABS *pTimer,
                           _in_out_ XSHORT    *pLock_count);
static XSTATUS AlarmClearABS(_in_     ALARM_ABS *pTimer,
                             _in_out_ XSHORT    *pLock_count);
static XSTATUS AlarmClearREL(_in_     ALARM_REL *pTimer,
                             _in_out_ XSHORT    *pLock_count);




/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS ALARM_Init(void)
{
	XDEBUG_DEFINE_FUNC(ALARM_Init)

	XSTATUS status = X_OK;
    int     retval;

#ifdef MULTI_THREAD
	if ( !pSemaphore ) {

#ifndef SEM_DEBUG
	retval = X_NDS_OS_CreateSemaphore ( &pSemaphore, 1 );
#else
	retval = X_NDS_OS_CreateSemaphore ( &pSemaphore, 1, "ALARM::semHndl");
#endif /* SEM_DEBUG */

		if (retval != X_NDS_OS_STATUS_OK)
		 status = X_ERROR;
	}

#endif /* MULTI_THREAD */

	return (status);
}

/*===========================================================================*/
XSTATUS ALARM_Term(void)
{
	XDEBUG_DEFINE_FUNC(ALARM_Term)

	return (X_OK);
}

/*===========================================================================*/
XSTATUS ALARM_SetREL(_in_out_ ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetREL)

	XSHORT lock_count = 0;

	return (AlarmSetREL(pTimer, &lock_count));
}

/*===========================================================================*/
XSTATUS ALARM_SetRELByTicks(_in_out_ ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetRELByTicks)
	XSTATUS					status = XSTATUS_OK;

#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */

	static   MW_ALARM_TAG	Alarmtag;

	AlarmRelByTicks.milli		= (*pTimer).milli;
	AlarmRelByTicks.repeat		= (*pTimer).repeat;
	AlarmRelByTicks.timer_proc	= (*pTimer).timer_proc;
	AlarmRelByTicks.userdata	= (*pTimer).userdata;

	XDEBUG_EXTBEFORE_1(0u, "XMW_ALARM_SetTicksAlarm. ticks (milli):%d, callback:AsynchronousEventHandlerByTicks",
		AlarmRelByTicks.milli);

	status = XMW_ALARM_SetTicksAlarm(AlarmRelByTicks.milli, AsynchronousEventHandlerByTicks, &Alarmtag);

	XDEBUG_EXTAFTER_2(0u, "XMW_ALARM_SetTicksAlarm. alarm tag:%u, status:%d", Alarmtag, status);

#endif

	return	status;
}


/*===========================================================================*/
XSTATUS ALARM_SetABS(ALARM_ABS *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetABS)

	XSHORT	lock_count = 0;

	return (AlarmSetABS(pTimer, &lock_count));
}

/*===========================================================================*/
XSTATUS ALARM_ClearABS(ALARM_ABS *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_ClearABS)

	XSHORT	lock_count = 0;

	return (AlarmClearABS(pTimer, &lock_count));
}

/*===========================================================================*/
XSTATUS ALARM_ClearREL(ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_ClearREL)

	XSHORT	lock_count = 0;

	return (AlarmClearREL(pTimer, &lock_count));
}

/*===========================================================================*/
XSTATUS ALARM_ReceiveMessage(XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(ALARM_ReceiveMessage)

	XSTATUS status = XSTATUS_OK;

	switch((msg)->type)
	{
		case E_ALARM_MSG_TYPE_ALARM_ASYNC:
			EventHandler((MW_ALARM_TAG)msg->ALARM_MSG_TAG);
			break;

		case E_ALARM_MSG_TYPE_TICKS_ALARM_ASYNC:
			EventHandlerByTicks((MW_ALARM_TAG)msg->ALARM_MSG_TAG);
			break;

		default:
			XDEBUG_ASSERT_ZERO ("Unknown message type");
			break;
	}

	return status;
}

#ifdef MULTI_THREAD

/*---------------------------------------------------------------------------*/
static void GetSem(_in_out_ XSHORT *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pLock_count:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetSem)

	if (!(*pLock_count))
		X_NDS_OS_RequestSemaphore (pSemaphore);
	(*pLock_count)++;
	XDEBUG_ASSERT( *pLock_count <= MAX_LOCK_DEPTH);
}

/*---------------------------------------------------------------------------*/
static void ReleaseSem(_in_out_ XSHORT *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pLock_count:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ReleaseSem)

	(*pLock_count)--;
	XDEBUG_ASSERT( *pLock_count >= MIN_LOCK_DEPTH );
	if (!(*pLock_count))
		X_NDS_OS_ReleaseSemaphore (pSemaphore);
}

#endif /* MULTI_THREAD */

/*---------------------------------------------------------------------------*/
static XSTATUS AlarmRequestAlarm (_in_ XDURATION milli)
/*!<
  \Description:
  \Parameters:
      \- milli :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmRequestAlarm)

    XSTATUS              status = XSTATUS_OK;
    XDURATION            remaining_time = 0;
    MW_ALARM_CALLBACK    *Callback;
    static MW_ALARM_TAG  Alarmtag;

    /* Is the last timer set still running ? */
	XDEBUG_EXTBEFORE_1(0u, "XMW_ALARM_Query. alarm tag:%u", Alarmtag);

    status = XMW_ALARM_Query(Alarmtag, &remaining_time, &Callback);

	XDEBUG_EXTAFTER_2(0u, "XMW_ALARM_Query. remaining time:%u, status:%d", remaining_time, status);

    /* If the last timer set is still running and will expire at the same time
       as the one to be set, no need to set it */
    if (status == X_OK) {
        if ((remaining_time == milli) && (remaining_time != 0)) {
            /* The alarm is already set for this time */
            return (X_OK);
        }
    }

    if (milli != 0) {
        /* Even if the last timer set has expired, to insure that only one timer is
           set, a call to the cancel function is needed */
        /* The status is not checked in case of error due to Alarmtag not found */
        XDEBUG_EXTBEFORE_1(0u, "XMW_ALARM_Cancel. alarm tag:%u", Alarmtag);

		status = XMW_ALARM_Cancel(Alarmtag);

		XDEBUG_EXTAFTER_1(0u, "XMW_ALARM_Cancel. status:%d", status);

		XDEBUG_EXTBEFORE_1(0u, "XMW_ALARM_Set. ticks (milli):%d, callback:AsynchronousEventHandler", milli);

        status = XMW_ALARM_Set(milli, AsynchronousEventHandler, &Alarmtag);

		XDEBUG_EXTAFTER_2(0u, "XMW_ALARM_Set. alarm tag:%u, status:%d", Alarmtag, status);
    }

    NextTimerMilli = milli;

    return (status);
}

/*---------------------------------------------------------------------------*/
static XSTATUS TimeDateGetCurrent(_out_ XTIME *pDate_time)
/*!<
  \Description:
  \Parameters:
      \- pDate_time :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimeDateGetCurrent)

	XSTATUS status;

	status = TDATE_GetCurrent(pDate_time);

	/*	If we're unable to get the current time, send the AccumulatedTime
		instead so at least relative alarms will work */

	//if (status != X_OK)
	
	if (pDate_time->time == 0)/*CQ853572: Instead of checking xstatus we should check time value*/
		*pDate_time = AccumulatedTime;

	return (X_OK);
}

/*---------------------------------------------------------------------------*/
static XSTATUS AlarmRelProc(_in_ ALARM_ABS *pTimer)
/*!<
  \Description:
	A relative timer is implemented as an absolute timer that calls this callback.

	NOTE:
	The order of actions here is critical and tricky.

	If we clear the timer entry before the callback, how we will know if the callback
	function called CLEAR. We need to know this so as not to request repeating alarms.

	If we clear the entry after the callback, how we will know if the callback function
	SET it again. We need to know this since a reset alarm entry should not be cleared.

	The solution is to keep a flag "fired" that tells us if the requested alarm has
	fired. If the callback calls SET again, this flag will be reset and we will know
	not to clear the timer entry.
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmRelProc)

	ALARM_REL   *pRel;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t timerNum;
#else
    int         timerNum;
#endif
    XBOOL       cleared;
    XSHORT      lock_count = 0;

    GET_SEM(&lock_count);

#ifdef ENABLE_LP64_SUPPORT
       timerNum = (uintptr_t)pTimer->userdata;
#else
    timerNum = (int)pTimer->userdata;
#endif
    pRel = InternRelTimers[timerNum].pRel_timer;

    if (pRel) {

        InternRelTimers[timerNum].fired = XTRUE;

        /* Make sure there is no lock when we do the callback because otherwise
           callback calling ALARM functions would cause deadlock */

        RELEASE_SEM(&lock_count);
        XDEBUG_ASSERT (lock_count == 0);

        if(pRel->timer_proc !=0){
        	pRel->timer_proc(pRel);  
		}
		else {
			XDEBUG_ASSERT_ZERO("Timer instance contains NULL pointer for callback function!!!!\n");
		}


        GET_SEM(&lock_count);

        /* note if the callback cleared the timer */
        cleared = (XBOOL)(InternRelTimers[timerNum].pRel_timer == XNULL);

        /* if it wasn't reset, clear it now */
        if ( pRel == InternRelTimers[timerNum].pRel_timer && InternRelTimers[timerNum].fired )
            InternRelTimers[timerNum].pRel_timer = XNULL;

        if ( !cleared && pRel->repeat )
            AlarmSetREL(pRel, &lock_count);
    }

    RELEASE_SEM(&lock_count);

    return (X_OK);
}

/*---------------------------------------------------------------------------*/
static XSTATUS AlarmSetREL(_in_     ALARM_REL *pTimer,
                           _in_out_ XSHORT    *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pTimer :
      \- pLock_count :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmSetREL)

	XSTATUS     status = X_OK;
	ALARM_ABS   *pAbs;
	XTIME  first = {0,0};
	int         i;

#ifdef XUTILS_CONFIG_ALARM_DEBUG_ON
   int number_of_used_timers=0;
#endif /* XUTILS_CONFIG_ALARM_DEBUG_ON */

    GET_SEM(pLock_count);

#ifdef XUTILS_CONFIG_ALARM_DEBUG_ON
    for (i = 0; i < (int)XELEMENTS(InternRelTimers); i++)
        if (InternRelTimers[i].pRel_timer)
            number_of_used_timers++;
    XDEBUG_HIGH_REPORT_2(0u, "The number of used alarms(REL):%d , total alarms:%d",number_of_used_timers,NUMTIMERS);
#endif /* XUTILS_CONFIG_ALARM_DEBUG_ON */


    /*  if this timer is currently set, use it */
    for (i = 0; i < (int)(XELEMENTS(InternRelTimers)); i++) {
        if (InternRelTimers[i].pRel_timer == pTimer)
            break;
    }

    /* find a free rel timer slot */
    if (i >= (int)XELEMENTS(InternRelTimers)) {
        for (i = 0; i < (int)XELEMENTS(InternRelTimers); i++) {
            if (!InternRelTimers[i].pRel_timer)
                break;
        }
    }

    /*  Can't find a rel timer slot? */
    if (i >= (int)XELEMENTS(InternRelTimers))
    {
        XDEBUG_ASSERT_ZERO("NO MORE TIMER SLOT!!!");
        status = X_ERROR;
    }

    if (status == X_OK) {

        status = TimeDateGetCurrent (&first);
        first = TDATE_Add(first, pTimer->milli);

        InternRelTimers[i].fired = XFALSE;
        InternRelTimers[i].pRel_timer = pTimer;

        pAbs = &(InternRelTimers[i].abs_timer);
        pAbs->timer_proc = AlarmRelProc;
        pAbs->time = first;
        pAbs->userdata = (void *)i;

        status = AlarmSetABS(pAbs, pLock_count);
    }

    RELEASE_SEM(pLock_count);

    return (status);
}

/*---------------------------------------------------------------------------*/
static XSTATUS AlarmClearREL(_in_     ALARM_REL *pTimer,
                             _in_out_ XSHORT    *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pTimer :
      \- pLock_count :
  \Returns:
\*---------------------------------------------------------------------------*/
{
     XDEBUG_DEFINE_FUNC(AlarmClearREL)

    int     i;
    int     rel_index = -1;
    XSTATUS status = X_OK;

    GET_SEM(pLock_count);

    /* find the relative slot for this timer */

    for (i = 0; i < (int)XELEMENTS(InternRelTimers); i++) {
        if (InternRelTimers[i].pRel_timer == pTimer) {
            InternRelTimers[i].pRel_timer = XNULL;
            rel_index = i;
            break;
        }
    }

    /* find the absolute slot for this timer */

    if (rel_index >= 0) {
        for (i = 0; i < (int)XELEMENTS(TimerPtrs); i++) {
            if (TimerPtrs[i] == &(InternRelTimers[rel_index].abs_timer)) {
                TimerPtrs[i] = XNULL;
                status = ResetTimer(pLock_count);
                break;
            }
        }
    }

    RELEASE_SEM(pLock_count);

    return (status);
}

/*---------------------------------------------------------------------------*/
static XSTATUS ResetTimer(_in_out_ XSHORT *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pLock_count :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ResetTimer)

	XUSHORT     i;
    XBOOL       is_primed = XFALSE;
    XTIME  earliest = {0, 0}, current={0,0};/*CQ853572*/
    XLONG       diff;
    XLONG       hundreths = 0;

    GET_SEM(pLock_count);

    for (i = 0; i < XELEMENTS(TimerPtrs); i++) {
        if (TimerPtrs[i]) {
            /*  ignore the warning, since earliest isn't used unless */
            /*  primed == TRUE, and then earliest is set */

            if (!is_primed || (TDATE_Compare(earliest, TimerPtrs[i]->time) > 0) ) {
                is_primed = XTRUE;
                NextTimer = i;
                earliest = TimerPtrs[i]->time;
            }
        }
    }

    if (is_primed) {

        /*  yes primed - i.e. there are absolute time alarms requested */
        /*  but if we can't get current time, set an alarm for */
        /*  RETRYOERROR seconds so we can try again then */

        if (TimeDateGetCurrent (&current) != X_OK)
            hundreths = RETRYOERROR * 100;
        else {

            diff = TDATE_Diff(earliest, current);

            if (diff < 0)
                diff = 0;

            hundreths = min(diff, LONG_MAX / 100) / 10;
        }
    }   /*  yes primed */

    /*  if nothing happening, use 0 which turns off alarms */

    if ( !is_primed )
        hundreths = 0;
    else
        hundreths = max(1, hundreths);

    AlarmRequestAlarm (hundreths * 10);

    RELEASE_SEM(pLock_count);

    return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS AlarmSetABS(_in_     ALARM_ABS *pTimer,
                           _in_out_ XSHORT    *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pTimer :
      \- pLock_count :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmSetABS)

	XUSHORT i;
    XSTATUS status = X_OK;
    XBOOL   isTimerSet = XFALSE;

#ifdef XUTILS_CONFIG_ALARM_DEBUG_ON
   int number_of_used_timers=0;
#endif /* XUTILS_CONFIG_ALARM_DEBUG_ON */

    GET_SEM(pLock_count);

#ifdef XUTILS_CONFIG_ALARM_DEBUG_ON
    for (i = 0; i < XELEMENTS(TimerPtrs); i++)
        if (TimerPtrs[i])
            number_of_used_timers++;
    XDEBUG_HIGH_REPORT_2(0u, "The number of used alarms(ABS):%d , total alarms:%d",number_of_used_timers,NUMTIMERS);
#endif /* XUTILS_CONFIG_ALARM_DEBUG_ON */


    /*  If this timer is currently set, use it */
    for (i = 0; i < XELEMENTS(TimerPtrs); i++)
        if (TimerPtrs[i] == pTimer) {
            isTimerSet = XTRUE;
            break;
        }

    /*  If not, just find an empty timer slot */
    if ( !isTimerSet )
        for (i = 0; i < XELEMENTS(TimerPtrs); i++)
            if (!TimerPtrs[i])
                break;

    /*  Can't find a timer slot? */
    if (i >= XELEMENTS(TimerPtrs))
    {
        XDEBUG_ASSERT_ZERO("NO MORE TIMER SLOT!!!");
        status = X_ERROR;
    }

    if (status == X_OK) {
        TimerPtrs[i] = pTimer;
        status = ResetTimer(pLock_count);
    }
    RELEASE_SEM(pLock_count);

    return status;
}

/*---------------------------------------------------------------------------*/
static XSTATUS AlarmClearABS(_in_     ALARM_ABS *pTimer,
                             _in_out_ XSHORT    *pLock_count)
/*!<
  \Description:
  \Parameters:
      \- pTimer :
      \- pLock_count :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmClearABS)

	XUSHORT i;
    XSTATUS status = X_ERROR;

    GET_SEM(pLock_count);

    for (i = 0; i < XELEMENTS(TimerPtrs); i++) {
        if (TimerPtrs[i] == pTimer) {
            TimerPtrs[i] = XNULL;
            status = ResetTimer(pLock_count);
            break;
        }
    }

    RELEASE_SEM(pLock_count);

    return status;
}

/*---------------------------------------------------------------------------*/
static void EventHandlerByTicks(MW_ALARM_TAG alarm_tag)
/*!<
  \Description: Callback Function Synchronous -by ticks (PSC Context).
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(EventHandlerByTicks)

	UNUSED_ARG(alarm_tag)

	XDEBUG_LOW_REPORT_0(0u, "Recieved EventHandlerByTicks\n");
	AlarmRelByTicks.timer_proc(NULL);
	if(AlarmRelByTicks.repeat)
	{
		ALARM_SetRELByTicks(&AlarmRelByTicks);
	}
}


/*---------------------------------------------------------------------------*/
static void EventHandler(MW_ALARM_TAG alarm_tag)
/*!<
  \Description: Callback Function Synchronous (PSC Context)
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(EventHandler)

    XSHORT      lock_count = 0;
    ALARM_ABS   *pNextTimer;
    XTIME  now={0,0};/*CQ853572*/

	UNUSED_ARG(alarm_tag)

	GET_SEM (&lock_count);

    /* keep track of the total time of alarm periods. This will be used as
       a TOD clock in case the real TOD clock is not yet avalable */

    AccumulatedTime = TDATE_Add( AccumulatedTime, NextTimerMilli);

    /* get a pointer to the timer structure we were expecting */

    pNextTimer = TimerPtrs[NextTimer];

    /* make sure it hasn't been canceled */
    if (pNextTimer) {
        /*  make sure that the time has actually arrived */

        TimeDateGetCurrent(&now);

        if (TDATE_Diff(pNextTimer->time, now) <= 0) {
            /*  the timer_proc may reset the timer, so first clear it */
            TimerPtrs[NextTimer] = XNULL;

            /* make sure there is no lock when we do the callback because otherwise
               callback calling ALARM functions would cause deadlock */
            RELEASE_SEM(&lock_count);
            XDEBUG_ASSERT (lock_count == 0);

            pNextTimer->timer_proc(pNextTimer);/*nothing to do with the return value*/

            GET_SEM(&lock_count);
        }
    }

    ResetTimer(&lock_count);

    RELEASE_SEM(&lock_count);
}

#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__)

/*---------------------------------------------------------------------------*/
static void AsynchronousEventHandlerByTicks(MW_ALARM_TAG alarm_tag)
/*!<
	\Description:   Callback Function ASynchronous calculate by ticks (Not in PSC Context)
	\Parameters:
		\- void :
	\Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AsynchronousEventHandlerByTicks)

	XMSG	msg;
	XTIME	now;

	TDATE_GetCurrent(&now);
	XDEBUG_LOW_REPORT_1(0u, "Recieved alarms by ticks, time=%d\n",now.time);

	msg.XCLASS = XUTILS_MSG_CLASS;
	msg.XTYPE = E_ALARM_MSG_TYPE_TICKS_ALARM_ASYNC;
	msg.ALARM_MSG_TAG = (XLONG)alarm_tag;

	XUTIL_SendMessage(&msg);
}
#endif

/*---------------------------------------------------------------------------*/
static void AsynchronousEventHandler(MW_ALARM_TAG alarm_tag)
/*!<
  \Description:   Callback Function ASynchronous (Not in PSC Context)
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AsynchronousEventHandler)

	XMSG msg;

#if XDEBUG_CONFIG_COMPILE_LEVEL+1 > XDEBUG_LEVEL_NONE+1
	{
		XTIME now;
		if (holding_thread != 0xffffffff)
		{
			TDATE_GetCurrent(&now);
			XDEBUG_LOW_REPORT_3(0u, "thread 0x%x took catalog sem at time %d now its", holding_thread, acquisition_time.time, now.time); 
			if (now.time-acquisition_time.time > 3)
				XDEBUG_ERROR_1(0u, "catalog semaphore was not released for over 3 seconds by thread %d", holding_thread);
		}

	}
#endif
	msg.XCLASS = XUTILS_MSG_CLASS;
	msg.XTYPE = E_ALARM_MSG_TYPE_ALARM_ASYNC;
	msg.ALARM_MSG_TAG = (XLONG)alarm_tag;

	XUTIL_SendMessage(&msg);

}

/*****************************************************************************/
#ifdef MODULE_TEST

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _alarm_info {
	XBOOL	requested;
	XULONG	milli;
	XSHORT	offset;
	XTIME	time_requested;
	XTIME	time_arrived;
} ALARM_INFO;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static ALARM_REL	Alarms[5];
static ALARM_INFO	AlarmInfo[5];


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*----------------------------------------------- ----------------------------*/
static XSTATUS AlarmTestCallback(_in_ ALARM_REL *pTimer)
/*!<
  \Description:
  \Parameters:
      \- pTimer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmTestCallback)

	ALARM_INFO  *pInfo;
	XTIME  time;
	XLONG       diff;
	int         i;

	i = (int)(pTimer->userdata);
	pInfo = AlarmInfo + i;
	TDATE_GetCurrent(&time);

	if (timer->milli > 1000)
		XDEBUG_HIGH_REPORT_2(0u, "[%d]=%d milli\n", i, pTimer->milli);

	info->requested = XFALSE;

	return (X_OK);
}

/*---------------------------------------------------------------------------*/
static void doAlarmStuff(_in_ int i)
/*!<
  \Description:
  \Parameters:
      \- i :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(doAlarmStuff)

	ALARM_REL   *pRel;
    ALARM_INFO  *pInfo;
    XTIME  time;
    XLONG       diff;

    pRel = Alarms + i;
    pInfo = AlarmInfo + i;
    TDATE_GetCurrent(&time);

    if (pInfo->requested) {
        diff = TDATE_Diff(time, pInfo->time_requested);
        if (diff < 100) {
            ALARM_ClearREL (pRel);
            pInfo->requested = XFALSE;
        }
    }
    else {
        if (pInfo->milli == 0) {
            pInfo->milli = 1000 * i;
            pInfo->offset = i * 10;
        }

        if (pInfo->milli + pInfo->offset < 100) {
            pInfo->offset = pInfo->offset * -1;
        }

        if (pInfo->milli + pInfo->offset > 5000) {
            pInfo->offset = pInfo->offset * -1;
        }

        pInfo->milli += pInfo->offset;
        pInfo->requested = XTRUE;
        TDATE_GetCurrent( &pInfo->time_requested );
        pRel->userdata   = (void *)i;
        pRel->milli      = pInfo->milli;
        pRel->repeat     = XFALSE;
        pRel->timer_proc = AlarmTestCallback;
        ALARM_SetREL( pRel );
    }

    // sleep for a second
    X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
}

/*---------------------------------------------------------------------------*/
static void Thread1(void *_data)
/*!<
  \Description:
  \Parameters:
      \- _data :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Thread1)

	for (;;) {
        doAlarmStuff (1);
    }
}

/*---------------------------------------------------------------------------*/
static void Thread2(void *_data)
/*!<
  \Description:
  \Parameters:
      \- _data :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Thread2)

	for (;;)
        doAlarmStuff (2);
}

/*---------------------------------------------------------------------------*/
static void Thread3(void *_data)
/*!<
  \Description:
  \Parameters:
      \- _data :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("Thread3")

	for (;;)
        doAlarmStuff (3);
}

static void Thread4(void *_data)
{
	XDEBUG_DEFINE_FUNC("Thread4")

	ALARM_REL	*pRel;
    ALARM_INFO	*pInfo;
    XTIME	time;
    XLONG	diff;

    pRel = Alarms + 4;
    info = AlarmInfo + 4;

    for (;;) {
        pRel->userdata   = (void *)4;
        pRel->milli      = 1000;
        pRel->repeat     = XFALSE;
        pRel->timer_proc = AlarmTestCallback;
        ALARM_SetREL(pRel);
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec () / 10);
        ALARM_ClearREL(pRel);
    }
}

/*---------------------------------------------------------------------------*/
static XSTATUS StartTestThreads()
/*!<
  \Description:
  \Parameters:
      \-  :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StartTestThreads)

	XSTATUS status;
    XULONG	process_handle;

    status = X_NDS_OS_CreateProcess (
                 "Test Thread 1",
                 Thread1,
                 X_NDS_OS_PRIORITY_01,
                 10000,
                 0,
                 0,
                 &process_handle);

    status = X_NDS_OS_CreateProcess (
                 "Test Thread 2",
                 Thread2,
                 X_NDS_OS_PRIORITY_01,
                 10000,
                 0,
                 0,
                 &process_handle);

    status = X_NDS_OS_CreateProcess (
                 "Test Thread 3",
                 Thread3,
                 X_NDS_OS_PRIORITY_01,
                 10000,
                 0,
                 0,
                 &process_handle);

    status = X_NDS_OS_CreateProcess (
                 "Test Thread 4",
                 Thread4,
                 X_NDS_OS_PRIORITY_01,
                 10000,
                 0,
                 0,
                 &process_handle);

    return (status);
}

/*===========================================================================*/
void ALARM_Test()
{
	XDEBUG_DEFINE_FUNC(ALARM_Test)

	StartTestThreads();
}

#endif  /* MODULE_TEST */

