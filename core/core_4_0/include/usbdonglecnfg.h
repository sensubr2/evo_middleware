/*****************************************************************************
*  Copyright (c) 2012  : CISCO Video Technology Pvt Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Video Technology Pvt Ltd.
*  Without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Usb dongle configuration
*  File Name           : usbdonglecnfg.h
*  Author              : Goutam Hegde
*  Originated          : 05 Dec 2013
*
*  Description         : Usb dongle configuration.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef USBDONGLECNFG_H
#define USBDONGLECNFG_H

#define USB_DONGLE_CFG_SECTION_MAX_SIZE 25
#define INVALID_PRIORITY_VALUE 0xFF
#define MAX_SIZE_OF_USB_DONGLE_NAME 50

#ifdef CORE_CONFIG_MAX_NUMBER_OF_DONGLE_DIAL_INFO
#define MAX_NUMBER_OF_DONGLE_DIAL_INFO CORE_CONFIG_MAX_NUMBER_OF_DONGLE_DIAL_INFO
#else
#define MAX_NUMBER_OF_DONGLE_DIAL_INFO (2)
#endif

#define USB_DONGLE_CONFIG_FILE "usb_dongle.cfg"

/* module for num of devices supported */
#define USB_DONGLE_GENERAL_INFO "USB_DONGLE_GENERAL_INFORMATIONS"

#define NUM_OF_USB_DONGLE "NUM_OF_USB_DONGLE_SUPPORTED"
#define NUM_OF_DIAL_INFO "NUM_OF_DIAL_INFO_DEFINED"

/* module for usb dongle number */
#define USB_DONGLE_CFG_DONGLE               "USB_DONGLE_"
#define USB_DONGLE_CFG_VENDOR_ID            "VENDOR_ID"
#define USB_DONGLE_CFG_PRODUCT_ID           "PRODUCT_ID"
#define USB_DONGLE_CFG_DIAL_INFO_INDEX      "DIAL_INFO_INDEX"
#define USB_DONGLE_CFG_PRIORITY             "DONGLE_PRIORITY"
#define USB_DONGLE_CFG_DEFINED_STRING       "DONGLE_STRING"

/* module for modem dial info */
#define USB_DONGLE_CFG_DIAL_INFO            "MODEM_DIAL_INFO_"

#define USB_DONGLE_CFG_APN                "APN"
#define USB_DONGLE_CFG_DIAL_UP_NUMBER     "DIAL_UP_NUMBER"
#define USB_DONGLE_CFG_USER_NAME          "USER_NAME"
#define USB_DONGLE_CFG_PASSWORD           "PASSWORD"

typedef struct _USB_DONGLE_CFG
{
    ULONG vendor_id;
    ULONG product_id;
    UBYTE dial_info_index;
    ULONG priority;
    UBYTE usb_dongle_name[MAX_SIZE_OF_USB_DONGLE_NAME];
}USB_DONGLE_CFG;

void USBDongleCnfg_InitialiseUsbDongleInfo(void);

void USBDongleCnfg_ReadUsBDongleConfiguration(void);

STATUS USBDongleCnfg_SelectUsbDongleForRPConfig(UBYTE *dev_name, USB_DONGLE_CFG *usb_dongle_config_info);

#ifdef ENABLE_MULTIPLE_USB_DONGLES_INFO_FROM_OCT
void USBDongleCnfg_ReadUsBDongleConfigurationFromOCT(UBYTE *section, USHORT *bits_processed);
#endif

STATUS USBDongleCnfg_GetDialInfo(UBYTE dial_info_indx, USB_GSM_CFG *gsm_cfg_info);

#endif

