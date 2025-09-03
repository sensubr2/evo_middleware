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
*  Project Name             :  
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                  :  osw_serial.h
*  Author                      :  vedhanayagamg
*  Originated                 :  Jan 05 2012
*
******************************************************************************/
/*
CQ=>ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
*/
#ifndef _OSW_SERIAL_H
#define _OSW_SERIAL_H
#include "common.h"
#include "osw_pnp.h"
#include "osw_ether.h"

#define MAX_DEVICE_NAME_LENGTH (64U)
typedef char SerialDeviceName[MAX_DEVICE_NAME_LENGTH];

/* OSW_PNP_SERIAL_DEVICE_INFO structure */
typedef struct
{
    DeviceName  device;      /* The serial device name */
    UBYTE   stopBits;      /* One or more of OSW_PNP_USB_SERIAL_STOP_BITS_* constants */
    UBYTE   parities;      /* One or more of OSW_PNP_USB_SERIAL_PARITY_* constants */
    UBYTE   dataBits;      /* One or more of OSW_PNP_USB_SERIAL_DATA_BITS_* constants */
    UBYTE   flowControls;  /* One or more of OSW_PNP_USB_SERIAL_FLOW_CONTROL_* constants */
    USHORT  baudRates;     /* One or more of OSW_PNP_USB_SERIAL_BAUD_RATE_* constants */
    UBYTE   readableLines; /* One or more of OSW_PNP_USB_SERIAL_LINE_* constants indicating set of serial lines whose values can be read */
    UBYTE   writeableLines;/* One or more of OSW_PNP_USB_SERIAL_LINE_* constants indicating set of serial lines whose values can be set */
} OSW_PNP_SERIAL_DEVICE_INFO;

/* OSW_PNP_SERIAL_DEVICE_CONFIGURATION structure */
typedef struct
{
    UBYTE   stopBits;    /* One of the OSW_PNP_USB_SERIAL_STOP_BITS_* constants supported by the device */
    UBYTE   parity;      /* One of the OSW_PNP_USB_SERIAL_PARITY_* constants supported by the device */
    UBYTE   dataBits;    /* One of the OSW_PNP_USB_SERIAL_DATA_BITS_* constants supported by the device */
    UBYTE   flowControl; /* One of the OSW_PNP_USB_SERIAL_FLOW_CONTROL_* constants supported by the device */
    USHORT  baudRate;    /* One of the OSW_PNP_USB_SERIAL_BAUD_RATE_* constants supported by the device */
} OSW_PNP_SERIAL_DEVICE_CONFIG;

/* This structure is used to store information about the device that should be masked.
These details should be given in the usb_msd.cfg*/
typedef struct
{
    BOOLEAN isUsbModeSwitched;  /* used to check if the usb mode is switched from MSD to Modem */
    ULONG vendorId;		/* Vendor Id of the device */
    ULONG productId;		/* Product Id of the device  */
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG	
    DeviceName	device;		/* Name of device after mode switch */
#endif	
}SERIAL_DEVICE_CONFIG_INFO;

#if defined (SHIM_USB_MODEM_SUPPORT) || defined (SHIM_CONFIG_RS232_SUPPORTED)

#define USB_CONFIG_FILE_NAME	    "/NDS/config/usb.cfg"

#define SERIAL_HELPER_DEVICE_PRIORITY   USB_HOTPLUG_HELPER_DEVICE_PRIORITY


HDI_STATUS SHIM_SerialGetNumberOfDevices(ULONG* numDevices);
HDI_STATUS SHIM_InitialiseSerialDevices(void);
HDI_STATUS SHIM_SerialGetDeviceInfoByNumber(ULONG deviceNumber, OSW_PNP_SERIAL_DEVICE_INFO* deviceInfo);
HDI_STATUS SHIM_SerialGetDeviceInfoByName(DeviceName device, OSW_PNP_SERIAL_DEVICE_INFO* deviceInfo);
HDI_STATUS SHIM_SerialOpenDevice(DeviceName device, int32_t *fd);
HDI_STATUS SHIM_SerialConfigureDevice(int32_t fd, OSW_PNP_SERIAL_DEVICE_CONFIG* serialConfig);
HDI_STATUS SHIM_SerialGetLines(int32_t fd, UBYTE* lines);
HDI_STATUS SHIM_SerialSetLines(int32_t fd, UBYTE* lines);
HDI_STATUS SHIM_SerialCloseDevice(int32_t fd);
#endif /* SHIM_USB_MODEM_SUPPORT */

#endif
