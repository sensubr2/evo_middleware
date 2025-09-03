/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                  :  osw_pnp.h
*  Author                      :  
*  Originated                 :  1/July/2009
*
******************************************************************************/
/*
CQ=>ULive00751789:PNP Refactoring and  eSATA interface support--v1.49
CQ=>ULive00770278:compilation error in SHIM when USB network feature is enabled for a project--v1.52
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78 
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive0100542 - Shim enhancement to set the preferred and number of storage devices to be notified to core v2.20
CQ=>ULive00889950-USB-WiFi interface support in SHIM 2.0 -v2.42
CQ=>ULive01134735 - NDS_MAX_DEV_LENGTH is undeclared if RW THROUGHPUT is enabled v2.44, 2.49
CQ=>ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52
CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68
CQ=>ULive01268110 - Crash observed on Record LED status update v2.74
CQ=> ULive01291867 - USB related changes to report the statistics to Panorama agent CI_233
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
Fixed STBS compilation issue - CQ used is ULive01300518 - CI_245
CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_287
CQ=>ULive01500585 - seg fault with device.cfg CI_309
CQ=>ULive01721808-interface for internal storage partition support CI_349, CI_353,CI_358
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=> ULive01756222 - Using this CQ for commenting out the #include of xstd_lnux.h
CQ=>ULive02394382: HID device class Handling in SHIM
*/
#ifndef _OSWPNP_H
#define _OSWPNP_H
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <sys/wait.h>
#include <poll.h>
#include <sched.h>
#include "type.h"
#include "hdidebug.h"
#include "osw_ether.h"
//#include "common.h" /* included here for all PNP interfaces (MSD, wifi, serial, etc.,) */
#include "hditype.h"
#include "nds/xstd.h"
#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT
#include "corediag_params_api.h"
#endif /*SHIM_CONFIG_PANORAMA_HDD_SUPPORT*/
#ifndef STBS
//#include "nds/xhotplug.h"
#ifdef SHIM_USB_TUNER_SUPPORT
//#include "nds/xusb.h"
#endif /* SHIM_USB_TUNER_SUPPORT */
//#include "xstd_lnux.h"
//#include "nds/xstore.h"
#endif

/*SHIM_USB_HOTPLUG_MSD_SUPPORT*/
#define MAX_USB_VENDOR_OR_PRODUCT_LENGTH 100
#define MAX_USB_VENDOR_PRODUCT_LENGTH 200
#define CONFIG_WORD_LENGTH 100
#define NUM_READ_OPERATIONS "NumReadOperations"
#define NUM_WRITE_OPERATIONS "NumWriteOperations" /*Number of iterations to be performed. To average the result*/
#define BLOCK_SIZE "BlockSize" 
#define NUM_ITERATIONS "NumIterations" 
#define MASK_DEVICE "MaskDevice"

/*SHIM_ESATA_SUPPORT*/
#define DEVICE_IS_REMOVABLE (0x00000100U)	/*	If removable device like eSATA, then DEVICE_IS_REMOVABLE would be set in the features */
#define MODEL_NUMBER_LENGTH 41				/* Length of the model number of esata device */
#define MANUFACTURER_ID_LENGTH 32
#define SERIAL_NUMBER_LENGTH 21				/* Length of the serial number of esata device */
#define FIRMWARE_REVISION_NUMBER_LENGTH 9	/* Length of the firmware revision number of esata device */

#ifdef SHIM_HDD_CONVERT_THRS_ERRCNT
/* SHIM HDD Error count calibration */
#define HDDErrorCountWorstMultiplier           8
#define HDDErrorCountWorstDivisor              10      /*MIN value 1 only . Dont make it zero */

#define HDDErrorCountNormalMultipler           100
#define HDDErrorCountNormalDivisor             1       /*MIN value 1 only . Dont make it zero */
#endif

typedef enum
{
  OSW_PNP_DEV_PLUGGED,
  OSW_PNP_DEV_UNPLUGGED
} OSW_PNP_DEV_EVENT;
 
typedef enum 
{
  OSW_BUS_TYPE_USB=0,
  OSW_BUS_TYPE_SATA,
  OSW_BUS_TYPE_RGMII
} OSW_BUS_TYPE;

typedef enum
{
  OSW_USB_BUS_SPEED_LOW=0,
  OSW_USB_BUS_SPEED_FULL,
  OSW_USB_BUS_SPEED_HIGH,
  OSW_USB_BUS_SPEED_SUPER
} OSW_USB_BUS_SPEED;

typedef enum
{
  OSW_SEQ_RD_THROUGHPUT=0,
  OSW_SEQ_WR_THROUGHPUT,
  OSW_SEQ_RDWR_THROUGHPUT
} OSW_PNP_MSD_TEST_TYPE;

/*SHIM_CONFIG_PREFERRED_STORAGE_DEVICE*/
typedef enum _storage_preference
{
    NO_PREFERRED_DEVICE, /*no preference set for notification*/
    USB_MSD_PREF,           /*USB Storage is preferred  for notification if present*/
    ESATA_PREF              /*Esata is preferred for notification if present*/        
}STORAGE_DEVICE_PREFERENCE;

typedef enum
{
    OSW_RESULT_OK=0,			         /* All tries successful */
    OSW_WARN_RD_FAILED,  	/* Read failure at least once but successful at least once */
    OSW_WARN_WR_FAILED,	/* Write failure at least once but successful at least once */
    OSW_WARN_RDWR_FAILED,         /* Read and Write failure at least once */
    OSW_RD_FAILED,	                   /* Read failed on all attempts */
    OSW_WR_FAILED,	                    /* Write failed on all attempts */
    OSW_NO_DEVICE		                    /* When no device is available */
} OSW_PNP_MSD_RESULT_CODE;

/* USB device types */
typedef enum
{
  OSW_USB_DEV_TYPE_INVALID = 0x00,  /* USB device type : invalid */
  OSW_USB_DEV_TYPE_MSD = 0x1,          /* USB device type : Mass Storage Device */ 
  OSW_USB_DEV_TYPE_WIFI = 0x2,          /* USB device type : Wifi Device */
  OSW_USB_DEV_TYPE_MODEM = 0x3,     /* USB device type : Modem Device */
  OSW_USB_DEV_TYPE_NETWORK = 0x4,   /* USB device type : Network/Ethernet device */
  OSW_USB_DEV_TYPE_TUNER = 0x5,         /* USB device type : Tuner device */ 
  OSW_USB_DEV_TYPE_SOUND = 0x6,       /*USB device type : PCM device */       
  OSW_USB_DEV_TYPE_HID = 0x7,         /*USB device type : HID device */
  OSW_USB_DEV_TYPE_BLUETOOTH = 0x8,          /*USB device type : Bluetooth device */
  OSW_USB_DEV_TYPE_CAM =0x9,
}OSW_USB_DEV_TYPE;

typedef enum
{
    OSW_USB_INVALID_FE=0x00, /* this invalid frontend  */
    OSW_USB_SATELLITE_FE =0x01, /* Satellite Frontend */
    OSW_USB_CABLE_FE=0x02, /* Cable Frontend */
    OSW_USB_TERRESTRIAL_FE=0x04 /* Terrestrial Frontend */
}OSW_USB_FRONTEND_TYPE;


typedef struct
{
  ULONG    sectorCount_high;
  ULONG    sectorCount_low;
  ULONG    sectorSize;
  ULONG    powerState;
} OSW_STORAGE_DEV_INFO;

#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
/* Mode switch data for USB MODEM */	
typedef struct
{
    USHORT target_vendor_id;       /* Vendor ID of the device after modeswitch */   
    USHORT target_product_id;      /* Product ID of the manufacturer  after modeswitch */ 
    USHORT active_interface;	   /* Active interface for communication */
    UBYTE  message_content[64];	   /* string to be passed for modeswitch */
    UBYTE  serial_device[64];	   /* string to be passed for modeswitch */
} USB_MODEM_CONFIG_DATA; 
#endif

/* This structure is used to store information about the device configuration, that will be used to identify USB devices such as modem, wifi, etc.,.
These details should be given in the usb.cfg*/                                                                                   
typedef struct
{
    USHORT usb_devtype;     /* Specifies OSW_USB_DEV_TYPE_* */
    USHORT vendor_id;          /* Vendor ID of the USB */   
    USHORT product_id;         /* Product ID of the manufacturer */ 
    USHORT device_class;      /* class code of the USB */   
    USHORT sub_class;          /* subclass code of the USB */   
    USHORT protocol;            /* protocol code of the USB */       
    USHORT configIndex;    /* device index mentioned in cfg file */	
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG	
    USB_MODEM_CONFIG_DATA modem_config_data;   /* Modem  modeswitch and other config data for USB MODEM */	
#endif	
} OSW_USB_DEVICE_CONFIG_INFO;


typedef struct tagUSBTunerDevInfo
{
     OSW_USB_FRONTEND_TYPE usb_fe_type;
    UBYTE  usb_fe_dev_no; 
    ULONG min_freq;
    ULONG max_freq;
}OSW_TUNER_DEV_INFO;

typedef struct 
{
  ULONG vendor_id;
  ULONG product_id;
  ULONG device_class;
  ULONG sub_class;
  ULONG protocol;
  USHORT configIndex; /* device index mentioned in cfg file */	
  UBYTE *vendor_name;
  ULONG vendor_name_length;
  UBYTE *serial_number;
  ULONG serial_number_length;
  char *device_name;
  ULONG device_name_length;
  BOOLEAN bIsSupported;  
  OSW_USB_BUS_SPEED busSpeed; /* is this common member for all device type??? */
  OSW_USB_DEV_TYPE usb_devtype; /* to identify the device type [MSD/network/WiFi/modem/tuner] */
 
  union
  {
    OSW_STORAGE_DEV_INFO storage;
   OSW_TUNER_DEV_INFO tuner_info;
  }dev;   /* Type of the device can be identified using device_class and sub_class */
} OSW_USB_DEV_INFO;

 typedef struct 
{
  UBYTE model_number[MODEL_NUMBER_LENGTH];   /*	will be null terminated string  */
  UBYTE firmware_revision_number[FIRMWARE_REVISION_NUMBER_LENGTH]; /*will be null terminated string.*/
  UBYTE serial_number[SERIAL_NUMBER_LENGTH]; /*	will be null terminated string */
  UBYTE *device_name; /* run time device name */
  ULONG device_name_length;	/* length of the device name */
  ULONG features; 	/*	If removable device like eSATA, then DEVICE_IS_REMOVABLE would be set */

  UBYTE manufacturer[MANUFACTURER_ID_LENGTH]; /* to identify the manufacturer*/

  union
  {
    OSW_STORAGE_DEV_INFO storage;	/* Structure to store the storage information of esata device */
  }dev;   
} OSW_SATA_DEV_INFO;
 
 typedef enum
{
    OSW_DEV_TYPE_WIFI=2
}OSW_DEV_TYPE;
 
 typedef struct _generic_dev_info
 {
    char *device_name;
    ULONG device_name_length;
    OSW_BUS_TYPE bus_type;
    OSW_DEV_TYPE  devtype; /* to identify the device type [MSD/network/WiFi/modem] */
 } OSW_GENERIC_DEV_INFO;
 
 typedef struct _rgmii_dev_info
 {
    char *device_name;
    ULONG device_name_length;
   
    OSW_DEV_TYPE  devtype; /* to identify the device type [MSD/network/WiFi/modem] */
 } OSW_RGMII_DEV_INFO;

typedef struct 
{
  OSW_BUS_TYPE bus_type;
  union
  {
    OSW_USB_DEV_INFO usb;
    OSW_SATA_DEV_INFO sata_info; /*structure to store esata device info*/
    OSW_RGMII_DEV_INFO rgmii_info;  
  }bus;
} OSW_PNP_DEV_INFO;

/* This structure is used for storing the device information of the plugged in device. */
typedef struct{
    UBYTE device_no;        /* Device number of the device plugged in. This number is passed to core during notification*/
    bool bIsEventPosted;    /* Denotes whether the device notification has been posted to core. */
    bool bIsValidDevice;    /*Denoted whether device is valid to be notified, depends on shim config of total devices that can be notified*/
    bool bIsDeviceMasked;   /* Denotes whether the device is masked. Mask Settings can be specified in usb_msd.cfg */
    time_t hotplug_ts;      /* Time at which device is plugged in */
    OSW_PNP_DEV_INFO *pnpDevInfo;/* Contains all the device information posted to core */
}SHIM_DEV_INFO;

/* This structure is used to store information about the device that should be masked.
These details should be given in the usb_msd.cfg*/
typedef struct
{
	ULONG vendorId;			/* Vendor Id of the device that should be masked(In Hex) */
	ULONG productId;		/* Product Id of the device that should be masked(In Hex) */
	UBYTE *serialNumber;	/* Serial Number of the device that should be masked */
}MASK_DEVICE_DETAILS;

typedef struct 
{
   UBYTE             request_id;		    /* Unique request ID generated by core*/
   UBYTE             device_no;                      /* Unique device no. to identify the pnp device */
   OSW_PNP_MSD_TEST_TYPE    test_type;	     /* Type of test */
   OSW_PNP_MSD_RESULT_CODE  result_code;    /* Error involved during testing, if any */
   ULONG                    read_throughput;	 /* Read throughput in Kbps */
   ULONG                    write_throughput;	 /* Write throughput in Kbps */
} OSW_PNP_MSD_TEST_RESULT;


#define DEVICE_CFG_FILE_NAME                                "/NDS/config/device.cfg"
#define DEVICE_CFG_MAX_TOKEN_STR_LEN                        32
#define DEVICE_CFG_FILE_LINE_LEN                            (255)  /* for each line length of device.cfg file */
#define DEVICE_CFG_INVALID_TOKEN                                    (0xFF) /* bus Types: USB and SATA */

#define DEVICE_CFG_TYPE_INTERNAL_WIFI           (OSW_USB_DEV_TYPE_SOUND + 1)
#define DEVICE_CFG_TYPE_INTERNAL_SERIAL         (DEVICE_CFG_TYPE_INTERNAL_WIFI +1)


typedef enum
{
    TOKEN_DEVICE_CONFIG,        /* token to identify the device configuration */
    TOKEN_DEVICE_TYPE,         /* token to identify the type of the device */       
    TOKEN_BUS_TYPE                  /* token to identify the bus type of the device */
}DEVICE_CFG_TOKEN_TYPE;

typedef enum
{
    TOKEN_SERIAL_CONFIG,
    TOKEN_PARITY_TYPE,
    TOKEN_DATABIT_TYPE,
    TOKEN_STOPBIT_TYPE,
    TOKEN_BAUDRATE_TYPE,
    TOKEN_FLOWCONTROL_TYPE
}SERIAL_CFG_TOKEN_TYPE;


typedef enum
{
    NUMBER_OF_DEVICE_INFO       /* token to identify the number of devices */
       , DEVICE_INFO                    /* token to identify the information about the device */              
    , NUMBER_OF_SERIAL_INFO
       , SERIAL_INFO
}DEVICE_CFG_SECONDARY_TOKEN;

typedef struct
{
	char tokenName[DEVICE_CFG_MAX_TOKEN_STR_LEN];		/* token name of the device configuration */
	USHORT  tokenId;									/* Identifiaction of the token */
	USHORT  reserved;									/* for future use */
}DEVICE_CFG_TOKEN_MAPPING;

typedef struct
{
    USHORT busType;    	/* bus type of the device */       
    USHORT devtype;          /* type of the device */
    USHORT vendor_id;       /* Vendor ID of the device */   
    USHORT product_id;      /* Product ID of the manufacturer */ 
    USHORT device_class;   /* class code of the USB */   
    USHORT sub_class;        /* subclass code of the USB */   
    USHORT protocol;          /* protocol code of the USB */ 
    USHORT configIndex;    /* device index mentioned in cfg file */	
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG	
    USB_MODEM_CONFIG_DATA modem_config_data;   /* Modem  modeswitch and other config data for USB MODEM */	
#endif	
/*
    union {   
    	OSW_USB_DEVICE_CONFIG_INFO usbConfig;
   }u;
*/
} DEVICE_CFG_INFO;

typedef struct
{
    char                deviceName[DEVICE_CFG_MAX_TOKEN_STR_LEN];  /* name of the device */
    DEVICE_CFG_INFO device;
    
} SHIM_DEVICE_CFG_INFO;

typedef struct
{
    SHIM_DEVICE_CFG_INFO    *pstDeviceConfig;       /* device information  */  
    USHORT              deviceReadIndex;        /* read index of the device, it shall be < NumOfDevices */  
    USHORT              NumOfDevices;               /* number of devices to read */  
   
} SHIM_DEVICE_CFG;

typedef struct  /* ToDo - serial configuration */
{
    UBYTE   stopBits;
    UBYTE   parities;
    UBYTE   dataBits;
    UBYTE   flowControls;
    USHORT  baudRates;
    UBYTE   readableLines;
    UBYTE   writeableLines;    
} SHIM_SERIAL_CFG_INFO;

typedef struct  /* ToDo - serial configuration */   
{
    char                    deviceName[DEVICE_CFG_MAX_TOKEN_STR_LEN];
    SHIM_SERIAL_CFG_INFO    serialConfig;
} SHIM_SERIAL_DEVICE_CFG;

typedef struct
{
    SHIM_SERIAL_DEVICE_CFG    *pstSerialConfig;       /* serial information */
    USHORT 				deviceReadIndex;		/* read index of the device, it shall be < NumOfDevices */  
    USHORT 				NumOfDevices;	    		/* number of devices to read */  
}SHIM_SERIAL_CFG;

/* This the call back function prototype which is used for parsing primary token to retrieve configuration */
typedef void(*pfn_ParseDeviceConfigToken)(char *leftString, char *rightString);

typedef struct
{
    char tokenName[DEVICE_CFG_MAX_TOKEN_STR_LEN];       /* token name from configuration file */
    pfn_ParseDeviceConfigToken  parseFunc;                  /* to parse the correspanding configuration function */
} DEVICE_CFG_PRIMARY_TOKEN;

typedef struct SHIMDeviceName_cdi
{
    char      *name;                        /*Alias of DeviceName struct defined in common.h usually NDS_MAX_DEV_LENGTH*/
    uint32_t  length;
} SHIMDeviceName;
#define OSW_STORAGE_TYPE_FLASH                          (0x04U)	/* the internal flash devices */
#define OSW_STORAGE_TYPE_NVRAM                          (0x05U)	/* the internal NVRAM devices */
#define OSW_STORAGE_TYPE_RAM                            (0x06U)	/* the RAM devices */
#define OSW_STORAGE_TYPE_MASS_STORAGE                   (0x10U)	/* the Mass Storage devices represents internal/external hard disks and USB flash drives */
#define OSW_STORAGE_DEVICE_FEATURE_POWER_IDLE           (0x00000002U) 
#define OSW_STORAGE_DEVICE_FEATURE_POWER_STANDBY        (0x00000004U)
#define OSW_STORAGE_DEVICE_FEATURE_POWER_SLEEP          (0x00000008U)
#define OSW_STORAGE_DEVICE_FEATURE_REMOVABLE            (0x00000100U) /* the storage device is removable device */
#define OSW_STORAGE_DEVICE_FEATURE_NOT_PARTITIONABLE    (0x00000200U) /* the storage device does not support multiple partitions. there is a single partition on the device, which may not be resized */
#define OSW_STORAGE_DEVICE_FEATURE_ATA_PASSTHROUGH      (0x00000400U) 
#define OSW_STORAGE_DEVICE_FEATURE_SCSI_PASSTHROUGH     (0x00000800U)
#define OSW_STORAGE_POWER_NORMAL                        (0x00000001U) 	/* the storage device is in normal state */
#define OSW_STORAGE_POWER_IDLE                          (0x00000002U)	/* the storage device is in the idle state */
#define OSW_STORAGE_POWER_STANDBY                       (0x00000004U)	/* the storage device is in the standby  state */
#define OSW_STORAGE_POWER_SLEEP                         (0x00000008U)	/* the storage device is in the sleep state */
#define OSW_STORAGE_PARTITION_FS_UNUSED         	    (0x00U)	/* the partition is unused */
#define OSW_STORAGE_PARTITION_FS_XTV            	    (0x01U) /* The filesystem on this partition is xtv */
#define OSW_STORAGE_PARTITION_FS_UNSUPPORTED            (0x5AU)	/* the file system on this partition is not supported */
#define OSW_STORAGE_PARTITION_FS_EXT_GENERIC            (0x83U) /* The filesystem on this partition is ext2 or ext3 */
#define OSW_STORAGE_PARTITION_FS_BLANK                  (0xFFU) /* this partition is not formatted in any file system */
#define OSW_STORAGE_PARTITION_FEATURE_READ_ONLY         (0x00000001U) /* The partition is strictly read-only and cannot be modified */
#define OSW_STORAGE_PARTITION_FEATURE_CHECKABLE         (0x00000002U) /* The partition is capable of being checked for consistency */
#define OSW_STORAGE_PARTITION_FEATURE_EXT3              (0x00000004U) /* EXT3 partition is available */
#define OSW_STORAGE_PARTITION_FEATURE_EXT4              (0x00000010U) /*EXT4 partition is available*/
#define OSW_STORAGE_PARTITION_FEATURE_ALT_SUPERBLOCK    (0x00000008U) /* The partition is of type OSW_STORAGE_PARTITION_FS_EXT_GENERIC and has alternate superblock */
#define OSW_STORAGE_PARTITION_FEATURE_FS_XTV            (0x00000200U)	/* supports XTVFS */
#define OSW_STORAGE_PARTITION_FEATURE_EXT_GENERIC       (0x00010000U) /* supports both ext2 & ext3 file systems, implemented as a generic EXT partition type */
#define OSW_STORAGE_PARTITION_SESSION_DISCARD           (0U)	/* Discard all partition changes in the partition editing session */
#define OSW_STORAGE_PARTITION_SESSION_COMMIT            (1U) /* Commit all partition changes in the partition editing session */
#define OSW_STORAGE_MOUNT_READ_ONLY                     (0x00000001U)	/* request the partition to be mounter by read-only, regardless of whether the partition itself has read-write capability or read-only */
#define OSW_STORAGE_MOUNT_READ_WRITE                    (0x00000002U)	/* request the partition to be mounter by read-write. A read-write capable partition shall be mounted in read-write mode. A read-only partition shall be mounted in read-only mode */
#define OSW_STORAGE_MOUNT_MS_NODEV          	        (0x00000004U)	/* Do not allow access to devices (special files) on this filesystem. */
#define OSW_STORAGE_MOUNT_MS_NOEXEC     	            (0x00000008U)	/* Do not allow programs to be executed from this filesystem. */
#define OSW_STORAGE_MOUNT_MS_NOATIME 	                (0x00000400U)	/* Do not update access times for (all types of) files on this filesystem. */
#define OSW_STORAGE_MOUNT_MS_NODIRATIME                 (0x00000800U)	/* Do not update access times for directories on this filesystem. */
#define OSW_STORAGE_PARTITION_FORMAT_EXT_FS_EXT2 		(0x00000000) /* format the partition without support for journaling, this corresponds to creating an EXT2 partition */
#define OSW_STORAGE_PARTITION_FORMAT_EXT_FS_EXT3 		(0x00000001) /* format the partition to support journaling, this corresponds to creating an EXT3 partition */
#define OSW_STORAGE_PARTITION_FORMAT_EXT_FS_EXT4        (0x00000002)

#define OSW_STORAGE_UNMOUNT_FORCE                       (0x00000001U)		/* The partition is to be forcely unmounted */
#define OSW_STORAGE_CHECK_VERBOSE                       (0x00000001U) /* indicates that the function shall report in verbose mode*/
#define OSW_STORAGE_CHECK_AUTO_REPAIR                   (0x00000002U) /* indicates that in the event of errors being found, the function shall attempt to fix them automatically */
#define OSW_STORAGE_CHECK_FORCE_CHECK                   (0x00000004U) /* indicates that in the event of errors being found, the function shall perform all possible consistency checks */
#define OSW_STORAGE_CHECK_REPAIR_USE_ALT_SUPERBLOCK     (0x00000008U) /* indicates that the check operation should use the alternate superblock. this flag shall only be used if the partition data reports. */
#define MOUNT_POINT_PATH_MAX			(256)		/* file name length required for the mount point */
#define OSW_STORAGE_PARTITION_FORMAT_EXT_FMT_UPGRADE        (0x00000000U)   /* used in conjunction with EXT_FS_EXT3 to upgrade from EXT_FS_EXT2*/
#define OSW_STORAGE_PARTITION_FORMAT_EXT_FMT_DESTRUCTIVE    (0x00000001U)   /* Used to format partition by deleting the existing data*/
#define OSW_STORAGE_MOUNT_EXT_NONE                          (0x00000000U)   /* mount the partition without any level of journaling enabled. This corresponds to EXT2 partition*/
#define OSW_STORAGE_MOUNT_EXT_WRITEBACK                     (0x00000001U)   /* This corresponds to enabling of writeback mode for mounting an EXT3 partition*/
#define OSW_STORAGE_MOUNT_EXT_ORDERED                       (0x00000002U)   /* This corresponds to enabling of ordered mode for mounting an EXT3 partition*/
#define OSW_STORAGE_MOUNT_EXT_JOURNALED                     (0x00000003U)   /*This corresponds to enabling of full journaled mode for mounting an EXT3 partition*/
#define OSW_STORAGE_MOUNT_EXT_BARRIER                       (0x00000004U)
#define OSW_STORAGE_PARTITION_FEATURE_EXT3                  (0x00000004U) /* to identify underlying file system is EXT3; it shall not be used for OSW_StoreCreatePartition()*/
typedef char StorageDeviceName[32];				

typedef struct SHIMStorageDeviceGeometry
{
    uint32_t heads; /* number of heads */
    uint32_t sectors; /* number of sectors per track */
    uint32_t cylinders; /* number of cyclinders */
} OSW_STORAGE_DEVICE_GEOMETRY;

typedef struct SHIMStoreDeviceInfo_cdi
{
    xint64_t    sectorCount;		/* the number of sectors on this device available to the system */
    SHIMDeviceName  device;	/* the full path and device name that represent storage device */
    uint32_t    sectorSize;		/* number of bytes per sector, typically this is 512 bytes */
    uint32_t    deviceType;		/* one of the OSW_STORAGE_TYPE_* constants */
    uint32_t    features;		/* zero or more of the OSW_STORAGE_DEVICE_FEATURE_* constants */
    uint32_t    powerState;		/* one of the OSW_STORAGE_POWER_* constants, indicating the current power level of the storage device */
} OSW_STORAGE_DEVICE_INFO;
typedef struct SHIMStoragePartitionInfo
{
    xint64_t    startSector;				/* the start sector */
    xint64_t    numSectors;    			/* the size of the partition in sectors */
	SHIMDeviceName    deviceName; 	/* the full path and name of the device node that represent the partition on the storage device. If the partition does not have a specific device node assisted, this entry shall contain a null string. */
    uint32_t    features;				/* zero or more of the OSW_STORAGE_PARTITION_FEATURE_* constants */
    uint8_t     type;					/* one of the OSW_STORAGE_PARTITION_FS_* constants */
} OSW_STORAGE_PARTITION_INFO;	
typedef struct SHIMXStorageFSEXTFormat
{
    uint32_t  blockSize; /* the block size to be used when formatting the file system */
    uint32_t  fmtFlags;  /* OSW_STORAGE_PARTITION_FORMAT_EXT_FMT_* constants */
    uint32_t  fsFlags; /* OSW_STORAGE_PARTITION_FORMAT_EXT_FS_ * constants */
} OSW_STORAGE_PARTITION_FSEXT_FORMAT;
typedef struct SHIMStorageFSEXTMount
{
    uint32_t  flags;  /*if OSW_STORAGE_PARTITION_FEATURE_EXT3 flag is supported then the flag value can be one of the OSW_STORAGE_MOUNT_EXT   */       
} OSW_STORAGE_PARTITION_FSEXTMount;
#define OSW_STORE_FS_NFS_PATH_LEN (256)             /*this MACRO defines the maximum size of the NFS server mount point path string*/
typedef struct _shim_store_FSNFS_mount
{
    uint32_t    serverIPAddress;                    /*NFS Server Ip address*/
    uint32_t    serverPort;                         /*NFS Server port number */
    char        serverMountPoint[OSW_STORE_FS_NFS_PATH_LEN];    /*NFS Server Mount Point*/
}OSW_STORAGE_PARTITION_FS_NFS_MOUNT;
typedef char ShimStoragePartitionMountPoint[MOUNT_POINT_PATH_MAX];    /*The path of the MountPoint directory*/
typedef uint32_t ShimStoragePartitionSessionId;                         /*Identifies the partition session*/

typedef enum
{
    OSW_PARTITION_DEV_TYPE_NVRAM,
    OSW_PARTITION_DEV_TYPE_MSD,
    OSW_PARTITION_DEV_TYPE_ALL
}OSW_STORAGE_PARTITION_DEV_TYPE;

typedef struct _shim_store_DEV_info
{
	char name[64];
}OSW_STORAGE_PARTITION_DEV_INFO;


/* 
API Name: 
	OSW_StoreGetDevInfo
Description:
	Returns the number of devices and device name
Parameters:	
	OSW_STORAGE_PARTITION_DEV_TYPE dev_type - explains the device type MSD,NVRAM,TYPE_ALL
	OSW_STORAGE_PARTITION_DEV_INFO * dev      - deviceInfo structure which has the name of the device
	uint32_t *count							  - has the count of the number of devices		
Return:
	On success – It returns OSW_OK  
	On Failure – OSW_NOT_OK – if the request is failed						
*/


OSW_STATUS OSW_StoreGetDevInfo(OSW_STORAGE_PARTITION_DEV_TYPE dev_type, uint8_t *count,OSW_STORAGE_PARTITION_DEV_INFO * dev);





/* 
API Name: 
	OSW_StorePartitionInit
Description:
	Create a semaphore
Parameters:	
	void
Return:
	On success – It returns OSW_OK  
	On Failure – OSW_NOT_OK – if the request is failed						
*/

OSW_STATUS OSW_StorePartitionInit(void);
/* 
API Name: 
	SHIMStoreGetNumberOfDevices
Description:
	Get the number of local physical stroage devices attached to the system.
Parameters:	
	numDrives 	- [out] the number of local physical stroage devices accessible to the STB
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed						
*/
OSW_STATUS SHIMStoreGetNumberOfDevices(uint32_t * const numDrives);

/* 
API Name: 
	SHIMStoreGetDeviceInfoByIndex
Description:
	return the details associated with a particular physical storage device, specified by a device index
Parameters:	
	index		- [in] the index value of the storage device whose details are to be returned
	deviceInfo 	- [out] pointer to a structure containing information about the specified device
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed						
*/
OSW_STATUS SHIMStoreGetDeviceInfoByIndex(const uint32_t index,
                                      OSW_STORAGE_DEVICE_INFO * const deviceInfo);

/* 
API Name: 
	OSW_StoreGetDeviceInfoByName
Description:
	return the details associated with a particular physical storage device, specified by a device index
Parameters:	
	deviceName	- [in] the name of the storage device whose details are to be returned
	deviceInfo 	- [out] pointer to a structure containing information about the specified device
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed						
*/
OSW_STATUS OSW_StoreGetDeviceInfoByName(const SHIMDeviceName deviceName,
                                      OSW_STORAGE_DEVICE_INFO * const deviceInfo);
/* 
API Name: 
	OSW_StoreGetNumberOfPartitions
Description:
	Get the number of partitions for a given storage device.
Parameters:	
	deviceName 	- [in] the name of the storage device or logical volume whose number of partitions is to be returned
	numPartitions - [out] the number of the partitions on the specified device or logical volume.
						if the device is storage device that does not have a partition table then return 1.
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed						
*/
OSW_STATUS OSW_StoreGetNumberOfPartitions(SHIMDeviceName deviceName, uint32_t * const numPartitions);

/* 
API Name: 
	OSW_StoreGetPartitionInfo
Description:
	Retrieve the partition information for a given partition on a given storage device.
Parameters:	
	deviceName 	- [in] the name of the storage device or logical volume whose partition information is to be returned
	partitionNumber - [in] the number of the partition to get information for.
						the number shall be from 0 to the number returned by the (OSW_STORAGE_GetNumberOfPartitions()-1).
	partitionInfo - [out] pointer to the structure containing the partition information for the specified partition.	
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed	
*/
OSW_STATUS OSW_StoreGetPartitionInfo(SHIMDeviceName deviceName,
                                  const uint32_t partitionNumber,
                                  OSW_STORAGE_PARTITION_INFO * const partitionInfo);

/* 
API Name: 
	OSW_StoreStartPartitionSession
Description:
	Start a partition editing session on a particular device or logical volume 
Parameters:	
	deviceName 	- [in] the name of the physical storage device or logical volume on which to start the partition editing session
	sessionId 	- [Out] an unique handle to the editing session, used for further function calls.  	
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
*/								  
OSW_STATUS OSW_StoreStartPartitionSession(SHIMDeviceName deviceName, ShimStoragePartitionSessionId * const sessionId);

/* 
API Name: 
	OSW_StoreCreatePartition
Description:
	Create a new partition in a currently free area of the storage device.
Parameters:	
	sessionId - [in] idetifies the partition editing session.
	partition 	- [in/out] pointer to the structure containing the data for the partition to be created.
				startSector,numSectors,features,type - [in] on call, client shall spcify these fields for this partition.
				deviceName - [out]  on return, the device field shall contain the name of the partition that has been created.
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed

	
*/	
OSW_STATUS OSW_StoreCreatePartition(const ShimStoragePartitionSessionId sessionId,
									OSW_STORAGE_PARTITION_INFO * const partition);

/* 
API Name: 
	OSW_StoreFinishPartitionSession
Description:
	Finish the partition editing session, either discarding or committing the changes.
Parameters:	
	sessionId - [in] the handle idetifying the partition editing session to be closed.
	commit 	- [in] if OSW_STORAGE_PARTITION_SESSION_DISCARD, discard all changes to the partition table of the specified device.
				if OSW_STORAGE_PARTITION_SESSION_COMMIT, commit all changes to the partition table of the specified device.
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
	
*/									
OSW_STATUS OSW_StoreFinishPartitionSession(const ShimStoragePartitionSessionId sessionId,const int commit);

/* 
API Name: 
	OSW_StoreDeletePartition
Description:
	Deletes the specified  partition 
Parameters:	
	sessionId - [in] idetifies the partition editing session.
	partition 	- [in] pointer to the structure containing the data for the partition to be deleted.
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed

	
*/	
OSW_STATUS OSW_StoreDeletePartition(const ShimStoragePartitionSessionId sessionId,
									const OSW_STORAGE_PARTITION_INFO * const partition);
									
/* 
API Name: 
	OSW_StoreMountPartition
Description:
	Mount the specified partition at the specified mount point 
Parameters:	
	mountPoint 		- [in] full path of the directory is to be the mount point
	partitionInfo 	- [in] the partition to be mounted
	mountFlags		- [in] one or more of the OSW_STORAGE_MOUNT_* flags
	mountData		- [in] pointer to the structure containing data describing how the file system shall be mounted.
	
Limitations for ext2 & ext3:
	file name length - 255
	file size - 2TB	

Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
	
*/
OSW_STATUS OSW_StoreMountPartition(const ShimStoragePartitionMountPoint mountPoint,
                               const OSW_STORAGE_PARTITION_INFO * const partitionInfo,
                               const uint32_t mountFlags,
                               const void * const mountData);

/* 
API Name: 
	OSW_StoreUnmountPartition
Description:
	Unmount the specified partition from the file sytem
Parameters:	
	mountPoint 		- [in] full path of the directory is to be unmounted
	unmountFlags	- [in] zero or one of the OSW_STORAGE_UNMOUNT_* flags	

Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
	
*/							   
OSW_STATUS OSW_StoreUnmountPartition(const ShimStoragePartitionMountPoint mountPoint,const uint32_t unmountFlags);

/* 
API Name: 
	OSW_StoreFormatPartition
Description:
	Format the specified partition with the required file sytem
Parameters:	
	partition - [in] the data to the partition to be formatted
	fsData	- [in] pointer to a structure containing filesystem specific data
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
	
*/
OSW_STATUS OSW_StoreFormatPartition(const OSW_STORAGE_PARTITION_INFO * const partition,const void * const fsData);

/* 
API Name: 
	OSW_StoreCheckPartition
Description:
	Check that the filesystem on the partition is undamaged and consistent.
Parameters:	
	partition - [in] pointer to a structure containing data for the partition to be checked.
	checkFlags	- [in] zero or more of the OSW_STORAGE_CHECK_* constants
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
	
*/
OSW_STATUS OSW_StoreCheckPartition(const OSW_STORAGE_PARTITION_INFO * const partition,const uint32_t checkFlags);


/* 
API Name: 
	OSW_StoreGetDeviceGeometry
Description:
	Get the geometry details for a given storage device.
Parameters:	
	deviceName 	- [in] the name of the storage device 
	geometry - [out] pointer to the structure containing the details of device geometry
Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
*/
OSW_STATUS OSW_StoreGetDeviceGeometry(SHIMDeviceName deviceName, OSW_STORAGE_DEVICE_GEOMETRY * const geometry);


void OSW_msdTest_main(void *data);
OSW_STATUS SHIMgetUSBDevName(int device_no, char *name, int name_length);
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)||defined(SHIM_CONFIG_WIFI_SUPPORT)
extern OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info);
#endif
extern OSW_STATUS OSWTestPnPMassStorageDevice (UBYTE device_no, OSW_PNP_MSD_TEST_TYPE test_type, UBYTE *request_id);
extern OSW_STATUS CORENotifyMSDTestResultInfo (const OSW_PNP_MSD_TEST_RESULT *test_result_info);
OSW_USB_DEV_TYPE OSW_GetDevTypeByVendId ( int  vendorid, int productid  );

#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT
uint32_t SHIMGetSmartInfo(char *dev_name,COREDIAG_API_PARAM param);
HDI_STATUS SHIMGetHddPowerState(uint32_t *pow_State,int instance,char *dev_name);
#endif

#ifdef SHIM_CONFIG_WIFI_DEFER_RESET
extern void CoreSetWifiDeviceUnexpectedUnplugFlag(BOOLEAN value);
#endif

#endif

