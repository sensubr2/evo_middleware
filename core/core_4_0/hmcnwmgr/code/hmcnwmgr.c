/*****************************************************************************
*  Copyright (c) 2018  : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : HMCNWMGR Interface Handling
*  File Name           : Hmcnwmgr.c
*  Author              : Niraj Sinha
*  Originated          : 6 Dec 2018
*
*  Description         : The HMC Network Manager Task, this starts the stack,
*                        and receives event
*
******************************************************************************

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdicable.h"
#include "hdiether.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ipevent.h"
#include "coretask.h"
#include "ip_util.h"
#include "rtc.h"
#include "in_modem.h"
#include "svmdiags.h"
#ifdef CDI
#include "netdiags.h"
#include "netutils.h"
#endif
#include "coredbg.h"
#include "network_dev.h"



#include "netutils.h"



#include "apihmcnwmgr.h"
#include "hmc_nwmgr.h"
#include "hmcnwmgr_common.h"

OS_EVENT *HMC_NWMGR_EV_QUEUE; /* Initialised by InitCore.c */


extern OS_EVENT *hmc_nwmgr_task_sync_sem;
extern OS_EVENT *hmc_nwmgr_sync_sem;


/****************************************************************************
 *
 *  Function Name : HMCNWMgrTask
 *  Description   : This is the task for receiving and handling events for NWMGR.
 *
 *  Input Params  :
 *  Output Params : nil
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HMCNWMgrTask(void *pdata)
{
    UBYTE err;
    OSMsg *msg;
    ULONG event;
    void *payload;
    UBYTE os_err;
    HMC_NWMGR_STATE state=0;
    HMC_NWMGR_NOTIFY_APP_PARAMS sync_return;

    /* synchronise all tasks */

    OSSemPend(hmc_nwmgr_task_sync_sem, OS_NO_TIMEOUT, &os_err);


    for (;;)
    {
        /* wait to extract an event from our queue */
        /* wait indefinitely if required */
        msg = OSQPend(HMC_NWMGR_EV_QUEUE, 0, &err);

        event = msg->msg_ev;
        payload = msg->msg_pl;

        switch (event)
        {

        case HMC_NWMGR_MSG_SET_PREF_INTERFACE:
            HMC_NWMGR_SetPrefInterface(payload);
            break;
        case HMC_NWMGR_MSG_CARRIER_STATUS:
            HMC_NWMGR_HandleCarrierStatus(payload);
            break;
        case HMC_NWMGR_MSG_START_NW_MONITORING:
            HMC_NWMGR_StartNWMonitoring();
            break;
        case HMC_NWMGR_MSG_CHANGE_STATE:
            sync_return.event = HMC_NWMGR_HandleStateChange(payload);
            break;
        case HMC_NWMGR_MSG_BRIDGE_SWAP_INTERFACE:
            sync_return.event = HMC_NWMGR_BridgeSwapIface((HMC_NWMGR_BRIDGE_SWAP_INTERFACES * )payload);
            break;
        case HMC_NWMGR_MSG_ADD_IFACE_TO_BRIDGE:
            HMC_NWMGR_AddIface(NETWORK_BRIDGE_NAME, payload);
            break;
        case HMC_NWMGR_MSG_REM_IFACE_FROM_BRIDGE:
            HMC_NWMGR_RemoveIface(NETWORK_BRIDGE_NAME, payload);
            break;
        case HMC_NWMGR_MSG_RESTART_DHCP_REQ:
            Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_RESTART,(UBYTE*)payload);
            break;
        default:
            break;
        }

        if (msg->mailbox)
        {
            OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox, HMC_NWMGR_TASK, 0, HMC_NWMGR_EV_SYNC_RETURN, msg->mb_count);
        }

        /* free the buffer */
        OSFreeMsgBuffer(msg);
    }
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_Lock
 *  Description   : To pend the calling function
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS HMC_NWMGR_Lock(void)
{
    STATUS status = OK;
    UBYTE err;

    OSSemPend(hmc_nwmgr_sync_sem, 0, &err);

    if (err)
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HMC_NWMGR_Lock", "Returned %d", err));
    }

    status = (STATUS)err;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_Unlock
 *  Description   : Release the pending
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS HMC_NWMGR_Unlock(void)
{
    STATUS status = OK;

    status = OSSemPost(hmc_nwmgr_sync_sem);

    if (status)
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HMC_NWMGR_Unlock", "Returned %d", status));
    }

    return status;
}


