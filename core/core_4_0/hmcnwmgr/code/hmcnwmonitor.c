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
*  File Name        : api_hmc_nwmgr.c
*  Author           :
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

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apievent.h"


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

/* Intramodule includes */
#include "trsystem.h"
#ifndef STBS /*CQ1279810*/
#include "trsocket.h"
#endif

#define MAX_NUM_RETIRES_FOR_IP  30
#define TIME_DLY_FOR_IP_RECHECK 100

extern UBYTE g_bootup_wifi_iface_name[MAX_IFACE_NAME_LENGTH];
extern HMC_NWMGR_STATE g_curr_hmc_nwmgr_state;
extern BOOLEAN isbridge_iface_in_transition;
extern uint8_t  previous_ip_address[IPV4_ADDRESS_STRING_LENGTH];

IP_PL_NW_DEV_CARRIER_STATUS g_if_stat = {{0}};
UBYTE g_pref_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
NW_DEV_TYPE g_pref_iface_type = INVALID_DEV;

#define BYTE_0_MASK 0x000000FF
#define BYTE_1_MASK 0x0000FF00
#define BYTE_2_MASK 0x00FF0000
#define BYTE_3_MASK 0xFF000000

static void HMC_NWMGR_IpCallback(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);

static void HandlePrefIfaceStatus(HMC_NWMGR_IFACE_OPERATIONAL_STATUS status);

static NW_STATUS HMC_NWMGR_HandleDHCPRetry(void);


HMC_NWMGR_NETWORK_INTERFACE_STATUS f_nw_interface_status[HMC_NWMGR_MAX_NUMBER_OF_NW_INTERFACES_TO_MONITOR] = {0};

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_initializeNwInterfaces
 *  Description   : This function reads all the interfaces from client config
 *                  and initializes them..
 *
 *  Parameters    :none
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS HMC_NWMGR_initializeNwInterfaces(void)
{
    STATUS ret_stat = NOT_OK;
    HMC_NWMGR_NETWORK_INTERFACE_STATUS* iface_config_ptr = NULL;
    USHORT number_of_interfaces = 0;
    USHORT loop_cnt = 0;

    ret_stat = CLIENT_GetDefaultNwIfaceStatusList((void **)&iface_config_ptr,&number_of_interfaces);

    HMC_NWMGR_Lock();
    if ((OK == ret_stat) && (NULL != iface_config_ptr))
    {
        for(loop_cnt = 0;(loop_cnt < HMC_NWMGR_MAX_NUMBER_OF_NW_INTERFACES_TO_MONITOR)&&(loop_cnt < number_of_interfaces);loop_cnt++)
        {
            memcpy(&f_nw_interface_status[loop_cnt],(iface_config_ptr + loop_cnt),sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS));
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_initializeNwInterfaces","name [%d] = %s devtype = %d ",loop_cnt,f_nw_interface_status[loop_cnt].iface_name,f_nw_interface_status[loop_cnt].dev_type));
        }
        ret_stat = OK;
    }
    HMC_NWMGR_Unlock();

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_SetPrefInterface
 *  Description   : This function sets the preferred interface.
 *
 *  Parameters    :[IN]NW_DEV_TYPE- device type
 *  Changes       :
 *  Returns       :na
 *
 ******************************************************************************/

void HMC_NWMGR_SetPrefInterface(NW_DEV_TYPE* dev_type)
{
    USHORT i = 0;
    UBYTE wifi_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    STATUS status = ERROR;
    UBYTE wifi_ap_prefval=0;
    STORAGE_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};
    HMC_NWMGR_NOTIFY_APP_PARAMS  pl ={0};

    HMC_NWMGR_Lock();

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                            "Entry - current preferred iface = %s dev_type %d",
                            g_pref_iface_name,*dev_type));


    if (*dev_type == WIFI_DEV)
    {
        if (OK != WifiGetActiveWiFiDeviceName(wifi_iface_name))
        {
            /*
             * If the bootup is wifi and if the device name is not yet available due to device attach being delayed.
             * use the value which is stored in HMC as a part of initialization after reading from the NVRAM.
             */
            wifi_iface_name[0] = 0;
            strcpy(wifi_iface_name,g_bootup_wifi_iface_name);
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                                "wifi_iface_name value is = %s",
                                wifi_iface_name));
        }
    }

    for (i = 0; i < HMC_NWMGR_MAX_NUMBER_OF_NW_INTERFACES_TO_MONITOR; i++)
    {
        if (*dev_type == f_nw_interface_status[i].dev_type)
        {
            if ((*dev_type != WIFI_DEV)
                || ((wifi_iface_name[0] != 0)
                    &&(strcmp(wifi_iface_name, f_nw_interface_status[i].iface_name) == 0)))
            {
                break;
            }
        }
    }

    if (i < HMC_NWMGR_MAX_NUMBER_OF_NW_INTERFACES_TO_MONITOR)
    {
        if (HMC_NWMGR_STATE_ONLINE == HMC_NWMGR_GetCurrentState())
        {
            /* remove from br0 */
            if (OK != HMC_NWMGR_RemoveIface(NETWORK_BRIDGE_NAME, g_pref_iface_name))
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                                    "HMC_NWMGR_RemoveIface Failed to remove %s from %s",
                                    g_pref_iface_name,
                                    NETWORK_BRIDGE_NAME));
            }

            if (ETHERNET_DEV == *dev_type)
            {
                /* add curr interface br1 */
                if (OK != HMC_NWMGR_AddIface(NETWORK_STATION_BRIDGE_NAME, g_pref_iface_name)) { /* add eth2/eth3 to br1 */
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                                        "HMC_NWMGR_AddIface Failed to add %s to %s",
                                        g_pref_iface_name,
                                        NETWORK_STATION_BRIDGE_NAME));
                }
            }
            else
            {
                /* remove new from br1 */
                if (OK != HMC_NWMGR_RemoveIface(NETWORK_STATION_BRIDGE_NAME, f_nw_interface_status[i].iface_name)) { /* remove eth3/eth2 from br1 */
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                                        "HMC_NWMGR_RemoveIface Failed to remove %s from %s",
                                        f_nw_interface_status[i].iface_name,
                                        NETWORK_STATION_BRIDGE_NAME));
                }
            }

            /* add new intf to br0 */
            if (OK != HMC_NWMGR_AddIface(NETWORK_BRIDGE_NAME, f_nw_interface_status[i].iface_name)) {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                                        "HMC_NWMGR_AddIface Failed to add %s to %s",
                                        f_nw_interface_status[i].iface_name,
                                        NETWORK_BRIDGE_NAME));
            }
            /*
             * Refresh the IP Address if Online to Online Transition by stopping and starting udhcpc
             */
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_SetPrefInterface",
                                    "Refresh the IP Address if Online to Online Transition only and not undef state by udhcpc service on br0"));
            OSQEasyPost(NETWORK_BRIDGE_NAME,
                                sizeof(UBYTE)* MAX_IFACE_NAME_LENGTH,
                                HMC_NWMGR_EV_QUEUE,
                                OSGetTaskID(),
                                HMC_NWMGR_TASK,
                                HMC_NWMGR_MSG_RESTART_DHCP_REQ);
        }

        strcpy(g_pref_iface_name, f_nw_interface_status[i].iface_name);
                 g_pref_iface_type = f_nw_interface_status[i].dev_type;
    }
    pl.event = HMC_NWMGR_EV_PREF_INTERFACE_STATUS;
    pl.hmc_nwmgr_data.iface_status = status;
    HMC_NWMGR_SendMsgToApp(&pl);

    HMC_NWMGR_Unlock();
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_StartNWMonitoring
 *  Description   : This function start monitoring the bridge and input ethernet interface
                    and Bridge IP.
 *
 *  Parameters    :none
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS HMC_NWMGR_StartNWMonitoring (void)
{
    ULONG cb_handle;
    STATUS ret_status = NOT_OK;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_StartNWMonitoring","Entry"));

    /*Register a Callback with netutils to monitor bridge ip*/
    NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, (NU_IP_STATUS_CB)HMC_NWMGR_IpCallback, &cb_handle);


    ret_status = HMC_NWMGR_GetNwInterface(ETHERNET_DEV,iface_name);
    if(ret_status == OK)
    {
        OSWEnableNetworkDeviceMonitoring((char *)iface_name);
    }
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_StartNWMonitoring","Monitoring of devices failed = %d",ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_HandleCarrierStatus
 *  Description   : This function maintains the carrier and IP status of interfaces
 *                  defined in f_nw_interface_status.
 *  Parameters    :[IN]payload: Carrier status
 *  Changes       :
 *  Returns       :na
 *
 ******************************************************************************/
void HMC_NWMGR_HandleCarrierStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload)
{
    USHORT loop_cnt = 0;
    NW_STATUS ip_status = NWS_NOT_OK;
    USHORT num_of_retries = 1;

    HMC_NWMGR_Lock();

    g_if_stat.carrier_status = payload->carrier_status;
    strcpy(g_if_stat.iface_name,(char *)payload->iface_name);
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleCarrierStatus","Entry at %ld iface name %s ",OSTimeGetInMilliSecs(),g_if_stat.iface_name));

    /* Update global variables for network interface carrier status */
    for(loop_cnt = 0; loop_cnt < (sizeof(f_nw_interface_status)/sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS)); loop_cnt++)
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleCarrierStatus","iface name %s ",f_nw_interface_status[loop_cnt].iface_name));
        if(strcmp((char *)f_nw_interface_status[loop_cnt].iface_name, (char *)payload->iface_name) == 0)
        {
            f_nw_interface_status[loop_cnt].carrier_status = (HMC_NW_DEVICE_CARRIER_STATUS)payload->carrier_status;
            if(payload->carrier_status == NW_DEV_CARRIER_DETECTED)
            {
                Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_START,payload->iface_name);

                do{
                    
                    ip_status = HMC_NWMGR_HandleDHCPRetry();
                    num_of_retries++;
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleCarrierStatus","After HMC_NWMGR_HandleDHCPRetry num_of_retries = %d ip_status = %d",num_of_retries,ip_status));
                    if(ip_status == NWS_OK)
                    {
                        break;
                    }
                    else
                    {
                        OSTimeDly(TIME_DLY_FOR_IP_RECHECK);
                    }
                    
                }while(num_of_retries < MAX_NUM_RETIRES_FOR_IP);
                
                if(NWS_NOT_OK == ip_status)
                {
                    f_nw_interface_status[loop_cnt].iface_op_status = HMC_NW_MGR_IFACE_OFF;
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleCarrierStatus","HMC_NW_MGR_IFACE_OFF"));
                }
                else
                {
                    f_nw_interface_status[loop_cnt].iface_op_status = HMC_NW_MGR_IFACE_ON;
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleCarrierStatus","HMC_NW_MGR_IFACE_ON"));
                }
            }
            else
            {
                Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_STOP,payload->iface_name);
                f_nw_interface_status[loop_cnt].iface_op_status = HMC_NW_MGR_IFACE_OFF;
            }
            break;
        }
    }

    if(strcmp((char *)payload->iface_name,(char *)g_pref_iface_name) == 0)
    {
        /*Check and if required inform App*/
        HandlePrefIfaceStatus(f_nw_interface_status[loop_cnt].iface_op_status);
    }
    HMC_NWMGR_Unlock();
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleCarrierStatus","iface_name[%s] carrier_status [%d] :: op stat %d :: loop_cnt %d",payload->iface_name, payload->carrier_status,f_nw_interface_status[loop_cnt].iface_op_status,loop_cnt));
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_HandleDHCPRetry
 *  Description   : This is a timer callback function which checks the IP on the
 *                  interface and waits for IP acquisition till timeout.
 *  Parameters    :
 *  Returns       :na
 *
 ******************************************************************************/
static NW_STATUS HMC_NWMGR_HandleDHCPRetry(void)
{
    USHORT loop_cnt = 0;
    NW_IFACE_INFO iface_info;
    NW_STATUS ip_status = NWS_NOT_OK;

    for(loop_cnt = 0; loop_cnt < (sizeof(f_nw_interface_status)/sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS)); loop_cnt++)
    {
        if(strcmp((char *)f_nw_interface_status[loop_cnt].iface_name, (char *)g_if_stat.iface_name) == 0)
        {

            if(FALSE == f_nw_interface_status[loop_cnt].iface_part_of_bridge)
            {
                ip_status = NWGetInterfaceInfo((char *)g_if_stat.iface_name,&iface_info);
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleDHCPRetry","Not part of bridge ip_status 0x%X at time %ld",ip_status,OSTimeGetInMilliSecs()));
            }
            else
            {
                /*
                ** We will get carrier status for only WiFi managed mode device.
                ** considering that once pref interface is set the interface should be added to NETWORK_BRIDGE_NAME
                */
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleDHCPRetry",
                    "f_nw_interface_status[%d].dev_type [%d]  g_curr_hmc_nwmgr_state [%d]",loop_cnt,
                    f_nw_interface_status[loop_cnt].dev_type,g_curr_hmc_nwmgr_state));

                if((WIFI_DEV == f_nw_interface_status[loop_cnt].dev_type) &&
                        ((g_curr_hmc_nwmgr_state == HMC_NWMGR_STATE_UNDEFINED || g_curr_hmc_nwmgr_state == HMC_NWMGR_STATE_OFFLINE) || (g_pref_iface_type != WIFI_DEV )))
                {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleDHCPRetry",
                        "NWGetInterfaceInfo on NETWORK_STATION_BRIDGE_NAME br1"));
                    ip_status = NWGetInterfaceInfo(NETWORK_STATION_BRIDGE_NAME,&iface_info);
                }
                else
                {
                    ip_status = NWGetInterfaceInfo(NETWORK_BRIDGE_NAME,&iface_info);
                }
            }
            break;
        }
    }

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_HandleDHCPRetry","iface ip_status %d ",ip_status));
    return ip_status;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_GetPrefIface
 *  Description   : This function gives the preferred interface.
 *
 *  Parameters    :[OUT]:preferred network interface name
 *  Changes       :
 *  Returns       :na
 *
 ******************************************************************************/
void HMC_NWMGR_GetPrefIface(UBYTE *pref_iface, NW_DEV_TYPE *dev_type_nw)
{
    USHORT loop_cnt = 0;

    /*
     * The preferred interface fetched from the global structure.
     */
    if((pref_iface != NULL) && (g_pref_iface_name[0] !='\0'))
    {
        memcpy((char *)pref_iface, (char *)g_pref_iface_name, MAX_IFACE_NAME_LENGTH);

        /*
         * The preferred interface's device type is loped in the Global structure
         * The matched device type is fetched and returned.
         */
        for(loop_cnt = 0; loop_cnt < (sizeof(f_nw_interface_status)/sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS)); loop_cnt++)
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetPrefIface",
                            "Pref Interface %s Loop Interface %s",
                            pref_iface, f_nw_interface_status[loop_cnt].iface_name));
            if (strcmp((char *)pref_iface, (char *)f_nw_interface_status[loop_cnt].iface_name) == 0)
            {
                *dev_type_nw = f_nw_interface_status[loop_cnt].dev_type;
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetPrefIface",
                                "Pref Interface %s Device Type %d",
                                pref_iface, *dev_type_nw));
                break;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_GetIfaceCarrierStatus
 *  Description   : This function get the input interface status.
 *
 *  Parameters    :IN - (HMC_NWMGR_NETWORK_INTERFACE_STATUS)iface_name
 *                 OUT -(HMC_NWMGR_NETWORK_INTERFACE_STATUS) device type and
                        interface operational status and carrier status
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/

STATUS HMC_NWMGR_GetIfaceCarrierStatus(HMC_NWMGR_NETWORK_INTERFACE_STATUS *iface)
{
    USHORT loop_cnt = 0;
    USHORT ret_stat = NOT_OK;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    NW_IFACE_INFO iface_info;
    NW_STATUS ip_status = NWS_NOT_OK;

    for(loop_cnt = 0; loop_cnt < (sizeof(f_nw_interface_status)/sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS)); loop_cnt++)
    {
        if(f_nw_interface_status[loop_cnt].dev_type == iface->dev_type)
        {
            if(FALSE == f_nw_interface_status[loop_cnt].iface_part_of_bridge)
            {
                ip_status = NWGetInterfaceInfo((char *)f_nw_interface_status[loop_cnt].iface_name,&iface_info);
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetIfaceCarrierStatus","Not part of bridge ip_status 0x%X at time %ld",ip_status,OSTimeGetInMilliSecs()));
            }
            else
            {
                /*
                ** We will get carrier status for only WiFi managed mode device.
                ** considering that once pref interface is set the interface should be added to NETWORK_BRIDGE_NAME
                */
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetIfaceCarrierStatus",
                "f_nw_interface_status[%d].dev_type [%d]  g_curr_hmc_nwmgr_state [%d]",loop_cnt,
                f_nw_interface_status[loop_cnt].dev_type,g_curr_hmc_nwmgr_state));

                if((WIFI_DEV == f_nw_interface_status[loop_cnt].dev_type) &&
                        ((g_curr_hmc_nwmgr_state == HMC_NWMGR_STATE_UNDEFINED || g_curr_hmc_nwmgr_state == HMC_NWMGR_STATE_OFFLINE) || (g_pref_iface_type != WIFI_DEV )))
                {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetIfaceCarrierStatus",
                                  "NWGetInterfaceInfo on NETWORK_STATION_BRIDGE_NAME br1"));
                    ip_status = NWGetInterfaceInfo(NETWORK_STATION_BRIDGE_NAME,&iface_info);
                }
                else
                {
                    ip_status = NWGetInterfaceInfo(NETWORK_BRIDGE_NAME,&iface_info);
                }
            }
            ret_stat = OK;
            break;
        }
    }

    if(ip_status == NWS_OK)
    {
        iface->iface_op_status = HMC_NW_MGR_IFACE_ON;
    }
    else
    {
        iface->iface_op_status = HMC_NW_MGR_IFACE_OFF;
    }

    iface->carrier_status = f_nw_interface_status[loop_cnt].carrier_status;

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetIfaceCarrierStatus",
                 "Exit iface->iface_op_status 0x%X iface->carrier_status 0x%X",iface->iface_op_status, iface->carrier_status));
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_GetNwInterface
 *  Description   : This function get the interface name from the device type.
 *
 *  Parameters    :IN - (NW_DEV_TYPE)Network device type
 *                 OUT -(iface_name) interface name
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/

STATUS HMC_NWMGR_GetNwInterface(NW_DEV_TYPE dev_type,UBYTE *iface_name)
{
    USHORT loop_cnt = 0;
    USHORT ret_stat = NOT_OK;

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetNwInterface", "Entry"));

    if(iface_name!= NULL)
    {
        for(loop_cnt = 0; loop_cnt < (sizeof(f_nw_interface_status)/sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS)); loop_cnt++)
        {
            if(f_nw_interface_status[loop_cnt].dev_type == dev_type)
            {
                if (dev_type == WIFI_DEV)
                {
                    /* Check whether Wifi Station is connected or not */
                    if (OK != WifiGetActiveWiFiDeviceName(iface_name)) {/* Get active managed wifi device name */
                        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetNwInterface",
                                        "WifiGetActiveWiFiDeviceName Failed"));
                    } else if (strcmp(iface_name, f_nw_interface_status[loop_cnt].iface_name) != 0) { /* Compare and check whether it is same with nwmgr */
                        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetNwInterface",
                                        "%s %s not same",
                                        iface_name, f_nw_interface_status[loop_cnt].iface_name));
                        continue; /* go for another wifi interface - no copy */
                    } else {
                        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetNwInterface",
                                        "This is the Device :D"));
                    }
                }

                memcpy((char *)iface_name, (char *)f_nw_interface_status[loop_cnt].iface_name, MAX_IFACE_NAME_LENGTH);
                ret_stat = OK;
                break;
            }
        }
    }

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_GetNwInterface", "Exit"));
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_HandleBridgeModification
 *  Description   : This function updates the interface status on addition/removal from bridge
 *  Parameters    :IN - (NW_DEV_TYPE)Network device type
 *                 OUT -(iface_name) interface name
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
void HMC_NWMGR_HandleBridgeModification(UBYTE *iface_name,BOOLEAN iface_added_to_bridge)
{
    USHORT loop_cnt = 0;

    if(iface_name!= NULL)
    {
        for(loop_cnt = 0; loop_cnt < (sizeof(f_nw_interface_status)/sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS)); loop_cnt++)
        {
            if(strcmp((char *)f_nw_interface_status[loop_cnt].iface_name,(char *)iface_name) == 0)
            {
                f_nw_interface_status[loop_cnt].iface_part_of_bridge = iface_added_to_bridge;
            }
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_ConfigStaticIP
 *  Description   : This function sets the static IP to network interface using Linux
 *                  .
 *  Parameters    :[IN]iface_name: Interface Name
 *                 [IN]static_ip_params: static IP parameters
 *  Changes       :
 *  Returns       :STATUS OK on success
 *
 ******************************************************************************/
STATUS HMC_NWMGR_ConfigStaticIP(UBYTE *iface_name, NETWORK_PARAMETERS static_ip_params)
{
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    NW_IP_ADDR ip_addr;
    NW_IP_ADDR gw_ip_addr;
    NW_IP_ADDR dns_ip_addr[2] = {0};
    UBYTE nw_dev_type;
    UBYTE interface_name[MAX_IFACE_NAME_LENGTH];

    strcpy(interface_name, iface_name);

    HMC_NWMGR_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "HMC_NWMGR_ConfigStaticIP",
                       "START",
                       "Trying to configure IP address without DHCP"));

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, NU_IP_STATUS_UNKNOWN);

    ip_addr.type = AF_INET;
    ip_addr.address.ipv4_addr = inet_addr((char TM_FAR *)static_ip_params.stb_ip_address);

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "HMC_NWMGR_ConfigStaticIP",
                               "calling NWSetIfaceIPAddrs "
                               "ipv4_addr - 0x%X stb_subnet_mask - 0x%X ",
                                ip_addr.address.ipv4_addr, inet_addr((char TM_FAR *)static_ip_params.stb_subnet_mask)));

    status = NWSetIfaceIPAddrs(interface_name, &ip_addr, inet_addr((char TM_FAR *)static_ip_params.stb_subnet_mask));

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "HMC_NWMGR_ConfigStaticIP",
                               "NWSetIfaceIPAddrs called "
                               "interface_name - %s ip_addr - %s subnet_mask - %s status - 0x%x",
                                interface_name, static_ip_params.stb_ip_address, static_ip_params.stb_subnet_mask, status));

    gw_ip_addr.type = AF_INET;
    gw_ip_addr.address.ipv4_addr = (LONG)inet_aton((char TM_FAR *)static_ip_params.stb_gateway_address);

    status = NWSetDefaultGW(interface_name, &gw_ip_addr);

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "HMC_NWMGR_ConfigStaticIP",
                               "NWSetDefaultGW called"
                               "gw_ip_addr - %s status - 0x%x",
                                static_ip_params.stb_gateway_address, status));

    dns_ip_addr[0].type = AF_INET;
    dns_ip_addr[0].address.ipv4_addr = (LONG)inet_aton((char TM_FAR *)static_ip_params.stb_dns_server1);

    dns_ip_addr[1].type = AF_INET;
    dns_ip_addr[1].address.ipv4_addr = (LONG)inet_aton((char TM_FAR *)static_ip_params.stb_dns_server2);

    status = NWSetDNSServers(dns_ip_addr, 2);

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "HMC_NWMGR_ConfigStaticIP",
                               "NWSetDNSServers called"
                               "dns_ip_addr - %s %s status - 0x%x",
                                static_ip_params.stb_dns_server1, static_ip_params.stb_dns_server2, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HandlePrefIfaceStatus
 *  Description   : This function handles any change in preferred interface status.
 *
 *  Parameters    :HMC_NWMGR_IFACE_OPERATIONAL_STATUS -  Interface operational status
 *  Changes       :
 *  Returns       :na
 *
 ******************************************************************************/
static void HandlePrefIfaceStatus(HMC_NWMGR_IFACE_OPERATIONAL_STATUS status)
{
    HMC_NWMGR_NOTIFY_APP_PARAMS  pl ={0};
    HMC_NWMGR_STATE state;

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandlePrefIfaceStatus", "Entry"));
    /*
    ** During bootup the HMC_NWMGR state will be HMC_NWMGR_STATE_UNDEFINED,
    ** App may be initializing at this stage so NWMGR shall move to appropriate
    ** state by itself. In other cases the decision to change state shall be taken by app.
    */

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandlePrefIfaceStatus"," interface op status = 0x%X state 0x%X \n",status,API_HMC_NWMGR_GetState()));
    if(HMC_NWMGR_STATE_UNDEFINED == g_curr_hmc_nwmgr_state)
    {
        if( HMC_NW_MGR_IFACE_ON == status)
        {
            state = HMC_NWMGR_STATE_ONLINE;
        }
        else
        {
            state = HMC_NWMGR_STATE_OFFLINE;
        }
        HMC_NWMGR_HandleStateChange(&state);
    }
    else
    {
        /*Inform app about the pref interface status*/
        pl.event = HMC_NWMGR_EV_PREF_INTERFACE_STATUS;
        pl.hmc_nwmgr_data.iface_status = status;
        HMC_NWMGR_SendMsgToApp(&pl);
    }
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandlePrefIfaceStatus", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_IpCallback
 *  Description   : This is a callback function registered with NU to monitor bridge IP.
 *
 *  Parameters    :[IN]interface_type
                   [IN] new_status :IP status
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void HMC_NWMGR_IpCallback(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
/*TODO: Handle Bridge IP Change*/

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback", "Entry"));
    HMC_NWMGR_NOTIFY_APP_PARAMS pl = {0};

#ifdef FEATURE_TFTP_SERVER_SUPPORT_ENABLE
/* Post Event to APP task */
    STATUS status = NOT_OK;

    /* Send an event to AppEngine to start the tftp service */
    if(new_status == NU_IP_EV_IPADDR_NEW_IP ||new_status == NU_IP_EV_IPADDR_NEW_STATIC_IP)
    {
               status = OSQEasyPost( NULL,
                           0,
                           APP_EV_QUEUE,
                           OSGetTaskID(),
                           APP_TASK,
                           EV_TFTP_SERVICE_START);
            if (status == OK)
           {
               HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback", "TFTP service restart notification is sent to App task"));
           }
           else
           {
               HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback", "TFTP service restart notification to App task FAILED"));
           }
    }
#endif/*FEATURE_TFTP_SERVER_SUPPORT_ENABLE*/
    if(new_status == NU_IP_EV_IPADDR_NEW_IP ||new_status == NU_IP_EV_IPADDR_NEW_STATIC_IP)
    {
        pl.event = HMC_NWMGR_EV_BRIDGE_ACQUIRED_IP;
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback", "posting HMC_NWMGR_EV_BRIDGE_ACQUIRED_IP to Application"));
        HMC_NWMGR_SendMsgToApp(&pl);
    }
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback", "Exit"));
}

#ifdef FEATURE_TFTP_SERVER_SUPPORT_ENABLE

void APIStopTftpService(void)
{
    NW_IFACE_INFO iface_info;
    char iface_str_IpAddress[IPV4_ADDRESS_STRING_LENGTH]={0};
    unsigned char ipbyte0 = 0, ipbyte1 = 0, ipbyte2 = 0, ipbyte3 = 0;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH]  = {0};

    if(OK == GetDefaultIfaceName(iface_name))
    {
        if(OK == NWGetInterfaceInfo((char *)iface_name,&iface_info))
        {
            ipbyte0 = iface_info.ip_addr & BYTE_0_MASK;
            ipbyte1 = (iface_info.ip_addr & BYTE_1_MASK) >> 8;
            ipbyte2 = (iface_info.ip_addr & BYTE_2_MASK) >> 16;
            ipbyte3 = (iface_info.ip_addr & BYTE_3_MASK) >> 24;
            snprintf(iface_str_IpAddress,IPV4_ADDRESS_STRING_LENGTH,"%d.%d.%d.%d",ipbyte0,ipbyte1,ipbyte2,ipbyte3);
            Disable_TFTP_Server(iface_str_IpAddress);
        }
    }
}

void APITriggerTftpService(void)
{
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APITriggerTftpService", "Entry"));

    NW_IFACE_INFO iface_info;
    char iface_str_IpAddress[IPV4_ADDRESS_STRING_LENGTH]={0};
    unsigned char ipbyte0 = 0, ipbyte1 = 0, ipbyte2 = 0, ipbyte3 = 0;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH]  = {0};
    STATUS status = NOT_OK;

        status = GetDefaultIfaceName(iface_name);
        if(status == OK)
        {
            status = NWGetInterfaceInfo((char *)iface_name,&iface_info);
            if(status == OK)
           {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback",
                    "NWGetInterfaceInfo details , iface_info.ip_addr [%x] , iface_name [%s]",iface_info.ip_addr,iface_name));

                ipbyte0 = iface_info.ip_addr & BYTE_0_MASK;
                ipbyte1 = (iface_info.ip_addr & BYTE_1_MASK) >> 8;
                ipbyte2 = (iface_info.ip_addr & BYTE_2_MASK) >> 16;
                ipbyte3 = (iface_info.ip_addr & BYTE_3_MASK) >> 24;
                snprintf(iface_str_IpAddress,IPV4_ADDRESS_STRING_LENGTH,"%d.%d.%d.%d",ipbyte0,ipbyte1,ipbyte2,ipbyte3);
                if((strlen((char *)previous_ip_address)) > 0)
                {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "HMC_NWMGR_IpCallback Disable_TFTP_Server with previous_ip_address [%s]",
                        previous_ip_address));
                    Disable_TFTP_Server((char *)previous_ip_address);
                }
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "HMC_NWMGR_IpCallback Enable_TFTP_Server with iface_str_IpAddress [%s]",
                    iface_str_IpAddress));
                Enable_TFTP_Server(iface_str_IpAddress);
           }
           else
           {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback",
                    "APITriggerTftpService not called, NWGetInterfaceInfo Failed status [%d]",status));
           }
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HMC_NWMGR_IpCallback",
                    "APITriggerTftpService not called GetDefaultIfaceName Failed status [%d]",status));
        }

        HMC_NWMGR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APITriggerTftpService", "Exit"));
}
#endif /*FEATURE_TFTP_SERVER_SUPPORT_ENABLE*/
