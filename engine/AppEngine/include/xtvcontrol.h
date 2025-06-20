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
*  File Name           :  XTVControl.h                                        *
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
*  $Revision:   1.3  $$Author:   rajaneethy  $$Date:   Nov 10 2006 19:04:10  $ *
*                                                                             *
******************************************************************************/


#ifndef XCONTROL_H_INCLUDED
#define XCONTROL_H_INCLUDED

/* LPS includes added here instead of adding in each place xtvsim.h is included */
#include "lpsapi_common.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define ILLEGAL_DISK_HANDLE    (0xffff)
typedef enum XTV_DISK_USAGE_TYPE_ {
    XTV_DISK_FULL                   = 0,   /* Full disk size */
    XTV_DISK_USED                   = 1,   /* Used disk size */
    XTV_DISK_FREE                   = 2,   /* Free disk size */
    XTV_DISK_BOOKED_ESTIMATED_SIZE  = 3,   /* Estimated Used disk size by booked events */
    XTV_DISK_FREE_ADDING_GHOSTEVENTS= 4    /* Free disk size by adding the marked to delete events */
} XTV_DISK_USAGE_TYPE;

typedef enum XTV_DISK_PARTITION_TYPE_ {
    USER_PARTITION = 1,
    NETWORK_PARTITION,
    MASTER_PARTITION
} XTV_DISK_PARTITION_TYPE;

typedef enum XTV_XQUOTA_ID_ {
    ID_DEFAULT = 0,
    ID_USER,
    ID_NETWORK
} XTV_XQUOTA_ID;

typedef enum XTV_GUARD_TIME_TYPE_ {
    EXTENSION_NONE = 0,
    START_EXTENSION,
    END_EXTENSION
} XTV_GUARD_TIME_TYPE;

typedef struct
    _DISKSPACE_INFO
    {
    XULONG           full_disk_size;
    XULONG           free_disk_size;
    XULONG           used_disk_size;
    XULONG           estiamted_disk_size;
    XLONG           full_disk_duration;
    XLONG           free_disk_duration;
    XLONG           used_disk_duration;
    XLONG           estiamted_disk_duration;
    }DISKSPACE_INFO;

/*********************External Functions exposed*****************************/

/* ****  Function prototypes **** */

/*************************************************************************
 *  Function Name : ENGAPIXtvControlGetDiskDurationTime
 *  Description   : Get the max disk size of the quota in seconds
 *  Returns       : XSTATUS
 *  Param         : XULONG quota_id
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlGetDiskDurationTime(_in_ XTV_DISK_PARTITION_TYPE quota_id,_in_ XTV_DISK_USAGE_TYPE usage_type,
                                       _out_ XLONG *duration);

/*************************************************************************
 *  Function Name : ENGAPIXtvControlGetDiskSize
 *  Description   : Get the disk size in Kilo bytes
 *  Returns       : XSTATUS
 *  Param         : XULONG quota_id
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlGetDiskSize(_in_ XTV_DISK_PARTITION_TYPE quota_id,_in_ XTV_DISK_USAGE_TYPE usage_type,
                               _out_ XULONG *duration);


/*************************************************************************
 *  Function Name : ENGAPIXtvControlFormatDisk
 *  Description   : Format the disk
 *  Returns       : XSTATUS
 *  Param         : Partion type
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlFormatDisk(_in_ XTV_DISK_PARTITION_TYPE partition_type);

/*************************************************************************
 *  Function Name : ENGAPIXtvControlIsQuotaPresent
 *  Description   : Get if the quota is present or not.
 *  Returns       : XSTATUS
 *  Param         : [OUT] show - Type USHORT *
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlIsQuotaPresent( XTV_XQUOTA_ID xquota_id, _out_ XBOOL* is_quota_present);

/*************************************************************************
 *  Function Name : ENGAPIXtvControlFormatDiskAsync
 *  Description   : Self posting of format event is handled by this function , implemented to introduce
 *                  async functionality support of Engine to VWS
 *  Returns       : XSTATUS
 *  Param         : [OUT] show - Type USHORT *
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlFormatDiskAsync(_in_ XTV_DISK_PARTITION_TYPE partition_type);

/*************************************************************************
 *  Function Name : ENGAPIXtvControlGetDownloadedDiskSize
 *  Description   : Get disk space used by downloaded events
 *  Returns       : XSTATUS
 *  Param         : [OUT]total downloaded disck space*
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlGetDownloadedDiskSize(_out_ XULONG *total_downloaded_disk_space);

/*************************************************************************
 *  Function Name : ENGAPIXtvControlGetDiskSpaceInfo
 *  Description   : Get disk space data based on the xtv_logical_handle
 *                  If the handle is illegal then, this function will
 *                  get the combined disk space of all the connected devices
 *  Returns       : XSTATUS
 *  Param         : [IN] partition_type,
 *                : [IN] xtv_physical_handle
 *                : [OUT]disk space data*
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlGetDiskSpaceInfo(_in_ XTV_DISK_PARTITION_TYPE partition_type,
    _in_ XULONG xtv_physical_handle,
    _out_ DISKSPACE_INFO *disk_space);

/*************************************************************************
 *  Function Name : ENGAPIXtvControlGetActualFreeDiskSize
 *  Description   : Get Free disk size by adding the marked to delete(ghost) events size.
 *  Returns       : XSTATUS
 *  Param         : [OUT] actual free disk size *
 ************************************************************************/
XSTATUS
    ENGAPIXtvControlGetActualFreeDiskSize(_in_ XTV_DISK_PARTITION_TYPE partion_type, _out_ XULONG* disk_size);

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
/*************************************************************************
 *  Function Name : ENGAPIXtvControlXdebugGetOSD
 *  Description       : get the display string from xdebug osd modle.
 *  Returns            : XSTATUS
 *  Param              : [IN] curr_key - current key code pressed by user.
 *                            [IN] max_lines - num of lines can be shown on screen..
 *                            [IN] osd_len - the length of the osd.
 *                            [OUT] osd_msg - display string.
 *                            [OUT] length - length of the display string.
 ************************************************************************/
XSTATUS  ENGAPIXtvControlXdebugGetOSD( _in_ ULONG curr_key, _in_ USHORT max_lines,
                                     _in_ ULONG osd_len, _out_ XCHAR* osd_msg, _out_ USHORT* length);
#endif   /*FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT*/


/* Sets the number of Explicit bookings allowed */
XSTATUS
    XTVCONTROL_SetNumberOfAllowedBookings(_in_ USHORT num_of_bookings);

/****************Functions Internal To AppEngine ******************************/

/*************************************************************************
 *  Function Name : XTVCONTROL_GetLastPlayedBackProgram
 *  Description   : Returns the last played item
 *  Returns       : XSTATUS XSTATUS_OK on successfull completion else other XSTATUS values
 *  Param         : [OUT] program_id - Type XPROGRAM_ID * -  The last played program id
 ************************************************************************/
XSTATUS XTVCONTROL_GetLastPlayedBackProgram(_out_ XPROGRAM_ID *program_id);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetShowRedundantSubtitle
 *  Description   : Retreives whether subtitles of the same language as
 *                  the audio language will be shown
 *  Returns       : XSTATUS
 *  Param         : [OUT] show - Type XBOOL * -  Indicates whether redundant
 *                  subtitiles will be shown or not
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetShowRedundantSubtitle(_out_ XBOOL *show);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetShowRedundantSubtitle
 *  Description   : Sets whether subtitles of the same language as the audio
 *                  language will be shown.
 *  Returns       : XSTATUS
 *  Param         : [OUT] show - Type XBOOL -  Indicates whether redundant
 *                  subtitiles will be shown or not
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetShowRedundantSubtitle(_in_ XBOOL show);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetCAHoleSkipLength
 *  Description   : When a booked event recording is started, recording starts few mins
 *                  before the actual event (start record guard time). If that event is PPV,
 *                  during these few mins previous event may not be authorised. So we need
 *                  to skip through this duration to avoid showing no video for few mins to
 *                  the user. CAHoleSkipLength specifies how many seconds to skip when a CA hole
 *                  is encountered in a recording.This function sets this CAHoleSkipLength
 *                  in the Core.
 *  Returns       : XSTATUS
 *  Param         : [IN] show - Type XULONG
 ************************************************************************/
STATUS
    XTVCONTROL_SetCAHoleSkipLength(_in_ ULONG skip_length);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetRBAllowedServiceTypes
 *  Description   : Get the allowed service types where review buffer can be started.
 *  Returns       : XSTATUS
 *  Param         : [OUT] show - Type ULONG * -  Indicates the mask of the service type
 *                  values on which rb can be started.
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetRBAllowedServiceTypes(_out_ ULONG *allowed_service_type_mask);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetRBAllowedServiceTypes
 *  Description   : Set the allowed service types where review buffer can be started.
 *  Returns       : XSTATUS
 *  Param         : [IN] show - Type ULONG * -  Indicates the mask of the service type
 *                  values on which rb can be started.
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetRBAllowedServiceTypes(_in_ ULONG allowed_service_type_mask);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetEventReminderNotificationTime
 *  Description   : Sets the time before the event start that the PSC must
 *                  post reminder to the application.
 *  Returns       : XSTATUS
 *  Param         : [IN] duration - Type XLONG * -  The time difference between
 *                  the notification and the event
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetEventReminderNotificationTime(_in_ XUSHORT duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetLPSConfigParams
 *  Description   : Sets few Appengine maintained status with LPS like
 *                  card status, context id etc....
 *  Returns       : XSTATUS
 *  Param         : [IN] LPS_CONFIG_PARAMS lps_config_param - Type of configurations
 *                  [IN] void *value - Payload of configuration
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetLPSConfigParams(_in_ LPS_CONFIG_PARAMS lps_config_param, _in_ void *value);


/*************************************************************************
 *  Function Name : XTVCONTROL_GetDiskEventConflictNotifyTime
 *  Description   : Retrieves the lower limit of the disk space
 *                  at which the PSC will send a Disk immediate conflict notification.
 *  Returns       : XSTATUS
 *  Param         : [OUT] duration - Type XDURATION * -  The disk size limit in seconds
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetDiskEventConflictNotifyTime(_out_ XLONG *duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetDiskEventConflictNotifyTime
 *  Description   : Sets the lower limt of the disk space
 *                  at which the PSC will send a Disk immediate conflict notification.
 *  Returns       : XSTATUS
 *  Param         : [IN] duration - Type XLONG -  The disk size limit in seconds
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetDiskEventConflictNotifyTime(_in_ XLONG duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetDeletionMode
 *  Description   : Get the disk event deletion mode.
 *  Returns       : XSTATUS XSTATUS_OK on successfull completion else
 *                  other XSTATUS values
 *  Param         : [OUT] mode - Type XDEL_MODE
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetDeletionMode(_out_ XDEL_MODE *mode);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetDeletionMode
 *  Description   : Sets the disk conflict deletion mode.
 *  Returns       : XSTATUS
 *  Param         : [IN] mode - Type XDEL_MODE
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetDeletionMode(_in_ XDEL_MODE mode);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetReviewBufferDuration
 *  Description   : Get the RB Depth. Used for displaying current RB depth.
 *  Returns       : XSTATUS
 *  Param         : [OUT] depth - Type XLONG * -  The maximum duration of the RB ile
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetReviewBufferDuration(_out_ XLONG *depth);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetReviewBufferDuration
 *  Description   : Sets the RBDepth. Used for displaying current RB epth.
 *  Returns       : XSTATUS
 *  Param         : [OUT] depth - Type XLONG -  The maximum duration of the RBfile
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetReviewBufferDuration(_in_ XLONG depth);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetRBRecordStartTime
 *  Description   : Get the review buffer defer start time.
 *  Returns       : XSTATUS
 *  Param         : [OUT] show - Type USHORT *
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetRBRecordStartTime(_out_ USHORT *start_time);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetLEDMode
 *  Description   : Retreives the LED display mode
 *  Returns       : XSTATUS
 *  Param         : [OUT] mode - Type XLED_MODE * -  The LED display mode.
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetLEDMode(_out_ XLED_MODE *mode);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetLEDMode
 *  Description   : Sets the LED display mode
 *  Returns       : XSTATUS
 *  Param         : [OUT] mode - Type XLED_MODE -  The LED display mode.
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetLEDMode(_in_ XLED_MODE mode);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetDefaultAverageBitrate
 *  Description   : Retreives the default average bitrate;
 *  Returns       : XSTATUS
 *  Param         : [OUT] bitrate - Type XULONG * - The default average bitrate.
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetDefaultAverageBitrate(_out_ XULONG *bitrate);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetDefaultAverageBitrate
 *  Description   : Sets the default average bitrate;
 *  Returns       : XSTATUS
 *  Param         : [OUT] bitrate - Type XULONG - The default average bitrate.
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetDefaultAverageBitrate(_in_ XULONG bitrate);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetClosedCaptionsState
 *  Description   : Returns whether the closed captions are set for the system.
 *  Returns       : XSTATUS
 *  Param         : [OUT] state - Type XBOOL * - The state, either TRUE or FALSE
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetClosedCaptionsState(_out_ XBOOL *state);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetClosedCaptionsState
 *  Description   : Sets the closed captions for the system.
 *  Returns       : XSTATUS
 *  Param         : [OUT] state - Type XBOOL - The state, either TRUE or FALSE
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetClosedCaptionsState(_in_ XBOOL state);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetNumTuners
 *  Description   : Gets the number of tuners currently available for XTV Services usage
 *  Returns       : XSTATUS
 *  Param         : [OUT] num_tuners - Type XULONG * -  The number of available Tuners
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetNumTuners(_out_ XULONG *num_tuners);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetNumTuners
 *  Description   : Sets the number of tuners currently available for XTV Services usage
 *  Returns       : XSTATUS
 *  Param         : [OUT] num_tuners - Type XULONG -  The number of available Tuners
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetNumTuners(_in_ XULONG num_tuners);

/**********************************************************************
 *  Function Name : XTVCONTROL_GetAllowedLatency
 *  Description   : Retrives maximum latency allowed for a recording. Beyond this amount,
 *                  the recording is considered partial
 *  Returns       : XSTATUS
 *  Param         : [OUT] duration - Type XDURATION * - The duration in milli seconds
 ***********************************************************************/
XSTATUS
    XTVCONTROL_GetAllowedLatency(_out_ XLONG *duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetAllowedLatency
 *  Description   : Sets maximum latency allowed for a recording. Beyond this amount,
 *                  the recording is considered partial
 *  Returns       : XSTATUS
 *  Param         : [OUT] duration - Type XLONG - The duration in milli seconds
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetAllowedLatency(_in_ XLONG duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetRecordGuardTime
 *  Description   : Recordings can be set to start a few minutes before the begining
 *                  of the actual event. This method gets this defer time
 *  Returns       : XSTATUS
 *  Param         : [OUT] guard_time - The disk size limit in milli seconds
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetRecordGuardTime(_in_ XTV_GUARD_TIME_TYPE guard_time_type,_out_ XLONG *duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetRecordGuardTime
 *  Description   : Recordings can be set to start a few minutes before the begining
 *                  of the actual event. This method sets this defer time
 *  Returns       : XSTATUS
 *  Param         : [OUT] guard_time - Type XLONG -  The disk size limit in milli seconds
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetRecordGuardTime(_in_ XTV_GUARD_TIME_TYPE guard_time_type,_in_ XULONG duration);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetFavSubtitleLanguage
 *  Description   : Get the preferred subtitle language
 *  Returns       : XSTATUS
 *  Param         : [OUT] data - Type XDATA * -  The XDATA structure contains
 *                  an XUCHAR* and length as XUSHORT
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetFavSubtitleLanguage(_out_ ISO639 *language, _out_ USHORT *length);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetFavSubtitleLanguage
 *  Description   : Sets the preferred subtitle language
 *  Returns       : XSTATUS
 *  Param         : [OUT] data - Type XDATA *
 *                  The XDATA structure contains an XUCHAR* and length as XUSHORT
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetFavSubtitleLanguage(_in_ ISO639 *language, _in_ USHORT length);

/*************************************************************************
 *  Function Name : XTVCONTROL_GetFavAudioLanguage
 *  Description   : Gets the preferred Audio Languages.
 *  Returns       : XSTATUS
 *  Param         : [OUT] data - Type XDATA * -  The XDATA structure contains
 *                  an XUCHAR* and length as XUSHORT
 ************************************************************************/
XSTATUS
    XTVCONTROL_GetFavAudioLanguage(_out_ ISO639 *language, _out_ USHORT *length);

/*************************************************************************
 *  Function Name : XTVCONTROL_SetFavAudioLanguage
 *  Description   : Sets the preferred Audio Languages.
 *  Returns       : XSTATUS
 *  Param         : [OUT] data - Type XDATA *
 *                  The XDATA structure contains an XUCHAR* and length as XUSHORT
 ************************************************************************/
XSTATUS
    XTVCONTROL_SetFavAudioLanguage(_in_ ISO639 *language, _in_ USHORT length);

/*******************************************************************************************
  Function Name : XTVCONTROL_SetLiveTunerReserved
  Description   : Sets number of recordings for the front end type passed XTv.

  Parameters    :  _in_ FRONTEND_TYPE frontend_type,
			    _in_ UBYTE new_frontend_sr
  Returns       : XSTATUS

******************************************************************************************/

XSTATUS XTVCONTROL_SetLiveTunerReserved( _in_ BOOLEAN is_live_tuner_reserved )  ;
/*******************************************************************************************
  Function Name : XTVCONTROL_SetNumberOfSR
  Description   : Sets number of recordings for the front end type passed XTv.

  Parameters    :  _in_ FRONTEND_TYPE frontend_type,
			    _in_ UBYTE new_frontend_sr
  Returns       : XSTATUS

******************************************************************************************/

XSTATUS XTVCONTROL_SetNumberOfSR( _in_ FRONTEND_TYPE frontend_type, _in_ UBYTE frontend_sr)  ;
/*******************************************************************************************
  Function Name : XTVCONTROL_GetMaxSR
  Description   : Get number of recordings suuported by STB.

  Parameters    :_out_ USHORT *max_recordings

  Returns       : STATUS

******************************************************************************************/

STATUS XTVCONTROL_GetMaxSR(_out_ USHORT *max_recordings);

/*******************************************************************************************
  Function Name : XTVCONTROL_SetEntitlement
  Description   : Set whether the personal bit is set or not for the feature_id.

  Parameters    :  _in_ UBYTE feature_id,
			    _in_ BOOLEAN is_entitled_bit_set
  Returns       : XSTATUS_OK or XSTATUS_ERROR

******************************************************************************************/
XSTATUS XTVCONTROL_SetEntitlement(_in_ UBYTE feature_id, _in_ BOOLEAN is_entitled_bit_set);
/*************************************************************************
 *  Function Name : XTVCONTROL_HandleFormatDisk
 *  Description   : Self posted event of format is handled by this function , implemented to introduce
                    async functionality support of Engine to VWS
 *  Returns       : void
 *  Param         : None
 ************************************************************************/

void XTVCONTROL_HandleFormatDisk(_in_ void *payload);


#ifdef ENABLE_ADV_REMIND_SUPPORT
/*******************************************************************************************
  Function Name : XTVCONTROL_SetConflictIntervalTime
  Description   : Sets the conflict interval time.

  Parameters    :  _in_ ULONG duration,

  Returns       : XSTATUS_OK or XSTATUS_ERROR

******************************************************************************************/
XSTATUS XTVCONTROL_SetConflictIntervalTime(_in_ ULONG duration);

/*******************************************************************************************
  Function Name : XTVCONTROL_GetConflictIntervalTime
  Description   : Gets the conflict inetrval time.

  Parameters    : _out_ ULONG *duration

  Returns       : STATUS

******************************************************************************************/
XSTATUS XTVCONTROL_GetConflictIntervalTime(_out_ ULONG *duration);
#endif/* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/*******************************************************************************
 * Function:        XTVCONTROL_GetFeatureDiagnosticsInfo
 *
 * Description: Gets the disk diagnostics info based on feature id.
 *
 * Returns:
 *   STATUS: OK if successfull
 *         : ERROR if failed
 *
 *
 * Parameters:      _in_ ULONG featureId
 *                  _in_out_ UBYTE * diaginfo_buffer
 *                  _in_ USHORT buffer_size
 *******************************************************************************/
STATUS XTVCONTROL_GetFeatureDiagnosticsInfo(_in_ ULONG feature_id, _in_out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size);
#endif

/*******************************************************************************
 * Function Name: ENGAPIXtvControlIsHDDFormatedInitated
 *
 * Description  : To know HDD format initiation state.
 *
 * Returns      : XBOOL
 *                XFALSE if HDD format is not initiated
 *                XTRUE if HDD format is initiated/in-progreess
 *
 * Parameters   : None
 *******************************************************************************/
XBOOL ENGAPIXtvControlIsHDDFormatedInitated(void);

#endif  /* XCONTROL_H_INCLUDED */


