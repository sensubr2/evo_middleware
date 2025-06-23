/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Wifi Access Point module                                         *
*  File Name           :  wifi_accesspoint.c                                              *
*  Author              :  Ramesh Babu H                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of wifi accesspoint            *
                          operations                                          *
*                                                                             *
*                                                                             *
*******************************************************************************/


/***************************  NOTE  ******************************************
WIFI AP Feature has been implemented with fully compliant with WIFi AP.
Helper FOS-ICD-061 10.00 specification.Any changes in this spec should also be
taken care while using below file for WiFi AP feature.
All wifi accesspoint configuration Interfaces are being implmeneted as per this spec.
******************************************************************************/
#include <string.h>

/* System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidev.h"
#include "apicagen.h"
#include "apidld.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "wifi.h"
#include "clientdef.h"
#include "wifi_accesspoint.h"
/* For Logging */
#include "applog.h"
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "ipevent.h"
#include "netutils.h"
#include "apiofs.h"
#include "apphmc_nwmgr.h"
#endif
#include "trwifidev.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"


#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params) ENG_WIFI_DBG(params)
#else
#define EPGE_DBG(params)
#endif

extern ENG_WIFI_DEVICE_INFO g_eng_wifi_device_info[NUM_WIFI_DEVICES_SUPPORTED];

static WIFI_STATES_AP f_wifi_state_ap;
static WIFI_DEVICE_POWER_STATE f_wifi_power_state_ap;
static UBYTE f_wifi_device_handle_ap;
static BOOLEAN f_wifi_device_attach_status_ap;
static ENG_WIFI_CONNECTION_INFO f_ap_connection_info_ap;
static BOOLEAN f_is_wifi_device_configured_ap;
static ENG_WIFI_DEVICE_CAPS f_dev_capabilities_ap;
static BOOLEAN f_wifi_in_use_ap;
static WIFI_AP_CONFIG_INFO f_wifi_ap_config_info;
static ENG_WIFI_AP_CONFIG_PARAMS f_cache_wifi_ap_config_params;

static STATUS ConfigureAndInitialiseWifiAPDevice(_in_ UBYTE device_handle,
    _in_ UBYTE operating_mode);
static STATUS HostLocalWifiAP(_in_ UBYTE device_handle,
    _in_ ENG_WIFI_AP_CONFIG_PARAMS *ap_config_params);
static BOOLEAN WifiAPGetEnableStatus(_in_ UBYTE device_handle);
static STATUS WifiAPGetInterfaceNumber(_in_ UBYTE device_handle,
    _out_ UBYTE *interface_number);
static STATUS WifiAPSetEnableStatus(_in_ UBYTE device_handle,
    _in_ UBYTE en_dis_status);
static BOOLEAN WifiAPConfigurationValueChangeRequested(
    WIFI_ACCESS_POINT_OPERATING_STATUS wifi_ap_operating_status);
static BOOLEAN WifiAPMasterModeFreqChangeRequested(
    _in_ UBYTE frequency_band);
    static STATUS WifiAPGetMatchedFreq_AccessPoint_STAIndexToChange(
        _in_ UBYTE frequency_band, _out_ UBYTE *ap_inx, _out_ UBYTE *sta_inx);
    static STATUS WifiAPGetCurrentAccessPoint_STAIndex( _out_ UBYTE *ap_inx,
        _out_ UBYTE *sta_inx);
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static STATUS VerifyAndAddWifiInterfacetoBridge(_in_ UBYTE* wifi_name,_in_ UBYTE dev_inx, _in_ UBYTE operating_mode, _in_ HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br0, _in_  HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br1);
#endif
STATUS ENGAPIWifiAccessPointGetConfigParams(
    _out_ ENG_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIWifiAccessPointGetConfigParams"));

    /*
     * This call will fetch the actual configured values of the AP.(not the cached values)
     * The configured values are stored in the global Config Info structure.
     */
    if(wifi_ap_config_params != NULL)
    {
        memcpy_s(wifi_ap_config_params->ap_ssid,WIFI_MAX_SSID_LENGTH,
            f_wifi_ap_config_info.ap_ssid,WIFI_MAX_SSID_LENGTH);
        memcpy_s(wifi_ap_config_params->key,WIFI_WPA_ASCII_KEY_MAX_LENGTH,
            f_wifi_ap_config_info.key,WIFI_WPA_ASCII_KEY_MAX_LENGTH);
        wifi_ap_config_params->ap_channel = f_wifi_ap_config_info.ap_channel;
        wifi_ap_config_params->frequency_band = f_wifi_ap_config_info.frequency_band;
        EPGE_DBG(("ENGAPIWifiAccessPointGetConfigParams  ssid = %s key = %s channel = %d freq = %d",
            wifi_ap_config_params->ap_ssid,wifi_ap_config_params->key,
            wifi_ap_config_params->ap_channel,wifi_ap_config_params->frequency_band));
        status = OK;
    }
    EPGE_DBG(("ENGAPIWifiAccessPointGetConfigParams  status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIWifiAccessPointGetConfigParams"));

    return status;
}

STATUS ENGAPIWifiAccessPointSetConfigParams(
    _in_ ENG_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIWifiAccessPointSetConfigParams"));

    /*
     * The SetConfigParams call caches all the configuation values of the AP.
     * This is a paired API with the  subsequent/Next call to set the Operating Status
     * to enable/disable make use of these cached values.
     */
    if(wifi_ap_config_params != NULL)
    {
        memcpy_s(&f_cache_wifi_ap_config_params,sizeof(ENG_WIFI_AP_CONFIG_PARAMS),wifi_ap_config_params,
            sizeof(ENG_WIFI_AP_CONFIG_PARAMS));
        status = OK;
    }
    EPGE_DBG(("ENGAPIWifiAccessPointSetConfigParams  status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIWifiAccessPointSetConfigParams"));
    return status;
}

STATUS ENGAPIWifiAccessPointGetOperatingStatus(
        _out_ WIFI_ACCESS_POINT_OPERATING_STATUS *wifi_ap_operating_status)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIWifiAccessPointGetOperatingStatus"));

    if(wifi_ap_operating_status != NULL)
    {
        /*
         *  Fetch the Enable /Disable Status from the structure which is update after AP configure.
         */
        *wifi_ap_operating_status = f_wifi_ap_config_info.enable;
        status = OK;
        EPGE_DBG(("ENGAPIWifiAccessPointGetOperatingStatus  wifi_ap_operating_status = %d",
            *wifi_ap_operating_status));
    }
    EPGE_DBG(("ENGAPIWifiAccessPointGetOperatingStatus  status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIWifiAccessPointGetOperatingStatus"));
    return status;
}

STATUS ENGAPIWifiAccessPointSetOperatingStatus(
    _in_ WIFI_ACCESS_POINT_OPERATING_STATUS wifi_ap_operating_status)
{
    STATUS status = ERROR;
    UBYTE ap_index = 0;
    UBYTE sta_index = 0;
    UBYTE ap_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    UBYTE sta_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    STATUS ap_status = OK;
    STATUS sta_status = OK;
    BOOLEAN change_value_status = FALSE;
    BOOLEAN frequency_change_req = FALSE;
    UBYTE power_mode = WIFI_POWER_MODE_OFF;
    UBYTE frequency_band = f_cache_wifi_ap_config_params.frequency_band;
    STORAGE_WIFI_AP_CONFIG_PARAMS nv_wifi_ap_config_params = {0};
    UBYTE ap_interfaceno=0;
    ENG_WIFI_DEVICE_CAPS  ap_dev_cap = {0};
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    UBYTE wifi_master_intrfname[MAX_IFACE_NAME_LENGTH];
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    PERSISTENT_RETURNPATH_CONFIG ret_path_config = {0};
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br0;
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br1;
    NW_DEV_TYPE pref_iface_type = INVALID_DEV;
#endif

    EPGE_ENTRY_DBG(("ENGAPIWifiAccessPointSetOperatingStatus"));

    EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus  wifi_ap_operating_status = %d",
        wifi_ap_operating_status));

    /* Check if any of the configuration values changed from the user.  */
    change_value_status = WifiAPConfigurationValueChangeRequested(
        wifi_ap_operating_status);
    if(change_value_status == TRUE)
    {
        /* Values Changed from user  */
        status = WifiAPGetCurrentAccessPoint_STAIndex(&ap_index,&sta_index);
        switch(wifi_ap_operating_status)
        {
            case WIFI_ACCESS_POINT_ENABLE:


               /*
                 1. Verify any change in the frequency params
                 2. If the frequency is not changed go to step 8
                 3. Set the power mode for WIFI station and Accesspoint to OFF
                 4. Verify the prefered interface is WIFI interface
                    then disconnect wifi from router. In case if the state is
                    online move the state to Offline.
                 5. Swap the WIFI interface in bridge br0 and br1.
                 6. reset the WIFI global variables.
                 7. Configure WIFI station on the new interface
                 8. Configure WIFI Access point on the new interface.
                 9. If WIFI and Access point configured successfully store the
                    new parameters (configuration,preference,powerstatus) to NVRAM.
                 10.In case of any error on Changing frequency goto ERROR,
                    But WIFI station will still be disconnected from the router.

                 ERROR:
                 1. ReConfigure back Accesspoint and WIFI on the old interface, incase
                 the interface are changed.

               */

                WifiGetAccessPointInterfaceName(wifi_master_intrfname);
                frequency_change_req = WifiAPMasterModeFreqChangeRequested(frequency_band);
                do
                {
                    if(frequency_change_req == TRUE)
                    {

                        EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus sta_device handle [%d]",
                        g_eng_wifi_device_info[sta_index].device_handle));

                        status = WIFI_ACCESSPOINT_SetPowerMode(g_eng_wifi_device_info[ap_index].device_handle, &power_mode);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIWifiAccessPointSetOperatingStatus WIFI_ACCESSPOINT_SetPowerMode WIFI ACCESSPOINT is failed status = %d",status));
                            break;
                        }

                        status = ENGAPIStorageGetReturnPathConfiguration(&ret_path_config);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIStorageGetReturnPathConfiguration is failed status = %d",status));
                            break;
                        }
                        EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIStorageGetReturnPathConfiguration ret_path_config.device_type=[%d] status=[%d]",ret_path_config.device_type, status));

                        if(status == OK)
                        {
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                            pref_iface_type = ret_path_config.device_type;
#endif
                            if(ret_path_config.device_type  == WIFI_DEV)
                            {
                                status = ENGAPIWifiDisconnectFromAccessPoint(g_eng_wifi_device_info[sta_index].device_handle);
                                EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIWifiDisconnectFromAccessPoint status=[%d]",status));

                                if(status == OK && (ENGAPIHmcNwmgrGetState() == HMC_NWMGR_STATE_ONLINE))
                                {
                                    status = ENGAPIHmcNwmgrChangeState(HMC_NWMGR_STATE_OFFLINE);
                                    EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIHmcNwmgrChangeState status=[%d]",status));
                                }
                            }
                        }
                        status = ENGAPIWifiSetPowerMode(g_eng_wifi_device_info[sta_index].device_handle, &power_mode);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIWifiSetPowerMode WIFI STATION is failed status = %d",status));
                            break;
                        }

#ifdef FEATURE_HMC_NWMGR_SUPPORTED

                        WiFiGetDeviceName(g_eng_wifi_device_info[sta_index].device_handle, wifi_name);

                        status = VerifyAndAddWifiInterfacetoBridge(wifi_name,sta_index,WIFI_OPERATING_MODE_MANAGED,&bridge_br0,&bridge_br1);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIWifiAccessPointSetOperatingStatus VerifyAndAddWifiInterfacetoBridge for MANAGED MODE is failed status = %d",status));
                            break;
                        }
                        status = VerifyAndAddWifiInterfacetoBridge(wifi_master_intrfname,ap_index,WIFI_OPERATING_MODE_MASTER,&bridge_br0,&bridge_br1);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIWifiAccessPointSetOperatingStatus VerifyAndAddWifiInterfacetoBridge for MASTER MODE is failed status = %d",status));
                            break;
                        }

                        bridge_br0.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR0;
                        bridge_br1.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR1;

                        status = HmcNwmgrBridgeSwapInterface(&bridge_br0,&bridge_br1);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("HmcNwmgrBridgeSwapInterface ENGAPIHmcNwmgrBridgeSwapInterface is failed status = %d",status));
                            break;
                        }
#endif

                        /*close the state of Wifi with old device handle*/
                        status = APIOfsEnableWifiDevice(g_eng_wifi_device_info[sta_index].device_handle, FALSE);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIWifiAccessPointSetOperatingStatus APIOfsEnableWifiDevice is failed status = %d",status));
                            break;
                        }

                        /* Over writing the ap and sta index if freq change requested */
                        status = WifiAPGetMatchedFreq_AccessPoint_STAIndexToChange(
                        frequency_band,&ap_index,&sta_index);
                        if(status == OK)
                        {
                            sta_device_handle = g_eng_wifi_device_info[sta_index].device_handle;

                            EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus NEW sta_device_handle[%d] sta_index=[%d]",
                                sta_device_handle,sta_index));
                            EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus NEW ap_device_handle[%d] ap_index=[%d]",
                                g_eng_wifi_device_info[ap_index].device_handle,ap_index));

                            /*Swap the device capabilities of AP with Station */
                            memcpy(&ap_dev_cap,&f_dev_capabilities_ap,sizeof(ENG_WIFI_DEVICE_CAPS));
                            WIFI_SwapDeviceCapabilities(&ap_dev_cap);
                            memcpy(&f_dev_capabilities_ap,&ap_dev_cap,sizeof(ENG_WIFI_DEVICE_CAPS));

                            sta_status = WIFI_ACCESSPOINT_SetDeviceOperatingMode(
                                sta_device_handle, WIFI_OPERATING_MODE_MANAGED);

                            EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus WIFI_OPERATING_MODE_MANAGED sta_status[%d]",
                                sta_status));
                        }
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                        if(pref_iface_type == WIFI_DEV)
                        {
                            EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus WIFI_OPERATING_MODE_MANAGED setting pref interface[%d]",
                                pref_iface_type));
                            API_HMC_NWMGR_SetPrefIface(&pref_iface_type);
                        }
#endif
                    }

                    if((sta_status == OK) || (status == OK))
                    {
                        ap_device_handle = g_eng_wifi_device_info[ap_index].device_handle;
                        EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ap_device_handle[%d]",
                            ap_device_handle));
                        ap_status = WIFI_ACCESSPOINT_SetDeviceOperatingMode(ap_device_handle,
                            WIFI_OPERATING_MODE_MASTER);

                        EPGE_DBG(("WIFI_ACCESSPOINT_SetDeviceOperatingMode WIFI_OPERATING_MODE_MASTER ap_status[%d]",
                            ap_status));


                        if(ap_status == OK)
                        {
                            ap_status = HostLocalWifiAP(ap_device_handle, &f_cache_wifi_ap_config_params);
                            EPGE_DBG(("ENGAPIWifiSetAPConfigParams HostLocalWifiAP ap_status = %d",
                                ap_status));
                            if(ap_status == OK)
                            {
                                power_mode = WIFI_POWER_MODE_ON;
                                EPGE_DBG(("WIFI_ACCESSPOINT_SetPowerMode:: Requested Power Mode %d",power_mode));
                                ap_status = WIFI_ACCESSPOINT_SetPowerMode(ap_device_handle, &power_mode);
                                EPGE_DBG(("ENGAPIWifiSetAPConfigParams WIFI_ACCESSPOINT_SetPowerMode ap_status = %u", ap_status));
                                f_wifi_state_ap = WIFI_STATE_AP_BROADCASTING;
                                g_eng_wifi_device_info[sta_index].operating_mode = WIFI_OPERATING_MODE_MANAGED;
                                g_eng_wifi_device_info[ap_index].operating_mode = WIFI_OPERATING_MODE_MASTER;

                                nv_wifi_ap_config_params.apChannel = f_cache_wifi_ap_config_params.ap_channel;
                                memcpy_s((char *)nv_wifi_ap_config_params.apConnectionKey.u.WPA.u.passphrase.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH,
                                    (char *)f_cache_wifi_ap_config_params.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);
                                memcpy_s((char *)nv_wifi_ap_config_params.apSSID,STORAGE_WIFI_MAX_SSID_LENGTH,
                                    (char *)f_cache_wifi_ap_config_params.ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH);

                                ap_status = ENGAPIStorageSetWifiAPConfigParams(&nv_wifi_ap_config_params);
                                EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIStorageSetWifiAPConfigParams ap_status = %u", ap_status));

                                if(ap_status == OK)
                                {
                                    ap_status = APIOfsEnableWifiDeviceAsAccessPoint(g_eng_wifi_device_info[ap_index].device_handle, TRUE);
                                }

                                if(ap_status == OK)
                                {
                                    ap_status = WifiAPGetInterfaceNumber(ap_device_handle,&ap_interfaceno);
                                    EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus WifiAPGetInterfaceNumber ap_interfaceno = %u", (ap_interfaceno+1)));

                                    if(ap_status == OK)
                                    {
                                        ap_interfaceno++;

                                        if(frequency_change_req == TRUE)
                                        {
                                            ap_status = ENGAPIStorageSetWifiAPPreference(&ap_interfaceno);
                                            EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIStorageSetWifiAPPreference ap_status = %u", ap_status));
                                        }

                                        if(ap_status == OK)
                                        {
                                            ap_status = ENGAPIStorageSetWifiAPPowerStatus(&ap_interfaceno);
                                            EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus ENGAPIStorageSetWifiAPPowerStatus ap_status = %u", ap_status));
                                        }
                                    }
                                }
                                status = ap_status;

                                break;
                            }
                        }
                    }

                    status = ERROR;
                }
                while(FALSE);
                break;

            case WIFI_ACCESS_POINT_DISABLE:
                do
                {
                    if(status == OK)
                    {
                        ap_device_handle = g_eng_wifi_device_info[ap_index].device_handle;
                        status = WIFI_ACCESSPOINT_SetPowerMode(ap_device_handle,&power_mode);
                        if(status  == OK)
                        {
                              /*Clean up all state and variables on powering down*/
                            f_wifi_power_state_ap= WIFI_DEVICE_POWER_STATE_NONE;
                            f_is_wifi_device_configured_ap= FALSE;
                            f_wifi_state_ap = WIFI_STATE_IDLE;
                            status = WifiAPSetEnableStatus(ap_device_handle,0x0);
                            f_wifi_ap_config_info.enable = FALSE;
                            break;
                         }
                    }
                    status = ERROR;
                }while(FALSE);
                break;

            default:
                status = ILLEGAL_PARAMETER;
                break;
        }

    }
    else
    {
        /*
          * Configuration Values  requested in UI is same as the values configured.
          * So return OK in this case.
          */
        EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus  No change in param values"));
        status = OK;
    }
    EPGE_DBG(("ENGAPIWifiAccessPointSetOperatingStatus  status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIWifiAccessPointSetOperatingStatus"));
    return status;
}

UBYTE ENGAPIWifiAccessPointGetWifiDeviceHandle(void)
{
    return f_wifi_device_handle_ap;
}

BOOLEAN WIFI_ACCESSPOINT_GetWifiDeviceAttachStatus(void)
{
    return f_wifi_device_attach_status_ap;
}

STATUS WIFI_ACCESSPOINT_GetWifiDeviceCapabilities(_in_ ENG_WIFI_DEVICE_CAPS * device_capability)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIWifiAccessPointGetWifiDeviceCapabilities"));

    if(device_capability != NULL)
    {
        memcpy_s(device_capability,sizeof(ENG_WIFI_DEVICE_CAPS),&f_dev_capabilities_ap,sizeof(ENG_WIFI_DEVICE_CAPS));
        status = OK;
    }

    EPGE_EXIT_DBG(("ENGAPIWifiAccessPointGetWifiDeviceCapabilities"));
    return status;
}

STATUS WIFI_ACCESSPOINT_SetDeviceOperatingMode(_in_ UBYTE device_handle,
_in_ UBYTE operating_mode)
{
    STATUS status = ERROR;

    EPGE_DBG(("WIFI_ACCESSPOINT_SetDeviceOperatingMode device_handle [%d] operating_mode [%d]",
        device_handle, operating_mode));
    if(device_handle != INVALID_WIFI_DEVICE_HANDLE)
    {
        if(operating_mode == WIFI_OPERATING_MODE_MASTER)
        {
            EPGE_DBG(("WIFI_ACCESSPOINT_SetDeviceOperatingMode Configuring WIFI_ACCESSPOINT_ConfigureInterface"));
            status = WIFI_ACCESSPOINT_ReConfigureInterface_AP(device_handle);
        }
        else
        {
            EPGE_DBG(("WIFI_ACCESSPOINT_SetDeviceOperatingMode Configuring WIFI_ReConfigureInterface_STA"));
            status = WIFI_ReConfigureInterface_STA(device_handle);
        }
    }
    EPGE_DBG(("WIFI_ACCESSPOINT_SetDeviceOperatingMode status = %u", status));
    return status;
}

STATUS WIFI_ACCESSPOINT_ReConfigureInterface_AP(_in_ UBYTE device_handle)
{
    STATUS status = OK;
    WIFI_INTERFACE_CONFIG  interface_config = {0};
    UBYTE power_mode = WIFI_POWER_MODE_OFF;

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_ReConfigureInterface_AP"));

    status = APIOfsEnableWifiDeviceAsAccessPoint(device_handle, FALSE);
    if(status == OK)
    {
        status = WIFI_ACCESSPOINT_SetPowerMode(device_handle,&power_mode);
        if(status  == OK)
        {
              /*Clean up all state and variables on detach*/
            f_wifi_device_attach_status_ap= FALSE;
            f_wifi_power_state_ap= WIFI_DEVICE_POWER_STATE_NONE;
            f_is_wifi_device_configured_ap= FALSE;
            f_wifi_state_ap = WIFI_STATE_IDLE;
            memset_s(&f_ap_connection_info_ap,sizeof(ENG_WIFI_CONNECTION_INFO),0x00,sizeof(ENG_WIFI_CONNECTION_INFO));
            f_wifi_device_handle_ap = INVALID_WIFI_DEVICE_HANDLE;
            interface_config.operating_mode = WIFI_OPERATING_MODE_MASTER;
            memset_s(interface_config.regulatory_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH, 0x00, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
            status = WIFI_GetWifiRegulatoryDomain((UBYTE *)&interface_config.regulatory_domain);

            if(status == OK)
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */
            {
                f_wifi_device_handle_ap = device_handle;
                f_wifi_device_attach_status_ap = TRUE;
                status = WIFI_ACCESSPOINT_ConfigureInterface(device_handle, &interface_config);
            }
        }
    }
    EPGE_DBG(("WIFI_ACCESSPOINT_ReConfigureInterface_AP  status = %d", status));
    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_ReConfigureInterface_AP"));
    return status;
}


void WIFI_ACCESSPOINT_Init(void)
{
    STORAGE_WIFI_AP_CONFIG_PARAMS nv_wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_Init"));

    f_wifi_state_ap = WIFI_STATE_AP_IDLE;
    f_wifi_power_state_ap = WIFI_DEVICE_POWER_STATE_NONE;
    f_wifi_device_handle_ap = INVALID_WIFI_DEVICE_HANDLE;
    f_wifi_device_attach_status_ap = FALSE;
    f_is_wifi_device_configured_ap = FALSE;
    f_wifi_in_use_ap = TRUE;
    memset_s(&f_ap_connection_info_ap,sizeof(ENG_WIFI_CONNECTION_INFO),0x00,sizeof(ENG_WIFI_CONNECTION_INFO));
    memset_s(&f_dev_capabilities_ap,sizeof(ENG_WIFI_DEVICE_CAPS),0x00,sizeof(ENG_WIFI_DEVICE_CAPS));
    f_ap_connection_info_ap.wifi_enable = (UBYTE)FALSE;

    ENGAPIStorageGetWifiAPConfigParams(&nv_wifi_ap_config_params);
    f_cache_wifi_ap_config_params.ap_channel = nv_wifi_ap_config_params.apChannel;
    memcpy_s(f_cache_wifi_ap_config_params.ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH,
        nv_wifi_ap_config_params.apSSID,STORAGE_WIFI_MAX_SSID_LENGTH);
    memcpy_s(f_cache_wifi_ap_config_params.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH,
        nv_wifi_ap_config_params.apConnectionKey.u.WPA.u.passphrase.key,
        STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);

    EPGE_DBG(("WIFI_ACCESSPOINT_Init Initialization Complete"));
    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_Init"));
}

STATUS WIFI_ACCESSPOINT_HandleDeviceAttach(_in_ UBYTE device_handle,
    _in_ ENG_WIFI_DEVICE_CAPS *dev_caps)
{
    STATUS status = ERROR;
    STORAGE_WIFI_AP_CONFIG_PARAMS nv_wifi_ap_config_params = {0};
    UBYTE dev_index = 0;
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    UBYTE default_wifi_name[MAX_IFACE_NAME_LENGTH];
    int32_t result = 0;
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br0;
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br1;
#endif

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_HandleDeviceAttach"));

    if((NULL == dev_caps) || (device_handle == INVALID_WIFI_DEVICE_HANDLE))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = APIOfsEnableWifiDeviceAsAccessPoint(device_handle, TRUE);
        if(status == OK)
        {
            /*Caching the wifi device capabilities of the access point*/
            memcpy_s(&f_dev_capabilities_ap,sizeof(ENG_WIFI_DEVICE_CAPS),dev_caps,sizeof(ENG_WIFI_DEVICE_CAPS));
            EPGE_DBG(("WIFI_ACCESSPOINT_HandleDeviceAttach : deviceHndl[%u]", device_handle));
            f_wifi_device_handle_ap = device_handle;
            f_wifi_device_attach_status_ap = TRUE;
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
            /*Verify Accesspoint is part of br0 bridge and add to it*/
            status = WiFiGetDeviceName(device_handle, wifi_name);

            status |= CLIENT_GetBridgeDefaultWifiInterface(default_wifi_name);

            if(status == OK)
            {
                strcmp_s((const char *)wifi_name,MAX_IFACE_NAME_LENGTH,(const char *)default_wifi_name,&result);
                if(result)/*if no match*/
                {
                    bridge_br0.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR0;
                    strcpy_s((char * )bridge_br0.add_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);
                    strcpy_s((char * )bridge_br0.remove_iface_name,MAX_IFACE_NAME_LENGTH,"");
                    bridge_br1.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR1;
                    strcpy_s((char * )bridge_br1.add_iface_name,MAX_IFACE_NAME_LENGTH,"");
                    strcpy_s((char * )bridge_br1.remove_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);

                    status = HmcNwmgrBridgeSwapInterface(&bridge_br0,&bridge_br1);
                }
            }
#endif
            if(WifiAPGetEnableStatus(device_handle) == TRUE)
            {
                EPGE_DBG(("ConfigureAndInitialiseWifiAPDevice with  WIFI_OPERATING_MODE_MASTER"));
                status = ConfigureAndInitialiseWifiAPDevice(device_handle,WIFI_OPERATING_MODE_MASTER);
            }
            else
            {
                /*
                  * Update the WIFI info with disable and also update other default values
                  * The values are read from NVRAM and udate the values of wifi info.
                  */
                f_wifi_ap_config_info.enable = FALSE;
                status = ENGAPIStorageGetWifiAPConfigParams(&nv_wifi_ap_config_params);
                if(status == OK)
                {
                    f_wifi_ap_config_info.ap_channel = nv_wifi_ap_config_params.apChannel;
                    f_wifi_ap_config_info.enable = FALSE;
                    memcpy_s(f_wifi_ap_config_info.ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH,
                    nv_wifi_ap_config_params.apSSID,STORAGE_WIFI_MAX_SSID_LENGTH);
                    memcpy_s(f_wifi_ap_config_info.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH,
                    nv_wifi_ap_config_params.apConnectionKey.u.WPA.u.passphrase.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);
                    for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
                    {
                        if(g_eng_wifi_device_info[dev_index].device_handle == device_handle)
                        {
                            f_wifi_ap_config_info.frequency_band
                                = g_eng_wifi_device_info[dev_index].frequency_band;
                            f_cache_wifi_ap_config_params.frequency_band
                                =   f_wifi_ap_config_info.frequency_band;
                            break;
                        }
                    }
                    EPGE_DBG(("WIFI_ACCESSPOINT_HandleDeviceAttach  enable/disable %d",f_wifi_ap_config_info.enable));
                }
                else
                {
                    EPGE_DBG(("ENGAPIStorageGetWifiAPConfigParams Error in the Fetch"));
                }
            }
        }
    }
    EPGE_DBG(("WIFI_ACCESSPOINT_HandleDeviceAttach  status = %d", status));

    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_HandleDeviceAttach"));
    return status;
}

STATUS WIFI_ACCESSPOINT_HandleDeviceDetach(_in_ UBYTE device_handle)
{
    STATUS status = ERROR;
    UBYTE power_mode = WIFI_POWER_MODE_OFF;

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_HandleDeviceDetach"));

    if(f_wifi_device_handle_ap != device_handle)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = APIOfsEnableWifiDeviceAsAccessPoint(device_handle, FALSE);
        if(status == OK)
        {
            status = WIFI_ACCESSPOINT_SetPowerMode(device_handle,&power_mode);
            if(status  == OK)
            {
                /*Clean up all state and variables on detach*/
                f_wifi_device_attach_status_ap= FALSE;
                f_wifi_power_state_ap= WIFI_DEVICE_POWER_STATE_NONE;
                f_is_wifi_device_configured_ap= FALSE;
                f_wifi_state_ap = WIFI_STATE_IDLE;
                memset_s(&f_ap_connection_info_ap,sizeof(ENG_WIFI_CONNECTION_INFO),0x00,sizeof(ENG_WIFI_CONNECTION_INFO));
                memset_s(&f_dev_capabilities_ap,sizeof(WIFI_DEVICE_CAPS),0x00,sizeof(WIFI_DEVICE_CAPS));
                f_wifi_device_handle_ap = INVALID_WIFI_DEVICE_HANDLE;
            }
        }
    }
    EPGE_DBG(("WIFI_ACCESSPOINT_HandleDeviceDetach calling  WIFI_ACCESSPOINT_HandleDeviceDetach %d",
        status));

    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_HandleDeviceDetach"));
    return status;
}

BOOLEAN WIFI_ACCESSPOINT_IsPreferredInterfaceMaster(_in_ UBYTE device_handle)
{
    BOOLEAN bool_var = FALSE;
    STATUS status = ERROR;
    UBYTE ap_interfaceno=0;
    UBYTE wifi_ap_prefval=0;

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_IsPreferredInterfaceMaster"));

    status = WifiAPGetInterfaceNumber(device_handle,&ap_interfaceno);
    if(status == OK)
    {
        status = ENGAPIStorageGetWifiAPPreference(&wifi_ap_prefval);
        if(status == OK)
        {
            bool_var = ((wifi_ap_prefval >> ap_interfaceno) & 0x01) ? TRUE : FALSE;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetWifiAPPreference status = %d wifi_ap_prefval = %d ap_interfaceno=%d",
        status,wifi_ap_prefval,ap_interfaceno));

    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_IsPreferredInterfaceMaster"));
    return bool_var;
}

STATUS WIFI_ACCESSPOINT_SetPowerMode(_in_ UBYTE device_handle,
    _in_ UBYTE *power_state)
{
    STATUS status = ERROR;
    UBYTE error_flag = FALSE;
    WIFI_SET_PARAM  wifi_set_param = {0};

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_SetPowerMode"));

    if ((power_state != NULL) && (f_wifi_device_handle_ap == device_handle) &&
        (f_wifi_power_state_ap != *power_state))
    {
        switch(*power_state)
        {
            case WIFI_POWER_MODE_OFF:
                EPGE_DBG(("WIFI_ACCESSPOINT_SetPowerMode:: Requested Power State is OFF"));
                if(f_wifi_state_ap== WIFI_STATE_AP_REGISTERING)
                {
                    /*
                      * Cancel Registration needs to be done and then the Power needs to be turned
                      * off. As the cancelling is taken care as part of wps handling.requirement.
                      * It is not turned off.
                      */
                    error_flag = TRUE;
                }
                break;

            case WIFI_POWER_MODE_ON:
                EPGE_DBG(("WIFI_ACCESSPOINT_SetPowerMode:: Requested Power State is ON"));
                if((f_is_wifi_device_configured_ap != TRUE) || (f_wifi_state_ap != WIFI_STATE_AP_IDLE))
                {
                    error_flag = TRUE;
                }
                break;

            default:
                EPGE_DBG(("WIFI_ACCESSPOINT_SetPowerMode:: Requested Power State is Error"));
                error_flag = TRUE;
                break;
        }
        if(error_flag != TRUE)
        {
            wifi_set_param.power_state = power_state;
            status = APIWifiSetParam(device_handle, WIFI_SET_PARAM_POWER_MODE, &wifi_set_param);
            EPGE_DBG(("APIWifiSetParam status %d power_state = %d", status, *power_state));
            if (OK == status)
            {
                f_wifi_power_state_ap= *power_state;
                f_is_wifi_device_configured_ap = (UBYTE) ((WIFI_POWER_MODE_ON == f_wifi_power_state_ap)?TRUE:FALSE);
                f_ap_connection_info_ap.wifi_enable= (UBYTE)((WIFI_POWER_MODE_ON == f_wifi_power_state_ap)?TRUE:FALSE);
            }
        }
    }
    else
    {
        EPGE_DBG(("WIFI_ACCESSPOINT_SetPowerMode Previous state is same, gracefully handled"));
        status = OK;
    }

    EPGE_DBG(("WIFI_ACCESSPOINT_SetPowerMode:: f_wifi_power_state [%d] return status %d",
            f_wifi_power_state_ap, status));

    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_SetPowerMode"));
    return status;
}

STATUS WIFI_ACCESSPOINT_ConfigureInterface(_in_ UBYTE device_handle,
    _in_ WIFI_INTERFACE_CONFIG * interface_config)
{
    STATUS status = ERROR;
    WIFI_SET_PARAM wifi_set_param = { 0 };

    EPGE_ENTRY_DBG(("WIFI_ACCESSPOINT_ConfigureInterface"));

    EPGE_DBG(("WIFI_ACCESSPOINT_ConfigureInterface::device_handle %u", device_handle));
    if ((NULL == interface_config) || (f_wifi_device_handle_ap  != device_handle))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        if((f_is_wifi_device_configured_ap == TRUE) &&
            (f_ap_connection_info_ap.operating_mode == interface_config->operating_mode))
        {
            /*
              * If the device is already configured and trying to reconfigure the same device then return Success.
              */
            status= OK;
        }
        else
        {
            /*
              * If the device is not already configured, then check the operating mode is Master and configure the device.
              * Interface needs to be configured first and then the AP needs to be configured.
              */
            if(interface_config->operating_mode == WIFI_OPERATING_MODE_MASTER)
            {
                wifi_set_param.interface_config = interface_config;
                status = APIWifiSetParam(device_handle, WIFI_SET_PARAM_INTERFACE_CONFIGURATION,
                                    &wifi_set_param);
                EPGE_DBG(("APIWifiSetParam::wifi_set_param.interface_config.operating_mode [%d] status %d",
                    wifi_set_param.interface_config->operating_mode, status));
                if (OK == status)
                {
                    f_is_wifi_device_configured_ap= TRUE;
                    f_ap_connection_info_ap.operating_mode = interface_config->operating_mode;
                }
            }
        }
    }
    EPGE_DBG(("WIFI_ACCESSPOINT_ConfigureInterface::f_ap_connection_info.operating_mode [%d] status %d",
        f_ap_connection_info_ap.operating_mode, status));

    EPGE_EXIT_DBG(("WIFI_ACCESSPOINT_ConfigureInterface"));
    return status;
}

static BOOLEAN WifiAPGetEnableStatus(_in_ UBYTE device_handle)
{
    BOOLEAN bool_var = FALSE;
    STATUS status = 0;
    UBYTE ap_interfaceno=0;
    UBYTE wifi_ap_power=0;

    status = WifiAPGetInterfaceNumber(device_handle,&ap_interfaceno);
    if(status == OK)
    {
        EPGE_DBG(("WifiAPGetEnableStatus ap_interfaceno = %d", ap_interfaceno));
        status = ENGAPIStorageGetWifiAPPowerStatus(&wifi_ap_power);
        if(status == OK)
        {
            /*
             * The Lower Nibble is used for the Interface Number and the Higher Nibble for the
             * Enable/Disable status.
             * Eg: 0001 0001 --> wlan0 is preferred interface and wlan0 is enabled
             *      0000 0010 --> wlan1 is preferred interface and wlan1 is disabled
             *      0100 0100 --> wlan2 is preferred interface and wlan2 is enabled
             */
            bool_var = ((wifi_ap_power >> ap_interfaceno) & 0x01) ? TRUE : FALSE;
        }
    }
    EPGE_DBG(("WifiAPGetEnableStatus bool_var is %d",bool_var));
    return bool_var;
}

static STATUS WifiAPSetEnableStatus(_in_ UBYTE device_handle,
    _in_ UBYTE en_dis_status)
{
    STATUS status = 0;
    UBYTE ap_interfaceno=0;
    UBYTE wifi_ap_power=0;

    status = WifiAPGetInterfaceNumber(device_handle,&ap_interfaceno);
    if(status == OK)
    {
        EPGE_DBG(("WifiAPSetEnableStatus ap_interfaceno = %d", ap_interfaceno));
        status = ENGAPIStorageGetWifiAPPowerStatus(&wifi_ap_power);
        if(status == OK)
        {
            /*
             * The Lower Nibble is used for the Interface Number and the Higher Nibble for the
             * Enable/Disable status.
             * Eg: 0001 0001 --> wlan0 is preferred interface and wlan0 is enabled
             *      0000 0010 --> wlan1 is preferred interface and wlan1 is disabled
             *      0100 0100 --> wlan2 is preferred interface and wlan2 is enabled
             */
            wifi_ap_power = (en_dis_status << ap_interfaceno) & wifi_ap_power;
            status = ENGAPIStorageSetWifiAPPowerStatus(&wifi_ap_power);
        }
    }
    EPGE_DBG(("WifiAPSetEnableStatus status is %d",status));
    return status;
}

static STATUS WifiAPGetInterfaceNumber(_in_ UBYTE device_handle,
    _out_ UBYTE *interface_number)
{
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    STATUS status = ERROR;
    WIFI_INTERFACE_DETAILS wifi_interface_details ={0};

    if((device_handle != INVALID_WIFI_DEVICE_HANDLE) && (interface_number != NULL))
   {
        memset_s(wifi_name,MAX_IFACE_NAME_LENGTH, 0x00,MAX_IFACE_NAME_LENGTH);
        status = WiFiGetDeviceName(device_handle, wifi_name);
        if(status == OK)
        {
            status = CLIENT_GetWifiInterfaceDetails(wifi_name,&wifi_interface_details);
            if(status == OK)
            {
               *interface_number = wifi_interface_details.interface_number;
            }
        }
    }
    EPGE_DBG(("WifiAPGetInterfaceNumber interface_number = %d status = %d",
        *interface_number,status));
    return status;
}

static STATUS ConfigureAndInitialiseWifiAPDevice(_in_ UBYTE device_handle,
    _in_ UBYTE operating_mode)
{
    STATUS status = ERROR;
    WIFI_INTERFACE_CONFIG interface_config = {0};
    UBYTE power_mode = WIFI_POWER_MODE_ON;
    STORAGE_WIFI_AP_CONFIG_PARAMS nv_wifi_ap_config_params = {0};
    ENG_WIFI_AP_CONFIG_PARAMS ap_config_params = {0};

    status = ENGAPIStorageGetWifiAPConfigParams(&nv_wifi_ap_config_params);
    if(status == OK)
    {
        memcpy_s(ap_config_params.ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH,
            nv_wifi_ap_config_params.apSSID,STORAGE_WIFI_MAX_SSID_LENGTH);
        ap_config_params.ap_channel = nv_wifi_ap_config_params.apChannel;
        memcpy_s(ap_config_params.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH,
            nv_wifi_ap_config_params.apConnectionKey.u.WPA.u.passphrase.key,
            STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);
    }
    memset_s(interface_config.regulatory_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH, 0x00, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);

#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
    if(OK == WIFI_GetWifiRegulatoryDomain((UBYTE *)&interface_config.regulatory_domain))
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */
   {
        EPGE_DBG(("ConfigureAndInitialiseWifiAPDevice:: Requested operating mode %d",operating_mode));
        interface_config.operating_mode = operating_mode;
        if (OK == WIFI_ACCESSPOINT_ConfigureInterface(device_handle, &interface_config))
        {
            EPGE_DBG(("ConfigureAndInitialiseWifiAPDevice:: device_handle %d",device_handle));
            status = HostLocalWifiAP(device_handle,&ap_config_params);
            if(status == OK)
            {
                status = WIFI_ACCESSPOINT_SetPowerMode(device_handle, &power_mode);
                f_wifi_state_ap= WIFI_STATE_AP_BROADCASTING;
            }
        }
    }
    EPGE_DBG(("ConfigureAndInitialiseWifiAPDevice  status = %d",status));
    return status;
}

static STATUS HostLocalWifiAP(_in_ UBYTE device_handle,_in_ ENG_WIFI_AP_CONFIG_PARAMS *ap_config_params)
{
    WIFI_AP_CONFIG_PARAMS wifi_ap_config_params = {0};
    STORAGE_WIFI_AP_CONFIG_PARAMS nv_wifi_ap_config_params = {0};
    WIFI_OPERATION_PARAM wifi_op_param = {0, };
    STATUS  status = ERROR;
    UBYTE dev_index = 0;
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    WIFI_INTERFACE_DETAILS wifi_interface_details ={0};

    EPGE_DBG((" WIFI Engine HostLocalWifiAP device_handle = %d", device_handle));
    if(f_wifi_device_handle_ap != device_handle)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = WiFiGetDeviceName(device_handle, wifi_name);

        EPGE_DBG(("WiFiGetDeviceName status = %d",status));

        if(status == OK)
        {
            status = CLIENT_GetWifiInterfaceDetails(wifi_name,&wifi_interface_details);
            if(status == OK)
            {
                wifi_ap_config_params.apStandard = wifi_interface_details.transmission_type;
            }
            else
            {
                EPGE_ERROR_DBG(("CLIENT_GetWifiInterfaceDetails is failed status = %d",status));
                wifi_ap_config_params.apStandard = nv_wifi_ap_config_params.apStandard;
            }
        }

        /*Get access point configuration from NVRAM*/
        status = ENGAPIStorageGetWifiAPConfigParams(&nv_wifi_ap_config_params);
        if(status == OK)
        {
            memcpy_s(wifi_ap_config_params.apSSID,STORAGE_WIFI_MAX_SSID_LENGTH,
                ap_config_params->ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH);
            wifi_ap_config_params.apChannel
                = ap_config_params->ap_channel;
            wifi_ap_config_params.apBroadcastSSID
                = nv_wifi_ap_config_params.apBroadcastSSID;
            wifi_ap_config_params.apEncryption.encryptionType
                = nv_wifi_ap_config_params.apEncryption.encryptionType;
            wifi_ap_config_params.apEncryption.groupCiphers
                = nv_wifi_ap_config_params.apEncryption.groupCiphers;
            wifi_ap_config_params.apEncryption.pairwiseCiphers
                = nv_wifi_ap_config_params.apEncryption.pairwiseCiphers;
            wifi_ap_config_params.apEncryption.authenticationSuite
                = nv_wifi_ap_config_params.apEncryption.authenticationSuite;
            wifi_ap_config_params.apConnectionKey.encryptionType
                = nv_wifi_ap_config_params.apConnectionKey.encryptionType;
            wifi_ap_config_params.apConnectionKey.u.WPA.isAscii
                = nv_wifi_ap_config_params.apConnectionKey.u.WPA.isAscii;
            memcpy_s(wifi_ap_config_params.apConnectionKey.u.WPA.u.passphrase.key,
                STORAGE_WIFI_WPA_ASCII_KEY_LENGTH,ap_config_params->key,
                STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);
            wifi_ap_config_params.apConnectionKey.u.WPA.u.passphrase.length
                = strlen((const char *)ap_config_params->key);
            wifi_ap_config_params.apWPSConfig.wpsConfigMethods
                = nv_wifi_ap_config_params.apWPSConfig.wpsConfigMethods;
            wifi_ap_config_params.apWPSConfig.wpsState
                = nv_wifi_ap_config_params.apWPSConfig.wpsState;
            wifi_ap_config_params.apWPSConfig.isAPLocked
                = nv_wifi_ap_config_params.apWPSConfig.isAPLocked;
            memcpy_s(wifi_ap_config_params.apWPSConfig.UUID,STORAGE_WIFI_UUID_LENGTH,
                f_dev_capabilities_ap.uuid,WIFI_UUID_MAX_LENGTH);
            memcpy_s(wifi_ap_config_params.apWPSConfig.deviceName,
                STORAGE_WIFI_AP_DEVICE_NAME_LENGHT,nv_wifi_ap_config_params.apWPSConfig.deviceName,
                STORAGE_WIFI_AP_DEVICE_NAME_LENGHT);
            memcpy_s(wifi_ap_config_params.apWPSConfig.apPin,
                STORAGE_WIFI_WPS_MAX_DEVICE_PWD_LENGTH,
                nv_wifi_ap_config_params.apWPSConfig.apPin,STORAGE_WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
            wifi_ap_config_params.apWPSConfig.apPinLength =
                nv_wifi_ap_config_params.apWPSConfig.apPinLength;
            EPGE_DBG((" WIFI Engine HostLocalWifiAP wifi_ap_config_params.apStandard = %d",
                wifi_ap_config_params.apStandard));
            EPGE_DBG((" WIFI Engine HostLocalWifiAP wifi_ap_config_params.apChannel = %d",
                wifi_ap_config_params.apChannel));
            EPGE_DBG((" WIFI Engine HostLocalWifiAP wifi_ap_config_params.apSSID  = %s",
                wifi_ap_config_params.apSSID ));
            EPGE_DBG((" WIFI Engine HostLocalWifiAP wifi_ap_config_params.apBroadcastSSID = %d",
                wifi_ap_config_params.apBroadcastSSID));
            EPGE_DBG((" WIFI Engine HostLocalWifiAP wifi_ap_config_params.apEncryption.encryptionType = %d",
                wifi_ap_config_params.apEncryption.encryptionType));
            wifi_op_param.ap_config_params = &wifi_ap_config_params;
            status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_CONFIGURE_ACCESS_POINT, &wifi_op_param);
            if(status == OK)
            {
                f_wifi_ap_config_info.ap_channel = ap_config_params->ap_channel;
                f_wifi_ap_config_info.enable = TRUE;
                memcpy_s(f_wifi_ap_config_info.ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH,
                    ap_config_params->ap_ssid,STORAGE_WIFI_MAX_SSID_LENGTH);
                memcpy_s(f_wifi_ap_config_info.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH,
                    ap_config_params->key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);
                for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
                {
                    if(g_eng_wifi_device_info[dev_index].device_handle == device_handle)
                    {
                        f_wifi_ap_config_info.frequency_band
                            = g_eng_wifi_device_info[dev_index].frequency_band;
                        g_eng_wifi_device_info[dev_index].operating_mode
                            = WIFI_OPERATING_MODE_MASTER;
                        break;
                    }
                }
                EPGE_DBG(("HostLocalWifiAP ap_ssid [%s] key [%s] freBand [%d] chnl [%d] stat [%d]",
                    f_wifi_ap_config_info.ap_ssid,f_wifi_ap_config_info.key,
                    f_wifi_ap_config_info.frequency_band,f_wifi_ap_config_info.ap_channel,
                    f_wifi_ap_config_info.enable));
            }
        }
    }
    EPGE_DBG(("HostLocalWifiAP  status = %d",status));
    return status;
}

static BOOLEAN WifiAPConfigurationValueChangeRequested(
    WIFI_ACCESS_POINT_OPERATING_STATUS wifi_ap_operating_status)
{
    BOOLEAN bool_var = FALSE;
    WIFI_AP_CONFIG_INFO  params_info;
    int32_t memdiff = 0;

    memset_s(&params_info,sizeof(WIFI_AP_CONFIG_INFO),0x00,sizeof(WIFI_AP_CONFIG_INFO));
    memcpy_s(params_info.ap_ssid,WIFI_MAX_SSID_LENGTH,
        f_cache_wifi_ap_config_params.ap_ssid, WIFI_MAX_SSID_LENGTH);
    memcpy_s(params_info.key,WIFI_WPA_ASCII_KEY_MAX_LENGTH,
        f_cache_wifi_ap_config_params.key,WIFI_WPA_ASCII_KEY_MAX_LENGTH);
    params_info.frequency_band= f_cache_wifi_ap_config_params.frequency_band;
    params_info.ap_channel= f_cache_wifi_ap_config_params.ap_channel;
    params_info.enable = wifi_ap_operating_status;

    memcmp_s(&params_info, sizeof(WIFI_AP_CONFIG_INFO),&f_wifi_ap_config_info,
        sizeof(WIFI_AP_CONFIG_INFO),&memdiff);

    bool_var = (memdiff == 0) ? FALSE : TRUE;
    EPGE_DBG(("WifiAPConfigurationValueChangeRequested bool_var = %d",bool_var));
    return bool_var;
}

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static STATUS VerifyAndAddWifiInterfacetoBridge(_in_ UBYTE* wifi_name,_in_ UBYTE dev_inx, _in_ UBYTE operating_mode, _in_ HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br0, _in_  HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br1)
{
    STATUS  status = ERROR;
    PERSISTENT_RETURNPATH_CONFIG ret_path_config = {0};
    HMC_NWMGR_STATE nwmgr_state = HMC_NWMGR_STATE_UNDEFINED;

    EPGE_ENTRY_DBG(("VerifyAndAddWifiInterfacetoBridge"));

    if((wifi_name != NULL) && (bridge_br0 != NULL) && (bridge_br1 != NULL))
    {
        /*Get the preferred interface*/
        if(ENGAPIStorageGetReturnPathConfiguration(&ret_path_config) == OK)
        {
            nwmgr_state = ENGAPIHmcNwmgrGetState();

            EPGE_DBG(("VerifyAndAddWifiInterfacetoBridge  wifi_name = %s nwmgr_state=[%d]",wifi_name,nwmgr_state));

            if((ret_path_config.device_type  == ETHERNET_DEV) || (nwmgr_state == HMC_NWMGR_STATE_OFFLINE) || (nwmgr_state == HMC_NWMGR_STATE_UNDEFINED))
            {
                /*
                If the Preferred interface is Ethernet Add AP to BR0, STA to BR1
                */

                if(operating_mode == WIFI_OPERATING_MODE_MANAGED)
                {

                    EPGE_DBG(("VerifyAndAddWifiInterfacetoBridge Preferred Interface ETHERNET WIFI MODE - MANAGED"));
                    /*Add interface to Bridge br0 for swapping*/

                    strcpy_s((char * )bridge_br1->remove_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);
                    strcpy_s((char * )bridge_br0->add_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);

                }
                else
                {
                    EPGE_DBG(("VerifyAndAddWifiInterfacetoBridge Preferred Interface ETHERNET WIFI MODE - ACCESSPOINT"));

                    /*Add AP interface to Bridge br1 for swapping*/
                    strcpy_s((char * )bridge_br0->remove_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);
                    strcpy_s((char * )bridge_br1->add_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);
                }
                status = OK;

            }

        }
        else
        {
            EPGE_ERROR_DBG(("VerifyAndAddWifiInterfacetoBridge ENGAPIStorageGetReturnPathConfiguration ERROR status = %d",status));
        }
    }
    return status;
}

#endif

static BOOLEAN WifiAPMasterModeFreqChangeRequested(
    _in_ UBYTE frequency_band)
{
    BOOLEAN bool_var = FALSE;
    UBYTE dev_index = 0;

    /*
      * Check the Current operating mode and if it is master and check it's freq is requested
      * for change.
      */
    for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
    {
        if(g_eng_wifi_device_info[dev_index].operating_mode == WIFI_OPERATING_MODE_MASTER)
        {
            bool_var = (frequency_band == g_eng_wifi_device_info[dev_index].frequency_band)?FALSE:TRUE;
            break;
        }
    }
    EPGE_DBG(("WifiAPMasterModeFreqChangeRequested bool_var = %d",bool_var));
    return bool_var;
}

static STATUS WifiAPGetMatchedFreq_AccessPoint_STAIndexToChange(
    _in_ UBYTE frequency_band, _out_ UBYTE *ap_inx, _out_ UBYTE *sta_inx)
{
    STATUS  status = ERROR;
    UBYTE dev_index = 0;
    STATUS  ap_status = ERROR;
    STATUS  sta_status = ERROR;

    if(ap_inx != NULL && sta_inx != NULL)
    {
        for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
        {
            if((frequency_band == g_eng_wifi_device_info[dev_index].frequency_band) &&
                (g_eng_wifi_device_info[dev_index].operating_mode != WIFI_OPERATING_MODE_MASTER))
            {
                *ap_inx = dev_index;
                ap_status = OK;
            }
            if(g_eng_wifi_device_info[dev_index].operating_mode != WIFI_OPERATING_MODE_MANAGED)
            {
                *sta_inx = dev_index;
                sta_status = OK;
            }
        }
        status = ((sta_status == OK) && (ap_status == OK))? OK : ERROR;
    }
    EPGE_DBG(("WifiAPGetMatchedFreq_AccessPoint_STAIndexToChange sts=%d  apix=%d staix=%d",
        status,*ap_inx,*sta_inx));
    return status;
}

static STATUS WifiAPGetCurrentAccessPoint_STAIndex( _out_ UBYTE *ap_inx,
    _out_ UBYTE *sta_inx)
{
    STATUS  status = ERROR;
    UBYTE dev_index = 0;
    STATUS  ap_status = ERROR;
    STATUS  sta_status = ERROR;

    if(ap_inx != NULL && sta_inx != NULL)
    {
        for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
        {
            if(g_eng_wifi_device_info[dev_index].operating_mode == WIFI_OPERATING_MODE_MASTER)
            {
                *ap_inx = dev_index;
                ap_status = OK;
            }
            if(g_eng_wifi_device_info[dev_index].operating_mode == WIFI_OPERATING_MODE_MANAGED)
            {
                *sta_inx = dev_index;
                sta_status = OK;
            }
        }
        status = ((sta_status == OK) && (ap_status == OK))? OK : ERROR;
    }
    EPGE_DBG(("WifiAPGetCurrentAccessPoint_STAIndex status = %d  ap_inx = %d sta_inx = %d",
        status,*ap_inx,*sta_inx));
    return status;
}

