/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of DEVICE Module                        *
*  File Name           :  natdevice.h                                         *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with Java part.It exposes         *
*                         functionsto Java related with Device                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_PLUGGABLE_DEVICE

#ifndef _NAT_DEVICE_H_
#define _NAT_DEVICE_H_

/* JNI Structures corresponding to the Java Objects */

/* Structrue for USB BUS informaton */
typedef struct
	_JNI_USB_BUS_INFORMATION
	{
		jstring            vendorName;
		jstring   	       serialNumber;
		jstring   	       deviceName;
		jstring 	       productName;
		jint			busType;
		jint     		vendorId;
		jint     		productId;
		jint     		deviceClass;
		jint     		subClass;
		jint     		protocol;
		jint 			busSpeed;
	} JNI_USB_BUS_INFORMATION;

/* Structrue for ESATA BUS informaton */
typedef struct
	_JNI_ESATA_BUS_INFORMATION
	{
		jstring             modelNumber;
		jstring             serialNumber;
		jstring             deviceName;
		jstring             firmwareRevision;
		jstring             manufacturerID;
		jint                busType;
	} JNI_ESATA_BUS_INFORMATION;

/* Structrue for RGMII BUS informaton */
typedef struct
	_JNI_RGMII_BUS_INFORMATION
	{
		jint			busType;
	} JNI_RGMII_BUS_INFORMATION;

/* Structrue for storage device informaton */
typedef struct
    _JNI_STORAGE_DEVICE
    {
        jstring         name;
        jint            busType;
        jint            deviceType;
        jint            deviceHandle;
        jint            lastError;
        jint            lastErrorReason;
        jobject         storageDeviceValidationHandler;
        jobject         storageDeviceStatusHandler;
        jlong           sectorCount;
        jint            deviceMode;
        jint            sectorSize;
        jint            powerState;
        jboolean        isInternal;
    } JNI_STORAGE_DEVICE;

/* JNI Structrue for tuner device informaton */
typedef struct _JNI_TUNER_DEVICE
{
    jstring name;
    jint busType;
    jint deviceType;
    jint  deviceHandle;
    jint lastError;
    jint lastErrorReason;
    jint tunerType;
    jint tunerMode;
    jint isWhiteListed;
} JNI_TUNER_DEVICE;

/* Structrue for DEVICE filter */
typedef struct
	_JNI_DEVICE_FILTER
	{
		jint			busType;
		jint    		deviceType;
	} JNI_DEVICE_FILTER;

/*JNI structure for device list*/
typedef struct
    _JNI_DEVICE_LIST_IMPL
	{
		jint	listSize;
	} JNI_DEVICE_LIST_IMPL;

/*
This is a JNI structure that can be later extended so that if any other device is attached other then USB
then can be taken care here itself.
*/
typedef struct
    _JNI_DEVICE
	{
		jstring			name;
		jint			busType;
		jint			deviceType;
		jint			deviceHandle;
		jint			lastError;
		jint			lastErrorReason;
	} JNI_DEVICE;

/*Structure for wifi device information*/
typedef struct _JNI_WIFI_DEVICE
{
    jstring name;
    jint busType;
    jint deviceType;
    jint deviceHandle;
    jint lastError;
    jint lastErrorReason;
    jbyteArray devMacAddr;
    jstring uuID;
    jint operatingModes;
    jint wpsConfigMethods;
    jint features;
    jint estimatedScanTime;
    jint estimatedConnectTime;
}JNI_WIFI_DEVICE;

typedef struct _JNI_PVR_EXTENDED_DEVICE_INFO
{
    jint partitionType;
    jint deviceHandle;
    jint fullSize;
    jint freeSize;
    jint usedSize;
    jint estimatedSize;
    jint fullDuration;
    jint freeDuration;
    jint usedDuration;
    jint estimatedDuration;
}JNI_PVR_EXTENDED_DEVICE_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_ESATA_BUS_INFORMATION* JNI_ESATA_BUS_INFORMATION_OBJREF;
    typedef JNI_STORAGE_DEVICE * JNI_STORAGE_DEVICE_OBJREF;
    typedef JNI_DEVICE_LIST_IMPL * JNI_DEVICE_LIST_IMPL_OBJREF;
    typedef JNI_DEVICE * JNI_DEVICE_OBJREF;
    typedef JNI_USB_BUS_INFORMATION * JNI_USB_BUS_INFORMATION_OBJREF;
    typedef JNI_RGMII_BUS_INFORMATION * JNI_RGMII_BUS_INFORMATION_OBJREF;
    typedef JNI_DEVICE_FILTER * JNI_DEVICE_FILTER_OBJREF;
    typedef JNI_WIFI_DEVICE * JNI_WIFI_DEVICE_OBJREF;
    typedef JNI_TUNER_DEVICE * JNI_TUNER_DEVICE_OBJREF;
    typedef JNI_PVR_EXTENDED_DEVICE_INFO* JNI_PVR_EXTENDED_DEVICE_INFO_OBJREF;
#else
    typedef jobject JNI_ESATA_BUS_INFORMATION_OBJREF;
    typedef jobject JNI_STORAGE_DEVICE_OBJREF;
    typedef jobject JNI_DEVICE_LIST_IMPL_OBJREF;
    typedef jobject JNI_DEVICE_OBJREF;
    typedef jobject JNI_USB_BUS_INFORMATION_OBJREF;
    typedef jobject JNI_RGMII_BUS_INFORMATION_OBJREF;
    typedef jobject JNI_DEVICE_FILTER_OBJREF;
    typedef jobject JNI_WIFI_DEVICE_OBJREF;
    typedef jobject JNI_TUNER_DEVICE_OBJREF;
    typedef jobject JNI_PVR_EXTENDED_DEVICE_INFO_OBJREF;
#endif

/* Structrue for storage device status entry */
typedef struct
	_STORAGE_DEVICE_STATUS_LIST_ENTRY
	{
		jobject											handler;		/* The Java listener object ID */
#ifndef FEATURE_STANDARD_JNI
		FDMethod										*methp;			/* The method pointer of the Java listener */
#else
		NAT_METHOD										  methp;			/* The method pointer of the Java listener */
#endif
		OBJ_TAG											deviceHandle;	/* Device Handle - fill at the time of listener registeration */
		struct _STORAGE_DEVICE_STATUS_LIST_ENTRY		*next;
	} STORAGE_DEVICE_STATUS_LIST_ENTRY;

typedef struct _JNI_STORAGE_DEVICE_ERROR
{
   jintArray jErrorCode;
} JNI_STORAGE_DEVICE_ERROR;
STATUS
    NATPLUGGABLEDEVICE_SerializeDevice(_in_ NatEnv *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jDeviceObj);

STATUS
    NATPLUGGABLEDEVICE_SerializeStorageDevice(_in_ NatEnv *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jStorageDeviceObj);
STATUS
    NATPLUGGABLEDEVICE_DeSerializeDeviceFilter (_in_ NatEnv *env,
            _in_ jobject jDeviceFilter, _out_ ENG_DEVICE_FILTER* device_filter);

STATUS NATPLUGGABLEDEVICE_SerializeWifiDeviceCapabilities(_in_ void *env,
    _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jObjWifiDevice);

#define NATPLUGGABLEDEVICE_natSetDeviceConnectionHandlerCallback				\
	Java_com_nds_core_pluggable_device_DeviceManagerImpl_natSetDeviceConnectionHandlerCallback

#define NATPLUGGABLEDEVICE_natCreateDeviceList							\
	Java_com_nds_core_pluggable_device_DeviceListImpl_natCreateDeviceList

#define NATPLUGGABLEDEVICE_natDestroyDeviceList						\
	Java_com_nds_core_pluggable_device_DeviceListImpl_natDestroyDeviceList

#define NATPLUGGABLEDEVICE_natGetDeviceFromIndex						\
	Java_com_nds_core_pluggable_device_DeviceListImpl_natGetDeviceFromIndex

#define NATPLUGGABLEDEVICE_natGetDeviceFromDeviceHandle						\
	Java_com_nds_core_pluggable_device_DeviceManagerImpl_natGetDeviceFromDeviceHandle

#define NATPLUGGABLEDEVICE_natGetStorageDeviceFromIndex						\
	Java_com_nds_core_pluggable_device_DeviceListImpl_natGetStorageDeviceFromIndex

#define NATPLUGGABLEDEVICE_natGetStorageDeviceFromDeviceHandle				\
		Java_com_nds_core_pluggable_device_DeviceManagerImpl_natGetStorageDeviceFromDeviceHandle

#define NATPLUGGABLEDEVICE_natGetUSBBusInfoFromDeviceHandle					\
		Java_com_nds_core_pluggable_device_USBBusInformationImpl_natGetUSBBusInfoFromDeviceHandle

#define NATPLUGGABLEDEVICE_natGetESATABusInfoFromDeviceHandle					\
			Java_com_nds_core_pluggable_device_ESATABusInformationImpl_natGetESATABusInfoFromDeviceHandle

#define NATPLUGGABLEDEVICE_natGetRGMIIBusInfoFromDeviceHandle					\
		Java_com_nds_core_pluggable_device_RGMIIBusInformationImpl_natGetRGMIIBusInfoFromDeviceHandle

#define NATPLUGGABLEDEVICE_natRegisterDeviceStatusListener						\
		Java_com_nds_core_pluggable_device_StorageDeviceImpl_natRegisterDeviceStatusListener

#define NATPLUGGABLEDEVICE_natDeRegisterDeviceStatusListener					\
		Java_com_nds_core_pluggable_device_StorageDeviceImpl_natDeRegisterDeviceStatusListener

#define NATPLUGGABLEDEVICE_natProcessValidation							\
		Java_com_nds_core_pluggable_device_StorageDeviceValidator_natProcessValidation

#define NATPLUGGABLEDEVICE_natGetDeviceMode										\
		Java_com_nds_core_pluggable_device_StorageDeviceImpl_natGetDeviceMode

#define NATPLUGGABLEDEVICE_natSetDeviceMode										\
		Java_com_nds_core_pluggable_device_StorageDeviceImpl_natSetDeviceMode

#define NATPLUGGABLEDEVICE_natFormat									\
		Java_com_nds_core_pluggable_device_StorageDeviceFormator_natFormat

#define NATPLUGGABLEDEVICE_natGetDeviceType									\
		Java_com_nds_core_pluggable_device_DeviceListImpl_natGetDeviceType

#define NATPLUGGABLEDEVICE_natFindDeviceByDeviceHandle				\
		Java_com_nds_core_pluggable_device_DeviceListImpl_natFindDeviceByDeviceHandle

#define NATPLUGGABLEDEVICE_natGetValidationMode                     \
        Java_com_nds_core_pluggable_device_DeviceManagerImpl_natGetValidationMode

#define NATPLUGGABLEDEVICE_natSetValidationMode                     \
        Java_com_nds_core_pluggable_device_DeviceManagerImpl_natSetValidationMode

#define NATPLUGGABLEDEVICE_natGetWifiDeviceCapability                     \
        Java_com_nds_core_pluggable_device_DeviceManagerImpl_natGetWifiDeviceCapability

#define NATPLUGGABLEDEVICE_natGetWifiDeviceFromIndex                     \
        Java_com_nds_core_pluggable_device_DeviceListImpl_natGetWifiDeviceFromIndex

#define NATPLUGGABLEDEVICE_natGetStatus    \
        Java_com_nds_core_pluggable_device_StorageDeviceImpl_natGetStatus

#define NATPLUGGABLEDEVICE_natGetTunerDeviceFromDeviceHandle \
    Java_com_nds_core_pluggable_device_DeviceManagerImpl_natGetTunerDeviceFromDeviceHandle

#define NATPLUGGABLEDEVICE_natGetTunerDeviceFromIndex \
    Java_com_nds_core_pluggable_device_DeviceListImpl_natGetTunerDeviceFromIndex

#define NATPLUGGABLEDEVICE_natGetPVRExtendedDeviceInfo \
    Java_com_nds_core_pluggable_device_PVRExtendedDeviceInfoImpl_natGetPVRExtendedDeviceInfo

#define NATPLUGGABLEDEVICE_natGetActualFreeDiskSize \
    Java_com_nds_core_pluggable_device_PVRExtendedDeviceInfoImpl_natGetActualFreeDiskSize

#define NATPLUGGABLEDEVICE_natGetDevicePartitionType    \
        Java_com_nds_core_pluggable_device_StorageDeviceImpl_natGetDevicePartitionType
#ifdef FEATURE_USB_CAM
#define NATPLUGGABLEDEVICE_natGetUsbCamStatus   \
        Java_com_nds_core_pluggable_device_USBCAMDeviceImpl_natGetUsbCamStatus
#endif/*FEATURE_USB_CAM*/

#endif /* _NAT_DEVICE_H_*/
#endif /* FEATURE_PLUGGABLE_DEVICE */