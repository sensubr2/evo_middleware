/*****************************************************************************
*  Copyright (c) 2012  : CISCO Video Technology Pvt Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Video Technology Pvt Ltd.
*  Without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Usb dongle configuration
*  File Name           : nw_dev_selection.c
*  Author              : Goutam Hegde
*  Originated          : 26 June 2014
*
*  Description         : Network device selection.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"

/*HDI Includes */
#include "hditype.h"

#include "device.h"
#include "xtv1_037.h"

#include "osw_ether.h"

/* API includes */
#include "apitype.h"
#include "apidev.h"
#include "apievent.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiofs.h"

/* Intermodule includes */
#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "coretask.h"

#include "coredbg.h"
#include "ip_util.h"
#include "ipevent.h"
#include "trwifidev.h"
#include "network_dev.h"

#include "nwtype.h"
#include "nwapi.h"

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "netutils.h"

#include "apihmcnwmgr.h"
#endif

extern STATUS SetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index);
extern STATUS CLIENT_GetNetworkDevicePriorityList(NW_DEV_PRIORITY_LIST **nw_device_priority,USHORT *priority_array_size);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload, NW_DEV_TYPE nw_device_type);
extern  STATUS AddBroadCastEntry(NW_IFACE_NAME iface_name);
BOOLEAN IsCoexistenceEnabled(void);
#else
extern void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload);
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
extern STATUS WiFiSetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index);
#endif

extern void HandleIPNwSubDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload);
static INTERFACE_DETAILS f_ip_iface_details[MAX_NUM_OF_IFACES];
#ifdef ENABLE_DYNAMIC_RETURNPATH
static BOOLEAN interface_switch_enabled = TRUE;
#endif
static STATUS UpdateIPInterfaceDetails(NW_DEV_TYPE nw_device_type,
                                                                OPER_STATUS operation_status, IP_IF_TYPE iface_type);
static UBYTE GetPriorityForNWDeviceType(NW_DEV_TYPE nw_device_type,
                                        NW_DEV_PRIORITY_LIST *priority_list,USHORT priority_size);
static STATUS SelectIPInterfaceForConnection(NW_DEV_TYPE *nw_device_type);

#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
static STATUS SetNwPreferencePriority(NW_DEV_TYPE dev_type);
#endif
#ifdef ENABLE_BRIDGE_SUPPORT
static void BridgeDeInit(void);
#endif
#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT

/******************************************************************************
 *
 *  Function Name : HandleIpIfacePriorityChange
 *  Description   : This function is the trigger to update the network Interface priority dynamically and connect to preferred Network
 *  Input Params  : NW_DEV_TYPE dev_type(ETHERNET = 0 or WIFI = 1).
 *
 *  Output Params : none.
 *
 *  Changes       : none.
 *
 *  Returns       : none.
 *
 ******************************************************************************/
void HandleIpIfacePriorityChange(NW_DEV_TYPE* dev_type)
{

    STATUS status = NOT_OK;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleIpChangePriority", "ENTRY "));
    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleIpChangePriority", "NW_DEV_TYPE %d ", *dev_type));

    if((*dev_type < ETHERNET_DEV) || (*dev_type > USB_DEV))
    {
        status = NOT_OK;
        return status;
    }
    status = SetNwPreferencePriority(*dev_type);
    if(f_ip_iface_details[*dev_type].iface_availability == IP_IF_AVAILABLE)
    {
        status = UpdateIPInterfaceDetailsAndSelectForConnect(*dev_type, IP_IF_UP, IP_IF_ETHERNET);
        IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleIpChangePriority",
            " EXIT status = %d  ", status));
    }
    return ;
}

/******************************************************************************
 *
 *  Function Name : SetNwPreferencePriority
 *  Description   : This function is used to set/change the network preferencesl f_ip_iface_details.
 *
 *  Input Params  : NW_DEV_TYPE dev_type(ETHERNET = 0 or WIFI = 1).
 *
 *  Output Params : none.
 *
 *  Changes       : none.
 *
 *  Returns       :OK/NOT_OK.
 *
 ******************************************************************************/
static STATUS SetNwPreferencePriority(NW_DEV_TYPE dev_type)
{
    STATUS status = NOT_OK;
    UBYTE counter = 0;
    NW_DEV_PRIORITY_LIST priority_list[MAX_NUM_OF_IFACES] = {0};

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SetNwPreferencePriority", "ENTRY "));
    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNwPreferencePriority", "NW_DEV_TYPE = %d ", dev_type));

    if(ETHERNET_DEV == dev_type)
    {
        priority_list[0].nw_device_type = ETHERNET_DEV;
        priority_list[0].priority       = 0;
        priority_list[1].nw_device_type = WIFI_DEV;
        priority_list[1].priority       = 1;
    }
    else if(WIFI_DEV == dev_type)
    {
        priority_list[0].nw_device_type = ETHERNET_DEV  ;
        priority_list[0].priority       = 1;
        priority_list[1].nw_device_type = WIFI_DEV;
        priority_list[1].priority       = 0;
    }

    for(counter = 0;counter < MAX_NUM_OF_IFACES;counter++)
    {
        f_ip_iface_details[counter].iface_priority = priority_list[counter].priority;

    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNwPreferencePriority",
        " f_ip_iface_details[%d].iface_priority = %d", counter, f_ip_iface_details[counter].iface_priority));
    }
    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetNwPreferencePriority",
    " EXIT status = %d  ", status));
return OK;
}

#endif



/******************************************************************************
 *
 *  Function Name : InitialiseIPInterfaceDetails
 *  Description   : This function is used to initialise the static global f_ip_iface_details.
 *                  Also triggers shim to start monitor for ethernet.
 *
 *  Input Params  : none.
 *
 *  Output Params : none.
 *
 *  Changes       : none.
 *
 *  Returns       : none.
 *
 ******************************************************************************/
void InitialiseIPInterfaceDetails(void)
{
    UBYTE counter = 0;
    STATUS status = NOT_OK;
    NW_DEV_PRIORITY_LIST *priority_list = NULL;
    USHORT priority_size=0;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};
#endif

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "InitialiseIPInterfaceDetails", "entry"));

    status = CLIENT_GetNetworkDevicePriorityList(&priority_list,&priority_size);
    if(OK != status)
    {
        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitialiseIPInterfaceDetails",
            "CLIENT_GetNetworkDevicePriorityList priority_list is not configured"));
    }

    for(counter = 0;counter < MAX_NUM_OF_IFACES;counter++)
    {
        f_ip_iface_details[counter].iface_type = IP_IF_INVALID;
        f_ip_iface_details[counter].iface_availability = IP_IF_AVAILABILITY_UNKNOWN;
        f_ip_iface_details[counter].iface_priority =
            GetPriorityForNWDeviceType(counter, priority_list, priority_size);
        f_ip_iface_details[counter].iface_in_use = FALSE;
        f_ip_iface_details[counter].part_of_bridge = FALSE;
    }

    /* For Dynamic switching module to take decision when to switch between interfaces
       and when not to, Ethernet status is mandatorily needed.
       - To get the status of Ethernet, whether plugged in or plugged out, need to enable
         Ethernet monitoring using OSWEnableNetworkDeviceMonitoring()
       - Again, this monitoring should be started only after the interface is configured
         which is done by Engine on boot-up after reading client configurations
         and setting the DHCP_enable as TRUE or FALSE based on NVRAM value.
       - Thus, when this module is getting initialized, we need to set
         ETHERNET_DEV as the default interface.
    */
    (void)SetNetworkDevAndPort(ETHERNET_DEV, 0);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG

        /*Issue: For flashable images, the eth0 connect notification is not received from Shim. This is because the eth0
          status is down by default and it is found that kernel/drivers bring it up on adding broadcast entry.
          So we need to add broadcast entry for eth0 here so that it is done at least once. Addition of broadcast
          entry to kernel will happen from PrepareIPInfo(),InitialiseNetworkInterface(),ReInitializeEthernet()
          and HandleIPNwDevStatus() only if in connected state.*/

        GetIfaceNameByDevType(iface_name,ETHERNET_DEV);
        AddBroadCastEntry(iface_name);

        IFTYPE_DBG((CORE_SEVERITY_ENTRY,
                        INS_FILE_LINE,
                        "InitialiseIPInterfaceDetails",
                        "AddBroadCastEntry called"));
#endif
#endif

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitialiseIPInterfaceDetails", "exit"));
}

/******************************************************************************
 *
 *  Function Name : GetPriorityForNWDeviceType
 *  Description   : This function is used to get the priority for the given network device type.
 *
 *  Input Params  : NW_DEV_TYPE nw_device_type - network device type.
 *                            NW_DEV_PRIORITY_LIST *priority_list - List which has the priority value defined
 *                            priority size - size of the priority array to be traversed.
 *                            for the corresponding network device.
 *
 *  Output Params : none.
 *
 *  Changes       : none.
 *
 *  Returns       : UBYTE priority
 *
 ******************************************************************************/
static UBYTE GetPriorityForNWDeviceType(NW_DEV_TYPE nw_device_type,
	NW_DEV_PRIORITY_LIST *priority_list, USHORT priority_size)
{
    UBYTE counter = 0;
    UBYTE priority = INVALID_PRIORITY;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetPriorityForNWDeviceType",
        "Entry nw_device_type = %d priority_size = %d", nw_device_type,priority_size));

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    for(counter = 0;counter < priority_size; counter++)
#else
    for(counter = 0;counter < MAX_NUM_OF_IFACES;counter++)
#endif
    {
        IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetPriorityForNWDeviceType",
            "counter = %d nw_device_type = %d priority_list[counter].priority = %d",
                counter, priority_list[counter].nw_device_type, priority_list[counter].priority));
        if(nw_device_type == priority_list[counter].nw_device_type)
        {
            priority = priority_list[counter].priority;
            break;
        }
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetPriorityForNWDeviceType",
        "priority = %d", priority));

    return priority;
}

/******************************************************************************
 *
 *  Function Name : UpdateIPInterfaceDetails
 *  Description   : This function is used to update the network interface details.
 *
 *  Input Params  : NW_DEV_TYPE nw_device_type - network device type.
 *                : OPER_STATUS operation_status - UP/DOWN.
 *                          : IP_IF_TYPE iface_type - interface type.
 *
 *  Output Params : none.
 *
 *  Changes       : none.
 *
 *  Returns       : STATUS - OK/NOT_OK.
 *
 ******************************************************************************/
static STATUS UpdateIPInterfaceDetails(NW_DEV_TYPE nw_device_type,
                           OPER_STATUS  operation_status, IP_IF_TYPE iface_type)
{
    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UpdateIPInterfaceDetails", "Entry"));
    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UpdateIPInterfaceDetails",
        "nw_device_type: [%d] operation_status: [%d]",
            nw_device_type, operation_status));

    if (IP_IF_UP == operation_status)
    {
        f_ip_iface_details[nw_device_type].iface_availability = IP_IF_AVAILABLE;
    }
    else if(IP_IF_DOWN == operation_status)
    {
        f_ip_iface_details[nw_device_type].iface_availability = IP_IF_UNAVAILABLE;
    }

    f_ip_iface_details[nw_device_type].iface_type = iface_type;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "UpdateIPInterfaceDetails", "iface_priority: [%d] iface_availability: [%d]",
        f_ip_iface_details[nw_device_type].iface_priority,
        f_ip_iface_details[nw_device_type].iface_availability));

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UpdateIPInterfaceDetails",
                            "Exit"));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : UpdateIPInterfaceDetailsAndSelectForConnect
 *  Description   : This function does two main tasks.
 *                  1. Updating the interface details by calling UpdateIPInterfaceDetails()
 *                  2. Selecting proper network device based on the priority and device availabilty.
 *
 *  Input Params  : NW_DEV_TYPE nw_device_type - network device type.
 *                : OPER_STATUS operation_status - UP/DOWN.
 *                : IP_IF_TYPE iface_type - interface type.
 *
 *  Output Params : none.
 *
 *  Changes       : none.
 *
 *  Returns       : STATUS - OK/NOT_OK.
 *
 ******************************************************************************/
STATUS UpdateIPInterfaceDetailsAndSelectForConnect(NW_DEV_TYPE nw_device_type,
                           OPER_STATUS operation_status, IP_IF_TYPE iface_type)
{
    STATUS status = NOT_OK;
    IP_IF_TYPE ip_if_type = IP_IF_INVALID;
    NW_DEV_TYPE active_interface = INVALID_DEV;
    IP_PL_NW_DEV_CARRIER_STATUS carrier_status_pl = {{0}, 0};
    NW_DEV_TYPE interface_selected = INVALID_DEV;
    BOOLEAN availability_flag = FALSE;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "UpdateIPInterfaceDetailsAndSelectForConnect",
              "nw_device_type[%d] operation_status[%d] iface_type[%d]",nw_device_type,
              operation_status,iface_type));

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

    /* Updating interface details */
    status = UpdateIPInterfaceDetails(nw_device_type, operation_status, iface_type);

    if(OK == status)
    {
        /* Fetch the currently active interface. */
        (void)GetActiveNwDevType(&active_interface);

        if (IsCoexistenceEnabled())
        {
             /* If co-existence is enabled, then check if the interface for which this function is called is the one that is active*/
             /* Issue:  when both interfaces are up, and then wifi is disabled, HandleIPNwDevStatus() is never called to handle
                 wifi down because the active interface was always ethernet. To resolve this, we now update active_interface to
                 with the status of the interface for which this function is called*/
             active_interface = (f_ip_iface_details[nw_device_type].iface_in_use == TRUE) ? nw_device_type : INVALID_DEV;
        }

        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
            "active_interface = %d", active_interface));

        /* Check whether the currently active interface and the selected interface for
           return path configuration are same, then discard the configuration as it is already configured. */
        switch (operation_status)
        {
            case IP_IF_UP:
            {
                /* Selecting the interface to establish the return path based on the device priority and availability */
                status = SelectIPInterfaceForConnection(&interface_selected);

                IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "SelectIPInterfaceForConnection interface_selected = %d status = %d",
                        interface_selected, status));

                if (INVALID_DEV != active_interface)
                {
                    /* There is an existing interface which is configured and running. */
                    /* Check whether the new interface is selected or not. */
                    if ((active_interface != interface_selected) && (OK == status))
                    {
                        /* If co-existence of interfaces is enabled then do not bring down the active interface when a new one is up.*/
                        if (IsCoexistenceEnabled())
                        {
                             IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                                                        "IsCoexistenceEnabled = TRUE, so NOT bringing down existing active interface=%d",
                                                            active_interface));
                        }
                        else
                        {
                            /* Another interface is selected. Hence First, shutdown the active interface. */
                            status = GetIfaceNameByDevType(carrier_status_pl.iface_name,active_interface);

                            if(OK == status)
                            {
                                carrier_status_pl.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;
                                HandleIPNwDevStatus(&carrier_status_pl, active_interface);
                                f_ip_iface_details[active_interface].iface_in_use = FALSE;
                            }
                        }

                        /* Select the other interface now. */
                        if ((ETHERNET_DEV == interface_selected) || (WIFI_DEV == interface_selected))
                        {
                            ip_if_type = IP_IF_ETHERNET;
                            /* Set device and port details */
                            status = SetNetworkDevAndPort(interface_selected, 0);

                            carrier_status_pl.carrier_status = NW_DEV_CARRIER_DETECTED;
                            GetIfaceNameByDevType(carrier_status_pl.iface_name,interface_selected);
                            HandleIPNwDevStatus(&carrier_status_pl, interface_selected);

                            f_ip_iface_details[interface_selected].iface_in_use = TRUE;
                        }
                        else
                        {
                            IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                                "Incorrect interface_selected = %d", interface_selected));
                        }
                    }
                    else
                    {
                        /* Active interface is the selected interface, Hence nothing to be done. */
                    }
                }
                else
                {
                    /* No interface is active. Check any interface is selected now.
                       If yes, start the configuration. */
                    if (INVALID_DEV != interface_selected)
                    {
                        ip_if_type = IP_IF_ETHERNET;
                        /* Set device and port details */
                        status = SetNetworkDevAndPort(interface_selected, 0);

                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_DETECTED;
                        GetIfaceNameByDevType(carrier_status_pl.iface_name,interface_selected);
                        HandleIPNwDevStatus(&carrier_status_pl, interface_selected);
                        f_ip_iface_details[interface_selected].iface_in_use = TRUE;
                    }
                    else
                    {
                        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                            "Incorrect interface_selected = %d", interface_selected));
                    }
                }
            }
            break;

            case IP_IF_DOWN:
            {
                if ((INVALID_DEV != active_interface) && (active_interface == nw_device_type))
                {
                    /* There is an existing interface which is configured and running and has gone down. */
                    status = GetIfaceNameByDevType(carrier_status_pl.iface_name,active_interface);
                    if(OK == status)
                    {
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;
                        HandleIPNwDevStatus(&carrier_status_pl, active_interface);
                        f_ip_iface_details[active_interface].iface_in_use = FALSE;
                    }
                }

                else if ((INVALID_DEV == active_interface))
                {
                    /* There is no active interface, however we got down, to make netutil update, invoke HandleIPNwDevStatus */

                    /*Use case: When box boots with existing IP address (acquired from running udhcpc at the start), Shim will
                        post eth down notifiction to core and below is where the existing IP and route entries are removed*/
                    status = GetIfaceNameByDevType(carrier_status_pl.iface_name,ETHERNET_DEV);
                    if(OK == status)
                    {
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;
                        HandleIPNwDevStatus(&carrier_status_pl, ETHERNET_DEV);
                    }
                }

                /* Selecting the interface to establish the return path based on the device priority and availability */
                status = SelectIPInterfaceForConnection(&interface_selected);

                IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "SelectIPInterfaceForConnection interface_selected = %d status = %d",
                        interface_selected, status));

                /* No interface is active. Check any interface is selected now.
                   If yes, start the configuration. */
                if (INVALID_DEV != interface_selected)
                {
                    ip_if_type = IP_IF_ETHERNET;
                    /* Set device and port details */
                    status = SetNetworkDevAndPort(interface_selected, 0);

                    if ((ETHERNET_DEV == interface_selected) ||
                        ((OK == WifiGetAvailableStatus(&availability_flag)) && (TRUE == availability_flag)))
                    {
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_DETECTED;

                        if (IsCoexistenceEnabled())
                        {
                            IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                                "IsCoexistenceEnabled = TRUE so not bringing up interface_selected=%d ",interface_selected));
                        }
                        else
                        {
                             GetIfaceNameByDevType(carrier_status_pl.iface_name,interface_selected);
                             HandleIPNwDevStatus(&carrier_status_pl, interface_selected);
                        }
                        f_ip_iface_details[interface_selected].iface_in_use = TRUE;
                    }
                }
                else
                {
                    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                        "Incorrect interface_selected = %d", interface_selected));
                }
            }
            break;

            default:
                break;
        }
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
        "exit status = %d", status));

    return status;
#else /* !ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    if (MOCA_DEV == nw_device_type)
    {
    
        IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
        "Got Moca stat returning operation_status 0x%X", operation_status));
        return OK;
    }
#endif
    if (TRUE != GetInterfaceSwitchingEnabled())
    {
        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
            "Interface reset in progress, hence switching is disabled "));
        return OK;
    }

  /* Updating interface details */
    status = UpdateIPInterfaceDetails(nw_device_type, operation_status, iface_type);

    if(OK == status)
    {
        /* Fetch the currently active interface. */
        (void)GetActiveNwDevType(&active_interface);

        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
            "active_interface = %d", active_interface));

        /* Check whether the currently active interface and the selected interface for
           return path configuration are same, then discard the configuration as it is already configured. */
        switch (operation_status)
        {
            case IP_IF_UP:
            {
                /* Selecting the interface to establish the return path based on the device priority and availability */
                status = SelectIPInterfaceForConnection(&interface_selected);

                IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "SelectIPInterfaceForConnection interface_selected = %d status = %d",
                        interface_selected, status));

                if (INVALID_DEV != active_interface)
                {
                    /* There is an existing interface which is configured and running. */
                    /* Check whether the new interface is selected or not. */
                    if ((active_interface != interface_selected) && (OK == status))
                    {
                        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                        "switching to interface_selected [%d]", interface_selected));
                        /* Another interface is selected. Hence First, shutdown the active interface. */
                        status = GetDefaultIfaceName(carrier_status_pl.iface_name);
                        if(OK == status)
                        {
                            carrier_status_pl.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;
                            HandleIPNwDevStatus(&carrier_status_pl);
                            f_ip_iface_details[active_interface].iface_in_use = FALSE;
                        }
                        /* Select the other interface now. */
                        if ((ETHERNET_DEV == interface_selected) || (WIFI_DEV == interface_selected)
                            || (MOCA_DEV == interface_selected) || (BRIDGE_DEV == interface_selected))
                        {
                            ip_if_type = IP_IF_ETHERNET;
                            /* Set device and port details */
                            status = SetNetworkDevAndPort(interface_selected, 0);
                            GetDefaultIfaceName(carrier_status_pl.iface_name);
                                carrier_status_pl.carrier_status = NW_DEV_CARRIER_DETECTED;
                            HandleIPNwDevStatus(&carrier_status_pl);

                            f_ip_iface_details[interface_selected].iface_in_use = TRUE;
                        }
                        else
                        {
                            IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                                "Interface switching Incorrect interface_selected [%d]", interface_selected));
                        }
                    }
                    else
                    {
                        /* Active interface is the selected interface, Hence nothing to be done. */
                        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                        "active_interface is of high priority status = %d", status));
                        #if defined(ENABLE_MOCA_SUPPORT) && defined(ENABLE_BRIDGE_SUPPORT)
                        if(active_interface == BRIDGE_DEV)
                        {
                           carrier_status_pl.carrier_status = NW_SUB_DEV_CARRIER_DETECTED;
                           HandleIPNwSubDevStatus(&carrier_status_pl);
                        }
                        #endif
                    }
                }
                else
                {
                    /* No interface is active. Check any interface is selected now.
                       If yes, start the configuration. */
                    if (INVALID_DEV != interface_selected)
                    {
                        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                        "No interface is active Enable interface_selected [%d]", interface_selected));
                        ip_if_type = IP_IF_ETHERNET;
                        /* Set device and port details */
                        status = SetNetworkDevAndPort(interface_selected, 0);

                        GetDefaultIfaceName(carrier_status_pl.iface_name);
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_DETECTED;
                        HandleIPNwDevStatus(&carrier_status_pl);

                        f_ip_iface_details[interface_selected].iface_in_use = TRUE;
                    }
                    else
                    {
                        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                            "IP_IF_UP:Incorrect interface_selected = %d", interface_selected));
                    }
                }
            }
            break;

            case IP_IF_DOWN:
            {
#ifdef ENABLE_BRIDGE_SUPPORT
                if(nw_device_type == BRIDGE_DEV)
                {
                    BridgeDeInit();
                }
#endif
                if ((INVALID_DEV != active_interface) && (active_interface == nw_device_type))
                {
                    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "Disable active_interface = %d", active_interface));
                    /* There is an existing interface which is configured and running and has gone down. */
                    status = GetDefaultIfaceName(carrier_status_pl.iface_name);
                    if(OK == status)
                    {
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;
                        HandleIPNwDevStatus(&carrier_status_pl);
                        f_ip_iface_details[active_interface].iface_in_use = FALSE;
                    }
                }

                else if ((INVALID_DEV == active_interface))
                {
                    /* There is no active interface, however we got down, to make netutil update, invoke HandleIPNwDevStatus */
                    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "There is no active interface, however we got down"));
                    status = GetDefaultIfaceName(carrier_status_pl.iface_name);
                    if(OK == status)
                    {
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;
                        HandleIPNwDevStatus(&carrier_status_pl);
                    }
                }

                /* Selecting the interface to establish the return path based on the device priority and availability */
                status = SelectIPInterfaceForConnection(&interface_selected);

                IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "SelectIPInterfaceForConnection interface_selected = %d status = %d",
                        interface_selected, status));

                /* No interface is active. Check any interface is selected now.
                   If yes, start the configuration. */
                if (INVALID_DEV != interface_selected)
                {
                    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "enable interface_selected =%d ",interface_selected));
                    ip_if_type = IP_IF_ETHERNET;
                    /* Set device and port details */
                    status = SetNetworkDevAndPort(interface_selected, 0);

                    if ((ETHERNET_DEV == interface_selected)
#ifdef ENABLE_WIFI_SUPPORT
                        ||
                        ((OK == WifiGetAvailableStatus(&availability_flag)) && (TRUE == availability_flag))
#endif
                        || ( MOCA_DEV == interface_selected) ||(BRIDGE_DEV == interface_selected)
                        )
                    {
                        GetDefaultIfaceName(carrier_status_pl.iface_name);
                        carrier_status_pl.carrier_status = NW_DEV_CARRIER_DETECTED;
                        HandleIPNwDevStatus(&carrier_status_pl);

                        f_ip_iface_details[interface_selected].iface_in_use = TRUE;
                    }
                }
                else
                {
                    IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
                    "active_interface was not disabled or no interface avalable to enable "));
                }
            }
            break;

            default:
                break;
        }
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UpdateIPInterfaceDetailsAndSelectForConnect",
        "exit status = %d", status));

    return status;

#endif /* end  !ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/
}

/******************************************************************************
 *
 *  Function Name : SelectIPInterfaceForConnection
 *  Description   : This function is used to Select proper network device based on the priority and device
 *                  availabilty.
 *
 *  Input Params  : none.
 *
 *  Output Params : NW_DEV_TYPE nw_device_type - network device type.
 *
 *  Changes       : none.
 *
 *  Returns       : STATUS - OK/NOT_OK.
 *
 ******************************************************************************/
static STATUS SelectIPInterfaceForConnection(NW_DEV_TYPE *nw_device_type)
{
    UBYTE counter = 0;
    UBYTE priority = INVALID_PRIORITY;
    STATUS ret_status = NOT_OK;
    NW_DEV_TYPE active_interface = INVALID_DEV;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "SelectIPInterfaceForConnection", "entry"));

#ifndef FEATURE_HMC_NWMGR_SUPPORTED
    /* handling the scenario where iface_availability status for ethernet is unknown */
    if(f_ip_iface_details[ETHERNET_DEV].iface_availability == IP_IF_AVAILABILITY_UNKNOWN)
    {
        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SelectIPInterfaceForConnection",
                            "IP_IF_AVAILABILITY_UNKNOWN for ETHERNET_DEV"));
        return ret_status;
    }
#endif

    (void)GetActiveNwDevType(&active_interface);
    if (active_interface != INVALID_DEV)
    {
        priority = f_ip_iface_details[active_interface].iface_priority;
    }

    for(counter = 0; (counter < MAX_NUM_OF_IFACES); counter++)
    {
        if (counter == active_interface)
            continue;

        IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SelectIPInterfaceForConnection",
            "priority: [%d] iface_in_use: [%d] iface_availability: [%d]",
            f_ip_iface_details[counter].iface_priority,
            f_ip_iface_details[counter].iface_in_use,
            f_ip_iface_details[counter].iface_availability));

        if((f_ip_iface_details[counter].iface_availability == IP_IF_AVAILABLE) &&
 #ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT /*If interface co-existence is enabled,then priority checking has no meaning, so skip it*/
            (IsCoexistenceEnabled()  ||
 #endif
           (f_ip_iface_details[counter].iface_priority <= priority) &&
           (f_ip_iface_details[counter].part_of_bridge == FALSE)
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
           )
#endif
        )
        {
            *nw_device_type = counter;
            ret_status  = OK;
            break;
        }
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SelectIPInterfaceForConnection",
        "nw_device_type = %d, ret_status = %d",
            *nw_device_type, ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : GetActiveNwDevType
 *  Description   : This function is used to get the active network device type.
 *
 *  Input Params  : none.
 *
 *  Output Params : NW_DEV_TYPE nw_device_type - network device type.
 *
 *  Changes       : none.
 *
 *  Returns       : STATUS - OK/NOT_OK
 *
 ******************************************************************************/
STATUS GetActiveNwDevType(NW_DEV_TYPE *nw_device_type)
{
    UBYTE counter = 0;
    STATUS status = OK;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "GetActiveNwDevType", "entry"));

    if (nw_device_type != NULL)
    {
        *nw_device_type = INVALID_DEV;
        for(counter = 0;counter < MAX_NUM_OF_IFACES;counter++)
        {
            if(TRUE == f_ip_iface_details[counter].iface_in_use)
            {
                *nw_device_type = counter;
                break;
            }
        }
        IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "GetActiveNwDevType", " nw_device_type = %d",
                 *nw_device_type));
    }
    else
    {
        status = NOT_OK;
        IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "GetActiveNwDevType", "Invalid reference to nw_device_type"));
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "GetActiveNwDevType", " status = %d",
                 status));

    return status;
}

/**********************************************************************
 *
 *  Function Name : HandleNwDevStatusForDynamicSwitching
 *  Description   : This function is the trigger to update the network device info based on the
 *                        carrier status
 *
 *  Input Params  : IP_PL_NW_DEV_CARRIER_STATUS *payload
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 **********************************************************************/
void HandleNwDevStatusForDynamicSwitching(IP_PL_NW_DEV_CARRIER_STATUS *payload)
{
    STATUS status = OK;
    NW_DEV_TYPE nw_dev_type = INVALID_DEV;
    OPER_STATUS operation_status = IP_IF_UNKNOWN;

    if (payload != NULL)
    {
        if(strcmp((char *)payload->iface_name, "eth0") == 0)
        {
            nw_dev_type = ETHERNET_DEV;
        }
        else if (strcmp((char *)payload->iface_name, "gphy") == 0)
        {
            nw_dev_type = ETHERNET_DEV;
        }
#ifdef ENABLE_MOCA_SUPPORT
        else if (strcmp((char *)payload->iface_name, "eth1") == 0)
        {
            nw_dev_type = MOCA_DEV;
        }
#endif
#ifdef ENABLE_BRIDGE_SUPPORT

        else if (strcmp((char *)payload->iface_name, "br0") == 0)
        {
            nw_dev_type = BRIDGE_DEV;
        }
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
	 else if (strcmp((char *)payload->iface_name,NETWORK_BRIDGE_NAME) == 0)
        {
            nw_dev_type = BRIDGE_DEV;
        }
        else if (strcmp((char *)payload->iface_name, NETWORK_MOCA_NAME) == 0)
        {
            nw_dev_type = MOCA_DEV;
        }
#endif

        else
        {
            nw_dev_type = WIFI_DEV;
        }
        operation_status = (payload->carrier_status == NW_DEV_CARRIER_DETECTED) ? IP_IF_UP : IP_IF_DOWN;

        status = UpdateIPInterfaceDetailsAndSelectForConnect(nw_dev_type, operation_status, IP_IF_ETHERNET);

        IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleNwDevStatusForDynamicSwitching","UpdateIPInterfaceDetailsAndSelectForConnect status = %d nw_dev_type =%d ", status,nw_dev_type));
    }
}

/*****************************************************************************
 *
 *  Function Name : HandleWiFiDeviceUpdate
 *  Description   : This will updated the availability flag for WiFi device
 *                  based on the attach and detach notifications.
 *
 *  Input Params  : IP_PL_PNP_DEVICE_INFO *payload
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ****************************************************************************/
void HandleWiFiDeviceUpdate(IP_PL_PNP_DEVICE_INFO *payload)
{
    /* This is required only for WiFi device, so the below condition check */
    if ((payload != NULL) && (payload->sub_device_type == PNP_SUB_DEV_TYPE_WIFI))
    {
        IFTYPE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleWiFiDeviceUpdate",
                    "payload->pnp_event", payload->pnp_event));
        /* On attach notification set f_wifi_globals_info.wifi_dev_select_flag
           as TRUE. If ethernet is not available then set the interface name for WiFi. */
        if (payload->pnp_event == 0/*DEVICE_EVENT_PLUGGED*/)
        {
#ifdef ENABLE_WIFI_SUPPORT
            (void)WifiSetDeviceSelection(TRUE);
#endif
            if (IP_IF_UNAVAILABLE == f_ip_iface_details[ETHERNET_DEV].iface_availability)
            {
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                (void)WiFiSetNetworkDevAndPort(WIFI_DEV, 0);
#else
                (void)SetNetworkDevAndPort(WIFI_DEV, 0);
#endif
            }
        }
        /* On dettach notification make f_wifi_globals_info.wifi_dev_select_flag as FALSE */
        else if(payload->pnp_event == 1/*DEVICE_EVENT_UNPLUGGED*/)
        {
            IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleWiFiDeviceUpdate",
                "DEVICE_EVENT_UNPLUGGED"));
#ifdef ENABLE_WIFI_SUPPORT
            (void)WifiSetDeviceSelection(FALSE);
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
            (void)WiFiSetNetworkDevAndPort(ETHERNET_DEV, 0);
#else
            (void)SetNetworkDevAndPort(ETHERNET_DEV, 0);
#endif
        }
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleWiFiDeviceUpdate", "exit"));
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/*****************************************************************************
 *
 *  Function Name : IsCoexistenceEnabled
 *  Description   : Co-existance of multiple interfaces is currently supported only
 *                  if the box is in IPMC mode (Viasat Requirement). So this function
 *                  checks for the installation mode and returns the status accordingly.
 *
 *  Input Params  : none
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : boolean : if coexistence is enabled or not
 *
 ****************************************************************************/
BOOLEAN IsCoexistenceEnabled(void)
{
    BOOLEAN is_enabled = FALSE;

    if (GetInstallationMode() == IPMC_OTT_MODE)
    {
        is_enabled = TRUE;
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IsCoexistenceEnabled", "is_enabled=%d",is_enabled));

    return is_enabled;
}

/*****************************************************************************
 *
 *  Function Name : IsBindPreferenceSet
 *  Description   : Co-existance of multiple interfaces is currently supported only
 *                  if the box is in IPMC mode (Viasat Requirement). So this function
 *                  checks if the bind preference is set and returns the status accordingly.
 *
 *  Input Params  : NW_DEV_TYPE    The Network Device Type
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : boolean : if binding preference is set or not
 *
 ****************************************************************************/
BOOLEAN IsBindPreferenceSet(NW_DEV_TYPE *http_int_pref)
{
    BOOLEAN is_set = FALSE;
    USHORT indx =0;

    for (indx =0 ; (indx < MAX_NUM_COEXISTING_INTERFACES) ; indx ++)
    {
        if(http_int_pref[indx] != INVALID_DEV)
        {
            is_set = TRUE;
            break;
        }
    }

    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IsBindPreferenceSet", "is_set=%d",is_set));

    return is_set;
}
#endif


#ifdef ENABLE_BRIDGE_SUPPORT
/*****************************************************************************
 *
 *  Function Name : HandleIpBridgeInit
 *  Description   : Once BRIDGE is being init by moca_manager/helper , it is better to avoid switching and
*                   DHCP on interfaces which are part of bridge to avoid un expected driver errors
 *  Input Params  : interface name of bridge
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ****************************************************************************/
void HandleIpBridgeInit( OS_EVENT *mailbox, USHORT mailbox_count , UBYTE source_id)
{
    UBYTE status = NOT_OK;
    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleIpBridgeInit", "entry"));

    NW_DEV_TYPE bridged_dev_one = INVALID_DEV;
    NW_DEV_TYPE bridged_dev_two = INVALID_DEV;
    status = BridgeGetBridgedNWDevices(&bridged_dev_one , &bridged_dev_two);
    if(status == OK)
    {
        f_ip_iface_details[bridged_dev_one].part_of_bridge = TRUE;
        f_ip_iface_details[bridged_dev_two].part_of_bridge = TRUE;
    }
    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleIpBridgeInit", "status = %d",status));
    OSSyncResponse(NULL, 0, mailbox, OSGetTaskID(), source_id, status, mailbox_count);
}


/*****************************************************************************
 *
 *  Function Name : DeMarkInterfacePartofBridge
 *  Description   : since bridge is DOWN, interfaces part of bridge can go for switching and DHCP
 *  Input Params  : interfaces part of bridge
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : boolean : if binding preference is set or not
 *
 ****************************************************************************/

static void BridgeDeInit(void)
{

    UBYTE status = NOT_OK;
    NW_DEV_TYPE bridged_dev_one = INVALID_DEV;
    NW_DEV_TYPE bridged_dev_two = INVALID_DEV;

    IFTYPE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "BridgeDeInit", "entry"));
    status = BridgeGetBridgedNWDevices(&bridged_dev_one , &bridged_dev_two);
    if(status == OK)
    {
        f_ip_iface_details[bridged_dev_one].part_of_bridge = FALSE;
        f_ip_iface_details[bridged_dev_two].part_of_bridge = FALSE;
    }
    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "BridgeDeInit", "status = %d",status));
}
#endif

#ifdef ENABLE_DYNAMIC_RETURNPATH
/*****************************************************************************
 *
 *  Function Name : SetInterfaceSwitchingEnabled
 *  Description   : This is to disable/enable run time interface switching.
                    This is required to avoid unwanted switch during interface reset
 *  Input Params  : FLAG to enable disable interface switching
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ****************************************************************************/
void SetInterfaceSwitchingEnabled(BOOLEAN enable)
{
    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetInterfaceSwitchingEnabled", "enable = %d",enable));
    interface_switch_enabled =  enable;
}

/*****************************************************************************
 *
 *  Function Name : GetInterfaceSwitchingEnabled
 *  Description   : return FLAG indicating interface switching enabled/disabled
 *  Input Params  : none
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : FLAG
 *
 ****************************************************************************/

BOOLEAN GetInterfaceSwitchingEnabled()
{
    IFTYPE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetInterfaceSwitchingEnabled", "interface_switch_enabled = %d",interface_switch_enabled));
    return interface_switch_enabled;
}
#endif
