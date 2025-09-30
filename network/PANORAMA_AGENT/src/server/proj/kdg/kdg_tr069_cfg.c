/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "pan_common.h"
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_params.h"
#include "kdg_dcf_cfg.h"
#include "rg_conf_entries.h"
#include "mt_cwmp.h"
#include "cwmp_soap_strings.h"
#include "pan_cmd.h"
#include "cwmp_soap_encoder.h"
#include <string.h>

/************************************************************************/
/* Static Funcs														 */
/************************************************************************/
static void *kabeldeutschland_com_command(void *context, xml_t **args, cwmp_session_t *sess);
static void kabeldeutschland_com_command_completion(char *cmd_key, uint32_t stat);


#define NAME_PREFIX_DATA		"Device.X_KABELDEUTSCHLAND-COM_Data."
#define NAME_PREFIX_DEVINFO	 "Device.DeviceInfo."
#define NAME_PREFIX_MGMT_SERVER 	 "Device.ManagementServer."

const char* currentIpParamName = NAME_PREFIX_DATA "ActiveIPAddress";

static TR069_CFG_PARAM params[] = {
    { NAME_PREFIX_DATA "CurrentState.AspectRatio",					   PAN_PARAM_S_SETTINGS_ASPECT_RATIO,				"r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.AudioDecoder.ErrorsCount",		  PAN_PARAM_U_AUDIO_DEC_ERR_COUNT,				  "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.AudioOn",						   PAN_PARAM_B_AUDIO_PRESENCE,					   "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.AudioVolume",					   PAN_PARAM_U_SETTINGS_AUDIO_VOLUME,				"r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.Channel",						   PAN_PARAM_S_SETTINGS_CHANNEL,					 "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.FanSpeed",						  PAN_PARAM_I_INFO_FAN_SPEED,					   "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.HDCP.Status",					   PAN_PARAM_S_HDCP_STATUS,						  "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.Resolution",				   PAN_PARAM_S_HDMI_CURRENT_RESOLUTION,			  "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedAudioModes.%u.Type",  PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODE_i_TYPE,	 "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedVideoModes.%u.Type",  PAN_PARAM_S_HDMI_SUPPORTED_VIDEO_MODE_i_TYPE,	 "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.SCARTPresenseOn",				   PAN_PARAM_B_SETTINGS_SCART_PRESENCE_ON,		   "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.Temperature",					   PAN_PARAM_I_INFO_STB_TEMPERATURE,				 "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.TV.Manufacturer",				   PAN_PARAM_S_HDMI_MANUFACTURER,					"r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.TV.Model",						  PAN_PARAM_S_HDMI_MODEL,						   "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.USB.%u.DeviceID",				   PAN_PARAM_S_USB_i_DEVICE_ID,					  "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.USB.%u.Status",					 PAN_PARAM_S_USB_i_STATUS,						 "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.USB.%u.VendorID",				   PAN_PARAM_S_USB_i_VENDOR_ID,					  "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.VideoDecoder.AVSyncErrorsCount",	PAN_PARAM_U_VIDEO_DEC_AV_SYNC_ERR_COUNT,		  "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.VideoDecoder.DecodeErrorsCount",	PAN_PARAM_U_VIDEO_DEC_DECODE_ERR_COUNT,		   "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.VideoOn",						   PAN_PARAM_B_VIDEO_DEC_ON,						 "r", true, false},
	{ NAME_PREFIX_DATA "CurrentState.HDD.%u.ErrorsCountAlarm",			 PAN_PARAM_B_HDD_i_ERR_COUNT,					   "r", true, false},
	{ NAME_PREFIX_DATA "IPSpeedtest",									PAN_PARAM_I_TEST_IP_SPEED_RESULT,				 "r", true, false},
	{ NAME_PREFIX_DATA "ActiveIPAddress",								PAN_PARAM_S_ACTIVE_LAN_IP,						   "r", true, true},
	{ NAME_PREFIX_DATA "ActiveMACAddress",							   PAN_PARAM_S_ACTIVE_LAN_MAC_ADDRESS,			   "r", true, true},
	{ NAME_PREFIX_DATA "LAN.DefaultGateway",							 PAN_PARAM_S_ACTIVE_LAN_DEFAULT_GATEWAY,		   "r", true, false},
	{ NAME_PREFIX_DATA "LAN.DNSServers",								 PAN_PARAM_S_ACTIVE_LAN_DNS,					   "r", true, false},
	{ NAME_PREFIX_DATA "LAN.IPAddress",								  PAN_PARAM_S_LAN_DEV_IP,						   "r", true, false},
	{ NAME_PREFIX_DATA "LAN.MACAddress",								 PAN_PARAM_S_LAN_DEV_MAC_ADDRESS,				   "r", true, false},
	{ NAME_PREFIX_DATA "LAN.Stats.ConnectionUpTime",					 PAN_PARAM_U_ACTIVE_LAN_UP_TIME,				   "r", true, false},
	{ NAME_PREFIX_DATA "LAN.Stats.TotalBytesReceived",				   PAN_PARAM_U_ACTIVE_LAN_BYTES_RECEIVED,			"r", true, false},
	{ NAME_PREFIX_DATA "LAN.Stats.TotalBytesSent",					   PAN_PARAM_U_ACTIVE_LAN_BYTES_SENT,				"r", true, false},
	{ NAME_PREFIX_DATA "LAN.Stats.TotalPacketsReceived",				 PAN_PARAM_U_ACTIVE_LAN_PACKETS_RECEIVED,		  "r", true, false},
	{ NAME_PREFIX_DATA "LAN.Stats.TotalPacketsSent",					 PAN_PARAM_U_ACTIVE_LAN_PACKETS_SENT,			  "r", true, false},
	{ NAME_PREFIX_DATA "LAN.SubnetMask",								 PAN_PARAM_S_ACTIVE_LAN_NETMASK,				   "r", true, false},
	{ NAME_PREFIX_DATA "NetworkServices.APP.Available",				  PAN_PARAM_B_NETWORK_SERVICES_APP_AVAILABLE,	   "r", true, false},
	{ NAME_PREFIX_DATA "NetworkServices.APP.Resolved",				   PAN_PARAM_B_NETWORK_SERVICES_APP_RESOLVED,		"r", true, false},
	{ NAME_PREFIX_DATA "NetworkServices.DNS.Available",				  PAN_PARAM_B_NETWORK_SERVICES_DNS_AVAILABLE,	   "r", true, false},
	{ NAME_PREFIX_DATA "NetworkServices.SRM.Available",				  PAN_PARAM_B_NETWORK_SERVICES_SRM_AVAILABLE,	   "r", true, false},
	{ NAME_PREFIX_DATA "NetworkServices.SRM.Resolved",				   PAN_PARAM_B_NETWORK_SERVICES_SRM_RESOLVED,		"r", true, false},
	{ NAME_PREFIX_DATA "NetworkServices.TestDate",					   PAN_PARAM_D_NETWORK_SERVICES_TEST_DATE,		   "r", true, false},
	{ NAME_PREFIX_DATA "Services.EPG.Data.NumberOfDays",				 PAN_PARAM_U_EPG_DATA_NUMBER_OF_DAYS,			  "r", true, false},
	{ NAME_PREFIX_DATA "Services.EPG.Data.NumberOfServices",			 PAN_PARAM_U_EPG_DATA_NUMBER_OF_SERVICES,		  "r", true, false},
	{ NAME_PREFIX_DATA "Services.EPG.Data.TestDate",					 PAN_PARAM_D_EPG_DATA_TEST_DATE,				   "r", true, false},
	{ NAME_PREFIX_DATA "Services.EPG.Status",							PAN_PARAM_S_EPG_STATUS,						   "r", true, false},
	{ NAME_PREFIX_DATA "Services.EPG.TestDate",						  PAN_PARAM_D_EPG_TEST_DATE,						"r", true, false},
	{ NAME_PREFIX_DATA "Settings.Audio.DolbyDigitalOnHDMI",			  PAN_PARAM_B_AUDIO_DOLBY_HDMI,					 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Audio.DolbyDigitalOnSPDIF",			 PAN_PARAM_B_AUDIO_DOLBY_SPDIF,					"r", true, false},
	{ NAME_PREFIX_DATA "Settings.Audio.OutputType",					  PAN_PARAM_S_AUDIO_OUTPUT_TYPE,					"r", true, false},
	{ NAME_PREFIX_DATA "Settings.Language.Choice",					   PAN_PARAM_S_SETTINGS_LANGUAGE_CHOICE,			 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Language.SubtitlesOn",				  PAN_PARAM_B_SETTINGS_SUBTITLES_ON,				"r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.LastNetworkScan",	PAN_PARAM_D_NETWORK_INFO_LAST_SCAN,			   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.NetworkIdName",	  PAN_PARAM_S_NETWORK_INFO_ID,					  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.NumberOfRadioChannels", PAN_PARAM_U_NETWORK_INFO_RADIO_CHANNELS_NUM,   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.NumberOfTVChannels", PAN_PARAM_U_NETWORK_INFO_TV_CHANNELS_NUM,		 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.ServiceGroupID",	 PAN_PARAM_S_NETWORK_INFO_SERVICE_GROUP_ID,		"r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.Tuner.%u.BER",	   PAN_PARAM_U_NETWORK_INFO_TUNER_i_BER,			 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.Tuner.%u.Frequency", PAN_PARAM_U_NETWORK_INFO_TUNER_i_FREQUENCY,	   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.Tuner.%u.Modulation",PAN_PARAM_S_NETWORK_INFO_TUNER_i_MODULATION,	  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.Tuner.%u.SignalLevel", PAN_PARAM_I_NETWORK_INFO_TUNER_i_SIGNAL_STRENGTH, "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequency.%u.Frequency", PAN_PARAM_U_NETWORK_INFO_VOD_FREQUENCY_i_FREQUENCY, "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequency.%u.Modulation", PAN_PARAM_S_NETWORK_INFO_VOD_FREQUENCY_i_MODULATION, "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequency.%u.SignalLevel", PAN_PARAM_I_NETWORK_INFO_VOD_FREQUENCY_i_SIGNAL_LEVEL, "r", true, false},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequency.%u.BER", PAN_PARAM_U_NETWORK_INFO_VOD_FREQUENCY_i_BER, "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.AVSwitchingOn",				 PAN_PARAM_B_SETTINGS_AV_SWITCHING_ON,			 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.BannerTimeout",				 PAN_PARAM_U_SETTINGS_BANNER_TIMEOUT,			  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.EntitledChannelsOnly",		  PAN_PARAM_B_SETTINGS_ENTITLED_CHANNELS_ONLY,	  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.HDMIResolution",				PAN_PARAM_S_SETTINGS_HDMI_RESOLUTION,			 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.OSDTransparency",			   PAN_PARAM_U_SETTINGS_OSD_TRANSPARENCY,			"r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.SCART.TV.Format",			   PAN_PARAM_S_SETTINGS_SCART_TV_FORMAT,			 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.SCART.VCR.Format",			  PAN_PARAM_S_SETTINGS_SCART_VCR_FORMAT,			"r", true, false},
	{ NAME_PREFIX_DATA "Settings.Picture.StartChannelOn",				PAN_PARAM_B_INFO_START_CHANNEL_ON,				"r", true, false},
	{ NAME_PREFIX_DATA "Settings.SmartCard.CA.ProjectName",			  PAN_PARAM_S_SMARTCARD_CA_PROJ_NAME,			   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SmartCard.CA.Version",				  PAN_PARAM_S_SMARTCARD_CA_VERSION,				 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SmartCard.CA.NUID",			 PAN_PARAM_S_SMARTCARD_CA_NUID,				   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SmartCard.CA.SerialNumber",		 PAN_PARAM_S_SMARTCARD_CA_SERIAL_NUMBER,		   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SmartCard.Card.SerialNumber",		   PAN_PARAM_S_SMARTCARD_SERIAL_NUMBER,			  "r", true, true},
	{ NAME_PREFIX_DATA "Settings.SmartCard.Card.Status",				 PAN_PARAM_S_SMARTCARD_STATUS,					 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SmartCard.Card.Version",				PAN_PARAM_S_SMARTCARD_VERSION,					"r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.BrandName",		   PAN_PARAM_S_INFO_MANUFACTURER,					"r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.LastSWUpdate",		PAN_PARAM_D_INFO_LAST_SW_UPDATE,				  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.ModelName",		   PAN_PARAM_S_INFO_MODEL_NAME,					  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.ProgramGuideEntitled", PAN_PARAM_B_INFO_PROGRAM_GUIDE_ENTITLED,		 "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.ProgramGuideLastUpdate", PAN_PARAM_D_INFO_PROGRAM_GUIDE_LAST_UPDATE,	"r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.SerialNumber",		PAN_PARAM_S_INFO_SERIAL_NUMBER,				   "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.SoftwareVersion",	 PAN_PARAM_S_INFO_SW_VERSION,					  "r", true, false},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.FreeDiskSpace",		 VIRTUAL_PARAM_U_HDD_FREE_SPACE,				   "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.Log.%u.BER",		 PAN_PARAM_U_TEST_SIGNAL_ADVANCED_LOG_i_BER,	   "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.Log.%u.Frequency",   PAN_PARAM_U_TEST_SIGNAL_ADVANCED_LOG_i_FREQUENCY, "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.Log.%u.Modulation",  PAN_PARAM_S_TEST_SIGNAL_ADVANCED_LOG_i_MODULATION,"r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.Log.%u.SignalStrength", PAN_PARAM_I_TEST_SIGNAL_ADVANCED_LOG_i_SIGNAL_STRENGTH, "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.TestDate",		   PAN_PARAM_D_TEST_SIGNAL_ADVANCED_DATE,			"r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.LogNumberOfEntries", PAN_PARAM_I_TEST_SIGNAL_ADVANCED_NUM_ENTRIES,	 "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.Log.%u.BER",		 PAN_PARAM_U_TEST_SIGNAL_STANDARD_LOG_i_BER,	   "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.Log.%u.Frequency",   PAN_PARAM_U_TEST_SIGNAL_STANDARD_LOG_i_FREQUENCY, "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.Log.%u.Modulation",  PAN_PARAM_S_TEST_SIGNAL_STANDARD_LOG_i_MODULATION,"r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.Log.%u.SignalStrength", PAN_PARAM_I_TEST_SIGNAL_STANDARD_LOG_i_SIGNAL_STRENGTH, "r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.TestDate",		   PAN_PARAM_D_TEST_SIGNAL_STANDARD_DATE,			"r", true, false},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.LogNumberOfEntries", PAN_PARAM_I_TEST_SIGNAL_STANDARD_NUM_ENTRIES,	 "r", true, false},
	{ NAME_PREFIX_DATA "WLAN.Encryption",								PAN_PARAM_S_WLAN_ENCRYPTION,					  "r", true, false},
	{ NAME_PREFIX_DATA "WLAN.IPAddress",								 PAN_PARAM_S_WLAN_IP,							   "r", true, false},
	{ NAME_PREFIX_DATA "WLAN.MACAddress",								PAN_PARAM_S_WLAN_MAC_ADDRESS,					 "r", true, false},
	{ NAME_PREFIX_DATA "WLAN.SignalStrength",							PAN_PARAM_U_WLAN_SIGNAL_STRENGTH,				 "r", true, false},
	{ NAME_PREFIX_DATA "WLAN.SSID",						 PAN_PARAM_S_WLAN_SSID,							   "r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.TimeStamp",		 VIRTUAL_PARAM_D_SIGNAL_LOG_i_TUNER_i_TIMESTAMP,	"r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.Frequency",		 VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY,	"r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.SignalStrength",  VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_STRENGTH,	"r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.Modulation",		 VIRTUAL_PARAM_S_SIGNAL_LOG_i_TUNER_i_MODULATION,	"r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.SignalQuality",   VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_QUALITY,	"r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.Standby",		 VIRTUAL_PARAM_B_SIGNAL_LOG_i_IN_STANDBY,	"r", true, false},
	{ NAME_PREFIX_DATA "Monitor.Temperature.MaximumValueTimeSec",		 VIRTUAL_PARAM_U_TIME_OVER_MAX_TEMP,		"r", true, false},
	{ NAME_PREFIX_DATA "IP_Connectivity_Available", PAN_PARAM_B_ACTIVE_LAN_AVAILABLE, "r", true, false},
	{ NAME_PREFIX_DATA "LastEmmTriggeredCommand", PAN_PARAM_S_LAST_EMM_TRIGGERED_CMD, "r", true, false},
    { NAME_PREFIX_DATA "LastEmmTriggeredCommandTimeStamp", PAN_PARAM_D_LAST_EMM_TRIGGERED_CMD_TIMESTAMP, "r", true, false},
	{ NAME_PREFIX_DEVINFO "UpTime", PAN_PARAM_U_PAN_UpTime, "r", false, false},
	{ NAME_PREFIX_DEVINFO "DeviceStatus", PAN_PARAM_E_PAN_DeviceStatus, "r", false, false},
	{ NAME_PREFIX_DEVINFO "Description", PAN_PARAM_S_PAN_Description, "r", false, false},
	{ NAME_PREFIX_MGMT_SERVER "ConnectionRequestPassword", PAN_PARAM_S_PAN_ConnectionRequestPassword, "rw", false, false},
	{ NAME_PREFIX_MGMT_SERVER "ConnectionRequestURL", PAN_PARAM_S_PAN_ConnectionRequestURL, "r", true, true},
	{ NAME_PREFIX_MGMT_SERVER "ConnectionRequestUsername", PAN_PARAM_S_PAN_ConnectionRequestUsername, "rw", false, false},
	{ NAME_PREFIX_MGMT_SERVER "ParameterKey", PAN_PARAM_S_PAN_ParameterKey, "r", false, true},
        { NAME_PREFIX_MGMT_SERVER "PeriodicInformEnable", PAN_PARAM_B_PAN_PeriodicInformEnable, "rw", false, false},
	{ NAME_PREFIX_MGMT_SERVER "PeriodicInformInterval", PAN_PARAM_U_PAN_PeriodicInformInterval, "rw", false, false},
	{ NAME_PREFIX_MGMT_SERVER "PeriodicInformTime", PAN_PARAM_D_PAN_PeriodicInformTime, "rw", false, false},
	{ NAME_PREFIX_MGMT_SERVER "URL", PAN_PARAM_S_PAN_URL, "rw", false, false},
	{ NAME_PREFIX_DEVINFO "ProvisioningCode", PAN_PARAM_S_PROJ_ProvisioningCode, "rw", false, true},
	{ "Device.DeviceSummary", PAN_PARAM_S_PAN_DeviceSummary, "r", false, true},
	{ NAME_PREFIX_DEVINFO "Manufacturer", PAN_PARAM_S_INFO_MANUFACTURER, "r", false, false},
	{ NAME_PREFIX_DEVINFO "ManufacturerOUI", PAN_PARAM_S_INFO_MANUFACTURER_OUI, "r", false, false},
	{ NAME_PREFIX_DEVINFO "ProductClass", PAN_PARAM_S_INFO_PRODUCT_CLASS, "r", false, false},
	{ NAME_PREFIX_DEVINFO "SerialNumber", PAN_PARAM_S_INFO_SERIAL_NUMBER, "r", false, false},
	{ NAME_PREFIX_DEVINFO "HardwareVersion", PAN_PARAM_S_INFO_HW_VERSION, "r", false, true},
	{ NAME_PREFIX_DEVINFO "ModelName", PAN_PARAM_S_INFO_MODEL_NAME, "r", false, false},
	{ NAME_PREFIX_DEVINFO "SoftwareVersion", PAN_PARAM_S_INFO_SW_VERSION, "r", false, true},
	{ NAME_PREFIX_DEVINFO "AdditionalSoftwareVersion", PAN_PARAM_S_INFO_ADDITIONAL_SW_VERSION, "r", false, false},
	{ NAME_PREFIX_DEVINFO "AdditionalHardwareVersion", PAN_PARAM_S_INFO_ADDITIONAL_HW_VERSION, "r", false, false},
	{ NAME_PREFIX_DEVINFO "EnabledOptions", PAN_PARAM_S_INFO_ENABLED_OPTIONS, "r", false, false},
     	{ NAME_PREFIX_MGMT_SERVER "Username", PAN_PARAM_S_PROJ_Username, "rw", false, false},
     	{ NAME_PREFIX_MGMT_SERVER "Password", PAN_PARAM_S_PROJ_Password, "rw", false, false},
        { NAME_PREFIX_DATA "WLAN.MonitorTestDate", PAN_PARAM_D_WLAN_MON_TEST_DATE, "r", false, false},
        { NAME_PREFIX_DATA "WLAN.Monitor.%u.SSID", PAN_PARAM_S_WLAN_MON_NETWORK_i_SSID, "r", false, false},
        { NAME_PREFIX_DATA "WLAN.Monitor.%u.BSSID", PAN_PARAM_S_WLAN_MON_NETWORK_i_BSSID, "r", false, false},
        { NAME_PREFIX_DATA "WLAN.Monitor.%u.SignalStrength", PAN_PARAM_U_WLAN_MON_NETWORK_i_SIGNAL_STRENGTH, "r", false, false},
        { NAME_PREFIX_DATA "WLAN.Monitor.%u.WPSSupport", PAN_PARAM_B_WLAN_MON_NETWORK_i_WPS_SUPPORTED, "r", false, false},
        { NAME_PREFIX_DATA "WLAN.Monitor.%u.EncryptionType", PAN_PARAM_S_WLAN_MON_NETWORK_i_ENCRYPTION_TYPE, "r", false, false},
        { NAME_PREFIX_DATA "WLAN.Monitor.%u.ChannelNumber", PAN_PARAM_U_WLAN_MON_NETWORK_i_CHANNEL_NUMBER, "r", false, false},
        /*NEW SignalMonitoring params*/
        { NAME_PREFIX_DATA "Monitor.Signal.LoggingInterval", PAN_PARAM_U_MON_SignalLoggingInterval, "rw", true, false},     
        { NAME_PREFIX_DATA "Monitor.Signal.LoggingIntervalFallbackDuration", PAN_PARAM_U_MON_SignalLogFallbackDuration, "rw", false, false},
        { NAME_PREFIX_DATA "Monitor.Signal.RFLoggingWindowFullCounter", PAN_PARAM_U_MON_SignalRFLogFullCouner, "r", true, false},
        { NAME_PREFIX_DATA "Monitor.Signal.LoggingIntervalEndDate", PAN_PARAM_D_MON_LogIntervalEndDate, "r", false, false},
        { NAME_PREFIX_DATA "Services.EPG.Data.Availability", PAN_PARAM_S_EPG_DataAvailability, "r", false, false},
        { NAME_PREFIX_DATA "Services.EPG.Data.Version", PAN_PARAM_U_EPG_DataVersion, "r", false, false},
        
    

};

TR069_CFG_PARAM_LIST g_tr069CfgParamList = {
	.param = params,
	.num = sizeof(params)/sizeof(params[0])
};

static TR069_CFG_OBJECT objects[] = {
	{ NAME_PREFIX_DATA, PAN_PARAM_NULL, 0},
        { NAME_PREFIX_DEVINFO, PAN_PARAM_NULL, 0},
        { NAME_PREFIX_MGMT_SERVER, PAN_PARAM_NULL, 0},
        {"Device.", PAN_PARAM_NULL, 0},
	{ NAME_PREFIX_DATA "CurrentState.",							  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.AudioDecoder.",				 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.HDCP.",						 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.",						 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedAudioModes.",	 PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODE_i_TYPE,				0},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedAudioModes.%u.",  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedVideoModes.",	 PAN_PARAM_S_HDMI_SUPPORTED_VIDEO_MODE_i_TYPE,				0},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedVideoModes.%u.",  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.TV.",						   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.USB.",						  PAN_PARAM_S_USB_i_VENDOR_ID,								 0},
	{ NAME_PREFIX_DATA "CurrentState.USB.%u.",					   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.VideoDecoder.",				 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "CurrentState.HDD.",						  PAN_PARAM_B_HDD_i_ERR_COUNT,								 0},
	{ NAME_PREFIX_DATA "CurrentState.HDD.%u.",					   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "LAN.",									   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "LAN.Stats.",								 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "NetworkServices.",						   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "NetworkServices.APP.",					   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "NetworkServices.DNS.",					   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "NetworkServices.SRM.",					   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Services.",								  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Services.EPG.",							  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Services.EPG.Data.",						 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.",								  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.Audio.",							PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.Language.",						 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.",			   PAN_PARAM_NULL,											  0},
	/* IMPORTANT: number of tuners MUST be resolved with PAN_PARAM_U_NETWORK_INFO_TUNER_i_FREQUENCY and not any other param */
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.Tuner.",		 PAN_PARAM_U_NETWORK_INFO_TUNER_i_FREQUENCY,				  0},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.Tuner.%u.",	  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequency.",  VIRTUAL_PARAM_U_DUMMY_VOD_FREQUENCY_i,					   0},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequency.%u.",PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.Picture.",						  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.Picture.SCART.",					PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.Picture.SCART.TV.",				 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.Picture.SCART.VCR.",				PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.SmartCard.",						PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.SmartCard.CA.",					 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.SmartCard.Card.",				   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Settings.SystemInformation.",				PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "SignalMeasurements.",						PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.",			   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.Log.",		   VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_ADVANCED_i,				0},
	{ NAME_PREFIX_DATA "SignalMeasurements.Advanced.Log.%u.",		PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.",			   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.Log.",		   VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_STANDARD_i,				0},
	{ NAME_PREFIX_DATA "SignalMeasurements.Standard.Log.%u.",		PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "WLAN.",									  PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.%u.",			 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.Tuner.",				 VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY,			  1},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.%u.",					 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Monitor.Signal.Log.",						 VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY,			  0},
	{ NAME_PREFIX_DATA "Monitor.Signal.",							 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Monitor.Temperature.",					   PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "Monitor.",			  					 PAN_PARAM_NULL,											  0},
	{ NAME_PREFIX_DATA "WLAN.Monitor.",					 PAN_PARAM_S_WLAN_MON_NETWORK_i_SSID,											  0},
	{ NAME_PREFIX_DATA "WLAN.Monitor.%u.",					 PAN_PARAM_NULL,											  0},
};

struct TR069_CFG_OBJECT_LIST g_tr069CfgObjectList = {
	.objects = objects,
	.len = sizeof(objects)/sizeof(objects[0])
};

static TR069_CFG_NUMBER_PARAM numberParams[] = {
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedAudioModesNumberOfEntries", PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODE_i_TYPE, 0},
	{ NAME_PREFIX_DATA "CurrentState.HDMI.SupportedVideoModesNumberOfEntries", PAN_PARAM_S_HDMI_SUPPORTED_VIDEO_MODE_i_TYPE, 0},
	{ NAME_PREFIX_DATA "CurrentState.USBNumberOfDevices", PAN_PARAM_S_USB_i_VENDOR_ID, 0},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.TunerNumberOfEntries", PAN_PARAM_U_NETWORK_INFO_TUNER_i_FREQUENCY, 0},
	{ NAME_PREFIX_DATA "CurrentState.HDDNumberOfEntries", PAN_PARAM_B_HDD_i_ERR_COUNT, 0},
	{ NAME_PREFIX_DATA "Monitor.Signal.NumberOfTimeStamps", VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY, 0},
	{ NAME_PREFIX_DATA "Monitor.Signal.NumberOfTuner", VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY, 1},
	{ NAME_PREFIX_DATA "Settings.NetworkInformation.VODFrequencyNumberOfEntries", PAN_PARAM_U_NETWORK_INFO_VOD_FREQUENCY_i_FREQUENCY, 0},
	{ NAME_PREFIX_DATA "WLAN.MonitorNumberOfNetworks", PAN_PARAM_S_WLAN_MON_NETWORK_i_SSID, 0},
};

struct TR069_CFG_NUMBER_PARAM_LIST g_tr069CfgNumberParamsList = {
	.params = numberParams,
	.len = sizeof(numberParams)/sizeof(numberParams[0])
};

num2str_t g_tr069CfgCwmpEvents[] = {
	{ CWMP_EVENT_CODE_M_X_KABELDEUTSCHLAND_COM_Command, "M X_KABELDEUTSCHLAND-COM_Command" },
};
lookup_t event_codes_proj_lookup = {.table = g_tr069CfgCwmpEvents, .len = ARRAY_SIZE(g_tr069CfgCwmpEvents)};

cwmp_session_methods_t g_tr069CfgRpcHandlers[] = {
	{ .method_string="X_KABELDEUTSCHLAND-COM_Command", .func=kabeldeutschland_com_command },
	{ NULL }
};

/*struct TR069_CFG_GENERIC_PARAMS_Tag g_tr069CfgGenericParams =
{
	.currentIP = {PAN_PARAM_S_ACTIVE_LAN_IP, NULL},
	.devInfo_AdditionalHardwareVersion = {PAN_PARAM_S_INFO_ADDITIONAL_HW_VERSION, NULL}
        };*/

/*const char *g_tr069CfgForcedActiveParams[] = {
	NULL
        };*/

/*static const char *stdParams[] = {
	DEV_INFO_AdditionalSoftwareVersion,
	DEV_INFO_AdditionalHardwareVersion,
       
        };*/
//TR069_CFG_STD_OBJ_LIST(stdParams);

static void *kabeldeutschland_com_command(void *context, xml_t **args, cwmp_session_t *sess){
	char *command = NULL;
	char *command_key = NULL;
	int notify_complete = 0;
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	xml_t *response = xml_alloc(CWMP_NS("X_KABELDEUTSCHLAND-COM_CommandResponse"));

	PANOS_DECLARE_FUNCTION("kabeldeutschland_com_command");

	command = xml_get_str(args, "Command");
	command_key = xml_get_str(args, "CommandKey");
	notify_complete = xml_get_bool(args, "NotifyComplete");

	PANOS_LOG_INFO("command=%s cmd_key=%s notify_complete=%d", command, command_key, notify_complete);

	stat = PAN_CMD_Exec (command, "", command_key, notify_complete, kabeldeutschland_com_command_completion);
	if (stat == PAN_STATUS_INVALID_ARGUMENTS) {
		cwmp_soap_encode_fault(&response, CWMP_ERR_INVALID_ARGS, NULL ); /* 9003 */
	}
	else if (stat == PAN_STATUS_FAILURE)	{
		cwmp_soap_encode_fault(&response, CWMP_ERR_INTERNAL_ERROR, NULL ); /* 9002 */
	}

	cwmp_session_method_return(sess, response);

	return NULL;
}

static void kabeldeutschland_com_command_completion(char *cmd_key, uint32_t stat){
	PANOS_DECLARE_FUNCTION("kabeldeutschland_com_command_completion");
	PANOS_LOG_INFO("cmd_key=%s", cmd_key);
	//for now we are not using stat
	mt_cwmp_init_transaction(CWMP_EVENT_CODE_M_X_KABELDEUTSCHLAND_COM_Command, cmd_key);
}

/*SYSTEM_STATUS TR069_CFG_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	PANOS_DECLARE_FUNCTION("TR069_CFG_Init");
	stat = KDG_ACS_URL_Init(); E(stat);
	stat = PAN_STATUS_OK;
E_EXIT:
	return stat;
}

void TR069_CFG_Term(void){
	KDG_ACS_URL_Term();
        }*/

