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
*  Project Name             :  USBWARE
*  Task/Module Name         :  Usbware Header for USB Plug & Play Devices
*                              similar to OS wrapper header in SHIM
*  File Name                  :  osw_pnp.h
*  Author                      :  
*  Originated               :  15/August/2011
*
******************************************************************************/

#ifndef _OSWPNP_H
#define _OSWPNP_H

#define MODEL_NUMBER_LENGTH 41				/* Length of the model number of esata device */
#define SERIAL_NUMBER_LENGTH 21				/* Length of the serial number of esata device */
#define FIRMWARE_REVISION_NUMBER_LENGTH 9	/* Length of the firmware revision number of esata device */

#define DEVICE_IS_REMOVABLE (0x00000100U)	/*	If removable device like eSATA, then DEVICE_IS_REMOVABLE would be set in the features */
/* Enum for return status */
typedef enum
{
  OSW_OK=0,
  OSW_NOT_OK
} OSW_STATUS;

/* Enum for Device status to inform devices is plugged in or plugged out */
typedef enum
{
  OSW_PNP_DEV_PLUGGED,
  OSW_PNP_DEV_UNPLUGGED
} OSW_PNP_DEV_EVENT;

/* Enum for Device Bus type */
typedef enum 
{
  OSW_BUS_TYPE_USB=0,
  OSW_BUS_TYPE_SATA,
  OSW_BUS_TYPE_RGMII 
} OSW_BUS_TYPE;

/* Enum for Device Bus Speed */
typedef enum
{
  OSW_USB_BUS_SPEED_LOW=0,
  OSW_USB_BUS_SPEED_FULL,
  OSW_USB_BUS_SPEED_HIGH
} OSW_USB_BUS_SPEED;

/* USB device types */
typedef enum
{
  OSW_USB_DEV_TYPE_INVALID  = 0x00,  /* USB device type : invalid */
  OSW_USB_DEV_TYPE_MSD      = 0x1,   /* USB device type : Mass Storage Device */ 
  OSW_USB_DEV_TYPE_WIFI     = 0x2,   /* USB device type : Wifi Device */
  OSW_USB_DEV_TYPE_MODEM    = 0x3,   /* USB device type : Modem Device */
  OSW_USB_DEV_TYPE_NETWORK  = 0x4,   /* USB device type : Network/Ethernet device */
  OSW_USB_DEV_TYPE_TUNER    = 0x5,   /* USB device type : Tuner device */ 
  OSW_USB_DEV_TYPE_SOUND    = 0x6    /* USB device type : PCM device */
}OSW_USB_DEV_TYPE;

typedef enum
{
    OSW_USB_INVALID_FE=0x00, /* this invalid frontend  */
    OSW_USB_SATELLITE_FE =0x01, /* Satellite Frontend */
    OSW_USB_CABLE_FE=0x02, /* Cable Frontend */
    OSW_USB_TERRESTRIAL_FE=0x04 /* Terrestrial Frontend */
}OSW_USB_FRONTEND_TYPE;


/* usb device storage info */
typedef struct
{
  ULONG    sectorCount_high;
  ULONG    sectorCount_low;
  ULONG    sectorSize;
  ULONG    powerState;
} OSW_STORAGE_DEV_INFO;

typedef struct tagUSBTunerDevInfo
{
    OSW_USB_FRONTEND_TYPE usb_fe_type;
    UBYTE  usb_fe_dev_no; 
    ULONG min_freq;
    ULONG max_freq;
}OSW_TUNER_DEV_INFO;


/* usb device info */
typedef struct 
{
  ULONG vendor_id;
  ULONG product_id;
  ULONG device_class;
  ULONG sub_class;
  ULONG protocol;
  UBYTE *vendor_name;
  ULONG vendor_name_length;
  UBYTE *serial_number;
  ULONG serial_number_length;
  UBYTE *device_name;
  ULONG device_name_length;
  BOOLEAN bIsSupported;  
  OSW_USB_BUS_SPEED busSpeed; /* is this common member for all device type??? */
  OSW_USB_DEV_TYPE usb_devtype; /* to identify the device type [MSD/network/WiFi/modem] */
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
  union
  {
    OSW_STORAGE_DEV_INFO storage;	/* Structure to store the storage information of esata device */
  }dev;   
} OSW_SATA_DEV_INFO;

 typedef enum
{
    OSW_DEV_TYPE_INVALID = 0x00,
    OSW_DEV_TYPE_MSD = 0x1,
    OSW_DEV_TYPE_WIFI = 0x2
}OSW_DEV_TYPE;

 typedef struct _rgmii_dev_info
 {
    UBYTE *device_name;
    ULONG device_name_length;
   
    OSW_DEV_TYPE  devtype; /* to identify the device type [MSD/network/WiFi/modem] */
 } OSW_RGMII_DEV_INFO;


/* PNP device info */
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

#endif
