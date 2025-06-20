/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  AppEngine
*  Task/Module Name     :  All PMM specific implementation for MGW
*  File Name            :  pmm_mgw.c
*  Author               :  Abhay Kant
*  Originated           :
*
*  Description          :  AppEngine interface to check the HDD spin down status and notify to core accordingly.
*                               Only after the notification send from here; DLD will initiate the file download
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/

#include <stdio.h>

#include "type.h"
#include "xtv1_037.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "apievent.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "deviceman.h"
#include "pmm_mgw.h"

/* Macro Definitions */
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)

#define DLDMGWMHC_DEVICEMAN_CLIENT_NAME    "PMMMGW_CLIENT"
static DEVICEMAN_CLIENT_HANDLE     f_deviceman_client_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;

static void PMMMGW_CheckPowerState(void);
static void PMMMGW_ResetHddPowerUsage(void);
static void PMMMGWDevicemanCallback(void * client_data, XLONG  event_data_1, XLONG  event_data_2);

STATUS PMMMGW_EventHandler(ULONG event, void *payload)
{
    EPGE_DBG(("PMMMGW_EventHandler event 0x%08x", event));

    switch(event)
    {
        case EV_MGW_SW_DLD_CHECK_HDD_POWER_STATE:
            PMMMGW_CheckPowerState();
            break;
        case EV_MGW_SW_DLD_RESET_HDD_POWER_USAGE:
            PMMMGW_ResetHddPowerUsage();
            break;
        default:
            break;
    }
    return OK;
}

void PMMMGW_Init(void)
{
    EPGE_DBG(("PMMMGW_Init Called"));

    if(f_deviceman_client_handle == DEVICEMAN_CLIENT_HANDLE_INVALID)
    {
        /* Create a client with Deviceman. This is used to mark the usage of HDD when we initiate the download so that
            HDD spin down is not done while downloading. */
        DEVICEMAN_RegisterClient ((XCHAR*)DLDMGWMHC_DEVICEMAN_CLIENT_NAME,
                                F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(CLIENT_GetHDDSpinDownDeviceID()),
                                PMMMGWDevicemanCallback,
                                (void*)0, &f_deviceman_client_handle);
        EPGE_DBG(("[PMMMGW_Init] DEVICEMAN_RegisterClient is done"));
    }
}


static void PMMMGW_CheckPowerState(void)
{
    XSTATUS                 xstatus  = XSTATUS_ERROR;
    DEVICEMAN_POWER_STATE   power_state  =  E_DEVICEMAN_POWER_STATE_UNDEF;

    EPGE_DBG(("PMMMGW_CheckPowerState Called"));

    /* Check if HDD power state and proceed accordingly
     Set the power requirement as True as the file is getting downloaded in HDD */
    DEVICEMAN_SetClientPowerNeed (f_deviceman_client_handle,
                                  CLIENT_GetHDDSpinDownDeviceID(),
                                  XTRUE);
    xstatus = DEVICEMAN_GetPowerState (CLIENT_GetHDDSpinDownDeviceID(), &power_state);
    EPGE_DBG(("[PMMMGW_CheckPowerState]DEVICEMAN_GetPowerState xstatus [0x%x] power_state [0x%x]", xstatus, power_state));

    if((XSTATUS_OK == xstatus) && (E_DEVICEMAN_POWER_STATE_ON == power_state))
    {
        /* Post a event to Core to initiate the SW download */
        APIHddReady();
    }
    else
    {
        /* Wait for the HDD spin up. An notification will come to intiate this */
        EPGE_DBG(("[PMMMGW_CheckPowerState]DEVICEMAN_GetPowerState xstatus [0x%x] power_state [0x%x]", xstatus, power_state));
    }
}

static void PMMMGWDevicemanCallback(void * client_data, XLONG  event_data_1, XLONG  event_data_2)
{
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;
    DEVICEMAN_POWER_STATE   power_state   = E_DEVICEMAN_POWER_STATE_UNDEF;

    EPGE_DBG(("PMMMGWDevicemanCallback Called"));

    notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);

    EPGE_DBG(("PMMMGWDevicemanCallback", "Notify type = [%d]", notify_type));

    if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
		  EPGE_DBG(("PMMMGWDevicemanCallback", "  HDD Power Callback"));

        power_state = (XUSHORT)DEVICEMAN_NOTIFY_POWER_STATE (event_data_1,event_data_2);
        EPGE_DBG(("PMMMGWDevicemanCallback", "Power State [%d]", power_state));

        if (power_state == E_DEVICEMAN_POWER_STATE_ON)
        {
            /* HDD is on, initate the MHC acquisation and file download */
            APIHddReady();
        }
    }
	 else if ( (notify_type == E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS) || (notify_type == E_DEVICEMAN_NOTIFY_RELEASE_DISK))
	 {
         EPGE_DBG(("PMMMGWDevicemanCallback", "  Disk Suspend/Release Callback"));
			/*Relinquish Disk power as XTV has notified to suspend/release disk access */
			PMMMGW_ResetHddPowerUsage();
			/*Confirm deviceman that disk access is suspended/released*/
			DEVICEMAN_CommandStatusCallback(f_deviceman_client_handle,0,E_COMMAND_STATUS_SUCCESS);
	 }
}

static void PMMMGW_ResetHddPowerUsage()
{
    DEVICEMAN_SetClientPowerNeed (f_deviceman_client_handle,
                                  CLIENT_GetHDDSpinDownDeviceID(),
                                  XFALSE);
}

