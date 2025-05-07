/*****************************************************************************
*  Copyright (c) 1996-2008  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Netutils
*  File Name           :
*  Author              : Srinivasa Raghavan
*  Originated          :
*
*  Description         : Netutils api
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* general includes */
#include "ucos.h"
#include "xtvtypes.h"

#include "device.h"

/* HDI includes */
#include "type.h" /*Using boolean */
#include "hditype.h"



/*API includes */
#include "apitype.h"/*NetUtils.h uses types in this + data types*/
#include "api_cmm.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apiofs.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* Intermodule includes */
#include "netutils.h"
#include "coredbg.h"
#include "rtc.h"
#include "trgsvm.h"
#include "ip_util.h"
#include "ipevent.h"
#include "network_dev.h"
#include "nwtype.h"
#include "nwapi.h"

/* Intramodule includes */

/* CQ1751697 - When we change box IP from one static IP to another static IP the netutils status
   shall be set to NU_IP_STATUS_UNKNOWN before configuring new IP so this status is also
   considered as valid */
#define IS_VALID_IP_IF_STATUS(x) ((x >= NU_IP_EV_IPADDR_OK) && (x <= NU_IP_STATUS_UNKNOWN))

#define IP_IF_TYPE_VALID(x) ((x >= NU_IF_TYPE_UART) && (x < NU_IF_TYPE_LAST_ENTRY)) /* check for a valid interface type that has*/
/*Forward declarations*/

static OS_EVENT *nu_ip_status_sem;
/* On Bootup, CASM task registers for network status callback from netutils. */
/* since casm task has higher priority than netutils, it pends on a semaphore which is yet to be created by netutils leading to crash*/
/* Hence if nu_ip_status_sem is not yet created, we create it based on whether nu_ip_status_initialised == FALSE */
static BOOLEAN nu_ip_status_initialised = FALSE;

static ULONG GetHandle(void);

typedef struct _nu_internal_list{
    NU_IP_STATUS_CB cb_func;
    ULONG cb_handle;
    struct _nu_internal_list * next;
    NU_INTERFACE_TYPE interface_type;
    BOOLEAN in_use;
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    BOOLEAN preference;
#endif
}NU_INTERNAL_LIST;

static NU_INTERNAL_LIST * link_start = (NU_INTERNAL_LIST * )NULL;

static NU_INTERNAL_LIST f_nu_internal_list[NU_MAX_NO_ENTRIES] = {{0}};

/*
nu_internal_if_status : Mainatins the status of individual connection
                        Local to this file.
*/
typedef struct nu_internal_if_status{
    NU_INTERFACE_TYPE interface_type;
    NU_IP_STATUS ip_status;
}NU_INTERNAL_IF_STATUS;


static NU_INTERNAL_IF_STATUS internal_status[] = {
                        {NU_IF_TYPE_UART,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_ETHERNET_0,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_ETHERNET_1,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_ETHERNET_2,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_ETHERNET_3,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_WLAN_0,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_USB,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_IPSTN,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_EPSTN,NU_IP_STATUS_UNKNOWN},
                        {NU_IF_TYPE_USB_CDC_ACM,NU_IP_STATUS_UNKNOWN}/* CQ 1115232 - Added USB ACM device support */
};
/* static functions */
static NU_INTERNAL_LIST* NUGetFreeList(void);
static void NUFreeListEntry(NU_INTERNAL_LIST* list_entry);

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
extern BOOLEAN IsCoexistenceEnabled(void);
#endif

/*******************************************************************************
 *  Function Name : NUGetIPInterfaceStatus
 *  Description   : Gets the current IP status of the box
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE interface_type
 *                            interface for which ip status has to
 *                            be observed
 *                            currently only supports Ethernet 0.
 *                            Needs to implement for
 *                            other interface as well
 *
 *                  Param 2 : NU_IP_STATUS ip_status, notifies this status to
 *                            all the functions listening to this
 *
 *  Changes       :
 *  Returns       : void function
 ******************************************************************************/
static void NotifyStatusCbImpl(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status)
{
    NU_INTERNAL_LIST * p_notify;
    UBYTE os_err;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    NW_DEV_TYPE nw_device_type;
    NU_INTERFACE_TYPE active_int_type;
    BOOLEAN is_coexistence_enabled = IsCoexistenceEnabled(); 
#endif
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */


    OSSemPend(nu_ip_status_sem, 0, &os_err);
    p_notify = link_start;
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSB2", "IP Acquired"));
    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSB2", "IP Acquired"));                    

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    GetActiveNwDevType(&nw_device_type);
    active_int_type = ConvertNWDevTypeToNUIntType(nw_device_type);
    CoreDebug("netutils.c \t NotifyStatusCbImpl is_coexistence_enabled=%d active_int_type=%d interface_type=%d, ip_status=%d\n",
               is_coexistence_enabled,
               active_int_type,
               interface_type,
               ip_status);                         
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
        memset(&msg, 0, sizeof(EMS_SRV_MSG));
        msg.msg_class =E_EMS_SRV_CLASS_SERVICE_DYNAMIC_STB_EVENT;
        msg.type = E_EMS_SRV_MSG_CLASS_TYPE_DYNAMIC_NETWORK_STATUS;
        msg.info.ems_dynamic_stb_event_info.network_status = (UBYTE)ip_status;
        EMS_MONITOR_SendMessage(&msg);
#endif

    if(IS_VALID_IP_IF_STATUS(ip_status))
    {
        while(p_notify)
        {
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
            if((is_coexistence_enabled && (p_notify->preference == TRUE) && (p_notify->interface_type == interface_type)) /*If co-existence is enabled, and preference is set then send only the notifcation for the interface that is registered*/
                ||(is_coexistence_enabled && (p_notify->preference == FALSE)  && (active_int_type == interface_type)) /*If co-existence is enabled, and preference is not set then send only 1 ntfn of whichever is active*/
                ||(!is_coexistence_enabled && (active_int_type == interface_type))) /*If co-existence is not enabled,  then send only 1 ntfn of whichever is active  */
#else                
            if(interface_type == p_notify->interface_type)
#endif                
            {
                (*p_notify->cb_func)(interface_type,ip_status);
            }
            p_notify = p_notify->next;
        }
    }
    OSSemPost(nu_ip_status_sem);
}
/*******************************************************************************
 *  Function Name : NUGetIPInterfaceStatus
 *  Description   : Gets the current IP status of the box
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE interface_type
 *                            interface for which ip status has to
 *                            be observed
 *                            currently only supports Ethernet 0.
 *                            Needs to implement for
 *                            other interface as well
 *
 *                  Param 2 : NU_IP_STATUS * ip_status
 *                            output param, current ip status is copied
 *                            or  assigned to this variable
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - NULL pointer passed or IFtype not supported
 *
 ******************************************************************************/

STATUS NUGetCurrentIPInterfaceStatus(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS *ip_status)
{
    STATUS return_status = NOT_OK;
    UBYTE os_err;

    if(FALSE == nu_ip_status_initialised)
    {
        NUIPStatusInit();
    }

    if(!IP_IF_TYPE_VALID(interface_type))
    {
        CoreDebug("netutils.c \t NUGetCurrentIPInterfaceStatus invalid interface type\n");                        
    }
    else
    {
        if(NULL == ip_status)
        {
            CoreDebug("netutils.c \t NUGetCurrentIPInterfaceStatus invalid interface type\n");
        }
        else
        {
            OSSemPend(nu_ip_status_sem, 0, &os_err);
            *ip_status = internal_status[interface_type].ip_status;
            return_status = OK;
            OSSemPost(nu_ip_status_sem);              
        }
    }
    return return_status;
}


/*******************************************************************************
 *  Function Name : NUGetIPInterfaceStatus
 *  Description   : Gets the current IP status of the box
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE interface_type
 *                            interface for which ip status has to
 *                            be observed
 *                            currently only supports Ethernet 0.
 *                            Needs to implement for
 *                            other interface as well
 *
 *                  Param 2 : NU_IP_STATUS_CB status_cb_func
 *                            Callback function to give the interface status
 *                            changes
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - NULL pointer passed or IFtype not supported
 *
 ******************************************************************************/
STATUS NUGetIPInterfaceStatus(NU_INTERFACE_TYPE interface_type,
                              NU_IP_STATUS_CB status_cb_func, ULONG *cb_handle)
{
    STATUS return_status = NOT_OK;
    NU_INTERNAL_LIST * p_list;
    UBYTE os_err;

    if(FALSE == nu_ip_status_initialised)
    {
        NUIPStatusInit();
    }

    OSSemPend(nu_ip_status_sem, 0, &os_err);

    if(!IP_IF_TYPE_VALID(interface_type))
    {
        CoreDebug("netutils.c \t NUGetIPInterfaceStatus invalid interface type\n");
    }
    else
    {
        if(!status_cb_func)
        {
            CoreDebug("netutils.c \t NUGetIPInterfaceStatus invalid Pointer Error!!\n");
        }
        else
        {
            if(!link_start)
            {
                link_start = NUGetFreeList();

                if(NULL != link_start)
                {
                    link_start->cb_func = status_cb_func;
                    link_start->cb_handle = *cb_handle = GetHandle();
                    link_start->interface_type = interface_type;
                    link_start->next = (NU_INTERNAL_LIST *)0;
                    link_start->in_use = TRUE;

                    /* If the Interface state is other than NU_IP_STATUS_UNKNOWN it is required to update the caller */
                    if(internal_status[interface_type].ip_status != NU_IP_STATUS_UNKNOWN)
                    {
                        (*status_cb_func)(interface_type,internal_status[interface_type].ip_status);
                    }

                    return_status = OK;
                }
                else
                {
                    /* If it comes here then the size of NU_MAX_NO_ENTRIES may have to be increased */
                    CoreDebug("netutils.c \t NUGetIPInterfaceStatus Insufficient memory to allocate memory for registering call back\n");
                }
            }
            else
            {

                p_list = link_start;

                while(p_list->next)
                {
                    p_list = p_list->next;
                }

                /* Get a free entry from the global list */
                p_list ->next = NUGetFreeList();
                p_list = p_list->next;

                if(p_list)
                {
                    p_list->cb_func = status_cb_func;
                    p_list->cb_handle = *cb_handle = GetHandle();
                    p_list->interface_type = interface_type;
                    p_list->next = (NU_INTERNAL_LIST *)0;
                    p_list->in_use = TRUE;

                    /* If the Interface state is other than NU_IP_STATUS_UNKNOWN it is required to update the caller */
                    if(internal_status[interface_type].ip_status != NU_IP_STATUS_UNKNOWN)
                    {
                       (*status_cb_func)(interface_type,internal_status[interface_type].ip_status);
                    }

                    return_status = OK;
                }
                else
                {
                    CoreDebug("netutils.c \t NUGetIPInterfaceStatus Insufficient memory to allocate memory for registering call back\n");
                }
            }
        }
    }

    OSSemPost(nu_ip_status_sem);
    return return_status;
}

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
/*****************************************************************************
 *  Function Name : NUSetPreferenceForIPStatusNotification
 *  Description   : Sets the preference of notification for a client. Netutils will
 *                  notify client of IP status' only for the interface that it registered
 *                  the callback for and ignore status' of other interfaces (see NotifyStatusCbImpl()) 
 *
 *  Parameters    : Param 1 : cb_handle :the callback handle returned at time of
 *                            registration (see NUGetIPInterfaceStatus())for IP status 
 *                            to netutils by the client
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - could not find the registered handle
 *
 ****************************************************************************/
STATUS NUSetPreferenceForIPStatusNotification(ULONG cb_handle) 
{
    STATUS ret_status = NOT_OK;
    NU_INTERNAL_LIST * p_list;
    UBYTE os_err;

   OSSemPend(nu_ip_status_sem, 0, &os_err);
   p_list = link_start;

    while(p_list)
    {
        if (p_list ->cb_handle == cb_handle)
        {
            p_list->preference = TRUE;
            ret_status = OK;
            break;
        }
        p_list = p_list->next;
     }

    
    if (ret_status== OK)
    {
        CoreDebug("\n NUSetPreferenceForIPStatusNotification : Preference set as [%d] for cb_handle=0x%X \n", p_list->interface_type,cb_handle);
    }
    else
    {
        CoreDebug("\n NUSetPreferenceForIPStatusNotification : Could not set Preference as cb_handle=0x%X not found! \n" ,cb_handle);        
    }
    
   OSSemPost(nu_ip_status_sem);

    return ret_status;
}
#endif

/*****************************************************************************
 *  Function Name : NUUpdateIFIpStatus
 *  Description   : Sets the current IP status of the box and interface
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE interface_type
 *                            interface for which ip status has to
 *                            be observed
 *                            currently only supports Ethernet 0.
 *                            Needs to implement for
 *                            other interface as well
 *
 *                  Param 2 : NU_IP_STATUS ip_status
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - IFtype not supported or status not supported
 *
 *  Caller        : Called by iftype wrappers, eg openEthernet when succeeds
 *                  in setting up the ip interface calls this to update its
 *                  status to all listener
 ****************************************************************************/
STATUS NUUpdateIFIpStatus(NU_INTERFACE_TYPE interface_type,
                          NU_IP_STATUS ip_status)
{
    STATUS return_status = NOT_OK;

    if(FALSE == nu_ip_status_initialised)
    {
        NUIPStatusInit();
    }

    CoreDebug("\nNUUpdateIFIpStatus: TaskId=%d if_type=%d ip_status=%d\n", OSGetTaskID(), interface_type, ip_status);

    if(IS_VALID_IP_IF_STATUS(ip_status) && IP_IF_TYPE_VALID(interface_type))
    {
        if((internal_status[interface_type].ip_status != ip_status)
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
            || (ip_status == NU_IP_EV_IPADDR_NEW_IP)
#endif
         || (ip_status == NU_IP_EV_SUB_CARRIER_DETECTED)
          )
        {
            /* sub carrier do not represent actual ip-connection 
               Currently clients do not handle NU_IP_EV_SUB_CARRIER_DETECTED state for IP connection 
               hence internal_status need not be updated */
            if (ip_status != NU_IP_EV_SUB_CARRIER_DETECTED)
            {
                internal_status[interface_type].ip_status = ip_status;
            }
            NotifyStatusCbImpl(interface_type,ip_status);
        }

        return_status = OK;
    }
    return  return_status;
}

/*****************************************************************************
 *  Function Name : GetHandle
 *  Description   : This fucntion generates a unique cb handle
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : New cb handle generated
 *
 *****************************************************************************/
static ULONG GetHandle(void)
{
    static ULONG cb_handle = 0;

    return cb_handle++;
}

/*****************************************************************************
 *  Function Name : NUUnregisterIPStatusNotification
 *  Description   : This fucntion would unregister the notification callback
 *
 *  Parameters    : Param 1 : ULONG cb_handle
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - If couldn't find an entry for the handle passed
 *
*****************************************************************************/

STATUS NUUnregisterIPStatusNotification(ULONG cb_handle)
{
    STATUS return_status = NOT_OK;
    NU_INTERNAL_LIST * p_notify;
    NU_INTERNAL_LIST * prev = NULL;
    UBYTE os_err;

    if(FALSE == nu_ip_status_initialised)
    {
        NUIPStatusInit();
    }

    OSSemPend(nu_ip_status_sem, 0, &os_err);

    p_notify = prev = link_start;

        while(p_notify != NULL)
        {
            if(p_notify->cb_handle == cb_handle)
            {
                if(p_notify == link_start)
                {
                   link_start = p_notify->next;
                }
                else
                {
                    prev->next = p_notify->next;
                }

                /* Frees the global entry used for registering so it can be used again*/
                NUFreeListEntry(p_notify);

                p_notify = NULL;
                return_status = OK;
            }
            else
            {
                prev = p_notify;
                p_notify = p_notify->next;
            }
        }

    OSSemPost(nu_ip_status_sem);

    return  return_status;
}

/*****************************************************************************
 *  Function Name : NUIPSatusInit
 *  Description   : This fucntion handles the initialization required for IP interface
 *                  status notfication handling.
 *
 *  Parameters    : Param 1 : ULONG cb_handle
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - If couldn't find an entry for the handle passed
 *
******************************************************************************/

void NUIPStatusInit(void)
{
    nu_ip_status_initialised = TRUE;
    nu_ip_status_sem = OSSemCreate(1);
}


#ifndef TRECK_DHCP_CLIENT_CDI

ULONG nw_dev_ip_addr;

/*****************************************************************************
 *  Function Name : NUCheckNwDevAddrChange
 *  Description   : This function polls the change in IP address.
 *
 *  Parameters    : 
 *
 *  Changes       :
 *  Returns       : None
******************************************************************************/

void NUCheckNwDevAddrChange(void)
{
    UBYTE curr_iface_name[NW_IFACE_NAMESIZE];
    NW_IFACE_INFO iface_info;
    STATUS ret_stat = NOT_OK;

    /* Initialize the structures */
    memset(&iface_info, 0, sizeof(NW_IFACE_INFO));

    memset(curr_iface_name, 0, NW_IFACE_NAMESIZE);
    ret_stat = GetDefaultIfaceName(curr_iface_name);
    CoreDebug("\nCurrentIfaceName = %s\n", curr_iface_name);

    if(OK == ret_stat)
    {
        if(NWS_OK == NWGetInterfaceInfo(curr_iface_name, &iface_info))
        {
            if(nw_dev_ip_addr != iface_info.ip_addr)
            {
                CoreDebug("\nUpdating Interface[%s] with Address[%ld]\n", curr_iface_name, iface_info.ip_addr); 
                nw_dev_ip_addr = iface_info.ip_addr;
                NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0,NU_IP_EV_IPADDR_NEW_IP);    
            }
        }
        else
        {
            nw_dev_ip_addr = 0;
            CoreDebug("\nNWGetInterfaceInfo() for %s failed with NW_NOT_OK\n", curr_iface_name);
        }
    }
    else
    {
        nw_dev_ip_addr = 0;
        CoreDebug("\n GetDefaultIfaceName() failed with NOT_OK\n");
    }

}

/*****************************************************************************
 *  Function Name : NUCheckNwDevAddrChangeStatus
 *  Description   : This function polls the IP interface availability status.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : OK - success
                    NOT_OK - Failed

******************************************************************************/

STATUS NUCheckNwDevAddrChangeStatus(void)
{
    UBYTE curr_iface_name[NW_IFACE_NAMESIZE];
    NW_IFACE_INFO iface_info;
    STATUS ret_status = NOT_OK;

    /* Initialize the structures */
    memset(&iface_info, 0, sizeof(NW_IFACE_INFO));

    memset(curr_iface_name, 0, NW_IFACE_NAMESIZE);

    if( ( ON == GetEthernetInterfaceStatus() ) && ( OK == GetDefaultIfaceName(curr_iface_name) ) && ( NWS_OK == NWGetInterfaceInfo(curr_iface_name, &iface_info) ) )
    {
        if(nw_dev_ip_addr != iface_info.ip_addr)
        {
            ret_status = OK;
        }
    }
    return ret_status;
}

/*****************************************************************************
 *  Function Name : NUHandleIPAddrUpdate
 *  Description   : This function updates the cache of IP address.
 *
 *  Parameters    : 
 *
 *  Changes       :
 *  Returns       : None
******************************************************************************/
void NUNwDevAddrUpdate(void *payld)
{
    STATUS ret_stat = NOT_OK;
    UBYTE curr_iface_name[NW_IFACE_NAMESIZE];
    IP_PL_NW_DEV_CARRIER_STATUS *payload = (IP_PL_NW_DEV_CARRIER_STATUS *)payld;

    ret_stat = GetDefaultIfaceName(curr_iface_name);
    CoreDebug("\nCurrentIfaceName = %s payload->iface_name = %s\n", curr_iface_name, payload->iface_name);

    if(OK == ret_stat)
    {
        if((strncmp(payload->iface_name,curr_iface_name, MAX_IFACE_NAME_LENGTH) == 0)
            && (payload->carrier_status == NW_DEV_CARRIER_NOT_DETECTED))
        {
            nw_dev_ip_addr = 0;
        }
    }
    else
    {
        nw_dev_ip_addr = 0;
    }
}
#endif


/*****************************************************************************
 *  Function Name : NUGetDHCPPrivateParameter
 *  Description   : This function is used for getting the privated parameters
 *                  received using dhcp.
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE  iface_type
 *                            type of interface to get data for
 *                  Param 2 : NU_PRIVATE_OPTIONS option_name
 *                            option name to get data for
 *                  Param 3 : void * option_buffer
 *                            Place holder to copy dhcp option
 *                  Param 4 : ULONG *option_buffer_length
 *                            input/output parameter
 *                            specifies number of bytes specified by user as input
 *                            specifies number of bytes copied or received by dhcp
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - If couldn't find an entry for the handle passed
 *
******************************************************************************/
STATUS NUGetDHCPPrivateParameter(NU_INTERFACE_TYPE  iface_type,
                                 NU_DHCP_OPTIONS option_name,
                                 NU_DHCP_VENDOR_SPECIFIC_OPTIONS vendor_specific_option,
                                 void *option_buffer,
                                 ULONG *option_buffer_length)
{
    STATUS return_status = NOT_OK;

    switch(iface_type)
    {
        case NU_IF_TYPE_ETHERNET_0:
        {
#ifdef TRECK_USED
            if(tfDhcpGetOptionData((int)option_name, (int)vendor_specific_option, option_buffer, (unsigned int *)option_buffer_length) == OK)
            {
                return_status = OK;
            }
#endif
        }
        break;
        default:
        break;
    }

    return return_status;
}

/*****************************************************************************
*  Function Name : NUGetFreeList
*  Description   : This fucntion gets a free entry from the global list of
*                  entries if available.
*
*  Parameters    : None
*
*  Changes       :
*  Returns       : NU_INTERNAL_LIST* - If successful
*                : NULL - if all entries are in use.
*
******************************************************************************/

static NU_INTERNAL_LIST* NUGetFreeList(void)
{
    UBYTE indx = 0;
    NU_INTERNAL_LIST *free_list = NULL;

    for(indx=0; indx<NU_MAX_NO_ENTRIES; indx++)
    {
        if(f_nu_internal_list[indx].in_use == FALSE)
        {
            free_list = &(f_nu_internal_list[indx]);
            break;
        }
    }
    return free_list;
}

/*****************************************************************************
*  Function Name : NUFreeListEntry
*  Description   : Frees the entry in the global list so it can be used
*                  bu some other client.
*
*  Parameters    : NU_INTERNAL_LIST* list_entry - pointer to the entry in the list
*                                                 to be freed.
*
*  Changes       :f_nu_internal_list
*  Returns       :None
*
******************************************************************************/

static void NUFreeListEntry(NU_INTERNAL_LIST* list_entry)
{
    if(NULL != list_entry)
    {
        list_entry->in_use = FALSE;
        list_entry->cb_func = NULL;
        list_entry->next = NULL;
        list_entry->cb_handle = NU_INVALID_CB_HANDLE;
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
        list_entry->preference = FALSE;
#endif
        
    }
}

