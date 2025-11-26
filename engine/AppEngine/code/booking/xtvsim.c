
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
*  Task/Module Name    :  XTV Application XTV PVR Service module              *
*  File Name           :  XtvSim.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Service              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.14.1.7  $$Author:   sujaln  $$Date:   Jul 09 2007 16:08:32  $ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "deviceman.h"
#include "x37_xdevman.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apigui.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "appmgr.h"
#include "apixdbg.h"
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

#include "mspif.h"

/* *LPS headers*/
#include "lpsapi_init.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"

/* AppEngine specific headers */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "profile.h"

#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvsignup.h"
#include "xtvcontrol.h"
#include "stream.h"
#include "system.h"
#include "xtvappinit.h"
#include "states.h"
#include "xtvrcm.h"
#include "biss.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "parental.h"
#include "videoguard.h"
#include "storage.h"
#include "appeng_mutex.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

/*For Logger*/
#include "applog.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVSIM_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/* The below XTV functions are externed as they are not exposed through xtv1_037.h.
   This compiler macro would be removed once XTV gives proper changes.
   This would be handled along with ULive00695617. */
#ifdef ENGINE_XTVFS_GHOST_FILE_DELETION
    extern XSTATUS XUTIL_DISK_RunGhostFilesCleanup(void);
    extern XSTATUS XUTIL_DISK_AbortGhostFilesCleanup(void);
#endif /* ENGINE_XTVFS_GHOST_FILE_DELETION */

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/
typedef struct _REC_STREAM_INFO
{
    XPROGRAM_ID rec_prog_id;
    XCONNECTION rec_xcon;
} REC_STREAM_INFO;


UBYTE   g_xtvsim_comp_id = INVALID_COMP_ID;

static LPS_NOTIFY_PROGRAM_PAYLOAD f_last_xtv_event_status = {{0},0,{0}};
static LPS_NOTIFY_RECORD_PAYLOAD f_last_xtv_event_record_status = {{0},0,{0}};

/* currently recording progids and xcons will be stored in f_rec_info */
static REC_STREAM_INFO f_rec_info[EPGE_MAX_NUM_TUNERS];

/* XTV callback function handler */
/* Event status callback */
static XTVEventStatusChangeClBk
    notifyXTVEventStatusChange      = NULL;

/* Record event status callback */
static XTVEventRecordStatusChangeClBk
    notifyXTVEventRecordStatusChange= NULL;

/* Remind event status callback */
static XTVEventReminderClBk
    notifyXTVEventReminder          = NULL;

/* Group event cancel callback */
static GroupEventCancelClBk
    notifyGroupEventCancel = NULL;

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static STATUS HandleXTVNotifications(_in_ ULONG event, _in_ void* payload, BOOLEAN is_propagate);
static STATUS InvokeHandler(_in_ void* payload, _in_ BOOLEAN is_propagate);
static STATUS HandleXTVDevManEvents(_in_ void* payload);
static STATUS HandleLPSEvents(_in_ void* payload, _in_ BOOLEAN is_propagate);
static STATUS HandleLPSXcatalogProgramNoifications(_in_ void* payload, _in_
    BOOLEAN is_propagate);
static STATUS HandleLPSXcatalogRecordNoifications(_in_ void* payload, _in_
    BOOLEAN is_propagate);
static STATUS HandleLPSXcatalogRemindNoifications(_in_ void* payload);


static void NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *rem_payload);
static void NotifyReminderToEPG(_in_ LOCATOR *xtvlocator, _in_ XULONG reminder_type);
static void NotifyReminderToITV(_in_ LOCATOR *xtvlocator, _in_ XULONG reminder_type);
static XSTATUS GetXTVReminderInfoToNotifyInteractive(
        _in_ LOCATOR *event_locator,_out_ APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA *data);

static void handleXTVEventNotification(LPS_NOTIFY_PROGRAM_PAYLOAD *prog_notify_payload,
    BOOLEAN is_propagate);

static BOOLEAN IsServicePresent(_in_ LOCATOR *xtvlocator);

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
static XSTATUS HandleXTVTranscodeSeriesNotification(_in_ XPROGRAM_ID prog_id);
#endif /* FEATURE_SYNC_AND_GO */
static void handleGroupEventNotification(_in_ LOCATOR *locator);
/*********************External Functions exposed*****************************/


/* Registers the application callback handler for xtv event status */
void
    ENGAPIXtvSimRegisterXtvEventNotificationHandler(_in_ XTVEventStatusChangeClBk clbkFunc)
    {
        EPGE_ENTRY_DBG((" ENGAPIXtvSimRegisterXtvEventNotificationHandler"));
        notifyXTVEventStatusChange = clbkFunc;
        EPGE_EXIT_DBG((" ENGAPIXtvSimRegisterXtvEventNotificationHandler"));
    }

/* Registers the application callback handler for record notification */
void
    ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler(_in_ XTVEventRecordStatusChangeClBk clbkFunc)
    {
        EPGE_ENTRY_DBG((" ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler"));
        notifyXTVEventRecordStatusChange = clbkFunc;
        EPGE_EXIT_DBG((" ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler"));
    }

/* Registers the application callback handler for reminder notification */
void
    ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(_in_ XTVEventReminderClBk clbkFunc)
    {
        EPGE_ENTRY_DBG((" ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler"));

        notifyXTVEventReminder = clbkFunc;
        if(clbkFunc != NULL)
        {
            XTVSIM_CreateReminderListToNotify();
        }

        /* ReminderList To Notify should not be cleared as once interactive is launched it will
             not recieve the reminders which were added to reminder queue earlier.  */

        /* else
        {
            XTVSIM_ClearReminderListToNotify();
        }*/


        EPGE_EXIT_DBG((" ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler"));
    }

void ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler(_in_ GroupEventCancelClBk clbkFunc)
{
    EPGE_ENTRY_DBG((" ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler"));
    notifyGroupEventCancel = clbkFunc;
    EPGE_EXIT_DBG((" ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler"));
}

/****************Functions Internal To AppEngine ******************************/

void XTVSIM_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("XTVSIM_RegisterForXDebug"));
    memset(f_rec_info, 0, EPGE_MAX_NUM_TUNERS * sizeof(REC_STREAM_INFO));
    EPGE_EXIT_DBG(("XTVSIM_RegisterForXDebug"));
}

void XTVSIM_RegisterForXDebug()
{
    EPGE_ENTRY_DBG(("XTVSIM_RegisterForXDebug"));
    APPDebugRegisterCompXDebug("XSIM:EPGE", &g_xtvsim_comp_id);
    EPGE_EXIT_DBG(("XTVSIM_RegisterForXDebug"));
}

STATUS XTVSIM_Handler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;

    BOOKING_MODULE_LOCK;
    status = HandleXTVNotifications(event, payload, TRUE);
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS XTVSIM_Propagate(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;
    status = HandleXTVNotifications(event, payload, FALSE);
    return status;
}

STATUS XTVSIM_HandleLPSEvents(_in_ void* payload, _in_ BOOLEAN is_propagate)
{
    STATUS status = OK;
    status = HandleLPSEvents(payload, is_propagate);
    return status;
}

/* Get the XTV event locator(Program id) of the current recording event on the given service reference */
XSTATUS
    XTVSIM_GetCurrentRecordingXTVEventFromService( _in_ SERVICE_REF *service_ref,
        _out_ LOCATOR *xtv_locator)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR;
        LOCATOR             xtv_event_locator   = {0};
        DVB_SERVICE_INFO    service_info        = {0};
        BOOLEAN             is_same_service     = FALSE;
        XUSHORT             event_index         = 0;

        if(service_ref != NULL && xtv_locator != NULL)
        {
            for(event_index = 0; event_index < EPGE_MAX_NUM_TUNERS; event_index++)
            {
                if(f_rec_info[event_index].rec_prog_id != XPROGHANDLE_ILLEGAL)
                {
                    xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                    xtv_event_locator.loc.xtv_prog_id = f_rec_info[event_index].rec_prog_id;

                    xstatus = ENGAPIXtvEimGetXTVEventServiceInfo(&xtv_event_locator, &service_info);
                    if(xstatus == XSTATUS_OK)
                    {
                        is_same_service = APPBASE_CompareDVBServiceRef(service_ref,&service_info.serv_ref);
                    }

                    if (xstatus == XSTATUS_OK && is_same_service == TRUE)
                    {
                        xtv_locator->loc.xtv_prog_id = f_rec_info[event_index].rec_prog_id;
                        break;
                    }
                }
            }

        }

        return xstatus;
    }

XSTATUS XTVSIM_GetServiceLocatorFromXtvLocator(_in_ LOCATOR *xtv_locator, _out_ LOCATOR *serv_locator)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVSIM_GetServiceLocatorFromXtvLocator  "));

    xstatus = LPS_API_XCtlgGetServiceLocatorFromXtvLocator(xtv_locator,serv_locator);
    EPGE_DBG((" XTVSIM_GetServiceLocatorFromXtvLocator return :, status [%d]", xstatus));
    EPGE_EXIT_DBG((" XTVSIM_GetServiceLocatorFromXtvLocator  "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/*It returns true if any recording going on otherwise false */
XSTATUS
    XTVSIM_IsAnyRecordingGoingOn(_out_ BOOLEAN *is_rec_going)
    {
         XUSHORT      count              = 0;
         XSTATUS      xstatus            = XSTATUS_OK;

         for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
         {
            if(f_rec_info[count].rec_prog_id != XPROGRAM_ID_ILLEGAL)
            {
                *is_rec_going = TRUE;
                break;
            }
        }
        return xstatus;
    }

XSTATUS
    XTVSIM_SetClientPowerNeed (XBOOL power_state)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR;
        DEVICEMAN_CLIENT_HANDLE client_handle = XTVAPPINIT_GetDeviceManagerHandle();
        EPGE_DBG((" XTVSIM_SetClientPowerNeed client_handle = [%d]", client_handle));
        if (client_handle != DEVICEMAN_CLIENT_HANDLE_INVALID)
        {
            xstatus = DEVICEMAN_SetClientPowerNeed (client_handle,
                                                    CLIENT_GetHDDSpinDownDeviceID(),
                                                    power_state);
        }
        EPGE_DBG((" XTVSIM_SetClientPowerNeed returns status [%d]", xstatus));
        return xstatus;
    }

XSTATUS XTVSIM_SetXTVEventPlaybackRecommendedStatus(
                                _in_ XPROGRAM_ID prog_id,
                                _in_ XBOOL is_playback_recommended)
{
    XSTATUS     xstatus     = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus(prog_id,is_playback_recommended);
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS
    XTVSIM_GetHDDPowerState (_in_ UBYTE device_id, _out_ ULONG *current_status)
    {
        XSTATUS                 xstatus         = XSTATUS_ERROR;
        DEVICEMAN_POWER_STATE   Device_status   = E_DEVICEMAN_POWER_STATE_UNDEF;

        xstatus = DEVICEMAN_GetPowerState (device_id, &Device_status);
        *current_status = (ULONG)Device_status;

        return xstatus;
    }

XSTATUS XTVSIM_GetHDDState (_out_ ULONG *current_status)
{
    XSTATUS     xstatus                             = XSTATUS_ERROR;
    XUCHAR      data[XUTIL_MAX_FATAL_ERROR_STATUS]  = {0};
    XDATA       fatal_error                         = {0};
    XSTATUS     error_status                        = XSTATUS_OK;

    if (current_status != NULL)
    {
        *current_status = DEVICEINFO_DEVICE_UNDEF;

        fatal_error.data    = data;
        fatal_error.length  = XUTIL_MAX_FATAL_ERROR_STATUS;

        xstatus = LPS_API_GetFatalErrorStatus(&fatal_error);

        EPGE_DBG(("XTVSIM_GetHDDState[ LPS_API_GetFatalErrorStatus xstatus %d ]",xstatus));

        memcpy(&error_status, fatal_error.data,sizeof(XSTATUS));

        /*
            In case of zapper XUTIL_GetFatalErrorStatus will return ERROR to indicate that DISK is not there;
            as its a zapper box and this api is not being used anywhere; so can afford to do that.
        */

        if ((xstatus == XSTATUS_ERROR) || (error_status == XSTATUS_DISK_FAIL))
        {
            /*Set status as OK only*/
            xstatus = XSTATUS_OK;
            *current_status = (ULONG)DEVICEINFO_DISK_STATE_FAILED;
            EPGE_DBG((" XSTATUS_DISK_FAIL "));
        }
        else
        {
            EPGE_DBG(("Unkown error"));
        }
    }

    return xstatus;
}

XSTATUS XTVSIM_CreateReminderListToNotify(void)
{
    XSTATUS xstatus = XSTATUS_OK;

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_XCtlgCreateReminderListToNotify();
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS XTVSIM_GetInternalHDDFailureReason (_out_ USHORT *failure_reason)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSTATUS fail_reason = XSTATUS_OK;

    if(NULL != failure_reason)
    {
        /* get the failure reason from XTV */
        xstatus = XDEVMAN_GetDeviceExtendedErrorInfo (XDEVMAN_INTERNAL_DISK_HANDLE, XSTATUS_DISK_FAIL, &fail_reason);

        if (XSTATUS_OK == xstatus)
        {
            /* convert xtv error to engine error */
            *failure_reason = SYSTEM_GetErrorReasonFromXTVErrorReason (fail_reason);
        }
        else
        {
            EPGE_DBG(("XTVSIM_GetInternalHDDFailureReason : Unkown error"));
            *failure_reason = DISK_FAIL_REASON_UNKNOWN;
        }
    }
    return xstatus;
}

XSTATUS
    XTVSIM_GetCardSlotFromCAServiceID(_in_ ULONG ca_service_id, _out_ TAG* slot_number)
    {
        XSTATUS     xstatus                         = XSTATUS_ERROR;
        ULONG       slot                            = 0;

        XDATA       ca_service_id_data              = {0};
        XDATA       ca_service_data                 = {0};
        XUCHAR      in_data[CA_SERV_ID_LENGTH]      = {0};
        XUCHAR      out_data[CA_SERV_DATA_LENGTH]   = {0};

        /* assign memory for output */
        ca_service_data.data    = out_data;
        ca_service_data.length  = CA_SERV_DATA_LENGTH;

    #ifndef CPU_BIG_ENDIAN
           /* Create input (CA Service ID) - BIG Endian */
        in_data[0] = (XUCHAR) ((ca_service_id & 0xFF000000UL) >> 24);
            in_data[1] = (XUCHAR) ((ca_service_id & 0x00FF0000UL) >> 16);
            in_data[2] = (XUCHAR) ((ca_service_id  & 0x0000FF00UL) >> 8);
            in_data[3] = (XUCHAR) (ca_service_id  & 0x000000FFUL );
        #else
            *((XULONG *)(in_data)) = ca_service_id;
        #endif

        ca_service_id_data.data     = in_data;
        ca_service_id_data.length   = CA_SERV_ID_LENGTH;

        /* Get Ca Service Data from Ca service ID */
        xstatus = XUTIL_GetCaHandleByCaServiceId(ca_service_id_data, &ca_service_data);

        if(xstatus == XSTATUS_OK)
        {
            /* Get the slot number from bytes 3 and 4 (big endian) */
            slot =   (((ca_service_data.data[2] & 0x00FF) << 8) | (ca_service_data.data[3] & 0x00FF));
            *slot_number = (TAG)slot;
        }

        return xstatus;
    }



XSTATUS XTVSIM_XTVShutdown(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPS_API_XTVShutDown();

    EPGE_DBG(("XTVSIM_XTVShutdown  return : status [%d]", xstatus));
    return xstatus;
}


XSTATUS XTVSIM_HandleStandby(_in_ OPERATING_MODES mode)
{
    XSTATUS xstatus       = XSTATUS_ERROR;

#ifdef ENGINE_XTVFS_GHOST_FILE_DELETION
    XSTATUS   status       = XSTATUS_ERROR;
    ULONG     hdd_state  = 0;
#endif

    EPGE_DBG(("XTVSIM_HandleStandby: Operating mode [%d]", mode));

#ifdef ENGINE_XTVFS_GHOST_FILE_DELETION
      status = XTVSIM_GetHDDState(&hdd_state);
      EPGE_DBG((" XTVSIM_HandleStandby:Hard disk state %ld status %u",hdd_state,status));

    switch (mode)
    {
    case NORMAL_MODE:
    if ((XSTATUS_OK == status) && (hdd_state != DEVICEINFO_DISK_STATE_FAILED))
    {
        xstatus = XUTIL_DISK_AbortGhostFilesCleanup();
        EPGE_DBG(("XTVSIM_HandleStandby: XUTIL_DISK_AbortGhostFilesCleanup()"
        " returned xstatus [%d].", xstatus));
    }
    break;

    case STANDBY_MODE:
    if ((XSTATUS_OK == status) && (hdd_state != DEVICEINFO_DISK_STATE_FAILED))
    {
        xstatus = XUTIL_DISK_RunGhostFilesCleanup();
        EPGE_DBG(("XTVSIM_HandleStandby: XUTIL_DISK_RunGhostFilesCleanup()"
        " returned xstatus [%d].", xstatus));
    }
    break;

    case SHUTDOWN_MODE:
        xstatus = XSTATUS_OK;
        break;

    default:
        EPGE_ERROR_DBG(("Unknown STB operating mode [%d]", mode));
        break;
    }

#endif /* ENGINE_XTVFS_GHOST_FILE_DELETION */

    EPGE_DBG(("XTVSIM_HandleStandby: exits with xstatus [%d]", xstatus));
    return xstatus;
}

BOOLEAN XTVSIM_IsCurrentlyRecording(_in_ XCONNECTION xconn, _out_ LOCATOR *xprog_loc)
{
    BOOLEAN is_rec =FALSE;
    XSTATUS xstatus=XSTATUS_ERROR;
    LOCATOR prog_handle_loc;
    XPROGRAM_ID xprog_id;

    if (NULL != xprog_loc)
    {
        xstatus = XPVR_GetProgramId(xconn, &xprog_id);

        if (XSTATUS_OK == xstatus)
        {
            BOOKING_MODULE_LOCK;
            prog_handle_loc.loc.xtv_prog_id =xprog_id;
            is_rec= LPS_API_XCtlgIsCurrentlyRecording(&prog_handle_loc);
            xprog_loc->loc.xtv_prog_id =xprog_id;
            BOOKING_MODULE_UNLOCK;
        }
    }
    return is_rec;
}

STATUS XTVSIM_TriggerLastXTVEventStatus(void)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG((" XTVSIM_TriggerLastXTVEventStatus"));
    if (notifyXTVEventStatusChange != NULL)
    {
        notifyXTVEventStatusChange(&f_last_xtv_event_status.xtv_locator,
            f_last_xtv_event_status.notification_reason,
            f_last_xtv_event_status.extra_data.xproperty_type);
    }
    EPGE_EXIT_DBG((" XTVSIM_TriggerLastXTVEventStatus"));
    return status;
}

STATUS XTVSIM_TriggerLastXTVRecordStatus(void)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG((" XTVSIM_TriggerLastXTVRecordStatus"));

    if(notifyXTVEventRecordStatusChange != NULL)
    {
        if((f_last_xtv_event_record_status.xtv_locator.loc_type == LOCATOR_TYPE_XTV_EVENT) &&
            (f_last_xtv_event_record_status.xtv_locator.loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL))
        {
            notifyXTVEventRecordStatusChange(&f_last_xtv_event_record_status.xtv_locator,
            f_last_xtv_event_record_status.notification_reason,
            f_last_xtv_event_record_status.extra_data.record_failure_reason);


            EPGE_DBG((" Locator = %d \t Notifying Record Status with Notification Type = %d \t Notification Reason = %d",
                     f_last_xtv_event_record_status.xtv_locator.loc.xtv_prog_id,
                     f_last_xtv_event_record_status.notification_reason,
                     f_last_xtv_event_record_status.extra_data.record_failure_reason));
        }
    }
    EPGE_EXIT_DBG((" XTVSIM_TriggerLastXTVRecordStatus"));
    return status;
}

XSTATUS XTVSIM_GetApproxEstimatedDiskDuration(_out_ XLONG *disk_duration)
{
    XSTATUS status = XSTATUS_OK;

    EPGE_ENTRY_DBG((" XTVSIM_GetApproxEstimatedDiskDuration"));

    BOOKING_MODULE_LOCK;
    status = LPS_API_XCtlgGetApproxEstimatedDiskDuration(disk_duration);
    BOOKING_MODULE_UNLOCK;

    EPGE_EXIT_DBG((" XTVSIM_GetApproxEstimatedDiskDuration"));
    return status;
}


/* Get the Estimated Free Disk size in Kilo bytes(KB)  */
XSTATUS XTVSIM_GetApproxFreeDiskSize(_in_ XLONG xfilter_type,
                                     _in_ XBOOL add_deleted,
                                     _in_ XBOOL remove_booked,
                                     _out_ XULONG *disk_size)
{
    XSTATUS status = XSTATUS_OK;

    EPGE_ENTRY_DBG((" XTVSIM_GetApproxFreeDiskSize"));

    BOOKING_MODULE_LOCK;
    status = LPS_API_XCtlgGetApproxFreeDiskSize(xfilter_type, add_deleted, remove_booked, disk_size);
    BOOKING_MODULE_UNLOCK;

    EPGE_EXIT_DBG((" XTVSIM_GetApproxFreeDiskSize"));
    return status;
}

XSTATUS XTVSIM_DeleteAllItemsByFilterData(_in_ XULONG filter_data,
                                        _in_ XFILTER_FUNC_TYPE catalog_filter,
                                        _in_ XSORT_FUNC_TYPE catalog_sort)
{
    XSTATUS status = XSTATUS_OK;

    EPGE_ENTRY_DBG((" XTVSIM_DeleteAllItemsByFilterData"));

    BOOKING_MODULE_LOCK;
    status = LPS_API_XCtlgDeleteAllItemsByFilterData(filter_data, catalog_filter, catalog_sort);
    BOOKING_MODULE_UNLOCK;

    EPGE_EXIT_DBG((" XTVSIM_DeleteAllItemsByFilterData"));
    return status;
}

STATUS XTVSIM_NotifyXTVEventStatus(_in_ LOCATOR xtv_locator,
                                            _in_ XULONG notification_reason,
                                            _in_ XULONG extra_info)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG((" XTVSIM_NotifyXTVEventStatus"));
    if (notifyXTVEventStatusChange != NULL)
    {
        notifyXTVEventStatusChange(&xtv_locator, notification_reason, extra_info);
    }
    EPGE_EXIT_DBG((" XTVSIM_NotifyXTVEventStatus"));
    return status;
}


static STATUS HandleXTVNotifications(_in_ ULONG event, _in_ void* payload,
    BOOLEAN is_propagate)
{
    STATUS status = ERROR;

    if (payload != NULL)
    {
        switch (event)
        {
        case AP_EV_XCATALOG_NOTIFY_PROGRAM:
        case AP_EV_XCATALOG_NOTIFY_RECORD:
        case AP_EV_XCATALOG_NOTIFY_REMIND:
        case AP_EV_XCONFLICT_NOTIFY:
        {
            status = InvokeHandler(payload, is_propagate);
        }
        break;

        case AP_EV_XDEVICE_MANAGER:
        {
            status = HandleXTVDevManEvents(payload);
        } /* End case AP_EV_XDEVICE_MANAGER*/
        break;

        default:
                break;
        } /* End Switch */
    }
    return status;
}

static STATUS InvokeHandler(_in_ void* payload, _in_ BOOLEAN is_propagate)
{
    LPS_XTV_NOTIFY_PARAMS *lps_xtv_params = NULL;

    lps_xtv_params = (LPS_XTV_NOTIFY_PARAMS *)payload;
    BOOKING_MODULE_LOCK;
    lps_xtv_params->handlerFunc((void *)payload, is_propagate);
    BOOKING_MODULE_UNLOCK;

    /* the handler function for XCATALOG events defined in LPS,
     * so AppEngine invokes in its context.*/
    return OK;
}

static STATUS HandleXTVDevManEvents(_in_ void* payload)
{
    XNOTIFY_PAYLOAD *xpayload = NULL;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLONG rb_duration = 0;
    RB_TRANSITION_ACTION rb_transition_action = RB_TRANSITION_ACTION_NONE;
#endif
    XSTATUS xstatus = XSTATUS_ERROR;

    if(payload != NULL)
    {
        xpayload = (XNOTIFY_PAYLOAD *) payload;

        if (xpayload->reason == E_XDEVICE_MANAGER_NOTIFY)
        {
            switch((xpayload->result).unsigned_short_val[0])
            {
                case E_DEVICEMAN_POWER_STATE_OFF:
                case E_DEVICEMAN_POWER_STATE_TURNING_OFF:
                case E_DEVICEMAN_POWER_STATE_TURNING_ON:
                case E_DEVICEMAN_POWER_STATE_ON:
                EPGE_DBG((" Got the AP_EV_XDEVICE_MANAGER notification"));
                {
                    SYSTEM_DeviceStatusHandler(DEVICE_TYPE_HDD,
                                        (xpayload->result).unsigned_short_val [1],
                                        DEVICE_STATUS_MODE_POWER_STATE,
                                        (ULONG)(xpayload->result).unsigned_short_val [0]);

                    if ((xpayload->result).unsigned_short_val [0] == E_DEVICEMAN_POWER_STATE_ON )
                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                        rb_transition_action= XTVREVIEWBUFFER_GetRBTransitionAction();
                        xstatus = XTVCONTROL_GetReviewBufferDuration(&rb_duration);
                        if ((xstatus == OK) && (rb_duration > 0) && (rb_transition_action ==  RB_TRANSITION_ACTION_NONE))
                        {
                            XTVREVIEWBUFFER_SetRBTransitionAction(RB_TRANSITION_ACTION_START_PENDING);
                            XTVREVIEWBUFFER_StartReviewBuffer(FALSE);
                        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                    }

                } /*E_DEVICEMAN_POWER_STATE_ON...*/
                break;

                default:
                    EPGE_ERROR_DBG(("HandleXTVNotifications:Unknown Type event=%d",(xpayload->result).unsigned_short_val[0]));
                break;
            }
        }
    }
    return OK;
}

static STATUS HandleLPSEvents(_in_ void* payload, _in_ BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD *lps_payload = NULL;
    STATUS status = OK;

    lps_payload = (LPS_EVENT_NOTIFY_PAYLOAD *)payload;
    switch(lps_payload->lps_event_id)
    {
        case LPS_EV_XCONFLICT_NOTIFY:
            {
                status = XTVRCM_ConflictHandler(AP_EV_XCONFLICT_NOTIFY, (void *)&(lps_payload->payload.conflict_payload));
            }
            break;

        case LPS_EV_XCATALOG_NOTIFY_PROGRAM:
            {
                status = HandleLPSXcatalogProgramNoifications(
                            (void *) &lps_payload->payload.prog_payload, is_propagate);
            }
            break;


        case LPS_EV_XCATALOG_NOTIFY_RECORD:
            {
                status = HandleLPSXcatalogRecordNoifications(
                    (void *) &lps_payload->payload.prog_payload, is_propagate);
            }
            break;


        case LPS_EV_XCATALOG_NOTIFY_REMIND:
            {
                status = HandleLPSXcatalogRemindNoifications((void *) &lps_payload->payload.prog_payload);
            }
            break;


        default:
            break;
    }

    return status;
}

static STATUS HandleLPSXcatalogProgramNoifications(_in_ void* payload, _in_
    BOOLEAN is_propagate)
{
    STATUS status = OK;
    LPS_NOTIFY_PROGRAM_PAYLOAD *lps_payload = NULL;

    lps_payload = (LPS_NOTIFY_PROGRAM_PAYLOAD *)payload;

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
    if(E_XCATALOG_NOTIFY_PROGRAM_ADDED == lps_payload->notification_reason)
    {
        HandleXTVTranscodeSeriesNotification(lps_payload->xtv_locator.loc.xtv_prog_id);
    }
#endif /* FEATURE_SYNC_AND_GO */

    if ((E_XCATALOG_NOTIFY_PROGRAM_UPDATED == lps_payload->notification_reason) &&
        (E_XCATALOG_PROP_PURCHASE_PACKETS == lps_payload->extra_data.xproperty_type))
    {
        Videoguard_CA_FECM_QUERY(lps_payload->xtv_locator.loc.xtv_prog_id);
    }
    if (lps_payload->notification_reason == E_XPUSH_NOTIFY_SIGNUP_UPDATED)
    {
        handleGroupEventNotification(&lps_payload->xtv_locator);
    }
    else if ((TRUE == is_propagate) && (notifyXTVEventStatusChange != NULL))
    {
        handleXTVEventNotification(lps_payload, is_propagate);
    }

    return status;
}

static STATUS HandleLPSXcatalogRecordNoifications(_in_ void* payload, _in_
    BOOLEAN is_propagate)
{
    XPVR_PROGRAM_INFO prog_info = {0};
    LPS_NOTIFY_RECORD_PAYLOAD *lps_payload = NULL;
    LOCATOR *loc = NULL;
    ULONG count = 0;
    STATUS status = OK;
    BOOLEAN notify_epg = FALSE;
    BOOLEAN is_same_xcon = FALSE;
    BOOLEAN is_recording = FALSE;
    BOOLEAN is_same_prog_id = FALSE;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    lps_payload = (LPS_NOTIFY_RECORD_PAYLOAD *)payload;
    loc = &lps_payload->xtv_locator;

    XPVR_GetProgramInfo(loc->loc.xtv_prog_id, &prog_info);
    switch(lps_payload->notification_reason)
    {
        case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
        {
            BOOKING_MODULE_LOCK;
            is_recording = LPS_API_XCtlgIsCurrentlyRecording(&lps_payload->xtv_locator);
            BOOKING_MODULE_UNLOCK;

            if(is_recording == TRUE)
            {
                for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
                {
                    if(f_rec_info[count].rec_xcon == prog_info.rec_xcon[0])
                    {
                        is_same_xcon = TRUE;
                        notify_epg = TRUE;
                        f_rec_info[count].rec_prog_id = loc->loc.xtv_prog_id;
                        break;
                    }
                    else if(f_rec_info[count].rec_prog_id == loc->loc.xtv_prog_id)
                    {
                        is_same_prog_id = TRUE;
                        notify_epg = TRUE;
                        f_rec_info[count].rec_xcon = prog_info.rec_xcon[0];
                        break;
                    }
                }

                if(is_same_xcon == FALSE && is_same_prog_id == FALSE)
                {
                    for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
                    {
                        if(f_rec_info[count].rec_prog_id == XPROGRAM_ID_ILLEGAL)
                        {
                            f_rec_info[count].rec_xcon = prog_info.rec_xcon[0];
                            f_rec_info[count].rec_prog_id = loc->loc.xtv_prog_id;
                                notify_epg = TRUE;
                            break;
                        }
                    }
                }
            }
#ifdef FEATURE_BISS
            BISS_HandleRecordStartNotification(loc,prog_info.rec_xcon[0]);
#endif /* FEATURE_BISS */
        }
        break;

        case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
            notify_epg = TRUE;
            /* no break, which has to perform below operation also */
        case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
        {
#ifdef FEATURE_PRIME_TIME
            BOOKING_MODULE_LOCK;
            is_recording = LPS_API_XCtlgIsCurrentlyPTRecordingStopped(&lps_payload->xtv_locator);
            BOOKING_MODULE_UNLOCK;
#endif /* FEATURE_PRIME_TIME */

            if (is_recording == TRUE)
            {
                notify_epg = TRUE;
            }
            else
            {
                for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
                {
                    if(f_rec_info[count].rec_prog_id == loc->loc.xtv_prog_id)
                    {
#ifdef FEATURE_BISS
                        BISS_ClearBissRecordingServiceState(f_rec_info[count].rec_xcon);
#endif /* FEATURE_BISS */
                        f_rec_info[count].rec_prog_id = XPROGRAM_ID_ILLEGAL;
                        f_rec_info[count].rec_xcon = XCONNECTION_INVALID;
                        notify_epg = TRUE;
                        break;
                    }
                }
            }
        }
        break;

        default:
            break;
    }

    if (TRUE == notify_epg)
    {
        if ((TRUE == is_propagate) && (notifyXTVEventRecordStatusChange != NULL))
        {
            notifyXTVEventRecordStatusChange(&lps_payload->xtv_locator,
                lps_payload->notification_reason,
                (XULONG)lps_payload->extra_data.record_failure_reason);
        }
        f_last_xtv_event_record_status = *lps_payload;
    }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_XCATALOG_PROGRAM_NOTIFICATIONS;
        ems_msg.info.program_data.is_recording = is_recording;
        ems_msg.info.program_data.prog_id = loc->loc.xtv_prog_id;
        ems_msg.info.program_data.xconn = prog_info.rec_xcon[0];
        ems_msg.info.program_data.notify_reason = lps_payload->notification_reason;
        ems_msg.info.program_data.record_failure_reason = (XULONG)lps_payload->extra_data.record_failure_reason;
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    return status;
}

static STATUS HandleLPSXcatalogRemindNoifications(_in_ void* payload)
{
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};

    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_REMINDER_NOTIFICATION;
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    NotifyReminderToApplication((LPS_NOTIFY_REMINDER_PAYLOAD *) payload);
    return OK;
}

static void NotifyReminderToEPG(_in_ LOCATOR *xtvlocator, _in_ XULONG reminder_type)
{
    if (notifyXTVEventReminder != NULL)
    {
        notifyXTVEventReminder(xtvlocator, reminder_type);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyReminderToEPG: Callback function to EPG is null"));
    }
}

static void NotifyReminderToITV(
    _in_ LOCATOR *xtvlocator, _in_ XULONG reminder_type)
{
    BOOLEAN itv_notify_reminder = FALSE;
    XULONG reason = AP_EV_XCATALOG_NOTIFY_REMIND;
    APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA data = {{0}};

    itv_notify_reminder = ENGAPIAppStateIsITVReminderNotificationEnabled();
    if ((reminder_type == XTV_REMINDER_NOTIFY_TYPE_REMIND) && (itv_notify_reminder == TRUE))
    {
        EPGE_DBG(("NotifyReminderToITV: Reminder notified to ITV App"));
        GetXTVReminderInfoToNotifyInteractive(
                    xtvlocator,
                    &data);

        APPMGRInvokeOperation(APPMGR_CB_BOOK_SIGNALITVREMINDER, (void *)&data);
    }
    else
    {
        ENGAPIAppStateSetReminderLocator(xtvlocator);
        if (reminder_type == XTV_REMINDER_NOTIFY_TYPE_TUNE)
        {
            reason = AP_EV_XCATALOG_NOTIFY_AUTO_TUNE;
        }
        else
        {
            reason = AP_EV_XCATALOG_NOTIFY_REMIND;
        }
        EPGE_DBG(("NotifyReminderToITV: Shutdown ITV App - Reason[0x%x] ", reason));
        ENGAPIAppStateSetLastITVExitEvent(reason);
        ApplicationExitInteractive();
    }
}

static void NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *rem_payload)
{
    APPLICATION_TYPE app_type = A_NONE;

    if (IsServicePresent(&rem_payload->xtv_locator) == TRUE)
    {
        app_type = ENGAPIStatesGetApplicationType();
        if (app_type == A_EPG)
        {
            NotifyReminderToEPG(&rem_payload->xtv_locator, rem_payload->reminder_type);
        }
        else if (app_type == A_ITV)
        {
            NotifyReminderToITV(&rem_payload->xtv_locator, rem_payload->reminder_type);
        }
    }
    else
    {
        EPGE_DBG(("NotifyReminderToApplication: Service not found in list - Suppress notification"));
        ENGAPIXtvEimBookedEventAccepted(&rem_payload->xtv_locator);
    }
}

static BOOLEAN IsServicePresent(_in_ LOCATOR *xtvlocator)
{
    BOOLEAN service_found = FALSE;
    LOCATOR service_locator = {0};

    BOOKING_MODULE_LOCK;
    service_found = LPS_API_XCtlgGetServiceLocatorFromXtvLocator(xtvlocator, &service_locator);
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    if((service_found == TRUE) && (PROFILE_IsProfileModeActive() == TRUE))
    {
        service_found = PROFILE_FindServiceInActiveProfile(&service_locator);
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

    EPGE_DBG(("IsServicePresent service_found[%d]",service_found));

    return service_found;
}

static XSTATUS GetXTVReminderInfoToNotifyInteractive(
    _in_ LOCATOR *event_locator,
    _out_ APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA *data)
{
    XSTATUS                 xstatus                     = XSTATUS_ERROR;
    SCHEDULE_EVENT          event_info                  = {{0}};
    static UBYTE            event_name[APPMGR_MAX_EVENT_NAME_LEN] = {0};
    USHORT                  event_name_size         =APPMGR_MAX_EVENT_NAME_LEN;
    DVB_SERVICE_INFO        serv_info                   = {0};
    AUTO_TUNE_OPTION        auto_tune_option            = REMIND;
    XTV_BOOKING_TYPE        booking_type                = XTV_BOOKING_TYPE_UNKNOWN;
    XBOOL                   is_auto_tune                = XFALSE;
    UBYTE                   si_data                     = 0;
    UBYTE                   si_flags                        = 0;

    xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(event_locator, &event_info);
    xstatus |= ENGAPIXtvEimGetXTVEventName(event_locator, XFALSE, event_name,
                                                          &event_name_size);
    xstatus |= ENGAPIXtvEimGetXTVEventServiceInfo(event_locator, &serv_info);

    if(xstatus == OK)
    {
        data->event = event_info.evt_grid_item;
        data->event.event_name = event_name;
        data->service_ref = serv_info.serv_ref;

        si_data = event_info.evt_grid_item.event_content;

        ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

        if(si_flags & CONTENT_BIT_PPV_FLAG)
        {
            data->flags = APPMGR_BOOK_PPV_EVENT;
        }

        xstatus = STORAGE_GetAutoTuneOption(&auto_tune_option);
        if((xstatus == OK) && (auto_tune_option == AUTO_TUNE))
        {
            is_auto_tune = XTRUE;
        }
        else
        {
            xstatus = ENGAPIXtvEimGetXTVEventBookingType(event_locator, &booking_type);
            if (XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND == booking_type)
            {
                is_auto_tune = XTRUE;
            }
        }

        if(is_auto_tune == XTRUE)
        {
            data->flags |= APPMGR_BOOK_PREFER_AUTO_TUNE;
        }
    }

    return xstatus;
}

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
static XSTATUS HandleXTVTranscodeSeriesNotification(_in_ XPROGRAM_ID prog_id)
{
    XBOOL is_transcode = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_src_locator = {0};
    LOCATOR transcode_event_loc = {0};
    LPS_TRANSCODE_EVENT_PROPERTY transcode_property = {0};
    XSIGNUP_HANDLE collection_signup_handle = {0};
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_SERIES;

    transcode_event_loc.loc.xtv_prog_id = prog_id;
    transcode_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    EPGE_DBG(("HandleXTVTranscodeSeriesNotification prog_id[%ld]",prog_id));

    if ((XTVSIGNUP_GetSignupHandleFromXtvLocator(&transcode_event_loc,
         &collection_type, &collection_signup_handle) != XSTATUS_OK) ||
         (collection_signup_handle.id == ILLEGAL_XSIGNUP_ID))
    {
        EPGE_ERROR_DBG(("XTVSIGNUP_GetSignupHandleFromXtvLocator xstatus[%d],"
            "collection_type[%d],signupid[%ld]",xstatus, collection_type,
            collection_signup_handle.id));
    }
    else if ((ENGAPIXtvSignupGetBooleanProperty(collection_signup_handle.id,
               XTV_COLLECTION_TYPE_SERIES, XTV_PROP_IS_TRANSCODE,
               &is_transcode) != XSTATUS_OK) || (is_transcode != XTRUE))
    {
        EPGE_ERROR_DBG(("ENGAPIXtvSignupGetBooleanProperty:xstatus[%d],"       \
                        "is_transcode[%d]", xstatus, is_transcode));
    }
    else if ((LPS_API_GetTranscodeEventProperty(&transcode_event_loc,
                &transcode_property)) != XSTATUS_OK)
    {
        EPGE_ERROR_DBG(("LPS_API_GetTranscodeEventProperty:,"                  \
                "profile_id[%ld],source_prog_id[%ld]",                         \
                transcode_property.profile_id,                                 \
                transcode_property.source_id));
    }
    else
    {
        EPGE_DBG(("HandleXTVTranscodeSeriesNotification:profile_id[%ld],"   \
                 "source_prog_id[%ld], transcode_prog_id[%ld]",                \
                 transcode_property.profile_id,                                \
                 transcode_property.source_id,                            \
                 transcode_event_loc.loc.xtv_prog_id));

        xtv_src_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_src_locator.loc.xtv_prog_id = transcode_property.source_id;

        xstatus = LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession(
            &xtv_src_locator, transcode_property.profile_id, &transcode_event_loc);

        EPGE_DBG(("LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession: xstatus[%d]",
            xstatus));

    }
    EPGE_DBG(("HandleXTVTranscodeSeriesNotification:xstatus[%d]", xstatus));
    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

/* XTV event status notification handler */
static void handleXTVEventNotification(LPS_NOTIFY_PROGRAM_PAYLOAD *prog_notify_payload, BOOLEAN is_propagate)
{
    BOOLEAN is_equal = FALSE;
    BOOLEAN is_notify = FALSE;

    if ( (E_XCATALOG_PROP_KEEP == prog_notify_payload->extra_data.xproperty_type) ||
        (E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS == prog_notify_payload->extra_data.xproperty_type) ||
        (E_XCATALOG_PROP_IS_BEING_TRANSFERRED == prog_notify_payload->extra_data.xproperty_type) ||
        (E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT == prog_notify_payload->extra_data.xproperty_type) ||
        (E_XCATALOG_PROP_IS_FAILED == prog_notify_payload->extra_data.xproperty_type) )
    {
        is_notify = TRUE;
    }
    else
    {
        ENGAPIAppBaseEqualLocator(&prog_notify_payload->xtv_locator, &f_last_xtv_event_status.xtv_locator, &is_equal);

        if ((is_equal == FALSE) ||
            (prog_notify_payload->notification_reason != f_last_xtv_event_status.notification_reason) ||
            (prog_notify_payload->extra_data.xproperty_type != f_last_xtv_event_status.extra_data.xproperty_type))
        {
            is_notify = TRUE;
        }
        f_last_xtv_event_status = *prog_notify_payload;
    }

	if (prog_notify_payload->notification_reason == E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED)
	{
	    EPGE_DBG(("handleXTVEventNotification Explicitly changing to updated"));
		prog_notify_payload->notification_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	}

    if (TRUE == is_notify)
    {
        EPGE_DBG(("handleXTVEventNotification notification_reason[%lu]"
                    "xproperty_type [%lu]",
            prog_notify_payload->notification_reason,
            prog_notify_payload->extra_data.xproperty_type));

        notifyXTVEventStatusChange(&prog_notify_payload->xtv_locator, prog_notify_payload->notification_reason,
            prog_notify_payload->extra_data.xproperty_type);
    }
}

static void handleGroupEventNotification(_in_ LOCATOR *locator)
{
    if (notifyGroupEventCancel != NULL)
    {
        EPGE_DBG(("handleGroupEventNotification: Notifying Group Delete to application"));
        notifyGroupEventCancel(locator);
    }
}


