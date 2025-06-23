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
*  File Name           :  pluggabledevice.c                                   *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with Core devices             *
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
#ifdef FEATURE_PLUGGABLE_DEVICE
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "device.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "apievent.h"
#include "apidev.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apidld.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apicontext.h"
#include "api_ffs.h"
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

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvappinit.h"
#include "appevent.h"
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
#include "wifi.h"
#include "xtvdevicevalidation.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_PLUGGABLEDEVICE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
#define SET_DEVICE_STATE(device_index, state) \
    f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.device_state |= state
#endif

/* Global variables */
static PLUGGABLE_DEVICE_CONTAINER           f_pluggable_device;
static FILTERED_DEVICE_LIST                 f_filter_device_list;
static ENG_DEVICE_LIST                      f_master_device_list;
static PLUGGABLE_DEVICE_CONTAINER           *f_pluggable_device_container = NULL;
static ENG_PLUGGABLE_DEVICE                 f_itv_exit_pluggable_device;
static PNP_DEVICE_INFO_EX f_pnp_device_info[EPGE_MAX_NUMBER_OF_PNPDEVICES] = {{0}};
static ENG_PLUGGABLE_DEVICE f_temp_device_info[EPGE_MAX_NUMBER_OF_PNPDEVICES] = {{0}};
static BOOLEAN f_white_list_validation = FALSE;

DeviceConnectionHandler NotifyDeviceConnectionHandler;
static DeviceConnectionHandler TMSDeviceConnectionHandler;

StorageDeviceStatusHandler NotifyStorageDeviceStatusHandler;
static StorageDeviceStatusHandler TMSStorageDeviceStatusHandler;

static STATUS
    GetDeviceFromIndex(_in_ USHORT list_index, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void
    InitializeEngineDeviceList(void);

static BOOLEAN
    CheckIfDeviceListAlreadyExist(_in_ ENG_DEVICE_FILTER *filter);

static STATUS
    PopulateFilteredDeviceList(_in_ ENG_DEVICE_FILTER *filter, _out_ USHORT *list_size);

static STATUS
    PopulatePluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _in_ USHORT device_index);

static void
    PopulateUSBPluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void
    PopulateESATAPluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void PopulateTunerDeviceFromUSBDeviceInfo(
    _in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void
    PopulateRGMIIPluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device);

/*Function to find the device index in Master device list.*/
static BOOLEAN FindDeviceByDeviceHandleInMasterDeviceList(_in_ ULONG device_handle, _out_ USHORT *device_index);


static STATUS
    HandleITVExit(_in_ ULONG device_handle,_in_ ULONG event);

static void
    ClearITVExitDeviceInfo(void);

static void
    RemoveDeviceInfoFromCachedDeviceList(_in_ ULONG device_handle);

static STATUS
    ConnectionHandler(_in_ ULONG event, _in_ void *payload);

static STATUS HandleDeviceAttachNotification(_in_ PL_PNP_DEVICE_STATUS_EX *device_payload);

static void HandleDeviceDetachNotification(_in_ PL_PNP_DEVICE_STATUS_EX *device_payload);

static void UpdateDeviceNotifiedToEpg(_in_ ULONG core_device_handle, _in_ ULONG device_state);

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
static BOOLEAN IsDeviceActive(_in_ USHORT device_index);
static BOOLEAN IsDeviceSafelyRemoved(_in_ USHORT device_index);
static BOOLEAN IsAttachNotifiedToEPG(_in_ USHORT device_index);
static void HandleDeviceDetach(_in_ PL_PNP_DEVICE_STATUS_EX *device_payload, _in_ USHORT device_index);
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */


#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
static void PLUGGABLEDEVICE_GetRestrictedPVRFeatures(
    _out_ ULONG *restricted_features);
#endif

/********************************************Function External to APPEngine******************************/

void ENGAPIPluggableDeviceRegisterConnectiontHandler(_in_ DeviceConnectionHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceRegisterConnectiontHandler"));

        NotifyDeviceConnectionHandler = handler;

        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceRegisterConnectiontHandler"));
    }


void ENGAPIPluggableDeviceRegisterTMSConnectiontHandler(_in_ DeviceConnectionHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceRegisterTMSConnectiontHandler"));

        TMSDeviceConnectionHandler = handler;

        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceRegisterTMSConnectiontHandler"));
    }

void ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler(_in_ StorageDeviceStatusHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler"));

        NotifyStorageDeviceStatusHandler = handler;

        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler"));
    }

void ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler(_in_ StorageDeviceStatusHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler"));

        TMSStorageDeviceStatusHandler = handler;

        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler"));
    }

STATUS ENGAPIPluggableDeviceProcessValidation(_in_ ULONG device_handle, _in_ BOOLEAN operation_mode)
{
    STATUS status = ERROR;

#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
        USHORT                      device_index        = 0;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceProcessValidation"));
        EPGE_DBG(("ENGAPIPluggableDeviceProcessValidation: Input: device_handle [%u] operation_mode[%d]", device_handle, operation_mode));

        if(operation_mode == TRUE)
        {
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);
            if(status == OK)
            {
                f_pluggable_device_container->master_device_list->plug_device[device_index].is_validation_initiated = TRUE;
                if(f_pluggable_device_container->master_device_list->plug_device[device_index].xtv_device.xtv_device_info.xtv_notified == TRUE)
                {
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
                EPGE_DBG(("Calling XTVDEVICEVALIDATION_Start with Input : device_handle [%u]", device_handle));
                status = XTVDEVICEVALIDATION_Start(device_handle);
                EPGE_DBG(("XTVDEVICEVALIDATION_Start : returned : Status[%d]", status));
#endif /*EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING*/
                }
            }
        }
        else
        {
            /*Currently Cancel validation is not required to be handle in Engine*/
        EPGE_DBG(("ENGAPIPluggableDeviceProcessValidation :Currently Cancel "
        "validation is not required to be handle in Engine"));
        }

        EPGE_DBG(("ENGAPIPluggableDeviceProcessValidation return Status [%d]", status));
        EPGE_EXIT_DBG(("ENGAPIPluggableDeviceProcessValidation "));

#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

    return status;
}


STATUS ENGAPIPluggableDeviceGetStorageDeviceMode(_in_ ULONG device_handle, _out_ DEVICE_MODE* device_mode)
    {
        STATUS                          status          = ERROR;
        USHORT                          device_index    = 0;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetStorageDeviceMode"));
        EPGE_DBG(("ENGAPIPluggableDeviceGetStorageDeviceMode: Input: device_handle [%u] ", device_handle));

        if(device_mode != NULL)
        {
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);

            if(status == OK)
            {
                *device_mode = f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode;
                EPGE_DBG(("ENGAPIPluggableDeviceGetStorageDeviceMode: return device_mode[%d]", *device_mode));
            }
            else if(f_itv_exit_pluggable_device.device_handle != ILLEGAL_DEVICE_HANDLE)
         {
                status = OK;
             *device_mode = f_itv_exit_pluggable_device.device_mode;
         }
    }

        EPGE_DBG(("ENGAPIPluggableDeviceGetStorageDeviceMode: return status[%d]", status));
        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceGetStorageDeviceMode"));
        return status;
    }

STATUS ENGAPIPluggableDeviceSetStorageDeviceMode(_in_ ULONG device_handle, _in_ USHORT device_mode, _in_ BOOLEAN proceed)
{
    STATUS  status          = ERROR;
#ifdef FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV
    USHORT device_index = 0;
#endif
    EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceSetStorageDeviceMode"));
    EPGE_DBG(("ENGAPIPluggableDeviceSetStorageDeviceMode : Input : device_handle [%u] device_mode[%d] proceed [%d]",
    device_handle, device_mode, proceed));

    if ((device_mode == DEVICE_MODE_PVR) || (device_mode == DEVICE_MODE_EXPANSION))
    {
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
        status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(device_handle, device_mode, proceed);
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
    }
#ifdef FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV
    else if (device_mode == DEVICE_MODE_INITIATE_PVR)
    {
        status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle,&device_index);
        if (status == OK)
        {
            f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode = device_mode;
            status = APIPnPSetDeviceUsage( PNP_DEVICE_USAGE_TYPE_PVR,device_handle );
        }
    }
#endif
#ifdef FEATURE_USB_MEDIAPLAYBACK_SUPPORT
    else if (device_mode == DEVICE_MODE_MEDIAPLAYBACK)
    {
        if(TRUE == proceed)
        {
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle,&device_index);
            if (status == OK)
            {
                f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode = device_mode;
                status = APIPnPSetDeviceUsage ( PNP_DEVICE_USAGE_TYPE_MEDIA_PLAYBACK ,device_handle );
            }
        }
        else    /*Safe Removal*/
        {
            EPGE_DBG(("ENGAPIPluggableDeviceSetStorageDeviceMode: Un mounting device with device_handle[%u] ", device_handle));
            status = APIPnPUnmountDevice(device_handle);
            if(status == OK)
            {
                f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode = DEVICE_MODE_NONE;
                EPGE_DBG(("ENGAPIPluggableDeviceCreateDeviceList: Un mounting device with device_handle[%u] successful ", device_handle));
            }
            else
            {
                EPGE_DBG(("ENGAPIPluggableDeviceCreateDeviceList: Un mounting device with device_handle[%u] failed with status[%u] ", device_handle,status));
            }
        }
    }
#endif
    EPGE_DBG(("ENGAPIPluggableDeviceSetStorageDeviceMode return Status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIPluggableDeviceSetStorageDeviceMode"));
    return status;
}

STATUS ENGAPIPluggableDeviceFormat(_in_ ULONG device_handle, _in_ BOOLEAN format_mode, _in_ BOOLEAN reboot_required)
    {
        STATUS  status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceFormat"));
        EPGE_DBG(("ENGAPIPluggableDeviceFormat : Input : device_handle[%u] format_mode[%d] reboot_required[%d]",
            device_handle, format_mode, reboot_required));

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
        status = XTVPLUGGABLEDEVICE_DeviceFormat(device_handle, format_mode, reboot_required);
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */

        EPGE_DBG(("ENGAPIPluggableDeviceFormat return Status [%d]", status));
        EPGE_EXIT_DBG(("ENGAPIPluggableDeviceFormat "));
        return status;
    }

/*Function to create filtered device list.*/
STATUS ENGAPIPluggableDeviceCreateDeviceList(_in_ ENG_DEVICE_FILTER*filter, _out_ USHORT *list_size)
    {
        STATUS                      status      = ERROR;
        BOOLEAN                     list_found  = FALSE;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceCreateDeviceList"));

        if((list_size != NULL) && (filter != NULL))
        {
            EPGE_DBG(("ENGAPIPluggableDeviceCreateDeviceList: Input: bus_type [%d] device_type [%d]", filter->bus_type, filter->device_type));
            list_found = CheckIfDeviceListAlreadyExist(filter);
            if(list_found == TRUE)
            {
                *list_size = f_pluggable_device_container->filter_device_list->list_size;
                status = OK;
                EPGE_DBG(("ENGAPIPluggableDeviceCreateDeviceList: Returning the already existing list of size[%d]", *list_size));
            }
            else
            {
                if(f_pluggable_device_container->filter_device_list->is_valid != TRUE)
                {
                    status = PopulateFilteredDeviceList(filter,list_size);
                    EPGE_DBG(("ENGAPIPluggableDeviceCreateDeviceList: New List of size %d is created", *list_size));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR : ENGAPIPluggableDeviceCreateDeviceList : cannot fill device list size, as list_size parameter is NULL"));
        }
        EPGE_DBG(("ENGAPIPluggableDeviceCreateDeviceList: return list_size [%d] Status [%d]", *list_size, status));
        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceCreateDeviceList"));
        return status;
    }

/*Function to destroy filtered device list.*/
STATUS ENGAPIPluggableDeviceDestroyDeviceList(void)
{
    STATUS                      status      = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceDestroyDeviceList"));

    if(f_pluggable_device_container->filter_device_list->is_valid == TRUE)
    {
        f_pluggable_device_container->filter_device_list->list_size = 0;
        f_pluggable_device_container->filter_device_list->is_valid = FALSE;
        f_pluggable_device_container->filter_device_list->filter.bus_type = ENG_BUS_TYPE_UNKNOWN;
        f_pluggable_device_container->filter_device_list->filter.device_type = ENG_DEVICE_TYPE_ANY;
        status = OK;
    }
    EPGE_DBG(("ENGAPIPluggableDeviceDestroyDeviceList: return Status [%d] ", status));
    EPGE_EXIT_DBG((" ENGAPIPluggableDeviceDestroyDeviceList"));
    return status;
}

/*Function to get device information from filtered device list index.*/
STATUS ENGAPIPluggableDeviceGetDeviceFromIndex(_in_ USHORT device_index, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        STATUS                      status          = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetDeviceFromIndex"));
        EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceFromIndex: Input: device_index [%d]", device_index));

        if(plug_device != NULL)
        {
            if((f_pluggable_device_container->filter_device_list->is_valid == TRUE) && (device_index < f_pluggable_device_container->filter_device_list->list_size))
            {
             EPGE_DBG(("calling GetDeviceFromIndex with  Input device_index [%d]", f_pluggable_device_container->filter_device_list->device_list[device_index]));
                status = GetDeviceFromIndex(f_pluggable_device_container->filter_device_list->device_list[device_index], plug_device);
                EPGE_DBG(("GetDeviceFromIndex: returned : status [%d]", status));
            }
        }
        EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceFromIndex: return Status [%d] ", status));
        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceGetDeviceFromIndex"));
        return status;
    }

/*Function to get device information from cached master device list with respect to  device handle.*/
STATUS ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(_in_ ULONG device_handle, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        STATUS                      status      = ERROR;
        USHORT                      count       = 0;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetDeviceFromDeviceHandle"));
        EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceFromDeviceHandle: Input: device_handle [%u] ", device_handle));

        if(plug_device != NULL)
        {
            if(f_pluggable_device_container->master_device_list->list_size > 0)
            {
                for(count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++ )
                {
                    if(f_pluggable_device_container->master_device_list->plug_device[count].device_handle == device_handle)
                    {
                        *plug_device = f_pluggable_device_container->master_device_list->plug_device[count];
                        status = OK;
                        break;
                    }
                }
            }
        }
        EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceFromDeviceHandle: return Status[%d]", status));
        EPGE_EXIT_DBG((" ENGAPIPluggableDeviceGetDeviceFromDeviceHandle"));
        return status;
    }

/*Function to find the device index in filterd device list.*/
BOOLEAN ENGAPIPluggableDeviceFindDeviceByDeviceHandle(_in_ ULONG device_handle, _out_ USHORT *device_index)
    {
        BOOLEAN                     found               = FALSE;
        USHORT                      count               = 0;
        USHORT                      filter_list_index   = 0;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceFindDeviceByDeviceHandle"));
        EPGE_DBG(("ENGAPIPluggableDeviceFindDeviceByDeviceHandle : Input : device_handle[%u] ", device_handle));

        if(f_pluggable_device_container->filter_device_list->is_valid == TRUE)
        {
            for(count = 0; count < f_pluggable_device_container->filter_device_list->list_size; count++ )
            {
                filter_list_index = f_pluggable_device_container->filter_device_list->device_list[count];
                if(f_pluggable_device_container->master_device_list->plug_device[filter_list_index].device_handle == device_handle)
                {
                    found = TRUE;
                    *device_index = count;
                    break;
                }
            }
        }
    EPGE_DBG(("ENGAPIPluggableDeviceFindDeviceByDeviceHandle return found [%d] device_index[%d] ",
        found, *device_index));
        EPGE_EXIT_DBG(("ENGAPIPluggableDeviceFindDeviceByDeviceHandle "));
        return found;
    }

STATUS ENGAPIPluggableGetValidationMode(_out_ UBYTE *validation_mode)
{
    STATUS                          status                      = ERROR;
    NVRAM_STORAGE_DEVICE_CONTROL    nv_storage_device_control   = {0,0,{0}};

    EPGE_ENTRY_DBG((" ENGAPIPluggableGetValidationMode "));

    if(validation_mode != NULL)
    {
        status = STORAGE_GetStorageDeviceControl(&nv_storage_device_control);
        if (OK == status)
        {
            *validation_mode = nv_storage_device_control.validation_mode;
        }
    }

    EPGE_DBG(("ENGAPIPluggableGetValidationMode: returned : status [%d], validation mode [%d] ",
        status, *validation_mode));
    EPGE_EXIT_DBG((" ENGAPIPluggableGetValidationMode "));
    return status;
}

STATUS ENGAPIPluggableSetValidationMode(_in_ UBYTE validation_mode)
{
    STATUS                          status                      = ERROR;
    NVRAM_STORAGE_DEVICE_CONTROL    nv_storage_device_control   = {0,0,{0}};

    EPGE_ENTRY_DBG((" ENGAPIPluggableSetValidationMode "));
    EPGE_DBG(("ENGAPIPluggableGetValidationMode: Validation mode is [%d] ",
                                                            validation_mode));

    status = STORAGE_GetStorageDeviceControl(&nv_storage_device_control);

    if (OK == status)
    {
        nv_storage_device_control.validation_mode = validation_mode;
        status = STORAGE_PutStorageDeviceControl(&nv_storage_device_control);
    }

    EPGE_DBG(("ENGAPIPluggableSetValidationMode: returned : status = [%d] ", status));
    EPGE_EXIT_DBG((" ENGAPIPluggableSetValidationMode "));
    return status;
}

/*Note:- This function  needs to use only when an ITV transition has happend,
        due to EV_PNP_DEVICE_ATTACH/EV_PNP_DEVICE_DETACH ITV exit event. */
STATUS ENGAPIPluggableDeviceGetITVExitDeviceInfo(_out_ ENG_PLUGGABLE_DEVICE* plug_device)
    {
        STATUS      status          = ERROR;
        ULONG       itv_exit_event  = EV_NONE;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceInfo"));

    if (plug_device == NULL)
        {
            EPGE_ERROR_DBG(("ERROR : plug_device is NULL "));
        EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceInfo "));
        return status;
    }

    itv_exit_event  = ENGAPIAppStateGetLastITVExitEvent();
    EPGE_DBG(("ENGAPIAppStateGetLastITVExitEvent : returned :  itv_exit_event[%d]", itv_exit_event));

    if ((itv_exit_event == EV_PNP_DEVICE_ATTACH) || (itv_exit_event == EV_PNP_DEVICE_DETACH))
    {
        *plug_device = f_itv_exit_pluggable_device;
          status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR : Last ITV exit reason code is not "
            "ITV_EXIT_REASON_DEVICE_ATTACHED/ITV_EXIT_REASON_DEVICE_DETACHED "));
    }

    EPGE_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceInfo return status[%d] "
        "device_handle [%d]", status, plug_device->device_handle));

    EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceInfo "));
    return status;
}

STATUS ENGAPIPluggableDeviceGetITVExitDeviceType(_out_ ENG_DEVICE_TYPE *device_type)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceType"));

    if (device_type == NULL)
        {
            EPGE_ERROR_DBG(("ERROR : device_type is NULL "));
        EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceType "));
        return status;
    }

    *device_type = f_itv_exit_pluggable_device.device_type;
    status = OK;
    EPGE_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceType "
        "return status[%d] device_type[%d]", status, *device_type));

    EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetITVExitDeviceType "));
    return status;
}

STATUS ENGAPIPluggableDeviceGetMassStorageDeviceStatus(_out_ STORAGE_DEVICE_STATUS *device_status)
{
    STATUS status = ERROR;
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
    ENG_DEVICE_FILTER filter = {0};
    USHORT count = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    XULONG capability = XDEVMAN_LD_CAPABILITY_PVR;
#endif

    EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetMassStorageDeviceStatus"));

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
    filter.device_type = ENG_DEVICE_TYPE_MASS;
    filter.bus_type = ENG_BUS_TYPE_USB | ENG_BUS_TYPE_SATA | ENG_BUS_TYPE_ESATA;

    if (f_pluggable_device_container->master_device_list->list_size > 0)
    {
        plug_device = f_pluggable_device_container->master_device_list->plug_device;

        for (count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++)
        {
            if (plug_device[count].device_type == filter.device_type)
            {
                if ((filter.bus_type & plug_device[count].bus_type) == plug_device[count].bus_type)
                {
                    if (OK == XTVPLUGGABLEDEVICE_GetDeviceCapbility(plug_device[count].xtv_device.xtv_device_info.xtv_physical_handle, &capability))
                    {
                        status = XTVPLUGGABLEDEVICE_GetDeviceStatus(plug_device[count].xtv_device.xtv_device_info.xtv_physical_handle, device_status);
                        EPGE_DBG(("ENGAPIPluggableDeviceGetMassStorageDeviceStatus: device_status = %d", *device_status));
                        break;
                    }
                }
            }
        }
     }
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */

    EPGE_DBG(("ENGAPIPluggableDeviceGetMassStorageDeviceStatus: status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetMassStorageDeviceStatus"));
    return status;
}


STATUS ENGAPIPluggableDeviceGetDeviceStatus(_in_ ULONG core_device_handle,
    _out_ STORAGE_DEVICE_STATUS *device_status)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetDeviceStatus"));

    status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(core_device_handle, &plug_device);

    if (status == OK)
    {
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
        status = XTVPLUGGABLEDEVICE_GetDeviceStatus(
            plug_device.xtv_device.xtv_device_info.xtv_physical_handle, device_status);
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */
    }

    EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceStatus: status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetDeviceStatus "));
    return status;
}

STATUS ENGAPIPluggableDeviceGetDevicePartitionType(_in_ ULONG core_device_handle,
    _out_ PNP_PARTITION_TYPE *partition_type)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetDevicePartitionType"));
    EPGE_DBG(("ENGAPIPluggableDeviceGetDevicePartitionType: device_handle = %d", core_device_handle));
    if(partition_type!=NULL)
    {
        status = APIPnPGetDevicePartitionType( core_device_handle,partition_type );
        EPGE_DBG(("ENGAPIPluggableDeviceGetDevicePartitionType: status = %d, Partition Type = %d", status,*partition_type));
    }
    EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetDevicePartitionType "));
    return status;
}

STATUS ENGAPIPluggableDeviceGetDeviceInfo(_in_ ULONG device_handle,
    _in_ USHORT partition_type,
    _out_ DISKSPACE_INFO *disk_space)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceInfo: device_handle = %d,"
        "partition_type = %d", device_handle, partition_type));
    status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(device_handle, &plug_device);

    if( (plug_device.device_mode == DEVICE_MODE_PVR) ||
        (plug_device.device_mode == DEVICE_MODE_EXPANSION) )
    {
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
        xstatus = XTVPLUGGABLEDEVICE_GetDiskSpaceInfo(partition_type,
            plug_device.xtv_device.xtv_device_info.xtv_physical_handle, disk_space);
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */
    }

    if (xstatus == XSTATUS_OK)
    {
        status = OK;
    }
    EPGE_DBG(("ENGAPIPluggableDeviceGetDeviceInfo: status = %d", status));
    return status;
}

STATUS ENGAPIPluggableDeviceGetActualFreeDiskSize(_in_ USHORT partition_type, _out_ XULONG* disk_size)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
    xstatus = XTVPLUGGABLEDEVICE_GetActualFreeDiskSize(partition_type, disk_size);
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */

    if (xstatus == XSTATUS_OK)
    {
        status = OK;
    }
    EPGE_DBG(("ENGAPIPluggableDeviceGetActualFreeDiskSize: status = %d", status));
    return status;
}

void ENGAPIPluggableDeviceDestroyDevListOnAppExit(void)
{
    if (ENGAPIStatesGetApplicationType() == A_ITV)
    {
        ENGAPIPluggableDeviceDestroyDeviceList();
    }
}

/********************************************Function Internal to APPEngine******************************/

/* Function to initialize pluggable device container. */
STATUS PLUGGABLEDEVICE_Init(void)
    {
        STATUS  status  = OK;

        if(f_pluggable_device_container == NULL)
        {
            memset(&f_pluggable_device, 0, sizeof(PLUGGABLE_DEVICE_CONTAINER));
            memset(&f_filter_device_list, 0, sizeof(FILTERED_DEVICE_LIST));
            f_pluggable_device.master_device_list = &f_master_device_list;
            f_pluggable_device.filter_device_list = &f_filter_device_list;

            f_pluggable_device_container = &f_pluggable_device;
            /* Initilize itv exit device info */
            ClearITVExitDeviceInfo();
            InitializeEngineDeviceList();
            EPGE_DBG(("PLUGGABLEDEVICE_Init: pluggable device module is initialized "));
        }
        else
        {
            EPGE_DBG(("PLUGGABLEDEVICE_Init: pluggable device module has already initialized "));
        }
        return status;
    }

/* Function to get pluggable device container. */
PLUGGABLE_DEVICE_CONTAINER* PLUGGABLEDEVICE_GetPluggableDeviceContainer(void)
    {
        return f_pluggable_device_container;
    }

STATUS PLUGGABLEDEVICE_Handler (_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    EPGE_DBG(("Event 0x%08X captured by PLUGGABLEDEVICE_Handler", event));

    switch (event)
    {
    case EV_PNP_DEVICE_ATTACH:
    case EV_PNP_DEVICE_DETACH:
        ConnectionHandler(event, payload);
        status = OK;
        break;
    case EV_MSTG_RESULT_AVAILABLE:
#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    case AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT:
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
#ifdef FEATURE_USB_XTVLITE
        XTVDEVICEVALIDATION_Handler(event, payload);
        status = OK;
#endif /* FEATURE_USB_XTVLITE */
        break;
    default:
        EPGE_DBG(("Event 0x%08X not serviced by PLUGGABLEDEVICE_Handler", event));
        status = STATUS_CONTINUE;
        break;
    }
    /* WIFI event are also being posted as an PNP event and it need to be capture by wifi handler
       So allowing further check for events in the default event handler and returning STATUS_CONTINUE
       as default case in order to receive WIFI pnp event in wifi event Handler*/
    return status;
}

void PLUGGABLEDEVICE_NotifyStorageDeviceStatus(_in_ ULONG device_handle, _in_ ULONG device_status)
{
    EPGE_DBG(("PLUGGABLEDEVICE_NotifyStorageDeviceStatus: Input - device_handle [%u]  device_status [%u]", device_handle, device_status));

    /* Notify to RNC appengine adaptor */
    if (TMSStorageDeviceStatusHandler != NULL)
    {
        TMSStorageDeviceStatusHandler(device_handle, device_status);
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR : PLUGGABLEDEVICE_NotifyStorageDeviceStatus : cannot notify Storage device status to EPG, as handler is not registered"));
    }

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    if (device_status == STORAGE_DEVICE_DEACTIVATED)
    {
        f_white_list_validation = FALSE;
    }
#endif

    if (NotifyStorageDeviceStatusHandler != NULL)
    {
        NotifyStorageDeviceStatusHandler(device_handle, device_status);
    }
    else
    {
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
        /* if itv app does not register for this notification, exit the app for STORAGE_DEVICE_UNORDERLY_DEACTIVATED */
        if ((device_status == STORAGE_DEVICE_UNORDERLY_DEACTIVATED) && (A_ITV == ENGAPIStatesGetApplicationType()))
        {
            HandleITVExit((ULONG)device_handle, ITV_EXIT_REASON_DEVICE_UNORDERLY_DEACTIVATED);
            EPGE_DBG(("PLUGGABLEDEVICE_NotifyStorageDeviceStatus: HandleITVExit called for device_handle [%u]",device_handle));
        }
        else
#endif
        {
            EPGE_ERROR_DBG(("ERROR : PLUGGABLEDEVICE_NotifyStorageDeviceStatus : cannot notify Storage device status to EPG, as handler is not registered"));
        }
    }
}


STATUS PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(_in_ ULONG device_handle, _out_ USHORT *device_index)
{
    STATUS                      status          = ERROR;
    USHORT                      count           = 0;

    EPGE_DBG(("PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle"));

    for(count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++)
    {
        if (f_pluggable_device_container->master_device_list->plug_device[count].device_handle == device_handle)
        {
            *device_index = count;
            status = OK;
            break;
        }
    }
    EPGE_DBG(("PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle : return : status [%d]", status));
    return status;
}

STATUS PLUGGABLEDEVICE_UpdateDeviceModeInCachedDeviceList(_in_ ULONG core_device_handle, _in_ DEVICE_MODE device_mode)
{
    STATUS status          = ERROR;
    USHORT                          device_index    = 0;
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    ULONG restricted_pvr = 0x00;
#endif

    EPGE_DBG((" PLUGGABLEDEVICE_UpdateDeviceModeInCachedDeviceList : Input : core_device_handle[%u] device_mode[%d]", core_device_handle, device_mode));

    status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);

    if (status == OK)
    {
        f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode = device_mode;

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
        /*Update the restricted PVR fetaure with PVR device to LPS, PPM uses this during remote bookings*/
        PLUGGABLEDEVICE_GetRestrictedPVRFeatures(&restricted_pvr);
            XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_RESTRICTED_PVR_FEATURE,
            &restricted_pvr);
#endif
    }

    EPGE_DBG((" PLUGGABLEDEVICE_UpdateDeviceModeInCachedDeviceList : returned : status[%d] ", status));
    return status;
}

STATUS PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList(_in_ ULONG core_device_handle,
                                _in_ STORAGE_DEVICE_STATUS storage_device_status, _in_ USHORT error_reason)
{
    STATUS                          status          = ERROR;
    USHORT                          device_index    = 0;
    DEVICE_ERROR                    last_error      = DEVICE_ERROR_NONE;

    EPGE_DBG((" PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList : Input : core_device_handle[%u] storage_device_status[%u]",
        core_device_handle, storage_device_status));

    status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle, &device_index);
    f_pluggable_device_container->master_device_list->plug_device[device_index].last_error_reason= DEVICE_ERROR_NONE;

    if (status == OK)
    {
        switch(storage_device_status)
        {
            case STORAGE_DEVICE_MOUNTING_FAIL:
                last_error = DEVICE_ERROR_MOUNTING_FAIL;
                break;

            case STORAGE_DEVICE_FORMAT_FAIL:
                last_error = DEVICE_ERROR_FORMAT_FAIL;
                f_pluggable_device_container->master_device_list->plug_device[device_index].last_error_reason =
                                            SYSTEM_GetErrorReasonFromXTVErrorReason (error_reason);
                break;

            case STORAGE_DEVICE_ACTIVATION_FAIL:
                last_error = DEVICE_ERROR_ACTIVATION_FAIL;
                break;

            case STORAGE_DEVICE_DEACTIVATION_FAIL:
                last_error = DEVICE_ERROR_DEACTIVATION_FAIL;
                break;

            case STORAGE_DEVICE_NOT_COMPATIBLE:
                last_error = DEVICE_ERROR_NOT_COMPATIBLE;
                f_pluggable_device_container->master_device_list->plug_device[device_index].last_error_reason =
                                            SYSTEM_GetErrorReasonFromXTVErrorReason (error_reason);
                break;

            default:
                break;
        }
        f_pluggable_device_container->master_device_list->plug_device[device_index].last_error = last_error;
        EPGE_DBG((" PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList : Setting device last error [%d] error reason [%d] at device index[%d] for device_handle[%d] ",
            last_error, f_pluggable_device_container->master_device_list->plug_device[device_index].last_error_reason,
            device_index, f_pluggable_device_container->master_device_list->plug_device[device_index].device_handle));
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR : PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle returned ERROR status"));
    }

    EPGE_DBG((" PLUGGABLEDEVICE_UpdateDeviceLastErrorInCachedDeviceList return status[%d] ", status));
    return status;
}

BOOLEAN PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB (void)
{
    PLUGGABLE_DEVICE_CONTAINER  *container  = NULL;
    USHORT *fixed_rb_dev_list = NULL;
    USHORT fixed_rb_dev_list_size = 0;
    BOOLEAN fixed_rb_dev_found = FALSE;
    USHORT master_device_index    = 0;
    USHORT client_device_index    = 0;

     /* get the list of devices for which fixed RB is defined in client config */
    if (OK == CLIENT_GetFixedRBDeviceList ((void **)&fixed_rb_dev_list, &fixed_rb_dev_list_size))
    {
        EPGE_DBG(("PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB : fixed_dev_list_size = [%d] ", fixed_rb_dev_list_size));
        container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
        /* loop through the cached device list and figure out which device was PVR initialized */
        for (master_device_index = 0; master_device_index < container->master_device_list->list_size; master_device_index++)
        {
            if (container->master_device_list->plug_device[master_device_index].device_mode == DEVICE_MODE_PVR)
            {
                for (client_device_index = 0; client_device_index < fixed_rb_dev_list_size; client_device_index++)
                {
                    if ((ENG_BUS_TYPE)fixed_rb_dev_list[client_device_index] == container->master_device_list->plug_device[master_device_index].bus_type)
                    {
                        fixed_rb_dev_found = TRUE;
                        break;
                    }
                }
                break;
            }
        }
    }
    else
    {
        EPGE_DBG(("PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB : fixed RB devices not found "));
    }
    EPGE_DBG(("PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB : fixed rb PVR device found = [%d] ", fixed_rb_dev_found));
    return fixed_rb_dev_found;
}


#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
static void PLUGGABLEDEVICE_GetRestrictedPVRFeatures(_out_ ULONG *restricted_features)
{
    EPGE_DBG(("PLUGGABLEDEVICE_GetRestrictedPVRFeatures : entry "));

    if (FALSE == PLUGGABLEDEVICE_IsPVRFeatureAllowed(PLUGGABLE_DEVICE_FEATURE_XPUSH))
    {
        *restricted_features |= PLUGGABLE_DEVICE_FEATURE_XPUSH;
    }
    if (FALSE == PLUGGABLEDEVICE_IsPVRFeatureAllowed(PLUGGABLE_DEVICE_FEATURE_REMOTE_BOOKING))
    {
        *restricted_features |= PLUGGABLE_DEVICE_FEATURE_REMOTE_BOOKING;
    }
    EPGE_DBG(("PLUGGABLEDEVICE_GetRestrictedPVRFeatures : Allowed restricted_features = 0x%x ", *restricted_features));
}
#endif

BOOLEAN PLUGGABLEDEVICE_IsPVRFeatureAllowed (_in_ ENG_PLUGGABLE_DEVICE_PVR_FEATURE feature)
{
    PLUGGABLE_DEVICE_CONTAINER  *container  = NULL;
    ENG_RESTRICTED_PVR_DEVICE_INFO *dev_list = NULL;
    USHORT master_device_index    = 0;
    USHORT client_device_index    = 0;
    USHORT dev_list_size = 0;
    BOOLEAN status = TRUE;

    EPGE_DBG(("PLUGGABLEDEVICE_IsPVRFeatureAllowed : entry "));

    /* get the list of devices for which PVR features are restricted */
    if (OK == CLIENT_GetRestrictedPVRFeatureDeviceList ((void **)&dev_list, &dev_list_size))
    {
        EPGE_DBG(("PLUGGABLEDEVICE_IsPVRFeatureAllowed : dev_list_size = [%d] ", dev_list_size));
        container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
        /* loop through the cached device list and figure out which device was PVR initialized */
        for (master_device_index = 0; master_device_index < container->master_device_list->list_size; master_device_index++)
        {
            if (container->master_device_list->plug_device[master_device_index].device_mode == DEVICE_MODE_PVR)
            {
                for (client_device_index = 0; client_device_index < dev_list_size; client_device_index++)
                {
                   if (dev_list[client_device_index].bus_type == container->master_device_list->plug_device[master_device_index].bus_type)
                    {
                       if (feature == (dev_list[client_device_index].feature & feature))
                        {
                            status = FALSE;
                            break;
                        }
                    }
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("PLUGGABLEDEVICE_IsPVRFeatureAllowed : PVR restricted devices not found "));
    }
    EPGE_DBG(("PLUGGABLEDEVICE_IsPVRFeatureAllowed : feature allowed = %d ", status));
    return status;
}

void PLUGGABLEDEVICE_NotifyDeviceConnection(_in_ ULONG device_state, _in_ ULONG device_handle,
    _in_ UBYTE sub_device_type )
{
        APPLICATION_TYPE            application_type                                = A_NONE;
    EPGE_DBG(("NotifyDeviceConnection: Input - device_state [%d]  device_handle [%u] sub_device_type [%d]",
        device_state, device_handle, \
        sub_device_type));

    if(TMSDeviceConnectionHandler != NULL)
    {
        TMSDeviceConnectionHandler(device_state, device_handle, sub_device_type);
        if (device_state == PLUGGABLE_DEVICE_DETACH)
        {
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
            XTVDEVICEVALIDATION_HandleDetach(device_handle);
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
        }
    }
    else
    {
           EPGE_DBG(("PLUGGABLEDEVICE_NotifyDeviceConnection : cannot notify device connection status to Application, as handler is not registered"));
    }

    if (NotifyDeviceConnectionHandler != NULL)
    {
        NotifyDeviceConnectionHandler(device_state, device_handle, sub_device_type);
        if (device_state == PLUGGABLE_DEVICE_DETACH)
        {
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
            XTVDEVICEVALIDATION_HandleDetach(device_handle);
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
        }
    }
    else
    {
        /* if itv app does not register for this notification, exit the app for PLUGGABLE_DEVICE_DETACH or
        PLUGGABLE_DEVICE_ATTACH notification */

        application_type = ENGAPIStatesGetApplicationType();
        if (application_type == A_ITV)
        {
            if (device_state == PLUGGABLE_DEVICE_DETACH)
            {
                HandleITVExit((ULONG)device_handle, EV_PNP_DEVICE_DETACH);
            }
            else if (device_state == PLUGGABLE_DEVICE_ATTACH)
            {
                HandleITVExit((ULONG)device_handle, EV_PNP_DEVICE_ATTACH);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR : NotifyDeviceConnection : cannot notify Device connection"
                " status to EPG, as handler is not registered"));
        }
    }

    if(device_state == PLUGGABLE_DEVICE_ATTACH)
    {
        UpdateDeviceNotifiedToEpg(device_handle,device_state);
    }
}


/********************************************Static Function******************************/
static void InitializeEngineDeviceList(void)
{
    USHORT                      device_index    = 0;
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    ULONG restricted_features = 0x00;
#endif

    EPGE_DBG(("InitializeEngineDeviceList"));
    memset(f_pluggable_device_container->master_device_list,0,sizeof(ENG_DEVICE_LIST));

    for (device_index=0; device_index<EPGE_MAX_NUMBER_OF_PNPDEVICES; device_index++)
    {
        f_pluggable_device_container->master_device_list->plug_device[device_index].device_handle = ILLEGAL_DEVICE_HANDLE;
        f_pluggable_device_container->master_device_list->plug_device[device_index].request_id = ILLEGAL_REQUESTED_ID;
        f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode = DEVICE_MODE_NONE;
        f_pluggable_device_container->master_device_list->plug_device[device_index].xtv_device.xtv_device_info.xtv_physical_handle = ILLEGAL_DEVICE_HANDLE;
    }

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    PLUGGABLEDEVICE_GetRestrictedPVRFeatures(&restricted_features);
    XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_RESTRICTED_PVR_FEATURE,
        &restricted_features);
#endif
    EPGE_DBG(("InitializeEngineDeviceList : Exit"));
}

/* Function to handle device connection notifications.*/
static STATUS ConnectionHandler(_in_ ULONG event, _in_ void *payload)
{
    PL_PNP_DEVICE_STATUS_EX *device_payload                                     = NULL;

    EPGE_DBG(("ConnectionHandler : Input : event[%u]", event));

    device_payload = (PL_PNP_DEVICE_STATUS_EX*)payload;

    if (device_payload == NULL)
    {
        EPGE_ERROR_DBG(("ERROR : ConnectionHandler : payload is NULL"));
        return OK;
    }

    switch(event)
    {
    case EV_PNP_DEVICE_ATTACH:
        EPGE_DBG(("Case: EV_PNP_DEVICE_ATTACH"));
        HandleDeviceAttachNotification(device_payload);
        break;

    case EV_PNP_DEVICE_DETACH:
        EPGE_DBG(("Case: EV_PNP_DEVICE_DETACH"));
        HandleDeviceDetachNotification(device_payload);
        break;

    default:
        EPGE_DBG(("Case: Default"));
        break;
    }

/* Instead of clearing the ITV exit device info on every ITV transition.Clear
it when device attached/removed on EPG */
    ClearITVExitDeviceInfo();

    EPGE_DBG(("PLUGGABLEDEVICE_ConnectionHandler : return Status OK"));
    return OK;
}

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
STATUS PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice(UBYTE device_handle, PL_PNP_DEVICE_STATUS_EX *device_payload)
{
    STATUS status = NOT_OK;
    UBYTE index_x = 0;

    EPGE_ENTRY_DBG(("WIFI_HandleDeviceAttach"));

    if(f_pluggable_device_container != NULL)
    {
        for(index_x = 0;index_x < EPGE_MAX_NUMBER_OF_PNPDEVICES;index_x ++)
        {
            EPGE_DBG(("PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice plug_device[%d].device_type = %d",
                      index_x, f_pluggable_device_container->master_device_list->plug_device[index_x].device_type));
            if((PNP_DEVICE_WIFI == f_pluggable_device_container->master_device_list->plug_device[index_x].device_type) &&
               (device_handle != f_pluggable_device_container->master_device_list->plug_device[index_x].device_handle))
            {
                device_payload->action      = DEVICE_ATTACH;
                device_payload->bus_type    = f_pluggable_device_container->master_device_list->plug_device[index_x].bus_type;
                device_payload->device_no   = f_pluggable_device_container->master_device_list->plug_device[index_x].device_handle;
                device_payload->device_type = f_pluggable_device_container->master_device_list->plug_device[index_x].device_type;

                status = OK;
                break;
            }
        }
    }

    EPGE_DBG(("PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice : status[%d]", status));
    EPGE_EXIT_DBG(("PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice"));
    return status;
}
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

static STATUS HandleDeviceAttachNotification(_in_ PL_PNP_DEVICE_STATUS_EX *device_payload)
{
    STATUS status = ERROR;
    XSTATUS  xstatus = XSTATUS_ERROR;
    USHORT num_of_device = EPGE_MAX_NUMBER_OF_PNPDEVICES;
    USHORT device_index = 0;
    USHORT temp_device_index = 0;
    BOOLEAN notify_app =TRUE;
    BOOLEAN is_validation_start = FALSE;
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
    ENG_PLUGGABLE_DEVICE *device_info = NULL;
    XTV_DEVICE_INFO xtv_device_info = {0};
    UBYTE is_static_pvr_whitelist_enabled = FALSE;
    CLIENT_DEVICE_INFORMATION device_info_local = {0};
    CLIENT_DEVICE_INFORMATION *client_device_info = &device_info_local;
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING  */
    BOOLEAN is_found = FALSE;
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    USHORT wifi_device_index = 0;
#endif

#ifdef FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV
    PNP_PARTITION_TYPE partition_type = PNP_PARTITION_TYPE_NONE;
#endif /* FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV */

    EPGE_DBG(("Case: EV_PNP_DEVICE_ATTACH"));

    for(device_index = 0; device_index < num_of_device; device_index++)
    {
        f_temp_device_info[device_index] = f_pluggable_device_container->master_device_list->plug_device[device_index];
    }

    InitializeEngineDeviceList();
    status =    APIGetPnPDeviceInfoList (f_pnp_device_info,&num_of_device, BUS_TYPE_ANY, PNP_DEVICE_TYPE_ANY);
    EPGE_DBG(("APIGetPnPDeviceInfoList returned. bus_speed[%d] num_of_device [%d] Status [%d]",
        f_pnp_device_info[0].device_info.usb_device_info.bus_speed,num_of_device, status));

    if(status == OK)
    {
        f_pluggable_device_container->master_device_list->list_size = num_of_device;
        f_pluggable_device_container->filter_device_list->is_valid = FALSE;

        for(device_index = 0; device_index < num_of_device; device_index++)
        {
            is_found = FALSE;
            for(temp_device_index = 0; temp_device_index < num_of_device; temp_device_index++)
            {
                if((ULONG)f_pnp_device_info[device_index].device_no == f_temp_device_info[temp_device_index].device_handle)
                {
                    f_pluggable_device_container->master_device_list->plug_device[device_index] = f_temp_device_info[temp_device_index];
                    is_found = TRUE;
                    #ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
                        wifi_device_index = device_index;
                    #endif
                    break;
                }
            }
            if(is_found == FALSE)
            {
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
                status = XTVAPPINIT_PopulateMissedDeviceNotificationOnbootUp();
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */

                status = PopulatePluggableDevice(&f_pnp_device_info[device_index], device_index);
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
                /* if multiple devices are connected, then update the device info for attached device.
                   Here device handles are checked against payload handle so that device information will be
                   updated only for the attached device not, incase of multiple storage devices are attached */
                if ((status == OK) &&  ((PNP_DEVICE_MASS == device_payload->device_type) &&
                    (device_payload->device_no == f_pnp_device_info[device_index].device_no)))
                {
                    device_info = &f_pluggable_device_container->master_device_list->plug_device[device_index];
                    if (TRUE == (XTVAPPINIT_IsXTVDeviceNotified(device_info->device_handle,
                    &xtv_device_info.xtv_notified, &xtv_device_info.xtv_physical_handle,
                    &xtv_device_info.location_type)))
                    {
                        device_info->xtv_device.xtv_device_info = xtv_device_info;
                    }
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
                    SET_DEVICE_STATE(device_index,ENG_STORAGE_DEVICE_STATE_ATTACHED);
#endif
                }
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */
            }
        }
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
        for (device_index = 0; device_index < EPGE_MAX_NUMBER_OF_PNPDEVICES; device_index++)
        {
            if ((f_temp_device_info[device_index].device_type == ENG_DEVICE_TYPE_MASS) &&
                ((f_temp_device_info[device_index].device.storage_device.device_state &
                (ENG_STORAGE_DEVICE_STATE_ACTIVE | ENG_STORAGE_DEVICE_STATE_DETACHED)) == (ENG_STORAGE_DEVICE_STATE_ACTIVE | ENG_STORAGE_DEVICE_STATE_DETACHED)))
            {
                f_pluggable_device_container->master_device_list->plug_device[num_of_device++] = f_temp_device_info[device_index];
                f_pluggable_device_container->master_device_list->list_size = num_of_device;
                break;
            }
        }
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */
    }

    if (PNP_DEVICE_MASS != device_payload->device_type)
    {
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        if(PNP_DEVICE_WIFI == device_payload->device_type)
        {
            /*
             * Wifi device selection and followed operations should happen only when
             *there is no active device, this logic ensures that when multiple wifi
             * devices are available then first attached device will be used for connection
             */
#ifdef FEATURE_WIFI_AP_SUPPORT
            if((INVALID_WIFI_DEVICE_HANDLE == ENGAPIWifiGetWifiDeviceHandle()) || (INVALID_WIFI_DEVICE_HANDLE == ENGAPIWifiAccessPointGetWifiDeviceHandle()))
#else
            if(INVALID_WIFI_DEVICE_HANDLE == ENGAPIWifiGetWifiDeviceHandle())
#endif
            {
                PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                                (ULONG)device_payload->device_no, device_payload->device_type);

                is_found = FindDeviceByDeviceHandleInMasterDeviceList(device_payload->device_no, &wifi_device_index);
                EPGE_DBG(("HandleDeviceAttachNotification  wifi_device_index = %d is_found =%d ", wifi_device_index,is_found));

                if(is_found == TRUE)
                {
                    WIFI_HandleDeviceAttach(device_payload->device_no,
                        &f_pluggable_device_container->master_device_list->plug_device[wifi_device_index].device.wifi_device.wifi_dev_caps);
                }
            }
        }
        else
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
        {
            PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                (ULONG)device_payload->device_no, device_payload->device_type);
        }
    }
    else
    {
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING

#ifdef FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV
        status = APIPnPGetDevicePartitionType(device_payload->device_no,&partition_type);
        if((status == OK) && (partition_type != PNP_PARTITION_TYPE_XTV))
        {
            notify_app = TRUE;
            status = OK;
        }
        else
        {
             status |= XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired( device_info,
             &is_validation_start, &notify_app);
        }
#else
        status |= XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired( device_info,
                                    &is_validation_start, &notify_app);
#endif
#endif
        if (status == OK)
        {
            if (notify_app ==TRUE)
            {
                PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                    (ULONG)device_payload->device_no, device_payload->device_type);
            }

            if(is_validation_start == TRUE)
            {
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
                XTVDEVICEVALIDATION_Start(device_info->device_handle);
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
            }
            /* The below code snippet will execute only for Static PVR feature on IVP platforms */
#if (defined ALIGN_WITH_OVP)  && !(defined FEATURE_USB_XTVLITE)
            /* Reset the white list validation variable, before checking the white list status for
            static PVR */
            f_white_list_validation = FALSE;
            if (OK != CLIENT_IsStaticPVRWhiteListEnabled (&is_static_pvr_whitelist_enabled))
            {
                EPGE_DBG(("CLIENT_IsStaticPVRWhiteListEnabled failed reading from client cfg"));
            }
            else if (is_static_pvr_whitelist_enabled && (device_info->bus_type == ENG_BUS_TYPE_USB))
            {
                /* USB bus speed should be HIGH/SUPER to enable PVR functionality */
                if ((device_info->bus_info.usb_bus_info.bus_speed != ENG_USB_BUS_SPEED_HIGH) &&
                    (device_info->bus_info.usb_bus_info.bus_speed != ENG_USB_BUS_SPEED_SUPER))
                {
                    EPGE_ERROR_DBG(("Static PVR: Whitelist Bus type validation failed bus_speed = %d", device_info->bus_info.usb_bus_info.bus_speed));
                }
                else
                {
                    EPGE_DBG(("Static PVR: Whitelist Bus type is USB"));
                    status = CLIENT_GetUSBWhiteListDeviceList((void **)&client_device_info);
                    EPGE_DBG(("CLIENT_GetWhiteListedDeviceList : returned : status[%d],list_size [%d] ", status, client_device_info->list_size));
                    if (status == OK)
                    {
                        for(device_index = 0; device_index<(client_device_info->list_size); device_index++)
                        {
                            /* Ignored the vendor_id/product_id for the white listed USB device validation,
                               if vendor_id is defined as IGNORE_VENDOR_ID or product_id is defined as IGNORE_PRODUCT_ID */
                            /* NOTE: The ignoring of vendor_id validation is not applicable for Green list cache (NVRAM) and White list update functionality */
                            if (((IGNORE_PRODUCT_ID == client_device_info->usb_device_info [device_index].product_id) ||
                                (device_info->bus_info.usb_bus_info.product_id ==
                                client_device_info->usb_device_info[device_index].product_id)) &&
                                ((IGNORE_VENDOR_ID == client_device_info->usb_device_info [device_index].vendor_id) ||
                                (device_info->bus_info.usb_bus_info.vendor_id ==
                                client_device_info->usb_device_info [device_index].vendor_id)))
                            {
                                EPGE_DBG(("Static PVR: Whitelist Validation SUCCESS"));
                                f_white_list_validation = TRUE;
                                break;
                            }
                        }
                        if (!f_white_list_validation)
                        {
                            xstatus = XTVAPPINIT_EnableMode(XINIT_MODE_FULL_PVR, FALSE);
                            EPGE_DBG(("Static PVR: Whitelist Validation FAILURE and disable PVR mode"));
                            EPGE_DBG(("Static PVR: XTVAPPINIT_EnableMode xstatus = %u", xstatus));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("Static PVR: CLIENT_GetUSBWhiteListDeviceList Failed "));
                    }
                }
            }
            else
            {
                EPGE_DBG(("Static PVR: is_static_pvr_whitelist_enabled = %s", is_static_pvr_whitelist_enabled));
                EPGE_DBG(("Static PVR: Bus type is :%d ", device_info->bus_type));
            }
#endif /* (defined ALIGN_WITH_OVP)  && !(defined FEATURE_USB_XTVLITE) */

        }
    }

    EPGE_DBG(("HandleDeviceAttachNotification return %d",status));
    return status;
}

BOOLEAN PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus(void)
{
    return f_white_list_validation;
}

void PLUGGABLEDEVICE_SetStaticPVRWhitelistValidationStatus(BOOLEAN white_list_validation_status)
{
    XSTATUS  xstatus = XSTATUS_ERROR;

    f_white_list_validation = white_list_validation_status;
    /*For IVP - DVRLITE, setting the permissions with XTV on hotplug
      to enable/disable PVR mode based on the whitelist validation
      as it is not triggered by application, so doing it here*/
#if (defined ALIGN_WITH_OVP)  &&  (defined FEATURE_USB_XTVLITE)
    if (!f_white_list_validation)
    {
        xstatus = XTVAPPINIT_EnableMode(XINIT_MODE_FULL_PVR, FALSE);
        EPGE_DBG(("Disable PVR mode"));
        EPGE_DBG(("Static PVR: XTVAPPINIT_EnableMode xstatus = %u", xstatus));
    }
    else
    {
        xstatus = XTVAPPINIT_EnableMode(XINIT_MODE_FULL_PVR, TRUE);
        EPGE_DBG(("Static PVR: Whitelist Validation SUCCESS and enable PVR mode"));
        EPGE_DBG(("Static PVR: XTVAPPINIT_EnableMode xstatus = %u", xstatus));
    }
#endif
}

static void HandleDeviceDetachNotification(_in_ PL_PNP_DEVICE_STATUS_EX *device_payload)
{
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    STATUS status = ERROR;
    USHORT device_index = 0;
#endif

    f_pluggable_device_container->filter_device_list->is_valid = FALSE;

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    if (PNP_DEVICE_MASS == device_payload->device_type)
    {
        status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_payload->device_no,&device_index);
        if (status == OK)
        {
            SET_DEVICE_STATE(device_index, ENG_STORAGE_DEVICE_STATE_DETACHED);
        }
    }
#endif

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    if (device_payload->device_type == PNP_DEVICE_MASS)
    {
        EPGE_DBG(("Calling HandleDeviceDetach with Input device action [0X%x]  "
        "device handle [%u] sub device type [%d]", device_payload->action,
        device_payload->device_no, device_payload->device_type));

        HandleDeviceDetach(device_payload,device_index);
    }
    else
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */
    {
        EPGE_DBG(("Calling PLUGGABLEDEVICE_NotifyDeviceConnection with Input device state [%d]  "
        "device handle [%u] sub device type [%d]", device_payload->action,
        device_payload->device_no, device_payload->device_type));

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        if(PNP_DEVICE_WIFI == device_payload->device_type)
        {
            /*
             * When detach notification comes then need to check that notification is
             * for currently being used device or not.
             */
            if((device_payload->device_no == ENGAPIWifiGetWifiDeviceHandle()))
            {
                PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                                    (ULONG)device_payload->device_no, device_payload->device_type);
                RemoveDeviceInfoFromCachedDeviceList((ULONG)device_payload->device_no);
                WIFI_HandleDeviceDetach(device_payload->device_no);
            }
        }
        else
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
        {
            PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                                    (ULONG)device_payload->device_no, device_payload->device_type);
            RemoveDeviceInfoFromCachedDeviceList((ULONG)device_payload->device_no);
        }
    }
}

#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
static void HandleDeviceDetach(_in_ PL_PNP_DEVICE_STATUS_EX *device_payload, _in_ USHORT device_index)
{
        /*if the plugged device is already activated, check whether the detach is safe/unsafe*/
    if (TRUE == IsDeviceActive(device_index))
    {
        EPGE_DBG(("HandleDeviceDetach IsDeviceAttachNotifiedToEPG is TRUE"));
                       /* Safe Removal*/
        if (TRUE == IsDeviceSafelyRemoved(device_index))
        {
            EPGE_DBG(("HandleDeviceDetach HDD Safely Removed"));
            PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                        (ULONG)device_payload->device_no, device_payload->device_type);
            RemoveDeviceInfoFromCachedDeviceList((ULONG)device_payload->device_no);
        }
                       /*UnSafe Removal*/
        else
        {
            EPGE_DBG(("HandleDeviceDetach HDD UnSafely Removed"));
            XTVDEVICEVALIDATION_HandleDetach((ULONG)device_payload->device_no);
        }
    }
        /*If device attach was notified to EPG, Notify detach as well */
    else
    {
        /*Attach was notified to EPG*/
        if (TRUE == IsAttachNotifiedToEPG(device_index))
        {
            EPGE_DBG(("HandleDeviceDetach Device Attach is notified to EPG"));
            PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)device_payload->action,
                        (ULONG)device_payload->device_no, device_payload->device_type);
        }
        else
        {
            EPGE_DBG(("HandleDeviceDetach Device Attach not notified to EPG"));
            XTVDEVICEVALIDATION_HandleDetach((ULONG)device_payload->device_no);
        }
        /* Removing device info from cache list was causing issue for next time detection */
    }
}

void PLUGGABLEDEVICE_NotifyDetach(_in_ ULONG core_device_handle)
{
    EPGE_DBG(("PLUGGABLEDEVICE_NotifyDetach core_device_handle[%u] ", core_device_handle));

    PLUGGABLEDEVICE_NotifyDeviceConnection((UBYTE)PLUGGABLE_DEVICE_DETACH,core_device_handle,(UBYTE)PNP_DEVICE_MASS);
    RemoveDeviceInfoFromCachedDeviceList(core_device_handle);
}

BOOLEAN PLUGGABLEDEVICE_IsUnsafelyRemoved(_in_ USHORT device_index)
{
    BOOLEAN is_unsafe_removal = FALSE;

    if ((f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.device_state
          & (ENG_STORAGE_DEVICE_STATE_ACTIVE | ENG_STORAGE_DEVICE_STATE_DETACHED)) == (ENG_STORAGE_DEVICE_STATE_ACTIVE | ENG_STORAGE_DEVICE_STATE_DETACHED))
    {
        is_unsafe_removal = TRUE;
    }

    return is_unsafe_removal;
}

static BOOLEAN IsDeviceActive(_in_ USHORT device_index)
{
    BOOLEAN is_device_active = FALSE;

    EPGE_DBG(("IsDeviceActive device_index[%d] device state[0X%x] device type [%u]",
        device_index,f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.device_state,
        f_pluggable_device_container->master_device_list->plug_device[device_index].device_type));

    if ((f_pluggable_device_container->master_device_list->plug_device[device_index].device_type == ENG_DEVICE_TYPE_MASS) &&
        ((f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.device_state
           & ENG_STORAGE_DEVICE_STATE_ACTIVE) == ENG_STORAGE_DEVICE_STATE_ACTIVE))
    {
        is_device_active = TRUE;
    }

    EPGE_DBG(("IsDeviceActive is_device_active[%d]", is_device_active));
    return is_device_active;
}

static BOOLEAN IsAttachNotifiedToEPG(_in_ USHORT device_index)
{
    BOOLEAN is_epg_notified = FALSE;

    EPGE_DBG(("IsAttachNotifiedToEPG device_index[%d]", device_index));

    if (((f_pluggable_device_container->master_device_list->plug_device[device_index].device_type == ENG_DEVICE_TYPE_MASS) || 
        (f_pluggable_device_container->master_device_list->plug_device[device_index].device_type == ENG_DEVICE_TYPE_CAM)) && 
        (f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.is_epg_notified == TRUE))
    {
        is_epg_notified = TRUE;
    }

    EPGE_DBG(("IsAttachNotifiedToEPG is_epg_notified[%d]", is_epg_notified));
    return is_epg_notified;
}

static BOOLEAN IsDeviceSafelyRemoved(_in_ USHORT device_index)
{
    BOOLEAN is_safe_removal = FALSE;

    EPGE_DBG(("IsDeviceSafelyRemoved  device_index[%d]", device_index));
    if ((f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.device_state
                & (ENG_STORAGE_DEVICE_STATE_REMOVAL_INITIATED | ENG_STORAGE_DEVICE_STATE_REMOVE_COMPLETED)) == (ENG_STORAGE_DEVICE_STATE_REMOVAL_INITIATED | ENG_STORAGE_DEVICE_STATE_REMOVE_COMPLETED))
    {
        is_safe_removal = TRUE;
    }

    EPGE_DBG(("IsDeviceSafelyRemoved is_safe_removal[%d]", is_safe_removal));
    return is_safe_removal;
}
void PLUGGABLEDEVICE_UpdateEngineDeviceState(_in_ USHORT device_index,_in_ ENG_STORAGE_DEVICE_STATE eng_device_state)
{
    EPGE_DBG(("PLUGGABLEDEVICE_UpdateEngineDeviceState device_index[%u] ENG_STORAGE_DEVICE_STATE[0X%x]",
        device_index,eng_device_state));

    SET_DEVICE_STATE(device_index, eng_device_state);
}
#endif /* FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL */

static BOOLEAN CheckIfDeviceListAlreadyExist(_in_ ENG_DEVICE_FILTER *filter)
{
    BOOLEAN                     list_found  = FALSE;

    EPGE_DBG(("CheckIfDeviceListAlreadyExist"));

    if((f_pluggable_device_container->filter_device_list->is_valid == TRUE) &&
        (f_pluggable_device_container->filter_device_list->filter.bus_type == filter->bus_type) &&
        (f_pluggable_device_container->filter_device_list->filter.device_type== filter->device_type))
    {
        list_found = TRUE;
        EPGE_DBG(("CheckIfDeviceListAlreadyExist: List found"));
    }

    EPGE_DBG(("CheckIfDeviceListAlreadyExist:list_found[%d]",list_found));
    return list_found;
}

/*Function to get the device from cached master device list*/
static STATUS GetDeviceFromIndex(_in_ USHORT list_index, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        STATUS                      status      = OK;

        EPGE_DBG(("GetDeviceFromIndex: Input: list_index [%d]", list_index));

        if(list_index < f_pluggable_device_container->master_device_list->list_size)
        {
            *plug_device = f_pluggable_device_container->master_device_list->plug_device[list_index];
        }

        EPGE_DBG(("GetDeviceFromIndex: return : bus_type [%u] device_type [%u] device_handle [%u] status [%d]",
            plug_device->bus_type, plug_device->device_type, plug_device->device_handle, list_index));
        return status;

    }

/*Function to get Engine pluggable device from Core PNP device.Currently this function only support for bus type USB (MHCore limitation)*/
static STATUS PopulatePluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _in_ USHORT device_index)
    {
        STATUS                      status          = ERROR;
        ENG_PLUGGABLE_DEVICE        *plug_device    = NULL;

        EPGE_DBG(("PopulatePluggableDevice"));

        if(pnp_device_info != NULL)
        {
            plug_device = &f_pluggable_device_container->master_device_list->plug_device[device_index];

            plug_device->device_type    = pnp_device_info->device_type;
            plug_device->device_handle  = (ULONG) pnp_device_info->device_no;

            switch (pnp_device_info->bus_type)
            {
                case BUS_TYPE_USB:
                    plug_device->bus_type = ENG_BUS_TYPE_USB;
                    PopulateUSBPluggableDevice (pnp_device_info, plug_device);
                    break;

                case BUS_TYPE_SATA:
                    plug_device->bus_type = ENG_BUS_TYPE_SATA;
                    break;

                case BUS_TYPE_ESATA:
                    plug_device->bus_type = ENG_BUS_TYPE_ESATA;
                    PopulateESATAPluggableDevice (pnp_device_info, plug_device);
                    break;

                case BUS_TYPE_RGMII:
                    plug_device->bus_type = ENG_BUS_TYPE_RGMII;
                    PopulateRGMIIPluggableDevice (pnp_device_info, plug_device);
                    break;

                default:
                    EPGE_DBG(("PopulatePluggableDevice : BusType : DEFAULT!!!! "));
                    plug_device->bus_type = ENG_BUS_TYPE_UNKNOWN;
                    break;
            }

            status = OK;
        }

        EPGE_DBG(("PopulatePluggableDevice : return : status [%d]", status));
        return status;
    }

static void
    PopulateRGMIIPluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        memcpy (&(plug_device->device_name),
                &(pnp_device_info->device_info.rgmii_device_info.device_name),
                ENG_MAX_LENGTH_DEVICE_NAME);

        if (plug_device->device_type == PNP_DEVICE_WIFI)
        {
            plug_device->device.wifi_device.wifi_dev_caps.operating_modes
                = pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.operating_modes;
            plug_device->device.wifi_device.wifi_dev_caps.wps_config_methods
                = pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.wps_config_methods;
            plug_device->device.wifi_device.wifi_dev_caps.features
                = pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.features;
            memcpy(plug_device->device.wifi_device.wifi_dev_caps.uuid, pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.uuid, WIFI_UUID_MAX_LENGTH);
            memcpy(plug_device->device.wifi_device.wifi_dev_caps.dev_mac_addr,pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
            plug_device->device.wifi_device.wifi_dev_caps.estimated_connect_time
                = pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.estimated_connect_time;
            plug_device->device.wifi_device.wifi_dev_caps.estimated_scan_time
                = pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.estimated_scan_time;

#ifdef FEATURE_WIFI_AP_SUPPORT
            plug_device->device.wifi_device.wifi_dev_caps.frequencyBands
                = pnp_device_info->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities.frequencyBands;
#endif
        }
    }

static void
    PopulateUSBPluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        plug_device->bus_info.usb_bus_info.vendor_id        = pnp_device_info->device_info.usb_device_info.vendor_id;
        plug_device->bus_info.usb_bus_info.product_id       = pnp_device_info->device_info.usb_device_info.product_id;
        plug_device->bus_info.usb_bus_info.device_class = pnp_device_info->device_info.usb_device_info.device_class;
        plug_device->bus_info.usb_bus_info.sub_class        = pnp_device_info->device_info.usb_device_info.sub_class;
        plug_device->bus_info.usb_bus_info.protocol     = pnp_device_info->device_info.usb_device_info.protocol;
        plug_device->bus_info.usb_bus_info.bus_speed        = pnp_device_info->device_info.usb_device_info.bus_speed;
        memcpy (&(plug_device->bus_info.usb_bus_info.vendor_name),
            &(pnp_device_info->device_info.usb_device_info.vendor_name), ENG_MAX_LENGTH_USB_VENDOR_NAME);
        memcpy (&(plug_device->bus_info.usb_bus_info.serial_number),
            &(pnp_device_info->device_info.usb_device_info.serial_number), ENG_MAX_LENGTH_USB_SERIAL_NUMBER);
        memcpy (&(plug_device->device_name),
            &(pnp_device_info->device_info.usb_device_info.device_name), MAX_LENGTH_DEVICE_NAME);
        memcpy (&(plug_device->bus_info.usb_bus_info.product_name),
            &(pnp_device_info->device_info.usb_device_info.product_name), ENG_MAX_USB_STR_LENGTH);
        memcpy (&(plug_device->bus_info.usb_bus_info.sysfs_path),
            &(pnp_device_info->device_info.usb_device_info.sysfs_path), ENG_MAX_USB_STR_LENGTH);
        memcpy (&(plug_device->bus_info.usb_bus_info.usb_port),
            &(pnp_device_info->device_info.usb_device_info.usb_port), ENG_MAX_USB_STR_LENGTH);

        if(plug_device->device_type == PNP_DEVICE_MASS)
        {
            plug_device->device.storage_device.sector_count_high
                = pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_high;
            plug_device->device.storage_device.sector_count_low
                = pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_low;
            plug_device->device.storage_device.sector_size
                = pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_size;
            plug_device->device.storage_device.power_state
                = pnp_device_info->device_info.usb_device_info.device_class_info.storage.power_state;
        }

        else if (plug_device->device_type == PNP_DEVICE_TUNER)
        {
            PopulateTunerDeviceFromUSBDeviceInfo(pnp_device_info, plug_device);
        }

        if (plug_device->device_type == PNP_DEVICE_WIFI)
        {
            plug_device->device.wifi_device.wifi_dev_caps.operating_modes
                = pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.operating_modes;
            plug_device->device.wifi_device.wifi_dev_caps.wps_config_methods
                = pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.wps_config_methods;
            plug_device->device.wifi_device.wifi_dev_caps.features
                = pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.features;
            memcpy(plug_device->device.wifi_device.wifi_dev_caps.uuid, pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.uuid, WIFI_UUID_MAX_LENGTH);
            memcpy(plug_device->device.wifi_device.wifi_dev_caps.dev_mac_addr,pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
            plug_device->device.wifi_device.wifi_dev_caps.estimated_connect_time
                = pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.estimated_connect_time;
            plug_device->device.wifi_device.wifi_dev_caps.estimated_scan_time
                = pnp_device_info->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities.estimated_scan_time;
        }
    }

static void PopulateESATAPluggableDevice(_in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        memcpy (&(plug_device->bus_info.esata_bus_info.model_number),
                &(pnp_device_info->device_info.esata_device_info.model_number),
                ENG_MAX_LENGTH_ESATA_MODEL_NUMBER);
        memcpy (&(plug_device->bus_info.esata_bus_info.manufacturerID),
                &(pnp_device_info->device_info.esata_device_info.manufacturer),
                ENG_MAX_LENGTH_ESATA_MANUFACTURER_NUMBER);
        memcpy (&(plug_device->bus_info.esata_bus_info.serial_number),
                &(pnp_device_info->device_info.esata_device_info.serial_number),
                ENG_MAX_LENGTH_ESATA_SERIAL_NUMBER);
        memcpy (&(plug_device->device_name),
                &(pnp_device_info->device_info.esata_device_info.device_name),
                ENG_MAX_LENGTH_ESATA_DEVICE_NAME);
        memcpy (&(plug_device->bus_info.esata_bus_info.firmware_revision),
                &(pnp_device_info->device_info.esata_device_info.firmware_revision_number),
                ENG_MAX_LENGTH_ESATA_FIRMWARE_REVISION_NUMBER);

       if(plug_device->device_type == PNP_DEVICE_MASS)
        {
            plug_device->device.storage_device.sector_count_high
                = pnp_device_info->device_info.esata_device_info.device_class_info.storage.sector_count_high;
            plug_device->device.storage_device.sector_count_low
                = pnp_device_info->device_info.esata_device_info.device_class_info.storage.sector_count_low;
            plug_device->device.storage_device.sector_size
                = pnp_device_info->device_info.esata_device_info.device_class_info.storage.sector_size;
            plug_device->device.storage_device.power_state
                = pnp_device_info->device_info.esata_device_info.device_class_info.storage.power_state;
        }
        EPGE_DBG(("PopulatePluggableDevice : eSATA info : model_num = [%s] , ser_num = [%s] prod_name = [%s] firmware_revision = [%s] ", \
                &plug_device->bus_info.esata_bus_info.model_number, &plug_device->bus_info.esata_bus_info.serial_number, \
                &plug_device->device_name, \
                &plug_device->bus_info.esata_bus_info.firmware_revision));
    }

static void PopulateTunerDeviceFromUSBDeviceInfo(
    _in_ PNP_DEVICE_INFO_EX *pnp_device_info, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    plug_device->device.tuner_device.tuner_type
        = pnp_device_info->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_type;
    plug_device->device.tuner_device.tuner_mode
        = pnp_device_info->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_mode;
    plug_device->device.tuner_device.whitelisted
        = pnp_device_info->device_info.usb_device_info.device_class_info.tuner_info.whitelisted;
}

/*Function to find the device index in Master device list.*/
static BOOLEAN FindDeviceByDeviceHandleInMasterDeviceList(_in_ ULONG device_handle, _out_ USHORT *device_index)
    {
        BOOLEAN                     found               = FALSE;
        USHORT                      count               = 0;


        EPGE_ENTRY_DBG(("FindDeviceByDeviceHandleInMasterDeviceList"));
        EPGE_DBG(("FindDeviceByDeviceHandleInMasterDeviceList : Input : device_handle[%u] ", device_handle));

        for(count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++ )
        {
            if(f_pluggable_device_container->master_device_list->plug_device[count].device_handle == device_handle)
            {
                found = TRUE;
                *device_index = count;
                break;
            }
        }

        EPGE_DBG(("FindDeviceByDeviceHandleInMasterDeviceList return found [%d] device_index[%d] ",
        found, *device_index));
        EPGE_EXIT_DBG(("FindDeviceByDeviceHandleInMasterDeviceList "));
        return found;
    }


static STATUS PopulateFilteredDeviceList (_in_ ENG_DEVICE_FILTER *filter,
                                    _out_ USHORT *list_size)
    {
        USHORT                      device_index    = 0;
        USHORT                      count           = 0;
        STATUS                      status          = OK;

        EPGE_DBG(("PopulateFilteredDeviceList"));

        if (f_pluggable_device_container->master_device_list->list_size > 0)
        {
            EPGE_DBG(("PopulateFilteredDeviceList: master list size[%d]",f_pluggable_device_container->master_device_list->list_size));
            memset(f_pluggable_device_container->filter_device_list,0,sizeof(FILTERED_DEVICE_LIST));
            for (count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++)
            {
                /* Consider only devices with matching device type or any device type */
                if ((f_pluggable_device_container->master_device_list->plug_device[count].device_type ==
                    filter->device_type) || (ENG_DEVICE_TYPE_ANY == filter->device_type))
                {
                    /* Check if USB is considered in the bus type filter */
                    if (f_pluggable_device_container->master_device_list->plug_device[count].bus_type==
                        (filter->bus_type & ENG_BUS_TYPE_USB) )
                    {
                        f_pluggable_device_container->filter_device_list->device_list[device_index++] = count;
                    }
                    /* Check if SATA is considered in the bus type filter */
                    else if (f_pluggable_device_container->master_device_list->plug_device[count].bus_type==
                        (filter->bus_type & ENG_BUS_TYPE_SATA) )
                    {
                        f_pluggable_device_container->filter_device_list->device_list[device_index++] = count;
                    }
                    /* Check if ESATA is considered in the bus type filter */
                    else if (f_pluggable_device_container->master_device_list->plug_device[count].bus_type==
                        (filter->bus_type & ENG_BUS_TYPE_ESATA) )
                    {
                        f_pluggable_device_container->filter_device_list->device_list[device_index++] = count;
                    }
                    /* Check if RGMII is considered in the bus type filter */
                    else if (f_pluggable_device_container->master_device_list->plug_device[count].bus_type ==
                        (filter->bus_type & ENG_BUS_TYPE_RGMII) )
                    {
                        f_pluggable_device_container->filter_device_list->device_list[device_index++] = count;
                    }
                }
            }
            f_pluggable_device_container->filter_device_list->filter            = *filter;
            f_pluggable_device_container->filter_device_list->list_size     = device_index;
            f_pluggable_device_container->filter_device_list->is_valid      = TRUE;
            *list_size = f_pluggable_device_container->filter_device_list->list_size;
        }

        EPGE_DBG(("PopulateFilteredDeviceList: Filtered list size[%d]",*list_size));
        return status;
    }

/*Function to get device from cached master device list*/
STATUS PLUGGABLEDEVICE_GetDeviceFromRequestID(_in_ UBYTE request_id, _out_ ENG_PLUGGABLE_DEVICE *plug_device)
    {
        STATUS                      status          = ERROR;
        USHORT                      count           = 0;

        EPGE_DBG(("PopulateFilteredDeviceList"));


        for(count = 0; count < f_pluggable_device_container->master_device_list->list_size; count ++)
        {
            if(f_pluggable_device_container->master_device_list->plug_device[count].request_id == request_id)
            {
                *plug_device = f_pluggable_device_container->master_device_list->plug_device[count];
                status = OK;
                break;
            }
        }
        EPGE_DBG(("PopulatePluggableDevice : return : status [%d]", status));
        return status;
    }

static STATUS HandleITVExit(_in_ ULONG device_handle, _in_ ULONG event)
    {
        STATUS                          status          = ERROR;
        USHORT                          device_index    = 0;

        status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);

        if(status == OK)
        {
            f_itv_exit_pluggable_device = f_pluggable_device_container->master_device_list->plug_device[device_index];
            EPGE_DBG(("HandleITVExit : exiting ITV to notify the device attach notification"));
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
            if (TRUE == IsDeviceSafelyRemoved(device_index))
#endif
            {
                /*ULive01275738: This is device detach case so remove the device from list*/
                if (event == EV_PNP_DEVICE_DETACH)
                {
                    RemoveDeviceInfoFromCachedDeviceList(device_handle);
                }
            }
            /* ITV is running, exit it and reload EPG */
            ENGAPIAppStateSetLastITVExitEvent(event);
            ApplicationExitInteractive();
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR : PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle returned ERROR status"));
        }

        EPGE_DBG(("HandleITVExit return  status[%d]",status));
        return status;
    }

/*Method to Clear device info, which is cached for providing the device info to EPG on ITV transition. */
static void ClearITVExitDeviceInfo(void)
    {
        memset(&f_itv_exit_pluggable_device,0,sizeof(ENG_PLUGGABLE_DEVICE));
        f_itv_exit_pluggable_device.device_handle = ILLEGAL_DEVICE_HANDLE;
        f_itv_exit_pluggable_device.request_id = ILLEGAL_REQUESTED_ID;
        f_itv_exit_pluggable_device.device_mode = DEVICE_MODE_NONE;

        EPGE_DBG(("ClearITVExitDeviceInfo : ITV exit device information has been cleared"));
    }

static void RemoveDeviceInfoFromCachedDeviceList(_in_ ULONG device_handle)
{
    USHORT device_index = 0;
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    ULONG restricted_features = 0x00;
#endif

    EPGE_DBG(("RemoveDeviceInfoFromCachedDeviceList : Input : device_handle[%u]", device_handle));

        for (device_index = 0; device_index < f_pluggable_device_container->master_device_list->list_size; device_index++)
    {
        if (f_pluggable_device_container->master_device_list->plug_device[device_index].device_handle == device_handle)
        {
            if (device_index < f_pluggable_device_container->master_device_list->list_size-1)
            {
                /* copy the last item to the item removed */
                f_pluggable_device_container->master_device_list->plug_device[device_index] = f_pluggable_device_container->master_device_list->plug_device[f_pluggable_device_container->master_device_list->list_size-1];
                EPGE_DBG(("RemoveDeviceInfoFromCachedDeviceList: device entry for device handle[%d] has been removed", device_handle));
            }
            else
            {
                /* Item removed from last */
                memset(&(f_pluggable_device_container->master_device_list->plug_device[device_index]),0,sizeof(ENG_PLUGGABLE_DEVICE));
                f_pluggable_device_container->master_device_list->plug_device[device_index].device_handle = ILLEGAL_DEVICE_HANDLE;
                f_pluggable_device_container->master_device_list->plug_device[device_index].request_id = ILLEGAL_REQUESTED_ID;
                f_pluggable_device_container->master_device_list->plug_device[device_index].device_mode = DEVICE_MODE_NONE;
                f_pluggable_device_container->master_device_list->plug_device[device_index].xtv_device.xtv_device_info.xtv_physical_handle = ILLEGAL_DEVICE_HANDLE;
                if(f_pluggable_device_container->master_device_list->plug_device[device_index].device_type == ENG_DEVICE_TYPE_MASS)
                {
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
                    f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.report.validation_report.validation_status = VALIDATION_NOT_STARTED;
                    f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.report.validation_report.error_code = DVEC_NONE;
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
                    f_pluggable_device_container->master_device_list->plug_device[device_index].device.storage_device.device_state = ENG_STORAGE_DEVICE_STATE_UNKNOWN;

                }

                EPGE_DBG(("RemoveDeviceInfoFromCachedDeviceList: device entry for device handle[%d] has been removed from last", device_handle));
            }
            /* reduce the list size */
            f_pluggable_device_container->master_device_list->list_size -= 1;
            break;
        }
    }
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
        PLUGGABLEDEVICE_GetRestrictedPVRFeatures(&restricted_features);
        XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_RESTRICTED_PVR_FEATURE,
            &restricted_features);
#endif
}
/*update whether epg has been notified of device */
static void UpdateDeviceNotifiedToEpg(_in_ ULONG core_device_handle, _in_ ULONG device_state)
{
    int count = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;

    for (count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++)
    {
        plug_device = &f_pluggable_device_container->master_device_list->plug_device[count];
        if (((plug_device->device_type == ENG_DEVICE_TYPE_MASS)|| (plug_device->device_type == ENG_DEVICE_TYPE_CAM))&&
            (plug_device->device_handle ==core_device_handle))
        {
                /*update whether epg has been notified of device */
                if(plug_device->device_type == ENG_DEVICE_TYPE_MASS)
                {
                    plug_device->device.storage_device.is_epg_notified = TRUE;
                }

                if(plug_device->device_type == ENG_DEVICE_TYPE_CAM)
                {
                    plug_device->device.usbcam_device.is_epg_notified = TRUE;
                }
                break;
        }
    }
    EPGE_DBG(("UpdateDeviceNotifiedToEpg: is_epg_notified[%d] ",
        plug_device->device.storage_device.is_epg_notified));
}

STATUS PLUGGABLEDEVICE_IsStorageDeviceSupportsFullPVR(ENG_BUS_TYPE bus_type,BOOLEAN *is_full_pvr)
{
    STATUS status = ERROR;
    ENG_DEVICE_FILTER filter = {0};
    ENG_PLUGGABLE_DEVICE plug_device = {0};
    long long GIGA_BYTES = 1000000000;
    long long minimum_pvr_capacity = 0;
    unsigned long long disk_size = 0;

    EPGE_ENTRY_DBG(("PLUGGABLEDEVICE_IsStorageDeviceInFullPVRMode"));

    if(is_full_pvr!=NULL)
    {
        *is_full_pvr = FALSE;
        #ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
        filter.device_type = ENG_DEVICE_TYPE_MASS;
        filter.bus_type=bus_type;
        status = CLIENT_GetStorageDevCapacityForPVR(bus_type, STORAGE_DEVICE_CAPACITY_MINIMUN, PVR_FUNCTIONALITY_TYPE_WITH_RB, &minimum_pvr_capacity);
        if((status == OK) && (OK == PLUGGABLEDEVICE_GetStorageDevice(&filter, &plug_device)))
        {
            disk_size = (unsigned long long) plug_device.device.storage_device.sector_count_low * (unsigned long long)plug_device.device.storage_device.sector_size ;
            minimum_pvr_capacity = minimum_pvr_capacity * GIGA_BYTES;
            if(disk_size >= minimum_pvr_capacity)
            {
                *is_full_pvr = TRUE;
            }
            else
            {
                *is_full_pvr = FALSE;
            }
        }
        else
        {
            status = ERROR;
        }
        #endif
        EPGE_DBG(("PLUGGABLEDEVICE_IsStorageDeviceInFullPVRMode: status[%d] *is_full_pvr[%d]",        status,*is_full_pvr ));
    }
    EPGE_EXIT_DBG(("PLUGGABLEDEVICE_IsStorageDeviceInFullPVRMode"));
    return status;
}


#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
STATUS PLUGGABLEDEVICE_GetStorageDevice(_in_ ENG_DEVICE_FILTER *filter, _out_ ENG_PLUGGABLE_DEVICE *pluggable_device)
{
    STATUS status = ERROR;
    USHORT count = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    XULONG capability = XDEVMAN_LD_CAPABILITY_PVR;

    EPGE_ENTRY_DBG(("PLUGGABLEDEVICE_GetStorageDevice"));

    if ((NULL == filter) || (NULL == pluggable_device))
    {
        return ERROR;
    }

    if (f_pluggable_device_container->master_device_list->list_size > 0)
    {
        plug_device = f_pluggable_device_container->master_device_list->plug_device;

        for (count = 0; count < f_pluggable_device_container->master_device_list->list_size; count++)
        {
            if (plug_device[count].device_type == filter->device_type)
            {
                if ((filter->bus_type & plug_device[count].bus_type) == plug_device[count].bus_type)
                {
                    if (OK == XTVPLUGGABLEDEVICE_GetDeviceCapbility(plug_device[count].xtv_device.xtv_device_info.xtv_physical_handle, &capability))
                    {
                        if ((capability & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR)
                        {
                            *pluggable_device = plug_device[count];
                            status = OK;
                            break;
                        }
                    }
                }
            }
        }
     }
    EPGE_EXIT_DBG(("PLUGGABLEDEVICE_GetStorageDevice"));

    return status;
}
#endif

#ifdef FEATURE_PASSIVE_STANDBY
STATUS PLUGGABLEDEVICE_HandlePassiveStandby(_in_ OPERATING_MODES mode)
{
    STATUS status = OK;

    if (SHUTDOWN_MODE == mode)
    {
        ENGAPIPluggableDeviceDestroyDeviceList();
        f_pluggable_device_container = NULL;
    }
    else if (STANDBY_MODE == mode)
    {
        PLUGGABLEDEVICE_Init();
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
        XTVDEVICEVALIDATION_InitGlobals();
#endif
    }

    return status;
}
#endif /* FEATURE_PASSIVE_STANDBY */

#ifdef FEATURE_USB_CAM
STATUS ENGAPIPluggableDeviceGetUsbCamStatus(_in_ ULONG device_handle, _out_ PLUGGABLE_DEVICE_STATE* device_status)
    {
        STATUS                          status          = ERROR;
        USHORT                          device_index    = 0;
        USHORT                          device_type = ENG_DEVICE_TYPE_ANY;

        EPGE_ENTRY_DBG(("ENGAPIPluggableDeviceGetUsbCamStatus"));
        EPGE_DBG(("ENGAPIPluggableDeviceGetUsbCamStatus: Input: device_handle [%u] ", device_handle));

        if(device_status != NULL)
        {
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);
            if(status == OK)
            {
                device_type = f_pluggable_device_container->master_device_list->plug_device[device_index].device_type;
                EPGE_DBG(("ENGAPIPluggableDeviceGetUsbCamStatus: return device_type[%d]", device_type));

               if(device_type == ENG_DEVICE_TYPE_CAM)
               {
                   *device_status = PLUGGABLE_DEVICE_ATTACH;
                    EPGE_DBG(("ENGAPIPluggableDeviceGetUsbCamStatus: return device_status[%d]", *device_status));
               }
            }
            else if(f_itv_exit_pluggable_device.device_handle != ILLEGAL_DEVICE_HANDLE)
            {
                status = OK;
                device_type = f_itv_exit_pluggable_device.device_type;
                *device_status = DEVICE_STATUS_UNKNOWN;
            }
        }

        EPGE_DBG(("ENGAPIPluggableDeviceGetUsbCamStatus: return status[%d]", status));
        EPGE_EXIT_DBG(("ENGAPIPluggableDeviceGetUsbCamStatus"));
        return status;
}
#endif /*FEATURE_USB_CAM*/

#endif /* FEATURE_PLUGGABLE_DEVICE */

