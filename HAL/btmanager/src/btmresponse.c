/*****************************************************************************
 
		  Copyright (c) Synamedia Limited 
   
	  P R O P R I E T A R Y & C O N F I D E N T I A L
   
	  The copyright of this code and related documentation together with
	  any other associated intellectual property rights are vested in
	  Synamedia Limited and may not be used except in accordance with the terms
	  of the licence that you have entered into with Synamedia Limited.
	  Use of this material without an express license from Synamedia Limited
	  shall be an infringement of copyright and any other intellectual
	  property rights that may be incorporated with this material.
 
*******************************************************************************
*                                                                             *
*  Project Name        :  Btmanager                                           *
*  Task/Module Name    :  Bluetooth response module                           *
*  File Name           :  btmresponse.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of btmanager       *
                          response operations                                 *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <poll.h>
#include <string.h> /* memset() */
#include <stdlib.h>

#include "type.h"

#include "ucos.h"
#include "ucos_ii.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "apitype.h"
#include "apidev.h"
#include "apievent.h"
#include "xbt.h"

#include "btmdebug.h"
#include "btmanager.h"
#include "btminit.h"
#include "btmevent.h"
#include "btmappevent.h"
#include "btmadapters.h"

#define BTM_RESPONSE_POLL_SLOTS     2
#define BTM_RESPONSE_FIFO_NAME      "/fifo/btmr_fifo"
#define BTM_RESPONSE_PAYLOAD_BUFFER_SIZE    256


static int f_btmr_wakeup_fd = -1;
static int f_btmr_listen_fd = -1;

void BTMProcessPairingRequest(XBT_EVENT *event);
void BTMProcessPairingStatus(XBT_EVENT *event);
void BTMProcessAdapterConnectionStatus(XBT_EVENT *event);
void BTMProcessDeviceDiscoveryStatus(XBT_EVENT *event);
void BTMProcessConnectionRequest(XBT_EVENT *event);
void BTMProcessDeviceAppeared(XBT_EVENT *event);
void BTMProcessDeviceDisappeared(XBT_EVENT *event);
void BTMProcessPropertyStatus(XBT_EVENT *event);
void BTMProcessMediaTransportPropertyStatus(XBT_EVENT *event);
void BTMProcessBatteryStatus(XBT_EVENT *event);
void BTMProcessRcuOtaDownloadStatus(XBT_EVENT *event);
void BTMProcessDeviceGattPropertyStatus(XBT_EVENT *event);

/******************************************************************************
 * Function:      BTMRCreateFifo()
 * Inputs:        filename, read_fd, write_fd
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   CreateFifo.
 ******************************************************************************/
static STATUS BTMRCreateFifo(char *filename,int *read_fd, int *write_fd)
{
    STATUS status = NOT_OK;

    if (mkfifo((char *)filename, S_IRWXU) == 0)
    {
        *read_fd  = open((char*)filename, O_NONBLOCK|O_RDONLY);
        *write_fd = open((char*)filename, O_WRONLY);

        unlink((char*)filename);
        status = OK;
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Creating FIFO Succeed"));
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Creating FIFO Failed"));
    }

    return status;
}

/******************************************************************************
 * Function:      BTMProcessPairingRequest()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessPairingRequest.
 ******************************************************************************/
void BTMProcessPairingRequest(XBT_EVENT *event)
{
    XBT_EV_USER_REQUEST_PAYLOAD *pl;

    BTM_PL_NOTIFY_PAIRING_REQUEST   req;

    pl = (XBT_EV_USER_REQUEST_PAYLOAD *)event->payload;

    memcpy(&req.req, pl, sizeof(XBT_EV_USER_REQUEST_PAYLOAD));

    OSQEasyPost(
            &req,
            sizeof (BTM_PL_NOTIFY_PAIRING_REQUEST),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_NOTIFY_PAIRING_REQUEST);

}

/******************************************************************************
 * Function:      BTMProcessPairingStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessPairingStatus.
 ******************************************************************************/
void BTMProcessPairingStatus(XBT_EVENT *event)
{
    XBT_EV_PAIRING_STATUS_PAYLOAD *pl;

    BTM_PL_NOTIFY_PAIRING_STATUS status;

    pl = (XBT_EV_PAIRING_STATUS_PAYLOAD *)event->payload;

    memcpy(&status.status, pl, sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD));
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "if_name [%s] status [%d] pairing_req_id [0x%X] req_id [0x%X]", pl->if_name, pl->status, pl->pairing_req_id, pl->request_id));

    OSQEasyPost(
            &status,
            sizeof (BTM_PL_NOTIFY_PAIRING_STATUS),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_NOTIFY_PAIRING_STATUS);

}

/******************************************************************************
 * Function:      BTMProcessPropertyStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessPropertyStatus.
 ******************************************************************************/
void BTMProcessPropertyStatus(XBT_EVENT *event)
{
    BTM_PL_NOTIFY_DEVICE_PROPERTY_STATUS    property = {0};
    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD   *pl;

    pl = (XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD *)event->payload;

    strcpy(property.data.if_name, pl->if_name);
    property.data.property = pl->property;
    property.data.status = pl->status;
    property.data.reason = pl->reason;
    property.data.request_id = pl->request_id;
    property.data.deviceinfo = pl->deviceinfo;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, " pl->if_name = %s, pl->deviceinfo->address = %s, pl->property = %d, pl->status =  %d pl->reason = %d", \
                            pl->if_name,pl->deviceinfo ? pl->deviceinfo->address : "NULL", pl->property, pl->status, pl->reason));

    OSQEasyPost(
           &property,
           sizeof (BTM_PL_NOTIFY_DEVICE_PROPERTY_STATUS),
           BTM_EV_QUEUE,
           DUMMY_TASK,
           DUMMY_TASK,
           BTM_EV_NOTIFY_DEVICE_PROPERTY_STATUS);
}

/******************************************************************************
 * Function:      BTMProcessPropertyStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessPropertyStatus.
 ******************************************************************************/

void BTMProcessMediaTransportPropertyStatus(XBT_EVENT *event)
{
    BTM_PL_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS    property = {0};
    XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD *pl;

    pl = (XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD *)event->payload;

    memcpy(&property.data, pl, sizeof(XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD));
    printf("BTMProcessMediaTransportPropertyStatus::pl->pld.state_payload.state{%s},property.data.pld.state_payload.state{%s}\n",pl->pld.state_payload.state,property.data.pld.state_payload.state);
        OSQEasyPost(
                &property,
                sizeof (BTM_PL_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS),
                BTM_EV_QUEUE,
                DUMMY_TASK,
                DUMMY_TASK,
                BTM_EV_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS);
}

/******************************************************************************
 * Function:      BTMProcessBatteryStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessBatteryStatus.
 ******************************************************************************/

void BTMProcessBatteryStatus(XBT_EVENT *event)
{
    BTM_PL_NOTIFY_DEVICE_BATTERY_STATUS btry_status_pld = {0};
    XBT_EV_DEVICE_BATTERY_STATUS_PAYLOAD *pl;

    pl=(BTM_PL_NOTIFY_DEVICE_BATTERY_STATUS*)event->payload;
    strcpy_s((char*)btry_status_pld.data.dev_addr,XBT_DEVICE_ADDRESS_LENGTH,(const char*)pl->dev_addr);
    btry_status_pld.data.battery_percentage = pl->battery_percentage;
    btry_status_pld.data.deviceinfo = pl->deviceinfo;

    OSQEasyPost(
        &btry_status_pld,
        sizeof (BTM_PL_NOTIFY_DEVICE_BATTERY_STATUS),
        BTM_EV_QUEUE,
        DUMMY_TASK,
        DUMMY_TASK,
        BTM_EV_NOTIFY_BTTERY_STATUS);
}

void BTMProcessRcuOtaDownloadStatus(XBT_EVENT *event)
{
    BTM_PL_NOTIFY_RCU_OTA_DOWNLOAD_STATUS   st_rcu_ota_download_progress           = { 0 };
    XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD      *pst_rcu_ota_download_progress_payload = NULL;

    if(!event)
    {
        return;
    }
    pst_rcu_ota_download_progress_payload                  = (XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD*)event->payload;
    st_rcu_ota_download_progress.data.u32_download_percent = pst_rcu_ota_download_progress_payload->u32_download_percent;
    st_rcu_ota_download_progress.data.i32_status           = pst_rcu_ota_download_progress_payload->i32_status;
    
    strcpy_s((char*)&st_rcu_ota_download_progress.data.au8_dev_addr[0], XBT_DEVICE_ADDRESS_LENGTH, (const char*)&pst_rcu_ota_download_progress_payload->au8_dev_addr[0]);

    OSQEasyPost(
        &st_rcu_ota_download_progress,
        sizeof (BTM_PL_NOTIFY_RCU_OTA_DOWNLOAD_STATUS),
        BTM_EV_QUEUE,
        DUMMY_TASK,
        DUMMY_TASK,
        BTM_EV_NOTIFY_RCU_OTA_DOWNLOAD_STATUS);
}
/******************************************************************************
 * Function:      BTMProcessDeviceGattPropertyStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessDeviceGattPropertyStatus.
 ******************************************************************************/

void BTMProcessDeviceGattPropertyStatus(XBT_EVENT *event)
{
    BTM_PL_NOTIFY_DEVICE_GATT_STATUS    property = {0};
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD *pl;

    if(event == NULL || event->payload == NULL)
    {
        return;
    }

    pl = (XBT_EV_DEVICE_GATT_STATUS_PAYLOAD *)event->payload;

    strcpy_s(property.data.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH, pl->if_name);
    strcpy_s(property.data.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,pl->uuid.gatt_uuid);
    property.data.uuid.resource_for = pl->uuid.resource_for;
    property.data.uuid.uuid_type = pl->uuid.uuid_type;
    property.data.uuid.uuid_property.state = pl->uuid.uuid_property.state;
    property.data.uuid.fd = pl->uuid.fd;
    if(pl->uuid.uuid_type == XBT_GATT_UUID_TYPE_SERVICE)
    {
        property.data.uuid.uuid_property.primary = pl->uuid.uuid_property.primary;
    }
    else
    {
        property.data.uuid.uuid_property.flag = pl->uuid.uuid_property.flag;
        if(pl->uuid.uuid_property.value.len)
        {
            strcpy_s(property.data.uuid.uuid_property.value.data,pl->uuid.uuid_property.value.len,pl->uuid.uuid_property.value.data);
        }
        property.data.uuid.uuid_property.value.len = pl->uuid.uuid_property.value.len;
        property.data.uuid.prop_type = pl->uuid.prop_type;
    }
    property.data.deviceinfo = pl->deviceinfo;

    OSQEasyPost(
            &property,
            sizeof (BTM_PL_NOTIFY_DEVICE_GATT_STATUS),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_NOTIFY_DEVICE_GATT_PROPERTY_STATUS);
}
/******************************************************************************
 * Function:      BTMProcessAdapterConnectionStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessAdapterConnectionStatus.
 ******************************************************************************/
void BTMProcessAdapterConnectionStatus(XBT_EVENT *event)
{
    BTM_PL_ADAPTER_CONNECTION_STATUS    conn;
    XBT_EV_ADAPTER_STATUS_PAYLOAD   *pl;

    pl = (XBT_EV_ADAPTER_STATUS_PAYLOAD *)event->payload;

    conn.connected = (pl->status == XBT_ADAPTER_CONNECTED);
    strcpy(conn.iface, pl->if_name);

    OSQEasyPost(
            &conn,
            sizeof (BTM_PL_ADAPTER_CONNECTION_STATUS),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_ADAPTER_CONNECTION_STATUS);

}

/******************************************************************************
 * Function:      BTMProcessDeviceDiscoveryStatus()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessDeviceDiscoveryStatus.
 ******************************************************************************/
void BTMProcessDeviceDiscoveryStatus(XBT_EVENT *event)
{
    XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD *pl;
    BTM_PL_NOTIFY_SCANNING_STATUS scan_pl;

    pl = (XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD *)event->payload;

    memcpy(&scan_pl.data, pl, sizeof(XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD));
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "if_name [%s] status [%d] num_scanned_devices [%u]", pl->if_name, pl->status, pl->num_scanned_devices));

    OSQEasyPost(
                &scan_pl,
                sizeof (BTM_PL_NOTIFY_SCANNING_STATUS),
                BTM_EV_QUEUE,
                DUMMY_TASK,
                DUMMY_TASK,
                BTM_EV_NOTIFY_SCANNING_STATUS);
}

/******************************************************************************
 * Function:      BTMProcessConnectionRequest()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessConnectionRequest.
 ******************************************************************************/
void BTMProcessConnectionRequest(XBT_EVENT *event)
{

}

/******************************************************************************
 * Function:      BTMProcessDeviceAppeared()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessDeviceAppeared.
 ******************************************************************************/
void BTMProcessDeviceAppeared(XBT_EVENT *event)
{

    XBT_EV_DEVICE_DISCOVERED_PAYLOAD *pl;

    BTM_PL_NOTIFY_DEVICE_APPEARED_DATA  update;

    memset(&update, 0, sizeof(BTM_PL_NOTIFY_DEVICE_APPEARED_DATA));

    pl = (XBT_EV_DEVICE_DISCOVERED_PAYLOAD *)event->payload;

    memcpy(&update.status, pl, sizeof(XBT_EV_DEVICE_DISCOVERED_PAYLOAD));
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "if_name [%s] Paired = [%d]  Name [%s]", pl->if_name, pl->device->paired, pl->device->name));

    OSQEasyPost(
        &update,
        sizeof (BTM_PL_NOTIFY_DEVICE_APPEARED_DATA),
        BTM_EV_QUEUE,
        DUMMY_TASK,
        DUMMY_TASK,
        BTM_EV_NOTIFY_DEVICE_APPEARED);
}

/******************************************************************************
 * Function:      BTMProcessDeviceDisappeared()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessDeviceDisappeared.
 ******************************************************************************/
void BTMProcessDeviceDisappeared(XBT_EVENT *event)
{
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Event ID = %d\n", event->event_id));
    XBT_EV_DEVICE_DISAPPERED_PAYLOAD *pl;

    BTM_PL_NOTIFY_DEVICE_DISAPPEARED_DATA  disappeared_dev;

    memset(&disappeared_dev, 0, sizeof(BTM_PL_NOTIFY_DEVICE_DISAPPEARED_DATA));

    pl = (XBT_EV_DEVICE_DISAPPERED_PAYLOAD *)event->payload;

    memcpy(&disappeared_dev.data, pl, sizeof(XBT_EV_DEVICE_DISAPPERED_PAYLOAD));
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "if_name [%s] Address [%s]", pl->if_name, pl->device_addr));

    OSQEasyPost(
        &disappeared_dev,
        sizeof (BTM_PL_NOTIFY_DEVICE_DISAPPEARED_DATA),
        BTM_EV_QUEUE,
        DUMMY_TASK,
        DUMMY_TASK,
        BTM_EV_NOTIFY_DEVICE_DISAPPEARED);
}

/******************************************************************************
 * Function:      BTMProcessHelperEvent()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMProcessHelperEvent.
 ******************************************************************************/
static void BTMProcessHelperEvent(XBT_EVENT *event)
{
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Event ID = %d\n", event->event_id));
    switch (event->event_id)
    {
        case XBT_EVENT_ADAPTER_CONNECTION_STATUS:
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Event XBT_EVENT_ADAPTER_CONNECTION_STATUS Received"));
            BTMProcessAdapterConnectionStatus(event);
        }
        break;

        case XBT_EVENT_DEVICE_PAIRING_STATUS:
        {
            BTMProcessPairingStatus(event);
        }
        break;
        case XBT_EVENT_DEVICE_DISCOVERY_STATUS:
        {
            BTMProcessDeviceDiscoveryStatus(event);
        }
        break;

        case XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST:
        {
            BTMProcessPairingRequest(event);
        }
        break;

        case XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST:
        {
            BTMProcessConnectionRequest(event);
        }
        break;

        case XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED:
        {
            BTMProcessDeviceAppeared(event);
        }
        break;

        case XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED:
        {
            BTMProcessDeviceDisappeared(event);
        }
        break;

        case XBT_EVENT_DEVICE_PROPERTY_STATUS:
        {
            BTMProcessPropertyStatus(event);
        }
        break;
        case XBT_EVENT_MEDIA_TRANSPORT_PROPERTY_STATUS:
        {
            BTMProcessMediaTransportPropertyStatus(event);
        }
        break;
        case XBT_EVENT_DEVICE_BATTERY_STATUS:
        {
            BTMProcessBatteryStatus(event);
        }
        break;
        case XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS:
        {
            BTMProcessRcuOtaDownloadStatus(event);
        }
        break;
        case XBT_EVENT_DEVICE_GATT_PROPERTY_STATUS:
        {
            BTMProcessDeviceGattPropertyStatus(event);
        }
        break;
        default:
        break;
    }
}

/******************************************************************************
 * Function:      BTMResponseTask()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMResponseTask.
 ******************************************************************************/
void BTMResponseTask(void *data)
{
    int fd;
    int res;
    XBT_EVENT event;
    struct pollfd pollfds[BTM_RESPONSE_POLL_SLOTS];
    UBYTE payload[BTM_RESPONSE_PAYLOAD_BUFFER_SIZE];
    unsigned int no_fd = 0;

    BOOLEAN alive;

    event.payload = &payload;

    fd =(int)data;

    if ((f_btmr_listen_fd == -1) &&(f_btmr_wakeup_fd == -1))
    {
        (void)BTMRCreateFifo(BTM_RESPONSE_FIFO_NAME, &f_btmr_listen_fd, &f_btmr_wakeup_fd);
    }

    pollfds[0].fd = fd;
    pollfds[0].events = POLLIN;
    pollfds[0].revents = 0;
    no_fd++;

    pollfds[1].fd = f_btmr_listen_fd;
    pollfds[1].events = POLLIN;
    pollfds[1].revents = 0;
    no_fd++;

    alive = TRUE;

    while (alive)
    {
        res = poll(pollfds, (nfds_t)no_fd, -1);

        if (res < 0)
        {
            continue;
        }
        else  if (res == 0)
        {
        }
        else
        {
            if ((pollfds[0].revents == POLLIN)&&(pollfds[0].fd==fd))
            {
                if (xbt_get_event(fd, &event) == 0)
                {
                    BTMProcessHelperEvent(&event);
                }
            }
            else if ((pollfds[1].revents == POLLIN)&&(pollfds[1].fd==fd))
            {
                if (read(f_btmr_listen_fd, payload, (size_t)BTM_RESPONSE_PAYLOAD_BUFFER_SIZE) > 0)
                {
                    alive = FALSE;
                }
            }
        }
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Response Task Terminated"));
}

/******************************************************************************
 * Function:      BTMTerminateResponseTask()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMTerminateResponseTask.
 ******************************************************************************/
void BTMTerminateResponseTask(void)
{
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_MILESTONE, "Terminating Response Task"));

    if (f_btmr_wakeup_fd != -1)
    {
        write (f_btmr_wakeup_fd, "T", (size_t)1);
    }
}
