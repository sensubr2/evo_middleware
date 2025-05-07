/*****************************************************************************
*  Copyright (c) 2001  : NDS/CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmipcdld.c
*  Author              :  souravdu
*  Originated          :  14/03/18
*
*  Description         : This file is having the interfaces used by dld_fg to
*                        post events to SVM when ipc software download required.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   souravdu G  $$Date:   Mar 14 2018 14:48:56  $
*
******************************************************************************/
/* General includes */
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apixdbg.h"

/* core internal includes */
#include "tv_core.h"
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmipcdld.h"
#include "coredbg.h"
#include "null_cons_desc.h"
#include "res_mang.h"
#include "hdwrctrl.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"

DELIVERY_DESC null_consumer_descriptor_backup = {0};
BOOLEAN is_ipc_sw_dld_enabled = FALSE;

/* Listners for notifying the xconnection change to dld task*/
static IPC_SW_DLD_CONNECTION_CHANGE_LISTENER f_connection_change_cb_fn = NULL;

extern DELIVERY_DESC null_consumer_descriptor;

/*******************************************************************************
 *  Function Name : ActionEnableIpcSwDldConnection
 *  Description   : This function is called to switch NULL consumer descriptor to the TS
 *                  where IPC SW Images are transmitted.
 *  Parameters:   : IN: *service_ref : pointer to the service ref filled
 *                                     with ts_id and network_id of required TS.
 *
 *  Returns       : OK                           On Success
 *                  PARAMETER_ERROR              NULL pointer is passed as input
 ******************************************************************************/
STATUS ActionEnableIpcSwDldConnection(void *payload)
{
    STATUS status = NOT_OK;
    SERVICE_REF *service_ref = NULL;
    DELIVERY_DESC delivery = {0};
    XCONNECTION ref_xcon = XCONNECTION_INVALID;

    if(is_ipc_sw_dld_enabled == FALSE)
    {
        if (payload != NULL)
        {
            service_ref = (SERVICE_REF*)payload;
            delivery.tag = GetNULLConsumerDescriptorTag();
            status = GetDeliveryDescriptor(service_ref, &delivery);
            if(status == OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionEnableIpcSwDldConnection", "updating NULL consumer for IP client image download"));
                /* Take backup of current NULL consumer descriptor */
                is_ipc_sw_dld_enabled = TRUE;
                memcpy_s((void *)&null_consumer_descriptor_backup,sizeof(DELIVERY_DESC),(void *)&null_consumer_descriptor, sizeof(DELIVERY_DESC));
                XCDestroyNullConsumer();
                /* Update NULL consumer descriptor with IPC SW DLD TS*/
                UpdateNULLConsumerDescriptor(&delivery);
                /* Check for NULL consumer creation*/
                XCCheckNullConsumer(&ref_xcon);
            }
        }
        else
        {
            status = INVALID_PARAMETER;
        }
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionEnableIpcSwDldConnection", "status %d", status));
    return status;
}


/*******************************************************************************
 *  Function Name : ActionDisableIpcSwDldConnection
 *  Description   : This function is called to stop NULL xcon on the TS
 *                  where IPC SW Images are transmitted.
 *  Parameters:   : void
 *  Returns       : void
 ******************************************************************************/
void ActionDisableIpcSwDldConnection(void)
{
    XCONNECTION ref_xcon = XCONNECTION_INVALID;

    if (is_ipc_sw_dld_enabled == TRUE)
    {
        if(null_consumer_descriptor_backup.tag == 0)    /*NULL delivery backup is invalid*/
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDisableIpcSwDldConnection", "disabling IP client software download"));
            is_ipc_sw_dld_enabled = FALSE;
        }
        else
        {
            /* Revert back NULL consumer descriptor to backup */
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDisableIpcSwDldConnection", "disabling IPC download, reverting back NULL consumer"));
            memcpy_s((void *)&null_consumer_descriptor,sizeof(DELIVERY_DESC),(void *)&null_consumer_descriptor_backup, sizeof(DELIVERY_DESC));
            memset_s ((void *)&null_consumer_descriptor_backup,sizeof(DELIVERY_DESC),0,sizeof(DELIVERY_DESC));

            XCDestroyNullConsumer();
            is_ipc_sw_dld_enabled = FALSE;
            /* Check for NULL consumer creation*/
            XCCheckNullConsumer(&ref_xcon);
        }
    }
}

/*******************************************************************************
 *  Function Name : RegisterIpcSwDldConnectionCallback
 *  Description   : This function to register callback from dld task
 *                  which will listen x-connection change on IPC SW DLD.
 *  Parameters:   : callback function pointers
 *  Returns       : void
 ******************************************************************************/
void RegisterIpcSwDldConnectionCallback(IPC_SW_DLD_CONNECTION_CHANGE_LISTENER connection_change_cb_fn)
{
    f_connection_change_cb_fn = connection_change_cb_fn;
}

/*******************************************************************************
 *  Function Name : SVM_IpcSwDld_ConnectionUpdate
 *  Description   : This function to call registered callback from dld task
 *                  on x-connection update for IPC SW DLD.
 *  Parameters:   : XCONNECTION xconn,
                    IPC_SW_DLD_CONNECTION_UPDATE connection_update
                    IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason
 *  Returns       : void
 ******************************************************************************/
void SVM_IpcSwDld_ConnectionUpdate(XCONNECTION xconn,
                                            IPC_SW_DLD_CONNECTION_UPDATE connection_update,
                                            IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason)
{
    if ((xconn == (XCONNECTION) NULL_CONSUMER_XCONNECTION) && (f_connection_change_cb_fn != NULL))
    {
        f_connection_change_cb_fn(xconn, connection_update, update_reason);
    }
}


/*******************************************************************************
 *  Function Name : SVM_Get_IpcSwDld_EnableStatus
 *  Description   : This function returns IP Client download enabled/disabled
 *  Parameters:   : void
 *  Returns       : BOOLEAN - IP Client download enabled/disabled
 ******************************************************************************/
BOOLEAN SVM_Get_IpcSwDld_EnableStatus(void)
{
    return is_ipc_sw_dld_enabled;
}

/*******************************************************************************
 *  Function Name : SVM_Set_IpcSwDld_EnableStatus
 *  Description   : This function enable/disable IP Client download
 *  Parameters:   : BOOLEAN - IP Client download enabled/disabled
 *  Returns       : void
 ******************************************************************************/
void SVM_Set_IpcSwDld_EnableStatus(BOOLEAN new_enable_status)
{
    is_ipc_sw_dld_enabled = new_enable_status;
}

/*******************************************************************************
 *  Function Name : SVM_IpcSwDld_IsDeliveryEquivalentWithNull
 *  Description   : Check if delivery descriptor is same as NULL consumer descriptor
 *  Parameters:   : DELIVERY_DESC *delivery
 *  Returns       : BOOLEAN - TRUE/FALSE
 ******************************************************************************/
BOOLEAN SVM_IpcSwDld_IsDeliveryEquivalentWithNull(DELIVERY_DESC *delivery)
{
    BOOLEAN status = FALSE;
    XCGetLock();
    status = DeliveryEquivalent(&null_consumer_descriptor, delivery);
    XCFreeLock();
    return status;
}

/*******************************************************************************
 *  Function Name : SVM_IpcSwDld_UpdateDeliveryDescriptorBackup
 *  Description   : Update NULL consumer delivery descriptor backup
 *  Parameters:   : DELIVERY_DESC *delivery
 *  Returns       : void
 ******************************************************************************/
void SVM_IpcSwDld_UpdateDeliveryDescriptorBackup(DELIVERY_DESC *delivery)
{
    if(is_ipc_sw_dld_enabled == TRUE)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_IpcSwDld_UpdateDeliveryDescriptorBackup", " NULL consumer delivery descriptor backup updated"));
        memcpy_s((void *)&null_consumer_descriptor_backup,sizeof(DELIVERY_DESC),(void *)delivery, sizeof(DELIVERY_DESC));
    }
}

