/**
*   @file hotplug_helper.c
*
*   @brief Implements the hotplug helper APIs
*
*   Copyright (c) NDS Limited 2009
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
*/

/**
*   @mainpage Hotplug Helper API reference
*
*   @section intro Introduction
*   Hotplug Helper library is part of FUSIONOS interface which provides api's for the client
*   in an Operating System independent manner.
*
*   The Hotplug Helper API library uses calls to the underlying native operating system
*   to provide the required functionality.
*
*   @section features Library Features
*   The functionality offered by the API library is:
*       - detecting the insertion and removal of supported hotplug devices
*
*   @section Implementation
*
*   @section Thread Safety.
*   All functions provided in the API library shall be serialised, unless explicitly stated
*   in the description section for a specific group of functions.
*
*   The functionality of this API library shall be provided in the form of a library,
*   bound to a single Fusion-OS Client process. Any other client process requiring this functionality
*   shall access it through this Client process using an inter process communication mechanism.
*
*   @section transactionModel Transaction Model
*   All the functions of this API library shall be transactional. They shall complete successfully or fail
*   gracefully, maintaining the pre-call state.
*
*   @section memoryModel Memory Model
*   The client shall be responsible for allocating and freeing any arrays or memory buffers supplied
*   to the API library.
*   The API library shall never pass a pointer to memory that it has allocated back to the client.
*   The API library shall never modify the client supplied memory pointer.
*
*   @section errorhandling Error Handling
*   Parameter checking is not required to be done by any function in this library except where
*   explicitly mentioned. The clients of this API library can be trusted. If a client passes an invalid
*   parameters to the function, the behavior is undefined.
*
*   @section msglog Debug Message Logging
*   Hot-plug Helper library shall output the debug messages on the console. It uses the standard printf calls
*   to dump the debug messages.
*
*   @section limitations Limitations
*   The Hot-Plug Management API's :
*       - only manages the detection of the insertion and removal of supported hot-plug devices
*       - does not bind or unbind the driver for the supported hot-plug devices
*       - the client has to make use of other configuration APIs to configure the hot-plug devices
*
*
*/

/**
    Include files
*/
#include <stdio.h>
#ifndef __USE_UNIX98
#define __USE_UNIX98    /* Needed for PTHREAD_PRIO_INHERIT */
#endif
#ifndef __USE_GNU
#define __USE_GNU   /* Needed for PTHREAD_MUTEX_ROBUST_NP */
#endif
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>

#include <sys/time.h>

#ifdef HOTPLUG_SUPPORTED
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/types.h>
#include <sys/fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/netlink.h>
#include <sys/resource.h>
#include <sys/utsname.h>

#ifdef HOTPLUG_HELPER_DEBUG
#include <assert.h>
#endif
#endif



#include "nds/xhotplug.h"
#include "hotplug_handler.h"
#include "hotplug_usb_priv.h"
#include <time.h>
#include <semaphore.h>
#include "hotplug_config.h"

#ifndef HOTPLUG_SUPPORTED
 #define HOTPLUGH_STUB_INFO(fmt) \
        do { \
            printf("HOTPLUG_SUPPORTED macro not defined : function stubbed \n"); \
        }while(0)
/* empty implementation for all the hotplug helper API functions */
int32_t xhotplug_initialise(const int priority) {HOTPLUGH_STUB_INFO(); return -1; }
void xhotplug_terminate(void) { HOTPLUGH_STUB_INFO(); return; }
int xhotplug_open_event_queue(void) { HOTPLUGH_STUB_INFO(); return -1; }
void xhotplug_close_event_queue(const int fd) { HOTPLUGH_STUB_INFO(); return; }
int32_t xhotplug_subscribe_events(const int fd, const uint32_t eventMask) { HOTPLUGH_STUB_INFO(); return -1; }
int32_t xhotplug_get_event(const int fd, XHotplugEvent * const event) { HOTPLUGH_STUB_INFO(); return -1; }
#else

#define READ_FD     (0)
#define WRITE_FD    (1)

#define IOCTL_USBFS_IOCTL         _IOWR('U', 18, struct usbfs_ioctl)
#define IOCTL_USBFS_DISCONNECT  _IO('U', 22)
#define IOCTL_USBFS_CONNECT     _IO('U', 23)
/**
* @brief Max size of the Hot-plug device path.
*/
#define HOTPLUG_MAX_DEVPATH_LENGTH  256

/*#define E_GO break;*/

/* print an error msg to the log and goto the function exit point */
#define E_CND(val) {if (val != 0) {E_GO_ERR(val);} }

#define T_TRUE 1
#define T_FALSE 0

#define HP_NORMAL_POLL_TIMEOUT (30000)

/**
*   @brief keeps count of number of times hotplug_initialise function is called.
*
*   This variable is incremented everytime hotplug_initialise function is called and
*   set to zero when hotplug_terminate function is called
*/
static int hp_initialise_ct = 0;

extern HotPlugDevice *hpDeviceList;

/*****************************************************************************/
/*** GLOBAL ******************************************************************/
/*****************************************************************************/

/**
*   @brief pthread_t variable for hotplug helper thread
*/
static pthread_t        XhotPlug_kernel_device_listener_Thread;

pthread_mutex_t  XhotPlug_mutex;

pthread_mutexattr_t attr;
sem_t XhotPlug_sem;
/**
*   @brief to store the event queue file descriptors
*
*   [0] - stores the read fd
*   [1] - stores the write fd
*/
static int              XhotPlug_client_pipe_fd[2]      = {(-1),(-1)};

/**
*   @brief to store the termination pipe file descriptors
*
*   [0] - stores the read fd
*   [1] - stores the write fd
*
*   Used to notify the hotplug helper thread to terminate itself
*/
static int              XhotPlug_termination_pipe_fd[2] = {(-1),(-1)};


/**
*   @brief stores the event mask. OR of XHOTPLUG_EVENT_DEVICE_*
*/
static uint32_t         XhotPlug_client_event_mask = 0u;

/**
*    @brief stores the netlink socket fd for receiving the kernel uevent messages
*/
static int              XhotPlug_kernel_socket = (-1);


static int hotplug_kernel_connection_create_new(void);
static void hotplug_kernel_connection_close(void);

void hotplug_dispatchMsg(const HotPlugEvent_internal *hotplugEvent);

static void *hotplug_kernel_device_listener_main(void *arg);
static int hotplug_createPipe(int pipe_fd[2]);
void hotplug_display_baseline_version(void);


#if defined (HOTPLUG_HELPER_DEBUG)
static void hotplug_printKernelMsg(char *buff,int len);
static char*hotplug_device2str(uint32_t devideType);
static char*hotplug_deviceEvent2str(uint32_t event);
#endif

/*****************************************************************************/
/*** PUBLIC  INTERFACE *******************************************************/
/*****************************************************************************/
/**
*   @brief Initialiases the hotplug helper
*
*   This function creates the hotplug helper thread with the specified priority, wait for the thread to signal
*   that it is created.
*
*   This function returns immediately with success when called more than once.
*
*   @param[in] priority the priority to be used by the hotplug helper to create hotplug helper thread
*
*   @return On success returns 0, else returns -1
*/
int32_t xhotplug_initialise(const int priority)
{
    pthread_attr_t thread_attrib;
    struct sched_param    thread_sched_param;
    struct utsname uname_info;

    int res = 0;
    int hp_thread_created = HOTPLUG_THREAD_INITIALISE;

    do{

        HOTPLUGH_ENTER();

        hotplug_display_baseline_version();

    HOTPLUGH_INFO(("priority: %d",priority));

    HOTPLUGH_INFO(("_HOTPLUG_PLATFORM: %s",_HOTPLUG_PLATFORM));
    HOTPLUGH_INFO(("_HOTPLUG_HELPER_DEBUG: %s",_HOTPLUG_HELPER_DEBUG));
    HOTPLUGH_INFO(("_HOTPLUG_PACE_HID_CUSTOMIZATION: %s",_HOTPLUG_PACE_HID_CUSTOMIZATION));
    HOTPLUGH_INFO(("_HOTPLUG_COLD_UNPLUG_DEVICES_SUPPORT: %s",_HOTPLUG_COLD_UNPLUG_DEVICES_SUPPORT));
    HOTPLUGH_INFO(("_HOTPLUG_AUTO_UNBIND_SUPPORT: %s",_HOTPLUG_AUTO_UNBIND_SUPPORT));
    HOTPLUGH_INFO(("_HOTPLUG_FUSION_HOTPLUG_SUPPORTED: %s",_HOTPLUG_FUSION_HOTPLUG_SUPPORTED));
    HOTPLUGH_INFO(("_PACE_Y_CABLE_HDD_SUPPORT: %s",_PACE_Y_CABLE_HDD_SUPPORT));

    #ifdef HOTPLUG_SUBSYSTEM_HANDLER_V0
    HOTPLUGH_INFO(("HOTPLUG_SUBSYSTEM_HANDLER_V0 is defined"));
    #else
    HOTPLUGH_INFO(("HOTPLUG_SUBSYSTEM_HANDLER_V0 is NOT defined"));
    #endif

    #ifdef HOTPLUG_SUBSYSTEM_HANDLER_V1
    HOTPLUGH_INFO(("HOTPLUG_SUBSYSTEM_HANDLER_V1 is defined"));
    #else
    HOTPLUGH_INFO(("HOTPLUG_SUBSYSTEM_HANDLER_V1 is NOT defined"));
    #endif

    #ifdef NETLINK_MESSAGE_3G_USB_MODEM_FIX
    HOTPLUGH_INFO(("NETLINK_MESSAGE_3G_USB_MODEM_FIX is defined"));
    #endif

    #ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
    HOTPLUGH_INFO(("HELPER_USB_COMPOSITE_DEVICE_SUPPORT is defined"));
    #endif

    #ifdef FEATURE_USB_CAM
    HOTPLUGH_INFO(("USB CAM Support is defined"));
    #endif /*#ifdef FEATURE_USB_CAM*/

    if (!uname (&uname_info))
    {
        HOTPLUGH_INFO(("OS: %s, release: %s, version:%s, machine:%s", \
            uname_info.sysname,uname_info.release,uname_info.version,uname_info.machine));
    }

    if(hp_initialise_ct > 0)
    {
        /* the hotplug helper is already initialised. So return  */
        HOTPLUGH_EXIT(res);
        return res;
    }

        if(sem_init(&XhotPlug_sem, 0, 0) < 0)
        {
            HOTPLUGH_INFO(("sem_init failed, errno: %d",errno));
            E_CND (errno);
        }
        res = pthread_mutexattr_init (&attr);   E_CND (res);
        res = pthread_mutexattr_settype (&attr, PTHREAD_MUTEX_ERRORCHECK_NP); E_CND (res);
    #ifdef PTHREAD_PRIO_INHERIT
        res = pthread_mutexattr_setprotocol (&attr, PTHREAD_PRIO_INHERIT); E_CND (res);
    #endif
    #ifdef PTHREAD_MUTEX_ROBUST_NP
        res = pthread_mutexattr_setrobust_np (&attr, PTHREAD_MUTEX_ROBUST_NP); E_CND (res);
    #endif
        res = pthread_mutex_init (&XhotPlug_mutex, &attr); E_CND (res);

        /* initialize the client event mask */
        XhotPlug_client_event_mask = 0u;

        /* initialize new pthred attrib */
        res = pthread_attr_init(&thread_attrib); E_CND (res);

        /*CQ 901806: sched_policy should be set prior to sched_priority for linux threads.
        This order doesn't matter for nptl threads.*/
        /* set sched policy */
        res = pthread_attr_setschedpolicy(&thread_attrib,SCHED_RR); E_CND (res);

        /* set pthread priority */
        res = pthread_attr_getschedparam(&thread_attrib, &thread_sched_param); E_CND (res);
        thread_sched_param.sched_priority = priority;
        res = pthread_attr_setschedparam(&thread_attrib, &thread_sched_param); E_CND (res);

        /* CQ789677 */
        /* set inherit sched*/
        res = pthread_attr_setinheritsched(&thread_attrib,PTHREAD_EXPLICIT_SCHED); E_CND (res);

        /* create listener thread */
        res = pthread_create(&XhotPlug_kernel_device_listener_Thread, &thread_attrib, hotplug_kernel_device_listener_main, &hp_thread_created); E_CND (res);

        /*wait till child release the semaphore*/
        if(sem_wait(&XhotPlug_sem) < 0)
        {
            HOTPLUGH_INFO(("Waiting for semaphore failed, errno:%d",errno));
        }
    #if 0
        /*Release the semaphore*/
        if(sem_post(&XhotPlug_sem) < 0)
        {
            HOTPLUGH_INFO(("Releasing the semaphore failed, errno:%d",errno));
        }
    #endif
        if(hp_thread_created < HOTPLUG_THREAD_SUBSYSTEM_HANDLER_SUCCESS)
        {
            HOTPLUGH_INFO(("Thread initialisation failed, hp_thread_created:%d",hp_thread_created));
            res = -1;
            E_CND (res);
        }

        #ifdef HOTPLUG_HELPER_DEBUG
        {
            memset(&thread_sched_param,0,sizeof(thread_sched_param));
            pthread_getschedparam(XhotPlug_kernel_device_listener_Thread,&res, &thread_sched_param);
            char policy[30];
            memset(policy,0,sizeof(policy));
            switch(res)
            {
                case SCHED_RR:
                    strcpy(policy,"SCHED_RR");
                    break;

                case SCHED_FIFO:
                    strcpy(policy,"SCHED_FIFO");
                    break;

                case SCHED_OTHER:
                    strcpy(policy,"SCHED_OTHER");

                default:
                    strcpy(policy,"UNKNOWN");
                    break;

            }
            HOTPLUGH_INFO(("Hotplug thread created with policy [%d - %s] : priority [%d]\n", res,policy,thread_sched_param.sched_priority));
        }
        #endif

        #ifdef HOTPLUG_PACE_HID_CUSTOMIZATION
            HOTPLUGH_INFO(("HOTPLUG_PACE_HID_CUSTOMIZATION macro is defined"));
        #endif
        /*initilisation success */
        hp_initialise_ct++;

        res = 0;
        /* destroy semaphore, we don't need this anymore */
        if(sem_destroy(&XhotPlug_sem) < 0)
        {
            HOTPLUGH_INFO((" semaphore destroy failed, errno:%d",errno));
        }
    }while(0);

    /*destroy the pthred attribute*/
    pthread_attr_destroy(&thread_attrib);

    if (res != 0){
        pthread_mutex_destroy(&XhotPlug_mutex);

        res = pthread_mutexattr_destroy(&attr);
        if(res != 0)
        {
            HOTPLUGH_INFO(("pthread_mutexattr_destroy failed, errno = %d",res));
        }

        /* destroy semaphore */
        if(sem_destroy(&XhotPlug_sem) < 0)
        {
            HOTPLUGH_INFO((" semaphore destroy failed, errno:%d",errno));
        }

        res = (-1);
        errno = ENOMEM;
    }


    HOTPLUGH_EXIT(res);
    return res;
}

/**
*   @brief Terminates the hotplug helper
*
*   This function signals for the hotplug helper thread to terminate.
*   This function returns after the hotplug helper thread is terminated.
*
*   @return void
*
*/

void xhotplug_terminate(void){
    int res;

    HOTPLUGH_ENTER();

    if(!hp_initialise_ct)
    {
        HOTPLUGH_INFO(("this function is called before caling xhotplug_initialise"));
        HOTPLUGH_EXIT_VOID();
        return ;
    }

    hp_initialise_ct = 0;

    /* signal the kernel listerner theread to shut down by writing to the termination pipe */
    HOTPLUGH_INFO(("terminating kernel listener thread, waiting for the thread to terminate"));
    write(XhotPlug_termination_pipe_fd[WRITE_FD],"exit",sizeof ("exit"));

    /* wait for kernel listerner theread to terminate */
    pthread_join(XhotPlug_kernel_device_listener_Thread, NULL);

    /* destroy mutex */
    pthread_mutex_destroy(&XhotPlug_mutex);

    res = pthread_mutexattr_destroy(&attr);
    if(res != 0)
    {
        HOTPLUGH_INFO(("pthread_mutexattr_destroy failed, errno = %d",res));
    }
    /* delete the hotplug device list */
    hotplug_deleteall_hp_devices();
    HOTPLUGH_EXIT_VOID();
}


/**
*   @brief Open the event queue and return a file descriptor to the client
*
*   The file descriptor can be used by the client to poll for events from this API library.
*
*   @see xhotplug_close_event_queue
*   @sa xhotplug_subscribe_events
*   @sa xhotplug_get_event
*
*   @return file descriptor of the event queue
*
*/

int xhotplug_open_event_queue(void){
    int res = 0;

    do{

        HOTPLUGH_ENTER();

        /* create pipe for passing device notification to client */
        res = hotplug_createPipe(XhotPlug_client_pipe_fd); E_CND (res);
    }while(0);

    /* in case of error return -1 */
    if (res != 0){
        errno = ENOMEM;
        HOTPLUGH_INFO(("ENOMEM: returning -1"));
        return (-1);
    }

    HOTPLUGH_INFO(("open client_pipe fd[r]:%d, fd[w]:%d",
            XhotPlug_client_pipe_fd[READ_FD],
            XhotPlug_client_pipe_fd[WRITE_FD]));

    HOTPLUGH_EXIT_VOID();
    /* return the FD. The client will listen for notifications on this FD.*/
    return XhotPlug_client_pipe_fd[READ_FD];
}


/**
*   @brief Close the event queue previously opened using xhotplug_open_event_queue
*
*   The file descriptor previosly opened by the client is closed. All event subscriptions are cancelled and
*   any pending events are cleared .
*
*   @param[in] fd - file descriptor of the event queue to be closed
*   @see xhotplug_open_event_queue
*   @sa xhotplug_subscribe_events
*   @sa xhotplug_get_event
*   @return void
*
*/

void xhotplug_close_event_queue(const int fd){

    HOTPLUGH_ENTER();

    HOTPLUGH_INFO(("closing client write fd %d,client read fd: %d",XhotPlug_client_pipe_fd[WRITE_FD],fd));

    /* close client pipe */
    close (fd);
    close (XhotPlug_client_pipe_fd[WRITE_FD]);
    XhotPlug_client_pipe_fd[WRITE_FD] = -1;

    HOTPLUGH_EXIT_VOID();
}


/**
*   @brief Subscribe to the events that the hotplug library can report to the client.
*
*   This client is reported of the events which it subsribes to using this function.
*
*   @param[in] fd - file descriptor of the event queue
*   @param[in] eventMask - A bitmask of events to be subscribed for. Zero or more of the XHOTPLUG_EVENT_DEVICE_* constants.
*
*   @see xhotplug_open_event_queue
*   @sa xhotplug_close_event_queue
*   @sa xhotplug_get_event
*
*   @return On success returns 0, else returns -1
*
*/
int32_t xhotplug_subscribe_events(const int fd, const uint32_t eventMask){
    int res  = 0;

    do{
        HOTPLUGH_ENTER();
        HOTPLUGH_INFO(("subscribe events on fd: %d, eventmask: 0x%x", fd,eventMask));

        /* since setting event mask is a critical section (we do not want XhotPlug_client_event_mask
           to change checking if a specific message should be send to the client)   we do lock and unlock */
        res = pthread_mutex_lock( &XhotPlug_mutex );  E_CND (res);
        XhotPlug_client_event_mask = eventMask;
        res = pthread_mutex_unlock( &XhotPlug_mutex ); E_CND (res);
    }while(0);

    /* in case of error return -1 */
    if (res != 0){
        errno = ENOMEM;
        res = (-1);
    }

    HOTPLUGH_EXIT(res);
    return res;
}

/**
*   @brief retrieves an event from the event queue
*
*   Prerequisites:
*       -   The event queue is open
*       -   The client has polled the event queue file descriptor and detected an event
*
*   @param[in] fd - file descriptor of the event queue
*
*   @param[out] event - Pointer to a structure XHotplugEvent containing the event generated by the hotplug helper library
*
*   @return On success returns 0, else returns -1
*/
int32_t  xhotplug_get_event(const int fd, XHotplugEvent * const event){
    int res  = 0;
    HotPlugEvent_internal hotPlugEventInt;

    do{
        HOTPLUGH_ENTER();

        /* Since thee data that is written to the pipe is allways in size of XHotplugEvent.
           We check if the size of the data we read from the queue is the same size */
        if ( (sizeof(HotPlugEvent_internal)) != (read(fd,&hotPlugEventInt,sizeof(HotPlugEvent_internal))) ){
            res = -1;
            E_CND (res);
        }

        /* check that there is enough space in the XHotplugEvent.name (that was allocated by the client)
           to copy the device name. the space is NOT enough if less the the size of the
           device_name(without null terminator) + 1(null terminator)  */
        if (strlen(hotPlugEventInt.device_name) >= event->device.length){
            res = -1;
            E_CND(res);
        }

        /* copy the data from struct HotPlugEvent_internal to struct XHotplugEvent */
        event->device_type = hotPlugEventInt.device_type;
        event->event = hotPlugEventInt.event;
        strncpy(event->device.name,hotPlugEventInt.device_name,(event->device.length - 1));
        event->device.name[event->device.length -1] = '\0';
        event->device.length = strlen(event->device.name) ; /*We have to return exact length*/

        HOTPLUGH_INFO(("fd: %d, deviceType:0x%x, event:0x%x, device Name: %s",fd,event->device_type,event->event,event->device.name));
    }while(0);

    /* in case of error return -1 */
    if (res != 0){
        errno = EOVERFLOW;
        res = (-1);
    }
    HOTPLUGH_EXIT(res);
    return res;
}


/*****************************************************************************/
/*** PRIVATE FUNCTIONS *******************************************************/
/*****************************************************************************/


/**
*   @brief poll timeout value
*   The hotplug helper thread polls the netlink socket fd for the kernel messages.
*   This variable defines the timeout value for this poll
*
*/
static int hp_poll_timeout = HP_NORMAL_POLL_TIMEOUT;


/**
*   @brief hotplug helper thread function
*
*   This function is the core of the hotplug helper.
*
*   This function does the following
*       - creates netlink socket (NETLINK_KOBJECT_UEVENT) to receive the kernel messages for the hotplug events
*
*       - creates a termination pipe for the termination notification
*
*       - starts polling for the kernel messages in a loop
*
*       - receives the kernel message if the poll signals
*
*       - checks that the message starts with add@ or remove@. If not, it ignores the message and goes back to poll
*
*       - calls the function hotplug_parse_and_process_msg to parse and process the received message and goes back to poll
*
*       - comes out of the loop if it receives the termination notification when the client calls xhotplug_terminate
*
*       - closes the netlink socket, does some clean up and exits
*/
static void *hotplug_kernel_device_listener_main(void *arg)
{

    int len;
    int res = 0;
    static char buff[1024];
    HotPlugEvent_internal hotPlug_event;
    struct pollfd fds[2];
    HotPlugEventData hotPlugEventData;
    int thread_status = HOTPLUG_THREAD_CREATE_SUCCESS; /* notify the creator of this thread, that it is just created */

    do{
        HOTPLUGH_ENTER();

       #ifdef HOTPLUG_HELPER_DEBUG
       {
            struct sched_param  thread_sched_param;
            char policy[30];

            memset(&thread_sched_param,0,sizeof(thread_sched_param));
            pthread_getschedparam(XhotPlug_kernel_device_listener_Thread,&res, &thread_sched_param);

            memset(policy,0,sizeof(policy));
            switch(res)
            {
                case SCHED_RR:
                    strcpy(policy,"SCHED_RR");
                    break;

                case SCHED_FIFO:
                    strcpy(policy,"SCHED_FIFO");
                    break;

                case SCHED_OTHER:
                    strcpy(policy,"SCHED_OTHER");

                default:
                    strcpy(policy,"UNKNOWN");
                    break;

            }
            HOTPLUGH_INFO(("Hotplug thread created with policy [%d - %s] : priority [%d]\n", res,policy,thread_sched_param.sched_priority));
        }
        #endif

        /* create a new socket with the kerenl for receive kernel device notifications */
        res = hotplug_kernel_connection_create_new(); E_CND(res);
        HOTPLUGH_INFO(("Open kernel connection on fd:%d",XhotPlug_kernel_socket));

        /* notify the creator of this thread, that socket creation is success */
        thread_status = (int)HOTPLUG_THREAD_SOCKET_CREATE_SUCCESS;

        /* initialize the buffer */
        memset(buff, 0, sizeof (buff));
        memset (&hotPlug_event,0,sizeof(HotPlugEvent_internal));
        memset (&hotPlugEventData,0,sizeof(hotPlugEventData));


        /* create a pipe for termination notifications*/
        res = hotplug_createPipe (XhotPlug_termination_pipe_fd); E_CND(res);
        HOTPLUGH_INFO(("Open termination pipe on fd[r]:%d, fd[w]:%d",
                    XhotPlug_termination_pipe_fd[READ_FD],
                    XhotPlug_termination_pipe_fd[WRITE_FD]));

        /* notify the creator of this thread, that termination pie creation is success */
        thread_status = (int)HOTPLUG_THREAD_TERMPIPE_CREATE_SUCCESS;

        /* set pollfd for kernel socket notifications */
        memset(fds,0,sizeof(fds));

        fds[0].fd = XhotPlug_kernel_socket;
        fds[0].events = POLLIN;

        /* set pollfd for termination notifications */
        fds[1].fd = XhotPlug_termination_pipe_fd[READ_FD];
        fds[1].events = POLLIN;


        /* initialise the hotplug handler for subsystem handlers */
        res = hotplug_handler_init();
        E_CND(res);

        thread_status = HOTPLUG_THREAD_SUBSYSTEM_HANDLER_SUCCESS;

        /*Add all cold plugged devices to the hotplug helper device list.*/
        hotplug_create_coldplug_device_list();

        (* (int *)arg) = (int)thread_status; /* notify parent */

        /*Inform parent that child is done with basic setup*/
        if(sem_post(&XhotPlug_sem) < 0)
        {
            HOTPLUGH_INFO(("Releasing the semaphore failed, errno:%d",errno));
        }



        /* the next while block is an endless loop. It is used for:
           1. recieving and handle kernel notifications.
           2. breaking the loop when there is data written on the termination
           pipe (look in xhotplug_terminate implementation)
           This is being done by polling on the two file descriptors*/



        while (1){
            memset(&hotPlugEventData,0,sizeof(hotPlugEventData));
            res = poll(fds,2,hp_poll_timeout);

            /*MSCQ1720605 : xhotplug_terminate() not returning due to recv() blocking call*/
            if(res <= 0)
            {
                if(hotplug_is_hp_device_in_pending_state())
                {
                    /*
                        There is some device in the pending state ie, a device has been plugged whose driver is not present with the kernel
                        ASSERT in the debug build
                    */

                    HOTPLUGH_INFO(("\n\n\n\n ---------------- \n\t"
                                " %s(). Line %d: Did not get the hotplug event for the USB device. Please check if the driver is part of the kernel or not. ASSERTING \n"
                                " ---------------- \n\n\n",
                                __FUNCTION__, __LINE__));
    #if defined (HOTPLUG_HELPER_DEBUG)
                    system("cat /proc/bus/usb/devices");
    #endif
                    DEBUG_ASSERT();
                }


                /* continue polling */
                continue;
            }
            /* in case the activity was on the termination pipe break the loop and terminate the thread*/
            if (fds[1].revents != 0){
                break;
            }

            /* If we arrived here then it must be a notification from the kernel */
            len = recv(XhotPlug_kernel_socket,(void *)buff,sizeof (buff),0);

    #if defined (HOTPLUG_HELPER_DEBUG)
           hotplug_printKernelMsg(buff,len);
    #endif

            /* first check that the notification start with "add@" or "remove@". if not ignore the kernel message.*/
            if (strstr (buff,"add@") != NULL){
                /* hotPlug_event.event = XHOTPLUG_EVENT_DEVICE_PLUGGED; */
                hotPlugEventData.action = HOTPLUG_ACTION_ADD;
            }
            else if (strstr(buff,"remove@") != NULL){
                /* hotPlug_event.event = XHOTPLUG_EVENT_DEVICE_UNPLUGGED; */
                hotPlugEventData.action = HOTPLUG_ACTION_REMOVE;
            }
            else{
                continue;
            }

            /* call     hotplug_parse_and_process_msg function to parse and process the kernel message */
            hotplug_parse_and_process_msg(buff,len,&hotPlugEventData);

        }/* end of endless loop*/
    }while(0);

    /* if we arrive here thread is going to be terminated */


    /*Release the semaphore in failed case to unblock the parent*/
    if((res<0) && (thread_status < (int)HOTPLUG_THREAD_SUBSYSTEM_HANDLER_SUCCESS))
    {
        (* (int *)arg) = (int)thread_status; /* notify parent */
        if(sem_post(&XhotPlug_sem) < 0)
        {
            HOTPLUGH_INFO(("Releasing the semaphore failed, errno:%d",errno));
        }
    }

    /* close kernel connection (socket) */
    hotplug_kernel_connection_close();

    HOTPLUGH_INFO(("closing termination pipe on fd[r]:%d, fd[w]:%d",
                XhotPlug_termination_pipe_fd[READ_FD],
                XhotPlug_termination_pipe_fd[WRITE_FD]));

    /* close termination pipe by closing both file descriptiors */
    close(XhotPlug_termination_pipe_fd[READ_FD]);
    close(XhotPlug_termination_pipe_fd[WRITE_FD]);

    HOTPLUGH_INFO(("Kernel listener thread terminated res = %d",res));
    HOTPLUGH_EXIT(res);
    pthread_exit(&res);
}


/****************************************************************************/

/**
*   @brief opens a netlink socket and binds it to the hotplug_helper process, to receive the kernel
*   uevent messages.
*
*   This function opens a netlink socket of SOCK_DGRAM and  NETLINK_KOBJECT_UEVENT protocol
*   @return 0 on successful creation and binding of the netlink socket, -1 on failure
*
*/
static int hotplug_kernel_connection_create_new(void)
{
    int res = 0;
    struct sockaddr_nl snl;

    do{
        HOTPLUGH_ENTER();

        /* open a socket for receiving notificatios from kernel */
        XhotPlug_kernel_socket = socket(PF_NETLINK, SOCK_DGRAM, NETLINK_KOBJECT_UEVENT);
        if (XhotPlug_kernel_socket == -1) {
            res = -1;
            E_CND(res);
        }

        snl.nl_family = PF_NETLINK;
        snl.nl_pid = getpid();
        snl.nl_groups = 1;

        /* bind */
        res = bind(XhotPlug_kernel_socket,(struct sockaddr*)&snl, sizeof(struct sockaddr_nl)); E_CND(res);
        HOTPLUGH_INFO(("listening to kernel on socket: 0x%x", XhotPlug_kernel_socket));
    }while(0);

    /* in case of error close socket if it was opened */
    if (res < 0){
        hotplug_kernel_connection_close();
    }

    HOTPLUGH_EXIT(res);
    return res;
}

/****************************************************************************/

/**
*   @brief closes the netlink socket opened by the function hotplug_kernel_connection_create_new
*/
static void hotplug_kernel_connection_close(void)
{
    HOTPLUGH_ENTER();
    if (XhotPlug_kernel_socket != -1){
        close(XhotPlug_kernel_socket);
        XhotPlug_kernel_socket = -1;
    }

    HOTPLUGH_EXIT_VOID();
}


/****************************************************************************/
/**
*   @brief writes an hotplug event into the event queue
*
*   @param[in] hotplug_event - hotplug event to be written to the event queue
*
*   @return void
*
**/
void hotplug_dispatchMsg(const HotPlugEvent_internal *hotplugEvent){
    int sendEvent = 0;

    HOTPLUGH_ENTER();

    /* check if the hotplug event is in the client event mask */
    if ((XhotPlug_client_event_mask & hotplugEvent->event) != 0 ){
        sendEvent = 1;
    }


    HOTPLUGH_INFO(("deviceType:0x%x, event:0x%x, device Name: %s",hotplugEvent->device_type,hotplugEvent->event,hotplugEvent->device_name));
    HOTPLUGH_INFO(("hotplug_dispatchMsg: %s event to client, %s, %s, dev name: %s",
                (sendEvent?"send":"NOT SEND"),
                hotplug_device2str(hotplugEvent->device_type),
                hotplug_deviceEvent2str(hotplugEvent->event),
                hotplugEvent->device_name));

    /* write hotplug internal event into client queue */
    HOTPLUGH_INFO(("sendEvent = %d",sendEvent));


    if (sendEvent){
        HOTPLUGH_INFO(("writing to the write fd : %d",XhotPlug_client_pipe_fd[WRITE_FD]));
        write(XhotPlug_client_pipe_fd[WRITE_FD],hotplugEvent,sizeof(HotPlugEvent_internal));
    }

    HOTPLUGH_EXIT_VOID();
    return;
}

/****************************************************************************/

/**
*   @brief creates a fifo
*
*   This fifo is used as an event queue.
*   The read end of this fifo is passed onto the client when it calls xhotplug_open_event_queue
*
*   @param[out] pipe_fd - this function stores the read fd and write fd in this parameter
*
*   @return - returns 0 on success, -1 on failure
*/
static int hotplug_createPipe(int pipe_fd[2])
{
    int res            = -1;
    char file_name[32] = "/fifo/hp_fifo";
    int uniq_id        = 0;
    HOTPLUGH_ENTER();

    pipe_fd[READ_FD] = -1;
    pipe_fd[WRITE_FD] = -1;

    do{
        /* create fifo */
        while (((res = mkfifo(file_name, S_IRWXU)) < 0)
                && (errno == EEXIST) && (uniq_id < 5))  /* while it fails because of existing file */
        {

            uniq_id++;
            /* create new file name */
            sprintf(file_name, "%s%d", "/fifo/hp_fifo", uniq_id);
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
    }while(0);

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

        HOTPLUGH_INFO(("Failed to create pipe"));
    }

    HOTPLUGH_EXIT(res);
    return res;
}


/****************************************************************************/

/**
*   @brief unbinds the driver associated with a usb hotplug device
*
*   @param [in] dev_path - device path in the usbfs file system
*
*   This function, opens the device file specified in the dev_path parameter. It tries opening the device file three times after which it backs off.
*   If the file is successfully opened, it send an IOCTL_USBFS_DISCONNECT ioctl command to the device file to unbind the driver
*/
#ifdef AUTO_UNBIND_SUPPORT
void usb_unbind_driver(char *dev_name,int interfaceNo)
{

    struct usbfs_ioctl {
        int ifno;       /* interface 0..N ; negative numbers reserved */
        int ioctl_code; /* MUST encode size + direction of data so the
                                 * macros in <asm/ioctl.h> give correct values */
        void *data;      /* param buffer (in, or out) */
    };
    int fd = 0;
    struct usbfs_ioctl command;
    int count = 0;
    char dev_path[HOTPLUG_MAX_DEVPATH_LENGTH];
    struct stat  stat_buf;
    char usbDeviceName[NDS_MAX_DEV_LENGTH];

    HOTPLUGH_ENTER();

    memset(usbDeviceName, 0, sizeof(usbDeviceName));

    /* Truncating config & interface number (if any) from the devicename before passing it to unbind call */
    memcpy(usbDeviceName, dev_name,  strlen("BBB/DDD")/*strlen(hpDevice->usbDeviceName)*/);
    HOTPLUGH_INFO(("unbinding %s -> (%s) : interfaceNo = [%d]",
                    dev_name, usbDeviceName,interfaceNo));

    memset(dev_path,0,sizeof(dev_path));
    snprintf(dev_path, HOTPLUG_MAX_DEVPATH_LENGTH-1, "/proc/bus/usb/%s", usbDeviceName);
    dev_path[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

   do
   {
       if(stat(dev_path, &stat_buf) == 0){
           break;
       }
       sleep(1);
       count++;
   }while(count < 4);


    if(count == 4)
    {
        HOTPLUGH_INFO(("Kernel doesn't support USBFS(stat(%s) returned errno:%d).",dev_path,errno));

        memset(dev_path,0,sizeof(dev_path));
        snprintf(dev_path, HOTPLUG_MAX_DEVPATH_LENGTH-1, "/dev/bus/usb/%s", usbDeviceName);
        dev_path[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
    }
    /*Reset count.*/
    count =0;

    command.ifno = interfaceNo;
    command.ioctl_code = IOCTL_USBFS_DISCONNECT;
    command.data = NULL;
    do{
        fd  = open(dev_path, O_RDWR);
        HOTPLUGH_INFO(("usb_unbind_driver attempting to open dev_path = %s, fd = %d\n",
                    dev_path, fd));
        if(fd <= 0){
            sleep(1);
        }
        count++;
    }while(fd <= 0 && count < 4);


    if (fd > 0)
    {
        HOTPLUGH_INFO(("calling IOCTL_USBFS_IOCTL on fd"));
        if(ioctl(fd, IOCTL_USBFS_IOCTL, &command) == -1){
            HOTPLUGH_INFO(("Error performing USBFS ioctl, errno = %d (%s)\n",
                        errno, strerror(errno)));
        }else{
            HOTPLUGH_INFO(("USBFS_DISCONNECT SUCCESSFULL for device %s\n",dev_path));
        }
        close(fd);
    }
    else
    {
        HOTPLUGH_INFO(("Failed to open the device %s for un-binding even after 4 retries \r\n",dev_path));
    }

    HOTPLUGH_EXIT_VOID();
}
#endif


/*****************************************************************************/
/*** PRIVATE DEBUG FUNCTIONS *************************************************/
/*** in ifdef HOTPLUG_HELPER_DEBUG ******************************************/
/*****************************************************************************/
#if defined (HOTPLUG_HELPER_DEBUG)
/**
*   @brief returns the display string for the deviceType.
*
*   This function is used in debug logs
*/
static char*hotplug_device2str(uint32_t devideType){
    switch (devideType){
        case XHOTPLUG_DEVICE_TYPE_USB:
            return "DEVICE_TYPE_USB";
        case XHOTPLUG_DEVICE_TYPE_STORAGE:
            return "DEVICE_TYPE_STORAGE";
        case XHOTPLUG_DEVICE_TYPE_NETWORK:
            return "DEVICE_TYPE_NETWORK";
        case XHOTPLUG_DEVICE_TYPE_TUNER:
            return "DEVICE_TYPE_TUNER";
        case XHOTPLUG_DEVICE_TYPE_SERIAL:
            return "DEVICE_TYPE_SERIAL";
        case XHOTPLUG_DEVICE_TYPE_SOUND:
            return "XHOTPLUG_DEVICE_TYPE_SOUND";
        case XHOTPLUG_DEVICE_TYPE_VIDEO:
            return "XHOTPLUG_DEVICE_TYPE_VIDEO";
        case XHOTPLUG_DEVICE_TYPE_HID:
            return "DEVICE_TYPE_HID";
        case XHOTPLUG_DEVICE_TYPE_BLUETOOTH:
            return "DEVICE_TYPE_BLUETOOTH";
        case XHOTPLUG_DEVICE_TYPE_CAM:
            return "DEVICE_TYPE_CAM";

        default:
            return "device unknown";
    }
}

/****************************************************************************/
/**
*   @brief returns the display string for the event type.
*
*   This function is used in debug logs
*/
static char* hotplug_deviceEvent2str(uint32_t event){
    switch (event){
        case XHOTPLUG_EVENT_DEVICE_PLUGGED:
            return "EVENT_DEVICE_PLUGGED";
        case XHOTPLUG_EVENT_DEVICE_UNPLUGGED:
            return "EVENT_DEVICE_UNPLUGGED";
        default:
            return "device event unknown";
    }
}

/**
*   @brief displays the received kernel uevent message
*
*   @param [in] buff - the kernele uevent message to display
*   @param [in] len - length of the kernel uevent message
*/
static void hotplug_printKernelMsg(char *buff,int len){
    int i =0;
    if (buff!= NULL){
        printf(" *********************************************\n");
        while (i<len){
            printf("%s\n",buff+i);
            i += strlen(buff+i)+1;
        }
        printf(" *********************************************\n");
    }
}


#endif /* HOTPLUG_HELPER_DEBUG */


/**
 **********************************************************************
 *
 * @brief This API is called from USB helper to get the usb details of a device.
 * Hotplug helper maintains a device list of all the hot pluggable devices(Cold plug USB hard disks
 * are also part of this list). When called with deive name, this function searches the device list,
 * if device is found returns the requested device info, returns -1 otherwise.
 *
 * If the request is to return USB name for a given device name(ex, storage device name i.e /dev/sda)
 * this function will seach for that stroage devcie in the device list, if found returns
 * usb name of storage device(ex, 002/009) otherwise returns -1.
 *
 * TODO: Hotplug helper is maintaining only cold plug mass storage device list. This has to be enhanced
 * for all other device types.
 *
 * @param[in] device name(ex, storage device name i.e /dev/sda)
 * @param[out] usb device name
 *
 * @return -1/0 on fail/success
 *
 **********************************************************************
 */

int32_t hotplug_priv_get_device_info(const DeviceName * const device,  int request, void *data)
{

    int32_t ret = -1;
    HotPlugDevice *hpDevice = NULL;
    DeviceName *usbDevice;
    int lock_res = 0;

    HOTPLUGH_ENTER();

    if(!hp_initialise_ct)
    {
        HOTPLUGH_INFO(("Hotplug helper is not initialised."));
        return -1;
    }

    /*Input validation*/
    if( data == NULL)
    {
        HOTPLUGH_INFO(("Input validation failed, data is null"));
        return -1;
    }
    if( device == NULL)
    {
        HOTPLUGH_INFO(("Input validation failed, device is null"));
        return -1;
    }
    if( device->name == NULL)
    {
        HOTPLUGH_INFO(("Input validation failed, device->name is null"));
        return -1;
    }
    if( device->length == 0)
    {
        HOTPLUGH_INFO(("Input validation failed, device->length is 0"));
        return -1;
    }

    HOTPLUGH_INFO(("device.name[%s] len[%d]", device->name, device->length));

    switch(request)
    {
        case HOTPLUG_PRIV_GET_USB_DEVICE_NAME:
        usbDevice = (DeviceName *)data;
        if(usbDevice->name == NULL)
        {
            HOTPLUGH_INFO(("Input validation failed, usbDevice->name is null."));
            return -1;
        }
        memset(usbDevice->name,0,NDS_MAX_DEV_LENGTH);

        /* since global device list  is a critical section (we do not want any updates
           to hpDeviceList by other threads while accessing here)   we do lock and unlock */
        lock_res = pthread_mutex_lock( &XhotPlug_mutex );
        if(lock_res != 0)
        {
            HOTPLUGH_INFO(("locking mutex failed, errno:%d",lock_res));
            return -1;
        }

        hpDevice = hpDeviceList;

        /*traverse through the device list */
        while(hpDevice != NULL)
        {
/*          HOTPLUGH_INFO(("device->name:%s,hpDevice->deviceName:%s, device->length:%d",device->name,hpDevice->deviceName,device->length));*/
            if(strncmp(device->name,hpDevice->deviceName,device->length) == 0)
            {
                /*USB name found for the device*/
                HOTPLUGH_INFO(("USB name [%s] found for the device[%s]",hpDevice->usbDeviceName,device->name));
                strncpy(usbDevice->name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);
                            usbDevice->length = strlen(hpDevice->usbDeviceName);
                ret = 0;    /*Device found*/
                break;
            }

            hpDevice = hpDevice->next;
        }
        pthread_mutex_unlock( &XhotPlug_mutex );

        break;
        default:
        HOTPLUGH_INFO(("Request:0x%x not supported.\n", request));
        break;
    }
    return ret;
}

#endif /* HOTPLUG_SUPPORTED */


