/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file storageconfig.h
*   \brief  API header file for storage config.It Initializes the global structure
*    and exposes API functions of storage config.
*
*   \module name STORAGE_UTIL
*   \author Franklin Suvi J
*
*******************************************************************************/
#ifndef _STORAGECONFIG_H_
#define _STORAGECONFIG_H_

#define INVALID_OBJECT ((void*)NULL)

void STORAGECONFIG_InitGlobals(void);
void STORAGECONFIG_GetSatCrDeviceInfo (_out_ SATCR_CONFIG_INFO * satcr_config_info, USHORT idx);
void STORAGECONFIG_GetSecPinControl (_in_ USHORT client_index, _out_ SEC_PIN_CONTROL_DATA *sec_pin_control_data);
void STORAGECONFIG_GetDefSeConfig (_out_ STORAGE_SE_CONFIG *storage_se_config);
STORAGE_DEF_BOX_LANG *STORAGECONFIG_GetDefBoxLang (void);
void STORAGECONFIG_GetNvramPrepaidSvcExpInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *nv_ps_expiration_info);
void STORAGECONFIG_GetNvramEPGServiceListInfo(_out_ NVRAM_EPG_SERVICE_LIST_INFO *epg_nvram_data);
void STORAGECONFIG_GetNvramScartSettings (_out_ NVRAM_SCART_SETTINGS *scart_settings);
void STORAGECONFIG_GetNvramIPConfigControl (_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip, _in_ USHORT ip_idx);
STATUS STORAGECONFIG_GetScreenSaverSettings (_out_ NVRAM_SCREENSAVER_SETTINGS *nv_ss_settings);
void STORAGECONFIG_GetBissConfig (_in_ USHORT client_index, _out_ NVRAM_BISS_CONFIG *nvram_biss_config);
void STORAGECONFIG_GetStorageDeviceControl (_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);
void STORAGECONFIG_GetNetworkInfo (_in_ USHORT client_index, _out_ NVRAM_NETWORK_INFO *nv_network_info);
void STORAGECONFIG_GetNetworkConfig(_in_ USHORT client_index, _out_ NVRAM_NETWORK_CONFIG *nv_network_config);
void STORAGECONFIG_GetLnbConfig(_in_ USHORT client_index, _out_ LNB_CONFIG_EX *lnb_config);
USHORT STORAGECONFIG_GetBroadcasterNetworkId(void);
void STORAGECONFIG_GetDefTuningParams (_in_ USHORT client_index, _out_ NVRAM_ENTRY_POINT *default_entry_point);
BOOLEAN STORAGECONFIG_IsAutoScanOnStartupEnabled(void);
void STORAGECONFIG_GetDefFrontEndType (_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type);
STORAGE_COMPONENT_INFO *STORAGECONFIG_GetSoftwareVersionInfo(void);
void STORAGECONFIG_UpnpDeviceSettings(_in_out_ NVRAM_UPNP_DEVICE_SETTINGS *upnp_settings, _in_ ULONG field_reset_mask);
void STORAGECONFIG_BTAdapterDeviceSettings(_in_out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_settings, _in_ ULONG field_reset_mask);
#ifdef FEATURE_IP_SUPPORT
void STORAGECONFIG_GetOCTServerInfo(_in_ USHORT client_index, _out_ NVRAM_OCT_SERVER_INFO *nvram_oct_server_info);
#endif
void STORAGECONFIG_GetNvramPPCConfigControl (_out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc);
void STORAGECONFIG_GetFrontEndsConfiguration(_out_ STORAGE_FRONTEND_CONFIGURATION *storage_frontend_config);
void STORAGECONFIG_GetNetworkConnectionPath(_out_ STORAGE_NETWORK_CONNECTION_PATH *storage_config);
void STORAGECONFIG_GetHDSettings (_out_ NVRAM_HD_SETTINGS *nv_hd_settings, ULONG field_reset_mask);
void STORAGECONFIG_GetNvramAutoFavConfig (_out_ NVRAM_AUTO_FAV_CONFIG *nvram_auto_config_data);
void STORAGECONFIG_GetAutoStandbySettings (_out_ NVRAM_AUTO_STANDBY_SETTINGS *auto_stdby, ULONG field_reset_mask);
void STORAGECONFIG_GetReturnPathConfiguration(_out_ NVRAM_RETURNPATH_CONFIG *ret_path_config);
void STORAGECONFIG_CurrencyFormatInfoToDefault(NVRAM_CURRENCY_FORMAT *currency_format);
#ifdef FEATURE_TIME_BASED_BLOCK
STATUS STORAGECONFIG_TimeBasedBlockSetting(_in_ UBYTE mode,_out_ NVRAM_TIME_BASED_BLOCKED_CONFIG *nv_time_based_block_config);
#endif
void STORAGECONFIG_SystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings,
    _in_ ULONG field_reset_mask);
XSTATUS STORAGECONFIG_BookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program);
void STORAGECONFIG_SecondaryPinControlToDefault(USHORT count, NVRAM_SECONDARY_PIN_CONTROL *nv_pin_info);
XSTATUS STORAGECONFIG_InitializeBookedProgramHistoryDataToDefault(NVRAM_BOOKED_PROGRAM_HISTORY* booked_program_history);

void STORAGECONFIG_GetNvramEDIDConfig (_out_ NVRAM_EDID_CONFIG *edid_settings);
void STORAGECONFIG_GetNvramScartSettings (_out_ NVRAM_SCART_SETTINGS *scart_settings);
void STORAGECONFIG_RecommendationSettings(_in_out_ NVRAM_RECOMMENDATION_SETTINGS *nv_recommendation_settings, _in_ ULONG field_reset_mask);
void STORAGECONFIG_EULASettings(_in_ USHORT client_index, _out_ NVRAM_EULA_SETTINGS *nv_eula_settings);
void STORAGECONFIG_MOCASettings(_in_out_ NVRAM_MOCA_SETTINGS *nv_moca_settings, _in_ ULONG field_reset_mask);
void STORAGECONFIG_NUANCESettings(_out_ NVRAM_NUANCE_SETTINGS *nv_nuance_settings,_in_ ULONG field_reset_mask);
void STORAGECONFIG_WIFIAPSettings(_in_out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *nv_wifi_ap_settings, _in_ ULONG field_reset_mask);
XSTATUS STORAGECONFIG_GetODUReprogramInfo(STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info_default);
void STORAGECONFIG_GetNonStdNITPID(USHORT *non_std_nit_pid);
void STORAGECONFIG_GetOnScreenLangEnabled(UBYTE *lang_enabled);
STATUS STORAGECONFIG_GetUserConfig(_in_ USHORT client_index, _out_ NVRAM_USER *nv_user);

#ifdef FEATURE_HDMI_CEC_SUPPORT
void STORAGECONFIG_GetHDMICECSettings(_out_ NVRAM_HDMI_CEC_SETTINGS *nv_cec);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#endif /* _STORAGECONFIG_H_ */

