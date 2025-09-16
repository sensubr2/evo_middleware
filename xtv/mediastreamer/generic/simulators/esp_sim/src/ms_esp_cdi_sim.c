/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: 

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <errno.h>
#include <string.h>
#include <semaphore.h>
#include <fcntl.h>

/* project include files */
#include "ms_types.h"
#include "ms_xdebug.h"
#include "ms_esp_proxy.h"
#include "xtvser_common.h"
#include "alarm.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_FILE_ID, "ES_PROCESSOR_SIM");

/*the possible states of the ES processor */
#define ES_PROCESSOR_STATE_OPEN (1) 
#define ES_PROCESSOR_STATE_CLOSED (2)

/*the possible types of triggers */
#define ES_PROCESSOR_PROCESS_UNTIL (1)
#define ES_PROCESSOR_PROCESS_FROM (2)

/*number of ES processors - one for audio and one for video  */
#define ES_PROCESSOR_NUMBER_OF_PROCESSORS (2)

/*size of the queue is 3, with at lease on slot in the queue always empty.  */
#define ES_PROCESSOR_SIZE_OF_QUEUE (3) 

/* an item in the condition queue */
typedef struct _CONDITION_QUEUE_ITEM {
    MS_ESP_PROXY_TRIGGER_DATA trigger ; /* trigger description as found in the CDI documentation*/
    XCONNECTION connection_handle;    /* the connection handle for the trigger */
    int esp_fd ;                     /* the esp file descriptor - needed, as we look at the item which returns from the callback and not the queue*/
    int process_type ; /* type of the request - Processfrom or ProcessUntil */
    ALARM_REL alarm_properties; /* the static alarm information for the given item*/ 
} CONDITION_QUEUE_ITEM; 

/* A condition queue */
typedef struct _CONDITION_QUEUE {
    sem_t data_semaphore ; /* protects the queue over operations */
    int first_entry ; /* pointer to the first item in the queue - should be the first to be removed */ 
    int last_entry ; /* pointer to one after last item in the queue */
    CONDITION_QUEUE_ITEM items[ES_PROCESSOR_SIZE_OF_QUEUE] ; /* list of items to hold the items in the queue */
} CONDITION_QUEUE;

/* describes a simulation of the ES processor */
typedef struct _ES_PROCESSOR 
{
    char* es_processor_name ; /* the device name of the ES processor, as should be called from outside the simulation */
    int state ;  /* the state of the device - open or closed */
    int is_source_selected;   /* indicates if the number that appears in the variable source is valid */
    XCONNECTION source ;    /* the connection that indicates what is the source */
} ES_PROCESSOR ; 

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/

static XULONG s_pts_notification_delay = 10000; 
static CONDITION_QUEUE s_condition_queues[ES_PROCESSOR_NUMBER_OF_PROCESSORS]; 
static ES_PROCESSOR s_es_processors[] = 
{ 
    {"video", ES_PROCESSOR_STATE_CLOSED,XFALSE,0},
    {"audio", ES_PROCESSOR_STATE_CLOSED,XFALSE,0}
};

static int s_video_fd = 0 ; 
static int s_audio_fd = 1 ; 

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
void ESP_SIMULATOR_SetPTSNotificationDelay(XULONG pts_timeout);
static void EspProxyOpen(const char* pathname);
static void EspProxyClose(int fd);
static void EspProxySelectSource(XCONNECTION connection_handle
				 ,int esp_fd) ;
static void EspProxyProcess(XCONNECTION connection_handle,
			    int esp_fd, 
			    MS_ESP_PROXY_TRIGGER_DATA* trigger,
			    int message_type) ;




/*
  handles the first element in line, by the fd of the correct ES processor. 
 */
static void HandlePendingItem(int esp_fd) ;

/*
  the callback that is called when a timer expires. 
 */
static XSTATUS AlarmCallback(ALARM_REL* userdata) ;

/*
  returns the number of elements in the queue, given the ES processor requested.
*/
static int ConditionQueueSize(int esp_fd) ;

/*
  removes the first element in line, given the ES processor requested.
 */

static void ConditionQueuePop(int esp_fd);
/*
  returns a pointer to the first element in line, given the ES processor requested.
 */

static CONDITION_QUEUE_ITEM* ConditionQueuePeek(int esp_fd);
/*
  inserts a new element at the end of the line. copies all of the given fields into the 
  the queue. 
 */
static void ConditionQueuePush(int esp_fd, 
			       XCONNECTION connection_handle, 
			       MS_ESP_PROXY_TRIGGER_DATA* trigger, 
			       int message_type);

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions  ***********************/
/*****************************************************************************/
int ESP_PROXY_ESPProcessFrom(XCONNECTION connection_handle, 
			     XBOOL has_video,
			     XBOOL has_audio,
			     const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPProcessFrom"); 

    XDEBUG_TRACE1_4("Enter: connection_handle=%lu,has_video=%d,has_audio=%d,p_trigger_data=%p",
		    connection_handle,
		    has_video,
		    has_audio,
		    p_trigger_data);  
    
    if (XTRUE == has_video) 
    {
	EspProxyProcess(connection_handle, s_video_fd, (MS_ESP_PROXY_TRIGGER_DATA *)p_trigger_data, ES_PROCESSOR_PROCESS_FROM); 
    }
    if (XTRUE == has_audio) 
    {
	EspProxyProcess(connection_handle, s_audio_fd, (MS_ESP_PROXY_TRIGGER_DATA *)p_trigger_data, ES_PROCESSOR_PROCESS_FROM); 
    }

    XDEBUG_TRACE1_0("Exit: ");  
    return 0 ; 
}

int ESP_PROXY_ESPProcessUntil(XCONNECTION               connection_handle,
			      XBOOL                     has_video,
			      XBOOL                     has_audio,			      
			      const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPProcessUntil"); 

    XDEBUG_TRACE1_4("Enter: connection_handle=%lu,has_video=%d,has_audio=%d,p_trigger_data=%p",
		    connection_handle,
		    has_video,
		    has_audio,
		    p_trigger_data);  

    if (XTRUE == has_video) 
    {
	EspProxyProcess(connection_handle, s_video_fd, (MS_ESP_PROXY_TRIGGER_DATA *)p_trigger_data, ES_PROCESSOR_PROCESS_UNTIL); 
    }
    if (XTRUE == has_audio) 
    {
	EspProxyProcess(connection_handle, s_audio_fd, (MS_ESP_PROXY_TRIGGER_DATA *)p_trigger_data, ES_PROCESSOR_PROCESS_UNTIL); 
    }

    XDEBUG_TRACE1_0("Exit: ");  

    return 0 ; 
}

int ESP_PROXY_ESPSelectSource(XCONNECTION connection_handle,
			      XBOOL        has_video,
			      XBOOL        has_audio)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPSelectSource"); 

    XDEBUG_TRACE1_3("Enter: connection_handle=%lu,has_video=%d,has_audio=%d",
		    connection_handle,
		    has_video,
		    has_audio);  

    if (XTRUE == has_video) 
    {
	EspProxyOpen("video"); 
	EspProxySelectSource(connection_handle, s_video_fd); 
    }
    if (XTRUE == has_audio)
    {
	EspProxyOpen("audio"); 
	EspProxySelectSource(connection_handle, s_audio_fd); 
    }
    XDEBUG_TRACE1_0("Exit: "); 
    return 0 ; 
}

int ESP_PROXY_ESPReset(XCONNECTION connection_handle,
		       XBOOL        has_video,
		       XBOOL        has_audio)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPReset"); 

    XDEBUG_TRACE1_3("Enter: connection_handle=%lu,has_video=%d,has_audio=%d",
		    connection_handle,
		    has_video,
		    has_audio);  

    if (XTRUE == has_video) 
    {
	EspProxyClose(s_video_fd);
    }
    if (XTRUE == has_audio) 
    {
	EspProxyClose(s_audio_fd);
    }
    XDEBUG_TRACE1_0("Exit: "); 
    return 0 ; 
}

int ESP_PROXY_MPMNotifyOffset(XCONNECTION connection_handle,
			      XI64  offset)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifyOffset"); 
    return 0 ; 
}

int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionComplete"); 
    return 0 ; 
}

int ESP_PROXY_MPMNotifySubstitutionAborted(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionAborted"); 
    return 0 ; 
}


void ESP_SIMULATOR_SetPTSNotificationDelay(XULONG pts_timeout)
{
    s_pts_notification_delay =  pts_timeout ; 
}

/*****************************************************************************/
/***********************	Private functions      ***********************/
/*****************************************************************************/

static void EspProxyOpen(const char* pathname) 
{
    XDEBUG_DEFINE_FUNC_INFO("EspProxyOpen"); 
    static XBOOL s_semaphore_initialized = XFALSE; 
    int ret ; 
    int i; 

    XDEBUG_TRACE1_1("Enter: pathname=%s",pathname);  
    /* Initialize semaphores only if needed and only once. The semaphores are never destroyed */
    if (XFALSE == s_semaphore_initialized) 
    {
	for (i = 0 ; i < ES_PROCESSOR_NUMBER_OF_PROCESSORS; ++i) 
	{
	    ret = sem_init(&s_condition_queues[i].data_semaphore, 0, 1); 
	    MS_ASSERT(0 == ret);
	}
	s_semaphore_initialized = XTRUE ; 
    }
/*
  find the entry in the ES processor array, initialize its data and queue,
  Including the semaphores that enforces single access to the ES processoer queue. 
*/
    for (i = 0 ; i < ES_PROCESSOR_NUMBER_OF_PROCESSORS; ++i) 
    {
	if (0 == strcmp(pathname, s_es_processors[i].es_processor_name)) 
	{
	    if (ES_PROCESSOR_STATE_OPEN != s_es_processors[i].state) 
	    {
		s_es_processors[i].state = ES_PROCESSOR_STATE_OPEN; 
		s_es_processors[i].is_source_selected = XFALSE; 
		s_condition_queues[i].first_entry = 0 ; 
		s_condition_queues[i].last_entry = 0 ; 
	    }
	    else 
	    {
		XDEBUG_TRACE1_0("ESP already open - moving on");  
	    }
	    break ;   
	}
    }
    XDEBUG_TRACE1_0("Exit: ");  
}

static void EspProxyClose(int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("EspProxyClose"); 
    int ret; 
    CONDITION_QUEUE_ITEM* p_cqi ; 
    XDEBUG_TRACE1_1("Enter: fd=%d",fd);  

    /*
      mark the state of the ES processor as closed, cancel all requests
      and destroy the queue semaphore.
    */ 
    MS_ASSERT((fd >= 0) && (fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS)); 

    ret = sem_wait(&s_condition_queues[fd].data_semaphore); 
    MS_ASSERT(0 == ret); 

    /* cancel the timer that exists on this ES processor*/
    if (ConditionQueueSize(fd) > 0) 
    {
	p_cqi = ConditionQueuePeek(fd);
	ALARM_ClearREL(&p_cqi->alarm_properties); 
    }

    s_es_processors[fd].state = ES_PROCESSOR_STATE_CLOSED ; 

    ret = sem_post(&s_condition_queues[fd].data_semaphore); 
    MS_ASSERT(0 == ret);

    XDEBUG_TRACE1_0("Exit:");  
}

/*
  MS_ESP_CDI_PROXY_(Video|Audio)ESPProcessUntil and MS_ESP_CDI_PROXY_(Video|Audio)ESPProcessFrom act the same,
  except for the fact that when they are triggered, the notification that is sent 
  back to the client of CDI_PROXI is different. 
  Therefore we handle the request for condition checking in the same manner, 
  except for passing the type of the condition.
 */

static void EspProxySelectSource(XCONNECTION connection_handle
				 ,int esp_fd) 
{
    XDEBUG_DEFINE_FUNC_INFO("EspProxySelectSource");

    /*
      Set the connection handle as the source of the requested ES processor, 
      and mark the source as selected, so we will know that the number is valid. 
    */
    MS_ASSERT((esp_fd >= 0) && (esp_fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS)); 
    MS_ASSERT(ES_PROCESSOR_STATE_OPEN == s_es_processors[esp_fd].state) ;

    s_es_processors[esp_fd].source = connection_handle ; 
    s_es_processors[esp_fd].is_source_selected = XTRUE ; 
}
static void EspProxyProcess(XCONNECTION connection_handle,
			    int esp_fd, 
			    MS_ESP_PROXY_TRIGGER_DATA* p_trigger,
			    int message_type) 
{
    XDEBUG_DEFINE_FUNC_INFO("EspProxyProcess") ;
/*
   push the request into the queue, and call handle item. 
 */

    int ret ; 

    MS_ASSERT((esp_fd >= 0) && (esp_fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS));
    MS_ASSERT(ES_PROCESSOR_STATE_OPEN == s_es_processors[esp_fd].state);
    MS_ASSERT(XTRUE == s_es_processors[esp_fd].is_source_selected);

    ret = sem_wait(&s_condition_queues[esp_fd].data_semaphore); 
    MS_ASSERT(0 == ret);
	
    /* push into the queue */ 
    ConditionQueuePush(esp_fd, connection_handle, p_trigger, message_type) ; 
    
    /* handle the request if queue was empty before the push.
       This is needed because no alarm exists to handle the queue.
    */
    if (ConditionQueueSize(esp_fd) == 1) 
    {
	HandlePendingItem(esp_fd); 
    }

    ret = sem_post(&s_condition_queues[esp_fd].data_semaphore); 
    MS_ASSERT (0 == ret);
}

static void HandlePendingItem(int esp_fd) 
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePendingItem"); 
    CONDITION_QUEUE_ITEM* p_cqi ; 
    unsigned long timer_offset; 
    if (ConditionQueueSize(esp_fd) > 0) 
    {
	p_cqi = ConditionQueuePeek(esp_fd); 
	/*
	  Set the alarm according to the request  
	  If a request is made to check PTS, set alarm for the next 10 seconds. 
	  if a request is made to check discontinuity, set alarm for another 10 mili
	*/
	if (MS_ESP_PROXY_TRIGGER_TYPE_PTS == p_cqi->trigger.type) 
	{
	    timer_offset = s_pts_notification_delay; /* 10 seconds */ 
	} 
	if (MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY == p_cqi->trigger.type) 
	{
	    timer_offset = 10 ; /* 10 miliseconds */
	}
	p_cqi->alarm_properties.milli = timer_offset ; 
	p_cqi->alarm_properties.repeat = XFALSE ; 
	p_cqi->alarm_properties.timer_proc = AlarmCallback ; 
	p_cqi->alarm_properties.userdata = (void*) p_cqi ; 

	XDEBUG_TRACE1_5("Alarm set for time offset=%lu,ES processor fd=%d,process type=%d,condition type=%d,notification_id=%d",
			timer_offset,
			p_cqi->esp_fd, 
			p_cqi->process_type, 
			p_cqi->trigger.type,
			p_cqi->trigger.notification_id);

	if (ES_PROCESSOR_STATE_OPEN == s_es_processors[esp_fd].state)
	{
	    ALARM_SetREL(&p_cqi->alarm_properties); 
	}
    }
}

static XSTATUS AlarmCallback(ALARM_REL* alarm) 
{
    XDEBUG_DEFINE_FUNC_INFO("AlarmCallback"); 
    XLONG high; 
    XULONG low ; 
    PTS t_pts ; 
    CONDITION_QUEUE_ITEM* p_cqi = (CONDITION_QUEUE_ITEM*) alarm->userdata ; 
    int esp_fd = p_cqi->esp_fd ; 
    sem_wait(&s_condition_queues[esp_fd].data_semaphore); 
    /*
      if needed, read the parameters from the queue item. 
      pop from queue. call the callback. 
      Needed means that the request was not canceled. 
    */
    XDEBUG_TRACE1_4("Callback is to be called, process type=%d,trigger type=%d,notification_id=%d,triggerPts=%s", 
		    p_cqi->process_type, 
		    p_cqi->trigger.type,
		    p_cqi->trigger.notification_id,
		    XI64ToChar(&(p_cqi->trigger.trigger_pts))); 
    XI64GetLong(&(p_cqi->trigger.trigger_pts),&high,&low); 
    t_pts.high = high; 
    t_pts.low  = low; 
    p_cqi->trigger.p_notification_func(p_cqi->trigger.notification_id,t_pts); 
    ConditionQueuePop(esp_fd); 
    HandlePendingItem(esp_fd); 
    sem_post(&s_condition_queues[esp_fd].data_semaphore); 
    return X_OK ; 
}

static int ConditionQueueSize(int esp_fd) 
{
    int ret_size = 0 ;

    XDEBUG_DEFINE_FUNC_INFO("ConditionQueueSize"); 
    MS_ASSERT((esp_fd >= 0) && (esp_fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS));
    if (s_condition_queues[esp_fd].first_entry > s_condition_queues[esp_fd].last_entry)
    {
	ret_size = ((s_condition_queues[esp_fd].last_entry - s_condition_queues[esp_fd].first_entry) + 
		    ES_PROCESSOR_SIZE_OF_QUEUE) % ES_PROCESSOR_SIZE_OF_QUEUE; 
    }
    else
    {
	ret_size = ((s_condition_queues[esp_fd].last_entry - s_condition_queues[esp_fd].first_entry) + 
		    ES_PROCESSOR_SIZE_OF_QUEUE) % ES_PROCESSOR_SIZE_OF_QUEUE; 
    }
    return ret_size ; 
}

static void ConditionQueuePop(int esp_fd) 
{
    XDEBUG_DEFINE_FUNC_INFO("ConditionQueuePop"); 
    MS_ASSERT((esp_fd >= 0) && (esp_fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS)); 
    s_condition_queues[esp_fd].first_entry = (s_condition_queues[esp_fd].first_entry + 1) % ES_PROCESSOR_SIZE_OF_QUEUE ; 
}

static CONDITION_QUEUE_ITEM* ConditionQueuePeek(int esp_fd)
{
    XDEBUG_DEFINE_FUNC_INFO("ConditionQueuePeek"); 
    MS_ASSERT((esp_fd >= 0) && (esp_fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS)); 
    MS_ASSERT(s_condition_queues[esp_fd].first_entry != s_condition_queues[esp_fd].last_entry ); 
    return &s_condition_queues[esp_fd].items[s_condition_queues[esp_fd].first_entry]; 
}

static void ConditionQueuePush(int esp_fd, 
			       XCONNECTION connection_handle, 
			       MS_ESP_PROXY_TRIGGER_DATA* trigger, 
			       int message_type) 
{
    XDEBUG_DEFINE_FUNC_INFO("ConditionQueuePush"); 
    CONDITION_QUEUE_ITEM* p_cur_item ; 

    MS_ASSERT((esp_fd >= 0) && (esp_fd < ES_PROCESSOR_NUMBER_OF_PROCESSORS)); 
    MS_XERR_AB(ConditionQueueSize(esp_fd) < ES_PROCESSOR_SIZE_OF_QUEUE);

    p_cur_item = &s_condition_queues[esp_fd].items[s_condition_queues[esp_fd].last_entry];
    p_cur_item->esp_fd = esp_fd;
    p_cur_item->trigger = (*trigger) ; 
    p_cur_item->connection_handle = connection_handle; 
    p_cur_item->process_type = message_type;
    s_condition_queues[esp_fd].last_entry = (s_condition_queues[esp_fd].last_entry + 1) % ES_PROCESSOR_SIZE_OF_QUEUE;

XDEBUG_EXIT_POINT:

    return;
}

