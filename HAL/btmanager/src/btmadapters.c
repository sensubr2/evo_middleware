/*****************************************************************************
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Btmanager                                           *
*  Task/Module Name    :  Bluetooth adapter module                         	  *
*  File Name           :  btmadapters.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of btmanager       *
                          adapter operations                                  *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>

#include "type.h"
#include "ucos.h"
#include "ucos_ii.h"

#include "apitype.h"
#include "apievent.h"
#include "apidev.h"
#include "apirtc.h"
#include "api_cmm.h"

#include "xbt.h"

#include "btmdebug.h"
#include "btmanager.h"
#include "btminit.h"
#include "btmevent.h"
#include "btmadapters.h"

#define BTM_ADAPTER_PNP_NOTIFICATION        0x01
#define BTM_ADAPTER_HELPER_NOTIFICATION     0x02

#define BTM_INVALID_DEVICE_NO               0xFF

#ifndef BTM_ADAPTER_NEW_ADAPTER_NOTIFICATION_TIMEOUT
#define BTM_ADAPTER_NEW_ADAPTER_NOTIFICATION_TIMEOUT        20  /* In Seconds */
#endif /*!BTM_ADAPTER_NEW_ADAPTER_NOTIFICATION_TIMEOUT*/

typedef struct tag_btm_adapter
{
    BTM_DEVICE_TYPE dev_type;
    char    iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    USHORT  dev_no;

}BTM_ADAPTER;


typedef struct tag_btm_pending_adapter
{
    PNP_DEVICE_INFO_EX pnp_dev_info;
    char iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];

    ULONG   notification_mask;
    ULONG   notification_timer;

}BTM_PENDING_ADAPTER;

static pthread_mutex_t f_btm_adapter_mutex = PTHREAD_MUTEX_INITIALIZER;

static BTM_ADAPTER f_btm_adapters[BTM_MAX_ADAPTERS_SUPPORTED];

static BTM_PENDING_ADAPTER *f_btm_pending[BTM_MAX_ADAPTERS_SUPPORTED];

static void BTMPendingAdapterCB(ULONG timer_id, TAG user_data);

/******************************************************************************
 * Function:      BTMInitAdapters()
 * Inputs:        void
 * Ouputs:        None
 * Returns:       None
 * Description:   InitAdapters.
 ******************************************************************************/
void BTMInitAdapters(void)
{
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    int i;

    for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
    {
        f_btm_adapters[i].dev_no = BTM_INVALID_DEVICE_NO;
        f_btm_adapters[i].dev_type = BTM_DEVICE_TYPE_UNKNOWN;
        f_btm_adapters[i].iface[0] = 0;
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Exit"));
}

/******************************************************************************
 * Function:      BTMGetAdapterIFace()
 * Inputs:        adapter, iface
 * Ouputs:        None
 * Returns:       None
 * Description:   GetAdapterIFace.
 ******************************************************************************/
STATUS BTMGetAdapterIFace(BTM_ADAPTER_ID adapter, char *iface)
{
    STATUS  status = NOT_OK;
#ifdef USB_BLUETOOTH_DONGLE
    int i;
#endif
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    pthread_mutex_lock(&f_btm_adapter_mutex);

#ifdef USB_BLUETOOTH_DONGLE
    for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (f_btm_adapters[i].dev_no == adapter)
        {
            status = OK;
            strcpy (iface, f_btm_adapters[i].iface);
            break;
        }
    }
#else
    strcpy (iface, "hci0");
    status = OK;
#endif

    pthread_mutex_unlock(&f_btm_adapter_mutex);

    if (status != OK)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION, "Unknown Adapter %d", adapter));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTMGetAdapterID()
 * Inputs:        adapter, iface
 * Ouputs:        None
 * Returns:       None
 * Description:   GetAdapterID.
 ******************************************************************************/
STATUS BTMGetAdapterID(char *iface, BTM_ADAPTER_ID *adapter)
{
    STATUS  status = NOT_OK;
#ifdef USB_BLUETOOTH_DONGLE
    int i;
#endif
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    pthread_mutex_lock(&f_btm_adapter_mutex);

#ifdef USB_BLUETOOTH_DONGLE
    for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (strcmp(f_btm_adapters[i].iface, iface)==0)
        {
            status = OK;
            *adapter = f_btm_adapters[i].dev_no;
            break;
        }
    }
#else
    *adapter = 0;
     status = OK;
#endif

    pthread_mutex_unlock(&f_btm_adapter_mutex);

    if (status != OK)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION, "Unknown Adapter %s", iface));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));
    return status;
}

/******************************************************************************
 * Function:      BTMNotifyDeviceToAPP()
 * Inputs:        pnp_dev_info, action
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyDeviceToAPP.
 ******************************************************************************/
void BTMNotifyDeviceToAPP(PNP_DEVICE_INFO_EX *pnp_dev_info, PNP_DEVICE_ACTION action)
{
    PL_PNP_DEVICE_STATUS_EX dev_status;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    dev_status.action       = action;
    dev_status.device_no    = pnp_dev_info->device_no;
    dev_status.device_type  = pnp_dev_info->device_type;
    dev_status.bus_type     = pnp_dev_info->bus_type;

    BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_MILESTONE,
                        "Notifying App Dev %s dev no %u, dev Name %s",
                        (action == DEVICE_ATTACH)?"Attach" : "Detach",
                        dev_status.device_no,
                        pnp_dev_info->device_info.usb_device_info.device_name));

    CORE_PostApplicationEvent(
                EV_PNP_DEVICE_ATTACH,
                &dev_status,
                sizeof (PL_PNP_DEVICE_STATUS_EX));
}

/******************************************************************************
 * Function:      BTMHandleUSBAdapter()
 * Inputs:        pnp_dev_info
 * Ouputs:        None
 * Returns:       None
 * Description:   HandleUSBAdapter.
 ******************************************************************************/
static STATUS BTMHandleUSBAdapter(PNP_DEVICE_INFO_EX *pnp_dev_info)
{
    int i,j;

    BOOLEAN new_adapter = TRUE;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                    "Processing Dev ATTACH dev no %u, dev Name %s",
                    pnp_dev_info->device_no,
                    pnp_dev_info->device_info.usb_device_info.device_name));

    pthread_mutex_lock(&f_btm_adapter_mutex);
    for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (f_btm_adapters[i].dev_no == pnp_dev_info->device_no)
        {
            new_adapter = FALSE;
            BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                            "Known Dev no %u, dev Name %s",
                            pnp_dev_info->device_no,
                            pnp_dev_info->device_info.usb_device_info.device_name));
            break;
        }
    }
    pthread_mutex_unlock(&f_btm_adapter_mutex);

    if (new_adapter == TRUE)
    {
        for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
        {
            if (f_btm_pending[i] != NULL)
            {
                if ((BTM_ADAPTER_HELPER_NOTIFICATION == f_btm_pending[i]->notification_mask)
                    && (strcmp(f_btm_pending[i]->iface, (char*)pnp_dev_info->device_info.usb_device_info.device_name)==0))
                {
                    if (f_btm_pending[i]->notification_timer != API_TIMER_ID_INVALID)
                    {
                        APIClearTimerCallback(f_btm_pending[i]->notification_timer);
                        f_btm_pending[i]->notification_timer = API_TIMER_ID_INVALID;
                    }

                    pthread_mutex_lock(&f_btm_adapter_mutex);

                    for (j=0;j<BTM_MAX_ADAPTERS_SUPPORTED; j++)
                    {
                        if (f_btm_adapters[j].dev_type == BTM_DEVICE_TYPE_UNKNOWN)
                        {
                            BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                                        "XBT and PNP notification received for Dev no %u, dev Name %s",
                                        pnp_dev_info->device_no,
                                        pnp_dev_info->device_info.usb_device_info.device_name));

                            f_btm_adapters[j].dev_no = pnp_dev_info->device_no;
                            strcpy (f_btm_adapters[j].iface, f_btm_pending[i]->iface);
                            f_btm_adapters[j].dev_type = BTM_DEVICE_TYPE_PLUGABLE;
                            BTMNotifyDeviceToAPP(pnp_dev_info, DEVICE_ATTACH);
                            break;
                        }
                    }

                    pthread_mutex_unlock(&f_btm_adapter_mutex);

                    APIFree(f_btm_pending[i]);
                    f_btm_pending[i] = NULL;
                    break;
                }
            }
        }

        if (i==BTM_MAX_ADAPTERS_SUPPORTED)
        {
            for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
            {
                if (f_btm_pending[i] == NULL)
                {
                    f_btm_pending[i] = (BTM_PENDING_ADAPTER *) APIMalloc(sizeof (BTM_PENDING_ADAPTER));

                    if (f_btm_pending[i] != NULL)
                    {
                        f_btm_pending[i]->pnp_dev_info = *pnp_dev_info;
                        f_btm_pending[i]->notification_mask = BTM_ADAPTER_PNP_NOTIFICATION;
                        f_btm_pending[i]->notification_timer = API_TIMER_ID_INVALID;

                        if (APISetTimerCallback(
                                        (BTM_ADAPTER_NEW_ADAPTER_NOTIFICATION_TIMEOUT*1000),
                                        (TAG)i,
                                        BTMPendingAdapterCB,
                                        &f_btm_pending[i]->notification_timer) != OK)
                        {
                            BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION,
                                            "Setting Timer for XBT Notification (%u seconds) for Dev no %u, dev Name %s Failed",
                                            BTM_ADAPTER_NEW_ADAPTER_NOTIFICATION_TIMEOUT,
                                            pnp_dev_info->device_no,
                                            pnp_dev_info->device_info.usb_device_info.device_name));
                        }
                        else
                        {
                            BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                                            "Waiting for XBT Notification (%u seconds) for Dev no %u, dev Name %s (TimerID 0x%X, user_data %u)",
                                            BTM_ADAPTER_NEW_ADAPTER_NOTIFICATION_TIMEOUT,
                                            pnp_dev_info->device_no,
                                            pnp_dev_info->device_info.usb_device_info.device_name,
                                            f_btm_pending[i]->notification_timer,
                                            i));
                        }
                        break;
                    }
                }
            }
        }
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return OK;
}

/******************************************************************************
 * Function:      BTMNewPlugableApdaters()
 * Inputs:        pnp_dev_info, num_of_device
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMNewPlugableApdaters.
 ******************************************************************************/
static STATUS  BTMNewPlugableApdaters(PNP_DEVICE_INFO_EX *pnp_dev_info, USHORT num_of_device)
{
    int i;	

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));
    
    for (i =0; i<num_of_device; i++)
    {		
        switch (pnp_dev_info->bus_type)
        {
            case BUS_TYPE_USB:
            {
                BTMHandleUSBAdapter(pnp_dev_info);
            }
                break;

            default:
                break;
        }

        ++pnp_dev_info;
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return OK;
}

/******************************************************************************
 * Function:      BTMAdapterUnplugged()
 * Inputs:        dev_status
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMAdapterUnplugged.
 ******************************************************************************/
STATUS BTMAdapterUnplugged(PL_PNP_DEVICE_STATUS_EX *dev_status)
{
    int i;
    STATUS  status = OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                    "Processing Dev DETTACH dev no %u, bus type %u device type %u",
                    dev_status->device_no,
                    dev_status->bus_type,
                    dev_status->device_type));

    switch (dev_status->bus_type)
    {
        case BUS_TYPE_USB:
        {
            for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
            {
                if (f_btm_pending[i] != NULL)
                {
                    if ((f_btm_pending[i]->pnp_dev_info.bus_type == BUS_TYPE_USB)
                        && (f_btm_pending[i]->pnp_dev_info.device_no == dev_status->device_no))
                    {
                        f_btm_pending[i]->notification_timer = API_TIMER_ID_INVALID;
                        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_MILESTONE,
                                        "Removed Device dev no %u, bus type %u device type %u",
                                        dev_status->device_no,
                                        dev_status->bus_type,
                                        dev_status->device_type));

                        APIFree(f_btm_pending[i]);
                        f_btm_pending[i] = NULL;
                        break;
                    }
                }
            }
        }
            break;

        default:
            break;
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));

    return status;
}

/******************************************************************************
 * Function:      BTMHandlePlugableDeviceStatus()
 * Inputs:        dev_status
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMHandlePlugableDeviceStatus.
 ******************************************************************************/
STATUS BTMHandlePlugableDeviceStatus(PL_PNP_DEVICE_STATUS_EX *dev_status)
{
    PNP_DEVICE_INFO_EX *pnp_dev_info;
    USHORT num_of_device;
    STATUS status = NOT_OK;	

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));
	
    if (dev_status->device_type == PNP_DEVICE_BLUETOOTH)
    {
        if (dev_status->action == DEVICE_ATTACH)
        {
            num_of_device = BTM_MAX_ADAPTERS_SUPPORTED;

            pnp_dev_info = (PNP_DEVICE_INFO_EX *) APIMalloc(BTM_MAX_ADAPTERS_SUPPORTED * sizeof(PNP_DEVICE_INFO_EX));

            if (pnp_dev_info != NULL)
            {
                status = APIGetPnPDeviceInfoList(
                                    pnp_dev_info,
                                    &num_of_device,
                                    dev_status->bus_type,
                                    PNP_DEVICE_BLUETOOTH);

                if (status == OK)
                {
                    status = BTMNewPlugableApdaters(pnp_dev_info, num_of_device);
                    APIFree(pnp_dev_info);
                    pnp_dev_info = NULL;
                }
                else
                {
                    BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CRITICAL,
                            "APIGetPnPDeviceInfoList failed"));
               }
            }
            else
            {
                BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CRITICAL,
                            "Malloc (%u) Failed",
                            (BTM_MAX_ADAPTERS_SUPPORTED * sizeof(PNP_DEVICE_INFO_EX))));
            }
        }
        else if (dev_status->action == DEVICE_DETACH)
        {
            BTMAdapterUnplugged(dev_status);
        }
    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CRITICAL,
                    "Unexpected Device type %u",
                    dev_status->device_type));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return OK;
}

/******************************************************************************
 * Function:      BTMHandleAdapterConnectionStatus()
 * Inputs:        conn
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMHandleAdapterConnectionStatus.
 ******************************************************************************/
STATUS BTMHandleAdapterConnectionStatus(BTM_PL_ADAPTER_CONNECTION_STATUS *conn)
{
    int i,j;

    BOOLEAN new_adapter = TRUE;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    if (conn->connected == TRUE)
    {
        pthread_mutex_lock(&f_btm_adapter_mutex);
        for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
        {
            if (strcmp(f_btm_adapters[i].iface, conn->iface) ==0)
            {
                new_adapter = FALSE;
                BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                                "Known Device Dev no %u, dev Name %s",
                                f_btm_adapters[i].dev_no,
                                f_btm_adapters[i].iface));
                break;
            }
        }
        pthread_mutex_unlock(&f_btm_adapter_mutex);
        if (new_adapter == TRUE)
        {
            for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
            {
				BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "f_btm_pending[i] = 0X%x", f_btm_pending[i]));
                if (f_btm_pending[i] != NULL)
                {
                    if ((BTM_ADAPTER_PNP_NOTIFICATION == f_btm_pending[i]->notification_mask)
                        && (strcmp(conn->iface, (char*)f_btm_pending[i]->pnp_dev_info.device_info.usb_device_info.device_name)==0))
                    {
                        if (f_btm_pending[i]->notification_timer != API_TIMER_ID_INVALID)
                        {
                            APIClearTimerCallback(f_btm_pending[i]->notification_timer);
                            f_btm_pending[i]->notification_timer = API_TIMER_ID_INVALID;
                        }

                        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                                "XBT and PNP notification received for Dev no %u, dev Name %s",
                                f_btm_pending[i]->pnp_dev_info.device_no,
                                f_btm_pending[i]->pnp_dev_info.device_info.usb_device_info.device_name));

                        pthread_mutex_lock(&f_btm_adapter_mutex);
                        for (j=0;j<BTM_MAX_ADAPTERS_SUPPORTED; j++)
                        {
                            if (f_btm_adapters[j].dev_type == BTM_DEVICE_TYPE_UNKNOWN)
                            {
                                strcpy(f_btm_adapters[j].iface,conn->iface);
                                f_btm_adapters[j].dev_type = BTM_DEVICE_TYPE_PLUGABLE;
                                f_btm_adapters[j].dev_no = f_btm_pending[i]->pnp_dev_info.device_no;

                                BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                                        "XBT and PNP notification received for Dev no %u, dev Name %s",
                                        f_btm_adapters[j].dev_no,
                                        conn->iface));
                                BTMNotifyDeviceToAPP(&f_btm_pending[i]->pnp_dev_info,DEVICE_ATTACH);
                                break;
                            }
                        }
                        pthread_mutex_unlock(&f_btm_adapter_mutex);
                        APIFree(f_btm_pending[i]);
                        f_btm_pending[i] = NULL;
                        break;
                    }
                }
            }

            /* if (i==BTM_MAX_ADAPTERS_SUPPORTED)
            {
                for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
                {
                    if (f_btm_pending[i] == NULL)
                    {
                        f_btm_pending[i] = (BTM_PENDING_ADAPTER *) APIMalloc(sizeof (BTM_PENDING_ADAPTER));

                        if (f_btm_pending[i] != NULL)
                        {
                            strcpy(f_btm_pending[i]->iface, conn->iface);
							f_btm_pending[i]->notification_mask = BTM_ADAPTER_HELPER_NOTIFICATION;
							
                            BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                                        "Waiting for PNP Notification for dev Name %s",
                                        conn->iface));

                            break;
                        }
                    }
                }
            } */
        }

    }
    else
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                        "Processing Adapter %s Removal",
                        conn->iface));

        pthread_mutex_lock(&f_btm_adapter_mutex);

        for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
        {
            if (strcmp(f_btm_adapters[i].iface, conn->iface) ==0)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_MILESTONE,
                                "Adapter dev name %s dev no %u Removed",
                                conn->iface,
                                f_btm_adapters[i].dev_no));

                f_btm_adapters[i].iface[0] = 0;
                f_btm_adapters[i].dev_no = BTM_INVALID_DEVICE_NO;
                f_btm_adapters[i].dev_type = BTM_DEVICE_TYPE_UNKNOWN;
                break;
            }
        }

        pthread_mutex_unlock(&f_btm_adapter_mutex);
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return OK;
}

/******************************************************************************
 * Function:      BTMHandleAdapterTimerExpired()
 * Inputs:        timer_id, user_data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMHandleAdapterTimerExpired.
 ******************************************************************************/
STATUS BTMHandleAdapterTimerExpired(ULONG timer_id, TAG user_data)
{
    int i;
    STATUS  status = OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
            "Device Notification timer expired (TimerID 0x%X, user_data %u)",
            timer_id,
            user_data));

    for (i=0;i<BTM_MAX_ADAPTERS_SUPPORTED;i++)
    {
        if (f_btm_pending[i] != NULL)
        {
            if ((f_btm_pending[i]->notification_timer == timer_id) &&(i == (int)user_data))
            {
                f_btm_pending[i]->notification_timer = API_TIMER_ID_INVALID;
                BTMNotifyDeviceToAPP(&f_btm_pending[i]->pnp_dev_info, DEVICE_ATTACH);

                APIFree(f_btm_pending[i]);
                f_btm_pending[i] = NULL;
                break;
            }
        }
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return status;
}

/******************************************************************************
 * Function:      BTMPendingAdapterCB()
 * Inputs:        timer_id, user_data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMPendingAdapterCB.
 ******************************************************************************/
static void BTMPendingAdapterCB(ULONG timer_id, TAG user_data)
{
    BTM_PL_DEVICE_NOTIFICATION_TIMER_EXPIRED    expiry;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    expiry.timer_id = timer_id;
    expiry.user_data = user_data;

    if (OSQEasyPost(
            &expiry,
            sizeof (BTM_PL_DEVICE_NOTIFICATION_TIMER_EXPIRED),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_DEVICE_NOTIFICATION_TIMER_EXPIRED) != OK)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION,
                "Posting BTM_EV_DEVICE_NOTIFICATION_TIMER_EXPIRED failed"));
    }
}

