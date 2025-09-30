/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Peripherals API implementation
*  Task/Module Name    : SP Peripherals Devices
*  File Name           : vwss_sp_peripherals_resp.c
*  Author              : Sourav Dutta
*  Originated          : 24-Jan-2017
*
*  Description         : This file provides the peripherals response
*
******************************************************************************/
/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "device.h"
#include<stdlib.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_json.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apidev.h"
#include "apisienq.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "apicaci.h"

/*NVRAM Includes*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "transportstream.h"
#include "appbase.h"
#include "diagnostics.h"
#include "parental.h"
#include "videoguard.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#include "cam.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vws_mem.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vws_platform.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_peripherals.h"

/* DP Includes */
#include "dpa_json.h"
#include "dpa_json_usb_content_listing.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"


static char* smart_card_status[MAX_SMART_CARD_STATUS] = {"Removed", "Ready", "Failure", "Invalid", "Closed", "In-transition", "Inserted"};

/*frame response for /peripherals*/
static SYSTEM_STATUS FramePeripheralsResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*frame response for /peripherals/pUsb*/
static SYSTEM_STATUS FramePeripheralsUSBResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*frame response for /peripherals/peripheralSmartCard*/
static SYSTEM_STATUS FramePeripheralsSCResponse(SP_PERIPHERALS_CONTEXT *ctx);
static SYSTEM_STATUS FramePeripheralsSmartcardDetailResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*frame response links*/
static SYSTEM_STATUS FrameLinksForResponse(SP_PERIPHERALS_CONTEXT *ctx, char *self_link, char *device_link, char *device_link_name);
/*frame response for /peripherals/pUsb/usbDevices*/
static SYSTEM_STATUS FrameUSBDeviceListResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*frame response for /peripherals/pUsb/usbDevices/<deviceId>/partitions*/
static SYSTEM_STATUS FrameUSBDevicePartitionListResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*get device name from device type*/
static SYSTEM_STATUS GetDeviceNameFromDeviceType(USHORT deviceType, char *deviceName);
/*frame response for /peripherals/pUsb/usbDevices/<deviceId>*/
static SYSTEM_STATUS FrameUSBDeviceResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*frame response for properties of usb device*/
static SYSTEM_STATUS FrameUSBDevicePropertiesResponse(SP_PERIPHERALS_CONTEXT *ctx, PNP_DEVICE_INFO_EX     * pnp_device_info);
/*frame response for each usb device*/
static SYSTEM_STATUS FrameUSBDeviceResponseFromId(SP_PERIPHERALS_CONTEXT *ctx, PNP_DEVICE_INFO_EX     * pnp_device_info);
/*frame response for each USB root */
static SYSTEM_STATUS FramePeripheralsUSBContentResponse(SP_PERIPHERALS_CONTEXT *ctx);
/*frame response for each USB partition*/
static SYSTEM_STATUS FrameUSBDevicePartitionResponseFromId(SP_PERIPHERALS_CONTEXT *ctx);
/* Validate usb device id */
static SYSTEM_STATUS ValidateUSBDevice(SP_PERIPHERALS_CONTEXT *ctx,
                                              PNP_DEVICE_INFO_EX *pnp_device_info,
                                              USHORT *device_index);
#ifdef FEATURE_CAM
/*frame response for /peripherals/camSlots*/
static SYSTEM_STATUS FrameCAMSlotsDeviceListResponse(SP_PERIPHERALS_CONTEXT *ctx);
static SYSTEM_STATUS FrameCAMSlotDeviceResponse(SP_PERIPHERALS_CONTEXT *ctx, CAM_INFO *cam_info);

#endif

SYSTEM_STATUS VWSS_SP_Peripherals_ExecReqAndFrameJSONResp(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("invalid request params"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_INVALID)
    {
        VWSS_LOG_ERROR(("invalid request type"));
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        goto Exit;
    }

    switch (ctx->peripherals_req_type)
    {
    case SP_PERIPHERALS_REQ_TYPE_PERIPHERALS:
        status = FramePeripheralsResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_USB:
        status = FramePeripheralsUSBResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_USB_DEVICES:
        status = FrameUSBDeviceListResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_USB_DEVICE:
        status = FrameUSBDeviceResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_USB_PARTITIONS:
        status = FrameUSBDevicePartitionListResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_USB_PARTITION:
        status = FrameUSBDevicePartitionResponseFromId(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_SC:
        status = FramePeripheralsSCResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_SC_DEVICES:
        status = FramePeripheralsSmartcardDetailResponse(ctx);
        break;

    case SP_PERIPHERALS_REQ_TYPE_USB_CONTENT:
        status = FramePeripheralsUSBContentResponse(ctx);
        break;

#ifdef FEATURE_CAM
    case SP_PERIPHERALS_REQ_TYPE_CAM_SLOTS:
        status = FrameCAMSlotsDeviceListResponse(ctx);
        break;
#endif

    default:
        VWSS_LOG_ERROR(("invalid peripheral type %d", ctx->peripherals_req_type));
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ValidateUSBDevice(SP_PERIPHERALS_CONTEXT *ctx,
                                              PNP_DEVICE_INFO_EX *pnp_device_info,
                                              USHORT *device_idx)
{
    SYSTEM_STATUS                   status = VWSS_API_STATUS_ERROR;
    USHORT                          num_of_device = MAX_NUMBER_OF_PNPDEVICES;
    USHORT                          device_index;

    VWSS_LOG_FN_ENTRY();

    if (OK != APIGetPnPDeviceInfoList (pnp_device_info, &num_of_device, BUS_TYPE_USB, PNP_DEVICE_TYPE_ANY))
    {
        VWSS_LOG_ERROR(("APIGetPnPDeviceInfoList Failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!num_of_device)
    {
        VWSS_LOG_ERROR((" ERROR No USB device connected "));
        status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
        goto Exit;
    }

    for (device_index = 0; device_index < num_of_device; device_index++)
    {
        if (pnp_device_info[device_index].device_no == ctx->usb_device_id)
        {
            status = VWSS_API_STATUS_OK;
            *device_idx = device_index;
            break;
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FrameUSBDeviceResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS                   status = VWSS_API_STATUS_URI_UNAVAILABLE;
    PNP_DEVICE_INFO_EX              pnp_device_info[MAX_NUMBER_OF_PNPDEVICES] = {{0}};
    USHORT                          device_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK(status = ValidateUSBDevice(ctx, pnp_device_info,
                                                                &device_index)))
    {
        status = FrameUSBDeviceResponseFromId(ctx, &pnp_device_info[device_index]);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FrameUSBDeviceResponseFromId(SP_PERIPHERALS_CONTEXT *ctx, PNP_DEVICE_INFO_EX     * pnp_device_info)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    char                        device_no_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    char                        device_name[VWS_TEMP_STRING_LENGTH_32B+1] = {0};
    char                        self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char                        partitions_link[VWS_TEMP_STRING_LENGTH_128B] = {0};

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter Failed"));
            break;
        }
        snprintf(device_no_str,VWS_TEMP_STRING_LENGTH_8B,"%d",pnp_device_info->device_no);
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_ID, device_no_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if ((OK == GetDeviceNameFromDeviceType(pnp_device_info->device_type, device_name)) &&
            !SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_USB_DEVICE_TYPE, device_name)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!(SYSTEM_STATUS_IS_OK(FrameUSBDevicePropertiesResponse(ctx, pnp_device_info))))
        {
            VWSS_LOG_ERROR(("FrameUSBDevicePropertiesResponse  Failed"));
        }

        if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_USB_DEVICES)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s",ctx->request_params->path ,device_no_str);
        }
        else if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_USB_DEVICE)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s",ctx->request_params->path);
        }

        switch (pnp_device_info->device_type)
        {
        case  PNP_DEVICE_MASS:
            snprintf(partitions_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s", self_link, SP_DEVICES_PARTITIONS);
            status = FrameLinksForResponse(ctx, self_link, partitions_link, SP_DEVICES_PARTITIONS);
            break;

        default :
            status = FrameLinksForResponse(ctx, self_link, NULL, NULL);
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while(0);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_CAM
static SYSTEM_STATUS FrameCAMSlotDeviceResponse(SP_PERIPHERALS_CONTEXT *ctx, CAM_INFO *cam_info)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    char            cam_slot_no_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    char            self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char            cam_status[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter Failed"));
            break;
        }
        snprintf(cam_slot_no_str,VWS_TEMP_STRING_LENGTH_8B,"id%d",cam_info->cam_slot);
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_ID, cam_slot_no_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_CAM_SLOT_IS_ENABLED, cam_info->enabled ? true : false)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_CAM_SLOT_IS_NDS_CAM, cam_info->is_NDS_CAM ? true : false)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
            break;
        }

        switch(cam_info->status)
        {
            case CAM_INSERTION:
                strcpy_s((char*)cam_status,VWS_TEMP_STRING_LENGTH_32B, SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_INSERTION);
                break;
            case CAM_EXTRACTION:
                strcpy_s((char*)cam_status,VWS_TEMP_STRING_LENGTH_32B, SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_EXTRACTION);
                break;
            case CAM_INITIALISING:
                strcpy_s((char*)cam_status,VWS_TEMP_STRING_LENGTH_32B, SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_INITIALISING);
                break;
            default :
                strcpy_s((char*)cam_status,VWS_TEMP_STRING_LENGTH_32B, SP_DEVICES_PERIPHERAL_CAM_SLOT_STATUS_UNKNOWN);
                break;
            }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_CAM_SLOT_CAM_STATUS, cam_status)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }


        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_CAM_SLOT_DESCRIPTION, cam_info->description)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif

static SYSTEM_STATUS FrameUSBDevicePartitionListResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    char                        self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char                        temp_str[VWS_TEMP_STRING_LENGTH_64B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON
        (&ctx->json_resp, SP_DEVICES_COUNT, (uint32_t)1)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed "));
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON
        (&ctx->json_resp, SP_DEVICES_TOTAL, (uint32_t)1)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed "));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_PARTITIONS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed"));
            break;
        }

        /*Loop through partitions List -  TBD.  Currently Supported USB with single partition*/
        ctx->usb_device_partition_id = 0;
        status = FrameUSBDevicePartitionResponseFromId(ctx);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed"));
            break;
        }

        snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s", ctx->request_params->path);

        if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, NULL, NULL)))
        {
            VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
            break;
        }
        /*locators in response - as less no of devices supported - start = 0 and end = total -1*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_LOCATORS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        snprintf(temp_str, VWS_TEMP_STRING_LENGTH_64B, "%u", 0);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_LOCATORS_START, temp_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        snprintf(temp_str, VWS_TEMP_STRING_LENGTH_64B, "%u", 0);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_LOCATORS_END, temp_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS FrameUSBDevicePartitionResponseFromId(SP_PERIPHERALS_CONTEXT *ctx)
{
    char                        self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char                        next_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    PNP_PARTITION_TYPE          partition_type = PNP_PARTITION_TYPE_NONE;
    char                        partition_name[VWS_TEMP_STRING_LENGTH_64B] = {0};
    STATUS                      api_status = ERROR;
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;

    VWSS_LOG_FN_ENTRY();

    do
    {


        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_ID, "0")))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        api_status = APIPnPGetDevicePartitionType (ctx->usb_device_id, &partition_type);

        if (OK == api_status)
        {
            switch (partition_type)
            {
            case PNP_PARTITION_TYPE_XTV:
                strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_XTVFS);
                break;
            case PNP_PARTITION_TYPE_EXT2:
                strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_EXT2);
                break;
            case PNP_PARTITION_TYPE_EXT3:
                strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_EXT3);
                break;
            case PNP_PARTITION_TYPE_FAT16:
                strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_FAT16);
                break;
            case PNP_PARTITION_TYPE_FAT32:
                strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_FAT32);
                break;
            default :
                strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_NAME_UNKNOWN);
                break;
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_FILE_SYSTEM_TYPE, partition_name)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                break;
            }
        }

        if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_USB_PARTITIONS)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%d", ctx->request_params->path,ctx->usb_device_partition_id);
            snprintf(next_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%d/%s", ctx->request_params->path,ctx->usb_device_partition_id,SP_DEVICES_PARTITIONS_ROOT);
        }
        else
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s", ctx->request_params->path);
            snprintf(next_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s", ctx->request_params->path,SP_DEVICES_PARTITIONS_ROOT);
        }

        if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, next_link, SP_DEVICES_PARTITIONS_ROOT_DIR)))
        {
            VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS FrameUSBDeviceListResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    PNP_DEVICE_INFO_EX          pnp_device_info[MAX_NUMBER_OF_PNPDEVICES] = {{0}};
    USHORT                      num_of_device = MAX_NUMBER_OF_PNPDEVICES;
    USHORT                      device_index = 0;
    char                        self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char                        temp_str[VWS_TEMP_STRING_LENGTH_64B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (OK != APIGetPnPDeviceInfoList (pnp_device_info, &num_of_device, BUS_TYPE_USB, PNP_DEVICE_TYPE_ANY))
        {
            VWSS_LOG_ERROR(("APIGetPnPDeviceInfoList Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!num_of_device)
        {
            VWSS_LOG_ERROR((" ERROR No USB device connected "));
            status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON
        (&ctx->json_resp, SP_DEVICES_COUNT, (uint32_t)num_of_device)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed "));
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON
        (&ctx->json_resp, SP_DEVICES_TOTAL, (uint32_t)num_of_device)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed "));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_USB)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed"));
            break;
        }
        for(device_index = 0; device_index < num_of_device; device_index++)
        {
            status = FrameUSBDeviceResponseFromId(ctx, &pnp_device_info[device_index]);
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed"));
            break;
        }

        snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s", ctx->request_params->path);

        if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, NULL, NULL)))
        {
            VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
            break;
        }
/*locators in response - as less no of devices supported - start = 0 and end = total -1*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_LOCATORS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        snprintf(temp_str, VWS_TEMP_STRING_LENGTH_64B, "%u", (num_of_device - num_of_device));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_LOCATORS_START, temp_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        snprintf(temp_str, VWS_TEMP_STRING_LENGTH_64B, "%u", (num_of_device - 1));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_LOCATORS_END, temp_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;

}

#ifdef FEATURE_CAM
static SYSTEM_STATUS FrameCAMSlotsDeviceListResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    CAM_LIST        cam_list = {0};
    CAM_INFO        cam_info = {0};
    char            self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char            temp_str[VWS_TEMP_STRING_LENGTH_64B] = {0};
    USHORT          cam_list_index  = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        /* Get CAM slot info from AppEngine */
        if ( (OK != ENGAPICAMGetCAMList(&cam_list) )||
            (cam_list.size <= 0))
        {
            VWSS_LOG_ERROR(("ENGAPICAMGetCAMList Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON
        (&ctx->json_resp, SP_DEVICES_COUNT, (uint32_t)cam_list.size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed "));
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON
        (&ctx->json_resp, SP_DEVICES_TOTAL, (uint32_t)cam_list.size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed "));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_CAM_SLOTS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed"));
            break;
        }

        /* based on the list fill the response array */
        for (cam_list_index=0;cam_list_index < cam_list.size;cam_list_index++)
        {
            memset_s(&cam_info, sizeof(CAM_INFO), 0, sizeof(CAM_INFO));
            cam_info.cam_slot = cam_list.cam_id_list[cam_list_index];

            if (OK != ENGAPICAMGetCAMInfo (&cam_info))
            {
                VWSS_LOG_ERROR(("ENGAPICAMGetCAMInfo Failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = FrameCAMSlotDeviceResponse(ctx, &cam_info)))
            {
                VWSS_LOG_ERROR(("FrameCAMSlotDeviceResponse Failed"));
                break;
            }
        }

        if(OK != ENGAPICAMDestroyCAMList())
        {
            VWSS_LOG_WARN(("ENGAPICAMDestroyCAMList Failed"));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed"));
            break;
        }

        /*start of _links*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_LINKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_PERIPHERALS)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s",ctx->request_params->path,SP_DEVICES_CAM_SLOTS);
        }
        else if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_CAM_SLOTS)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s",ctx->request_params->path);
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON (&ctx->json_resp, (const char *)JSON_FIELD_LINK_SELF,
                                        (const char*) self_link,
                                        (const char *)NULL, true)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON Failed"));
            break;
        }

        /*End of _links*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;

}
#endif

static SYSTEM_STATUS GetDeviceNameFromDeviceType(USHORT deviceType, char *deviceName)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    switch (deviceType)
    {
    case PNP_DEVICE_CDC:
        status = strcpy_s(deviceName, VWS_TEMP_STRING_LENGTH_32B + 1, SP_DEVICE_NAME_CDC);
        break;

    case PNP_DEVICE_MASS:
        status = strcpy_s(deviceName, VWS_TEMP_STRING_LENGTH_32B + 1, SP_DEVICE_NAME_STORAGE);
        break;

    case PNP_DEVICE_WIFI:
        status = strcpy_s(deviceName, VWS_TEMP_STRING_LENGTH_32B + 1, SP_DEVICE_NAME_WIFI);
        break;

    case PNP_DEVICE_HID:
        status = strcpy_s(deviceName, VWS_TEMP_STRING_LENGTH_32B + 1, SP_DEVICE_NAME_HID);
        break;

    case PNP_DEVICE_SOUND:
        status = strcpy_s(deviceName, VWS_TEMP_STRING_LENGTH_32B + 1, SP_DEVICE_NAME_SOUND);
        break;

    default:
        status = strcpy_s(deviceName, VWS_TEMP_STRING_LENGTH_32B + 1, SP_DEVICE_NAME_UNKNOWN);
        break;
    }

    return status;
}

static SYSTEM_STATUS FramePeripheralsResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    USHORT          total = 0;
    char            self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char            temp_str[VWS_TEMP_STRING_LENGTH_64B] = {0};

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_PERIPHERALS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed"));
            break;
        }

        if (SYSTEM_STATUS_IS_OK(status = FramePeripheralsUSBResponse(ctx)))
        {
            total++;
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
                break;
            }
        }
        else if (status != VWSS_API_STATUS_OK_BUT_NO_CONTENT)
        {
            VWSS_LOG_ERROR(("FramePeripheralsUSBResponse Failed"));
            break;
        }

        if (SYSTEM_STATUS_IS_OK(status = FramePeripheralsSCResponse(ctx)))
        {
            total++;
        }
        else if (status != VWSS_API_STATUS_OK_BUT_NO_CONTENT)
        {
            VWSS_LOG_ERROR(("FramePeripheralsSCResponse Failed"));
            break;
        }
#ifdef FEATURE_CAM
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (SYSTEM_STATUS_IS_OK(status = FrameCAMSlotsDeviceListResponse(ctx)))
        {
            total++;
        }
        else if (status != VWSS_API_STATUS_OK_BUT_NO_CONTENT)
        {
            VWSS_LOG_ERROR(("FrameCAMSlotsDeviceListResponse Failed"));
            break;
        }
#endif
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed"));
            break;
        }
        /*as less no of devices supported - count and total are same*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, SP_DEVICES_COUNT, (uint32_t)total)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, SP_DEVICES_TOTAL, (uint32_t)total)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
            break;
        }
        /*locators in response - as less no of devices supported - start = 0 and end = total -1*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, SP_DEVICES_LOCATORS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        snprintf(temp_str, VWS_TEMP_STRING_LENGTH_64B, "%u", (total - total));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_LOCATORS_START, temp_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        snprintf(temp_str, VWS_TEMP_STRING_LENGTH_64B, "%u", (total - 1));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_LOCATORS_END, temp_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
        /*_links in response*/
        snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s", ctx->request_params->path);

        if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, NULL, NULL)))
        {
            VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePeripheralsUSBResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    USHORT              num_of_device = MAX_NUMBER_OF_PNPDEVICES;
    PNP_DEVICE_INFO_EX  pnp_device_info[MAX_NUMBER_OF_PNPDEVICES] = {{0}};
    char                self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char                device_link[VWS_TEMP_STRING_LENGTH_128B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_ID, SP_DEVICES_PERIPHERAL_USB)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_TYPE, SP_DEVICES_USB_STR)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (OK != APIGetPnPDeviceInfoList (pnp_device_info,&num_of_device, BUS_TYPE_USB, PNP_DEVICE_TYPE_ANY))
        {
            VWSS_LOG_ERROR(("APIGetPnPDeviceInfoList Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_IS_CONNECTED, (num_of_device == 0?false:true))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
            break;
        }

        if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_PERIPHERALS)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s",  ctx->request_params->path, SP_DEVICES_PERIPHERAL_USB);
        }
        else if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_USB)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s",  ctx->request_params->path);
        }

        if (num_of_device)
        {
            snprintf(device_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s", self_link, SP_DEVICES_USB);

            if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, device_link, SP_DEVICES_USB)))
            {
                VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
                break;
            }
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, NULL, NULL)))
            {
                VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
                break;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePeripheralsUSBContentResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    PNP_DEVICE_INFO_EX  pnp_device_info[MAX_NUMBER_OF_PNPDEVICES] = {{0}};
    USHORT              device_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK(status = ValidateUSBDevice(ctx, pnp_device_info,
                                                                &device_index)))

    {
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetUSBContentList(
                        (DPA_JSON_REQUEST_PARAMS *)(ctx->request_params), &ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("DPA_JSON_GetUSBContentList Failed"));
        }

        status = VWSS_UTIL_MapDpToVwsApiStatus(status);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePeripheralsSCResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    UBYTE           card_status = 0xFF;
    DIAGNOSTICS_CA  ca_diag = {0};
    char            self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    char            device_link[VWS_TEMP_STRING_LENGTH_128B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_ID, SP_DEVICES_PERIPHERAL_SC)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_TYPE, SP_DEVICES_SC_STR)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
            break;
        }
        if(OK != ENGAPIVideoguardGetCardStatus(&card_status))
        {
            VWSS_LOG_ERROR(("ENGAPIVideoguardGetCardStatus failed !!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        else
        {
            if(OK != ENGAPIDiagnosticsGetCADiagnostics(&ca_diag))
            {
                VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCADiagnostics failed !!"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_IS_CONNECTED, (card_status == CA_CARD_REMOVED?false:true))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
            break;
        }

        if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_PERIPHERALS)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s",ctx->request_params->path,SP_DEVICES_PERIPHERAL_SC);
        }
        else if (ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_SC)
        {
            snprintf(self_link, VWS_TEMP_STRING_LENGTH_128B, "%s",ctx->request_params->path);
        }

        if (card_status != CA_CARD_REMOVED)
        {
            /* if the card id is less than 10-digit need to prefix 0's */
            snprintf(device_link, VWS_TEMP_STRING_LENGTH_128B, "%s/%s/%010lu", self_link, SP_DEVICES_SC, ca_diag.cardID);

            if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, device_link, SP_DEVICES_SC)))
            {
                VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
                break;
            }
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, self_link, NULL, NULL)))
            {
                VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
                break;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FramePeripheralsSmartcardDetailResponse(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    UBYTE           card_status = 0xFF;
    DIAGNOSTICS_CA  ca_diag = {0};
    UBYTE           self_link[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE           card_id_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE           subscriber_id_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE           check_digit_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    uint16_t        subscriber_id = 0;
    BOOLEAN         is_paired = FALSE;
    BOOLEAN         is_authorized = FALSE;
    uint16_t        indicator = 0;
    BOOLEAN         is_card_activated = FALSE;

    VWSS_LOG_FN_ENTRY();


    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_ID, SP_DEVICES_PERIPHERAL_SC)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
        goto Exit;
    }

    if (OK != ENGAPIVideoguardGetCardStatus(&card_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCardStatus failed !!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_CARD_STATUS, smart_card_status[card_status])))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
        goto Exit;
    }

    if (OK != ENGAPIDiagnosticsGetCADiagnostics(&ca_diag))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCADiagnostics failed !!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    /* if the card id is less than 10-digit need to prefix 0's */
    sprintf((char*)card_id_str, "%010lu", ca_diag.cardID);

    /*Validate card Id*/
    if (EOK == strcmp_s((char*)ctx->peripheral_device_id, MAX_DEVICE_LENGTH, (char*)card_id_str, (int*)&indicator) && (0 != indicator))
    {
        VWSS_LOG_ERROR(("Requested cardId is not valid.....!!"));
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_CARD_ID, (char*)card_id_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
        goto Exit;
    }

    subscriber_id = ENGAPIVideoguardGetSubscriberId();
    sprintf((char*)subscriber_id_str, "%u", subscriber_id);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_SUBSCRIBER_ID, (char*)subscriber_id_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
        goto Exit;
    }


    sprintf((char*)check_digit_str, "%X", ca_diag.cardIDCheckdigit);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_CARD_CHECK_DIGIT, (char*)check_digit_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
        goto Exit;
    }

    if (OK != ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetSmartCardPairedStatus failed !!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_IS_PAIRED, is_paired?true:false)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
        goto Exit;
    }

    if (OK != ENGAPIVideoguardGetCardAuthorisationStatus((UBYTE*)&is_authorized))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCardAuthorisationStatus failed !!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_IS_AUTHORISED, is_authorized?true:false)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
        goto Exit;
    }

    is_card_activated = ENGAPIVideoguardIsCardActivated();
    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, SP_DEVICES_PERIPHERAL_SC_IS_ACTIVATED, is_card_activated ? true : false)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
        goto Exit;
    }

    snprintf((char*)self_link, VWS_TEMP_STRING_LENGTH_128B, "%s",ctx->request_params->path);

   if (!SYSTEM_STATUS_IS_OK(status = FrameLinksForResponse(ctx, (char*)self_link, NULL, NULL)))
    {
         VWSS_LOG_ERROR(("FrameLinksForResponse Failed"));
         goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
        goto Exit;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FrameLinksForResponse(SP_PERIPHERALS_CONTEXT *ctx, char *self_link, char *device_link, char *device_link_name)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        /*start of _links*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_LINKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        /*add self link*/
        if (self_link)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp, JSON_FIELD_LINK_SELF, self_link, HTTP_REQ_GET, false)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
            }
        }

        /*add device link*/
        if (device_link)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp, device_link_name, device_link, HTTP_REQ_GET, false)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
        /*end of _links*/
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FrameUSBDevicePropertiesResponse(SP_PERIPHERALS_CONTEXT *ctx, PNP_DEVICE_INFO_EX     * pnp_device_info)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
    unsigned long long int      device_capacity = 0;
    unsigned long long int      sector_count = 0;
    PNP_PARTITION_TYPE          partition_type = PNP_PARTITION_TYPE_NONE;
    char                        partition_name[VWS_TEMP_STRING_LENGTH_64B] = {0};
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    WIFI_GET_PARAM              wifi_get_param = { 0 };
    WIFI_AP                     connected_ap_info = {{0}};
    WIFI_GET_AP_INFO_EX         wifi_ap_info = {{ 0 }};
    WIFI_AP_CREDENTIALS         wps_ap_credentials = {{{ 0 }}};
    char                        encryption_name[VWS_TEMP_STRING_LENGTH_64B] = {0};
#endif

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (pnp_device_info->device_type == PNP_DEVICE_MASS)
        {
            sector_count = pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_high;
            sector_count = sector_count << 32;
            sector_count = sector_count | pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_low;
            device_capacity = ( (pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_size) * sector_count);

            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_64Bits_Property_To_JSON(&ctx->json_resp, SP_DEVICE_STORAGE_DEVICE_CAPACITY,( device_capacity/NO_OF_BYTES_IN_KBYTES))))
            {
                VWSS_LOG_ERROR(("VWS_Format_64Bits_Property_To_JSON Failed"));
                break;
            }
            if (OK == APIPnPGetDevicePartitionType (pnp_device_info->device_no, &partition_type))
            {
                switch (partition_type)
                {
                    case PNP_PARTITION_TYPE_XTV:
                        strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_XTVFS);
                        break;
                    case PNP_PARTITION_TYPE_EXT2:
                        strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_EXT2);
                        break;
                    case PNP_PARTITION_TYPE_EXT3:
                        strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_EXT3);
                        break;
                    case PNP_PARTITION_TYPE_FAT16:
                        strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_FAT16);
                        break;
                    case PNP_PARTITION_TYPE_FAT32:
                        strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_STORAGE_PARTITION_TYPE_FAT32);
                        break;
                    default :
                        strcpy_s((char*)partition_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_NAME_UNKNOWN);
                        break;
                }
                if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICE_STORAGE_PARTITION_TYPE, partition_name)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                    break;
                }
            }
        }
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        else if (pnp_device_info->device_type == PNP_DEVICE_WIFI )
        {
            if (TRUE == ENGAPIWifiIsConnected())
            {
                if (OK == ENGAPIWifiGetConnectedAPInfo(pnp_device_info->device_no, &connected_ap_info))
                {
                    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICE_WIFI_CONNECTED_AP, (char *)(connected_ap_info.access_point_name))))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                        break;
                    }
                    memcpy_s((UBYTE *)wifi_ap_info.mac_addr,WIFI_MAC_ADDR_MAX_LENGTH, connected_ap_info.mac_address, sizeof(connected_ap_info.mac_address));
                    if (OK == ENGAPIWifiGetAccessPointInfo(pnp_device_info->device_no, &wifi_ap_info))
                    {
                        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, SP_DEVICE_WIFI_SIGNAL_STRENGTH, (uint32_t)(wifi_ap_info.ap_info_ex.rx_signal_strength))))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
                            break;
                        }
                    }
                    wifi_get_param.credentials = &wps_ap_credentials;
                    if (OK == APIWifiGetParam(pnp_device_info->device_no, WIFI_GET_PARAM_WPS_CREDENTIALS, &wifi_get_param))
                    {
                        switch (wifi_get_param.credentials->ap_connect.encryption_type)
                        {
                            case WIFI_ENCRYPTION_WEP64:
                            case WIFI_ENCRYPTION_WEP128:
                                strcpy_s((char*)encryption_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE_WEP);
                                break;
                            case WIFI_ENCRYPTION_WPA:
                                strcpy_s((char*)encryption_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE_WPA);
                                break;
                            case WIFI_ENCRYPTION_WPA2:
                                strcpy_s((char*)encryption_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE_WPA2);
                                break;
                            default:
                                strcpy_s((char*)encryption_name,VWS_TEMP_STRING_LENGTH_64B, SP_DEVICE_NAME_UNKNOWN);
                                break;
                        }
                        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, SP_DEVICE_WIFI_SIGNAL_ENCRYPTION_TYPE, (char *)encryption_name)))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                            break;
                        }
                    }
                }
            }
        }
#endif
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}


