/*****************************************************************************
*  Copyright (c) 2012  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Wifi device configuration
*  File Name           : trwifidev.c
*  Author              : Thangarasu K
*  Originated          : 12 Jan 2012
*
*  Description         : Wifi device configuration.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.5  $$Author:   thangarasuk  $$Date:   Jan 12 2012 15:00:28  $
*
******************************************************************************/
#ifdef STBS /*CQ1279810*/
#include <stdio.h>
#endif
#ifdef ENABLE_WIFI_SUPPORT
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#if CORE >= 40
#include "xtvtypes.h"
#endif

/*HDI Includes */
#include "hdicore.h"
#include "hditype.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apirtc.h"

/* Intermodule includes */
#include "rtc.h"
#include "coretask.h"
#include "coredbg.h"
#include "ipevent.h"

/* Intramodule includes */
#include "mwusbif_wifi.h"
#include "trwifidev.h"
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "hmc_nwmgr.h"
#endif

typedef struct _wifi_global_info
{
    ULONG num_results;          /* to store the number of entries got by the SHIM */
                                /* This global will updated with num_scan_entries given by SHIM during NUMBER_OF_SCAN_RESULT
                                   Get function */
    ULONG timer_id;             /* timer id */
                                /* This is the output of the TimerSetTimerEx.*/
                                /* The same timer_id should be used while clearing the timer */
    UBYTE timer_source_id;      /* timer source id */
    UBYTE timer_wifi_operation; /* timer wifi operation */
    BOOLEAN timer_start_flag;   /* timer start flag */
                                /* This flag will be set when Timer is running and has to be reset after clearing the timer */
    UBYTE device_num;           /* device number */
    BOOLEAN wifi_dev_select_flag;   /* Whether Wifi device is selected as network device */
    UBYTE wifi_dev_state;           /* Whether wifi device is active */
    UBYTE wifi_interface_name[MAX_IFACE_NAME_LENGTH]; /* global variable which is used
                                                       to get the interface name during open the wifi device NW Interface*/
#ifdef FEATURE_WIFI_AP_SUPPORT
    UBYTE wifi_master_interface_name[MAX_IFACE_NAME_LENGTH]; /* global variable which is used
                                                       to get the master interface name during open the wifi device NW Interface*/
    UBYTE wifi_master_mode;
#endif
    WIFI_CONNECTION_INFO    connection_info;
    BOOLEAN                 connect_retry_done_flag;
}WIFI_GLOBAL_INFO;

extern OS_EVENT *wifi_sync_sem;

extern STATUS SetDefaultIfaceName(UBYTE *iface_name);

#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
extern void SetDiagInterfaceConfig(UBYTE *iface_name);
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH) */

extern STATUS CoreGetPnPDeviceInfo(PNP_DEVICE_INFO_EX *pnp_dev_info, USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type);

static STATUS WifiSemLock(void);

static STATUS WifiSemUnLock(void);

static STATUS WifiCheckAndDoRetryConnectAtTimeout(BOOLEAN *retry_done_flag);

static STATUS WifiNetworkConnectionConfiguration(UBYTE *wifi_name, NW_DEVICE_CARRIER_STATUS carrier_status);

static STATUS WifiStateTransNotAttachToAttach(UBYTE *wifi_name);

static STATUS WifiStateTransAttachToDettach(UBYTE *wifi_name);

static STATUS WifiStateTransApConnectToDettach(UBYTE *wifi_name);

static STATUS WifiStateTransApConnectToApDisconnect(UBYTE *wifi_name);

static STATUS WifiStateTransNetworkConnectToDetach(UBYTE *wifi_name);

static STATUS WifiStateTransNetworkConnectToApDisconnect(UBYTE *wifi_name);

static STATUS WifiStateTransAttachToApConnect(UBYTE *wifi_name);

static STATUS WifiSetActiveWiFiDeviceName(UBYTE* wifi_name);

static void WifiCopyScanInfo(WIFI_AP_SCAN_INFO *scan_informations, WIFI_AP_SCAN_INFO_EX *scan_informations_ex);

static void WifiCopyApInfo(WIFI_AP_INFO *ap_info, WIFI_AP_INFO_EX *ap_info_ex);

typedef  STATUS (* StateTransition) (UBYTE *wifi_name);

static WIFI_GLOBAL_INFO f_wifi_globals_info = {0};

static StateTransition StateTransition_Fun[WIFI_DEV_STATE_MAX_VALUE][WIFI_DEV_STATE_MAX_VALUE] =
{
                    /*NOT_AVAILABLE*/                      /*AVAILABLE*/                              /*CONNECTED_TO_AP*/               /*NETWORKCONNECT*/
/*NOT_AVAILABLE*/   {NULL,                                 WifiStateTransNotAttachToAttach,          NULL,                             NULL},
/*AVAILABLE*/       {WifiStateTransAttachToDettach,        NULL,                                      WifiStateTransAttachToApConnect, NULL},
/*CONNECTED_TO_AP*/ {WifiStateTransApConnectToDettach,    WifiStateTransApConnectToApDisconnect,    NULL,                             NULL},
/*NETWORKCONNECT*/  {WifiStateTransNetworkConnectToDetach,WifiStateTransNetworkConnectToApDisconnect,NULL,                            NULL}
};

/*******************************************************************************
 *
 *  Function Name : WifiSemLock
 *  Description   : To pend the calling function
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiSemLock(void)
{
    UBYTE err = OS_NO_ERR;

    OSSemPend(wifi_sync_sem, 0, &err);
    if(OS_NO_ERR != err)
    {
        WIFI_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"WifiSemLock", "OSSemPend failed %d", err));
    }

    return (STATUS)err;
}

/*******************************************************************************
 *
 *  Function Name : WifiSemUnLock
 *  Description   : To pend the calling function
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiSemUnLock(void)
{
    STATUS ret_status = OK;

    ret_status = OSSemPost(wifi_sync_sem);
    if(OK != ret_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"WifiSemUnLock", "OSSemPost failed %d", ret_status));
    }

    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiCheckAndDoRetryConnectAtTimeout
 *
 *   brief             : Incase of connect_timeout, connection with another algorithm type of WEP
 *                       done by this function
 *
 *   param[in]         : none
 *
 *   param[out]        : BOOLEAN *retry_done_flag
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiCheckAndDoRetryConnectAtTimeout(BOOLEAN *retry_done_flag)
{
    STATUS ret_status = OK;
    WIFI_CONNECTION_INFO connection_info;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckAndDoRetryConnectAtTimeout","enter"));

    do
    {
        if(NULL == retry_done_flag)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiCheckAndDoRetryConnectAtTimeout","retry_done_flag is NULL"));
            break;
        }

        *retry_done_flag = FALSE;

        /* If retry is already done, do not retry second time */
        if(TRUE == f_wifi_globals_info.connect_retry_done_flag)
        {
            ret_status = OK;
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckAndDoRetryConnectAtTimeout",
                "Already retry connect happened"));
            break;
        }

        switch(f_wifi_globals_info.connection_info.encryption_info.encryption_type)
        {
            case WIFI_ENCRYPTION_WEP64:
            case WIFI_ENCRYPTION_WEP128:
            {
                /* Retry connect is applicable for WPF64 and WEP128 only */

                memset(&connection_info, 0, sizeof(WIFI_CONNECTION_INFO));
                /* Incase of connect_timeout, connection with another algorithm type of WEP needs to be tried */
                memcpy(&connection_info, &f_wifi_globals_info.connection_info, sizeof(WIFI_CONNECTION_INFO));

                if(WIFI_ENCRYPTION_WEP64 == f_wifi_globals_info.connection_info.encryption_info.encryption_type)
                {
                    connection_info.encryption_info.encryption.wifi_wep64.auth_alg =
                        (WIFI_WEP_AUTH_ALG_OPEN == f_wifi_globals_info.connection_info.encryption_info.encryption.wifi_wep64.auth_alg) ? WIFI_WEP_AUTH_ALG_SHARED_KEY : WIFI_WEP_AUTH_ALG_OPEN;
                }
                else
                {
                    connection_info.encryption_info.encryption.wifi_wep128.auth_alg =
                        (WIFI_WEP_AUTH_ALG_OPEN == f_wifi_globals_info.connection_info.encryption_info.encryption.wifi_wep128.auth_alg) ? WIFI_WEP_AUTH_ALG_SHARED_KEY : WIFI_WEP_AUTH_ALG_OPEN;
                }

                WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckAndDoRetryConnectAtTimeout",
                    "Retry connect is going to happen encryption_type = %d",
                    connection_info.encryption_info.encryption_type));

                /*disconnect should call before calling connect*/
                ret_status = MHCMWIF_WifiDisconnectAp(f_wifi_globals_info.wifi_interface_name);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiCheckAndDoRetryConnectAtTimeout",
                            "MHCMWIF_WifiDisconnectAp is Failed status : %d",ret_status));
                    break;
                }

                /* Request for connect */
                ret_status = MHCMWIF_WifiConnectAp(
                    f_wifi_globals_info.wifi_interface_name,
                    f_wifi_globals_info.device_num,
                    &connection_info);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiCheckAndDoRetryConnectAtTimeout",
                            "MHCMWIF_WifiConnectAp is Failed status : %d",ret_status));
                    break;
                }
                /*Retry has happen once. No more retry*/
                /*CQ:1153018  - [Wi-fi][Evol aura]WPS-PBC method is failing on network connection*/
                f_wifi_globals_info.connect_retry_done_flag = TRUE;

                /* Update the retry done flag as true */
                *retry_done_flag = TRUE;

                /* Start the timer since retry connect is requested */
                ret_status = TimerSetTimerEx(&f_wifi_globals_info.timer_id,
                    ((connection_info.time_out_value * TIMER_TICKS_PER_SEC)/MILLISECS_PER_SEC),
                    IP_EV_QUEUE,
                    IP_TASK,
                    OSGetTaskID(),
                    IP_EV_WIFI_OPERATION_TIMEOUT);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiCheckAndDoRetryConnectAtTimeout",
                            "TimerSetTimerEx is Failed status : %d",ret_status));
                    break;
                }
                /* Update globals */
                f_wifi_globals_info.timer_source_id       = OSGetTaskID();
                f_wifi_globals_info.timer_wifi_operation  = (UBYTE)WIFI_OPERATION_CONNECT;
                f_wifi_globals_info.timer_start_flag      = TRUE;
            }
            break;

            default:
                WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckAndDoRetryConnectAtTimeout",
                    "No retry connect is required"));
            break;
        }
    }
    while(FALSE);

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckAndDoRetryConnectAtTimeout",
        "exit ret_status = %d", ret_status));
    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiStateTransNotAttachToAttach
 *
 *   brief             : Wifi device is attached
 *                       1. Inform to Engine about attach
 *                       2. Store Device information
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransNotAttachToAttach(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiStateTransNotAttachToAttach","entry"));

    /*
     * 1. Inform to Engine about attach
     * 2. Store Device information
     */
     /* These are already covered in CORENotifyPnPDeviceInfo() function */

    /* Set device name as active device */
    ret_status = WifiSetActiveWiFiDeviceName(wifi_name);
    if(OK != ret_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransNotAttachToAttach",
            "WifiSetActiveWiFiDeviceName Failed status : %d",ret_status));
    }
    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiStateTransAttachToDettach
 *
 *   brief             : Wifi device is detached
 *                       1. Inform to Engine about detach
 *                       2. Store Device information
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransAttachToDettach(UBYTE *wifi_name)
{
    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiStateTransAttachToDettach","entry"));

    /*
     * 1. Inform to Engine about detach
     * 2. Store Device information
     */

    /* These are already covered in CORENotifyPnPDeviceInfo() function */
    return OK;
}

/******************************************************************************
 *   Function Name     : WifiStateTransApConnectToDettach
 *
 *   brief             : Wifi device is moved from AP connected to detached state
 *                       1. Inform to Engine about detach
 *                       2. Store Device information
 *                       3. Closing the existing Wi-Fi connection
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransApConnectToDettach(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;
    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiStateTransApConnectToDettach","entry"));

    /*
     * 1. Inform to Engine about detach
     * 2. Store Device information
     */

    /* These are already covered in CORENotifyPnPDeviceInfo() function */

    /* CQ1275318 */
    /* After Wi-Fi dongle is removed, we have to close the existing Wi-Fi connection with that dongle */
    ret_status = WifiNetworkConnectionConfiguration(wifi_name, NW_DEV_CARRIER_NOT_DETECTED);
    if(OK != ret_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransApConnectToDettach",
            "WifiNetworkConnectionConfiguration Failed status : %d",ret_status));
    }

    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiStateTransApConnectToApDisconnect
 *
 *   brief             : Wifi device is moved from AP connected to AP disconnect state
 *                       1. State update
 *                       2. Closing the existing Wi-Fi connection
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransApConnectToApDisconnect(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;
    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiStateTransApConnectToApDisconnect","entry"));

    /*
     * 1. State update
     */

    /* This is already covered in WifiSetDeviceState() function */

    /* CQ1275318 */
    /* After Access Point disconnet, we have to close the existing Wi-Fi connection */
    ret_status = WifiNetworkConnectionConfiguration(wifi_name, NW_DEV_CARRIER_NOT_DETECTED);
    if(OK != ret_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransApConnectToApDisconnect",
            "WifiNetworkConnectionConfiguration Failed status : %d",ret_status));
    }

    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiStateTransNetworkConnectToDetach
 *
 *   brief             : Wifi device is moved from network connected to detached state
 *                       1. Inform to Engine about detach
 *                       2. Store Device information
 *                       3. Close network connection
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransNetworkConnectToDetach(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiStateTransNetworkConnectToDetach","entry"));

    /*
     * 1. Inform to Engine about detach
     * 2. Store Device information
     * 3. Close network connection
     */

    /* First two are already covered in CORENotifyPnPDeviceInfo() function */

    ret_status = WifiNetworkConnectionConfiguration(wifi_name, NW_DEV_CARRIER_NOT_DETECTED);
    if(OK != ret_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransNetworkConnectToDetach",
            "WifiNetworkConnectionConfiguration Failed status : %d",ret_status));
    }

    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiStateTransNetworkConnectToApDisconnect
 *
 *   brief             : Wifi device is moved from network connected to AP Disconnect
 *                       1. Close network connection
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransNetworkConnectToApDisconnect(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiStateTransNetworkConnectToApDisconnect","entry"));

    /*
     * 1. Close network connection
     */

    ret_status = WifiNetworkConnectionConfiguration(wifi_name, NW_DEV_CARRIER_NOT_DETECTED);
    if(OK != ret_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransNetworkConnectToApDisconnect",
            "WifiNetworkConnectionConfiguration Failed status : %d",ret_status));
    }

    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiStateTransAttachToApConnect
 *
 *   brief             : Wifi device is moved from attached to AP Connect
 *                       1. If Wifi device is slected for network connection
 *                           - Set the device name
 *                           - Make the network connection by posting event to IP task
 *
 *   param[in]         : UBYTE *wifi_name
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiStateTransAttachToApConnect(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "WifiStateTransAttachToApConnect","entry"));

    /*
     *
     * 1. If Wifi device is slected for network connection,
     *      - Set the device name
     *      - Make the network connection by posting event to IP task
     */

    do
    {
        if(NULL == wifi_name)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "WifiStateTransAttachToApConnect",
                "wifi_name is NULL"));
            break;
        }
        /* CQ 01273315 */
        /* If WiFi is selected as preferred interface then only
           set the interface name with WiFi interface name */
        if(FALSE == f_wifi_globals_info.wifi_dev_select_flag)
        {
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                            "WifiStateTransAttachToApConnect",
                            "Interface selectetd is not WiFi"));
            ret_status = OK;    /* CQ1280539 */
            break;
        }

/* 
 * Id dynamic switching b/w Eth and WiFi is not enabled then set the wifi dev name here.
 * In Dynamic switching case it will be done once after the interface selection.
 */
#ifndef ENABLE_DYNAMIC_RETURNPATH
        ret_status = SetDefaultIfaceName(wifi_name);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransAttachToApConnect",
                "SetDefaultIfaceName Failed status : %d",ret_status));
            break;
        }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
        SetDiagInterfaceConfig(wifi_name);
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH) */

        ret_status = WifiNetworkConnectionConfiguration(wifi_name, NW_DEV_CARRIER_DETECTED);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiStateTransAttachToApConnect",
                "WifiNetworkConnectionConfiguration Failed status : %d",ret_status));
            break;
        }
    }
    while(FALSE);

    WIFI_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,
        "WifiStateTransAttachToApConnect","exit ret_status : %d",ret_status));

    return (ret_status);
}

/******************************************************************************
 *   Function Name     : WifiNetworkConnectionConfiguration
 *
 *   brief             : Network connection configuration
 *                       Post event to IP task for doing network related configuration
 *
 *   param[in]         : UBYTE *wifi_name
 *   param[in]         : NW_DEVICE_CARRIER_STATUS carrier_status
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiNetworkConnectionConfiguration(UBYTE *wifi_name, NW_DEVICE_CARRIER_STATUS carrier_status)
{
    STATUS ret_status = NOT_OK;
    IP_PL_NW_DEV_CARRIER_STATUS pl_nw_dev_carrier_status;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiNetworkConnectionConfiguration","entry"));

    do
    {
        /* Validate the carrier ret_status */
        if((carrier_status != NW_DEV_CARRIER_DETECTED) &&
           (carrier_status != NW_DEV_CARRIER_NOT_DETECTED))
        {
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiNetworkConnectionConfiguration",
                "invalid carrier_status : %d",carrier_status));
            break;
        }

        /* CQ1275318 */
        /* If the preferred interface is Wi-Fi, then only we should post the status
           to IP task. Because this code flow is specific to Wi-Fi */
        if(FALSE == f_wifi_globals_info.wifi_dev_select_flag)
        {
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                            "WifiNetworkConnectionConfiguration",
                            "Interface selectetd is not WiFi"));
            ret_status = OK;
            break;
        }

        memset(&pl_nw_dev_carrier_status, 0, sizeof(IP_PL_NW_DEV_CARRIER_STATUS));

        /* Post event to IP task for doing network related configuration */
        pl_nw_dev_carrier_status.carrier_status = carrier_status;
        memcpy(pl_nw_dev_carrier_status.iface_name, wifi_name, MAX_IFACE_NAME_LENGTH);
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        ret_status = OSQEasyPost(&pl_nw_dev_carrier_status,
            sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
            HMC_NWMGR_EV_QUEUE,
            OSGetTaskID(),
            HMC_NWMGR_TASK,
            HMC_NWMGR_MSG_CARRIER_STATUS);

        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiNetworkConnectionConfiguration",
            "posting wifi carrier status to HMC_NWMGR_TASK return status : %d",ret_status));

#else
        ret_status = OSQEasyPost(&pl_nw_dev_carrier_status,
            sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
            IP_EV_QUEUE,
            OSGetTaskID(),
            IP_TASK,
            IP_EV_NW_DEVICE_CARRIER_STATUS);
#endif
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiNetworkConnectionConfiguration",
                "OSQEasyPost Failed status : %d",ret_status));
            break;
        }
    }
    while(FALSE);

    return ret_status;
}

/******************************************************************************
 *   Function Name : WifiSetActiveWiFiDeviceName
 *   brief         : used to set the wifi_device_name which is active to the global
 *                   wifi_interface_name.
 *
 *   param[in]     : UBYTE* wifi_name
 *
 *   param[out]    : none
 *
 *   return        : STATUS
 *                 : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS WifiSetActiveWiFiDeviceName(UBYTE* wifi_name)
{
    STATUS ret_status = OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetActiveWiFiDeviceName","entry"));

    do
    {
        if(NULL == wifi_name)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetActiveWiFiDeviceName","wifi_name is NULL"));
            break;
        }

        memcpy(f_wifi_globals_info.wifi_interface_name, wifi_name, MAX_IFACE_NAME_LENGTH);

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetActiveWiFiDeviceName",
            "wifi_name = %s",f_wifi_globals_info.wifi_interface_name));
    }
    while(FALSE);

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetActiveWiFiDeviceName","exit Status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *   Function Name : WifiCopyScanInfo
 *   brief         : Function copies the scan info details from the _ex struct
 *                   into the older struct, without the primary_channel field.
 *                   CQ1460585
 *
 *   param[in]     : * scan_informations_ex
 *
 *   param[out]    : * scan_informations
 *
 *   return        : none
 *
 ******************************************************************************/
static void WifiCopyScanInfo(WIFI_AP_SCAN_INFO *scan_informations, WIFI_AP_SCAN_INFO_EX *scan_informations_ex)
{
    /* store the scan result info into structure */
    memcpy((scan_informations->ap.access_point_name), (scan_informations_ex->ap.access_point_name), WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
    memcpy((scan_informations->ap.mac_address), (scan_informations_ex->ap.mac_address), WIFI_MAC_ADDR_MAX_LENGTH);

    WifiCopyApInfo(&(scan_informations->ap_info), &(scan_informations_ex->ap_info_ex));
}

/******************************************************************************
 *   Function Name : WifiCopyApInfo
 *   brief         : Function copies the AP info details, retrieved by using the
 *                   mac address, from the _ex struct into the older struct,
 *                   without the primary_channel field. CQ1460585
 *
 *   param[in]     : * ap_info_ex
 *
 *   param[out]    : * ap_info
 *
 *   return        : none
 *
 ******************************************************************************/
static void WifiCopyApInfo(WIFI_AP_INFO *ap_info, WIFI_AP_INFO_EX *ap_info_ex)
{

    ap_info->standards                  = ap_info_ex->standards;
    ap_info->operating_mode             = ap_info_ex->operating_mode;
    ap_info->rx_signal_strength         = ap_info_ex->rx_signal_strength;
    ap_info->valid_wps_info             = ap_info_ex->valid_wps_info;

    memcpy((ap_info->encryptions), ap_info_ex->encryptions,
                        (WIFI_MAX_NUMBER_ENCRYPTIONS * sizeof(WIFI_ENCRYPTION_INFO)));
    memcpy(&(ap_info->wps_info), &(ap_info_ex->wps_info), sizeof(WIFI_WPS_INFO));
    memcpy((ap_info->regulatory_domain), ap_info_ex->regulatory_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
}

/******************************************************************************
 *   Function Name   : WifiGetParam
 *   brief           : This function is used to get the wifi information based on
 *                     get_param_type.
 *                     Information such as wifi_capabilities,scan result, AP Info,
 *                     WPS Credential Info and WPS Device password.
 *
 *   param[in]       : UBYTE device_number
 *                   : WIFI_GET_PARAM_TYPE get_param_type
 *   param[in/out]   : WIFI_GET_PARAM *get_param
 *                     In this info will be get fill.
 *   return          : STATUS
 *                     OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    ULONG ap_info_index = 0;
    WIFI_AP_SCAN_INFO_EX scan_info_ex = {{{0}}};
    WIFI_AP_INFO_EX      ap_info_ex   = {{{0}}};
    BOOLEAN while_loop_counter = FALSE;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetParam","entry"));

    do
    {
        if(NULL == get_param)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam","get_param is NULL"));
            break;
        }

        /* get the wifi device name here from the given device number */
        ret_status = WiFiGetDeviceName(device_number, wifi_name);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                    "WiFiGetDeviceName is failed = %d",ret_status));
            break;
        }

        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                    "WifiSemLock is failed = %d",sem_status));
            break;
        }

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                "WiFiDeviceName = %s",wifi_name));

        /* based on the get_param_type does the appropriate functions */
        switch(get_param_type)
        {
            case WIFI_GET_PARAM_DEVICE_CAPABILITIES:
            {
                if(NULL == get_param->wifi_capabilities)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "wifi_capabilities is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiGetDeviceCapability(wifi_name, get_param->wifi_capabilities);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGetDeviceCapability is failed = %d",ret_status));
                }
                break;
            }
            case WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT:
            {
                if(NULL == get_param->num_scan_entries)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "num_scan_entries is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiGetNumScanResultEntries(wifi_name, get_param->num_scan_entries);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGetNumScanResultEntries is failed = %d",ret_status));
                    ret_status = NOT_OK;
                    break;
                }
                /* store the num_scan_entries into global variable. This is needed in retrieve the scan result info */
                f_wifi_globals_info.num_results = *(get_param->num_scan_entries);
                break;
            }

            case WIFI_GET_PARAM_SCAN_RESULT:
            {
                if(NULL == get_param->scan_info)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "scan_info is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if((get_param->scan_info->start_index + get_param->scan_info->num_scan_results) > f_wifi_globals_info.num_results)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "Invalid Range","status : %d",ret_status));
                    ret_status = NOT_OK;
                    break;
                }

                for(ap_info_index = 0; ap_info_index < get_param->scan_info->num_scan_results; ap_info_index++)
                {
                    memset(&scan_info_ex, 0, sizeof(WIFI_AP_SCAN_INFO_EX));

                    ret_status = MHCMWIF_WifiGetScanResults(
                        wifi_name, get_param->scan_info->start_index + ap_info_index,
                            &scan_info_ex);

                    if(ret_status != OK)
                    {
                        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                               "MHCMWIF_WifiGetScanResults is failed = %d",ret_status));
                        break;
                    }

                    WifiCopyScanInfo(&(get_param->scan_info->scan_informations[ap_info_index]), &scan_info_ex);
                }
                break;
            }

            case WIFI_GET_PARAM_SCAN_RESULT_EX:
            {
                if(NULL == get_param->scan_info_ex)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "scan_info_ex is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if((get_param->scan_info_ex->start_index + get_param->scan_info_ex->num_scan_results) > f_wifi_globals_info.num_results)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "Invalid Range","status : %d",ret_status));
                    ret_status = NOT_OK;
                    break;
                }

                for(ap_info_index = 0; ap_info_index < get_param->scan_info_ex->num_scan_results; ap_info_index++)
                {
                    ret_status = MHCMWIF_WifiGetScanResults(
                        wifi_name, get_param->scan_info_ex->start_index + ap_info_index,
                        &(get_param->scan_info_ex->scan_informations_ex[ap_info_index]));
                    if(ret_status != OK)
                    {
                        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                               "MHCMWIF_WifiGetScanResults is failed = %d",ret_status));
                        break;
                    }
                }
                break;
            }

            case WIFI_GET_PARAM_AP_INFO_WITH_MAC:
            {
                if(NULL == get_param->ap_information)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "ap_information is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if(NULL == get_param->ap_information->mac_addr)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "mac_addr is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiGetApInfo(wifi_name,
                    get_param->ap_information->mac_addr,
                            &ap_info_ex);

                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGetApInfo is failed = %d",ret_status));
                    break;
                }

                WifiCopyApInfo(&(get_param->ap_information->ap_info), &ap_info_ex);
                break;
            }

            case WIFI_GET_PARAM_AP_INFO_WITH_MAC_EX:
            {
                if(NULL == get_param->ap_information_ex)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "ap_information is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if(NULL == get_param->ap_information_ex->mac_addr)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "mac_addr is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiGetApInfo(wifi_name,
                    get_param->ap_information_ex->mac_addr,
                    &(get_param->ap_information_ex->ap_info_ex));
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "WifiGetParam",
                            "MHCMWIF_WifiGetApInfo is failed = %d", ret_status));
                    break;
                }
                break;
            }

            case WIFI_GET_PARAM_WPS_CREDENTIALS:
            {
                if(NULL == get_param->credentials)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "credentials is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiGetWpsCredentials(wifi_name, get_param->credentials);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGetWpsCredentials is failed = %d",ret_status));
                    break;
                }
                break;
            }

            case WIFI_GET_PARAM_WPS_GENERATED_PASSWORD:
            {

                if(NULL == get_param->device_pwd)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                        "device_pwd is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiGenerateWpsDevicePwd(wifi_name, get_param->device_pwd);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGenerateWpsDevicePwd is failed = %d",ret_status));
                    break;
                }
                break;
            }

            case WIFI_GET_PARAM_CONNECTED_AP_SSID_AND_MAC:
            {
                /* Null pointer check */
                if(NULL == get_param->connected_ap)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                        "connected_ap is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                /* Get Access Point information */
                ret_status = MHCMWIF_WifiGetConnectedAccessPointInfo(wifi_name, get_param->connected_ap);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGetConnectedAccessPointInfo is failed = %d",ret_status));
                    break;
                }
                break;
            }
            case WIFI_GET_PARAM_CONNECTED_AP_INFO_EX:
            {
                /* Null pointer check */
                if(NULL == get_param->connected_ap_ex)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                        "connected_ap_ex is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                /* Get Access Point information */
                ret_status = MHCMWIF_WifiGetConnectedAccessPointInfoEx(wifi_name, get_param->connected_ap_ex);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                            "MHCMWIF_WifiGetConnectedAccessPointInfoEx is failed = %d",ret_status));
                    break;
                }
                break;
            }

            /* ULive01298071
             * As part of the above CR, it is possible get the signal streangth
             * of the connected AP whenever APP wants.
             */
            case WIFI_GET_PARAM_CONNECTED_AP_SIGNAL_STRENGTH:
            {
                /* Null pointer check */
                if(NULL == get_param->signal_strength)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam", 
                        "signal_strength is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                /* Get Signal Strength of Connected Access Point */
                ret_status = MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint(
                                      wifi_name,
                                      get_param->signal_strength);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetParam", 
                            "MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint ret_status = %d", 
                            ret_status));
                    break;
                }
                break;
            }
            case WIFI_GET_PARAM_AP_BAND_INFO:
            {
                /* Null pointer check */
                if(NULL == get_param->ap_band_info)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam", 
                        "band_info is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                /* Get operating band of the connected Access Point */
                ret_status = MHCMWIF_WifiGetAPBandInfo(wifi_name,
                                get_param->ap_band_info->mac_addr,
                                &(get_param->ap_band_info->band_info));
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetParam", 
                            "MHCMWIF_WifiGetApBandInfo ret_status = %d", 
                            ret_status));
                    break;
                }
                break;
            }
            default:
                break;
        }
    }
    while(while_loop_counter);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
           WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                "WifiSemUnLock is failed = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetParam","exit status : %d",(ret_status|sem_status)));

    return (ret_status|sem_status);
}

/******************************************************************************
 *   Function Name     : WifiSetParam
 *
 *   brief             : Used to set the power mode and also used to configure the interface.
 *
 *   param[in]         : UBYTE device_number
 *                     : WIFI_SET_PARAM_TYPE set_param_type
 *                     : WIFI_SET_PARAM *set_param
 *   param[out]        : none
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetParam(UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetParam","entry"));

    do
    {
        if(NULL == set_param)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam","set_param is NULL"));
            break;
        }

        ret_status = WiFiGetDeviceName(device_number, wifi_name);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                "WiFiGetDeviceName is failed = %d",ret_status));
            break;
        }

        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                    "WifiSemLock is failed = %d",sem_status));
            break;
        }

        switch(set_param_type)
        {
            case WIFI_SET_PARAM_POWER_MODE:
            {
                if(NULL == set_param->power_state)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                    "set_param->power_state is NULL"));
                    ret_status = NOT_OK;
                    break;
                }
                WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetParam",
                        "wifi_name = %s, power_state = %d",wifi_name, (*(set_param->power_state))));

                /* set power mode */
                ret_status = MHCMWIF_WifiSetPowerControl(wifi_name, set_param->power_state);
#ifdef WIFI_DEFER_RESET
		if(f_wifi_globals_info.wifi_dev_state == WIFI_DEV_STATE_DEV_NOT_AVAILABLE)
		{
			if((*(set_param->power_state)) == 0x01)
			{
				MHCMWIF_WifiResetParam(device_number);
			}
		}	
#endif
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                        "MHCMWIF_WifiSetPowerControl is failed = %d",ret_status));
                    break;
                }
                break;
            }

            case WIFI_SET_PARAM_INTERFACE_CONFIGURATION :
            {
                if(NULL == (set_param->interface_config))
                {
                    ret_status = NOT_OK;
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                             "set_param->interface_config is NULL"));
                    break;
                }
                WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetParam",
                    "wifi_name = %s, operating_mode = %d",wifi_name, set_param->interface_config->operating_mode));

                /* Interface configure */
                ret_status = MHCMWIF_WifiConfigureInterface(wifi_name, set_param->interface_config);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                        "MHCMWIF_WifiConfigureInterface is failed = %d",ret_status));
                    break;
                }
                break;
            }

            case WIFI_SET_PARAM_INTERFACE_CONFIGURATION_EX :
            {
                if(NULL == (set_param->interface_config_ex))
                {
                    ret_status = NOT_OK;
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                             "set_param->interface_config_ex is NULL"));
                    break;
                }
                WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetParam",
                    "wifi_name = %s, operating_mode = %d mesh_roaming = %d",wifi_name, set_param->interface_config_ex->operating_mode,set_param->interface_config_ex->roaming_state));

                /* Interface configure */
                ret_status = MHCMWIF_WifiConfigureInterfaceEx(wifi_name, set_param->interface_config_ex);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                        "MHCMWIF_WifiConfigureInterface is failed = %d",ret_status));
                    break;
                }
                break;
            }

            default :
            break;
        }
    }
    while(FALSE);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetParam",
                "WifiSemUnLock is failed = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetParam","exit status:%d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

/******************************************************************************
 *   Function Name     : WifiPerformOperation
 *
 *   brief             : This is used to perform different wifi related operations.
 *                       The operation will be performed based on the value of operation_type.
 *
 *   param[in]         : UBYTE device_number
 *                     : WIFI_OPERATION_TYPE operation_type
 *                     : WIFI_OPERATION_PARAM *operation_param
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiPerformOperation(UBYTE device_number, WIFI_OPERATION_TYPE operation_type, WIFI_OPERATION_PARAM *operation_param)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    WIFI_OPERATION_TYPE time_expiry_operation = WIFI_OPERATION_START_SCAN;
    BOOLEAN check_timer_expiry = FALSE;
    ULONG time_out_value = 0;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiPerformOperation","entry"));

    do
    {
        ret_status = WiFiGetDeviceName(device_number, wifi_name);
        if(ret_status != OK)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "WiFiGetDeviceName is failed = %d",ret_status));
        }

        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                    "WifiSemLock is failed = %d",sem_status));
            break;
        }

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiPerformOperation",
            "wifi_name = %s",wifi_name));

        switch(operation_type)
        {
            case WIFI_OPERATION_START_SCAN:
            {
                if(NULL == operation_param)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "operation_param is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if((NULL == operation_param->scan_request_info))
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "operation_param->scan_request_info is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if(0 == operation_param->scan_request_info->time_out_value)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                           "zero timeout value"));
                    ret_status = NOT_OK;
                    break;
                }

                f_wifi_globals_info.num_results = 0; /* reset. it is updated with new value after the success of
                                                           wifiGetNumScanResultEntries */
                ret_status = MHCMWIF_WifiScanRequest(
                    wifi_name,
                    device_number,
                    operation_param->scan_request_info);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiScanRequest is failed = %d",ret_status));
                    break;
                }
                time_out_value = operation_param->scan_request_info->time_out_value;
                break;
            }

            case WIFI_OPERATION_CANCEL_SCAN :
            {
                ret_status = MHCMWIF_WifiAbortScanRequest(wifi_name);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiAbortScanRequest is failed = %d",ret_status));
                    break;
                }
                time_expiry_operation = WIFI_OPERATION_START_SCAN;
                check_timer_expiry = TRUE;
                break;
            }

#ifdef FEATURE_WIFI_AP_SUPPORT

            case WIFI_OPERATION_CONFIGURE_ACCESS_POINT:
            {
                if(NULL == operation_param)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation is Failed",
                             "operation_param is NULL"));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = MHCMWIF_WifiConfigureAP((UBYTE*)wifi_name, device_number, operation_param->ap_config_params);
		    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WIFI_OPERATION_CONFIGURE_ACCESS_POINT","ret_status%d",ret_status));

                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiConfigureAP is Failed status : %d",ret_status));
                }
             }
             break;
#endif

            case WIFI_OPERATION_CONNECT:
            {
                if(NULL == operation_param)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation is Failed",
                            "operation_param is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if(0 == operation_param->connection_info->time_out_value)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                           "zero timeout value"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiConnectAp((UBYTE*)wifi_name, device_number, operation_param->connection_info);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiConnectAp is Failed status : %d",ret_status));
                    break;
                }

                /*for retry purpose in case of WEP*/
                if((WIFI_ENCRYPTION_WEP64 == operation_param->connection_info->encryption_info.encryption_type) ||
                   (WIFI_ENCRYPTION_WEP128 == operation_param->connection_info->encryption_info.encryption_type))
                {
                    memcpy(&f_wifi_globals_info.connection_info,
                    operation_param->connection_info,
                    sizeof(WIFI_CONNECTION_INFO));
                    f_wifi_globals_info.connect_retry_done_flag = FALSE;
                }
                /*CQ:1153018  - [Wi-fi][Evol aura]WPS-PBC method is failing on network connection*/
                else
                {
                    /*In case of other encryption type retry should not be happen*/
                    f_wifi_globals_info.connect_retry_done_flag = TRUE;
                    /*static global is reseted*/
                    memset(&f_wifi_globals_info.connection_info,0,sizeof(WIFI_CONNECTION_INFO));
                }
                time_out_value = operation_param->connection_info->time_out_value;
                break;
            }

            case WIFI_OPERATION_DISCONNECT:
            {
                ret_status = MHCMWIF_WifiDisconnectAp(wifi_name);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiDisconnectAp is Failed status : %d",ret_status));
                    break;
                }
                time_expiry_operation = WIFI_OPERATION_CONNECT;
                check_timer_expiry = TRUE;
                break;
            }

            case WIFI_OPERATION_START_WPS_REGISTRATION:
            {
                if(NULL == operation_param)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation Failed",
                            "operation_param is NULL"));
                    ret_status = NOT_OK;
                    break;
                }

                if(0 == operation_param->register_info->time_out_value)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                           "zero timeout value"));
                    ret_status = NOT_OK;
                    break;
                }

                ret_status = MHCMWIF_WifiStartWpsRegistration(wifi_name, device_number, operation_param->register_info);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiStartWpsRegistration Failed status : %d",ret_status));
                    break;
                }
                time_out_value = operation_param->register_info->time_out_value;
                break;
            }

            case WIFI_OPERATION_CANCEL_WPS_REGISTRATION:
            {
                ret_status = MHCMWIF_WifiCancelWpsRegistration(wifi_name);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                            "MHCMWIF_WifiCancelWpsRegistration Failed status : %d",ret_status));
                    break;
                }
                time_expiry_operation = WIFI_OPERATION_START_WPS_REGISTRATION;
                check_timer_expiry = TRUE;
                break;
            }
            default :
                break;
        }

        if(0 != time_out_value)
        {
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiPerformOperation",
                "TimerSetTimerEx wit timeout:%d",time_out_value));

            ret_status = TimerSetTimerEx(&f_wifi_globals_info.timer_id,
                ((time_out_value * TIMER_TICKS_PER_SEC)/MILLISECS_PER_SEC),
                IP_EV_QUEUE,
                IP_TASK,
                OSGetTaskID(),
                IP_EV_WIFI_OPERATION_TIMEOUT);
            if(OK != ret_status)
            {
                WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                        "TimerSetTimerEx is Failed status : %d",ret_status));
                break;
            }

            f_wifi_globals_info.timer_source_id       = OSGetTaskID();
            f_wifi_globals_info.timer_wifi_operation  = (UBYTE)operation_type;
            f_wifi_globals_info.timer_start_flag      = TRUE;
            f_wifi_globals_info.device_num = device_number;
        }

    }while(FALSE);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                "WifiSemUnLock is failed = %d",sem_status));
        }
    }

    if((OK == ret_status) && (WIFI_OPERATION_DISCONNECT == operation_type))
    {
        ret_status = WifiSetDeviceState(wifi_name, WIFI_DEV_STATE_DEV_AVAILABLE);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                    "WifiSetDeviceState is failed = %d",ret_status));
        }
    }

    if(TRUE == check_timer_expiry)
    {
        ret_status = WifiCheckTimerExpiry(time_expiry_operation);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiPerformOperation",
                    "WifiCheckTimerExpiry is failed = %d",ret_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiPerformOperation","exit status:%d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

/****************************************************************************
 *
 *  Function Name      :  WifiOperationTimeout
 *  Description        :  This function handles the wifi timeout events
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void HandleIpEvWifiOperationTimeout(void)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    PL_WIFI_EVENTS pnp_wifi_dev_status;
    ULONG wifi_event_to_app = 0x0;
    BOOLEAN retry_done_flag = FALSE;
    BOOLEAN timeout_notify_flag = FALSE;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "HandleIpEvWifiOperationTimeout","entry"));

    do
    {
        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetParam",
                    "WifiSemLock is failed = %d",sem_status));
            break;
        }

        memset(&pnp_wifi_dev_status, 0, sizeof(PL_WIFI_EVENTS));

        switch(f_wifi_globals_info.timer_wifi_operation)
        {
            case WIFI_OPERATION_START_SCAN:
            {
                pnp_wifi_dev_status.event_description = WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT;
                wifi_event_to_app = EV_WIFI_DEVICE_SCAN_STATUS;
                timeout_notify_flag = TRUE;
            }
            break;

            case WIFI_OPERATION_CONNECT:
            {
                WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "HandleIpEvWifiOperationTimeout","CONNET TIMEOUT"));
                ret_status = WifiCheckAndDoRetryConnectAtTimeout(&retry_done_flag);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIpEvWifiOperationTimeout",
                            "WifiCheckAndDoRetryConnectAtTimeout is Failed status : %d",ret_status));
                    break;
                }

                /* If retry connect is done, do not sent the timeout */
                if(FALSE == retry_done_flag)
                {
                    pnp_wifi_dev_status.event_description = WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT;
                    wifi_event_to_app = EV_WIFI_AP_CONNECTION_STATUS;
                    timeout_notify_flag = TRUE;
                }
            }
            break;

            case WIFI_OPERATION_START_WPS_REGISTRATION:
            {
                pnp_wifi_dev_status.event_description = WIFI_EVENT_DESC_WPS_REGISTRATION_TIMEOUT;
                wifi_event_to_app = EV_WIFI_WPS_REGISTRATION_STATUS;
                timeout_notify_flag = TRUE;

                /* On time out cancelling the registration so that helper state machine will fall back to IDLE state */
                ret_status = MHCMWIF_WifiCancelWpsRegistration(f_wifi_globals_info.wifi_interface_name);
                if(OK != ret_status)
                {
                    WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIpEvWifiOperationTimeout",
                              "MHCMWIF_WifiCancelWpsRegistration is failed = %d",ret_status));
                }
            }
            break;

            default:
                break;
        }

        if(TRUE == timeout_notify_flag)
        {

            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "HandleIpEvWifiOperationTimeout",
                "event(%d) to app with status(%d)",wifi_event_to_app,pnp_wifi_dev_status.event_description));

            f_wifi_globals_info.timer_start_flag = FALSE;
            pnp_wifi_dev_status.device_number = f_wifi_globals_info.device_num;
            ret_status = OSQEasyPost(&pnp_wifi_dev_status,
                sizeof(PL_WIFI_EVENTS),
                APP_EV_QUEUE,
                OSGetTaskID(),
                APP_TASK,
                wifi_event_to_app);
        }
    }
    while(FALSE);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIpEvWifiOperationTimeout",
                  "WifiSemUnLock is failed = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "HandleIpEvWifiOperationTimeout","exit status:%d",(ret_status|sem_status)));

    return;
}

/******************************************************************************
 *
 *  Function Name : WiFiGetDeviceName
 *  Description   : Get wifi device name related to device number
 *  Input Params  : UBYTE device_number : device number
 *  Output Params : UBYTE *wifi_name    : device name
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS WiFiGetDeviceName(UBYTE device_number,UBYTE *wifi_name)
{
    PNP_DEVICE_INFO_EX pnp_dev_info[MAX_NUMBER_OF_PNPDEVICES];
    USHORT num_of_device = MAX_NUMBER_OF_PNPDEVICES;
    USHORT ap_info_index = 0;
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    BOOLEAN loop_counter = FALSE;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WiFiGetDeviceName","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WiFiGetDeviceName","wifi_name is NULL"));
            break;
        }

        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WiFiGetDeviceName",
                    "WifiSemLock is failed = %d",sem_status));
            break;
        }

        /* Get informations of all PnP devices that connected here */
        ret_status = CoreGetPnPDeviceInfo(&pnp_dev_info[0], &num_of_device, BUS_TYPE_ANY, PNP_DEVICE_WIFI);
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WiFiGetDeviceName",
                "CoreGetPnPDeviceInfo is failed = %d",ret_status));
            break;
        }

        /* run through the loop until device_number matches with the particular pnp_device's device_number */
        for(ap_info_index = 0;ap_info_index < num_of_device;ap_info_index ++)
        {
            if((device_number == pnp_dev_info[ap_info_index].device_no) &&
               (PNP_DEVICE_WIFI == pnp_dev_info[ap_info_index].device_type))
            {
                switch(pnp_dev_info[ap_info_index].bus_type)
                {
                    case BUS_TYPE_USB:
                        /* store the pnp_device name into wifi_name*/
                        /* It is assumed that device name length will not be more than MAX_IFACE_NAME_LENGTH */
                        memcpy(wifi_name, pnp_dev_info[ap_info_index].device_info.usb_device_info.device_name,MAX_IFACE_NAME_LENGTH);
                        ret_status = OK;
                        break;
                        
                    case BUS_TYPE_RGMII:
                        /* store the pnp_device name into wifi_name*/
                        /* It is assumed that device name length will not be more than MAX_IFACE_NAME_LENGTH */
                        memcpy(wifi_name, pnp_dev_info[ap_info_index].device_info.rgmii_device_info.device_name,MAX_IFACE_NAME_LENGTH);
                        ret_status = OK;
                        break;

                    default:
                        ret_status = NOT_OK;
                        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"WiFiGetDeviceName","Device Type Not matched"));
                        break;
                }

                if(ret_status == OK)
                {
                    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"WiFiGetDeviceName","Device Number matched"));
                    break;
                }
            }
        }
    }
    while(loop_counter);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WiFiGetDeviceName",
                "WifiSemUnLock is failed = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WiFiGetDeviceName","return status : %d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

/******************************************************************************
 *   Function Name : WifiGetActiveWiFiDeviceName
 *   brief         : used to get the wifi_device_name which is active from the global
 *                   wifi_interface_name.
 *
 *   param[in]     : none
 *
 *   param[out]    : UBYTE* wifi_name
 *
 *   return        : STATUS
 *                 : OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetActiveWiFiDeviceName(UBYTE* wifi_name)
{
    STATUS sem_status = NOT_OK;
    STATUS status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetActiveWiFiDeviceName","entry"));

    do
    {
        /* Parameter validation */
        if(NULL == wifi_name)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetActiveWiFiDeviceName",
                "wifi_name is NULL"));
            break;
        }

        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetActiveWiFiDeviceName",
                    "WifiSemLock is failed sem_status = %d",sem_status));
            break;
        }

        /* Check the device availability. If the device is not available, we cannot consider device name as valid */
        if(f_wifi_globals_info.wifi_dev_state <= WIFI_DEV_STATE_DEV_NOT_AVAILABLE)
        {
            status = ERR_WIFI_DEVICE_NOT_AVAILABLE;
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetActiveWiFiDeviceName",
                "Wifi device is not available"));
            break;
        }

        /* Get device name */
        memcpy(wifi_name, f_wifi_globals_info.wifi_interface_name, MAX_IFACE_NAME_LENGTH);
        status = OK;

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetActiveWiFiDeviceName","wifi_name = %s",wifi_name));
    }
    while(FALSE);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetActiveWiFiDeviceName",
                    "WifiSemUnLock is failed sem_status = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetActiveWiFiDeviceName","exit status:%d",(status|sem_status)));
    return (status|sem_status);
}


/******************************************************************************
 *    Function Name : WifiCheckTimerExpiry
 *    brief         : used to check weather timout expiry has happened or not.
 *
 *    param[in]     : WIFI_OPERATION_TYPE wifi_operation
 *
 *    param[out]    : none
 *
 *    return        : STATUS
 *                  : OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiCheckTimerExpiry(WIFI_OPERATION_TYPE wifi_operation)
{
    STATUS ret_status = OK;
    STATUS sem_status = NOT_OK;
    BOOLEAN timer_reset_flag = FALSE;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckTimerExpiry","entry"));
    do
    {
        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiCheckTimerExpiry",
                    "WifiSemLock is failed sem_status = %d",sem_status));
            break;
        }

        if(FALSE == f_wifi_globals_info.timer_start_flag)
        {
            /* Timer is not started. So, timer reset is not required */
            break;
        }

        if((WIFI_OPERATION_START_SCAN != wifi_operation) &&
           (WIFI_OPERATION_CONNECT != wifi_operation) &&
           (WIFI_OPERATION_START_WPS_REGISTRATION != wifi_operation))
        {
            /* If the operation is not related to timer, timer need not be touched */
            break;
        }

        if(wifi_operation != ((WIFI_OPERATION_TYPE)f_wifi_globals_info.timer_wifi_operation))
        {
            /* If the requested operation and timer operation are different, timer reset is not required */
            break;
        }
        timer_reset_flag = TRUE;
    }
    while(FALSE);

    if(TRUE == timer_reset_flag)
    {
        /* Reset the timer */
        ret_status = TimerClearTimerEx(f_wifi_globals_info.timer_source_id, f_wifi_globals_info.timer_id);
        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckTimerExpiry",
            "TimerClearTimerEx ret status : %d",ret_status));
        f_wifi_globals_info.timer_start_flag = FALSE;
    }

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiCheckTimerExpiry",
                    "WifiSemUnLock is failed sem_status = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiCheckTimerExpiry","exit status:%d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

/******************************************************************************
 *   Function Name     : WifiSetDeviceState
 *
 *   brief             : This is used to set device state.
 *
 *   param[in]         : UBYTE device_state
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetDeviceState(UBYTE* wifi_name, UBYTE device_state)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    UBYTE prev_device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE; /*CQ 1272404*/

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceState","entry"));

    do
    {
        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceState",
                    "WifiSemLock is failed sem_status = %d",sem_status));
            break;
        }

        /* While plug-in notification, device name will not be available */
        if((WIFI_DEV_STATE_DEV_NOT_AVAILABLE != f_wifi_globals_info.wifi_dev_state) ||
           (WIFI_DEV_STATE_DEV_AVAILABLE != device_state))
        {
            if(0 != strncmp((char *)f_wifi_globals_info.wifi_interface_name, (char *)wifi_name, MAX_IFACE_NAME_LENGTH))
            {
                ret_status = OK;
                break;
            }
        }

        /* Validate the new state */
        if((device_state != WIFI_DEV_STATE_DEV_NOT_AVAILABLE) &&
           (device_state != WIFI_DEV_STATE_DEV_AVAILABLE) &&
           (device_state != WIFI_DEV_STATE_CONNECTED_TO_AP) &&
           (device_state != WIFI_DEV_STATE_NETWORKCONNECT))
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceState",
                "device_state is invalid = %d",device_state));
            break;
        }

        /* Validate the previous state */
        if((f_wifi_globals_info.wifi_dev_state != WIFI_DEV_STATE_DEV_NOT_AVAILABLE) &&
           (f_wifi_globals_info.wifi_dev_state != WIFI_DEV_STATE_DEV_AVAILABLE) &&
           (f_wifi_globals_info.wifi_dev_state != WIFI_DEV_STATE_CONNECTED_TO_AP) &&
           (f_wifi_globals_info.wifi_dev_state != WIFI_DEV_STATE_NETWORKCONNECT))
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceState",
                "prev state is invalid = %d",f_wifi_globals_info.wifi_dev_state));
            break;
        }

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceState",
            "State transition from [%d] to [%d]", f_wifi_globals_info.wifi_dev_state, device_state));

        /*CQ 1272404 - Wenzhou BCM 7019STB is unable to get the IP address through DHCP
         *for wifi device.*/
        prev_device_state = f_wifi_globals_info.wifi_dev_state;
        f_wifi_globals_info.wifi_dev_state = device_state;
        /* If handler is available for state transition, handle it */
        if(NULL != StateTransition_Fun[prev_device_state][device_state])
        {
            ret_status = (*StateTransition_Fun[prev_device_state][device_state])(wifi_name);
            if(OK != ret_status)
            {
                WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceState",
                    "StateTransition_Fun Failed ret_status : %d",ret_status));
                break;
            }
        }
        else
        {
            ret_status = OK;
            WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceState",
                "This state transition handling is not available"));
        }
    }
    while(FALSE);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceState",
                    "WifiSemUnLock is failed sem_status = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceState","exit status:%d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

#ifdef FEATURE_WIFI_AP_SUPPORT

/******************************************************************************
 *   Function Name     : WifiSetDeviceStateforAccessPoint
 *
 *   brief             : This is used to set device state.
 *
 *   param[in]         : UBYTE device_state
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetDeviceStateforAccessPoint(UBYTE* wifi_name, UBYTE device_state)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;
    UBYTE prev_device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE; /*CQ 1272404*/

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceStateforAccessPoint","Entry"));

    do
    {
         sem_status = WifiSemLock();
         if(OK != sem_status)
	  {
	       WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceStateforAccessPoint",
	            "WifiSemLock is failed sem_status = %d",sem_status));
	       break;
	   }
          if(device_state == WIFI_DEV_STATE_DEV_AVAILABLE)
          {
             memcpy(f_wifi_globals_info.wifi_master_interface_name, wifi_name, MAX_IFACE_NAME_LENGTH);
	      f_wifi_globals_info.wifi_master_mode = WIFI_DEV_STATE_DEV_AVAILABLE;
          }
	   else
	   {
             memcpy(f_wifi_globals_info.wifi_master_interface_name, "", MAX_IFACE_NAME_LENGTH);
	      f_wifi_globals_info.wifi_master_mode = WIFI_DEV_STATE_DEV_NOT_AVAILABLE;
	   }
          ret_status = OK;
	    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceStateforAccessPoint",
	        "Master Mode Interface name is [%s] wifi_name[%s]",f_wifi_globals_info.wifi_master_interface_name,wifi_name));

	    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceStateforAccessPoint",
	        "Master Mode device State is [%d] ",f_wifi_globals_info.wifi_master_mode));

    }
    while(FALSE);

    if(OK == sem_status)
    {
        sem_status = WifiSemUnLock();
        if(OK != sem_status)
       {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceStateforAccessPoint",
                    "WifiSemUnLock is failed sem_status = %d",sem_status));
        }
    }
    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceStateforAccessPoint","exit status:%d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

STATUS WifiGetAccessPointInterfaceName(UBYTE* wifi_name)
{
    STATUS ret_status = NOT_OK;

    if((wifi_name != NULL) &&
        (f_wifi_globals_info.wifi_master_mode == WIFI_DEV_STATE_DEV_AVAILABLE))
    {
        memcpy(wifi_name,f_wifi_globals_info.wifi_master_interface_name,
            MAX_IFACE_NAME_LENGTH);
        ret_status = OK;
    }
    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetAccessPointInterface",
        "status:%d",(ret_status)));
    return ret_status;
}

#endif


/******************************************************************************
 *   Function Name     : WifiGetAvailableStatus
 *
 *   brief             : This is used to get device availability
 *
 *   param[in]         : none
 *
 *   param[out]        : BOOLEAN *availability_flag
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetAvailableStatus(BOOLEAN *availability_flag)
{
    STATUS ret_status = NOT_OK;
    STATUS sem_status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetAvailableStatus","entry"));

    do
    {
        if(NULL == availability_flag)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetAvailableStatus","availability_flag is NULL"));
            break;
        }

        sem_status = WifiSemLock();
        if(OK != sem_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetAvailableStatus",
                    "WifiSemLock is failed sem_status = %d",sem_status));
            break;
        }

       /*CQ 1272404 - Wenzhou BCM 7019STB is unable to get the IP address through DHCP
         for wifi device.*/
        *availability_flag = ((f_wifi_globals_info.wifi_dev_state >= WIFI_DEV_STATE_CONNECTED_TO_AP) ? TRUE : FALSE);

        ret_status = OK;
        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetAvailableStatus",
            "availability_flag = %d, state = %d", *availability_flag, f_wifi_globals_info.wifi_dev_state));
    }
    while(FALSE);

    if(OK == sem_status)
    {
    sem_status = WifiSemUnLock();
    if(OK != sem_status)
    {
        WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetAvailableStatus",
                    "WifiSemUnLock is failed sem_status = %d",sem_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetAvailableStatus","exit status : %d",(ret_status|sem_status)));
    return (ret_status|sem_status);
}

/******************************************************************************
 *   Function Name     : WifiSetDeviceSelection
 *
 *   brief             : This is used to set device selection
 *
 *   param[in]         : BOOLEAN select_flag
 *
 *   param[out]        : none
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetDeviceSelection(BOOLEAN select_flag)
{
    STATUS ret_status = NOT_OK;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceSelection","select_flag = %d", select_flag));
    do
    {
        ret_status = WifiSemLock();
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceSelection",
                    "WifiSemLock is failed ret_status = %d",ret_status));
            break;
        }

        f_wifi_globals_info.wifi_dev_select_flag = select_flag;
    }
    while(FALSE);

    if(OK == ret_status)
    {
        ret_status = WifiSemUnLock();
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiSetDeviceSelection",
                    "WifiSemUnLock is failed ret_status = %d",ret_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiSetDeviceSelection","exit status : %d",ret_status));
    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiGetDeviceSelection
 *
 *   brief             : This is used to get device selection
 *
 *   param[in]         : none
 *
 *   param[out]        : BOOLEAN *select_flag
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetDeviceSelection(BOOLEAN *select_flag)
{
    STATUS ret_status = NOT_OK;

    do
    {
        if(NULL == select_flag)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetDeviceSelection","select_flag is NULL"));
            break;
        }

        ret_status = WifiSemLock();
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetDeviceSelection",
                    "WifiSemLock is failed ret_status = %d",ret_status));
            break;
        }

        *select_flag = f_wifi_globals_info.wifi_dev_select_flag;
        ret_status = OK;
        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetDeviceSelection","select_flag = %d", *select_flag));
    }
    while(FALSE);

    if(OK == ret_status)
    {
        ret_status = WifiSemUnLock();
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiGetDeviceSelection",
                    "WifiSemUnLock is failed ret_status = %d",ret_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiGetDeviceSelection","exit status : %d",ret_status));
    return ret_status;
}

/******************************************************************************
 *   Function Name     : WifiIsThisWifiDevice
 *
 *   brief             : This is used to set device selection
 *
 *   param[in]         : UBYTE *interface_name
 *
 *   param[out]        : BOOLEAN *is_this_wifi
 *
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiIsThisWifiDevice(UBYTE *interface_name, BOOLEAN *is_this_wifi)
{
    STATUS ret_status = NOT_OK;

    do
    {
        if(NULL == interface_name)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiIsThisWifiDevice","interface_name is NULL"));
            break;
        }

        if(NULL == is_this_wifi)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiIsThisWifiDevice","is_this_wifi is NULL"));
            break;
        }

        ret_status = WifiSemLock();
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiIsThisWifiDevice",
                    "WifiSemLock is failed ret_status = %d",ret_status));
            break;
        }

        *is_this_wifi = FALSE;

        if((f_wifi_globals_info.wifi_interface_name[0] !=0)&&(0 == strncmp((char *)f_wifi_globals_info.wifi_interface_name, (char *)interface_name, MAX_IFACE_NAME_LENGTH)))
        {
            *is_this_wifi = TRUE;
        }
        ret_status = OK;

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiIsThisWifiDevice",
            "interface_name = %s, is_this_wifi = %d", interface_name, *is_this_wifi));
    }
    while(FALSE);

    if(OK == ret_status)
    {
        ret_status = WifiSemUnLock();
        if(OK != ret_status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"WifiIsThisWifiDevice",
                    "WifiSemUnLock is failed ret_status = %d",ret_status));
        }
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "WifiIsThisWifiDevice","exit status : %d",ret_status));
    return ret_status;
}

#ifdef WIFI_DEFER_RESET
void WifiResetParam(UBYTE device_number)
{
        MHCMWIF_WifiResetParam(device_number);
}
#endif

#endif /* ENABLE_WIFI_SUPPORT */

