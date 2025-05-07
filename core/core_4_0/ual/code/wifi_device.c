/*****************************************************************************
*  Copyright (c) 2011  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Wifi device layer
*  File Name           : wifi_device.c
*  Author              : Goutam Hegde
*  Originated          : 12 Dec 2011
*
*  Description         : Wifi device configuration.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.5  $$Author:   goutamh  $$Date:   Dec 12 2011 15:00:28  $
*
******************************************************************************/

#ifdef ENABLE_WIFI_SUPPORT
/*lint -e10 -e19 -e49 -e601 -e607 -e652 -e129 -e101 -e132 -e129 -e612*/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"

/*HDI Includes */
#include "hdicore.h"
#include "hditype.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "apixdbg.h"
#include "apievent.h"
#include "nwtype.h"
#include "nwapi.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

/* Intermodule includes */
#include "osw_iface.h"
#include "osw_pnp.h"
#include "osw_wifi.h"
#include "coretask.h"
#include "coredbg.h"
#include "ipevent.h"

/* Intramodule includes */
#include "wifi_device.h"

static BOOLEAN g_mesh_roaming_enabled = FALSE;
/*lint +e10 +e19 +e49 +e601 +e607 +e652 +e129 +e101 +e132 +e129 +e612*/
#ifdef WIFI_DEFER_RESET
extern void WifiResetConfiguration(USHORT device_no);
#endif
/******************************************************************************
 *
 *  Function Name : wifiGetDeviceCapability
 *  Description   : Get wifi device capabilities corresponds to device name given
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_DEVICE_CAPS *wifi_capabilities
 *                  pointer to structure in which pnp_wifi_dev_caps info will be
 *                  filled.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetDeviceCapability(UBYTE *wifi_name, WIFI_DEVICE_CAPS *wifi_capabilities)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_DEVICE_CAPS pnp_wifi_dev_caps;
    OSWIfName wifi_interface_name;
    NW_IFACE_NAME nw_iface_name = {0,0,0,0,0,0};
    NW_HW_ADDR nw_mac_address = {0};

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetDeviceCapability","wifi_name is NULL"));
            break;
        }

        if(NULL == wifi_capabilities)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetDeviceCapability","capabilities is NULL"));
            break;
        }

        memset(&pnp_wifi_dev_caps, 0, sizeof(OSW_PNP_WIFI_DEVICE_CAPS));
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "wifi_interface_name = %s",wifi_interface_name));

        /* Get the device capabilities from the shim */
        ret_status = OSW_WifiGetDeviceCapability(wifi_interface_name, &pnp_wifi_dev_caps);

        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetDeviceCapability",
                   "OSW_WifiGetDeviceCapability is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "operating_modes = %d, wpsConfigMethods = %d, features = %x",
            pnp_wifi_dev_caps.operatingModes,
            pnp_wifi_dev_caps.wpsConfigMethods,
            pnp_wifi_dev_caps.features));

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "estimatedConnectTime = %ld, estimatedScanTime = %ld",
            pnp_wifi_dev_caps.estimatedConnectTime,
            pnp_wifi_dev_caps.estimatedScanTime));

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "UUID [%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x]",
            pnp_wifi_dev_caps.UUID[0],pnp_wifi_dev_caps.UUID[1],
            pnp_wifi_dev_caps.UUID[2],pnp_wifi_dev_caps.UUID[3],
            pnp_wifi_dev_caps.UUID[4],pnp_wifi_dev_caps.UUID[5],
            pnp_wifi_dev_caps.UUID[6],pnp_wifi_dev_caps.UUID[7],
            pnp_wifi_dev_caps.UUID[8],pnp_wifi_dev_caps.UUID[9],
            pnp_wifi_dev_caps.UUID[10],pnp_wifi_dev_caps.UUID[11],
            pnp_wifi_dev_caps.UUID[12],pnp_wifi_dev_caps.UUID[13],
            pnp_wifi_dev_caps.UUID[14],pnp_wifi_dev_caps.UUID[15]));

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "wifiStandards = 0x%x, encryptionTypes = 0x%x, frequencyBands = 0x%x",
            pnp_wifi_dev_caps.wifiStandards,
            pnp_wifi_dev_caps.encryptionTypes,
            pnp_wifi_dev_caps.frequencyBands));

        memcpy(nw_iface_name,wifi_name,NW_IFACE_NAMESIZE);
        ret_status = (STATUS)NWGetIfaceHWAddr(nw_iface_name, &nw_mac_address);
        if(NOT_OK == ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUSBDeviceAttachInfo",
                "NWGetIfaceHWAddr status = %d",ret_status));
            /*break;*/     /* ULive01266653 :On Wenzhou the drivers are not present at boot-up,
                                      so the wifi device is not detected, and the call fails.  */
            ret_status = OSW_OK;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "addressType = %d",nw_mac_address.addressType));

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability",
            "mac_address [%x:%x:%x:%x:%x:%x]",nw_mac_address.address.ethernet[0],
            nw_mac_address.address.ethernet[1],nw_mac_address.address.ethernet[2],
            nw_mac_address.address.ethernet[3],nw_mac_address.address.ethernet[4],
            nw_mac_address.address.ethernet[5]));

        /* store all the information into structure variable that are given by shim */
        wifi_capabilities->operating_modes        = pnp_wifi_dev_caps.operatingModes;
        wifi_capabilities->wps_config_methods     = pnp_wifi_dev_caps.wpsConfigMethods;
        wifi_capabilities->features               = pnp_wifi_dev_caps.features;
        wifi_capabilities->estimated_connect_time = pnp_wifi_dev_caps.estimatedConnectTime;
        wifi_capabilities->estimated_scan_time    = pnp_wifi_dev_caps.estimatedScanTime;

#ifdef FEATURE_WIFI_AP_SUPPORT
        wifi_capabilities->frequencyBands = pnp_wifi_dev_caps.frequencyBands;
#endif
        memcpy(wifi_capabilities->mac_address,nw_mac_address.address.ethernet,WIFI_MAC_ADDR_MAX_LENGTH);
        memcpy((wifi_capabilities->uuid), pnp_wifi_dev_caps.UUID, WIFI_UUID_MAX_LENGTH);
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetDeviceCapability","exit","Status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiGetNumScanResultEntries
 *  Description   : used to Get number of scan results entries
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : ULONG *num_scan_entries
 *                  pointer to num_scan_entries.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetNumScanResultEntries(UBYTE *wifi_name, ULONG *num_scan_entries)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetNumScanResultEntries","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetNumScanResultEntries","wifi_name is NULL"));
            break;
        }

        if(NULL == num_scan_entries)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetNumScanResultEntries","num_scan_entries is NULL"));
            break;
        }

        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetNumScanResultEntries",
            "wifi_interface_name = %s",wifi_interface_name));

        /* Get the num_scan_result_entries from the shim */
        ret_status = OSW_WifiGetNumScanResultEntries(wifi_interface_name, num_scan_entries);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetNumScanResultEntries",
                "OSW_WifiGetNumScanResultEntries is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetNumScanResultEntries",
            "num_scan_entries = %d",*num_scan_entries));

    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetNumScanResultEntries","exit"," status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiGetScanResults
 *  Description   : used to Get scan result information
 *  Input Params  : UBYTE *wifi_name
 *                  ULONG ap_info_index
 *  Output Params : WIFI_SCAN_INFO_EX *scan_informations
 *                  pointer to scan_info. In which scan info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetScanResults(UBYTE *wifi_name, ULONG ap_info_index, WIFI_AP_SCAN_INFO_EX *scan_informations)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_SCAN_INFO pnp_wifi_scan_info;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetScanResults","wifi_name is NULL"));
            break;
        }

        if(NULL == scan_informations)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetScanResults","scan_informations is NULL"));
            break;
        }

        memset(&pnp_wifi_scan_info, 0, sizeof(OSW_PNP_WIFI_SCAN_INFO));

        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
            "wifi_interface_name = %s, ap_info_index = %d",wifi_interface_name, ap_info_index));

        /* Get the scan result from the shim, here*/
        ret_status = OSW_WifiGetScanResults(wifi_interface_name, ap_info_index, &pnp_wifi_scan_info);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetScanResults",
                "OSW_WifiGetScanResults is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
            "SSID = %s, MAC_ADDR = [%x:%x:%x:%x:%x:%x]",
            pnp_wifi_scan_info.AP.SSID,
            pnp_wifi_scan_info.AP.BSSID[0],
            pnp_wifi_scan_info.AP.BSSID[1],
            pnp_wifi_scan_info.AP.BSSID[2],
            pnp_wifi_scan_info.AP.BSSID[3],
            pnp_wifi_scan_info.AP.BSSID[4],
            pnp_wifi_scan_info.AP.BSSID[5]));

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
            "primaryCh = %d, standards = %d, operatingMode = %d, rxSignalLevel = %d, hasWpsInfo = %d, encryptionType = [%d, %d, %d]",
            pnp_wifi_scan_info.APInfo.primaryChannel,
            pnp_wifi_scan_info.APInfo.standards,
            pnp_wifi_scan_info.APInfo.operatingMode,
            pnp_wifi_scan_info.APInfo.rxSignalLevel,
            pnp_wifi_scan_info.APInfo.hasWpsInfo,
            pnp_wifi_scan_info.APInfo.encryptions[0].encryptionType,
            pnp_wifi_scan_info.APInfo.encryptions[1].encryptionType,
            pnp_wifi_scan_info.APInfo.encryptions[2].encryptionType));

		if(pnp_wifi_scan_info.APInfo.encryptions[0].encryptionType == (WIFI_ENCRYPTION_WPA | WIFI_ENCRYPTION_WPA2))
			pnp_wifi_scan_info.APInfo.encryptions[0].encryptionType = WIFI_ENCRYPTION_WPA2_MIXED;
        /* store the scan result info into structure */
        memcpy((scan_informations->ap.access_point_name), pnp_wifi_scan_info.AP.SSID, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy((scan_informations->ap.mac_address), pnp_wifi_scan_info.AP.BSSID, WIFI_MAC_ADDR_MAX_LENGTH);
        /* CQ1460585: Added for retrieving the primary channel number used by the wifi device. */
        scan_informations->ap_info_ex.primary_channel = pnp_wifi_scan_info.APInfo.primaryChannel;
        scan_informations->ap_info_ex.standards = pnp_wifi_scan_info.APInfo.standards;
        scan_informations->ap_info_ex.operating_mode = pnp_wifi_scan_info.APInfo.operatingMode;
        scan_informations->ap_info_ex.rx_signal_strength = pnp_wifi_scan_info.APInfo.rxSignalLevel;
        scan_informations->ap_info_ex.valid_wps_info = pnp_wifi_scan_info.APInfo.hasWpsInfo;
        memcpy((scan_informations->ap_info_ex.encryptions), pnp_wifi_scan_info.APInfo.encryptions, (WIFI_MAX_NUMBER_ENCRYPTIONS * sizeof(OSW_PNP_WIFI_ENCRYPTION)));

        memcpy((scan_informations->ap_info_ex.regulatory_domain), pnp_wifi_scan_info.APInfo.regulatoryDomain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);

        switch(pnp_wifi_scan_info.APInfo.wpsInfo.wpsState)
        {
            case OSW_USB_WIFI_WPS_STATE_DISABLED:
                scan_informations->ap_info_ex.wps_info.wps_state = WIFI_WPS_STATE_DISABLED;
                break;

            case OSW_USB_WIFI_WPS_STATE_NOT_CONFIGURED:
                scan_informations->ap_info_ex.wps_info.wps_state = WIFI_WPS_STATE_NOT_CONFIGURED;
                break;

            case OSW_USB_WIFI_WPS_STATE_CONFIGURED:
                scan_informations->ap_info_ex.wps_info.wps_state = WIFI_WPS_STATE_CONFIGURED;
                break;

            default:
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
                    "Invalid WPS state = %d",pnp_wifi_scan_info.APInfo.wpsInfo.wpsState));
                break;
        }

        scan_informations->ap_info_ex.wps_info.ap_locked_status = pnp_wifi_scan_info.APInfo.wpsInfo.isAPLocked;
        scan_informations->ap_info_ex.wps_info.registrar_active_status = pnp_wifi_scan_info.APInfo.wpsInfo.isRegistrarActive;
        scan_informations->ap_info_ex.wps_info.wps_registrar.is_uuid = pnp_wifi_scan_info.APInfo.wpsInfo.wpsRegistrar.isUUID;
        scan_informations->ap_info_ex.wps_info.wps_registrar.rf_bands = pnp_wifi_scan_info.APInfo.wpsInfo.wpsRegistrar.rfBands;
        memcpy(scan_informations->ap_info_ex.wps_info.wps_registrar.uuid,pnp_wifi_scan_info.APInfo.wpsInfo.wpsRegistrar.UUID, WIFI_UUID_MAX_LENGTH);
        scan_informations->ap_info_ex.wps_info.wps_registrar.wps_config_method = pnp_wifi_scan_info.APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod;
        scan_informations->ap_info_ex.wps_info.wps_registrar.wps_device_password_type = pnp_wifi_scan_info.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType;
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiGetApInfo
 *  Description   : used to Get Access point information
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *mac_addr
 *  Output Params : WIFI_AP_INFO_EX *ap_info
 *                  pointer to ap_info. In which Aceess Point info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetApInfo(UBYTE *wifi_name, UBYTE *mac_addr, WIFI_AP_INFO_EX *ap_info)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_AP_INFO pnp_wifi_ap_info;
    UBYTE ap_info_index = 0;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetApInfo","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetApInfo","wifi_name is NULL"));
            break;
        }

        if(NULL == mac_addr)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetApInfo","mac_addr is NULL"));
            break;
        }

        if(NULL == ap_info)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetApInfo","ap_info is NULL"));
            break;
        }

        memset(&pnp_wifi_ap_info, 0, sizeof(OSW_PNP_WIFI_AP_INFO));
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetApInfo",
            "wifi_interface_name = %s, mac_addr = [%x:%x:%x:%x:%x:%x]",
            wifi_interface_name,
            mac_addr[0],
            mac_addr[1],
            mac_addr[2],
            mac_addr[3],
            mac_addr[4],
            mac_addr[5]));

        /* call  shim api to get access point informations */
        ret_status = OSW_WifiGetApInfo(wifi_interface_name, mac_addr, &pnp_wifi_ap_info);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetApInfo",
                "OSW_WifiGetApInfo is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetApInfo",
            "primaryCh = %d,  standards = %d, operatingMode = %d, rxSignalLevel = %d, encryptionType = [%d,%d,%d]\n",
            pnp_wifi_ap_info.primaryChannel,
            pnp_wifi_ap_info.standards,
            pnp_wifi_ap_info.operatingMode,
            pnp_wifi_ap_info.rxSignalLevel,
            pnp_wifi_ap_info.encryptions[0].encryptionType,
            pnp_wifi_ap_info.encryptions[1].encryptionType,
            pnp_wifi_ap_info.encryptions[2].encryptionType));

		if(pnp_wifi_ap_info.encryptions[0].encryptionType == (WIFI_ENCRYPTION_WPA | WIFI_ENCRYPTION_WPA2))
			pnp_wifi_ap_info.encryptions[0].encryptionType = WIFI_ENCRYPTION_WPA2_MIXED;

        /* store the information related to Access Point int structure variable */
        for(ap_info_index = 0;ap_info_index < MAX_WIFI_NUM_ENCRYPTIONS;ap_info_index++)
        {
            ap_info->encryptions[ap_info_index].encryption = pnp_wifi_ap_info.encryptions[ap_info_index].encryptionType;
        }
        /* CQ1460585: Added here for retrieving the primary channel of the wifi device. */
        ap_info->primary_channel = pnp_wifi_ap_info.primaryChannel;
        ap_info->standards = pnp_wifi_ap_info.standards;
        ap_info->operating_mode = pnp_wifi_ap_info.operatingMode;
        ap_info->rx_signal_strength= pnp_wifi_ap_info.rxSignalLevel;
        ap_info->valid_wps_info= pnp_wifi_ap_info.hasWpsInfo;
        memcpy((ap_info->regulatory_domain), pnp_wifi_ap_info.regulatoryDomain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
        ap_info->wps_info.ap_locked_status = pnp_wifi_ap_info.wpsInfo.isAPLocked;

        switch(pnp_wifi_ap_info.wpsInfo.wpsState)
        {
            case OSW_USB_WIFI_WPS_STATE_DISABLED:
                ap_info->wps_info.wps_state = WIFI_WPS_STATE_DISABLED;
                break;

            case OSW_USB_WIFI_WPS_STATE_NOT_CONFIGURED:
                ap_info->wps_info.wps_state = WIFI_WPS_STATE_NOT_CONFIGURED;
                break;

            case OSW_USB_WIFI_WPS_STATE_CONFIGURED:
                ap_info->wps_info.wps_state = WIFI_WPS_STATE_CONFIGURED;
                break;

            default:
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
                    "Invalid WPS state = %d",pnp_wifi_ap_info.wpsInfo.wpsState));
                break;
        }

        ap_info->wps_info.registrar_active_status = pnp_wifi_ap_info.wpsInfo.isRegistrarActive;
        ap_info->wps_info.wps_registrar.rf_bands= pnp_wifi_ap_info.wpsInfo.wpsRegistrar.rfBands;
        ap_info->wps_info.wps_registrar.wps_config_method = pnp_wifi_ap_info.wpsInfo.wpsRegistrar.wpsConfigMethod;
        ap_info->wps_info.wps_registrar.wps_device_password_type = pnp_wifi_ap_info.wpsInfo.wpsRegistrar.wpsDevicePasswordType;
        ap_info->wps_info.wps_registrar.is_uuid = pnp_wifi_ap_info.wpsInfo.wpsRegistrar.isUUID;
        memcpy(ap_info->wps_info.wps_registrar.uuid, pnp_wifi_ap_info.wpsInfo.wpsRegistrar.UUID, MAX_WIFI_UUID_LENGTH);
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetApInfo","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiGetAPBandInfo
 *  Description   : used to Get Access point band information
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *mac_addr
 *  Output Params : UBYTE *ap_band_info
 *                  pointer where AP bandinfo will be stored.
 *                  (0 --> 2.4 Ghz)  (1 --> 5 Ghz)
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetAPBandInfo(UBYTE *wifi_name, UBYTE *mac_addr, UBYTE *ap_band_info)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    UBYTE  bandInfo = 0;
    UBYTE ap_info_index = 0;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetAPBandInfo","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetAPBandInfo","wifi_name is NULL"));
            break;
        }

        if(NULL == mac_addr)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetAPBandInfo","mac_addr is NULL"));
            break;
        }

        if(NULL == ap_band_info)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetAPBandInfo","ap_info is NULL"));
            break;
        }

        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetAPBandInfo",
            "wifi_interface_name = %s, mac_addr = [%x:%x:%x:%x:%x:%x]",
            wifi_interface_name,
            mac_addr[0],
            mac_addr[1],
            mac_addr[2],
            mac_addr[3],
            mac_addr[4],
            mac_addr[5]));

        /* call shim api to get access point band informations from driver */
        ret_status = OSW_WifiGetAPbandInfo(wifi_interface_name, mac_addr, &bandInfo);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetAPBandInfo",
                "OSW_WifiGetAPbandInfo is failed = %d",ret_status));
            break;
        }

        *ap_band_info = bandInfo;
        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetAPBandInfo",
            "band is = %d\n",
            *ap_band_info));
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetAPBandInfo","exit status : %d",ret_status));
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : wifiGetWpsCredentials
 *  Description   : used to Get WPS Credential information
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP_CREDENTIALS *credentials
 *                  pointer to credentials In which credential info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetWpsCredentials(UBYTE *wifi_name, WIFI_AP_CREDENTIALS *credentials)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_AP_CREDENTIALS credentials_info;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetWpsCredentials","wifi_name is NULL"));
            break;
        }

        if(NULL == credentials)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetWpsCredentials","credentials is NULL"));
            break;
        }

        memset(&credentials_info, 0, sizeof(OSW_PNP_WIFI_AP_CREDENTIALS));

        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
            "wifi_interface_name = %s",wifi_interface_name));

        /* call shim api to get the WPS Credentials */
        ret_status = OSW_WifiGetWpsCredentials(wifi_interface_name, &credentials_info);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetWpsCredentials",
                   "OSW_WifiGetWpsCredentials is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
            "SSID = %s, BSSID = [%x:%x:%x:%x:%x:%x], encryptionType = %d",
            credentials_info.AP.SSID,
            credentials_info.AP.BSSID[0],
            credentials_info.AP.BSSID[1],
            credentials_info.AP.BSSID[2],
            credentials_info.AP.BSSID[3],
            credentials_info.AP.BSSID[4],
            credentials_info.AP.BSSID[5],
            credentials_info.connectionKey.encryptionType));

        /* store the WPS credential info into structure variable */
        memcpy((credentials->ap.access_point_name), (credentials_info.AP.SSID), WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy((credentials->ap.mac_address), (credentials_info.AP.BSSID), WIFI_MAC_ADDR_MAX_LENGTH);
        credentials->ap_connect.encryption_type = credentials_info.connectionKey.encryptionType;
        /* based on the encryption type update the auth_alg and key*/
        switch(credentials->ap_connect.encryption_type)
        {
            case WIFI_ENCRYPTION_WEP64:
            {
                credentials->ap_connect.encryption.wifi_wep64.auth_alg = credentials_info.connectionKey.u.WEP64.auth_alg;
                memcpy(credentials->ap_connect.encryption.wifi_wep64.key, credentials_info.connectionKey.u.WEP64.key, WIFI_WEP64_KEY_MAX_LENGTH);

                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
                    "encryption_type [WEP64] auth_alg = %d, key = %s",
                    credentials_info.connectionKey.u.WEP64.auth_alg,
                    credentials_info.connectionKey.u.WEP64.key));
            }
            break;
            case WIFI_ENCRYPTION_WEP128:
            {
                credentials->ap_connect.encryption.wifi_wep128.auth_alg = credentials_info.connectionKey.u.WEP128.auth_alg;
                memcpy(credentials->ap_connect.encryption.wifi_wep128.key, credentials_info.connectionKey.u.WEP128.key, WIFI_WEP128_KEY_MAX_LENGTH);

                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
                    "encryption_type [WEP128] auth_alg = %d, key = %s",
                    credentials_info.connectionKey.u.WEP128.auth_alg,
                    credentials_info.connectionKey.u.WEP128.key));
            }
            break;
            case WIFI_ENCRYPTION_WPA:
            case WIFI_ENCRYPTION_WPA2:
            {
                credentials->ap_connect.encryption.wifi_wpa.is_ascii = credentials_info.connectionKey.u.WPA.isAscii;
                if(TRUE == ((BOOLEAN)credentials->ap_connect.encryption.wifi_wpa.is_ascii))
                {
                    if(credentials_info.connectionKey.u.WPA.wpaSelect.passPhrase.length < WIFI_WPA_ASCII_KEY_MAX_LENGTH)
                    {
                        credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.length = credentials_info.connectionKey.u.WPA.wpaSelect.passPhrase.length;
                    }
                    else
                    {
                        credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.length = WIFI_WPA_ASCII_KEY_MAX_LENGTH;
                    }
                    memcpy(credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase, 
                           credentials_info.connectionKey.u.WPA.wpaSelect.passPhrase.key, 
                           credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.length);

                    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
                        "encryption_type [WPA/WPA2] is_ascii = %d, length = %d, pass_phrase = %s",
                        credentials_info.connectionKey.u.WPA.isAscii,
                        credentials_info.connectionKey.u.WPA.wpaSelect.passPhrase.length,
                        credentials_info.connectionKey.u.WPA.wpaSelect.passPhrase.key));
                }
                else
                {
                    memcpy(credentials->ap_connect.encryption.wifi_wpa.wpa_select.pre_shared_key, credentials_info.connectionKey.u.WPA.wpaSelect.PSK ,MAX_WIFI_WPA_KEY_LENGTH);

                    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
                        "encryption_type [WPA/WPA2] is_ascii = %d, PSK = %d",
                        credentials_info.connectionKey.u.WPA.isAscii,
                        credentials_info.connectionKey.u.WPA.wpaSelect.PSK));
                }
            }
            break;
            case WIFI_ENCRYPTION_NONE:
            {
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
                    "encryption_type [NONE]"));
            }
            break;
            case WIFI_ENCRYPTION_UNDEF:
            {
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials",
                    "encryption_type [UNDEF]"));
            }
            break;

            default :
            break;
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetWpsCredentials","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiGenerateWpsDevicePwd
 *  Description   : used to Get WPS genearte password
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *device_pwd
 *                  pointer to device_pwd to which device_pwd will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGenerateWpsDevicePwd(UBYTE *wifi_name, UBYTE *device_pwd)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_DEVICE_PASSWORD pnp_pwd_info;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGenerateWpsDevicePwd","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGenerateWpsDevicePwd","wifi_name is NULL"));
            break;
        }

        if(NULL == device_pwd)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGenerateWpsDevicePwd","device_pwd is NULL"));
            break;
        }

        memset(pnp_pwd_info, 0, sizeof(OSW_PNP_WIFI_DEVICE_PASSWORD));
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGenerateWpsDevicePwd",
            "wifi_interface_name = %s",wifi_interface_name));

        /* Get the device generated password from shim */
        ret_status = OSW_WifiGenerateWpsDevicePwd(wifi_interface_name, (OSW_PNP_WIFI_DEVICE_PASSWORD*)pnp_pwd_info);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGenerateWpsDevicePwd",
                "OSW_WifiGenerateWpsDevicePwd is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGenerateWpsDevicePwd",
            "WpsDevicePwd = %s",pnp_pwd_info));

        /* set the device_pwd */
        memcpy(device_pwd, pnp_pwd_info, MAX_WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGenerateWpsDevicePwd exit","status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiGetConnectedAccessPointInfo
 *  Description   : used to Get connected AP MAC addr and SSID
 *                  After connection is established, detail information about
 *                  the access point (Ex : Signal strength), shall be retrieved by
 *                  using MAC address. However in case of Manual method, MAC address
 *                  is not mandatory parameter only SSID is enough. Since SSID is
 *                  not a unique identifier, it is not possible get Access point
 *                  information with SSID. This API gets MAC address and SSID of
 *                  the connected AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP *connected_ap
 *                  pointer to which AP MAC addr and SSID will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetConnectedAccessPointInfo(UBYTE *wifi_name, WIFI_AP *connected_ap)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_AP connected_ap_info;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetConnectedAccessPointInfo","wifi_name is NULL"));
            break;
        }

        if(NULL == connected_ap)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetConnectedAccessPointInfo","connected_ap is NULL"));
            break;
        }

        memset(&connected_ap_info, 0, sizeof(OSW_PNP_WIFI_AP));
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo",
            "wifi_interface_name = %s",wifi_interface_name));

        /* Get the device generated password from shim */
        ret_status = OSW_WifiGetApConnectionInfo(wifi_interface_name, &connected_ap_info);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetConnectedAccessPointInfo",
                "OSW_WifiGetApConnectionInfo is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo",
            "SSID = %s, MAC_ADDR = [%x:%x:%x:%x:%x:%x]",
            connected_ap_info.SSID,
            connected_ap_info.BSSID[0],
            connected_ap_info.BSSID[1],
            connected_ap_info.BSSID[2],
            connected_ap_info.BSSID[3],
            connected_ap_info.BSSID[4],
            connected_ap_info.BSSID[5]));

        /* get SSID and MAC address */
        memcpy(connected_ap->access_point_name, connected_ap_info.SSID, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy(connected_ap->mac_address, connected_ap_info.BSSID, WIFI_MAC_ADDR_MAX_LENGTH);
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo exit","status : %d",ret_status));

    return ((STATUS)ret_status);
}

STATUS wifiGetConnectedAccessPointInfoEx(UBYTE *wifi_name, WIFI_CONNECTION_INFO_EX *connected_ap_ex)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_CONNECTION_INFO connected_ap_info_ex;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetConnectedAccessPointInfo","wifi_name is NULL"));
            break;
        }

        if(NULL == connected_ap_ex)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetConnectedAccessPointInfo","connected_ap is NULL"));
            break;
        }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(&connected_ap_info_ex, sizeof(OSW_PNP_WIFI_AP_INFO_EX), 0, sizeof(OSW_PNP_WIFI_AP_INFO_EX));
        memcpy_s(wifi_interface_name, sizeof(wifi_interface_name), wifi_name, MAX_INTERFACE_NAME_LEN);
#else
        memset(&connected_ap_info_ex, 0, sizeof(OSW_PNP_WIFI_AP_INFO_EX));
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);
#endif

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo",
            "wifi_interface_name = %s",wifi_interface_name));

        /* Get the device generated password from shim */
        ret_status = OSW_WifiGetApConnectionInfoEx(wifi_interface_name, &connected_ap_info_ex);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiGetConnectedAccessPointInfo",
                "OSW_WifiGetApConnectionInfo is failed = %d",ret_status));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo",
            "SSID = %s, MAC_ADDR = [%x:%x:%x:%x:%x:%x]",
            connected_ap_info_ex.AP.SSID,
            connected_ap_info_ex.AP.BSSID[0],
            connected_ap_info_ex.AP.BSSID[1],
            connected_ap_info_ex.AP.BSSID[2],
            connected_ap_info_ex.AP.BSSID[3],
            connected_ap_info_ex.AP.BSSID[4],
            connected_ap_info_ex.AP.BSSID[5]));

        /* get SSID and MAC address */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(connected_ap_ex->ap.access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH,
            connected_ap_info_ex.AP.SSID, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy_s(connected_ap_ex->ap.mac_address, WIFI_MAC_ADDR_MAX_LENGTH,
            connected_ap_info_ex.AP.BSSID, WIFI_MAC_ADDR_MAX_LENGTH);
#else
        memcpy(connected_ap_ex->ap.access_point_name, connected_ap_info_ex.AP.SSID, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy(connected_ap_ex->ap.mac_address, connected_ap_info_ex.AP.BSSID, WIFI_MAC_ADDR_MAX_LENGTH);
#endif

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
            "primaryCh = %d, standards = %d, operatingMode = %d, rxSignalLevel = %d, hasWpsInfo = %d, encryptionType = [%d, %d, %d]",
            connected_ap_info_ex.APInfo.primaryChannel,
            connected_ap_info_ex.APInfo.standards,
            connected_ap_info_ex.APInfo.operatingMode,
            connected_ap_info_ex.APInfo.rxSignalLevel,
            connected_ap_info_ex.APInfo.hasWpsInfo,
            connected_ap_info_ex.APInfo.encryptions[0].encryptionType,
            connected_ap_info_ex.APInfo.encryptions[1].encryptionType,
            connected_ap_info_ex.APInfo.encryptions[2].encryptionType));

       if(connected_ap_info_ex.APInfo.encryptions[0].encryptionType == (WIFI_ENCRYPTION_WPA | WIFI_ENCRYPTION_WPA2))
       {
           connected_ap_info_ex.APInfo.encryptions[0].encryptionType = WIFI_ENCRYPTION_WPA2_MIXED;
       }

        /* CQ1460585: Added for retrieving the primary channel number used by the wifi device. */
        connected_ap_ex->ap_info_ex.primary_channel = connected_ap_info_ex.APInfo.primaryChannel;
        connected_ap_ex->ap_info_ex.standards = connected_ap_info_ex.APInfo.standards;
        connected_ap_ex->ap_info_ex.operating_mode = connected_ap_info_ex.APInfo.operatingMode;
        connected_ap_ex->ap_info_ex.rx_signal_strength = connected_ap_info_ex.APInfo.rxSignalLevel;
        connected_ap_ex->ap_info_ex.valid_wps_info = connected_ap_info_ex.APInfo.hasWpsInfo;
        connected_ap_ex->ap_info_ex.frequency_band = connected_ap_info_ex.APInfo.frequencyBand;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s((connected_ap_ex->ap_info_ex.encryptions),
            (WIFI_MAX_NUMBER_ENCRYPTIONS * sizeof(OSW_PNP_WIFI_ENCRYPTION)),
            connected_ap_info_ex.APInfo.encryptions,
            (WIFI_MAX_NUMBER_ENCRYPTIONS * sizeof(OSW_PNP_WIFI_ENCRYPTION)));

        memcpy_s((connected_ap_ex->ap_info_ex.regulatory_domain),
            WIFI_REGULATORY_DOMAIN_MAX_LENGTH,
            connected_ap_info_ex.APInfo.regulatoryDomain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
#else
        memcpy((connected_ap_ex->ap_info_ex.encryptions),
            connected_ap_info_ex.APInfo.encryptions,
            (WIFI_MAX_NUMBER_ENCRYPTIONS * sizeof(OSW_PNP_WIFI_ENCRYPTION)));
        memcpy((connected_ap_ex->ap_info_ex.regulatory_domain),
            connected_ap_info_ex.APInfo.regulatoryDomain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
#endif

        if (connected_ap_ex->ap_info_ex.valid_wps_info == 1)
        {
            switch(connected_ap_info_ex.APInfo.wpsInfo.wpsState)
            {
                case OSW_USB_WIFI_WPS_STATE_DISABLED:
                    connected_ap_ex->ap_info_ex.wps_info.wps_state = WIFI_WPS_STATE_DISABLED;
                    break;

                case OSW_USB_WIFI_WPS_STATE_NOT_CONFIGURED:
                    connected_ap_ex->ap_info_ex.wps_info.wps_state = WIFI_WPS_STATE_NOT_CONFIGURED;
                    break;

                case OSW_USB_WIFI_WPS_STATE_CONFIGURED:
                    connected_ap_ex->ap_info_ex.wps_info.wps_state = WIFI_WPS_STATE_CONFIGURED;
                    break;

                default:
                    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetScanResults",
                        "Invalid WPS state = %d",connected_ap_info_ex.APInfo.wpsInfo.wpsState));
                    break;
            }

            connected_ap_ex->ap_info_ex.wps_info.ap_locked_status = connected_ap_info_ex.APInfo.wpsInfo.isAPLocked;
            connected_ap_ex->ap_info_ex.wps_info.registrar_active_status = connected_ap_info_ex.APInfo.wpsInfo.isRegistrarActive;
            connected_ap_ex->ap_info_ex.wps_info.wps_registrar.is_uuid = connected_ap_info_ex.APInfo.wpsInfo.wpsRegistrar.isUUID;
            connected_ap_ex->ap_info_ex.wps_info.wps_registrar.rf_bands = connected_ap_info_ex.APInfo.wpsInfo.wpsRegistrar.rfBands;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s((connected_ap_ex->ap_info_ex.wps_info.wps_registrar.uuid), WIFI_UUID_MAX_LENGTH, connected_ap_info_ex.APInfo.wpsInfo.wpsRegistrar.UUID, WIFI_UUID_MAX_LENGTH);
#else
            memcpy((connected_ap_ex->ap_info_ex.wps_info.wps_registrar.uuid), connected_ap_info_ex.APInfo.wpsInfo.wpsRegistrar.UUID, WIFI_UUID_MAX_LENGTH);
#endif
            connected_ap_ex->ap_info_ex.wps_info.wps_registrar.wps_config_method = connected_ap_info_ex.APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod;
            connected_ap_ex->ap_info_ex.wps_info.wps_registrar.wps_device_password_type = connected_ap_info_ex.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType;
        }

    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiGetConnectedAccessPointInfo exit","status : %d",ret_status));

    return ((STATUS)ret_status);

}

/* ULive01298071 */
/******************************************************************************
 *
 *  Function Name : wifiGetSignalStrengthOfConnectedAccessPoint
 *  Description   : Used to get the signal strength of the connected access point.
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *signal_strength
 *                  pointer to which signal strength value get copy.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetSignalStrengthOfConnectedAccessPoint(
                          UBYTE *wifi_name, UBYTE *signal_strength)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;
    OSW_WIFI_DIAGNOSTIC_DATA diagnostic_data;
    BOOLEAN loop_counter = FALSE;

    UAL_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "wifiGetSignalStrengthOfConnectedAccessPoint", "entry"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, 
                "wifiGetSignalStrengthOfConnectedAccessPoint", 
                "wifi_name is NULL"));
            break;
        }

        if(NULL == signal_strength)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, 
                "wifiGetSignalStrengthOfConnectedAccessPoint", 
                "signal_strength is NULL"));
            break;
        }

        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, 
            "wifiGetSignalStrengthOfConnectedAccessPoint",
            "wifi_interface_name = %s", wifi_interface_name));

        memset(&diagnostic_data,0,sizeof(OSW_WIFI_DIAGNOSTIC_DATA));

        /* Get the signal strength from shim */
        ret_status = OSW_WifiGetDiagnostic(
                            wifi_interface_name, 
                            OSW_WIFI_DIAGNOSTIC_TYPE_RSSI, 
                            &diagnostic_data);

        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "wifiGetSignalStrengthOfConnectedAccessPoint",
                "OSW_WifiGetDiagnostic ret_status = %d", ret_status));
            break;
        }

        /* Copy the signal strength value */
        *signal_strength = diagnostic_data.u.SignalLevel;

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, 
            "wifiGetSignalStrengthOfConnectedAccessPoint",
            "signal_strength = %d", *signal_strength));
    }while(loop_counter);

    UAL_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "wifiGetSignalStrengthOfConnectedAccessPoint", 
        "exit ret_status : %d", ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiScanRequest
 *  Description   : used to start the scan process
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE band
 *                  UBYTE device_number
 *                  WIFI_SCAN_REQ_INFO *scan_request_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiScanRequest(UBYTE *wifi_name, UBYTE device_number, WIFI_SCAN_REQ_INFO *scan_request_info)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiScanRequest","entry"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiScanRequest",
                   "wifi_name is NULL"));
            break;
        }

        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiScanRequest",
            "wifi_interface_name = %s",wifi_interface_name));

        /* scan request is done here to shim */
        ret_status = OSW_WifiScanRequest(wifi_interface_name,WIFI_SCAN_ALL_BAND_VALUE);   /* supports all bands*/
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiScanRequest",
                   "OSW_WifiScanRequest is failed = %d",ret_status));
            break;
        }
    }while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiScanRequest", "exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

#ifdef FEATURE_WIFI_AP_SUPPORT

/******************************************************************************
 *
 *  Function Name : wifiConfigureAP
 *  Description   : used to start configure the AP
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE band
 *                  UBYTE device_number
 *                  WIFI_AP_CONFIG_PARAMS *wifi_ap_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConfigureAP(UBYTE *wifi_name, UBYTE device_number, WIFI_AP_CONFIG_PARAMS *wifi_ap_config)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;
    OSW_PNP_WIFI_AP_CONFIG config = {0};

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureAP","entry"));
    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureAP",
                            "wifi_name is NULL"));
            break;
        }

        if(NULL == wifi_ap_config)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureAP",
                            "wifi_ap_config is NULL"));
            break;
        }

        memcpy(wifi_interface_name,wifi_name, MAX_INTERFACE_NAME_LEN);

        config.apStandard = wifi_ap_config->apStandard;
        memcpy(config.apSSID,wifi_ap_config->apSSID,WIFI_MAX_SSID_LENGTH);
        config.apChannel = wifi_ap_config->apChannel;
        config.apBroadcastSSID = wifi_ap_config->apBroadcastSSID;
        config.apEncryption.encryptionType = wifi_ap_config->apEncryption.encryptionType;
        config.apEncryption.groupCiphers = wifi_ap_config->apEncryption.groupCiphers;
        config.apEncryption.pairwiseCiphers = wifi_ap_config->apEncryption.pairwiseCiphers;
        config.apEncryption.authenticationSuite = wifi_ap_config->apEncryption.authenticationSuite;
        config.apConnectionKey.encryptionType = wifi_ap_config->apConnectionKey.encryptionType;
        config.apConnectionKey.u.WPA.isAscii = wifi_ap_config->apConnectionKey.u.WPA.isAscii;
        memcpy(config.apConnectionKey.u.WPA.wpaSelect.passPhrase.key,wifi_ap_config->apConnectionKey.u.WPA.u.passphrase.key,WIFI_WPA_ASCII_KEY_MAX_LENGTH);
        config.apConnectionKey.u.WPA.wpaSelect.passPhrase.length=strlen(config.apConnectionKey.u.WPA.wpaSelect.passPhrase.key);
        config.apWPSConfig.wpsConfigMethods = wifi_ap_config->apWPSConfig.wpsConfigMethods;
        config.apWPSConfig.wpsState = wifi_ap_config->apWPSConfig.wpsState;
        config.apWPSConfig.isAPLocked = wifi_ap_config->apWPSConfig.isAPLocked;
        memcpy(config.apWPSConfig.UUID,wifi_ap_config->apWPSConfig.UUID,WIFI_UUID_MAX_LENGTH);
        memcpy(config.apWPSConfig.deviceName,wifi_ap_config->apWPSConfig.deviceName,WIFI_AP_DEVICE_NAME_LENGTH);
        memcpy(config.apWPSConfig.apPin,wifi_ap_config->apWPSConfig.apPin,WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
        config.apWPSConfig.apPinLength =  wifi_ap_config->apWPSConfig.apPinLength;


        ret_status = OSW_WifiApConfigure(wifi_interface_name,config);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureAP",
            "wifiConfigureAP is Failed status : %d",ret_status));
            break;
        }
    }while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureAP","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

#endif


/******************************************************************************
 *
 *  Function Name : wifiConnectAp
 *  Description   : used to the process of connect
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_CONNECTION_INFO *connection_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConnectAp(UBYTE *wifi_name, UBYTE device_number, WIFI_CONNECTION_INFO *connection_info)
{
    OSW_STATUS ret_status = OSW_OK;
    OSW_PNP_WIFI_AP pnp_wifi_ap;
    OSW_PNP_WIFI_AP_CONNECT pnp_wifi_ap_connect;
    OSWIfName wifi_interface_name;
    UBYTE temp_var = 0;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp","entry"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConnectAp",
                            "wifi_name is NULL"));
            break;
        }
        if(NULL == connection_info)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConnectAp",
                   "connection_info is NULL"));
            break;
        }

        memset(&pnp_wifi_ap, 0, sizeof(OSW_PNP_WIFI_AP));
        memset(&pnp_wifi_ap_connect, 0, sizeof(OSW_PNP_WIFI_AP_CONNECT));

        memcpy((pnp_wifi_ap.SSID), connection_info->wifi_ap.access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        if((FALSE == Client_GetDefaultWifiAPBssidCheckAllowedStatus())|| (g_mesh_roaming_enabled == FALSE))
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s((pnp_wifi_ap.BSSID), WIFI_MAC_ADDR_MAX_LENGTH, connection_info->wifi_ap.mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
#else
            memcpy((pnp_wifi_ap.BSSID), connection_info->wifi_ap.mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
#endif
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
            "MAC ADDRESS [%x:%x:%x:%x:%x:%x]",
            pnp_wifi_ap.BSSID[0],
            pnp_wifi_ap.BSSID[1],
            pnp_wifi_ap.BSSID[2],
            pnp_wifi_ap.BSSID[3],
            pnp_wifi_ap.BSSID[4],
            pnp_wifi_ap.BSSID[5]));

        pnp_wifi_ap_connect.encryptionType = connection_info->encryption_info.encryption_type;
        switch(pnp_wifi_ap_connect.encryptionType)
        {
            case WIFI_ENCRYPTION_WEP64:
            {
                pnp_wifi_ap_connect.u.WEP64.auth_alg = connection_info->encryption_info.encryption.wifi_wep64.auth_alg;
                pnp_wifi_ap_connect.u.WEP64.defaultKeyIndex = 0;
                for(temp_var = 0; temp_var<MAX_WIFI_NUM_WEP_KEYS; temp_var++)
                {
                    memcpy(pnp_wifi_ap_connect.u.WEP64.key[temp_var],
                        connection_info->encryption_info.encryption.wifi_wep64.key,
                        WIFI_WEP64_KEY_MAX_LENGTH);
                }

                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
                    "encryptionType [WEP64] = %d, auth_alg= %d, defaultKeyIndex = %d, key = [%x %x %x %x %x]",
                    pnp_wifi_ap_connect.encryptionType,
                    pnp_wifi_ap_connect.u.WEP64.auth_alg,
                    pnp_wifi_ap_connect.u.WEP64.defaultKeyIndex,
                    pnp_wifi_ap_connect.u.WEP64.key[0][0],
                    pnp_wifi_ap_connect.u.WEP64.key[0][1],
                    pnp_wifi_ap_connect.u.WEP64.key[0][2],
                    pnp_wifi_ap_connect.u.WEP64.key[0][3],
                    pnp_wifi_ap_connect.u.WEP64.key[0][4]));
            }
            break;
            case WIFI_ENCRYPTION_WEP128:
            {
                pnp_wifi_ap_connect.u.WEP128.auth_alg = connection_info->encryption_info.encryption.wifi_wep128.auth_alg;
                pnp_wifi_ap_connect.u.WEP128.defaultKeyIndex = 0;

                for(temp_var = 0; temp_var<MAX_WIFI_NUM_WEP_KEYS; temp_var++)
                {
                    memcpy(pnp_wifi_ap_connect.u.WEP128.key[temp_var],
                        connection_info->encryption_info.encryption.wifi_wep128.key,
                        WIFI_WEP128_KEY_MAX_LENGTH);
                }

                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
                    "encryptionType [WEP128] = %d, auth_alg= %d, defaultKeyIndex = %d, key = [%x %x %x %x] [%x %x %x %x] [%x %x %x %x %x]",
                    pnp_wifi_ap_connect.encryptionType,
                    pnp_wifi_ap_connect.u.WEP128.auth_alg,
                    pnp_wifi_ap_connect.u.WEP64.defaultKeyIndex,
                    pnp_wifi_ap_connect.u.WEP128.key[0][0],
                    pnp_wifi_ap_connect.u.WEP128.key[0][1],
                    pnp_wifi_ap_connect.u.WEP128.key[0][2],
                    pnp_wifi_ap_connect.u.WEP128.key[0][3],
                    pnp_wifi_ap_connect.u.WEP128.key[0][4],
                    pnp_wifi_ap_connect.u.WEP128.key[0][5],
                    pnp_wifi_ap_connect.u.WEP128.key[0][6],
                    pnp_wifi_ap_connect.u.WEP128.key[0][7],
                    pnp_wifi_ap_connect.u.WEP128.key[0][8],
                    pnp_wifi_ap_connect.u.WEP128.key[0][9],
                    pnp_wifi_ap_connect.u.WEP128.key[0][10],
                    pnp_wifi_ap_connect.u.WEP128.key[0][11],
                    pnp_wifi_ap_connect.u.WEP128.key[0][12]));
            }
            break;
            case WIFI_ENCRYPTION_WPA:
            case WIFI_ENCRYPTION_WPA2:
            {
                pnp_wifi_ap_connect.u.WPA.isAscii = connection_info->encryption_info.encryption.wifi_wpa.is_ascii;

                if(TRUE == ((BOOLEAN)pnp_wifi_ap_connect.u.WPA.isAscii))
                {
                    pnp_wifi_ap_connect.u.WPA.wpaSelect.passPhrase.length = connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.length;
                    memcpy(pnp_wifi_ap_connect.u.WPA.wpaSelect.passPhrase.key, connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,WIFI_WPA_ASCII_KEY_MAX_LENGTH);

                    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
                        "encryptionType [WPA] = %d, isAscii= %d, key = %s, length = %d",
                        pnp_wifi_ap_connect.encryptionType,
                        pnp_wifi_ap_connect.u.WPA.isAscii,
                        pnp_wifi_ap_connect.u.WPA.wpaSelect.passPhrase.key,
                        pnp_wifi_ap_connect.u.WPA.wpaSelect.passPhrase.length));
                }
                else
                {
                  memcpy(pnp_wifi_ap_connect.u.WPA.wpaSelect.PSK,
                        connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pre_shared_key,
                        WIFI_WPA_KEY_MAX_LENGTH);

                  UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
                      "encryptionType [WPA] = %d, isAscii= %d, key = %s",
                      pnp_wifi_ap_connect.encryptionType,
                      pnp_wifi_ap_connect.u.WPA.isAscii,
                      pnp_wifi_ap_connect.u.WPA.wpaSelect.PSK));
                }
            }
            break;
            case WIFI_ENCRYPTION_NONE:
            case WIFI_ENCRYPTION_UNDEF: /* undef also considered as unsecure */
            {
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
                    "encryptionType [NONE] = %d",
                    pnp_wifi_ap_connect.encryptionType));
            }
            break;
            default :
            {
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp","encryptionType invalid [%d]",pnp_wifi_ap_connect.encryptionType));
                ret_status = OSW_NOT_OK;
            }
            break;
        }

        if(OSW_OK == ret_status)
        {
            memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

            UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp",
                "wifi_interface_name = %s SSID = %s, MAC_ADDR = [%x:%x:%x:%x:%x:%x]",
                wifi_interface_name,
                pnp_wifi_ap.SSID,
                pnp_wifi_ap.BSSID[0],
                pnp_wifi_ap.BSSID[1],
                pnp_wifi_ap.BSSID[2],
                pnp_wifi_ap.BSSID[3],
                pnp_wifi_ap.BSSID[4],
                pnp_wifi_ap.BSSID[5]));

            /* tells shim to perform connect to ap*/
            ret_status = OSW_WifiConnectAp(wifi_interface_name, &pnp_wifi_ap, &pnp_wifi_ap_connect);
            if(OSW_OK != ret_status)
            {
                UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConnectAp",
                        "OSW_WifiConnectAp is Failed status : %d",ret_status));
                break;
            }
        }
    }while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConnectAp","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiStartWpsRegistration
 *  Description   : used to start wps registration
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_WPS_REGISTER_INFO *register_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiStartWpsRegistration(UBYTE *wifi_name, UBYTE device_number, WIFI_WPS_REGISTER_INFO *register_info)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_WPS_REGISTER pnp_wifi_register_info;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiStartWpsRegistration","enter"));

    do
    {
        if(NULL == register_info)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiStartWpsRegistration Failed",
                   "register_info is NULL"));
            break;
        }

        memset(&pnp_wifi_register_info , 0 , sizeof(OSW_PNP_WIFI_WPS_REGISTER));
        memcpy((pnp_wifi_register_info.UUID), (register_info->uuid), WIFI_UUID_MAX_LENGTH);
        pnp_wifi_register_info.deviceConfigMethod = register_info->config_method;
        pnp_wifi_register_info.devicePwdType = register_info->device_password_type;
        pnp_wifi_register_info.devicePwdLength = register_info->device_password_length;
        memcpy((void*)pnp_wifi_register_info.devicePwd, register_info->device_password, WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiStartWpsRegistration",
            "wifi_interface_name = %s",wifi_interface_name));

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiStartWpsRegistration",
            "uuid = %s, config_method = %d, device_password_type = %d, device_password_length = %d, device_password = %.*s",
            register_info->uuid,
            register_info->config_method,
            register_info->device_password_type,
            register_info->device_password_length,
            register_info->device_password_length,
            register_info->device_password));

        /* tells shim to register to ap by wps */
        ret_status = OSW_WifiInitiateWpsRegistration(wifi_interface_name, &pnp_wifi_register_info);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiStartWpsRegistration",
                    "OSW_WifiInitiateWpsRegistration Failed status : %d",ret_status));
        }
    }while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiStartWpsRegistration","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiSetPowerControl
 *  Description   : set power control
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *power_state
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiSetPowerControl(UBYTE *wifi_name, UBYTE *power_state)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_USB_WIFI_POWER_LEVEL power_level = OSW_PNP_USB_WIFI_POWER_OFF;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiSetPowerControl","enter"));

    do
    {
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiSetPowerControl","wifi_name is NULL"));
            break;
        }

        if(NULL == power_state)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiSetPowerControl","power_state is NULL"));
            break;
        }

        if(WIFI_POWER_MODE_ON == *power_state)
        {
            power_level = OSW_PNP_USB_WIFI_POWER_ON;
        }
        else if(WIFI_POWER_MODE_OFF == *power_state)
        {
            power_level = OSW_PNP_USB_WIFI_POWER_OFF;
        }
        else
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiSetPowerControl",
                "Invalid power mode = %d",power_state));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiSetPowerControl",
            "wifi_interface_name = %s, power_level = %d",wifi_name, power_level));

        /* copying the wifi name to wifi_interface_name */
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        /* set power mode */
        ret_status = OSW_WifiPowerControl(wifi_interface_name, power_level);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiSetPowerControl",
                "OSW_WifiPowerControl is failed = %d",ret_status));
            break;
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiSetPowerControl","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiConfigureInterface
 *  Description   : Configure interface
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG *interface_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConfigureInterface(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG *interface_config)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_INTERFACE_CONFIG config;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterface","enter"));

    do
    {
        /* Prameter check */
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterface","wifi_name is NULL"));
            break;
        }

        if(NULL == interface_config)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterface","interface_config is NULL"));
            break;
        }

        if(WIFI_OPERATING_MODE_MANAGED == interface_config->operating_mode)
        {
            config.operatingMode = OSW_USB_WIFI_OPERATING_MODE_MANAGED;
        }
        else if(WIFI_OPERATING_MODE_MASTER == interface_config->operating_mode)
        {
            config.operatingMode = OSW_USB_WIFI_OPERATING_MODE_MASTER;
        }
        else
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterface",
                "Invalid operating_mode = %d",interface_config->operating_mode));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterface",
            "wifi_interface_name = %s, power_level = %d",wifi_name, interface_config->operating_mode));

        /* copying the wifi name to wifi_interface_name */
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        memcpy(config.regulatoryDomain, interface_config->regulatory_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);

        /* Interface configure */
        ret_status = OSW_WifiInterfaceConfigure(wifi_interface_name, config);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterface",
                "OSW_WifiPowerControl is failed = %d",ret_status));
            break;
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterface","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiConfigureInterfaceEx
 *  Description   : Configure interface and set Mesh roaming state
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG_EX *interface_config_ex
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConfigureInterfaceEx(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG_EX *interface_config_ex)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSW_PNP_WIFI_INTERFACE_CONFIG_EX config;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterfaceEx","enter"));
    do
    {
        /* Prameter check */
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterfaceEx","wifi_name is NULL"));
            break;
        }

        if(NULL == interface_config_ex)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterfaceEx","interface_config_ex is NULL"));
            break;
        }

        if(WIFI_OPERATING_MODE_MANAGED == interface_config_ex->operating_mode)
        {
            config.operatingMode = OSW_USB_WIFI_OPERATING_MODE_MANAGED;
        }
        else if(WIFI_OPERATING_MODE_MASTER == interface_config_ex->operating_mode)
        {
            config.operatingMode = OSW_USB_WIFI_OPERATING_MODE_MASTER;
        }
        else
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterfaceEx",
                "Invalid operating_mode = %d",interface_config_ex->operating_mode));
            break;
        }
        if(interface_config_ex->roaming_state == WIFI_ROAMING_ENABLED)
        {
            config.roamingState = OSW_USB_WIFI_ROAMING_ENABLED;
        }
        else
        {
            config.roamingState = OSW_USB_WIFI_ROAMING_DISABLED;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterfaceEx",
            "wifi_interface_name = %s, power_level = %d mesh_roaming %d",wifi_name, interface_config_ex->operating_mode,interface_config_ex->roaming_state));

        /* copying the wifi name to wifi_interface_name */
        memcpy_s(wifi_interface_name, MAX_INTERFACE_NAME_LEN, wifi_name, MAX_INTERFACE_NAME_LEN);

        memcpy_s(config.regulatoryDomain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH, interface_config_ex->regulatory_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);

        /* Interface configure */
        ret_status = OSW_WifiInterfaceConfigureEx(wifi_interface_name, config);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiConfigureInterfaceEx",
                "OSW_WifiPowerControl is failed = %d",ret_status));
            break;
        }
        else if(config.roamingState == OSW_WIFI_INTERFACE_CONFIG_ROAMING_ENABLED)
        {
            g_mesh_roaming_enabled = TRUE;
            UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterfaceEx","ROAMING is ENABLED"));
        }
        else
        {
            g_mesh_roaming_enabled = FALSE;
            UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterfaceEx","ROAMING is DISABLED"));
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiConfigureInterfaceEx","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiAbortScanRequest
 *  Description   : Abort scan request
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiAbortScanRequest(UBYTE *wifi_name)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiAbortScanRequest","enter"));

    do
    {
        /* Prameter check */
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiAbortScanRequest","wifi_name is NULL"));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiAbortScanRequest",
            "wifi_interface_name = %s",wifi_name));

        /* copying the wifi name to wifi_interface_name */
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        /* Abort scan request */
        ret_status = OSW_WifiAbortScanRequest(wifi_interface_name);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiAbortScanRequest",
                "OSW_WifiAbortScanRequest is failed = %d",ret_status));
            break;
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiAbortScanRequest","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiDisconnectAp
 *  Description   : Disconnect from AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiDisconnectAp(UBYTE *wifi_name)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiDisconnectAp","enter"));

    do
    {
        /* Prameter check */
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiDisconnectAp","wifi_name is NULL"));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiDisconnectAp",
            "wifi_interface_name = %s",wifi_name));

        /* copying the wifi name to wifi_interface_name */
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        /* disconnect from AP */
        ret_status = OSW_WifiDisconnectAp(wifi_interface_name);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiDisconnectAp",
                "OSW_WifiAbortScanRequest is failed = %d",ret_status));
            break;
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiDisconnectAp","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}

/******************************************************************************
 *
 *  Function Name : wifiCancelWpsRegistration
 *  Description   : Cancel WPS registration
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiCancelWpsRegistration(UBYTE *wifi_name)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    OSWIfName wifi_interface_name;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiCancelWpsRegistration","enter"));

    do
    {
        /* Prameter check */
        if(NULL == wifi_name)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiCancelWpsRegistration","wifi_name is NULL"));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiCancelWpsRegistration",
            "wifi_interface_name = %s",wifi_name));

        /* copying the wifi name to wifi_interface_name */
        memcpy(wifi_interface_name, wifi_name, MAX_INTERFACE_NAME_LEN);

        /* cancel wps registration */
        ret_status = OSW_WifiCancelWpsRegistration(wifi_interface_name);
        if(OSW_OK != ret_status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"wifiCancelWpsRegistration",
                "OSW_WifiAbortScanRequest is failed = %d",ret_status));
            break;
        }
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "wifiCancelWpsRegistration","exit status : %d",ret_status));

    return ((STATUS)ret_status);
}
#ifdef WIFI_DEFER_RESET
void WifiResetParams(UBYTE device_number)
{
	WifiResetConfiguration(device_number);	
}
#endif
#endif /* ENABLE_WIFI_SUPPORT */

