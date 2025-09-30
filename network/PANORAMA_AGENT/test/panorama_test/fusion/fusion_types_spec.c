#include "stub_defs.h"

/* primitive */

NEW_STUB_TYPE_SPEC(xint64_t, 0, {"%lld", NULL});
NEW_STUB_TYPE_SPEC(PCAT_VIEW_CLIENT_ID, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SYSTEM_STATUS, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SYSTEMCOMMON_DEVICE_HANDLE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PDM_DEVICES_DeviceType, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PDM_FP_STATE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PDM_FP_HANDLE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SYSTEMSTRING_Handle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(_Bool, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PCAT_VIEW_VALUE_LIST, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PCAT_VIEW_SPEC_HANDLE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SYSTEMTIME_TIMEDATE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_SessionHandle,0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SYSTEMLANG_ISO639, 0,  {"%hd", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_LangHandle, 0,  {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_TerminalHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_UIHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_ListenerHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_RecordHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_CAHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_AccountHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_TERMINAL_PictureFormat, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_TERMINAL_VideoResolution, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SPM_API_Network_ConnectionStatus, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SPM_API_FrontEnd_StatusHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SPM_API_SYSTEM_PVR_STATE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(RMF_QUOTA_ListenerRequestHandle, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SPM_API_Network_MacAddress, 0, {"%c", NULL});
NEW_STUB_TYPE_SPEC(SPM_Network_InterfaceType, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SIM_SI_CLIENT_SESSION_HANDLE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SIM_SI_DBASE_HANDLE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SIM_SI_REQUEST_HANDLE, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(NCM_SESSION_Handle_t, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(NCM_IF_Name_t, 0, {"%c", NULL});
NEW_STUB_TYPE_SPEC(NCM_Wifi_PowerState_t, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(SPM_API_SSU_InfoHandle , 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_TERMINAL_PropId, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(PREFS_API_UI_PropId, 0, {"%d", NULL});


/* struct */

NEW_STUB_TYPE_SPEC(PDM_DEVICES_USBInfo, 8,
				                           {"%hd", "vendorId"},
									       {"%hd", "productId"},
                    					   {"%c", "usbClass"},
                 						   {"%c", "subClass"},
				                		   {"%c", "protocol"},
                						   {"%s", "serialNumber"},
				                		   {"%s", "uManufacturer"},
                						   {"%s", "uProduct"}
				   );
NEW_STUB_TYPE_SPEC(PDM_DEVICES_DeviceInfo, 6,
				                           {"%d", "deviceHandle"},
									       {"%d", "deviceType"},
                    					   {"%s", "deviceName"},
                 						   {"%c", "isSupported"},
				                		   {"%c", "isConnected"},
                						   {"%d", "lastEvent"},
				   );


NEW_STUB_TYPE_SPEC(PREFS_API_TERMINAL_EDID_INFO, 7,
												    {"%s", "model_name"},
												    {"%s", "id_manufacturer_id"},
													{"%d", "id_product_code"},
													{"%d", "id_serial_number"},
													{"%c", "week_of_manufacture"},
													{"%hd", "year_of_manufacture"},
													{"%d", "preferred_video_mode"}
                  );

NEW_STUB_TYPE_SPEC(SPM_API_Network_ConnectionStatistics, 5,
												    {"%d", "connection_uptime"},
													{"%d", "totalBytesSent"},
													{"%d", "totalBytesReceived"},
												    {"%d", "totalPacketsSent"},
													{"%d", "totalPacketsReceived"}
 );

NEW_STUB_TYPE_SPEC(SPM_API_Network_MainConnConf, 6,
												    {"%d", "dhcp_on"},
												    {"%d", "ip_address"},
													{"%d", "subnet_mask"},
													{"%d", "gateway"},
												    {"%d", "primary_dns"},
													{"%d", "secondary_dns"}
);

NEW_STUB_TYPE_SPEC(NCM_DHCP_ALG_Config_t, 1,
												    {"%d", "isEnabled"},
													//{"%d", "other"},
);

NEW_STUB_TYPE_SPEC(NCM_Interface_t, 3,
												    {"%s", "name"},
												    {"%d", "type"},
													{"%d", "accessMethod"},
);

NEW_STUB_TYPE_SPEC(NCM_Wifi_InterfaceConfig_t, 2,
												    {"%d", "operatingMode"},
												    {"%s", "regulatoryDomain"},
);

NEW_STUB_TYPE_SPEC(NCM_Wifi_Capabilities_t, 1,
												    {"%d", "frequencyBands"},
);

NEW_STUB_TYPE_SPEC(NCM_Wifi_AP_Config_t, 5,
												    {"%d", "apStandard"},
												    {"%s", "apSSID"},
													{"%d", "apChannel"},
													//{"%d", "apBroadcastSSID"},
													{"%d", "apEncryption.encryptionType"},
													{"%d", "apConnectionKey.encryptionType"},
													//{"%d", "apConnectionKey.apWPSConfig"},
);

NEW_STUB_TYPE_SPEC(NCM_Wifi_AP_Information_t, 2,
												    {"%d", "primaryChannel"},
												    {"%d", "rxSignalLevel"},
);


NEW_STUB_TYPE_SPEC(NCM_IF_TransportPhysicalSettings_t, 2,
													{"%d", "speed"},
                                                                                                 	{"%d", "duplex"},
);

NEW_STUB_TYPE_SPEC(NCM_Wifi_AP_t, 1,
												    {"%s", "SSID"},
													//{"%d", "BSSID"},
);

NEW_STUB_TYPE_SPEC(NCM_Wifi_Connect_t, 1,
												    {"%d", "encryptionType"},
													//{"%d", "u"},
);

NEW_STUB_TYPE_SPEC(NCM_DHCP_ALG_Info_t, 1,
												    {"%d", "status"},
													//other things...
);

NEW_STUB_TYPE_SPEC(NCM_DHCP_ALG_Capabilities_t, 1,
												    {"%d", "maxInterfacesInConfig"}, /* just for the type... */
													//other things...
);



NEW_STUB_TYPE_SPEC(PDM_FS_DeviceInfo, 1,
												    {"%d", "state"},
													//{"%d", "other"},
);
