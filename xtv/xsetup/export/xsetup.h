/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Setup functions for XTV.

    1. Translate comments to understandable English
    2. Fill in function headers
    3. Write comments for lines with "????"

  ===========================================================================
  VSS file:    $Workfile: xsetup.h $    $Revision: 33 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:43p $    $Modtime: 7/19/04 12:55p $

\*****************************************************************************/

#ifndef _XSETUP_H_
#define _XSETUP_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef XTVSER_FEATURE_USE_TMPFS
/* For BDL content, minimum duration of recorded content can be 10 seconds */
#define XSETUP_MINIMUM_RECORDING_LIMIT (10) /* 10 seconds */
#define XSETUP_MINIMUM_DISKSIZE_LIMIT  (10) /* 10 seconds */
#else
#define XSETUP_MINIMUM_RECORDING_LIMIT (7*SEC_PER_MIN)
#define XSETUP_MINIMUM_DISKSIZE_LIMIT  (7*SEC_PER_MIN)
#endif /* XTVSER_FEATURE_USE_TMPFS */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/* Maximum size of RB. As RB on prime time will be part of both partition */
#define XSETUP_MINIMUM_CSER_RECORDING_LIMIT (90*SEC_PER_MIN)
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#define DEFAULT_SR_VALUE			(-1)
#define INVALID_SR_PROPERTY			(0)


typedef enum _xsetup_prop {
	E_XSETUP_PROP_ID,
	E_XSETUP_PROP_NULLMAP,
	E_XSETUP_PROP_LED_MODE,
	E_XSETUP_PROP_DEL_MODE,
	E_XSETUP_PROP_TIME_ZONE,
	E_XSETUP_PROP_TIME_BEFORE_RECORD,
	E_XSETUP_PROP_REVIEW_BUFFER_LIMIT,
	E_XSETUP_PROP_TIME_BEFORE_TUNE,
	E_XSETUP_PROP_START_RECORD_GUARD_TIME,
	E_XSETUP_PROP_END_RECORD_GUARD_TIME,
	E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD,
	E_XSETUP_PROP_DISK_SIZE_LIMIT,
	E_XSETUP_PROP_ALLOWED_LATENCY,
	E_XSETUP_PROP_MAX_BITRATE,
	E_XSETUP_PROP_AVG_BITRATE,
	E_XSETUP_PROP_NUM_TUNERS,
	E_XSETUP_PROP_VERSION_ID,
	E_XSETUP_PROP_LAST_PLAYED_PROG,
	E_XSETUP_PROP_AUDIO_LANG_NAME,
	E_XSETUP_PROP_AUDIO_LANG_LEN,
	E_XSETUP_PROP_SUBTITLE_LANG_NAME,
	E_XSETUP_PROP_SUBTITLE_LANG_LEN,
	E_XSETUP_PROP_GRACE_PERIOD,
	E_XSETUP_PROP_FLAGS,
    E_XSETUP_PROP_CLEANUP_ATTEMPTS,
	E_XSETUP_PROP_EPG_CRASH_COUNTER,
	E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME,
	E_XSETUP_PROP_MAX_SR,
	E_XSETUP_PROP_CABLE_FRONTEND_MAX_SR,
	E_XSETUP_PROP_SATELLITE_FRONTEND_MAX_SR,
	E_XSETUP_PROP_IP_FRONTEND_MAX_SR,
	E_XSETUP_PROP_HTTP_FRONTEND_MAX_SR,
	E_XSETUP_PROP_TERRESTRIAL_FRONTEND_MAX_SR,
	E_XSETUP_PROP_ISDBT_FRONTEND_MAX_SR, 
	E_XSETUP_PROP_XMEMORY_FRONTEND_MAX_SR,
	E_XSETUP_PROP_PDL_DURATION_CONVERSION,
	E_XSETUP_PROP_XFER_THRESHOLD,
	E_XSETUP_PROP_FEATURE_SET_BITS,
	E_XSETUP_PROP_LAST			/* Dummy - indicates last prop. */
} E_XSETUP_PROP;

/*the below define should be updated with the XSETUP property when ever there is
	new XFRONTEND_TYPE is added*/
#define XSETUP_PROP_FOR_FE_TYPE {E_XSETUP_PROP_CABLE_FRONTEND_MAX_SR,\
								E_XSETUP_PROP_SATELLITE_FRONTEND_MAX_SR,\
								E_XSETUP_PROP_IP_FRONTEND_MAX_SR,\
								E_XSETUP_PROP_HTTP_FRONTEND_MAX_SR,\
								E_XSETUP_PROP_TERRESTRIAL_FRONTEND_MAX_SR,\
								E_XSETUP_PROP_ISDBT_FRONTEND_MAX_SR,\
								E_XSETUP_PROP_XMEMORY_FRONTEND_MAX_SR}

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Used by XTV Services to initialize the XSetup module.
  *
  *  The function initializes database and caches data from the disk
  *  If the database does not exist, the the function creates it and sets 
  *  default values for all of the properties
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise  
  *
  *  @see XSETUP_Term
  */
PKGFUNC XSTATUS  XSETUP_Init (void);

/*===========================================================================*/
/**  @brief Used by XTV Services to terminate the XSetup module.
  *
  *  The function closes database.
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise  
  *
  *  @see XSETUP_Init
  */
PKGFUNC XSTATUS XSETUP_Term (void);

/*===========================================================================*/
/**  @brief Returns disk size limit property
  *
  *  @param[out] pSize Disk size limit value in kilobytes {SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimitInKB (
		_out_ XULONG *pSize);

/*===========================================================================*/
/**  @brief Returns the minimum disk space to allow recording
  *
  *  @param[out] pDuration The minimum disk space to allow recording 
  *   in seconds{SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetMinimumRecordingSizeLimit (
			_out_ XDURATION *pDuration);

/*===========================================================================*/
/**  @brief Returns the minimum disk space to allow recording
  *
  *  @param[out] pSize The minimum disk space to allow recording 
  *   in kilobytes{SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSize (
		_out_ XULONG *pSize);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/*===========================================================================*/
/**  @brief Returns the minimum disk space to allow recording
  *
  *  @param[out] pSize The minimum disk space to allow recording
  *   in kilobytes{SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise
  */
PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSizesCSERPartition (_out_ XULONG *pSize);
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/


/*===========================================================================*/
/**  @brief Stores time zone to XSetup database
  *
  *  @param[in] TimeZone Time zone offset relatively to UTC time in milliseconds
  *
  *  @see XSETUP_GetTimeZoneParam
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PKGFUNC XSTATUS XSETUP_SetTimeZoneParam (
			_in_ XDURATION TimeZone);

/*===========================================================================*/
/**  @brief Returns the stored time zone value
  *
  *  @param[out] pTimeZone The time zone offset relatively to UTC time 
  *   in milliseconds {SIZECONST(1)}
  *
  *  @see XSETUP_SetTimeZoneParam
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PKGFUNC XSTATUS XSETUP_GetTimeZoneParam (
			_out_ XDURATION *pTimeZone);

/*===========================================================================*/
/**  @brief Sets the given LED mode to middleware
  *
  *  @param[in] mode LED mode to be set in middleware
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PKGFUNC XSTATUS XSETUP_SetMWLedMode (
			_in_ XLED_MODE mode);

/*===========================================================================*/
/**  @brief Sets number of clean up process attempts
  *
  *  @param[in] attempts The number of attempts for the CleanUpProcess
  *
  *  @see XSETUP_GetCleanUpProcessAttempts
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetCleanUpProcessAttempts (
            _in_ XULONG attempts);

/*===========================================================================*/
/**  @brief Returns the stored clean up process attempts number
  *
  *  @param[out] pAttempts The number of attempts for the CleanUpProcess {SIZECONST(1)}
  *
  *  @see XSETUP_SetCleanUpProcessAttempts
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetCleanUpProcessAttempts (
            _out_ XULONG *pAttempts);

/*===========================================================================*/
/**  @brief Returns how much time before event start time its processing should begin
  *
  *  @param[out] pDuration Time before event start in milliseconds {SIZECONST(1)}
  *
  *  @see XSETUP_SetTimeBeforeRecord
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetTimeBeforeRecord (
			 _out_ XDURATION *pDuration);

/*===========================================================================*/
/**  @brief Returns time required for conflict resolution before event starts
  *
  *  @param[out] pDuration Time required for conflict resolution in milliseconds {SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetConflictResolutionTime (
			 _out_ XDURATION *pDuration);

/*===========================================================================*/
/**  @brief Sets how much time before event start recording should we check disk conflict
  *
  *  @param[in] duration Time before event start in milliseconds
  *
  *  @see XSETUP_GetDiskWarningTimeBeforeRecord
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetDiskWarningTimeBeforeRecord (
			_in_ XDURATION duration);

/*===========================================================================*/
/**  @brief Gets how much time before event start recording should we check disk conflict
  *
  *  @param[out] pDuration Time before event start in milliseconds {SIZECONST(1)}
  *
  *  @see XSETUP_SetDiskWarningTimeBeforeRecord
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetDiskWarningTimeBeforeRecord (
			_out_ XDURATION *pDuration);

/*===========================================================================*/
/**  @brief Sets default maximum bitrate
  *
  *  @param[in] bitrate Bitrate value in bits per second
  *
  *  @see XSETUP_GetDefaultMaxBitrate
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetDefaultMaxBitrate (
			_in_ XULONG bitrate );

/*===========================================================================*/
/**  @brief Gets default maximum bitrate
  *
  *  @param[out] pBitrate Bitrate in bits per second {SIZECONST(1)}
  *
  *  @see XSETUP_SetDefaultMaxBitrate
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetDefaultMaxBitrate (
			_out_ XULONG *pBitrate);

/*===========================================================================*/
/**  @brief Sets the last played program
  *
  *  @param[in] progId Identifier of program, which was played last
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetLastPlayedProg (_in_ XPROGRAM_ID progId);

/*===========================================================================*/
/**  @brief Gets automatic start guard time value
  *
  *  @param[out] pStart_auto_guard_time Will return XTRUE if automatic start record 
  *   guard time is on, XFALSE otherwise {SIZECONST(1)}
  *
  *  @see XSETUP_GetEndAutoRecordGuardTime
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetStartAutoRecordGuardTime (
		_out_ XBOOL *pStart_auto_guard_time );

/*===========================================================================*/
/**  @brief Gets automatic end guard time value
  *
  *  @param[out] pEnd_auto_guard_time Will return XTRUE if automatic end record 
  *   guard time is on, XFALSE otherwise {SIZECONST(1)}
  *
  *  @see XSETUP_GetStartAutoRecordGuardTime
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetEndAutoRecordGuardTime (
		_out_ XBOOL *pEnd_auto_guard_time );

/*===========================================================================*/
/**  @brief Sets Last Succesful Cleanup Time
  *
  *  @param[in] duration Time before event start in milliseconds
  *
  *  @see XSETUP_GetLastSuccesfulCleanupTime
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetLastSuccesfulCleanupTime(
			_in_ XDURATION duration );

/*===========================================================================*/
/**  @brief Returns Last Succesful Cleanup Time
  *
  *  @param[out] pDuration Time before event start in milliseconds {SIZECONST(1)}
  *
  *  @see XSETUP_SetLastSuccesfulCleanupTime
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetLastSuccesfulCleanupTime (
			 _out_ XDURATION *pDuration);

/*===========================================================================*/
/**  @brief Stores XTV version value in XSetup database
  *
  *  @param[in] VersionID Version identifier 
  *
  *  @see XSETUP_GetXTVVersionID
  *  @see XSETUP_IsXTVVersionChanged
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetXTVVersionID(
		_in_ XUCHAR VersionID);

/*===========================================================================*/
/**  @brief Returns XTV version value from XSetup database
  *
  *  @param[out] pVersionID Version identifier {SIZECONST(1)}
  *
  *  @see XSETUP_SetXTVVersionID
  *  @see XSETUP_IsXTVVersionChanged
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetXTVVersionID(_out_ XUCHAR *pVersionID);

/*===========================================================================*/

/**  @brief Checks if XTV version value changed or not
  *
  *  @param[out] pCurrentVersion Current version identifier {SIZECONST(1)}
  *  @param[out] pPrevVersion Previous version identifier {SIZECONST(1)}
  *  @param[out] pIs_changed XTRUE if version changed, XFALSE otherwise {SIZECONST(1)}
  *
  *  @see XSETUP_SetXTVVersionID
  *  @see XSETUP_GetXTVVersionID
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_IsXTVVersionChanged(_out_ XUCHAR *pCurrentVersion,
										   _out_ XUCHAR *pPrevVersion,
										   _out_ XBOOL *pIs_changed );


/*===========================================================================*/
/**  @brief Resets the epg crash counter
  *
  *  @see XSETUP_GetEPG_CRASH_COUNTER
  *  @see XSETUP_IncrementEPG_CRASH_COUNTER
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_ResetEPG_CRASH_COUNTER(void);


/*===========================================================================*/
/**  @brief Gets the epg crash counter
  *
  *  @param[out] pCounter The number of epg crashes
  *
  *  @see XSETUP_ResetEPG_CRASH_COUNTER
  *  @see XSETUP_IncrementEPG_CRASH_COUNTER
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_GetEPG_CRASH_COUNTER(_out_ XULONG *pCounter);


/*===========================================================================*/
/**  @brief Increments the epg crash counter
  *
  *  @see XSETUP_ResetEPG_CRASH_COUNTER
  *  @see XSETUP_GetEPG_CRASH_COUNTER
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_IncrementEPG_CRASH_COUNTER(void);

/*===========================================================================*/
/**  @brief Start specific mode in Xsetup
  *
  *  @param[in] mode - The required mode to start
  *  @param[in] action - The required action
  *  @param[in] cb - A callback function to call at completetion, in case this EnterMode function is asynchronous.
  *  @param[in] tag - Should be sent as a parameter to the above cb. For the caller-use.
  *
  *  @see CATALOG_StopDeviceActivity
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode,  _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);

/*===========================================================================*/
/**  @brief Stop activity on a specific device
  *
  *  @param[in] hDevice - The stopped device
  *  @param[in] reason - The reason for stopping the device
  *  @param[in] cb_func - A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous..
  *  @param[in] compTag - Should be sent as a parameter to the above cb. For the caller-use.
  *
  *  @see XSETUP_EnterMode
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag);
#ifdef XTVSER_FEATURE_DECODER_CONFIG
/*===========================================================================*/

/**  @brief Reads the max decoders from the config file
  *
  *  @param[out] p_max_num_of_decoders - Max no of decoders defined in CFG
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
*/

PUBFUNC XSTATUS XSETUP_GetMaxNumOfDecoders(_out_ XULONG *p_max_num_of_decoders);

/*===========================================================================*/

/**  @brief Reads the no of reserved decoders for local live and playback from the config file
  *
  *  @param[out] p_num_of_reserved_decoders - reserved no of decoders defined in CFG
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
*/
PUBFUNC XSTATUS XSETUP_GetNumOfDecodersReservedForLocalLive(_out_ XULONG *p_num_of_reserved_decoders);


/*===========================================================================*/

/**  @brief Reads the no of decoders for teanscoding activities(includes sidle load and stream) from the config file
  *
  *  @param[out] p_num_of_decoders - no of decoders defined in CFG
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
*/

PUBFUNC XSTATUS XSETUP_GetNumOfDecodersForTranscodingActivity(_out_ XULONG *p_num_of_decoders);

#endif/* XTVSER_FEATURE_DECODER_CONFIG */

#endif /* _XSETUP_H_ */

