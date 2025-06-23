/************************************************************************************
 *  Copyright (c)  : Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for HMC NWMGR Module
 *  File Name           :  app_hmc_nwmgr.c
 *  Author              :  Niraj Sinha
 *  Originated          :
 *
 *************************************************************************************/

/* ANSI includes */
#include "type.h"
#include "ucos.h"
#include "device.h"


/* XTV includes */
#include "xtv1_037.h"


#include "apitype.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiprov.h"
#include "apidld.h"
#include "apicontext.h"

#include "api_ffs.h"
#include "locator.h"

#include "netutils.h"
#include "apiofs.h"


#include "apihmcnwmgr.h"
#include "appenglog.h"
#include "apphmc_nwmgr.h"
#include "appevent.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "states.h"
#include "istorage.h"
#include "system.h"
#include "apidev.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"

/* generalizing the debug macro for this file */
#if (defined _DEBUG  || defined WIN32)
     #define EPGE_DBG(params)  EPGE_HMC_NWMGR_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define ETH2_AS_ACCESSPOINT       (0x1)
#define ETH2_INTERFACE                 "eth2"
#define ETH3_INTERFACE                 "eth3"
#define BYTE_LOWER_NIBBLE          (0x0F)


/* Static functions */
static STATUS AppEngineHmcNwmgrNotificationClbk(HMC_NWMGR_NOTIFY_APP_PARAMS *notification_payload);
static NotifyHmcCarrierStatusCallBack f_notifyHmcCarrierStatusHandler = NULL;
static void NotifyHmcCarrierStatus(MODEM_CONNECTION carrier_status);


/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_Init
 *  Description   : Initializes HMC Network Manager module for Gateway box
 *
 *
 *  Parameters    :i
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS HMC_NWMGR_Init(void)
{
    STATUS status = ERROR;
    UBYTE wifi_ap_prefval=0;
    UBYTE wifi_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    STORAGE_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};

    EPGE_DBG(("HMC_NWMGR_Init()"));

    /*
     * If AP is not enabled then eth3 becomes the default Master mode interface
     * if bootup in wifi mode.
     */
    status =  STORAGE_API_GetWifiAPConfigParams(&wifi_ap_config_params);
    if (status == OK)
    {
        wifi_ap_prefval = wifi_ap_config_params.ap_interface & BYTE_LOWER_NIBBLE;
        if(wifi_ap_prefval == ETH2_AS_ACCESSPOINT)
        {
             strcpy(wifi_iface_name,ETH3_INTERFACE);
        }
        else
        {
           strcpy(wifi_iface_name,ETH2_INTERFACE);
        }
    }
    else
    {
        strcpy(wifi_iface_name,ETH3_INTERFACE);
    }
    EPGE_DBG(("HMC_NWMGR_Init wifi_iface_name [%s]",wifi_iface_name));
    status = API_HMC_NWMGR_Initialize(AppEngineHmcNwmgrNotificationClbk,wifi_iface_name);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrGetState
 *  Description   : This function calls NWMGR API to get state of HMC NWMGR
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :state (HMC_NWMGR_STATE_ONLINE/HMC_NWMGR_STATE_OFFLINE)
 *
 ******************************************************************************/

HMC_NWMGR_STATE ENGAPIHmcNwmgrGetState(void)
{
    HMC_NWMGR_STATE state = ERROR;

    EPGE_DBG(("ENGAPIHmcNwmgrGetState()"));

    state = API_HMC_NWMGR_GetState();

    return state;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrChangeState
 *  Description   : This function calls NWMGR API to change state of HMC NWMGR
 *                  to move from Offline to Online mode vice versa.
 *
 *  Parameters    :state (HMC_NWMGR_STATE_ONLINE/HMC_NWMGR_STATE_OFFLINE)
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrChangeState(HMC_NWMGR_STATE state)
{
    STATUS status = ERROR;


    if(state == ENGAPIHmcNwmgrGetState())
    {
        EPGE_DBG(("ENGAPIHmcNwmgrChangeState() HMC NWMGR is already in same state"));
        return OK;
    }

    status = API_HMC_NWMGR_ChangeState(state);

    EPGE_DBG(("ENGAPIHmcNwmgrChangeState() exit status 0x%X",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrGetIfaceCarrierStatus
 *  Description   : This function calls NWMGR API get interface status.
 *                  Internally both carrier and IP status is checked for an interface.
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrGetIfaceCarrierStatus(NW_DEV_TYPE dev_type, HMC_NWMGR_IFACE_OPERATIONAL_STATUS * stat)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIHmcNwmgrGetIfaceCarrierStatus()"));

    if(stat == NULL)
    {
        return status;
    }
    status = API_HMC_NWMGR_GetIfaceOpStatus(dev_type,stat);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrAddIfaceToBridge
 *  Description   : This function calls NWMGR API to add an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrAddIfaceToBridge(UBYTE * iface_name)
{

    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIHmcNwmgrAddIfaceToBridge()"));

    if(iface_name == NULL)
    {
        return status;
    }
    status = API_HMC_NWMGR_AddIfToBridge(iface_name);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrRemoveIfaceFromBridge
 *  Description   : This function calls NWMGR API to remove an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrRemoveIfaceFromBridge(UBYTE * iface_name)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIHmcNwmgrRemoveIfaceFromBridge()"));

    if(iface_name == NULL)
    {
        return status;
    }
    status = API_HMC_NWMGR_RemIfFromBridge(iface_name);
    return status;

}


STATUS HmcNwmgrBridgeSwapInterface(HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br0, HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br1)
{
    STATUS status = ERROR;

    EPGE_DBG(("HmcNwmgrBridgeSwapInterface()"));

    if(bridge_br0 == NULL && bridge_br1 == NULL)
    {
        return status;
    }
    status = API_HMC_NWMGR_BridgeSwapInterface(bridge_br0,bridge_br1);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : Hmc_Nwmgr_Event_Handler
 *  Description   : This is the handles notification from HMC_NWMGR module.
 *
 *  Parameters    :[IN]HMC_NWMGR_NOTIFY_APP_PARAMS : event
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
void Hmc_Nwmgr_Event_Handler(void *payload)
{
    HMC_NWMGR_NOTIFY_APP_PARAMS *hmc_nwmgr_ev_pl = (HMC_NWMGR_NOTIFY_APP_PARAMS *)payload;
    PERSISTENT_RETURNPATH_CONFIG ret_path_config = {0};
    UBYTE toggle_wifi_led  = FALSE;

    if (NULL == hmc_nwmgr_ev_pl)
    {
        EPGE_ERROR_DBG(("Hmc_Nwmgr_Event_Handler: Null payload data"));
        return;
    }

    EPGE_DBG(("Hmc_Nwmgr_Event_Handler:Received Event: %#x ",hmc_nwmgr_ev_pl->event));

    switch(hmc_nwmgr_ev_pl->event)
    {
        case HMC_NWMGR_EV_PREF_INTERFACE_STATUS:
            if(ENGAPIStorageGetReturnPathConfiguration(&ret_path_config) == OK)
            {
                EPGE_DBG(("Hmc_Nwmgr_Event_Handler:calling NotifyHmcCarrierStatus"));
                NotifyHmcCarrierStatus(hmc_nwmgr_ev_pl->hmc_nwmgr_data.iface_status);
                toggle_wifi_led = TRUE;
            }
        break;
        case HMC_NWMGR_EV_STATE_CHANGE_FAILED:
            break;
        case HMC_NWMGR_EV_STATE_CHANGE_SUCCESS:
                toggle_wifi_led = TRUE;
            break;
        case HMC_NWMGR_EV_BRIDGE_ACQUIRED_IP:
#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
                EPGE_DBG(("Hmc_Nwmgr_Event_Handler: calling SYSTEM_SetDrmaListenerProperties\n"));
                SYSTEM_SetDrmaListenerProperties();
#endif /* FEATURE_SECURE_HOME_NETWORK_SUPPORT */
            break;
        default:
            break;
    }
    if(TRUE == toggle_wifi_led)
    {
        if(ENGAPIStorageGetReturnPathConfiguration(&ret_path_config) == OK)
        {
            if(ret_path_config.device_type == ETHERNET_DEV || HMC_NWMGR_STATE_OFFLINE == API_HMC_NWMGR_GetState())
            {
                SYSTEM_ToggleFrontPanelLED(FEATURE_ID_BRIDGE_WIFI, WIFI_STATE_IDLE);
            }
            else if(ret_path_config.device_type == WIFI_DEV)
            {
                if(HMC_NWMGR_STATE_ONLINE == API_HMC_NWMGR_GetState())
                {
                    if(TRUE == ENGAPIWifiIsConnected())
                    {
                        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_BRIDGE_WIFI, WIFI_STATE_CONNECTED);
                    }
                    else
                    {
                        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_BRIDGE_WIFI, WIFI_STATE_CONNECTION_DROP);
                    }
                }
            }
        }
    }

}


/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrRemoveIfaceFromBridge
 *  Description   : This is the callback function registered to HMC_NWMGR module.
 *
 *  Parameters    :[IN]HMC_NWMGR_NOTIFY_APP_PARAMS : event
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
static STATUS AppEngineHmcNwmgrNotificationClbk(HMC_NWMGR_NOTIFY_APP_PARAMS *notification_payload)
{
    STATUS status = ERROR;
    EPGE_DBG(("AppEngineHmcNwmgrNotificationClbk()"));

    if(NULL == notification_payload)
        return status;

    status = APISendSelfEvent(AP_EV_MISC_HMC_NWMGR_EVENT,
        (void *)notification_payload, sizeof(HMC_NWMGR_NOTIFY_APP_PARAMS));
    EPGE_DBG(("AppEngineHmcNwmgrNotificationClbk:sent AP_EV_MISC_HMC_NWMGR_EVENT status 0x%X ",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrTerminate
 *  Description   : This function calls NWMGR API to remove an interface from Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrTerminate(void)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIHmcNwmgrTerminate()"));

    status = API_HMC_NWMGR_Term();

    return status;
}

void ENGAPIRegisterTMSHmcCarrierStatusHandler(
    NotifyHmcCarrierStatusCallBack hmcCarrierStatusHandler)
{
    f_notifyHmcCarrierStatusHandler = hmcCarrierStatusHandler ;
}

static void NotifyHmcCarrierStatus(MODEM_CONNECTION carrier_status)
{
    PL_OFS_COMM_LINK_STATUS ofs_net_stat_pld = {0};
    ofs_net_stat_pld.conx_state = carrier_status;
     if (NULL != f_notifyHmcCarrierStatusHandler)
    {
        f_notifyHmcCarrierStatusHandler(EV_OFS_COMM_LINK_STATUS,(void *)&ofs_net_stat_pld,sizeof(ofs_net_stat_pld));
    }
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrWifiConnectionFailed
 *  Description   : This is the function which handles theh WIFI connection failure for the
 *  bootup wifi case and transition the bridge to offline state.
 *
 *
 *  Parameters    :[IN]None
 *  Changes       :
 *  Returns       :None
 *
 ******************************************************************************/
void ENGAPIHmcNwmgrWifiConnectionFailed(void)
{
    API_HMC_NWMGR_WifiDown();
}

