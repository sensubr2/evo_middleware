/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     :
* Task/Module Name :
* File Name        : disk_event_logger.c
* Author           : Ruchi
* Description      : Logs DISKPIN ON/OFF events.
*
***********************************************************************/
#include <string.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"
#include "deviceman.h"
#include "x37_init.h"
#include "apitype.h"

#include "logger_dbus_init.h"
#include "logger_debug.h"

static DEVICEMAN_CLIENT_HANDLE f_deviceman_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
static void DevicemanToLoggerNotificationClBk(
                    void * clientData, XLONG eventData1, XLONG eventData2);
extern LONG CLIENT_GetHDDSpinDownDeviceID(void);

STATUS DiskEventLoggerInit(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status  = NOT_OK;

    LOGGER_ENTRY_DBG();

    /* Register for getting notifications about the disk sleep state */
    xstatus = DEVICEMAN_RegisterClient ((XCHAR*)"ANALYTICS_LOGGER",
              F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(CLIENT_GetHDDSpinDownDeviceID()),
              DevicemanToLoggerNotificationClBk,
              (void*)0, &f_deviceman_handle);

    LOGGER_DBG(("f_deviceman_handle[%d] \n", f_deviceman_handle));
    if (X_OK != xstatus)
    {
        LOGGER_ERROR_DBG(("DEVICEMAN_RegisterClient failed xstatus[0x%x] \n",
                                                                     xstatus));
    }
    else
    {
        status = OK;
        LOGGER_DBG(("DEVICEMAN_RegisterClient SUCCESS \n"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

/*Callback function to get DeviceMan notification*/
static void DevicemanToLoggerNotificationClBk(
                    void * clientData, XLONG eventData1, XLONG eventData2)
{
    DEVICEMAN_NOTIFY notifyType = E_DEVICEMAN_NOTIFY_UNDEF;
    DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;
    DEVICEMAN_DEVICE deviceID;

    LOGGER_ENTRY_DBG();

    notifyType = DEVICEMAN_NOTIFY_EVENT_TYPE (eventData1, eventData2);

    LOGGER_DBG(("notify type = %d\n", notifyType));
    if (notifyType == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
    {
        /* This is given when format is selected by user.
         * Deviceman requests all the clients to stop all the disk activity.
         * This requires acknowledgement to the devman after processing the
         * suspend request internally.
         */
        XSTATUS status = XSTATUS_ERROR;
        status = DEVICEMAN_CommandStatusCallback(f_deviceman_handle,
                           DEVICEMAN_NOTIFY_COMMAND_TAG(eventData2),
                           (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);
        if (DEVICEMAN_OK != status)
        {
            LOGGER_ERROR_DBG(("DevicemanToLoggerNotificationClBk"
               "DEVICEMAN_CommandStatusCallback returned %d", status));
        }
    }
    if (notifyType == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
       powerState = DEVICEMAN_NOTIFY_POWER_STATE (eventData1, eventData2);
       deviceID = DEVICEMAN_NOTIFY_DEVICE (eventData1, eventData2);
       if (deviceID == CLIENT_GetHDDSpinDownDeviceID())
       {
            switch(powerState)
            {
                case E_DEVICEMAN_POWER_STATE_OFF:
                    LOGGER_DBG(("E_DEVICEMAN_POWER_STATE_OFF \n"));
                    NotifyLoggingEvent("BOOT", "STB_DISKSPIN_OFF", INFO, "");
                    break;
                case E_DEVICEMAN_POWER_STATE_TURNING_OFF:
                    break;
                case E_DEVICEMAN_POWER_STATE_TURNING_ON:
                    break;
                case E_DEVICEMAN_POWER_STATE_ON:
                    LOGGER_DBG(("E_DEVICEMAN_POWER_STATE_ON \n"));
                    NotifyLoggingEvent("BOOT", "STB_DISKSPIN_ON", INFO, "");
                    break;
                default:
                    break;
            }
        }
    }
    LOGGER_EXIT_DBG();
}

void DiskEventLoggerDeInit(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOGGER_ENTRY_DBG();
    /* Unregistering with  DEVICEMAN .DEVICEMAN will not send any notification
     * after Unregister
     */
    if (DEVICEMAN_CLIENT_HANDLE_INVALID != f_deviceman_handle)
    {
        xstatus = DEVICEMAN_UnregisterClient(f_deviceman_handle);
        f_deviceman_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
    }
    if (X_OK != xstatus)
    {
        LOGGER_ERROR_DBG(("DEVICEMAN_UnregisterClient failed xstatus[0x%x] \n",
                                                                     xstatus));
    }
    else
    {
        LOGGER_DBG(("DEVICEMAN_UnregisterClient SUCCESS \n"));
    }

    LOGGER_EXIT_DBG();
}

