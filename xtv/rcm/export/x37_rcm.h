/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: RCM part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_RCM_H_
#define _X37_RCM_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_common.h"  /* Common 37 API definitions */
#include "x37_priorities.h"
#include "x37_psched.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

#define XRCM_ERR_CANT_ALLOCATE		X_ERR_CREATE(_COMP_ID_XRCM,XSTATUS_OVER_SIZE,"") /*!< @brief a request to allocate an object fails
																						because the maximum objects pre-allocated was exceeded. */

#define XRCM_ERR_INVALID_PARAMS		X_ERR_CREATE(_COMP_ID_XRCM,XSTATUS_INVALID_PARAMS,"") /*!< @brief Function called with parameters that
																						break some condition */

#define XRCM_ERR_INVALID_HANDLE		X_ERR_CREATE(_COMP_ID_XRCM,XSTATUS_INVALID_HANDLE,"") /*!< @brief Function called with invalid handle */

/* TBD!!!!!!!!!!!!!!!!!!!!!!!!!!!
	To remove !!!*/
#define XSTATUS_OK_NO_SUCH_JOB 		  ((XSTATUS)49)	/*!< @brief   The function failed because the requested job could not be found. */


/* @} */

/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define 	E_XRCM_NOTIFY_CONFLICT_OPENED ((XNOTIFY_TYPE)352)	  /*!< @brief A conflict was opened by RCM, and awaits resolution by the client.
											    @id The conflict handle.
											    @payload No additional information.
											   	@group #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED   */
#define 	E_XRCM_NOTIFY_CONFLICT_RESOLVED ((XNOTIFY_TYPE)353)			 /*!< @brief A previously open conflict has been resolved.
											    @id The conflict handle.
											    @payload No additional information.
											   	@group #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED   */
#define 	E_XRCM_NOTIFY_CONFLICT_UPDATED ((XNOTIFY_TYPE)354)			 /*!< @brief A previously open conflict has been updated.
											    @id The conflict handle.
											    @payload No additional information.
											   	@group #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED   */

/* @} */

/*****************************************************************************/
/* XRCM definitions section */
/*****************************************************************************/
/** @addtogroup x37_rcm */
/* @{ */

/* Version string */
#define X37_RCM_VERSION "X37_RCM (A) XX.YY.ZZ"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/

/**************************** specific ***************************************/

/*! @brief  Job types */
typedef enum _RCM_JOB_TYPE
{

	E_RCM_JOB_TYPE_UNDEF = 0,
	E_RCM_JOB_TYPE_RECORDING,		/*!< @brief A recording of a program or a reminder. */
	E_RCM_JOB_TYPE_REVIEW_BUFFER,	/*!< @brief A recording of review buffer. */
	E_RCM_JOB_TYPE_LIVE,			/*!< @brief Tuning to live stream. */
	E_RCM_JOB_TYPE_CDL,				/*!< @brief Event that is downloaded via IP */
	E_RCM_JOB_TYPE_DATA_ACQUISITION,/*!< @brief Tuning to the EPG Data Service (DS)( */
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)            
	E_RCM_JOB_TYPE_CONTENT_STREAM,/*!< @brief streaming of a recorded program to directly to a CD. */
	E_RCM_JOB_TYPE_TRANSCODE,/*!< @brief Sideloading(transcode to disk) of a recorded program */
#endif	
	E_RCM_JOB_TYPE_STREAMING, /*!< @brief Live streaming to CD/STB and streaming of a recorded program to directly to a CD. */
	E_RCM_JOB_TYPE_LAST

} RCM_JOB_TYPE;

/*! @brief  Sub category of LIVE Job types */
typedef enum _E_RCM_LIVEJOB_TYPE
{

	E_RCM_LIVEJOB_TYPE_UNDEF = 0,
	E_RCM_LIVEJOB_TYPE_MAIN,	/*!< @brief Job holding LIVE stream */
	E_RCM_LIVEJOB_TYPE_PIP,		/*!< @brief Job holding PIP stream */
	E_RCM_LIVEJOB_TYPE_FCZ		/*!< @brief Job holding Fast Channel Zap stream */
} E_RCM_LIVEJOB_TYPE;


/** @brief Used by the EPG in Disk Immediate Conflict, to determine behavior in Disk
Immediate Conflict OSD timeout */
typedef enum _E_XRCM_DISK_CONF_MODE
{
	E_XRCM_DISK_CONF_MODE_UNDEF = 0,

	E_XRCM_DISK_CONF_MODE_SUGGESTION, /*!< @brief In OSD timeout - stop suggested recording */

	E_XRCM_DISK_CONF_MODE_WARNING, /*!< @brief In OSD timeout - delete suggested recording */

	E_XRCM_DISK_CONF_MODE_LAST

} E_XRCM_DISK_CONF_MODE;


/** @brief Predefined conflict query types. Each query type can be used
in conjunction with a specific conflict type */
typedef enum _XRCM_QUERY_TYPE
{

	E_XRCM_QUERY_TYPE_UNDEF = 0,


	E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, /*!< @brief Returns the lowest priority recording jobs which cancellation is
	necessary in order to resolve the clash, and that their cancellation
	will allow the new recording to run.
	Jobs that are not affected by the clash will not be returned by
	this query, i.e. recordings that are not predicted to succeed in the
	time frame induced by the new recording.

	Resolving the conflict means that the new job will run, and all remaining
	jobs that were expected to succeed prior to the new booking will have
	enough resources to run. @n
	The check is done within the time frame of the booked job, and therefore does not
	predict accurately which jobs would run, e.g. if a participating recording would
	fail due to other recordings that end prior to the beginning of the booked recording,
	it may still be considered as expected to succeed.
	The jobs returned by this query are sorted by priority rules presented
	in XT-T314. List is returned in descending order so that highest
	priority jobs are returned first.

	@note
		- This query type is applicable only for conflicts of type
		#E_XRCM_TYPE_TUNER_BOOKING.
		- Opening a query of this type is considered an error if the same
		conflict handle was previously used to open a
		#E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED query which has
		yet to be closed.
	@see
		- XRCM_OpenQuery()
		- @ref Tuner_Booking_example1
		- @ref Tuner_Booking_example2 */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED, /*!< @brief Returns all the recording jobs that are predicted to succeed within the
	time frame of the added job and overlap with it.
	The check is done within the time frame of the booked job, and therefore does not
	predict accurately which jobs would run, e.g. if a participating recording would
	fail due to other recordings that end prior to the beginning of the booked recording,
	it may still be considered as expected to succeed.
	The jobs returned by this query are sorted by start time, jobs that started
	earlier are returned first.
	If two jobs have the same start time then they are ordered according to
	priority rules presented in XT-T314. List is returned in
	descending order so that highest priority jobs are returned first.

	@note
		- This query type is applicable only for conflicts of type
		#E_XRCM_TYPE_TUNER_BOOKING.
		- Opening a query of this type is considered an error if the same
		conflict handle was previously used to open a
		#E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED query which has
		yet to be closed.
	@see
		- XRCM_OpenQuery()
		- @ref Tuner_Booking_example1
		- @ref Tuner_Booking_example2 */

	E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET, /*!< @brief This query offers the lowest priority set of jobs that if deleted would
	resolve the booking conflict.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_BOOKING_ALL_SUFFICIENT_SETS, /*!< @brief This query offers an enumeration of the job sets that if deleted would
	resolve the booking conflict.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING, /*!< @brief This query is used with booking conflicts to return all the booked jobs that
	conflict with the added booking. It does not consider non-booked jobs, like live
	and playbacks.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER, /*!< @brief This query applies to projects that handle disk space warnings.
	The query offers a single recording job for deletion.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_DISK_IMMEDIATE. */

	E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET, /*!< @brief This query applies to projects that handle disk space warnings.
	The query offers a set of jobs such that if deleted, the recording in conflict is expected to complete.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_DISK_IMMEDIATE. */

    E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER, /*!< @brief This query applies to projects that handle transfer of recording between
    quotas. The query offers a set of recording jobs for deletion which will
    free enough space on the target quota to the recording to be saved.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_DISK_SAVE. */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER, /*!< @brief This query applies to projects that check at reminder booking time
	whether the new booked job overlaps with previously booked reminders. Returns all reminders that overlap with new reminder.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER_SAME_START_TIME, /*!< @brief This query applies to projects that check at reminder booking time
	whether the new booked job overlaps with a previously booked reminder. Returns all reminders that start at the same time as new reminder.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_MONITORING_MONITORED, /*!< @brief This query applies to projects with monitored jobs. The query returns
	the monitored job in a conflict where a monitored job is involved.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, /*!< @brief This query applies to projects with monitored jobs. The query returns
	the affecting jobs - jobs that cause the monitored job to lose, and may
	be offered in resolution - in a conflict where a monitored job is involved.
	The order of the jobs returned by this query type is based on XT-T314 rules.
	The jobs are sorted in descending order so that higher priority jobs are
	returned first, taking also the state of the recording (i.e. whether it is
	in pre tune time, guard time or body) into account.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, /*!< @brief This query applies to projects with monitored jobs. The query returns
	additional jobs that will be cancelled if the monitored job will lose,
	e.g. recordings that share their tuner with a monitored live job.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_INITIATING_JOBS, /*!< @brief This query provides a set containing jobs which initiated the conflict.
	This has a the following meaning according to conflict type:

	#E_XRCM_TYPE_TUNER_BOOKING - job (recording or reminder) for which booking conflict is checked
	#E_XRCM_TYPE_DISK_IMMEDIATE - a recording that is currently running and that should be stopped if
	conflict is not resolved by deleting other recording/s
	#E_XRCM_TYPE_DISK_BOOKING - job (recording) for which booking conflict is checked
	#E_XRCM_TYPE_DISK_SAVE - job (recording) for which quota change is checked
	#E_XRCM_TYPE_TUNER_IMMEDIATE - all recording jobs that are:
	1. currently not holding a tuner
	2. Would get a tuner if live will give up the tuner.
	3. Will fail to get a tuner if live does not give up the tuner.
	Jobs are ordered by priority (high first) taking also the state of the recording
	(i.e. whether it is in pre tune time, guard time or body) into account.
	#E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING - this query is not supported for this type

	@note This query type is applicable for all conflict types. */

    E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS, /*!< @brief This query applies to projects with monitored jobs. The query returns
    the affecting jobs which their channel is recommended for tuning
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE, /*!< @brief This query
	applies to projects with monitored jobs. The query returns active recordings
	that share a tuner with the monitored live viewing. Recordings in pretune
	time are not returned by this query.
	The jobs are sorted by disk conflict priority, in ascending order.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE. */

	E_XRCM_QUERY_TYPE_SUFFICIENT_SET,

	E_XRCM_QUERY_TYPE_LAST

} XRCM_QUERY_TYPE;

/** @brief Conflict related strategies, allowing the EPG to control the
behavior of conflict management. */
typedef enum _XRCM_STRATEGY_VAL
{
	E_XRCM_STRATEGY_VAL_UNDEF = 0,

	E_XRCM_STRATEGY_VAL_CHECK_AHEAD, /*!< @brief Relevant for checking a conflict of type
	E_XRCM_TYPE_TUNER_IMMEDIATE (i.e. checking whether a tune request can be performed)
	When this option is set, conflict is also detected if the new live is expected to get a
	notification of imminent tuner conflict immediately following the channel change.
	This option is mutually exclusive with E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD.
	This strategy is the default behavior, in case neither CHECK_AHEAD and DONT_CHECK_AHEAD
	were set. */

	E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD, /*!< @brief The converse of
	E_XRCM_STRATEGY_VAL_CHECK_AHEAD. When set, only jobs that currently hold the tuner
	are considered for evaluating the conflict.
	This option is mutually exclusive with E_XRCM_STRATEGY_VAL_CHECK_AHEAD */

	E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS, /*!< @brief Relevant for checking
	a conflict of type E_XRCM_TYPE_TUNER_BOOKING (i.e. checking predicted
	conflicts before committing an item into the catalog).
	When this option is set, a conflict is detected if there is at least one
	existing reminder which overlaps with the new booking.
	This option is mutually exclusive with E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS.
	This strategy is the default behavior, in case neither OVERLAPPING_REMINDERS
	and SAME_START_TIME_REMINDERS were set. */

	E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS, /*!< @brief Relevant for
	checking a conflict of type E_XRCM_TYPE_TUNER_BOOKING (i.e. checking predicted
	conflicts before committing an item into the catalog).
	When this option is set, a conflict is detected if there is at least one
	existing reminder which has the same start time as the new booking.
	This option is mutually exclusive with E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS. */

	E_XRCM_STRATEGY_VAL_CHECK_AHEAD_DONT_IGNORE_CONFLICT_WHEN_RECORDING_ON_SAME_SERVICE, /*!< @brief
    Relevant for checking a conflict of type E_XRCM_TYPE_TUNER_IMMEDIATE
    (i.e. checking whether a tune request can be performed). When set, conflict is detected even
	if there is a recording on the same service than the new live in the next minute.*/


	E_XRCM_STRATEGY_VAL_LAST
} XRCM_STRATEGY_VAL;

/* TBD: move into project header */
#define XRCM_MAX_TUNE_OPTIONS		(4)  /*!< @brief Maximum number of tuning options in 2SR projects */

#define XRCM_MAX_CONFLICT_PARAMS	(10) /*!< @brief maximum number of XRCM_CONFLICT_PARAMS_HANDLE
												handles that can be generated */

#define XRCM_MAX_CANCEL_PARAMS		(10) /*!< @brief maximum number of XRCM_CANCEL_PARAMS_HANDLE
												handles that can be generated */

/***************************** generic ***************************************/

/** @brief Handle of an RCM conflict */
typedef XULONG XRCM_CONFLICT_HANDLE;
#define XRCM_CONFLICT_HANDLE_ILLEGAL	(0) /*!< @brief Illegal handle of an RCM conflict */

/** @brief Handle of parameter bag (object that allows setting parameters)
used for XRCM_RegisterResolver */
typedef XULONG XRCM_RESOLVER_PARAMS_HANDLE;
#define XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL	(0) /*!< @brief Illegal handle of a resolver parameter bag */


/** @brief Handle of parameter bag (object that allows setting parameters)
used for XRCM_GetConflictHandle */
typedef XULONG XRCM_CONFLICT_PARAMS_HANDLE;
#define XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL	(0) /*!< @brief Illegal handle of a conflict parameter bag */

/** @brief Handle of parameter bag (object that allows setting parameters) used for
XRCM_AddJobToResolution */
typedef XULONG XRCM_CANCEL_PARAMS_HANDLE;
#define XRCM_CANCEL_PARAMS_HANDLE_ILLEGAL	(0) /*!< @brief Illegal handle of a cancel parameter bag */

/** @brief Handle of an RCM job */
typedef XULONG XRCM_JOB_HANDLE;
#define XRCM_JOB_HANDLE_ILLEGAL			(0) /*!< @brief Illegal handle of an RCM job */


/** @brief Handle of an RCM conflict query. Conflict queries allow iteration over
query sets and over the jobs within the query sets */
typedef XULONG XRCM_QUERY_HANDLE;
#define XRCM_QUERY_HANDLE_ILLEGAL		(0) /*!< @brief Illegal RCM query handle */


/** @brief Handle of an RCM conflict session between a conflict resolver and the RCM */
typedef XULONG XRCM_SESSION_HANDLE;
#define XRCM_SESSION_HANDLE_ILLEGAL		(0) /*!< @brief Illegal RCM session handle */


/** @brief XRCM conflict types */
typedef enum _XRCM_CONFLICT_TYPE
{
	E_XRCM_TYPE_UNDEF = 0,

	E_XRCM_TYPE_TUNER_IMMEDIATE, /*!< @brief A conflict that involves jobs that require a tuner immediately, or such
	conflict is expected within a short period and involves a monitored job
	(see also #F_XPVR_LIVE_STRATEGY_MONITOR) that is expected to lose it's
	tuner in that conflict.

	When calling XRCM_GetConflictHandle for this type the following parameters must be set:
	- XRCM_CONFLICT_TYPE: set to #E_XRCM_TYPE_TUNER_IMMEDIATE
	- source locator (by calling XRCM_SetLiveSource())
	- destination locator (by calling XRCM_SetLiveDestination())
	- live strategy (by calling XRCM_SetLiveStrategy())
	- live priority (by calling XRCM_SetLivePriority())


	In addition, 'specific tuner' must also be set by calling XRCM_SetSpecificTuner() if the strategy includes the flag
	#F_XPVR_LIVE_STRATEGY_USE_TUNER.

	*/

	E_XRCM_TYPE_TUNER_BOOKING, /*!< @brief A conflict that is created when a job cannot receive (or cannot
	receive without affecting other previously booked jobs) a tuner for its
	entire duration. @n
	@note This type of conflict is always created by the user

	When calling XRCM_GetConflictHandle for this type the following parameters must be set:
	- XRCM_CONFLICT_TYPE: set to E_XRCM_TYPE_TUNER_BOOKING
	- XPROGRAM_ID (by calling XRCM_SetProgramId()): set to the program id of the newly created item

	*/

    E_XRCM_TYPE_DISK_IMMEDIATE, /*!< @brief A conflict that involves jobs that are currently recording or have been
	recorded to the disk. The conflict arises when the disk is about to be
	used up.

	This conflict cannot be checked by the EPG (i.e. XRCM_GetConflictHandle() is not supported for this type).
	Only unsolicited notifications are supported.

	*/

	E_XRCM_TYPE_DISK_BOOKING, /*!< @brief A conflict that is created when there is not enough disk space to allow
	the booking of a new job. @n
	@note This type of conflict is always created by the user

	When calling XRCM_GetConflictHandle for this type the following parameters must be set:
	- XRCM_CONFLICT_TYPE: set to E_XRCM_TYPE_DISK_BOOKING
	- XPROGRAM_ID (by calling XRCM_SetProgramId()): set to the program id of the newly created item

	*/

    E_XRCM_TYPE_DISK_SAVE, /*!< @brief A conflict that checks whether an event from the network quota can be moved
	to the user quota. A conflict arises if the action is prohibited because
	of lack of user quota space.

	When calling XRCM_GetConflictHandle for this type the following parameters must be set:
	- XRCM_CONFLICT_TYPE: set to E_XRCM_TYPE_DISK_SAVE
	- XPROGRAM_ID (by calling XRCM_SetProgramId()): set to the program id of the item
	for which the quota change is checked
	- XQOUTA_ID (by calling XRCM_SetTargetQuota()): set to the target quota
	*/

	E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING, /*!< @brief  conflict that checks whether a tuner not currently used for
	live or interactive is available for current event to be recorded. A tuner is considered to be available for
	this matter also if it is currently being used by a lower priority recording

	When calling XRCM_GetConflictHandle for this type the following parameters must be set:
	- XRCM_CONFLICT_TYPE: set to E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING
	- XPROGRAM_ID (by calling XRCM_SetProgramId()): set to the program id of the item that is checked
	*/

	E_XRCM_TYPE_LAST	 /* dummy - last enum value */
} XRCM_CONFLICT_TYPE;

typedef enum _XRCM_REC_JOB_STRATEGY{
	/* dummy */
	E_XRCM_REC_JOB_STRATEGY_UNDEF = 0,

	/* reminder */
	E_XRCM_REC_JOB_STRATEGY_REMINDER,

	/* A true, good, simple recording (may also be manual) */
	E_XRCM_REC_JOB_STRATEGY_RECORD,

	/* dummy */
	E_XRCM_REC_JOB_STRATEGY_LAST
} XRCM_REC_JOB_STRATEGY;

typedef enum _XRCM_CONFLICT_INFO_TYPE {
	
	E_XRCM_CONFLICT_TYPE = 0,
	E_XRCM_CONFLICT_SUBTYPE,
	E_XRCM_CONFLICT_START_TIME,
	E_XRCM_CONFLICT_DURATION,
	E_XRCM_CONFLICT_LOCATOR,
	E_XRCM_CONFLICT_IS_CIMP,
	E_XRCM_CONFLICT_EXPECTED_PROG_SIZE_KB
	
}XRCM_CONFLICT_INFO_TYPE;

typedef XRCM_REC_JOB_STRATEGY XRCM_CONFLICT_SUBTYPE;

/** @brief Used by URCM inorder to get specific job info */
typedef struct _XRCM_JOB_SPECIFIC_INFO
{

	RCM_JOB_TYPE 			job_type;
	XPROGRAM_ID 			prog_id;
	XRCM_REC_JOB_STRATEGY 	rec_job_strategy;
	XLOCATOR				locator;

}XRCM_JOB_SPECIFIC_INFO;


/** @brief This struct is intended to be passed as an _in_out_ parameters for functions that
allow iteration over queries that generate sets of jobs */
typedef struct _XRCM_JOB_SET
{
	XRCM_JOB_HANDLE	*p_jobs /* \XRPC SIZECONST(20) */; /*!< @brief Pointer to an array of jobs to be filled by the called function {SIZEPARAM(max_jobs) SIZECONST(UNDEFINED)} */

	int						max_jobs; /*!< @brief Size of the array pointed to by p_jobs - to be filled by the caller.
	It is legal to set this value to 0, in order to only advance a set (see
	comments on XRCM_QueryGetNextSets()*/

	int						actual_num_jobs; /*!< @brief Number of jobs placed in the array - to be filled by the called function */

	XBOOL                   is_all; /*!< @brief Boolean denoting whether enough space was given for all the jobs that
	meet the query definition. #XTRUE if enough space was allocated, #XFALSE otherwise */

} XRCM_JOB_SET;


/** @brief Describes the possible tuning option methods for the EPG */
typedef enum _E_XRCM_TUNE_OPTION_STATE
{
	E_XRCM_TUNE_OPTION_RESULT_UNDEF = 0,

	E_XRCM_TUNE_OPTION_STATE_NO_OPTION, /*!< @brief There is no channel to tune to, e.g. all tuners are used by non-sharable recordings. */

	E_XRCM_TUNE_OPTION_STATE_SPECIFIC_OPTIONS, /*!< @brief There is at least one option, but it is specific, e.g. because there is a need to
	share resources with an active recording. */

	E_XRCM_TUNE_OPTION_STATE_ANY, /*!< @brief EPG may tune to any channel, e.g. there is a free tuner, or live has higher priority than
	some current activity using a tuner. */

	E_XRCM_TUNE_OPTION_RESULT_LAST
} E_XRCM_TUNE_OPTION_STATE;

typedef enum XRCM_JOB_PROP_
{
    XRCM_JOB_PROP_PROG_ID = 0,
    XRCM_JOB_PROP_DEST_LOCATOR = 1
} XRCM_JOB_PROP;

/** @brief Describes the possible tuning options for the EPG */
typedef struct _XRCM_TUNE_OPTIONS{

	XLOCATOR					tune_options_list[XRCM_MAX_TUNE_OPTIONS]; /*!< @brief Array of possible tuning options */

	int							tune_options_num; /*!< @brief Number of options in the list */

	E_XRCM_TUNE_OPTION_STATE	state; /*!< @brief The possible tuning option method */
} XRCM_TUNE_OPTIONS;


typedef struct _XRCM_TUNER_IMM_CONFLICT_QUERY_PARAM
{
	XRCM_JOB_HANDLE job_handle;
}XRCM_TUNER_IMM_CONFLICT_QUERY_PARAM;

/** @brief used query specific jobs(dependent,affecting etc) for the 
job habdle, job handle will differntiate for main live or pip live*/
typedef struct _XRCM_QUERY_PARAMETERS
{
	union
	{
		XRCM_TUNER_IMM_CONFLICT_QUERY_PARAM tuner_imm_param;
	}params;
}XRCM_QUERY_PARAMETERS;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*********************************************************************/
/* XRCM functions section */

/** @brief Callback function used in URCM to send the response back to Application.
	@param[in] notification conflict notification to be sent.
	@param[in] payload	payload data containing the conflict information.
    @return #XSTATUS_OK             Upon successful completion.

*/

typedef XSTATUS (*XRCM_NOTIFY_CALLBACK) (
								XULONG notification, 
								XULONG payload);

/*===========================================================================*/
/** @brief Register a client (URCM) as a resolver, meaning that it may open conflict
and receive notifictions on conflicts.
@param[in] notify_cb	Callbak function upon immediate conflicts.
@param[out] client return the client ID for registering.
    @return #XSTATUS_OK             Upon successful completion.

*/
PUBFUNC XSTATUS XRCM_RegisterResolverEx(
					_in_ XRCM_NOTIFY_CALLBACK		notify_cb,
					_out_ XCLIENT_ID				*client);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Register a client as a resolver, meaning that it may open conflict
and receive notifictions on conflicts.
@param[in] client client that was already registered with XCLIENT
@param[in] params information on the resolver
    @return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_PARAMS	if parameters are invalid (using
XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL is allowed).

It is legal to call this function more than once for the same client. In this case,
only the first call will have effect.

*/
PUBFUNC XSTATUS XRCM_RegisterResolver(
					XCLIENT_ID					client,
					XRCM_RESOLVER_PARAMS_HANDLE	params);
/*==========================================================================*/

/*===========================================================================*/
/** @brief DeRegister a client as a resolver.
@param[in] client that was already registered with XCLIENT
@return #XSTATUS_OK             Upon successful completion.
*
*/
PUBFUNC XSTATUS XRCM_DeRegisterResolver(
					XCLIENT_ID					client);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Allows EPG to check to which channels (or possibly other sources)
  		it can tune without conflicts.
    @param[in] p_dest Destination where the source will be displayed
	@param[out] p_tune_options Request result, listing available options and
	  stating if there are any restrictions
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetTuneOptions(
					XLOCATOR 				*p_dest                        /* \XRPC IN */ ,
                    XRCM_TUNE_OPTIONS		*p_tune_options                /* \XRPC OUT */  );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the program ID of a job that represents a catalog
  				entry .
    @param[in] job_handle  The job on which query is performed.
    @param[out] p_prog_id  The program ID corresponding to the specified job.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetCatalogItemProgId(
					XRCM_JOB_HANDLE			job_handle,
					XPROGRAM_ID				*p_prog_id                     /* \XRPC OUT  */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the recording job identified by a give program ID.
@param[in]	prog_id			program id related to the job
@param[out] p_job_handle	Job handle of a recording job that is related to the program id
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetRecordJobByProgId(
					XPROGRAM_ID				prog_id,
					XRCM_JOB_HANDLE			*p_job_handle	/* \XRPC OUT  */ );
/*==========================================================================*/

/**	@brief Retrieves the recording job identified by a given program ID and strategy.
	@param[in]	event_locator	  event locator information
	@param[out]  p_job_handle	  Job handle related to event locator information.
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetJobByLocator(
					_in_	XLOCATOR				*locator,
					_in_	RCM_JOB_TYPE			job_type,
					_out_	XRCM_JOB_HANDLE			*p_job_handle );
/*==========================================================================*/

/**	@brief Retrieves the job information specifically based on the Job handle.
	@param[in]	job	  	job_handle
	@param[out]  p_info	Job information to be stored for particular job_handle.
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetJobSpecificInfo(
					_in_		XRCM_JOB_HANDLE	job,
					_out_		XRCM_JOB_SPECIFIC_INFO	*p_info);

/*===========================================================================*/
/** @brief Creates a parameter bag to be used by the caller for setting parameters
for conflict check.

@param[out] p_param_bag Handle to the newly created parameter bag
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_CANT_ALLOCATE	In case that XRCM_MAX_CONFLICT_PARAMS objects have already been
								created and not released.

A parameter bag is an opaque handle that allows its recipient to associate values
to a set of predefined properties related to that parameter bag type.
Later on, the parameter bag can be passed to a function, and the function can check the
parameters set by the caller.

The advantage of using this method rather than passing the parameters through direct parameters,
is that it allows for adding parameters in the future and still keep backwards compatibility by
using default values to parameters that did not exist in previous versions.

This specific parameter bag is passed into the XRCM_GetConflictHandle() function

The caller of this function must release the parameter bag when it is no more required.

*/
PUBFUNC XSTATUS XRCM_CreateConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag	/* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Releases a previously created parameter bag

@param[in] param_bag Handle of parameter bag to be released
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle

@see XRCM_CreateConflictParams()
*/
PUBFUNC XSTATUS XRCM_ReleaseConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE			param_bag);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the conflict information based on type parameter of the parameter bag.

@param[in] param_bag Handle of parameter bag to be set
@param[in] conflict_info_type   Conflict info type to be set
@param[in_out] data			conflict info data to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that there is not such conflict type, or
the conflict type is not supported by XRCM_GetConflictHandle()
*/
PUBFUNC XSTATUS XRCM_SetConflictInfo(
					_in_ XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					_in_ XRCM_CONFLICT_INFO_TYPE		conflict_info_type,
					_in_ XDATA							*conflict_data);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets the conflict type parameter of the parameter bag to the
conflict type passed as argument.

@param[in] param_bag Handle of parameter bag to be set
@param[in] conflict_type Conflict type to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that there is not such conflict type, or
the conflict type is not supported by XRCM_GetConflictHandle()
*/
PUBFUNC XSTATUS XRCM_SetConflictType(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XRCM_CONFLICT_TYPE			conflict_type);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets a strategy to apply for the conflict being checked.

@param[in] param_bag	Handle of parameter bag to be set
@param[in] strategy		Strategy to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the strategy cannot be applied
to this conflict type, or that another strategy that excludes the new strategy
was already set.
*/
PUBFUNC XSTATUS XRCM_SetConflictStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
                    XRCM_STRATEGY_VAL			strategy);

/*===========================================================================*/
/** @brief Sets the program_id parameter of the parameter bag to the
program id passed as argument.

This function should be used for conflicts that take a program_id as parameter
(see precondition).

@param[in] param_bag Handle of parameter bag to be set
@param[in] program_id program_id to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set to one of the following:
E_XRCM_TYPE_TUNER_BOOKING
E_XRCM_TYPE_DISK_BOOKING
E_XRCM_TYPE_DISK_SAVE
E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING

@post the program_id value is set

*/
PUBFUNC XSTATUS XRCM_SetProgramId(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XPROGRAM_ID					program_id);
/*=========================================================================*/



/*===========================================================================*/
/** @brief Sets the source locator parameter of the parameter bag to the
locator passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] p_source		Locator to be set
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post the locator is set

*/
PUBFUNC XSTATUS XRCM_SetLiveSource(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_source		/* \XRPC IN */);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets the destination locator parameter of the parameter bag to the
locator passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] p_dest		Locator to be set
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post the locator is set

*/
PUBFUNC XSTATUS XRCM_SetLiveDestination(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_dest		/* \XRPC IN*/);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets the strategy parameter of the parameter bag to the strategy
passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] strategy		A bit mask of #XPVR_LIVE_STRATEGY values
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post The strategy value is set

*/
PUBFUNC XSTATUS XRCM_SetLiveStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XULONG          			strategy);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the Live type

@param[in] param_bag	Handle of parameter bag to be set
@param[in] live_type		live_type assigned to the live job
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

*/
PUBFUNC XSTATUS XRCM_SetLiveType(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XULONG          			live_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the priority parameter of the parameter bag to the priority
passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] priority		priority assigned to the live job
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post The priority value is set

*/
PUBFUNC XSTATUS XRCM_SetLivePriority(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
	/* TBD!!!!! E_JOB_PRIORITY */ XULONG 		priority);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the physical tuner parameter of the parameter bag to the value
passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag				Handle of parameter bag to be set
@param[in] specific_physical_tuner	Specific tuner requested in the live request
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre Conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE
@pre Strategy was set such that F_XPVR_LIVE_STRATEGY_USE_TUNER flag is on.

@post The specific tuner value is set

*/
PUBFUNC XSTATUS XRCM_SetSpecificTuner(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						int       					specific_physical_tuner);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the quota id that the user wants to save a recording to.

This function should be used for conflicts of type E_XRCM_TYPE_DISK_SAVE

@param[in] param_bag				Handle of parameter bag to be set
@param[in] quota_id					id of the quota that the user wants to save a recording to
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre Conflict type was set E_XRCM_TYPE_DISK_SAVE
@pre quota_id identifies a valid quota

@post quota id is set to the given quota

*/
PUBFUNC XSTATUS XRCM_SetTargetQuota(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XQUOTA_ID					quota_id);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Acquires a handle to a conflict, and determines if a conflict exits.
	@param[in] param_bag  parameter bag initialized to contain the information relevant
					for this conflict check.
    @param[in] client  Client who requests the handle. Other clients may receive the
	  				same handle
    @param[out] p_conflict_handle  The handle to the conflict. If conflict does not exist
	  				then #XRCM_CONFLICT_HANDLE_ILLEGAL is returned.
    @param[out] p_exists  Boolean indicating whether a conflict exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_ReleaseConflictHandle()

 	In case a handle was allocated,
  	it is the responsibility of the caller to release the handle by calling
  	XRCM_ReleaseConflictHandle().

	@pre client was registered by calling XRCM_RegisterResolver().
*/
PUBFUNC XSTATUS XRCM_GetConflictHandle(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XCLIENT_ID					client,
					XRCM_CONFLICT_HANDLE		*p_conflict_handle  /* \XRPC OUT */ ,
					XBOOL						*p_exists			/* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the type of a conflict.

@param[in]	conflict_handle		Handle to the conflict.
@param[out] p_conflict_type		conflict type.

@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case conflict handle is not a valid handle

*/
PUBFUNC XSTATUS XRCM_GetConflictType(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_CONFLICT_TYPE		*p_conflict_type		/* \XRPC OUT */);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Returns disk conflict mode (see definition of E_XRCM_DISK_CONF_MODE)

This function may be used only for conflict of type E_XRCM_TYPE_DISK_IMMEDIATE

    @param[in] conflict_handle  Handle to the conflict.
@param[in]	client				Client that requests this information (answer
								may vary for different clients)
@param[out] p_disk_conf_mode	disk conflict mode (see definition of E_XRCM_DISK_CONF_MODE)

    @return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case conflict handle is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict is of type E_XRCM_TYPE_DISK_IMMEDIATE

*/
PUBFUNC XSTATUS XRCM_GetDiskConflictMode(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XCLIENT_ID				client,
					E_XRCM_DISK_CONF_MODE	*p_disk_conf_mode		/* \XRPC OUT */);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Releases the conflict handle when it is no longer needed.
    @param[in] conflict_handle  The handle to be released
    @param[in] client  Client who releases the handle. The client must have acquired
	  				the handle beforehand either through XRCM_GetConflictHandle() or by receiving
	  				a notification about that conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_GetConflictHandle()

	All sessions must be closed before making this call.
*/
PUBFUNC XSTATUS XRCM_ReleaseConflictHandle(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Checks whether a conflict still exists.
    @param[in] conflict_handle 	The handle to the conflict to be checked.
    @param[out] p_is_resolved		TRUE if the conflict is resolved, FALSE if it still exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  	The check is not done in the 'session level', but rather on the conflict itself.
  	If a conflict does not exist in the first place, and therefore a handle
  	cannot be acquired, the check is satisfied by failing to acquire a handle.
*/
PUBFUNC XSTATUS XRCM_IsResolved(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XBOOL						*p_is_resolved                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Begins a conflict session with RCM.
    @param[in] conflict_handle  The handle of the conflict to which the session belongs.
    @param[in] client  The client (resolver) to whom the session belongs. The client
	  				must have acquired the conflict handle beforehand either by calling
	  				XRCM_GetConflictHandle() or by receiving a message about that conflict.
    @param[out] p_session  The handle to the session.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_EndConflictSession()

 	Multiple sessions may exist
  	simultaneously. Each session has only one resolution, which is accessed using
  	the session handle.
*/
PUBFUNC XSTATUS XRCM_BeginConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			*p_session                               /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Ends a conflict session with the RCM.
  	@param[in] conflict_handle  The handle of the conflict to which the session belongs.
	@param[in] client  The client (resolver) to whom the session belongs.
    @param[in] session The handle of the session to end. The client
	  				must have acquired the session handle beforehand by calling
	  				XRCM_BeginConflictSession()
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_BeginConflictSession()

 	All of the conflict
    queries opened by this session should be closed before calling this function.
*/
PUBFUNC XSTATUS XRCM_EndConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			session);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Opens a conflict-related query. The query is created and managed internally.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The handle of the session.
    @param[in] query_type  A project-specific query type.
	@param[in] consider_resolution  Boolean denoting whether to take the current resolution into consideration.
    @param[out] p_query_handle  The handle to the query results. This handle is used as an
	  					iterator over the sets and jobs within the sets.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_CloseQuery()

	The result of
  	the query is a set of sets of jobs (i.e. a 2-dimensional matrix).
  	Naturally, the number of sets may be, and in most simple cases will be, 1. @n@n

	This function allows bi-directional iteration over these sets, as well as
 	bi-directional iteration over jobs within the active set.
  	The fact that it is managed internally allows (according to policy)
  	the result of the query to change dynamically.
  	The reason for separating the query from the conflict (or session), is that although one
  	conflict may have different views, it needs to be resolved as a single conflict. @n@n
	For example, a booking conflict may be resolved by suggesting a single set
  	to the viewer, or by showing all of the events that create the conflict, or by
  	suggesting multiple sets. Yet it is a single conflict.
*/
PUBFUNC XSTATUS XRCM_OpenQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_TYPE				query_type,
					XBOOL						consider_resolution,
					XRCM_QUERY_HANDLE			*p_query_handle                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a conflict-related query. The query is created and managed internally.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The handle of the session.
    @param[in] query_type  A project-specific query type.
	@param[in] consider_resolution  Boolean denoting whether to take the current resolution into consideration.
    @param[out] p_query_handle  The handle to the query results. This handle is used as an
	  					iterator over the sets and jobs within the sets.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_CloseQuery()

	The result of
  	the query is a set of sets of jobs (i.e. a 2-dimensional matrix).
  	Naturally, the number of sets may be, and in most simple cases will be, 1. @n@n

	This function allows bi-directional iteration over these sets, as well as
 	bi-directional iteration over jobs within the active set.
  	The fact that it is managed internally allows (according to policy)
  	the result of the query to change dynamically.
  	The reason for separating the query from the conflict (or session), is that although one
  	conflict may have different views, it needs to be resolved as a single conflict. @n@n
	For example, a booking conflict may be resolved by suggesting a single set
  	to the viewer, or by showing all of the events that create the conflict, or by
  	suggesting multiple sets. Yet it is a single conflict.
*/
PUBFUNC XSTATUS XRCM_OpenQueryWithParams(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XRCM_QUERY_TYPE			query_type,
					XBOOL							consider_resolution,
					XRCM_QUERY_PARAMETERS*  query_parameters,
					XRCM_QUERY_HANDLE			*p_query_handle                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Frees the handle and resources related to this query.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which this query relates.
    @param[in] query_handle  The query to close.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_OpenQuery()
*/
PUBFUNC XSTATUS XRCM_CloseQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieve the next n jobs (as defined in #XRCM_JOB_SET) from the
  	current set pointed by 'query_handle'.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle of a specific query.
    @param[in, out] p_jobs  see definition of #XRCM_JOB_SET
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetNextSets(), XRCM_QueryGetPrevJobs()
*/
PUBFUNC XSTATUS XRCM_QueryGetNextJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs                                /* \XRPC IN OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Gets the next n sets (and a defined maximum number of jobs for each of them).
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] max_sets  The maximum number of sets to return.
    @param[in,out] p_jobs  The buffers for returning the sets.
    @param[out] p_num_sets  The actual number of sets returned.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetNextJobs(), XRCM_QueryGetPrevSets()

	It is possible to advance to the next set by setting
  	max_sets to 1, and then setting the value of max_jobs to 0 inside the set.
*/
PUBFUNC XSTATUS XRCM_QueryGetNextSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs                           /* \XRPC IN OUT */ ,
					int							*p_num_sets                       /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the previous n jobs (as defined in #XRCM_JOB_SET) from the
  	current set pointed by 'query_handle'.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle of a specific query.
    @param[in, out] p_jobs  see definition of #XRCM_JOB_SET
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetNextJobs(), XRCM_QueryGetPrevSets()
*/
PUBFUNC XSTATUS XRCM_QueryGetPrevJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs                                 /* \XRPC IN OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Gets the previous n sets (and a defined maximum number of jobs for each of them).
   	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] max_sets  The maximum number of sets to return.
    @param[in,out] p_jobs  The buffers for returning the sets.
    @param[out] p_num_sets  The actual number of sets returned.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetPrevJobs(), XRCM_QueryGetNextSets()

 	It is possible to advance to the previous set by setting
  	max_sets to 1, and then setting the value of max_jobs to 0 inside the set.
*/
PUBFUNC XSTATUS XRCM_QueryGetPrevSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs                                     /* \XRPC IN OUT */ ,
					int							*p_num_sets                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns the number of sets in the query.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[out] p_num_sets  The number of sets in the query.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	XRCM_QueryGetNumSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							*p_num_sets                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns the number of jobs in a set.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] set_index  0-based index of the set.
    @param[out] p_num_jobs  The returned value. Only valid if #XSTATUS_OK is returned
    @return #XSTATUS_OK             Upon successful completion (i.e. handle is valid and index exists).
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	XRCM_QueryGetNumJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							set_index,
					int							*p_num_jobs                                  /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Updates the dynamic resolution of the session by adding a job to be cancelled.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to update the resolution.
@param[in] job  The job to be added to the resolution
@param[in] cancel_params See definition of XRCM_CANCEL_PARAMS_HANDLE (for future use).
XRCM_CANCEL_PARAMS_HANDLE_ILLEGAL may be passed.
    @return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case conflict, session or job are not
valid handles. Cancel_params does not have to be valid.
*/
PUBFUNC XSTATUS XRCM_AddJobToResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XRCM_CANCEL_PARAMS_HANDLE	cancel_params);
/*===========================================================================*/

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
/*===========================================================================*/

/*===========================================================================*/
/** @brief Empties the resolution set by canceling all the operations done on the resolution until this time.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to reset the resolution.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_ResetResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Commits the resolution. All the cancelled jobs are cancelled
  				with the appropriate action type.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to commit the resolution.
    @param[in] only_if_resolved  The commit will be executed only if the resolution
	  						resolves the conflict.
    @param[out] is_resolved  TRUE if the resolution resolved the conflict, FALSE
	  					otherwise.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_CommitResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XBOOL					only_if_resolved,
					XBOOL					*is_resolved                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns whether the resolution - if committed - would resolve the conflict.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to test the resolution.
    @param[out] is_resolved  Indicates whether the resolution resolves the conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_TestResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XBOOL						*is_resolved                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Check whether a job was cancelled in a conflict resolution.
    @param[in] conflict_handle  The conflict to which the session belongs
    @param[in] session_handle  The session in which resolution was created
    @param[in] job  Job to check whether it was cancelled in resolution
    @param[out] p_is_cancelled  See description.
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	p_is_cancelled is XTRUE if given job handle was cancelled in resolution,
	i.e. 'job' was previously cancelled by calling XRCM_UpdateResolution() and was not restored since.
	Otherwise p_is_cancelled is XFALSE.
*/
PUBFUNC XSTATUS XRCM_ResolutionIsJobCancelled(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XBOOL						*p_is_cancelled                                /* \XRPC OUT */ );
/*============================================================================*/

/*===========================================================================*/
/** @brief To change the number of tuners enabled.
    @param[in] num_enabled_tuners  The amount of tuners which are enabled now in teh system
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	EPG can use thsi function to tell RCM how much tuners should be enbaled
*/
PUBFUNC XSTATUS XRCM_SetNumEnabledTuners (
					XULONG			num_enabled_tuners);
/*============================================================================*/

/*===========================================================================*/
/** @brief Get the properties of the job.
    @param[in] job  The job to get the property
    @param[in] prop  The property to get
    @param[out] prop  the return property value
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	EPG can use thsi function to tell RCM how much tuners should be enbaled
*/

XSTATUS XRCM_GetJobPropValue(_in_ XRCM_JOB_HANDLE  job,
                             _in_ XRCM_JOB_PROP    prop,
                             _out_ XDATA         *pData);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the quota id that the user wants to save a recording to.

This function should be used for conflicts of type E_XRCM_TYPE_DISK_SAVE

@param[in] param_bag				Handle of parameter bag to be set
@param[in] quota_part_handle		part handle of the quota that the user wants to save a recording to
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre Conflict type was set E_XRCM_TYPE_DISK_SAVE
@pre quota_part_handle identifies a valid disk instnace quota

@post quota part handle is set to the given disk instance quota

*/

PUBFUNC XSTATUS XRCM_SetPartHandle(_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					_in_	XQUOTA_PART_HANDLE			quota_part_handle);


/* @} */


#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_RCM_H_ */

