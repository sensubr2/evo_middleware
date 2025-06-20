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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Device information module                           *
*  File Name           :  pluggabledevice.h                                   *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with Core and XTV device      *
*                         information                                         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _PLUGGABLEDEVICE_H_
#define _PLUGGABLEDEVICE_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define ILLEGAL_DEVICE_HANDLE               (0xffff)

#define IGNORE_VENDOR_ID                     (0x0000)
#define IGNORE_PRODUCT_ID                    (0x0000)

#define ILLEGAL_REQUESTED_ID                (0xffff)

#define ENG_MAX_LENGTH_USB_SERIAL_NUMBER    (256)

#define ENG_MAX_LENGTH_DEVICE_NAME          (64)

#define ENG_MAX_LENGTH_USB_VENDOR_NAME      (256)

#define ENG_MAX_USB_STR_LENGTH              (128)

#define ENG_MAX_LENGTH_ESATA_MODEL_NUMBER       (41)

#define ENG_MAX_LENGTH_ESATA_MANUFACTURER_NUMBER        (32)

#define ENG_MAX_LENGTH_ESATA_SERIAL_NUMBER      (21)

#define ENG_MAX_LENGTH_ESATA_DEVICE_NAME        (64)

#define ENG_MAX_LENGTH_ESATA_STR                    (128)

#define ENG_MAX_LENGTH_ESATA_FIRMWARE_REVISION_NUMBER (9)

#define DEVICE_STATUS_UNKNOWN              -1

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
#define EPGE_MAX_NUMBER_OF_PNPDEVICES  (MAX_NUMBER_OF_PNPDEVICES + 1)
#else
#define EPGE_MAX_NUMBER_OF_PNPDEVICES  (MAX_NUMBER_OF_PNPDEVICES)
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */

/* Enumerations for storage device validation status */
typedef enum
    _STORAGE_DEVICE_VALIDATION_STATUS
    {
        WHITE_LIST_PASS             = 1,
        GREEN_LIST_PASS             = 2,
        VALIDATION_FAIL             = 3,
        WHITE_LIST_UPDATE_REQUIRED  = 4
    } STORAGE_DEVICE_VALIDATION_STATUS;

/* Enumerations for USB bus speed */
typedef enum
    _ENG_USB_BUS_SPEED
    {
        ENG_USB_BUS_SPEED_LOW   =0,
        ENG_USB_BUS_SPEED_FULL,
        ENG_USB_BUS_SPEED_HIGH,
        ENG_USB_BUS_SPEED_SUPER
    } ENG_USB_BUS_SPEED;

/* Enumerations for different types of BUS */
typedef enum
    _ENG_BUS_TYPE
    {
        ENG_BUS_TYPE_UNKNOWN = 0x00,
        ENG_BUS_TYPE_USB        = 0x01, /* using mask values */
        ENG_BUS_TYPE_SATA       = 0x02,
        ENG_BUS_TYPE_ESATA      = 0x04,
        ENG_BUS_TYPE_RGMII      = 0x08,
        ENG_BUS_TYPE_ANY        = 0x7F
    }ENG_BUS_TYPE;


/* Enumerations for different types of DEVICE */
typedef enum
    _ENG_DEVICE_TYPE
    {
        ENG_DEVICE_TYPE_CDC,
        ENG_DEVICE_TYPE_MASS,
        ENG_DEVICE_TYPE_WIFI,
        ENG_DEVICE_TYPE_HID,
        ENG_DEVICE_TYPE_AUDIO,
        ENG_DEVICE_TYPE_TUNER,
        ENG_DEVICE_TYPE_BLUETOOTH,
        ENG_DEVICE_TYPE_CAM,
        ENG_DEVICE_TYPE_ANY = 0xFFFF
    }ENG_DEVICE_TYPE;

/* Enumerations for storage device status */
typedef enum
    _STORAGE_DEVICE_STATUS
    {
        STORAGE_DEVICE_EVENT_UNDEF              = 0,
        STORAGE_DEVICE_MOUNTING_START           = 1,
        STORAGE_DEVICE_MOUNTING_SUCCESS         = 2,
        STORAGE_DEVICE_MOUNTING_FAIL            = 3,
        STORAGE_DEVICE_UNMOUNTING_START         = 4,
        STORAGE_DEVICE_UNMOUNTING_SUCCESS       = 5,
        STORAGE_DEVICE_UNMOUNTING_FAIL          = 6,
        STORAGE_DEVICE_FORMAT_START             = 7,
        STORAGE_DEVICE_FORMAT_SUCCESS           = 8,
        STORAGE_DEVICE_FORMAT_FAIL              = 9,
        STORAGE_DEVICE_ACTIVATED                = 10,
        STORAGE_DEVICE_ACTIVATION_FAIL          = 11,
        STORAGE_DEVICE_ACTIVATION_DISABLED      = 12,
        STORAGE_DEVICE_DEACTIVATED              = 13,
        STORAGE_DEVICE_DEACTIVATION_FAIL        = 14,
        STORAGE_DEVICE_NOT_COMPATIBLE           = 15,
        STORAGE_DEVICE_UNORDERLY_DEACTIVATED    = 16
    } STORAGE_DEVICE_STATUS;

/* Enumerations for storage device last error */
typedef enum
    _DEVICE_ERROR
    {
        DEVICE_ERROR_NONE               = 0,
        DEVICE_ERROR_VALIDATION_FAIL    = 1,
        DEVICE_ERROR_MOUNTING_FAIL      = 2,
        DEVICE_ERROR_FORMAT_FAIL        = 3,
        DEVICE_ERROR_ACTIVATION_FAIL    = 4,
        DEVICE_ERROR_DEACTIVATION_FAIL  = 5,
        DEVICE_ERROR_NOT_COMPATIBLE     = 6
    } DEVICE_ERROR;

typedef enum _DEVICE_VALIDATION_STATES
{
    DEVICE_VALIDATION_NONE,
    DEVICE_VALIDATION_PENDING,
    DEVICE_VALIDATION_STARTED,
    DEVICE_VALIDATION_REQUIRED,
    DEVICE_VALIDATION_COMPLETED
} DEVICE_VALIDATION_STATES;

/* Structrue for client based DEVICE info */
typedef struct
    _USB_DEVICE_INFORMATION
    {
        ULONG   vendor_id;
        ULONG   product_id;
    }USB_DEVICE_INFORMATION;


typedef struct
    _ESATA_DEVICE_INFORMATION
    {
        UBYTE   device_name [ENG_MAX_LENGTH_ESATA_DEVICE_NAME];
        UBYTE   model_number [ENG_MAX_LENGTH_ESATA_MODEL_NUMBER];
        UBYTE   firmware_revision[ENG_MAX_LENGTH_ESATA_FIRMWARE_REVISION_NUMBER];
    }ESATA_DEVICE_INFORMATION;

typedef struct
    _DEVICE_INFORMATION
    {
        ENG_BUS_TYPE bus_type;
        USHORT list_size;
        union
        {
            USB_DEVICE_INFORMATION *usb_device_info;
            ESATA_DEVICE_INFORMATION *esata_device_info;
        }info_list;

    }DEVICE_INFORMATION;

/* Structrue for DEVICE filter */
typedef struct
    _ENG_DEVICE_FILTER
    {
        ENG_BUS_TYPE    bus_type;
        ENG_DEVICE_TYPE device_type;
    } ENG_DEVICE_FILTER;

/* Structrue for storage device validation report */
typedef struct _ENG_VALIDATION_REPORT
    {
        ULONG   read_throughput;
        ULONG   write_throughput;
        UBYTE   validation_status;
        USHORT  error_code;
    } ENG_VALIDATION_REPORT;

/* Structrue for ENGINE validation report payload */
typedef struct _PL_ENGINE_VALIDATION_REPORT
    {
        ULONG                   device_handle;
        ENG_VALIDATION_REPORT   validation_report;
    }PL_ENGINE_VALIDATION_REPORT;

/* Enumerations for device modes */
typedef enum _DEVICE_MODE
{
    DEVICE_MODE_NONE          = 1,
    DEVICE_MODE_PVR           = 2,
    DEVICE_MODE_EXPANSION     = 3,
    DEVICE_MODE_INITIATE_PVR  = 4,
    DEVICE_MODE_MEDIAPLAYBACK = 5
} DEVICE_MODE;

/* Structrue for XTV PVR stautus payload */
typedef struct
    _ENG_USB_BUS_INFORMATION
    {
        ULONG               vendor_id;
        ULONG               product_id;
        ULONG               device_class;
        ULONG               sub_class;
        ULONG               protocol;
        ENG_USB_BUS_SPEED   bus_speed;
        UBYTE               vendor_name[ENG_MAX_LENGTH_USB_VENDOR_NAME];
        UBYTE               serial_number[ENG_MAX_LENGTH_USB_SERIAL_NUMBER];
        UBYTE               product_name[ENG_MAX_USB_STR_LENGTH];
        UBYTE               sysfs_path[ENG_MAX_USB_STR_LENGTH];
        UBYTE               usb_port[ENG_MAX_USB_STR_LENGTH];
    } ENG_USB_BUS_INFORMATION;

/* Structrue for eSATA device bus info */
typedef struct
    _ENG_ESATA_BUS_INFORMATION
    {
        UBYTE     model_number [ENG_MAX_LENGTH_ESATA_MODEL_NUMBER];
        UBYTE     serial_number [ENG_MAX_LENGTH_ESATA_SERIAL_NUMBER];
        UBYTE     firmware_revision[ENG_MAX_LENGTH_ESATA_FIRMWARE_REVISION_NUMBER];
        UBYTE     manufacturerID [ENG_MAX_LENGTH_ESATA_MANUFACTURER_NUMBER];
        UBYTE     sysfs_path[ENG_MAX_LENGTH_ESATA_STR];
        UBYTE     usb_port[ENG_MAX_LENGTH_ESATA_STR];
    } ENG_ESATA_BUS_INFORMATION;

/* Engine storage device states. */
typedef enum _ENG_STORAGE_DEVICE_STATE
{
    ENG_STORAGE_DEVICE_STATE_UNKNOWN = 0x0000,
    ENG_STORAGE_DEVICE_STATE_ATTACHED = 0x0001,
    ENG_STORAGE_DEVICE_STATE_ACTIVE = 0x0002,
    ENG_STORAGE_DEVICE_STATE_REMOVAL_INITIATED = 0x0004,
    ENG_STORAGE_DEVICE_STATE_REMOVE_COMPLETED = 0x0008,
    ENG_STORAGE_DEVICE_STATE_DETACHED = 0x0010
} ENG_STORAGE_DEVICE_STATE;

/*Enumerations for the pluggable device state */
typedef enum
    _PLUGGABLE_DEVICE_STATE
    {
        PLUGGABLE_DEVICE_ATTACH,
        PLUGGABLE_DEVICE_DETACH
    }PLUGGABLE_DEVICE_STATE;

/* Structrue for storage device informaton */
typedef struct _ENG_STORAGE_DEVICE
    {
        ULONG    sector_count_high;
        ULONG    sector_count_low;
        ULONG    sector_size;
        ULONG    power_state;
        BOOLEAN is_epg_notified;
        DEVICE_VALIDATION_STATES device_current_state;
        ENG_STORAGE_DEVICE_STATE device_state;
        PL_ENGINE_VALIDATION_REPORT report;
    } ENG_STORAGE_DEVICE;

/*wifi Device capabilities*/
typedef struct _ENG_WIFI_DEVICE_CAPS
{
    UBYTE   uuid[WIFI_UUID_MAX_LENGTH]; /* UUID */
    UBYTE   dev_mac_addr[WIFI_MAC_ADDR_MAX_LENGTH]; /*Wifi device mac address*/
    UBYTE   operating_modes;            /* operating modes */
    USHORT  wps_config_methods;         /* WPS configuration methods */
    ULONG   features;                   /* Features supported by WiFi device */
    ULONG   estimated_scan_time;        /* Estimated scan time */
    ULONG   estimated_connect_time;     /* Estimated connect time */
#ifdef FEATURE_WIFI_AP_SUPPORT
    UBYTE    frequencyBands; /* Frequency band used either 2.4 or 5G*/
#endif /* FEATURE_WIFI_AP_SUPPORT */
}ENG_WIFI_DEVICE_CAPS;

/*Structure for Wifi device Information*/
typedef struct
    _ENG_WIFI_DEVICE
    {
        ENG_WIFI_DEVICE_CAPS wifi_dev_caps;   /* WiFi device capabilities*/
    }ENG_WIFI_DEVICE;

/* Structrue for extra device informaton */
typedef struct
    _XTV_DEVICE_INFO
    {
        BOOLEAN     xtv_notified;   /* This tells that either XTV send us a notification or not for initiate device validation */
        XULONG      xtv_physical_handle;/*XTVPhysical device handle*/
              UBYTE       location_type; /*This tells whether the xtv device is internal or external*/

    } XTV_DEVICE_INFO;

/* Structrue for USB tuner device information */
typedef struct _ENG_TUNER_DEVICE
{
    FRONTEND_TYPE tuner_type;
    PNP_TUNER_MODE tuner_mode;
    UBYTE whitelisted;
}ENG_TUNER_DEVICE;

typedef struct _ENG_USBCAM_DEVICE
{
    BOOLEAN is_epg_notified;
}ENG_USBCAM_DEVICE;

/* Structrue for device informaton */
typedef struct
    _ENG_PLUGGABLE_DEVICE
    {
        ENG_BUS_TYPE        bus_type;
        ENG_DEVICE_TYPE     device_type;
        ULONG               device_handle;              /* Core device handle is device number only */
        USHORT              request_id;                 /* Contains the value of request id which is generated by CORE */
        BOOLEAN             is_validation_initiated;    /* This tells whether validation is initiated either by EPG or by validation module */
        BOOLEAN             epg_initiated_device_mode;  /* This tells that either EPG calls for setup device mode or not */
        DEVICE_MODE         device_mode;                /* Tells the current mode of the device */
        DEVICE_ERROR        last_error;                 /* Tells the last error of the device, if it's there otherwise DEVICE_ERROR_NONE */
        USHORT              last_error_reason; /* Tells reason for the last error occured */
        UBYTE               device_name[ENG_MAX_LENGTH_DEVICE_NAME];
        union
        {
            ENG_USB_BUS_INFORMATION usb_bus_info;
            ENG_ESATA_BUS_INFORMATION   esata_bus_info;
        }bus_info;
        union
        {
            ENG_STORAGE_DEVICE  storage_device;
            ENG_WIFI_DEVICE     wifi_device;
            ENG_TUNER_DEVICE tuner_device;
            ENG_USBCAM_DEVICE usbcam_device;
        }device;
        union
        {
            XTV_DEVICE_INFO     xtv_device_info;
        }xtv_device;
    } ENG_PLUGGABLE_DEVICE;

/* Enumerations for different device handle type */
typedef enum
    _ENG_DEVICE_HANDLE_TYPE
    {
        ENG_DEVICE_HANDLE_TYPE_PHYSICAL = 0,
        ENG_DEVICE_HANDLE_TYPE_LOGICAL
    } ENG_DEVICE_HANDLE_TYPE;

/* Structrue for filtered device list */
typedef struct
    _FILTERED_DEVICE_LIST
    {
        ENG_DEVICE_FILTER   filter;
        USHORT              device_list[EPGE_MAX_NUMBER_OF_PNPDEVICES];
        USHORT              list_size;
        BOOLEAN             is_valid;
    } FILTERED_DEVICE_LIST;

/* Structrue for cached Engine device list */
typedef struct
    _ENG_DEVICE_LIST
    {
        ENG_PLUGGABLE_DEVICE    plug_device[EPGE_MAX_NUMBER_OF_PNPDEVICES];
        USHORT                  list_size;
    } ENG_DEVICE_LIST;

/* Structrue for Pluggable Device Container*/
typedef struct
    _PLUGGABLE_DEVICE_CONTAINER
    {
        ENG_DEVICE_LIST         *master_device_list;
        FILTERED_DEVICE_LIST    *filter_device_list;
    } PLUGGABLE_DEVICE_CONTAINER;

typedef enum
    _ENG_PLUGGABLE_DEVICE_PVR_FEATURE  /* all entries having masked values */
    {
        PLUGGABLE_DEVICE_FEATURE_XPUSH = 0x01, /* XPUSH feature */
        PLUGGABLE_DEVICE_FEATURE_REMOTE_BOOKING = 0x02 /* Remote booking feature*/
    } ENG_PLUGGABLE_DEVICE_PVR_FEATURE;

typedef struct
    _ENG_RESTRICTED_PVR_DEVICE_INFO /*structure holding device info for which some PVR features are restricted*/
    {
        ENG_BUS_TYPE  bus_type;
        ULONG  feature;
    }ENG_RESTRICTED_PVR_DEVICE_INFO;

typedef void (*DeviceConnectionHandler) (_in_ UBYTE device_state,_in_ ULONG device_handle, _in_ UBYTE sub_device_type) ;
typedef void (*StorageDeviceStatusHandler)(_in_ ULONG device_handle, _in_ ULONG device_status) ;
#define MASS_STORAGE_TYPE_NONE                     (0x00)
#define MASS_STORAGE_TYPE_EXTERNAL                 (0x02)
#define MASS_STORAGE_TYPE_INTERNAL                 (0x04)

/****************Function External to APPEngine******************************/

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceRegisterConnectiontHandler            */
/*                                                                          */
/* Description:  Function to register device connection handler             */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ notification function pointer                          */
/****************************************************************************/
void
    ENGAPIPluggableDeviceRegisterConnectiontHandler(_in_ DeviceConnectionHandler handler);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceRegisterTMSConnectiontHandler         */
/*                                                                          */
/* Description:  Function to register device connection handler             */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ notification function pointer                          */
/****************************************************************************/

void ENGAPIPluggableDeviceRegisterTMSConnectiontHandler(_in_ DeviceConnectionHandler handler);

/*********************************************************************************/
/* Function:     PLUGGABLEDEVICE_IsStorageDeviceSupportsFullPVR                  */
/*                                                                               */
/* Description : Function to check whether storage device support full PVR       */
/*               based on disk size.                                             */
/*               i.e. if device supports full PVR, BOOLEAN *is_full_pvr is       */
/*               set to TRUE else it is set to FALSE                             */
/* Parameters :  ENG_BUS_TYPE bus_type                                           */
/*               BOOLEAN *is_full_pvr                                            */
/* Returns:ERROR in any of the two cases:1.If client configuration is not defined*/
/*                                       2.If any storage device is not connected*/
/*          OK if storage device is connected and is_full_pvr contains valid value*/
/*********************************************************************************/
STATUS PLUGGABLEDEVICE_IsStorageDeviceSupportsFullPVR(ENG_BUS_TYPE bus_type,BOOLEAN *is_full_pvr);


/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler    */
/*                                                                          */
/* Description:  Function to register storage device status handler         */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ notification function pointer                          */
/****************************************************************************/
void
    ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler(_in_ StorageDeviceStatusHandler handler);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler */
/*                                                                          */
/* Description:  Function to register storage device status handler from TMS*/
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ notification function pointer                          */
/****************************************************************************/
void
    ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler(_in_ StorageDeviceStatusHandler handler);

/****************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceProcessValidation                  */
/*                                                                          */
/*  Description : Method initiate the storage device validation             */
/*            process And notify the validation status to Application.      */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _in_ BOOLEAN operation_mode                                     */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceProcessValidation(ULONG device_handle, _in_ BOOLEAN operation_mode);

/****************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceGetStorageDeviceMode               */
/*                                                                          */
/*  Description : Method to Get Device Mode.                                */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _out_ DEVICE_MODE* device_mode                                  */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceGetStorageDeviceMode(_in_ ULONG device_handle, _out_ DEVICE_MODE* device_mode);

/****************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceSetStorageDeviceMode               */
/*                                                                          */
/*  Description : Method to Set Device Modes.                               */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _in_ USHORT device_mode                                         */
/*          _in_ BOOLEAN proceed                                            */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceSetStorageDeviceMode(_in_ ULONG device_handle, _in_ USHORT device_mode, _in_ BOOLEAN proceed);

/****************************************************************************/
/*  Function    : ENGAPIPluggableDeviceFormat                               */
/*                                                                          */
/*  Description : Method to Start the Format.                               */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _in_ USHORT format_mode                                         */
/*          _in_ BOOLEAN reboot_required                                    */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred  */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceFormat(_in_ ULONG device_handle, _in_ BOOLEAN format_mode, _in_ BOOLEAN reboot_required);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceCreateDeviceList                      */
/*                                                                          */
/* Description:  Function to create the Device List                         */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ ENG_DEVICE_FILTER *filter                              */
/*              _out_ USHORT *list_size                                     */
/*                              */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceCreateDeviceList(_in_ ENG_DEVICE_FILTER*filter, _out_ USHORT *list_size);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceDestroyDeviceList                     */
/*                                                                          */
/* Description:  Function to detroy the device list                         */
/*                                                                          */
/* Parameters:                                                              */
/*                                                                          */
/*                                                                          */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceDestroyDeviceList(void);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceGetDeviceFromIndex                    */
/*                                                                          */
/* Description:  Function to get the Device from index                      */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ USHORT device_index                                    */
/*              _out_ ENG_PLUGGABLE_DEVICE *plug_device                     */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceGetDeviceFromIndex(_in_ USHORT device_index, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceGetDeviceFromDeviceHandle             */
/*                                                                          */
/* Description:  Function to get the Device from device handle              */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ ULONG device_handle                                    */
/*              _out_ ENG_PLUGGABLE_DEVICE *plug_device                     */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(_in_ ULONG device_handle, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

/****************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceFindDeviceByDeviceHandle           */
/*                                                                          */
/*  Description : Method to device by device handle.                        */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _out_ USHORT *device_index                                      */
/*                                                                          */
/*  Returns     :   TRUE if device found in the list else FALSE.            */
/****************************************************************************/
BOOLEAN
    ENGAPIPluggableDeviceFindDeviceByDeviceHandle(_in_ ULONG device_handle, _out_ USHORT *device_index);

/****************************************************************************/
/* Function     : ENGAPIPluggableGetValidationMode                          */
/*                                                                          */
/* Description  : Function to get the Device Validation Mode.               */
/*                                                                          */
/* Parameters   : Out: pointer to validation_mode                           */
/*                                                                          */
/*  Returns     : OK if success else Error.                                 */
/****************************************************************************/
STATUS ENGAPIPluggableGetValidationMode(_out_ UBYTE * validation_mode);

/****************************************************************************/
/* Function     : ENGAPIPluggableSetValidationMode                          */
/*                                                                          */
/* Description  : Function to Set the Device Validation Mode.               */
/*                                                                          */
/* Parameters   : IN: validation_mode                                       */
/*                                                                          */
/*  Returns     : OK if success else Error.                                 */
/****************************************************************************/
STATUS ENGAPIPluggableSetValidationMode(_in_ UBYTE validation_mode);

/****************************************************************************/
/*  Function    : ENGAPIPluggableDeviceGetITVExitDeviceInfo                 */
/*                                                                          */
/*  Description : Method to get device information only when an             */
/*                  ITV transition has happend, due to                      */
/*                  EV_PNP_DEVICE_ATTACH/EV_PNP_DEVICE_DETACH               */
/*                  ITV exit event.                                         */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _out_ ENG_PLUGGABLE_DEVICE *plug_device                         */
/*                                                                          */
/*  Returns     : STATUS_OK if success else STATUS_ERROR                    */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceGetITVExitDeviceInfo(_out_ ENG_PLUGGABLE_DEVICE* plug_device);

/****************************************************************************/
/*  Function    : ENGAPIPluggableDeviceGetITVExitDeviceType                 */
/*                                                                          */
/*  Description : Method to get the device type, when an ITV transition     */
/*                  happened                                                */
/*                                                                          */
/*  Parameters  : ENG_DEVICE_TYPE *device_type                              */
/*                                                                          */
/*  Returns     : STATUS_OK if success else STATUS_ERROR                    */
/****************************************************************************/
STATUS
    ENGAPIPluggableDeviceGetITVExitDeviceType(_out_ ENG_DEVICE_TYPE *device_type);

/******************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceGetDeviceStatus                      */
/*                                                                            */
/*  Description : Function to get device activationn state.                   */
/*                                                                            */
/*  Parameters  :                                                             */
/*          _in_ ULONG device_handle                                          */
/*          _out_ STORAGE_DEVICE_STATUS *device_status                        */
/*                                                                            */
/*  Returns     :   OK on success, error on failure          .                */
/******************************************************************************/
STATUS ENGAPIPluggableDeviceGetDeviceStatus(_in_ ULONG device_handle,
    _out_ STORAGE_DEVICE_STATUS* device_status);

/******************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceGetDeviceInfob                       */
/*                                                                            */
/*  Description : Function to get the device information                      */
/*                                                                            */
/*  Parameters  :                                                             */
/*          _in_ ULONG device_handle                                          */
/*          _in_ USHORT partition_type                                        */
/*          _out_ DISKSPACE_INFO *disk_space                                  */
/*                                                                            */
/*  Returns     :   OK on success, error on failure                           */
/******************************************************************************/

STATUS ENGAPIPluggableDeviceGetDeviceInfo(_in_ ULONG device_handle,
    _in_ USHORT partition_type,
    _out_ DISKSPACE_INFO *disk_space);

/****************************************************************************
 *  Function Name : ENGAPIPluggableDeviceGetActualFreeDiskSize
 *  Description   : Get Free disk size by adding the marked to
 *                  delete(ghost) events size.
 *  Returns       : STATUS
 *  Param         : [IN] partition_type
 *                  [OUT] actual free disk size
 ****************************************************************************/
STATUS ENGAPIPluggableDeviceGetActualFreeDiskSize(_in_ USHORT partition_type,
    _out_ XULONG* disk_size);

/****************Function Internal to APPEngine******************************/

/****************************************************************************/
/* Function: PLUGGABLEDEVICE_Init                                           */
/*                                                                          */
/* Description: Function To Initialize pluggable device module              */
/*                                                                          */
/* Returns:     STATUS_OK if success else STATUS_ERROR                      */
/*                                                                          */
/*Parameters:   void                                                        */
/*                                                                          */
/****************************************************************************/
STATUS PLUGGABLEDEVICE_Init(void);

/****************************************************************************/
/* Function: PLUGGABLEDEVICE_GetPluggableDeviceContainer                    */
/*                                                                          */
/* Description: Function To Get the Pluggable Device Cache Info.            */
/*                                                                          */
/* Returns:     PLUGGABLE_DEVICE_CONTAINER* - Cache Info                    */
/*                                                                          */
/*Parameters:   void                                                        */
/*                                                                          */
/****************************************************************************/
PLUGGABLE_DEVICE_CONTAINER*
    PLUGGABLEDEVICE_GetPluggableDeviceContainer(void);

/****************************************************************************/
/* Function:     PLUGGABLEDEVICE_Handler                                    */
/*                                                                          */
/* Description:  Function to handle device notification                     */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_ ULONG event                                                */
/*          _in_ void *payload                                              */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/

STATUS PLUGGABLEDEVICE_Handler (_in_ ULONG event, _in_ void *payload);

/****************************************************************************/
/* Function:     PLUGGABLEDEVICE_NotifyStorageDeviceStatus                  */
/*                                                                          */
/* Description:  Function to notifiy storage device status to Application.  */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_ ULONG device_handle                                        */
/*          _in_ ULONG device_status                                        */
/*                                                                          */
/*  Returns     :   void                                                    */
/****************************************************************************/
void
    PLUGGABLEDEVICE_NotifyStorageDeviceStatus(_in_ ULONG device_handle, _in_ ULONG device_status);

/****************************************************************************/
/* Function:     ENGAPIPluggableDeviceDestroyDevListOnAppExit               */
/*                                                                          */
/* Description:  Destroys the devicelist on the exit of interactive         */
/*               application.                                               */
/*                                                                          */
/* Parameters:                                                              */
/*                                                                          */
/*  Returns     :   void                                                    */
void ENGAPIPluggableDeviceDestroyDevListOnAppExit(void);


/****************************************************************************/
/* Function:     PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle             */
/*                                                                          */
/* Description:  Function to get device index from cached master device list*/
/*                                                                          */
/* Parameters:                                                              */
/*          _in_  ULONG device_handle                                       */
/*          _out_ ULONG *device_index                                       */
/*                                                                          */
/*  Returns     : OK on success, Other STATUS value if an error occurred    */
/****************************************************************************/
STATUS
    PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(_in_ ULONG device_handle, _out_ USHORT *device_index);

/****************************************************************************/
/* Function:     PLUGGABLEDEVICE_UpdateDeviceModeInCachedDeviceList         */
/*                                                                          */
/* Description:  Function update the device mode in cached master device    */
/*                  list                                                    */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_  ULONG device_handle                                       */
/*          _out_ ULONG *device_index                                       */
/*                                                                          */
/*  Returns     : OK on success, Other STATUS value if an error occurred    */
/****************************************************************************/
STATUS
    PLUGGABLEDEVICE_UpdateDeviceModeInCachedDeviceList(_in_ ULONG core_device_handle, _in_ DEVICE_MODE device_mode);

/****************************************************************************/
/* Function:     PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList    */
/*                                                                          */
/* Description:  Function update the device last error in cached master     */
/*                  device list                                             */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_  ULONG core_device_handle                                  */
/*          _in_  STORAGE_DEVICE_STATUS storage_device_status               */
/*          _in_ USHORT error_reason                                */
/*                                                                          */
/*  Returns     : OK on success, Other STATUS value if an error occurred    */
/****************************************************************************/
STATUS
    PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList(_in_ ULONG core_device_handle,
                _in_ STORAGE_DEVICE_STATUS storage_device_status, _in_ USHORT error_reason);

/****************************************************************************/
/* Function:     PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB                 */
/*                                                                                                  */
/* Description:  Function to check if current PVR device has fixed RB         */
/*                                                                                                  */
/* Parameters:                                                                                 */
/*          Nil                                                                                     */
/*                                                                                                  */
/*  Returns     : TRUE if device is found                                                 */
/*                    else FALSE                                                                */
/****************************************************************************/
BOOLEAN
    PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB (void);

/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_IsPVRFeatureAllowed              */
/*                                                                                                  */
/* Description:  Function to check if current PVR device has a restriction for */
/*                   the given feature                                                       */
/*                                                                                                  */
/* Parameters:                                                                                 */
/*          Input - PVR feature                                                                                     */
/*                                                                                                  */
/*  Returns     : TRUE if device is found                                                 */
/*                    else FALSE                                                                */
/*******************************************************************************/
BOOLEAN
    PLUGGABLEDEVICE_IsPVRFeatureAllowed (_in_ ENG_PLUGGABLE_DEVICE_PVR_FEATURE feature);

/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_NotifyDeviceConnection                       */
/*                                                                            */
/* Description:  Function to notify the device attach/detach to EPG.          */
/*                                                                            */
/* Parameters:                                                                */
/*          _in_ device_state - Attach/Detach                                 */
/*          _in_ device_handle - Handle to the device                         */
/*          _in_ sub_device_type - Device Type                                */
/*                                                                            */
/*  Returns     : None.                                                       */
/*                                                                            */
/******************************************************************************/

void PLUGGABLEDEVICE_NotifyDeviceConnection(_in_ ULONG device_state, _in_ ULONG device_handle,
    _in_ UBYTE sub_device_type);

/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_GetDeviceFromRequestID                       */
/*                                                                            */
/* Description:  Function to get the pluggable device info from request id.   */
/*                                                                            */
/* Parameters:                                                                */
/*          _in_ request_id - Request Id                                      */
/*          _out_ plug_device - Information about the pluggable device        */
/*                                                                            */
/*  Returns     : OK On success.                                              */
/******************************************************************************/
STATUS PLUGGABLEDEVICE_GetDeviceFromRequestID(_in_ UBYTE request_id, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_NotifyDetach                                                                           */
/*                                                                                                                                         */
/* Description:  Function to notify detach on Unsafe removal.                                                          */
/*                                                                                                                                         */
/* Parameters:                                                                                                                        */
/*          _in_ core_device_handle                                                                                              */
/*                                                                                                                                         */
/**************************************************************************** */
void PLUGGABLEDEVICE_NotifyDetach(_in_ ULONG core_device_handle);

/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_UpdateEngineDeviceState                                                          */
/*                                                                                                                                         */
/* Description:  Function to update the internal device state                                                           */
/*                                                                                                                                         */
/* Parameters:                                                                                                                        */
/*          _in_ USHORT device_index   _in_ ENG_STORAGE_DEVICE_STATE eng_device_state                               */
/*                                                                                                                                         */
/******************************************************************************/
void PLUGGABLEDEVICE_UpdateEngineDeviceState(_in_ USHORT device_index,_in_ ENG_STORAGE_DEVICE_STATE eng_device_state);

/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_IsUnsafelyRemoved                                                                   */
/*                                                                                                                                         */
/* Description:  Function to check whether the device is unsafely removed                                        */
/*                                                                                                                                         */
/* Parameters:                                                                                                                        */
/*          _in_ USHORT device_index                                                                                            */
/*                                                                                                                                         */
/*  Returns     : TRUE On Unsafe removal.                                                                                    */
/******************************************************************************/
BOOLEAN PLUGGABLEDEVICE_IsUnsafelyRemoved(_in_ USHORT device_index);

/******************************************************************************/
/* Function:     ENGAPIPluggableDeviceGetDevicePartitionType                  */
/*                                                                            */
/* Description:  Function to get the file system type using device handle     */
/*                                                                            */
/* Parameters:                                                                */
/*          _in_ core_device_handle - Device Handle                           */
/*          _out_ partition_type - Information about the file system type     */
/*                                                                            */
/*  Returns     : OK On success.                                              */
/******************************************************************************/
STATUS ENGAPIPluggableDeviceGetDevicePartitionType(_in_ ULONG core_device_handle, _out_ PNP_PARTITION_TYPE *partition_type);

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
/******************************************************************************/
/* Function:     PLUGGABLEDEVICE_GetStorageDevice                             */
/*                                                                            */
/* Description:  Function to safly remove mass storage device.                */
/*                                                                            */
/* Parameters:                                                                */
/*  _in_ filter - device filter                                               */
/*  _out_ plug_device - Information about the pluggable device                */
/*                                                                            */
/*  Returns     : OK On success else ERROR                                    */
/******************************************************************************/
STATUS PLUGGABLEDEVICE_GetStorageDevice(_in_ ENG_DEVICE_FILTER *filter,
    _out_ ENG_PLUGGABLE_DEVICE *pluggable_device);
#endif

#ifdef FEATURE_PASSIVE_STANDBY
/**************************************************************************/
/* Function: PLUGGABLEDEVICE_HandlePassiveStandby                         */
/*                                                                        */
/* Description: Function to reset and re-initialize the PLUGGABLEDevice module */
/*              data on entering to and resuming from passive standby     */
/*              suspend mode.                                             */
/*                                                                        */
/* Returns: returns OK if success, else ERROR on failure                  */
/*                      :                                                 */
/* Parameters:  _in_ OPERATING_MODES stb operating mode                   */
/**************************************************************************/
STATUS PLUGGABLEDEVICE_HandlePassiveStandby(_in_ OPERATING_MODES mode);
#endif /* FEATURE_PASSIVE_STANDBY */

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
/**************************************************************************/
/* Function: PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice               */
/*                                                                        */
/* Description: This is used to check for alternate wifi device           */
/*              if one device goes down                                   */
/*                                                                        */
/* Returns: returns OK if success, else ERROR on failure                  */
/*                      :                                                 */
/* Parameters:  _in_ UBYTE device_handle                                  */
/* Parameters: _out_ PL_PNP_DEVICE_STATUS_EX *device_payload              */
/**************************************************************************/
STATUS PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice(UBYTE device_handle, PL_PNP_DEVICE_STATUS_EX *device_payload);
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

/******************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceGetMassStorageDeviceStatus           */
/*                                                                            */
/*  Description : Function to get mass storage device status.                 */
/*                                                                            */
/*  Parameters  :                                                             */
/*          _out_ STORAGE_DEVICE_STATUS *device_status                        */
/*                                                                            */
/*  Returns     :   OK on success, error on failure          .                */
/******************************************************************************/
STATUS ENGAPIPluggableDeviceGetMassStorageDeviceStatus(_out_ STORAGE_DEVICE_STATUS *device_status);


/**************************************************************************/
/* Function: PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus        */
/*                                                                        */
/* Description: This is used to retrieve the currently plugged            */
/*              device validation status                                  */
/*                                                                        */
/* Returns: Boolean status of the whitelisted device                      */
/*                      :                                                 */
/* Parameters:  NONE                                                      */
/**************************************************************************/
BOOLEAN PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus (void);

/**************************************************************************/
/* Function: PLUGGABLEDEVICE_SetStaticPVRWhitelistValidationStatus        */
/*                                                                        */
/* Description: This is used to set the currently plugged                 */
/*              device validation status                                  */
/*                                                                        */
/* Returns: None                                                          */
/*                                                                        */
/* Parameters:  Boolean status of the whitelisted device                  */
/**************************************************************************/
void PLUGGABLEDEVICE_SetStaticPVRWhitelistValidationStatus(BOOLEAN white_list_validation_status);
#ifdef FEATURE_USB_CAM
/****************************************************************************/
/*  Function    :   ENGAPIPluggableDeviceGetUsbCamStatus               */
/*                                                                          */
/*  Description : Method to Get USB CAM Device Status.                      */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _out_ PLUGGABLE_DEVICE_STATE* device_status                     */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS ENGAPIPluggableDeviceGetUsbCamStatus(_in_ ULONG device_handle, _out_ PLUGGABLE_DEVICE_STATE* device_status);
#endif /*FEATURE_USB_CAM*/

#endif /* _PLUGGABLEDEVICE_H_ */


