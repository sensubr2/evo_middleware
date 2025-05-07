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
*  File Name           : trusbdonglecnfg.c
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

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"

/*HDI Includes */
#include "hdicore.h"
#include "hditype.h"

#include "system_common.h"
#include "systemconfig.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apidev.h"

/* Intermodule includes */
#include "coredbg.h"
#include "ipevent.h"
#include "usbdonglecnfg.h"
#include "enqutils.h"


#define MIN(a,b)((a) < (b) ? (a) : (b))

#define FORMAT_STRING_LEN (7)

/* static variables */

void PrintUSBDongleCfg(void);

static USB_GSM_CFG f_usb_dongle_dial_info[MAX_NUMBER_OF_DONGLE_DIAL_INFO];
static USB_DONGLE_CFG f_usb_dongle_config_info[MAX_NUMBER_OF_PNP_NW_DEVICES];
static ULONG f_num_of_dongles = 0;
static ULONG f_num_of_dial_info = 0;

#ifdef ENABLE_MULTIPLE_USB_DONGLES_INFO_FROM_OCT
static UBYTE RetrieveConfigStringFromBuffer(UBYTE *section, USHORT *bits_processed, UBYTE *config_string);
#endif

extern STATUS CoreGetPnPDeviceInfoByVendorAndProductId(ULONG vendor_id, ULONG product_id,
                                                       PNP_DEVICE_INFO_EX *pnp_dev_info);

/******************************************************************************
 *
 *  Function Name : USBDongleCnfg_InitialiseUsbDongleInfo
 *  Description   : This function will initialise the global f_usb_dongle_config_info
 *                  This will be getting called in IP_TASK on boot up.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void USBDongleCnfg_InitialiseUsbDongleInfo(void)
{
    UBYTE run = 0;
    STATUS status = NOT_OK;

    memset(f_usb_dongle_config_info,0x0,sizeof(f_usb_dongle_config_info));
    for(run = 0; run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
    {
        f_usb_dongle_config_info[run].priority = INVALID_PRIORITY_VALUE;
    }

    status = (STATUS)SYSTEMCONFIG_Init();

    TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "USBDongleCnfg_InitialiseUsbDongleInfo",
               "SYSTEMCONFIG_Init status = %d", status));
}

/******************************************************************************
 *
 *  Function Name : USBDongleCnfg_SelectUsbDongleForRPConfig
 *  Description   : This function will initialise the global f_usb_dongle_config_info
 *                  This will be getting called in IP_TASK on boot up.
 *
 *  Input Params  : priority - priority order of usb dongle
 *  Output Params : config_array_index - index to f_usb_dongle_config_info array
 *  Changes       : none
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS USBDongleCnfg_SelectUsbDongleForRPConfig(UBYTE *dev_name, USB_DONGLE_CFG *usb_dongle_config_info)
{
    STATUS status     = NOT_OK;
    PNP_DEVICE_INFO_EX pnp_dev_info;
    PNP_NETWORK_DEVICE_INFO *pnp_network_dev_info = NULL;
    UBYTE run = 0;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "USBDongleCnfg_SelectUsbDongleForRPConfig", "entry"));

    for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
    {
        /* memset pnp_dev_info */
        memset(&pnp_dev_info, 0, sizeof(PNP_DEVICE_INFO_EX));
        /* get an instatnce of gpnp_device_info by vendor id and product id */
        status = CoreGetPnPDeviceInfoByVendorAndProductId(
                                    f_usb_dongle_config_info[run].vendor_id,
                                    f_usb_dongle_config_info[run].product_id,
                                    &pnp_dev_info);

        if(OK == status)
        {
            /* get an instatnce of f_pnp_network_dev_info by device name */
            status = PnPNetworkDevice_GetInfoByDevName(&pnp_network_dev_info,
                                  pnp_dev_info.device_info.usb_device_info.device_name);

            if(OK == status)
            {
                /* Check whether device is available or not */
                if(PNP_NW_DEV_PLUGGED == pnp_network_dev_info->pnp_event)
                {
                    /* highest priority usb dongle is selected
                     * Set is_device_in_use flag also
                     */
                    pnp_network_dev_info->is_dongle_in_use = TRUE;
                    memcpy(usb_dongle_config_info,
                           &f_usb_dongle_config_info[run],
                           sizeof(USB_DONGLE_CFG));
                    memcpy(dev_name, &pnp_dev_info.device_info.usb_device_info.device_name,MAX_LENGTH_DEVICE_NAME);
                    break;
                }
                else
                {
                    status = NOT_OK;
                    TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "USBDongleCnfg_SelectUsbDongleForRPConfig",
                               "Device is not attached so check for next if any"));
                }
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "USBDongleCnfg_SelectUsbDongleForRPConfig",
                           "PnPNetworkDevice_GetInfoByDevName failed status = %d", status));
            }
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "USBDongleCnfg_SelectUsbDongleForRPConfig",
                       "CoreGetPnPDeviceInfoByVendorAndProductId failed status = %d", status));
        }
    }
    TRECK_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
               "USBDongleCnfg_SelectUsbDongleForRPConfig", "exit status = %d", status));

    return status;
}

/******************************************************************************
 *
 *  Function Name : USBDongleCnfg_ReadUsBDongleConfiguration
 *  Description   : This function will read the usb dongle configuration from
 *                  usb_dongle.cfg file
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
void USBDongleCnfg_ReadUsBDongleConfiguration(void)
{
    SYSTEMCONFIG_HANDLE config_handle   = SYSTEMCONFIG_HANDLE_INVALID;
    ULONG conf_str_len                  = GSM_CONFIG_STRING_MAXSIZE;
    UBYTE run                           = 0;
    UBYTE usb_dongle_section[USB_DONGLE_CFG_SECTION_MAX_SIZE];

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "USBDongleCnfg_ReadUsBDongleConfiguration", "entry"));
    do
    {
        /* Open usb_config file */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(
                                           USB_DONGLE_CONFIG_FILE,
                                           &config_handle))
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "USBDongleCnfg_ReadUsBDongleConfiguration", "open config file Failed"));
            break;
        }

        /* Read config value for USB_DONGLE_GENERAL_INFO */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                            config_handle,
                                            USB_DONGLE_GENERAL_INFO,
                                            NUM_OF_USB_DONGLE,
                                            (uint32_t *)&f_num_of_dongles))
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "USBDongleCnfg_ReadUsBDongleConfiguration", "Failed to get NUM_OF_USB_DONGLE"));
            break;
        }

        if(MAX_NUMBER_OF_PNP_NW_DEVICES < f_num_of_dongles)
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "USBDongleCnfg_ReadUsBDongleConfiguration",
                       "Number of device mentioned in config is more than supported"));
            f_num_of_dongles = MAX_NUMBER_OF_PNP_NW_DEVICES;
        }

        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "USBDongleCnfg_ReadUsBDongleConfiguration", "f_num_of_dongles = %d", f_num_of_dongles));

        /* Read config value for USB_DONGLE_GENERAL_INFO */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                            config_handle,
                                            USB_DONGLE_GENERAL_INFO,
                                            NUM_OF_DIAL_INFO,
                                            (uint32_t *)&f_num_of_dial_info))
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "USBDongleCnfg_ReadUsBDongleConfiguration", "Failed to get NUM_OF_DIAL_INFO"));
            break;
        }

        if(MAX_NUMBER_OF_DONGLE_DIAL_INFO < f_num_of_dial_info)
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "USBDongleCnfg_ReadUsBDongleConfiguration",
                       "Number of dial info mentioned in config is more than supported"));
            f_num_of_dial_info = MAX_NUMBER_OF_DONGLE_DIAL_INFO;
        }

        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "USBDongleCnfg_ReadUsBDongleConfiguration", "f_num_of_dial_info = %d", f_num_of_dial_info));

        for(run = 0; run < f_num_of_dongles; run++)
        {
            memset(usb_dongle_section,0x0,sizeof(usb_dongle_section));
            sprintf((char *)usb_dongle_section,"%s%d",USB_DONGLE_CFG_DONGLE,run);

            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "USBDongleCnfg_ReadUsBDongleConfiguration", "usb_dongle_section = %s", usb_dongle_section));

            /* Read config value for USB_DONGLE_CFG_VENDOR_ID */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_VENDOR_ID,
                                                (uint32_t *)&f_usb_dongle_config_info[run].vendor_id))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_VENDOR_ID run[%d]",run));
            }

            /* Read config value for USB_DONGLE_CFG_PRODUCT_ID */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_PRODUCT_ID,
                                                (uint32_t *)&f_usb_dongle_config_info[run].product_id))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_PRODUCT_ID Failed"));
            }

            /* Read config value for USB_DONGLE_CFG_PRIORITY */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_PRIORITY,
                                                (uint32_t *)&f_usb_dongle_config_info[run].priority))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_PRIORITY Failed"));
            }

            /* Read config value for USB_DONGLE_CFG_DIAL_INFO_INDEX */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_DIAL_INFO_INDEX,
                                                (uint32_t *)&f_usb_dongle_config_info[run].dial_info_index))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_DIAL_INFO_INDEX Failed"));
            }

            conf_str_len = MAX_SIZE_OF_USB_DONGLE_NAME;
            /* Read config value for USB_DONGLE_CFG_DEFINED_STRING */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_DEFINED_STRING,
                                                (uint32_t *)&conf_str_len,
                                                (char *)f_usb_dongle_config_info[run].usb_dongle_name))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_DEFINED_STRING Failed"));
            }
        }

        for(run = 0; run < f_num_of_dial_info; run++)
        {
            memset(usb_dongle_section,0x0,sizeof(usb_dongle_section));
            sprintf((char *)usb_dongle_section,"%s%d",USB_DONGLE_CFG_DIAL_INFO,run);

            conf_str_len = GSM_CONFIG_STRING_MAXSIZE;
            /* Read config value for USB_DONGLE_CFG_APN */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_APN,
                                                (uint32_t *)&conf_str_len,
                                                (char *)f_usb_dongle_dial_info[run].config_array[USB_GSM_APN].config_string))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_APN Failed"));
            }
            else
            {
                f_usb_dongle_dial_info[run].config_array[USB_GSM_APN].config_type   = USB_GSM_APN;
                f_usb_dongle_dial_info[run].config_array[USB_GSM_APN].config_length = conf_str_len;
            }

            /* Read config value for USB_DONGLE_CFG_USER_NAME */
            conf_str_len = GSM_CONFIG_STRING_MAXSIZE;
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_USER_NAME,
                                                (uint32_t *)&conf_str_len,
                                                (char *)f_usb_dongle_dial_info[run].config_array[USB_GSM_USERNAME].config_string))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_USER_NAME Failed"));
            }
            else
            {
                f_usb_dongle_dial_info[run].config_array[USB_GSM_USERNAME].config_type = USB_GSM_USERNAME;
                f_usb_dongle_dial_info[run].config_array[USB_GSM_USERNAME].config_length = conf_str_len;
            }

            /* Read config value for USB_DONGLE_CFG_PASSWORD */
            conf_str_len = GSM_CONFIG_STRING_MAXSIZE;
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_PASSWORD,
                                                (uint32_t *)&conf_str_len,
                                                (char *)f_usb_dongle_dial_info[run].config_array[USB_GSM_PASSWORD].config_string))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_PASSWORD Failed"));
            }
            else
            {
                f_usb_dongle_dial_info[run].config_array[USB_GSM_PASSWORD].config_type = USB_GSM_PASSWORD;
                f_usb_dongle_dial_info[run].config_array[USB_GSM_PASSWORD].config_length = conf_str_len;
            }

            /* Read config value for USB_DONGLE_DIAL_UP_NUMBER */
            conf_str_len = GSM_CONFIG_STRING_MAXSIZE;
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                config_handle,
                                                (const char *)usb_dongle_section,
                                                USB_DONGLE_CFG_DIAL_UP_NUMBER,
                                                (uint32_t *)&conf_str_len,
                                                (char *)f_usb_dongle_dial_info[run].config_array[USB_GSM_DIAL_STRING].config_string))
            {
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "USBDongleCnfg_ReadUsBDongleConfiguration", "Reading USB_DONGLE_CFG_DIAL_UP_NUMBER Failed"));
            }
            else
            {
                f_usb_dongle_dial_info[run].config_array[USB_GSM_DIAL_STRING].config_type = USB_GSM_DIAL_STRING;
                f_usb_dongle_dial_info[run].config_array[USB_GSM_DIAL_STRING].config_length = conf_str_len;
            }
        }

    }while(FALSE);

    if(SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {
        (void)SYSTEMCONFIG_CloseFile(config_handle);
    }
}

#ifdef ENABLE_MULTIPLE_USB_DONGLES_INFO_FROM_OCT
static UBYTE RetrieveConfigStringFromBuffer(UBYTE *section, USHORT *bytes_processed, UBYTE *config_string)
{
    UBYTE in_config_len = 0;
    UBYTE config_len = 0;

    memset(config_string, 0x0, GSM_CONFIG_STRING_MAXSIZE);

    /* Retrieve length of string from section */
    sscanf((char *)(section + *bytes_processed), "%2hhx", &in_config_len);
    *bytes_processed += 2;

    config_len = MIN(in_config_len, GSM_CONFIG_STRING_MAXSIZE - 1);

    memcpy(config_string, section + *bytes_processed, config_len);
    *bytes_processed += config_len;

    /* advance bits_processed for extra information */
    if (in_config_len != config_len)
    {
        *bytes_processed += (in_config_len - config_len);
    }

    return config_len;
}

/******************************************************************************
 *
 *  Function Name : USBDongleCnfg_ReadUsBDongleConfigurationFromOCT
 *  Description   : This function will read the usb dongle configuration from
 *                  OCT table.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : Update the bits_processed
 *  Returns       : none
 *
 ******************************************************************************/
void USBDongleCnfg_ReadUsBDongleConfigurationFromOCT(UBYTE *section, USHORT *bits_processed)
{
    UBYTE loop_ctr = 0;
    UBYTE loop_var = 0;
    UBYTE format_string[FORMAT_STRING_LEN] = {0};
    UBYTE vendor_id_len = 0;
    UBYTE product_id_len = 0;
    UBYTE num_of_dial_info = 0;
    UBYTE temp_length = 0;
    UBYTE dialup_index = 0;
    UBYTE num_of_dongles = 0;
    USHORT bytes_processed = (*bits_processed /BITS_IN_BYTE);

    /* Clear the Dongle configuration parameters read from config file */
    memset(f_usb_dongle_config_info,0x0,sizeof(f_usb_dongle_config_info));
    for(loop_var = 0; loop_var < MAX_NUMBER_OF_PNP_NW_DEVICES; loop_var++)
    {
        f_usb_dongle_config_info[loop_var].priority = INVALID_PRIORITY_VALUE;
    }
    f_num_of_dial_info = 0;
    f_num_of_dongles = 0;
    memset(f_usb_dongle_dial_info,0x0,sizeof(f_usb_dongle_dial_info));

    /* Retrieve current payload number*/
    bytes_processed++;

    /* Retrieve last payload number*/
    bytes_processed++;

    /* Retrieve number of dialup details */
    sscanf((char *)(section + bytes_processed), "%2hhx", &num_of_dial_info);
    bytes_processed += 2;

    f_num_of_dial_info = MIN(num_of_dial_info, MAX_NUMBER_OF_DONGLE_DIAL_INFO);

    for (loop_ctr = 0; loop_ctr < num_of_dial_info; loop_ctr++)
    {
        /* Retrieve dialup_index */
        sscanf((char *)(section + bytes_processed), "%2hhx", &dialup_index);
        bytes_processed += 2;

        if (dialup_index < f_num_of_dial_info)
        {
            /* Set config type and config_length for APN */
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_APN].config_type   = USB_GSM_APN;

            /* Retrieve APN config string */
            temp_length = RetrieveConfigStringFromBuffer(section, &bytes_processed, f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_APN].config_string);
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_APN].config_length = temp_length;

            /* Set config type and config_length for DIAL_STRING */
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_DIAL_STRING].config_type   = USB_GSM_DIAL_STRING;

            /* Retrieve DIAl config string */
            temp_length = RetrieveConfigStringFromBuffer(section, &bytes_processed, f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_DIAL_STRING].config_string);
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_DIAL_STRING].config_length = temp_length;

            /* Set config type and config_length for USERNAME */
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_USERNAME].config_type   = USB_GSM_USERNAME;

            /* Retrieve USERNAME config string */
            temp_length = RetrieveConfigStringFromBuffer(section, &bytes_processed, f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_USERNAME].config_string);
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_USERNAME].config_length = temp_length;

            /* Set config type and config_length for PASSWORD */
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_PASSWORD].config_type   = USB_GSM_PASSWORD;

            /* Retrieve PASSWORD config string */
            temp_length = RetrieveConfigStringFromBuffer(section, &bytes_processed, f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_PASSWORD].config_string);
            f_usb_dongle_dial_info[dialup_index].config_array[USB_GSM_PASSWORD].config_length = temp_length;

        }
        /* Skip extra information */
        else
        {
            for (loop_var = USB_GSM_APN; loop_var <= USB_GSM_DIAL_STRING; loop_var++)
            {
                /* Retrieve length of config string */
                sscanf((char *)(section + bytes_processed), "%2hhx", &temp_length);
                bytes_processed += 2;

                /* advance bytes_processed */
                bytes_processed += temp_length ;
            }
        }
    }

    /* Retrieve num of mapping details which is same as num_of_dongles. */
    sscanf((char *)(section + bytes_processed), "%2hhx", &num_of_dongles);
    bytes_processed += 2;

    f_num_of_dongles = MIN(num_of_dongles, MAX_NUMBER_OF_PNP_NW_DEVICES);

    for (loop_ctr = 0; loop_ctr < num_of_dongles; loop_ctr++)
    {
        if (loop_ctr < f_num_of_dongles)
        {
            memset(format_string, 0x0, FORMAT_STRING_LEN);

            /* Retrieve vendor_id string length */
            sscanf((char *)(section + bytes_processed), "%1hhx", &vendor_id_len);
            bytes_processed += 1;

            /* Retrieve vendor_id string */
            sprintf((char *)format_string,"%%%dx",vendor_id_len);
            sscanf((char *)(section + bytes_processed), (char *)format_string, &f_usb_dongle_config_info[loop_ctr].vendor_id);
            bytes_processed += vendor_id_len;

            memset(format_string, 0x0, FORMAT_STRING_LEN);

            /* Retrieve product_id string length */
            sscanf((char *)(section + bytes_processed), "%1hhx", &product_id_len);
            bytes_processed += 1;

            /* Retrieve product_id string */
            sprintf((char *)format_string, "%%%dx", product_id_len);
            sscanf((char *)(section + bytes_processed), (char *)format_string, &f_usb_dongle_config_info[loop_ctr].product_id);
            bytes_processed += product_id_len;

            /* Retrieve dialup definition index */
            sscanf((char *)(section + bytes_processed), "%2hhx", &f_usb_dongle_config_info[loop_ctr].dial_info_index);
            bytes_processed += 2;
        }
        /* skip extra info */
        else
        {
            /* Loop is made to run twice to skip vendor_id and product_id */
            for (loop_var = 0; loop_var < 2; loop_var++)
            {
                /* if loop_var = 0, Retrieve vendor_id string length, else retrieve product_id string length */
                sscanf((char *)(section + bytes_processed), "%1hhx", &temp_length);
                bytes_processed += 1;

                /* advance bytes_processed */
                bytes_processed += temp_length;
            }

            /* advance bytes_processed for  dialup_definition_index */
            bytes_processed += 2;
        }
    }
    *bits_processed += (bytes_processed * BITS_IN_BYTE);
}
#endif /* ENABLE_MULTIPLE_USB_DONGLES_INFO_FROM_OCT */

/******************************************************************************
 *
 *  Function Name : USBDongleCnfg_GetDialInfo
 *  Description   : This function provides the dial info for a particular index
 *
 *  Input Params  : dial_info_indx - index to the f_usb_dongle_dial_info array
 *  Output Params : gsm_cfg_info   - dial config informations
 *  Changes       : none
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS USBDongleCnfg_GetDialInfo(UBYTE dial_info_indx, USB_GSM_CFG *gsm_cfg_info)
{
    STATUS status = NOT_OK;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "USBDongleCnfg_GetDialInfo", "dial_info_indx = %d", dial_info_indx));

    if(f_num_of_dial_info > dial_info_indx)
    {
        memcpy(gsm_cfg_info, &f_usb_dongle_dial_info[dial_info_indx], sizeof(USB_GSM_CFG));
        status = OK;
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "USBDongleCnfg_GetDialInfo", "INVALID INDEX"));
    }
    return status;
}


