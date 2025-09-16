/******************************************************************************
 * LabRat Input File
 ******************************************************************************/
#ifndef _INCLUDE__xtvser_used_by_rcm_8h
#define _INCLUDE__xtvser_used_by_rcm_8h
/*
 * INCLUDES
 */
/* Include files for knowing enums used in catalog entry struct */

#include "XtvTypes.h"
#include "tv_core.h"

#include "xtv1_037.h"
#include "xinfo.h"
#include "ctlg.h"

#include "xtvser_common.h"
#include "rcm.h"

/*
 * DEFINES
 */
#ifdef LABRAT_COMPILATION
	#define E_XRCM_STRATEGY_VAL_CHECK_AHEAD_DONT_IGNORE_CONFLICT_WHEN_RECORDING_ON_SAME_SERVICE  (5)
#endif
 /*
 * STRUCTURES + UNIONS + TYPEDEFS
 */
/* LabRat do not support unions within unions, no matter their hierarchy and live params
 hold locators which are unions...  
 Changing the real rcm.h might cause incompatibilities with existing / compiled PSC
 libs, so this specific function is hijacked for LabRat's sake. */
/*! @brief  Parameters used to create jobs. Comes in conjunction with a #RCM_JOB_TYPE,
according to which the relevant field can be accessed. */
typedef struct _MY_JOB_SPECIFIC_PARAMS
{
	RECORDING_PARAMS		recording; /*!< @brief Corresponds to E_RCM_JOB_TYPE_RECORDING */
	REVIEW_BUFFER_PARAMS	rb; /*!< @brief Corresponds to E_RCM_JOB_TYPE_REVIEW_BUFFER */
	LIVE_PARAMS				live; /*!< @brief Corresponds to E_RCM_JOB_TYPE_LIVE */
	CDL_PARAMS				cdl;
	DATA_ACQUISITION_PARAMS da;  /*!< @brief Corresponds to the E_RCM_JOB_TYPE_DATA_ACQUISITION */ 

} MY_JOB_SPECIFIC_PARAMS;
/*! @brief  Information used for creating a job */
typedef struct _MY_JOB_PARAMS
{
	RCM_JOB_TYPE			type; /*!< @brief Job type */
	MY_JOB_SPECIFIC_PARAMS		specific; /*!< @brief Specific information according to job's type */
} MY_JOB_PARAMS;

/*! @brief  Information used for updating a job */
typedef struct _MY_RCM_JOB_UPDATE_SPECIFIC_INFO {
  E_XCATALOG_PROP xcatalog_prop;
  RCM_INTERNAL_UPDATE internal_update;
  RCM_ASSIGN_PURPOSE assign_purpose;
  XQUOTA_PART_HANDLE	quota_part_handle;
}MY_RCM_JOB_UPDATE_SPECIFIC_INFO;

/*! @brief  Description of a change reported for a job. There is correspondence between 
the update type and specific_info, which is defined in the specific part */
typedef struct _MY_RCM_JOB_UPDATE_INFO
{
	RCM_JOB_UPDATE_TYPE				type; /*!< @brief Job update type */

	/*! @brief  Specific information regarding the job update */
	MY_RCM_JOB_UPDATE_SPECIFIC_INFO	specific_info; 
} MY_RCM_JOB_UPDATE_INFO;

typedef enum _MY_RCM_XCATALOG_STUB_PROPS {

	E_MY_RCM_XCATALOG_STUB_PROPS_UNDEF = E_XCATALOG_PROP_INTERNAL_LAST,
		E_XCATALOG_PROP_STRATEGY_CIMP,
		E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB,
		E_XCATALOG_PROP_IS_QUOTA_RESERVED,
        E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
	
	E_MY_RCM_XCATALOG_STUB_PROPS_LAST

} MY_RCM_XCATALOG_STUB_PROPS;

/*
 * FUNCTIONS
 */
/************************************************************************/
/* RCM functionality that's too much for LabRat to handle				*/
/************************************************************************/
/**
@brief Create and register a job in the RCM.

@param[in] p_params  Data used for creating the job. Data is specific to job type.
@param[in] client_handle  Handle to a previously created client, to be called
and notified with regard to the job
@param[out] p_handle  Handle to the created job. handles are not reusable.
@return
- XSTATUS_OK             Upon successful completion.
- Other XSTATUS value if an error occurred, e.g. job cannot be created
because of lack of memory
*/
PUBFUNC XSTATUS MY_RCM_CreateJob(
							  _in_		MY_JOB_PARAMS			*p_params,
							  _in_		RCM_CLIENT_HANDLE	client_handle,
							  _out_		XRCM_JOB_HANDLE		*p_handle);

/**
@brief Update a job in the RCM.

@param[in] handle  Handle to batch update session.
@param[in] job  Handle to a job to be updated.
@param[in] p_info  Update information.
@return
- XSTATUS_OK             Upon successful completion.
- Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS MY_RCM_UpdateJob(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle,
					_in_		XRCM_JOB_HANDLE				job,
					_in_		MY_RCM_JOB_UPDATE_INFO		*p_info);
/************************************************************************/
/* Additional functions not in XTVSER (e.g. for simulating catalog      */
/************************************************************************/

/** @brief _CTLG_ENTRY */
typedef struct _CTLG_ENTRY
{
	int prog_id; /*!< @brief E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE	prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	int start_time; /*!< @brief E_XCATALOG_PROP_START_TIME*/
	int duration; /*!< @brief E_XCATALOG_PROP_DURATION*/
	int duration_extended; /*!< @brief E_XCATALOG_PROP_DURATION_EXTENDED*/
	XEVENT_STATUS event_status; /*!< @brief E_XCATALOG_PROP_EVENT_STATUS*/
	int record_state; /*!< @brief E_XCATALOG_PROP_RECORD_STATE*/
	int fg_dest_id; /*!< @brief E_XCATALOG_PROP_FG_DEST_ID*/
	int record_status; /*!< @brief E_XCATALOG_PROP_INTERNAL_RECORD_STATUS*/
	int planner_flags; /*!< @brief E_XCATALOG_PROP_PLANNER_FLAGS*/
	XBOOL temp; /*!< @brief E_XCATALOG_PROP_TEMP*/
	XBOOL playing; /*!< @brief E_XCATALOG_PROP_PLAYING*/
	XBOOL strategy_foreground; /*!< @brief E_XCATALOG_PROP_STRATEGY_FOREGROUND*/
	XBOOL strategy_remind; /*!< @brief E_XCATALOG_PROP_STRATEGY_REMIND*/
	XBOOL keep; /*!< @brief E_XCATALOG_PROP_KEEP*/
	XBOOL temp_background; /*!< @brief E_XCATALOG_PROP_IS_TEMP_BACKGROUND*/
	XBOOL strategy_recored; /*!< @brief E_XCATALOG_PROP_STRATEGY_RECORD*/
	XBOOL is_in_pvod_expiry; /*!< @brief E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW*/
	XBOOL disappeared; /*!< @brief E_XCATALOG_PROP_DISAPPEARED*/
	XBOOL is_deleted; /*!< @brief E_XCATALOG_PROP_IS_DELETED*/
	XBOOL copy; /*!< @brief E_XCATALOG_PROP_COPY*/
	XBOOL viewed; /*!< @brief E_XCATALOG_PROP_VIEWED*/
	XBOOL ippv; /*!< @brief E_XCATALOG_PROP_IPPV*/
	XBOOL oppv; /*!< @brief E_XCATALOG_PROP_OPPV*/
	XBOOL ca_viewed; /*!< @brief E_XCATALOG_PROP_CA_VIEWED*/
	XBOOL manual_record; /*!< @brief E_XCATALOG_PROP_MANUAL_RECORD*/
	XBOOL review_buffer; /*!< @brief E_XCATALOG_PROP_REVIEW_BUFFER*/
	XBOOL save_from_rb; /*!< @brief E_XCATALOG_PROP_SAVE_FROM_RB*/
	XBOOL strategy_series; /*!< @brief E_XCATALOG_PROP_STRATEGY_SERIES*/
	int rb_last_save_point; /*!< @brief E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT*/
	int record_time; /*!< @brief E_XCATALOG_PROP_RECORD_TIME*/
	int duration_real; /*!< @brief E_XCATALOG_PROP_DURATION_REAL*/
	int program_size_kb; /*!< @brief E_XCATALOG_PROP_PROGRAM_SIZE_KB*/
	int disk_quota_id; /*!< @brief E_XCATALOG_PROP_DISK_QUOTA_ID*/
	int logical_channel; /*!< @brief E_XCATALOG_PROP_LOGICAL_CHANNEL*/
	int booking_client_id; /*!< @brief E_XCATALOG_PROP_BOOKING_CLIENT_ID*/
	int booking_type; /*!< @brief E_XCATALOG_PROP_BOOKING_TYPE*/
	int xpush_priority; /*!< @brief E_XCATALOG_PROP_XPUSH_PRIORITY*/
	int remind_status; /*!< @brief E_XCATALOG_PROP_INTERNAL_REMIND_STATUS*/
	XLOCATOR *p_fg_dest_xlocator; /*!< @brief E_XCATALOG_PROP_FG_DEST_XLOCATOR {SIZECONST(1)}*/
	XLOCATOR_EVENT *p_locator_event; /*!< @brief E_XCATALOG_PROP_LOCATOR_EVENT {SIZECONST(1)}*/
	int remaining_prog_size; /*!< @brief E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB*/
	XBOOL conflict_info_available; /*!< @brief E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE*/
	XBOOL schedule_info_available; /*!< @brief E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE*/
	XBOOL conflict_marked_deleted; /*!< @brief E_XCATALOG_PROP_CONFLICT_MARKED_DELETED*/
} CTLG_ENTRY;


/** @brief _CTLG_PARTIAL_ENTRY */
typedef struct _CTLG_PARTIAL_ENTRY
{
	XPROGRAM_ID	prog_id;
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG start_time; /*!< @brief E_XCATALOG_PROP_START_TIME*/
	XULONG duration; /*!< @brief E_XCATALOG_PROP_DURATION*/
	XUCHAR record_state; /*!< @brief E_XCATALOG_PROP_RECORD_STATE*/
	XBOOL  temp; /*!< @brief E_XCATALOG_PROP_TEMP*/	
	XUCHAR transcode_state; /*!< @brief E_XCATALOG_PROP_TRANSCODE_STATUS*/
} CTLG_PARTIAL_ENTRY;

/** @brief _CTLG_RECORDING_ENTRY */
typedef struct _CTLG_RECORDING_ENTRY
{
	XPROGRAM_ID	prog_id;
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG start_time; /*!< @brief E_XCATALOG_PROP_START_TIME*/
	XULONG duration; /*!< @brief E_XCATALOG_PROP_DURATION*/
	XUCHAR record_state; /*!< @brief E_XCATALOG_PROP_RECORD_STATE*/
	XBOOL  temp; /*!< @brief E_XCATALOG_PROP_TEMP*/	
	int	    channel_id;
} CTLG_RECORDING_ENTRY;

/** @brief _CDL_PARTIAL_ENTRY */
typedef struct _CDL_PARTIAL_ENTRY
{
	XPROGRAM_ID prog_id; /*!< @brief E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG		size;

} CDL_PARTIAL_ENTRY;


typedef struct _CTLG_RECORDED_ENTRY
{
	XPROGRAM_ID	prog_id; /*!< @brief E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG	program_size; /*!< @brief E_XCATALOG_PROP_PROGRAM_SIZE*/
} CTLG_RECORDED_ENTRY;

/**
  @brief Insert an entry into the catalog 
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetEntry(_in_ CTLG_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPvodEntry(CTLG_PARTIAL_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPartialEntry(CTLG_PARTIAL_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetRecordingEntry(CTLG_RECORDING_ENTRY *pEntry);
/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetCDLEntry(CDL_PARTIAL_ENTRY *pEntry);


/**
  @brief Remove an entry from the catalog 
  @param[in] job_handle
  @param[in] instruction_type
  @return XSTATUS 
*/
PUBFUNC	XSTATUS	MY_CancelJob(XRCM_JOB_HANDLE	job_handle,
							 RCM_CLIENT_INSTRUCTION_TYPE	instruction_type);

/**
  @brief Stops an active recording - frees its resources. User can decide whether 
		 to release fixed disk or not. The job is NOT destroyed.
		 The call updates the job's E_XCATALOG_PROP_INTERNAL_RECORD_STATUS and releases
		 it resources.
		 Caller should indicate whether this job was canceled by the user or not,
		 which affects the internal record status it is transferred to.
  @param[in] job_handle Recording job to stop
  @param[in] retain_fixed_disk if XTRUE then fixed disk is not released, otherwise it is released.
  @param[in] is_user_cancellation XTRUE if this is a user cancellation, XFALSE otherwise.
  @return XSTATUS 
*/
PUBFUNC	XSTATUS	MY_StopRecording(XRCM_JOB_HANDLE	job_handle,
								 XBOOL				retain_fixed_disk,
								 XBOOL				is_user_cancellation);

/**
  @brief Remove an entry from the catalog 
  @param[in] prog_id
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_RemoveEntry(_in_ int prog_id);

/**
  @brief Set number property in teh catalog 
  @param[in] prog_handle
  @param[in] prop_num
  @param[in] val
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPropNumber (
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XULONG          val);


/**
  @brief Set number property in the catalog 
  @param[in] prog_handle
  @param[in] prop_num
  @param[in] val
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPropNumber_UpdateJob (
			_in_  XPROGHANDLE	prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XULONG          val);

/**
  @brief Set number property in the catalog 
  @param[in] prog_handle
  @param[in] prop_num
  @param[in] val
  @param[in] batch_handle
  @return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch (
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XULONG          val,
			_in_  RCM_BATCH_UPDATE_HANDLE	batch_handle);

/**
  @brief Set number property in the catalog 
  @param[in] id
  @param[out] pProg_handle

  @return XSTATUS 
*/

PUBFUNC XSTATUS MY_XCATALOG_FindById (
                                   _out_ XPROGHANDLE *pProg_handle,
                                   _in_  XPROGRAM_ID    id);

/**
@brief XTV Initializations (e.g. XDEBUG)
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XTV_Init(void);

/**
@brief terminates the timers (e.g. XDEBUG)
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_Stubs_Term(void);
/**
@brief terminate RMFMessageQueue process (e.g. XDEBUG)
@return XSTATUS 
*/
//PUBFUNC XSTATUS MY_CanelRMFMessageQueueThread(void);

/**
  @brief Set Make the system to delay of 'seconds' 
  @param[in] seconds
  @return XSTATUS 
*/
//PUBFUNC XSTATUS MY_Sleep(unsigned long seconds);
	
/**
@brief Set system clock in minutes
@param[in] current_time_in_min Time to set
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_TIME_SetClock(XULONG current_time_in_sec);

/**
@brief Add 1 minute to system clock
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_TIME_AddMinute(void);

/**
@brief Add 1 hour to system clock
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_TIME_AddHour(void);


/**
@brief quota size
@param[in] id quota id
@param[in] isAllowed value to set
@return XSTATUS 

  Note: Default value is true
*/
PUBFUNC XSTATUS MY_XQUOTA_SetIsRecordingAllowed(XQUOTA_ID id, XBOOL isAllowed);
/**
@brief quota size
@param[in] id quota id
@param[in] size size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetMaxSizeInKB(_in_ XQUOTA_ID id,
										 _in_ XULONG size);
/**
@brief quota size
@param[in] id quota id
@param[in] size size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetFreeSizeInKB(_in_ XQUOTA_ID id,
										  _in_ XULONG size);
/**
@brief quota size
@param[in] id quota id
@param[in] size size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetUsedSizeInKB(_in_ XQUOTA_ID id,
										  _in_ XULONG size);
/**
@brief quota size
@param[in] id quota id
@param[in] duration size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetMaxSizeInSeconds(_in_ XQUOTA_ID id,
											  _in_ XDURATION duration);
/**
@brief quota size
@param[in] id quota id
@param[in] duration size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetFreeSizeInSeconds(_in_ XQUOTA_ID id,
											   _in_ XDURATION duration);
/**
@brief quota size
@param[in] id quota id
@param[in] duration size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetUsedSizeInSeconds(_in_ XQUOTA_ID id,
											   _in_ XDURATION duration);
/**
@brief quota size
@param[in] quota_id quota id
@param[in] is_present If true sets a quota id as valid, otherwise sets the quota id as invalid.
@return XSTATUS 

Note: All quota ids are valid by default */
PUBFUNC XSTATUS MY_XQUOTA_SetPresent (_in_ XQUOTA_ID quota_id,
									  _in_ XBOOL is_present);
/**
@brief quota size
@param[in] id quota id
@param[in] limit size to set
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XQUOTA_SetWarningLimit(XQUOTA_ID id, 
										  XULONG limit);

/**
@brief Set disk threshold
@param[in] size new threshold
@return XSTATUS 
Note that default value is 0
*/
PUBFUNC XSTATUS MY_XSETUP_SetMinimumRecordingDiskSize (_in_ XULONG size);
/**
@brief Set disk deletion mode
@param[in] mode new deletion mode
@return XSTATUS 
Note that default value is E_XDEL_MODE_AUTO
*/
PUBFUNC XSTATUS MY_XSETUP_SetDeletionMode (_out_ XDEL_MODE mode);

/**
@brief Stub for Set transport stream bool
@param[in] isSame is same transport stream
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_SetIsSameTransportStream(XBOOL isSame);

/**
@brief Stub for adding EPG as an XCLIENT 
@param[in] client_name name of client {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
@param[in] dest client destination 
@param[out] pClient_id id for this client
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCLIENT_Add(_in_ XUCHAR *client_name,
							   _in_ int dest,
							   _out_ XCLIENT_ID *pClient_id);


/**
@brief If param is true then notifications from RCM to EPG are suppressed from now on.
If param is false, no notifications are suppressed. 

Default behavior is that all messages are NOT suppressed 

@param[in] suppress_notifications
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCLIENT_SuppressNotifications(_in_ XBOOL suppress_notifications);

/**
@brief Stub for sending notifications which allows verification in LabRat tests.
Note that notifications are not sent if MY_XCLIENT_SuppressNotifications() was called
with XTRUE and was not unset.
@param[in] from_client_id  The -XCLIENT_ID from which the notification will be sent.
@param[in] to_client_id  The -XCLIENT_ID for the specific client that will receive the notification, or -XCLIENT_ILLEGAL_ID for passing the notification to all clients.
@param[in] event  The notification event. (-XNOTIFY_PAYLOAD.reason)
@param[in] identifier  Part 1 (-XNOTIFY_PAYLOAD.identifier) of the payload data.
@param[in] result  Part 2 (-XNOTIFY_PAYLOAD.result) of the payload data.
@param[in] pNotify_filter_data The pointer to the data for filtering  this notification according to the client filters.
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCLIENT_SendNotification(_in_ XCLIENT_ID from_client_id,
										 _in_ XCLIENT_ID to_client_id,
										 _in_ XUSHORT event,
										 _in_ XULONG identifier,
										 _in_ XULONG result,
										 _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data);

/* The goal of this function is only to hold a place in labrat executers 
array. This function should be called before message loop funciton is called */
/**
@brief The goal of this function is only to hold a place in labrat executers 
array. This function should be called before message loop function is called
@return X_OK 
*/
PUBFUNC XSTATUS MY_XDEBUG_InitExecuter(void);

/**
@brief Default behavior is that assertions are enabled.
After calling this function assertions are enabled.
If assertions are already enabled then calling this function has no effect.
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XDEBUG_EnableAssert(void);


/**
@brief Default behavior is that assertions are enabled.
After calling this function assertions are disabled.
If assertions are already disabled then calling this function has no effect.
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XDEBUG_DisableAssert(void);

/** @brief Creates a simple live viewing job from
	@param[in] client - handle of job client
	@param[in] channel - virtual channel number
	@param[in] dest - ID of destination for the live job
	@param[in] is_monitored - indicator whether to mark this job as monitored
	@param[out] p_job_handle - handle of created job
	@return XSTATUS
*/
PUBFUNC XSTATUS MY_CreateLive(_in_ RCM_CLIENT_HANDLE client,
							  _in_ int channel,
							  _in_ int dest,
							  _in_ XBOOL is_monitored,
							  _out_ XRCM_JOB_HANDLE *p_job_handle);
							  
/*===========================================================================*/

/** @brief Updates the dynamic resolution of the session by removing a job that was previously added to the resolution.

@param[in] conflict_handle The conflict to which the session belongs.

@param[in] session_handle The session for which to update the resolution.

@param[in] job The job to be removed from the resolution

@return #XSTATUS_OK Upon successful completion.

@return #XRCM_ERR_INVALID_HANDLE In case conflict, session or job are not

valid handles, or in case job handle was not previously included in the resolution.

*/

PUBFUNC XSTATUS XRCM_RemoveJobFromResolution(

				XRCM_CONFLICT_HANDLE conflict_handle,

				XRCM_SESSION_HANDLE session_handle,

				XRCM_JOB_HANDLE job);


/************************************************************************/
/* Helpers to deal with Locators     */
/************************************************************************/

/** General definition for Locator handle, use XNULL to indicate illegal handle */
typedef void* LOCATOR_HANDLE;

/** @brief Destructor for all locators
	@param[in] loc_handle - handle of locator to destroy
	@return X_OK if successful or other value if error
*/
PUBFUNC XSTATUS MY_LOCATOR_Destroy(LOCATOR_HANDLE loc_handle);

/** @brief Constructs NULL locator
	@param[out]  p_loc_handle - handle of created locator
	@return X_OK if successful or other value if error
*/
PUBFUNC XSTATUS MY_LOCATOR_ConstructNull(LOCATOR_HANDLE *p_loc_handle);

/** @brief Constructs Decoder locator
	@param[in] decoder_id - ID of decoder
	@param[out] p_loc_handle - handle of created locator
	@return X_OK if successful or other value if error
*/
PUBFUNC XSTATUS MY_LOCATOR_ConstructDecoder(XULONG decoder_id, 
											LOCATOR_HANDLE *p_loc_handle);
											
/** @brief Constructs Event locator
	@param[in] channel - channel of the event
	@param[out] p_loc_handle - handle of created locator
	@return X_OK if successful or other value if error
*/
PUBFUNC XSTATUS MY_LOCATOR_ConstructEvent(XULONG channel, 
											LOCATOR_HANDLE *p_loc_handle);

/** @brief Sets the given locator as the FG destination of given entry
	@param[in] prog_handle - handle of program to set
	@param[in] loc_handle - handle of locator to set as destination. Only locators
		that were created using:
		- MY_LOCATOR_ConstructDecoder
		- MY_LOCATOR_ConstructNull
		may be given.
	@return X_OK if successful or other value if error
*/
PUBFUNC XSTATUS MY_XCATALOG_SetDestination (XPROGHANDLE prog_handle,
											LOCATOR_HANDLE loc_handle);
											
/** @brief Sets the given locator as the source of given entry
	@param[in] prog_handle - handle of program to set
	@param[in] loc_handle - handle of locator to set as destination. Only locators
		that were created using:
		- MY_LOCATOR_ConstructEvent
		may be given.
	@return X_OK if successful or other value if error
*/
PUBFUNC XSTATUS MY_XCATALOG_SetSource(XPROGHANDLE prog_handle,
									LOCATOR_HANDLE loc_handle);


#endif /* _INCLUDE__xtvser_used_by_rcm_8h */
