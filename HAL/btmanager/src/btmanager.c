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
*  Task/Module Name    :  Bluetooth Manager module                            *
*  File Name           :  btmanager.c                                         *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of btmanager       *
                          operations                                          *
*                                                                             *
*                                                                             *
******************************************************************************/


#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <string.h>

#include "type.h"

#include "ucos.h"
#include "ucos_ii.h"

#include "apitype.h"
#include "apidev.h"
#include "xbt.h"
#include "safe_lib.h"
#include "btmdebug.h"
#include "btmanager.h"
#include "btminit.h"
#include "btmevent.h"
#include "btmadapters.h"
#include "btmhidservice.h"

#define BTM_BT_HELPER_PRIORITY  14


#ifdef ENABLE_BTM_DEBUG
UBYTE g_btm_comp_id;
#endif /*ENABLE_BTM_DEBUG*/



static int  f_btm_xbt_event_fd = -1;
static BOOLEAN  f_btm_init = FALSE;
static void *f_btm_queue[BTM_DISPATCHER_QUEUE_SIZE];
OS_EVENT *BTM_EV_QUEUE;

static void *f_btmrd_queue[BTM_PAIRING_QUEUE_SIZE];
OS_EVENT *BTMRD_EV_QUEUE;

/******************************************************************************
 * Function:      BTM_RegisterEventHandlerClbk()
 * Inputs:        clbk
 * Ouputs:        None
 * Returns:       STATUS
 * Description:  Register event handler callback.
 ******************************************************************************/
STATUS BTM_RegisterEventHandlerClbk(NotificationEventhandler clbk)
{
    STATUS status = OK;

    BTMRegisterEventhandler(clbk);

    return status;
}

/******************************************************************************
 * Function:      BTM_Terminate()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_Terminate
 ******************************************************************************/
STATUS BTM_Terminate(void)
{
    f_btm_init = FALSE;
    APISetBluetoothNotificationStatus(f_btm_init);
    BTMTerminateResponseTask();

    BTMTerminateDispatcherTask();

    xbt_close_event_queue(f_btm_xbt_event_fd);
    f_btm_xbt_event_fd = -1;

    xbt_terminate();
    return OK;
}

/******************************************************************************
 * Function:      BTM_Initialise()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_Initialise.
 ******************************************************************************/
STATUS BTM_Initialise(void)
{
    STATUS status = NOT_OK;
    uint32_t helper_events;
    pthread_t thread_id;

#ifdef ENABLE_BTM_DEBUG
    /* Register the component for debug */
    APIRegisterCompXDebug(
            "BTM",
            &g_btm_comp_id,
            (UBYTE)TRUE,
            EXTRA_DBG,
            NULL,
            NULL);
#endif /*ENABLE_BTM_DEBUG*/
 
    fflush(stdout);
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));
    do
    {
        /* Initialise bt helper component */
        if (xbt_initialise(BTM_BT_HELPER_PRIORITY) != 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Init Bt Helper Failed"));
            break;
        }

        /* Open Bt Helper Event Queue */
        if (xbt_open_event_queue(&f_btm_xbt_event_fd) != 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Opening Bt Helper Event Queue Failed"));
            break;
        }
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Event FD %d", f_btm_xbt_event_fd));
        /* Subscribe for Bt Helper Events */
        helper_events = (XBT_EVENT_ADAPTER_CONNECTION_STATUS
                            | XBT_EVENT_DEVICE_DISCOVERY_STATUS
                            | XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST
                            | XBT_EVENT_DEVICE_PAIRING_STATUS
                            | XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST
                            | XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED
                            | XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED
                            | XBT_EVENT_DEVICE_PROPERTY_STATUS
                            | XBT_EVENT_MEDIA_TRANSPORT_PROPERTY_STATUS
                            | XBT_EVENT_DEVICE_BATTERY_STATUS
                            | XBT_EVENT_DEVICE_GATT_PROPERTY_STATUS
                            | XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS);

        if (xbt_subscribe_events(f_btm_xbt_event_fd, helper_events) != 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Subscribing to Bt Helper Events Failed"));
            break;
        }

        /* Create BTM Event Queue */
        if (BTM_EV_QUEUE == NULL)
        {
            BTM_EV_QUEUE  = OSQCreate(f_btm_queue, (UBYTE)BTM_DISPATCHER_QUEUE_SIZE);

            if (BTM_EV_QUEUE == NULL)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Creating Dispatcher Message Queue Failed"));
                break;
            }
        }

        /* Create BTM Event Queue */
        if (BTMRD_EV_QUEUE == NULL)
        {
            BTMRD_EV_QUEUE  = OSQCreate(f_btmrd_queue, (UBYTE)BTM_PAIRING_QUEUE_SIZE);

            if (BTMRD_EV_QUEUE == NULL)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Creating Pairing Message Queue Failed"));
                break;
            }
        }


        /* Create Dispatcher Task */
        if (OSTaskCreate(
                    BTMPairingTask,
                    &thread_id,
                    (UBYTE)BTM_PAIRING_TASK_PRIORITY,
                    NULL,
                    NULL,
                    (USHORT)BTM_PAIRING_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Creating Dispatcher Task Failed"));
            break;
        }


        /* Create Dispatcher Task */
        if (OSTaskCreate(
                    BTMDispatcherTask,
                    &thread_id,
                    (UBYTE)BTM_DISPATCHER_TASK_PRIORITY,
                    NULL,
                    NULL,
                    (USHORT)BTM_DISPATCHER_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Creating Dispatcher Task Failed"));
            break;
        }

        /* Create Response Task */
        if (OSTaskCreate(
                    BTMResponseTask,
                    &thread_id,
                    (UBYTE)BTM_RESPONSE_TASK_PRIORITY,
                    (void *)f_btm_xbt_event_fd,
                    NULL,
                    (USHORT)BTM_RESPONSE_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "Creating Response Task Failed"));
            break;
        }

        status = OK;        
        f_btm_init = TRUE;
        APISetBluetoothNotificationStatus(f_btm_init);

        BTMHIDDeviceReset();

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_MILESTONE, "BTManager Initialised"));
    }while(0);

    if (status != OK)
    {
        (void)BTM_Terminate();
    }

    return status;
}

/******************************************************************************
 * Function:      BTM_Start()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start BT Manager.
 ******************************************************************************/
STATUS BTM_Start(void)
{
    STATUS status = NOT_OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        if (OSQEasyPost(
                    NULL,
                    (UBYTE)0,
                    BTM_EV_QUEUE,
                    (UBYTE)DUMMY_TASK,
                    (UBYTE)DUMMY_TASK,
                    (ULONG)BTM_EV_START) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Start Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));
    return status;
}

/******************************************************************************
 * Function:      BTM_Stop()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_Stop
 ******************************************************************************/
STATUS BTM_Stop(void)
{
    STATUS status = NOT_OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        if (OSQEasyPost(
                    NULL,
                    0,
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_STOP) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Stop Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_StartAdapter()
 * Inputs:        adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start Adapter.
 ******************************************************************************/
STATUS BTM_StartAdapter(BTM_ADAPTER_ID adapter_id)
{
    STATUS status = NOT_OK;
    BTM_PL_BRING_UP_ADAPTER bring;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        bring.adapter_id = adapter_id;

        if (OSQEasyPost(
                    &bring,
                    sizeof(BTM_PL_BRING_UP_ADAPTER),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_BRING_UP_ADAPTER) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Bring Up Adapter Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_StopAdapter()
 * Inputs:        adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_StopAdapter
 ******************************************************************************/
STATUS BTM_StopAdapter(BTM_ADAPTER_ID adapter_id)
{
    STATUS status = NOT_OK;
    BTM_PL_BRING_DOWN_ADAPTER down;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        down.adapter_id = adapter_id;

        if (OSQEasyPost(
                    &down,
                    sizeof(BTM_PL_BRING_DOWN_ADAPTER),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_BRING_DOWN_ADAPTER) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Bring Up Adapter Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetAdapterInfo()
 * Inputs:        adapter_id, adapter_info
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_GetAdapterInfo
 ******************************************************************************/
STATUS BTM_GetAdapterInfo(BTM_ADAPTER_ID adapter_id,
                           BTM_ADAPTER_INFO *adapter_info)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_ADAPTER_INFO pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.info = adapter_info;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_ADAPTER_INFO),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_ADAPTER_INFO,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT)== OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Get Adapter Info Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_SetAdapterProperty()
 * Inputs:        adapter_id, property, val
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_SetAdapterProperty
 ******************************************************************************/
STATUS BTM_SetAdapterProperty(BTM_ADAPTER_ID adapter_id,
                               BTM_ADAPTOR_PROPERTY property,
                               BTM_PROPERTY_VAL val)
{
    STATUS status = NOT_OK;
    BTM_PL_SET_ADAPTER_PROPERTY pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.property = property;
        pl.val = val;

        if (OSQEasyPostSyncTimeout(
                &pl,
                sizeof (BTM_PL_SET_ADAPTER_PROPERTY),
                BTM_EV_QUEUE,
                DUMMY_TASK,
                DUMMY_TASK,
                BTM_EV_SET_ADAPTER_PROPERTY,
                &ret_ev,
                &resp,
                sizeof(BTM_PL_RESPONSE),
                OS_NO_TIMEOUT)== OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Set Adapter Property Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_SetDiscoveryFilter()
 * Inputs:        adapter_id,filter
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_SetDiscoveryFilter
 ******************************************************************************/
STATUS BTM_SetDiscoveryFilter(BTM_ADAPTER_ID adapter_id, BTM_SCAN_FILTER *filter)
{
    STATUS status = NOT_OK;
    BTM_PL_DISCOVERY_FILTER filterPayload;
    int index;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    memset(&filterPayload,0,sizeof(BTM_PL_DISCOVERY_FILTER));

    if (f_btm_init == TRUE)
    {
        filterPayload.adapter_id = adapter_id;
        filterPayload.filter.filter_by = filter->filter_by;
        for(index = 0; index < BTM_MAX_SERVICE_FILTERS; ++index)
        {
            strcpy((char*)filterPayload.filter.uuids[index], (const char*)filter->uuids[index]);
        }
        filterPayload.filter.rssi = filter->rssi;
        filterPayload.filter.pathloss = filter->pathloss;
        strcpy((char*)filterPayload.filter.transport, (const char*)filter->transport);
        if (OSQEasyPost(
                    &filterPayload,
                    sizeof(BTM_PL_DISCOVERY_FILTER),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_SET_DISCOVERY_FILTER) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Discovery Filter Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_InitiateRemoteDeviceDiscovery()
 * Inputs:        adapter_id, filter
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_InitiateRemoteDeviceDiscovery
 ******************************************************************************/
STATUS BTM_InitiateRemoteDeviceDiscovery(BTM_ADAPTER_ID adapter_id)
{
    STATUS status = NOT_OK;
    BTM_PL_INITIATE_SCAN scan;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    memset(&scan,0,sizeof(BTM_PL_INITIATE_SCAN));

    if (f_btm_init == TRUE)
    {
        scan.adapter_id = adapter_id;
        if (OSQEasyPost(
                    &scan,
                    sizeof(BTM_PL_INITIATE_SCAN),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_INITIATE_SCAN) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Initiate Scan Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_StopRemoteDeviceDiscovery()
 * Inputs:        adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_StopRemoteDeviceDiscovery
 ******************************************************************************/
STATUS BTM_StopRemoteDeviceDiscovery(BTM_ADAPTER_ID adapter_id)
{
    STATUS status = NOT_OK;
    BTM_PL_STOP_SCAN stop;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        stop.adapter_id = adapter_id;

        if (OSQEasyPost(
                    &stop,
                    sizeof(BTM_PL_STOP_SCAN),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_STOP_SCAN) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Stop Scan Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_CancelRemoteDeviceDiscovery()
 * Inputs:        adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_CancelRemoteDeviceDiscovery
 ******************************************************************************/
STATUS BTM_CancelRemoteDeviceDiscovery(BTM_ADAPTER_ID adapter_id)
{
    STATUS status = NOT_OK;
    BTM_PL_CANCEL_SCAN cancel;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        cancel.adapter_id = adapter_id;

        if (OSQEasyPost(
                    &cancel,
                    sizeof(BTM_PL_CANCEL_SCAN),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_CANCEL_SCAN) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Cancel Scan Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetNumberOfDiscoveredDevicesByDeviceType()
 * Inputs:        adapter_id, num_entries, device_type
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_GetNumberOfDiscoveredDevicesByDeviceType
 ******************************************************************************/
STATUS BTM_GetNumberOfDiscoveredDevicesByDeviceType(BTM_ADAPTER_ID adapter_id, BTMD_DEV_TYPE device_type,
                                        USHORT * const num_entries)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_NUM_DISCOVERED_DEVICES_BY_DEVICE_TYPE pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.num_devices  = num_entries;
        pl.device_type = device_type;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_NUM_DISCOVERED_DEVICES_BY_DEVICE_TYPE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_NUM_DISCOVERED_DEVICES_BY_DEV_TYPE,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Get no of device is Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetNumberOfDiscoveredDevices()
 * Inputs:        adapter_id, num_entries
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_GetNumberOfDiscoveredDevices
 ******************************************************************************/
STATUS BTM_GetNumberOfDiscoveredDevices(BTM_ADAPTER_ID adapter_id,
                                        USHORT * const num_entries)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_NUM_DISCOVERED_DEVICES pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.num_devices  = num_entries;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_NUM_DISCOVERED_DEVICES),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_NUM_DISCOVERED_DEVICES,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Cancel Scan Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetDiscoveredDeviceInfo()
 * Inputs:        adapter_id, indx, scan_result
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_GetDiscoveredDeviceInfo
 ******************************************************************************/
STATUS BTM_GetDiscoveredDeviceInfo(BTM_ADAPTER_ID adapter_id,
                                USHORT indx,
                                BTM_SCAN_RESULT *scan_result)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_DISCOVERED_DEVICE_INFO pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.indx = indx;
        pl.scan_result = scan_result;
        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_DISCOVERED_DEVICE_INFO),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_DISCOVERED_DEVICE_INFO,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Get Scan Dev Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_PlugableDeviceStatus()
 * Inputs:        pnp_dev_status
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_PlugableDeviceStatus
 ******************************************************************************/
void BTM_PlugableDeviceStatus(PL_PNP_DEVICE_STATUS_EX *pnp_dev_status)
{
    BTM_PL_PLUGABLE_DEVICE_STATUS pl;

    if (f_btm_init == TRUE)
    {
        pl.pnp_dev_status = *pnp_dev_status;
        if (OSQEasyPost(
                    &pl,
                    sizeof(BTM_PL_PLUGABLE_DEVICE_STATUS),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_PLUGABLE_DEVICE_STATUS) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting BTM_EV_PLUGABLE_DEVICE_STATUS Event Failed"));
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Posted BTM_EV_PLUGABLE_DEVICE_STATUS"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));
}

/******************************************************************************
 * Function:      BTM_GetRemoteDeviceInfo()
 * Inputs:        adapter_id, remote_address, device_info
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetRemoteDeviceInfo
 ******************************************************************************/
STATUS BTM_GetRemoteDeviceInfo(BTM_ADAPTER_ID adapter_id,
                                char *remote_address,
                               BTM_REMOTE_DEVICE_INFO   *device_info)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_REMOTE_DEVICE_INFO pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.addr = remote_address;
        pl.info = device_info;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_REMOTE_DEVICE_INFO),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_REMOTE_DEVICE_INFO,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Get Remote Dev Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetRemoteDeviceList()
 * Inputs:        adapter_id, remote_devices, num_devices
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetRemoteDeviceList
 ******************************************************************************/
STATUS BTM_GetRemoteDeviceList(BTM_ADAPTER_ID adapter_id,
                               BTM_REMOTE_DEVICE *remote_devices,
                               USHORT *num_devices)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_REMOTE_DEVICE_INFO pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.addr = remote_devices;
        pl.info = num_devices;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_REMOTE_DEVICE_INFO),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_REMOTE_DEVICE_INFO,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Get Remote Dev Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_SetPin()
 * Inputs:        adapter_id, remote_devices, pin
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Set pin
 ******************************************************************************/
STATUS BTM_SetPin(BTM_ADAPTER_ID adapter_id,
                  char *remote_address,
                  char *pin)
{
    return NOT_OK;
}

/******************************************************************************
 * Function:      BTM_GetPairedDevices()
 * Inputs:        adapter_id, remote_devices, num_remote_devices
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetPairedDevices
 ******************************************************************************/
STATUS BTM_GetPairedDevices(BTM_ADAPTER_ID adapter_id,
                               BTM_REMOTE_DEVICE *remote_devices,
                               USHORT   *num_remote_devices)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_PAIRED_DEVICE_INFO pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.num_paired_devices = num_remote_devices;
        pl.address_list = remote_devices;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_PAIRED_DEVICE_INFO),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_PAIRED_DEVICE_INFO,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Get Paired Dev Info Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetConnectedDevices()
 * Inputs:        adapter_id, remote_devices, num_remote_devices
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   GetConnectedDevices
 ******************************************************************************/
STATUS BTM_GetConnectedDevices(BTM_ADAPTER_ID adapter_id,
                               BTM_REMOTE_DEVICE *remote_devices,
                               USHORT   *num_remote_devices)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_CONNECTED_DEVICE_INFO pl;
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.adapter_id = adapter_id;
        pl.num_connected_devices = num_remote_devices;
        pl.address_list = remote_devices;

        if (OSQEasyPostSyncTimeout(
                    &pl,
                    sizeof(BTM_PL_GET_CONNECTED_DEVICE_INFO),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_GET_CONNECTED_DEVICE_INFO,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Get Paired and Connected Dev Info Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_ConnectRemoteDevice()
 * Inputs:        adapter_id, remote_address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Connect RemoteDevice
 ******************************************************************************/
STATUS BTM_ConnectRemoteDevice(BTM_ADAPTER_ID adapter_id, char *remote_address)
{
    STATUS status = NOT_OK;
    BTM_PL_CONNECT_REMOTE_DEVICE connect = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        connect.adapter_id = adapter_id;
        strncpy(connect.addr, remote_address,BTM_DEVICE_ADDRESS_LENGTH);
        connect.addr[BTM_DEVICE_ADDRESS_LENGTH -1] = 0;

        if (OSQEasyPost(
                    &connect,
                    sizeof(BTM_PL_CONNECT_REMOTE_DEVICE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_CONNECT_REMOTE_DEVICE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting connect remote device Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_DisConnectRemoteDevice()
 * Inputs:        adapter_id, remote_address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   DisConnect RemoteDevice
 ******************************************************************************/
STATUS BTM_DisConnectRemoteDevice(BTM_ADAPTER_ID adapter_id, char *remote_address)
{
    STATUS status = NOT_OK;
    BTM_PL_DISCONNECT_REMOTE_DEVICE disconnect = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        disconnect.adapter_id = adapter_id;
        strncpy(disconnect.addr, remote_address,BTM_DEVICE_ADDRESS_LENGTH);
        disconnect.addr[BTM_DEVICE_ADDRESS_LENGTH -1] = 0;

        if (OSQEasyPost(
                    &disconnect,
                    sizeof(BTM_PL_DISCONNECT_REMOTE_DEVICE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_DISCONNECT_REMOTE_DEVICE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting disconnect remote device Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_PairRemoteDevice()
 * Inputs:        adapter_id, remote_address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   PairRemoteDevice
 ******************************************************************************/
STATUS BTM_PairRemoteDevice(BTM_ADAPTER_ID adapter_id,
                            char *remote_address)
{
    STATUS status = NOT_OK;
    BTM_PL_PAIR_REMOTE_DEVICE pair;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pair.adapter_id = adapter_id;

        strncpy(pair.addr, remote_address, BTM_DEVICE_ADDRESS_LENGTH);
        pair.addr[BTM_DEVICE_ADDRESS_LENGTH -1] = 0;

        if (OSQEasyPost(
                    &pair,
                    sizeof(BTM_PL_PAIR_REMOTE_DEVICE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_PAIR_REMOTE_DEVICE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting pair remote device Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_CancelPairing()
 * Inputs:        adapter_id, remote_address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   CancelPairing
 ******************************************************************************/
STATUS BTM_CancelPairing(BTM_ADAPTER_ID adapter_id,
                                char *remote_address)
{
    STATUS status = NOT_OK;
    BTM_PL_CANCEL_PAIRING cancel;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        cancel.adapter_id = adapter_id;

        strncpy(cancel.addr, (const char*)remote_address, (size_t)BTM_DEVICE_ADDRESS_LENGTH);
        cancel.addr[BTM_DEVICE_ADDRESS_LENGTH -1] = 0;

        if (OSQEasyPost(
                    &cancel,
                    sizeof(BTM_PL_PAIR_REMOTE_DEVICE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_CANCEL_PAIRING) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting cancel pairing Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_RemoveDevice()
 * Inputs:        adapter_id, remote_address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   RemoveDevice
 ******************************************************************************/
STATUS BTM_RemoveDevice(BTM_ADAPTER_ID adapter_id,
                                char *remote_address)
{
    STATUS status = NOT_OK;
    BTM_PL_REMOVE_REMOTE_DEVICE remove;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        remove.adapter_id = adapter_id;

        strncpy(remove.addr, (const char*)remote_address, (size_t)BTM_DEVICE_ADDRESS_LENGTH);
        remove.addr[BTM_DEVICE_ADDRESS_LENGTH -1] = 0;

        if (OSQEasyPost(
                    &remove,
                    sizeof(BTM_PL_REMOVE_REMOTE_DEVICE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_REMOVE_REMOTE_DEVICE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting remove remote device Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_SendResponse()
 * Inputs:        h_id, response
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SendResponse
 ******************************************************************************/
STATUS BTM_SendResponse(BTM_REQUEST_HANDLE h_id, BTM_RESPONSE response)
{
    STATUS status = NOT_OK;
    BTM_PL_SEND_RESPONSE pl;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.h_id = h_id;
        pl.response = response;

        if (OSQEasyPost(
                    &pl,
                    sizeof(BTM_PL_SEND_RESPONSE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_SEND_RESPONSE) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting send response Event Failed"));
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return status;
}

/******************************************************************************
 * Function:      BTM_SendPincode()
 * Inputs:        h_id, pincode
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Send Pincode
 ******************************************************************************/
STATUS BTM_SendPincode(BTM_REQUEST_HANDLE h_id, char *pincode)
{
    STATUS status = NOT_OK;
    BTM_PL_SEND_PINCODE pl;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.h_id = h_id;
        strcpy(pl.pincode, (const char*)pincode);

        if (OSQEasyPost(
                    &pl,
                    sizeof(BTM_PL_SEND_PINCODE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_SEND_PINCODE) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting send pincode Failed"));
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return status;
}

/******************************************************************************
 * Function:      BTM_SendPasskey()
 * Inputs:        h_id, passkey
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SendPasskey
 ******************************************************************************/
STATUS BTM_SendPasskey(BTM_REQUEST_HANDLE h_id, ULONG passkey)
{
    STATUS status = NOT_OK;
    BTM_PL_SEND_PASS_KEY pl;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.h_id = h_id;
        pl.passkey = passkey;

        if (OSQEasyPost(
                    &pl,
                    sizeof(BTM_PL_SEND_PASS_KEY),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_SEND_PASS_KEY) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting send passkey Failed"));
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return status;
}

/******************************************************************************
 * Function:      BTM_RemoveAll()
 * Inputs:        dev_type
 * Ouputs:        None
 * Returns:       STATUS
 * Description:  Remove all the devices
 ******************************************************************************/
STATUS BTM_RemoveAll(BTMD_DEV_TYPE dev_type)
{
    STATUS status = NOT_OK;
    BTM_PL_REMOVE_ALL pl = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        pl.dev_type = dev_type;

        if (OSQEasyPost(
                    &pl,
                    sizeof(BTM_PL_REMOVE_ALL),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_REMOVE_ALL) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting remove all failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_ResetLastReqHandle()
 * Inputs:        address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:  Reset the request handle
 ******************************************************************************/
STATUS BTM_ResetLastReqHandle(const char* address)
{
    STATUS status = NOT_OK;
    BTM_PL_RESET_LAST_REQUEST_HANDLE pl = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {
        if(address)
            strcpy((char*)pl.addr,(const char*)address);

        if (OSQEasyPost(
                    &pl,
                    sizeof(BTM_PL_RESET_LAST_REQUEST_HANDLE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_RESET_LAST_REQUEST_HANDLE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting rest handle failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTM_GetRemoteSWVersion()
 * Inputs:        adapter_id, indx, scan_result
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTM_GetDiscoveredDeviceInfo
 ******************************************************************************/
STATUS BTM_GetRemoteSWVersion(_in_ UBYTE *remote_address, _out_ UBYTE* rcu_sw_version)
{
    STATUS status = NOT_OK;
    BTM_PL_GET_REMOTE_SW_VERSION pl={0};
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if (f_btm_init == TRUE)
    {

        pl.version = rcu_sw_version;

        if(remote_address)
            strcpy_s((char*)pl.remote_addr,BTM_DEVICE_ADDRESS_LENGTH,(const char*)remote_address);

        if (OSQEasyPostSyncTimeout(
                        &pl,
                        sizeof(BTM_PL_GET_REMOTE_SW_VERSION),
                        BTM_EV_QUEUE,
                        DUMMY_TASK,
                        DUMMY_TASK,
                        BTM_EV_GET_REMOTE_SW_VERSION,
                        &ret_ev,
                        &resp,
                        sizeof(BTM_PL_GET_REMOTE_SW_VERSION),
                        OS_NO_TIMEOUT)== OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "status =%u version=%s ",resp.status,rcu_sw_version));
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Set Adapter Property Event Failed"));
        }

    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

STATUS BTM_StartRcuOtaUpdate(const uint8_t* pu8_device_addr)
{
    STATUS                 status                = NOT_OK;
    BTM_PL_START_RCU_OTA   st_start_rcu_ota_data = { 0 };
    XBT_REMOTE_DEVICE_INFO st_remote_device_info = { 0 };

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if(!pu8_device_addr)
    {
        return status;
    }
    strcpy_s(&st_start_rcu_ota_data.au8_device_addr[0], BTM_DEVICE_ADDRESS_LENGTH, pu8_device_addr);

    if (f_btm_init == TRUE)
    {
        if (OSQEasyPost( &st_start_rcu_ota_data,
                         sizeof(BTM_PL_START_RCU_OTA),
                         BTM_EV_QUEUE, DUMMY_TASK, DUMMY_TASK,
                         BTM_EV_START_RCU_OTA) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting start rcu ota failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns = %u", status));
    
    return status;
}

/******************************************************************************
 * Function:      BTM_ClearStorageInfo()
 * Inputs:        storage_path
 * Ouputs:        None
 * Returns:       STATUS : 
 * Description:   This API shall clear all the data from STB ble storage path.
 *                API fails If its not able to delete the storage info
 *                API return Success if its able to delete the storage info.
 ******************************************************************************/
STATUS BTM_ClearStorageInfo(const char* storage_path)
{
    STATUS status = NOT_OK;
    BTM_PL_CLEAR_STORAGE pld = {0};
    BTM_PL_RESPONSE resp;
    ULONG ret_ev = 0;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));
    if(!storage_path)
    {
        return status;
    }
    strcpy_s(&pld.storage[0], BTM_DEVICE_STORAGE_PATH_LENGTH, storage_path);
    if (f_btm_init == TRUE)
    {
        if (OSQEasyPostSyncTimeout(
                    &pld,
                    sizeof(BTM_PL_CLEAR_STORAGE),
                    BTM_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTM_EV_CLEAR_STORAGE,
                    &ret_ev,
                    &resp,
                    sizeof(BTM_PL_RESPONSE),
                    OS_NO_TIMEOUT) == OS_NO_ERR)
        {
            if (resp.status == OK)
            {
                status = OK;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Clear Storage Event Failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));
    return status;
}

/******************************************************************************
 * Function:      BTM_RemoteDeviceAcquireGattResource
 * Inputs:        gatt_data
 * Ouputs:        None
 * Returns:       STATUS : 
 * Description:   Acquire the Gatt resource according to UUID type and state
 ******************************************************************************/
STATUS BTM_RemoteDeviceAcquireGattResource(BTM_PL_DEVICE_GATT_STATUS *gatt_data)
{
    STATUS                 status                = NOT_OK;
    BTM_PL_DEVICE_GATT_STATUS gatt_info = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if(!gatt_data)
    {
        return status;
    }
    strcpy_s(gatt_info.dev_addr,BTM_DEVICE_ADDRESS_LENGTH,gatt_data->dev_addr);
    gatt_info.device_type = gatt_data->device_type;
    strcpy_s(gatt_info.uuid,BTM_DEVICE_SERVICE_UUIDS_LENGTH,gatt_data->uuid);
    gatt_info.uuid_fd = gatt_data->uuid_fd;
    gatt_info.uuid_prop.uuid_state = gatt_data->uuid_prop.uuid_state;
    gatt_info.uuid_type = gatt_data->uuid_type;
    gatt_info.resource_type = gatt_data->resource_type;
    if(gatt_data->uuid_type == BTM_DEVICE_GATT_UUID_TYPE_SERVICE)
    {
        gatt_info.uuid_prop.primary = gatt_data->uuid_prop.primary;
    }
    else
    {
        gatt_info.uuid_prop.flag = gatt_data->uuid_prop.flag;
    }
    if (f_btm_init == TRUE)
    {
        if (OSQEasyPost( &gatt_info,
                         sizeof(BTM_PL_DEVICE_GATT_STATUS),
                         BTM_EV_QUEUE, DUMMY_TASK, DUMMY_TASK,
                         BTM_EV_DEVICE_GATT_RESOURCE_ACQUIRE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting BTM_EV_DEVICE_GATT_RESOURCE_ACQUIRE failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns = %u", status));
    return status;
}

/******************************************************************************
 * Function:      BTM_RemoteDevicCloseGattResource
 * Inputs:        BTM_PL_DEVICE_GATT_STATUS
 * Ouputs:        None
 * Returns:       STATUS : 
 * Description:   Release the Gatt resource for 
 *                the respective device and resource type
 ******************************************************************************/
STATUS BTM_RemoteDevicCloseGattResource(BTM_PL_DEVICE_GATT_STATUS *gatt_data)
{
    STATUS status = NOT_OK;
    BTM_PL_DEVICE_GATT_RELEASE gatt_resource = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));

    if(!gatt_data)
    {
        return status;
    }
    strcpy_s(&gatt_resource.au8_device_addr[0], BTM_DEVICE_ADDRESS_LENGTH, gatt_data->dev_addr);
    strcpy_s(&gatt_resource.uuid,BTM_DEVICE_SERVICE_UUIDS_LENGTH,gatt_data->uuid);
    gatt_resource.resource_type = gatt_data->resource_type;
    gatt_resource.uuid_state = gatt_data->uuid_prop.uuid_state;
    gatt_resource.uuid_fd = gatt_data->uuid_fd;

    if (f_btm_init == TRUE)
    {
        if (OSQEasyPost( &gatt_resource,
                         sizeof(BTM_PL_DEVICE_GATT_RELEASE),
                         BTM_EV_QUEUE, DUMMY_TASK, DUMMY_TASK,
                         BTM_EV_DEVICE_GATT_RELEASE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting BTM_EV_DEVICE_GATT_RELEASE failed"));
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BT Manager Not Alive."));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns = %u", status));
    return status;
}


