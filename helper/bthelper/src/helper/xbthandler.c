/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#include <stdio.h>
#include <pthread.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h> /* memset() */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <stdarg.h> 

#ifndef MTK_BLUETOOTH_STACK
#include <dbus/dbus.h>
#endif
#include "xbt.h"
#include "xbtstack.h"
#include "xbthandler.h"
#include "xbtdebug.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#ifdef XBT_ENABLE_UEI_RCU_OTA_FEATURE
#include "xuapi_sdk_srv.h"
#endif

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif

#define XBTH_FIFO_PATH          "/fifo/btfifo"

#define XBTH_FIFO_PATH_MAX_LENGTH   32
#define XBTH_MAX_FIFO               5

#define XBTH_FIFO_READ      0
#define XBTH_FIFO_WRITE     1

#define XBTH_FIFO_MSG           "bte"
#define XBTH_FIFO_MSG_LENGTH    4

#define XBTH_EVENT_PAYLOAD_MAX_LENGTH   256
#define XBTH_EVENT_QUEUE_MAX_LENGTH     32

#if defined(BLUEZ_VERSION_4)|| defined(MTK_BLUETOOTH_STACK)
#define FALSE 0
#define TRUE 1
#endif

#define XBTH_MAX_GATT_UUID_SUPPORT       3
#ifdef XBT_ENABLE_UEI_RCU_OTA_FEATURE
#define XBTH_SW_UPDATE_READ_UUID BTUAPI_SW_UPDATE_READ_UUID
#define XBTH_SW_UPDATE_WRITE_UUID BTUAPI_SW_UPDATE_WRITE_UUID
#else
#define XBTH_SW_UPDATE_READ_UUID ""
#define XBTH_SW_UPDATE_WRITE_UUID ""
#endif
#define XBTH_BATTERY_LVL_NOTIFICATION_UUID "00002a19-0000-1000-8000-00805f9b34fb"

typedef struct tag_xbth_scan_results
{
    char       iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBTH_SCANNED_DEVICE   *head;
    uint16_t    num_devices;
    uint16_t    ref_count;

}XBTH_SCAN_RESULTS;


typedef struct tag_xbth_event_slot
{
    uint32_t id;
    uint32_t payload_len;
    uint8_t payload[XBTH_EVENT_PAYLOAD_MAX_LENGTH];

}XBTH_EVENT_SLOT;

typedef struct tag_xbth_event_queue
{
    pthread_mutex_t mutex;
    XBTH_EVENT_SLOT events[XBTH_EVENT_QUEUE_MAX_LENGTH];
    int read_indx;
    int write_indx;
    int fifo_fds[2];

}XBTH_EVENT_QUEUE;

typedef struct tag_xbth_gatt_uuid_filtered
{
    XBT_GATT_RESOURCE_FOR resource_for;
    char uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH];
}XBTH_GATT_UUID_FILTERED;

static XBTH_GATT_UUID_FILTERED f_xbth_uuid_filtered [XBTH_MAX_GATT_UUID_SUPPORT]=
{
    {XBT_GATT_RESOURCE_FOR_OTA,XBTH_SW_UPDATE_READ_UUID},
    {XBT_GATT_RESOURCE_FOR_OTA,XBTH_SW_UPDATE_WRITE_UUID},
    {XBT_GATT_RESOURCE_FOR_BATTERY_LEVEL,XBTH_BATTERY_LVL_NOTIFICATION_UUID},
};


static XBTH_EVENT_QUEUE *f_xbth_queue;
static uint32_t f_xbth_subscribed_events;

#if defined(BLUEZ_VERSION_4)|| defined(MTK_BLUETOOTH_STACK) 	
static pthread_mutex_t f_xbth_scan_mutex = PTHREAD_MUTEX_INITIALIZER;
static XBTH_SCAN_RESULTS f_xbth_scan_results[XBT_MAX_ADAPTERS_SUPPORTED];
#ifdef XBT_DEBUG
static void _xbth_print_scanned_device(void);
#endif
#else
EXTERNC int32_t xb5_get_num_scan_results(const XBT_ADAPTER_IFACE ifName,uint16_t * const numEntries);
EXTERNC int32_t xb5_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,uint16_t indx, XBT_SCAN_RESULT *scanResult);
#endif

static int32_t _xbth_create_fifo(int pipe_fds[2],char *fifo_name)
{
    int32_t ret_val = -1;
    int uniqueId = 0;
    char fileName[XBTH_FIFO_PATH_MAX_LENGTH];

    memset(fileName,0,sizeof(fileName));

    pipe_fds[XBTH_FIFO_READ] = -1;
    pipe_fds[XBTH_FIFO_WRITE] = -1;

    /*Create fifo */
    sprintf(fileName,"%s",fifo_name);

    while (((ret_val = mkfifo(fileName, S_IRWXU)) < 0)
            && (errno == EEXIST) && (uniqueId < 5))  /* while it fails because of existing file */
    {
        uniqueId++;

        /*create new file name */
        sprintf(fileName, "%s%d", fifo_name, uniqueId);
    }


    do
    {
        if (ret_val != 0)
        {
            break;
        }

        pipe_fds[XBTH_FIFO_READ] = open(fileName, (unsigned)O_RDONLY | (unsigned)O_NONBLOCK);


        if (pipe_fds[XBTH_FIFO_READ] == -1)
        {
            ret_val = -1;
            break;
        }

        ret_val = fcntl(pipe_fds[XBTH_FIFO_READ], F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
        if (ret_val < 0)
        {
            break;
        }

        pipe_fds[XBTH_FIFO_WRITE] = open(fileName, (unsigned)O_WRONLY | (unsigned)O_NONBLOCK);
        if (pipe_fds[XBTH_FIFO_WRITE] == -1)
        {
            ret_val = -1;
            break;
        }

        ret_val = fcntl(pipe_fds[XBTH_FIFO_WRITE], F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
        if (ret_val < 0)
        {
            break;
        }

        /*unlink the file */
        ret_val = unlink(fileName);
        if (ret_val < 0)
        {
            break;
        }

    }while (0);

    if(ret_val < 0)
    {
        if(pipe_fds[XBTH_FIFO_WRITE] < 0)
        {
            close(pipe_fds[XBTH_FIFO_WRITE]);
            pipe_fds[XBTH_FIFO_WRITE] = -1;
        }

        if(pipe_fds[XBTH_FIFO_READ] < 0)
        {
            close(pipe_fds[XBTH_FIFO_READ]);
            pipe_fds[XBTH_FIFO_READ] = -1;
        }
    }

    return ret_val;
}


static int32_t _xbth_delete_fifo(int pipe_fds[2])
{
    if(pipe_fds[XBTH_FIFO_WRITE] < 0)
    {
        close(pipe_fds[XBTH_FIFO_WRITE]);
        pipe_fds[XBTH_FIFO_WRITE] = -1;
    }

    if(pipe_fds[XBTH_FIFO_READ] < 0)
    {
        close(pipe_fds[XBTH_FIFO_READ]);
        pipe_fds[XBTH_FIFO_READ] = -1;
    }

    return 0;
}

int32_t xbth_create_event_queue(int * const fd)
{
    int32_t ret_val = -1;

    do
    {
        f_xbth_queue    = (XBTH_EVENT_QUEUE*)xbth_malloc(sizeof(XBTH_EVENT_QUEUE));
        if (f_xbth_queue == NULL)
        {
            XBT_D_FATAL(("Malloc(%d) Failed", sizeof(XBTH_EVENT_QUEUE)));
            break;
        }

        pthread_mutex_init(& f_xbth_queue->mutex , NULL);
        ret_val = _xbth_create_fifo(f_xbth_queue->fifo_fds, XBTH_FIFO_PATH);
        XBT_D_INFO(("_xbth_create_fifo returns %d", ret_val));
        if (ret_val != 0)
        {
            break;
        }

        *fd = f_xbth_queue->fifo_fds[XBTH_FIFO_READ];

        f_xbth_queue->read_indx = XBTH_EVENT_QUEUE_MAX_LENGTH;
        f_xbth_queue->write_indx = 0;

        ret_val = 0;

    }while (0);

    if (ret_val != 0)
    {
        xbth_free(f_xbth_queue);
        f_xbth_queue = NULL;
    }
    XBT_D_INFO(("xbth_create_event_queue returns %d", ret_val));
    return ret_val;
}


int32_t xbth_destroy_event_queue(const int fd)
{
    int32_t ret_val = 0;

    do
    {
        if (f_xbth_queue == NULL)
        {
            break;
        }

        _xbth_delete_fifo(f_xbth_queue->fifo_fds);

        xbth_free(f_xbth_queue);
        f_xbth_queue = NULL;

    }while (0);

    return ret_val;
}

int32_t xbth_subscribe_events(const int fd, const uint32_t events)
{
    f_xbth_subscribed_events = events;
    return 0;
}

int32_t xbth_get_event(XBT_EVENT *event)
{
    int32_t ret_val = -1;

    char buff[XBTH_FIFO_MSG_LENGTH];

    if (f_xbth_queue != NULL)
    {
        pthread_mutex_lock(&f_xbth_queue->mutex);

        read(f_xbth_queue->fifo_fds[XBTH_FIFO_READ], buff, (size_t)XBTH_FIFO_MSG_LENGTH);

        if (f_xbth_queue->read_indx != f_xbth_queue->write_indx)
        {
            event->event_id = (XBT_EVENT_ID)f_xbth_queue->events[f_xbth_queue->read_indx].id;
            /*XBT_D_INFO(("Event %X is read @ %u", event->event_id, f_xbth_queue->read_indx));*/
            memcpy(event->payload,
                    &f_xbth_queue->events[f_xbth_queue->read_indx].payload,
                    (size_t)f_xbth_queue->events[f_xbth_queue->read_indx].payload_len);

            ++f_xbth_queue->read_indx;

            if (f_xbth_queue->read_indx >= XBTH_EVENT_QUEUE_MAX_LENGTH)
            {
                f_xbth_queue->read_indx = 0;
            }
        }

        pthread_mutex_unlock(&f_xbth_queue->mutex);
        ret_val = 0;
    }

    return ret_val;
}

int32_t xbth_send_event(XBT_EVENT *event)
{
    int32_t ret_val = -1;
    int write_indx;

    if (event->payload_len <= XBTH_EVENT_PAYLOAD_MAX_LENGTH)
    {
        ret_val = 0;

        if ((f_xbth_queue != NULL)
            && ((event->event_id & f_xbth_subscribed_events) != 0))
        {
            pthread_mutex_lock(&f_xbth_queue->mutex);

            write_indx = f_xbth_queue->write_indx;
            ++write_indx;
            if (write_indx >= XBTH_EVENT_QUEUE_MAX_LENGTH)
            {
                write_indx = 0;
            }

            if (f_xbth_queue->read_indx != write_indx)
            {

                f_xbth_queue->events[f_xbth_queue->write_indx].id = event->event_id;
                f_xbth_queue->events[f_xbth_queue->write_indx].payload_len = event->payload_len;
                memcpy(&f_xbth_queue->events[f_xbth_queue->write_indx].payload,
                        event->payload,
                        (size_t)event->payload_len);


                /*XBT_D_INFO(("Event %X is added @ %u", event->event_id, f_xbth_queue->write_indx));*/
                f_xbth_queue->write_indx = write_indx;

                if (f_xbth_queue->read_indx == XBTH_EVENT_QUEUE_MAX_LENGTH)
                {
                    /* Empty Queue. so move the read index to the first slot */
                    f_xbth_queue->read_indx = 0;
                    XBT_D_INFO(("First Event %X", event->event_id));
                }

                write(f_xbth_queue->fifo_fds[XBTH_FIFO_WRITE], XBTH_FIFO_MSG, (size_t)XBTH_FIFO_MSG_LENGTH);
            }

            pthread_mutex_unlock(&f_xbth_queue->mutex);
        }
    }

    return ret_val;
}

void *xbth_malloc(size_t _size)
{
    return malloc(_size);
}

void xbth_free(void *addr)
{
    free(addr);
}

#if defined(BLUEZ_VERSION_4)|| defined(MTK_BLUETOOTH_STACK) 	
static void _xbth_free_scan_list(XBTH_SCANNED_DEVICE *head)
{
    XBTH_SCANNED_DEVICE *temp;
    XBTH_SCANNED_DEVICE *current;

    temp = head;

    while (temp != NULL)
    {
        current = temp;
        temp = current->next;
        xbth_free(current);
    }

}

uint8_t _xbth_populate_device_info(char *dev_address, XBT_REMOTE_DEVICE_INFO *dev_info)
{

    XBTH_SCANNED_DEVICE *current;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    current = f_xbth_scan_results[0].head;
   
    while(current != NULL)
    { 
        if(current->device.address != NULL && dev_address != NULL)
        {
            if (strcmp(current->device.address, dev_address) ==0)
            {
                strcpy(dev_info->address,current->device.address);
                strcpy(dev_info->name,current->device.name);
                dev_info->appearance = current->device.appearance;
                dev_info->connected = current->device.connected;
                dev_info->paired = current->device.paired;
                dev_info->dev_class = current->device.dev_class;
                dev_info->num_services = current->device.num_services;
                break;
            }
        }
        if (current->next == NULL)
        {
            break;
        }
        current = current->next;
   }
    pthread_mutex_unlock(&f_xbth_scan_mutex);
    return 0;
}

uint8_t _xbth_update_scan_device_property_status( char *dev_address, XBTH_SCANNED_DEVICE_PROPERTY property, uint8_t val,uint32_t *req_id)
{

    XBTH_SCANNED_DEVICE *current;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    current = f_xbth_scan_results[0].head;
    while(current != NULL)
    {
        if(current->device.address != NULL && dev_address != NULL)
        {
            if (strcmp(current->device.address, dev_address) ==0)
            {
                 switch(property)
                 {
                    case XBT_SCANNED_DEVICE_PROPERTY_PAIR:
                        current->device.paired = val;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_CONNECT:
                        current->device.connected = val;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_SET_PAIR_REQUEST_ID:
                        current->pairReqId = *req_id;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_GET_PAIR_REQUEST_ID:
                        *req_id = current->pairReqId;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_SET_CONNECT_REQUEST_ID:
                        current->connectReqId= *req_id;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_GET_CONNECT_REQUEST_ID:
                        *req_id = current->connectReqId;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_SET_REMOVE_REQUEST_ID:
                        current->removeReqId= *req_id;
                        break;
                    case XBT_SCANNED_DEVICE_PROPERTY_GET_REMOVE_REQUEST_ID:
                        *req_id = current->removeReqId;
                        break;
                    default:
                        XBT_D_INFO(("Update scan device property - default case, no matching property found\n"));
                        break;
                 }
                break;
            }
        }
        if (current->next == NULL)
        {
            break;
        }
        current = current->next;				   
    }
    pthread_mutex_unlock(&f_xbth_scan_mutex);
    XBT_D_INFO(("Exit of update scan stats property, val , req id %d %d %d...\n",property,val,*req_id));
    return 0;
}
#ifdef XBT_DEBUG
static void _xbth_print_scanned_device()
{
    int i;
    XBTH_SCANNED_DEVICE *temp;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (f_xbth_scan_results[i].iface[0] != 0)
        {
            printf ("==== Scan List for [%s]===\n",f_xbth_scan_results[i].iface);
            printf (" Number of devices Found %u\n",f_xbth_scan_results[i].num_devices);

            temp = f_xbth_scan_results[i].head;

            while (temp != NULL)
            {
                printf (" %s - %s [%s]\n",temp->device.address, temp->device.friendly_name, temp->device.icon);
                temp = temp->next;
            }

        }
    }

    pthread_mutex_unlock(&f_xbth_scan_mutex);
}
#endif
static uint8_t _xbth_update_scanned_device(int adapter_indx, XBTH_SCANNED_DEVICE *dev_to_update)
{
    XBTH_SCANNED_DEVICE *current;
    uint8_t new_device = TRUE;
    XBTH_SCANNED_DEVICE *prev;

    XBT_EVENT event;
    XBT_EV_DEVICE_DISCOVERED_PAYLOAD    new_pl;
    XBT_EV_DEVICE_UPDATE_PAYLOAD        update_pl;

    current = f_xbth_scan_results[adapter_indx].head;
    prev = NULL;

    if (current != NULL)
    {
        while (1)
        {
            if (strcmp(current->device.address, dev_to_update->device.address) ==0)
            {
                new_device = FALSE;

                dev_to_update->next = current->next;

                if (f_xbth_scan_results[adapter_indx].head == current)
                {
                    f_xbth_scan_results[adapter_indx].head = dev_to_update;
                }
                else
                {
                    prev->next = dev_to_update;
                }

                xbth_free (current);

                if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_DISCOVERY_DEVICE_UPDATE)
                {
                    event.event_id = XBT_EVENT_DEVICE_DISCOVERY_DEVICE_UPDATE;
                    event.payload = &update_pl;
                    event.payload_len = sizeof (XBT_EV_DEVICE_UPDATE_PAYLOAD);
                    update_pl.device = xbth_malloc(sizeof(XBT_SCAN_RESULT));

                    if (update_pl.device != NULL)
                    {
                        memcpy (update_pl.device, &dev_to_update->device, sizeof (XBT_SCAN_RESULT));
                        xbth_send_event(&event);
                    }
                    else
                    {
                        XBT_D_FATAL(("Malloc(%d) Failed", sizeof(XBT_SCAN_RESULT)));
                    }
                }


                break;
            }

            if (current->next == NULL)
            {
                break;
            }

            prev = current;
            current = current->next;
        }

    }

    if (new_device == TRUE)
    {
        if (f_xbth_scan_results[adapter_indx].num_devices < XBT_MAX_SCAN_DEVICES_PER_ADAPTER)
        {
            dev_to_update->next = f_xbth_scan_results[adapter_indx].head;
            f_xbth_scan_results[adapter_indx].head = dev_to_update;

            ++f_xbth_scan_results[adapter_indx].num_devices;

            if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED)
            {
                event.event_id = XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED;
                event.payload = &new_pl;
                event.payload_len = sizeof (XBT_EV_DEVICE_DISCOVERED_PAYLOAD);
                new_pl.device = xbth_malloc(sizeof(XBT_SCAN_RESULT));
                strcpy (new_pl.if_name, f_xbth_scan_results[adapter_indx].iface);
                if (new_pl.device != NULL)
                {
                    memcpy (new_pl.device, &dev_to_update->device, sizeof (XBT_SCAN_RESULT));
                    xbth_send_event(&event);
                }
                else
                {
                    XBT_D_FATAL(("Malloc(%d) Failed", sizeof(XBT_SCAN_RESULT)));
                }
            }
        }
        else
        {
            xbth_free(dev_to_update);
        }
    }

    return new_device;
}

int32_t xbth_init(void)
{
    int i;

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        f_xbth_scan_results[i].head = NULL;
        f_xbth_scan_results[i].iface[0] = 0;
    }

    return 0;
}


uint8_t xbth_update_scanned_device_info(XBT_ADAPTER_IFACE iface, XBTH_SCANNED_DEVICE *device)
{
    int i;
    int adapter_indx = -1;
    uint8_t adapter_found = FALSE;
	uint8_t new_device = FALSE;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    XBT_D_INFO(("Update Device Info for %s", iface));

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (strcmp(f_xbth_scan_results[i].iface, iface) == 0)
        {
            adapter_indx = i;
            adapter_found = TRUE;
            XBT_D_INFO(("Adapter Found @ %u", adapter_indx));
            break;
        }
        else if ((f_xbth_scan_results[i].iface[0] == 0)
                    && (adapter_indx == -1))
        {
            adapter_indx = i;
            XBT_D_INFO(("Free Adapter Index @ %u", adapter_indx));
        }
    }


    if (adapter_indx != -1)
    {
        if (adapter_found == FALSE)
        {
            XBT_D_INFO(("New Device for Adapter Index @ %u", adapter_indx));

            strncpy (f_xbth_scan_results[adapter_indx].iface, iface, (size_t)XBT_DEVICE_INTERFACE_NAME_LENGTH);
            f_xbth_scan_results[adapter_indx].iface[XBT_DEVICE_INTERFACE_NAME_LENGTH -1] = 0;
            f_xbth_scan_results[adapter_indx].num_devices = 0;
        }
        else
        {
            XBT_D_INFO(("Updating for Adapter Index @ %u", adapter_indx));

        }
        new_device =_xbth_update_scanned_device(adapter_indx, device);

    }

    pthread_mutex_unlock(&f_xbth_scan_mutex);

    return new_device;
}

int32_t xbth_remove_scanned_device(XBT_ADAPTER_IFACE iface, char *remote_device)
{
    int i;
    XBTH_SCANNED_DEVICE *prev;
    XBTH_SCANNED_DEVICE *curr;
    XBT_EVENT event;
    XBT_EV_DEVICE_DISAPPERED_PAYLOAD    rem_pl;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (strcmp(f_xbth_scan_results[i].iface, iface) == 0)
        {
            curr = f_xbth_scan_results[i].head;
			if (curr == NULL)
			{
				continue;
			}
            prev = NULL;

            while (1)
            {
                if (strcmp(curr->device.address, remote_device)==0)
                {
                    if (curr == f_xbth_scan_results[i].head)
                    {
                        f_xbth_scan_results[i].head = f_xbth_scan_results[i].head->next;
                    }
                    else
                    {
                        prev->next = curr->next;
                    }

                    --f_xbth_scan_results[i].num_devices;


                    if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED)
                    {
                        event.event_id = XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED;
                        event.payload = &rem_pl;
                        event.payload_len = sizeof (XBT_EV_DEVICE_DISAPPERED_PAYLOAD);
                        strncpy (rem_pl.device_addr, remote_device, (size_t)XBT_DEVICE_ADDRESS_LENGTH);
                        rem_pl.device_addr[XBT_DEVICE_ADDRESS_LENGTH-1]=0;
                        strcpy (rem_pl.if_name, f_xbth_scan_results[i].iface);
                        rem_pl.request_id = curr->removeReqId;
                        XBT_D_INFO(("xbth_remove_scanned_device::XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED sent dev=[%s],req_id=%d",remote_device,rem_pl.request_id));
                        xbth_send_event(&event);
                    }
                    xbth_free(curr);
                    break;
                }

                if (curr->next == NULL)
                {
                    break;
                }

                prev = curr;
                curr = curr->next;
            }
            break;
        }
    }

    pthread_mutex_unlock(&f_xbth_scan_mutex);

    return 0;
}

int32_t xbth_free_scan_list(XBT_ADAPTER_IFACE iface)
{
    int i;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (strcmp(f_xbth_scan_results[i].iface, iface) == 0)
        {
            XBT_D_INFO(("Freeing Scan list for adapter %s", iface));

            _xbth_free_scan_list(f_xbth_scan_results[i].head);

            f_xbth_scan_results[i].head = NULL;
            f_xbth_scan_results[i].iface[0] = 0;
            f_xbth_scan_results[i].num_devices = 0;
            break;
        }
    }

    pthread_mutex_unlock(&f_xbth_scan_mutex);
    return 0;
}


int32_t xbth_get_num_scan_results(const XBT_ADAPTER_IFACE ifName,
                                        uint16_t * const numEntries)
{
    int i;
    int32_t ret_val = -1;
    pthread_mutex_lock(&f_xbth_scan_mutex);

    *numEntries = 0;

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (strcmp(f_xbth_scan_results[i].iface, ifName) == 0)
        {
            *numEntries = f_xbth_scan_results[i].num_devices;
            ret_val = 0;
            break;
        }
    }

    pthread_mutex_unlock(&f_xbth_scan_mutex);

    return ret_val;
}

int32_t xbth_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,
                                uint16_t indx,
                                XBT_SCAN_RESULT *scanResult)
{
    int32_t ret_val = -1;
    int i, j;
    XBTH_SCANNED_DEVICE *curr;

    pthread_mutex_lock(&f_xbth_scan_mutex);

    for (i=0;i<XBT_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (strcmp(f_xbth_scan_results[i].iface, ifName) == 0)
        {
            curr = f_xbth_scan_results[i].head;

            if (f_xbth_scan_results[i].num_devices <= indx)
            {
                break;
            }

            j = 0;

            while (j<indx)
            {
                curr = curr->next;
                j++;
            }

            memcpy(scanResult, &curr->device, sizeof (XBT_SCAN_RESULT));
            ret_val = 0;
            break;
        }
    }

    pthread_mutex_unlock(&f_xbth_scan_mutex);

    return ret_val;
}

// PROPERTY CHANGED EVENT IS MONITORED

uint8_t _xbth_send_property_change_event(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD *propertyPayload)
{
    XBT_EVENT event;
    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD update_pl;

    memset(&update_pl,0,sizeof(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD));
    if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_PROPERTY_STATUS)
    {
        event.event_id = XBT_EVENT_DEVICE_PROPERTY_STATUS;
        event.payload = &update_pl;
        event.payload_len = sizeof (XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD);
        memcpy(&update_pl, propertyPayload, sizeof(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD));
        if(propertyPayload->deviceinfo)
        {
            /* Client is resposible to free this memory */
            update_pl.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
            if(update_pl.deviceinfo)
                memcpy(update_pl.deviceinfo, propertyPayload->deviceinfo, sizeof(XBT_REMOTE_DEVICE_INFO));
        }
        if( xbth_send_event(&event) == -1) 
        {
            XBT_D_ERROR(("_xbth_send_connected_event: event send failed{event.event_id = %d}", event.event_id));
            if(update_pl.deviceinfo)
                xbth_free(update_pl.deviceinfo);
        }
    }
    return 0;
}

uint8_t _xbth_send_adapter_added_event(const char* ifname)
{
    XBT_EV_ADAPTER_STATUS_PAYLOAD   ev_adapter_pl;
    XBT_EVENT   event;
    if (f_xbth_subscribed_events & XBT_EVENT_ADAPTER_CONNECTION_STATUS)
    {
        /* Send Adapter connected notification to application */
        strcpy (ev_adapter_pl.if_name, ifname);
        
        ev_adapter_pl.status = XBT_ADAPTER_CONNECTED;
        event.event_id  = XBT_EVENT_ADAPTER_CONNECTION_STATUS;
        event.payload   =  &ev_adapter_pl;
        event.payload_len = sizeof (XBT_EV_ADAPTER_STATUS_PAYLOAD);
        
        if (xbth_send_event(&event) != 0)
        {
            XBT_D_ERROR(("_xbth_send_adapter_added_event: event send failed{event.event_id = %d}", event.event_id));
        }
    }
    return 0;
}


#else
int32_t xbth_free_scan_list(XBT_ADAPTER_IFACE iface)
{
    (void)iface;
    return 0;
}

int32_t xbth_get_num_scan_results(const XBT_ADAPTER_IFACE ifName,
                                        uint16_t * const numEntries)
{
    return xb5_get_num_scan_results(ifName, numEntries);
}

int32_t xbth_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,
                                uint16_t indx,
                                XBT_SCAN_RESULT *scanResult)
{
    return xb5_retrieve_scan_results(ifName, indx, scanResult);
}

uint8_t _xbth_send_property_change_event(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD *propertyPayload)
{
    XBT_EVENT event;
    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD   update_pl = {0};

    if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_PROPERTY_STATUS)
    {
        event.event_id = XBT_EVENT_DEVICE_PROPERTY_STATUS;
        event.payload = &update_pl;
        event.payload_len = sizeof (XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD);
        memcpy(&update_pl, propertyPayload, sizeof(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD));
        if(propertyPayload->deviceinfo)
        {
            /* Client is resposible to free this memory */
            update_pl.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
            if(update_pl.deviceinfo)
                memcpy(update_pl.deviceinfo, propertyPayload->deviceinfo, sizeof(XBT_REMOTE_DEVICE_INFO));
        }
        if( xbth_send_event(&event) == -1) 
        {
            XBT_D_ERROR(("_xbth_send_connected_event: event send failed{event.event_id = %d}", event.event_id));
            if(update_pl.deviceinfo)
                xbth_free(update_pl.deviceinfo);
        }
    }
    return 0;
}

uint8_t _xbth_send_new_device_event(const char* ifname, XBT_SCAN_RESULT *dev_to_update)
{
    XBT_EVENT event;
    XBT_EV_DEVICE_DISCOVERED_PAYLOAD    new_pl;

    if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED)
    {
        event.event_id = XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED;
        event.payload = &new_pl;
        event.payload_len = sizeof (XBT_EV_DEVICE_DISCOVERED_PAYLOAD);
        /* Client is resposible to free this memory */
        new_pl.device = (XBT_SCAN_RESULT*)xbth_malloc(sizeof(XBT_SCAN_RESULT));        
        if (new_pl.device != NULL)
        {
            strcpy (new_pl.if_name, ifname);
            memcpy (new_pl.device, dev_to_update, sizeof (XBT_SCAN_RESULT));
            if( xbth_send_event(&event) == -1) 
            {
                XBT_D_ERROR(("_xbth_send_new_device_event: event send failed{event.event_id = %d}", event.event_id));
                xbth_free(new_pl.device);
            }
        }
        else
        {
            XBT_D_FATAL(("_xbth_send_new_device_event: malloc (%d) failed", sizeof(XBT_SCAN_RESULT)));
        }
    }
    return 0;
}

uint8_t _xbth_send_remove_device_event(const char* ifname, const char *dev_address, uint32_t req_id)
{
    XBT_EVENT event;
    XBT_EV_DEVICE_DISAPPERED_PAYLOAD    rem_pl;

    if (f_xbth_subscribed_events & XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED)
    {
        event.event_id = XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED;
        event.payload = &rem_pl;
        event.payload_len = sizeof (XBT_EV_DEVICE_DISAPPERED_PAYLOAD);
        strcpy (rem_pl.if_name, ifname);
        strcpy (rem_pl.device_addr, dev_address);
        rem_pl.request_id = req_id;
        if( xbth_send_event(&event) != 0)
        {
            XBT_D_ERROR(("_xbth_send_remove_device_event: event send failed{event.event_id = %d}", event.event_id));
        }
    }

    return 0;
}

uint8_t _xbth_send_adapter_added_event(const char* ifname)
{
    XBT_EV_ADAPTER_STATUS_PAYLOAD   ev_adapter_pl;
    XBT_EVENT   event;
    if (f_xbth_subscribed_events & XBT_EVENT_ADAPTER_CONNECTION_STATUS)
    {
        /* Send Adapter connected notification to application */
        strcpy (ev_adapter_pl.if_name, ifname);
        
        ev_adapter_pl.status = XBT_ADAPTER_CONNECTED;
        event.event_id  = XBT_EVENT_ADAPTER_CONNECTION_STATUS;
        event.payload   =  &ev_adapter_pl;
        event.payload_len = sizeof (XBT_EV_ADAPTER_STATUS_PAYLOAD);
        
        if (xbth_send_event(&event) != 0)
        {
            XBT_D_ERROR(("_xbth_send_adapter_added_event: event send failed{event.event_id = %d}", event.event_id));
        }
    }
    return 0;
}

uint8_t _xbth_send_media_transport_property_change_event(XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD *propertyPayload)
{
    XBT_EVENT event;
    XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD update_pl = {0};

    if (f_xbth_subscribed_events & XBT_EVENT_MEDIA_TRANSPORT_PROPERTY_STATUS)
    {
        event.event_id = XBT_EVENT_MEDIA_TRANSPORT_PROPERTY_STATUS;
        event.payload = &update_pl;
        event.payload_len = sizeof (XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD);
        memcpy(&update_pl, propertyPayload, sizeof(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD));
        if(propertyPayload->deviceinfo)
        {
            /* Client is resposible to free this memory */
            update_pl.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
            if(update_pl.deviceinfo)
                memcpy(update_pl.deviceinfo, propertyPayload->deviceinfo, sizeof(XBT_REMOTE_DEVICE_INFO));
        }
        if( xbth_send_event(&event) == -1) 
        {
            XBT_D_ERROR(("_xbth_send_connected_event: event send failed{event.event_id = %d}", event.event_id));
            if(update_pl.deviceinfo)
                xbth_free(update_pl.deviceinfo);
        }
    }
    return 0;
}

uint8_t _xbth_update_device_gatt_status(XBT_EV_DEVICE_GATT_STATUS_PAYLOAD *gattUUIDPayload)
{
    XBT_EVENT event;
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD gatt_sts_pld = {0};
    XBT_EV_DEVICE_BATTERY_STATUS_PAYLOAD battery_sts_pld = {0};
    int count = 0;
    int strcmp_rslt = 0;

    if(gattUUIDPayload == NULL)
    {
        return 0;
    }

    if(f_xbth_subscribed_events & XBT_EVENT_DEVICE_GATT_PROPERTY_STATUS)
    {
        for(count = 0; count < XBTH_MAX_GATT_UUID_SUPPORT; count++)
        {
            strcmp_s(gattUUIDPayload->uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,f_xbth_uuid_filtered[count].uuid,&strcmp_rslt);
            if(!strcmp_rslt)
            {
                gattUUIDPayload->uuid.resource_for = f_xbth_uuid_filtered[count].resource_for;
                if((gattUUIDPayload->uuid.resource_for == XBT_GATT_RESOURCE_FOR_BATTERY_LEVEL) &&
                    (gattUUIDPayload->uuid.prop_type & XBT_GATT_UUID_PROPERTY_TYPE_VALUE))
                {
                    event.event_id = XBT_EVENT_DEVICE_BATTERY_STATUS;
                    event.payload = &battery_sts_pld;
                    event.payload_len = sizeof(XBT_EV_DEVICE_BATTERY_STATUS_PAYLOAD);
                    if(gattUUIDPayload->deviceinfo)
                    {
                        strcpy_s(battery_sts_pld.dev_addr,XBT_DEVICE_ADDRESS_LENGTH,gattUUIDPayload->deviceinfo->address);
                        battery_sts_pld.battery_percentage = gattUUIDPayload->uuid.uuid_property.value.data[0];
                        /*Client is responsible to free this memory*/
                        battery_sts_pld.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
                        if(battery_sts_pld.deviceinfo)
                        {
                            memcpy_s(battery_sts_pld.deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO),gattUUIDPayload->deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO));
                        }
                    }
                }
                else
                {
                    event.event_id = XBT_EVENT_DEVICE_GATT_PROPERTY_STATUS;
                    event.payload = &gatt_sts_pld;
                    event.payload_len = sizeof(XBT_EV_DEVICE_GATT_STATUS_PAYLOAD);
                    memcpy_s(&gatt_sts_pld,sizeof(XBT_EV_DEVICE_GATT_STATUS_PAYLOAD),gattUUIDPayload,sizeof(XBT_EV_DEVICE_GATT_STATUS_PAYLOAD));

                    if(gattUUIDPayload->deviceinfo)
                    {
                        /*Client is responsible to free this memory*/
                        gatt_sts_pld.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
                        if(gatt_sts_pld.deviceinfo)
                        {
                            memcpy_s(gatt_sts_pld.deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO),gattUUIDPayload->deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO));
                        }
                    }
                }
                XBT_D_INFO(("_xbth_update_device_gatt_status::Sending {0x%x} event, size=%d",event.event_id,event.payload_len));
                if( xbth_send_event(&event) == -1)
                {
                    XBT_D_ERROR(("_xbth_update_device_gatt_status: event send failed{event.event_id = %d}", event.event_id));
                    if(gatt_sts_pld.deviceinfo)
                    {
                        xbth_free(gatt_sts_pld.deviceinfo);
                    }
                    if(battery_sts_pld.deviceinfo)
                    {
                        xbth_free(battery_sts_pld.deviceinfo);
                    }
                }
                break;
            }
        }
    }
    return 0;
}

#endif
