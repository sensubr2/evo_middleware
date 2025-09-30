/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Peripherals
*  Task/Module Name    : SP Peripherals Devices
*  File Name           : vwss_sp_peripherals.h
*  Author              : Sourav Dutta
*  Originated          : 20-Jan-2017
*
*  Description         : This file provides the interfaces to interact
*                        with Peripheral Devices module
*
******************************************************************************/

#ifndef VWSS_SP_PERIPHERALS_H_
#define VWSS_SP_PERIPHERALS_H_

#define MAX_SMART_CARD_STATUS          (7)
#define IS_CONTAINS_WITH(src, str)      (strstr(src, str) != NULL)

#define SP_DEVICES_PERIPHERALS                         "peripherals"
#define SP_DEVICES_PERIPHERAL_USB                      "pUsb"
#define SP_DEVICES_USB                                 "usbDevices"
#define SP_DEVICES_PERIPHERAL_SC                       "pSC"
#define SP_DEVICES_SC                                  "smartCard"
#define SP_DEVICES_ID                                  "id"
#define SP_DEVICES_PERIPHERAL_TYPE                     "peripheralType"
#define SP_DEVICES_IS_CONNECTED                        "isConnected"
#define SP_DEVICES_USB_STR                             "usb"
#define SP_DEVICES_SC_STR                              "smartcard"
#define SP_DEVICES_COUNT                               "count"
#define SP_DEVICES_TOTAL                               "total"
#define SP_DEVICES_TEMPLATED                           "templated"
#define SP_DEVICES_LOCATORS                            "locators"
#define SP_DEVICES_LOCATORS_START                      "start"
#define SP_DEVICES_LOCATORS_END                        "end"
#define SP_DEVICES_USB_DEVICE_TYPE                     "usbDeviceType"
#define SP_DEVICES_PARTITIONS                          "partitions"
#define SP_DEVICES_FILE_SYSTEM_TYPE                    "fileSystemType"
#define SP_DEVICES_PARTITIONS_ROOT_DIR                 "rootDir"
#define SP_DEVICES_PARTITIONS_ROOT                     "root"
#define SP_DEVICES_PARTITION_ID                        "partitionId"
#define SP_DEVICE_NAME_STORAGE                         "storage"
#define SP_DEVICE_NAME_WIFI                            "wifi"
#define SP_DEVICE_NAME_CDC                             "CDC"
#define SP_DEVICE_NAME_HID                             "HID"
#define SP_DEVICE_NAME_SOUND                           "sound"
#define SP_DEVICE_NAME_UNKNOWN                         "UNKNOWN"
#define SP_DEVICE_WIFI_CONNECTED_AP                    "connectedAP"
#define SP_DEVICE_WIFI_SIGNAL_STRENGTH                 "signalStrength"
#define SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE          "encryptionType"
#define SP_DEVICE_STORAGE_PARTITION_TYPE               "partitionType"
#define SP_DEVICE_STORAGE_DEVICE_CAPACITY              "deviceCapacity"
#define SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE_WEP      "WEP"
#define SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE_WPA      "WPA"
#define SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE_WPA2     "WPA2"
#define SP_DEVICE_STORAGE_PARTITION_TYPE_XTVFS         "XTVFS"
#define SP_DEVICE_STORAGE_PARTITION_TYPE_EXT2          "EXT2"
#define SP_DEVICE_STORAGE_PARTITION_TYPE_EXT3          "EXT3"
#define SP_DEVICE_STORAGE_PARTITION_TYPE_FAT16         "FAT16"
#define SP_DEVICE_STORAGE_PARTITION_TYPE_FAT32         "FAT32"
#define SP_DEVICES_CAM_SLOTS                           "camSlots"

/* Card Info */
#define SP_DEVICES_PERIPHERAL_SC_CARD_ID                "cardId"
#define SP_DEVICES_PERIPHERAL_SC_SUBSCRIBER_ID          "subscriberId"
#define SP_DEVICES_PERIPHERAL_SC_CARD_CHECK_DIGIT       "cardCheckDigit"
#define SP_DEVICES_PERIPHERAL_SC_CARD_TYPE              "cardType"
#define SP_DEVICES_PERIPHERAL_SC_IS_AUTHORISED          "isAuthorised"
#define SP_DEVICES_PERIPHERAL_SC_IS_PAIRED              "isPaired"
#define SP_DEVICES_PERIPHERAL_SC_PERSONAL_BITS          "personalBits"
#define SP_DEVICES_PERIPHERAL_SC_CARD_STATUS            "cardStatus"
#define SP_DEVICES_PERIPHERAL_SC_MESSAGE_TYPE           "messageType"
#define SP_DEVICES_PERIPHERAL_SC_IS_ACTIVATED           "isActivated"

/* CAM SLOT Info */
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_IS_ENABLED           "isEnabled"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_IS_NDS_CAM           "isNDSCam"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_CAM_STATUS           "camStatus"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_DESCRIPTION          "description"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_INSERTION     "inserted"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_EXTRACTION    "removed"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_INITIALISING  "initialised"
#define SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_UNKNOWN       "UNKNOWN"

#define NO_OF_BYTES_IN_KBYTES                       (1024)

#ifdef PATH_MAX
    #define MAX_PATH_LENGTH                 PATH_MAX /*Defined as a preprocessor macro in:include/uapi/linux/limits.h as 4096 */
#else
    #define MAX_PATH_LENGTH                 (4096)
#endif

typedef enum _SP_PERIPHERALS_REQUEST_TYPE_
{
    SP_PERIPHERALS_REQ_TYPE_INVALID                 = 0x0,
    SP_PERIPHERALS_REQ_TYPE_PERIPHERALS             = 0x1,
    SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_USB          = 0x2,
    SP_PERIPHERALS_REQ_TYPE_USB_DEVICES             = 0x3,
    SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_SC           = 0x4,
    SP_PERIPHERALS_REQ_TYPE_SC_DEVICES              = 0x5,
    SP_PERIPHERALS_REQ_TYPE_USB_DEVICE              = 0x6,
    SP_PERIPHERALS_REQ_TYPE_USB_PARTITIONS          = 0x7,
    SP_PERIPHERALS_REQ_TYPE_USB_PARTITION           = 0x8,
    SP_PERIPHERALS_REQ_TYPE_USB_CONTENT             = 0x9,
    SP_PERIPHERALS_REQ_TYPE_CAM_SLOTS               = 0xA,

    SP_PERIPHERALS_REQ_TYPE_LAST_VALUE              = 0xFFFF
} SP_PERIPHERALS_REQUEST_TYPE;

typedef struct _SP_PERIPHERALS_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS          *request_params;
    VWS_JSON_Context_t              json_resp;
    SP_PERIPHERALS_REQUEST_TYPE     peripherals_req_type;
    SYSTEM_STATUS                   status;
    UBYTE                           peripheral_device_id[MAX_DEVICE_LENGTH];
    UBYTE                           usb_device_id;
    UBYTE                           usb_device_partition_id;
} SP_PERIPHERALS_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_Peripherals_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process Peripherals requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Peripherals_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : VWSS_SP_Peripherals_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - SP_PERIPHERALS_CONTEXT
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Peripherals_ExecReqAndFrameJSONResp(SP_PERIPHERALS_CONTEXT *ctx);

#endif /*VWSS_SP_PERIPHERALS_H_*/

