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
#define _GNU_SOURCE_
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apievent.h"

#ifdef CDI
#include "netutils.h"
#endif
#include "coredbg.h"
#include "coretask.h"


#include "ipevent.h"
#include "apidev.h"

#include "trwifidev.h"



#include "apihmcnwmgr.h"
#include "hmc_nwmgr.h"
#include "hmcnwmgr_common.h"

#include "xbridge.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#define BRIDGE_INIT_PRIORITY            (139)

#define MAX_BRIDGE_SUPPORT               (2)

extern OS_EVENT *hmc_nwmgr_task_sync_sem;

HMC_NWMGR_NOTIFY_APP_PARAMS g_state_change_status = {0};

static HMC_NWMGR_AppNotificationFun hmc_nwmgr_AppCallback=NULL;
static XNetBridgeInterfaceV0 br_interfaces = {0};
UBYTE g_bootup_wifi_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
static UBYTE * HMC_NWMGR_GetBridgeName(HMC_NWMGR_BRIDGE_TYPE bridge_type);

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_Initialize
 *  Description   : HMC Network Manager module is initialized in HMC_NWMGR_STATE_UNDEFINED state.
 *                  Engine callback is registerd to send any event to App.
 *                  Bridge is created with default persistent interface and
 *                  monitoring of input interface is started.
 *
 *  Parameters    :HMC_NWMGR_AppNotificationFun callback function
 *                       Interface name in case of the bootup wifi.
 *  Returns       :NOT_OK/OK
 *
 ******************************************************************************/
STATUS API_HMC_NWMGR_Initialize (HMC_NWMGR_AppNotificationFun clbkFunc,
                            UBYTE *wifi_interface_name)
{
    STATUS ret_status = NOT_OK;
    ULONG version = 0;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};


    if(clbkFunc != NULL)
    {
        hmc_nwmgr_AppCallback = clbkFunc;
    }

    if(wifi_interface_name != NULL)
    {
        strcpy(g_bootup_wifi_iface_name,wifi_interface_name);
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize","g_bootup_wifi_iface_name [%s]",g_bootup_wifi_iface_name));
    }

    HMC_NWMGR_initializeNwInterfaces();


    /* TODO: Create a Bridge from the interface name defined in config*/
    ret_status = xnet_bridge_initialise(BRIDGE_INIT_PRIORITY);
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize","xnet_bridge_initialise stat[0x%X]",ret_status));

    if (ret_status == OK)
    {
        xnet_bridge_get_interface_versions((uint32_t *)&version);
        /*TODO: Pass this version to below API*/
        xnet_bridge_get_interface(XNET_BRIDGE_INTERFACE_V0,(void *) &br_interfaces);
        /*
         * Bridge 'br0' & 'br1' are already created by driver. Don't create of either of them
         * MOCA & Wifi master are added default to br0 initially
         * Wifi station is added default to br1 initially
         */
#ifdef BRIDGE_CREATED_BY_DRIVER
        if(br_interfaces.creation != NULL)
        {
            ret_status = HMC_NWMGR_GetNwInterface(BRIDGE_DEV,iface_name);
            if(ret_status == OK)
            {
              ret_status =  br_interfaces.creation((char *)iface_name,0);
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize"," create bridge %s ret_status 0x%X ",iface_name,ret_status));
            }
        }
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize","bridge creation stat[0x%X]",ret_status));
#endif
    }

#ifdef BRIDGE_CREATED_BY_DRIVER
    memset(iface_name, 0, MAX_IFACE_NAME_LENGTH);
    if(ret_status == OK)
    {
        ret_status = HMC_NWMGR_GetNwInterface(MOCA_DEV,iface_name);
        if(ret_status == OK)
        {
            ret_status = HMC_NWMGR_AddIface(iface_name);
        }
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize","HMC_NWMGR_AddIface stat[0x%X]",ret_status));
    }
    if(ret_status != OK)
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize","FAILED stat[0x%X]",ret_status));
    }
#endif

    /* Post the task sync semaphore */
    OSSemPost(hmc_nwmgr_task_sync_sem);


    /*Start monnitoring the input interfaces*/
    if(OS_NO_ERR == OSQEasyPost(NULL,
                                0,
                                HMC_NWMGR_EV_QUEUE,
                                OSGetTaskID(),
                                HMC_NWMGR_TASK,
                                HMC_NWMGR_MSG_START_NW_MONITORING))
    {
        ret_status = OK;
    }
    else
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_Initialize","Posting to HMC_TASK FAILED"));
    }
    /*Initialized the state change status variable*/
    g_state_change_status.event = 0;
    g_state_change_status.hmc_nwmgr_data.curr_state = HMC_NWMGR_STATE_UNDEFINED;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_ChangeState
 *  Description   : This function is called by user to change the state of Network Manager
                    state.
 *
 *  Parameters    :HMC_NWMGR_STATE
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS API_HMC_NWMGR_ChangeState(HMC_NWMGR_STATE hmc_mgr_state)
{
    HMC_NWMGR_STATE newstate = hmc_mgr_state;
    HMC_NWMGR_NOTIFY_APP_PARAMS change_stat;
    STATUS ret_status = NOT_OK;
    UBYTE os_err;
    ULONG ret_ev;

    if((newstate <= HMC_NWMGR_STATE_UNDEFINED) || (newstate > HMC_NWMGR_STATE_OFFLINE))
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_ChangeState","ERROR invalid state  0x%X",hmc_mgr_state));
        return ret_status;
    }

    ret_status = OSQEasyPostSyncTimeout(&newstate, sizeof(HMC_NWMGR_STATE), HMC_NWMGR_EV_QUEUE,
                                      OSGetTaskID(), HMC_NWMGR_TASK, HMC_NWMGR_MSG_CHANGE_STATE,
                                      &ret_ev, &change_stat, sizeof(change_stat),OS_NO_TIMEOUT);

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_ChangeState","change_stat.event 0x%X at %ld",change_stat.event,OSTimeGetInMilliSecs()));

    if((OK == ret_status) && (change_stat.event == HMC_NWMGR_EV_STATE_CHANGE_SUCCESS))
    {
        return OK;
    }
    else
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_ChangeState"," FAILED"));
        return NOT_OK;
    }

}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_GetState
 *  Description   : This function gives NWMGR current operting state
 *
 *  Parameters    :void
 *  Changes       :
 *  Returns       :HMC_NWMGR_STATE
 *
 ******************************************************************************/
HMC_NWMGR_STATE API_HMC_NWMGR_GetState(void)
{

    return HMC_NWMGR_GetCurrentState();
}



/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_GetState
 *  Description   : This function post an event to NWMGR task to add an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/

/** Add interface to the Bridge */
STATUS API_HMC_NWMGR_AddIfToBridge(UBYTE *iface_name)
{
    STATUS ret_stat = NOT_OK;

    if(NULL != iface_name )
    {
        if(OS_NO_ERR == OSQEasyPost(iface_name,
                                    sizeof(UBYTE)* MAX_IFACE_NAME_LENGTH,
                                    HMC_NWMGR_EV_QUEUE,
                                    OSGetTaskID(),
                                    HMC_NWMGR_TASK,
                                    HMC_NWMGR_MSG_ADD_IFACE_TO_BRIDGE))
        {
            ret_stat = OK;
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_AddIfToBridge","Posting to HMC_TASK FAILED"));
        }
    }
    return ret_stat;
}


/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_RemIfFromBridge
 *  Description   : This function removes an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS API_HMC_NWMGR_RemIfFromBridge(UBYTE *iface_name)
{
    STATUS ret_stat = NOT_OK;

    if(NULL != iface_name )
    {
        if(OS_NO_ERR == OSQEasyPost(iface_name,
                                    sizeof(UBYTE)* MAX_IFACE_NAME_LENGTH,
                                    HMC_NWMGR_EV_QUEUE,
                                    OSGetTaskID(),
                                    HMC_NWMGR_TASK,
                                    HMC_NWMGR_MSG_REM_IFACE_FROM_BRIDGE))
        {
            ret_stat = OK;
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_RemIfFromBridge","Posting to HMC_TASK FAILED"));
        }
    }
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_GetIfaceOpStatus
 *  Description   : Checks the Carrier status of interface
 *
 *  Parameters    :[IN]:iface_name
 *                 [OUT]HMC_NWMGR_IFACE_OPERATIONAL_STATUS
 *  Changes       :
 *  Returns       :NOT_OK/OK
 *
 *******************************************************************************/

STATUS API_HMC_NWMGR_GetIfaceOpStatus(NW_DEV_TYPE dev_type, HMC_NWMGR_IFACE_OPERATIONAL_STATUS* stat)
{
    STATUS ret_stat = NOT_OK;
    HMC_NWMGR_NETWORK_INTERFACE_STATUS iface_stats = {{0}};

    if(stat == NULL)
    {
        return ret_stat;
    }

    iface_stats.dev_type = dev_type;

    ret_stat = HMC_NWMGR_GetIfaceCarrierStatus(&iface_stats);
    if(OK == ret_stat)
    {
        *stat = iface_stats.iface_op_status;
    }

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_Term
 *  Description   : Removes the interfaces from bridge, then delete the bridge.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :NOT_OK/OK
 *
 *******************************************************************************/

STATUS API_HMC_NWMGR_Term(void)
{
    /* Remove the bridge*/
    /* Send DHCP req with input interfaces*/
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_SetPrefIface
 *  Description   : This function post an event to NWMGR task to set the pref interface.
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS API_HMC_NWMGR_SetPrefIface(NW_DEV_TYPE* dev_type)
{
    STATUS ret_stat = NOT_OK;

    if(NULL != dev_type )
    {
        if(OS_NO_ERR == OSQEasyPost(dev_type,
                                    sizeof(NW_DEV_TYPE),
                                    HMC_NWMGR_EV_QUEUE,
                                    OSGetTaskID(),
                                    HMC_NWMGR_TASK,
                                    HMC_NWMGR_MSG_SET_PREF_INTERFACE))
        {
            ret_stat = OK;
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_AddIfToBridge","Posting to HMC_TASK FAILED"));
        }
    }

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_BridgeSwapIface
 *  Description   : This function swap interfaces in the bridge
 *
 *  Parameters    :HMC_NWMGR_BRIDGE_SWAP_INTERFACES :bridge array
 *  Changes       :
 *  Returns       :HMC_NWMGR_EV_BRIDGE_INTERFACE_SWAP_SUCCESS or FAILURE
 *
 ******************************************************************************/

ULONG HMC_NWMGR_BridgeSwapIface(HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_swap_interface)
{
    ULONG ret_stat = OK;
    int32_t result = 0;
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES * ptr_bridge_swap_interface;

    ptr_bridge_swap_interface = bridge_swap_interface;

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","bridge_swap_interface[0].bridge_type[%d]\n",bridge_swap_interface[0].bridge_type));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","bridge_swap_interface[0].add_iface_name[%s]\n",bridge_swap_interface[0].add_iface_name));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","bridge_swap_interface[0].remove_iface_name[%s]\n",bridge_swap_interface[0].remove_iface_name));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","bridge_swap_interface[1].bridge_type[%d]\n",bridge_swap_interface[1].bridge_type));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","bridge_swap_interface[1].add_iface_name[%s]\n",bridge_swap_interface[1].add_iface_name));
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","bridge_swap_interface[1].remove_iface_name[%s]\n",bridge_swap_interface[1].remove_iface_name));

    do
    {
        if(ptr_bridge_swap_interface->bridge_type != HMC_NWMGR_BRIDGE_TYPE_NONE)
        {
            strcmp_s((const char *)ptr_bridge_swap_interface->remove_iface_name,MAX_IFACE_NAME_LENGTH,"",&result);
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","ptr_bridge_swap_interface->remove_iface_name[%s] result[%d]\n",ptr_bridge_swap_interface->remove_iface_name,result));

            if(result)
            {
                ret_stat = HMC_NWMGR_RemoveIface(HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ptr_bridge_swap_interface->remove_iface_name);
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface",
                             "HMC_NWMGR_RemoveIface bridge_name= %s status=[%d]",HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ret_stat));
                if(ret_stat != OK)
                {
                    break;
                }
            }

            ptr_bridge_swap_interface ++;

            if(ret_stat == OK)
            {
                if(ptr_bridge_swap_interface->bridge_type != HMC_NWMGR_BRIDGE_TYPE_NONE)
                {
                   strcmp_s((const char *)ptr_bridge_swap_interface->remove_iface_name,MAX_IFACE_NAME_LENGTH,"",&result);
                   HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","ptr_bridge_swap_interface->remove_iface_name[%s] result[%d]\n",ptr_bridge_swap_interface->remove_iface_name,result));

                    if(result)
                    {
                        ret_stat = HMC_NWMGR_RemoveIface(HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ptr_bridge_swap_interface->remove_iface_name);
                        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface",
                                  "HMC_NWMGR_RemoveIface bridge_name= %s status=[%d]",HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ret_stat));
                        if(ret_stat != OK)
                        {
                          break;
                        }
                    }
                }
            }
            else
            {
              break;
            }

        }

        ptr_bridge_swap_interface = bridge_swap_interface;


        if(ptr_bridge_swap_interface->bridge_type != HMC_NWMGR_BRIDGE_TYPE_NONE)
        {
            strcmp_s((const char *) ptr_bridge_swap_interface->add_iface_name,MAX_IFACE_NAME_LENGTH,"",&result);
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","ptr_bridge_swap_interface->add_iface_name[%s] result[%d]\n",ptr_bridge_swap_interface->add_iface_name,result));

            if(result)
            {

                ret_stat = HMC_NWMGR_AddIface(HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ptr_bridge_swap_interface->add_iface_name);
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface",
                             "HMC_NWMGR_AddIface bridge_name= %s status=[%d]",HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ret_stat));
                if(ret_stat != OK)
                {
                    break;
                }
            }

            ptr_bridge_swap_interface ++;

            if(ret_stat == OK)
            {
                if(ptr_bridge_swap_interface->bridge_type != HMC_NWMGR_BRIDGE_TYPE_NONE)
                {
                   strcmp_s((const char *) ptr_bridge_swap_interface->add_iface_name,MAX_IFACE_NAME_LENGTH,"",&result);
                   HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface","ptr_bridge_swap_interface->add_iface_name[%s] result[%d]\n",ptr_bridge_swap_interface->add_iface_name,result));

                    if(result)
                    {

                        ret_stat = HMC_NWMGR_AddIface(HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ptr_bridge_swap_interface->add_iface_name);
                        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_BridgeSwapIface",
                                  "HMC_NWMGR_AddIface bridge_name= %s status=[%d]",HMC_NWMGR_GetBridgeName(ptr_bridge_swap_interface->bridge_type),ret_stat));
                    }
                }
            }

        }

    }
    while(FALSE);

    if(ret_stat == OK)
    {
        ret_stat = HMC_NWMGR_EV_BRIDGE_INTERFACE_SWAP_SUCCESS;
    }

    return ret_stat;
}



/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_AddIface
 *  Description   : This function adds an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS HMC_NWMGR_AddIface(UBYTE *bridge_name, UBYTE *iface)
{
    STATUS ret_stat = NOT_OK;

    if ((br_interfaces.addInterface != NULL) && (NULL != iface))
    {

        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_AddIface",
                    "br_interfaces.addInterface %s to bridge %s",iface,bridge_name));

        ret_stat = br_interfaces.addInterface((char *)bridge_name,(char *)iface);

        if(ret_stat != OK)
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_AddIface",
                        "Adding iface %s to bridge failed stat 0x%X",bridge_name,ret_stat));
        }
        else
        {
            HMC_NWMGR_HandleBridgeModification(iface, TRUE);
            
            if(0 == strcmp((const char *)bridge_name,(const char *)NETWORK_STATION_BRIDGE_NAME))
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_AddIface",
                        "posting HMC_NWMGR_MSG_RESTART_DHCP_REQ Adding iface %s to bridge %s at %ld",iface,bridge_name,OSTimeGetInMilliSecs()));
                OSQEasyPost(iface,
                                sizeof(UBYTE)* MAX_IFACE_NAME_LENGTH,
                                HMC_NWMGR_EV_QUEUE,
                                OSGetTaskID(),
                                HMC_NWMGR_TASK,
                                HMC_NWMGR_MSG_RESTART_DHCP_REQ);
            }
        }
    }
    
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_RemoveIface
 *  Description   : This function removes an interface from Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/

STATUS HMC_NWMGR_RemoveIface(UBYTE *bridge_name, UBYTE *iface)
{
    STATUS ret_stat = NOT_OK;
    HMC_NWMGR_NETWORK_INTERFACE_STATUS iface_stats = {{0}};

    if ((br_interfaces.delInterface != NULL) && (iface != NULL))
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_RemoveIface",
                    "br_interfaces.delInterface %s to bridge %s",iface,bridge_name));

        ret_stat = br_interfaces.delInterface((const char *)bridge_name,(const char *)iface);

        if(ret_stat != OK)
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_RemoveIface",
                        "Remove iface %s from %s bridge failed stat 0x%X",bridge_name,iface,ret_stat));
        }
        else
        {
            HMC_NWMGR_HandleBridgeModification(iface, FALSE);
            if(0 == strcmp((const char *)iface,(const char *)DEFAULT_ETHERNET_INTERFACE))
            {
                iface_stats.dev_type = ETHERNET_DEV;
                HMC_NWMGR_GetIfaceCarrierStatus(&iface_stats);
                if(iface_stats.carrier_status == HMC_NW_DEV_CARRIER_DETECTED)
                {
                    OSQEasyPost(iface,
                                sizeof(UBYTE)* MAX_IFACE_NAME_LENGTH,
                                HMC_NWMGR_EV_QUEUE,
                                OSGetTaskID(),
                                HMC_NWMGR_TASK,
                                HMC_NWMGR_MSG_RESTART_DHCP_REQ);
                }
            }
        }
    }

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_IsInterfacePartofBridge
 *  Description   : This function checks if the ip interface is part of the given bridge or not.
 *
 *  Parameters    : bridge_nam: Bridge in which the interface needs to be checked.
 *                        iface_name :Interface name
 *                        br_status: output the status if the interface is part of bridge or not.
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS HMC_NWMGR_IsInterfacePartofBridge(UBYTE *bridge_name, UBYTE* iface,
                                                                UBYTE *br_status)
{

    STATUS ret_stat = NOT_OK;
    UBYTE stp_status = 0;
    UBYTE ivar = 0;
    uint32_t num_if_names_returned =0;
    UBYTE ifname_arr[MAX_IFACES_IN_BRIDGE][MAX_IFACE_NAME_LENGTH];
    UBYTE *ifName_p;
    int32_t result = 0;

    /*
     * Check for all the input parameters are proper
     */
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge","Entry"));
    if ((br_interfaces.getInfo != NULL) && (iface != NULL) && (br_status != NULL))
    {
        *br_status = FALSE;
        ifName_p = &ifname_arr[0][0];
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge",
                    "br_interfaces.getInfo %s to bridge %s",iface,bridge_name));
        /*
         * getInfo is invoked to fetch the availble interfaces from the bridge from the drivers.
         * The stp status is also returned and total number of interfaces present in the bridge
         * is returned.
         */
        ret_stat = br_interfaces.getInfo((const char *)bridge_name,&stp_status,(XNetIfName *)ifName_p,
                                                MAX_IFACES_IN_BRIDGE,&num_if_names_returned);
        /*
         * The return condition will checked for Ok, once the getInfo returns proper value from driver
         */
        if(ret_stat  >= 0)
        {
            ret_stat = OK;
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge",
                        "num_if_names_returned %d",num_if_names_returned));
            /*
             * The number of interfaces are looped through to find requested the interface is matched
             * then the brstatus is made True.
             */
            for(ivar = 0; ivar < num_if_names_returned ; ivar ++)
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge",
                            "ifName_p=[%s] is part of bridge",ifName_p));
                strcmp_s((const char *) (ifName_p+ivar),MAX_IFACE_NAME_LENGTH,(const char *)iface,&result);
                if(result == 0)
                {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge",
                                "br_status  IS TRUE"));
                    *br_status = TRUE;
                    break;
                }
            }
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge",
                        "br_status [%d] ",*br_status));
        }
    }
    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_IsInterfacePartofBridge",
                "br_status [%d] result =[%d]",*br_status,result));
    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_BridgeSwapInterface
 *  Description   : This function swap interfaces in the bridge
 *
 *  Parameters    :HMC_NWMGR_BRIDGE_SWAP_INTERFACES :br0,br1
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/

STATUS API_HMC_NWMGR_BridgeSwapInterface(HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br0, HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br1)
{
    STATUS ret_stat = OK;

    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_swap_interface[MAX_BRIDGE_SUPPORT] = {0};
    HMC_NWMGR_NOTIFY_APP_PARAMS bridge_stat;
    ULONG ret_ev;

    if(NULL != bridge_br0 || NULL != bridge_br1)
    {
        memset_s(&bridge_swap_interface,sizeof(HMC_NWMGR_BRIDGE_SWAP_INTERFACES)*MAX_BRIDGE_SUPPORT,0x00,sizeof(HMC_NWMGR_BRIDGE_SWAP_INTERFACES)*MAX_BRIDGE_SUPPORT);

        if(NULL != bridge_br0)
        {
            bridge_swap_interface[0].bridge_type = bridge_br0->bridge_type;
            strcpy_s((char * )bridge_swap_interface[0].add_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)bridge_br0->add_iface_name);
            strcpy_s((char * )bridge_swap_interface[0].remove_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)bridge_br0->remove_iface_name);
        }

        if(NULL != bridge_br1)
        {
            bridge_swap_interface[1].bridge_type = bridge_br1->bridge_type;
            strcpy_s((char * )bridge_swap_interface[1].add_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)bridge_br1->add_iface_name);
            strcpy_s((char * )bridge_swap_interface[1].remove_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)bridge_br1->remove_iface_name);
        }

        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_swap_interface[0].bridge_type[%d]\n",bridge_swap_interface[0].bridge_type));
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_swap_interface[0].add_iface_name[%s]\n",bridge_swap_interface[0].add_iface_name));
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_swap_interface[0].remove_iface_name[%s]\n",bridge_swap_interface[0].remove_iface_name));
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_swap_interface[1].bridge_type[%d]\n",bridge_swap_interface[1].bridge_type));
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_swap_interface[1].add_iface_name[%s]\n",bridge_swap_interface[1].add_iface_name));
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_swap_interface[1].remove_iface_name[%s]\n",bridge_swap_interface[1].remove_iface_name));


        ret_stat = OSQEasyPostSyncTimeout(&bridge_swap_interface, sizeof(HMC_NWMGR_BRIDGE_SWAP_INTERFACES) * MAX_BRIDGE_SUPPORT, HMC_NWMGR_EV_QUEUE,
                                          OSGetTaskID(), HMC_NWMGR_TASK, HMC_NWMGR_MSG_BRIDGE_SWAP_INTERFACE,
                                          &ret_ev, &bridge_stat, sizeof(bridge_stat),OS_NO_TIMEOUT);

        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface","bridge_stat.event 0x%X at %ld",bridge_stat.event,OSTimeGetInMilliSecs()));

        if((OK == ret_stat) && (bridge_stat.event == HMC_NWMGR_EV_BRIDGE_INTERFACE_SWAP_SUCCESS))
        {
            return OK;
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"API_HMC_NWMGR_BridgeSwapInterface"," FAILED"));
            return NOT_OK;
        }

    }
    return ret_stat;
}


/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_GetBridgeName
 *  Description   : get the bridge name from bridge type.
 *
 *  Parameters    :[IN]HMC_NWMGR_BRIDGE_TYPE
 *  Changes       :
 *  Returns       : UBYTE * bridge name
 *
 ******************************************************************************/

static UBYTE * HMC_NWMGR_GetBridgeName(HMC_NWMGR_BRIDGE_TYPE bridge_type)
{
  if(bridge_type == HMC_NWMGR_BRIDGE_TYPE_BR0)
  {
     return (UBYTE *) NETWORK_BRIDGE_NAME;
  }
  else
  {
     return (UBYTE *) NETWORK_STATION_BRIDGE_NAME;
  }
}


/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_SendMsgToApp
 *  Description   : Send HMC NWMGR event to App.
 *
 *  Parameters    :[IN]HMC_NWMGR_NOTIFY_APP_PARAMS
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/

STATUS HMC_NWMGR_SendMsgToApp(HMC_NWMGR_NOTIFY_APP_PARAMS *pl)
{
    STATUS ret_stat = OK;

    if(pl != NULL)
    {
        if (hmc_nwmgr_AppCallback)
            hmc_nwmgr_AppCallback(pl);
    }
    else
    {
        ret_stat = NOT_OK;
    }

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : API_HMC_NWMGR_WifiDown
 *  Description   : This is the handles notification from WIFI and self post event on
 *                       bootup with offline.
 *
 *  Parameters    :[IN]void
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
void API_HMC_NWMGR_WifiDown(void)
{
    IP_PL_NW_DEV_CARRIER_STATUS pl_nw_dev_carrier_status;
    UBYTE wifi_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    UBYTE pref_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    NW_DEV_TYPE  dev_type;

    /*
     * When ever there is a failure in wifi connection due to scan failed/ scan timeout/
     * connect failed / connect timeout.
     * This is used to post event to HMC task as carrier lost event if the state of HMC is
     * undefined and preferred interface is WIFI.
     */

    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
        "As the WIFI AP is unable to connect may be due to AP turned off/far"));

    if(API_HMC_NWMGR_GetState() == HMC_NWMGR_STATE_UNDEFINED)
    {
        HMC_NWMGR_GetPrefIface(&pref_iface_name[0],&dev_type);
        if(dev_type == WIFI_DEV)
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
                "STATE is HMC_NWMGR_STATE_UNDEFINED and WIFI_DEV"));
            memset((void *)&pl_nw_dev_carrier_status, 0, sizeof(IP_PL_NW_DEV_CARRIER_STATUS));
            if (OK == WifiGetActiveWiFiDeviceName(wifi_iface_name))
            {
                /*
                 * The active Interface name is fetched and carrier status is lost and this is
                 * used to post to HMC Task.
                 */
                memcpy((void *)pl_nw_dev_carrier_status.iface_name,
                            (void *)wifi_iface_name,
                            MAX_IFACE_NAME_LENGTH);
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
                    "pl_nw_dev_carrier_status.iface_name [%s]",pl_nw_dev_carrier_status.iface_name));

                pl_nw_dev_carrier_status.carrier_status =
                    (NW_DEVICE_CARRIER_STATUS)NW_DEV_CARRIER_NOT_DETECTED;

                if(OS_NO_ERR == OSQEasyPost(&pl_nw_dev_carrier_status,
                    sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
                    HMC_NWMGR_EV_QUEUE,
                    OSGetTaskID(),
                    HMC_NWMGR_TASK,
                    HMC_NWMGR_MSG_CARRIER_STATUS))
                {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
                        "Posting to HMC_TASK Success HMC_NWMGR_MSG_CARRIER_STATUS"));
                }
                else
                {
                    HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
                        "Posting to HMC_TASK FAILED"));
                }
            }
            else
            {
                HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
                    "WifiGetActiveWiFiDeviceName Failed"));
            }
        }
        else
        {
            HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
                "WifiGetActiveWiFiDeviceName Failed as it is not WIFI_DEV"));
        }
    }
    else
    {
        HMC_NWMGR_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HMC_NWMGR_WifiConnectionFailed",
            "State is NOT UNDEFINED"));
    }
}
