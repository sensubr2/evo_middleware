
/* *************************************************************************************************************************
 *
 *  Copyright (c) 2011  : NDS France
 *
 *  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without whose prior written permission its contents must not be
 *  published, adapted or reproduced in any form or disclosed or issued to any third party.
 *
 * *************************************************************************************************************************
 *
 *  Project Name		   : Fusion Home Network Media Services
 *  Task/Module Name	   : UPnP TimerThread re_work
 *  File Name			   : NDS_TimerThread.c
 *  Author				   : ADE
 *	Comment				   : Default behaviour will allow to use SYSTEMALARM instead of using a thread to handle alarms.
 *					   		Overloading the Project makefile with "TIMERTHREAD_CODE_ORIGIN" will allow to use the original code.
 * *********************************************************************************************************************** */

#include "osport.h"
LINT_ERRORS_ONLY /* Exclude function with variable number of arguments (due to legacy code) from lint checking */
#include "TimerThread.h"
LINT_RESTORE

/* NDS: CQ948668: start */

#ifndef TIMERTHREAD_CODE_ORIGIN
#define INVALID_EVENT_IDENT -101 


#define MAX_SSDP_REGISTERED_ALARM 50

static TimerEvent * NDS_CreateTimerEvent( const ThreadPoolJob * const job, Duration persistent, time_t eventTime, int id );


#ifdef ENABLE_LP64_SUPPORT
static void NDS_TimerThreadSchedule_cb(osport_alarm_hdl_t handle,void * user_data_handle);
static void NDS_TimerThreadSchedule_cb(osport_alarm_hdl_t handle,void * user_data_handle)
#else
static void NDS_TimerThreadSchedule_cb(osport_alarm_hdl_t handle,uint32_t user_data_handle);

static void NDS_TimerThreadSchedule_cb(osport_alarm_hdl_t handle,uint32_t user_data_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
	TimerThread *timer = (TimerThread *)user_data_handle;
    ListNode *node = NULL;
    TimerEvent *l_timer_event = NULL;
    int found = 0, l_ret = 0;

    UPNP_LOG_FN_ENTRY("NDS_TimerThreadSchedule_cb");


    /* following handle, we need to retrieve the proper node */
    TimerLock();
    node = ListHead( &timer->eventQ );
    while( node != NULL )
    {
        l_timer_event = ( TimerEvent * ) node->item;
        /* found the node to be added in threadpool */
        if(l_timer_event->timer_handle == handle)
        {
            found = 1;
            /* if SSDP job alarm, decrease the counter */
            if(l_timer_event->job.priority == LOW_PRIORITY)
            {
                timer->ssdpAlarmCounter--;
            }
            /* remove the alarm from the list while the list is locked */
            (void)ListDelNode( &timer->eventQ, node, 0 );
            break;
        }
        node = ListNext( &timer->eventQ, node );
    }

    TimerUnlock();

    if(found == 0)
    {
        UPNP_LOG_WARN(("can't find the alarm node to be scheduled "));
        goto end;
    }

    if( l_timer_event->persistent )
    {
        /* ADE: no persistent job scheduled using TimerThreadSchedule in UPNP for the moment */
    	l_ret = ThreadPoolAddPersistent( timer->tp, &l_timer_event->job,
                                 &l_timer_event->id );
    }
    else
    {
    	l_ret = ThreadPoolAdd( timer->tp, &l_timer_event->job, &l_timer_event->id );
    }

    /* failed to add the job in queue */
	if(l_ret != UPNP_E_SUCCESS)
	{
        UPNP_LOG_WARN(("can't add job in queue, failed with %d", l_ret));
        /* check if free_func and args were set */
        if( (l_timer_event->job.free_func != NULL) && (l_timer_event->job.arg != NULL) )
        {
        	/* free the allocated memory */
        	l_timer_event->job.free_func(l_timer_event->job.arg);
        }
	}

    (void)free(l_timer_event);


end:

	UPNP_LOG_RETURN(("<- NDS_TimerThreadSchedule_cb"));
	return;
}
/* NDS: CQ948668: end */

/* NDS: CQ948668: start */
int NDS_TimerThreadShutdown(TimerThread *timer)
{
    ListNode *tempNode = NULL;

    UPNP_LOG_FN_ENTRY("NDS_TimerThreadShutdown");

#ifdef DEBUG
    if( timer == NULL ) {
        return EINVAL;
    }
#endif

    TimerLock();
    tempNode = ListHead( &timer->eventQ );

    /* Delete nodes in Q. Call registered free function on argument. */
    while( tempNode != NULL )
    {
        TimerEvent *temp = ( TimerEvent * ) tempNode->item;

        /* remove the alarm from the list */
        (void)ListDelNode( &timer->eventQ, tempNode, 0 );

        TimerUnlock();

        if(temp->timer_handle != OSPORT_ALARM_ILLEGAL)
        {
            (void)osport_alarm_cancel(temp->timer_handle);
        }

        if( temp->job.free_func )
        {
            temp->job.free_func( temp->job.arg );
        }
        (void)free( temp );

        TimerLock();
        /* get the head again as the list may have changed */
        tempNode = ListHead( &timer->eventQ );
    }

    (void)ListDestroy( &timer->eventQ, 0 );

    TimerUnlock();

    (void)osport_alarm_term();

    UPNP_LOG_FN_EXIT(0);
    return 0;
}
/* NDS: CQ948668: end */

/* NDS: CQ948668: start */
int NDS_TimerThreadInit(TimerThread *timer, ThreadPool *tp)
{

    int rc = 0;
    SYSTEM_STATUS l_ret = SYSTEMALARM_STATUS_OK;

    UPNP_LOG_FN_ENTRY("NDS_TimerThreadInit");


#ifdef DEBUG
    if( ( timer == NULL ) || ( tp == NULL ) ) {
        return EINVAL;
    }
#endif

    rc += osport_mutex_init( &timer->mutex, NULL , g_UPNP_context);

    assert( rc == 0 );

    rc += osport_mutex_lock( &timer->mutex );
    assert( rc == 0 );

    timer->shutdown = 0;
    timer->tp = tp;
    timer->lastEventId = 0;
    timer->ssdpAlarmCounter = 0;
    rc += ListInit( &timer->eventQ, NULL, NULL );

    assert( rc == 0 );

    if( rc != 0 )
    {
        rc = EAGAIN;
    }
    else
    {
    	l_ret = osport_alarm_init();
    }

    (void)osport_mutex_unlock( &timer->mutex );

    if( (rc != 0) || (!SYSTEM_STATUS_IS_OK(l_ret)) )
    {
        (void)osport_mutex_destroy( &timer->mutex );
        (void)ListDestroy( &timer->eventQ, 0 );
    }

    UPNP_LOG_FN_EXIT(rc);
    return rc;
}
/* NDS: CQ948668: end */

/* NDS: CQ948668: start */
int NDS_TimerThreadSchedule( TimerThread *timer, time_t timeout, TimeoutType type,
                     const ThreadPoolJob * job, Duration duration, int *id )
{

    int rc = INVALID_EVENT_IDENT;
    int tempId = 0;
    SYSTEM_STATUS l_ret = SYSTEMALARM_STATUS_OK;

    ListNode *tempNode = NULL;
    TimerEvent *newEvent = NULL;

	UPNP_LOG_FN_ENTRY("NDS_TimerThreadSchedule");

	
#ifdef DEBUG
    if( ( timer == NULL ) || ( job == NULL ) ) {
        return EINVAL;
    }
#endif

    if( id == NULL )
    {
        id = &tempId;
    }

    ( *id ) = INVALID_EVENT_IDENT;

    /* lock access to the timer events until newEvent has been created */
    TimerLock();

    /* NDS: CQ1203904: start */
    /* all SSDP MSEARCH response timers are LOW_PRIORITY and need to be limited */
    /* even when added to threadpool job queue, task is low priority */
    if( (timer->ssdpAlarmCounter >= MAX_SSDP_REGISTERED_ALARM) && (job->priority == LOW_PRIORITY) )
    {
        UPNP_LOG_WARN(("SSDP alarm queue is full, can't process another one !"));
        /* unlock timers here as the end label doesn't */
        TimerUnlock();
        goto end;
    }
    /* NDS: CQ1203904: end */

    newEvent = NDS_CreateTimerEvent( job, duration, timeout, timer->lastEventId );
    if(newEvent == NULL)
    {
        UPNP_LOG_ERROR(("can't allocate timer event"));
        /* unlock timers here as the end label doesn't */
        TimerUnlock();
        goto end;
    }

    /* increment the last event id which will be used by the next timer */
    timer->lastEventId++;

    /* unlock timers before setting the system alarm timeout */
    TimerUnlock();

	/* fills in timer info before registering */
	newEvent->timer_info.is_absolute = 0;
	newEvent->timer_info.alarm_data.rel_info.timeout = (SYSTEMTIME_TIMEDATE) ( ((uint32_t)timeout) * 1000U);
	newEvent->timer_info.alarm_data.rel_info.callback = NDS_TimerThreadSchedule_cb;
	newEvent->timer_info.alarm_data.rel_info.is_repeating = 0;
	/* point on the timer structure to use the timer mutex and eventQ */
#ifdef ENABLE_LP64_SUPPORT
    newEvent->timer_info.alarm_data.rel_info.user_data = (void *)timer;
#else
	newEvent->timer_info.alarm_data.rel_info.user_data = (uint32_t)timer;
#endif /* ENABLE_LP64_SUPPORT */

	/* add the alarm with its callback and data */
	l_ret = osport_alarm_set( &newEvent->timer_info, &newEvent->timer_handle);
	if(!SYSTEM_STATUS_IS_OK(l_ret))
	{
	    UPNP_LOG_WARN(("failed to register an alarm in TimerThread !"));
        (void)free(newEvent);
        goto end;
    }

    /* lock access to the timer events before adding to the queue */
    TimerLock();

    /* add to the end of Q. */
	if( (tempNode = ListAddTail( &timer->eventQ, newEvent )) == NULL )
	{
	    UPNP_LOG_ERROR(("failed to add AlarmEvent %#x", newEvent));
	    /* unlock timers here as the end label doesn't */
	    TimerUnlock();
	    /* NDS: CQ1203904: start */
        /* memory trouble, clean memory */
        (void)osport_alarm_cancel(newEvent->timer_handle);
        (void)free(newEvent);
        /* NDS: CQ1203904: end */
        goto end;
    }

    /* NDS: CQ1203904: start */
	/* all SSDP MSEARCH response timers are LOW_PRIORITY and need to be limited */
	if(job->priority == LOW_PRIORITY)
    {
	    timer->ssdpAlarmCounter++;
    }
    /* NDS: CQ1203904: end */

	TimerUnlock();

    ( *id ) = newEvent->id;

    rc = 0;

end:
    UPNP_LOG_FN_EXIT(rc);
    return rc;

}
/* NDS: CQ948668: end */


/* NDS: CQ948668: start */
int NDS_TimerThreadRemove( TimerThread *timer, int id, ThreadPoolJob * out )
{
    int rc = INVALID_EVENT_IDENT;
    int found = 0;
    ListNode *tempNode = NULL;
    TimerEvent *temp = NULL;

    UPNP_LOG_FN_ENTRY("NDS_TimerThreadRemove");

#ifdef DEBUG
    if( timer == NULL ) {
        return EINVAL;
    }
#endif

    TimerLock();

    tempNode = ListHead( &timer->eventQ );

    while( tempNode != NULL )
    {
        temp = ( TimerEvent * ) tempNode->item;
        if( temp->id == id )
        {
            found = 1;
            if(temp->job.priority == LOW_PRIORITY)
            {
                timer->ssdpAlarmCounter--;
            }
            /* remove the alarm from the list */
            (void)ListDelNode( &timer->eventQ, tempNode, 0 );
            break;
        }
        tempNode = ListNext( &timer->eventQ, tempNode );
    }
    
    TimerUnlock();


    if(found == 1)
    {
        (void)osport_alarm_cancel(temp->timer_handle);

        if( out != NULL )
        {
            ( *out ) = temp->job;
        }

        (void)free(temp);

        rc = 0;
    }

    UPNP_LOG_FN_EXIT(rc);
    return rc;
}

/* NDS: CQ948668: end */


static TimerEvent * NDS_CreateTimerEvent( const ThreadPoolJob * const job, Duration persistent, time_t eventTime, int id )
{
    TimerEvent *temp = NULL;

    DIAG_DECLARE_FUNCTION("NDS_TimerThreadRemove");


    temp = ( TimerEvent * ) malloc( sizeof(TimerEvent));
    if( temp == NULL )
    {
	    UPNP_LOG_ERROR(("failed to allocate a timer event!"));
        return temp;
    }
    temp->job = ( *job );
    temp->persistent = persistent;
    temp->eventTime = eventTime;
    temp->id = id;

    return temp;
}

#endif

