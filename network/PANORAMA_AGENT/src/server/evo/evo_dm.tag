@schema pattern, group, nickname, forcedString, forcedInform, notificationSupported, enumIndex
Device., MW, 
Device.DeviceInfo., MW, 
Device.DeviceInfo.Description, PAN, PAN_Description
Device.DeviceInfo.DeviceStatus, PAN, PAN_DeviceStatus
Device.DeviceInfo.FriendlyName, , FRIENDLY_NAME
Device.DeviceInfo.HardwareVersion, , STB_HW_VERSION, , true
Device.DeviceInfo.Manufacturer, , STB_MANUFACTURER
Device.DeviceInfo.ManufacturerOUI, , INFO_MANUFACTURER_OUI
Device.DeviceInfo.ModelName, , STB_MODEL_NAME
Device.DeviceInfo.ProductClass, PAN, PAN_ProductClass
Device.DeviceInfo.SerialNumber, , STB_ID
Device.DeviceInfo.SoftwareVersion, , STB_SW_VERSION, , true, 
Device.DeviceInfo.UpTime, PAN, PAN_UpTime
Device.DeviceInfo.X_NDS_COM_BootLoaderVersion, , STB_BOOT_LOADER_VERSION
Device.DeviceInfo.X_NDS_COM_CASTBID, , STB_CA_STB_ID
Device.DeviceInfo.X_NDS_COM_Country, , STB_COUNTRY
Device.DeviceInfo.X_NDS_COM_EPGDictionaryVersion, , X_NDS_COM_EPG_DICT_VERSION
Device.DeviceInfo.X_NDS_COM_EPGServiceAccount, , X_NDS_COM_EPG_SERVICE_ACCOUNT
Device.DeviceInfo.X_NDS_COM_EPGServiceGroupID, , X_NDS_COM_EPG_SERVICE_GROUP_ID
Device.DeviceInfo.X_NDS_COM_EPGVersion, , STB_EPG_VERSION
Device.DeviceInfo.X_NDS_COM_FOSProfile, , STB_FOS_PROFILE
Device.DeviceInfo.X_NDS_COM_LastMaintenance, , LAST_MAINTENANCE
Device.DeviceInfo.X_NDS_COM_LastSWDLStatus, , X_NDS_COM_LAST_SWDL_STATUS
Device.DeviceInfo.X_NDS_COM_LastSWDLTime, , X_NDS_COM_LAST_SWDL_TIME
Device.DeviceInfo.X_NDS_COM_ManufacturerId, , STB_MANUFACTURER_ID
Device.DeviceInfo.X_NDS_COM_OperationalMode, , STB_OPERATIONAL_MODE
Device.DeviceInfo.X_NDS_COM_OperatorSerialNumber, , STB_OPERATOR_SN
Device.DeviceInfo.X_NDS_COM_STBMACAddress, , X_NDS_COM_STB_MAC_ADDRESS
Device.DeviceInfo.X_NDS_COM_SWImageId, , STB_SW_IMAGE_ID
Device.DeviceInfo.X_NDS_COM_Standby, , STANDBY, true
Device.DeviceInfo.X_NDS_COM_UsageId, , X_NDS_COM_USAGE_ID
Device.DeviceSummary, PAN, PAN_DeviceSummary, true
Device.ManagementServer., PAN, PAN
Device.ManagementServer.ConnectionRequestPassword, , ConnectionRequestPassword
Device.ManagementServer.ConnectionRequestURL, , ConnectionRequestURL, , true, true
Device.ManagementServer.ConnectionRequestUsername, , ConnectionRequestUsername
Device.ManagementServer.ParameterKey, , ParameterKey, , true
Device.ManagementServer.PeriodicInformEnable, , PeriodicInformEnable
Device.ManagementServer.PeriodicInformInterval, , PeriodicInformInterval
Device.ManagementServer.PeriodicInformTime, , PeriodicInformTime
Device.ManagementServer.URL, , URL
Device.ManagementServer.UpgradesManaged, , UpgradesManaged
Device.MoCA.Interface.{i}., MW, MOCA_i
Device.MoCA.Interface.{i}.CurrentOperFreq, , CURRENT_OPERATIONAL_FREQ
Device.MoCA.Interface.{i}.CurrentVersion, , CURRENT_VERSION
Device.MoCA.Interface.{i}.Enable, , ENABLE
Device.MoCA.Interface.{i}.FirmwareVersion, , FIRMWARE_VERSION
Device.MoCA.Interface.{i}.FreqCapabilityMask, , FREQ_SUPPORTED_MASK
Device.MoCA.Interface.{i}.HighestVersion, , HIGHEST_VERSION_SUPPORTED
Device.MoCA.Interface.{i}.LastChange, , LAST_CHANGE
Device.MoCA.Interface.{i}.MACAddress, , MAC_ADDRESS
Device.MoCA.Interface.{i}.Name, , NAME
Device.MoCA.Interface.{i}.NetworkCoordinator, , NC_NODE_ID
Device.MoCA.Interface.{i}.NodeID, , NODE_ID
Device.MoCA.Interface.{i}.PreferredNC, , PREFERRED_NC
Device.MoCA.Interface.{i}.PrivacyEnabled, , PRIVACY_ENABLED
Device.MoCA.Interface.{i}.PrivacyEnabledSetting, , PRIVACY_ENABLED_SETTING
Device.MoCA.Interface.{i}.Stats.BytesReceived, , BYTES_RECEIVED
Device.MoCA.Interface.{i}.Stats.BytesSent, , BYTES_SENT
Device.MoCA.Interface.{i}.Stats.PacketsReceived, , PACKETS_RECEIVED
Device.MoCA.Interface.{i}.Stats.PacketsSent, , PACKETS_SENT
Device.MoCA.Interface.{i}.Status, , STATUS
Device.MoCA.Interface.{i}.Upstream, , UPSTREAM
Device.MoCA.X_NDS_COM_Obj.FMR.{i}., MW, MOCA_FMR_i
Device.MoCA.X_NDS_COM_Obj.FMR.{i}.RxNodeID, , RX_NODE_ID
Device.MoCA.X_NDS_COM_Obj.FMR.{i}.RxNodeMAC, , RX_NODE_MAC
Device.MoCA.X_NDS_COM_Obj.FMR.{i}.TxNodeID, , TX_NODE_ID
Device.MoCA.X_NDS_COM_Obj.FMR.{i}.TxNodeMAC, , TX_NODE_MAC
Device.MoCA.X_NDS_COM_Obj.FMR.{i}.TxRate, , TX_RATE
Device.X_NDS_COM_Obj.AMSConfig., AMS, AMS
Device.X_NDS_COM_Obj.AMSConfig.EventClasses, , EVENT_CLASSES
Device.X_NDS_COM_Obj.AMSConfig.ForwardEventCount, , FORWARD_EVENT_COUNT
Device.X_NDS_COM_Obj.AMSConfig.ForwardIfEmpty, , FORWARD_IF_EMPTY
Device.X_NDS_COM_Obj.AMSConfig.ForwardInterval, , FORWARD_INTERVAL
Device.X_NDS_COM_Obj.AMSConfig.ForwardMethod, , FORWARD_METHOD
Device.X_NDS_COM_Obj.AMSConfig.ForwardRandomization, , FORWARD_RANDOMIZATION
Device.X_NDS_COM_Obj.AMSConfig.ForwardTimeout, , FORWARD_TIMEOUT
Device.X_NDS_COM_Obj.AMSConfig.ForwardURL, , FORWARD_URL
Device.X_NDS_COM_Obj.AMSConfig.MinLiveViewingDuration, , MIN_LIVE_VIEWING_DURATION
Device.X_NDS_COM_Obj.AMSConfig.MinPlaybackDuration, , MIN_PLAYBACK_DURATION
Device.X_NDS_COM_Obj.AMSConfig.MinSpeedChangeDuration, , MIN_SPEED_CHANGE_DURATION
Device.X_NDS_COM_Obj.AMSConfig.SampleID, , SAMPLE_ID
Device.X_NDS_COM_Obj.AVSettings., MW, AV
Device.X_NDS_COM_Obj.AVSettings.AnalogAudioOutput, , ANALOG_AUDIO_OUTPUT, true
Device.X_NDS_COM_Obj.AVSettings.AudioDescriptionFlag, , AUDIO_DESCTIPTION
Device.X_NDS_COM_Obj.AVSettings.AudioLanguage, , AUDIO_LANGUAGE, true
Device.X_NDS_COM_Obj.AVSettings.AudioOutput, , AUDIO_OUTPUT, true
Device.X_NDS_COM_Obj.AVSettings.ComponentResolution, , COMPONENT_RESOLUTION
Device.X_NDS_COM_Obj.AVSettings.DigitalAudioDolby, , DIGITAL_AUDIO_DOLBY
Device.X_NDS_COM_Obj.AVSettings.HDAspectRatio, , HD_ASPECT_RATIO
Device.X_NDS_COM_Obj.AVSettings.HDMIAudioDelay, , HDMI_AUDIO_DELAY
Device.X_NDS_COM_Obj.AVSettings.AudioDelay, , AUDIO_DELAY
Device.X_NDS_COM_Obj.AVSettings.HDMIColorMode, , HDMI_COLOR_MODE
Device.X_NDS_COM_Obj.AVSettings.HDMIDigitalAudioDolby, , HDMI_DIGITAL_AUDIO_DOLBY, true
Device.X_NDS_COM_Obj.AVSettings.HDMIDigitalAudioFormat, , HDMI_DIGITAL_AUDIO_FORMAT, true
Device.X_NDS_COM_Obj.AVSettings.HDMIDigitalAudioOutput, , HDMI_DIGITAL_AUDIO_OUTPUT, true
Device.X_NDS_COM_Obj.AVSettings.HDMIResolution, , HDMI_RESOLUTION, true
Device.X_NDS_COM_Obj.AVSettings.HDPictureConversionMode, , HD_CONVERSION_MODE, true
Device.X_NDS_COM_Obj.AVSettings.MainVideoOutput, , MAIN_VIDEO_OUTPUT
Device.X_NDS_COM_Obj.AVSettings.PictureFormat, , PICTURE_FORMAT
Device.X_NDS_COM_Obj.AVSettings.PictureTransformTo16_9, , PICTURE_TRANSFORM_TO16_9, true
Device.X_NDS_COM_Obj.AVSettings.PictureTransformTo4_3, , PICTURE_TRANSFORM_TO4_3, true
Device.X_NDS_COM_Obj.AVSettings.PrimaryAudioLanguage, , PRI_AUDIO_LANGUAGE, true
Device.X_NDS_COM_Obj.AVSettings.SCARTAUXStatus, , SCART_AUX_STATUS, true
Device.X_NDS_COM_Obj.AVSettings.SCARTAUXVideoFormat, , SCART_AUX_VIDEO_FORMAT, true
Device.X_NDS_COM_Obj.AVSettings.SCARTAvControl, , SCART_AV_CONTROL, true
Device.X_NDS_COM_Obj.AVSettings.SCARTTVStatus, , SCARTTV_STATUS, true
Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat, , SCART_TV_FORMAT, true
Device.X_NDS_COM_Obj.AVSettings.SDAspectRatio, , SD_ASPECT_RATIO, true
Device.X_NDS_COM_Obj.AVSettings.SDPictureConversionMode, , SD_CONVERSION_MODE, true
Device.X_NDS_COM_Obj.AVSettings.SPDIFAudioDelay, , SPDIF_AUDIO_DELAY
Device.X_NDS_COM_Obj.AVSettings.SPDIFAudioFormat, , SPDIF_FORMAT, true
Device.X_NDS_COM_Obj.AVSettings.SPDIFDigitalAudioDolby, , SPDIF_DIGITAL_AUDIO_DOLBY, true
Device.X_NDS_COM_Obj.AVSettings.SPDIFDigitalAudioOutput, , SPDIF_OUTPUT, true
Device.X_NDS_COM_Obj.AVSettings.SecondaryAudioLanguage, , SEC_AUDIO_LANGUAGE, true
Device.X_NDS_COM_Obj.AVSettings.Video3DMode, , 3_D_MODE
Device.X_NDS_COM_Obj.CA., MW, 
Device.X_NDS_COM_Obj.CA.DRMLastUpdate, , DRM_LAST_UPDATE
Device.X_NDS_COM_Obj.CA.DRMVersion, , DRM_VERSION
Device.X_NDS_COM_Obj.CA.SmartCard., MW, CASC
Device.X_NDS_COM_Obj.CA.SmartCard.ActivationState, , ACTIVATION_STATE, true
Device.X_NDS_COM_Obj.CA.SmartCard.CAKVersion, , CAK_VERSION
Device.X_NDS_COM_Obj.CA.SmartCard.CASID, , CAS_ID
Device.X_NDS_COM_Obj.CA.SmartCard.CardID, , CARD_ID
Device.X_NDS_COM_Obj.CA.SmartCard.PairingStatus, , PAIRING_STATUS
Device.X_NDS_COM_Obj.CA.SmartCard.RegionID, , REGION_ID
Device.X_NDS_COM_Obj.CA.SmartCard.SoftwareVersion, , SOFTWARE_VERSION
Device.X_NDS_COM_Obj.CA.SmartCard.Status, , STATUS
Device.X_NDS_COM_Obj.CA.SmartCard.Zipcode, , ZIPCODE
Device.X_NDS_COM_Obj.CableModem., MW, CM
Device.X_NDS_COM_Obj.CableModem.DefaultGateway, , DEFAULT_GATEWAY
Device.X_NDS_COM_Obj.CableModem.DownstreamFrequency, , DOWNSTREAM_FREQUENCY
Device.X_NDS_COM_Obj.CableModem.DownstreamRX, , DOWNSTREAM_RX
Device.X_NDS_COM_Obj.CableModem.DownstreamSNR, , DOWNSTREAM_SNR
Device.X_NDS_COM_Obj.CableModem.IPAddress, , IP_ADDRESS
Device.X_NDS_COM_Obj.CableModem.MACAddress, , MAC_ADDRESS
Device.X_NDS_COM_Obj.CableModem.Model, , MODEL, true
Device.X_NDS_COM_Obj.CableModem.SWVersion, , SW_VERSION
Device.X_NDS_COM_Obj.CableModem.Status, , STATUS, true
Device.X_NDS_COM_Obj.CableModem.UpstreamFrequency, , UPSTREAM_FREQUENCY
Device.X_NDS_COM_Obj.CableModem.UpstreamTX, , UPSTREAM_TX
Device.X_NDS_COM_Obj.DebugLogsConfig., MW, DEBUG_LOG
Device.X_NDS_COM_Obj.DebugLogsConfig.Enable, , ENABLE
Device.X_NDS_COM_Obj.DebugLogsConfig.URL, , URL
Device.X_NDS_COM_Obj.EPGSettings., MW, EPG
Device.X_NDS_COM_Obj.EPGSettings.AssetsViewLibrary, , ASSETS_VIEW_LIBRARY
Device.X_NDS_COM_Obj.EPGSettings.AssetsViewStore, , ASSETS_VIEW_STORE
Device.X_NDS_COM_Obj.EPGSettings.ChannelBarTimeout, , CHANNELBAR_TIMEOUT
Device.X_NDS_COM_Obj.EPGSettings.Language, , LANGUAGE, true
Device.X_NDS_COM_Obj.EPGSettings.ReminderAutoTune, , REMINDER_AUTO_TUNE
Device.X_NDS_COM_Obj.EPGSettings.ReminderNotificationTime, , REMINDER_NOTIFICATION_TIME
Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground, , TV_GUIDE_BACKGROUND
Device.X_NDS_COM_Obj.EPGSettings.Transparency, , TRANSPARENCY
Device.X_NDS_COM_Obj.EPGSettings.UrgentMessageIcon, , URGENT_MESSAGE_ICON
Device.X_NDS_COM_Obj.HDCP., MW, HDCP
Device.X_NDS_COM_Obj.HDCP.Status, , STATUS, true
Device.X_NDS_COM_Obj.HDMI., MW, HDMI
Device.X_NDS_COM_Obj.HDMI.AudioStatus, , AUDIO_SETTING, true
Device.X_NDS_COM_Obj.HDMI.CurrentResolution, , CURRENT_RESOLUTION, true
Device.X_NDS_COM_Obj.HDMI.HDMISupported, , IS_SUPPORTED
Device.X_NDS_COM_Obj.HDMI.Status, , STATUS, true
Device.X_NDS_COM_Obj.HDMI.SupportedAudioModes, , SUPPORTED_AUDIO_MODES, true
Device.X_NDS_COM_Obj.HDMI.SupportedResolutions, , SUPPORTED_RESOLUTIONS, true
Device.X_NDS_COM_Obj.HDMI.TVModel, , TV_MODEL
Device.X_NDS_COM_Obj.HDMI.VendorID, , TV_VENDOR_ID
Device.X_NDS_COM_Obj.HNSettings., MW, HN
Device.X_NDS_COM_Obj.HNSettings.GatewayMACAddress, , GATEWAY_MAC_ADDRESS
Device.X_NDS_COM_Obj.HNSettings.HNMode, , MODE
Device.X_NDS_COM_Obj.HNSettings.WiFiAPChannel, , WIFI_AP_CHANNEL
Device.X_NDS_COM_Obj.HNSettings.WiFiAPEnabled, , WIFI_AP_ENABLED
Device.X_NDS_COM_Obj.HNSettings.WiFiAPEncryption, , WIFI_AP_ENCRYPTION
Device.X_NDS_COM_Obj.HNSettings.WiFiAPSSID, , WIFI_AP_SSID
Device.X_NDS_COM_Obj.HNSettings.WiFiSTAEnabled, , WIFI_ST_ENABLED
Device.X_NDS_COM_Obj.HNSettings.WiFiSTAEncryption, , WIFI_ST_ENCRYPTION
Device.X_NDS_COM_Obj.HNSettings.WiFiSTAPrimaryChannel, , WIFI_STA_PRIMARY_CHANNEL
Device.X_NDS_COM_Obj.HNSettings.WiFiSTARxSignalLevel, , WIFI_STA_RX_SIGNAL_LEVEL
Device.X_NDS_COM_Obj.HNSettings.WiFiSTASSID, , WIFI_ST_SSID
Device.X_NDS_COM_Obj.HardDisk.{i}., MW, HDD_i
Device.X_NDS_COM_Obj.HardDisk.{i}.DataPartitionSize, , DATA_PARTITION_SIZE
Device.X_NDS_COM_Obj.HardDisk.{i}.FreeDataPartition, , AVAILABLE_DATA_PARTITION
Device.X_NDS_COM_Obj.HardDisk.{i}.FreeNetworkQuota, , AVAILABLE_NETWORK_QUOTA
Device.X_NDS_COM_Obj.HardDisk.{i}.FreeUserQuota, , AVAILABLE_USER_QUOTA
Device.X_NDS_COM_Obj.HardDisk.{i}.Manufacturer, , MANUFACTURER
Device.X_NDS_COM_Obj.HardDisk.{i}.ModelNumber, , MODEL_NUM
Device.X_NDS_COM_Obj.HardDisk.{i}.NetworkQuotaSize, , NETWORK_QUOTA_SIZE
Device.X_NDS_COM_Obj.HardDisk.{i}.ReadErrorCount, , READ_ERROR_COUNT
Device.X_NDS_COM_Obj.HardDisk.{i}.ReallocatedSectorCount, , REALLOCATED_SECTOR_COUNT
Device.X_NDS_COM_Obj.HardDisk.{i}.SerialNumber, , SERIAL_NUM
Device.X_NDS_COM_Obj.HardDisk.{i}.Status, , STATUS, true
Device.X_NDS_COM_Obj.HardDisk.{i}.Temperature, , TEMPERATURE
Device.X_NDS_COM_Obj.HardDisk.{i}.UserQuotaSize, , USER_QUOTA_SIZE
Device.X_NDS_COM_Obj.HardDiskNumberOfEntries, , HARD_DISK_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.HeadendServices., MW, 
Device.X_NDS_COM_Obj.HeadendServices.LastAMSProxyFailure, , LAST_AMS_PROXY_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastAppStoreFailure, , HEADEND_SERVICES_LAST_APP_STORE_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastAuthFailure, , LAST_AUTH_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastCMDCFailure, , LAST_CMDC_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastHEPFailure, , LAST_HEP_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastImageServerFailure, , HEADEND_SERVICES_LAST_IMAGE_SERVER_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastPSFailure, , LAST_PS_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastSDMSFailure, , LAST_SDMS_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastSDVMCPAcquisition, , LAST_SDV_SERVER_ACQUISITION
Device.X_NDS_COM_Obj.HeadendServices.LastSDVServerRegistration, , LAST_SDV_SERVER_REG
Device.X_NDS_COM_Obj.HeadendServices.LastTMSFailure, , LAST_TMS_FAILURE
Device.X_NDS_COM_Obj.HeadendServices.LastVODPumpFailure, , MW_HeadendServices_LastVODPumpFailure
Device.X_NDS_COM_Obj.HeadendServices.LastVODSRMFailure, ,  MW_HeadendServices_LastVODSRMFailure
Device.X_NDS_COM_Obj.HeadendServices.SDVServerIP, , SDV_SERVER_IP
Device.X_NDS_COM_Obj.History., , 
Device.X_NDS_COM_Obj.History.FailedRecording., SAMPLER_FAILED_RECORDINGS, FAILED_RECORDING
Device.X_NDS_COM_Obj.History.FailedRecording.{i}.Data, , DATA
Device.X_NDS_COM_Obj.History.FailedRecording.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.History.FailedRecordingLastIndex, SAMPLER_FAILED_RECORDINGS, FAILED_RECORDING_LAST_INDEX
Device.X_NDS_COM_Obj.History.FailedRecordingLastRead, SAMPLER_FAILED_RECORDINGS, FAILED_RECORDING_LAST_READ
Device.X_NDS_COM_Obj.History.FailedRecordingTimeDepth, SAMPLER_FAILED_RECORDINGS, FAILED_RECORDING_TIME_DEPTH
Device.X_NDS_COM_Obj.History.HardDisk., SAMPLER_HDD, HDD
Device.X_NDS_COM_Obj.History.HardDisk.{i}.Log.{i}.Data, , i_DATA
Device.X_NDS_COM_Obj.History.HardDisk.{i}.Log.{i}.TimeStamp, , i_TIME_STAMP
Device.X_NDS_COM_Obj.History.HardDisk.{i}.LogLastIndex, , I_LAST_INDEX
Device.X_NDS_COM_Obj.History.HardDisk.{i}.LogLastRead, , I_LAST_READ
Device.X_NDS_COM_Obj.History.HardDisk.{i}.MaxRecordedTemperature, , i_MAX_TEMP
Device.X_NDS_COM_Obj.History.HardDisk.{i}.MaxRecordedTemperatureTimeStamp, , i_MAX_TEMP_TIME
Device.X_NDS_COM_Obj.History.HardDiskPollingInterval, SAMPLER_HDD, HDD_INTERVAL, , , , PAN_PARAM_PANDB_ATTRIB_Interval
Device.X_NDS_COM_Obj.History.HardDiskTimeDepth, SAMPLER_HDD, HDD_TIME_DEPTH
Device.X_NDS_COM_Obj.History.OSD., SAMPLER_OSD, EPG_OSD
Device.X_NDS_COM_Obj.History.OSD.{i}.ID, SAMPLER_OSD, ID
Device.X_NDS_COM_Obj.History.OSD.{i}.TimeStamp, SAMPLER_OSD, TIME_STAMP
Device.X_NDS_COM_Obj.History.OSDLastIndex, SAMPLER_OSD, EPG_OSD_LAST_INDEX
Device.X_NDS_COM_Obj.History.OSDLastRead, SAMPLER_OSD, EPG_OSD_LAST_READ
Device.X_NDS_COM_Obj.History.OSDTimeDepth, SAMPLER_OSD, EPG_OSD_TIME_DEPTH
Device.X_NDS_COM_Obj.History.PDLDownload., SAMPLER_PDL, 
Device.X_NDS_COM_Obj.History.PDLDownload.{i}., SAMPLER_PDL, 
Device.X_NDS_COM_Obj.History.PDLDownload.{i}.AvDlData, , PDL_DOWNLOAD_AVDLDATA
Device.X_NDS_COM_Obj.History.PDLDownload.{i}.Data, , PDL_DOWNLOAD_DATA
Device.X_NDS_COM_Obj.History.PDLDownload.{i}.TimeStamp, , PDL_TIME_STAMP
Device.X_NDS_COM_Obj.History.PDLDownloadLastIndex, SAMPLER_PDL, PDL_LAST_INDEX
Device.X_NDS_COM_Obj.History.PDLDownloadLastRead, SAMPLER_PDL, PDL_LAST_READ
Device.X_NDS_COM_Obj.History.PDLDownloadNumberOfEntries, SAMPLER_PDL, PDL_NUM_ITEMS
Device.X_NDS_COM_Obj.History.PDLDownloadTimeDepth, SAMPLER_PDL, PDL_TIME_DEPTH
Device.X_NDS_COM_Obj.History.PartialRecording., SAMPLER_PARTIAL_RECORDINGS, PARTIAL_RECORDING
Device.X_NDS_COM_Obj.History.PartialRecording.{i}.Data, , DATA
Device.X_NDS_COM_Obj.History.PartialRecording.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.History.PartialRecordingLastIndex, SAMPLER_PARTIAL_RECORDINGS, PARTIAL_RECORDING_LAST_INDEX
Device.X_NDS_COM_Obj.History.PartialRecordingLastRead, SAMPLER_PARTIAL_RECORDINGS, PARTIAL_RECORDING_LAST_READ
Device.X_NDS_COM_Obj.History.PartialRecordingTimeDepth, SAMPLER_PARTIAL_RECORDINGS, PARTIAL_RECORDING_TIME_DEPTH
Device.X_NDS_COM_Obj.History.RFTunerLastRead, , 
Device.X_NDS_COM_Obj.History.RFTunerLog., SAMPLER_TUNER, TUNER
Device.X_NDS_COM_Obj.History.RFTunerLog.{i}.Data, , DATA
Device.X_NDS_COM_Obj.History.RFTunerLog.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.History.RFTunerLog.{i}.TunerId, , ID
Device.X_NDS_COM_Obj.History.RFTunerLogLastIndex, SAMPLER_TUNER, TUNER_LAST_INDEX
Device.X_NDS_COM_Obj.History.RFTunerLogLastRead, SAMPLER_TUNER, TUNER_LAST_READ
Device.X_NDS_COM_Obj.History.RFTunerLogPollingInterval, SAMPLER_TUNER, TUNER_INTERVAL, , , , PAN_PARAM_PANDB_ATTRIB_Interval
Device.X_NDS_COM_Obj.History.RFTunerLogTimeDepth, SAMPLER_TUNER, TUNER_TIME_DEPTH
Device.X_NDS_COM_Obj.History.RecordedEvent., SAMPLER_RECORDED_EVENTS, RECORDED_EVENT
Device.X_NDS_COM_Obj.History.RecordedEvent.{i}.Data, , DATA
Device.X_NDS_COM_Obj.History.RecordedEvent.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.History.RecordedEventLastIndex, SAMPLER_RECORDED_EVENTS, RECORDED_EVENT_LAST_INDEX
Device.X_NDS_COM_Obj.History.RecordedEventLastRead, SAMPLER_RECORDED_EVENTS, RECORDED_EVENT_LAST_READ
Device.X_NDS_COM_Obj.History.RecordedEventTimeDepth, SAMPLER_RECORDED_EVENTS, RECORDED_EVENT_TIME_DEPTH
Device.X_NDS_COM_Obj.History.SDVFailure.{i}., SAMPLER_SDV, 
Device.X_NDS_COM_Obj.History.SDVFailure.{i}.AVStreamType, , SDV_FAILURE_AV_STREAM_TYPE
Device.X_NDS_COM_Obj.History.SDVFailure.{i}.ServiceName, , SDV_FAILURE_SERVICE_NAME
Device.X_NDS_COM_Obj.History.SDVFailure.{i}.TimeStamp, , SDV_TIME_STAMP
Device.X_NDS_COM_Obj.History.SDVFailureLastIndex, SAMPLER_SDV, SDV_LAST_INDEX
Device.X_NDS_COM_Obj.History.SDVFailureLastRead, SAMPLER_SDV, SDV_LAST_READ
Device.X_NDS_COM_Obj.History.SDVFailureTimeDepth, SAMPLER_SDV, SDV_TIME_DEPTH
Device.X_NDS_COM_Obj.History.VODFailure., SAMPLER_VOD_FAILURES, VOD_FAILURE
Device.X_NDS_COM_Obj.History.VODFailure.{i}.ActualBitrateBreakdown, , ACTUAL_BITRATE_BREAKDOWN
Device.X_NDS_COM_Obj.History.VODFailure.{i}.AssetID, , ASSET_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.AssetTitle, , ASSET_TITLE
Device.X_NDS_COM_Obj.History.VODFailure.{i}.AvDlData, , AVL_DATA
Device.X_NDS_COM_Obj.History.VODFailure.{i}.AvailableBitrates, , AVAILABLE_BITRATES
Device.X_NDS_COM_Obj.History.VODFailure.{i}.CAFailureCount, , CA_FAIL_COUNT
Device.X_NDS_COM_Obj.History.VODFailure.{i}.CarrierNetworkID, , CARRIER_NETWORK_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.DescramblingFailureCount, , DESCR_FAIL_COUNT
Device.X_NDS_COM_Obj.History.VODFailure.{i}.EndTime, , END_TIME
Device.X_NDS_COM_Obj.History.VODFailure.{i}.FECTransmissionSystemFlag, , FEC_TRANSMISSION_FLAG, true
Device.X_NDS_COM_Obj.History.VODFailure.{i}.Frequency, , FREQ
Device.X_NDS_COM_Obj.History.VODFailure.{i}.InnerFEC, , INNER_FEC, true
Device.X_NDS_COM_Obj.History.VODFailure.{i}.ManifestURI, , MANIFEST_URI
Device.X_NDS_COM_Obj.History.VODFailure.{i}.NodeID, , NODE_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.OriginalNetworkID, , ORIGINAL_NETWORK_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.OuterFEC, , OUTER_FEC, true
Device.X_NDS_COM_Obj.History.VODFailure.{i}.PlayStarted, , PLAY_STARTED
Device.X_NDS_COM_Obj.History.VODFailure.{i}.PumpFailureCount, , PUMP_FAIL_COUNT
Device.X_NDS_COM_Obj.History.VODFailure.{i}.QAMModulation, , QAM_MODULATION
Device.X_NDS_COM_Obj.History.VODFailure.{i}.SRMHostAddress, , SRM_ADDRESS
Device.X_NDS_COM_Obj.History.VODFailure.{i}.SRMSessionID, , SRM_SESSION_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.Security, , SECURITY
Device.X_NDS_COM_Obj.History.VODFailure.{i}.ServiceGroupID, , SERVICE_GROUP_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.ServiceID, , SERVICE_ID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.SessionSetupFailureCount, , SETUP_FAIL_COUNT
Device.X_NDS_COM_Obj.History.VODFailure.{i}.StartTime, , START_TIME
Device.X_NDS_COM_Obj.History.VODFailure.{i}.SymbolRate, , SYMBOL_RATE
Device.X_NDS_COM_Obj.History.VODFailure.{i}.SystemType, , SYSTEM_TYPE, true
Device.X_NDS_COM_Obj.History.VODFailure.{i}.TSID, , TSID
Device.X_NDS_COM_Obj.History.VODFailure.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.History.VODFailure.{i}.TuningFailureCount, , TUNING_FAIL_COUNT
Device.X_NDS_COM_Obj.History.VODFailure.{i}.VODPumpHostAddress, , PUMP_ADDRESS
Device.X_NDS_COM_Obj.History.VODFailure.{i}.VODServiceURI, , URI
Device.X_NDS_COM_Obj.History.VODFailureLastIndex, SAMPLER_VOD_FAILURES, VOD_FAILURE_LAST_INDEX
Device.X_NDS_COM_Obj.History.VODFailureLastRead, SAMPLER_VOD_FAILURES, VOD_FAILURE_LAST_READ
Device.X_NDS_COM_Obj.History.VODFailureTimeDepth, SAMPLER_VOD_FAILURES, VOD_FAILURE_TIME_DEPTH
Device.X_NDS_COM_Obj.History.VODSuccess., SAMPLER_VOD_SUCCESSES, VOD_SUCCESS
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.ActualBitrateBreakdown, , ACTUAL_BITRATE_BREAKDOWN
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.AssetID, , ASSET_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.AssetTitle, , ASSET_TITLE
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.AvDlData, , AVL_DATA
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.AvailableBitrates, , AVAILABLE_BITRATES
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.CarrierNetworkID, , CARRIER_NETWORK_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.EndTime, , END_TIME
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.FECTransmissionSystemFlag, , FEC_TRANSMISSION_FLAG, true
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.Frequency, , FREQ
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.InnerFEC, , INNER_FEC, true
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.ManifestURI, , MANIFEST_URI
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.NodeID, , NODE_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.OriginalNetworkID, , ORIGINAL_NETWORK_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.OuterFEC, , OUTER_FEC, true
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.PlayStarted, , PLAY_STARTED
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.QAMModulation, , QAM_MODULATION
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.SRMHostAddress, , SRM_ADDRESS
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.SRMSessionID, , SRM_SESSION_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.Security, , SECURITY
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.ServiceGroupID, , SERVICE_GROUP_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.ServiceID, , SERVICE_ID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.StartTime, , START_TIME
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.SymbolRate, , SYMBOL_RATE
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.SystemType, , SYSTEM_TYPE, true
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.TSID, , TSID
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.VODPumpHostAddress, , PUMP_ADDRESS
Device.X_NDS_COM_Obj.History.VODSuccess.{i}.VODServiceURI, , URI
Device.X_NDS_COM_Obj.History.VODSuccessLastIndex, SAMPLER_VOD_SUCCESSES, VOD_SUCCESS_LAST_INDEX
Device.X_NDS_COM_Obj.History.VODSuccessLastRead, SAMPLER_VOD_SUCCESSES, VOD_SUCCESS_LAST_READ
Device.X_NDS_COM_Obj.History.VODSuccessTimeDepth, SAMPLER_VOD_SUCCESSES, VOD_SUCCESS_TIME_DEPTH
Device.X_NDS_COM_Obj.LAN.{i}., MW, LAN_i
Device.X_NDS_COM_Obj.LAN.{i}.ConnectionDuplex, , CONNECTION_DUPLEX, true
Device.X_NDS_COM_Obj.LAN.{i}.ConnectionSpeed, , CONNECTION_SPEED
Device.X_NDS_COM_Obj.LAN.{i}.ConnectionStatus, , CONNECTION_STATUS, true
Device.X_NDS_COM_Obj.LAN.{i}.DNSServers, , DNS_IP
Device.X_NDS_COM_Obj.LAN.{i}.DefaultGateway, , DEFAULT_GATEWAY_IP
Device.X_NDS_COM_Obj.LAN.{i}.IPAddress, , IP_ADDRESS
Device.X_NDS_COM_Obj.LAN.{i}.L1Type, , L1_TYPE
Device.X_NDS_COM_Obj.LAN.{i}.MACAddress, , MACADDRESS
Device.X_NDS_COM_Obj.LAN.{i}.OIGIPAddress, , OIG_IP_ADDRESS
Device.X_NDS_COM_Obj.LAN.{i}.Stats., ,
Device.X_NDS_COM_Obj.LAN.{i}.Stats.ConnectionUpTime, , CONNECTION_UPTIME
Device.X_NDS_COM_Obj.LAN.{i}.Stats.TotalBytesReceived, , TOTAL_BYTES_RECEIVED
Device.X_NDS_COM_Obj.LAN.{i}.Stats.TotalBytesSent, , TOTAL_BYTES_SENT
Device.X_NDS_COM_Obj.LAN.{i}.Stats.TotalPacketsReceived, , TOTAL_PACKETS_RECEIVED
Device.X_NDS_COM_Obj.LAN.{i}.Stats.TotalPacketsSent, , TOTAL_PACKETS_SENT
Device.X_NDS_COM_Obj.LAN.{i}.SubnetMask, , STB_NETMASK
Device.X_NDS_COM_Obj.LANNumberOfEntries, , LAN_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.LED.{i}., MW, PANEL_LED_i
Device.X_NDS_COM_Obj.LED.{i}.Name, , NAME, true
Device.X_NDS_COM_Obj.LED.{i}.State, , STATE, true
Device.X_NDS_COM_Obj.LEDNumberOfEntries, , LED_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.Locale., MW, LOCALE
Device.X_NDS_COM_Obj.Locale.City, , CITY
Device.X_NDS_COM_Obj.Locale.Country, , COUNTRY
Device.X_NDS_COM_Obj.Locale.Region, , REGION
Device.X_NDS_COM_Obj.PDLDownload.{i}., , PDLD_i
Device.X_NDS_COM_Obj.PDLDownload.{i}.AssetID, , ASSET_ID
Device.X_NDS_COM_Obj.PDLDownload.{i}.AssetName, , ASSET_NAME
Device.X_NDS_COM_Obj.PDLDownload.{i}.DownloadDuration, , DOWNLOAD_TIME
Device.X_NDS_COM_Obj.PDLDownload.{i}.DownloadStartTime, , DOWNLOAD_START_TIME
Device.X_NDS_COM_Obj.PDLDownload.{i}.ExpectedFileSize, , EXPECTED_FILE_SIZE
Device.X_NDS_COM_Obj.PDLDownload.{i}.FileSize, , ASSET_SIZE
Device.X_NDS_COM_Obj.PDLDownload.{i}.Status, ,STATUS, true
Device.X_NDS_COM_Obj.PDLDownloadNumberOfEntries, , PDL_DOWNLOAD_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.PVR., MW,
Device.X_NDS_COM_Obj.PVR.NumUserRecordings, , PVR_NUM_USER_RECORDING
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}., , RECORDED_i
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.ActualStartTime, , ACTUAL_START_TIME
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.ChannelName, , CHANNEL_NAME
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.ChannelNumber, , CHANNEL_NUMBER
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.Duration, , DURATION
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.EventName, , EVENT_NAME
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.EventType, , EVENT_TYPE
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.FileSize, , FILE_SIZE
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.Quota, , QUOTA, true
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.Reason, , REASON
Device.X_NDS_COM_Obj.PVR.RecordedEvent.{i}.ScheduledStartTime, , SCHEDULED_START_TIME
Device.X_NDS_COM_Obj.PVR.RecordedEventNumberOfEntries, , RECORDED_EVENT_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.PVR.Status, , STATUS
Device.X_NDS_COM_Obj.PVRSettings., MW, PVR_SETTINGS
Device.X_NDS_COM_Obj.PVRSettings.ARRLowWatermark, , ARR_LWM
Device.X_NDS_COM_Obj.PVRSettings.AutoEndGuardTimeOn, , RECORD_AUTO_EGT
Device.X_NDS_COM_Obj.PVRSettings.AutoStartGuardTimeOn, , RECORD_AUTO_SGT
Device.X_NDS_COM_Obj.PVRSettings.DiskManagement, , DISK_MANAGEMENT, true
Device.X_NDS_COM_Obj.PVRSettings.EndGuardTime, , RECORD_EGT
Device.X_NDS_COM_Obj.PVRSettings.MaxRecordDelaySec, , MAX_RECORD_DELAY_SEC
Device.X_NDS_COM_Obj.PVRSettings.RemoteBookingEnabled, , REMOTE_BOOKING_ENABLED
Device.X_NDS_COM_Obj.PVRSettings.ReviewBufferDepth, , RB_DEPTH
Device.X_NDS_COM_Obj.PVRSettings.SeriesBooking, , SERIES_BOOKING
Device.X_NDS_COM_Obj.PVRSettings.SeriesBookingBookFirstRun, , SERIES_BOOKING_BOOK_FIRST_RUN
Device.X_NDS_COM_Obj.PVRSettings.StartGuardTime, , RECORD_SGT
Device.X_NDS_COM_Obj.RFTuner.{i}., MW, TUNER_i_SIGNAL
Device.X_NDS_COM_Obj.RFTuner.{i}.Band, , FREQ_BAND, true
Device.X_NDS_COM_Obj.RFTuner.{i}.Frequency, , FREQUENCY
Device.X_NDS_COM_Obj.RFTuner.{i}.Modulation, , MODULATION
Device.X_NDS_COM_Obj.RFTuner.{i}.NetworkID, , NETWORK_ID
Device.X_NDS_COM_Obj.RFTuner.{i}.Polarization, , POLARIZATION, true
Device.X_NDS_COM_Obj.RFTuner.{i}.ServiceId, , SERVICE_ID
Device.X_NDS_COM_Obj.RFTuner.{i}.SignalQuality, , QUALITY
Device.X_NDS_COM_Obj.RFTuner.{i}.SignalQualityPercent, , QUALITY_CENT
Device.X_NDS_COM_Obj.RFTuner.{i}.SignalStrength, , STRENGTH
Device.X_NDS_COM_Obj.RFTuner.{i}.SignalStrengthPercent, , STRENGTH_CENT
Device.X_NDS_COM_Obj.RFTuner.{i}.Status, , STATUS, true
Device.X_NDS_COM_Obj.RFTuner.{i}.TSID, , TRANSPORT_ID
Device.X_NDS_COM_Obj.RFTunerNumberOfEntries, , RF_TUNER_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.RfRcu., MW, RFRCU
Device.X_NDS_COM_Obj.RfRcu.LastKeyCode, , LAST_KEY_CODE
Device.X_NDS_COM_Obj.RfRcu.LastKeyTimestamp, , LAST_KEY_TIMESTAMP
Device.X_NDS_COM_Obj.ServiceList., MW, 
Device.X_NDS_COM_Obj.ServiceList.ChannelNumberingVersion, , CHANNEL_NUMBERING_VERSION
Device.X_NDS_COM_Obj.ServiceList.ChannelingVersion, , CHANNEL_VERSION
Device.X_NDS_COM_Obj.ServiceList.ClassificationImageVersion, , CLASS_IMAGE_VERSION
Device.X_NDS_COM_Obj.ServiceList.ClassificationVersion, , CLASS_VERSION
Device.X_NDS_COM_Obj.ServiceList.EPGDATListVersion, , EPGDAT_LIST_VERSION
Device.X_NDS_COM_Obj.ServiceList.GroupsVersion, , SERVICE_LIST_GROUP_VER
Device.X_NDS_COM_Obj.ServiceList.InListServices, , SERVICES_COUNT
Device.X_NDS_COM_Obj.ServiceList.LastAcquistionTime, , CACHE_FILLED_TIME
Device.X_NDS_COM_Obj.ServiceList.MainNetworkID, , PROVIDER_NETWORK_ID
Device.X_NDS_COM_Obj.ServiceList.OutOfListServices, , HIDDEN_SERVICES_COUNT
Device.X_NDS_COM_Obj.Time.CurrentLocalTime, , TIME_LOCAL_CURRENT
Device.X_NDS_COM_Obj.Time.LocalTimeZone, , TIME_LOCAL_ZONE
Device.X_NDS_COM_Obj.USBHost.{i}., MW, USB_HOST_i
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}., , DEV_i
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.Capacity, , CAPACITY
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.DeviceClass, , DEV_CLASS
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.DeviceProtocol, , DEV_PROTOCOL
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.DeviceSubClass, , DEV_SUBCLASS
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.Manufacturer, , MANUFACTURER
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.ProductID, , PRODUCT_ID
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.SerialNumber, , SERIAL_NUMBER
Device.X_NDS_COM_Obj.USBHost.{i}.Device.{i}.VendorID, , VENDOR_ID
Device.X_NDS_COM_Obj.USBHost.{i}.DeviceNumberOfEntries, , DEVICE_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.USBHost.{i}.Status, , STATUS, true
Device.X_NDS_COM_Obj.USBHostNumberOfEntries, , USB_HOST_NUMBER_OF_ENTRIES
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.DeviceClass, , DEV_i_DEV_CLASS
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.DeviceProtocol, , DEV_i_DEV_PROTOCOL
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.DeviceSubClass, , DEV_i_DEV_SUBCLASS
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.Manufacturer, , DEV_i_MANUFACTURER
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.ProductClass, , DEV_i_PRODUCT_CLASS
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.ProductID, , DEV_i_PRODUCT_ID
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.SerialNumber, , DEV_i_SERIAL_NUMBER
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Device.{i}.VendorID, , DEV_i_VENDOR_ID
Device.X_NDS_COM_Obj.USBHosts.Host.{i}.Status, MW, USB_HOST_i_STATUS
Device.X_NDS_COM_Obj.UserSettings., MW, USER
Device.X_NDS_COM_Obj.UserSettings.AMSEnabled, , AMS_ENABLED
Device.X_NDS_COM_Obj.UserSettings.ARREnabled, , ARR_ENABLED
Device.X_NDS_COM_Obj.UserSettings.ActiveConnectionWired, , ACTIVE_CONNECTION_WIRED, true
Device.X_NDS_COM_Obj.UserSettings.AppMessagesFlag, , USER_APP_MESSAGES
Device.X_NDS_COM_Obj.UserSettings.AutoStandbyMode, , AUTO_STBY_MODE, true
Device.X_NDS_COM_Obj.UserSettings.CallerIdNotificationFlag, , USER_CALLER_ID_NOTIFICATION_FLAG
Device.X_NDS_COM_Obj.UserSettings.ChannelLineupFilter, , USER_CHANNEL_LINEUP_FILTER
Device.X_NDS_COM_Obj.UserSettings.DefaultStandbyMode, , USER_DEFAULT_STBY_MODE
Device.X_NDS_COM_Obj.UserSettings.ExtendLiveRecordingActive, , USER_EXTEND_LIVE_RECORDING_ACTIVE
Device.X_NDS_COM_Obj.UserSettings.FacebookEnabled, , FACEBOOK_ENABLED
Device.X_NDS_COM_Obj.UserSettings.FacebookFollowingMode, , FACEBOOK_FOLLOWING_MODE
Device.X_NDS_COM_Obj.UserSettings.FacebookPostingMode, , FACEBOOK_POSTING_MODE
Device.X_NDS_COM_Obj.UserSettings.FacebookWatchingStatus, , FACEBOOK_WATCHING_STATUS
Device.X_NDS_COM_Obj.UserSettings.HOHSubtitlesActive, , HOH_SUBTITLES
Device.X_NDS_COM_Obj.UserSettings.HideAdultTitles, , USER_HIDE_ADULT_TITLES
Device.X_NDS_COM_Obj.UserSettings.InactiveBeforeStdby, , USER_INACTIVE_BEFORE_STBY
Device.X_NDS_COM_Obj.UserSettings.MasterPersonalizationFlag, , USER_MASTER_PERSONALIZATION
Device.X_NDS_COM_Obj.UserSettings.MaximumLateRecordingStart, , USER_MAXIMUM_LATE_RECORDING_START
Device.X_NDS_COM_Obj.UserSettings.PDLPlayStartMode, , PDL_PLAY_START_MODE, true
Device.X_NDS_COM_Obj.UserSettings.PanoramaEnabled, , PAN_ENABLED
Device.X_NDS_COM_Obj.UserSettings.ParentalControlLevel, , PARENTAL_CONTROL_LEVEL
Device.X_NDS_COM_Obj.UserSettings.ParentalPin, , PARENTAL_PIN
Device.X_NDS_COM_Obj.UserSettings.ParentalPinTimeout, , PARENTAL_PIN_TIMEOUT
Device.X_NDS_COM_Obj.UserSettings.PrimarySubtitleLanguage, , PRI_SUBTITLE_LANGUAGE, true
Device.X_NDS_COM_Obj.UserSettings.ProfileID, , PROFILE_ID
Device.X_NDS_COM_Obj.UserSettings.ProfileName, , PROFILE_NAME
Device.X_NDS_COM_Obj.UserSettings.ProtectSubscriptionPurchaseWithPIN, , USER_USE_MPIN_FOR_SUBSCRIPTION_PURCHASE
Device.X_NDS_COM_Obj.UserSettings.ProtectVODPurchaseWithPIN, , USER_PROTECT_VOD_PURCHASE_WITH_PIN
Device.X_NDS_COM_Obj.UserSettings.PurchasePin, , USER_PURCHASE_PIN
Device.X_NDS_COM_Obj.UserSettings.RCUProtocol, , RCU_PROTOCOL
Device.X_NDS_COM_Obj.UserSettings.ReminderFlag, , REMINDER_FLAG
Device.X_NDS_COM_Obj.UserSettings.ResetParentalPIN, , RESET_PARENTAL_PIN
Device.X_NDS_COM_Obj.UserSettings.SecondarySubtitleLanguage, , SEC_SUBTITLE_LANGUAGE, true
Device.X_NDS_COM_Obj.UserSettings.SkipBackwardMode, , USER_SKIP_BACKWARD_MODE
Device.X_NDS_COM_Obj.UserSettings.SkipBackwardTime, , USER_SKIP_BACKWARD_TIME
Device.X_NDS_COM_Obj.UserSettings.SkipForwardMode, , USER_SKIP_FORWARD_MODE
Device.X_NDS_COM_Obj.UserSettings.SkipForwardTime, , USER_SKIP_FORWARD_TIME
Device.X_NDS_COM_Obj.UserSettings.StandbyNightWindow, , USER_STBY_WINDOW
Device.X_NDS_COM_Obj.UserSettings.StartupProtect, , STARTUP_PROTECT
Device.X_NDS_COM_Obj.UserSettings.SubtitleLanguage, , SUBTITLE_LANGUAGE, true
Device.X_NDS_COM_Obj.UserSettings.SubtitlesActive, , SUBTITLES_ACTIVE
Device.X_NDS_COM_Obj.UserSettings.SubtitlesType, , USER_HOH_SUBTITLES
Device.X_NDS_COM_Obj.UserSettings.TargetedMessageFlag, , TM_FLAG
Device.X_NDS_COM_Obj.UserSettings.VFDLuminosity, , USER_VFD_LIMINOSITY
Device.X_NDS_COM_Obj.VODStats.DescramblingFailures, SAMPLER_DESCR_FAILURE, DESCR_FAILURE_NUM_ITEMS
Device.X_NDS_COM_Obj.VODStats.NumberOfSamples, SAMPLER_VOD_SESS, VOD_SESS_NUM_ITEMS
Device.X_NDS_COM_Obj.VODStats.SessionSetupFailures, SAMPLER_SESS_SETUP_FAILURE, SESS_SETUP_FAILURE_NUM_ITEMS
Device.X_NDS_COM_Obj.VODStats.TotalFailures, PROJ, VOD_TOTAL_FAILURES
Device.X_NDS_COM_Obj.VODStats.TuningFailures, SAMPLER_TUNING_FAILURE, TUNING_FAILURE_NUM_ITEMS
Device.X_NDS_COM_Obj.VODStats.VODPumpFailures, SAMPLER_PUMP_FAILURE, PUMP_FAILURE_NUM_ITEMS
Device.X_NDS_COM_Obj.History.StandbyActivity.{i}., MW, STAND_BY
Device.X_NDS_COM_Obj.History.StandbyActivity.{i}.Data, , DATA
Device.X_NDS_COM_Obj.History.StandbyActivity.{i}.TimeStamp, , TIME_STAMP
Device.X_NDS_COM_Obj.LNB.{i}.,MW, LNB_SETTINGS
Device.X_NDS_COM_Obj.LNB.{i}.DiSEqCPort, , DISEQC_PORT
Device.X_NDS_COM_Obj.LNB.{i}.HighBandFrequency, , HIGH_BAND_FREQUENCY
Device.X_NDS_COM_Obj.LNB.{i}.HighBandSelection, , HIGH_BAND_SELECTION
Device.X_NDS_COM_Obj.LNB.{i}.InputSource, , INPUT_SOURCE
Device.X_NDS_COM_Obj.LNB.{i}.LowBandFrequency, , LOW_BAND_FREQUENCY
Device.X_NDS_COM_Obj.LNB.{i}.LowBandSelection, , LOW_BAND_SELECTION
Device.X_NDS_COM_Obj.LNB.{i}.LowSwitchingMode, , LOW_SWITCHING_MODE
Device.X_NDS_COM_Obj.LNB.{i}.TSDeliveryDescription, , TS_DELIVERY_DESCRIPTION
Device.X_NDS_COM_Obj.LNB.{i}.Type, , TYPE
