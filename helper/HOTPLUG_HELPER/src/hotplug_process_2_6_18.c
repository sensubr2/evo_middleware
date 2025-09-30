#ifdef HOTPLUG_HELPER_DEBUG
#include <stdio.h>
#endif
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#ifndef _BSD_SOURCE
#define _BSD_SOURCE             /*for makedev, major, minor*/
#endif
#include <sys/types.h>
#if __GLIBC_PREREQ(2, 25)
#include <sys/sysmacros.h>
#endif
#include <sys/stat.h>
#include <unistd.h>

#include "hotplug_handler.h"
#include "hotplug_config.h"

/* Compile the complete implementation of this file only if thhe macro HOTPLUG_SUBSYSTEM_HANDLER_V0 is defined. */
#ifdef HOTPLUG_SUBSYSTEM_HANDLER_V0

static int hp_process_usb_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_block_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_net_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_hid_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_input_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
/*hp_process_tty_subsystem is used instead of hp_process_serial_subsystem*/
/*static int hp_process_serial_subsystem(long *ueventTags, HotPlugEventData *hpEventData);*/
static int hp_process_tty_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_usb_dtt_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_hub_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_sound_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_v4l_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_bluetooth_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_cam_subsystem(long *ueventTags, HotPlugEventData *hpEventData);


static int hp_process_common_subsytem(long *ueventTags, HotPlugEventData *hpEventData);

hotplug_subsystem_handler hpSubsystemHandler_v0[] = {
    hp_process_usb_subsystem,       /* SUBSYSTEM_USB */
    hp_process_block_subsystem,     /* SUBSYSTEM_BLOCK */
    hp_process_net_subsystem,       /* SUBSYSTEM_NET */
    hp_process_hid_subsystem,       /* SUBSYSTEM_HID */
    NULL,                           /* SUBSYSTEM_SERIAL */
    hp_process_usb_dtt_subsystem,   /* SUBSYSTEM_USB_DTT */
    hp_process_hub_subsystem,       /* SUBSYSTEM_HUB */
    hp_process_sound_subsystem,     /* SUBSYSTEM_SOUND */
    hp_process_v4l_subsystem,       /* SUBSYSTEM_V4L */
    hp_process_tty_subsystem,       /* SUBSYSTEM_TTY */
    hp_process_input_subsystem,     /* SUBSYSTEM_INPUT */
    hp_process_bluetooth_subsystem, /* SUBSYSTEM_BLUETOOTH */
    hp_process_cam_subsystem        /* SUBSYSTEM_CAM */
};


hotplug_subsystem_handler *hp_2_6_18_get_subsystem_handlers(void)
{
    HOTPLUGH_ENTER();

    HOTPLUGH_INFO(("hpSubsystemHandler_v0 addr = [%p]",hpSubsystemHandler_v0));
    HOTPLUGH_EXIT_VOID();
    return hpSubsystemHandler_v0;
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
static int hp_process_usb_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
    int hidDev;
    char *data;


    do
    {
        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH])){
            break;
        }

        hidDev = 0;
        if(!ueventTags[UEVENT_TAG_MODALIAS])
        {
            /* MODALIAS tag is not present */
            HOTPLUGH_INFO(("MODALIAS tag is not present"));
            do
            {
                /* check if we have received bind driver event for a hid device */
                data = ((char *) (ueventTags[UEVENT_TAG_DEVPATH]));

                /* check if devpath has "hiddev" string in it */
                if(!strstr(data,"hiddev")){
                    break;
                }

                if(!ueventTags[UEVENT_TAG_PHYSDEVDRIVER]){
                    break;
                }


                /* check if PHYSDEVBUS=usb and MAJOR tag is present */
                data = ((char *)(ueventTags[UEVENT_TAG_PHYSDEVBUS]));
                if(data)
                {
                    if(strstr(data,"usb"))
                    {
                        if(!ueventTags[UEVENT_TAG_MAJOR]){
                            break;
                        }
                    }
                }

                /* its a hid device bind driver event */
                hidDev = 1;

            }while(0);


            if(hidDev)
            {
                #ifdef PACE_Y_CABLE_HDD_SUPPORT
                    /* ignore this message */
                    HOTPLUGH_INFO(("PACE_Y_CABLE_HDD_SUPPORT : HID DEV BIND/UNBIND EVENT RECEIVED..ignoring it"));
                break;
                #else
                    HOTPLUGH_INFO(("hid device found"));

                    /* set the subsystem as SUBSYSTEM_HID */
                    hpEventData->subSystem = SUBSYSTEM_HID;

                    /* set the event */
                    if(hpEventData->action == HOTPLUG_ACTION_ADD){
                        hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                    }
                    else{
                        hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
                    }

                    strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
                    hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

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


                    /* received a USB device unplug message, set the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED */
                    HOTPLUGH_INFO(("Received a USB device unplug message, setting the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED"));
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_REMOVED;

                    /* store the devicePath */
                    strncpy(hpEventData->devicePath,data,HOTPLUG_MAX_DEVPATH_LENGTH-1);
                    hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

                }
            }
        }
        else
        {
            int len;
#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
            char        configIfaceName[NDS_MAX_DEV_LENGTH];
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

            HOTPLUGH_INFO(("MODALIAS tag is  present"));
            /* check for UEVENT_TAG_DEVPATH and UEVENT_TAG_DEVICE tags, if not present, ignore this message */
            if(!(ueventTags[UEVENT_TAG_DEVICE])){
                break;
            }

            /* store the deviceName and devicePath */
            data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
            strncpy(hpEventData->devicePath,data,HOTPLUG_MAX_DEVPATH_LENGTH-1);
            hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
            /*
                extract the interface number. Interface number will be the last digit
            */

            data = hotplug_get_last_string(data,"/");
            HOTPLUGH_INFO(("inteface string = [%s]",data));

            if(!data)
            {
                HOTPLUGH_INFO(("Error : Error in extracting the interface number. Ignoring the netlink message"));
                break;
            }
#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
            /* Store the Config num & interface num */
            data = hotplug_get_last_string(data,":");
            memset(configIfaceName,0,NDS_MAX_DEV_LENGTH);
            strncpy(configIfaceName,data,NDS_MAX_DEV_LENGTH);
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */
            data = hotplug_get_last_string(data,".");
            if(!data)
            {
                HOTPLUGH_INFO(("Error : Error in extracting the interface number. Ignoring the netlink message"));
                break;
            }

            HOTPLUGH_INFO(("inteface string = [%s]",data));

            hpEventData->interfaceNo = atoi(data);
            HOTPLUGH_INFO(("Interface number = [%s] [%d]",data, hpEventData->interfaceNo));

            data = (char *)ueventTags[UEVENT_TAG_DEVICE];
            len = strlen(data);

            /*
                Interface name will be in the form - "/proc/bus/001/002".
                Point the data variable to point to the location at 0 ie length - 7
            */
            if(len > 7)
            {
                data += (len - 7);
            }

            strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH-1);
            hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
            HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
            if(hotplug_construct_USBConfigNumIfaceNumString(configIfaceName, sizeof(configIfaceName))>= 0)
            {
                /* Append ConfigNum and InterfaceNum along with deviceName in order to support multiple interface */
                strncat(hpEventData->deviceName,configIfaceName,NDS_MAX_DEV_LENGTH);
                HOTPLUGH_INFO(("Contructed Device Name[%s] IfaceNum[%d]",
                                hpEventData->deviceName,hpEventData->interfaceNo));
            }
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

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
                        #ifdef PACE_Y_CABLE_HDD_SUPPORT
                        HOTPLUGH_INFO(("PACE_Y_CABLE_HDD_SUPPORT, setting the subsystem to  to SUBSYSTEM_HID"));
                        hpEventData->subSystem = SUBSYSTEM_HID;
                        #endif
                    }
                    else if(cls == 9)
                    {
                        HOTPLUGH_INFO(("USB Hub device, setting the subsystem to  to SUBSYSTEM_HUB"));
                        hpEventData->subSystem = SUBSYSTEM_HUB;
                    }
            else
            {
                        /*For misra Warning */
            int d;
            d = 0;
            HOTPLUGH_INFO(("cls of the attached usb device is : [%d]",cls));
            }
                    if(cls == 1 && sub == 2 && prot == 0) /*Audio Streaming interface*/
                    {
                        /*Ignore the processing for Audio stream interface as all the pcm events are generted
                          by the driver when Audio Control Interface is processed */
                        if(hpEventData->action == HOTPLUG_ACTION_ADD)
                        {
                            HOTPLUGH_INFO(("It is a Audio Streaming interface, unbind the driver for this interface."));
                            HOTPLUGH_INFO(("unbinding %s : interfaceNo = [%d]",hpEventData->deviceName,hpEventData->interfaceNo));
                            usb_unbind_driver(hpEventData->deviceName,hpEventData->interfaceNo);
                        }
                        HOTPLUGH_INFO(("Ignoring Audio Streaming interface event."));
                        return HOTPLUG_HPEVENTDATA_IGNORE;
                    }
            else
            {
            /*For misra Warning*/
            }
                }
            }

            /* store the event as HOTPLUG_EVENT_USB_DEVICE_ATTACHED if action is add, else HOTPLUG_EVENT_USB_DEVICE_REMOVED */
            if(hpEventData->action == HOTPLUG_ACTION_ADD)
            {
                if(storageDevice){
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE;
                }
                else{
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_ATTACHED;
                }
            }
            else
            {
                /* received a USB device unplug message, set the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED */
                HOTPLUGH_INFO(("Received a USB device unplug message, setting the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED"));
                hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_REMOVED;

                /*We get usb device name for remove event when modalias present,
                and we want to save it into hp_device.*/
                HOTPLUGH_INFO(("Received incomplte remove usb_interface message, ignoring it"));

                /*
                    We have now received a interface removal event.
                    We still need to get the device removal event. Return EVENT_DATA_INCOMPLETE. So that the usb device name is saved (if not
                    already saved as in the case of cold plug devices).
                */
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


/**
*   @brief process a uevent kernel message with SUBSYSTEM=block
*
*   SUBSYSTEM=block uevent messages are received when the the driver is binded or binded for a usb storage device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED, HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/
static int hp_process_block_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
        /*check if PHYSDEVBUS is scsi, if not ignore this message */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVBUS];
        if(!data){
            break;
        }

        if(strncmp(data,"scsi",4)){
            break;
        }

        /*check if PHYSDEVPATH is present, if not ignore this message */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
        if(!data){
            break;
        }



        /*Now check if the device type is disk or partition, (ie sda or sda1) */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
        if(!data){
            break;
        }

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

        /* the device name will be of the format - /block/sd*. So skip /block/ */
        data += 7;

        /*store the deviceName */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));
        /*now store the devicePath. for BLOCK, store the PHYSDEVPATH value  */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

        /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */

        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    return eventStatus;
}



/**
*   @brief process a uevent kernel message with SUBSYSTEM=net
*
*   SUBSYSTEM=net uevent messages are received when the the driver is binded or binded for a usb network device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/

static int hp_process_net_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
        /*check if PHYSDEVBUS is usb */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVBUS];
        if(!data){
            break;
        }

        if(strcmp(data,"usb")){
            break;
        }

        /*check for UEVENT_TAG_INTERFACE tag */
        data = (char *)ueventTags[UEVENT_TAG_INTERFACE];
        if(!data){
            break;
        }

        /*store the device name and device path */
        HOTPLUGH_INFO(("INTERFACE=%s",data));
        strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH-1);
        hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';

        /*now store the devicePath. for NET, store the PHYSDEVPATH value      */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

        /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */

        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;

    }while(0);

    return eventStatus;

}


/**
*   @brief process a uevent kernel message with SUBSYSTEM=hid
*
*   SUBSYSTEM=hid uevent messages are received when the the driver is binded or binded for a hid device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/

static int hp_process_hid_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

        #if 0
        /* we receive this subsystem for kernels 2.6.28 and above */
        #ifdef PACE_Y_CABLE_HDD_SUPPORT
            HOTPLUGH_INFO(("PACE_Y_CABLE_HDD_SUPPORT : HID DEV BIND/UNBIND EVENT RECEIVED..ignoring it"));
        #else
            HOTPLUGH_INFO(("hid device found"));
            hidDev = 1;
            hpEventData->subSystem = SUBSYSTEM_HID;

            /* set the event */
            if(hpEventData->action == HOTPLUG_ACTION_ADD){
                hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
            }
            else{
                hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
            }

            strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);

            HOTPLUGH_INFO(("Event set to[%d] : subsystem set to HID",hpEventData->event));
        #endif

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;

        #endif
    }while(0);

    return eventStatus;
}

/*hp_process_tty_subsystem is used instead of hp_process_serial_subsystem*/
#if 0
/**
*   @brief process a uevent kernel message with SUBSYSTEM=usb-serial
*
*   SUBSYSTEM=usb-serial uevent messages are received when the the driver is binded or binded for a usb serial device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/
static int hp_process_serial_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

         /* extract the device name from the device path */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        /* set the event */
        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        /* copy the device path */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
        /*store the deviceName */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /*If the device nodes doesn't exist create them.*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    return eventStatus;
}
#endif

/**
*   @brief process a uevent kernel message with SUBSYSTEM=tty
*
*   SUBSYSTEM=tty uevent messages are received when the the driver is binded or binded for a usb serial device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/

static int hp_process_tty_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    HOTPLUGH_ENTER();

    do
    {

        /* check if PHYSDEVPATH is present or not. If not present, then ignore it */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
        if(!data){
            break;
        }


         /* extract the device name from the device path */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        /* copy the device name */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH-1);
        hotplug_strncat(hpEventData->deviceName,(char *)data,NDS_MAX_DEV_LENGTH-1);
        hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

        /*Device name is constructed, now create device nodes*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

        /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */

        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;

    }while(0);

    return eventStatus;

}

/**
*   @brief process a uevent kernel message with SUBSYSTEM=usb-dtt
*
*   SUBSYSTEM=usb-dtt uevent messages are received when the the driver is binded or binded for a usb tuner device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/
static int hp_process_usb_dtt_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;


     /* check if PHYSDEVPATH is present or not. If not present, then ignore it */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
        if(!data){
            break;
        }

        /* extract the device name from the DEVPATH */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        HOTPLUGH_INFO(("device name = %s",data));

        if(0 != strncmp(data,"usbtuner",strlen("usbtuner")))
        {
            HOTPLUGH_INFO(("Ignoring DTT device(%s) as it is not a tuner device.",data));
            break; /*we want to process only tuner device and ignore other DTT devices.*/
        }


        /* set the event */
        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        /*store the deviceName */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /* copy the device path */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

         eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}

/**
*   @brief process a uevent kernel message with SUBSYSTEM=sound
*
*   SUBSYSTEM=sound uevent messages are received when the the driver is binded or binded for a usb audio device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/
static int hp_process_sound_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
    struct stat statBuf = {0};
    int createDevFile = 1;
    char *data;
    HOTPLUGH_ENTER();

     /*
        check if PHYSDEVPATH=<NULL>. If it is so, ignore the message. when the fd of the usb mic is closed after the device is unplugged
        we get the netlink message with PHYSDEVPATH=<NULL> from the kernel. so we need to ignore this message
     */
    data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];

    if(!data)
    {
        HOTPLUGH_INFO(("PHYSDEVPATH tag not present : Ignoring this message"));
        return eventStatus;
    }

    if(!strncmp(data,"<NULL>",6))
    {
        HOTPLUGH_INFO(("PHYSDEVPATH=<NULL> : Ignoring this message"));
        return eventStatus;
    }
    strncpy(hpEventData->deviceName,"/dev/snd/",NDS_MAX_DEV_LENGTH);
    /*Create /dev/snd folder if doesn't exist.*/
    if(stat(hpEventData->deviceName, &statBuf) < 0)
    {
        HOTPLUGH_INFO(("%s doesn't exist. Creating this folder.\n",hpEventData->deviceName));
        if(mkdir(hpEventData->deviceName, S_IRWXU | S_IRWXG) < 0)
        {
            HOTPLUGH_INFO(("mkdir(%s) failed, errno = %d\n",hpEventData->deviceName,errno));
        }
    }
    eventStatus = hp_process_common_subsytem(ueventTags,hpEventData);

    /*Ignore all Audio events except pcmC0D0c i.e capture device event*/
    if(HOTPLUG_HPEVENTDATA_COMPLETE == eventStatus)
    {
        if(strstr(hpEventData->deviceName,"pcmC") &&  \
             (*(hpEventData->deviceName + strlen(hpEventData->deviceName) - 1) == DEVICE_TYPE_PCM_CAPTURE)){
            eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
        }
        else {
            eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
        }
    }

    /*If the device nodes doesn't exist create them.*/
    if(hpEventData->action == HOTPLUG_ACTION_ADD)
    {
        int major_num,minor_num;

        major_num = atoi((char *)ueventTags[UEVENT_TAG_MAJOR]);
        minor_num = atoi((char *)ueventTags[UEVENT_TAG_MINOR]);

        memset(&statBuf,0,sizeof(struct stat));
        if(stat(hpEventData->deviceName, &statBuf) == 0)
        {
            if((major(statBuf.st_rdev) == major_num) && (minor(statBuf.st_rdev) == minor_num))
            {
                HOTPLUGH_INFO(("Device already exist with major = %d minor = %d\n",major(statBuf.st_rdev),minor(statBuf.st_rdev)));
            createDevFile = 0;
            }
            else
            {
                HOTPLUGH_INFO(("Device already exist with invalid major = %d minor = %d, unlinking the device file\n",major(statBuf.st_rdev),minor(statBuf.st_rdev)));
                unlink(hpEventData->deviceName);
            }
        }
    if(createDevFile)
    {
            HOTPLUGH_INFO(("Creating the node(%s) with major = %d minor = %d\n",hpEventData->deviceName,major_num,minor_num));
            if (mknod (hpEventData->deviceName, S_IFCHR | S_IRWXU | S_IRWXG , makedev(major_num, minor_num)) < 0)
            {
                HOTPLUGH_INFO(("mknod(%s) failed, errno = %d\n",hpEventData->deviceName,errno));
            }
        }
    }
    else
    {
         HOTPLUGH_INFO(("Removing device node(%s) \n",hpEventData->deviceName));
         unlink(hpEventData->deviceName);

    }

    return eventStatus;
}


/**
*   @brief process a uevent kernel message with SUBSYSTEM=v4l
*
*   SUBSYSTEM=v4l uevent messages are received when the the driver is binded or binded for a usb video device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/

static int hp_process_v4l_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    HOTPLUGH_ENTER();
    strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
    return hp_process_common_subsytem(ueventTags,hpEventData);
}


/**
*   @brief process a uevent kernel message with SUBSYSTEM=bluetooth
*
*   SUBSYSTEM=bluetooth uevent messages are received when the the driver is binded or binded for a usb network device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/

static int hp_process_bluetooth_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();
    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
        /*check if PHYSDEVBUS is bluetooth */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVBUS];
        if(!data){
            break;
        }

        if(strcmp(data,"bluetooth")){
            break;
        }

        if((char *)ueventTags[UEVENT_TAG_DEVPATH] != NULL)
        {
            /*now store the devicePath. for NET, store the PHYSDEVPATH value      */
            strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
            hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

            data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
            data = hotplug_get_last_string(data,"/");

            strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH-1);
            hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
            HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));
        }
        else
        {
             HOTPLUGH_INFO(("hp_process_bluetooth_subsystem UEVENT_TAG_PHYSDEVPATH data = NULL\n"));
        }

        /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */
        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    return eventStatus;

}


static int hp_process_cam_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;


     /* check if PHYSDEVPATH is present or not. If not present, then ignore it */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
        if(!data){
            break;
        }

        /* extract the device name from the DEVPATH */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        HOTPLUGH_INFO(("device name = %s",data));

        if(0 != strncmp(data,"usbtuner",strlen("usbtuner")))
        {
            HOTPLUGH_INFO(("Ignoring DTT device(%s) as it is not a tuner device.",data));
            break; /*we want to process only tuner device and ignore other DTT devices.*/
        }


        /* set the event */
        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        /*store the deviceName */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /* copy the device path */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

         eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}



/**
*   @brief process a uevent kernel message for subsytems which require common processing
*
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/


static int hp_process_common_subsytem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;


     /* check if PHYSDEVPATH is present or not. If not present, then ignore it */
        data = (char *)ueventTags[UEVENT_TAG_PHYSDEVPATH];
        if(!data){
            break;
        }

        /* extract the device name from the DEVPATH */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }



        /* set the event */
        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        /*store the deviceName */
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /* copy the device path */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_PHYSDEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

         eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}


/**
*   @brief This function is just a filler. This function will most likely will not be called for a
*           2.6.18* kernel as there is no SUBSYSTEM=hub.
*/
static int hp_process_hub_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    HOTPLUGH_ENTER();

    HOTPLUGH_EXIT((HOTPLUG_HPEVENTDATA_IGNORE));
    return HOTPLUG_HPEVENTDATA_IGNORE;
}


/**
*   @brief process a uevent kernel message with SUBSYSTEM=input
*
*   SUBSYSTEM=input uevent messages are received when the the driver is binded or binded for a usb video device
*
*   This function generates the state machine events HOTPLUG_EVENT_USB_DEVICE_BINDED and HOTPLUG_EVENT_USB_DEVICE_UNBINDED
*
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*
*   @return - returns HOTPLUG_HPEVENTDATA_IGNORE if the received message has to be ignored by the caller,
*   return HOTPLUG_HPEVENTDATA_COMPLETE if the message is successfully processed and an state machine event is generated and stored in
*   the hpEventData variable
*/
static int hp_process_input_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
   char *data;
   int eventStatus;
   struct stat statBuf = {0};

    HOTPLUGH_ENTER();
    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

     /* check if MAJOR number is present or not. If not present, then ignore it */
        data = (char *)ueventTags[UEVENT_TAG_MAJOR];
        if(!data){
            break;
        }
        data = (char *)ueventTags[UEVENT_TAG_MINOR];
        if(!data){
            break;
        }
        strncpy(hpEventData->deviceName,"/dev/input/",NDS_MAX_DEV_LENGTH);

        /*Create /dev/input folder if doesn't exist.*/
        if(stat(hpEventData->deviceName, &statBuf) < 0)
        {
            HOTPLUGH_INFO(("%s doesn't exist. Creating this folder.\n",hpEventData->deviceName));
            if(mkdir(hpEventData->deviceName, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP) < 0)
            {
                HOTPLUGH_INFO(("mkdir(%s) failed, errno = %d\n",hpEventData->deviceName,errno));
            }
        }
        eventStatus = hp_process_common_subsytem(ueventTags,hpEventData);

        /*If the device nodes doesn't exist create them.*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}

#else
/*
*    If the macro HOTPLUG_SUBSYSTEM_HANDLER_V0 is not defined, set the hpSubsystemHandler_v0 handler functions
*    to NULL
*/
hotplug_subsystem_handler hpSubsystemHandler_v0[] = {
    NULL,       /* SUBSYSTEM_USB */
    NULL,       /* SUBSYSTEM_BLOCK */
    NULL,       /* SUBSYSTEM_NET */
    NULL,       /* SUBSYSTEM_HID */
    NULL,       /* SUBSYSTEM_SERIAL */
    NULL,       /* SUBSYSTEM_USB_DTT */
    NULL,       /* SUBSYSTEM_HUB */
    NULL,       /* SUBSYSTEM_SOUND */
    NULL,       /* SUBSYSTEM_V4L */
    NULL,       /* SUBSYSTEM_TTY */
    NULL,       /* SUBSYSTEM_INPUT */
    NULL        /* SUBSYSTEM_CAM */
};
#endif /* HOTPLUG_SUBSYSTEM_HANDLER_V0 */
