/*****************************************************************************
*  Copyright (c) 2018-19  : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : HMC_NWMGR
*  File Name        : hmcnwmgr_state.c
*  Author           : Niraj Sinha
*  Originated       :
*
*  Description      : Gets event from HMCNWMGR, and sends to application.
*                     Also handles application request to HMCNWMGR module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdicable.h"
#include "hdiether.h"
#include "device.h"


#include "apitype.h"
#include "ipevent.h"
#include "netutils.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apievent.h"

#include "hmc_nwmgr.h"
#include "apihmcnwmgr.h"

#include "hmcnwmgr_common.h"

#ifdef CDI
#include "shimip.h"
#include "nwtype.h"
#include "nwapi.h"
#include "osw_iface.h"
#include "osw_ether.h"
#endif

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "xnet.h"

#include "dbus_privsvc_interface.h"

/* ULive01481062 */
#include "iface_config.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"



static IPrivSvcHndl f_privsvchndl = NULL;

#define HMC_NWMGR_STATE_MAX_VALUE    3
#define TFTP_COMMAND_LENGTH 64

typedef STATUS (*StateTransition) (void);

extern UBYTE g_pref_iface_name[MAX_IFACE_NAME_LENGTH];
extern HMC_NWMGR_NOTIFY_APP_PARAMS g_state_change_status;
extern NW_DEV_TYPE g_pref_iface_type;
extern OS_EVENT *hmc_nwmgr_sync_sem;


HMC_NWMGR_STATE g_curr_hmc_nwmgr_state = HMC_NWMGR_STATE_UNDEFINED;
BOOLEAN isbridge_iface_in_transition=FALSE;
uint8_t  previous_ip_address[IPV4_ADDRESS_STRING_LENGTH]={0};

static STATUS HMC_NWMGR_StateTransUndefToOnline(void);
static STATUS HMC_NWMGR_StateTransUndefToOffline(void);
static STATUS HMC_NWMGR_StateTransOnlineToOffline(void);
static STATUS HMC_NWMGR_StateTransOfflineToOnline(void);
static STATUS Enable_DHCP_Server(BOOLEAN start);
static STATUS HMC_NWMGR_handle_wifi_online_transition(void);



static StateTransition StateTransition_Fun[HMC_NWMGR_STATE_MAX_VALUE][HMC_NWMGR_STATE_MAX_VALUE] =
{
                    /*UNDEFINED*/                          /*ONLINE*/                                  /*OFFLINE*/
/*UNDEFINED*/       {NULL,                                 HMC_NWMGR_StateTransUndefToOnline,          HMC_NWMGR_StateTransUndefToOffline},
/*ONLINE*/          {NULL,                                 NULL,                                       HMC_NWMGR_StateTransOnlineToOffline},
/*OFFLINE*/         {NULL,                                 HMC_NWMGR_StateTransOfflineToOnline,        NULL}
};




/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_HandleStateChange
 *  Description   : This function process the state change after validation.
 *  Parameters    :[IN]state: New state
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
ULONG HMC_NWMGR_HandleStateChange(HMC_NWMGR_STATE *state)
{
    ULONG status = NOT_OK;
    HMC_NWMGR_STATE new_state = *state;
    HMC_NWMGR_NOTIFY_APP_PARAMS pl = {0};

   g_state_change_status.hmc_nwmgr_data.curr_state =g_curr_hmc_nwmgr_state;
   g_state_change_status.event = HMC_NWMGR_EV_STATE_CHANGE_FAILED;

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_HandleStateChange","Entry  new state %d  curr_state %d",*state,g_curr_hmc_nwmgr_state));
    if(NULL != StateTransition_Fun[g_curr_hmc_nwmgr_state][new_state])
    {
       HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_HandleStateChange","Call Func Ptr"));
        if(OK  != (*StateTransition_Fun[g_curr_hmc_nwmgr_state][new_state])())
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_HandleStateChange","Changing to state %d failed ",new_state));
        }
        else
        {
            /*State Transition was successful*/
            g_curr_hmc_nwmgr_state = new_state;
            pl.event = g_state_change_status.event;
            pl.hmc_nwmgr_data.curr_state = g_curr_hmc_nwmgr_state;
            HMC_NWMGR_SendMsgToApp(&pl);
        }
    }
    else
    {
        g_state_change_status.event = HMC_NWMGR_EV_STATE_CHANGE_INVALID;
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_HandleStateChange","Operation NOT ALLOWED"));
    }


    status = g_state_change_status.event;
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_HandleStateChange","Exit status 0x%X ",status));

    return status;

}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_GetCurrentState
 *  Description   : This function returns the current state of network Manager.
 *  Parameters    :
 *  Changes       :
 *  Returns       :HMC_NWMGR_STATE
 *
 ******************************************************************************/
HMC_NWMGR_STATE HMC_NWMGR_GetCurrentState(void)
{
    return g_curr_hmc_nwmgr_state;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_StateTransUndefToOnline
 *  Description   : This function process the state during bootup.(Undefine to Online)
 *  Parameters    :
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/

static STATUS HMC_NWMGR_StateTransUndefToOnline(void)
{
    UBYTE ret_stat = NOT_OK;
    NW_IFACE_INFO iface_info;
    HMC_NWMGR_NOTIFY_APP_PARAMS pl = {0};

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline","Entry g_pref_iface_type %d ",g_pref_iface_type));


    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline",
        "Entry isbridge_iface_in_transition %d ",isbridge_iface_in_transition));
    switch(g_pref_iface_type)
    {
        case ETHERNET_DEV:
            /*Get IP once more to revalidate*/
            if(NWS_NOT_OK == NWGetInterfaceInfo((char *)g_pref_iface_name,&iface_info))
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline","Moving to Online FAILED as pref iface IP not available"));
                return NOT_OK;
            }
           break;

        case WIFI_DEV:
            isbridge_iface_in_transition = TRUE;

            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline",
                "isbridge_iface_in_transition %d ",isbridge_iface_in_transition));
            HMC_NWMGR_handle_wifi_online_transition();

            break;

        default:
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline",
                "Moving to Online FAILED as Preference Type does not match"));
            return NOT_OK;
            break;
    }

    /*Add this preferred interface to Bridge*/
    ret_stat = HMC_NWMGR_AddIface(NETWORK_BRIDGE_NAME, g_pref_iface_name);
    if(OK == ret_stat)
    {
        /*Make bridge up / send DHCP req to get IP for Bridge*/
        ret_stat = xnet_if_set_flags(NETWORK_BRIDGE_NAME, XNET_INTERFACE_FLAG_UP);
    }

    /*Inform app if successful*/
    if(OK == ret_stat)
    {
        pl.event = HMC_NWMGR_EV_STATE_CHANGE_SUCCESS;
        pl.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_ONLINE;
        HMC_NWMGR_SendMsgToApp(&pl);
        Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_START,NETWORK_BRIDGE_NAME);
        OSWEnableNetworkDeviceMonitoring(NETWORK_BRIDGE_NAME);
    }
    else
    {
        pl.event = HMC_NWMGR_EV_STATE_CHANGE_FAILED;
        pl.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_UNDEFINED;
        HMC_NWMGR_SendMsgToApp(&pl);
    }
    memcpy(&g_state_change_status,&pl,sizeof(HMC_NWMGR_NOTIFY_APP_PARAMS));

    if(WIFI_DEV == g_pref_iface_type)
    {
        isbridge_iface_in_transition = FALSE;
    }

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline",
        "Exit isbridge_iface_in_transition %d ",isbridge_iface_in_transition));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOnline","Exit status 0x%X",ret_stat));
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_StateTransUndefToOffline
 *  Description   : This function process the state during bootup.(Undefine to offline)
 *  Parameters    :
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
static STATUS HMC_NWMGR_StateTransUndefToOffline(void)
{

    NETWORK_PARAMETERS net_param;
    STATUS status = NOT_OK;
    HMC_NWMGR_NOTIFY_APP_PARAMS pl = {{0}};

    if(OK == CLIENT_GetDefaultMGWStaticIPNWParams(&net_param))
    {
        /* Assign static IP to Bridge */
        status = HMC_NWMGR_ConfigStaticIP(NETWORK_BRIDGE_NAME, net_param);
    }

    if(f_privsvchndl == NULL)
    {
        f_privsvchndl = dbus_create_privsvc_interface(PRIV_SVC_DBUS_PATH, PRIV_SVC_DBUS_NAME);
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOffline","created privillaged service dbus interface f_privsvchndl = 0x%X", f_privsvchndl));
    }

    if(f_privsvchndl != NULL)
    {
        dbus_send_privsvc_action(f_privsvchndl, DHCP_SERVER_START_COMMAND);
    }

    if(OK == status)
    {
        OSWEnableNetworkDeviceMonitoring(NETWORK_BRIDGE_NAME);
        pl.event = HMC_NWMGR_EV_STATE_CHANGE_SUCCESS;
        pl.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_OFFLINE;
        HMC_NWMGR_SendMsgToApp(&pl);
    }
    else
    {
        pl.event = HMC_NWMGR_EV_STATE_CHANGE_FAILED;
        pl.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_UNDEFINED;
        HMC_NWMGR_SendMsgToApp(&pl);
    }

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransUndefToOffline","EXIT status = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_StateTransOnlineToOffline
 *  Description   : This function process the state transition to Offline mode if
 *                  there is no valid IP connection(Online to offline).
 *  Parameters    :
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
static STATUS HMC_NWMGR_StateTransOnlineToOffline(void)
{
    UBYTE ret_stat = NOT_OK;
    UBYTE pref_iface[MAX_IFACE_NAME_LENGTH]="";

    strcpy((char *)pref_iface, (char *)g_pref_iface_name);

    ret_stat = HMC_NWMGR_RemoveIface(NETWORK_BRIDGE_NAME,pref_iface);
    Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_STOP,NETWORK_BRIDGE_NAME);

    if(OK != xnet_if_set_flags((char *)NETWORK_BRIDGE_NAME,XNET_INTERFACE_FLAG_UP))
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOnlineToOffline","The pref interface is NOT UP"));
    }

    if(OK == ret_stat)
    {
        /*
         * If the device type is WIFI, Remove the interface from br0 and
         * Add the wifi interface back to br1. This is required for the driver to monitor wifi
         * carrier status and it has to be part of any one of the bridges.(br0 or br1)
         */
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOnlineToOffline",
            "Remove Interface Completed from br0"));
        if(g_pref_iface_type == WIFI_DEV)
        {
            ret_stat = HMC_NWMGR_AddIface((UBYTE *)NETWORK_STATION_BRIDGE_NAME, g_pref_iface_name);
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HMC_NWMGR_StateTransOnlineToOffline",
                "Adding to NETWORK_STATION_BRIDGE_NAME %s ",g_pref_iface_name));
        }
        ret_stat = Enable_DHCP_Server(TRUE);
    }

    if(OK == ret_stat)
    {
        g_state_change_status.event = HMC_NWMGR_EV_STATE_CHANGE_SUCCESS;
        g_state_change_status.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_OFFLINE;
    }
    else
    {
        g_state_change_status.event = HMC_NWMGR_EV_STATE_CHANGE_FAILED;
        g_state_change_status.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_ONLINE;
    }

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_StateTransOfflineToOnline
 *  Description   : This function process the state transition to online mode if
 *                  there is a valid IP connection.(Online to offline).
 *  Parameters    :
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
static STATUS HMC_NWMGR_StateTransOfflineToOnline(void)
{
    UBYTE ret_stat = NOT_OK;
    NW_IFACE_INFO iface_info;
    NW_STATUS iface_ip_stat = NWS_NOT_OK;

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
        "HMC_NWMGR_StateTransOfflineToOnline","Entry g_pref_iface_type %d ",g_pref_iface_type));



    switch(g_pref_iface_type)
    {
        case ETHERNET_DEV:
            /*Get IP once more to revalidate*/
            if(NWS_NOT_OK == NWGetInterfaceInfo((char *)g_pref_iface_name,&iface_info))
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOfflineToOnline",
                    "Moving to Online FAILED as pref iface IP not available"));
                return NOT_OK;
            }
           break;

        case WIFI_DEV:
            isbridge_iface_in_transition = TRUE;

            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOfflineToOnline",
                "Entry isbridge_iface_in_transition %d ",isbridge_iface_in_transition));
            HMC_NWMGR_handle_wifi_online_transition();

            break;

        default:
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOfflineToOnline",
                "Moving to Online FAILED as Preference Type does not match"));
            return NOT_OK;
            break;
    }

    if(OK == Enable_DHCP_Server(FALSE))
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
            "HMC_NWMGR_StateTransOfflineToOnline - HMC_NWMGR_AddIface",
            "Adding the Interface  to the Bridge"));
        /*Add this preferred interface to Bridge*/
        ret_stat = HMC_NWMGR_AddIface(NETWORK_BRIDGE_NAME, g_pref_iface_name);
        if(OK == ret_stat)
        {
            /*Make bridge up / send DHCP req to get IP for Bridge*/
            ret_stat = xnet_if_set_flags(NETWORK_BRIDGE_NAME, XNET_INTERFACE_FLAG_UP);
        }
    }

    if(OK == ret_stat)
    {
        g_state_change_status.event = HMC_NWMGR_EV_STATE_CHANGE_SUCCESS;
        g_state_change_status.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_ONLINE;
        Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_START,NETWORK_BRIDGE_NAME);
    }
    else
    {
        g_state_change_status.event = HMC_NWMGR_EV_STATE_CHANGE_FAILED;
        g_state_change_status.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_OFFLINE;
    }
    if(WIFI_DEV == g_pref_iface_type)
    {
        isbridge_iface_in_transition = FALSE;
    }

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOfflineToOnline",
        "Exit isbridge_iface_in_transition %d ",isbridge_iface_in_transition));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_StateTransOfflineToOnline","Exit status 0x%X",ret_stat));
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : Enable_DHCP_Server
 *  Description   : This function starts/stop DHCP server on bridge interface
 *  Parameters    :
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
static STATUS Enable_DHCP_Server(BOOLEAN start)
{
    UBYTE status = NOT_OK;
    NETWORK_PARAMETERS net_param;

    status = CLIENT_GetDefaultMGWStaticIPNWParams(&net_param);

    if(status == OK)
    {
        /*Make bridge up / send DHCP req to get IP for Bridge*/
        status = xnet_if_set_flags((char *)NETWORK_BRIDGE_NAME,XNET_INTERFACE_FLAG_UP);
    }
    else
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_DHCP_Server","Moving to offline FAILED as static IP details not available"));
    }
    if(start)
    {
        /* Assign static IP to Bridge */
        status = HMC_NWMGR_ConfigStaticIP(NETWORK_BRIDGE_NAME, net_param);
    }


    if(f_privsvchndl == NULL)
    {
        f_privsvchndl = dbus_create_privsvc_interface(PRIV_SVC_DBUS_PATH, PRIV_SVC_DBUS_NAME);

        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_DHCP_Server","created privillaged service dbus interface f_privsvchndl = 0x%X", f_privsvchndl));
    }
    if(f_privsvchndl != NULL)
    {
        if(start)
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_DHCP_Server","Starting DHCP server"));
            dbus_send_privsvc_action(f_privsvchndl, DHCP_SERVER_START_COMMAND);
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_DHCP_Server","Stoping DHCP server"));
            dbus_send_privsvc_action(f_privsvchndl, DHCP_SERVER_STOP_COMMAND);
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Enable_DHCP_PrefInterface
 *  Description   : This function starts/restarts/stop DHCP client on network interface
 *  Parameters    : req_type - start/stop/restart
 *                  interface -  interface name
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/

STATUS Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_TYPE req_type,UBYTE* interface)
{
    UBYTE wifi_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    UBYTE pref_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    NW_DEV_TYPE dev_type;
    UBYTE brstatus = FALSE;
    NETWORK_PARAMETERS static_ip_params = {"0.0.0.0", "255.240.0.0", "0.0.0.0", "0.0.0.0", "8.8.8.8", 0};

    if(f_privsvchndl == NULL)
    {
        f_privsvchndl = dbus_create_privsvc_interface(PRIV_SVC_DBUS_PATH, PRIV_SVC_DBUS_NAME);
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","created privillaged service dbus interface f_privsvchndl = 0x%X", f_privsvchndl));
    }
    if(f_privsvchndl != NULL)
    {
        if(strcmp((char *)interface,(const char *)DEFAULT_ETHERNET_INTERFACE) == 0)
        {
            if(HMC_NWMGR_DHCP_REQ_START == req_type)
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Starting DHCP client service for Ethernet Interface"));
                dbus_send_privsvc_action(f_privsvchndl, ETHERNET_DHCP_CLIENT_START_COMMAND);
            }
            else if(HMC_NWMGR_DHCP_REQ_STOP == req_type)
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Stoping DHCP client service for Ethernet Interface"));
                dbus_send_privsvc_action(f_privsvchndl, ETHERNET_DHCP_CLIENT_STOP_COMMAND);
                HMC_NWMGR_ConfigStaticIP(interface,static_ip_params);
            }
            else
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Restarting DHCP client service for Ethernet Interface"));
                dbus_send_privsvc_action(f_privsvchndl, ETHERNET_DHCP_CLIENT_RESTART_COMMAND);
            }
        }
        else if(strcmp((char *)interface,(const char *)NETWORK_BRIDGE_NAME) == 0)
        {
            if(HMC_NWMGR_DHCP_REQ_START == req_type)
             {
                 HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Starting DHCP client service for Bridge Br0"));
                 dbus_send_privsvc_action(f_privsvchndl, BRIDGE_DHCP_CLIENT_START_COMMAND);
             }
             else if(HMC_NWMGR_DHCP_REQ_STOP == req_type)
             {
                 HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Stoping DHCP client service for Bridge Br0"));
                 dbus_send_privsvc_action(f_privsvchndl, BRIDGE_DHCP_CLIENT_STOP_COMMAND);
             }
             else
            {
                 HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Restart DHCP client service for Bridge Br0"));
                 dbus_send_privsvc_action(f_privsvchndl, BRIDGE_DHCP_CLIENT_RESTART_COMMAND);
            }
         }
        else
        {
            if (OK == WifiGetActiveWiFiDeviceName(wifi_iface_name))
            {
                if(strcmp((char *)interface,(char *)wifi_iface_name) == 0)
                {
                     HMC_NWMGR_GetPrefIface(&pref_iface_name[0],&dev_type);
                     HMC_NWMGR_IsInterfacePartofBridge((UBYTE *)NETWORK_STATION_BRIDGE_NAME,
                                        pref_iface_name,&brstatus);
                    if(HMC_NWMGR_DHCP_REQ_START == req_type)
                    {
                        if((WIFI_DEV == dev_type) && (brstatus == FALSE))
                        {
                            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Starting DHCP client service for WIFI Interface on Br0"));
                            dbus_send_privsvc_action(f_privsvchndl, BRIDGE_DHCP_CLIENT_START_COMMAND);
                        }
                        else
                        {
                            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Starting DHCP client service for WIFI Interface on Br1"));
                            dbus_send_privsvc_action(f_privsvchndl, WIFI_DHCP_CLIENT_START_COMMAND);
                        }
                    }
                    else if(HMC_NWMGR_DHCP_REQ_STOP == req_type)
                    {
                        if((WIFI_DEV == dev_type) && (brstatus == FALSE))
                        {
                            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Stoping DHCP client service WIFI Interface on Br0"));
                            dbus_send_privsvc_action(f_privsvchndl, BRIDGE_DHCP_CLIENT_STOP_COMMAND);
                        }
                        else
                        {
                            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Stoping DHCP client service WIFI Interface on Br1"));
                            dbus_send_privsvc_action(f_privsvchndl, WIFI_DHCP_CLIENT_STOP_COMMAND);
                            HMC_NWMGR_ConfigStaticIP((UBYTE *)NETWORK_STATION_BRIDGE_NAME,static_ip_params);
                        }
                    }
                    else
                    {
                        if((WIFI_DEV == dev_type) && (brstatus == FALSE))
                        {
                            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Restart DHCP client service WIFI Interface on Br0"));
                            dbus_send_privsvc_action(f_privsvchndl, BRIDGE_DHCP_CLIENT_RESTART_COMMAND);
                        }
                        else
                        {
                            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"INTERFACE Enable_DHCP_PrefInterface","Restart DHCP client service WIFI Interface on Br1"));
                            dbus_send_privsvc_action(f_privsvchndl, WIFI_DHCP_CLIENT_RESTART_COMMAND);
                        }
                    }
                }
            }
        }
    }
}

static STATUS HMC_NWMGR_handle_wifi_online_transition(void)
{
    NW_IFACE_INFO iface_info;

    if(NWS_NOT_OK == NWGetInterfaceInfo((char *)NETWORK_STATION_BRIDGE_NAME,&iface_info))
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
            "HMC_NWMGR_handle_wifi_online_transition","Moving to Online FAILED as pref iface BRIDGE STATION IP not available"));
        return NOT_OK;
    }
    else
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_handle_wifi_online_transition - HMC_NWMGR_RemoveIface",
            "Removing the Interface  from the station Bridge"));
        if (OK != HMC_NWMGR_RemoveIface((UBYTE *)NETWORK_STATION_BRIDGE_NAME, g_pref_iface_name))
        { /* remove eth3/eth2 from br1 */
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_handle_wifi_online_transition",
                                "HMC_NWMGR_RemoveIface Failed to remove %s from %s",
                                g_pref_iface_name,
                                NETWORK_STATION_BRIDGE_NAME));
            return NOT_OK;
        }
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
            "HMC_NWMGR_handle_wifi_online_transition","hmc_nwmgr_wifi_sync_sem BEFORE sem pend"));

    }

    return OK;
}

BOOLEAN HMC_NWMGR_WiFi_Transition_in_progress(void)
{
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WiFi_Transition_in_progress",
                "isbridge_iface_in_transition %d",isbridge_iface_in_transition));

    return isbridge_iface_in_transition;
}
#ifdef FEATURE_TFTP_SERVER_SUPPORT_ENABLE
STATUS Enable_TFTP_Server(uint8_t *ip_address)
{
    UBYTE status = NOT_OK;
    char command[TFTP_COMMAND_LENGTH];
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_TFTP_Server","Start TFTP server with IP address [%s]",ip_address));
    if(f_privsvchndl == NULL)
    {
        f_privsvchndl = dbus_create_privsvc_interface(PRIV_SVC_DBUS_PATH, PRIV_SVC_DBUS_NAME);
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_TFTP_Server","created privillaged service dbus interface f_privsvchndl = 0x%X", f_privsvchndl));
    }
     if(f_privsvchndl != NULL && ip_address!=NULL )
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_TFTP_Server","Starting TFTP server"));
        sprintf(command,"%s%s%s", TFTP_SERVER_START_COMMAND, ip_address,".service");
        dbus_send_privsvc_action(f_privsvchndl, command);
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Enable_TFTP_Server","Command executed:: [%s]",command));
        memcpy_s((void *)previous_ip_address,IPV4_ADDRESS_STRING_LENGTH,
            (void *)ip_address,IPV4_ADDRESS_STRING_LENGTH);
        status=OK;
    }
    return status;
}

STATUS Disable_TFTP_Server(char *ip_address)
{
    UBYTE status = NOT_OK;
    char command[TFTP_COMMAND_LENGTH];

    if(f_privsvchndl == NULL)
    {
        f_privsvchndl = dbus_create_privsvc_interface(PRIV_SVC_DBUS_PATH, PRIV_SVC_DBUS_NAME);
    }

    if(f_privsvchndl != NULL && ip_address!=NULL )
    {
        snprintf(command,TFTP_COMMAND_LENGTH,"%s%s%s",TFTP_SERVER_STOP_COMMAND, ip_address,".service");
        dbus_send_privsvc_action(f_privsvchndl, command);
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Disable_TFTP_Server","Command executed :: [%s]",command));
        status=OK;
    }

    return status;
}
#endif

