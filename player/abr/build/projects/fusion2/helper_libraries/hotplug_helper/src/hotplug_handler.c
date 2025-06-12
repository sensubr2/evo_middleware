/**
*   @file hotplug_handler.c
*
*   This file implements the functionality of parsing and processing the kernel messages received from the netlink socket.
*
*/


#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>



#ifdef FUSION_HOTPLUG_SUPPORTED
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/types.h>
#include <sys/fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/netlink.h>
#ifdef HOTPLUG_HELPER_DEBUG
#include <assert.h>
#endif
#endif


#include "hotplug_handler.h"

/* static variables */

/**
*   @brief This variable is an array of type UEventTagInfo 
*   storing the tags which we are interested in parsing.
*
*   Each UEvent tag is given an id which is used as an index to refer the corresponding tag.
*/

UEventTagInfo uevent_tag_names[] = {
    {.id = UEVENT_TAG_ACTION,       .tag = "ACTION="},
    {.id = UEVENT_TAG_DEVPATH,      .tag = "DEVPATH="},
    {.id = UEVENT_TAG_SUBSYSTEM,    .tag = "SUBSYSTEM="},
    {.id = UEVENT_TAG_MODALIAS,     .tag = "MODALIAS="},
    {.id = UEVENT_TAG_PHYSDEVPATH,  .tag = "PHYSDEVPATH="},
    {.id = UEVENT_TAG_INTERFACE,    .tag = "INTERFACE="},
    {.id = UEVENT_TAG_DEVTYPE,      .tag = "DEVTYPE="},
    {.id = UEVENT_TAG_DEVICE,       .tag = "DEVICE="},
    {.id = UEVENT_TAG_PHYSDEVBUS,   .tag = "PHYSDEVBUS="},
    {.id = UEVENT_TAG_MAJOR,        .tag = "MAJOR="},
    {.id = UEVENT_TAG_MINOR,        .tag = "MINOR="},
    {.id = UEVENT_TAG_PRODUCT,      .tag = "PRODUCT="},
    {.id = UEVENT_TAG_PHYSDEVDRIVER,.tag = "PHYSDEVDRIVER="}

};


/**
*   @brief This variable is an array of type UEventTagInfo storing the values of the SUBSYSTEM tag which we
*   are interested in parsing.
*
*/
UEventTagInfo uevent_subsystem_tagvalues[] = {
    {.id = SUBSYSTEM_USB,      .tag = "usb"},
    {.id = SUBSYSTEM_BLOCK,    .tag = "block"},
    {.id = SUBSYSTEM_NET,      .tag = "net"},
    {.id = SUBSYSTEM_HID,      .tag = "hiddev"},
    {.id = SUBSYSTEM_SERIAL,   .tag = "usb-serial"},
    {.id = SUBSYSTEM_USB_DTT,   .tag = "usb-dtt"}
};


/**
*   @brief stores the address of the tag values 
*/
static long uevent_tags[UEVENT_TAG_MAX];


/**
*   @brief Link list head object to store the device list
*/
static HotPlugDevice *hpDeviceList = NULL;

/*static functions*/

static void hotplug_do_nothing(void *data,void *event);
static void hotplug_unbind(void *data,void *event);
static void hotplug_fire_event(void *data,void *event);
static void hotplug_remove_device(void *data,void *event);
static void hotplug_unbind_and_fire_event(void *data,void *event);

static int hotplug_process_uevent_msg(long *ueventTags, HotPlugEventData *hpEventData);
static void hotplug_add_hp_device(HotPlugEventData *hpEventData);
static HotPlugDevice *hotplug_get_hp_device(HotPlugEventData *hpEventData);
static void hotplug_remove_hp_device(HotPlugDevice *hpDevice);
static char *hotplug_get_last_string(char *data,char *delimiter);

static int hotplug_process_usb_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static void hotplug_fire_unbind_event(void *data,void *event);
static void hotplug_fire_bind_event(void *data,void *event);
static void hotplug_fire_unbind_remove_device(void *data,void *event);
static void* hotplug_updateHotPlugDevice(HotPlugEventData *hpEventData,enum hpEventData_status eventStatus);
static void hotplug_unexpected_scenario(void *data,void *event);
/**
*   @brief Two dimensional array of function pointers representing the state machine actions to be carried out
*   for each of the device plugged in depending on its present state, triggered by the event - generated on receving of the kernel uvent message
*/

static void (*hotplug_dev_state_table[HOTPLUG_MAX_STATES][HOTPLUG_MAX_EVENTS])(void *data,void *event) = {
    {hotplug_do_nothing,          hotplug_unbind_and_fire_event, hotplug_unbind,          hotplug_fire_event,        hotplug_remove_device}, /*HOTPLUG_STATE_NEED_TO_UNBIND*/
    {hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_unbind,          hotplug_fire_event,        hotplug_remove_device}, /*HOTPLUG_STATE_NEED_TO_FIRE */
    {hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_fire_bind_event, hotplug_unexpected_scenario,        hotplug_remove_device},   /*HOTPLUG_STATE_FIRED */
	{hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_unexpected_scenario,      hotplug_fire_unbind_event, hotplug_fire_unbind_remove_device},   /*HOTPLUG_STATE_CLIENT_BINDED */
	{hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_fire_bind_event, hotplug_do_nothing,        hotplug_fire_unbind_remove_device}   /*HOTPLUG_STATE_CLIENT_UNBINDED */
};


/**
*   @brief Parses the uevent kernel message received.
*   This function checks each of the tags of the uevent message, checks if we are interested in it or not by comparing with
*   the uevent_tag_names array. If the match is found, it stores the address of the value of the tag in the 'tags' parameter in the index
*   uevent_tag_names[i].id, where i is the index where match found
*
*   @param[in] msg  - uevent kernel message received. 
*   @param[in] length - length of the msg
*   @param[out] tags - out parameter in which the address of the tag values are stored
*
*   @return void
*
*   Example:
*   If the uevent message has
*   SUSBSYTEM=usb
*
*   then 'tags[UEVENT_TAG_SUBSYSTEM]' will store the address in the msg parameter which points to "usb" 
*
*   Other functions which want to get the value of UEVENT_TAG_SUBSYSTEM has to do the following
*   char *data = (char *)tags[UEVENT_TAG_SUBSYSTEM]
**/
static void hotplug_parse_uevent_msg(char *msg,int length,long *tags)
{
    int no_of_tags = sizeof(uevent_tag_names) / sizeof(uevent_tag_names[0]);
    int msg_index = 0;
    int i;
    char *ptr;


    while(msg_index < length)
    {
        for(i = 0; i < no_of_tags; i++)
        {
            /* ptr = strstr(msg + msg_index,uevent_tag_names[i]); */
            if(!strncmp(msg + msg_index, uevent_tag_names[i].tag,strlen(uevent_tag_names[i].tag)))
            {
                ptr = msg + msg_index;            
                tags[uevent_tag_names[i].id] = (long) ptr + (strlen(uevent_tag_names[i].tag));
                break;
            }
        }

        msg_index += strlen(msg + msg_index) + 1;
    }

}
/**
*   @brief This function will most likely not called.
*
*   This is just a filler in the state machine table for events that cannot occur for the state
*   of a device
*/
static void hotplug_unexpected_scenario(void *data,void *event)
{
    HOTPLUGH_ENTER();

#ifdef HOTPLUG_HELPER_DEBUG
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    if(data == NULL || event == NULL)
    {
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("present state for device [%s] is [%d]",hpDevice->devicePath,hpDevice->deviceState));
    HOTPLUGH_INFO(("Ignoring event [%d] for this device, as this event is not relevant for the state it is in",hpEventData->event));

    DEBUG_ASSERT();
    
#endif
HOTPLUGH_EXIT_VOID();
}

/**
*   @brief This function will most likely not called.
*
*   This is just a filler in the state machine table for events that cannot occur for the state
*   of a device
*/
static void hotplug_do_nothing(void *data,void *event)
{
    HOTPLUGH_ENTER();

#ifdef HOTPLUG_HELPER_DEBUG
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    if(data == NULL || event == NULL)
    {
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("present state for device [%s] is [%d]",hpDevice->devicePath,hpDevice->deviceState));
    HOTPLUGH_INFO(("Ignoring event [%d] for this device, as this event is not relevant for the state it is in",hpEventData->event));
    
#endif
HOTPLUGH_EXIT_VOID();
}


#ifdef AUTO_UNBIND_SUPPORT
/**
*   @brief unbinds the driver for the device attached
*
*   This function is called for the state machine event HOTPLUG_EVENT_USB_DEVICE_BINDED. 
*   the state of the hotplug device before calling this function could be in HOTPLUG_STATE_NEED_TO_UNBIND or HOTPLG_STATE_NEED_TO_FIRE
*   After processing this event, the device will go into the state HOTPLG_STATE_NEED_TO_FIRE
*/
static void hotplug_unbind(void *data,void *event)
{  
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    char procPath[HOTPLUG_MAX_DEVPATH_LENGTH];

    HOTPLUGH_ENTER();

    if(data == NULL || event == NULL)
    {
            HOTPLUGH_INFO(("data and or event NULL"));  
            HOTPLUGH_EXIT_VOID();
            return;
    }

    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("present state for device [%s] is [%d]",hpDevice->devicePath,hpDevice->deviceState));
    
    /*unbind the driver*/
    memset(procPath,0,sizeof(procPath));
    sprintf(procPath, "/proc/bus/usb/%s", hpDevice->usbDeviceName);

    HOTPLUGH_INFO(("unbinding %s",procPath));
    usb_unbind_driver(procPath);

    /* set the state to HOTPLG_STATE_NEED_TO_FIRE */
    HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_NEED_TO_FIRE for device : [%s]",hpDevice->devicePath));
    hpDevice->deviceState = HOTPLUG_STATE_NEED_TO_FIRE;   

    HOTPLUGH_EXIT_VOID();
}
#else
static void hotplug_unbind(void *data,void *event)
{
    /* for now lets keep the implementation empty */
}
#endif

/**
* This function is called when device is in HOTPLUG_STATE_CLIENT_BINDED state and 
* event is HOTPLUG_EVENT_USB_DEVICE_UNBINDED.
* Post the unbind event to client and move to HOTPLUG_STATE_CLIENT_UNBINDED state. 
*/
static void hotplug_fire_unbind_event(void *data,void *event)
{
	HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    HotPlugEvent_internal eventInternal;

    HOTPLUGH_ENTER();

    if(data == NULL || event == NULL)
    {
        /* data and event cannot be NULL */
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("Event Data subsystem = [%d]",hpEventData->subSystem));
    /*XHOTPLUG_DEVICE_TYPE_USB is already fired. This event is because the client has binded the driver */

    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
	
	/* store the event type, device type and device name */
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_UNPLUGGED;
    eventInternal.device_type = hpDevice->deviceType;
    strncpy(eventInternal.device_name,hpDevice->deviceName,NDS_MAX_DEV_LENGTH);

    HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));

    /* dispatch the event to the event queue */
    hotplug_dispatchMsg(&eventInternal);
        HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_CLIENT_UNBINDED for device name: [%s] device path:[%s]",hpDevice->deviceName,hpDevice->devicePath));

    hpDevice->deviceState = HOTPLUG_STATE_CLIENT_UNBINDED;
    HOTPLUGH_EXIT_VOID();	
}

/**
* This function is called when device is in HOTPLUG_STATE_CLIENT_UNBINDED state and 
* event is HOTPLUG_EVENT_USB_DEVICE_BINDED.
* Post the bind event to client and move to HOTPLUG_STATE_CLIENT_BINDED state. 
*/
static void hotplug_fire_bind_event(void *data,void *event)
{
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    HotPlugEvent_internal eventInternal;

    HOTPLUGH_ENTER();

    if(data == NULL || event == NULL)
    {
        /* data and event cannot be NULL */
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
	
    HOTPLUGH_INFO(("Event Data subsystem = [%d]",hpEventData->subSystem));
    /*XHOTPLUG_DEVICE_TYPE_USB is already fired. This event is because the client has binded the driver */

    /* store the event type, device type and device name */
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_PLUGGED;
    eventInternal.device_type = hpDevice->deviceType;
    strncpy(eventInternal.device_name,hpDevice->deviceName,NDS_MAX_DEV_LENGTH);

    HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));

    /* dispatch the event to the event queue */
    hotplug_dispatchMsg(&eventInternal);

    HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_CLIENT_BINDED for device name: [%s] device path:[%s]",hpDevice->deviceName,hpDevice->devicePath));
    hpDevice->deviceState = HOTPLUG_STATE_CLIENT_BINDED;
    HOTPLUGH_EXIT_VOID();
	
}


/**
*   @brief fire the event XHOTPLUG_EVENT_DEVICE_* to the event queue
*
*   This function is called for the 
*   1. state machine event HOTPLUG_EVENT_USB_DEVICE_BINDED and device state HOTPLUG_STATE_FIRED. 
*   For this case event fired is because of the binding of the driver by the client.
*
*   2. state machine event HOTPLUG_EVENT_USB_DEVICE_UNBINDED  and state HOTPLUG_STATE_NEED_TO_FIRE. 
*   For this case, unbinding is done by the hotplug helper and the event fired is XHOTPLUG_EVENT_DEVICE_PLUGGED and device type is XHOTPLUG_DEVICE_TYPE_USB
*
*/

static void hotplug_fire_event(void *data,void *event)
{
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    HotPlugEvent_internal eventInternal;

    HOTPLUGH_ENTER();

    if(data == NULL || event == NULL)
    {
        /* data and event cannot be NULL */
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));

    HOTPLUGH_INFO(("present state is [%d] for device[%s] path [%s] is [%d]",hpDevice->deviceState,hpDevice->usbDeviceName,hpDevice->devicePath));

    
    /*Move from HOTPLUG_STATE_NEED_TO_FIRE state to HOTPLUG_STATE_FIRED and post the USB plugged event*/    
    /*set the state to HOTPLUG_STATE_FIRED*/
    HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_FIRED for device : [%s]",hpDevice->devicePath));
    
    hpDevice->deviceState = HOTPLUG_STATE_FIRED; 
    
    /* store the event type, device type and device name */
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_PLUGGED;
    eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
    strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);    

    HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));

    /* dispatch the event to the event queue */
    hotplug_dispatchMsg(&eventInternal);

    HOTPLUGH_EXIT_VOID();
}

/**
* This function is called when HOTPLUG_EVENT_USB_DEVICE_REMOVED event is received
* and device is in either HOTPLUG_STATE_CLIENT_BINDED or HOTPLUG_STATE_CLIENT_UNBINDED state.
* If device is in HOTPLUG_STATE_CLIENT_BINDED state, if no open files present, post remove event.
* If open files present, post both unbind and remove events.
* If device is in HOTPLUG_STATE_CLIENT_UNBINDED state, if it is a Evolution cold plugged device
* (i.e waitForRemoveEvent is set), post both unbind and remove events, otherwise
* post only remove event.
*/
static void hotplug_fire_unbind_remove_device(void *data,void *event)
{
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    HotPlugEvent_internal eventInternal;
    char *ptr;
    HOTPLUGH_ENTER();


    if(data == NULL || event == NULL)
    {
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    
    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("present state for device [%s] is [%d]",hpDevice->devicePath,hpDevice->deviceState));
    HOTPLUGH_INFO(("waitForRemoveEvent = %d",hpDevice->waitForRemoveEvent));   
    ptr = hpDevice->deviceName;

    /*If Evolution cold plugged device or any open files present, post unbind event first*/
    if(hpDevice->waitForRemoveEvent || hpDevice->deviceState == HOTPLUG_STATE_CLIENT_BINDED)
    {
    	memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
    	eventInternal.event = XHOTPLUG_EVENT_DEVICE_UNPLUGGED;
    	eventInternal.device_type = hpDevice->deviceType;
    	strncpy(eventInternal.device_name,hpDevice->deviceName,NDS_MAX_DEV_LENGTH);        
   
    	HOTPLUGH_INFO(("calling hotplug_dispatchMsg for device_type = %d",eventInternal.device_type));
    
    	/*dispatch the usb unplug event to the event queue */
    	hotplug_dispatchMsg(&eventInternal);        
    }
	
    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_UNPLUGGED;
    eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;    
    strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);
    
    HOTPLUGH_INFO(("calling hotplug_dispatchMsg for device_type XHOTPLUG_DEVICE_TYPE_USB"));
    
    /*dispatch the usb unplug event to the event queue */
    hotplug_dispatchMsg(&eventInternal);        		
	
    HOTPLUGH_INFO((" removing [%s] from the device list",hpDevice->devicePath));
    hotplug_remove_hp_device(hpDevice); 
    HOTPLUGH_EXIT_VOID();
}

/**
*   @brief removes the unplugged device from the device list and fire the unplug event to the client
*   This function is called for the event HOTPLUG_EVENT_USB_DEVICE_REMOVED.
*   This function fires the XHOTPLUG_EVENT_DEVICE_UNPLUGGED event to the client and removes the 
*   device entry from the device list
*
*   This function fires the usb unplug event to the client only if the usb plug event was fired earlier.
*   Only case where usb plug event is not fired is when the driver for that device is not present with the kernel
*   or  the device is a hub
*/
static void hotplug_remove_device(void *data,void *event)
{
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    HotPlugEvent_internal eventInternal;

    HOTPLUGH_ENTER();


    if(data == NULL || event == NULL)
    {
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }

    
    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("present state for device [%s] is [%d]",hpDevice->devicePath,hpDevice->deviceState));

    /* fire the unplugged event only if the plugged  event was fired to the client. */
    if(hpDevice->deviceState == HOTPLUG_STATE_FIRED)
    {
        memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
        eventInternal.event = XHOTPLUG_EVENT_DEVICE_UNPLUGGED;
        eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
        strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);

        HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));

        /*dispatch the usb unplug event to the event queue */
        hotplug_dispatchMsg(&eventInternal);
    }


    /*
        End of the life cycle of the hpDevice object. 
        Remove it from the list. 
    */

    HOTPLUGH_INFO((" removing [%s] from the device list",hpDevice->devicePath));
    hotplug_remove_hp_device(hpDevice); 
    HOTPLUGH_EXIT_VOID();
}


#ifdef AUTO_UNBIND_SUPPORT
/**
*   @brief This function is called for the event HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE.
*   The device type is storage, so unbind the driver and fire the USB plugged event to the client.
*   The device state is set to HOTPLUG_STATE_FIRED
*
*   This function is called when a storage usb device is plugged in. In the case of storage usb device, we do not
*   wait for the automatic binding and unbinding of driver from the kernel. Instead as soon as we detect that a storage usb
*   device is plugged in, we send an unbind driver request to the kernel and immediately fire the usb hotplug event to the client.
*   This is because, generally kernel waits for some seconds for a storage device, before binding the driver.
*   "sys/module/usb_storage/parameters/delay_use" file specifies the time delay after which kernel binds the driver.  
*/   
static void hotplug_unbind_and_fire_event(void *data,void *event)
{
    HotPlugDevice *hpDevice; 
    HotPlugEventData *hpEventData;
    HotPlugEvent_internal eventInternal;
    char procPath[HOTPLUG_MAX_DEVPATH_LENGTH];
    
    HOTPLUGH_ENTER();
    if(data == NULL || event == NULL)
    {
        HOTPLUGH_INFO(("data and or event NULL"));  
        HOTPLUGH_EXIT_VOID();
        return;
    }


    hpDevice = (HotPlugDevice *)data;
    hpEventData = (HotPlugEventData *)event;

    HOTPLUGH_INFO(("present state for usb device [%s] path [%s] is [%d]",hpDevice->usbDeviceName,hpDevice->devicePath,hpDevice->deviceState));
    
    /* unbind the driver */
    memset(procPath,0,sizeof(procPath));
    sprintf(procPath, "/proc/bus/usb/%s", hpDevice->usbDeviceName);
    HOTPLUGH_INFO(("unbinding %s",procPath));
    usb_unbind_driver(procPath);

    /*now fire the event XHOTPLUG_EVENT_DEVICE_PLUGGED to the client  */

    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_PLUGGED;
    eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
    strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);

    HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));
    hotplug_dispatchMsg(&eventInternal);

    /*go to the state HOTPLUG_STATE_FIRED */
    HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_FIRED for device : [%s]",hpDevice->devicePath));
    hpDevice->deviceState = HOTPLUG_STATE_FIRED; 

    HOTPLUGH_EXIT_VOID();
}
#else
static void hotplug_unbind_and_fire_event(void *data,void *event)
{
    /*for now lets keep the implementation empty */
}
#endif


/**
*   @brief parses and processes the uvent kernel message
*   @param[in] msg - uevent kernel message
*   @param[in] msgLength - length of the message
*   @param[inout] hpEventData - hpEventData->action is set to HOTPLUG_ACTION_ADD or HOTPLUG_ACTION_REMOVE before this function is called
*
*   This function calls the function hotplug_parse_uevent_msg to parse the message and calls hotplug_process_uevent_msg to process it.
*
*   The uevent kernel message is ignored if the hotplug_process_uevent_msg returns failure
*
*   If the hotplug_process_uevent_msg returns success, then this function calls the state table function 
*   depending on the state machine event generated by hotplug_process_uevent_msg and the present device state.
*   hotplug_process_uevent_msg stores the state machine event in hpEventData->event.
*/
int hotplug_parse_and_process_msg(char *msg, int msgLength, HotPlugEventData *hpEventData)
{
    int res;
    int state;
    enum hpEventData_status eventStatus;
    HotPlugDevice *hpDevice = NULL;

    do
    {

        memset(uevent_tags,0,sizeof(uevent_tags));

        /*parse the uevent kernel message */
        hotplug_parse_uevent_msg(msg,msgLength,uevent_tags);

        /*
            process the parsed kernel message. hotplug_parse_uevent_msg stores the relevant tag values in
            the array  uevent_tags
        */
        eventStatus = hotplug_process_uevent_msg(uevent_tags,hpEventData);

        if(eventStatus == HOTPLUG_HPEVENTDATA_IGNORE)
        {
            /*ignore this message */
            HOTPLUGH_INFO(("Ignore this message as hotplug_process_uevent_msg returned HOTPLUG_HPEVENTDATA_IGNORE"));
            break;
        }

        HOTPLUGH_INFO(("hotplug_process_uevent_msg returned eventStatus : %d",eventStatus));

        /*Update the HotPlugDevice in the list from processed kernel messeges*/
        hpDevice = (HotPlugDevice *)hotplug_updateHotPlugDevice(hpEventData,eventStatus);
        if(!hpDevice)
        {
            /*ignore this device */
            HOTPLUGH_INFO(("hotplug_updateHotPlugDevice returned NULL"));
            break;
        }        
        
        /*now do the action based on the state of the hotplug device and the event type */
        HOTPLUGH_INFO(("calling state table function : state = [%d] : event = [%d] : ",hpDevice->deviceState,hpEventData->event));
        HOTPLUGH_INFO(("device path is [%s] type: %d",hpDevice->devicePath,hpDevice->deviceType));
        state = hpDevice->deviceState;
        hotplug_dev_state_table[state][hpEventData->event](hpDevice,hpEventData);
        res = 0;

    }while(0);

    return res;
}

/**
*   @brief processes the uevent kernel message
*
*   We first check the subsystem. We are interested in only subsystems whose values are stored in the array uevent_subsystem_tagvalues
*
*   We ignore the message, if the subsystem is not of interest to us.
*   We presently process usb, block, net,hid and usb-serial subsystems
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*   SUBSYSTEM=usb
*       For the subsystem usb we call the function hotplug_process_usb_subsystem.
*
*       hotplug_process_usb_subsystem on success, sets the state table events
*
*           - HOTPLUG_EVENT_USB_DEVICE_ATTACHED when a USB device (other than a storage device) is plugged
*           and adds the device entry into the device list and sets the state of the device to 
*           HOTPLUG_STATE_NEED_TO_UNBIND
*
*           - HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE when a USB storage device is plugged 
*           and adds the device entry into the device list and sets the state of the device to 
*           HOTPLUG_STATE_NEED_TO_UNBIND
*
*           - HOTPLUG_EVENT_USB_DEVICE_REMOVED when a USB device is unplugged from the system
*
*   SUBSYSTEM=block
*       For the subsystem block, we check that the PHYSDEVBUS=scsi and  DEVPATH=/block and is not a partition
*       Eg: For DEVPATH=/block/sda we process it and for DEVPATH=/block/sda/sda1 we ignore it.
*
*       If the match happens, we generate state machine event HOTPLUG_EVENT_USB_DEVICE_BINDED for ACTION=add
*       and HOTPLUG_EVENT_USB_DEVICE_UNBINDED for ACTION=remove.
*
*   SUBSYSTEM=net
*       For the subsystem net, we check that the PHYSDEVBUS=usb 
*       If the match happens, we generate state machine event HOTPLUG_EVENT_USB_DEVICE_BINDED for ACTION=add
*       and HOTPLUG_EVENT_USB_DEVICE_UNBINDED for ACTION=remove and store the INTERFACE tag value into the device name
*
*
*   SUBSYSTEM=hid
*       We receive this subsystem for the kernel 2.6.28 and not for 2.6.12 and 2.6.18
*       For the kernels 2.6.12 and 2.6.18 we find out the hid device in the SUBSYSTEM=usb
*
*       For 2.6.28, we generate state machine event HOTPLUG_EVENT_USB_DEVICE_BINDED for ACTION=add
*       and HOTPLUG_EVENT_USB_DEVICE_UNBINDED for ACTION=remove
*
*   SUBSYSTEM=usb-serial
*       For the subsystem usb-serial, we extract the usb serial device name and we generate the state machine event
*       HOTPLUG_EVENT_USB_DEVICE_BINDED for ACTION=add and HOTPLUG_EVENT_USB_DEVICE_UNBINDED for ACTION=remove
*
*
*   @return returns -1 if the uevent kernel message is to be ignored, else it returns 0
*
*/

static int hotplug_process_uevent_msg(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int i;
    int8_t hidDev = 0;
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    do
    {
        hpEventData->subSystem = -1;

        if(ueventTags[UEVENT_TAG_SUBSYSTEM])
        {
            /*UEVENT_TAG_SUBSYSTEM is present */
            data = (char *)ueventTags[UEVENT_TAG_SUBSYSTEM];
            for(i = 0; i < (sizeof(uevent_subsystem_tagvalues) / sizeof(uevent_subsystem_tagvalues[0])); i++)
            {
                if(!strcmp(data,uevent_subsystem_tagvalues[i].tag))
                {
                    hpEventData->subSystem = uevent_subsystem_tagvalues[i].id;
                    break;
                }
            }
        }

        if(hpEventData->subSystem == -1)
        {
            /*subsystem not present or we are not handling it, so igore this uevent message */
            HOTPLUGH_INFO(("Subsystem not present or we are not handling it, so igore this uevent message"));
            break;

        }

        /*we need to determine the type of event */
        hpEventData->event = -1;
        switch(hpEventData->subSystem)
        {
            case SUBSYSTEM_USB:         
                eventStatus = hotplug_process_usb_subsystem(ueventTags,hpEventData);
                HOTPLUGH_INFO(("EventStatus retuned from hotplug_process_usb_subsystem: %d",eventStatus));
                return eventStatus;
                //break;
                
            case SUBSYSTEM_BLOCK:
            {
                HOTPLUGH_INFO(("SUBSYSTEM_BLOCK"));
                /*check if PHYSDEVBUS is scsi, if not ignore this message */
                data = (char *)ueventTags[UEVENT_TAG_PHYSDEVBUS];
                if(!data)
                    break;

                if(strncmp(data,"scsi",4))
                    break;

                /*check if PHYSDEVPATH is present, if not ignore this message */
                data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
                if(!data)
                    break;



                /*Now check if the device type is disk or partition, (ie sda or sda1) */
                data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
                if(!data)
                    break;

                HOTPLUGH_INFO(("devpath = %s",data));
                char c;
                c = data[strlen(data) - 1];

                if(c >= '0' && c <= '9')
                {
                    /*device type is partition, ignore this message */
                    HOTPLUGH_INFO(("device type is partition, ignore this message"));
                    break;
                }


                data = strstr(data,"/block/");

                if(!data)
                {
                    /*device path not starting with /block/, ignore this message */
                    HOTPLUGH_INFO(("device path not starting with /block/"));
                    break;
                }

                data += 7;

                /*store the deviceName */
                strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
                strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

                HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));
                /*now store the devicePath. for BLOCK, store the PHYSDEVPATH value  */        
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);

                /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */

                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                else
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;

                break;
            }

            case SUBSYSTEM_NET:

                HOTPLUGH_INFO(("SUBSYSTEM_NET")); 
                /*check if PHYSDEVBUS is usb */
                data = (char *)ueventTags[UEVENT_TAG_PHYSDEVBUS];
                if(!data)
                    break;

                if(strcmp(data,"usb"))
                    break;

                /*check for UEVENT_TAG_INTERFACE tag */
                data = (char *)ueventTags[UEVENT_TAG_INTERFACE];
                if(!data)
                    break;

                /*store the device name and device path */
                HOTPLUGH_INFO(("INTERFACE=%s",data));
                strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

                /*now store the devicePath. for NET, store the PHYSDEVPATH value      */      
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);


                /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */

                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                else
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
                break;

            case SUBSYSTEM_HID:
                /* we receive this subsystem for kernels 2.6.28 and above */
                #ifdef HOTPLUG_PACE_HID_CUSTOMIZATION
                    HOTPLUGH_INFO(("HOTPLUG_PACE_HID_CUSTOMIZATION : HID DEV BIND/UNBIND EVENT RECEIVED..ignoring it"));
                #else             
                    HOTPLUGH_INFO(("hid device found"));
                    hidDev = 1;
                    hpEventData->subSystem = SUBSYSTEM_HID;

                    /* set the event */
                    if(hpEventData->action == HOTPLUG_ACTION_ADD)
                        hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                    else
                        hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;

                    strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);

                    HOTPLUGH_INFO(("Event set to[%d] : subsystem set to HID",hpEventData->event)); 
                #endif
                break;

            case SUBSYSTEM_SERIAL:
            {
                HOTPLUGH_INFO(("SUBSYSTEM_SERIAL"));

                /* extract the device name from the device path */
                data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

                if(!data)
                    break;

                data = hotplug_get_last_string(data,"/");

                if(!data)
                    break;

                /* set the subsystem */
                hpEventData->subSystem = SUBSYSTEM_SERIAL;

                /* set the event */
                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                else
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;

                /* copy the device path */
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);
                
                /*store the deviceName */
                strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
                strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);
                break;
                
            }   

            case SUBSYSTEM_USB_DTT:
            {
                HOTPLUGH_INFO(("SUBSYSTEM_USB_DTT"));

                /* check if PHYSDEVPATH is present or not. If not present, then ignore it */
                data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
                if(!data)
                    break;

                /* extract the device name from the DEVPATH */
                data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

                if(!data)
                    break;

                data = hotplug_get_last_string(data,"/");

                if(!data)
                    break;

                HOTPLUGH_INFO(("DTT device name = %s",data));

                if(0 != strncmp(data,"usbtuner",strlen("usbtuner")))
		{
		    HOTPLUGH_INFO(("Ignoring DTT device(%s) as it is not a tuner device.",data));
                    break; /*we want to process only tuner device and ignore other DTT devices.*/
		}
                
                /* set the subsystem */
                hpEventData->subSystem = SUBSYSTEM_USB_DTT;

                /* set the event */
                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                else
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
                
                /*store the deviceName */
                strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
                strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

                /* copy the device path */
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);
                break;
            }
            default:
                HOTPLUGH_INFO(("Unsupported subsystem"));
        }

        if(hpEventData->event == -1)
        {
            /*igore this uevent message */ 
            HOTPLUGH_INFO(("igore this uevent message as hpEventData->event == -1"));
            break;         
        }

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;

    }while(0);

    return eventStatus;
}


/**
*   @brief process a uevent kernel message with SUBSYSTEM=usb
*
*   SUBSYSTEM=usb uevent messages are received mostly when a USB device is plugged in or out of the system
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_ATTACHED, HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE 
*   and HOTPLUG_EVENT_USB_DEVICE_REMOVED for a USB device and HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED events for
*   hid device
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   HOTPLUG_EVENT_USB_DEVICE_ATTACHED and HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE     
*   - These events are generated if the uevent message has "MODALIAS" tag.
*   - Then we check the INTERFACE tag to find out the device type.
*   - If INTERFACE=8/6/80, then its a storage device
*   - If ACTION=add, then we add the device entry into the device list and 
*   generate the state machine event HOTPLUG_EVENT_USB_DEVICE_ATTACHED or HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE
*
*
*   HOTPLUG_EVENT_USB_DEVICE_REMOVED
*   - This event is generated if MODLIAS tag is not present and ACTION=remove
*   - We also check that the DEVPATH starts with /devices/ 
*
*
*   HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*   - These events are generated for hid device when the driver gets binded to it
*   - In the case of 2.6.12 and 2.6.18 kernels,we do not get SUBSYSTEM=hid.
*   - Instead we get the notification in the SUSBSYTEM=usb and DEVPATH will be having the string hiddev and 
*   PHYSDEVBUS=usb.
*   - If ACTION=add, we generate the event HOTPLUG_EVENT_USB_DEVICE_BINDED, else we generate the event 
*   HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @return - returns -1 if the received message has to be ignored by the caller,
*   return 0 if the message is successfully processed and an state machine event is generated and stored in 
*   the hpEventData variable
*
*/

static int hotplug_process_usb_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
    int hidDev;
    char *data;

    
    do
    {
        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH]))
            break;

        hidDev = 0;
        if(!ueventTags[UEVENT_TAG_MODALIAS])
        {
            /* MODALIAS tag is not present */
            HOTPLUGH_INFO(("MODALIAS tag is not present"));
            do
            {
                /* check if we have received bind driver event for a hid device */
                data = (char *) ueventTags[UEVENT_TAG_DEVPATH];

                /* check if devpath has "hiddev" string in it */
                if(!strstr(data,"hiddev"))
                    break;

                if(!ueventTags[UEVENT_TAG_PHYSDEVDRIVER])
                    break;


                /* check if PHYSDEVBUS=usb and MAJOR tag is present */
                data = (char *)ueventTags[UEVENT_TAG_PHYSDEVBUS];
                if(data)
                {
                    if(strstr(data,"usb"))
                    {
                        if(!ueventTags[UEVENT_TAG_MAJOR])
                            break;
                    }
                }

                /* its a hid device bind driver event */
                hidDev = 1;

            }while(0);

            
            if(hidDev)
            {
                #ifdef HOTPLUG_PACE_HID_CUSTOMIZATION
                    /* ignore this message */
                    HOTPLUGH_INFO(("HOTPLUG_PACE_HID_CUSTOMIZATION : HID DEV BIND/UNBIND EVENT RECEIVED..ignoring it"));
                break;
                #else             
                    HOTPLUGH_INFO(("hid device found"));
                    hidDev = 1;

                    /* set the subsystem as SUBSYSTEM_HID */
                    hpEventData->subSystem = SUBSYSTEM_HID;

                    /* set the event */
                    if(hpEventData->action == HOTPLUG_ACTION_ADD)
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                    else
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;

                    strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);

                    HOTPLUGH_INFO(("Event set to[%d] : subsystem set to HID",hpEventData->event));
                    break;       
                #endif
            }
            else
            {
                /* process this message only for a remove@ event */

                if(hpEventData->action == HOTPLUG_ACTION_REMOVE)
                {
                    data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

                    if(!data)
                    {
                        /* ignore this message */
                        break;
                    }

                    if(strncmp(data,"/devices/",9))
                    {
                        /* ignore this message, since devpath is not starting with /devices/  */
                        break;
                    }

                    /* devpath should not have ':' character present in it */
                    if(strstr(data,":"))
                    {
                        /* ignore this message */
                        /* break; */
                    }

                    /* received a USB device unplug message, set the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED */
                    HOTPLUGH_INFO(("Received a USB device unplug message, setting the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED"));
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_REMOVED;  

                    /* store the devicePath */
                    strncpy(hpEventData->devicePath,data,HOTPLUG_MAX_DEVPATH_LENGTH);

                }
            }
        }
        else
        {
            HOTPLUGH_INFO(("MODALIAS tag is  present"));
            /* check for UEVENT_TAG_DEVPATH and UEVENT_TAG_DEVICE tags, if not present, ignore this message */
            if(!(ueventTags[UEVENT_TAG_DEVICE]))
                break;

            /* store the deviceName and devicePath */
            data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
            strncpy(hpEventData->devicePath,data,HOTPLUG_MAX_DEVPATH_LENGTH);

            data = (char *)ueventTags[UEVENT_TAG_DEVICE];
            int len = strlen(data);

            if(len > 7)
            {
                data += (len - 7);
            }
            
            strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);
            HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

            /* check if the attached usb device is a storage device or not. */
            /* If it is a storage device */
            uint8_t storageDevice = 0;
            int cls = 0, sub = 0, prot = 0; /*usb cls, sub, protocol*/

            HOTPLUGH_INFO(("SUBSYSTEM_USB"));
            
            if(ueventTags[UEVENT_TAG_INTERFACE])
            {
                data = (char *)ueventTags[UEVENT_TAG_INTERFACE];
                char *tmp;
                /* get the class */
                if((tmp = strchr(data, '/')))
                {
                    tmp[0] = '\0';
                    cls = atoi(data);
                    tmp[0] = '/';
                    data = tmp + 1;
                    if((tmp = strchr(data, '/'))){
                        tmp[0] = '\0';
                        sub = atoi(data);
                        tmp[0] = '/';
                        prot = atoi((tmp + 1));
                    }

                    if(cls == 8 && sub == 6 && prot == 80)
                    {
                        /* its a storage device */
                        HOTPLUGH_INFO(("storage device"));
                        storageDevice = 1;
                    }
                    else if(cls == 3)
                    {
                        /* hid device */
                        HOTPLUGH_INFO(("hid device"));
                        hidDev = 1;
                        /* Workaround for PACE HID Y-Cable device. For other HID devices, subsystem
                        for USB plugged/removed event is SUBSYSTEM_USB*/
                        #ifdef HOTPLUG_PACE_HID_CUSTOMIZATION
                        HOTPLUGH_INFO(("PACE_HID_CUSTOMIZATION, setting the subsystem to  to SUBSYSTEM_HID"));
                        hpEventData->subSystem = SUBSYSTEM_HID;
                        #endif
                    }
                    else if(cls == 9)
                    {
                        HOTPLUGH_INFO(("USB Hub device, setting the subsystem to  to SUBSYSTEM_HUB"));
                        hpEventData->subSystem = SUBSYSTEM_HUB;
                    }
                }
            }
            
            /* store the event as HOTPLUG_EVENT_USB_DEVICE_ATTACHED if action is add, else HOTPLUG_EVENT_USB_DEVICE_REMOVED */
            if(hpEventData->action == HOTPLUG_ACTION_ADD)
            {
                if(storageDevice)
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE;
                else
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_ATTACHED;
            }
            else
            {
                /* received a USB device unplug message, set the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED */
                HOTPLUGH_INFO(("Received a USB device unplug message, setting the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED"));
                hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_REMOVED; 
                
                /*We get usb device name for remove event when modalias present, 
                and we want to save it into hp_device.*/
                HOTPLUGH_INFO(("Received incomplte remove usb_interface message, ignoring it"));                    
                return HOTPLUG_HPEVENTDATA_INCOMPLETE;
            }
        }
        
        if(hpEventData->event != -1)
        {
            eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
            HOTPLUGH_INFO(("Setting eventStatus to HOTPLUG_HPEVENTDATA_COMPLETE."));
        }
        
        break;
    }while(0);

    return eventStatus;
}

/*
This function updates the device in the list according to the event.
If the event is HOTPLUG_EVENT_USB_DEVICE_ATTACHED or HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE, 
set the status to HOTPLUG_STATE_NEED_TO_UNBIND
If the event is HOTPLUG_EVENT_USB_DEVICE_REMOVED, set the status to HOTPLUG_STATE_FIRED, so that 
hotplug_remove_device will be called, which posts remove event and unplugs the device.
If the events are HOTPLUG_EVENT_USB_DEVICE_BINDED or HOTPLUG_EVENT_USB_DEVICE_UNBINDED,
1)nothing is done in this hotplug_updateHotPlugDevice function for hotplug devices.
2)For cold plugged devices, add the device to the list and
  a)for HOTPLUG_EVENT_USB_DEVICE_UNBINDED event,
    set waitForRemoveEvent and device state to HOTPLUG_STATE_CLIENT_UNBINDED, so that "do nothing" function
    will be called now. Necessary action will be taken when REMOVE event comes for this device.
  b)for HOTPLUG_EVENT_USB_DEVICE_BINDED event, set device state to HOTPLUG_STATE_FIRED, so that
    BINDED event will be posted to client when hotplug_fire_bind_event called.
 
*/
static void* hotplug_updateHotPlugDevice(HotPlugEventData *hpEventData,enum hpEventData_status eventStatus)
{
    HotPlugDevice *hpDevice = NULL;
    

    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("Received event = %d",hpEventData->event));
    if((hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_ATTACHED) || (hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE))
    {
    	hpDevice = hotplug_get_hp_device(hpEventData);
    	if(hpDevice)
    	{
    	    HOTPLUGH_INFO((" removing stale device name:%s devicePath[%s] from the device list",hpDevice->deviceName,hpDevice->devicePath));
    	    hotplug_remove_hp_device(hpDevice); 			
    	    hpDevice = NULL;
    	}

        hotplug_add_hp_device(hpEventData);
        
        hpDevice = hpDeviceList;
        hpDevice->deviceState = HOTPLUG_STATE_NEED_TO_UNBIND;
        HOTPLUGH_INFO(("Setting the state to HOTPLUG_STATE_NEED_TO_UNBIND"));

        strncpy(hpDevice->usbDeviceName,hpEventData->deviceName,NDS_MAX_DEV_LENGTH);
        HOTPLUGH_INFO(("Copied usbDevicename: %s subSystem = %d",hpDevice->usbDeviceName,hpEventData->subSystem));
         if(hpEventData->subSystem == SUBSYSTEM_HUB)
         {
             HOTPLUGH_INFO(("USB Hub device, setting the state to HOTPLUG_STATE_FIRED"));
             /* if it is a hub device, set the state to FIRED */
             hpDevice->deviceState = HOTPLUG_STATE_FIRED;
             return NULL; /*Ignore this event,but the device is still added*/
         }     
         #ifdef HOTPLUG_PACE_HID_CUSTOMIZATION
         if(hpEventData->subSystem == SUBSYSTEM_HID)
         {
             /* 
                 since its a hid device (and no driver in the kernel), set the event to UN_BINDED, 
                 which will cause the USB_ATTACH  event to be fired.
             */
             hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
 			HOTPLUGH_INFO(("HOTPLUG_PACE_HID_CUSTOMIZATION : setting the event to HOTPLUG_EVENT_USB_DEVICE_UNBINDED"));
         }
         #endif         
    }
    else if(hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_REMOVED)
    {
                    
        hpDevice = hotplug_get_hp_device(hpEventData);

        #ifdef HOTPLUG_PACE_HID_CUSTOMIZATION
        if(hpEventData->subSystem == SUBSYSTEM_HID)
        {
            HOTPLUGH_INFO(("HOTPLUG_PACE_HID_CUSTOMIZATION : hid device, checking if the entry present is in the list or not"));
            if(!hpDevice)
            {
                HOTPLUGH_INFO(("Cold plugged HID device is unplugged"));

                /* add this event data into the device list */
                hotplug_add_hp_device(hpEventData);
                HOTPLUGH_INFO(("Setting the state to HOTPLUG_STATE_NEED_TO_UNBIND"));

                /* set the state to HOTPLUG_STATE_FIRED */
                HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_FIRED for device : [%s]",hpDeviceList->devicePath));
                hpDeviceList->deviceState = HOTPLUG_STATE_FIRED;
                hpDevice = hpDeviceList;
            }
        }
        #endif
        
        if(hpDevice)
        {
            if(hpEventData->subSystem == SUBSYSTEM_HUB)
            {
                HOTPLUGH_INFO(("USB Hub device, setting the state to HOTPLUG_STATE_NEED_TO_UNBIND"));
                /* if it is a hub device, set the state to HOTPLUG_STATE_NEED_TO_UNBIND, so that device is removed
                from the list without posting*/
                hpDevice->deviceState = HOTPLUG_STATE_NEED_TO_UNBIND; 
            }

            if(eventStatus == HOTPLUG_HPEVENTDATA_INCOMPLETE)
            {
                strncpy(hpDevice->usbDeviceName,hpEventData->deviceName,NDS_MAX_DEV_LENGTH);  //TODO  
                HOTPLUGH_INFO(("Copying USB device name: %s",hpDevice->usbDeviceName));
                return NULL;
            }


        }
    }
    else /*BIND or UNBIND*/
    {
        HOTPLUGH_INFO(("Bind/Unbind event"));

        hpDevice = hotplug_get_hp_device(hpEventData);
        if(!hpDevice) /*Cold plug*/
        {
        /*
          For cold plugged devices, add the device to the list and
          a)for HOTPLUG_EVENT_USB_DEVICE_UNBINDED event,
            set waitForRemoveEvent and device state to HOTPLUG_STATE_CLIENT_UNBINDED, so that "do nothing" function
            will be called now. Necessary action will be taken when REMOVE event comes for this device.
          b)for HOTPLUG_EVENT_USB_DEVICE_BINDED event, set device state to HOTPLUG_STATE_FIRED, so that
            BINDED event will be posted to client when hotplug_fire_bind_event called.
        */        

            HOTPLUGH_INFO(("Device doesn't exist. It is a Cold plugged device. Adding the device to the list."));
            hotplug_add_hp_device(hpEventData);

            hpDevice = hpDeviceList;
            if(hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_UNBINDED)
            {
				HOTPLUGH_INFO(("Checking if it is a USB device or non USB device"));
				/* check if it is a usb device or some other hotplug device like e-sata */
				if(strstr(hpEventData->devicePath,"usb"))
				{
					HOTPLUGH_INFO(("Its a USB device"));
					/* cold-plugged USB device */
					hpDevice->waitForRemoveEvent = 1;
					hpDevice->deviceState = HOTPLUG_STATE_CLIENT_UNBINDED;                
				}
				else
				{
					/* 
						MSCQ885499: Hotplug Helper is not firing cold Plugged E-Sate device removal event when the e-Sata device is plugged out.
						
						A non usb cold plugged device is plugged out. So we need to fire DEVICE UNPLUG event
					*/
					
					/* set the state to BINDED, so that the function xusb_fire_unbind_event will be called */
					HOTPLUGH_INFO(("Its a non USB device - could be eSata"));
					hpDevice->deviceState = HOTPLUG_STATE_CLIENT_BINDED;  					
				}
            }
            else /*i.e if(hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_BINDED)*/
            {
                hpDevice->deviceState = HOTPLUG_STATE_FIRED;
            }
        }

        /*Copying device specific name*/
        strncpy(hpDevice->deviceName,hpEventData->deviceName,NDS_MAX_DEV_LENGTH); 
        HOTPLUGH_INFO(("Copying deviceName: %s for the subsystem: %d.",hpEventData->deviceName,hpEventData->subSystem));

        /*Setting the device specific type*/
        switch(hpEventData->subSystem)
        {
            case SUBSYSTEM_BLOCK:
                /*the device attached is a storage device */
                hpDevice->deviceType = XHOTPLUG_DEVICE_TYPE_STORAGE;
                break;

            case SUBSYSTEM_NET:
                /*the device attached is a network device */
                hpDevice->deviceType = XHOTPLUG_DEVICE_TYPE_NETWORK;
                break;

            case SUBSYSTEM_HID:
                /*the device attached is a hid device */
                /*ignore this subsystem, as we do not yet support it */
                HOTPLUGH_INFO(("SUBSYSTEM_HID bind event, ignoring it"));
                HOTPLUGH_EXIT_VOID();
                return NULL;           

            case SUBSYSTEM_SERIAL:
                /* the device attached is a usb-serial device */
                hpDevice->deviceType = XHOTPLUG_DEVICE_TYPE_SERIAL;
                break;

            case SUBSYSTEM_USB_DTT:
                /* the device attached is a usb-dtt device */
                hpDevice->deviceType = XHOTPLUG_DEVICE_TYPE_TUNER;
                break;

            default:
                /*ignore this state machine event and subsystem for this device as it is not relevant for the state it is in */
                HOTPLUGH_INFO(("Ignoring event [%d] for this device, as this event and subsystem is not relevant for the state it is in",hpEventData->event)); 
                HOTPLUGH_EXIT_VOID();
                return NULL;

        } 
    }
    HOTPLUGH_EXIT_VOID();
    return hpDevice;
}



/**
*   @brief add the new device entry into the device list
*
*   This function creates a new device node, add the device node at the head of the list.
*
*   The device name and device path is copied from the hpEventData parameter.
*   This function sets the state of the device to HOTPLUG_STATE_NEED_TO_UNBIND and 
*   deviceType to XHOTPLUG_DEVICE_TYPE_USB.
*
*   @param[in] hpEventData - contains the device name and device path
*   @return void
*/
static void hotplug_add_hp_device(HotPlugEventData *hpEventData)
{
    HOTPLUGH_ENTER();
    HotPlugDevice *hpDevice = malloc(sizeof(HotPlugDevice));
    memset(hpDevice,0,sizeof(HotPlugDevice));


    HOTPLUGH_INFO(("adding device [%s] : device path [%s] to the list",hpEventData->deviceName,hpEventData->devicePath));
    hpDevice->next = NULL;

    /*copy the deviceName and devicePath */
    memset(hpDevice->deviceName,0,NDS_MAX_DEV_LENGTH);
    memset(hpDevice->usbDeviceName,0,NDS_MAX_DEV_LENGTH);
    strncpy(hpDevice->devicePath,hpEventData->devicePath,HOTPLUG_MAX_DEVPATH_LENGTH);   

    /*add to the list */
    if(hpDeviceList == NULL)
    {
        hpDeviceList = hpDevice;
        return;
    }

    /*add to the beginning of the list */
    hpDevice->next = hpDeviceList;
    hpDeviceList = hpDevice;   

    HOTPLUGH_EXIT_VOID();
}


/**
*   @brief searches a device node in the device entry
*
*   @param[in] hpEventData - contains the device name and device path
*
*   This function traverses the device list and search for the device node which matches with the device path
*   stored in the hpEventData variable.
*
*   For a USB plug event the device path could be - "/devices/xxxxx/usb1/1-1 and for 
*   a storage device event the device path could be - "/devices/xxxxx/usb1/1-1/1-1:1.0/yyyy
*
*   So, we do strstr to match the device path.
*
*   @return - HotPlugDevice * object if the device entry found, else NULL
*/
static HotPlugDevice *hotplug_get_hp_device(HotPlugEventData *hpEventData)
{
    HotPlugDevice *hpDevice = NULL;

    hpDevice = hpDeviceList;

    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("searching device [%s] in the list",hpEventData->devicePath));

    /*traverse through the device list */
    while(hpDevice != NULL)
    {
            if(strstr(hpEventData->devicePath,hpDevice->devicePath))
            {     
                /*hotplug device object found */
                HOTPLUGH_INFO(("hotplug device object found : device path [%s]",hpDevice->devicePath));
                break;
            }
            else if(strstr(hpDevice->devicePath,hpEventData->devicePath))
            {
                HOTPLUGH_INFO(("hotplug device object found : device path [%s]",hpDevice->devicePath));
                /*hotplug device object found */
                break;
            }

            hpDevice = hpDevice->next;
    }

    HOTPLUGH_EXIT_VOID();
    return hpDevice;
}



/**
*   @brief removes a device node from the device entry
*
*   @param[in] hpEventData - contains the device name and device path
*
*   This function traverses the device list and search for the device node which matches with the device path
*   stored in the hpEventData variable.
*
*   For a USB plug event the device path could be - "/devices/xxxxx/usb1/1-1 and for 
*   a storage device event the device path could be - "/devices/xxxxx/usb1/1-1/1-1:1.0/yyyy
*
*   So, we do strstr to match the device path.
*
*   If found, removes the device object from the device list
*
*   @return - void
*/
static void hotplug_remove_hp_device(HotPlugDevice *hpRemoveDevice)
{
    HotPlugDevice *hpDevice = NULL;
    HotPlugDevice *prevhpDevice = NULL;
    hpDevice = hpDeviceList;

    prevhpDevice = hpDevice;


    while(hpDevice != NULL)
    {

        if(strstr(hpRemoveDevice->devicePath,hpDevice->devicePath))
        {
            /*hotplug device object found */
            if(hpDevice == hpDeviceList)
            {           
                hpDeviceList = hpDeviceList->next;
            }
            else
            {
                prevhpDevice->next = hpDevice->next;
            }

            HOTPLUGH_INFO(("removing usb device : [%s]  path = [%s] from the list",hpDevice->usbDeviceName,hpDevice->devicePath));
            free(hpDevice);         
            break;
        }

        prevhpDevice = hpDevice;
        hpDevice = hpDevice->next;
    }
}

/**
*   @brief deletes all the hotplug device nodes present in the device list
*
*   This function is called when the hotplug helper library is terminated
*/
void hotplug_deleteall_hp_devices(void)
{       
    HotPlugDevice *device = hpDeviceList;

    HOTPLUGH_ENTER();
    while(hpDeviceList != NULL)
    {
        device = hpDeviceList;
        hpDeviceList = hpDeviceList->next;
        free(device);
    }

    HOTPLUGH_EXIT_VOID();
}




/**  
*   @brief This function checks if any hotplug device is not yet signalled to the client.
*   If the driver for the device is not part of the kernel, then the hotplug device may not be
*   reported to the client.
*/
int hotplug_is_hp_device_in_pending_state(void)
{
    int retval = 0;
    HotPlugDevice *hpDevice = NULL;
    HotPlugDevice *prevhpDevice = NULL;

    hpDevice = hpDeviceList;
    prevhpDevice = hpDevice;

    while(hpDevice != NULL)
    {
        /*Device didn't reach HOTPLUG_STATE_FIRED state because necessary pre-requistie events didn't come(kernel automatic bind
        event and unbind event because of hotplug helper unbinding.), or
        Received unbind event for closing of files on already removed device.
        */
        HOTPLUGH_INFO(("deviceName:%s devicePath:%s deviceState:%d waitForRemoveEvent:%d",hpDevice->deviceName,hpDevice->devicePath,hpDevice->deviceState,hpDevice->waitForRemoveEvent));
        if((hpDevice->deviceState < HOTPLUG_STATE_FIRED) || \
            (hpDevice->waitForRemoveEvent == 1 && hpDevice->deviceState == HOTPLUG_STATE_CLIENT_UNBINDED))
        {
            if(hpDevice == hpDeviceList)
            {
                hpDeviceList = hpDeviceList->next;
            }
            else
            {
                prevhpDevice->next = hpDevice->next;
            }

            HOTPLUGH_INFO(("found a device in the pending state : device name = [%s] : path = [%s]",hpDevice->deviceName,hpDevice->devicePath));
            free(hpDevice); /*remove the object from the list */

            /*For stale devices no need to assert, just remove them from list.
            What is a stale device? Device in not prsently connected to STB,
            but still device node present in the list.
            When can it happen? When Received unbind event for closing of files on already removed device.
            For othercase, i.e Device didn't reach HOTPLUG_STATE_FIRED state, assert here.*/
            if(hpDevice->deviceState < HOTPLUG_STATE_FIRED)
            {
                retval = 1;
                break;                
            }
        }

        prevhpDevice = hpDevice;
        hpDevice = hpDevice->next;
    }

    return retval;
}

/**
*   @brief This function returns the last substring in the input variable 'data' having the delimiter
*   @param [in] - data - input variable
*   @param [in] - delimiter - string which is a delimiter in the data
*
*   @return - returns the address of the last substring
*
*   Ex: If the input data is "/devices/usb-serial/ttyUSB0" and the delimiter is "/", then this
*       function returns the address of ttyUSB0
*/
static char *hotplug_get_last_string(char *data,char *delimiter)
{
    char *str;

    str = data;
    while(str)
    {
        str = strstr(data,delimiter);
        if(!str)
            break;

        data = str + 1;
    }

    return data;
}
