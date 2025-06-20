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
*  File Name           :  xtvpluggabledevice.c                                *
*  Author              :  Anoop Samar                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with XTV device               *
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
#include <string.h>

#include "type.h"

#include "xtvtypes.h"
#include "xtv1_037.h"
#include "x37_init.h"

#include "device.h"
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apidev.h"
#include "appevent.h"
#include "apiofs.h"
#include "apicagen.h"
#include "apidld.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"
/*LPS*/
#include "lpsapi_util.h"
/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvappinit.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "xtvpluggabledevice.h"
#include "xtvdevicevalidation.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"
#include "data2ird.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XTVPLUGGABLEDEVICE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static void HandleDeviceActivityNotification(_in_ XNOTIFY_PAYLOAD*  payload);

static void HandleDeviceStateNotification(_in_ XNOTIFY_PAYLOAD*  payload);

static STATUS
    ConvertXTVStatusToXTVPluggableDeviceStatus(_in_ XSTATUS xstatus);

static XSTATUS
        GetCoreDeviceHandleFromXTVDeviceHandle(_in_ XULONG xtv_device_handle,
                                                _out_ ULONG *core_device_handle);
static XSTATUS
        UpdateXTVDeviceDetectedInfoInCachedDeviceList(_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info,
                                                _in_ XULONG xtv_device_handle);
static XSTATUS
    GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(_in_ XULONG logical_handle, _out_ XULONG *physical_handle);

static XSTATUS
    GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle(_in_ XULONG physical_handle, _out_ XULONG *logical_handle);

static STATUS
    ValidateDeviceWithXTV(_in_ ENG_PLUGGABLE_DEVICE *device ,_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info);

static STATUS
    ValidateUSBDeviceWithXTV(_in_ ENG_PLUGGABLE_DEVICE *device ,_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info);
static STATUS
    ValidateESATADeviceWithXTV(_in_ ENG_PLUGGABLE_DEVICE *device ,_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info);

static USHORT
    GetStorageDeviceFailureReason(_in_ XULONG xtv_logical_handle, _in_ XSTATUS last_xtv_error_status);

static void UpdateAndNotifyStorageDeviceStatus(_in_ ULONG core_device_handle,
        _in_ STORAGE_DEVICE_STATUS storage_device_status,
        _in_ USHORT failure_reason, _in_ DEVICE_MODE device_mode);

static STATUS HandleDeviceDetectedActivityNotification(_in_ XULONG xtv_physical_handle);

static XSTATUS HandleDeviceErrorActivityNotification(_in_ XNOTIFY_PAYLOAD* payload);

static void HandlePVRStatusNotification(_in_ PL_XTV_PVR_STATUS*  payload);

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
static void HandleExtendedDiskNotification(_in_ XNOTIFY_PAYLOAD* payload);
#else
static XSTATUS SetStorageDeviceMode(_in_ ENG_PLUGGABLE_DEVICE *plug_device);
static STATUS SetEpgInitiatedDeviceMode(_in_ BOOLEAN mode ,_in_ ULONG device_handle);
#endif

static void HandleNewStorageDevice(_in_ XULONG xtv_physical_handle,
    _in_ ULONG core_device_handle, XULONG xtv_logical_handle);

#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
static XSTATUS StartDeviceValidationOnDeviceDetect(_in_ XULONG xtv_physical_handle);
#endif
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

static STORAGE_DEVICE_STATUS MapXTVDiskActivationStateToStorageDeviceStatus
    (_in_ XDEVMAN_DISK_ACTIVATION_STATE);

static XSTATUS ShouldDeviceStateBeNotified (_in_ ULONG logical_handle,_in_ ULONG core_device_handle,
    _out_ BOOLEAN *notification_required);

static STATUS GetLogicalDeviceHandleFromLogicalDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices,
    _out_  XULONG *logical_handle);

static STATUS GetLogicalDeviceHandleFromLogicalDeviceForXTVFS(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices,
    _out_  XULONG *logical_handle, _in_ XDEVMAN_LOGICAL_DEVICE_INFO logical_device_info);

/********************************************Function Internal to APPEngine******************************/

STATUS XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler(_in_ ULONG event, _in_ void *payload)
{
    EPGE_DBG(("XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler : Input : event[%u]", event));

    if (payload == NULL)
        goto Exit;

    switch (event)
    {
    case AP_EV_XDEVMAN_NOTIFY_DEVICE_ACTIVITY:
        EPGE_DBG(("Case: AP_EV_XDEVMAN_NOTIFY_DEVICE_ACTIVITY"));
        HandleDeviceActivityNotification((XNOTIFY_PAYLOAD*) payload);
        break;

    case AP_EV_XDEVMAN_NOTIFY_DEVICE_STATE:
        EPGE_DBG(("Case: AP_EV_XDEVMAN_NOTIFY_DEVICE_STATE"));
        HandleDeviceStateNotification((XNOTIFY_PAYLOAD*) payload);
        break;

    case AP_EV_MISC_NOTIFY_PVR_STATUS:
        EPGE_DBG(("Case: AP_EV_MISC_NOTIFY_PVR_STATUS"));
        HandlePVRStatusNotification((PL_XTV_PVR_STATUS*)payload);
        break;

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
        case APP_EV_E_HDDMGR_NOTIFY_E_HDD_ACTIVITY :
            EPGE_DBG(("Case: APP_EV_E_HDDMGR_NOTIFY_E_HDD_ACTIVITY"));
            HandleExtendedDiskNotification((XNOTIFY_PAYLOAD*) payload);
            break;
#endif

        case APP_EV_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED:
            EPGE_DBG(("Case: APP_EV_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED"));
            SYSTEM_DeviceStatusHandler( DEVICE_TYPE_HDD, DEVICEINFO_DEVICE_DISK1,
                DEVICE_STATUS_MODE_HDD_UNAVAILABLE, DEVICEINFO_DISK_STATE_FAILED);
            break;

    default:
        EPGE_DBG(("Case: Default"));
        break;
    }

    Exit:
    EPGE_DBG(("XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler : return Status OK"));
    return OK;
}

STATUS XTVPLUGGABLEDEVICE_SetStorageDeviceMode(_in_ ULONG device_handle, USHORT device_mode, _in_ BOOLEAN proceed)
{
    XSTATUS                                 xstatus             = XSTATUS_OK;
    STATUS                                  status              = ERROR;
    ENG_PLUGGABLE_DEVICE                    plug_device         = {0};
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    USHORT                                  xtv_device_mode     = XINIT_MODE_FULL_PVR;
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    USHORT device_index     = 0;
#endif

    EPGE_DBG(("XTVPLUGGABLEDEVICE_SetStorageDeviceMode : Input : device_handle [%u] proceed [%d]",
            device_handle, proceed));
    status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(device_handle, &plug_device);
    if(status == OK)
    {
        /*informing XTV to use storage device for PVR purpose.*/
        if(proceed == TRUE)
        {
#if defined FEATURE_USB_XTVLITE
            SetEpgInitiatedDeviceMode(TRUE, device_handle);
            xstatus = SetStorageDeviceMode(&plug_device);
#elif defined FEATURE_HDD_EXTENDER_SUPPORT
            if(device_mode == DEVICE_MODE_EXPANSION)
            {
                xtv_device_mode = XINIT_MODE_eHDD;
            }
            xstatus = XTVAPPINIT_EnableMode(xtv_device_mode, TRUE);
#endif
        }
        /*Safe Removal*/
        else
        {
            EPGE_DBG(("Calling XINIT_RemoveDevice with Input : device_handle [%u]", device_handle));
            xstatus = XINIT_RemoveDevice(plug_device.xtv_device.xtv_device_info.xtv_physical_handle);
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
            if ((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
            {
                status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle,&device_index);
                if ((status == OK) &&
                    (FALSE == PLUGGABLEDEVICE_IsUnsafelyRemoved(device_index)))
                {
                    PLUGGABLEDEVICE_UpdateEngineDeviceState(device_index, ENG_STORAGE_DEVICE_STATE_REMOVAL_INITIATED);
                }
            }
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */
            EPGE_DBG(("XINIT_RemoveDevice : returned : Status [%d]", xstatus));

        }
        status = ConvertXTVStatusToXTVPluggableDeviceStatus(xstatus);
    }
    EPGE_DBG(("XTVPLUGGABLEDEVICE_SetStorageDeviceMode return Status [%d]", status));
    return status;
}

/*Function to format the device (Curently this function is only used to format extenal device)*/
STATUS
    XTVPLUGGABLEDEVICE_DeviceFormat(_in_ ULONG device_handle, _in_ BOOLEAN format_mode, _in_ BOOLEAN reboot_required)
    {
        XSTATUS                 xstatus             = XSTATUS_ERROR;
        STATUS                  status              = ERROR;
        ENG_PLUGGABLE_DEVICE    plug_device         = {0};
        XULONG                  xtv_logical_handle  = ILLEGAL_DEVICE_HANDLE;
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
        XULONG                  capabilities_flag   = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
#else /* FEATURE_HDD_EXTENDER_SUPPORT */
        XDEVMAN_PROCESS_INFO    device_process_info = {0};
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

        EPGE_DBG(("XTVPLUGGABLEDEVICE_DeviceFormat : Input : device_handle[%u] format_mode[%d] reboot_required[%d]",
            device_handle, format_mode, reboot_required));

        status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(device_handle, &plug_device);
        if(status == OK)
        {
            xstatus = GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle(plug_device.xtv_device.xtv_device_info.xtv_physical_handle, &xtv_logical_handle);
            EPGE_DBG(("XTVPLUGGABLEDEVICE_DeviceFormat :GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle returned : xstatus[%d], xtv_logical_handle[%d]", \
                xstatus,xtv_logical_handle));
            if((xstatus == XSTATUS_OK) &&(xtv_logical_handle != ILLEGAL_DEVICE_HANDLE))
            {
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
                xstatus = XUTIL_FormatLogicalDevice(xtv_logical_handle, capabilities_flag);
                EPGE_DBG(("XTVPLUGGABLEDEVICE_DeviceFormat: XUTIL_FormatLogicalDevice returned %d", xstatus));
#else /* FEATURE_HDD_EXTENDER_SUPPORT */
                if(format_mode == TRUE)
                {
                    device_process_info.type = E_XDEVMAN_PROCESS_TYPE_FORMAT;
                    device_process_info.data.formatData.nCapabilitiesFlags
                            = (XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE |XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE);
                }
                else
                {
                    device_process_info.type = E_XDEVMAN_PROCESS_TYPE_NONE;
                    device_process_info.data.formatData.nCapabilitiesFlags = 0;
                }
                device_process_info.data.formatData.bRebootRequired = (XBOOL)reboot_required;

                EPGE_DBG(("Calling XDEVMAN_RunProcess with Input : device_handle [%u] type [%u]  RebootRequired [%u]  CapabilitiesFlags [%u] ", \
                    xtv_logical_handle, device_process_info.type, device_process_info.data.formatData.bRebootRequired, \
                    device_process_info.data.formatData.nCapabilitiesFlags));
                xstatus = XDEVMAN_RunProcess(xtv_logical_handle, &device_process_info);
                EPGE_DBG(("XDEVMAN_RunProcess : returned : Status [%d]", xstatus));
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
            }
            EPGE_DBG(("Calling ConvertXTVStatusToXTVPluggableDeviceStatus with Input : Status [%d]", xstatus));
            status = ConvertXTVStatusToXTVPluggableDeviceStatus(xstatus);

            EPGE_DBG(("XTVPLUGGABLEDEVICE_DeviceFormat return Status [%d]", status));
        }
        EPGE_DBG(("XTVPLUGGABLEDEVICE_DeviceFormat return Status [%d]", status));
        return status;
    }

/*Function to get XTV Device handle from Core device information via comparing vender id , product id and serial number*/
STATUS
    XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle(_in_ ENG_PLUGGABLE_DEVICE *device,
                                                                    _out_ XULONG *xtv_physical_handle)
    {
        XSTATUS                             xstatus                                         = XSTATUS_ERROR;
        STATUS                              status                                          = ERROR;
        XUSHORT                             num_of_xtv_device                               = 0;
        USHORT                              count                                           = 0;
        XDEVMAN_PHYSICAL_DEVICE_INFO_EX         xtv_device_info                                 = {0};
        XDEVMAN_PHYSICAL_DEVICE_HANDLE      xtv_device_handle_list[XDEVMAN_MAX_DEVICES]     = {0};

        EPGE_DBG(("XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandle :"));
        xstatus = XDEVMAN_GetConnectedPhysicalDevices(XTVPLUGGABLE_PHYSICAL_DEVICE_TYPE,
                                                            xtv_device_handle_list, &num_of_xtv_device);
        EPGE_DBG((" XDEVMAN_GetConnectedPhysicalDevices :xstatus[%d], num_of_xtv_device[%d]",xstatus,num_of_xtv_device));

        if((device != NULL) && (xtv_physical_handle != NULL))
        {
            if((xstatus == XSTATUS_OK) && (num_of_xtv_device > 0))
            {
                for(count = 0; count < num_of_xtv_device; count++)
                {
                    xstatus = XDEVMAN_GetPhysicalDeviceInfoEx (xtv_device_handle_list[count], &xtv_device_info);
                    EPGE_DBG(("XDEVMAN_GetPhysicalDeviceInfo :xstatus[%d]",xstatus));
                    if(xstatus == XSTATUS_OK)
                    {
                        if (OK == ValidateDeviceWithXTV (device, &xtv_device_info))
                        {
                            *xtv_physical_handle = xtv_device_handle_list[count];
                            xstatus = XSTATUS_OK;
                            status = OK;
                            EPGE_DBG(("XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle : *xtv_physical_handle[%d]", *xtv_physical_handle));
                            break;
                        }
                        else
                        {
                            xstatus = XSTATUS_ERROR;
                            EPGE_DBG(("XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle :  validation mismatch"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG((" ERROR : XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle : XDEVMAN_GetPhysicalDeviceInfo: failed "));
                        break;
                    }
                }
            }
        }
        EPGE_DBG(("XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle : return Status [%d]", status));
        return status;
    }

XSTATUS XTVPLUGGABLEDEVICE_GetDeviceInfo(_in_ ULONG xtv_physical_handle,
    _in_ ULONG capabilities_flags, _out_ XDEVMAN_LOGICAL_DEVICE_INFO *xtv_device_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT dev_index = 0;
    XULONG xtv_logical_handle = XDEVMAN_ILLEGAL_HANDLE;
    XDEVMAN_PHYSICAL_DEVICE_INFO_EX device_info = {0};

    if (xtv_device_info == NULL)
    {
        EPGE_ERROR_DBG(("XTVPLUGGABLEDEVICE_GetDeviceInfo : Null input param"));
        return xstatus;
    }
    EPGE_DBG(("XTVPLUGGABLEDEVICE_GetDeviceInfo : physical_handle[%d]",xtv_physical_handle));
    xstatus = XDEVMAN_GetPhysicalDeviceInfoEx((XDEVMAN_PHYSICAL_DEVICE_HANDLE)xtv_physical_handle, &device_info);
    EPGE_DBG(("XTVPLUGGABLEDEVICE_GetDeviceInfo : XDEVMAN_GetPhysicalDeviceInfoEx :xstatus[%d],num logical device[%d]", \
    xstatus, device_info.nLogicalDevicesNum));
    if((xstatus == XSTATUS_OK) && (device_info.nLogicalDevicesNum > 0))
    {
        for (dev_index = 0 ; dev_index < device_info.nLogicalDevicesNum ; dev_index++)
        {
            xstatus = XDEVMAN_GetDeviceInfo(device_info.phLDevices[dev_index], xtv_device_info);
            if (xstatus == XSTATUS_OK)
            {
                if ( (xtv_device_info->nCapabilitiesFlags & capabilities_flags) == capabilities_flags)
                {
                    break;
                }
                else
                {
                    xstatus = XSTATUS_ERROR;
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR : XTVPLUGGABLEDEVICE_GetDeviceInfo : XDEVMAN_GetPhysicalDeviceInfo failed "));
        xstatus = XSTATUS_ERROR;
    }
    EPGE_DBG(("XTVPLUGGABLEDEVICE_GetDeviceInfo : status [%d] ", xstatus));
    return xstatus;
}

XSTATUS XTVPLUGGABLEDEVICE_GetDiskSpaceInfo(_in_ USHORT partition_type,
    _in_ XULONG xtv_physical_handle,
    _out_ DISKSPACE_INFO *disk_space)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("XTVPLUGGABLEDEVICE_GetDiskSpaceInfo : xtv_physical_handle [%d] ", xtv_physical_handle));
    xstatus = ENGAPIXtvControlGetDiskSpaceInfo((XTV_DISK_PARTITION_TYPE)partition_type,
        xtv_physical_handle, disk_space);

    return xstatus;
}

XSTATUS XTVPLUGGABLEDEVICE_GetActualFreeDiskSize(_in_ USHORT partition_type,
    _out_ XULONG* disk_size)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = ENGAPIXtvControlGetActualFreeDiskSize((XTV_DISK_PARTITION_TYPE)partition_type, disk_size);

    return xstatus;
}


#ifdef FEATURE_HDD_EXTENDER_SUPPORT
STATUS XTVPLUGGABLEDEVICE_HandleDataTransferEMM(_in_ UBYTE *payload)
{
    USHORT payload_offset                            = 0;
    USHORT descriptor_len                            = 0;
    UBYTE  desc_tag                                  = 0;
    UBYTE  desc_tag_len                              = 0;
    UBYTE  transfer_threshold                        = 0;
    STATUS status                                    = ERROR;
    XSTATUS xstatus                                  = XSTATUS_ERROR;
    NVRAM_XTV_GENERAL_SETTINGS xtv_general_settings  = {0};

    /* Skip the action Type*/
    payload_offset += sizeof(UBYTE);
    PAYLOAD_COPY(&descriptor_len, (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

    while(payload_offset < descriptor_len)
    {
        PAYLOAD_COPY(&desc_tag, (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
        PAYLOAD_COPY(&desc_tag_len, (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

        EPGE_DBG(("XTVPLUGGABLEDEVICE_HandleDataTransferEMM desc_tag = %d", desc_tag));
        if(desc_tag == E_HDD_USAGE_CONTROL_DESC_TAG)
        {
            PAYLOAD_COPY(&transfer_threshold, (payload + payload_offset), payload_offset, (desc_tag_len * sizeof(UBYTE)));
            EPGE_DBG(("XTVPLUGGABLEDEVICE_HandleDataTransferEMM transfer_threshold = %d", transfer_threshold));

            status = STORAGE_API_GetXtvGeneralSettings(&xtv_general_settings);
            if(status == OK)
            {
                xtv_general_settings.transfer_threshold = transfer_threshold;
                status = STORAGE_API_PutXtvGeneralSettings(&xtv_general_settings);
            }
            xstatus = XSETUP_SetXferThreshold(transfer_threshold);
            EPGE_DBG(("XTVPLUGGABLEDEVICE_HandleDataTransferEMM XSETUP_SetXferThreshold returns %d", xstatus));
            if(xstatus != XSTATUS_OK)
            {
                status = ERROR;
            }
            break;
        }
        else
        {
            payload_offset += (desc_tag_len * sizeof(UBYTE));
        }
    }
    return status;
    EPGE_DBG(("XTVPLUGGABLEDEVICE_HandleDataTransferEMM returns = %d", status));
}
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
STATUS XTVPLUGGABLEDEVICE_GetDeviceCapbility(_in_ ULONG xtv_physical_handle, _out_ XULONG *capability)
{
    XSTATUS xstatus = XSTATUS_OK;
    STATUS status = ERROR;
    XDEVMAN_LOGICAL_DEVICE_INFO logical_device_info = {0};
    XULONG xtv_logical_handle = ILLEGAL_DEVICE_HANDLE;
    int i = 0;

    if(NULL == capability)
    {
        return ERROR;
    }

    EPGE_ENTRY_DBG(("XTVPLUGGABLEDEVICE_GetDeviceCapbility"));
    xstatus = GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle(xtv_physical_handle, &xtv_logical_handle);
    xstatus |= XDEVMAN_GetDeviceInfo((XDEVMAN_LOGICAL_DEVICE_HANDLE)xtv_logical_handle, &logical_device_info);
    if (OK == xstatus)
    {
        *capability = (XULONG)logical_device_info.nCapabilitiesFlags;
        status = OK;
    }

    EPGE_DBG(("XTVPLUGGABLEDEVICE_GetDeviceCapbility returns = %d", status));
    EPGE_EXIT_DBG(("XTVPLUGGABLEDEVICE_GetDeviceCapbility"));
    return status;
}

XSTATUS XTVPLUGGABLEDEVICE_RemoveMassStorageDevice(void)
{
    XSTATUS xstatus = XSTATUS_OK;
    ENG_DEVICE_FILTER filter = {0};
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    filter.device_type = ENG_DEVICE_TYPE_MASS;
    filter.bus_type = ENG_BUS_TYPE_USB | ENG_BUS_TYPE_SATA | ENG_BUS_TYPE_ESATA;

    EPGE_ENTRY_DBG(("XTVPLUGGABLEDEVICE_RemoveMassStorageDevice"));
    if (OK == PLUGGABLEDEVICE_GetStorageDevice(&filter, &plug_device))
    {
        xstatus = XINIT_RemoveDevice(plug_device.xtv_device.xtv_device_info.xtv_physical_handle);
        EPGE_DBG(("XTVPLUGGABLEDEVICE_RemoveMassStorageDevice: XINIT_RemoveDevice: xstatus = %d",xstatus));
    }
    EPGE_EXIT_DBG(("XTVPLUGGABLEDEVICE_RemoveMassStorageDevice"));
    return xstatus;
}
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING */

XSTATUS XTVPLUGGABLEDEVICE_RemoveStorageDevice(void)
{
    XSTATUS xstatus = XSTATUS_OK;
    ENG_DEVICE_FILTER filter = {0};
    ENG_PLUGGABLE_DEVICE plug_device = {0};
    ULONG core_device_handle = ILLEGAL_DEVICE_HANDLE;
    USHORT                  device_index            = 0;
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("XTVPLUGGABLEDEVICE_RemoveStorageDevice"));

    filter.device_type = ENG_DEVICE_TYPE_MASS;
    filter.bus_type = ENG_BUS_TYPE_USB | ENG_BUS_TYPE_SATA | ENG_BUS_TYPE_ESATA;

    if (OK == PLUGGABLEDEVICE_GetStorageDevice(&filter, &plug_device))
    {
        xstatus = XINIT_RemoveDevice(plug_device.xtv_device.xtv_device_info.xtv_physical_handle);
        EPGE_DBG(("XTVPLUGGABLEDEVICE_RemoveStorageDevice: XINIT_RemoveDevice: xstatus = %d",xstatus));
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
        if ((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
        {
            EPGE_DBG(("XTVPLUGGABLEDEVICE_RemoveStorageDevice:SUCCESS xstatus = %d",xstatus));
            status = GetCoreDeviceHandleFromXTVDeviceHandle(plug_device.xtv_device.xtv_device_info.xtv_physical_handle, &core_device_handle);
            if (status == XSTATUS_OK)
            {
                EPGE_DBG(("XTVPLUGGABLEDEVICE_RemoveStorageDevice: GetCoreDeviceHandleFromXTVDeviceHandle SUCCESS status = %d",status));
                status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);
                if ((status == OK) &&
                    (FALSE == PLUGGABLEDEVICE_IsUnsafelyRemoved(device_index)))
                {
                    PLUGGABLEDEVICE_UpdateEngineDeviceState(device_index, ENG_STORAGE_DEVICE_STATE_REMOVAL_INITIATED);
                }
            }
        }
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */
    }

    EPGE_EXIT_DBG(("XTVPLUGGABLEDEVICE_RemoveStorageDevice"));
    return xstatus;
}

static STATUS
    ValidateDeviceWithXTV (_in_ ENG_PLUGGABLE_DEVICE *device ,_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info)
{
    STATUS  status   = ERROR;

    EPGE_DBG(("ValidateDeviceWithXTV : device->bus_type = %d, xtv_device_info->extraInfo.busType = %d",
        device->bus_type, xtv_device_info->extraInfo.busType));

    if ((ENG_BUS_TYPE_USB == device->bus_type) &&
                                        (E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_USB == xtv_device_info->extraInfo.busType))
    {
        status = ValidateUSBDeviceWithXTV (device, xtv_device_info);
    }
    else if ((ENG_BUS_TYPE_ESATA== device->bus_type) &&
        (E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_ESATA == xtv_device_info->extraInfo.busType))
    {
        status = ValidateESATADeviceWithXTV (device, xtv_device_info);
    }
    else
    {
        EPGE_DBG(("ValidateDeviceWithXTV : invalid bus type - validation failed "));
    }
    return status;
}

static STATUS
    ValidateUSBDeviceWithXTV (_in_ ENG_PLUGGABLE_DEVICE *device ,_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info)
    {
        STATUS  status   = ERROR;
        BOOLEAN same    = FALSE;

        if((device->bus_info.usb_bus_info.vendor_id == xtv_device_info->extraInfo.info.usbInfo.nVendorId) &&
        (device->bus_info.usb_bus_info.product_id == xtv_device_info->extraInfo.info.usbInfo.nProductId))
        {
            status = APIStrCmp((const UBYTE *)device->bus_info.usb_bus_info.serial_number,
                            (const UBYTE *)xtv_device_info->extraInfo.info.usbInfo.pSerialNumber, &same);
            if((status == OK) && (same == TRUE))
            {
                EPGE_DBG(("ValidateUSBDeviceWithXTV : validation OK"));
            }
            else
            {
                EPGE_DBG(("ValidateUSBDeviceWithXTV :  serial number is not matching: status [%d],same[%d]", status, same));
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
            EPGE_DBG(("ValidateUSBDeviceWithXTV :  product id, vender id is not matching"));
        }
        return status;
    }

static STATUS
    ValidateESATADeviceWithXTV (_in_ ENG_PLUGGABLE_DEVICE *device ,_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info)
    {
        STATUS  status   = ERROR;
        BOOLEAN same    = FALSE;

        status = APIStrCmp((const UBYTE *)device->bus_info.esata_bus_info.serial_number,
                (const UBYTE *)xtv_device_info->extraInfo.info.esataInfo.pSerialNumber, &same);
        if((status == OK) && (same == TRUE))
        {
            status= APIStrCmp((const UBYTE *)device->bus_info.esata_bus_info.model_number,
                    (const UBYTE *)xtv_device_info->extraInfo.info.esataInfo.pModelNumber, &same);
            if((status == OK) && (same == TRUE))
            {
                EPGE_DBG(("ValidateESATADeviceWithXTV : validation OK"));
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("ValidateESATADeviceWithXTV :  model number not matching "));
            }
        }
        else
        {
            status = ERROR;
            EPGE_DBG(("ValidateESATADeviceWithXTV :  serial number not matching "));
        }
        return status;
    }

STATUS XTVPLUGGABLEDEVICE_GetDeviceStatus(_in_ ULONG xtv_physical_handle, _out_ STORAGE_DEVICE_STATUS *device_status)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG  xtv_logical_handle = XDEVMAN_ILLEGAL_HANDLE;
    XDEVMAN_LOGICAL_DEVICE_INFO logical_Device_info = {0};

    EPGE_ENTRY_DBG(("XTVPLUGGABLEDEVICE_GetDeviceStatus"));

    if (device_status == NULL)
    {
        EPGE_EXIT_DBG(("XTVPLUGGABLEDEVICE_GetDeviceStatus "));
        return status;
    }

    xstatus = GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle(
        xtv_physical_handle, &xtv_logical_handle);

    if ((XSTATUS_OK == xstatus) &&(xtv_logical_handle != ILLEGAL_DEVICE_HANDLE))
    {
        xstatus = XDEVMAN_GetDeviceInfo(xtv_logical_handle, &logical_Device_info);
        EPGE_DBG((" XDEVMAN_GetDeviceInfo status [%d] xtv_logical_handle  %d\n ", xstatus,
                    xtv_logical_handle));
        if (XSTATUS_OK == xstatus)
        {
            *device_status = MapXTVDiskActivationStateToStorageDeviceStatus
                (logical_Device_info.DeviceStates.DiskStates.ActivationState);
        }
    }

    if (xstatus == XSTATUS_OK)
    {
        status = OK;
    }

    EPGE_DBG(("XTVPLUGGABLEDEVICE_GetDeviceStatus: status = %d", status));
    EPGE_EXIT_DBG(("XTVPLUGGABLEDEVICE_GetDeviceStatus "));
    return status;
}

/********************************************Static Function******************************/

static void HandleDeviceActivityNotification(_in_ XNOTIFY_PAYLOAD* payload)
{

    XSTATUS                         xstatus                     = XSTATUS_ERROR;

    EPGE_DBG(("HandleDeviceActivityNotification"));
    EPGE_DBG(("HandleDeviceActivityNotification : Input - device_handle [%u]  unsigned_short_val [%u]",
        payload->identifier, payload->result.unsigned_short_val[1]));

    if(payload->result.unsigned_short_val[1] == E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED)
    {
        xstatus = HandleDeviceDetectedActivityNotification(payload->identifier);
    }
    else if(payload->result.unsigned_short_val[1]  == E_XDEVMAN_ACTIVITY_TYPE_DEVICE_ERROR_OCCURED)
    {
        if(payload->result.unsigned_short_val[0] == ENG_DEVICE_HANDLE_TYPE_LOGICAL)
        {
            xstatus = HandleDeviceErrorActivityNotification(payload);
        }
        else
        {
            /*E_XDEVMAN_ACTIVITY_TYPE_DEVICE_ERROR_OCCURED should come only for logical device handle*/
            EPGE_ERROR_DBG(("ERROR : HandleDeviceActivityNotification : XTV has given error "
                "notification for Physical Device Handle"));
        }
    }

    EPGE_DBG(("HandleDeviceActivityNotification : Exit"));
}

static XSTATUS HandleDeviceDetectedActivityNotification(_in_ XULONG xtv_physical_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDEVMAN_PHYSICAL_DEVICE_INFO_EX xtv_device_info = {0};

    xstatus = XDEVMAN_GetPhysicalDeviceInfoEx (xtv_physical_handle, &xtv_device_info);
    EPGE_DBG(("XDEVMAN_GetPhysicalDeviceInfo return xstatus[%d]",xstatus));
    if(xstatus == XSTATUS_OK)
    {
        xstatus = UpdateXTVDeviceDetectedInfoInCachedDeviceList(&xtv_device_info,
            xtv_physical_handle);
        EPGE_DBG(("UpdateXTVDeviceInfoInCachedDeviceList return xstatus[%d]",xstatus));
    }

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    if(xstatus == XSTATUS_OK)
    {
        xstatus = StartDeviceValidationOnDeviceDetect(xtv_physical_handle);
    }
#endif
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */

    return xstatus;
}


static XSTATUS HandleDeviceErrorActivityNotification(_in_ XNOTIFY_PAYLOAD* payload)
{
    BOOLEAN notify = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_physical_handle = XDEVMAN_ILLEGAL_HANDLE;
    XULONG xtv_logical_handle = XDEVMAN_ILLEGAL_HANDLE;
    ULONG core_device_handle = ILLEGAL_DEVICE_HANDLE;
    XDEVMAN_LOGICAL_DEVICE_INFO logical_Device_info = {0};
    STORAGE_DEVICE_STATUS storage_device_status = STORAGE_DEVICE_EVENT_UNDEF;
    USHORT failure_reason = DEVICE_ERROR_NONE;

    xtv_logical_handle = payload->identifier;
    xstatus = XDEVMAN_GetDeviceInfo(xtv_logical_handle, &logical_Device_info);
    EPGE_DBG(("XDEVMAN_GetDeviceInfo : retruned : last error[%d],state[%d] xstatus[%d]",
    logical_Device_info.nLastErrorStatus, logical_Device_info.DeviceStates.DiskStates.ActivationState, xstatus));

    if (xstatus == XSTATUS_OK)
    {
        if((logical_Device_info.nLastErrorStatus == XDEVMAN_ERR_DRIVE_MOUNT_FAILED) &&
        (logical_Device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED))
        {
            /*Engine gives storage device status as STORAGE_DEVICE_NOT_COMPATIBLE for
            a) BAD device  b) Non PVR capable*/
            storage_device_status = STORAGE_DEVICE_NOT_COMPATIBLE;
            notify = TRUE;
        }
        else if((logical_Device_info.nLastErrorStatus == XDEVMAN_ERR_DRIVE_FORMAT_FAILED) &&
        (logical_Device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED))
        {
            storage_device_status = STORAGE_DEVICE_FORMAT_FAIL;
            notify = TRUE;
        }

#if defined(FEATURE_USB_XTVLITE) && defined(ENABLE_REF_API_SUPPORT)
        /*During HDD Format service_provider blocks the REF request from Application and Unblocks the requests on bootup.
          In DVRLite case, box will not reboot on doing Format. So we need to explicitly unblock the REF requests on
          FORMAT_SUCCESS and FORMAT_FAILED cases*/
        VWSS_API_Disable_RequestsBlock();
#endif
        if (notify == TRUE)
        {

            /* Cache the failure reason */
            failure_reason = GetStorageDeviceFailureReason (xtv_logical_handle, logical_Device_info.nLastErrorStatus);
            xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(xtv_logical_handle, &xtv_physical_handle);
            EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle return xstatus[%d]",xstatus));
            if(xstatus == XSTATUS_OK)
            {
                xstatus = GetCoreDeviceHandleFromXTVDeviceHandle(xtv_physical_handle, &core_device_handle);
                EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle return xstatus[%d]",xstatus));
                if(xstatus != XSTATUS_OK)
                {
                    notify = FALSE;
                }
            }
        }
    }

    if (notify == TRUE)
    {
        EPGE_DBG(("Calling PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList  with Input "
            ": core_device_handle [%u] storage_device_status [%u] fail reason [%u]",
            core_device_handle, storage_device_status, failure_reason));
        PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList (core_device_handle, storage_device_status, failure_reason);

        EPGE_DBG(("Calling PLUGGABLEDEVICE_NotifyStorageDeviceStatus  with Input : core_device_handle"
            " [%u] storage_device_status [%u] ", core_device_handle, storage_device_status));
        PLUGGABLEDEVICE_NotifyStorageDeviceStatus(core_device_handle, (ULONG)storage_device_status);
    }

    return xstatus;
}


static void HandleDeviceStateNotification(_in_ XNOTIFY_PAYLOAD* payload)
{
    BOOLEAN notify = FALSE;
    BOOLEAN notification_required =FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_physical_handle = ILLEGAL_DEVICE_HANDLE;
    ULONG core_device_handle = ILLEGAL_DEVICE_HANDLE;
    STORAGE_DEVICE_STATUS storage_device_status = STORAGE_DEVICE_EVENT_UNDEF;

    EPGE_DBG(("HandleDeviceStateNotification : state[%d]",payload->result.unsigned_short_val[1]));

    xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(payload->identifier, &xtv_physical_handle);
    EPGE_DBG(("HandleDeviceStateNotification : GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle "
        ":xstatus[%d], xtv_physical_handle[%d]", xstatus,xtv_physical_handle));

    if ((xstatus == XSTATUS_OK) && (xtv_physical_handle != ILLEGAL_DEVICE_HANDLE))
    {
        xstatus = GetCoreDeviceHandleFromXTVDeviceHandle(xtv_physical_handle, &core_device_handle);
        EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle return xstatus[%d]",xstatus));

        xstatus |= ShouldDeviceStateBeNotified(payload->identifier, core_device_handle,
            &notification_required);

        if ((xstatus == XSTATUS_OK) && (notification_required ==TRUE))
        {
            switch ( payload->result.unsigned_short_val[1])
            {
                case  XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED :
                {
                    if (XTVPLUGGABLEDEVICE_ValidateCapability( xtv_physical_handle, XDEVMAN_LD_CAPABILITY_PVR))
                    {
                        storage_device_status = STORAGE_DEVICE_FORMAT_SUCCESS;
                        EPGE_DBG(("HandleDeviceStateNotification :XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED handled"));
                        notify = TRUE;
#if defined(FEATURE_USB_XTVLITE) && defined(ENABLE_REF_API_SUPPORT)
                        /*During HDD Format service_provider blocks the REF request from Application and Unblocks the requests on bootup.
                          In DVRLite case, box will not reboot on doing Format. So we need to explicitly unblock the REF requests on
                          FORMAT_SUCCESS and FORMAT_FAILED cases*/
                        VWSS_API_Disable_RequestsBlock();
#endif
                     }
                }
                break;

                case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT :
                {
                    EPGE_DBG(("HandleDeviceStateNotification :XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT handled "));
                    HandleNewStorageDevice(xtv_physical_handle, core_device_handle, payload->identifier);
                    storage_device_status = STORAGE_DEVICE_MOUNTING_FAIL;
                    notify = TRUE;
               }
                break;

                case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
                {
                    EPGE_DBG(("HandleDeviceStateNotification :STORAGE_DEVICE_ACTIVATED handled"));
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
                    /* To handle state active notification after successful format */
                    if (FALSE == XTVDEVICEVALIDATION_IsValidationStarted(core_device_handle))
                    {
#endif
                        HandleNewStorageDevice(xtv_physical_handle, core_device_handle, payload->identifier);
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
                    }
#endif
                    storage_device_status = STORAGE_DEVICE_ACTIVATED;
                    notify = TRUE;
                }
                break;

                default :
                break;
            }

            if (notify == TRUE)
            {
                UpdateAndNotifyStorageDeviceStatus(core_device_handle, storage_device_status,DEVICE_ERROR_NONE, DEVICE_MODE_NONE);
            }
        }
        else
        {
            EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle failed:xstatus [%d] ", xstatus));
        }
    }
    EPGE_DBG(("HandleDeviceStateNotification : Exit"));
}

static void UpdateAndNotifyStorageDeviceStatus(_in_ ULONG core_device_handle,
    _in_ STORAGE_DEVICE_STATUS storage_device_status,
    _in_ USHORT failure_reason, _in_ DEVICE_MODE device_mode)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    LONG fixed_rb_depth = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;
    USHORT device_index = 0;
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    ENG_STORAGE_DEVICE_STATE device_state = ENG_STORAGE_DEVICE_STATE_UNKNOWN;
#endif

    EPGE_DBG(("Calling PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList  with Input "
        ": core_device_handle [%u] storage_device_status [%u] fail reason [%u]",
        core_device_handle, storage_device_status, failure_reason));
    PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList (core_device_handle, storage_device_status, failure_reason);

    if ((storage_device_status == STORAGE_DEVICE_ACTIVATED) && (device_mode != DEVICE_MODE_NONE))
    {
        PLUGGABLEDEVICE_UpdateDeviceModeInCachedDeviceList(core_device_handle, device_mode);
        if (OK == CLIENT_GetFixedRBDepth (&fixed_rb_depth))
        {
            if (TRUE == PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB ( ))
            {
                xstatus = XTVCONTROL_SetReviewBufferDuration(fixed_rb_depth);
                if (XSTATUS_OK != xstatus)
                {
                        EPGE_ERROR_DBG(("HandlePVRStatusNotification: XTVCONTROL_SetReviewBufferDuration failed!!! "));
                }
            }
        }
    }

    if (storage_device_status == STORAGE_DEVICE_FORMAT_SUCCESS)
    {
        pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
        status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);

        if (status == OK)
        {
            plug_device = &pluggable_device_container->master_device_list->plug_device[device_index];
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
            plug_device->device.storage_device.report.validation_report.error_code = DVEC_NONE;
#endif
        }
    }

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    if (device_mode == DEVICE_MODE_PVR)
    {
        if (storage_device_status == STORAGE_DEVICE_ACTIVATED)
        {
            device_state = ENG_STORAGE_DEVICE_STATE_ACTIVE;
        }
        else if (storage_device_status == STORAGE_DEVICE_DEACTIVATED)
        {
            device_state = ENG_STORAGE_DEVICE_STATE_REMOVE_COMPLETED;
        }
        if (device_state != ENG_STORAGE_DEVICE_STATE_UNKNOWN)
        {
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);
            if (status == OK)
            {
                PLUGGABLEDEVICE_UpdateEngineDeviceState(device_index, device_state);
            }
        }
    }
#endif
    EPGE_DBG(("Calling PLUGGABLEDEVICE_NotifyStorageDeviceStatus  with Input : physical_handle"
        " [%u] storage_device_status [%u] ", core_device_handle, storage_device_status));
    PLUGGABLEDEVICE_NotifyStorageDeviceStatus(core_device_handle, (ULONG)storage_device_status);
}

/* Convert the status received from XTV into XTVPLUGGABLEDEVICE_STATUS return code  */
static STATUS
    ConvertXTVStatusToXTVPluggableDeviceStatus(_in_ XSTATUS xstatus)
    {
        STATUS status = XTVPLUGGABLEDEVICE_STATUS_ERROR;

        EPGE_DBG(("ConvertXTVStatusToXTVPluggableDeviceStatus: Input - xstatus [%d]", xstatus));
        switch(xstatus)
        {
            case XSTATUS_OK:
                status = XTVPLUGGABLEDEVICE_STATUS_OK;
                break;

            case XDEVMAN_ERR_NOT_SUPPORTED:
                status = XTVPLUGGABLEDEVICE_STATUS_OPERATION_NOT_SUPPORTED;
                break;

            case XDEVMAN_ERR_NOT_FOUND:
                status = XTVPLUGGABLEDEVICE_STATUS_INVALID_OPERATION;
                break;

            default:
                break;
        }
        EPGE_DBG(("ConvertXTVStatusToXTVPluggableDeviceStatus: return status [%d]", status));
        return status;
    }

/*Function to get Core device handle from XTV Device handle*/
static XSTATUS
    GetCoreDeviceHandleFromXTVDeviceHandle(_in_ XULONG xtv_device_handle,
                                                _out_ ULONG *core_device_handle)
    {
        XSTATUS                     xstatus             = ERROR;
        USHORT                      count               = 0;
        PLUGGABLE_DEVICE_CONTAINER  *container          = NULL;

        EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle : "));
        if(core_device_handle != NULL)
        {
            container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
            for(count = 0; count < container->master_device_list->list_size; count++)
            {
                if(container->master_device_list->plug_device[count].xtv_device.xtv_device_info.xtv_physical_handle == xtv_device_handle)
                {
                    *core_device_handle = container->master_device_list->plug_device[count].device_handle;
                    xstatus             = XSTATUS_OK;
                    EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle : *core_device_handle [%d]", *core_device_handle));
                    break;
                }
            }
        }
        EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle : return Status [%d]", xstatus));
        return  xstatus;
    }

/*Function to update XTV physical handle in cached pluggable device list*/
static XSTATUS UpdateXTVDeviceDetectedInfoInCachedDeviceList(_in_ XDEVMAN_PHYSICAL_DEVICE_INFO_EX *xtv_device_info,
                                                _in_ XULONG xtv_device_handle)
{
    XSTATUS                     xstatus             = ERROR;
    USHORT                      count               = 0;
    PLUGGABLE_DEVICE_CONTAINER  *container          = NULL;

    EPGE_DBG(("UpdateXTVDeviceInfoInCachedDeviceList : "));
    if (xtv_device_info == NULL)
    {
        return xstatus;
    }

    container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
    for (count = 0; count < container->master_device_list->list_size; count++)
    {
        if (OK == ValidateDeviceWithXTV (&container->master_device_list->plug_device[count], xtv_device_info))
        {
            container->master_device_list->plug_device[count].xtv_device.xtv_device_info.xtv_physical_handle    = xtv_device_handle;
#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
            container->master_device_list->plug_device[count].xtv_device.xtv_device_info.xtv_notified = TRUE;
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
            xstatus = XSTATUS_OK;
            EPGE_DBG(("UpdateXTVDeviceInfoInCachedDeviceList : updated successfully:xtv_device_handle[%d]",xtv_device_handle));
            break;
        }
        else
        {
            EPGE_DBG(("UpdateXTVDeviceInfoInCachedDeviceList : validation mismatch "));
        }
    }

    EPGE_DBG(("UpdateXTVDeviceInfoInCachedDeviceList : return Status [%d]", xstatus));
    return  xstatus;
}

/*This function need to be remove once engine gets the info from XTV.Its design gap from XTV.
XTV is not consistent in giving physical device handle all the time*/
static XSTATUS
    GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(_in_ XULONG logical_handle, _out_ XULONG *physical_handle)
    {
        XSTATUS                         xstatus                                         = XSTATUS_ERROR;
        USHORT                          count                                           = 0;
        USHORT                          loop_index                                              = 0;
        XDEVMAN_PHYSICAL_DEVICE_HANDLE  xtv_device_handle_list[XDEVMAN_MAX_DEVICES]     = {0};
        XUSHORT                         num_of_xtv_device                               = 0;
        XDEVMAN_PHYSICAL_DEVICE_INFO_EX device_info                                     = {0};

        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : logical_handle[%d]",logical_handle));

        xstatus = XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC,
                                                            xtv_device_handle_list, &num_of_xtv_device);
        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : XDEVMAN_GetConnectedPhysicalDevices :xstatus[%d], num_of_xtv_device[%d]", \
            xstatus,num_of_xtv_device));
        if((xstatus == XSTATUS_OK) && (num_of_xtv_device > 0))
        {
            for(count = 0; count < num_of_xtv_device; count++)
            {
                EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : calling XDEVMAN_GetPhysicalDeviceInfo :Physical handle[%d]", \
                    xtv_device_handle_list[count]));
                xstatus = XDEVMAN_GetPhysicalDeviceInfoEx (xtv_device_handle_list[count], &device_info);
                EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : XDEVMAN_GetPhysicalDeviceInfo :xstatus[%d] num logical device [%d]", \
                    xstatus,device_info.nLogicalDevicesNum));
                if((xstatus == XSTATUS_OK) && (device_info.nLogicalDevicesNum > 0))
                {
                   xstatus = XSTATUS_ERROR;
                  for (loop_index = 0 ; loop_index < device_info.nLogicalDevicesNum ; loop_index++)
                 {
                        if (logical_handle == device_info.phLDevices[loop_index])
                        {
                            *physical_handle = xtv_device_handle_list[count];
                            xstatus = XSTATUS_OK;
                            break;
                        }
                   }
                }
                else
                {
                       xstatus =XSTATUS_ERROR;
                    EPGE_ERROR_DBG(("ERROR : GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : xstatus[%d], num of Logical device[%d]",
                        xstatus,device_info.nLogicalDevicesNum));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR : GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : XDEVMAN_GetConnectedPhysicalDevices failed "));
        }

        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : status[%d], physical_handle[%d]",xstatus, *physical_handle));
        return xstatus;
    }

/*This function need to be remove once engine gets the info from XTV.Its design gap from XTV.
XTV is not consistent in giving physical device handle all the time.
This function finds out logical partition by ignoring the capability, if it is of type
Database (Linux partition) and finds the logical handle depending on whether its
PVR or external disk XTVFS format . If in future logical handle is required for linux partition
below code need to be changed */
static XSTATUS
    GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle(_in_ XULONG physical_handle, _out_ XULONG *logical_handle)
{
    XSTATUS xstatus                             = XSTATUS_ERROR;
    USHORT loop_index                                  = 0;
    XDEVMAN_PHYSICAL_DEVICE_INFO_EX device_info = {0};
    XDEVMAN_LOGICAL_DEVICE_INFO logical_device_info = {0};

    EPGE_DBG(("GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle : physical_handle[%d]",physical_handle));
    xstatus = XDEVMAN_GetPhysicalDeviceInfoEx((XDEVMAN_PHYSICAL_DEVICE_HANDLE) physical_handle, &device_info);
    EPGE_DBG(("GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle : XDEVMAN_GetPhysicalDeviceInfoEx :xstatus[%d],num logical device[%d]", \
            xstatus, device_info.nLogicalDevicesNum));

    if((xstatus == XSTATUS_OK) && (device_info.nLogicalDevicesNum > 0))
    {
        for (loop_index = 0; loop_index < device_info.nLogicalDevicesNum; loop_index++)
        {
            EPGE_DBG((" : loop_index [%d], logical_handle[%d] ", loop_index, device_info.phLDevices[loop_index]));
            if (device_info.phLDevices[loop_index] != ILLEGAL_DEVICE_HANDLE)
            {
                EPGE_DBG(("logical_handle NOT ILLEGAL_DEVICE_HANDLE "));
                xstatus = GetLogicalDeviceHandleFromLogicalDevice(device_info.phLDevices[loop_index], logical_handle);
                if (xstatus == XSTATUS_OK)
                {
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR : GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle "
                        ": ILLEGAL_DEVICE_HANDLE  loop_index [%d] handle [%d]", loop_index, device_info.phLDevices[loop_index]));
            }
      } /*End of for*/
    }
    EPGE_DBG(("GetXTVLogicalDeviceHandleFromXTVPhysicalDeviceHandle : xstatus[%d], logical_handle[%d]",xstatus, *logical_handle));
    return xstatus;
}

/*This function returns the corresponding logical handle for an XTVFS partition by checking that the capability is PVR or content storage. For other
    capabilities (i.e database in the case of EXT2 partition, it will return status error)*/
static STATUS GetLogicalDeviceHandleFromLogicalDeviceForXTVFS(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices,
    _out_  XULONG *logical_handle,_in_ XDEVMAN_LOGICAL_DEVICE_INFO logical_device_info)
{
    XSTATUS xstatus = XSTATUS_OK;

    if (((logical_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE) == XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE)
            ||((logical_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR))
    {
        *logical_handle = phLDevices;
    }
    /* Ignore the activation state for XDEVMAN_LD_CAPABILITY_DATABASE capability,
    as it is meant for Ext2 partition */
    else
    {
        xstatus = XSTATUS_ERROR;
    }

    EPGE_DBG((" GetLogicalDeviceHandleFromLogicalDeviceForXTVFS :status = %d ",xstatus));
    return xstatus;
}

static STATUS GetLogicalDeviceHandleFromLogicalDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices,
    _out_  XULONG *logical_handle)
{
    XSTATUS xstatus = XSTATUS_OK;
    XDEVMAN_LOGICAL_DEVICE_INFO logical_device_info = {0};

    xstatus = XDEVMAN_GetDeviceInfo(phLDevices, &logical_device_info);
    EPGE_DBG(("GetLogicalDeviceHandleFromLogicalDevice, XDEVMAN_GetDeviceInfo "\
        "status [%d] capability[%d],ActivationState[%d]\n ", xstatus, logical_device_info.nCapabilitiesFlags,
        logical_device_info.DeviceStates.DiskStates.ActivationState));

     if (xstatus == XSTATUS_OK)
     {
         switch(logical_device_info.DeviceStates.DiskStates.ActivationState)
         {
            case XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED:
            case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:

                xstatus = GetLogicalDeviceHandleFromLogicalDeviceForXTVFS(phLDevices,logical_handle,logical_device_info);

                break;

             case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT:
#if (defined FEATURE_USB_XTVLITE && defined ENABLE_LINUX_FS_SUPPORT)
                   xstatus = GetLogicalDeviceHandleFromLogicalDeviceForXTVFS(phLDevices,logical_handle,logical_device_info);
#else
                *logical_handle = phLDevices;
#endif

                break;

            default:
                xstatus = XSTATUS_ERROR;
                break;
        }
    }
    EPGE_DBG((" GetLogicalDeviceHandleFromLogicalDevice :status = %d ",xstatus));
    return xstatus;
}
static USHORT GetStorageDeviceFailureReason (_in_ XULONG xtv_logical_handle, _in_ XSTATUS last_xtv_error_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSTATUS xtv_fail_reason = XSTATUS_OK;
    USHORT ret_val = DEVICE_ERROR_NONE;

    EPGE_DBG(("GetStorageDeviceFailureReason : xtv_logical_handle [0x%x] last_xtv_error_status = [%d] ",
        xtv_logical_handle, last_xtv_error_status));

    xstatus = XDEVMAN_GetDeviceExtendedErrorInfo (xtv_logical_handle, last_xtv_error_status, &xtv_fail_reason);
    if (XSTATUS_OK == xstatus)
    {
        ret_val = xtv_fail_reason;
    }
    else
    {
        EPGE_ERROR_DBG(("GetStorageDeviceFailureReason : XDEVMAN_GetDeviceExtendedErrorInfo call "
            "failed : status = [%d] ", xstatus));
    }
    EPGE_DBG(("GetStorageDeviceFailureReason : xstatus = [%d] xtv_fail_reason = [%d]  "
        "eng_failure_reason = [%d] ", xstatus, xtv_fail_reason, ret_val));
    return ret_val;
}

static STORAGE_DEVICE_STATUS MapXTVDiskActivationStateToStorageDeviceStatus
    (_in_ XDEVMAN_DISK_ACTIVATION_STATE state)
{
    STORAGE_DEVICE_STATUS storage_device_status = STORAGE_DEVICE_EVENT_UNDEF;
    switch(state)
    {
        case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT:
            storage_device_status = STORAGE_DEVICE_MOUNTING_FAIL;
            break;

         case XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED:
            storage_device_status = STORAGE_DEVICE_FORMAT_SUCCESS;
            break;

         case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
            storage_device_status = STORAGE_DEVICE_ACTIVATED;
            break;

         case XDEVMAN_DISK_ACTIVATION_STATE_UNDEF:
         default:
            storage_device_status = STORAGE_DEVICE_EVENT_UNDEF;
            break;
    }
    return storage_device_status;
}

/*Function to handle the different PVR status*/
static void HandlePVRStatusNotification(_in_ PL_XTV_PVR_STATUS* pvr_status_payload)
{
    BOOLEAN                 notify                  = TRUE;
    ULONG core_device_handle = ILLEGAL_DEVICE_HANDLE;
    XSTATUS                 xstatus                 = XSTATUS_ERROR;
    XULONG                  xtv_physical_handle     = ILLEGAL_DEVICE_HANDLE;
    STORAGE_DEVICE_STATUS   storage_device_status   = STORAGE_DEVICE_EVENT_UNDEF;
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    USHORT                  device_index            = 0;
    STATUS                  status                  = ERROR;
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */

    EPGE_DBG(("HandlePVRStatusNotification : pvr_status_payload[%d], PVR_STATUS[%d]",
         pvr_status_payload, pvr_status_payload->pvr_status));

    switch(pvr_status_payload->pvr_status)
    {
    case E_XINIT_PVR_STATUS_ORDERLY_TERMINATED:
#ifdef FEATURE_PASSIVE_STANDBY
        PMM_HandleHDDRemovedNotification();
#endif /* FEATURE_PASSIVE_STANDBY */
    case E_XINIT_PVR_STATUS_NONE:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_NONE / E_XINIT_PVR_STATUS_ORDERLY_TERMINATED "));
        notify = FALSE;
        break;

    case E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED"));
        /*Engine gets logical device handle in payload */
        xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(pvr_status_payload->payload,
            &xtv_physical_handle);
        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle for pvr_status_payload->payload"
            " [0x%x] returned : xtv_physical_handle [0x%x] xstatus [0x%x]", pvr_status_payload->payload,
            xtv_physical_handle, xstatus));
        storage_device_status = STORAGE_DEVICE_UNORDERLY_DEACTIVATED;
        break;

    case E_XINIT_PVR_STATUS_ACTIVE:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_ACTIVE"));
        /*Engine gets logical device handle in payload */
        xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle (pvr_status_payload->payload,
            &xtv_physical_handle);
        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle for pvr_status_payload->payload"
            " [0x%x] returned : xtv_physical_handle [0x%x] xstatus [0x%x]", pvr_status_payload->payload,
            xtv_physical_handle, xstatus));
        if(xstatus == XSTATUS_OK)
        {
            storage_device_status = STORAGE_DEVICE_ACTIVATED;
        }
        break;

    case E_XINIT_PVR_STATUS_NON_PVR_DISK:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_NON_PVR_DISK"));
        /*Engine need to get the physical device handle from logical device handle. because Core
            always notify the physical device handle*/
        xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(pvr_status_payload->payload,
            &xtv_physical_handle);
        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle : retruned : xtv_physical_handle"
            " [%d] Status [%d]", xtv_physical_handle, xstatus));
        if(xstatus == XSTATUS_OK)
        {
            storage_device_status = STORAGE_DEVICE_NOT_COMPATIBLE;
        }
        break;

    case E_XINIT_PVR_STATUS_INITIALIZATION_FAILED:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_INITIALIZATION_FAILED"));
        /*Engine gets logical device handle in payload */
        xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle (pvr_status_payload->payload,
            &xtv_physical_handle);
        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle for pvr_status_payload->payload "
            "[0x%x] returned : xtv_physical_handle [0x%x] xstatus [0x%x]", pvr_status_payload->payload,
            xtv_physical_handle, xstatus));
        if(xstatus == XSTATUS_OK)
        {
            storage_device_status = STORAGE_DEVICE_ACTIVATION_FAIL;
        }
        break;

    case E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED"));
        storage_device_status = STORAGE_DEVICE_DEACTIVATED;
        xtv_physical_handle = pvr_status_payload->payload;
        break;

    case E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED"));
        storage_device_status = STORAGE_DEVICE_DEACTIVATION_FAIL;
        xtv_physical_handle = pvr_status_payload->payload;
        break;

    case E_XINIT_PVR_STATUS_DISABLED:
        EPGE_DBG(("Case: E_XINIT_PVR_STATUS_DISABLED"));
        /*Engine gets logical device handle in payload */
        xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle (pvr_status_payload->payload,
            &xtv_physical_handle);
        EPGE_DBG(("GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle for pvr_status_payload->payload "
            "[0x%x] returned :  xtv_physical_handle [0x%x] xstatus [0x%x]", pvr_status_payload->payload,
            xtv_physical_handle, xstatus));
        if(xstatus == XSTATUS_OK)
        {
            storage_device_status = STORAGE_DEVICE_ACTIVATION_DISABLED;
        }
        break;

    default:
        EPGE_ERROR_DBG(("ERROR : HandlePVRStatusNotification : Case : default : Unknown PVR status"));
        break;
    }

    if (notify == TRUE)
    {
        xstatus = GetCoreDeviceHandleFromXTVDeviceHandle(xtv_physical_handle, &core_device_handle);
        if (xstatus == XSTATUS_OK)
        {
            UpdateAndNotifyStorageDeviceStatus(core_device_handle, storage_device_status,
                DEVICE_ERROR_NONE, DEVICE_MODE_PVR);
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);
            if ((status == OK) && ((storage_device_status == STORAGE_DEVICE_DEACTIVATED) || (storage_device_status == STORAGE_DEVICE_DEACTIVATION_FAIL)) &&
            (TRUE == PLUGGABLEDEVICE_IsUnsafelyRemoved(device_index)))
            {
                PLUGGABLEDEVICE_NotifyDetach(core_device_handle);
            }
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR : HandlePVRStatusNotification : "
                "GetCoreDeviceHandleFromXTVDeviceHandle:failed  xstatus[%d]",xstatus));
        }
    }

    EPGE_DBG(("HandlePVRStatusNotification : Exit"));
}

static void HandleNewStorageDevice(_in_ XULONG xtv_physical_handle,
    _in_ ULONG core_device_handle, XULONG xtv_logical_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    USHORT device_index = 0;
    BOOLEAN notify_app = FALSE;
    BOOLEAN validation_required = FALSE;
    PLUGGABLE_DEVICE_CONTAINER *container = NULL;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    XDEVMAN_LOGICAL_DEVICE_INFO xtv_device_info = {0};

    container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
    xstatus = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);

    if( (container != NULL) && (xstatus == XSTATUS_OK) )
    {
        plug_device = &container->master_device_list->plug_device[device_index];
        plug_device->xtv_device.xtv_device_info.xtv_notified = TRUE;
        plug_device->xtv_device.xtv_device_info.xtv_physical_handle = xtv_physical_handle;

        xstatus = XDEVMAN_GetDeviceInfo(xtv_logical_handle, &xtv_device_info);
        if (xstatus == XSTATUS_OK)
        {
            EPGE_DBG(("HandleNewStorageDevice return CapabilitiesFlags[%d]",
                xtv_device_info.nCapabilitiesFlags));
            if ( (xtv_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR)
            {
                plug_device->xtv_device.xtv_device_info.location_type = MASS_STORAGE_TYPE_INTERNAL;
            }

            if (xtv_device_info.nCapabilitiesFlags == XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE)
            {
                plug_device->xtv_device.xtv_device_info.location_type = MASS_STORAGE_TYPE_EXTERNAL;
            }

            status = XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired( plug_device,
             &validation_required, &notify_app);
            if (status == OK)
            {
                if (notify_app == TRUE)
                {
                    PLUGGABLEDEVICE_NotifyDeviceConnection(DEVICE_ATTACH,
                        core_device_handle, PNP_DEVICE_MASS);
                }
                if (validation_required == TRUE)
                {
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
                    XTVDEVICEVALIDATION_Start(core_device_handle);
#endif
                }
           }
        }
        else
        {
            EPGE_DBG(("HandleNewStorageDevice  : XDEVMAN_GetDeviceInfo failed"));
        }
    }
}

#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
static XSTATUS StartDeviceValidationOnDeviceDetect(_in_ XULONG xtv_physical_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG core_device_handle = ILLEGAL_DEVICE_HANDLE;
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    xstatus = GetCoreDeviceHandleFromXTVDeviceHandle(xtv_physical_handle,&core_device_handle);
    EPGE_DBG(("GetCoreDeviceHandleFromXTVDeviceHandle return xstatus[%d]",xstatus));

    if (xstatus == XSTATUS_OK)
    {
        status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(core_device_handle, &plug_device);
        EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceFromDeviceHandle return status[%d]",status));

        if ((status == OK) && (plug_device.is_validation_initiated == TRUE))
        {
            EPGE_DBG(("Calling XTVDEVICEVALIDATION_Start with Input : "
                "device_handle [%u]", core_device_handle));
            status = XTVDEVICEVALIDATION_Start(core_device_handle);
            EPGE_DBG(("XTVDEVICEVALIDATION_Start : retruned : Status [%d]", status));
        }
        else if ((status == OK) && ( plug_device.epg_initiated_device_mode == TRUE ))
        {
            xstatus = SetStorageDeviceMode(&plug_device);
            EPGE_DBG(("SetStorageDeviceMode return xstatus[%d]",xstatus));
        }
    }
    return xstatus;
}
#endif
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
/*Function to handle the different PVR status*/
static void HandleExtendedDiskNotification(_in_ XNOTIFY_PAYLOAD* payload)
{
    BOOLEAN notify = TRUE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_physical_handle = ILLEGAL_DEVICE_HANDLE;
    ULONG core_device_handle = ILLEGAL_DEVICE_HANDLE;
    STORAGE_DEVICE_STATUS   storage_device_status   = STORAGE_DEVICE_EVENT_UNDEF;


    EPGE_DBG(("HandleExtendedDiskNotification : Extended status [%d]", payload->result.unsigned_short_val[0]));

    switch(payload->result.unsigned_short_val[0])
    {
        case eHDD_ACTIVITY_GHOST_CLEANUP_START :
        case eHDD_ACTIVITY_CATALOG_SYNC_START:
        case eHDD_ACTIVITY_DEACTIVATION_START:
        case eHDD_ACTIVITY_ACTIVATION_START:
        case eHDD_ACTIVITY_CATALOG_UNSYNC_START:
            EPGE_DBG(("Case: eHDD_ACTIVITY_GHOST_CLEANUP_START / eHDD_ACTIVITY_CATALOG_SYNC_START"
                " eHDD_ACTIVITY_DEACTIVATION_START /eHDD_ACTIVITY_DEACTIVATION_START "));
            notify = FALSE;
            break;

        case eHDD_ACTIVITY_ACTIVATION_COMPLETE :
            EPGE_DBG(("Case: eHDD_ACTIVITY_ACTIVATION_COMPLETE"));
            /*Engine gets logical device handle in payload */
            xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(payload->identifier,
                &xtv_physical_handle);
            EPGE_DBG(("HandleExtendedDiskNotification: GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle"
                "returned xtv_physical_handle [0x%x] xstatus [0x%x]", xtv_physical_handle, xstatus));
            if(xstatus == XSTATUS_OK)
            {
                storage_device_status = STORAGE_DEVICE_ACTIVATED;
            }
            else
            {
                notify = FALSE;
            }
            break;


        case eHDD_ACTIVITY_ACTIVATION_ERROR :
            EPGE_DBG(("Case: eHDD_ACTIVITY_ACTIVATION_ERROR"));
            /*Engine gets logical device handle in payload */
            xstatus = GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle(payload->identifier,
                &xtv_physical_handle);
            EPGE_DBG(("HandleExtendedDiskNotification: GetXTVPhysicalDeviceHandleFromXTVLogicalDeviceHandle"
                "eturned : xtv_physical_handle [0x%x] xstatus [0x%x]", xtv_physical_handle, xstatus));
            if(xstatus == XSTATUS_OK)
            {
                storage_device_status = STORAGE_DEVICE_ACTIVATION_FAIL;
            }
            else
            {
                notify = FALSE;
            }
            break;

        case eHDD_ACTIVITY_DEACTIVATION_COMPLETE :
            EPGE_DBG(("Case: eHDD_ACTIVITY_DEACTIVATION_COMPLETE"));
            storage_device_status = STORAGE_DEVICE_DEACTIVATED;
            xtv_physical_handle = payload->identifier;
            break;


        default:
            EPGE_ERROR_DBG(("ERROR : HandleExtendedDiskNotification : Case : default : Unknown eHDD status"));
            break;
    }

    if(notify == TRUE)
    {
        xstatus = GetCoreDeviceHandleFromXTVDeviceHandle(xtv_physical_handle, &core_device_handle);
        if (xstatus == XSTATUS_OK)
        {
            UpdateAndNotifyStorageDeviceStatus(core_device_handle, storage_device_status,
                DEVICE_ERROR_NONE, DEVICE_MODE_EXPANSION);
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR : HandleExtendedDiskNotification : GetCoreDeviceHandleFromXTVDeviceHandle:"
                " failed  xstatus[%d]",xstatus));
        }
    }

    EPGE_DBG(("HandleExtendedDiskNotification : Exit"));
}
#else /* FEATURE_HDD_EXTENDER_SUPPORT */
static STATUS SetEpgInitiatedDeviceMode(_in_ BOOLEAN mode ,_in_ ULONG device_handle)
{
    USHORT                      device_index ;
    STATUS                      status = ERROR;
    PLUGGABLE_DEVICE_CONTAINER *container = NULL;

    container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
    status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle,&device_index);
    container->master_device_list->plug_device[device_index].epg_initiated_device_mode = mode;

    return status;
}
static XSTATUS SetStorageDeviceMode(_in_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO device_process_info = {0};

    if (plug_device->xtv_device.xtv_device_info.xtv_notified == TRUE)
    {
        device_process_info.data.permissionData.bConnectionAllowed = XTRUE;
        device_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;

        EPGE_DBG(("Calling XDEVMAN_RunPhysicalDeviceProcess with Input : xtv_physical_handle [%u]",
            plug_device->xtv_device.xtv_device_info.xtv_physical_handle));

        xstatus = XDEVMAN_RunPhysicalDeviceProcess(plug_device->xtv_device.xtv_device_info.xtv_physical_handle,
            &device_process_info);

        SetEpgInitiatedDeviceMode(FALSE,plug_device->device_handle);
    }

    EPGE_DBG(("XDEVMAN_RunPhysicalDeviceProcess : returned : Status [%d]", xstatus));
    return xstatus;
}
#endif /*FEATURE_HDD_EXTENDER_SUPPORT*/


/*This function will return whether or not notification to application, and validation of disk is required based on the Feature enabled
    By default(for ext2 partition) , we will notify EPG and set requirement of validation to FALSE for internal disk
    For feature eHDD , we will not notify EPG and not validate the internal disk
    For feature eHDD , we will notify EPG and  validate the external disk
    For DVRLITE, we will notify EPG and perform validation of Internal disk
    If device is already notified to EPG, we will not repeat the notification
    For any invalid storage type, we will return status as error*/
STATUS XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired(_in_ ENG_PLUGGABLE_DEVICE *plug_device,
_out_ BOOLEAN  *validation_required,_out_ BOOLEAN *notify_app)
{
    STATUS status = ERROR;

    if ((validation_required == NULL) || (notify_app == NULL)
        || (plug_device == NULL))
    {
        EPGE_DBG(("XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired:"
            " Input is null"));
        EPGE_ERROR_DBG((" XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired:"
            " Input is null"));
        EPGE_EXIT_DBG((" XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired"));
        return status;
    }

    status = OK;

    if (plug_device->xtv_device.xtv_device_info.location_type == MASS_STORAGE_TYPE_INTERNAL)
    {
        *notify_app = TRUE;
        *validation_required = FALSE;
/* Device validation has to be started, in case of DVRLite */
#ifdef FEATURE_USB_XTVLITE
        *validation_required = TRUE;
#endif

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
        *notify_app = FALSE;
        *validation_required = FALSE;
#endif
    }
    else if(plug_device->xtv_device.xtv_device_info.location_type == MASS_STORAGE_TYPE_EXTERNAL)
    {
        *notify_app = TRUE;
        *validation_required = TRUE;
    }
    else
    {
        /* This FD  will not be enabled for projects which use EPG validation */
#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
        *notify_app = TRUE;
#else
        /* Else case will be executed if Engine validation is enabled and only in case of Hot plug */
        /*Since XTV is not notified , So wait for XTV notification*/
        *notify_app = FALSE;
        *validation_required = FALSE;
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
    }

#ifndef FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV
    /* Since a second notification to application will need to be given to EPG when device is selected
        by user for PVR purpose */
    if(plug_device->device.storage_device.is_epg_notified == TRUE)
    {
        /*Since This is already notified to Application , No need to handle it again */
         *notify_app = FALSE;
         *validation_required = FALSE;
    }
#endif /* FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV */
    EPGE_DBG(("XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired : location [%d],"
        " notify_app [%s] validation_req [%s]",plug_device->xtv_device.xtv_device_info.location_type, (*notify_app == TRUE)?"TRUE":"FALSE",
        (*validation_required == TRUE)?"TRUE":"FALSE"));
    EPGE_EXIT_DBG((" XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired"));
    return status;
}

/*
    This function is used to decide whether or not Engine should Handle the state notifications
    to EPG. It is necessary for Engine to notify EPG for the XTVFS partition for both active and
    foreign format states. Whereas, EPG is notified of EXT2  partition only if it is of Foreign Format.
    In the use case, both XTVFS and EXT2 partitions are of foreign format, ENGINE will notify EPG
    twice, but this will not impact the behaviour in any way.
    In case of EXTERNAL HDD, the function also determines whether or not the logical handle
    is for the Internal or External Device*/
static XSTATUS ShouldDeviceStateBeNotified(_in_ ULONG logical_handle,_in_ ULONG core_device_handle,
    _out_ BOOLEAN *notification_required)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};
    XDEVMAN_LOGICAL_DEVICE_INFO xtv_device_info = {0};

    EPGE_DBG(("ShouldDeviceStateBeNotified:: device_handle[%d] core_device_handle[%d] ",
        *notification_required));

    *notification_required = TRUE;

    status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(core_device_handle, &plug_device);
    xstatus = XDEVMAN_GetDeviceInfo(logical_handle, &xtv_device_info);
    if ((status == OK) && (xstatus == XSTATUS_OK))
     {
         if (xtv_device_info.nCapabilitiesFlags  == XDEVMAN_LD_CAPABILITY_DATABASE)
         {
            *notification_required =FALSE;
             EPGE_DBG(("ShouldDeviceStateBeNotified : Linux partition disk "));

             if ((xtv_device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT))
               {
                     EPGE_DBG(("ShouldDeviceStateBeNotified : Linux partition disk is corrupted "));
                    *notification_required =TRUE;
               }
         }

         EPGE_DBG(("ShouldDeviceStateBeNotified device capability %d", xtv_device_info.nCapabilitiesFlags));
    }
    else
    {
        xstatus = XSTATUS_ERROR;
        EPGE_DBG(("ShouldDeviceStateBeNotified fails  "));
    }

    EPGE_DBG(("ShouldDeviceStateBeNotified::  notification_required[%s]",
        (*notification_required == TRUE)?"TRUE":"FALSE"));
    return xstatus;
}

BOOLEAN XTVPLUGGABLEDEVICE_ValidateCapability(_in_ ULONG xtv_physical_handle, _in_ ULONG capabilities_flags)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_validate = FALSE;
    USHORT dev_index = 0;
    XDEVMAN_LOGICAL_DEVICE_INFO xtv_device_info = {0};
    XDEVMAN_PHYSICAL_DEVICE_INFO_EX device_info = {0};

    xstatus = XDEVMAN_GetPhysicalDeviceInfoEx((XULONG) xtv_physical_handle, &device_info);
    EPGE_DBG(("XTVPLUGGABLEDEVICE_ValidateCapability : XDEVMAN_GetPhysicalDeviceInfoEx :xstatus[%d] num logical, "
              "device[%d], capabilities_flags[0x%x]",
        xstatus, device_info.nLogicalDevicesNum, capabilities_flags));

    if((xstatus == XSTATUS_OK) && (device_info.nLogicalDevicesNum > 0))
    {
        for (dev_index = 0 ; dev_index < device_info.nLogicalDevicesNum ; dev_index++)
        {
            xstatus = XDEVMAN_GetDeviceInfo(device_info.phLDevices[dev_index], &xtv_device_info);
            if (xstatus == XSTATUS_OK)
            {
                if ((xtv_device_info.nCapabilitiesFlags & capabilities_flags) == capabilities_flags)
                {
                    is_validate = TRUE;
                    break;
                }
            }
        }
     }
    EPGE_DBG(("XTVPLUGGABLEDEVICE_ValidateCapability: is_validate[%d]\n",is_validate));
    return is_validate;
}

