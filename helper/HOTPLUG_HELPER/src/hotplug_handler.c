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



#ifdef HOTPLUG_SUPPORTED
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/types.h>
#if __GLIBC_PREREQ(2, 25)
#include <sys/sysmacros.h>
#endif
#include <sys/fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/netlink.h>
 #include <sys/utsname.h>
#ifdef HOTPLUG_HELPER_DEBUG
#include <assert.h>
#endif
#endif


#include "hotplug_handler.h"
#include "hotplug_config.h"
#define CLASS_PATH "class"
#define DEVICE_FILE "device"
#define SYSFS_MOUNT_PATH "/sys"

#ifdef PATH_MAX
#define HOTPLUG_ABSOLUTE_PATH_SIZE PATH_MAX
#else
#define HOTPLUG_ABSOLUTE_PATH_SIZE 1024
/*We don't think size of returned symlink will be more than 1024 characters in real use case.*/
#endif
#define LINE_LENGTH 128
#define USB_DEVICES_DIR "/sys/bus/usb/devices"
#define DEVNUM_FILE  "devnum"
#define IFACE_CLASS_FILE  "bInterfaceClass"
#define IFACE_NUM_FILE  "bInterfaceNumber"


extern pthread_mutex_t  XhotPlug_mutex;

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
    {.id = UEVENT_TAG_PHYSDEVDRIVER,.tag = "PHYSDEVDRIVER="},
    {.id = UEVENT_TAG_DEVNAME,      .tag = "DEVNAME="}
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
    {.id = SUBSYSTEM_USB_DTT,  .tag = "usb-dtt"},
    {.id = SUBSYSTEM_SOUND,    .tag = "sound"},
    {.id = SUBSYSTEM_V4L,      .tag = "video4linux"},
    {.id = SUBSYSTEM_TTY,      .tag = "tty"},
    {.id = SUBSYSTEM_INPUT,    .tag = "input"},
    {.id = SUBSYSTEM_BLUETOOTH,  .tag = "bluetooth"},
    {.id = SUBSYSTEM_CAM,      .tag = "usbmisc"}
};


/**
*   @brief stores the address of the tag values
*/
static long uevent_tags[UEVENT_TAG_MAX];


/**
*   @brief Link list head object to store the device list
*/
HotPlugDevice *hpDeviceList = NULL;


static hotplug_subsystem_handler *hpSubsystemHandler = NULL;

extern hotplug_subsystem_handler hpSubsystemHandler_v0[];
extern hotplug_subsystem_handler hpSubsystemHandler_v1[];

hotplug_subsystem_handler* hp_subsystem_handlers[] = {
    hpSubsystemHandler_v0,
    hpSubsystemHandler_v1
};

/**
 * @brief List of Possible Mass Storge devices connected to Box.
 */
static char * mass_storage_device_list[] = {
   "sda", "sdb", "sdc", "sdd", "sde", "sdf", "sdg", "sdh",
   NULL
};
/*### FIX FOR SKIPPING USB PLUGGED/UNPLUGGED EVENT*/
#ifdef  SKIP_USB_EVENT
static VendorIDList[] ={WIFI_RCU_VENDOR_ID};
static ProductIDList[] ={WIFI_RCU_PRODUCT_ID};
#endif
/*### */
/*static functions*/

static void hotplug_do_nothing(void *data,void *event);
static void hotplug_unbind(void *data,void *event);
static void hotplug_fire_event(void *data,void *event);
static void hotplug_remove_device(void *data,void *event);
static void hotplug_unbind_and_fire_event(void *data,void *event);

static int hotplug_process_uevent_msg(long *ueventTags, HotPlugEventData *hpEventData);
static void hotplug_remove_hp_device(const HotPlugDevice *hpDevice);

static void hotplug_fire_unbind_event(void *data,void *event);
static void hotplug_fire_bind_event(void *data,void *event);
static void hotplug_fire_unbind_remove_device(void *data,void *event);
static void* hotplug_updateHotPlugDevice(HotPlugEventData *hpEventData,enum hpEventData_status eventStatus);
static void hotplug_unexpected_scenario(void *data,void *event);
HotPlugDevice *hotplug_get_hp_device_by_name(const HotPlugEventData *hpEventData);
static int hotplug_update_coldplug_device_node(const char *devicenode,const char *devfile);

/**
*   @brief Two dimensional array of function pointers representing the state machine actions to be carried out
*   for each of the device plugged in depending on its present state, triggered by the event - generated on receving of the kernel uvent message
*/

static void (*hotplug_dev_state_table[HOTPLUG_MAX_STATES][HOTPLUG_MAX_EVENTS])(void *data,void *event) = {
    {hotplug_do_nothing,          hotplug_unbind_and_fire_event, hotplug_unbind,          hotplug_do_nothing,        hotplug_remove_device}, /*HOTPLUG_STATE_NEED_TO_UNBIND*/
    {hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_unbind,          hotplug_fire_event,        hotplug_remove_device}, /*HOTPLUG_STATE_NEED_TO_FIRE */
    {hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_fire_bind_event, hotplug_do_nothing,        hotplug_remove_device},   /*HOTPLUG_STATE_FIRED */
    {hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_do_nothing,      hotplug_fire_unbind_event, hotplug_fire_unbind_remove_device},   /*HOTPLUG_STATE_CLIENT_BINDED */
    {hotplug_unexpected_scenario, hotplug_unexpected_scenario,   hotplug_fire_bind_event, hotplug_do_nothing,        hotplug_fire_unbind_remove_device}   /*HOTPLUG_STATE_CLIENT_UNBINDED */
};

/*****************************************************************************/
/*** COLDPLUG  INTERFACES *******************************************************/
/*****************************************************************************/

/*
This function returns the file content of the input file
*/
int hotplug_get_file_content(const char *file, char *buf, int len)
{
    int fd;

    fd = open(file, O_RDONLY);
    if(fd<0)
    {
        HOTPLUGH_INFO(("open(%s) failed, errno = [%d]. ",file, errno));
        return -1;
    }

    if( read(fd,buf,len) < 0)
    {
        HOTPLUGH_INFO(("read(%s) failed, errno = [%d]. ",file, errno));
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

/**
 **********************************************************************
 *
 * @brief Return supported device type for the input subsystem
 *
 * @param[in] subsytem name
 *
 * @return device type/-1 for unsupported subsystem
 *
 **********************************************************************
 */
int hotplug_get_device_type_from_subsystem(int subSystem)
{
    int deviceType = 0;

    /*Setting the device specific type*/
    switch(subSystem)
    {
        case SUBSYSTEM_BLOCK:
            /*the device attached is a storage device */
            deviceType = XHOTPLUG_DEVICE_TYPE_STORAGE;
            break;

        case SUBSYSTEM_NET:
            /*the device attached is a network device */
            deviceType = XHOTPLUG_DEVICE_TYPE_NETWORK;
            break;

        case SUBSYSTEM_HID:
            break;          /*Don't set any thing, We don't support this device type*/

        case SUBSYSTEM_INPUT:
            /*the device attached is a input device */
            deviceType = XHOTPLUG_DEVICE_TYPE_HID;
            break;

        case SUBSYSTEM_SERIAL:
        case SUBSYSTEM_TTY:
            /* the device attached is a usb-serial device */
            deviceType = XHOTPLUG_DEVICE_TYPE_SERIAL;
            break;

        case SUBSYSTEM_USB_DTT:
            /* the device attached is a usb-dtt device */
            deviceType = XHOTPLUG_DEVICE_TYPE_TUNER;
            break;

        case SUBSYSTEM_SOUND:
            /* the device attached is a audio device */
            deviceType = XHOTPLUG_DEVICE_TYPE_SOUND;
            break;

        case SUBSYSTEM_V4L:
            /* the device attached is a video device */
            deviceType = XHOTPLUG_DEVICE_TYPE_VIDEO;
            break;

        case SUBSYSTEM_BLUETOOTH:
            /* the device attached is a bluetooth device */
            deviceType = XHOTPLUG_DEVICE_TYPE_BLUETOOTH;
            break;

        case SUBSYSTEM_CAM:
#ifdef FEATURE_USB_CAM
            /* the device attached is a CAM device */
            deviceType = XHOTPLUG_DEVICE_TYPE_CAM;
#endif /*#ifdef FEATURE_USB_CAM*/
            break;

        default:
            /*ignore this state machine event and subsystem for this device as it is not relevant for the state it is in */
            HOTPLUGH_INFO(("Invalid subsytem: %d",subSystem));
            break;
    }

    return deviceType;
}

/**
 **********************************************************************
 *
 * @brief This function will create/delete the device nodes for the input coldplug device
 *
 * This function will read devfile present in sys path and constrcut major and minor numbers
 * Check the device node with same dvname, major and minor num already exist.
 * If above is true, then doen't create the device node, otherwise create it.
 *
 * @param[in] devicenode name
 * @param[in] devfile which has major and minor number
 *
 * @return -1/0 on fail/success
 *
 **********************************************************************
 */

static int hotplug_update_coldplug_device_node(const char *devicenode,const char *devfile)
{
    char line[LINE_LENGTH] = {0};
    int ret;
    char *p;
    int major_num,minor_num,maj_temp,min_temp;
    struct stat buf;
    int createNode = 1;
    unsigned int file_type;

    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("device node: (%s) dev file: (%s).",devicenode,devfile));

    if(stat (devfile, &buf) != 0) /*dev file doesn't exist*/
    {
        HOTPLUGH_INFO(("dev file (%s) doesn't exist.",devfile));
        return -1;
    }

    ret = hotplug_get_file_content(devfile, line, LINE_LENGTH); /*read "dev" file*/
    if(ret<0)
    {
        HOTPLUGH_INFO(("Get dev file content failed."));
        return -1;
    }
    line[LINE_LENGTH-1]='\0';
    /*Content of devfile will be in the form major:minor. Example, For /dev/sda it is  8:0
    We have to parse this to get major and minor*/
    p = strchr( line,  ':');
    if(p == NULL)
    {
        HOTPLUGH_INFO(("dev file corrupted. Content is (%s) .",line));
        return -1;
    }
    *p = '\0';
    p++;

    major_num = atoi(line);
    minor_num = atoi(p);

    /*Don't create the node if the node already exists with same major and minor numbers*/
    memset(&buf,0,sizeof( struct stat));
    if(stat(devicenode, &buf) == 0)
    {
        HOTPLUGH_INFO(("Device node(%s) already exists with major:%d and minor:%d.", \
                        devicenode, major(buf.st_rdev), minor(buf.st_rdev)));
        maj_temp = major(buf.st_rdev);
        min_temp = minor(buf.st_rdev);
        if((major_num == maj_temp) && (minor_num == min_temp))
        {
            createNode = 0;
        }
        else
        {
            HOTPLUGH_INFO(("Major and minor not matching, so removing the device node to recreate it."));
            unlink(devicenode);
        }

    }
    else
    {
        HOTPLUGH_INFO(("Device node(%s) doesn't exist, So creating it.",devicenode));
    }

    /*Create a block/char device node*/
    if(strstr(devfile,"/block/")){
        file_type = S_IFBLK;
    }
    else{
        file_type = S_IFCHR;
    }

    if(createNode && (mknod(devicenode, file_type|0660U, makedev(major_num,minor_num))<0))
    {
        HOTPLUGH_INFO(("mknod(%s)with major:%d minor:%d failed, errno:%d", \
                        devicenode,major_num,minor_num,errno));
    }
    return 0;
}

/**
 **********************************************************************
 *
 * @brief If the device represented by "sysfs_path" is present in the system,
 * depending on the value of "enumerate_non_usb",
 * if the device is not present in the global device list, this function will add to it.
 * If the devcie is already present in the global list, thes function will returns its pointer.
 *
 * If the device refered by "sysfs_path" is not present in the system, this function
 * will return NULL
 *
 * @param[in] sysfs path to device
 * @param[in] enumerate_non_usb, flag which tells whether to enuerate a non-usb devcie or not.
 *           if enumerate_non_usb = 1, non-usb device will be added
 *            if enumerate_non_usb = 0, non-usb device will be ignored
 *
 *
 * @return hpdevice if device present in the system/NULL otherwise
 *
 **********************************************************************
 */
 static HotPlugDevice *hotplug_add_coldplug_device(const char *sysfs_path, int enumerate_non_usb)
 {
    HotPlugDevice *hpDevice = NULL;
    char     *linkpath = NULL;
    char *substring = NULL;
    HotPlugEventData *hpEventData = NULL;

    do{
        /*Get the abolute path of the device for sysfs entry*/
        linkpath = hotplug_realpath(sysfs_path, NULL);
        if(NULL == linkpath)
        {
            HOTPLUGH_INFO(("realpath(%s) failed, errno:%d",sysfs_path,errno));
            break;
        }

        /*By default we are interested only in USB devcies,
        but if the client of this function is interested in non-usb devices(like ESATA)
        then enumerate them also, otherwise ignore non-usb devices.*/
        substring = strstr(linkpath, "/usb");
        if (!substring && !enumerate_non_usb)
        {
            break;
        }

        HOTPLUGH_INFO(("adding device [%s] : device path [%s] to the list",sysfs_path,linkpath));

        /*Using existing API
        Existing API work with only HotPlugEventData structure. So construct it with the info we have*/
        hpEventData = malloc(sizeof(HotPlugEventData));
        if(NULL == hpEventData)
        {
            HOTPLUGH_INFO(("malloc(%d) failed, errno:%d",sizeof(HotPlugEventData),errno));
            break;
        }
        memset(hpEventData, 0, sizeof(HotPlugEventData));

        /*Strip "/sys" from devpath, as devpath returned by all drivers wont have this*/
        substring = linkpath + strlen(SYSFS_MOUNT_PATH);
        strncpy(hpEventData->devicePath,substring,HOTPLUG_MAX_DEVPATH_LENGTH-1); /*Copy devpath*/
        hpEventData->devicePath[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
        hpDevice = hotplug_get_hp_device(hpEventData);
        if(!hpDevice)
        {
            hpDevice = hotplug_add_hp_device(hpEventData);
            if(NULL == hpDevice)
            {
                HOTPLUGH_INFO(("hotplug_add_hp_device failed"));
                break;
            }
        }

    }while(0);

    if(linkpath) {free(linkpath);}
    if(hpEventData) {free(hpEventData);}

    return hpDevice;

}

/**
 **********************************************************************
 *
 * @brief This function will add and update all  hotpluggable devices supported by hotplug
 * helper  to global device list,  which are already connected to the box  before hotplug
 * helper is initialised,
 * This is done in 3 steps(or sections)
 * section 1 - add usb devcies present in the path "/sys/bus/usb/devices/"
 * section 2 - add/update storage devices present in "/sys/block/"
 * section 3 - add/update usb devices present in "subsystems" supported by hotplug helper
 *                  i.e go through devices presnt in "sys/class/<subsystem>" and update them
 *                  ex, update usb network and serial devices present in "/sys/class/net/" and "/sys/class/tty/"
 *
 * It also creates device nodes for the devices if not already present
 *
 * @param[in] void
 * @param[out] void
 *
 * @return void
 *
 **********************************************************************
 */
void hotplug_create_coldplug_device_list(void)
{
    int         iter=0;
    HotPlugDevice *hpDevice = NULL;
    char     sysfs_path[HOTPLUG_MAX_DEVPATH_LENGTH]={0};
    int  ret;
    char     pathname[HOTPLUG_MAX_DEVPATH_LENGTH]={0};
    char     class_subsys_path[HOTPLUG_MAX_DEVPATH_LENGTH]={0};
    DIR *d = NULL, *devDir = NULL;
    struct dirent * de;
    struct stat stats;
    char *dir_name = USB_DEVICES_DIR, *p = NULL;
    int ifaceClass=0;
    char line[LINE_LENGTH] = {0};
    int enumerate_non_usb = 0;
    int class_subsystem;
#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
    char    *data, configIfaceName[NDS_MAX_DEV_LENGTH];
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

    HOTPLUGH_ENTER();

    /* Section 1 - Create device list for all usb devices */
    d = opendir(dir_name);
    if (!d)
    {
        HOTPLUGH_INFO(("opendir(%s) failed. errno = %d\n",dir_name,errno));
    }
    else
    {
        while((de = readdir(d)))
        {
            if((0 == strcmp(de->d_name,".")) || (0 == strcmp(de->d_name,".."))){
                continue;
            }

            /* Ignore devices, we are only interested in interfaces.
            How to distinquish between devices and interfaces?  only devcies  have devnum file */
            memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH-1, "%s/%s/%s", dir_name,de->d_name,DEVNUM_FILE); /*read "devnum" file*/
            sysfs_path[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
            if(stat (sysfs_path, &stats) == 0){
                continue;
            }

            /*Ignore hub interfaces*/
            memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH, "%s/%s/%s", dir_name,de->d_name,IFACE_CLASS_FILE);

            ret = hotplug_get_file_content(sysfs_path, line, LINE_LENGTH); /*read "bInterfaceClass" file*/
            if(ret<0)
            {
                HOTPLUGH_INFO(("Get Interface class failed."));
                continue;
            }
            ifaceClass = atoi(line);

            if(ifaceClass == 9){
                continue;
            }

            /*Add the usb interface to the list*/
            memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH-1, "%s/%s", dir_name,de->d_name);
            sysfs_path[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
            HOTPLUGH_INFO(("device path(%s) ",sysfs_path));

#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
            /* remove the interface info from the device path */
            data = hotplug_get_last_string(sysfs_path,"/");

            /* Store USB device config & interface name details */
            data = hotplug_get_last_string(data,":");
            memset(configIfaceName,0,NDS_MAX_DEV_LENGTH);
            strncpy(configIfaceName,data, NDS_MAX_DEV_LENGTH);
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

            enumerate_non_usb = 0; /*Don't add non-usb*/

            hpDevice = hotplug_add_coldplug_device(sysfs_path,enumerate_non_usb);
            if(!hpDevice)
            {
                HOTPLUGH_INFO(("hotplug_add_coldplug_device failed."));
                continue;
            }
            hpDevice->deviceState = HOTPLUG_STATE_CLIENT_UNBINDED;
            hpDevice->deviceType = XHOTPLUG_DEVICE_TYPE_USB;

            /*update usb device name*/
            memset(pathname, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
            strcpy(pathname,de->d_name);
            p = pathname;
            while((*p != ':') && (*p != '\0'))
            {
                p++;
            }
            if(*p == ':')
            {
                *p = '\0';
            }
            memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH-1, "%s/%s/%s", dir_name,pathname,DEVNUM_FILE);
            sysfs_path[HOTPLUG_MAX_DEVPATH_LENGTH-1]='\0';
            ret = hotplug_get_file_content(sysfs_path, line, LINE_LENGTH);
            if(ret == 0)
            {
                /*Append bus number and device number*/
                sprintf(hpDevice->usbDeviceName,"%03d" "/" "%03d",atoi(de->d_name),atoi(line));
                HOTPLUGH_INFO(("usbDeviceName: [%s] ",hpDevice->usbDeviceName));
#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
                /* Store USB interface number */
                data = hotplug_get_last_string(configIfaceName,".");
                hpDevice->interfaceNo = atoi(data);

                if(hotplug_construct_USBConfigNumIfaceNumString(configIfaceName, sizeof(configIfaceName))>= 0)
                {
                    /* Append ConfigNum and InterfaceNum along with deviceName in order to support multiple interface */
                    strncat(hpDevice->usbDeviceName,configIfaceName,NDS_MAX_DEV_LENGTH);
                    HOTPLUGH_INFO(("Contructed usbDeviceName[%s] IfaceNum[%d]",
                                    hpDevice->usbDeviceName,hpDevice->interfaceNo));
                }
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */
            }
            /*update interface number*/
            memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH, "%s/%s/%s", dir_name,de->d_name,IFACE_NUM_FILE);

            ret = hotplug_get_file_content(sysfs_path, line, LINE_LENGTH); /*read "bInterfaceNumber" file*/
            if(ret<0)
            {
                HOTPLUGH_INFO(("Get Interface Number failed."));
                continue;
            }
            hpDevice->interfaceNo = atoi(line);

        }
        closedir(d);
        d = NULL;
    }

    /*Section 2 - Add/Update mass storage device info
    Also create device nodes for devices and partitions.*/
    while(mass_storage_device_list[iter] != NULL)
    {
        memset(sysfs_path,0,HOTPLUG_MAX_DEVPATH_LENGTH);
        memset(pathname,0,HOTPLUG_MAX_DEVPATH_LENGTH);
        snprintf(pathname,HOTPLUG_MAX_DEVPATH_LENGTH,"/dev/%s",mass_storage_device_list[iter]);
        snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH,"/sys/block/%s/device",mass_storage_device_list[iter]);

        if(stat (sysfs_path, &stats) == 0)
        {
            HOTPLUGH_INFO(("sysfs entry for  [%s] is available",mass_storage_device_list[iter]));

            enumerate_non_usb = 1; /*add non-usb, it will be esata*/

            /*Add usb mass storage device to the list*/
            hpDevice = hotplug_add_coldplug_device(sysfs_path,enumerate_non_usb);
            if(hpDevice)
            {
                strncpy(hpDevice->deviceName,pathname,NDS_MAX_DEV_LENGTH-1);
                hpDevice->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                hpDevice->deviceState = HOTPLUG_STATE_CLIENT_BINDED;
                hpDevice->deviceType = XHOTPLUG_DEVICE_TYPE_STORAGE;
            }
            else
            {
                    HOTPLUGH_INFO(("hotplug_add_coldplug_device failed."));
            }
            /*update the device node*/
            memset(sysfs_path,0,HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH,"/sys/block/%s/dev",mass_storage_device_list[iter]);

            hotplug_update_coldplug_device_node(pathname,sysfs_path);

            /*update device nodes for partitions
            for each partition one directory with partition name will be found in device directory
            for ex, /sys/block/sda/sda1*/
            memset(sysfs_path,0,HOTPLUG_MAX_DEVPATH_LENGTH);
            snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH,"/sys/block/%s",mass_storage_device_list[iter]); /*read each entry in device dir ex, /sys/block/sda*/
            d = opendir(sysfs_path);
            if (!d)
            {
                HOTPLUGH_INFO(("opendir(%s) failed. errno = %d\n",sysfs_path,errno));
            }
            else
            {
                while((de = readdir(d)))    /*Check all partitions*/
                {
                    if((0 == strcmp(de->d_name,".")) || (0 == strcmp(de->d_name,".."))){
                        continue;
                    }
                    if(NULL == strstr(de->d_name,mass_storage_device_list[iter])){ /*partition name = device name + number, ex strstr(sda1,sda)*/
                        continue;
                    }
                    memset(pathname,0,HOTPLUG_MAX_DEVPATH_LENGTH);
                    snprintf(pathname,HOTPLUG_MAX_DEVPATH_LENGTH,"/dev/%s",de->d_name);     /*partition's device node name*/
                    memset(sysfs_path,0,HOTPLUG_MAX_DEVPATH_LENGTH);
                    snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH,"/sys/block/%s/%s/dev",mass_storage_device_list[iter],de->d_name); /*dev file in partiion dir*/

                    hotplug_update_coldplug_device_node(pathname,sysfs_path); /*update partition node*/
                }
                closedir(d);
                d = NULL;
            }
        }
        else
        {
           HOTPLUGH_INFO(("Could not open the device (%s). Possibly the device is not present (errno = %d).", \
           sysfs_path, errno));
        }
        iter++;
    }

    /*Section 3 -  Create device list for subsystems supported by hotplug helper,
    also create device nodes for valid devices in these subsystems */
    memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
    snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH, "%s/%s", SYSFS_MOUNT_PATH,CLASS_PATH ); /* /sys/class */
    d = opendir(sysfs_path);
    if (!d)
    {
        HOTPLUGH_INFO(("opendir(%s) failed. errno = %d\n",sysfs_path,errno));
    }
    else
    {
        while((de = readdir(d)))    /*check all subsystems*/
        {
            if((0 == strcmp(de->d_name,".")) || (0 == strcmp(de->d_name,".."))){
                continue;
            }

            /* Filter supported subsytems */
            for(iter = 0; iter < (sizeof(uevent_subsystem_tagvalues) / sizeof(uevent_subsystem_tagvalues[0])); iter++)
            {
                if(0 == strcmp(de->d_name,uevent_subsystem_tagvalues[iter].tag))
                {
                    memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
                    snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH, "%s/class/%s", SYSFS_MOUNT_PATH,de->d_name);
                    class_subsystem = uevent_subsystem_tagvalues[iter].id;
                    HOTPLUGH_INFO(("class_subsystem = %d\n",class_subsystem));
                    break;
                }
            }

            /* Ignore subsystem not supported by hotplug helper */
            if(iter == (sizeof(uevent_subsystem_tagvalues) / sizeof(uevent_subsystem_tagvalues[0]))){
                continue;
            }

            /* Check all the devices present in the subsystem */
            memset(class_subsys_path,0,HOTPLUG_MAX_DEVPATH_LENGTH);
            strncpy(class_subsys_path, sysfs_path, HOTPLUG_MAX_DEVPATH_LENGTH);
            devDir = opendir(sysfs_path); /*ex, /sys/class/tty */
            if (!devDir)
            {
                HOTPLUGH_INFO(("opendir(%s) failed. errno = %d",sysfs_path,errno));
            }
            while((de = readdir(devDir)))
            {

                /*ex, /sys/class/tty/ttyUSB0 */
                if((0 == strcmp(de->d_name,".")) || (0 == strcmp(de->d_name,".."))){
                    continue;
                }

                /* Construct path to "device" file  i.e
                /sys/class/<subsystem>/<devcieName>/devcie,
                ex, /sys/class/tty/ttyUSB0/devcie */
                memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
                snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH, "%s/%s/%s", class_subsys_path,de->d_name,DEVICE_FILE ); /*de->d_name is device name, i.e ttyS0*/

                /*If the "devcie" file doesn't exist, skip to next device*/
                if(stat (sysfs_path, &stats) != 0){
                    continue;
                }

                enumerate_non_usb = 0; /*Don't enumerate non-usb devices*/

                /*Add or update the usb device in the device list*/
                hpDevice = hotplug_add_coldplug_device(sysfs_path,enumerate_non_usb);
                if(hpDevice)
                {
                    if(class_subsystem == XHOTPLUG_DEVICE_TYPE_NETWORK ||class_subsystem == XHOTPLUG_DEVICE_TYPE_BLUETOOTH || class_subsystem == XHOTPLUG_DEVICE_TYPE_CAM)
                    {
                        /*device name for network device wont have "/dev" prefix. Ex, device name will be "eth1"*/
                        strncpy(hpDevice->deviceName, de->d_name, NDS_MAX_DEV_LENGTH-1);
                        hpDevice->deviceName[NDS_MAX_DEV_LENGTH-1]='\0';
                    }
                    else
                    {
                        /*Add "/dev" prefix.  Ex, device name will be "/dev/ttyUSB0"*/
                        snprintf(hpDevice->deviceName,NDS_MAX_DEV_LENGTH,"/dev/%s",de->d_name);

                        /* Construct path to "dev" file i.e
                        /sys/class/<subsystem>/<devcieName>/dev,
                        ex, /sys/class/tty/ttyUSB0/dev */
                        memset(sysfs_path, 0, HOTPLUG_MAX_DEVPATH_LENGTH);
                        snprintf(sysfs_path,HOTPLUG_MAX_DEVPATH_LENGTH, "%s/%s/dev", class_subsys_path,de->d_name); /*de->d_name is device name, i.e ttyS0*/

                        hotplug_update_coldplug_device_node(hpDevice->deviceName,sysfs_path);
                    }
                    HOTPLUGH_INFO(("Added device name(%s) ",hpDevice->deviceName));
                    hpDevice->deviceState = HOTPLUG_STATE_CLIENT_BINDED;
                    hpDevice->deviceType = class_subsystem;
                }
            }
            closedir(devDir);
            devDir = NULL;
        }
        closedir(d);
        d = NULL;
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
            HOTPLUGH_INFO(("unbinding %s : interfaceNo = [%d]",hpDevice->usbDeviceName,hpDevice->interfaceNo));
            usb_unbind_driver(hpDevice->usbDeviceName,hpDevice->interfaceNo);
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

    /* dispatch the event to the event queue */

    if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
        != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
    {
        HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));
        hotplug_dispatchMsg(&eventInternal);
    }
    else
    {
        HOTPLUGH_INFO(("%s with device path [%s] is a special device, suppressing the device",hpDevice->usbDeviceName,hpDevice->devicePath));
    }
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

    if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
        != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
    {
        HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));
        /* dispatch the event to the event queue */
        hotplug_dispatchMsg(&eventInternal);
    }
    else
    {
        HOTPLUGH_INFO(("%s with device path [%s] is a special device, suppressing the device : flags  [%d]",hpDevice->usbDeviceName,hpDevice->devicePath,hpDevice->specialDeviceFlags));
    }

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
    if(hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_CAM)
    {
        eventInternal.device_type = hpDevice->deviceType;
    }
    else
    {
        eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
    }
    strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);

    if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
        != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
    {
        HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));
        /* dispatch the event to the event queue */
        hotplug_dispatchMsg(&eventInternal);
    }
    else
    {
        HOTPLUGH_INFO(("%s with device path [%s] is a special device, suppressing the device : specialFlags = [%d]",hpDevice->usbDeviceName,hpDevice->devicePath,hpDevice->specialDeviceFlags));
    }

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


        if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
            != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
        {
            HOTPLUGH_INFO(("calling hotplug_dispatchMsg for device_type = %d",eventInternal.device_type));
            /* dispatch the event to the event queue */
            hotplug_dispatchMsg(&eventInternal);
        }
    }

    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_UNPLUGGED;
    if(hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_CAM)
    {
        eventInternal.device_type = hpDevice->deviceType;
    }
    else
    {
        eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
    }
    strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);



    if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
        != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
    {
        HOTPLUGH_INFO(("calling hotplug_dispatchMsg for device_type XHOTPLUG_DEVICE_TYPE_USB"));
        /* dispatch the event to the event queue */
#ifdef SKIP_USB_EVENT
/*### FIX FOR SKIPPING USB PLUGGED AND UNPLUGGED EVENT */
    if(hpDevice->deviceState == HOTPLUG_STATE_CLIENT_UNBINDED && hpDevice->hidSkip == HOTPLUG_SKIP_USB_EVENT)
    {
        /*Skiping Dispatch part*/
        HOTPLUGH_INFO(("we are not dispatching the unplugged message \n"));
    }
    else
/*### */
#endif
    {
        hotplug_dispatchMsg(&eventInternal);
    }
    }
    else
    {
        HOTPLUGH_INFO(("%s with device path [%s] is a special device, suppressing the device",hpDevice->usbDeviceName,hpDevice->devicePath));
    }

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
        if(hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_CAM)
        {
            eventInternal.device_type = hpDevice->deviceType;
        }
        else
        {
            eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
        }
        strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);

        if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
            != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
        {
            HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));
            /* dispatch the event to the event queue */
            hotplug_dispatchMsg(&eventInternal);
        }
        else
        {
            HOTPLUGH_INFO(("%s with device path [%s] is a special device, suppressing the device",hpDevice->usbDeviceName,hpDevice->devicePath));
        }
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
    HOTPLUGH_INFO(("unbinding %s : interface No = [%d]",hpDevice->usbDeviceName,hpDevice->interfaceNo));
    usb_unbind_driver(hpDevice->usbDeviceName,hpDevice->interfaceNo);

    /*now fire the event XHOTPLUG_EVENT_DEVICE_PLUGGED to the client  */

    memset(&eventInternal,0,sizeof(HotPlugEvent_internal));
    eventInternal.event = XHOTPLUG_EVENT_DEVICE_PLUGGED;
    if(hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_CAM)
    {
        eventInternal.device_type = hpDevice->deviceType;
    }
    else
    {
        eventInternal.device_type = XHOTPLUG_DEVICE_TYPE_USB;
    }
    strncpy(eventInternal.device_name,hpDevice->usbDeviceName,NDS_MAX_DEV_LENGTH);

    if(((hpDevice->specialDeviceFlags & (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE))
        != (HP_SPECIAL_FLAGS_SPECIAL_DEVICE | HP_SPECIAL_FLAGS_SUPPRESS_DEVICE)))
    {
        HOTPLUGH_INFO(("calling hotplug_dispatchMsg"));
        /* dispatch the event to the event queue */
        hotplug_dispatchMsg(&eventInternal);
    }
    else
    {
        HOTPLUGH_INFO(("%s with device path [%s] is a special device, suppressing the device",hpDevice->usbDeviceName,hpDevice->devicePath));
    }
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
*   @brief Initialises the hotplug handler
*
*/
int hotplug_handler_init(void)
{
    struct utsname unameData;
    char *ptr;
    int version;
    int res;
    int hp_subsys_version = 0;

    HOTPLUGH_ENTER();

    /*
        for now initialise the hpSubsystemHandlers by calling hp_2_6_18_get_subsystem_handlers.
        When we support for higher kernels, we can call the appropriate functions
    */

    do
    {
        memset(&unameData,0,sizeof(unameData));
        res = uname(&unameData);

        E_CND_BREAK((res == -1));

        res = -1;
        /* check if its a 2.6 kernel or not */

        HOTPLUGH_INFO(("Kernel release is [%s]",unameData.release));
        if(!strncmp(unameData.release,"2.6",3))
        {
            /* its a 2.6 kernel. Get the version number */
            ptr = hotplug_get_string_with_pos(unameData.release,".",2);
            version = atoi(ptr);

            if(version <= 24)
            {
                /* its a 2.6.18 or lesser kernel */
                HOTPLUGH_INFO(("Its a 2.6.24 or lesser kernel, calling hp_2_6_18_get_subsystem_handlers"));
                hp_subsys_version = 0;

            }
            else
            {
                hp_subsys_version = 1;
                /* its a 2.6.24 above kernel. TODO when we support 2.6.32 and above kernels */
                HOTPLUGH_INFO(("Its above 2.6.24 kernel,  calling hpSubsystemHandler_v1"));
            }

            hpSubsystemHandler =  hp_subsystem_handlers[hp_subsys_version];
            HOTPLUGH_INFO(("hpSubsystemHandler = [%p]",hpSubsystemHandler));
        }
        /* check if it is 3+ or 4+ or 5+ or 6+ kernel */
        else if((!strncmp(unameData.release,"3.",2)) || (!strncmp(unameData.release,"4.",2)) ||
            (!strncmp(unameData.release,"5.",2)) || (!strncmp(unameData.release,"6.",2)))
        {
            /* its a 3.+ kernel. Lets tuse the subsystem version 1 for 3+ kernels */
            HOTPLUGH_INFO(("Its 3+ kernel. Using hpSubsystemHandler_v1"));
            hp_subsys_version = 1;
            hpSubsystemHandler =  hp_subsystem_handlers[hp_subsys_version];
            HOTPLUGH_INFO(("hpSubsystemHandler = [%p]",hpSubsystemHandler));

        }
        else
        {
            hpSubsystemHandler = NULL;
        }

        if(hpSubsystemHandler)
        {
            #ifndef HOTPLUG_SUBSYSTEM_HANDLER_V0
            if(hp_subsys_version == 0)
            {
               /*
                        Its handler 0 (i.e kernel 2.6.24 or less )
                        macro HOTPLUG_SUBSYSTEM_HANDLER_V0 is not defined.
                        Setting hpSubsystemHandler to NULL
               */
               HOTPLUGH_INFO(("HOTPLUG_SUBSYSTEM_HANDLER_V0 is not defined. Setting hpSubsystemHandler to NULL"));
               hpSubsystemHandler = NULL;
            }
            #endif

            #ifndef HOTPLUG_SUBSYSTEM_HANDLER_V1
            if(hp_subsys_version == 1)
            {
                /*
                        Its handler 1 (i.e 2.6.25+/3+ kernel )
                        macro HOTPLUG_SUBSYSTEM_HANDLER_V1 is not defined.
                        Setting hpSubsystemHandler to NULL
               */
               HOTPLUGH_INFO(("HOTPLUG_SUBSYSTEM_HANDLER_V1 is not defined. Setting hpSubsystemHandler to NULL"));
               hpSubsystemHandler = NULL;
            }
            #endif
        }
        res = 0;

    }while(0);

    if(!hpSubsystemHandler){
        res = -1;
    }

    HOTPLUGH_EXIT((res));

    return res;

}

/*****************************************************************************/
/*** HOTPLUG MESSEGE PARSING  INTERFACES *******************************************************/
/*****************************************************************************/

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
    int res=0;
    int state;
    enum hpEventData_status eventStatus;
    HotPlugDevice *hpDevice = NULL;
    int lock_res = 0;

    do
    {

        E_CND_BREAK((!hpSubsystemHandler));
        memset(uevent_tags,0,sizeof(uevent_tags));
        if(hpEventData != NULL)
        {
            HOTPLUGH_INFO(("subSystem: %d, event : %d, ",hpEventData->subSystem, hpEventData->event));
        }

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
          /*   HOTPLUGH_INFO(("Ignore this message as hotplug_process_uevent_msg returned HOTPLUG_HPEVENTDATA_IGNORE")); */
            break;
        }

        HOTPLUGH_INFO(("hotplug_process_uevent_msg returned eventStatus : %d",eventStatus));

        /* since global device list(i.e hpDeviceList)  is a critical section (we do not want any updates
           to hpDeviceList by other threads while accessing here)   we do lock and unlock */
        lock_res = pthread_mutex_lock( &XhotPlug_mutex );
        if(lock_res != 0)
        {
            HOTPLUGH_INFO(("locking mutex failed, errno:%d",lock_res));
            return res;
        }

        do
        {
            res = 1;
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
            HOTPLUGH_INFO(("usbDeviceName [%s]",hpDevice->usbDeviceName));
            HOTPLUGH_INFO(("deviceName [%s]",hpDevice->deviceName));
            HOTPLUGH_INFO(("devicePath [%s]",hpDevice->devicePath));
            HOTPLUGH_INFO(("interfaceNo [%u]",hpDevice->interfaceNo));
            HOTPLUGH_INFO(("deviceState [%d]",hpDevice->deviceState));
            HOTPLUGH_INFO(("deviceType [%u]",hpDevice->deviceType));
            HOTPLUGH_INFO(("xhotplugEvent [%u]",hpDevice->xhotplugEvent));
            HOTPLUGH_INFO(("waitForRemoveEvent [%d]",hpDevice->waitForRemoveEvent));
            if (hpDevice->hpSpecialDevice)
            {
                HOTPLUGH_INFO(("Special device vendorId [%s]",hpDevice->hpSpecialDevice->vendorId));
                HOTPLUGH_INFO(("Special device productId [%s]",hpDevice->hpSpecialDevice->productId));
                HOTPLUGH_INFO(("Special device deviceType [%d]",hpDevice->hpSpecialDevice->deviceType));
            }

            state = hpDevice->deviceState;
            hotplug_dev_state_table[state][hpEventData->event](hpDevice,hpEventData);

            /* if event is DEVICE_REMOVED, then continue, so as to process the remaining interfaces of the device */
            if(hpEventData->event != HOTPLUG_EVENT_USB_DEVICE_REMOVED)
            {
                res = 0;
            }
            else
            {
                HOTPLUGH_INFO(("DEVICE_REMOVED event : looping to remove the other interfaces (if any) of the device"));
            }

        }while(res);
        res = 0;
        pthread_mutex_unlock( &XhotPlug_mutex );

    }while(0);

    return res;
}

/**
*   @brief processes the uevent kernel message
*
*   We first check the subsystem. We are interested in only subsystems whose values are stored in the array uevent_subsystem_tagvalues
*
*   We ignore the message, if the subsystem is not of interest to us.
*   We presently process usb, block, net,hid and usb-serial subsystems. We call appropriate subsystem handlers to process the uvent messages.
*
*   @param[in]  ueventTags - array of tag values of the uevent message
*   @param[out] hpEventData - state machine event information will be stored in this variable
*
*   SUBSYSTEM=usb
*       For the subsystem usb we call the function hp_process_usb_subsystem.
*
*       hp_process_usb_subsystem on success, sets the state table events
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
          /*  HOTPLUGH_INFO(("Subsystem not present or we are not handling it, so igore this uevent message")); */
            break;

        }

        /*we need to determine the type of event */
        hpEventData->event = -1;

        if(hpSubsystemHandler[hpEventData->subSystem]){
            eventStatus = hpSubsystemHandler[hpEventData->subSystem](ueventTags,hpEventData);
        }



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
        if(hpEventData != NULL)
        {
            HOTPLUGH_INFO(("event is DEVICE ATTACHED... subSystem: %d",hpEventData->subSystem));
        }
        hpDevice = hotplug_get_hp_device(hpEventData);
        if(hpDevice)
        {
            HOTPLUGH_INFO((" removing stale device name:%s devicePath[%s] from the device list",hpDevice->deviceName,hpDevice->devicePath));
            hotplug_remove_hp_device(hpDevice);
            hpDevice = NULL;
        }

        hpDevice = hotplug_get_hp_device_by_name(hpEventData);
        if(hpDevice)
        {
            if(hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_SOUND)
            {
               HOTPLUGH_INFO(("Ignore other interfaces on Audio device."));
               return NULL;
            }
        }

        hpDevice = hotplug_add_hp_device(hpEventData);

        if(!hpDevice)
        {
            return NULL;
        }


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
        #if defined (PACE_Y_CABLE_HDD_SUPPORT) || defined (FEATURE_USB_CAM)
        if((hpEventData->subSystem == SUBSYSTEM_HID) || (hpEventData->subSystem == SUBSYSTEM_CAM))
       {
            /*
                since its a hid device (and no driver in the kernel), set the event to UN_BINDED,
                which will cause the USB_ATTACH  event to be fired.
            */
            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
            hpDevice->deviceState = HOTPLUG_STATE_NEED_TO_FIRE;
            HOTPLUGH_INFO(("setting the event to HOTPLUG_EVENT_USB_DEVICE_UNBINDED"));
            HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_NEED_TO_FIRE"));
        }
        #endif

        if(uevent_tags[UEVENT_TAG_PRODUCT])
        {
            HOTPLUGH_INFO(("Checking for special device in the special device list"));

#ifdef SKIP_USB_EVENT
    /*### FIX FOR SKIPPING USB PLUGGED AND UNPLUGGED EVENT */
         hpDevice->hidSkip = hp_check_for_vendor_product_id((char *)uevent_tags[UEVENT_TAG_PRODUCT]);

    /*### */
#endif

            hp_check_for_sp_dev_and_update(hpDevice,(char *)uevent_tags[UEVENT_TAG_PRODUCT]);
        }



    }
    else if(hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_REMOVED)
    {
        HOTPLUGH_INFO(("event is HOTPLUG_EVENT_USB_DEVICE_REMOVED... subSystem: %d",hpEventData->subSystem));

        hpDevice = hotplug_get_hp_device(hpEventData);

        #if defined (PACE_Y_CABLE_HDD_SUPPORT) || defined (FEATURE_USB_CAM)
        if((hpEventData->subSystem == SUBSYSTEM_HID) || (hpEventData->subSystem == SUBSYSTEM_CAM))
        {
            HOTPLUGH_INFO(("PACE_Y_CABLE_HDD_SUPPORT : hid device, checking if the entry present is in the list or not"));
            if(!hpDevice)
            {
                HOTPLUGH_INFO(("Cold plugged HID device is unplugged"));

                /* add this event data into the device list */
                hpDevice = hotplug_add_hp_device(hpEventData);

                if(!hpDevice)
                {
                    HOTPLUGH_INFO(("Returning NULL as hotplug_add_hp_device failed"));
                    return NULL;
                }

                HOTPLUGH_INFO(("Setting the state to HOTPLUG_STATE_NEED_TO_UNBIND"));

                /* set the state to HOTPLUG_STATE_FIRED */
                HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_FIRED for device : [%s]",hpDeviceList->devicePath));
                hpDevice->deviceState = HOTPLUG_STATE_FIRED;
            }
        }
        #endif

        if(hpDevice)
        {
            HOTPLUGH_INFO(("hpDevice->deviceType = %d",hpDevice->deviceType));
            if((hpEventData->subSystem == SUBSYSTEM_HUB )|| (hpDevice->deviceType == SUBSYSTEM_HUB))
            {
                HOTPLUGH_INFO(("USB Hub device, setting the state to HOTPLUG_STATE_NEED_TO_UNBIND"));
                /* if it is a hub device, set the state to HOTPLUG_STATE_NEED_TO_UNBIND, so that device is removed
                from the list without posting*/
                hpDevice->deviceState = HOTPLUG_STATE_NEED_TO_UNBIND;
            }

            if(eventStatus == HOTPLUG_HPEVENTDATA_INCOMPLETE)
            {
                strncpy(hpDevice->usbDeviceName,hpEventData->deviceName,NDS_MAX_DEV_LENGTH);  /*TODO */
                HOTPLUGH_INFO(("Copying USB device name: %s",hpDevice->usbDeviceName));
                return NULL;
            }


        }
    }
    else /*BIND or UNBIND*/
    {
        HOTPLUGH_INFO(("Bind/Unbind event"));
        HOTPLUGH_INFO(("hpEventData->event: %d",hpEventData->event));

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
            hpDevice = hotplug_add_hp_device(hpEventData);

            if(!hpDevice)
            {
                HOTPLUGH_INFO(("Returning NULL as hotplug_add_hp_device failed"));
                return NULL;
            }

            if(hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_UNBINDED)
            {
                HOTPLUGH_INFO(("Checking if it is a USB device or non USB device"));
                /* check if it is a usb device or some other hotplug device like e-sata */
                if(strstr(hpEventData->devicePath,"usb"))
                {
                    HOTPLUGH_INFO(("Its a USB device"));
                    /* cold-plugged USB device */
                    hpDevice->waitForRemoveEvent = 1;
                    HOTPLUGH_INFO(("Setting State to HOTPLUG_STATE_CLIENT_UNBINDED"));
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
                    HOTPLUGH_INFO(("Setting State to HOTPLUG_STATE_CLIENT_BINDED"));
                    hpDevice->deviceState = HOTPLUG_STATE_CLIENT_BINDED;
                }
            }
            else /*i.e if(hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_BINDED)*/
            {
                HOTPLUGH_INFO(("Setting State to HOTPLUG_STATE_FIRED"));
                hpDevice->deviceState = HOTPLUG_STATE_FIRED;
            }
        }

        /*Copying device specific name*/
        strncpy(hpDevice->deviceName,hpEventData->deviceName,NDS_MAX_DEV_LENGTH);
        HOTPLUGH_INFO(("Copying deviceName: %s for the subsystem: %d.",hpEventData->deviceName,hpEventData->subSystem));

        /*Setting the device specific type*/
        hpDevice->deviceType = hotplug_get_device_type_from_subsystem(hpEventData->subSystem);
        if(hpDevice->deviceType == 0)
        {
            HOTPLUGH_INFO(("Ignoring this subsystem(%d).\n",hpEventData->subSystem));
            HOTPLUGH_EXIT_VOID();
            return NULL;
        }

#if defined (FEATURE_USB_CAM)
        if((hpEventData->subSystem == SUBSYSTEM_CAM) && \
            (hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_BINDED) && \
            (hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_CAM) && \
            (hpDevice->deviceState == HOTPLUG_STATE_NEED_TO_UNBIND))
        {
            /* As per driver unbind is not to be called for cmd0 device. It is enough if media0 in binded.*/

            hpEventData->event = HOTPLUG_EVENT_USB_DEVICE_UNBINDED;
            HOTPLUGH_INFO(("setting the event to HOTPLUG_EVENT_USB_DEVICE_UNBINDED"));

            hpDevice->deviceState = HOTPLUG_STATE_NEED_TO_FIRE;
            HOTPLUGH_INFO(("setting the state to HOTPLUG_STATE_NEED_TO_FIRE"));
        }
#endif /* FEATURE_USB_CAM */

        if(hpDevice->specialDeviceFlags & HP_SPECIAL_FLAGS_SPECIAL_DEVICE)
        {
            hp_handle_sp_device(hpDevice);
        }
/*### FIX USB PUGGED AND UNPLUGGED EVENT */
#ifdef SKIP_USB_EVENT
    if((hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_HID || hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_NETWORK || hpDevice->deviceType == XHOTPLUG_DEVICE_TYPE_CAM) && (hpEventData->event == HOTPLUG_EVENT_USB_DEVICE_BINDED && hpDevice->hidSkip == HOTPLUG_SKIP_USB_EVENT))
    {
        HOTPLUGH_INFO(("skiping Unbinding Part and setting state to HOTPLUG_STATE_FIRED \n"));
        hpDevice->deviceState = HOTPLUG_STATE_FIRED;
    }
#endif
/*###*/

    }

    if(hpDevice != NULL)
    {
        HOTPLUGH_INFO(("Subsystem: %d, deviceType: %d hpEventData->event: %d, hpDevice->deviceState: %d", hpEventData->subSystem, hpDevice->deviceType,hpEventData->event, hpDevice->deviceState));
    }
    else
    {
        HOTPLUGH_INFO(("Subsystem: %d, event: %d", hpEventData->subSystem, hpEventData->event));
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
HotPlugDevice *hotplug_add_hp_device(const HotPlugEventData *hpEventData)
{
    HOTPLUGH_ENTER();
    HotPlugDevice *hpDevice = malloc(sizeof(HotPlugDevice));

    if(!hpDevice)
    {
    HOTPLUGH_INFO(("ERROR : Erorr in malloc : errno = [%d]",errno));
    return NULL;
    }
    memset(hpDevice,0,sizeof(HotPlugDevice));


    HOTPLUGH_INFO(("adding device [%s] : device path [%s] to the list",hpEventData->deviceName,hpEventData->devicePath));
    hpDevice->next = NULL;

    /* copy the deviceName and devicePath */
    memset(hpDevice->deviceName,0,NDS_MAX_DEV_LENGTH);
    memset(hpDevice->usbDeviceName,0,NDS_MAX_DEV_LENGTH);
    strncpy(hpDevice->devicePath,hpEventData->devicePath,HOTPLUG_MAX_DEVPATH_LENGTH);
    hpDevice->interfaceNo = hpEventData->interfaceNo;
    hpDevice->deviceType = hpEventData->subSystem;

    /* add to the list */
    if(hpDeviceList == NULL)
    {
        hpDeviceList = hpDevice;
        return hpDevice;
    }

    /*add to the beginning of the list */
    hpDevice->next = hpDeviceList;
    hpDeviceList = hpDevice;


    HOTPLUGH_EXIT_VOID();
    return hpDeviceList;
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
HotPlugDevice *hotplug_get_hp_device(const HotPlugEventData *hpEventData)
{
    HotPlugDevice *hpDevice = NULL;
#if defined (NETLINK_MESSAGE_3G_USB_MODEM_FIX) || defined (HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
    char    devPath[HOTPLUG_MAX_DEVPATH_LENGTH];
    char    *usbBusIfaceInfo;
#endif /* NETLINK_MESSAGE_3G_USB_MODEM_FIX */
    hpDevice = hpDeviceList;

    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("searching devicePath [%s] in the global device list",hpEventData->devicePath));

    /*traverse through the device list */
    while(hpDevice != NULL)
    {
        /* This function is asked to serch the device list, through
            hpEventData->devicePath or hpEventData->deviceName
        */
        if((strlen(hpEventData->devicePath) > 0) &&
            (strlen(hpDevice->devicePath) > 0))
        {
/*              HOTPLUGH_INFO(("devicePath [%s] [%s]",hpEventData->devicePath,hpDevice->devicePath));  */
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
            else
            {
   /*
    * Need to truncate usbBusIfaceInfo from devpath for the single interface device. Otherwise the device info will
    * be removed as part of stale device clean-up and it leads to ignore DEVICE_TYPE_USB, EVENT_DEVICE_PLUGGED event
    * notification
    *
    * The reason for the fix:
    * - For single interface device, usbBusIfaceInfo will not be sent as part of interface subsystem DEVPATH.
    * - For Multiple interface device, usbBusIfaceInfo will be sent as part of every interface subsystem DEVPATH.
    */
#if defined(NETLINK_MESSAGE_3G_USB_MODEM_FIX) || defined(HELPER_USB_COMPOSITE_DEVICE_SUPPORT)
                /* checking whether the hpEventData devicepath has usbBusIfaceInfo or not? */
                if(NULL == strstr(hpEventData->devicePath,":"))
                {
                    memset(devPath, 0, sizeof(devPath));
                    strncpy(devPath,hpDevice->devicePath,HOTPLUG_MAX_DEVPATH_LENGTH);

                    /* Truncating usbBusIfaceInfo from devpath */
                    usbBusIfaceInfo = hotplug_get_last_string(devPath,"/");
                    if(NULL != usbBusIfaceInfo)
                    {
                        *(usbBusIfaceInfo - 1) = '\0';
                        if(strstr(hpEventData->devicePath,devPath))
                        {
                            HOTPLUGH_INFO(("hotplug device object found after truncating usbBusIfaceInfo from devpath[%s]: hpDevice path[%s]",
                            devPath,hpEventData->devicePath));
                            /*hotplug device object found */
                            break;
                        }
                        if(strstr(devPath,hpEventData->devicePath))
                        {
                            HOTPLUGH_INFO(("hotplug device object found after truncating usbBusIfaceInfo from devpath[%s]: hpDevice path[%s]",
                            devPath,hpEventData->devicePath));
                            /*hotplug device object found */
                            break;
                        }
                    }
                }
#endif /* NETLINK_MESSAGE_3G_USB_MODEM_FIX || HELPER_USB_COMPOSITE_DEVICE_SUPPORT */
            }
        }
        if((strlen(hpEventData->deviceName) > 0) && \
                (strlen(hpDevice->deviceName) > 0))
        {
/*      HOTPLUGH_INFO(("deviceName [%s] [%s]",hpEventData->deviceName,hpDevice->deviceName));  */
            if(strstr(hpEventData->deviceName,hpDevice->deviceName))
            {
                /*hotplug device object found */
                HOTPLUGH_INFO(("hotplug device object found : deviceName [%s][%s] devPath [%s]",hpEventData->deviceName,hpDevice->deviceName,hpDevice->devicePath));
                break;
            }
            else if(strstr(hpDevice->deviceName,hpEventData->deviceName))
            {
                HOTPLUGH_INFO(("hotplug device object found : device name [%s][%s] devPath [%s]",hpEventData->deviceName,hpDevice->deviceName,hpDevice->devicePath));
               /*hotplug device object found */
               break;
            }
            else
            {
                /*For Misra Warning*/
            }
        }
        hpDevice = hpDevice->next;
    }

    HOTPLUGH_EXIT_VOID();
    return hpDevice;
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
HotPlugDevice *hotplug_get_hp_device_by_name(const HotPlugEventData *hpEventData)
{
    HotPlugDevice *hpDevice = NULL;

    hpDevice = hpDeviceList;

    HOTPLUGH_ENTER();
    HOTPLUGH_INFO(("searching device [%s] in the list",hpEventData->deviceName));

    /*traverse through the device list */
    while(hpDevice != NULL)
    {
            if((strlen(hpDevice->usbDeviceName) > 0) && (strlen(hpEventData->deviceName) > 0))
            {
                if(0 == strncmp(hpDevice->usbDeviceName,hpEventData->deviceName,strlen(hpEventData->deviceName)))
                {
                    HOTPLUGH_INFO(("Matching deviceName. Hotplug device object found : device Name [%s] path [%s]",hpDevice->deviceName,hpDevice->devicePath));
                    /*hotplug device object found */
                    break;
                }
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
static void hotplug_remove_hp_device(const HotPlugDevice *hpRemoveDevice)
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
    HotPlugDevice *tmpDevice = NULL;
    int lock_res;

    /* since global device list(i.e hpDeviceList)  is a critical section (we do not want any updates
               to hpDeviceList by other threads while accessing here)   we do lock and unlock */
    lock_res = pthread_mutex_lock( &XhotPlug_mutex );
    if(lock_res != 0)
    {
        HOTPLUGH_INFO(("locking mutex failed, errno:%d",lock_res));
        return lock_res;
    }

    hpDevice = hpDeviceList;
    prevhpDevice = hpDevice;

    while(hpDevice != NULL)
    {
        /*Device didn't reach HOTPLUG_STATE_FIRED state because necessary pre-requistie events didn't come(kernel automatic bind
        event and unbind event because of hotplug helper unbinding.), or
        Received unbind event for closing of files on already removed device.
        */
       /* HOTPLUGH_INFO(("deviceName:%s devicePath:%s deviceState:%d waitForRemoveEvent:%d",hpDevice->deviceName,hpDevice->devicePath,hpDevice->deviceState,hpDevice->waitForRemoveEvent));*/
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

            /*For stale devices no need to assert, just remove them from list.
            What is a stale device? Device in not prsently connected to STB,
            but still device node present in the list.
            When can it happen? When Received unbind event for closing of files on already removed device.
            For othercase, i.e Device didn't reach HOTPLUG_STATE_FIRED state, assert here.*/
            if(hpDevice->deviceState < HOTPLUG_STATE_FIRED && (!hpDevice->specialDeviceFlags))
            {
                  /*The device is not a stale device. Hence set retval to 1*/
                retval = 1;
            }
            tmpDevice = hpDevice;
            hpDevice = prevhpDevice->next;

            HOTPLUGH_INFO(("found a device in the pending state : device name = [%s] : path = [%s]",tmpDevice->deviceName,tmpDevice->devicePath));

            /*Added to remove klocwork critical warning*/
            tmpDevice->next = NULL;
            free(tmpDevice); /*remove the object from the list */

            if(retval == 1){
                break;
            }
        }
        else
        {
            prevhpDevice = hpDevice;
            hpDevice = hpDevice->next;
        }

    }

    pthread_mutex_unlock( &XhotPlug_mutex );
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
char *hotplug_get_last_string(char *data,const char *delimiter)
{
    char *str;

    str = data;
    while(str)
    {
        str = strstr(data,delimiter);
        if(!str){
            break;
        }

        data = str + 1;
    }

    return data;
}



char *hotplug_get_string_with_pos(char *data,const char *delimiter,int pos)
{
    char *str;

    str = data;
    while(str && pos)
    {
        str = strstr(data,delimiter);
        if(!str){
            break;
        }

        pos--;
        data = str + 1;
    }

    return data;
}


/**
*   @brief This function creats/deletes the device nodes for the plugged/unuplugged device
*
*   @return void
*
*/
void hotplug_update_device_nodes(const long *ueventTags, const HotPlugEventData *hpEventData)
{
    char *data;
    int major_num,minor_num;
    int createNode = 1;
    struct stat buf;
    unsigned int file_type;

    HOTPLUGH_ENTER();

    do
    {

        /* Parse the major number */
        data = (char *)ueventTags[UEVENT_TAG_MAJOR];
        if(!data)
        {
            HOTPLUGH_INFO(("UEVENT_TAG_MAJOR = %s \n",data));
            break;
        }
        major_num = atoi(data);
        HOTPLUGH_INFO(("major = %d ",major_num));

        /* Parse the minor number */
        data = (char *)ueventTags[UEVENT_TAG_MINOR];
        if(!data)
        {
            HOTPLUGH_INFO(("UEVENT_TAG_MINOR = %s \n",data));
            break;
        }
        minor_num = atoi(data);
        HOTPLUGH_INFO(("minor = %d ",minor_num));

        /* Device name with which  device node is created/deleted, should start with "/dev/" */
        if(strncmp(hpEventData->deviceName, "/dev/", strlen("/dev/")) != 0)
        {
            HOTPLUGH_INFO(("Device name(%s) is not starting with /dev/. So unable to update nodes.",hpEventData->deviceName));
            break;
        }

        /*Create the device node for ADD event*/
        if(hpEventData->action == HOTPLUG_ACTION_ADD)
        {
            /*Don't create the node if the node already exists with same major and minor numbers*/
            memset(&buf,0,sizeof( struct stat));
            if(stat(hpEventData->deviceName, &buf) == 0)
            {
                HOTPLUGH_INFO(("Device node(%s) already exists with major:%d and minor:%d.", \
                    hpEventData->deviceName, major(buf.st_rdev), minor(buf.st_rdev)));
                if((major_num == major(buf.st_rdev)) && (minor_num == minor(buf.st_rdev)))
                {
                    createNode = 0;
                }
                else
                {
                    HOTPLUGH_INFO(("Major and minor not matching, so removing the device node to recreate it."));
                    unlink(hpEventData->deviceName);
                }

            }
            else
            {
                HOTPLUGH_INFO(("Device node(%s) doesn't exist, So creating it.",hpEventData->deviceName));
            }

            /*Create a block/char device node*/
            if(hpEventData->subSystem == SUBSYSTEM_BLOCK){
                file_type = S_IFBLK;
            }
            else{
                file_type = S_IFCHR;
            }

            if(createNode && (mknod(hpEventData->deviceName, file_type|0660U, makedev(major_num,minor_num))<0))
            {
                    HOTPLUGH_INFO(("mknod(%s)with major:%d minor:%d failed, errno:%d", \
                        hpEventData->deviceName,major_num,minor_num,errno));
            }

        }
        else        /*Delete the device node for REMOVE event*/
        {
            unlink(hpEventData->deviceName); /*Remove the device node*/
        }
    }while(0);

}

#ifdef HELPER_USB_COMPOSITE_DEVICE_SUPPORT
/**
 * @brief This function contructs config num along interface number like "/001/000" based on the input string ("1.0")
 * @param [in/out] -  configIfaceName[in] - input configNumifaceNum string ("1.0")
 *                    configIfaceName[out]- contructs config num along interface number like "/001/000"
 * @param [in]     -  buflen              - Length of the configIfaceName buffer
 *
 * @return          @li  0 if no error.
 *                  @li -1 if an error occurs
 *
 * Ex: If the input data is "1.0" and the output will be "/001/000"
 */
int32_t hotplug_construct_USBConfigNumIfaceNumString(char *configIfaceName, uint8_t buflen)
{
    int32_t     retval = -1;

    if((configIfaceName != NULL) && (buflen > 8))
    {
        char        *IfaceNum;
#ifndef USE_SPRINTF
        char        configNum[NDS_MAX_DEV_LENGTH];
#endif /* ! USE_SPRINTF */

#ifdef USE_SPRINTF
        /* Store USB interface number */
        IfaceNum = hotplug_get_last_string(configIfaceName,".");

        /* Separating both ConfigNum and interfaceNum string */
        *(IfaceNum - 1) = '\0';

        /* Append config num along interface number like "/001/000" */
        sprintf(configIfaceName,"/%03d/%03d",atoi(configIfaceName),atoi(IfaceNum));
#else
        /* Take backup of input string */
        memset(configNum,0,NDS_MAX_DEV_LENGTH);
        strncpy(configNum,configIfaceName,NDS_MAX_DEV_LENGTH);

        /* Get the start position of USB interface number */
        IfaceNum = hotplug_get_last_string(configNum,".");

        /* Separating both ConfigNum and interfaceNum string */
        *(IfaceNum - 1) = '\0';

        memset(configIfaceName,0,buflen);

        /* Contruct Configuration number like "/001" */
        strncat(configIfaceName,"/",strlen("/"));
        strncat(configIfaceName,"000",(strlen("000") - strlen(configNum)));
        strncat(configIfaceName,configNum,strlen(configNum));

        /* Append config num along interface number like "/001/000" */
        strncat(configIfaceName,"/",strlen("/"));
        strncat(configIfaceName,"000",(strlen("000") - strlen(IfaceNum)));
        strncat(configIfaceName,IfaceNum,strlen(IfaceNum));
#endif /* USE_SPRINTF */

        /* Return success */
        retval = 0;
    }
    else
    {
        HOTPLUGH_INFO(("Input configNumIfaceNum[%s] buflen[%d]",
                     (configIfaceName ? configIfaceName : "NULL" ),buflen));
    }

    return retval;
}
#endif /* HELPER_USB_COMPOSITE_DEVICE_SUPPORT */

#ifdef SKIP_USB_EVENT
/*### FIX FOR SKIPPING USB PLUGGED AND UNPLUGGED EVENT*/
static int32_t hexascii_to_decimal(char const* hexAscii, uint32_t * const pNumber);

int hp_check_for_vendor_product_id(char *Data)
{
    int vendor_id,prod_id;
    char *tmp,*data;
    int ret=-1;

    data = Data;

    if((tmp = strchr(data,'/')))
    {
        tmp[0] = '\0';
        hexascii_to_decimal(data,&vendor_id);
        tmp[0] = '/';
        data = tmp + 1;
        if((tmp = strchr(data, '/')))
        {
            tmp[0] = '\0';
            hexascii_to_decimal(data,&prod_id);
            tmp[0]= '/';
        }
    }
    if(vendor_id !=0 && prod_id != 0)
    {
        int numVendorId,numProdId;
        int i;

        numVendorId = sizeof(VendorIDList)/sizeof(VendorIDList[0]);
        numProdId = sizeof(ProductIDList)/sizeof(ProductIDList[0]);

        if(numVendorId == numProdId)
        {
            for(i=0 ;i < numVendorId;i++)
            {
                if((VendorIDList[i] == vendor_id ) &&(ProductIDList[i] == prod_id))
                {
                    HOTPLUGH_INFO(("Product id and venrdor id are matched\n"));
                    ret = HOTPLUG_SKIP_USB_EVENT;
                    break;
                }
            }

        }
        else
        {
            HOTPLUGH_INFO(("Number of vendor ids and product ids are not same , Check Helper_config.mk file\n"));
        }
    }
    else
    {
        HOTPLUGH_INFO(("Vendorid or Product Id Extracted from Netlink message is not proper\n"));
    }
    if(ret != HOTPLUG_SKIP_USB_EVENT)
    {
        HOTPLUGH_INFO(("product id and vendor id are not matched\n"));
        HOTPLUGH_INFO(("prod_id =%d\n",prod_id));
        HOTPLUGH_INFO(("vendor_id = %d\n",vendor_id));

    }
/*Need to remove this message just added for debugging purpose*/
HOTPLUGH_INFO(("Data %s\n",Data));
return ret;
}


static int32_t hexascii_to_decimal(char const* hexAscii, uint32_t * const pNumber)
{
    uint32_t    loop,
                charVal;

    /* Assigning zero before converting */
    *pNumber = 0;

    for(loop = 0; (hexAscii[loop] != ' ' && hexAscii[loop] != '\0'); loop++)
    {
        if((hexAscii[loop] >= '0') && (hexAscii[loop] <= '9'))
        {
            charVal = (hexAscii[loop] - '0');
        }
        else
        {
            if((hexAscii[loop] >= 'A') && (hexAscii[loop] <= 'F'))
            {
                charVal = ((hexAscii[loop] - 'A') + 10);
            }
            else if((hexAscii[loop] >= 'a') && (hexAscii[loop] <= 'f'))
            {
                charVal = ((hexAscii[loop] - 'a') + 10);
            }
            else
            {
                HOTPLUGH_INFO(("[%s] - Not valid hexAscii!!", hexAscii));
                return -1;
            }
        }

        *pNumber = ((*pNumber << 4) + charVal);
    }
    HOTPLUGH_INFO(("Hex[%s] -> Decimal[%d]", hexAscii, *pNumber));

    return 0;
}

/*###*/
#endif
