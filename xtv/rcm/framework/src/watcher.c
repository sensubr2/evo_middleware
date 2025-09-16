/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
  Watchers are built over the FW E_RCM_VIEW_JOBS_FOR_WATCHER view. 
  The Watcher uses absolute timer in order to notify its client X seconds before
  the next POI.
  The Wathcer's callback (as opposed to it's client's callback) is called by 
  the Timer module X seconds before the next relevant POI, after which the Watcher 
  sends a self message in order to change the working task from the Timer's one.
  In addition, the Watchers register a listener to the OBC to get notifications 
  of changes in its view.

  The algorithm for Timer notifications (After the self message) is:
	1. Call the Watcher's client's callback (Ignore this step if the Watcher 
	   does not have a registered client).
    2. Refresh the Watcher's view.
	3. Start a timer for the next event in the view (Ignore this step if view 
	   is empty).

  The algorithm for Listener notifications:
	1. If a E_OBC_LISTENER_EVENT_ITEM_REMOVED notification has arrived, timer 
	   is stopped.
	2. If a E_OBC_LISTENER_EVENT_ITEM_ADDED notification has arrived, go to 
	   the algorithm for Timer notifications.	
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdlib.h> /* for qsort */

/* project include files */
#include "xdebug_ng.h"
#include "watcher.h"
#include "observed_container.h"
#include "views_manager.h"
#include "contexts_manager.h"
#include "job.h"
#include "tdate.h"
#include "type2str.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("watcher.c", RCM)
#define XTVSER_MSG_CLASS					256 /* XTV services message class */

#define MSG_INFO_P_WATCHER			info.l[0]
#define MSG_INFO_JOB_HANDLE			info.l[1]

#define	MAX_POIS_FOR_JOB			(2)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Array of created Watchers */
WATCHER	WATCHER_Instances[MAX_WATCHERS];
/* Number of watchers in the Watcher's array */
static  WATCHER_ID NumInstances = 0;
/* Boolean flag denoting whether system time can be used. Watchers are invalid
whilst system time is unavailable. */
static	int MW_tuned = 0;
/* Default OBC of the real context */
static	OBC DefaultOBC = XNULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC	XSTATUS	StartWatcher(
							 _in_	WATCHER		*p_this);	

/*PRVFUNC*/	XSTATUS	WatcherTimerCallback(	
							_in_	struct _ALARM_ABS *p_timer);

PRVFUNC XSTATUS Watcher_ReceiveMsg(
						   _in_ XMSG *p_msg);

PRVFUNC void WATCHER_ObcNotification(
					_in_ OBC_LISTENER_MESSAGE	*p_message,
					_in_ void					*p_data);	

PRVFUNC XSTATUS SortPOIs(_in_out_  POI		**p_poi_list,
						 _in_	   int		list_len);
						
PRVFUNC	XSTATUS	GetComingPoiTime(
						_in_	WATCHER				*p_this,
						_in_	XRCM_JOB_HANDLE		job_handle,
						_out_	XULONG				*p_poi_time);

PRVFUNC int ComparePOI (_in_ const void *element1,
                        _in_ const void *element2);

PRVFUNC void WATCHER_ClearTimer(_in_	WATCHER				*p_this);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void WATCHER_MW_Tuned(void)
{
	XDEBUG_DEFINE_FUNC(WATCHER_MW_Tuned)

	XSTATUS stat = X_OK;

	if(MW_tuned == 0)
	{
		int i;

		MW_tuned = 1;

		for(i = 0 ; i < NumInstances ; ++i)
		{
			stat = StartWatcher(&WATCHER_Instances[i]);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;

	return;
}

/*===========================================================================*/
PUBFUNC XSTATUS	WATCHER_Create(
					_in_	int							x_seconds_before,
					_out_	WATCHER_ID					*p_watcher_id)
{
	XDEBUG_DEFINE_FUNC(WATCHER_Create)
	
	XSTATUS					stat;
	OBC_LISTENER_HANDLE		listener_handle;

	/* under assumption that creation is made within the default context */
	if(DefaultOBC == XNULL)
	{
		stat = RCM_CONTEXT_GetCurrentOBC(&DefaultOBC);
		XERR_OK_AB(stat);
	}

	WATCHER_Instances[NumInstances].x_seconds_before = x_seconds_before;
	WATCHER_Instances[NumInstances].id = NumInstances;
	WATCHER_Instances[NumInstances].client_callback = XNULL;
	WATCHER_Instances[NumInstances].is_timer_set = XFALSE;
	
	/* Register a message client */
	stat = RCM_RegisterIoClient(Watcher_ReceiveMsg);
	XERR_OK_AB(stat);

	/* Set the returned parameter. */
	*p_watcher_id = NumInstances;

	/* Get view reference*/
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_JOBS_FOR_WATCHER,
		&WATCHER_Instances[NumInstances].p_view_ref);
	XERR_OK_AB(stat);

	stat = OBC_View_Enable(WATCHER_Instances[NumInstances].p_view_ref->view,
		DefaultOBC, XNULL, XNULL);
	XERR_OK_AB(stat);
	/* Register a callback in OBC in order to get notifications when the view
	is updated.*/
	stat = OBC_View_AddListener(
		DefaultOBC, 
		WATCHER_Instances[NumInstances].p_view_ref->view,
		WATCHER_ObcNotification, 
		&WATCHER_Instances[NumInstances], 
		&listener_handle);
	XERR_OK_AB(stat);
	
	/*starts the watcher if system is ready */
	if(MW_tuned)
	{
		stat = StartWatcher(&WATCHER_Instances[NumInstances]);
		XERR_OK_AB(stat);	
	}

	/* Advance number of instances. */
	++NumInstances;
	
	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC	XSTATUS WATCHER_RegisterClient(
					_in_	WATCHER_ID						watcher_id,
					_in_	WATCHER_CLIENT_CALLBACK		client_callback)
{
	XDEBUG_DEFINE_FUNC(WATCHER_RegisterClient)

	XSTATUS	 stat = X_OK;

	WATCHER_Instances[watcher_id].client_callback = client_callback;

	/*starts the watcher if system is ready and timer is currently not set */
	if ((MW_tuned) && (WATCHER_Instances[watcher_id].is_timer_set == XFALSE))
	{
		stat = StartWatcher(&WATCHER_Instances[watcher_id]);
		XERR_OK_AB(stat);	
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC	void WATCHER_UnRegisterClient(
					_in_	WATCHER_ID						watcher_id)
{

	WATCHER_Instances[watcher_id].client_callback = XNULL;

	/* Since each watcher has at most one client, when the client unregisters
	the instance of the watcher should be terminated.
	*/
#ifdef RCM_PATCHES
	/* current watcher implementation doesn't support multiple watchers 
	i.e. create function should have a loop over MAX_WATCHERS and find free watcher etc..
	If we want to upgrade the watcher we should go over all its code again.*/
#endif
	--NumInstances;

	/* stop the timer */
	WATCHER_ClearTimer(&WATCHER_Instances[watcher_id]);

	return;
}
/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	StartWatcher(
							  _in_	WATCHER		*p_this)
/*!<
  \Description: Sets the watcher for its next relevant POI and sets a timer 
				accordingly. If the Watcher's view is empty, the timer is
				not set.
  \Parameters: 
  \- p_this : The watcher that is (re-)started.
  \Returns: X_OK if no problems occurred, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StartWatcher)

	XSTATUS						stat = X_OK;
	OBC_READ_ITERATOR			itr = XNULL;
	int							num_returned = 0;
	XRCM_JOB_HANDLE				job_handle;
	XBOOL						is_dirty = XFALSE;
	XULONG						poi_time;


	/* Refresh the view */
	stat = OBC_View_Disable(WATCHER_Instances[p_this->id].p_view_ref->view);
	XERR_OK_AB(stat);

	stat = OBC_View_Enable(WATCHER_Instances[p_this->id].p_view_ref->view,
		DefaultOBC, XNULL, XNULL);
	XERR_OK_AB(stat);
	
	stat = OBC_View_GetIterator(DefaultOBC, p_this->p_view_ref->view, &itr);
	XERR_OK_AB(stat);
	stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
	XERR_OK_AB(stat);

	/* If there is a job in the view. */
	if ( (num_returned > 0) && (!is_dirty) )
	{	

		stat = GetComingPoiTime(p_this, job_handle, &poi_time);
		XERR_OK_AB(stat);
		if ( poi_time > 0)
		{
		/* set the information for the timer. */
		p_this->timer.time.time = 	poi_time - p_this->x_seconds_before;
		p_this->timer.timer_proc = WatcherTimerCallback;
		p_this->timer.userdata = &(p_this->id);
        p_this->job_handle = job_handle;

		WATCHER_ClearTimer(p_this);

		stat = ALARM_SetABS(&(p_this->timer));
		XERR_OK_AB(stat);
		p_this->is_timer_set = XTRUE;

		}		
	}		
	
	XDEBUG_EXIT_POINT;
	if (itr != XNULL)
	{
	/* Release iterator */
		OBC_View_ReleaseIterator(itr);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	GetComingPoiTime(
						_in_	WATCHER				*p_this,
						_in_	XRCM_JOB_HANDLE		job_handle,
						_out_	XULONG				*p_poi_time)
/*!<
  \Description: Returns the time of the job's smallest POI that is 
  larger than or equal to current_time + X seconds before.
  \Parameters: 
      \- p_this : The watcher for which next POI time is returned
      \- job_handle : The job handle of which POIs are examined.
      \- p_poi_time : The time of the next POI as in the description.
					  If there is no such POI, the returned time is 0.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{	
	XDEBUG_DEFINE_FUNC(GetComingPoiType)
	
	XSTATUS				stat = X_OK;
	RCM_JOB				*p_job;
	POI					job_pois[MAX_POIS_FOR_JOB];
	POI_SET				poi_set;
	int					i = 0;
	XTIME				current_time;
	XTIME				poi_time;
	XLONG				duration = 0;
	
	/* Safe init */
	*p_poi_time = 0;
	poi_set.pois_list = job_pois;
	poi_set.pois_list_size = MAX_POIS_FOR_JOB;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetPOI(p_job, E_POI_SET_TYPE_STANDARD, &poi_set);
	XERR_OK_AB(stat);
	
	stat = SortPOIs(&poi_set.pois_list, poi_set.actual_pois_num);
	XERR_OK_AB(stat);
	
	/* Get current time */
	stat  = TDATE_GetCurrent(&current_time);
	XERR_OK_AB(stat);
	/* Set current as now + x_seconds_before. The function gets time and offset 
	in milli and returns new time */
	duration  = (XLONG) (p_this->x_seconds_before * MILI_PER_SEC);
	current_time = TDATE_Add(current_time, duration);

	/* poi_time does not have milli info therefore it is zero for all 
	checked pois */
	poi_time.milli = 0;

	/* After the sort the first element has the earlier time.
	In case that the earlier poi is in less then a minute then we need the next
	poi*/
	for ( i = 0; i < poi_set.actual_pois_num; ++i )
	{
		/* If the first poi time is greater then the x-seconds-before
		this is the matching poi*/

		poi_time.time = poi_set.pois_list[i].time;

		if ( TDATE_Diff(poi_time, current_time) > 0 )
		{
			*p_poi_time = poi_set.pois_list[i].time;
			return X_OK;
		}
	}
	
	XDEBUG_EXIT_POINT;
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Watcher_ReceiveMsg(_in_ XMSG *p_msg)
/*!<
  \Description: Receives a RCM_IO message for the watcher module
  \Parameters: 
      \- p_msg : The received message 
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Watcher_ReceiveMsg)
	WATCHER					*p_this  = (WATCHER*)p_msg->MSG_INFO_P_WATCHER;	
	XSTATUS					stat = X_OK;

	switch(p_msg->XTYPE)
	{
		case E_RCM_NOTIFY_INTERNAL_WATCHER_TIMER_EXPIRED:
			if (p_this->client_callback == XNULL)
			{
				XDEBUG_ERROR_1(0u, "Watcher 0x%x has no registered client", p_this);

				/* Stop timer (there are no clients) */
				WATCHER_ClearTimer(p_this);
			}
			else
			{
				p_this->is_timer_set = XFALSE;
				p_this->client_callback((XRCM_JOB_HANDLE)p_msg->MSG_INFO_JOB_HANDLE);

				/* start watcher for the next future event. */
				stat = StartWatcher(p_this);
				XERR_OK_AB(stat);
			}

			break;

		default:
		/*Ignore all other messages. */
		break;
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
/*PRVFUNC*/	XSTATUS	WatcherTimerCallback(	
							_in_	struct _ALARM_ABS *p_timer)
/*!<
  \Description: A callback which will be called on timer expiration.
  In order to continue execution on a different task than timer's task 
  RCM_IO_SendMessage is being called.
  \Parameters: 
      \- p_timer : 
  \Returns: RCM_IO_SendMessage 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WatcherTimerCallback)

	WATCHER_ID  id = *(WATCHER_ID*)p_timer->userdata;
	XMSG		callback_msg;

	callback_msg.XCLASS = XTVSER_MSG_CLASS;
	callback_msg.XTYPE = E_RCM_NOTIFY_INTERNAL_WATCHER_TIMER_EXPIRED;
	callback_msg.MSG_INFO_JOB_HANDLE = WATCHER_Instances[id].job_handle;
	callback_msg.MSG_INFO_P_WATCHER = (long)&WATCHER_Instances[id];
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XUCHAR time_str [40];

		TYPE2STR_Xtime (p_timer->time, time_str);
		
		XDEBUG_LOW_REPORT_2(0u, "Watcher callback is called for job 0x%x The time is %s",
			WATCHER_Instances[id].job_handle, time_str );
	}
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	return RCM_SendMessage(&callback_msg);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void WATCHER_ObcNotification(
					_in_ OBC_LISTENER_MESSAGE	*p_message,
					_in_ void					*p_data)
/*!<
  \Description: OBC listener callback. 
				The algorithm for Listener notifications:
				1. If a E_OBC_LISTENER_EVENT_ITEM_REMOVED notification has 
					arrived, timer is stopped. 
					In case there is another booking that needs to be watched,
					we expect to receive ITEM_ADDED notification immediately
					afterwards.
				2. If a E_OBC_LISTENER_EVENT_ITEM_ADDED notification has 
					arrived, go to the algorithm for Timer notifications.	
  \Parameters: 
      \- p_message : Notification message
      \- p_data : payload data (The watcher that set the callback)
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WATCHER_ObcNotification)
	WATCHER		*p_this  = (WATCHER*)p_data;
	XSTATUS		stat = X_OK;

	switch(p_message->event)
	{


		case E_OBC_LISTENER_EVENT_ITEM_REMOVED:

			WATCHER_ClearTimer(p_this);
			
			XDEBUG_HIGH_REPORT_2(0u, "watcher[0x%x]: job 0x%x removed", 
				p_data, p_message->payload.handle);
			break;

		case E_OBC_LISTENER_EVENT_ITEM_ADDED:
			XDEBUG_HIGH_REPORT_2(0u, "watcher[0x%x]: job 0x%x added", 
				p_data, p_message->payload.handle);
			stat = StartWatcher(p_this);
			XERR_OK_AB(stat);
			break;
		default:
			XDEBUG_HIGH_REPORT_1(0u, "WATCHER_ObcNotification Event = %d",p_message->event);
			break;
	}

	XDEBUG_EXIT_POINT;

	USE_STAT(stat) /* avoid warning in non-debug version */
    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SortPOIs(_in_out_  POI		**p_poi_list,
						 _in_	   int		list_len)
/*!<
  \Description: Sort the given POIs list. POIs with smaller time are of lower
				priority.
  \Parameters:
      \- p_poi_list : The list of POIs to sort
      \- list_len : POI list length
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XSTATUS  stat = X_OK;

	/* XDEBUG_DEFINE_FUNC(SortPOIs) */

	/* Quick sort POI list */
    qsort (*p_poi_list, list_len, sizeof(POI), ComparePOI);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int ComparePOI (_in_ const void *element1,
                        _in_ const void *element2)
/*!<
  \Description: Compares between 2 POIs. A POI with smaller time is of lower 
				priority.
				Returns a negative integer if element1 is of lower priority than 
				element2, a positive integer if element1 is of higher priority 
				than element2, otherwise returns 0.
  \Parameters: 
      \- element1 : Left hand side POI to check
      \- element2 : Right hand side POI to check
  \Returns: See description
\*---------------------------------------------------------------------------*/
{
	const POI   *p_poi1 = (POI *)element1;
    const POI   *p_poi2 = (POI *)element2;
	
	return (int)( p_poi1->time - p_poi2->time );	
}

/*---------------------------------------------------------------------------*/
PRVFUNC void WATCHER_ClearTimer(_in_	WATCHER				*p_this)
/*!<
\Description: clears timer of watcher.

\Parameters: 
\- p_this : The watcher that is (re-)started.

\Returns: void


Note: It is possible to receive an error from alarm module even if we think it 
was set, because it may have just triggered a notification and we did not yet
receive it through message. We don't want to set the is_timer_set flag in the 
callback itself because it is not protected and we don't want to protect it by 
semaphore in case in the future the alarm will trigger notification within its 
own semaphore which might create deadlock.

Therefore if we expect timer to be set and it is not, we just issue a warning.

\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(WATCHER_ClearTimer)
	XSTATUS stat = X_ERROR;

	stat = ALARM_ClearABS(&(p_this->timer));
		
	p_this->is_timer_set = XFALSE;

	if (stat != X_OK && XTRUE == p_this->is_timer_set)
	{
			XDEBUG_WARNING_1(0u, "watcher[0x%x] tried to release and failed", p_this);
	}

	USE_STAT(stat)
}

