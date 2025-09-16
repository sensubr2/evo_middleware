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
#include "x37_ctlg.h"

/*
 * DEFINES
 */
#ifdef LABRAT_COMPILATION
	#define E_XRCM_STRATEGY_VAL_CHECK_AHEAD_DONT_IGNORE_CONFLICT_WHEN_RECORDING_ON_SAME_SERVICE  (5)
	#define X_OK 0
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
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT    
	CONT_STR_PARAMS			cs;	/*!< @brief Corresponds to the E_RCM_JOB_TYPE_CONTENT_STREAM */
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	    
	TRANSCODE_PARAMS			tr; /*!< @brief Corresponds to the E_RCM_JOB_TYPE_TRANSCODE */
#endif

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
		E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB,
	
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


/**
  @brief Remove an entry from the catalog 
  @param[in] job_handle
  @param[in] instruction_type
  @return XSTATUS 
*/
PUBFUNC	XSTATUS	RCMSIM_CancelJob(XRCM_JOB_HANDLE	job_handle,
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
PUBFUNC	XSTATUS	RCMSIM_StopRecording(XRCM_JOB_HANDLE	job_handle,
								 XBOOL				retain_fixed_disk,
								 XBOOL				is_user_cancellation);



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
@brief Stub for Set transport stream bool
@param[in] isSame is same transport stream
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_SetIsSameTransportStream(XBOOL isSame);


/**
@brief If param is true then notifications from RCM to EPG are suppressed from now on.
If param is false, no notifications are suppressed. 

Default behavior is that all messages are NOT suppressed 

@param[in] suppress_notifications
@return XSTATUS 
*/
PUBFUNC XSTATUS MY_XCLIENT_SuppressNotifications(_in_ XBOOL suppress_notifications);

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
