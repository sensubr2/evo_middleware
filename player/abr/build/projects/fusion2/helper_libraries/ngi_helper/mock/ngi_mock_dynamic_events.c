#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <assert.h>
#include <time.h>
#include <arpa/inet.h>
#include <string.h>
#include <netinet/in.h>
 
#include <nds/ngi_wanipconnection.h>
#include <nds/ngi_wifi.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_wanipconnection.h"
#include "mock_ngi_wifi.h"
#include "extractWanipconnection.h"
#include "mock_ngi_print.h"
#include "mocks_priv.h"

#define E_CND(val) do {  if (val != 0){NGI_MOCKS_INFO((" ")); goto E_EXIT;} } while(0);

#define READ_FD     (0)
#define WRITE_FD    (1)

#define NGI_DYNAMIC_EVENTS_FIFO_FILE "/fifo/dyn_events_fifo"
#define NGI_DYNAMIC_EVENTS_TERMINATE_FIFO_FILE "/fifo/dyn_events_terminate_fifo"
 #define MAX_FIFO_NAME_LENGTH  50

typedef enum 
{
  NGIEVENT_TYPE_WANIP=1,
  NGIEVENT_TYPE_WIFI
}dynamicEventType_t;

typedef struct
{
    int WanipFifoClientFD;
    NGIWANIPConnectionEvent wanipConnectionEvent;
}dynamicWanipEvent_t;

typedef struct
{
    int wifiFifoClientFD;
    NGIWifiEvent wifiEvent;	
}dynamicWifiEvent_t;

 typedef struct
{
    dynamicEventType_t eventType;    
    union
    {
        dynamicWanipEvent_t wanip;
        dynamicWifiEvent_t wifi;
    }event;
    long timeDelay;
}eventInfo_t;

typedef struct dynamicEventsList_s
{
    eventInfo_t eventInfo;
    struct dynamicEventsList_s *next;
} dynamicEventsList_t;

static pthread_t event_posting_Thread;

static int client_generate_event_termination_pipe_fd[2] = {(-1),(-1)};
static int client_generate_event_pipe_fd[2] = {(-1),(-1)};
static pthread_mutex_t  dynamicEventsListMutex;
dynamicEventsList_t *headDynamicEventsList;

long get_uptime(void);
int calc_least_duration(dynamicEventsList_t **pHeadDynamicEventsList);
int mock_ngi_postEvents(dynamicEventsList_t **pHeadDynamicEventsList);
int mock_ngi_removeList(dynamicEventsList_t **pHeadDynamicEventsList);
int mock_ngi_insertEvent(dynamicEventsList_t **pHeadDynamicEventsList,eventInfo_t *eventInfo);
int ngi_mock_createPipe(int pipe_fd[2],char *fifo_name);
void *event_posting_thread_func(void *arg);
NGI_STATUS mock_ngi_generate_event(
						const NGIDevice *dev,
						NGIService service,
						NGIServiceVersion version,
						const void * event,
						NGITime delay);


 
/*Returns the clock time in seconds.*/
 long get_uptime(void)
{
    struct timespec tp;
    int ret;

    NGI_MOCKS_ENTER();

    memset(&tp,0,sizeof(struct timespec));
#ifdef __linux__    
    ret = clock_gettime(CLOCK_MONOTONIC, &tp);
#else
    ret = clock_gettime(CLOCK_REALTIME, &tp);
#endif
    if(ret<0)
    {
        NGI_MOCKS_ERROR(("clock_gettime failed. errno= %d\n",errno));
        return -1;
    }
    else
    {
        return (long)tp.tv_sec; 
    }    
}

/**
@breif Find out the event from the list which should be posted in near future.
This function decides how long the thread's poll should wait before
picking up an event from the list and posting it.
The event whose time is in near future, will be taken for setting poll time.
After poll exits with this time out, this event is triggered and delted from the list.
If the event time is in past, then this function returns poll timeout as 0.*/
int calc_least_duration(dynamicEventsList_t **pHeadDynamicEventsList)
{
    dynamicEventsList_t *listElement = NULL, *prevElement = NULL;
    uint32_t least_uptime = 0;
    long uptime;
    int res = -1;
    
    NGI_MOCKS_ENTER();    
       
    if(*pHeadDynamicEventsList == NULL)
    {
        NGI_MOCKS_ERROR(("No Entries in the table."));
        return -1;
    }
    else
    {
        listElement = prevElement = *pHeadDynamicEventsList;

        least_uptime = listElement->eventInfo.timeDelay;
    
        while (listElement)
        {
            if((long)least_uptime > (long)listElement->eventInfo.timeDelay)
                least_uptime = listElement->eventInfo.timeDelay;

            listElement = listElement->next;
        }
    }
    uptime = get_uptime();
    if(uptime<0)
    {
        NGI_MOCKS_ERROR(("get_uptime failed."));
        return -1; /*If couldn't derive current time, then set poll time as -1*/
    }
    else
    {        
        if((long)least_uptime > (long)uptime) /*Return event with least duration(shall be posted in near future)*/
            res = ((long)least_uptime - (long)uptime);  
        else /*If the event time is in past, return poll time as 0*/
            res = 0;    
    }  
    NGI_MOCKS_EXIT(res);
    return ((long)res);
}
/*Post and delete all the events whose time period is met*/
int mock_ngi_postEvents(dynamicEventsList_t **pHeadDynamicEventsList)
{
    dynamicEventsList_t *listElement = NULL, *prevElement = NULL;
    long uptime;

    NGI_MOCKS_ENTER();    
    
    if(*pHeadDynamicEventsList == NULL)
    {
        NGI_MOCKS_ERROR(("No Entries in the table."));
        return -1;
    }
    else
    {
        listElement = prevElement = *pHeadDynamicEventsList;
        while (listElement)
        {
            uptime = get_uptime();
            if(uptime<0)
            {
                NGI_MOCKS_ERROR(("get_uptime failed."));
                listElement = listElement->next;
                continue;
            }        
            
            if((long)listElement->eventInfo.timeDelay <= (long)uptime)
            {
                /*Post the event to client, if it is subscribed*/
                if(listElement->eventInfo.eventType == NGIEVENT_TYPE_WANIP)
                {
                    if(get_ngi_wanipconnection_client_event_mask() & listElement->eventInfo.event.wanip.wanipConnectionEvent.event)
                    {
                        if(sizeof(NGIWANIPConnectionEvent) != write(listElement->eventInfo.event.wanip.WanipFifoClientFD,  \
                            &(listElement->eventInfo.event.wanip.wanipConnectionEvent),sizeof(NGIWANIPConnectionEvent)))
                        {
                            NGI_MOCKS_ERROR(("Posting wanip event to client failed. errno =%d\n",errno));
                        }
                    }
                }
               else if(listElement->eventInfo.eventType == NGIEVENT_TYPE_WIFI)
                {
                	NGI_MOCKS_INFO(("Posting Events :%d(%s) on fifo:%d and event mask:%d",listElement->eventInfo.event.wifi.wifiEvent.event,
						get_NGIWifiEventsListFromValue(listElement->eventInfo.event.wifi.wifiEvent.event),listElement->eventInfo.event.wifi.wifiFifoClientFD,get_ngi_wifi_client_event_mask()));
                    if(get_ngi_wifi_client_event_mask() & listElement->eventInfo.event.wifi.wifiEvent.event)
                    {
                        if(sizeof(NGIWifiEvent) != write(listElement->eventInfo.event.wifi.wifiFifoClientFD,  \
                            &(listElement->eventInfo.event.wifi.wifiEvent),sizeof(NGIWifiEvent)))
                        {
                            NGI_MOCKS_ERROR(("Posting wifi event to client failed. errno =%d\n",errno));
                        }
                    }
                }
                /*Delete the event*/
                if(listElement == *pHeadDynamicEventsList)
                {

                    *pHeadDynamicEventsList = listElement->next;
                    free(listElement);
                    listElement = prevElement = *pHeadDynamicEventsList;
                }
                else
                {
                    prevElement->next = listElement->next;
                    free(listElement);
                    listElement = prevElement->next;
                }
            }
            else
            {
                prevElement = listElement;
                listElement = listElement->next;
            }
        }
    }

    NGI_MOCKS_EXIT(0);        
    return 0;
}
/*Delete the list*/
int mock_ngi_removeList(dynamicEventsList_t **pHeadDynamicEventsList)
{
    dynamicEventsList_t *listElement = NULL, *prevElement = NULL;

    NGI_MOCKS_ENTER();    
    
    if(*pHeadDynamicEventsList == NULL)
    {
        NGI_MOCKS_INFO(("No Entries in the table."));
    }
    else
    {
        listElement = prevElement = *pHeadDynamicEventsList;
        while (listElement)
        {
            listElement = listElement->next;
            free(prevElement);
            prevElement = listElement;

        }
        *pHeadDynamicEventsList = NULL;
    }

    NGI_MOCKS_EXIT(0);        
    return 0;
}

/*Add the event and its expected triggering time(clients input delay for this event
added to montonic clock time) to the list*/
int mock_ngi_insertEvent(dynamicEventsList_t **pHeadDynamicEventsList,eventInfo_t *eventInfo)
{
    dynamicEventsList_t *listElement = *pHeadDynamicEventsList, *prevElement = NULL;
    dynamicEventsList_t *newlistElement = NULL;

    NGI_MOCKS_ENTER();

    newlistElement = malloc(sizeof(dynamicEventsList_t));    

    if(newlistElement != NULL)
    {
        memset(newlistElement,0,sizeof(dynamicEventsList_t));

        newlistElement->next = NULL;
        newlistElement->eventInfo.eventType = eventInfo->eventType;        
        newlistElement->eventInfo.timeDelay = eventInfo->timeDelay;        
      
        if(eventInfo->eventType == NGIEVENT_TYPE_WANIP)
        {
            newlistElement->eventInfo.event.wanip.WanipFifoClientFD =  \
                eventInfo->event.wanip.WanipFifoClientFD;          
            newlistElement->eventInfo.event.wanip.wanipConnectionEvent.event = \
                eventInfo->event.wanip.wanipConnectionEvent.event;
            newlistElement->eventInfo.event.wanip.wanipConnectionEvent.device.handle = \
                eventInfo->event.wanip.wanipConnectionEvent.device.handle;       
        }
	else  if(eventInfo->eventType == NGIEVENT_TYPE_WIFI)
        {
            newlistElement->eventInfo.event.wifi.wifiFifoClientFD =  \
                eventInfo->event.wifi.wifiFifoClientFD;
            newlistElement->eventInfo.event.wifi.wifiEvent.event = 
                eventInfo->event.wifi.wifiEvent.event;
            newlistElement->eventInfo.event.wifi.wifiEvent.device.handle = 
                eventInfo->event.wifi.wifiEvent.device.handle;
        }

    }
    else
    {
        NGI_MOCKS_ERROR(("malloc failed for size = %d. errno = %d\n",sizeof(dynamicEventsList_t),errno));
        return -1;
    }

    if(*pHeadDynamicEventsList == NULL) /*No entry exists in the table, add at the begining.*/
    {
        *pHeadDynamicEventsList = newlistElement;

    }
    else
    {
        while (listElement)
        {
            prevElement = listElement;
            listElement = listElement->next;
        }

        prevElement->next = newlistElement;   /*Add the new entry at the end of the table*/

    }
    NGI_MOCKS_EXIT(0);
    return 0;
}
/****************************************************************************/

/**
 *   @brief creates a fifo
 *
 *   This fifo is used as an event queue. *   
 *
 *   @param[out] pipe_fd - this function stores the read fd and write fd in this parameter
 *
 *   @return - returns 0 on success, -1 on failure
 */

int ngi_mock_createPipe(int pipe_fd[2],char *fifo_name)
{
    int res            = -1;
    char file_name[MAX_FIFO_NAME_LENGTH] = {0};
    int uniq_id        = 0;

    NGI_MOCKS_ENTER();

    pipe_fd[READ_FD] = -1;
    pipe_fd[WRITE_FD] = -1;

    strncpy(file_name,fifo_name,MAX_FIFO_NAME_LENGTH);

    /* create fifo */
    while (((res = mkfifo(file_name, S_IRWXU)) < 0)
            && (errno == EEXIST) && (uniq_id < 5))  /* while it fails because of existing file */
    {

        uniq_id++;
        /* create new file name */
        sprintf(file_name, "%s%d", fifo_name, uniq_id);
    }
    E_CND(res); /* if have an error other than EEXIST */
    pipe_fd[READ_FD] = open(file_name, (unsigned)O_RDONLY | (unsigned)O_NONBLOCK);
    if (pipe_fd[READ_FD] == -1)
    {
        res = -1;
        E_CND(res);
    }
    res = fcntl(pipe_fd[READ_FD], F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
        E_CND(res);
    }

    pipe_fd[WRITE_FD] = open(file_name,(unsigned) O_WRONLY |(unsigned) O_NONBLOCK);
    if (pipe_fd[WRITE_FD] == -1)
    {
        res = -1;
        E_CND(res);
    }
    res = fcntl(pipe_fd[WRITE_FD], F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
        E_CND(res);
    }

    /* unlink the file */
    res = unlink(file_name);
    if (res < 0)
    {
        E_CND(res);
    }

E_EXIT:
    /* in case of an error close opend fd's */
    if (res < 0)
    {
        if (pipe_fd[WRITE_FD] < 0 ){
            close (pipe_fd[WRITE_FD]);
            pipe_fd[WRITE_FD] = -1;
        }
        if (pipe_fd[READ_FD] < 0 ){
            close (pipe_fd[READ_FD]);
            pipe_fd[READ_FD] = -1;
        }

        NGI_MOCKS_ERROR(("Failed to create pipe, errno = %d",errno));
    }

    NGI_MOCKS_INFO(("\nExit: return value = %d\n", res));
    NGI_MOCKS_EXIT(res);
    return res;
}

/*
create a pipe to receive events from client to NGI library.
create a pipe for termination notifications to terminate this thread.
Poll in an endless loop,
1. for recieving and handle events from client,
  a) when received a event, calculate the poll timeout that should set
  before sending the near future event, and continue polling
  b) when poll times out,
     *) Post all time out events and delete them from the list
     *) And calculate again the poll time out for next near future event
2. to break the loop when there is data written on the termination pipe.
3. When thread is going to be terminated, close all the opened file descriptors
*/
void *event_posting_thread_func(void *arg)
{

    int pollTimeout = -1;
    int res = 0;
    struct pollfd fds[2];
    eventInfo_t eventInfo;

    NGI_MOCKS_ENTER();

    (* (int *)arg) = (int)1; /* notify the creator of this thread, that it has been created */
    
    /* create a pipe to receive events from client to NGI library*/
    res = ngi_mock_createPipe(client_generate_event_pipe_fd, \
        NGI_DYNAMIC_EVENTS_FIFO_FILE); E_CND(res);
    NGI_MOCKS_INFO(("Open termination pipe on fd[r]:%d, fd[w]:%d",
                client_generate_event_pipe_fd[READ_FD],
                client_generate_event_pipe_fd[WRITE_FD]));

    /* create a pipe for termination notifications*/
    res = ngi_mock_createPipe (client_generate_event_termination_pipe_fd, \
        NGI_DYNAMIC_EVENTS_TERMINATE_FIFO_FILE); E_CND(res);
    NGI_MOCKS_INFO(("Open termination pipe on fd[r]:%d, fd[w]:%d",
                client_generate_event_termination_pipe_fd[READ_FD],
                client_generate_event_termination_pipe_fd[WRITE_FD]));

    memset(fds,0,sizeof(fds));

    /* set pollfd for events from client*/
    fds[0].fd = client_generate_event_pipe_fd[READ_FD];
    fds[0].events = POLLIN;
    fds[0].revents = 0;
    
    /* set pollfd for termination notifications */
    fds[1].fd = client_generate_event_termination_pipe_fd[READ_FD];
    fds[1].events = POLLIN;
    fds[1].revents = 0;

    /* the next while block is an endless loop. It is used for:
       1. recieving and handle events from client
       2. breaking the loop when there is data written on the termination
       pipe.
       This is being done by polling on the two file descriptors*/

    while (1)
    {
        NGI_MOCKS_INFO(("polling with timeout = %d",pollTimeout));
        res = poll(fds,2,pollTimeout);

        if(res == 0)
	    { 
	    /*time out*/
            NGI_MOCKS_INFO(("Poll time out..."));
            res = pthread_mutex_lock( &dynamicEventsListMutex );  E_CND (res);
            

            mock_ngi_postEvents(&headDynamicEventsList);

            pollTimeout = calc_least_duration(&headDynamicEventsList);
            
            pthread_mutex_unlock( &dynamicEventsListMutex );

            if(pollTimeout > 0)
                pollTimeout = pollTimeout * 1000; /*Convert into milli seconds for polling*/            

            /* continue polling */
            continue;
        }

        /* in case the activity was on the termination pipe break the loop and terminate the thread*/
        if (fds[1].revents != 0)
	    {	    
            NGI_MOCKS_INFO(("Activity on termination pipe.."));
            /*When ngi_terminate is called all the events from the list have to be deleted */	    
            mock_ngi_removeList(&headDynamicEventsList);
            break;
        }

        if(fds[0].revents & POLLIN)
        {
            if ( (sizeof(eventInfo_t)) == (read(client_generate_event_pipe_fd[READ_FD],  \
                &eventInfo,sizeof(eventInfo_t))) )
            {
                res = pthread_mutex_lock( &dynamicEventsListMutex );  E_CND (res);
                pollTimeout = calc_least_duration(&headDynamicEventsList);
                pthread_mutex_unlock( &dynamicEventsListMutex );

                if(pollTimeout > 0)                
                    pollTimeout = pollTimeout * 1000; /*Convert into milli seconds for polling*/ 
                
                /* continue polling */
                continue;
            }
            else
            {
                NGI_MOCKS_ERROR((" reading on fd = %d failed, errno = %d\n",client_generate_event_pipe_fd[READ_FD],errno));
            }
        }
    }/* end of endless loop*/

    E_EXIT:
    /* if we arrive here thread is going to be terminated */

    NGI_MOCKS_INFO(("closing termination pipe on fd[r]:%d, fd[w]:%d",
                client_generate_event_pipe_fd[READ_FD],
                client_generate_event_pipe_fd[WRITE_FD]));

    /* close termination pipe by closing both file descriptiors */
    close(client_generate_event_pipe_fd[READ_FD]);
    close(client_generate_event_pipe_fd[WRITE_FD]);

    NGI_MOCKS_INFO(("closing termination pipe on fd[r]:%d, fd[w]:%d",
                client_generate_event_termination_pipe_fd[READ_FD],
                client_generate_event_termination_pipe_fd[WRITE_FD]));

    /* close termination pipe by closing both file descriptiors */
    close(client_generate_event_termination_pipe_fd[READ_FD]);
    close(client_generate_event_termination_pipe_fd[WRITE_FD]);

    pthread_exit(&res);
    NGI_MOCKS_EXIT(res);
}

/*This function creates a thread which polls to,
1) Read all the events requested by client
2) Post all the events to client according to the client's requested timeout
*/
int create_event_posting_thread(const int priority)
{
    pthread_attr_t thread_attrib;
    struct sched_param    thread_sched_param;
    struct timespec req;
    int res = 0;
    int hp_thread_created = 0;

    NGI_MOCKS_ENTER();

    NGI_MOCKS_INFO(("priority: 0x%x\n",priority));

   /*Create the mutex*/
   res=pthread_mutex_init(&dynamicEventsListMutex,NULL);
    if(res != 0)
    {
      NGI_MOCKS_ERROR(("Could not create dynamic Events mutex. errno = %d",res));
      return -1;
    }   

   /* initialize new pthred attrib */
    res = pthread_attr_init(&thread_attrib); 
    if(res != 0)
    {
      NGI_MOCKS_ERROR(("Could not set pthread_addr_init. errno = %d",res));
      return -1;
    }   
    
    /* set pthread priority */
    res = pthread_attr_getschedparam(&thread_attrib, &thread_sched_param); 
    if(res != 0)
    {
        NGI_MOCKS_ERROR(("Could not get sched param. errno = %d",res));
        goto E_EXIT;
    }

    /* set sched policy */
    res = pthread_attr_setschedpolicy(&thread_attrib, SCHED_RR);
    if(res != 0)
    {
        NGI_MOCKS_ERROR(("Could not setschedpolicy. errno = %d ",res));
        goto E_EXIT;
    }
    
    thread_sched_param.sched_priority = priority;
    res = pthread_attr_setschedparam(&thread_attrib, &thread_sched_param); 
    if(res != 0)
    {
        NGI_MOCKS_ERROR(("Could not setschedparam. errno = %d ",res));
        goto E_EXIT;
    }    

    res = pthread_attr_setinheritsched(&thread_attrib,PTHREAD_EXPLICIT_SCHED); 
    if(res != 0)
    {
        NGI_MOCKS_ERROR(("Could not setinheritsched. errno = %d",res));
        goto E_EXIT;
    }
    
    /* create listener thread */
    res = pthread_create(&event_posting_Thread, &thread_attrib, \
        event_posting_thread_func, &hp_thread_created); 
    if(res != 0)
    {
        NGI_MOCKS_ERROR(("\nCould not Event Posting thread. errno = %d",res));
        NGI_MOCKS_EXIT(res);
        goto E_EXIT;
    }

    /* wait till the thread is created */
    res = 0;
    memset(&req,0,sizeof(req));

    /* wait for max 50 millisecondss in steps of 5 milliseconds */
    req.tv_sec = 0;
    req.tv_nsec = (long)((5 % 1000) * 1000000); /* 1 millisecond = 1000000 nanoseconds */

    while(!hp_thread_created)
    {
        nanosleep(&req,NULL);
        res++;
        /* cannot wait for long time */
        if(res > 10) /* max wait for 50 msecs */
        {
          NGI_MOCKS_ERROR(("\nProblems in event posting thread creation"));
          goto E_EXIT;
        }
    }

    res = 0;

E_EXIT:

    /*destroy the pthred attribute*/
    res = pthread_attr_destroy(&thread_attrib);
    if(res != 0)
    {        
        NGI_MOCKS_ERROR(("pthread_attr_destroy failed, errno = %d",res));
    }
    
    if (res != 0)
    {
        res = pthread_mutex_destroy(&dynamicEventsListMutex);
        if(res != 0)
        {            
            NGI_MOCKS_ERROR(("pthread_mutex_destroy failed, errno = %d",res));
        }        
        res = (-1);
    }
    NGI_MOCKS_EXIT(res);
    if (res!=0)
        return -1;
    else 
       return 0;
}

/*Client calls this function to ask the NGI mock to generate an event.
 *  dev: the device concerned by the event generation.
 *  service: the service concerned by the event generation.
 *  version: the service version.
 *  event: the event to generate. This event must be defined whithin
    the given service and service version.
 *  delay: time to wait before generating the event.
 */
NGI_STATUS mock_ngi_generate_event(
						const NGIDevice *dev,
						NGIService service,
						NGIServiceVersion version,
						const void * event,
						NGITime delay)
{
    eventInfo_t eventInfo;
    int res  = 0;
    long uptime;
    ngi_get_overview_request_t ngi_request;
    ngi_get_overview_response_t ngi_response;
    int counter = 0,numElements = 0;
    NGI_STATUS status = NGI_STATUS_FAILURE;

 
    NGI_MOCKS_ENTER();

    NGI_MOCKS_INFO(("dev = %d service = 0x%x version = 0x%x  delay = %d event = 0x%x\n", \
        dev->handle,service,version,delay,*((uint32_t *)event)));

  	memset((void *)&ngi_request, 0, sizeof(ngi_request));
  	ngi_request.ngi_get_device_services_request.dev.handle = dev->handle;
	  status = get_overview_config("ngi_get_device_services", &ngi_request, &ngi_response);
	  if(status == NGI_STATUS_OK)
	  {
	    numElements = ngi_response.ngi_get_device_services_response.numServices;
	    for(counter = 0; counter < numElements; counter++)
	    {
	      if(service == ngi_response.ngi_get_device_services_response.service[counter])
	      {
	        /*Check if version is supported */
	        memset((void *)&ngi_request, 0, sizeof(ngi_request));
	        ngi_request.ngi_get_service_version_request.service = service;
	        status = get_overview_config("ngi_get_service_version", &ngi_request, &ngi_response);
	        if(status == NGI_STATUS_OK)
	        {
	          if(version == ngi_response.ngi_get_service_version_response.version)
	          {
		    if(NGI_SERVICE_WAN_IP_CONNECTION == service)
		    {
			  if(event)
		      	 {
		            uptime = get_uptime();
		            if(uptime<0)
		            {                
		                NGI_MOCKS_ERROR(("get_uptime failed.")); /*Cant add the element*/
		            }
		            else
		            {
		                eventInfo.eventType = NGIEVENT_TYPE_WANIP;
		                eventInfo.timeDelay = (long)uptime + (long)delay;
		                
		                eventInfo.event.wanip.WanipFifoClientFD = getWanipFifoClientFD();

		                eventInfo.event.wanip.wanipConnectionEvent.event = *((uint32_t *)event);
		                eventInfo.event.wanip.wanipConnectionEvent.device.handle = dev->handle;

		            }
		        }
		     }	  
		   else if(NGI_SERVICE_WIFI_CONFIGURATION == service)	
			{
			  if(event)
		      	 {
		            uptime = get_uptime();
		            if(uptime<0)
		            {                
		                NGI_MOCKS_ERROR(("get_uptime failed.")); /*Cant add the element*/
		            }
		            else
		            {
		                eventInfo.eventType = NGIEVENT_TYPE_WIFI;
		                eventInfo.timeDelay = (long)uptime + (long)delay;

	            		eventInfo.event.wifi.wifiFifoClientFD = getWifiFifoClientFD();
		 		eventInfo.event.wifi.wifiEvent.device.handle = dev->handle;
				eventInfo.event.wifi.wifiEvent.event = *((uint32_t *)event);


		            }
		        }
		     }	
		                res = pthread_mutex_lock( &dynamicEventsListMutex );  E_CND (res);
		                res = mock_ngi_insertEvent(&headDynamicEventsList,&eventInfo);
		                if(res < 0)
		                {
		                    NGI_MOCKS_ERROR(("mock_ngi_insertEvent failed."));
		                }
		                pthread_mutex_unlock( &dynamicEventsListMutex );

		                /*What if this API is called even before creating the thread/subscribing to events ?
		                Lets have a validation check that client_generate_event_pipe_fd[WRITE_FD] > 0 here */
		                if(client_generate_event_pipe_fd[WRITE_FD] > 0)
		                {
		                    if(sizeof(eventInfo_t) != write(client_generate_event_pipe_fd[WRITE_FD],&eventInfo,  \
		                        sizeof(eventInfo_t)))
		                    {
		                        NGI_MOCKS_ERROR(("write event failed, errno = %d\n",errno));
		                    }
		                }
		   
		  }}	  
             }	
          }
	}		
    E_EXIT:
    if (res != 0){
        errno = ENOMEM;
        res = (-1);
    }
    if(res == 0)	
	res = NGI_STATUS_OK;
    else
	res = NGI_STATUS_FAILURE;
    NGI_MOCKS_EXIT(res);
    return res;
}						

void terminate_event_posting_thread(void)
{
    NGI_MOCKS_ENTER();
    
    /*Request event generate thread to exit*/
    if(sizeof ("exit") != write(client_generate_event_termination_pipe_fd[WRITE_FD],"exit",sizeof ("exit")))
    {
        NGI_MOCKS_ERROR(("Writing to termination pipe failed, errno = %d\n",errno));
    }

    /* wait for kernel listerner theread to terminate */
    if (event_posting_Thread) 
        pthread_join(event_posting_Thread, NULL);

        /* destroy mutex */
    pthread_mutex_destroy(&dynamicEventsListMutex);
    NGI_MOCKS_EXIT(0);
}

