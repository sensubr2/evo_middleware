/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :CORE
 *  Task/Module Name    :MOCA
 *  File Name           :  trbridgedev.c
 *  Author              :sanjeev murthy
 *  Originated          :*
 *  Description         : BRIDGE interface to manage return path and BRIDGE events.
 *
 *************************************************************************************/

/* ANSI includes */
#include "type.h"
#include "ucos.h"
#include "coretask.h"
#include "apitype.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* intra module headers */
#include "apiofs.h"
#include "ipevent.h"
#include "trbridgedev.h"
#include "osw_ether.h"
#include "trbridgedev.h"
#include "apibridge.h"

/* Debug */
#include "apixdbg.h"
#include "coredbg.h"

static UBYTE bridge_iface_name[MAX_IFACE_NAME_LENGTH];
static UBYTE bridged_iface_one_name[MAX_IFACE_NAME_LENGTH];
static UBYTE bridged_iface_two_name[MAX_IFACE_NAME_LENGTH];

/******************************************************************************
 *
 *  Function Name : BridgeHandlerInit
 *  Description   : This is used to register with SHIM for bridge notifications
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void BridgeHandlerInit(void)
{
    ULONG ret_status = NOT_OK;
    ret_status = OSWEnableNetworkDeviceMonitoring(BRIDGE_INTERFACE_NAME);
    BRIDGE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
        "BridgeHandlerInit","OSWEnableNetworkDeviceMonitoring ret_status = %d",ret_status));
}


/******************************************************************************
 *
 *  Function Name : BridgeOpenInitilization
 *  Description   : This function is called once BRIDGE opne is init by MOCA MANAGER
 *                  It registers with SHIM to get Bridge interface evenrts
                    Indicates native interaces ( ETH, MOCA) should be directly used for IP feature
                    since they are part of BRIDGE
 *  Input Params  : BRIDGE interface name
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void BridgeOpenInitilization(UBYTE *bridge_iface, UBYTE *bridged_iface_one, UBYTE *bridged_iface_two)
{
    ULONG ret_status = NOT_OK, dummy = NOT_OK;

    strcpy_s((void*)bridge_iface_name, (rsize_t)MAX_INTERFACE_NAME_LEN,bridge_iface);
    strcpy_s((void*)bridged_iface_one_name, (rsize_t)MAX_INTERFACE_NAME_LEN,bridged_iface_one);
    strcpy_s((void*)bridged_iface_two_name, (rsize_t)MAX_INTERFACE_NAME_LEN,bridged_iface_two);

    BRIDGE_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"BridgeOpenInitilization",
        "bridge_iface{%s] bridged_iface_one[%s] bridged_iface_two[%s]",bridge_iface,
        bridged_iface_one , bridged_iface_two));

    if(OS_NO_ERR != OSQEasyPostSyncTimeout(NULL, 0, IP_EV_QUEUE, OSGetTaskID(),
       IP_TASK, IP_EV_BRIDGE_INIT, &ret_status, &dummy, sizeof(dummy),0))
    {
        BRIDGE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
        "BridgeOpenInitilization","Sync post failed "));
    }
    BRIDGE_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"BridgeOpenInitilization",
        "ret_status =%d",ret_status));

}

/******************************************************************************
 *
 *  Function Name : BridgeHandlerGetInterfaceName
 *  Description   : provide interface name specifc to Network device type
 *  Input Params  : device type
 *                  instance of device
 *  Output Params : interface name for device
 *  Changes       : none
 *  Returns       : OK on success NOT_OK on failure
 *
 ******************************************************************************/

STATUS BridgeHandlerGetInterfaceName(NW_DEV_TYPE dev_type,
                               USHORT port_index, char *iface_name)
{
    STATUS status = NOT_OK;

    BRIDGE_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"BridgeHandlerGetInterfaceName",
        "dev_type =%d",dev_type));

    /* To avoid warning */
    port_index = port_index ;
    if(dev_type == BRIDGE_DEV)
    {
         strcpy_s((void*)iface_name, (rsize_t)MAX_INTERFACE_NAME_LEN,bridge_iface_name);
        status = OK;
        BRIDGE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
        "BridgeHandlerGetInterfaceName","iface_name = %s status = %d ",iface_name, status));
    }

    BRIDGE_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"BridgeHandlerGetInterfaceName","status =%d ",status));
    return status;
}

/******************************************************************************
 *
 *  Function Name : BridgeGetBridgedNWDevices
 *  Description   : This function is called to get the NW device of bridged interfaces
 *  Input Params  : NONE
 *  Output Params : BRIDGED NW devices
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

STATUS BridgeGetBridgedNWDevices(NW_DEV_TYPE *bridged_nw_dev_one, NW_DEV_TYPE *bridged_nw_dev_two)
{
    STATUS status = OK;

    BRIDGE_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"BridgeGetBridgedNWDevices","Provide bridged device"));
    do
    {
        if (0 == strncmp((char *)ETHERNET_INTERFACE_NAME, bridged_iface_one_name, MAX_IFACE_NAME_LENGTH))
        {
            *bridged_nw_dev_one = ETHERNET_DEV;
        }
        else if (0 == strncmp((char *)MOCA_INTERFACE_NAME, bridged_iface_one_name, MAX_IFACE_NAME_LENGTH))
        {
            *bridged_nw_dev_one = MOCA_DEV;
        }
        else
        {
            *bridged_nw_dev_one = INVALID_DEV;
            status = NOT_OK;
            BRIDGE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
            "BridgeGetBridgedNWDevices","invalid bridged_iface_one_name [%d]",bridged_iface_one_name));
            break;
        }

        if (0 == strncmp((char *)ETHERNET_INTERFACE_NAME, bridged_iface_two_name, MAX_IFACE_NAME_LENGTH))
        {
            *bridged_nw_dev_two = ETHERNET_DEV;
        }
        else if (0 == strncmp((char *)MOCA_INTERFACE_NAME, bridged_iface_two_name, MAX_IFACE_NAME_LENGTH))
        {
            *bridged_nw_dev_two = MOCA_DEV;
        }
        else
        {
            *bridged_nw_dev_two = INVALID_DEV;
            status = NOT_OK;
            BRIDGE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
            "BridgeGetBridgedNWDevices","invalid bridged_iface_two_name [%d]",bridged_iface_two_name));
            break;
        }
    }while(0);
    BRIDGE_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"BridgeGetBridgedNWDevices","status =%d",status));
    return status;
}

