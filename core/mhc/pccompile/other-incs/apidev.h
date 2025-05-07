/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 1.0
*  Task/Module Name    :  Peripheral Control
*  File Name           :  apidev.h
*  Author              :  Bernard Wozny
*  Originated          :  06/07/99
*
*  Description         :  Header file for peripheral devices 
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   May 19 2000 09:10:32  $
*
******************************************************************************/

#ifndef APIDEV_HEADER
#define APIDEV_HEADER

/*! \file apidev.h
 *   \brief API for peripheral devices.
 *
 */

/*! \ingroup apidev_defines 
 * @{
 */
#define MAX_LENGTH_USB_SERIAL_NUMBER 256
                 /*!< Maximum length of USB Serial Number */
#define MAX_LENGTH_USB_DEVICE_NAME 10 /* Not used - Added only for backward compatablity */
                 /*!< Maximum length of USB Device Name */                
#define MAX_LENGTH_DEVICE_NAME 10
                 /*!< Maximum length of Device Name */
#define MAX_NUMBER_OF_PNPDEVICES 2
                 /*!< Maximum number of PnP Devices Supported */
#define MAX_LENGTH_USB_VENDOR_NAME 256
                 /*!< Maximum length of USB Device Vendor name */
#define MAX_USB_STR_LENGTH 128
                 /*!< Generic maximum length for USB */

typedef enum tag_pnp_bus_type
{
    BUS_TYPE_USB=0,         /* usb bus type */
    BUS_TYPE_SATA,          /* sata bus type */
    BUS_TYPE_ANY = 0xFFFF   /* any bus type */
} PNP_BUS_TYPE;


typedef enum tag_pnp_usb_bus_speed
{
    USB_BUS_SPEED_LOW=0,    /* low speed */
    USB_BUS_SPEED_FULL,     /* full speed */
    USB_BUS_SPEED_HIGH      /* high speed */    
} PNP_USB_BUS_SPEED;


typedef struct tag_storage_dev_info
{
    ULONG sector_count_high;    /* high sector count */
    ULONG sector_count_low;     /* low sector count */
    ULONG sector_size;          /* size of sector */
    ULONG power_state;          /* power state */
} STORAGE_DEV_INFO;


/*! \brief  enumerations for PnP(Plug and Play) sub device type. */
typedef enum tag_pnp_device_type_ex
{
    PNP_DEVICE_CDC,                 /* CDC class device */
    PNP_DEVICE_MASS,                /* mass storage device like pen drive, USB hard disk */
    PNP_DEVICE_WIFI,                /* Wi-fi device */
    PNP_DEVICE_HID,                 /* Human interface device like mouse,joystick */
    PNP_DEVICE_TYPE_ANY = 0xFFFF    /* dont care about sub device */  
}PNP_DEVICE_TYPE_EX;


/*! \brief  enumerations for the Plug'N Play device action to be specified in event payload. */
typedef enum tag_pnp_device_action
{
    DEVICE_ATTACH,      /*!< PnP device attach event*/     
    DEVICE_DETACH       /*!< PnP device detach event*/     
}PNP_DEVICE_ACTION;


/*! \brief  structure for the USB device information. */
typedef struct tag_usb_device_info_ex
{
    ULONG vendor_id;                                    /* usb vender id */
    ULONG product_id;                                   /* usb product id */
    ULONG device_class;                                 /* usb device class */
    ULONG sub_class;                                    /* usb sub class */
    ULONG protocol;                                     /* usb protocol */
    UBYTE vendor_name[MAX_LENGTH_USB_VENDOR_NAME];      /* usb vender name */  
    UBYTE serial_number[MAX_LENGTH_USB_SERIAL_NUMBER];  /* This serial number may not be unique as its length is limited to 256 by USB helper. If it is more than 256, USB helper truncates it */
    UBYTE device_name[MAX_LENGTH_DEVICE_NAME];          /* this is used by XTV for the read/write operations on disk, if it is mass storage device */
    UBYTE product_name[MAX_USB_STR_LENGTH];             /* name of product */
    UBYTE sysfs_path[MAX_USB_STR_LENGTH];
    UBYTE usb_port[MAX_USB_STR_LENGTH];
    PNP_USB_BUS_SPEED bus_speed;                        /* usb bus speed */
    union
    {
        STORAGE_DEV_INFO storage;                       /* storage device information structure */
    } device_class_info;   
} USB_DEVICE_INFO_EX;


/* START Not used - Added only for backward compatablity */
/*! \brief  enumerations for PnP(Plug and Play)device type. */
typedef enum tagPnPDevType
{   
    USB,                           /*USB device*/  
    UNKNOWN_DEVICE        = 0xFFFF /*UNKNOWN device*/  
}PNP_DEVICE_TYPE;

/*! \brief  enumerations for PnP(Plug and Play) sub device type. */
typedef enum tagPnPSubDevType
{
    CDC,                          /*CDC class device.*/
    MASS,                         /*mass storage device like pen drive, USB hard disk…*/
    WIFI,                         /*Wifi device*/
    HID,                           /*Human interface device like mouse,joystick*/
    SUB_DEVICE_ANY        = 0xFFFF /* dont care abt sub device*/  
}PNP_SUB_DEVICE_TYPE;

/*! \brief  structure for the USB device information. */
typedef struct tagUSBDeviceInfo
{
    ULONG     vendorId;                                        /*!< USB Vendor ID*/                        
    ULONG     productId;                                       /*!< USB product ID*/  
    ULONG     deviceClass;                                     /*!< USB device class*/              
    ULONG     subClass;                                        /*!< USB Subclass*/          
    ULONG     protocol;                                        /*!< USB protocol*/  
    UBYTE     vendor_name[MAX_LENGTH_USB_VENDOR_NAME];         /*!< USB vendor name*/
    UBYTE     serialNumber[MAX_LENGTH_USB_SERIAL_NUMBER];      /*!< this serial no. may not be unique as it's length is limited to 256 by USB helper. If it is more than 256, USB helper truncates it */
    UBYTE     device_name[MAX_LENGTH_USB_DEVICE_NAME];         /*!< this is used by XTV for the read/write operations on disk, if it is mass storage device */
} USB_DEVICE_INFO;

/*! \brief  structure for the Plug'N Play device information. */
typedef struct tagPNPDeviceInfo
{
    PNP_DEVICE_TYPE dev_type;                                   /*!< PnP device type*/     
    PNP_SUB_DEVICE_TYPE sub_dev_type;                           /*!< PnP sub device type*/   
    UBYTE device_no;                                            /*!< PnP device numbers*/        
    union
    {
        USB_DEVICE_INFO usb_device_info;                          /*!< USB device Information structure*/
    }dev_info;

}PNP_DEVICE_INFO;

/*! \brief  structure for the payload of the Plug'N Play device events. */
typedef struct tagPnPDeviceStatus
{
    PNP_DEVICE_TYPE dev_type;                                  /*!< PnP device type*/     
    PNP_SUB_DEVICE_TYPE sub_dev_type;                          /*!< PnP sub device type*/     
    PNP_DEVICE_ACTION action;                                  /*!< PnP device action*/
    UBYTE device_no;                                           /*!< PnP device number*/ 
    UBYTE reserved[3];                                         /*!<reserved for future use*/
}PL_PNP_DEVICE_STATUS;
/* END- Not used - Added only backward compatablity */


/*! \brief  structure for the Plug'N Play device information. */
typedef struct tag_pnp_device_info_ex
{
    PNP_BUS_TYPE bus_type;                  /* type of bus */
    PNP_DEVICE_TYPE_EX device_type;         /* pnp device type */
    UBYTE device_no;                        /*!< PnP device number*/  
    union
    {
        USB_DEVICE_INFO_EX usb_device_info; /* USB device Information structure */
    } device_info;
} PNP_DEVICE_INFO_EX;


/*! \brief  structure for the payload of the Plug'N Play device events. */
typedef struct tag_pl_pnp_device_status_ex
{
    PNP_BUS_TYPE bus_type;              /* type of bus */
    PNP_DEVICE_TYPE_EX device_type;     /* pnp device type */
    PNP_DEVICE_ACTION action;           /* device action */
    UBYTE device_no;                    /* pnp device number */
    UBYTE reserved[3];                  /*reserved for future use*/
} PL_PNP_DEVICE_STATUS_EX;


typedef enum _mstg_test_type
{
    SEQ_READ_THROUGHPUT,
    SEQ_WRITE_THROUGHPUT,
    SEQ_RDWR_THROUGHPUT
} MSTG_TEST_TYPE;

typedef enum _mstg_error_code
{
    WARN_ERROR_OK,          /* All tries successful */
    WARN_READ_FAILURE,      /* Read failure at least once but successful at least once */
    WARN_WRITE_FAILURE,     /* Write failure at least once but successful at least once */
    WARN_RDWR_FAILURE,      /* Read and Write failure at least once */
    ERROR_READ_FAILURE,     /* Read failed on all attempts */
    ERROR_WRITE_FAILURE,    /* Write failed on all attempts */
    ERROR_NO_DEVICE         /* When no device is available */
} MSTG_ERROR_CODE;


typedef struct _mstg_rdwr_test_result       /* Throughput values */
{
    ULONG read_throughput;              /* Not applicable for SEQ_WRITE_THROUGHPUT */
    ULONG write_throughput;             /* Not applicable for SEQ_READ_THROUGHPUT */
    ULONG reserved[2];                  /* Reserved for future use */
} MSTG_RDWR_TEST_RESULT;

typedef struct _pl_mstg_test_result
{
    UBYTE request_id;               /* Unique request ID generated by core*/
    MSTG_TEST_TYPE test_type;    /* Type of test */
    MSTG_ERROR_CODE error_code;      /* Error involved during testing, if any */
    MSTG_RDWR_TEST_RESULT rdwr_test_result;
} PL_MSTG_TEST_RESULT;



/*! \ingroup apidev_functions
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIGenerateIRMouseCommand
 *
 ******************************************************************************/
/*!
 *  \brief                Passes IR Mouse commands to the drivers
 *
 *  \param[in]      device_code             type of remote device to control
 *  \param[in]      manufacturer_code       manufacturer device identifier
 *  \param[in]    command               the command to send to the device
 *
 *  \return           STATUS        
 *              OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *    
 ******************************************************************************/
STATUS APIGenerateIRMouseCommand(IR_DEVICE_TYPE device_code, USHORT manufacturer_code, IR_COMMAND command);

/****************************************************************************
 *
 *  Function Name : APIGetPnPDeviceInfo
 *
 ******************************************************************************/
/*!
 *  \brief           This API is to be called to get the information of the 
 *                  plug and play device connected to the Set top box.
 *
 *  \param[in/out]  pnp_dev_info            pointer to device information structure
 *  \param[in/out]  num_of_device           number of devices 
 *
 *  \return           ILLEGAL_PARAMETER 
 *    
 ******************************************************************************/
STATUS APIGetPnPDeviceInfo (PNP_DEVICE_INFO *pnp_dev_info,USHORT *num_of_device);

/****************************************************************************
 *
 *  Function Name : APIGetPnPDeviceInfoList
 *
 ******************************************************************************/
/*!
 *  \brief           This API is to be called to get the information of the 
 *                  plug and play device connected to the Set top box.
 *
 *  \param[out]  pnp_dev_info           pointer to device information structure
 *  \param[in/out]  num_of_device           number of devices 
 *  \param[in]  bus_type            type of bus 
 *  \param[in]  device_type         type of device 
 *
 *  \return         OK, ERROR, ILLEGAL_PARAMETER 
 *    
 ******************************************************************************/

STATUS APIGetPnPDeviceInfoList (PNP_DEVICE_INFO_EX *pnp_dev_info, USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type);

/******************************************************************************
 * Function: APITestMassStorageDevice
 ******************************************************************************/
 /*!
 *
 * \brief      This function is to request the throughput of the connected device.
 *
 *
 * \param[in]  device_no : Instances of the device
 * \param[in]  test_type : MSTG_TEST_TYPE
 * \param[out] *request_id
 *
 * \return
 *             OK - successful call
 *             NOT_OK - Failure case
 *             ILLEGAL_FEATURE - Invalid Parameters
 *
 *
 *
 *
 ******************************************************************************/
 STATUS APITestMassStorageDevice (UBYTE device_no, MSTG_TEST_TYPE test_type, UBYTE *request_id);
/*! @} */

#endif /* APIDEV_HEADER */ 
