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
*  Task/Module Name    :  Bluetooth dispatcher module                         *
*  File Name           :  btmdispatcher.c                                     *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of btmanager       *
                          dispatcher operations                               *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>

#include "type.h"

#include "ucos.h"
#include "ucos_ii.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "apitype.h"
#include "apidev.h"
#include "xbt.h"

#include "btmdebug.h"
#include "btmanager.h"
#include "btminit.h"
#include "btmevent.h"
#include "btmadapters.h"
#include "btmrdevice.h"
#include "btmhidservice.h"
#include "btmheadset.h"
#include "btmhci.h"
#include "hdiusrio.h"

#define HUMAN_INTERFACE_DEVICE_SERVICE      "00001812-0000-1000-8000-00805f9b34fb"
#define BATTERY_SERVICE                     "0000180f-0000-1000-8000-00805f9b34fb"
#define BTM_A2DP_SOURCE_UUID                "0000110a-0000-1000-8000-00805f9b34fb"

#define BTM_TRANSPORT_PROFILE_STATUS_ACTIVE     "active"
#define BTM_TRANSPORT_PROFILE_STATUS_IDLE    "idle"
#define BTM_TRANSPORT_PROFILE_STATUS_STR_LENGTH 10
#define BTM_A2DP_UUID_MAX_LENGTH            48

typedef struct btmd_event_handler
{
    ULONG event;
    STATUS (*handler)(void *payload);

}BTMD_EVENT_HANDLER;

typedef struct btmd_last_req_handle
{
    uint32_t req_handle;
    char address[BTM_DEVICE_ADDRESS_LENGTH];
}BTMD_LAST_REQ_HANDLE;

static BOOLEAN f_btm_dispatcher_alive = TRUE;
static BTMD_DEV_TYPE remove_all_dev_type = BTMD_DEV_TYPE_UNKNOWN;
static BTMD_LAST_REQ_HANDLE f_btm_last_req_hanlde;

static STATUS BTMStart(void *payload);
static STATUS BTMStop(void *payload);
static STATUS BTMTerminate(void *payload);
static STATUS BTMBringUpAdapter(void *payload);
static STATUS BTMBringDownAdapter(void *payload);
static STATUS BTMGetAdapterInfo(void *payload);
static STATUS BTMSetAdapterProperty(void *payload);
static STATUS BTMSetDiscoveryFilter(void *payload);
static STATUS BTMInitiateScan(void *payload);
static STATUS BTMCancelScan(void *payload);
static STATUS BTMStopScan(void *payload);
static STATUS BTMGetNumDiscoveredDevices(void *payload);
static STATUS BTMGetNumDiscoveredDevicesByDeviceType(void *payload);
static STATUS BTMGetDiscoveredDeviceInfo(void *payload);
static STATUS BTMPlugableDeviceStatus(void *payload);
static STATUS BTMAdapterConnectionStatus(void *payload);
static STATUS BTMAdapterNotificationTimerExpired(void *payload);
static STATUS BTMNotifyPairingRequest(void *payload);
static STATUS BTMNotifyPairingStatus(void *payload);
static STATUS BTMNotifyScanningStatus(void *payload);
static STATUS BTMNotifyDeviceAppeared(void *payload);
static STATUS BTMNotifyDeviceDisappeared(void *payload);
static STATUS BTMSendPassKey(void *payload);
static STATUS BTMSendPincode(void *payload);
static STATUS BTMSendResponse(void *payload);
static STATUS BTMGetRemoteDeviceInfo(void *payload);
static STATUS BTMGetPairedDeviceInfo(void * payload);
static STATUS BTMGetConnectedDeviceInfo(void * payload);
static STATUS BTMAdapterNotificationTimerExpired(void *payload);
static STATUS BTMHIDPathResolutionTimerExpired(void * payload);
static STATUS BTMConnectDevice(void *payload);
static STATUS BTMDisConnectDevice(void *payload);
static STATUS BTMPairDevice(void *payload);
static STATUS BTMCancelPairDevice(void *payload);
static STATUS BTMRemoveRemoteDevice(void *payload);
static STATUS BTMPropertyStatus(void *payload);
static STATUS BTMRemoveAll(void *payload);
static STATUS BTMStartAudioStreamingTimerExpired(void *payload);
static STATUS BTMA2DPConnectionStausTimerExpired(void *payload);
static STATUS BTMMediaTransportPropertyStatus(void *payload);
static STATUS BTMResetLastReqHandle(void *payload);
static STATUS BTMRemoteSWVersion(void *payload);
static STATUS BTMBatteryStatus(void *payload);
static STATUS BTMRcuOtaDownloadStatus(void *payload);
static STATUS BTMRcuOtaStart(void *payload);
static STATUS BTMDeviceGattPropertyStatus(void *payload);
static STATUS BTMClearStorageInfo(void *payload);
static STATUS BTMDeviceGattResourceRelease(void *payload);
static STATUS BTMDeviceGattResourceAcquire(void *payload);

/* Place the event in this list based on its frequency of arising */
static BTMD_EVENT_HANDLER f_btm_dispatcher[] =
{
    {BTM_EV_SET_ADAPTER_PROPERTY, BTMSetAdapterProperty},
    {BTM_EV_NOTIFY_PAIRING_REQUEST, BTMNotifyPairingRequest},
    {BTM_EV_NOTIFY_PAIRING_STATUS, BTMNotifyPairingStatus},
    {BTM_EV_NOTIFY_SCANNING_STATUS, BTMNotifyScanningStatus},
    {BTM_EV_GET_REMOTE_DEVICE_INFO, BTMGetRemoteDeviceInfo},
    {BTM_EV_SEND_PASS_KEY, BTMSendPassKey},
    {BTM_EV_SEND_PINCODE, BTMSendPincode},
    {BTM_EV_SEND_RESPONSE, BTMSendResponse},
    {BTM_EV_GET_DISCOVERED_DEVICE_INFO, BTMGetDiscoveredDeviceInfo},
    {BTM_EV_GET_NUM_DISCOVERED_DEVICES, BTMGetNumDiscoveredDevices},
    {BTM_EV_GET_NUM_DISCOVERED_DEVICES_BY_DEV_TYPE, BTMGetNumDiscoveredDevicesByDeviceType},
    {BTM_EV_GET_PAIRED_DEVICE_INFO, BTMGetPairedDeviceInfo},
    {BTM_EV_GET_CONNECTED_DEVICE_INFO, BTMGetConnectedDeviceInfo},
    {BTM_EV_SET_DISCOVERY_FILTER, BTMSetDiscoveryFilter},
    {BTM_EV_INITIATE_SCAN, BTMInitiateScan},
    {BTM_EV_STOP_SCAN, BTMStopScan},
    {BTM_EV_CANCEL_SCAN, BTMCancelScan},
    {BTM_EV_CONNECT_REMOTE_DEVICE, BTMConnectDevice},
    {BTM_EV_DISCONNECT_REMOTE_DEVICE, BTMDisConnectDevice},
    {BTM_EV_PAIR_REMOTE_DEVICE, BTMPairDevice},
    {BTM_EV_CANCEL_PAIRING, BTMCancelPairDevice},
    {BTM_EV_REMOVE_REMOTE_DEVICE, BTMRemoveRemoteDevice},
    {BTM_EV_GET_ADAPTER_INFO, BTMGetAdapterInfo},
    {BTM_EV_BRING_UP_ADAPTER, BTMBringUpAdapter},
    {BTM_EV_BRING_DOWN_ADAPTER, BTMBringDownAdapter},
    {BTM_EV_PLUGABLE_DEVICE_STATUS, BTMPlugableDeviceStatus},
    {BTM_EV_ADAPTER_CONNECTION_STATUS, BTMAdapterConnectionStatus},
    {BTM_EV_NOTIFY_DEVICE_APPEARED, BTMNotifyDeviceAppeared},
    {BTM_EV_NOTIFY_DEVICE_DISAPPEARED, BTMNotifyDeviceDisappeared},
    {BTM_EV_DEVICE_NOTIFICATION_TIMER_EXPIRED, BTMAdapterNotificationTimerExpired},
    {BTM_EV_HID_PATH_RESOLUTION_TIMER_EXPIRED, BTMHIDPathResolutionTimerExpired},
    {BTM_EV_NOTIFY_DEVICE_PROPERTY_STATUS, BTMPropertyStatus},
    {BTM_EV_REMOVE_ALL, BTMRemoveAll},
    {BTM_EV_AUDIO_STREAMING_TIMER_EXPIRED, BTMStartAudioStreamingTimerExpired},
    {BTM_EV_A2DP_CONNECTION_TIMER_EXPIRED, BTMA2DPConnectionStausTimerExpired},
    {BTM_EV_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS,BTMMediaTransportPropertyStatus},
    {BTM_EV_RESET_LAST_REQUEST_HANDLE,BTMResetLastReqHandle},
    {BTM_EV_NOTIFY_BTTERY_STATUS,BTMBatteryStatus},
    {BTM_EV_NOTIFY_RCU_OTA_DOWNLOAD_STATUS,BTMRcuOtaDownloadStatus},
    {BTM_EV_START_RCU_OTA,BTMRcuOtaStart},
    {BTM_EV_NOTIFY_DEVICE_GATT_PROPERTY_STATUS,BTMDeviceGattPropertyStatus},
    {BTM_EV_DEVICE_GATT_RELEASE,BTMDeviceGattResourceRelease},
    {BTM_EV_DEVICE_GATT_RESOURCE_ACQUIRE,BTMDeviceGattResourceAcquire},
    {BTM_EV_START, BTMStart},
    {BTM_EV_STOP, BTMStop},
    {BTM_EV_TERMINATE, BTMTerminate},
    {BTM_EV_GET_REMOTE_SW_VERSION,BTMRemoteSWVersion},
    {BTM_EV_CLEAR_STORAGE,BTMClearStorageInfo},
    {0 , NULL}
};

/******************************************************************************
 * Function:      BTMRegisterEventhandler()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRegisterEventhandler.
 ******************************************************************************/
STATUS BTMRegisterEventhandler(NotificationEventhandler clbk)
{
    BTMRD_RegisterEventhandler(clbk);
    return OK;
}

/******************************************************************************
 * Function:      BTMDispatcherTask()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   DispatcherTask.
 ******************************************************************************/
void BTMDispatcherTask(void *data)
{
    BTMD_EVENT_HANDLER *h;
    BTM_PL_RESPONSE ret_pl;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS ret_status;

    BTMInitAdapters();

    /* Enter an endless loop */
    while (f_btm_dispatcher_alive)
    {
        msg = OSQPend(BTM_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;

            /* set handler location and find the event handler if possible */
            h = f_btm_dispatcher;

            ret_status = NOT_OK;

            while(h->handler)
            {
                if (event == h->event)  /* found handler */
                {
                    ret_status = (*h->handler)(payload);
                    break; /* from while loop */
                }
                else
                {
                    h++; /* try next handler */
                }
            }

            /* If using a pending mailbox then get the function status and */
            /* return it to the APPLICATION */
            if (msg->mailbox)
            {
                ret_pl.status = ret_status;
                OSSyncResponse(&ret_pl, sizeof(ret_pl), msg->mailbox,
                                DUMMY_TASK, DUMMY_TASK, BTM_EV_RESPONSE, msg->mb_count);
            }
            /* Free the messagebuffer if there is a message */
            if (msg)
            {
                OSFreeMsgBuffer(msg);
            }
        }
    }
}

/******************************************************************************
 * Function:      BTMTerminateDispatcherTask()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   TerminateDispatcherTask.
 ******************************************************************************/
void BTMTerminateDispatcherTask(void)
{
    ULONG   ret_ev;
    BTM_PL_RESPONSE response;

    OSQEasyPostSyncTimeout(
                NULL,
                0,
                BTM_EV_QUEUE,
                DUMMY_TASK,
                DUMMY_TASK,
                BTM_EV_TERMINATE,
                &ret_ev,
                &response,
                sizeof (BTM_PL_RESPONSE),
                OS_NO_TIMEOUT);
}

/******************************************************************************
 * Function:      BTMTerminate()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMTerminate.
 ******************************************************************************/
static STATUS BTMTerminate(void *payload)
{
    payload = payload;

    f_btm_dispatcher_alive = FALSE;
    return OK;
}

/******************************************************************************
 * Function:      BTMGetAdapterInfo()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetAdapterInfo.
 ******************************************************************************/
static STATUS BTMGetAdapterInfo(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_ADAPTER_INFO *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_GET_ADAPTER_INFO *)payload;

    if (BTMGetAdapterIFace(pl->adapter_id,iface) == OK)
    {
        if (xbt_get_adapter_info(iface, (XBT_ADAPTER_INFO *)pl->info)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMNotifyPairingRequest()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   NotifyPairingRequest.
 ******************************************************************************/
static STATUS BTMNotifyPairingRequest(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_NOTIFY_PAIRING_REQUEST *pReq;

    pReq = (BTM_PL_NOTIFY_PAIRING_REQUEST *)payload;

#if 0
    if (req->req.request != XBT_REQUEST_CANCELATION)
#endif
    {
        status = BTMRD_ProcessPairingRequest(&(pReq->req));
    }
#if 0
    else
    {
        status = BTMRD_ProcessCancelRequest(req);
    }
#endif

    return status;
}

/******************************************************************************
 * Function:      BTMNotifyPairingStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   NotifyPairingStatus.
 ******************************************************************************/
static STATUS BTMNotifyPairingStatus(void *payload)
{
    BTM_PL_NOTIFY_PAIRING_STATUS *pl;
    STATUS status;

    pl = (BTM_PL_NOTIFY_PAIRING_STATUS *)payload;

    status = BTMRD_ProcessPairingStatus(&pl->status);

    return status;
}

/******************************************************************************
 * Function:      BTMNotifyScanningStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   NotifyScanningStatus.
 ******************************************************************************/
static STATUS BTMNotifyScanningStatus(void *payload)
{
    BTM_PL_NOTIFY_SCANNING_STATUS *pl;
    STATUS status;

    pl = (BTM_PL_NOTIFY_SCANNING_STATUS *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMNotifyScanningStatus: if_name [%s] status [%d]  num_scanned_devices [%d]", pl->data.if_name, pl->data.status, pl->data.num_scanned_devices));

    status = BTMRD_ProcessScanningStatus(&pl->data);

    return status;
}

/******************************************************************************
 * Function:      BTMNotifyDeviceDiscoveryUpdateStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   NotifyDeviceDiscoveryUpdateStatus.
 ******************************************************************************/
static STATUS BTMNotifyDeviceAppeared(void *payload)
{
    BTM_PL_NOTIFY_DEVICE_APPEARED_DATA *pl;
    STATUS status;

    pl = (BTM_PL_NOTIFY_DEVICE_APPEARED_DATA *)payload;

    status = BTMRD_ProcessDeviceAppeared(&pl->status);

    if(pl->status.device)
        free(pl->status.device);

    return status;
}

/******************************************************************************
 * Function:      BTMNotifyDeviceDisappearStatus()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMNotifyDeviceDisappearStatus.
 ******************************************************************************/
static STATUS BTMNotifyDeviceDisappeared(void *payload)
{
    BTM_PL_NOTIFY_DEVICE_DISAPPEARED_DATA *pl;
    XBT_SCAN_RESULT scanRslt = {0};
    uint16_t num_devices  = 0;
    UBYTE index = 0, dev_found = FALSE;
    uint32_t req_id = 0;
    STATUS status;

    pl = (BTM_PL_NOTIFY_DEVICE_DISAPPEARED_DATA *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "request_id = %d device_addr = %s remove_all_dev_type = %d", pl->data.request_id, pl->data.device_addr, remove_all_dev_type));

    if( pl->data.request_id != XBT_REQUEST_ID_INVALID )
    {
        status = BTMRD_ProcessDeviceDisappeared(&pl->data);
    }

    /* If remove_all_dev_type is not UNKNOWN, remove devices one by one. If none of the devices are available or
        all devices got removed means send removed_all notification to AppEngine to start discovery */
    if(remove_all_dev_type != BTMD_DEV_TYPE_UNKNOWN)
    {
        if (xbt_get_num_scan_result_entries(pl->data.if_name, &num_devices)== 0)
        {
            status = OK;
        }

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMNotifyDeviceDisappeared: num_devices = %d", num_devices));

        if(num_devices)
        {
            for(index = 0; index < num_devices; ++index)
            {
                memset(&scanRslt, 0x0, sizeof(scanRslt));
                if (xbt_retrieve_scan_results(pl->data.if_name, (uint16_t)index, &scanRslt)== 0)
                {
                    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMNotifyDeviceDisappeared: index = %d scanRslt.name = %s", index, scanRslt.name));
                    if(remove_all_dev_type == BTMD_DEV_TYPE_RCU && (BTMRDVerifyRcuByName(scanRslt.name) == OK))
                    {
                        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMNotifyDeviceDisappeared: RCU found {name = %s addr = %s paired = %d}", scanRslt.name, scanRslt.address, scanRslt.paired));
                        if(scanRslt.paired)
                        {
                            xbt_disconnect_remote_device(pl->data.if_name, scanRslt.address, &req_id);
                            BTMHIDDeviceDisconnect(scanRslt.address);
                            BTMHIDDeviceReset();
                        }
                        dev_found = TRUE;
                        break;
                    }
                }
            }
        }

        if(dev_found == TRUE)
        {
            if (xbt_remove_remote_device(pl->data.if_name, scanRslt.address)== 0)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "RCU not found{Can start scan}"));
            status = BTMRD_ProcessRemoveAll();
            remove_all_dev_type = BTMD_DEV_TYPE_UNKNOWN;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMSetAdapterProperty()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SetAdapterProperty.
 ******************************************************************************/
static STATUS BTMSetAdapterProperty(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_SET_ADAPTER_PROPERTY *pl = (BTM_PL_SET_ADAPTER_PROPERTY *)payload;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    XBT_PROPERTY_VAL val;

    memcpy (&val, &pl->val, sizeof (XBT_PROPERTY_VAL));

    if (BTMGetAdapterIFace(pl->adapter_id,iface) == OK)
    {
        if (xbt_set_adapter_property(iface, (XBT_ADAPTOR_PROPERTY)pl->property, val)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMSetDiscoveryFilter()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Setting discovery filter.
 ******************************************************************************/
static STATUS BTMSetDiscoveryFilter(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_DISCOVERY_FILTER *pl;
    XBT_SCAN_FILTER filter = {0};
    UBYTE count;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_DISCOVERY_FILTER *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMSetDiscoveryFilter: Setting discovery filter"));

    memset(&filter, 0x0, sizeof(XBT_SCAN_FILTER));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        filter.filter_by = pl->filter.filter_by;
        for(count = 0; count < BTM_MAX_SERVICE_FILTERS; ++count)
        {
            strcpy((char*)filter.uuids[count], (const char*)pl->filter.uuids[count]);
        }
        filter.rssi = pl->filter.rssi;
        filter.pathloss = pl->filter.pathloss;
        strcpy((char*)filter.transport, (const char*)pl->filter.transport);
        if (xbt_set_device_discovery_filter(iface, &filter)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMInitiateScan()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   InitiateScan.
 ******************************************************************************/
static STATUS BTMInitiateScan(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_INITIATE_SCAN *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_INITIATE_SCAN *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMInitiateScan: Calling start scan"));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_start_remote_device_discovery(iface)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMStopScan()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   StopScan.
 ******************************************************************************/
static STATUS BTMStopScan(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_STOP_SCAN *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_STOP_SCAN *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMStopScan: Calling stop scan"));

    remove_all_dev_type = BTMD_DEV_TYPE_UNKNOWN;

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_stop_remote_device_discovery(iface)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMConnectDevice()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Connect Device.
 ******************************************************************************/
static STATUS BTMConnectDevice(void *payload)
{
    BTM_PL_CONNECT_REMOTE_DEVICE *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    STATUS  status;
    uint32_t req_id = 0;

    pl = (BTM_PL_CONNECT_REMOTE_DEVICE*)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMConnectDevice: address = %s", pl->addr));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_connect_remote_device((const XBT_ADAPTER_IFACE)iface, (char*)pl->addr,&req_id)== 0)
        {
            strcpy(f_btm_last_req_hanlde.address, (char*)pl->addr);
            f_btm_last_req_hanlde.req_handle = req_id;
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMDisConnectDevice()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   DisconnectDevice.
 ******************************************************************************/
static STATUS BTMDisConnectDevice(void *payload)
{
    BTM_PL_DISCONNECT_REMOTE_DEVICE *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    STATUS  status;
    uint32_t req_id = 0;

    pl = (BTM_PL_DISCONNECT_REMOTE_DEVICE*)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMDisConnectDevice: address = %s", pl->addr));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_get_remote_device_info(iface, pl->addr, &device_info)== 0)
        {
            /* if the device icon is audio-card and then check the device class also */
            if(!(strcmp(device_info.icon,BTM_HEADSET_ICON)) && (BTMRDCheckHeadsetByClass(device_info.dev_class) == OK ))
            {
                status = BTMStopAudioStreaming((char*)pl->addr);
            }
        }
        if (xbt_disconnect_remote_device((const XBT_ADAPTER_IFACE)iface, (char*)pl->addr,&req_id)== 0)
        {
            strcpy(f_btm_last_req_hanlde.address, (char*)pl->addr);
            f_btm_last_req_hanlde.req_handle = req_id;
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMPairDevice()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   PairDevice.
 ******************************************************************************/
static STATUS BTMPairDevice(void *payload)
{
    BTM_PL_PAIR_REMOTE_DEVICE *pair;
    STATUS  status;
    pair = (BTM_PL_PAIR_REMOTE_DEVICE *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMPairDevice: address = %s", pair->addr));

    status = BTMRD_PairRemoteDevice(pair);

    return status;
}

/******************************************************************************
 * Function:      BTMCancelPairDevice()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   CancelPairDevice.
 ******************************************************************************/
static STATUS BTMCancelPairDevice(void *payload)
{
    BTM_PL_CANCEL_PAIRING *dev;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    STATUS status = NOT_OK;

    dev = (BTM_PL_CANCEL_PAIRING *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMCancelPairDevice: address = %s", dev->addr));

    if (BTMGetAdapterIFace(dev->adapter_id, iface) == OK)
    {
        if (xbt_cancel_pair_remote_device(iface, dev->addr)== 0)
        {
            status = OK;
        }
    }

    return status;
}
/******************************************************************************
 * Function:      BTMCancelScan()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   CancelScan.
 ******************************************************************************/
static STATUS BTMCancelScan(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_STOP_SCAN *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_STOP_SCAN *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMCancelScan: Cancelling scan..."));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_cancel_remote_device_discovery(iface)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMGetNumDiscoveredDevices()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetNumDiscoveredDevices.
 ******************************************************************************/
static STATUS BTMGetNumDiscoveredDevices(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_NUM_DISCOVERED_DEVICES *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_GET_NUM_DISCOVERED_DEVICES *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetNumDiscoveredDevices: get num devices"));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_get_num_scan_result_entries(iface, pl->num_devices)== 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetNumDiscoveredDevices: devices = %d", *pl->num_devices));
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMGetNumDiscoveredDevicesByDeviceType()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetNumDiscoveredDevices based on type.
 ******************************************************************************/
static STATUS BTMGetNumDiscoveredDevicesByDeviceType(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_NUM_DISCOVERED_DEVICES_BY_DEVICE_TYPE *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    USHORT num_devices = 0;
    XBT_SCAN_RESULT scanRslt = {0};
    USHORT index, num_of_rcu = 0, num_of_headset = 0;

    pl = (BTM_PL_GET_NUM_DISCOVERED_DEVICES_BY_DEVICE_TYPE *)payload;
    *pl->num_devices = 0; //for safety

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetNumDiscoveredDevicesByDeviceType: device_type = %d", pl->device_type));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_get_num_scan_result_entries(iface, &num_devices)== 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetNumDiscoveredDevicesByDeviceType: Total devices = %d", num_devices));
            status = OK;
            if(!num_devices)
            {
                *pl->num_devices = 0;
            }
            else if(pl->device_type == BTMD_DEV_TYPE_RCU)
            {
                for(index = 0; index < num_devices; ++index)
                {
                    memset(&scanRslt, 0x0, sizeof(scanRslt));
                    if (xbt_retrieve_scan_results(iface, (uint16_t)index, &scanRslt)== 0)
                    {
                        if(BTMRDVerifyRcuByName(scanRslt.name) == OK)
                        {
                            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetNumDiscoveredDevicesByDeviceType: RCU found {name = %s addr = %s}", scanRslt.name, scanRslt.address));
                            ++num_of_rcu;
                        }
                    }
                }
                *pl->num_devices = num_of_rcu;
            }
            else if(pl->device_type == BTMD_DEV_TYPE_HEADSET)
            {
                for(index = 0; index < num_devices; ++index)
                {
                    memset(&scanRslt, 0x0, sizeof(scanRslt));
                    if (xbt_retrieve_scan_results(iface, (uint16_t)index, &scanRslt)== 0)
                    {
                        if(!(strcmp(scanRslt.icon,BTM_HEADSET_ICON)) && BTMRDCheckHeadsetByClass(scanRslt.dev_class) == OK)
                        {
                            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetNumDiscoveredDevicesByDeviceType: Headset found {name = %s addr = %s}", scanRslt.name, scanRslt.address));
                            ++num_of_headset;
                        }
                    }
                }
                *pl->num_devices = num_of_headset;
            }
            else
            {
                *pl->num_devices = num_devices;
            }
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMGetDiscoveredDeviceInfo()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetDiscoveredDeviceInfo.
 ******************************************************************************/
static STATUS BTMGetDiscoveredDeviceInfo(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_DISCOVERED_DEVICE_INFO *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_SCAN_RESULT scanRslt = {0};

    pl = (BTM_PL_GET_DISCOVERED_DEVICE_INFO *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetDiscoveredDeviceInfo: indx = %d", pl->indx));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_retrieve_scan_results(iface, (uint16_t)pl->indx, &scanRslt)== 0)
        {
            strcpy((char*)pl->scan_result->address,(const char*)scanRslt.address);
            strcpy((char*)pl->scan_result->name,(const char*)scanRslt.name);
            strcpy((char*)pl->scan_result->friendly_name,(const char*)scanRslt.friendly_name);
            BTMRDFilterHeadsetIcon(scanRslt.icon,scanRslt.dev_class,(char*)pl->scan_result->icon);
            BTMRDConvertAppearanceValue(scanRslt.appearance,scanRslt.num_services,scanRslt.services,scanRslt.name,(char*)pl->scan_result->appearance);

            pl->scan_result->dev_class = scanRslt.dev_class;
            pl->scan_result->rssi = scanRslt.rssi;
            pl->scan_result->paired = scanRslt.paired;
            pl->scan_result->connected = scanRslt.connected;
            pl->scan_result->legacy_pairing = scanRslt.legacy_pairing;
            pl->scan_result->broadcaster = scanRslt.broadcaster;
            pl->scan_result->servicesresolved = scanRslt.servicesresolved;
            pl->scan_result->num_services = scanRslt.num_services;
            memcpy(pl->scan_result->services,scanRslt.services,sizeof(scanRslt.services));
            status = OK;
        }
        pl->scan_result->battery_percentage = 0;
        if(xbt_get_remote_device_BatteryPercentage(iface,scanRslt.address,&scanRslt.battery_percentage)==0)
        {
            pl->scan_result->battery_percentage=scanRslt.battery_percentage;
        }
    }


    return status;
}

/******************************************************************************
 * Function:      BTMGetRemoteDeviceInfo()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetRemoteDeviceInfo.
 ******************************************************************************/
static STATUS BTMGetRemoteDeviceInfo(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_REMOTE_DEVICE_INFO *pl;
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_GET_REMOTE_DEVICE_INFO *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetRemoteDeviceInfo: addr = %s", pl->addr));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_get_remote_device_info(iface, pl->addr, &device_info)== 0)
        {
            strcpy((char*)pl->info->address,(const char*)device_info.address);
            strcpy((char*)pl->info->name,(const char*)device_info.name);
            strcpy((char*)pl->info->friendly_name,(const char*)device_info.friendly_name);
            BTMRDFilterHeadsetIcon(device_info.icon,device_info.dev_class,(char*)pl->info->icon);
            BTMRDConvertAppearanceValue(device_info.appearance,device_info.num_services,device_info.services,device_info.name,(char*)pl->info->appearance);
 
            pl->info->dev_class = device_info.dev_class;
            pl->info->vendor = device_info.vendor;
            pl->info->vendor_source = device_info.vendor_source;
            pl->info->product = device_info.product;
            pl->info->version = device_info.version;
            pl->info->paired = device_info.paired;
            pl->info->connected = device_info.connected;
            pl->info->legacy_pairing = device_info.legacy_pairing;
            pl->info->trusted = device_info.trusted;
            pl->info->blocked = device_info.blocked;
            pl->info->servicesresolved = device_info.servicesresolved;
            pl->info->num_services = device_info.num_services;
            memcpy(pl->info->services,device_info.services,sizeof(device_info.services));
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMGetPairedDeviceInfo()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetPairedDeviceInfo.
 ******************************************************************************/
static STATUS BTMGetPairedDeviceInfo(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_PAIRED_DEVICE_INFO *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_GET_PAIRED_DEVICE_INFO *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetPairedDeviceInfo: get paired devices"));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_get_paired_devices(iface, (XBT_REMOTE_DEVICE*)pl->address_list, pl->num_paired_devices)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMGetConnectedDeviceInfo()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetConnectedDeviceInfo.
 ******************************************************************************/
static STATUS BTMGetConnectedDeviceInfo(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_CONNECTED_DEVICE_INFO *pl;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    pl = (BTM_PL_GET_CONNECTED_DEVICE_INFO *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetConnectedDeviceInfo: get connected devices"));

    if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
    {
        if (xbt_get_connected_devices(iface, (XBT_REMOTE_DEVICE*)pl->address_list, pl->num_connected_devices)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMSendPassKey()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMSendPassKey.
 ******************************************************************************/
static STATUS BTMSendPassKey(void *payload)
{
     BTM_PL_SEND_PASS_KEY *pass;

    pass = (BTM_PL_SEND_PASS_KEY *)payload;

    return BTMRD_SendPasskey(pass);
}

/******************************************************************************
 * Function:      BTMSendPincode()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SendPincode.
 ******************************************************************************/
static STATUS BTMSendPincode(void *payload)
{
    BTM_PL_SEND_PINCODE *pin;

    pin = (BTM_PL_SEND_PINCODE *)payload;

    return BTMRD_SendPincode(pin);
}

/******************************************************************************
 * Function:      BTMSendResponse()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMSendResponse.
 ******************************************************************************/
static STATUS BTMSendResponse(void *payload)
{
    BTM_PL_SEND_RESPONSE *resp;

    resp = (BTM_PL_SEND_RESPONSE *)payload;

    return BTMRD_SendResponse(resp);
}

/******************************************************************************
 * Function:      BTMBringUpAdapter()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMBringUpAdapter.
 ******************************************************************************/
static STATUS BTMBringUpAdapter(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_BRING_UP_ADAPTER *up;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    up = (BTM_PL_BRING_UP_ADAPTER *)payload;

    if (BTMGetAdapterIFace(up->adapter_id,iface) == OK)
    {
        if (xbt_start_adapter(iface) == 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMBringDownAdapter()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMBringDownAdapter.
 ******************************************************************************/
static STATUS BTMBringDownAdapter(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_BRING_DOWN_ADAPTER *down;
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    down = (BTM_PL_BRING_DOWN_ADAPTER *)payload;

    if (BTMGetAdapterIFace(down->adapter_id,iface) == OK)
    {
        if (xbt_stop_adapter(iface) == 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMStart()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMStart.
 ******************************************************************************/
static STATUS BTMStart(void *payload)
{
    STATUS status = NOT_OK;
    XBT_SETUP setup;

    payload = payload;

    setup.io_method = XBT_IO_CAPS_DISPLAY_YES_NO;

    if (xbt_start(&setup) == 0)
    {
        status = OK;
    }

    return status;
}

/******************************************************************************
 * Function:      BTMStop()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMStop.
 ******************************************************************************/
static STATUS BTMStop(void *payload)
{
    STATUS status = NOT_OK;

    payload = payload;

    if (xbt_stop() == 0)
    {
        status = OK;
    }

    return status;
}

/******************************************************************************
 * Function:      BTMPlugableDeviceStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMPlugableDeviceStatus.
 ******************************************************************************/
static STATUS BTMPlugableDeviceStatus(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_PLUGABLE_DEVICE_STATUS *pl;

    pl = (BTM_PL_PLUGABLE_DEVICE_STATUS *)payload;

    status = BTMHandlePlugableDeviceStatus(&pl->pnp_dev_status);

    return status;
}

/******************************************************************************
 * Function:      BTMAdapterConnectionStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMAdapterConnectionStatus.
 ******************************************************************************/
static STATUS BTMAdapterConnectionStatus(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_ADAPTER_CONNECTION_STATUS *pl;

    pl = (BTM_PL_ADAPTER_CONNECTION_STATUS *)payload;

    BTMChangeLinkPolicyAndLinkMode((const char*)pl->iface);

    status = BTMHandleAdapterConnectionStatus(pl);

    return status;
}

/******************************************************************************
 * Function:      BTMAdapterNotificationTimerExpired()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMAdapterNotificationTimerExpired.
 ******************************************************************************/
static STATUS BTMAdapterNotificationTimerExpired(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_DEVICE_NOTIFICATION_TIMER_EXPIRED *pl;

    pl = (BTM_PL_DEVICE_NOTIFICATION_TIMER_EXPIRED *)payload;

    status = BTMHandleAdapterTimerExpired(pl->timer_id, pl->user_data);

    return status;
}

/******************************************************************************
 * Function:      BTMHIDPathResolutionTimerExpired()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMHIDPathResolutionTimerExpired.
 ******************************************************************************/
static STATUS BTMHIDPathResolutionTimerExpired(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_HID_PATH_RESOLUTION_TIMER_EXPIRED *pl;

    pl = (BTM_PL_HID_PATH_RESOLUTION_TIMER_EXPIRED *)payload;

    status = BTMHandleHIDPathResolutionTimerExpired(pl->timer_id, pl->user_data);

    return status;
}

/******************************************************************************
 * Function:      BTMRemoveRemoteDevice()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRemoveRemoteDevice.
 ******************************************************************************/
static STATUS BTMRemoveRemoteDevice(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_REMOVE_REMOTE_DEVICE *pl;
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    uint32_t req_id = 0;
    int count;

    pl = (BTM_PL_REMOVE_REMOTE_DEVICE *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRemoveRemoteDevice: addr = %s", pl->addr));

    if (BTMGetAdapterIFace(pl->adapter_id,(char*)iface) == OK)
    {
        if (xbt_get_remote_device_info(iface, pl->addr, &device_info)== 0 && device_info.paired )
        {
            for(count = 0; count < device_info.num_services; ++count )
            {
                if(strcmp(device_info.services[count], HUMAN_INTERFACE_DEVICE_SERVICE) == 0)
                {
                    xbt_disconnect_remote_device(iface, pl->addr, &req_id);
                    BTMHIDDeviceDisconnect(pl->addr);
                    BTMHIDDeviceReset();
                }
                else if(strcmp(device_info.services[count], BATTERY_SERVICE) == 0)
                {
                    //To do the implementation here.
                }
            }
        }

        if (xbt_remove_remote_device(
        		iface,
        		pl->addr)== 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMPropertyStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMPropertyStatus.
 ******************************************************************************/
static STATUS BTMPropertyStatus(void *payload)
{
    STATUS status = OK;
    BTM_PL_NOTIFY_DEVICE_PROPERTY_STATUS *pl;
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    BTMD_DEV_TYPE device = BTMD_DEV_TYPE_UNKNOWN;

    pl = (BTM_PL_NOTIFY_DEVICE_PROPERTY_STATUS *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMPropertyStatus: property [%d]  status [%d] request_id [%d]", pl->data.property, pl->data.status, pl->data.request_id));

    if(pl->data.deviceinfo)
    {
        memcpy(&device_info, pl->data.deviceinfo, sizeof(XBT_REMOTE_DEVICE_INFO));
        free(pl->data.deviceinfo);
    }

    do
    {
        if(BTMRDVerifyRcuByName(device_info.name)==OK)
        {
            device = BTMD_DEV_TYPE_RCU;
        }
        else if(!(strcmp(device_info.icon,BTM_HEADSET_ICON)) && \
                    BTMRDCheckHeadsetByClass(device_info.dev_class) == OK)
        {
            device = BTMD_DEV_TYPE_HEADSET;
        }
        else
        {
            device = BTMD_DEV_TYPE_UNKNOWN;
        }

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMPropertyStatus: device [%d] address [%s]  paired [%d] connected [%d]  service_resolved [%d]", device, device_info.address ,device_info.paired, device_info.connected, device_info.servicesresolved));

        switch(pl->data.property)
        {
            case XBT_REMOTE_DEV_PROPERTY_PAIRED:
            {
                if (pl->data.request_id != XBT_REQUEST_ID_INVALID)
                {
                    XBT_EV_PAIRING_STATUS_PAYLOAD pairingStatus;
                    strcpy(pairingStatus.if_name, pl->data.if_name);
                    pairingStatus.device_info = &device_info;
                    pairingStatus.request_id = pl->data.request_id;
                    pairingStatus.status = device_info.paired ? XBT_PAIRING_STATUS_SUCCEED : pl->data.reason;
                    status = BTMRD_ProcessPairingStatus(&pairingStatus);
                }

                if(device == BTMD_DEV_TYPE_RCU)
                {
                    if(device_info.paired && device_info.servicesresolved && device_info.connected)
                    {
                        BTMHIDDeviceConnect(device_info.address);
                    }
                }
            }
                break;

            case XBT_REMOTE_DEV_PROPERTY_SERVICES:
            {
                if(device == BTMD_DEV_TYPE_RCU)
                {
                    if(device_info.paired && device_info.servicesresolved  && device_info.connected)
                    {
                        BTMHIDDeviceConnect(device_info.address);
                    }
                }
                status = BTMRD_ProcessServiceResolved(&device_info,device_info.servicesresolved);
            }
                break;

            case XBT_REMOTE_DEV_PROPERTY_CONNECTED:
            {
                XBT_REMOTE_DEVICE connected_remote_dev[XBT_MAX_CONNECTED_DEVICES_PER_ADAPTER];
                USHORT num_of_connected_devices = XBT_MAX_CONNECTED_DEVICES_PER_ADAPTER;
                BOOLEAN led_state;
                XBT_EV_CONNECTION_STATUS_PAYLOAD connect_status;
                connect_status.request_id = pl->data.request_id;
                connect_status.connect_sta = pl->data.status;

                if(device == BTMD_DEV_TYPE_RCU)
                {

#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
                    if(device_info.paired && device_info.connected)
                    {
                        BTMHIDDeviceConnect(device_info.address);
                    }
                    if(pl->data.status == XBT_CONNECTION_STATUS_DISCONNECTED)
                    {
                        BTMHIDDeviceDisconnect(device_info.address);
                        BTMHIDDeviceReset();
                    }
#else
                    if(device_info.paired && device_info.connected && device_info.servicesresolved)
                    {
                        BTMHIDDeviceConnect(device_info.address);
                    }
#endif
                status = BTMRD_ProcessConnectStatus(&connect_status, &device_info);
                }
                else if(device == BTMD_DEV_TYPE_HEADSET)
                {
                    if(pl->data.status == XBT_CONNECTION_STATUS_CONNECTED) //Connected
                    {
                        if(device_info.paired)
                        {
                            if(!device_info.trusted)
                            {
                                XBT_PROPERTY_VAL propVal;
                                propVal.val_bool = 1;
                                xbt_set_remote_device_property(pl->data.if_name,device_info.address,XBT_REMOTE_DEV_PROPERTY_TRUSTED,propVal);
                            }
                            status = BTMRD_ProcessConnectStatus(&connect_status, &device_info);
                        }
                    }
                    else
                    {
                        status = BTMRD_ProcessConnectStatus(&connect_status, &device_info);
                    }
                }
                xbt_get_connected_devices(pl->data.if_name, connected_remote_dev, &num_of_connected_devices);
                led_state = num_of_connected_devices > 0 ? TRUE : FALSE;
                HDIActivateFrontPanelLED(PRIVATE_LED_2,led_state);
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "num_devices  = %d LED = %d", num_of_connected_devices, led_state));
            }
                break;
            default:
                status = NOT_OK;
                break;
        }
    }while(0);

    return status;
}

/******************************************************************************
 * Function:      BTMMediaTransportPropertyStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMPropertyStatus.
 ******************************************************************************/
static STATUS BTMMediaTransportPropertyStatus(void *payload)
{
    STATUS status = OK;
    BTM_PL_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS *pl;
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    BTMD_DEV_TYPE device = BTMD_DEV_TYPE_UNKNOWN;

    pl = (BTM_PL_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS *)payload;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMMediaTransportPropertyStatus: property [%d] ", pl->data.property));
    if(pl->data.deviceinfo)
    {
        memcpy(&device_info, pl->data.deviceinfo, sizeof(XBT_REMOTE_DEVICE_INFO));
        free(pl->data.deviceinfo);
    }
	
    do
    {
        if(!(strcmp(device_info.icon,BTM_HEADSET_ICON)) && \
                    BTMRDCheckHeadsetByClass(device_info.dev_class) == OK)
        {
            device = BTMD_DEV_TYPE_HEADSET;
        }
        else
        {
            device = BTMD_DEV_TYPE_UNKNOWN;
        }

        switch(pl->data.property)
        {
            case XBT_MEDIA_TRANSPORT_PROPERTY_STATE:
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMMediaTransportPropertyStatus: state [%s] req_handle [%d] ", \
                                        pl->data.pld.state_payload.state, f_btm_last_req_hanlde.req_handle));

                if((device == BTMD_DEV_TYPE_HEADSET) &&
                    (strcmp(pl->data.pld.state_payload.state,BTM_TRANSPORT_PROFILE_STATUS_ACTIVE)==0))
                {
                    status = BTMStartAudioStreaming(device_info.address);
                    BTMRD_ProcessMediaTransportStatus(device_info.address, BTM_DEVICE_MEDIA_TRANSPORT_STATUS_ACTIVE);
                }
                else if((device == BTMD_DEV_TYPE_HEADSET) && \
                    (strcmp(pl->data.pld.state_payload.state,BTM_TRANSPORT_PROFILE_STATUS_IDLE)==0))
                {
                    status = BTMStopAudioStreaming(device_info.address);
                    BTMRD_ProcessMediaTransportStatus(device_info.address, BTM_DEVICE_MEDIA_TRANSPORT_STATUS_IDLE);
                }
                break;
            default:
                break;
        }
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      BTMRemoveAll()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRemoveAll.
 ******************************************************************************/
STATUS BTMRemoveAll(void *payload)
{
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    BTM_PL_REMOVE_ALL* pl = (BTM_PL_REMOVE_ALL*)(payload);
    XBT_SCAN_RESULT scanRslt = {0};
    uint16_t num_devices  = 0;
    UBYTE index = 0, dev_found = FALSE;
    uint32_t req_id = 0;
    STATUS status = OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRemoveAll: remove_all_dev_type = %d pl->dev_type = %d", remove_all_dev_type, pl->dev_type));

    remove_all_dev_type = pl->dev_type;

    /* If remove_all_dev_type is not UNKNOWN, remove devices one by one. If none of the devices are available or
        all devices got removed means send removed_all notification to AppEngine to start discovery */
    if(remove_all_dev_type != BTMD_DEV_TYPE_UNKNOWN)
    {
        if (BTMGetAdapterIFace(pl->adapter_id, iface) == OK)
        {
            if (xbt_get_num_scan_result_entries(iface, &num_devices)== 0)
            {
                status = OK;
            }
        }

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRemoveAll: num_devices = %d", num_devices));

        if(num_devices)
        {
            for(index = 0; index < num_devices; ++index)
            {
                memset(&scanRslt, 0x0, sizeof(scanRslt));
                if (xbt_retrieve_scan_results(iface, (uint16_t)index, &scanRslt)== 0)
                {
                    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRemoveAll: index = %d scanRslt.name = %s", index, scanRslt.name));
                    if(remove_all_dev_type == BTMD_DEV_TYPE_RCU && (BTMRDVerifyRcuByName(scanRslt.name) == OK) )
                    {
                            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRemoveAll: RCU found {name = %s addr = %s paired = %d}", scanRslt.name, scanRslt.address, scanRslt.paired));
                            if(scanRslt.paired)
                            {
                                xbt_disconnect_remote_device(iface, scanRslt.address,&req_id);
                                BTMHIDDeviceDisconnect(scanRslt.address);
                                BTMHIDDeviceReset();
                            }
                            dev_found = TRUE;
                            break;
                    }
                }
            }
        }

        if(dev_found == TRUE)
        {
            if (xbt_remove_remote_device(iface, scanRslt.address)== 0)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "RCU not found{Can start scan}"));
            status = BTMRD_ProcessRemoveAll();
            remove_all_dev_type = BTMD_DEV_TYPE_UNKNOWN;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMStartAudioStreamingTimerExpired()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMStartAudioStreamingTimerExpired.
 ******************************************************************************/
STATUS BTMStartAudioStreamingTimerExpired(void *payload)
{
    STATUS status;

    BTM_PL_AUDIO_STREAMING_TIMER_EXPIRED *pl = (BTM_PL_AUDIO_STREAMING_TIMER_EXPIRED*)(payload);

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "{Timer msg} trying to start streaming "));

    status = BTMStartAudioStreamingForTimerReq((const char*)pl->addr);

    return status;
}

static STATUS BTMA2DPConnectionStausTimerExpired(void *payload)
{
    STATUS status = OK;
    int result;
    uint32_t con_req_id = 0;
    BTM_PL_AUDIO_A2DP_CONN_TIMER_EXPIRED *pl = (BTM_PL_AUDIO_A2DP_CONN_TIMER_EXPIRED*)(payload);
    char profile_uuid[BTM_A2DP_UUID_MAX_LENGTH] = {0};
    char profile_status[BTM_TRANSPORT_PROFILE_STATUS_STR_LENGTH];

    result = xbt_get_media_transport_profile_remote_device(pl->ifName,pl->addr,profile_uuid,profile_status);
    if((result == 0 ) && (strcmp(profile_uuid,BTM_A2DP_SOURCE_UUID)== 0))
    {
        if(strcmp(profile_status,BTM_TRANSPORT_PROFILE_STATUS_ACTIVE)==0)
        {
            BTMStartAudioStreaming(pl->addr);
        }
    }
    else
    {
        if(pl->req_id == XBT_REQUEST_ID_INVALID)
        {
            /*This case is for auto connect, some Headset device's A2DP profile does not get activated
            * during auto connect, for those device, middleware attempt explicit connect to activate its
            * a2dp profile.
            */
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "on timer expired, Requesting for connect "));
            xbt_connect_remote_device(pl->ifName, pl->addr,&con_req_id);
        }
    }
    return status;
}

/******************************************************************************
 * Function:      BTMResetLastReqHandle()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Reset last request handle.
 ******************************************************************************/
STATUS BTMResetLastReqHandle(void *payload)
{
    BTM_PL_RESET_LAST_REQUEST_HANDLE * pl = (BTM_PL_RESET_LAST_REQUEST_HANDLE*)(payload);

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Reset Handle {addr = %s}", pl->addr));

    memset(&f_btm_last_req_hanlde.address, 0x0, BTM_DEVICE_ADDRESS_LENGTH);
    f_btm_last_req_hanlde.req_handle = XBT_REQUEST_ID_INVALID;

    return OK;
}

/******************************************************************************
 * Function:      BTMRemoteSWVersion()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetRemoteDeviceInfo.
 ******************************************************************************/

static STATUS BTMRemoteSWVersion(void *payload)
{

        STATUS status = NOT_OK;
        BTM_PL_GET_REMOTE_SW_VERSION *pl;
        XBT_RCU_SOFTWARE_VERSION_INFO sw_version = {0};

        pl = (BTM_PL_GET_REMOTE_SW_VERSION *)payload;

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetDiscoveredDeviceInfo: address = %s", pl->remote_addr));

        if(xbt_rcu_get_device_swversion(pl->remote_addr ,sw_version.rcu_software_version)==0)
        {
            status = OK;
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetDiscoveredDeviceInfo: version = %s", sw_version.rcu_software_version));
        }
        memcpy_s(pl->version->rcu_software_version,XBT_RCU_SOFTWARE_VERSION_LENGTH,sw_version.rcu_software_version,sizeof(sw_version.rcu_software_version));
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMGetDiscoveredDeviceInfo: pl_version = %s", pl->version->rcu_software_version));
        return status;


}

/******************************************************************************
 * Function:      BTMBatteryStatus()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Process Battery Status Notification.
 ******************************************************************************/
static STATUS BTMBatteryStatus(void *payload)
{
    STATUS status = OK;
    BTM_PL_NOTIFY_DEVICE_BATTERY_STATUS *pl;
    XBT_REMOTE_DEVICE_INFO   xbt_device_info = {0};
    uint8_t btry_percnt = 0;
    pl = (BTM_PL_NOTIFY_DEVICE_BATTERY_STATUS *)payload;
    if(pl->data.deviceinfo)
    {
        memcpy_s(&xbt_device_info,sizeof(XBT_REMOTE_DEVICE_INFO),pl->data.deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO));
        free(pl->data.deviceinfo);
    }
    btry_percnt= pl->data.battery_percentage;
    status = BTMRD_ProcessDeviceBatteryStatus(&xbt_device_info,btry_percnt);
    return status;
}

/******************************************************************************
 * Function:      BTMRcuOtaDownloadProgress()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Process RCU OTA Download progress.
 ******************************************************************************/
static STATUS BTMRcuOtaDownloadStatus(void *payload)
{
    STATUS                                 status = OK;
    BTM_PL_NOTIFY_RCU_OTA_DOWNLOAD_STATUS *pst_rcu_ota_download_status = (BTM_PL_NOTIFY_RCU_OTA_DOWNLOAD_STATUS*)payload;

    if(!pst_rcu_ota_download_status)
    {
        return NOT_OK;
    }
    status = BTMRD_ProcessRcuOtaDownloadStatus(&pst_rcu_ota_download_status->data);

    return status;
}

static STATUS BTMRcuOtaStart(void *payload)
{
    STATUS               status = OK;
    BTM_PL_START_RCU_OTA *pst_start_rcu_ota_data = (BTM_PL_START_RCU_OTA*)payload;

    if(!pst_start_rcu_ota_data)
    {
        return NOT_OK;
    }
    status =  BTMRD_ProcessRcuOta(pst_start_rcu_ota_data);

    return status;
}

static STATUS BTMDeviceGattPropertyStatus(void *payload)
{
    STATUS status = OK;
    BTM_PL_NOTIFY_DEVICE_GATT_STATUS *pl = (BTM_PL_NOTIFY_DEVICE_GATT_STATUS*)(payload);
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    XBT_GATT_UUID xbt_uuid = {0};

    if( pl && pl->data.deviceinfo)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMDeviceGattPropertyStatus:for Device {%s}, GattUUID {%s} State {%d} ", pl->data.deviceinfo->address,pl->data.uuid.gatt_uuid,pl->data.uuid.uuid_property.state));
        memcpy_s(&device_info,sizeof(XBT_REMOTE_DEVICE_INFO), pl->data.deviceinfo, sizeof(XBT_REMOTE_DEVICE_INFO));
        free(pl->data.deviceinfo);
        pl->data.deviceinfo = NULL;
        strcpy_s(xbt_uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,pl->data.uuid.gatt_uuid);
        xbt_uuid.fd = pl->data.uuid.fd;
        xbt_uuid.uuid_property.state = pl->data.uuid.uuid_property.state;
        xbt_uuid.uuid_type = pl->data.uuid.uuid_type;
        if(pl->data.uuid.uuid_type == XBT_GATT_UUID_TYPE_SERVICE)
        {
            xbt_uuid.uuid_property.primary = pl->data.uuid.uuid_property.primary;
        }
        else
        {
            xbt_uuid.uuid_property.flag = pl->data.uuid.uuid_property.flag;
            if(pl->data.uuid.uuid_property.value.len)
            {
                strcpy_s(xbt_uuid.uuid_property.value.data,pl->data.uuid.uuid_property.value.len,pl->data.uuid.uuid_property.value.data);
            }
            xbt_uuid.uuid_property.value.len= pl->data.uuid.uuid_property.value.len;
            xbt_uuid.prop_type = pl->data.uuid.prop_type;
        }
        xbt_uuid.resource_for = pl->data.uuid.resource_for;
        status = BTMRD_ProcessDeviceGattStatus(&device_info,&xbt_uuid);
    }
    return status;
}
static STATUS BTMDeviceGattResourceAcquire(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_DEVICE_GATT_STATUS *pl = (BTM_PL_DEVICE_GATT_STATUS*)(payload);
    char device_addr[XBT_DEVICE_ADDRESS_LENGTH]={0};
    char iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_GATT_UUID xbt_uuid = {0};
    int acquired_fd = -1;
    uint16_t acquired_mtu = 0;
    int ret_val = -1;
    do
    {
        if(pl == NULL)
        {
            break;
        }
        if(BTMGetAdapterIFace(0, iface) != OK)
        {
            break;
        }
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMDeviceGattResourceAcquire::dev={%s},dev_type={%d},uuid={%s},uuid_state={%d},resouce_for={%d},uuid_fd={%d}",
            pl->dev_addr,pl->device_type,pl->uuid,pl->uuid_prop.uuid_state,pl->resource_type,pl->uuid_fd));
        if(pl->device_type == BTMD_DEV_TYPE_RCU)
        {
            strcpy_s(device_addr,XBT_DEVICE_ADDRESS_LENGTH,pl->dev_addr);
            strcpy_s(xbt_uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,pl->uuid);
            xbt_uuid.fd = pl->uuid_fd;
            xbt_uuid.resource_for = pl->resource_type;
            xbt_uuid.uuid_property.state = pl->uuid_prop.uuid_state;
            xbt_uuid.uuid_type = pl->uuid_type;
            switch(xbt_uuid.uuid_type)
            {
                case XBT_GATT_UUID_TYPE_SERVICE:
                    xbt_uuid.uuid_property.primary = pl->uuid_prop.primary;
                    if(xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_ADDED)
                    {
                        /*This case is for  OMNI RCU sdk on MTK stack.
                        * Once MTK stack is ready with multi-client Gatt events ,
                        * OMNI lib can be registered with the  connected RCU 
                        * This case is not valid for any RCU vendor on Bluez stack 
                        * As of today there is no usecase to handle XBT_GATT_UUID_TYPE_SERVICE
                        * for Bluez and also the respective uuid shall be matched 
                        * in RCU sdk before processing. 
                        */
                        if(0 == xbt_rcu_ota_register_device(device_addr, &xbt_uuid))
                        {
                            status = OK;
                        }
                    }
                    break;
                case XBT_GATT_UUID_TYPE_CHARACTERISTIC:
                    xbt_uuid.uuid_property.flag = pl->uuid_prop.flag;
                    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE,"BTMDeviceGattResourceAcquire::dev={%s},uuid={%s},uuid_state={%d},uuid_flag={0x%x}",
                        device_addr,xbt_uuid.gatt_uuid,xbt_uuid.uuid_property.state,xbt_uuid.uuid_property.flag));

                    if((xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_ADDED) ||
                       (xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_STOP_NOTIFY) ||
                       (xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED) ||
                       (xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_STOP_WRITE_ACQUIRED))
                    {
                        /* Once an UUID is added, acquire the UUID and get the corresponding fd.
                        * This architecture is compliant with Bluez stack
                        */
                        if(xbt_uuid.uuid_property.flag & XBT_GATT_UUID_FLAG_NOTIFY)
                        {
                            if((xbt_uuid.resource_for == XBT_GATT_RESOURCE_FOR_BATTERY_LEVEL) &&
                                (xbt_uuid.uuid_property.flag & (XBT_GATT_UUID_FLAG_NOTIFY | XBT_GATT_UUID_FLAG_READ)))
                            {
                                if(0 == xbt_start_notify(iface,device_addr,xbt_uuid.gatt_uuid))
                                {
                                    status = OK;
                                }
                            }
                            else
                            {
                                ret_val = xbt_acquire_remote_fd(iface,device_addr,xbt_uuid.gatt_uuid,&acquired_fd,&acquired_mtu);
                                if(ret_val != -1 && acquired_fd !=1)
                                {
                                    status = OK;
                                }
                            }
                        }
                        if(xbt_uuid.uuid_property.flag & XBT_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE)
                        {
                            ret_val = xbt_acquire_remote_write_fd(iface,device_addr, xbt_uuid.gatt_uuid,&acquired_fd,&acquired_mtu);
                            if(ret_val != -1 && acquired_fd !=1)
                            {
                                status = OK;
                            }
                        }
                    }
                    if(((xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_NOTIFY_ACUIRED) ||
                        (xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_WRITE_ACQUIRED)) &&
                        (xbt_uuid.resource_for == XBT_GATT_RESOURCE_FOR_OTA) &&
                        (xbt_uuid.fd != 0 ))
                    {
                        /*Once Read and Write UUID has been acquired and respective fd 
                        *is available, UUID can be monitored to srart the data transfer process.
                        *This architecture is compliant with Bluez stack.
                        */
                        if(0 == xbt_rcu_ota_register_device(device_addr, &xbt_uuid))
                        {
                            status = OK;
                        }
                    }
                    if((xbt_uuid.uuid_property.state == XBT_GATT_UUID_STATE_NOTIFYING) &&
                        (xbt_uuid.resource_for == XBT_GATT_RESOURCE_FOR_BATTERY_LEVEL))
                    {
                        /*Battery level notification shall be received from bluez
                        *through "property-change" signal.
                        */
                        status = OK;
                    }
                    break;
                case XBT_GATT_UUID_TYPE_DESCRIPTOR:
                    break;
                default:
                    break;
            }
        }
    }while(0);
    return status;
}

static STATUS BTMDeviceGattResourceRelease(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_DEVICE_GATT_RELEASE *pl = (BTM_PL_DEVICE_GATT_RELEASE*)(payload);
    XBT_REMOTE_DEVICE_INFO   device_info = {0};
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    BTMD_DEV_TYPE device = BTMD_DEV_TYPE_UNKNOWN;
    UBYTE   appearance[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
    int32_t str_cmp_result = 0;

    do
    {
        if(BTMGetAdapterIFace(0, iface) != OK)
        {
            break;
        }
        if( xbt_get_remote_device_info(iface, (char*)pl->au8_device_addr, &device_info) != 0 )
        {
            break;
        }
        BTMRDConvertAppearanceValue(device_info.appearance,device_info.num_services,
            device_info.services,device_info.name,(char*)appearance);
        strcmp_s((char*)BTM_RCU_APPEARANCE_TYPE,BTM_DEVICE_APPEARANCE_NAME_LENGTH, 
            (char*)appearance,&str_cmp_result);
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMDeviceGattResourceRelease:for Device {%s}, DeviceType {%d} Resource to be Released {%d} ", device_info.address,device,pl->resource_type));
        if(!str_cmp_result)
        {
            device = BTMD_DEV_TYPE_RCU;
        }
        if(device == BTMD_DEV_TYPE_RCU && pl->resource_type == BTM_GATT_RESOURCE_TYPE_OTA)
        {
            if (xbt_rcu_ota_close_session(device_info.address) != 0)
            {
                break;
            }
        }
        if(device == BTMD_DEV_TYPE_RCU && pl->resource_type == BTM_GATT_RESOURCE_TYPE_BATTERY_LEVEL)
        {
            if(pl->uuid_state == BTM_DEVICE_GATT_UUID_STATE_NOTIFYING)
            {
                if(xbt_stop_notify_fd(iface,pl->au8_device_addr,pl->uuid) != 0)
                {
                    break;
                }
            }
        }
        status = OK;
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      BTMClearStorageInfo()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS : 
 * Description:   This API shall clear all the data from STB ble storage path.
 *                API fails If its not able to delete the storage info
 *                API return Success if its able to delete the storage info.
 ******************************************************************************/
static STATUS BTMClearStorageInfo(void *payload)
{
    STATUS status = NOT_OK;
    BTM_PL_CLEAR_STORAGE *data;
    data = (BTM_PL_CLEAR_STORAGE*)payload;
    status = BTMRD_ClearBluetoothStorage((const char*)data->storage);
    return status;
}

