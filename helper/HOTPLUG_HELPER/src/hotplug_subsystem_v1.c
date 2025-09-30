#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#ifndef __USE_BSD
#define __USE_BSD  /*Needed for sys/sysmacros.h and major() and minor macros*/
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "hotplug_handler.h"
#include "hotplug_config.h"

/*
    Compile the complete implementation of this file only if thhe macro HOTPLUG_SUBSYSTEM_HANDLER_V1
    is defined.
*/
#ifdef HOTPLUG_SUBSYSTEM_HANDLER_V1

#ifndef major
#define major(dev)  ((dev)>>8)
#define minor(dev)  ((dev) & 0xff)
#define makedev(ma,mi)  ((ma)<<8 | (mi))
#endif
#define SOUND_DEV_DIR "/dev/snd"
#define INPUT_DEV_DIR "/dev/input"

UEventTagInfo uevent_devtype_tagvalues[] = {
        {.id = DEVTYPE_USB_DEVICE,      .tag = "usb_device"},
        {.id = DEVTYPE_USB_INTERFACE,   .tag = "usb_interface"},
        {.id = DEVTYPE_DISK,            .tag = "disk"},
        {.id = DEVTYPE_PARTITION,       .tag = "partition"}
};

singleLinkedList *hpEventListHead = NULL;

#ifdef HELPER_DEVICE_NAME_SUPPORT_FOR_KER_VER_3_ABOVE
static char deviceName[NDS_MAX_DEV_LENGTH];
#endif

static int hp_process_usb_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_block_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_net_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_hid_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_input_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_serial_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_usb_dtt_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_hub_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_sound_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_v4l_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_bluetooth_subsystem(long *ueventTags, HotPlugEventData *hpEventData);
static int hp_process_cam_subsystem(long *ueventTags, HotPlugEventData *hpEventData);

extern HotPlugDevice *hotplug_get_hp_device_by_name(HotPlugEventData *hpEventData);

hotplug_subsystem_handler hpSubsystemHandler_v1[] = {
    hp_process_usb_subsystem,       /* SUBSYSTEM_USB */
    hp_process_block_subsystem,     /* SUBSYSTEM_BLOCK */
    hp_process_net_subsystem,       /* SUBSYSTEM_NET */
    hp_process_hid_subsystem,       /* SUBSYSTEM_HID */
    NULL,                           /* SUBSYSTEM_SERIAL */
    hp_process_usb_dtt_subsystem,   /* SUBSYSTEM_USB_DTT */
    hp_process_hub_subsystem,       /* SUBSYSTEM_HUB */
    hp_process_sound_subsystem,     /* SUBSYSTEM_SOUND */
    hp_process_v4l_subsystem,       /* SUBSYSTEM_V4L */
    hp_process_serial_subsystem,    /* SUBSYSTEM_TTY */
    hp_process_input_subsystem,     /* SUBSYSTEM_INPUT */
    hp_process_bluetooth_subsystem, /* SUBSYSTEM_BLUETOOTH */
    hp_process_cam_subsystem        /* SUBSYSTEM_USB_CAM */

};

static int hp_process_hid_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("HID SUBSYSTEM"));

    HOTPLUGH_EXIT(HOTPLUG_HPEVENTDATA_IGNORE);
    return HOTPLUG_HPEVENTDATA_IGNORE;
}

static int hp_process_input_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
    struct stat statBuf = {0};

    HOTPLUGH_ENTER();
    do
    {
        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH])){
            break;
        }

         /* check for UEVENT_TAG_DEVNAME */
        if(!(ueventTags[UEVENT_TAG_DEVNAME])){
            break;
        }
/* ToDo: Composite */
#if defined(IGNORE_HID_INTERFACE) && !defined(HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
        HOTPLUGH_INFO(("Ignoring the netlink message as IGNORE_HID_INTERFACE is enabled."));
        return HOTPLUG_HPEVENTDATA_IGNORE ;
        #endif/*IGNORE_HID_INTERFACE*/
        /*Allow only devices with interface name input/eventx for further processing and ignore rest all*/
        if(strstr((char *)ueventTags[UEVENT_TAG_DEVNAME],"input/event")==NULL)
            {
                HOTPLUGH_INFO(("Ignoring device name %s",(char *)ueventTags[UEVENT_TAG_DEVNAME]));
                break;
            }
        /*Create /dev/input folder if doesn't exist.*/
        if(stat(INPUT_DEV_DIR, &statBuf) < 0)
        {
            HOTPLUGH_INFO(("%s doesn't exist. Creating this folder.\n",INPUT_DEV_DIR));
            if(mkdir(INPUT_DEV_DIR, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP) < 0)
            {
                HOTPLUGH_INFO(("mkdir(%s) failed, errno = %d\n",INPUT_DEV_DIR,errno));
            }
        }

        /* copy the device name */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,(char *)ueventTags[UEVENT_TAG_DEVNAME],NDS_MAX_DEV_LENGTH);
        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

        /*Device name is constructed, now create device nodes*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH);


        /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */

        if(hpEventData->action == HOTPLUG_ACTION_ADD){
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
        }
        else{
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
        }

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;

    }while(0);
    HOTPLUGH_EXIT(eventStatus);

    return eventStatus;
}

static int hp_process_hub_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("HUB SUBSYSTEM"));
    return HOTPLUG_HPEVENTDATA_IGNORE;
}

static int hp_process_usb_dtt_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    HOTPLUGH_ENTER();

    do
    {
         /* extract the device name from the device path */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        /*store the deviceName */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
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

static int hp_process_sound_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
    struct stat statBuf = {0};

    HOTPLUGH_ENTER();

    do
    {
        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH])){
            break;
        }
         /* check for UEVENT_TAG_DEVNAME */
        if(!(ueventTags[UEVENT_TAG_DEVNAME]))
        {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVNAME = %s \n",ueventTags[UEVENT_TAG_DEVNAME]));
            break;
        }

        /*Create /dev/snd folder if doesn't exist.*/
        if(stat(SOUND_DEV_DIR, &statBuf) < 0)
        {
            HOTPLUGH_INFO(("%s doesn't exist. Creating this folder.\n",SOUND_DEV_DIR));
            if(mkdir(SOUND_DEV_DIR, S_IRWXU | S_IRWXG) < 0)
            {
                HOTPLUGH_INFO(("mkdir(%s) failed, errno = %d\n",SOUND_DEV_DIR,errno));
            }
        }

        /* copy the device name */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,(char *)ueventTags[UEVENT_TAG_DEVNAME],NDS_MAX_DEV_LENGTH);
        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

        /*Device name is constructed, now create device nodes*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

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

        if(strstr(hpEventData->deviceName,"pcmC") &&  \
             (*(hpEventData->deviceName + strlen(hpEventData->deviceName) - 1) == DEVICE_TYPE_PCM_CAPTURE)){
            eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
        }
        else {
            eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
        }

    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}

static int hp_process_v4l_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    HOTPLUGH_ENTER();

    do
    {
        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH])){
            break;
        }
         /* check for UEVENT_TAG_DEVNAME */
        if(!(ueventTags[UEVENT_TAG_DEVNAME]))
        {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVNAME = %s \n",ueventTags[UEVENT_TAG_DEVNAME]));
            break;
        }

        /* copy the device name */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,(char *)ueventTags[UEVENT_TAG_DEVNAME],NDS_MAX_DEV_LENGTH);
        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

        /*Device name is constructed, now create device nodes*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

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

        eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}

static int hp_process_usb_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;
    int hidDev,i;
    char *data;
    #ifndef NETLINK_MESSAGE_3G_USB_MODEM_FIX
    HotPlugEventData *hpEventData_inList = NULL;
    int ret;
#endif /*NETLINK_MESSAGE_3G_USB_MODEM_FIX*/
    HOTPLUGH_ENTER();

    do
    {
        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH]))
        {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVPATH missing!!"));
            break;
        }

        /* check the UEVENT_TAG_DEVTYPE */
        if(!(ueventTags[UEVENT_TAG_DEVTYPE]))
        {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVTYPE missing!!"));
            break;
        }
        data = (char *)ueventTags[UEVENT_TAG_DEVTYPE];
                for(i = 0; i < (sizeof(uevent_devtype_tagvalues) / sizeof(uevent_devtype_tagvalues[0])); i++)
        {
            if(!strcmp(data,uevent_devtype_tagvalues[i].tag))
            {
                break;
            }
        }

        switch(i)
        {

            case DEVTYPE_USB_DEVICE:
            {
                HOTPLUGH_INFO(("DEVTYPE_USB_DEVICE"));

                /* check for UEVENT_TAG_DEVNAME tags, if not present, ignore this message */
                if(!(ueventTags[UEVENT_TAG_DEVNAME])){
                    break;
                }
                 /* store the deviceName and devicePath */
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
                hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

                data = (char *)ueventTags[UEVENT_TAG_DEVNAME];
                int len = strlen(data);

                if(len > 7)
                {
                    data += (len - 7);
                }
                strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH-1);
                hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

#ifdef HELPER_DEVICE_NAME_SUPPORT_FOR_KER_VER_3_ABOVE
                strncpy(deviceName,hpEventData->deviceName,NDS_MAX_DEV_LENGTH-1);
#endif

                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                {
#if !defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) && !defined(HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
                    hpEventData_inList = malloc(sizeof(HotPlugEventData));
                    if(hpEventData_inList == NULL)
                    {
                        HOTPLUGH_INFO(("malloc failed, errno = %d\n",errno));
                        break;
                    }
                    HOTPLUGH_INFO(("Usb Device DEVPATH[%s]",hpEventData->devicePath));

                    memcpy(hpEventData_inList,hpEventData,sizeof(HotPlugEventData));

                    add_element_to_list(hpEventData_inList,hpEventListHead, ret);
                    if(ret == -1)
                    {
                        HOTPLUGH_INFO(("add_element_to_list failed."));
                        break;
                    }
                    #endif /*NETLINK_MESSAGE_3G_USB_MODEM_FIX*/

                }
                else
                {

                    /* received a USB device unplug message, set the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED */
                    HOTPLUGH_INFO(("Received a USB device unplug message, setting the event to HOTPLUG_EVENT_USB_DEVICE_REMOVED"));
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_REMOVED;
                }
            }
            break;

            case DEVTYPE_USB_INTERFACE:
            {
                HOTPLUGH_INFO(("DEVTYPE_USB_INTERFACE"));

                uint8_t storageDevice = 0;
                int cls = 0, sub = 0, prot = 0; /*usb cls, sub, protocol*/
#if defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) || defined (HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
                char        configIfaceName[NDS_MAX_DEV_LENGTH];
#endif /* NETLINK_MESSAGE_3G_USB_MODEM_FIX && HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

#if defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) || defined (HELPER_USB_COMPOSITE_DEVICE_SUPPORT)

                /* check for UEVENT_TAG_DEVICE tags, if not present, ignore this message */
                if(!(ueventTags[UEVENT_TAG_DEVICE])){
                    HOTPLUGH_INFO(("UEVENT_TAG_DEVICE missing!!"));
                    break;
                }
                /* store the deviceName */
                data = (char *)ueventTags[UEVENT_TAG_DEVICE];
                int len = strlen(data);

                /* device tag will be /bus/usb/XXX/YYY, so truncating "/bus/usb/" here */
                if(len > 7)
                {
                    data += (len - 7);
                }
                strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH-1);
                hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));
#endif /*  NETLINK_MESSAGE_3G_USB_MODEM_FIX || HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

                /* store the devicePath */
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
                hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
                HOTPLUGH_INFO(("Usb Interface DEVPATH[%s]",hpEventData->devicePath));

                /* Locating the interface info from the device path */
                data = hotplug_get_last_string(hpEventData->devicePath,"/");
#if defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) || defined (HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
                /* Store the Config num & interface num */
                data = hotplug_get_last_string(data,":");
                if(NULL == data)
                {
                        HOTPLUGH_INFO(("Error in extracting the config & interface number. Ignoring the netlink message"));
                        break;
                }
                memset(configIfaceName,0,NDS_MAX_DEV_LENGTH);
                strncpy(configIfaceName,data,NDS_MAX_DEV_LENGTH);

                /* Get interface name string start position */
                data = hotplug_get_last_string(configIfaceName,".");
                if(!data)
                {
                    HOTPLUGH_INFO(("Error in extracting the interface number. Ignoring the netlink message"));
                    break;
                }

                /* Update interface number */
                hpEventData->interfaceNo = atoi(data);
                HOTPLUGH_INFO(("Interface number = [%s]->[%d]",data, hpEventData->interfaceNo));

#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
                if(hotplug_construct_USBConfigNumIfaceNumString(configIfaceName, sizeof(configIfaceName))>= 0)
                {
                    /* Append ConfigNum and InterfaceNum along with deviceName in order to support multiple interface */
                    strncat(hpEventData->deviceName,configIfaceName,NDS_MAX_DEV_LENGTH);
                    HOTPLUGH_INFO(("Contructed Device Name[%s] IfaceNum[%d]",
                                    hpEventData->deviceName,hpEventData->interfaceNo));
                }
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */
#else
                /* remove the interface info from the device path */
                *(data - 1) = 0;
#endif /*NETLINK_MESSAGE_3G_USB_MODEM_FIX*/

                /* check if the attached usb device is a storage device or not. */
                if(ueventTags[UEVENT_TAG_INTERFACE])
                {
                    char *tmp;
                    data = (char *)ueventTags[UEVENT_TAG_INTERFACE];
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
/* ToDo: Composite */
#if defined(IGNORE_HID_INTERFACE) && !defined(HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
                            HOTPLUGH_INFO(("Ignoring the netlink message as IGNORE_HID_INTERFACE is enabled."));
                            return  HOTPLUG_HPEVENTDATA_IGNORE;
                            #endif /*IGNORE_HID_INTERFACE*/

                            HotPlugDevice *hpDevice = NULL;
                            HotPlugEventData hpEventdata;
                            char *Data = NULL;
                            int len;
                            /* hid device */
                            HOTPLUGH_INFO(("hid device"));
                            hidDev = 1;
                /*Ignoring the hid interface for sound device*/
                Data = (char *)ueventTags[UEVENT_TAG_DEVICE];
                if(Data != NULL)
                {
                    len = strlen(Data);
                    if(len > 7)
                    {
                        Data += (len - 7);
                    }
                        strncpy(hpEventdata.deviceName,Data,NDS_MAX_DEV_LENGTH-1);
                        hpEventdata.deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                        HOTPLUGH_INFO(("Device Name = [%s]",hpEventdata.deviceName));

                        hpDevice = hotplug_get_hp_device_by_name(&hpEventdata);
                    if(hpDevice)
                    {
                        if(hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_SOUND)
                        {
                            HOTPLUGH_INFO(("Ignore other interfaces on Audio device."));
                            return  HOTPLUG_HPEVENTDATA_IGNORE;
                        }
                    }
                }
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
                        else if(cls == 1 && sub == 2 && prot == 0)
                        {
                            char *Data;
                            int len;
                            if(hpEventData->action == HOTPLUG_ACTION_ADD)
                            {
                            Data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
                            Data = hotplug_get_last_string(Data,"/");
                            HOTPLUGH_INFO(("inteface string = [%s]",Data));
                            if(!Data)
                            {
                                HOTPLUGH_INFO(("Error : Error in extracting the interface number. Ignoring the netlink message"));
                                break;
                            }

                            Data = hotplug_get_last_string(Data,".");
                            if(!Data)
                            {
                                HOTPLUGH_INFO(("Error : Error in extracting the interface number. Ignoring the netlink message"));
                                break;
                            }

                            HOTPLUGH_INFO(("inteface string = [%s]",Data));

                            hpEventData->interfaceNo = atoi(Data);
                            HOTPLUGH_INFO(("Interface number = [%s] [%d]",Data, hpEventData->interfaceNo));

                            Data = (char *)ueventTags[UEVENT_TAG_DEVICE];
                            len = strlen(Data);
                            if(len > 7)
                            {
                                Data += (len - 7);
                            }

                            strncpy(hpEventData->deviceName,Data,NDS_MAX_DEV_LENGTH-1);
                            hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                            HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

                            HOTPLUGH_INFO(("Audio Device ignore\n"));
                            HOTPLUGH_INFO(("unbinding %s : interfaceNo = [%d]",hpEventData->deviceName,hpEventData->interfaceNo));
                            usb_unbind_driver(hpEventData->deviceName,hpEventData->interfaceNo);
                            }
                            HOTPLUGH_INFO(("Ignoring Audio Streaming interface event."));

                            return HOTPLUG_HPEVENTDATA_IGNORE;
                        }
                    }
                }

                /* store the event as HOTPLUG_EVENT_USB_DEVICE_ATTACHED if action is add, else HOTPLUG_EVENT_USB_DEVICE_REMOVED */
                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                {
#if !defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) || defined (HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
                    HOTPLUGH_INFO(("searching in list with devicePath: %s",hpEventData->devicePath));
                    get_element_from_list_by_strcmp(hpEventData->devicePath,hpEventListHead, \
                                                    HotPlugEventData,hpEventData_inList,devicePath);
                    if(hpEventData_inList)
                    {
                        strncpy(hpEventData->deviceName,hpEventData_inList->deviceName,NDS_MAX_DEV_LENGTH-1);
                        hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                        HOTPLUGH_INFO(("Device Name in list= [%s]",hpEventData_inList->deviceName));
                        remove_element_from_list_by_Element(hpEventListHead,HotPlugEventData,hpEventData_inList);
                    }
#endif /*NETLINK_MESSAGE_3G_USB_MODEM_FIX*/

#ifdef HELPER_DEVICE_NAME_SUPPORT_FOR_KER_VER_3_ABOVE
                    strncpy(hpEventData->deviceName,deviceName,NDS_MAX_DEV_LENGTH-1);
#endif
                    HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

                    if(storageDevice){
                        hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_ATTACHED_STORAGE;
                    }
                    else{
                        hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_ATTACHED;
                    }
                }
            }
            break;
            default:
                HOTPLUGH_INFO(("Default:"));
                break;
        }

        if(hpEventData->event != -1)
        {
            eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
            HOTPLUGH_INFO(("Setting eventStatus to HOTPLUG_HPEVENTDATA_COMPLETE."));
        }
    }while(0);

    HOTPLUGH_EXIT((eventStatus));
    return eventStatus;
}

static int hp_process_block_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus;
    uint32_t i;
    char     sys_path[HOTPLUG_MAX_DEVPATH_LENGTH]={0};
    char     *linkpath = NULL;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH]))
            {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVPATH = %s \n",ueventTags[UEVENT_TAG_DEVPATH]));
            break;
            }


         /* check for UEVENT_TAG_DEVNAME */
        if(!(ueventTags[UEVENT_TAG_DEVNAME]))
            {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVNAME = %s \n",ueventTags[UEVENT_TAG_DEVNAME]));
            break;
            }



        /* check the UEVENT_TAG_DEVTYPE */
        data = (char *)ueventTags[UEVENT_TAG_DEVTYPE];
        if(!data)
            {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVTYPE = %s \n",data));
            break;
            }



        /* the device type should be disk/partition */
        for(i = (sizeof(uevent_devtype_tagvalues) / sizeof(uevent_devtype_tagvalues[0])) -1 ; i >= 0; i--)
        {
            if(!strcmp(data,uevent_devtype_tagvalues[i].tag))
            {
                break;
            }
        }

        /* copy the device name */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH-1);
        strncat(hpEventData->deviceName,(char *)ueventTags[UEVENT_TAG_DEVNAME],(NDS_MAX_DEV_LENGTH-1));
        hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';

        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

        /*Device name is constructed, now create device nodes*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

        switch(uevent_devtype_tagvalues[i].id)
        {
            case DEVTYPE_DISK:

#if defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) && !defined(HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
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
                #endif /*NETLINK_MESSAGE_3G_USB_MODEM_FIX*/
                HOTPLUGH_INFO(("SUBSYSTEM_BLOCK : DEVTYPE_DISK"));
                /* copy the device path */
                strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
                hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

                if(hpEventData->action == HOTPLUG_ACTION_ADD)
                {

                    /*Check whether devpath is having real device path or not.
                            If not, construct it*/
                    if (strstr(hpEventData->devicePath, "usb"))
                    {
                        HOTPLUGH_INFO(("devicePath from uevent messege is proper."));
                    }
                    else
                    {
                        HOTPLUGH_INFO(("devicePath from uevent messege is not having complete physical path, so reconstructing this."));
                        /*Construct the devpath*/
                        snprintf(sys_path,HOTPLUG_MAX_DEVPATH_LENGTH-1,"/sys/block/%s/device",(char *)ueventTags[UEVENT_TAG_DEVNAME]);
                        sys_path[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
                        /*Get the abolute path of the device for sysfs entry*/
                        linkpath = hotplug_realpath(sys_path, NULL);
                        if(NULL != linkpath)
                        {
                            HOTPLUGH_INFO(("Absolute path of the device found.\n"
                                "sysfs path:[%s] Absolute path:[%s]", sys_path, linkpath));
                            strncpy(hpEventData->devicePath,linkpath,HOTPLUG_MAX_DEVPATH_LENGTH-1);
                            hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
                            free(linkpath);
                        }
                        else
                        {
                            HOTPLUGH_INFO(("realpath() failed, errno: %d. Unable to construct devicePath.",errno));
                        }
                    }

                }

                /*if action is add, set the event to HOTPLUG_EVENT_USB_DEVICE_BINDED,  else HOTPLUG_EVENT_USB_DEVICE_UNBINDED */
                if(hpEventData->action == HOTPLUG_ACTION_ADD){
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_BINDED;
                }
                else{
                    hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
                }

                eventStatus = HOTPLUG_HPEVENTDATA_COMPLETE;
                break;

            default:
                break;
        }

    }while(0);

    return eventStatus;
}

static int hp_process_net_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    int eventStatus;

    HOTPLUGH_ENTER();

    do
    {
        eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

        /* check for UEVENT_TAG_DEVPATH */
        if(!(ueventTags[UEVENT_TAG_DEVPATH])){
            break;
        }

        /* check for UEVENT_TAG_INTERFACE */
         if(!(ueventTags[UEVENT_TAG_INTERFACE])){
            break;
        }

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';

        /* copy the device name */
        strncpy(hpEventData->deviceName,(char *)ueventTags[UEVENT_TAG_INTERFACE],NDS_MAX_DEV_LENGTH-1);
        hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';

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

static int hp_process_serial_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    HOTPLUGH_ENTER();

    do
    {
         /* extract the device name from the device path */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];
        if(!data){
            break;
        }

         /* check for UEVENT_TAG_DEVNAME */
        if(!(ueventTags[UEVENT_TAG_DEVNAME]))
        {
            HOTPLUGH_INFO(("UEVENT_TAG_DEVNAME = %s \n",ueventTags[UEVENT_TAG_DEVNAME]));
            break;
        }

        /* copy the device name */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH-1);
        hotplug_strncat(hpEventData->deviceName,(char *)ueventTags[UEVENT_TAG_DEVNAME],NDS_MAX_DEV_LENGTH-1);
        hpEventData->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
        HOTPLUGH_INFO(("Device Name = [%s]",hpEventData->deviceName));

        /*Device name is constructed, now create device nodes*/
        hotplug_update_device_nodes(ueventTags, hpEventData);

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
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

static int hp_process_bluetooth_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    HOTPLUGH_ENTER();

    do
    {
         /* extract the device name from the device path */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        /*store the deviceName */
        strncpy(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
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

static int hp_process_cam_subsystem(long *ueventTags, HotPlugEventData *hpEventData)
{
    char *data;
    int eventStatus = HOTPLUG_HPEVENTDATA_IGNORE;

    HOTPLUGH_ENTER();

    do
    {
         /* extract the device name from the device path */
        data = (char *)ueventTags[UEVENT_TAG_DEVPATH];

        if(!data){
            break;
        }

        data = hotplug_get_last_string(data,"/");

        if(!data){
            break;
        }

        /*store the deviceName */
        strncpy(hpEventData->deviceName,"/dev/",NDS_MAX_DEV_LENGTH);
        strncat(hpEventData->deviceName,data,NDS_MAX_DEV_LENGTH);

        /* copy the devicePath */
        strncpy(hpEventData->devicePath,(char *)ueventTags[UEVENT_TAG_DEVPATH],HOTPLUG_MAX_DEVPATH_LENGTH-1);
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

#else
/*
*    If the macro HOTPLUG_SUBSYSTEM_HANDLER_V1 is not defined, set the hpSubsystemHandler_v1 handler functions
*    to NULL
*/
hotplug_subsystem_handler hpSubsystemHandler_v1[] = {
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
    NULL,       /* SUBSYSTEM_BLUETOOTH */
    NULL        /* SUBSYSTEM_CAM */

};
#endif /* HOTPLUG_SUBSYSTEM_HANDLER_V1 */

