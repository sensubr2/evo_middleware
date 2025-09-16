/*	  
      author Igor Sloutsker
      version 2.451.17
      date 31 May 2009
*/

/** @mainpage XTV Device Manager API

      @image html NDSLogo.gif 

     @section Document Information & Copyright

        Document Title: XTV: Device Manager API   @n
        Document Number: XTV-API-109     @n
        Issue: 1  @n
        Release date: 14 June 2009  @n
        Owner: Igor Sloutsker  @n
        Writer: Mordechai Brown   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n@n
        © NDS Limited 2009. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property of NDS Limited.
        The technologies herein may be the subject of patents pending and granted or other similar protection.
        This document must not be used for commercial purposes other than your own internal discussions, nor copied,
         disclosed, reproduced, stored in a retrieval stem, or transmitted in any form or by any means (electronic,
         mechanical, photocopying, recording, or otherwise), or otherwise used, whether in whole or in part except
         in accordance with the prior written agreement of NDS Limited.
        NDS Limited reserves the right to request the return of this document at any time and any copies thereto.
        NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

  @section applicability Applicability
		  
	This API covers applies to Device Manager component Version: 2.451.17, designed for Evolution set-top boxes.

    @section Terms Terms and Definitions

    The following terms are used in this document.@n

    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Term</b></TD>
      <TD ALIGN = "left"> <b>Definition</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> device </TD>
      <TD ALIGN = "left"> A set-top box hardware entity that is managed (e.g., connected, disconnected, or its state changed) by the Device Manager </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> user </TD>
      <TD ALIGN = "left"> Device Manager client that requests notifications about device connections/disconnections and other state changes </TD>
    </TR> */

/* End of Main Page */

	

/** @brief Tests are requested using the function XHddLowTestExecuteOnDisk, described in XT-T064.
  
	The Device Manager has the following responsibilities and features:
	- Maintains the list of connected devices, manages their power and represents offers API for other components to 
		allow their interaction with the devices.
	- Detects newly connected devices, properly activates them, and notifyies its users about the new devices. 
	- Detects device disconnections, properly deactivates it, and notifies its users about device disconnections.
	- Maintains a list of device users, stores their access requirements for devices and allocates the devices, if 
		required for specific exclusive tasks.
	
	Each device can have its own specific activation sequence. 
	
	Any device may perform different specific tasks in different projects.

	To support the requirements the Device Manager has:
	- <b>Generic code</b>, which handles part of device discovery and management, notifications to users about devices state 
		changes
	- <b>Device specific code</b>, which handles device discovery, creation, activation and disconnection tasks
	- <b>Project specific code</b>, which handles project specific features (like disk short test, health check) required for 
		some types of devices.

	The Device Manager is divided to four main entities:
	- Device Discovery — responsible for discovery of device connection/disconnection.
	- Device Factory — responsible for a device creation/destruction.
	- XDevice — responsible for a specific device activity starting from its connection and until its disconnection.
	- Device Manager Main — responsible for device management and interaction between internal modules and with external 
		components.
		
See @ref sequences for graphic descriptions of interactions with Device Manager.

	@note This version of Device Manager does not support the following:
	- Power management for external devices
	- Several logical devices for the same physical device
	- More then one simultaneously connected physical device
	- Dynamic devices creation/destruction
	- Project -specific features (process plug-ins) for devices
*/
	
    
/*!	\page sequences Usage Scenarios with Sequence Diagrams
	
	\section HighInitWithRecovery High Init With Recovery
	The figure below describes high-level initialization of the STB with XDB recovery.
	\image html DEVMAN_HighInitWithRecovery.GIF 

	\section HighInitIntDiskExists High Init When an Internal Disk Exists
	The figure below describes high-level initialization when the STB has an internal disk.
	\image html DEVMAN_HighInitIntDiskExists.GIF 

	\section HighInitExtPVRableDeviceAlreadyConnected High Initialize When an External PVR-capable Device Is Already Connected
	The figure below describes high-level initialization when an external device with PVR capability is already connected to the STB at boot time.
	\image html DEVMAN_HighInitExtPVRableDeviceAlreadyConnected.GIF

	\section HighInitDeviceConnectedAfterEPGInit High Initialize When a Device Is Connected After EPG Initialization
	The figure below describes device connection at run time when all components are already initialized.
	\image html DEVMAN_HighInitDeviceConnectedAfterEPGInit.GIF 

	\section HighInitConnectNonPvrCapableDevice High Initialize When Connecting a Non-PVR-capable Device
	The figure below describes high-level initialization when an external device without PVR capability is connected to the STB.
	\image html DEVMAN_HighInitConnectNonPvrCapableDevice.GIF 

	\section HighInitConnectDeviceNotInWhiteList High Init Connect When the Device Is Not on the White List
	The figure below describes high-level initialization when a connected device is not permitted by the white list check.
	\image html DEVMAN_HighInitConnectDeviceNotInWhiteList.GIF

	\section FormatNewDevice Format a New Device
	The figure below describes the format process of a logical device.
	\image html DEVMAN_FormatNewDevice.GIF

	\section FormatDeviceWithErrors Format a Device With Errors
	The figure below describes an unsuccessful format process of a logical device.
	\image html DEVMAN_FormatDeviceWithErrors.GIF

*/

/* End of Related Pages */

/* * @defgroup intro Introduction to the Device Manager */
/** @defgroup deviceman Device Manager 
	this is the place for introductory text.
	*/

	/** @defgroup functions Device Manager API Documentation
    @ingroup deviceman  */

	

#ifndef __TEM_XDEV_37__
#define __TEM_XDEV_37__

#include "xtvtypes.h"  /* general type information */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_common.h"   /* component ids to be used in error codes generation */

#ifdef XDEVMAN_LABRAT_BUILD
#include "x37_stubs.h"
#endif

/* @{ */
typedef XULONG XDEVMAN_PHYSICAL_DEVICE_HANDLE; /*!< @brief Unique physical device handle */

typedef XULONG XDEVMAN_LOGICAL_DEVICE_HANDLE;  /*!< @brief Unique logical device handle */

typedef XULONG XDEVMAN_USER_HANDLE; /*!< @brief Unique device user */

#define XDEVMAN_ILLEGAL_HANDLE 0xFFFFFFFF /*!< @brief Illegal device handle value */

#define XDEVMAN_MAX_DEVICES     8 /*!< @brief Max allowed devices number */

#define XDEVMAN_MAX_USER_NAME_LENGTH 16 /*!< @brief Max allowed user name length including null terminator */

#if defined(XTVSER_ENABLE_ANDROID_PLATFORM) || defined(XTVSER_FEATURE_USE_TMPFS)
#define XDEVMAN_MAX_DRIVE_LETTER_LENGTH 60 /*!< @brief Max allowed drive letter length */
#else
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#define XDEVMAN_MAX_DRIVE_LETTER_LENGTH 12 /*!< @brief Max allowed drive letter length */
#else
#define XDEVMAN_MAX_DRIVE_LETTER_LENGTH 3 /*!< @brief Max allowed drive letter length in format 'a:\\0' */
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#endif /*XTVSER_ENABLE_ANDROID_PLATFORM*/
#define XDEV_MAX_PRODUCT_NAME_LENGTH 127 /*!< @brief Max allowed product name length */

#define XDEV_MAX_MANUFACTURER_LENGTH 127 /*!< @brief Max allowed manufacturer length */

#define XDEV_MAX_SERIAL_NUMBER_LENGTH 127 /*!< @brief Max allowed serial number length */

#define XDEVMAN_TIMEOUT_INFINITE 0xFFFFFFFF /*!< @brief Infinite timeout */

#define XDEVMAN_MAX_UNIQUE_DISK_ID_LEN  (18)

/** @brief Defines possible physical device types */

typedef enum XDEVMAN_PHYSICAL_DEVICE_TYPE_
{
	E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF = 0, /*!< @brief Undefined device */

	E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, /*!< @brief Device type to refer to all device types - must be the first enum value */

	E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC, /*!< @brief Generic mass storage device */

	E_XDEVMAN_PHYSICAL_DEVICE_TYPE_LAST /*!< @brief Enum last value */
} XDEVMAN_PHYSICAL_DEVICE_TYPE;


/** @brief Defines possible logical device types */

typedef enum XDEVMAN_LOGICAL_DEVICE_TYPE_
{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF = 0, /*!< @brief Undefined device */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, /*!< @brief Device type to refer to all device types - must be the first enum value */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,  /*!< @brief Internal HDD */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,  /*!< @brief External expansion HDD */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, /*!< @brief Internal flash memory */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM, /*!< @brief tempfs RAM disk */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST /*!< @brief Enum last value */
} XDEVMAN_LOGICAL_DEVICE_TYPE;


/** @brief Defines possible power states */

typedef enum XDEVMAN_POWER_STATE_
{
	E_XDEVMAN_POWER_STATE_UNDEF, /*!< @brief Device power is undefined */
	
	E_XDEVMAN_POWER_STATE_ON,  /*!< @brief Device power is on - it can be accessed */
	E_XDEVMAN_POWER_STATE_SAVE,  /*!< @brief Device has entered power saving mode - it can NOT be accessed */

	E_XDEVMAN_POWER_STATE_LAST /*!< @brief Enum last value */
} XDEVMAN_POWER_STATE;

/** @brief Defines exclusive access states */

typedef enum XDEVMAN_EXCLUSIVE_STATE_
{
	E_XDEVMAN_EXCLUSIVE_UNDEF, /*!< @brief Device exclusive state is undefined */

	E_XDEVMAN_EXCLUSIVE_FREE,  /*!< @brief Device is free - it can be accessed */
	E_XDEVMAN_EXCLUSIVE_BUSY,  /*!< @brief Device is busy - it can NOT be accessed */

	E_XDEVMAN_EXCLUSIVE_LAST /*!< @brief Enum last value */
} XDEVMAN_EXCLUSIVE_STATE;

/** @brief Defines disk activation states */

typedef enum XDEVMAN_DISK_ACTIVATION_STATE_
{
	XDEVMAN_DISK_ACTIVATION_STATE_UNDEF,  /*!< @brief Device activation state is undefined */

	XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED,  /*!< @brief Device is disconnected */
	XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED,  /*!< @brief Device is connected */
	XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT,  /*!< @brief Device is connected and mounted, but uses an unsupported format*/
	XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED,  /*!< @brief Device is connected, mounted, and formatted */
	XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE,  /*!< @brief Device activation successfully finished */

	XDEVMAN_DISK_ACTIVATION_STATE_LAST  /*!< @brief Enum last value */
} XDEVMAN_DISK_ACTIVATION_STATE;

/** @brief Defines possible device requests by user */

typedef enum XDEVMAN_DEVICE_NEED_
{
	XDEVMAN_DEVICE_NEED_UNDEF, /*!< @brief Device need is undefined */
	XDEVMAN_DEVICE_NEED_NONE,	/*!< @brief Device is not needed */
	XDEVMAN_DEVICE_NEED_SHARE,	/*!< @brief Device is needed for shared access */
	XDEVMAN_DEVICE_NEED_EXCLUSIVE, /*!< @brief Device is needed for exclusive access */

	XDEVMAN_DEVICE_NEED_LAST /*!< @brief Enum last value */
}XDEVMAN_DEVICE_NEED;

/** @brief Defines possible physical device types */

typedef enum XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_
{
	E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_USB,   /*!< @brief Device is of type USB Mass Storage */

	E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_ESATA,  /*!< @brief Device is of type Embedded SATA */

	E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_TUNER/*!< @brief Device is of type USB DTT */
} XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE;

/** @brief Defines all states supplied by a disk */

typedef struct XDEVMAN_DISK_STATES_
{
	XDEVMAN_POWER_STATE PowerState; /*!< @brief Device power state */
	XDEVMAN_EXCLUSIVE_STATE ExclusiveState; /*!< @brief Exclusive use state */
	XDEVMAN_DISK_ACTIVATION_STATE ActivationState; /*!< @brief Device activation state */

}XDEVMAN_DISK_STATES;

/** @brief Defines device states per specific device */

typedef union XDEVMAN_STATES_SPEC_
{	
	XDEVMAN_DISK_STATES DiskStates; /*!< @brief Disk device states */
}XDEVMAN_STATES_SPEC;

/** @brief Defines logical device disk information */

typedef struct XDEVMAN_LOGICAL_DEVICE_DISK_INFO_
{
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]; /*!< @brief Drive letter */
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];	/*!< @brief A unique disk label */
}XDEVMAN_LOGICAL_DEVICE_DISK_INFO;
 
/** @brief Defines specific information for a logical device per device type */

typedef union XDEVMAN_LOGICAL_DEVICE_SPEC_
{
	XDEVMAN_LOGICAL_DEVICE_DISK_INFO diskInfo;	/*!< @brief Disk device information */
}XDEVMAN_LOGICAL_DEVICE_SPEC;
 
/* XDEVMAN logical devices capabilities flags */
#define XDEVMAN_LD_CAPABILITY_DATABASE 0x0001 /*!< @brief Device is capable of storing a database */

#define XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE 0x0002 /*!< @brief Device is capable of storing audio/video content */

#define XDEVMAN_LD_CAPABILITY_PVR 0x0004 /*!< @brief Device is capable of realizing PVR functionality */

/** @brief Contains information about a logical device */

typedef struct XDEVMAN_LOGICAL_DEVICE_INFO_
{
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType;	/*!< @brief Ddefines device type */
	XULONG nCapabilitiesFlags; /*!< @brief Capabilities of device stored as flags */
	XSTATUS nLastErrorStatus; /*!< @brief Value of last error occured in the device */
	XBOOL isPrepareDisconnection; /*!< @brief Is set to TRUE if the device is requested to prepare its disconnection */
	XDEVMAN_STATES_SPEC DeviceStates;	/*!< @brief Defines device states */
	XDEVMAN_LOGICAL_DEVICE_SPEC deviceSpec;	/*!< @brief Represents logical device specific info */
}XDEVMAN_LOGICAL_DEVICE_INFO;


/** @brief Value to use for logical device search in #XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO */

typedef union XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE
{
    XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]; /*!< @brief Drive letter */
    XCHAR diskLabel[XTV_DISK_LABEL_LENGTH]; /*!< @brief A unique disk label */
}XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE;
 
/** @brief The type to use for logical device search in #XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO */

typedef enum _XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE
{
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_NONE, /*!< @brief Search criteria not defined */
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER,/*!< @brief Search criterion is drive letter */
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL,/*!< @brief Search criterion is label/disk label */
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DISKUNIQUE_ID,/*!< @brief Search criterion is disk Unique ID*/
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LAST/*!< @brief Search criteria - last value */
}XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE;

typedef enum _XDEVMAN_LOGICAL_DEVICE_PROP_ {
    XDEVMAN_LOGICAL_DEVICE_PROP_UNDEF,              /*!< @brief property not defined */
    XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,     /*!< @brief property disk Unique ID*/
    XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,  /*!< @brief property capabiliies flag*/
    XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER,       /*!< @brief property is drive letter */
    XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL,         /*!< @brief property disk label */
    XDEVMAN_LOGICAL_DEVICE_PROP_LAST                /*!< @brief property - last value */
} XDEVMAN_LOGICAL_DEVICE_PROP;

/** @brief Contains information required to search for a logical device */

typedef struct _XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
{
    XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE key; /*!< @brief Search criteria*/
    XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE value; /*!< @brief Search value */
}XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO;

/** @brief Enumerates the possible logical device process types */

typedef enum _XDEVMAN_PROCESS_TYPE
{
    E_XDEVMAN_PROCESS_TYPE_NONE, /*!< @brief Device process type is undefined */
    E_XDEVMAN_PROCESS_TYPE_FORMAT, /*!< @brief Device process type is format*/
	E_XDEVMAN_PROCESS_TYPE_DISK_SUSPEND, /*!< @brief Device process type is disk suspend.*/
	E_XDEVMAN_PROCESS_TYPE_RELEASE_DISK, /*!< @brief Device process type is disk release*/
    E_XDEVMAN_PROCESS_TYPE_LAST /*!< @brief Enum last value */
}XDEVMAN_PROCESS_TYPE;

/** @brief Contains information required for the logical device format process */

typedef struct _XDEVMAN_PROCESS_FORMAT_DATA
{
	XULONG nCapabilitiesFlags; /*!< @brief Requested capabilities for the newly formatted device */
	XBOOL bRebootRequired;/*!< @brief XTRUE if reboot required after forwat, XFALSE otherwise */
	XPARTITON_TYPE ePartitionType; /*!< @brief Format the drive with the given partition type  */
	XBOOL bForbidUpdateModificationTime; /*!< @brief If XTRUE, the modification time for the files on the drive will not be updated */
}XDEVMAN_PROCESS_FORMAT_DATA;

/** @brief Contains process data used by #XDEVMAN_PROCESS_INFO */

typedef union _XDEVMAN_PROCESS_DATA
{
	XDEVMAN_PROCESS_FORMAT_DATA formatData;/*!< @brief Format process data */
}XDEVMAN_PROCESS_DATA;

/** @brief Contains information for internal usage by device manager, should NOT be changed by external clients */
typedef struct _XDEVMAN_CONTROL_DATA
{
	XULONG m_nVersion; /*!< @brief For internal use only */
	XULONG m_nControlValue; /*!< @brief For internal use only */
}XDEVMAN_CONTROL_DATA;

/** @brief Contains information required for a logical device process */

typedef struct _XDEVMAN_PROCESS_INFO
{
	XDEVMAN_PROCESS_TYPE type;/*!< @brief Device process type  */
	XDEVMAN_PROCESS_DATA data;/*!< @brief Data required for the given process type */
	XDEVMAN_CONTROL_DATA control; /*!< @brief The control data is for internal usage, should NOT be set by external clients*/
}XDEVMAN_PROCESS_INFO;
 
/** @brief Enumerates the possible activities of a logical or physical device */

typedef enum XDEVMAN_ACTIVITY_TYPE_
{
	E_XDEVMAN_ACTIVITY_TYPE_UNDEF,

	E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED, /*!< @brief New device was detected */
	E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED, /*!< @brief a physical device was disconnected */
	E_XDEVMAN_ACTIVITY_TYPE_DEVICE_ERROR_OCCURED, /*!< @brief An error occurred in the device */
	E_XDEVMAN_ACTIVITY_TYPE_DISK_SUSPENDED, /*!< @brief device was suspended*/
	E_XDEVMAN_ACTIVITY_TYPE_RELEASE_DISK, /*!< @brief device should be released*/
	E_XDEVMAN_ACTIVITY_TYPE_LAST

}XDEVMAN_ACTIVITY_TYPE;

/** @brief Enumerates the physical device process types */
typedef enum XDEVMAN_DISCONNECTION_MODE_
{
	E_XDEVMAN_DISCONNECTION_MODE_SAFE = 0x00, /*!< @brief Device is safely removed */
	E_XDEVMAN_DISCONNECTION_MODE_UNSAFE /*!< @brief Device is unplugged unsafely */

}XDEVMAN_DISCONNECTION_MODE;


/** @brief Enumerates the physical device process types */

typedef enum XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_
{
	E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_NONE,

	E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION,  /*!< @brief Runs a process, which permits or forbids activating a connected device */
	E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT, /*!< @brief Runs a process, which instructs the Device Manager to disconnect the specified device */

	E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_LAST

}XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE;

/** @brief Enumerates the process steps */

typedef enum _XDEVMAN_PROCESS_STEP
{
	E_XDEVMAN_PROCESS_STEP_UNDEF,

	E_XDEVMAN_PROCESS_STEP_PREPARE, /*!< @brief Prepares a device for a requested processing */
	E_XDEVMAN_PROCESS_STEP_EXECUTE, /*!< @brief Runs a requested process */

	E_XDEVMAN_PROCESS_STEP_LAST
}XDEVMAN_PROCESS_STEP;

/** @brief Contains the data required for a permission process of a physical device */

typedef struct _XDEVMAN_PHYSICAL_DEVICE_PROCESS_PERMISSION_DATA
{
	XBOOL bConnectionAllowed;/*!< @brief XTRUE if device activation is allowed, XFALSE otherwise */
}XDEVMAN_PHYSICAL_DEVICE_PROCESS_PERMISSION_DATA;

/** @brief Contains the data required for a disconnection process of a physical device */

typedef struct _XDEVMAN_PHYSICAL_DEVICE_PROCESS_DISCONNECTION_DATA
{
	XDEVMAN_PROCESS_STEP step;/*!< @brief step of processing */
}XDEVMAN_PHYSICAL_DEVICE_PROCESS_DISCONNECTION_DATA;

/** @brief Contains physical device process data used by #XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO */

typedef union _XDEVMAN_PHYSICAL_DEVICE_PROCESS_DATA
{
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_PERMISSION_DATA permissionData;/*!< @brief Permission process data */
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_DISCONNECTION_DATA disconnectionData;/*!< @brief Disconnection process data */
}XDEVMAN_PHYSICAL_DEVICE_PROCESS_DATA;

/** @brief Contains information used for a physical device process */

typedef struct _XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO
{
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE type;/*!< @brief Device process type  */
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_DATA data;/*!< @brief Data required for the given process type */
	XDEVMAN_CONTROL_DATA control; /*!< @brief The control data is for internal usage, should NOT be set by external clients*/
}XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO;
 
/** @brief Contains generic information for a physical device */

typedef struct _XDEVMAN_PHYSICAL_DEVICE_GENERIC_INFO
{
	unsigned int nVendorId; /*!< @brief Vendor ID  */
	unsigned int nProductId; /*!< @brief Product ID */
	char pProductName[XDEV_MAX_PRODUCT_NAME_LENGTH]; /*!< @brief Product name, string */
	char pManufacturer[XDEV_MAX_MANUFACTURER_LENGTH]; /*!< @brief Manufacturer name */
	char pSerialNumber[XDEV_MAX_SERIAL_NUMBER_LENGTH]; /*!< @brief Serialnumber */
}XDEVMAN_PHYSICAL_DEVICE_GENERIC_INFO;

/** @brief Contains information about a physical device */

typedef struct XDEVMAN_PHYSICAL_DEVICE_INFO_
{
	XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType;	/*!< @brief Defines device type */
	XBOOL isPermissionExpected;  /*!< @brief If TRUE, then permission is expected to allow device connection */
	XBOOL isPrepareDisconnection; /*!< @brief Is set to TRUE if the device is requested to prepare its disconnection */
	XBOOL isGenericInfoValid;  /*!< @brief If TRUE, then the genericInfo contains valid information */
	XDEVMAN_PHYSICAL_DEVICE_GENERIC_INFO genericInfo; /*!< @brief Generic information supplied for the device*/
	XUSHORT nLogicalDevicesNum; /*!< @brief Number of logical devices existing on the physical device*/
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES]; /*!< @brief Handles of logical device existing on the physical device */
	/* in the future here can be added device specific information as union */
}XDEVMAN_PHYSICAL_DEVICE_INFO;

/* @} */

typedef struct _XDEVMAN_PHYSICAL_DEVICE_USB_INFO
{
	unsigned int nVendorId; /*!< @brief Vendor ID  */
	unsigned int nProductId; /*!< @brief Product ID */
	char         pProductName[XDEV_MAX_PRODUCT_NAME_LENGTH]; /*!< @brief Product name, string */
	char         pManufacturer[XDEV_MAX_MANUFACTURER_LENGTH]; /*!< @brief Manufacturer name */
	char         pSerialNumber[XDEV_MAX_SERIAL_NUMBER_LENGTH]; /*!< @brief Serialnumber */
}XDEVMAN_PHYSICAL_DEVICE_USB_INFO;

typedef struct _XDEVMAN_PHYSICAL_DEVICE_ESATA_INFO
{
	char pModelNumber[XDEV_MAX_PRODUCT_NAME_LENGTH]; /*!< @brief Product name, string */
	char pSerialNumber[XDEV_MAX_SERIAL_NUMBER_LENGTH]; /*!< @brief Serialnumber */
}XDEVMAN_PHYSICAL_DEVICE_ESATA_INFO;

typedef struct _XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO
{
	XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE busType;

	union
	{
		XDEVMAN_PHYSICAL_DEVICE_USB_INFO usbInfo;
		XDEVMAN_PHYSICAL_DEVICE_ESATA_INFO esataInfo;
	}info;
}XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO;

/** @brief Contains information about a physical device */

typedef struct XDEVMAN_PHYSICAL_DEVICE_INFO_EX_
{
	XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType;	/*!< @brief Defines device type */
	XBOOL isPermissionExpected;  /*!< @brief If TRUE, then permission is expected to allow device connection */
	XBOOL isPrepareDisconnection; /*!< @brief Is set to TRUE if the device is requested to prepare its disconnection */
	XBOOL isExtraInfoValid;  /*!< @brief If TRUE, then the genericInfo contains valid information */
	XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO extraInfo; /*!< @brief Extra information supplied for the device*/
	XUSHORT nLogicalDevicesNum; /*!< @brief Number of logical devices existing on the physical device*/
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES]; /*!< @brief Handles of logical device existing on the physical device */
	/* in the future here can be added device specific information as union */
}XDEVMAN_PHYSICAL_DEVICE_INFO_EX;

#define E_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED ((XNOTIFY_TYPE)600)	

/* @} */


/* [MORD] The following defines are used as notification identifiers by XClient component. The notifications are sent by the XCLIENT_SendNotification function and received by callback function XCLIENT_notifyFUNC. Notification parameters are shown for each one.
*/
/** @defgroup notifications Notifications Sent by Device Manager 
    @ingroup deviceman */

/* @{ */

/** @brief The device's power state has changed. Although its power state has changed, it can only be used if * XDEVMAN_DeviceIsReadyForUser pIsReady returns XTRUE.	
* Expects to receive the following parameters:									 
* 										- <i>id</i> 		Logical device handle
* 							 			- <i>payload</i>  	unsigned_short_val[0] :Old power state
* 										- <i>payload</i> 	unsigned_short_val[1] :New power state
*  
*  This belongs to the F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS notification group.
*/
#define E_XDEVMAN_NOTIFY_POWER_STATE_CHANGED ((XNOTIFY_TYPE)392) 


/** @brief The device's exclusive state has changed. Although its exclusive state has changed, it can only be used if XDEVMAN_DeviceIsReadyForUser pIsReady returns XTRUE.	
* Expects to receive the following parameters:									 
* 										- <i>id</i> 		Logical device handle
* 							 			- <i>payload</i>  	unsigned_short_val[0] :Old exclusive state
* 										- <i>payload</i> 	unsigned_short_val[1] :New exclusive state
*  
*  This belongs to the F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS notification group.
*/
#define E_XDEVMAN_NOTIFY_EXCLUSIVE_STATE_CHANGED ((XNOTIFY_TYPE)393) 

/** @brief The device's activation state has changed. Although its activation state has changed, it can only be used if XDEVMAN_DeviceIsReadyForUser pIsReady returns XTRUE.	
* Expects to receive the following parameters:									 
* 										- <i>id</i> 		Logical device handle
* 							 			- <i>payload</i>  	unsigned_short_val[0] :Old activation state
* 										- <i>payload</i> 	unsigned_short_val[1] :New activation state
*  
*  This belongs to the F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS notification group.
*/
#define E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED ((XNOTIFY_TYPE)394) 

/** @brief Device activity has been detected. Activity can be one of the following:
- PHYSICAL_DEVICE_DETECTED: A device has been connected to the STB. At this stage, the EPG either grants permission to the device or forbids the connection of the device, using the function #XDEVMAN_RunPhysicalDeviceProcess with PROCESS_TYPE = PERMISSION.
- DEVICE_ERROR_OCCURED: An error occurred in the device. The value of the nLastErrorStatus field of the #XDEVMAN_LOGICAL_DEVICE_INFO structure. If the error occurred when the device was in DISCONNECTED activation state, then the device should be reconnected. If the error occurred when the device was in CONNECTED activation state, then the device can be reconnected or formatted. If the error occurred in the FORMATTED connection state, then the device should be reformatted.
* 
* Expects to receive the following parameters:									 
* 						- <i>id</i> 		Device handle
* 						- <i>payload</i>  	unsigned_short_val[0] :0 = physical device, 1 = logical device
* 						- <i>payload</i> 	unsigned_short_val[1] :XDEVMAN_ACTIVITY_TYPE value
*  
*  This belongs to the F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS notification group.
*/
#define E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY ((XNOTIFY_TYPE)389) 

/* @} */

/** @addtogroup functions */

/* @{ */

#define XSTATUS_TIMEOUT ((XSTATUS)150)	/*!< @brief The function failed because timeout was reached before successful completion. */
#define XSTATUS_MOUNT_FAILED ((XSTATUS)151)	/*!< @brief The function failed because the mount failed. */
#define XSTATUS_FORMAT_FAILED ((XSTATUS)152)	/*!< @brief The function failed because the format failed. */
#define XDEVMAN_LABELING_FAILED ((XSTATUS)153)	/*!< @brief The function failed because the drive labeling failed. */
#define XSTATUS_BINDING_FAILED	((XSTATUS)154) /*!< @brief The function failed because the drive binding failed. */


#define XDEVMAN_ERR_NOT_FOUND			X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_NO_MATCH,"")
#define XDEVMAN_ERR_NOT_SUPPORTED		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_NOT_SUPPORTED,"")
#define XDEVMAN_ERR_INVALID_PARAM		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_INVALID_PARAMS,"")
#define XDEVMAN_ERR_DEVICE_DATA_WRITE	X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_FILE_WRITE_FAIL,"")
#define XDEVMAN_ERR_DEVICE_DATA_READ	X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_FILE_READ_FAIL,"")
#define XDEVMAN_ERR_TIMEOUT				X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_TIMEOUT,"")
#define XDEVMAN_ERR_DRIVE_MOUNT_FAILED	X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_MOUNT_FAILED,"")
#define XDEVMAN_ERR_DRIVE_FORMAT_FAILED	X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_FORMAT_FAILED,"")
#define XDEVMAN_ERR_DRIVE_LABELING_FAILED X_ERR_CREATE(_COMP_ID_DEVICEMAN, XDEVMAN_LABELING_FAILED,"")
#define XDEVMAN_ERR_DRIVE_BINDING_FAILED X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_BINDING_FAILED,"")


/*===========================================================================*/
/**  @brief Adds a device user
  *
  *	 The function adds a device user to the list of Device Manager users if 
  *	 it does not exist yet. If a user with the same name exists already, then 
  *  the existing handle will be returned.
  *
  *  @param[in] pcUserName User name {SIZENULL SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH)}
  *  @param[in] deviceType Type of device requested. If the given type 
  *  is #E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, then notifications on all types of devices will be received.
  *  @param[out] phDeviceUser Device user handle assigned to the user 
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesNativeUser
  *  @see XDEVMAN_RemoveDevicesUser
  */
XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName /* \XRPC IN SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH) */, 
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
							   XDEVMAN_USER_HANDLE* phDeviceUser /* \XRPC OUT */); 

/*===========================================================================*/
/**  @brief Removes a device user
  *
  *	 The function removes the specified device type from the notification list for the specified user
  *	 If it is the only device type in the user's notification list, then the hDeviceUser handle will be 
  *	 released also. All of the device types can be removed from the list
  *	 by E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL enum value. 
  *
  *  @param[in] hDeviceUser User handle {HANDLE}
  *  @param[in] deviceType Type of device the user is no longer interested in. If the given type 
  *  is E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL then the user will be removed completely.
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesUser
  *  @see XDEVMAN_AddDevicesNativeUser
  */
XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
								XDEVMAN_LOGICAL_DEVICE_TYPE deviceType); 

/*===========================================================================*/
/**  @brief Returns the connected devices for the specified device type
  *
  *	 The function returns a list of the connected devices for the specified device type.  
  *	 If the device type #E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL is specified, then the devices of 
  *	 all types will be returned in the list.
  *
  *  @param[in] deviceType Device type requested
  *  @param[out] phLDevices List of device handles of the specified device type{SIZECONST(XDEVMAN_MAX_DEVICES)}
  *  @param[out] pReturnedDevicesNum Number of actually returned devices
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  */
XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices /* \XRPC OUT */, 
									XUSHORT* pReturnedDevicesNum /* \XRPC OUT */); 

/*===========================================================================*/
/**  @brief Returns the device information for a given device handle
  *
  *  @param[in] hLDevice Handle of the device requested
  *  @param[out] pDeviceInfo Device information structure for the specified device
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  */
XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Returns the logical device handle according to the search parameters
  *
  *  @param[in] pInfo Search parameters for a logical device
  *  @param[out] phLDevice Logical device handle appropriated to the search criteria
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see  #XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
  */
XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo  /* \XRPC IN */, 
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice  /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Sets the device needed by a user
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[in] deviceNeed Required need type of the specified device 
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see @ref XDEVMAN_DEVICE_NEED
  */
XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED deviceNeed);

/*===========================================================================*/
/**  @brief Gets the device needed by a user
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[out] pDeviceNeed The need type set for the device by the user 
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see #XDEVMAN_DEVICE_NEED
  */
XSTATUS XDEVMAN_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED* pDeviceNeed  /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Returns whether the device is ready to be used by the user 
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[out] pIsReady Returns XTRUE if device is ready to be used, XFALSE otherwise
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  */
XSTATUS XDEVMAN_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
									 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									 XBOOL* pIsReady  /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Sets default values into the info structure for the requested process 
  *
  *  NOTE! All other fields in the pProcessInfo will be overriden by the function
  *
  *  @param[in] eProcessType Type of the requested process
  *  @param[in,out] pProcessInfo Information for the requested process
  *
  *  @return Returns X_OK if completed successfully, 
  *  - XDEVMAN_ERR_NOT_SUPPORTED if the process is not supported
  *  - Other status value if another error occurred 
  */
XSTATUS XDEVMAN_SetDefaultProcessInfo(XDEVMAN_PROCESS_TYPE eProcessType,
									  XDEVMAN_PROCESS_INFO* pProcessInfo  /* \XRPC IN OUT */);

/*===========================================================================*/
/**  @brief Executes the requested process 
  *
  *  @param[in] hLDevice Handle for a device
  *  @param[in] pProcessInfo Information for the requested process
  *
  *  @return Returns X_OK if completed successfully, 
  *  - XDEVMAN_ERR_NOT_SUPPORTED if the process is not supported by the device
  *  - XDEVMAN_ERR_NOT_FOUND if the supplied device handle does not exist
  *  - Other status value if another error occurred 
  */
XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
						   XDEVMAN_PROCESS_INFO* pProcessInfo  /* \XRPC IN*/);

/*===========================================================================*/
/**  @brief Returns the connected physical devices for the specified device type
  *
  *  The function returns a list of the connected devices for the specified device type.  
  *  If the device type #E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL is specified, then 
  *  devices of all types will be returned in the list.
  *
  *  @param[in] deviceType Device type requested
  *  @param[out] phPDevices List of device handles of the specified device type{SIZECONST(XDEVMAN_MAX_DEVICES)}
  *  @param[out] pReturnedDevicesNum Number of actually returned devices
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *
  *  @see XDEVMAN_GetConnectedDevices
  */
XSTATUS XDEVMAN_GetConnectedPhysicalDevices(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, 
											XDEVMAN_PHYSICAL_DEVICE_HANDLE* phPDevices /* \XRPC OUT */, 
											XUSHORT* pReturnedDevicesNum /* \XRPC OUT */); 

/*===========================================================================*/
/**  @brief Returns the physical device information for a given device handle
  *
  *  @param[in] hPDevice Device handle requested
  *  @param[out] pDeviceInfo Device information structure for the specified device
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *
  *  @see XDEVMAN_GetDeviceInfo
  */
XSTATUS XDEVMAN_GetPhysicalDeviceInfo(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
									  XDEVMAN_PHYSICAL_DEVICE_INFO* pDeviceInfo /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Returns the physical device information for a given device handle
  *
  *  @param[in] hPDevice Device handle requested
  *  @param[out] pDeviceInfo Device information structure for the specified device
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred
  *
  *  @see XDEVMAN_GetDeviceInfo
  */

XSTATUS XDEVMAN_GetPhysicalDeviceInfoEx(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									  XDEVMAN_PHYSICAL_DEVICE_INFO_EX* pDeviceInfo /* \XRPC OUT */);


/*===========================================================================*/
/**  @brief Executes the requested process on the specified physical device
  *
  *  @param[in] hPDevice Handle for a physical device
  *  @param[in] pProcessInfo Requested process information
  *
  *  @return Returns X_OK if completed successfully, 
  *  - XDEVMAN_ERR_NOT_SUPPORTED if process is not supported by device
  *  - XDEVMAN_ERR_NOT_FOUND if supplied device handle does not exist
  *  - XDEVMAN_ERR_INVALID_PARAM if invalid parameter is supplied
  *  - XDEVMAN_ERR_TERMINATING if XDEVMAN component is being terminated
  *  - Other status value if another error occurred 
  *
  *  @see XDEVMAN_RunProcess
  *  @see XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO
  */
XSTATUS XDEVMAN_RunPhysicalDeviceProcess(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
										 XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo /* \XRPC IN */);

/*===========================================================================*/
/**  @brief Sets default values into the info structure for the requested process 
  *
  *  NOTE!All the fields in the givenpProcessInfo structure will be overriden by the function
  *
  *  @param[in] eProcessType Type of the requested process
  *  @param[in,out] pProcessInfo Information for the requested process
  *
  *  @return Returns X_OK if completed successfully, 
  *  - XDEVMAN_ERR_NOT_SUPPORTED if the process is not supported
  *  - Other status value if another error occurred 
  */
XSTATUS XDEVMAN_SetDefaultPhysicalProcessInfo(XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE eProcessType,
											  XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo  /* \XRPC IN OUT */);

/*===========================================================================*/
/**  @brief Gets the total partition size
  *
  *  @param[in] hLDevice The logical device handle whose size is to get.
  *  @param[out] totalSize The total partition size returned.
  *
  *  @return Returns X_OK if completed successfully,
  *  - Other status value if another error occurred
  */

XSTATUS XDEVMAN_GetDeviceSize( XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,XULONG *SizeInKB/* \XRPC IN OUT */);

/*===========================================================================*/
/**  @brief To retrieve extended error info in case of xtvfs failure 
  *
  *  @param[in] hLDevice Handle for a device
  *  @param[in] last_operation_error Last occured error
  *  @param[in,out] extended_error_code returns the actual error occured
  *  @return Returns X_OK if completed successfully, 
  *  - Other status value if another error occurred 
  */
XSTATUS XDEVMAN_GetDeviceExtendedErrorInfo ( 
													 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
													 XSTATUS last_operation_error,
													 XSTATUS *extended_error_code /* \XRPC IN OUT */);

/*===========================================================================*/
/**  @brief To retrieve property of a particular logical device 
  *
  *  @param[in] hLDevice, Handle for a device
  *  @param[in] prop, property to be fetched
  *  @param[in,out] value, value of the property being  queried
  *  @return Returns X_OK if completed successfully, 
  *  - Other status value if error occurred 
  *  @see  #XDEVMAN_LOGICAL_DEVICE_PROP
  */
XSTATUS XDEVMAN_GetLogicalDeviceProp(
                 _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, /* Logical device handle */
                 _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop, /* value of the property being  queried */
                 _in_out_ XDATA *value);

/*===========================================================================*/
/**  @brief Returns the logical device handle according to the search parameters
  *
  *  @param[in] prop, property used for finding the logical device
  *  @param[in] value, property value, used for finding the logical device
  *  @param[out] phLDevice Logical device handle appropriated to the search criteria
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see  #XDEVMAN_LOGICAL_DEVICE_PROP
  */
XSTATUS XDEVMAN_FindLogicalDeviceHandleEx(
                 _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop, 
                 _in_ XDATA *value,
                 _in_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice);
#endif /* __TEM_XDEV_37__*/
/* @} */

/** @page states Device Activation States 
    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>State Name</b></TD>
      <TD ALIGN = "left"> <b>Meaning</b></TD>
      <TD ALIGN = "left"> <b>Detailed Description</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> DISCONNECTED </TD>
      <TD ALIGN = "left"> Device is disconnected. </TD>
      <TD ALIGN = "left"> Intermediate state that is the first stage of connection or the next to last stage of the disconnection sequence. </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> CONNECTED </TD>
      <TD ALIGN = "left"> Device is connected </TD>
      <TD ALIGN = "left"> Intermediate state. If there was an error with the device format, then the device can stay in this state and nLastErrorStatus will contain the reason for the activation interruption. </TD>
    </TR> 
    <TR>
      <TD ALIGN = "left"> FOREIGN_FORMAT </TD>
      <TD ALIGN = "left"> Device is connected and mounted, but uses an unsupported format. </TD>
      <TD ALIGN = "left"> A device can reach this state if its format is not XTVFS-compatible. The user of the device can decide if the device should be formatted to XTVFS format or not. This is a final state that can be left only by disconnection or format. </TD>
    </TR> 
    <TR>
      <TD ALIGN = "left"> FORMATTED </TD>
      <TD ALIGN = "left"> Device is connected, mounted, and formatted. </TD>
      <TD ALIGN = "left"> Intermediate state. The device was formatted, but the activation sequence is not completed. </TD>
    </TR> 
    <TR>
      <TD ALIGN = "left"> ACTIVE </TD>
      <TD ALIGN = "left"> The activation sequence has completed successfully. </TD>
      <TD ALIGN = "left"> This state can be left by disconnection or format. Before using the device, the user must call #XDEVMAN_DeviceIsReadyForUser to find out if it can be used. </TD>
    </TR> 
</TABLE> 

See #E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED	
	
*/
