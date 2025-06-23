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
*  File Name           :  devicevalidation.c                                  *
*  Author              :  Kishor Kunal                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with the device validation        *
*                         process                                             *
*                      :                                                      *
******************************************************************************/

#include <string.h>

#include "type.h"


#include "xtvtypes.h"
#include "xtv1_037.h"
#include "device.h"

#include "apitype.h"
#include "apievent.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apidld.h"
#include "apicaprv.h"
#include "apidev.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram Includes */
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
#include "networksearch.h"
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvappinit.h"
#include "appevent.h"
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

/* For Logger */
#include "applog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XTVDEVICEVALIDATION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif /* (defined _DEBUG  || defined WIN32) */

/* Defines */
/*
 * The wait time value varies for debug and release build because debug build
 * has lot of debug prints and will take much time to process white list file
 * acquisition and parsing. The time out value fixed based on different scenarios
 * like USB validation in bootup, after bootup.
 */
#ifdef _DEBUG
#define MAX_WAIT_TIME_WHITE_LIST_UPDATE (15)
#else
#define MAX_WAIT_TIME_WHITE_LIST_UPDATE (6)
#endif /* _DEBUG */

#define WHITE_LIST_FILE_OBJECT_NAME     ("DVRWL01.DAT")
#define MAX_WHITE_LIST_FILE_OBJECT_URL_LEN  (28)
            /*  MAX_DSMCC_SCHEME_LEN + sizeof(WHITE_LIST_FILE_OBJECT_NAME) +
                MAX_CAROUSEL_ID_LEN + 2 ('/' after carousel id and '\0') */
#define SET_VALIDATION_ERROR_MASK(storage_device, mask)  \
              (storage_device.report.validation_report.error_code |= mask)

/* Enum for holding the white list update error status */
typedef enum _WHITE_LIST_UPDATE_ERROR_REASON
{
    WHITE_LIST_UPDATE_ERROR_NONE                = 0,
    WHITE_LIST_UPDATE_ERROR_DATA                = 1,
    WHITE_LIST_UPDATE_ERROR_TIMEOUT             = 2,
    WHITE_LIST_UPDATE_ERROR_DEVICE_REMOVED      = 3,
    WHITE_LIST_UPDATE_ERROR_DEVICE_NOT_APPROVED = 4
} WHITE_LIST_UPDATE_ERROR_REASON;

/* These are the events that can affect StateMachine  */
typedef enum DEVICE_VALIDATION_EVENT
{
    DVE_DEVICE_DETECTED,
    DVE_UPDATE_REQUIRED,
    DVE_TUNE_TIMEOUT,
    DVE_WRONG_DATA,
    DVE_DEVICE_NOT_APPROVED,
    DVE_DEVICE_APPROVED,
    DVE_DEVICE_DETACH,
    DVE_DEVICE_VALIDATION_FAIL
} DEVICE_VALIDATION_EVENT;

/* StateProc is the function pointer type that is used to represent action type of */
/* each state of our machine.*/

typedef void (*StateProc)(void);

/* StateMachine is a structure which holds the current state pointer. */
/*This is just a forward declaration for the next typedef */
typedef struct _STATE_MACHINE {
    DEVICE_VALIDATION_STATES current_state;
    DEVICE_VALIDATION_EVENT event;
    void (*StateProc)(ULONG device_handle);
    DEVICE_VALIDATION_STATES next_state;
}DEVICE_VALIDATION_STATE_MACHINE;

/* Structure for holding white list update information */
typedef struct _WHITE_LIST_UPDATE_INFO
{
    ULONG device_handle[EPGE_MAX_NUMBER_OF_PNPDEVICES];
    OBJ_TAG tag;
    BOOLEAN is_in_progress;
                        /* TRUE - if white list update started
                         * FALSE - if white list update not started */
    BOOLEAN timer_enabled;
                        /* TRUE - Timer in running state
                         * FALSE - Timer not started/canceled */
    TIMEUTIL_TIMER timer;
} WHITE_LIST_UPDATE_INFO;

static WHITE_LIST_UPDATE_INFO f_white_list_update_info;

#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
static BOOLEAN f_xtv_bit_change_notified_on_bootup = FALSE;
#endif

static void CheckWhiteList(_out_ STORAGE_DEVICE_VALIDATION_STATUS *validation_status,
        _out_ BOOLEAN *notify, _in_ ENG_PLUGGABLE_DEVICE *plug_device);

static BOOLEAN GetWhiteListUpdateStatus(void);

static void SetWhiteListUpdateProgressStatus(_in_ BOOLEAN white_list_status);

static OBJ_TAG GetWhiteListUpdateFileTag(void);

static void SetWhiteListUpdateFileTag(_in_ OBJ_TAG tag);

static STATUS SetWhiteListUpdateTimer(void);

static STATUS ClearWhiteListUpdateTimer(void);

static STATUS WhiteListUpdateTimerProc(_in_ TIMEUTIL_TIMER *timer);

static STATUS GetWhiteListDeviceInfo(_in_ USHORT *list_data, _out_ USB_DEVICE_INFORMATION *device);

static USHORT GetNoOfDevicesInWhiteListValidation(void);

static void PrintTimeInTicks(void);

static void NotifyStorageDeviceValidationReport(_in_ ULONG device_handle,
        _in_ ENG_VALIDATION_REPORT *validation_report);

StorageDeviceValidationHandler NotifyStorageDeviceValidationHandler;

DeviceValidationHandler NotifyDeviceValidationHandler;

void RestartWhiteListUpdateTimer (void);

/********************************************************************************************
*                           |---------------------|                                         *
*            |------------->| Validation Pending  |                                         *
*            |              |---------------------|                                         *
*            |                         |                                                    *
*            |                        \|/                                                   *
*       |--------|         |---------------------|------------------------|                 *
*       |  NONE  | ------> |  Validation Started |                       \|/                *
*       |--------|         |---------------------|              |--------------------|      *
*           /|\                              |                  |White List Required |      *
*            |--------------------------|   \|/                 |-----|---------------|     *
*                             |-----------------------|               |                     *
*                             |  Validation completed |---------------|                     *
*                             |-----------------------|                                     *
*                                                                                           *
********************************************************************************************/
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE

static ENG_PLUGGABLE_DEVICE* GetWhiteListDeviceFromHandle(_in_ ULONG device_handle);

static STATUS RemoveDeviceOnFailure(_in_ USHORT device_handle);

static void NotifyDeviceFailure(_in_ DEVICE_VALIDATION_EVENT event);

static void SendFailedNotification(_out_ ENG_PLUGGABLE_DEVICE* plug_device);

static void CheckXTVBit(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void CheckStorageDeviceSpeed(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void CheckStorageDeviceCapacity(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device);

static BOOLEAN CheckStorageDeviceFormat(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device);

static void ChangeXTVDeviceState(_in_ ULONG device_handle, _in_ DEVICE_VALIDATION_EVENT event);

static void ProcessValidationStartRequest(_in_ ULONG device_handle);

static void ProcessValidationSuccess(_in_ ULONG device_handle);

static void ProcessWhiteListUpdateFailure(_in_ ULONG device_handle);

static void ProcessFurtherValidationRequired(_in_ ULONG device_handle);

static void ProcessValidationNone(_in_ ULONG device_handle);

static void ProcessValidationFailure(_in_ ULONG device_handle);

static void StartGreenListValidation(_in_ ULONG device_handle);

static ENG_PLUGGABLE_DEVICE* GetDeviceRefFromDeviceHandle(_in_ ULONG device_handle);

static void ResetWhiteListDeviceHandle(_in_ ULONG device_handle);

static void UpdateValidationReportOnXtvBitUpdate(_in_ PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container);

static void StartDeviceValidationOnXtvBitUpdate(_in_ PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container);
static const DEVICE_VALIDATION_STATE_MACHINE f_validation_state_table[] = {
{DEVICE_VALIDATION_NONE,      DVE_DEVICE_DETECTED,       ProcessValidationStartRequest,    DEVICE_VALIDATION_STARTED},
{DEVICE_VALIDATION_PENDING,   DVE_DEVICE_DETACH,         ProcessValidationNone,            DEVICE_VALIDATION_NONE},
{DEVICE_VALIDATION_STARTED,   DVE_DEVICE_APPROVED,       ProcessValidationSuccess,           DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_STARTED,   DVE_UPDATE_REQUIRED,       ProcessFurtherValidationRequired, DEVICE_VALIDATION_REQUIRED},
{DEVICE_VALIDATION_STARTED,   DVE_DEVICE_DETACH,         ProcessValidationNone,            DEVICE_VALIDATION_NONE},
{DEVICE_VALIDATION_STARTED,   DVE_DEVICE_VALIDATION_FAIL,ProcessValidationFailure,         DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_REQUIRED,  DVE_TUNE_TIMEOUT,          ProcessWhiteListUpdateFailure,    DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_REQUIRED,  DVE_WRONG_DATA,            ProcessWhiteListUpdateFailure,    DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_REQUIRED,  DVE_DEVICE_NOT_APPROVED,   ProcessWhiteListUpdateFailure,    DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_REQUIRED,  DVE_DEVICE_APPROVED,       ProcessValidationSuccess,         DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_REQUIRED,  DVE_DEVICE_DETACH,         ProcessValidationNone,            DEVICE_VALIDATION_NONE},
{DEVICE_VALIDATION_REQUIRED,  DVE_DEVICE_VALIDATION_FAIL,ProcessValidationFailure,         DEVICE_VALIDATION_COMPLETED},
{DEVICE_VALIDATION_COMPLETED, DVE_DEVICE_DETACH,         ProcessValidationNone,            DEVICE_VALIDATION_NONE},
};

#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

static STATUS SendValidationFailNotification(_in_ ULONG device_handle,
    _in_ WHITE_LIST_UPDATE_ERROR_REASON reason);

static void HandleEngineValidationReport(_in_ PL_ENGINE_VALIDATION_REPORT* payload);

static void  CheckStorageDeviceInfoCache(_out_ STORAGE_DEVICE_VALIDATION_STATUS  *validation_status,
    _out_ BOOLEAN  *notify, _in_ ENG_PLUGGABLE_DEVICE *plug_device);

static STATUS StoreStorageDeviceInfoInNVRAM(_in_ ENG_PLUGGABLE_DEVICE *plug_device);

#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

static STATUS InitiateGreenListCheck(_in_ ENG_PLUGGABLE_DEVICE *plug_device,
    _out_ BOOLEAN *notify);

static STATUS HandleCoreValidationReport(_in_ PL_MSTG_TEST_RESULT* device_validation_payload);

/*Validation register callback for new flow*/
void ENGAPIXtvDeviceValidationRegisterValidationHandler(_in_ DeviceValidationHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIXtvDeviceValidationRegisterValidationHandler"));

    NotifyDeviceValidationHandler = handler;

    if (NotifyDeviceValidationHandler != NULL)
    {
        RestartWhiteListUpdateTimer ();
    }

    EPGE_EXIT_DBG(("ENGAPIXtvDeviceValidationRegisterValidationHandler"));
}

/*Validation register call back for old flow*/
void ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler(_in_ StorageDeviceValidationHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler"));

    NotifyStorageDeviceValidationHandler = handler;

    EPGE_EXIT_DBG(("ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler"));
}

STATUS ENGAPIXtvDeviceValidationGetWhiteList(_in_ ENG_DEVICE_FILTER device_filter,
        _out_ DEVICE_INFORMATION *device_info)
{
     STATUS status = ERROR;

     EPGE_ENTRY_DBG(("ENGAPIXtvDeviceValidationGetWhiteList"));

     if (device_info != NULL)
     {
         device_info->bus_type = device_filter.bus_type;
         status = CLIENT_GetWhiteListedDeviceList((void **)&device_info);
     }

     EPGE_DBG(("ENGAPIXtvDeviceValidationGetWhiteList status %d",status));

     EPGE_EXIT_DBG(("ENGAPIXtvDeviceValidationGetWhiteList"));

     return status;
}

STATUS ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle(_in_ ULONG device_handle,
        _out_ PL_ENGINE_VALIDATION_REPORT *report)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    EPGE_ENTRY_DBG(("ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle"));

    if (report == NULL)
    {
        EPGE_EXIT_DBG(("ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle"));

        return status;
    }

    status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(device_handle, &plug_device);

    if (status == OK)
    {
        *report = plug_device.device.storage_device.report;
    }

    EPGE_DBG(("ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle status %d",status));
    EPGE_EXIT_DBG(("ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle"));

    return status;
}

void XTVDEVICEVALIDATION_InitGlobals(void)
{
    USHORT device_index = 0;

    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_InitGlobals"));

    for (device_index=0; device_index < EPGE_MAX_NUMBER_OF_PNPDEVICES; device_index++)
    {
        f_white_list_update_info.device_handle[device_index] = ILLEGAL_DEVICE_HANDLE;
    }

    f_white_list_update_info.tag = INVALID_TAG;
    f_white_list_update_info.is_in_progress = FALSE;
    f_white_list_update_info.timer_enabled  = FALSE;

    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_InitGlobals"));
}

STATUS XTVDEVICEVALIDATION_HandleWhiteListTrigger(_in_ UBYTE*  url)
{
    STATUS status = ERROR;
    OBJ_TAG tag = INVALID_TAG;
    UBYTE obj_url[MAX_WHITE_LIST_FILE_OBJECT_URL_LEN] = {0};

    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger "));

    if (GetWhiteListUpdateStatus() != FALSE)
    {
        PrintTimeInTicks();

        /* Stop the wait timer */
        ClearWhiteListUpdateTimer();

        if (url != NULL)
        {
            EPGE_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger : Input : url [%s]", url));

            /* Copy the "dsmcc:/<carousel_id>/" from received url */
            strncpy((void *)obj_url, (void *)url,
                    (MAX_DSMCC_SCHEME_LEN + MAX_CAROUSEL_ID_LEN + 1));
            obj_url[(MAX_DSMCC_SCHEME_LEN + MAX_CAROUSEL_ID_LEN + 1)] = '\0';

            /* Forming the object file url from the received url */
            strcat((void *)obj_url, WHITE_LIST_FILE_OBJECT_NAME);

            EPGE_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger: White List File Object URL[%s] ", obj_url));

            /* Acquiring the white list object file */
            status = APIOfsObjectOpen (
                        obj_url, (UBYTE *)"r", 0, &tag);

            EPGE_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger: APIOfsObjectOpen called status[%d] tag[%X] ",
                        status, tag));

            if (status == OK)
            {
                /* Update the tag */
                SetWhiteListUpdateFileTag(tag);
            }
            else
            {
                EPGE_ERROR_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger: Failed to Open file"));
            }
        }

        /* Send the failure notification as some problem to process the received url */
        if (status != OK)
        {
            /* Send the validation failure for all the devices which are in white list update process */
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
            NotifyDeviceFailure(DVE_WRONG_DATA);
#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
            SendValidationFailNotification(ILLEGAL_DEVICE_HANDLE,
                WHITE_LIST_UPDATE_ERROR_DATA);
            /* Set the status to FALSE because some error occur */
            SetWhiteListUpdateProgressStatus(FALSE);
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
        }
    }
    else
    {
        status = STATUS_CONTINUE;
        EPGE_ERROR_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger received after timeout/not for white list update"));
    }

    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_HandleWhiteListTrigger"));

    return status;
}

STATUS XTVDEVICEVALIDATION_OFSHandler(_in_ void *payload)
{
    STATUS status = OK;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    ENG_VALIDATION_REPORT validation_report = {0};
#else
    BOOLEAN is_found = FALSE;
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
    USB_DEVICE_INFORMATION usb_storage_device = {0};
    USHORT device_count = 0;
    USHORT plug_device_count = 0;
    USHORT no_of_device = 0;
    USHORT *list_data = NULL;
    APPMGR_CB_RES_ACQUISITION_STATUS_DATA *pl = (APPMGR_CB_RES_ACQUISITION_STATUS_DATA *)payload;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;

    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_OFSHandler "));

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    if ((pl != NULL) && (GetWhiteListUpdateFileTag() == (OBJ_TAG)pl->obj_tag))
    {
        EPGE_DBG(("XTVDEVICEVALIDATION_OFSHandler: Tag[%X] Data[%X] ",
                   pl->obj_tag, pl->data));

        PrintTimeInTicks();

        /* If this check passed means EV_OFS_OBJECT_ACQUIRED received else
         * EV_OFS_OBJECT_NOT_ACQUIRED received */
        if ((pl->data != NULL) && (pl->size != 0))
        {
            list_data = (USHORT *)pl->data;

            /* Skip the two bytes Reserved value */
            list_data ++;

            no_of_device = *list_data;

            /* Get the no. of device */
            APPBASE_ChangeEndianShort(&no_of_device);

            EPGE_DBG(("PLUGGABLEDEVICE_OFSHandler: No. of device[%ld]", no_of_device));

            /* Jump to the device details */
            list_data ++;
        }

        for(device_count = 0; device_count < no_of_device; device_count ++)
        {
            /* Get the first device from white list file and compare with available devices */
            GetWhiteListDeviceInfo(list_data, &usb_storage_device);

            for(plug_device_count = 0;
                plug_device_count < pluggable_device_container->master_device_list->list_size;
                plug_device_count++ )
            {
                plug_device = &pluggable_device_container->master_device_list->plug_device[plug_device_count];

                /* Process for validation started devices */
                if (f_white_list_update_info.device_handle[plug_device_count] == plug_device->device_handle)
                {
                    EPGE_DBG(("XTVDEVICEVALIDATION_OFSHandler: DevIndex[%d] WLIndex[%d] VenId[%X] ProdId[%X]",  \
                                plug_device_count, \
                                device_count,  \
                                usb_storage_device.vendor_id, \
                                usb_storage_device.product_id));

                    /*
                     * If the device details matched with white list file then
                     * store in persistent and send WHITE_LIST_PASS to JEPG
                     */
                    if ((plug_device->bus_info.usb_bus_info.vendor_id == usb_storage_device.vendor_id) &&
                        (plug_device->bus_info.usb_bus_info.product_id == usb_storage_device.product_id))
                    {
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
                        is_found = TRUE;
                        ChangeXTVDeviceState(plug_device->device_handle, DVE_DEVICE_APPROVED);
#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
                        status = StoreStorageDeviceInfoInNVRAM(plug_device);
                        validation_report.validation_status = WHITE_LIST_PASS;
                        NotifyStorageDeviceValidationReport(
                                                    plug_device->device_handle,
                                                    &validation_report);
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
                        /* Reset the device handle after notification sent */
                        f_white_list_update_info.device_handle[plug_device_count] = ILLEGAL_DEVICE_HANDLE;
                        break;
                    }
                }
            }

            /* Jump to the next device */
            list_data += 2;
        }

#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
        if (!is_found)
        {
            NotifyDeviceFailure(DVE_DEVICE_NOT_APPROVED);
        }
#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
        /* Send the failure notification for remaining not matched devices */
        SendValidationFailNotification(
            ILLEGAL_DEVICE_HANDLE, WHITE_LIST_UPDATE_ERROR_DEVICE_NOT_APPROVED);
        /* Set the status to FALSE after finish the white list update process */
        SetWhiteListUpdateProgressStatus(FALSE);
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

        APIOfsObjectClose ((OBJ_TAG)pl->obj_tag);
    }
    else
    {
        EPGE_DBG(("XTVDEVICEVALIDATION_OFSHandler, rejected others request"));
        status = STATUS_CONTINUE;
    }

    EPGE_DBG(("XTVDEVICEVALIDATION_OFSHandler return status[%d]", status));
    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_OFSHandler"));

    return status;
}

void XTVDEVICEVALIDATION_HandleDetach (_in_ ULONG device_handle)
{
#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    USHORT device_index = 0;
    STATUS status = ERROR;
    status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);

    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_HandleDetach"));

    /*
    * ULive00871119 - Send the failure notification when device removed.
    * The VALIDATION_FAIL notification will be sending now
    * after sending DEVICE_DETACH notification and before
    * removing device info from the master device list
    */
    if(status == OK)
    {
        ChangeXTVDeviceState(device_handle, DVE_DEVICE_DETACH);
    }
#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_HandleDetach"));

    if (GetWhiteListUpdateStatus() == TRUE)
    {
        EPGE_DBG(("Aborting the white list update process, because device get removed"));

        PrintTimeInTicks();

        /* Send the validation failure notification for the removed device */
        SendValidationFailNotification(
            device_handle, WHITE_LIST_UPDATE_ERROR_DEVICE_REMOVED);

        /* Cancel the validation process if no devices validation are in progress */
        if (GetNoOfDevicesInWhiteListValidation() == 0)
        {
            /* Stop the wait timer */
            ClearWhiteListUpdateTimer();
            SetWhiteListUpdateProgressStatus(FALSE);
        }
    }
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_HandleDetach"));
}

#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
/*Whenever XTV bit is updated dynamically Engine needs to check the XTV bit
and update the validation report accordingly*/
void XTVDEVICEVALIDATION_HandleXtvBitChange(void)
{
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    if (f_xtv_bit_change_notified_on_bootup == TRUE)
    {
        UpdateValidationReportOnXtvBitUpdate(pluggable_device_container);
    }

    else
    {
        StartDeviceValidationOnXtvBitUpdate(pluggable_device_container);
    }
}

static void UpdateValidationReportOnXtvBitUpdate(_in_ PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container)
{
    int count = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;

    for (count = 0; count < pluggable_device_container->master_device_list->list_size; count++)
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[count];
        if (plug_device->device_type == ENG_DEVICE_TYPE_MASS)
        {
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
            if (plug_device->xtv_device.xtv_device_info.location_type == MASS_STORAGE_TYPE_EXTERNAL)
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
            {
                CheckXTVBit(plug_device);

                if(plug_device->device.storage_device.report.validation_report.error_code != DVEC_NONE)
                {
                    /*update the validation info */
                    plug_device->device.storage_device.report.device_handle = plug_device->device_handle;
                    plug_device->device.storage_device.report.validation_report.validation_status = VALIDATION_FAILED;
                }
            }
        }
    }
}

static void StartDeviceValidationOnXtvBitUpdate(_in_ PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container)
{
    int count = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;

    for (count = 0; count < pluggable_device_container->master_device_list->list_size; count++)
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[count];
        if ( (plug_device->device_type == ENG_DEVICE_TYPE_MASS) &&
             (plug_device->device.storage_device.device_current_state == DEVICE_VALIDATION_PENDING
              || ((f_xtv_bit_change_notified_on_bootup == FALSE) && VIDEOGUARD_GetXTVCapabilityStatus())))
        {
            if(plug_device->device.storage_device.device_current_state != DEVICE_VALIDATION_NONE)
            {
                plug_device->device.storage_device.device_current_state = DEVICE_VALIDATION_NONE;
                ChangeXTVDeviceState(plug_device->device_handle, DVE_DEVICE_DETECTED);
            }
        }
    }
    if (VIDEOGUARD_GetXTVCapabilityStatus())
    {
        f_xtv_bit_change_notified_on_bootup = TRUE;
    }
}

BOOLEAN XTVDEVICEVALIDATION_IsValidationStarted (_in_ ULONG core_device_handle)
{
    PLUGGABLE_DEVICE_CONTAINER *container = NULL;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    STATUS status = ERROR;
    USHORT device_index = 0;
    BOOLEAN is_validation_started = FALSE;

    container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();
    status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(core_device_handle,&device_index);

    if (status == OK)
    {
        plug_device = &container->master_device_list->plug_device[device_index];
        is_validation_started = (plug_device->device.storage_device.device_current_state != DEVICE_VALIDATION_NONE) ? TRUE : FALSE;
    }
    EPGE_DBG(("XTVDEVICEVALIDATION_IsValidationStarted: is_validation_started = %d", is_validation_started));
    return is_validation_started;
}

STATUS XTVDEVICEVALIDATION_Start(_in_ ULONG device_handle)
{
    ENG_PLUGGABLE_DEVICE *plug_device = GetDeviceRefFromDeviceHandle(device_handle);
    STATUS status = OK;

    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_Start"));

    EPGE_DBG(("XTVDEVICEVALIDATION_Start: device_handle = %d", device_handle));

    if (plug_device != NULL)
    {
        plug_device->is_validation_initiated = TRUE;

        /* In the case of card less feature, we wont be getting EV_CA_EXTENDED_CONFIG
           notification from videoguard, so dont pend the device validation for
           cardless feature */
        if ((CLIENT_IsXtvSupportReqInCardlessOp() != TRUE) && (f_xtv_bit_change_notified_on_bootup == FALSE))
        {
            plug_device->device.storage_device.device_current_state = DEVICE_VALIDATION_PENDING;
        }
        else
        {
            ChangeXTVDeviceState(device_handle, DVE_DEVICE_DETECTED);
        }
     }

    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_Start"));

    return status;
}

#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

STATUS XTVDEVICEVALIDATION_Start(_in_ ULONG device_handle)
{
    STATUS status = OK;
    STORAGE_DEVICE_VALIDATION_STATUS validation_status = VALIDATION_FAIL;
    BOOLEAN notify = FALSE;
    ENG_VALIDATION_REPORT validation_report = {0};
    PL_ENGINE_VALIDATION_REPORT payload = {0};
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    USHORT device_index = 0;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;

    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_Start"));

    EPGE_DBG(("XTVDEVICEVALIDATION_Start: Input: device_handle [%u]", device_handle));

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);

    if (status == OK)
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[device_index];
        CheckWhiteList(&validation_status, &notify, plug_device);

        EPGE_DBG(("CheckWhiteList : returned : validation_status [%d] notify [%d]",
                  validation_status, notify));

        if (validation_status != WHITE_LIST_PASS)
        {
            /* Check in the persistent store */
            if (CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
            {
                CheckStorageDeviceInfoCache(&validation_status, &notify, plug_device);

                EPGE_DBG(("CheckStorageDeviceInfoCache : returned : validation_status [%d] notify [%d]",
                          validation_status, notify));
            }

            if (validation_status == GREEN_LIST_PASS)
            {
                if (CLIENT_IsWhiteListUpdateEnabled() == TRUE)
                {
                    /* If white list update required, need to send as WHITE_LIST_PASS */
                    validation_status = WHITE_LIST_PASS;
                }
            }
            else /* Static validation failed. Need to go for dynamic validation */
            {
                if (CLIENT_IsGreenListCheckRequired() == TRUE)
                {
                    EPGE_DBG(("Calling InitiateGreenListCheck with Input : device_handle [%u]", device_handle));
                    status = InitiateGreenListCheck(plug_device, &notify);
                    EPGE_DBG(("InitiateGreenListCheck : returned : notify [%d] status [%d]", notify, status));
                }
                else if (CLIENT_IsWhiteListUpdateEnabled() == TRUE)
                {
                    /*
                     * Send the notification only once to JEPG for tuning to
                     * linkage service. If the Start validation called when
                     * white list update in progress then store the device handle
                     * and the status will be sent for this device also when
                     * getting/processing the white list file
                     */
                    if (GetWhiteListUpdateStatus() == FALSE)
                    {
                        validation_status = WHITE_LIST_UPDATE_REQUIRED;

                        SetWhiteListUpdateProgressStatus(TRUE);

                        notify = TRUE;
                    }

                    /* Store the device handle */
                    f_white_list_update_info.device_handle[device_index] = device_handle;
                }
                else
                {
                    EPGE_DBG((" Green List validation check/White list update is not ENABLED "));
                    notify = TRUE;
                }
            }
        }

        if (notify == TRUE)
        {
            if (status == ERROR)
            {
                /* If Core API returns status ERROR, EPGE needs to set the device mode with XTV.
                We are passing XINIT_MODE_FULL_PVR as 2nd param kust to avoid the compilation
                error. This variable will be used only in FEATURE_HDD_EXTENDER_SUPPORT */
                EPGE_DBG(("Calling XTVPLUGGABLEDEVICE_SetStorageDeviceMode"));
                status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(device_handle,XINIT_MODE_FULL_PVR,FALSE);
                EPGE_DBG(("XTVPLUGGABLEDEVICE_SetStorageDeviceMode : returned : Status [%d]", status));
            }

            payload.device_handle = device_handle;
            payload.validation_report.validation_status = validation_status;
            payload.validation_report.read_throughput = validation_report.read_throughput;
            payload.validation_report.write_throughput = validation_report.write_throughput;

            APISendSelfEvent(AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT, &payload, sizeof(PL_ENGINE_VALIDATION_REPORT));
        }

        if (validation_report.validation_status == VALIDATION_FAIL)
        {
            plug_device->last_error = DEVICE_ERROR_VALIDATION_FAIL;
        }

        plug_device->is_validation_initiated = FALSE;
    }

    EPGE_DBG(("XTVDEVICEVALIDATION_Start : return Status [%d]", status));
    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_Start"));

    return  status;
}
#endif  /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
STATUS XTVDEVICEVALIDATION_Handler(_in_ ULONG event, _in_ void *payload)
{
    EPGE_ENTRY_DBG(("XTVDEVICEVALIDATION_Handler"));
    EPGE_DBG(("XTVDEVICEVALIDATION_Handler : Input : event[%u]", event));

    if (payload == NULL)
    {
        EPGE_DBG(("XTVDEVICEVALIDATION_Handler Payload is NULL"));
        return ERROR;
    }

    switch(event)
    {
    case EV_MSTG_RESULT_AVAILABLE:
        /*If Engine initiate Green list check with core, once test complete thenCore sends event EV_MSTG_RESULT_AVAILABLE*/
        EPGE_DBG(("Case: EV_MSTG_RESULT_AVAILABLE"));
        HandleCoreValidationReport((PL_MSTG_TEST_RESULT*)payload);
        break;
#ifndef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    case AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT:
        /*If White List pass or green list check from  NVRAM pass then Engine send event
        AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT on Application task*/
        EPGE_DBG(("Case: AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT"));
        HandleEngineValidationReport((PL_ENGINE_VALIDATION_REPORT*)payload);
        break;
#endif
    default:
        EPGE_DBG(("Case: Default"));
        break;
    }

    EPGE_DBG(("XTVDEVICEVALIDATION_Handler : return Status OK"));
    EPGE_EXIT_DBG(("XTVDEVICEVALIDATION_Handler"));

    return OK;
}
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

static void CheckStorageDeviceInfoCache(_out_ STORAGE_DEVICE_VALIDATION_STATUS  *validation_status,
    _out_ BOOLEAN  *notify, _in_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    STATUS status = ERROR;
    UBYTE device_index = 0;
    UBYTE max_storage_device = (UBYTE) EPGE_NV_MAX_STORAGE_DEVICE;
    NVRAM_STORAGE_DEVICE nv_storage_device_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_STORAGE_DEVICE)] = {{0}};

    EPGE_DBG(("CheckStorageDeviceInfoCache"));

    status = STORAGE_GetStorageDeviceList(nv_storage_device_list);
    EPGE_DBG(("STORAGE_GetStorageDeviceList : retruned : status [%d] ", status));

    if (status != OK)
    {
        EPGE_DBG(("CheckStorageDeviceInfoCache STORAGE_GetStorageDeviceList failed "));
        return ;
    }

    for(device_index = 0; device_index < max_storage_device; device_index++)
    {
        if ((plug_device->bus_info.usb_bus_info.vendor_id == nv_storage_device_list[device_index].vendor_id) &&
            (plug_device->bus_info.usb_bus_info.product_id == nv_storage_device_list[device_index].product_id))
        {
            *validation_status = GREEN_LIST_PASS;
            *notify = TRUE;
            break;
        }
    }

    EPGE_DBG(("CheckStorageDeviceInfoCache : return validation_status[%d] notify[%d]",
        *validation_status, *notify));
}

static STATUS StoreStorageDeviceInfoInNVRAM(_in_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    STATUS status = ERROR;
    UBYTE nv_device_index = 0;
    UBYTE device_index = 0;
    ULONG current_time = 0;
    ULONG initial_time = 0;
    ULONG intermediator_time = 0;
    BOOLEAN new_device_value_stored = FALSE;
    UBYTE max_storage_device = (UBYTE) EPGE_NV_MAX_STORAGE_DEVICE;
    NVRAM_STORAGE_DEVICE nv_storage_device_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_STORAGE_DEVICE)] = {{0}};

    EPGE_DBG(("StoreStorageDeviceInfoInNVRAM"));

    status = STORAGE_GetStorageDeviceList(nv_storage_device_list);
    EPGE_DBG(("STORAGE_GetStorageDeviceList returned. Status [%d]", status));

    if (status != OK)
    {
        EPGE_DBG(("StoreStorageDeviceInfoInNVRAM : STORAGE_GetStorageDeviceList failed."));
        return status;
    }

    for(device_index = 0; device_index < max_storage_device; device_index++)
    {
        if ((nv_storage_device_list[device_index].vendor_id == NVRAM_ILLEGAL_LONG_VALUE) &&
            (nv_storage_device_list[device_index].product_id == NVRAM_ILLEGAL_LONG_VALUE))
        {
            EPGE_DBG(("Calling ENGAPIAppBaseGetCurrentUTCTimeAsLong with Input current_time [%u]", current_time));
            status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
            EPGE_DBG(("ENGAPIAppBaseGetCurrentUTCTimeAsLong : returned : current_time [%u], status [%d]", current_time, status));

            if (status == OK)
            {
                nv_storage_device_list[device_index].vendor_id   = plug_device->bus_info.usb_bus_info.vendor_id;
                nv_storage_device_list[device_index].product_id  = plug_device->bus_info.usb_bus_info.product_id;
                nv_storage_device_list[device_index].time = current_time;
                new_device_value_stored = TRUE;
                EPGE_DBG(("StoreStorageDeviceInfoInNVRAM: Found empty slot in NVRAM"));
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR : StoreStorageDeviceInfoInNVRAM : cannot store the new storage device entry to NVRAM, \
                    as status of  ENGAPIAppBaseGetCurrentUTCTimeAsLong() is not OK"));
            }
            break;
        }
    }
    device_index = 0;

    /* Finds the oldest entry in the NVRAM and replace the new values with that entry */
    if (new_device_value_stored != TRUE)
    {
        initial_time = nv_storage_device_list[device_index].time;

        for(device_index = 1; device_index < max_storage_device; device_index++)
        {
            intermediator_time = nv_storage_device_list[device_index].time;

            if (initial_time <= intermediator_time)
            {
                initial_time = intermediator_time;
                nv_device_index = device_index;
            }
        }
        memset(&nv_storage_device_list[nv_device_index], 0, sizeof(NVRAM_STORAGE_DEVICE));

        nv_storage_device_list[nv_device_index].vendor_id    = plug_device->bus_info.usb_bus_info.vendor_id;
        nv_storage_device_list[nv_device_index].product_id   = plug_device->bus_info.usb_bus_info.product_id;
        nv_storage_device_list[nv_device_index].time = current_time;

        EPGE_DBG(("StoreStorageDeviceInfoInNVRAM: Found oldest used slot in NVRAM"));
    }
    status = STORAGE_SetStorageDeviceList(nv_storage_device_list);
    EPGE_DBG(("STORAGE_SetStorageDeviceList : returned : status[%d]", status));

    EPGE_DBG(("StoreStorageDeviceInfoInNVRAM return status[%d]", status));
    return status;
}

#else /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

static void CheckStorageDeviceInfoCache(_out_ STORAGE_DEVICE_VALIDATION_STATUS  *validation_status,  _out_ BOOLEAN  *notify,
                        _in_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    STATUS                      status                  = ERROR;
    UBYTE                       device_index            = 0;
    NVRAM_STORAGE_DEVICE_LIST   nv_storage_device_list  = {0};

    EPGE_DBG(("CheckStorageDeviceInfoCache"));

    status = STORAGE_GetStorageDeviceList(&nv_storage_device_list);
    EPGE_DBG(("STORAGE_GetStorageDeviceList : retruned : status [%d] ", status));

    if (status == OK)
    {
        for(device_index = 0; device_index < EPGE_NV_MAX_STORAGE_DEVICE; device_index++)
        {
            if ((plug_device->bus_info.usb_bus_info.vendor_id == nv_storage_device_list.device[device_index].vendor_id) &&
                (plug_device->bus_info.usb_bus_info.product_id == nv_storage_device_list.device[device_index].product_id))
            {
                *validation_status = GREEN_LIST_PASS;
                *notify = TRUE;
                break;
            }
        }
    }

    EPGE_DBG(("CheckStorageDeviceInfoCache : return validation_status[%d] notify[%d]", *validation_status, *notify));
}

static STATUS StoreStorageDeviceInfoInNVRAM(_in_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    STATUS                          status                  = ERROR;
    UBYTE                           nv_device_index         = 0;
    UBYTE                           device_index            = 0;
    ULONG                           current_time            = 0;
    ULONG                           initial_time            = 0;
    ULONG                           intermediator_time      = 0;
    BOOLEAN                         new_device_value_stored = FALSE;
    NVRAM_STORAGE_DEVICE_LIST       nv_storage_device_list  = {0};

    EPGE_DBG(("StoreStorageDeviceInfoInNVRAM"));

    status = STORAGE_GetStorageDeviceList(&nv_storage_device_list);
    EPGE_DBG(("STORAGE_GetStorageDeviceList returned. Status [%d]", status));

    if (status == OK)
    {
        for(device_index = 0; device_index<EPGE_NV_MAX_STORAGE_DEVICE; device_index++)
        {
            if ((nv_storage_device_list.device[device_index].vendor_id == NVRAM_ILLEGAL_LONG_VALUE) &&
                (nv_storage_device_list.device[device_index].product_id == NVRAM_ILLEGAL_LONG_VALUE))
            {
                EPGE_DBG(("Calling ENGAPIAppBaseGetCurrentUTCTimeAsLong with Input current_time [%u]", current_time));
                status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
                EPGE_DBG(("ENGAPIAppBaseGetCurrentUTCTimeAsLong : returned : current_time [%u], status [%d]", current_time, status));

                if (status == OK)
                {
                    nv_storage_device_list.device[device_index].vendor_id   = plug_device->bus_info.usb_bus_info.vendor_id;
                    nv_storage_device_list.device[device_index].product_id  = plug_device->bus_info.usb_bus_info.product_id;
                    nv_storage_device_list.device[device_index].time = current_time;
                    new_device_value_stored = TRUE;
                    EPGE_DBG(("StoreStorageDeviceInfoInNVRAM: Found empty slot in NVRAM"));
                }
                else
                {
                    EPGE_ERROR_DBG(("ERROR : StoreStorageDeviceInfoInNVRAM : cannot store the new storage device entry to NVRAM, \
                        as status of  ENGAPIAppBaseGetCurrentUTCTimeAsLong() is not OK"));
                }
                break;
            }
        }
        device_index = 0;

        /* Finds the oldest entry in the NVRAM and replace the new values with that entry */
        if (new_device_value_stored != TRUE)
        {
            initial_time = nv_storage_device_list.device[device_index].time;

            for(device_index = 1; device_index < EPGE_NV_MAX_STORAGE_DEVICE; device_index++)
            {
                intermediator_time = nv_storage_device_list.device[device_index].time;

                if (initial_time <= intermediator_time)
                {
                    initial_time = intermediator_time;
                    nv_device_index = device_index;
                }
            }
            memset(&nv_storage_device_list.device[nv_device_index], 0, sizeof(NVRAM_STORAGE_DEVICE));

            nv_storage_device_list.device[nv_device_index].vendor_id    = plug_device->bus_info.usb_bus_info.vendor_id;
            nv_storage_device_list.device[nv_device_index].product_id   = plug_device->bus_info.usb_bus_info.product_id;
            nv_storage_device_list.device[nv_device_index].time = current_time;

            EPGE_DBG(("StoreStorageDeviceInfoInNVRAM: Found oldest used slot in NVRAM"));
        }
        status = STORAGE_SetStorageDeviceList(&nv_storage_device_list);
        EPGE_DBG(("STORAGE_SetStorageDeviceList : returned : status[%d]", status));
    }

    EPGE_DBG(("StoreStorageDeviceInfoInNVRAM return status[%d]", status));
    return status;
}

#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */


#ifdef FEATURE_HDD_EXTENDER_SUPPORT
void XTVDEVICEVALIDATION_HandlePersonalBitUpdate(void)
{
    USHORT device_count = 0;
    USHORT previous_error_code = DVEC_NONE;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;
    ENG_VALIDATION_REPORT validation_report = {0};
    BOOLEAN is_entitled_bit_set = FALSE;

    EPGE_DBG(("XTVDEVICEVALIDATION_HandlePersonalBitUpdate"));

    is_entitled_bit_set = SYSTEM_IsFeatureAuthorized(FEATURE_ID_HDD_EXTENDER);

    if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
    {
        /*set the entitlement bit with the XTV*/
        XTVCONTROL_SetEntitlement(XSETUP_FEATURE_EHDD_ENTITLEMENT, is_entitled_bit_set);
    }

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    for (device_count = 0; device_count < pluggable_device_container->master_device_list->list_size;
        device_count++)
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[device_count];

        if ( (plug_device->device_type == ENG_DEVICE_TYPE_MASS) &&
            (plug_device->xtv_device.xtv_device_info.location_type == MASS_STORAGE_TYPE_EXTERNAL) )
        {
            previous_error_code = plug_device->device.storage_device.report.validation_report.error_code;

            if(is_entitled_bit_set == TRUE)
            {
                plug_device->device.storage_device.report.validation_report.error_code &= (~DVEC_DISK_EXPANSION_BIT_NOT_SET_MASK);
            }
            else
            {
                SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_DISK_EXPANSION_BIT_NOT_SET_MASK);
            }
            /*If entitled bit is modified then notify the validation report to EPG*/
            if(previous_error_code != plug_device->device.storage_device.report.validation_report.error_code)
            {
                EPGE_DBG(("XTVDEVICEVALIDATION_HandlePersonalBitUpdate: Error Code = %d",
                    plug_device->device.storage_device.report.validation_report.error_code));
                plug_device->device.storage_device.report.device_handle = plug_device->device_handle;
                if(plug_device->device.storage_device.report.validation_report.error_code != DVEC_NONE)
                {
                    /*update the validation info */
                    plug_device->device.storage_device.report.validation_report.validation_status = VALIDATION_FAILED;
                }
                else
                {
                    plug_device->device.storage_device.report.validation_report.validation_status = VALIDATION_PASSED;
                }
                validation_report.validation_status = plug_device->device.storage_device.report.validation_report.validation_status;
                NotifyStorageDeviceValidationReport(plug_device->device_handle, &validation_report);
            }
        }
    }
}
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
static void ChangeXTVDeviceState(_in_ ULONG device_handle, _in_ DEVICE_VALIDATION_EVENT event)
{
    UBYTE max_tables = NELEMENTS(f_validation_state_table);
    UBYTE state_index = 0;
    DEVICE_VALIDATION_STATES *curr_dev_state = NULL;
    ENG_PLUGGABLE_DEVICE  *plug_device = GetDeviceRefFromDeviceHandle(device_handle);

    EPGE_DBG(("ChangeXTVDeviceState: device_handle = %d, event = %d", device_handle, event));

    if (plug_device != NULL)
    {
        curr_dev_state = &plug_device->device.storage_device.device_current_state;

        for (state_index = 0; state_index < max_tables ; state_index++)
        {
            if ((f_validation_state_table[state_index].current_state == *curr_dev_state)
                && (f_validation_state_table[state_index].event == event))
            {
                *curr_dev_state = f_validation_state_table[state_index].next_state;

                EPGE_DBG(("ChangeXTVDeviceState: current state = %d", *curr_dev_state));

                f_validation_state_table[state_index].StateProc(device_handle);

                break;
            }
        }
    }
}

static void ProcessValidationStartRequest(_in_ ULONG device_handle)
{
    BOOLEAN notify = FALSE;
    BOOLEAN is_validation_req = FALSE;
    STORAGE_DEVICE_VALIDATION_STATUS validation_status = VALIDATION_FAIL;
    ENG_VALIDATION_REPORT validation_report = {0};
    ENG_PLUGGABLE_DEVICE *plug_device = GetDeviceRefFromDeviceHandle(device_handle);
    DEVICE_VALIDATION_EVENT event = DVE_DEVICE_DETECTED;

    EPGE_DBG(("ProcessValidationStartRequest: device_handle = %d", device_handle));

    if (plug_device != NULL)
    {
        PLUGGABLEDEVICE_SetStaticPVRWhitelistValidationStatus(FALSE);

        /*update the validation info */
        plug_device->device.storage_device.report.device_handle = device_handle;
        plug_device->device.storage_device.report.validation_report.validation_status = VALIDATION_STARTED;
        plug_device->device.storage_device.report.validation_report.error_code = DVEC_NONE;

        /*notify the application that validation has started*/
        validation_report.validation_status = VALIDATION_STARTED;
        NotifyStorageDeviceValidationReport(device_handle, &validation_report);

        is_validation_req = CheckStorageDeviceFormat(plug_device);

#ifndef ALIGN_WITH_OVP
        if (is_validation_req)
#endif
        {
            CheckStorageDeviceCapacity(plug_device);
            CheckStorageDeviceSpeed(plug_device);
            CheckXTVBit(plug_device);
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
            if (SYSTEM_IsFeatureAuthorized(FEATURE_ID_HDD_EXTENDER) == FALSE)
            {
                SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_DISK_EXPANSION_BIT_NOT_SET_MASK);
            }

#endif
            /*If any of the above error code is set then engine no need to check white list
                      and should send validation failed notification to application*/
            EPGE_DBG(("ProcessValidationStartRequest: Error code = %d",
            plug_device->device.storage_device.report.validation_report.error_code));

            if ((plug_device->device.storage_device.report.validation_report.error_code &
                 (DVEC_XTV_BIT_IS_NOT_SET_MASK|DVEC_INVALID_SIZE_MASK|DVEC_INVALID_BUS_SPEED_MASK|DVEC_DISK_EXPANSION_BIT_NOT_SET_MASK)) == DVEC_NONE)
            {
                CheckWhiteList(&validation_status, &notify, plug_device);
                EPGE_DBG(("ProcessValidationStartRequest: validation_status = %d", validation_status));
                if(validation_status != WHITE_LIST_PASS)
                {
                    if (CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
                    {
                        CheckStorageDeviceInfoCache(&validation_status, &notify, plug_device);
                        EPGE_DBG(("CheckStorageDeviceInfoCache : returned : validation_status [%d] notify [%d]",
                           validation_status, notify));
                    }
                    if (validation_status == GREEN_LIST_PASS)
                    {
                        EPGE_DBG(("ProcessValidationStartRequest: GREEN_LIST_PASS"));
                        event = DVE_DEVICE_APPROVED;
                    }
                    /*If project supports white list update or green list validation then
                               further validation is required*/
                    else if((CLIENT_IsWhiteListUpdateEnabled() == TRUE) ||
                            (CLIENT_IsGreenListCheckRequired() == TRUE))
                    {
                        EPGE_DBG(("ProcessValidationStartRequest: FURTHER_VALIDATION_REQUIRED"));
                        event = DVE_UPDATE_REQUIRED;
                    }
                    else
                    {
                        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_WHITELIST_FAILURE_MASK);
                        event = DVE_DEVICE_VALIDATION_FAIL;
                        EPGE_DBG(("ProcessValidationStartRequest: WHITE_LIST_FAIL"));
                    }

                }
                else
                {
                    EPGE_DBG(("ProcessValidationStartRequest: WHITE_LIST_PASS"));
                    event = DVE_DEVICE_APPROVED;
                }
            }
            else
            {
                event = DVE_DEVICE_VALIDATION_FAIL;
            }
        }
#ifndef ALIGN_WITH_OVP
        else
        {
            event = DVE_DEVICE_APPROVED;

        }
#endif
        EPGE_DBG(("ProcessValidationStartRequest: validation_status = %d event =%d", validation_status, event));
        ChangeXTVDeviceState(device_handle, event);
    }
}

static void ProcessValidationSuccess(_in_ ULONG device_handle)
{
    ENG_VALIDATION_REPORT validation_report = {0};
    ENG_PLUGGABLE_DEVICE *plug_device = GetDeviceRefFromDeviceHandle(device_handle);
    UBYTE validation_status = VALIDATION_FAILED;
    USHORT error_code = DVEC_NONE;

    EPGE_DBG(("ProcessValidationSuccess: device_handle = %d", device_handle));

    if (plug_device != NULL)
    {
        plug_device->is_validation_initiated = FALSE;
        /*update the validation info */
        plug_device->device.storage_device.report.device_handle = device_handle;

        error_code = plug_device->device.storage_device.report.validation_report.error_code;
        validation_status = (error_code == DVEC_NONE) ? VALIDATION_PASSED : VALIDATION_FAILED;

        plug_device->device.storage_device.report.validation_report.validation_status = validation_status;

        /*notify the application that validation has passed*/
        validation_report.validation_status = validation_status;
        NotifyStorageDeviceValidationReport(device_handle, &validation_report);
    }

    /* Set the status to FALSE when timeout occured */
    SetWhiteListUpdateProgressStatus(FALSE);
}

static void ProcessFurtherValidationRequired(_in_ ULONG device_handle)
{
    STATUS status = ERROR;
    USHORT device_index = 0;
    ENG_VALIDATION_REPORT validation_report = {0};
    ENG_PLUGGABLE_DEVICE *plug_device = GetDeviceRefFromDeviceHandle(device_handle);

    EPGE_DBG(("ProcessFurtherValidationRequired: device_handle = %d", device_handle));
    if (CLIENT_IsGreenListCheckRequired() == TRUE)
    {
        StartGreenListValidation(device_handle);
    }
    else
    {
        status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(device_handle, &device_index);
        if (status == OK)
        {
            SetWhiteListUpdateProgressStatus(TRUE);
            f_white_list_update_info.device_handle[device_index] = device_handle;
            if (plug_device != NULL)
            {
                /*update the validation info */
                plug_device->device.storage_device.report.device_handle = device_handle;
                plug_device->device.storage_device.report.validation_report.validation_status = FURTHER_VALIDATION_REQUIRED;
                /*notify the application that further validation required*/
                validation_report.validation_status = FURTHER_VALIDATION_REQUIRED;
                NotifyStorageDeviceValidationReport(device_handle, &validation_report);
            }
        }
    }
}
static void StartGreenListValidation(_in_ ULONG device_handle)
{
    ENG_PLUGGABLE_DEVICE *plug_device = GetDeviceRefFromDeviceHandle(device_handle);
    STATUS status = NOT_OK;
    BOOLEAN notify = FALSE;
    DEVICE_VALIDATION_EVENT event = DVE_DEVICE_DETECTED;

    EPGE_DBG(("StartGreenListValidation"));
    status = InitiateGreenListCheck(plug_device, &notify);
    EPGE_DBG(("InitiateGreenListCheck %d",status));
    if (status == ERROR)
    {
        /* In the current flow if the green list  is failed then also it should allow the device with the warning OSD.
            In case if project requires the green list failed device not to be allowed below code needs to be added under
            client macro.
            status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(device_handle,XINIT_MODE_FULL_PVR,FALSE);
            EPGE_DBG(("XTVPLUGGABLEDEVICE_SetStorageDeviceMode : returned : Status [%d]", status));
        */
        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_GREENLIST_FAILURE_MASK);
        plug_device->last_error = DEVICE_ERROR_VALIDATION_FAIL;
        event = DVE_DEVICE_VALIDATION_FAIL;
        ChangeXTVDeviceState(device_handle, event);
     }
}
static void ProcessValidationFailure(_in_ ULONG device_handle)
{
    ENG_PLUGGABLE_DEVICE *plug_device = GetDeviceRefFromDeviceHandle(device_handle);
    ENG_VALIDATION_REPORT validation_report = {0};

    if(plug_device != NULL)
    {
        /*update the validation info */
        plug_device->device.storage_device.report.device_handle = device_handle;
        plug_device->device.storage_device.report.validation_report.validation_status = VALIDATION_FAILED;

        /*notify the application that validation is failed*/
        validation_report.validation_status = VALIDATION_FAILED;
        NotifyStorageDeviceValidationReport(device_handle, &validation_report);
    }
}

static void ProcessWhiteListUpdateFailure(_in_ ULONG device_handle)
{
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;

    EPGE_DBG(("ProcessWhiteListUpdateFailure: device_handle = %d", device_handle));

    /* Send the validation failure for all the devices which are in white list update process */
    plug_device = GetWhiteListDeviceFromHandle(device_handle);

    if(plug_device != NULL)
    {
        ResetWhiteListDeviceHandle(device_handle);
        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_WHITELIST_FAILURE_MASK);
        SendFailedNotification(plug_device);
        RemoveDeviceOnFailure(plug_device->device_handle);
    }

    /* Set the status to FALSE when timeout occured */
    SetWhiteListUpdateProgressStatus(FALSE);
}

static void ProcessValidationNone(_in_ ULONG device_handle)
{
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;

    EPGE_DBG(("ProcessValidationNone: device_handle = %d ", device_handle));

    if (GetWhiteListUpdateStatus() == TRUE)
    {
        plug_device = GetWhiteListDeviceFromHandle(device_handle);
        if(plug_device != NULL)
        {
            ResetWhiteListDeviceHandle(device_handle);
            SendFailedNotification(plug_device);
        }
        /* Set the status to FALSE when timeout occured */
         SetWhiteListUpdateProgressStatus(FALSE);

        /* Cancel the validation process if no devices validation are in progress */
        if (GetNoOfDevicesInWhiteListValidation() == 0)
        {
            /* Stop the wait timer */
            ClearWhiteListUpdateTimer();
        }
    }
}
static STATUS HandleCoreValidationReport(_in_ PL_MSTG_TEST_RESULT* device_validation_payload)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};
    ENG_PLUGGABLE_DEVICE *plugdevice ={0};
    DEVICE_VALIDATION_EVENT event = DVE_DEVICE_NOT_APPROVED;

    EPGE_DBG(("HandleCoreValidationReport: Input - request_id [%d] test_type [%u] error_code [%u] read_throughput [%u] write_throughput [%u]",  \
        device_validation_payload->request_id, device_validation_payload->test_type, device_validation_payload->error_code, \
        device_validation_payload->rdwr_test_result.read_throughput, device_validation_payload->rdwr_test_result.write_throughput));

    status = PLUGGABLEDEVICE_GetDeviceFromRequestID(device_validation_payload->request_id, &plug_device);
    plugdevice = GetDeviceRefFromDeviceHandle(plug_device.device_handle);

    if (status == OK)
    {
        plugdevice->device.storage_device.report.validation_report.read_throughput = device_validation_payload->rdwr_test_result.read_throughput;
        plugdevice->device.storage_device.report.validation_report.write_throughput = device_validation_payload->rdwr_test_result.write_throughput;
        plugdevice->device.storage_device.report.validation_report.validation_status = VALIDATION_FAILED;

        switch(device_validation_payload->test_type)
        {
        case SEQ_RDWR_THROUGHPUT:
            EPGE_DBG(("Case: SEQ_RDWR_THROUGHPUT"));
            if ((device_validation_payload->error_code ==WARN_ERROR_OK) &&
                (device_validation_payload->rdwr_test_result.read_throughput >= CLIENT_GetMinReadThroughput()) &&
                (device_validation_payload->rdwr_test_result.write_throughput >= CLIENT_GetMinWriteThroughput()))
            {
                EPGE_DBG(("GREENLIST VALIDATION PASSED"));
                status =  StoreStorageDeviceInfoInNVRAM(&plug_device);
                EPGE_DBG(("StoreStorageDeviceInfoInNVRAM : returned : Status [%d]", status));
                plugdevice->device.storage_device.report.validation_report.error_code &= (~DVEC_WHITELIST_FAILURE_MASK);
                plugdevice->device.storage_device.report.validation_report.validation_status = VALIDATION_PASSED;
                event = DVE_DEVICE_APPROVED;
            }
            else
            {
                EPGE_DBG(("GREENLIST VALIDATION FAILED"));
                SET_VALIDATION_ERROR_MASK(plugdevice->device.storage_device, DVEC_GREENLIST_FAILURE_MASK);
                event = DVE_DEVICE_VALIDATION_FAIL;
            }
            break;

        case SEQ_READ_THROUGHPUT:
        case SEQ_WRITE_THROUGHPUT:
            EPGE_DBG(("Case: SEQ_READ_THROUGHPUT / SEQ_WRITE_THROUGHPUT"));
            EPGE_DBG(("HandleCoreValidationReport :Currently its not required to handle in Engine"));
            break;

        default:
            EPGE_ERROR_DBG(("ERROR : HandleCoreValidationReport : Case: default : device_validation_payload->test_type is unknown"));
            break;
        }

        EPGE_DBG(("HandleCoreValidationReport : device_handle [%u] read_throughput [%u] \
            write_throughput [%u] validation_status [%u]", plug_device.device_handle,
        plugdevice->device.storage_device.report.validation_report.read_throughput,
        plugdevice->device.storage_device.report.validation_report.write_throughput,
        plugdevice->device.storage_device.report.validation_report.validation_status));

        if (plugdevice->device.storage_device.report.validation_report.validation_status == VALIDATION_FAIL)
        {
            plugdevice->last_error = DEVICE_ERROR_VALIDATION_FAIL;

            /*As per the current requirement it should allow green list failed devices also. Below code
             can be be made configuration if any project requires to fail in the ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE

#ifdef FEATURE_USB_XTVLITE
            EPGE_DBG(("Calling XTVPLUGGABLEDEVICE_SetStorageDeviceMode"));
           // When Core validation fails, EPGE needs to set the device mode with XTV.
            status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(plug_device.device_handle,XINIT_MODE_FULL_PVR,FALSE);
            EPGE_DBG(("XTVPLUGGABLEDEVICE_SetStorageDeviceMode : returned : Status [%d]", status));
#endif /*FEATURE_USB_XTVLITE
            */
        }
    }
    EPGE_DBG(("HandleCoreValidationReport return event[%d]",event));
    ChangeXTVDeviceState(plugdevice->device_handle, event);
    EPGE_DBG(("HandleCoreValidationReport return status[%d]", status));
    return status;
}

static BOOLEAN CheckStorageDeviceFormat(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_foreign_format = FALSE;
    ULONG capabilities_flags = XDEVMAN_LD_CAPABILITY_PVR;
    XDEVMAN_LOGICAL_DEVICE_INFO xtv_device_info = {0};

/*For an external disk, the capabilty flag set by XTV is of type XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE*/
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    if(plug_device->xtv_device.xtv_device_info.location_type == MASS_STORAGE_TYPE_EXTERNAL)
    {
        capabilities_flags = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
    }
#endif
    xstatus =  XTVPLUGGABLEDEVICE_GetDeviceInfo(plug_device->xtv_device.xtv_device_info.xtv_physical_handle,
        capabilities_flags, &xtv_device_info);

    if ( (xstatus == XSTATUS_OK) &&
        (xtv_device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT) )
    {
        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device,
            DVEC_NOT_IN_XTVFS_FORMAT_MASK);
        is_foreign_format = TRUE;
    }

    EPGE_DBG(("CheckStorageDeviceFormat:  is_foreign_format = %d", is_foreign_format));

    return is_foreign_format;
}

static void CheckStorageDeviceCapacity(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    unsigned long long int min_device_capacity = 0;
    unsigned long long int max_device_capacity = 0;
    unsigned long long int device_capacity = 0;
    unsigned long long int sector_count = plug_device->device.storage_device.sector_count_high;

    sector_count = sector_count << 32;
    sector_count = sector_count | plug_device->device.storage_device.sector_count_low;

    min_device_capacity = CLIENT_GetMinStorageDeviceCapacity();
    min_device_capacity *= 1024 * 1024 * 1024; /* Converting from GB to bytes */
    max_device_capacity = CLIENT_GetMaxStorageDeviceCapacity();
    max_device_capacity *= 1024 * 1024 * 1024; /* Converting from GB to bytes */

    device_capacity = ( (plug_device->device.storage_device.sector_size) * sector_count);

    EPGE_DBG(("CheckStorageDeviceCapacity:  min_device_capacity = 0x%llx, max_device_capacity = 0x%llx, device_capacity = 0x%llx",
        min_device_capacity, max_device_capacity, device_capacity));

    if ((device_capacity < min_device_capacity) ||
       (device_capacity > max_device_capacity))
    {
        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_INVALID_SIZE_MASK);
    }
}

static void CheckStorageDeviceSpeed(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    EPGE_DBG(("CheckStorageDeviceSpeed: bus_type = %d, bus_speed = %d", plug_device->bus_type,
        plug_device->bus_info.usb_bus_info.bus_speed));

    if ((plug_device->bus_type == ENG_BUS_TYPE_USB) &&
        ((plug_device->bus_info.usb_bus_info.bus_speed != ENG_USB_BUS_SPEED_HIGH)&&
     (plug_device->bus_info.usb_bus_info.bus_speed != ENG_USB_BUS_SPEED_SUPER)))
    {
        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_INVALID_BUS_SPEED_MASK);
    }
}

static void CheckXTVBit(_in_out_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    if (FALSE == ENGAPIVideoguardIsXtvSupported())
    {
        SET_VALIDATION_ERROR_MASK(plug_device->device.storage_device, DVEC_XTV_BIT_IS_NOT_SET_MASK);
    }
}

static ENG_PLUGGABLE_DEVICE* GetWhiteListDeviceFromHandle(_in_ ULONG device_handle)
{
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    USHORT plug_device_count = 0;

    for (plug_device_count = 0; plug_device_count < EPGE_MAX_NUMBER_OF_PNPDEVICES;
        plug_device_count++)
    {
        if (f_white_list_update_info.device_handle[plug_device_count] == device_handle)
        {
            plug_device = GetDeviceRefFromDeviceHandle (device_handle);
            break;
        }
    }

    return plug_device;
}

static void ResetWhiteListDeviceHandle (_in_ ULONG device_handle)
{
    USHORT plug_device_count = 0;

    for (plug_device_count = 0; plug_device_count < EPGE_MAX_NUMBER_OF_PNPDEVICES;
        plug_device_count++)
    {
        if (f_white_list_update_info.device_handle[plug_device_count] == device_handle)
        {
            f_white_list_update_info.device_handle[plug_device_count] = ILLEGAL_DEVICE_HANDLE;
            break;
        }
    }
}

static void NotifyDeviceFailure(_in_ DEVICE_VALIDATION_EVENT event)
{
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    USHORT plug_device_count = 0;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    for (plug_device_count = 0;
        plug_device_count < pluggable_device_container->master_device_list->list_size;
        plug_device_count++)
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[plug_device_count];

        if (f_white_list_update_info.device_handle[plug_device_count] == plug_device->device_handle)
        {
            ChangeXTVDeviceState(plug_device->device_handle, event);
        }
    }
}

static STATUS RemoveDeviceOnFailure(_in_ USHORT device_handle)
{
    STATUS status = OK;
#ifdef FEATURE_USB_XTVLITE
    if (CLIENT_IsNonCertifiedDeviceAllowedForPVR() != TRUE)
    {
        /* When validation fails, EPGE needs to set the device mode with XTV.*/
        status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(device_handle,XINIT_MODE_FULL_PVR,FALSE);
    }
    EPGE_DBG(("RemoveDeviceOnFailure : returned : Status [%d]", status));
#endif /* FEATURE_USB_XTVLITE */
    return status;
}

static void SendFailedNotification(_out_ ENG_PLUGGABLE_DEVICE* plug_device)
{
    ENG_VALIDATION_REPORT validation_report = {0};

    /*update the validation info */
    plug_device->device.storage_device.report.device_handle = plug_device->device_handle;
    plug_device->device.storage_device.report.validation_report.validation_status = VALIDATION_FAILED;
    plug_device->last_error = DEVICE_ERROR_VALIDATION_FAIL;

    /*notify the application that validation has failed*/
    validation_report.validation_status = VALIDATION_FAILED;
    NotifyStorageDeviceValidationReport(plug_device->device_handle, &validation_report);
}

/*Function to get device address from cached master device list with respect to  device handle.*/
static ENG_PLUGGABLE_DEVICE* GetDeviceRefFromDeviceHandle(_in_ ULONG device_handle)
{
    USHORT count = 0;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    EPGE_DBG(("GetDeviceRefFromDeviceHandle: Input: device_handle [%u] ", device_handle));

    if (pluggable_device_container->master_device_list->list_size > 0)
    {
        for(count = 0; count < pluggable_device_container->master_device_list->list_size; count++ )
        {
            if (pluggable_device_container->master_device_list->plug_device[count].device_handle == device_handle)
            {
                plug_device = &pluggable_device_container->master_device_list->plug_device[count];
                break;
            }
        }
    }

    return plug_device;
}

#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

/*
 * Send the VALIDATION_FAIL notification for the white list update started devices
 * device_handle - ILLEGAL_DEVICE_HANDLE ==> Notify for all the started devices
 * device_handle - <specific device handle> ==> Notify for specific device
 */
static STATUS SendValidationFailNotification(_in_ ULONG device_handle,
        _in_ WHITE_LIST_UPDATE_ERROR_REASON reason)
{
    STATUS status = OK;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    ENG_VALIDATION_REPORT validation_report = {0};
    USHORT plug_device_count = 0;
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    for (plug_device_count = 0;
        plug_device_count < pluggable_device_container->master_device_list->list_size;
        plug_device_count++ )
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[plug_device_count];

        /* Process the device if validation get failed */
        if (f_white_list_update_info.device_handle[plug_device_count] == plug_device->device_handle)
        {
            if ((device_handle != ILLEGAL_DEVICE_HANDLE) && (device_handle != plug_device->device_handle))
            {
                /* Ignore to notify for other devices */
                continue;
            }

            validation_report.validation_status = VALIDATION_FAIL;
            NotifyStorageDeviceValidationReport(plug_device->device_handle,
                                                &validation_report);

            plug_device->last_error = DEVICE_ERROR_VALIDATION_FAIL;

#ifdef FEATURE_USB_XTVLITE
            if ((reason != WHITE_LIST_UPDATE_ERROR_DEVICE_REMOVED) &&
                (CLIENT_IsNonCertifiedDeviceAllowedForPVR() != TRUE))
            {
                EPGE_DBG(("Calling XTVPLUGGABLEDEVICE_SetStorageDeviceMode"));

                /* When validation fails, EPGE needs to set the device mode with XTV.*/
                status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(plug_device->device_handle,XINIT_MODE_FULL_PVR,FALSE);
            }
#endif /*FEATURE_USB_XTVLITE*/

            f_white_list_update_info.device_handle[plug_device_count] = ILLEGAL_DEVICE_HANDLE;

            if ((device_handle != ILLEGAL_DEVICE_HANDLE) && (device_handle == plug_device->device_handle))
            {
                /* Notify only to the received device handle and skip other devices */
                break;
            }
        }
    }

    EPGE_DBG(("SendValidationFailNotification return status[%d] ", status));

    return status;
}


static void HandleEngineValidationReport(_in_  PL_ENGINE_VALIDATION_REPORT* payload)
{
    ENG_VALIDATION_REPORT validation_report = {0};

    validation_report.read_throughput = payload->validation_report.read_throughput;
    validation_report.write_throughput = payload->validation_report.write_throughput;
    validation_report.validation_status = payload->validation_report.validation_status;

    EPGE_DBG(("HandleEngineValidationReport:: Notifying to EPGEngine "));
    EPGE_DBG(("Calling NotifyStorageDeviceValidationReport  with Input :"
        " device_handle [%u] read_throughput [%u] write_throughput [%u] validation_status [%u]",
        payload->device_handle, payload->validation_report.read_throughput,
        payload->validation_report.write_throughput, payload->validation_report.validation_status));

    PrintTimeInTicks();
    NotifyStorageDeviceValidationReport(payload->device_handle, &(validation_report));

    EPGE_DBG(("HandleEngineValidationReport:: Notificaion sent to EPGEngine"));
}

static STATUS HandleCoreValidationReport(_in_ PL_MSTG_TEST_RESULT* device_validation_payload)
{
    STATUS status = ERROR;
    USHORT device_index = 0;
    ENG_VALIDATION_REPORT validation_report = {0};
    ENG_PLUGGABLE_DEVICE plug_device = {0};
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    EPGE_DBG(("HandleCoreValidationReport: Input - request_id [%d] test_type [%u] error_code [%u] read_throughput [%u] write_throughput [%u]",  \
        device_validation_payload->request_id, device_validation_payload->test_type, device_validation_payload->error_code, \
        device_validation_payload->rdwr_test_result.read_throughput, device_validation_payload->rdwr_test_result.write_throughput));

    status = PLUGGABLEDEVICE_GetDeviceFromRequestID(device_validation_payload->request_id, &plug_device);

    if (status == OK)
    {
        validation_report.read_throughput = device_validation_payload->rdwr_test_result.read_throughput;
        validation_report.write_throughput = device_validation_payload->rdwr_test_result.write_throughput;
        validation_report.validation_status = VALIDATION_FAIL;

        switch(device_validation_payload->test_type)
        {
        case SEQ_RDWR_THROUGHPUT:
            EPGE_DBG(("Case: SEQ_RDWR_THROUGHPUT"));
            if ((device_validation_payload->error_code ==WARN_ERROR_OK) &&
                (device_validation_payload->rdwr_test_result.read_throughput >= CLIENT_GetMinReadThroughput()) &&
                (device_validation_payload->rdwr_test_result.write_throughput >= CLIENT_GetMinWriteThroughput()))
            {
                status =  StoreStorageDeviceInfoInNVRAM(&plug_device);
                EPGE_DBG(("StoreStorageDeviceInfoInNVRAM : returned : Status [%d]", status));
                validation_report.validation_status = GREEN_LIST_PASS;
            }
            break;

        case SEQ_READ_THROUGHPUT:
        case SEQ_WRITE_THROUGHPUT:
            EPGE_DBG(("Case: SEQ_READ_THROUGHPUT / SEQ_WRITE_THROUGHPUT"));
            EPGE_DBG(("HandleCoreValidationReport :Currently its not required to handle in Engine"));
            break;

        default:
            EPGE_ERROR_DBG(("ERROR : HandleCoreValidationReport : Case: default : device_validation_payload->test_type is unknown"));
            break;
        }

        EPGE_DBG(("Calling NotifyStorageDeviceValidationReport  with Input : device_handle [%u] read_throughput [%u] \
            write_throughput [%u] validation_status [%u]", plug_device.device_handle,
            validation_report.read_throughput, validation_report.write_throughput, validation_report.validation_status));

        NotifyStorageDeviceValidationReport(plug_device.device_handle, &validation_report);

        if (validation_report.validation_status == VALIDATION_FAIL)
        {
            status = PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle(plug_device.device_handle, &device_index);

            if (status == OK)
            {
                pluggable_device_container->master_device_list->plug_device[device_index].last_error = DEVICE_ERROR_VALIDATION_FAIL;
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR : PLUGGABLEDEVICE_GetDeviceIndexFromDeviceHandle returned ERROR status"));
            }
#ifdef FEATURE_USB_XTVLITE
            EPGE_DBG(("Calling XTVPLUGGABLEDEVICE_SetStorageDeviceMode"));

            /*When Core validation fails, EPGE needs to set the device mode with XTV.*/
            status = XTVPLUGGABLEDEVICE_SetStorageDeviceMode(plug_device.device_handle,XINIT_MODE_FULL_PVR,FALSE);

            EPGE_DBG(("XTVPLUGGABLEDEVICE_SetStorageDeviceMode : returned : Status [%d]", status));
#endif /*FEATURE_USB_XTVLITE*/
        }
    }

    EPGE_DBG(("HandleCoreValidationReport return status[%d]", status));
    return status;
}
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */


static STATUS InitiateGreenListCheck(_in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ BOOLEAN  *notify)
{
    STATUS status = ERROR;
    UBYTE request_id = 0;

    EPGE_DBG(("InitiateGreenListCheck"));

    EPGE_DBG(("Calling APITestMassStorageDevice with Input : device_handle [%u]", plug_device->device_handle));

    status = APITestMassStorageDevice ((UBYTE)plug_device->device_handle, SEQ_RDWR_THROUGHPUT, &request_id);

    EPGE_DBG(("APITestMassStorageDevice: returned : request_id [%d] status [%d]", request_id, status));

    if (status == OK)
    {
        plug_device->request_id = request_id;
    }
    else if (status == NOT_OK || status == ILLEGAL_FEATURE)
    {
        *notify = TRUE;
        status = ERROR;
    }

    EPGE_DBG(("InitiateGreenListCheck : return : notify[%d] status[%d]", *notify, status));

    return status;
}

static void CheckWhiteList(_out_ STORAGE_DEVICE_VALIDATION_STATUS *validation_status,
        _out_ BOOLEAN *notify,_in_ ENG_PLUGGABLE_DEVICE *plug_device)
{
    STATUS status = ERROR;
    UBYTE device_index = 0;
    BOOLEAN same = FALSE;
    CLIENT_DEVICE_INFORMATION device_info_local = {0};
    CLIENT_DEVICE_INFORMATION *device_info = &device_info_local;

    DEVICE_INFORMATION esata_device_info_local = {0};
    DEVICE_INFORMATION *esata_device_info = &esata_device_info_local;
    EPGE_DBG(("CheckWhiteList"));


    if (plug_device->bus_type == ENG_BUS_TYPE_USB)
    {
        status = CLIENT_GetUSBWhiteListDeviceList((void **)&device_info);
        EPGE_DBG(("CLIENT_GetWhiteListedDeviceList : returned : status[%d],list_size [%d] ", status, device_info->list_size));
        if (status == OK)
        {
            for(device_index = 0; device_index<(device_info->list_size); device_index++)
            {
                /* Ignored the vendor_id/product_id for the white listed USB device validation,
                   if vendor_id is defined as IGNORE_VENDOR_ID or product_id is defined as IGNORE_PRODUCT_ID */
                /* NOTE: The ignoring of vendor_id validation is not applicable for Green list cache (NVRAM) and White list update functionality */
                if (((IGNORE_PRODUCT_ID == device_info->usb_device_info [device_index].product_id) ||
                    (plug_device->bus_info.usb_bus_info.product_id ==
                    device_info->usb_device_info[device_index].product_id)) &&
                    ((IGNORE_VENDOR_ID == device_info->usb_device_info [device_index].vendor_id) ||
                    (plug_device->bus_info.usb_bus_info.vendor_id ==
                         device_info->usb_device_info [device_index].vendor_id)))
                {
                    PLUGGABLEDEVICE_SetStaticPVRWhitelistValidationStatus(TRUE);
                    *validation_status = WHITE_LIST_PASS;
                    *notify = TRUE;
                    break;
                }
            }
        }
    }
    else if (plug_device->bus_type == ENG_BUS_TYPE_ESATA)
    {
        esata_device_info->bus_type = ENG_BUS_TYPE_ESATA;
        status = CLIENT_GetWhiteListedDeviceList((void **)&esata_device_info);
        EPGE_DBG(("CLIENT_GetWhiteListedDeviceList : returned : status[%d],list_size [%d] ", status, esata_device_info->list_size));
        if (status == OK)
        {
            for(device_index = 0; device_index< (esata_device_info->list_size); device_index++)
            {
                status = APIStrCmp((const UBYTE *)plug_device->bus_info.esata_bus_info.model_number,
                 (const UBYTE *)(esata_device_info->info_list.esata_device_info[device_index].model_number),&same);
                if ((status == OK) && (same == TRUE))
                {
                    status = APIStrCmp((const UBYTE *)plug_device->bus_info.esata_bus_info.firmware_revision,
                    (const UBYTE *)(esata_device_info->info_list.esata_device_info[device_index].firmware_revision),&same);
                    if ((status == OK) && (same == TRUE))
                    {
                        PLUGGABLEDEVICE_SetStaticPVRWhitelistValidationStatus(TRUE);
                        *validation_status = WHITE_LIST_PASS;
                        *notify = TRUE;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG((" CheckWhiteList : Invalid BusType "));
    }

    EPGE_DBG(("CheckWhiteList : return validation_status[%d] notify[%d]", *validation_status, *notify));
}

static BOOLEAN GetWhiteListUpdateStatus(void)
{
    return f_white_list_update_info.is_in_progress;
}

static void SetWhiteListUpdateProgressStatus(_in_ BOOLEAN white_list_status)
{
    f_white_list_update_info.is_in_progress = white_list_status;
}

static OBJ_TAG GetWhiteListUpdateFileTag(void)
{
    return f_white_list_update_info.tag;
}

static void SetWhiteListUpdateFileTag(_in_ OBJ_TAG tag)
{
    f_white_list_update_info.tag = tag;
}

static STATUS SetWhiteListUpdateTimer(void)
{
    STATUS  status = ERROR;

    f_white_list_update_info.timer.delay        = MAX_WAIT_TIME_WHITE_LIST_UPDATE;
    f_white_list_update_info.timer.timer_proc   = WhiteListUpdateTimerProc;
    f_white_list_update_info.timer_enabled      = TRUE;

    status = TIMEUTIL_SetTimer( &f_white_list_update_info.timer);

    if (status != OK)
    {
        f_white_list_update_info.timer_enabled = FALSE;
        EPGE_DBG(("Failed to set White list update wait Timer "));
    }
    else
    {
        EPGE_DBG(("Wait timer started for %d sec ", MAX_WAIT_TIME_WHITE_LIST_UPDATE));
    }

    return status;
}

static STATUS ClearWhiteListUpdateTimer(void)
{
    STATUS status = ERROR;

    if (f_white_list_update_info.timer_enabled == TRUE)
    {
        f_white_list_update_info.timer_enabled = FALSE;
        status = TIMEUTIL_ClearTimer(&f_white_list_update_info.timer);

        PrintTimeInTicks();
    }

    EPGE_DBG((" ClearWhiteListUpdateTimer return [%d] ", status));
    return status;
}

static STATUS WhiteListUpdateTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS  status  = ERROR;

    EPGE_DBG((" WhiteListUpdateTimerProc received "));

    PrintTimeInTicks();

    status = ClearWhiteListUpdateTimer();

#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    NotifyDeviceFailure(DVE_TUNE_TIMEOUT);
#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
    /* Send the validation failure for all the devices which are in white list update process */
    status = SendValidationFailNotification(ILLEGAL_DEVICE_HANDLE, WHITE_LIST_UPDATE_ERROR_TIMEOUT);
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

    EPGE_DBG((" WhiteListUpdateTimerProc return status[%d] ", status));
    return status;
}

static STATUS GetWhiteListDeviceInfo(_in_ USHORT *list_data, _out_ USB_DEVICE_INFORMATION *device)
{
    USHORT  value   = 0;
    STATUS  status  = ERROR;

    if ((list_data != NULL) && (device != NULL))
    {
        /* Get the vendor id */
        value = *list_data;
        APPBASE_ChangeEndianShort(&value);
        device->vendor_id = value;

        /* Jump to the next data */
        list_data ++;

        /* Get the product id */
        value = *list_data;
        APPBASE_ChangeEndianShort(&value);
        device->product_id = value;

        status = OK;
    }

    return status;
}

static USHORT GetNoOfDevicesInWhiteListValidation(void)
{
    USHORT  device_count   = 0;
    USHORT  device_in_validation_count = 0;

    for(device_count = 0; device_count < EPGE_MAX_NUMBER_OF_PNPDEVICES; device_count++)
    {
        if (f_white_list_update_info.device_handle[device_count] != ILLEGAL_DEVICE_HANDLE)
        {
            device_in_validation_count ++;
        }
    }

    return device_in_validation_count;
}

static void PrintTimeInTicks(void)
{
#ifdef _DEBUG

    ULONG ticks = 0;

    APIGetOSTime(&ticks);

    EPGE_DBG((" PrintTimeInTicks: Time[%ld]", ticks));

#endif /* _DEBUG */
}

static void NotifyStorageDeviceValidationReport(_in_ ULONG device_handle,
        _in_ ENG_VALIDATION_REPORT *validation_report)
{
    BOOLEAN is_epg_notified = FALSE;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    EPGE_DBG(("NotifyStorageDeviceValidationReport: Input - device_handle [%u]  "
        "read_throughput [%u] write_throughput [%u] validation_status [%d]", device_handle,
        validation_report->read_throughput, validation_report->write_throughput,
        validation_report->validation_status));

    if (NotifyStorageDeviceValidationHandler != NULL)
    {
        NotifyStorageDeviceValidationHandler(device_handle, validation_report);
        is_epg_notified = TRUE;
    }

    if (NotifyDeviceValidationHandler != NULL)
    {
        ENGAPIPluggableDeviceGetDeviceFromDeviceHandle (device_handle, &plug_device);

        NotifyDeviceValidationHandler(device_handle, plug_device.device_type);
        is_epg_notified = TRUE;
    }

    if (is_epg_notified == TRUE)
    {
        PrintTimeInTicks();

        /* Starting the timer to wait for URL trigger  */
        if (validation_report->validation_status == WHITE_LIST_UPDATE_REQUIRED)
        {
            SetWhiteListUpdateTimer();
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR : NotifyStorageDeviceValidationReport : cannot "
            "notify Storage device validation report to EPG, as handler is not registered"));
    }
}

void RestartWhiteListUpdateTimer (void)
{
    PLUGGABLE_DEVICE_CONTAINER *pluggable_device_container = NULL;
    ENG_PLUGGABLE_DEVICE *plug_device = NULL;
    int count = 0;

    pluggable_device_container = PLUGGABLEDEVICE_GetPluggableDeviceContainer();

    for (count = 0; count < pluggable_device_container->master_device_list->list_size; count++)
    {
        plug_device = &pluggable_device_container->master_device_list->plug_device[count];

        if ( (plug_device->device_type == ENG_DEVICE_TYPE_MASS) &&
             (plug_device->device.storage_device.report.validation_report.validation_status == FURTHER_VALIDATION_REQUIRED))
        {
            SetWhiteListUpdateTimer();
            break;
        }
    }
}


