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
*  Task/Module Name    :  Bluetooth hid service                               *
*  File Name           :  btmhidservice.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of bluetooth hid service handlings    *
*                                                                             *
*                                                                             *
******************************************************************************/


#include <stdio.h>
#include <fcntl.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <time.h>
#include "xbt.h"
#include "ucos.h"
#include "type.h"

#include "apitype.h"
#include "apidev.h"
#include "apirtc.h"

#include "btmdebug.h"
#include "btmanager.h"
#include "btmhidservice.h"
#include "btmevent.h"
#include "btmrdevice.h"
#include "hdiusrio.h"

#define INVALID_FILE_HANDLE                             -1
#define HID_EVENT_PATH_LENGTH                       24
#define MAX_RETRY_ITERATION                             5
#define BTM_HID_PATH_RESOLUTION_TIMEOUT 100

typedef struct btmd_rcu_hid_info
{
    ULONG fd;
    UBYTE path[HID_EVENT_PATH_LENGTH];
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
    ULONG cc_fd;
    UBYTE cc_path[HID_EVENT_PATH_LENGTH];
#endif
    UBYTE address[BTM_DEVICE_ADDRESS_LENGTH];
    BOOLEAN path_resolved;
    ULONG timer_id;
    UBYTE retry_iteration;
}BTMD_RCU_HID_INFO;

static BTMD_RCU_HID_INFO f_rcu_hid_info = {0};

extern void SHIM_SetRepeatKeyInterval(int fd);
extern void SHIM_BlinkCommandLED(void);
extern USHORT HDISHIM_USERIO_AddBTDevice(int fd);
extern USHORT HDISHIM_USERIO_RemoveBTDevice(int fd);
static STATUS BTMHIDDeviceOpen(void);
static void BTMHIDDevicePathResolutionTimerCB(ULONG timer_id, TAG user_data);
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
static void BTMHIDReverseAddress(char* addr, char*dst_addr);
#endif
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
static void BTMHIDReverseAddress(char* addr, char*dst_addr)
{
    size_t u8MacAddrLen = 0, u8Index = 0;
    char u8Temp = 0;
    if((addr == NULL) || (dst_addr == NULL) )
    {
        return;
    }
    strncpy((char*)dst_addr, (char*)addr, BTM_DEVICE_ADDRESS_LENGTH - 1);
    u8MacAddrLen = strlen((char*)dst_addr);
    u8Index = 0;

    // reverse MAC 15:1a:15:22:11:0b -> 0b:11:22:15:1a:15
    while(u8Index < (u8MacAddrLen / 2))
    {
        u8Temp = dst_addr[u8Index];
        dst_addr[u8Index] = dst_addr[u8MacAddrLen - 2 - u8Index];
        dst_addr[u8MacAddrLen - 2 - u8Index] = u8Temp;

        u8Temp = dst_addr[u8Index + 1];
        dst_addr[u8Index + 1] = dst_addr[u8MacAddrLen - 1 - u8Index];
        dst_addr[u8MacAddrLen - 1 - u8Index] = u8Temp;

        u8Index += 3;
    }

    // to upper case
    for(u8Index = 0; u8Index < u8MacAddrLen; u8Index++)
    {
        dst_addr[u8Index] = toupper(dst_addr[u8Index]);
    }
    return;
}
#endif

/******************************************************************************
 * Function:      BTMHIDDeviceReset()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMHIDDeviceReset.
 ******************************************************************************/
STATUS BTMHIDDeviceReset( )
{
    f_rcu_hid_info.fd = INVALID_FILE_HANDLE;
    f_rcu_hid_info.path_resolved = FALSE;
    f_rcu_hid_info.address[0] = '\0';
    f_rcu_hid_info.path[0] = '\0';
    f_rcu_hid_info.retry_iteration = 0;
    if(f_rcu_hid_info.timer_id != API_TIMER_ID_INVALID)
    {
        APIClearTimerCallback(f_rcu_hid_info.timer_id);
        f_rcu_hid_info.timer_id = API_TIMER_ID_INVALID;
    }
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
    f_rcu_hid_info.cc_fd = INVALID_FILE_HANDLE;
    f_rcu_hid_info.cc_path[0] = '\0';
#endif
    return OK;
}

/******************************************************************************
 * Function:      BTMHIDDeviceDisconnect()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMHIDDeviceDisconnect.
 ******************************************************************************/
STATUS BTMHIDDeviceDisconnect(const char* address)
{
    STATUS status = NOT_OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "addr = %s", address));

    if(f_rcu_hid_info.fd != INVALID_FILE_HANDLE )
    {
        HDISHIM_USERIO_RemoveBTDevice(f_rcu_hid_info.fd);
        close(f_rcu_hid_info.fd);
        f_rcu_hid_info.fd = INVALID_FILE_HANDLE;
        status = OK;
    }
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
    if(f_rcu_hid_info.cc_fd!= INVALID_FILE_HANDLE )
    {
        HDISHIM_USERIO_RemoveBTDevice(f_rcu_hid_info.cc_fd);
        close(f_rcu_hid_info.cc_fd);
        f_rcu_hid_info.cc_fd = INVALID_FILE_HANDLE;
        status = OK;
    }
#endif
    return status;
}

/******************************************************************************
 * Function:      BTMHIDDeviceConnect()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMHIDDeviceConnect.
 ******************************************************************************/
STATUS BTMHIDDeviceConnect(const char* address)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
    char szMacAddr[BTM_DEVICE_ADDRESS_LENGTH] = {0};
#endif    
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "addr = %s", address));

    do
    {
        if(f_rcu_hid_info.address[0] == '\0')
        {
            /*
            * First connect after boot-up or
            * Connect after previous device is removed
            */
            strcpy((char*)f_rcu_hid_info.address, address);
        }
        else if(strcmp((const char*)f_rcu_hid_info.address, (const char*)address))
        {
            /* Connect Request from a different HID device */
            /* Disconnect the old device and reset */
            BTMHIDDeviceDisconnect((char*)f_rcu_hid_info.address);
            BTMHIDDeviceReset();
            strcpy((char*)f_rcu_hid_info.address, address);
        }
        else if (f_rcu_hid_info.path_resolved)
        {
            /* Device already connected and mounted.*/
            status = OK;
            break;
        }

        /*
         * For first time connection of any HID device;
         * the device path is resolved by reading the sysfs
         * The path remain's unchanged till the device is removed or stb restarts
         */
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
        BTMHIDReverseAddress((char*)f_rcu_hid_info.address,szMacAddr);
        if(OK == (status = BTMRD_GetDeviceMountPathByName(szMacAddr,"Airtel",(char*)f_rcu_hid_info.path)))
        {
            if(OK == (status = BTMRD_GetDeviceMountPathByName(szMacAddr,"Airtel Consumer Control",(char*)f_rcu_hid_info.cc_path)))
            {
                status = BTMHIDDeviceOpen();
            }
        }
#else
        if(OK == (status = BTMRD_GetDeviceMountPath(address, (char*)f_rcu_hid_info.path)))
        {
            status = BTMHIDDeviceOpen();
        }
#endif
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,"status = %d f_rcu_hid_info.retry_iteration = %d time = %lu", status, f_rcu_hid_info.retry_iteration, OSTimeGet()));

        if(NOT_OK == status)
        {
            /* Not able to determine the hid input event path now , retry asynchronously */
            if (APISetTimerCallback(
                            (BTM_HID_PATH_RESOLUTION_TIMEOUT),
                            (TAG)f_rcu_hid_info.address,
                            BTMHIDDevicePathResolutionTimerCB,
                            &f_rcu_hid_info.timer_id) != OK)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "timer set address = %s timer_id = %d delay = %d", f_rcu_hid_info.address, f_rcu_hid_info.timer_id, BTM_HID_PATH_RESOLUTION_TIMEOUT));
            }
            ++f_rcu_hid_info.retry_iteration;
        }
    }while(0);
    /* For HID remote devices, it is required to switch on led here because device notifications(like paired, connected & serviceresolved)
          are not coming in proper order. So switch on led whenever we are trying to open FD*/
    HDIActivateFrontPanelLED(PRIVATE_LED_2,TRUE);
    return status;
}

/******************************************************************************
 * Function:      BTMHIDDeviceOpen()
 * Inputs:        payload
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMHIDDeviceOpen.
 ******************************************************************************/
static STATUS BTMHIDDeviceOpen()
{
    STATUS status = NOT_OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMHIDDeviceOpen: Opening %s ",f_rcu_hid_info.path));

    do
    {
        f_rcu_hid_info.fd = open((const char*)f_rcu_hid_info.path, O_RDONLY | O_NONBLOCK);
        if(f_rcu_hid_info.fd == INVALID_FILE_HANDLE)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BTMHIDDeviceOpen: open failed = %s fd = %d", f_rcu_hid_info.path, f_rcu_hid_info.fd));
            break;
        }

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "BTMHIDDeviceOpen: HID device node = %s successfully opened fd = %d",f_rcu_hid_info.path, f_rcu_hid_info.fd));
#ifndef ENABLE_BTM_BLUETOOTH_MTKSDK
        SHIM_SetRepeatKeyInterval(f_rcu_hid_info.fd);
#endif
        f_rcu_hid_info.path_resolved = TRUE;
        HDISHIM_USERIO_AddBTDevice((int)f_rcu_hid_info.fd);
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
        f_rcu_hid_info.cc_fd = open((const char*)f_rcu_hid_info.cc_path, O_RDONLY | O_NONBLOCK);
        if(f_rcu_hid_info.cc_fd == INVALID_FILE_HANDLE)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "BTMHIDDeviceOpen: open failed = %s fd = %d", f_rcu_hid_info.cc_path, f_rcu_hid_info.cc_fd));
            break;
        }

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "BTMHIDDeviceOpen: HID device node = %s successfully opened fd = %d",f_rcu_hid_info.cc_path, f_rcu_hid_info.cc_fd));
        //SHIM_SetRepeatKeyInterval(f_rcu_hid_info.fd);
        f_rcu_hid_info.path_resolved = TRUE;
        HDISHIM_USERIO_AddBTDevice((int)f_rcu_hid_info.cc_fd);
#endif
        status = OK;
    }while(0);

    return status;
}

/******************************************************************************
 * Function:      BTMHIDDevicePathResolutionTimerCB()
 * Inputs:        timer_id, user_data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMHIDDevicePathResolutionTimerCB.
 ******************************************************************************/
static void BTMHIDDevicePathResolutionTimerCB(ULONG timer_id, TAG user_data)
{
    BTM_PL_HID_PATH_RESOLUTION_TIMER_EXPIRED expiry;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    expiry.timer_id = timer_id;
    expiry.user_data = user_data;

    if (OSQEasyPost(
            &expiry,
            sizeof (BTM_PL_HID_PATH_RESOLUTION_TIMER_EXPIRED),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_HID_PATH_RESOLUTION_TIMER_EXPIRED) != OK)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION,
                "Posting BTM_EV_HID_PATH_RESOLUTION_TIMER_EXPIRED failed"));
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Exit"));
}

/******************************************************************************
 * Function:      BTMHandleHIDPathResolutionTimerExpired()
 * Inputs:        timer_id, user_data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMHandleHIDPathResolutionTimerExpired.
 ******************************************************************************/
STATUS BTMHandleHIDPathResolutionTimerExpired(ULONG timer_id, TAG user_data)
{
    STATUS  status = NOT_OK;
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
    char szMacAddr[BTM_DEVICE_ADDRESS_LENGTH] = {0};
#endif    
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    SHIM_BlinkCommandLED();

    if((f_rcu_hid_info.timer_id == timer_id) && (0 == strcmp((const char*)f_rcu_hid_info.address, (char *) user_data)))
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,
                "Path Resolution timer expired (TimerID 0x%X, user_data %s )",
                timer_id,
                user_data));
#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
        BTMHIDReverseAddress((const char*)f_rcu_hid_info.address,szMacAddr);
        if(OK == (status = BTMRD_GetDeviceMountPathByName(szMacAddr,"Airtel",(char*)f_rcu_hid_info.path)))
        {
            if(OK == (status = BTMRD_GetDeviceMountPathByName(szMacAddr,"Airtel Consumer Control",(char*)f_rcu_hid_info.cc_path)))
            {
                status = BTMHIDDeviceOpen();
            }
        }
#else
        if(OK == BTMRD_GetDeviceMountPath((const char*)f_rcu_hid_info.address, (char*)f_rcu_hid_info.path))
        {
            status = BTMHIDDeviceOpen();
        }
#endif
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_LOW_REPORT,"status = %d f_rcu_hid_info.retry_iteration = %d time = %lu", status, f_rcu_hid_info.retry_iteration, OSTimeGet()));

        if(OK == status)
        {
            f_rcu_hid_info.retry_iteration = 0;
        }
        else
        {
            if(f_rcu_hid_info.retry_iteration <= MAX_RETRY_ITERATION)
            {
                /* Not able to determine the hid input event path now , retry asynchronously */
                if (APISetTimerCallback(
                                (BTM_HID_PATH_RESOLUTION_TIMEOUT * f_rcu_hid_info.retry_iteration),
                                (TAG)f_rcu_hid_info.address,
                                BTMHIDDevicePathResolutionTimerCB,
                                &f_rcu_hid_info.timer_id) != OK)
                {
                    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "timer set address = %s timer_id = %d delay = %d", f_rcu_hid_info.address, f_rcu_hid_info.timer_id, (BTM_HID_PATH_RESOLUTION_TIMEOUT * f_rcu_hid_info.retry_iteration)));
                }
                ++f_rcu_hid_info.retry_iteration;
            }
            else
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Max retry reached { %d }", f_rcu_hid_info.retry_iteration));
                f_rcu_hid_info.retry_iteration = 0;
            }
        }
    }
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Exit"));

    return status;
}
/******************************************************************************
 * Function:      BTMHIDPollErrorHandle()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       void
 * Description:   RCU key event polling error handling
 ******************************************************************************/
void BTMHIDPollErrorHandle(void)
{
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "Entry"));
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Close RCU HID device fd {addr = %s}", (char *)f_rcu_hid_info.address));
    BTMHIDDeviceDisconnect((char *)f_rcu_hid_info.address);
    BTMHIDDeviceReset();
}
