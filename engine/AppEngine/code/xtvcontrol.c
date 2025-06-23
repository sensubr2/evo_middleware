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
*  Project Name        :  APPEngine                                           *
*  Task/Module Name    :  XTV Control Module                                  *
*  File Name           :  XTVControl.c                                        *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Xtv Control                  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.9  $$Author:   rajaneethy  $$Date:   Nov 10 2006 20:25:58  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "device.h"

/* Xtv related header files */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "xsignup.h"

/* Core headers */
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "appmgr.h"
#include "apidbm.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"
#include "appevent.h"

/* Nvram */
#include "apidev.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_xsetup.h"


/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "purchase.h"
#include "stream.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "pluggabledevice.h"

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
#include "xdebug_osd.h"
#include "apievent.h"
#endif /*FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT*/
#include "clientdef.h"

/*For Logger*/
#include "applog.h"


#define MINIMUM_DISK_SIZE_LIMIT_ALLOWED (420)

/* generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XTVCONTROL_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
extern void XTVEIM_UpdateReminderTimeNotify(USHORT notification_time);
#endif /*FEATURE_BOOKED_PROGRAMS_IN_NVRAM*/

/* To maintain info of allowed service types on which RB can start */
static SERVICE_TYPE_MASK f_rb_service_type_mask = SERV_TYPE_MASK_UNKNOWN;

/*To maintain info of HDD format initiation*/
static XBOOL f_is_hdd_format_initiated = XFALSE;

/* Local Function declarations */
static  XSTATUS GetDiskSize(_in_ XQUOTA_ID quota_id, _in_ XTV_DISK_USAGE_TYPE usage_type, _out_ XULONG *disk_size);

static XLONG GetDiskDurationTime(_in_ XQUOTA_ID quota_id, _in_ XTV_DISK_USAGE_TYPE usage_type);

/* Get full, free & used disk data */
static void GetDiskInfo( _in_ XQUOTA_ID partion_type,
    _in_ XULONG xtv_physical_handle, _out_ DISKSPACE_INFO *disk_space);

/* Get estimated disk data */
static XSTATUS GetEstimatedDiskInfo(_out_ XLONG *disk_duration, _out_ XULONG *disk_size);
#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
static XUSHORT GetXDEBUGEventCode(_in_ ULONG core_event_code);
#endif

static XSTATUS GetTotalNumberOfSR( _in_ FRONTEND_TYPE frontend_type, _in_ UBYTE frontend_sr,
                            _out_ XULONG *new_total_sr, _out_ USHORT *current_total_sr) ;

static void MapCoreToXFrontEndType( _in_ FRONTEND_TYPE frontend_type, _out_ XFRONTEND_TYPE *x_frontend_type );

#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
static XSTATUS GetInternalDiskLogicalHandle(_out_ XULONG *xtv_logical_handle);

static XSTATUS FormatDisk(void);
#endif

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
static void GetPartHandleFromXTVPhysicalHandle(_in_ XULONG xtv_physical_handle,
    _in_out_ XQUOTA_ID *partition_type);
#endif

/*********************External Functions exposed*****************************/

/* Get the Disk duration in seconds */
XSTATUS
    ENGAPIXtvControlGetDiskDurationTime(_in_ XTV_DISK_PARTITION_TYPE partition_type, _in_ XTV_DISK_USAGE_TYPE usage_type,
        _out_ XLONG *duration)
    {
        XSTATUS      status = XSTATUS_PARAM_ERROR;
        XLONG        disk_duration = 0;

        EPGE_ENTRY_DBG((" ENGAPIXtvControlGetDiskDurationTime"));
        if(duration != NULL)
        {
            switch(partition_type)
            {
                case USER_PARTITION:
                    disk_duration = GetDiskDurationTime(XQUOTA_ID_USER,usage_type);
                    break;

                case NETWORK_PARTITION:
                    disk_duration = GetDiskDurationTime(XQUOTA_ID_NETWORK,usage_type);
                    break;

                case MASTER_PARTITION:
                    disk_duration = GetDiskDurationTime(XQUOTA_ID_USER,usage_type);
                    disk_duration += GetDiskDurationTime(XQUOTA_ID_NETWORK,usage_type);
                    break;
            }
            *duration = disk_duration;
            status = XSTATUS_OK;
        }
        EPGE_EXIT_DBG((" ENGAPIXtvControlGetDiskDurationTime "));
        return status;
    }

/* Get the Disk size in Kilo bytes  */
XSTATUS
    ENGAPIXtvControlGetDiskSize(_in_ XTV_DISK_PARTITION_TYPE partition_type, _in_ XTV_DISK_USAGE_TYPE usage_type,
        _out_ XULONG *size)
    {
        XSTATUS      status = XSTATUS_PARAM_ERROR;
        XULONG        disk_size = 0;

        EPGE_ENTRY_DBG((" ENGAPIXtvControlGetDiskSize"));
        if(size != NULL)
        {
            switch(partition_type)
            {
                case USER_PARTITION:
                    status = GetDiskSize(XQUOTA_ID_USER,usage_type, size);
                    break;

                case NETWORK_PARTITION:
                    status = GetDiskSize(XQUOTA_ID_NETWORK,usage_type, size);
                    break;

                case MASTER_PARTITION:
                    status = GetDiskSize(XQUOTA_ID_USER,usage_type, size);
                    status |= GetDiskSize(XQUOTA_ID_NETWORK,usage_type, &disk_size);
            *size += disk_size;
                    break;
        default:
             EPGE_ERROR_DBG((" ENGAPIXtvControlGetDiskSize: Invalid Partition type"));
                    break;
            }
        }
        EPGE_EXIT_DBG((" ENGAPIXtvControlGetDiskSize "));
        return status;
    }
XSTATUS
    ENGAPIXtvControlFormatDiskAsync(_in_ XTV_DISK_PARTITION_TYPE partition_type)
{
    XSTATUS status = XSTATUS_ERROR;
    XTV_DISK_PARTITION_TYPE payload;

    if((partition_type <= MASTER_PARTITION) && (partition_type > 0))
    {
        payload = partition_type;
        if(OK == APISendSelfEvent(AP_EV_MISC_FORMAT_DISK, &payload,
            sizeof(XTV_DISK_PARTITION_TYPE)))
        {
        status = XSTATUS_OK;
        }
    }
    return status;
}
void XTVCONTROL_HandleFormatDisk(_in_ void *payload)
{
    XSTATUS status = XSTATUS_ERROR;
    XTV_DISK_PARTITION_TYPE *pl = (XTV_DISK_PARTITION_TYPE *)payload;

    if (pl != NULL)
    {
        status = ENGAPIXtvControlFormatDisk(*pl);
#ifdef ENABLE_REF_API_SUPPORT
        if(status != XSTATUS_OK)
        {
            VWSS_API_Disable_RequestsBlock();
        }
#endif
    }
}

/* Foramt the disk based on disk partion type */
XSTATUS
    ENGAPIXtvControlFormatDisk(_in_ XTV_DISK_PARTITION_TYPE partition_type)
    {
        XSTATUS    status = XSTATUS_ERROR;
        ULONG      disk_status = DEVICEINFO_DISK_STATE_FAILED;
        XULONG xquota_id = XQUOTA_ID_ILLEGAL;

        status = XTVSIM_GetHDDState(&disk_status);

        if(status == OK)
        {
           if(disk_status != DEVICEINFO_DISK_STATE_FAILED)
           {
               EPGE_ENTRY_DBG((" ENGAPIXtvControlFormatDisk"));
               if(partition_type == MASTER_PARTITION)
               {
                  EPGE_DBG(("APPENG: <<< Format Disk is in Progress"));
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
                    status = FormatDisk();
#else /* FEATURE_HDD_EXTENDER_SUPPORT */
                    status = XUTIL_DiskFormat();
#endif/* FEATURE_HDD_EXTENDER_SUPPORT */
               }
               else if(partition_type == USER_PARTITION || partition_type == NETWORK_PARTITION)
               {
                   if(partition_type == USER_PARTITION)
                   {
                       xquota_id = XQUOTA_ID_USER;
                   }
                   else
                   {
                       xquota_id = XQUOTA_ID_NETWORK;
                   }

                   status = XTVSIM_DeleteAllItemsByFilterData(xquota_id,
                                E_XFILTER_RECORDED_BY_QUOTA, E_XSORT_NONE);

                   if(status == XSTATUS_OK)
                   {
                       EPGE_DBG((" XTVSIM_DeleteAllItemsByFilterData status:%d",status));
                   }
               }
            }
            else
            {
                 EPGE_DBG(("ENGAPIXtvControlFormatDisk: <<< Format Disk is in Progress"));
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
                status = FormatDisk();
#else /* FEATURE_HDD_EXTENDER_SUPPORT */
                 status = XUTIL_DiskFormat();
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
            }
        }

        EPGE_EXIT_DBG((" ENGAPIXtvControlFormatDisk "));
        return status;
    }

XSTATUS
    ENGAPIXtvControlIsQuotaPresent( XTV_XQUOTA_ID xquota_id,_out_ XBOOL* is_quota_present)
    {
        XSTATUS xstatus =XSTATUS_ERROR;
        xstatus=XQUOTA_IsPresent(xquota_id, is_quota_present);
        return xstatus;
    }

XSTATUS
    ENGAPIXtvControlGetDownloadedDiskSize(_out_ XULONG *total_downloaded_disk_space)
    {
        XSTATUS xstatus = XSTATUS_PARAM_ERROR;
        xstatus=LPS_API_GetXTVDownloadedEventDiskSize(total_downloaded_disk_space);
        EPGE_DBG((" ENGAPIXtvControlGetDownloadedDiskSize: xstatus = %u ",xstatus));
        return xstatus;
    }

XSTATUS
    ENGAPIXtvControlGetDiskSpaceInfo(_in_ XTV_DISK_PARTITION_TYPE partition_type,
    _in_ XULONG xtv_physical_handle,
    _out_ DISKSPACE_INFO *disk_space)
    {
    XSTATUS              xstatus            = XSTATUS_PARAM_ERROR;
    DISKSPACE_INFO net_disk_space   = {0};

        EPGE_ENTRY_DBG((" ENGAPIXtvControlGetDiskSpaceInfo"));
    EPGE_DBG((" ENGAPIXtvControlGetDiskSpaceInfo::partition_type = %u",partition_type));

        if(disk_space != NULL)
        {
            switch( partition_type )
            {
                case USER_PARTITION:
            GetDiskInfo( XQUOTA_ID_USER, xtv_physical_handle, disk_space);
            xstatus = GetEstimatedDiskInfo(&(disk_space->estiamted_disk_duration), &(disk_space->estiamted_disk_size));
                    break;

                case NETWORK_PARTITION:
              GetDiskInfo( XQUOTA_ID_NETWORK, xtv_physical_handle, disk_space);
              xstatus = XSTATUS_OK;
                    break;

                case MASTER_PARTITION:
            GetDiskInfo( XQUOTA_ID_USER, xtv_physical_handle, disk_space);
            GetDiskInfo( XQUOTA_ID_NETWORK, xtv_physical_handle, &net_disk_space);

            disk_space->full_disk_size += net_disk_space.full_disk_size;
            disk_space->full_disk_duration += net_disk_space.full_disk_duration;
            disk_space->free_disk_size += net_disk_space.free_disk_size;
            disk_space->free_disk_duration += net_disk_space.free_disk_duration;
            disk_space->used_disk_size += net_disk_space.used_disk_size;
            disk_space->used_disk_duration += net_disk_space.used_disk_duration;
            xstatus = XSTATUS_OK;
                    break;
        default:
            EPGE_ERROR_DBG(("ENGAPIXtvControlGetDiskSpaceInfo: Invalid Partition type"));
            break;
            }
        }

    EPGE_DBG((" ENGAPIXtvControlGetDiskSpaceInfo: xstatus = %u ",xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvControlGetDiskSpaceInfo "));

        return xstatus;
    }

XSTATUS ENGAPIXtvControlGetActualFreeDiskSize(_in_ XTV_DISK_PARTITION_TYPE partion_type, _out_ XULONG* disk_size)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;

    EPGE_ENTRY_DBG((" ENGAPIXtvControlGetActualFreeDiskSize"));
    EPGE_DBG((" ENGAPIXtvControlGetActualFreeDiskSize: partion_type = %u",partion_type));

    if(partion_type == USER_PARTITION)
    {
        xstatus = GetDiskSize(XQUOTA_ID_USER, XTV_DISK_FREE_ADDING_GHOSTEVENTS, disk_size);
        EPGE_DBG((" ENGAPIXtvControlGetActualFreeDiskSize: disk_size  = %lu, xstatus = %u",*disk_size, xstatus));
    }
    else/*Actual free disk size is not supported for Network & Master Partition types. But Engine should not throw exception. So return disk size Zero & status, XSTATUS_OK*/
    {
        xstatus = XSTATUS_OK;
    }
    EPGE_DBG((" ENGAPIXtvControlGetActualFreeDiskSize: xstatus = %u",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvControlGetActualFreeDiskSize"));
    return xstatus;
}

XBOOL ENGAPIXtvControlIsHDDFormatedInitated(void)
{
    EPGE_ENTRY_DBG((" ENGAPIXtvControlIsHDDFormatedInitated"));
    EPGE_DBG((" ENGAPIXtvControlIsHDDFormatedInitated: f_is_hdd_format_initiated = %d",
        f_is_hdd_format_initiated));
    EPGE_EXIT_DBG((" ENGAPIXtvControlIsHDDFormatedInitated"));
    return f_is_hdd_format_initiated;
}

/****************Functions Internal To AppEngine ******************************/

/*  Get the last played program */
XSTATUS
    XTVCONTROL_GetLastPlayedBackProgram(_out_ XPROGRAM_ID *program_id)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(program_id != NULL)
        {
            status = XSETUP_GetLastPlayedProg(program_id);
            EPGE_DBG(("XTVCONTROL_GetLastPlayedBackProgram: XSETUP_GetLastPlayedProg status=%d ",status));
        }

        return status;
    }

/* Sets the number of Explicit bookings allowed */
XSTATUS
    XTVCONTROL_SetNumberOfAllowedBookings(_in_ USHORT num_of_bookings)
    {
        /* Mutex - LOCK/UNLOCK is not required here, as it is called only from Appengine. */
        LPS_API_SetNumberOfAllowedBookings(num_of_bookings);
        EPGE_DBG(("XTVCONTROL_SetNumberOfAllowedBookings: maximum allowed number of explicit booking =%d ",num_of_bookings));
        return XSTATUS_OK;
    }

/* Gets whether subtitles of the same language as the audio language will be shown */
XSTATUS
    XTVCONTROL_GetShowRedundantSubtitle(_out_ XBOOL *show)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(show != NULL)
        {
            status = XSETUP_GetShowRedundantSubtitle(show);
        }

        return status;
    }

/* Sets whether subtitles of the same language as the
   audio language will be shown. */
XSTATUS
    XTVCONTROL_SetShowRedundantSubtitle(_in_ XBOOL show)
    {
        XSTATUS status = XSTATUS_ERROR;

        status = XSETUP_SetShowRedundantSubtitle(show);

        return status;
    }

/* Sets CA hole skip length in seconds */
STATUS
    XTVCONTROL_SetCAHoleSkipLength(_in_ ULONG skip_length)
    {
        STATUS status = ERROR;

        status = APISetCoreConfigParam(CA_HOLE_SKIP_LENGTH_SECONDS, (TAG)skip_length);

        return status;
    }

/* Gets the allowed service type mask */
XSTATUS
    XTVCONTROL_GetRBAllowedServiceTypes(_out_ ULONG *allowed_service_type_mask)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(allowed_service_type_mask != NULL)
        {
            *allowed_service_type_mask = f_rb_service_type_mask;
            status = XSTATUS_OK;
        }
        return status;
    }

/* Sets the allowed service type mask */
XSTATUS
    XTVCONTROL_SetRBAllowedServiceTypes(_in_ ULONG allowed_service_type_mask)
    {
        f_rb_service_type_mask = (SERVICE_TYPE_MASK)allowed_service_type_mask;

        return XSTATUS_OK;
    }

/* Sets the time before the event start that the PSC must
   post reminder to the application */
XSTATUS
    XTVCONTROL_SetEventReminderNotificationTime(_in_ XUSHORT duration)
    {
        XSTATUS status = XSTATUS_OK;

        /* Mutex - LOCK/UNLOCK is not required here, as it is called only from Appengine. */
        status = LPS_API_XSETUPSetReminderNotificationTime(duration);

        return status;
    }

XSTATUS
    XTVCONTROL_SetLPSConfigParams(_in_ LPS_CONFIG_PARAMS lps_config_param,_in_ void *value)
    {
        STATUS status = XSTATUS_OK;

        /* Mutex LOCK/UNLOCK is not done here since, this will be called only from Appengine */
        status = LPS_API_SetConfigParams(lps_config_param,value);

        return (XSTATUS)status;
    }



/* Gets the lower limit of the disk space at which the PSC should
   notify Disk immediate conflict */
XSTATUS
    XTVCONTROL_GetDiskEventConflictNotifyTime(_out_ XLONG *duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(duration != NULL)
        {
            status = XSETUP_GetDiskSizeLimit((XDURATION *)duration);
        }

        return status;
    }

/* Sets the lower limit of the disk space at which the PSC should
   notify Disk immediate conflict */
XSTATUS
    XTVCONTROL_SetDiskEventConflictNotifyTime(_in_ XLONG duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(duration >= MINIMUM_DISK_SIZE_LIMIT_ALLOWED)
        {
            status = XSETUP_SetDiskSizeLimit((XDURATION)duration);
        }

        return status;
    }

/* Get the disk event deletion mode */
XSTATUS
    XTVCONTROL_GetDeletionMode(_out_ XDEL_MODE *disk_deletion_mode)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(disk_deletion_mode != NULL )
        {
            status = XSETUP_GetDeletionMode(disk_deletion_mode);
        }

        return status;
    }

/* Set the disk event deletion mode */
XSTATUS
    XTVCONTROL_SetDeletionMode(_in_ XDEL_MODE disk_deletion_mode)
    {
        XSTATUS status = XSTATUS_ERROR;

        status = XSETUP_SetDeletionMode(disk_deletion_mode);
        /* Set the same settings to NVRAM also */
        if(status == XSTATUS_OK)
        {
            STORAGE_SetDeletionMode(disk_deletion_mode);
        }

        return status;
    }

/* Get the RB Duration */
XSTATUS
    XTVCONTROL_GetReviewBufferDuration(_out_ XLONG *duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(duration != NULL)
        {
#ifdef FEATURE_XTV_TWO_STEP_INIT
        status = XSTATUS_ERROR;
        if(SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
        {
            EPGE_DBG(("Calling API XSETUP_GetReviewBufferDuration"));
            status = XSETUP_GetReviewBufferDuration((XDURATION *)duration);
            EPGE_DBG((" XSETUP_GetReviewBufferDuration : returned : status [%d] duration [%ld]",status,(*duration)));
        }
        }
        EPGE_DBG((" XSETUP_GetReviewBufferDuration return status [%d] ",status));
        return status;
    }

/*  Set the RB Duration  */
XSTATUS
    XTVCONTROL_SetReviewBufferDuration(_in_ XLONG duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

     if(duration >= 0 )
        {
            status = XSETUP_SetReviewBufferDuration(duration);
        }
        return status;
    }

/* Gets the review buffer default start time */
XSTATUS
    XTVCONTROL_GetRBRecordStartTime(_out_ USHORT *start_time)
    {
        XSTATUS xstatus = XSTATUS_PARAM_ERROR;

        if(start_time != NULL)
        {
            xstatus = STORAGE_GetRBRecordStartTime(start_time);
            EPGE_DBG((" STORAGE_GetRBRecordStartTime xstatus=%d",xstatus));
        }
        return xstatus;
    }

/* Retreives the LED display mode */
XSTATUS
    XTVCONTROL_GetLEDMode(_out_ XLED_MODE *mode)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(mode != NULL)
        {
            status = XSETUP_GetLedMode(mode);
            EPGE_DBG((" XSETUP_GetLedMode status:%d",status));
        }
        return status;
    }

/* Set the LED display mode */
XSTATUS
    XTVCONTROL_SetLEDMode(_in_ XLED_MODE mode)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(mode >= 0)
        {
            status = XSETUP_SetLedMode(mode);
            EPGE_DBG((" XSETUP_SetLedMode status:%d",status));
        }
     return status;
    }

/* Retreives the default average bitrate */
XSTATUS
    XTVCONTROL_GetDefaultAverageBitrate(_out_ XULONG *bitrate)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(bitrate != NULL)
        {
            status = XSETUP_GetDefaultAverageBitrate(bitrate);
            EPGE_DBG((" XSETUP_GetDefaultAverageBitrate status=%d,bitrate=%lu",status,(*bitrate)));
        }
        return status;
    }

/* Sets the default average bitrate*/
XSTATUS
    XTVCONTROL_SetDefaultAverageBitrate(_in_ XULONG bitrate)
    {
        XSTATUS status = XSTATUS_OK;

        status = XSETUP_SetDefaultAverageBitrate(bitrate);
        EPGE_DBG((" XSETUP_SetDefaultAverageBitrate status=%d",status));

        return status;
    }

/* Returns whether the closed captions are set for the system */
XSTATUS
    XTVCONTROL_GetClosedCaptionsState(_out_ XBOOL *state)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(state != NULL)
        {
            status = XSETUP_GetClosedCaptions(state);
            EPGE_DBG((" XSETUP_GetClosedCaptions status=%d",status));
        }

        return status;
    }

/* Sets the closed captions for the system.*/
XSTATUS
    XTVCONTROL_SetClosedCaptionsState(_in_ XBOOL state)
    {
        XSTATUS status = XSTATUS_ERROR;

        status = XSETUP_SetClosedCaptions(state);
        EPGE_DBG((" XSETUP_SetClosedCaptions status=%d",status));

        return status;
    }

/* Get the available number of tuners */
XSTATUS
    XTVCONTROL_GetNumTuners(_out_ XULONG *num_tuners)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(num_tuners != NULL)
        {
            status = XSETUP_GetNumAvailableTuners(num_tuners);
            EPGE_DBG((" ENGAPIXtvControlGetNumTuners status:%d,num_tuners=%lu",status,num_tuners));
        }
     return status;
    }

/*  Set the available number of tuners */
XSTATUS
    XTVCONTROL_SetNumTuners(_in_ XULONG num_tuners)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(num_tuners > 0)
        {
            status = XSETUP_SetNumAvailableTuners(num_tuners);
            EPGE_DBG((" XSETUP_SetNumAvailableTuners status:%d,num_tuners=%lu",status,num_tuners));
        }
        return status;
    }

/* Retrives maximum latency allowed for a recording. */
XSTATUS
    XTVCONTROL_GetAllowedLatency(_out_ XLONG *duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(duration != NULL)
        {
            status = XSETUP_GetAllowedLatency((XDURATION *)duration);
            EPGE_DBG((" XSETUP_GetAllowedLatency status:%d,duration=%ld",status,duration));
        }
        return status;
    }

/* Sets maximum latency allowed for a recording. Beyond this amount,
   the recording is considered partial */
XSTATUS
    XTVCONTROL_SetAllowedLatency(_in_ XLONG duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(duration >= 0)
        {
            status = XSETUP_SetAllowedLatency(duration);
        }
        return status;
    }

/* Get the Start & End extension times */
XSTATUS
    XTVCONTROL_GetRecordGuardTime(_in_ XTV_GUARD_TIME_TYPE guard_time_type, _out_ XLONG *duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(NULL != duration)
        {
            if(guard_time_type == START_EXTENSION)
            {
                status = XSETUP_GetStartRecordGuardTime((XDURATION *)duration);
                EPGE_DBG((" XSETUP_GetStartRecordGuardTime status:%d,duration=%l",status,(*duration)));
            }
            else if(guard_time_type == END_EXTENSION)
            {
                status = XSETUP_GetEndRecordGuardTime((XDURATION *)duration);
                EPGE_DBG((" XSETUP_GetEndRecordGuardTime status:%d,duration=%l",status,(*duration)));
            }
        }
        return status;
    }

/* Set the Start & End extension times  */
XSTATUS
    XTVCONTROL_SetRecordGuardTime(_in_ XTV_GUARD_TIME_TYPE guard_time_type,_in_ XULONG duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

     if(guard_time_type == START_EXTENSION)
        {
            status = XSETUP_SetStartRecordGuardTime(duration);
            EPGE_DBG((" XSETUP_SetStartRecordGuardTime status:%d,duration=%l",status,duration));
        }
        else if(guard_time_type == END_EXTENSION)
        {
            status = XSETUP_SetEndRecordGuardTime(duration);
            EPGE_DBG((" XSETUP_SetEndRecordGuardTime status:%d,duration=%l",status,duration));
        }
        return status;
    }

/* Get the Favorite subtitle language */
XSTATUS
    XTVCONTROL_GetFavSubtitleLanguage(_out_ ISO639 *language, _out_ USHORT *length)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;
        XDATA   xdata;

        if(language != NULL)
        {
            xdata.data = language->lang;
            xdata.length = sizeof(language->lang);
            status = XSETUP_GetFavoriteSubtitleLanguage(&xdata);
            *length = (USHORT)(xdata.length);
            EPGE_DBG((" XSETUP_GetFavoriteSubtitleLanguage status:%d,length=%d",status,(*length)));
        }
        return status;
    }

/* Set the Favorite subtitle language */
XSTATUS
    XTVCONTROL_SetFavSubtitleLanguage(_in_ ISO639 *language, _in_ USHORT length)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;
        XDATA   xdata;

        if(language != NULL)
        {
            xdata.data = language->lang;
            xdata.length = (XUSHORT)length;
            status = XSETUP_SetFavoriteSubtitleLanguage(&xdata);
            EPGE_DBG((" XSETUP_SetFavoriteSubtitleLanguage status:%d",status));
        }
        return status;
    }

/* Get the Favorite audio language */
XSTATUS
    XTVCONTROL_GetFavAudioLanguage(_out_ ISO639 *language, _out_ USHORT *length)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;
        XDATA   xdata;

        if(language != NULL)
        {
            xdata.data = language->lang;
            xdata.length = sizeof(language->lang);
            status = XSETUP_GetFavoriteAudioLanguage(&xdata);
            *length = (USHORT)(xdata.length);
            EPGE_DBG((" XSETUP_GetFavoriteAudioLanguage status:%d,length=%d",status,(*length)));
        }
        return status;
    }

/* Set the Favorite audio language */
XSTATUS
    XTVCONTROL_SetFavAudioLanguage(_in_ ISO639 *language, _in_ USHORT length)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;
        XDATA   xdata;

        if(language != NULL)
        {
            xdata.data = language->lang;
            xdata.length = length;
            status = XSETUP_SetFavoriteAudioLanguage(&xdata);
            EPGE_DBG((" XSETUP_SetFavoriteAudioLanguage status:%d",status));
        }
        return status;
    }

XSTATUS XTVCONTROL_SetLiveTunerReserved( _in_ BOOLEAN is_live_tuner_reserved )
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    EPGE_ENTRY_DBG((" XTVCONTROL_SetLiveTunerReserved  "));
    EPGE_DBG((" XTVCONTROL_SetLiveTunerReserved: live tuner reserved = %u ", is_live_tuner_reserved ));

    xstatus = XSETUP_SetTunerReservedForLive((XBOOL)is_live_tuner_reserved);

    EPGE_DBG((" XTVCONTROL_SetLiveTunerReserved: xstatus = %u", xstatus ));
    EPGE_EXIT_DBG((" XTVCONTROL_SetLiveTunerReserved  "));
    return xstatus ;
}

XSTATUS XTVCONTROL_SetNumberOfSR( _in_ FRONTEND_TYPE frontend_type, _in_ UBYTE frontend_sr)
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    USHORT current_total_sr = 0;
    XULONG new_total_sr = 0;
    XFRONTEND_TYPE x_frontend_type = XINVALID_FRONTEND ;

    EPGE_ENTRY_DBG((" XTVCONTROL_SetNumberOfSR  "));
    EPGE_DBG((" XTVCONTROL_SetNumberOfSR: frontend_type - %u, frontend_sr = %u ", frontend_type, frontend_sr ));

    if ( XSTATUS_OK == GetTotalNumberOfSR( frontend_type, frontend_sr, &new_total_sr, &current_total_sr) )
    {
        MapCoreToXFrontEndType(frontend_type,  &x_frontend_type);
        if ( XINVALID_FRONTEND != x_frontend_type  )
        {
            /* 1.While increasing the number of 'Total Max SR', Engine should call
                XSETUP_SetMaxSR() first and then XSETUP_SetMaxSRforFrontEnd().
                2.While decreasing the number of 'Total Max SR', call XSETUP_SetMaxSRforFrontEnd()
                first and then XSETUP_SetMaxSR(). */
            if ( new_total_sr >= current_total_sr )
            {
                xstatus = XSETUP_SetMaxSR( new_total_sr ) ;
                xstatus |= XSETUP_SetMaxSRforFrontEnd( x_frontend_type, frontend_sr );
            }
            else
            {
                xstatus =XSETUP_SetMaxSRforFrontEnd( x_frontend_type, frontend_sr );
                xstatus |= XSETUP_SetMaxSR( new_total_sr );
            }
        }
    }

    EPGE_DBG((" XTVCONTROL_SetNumberOfSR: xstatus = %u", xstatus ));
    EPGE_EXIT_DBG((" XTVCONTROL_SetNumberOfSR  "));
    return xstatus ;
}

XSTATUS XTVCONTROL_SetEntitlement(_in_ UBYTE feature_id, _in_ BOOLEAN is_entitled_bit_set)
{
    XSTATUS status = XSTATUS_ERROR;

    status = XSETUP_SetEntitlement(feature_id, is_entitled_bit_set);

    return status;
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
XSTATUS XTVCONTROL_SetConflictIntervalTime(_in_ ULONG duration)
{
    XSTATUS status = XSTATUS_ERROR;

    status = XSETUP_SetConflictIntervalTime((XDURATION)duration);

    return status;
}

XSTATUS XTVCONTROL_GetConflictIntervalTime(_out_ ULONG *duration)
    {
        XSTATUS status = XSTATUS_PARAM_ERROR;

        if(duration != NULL)
        {
            status = XSETUP_GetConflictIntervalTime((XDURATION *)duration);
            EPGE_DBG((" XTVCONTROL_GetConflictIntervalTime status:%d,duration=%d",status,duration));
        }
        return status;
    }
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
XSTATUS ENGAPIXtvControlXdebugGetOSD( _in_  ULONG curr_key, _in_ USHORT max_lines,
                            _in_ ULONG osd_len, _out_ XCHAR* osd_msg, _out_ USHORT* length)
    {
       XSTATUS status = XSTATUS_ERROR;
       XUSHORT  xdbg_keycode = 0;

       if (osd_msg != NULL && length != NULL && osd_len != 0)
       {
           xdbg_keycode = GetXDEBUGEventCode(curr_key);
           if (xdbg_keycode != XDEBUG_KEY_INVALID)
           {
               status = XDEBUG_GetOSD(xdbg_keycode, max_lines, osd_len, (char*)osd_msg);
               APIStrLen((UBYTE*)osd_msg, length);
           }
       }

       return status;
    }
#endif

/****************************Static Functions *************************************/

static XLONG
    GetDiskDurationTime(_in_ XQUOTA_ID quota_id, _in_ XTV_DISK_USAGE_TYPE usage_type)
    {
        XLONG duration = 0;

        if(usage_type == XTV_DISK_FULL)
        {
            XQUOTA_GetMaxSizeInSeconds(quota_id,&duration);
        }
        else if(usage_type == XTV_DISK_USED)
        {
            XQUOTA_GetUsedSizeInSeconds(quota_id,&duration);
        }
        else if(usage_type == XTV_DISK_FREE)
        {
            XQUOTA_GetFreeSizeInSeconds(quota_id,&duration);
        }
        else if(usage_type == XTV_DISK_BOOKED_ESTIMATED_SIZE && quota_id == XQUOTA_ID_USER)
        {
            /* Get the Estimated Disk Duration of booked programs in seconds  */
            XTVSIM_GetApproxEstimatedDiskDuration(&duration);
        }

        return duration;
    }

static XSTATUS
    GetDiskSize(_in_ XQUOTA_ID quota_id, _in_ XTV_DISK_USAGE_TYPE usage_type, _out_ XULONG *disk_size)
    {
        XSTATUS     status          = XSTATUS_PARAM_ERROR;
        XULONG       disk_free_size1 = 0;
        XULONG       disk_free_size2 = 0;

        if(usage_type == XTV_DISK_FULL)
        {
            status = XQUOTA_GetMaxSizeInKB(quota_id, disk_size);
        }
        else if(usage_type == XTV_DISK_USED)
        {
            status = XQUOTA_GetUsedSizeInKB(quota_id, disk_size);
        }
        else if(usage_type == XTV_DISK_FREE)
        {
            status = XQUOTA_GetFreeSizeInKB(quota_id, disk_size);
        }
        else if(usage_type == XTV_DISK_BOOKED_ESTIMATED_SIZE && quota_id == XQUOTA_ID_USER)
        {
            /* Get the Estimated Free Disk size in Kilo bytes(KB)  */
            status  = XTVSIM_GetApproxFreeDiskSize(E_XFILTER_BOOKED_CURR_RECORDING,XFALSE,XFALSE,&disk_free_size1);
            status |= XTVSIM_GetApproxFreeDiskSize(E_XFILTER_BOOKED_CURR_RECORDING,XFALSE,XTRUE,&disk_free_size2);
            if(status == XSTATUS_OK)
            {
                *disk_size = disk_free_size1 - disk_free_size2;
            }
        }
        else if(usage_type == XTV_DISK_FREE_ADDING_GHOSTEVENTS && quota_id == XQUOTA_ID_USER)
        {
            /* Get the Estimated Free Disk size in Kilo bytes(KB)  */
            status = XTVSIM_GetApproxFreeDiskSize(E_XFILTER_NONE,XTRUE,XFALSE, disk_size);
        }

        return status;
    }

/* Get full, free & used disk data */
/*If we want data for one particluar device then engine needs to get part handle by
passing xtv_logical_handle and partition type and pass it to XTV.
If we want combined disk data of all connected disks then device_handle will be
illegal so we can directly pass only partition type to XTV*/
static void GetDiskInfo( _in_ XQUOTA_ID partion_type,
    _in_ XULONG xtv_physical_handle, _out_ DISKSPACE_INFO *disk_space)
{
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    GetPartHandleFromXTVPhysicalHandle(xtv_physical_handle, &partion_type);
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
    GetDiskSize(partion_type, XTV_DISK_FULL, &(disk_space->full_disk_size));
    GetDiskSize(partion_type, XTV_DISK_USED, &(disk_space->used_disk_size));
    disk_space->free_disk_size = (disk_space->full_disk_size - disk_space->used_disk_size);

    XQUOTA_UTILS_ConvertKBToSeconds(partion_type, disk_space->full_disk_size, &(disk_space->full_disk_duration));
    XQUOTA_UTILS_ConvertKBToSeconds(partion_type, disk_space->used_disk_size, &(disk_space->used_disk_duration));
    disk_space->free_disk_duration= (disk_space->full_disk_duration - disk_space->used_disk_duration);
}

/* Get estimated disk data */
static XSTATUS GetEstimatedDiskInfo(_out_ XLONG *disk_duration, _out_ XULONG *disk_size)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;

    /* Get the Estimated Disk Duration of booked programs in seconds  */
    xstatus = XTVSIM_GetApproxEstimatedDiskDuration(disk_duration);

    if(xstatus == XSTATUS_OK)
    {
        XQUOTA_UTILS_ConvertSecondsToKB(USER_PARTITION, *disk_duration, disk_size);
    }

    return xstatus;
}

/* Function returns total number of STB Simultaneous Recordings */
static XSTATUS GetTotalNumberOfSR( _in_ FRONTEND_TYPE frontend_type, _in_ UBYTE frontend_sr,
                            _out_ XULONG *new_total_sr, _out_ USHORT *current_total_sr)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    FRONTEND_CONFIGURATION config[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {{{0}, 0, 0, 0}};
    USHORT current_frontend_sr = 0;
    USHORT num_frontend = 0;
    USHORT count = 0;

    if  ( EPGE_NV_FRONTEND_CONFIG_TYPE > 0 )
    {
        if (OK == SYSTEM_GetFrontEndsConfiguration( config, &num_frontend ))
        {
            for ( count = 0 ; count < num_frontend  ; count ++ )
            {
                *current_total_sr = (*current_total_sr) + config[count].num_recordings;
                if ( frontend_type ==config[count].tuner_info.frontend_type )
                {
                    current_frontend_sr = config[count].num_recordings ;
                    xstatus = XSTATUS_OK;
                }
            }
            EPGE_DBG(("GetTotalNumberOfSR : frontend_type - %u, frontend_max_sr = %u, "
            "current_maximum_SR  = %u",frontend_type, current_frontend_sr, *current_total_sr));

            if ( XSTATUS_OK == xstatus )
            {
                *new_total_sr = frontend_sr + APPBASE_GetAbsoluteDifference( *current_total_sr, current_frontend_sr );
            }
        }
    }
    else
    {
        xstatus = (XSTATUS)CLIENT_GetMaxSimultaneousRecordingsSupported( (USHORT*)new_total_sr );
    }

    EPGE_DBG(("GetTotalNumberOfSR: xstatus - %u, *new_total_sr = %u current_total_sr = %u", xstatus, *new_total_sr , *current_total_sr));
    return xstatus ;
}

/*CQ1496651*/
/* Function returns total number of STB Simultaneous Recordings */
STATUS XTVCONTROL_GetMaxSR(_out_ USHORT *max_recordings)
{
    STATUS status = NOT_OK;
    FRONTEND_CONFIGURATION config[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {{{0}, 0, 0, 0}};
    USHORT num_frontend = 0;
    USHORT count = 0;

    if(NULL != max_recordings)
    {
        if(EPGE_NV_FRONTEND_CONFIG_TYPE > 0)
        {
            if (OK == SYSTEM_GetFrontEndsConfiguration(config, &num_frontend))
            {
                status = OK;
                *max_recordings = 0;

                for(count = 0; count < num_frontend; count++)
                {
                    *max_recordings = (*max_recordings) + config[count].num_recordings;
                }
            }
        }
        else
        {
            status = CLIENT_GetMaxSimultaneousRecordingsSupported(max_recordings);
        }

        EPGE_DBG(("XTVCONTROL_GetMaxSR: *max_recordings = %u", *max_recordings));
    }

    EPGE_DBG(("XTVCONTROL_GetMaxSR: status - %u", status));

    return status ;
}

/*Since front end type ENUMS are different in CORe & XTV so we need to map accordingly.*/
static void MapCoreToXFrontEndType( _in_ FRONTEND_TYPE frontend_type, _out_ XFRONTEND_TYPE *x_frontend_type )
{

    EPGE_DBG(( "MapCoreToXFrontEndType : IN: frontend_type = %u", frontend_type ));
    switch ( frontend_type )
    {
        case SATELLITE_FRONTEND :
            *x_frontend_type = XSATELLITE_FRONTEND ;
        break ;

        case CABLE_FRONTEND :
            *x_frontend_type = XCABLE_FRONTEND ;
        break ;

        case IP_FRONTEND :
            *x_frontend_type = XIP_FRONTEND ;
        break ;

        case TERRESTRIAL_FRONTEND :
            *x_frontend_type = XTERRESTRIAL_FRONTEND ;
        break ;

        default :
            *x_frontend_type = XINVALID_FRONTEND ;
        EPGE_ERROR_DBG(( "MapCoreToXFrontEndType :  XINVALID_FRONTEND " ));
            break;
    }

    EPGE_DBG(( "MapCoreToXFrontEndType :  OUT: x_frontend_type = %u", *x_frontend_type ));
}

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
static XUSHORT  GetXDEBUGEventCode(_in_ ULONG core_event_code)
    {
        XUSHORT xdebug_key_code = XDEBUG_KEY_INVALID;
        switch (core_event_code)
        {
        case EV_IR_KEY_ZERO:
        case EV_FP_KEY_ZERO:
            xdebug_key_code = XDEBUG_KEY_ZERO;
            break;

        case EV_IR_KEY_ONE:
        case EV_FP_KEY_ONE:
            xdebug_key_code = XDEBUG_KEY_ONE;
            break;

        case EV_IR_KEY_TWO:
        case EV_FP_KEY_TWO:
            xdebug_key_code = XDEBUG_KEY_TWO;
            break;

        case EV_IR_KEY_THREE:
        case EV_FP_KEY_THREE:
            xdebug_key_code = XDEBUG_KEY_THREE;
            break;

        case EV_IR_KEY_FOUR:
        case EV_FP_KEY_FOUR:
            xdebug_key_code = XDEBUG_KEY_FOUR;
            break;

        case EV_IR_KEY_FIVE:
        case EV_FP_KEY_FIVE:
            xdebug_key_code = XDEBUG_KEY_FIVE;
            break;

        case EV_IR_KEY_SIX:
        case EV_FP_KEY_SIX:
            xdebug_key_code = XDEBUG_KEY_SIX;
            break;

        case EV_IR_KEY_SEVEN:
        case EV_FP_KEY_SEVEN:
            xdebug_key_code = XDEBUG_KEY_SEVEN;
            break;

        case EV_IR_KEY_EIGHT:
        case EV_FP_KEY_EIGHT:
            xdebug_key_code = XDEBUG_KEY_EIGHT;
            break;

        case EV_IR_KEY_NINE:
        case EV_FP_KEY_NINE:
            xdebug_key_code = XDEBUG_KEY_NINE;
            break;

        case EV_IR_KEY_UP:
        case EV_FP_KEY_UP:
            xdebug_key_code = XDEBUG_KEY_STEP_UP;
            break;

        case EV_IR_KEY_DOWN:
        case EV_FP_KEY_DOWN:
            xdebug_key_code = XDEBUG_KEY_STEP_DOWN;
            break;

        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:
            xdebug_key_code = XDEBUG_KEY_STEP_RIGHT;
            break;

        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
            xdebug_key_code = XDEBUG_KEY_STEP_LEFT;
            break;

        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
            xdebug_key_code = XDEBUG_KEY_SELECT;
            break;

        case EV_IR_KEY_INFO:
        case EV_FP_KEY_INFO:
            xdebug_key_code = XDEBUG_KEY_INFO;
            break;

        case EV_IR_KEY_PAUSE:
        case EV_FP_KEY_PAUSE:
            xdebug_key_code = XDEBUG_KEY_PAUSE;
            break;

        case EV_IR_KEY_FASTFORWARD:
        case EV_FP_KEY_FASTFORWARD:
            xdebug_key_code = XDEBUG_KEY_FAST_FORWARD;
            break;

        case EV_IR_KEY_REWIND:
        case EV_FP_KEY_REWIND:
            xdebug_key_code = XDEBUG_KEY_REWIND;
            break;

        case EV_IR_KEY_RED:
        case EV_FP_KEY_RED:
            xdebug_key_code = XDEBUG_KEY_RED;
            break;

        case EV_IR_KEY_GREEN:
        case EV_FP_KEY_GREEN:
            xdebug_key_code = XDEBUG_KEY_GREEN;
            break;

        case EV_IR_KEY_YELLOW:
        case EV_FP_KEY_YELLOW:
            xdebug_key_code = XDEBUG_KEY_YELLOW;
            break;

        case EV_IR_KEY_BLUE:
        case EV_FP_KEY_BLUE:
            xdebug_key_code = XDEBUG_KEY_BLUE;
            break;

        case EV_IR_KEY_CHANNEL_UP:
        case EV_FP_KEY_CHANNEL_UP:
            xdebug_key_code = XDEBUG_KEY_CHANNEL_UP;
            break;

        case EV_IR_KEY_CHANNEL_DN:
        case EV_FP_KEY_CHANNEL_DN:
            xdebug_key_code = XDEBUG_KEY_CHANNEL_DOWN;
            break;

        default:
            xdebug_key_code = XDEBUG_KEY_INVALID;
            break;
        }
        return xdebug_key_code;
    }

#endif /*FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT*/

#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
static XSTATUS GetInternalDiskLogicalHandle(_out_ XULONG *xtv_logical_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT no_of_devices = 0;
    XUSHORT dev_index = 0;
    XDEVMAN_LOGICAL_DEVICE_INFO xtv_device_info = {0};
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_handle[XDEVMAN_MAX_DEVICES];

    /*Get all the connected device list*/
    xstatus = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
                                            logical_handle, &no_of_devices);

    if ((xstatus == XSTATUS_OK) && (no_of_devices > 0))
    {
        for(dev_index = 0; dev_index < no_of_devices; dev_index++)
        {
            xstatus = XDEVMAN_GetDeviceInfo(logical_handle[dev_index], &xtv_device_info);

            if((xstatus == XSTATUS_OK) &&  (xtv_device_info.nCapabilitiesFlags != XDEVMAN_LD_CAPABILITY_DATABASE))
            {
                /*If the device is internal return the corresponding xtv logical handle*/
                switch(xtv_device_info.DeviceStates.DiskStates.ActivationState)
                {
                     case XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED:
                     case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
                           if (((xtv_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE) == XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE)
                                ||((xtv_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR))
                           {
                                *xtv_logical_handle = logical_handle[dev_index];
                           }
                           break;

                     case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT:
                        *xtv_logical_handle = logical_handle[dev_index];
                        break;

                    default:
                        xstatus = XSTATUS_ERROR;
                        break;
                }
            }

        }
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }

    EPGE_DBG(("GetInternalDiskLogicalHandle: xtv_logical_handle = %d status = %d", *xtv_logical_handle, xstatus));
    return xstatus;
}

static XSTATUS FormatDisk(void)
{
    XULONG xtv_logical_handle = XDEVMAN_ILLEGAL_HANDLE;
    XULONG nCapabilitiesFlags = (XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE |
                                 XDEVMAN_LD_CAPABILITY_PVR |
                                 XDEVMAN_LD_CAPABILITY_DATABASE);
    XSTATUS status            = XSTATUS_ERROR;

    status = GetInternalDiskLogicalHandle(&xtv_logical_handle);
    if( (status == XSTATUS_OK) && (xtv_logical_handle != XDEVMAN_ILLEGAL_HANDLE) )
    {
        /*IP Client's software images are downloaded and stored in HDD of Gateway. During HDD format of Gateway,
                 reset the NVRAM entry of IPC image info so that images will be downloaded again on EMM receive.*/
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
        EPGE_DBG(("FormatDisk : Disable IP Client Image download"));
        APIDisableIpcDldOnHddFormat();
#endif

        /*This is required to notify/update client box about the HDD format
         initiation on gateway side. After HDD format, STB is rebooted and
         hence this varibale will automatically be reseted to XFASLE.*/
        f_is_hdd_format_initiated = XTRUE;

        status = XUTIL_FormatLogicalDevice(xtv_logical_handle, nCapabilitiesFlags);
    }
    return status;
}
#endif

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
static void GetPartHandleFromXTVPhysicalHandle(_in_ XULONG xtv_physical_handle,
    _in_out_ XQUOTA_ID *partition_type)
{
    XSTATUS                         xstatus             = XSTATUS_ERROR;
    XULONG                          xtv_logical_handle  = ILLEGAL_DEVICE_HANDLE;
    XDEVMAN_PHYSICAL_DEVICE_INFO_EX device_info         = {0};

    if(xtv_physical_handle != ILLEGAL_DISK_HANDLE)
    {
        xstatus = XDEVMAN_GetPhysicalDeviceInfoEx(
            (XDEVMAN_PHYSICAL_DEVICE_HANDLE)xtv_physical_handle, &device_info);
        if((xstatus == XSTATUS_OK) && (device_info.nLogicalDevicesNum > 0))
        {
            xtv_logical_handle = device_info.phLDevices[0];
        }

        XQUOTA_GetPartHandle(xtv_logical_handle, *partition_type, partition_type);
    }
}
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

#if defined (FEATURE_DEBUG_DIAGNOSTICS) && defined (STB_PVR)
STATUS XTVCONTROL_GetFeatureDiagnosticsInfo(_in_ ULONG feature_id,
                            _in_out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDATA xdata = {0};
    xdata.data = diaginfo_buffer;
    xdata.length = buffer_size;
    xstatus = XUTIL_DiagnosticInfo(feature_id, xdata);
    return (xstatus == XSTATUS_OK)? OK: ERROR;
}
#endif

