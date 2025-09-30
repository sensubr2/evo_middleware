/**
*   @file wifi_manager.c
*
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*
*--------------------------------------------------------------------------------
*
*   This file is part of Wifi Manager module of WiFi Helper. This module creates a Wifi Manager thread
*   Wifi Manager module consists of three files - xwifi.c, wifi_manager.c and wifi_handler.c.
*/

#include <net/if.h>
#include "nds/xwifi.h"
#include <stdbool.h>
#include <stdio.h>
#include <net/if.h>
#include <string.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <errno.h>
#include <semaphore.h>

#include "wifi_handler.h"
#include "wifi_dh.h"
#include "wifi_manager.h"
#include "wifi_event_manager.h"
#include "wifi_poll_handler.h"
#include "wifi_supp_pae_sm.h"
#include "wifi_timer.h"

#define WIFI_MANAGER_FIFO "/fifo/wifi_manager"

#define WIFI_GET_FIRST_IFACE_OBJECT() interfaceListHead
#define WIFI_GET_NEXT_IFACE_OBJECT(iface) ((iface)->next)

/* WiFi Helper thread creation state */
typedef enum WifiThreadState
{
        /* 0x00 */ WIFI_THREAD_STATE_DEFAULT
    ,   /* 0x01 */ WIFI_THREAD_STATE_CREATING
    ,   /* 0x02 */ WIFI_THREAD_STATE_CREATED
    ,   /* 0x03 */ WIFI_THREAD_STATE_CREATION_FAILED
    ,   /* 0x04 */ WIFI_THREAD_STATE_RUNNING
    ,   /* 0x05 */ WIFI_THREAD_STATE_TERMINATED
} WIFI_THREAD_STATE_ENUM;

static pthread_t pWifiManagerThread;
static uint8_t bWifiManagerThread;

static pthread_mutex_t ifaceListMutex = PTHREAD_MUTEX_INITIALIZER;

static void *wifi_manager_thread(void *data);
static int wifiManagerFifo[2];

extern WifiIfaceObject *interfaceListHead;
extern bool bTimerCheckRequired;


static bool bWifiManagerThreadAlwaysActive = false;

static uint8_t maxScanIterations = 1;

extern uint8_t noOfScanIterations;

static WIFI_THREAD_STATE_ENUM wifiThreadState = WIFI_THREAD_STATE_DEFAULT;

static sem_t wifi_thread_sem;

static long managerSleepTime = WIFI_MANAGER_DEFAULT_SLEEP_TIME;

static int wifi_manager_sleep_till_woken_up(void);
static int wifi_manager_get_scan_results(WifiIfaceObject *ifaceObject);

/**
*   @brief This function initializes the Wifi Manager, creates a Wifi Manager thread with the priority specified in 'priority'
*/
int wifi_manager_init(int priority)
{
#define MAX_SLEEP_LOOP_RETRIES    20
    int res;
    pthread_attr_t thread_attrib;
    struct sched_param    thread_sched_param;
    struct timespec req;
    
    WIFIH_ENTER();

    do
    {
        /* create wifi manager pipe */
        res = wifih_create_fifo(wifiManagerFifo,WIFI_MANAGER_FIFO);
        E_CND_BREAK((res));
        
        /* create wifi manager thread */
        
         /* initialize new pthred attrib */
        res = pthread_attr_init(&thread_attrib); 
        E_CND_BREAK(res);
        
        /* set sched policy */
        res = pthread_attr_setschedpolicy(&thread_attrib,SCHED_RR); 
        E_CND_BREAK(res);

        /* set pthread priority */
        res = pthread_attr_getschedparam(&thread_attrib, &thread_sched_param); 
        E_CND_BREAK(res);
        thread_sched_param.sched_priority = priority;
        res = pthread_attr_setschedparam(&thread_attrib, &thread_sched_param); 
        E_CND_BREAK(res);

        /* set inherit sched*/ 
        res = pthread_attr_setinheritsched(&thread_attrib,PTHREAD_EXPLICIT_SCHED); 
        E_CND_BREAK(res);

        /* initialize the thread semaphore */
        res = sem_init(&wifi_thread_sem, 0, 0);
        if(res)
    	{
    		WIFIH_INFO(("Thread sem_init failed, retval[%d]",res));
    	}
        E_CND_BREAK(res);

        /* Wifi helper manager going to be created */
        wifiThreadState = WIFI_THREAD_STATE_CREATING;

        bWifiManagerThread = 1;
        /* create listener thread */
        res = pthread_create(&pWifiManagerThread, &thread_attrib, wifi_manager_thread, &wifiThreadState); 
        if(res)
        {
            /* Wifi helper manager going to be created */
            wifiThreadState = WIFI_THREAD_STATE_CREATION_FAILED;
        }
        E_CND_BREAK(res);

        /* Wait till the thread is created */
        res = sem_wait(&wifi_thread_sem);
        if(res)
    	{
    	    /* Wifi helper manager going to be created */
            wifiThreadState = WIFI_THREAD_STATE_CREATION_FAILED;
            WIFIH_INFO(("Failed to acquire thread sem wait, retval[%d]",res));	
    	}
	    E_CND_BREAK(res);

        /* wait till the thread is created */
        memset(&req,0,sizeof(req));
        
        /* wait for max 100 millisecondss in steps of 10 milliseconds */
        req.tv_sec = 0;
        req.tv_nsec = (long)((5 % 1000) * 1000000); /* 1 millisecond = 1000000 nanoseconds */
            
        while(wifiThreadState != WIFI_THREAD_STATE_RUNNING)
        {
            nanosleep(&req,NULL);
            res++;
            /* cannot wait for long time */
            if(res > MAX_SLEEP_LOOP_RETRIES) /* max wait for 50 msecs */
            {           
                break;
            }
        }

        /* destroy the semaphore */
    	if(res <= MAX_SLEEP_LOOP_RETRIES)
    	{
    	    res = sem_destroy(&wifi_thread_sem);
        	if(res)
        	{
        		WIFIH_INFO(("Failed to destory thread semaphore, retval[%d]",errno));	
        	}
        }
        else
    	{
    	    WIFIH_INFO(("Manager thread not initialized, retries[%d] state[%d]",res, wifiThreadState));
    	    res = -1;
    	}

        #ifdef WIFI_HELPER_SCAN_ITERATIONS
        WIFIH_INFO(("WIFI_SCAN_ITERATIONS defined : WIFI_HELPER_SCAN_ITERATIONS = [%d]",WIFI_HELPER_SCAN_ITERATIONS));
        maxScanIterations = WIFI_HELPER_SCAN_ITERATIONS;
        #endif

        WIFIH_INFO(("No Of Scan Iterations = [%d]",maxScanIterations));
        if(!maxScanIterations)
            maxScanIterations = 1;
    }while(0);
    
    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function terminates the wifi manager thread and cleans up the necessary resources 
*/
void wifi_manager_terminate(void)
{

    /* first terminate the WiFi Manager thread */
    bWifiManagerThread = false;

    /* send the terminate event */
    wifi_managet_set_internel_event(WIFI_INTERNAL_EVENT_TERMINATE);
    
    pthread_join(pWifiManagerThread,NULL);

    /* Set thread state as terminated */
    wifiThreadState = WIFI_THREAD_STATE_TERMINATED;

    /* close the wifi manager internal event fifos */
    close(wifiManagerFifo[0]);
    close(wifiManagerFifo[1]);

    wifiManagerFifo[0] = -1;
    wifiManagerFifo[1] = -1;

    /* call the wifi_helper_terminate to delete the wifi interface list and other data structures */
    wifi_helper_terminate();

    /* delete all the timers */
    wifi_delete_all_timers();
}


/**
*   @brief This function adds a wifi interface - ifName into the wifi interface list (if not already present)
*           and wakes up the manager thread if it is sleeping
*/
int wifi_interface_add(const XWifiIfName ifName)
{
    int res;
    WIFIH_ENTER();

    pthread_mutex_lock(&ifaceListMutex);
    
    do
    {
        res = setWifiInterfaceName(ifName);   
        E_CND_BREAK((res));
        
        /*
            if the first interface is being added, then wake up the wifi manager thread by writing 
            to the wifi manager fifo
        */

        if(interfaceListHead->next == NULL)
        {
            wifi_managet_set_internel_event(WIFI_INTERNAL_EVENT_FIRST_INTERFACE_ADDED);
        }
        res = 0;
    }while(0);
    
    pthread_mutex_unlock(&ifaceListMutex);

    WIFIH_EXIT_VOID();
    return res;
}


/**
*   @brief Wifi Manager thread
*/
static void *wifi_manager_thread(void *data)
{
    WifiIfaceObject *ifaceObject;
    int res;
    time_t prevTime;
    time_t currTime;
    uint8_t bSleepRequired;
    
    WIFIH_ENTER();

    (* (int *)data) = (int)WIFI_THREAD_STATE_CREATED; /* notify the creator of this thread, that it has been created */

	/* Inform parent that child thread created sucessfully and ready to run */
	res = sem_post(&wifi_thread_sem);
	if(res)
	{
	    WIFIH_INFO(("Releasing the semaphore failed, retval[%d]",res));	
	}

    /* notify the creator of this thread, that it ready to run */
    (* (int *)data) = (int)WIFI_THREAD_STATE_RUNNING; 

    while(bWifiManagerThread)
    {
        if(!bWifiManagerThreadAlwaysActive)
        {
            /* assume that sleep is required */ 
            bSleepRequired = 1;
        }
        else
        {
            /* some module has requested Wifi Manager to be always active. So do not sleep */
            bSleepRequired = 0;
        }
        
        WIFIH_INFO_EXTRA(("Before acquiring ifaceListMutex"));
        /* iterate over the interface objects */
        pthread_mutex_lock(&ifaceListMutex);
        
        ifaceObject = WIFI_GET_FIRST_IFACE_OBJECT();
        
        while(ifaceObject)       
        {            
#if 0
            WIFIH_INFO_EXTRA(("Mode[%d] state[%d] Sleep[%d] TimerCheck[%d]",ifaceObject->configuredMode, \
                                ifaceObject->state, bSleepRequired, bTimerCheckRequired));
#endif /* #if 0 */
                        
            switch(ifaceObject->configuredMode)
            {
                case XWIFI_OPERATING_MODE_MANAGED:
                {
                   
                    switch(ifaceObject->state)
                    {
                        case WIFI_STATE_STA_SCANNING:
                        case WIFI_STATE_STA_CONNECTED_SCANNING:
                            /* Wifi interface is in scanning state/connected scanning state. Get the scan results */
                                                        
                            res = wifi_manager_get_scan_results(ifaceObject);     
                            if(res == WIFI_SCAN_FAILED_NO_DEVICE)
                            {
                                 /* Remove the interface object from the interface object list */
                                 deleteWifiInterfaceObject(ifaceObject->ifName);
                                 ifaceObject = NULL;

                                 /* continue, so that ifaceObject is not NULL */
                                 continue;
                            }
                                bSleepRequired = 0;
                            break;
                            
                        case WIFI_STATE_STA_WPS_ENROLLING:
                        {
                            bSleepRequired = 0;

                            /* check if the WPS state is in triggered scan state. If so, then we need to get the Scan results */                            
                            if((ifaceObject->wpsSMInfo.wpsState) && \
                                (ifaceObject->wpsSMInfo.wpsState->state == WPS_STATE_SCAN_TRIGGERED))
                            {
                                res = wifi_manager_get_scan_results(ifaceObject); 
                                if(res == WIFI_SCAN_FAILED_NO_DEVICE)
                                {
                                     /* Remove the interface object from the interface object list */
                                     deleteWifiInterfaceObject(ifaceObject->ifName);
                                     ifaceObject = NULL;

                                     /* continue, so that ifaceObject is not NULL */
                                     continue;
                                }
                            }   
                        }
                            break;

                        case WIFI_STATE_NO_DEV:
                        {
                            /* the device has been plugged out. So delete the interface object for this interface */
                            WIFIH_INFO(("The wifi interface [%s] is in the state WIFI_STATE_NO_DEV :  Deleting the object from the device list",ifaceObject->ifName));
                            deleteWifiInterfaceObject(ifaceObject->ifName);
                            ifaceObject = NULL;
                            WIFIH_INFO(("Deleted the wifi interface object"));

                            /* continue, so that ifaceObject is not NULL */
                            continue;
                            
                        }
                        case WIFI_STATE_STA_CONNECTED:
                        case WIFI_STATE_STA_CONNECTING:
                        case WIFI_STATE_GETTING_CAPABILITIES:
                            /* in all these cases we want the wifi manager thread to be awake */
                            bSleepRequired = 0;
                        default:
                            break;
                            
                    }
                  
                }
                case XWIFI_OPERATING_MODE_MASTER:
                    break;

                default:
                    /* 
                        the interface is still not configured. 
                        Interface may be in GETTING_CAPABILITIES state. So do not put the Wifi Manager thread to sleep until it is completed
                    */
                    if(ifaceObject->state == WIFI_STATE_GETTING_CAPABILITIES)
                    {
                       // WIFIH_INFO(("%s is in WIFI_STATE_GETTING_CAPABILITIES",ifaceObject->ifName));
                        bSleepRequired = 0;
                    }
                    break;
                    
            }
           
            ifaceObject = WIFI_GET_NEXT_IFACE_OBJECT(ifaceObject);
        }
      
        /* call poll handler to see if there is any data available */
        res = wifi_poll_for_data();

        /* handle events */
        res = wifi_em_handle_event();

        #if 0
        /* handle any supplicant pae events */
        wifi_supp_pae_handle_event();

        /* handle any wps events */       
        wifi_wps_handle_event();
        #endif
        
        pthread_mutex_unlock(&ifaceListMutex);
        WIFIH_INFO_EXTRA(("After releasing ifaceListMutex"));        

        /* 
            handle the timer related functionality.
            wifi_timer.c calls the registered function pointers when the timer is expired.
            To let know wifi_timer.c that a second has elapse, we need to call wifi_tick_timer 
            If bTimerCheckRequired is set to true, it means that some has registered a timer with wifi_timer.c 
         */
        if(bTimerCheckRequired)        
        {   /* this is not a good way to do. Need to think of a proper time ticking mechanism */
            currTime = time(NULL);

            if(currTime - prevTime >= 1)
            {
                WIFIH_INFO(("timer expired :"));
                            
                /*one second has elapsed. Tick the timer */
                wifi_tick_timer_by(currTime);          
                WIFIH_INFO_EXTRA(("wifi_tick_timer_by Exit: currTime[%ld] prevTime[%ld]",currTime,prevTime));
            }

            prevTime = currTime;        
        }

        /* 
            if there is no need for the WiFi Manager thread to be active, then goto indefinite poll, till the following happens
            - a new Wifi interface is added by calling xwifi_get_capabilities
            - a registered wifi interface is requested for scanning
            - a registered wifi interface is requested to connect with an A.P.
            - or xwifi_terminate is called
        */
        if(bSleepRequired)
        {
            /* before going to sleep, delete all the (stray) events if any from the event queue */
           /* wifi_em_delete_all_events(); */
             
            WIFIH_INFO(("No work to do for this thread. Going to Sleep until a manager event is recieved")); 
            res = wifi_manager_sleep_till_woken_up();

            if(res == WIFI_INTERNAL_EVENT_TERMINATE)
            {
                WIFIH_INFO(("terminate event received. Terminating the thread"));
                break;
            }
            WIFIH_INFO(("Got some work to do. Received manager event"));
        }        
        else
        {
            /* relinquish the task */          
            WIFIH_INFO_EXTRA(("Sleeping for [%ld] ms",managerSleepTime));
            sleep_for(managerSleepTime);
        }
        
    }

    WIFIH_EXIT_VOID();
    return 0;
}


/**
*   @brief This function sets the wifi manager event.
*   @param[in] event - wifi manager event to be set. Has to be one of WIFI_INTERNAL_EVENT_* constants
*/
int wifi_managet_set_internel_event(int event)
{
    int res;

    WIFIH_ENTER();
    
    res = write(wifiManagerFifo[WRITE_FD],&event,sizeof(event));

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function indefinitely polls for the wifi manager fifo, till a new event is generated
*   
*          By having this function, wifi manager can be put into sleep, if no work has to be done by it.
*          Wifi Manager thread should be active if
*            - Scanning is going on
*            - Connecting to an A.P
*            - Connected to an A.P. Once connected, wifi manager thread should be active to check the status of the connection
*              periodically and to carry out the 4 Way handshake when ever initiated by the A.P (when reAuth timer expires in the A.P)
*/
static int wifi_manager_sleep_till_woken_up(void)
{   
    int res;
    struct pollfd fds[1];
    int managerEvent;

    WIFIH_ENTER();
    do
    {
    
        memset(fds,0,sizeof(fds));
        
        fds[0].fd = wifiManagerFifo[READ_FD];
        fds[0].events = POLLIN;

        WIFIH_INFO(("Going to indefinite poll. Will be woken up on receiving manager event"));
        /* poll indefinetly */
        res = poll(fds,1,-1);

        WIFIH_INFO(("Returned from Poll. Got some event."));
        /* handle the event */
        if(res > 0)
        {
            managerEvent = 0;
            read(wifiManagerFifo[READ_FD],&managerEvent,sizeof(managerEvent));      

            WIFIH_INFO(("managerEvent = [%d]",managerEvent));
            
            switch(managerEvent)
            {
                case WIFI_INTERNAL_EVENT_FIRST_INTERFACE_ADDED:
                case WIFI_INTERNAL_EVENT_SCAN_REQUESTED:
                case WIFI_INTERNAL_EVENT_CONNECT_REQUESTED:
                case WIFI_INTERNAL_EVENT_WPS_REGISTRATION_INITIATED:
                case WIFI_INTERNAL_EVENT_WPS_SCAN_INTERNAL:
                case WIFI_INTERNAL_EVENT_ALWAYS_ACTIVE:
                    WIFIH_INFO(("Valid event received"));
                    res = managerEvent;
                    break;
                case WIFI_INTERNAL_EVENT_TERMINATE:
                    WIFIH_INFO(("TERMINATE EVENT recieved"));
                    bWifiManagerThread = 0;
                    res = managerEvent;
                    break;
                default:
                    /* lets continue polling, since the event is not a proper one */
                    res = 0;
                    break;
            }
        }

        
    }while(res <= 0);

    WIFIH_EXIT_VOID();
    return res;
}



/**
*   @brief This function sets the Wifi state for the wifi interface - ifName. 
*   @param[in] ifName - name of thw wifi interface
*   @param[in]ifaceState - should be one of WIFI_STATE_* constants
*/

int wifi_manager_set_iface_state(const XWifiIfName ifName, int ifaceState)
{
    WifiIfaceObject *ifaceObject;
    int res;

    WIFIH_ENTER();
    do
    {
        res = -1;

        /* check if the wifi interface is in the interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        switch(ifaceState)
        {
            case WIFI_STATE_STA_IDLE:
                wifi_manager_set_sleep_time(WIFI_MANAGER_DEFAULT_SLEEP_TIME);  
                res = 0;
                ifaceObject->state = ifaceState;
                break;
                
            case WIFI_STATE_STA_CONNECTING:
            case WIFI_STATE_STA_CONNECTED:
                if(ifaceObject->state == WIFI_STATE_STA_WPS_ENROLLING)  
                {
                    /* 
                        If the iface present state is WPS_ENROLLING, it means that the WPS module has internally 
                        initiated connecting to the A.P. So do not set the state to the new value 
                    */
                    res = -1;

                    if(ifaceState == WIFI_STATE_STA_CONNECTED)
                    {
                        /* Notify WPS module that Connected to AP is success, so that EAPOL Start can be sent */
                        wifi_wps_set_event(ifName,WPS_EVENT_INITIATE);
                    }
                    break;
                }
           
            default:
                res = 0;
                ifaceObject->state = ifaceState;
        }
        
            
    }while(0);

    WIFIH_EXIT(res);
    return res;
        
}


/**
*   @brief This function returns the Wifi state for the wifi interface - ifName. 
*   @param[in] ifName - name of the wifi interface
*   @return retuns the wifi interface state on success, -1 on failure
*/
int wifi_manager_get_iface_state(const XWifiIfName ifName)
{
	WifiIfaceObject *ifaceObject;
	
	ifaceObject = getWifiInterfaceObject(ifName);

	if(!ifaceObject)
		return -1;

	return ifaceObject->state;
}


/**
*   @brief This function gets the scan results for the wifi interface object ifaceObject
*          by calling the wifiConfigOps->get_scan_results function
*/
static int wifi_manager_get_scan_results(WifiIfaceObject *ifaceObject)
{
    int res;


    /* check if get_scan_results is implmented by the configOps */
    if(!ifaceObject->configOps->get_scan_results)
    {
        return -1;        
    }


   
    res = ifaceObject->configOps->get_scan_results(ifaceObject->ifName);   

    switch(res)
    {
        case WIFI_SCAN_COMPLETED:
            /* 
                scan completed. Set the state to IDLE and fire the SCAN_COMPLETED event to the client 
                if the iface state is scanning, else do nothing.
            */
            if((ifaceObject->state == WIFI_STATE_STA_SCANNING) || \
                (ifaceObject->state == WIFI_STATE_STA_CONNECTED_SCANNING))            
            {
				noOfScanIterations++;
                if(noOfScanIterations < maxScanIterations)
                {
                    WIFIH_INFO(("Calling scan again : noOfScanIterations = [%d]",noOfScanIterations));					
                    ifaceObject->configOps->start_scan(ifaceObject->ifName,0);					
                    /* sleep for 500 milliseconds */					
                    sleep_for(500);
                }
                else
                {
                    WIFIH_INFO(("WIFI_SCAN_COMPLETED : adding COMPLETED event"));
                    wifih_add_event(XWIFI_EVENT_SCAN_COMPLETED,ifaceObject->ifName);
                    ifaceObject->state=((ifaceObject->state == WIFI_STATE_STA_CONNECTED_SCANNING)?WIFI_STATE_STA_CONNECTED:WIFI_STATE_STA_IDLE);              
                }
            }
            else
            {
                /* 
                    Wifi interface is in WIFI_STATE_STA_WPS_ENROLLING. Notify the WPS state machine of scan status
                */
                WIFIH_INFO(("Scan completed : Setting WPS Event : WPS_EVENT_PROCESS_SCAN_RESULTS"));
                wifi_wps_set_event(ifaceObject->ifName,WPS_EVENT_PROCESS_SCAN_RESULTS);
            }
            break;

        case WIFI_SCAN_FAILED_TRY_LATER:
            /* Need to call wifi_manager_get_scan_results after some time*/
            /* its not a good way to do, but lets sleep for 100 msec and try again */
            WIFIH_INFO(("Scan not completed : wait for 100 msec"));            
            sleep_for(100);
            break;

        case WIFI_SCAN_FAILED_NO_DEVICE:           
            return WIFI_SCAN_FAILED_NO_DEVICE;

        case WIFI_SCAN_FAILED:
            /* Need to call wifi_manager_get_scan_results after some time*/
            /* its not a good way to do, but lets sleep for 3 seconds and try again */
            sleep_for(3000);
            break;

        case WIFI_SCAN_IN_PROGRESS:
            /* scanning is in progress */
            break;

        case WIFI_SCAN_NOT_STARTED:
            /* scan has not yet started*/
            break;
    }


    return 0;
}



/**
*   @brief This function returns true, if the wireless configuration driver for this interface has set the
*          bSupplicantRequired variable to true.
*          It returns false other wise.
*/
bool wifi_is_supplicant_required(const XWifiIfName ifName)
{
    bool retval;
    WifiIfaceObject *ifaceObject;
    retval = false;

    do
    {
        /* check if the wifi interface is in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        retval = ifaceObject->configOps->bSupplicantRequired;
    }while(0);

    return retval;
}


/**
*   @brief This function sets the Wifi Manager Manager thread to be always active,
*          even if there is no need to be active.
*
*   @param[in] active - if active is true, then the Wifi Manager thread will not go to sleep, instead it will be always active.
*                       if active is false, then the Wifi Manager thread will go to sleep if there is no work to do
*/
void wifi_manager_be_always_active(bool active)
{
    bWifiManagerThreadAlwaysActive = active;
    wifi_managet_set_internel_event(WIFI_INTERNAL_EVENT_ALWAYS_ACTIVE);
}


void wifi_manager_timer_handler(const char *ifName,int timerId)
{
    WifiIfaceObject *ifaceObject;
    
    WIFIH_ENTER();

    ifaceObject = getWifiInterfaceObject(ifName);
    if(!ifaceObject)
    {
        WIFIH_INFO(("WifiIfaceObject for [%s] is NULL",ifName));
        return;
    }

    WIFIH_INFO(("timer id = [%d] : Timer id for [%s] : [%d]",timerId,ifName, timerId - ifaceObject->timerBaseIndex));
    switch(timerId - ifaceObject->timerBaseIndex)
    {
        case WIFI_WPS_TIMER_WALKTHROUGH:
            /* WPS timer has expired. Fire the WPS_FAILURE event to the client and set the inteface state to IDLE */
            WIFIH_INFO(("WPS Timer expired.,Firing the event XWIFI_EVENT_WPS_REGISTRATION_FAILED to the client"));
            wifih_add_event(XWIFI_EVENT_WPS_REGISTRATION_FAILED, ifName);
            ifaceObject->state = WIFI_STATE_STA_IDLE;
            break;
    }
    WIFIH_EXIT_VOID();
}



/**
*   @brief This function handles the device plug out scenario
*/
int wifi_manager_dev_plugged_out(char *ifName)
{
    
    WifiIfaceObject *ifaceObject;
    
    WIFIH_ENTER();

    WIFIH_INFO(("ifName = [%s]",ifName));
    ifaceObject = getWifiInterfaceObject(ifName);
    if(!ifaceObject)
    {
        WIFIH_INFO(("WifiIfaceObject for [%s] is NULL",ifName));
        return -1;
    }

    /* set the device state to plugge out */
    ifaceObject->state = WIFI_STATE_NO_DEV;
    return 0;
}


/**
*   @brief This function deletes the scan list of the wifi interface. Before deleting it, 
           it acquires the ifaceListMutex so that the manager thread is not accessing the scan list 
*/
int wifi_manager_delete_scan_list(const XWifiIfName ifName)
{
    WifiIfaceObject *ifaceObject;
    
    WIFIH_ENTER();

    WIFIH_INFO(("ifName = [%s]",ifName));
    ifaceObject = getWifiInterfaceObject(ifName);
    if(!ifaceObject)
    {
        WIFIH_INFO(("WifiIfaceObject for [%s] is NULL",ifName));
        WIFIH_EXIT_VOID();
        return -1;
    }

    /* acquire the mutex */
    pthread_mutex_lock(&ifaceListMutex);
    WIFIH_INFO(("Acquired the ifaceListMutex"));

    /* now delete the scan list of the interface */    
    if(ifaceObject->state == WIFI_STATE_STA_SCANNING)
        deleteWifiScanInfoListOf(ifName); 
    else if(ifaceObject->state == WIFI_STATE_STA_CONNECTED_SCANNING)
        deleteWifiScanInfoListExceptConnected(ifName);

    /* release the mutex */
    pthread_mutex_unlock(&ifaceListMutex);
    WIFIH_INFO(("Released the ifaceListMutex"));

    WIFIH_EXIT_VOID();
    return 0;
}


void wifi_manager_set_sleep_time(long milliSeconds)
{
    WIFIH_ENTER();

    WIFIH_INFO(("New sleep value is [%ld] ms",milliSeconds));
    managerSleepTime = milliSeconds;
    
    WIFIH_EXIT_VOID();
}

void wifi_manager_get_scan_iteration_count(uint32_t *ScanIterationCount)
{
    WIFIH_ENTER();

    if(NULL != ScanIterationCount)
    {
        *ScanIterationCount = maxScanIterations;
    }
    
    WIFIH_EXIT_VOID();

    return;
}

/* end of file */
