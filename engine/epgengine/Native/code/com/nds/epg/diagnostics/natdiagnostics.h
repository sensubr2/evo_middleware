/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  VMEngine											  *
*  Task/Module Name    :  Native part of XTV Diagnostics Module 			  *
*  File Name		   :  natDiagnostics.c									  *
*  Author			   :  Ramaraj Bijur 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with EPG XTV Diagnostics		  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.1  $$Author:   surendras  $$Date:   Nov 08 2006 16:23:50  $ *
*																			  *
******************************************************************************/

#ifndef _NAT_NATDIAGNOSTICS_H_
#define _NAT_NATDIAGNOSTICS_H_
/* JNI structures */

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
typedef struct _JNI_SUBSCRIBER_MGMT_NW_STATUS
{
        jstring errorCode;
        jlong timestamp;
        jint status;
} JNI_SUBSCRIBER_MGMT_NW_STATUS;
typedef JNI_SUBSCRIBER_MGMT_NW_STATUS* JNI_SUBSCRIBER_MGMT_NW_STATUS_REF;
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

/* Represents VideoGuardDiagnostics Object of Java Layer */
typedef struct
	_JNI_CA_DIAGNOSTICS
	{
		jobject 	cardVersion			;
		jbyteArray	cardVersionString		;
		jobject 	VideoGuardVersion				;
		jbyteArray	VideoGuardVersionByteArray		;
		jbyteArray	VideoGuardDiagnosticsData		;
#ifdef ENABLE_VG_SESSION_SUPPORT
        jbyteArray  vgvVersionString;
#endif /* ENABLE_VG_SESSION_SUPPORT */
		jlong		cardID 				;
        jlong       masterCardID           ;
		jint		cardIDCheckDigit		;
        jint        masterCardIDCheckDigit ;
		jint		bouquetID				;
		jint 		cardAuthorised			;
	} JNI_CA_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_CA_DIAGNOSTICS* JNI_CA_DIAGNOSTICS_REF;
#else
typedef jobject JNI_CA_DIAGNOSTICS_REF;
#endif

/* Represents DriverDiagnostics Object of Java Layer */
typedef struct
	_JNI_DRIVER_DIAGNOSTICS
	{
		jbyteArray	driverVersionString	;
		jobject 	driverVersion			;
	} JNI_DRIVER_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_DRIVER_DIAGNOSTICS* JNI_DRIVER_DIAGNOSTICS_REF;
#else
typedef jobject JNI_DRIVER_DIAGNOSTICS_REF;
#endif

/* Represents HardwareDiagnostics Object of Java Layer */
typedef struct
    _JNI_HARDWARE_DIAGNOSTICS
    {
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
        jbyteArray serialNumberArray        ;
#endif
        jint  manufacturerID				;
        jint  STBModel 					;
        jint  hardwareID					;
        jlong serialNumber 				;
    } JNI_HARDWARE_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_HARDWARE_DIAGNOSTICS* JNI_HARDWARE_DIAGNOSTICS_REF;
#else
typedef jobject JNI_HARDWARE_DIAGNOSTICS_REF;
#endif

/* Represents SoftwareDiagnostics Object of Java Layer */
typedef struct
	_JNI_SOFTWARE_DIAGNOSTICS
	{

		jstring 	ComponentName				;
		jstring 	VersionID 		;
		jstring 	ProcType			;
		jstring 	BuildType 		;
		jbyteArray	VersionByteArray	;
		jlong		VersionDate		;
	}JNI_SOFTWARE_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SOFTWARE_DIAGNOSTICS* JNI_SOFTWARE_DIAGNOSTICS_REF;
#else
typedef jobject JNI_SOFTWARE_DIAGNOSTICS_REF;
#endif
/* Represents SoftwareDownloadDiagnostics Object of Java Layer */
typedef struct
	_JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS
	{
		jobject Error							;
		jlong	startTime						;
		jlong	endTime						;
		jint	downloadStatus 				;
		jint	percentageCompleted			;
		jint	newVersion			;

	} JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS* JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS_REF;
#else
typedef jobject JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS_REF;
#endif

/* Represents DownloadErrorObject of Java Layer */
typedef struct
	_JNI_DOWNLOAD_ERROR
	{
		jbyteArray errorText						;
		jint	   errorLevel						;
		jint	   errorNumber 					;
		jint	   errorType						;
		jint	   errorCount						;
	} JNI_DOWNLOAD_ERROR;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_DOWNLOAD_ERROR* JNI_DOWNLOAD_ERROR_REF;
#else
typedef jobject JNI_DOWNLOAD_ERROR_REF;
#endif

/* Represents VersionInfo Object of Java Layer */
typedef struct
	JNI_VERSION_DIAGNOSTICS
	{
		jbyteArray id								;
		jlong	   date							;
	} JNI_VERSION_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_VERSION_DIAGNOSTICS* JNI_VERSION_DIAGNOSTICS_REF;
#else
typedef jobject JNI_VERSION_DIAGNOSTICS_REF;
#endif

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
typedef struct _JNI_DU_DIAGNOSTICS
{
    jobject servLoc;
    jint cfgVer;
    jint girgitAction;
    jint updateMode;
    jint startDate;
    jint endDate;
}JNI_DU_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DU_DIAGNOSTICS* JNI_DU_DIAGNOSTICS_REF;
#else
typedef jobject JNI_DU_DIAGNOSTICS_REF;
#endif
#endif
#ifdef FEATURE_HDSUPPORT
typedef struct _JNI_EDID_DIAGNOSTICS
{
    jobjectArray videoMode;
    jstring model;
    jstring name;
    jstring manufacturer;
    jintArray audioFormats;
    jint    HDCPStatus;
    jint    hdcpVersion;
    jint    appliedHdcpVersion;
    jint    deviceConnectionStatus;
    jint    numberofSupportedVideoModes;
    jint    colorDepth;
    jint    pixelFormat;
}JNI_EDID_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_EDID_DIAGNOSTICS* JNI_EDID_DIAGNOSTICS_REF;
#else
typedef jobject JNI_EDID_DIAGNOSTICS_REF;
#endif
#endif

#ifdef FEATURE_HDMI_CEC_SUPPORT
typedef struct _JNI_HDMI_CEC_DIAGS
{
    jlong hdmiCecOpcode;
    jlong hdmiCecWriteErrorStatus;
} JNI_HDMI_CEC_DIAGS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_HDMI_CEC_DIAGS* JNI_HDMI_CEC_DIAGS_REF;
#else
typedef jobject JNI_HDMI_CEC_DIAGS_REF;
#endif
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#ifdef FEATURE_FP_MONITORING
typedef struct _JNI_FP_MONITOR_DIAGS
{
    jboolean fpMonitorControl;
    jint minOvertFPReceptionTime;
    jint thresholdTime;
    jint autoTuneTime;
    jint lastSanctionAnsiTime;
} JNI_FP_MONITOR_DIAGS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_FP_MONITOR_DIAGS* JNI_FP_MONITOR_DIAGS_REF;
#else
typedef jobject JNI_FP_MONITOR_DIAGS_REF;
#endif
#endif /* FEATURE_FP_MONITORING */

#ifdef FEATURE_GIRGIT_MANAGER
typedef struct _JNI_GIRGIT_CONFIG
{
    jstring appliedLanguage;
    jint projectId;
    jint projectVersion;
    jint supportedResoluiotns;
    jint appliedResolution;
}JNI_GIRGIT_CONFIG;

typedef struct _JNI_GIRGIT_SKIN_DIAGNOSTICS
{
    jint skinStatus;
    jint skinType;
    jint cfgVersion;
    jint girgitAction;
    jint updateMode;
    jint startTime;
    jint endTime;
    jint appliedTime;
    jint resolutionsModified;
    jint resolutionsAcquired;
    jint resolutionsPersisted;
}JNI_GIRGIT_SKIN_DIAGNOSTICS;

typedef struct _JNI_GIRGIT_DIAGNOSTICS
{
    jobject girgitConfig;
    jobjectArray girgitSkinDiag;
}JNI_GIRGIT_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_GIRGIT_CONFIG* JNI_GIRGIT_CONFIG_REF;
typedef JNI_GIRGIT_SKIN_DIAGNOSTICS* JNI_GIRGIT_SKIN_DIAGNOSTICS_REF;
typedef JNI_GIRGIT_DIAGNOSTICS* JNI_GIRGIT_DIAGNOSTICS_REF;
#else
typedef jobject JNI_GIRGIT_CONFIG_REF;
typedef jobject JNI_GIRGIT_SKIN_DIAGNOSTICS_REF;
typedef jobject JNI_GIRGIT_DIAGNOSTICS_REF;
#endif

#endif

/* Represents ABR Diagnostics Object of Java Layer */
typedef struct
	_JNI_ABR_DIAGNOSTICS
	{
		jlong currentStreamingRate;
		jlong currentDecodedChunkBitRate;
		jlong currentDecodedChunkNumber;
		jlong currentDownloadingChunkBitRate;
		jlong numberOfAvailableBitRate;
		jlong lastDownloadedChunkNumber;
		jlong lastDownloadedChunkSize;
		jlong currentDecodedChunkSize;
		jint status;
	} JNI_ABR_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ABR_DIAGNOSTICS* JNI_ABR_DIAGNOSTICS_REF;
#else
typedef jobject JNI_ABR_DIAGNOSTICS_REF;
#endif

#ifdef FEATURE_DRM_SUPPORT

typedef struct
    _JNI_SAC_STATUS
    {
        jint sacStatus;
    } JNI_SAC_STATUS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SAC_STATUS* JNI_SAC_STATUS_REF;
#else
typedef jobject JNI_SAC_STATUS_REF;
#endif

typedef struct
    _JNI_DRM_DIAGNOSTICS
    {
        jobject sacStatus;
    } JNI_DRM_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DRM_DIAGNOSTICS* JNI_DRM_DIAGNOSTICS_REF;
#else
typedef jobject JNI_DRM_DIAGNOSTICS_REF;
#endif
#endif

typedef struct
	JNI_TUNER_DIAGNOSTICS
	{
		jint maxSignalStrengthCapability;
		jint minSignalStrengthCapability;
		jbyte frontEndType;
		jbyte tunerID;
	} JNI_TUNER_DIAGNOSTICS;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_TUNER_DIAGNOSTICS* JNI_TUNER_DIAGNOSTICS_REF;
#else
typedef jobject JNI_TUNER_DIAGNOSTICS_REF;
#endif

#ifdef FEATURE_PROXIMITY_SUPPORT
typedef struct
    _JNI_PROXIMITY_DIAGNOSTICS
    {
        jobjectArray domainDeviceProximityInfoList;
        jint proximityState;
    } JNI_PROXIMITY_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PROXIMITY_DIAGNOSTICS* JNI_PROXIMITY_DIAGNOSTICS_REF;
#else
typedef jobject JNI_PROXIMITY_DIAGNOSTICS_REF;
#endif

typedef struct
    _JNI_DOMAIN_DEVICE_PROXIMITY_INFO
    {
        jstring deviceID;
        jstring extraInfo;
        jint lastTestTime;
        jint lastSuccessfulTestTime;
        jint lastRTT;
        jint lastTestStatus;
    } JNI_DOMAIN_DEVICE_PROXIMITY_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DOMAIN_DEVICE_PROXIMITY_INFO* JNI_DOMAIN_DEVICE_PROXIMITY_INFO_REF;
#else
typedef jobject JNI_DOMAIN_DEVICE_PROXIMITY_INFO_REF;
#endif
#endif /* FEATURE_PROXIMITY_SUPPORT */

#ifdef FEATURE_AMS
typedef struct _JNI_AMS_DIAG_INFO
{
    jlong lastForwardedTime;
    jint enableStatus;
    jint lastForwardedStatus;
}JNI_AMS_DIAG_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_AMS_DIAG_INFO* JNI_AMS_DIAG_INFO_REF;
#else
typedef jobject JNI_AMS_DIAG_INFO_REF;
#endif

#endif /* FEATURE_AMS*/

typedef enum _USB_MODEM_CFG_TYPE
{
    USB_MODEM_CFG_APN,
    USB_MODEM_CFG_USERNAME,
    USB_MODEM_CFG_PASSWORD,
    USB_MODEM_CFG_DIAL_STRING
}USB_MODEM_CFG_TYPE;

typedef struct _JNI_NW_DEV_INFO
{
    jobject modemConfigParams;
    jint NwDeviceType;
    jint usbSubDevType;
    jint deviceActiveStatus;
} JNI_NW_DEV_INFO;

typedef struct _JNI_USB_MODEM_CONFIG
{
    jstring accessPointName;
    jstring password;
    jstring userName;
    jstring dialString;
    jint vendorId;
    jint productId;
} JNI_USB_MODEM_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_NW_DEV_INFO* JNI_NW_DEV_INFO_REF;
typedef JNI_USB_MODEM_CONFIG* JNI_USB_MODEM_CONFIG_REF;
#else
typedef jobject JNI_NW_DEV_INFO_REF;
typedef jobject JNI_USB_MODEM_CONFIG_REF;
#endif


#ifdef FEATURE_MEDIA_GATEWAY
typedef struct _JNI_MEDIAGATEWAY_DIAG_INFO
{
    jint hostingStatus;
}JNI_MEDIAGATEWAY_DIAG_INFO;
/* Represents Mediagateway IPDiagnostics Object of Java Layer */
#ifndef FEATURE_STANDARD_JNI
typedef JNI_MEDIAGATEWAY_DIAG_INFO* JNI_MEDIAGATEWAY_DIAG_INFO_REF;
#else
typedef jobject JNI_MEDIAGATEWAY_DIAG_INFO_REF;
#endif

typedef struct _JNI_MEDIAGATEWAY_CLIENT_INFO
{
   jstring ip;
   jstring id;
}JNI_MEDIAGATEWAY_CLIENT_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_MEDIAGATEWAY_CLIENT_INFO* JNI_MEDIAGATEWAY_CLIENT_INFO_REF;
#else
typedef jobject JNI_MEDIAGATEWAY_CLIENT_INFO_REF;
#endif

#endif /* FEATURE_MEDIA_GATEWAY*/


#ifdef FEATURE_SWM_SUPPORT
typedef struct _JNI_SWM_DIAGNOSTICS
{
    jint detectionStatus;
    jint firmwareVersion;
}JNI_SWM_DIAGNOSTICS;

typedef struct _JNI_TUNER_STATE_INFO
{
    jint registrationState;
    jint channelFrequency;
    jint tunerId;
}JNI_TUNER_STATE_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SWM_DIAGNOSTICS *JNI_SWM_DIAGNOSTICS_REF;
typedef JNI_TUNER_STATE_INFO *JNI_TUNER_STATE_INFO_REF;
#else
typedef jobject JNI_SWM_DIAGNOSTICS_REF;
typedef jobject JNI_TUNER_STATE_INFO_REF;
#endif

#endif /* FEATURE_SWM_SUPPORT */

typedef struct _JNI_CMDC_SERVER_DIAGNOSTICS
{
    jobject     statusListener;
    jobject     handler;
    jint        activeReqHandle;
} JNI_CMDC_SERVER_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_CMDC_SERVER_DIAGNOSTICS* JNI_CMDC_SERVER_DIAGNOSTICS_REF;
#else
typedef jobject JNI_CMDC_SERVER_DIAGNOSTICS_REF;
#endif

/* Represents NetflixDiagnostics Object of Java Layer */
#ifdef FEATURE_NETFLIX_APP

typedef struct _JNI_NETFLIX_DIAGNOSTICS_INFO
{
   jstring esnNumber;
   jstring netflixSwVersion;
}JNI_NETFLIX_DIAGNOSTICS_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_NETFLIX_DIAGNOSTICS_INFO* JNI_NETFLIX_DIAGNOSTICS_INFO_REF;
#else
typedef jobject JNI_NETFLIX_DIAGNOSTICS_INFO_REF;
#endif

#endif /* FEATURE_NETFLIX_APP */

/* Represents channel segmentation Diagnostics Object of Java Layer */
#ifdef FEATURE_CHANNEL_SEGMENTATION

typedef struct
    _JNI_CS_DIAGNOSTICS_INFO
    {
        jstring profile_file_name;
        jstring campaign_file_name;
        jshortArray applicable_profiles;
        jint profile_version;
        jint campaign_version;
        jint schema_version;
    } JNI_CS_DIAGNOSTICS_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_CS_DIAGNOSTICS_INFO* JNI_CS_DIAGNOSTICS_INFO_REF;
#else
typedef jobject JNI_CS_DIAGNOSTICS_INFO_REF;
#endif

#endif /*FEATURE_CHANNEL_SEGMENTATION*/

/* Maximum length for STB_ID data*/
#define EPGE_STB_MAX_DATA_LENGTH    (CA_STB_MAX_DATA_LENGTH)

#define BOUQUET_NAME_MAX_SIZE				(100)


/* XTV SI Manager */
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#define NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus \
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

#define NATDIAGNOSTICS_natGetCADiagnostics						\
		Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetCADiagnostics

#define NATDIAGNOSTICS_natGetDriverDiagnostics					\
		Java_com_nds_core_epg_diagnostics_DriverDiagnosticsImpl_natGetDriverDiagnostics

#define NATDIAGNOSTICS_natGetHardwareDiagnostics				\
		Java_com_nds_core_epg_diagnostics_HardwareDiagnosticsImpl_natGetHardwareDiagnostics

#define NATDIAGNOSTICS_natGetSoftwareDiagnostics				\
		Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetSoftwareDiagnostics

#define NATDIAGNOSTICS_natGetSoftwareDownloadDiagnostics		\
		Java_com_nds_core_epg_diagnostics_SoftwareDownloadDiagnosticsImpl_natGetSoftwareDownloadDiagnostics

#define NATDIAGNOSTICS_natGetLoaderDeliveryDescriptorType \
        Java_com_nds_core_epg_diagnostics_BootLoaderDiagnostics_natGetLoaderDeliveryDescriptorType

#define NATDIAGNOSTICS_natGetLoaderIPDescriptorInfo \
        Java_com_nds_core_epg_diagnostics_BootLoaderDiagnostics_natGetLoaderIPDescriptorInfo

#define NATDIAGNOSTICS_natGetLoaderDeliveryDescriptor \
        Java_com_nds_core_epg_diagnostics_BootLoaderDiagnostics_natGetLoaderDeliveryDescriptor

#define NATDIAGNOSTICS_natGetTuningStatus                   \
        Java_com_nds_core_epg_diagnostics_StatusDiagnosticsImpl_natGetTuningStatus

#define NATDIAGNOSTICS_natGetTunerDiagnostics                   \
        Java_com_nds_core_epg_diagnostics_TunerDiagnosticsImpl_natGetTunerDiagnostics

#define NATDIAGNOSTICS_natGetOriginalReleaseNumber				\
		Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetOriginalReleaseNumber

#ifdef FEATURE_AMS
#define NATDIAGNOSTICS_natGetAMSVersion \
        Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetAMSVersion

#define NATDIAGNOSTICS_natGetAMSDiagnosticsInfo \
        Java_com_nds_core_epg_diagnostics_AMSDiagnosticsInfoImpl_natGetAMSDiagnosticsInfo
#endif /* FEATURE_AMS */


#ifdef FEATURE_PERSIST_CRITICAL_ERROR
#define NATDIAGNOSTICS_natGetCriticalErrors \
		Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetCriticalErrors

#define NATDIAGNOSTICS_natGetNumCriticalErrors \
		Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetNumCriticalErrors

#endif /*FEATURE_PERSIST_CRITICAL_ERROR*/

#define NATDIAGNOSTICS_natGetNetworkDeviceInfo \
        Java_com_nds_core_epg_diagnostics_NetworkDeviceInfoImpl_natGetNetworkDeviceInfo

#define NATDIAGNOSTICS_natGetBouquetName						\
		Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetBouquetName

#define NATDIAGNOSTICS_natGetCallbackInfo                \
        Java_com_nds_core_epg_diagnostics_StatusDiagnosticsImpl_natGetCallbackInfo

#define NATDIAGNOSTICS_natGetCaStbId						\
		Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetCaStbId

#define NATDIAGNOSTICS_natGetCaChipId						\
		Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetCaChipId

#define NATDIAGNOSTICS_natGetCASystemId						\
		Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetCASystemId

#define NATDIAGNOSTICS_natGetNumberOfTSinTable						\
		Java_com_nds_core_epg_diagnostics_SIDiagnosticsImpl_natGetNumberOfTSinTable

#define NATDIAGNOSTICS_natGetNvramDisasterRecoveryItemList		\
        Java_com_nds_core_epg_diagnostics_PersistentStoreDiagnosticsImpl_natGetNvramDisasterRecoveryItemList
#define NATDIAGNOSTICS_natGetTableVersion					\
		Java_com_nds_core_epg_diagnostics_SIDiagnosticsImpl_natGetTableVersion

#define NATDIAGNOSTICS_natGetModemDiagnosticsLong					\
		Java_com_nds_core_epg_diagnostics_ModemDiagnosticsImpl_natGetModemDiagnosticsLong

#define NATDIAGNOSTICS_natGetModemDiagnosticsInteger					\
		Java_com_nds_core_epg_diagnostics_ModemDiagnosticsImpl_natGetModemDiagnosticsInteger

#define NATDIAGNOSTICS_natGetSTBProperty					\
		Java_com_nds_core_epg_diagnostics_HardwareDiagnosticsImpl_natGetSTBProperty

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
#define NATDIAGNOSTICS_natGetDUDiagnostics                  \
        Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetDUDiagnostics
#endif

#ifdef FEATURE_HDSUPPORT
#define NATDIAGNOSTICS_natGetEDIDDiagnostics					\
		Java_com_nds_core_epg_diagnostics_EDIDDiagnosticsImpl_natGetEDIDDiagnostics
#endif

#ifdef FEATURE_HDMI_CEC_SUPPORT
#define NATDIAGNOSTICS_natGetHDMICECDiagInfo                  \
        Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo
#endif

#ifdef FEATURE_FP_MONITORING
#define NATDIAGNOSTICS_natGetFPMonitorDiagInfo                \
        Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo
#endif

#ifdef FEATURE_HDMI_ENABLER
#define NATDIAGNOSTICS_natIsHDMIServiceAuthorised 				\
		Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natIsHDMIServiceAuthorised
#endif /* FEATURE_HDMI_ENABLER */

#define NATDIAGNOSTICS_natGetBootLoaderVersion                   \
        Java_com_nds_core_epg_diagnostics_BootLoaderDiagnostics_natGetBootLoaderVersion

#define NATDIAGNOSTICS_natGetModelID                   \
        Java_com_nds_core_epg_diagnostics_BootLoaderDiagnostics_natGetModelID

#define NATDIAGNOSTICS_natGetLastScanTime \
        Java_com_nds_core_epg_diagnostics_ScanDiagnosticsImpl_natGetLastScanTime

#define NATDIAGNOSTICS_natGetABRStreamingDiagnostics \
        Java_com_nds_core_epg_diagnostics_ABRStreamingDiagnosticsImpl_natGetABRStreamingDiagnostics

#ifdef FEATURE_DRM_SUPPORT
#define NATDIAGNOSTICS_natGetDRMDiagnostics \
        Java_com_nds_core_epg_diagnostics_DRMDiagnosticsImpl_natGetDRMDiagnostics

#define NATDIAGNOSTICS_natGetDRMDeviceID                       \
        Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetDRMDeviceID
#endif

#ifdef FEATURE_GIRGIT_MANAGER
#define NATDIAGNOSTICS_natGetNumofGirgitSkins \
        Java_com_nds_core_epg_diagnostics_GirgitDiagnosticsImpl_natGetNumOfGirgitSkins

#define NATDIAGNOSTICS_natGetGirgitDiagnostics \
        Java_com_nds_core_epg_diagnostics_GirgitDiagnosticsImpl_natGetGirgitDiagnostics
#endif

#define NATDIAGNOSTICS_natGetNvramCorruptionInfo		\
		Java_com_nds_core_epg_diagnostics_PersistentStoreDiagnosticsImpl_natGetNvramCorruptionInfo

#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER))
#define NATDIAGNOSTICS_natGetNumberOfStreamingClients \
		Java_com_nds_core_epg_diagnostics_MediaServerDiagnosticsImpl_natGetNumberOfStreamingClients

#define NATDIAGNOSTICS_natGetStreamingClientList \
		Java_com_nds_core_epg_diagnostics_MediaServerDiagnosticsImpl_natGetStreamingClientList
#endif /* #if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER)) */

#ifdef FEATURE_DEBUG_DIAGNOSTICS
#define NATDIAGNOSTICS_natGetFeatureDiagnosticInfo                  \
        Java_com_nds_core_epg_diagnostics_DiagnosticsManagerImpl_natGetFeatureDiagnosticInfo
#endif

#ifdef FEATURE_PROXIMITY_SUPPORT
#define NATDIAGNOSTICS_natGetDomainDeviceListSize                \
        Java_com_nds_core_epg_diagnostics_ProximityDiagnosticsImpl_natGetDomainDeviceListSize

#define NATDIAGNOSTICS_natGetProximityInfo                \
        Java_com_nds_core_epg_diagnostics_ProximityDiagnosticsImpl_natGetProximityInfo

#define NATDIAGNOSTICS_natDestroyProximityInfo                \
        Java_com_nds_core_epg_diagnostics_ProximityDiagnosticsImpl_natDestroyProximityInfo

#endif /* FEATURE_PROXIMITY_SUPPORT */

#ifdef FEATURE_MEDIA_GATEWAY
#define NATDIAGNOSTICS_natGetMediaGatewayDiagnosticsImpl    \
        Java_com_nds_core_epg_diagnostics_MediaGatewayDiagnosticsImpl_natGetMediaGatewayDiagnosticsImpl
#define NATDIAGNOSTICS_natGetNumberOfRemoteClients    \
        Java_com_nds_core_epg_diagnostics_MediaGatewayDiagnosticsImpl_natGetNumberOfRemoteClients
#define NATDIAGNOSTICS_natGetRemoteClientList    \
        Java_com_nds_core_epg_diagnostics_MediaGatewayDiagnosticsImpl_natGetRemoteClientList
#define NATDIAGNOSTICS_natGetLocator    \
        Java_com_nds_core_epg_diagnostics_MediaGatewayClientInfoImpl_natGetLocator
#define NATDIAGNOSTICS_natGetLocatorType    \
        Java_com_nds_core_epg_diagnostics_MediaGatewayClientInfoImpl_natGetLocatorType

#endif

#ifdef FEATURE_SWM_SUPPORT
#define NATDIAGNOSTICS_natGetSwmDiagnostics                   \
        Java_com_nds_core_epg_diagnostics_SWMDiagnosticsImpl_natGetSwmDiagnostics

#define NATDIAGNOSTICS_natGetTunerStateInfo     \
        Java_com_nds_core_epg_diagnostics_TunerStateInfoImpl_natGetTunerStateInfo
#endif /* FEATURE_SWM_SUPPORT */


#ifdef FEATURE_NETFLIX_APP
#define NATDIAGNOSTICS_natGetNetflixDiagnostics                   \
        Java_com_nds_core_epg_diagnostics_NetflixDiagnosticsImpl_natGetNetflixDiagnostics
#endif /* FEATURE_NETFLIX_APP */


#define NATDIAGNOSTICS_natGetFrontEndSourceType     \
        Java_com_nds_core_epg_diagnostics_FrontEndDiagnosticsImpl_natGetFrontEndSourceType

#define NATDIAGNOSTICS_natRequestCMDCServerStatus     \
        Java_com_nds_core_epg_diagnostics_CMDCServerDiagnosticsImpl_natRequestCMDCServerStatus

#define NATDIAGNOSTICS_natCancelCMDCServerStatusRequest     \
        Java_com_nds_core_epg_diagnostics_CMDCServerDiagnosticsImpl_natCancelCMDCServerStatusRequest

/* Feature DCSS reprogramming*/
#ifdef FEATURE_DCSS_REPROGRAMMING
#define  NATDIAGNOSTICS_natGetLastSuccessfullStageVersion   \
           Java_com_nds_core_epg_diagnostics_DcssReprogramDiagnosticsimpl_natGetLastSuccessfullStageVersion
#endif

#ifdef FEATURE_CHANNEL_SEGMENTATION
#define NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo   \
        Java_com_nds_core_epg_diagnostics_ChannelSegmentationDiagnosticsInfoImpl_natGetChannelSegmentationDiagnosticsInfo
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#endif /*  _NAT_NATDIAGNOSTICS_H_ */

