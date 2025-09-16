/*****************************************************************************\
   Copyright (C) 2005  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

        The copyright of this document is vested in NDS Ltd. without whose prior
        written permission its contents must not be published,adapted
        or reproduced in any form or disclosed or issued to any third party.

          ===========================================================================
          \Implementation details:
          Tuner immediate conflict deals with three types of contexts:
          1. XRCM_GetConflictHandle context. In this case the Fast Forward (FF)
          algorithm is called to determine whether a conflict exists with the new live
          or not.
          2. Checking for conflict when a protected monitored job exists. In this case
          both FF and Tuner Immediate algorithm are used.
          3. Checking for conflict when a protected monitored job doesn't exist. In this
          case only Tuner Immediate algorithm is used.

                Algorithm of detecting and resolving tuner immediate conflict:
                The algorithm is based on a simulation environment. First, participating
                jobs are determined. These are both jobs that are logically holding a tuner,
                and jobs that are waiting for a tuner.
                A new context that contains all the participating jobs is created.
                The simulation is performed in the new context. A set of possible losers is
                built - these are jobs logically holding a tuner. Then, the lowest priority
                jobs (of the possible losers)are preempted first and requesting jobs try to
                assign. If assignment succeeds then algorithm stops, otherwise changes are
                rolled back and a new simulation is tested. Jobs are denoted out of
                simulation as the algorithm progresses. This algorithm runs for all
                participating jobs.

                  Details about the FF algorithm can be found in fas_forword.c
\*****************************************************************************/


/*****************************************************************************\
   \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "tuner_imm_conf.h"
#include "recording_job.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "conflict_policy.h"
#include "conflict_query.h"
#include "resolve_instructions.h"
#include "cm_api.h"
#include "live_job.h"
#include "rcm_proj_defs.h"
#include "rcm_common.h"
#include "resource_uses.h"
#include "disk_resource_instance.h"
#include "tuner_resource_instance.h"
#include "xtvser_common.h" /* For record state */
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "job.h"
#include "jobs_api.h"
#include "rcm_if.h"



/* we don't have 37 seperation in labrat so I am taking this new enum from xtvser_used_by_rcm.h*/
#ifdef LABRAT_COMPILATION
		#include "xtvser_used_by_rcm.h"
#else
		#include "x37_rcm.h"
#endif
/*****************************************************************************\
   \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("tuner_imm_conf.c", RCM)
#define _FILE_NAME_    "tuner_imm_conf"

/* Wrapper to RM_COMMIT_RESOLUTION_JOB_INFO */
typedef struct _RM_COMMIT_RESOLUTION_JOB_INFO_SET
{
	RM_COMMIT_RESOLUTION_JOB_INFO	jobs_resolutions[MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT];
	int								num_of_jobs;
}RM_COMMIT_RESOLUTION_JOB_INFO_SET;

/* Possible inputs fro tuner conflict state machine */
typedef enum _E_TUNER_CONF_INP
{
	E_TUNER_CONF_INP_NULL = 0,

	/* No conflict was found. */
	E_TUNER_CONF_INP_NO_CONFLICT,
	/* A conflict situaiton is detected */
	E_TUNER_CONF_INP_CONFLICT_DETECTED,
	/* Live was destroyed or its tuner is released */
	E_TUNER_CONF_INP_LIVE_TERM,
	/* A conflict situation no longer exists */
	E_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED,
	/* External resolver canecelled the live in order to resolve the conflict */
	E_TUNER_CONF_INP_LIVE_CANCELLED,
	/* External user release its conflict handle */
	E_TUNER_CONF_INP_RELEASE_HANDLE,

	E_TUNER_CONF_INP_LAST
}E_TUNER_CONF_INP;

typedef enum _R_TUNER_CONF_ACTION
{
	E_TUNER_CONF_ACTION_UNDEF = 0,
	E_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION,
	E_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED,
	E_TUNER_CONF_ACTION_UNBOOST_REPROTECT_MONITORED,
	E_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB,
	E_TUNER_CONF_ACTION_LAST
}E_TUNER_CONF_ACTION;
/*****************************************************************************\
   \Constants
\*****************************************************************************/


/*****************************************************************************\
   \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* RCM xclient id */
extern XCLIENT_ID rcm_xclient_id;

/* Indicates the current system mode.
   The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK rcm_current_mode;

/* rcm job client and client handle used in simulations */
static RCM_CLIENT_HANDLE					RcmClientHandle;
static RCM_CLIENT							TunerConfRcmClient;

static RM_COMMIT_RESOLUTION_JOB_INFO_SET	RM_ResolutionSet;

/* Variable that used in notifying the EPG. assuming only one EPG*/
static XLOCATOR						DestLocator;
static XCLIENT_ID					EpgClientId		= XCLIENT_ILLEGAL_ID;
static XRCM_RESOLVER_PARAMS_HANDLE	Resolver_params = XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL;

/* Indicates whether the time is available in the system.
   The coordinator updates this global.*/
XBOOL TimeIsAvailable								= XFALSE;

/* Array of jobs participating in the conflict */
XRCM_JOB_HANDLE participating_arr[MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT];

/* Array of jobs that might be preempted to allow requesting job to run */
XRCM_JOB_HANDLE possible_losers_arr[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
static int	FFsessionID						= 0;
static int	IMMsessionID					= 0;
#endif

/* General tuner identifier to be used for RESOURCES_SET_FindResource and other such functions */
static RCM_RESOURCE_IDENTIFIER any_tuner_id = { F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL };

/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/
/* Virtual Table functions. See conflict.h for description of each function.
 \============================================================================*/
PRVFUNC XSTATUS                  Construct(_in_out_ CONFLICT* p_conflict, _in_ CONFLICT_CONSTRUCTION_INFO* p_info);
PRVFUNC XSTATUS                  CommitExternalResolution(_in_ CONFLICT* p_conflict, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL only_if_resolved, _out_ XBOOL* p_is_resolved);

PRVFUNC XSTATUS                  Destruct(_in_ CONFLICT* p_conflict);

PRVFUNC XSTATUS                  GetInfo(_in_ CONFLICT* p_conflict, _out_ CONFLICT_INFO* p_info);

PRVFUNC XSTATUS                  GetStringInfo(_in_ CONFLICT* p_conflict, _out_ char* p_string_info);

PRVFUNC XSTATUS                  GetResolutionBuffer(_in_ CONFLICT* p_conflict, _out_ RESOLUTION* p_resolution);

PRVFUNC XSTATUS                  IsResolved(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_resolved);

PRVFUNC XSTATUS                  QueryInit(_in_ CONFLICT*                p_conflict,
										   _in_ XRCM_QUERY_TYPE type,
										   _in_ XRCM_QUERY_PARAMETERS*   query_parameters,
										   _in_ XRCM_SESSION_HANDLE session_handle,
										   _in_ XRCM_QUERY_HANDLE query_handle);

PRVFUNC XSTATUS                  QueryTerm(_in_ CONFLICT* p_conflict, _in_ XRCM_QUERY_HANDLE query_handle);

PRVFUNC XSTATUS                  TICF_QueryGetNextJobs(_in_ CONFLICT* p_conflict, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_QUERY_HANDLE query_handle, _in_out_ XRCM_JOB_SET* p_jobs);

PRVFUNC XSTATUS                  ReleaseResolutionBuffer(_in_ CONFLICT* p_conflict, _in_ RESOLUTION* p_resolution);

PRVFUNC XSTATUS                  TestResolution(_in_ CONFLICT* p_conflict, _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL* p_is_resolved);
PRVFUNC XSTATUS                  ReleaseHandle(_in_ CONFLICT* p_conflict, _in_ XCLIENT_ID client, _out_ XBOOL* p_unregister);

PRVFUNC XSTATUS                  IsOpen(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_open);

PRVFUNC XSTATUS                  Update(_in_ CONFLICT* p_conflict, _in_ EXTENDED_CONFLICT_INFO* p_info);

PRVFUNC XSTATUS                  IsBeyondNominalEndTime(_in_ RCM_JOB* p_job, _out_ XBOOL* p_is_beyon_nominal_end_time);

PRVFUNC XSTATUS                  UpdateConflictWithNewLiveOnSameService(_in_ XRCM_JOB_HANDLE old_live_job, _in_ XRCM_JOB_HANDLE new_live_job);

/*---------------------------------------------------------------------------*/
/* Functions for construct algorithm.
 \============================================================================*/
PRVFUNC XSTATUS                  InitConflict(_in_out_ TUNER_IMM_CONFLICT* p_this, _in_ CONFLICT_CONSTRUCTION_INFO* p_info, _out_ XBOOL* p_is_relevant);

PRVFUNC void                     SetExternalInfo(_in_ CONFLICT_INFO* p_info, _out_ TUNER_IMM_CONFLICT* p_this);

PRVFUNC XBOOL                    IsOnlyTunerMissing(_in_ RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET* p_config_set);

PRVFUNC XSTATUS                  GetConflictHandle(_in_ TUNER_IMM_CONFLICT* p_this, _in_out_ CONFLICT_CONSTRUCTION_INFO* p_info, _out_ XBOOL* p_is_conflicted);

PRVFUNC XSTATUS                  CheckLiveConflictHandle(_in_ TUNER_IMM_CONFLICT* p_this, _in_out_ CONFLICT_CONSTRUCTION_INFO* p_info, _out_ XBOOL* p_is_conflicted);

PRVFUNC XSTATUS                  CheckRecordingImmConflict(_in_ TUNER_IMM_CONFLICT* p_this, _in_ CONFLICT_CONSTRUCTION_INFO* p_info, _out_ XBOOL* p_is_conflicted);

PRVFUNC XBOOL                    IsActiveRecSharingWithMonitoredLive(_in_ XRCM_JOB_HANDLE job_handle, _in_ void* p_data);

PRVFUNC XBOOL                    IsDependantWithMonitoredLive(_in_ XRCM_JOB_HANDLE job_handle, _in_ void* p_data);

PRVFUNC XSTATUS                  CanShareWithCurrentRecording(_in_ XRCM_JOB_HANDLE job_handle,_in_ MONITORED_JOB_SET  *p_monitored_job_set,_out_ XBOOL *p_can_share);

PRVFUNC XSTATUS                  CreateDummyLiveJob(_in_ LIVE_CONFLICT_INFO* p_info, _out_ XRCM_JOB_HANDLE* p_handle);

PRVFUNC XSTATUS                  GetReleventMonitoredJobs(_in_ TUNER_IMM_CONFLICT* p_this, _out_ MONITORED_JOB_SET* p_protected_job, _out_ XRCM_JOB_HANDLE* p_forceTune_job);

PRVFUNC XSTATUS                  GetMonitoredJobsForFF(_in_ TUNER_IMM_CONFLICT* p_this, _in_ XLOCATOR* decoder_locator, _out_ MONITORED_JOB_SET* p_protected_job_set);

PRVFUNC XSTATUS                  RunFastForwardAlgorithm(_in_out_ TUNER_IMM_CONFLICT* p_this, _in_ XBOOL dummy_job_needed, _in_ int monitored_period, _out_ XBOOL* p_is_job_conflicted);

PRVFUNC XSTATUS                  FindAndResolveImmediateConflicts(_in_ TUNER_IMM_CONFLICT* p_this, _in_out_ CONFLICT_CONSTRUCTION_INFO* p_info);

PRVFUNC XSTATUS                  CheckImmediateConflicts(_in_ TUNER_IMM_CONFLICT*                  p_this,
														 _in_ XBOOL dummy_job_exists,
														 _in_out_ CONFLICT_CONSTRUCTION_INFO            *p_info,
														 _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET *p_resolution_set);

PRVFUNC XSTATUS                  NotifyEpg(_in_ TUNER_IMM_CONFLICT* p_this, _in_ XNOTIFY_TYPE notify_type);

PRVFUNC XSTATUS                  SetResolution(_in_ RM_COMMIT_RESOLUTION_JOB_INFO_SET* p_resolution_set);

PRVFUNC XSTATUS NotifyRCMToCheckFutureConflicts(void);

PRVFUNC XSTATUS                  IsTunerLogicallyHolding(_in_ XRCM_JOB_HANDLE job_handle, _out_ XBOOL* p_is_logically_holding);

PRVFUNC XSTATUS GetEPGInfo(_in_ TUNER_IMM_CONFLICT      *p_this);

PRVFUNC XSTATUS                  TICF_ReceiveMsg(_in_ XMSG* p_msg);

PRVFUNC XSTATUS                  UpdateJobBoolProp(_in_ XRCM_JOB_HANDLE job_handle, _in_ int prop, _in_ XBOOL prop_value);

PRVFUNC void                     ConvertHandlesToParentHandles(_in_out_ XRCM_JOB_HANDLE* p_job_handles, _in_ int num_of_handles);

PRVFUNC XSTATUS                  ClearAffectingDependentFlagsOfRecoringJobs(_in_ TUNER_IMM_CONFLICT* p_this);

PRVFUNC XSTATUS                  GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE jobs_list[], _out_ int* p_num_jobs);

PRVFUNC XBOOL                    IsInterestingResourcesRelease(_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET* p_released_set);

PRVFUNC XBOOL                    IsNotLogicallyHoldingTuner(_in_ XRCM_JOB_HANDLE job_handle, _in_ void* p_data);

/*---------------------------------------------------------------------------*/
/* Functions of Tuner Immediate Conflict Algorithm.
 \============================================================================*/
PRVFUNC XSTATUS                  TunerImmAlgorithm(_in_ TUNER_IMM_CONFLICT*                  p_this,
												   _in_ XRCM_JOB_SET                                            *p_participating_set,
												   _in_ XRCM_JOB_SET                                            *p_possible_losers_set,
												   _in_out_ CONFLICT_CONSTRUCTION_INFO                      *p_conf_info,
												   _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set);

PRVFUNC XSTATUS                  RunJob(_in_ TUNER_IMM_CONFLICT*                  p_this,
										_in_ XRCM_JOB_SET                                            *p_possible_losers_set,
										_in_ XRCM_JOB_HANDLE requesting_job,
										_out_ XRCM_JOB_SET                                            *p_losers_set,
										_out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set);

PRVFUNC XSTATUS                  GetAlgorithmSets(_in_ TUNER_IMM_CONFLICT* p_this, _out_ XRCM_JOB_SET* p_participating, _out_ XRCM_JOB_SET* p_possible_losers);

PRVFUNC XSTATUS                  SortJobs(_in_out_ XRCM_JOB_SET* p_job_set);

PRVFUNC int                      Comparator(_in_ const void* p_lhs_elem, _in_ const void* p_rhs_elem);

PRVFUNC void                     CutJob(_in_ XRCM_JOB_SET* p_jobs_set, _in_ XRCM_JOB_HANDLE job_to_cut);

PRVFUNC void                     CutJobFromMonitoredJobSet(_in_out_ MONITORED_JOB_SET*  p_jobs_set,
                                                                    _in_ XRCM_JOB_HANDLE job_to_cut);


PRVFUNC XSTATUS                  ExtractChainToSet(_in_ RCM_VIEW_ID views_id_list[], _in_ void* views_data_list[], _in_ int chain_size, _in_out_ XRCM_JOB_SET* p_set);

PRVFUNC XSTATUS                  RefinePossibleLosers(_in_ XRCM_JOB_HANDLE job, _in_out_ XRCM_JOB_SET* p_set);

PRVFUNC XSTATUS                  RevokeResources(_in_ XRCM_JOB_HANDLE job);

PRVFUNC XSTATUS                  RevokeResourcesAccordingToBitmap(_in_ int bitmap, _in_ XRCM_JOB_SET* p_jobs_set, _out_ XRCM_JOB_SET* p_losers_set);

PRVFUNC XSTATUS                  HandleConflictWinner(_in_ TUNER_IMM_CONFLICT*                  p_this,
													  _in_ XRCM_JOB_HANDLE requesting_job,
													  _in_ XBOOL is_channel_change,
													  _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set);

PRVFUNC XSTATUS                  HandleConflictLosers(_in_ TUNER_IMM_CONFLICT*                     p_this,
													  _in_ XBOOL is_channel_change,
													  _in_ XRCM_JOB_SET                                            *p_losers_set,
													  _in_out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set);

PRVFUNC XSTATUS                  ResetSimulationEnv(_in_ XRCM_JOB_SET* p_jobs_set);

PRVFUNC XSTATUS                  HandleDeniedAssignment(_out_ RCM_JOB_FAIL_REASON_INFO* p_info);

PRVFUNC XSTATUS                  OpenNewContext(_in_ RCM_VIEW_ID view_id, _in_ void* p_view_data);

PRVFUNC XSTATUS                  GetPossibleLosersInImmConflict(_out_ XRCM_JOB_SET* p_job_set);

PRVFUNC XSTATUS                  GetRecommendedTuneOptions(_in_ TUNER_IMM_CONFLICT* p_conf, _out_ RCM_JOB_HANDLE_SET* p_tuneOptionJobs);

PRVFUNC XBOOL IsChannelViewable(_in_ XRCM_JOB_HANDLE tuneOptionJob);


/*---------------------------------------------------------------------------*/
/*		Functions for Fast Forward algorithm.
 \============================================================================*/
PRVFUNC XSTATUS                  GetRelevantJobsInFF(_in_ TUNER_IMM_CONFLICT* p_this, _in_ XBOOL dummy_job_relevant, _out_ VIEW_REFERENCE ** p_view_ref_addr, _out_ OBC_READ_ITERATOR* p_itr);

/*---------------------------------------------------------------------------*/
/*		Callbacks for RCM client
 \============================================================================*/
PRVFUNC void                     PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator);

PRVFUNC void                     RetryAssignment(_in_ XRCM_JOB_HANDLE job);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS                  UpdateInternal(_in_ CONFLICT* p_conflict, _in_ EXTENDED_CONFLICT_INFO* p_info, _in_ XBOOL suppress_msg);

PRVFUNC XSTATUS                  CompareViews(_in_ RCM_VIEW_ID view_id_list_1[],
											  _in_ void                                    *p_data_list_1[],
											  _in_ int size_1,
											  _in_ RCM_VIEW_ID view_id_list_2[],
											  _in_ void                                    *p_data_list_2[],
											  _in_ int size_2,
											  _out_ XBOOL                                   *p_is_equal);

PRVFUNC XSTATUS                  IsUpdateRelevant(_in_ TUNER_IMM_CONFLICT* p_conflict, _in_ EXTENDED_CONFLICT_INFO* p_info, _out_ XBOOL* p_is_relevant);

PRVFUNC XSTATUS                  IsLiveStillRelevant(_in_ TUNER_IMM_CONFLICT* p_this, _out_ XBOOL* p_is_live_still_relevant);

PRVFUNC XBOOL IsChannelChange(_in_ TUNER_IMM_CONFLICT                      *p_this);

PRVFUNC XBOOL IsLiveAssign(_in_ TUNER_IMM_CONFLICT *p_this);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC char*              DebugNotifyEpgType2Str(_in_ XNOTIFY_TYPE type);

PRVFUNC void               DumpSortedSet(XRCM_JOB_SET* p_set, XUCHAR* p_setName);
#else
#define DumpSortedSet(a, b)
#endif

PRVFUNC E_TUNER_CONF_STATE CalculateNewState(_in_ TUNER_IMM_CONFLICT* p_this, _in_ E_TUNER_CONF_INP fsm_inp, _out_ E_TUNER_CONF_ACTION* p_action);

PRVFUNC XSTATUS            IsUpdateDue2ChannleChangeOnSameService(_in_ XRCM_JOB_HANDLE monitored_hndl, _in_ EXTENDED_CONFLICT_INFO* p_info, _out_ XBOOL* p_is_same_service);

#ifdef XTVSER_FEATURE_TBR_WITH_LIVE
PRVFUNC XSTATUS GetTBRJob(
						_in_ TUNER_IMM_CONFLICT*   p_this,
						 _in_ XBOOL dummy_job_relevant,
						_out_ XRCM_JOB_HANDLE 		*p_tbr_job);
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

/*****************************************************************************\
        \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void TICF_Init(_out_ CONFLICT_VIRTUAL_TABLE*    p_tuner_imm_vt)

{
	XDEBUG_DEFINE_FUNC(TICF_Init) XSTATUS stat = X_OK;

	/* Safe init */
	memset(p_tuner_imm_vt, 0, sizeof(*p_tuner_imm_vt));

	/* constructor */
	p_tuner_imm_vt->construct	= Construct;
	p_tuner_imm_vt->destruct	= Destruct;
	/* update notification */
	p_tuner_imm_vt->update = Update;
	/* 37 implementation */
	p_tuner_imm_vt->is_resolved		= IsResolved;
	p_tuner_imm_vt->get_info		= GetInfo;
	p_tuner_imm_vt->get_string_info = GetStringInfo;
	/* release conflict handle */
	p_tuner_imm_vt->release_handle = ReleaseHandle;

	/* query related methods */
	p_tuner_imm_vt->query_init			= QueryInit;
	p_tuner_imm_vt->query_term			= QueryTerm;
	p_tuner_imm_vt->open_query			= CONF_COMMON_OpenQuery;
	p_tuner_imm_vt->close_query			= CONF_COMMON_CloseQuery;
	p_tuner_imm_vt->query_get_next_sets = XNULL;
	p_tuner_imm_vt->query_get_prev_sets = XNULL;
	p_tuner_imm_vt->query_get_next_jobs = TICF_QueryGetNextJobs;
	p_tuner_imm_vt->query_get_prev_jobs = CONF_COMMON_QueryGetPrevJobs;
	p_tuner_imm_vt->query_get_num_sets	= XNULL;
	p_tuner_imm_vt->query_get_num_jobs	= CONF_COMMON_QueryGetNumJobs;

	/* Session and resolution methods */
	p_tuner_imm_vt->can_open_session	= XNULL;
	p_tuner_imm_vt->update_resolution	= CONF_COMMON_UpdateResolution;
	p_tuner_imm_vt->reset_resolution	= CONF_COMMON_ResetResolution;
	p_tuner_imm_vt->test_resolution		= TestResolution;
	p_tuner_imm_vt->commit_resolution	= CommitExternalResolution;

	/* Auxiliaries methods for conflict-related modules */
	p_tuner_imm_vt->get_resolution_buffer		= GetResolutionBuffer;
	p_tuner_imm_vt->release_resolution_buffer	= ReleaseResolutionBuffer;
	p_tuner_imm_vt->is_open						= IsOpen;

	/* Set callbacks. */
	TunerConfRcmClient.perform_instructions = PerformInstruction;
	TunerConfRcmClient.retry_assignment		= RetryAssignment;
	strcpy(TunerConfRcmClient.name, "tuner_conf");
	/* Register the tuner_conflict as RCM's client. */
	stat = RCM_AddClient(&TunerConfRcmClient, &RcmClientHandle);
	XERR_OK_AB(stat);

	/* Initialize the FF. */
	FF_Init();

	/* Register a message client */
	stat = RCM_RegisterIoClient(TICF_ReceiveMsg);
	XERR_OK_AB(stat);

	/* Reset the conflict client. */
	EpgClientId = XCLIENT_ILLEGAL_ID;

	XDEBUG_EXIT_POINT;
	return;
}

/*****************************************************************************/
/***    V i r t u a l    F u n c t i o n s  I m p l e m e n t a t i o n    ***/
/*****************************************************************************/
PRVFUNC XSTATUS Construct(_in_ CONFLICT*                         p_conflict,
						  _in_out_ CONFLICT_CONSTRUCTION_INFO              *p_info)
/*!<
   \Description: Implements the virtual function CONFLCIT_construct. See
   details in conflict.h.
   This function implements the construct algorithm. Conflicts that can be
   resolved synchronously are created and resolved immediately. For conflicts that
   require interaction with the user, a notification is sent to
   the EPG. If this function is called within the context of XRCM_GetConflictHandleConflict,
   Only a detection for conflict is done without notifying the EPG
   (because we are already in a session with EPG).
   \Parameters:
   \- p_conflict : The conflict object.
   \- p_info : Information about the conflict. In case of failure-assign-
   request the function fills in relevant information as defined in
   RCM_FAIL_REASIN_INFO.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Construct)

	XSTATUS            stat              = X_OK;
	TUNER_IMM_CONFLICT *p_this           = (TUNER_IMM_CONFLICT *) p_conflict;
	XBOOL              is_job_conflicted = XFALSE;
	XBOOL              epg_notified      = XFALSE;
	XBOOL              ff_is_active      = XFALSE;
	XRCM_JOB_HANDLE    forceTune_job     = XRCM_JOB_HANDLE_ILLEGAL;
	MONITORED_JOB_SET  monitored_job_set;

	/* Denote the new live ONLY in case of Channel Change on same service */
	XRCM_JOB_HANDLE new_live_in_cc_same_service = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL           is_relevant;
	XSTATUS         disable_disk_stat = X_ERROR;
	XUSHORT         loop              = 0;
        XBOOL           is_tuner_reserved_for_live = XFALSE;

	XDEBUG_LOW_REPORT_0 (0u, "ENTER");

	/* Initialize the conflict.*/
	stat = InitConflict(p_this, p_info, &is_relevant);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_2(0u, "p_this = 0x%x is_relevant = %d", p_this, is_relevant);
	/* Resolve CQ 112918. If we are in context of assigning resources to live, and live received resources,
	   avoid running the conflict, but send notification to recheck for conflicts (for race conditions with
	   new recordings expected with 1 minute).*/
	if (IsLiveAssign(p_this))
	{
		XBOOL is_live_logically_holder = XFALSE;

		stat = IsTunerLogicallyHolding(p_this->conf_info.job_in_assign, &is_live_logically_holder);
		XERR_OK_AB(stat);
		if (is_live_logically_holder)
		{
			/* Set the flag of E_LIVE_PROP_FORCE_PROCESSED in case the assigned job is has force-tune'
			   strategy this flag has to be set. If the live job isn't a force-tune it doesn't matter if
			        we set this flag for it*/
			stat = UpdateJobBoolProp(p_this->conf_info.job_in_assign, E_LIVE_PROP_FORCE_PROCESSED, XTRUE);
			XERR_OK_AB(stat);

			if (!FF_IsFastForwardActive() && FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING))
			{
				stat = NotifyRCMToCheckFutureConflicts();
				XERR_OK_AB(stat);
				XDEBUG_LOW_REPORT_0(0u, "Sending notification for self checking, without running conflict");
			}
			XDEBUG_LOW_REPORT_1(0u, "skip conflict check for live 0x%lx", p_this->conf_info.job_in_assign);
			is_relevant = XFALSE;
		}
	}

	if (!is_relevant)
	{
		XDEBUG_HIGH_REPORT_1(0u, "conf_handle = 0x%x is closed irrelevant reason", p_this->abstract_conflict.internal_handle);

		XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
		p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_NO_CONFLICT, XNULL);
		XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);


		XDEBUG_LOW_REPORT_0 (0u, "EXIT");

		return X_OK;
	}

	/* Allow disk assignment regardless of the system state.
	   Simulation is only relevant for tuners */
	disable_disk_stat = DISK_EnableBlindAssignment();
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "conf_handle = 0x%x", p_this->abstract_conflict.internal_handle);

#ifndef XTVSER_FEATURE_FCZ
	/* If this is XRCM_GetConflictHandle context. */
	if (p_this->conf_info.is_get_conflict_handle)
	{
		stat = GetConflictHandle(p_this, p_info, &is_job_conflicted);
		XERR_OK_AB(stat);

		if (XTRUE == is_job_conflicted)
		{
			XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
			p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_CONFLICT_DETECTED, XNULL);
			XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
			p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_NO_CONFLICT, XNULL);
			XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
		}

		/* Stop allowing disk assignment regardless of the system state. */
		if (disable_disk_stat == X_OK)
		{
			DISK_DisableBlindAssignment();
		}
		XDEBUG_LOW_REPORT_0 (0u, "EXIT");

		return X_OK;
	}
#endif

	/* CODE REVIEW more comment: the code below has a problem because it allows channel change on the same service
	   in any case without applying previous decisions made for the old live on the new one (e.g. unprotecting it). */
	/* CQ 87928 - two lives on the same service as a result of LP + BTB recordings
	   with late EIT - both in body */
	if (IsChannelChange(p_this))
	{
		XBOOL is_same_service = XFALSE;                 /* Are both lives on same service */
		XDEBUG_LOW_REPORT_0(0u, "is channel change");
		stat = JOBS_IsSameService(p_this->conf_info.job_in_assign, p_this->conf_info.prev_live_in_channel_change, &is_same_service);
		XERR_OK_AB(stat);

		if (is_same_service)
		{
			new_live_in_cc_same_service = p_this->conf_info.job_in_assign;

			/* Fake boost the priority of the new live for the duration of the
			   as part of the late EIT patch */
			stat = UpdateJobBoolProp(new_live_in_cc_same_service, E_LIVE_PROP_IS_FAKE_BOOSTED, XTRUE);
			XERR_OK_AB(stat);

			XDEBUG_LOW_REPORT_1(0u, "Fake boosting new live 0x%lx in CC to same service", new_live_in_cc_same_service);
		}           /* Channel Change on same service */
	}               /* Channel Change */

	ff_is_active = FF_IsFastForwardActive();

	stat = GetReleventMonitoredJobs(p_this, &monitored_job_set, &forceTune_job);
	XERR_OK_AB(stat);

        stat = RCM_PROJ_IsTunerReservedForLive(&is_tuner_reserved_for_live);
        if(stat != X_OK) {
            stat = X_OK;
            is_tuner_reserved_for_live = XFALSE;
        }

        if(is_tuner_reserved_for_live){
            monitored_job_set.num_jobs = 0;
        }

	/* Check if there is a protected monitored job, only if it is not live assignment or FF context.*/
	if ((monitored_job_set.num_jobs > 0) && (!IsLiveAssign(p_this)) && (!ff_is_active))
	{
		/* Save the monitored job in the conflict's data */
		p_this->conf_info.conf_info_monitored_job_set = monitored_job_set;

		/* Check if there is a conflict with the monitored job in the next FF_TIME_PERIOD + FF_MARGIN */
		stat = RunFastForwardAlgorithm(p_this, XFALSE, FF_TIME_PERIOD + FF_MARGIN, &is_job_conflicted);
		XERR_OK_AB(stat);

		if (is_job_conflicted)
		{
			/* Set job to not-protected. This is done when the conflict arises,
			   so if EPG cancels live, the job is unboosted and not protected.
			        It can return to be protected if the conflict is resolved. */
			for (loop = 0; loop < monitored_job_set.num_jobs; loop++)
			{
				stat = UpdateJobBoolProp(monitored_job_set.jobs[loop], E_LIVE_PROP_IS_PROTECTED, XFALSE);
				XERR_OK_AB(stat);
			}

			/*Register the conflict in the CM. This function gives the
			   conflict its external handle that will be send to the EPG. */
			stat = CONFLICT_RegisterInCM((CONFLICT *) p_this);
			XERR_OK_AB(stat);

			stat = NotifyEpg(p_this, E_XRCM_NOTIFY_CONFLICT_OPENED);
			XERR_OK_AB(stat);

			epg_notified = XTRUE;

			/* Boost the live job. */
			for (loop = 0; loop < monitored_job_set.num_jobs; loop++)
			{
				stat = UpdateJobBoolProp(monitored_job_set.jobs[loop], E_LIVE_PROP_IS_BOOSTED, XTRUE);
				XERR_OK_AB(stat);
			}
		}

		/*The FF algorithm didn't detect any conflict with the monitored job.*/
		else
		{
			for (loop = 0; loop < monitored_job_set.num_jobs; loop++)
			{
				/* indicate that the boosting is only done for EIT patch */
				stat = UpdateJobBoolProp(monitored_job_set.jobs[loop], E_LIVE_PROP_IS_FAKE_BOOSTED, XTRUE);
				XERR_OK_AB(stat);
			}
		}
	}            /*if ( protected job exists && !is_channel_change && !FFisActive)*/

	/* Boost the priority of a non-processed force tune live */
	if (forceTune_job != XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_HIGH_REPORT_0(0u, "CQ 80932: boost force tune live");
		stat = UpdateJobBoolProp(forceTune_job, E_LIVE_PROP_IS_FAKE_BOOSTED, XTRUE);
		XERR_OK_AB(stat);
	}

	/* Check and resolve immediate conflicts. */
	stat = FindAndResolveImmediateConflicts(p_this, p_info);
	XERR_OK_AB(stat);

	/* Unboost protected-monitored job. */
	for (loop = 0; loop < monitored_job_set.num_jobs; loop++)
	{
		stat = UpdateJobBoolProp(monitored_job_set.jobs[loop], E_LIVE_PROP_IS_FAKE_BOOSTED, XFALSE);
		XERR_OK_AB(stat);
	}
	/* Unboost force tune job. */
	if (forceTune_job != XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_HIGH_REPORT_0(0u, "CQ 80932: unboost force tune live");
		stat = UpdateJobBoolProp(forceTune_job, E_LIVE_PROP_IS_FAKE_BOOSTED, XFALSE);

		stat = UpdateJobBoolProp(forceTune_job, E_LIVE_PROP_FORCE_PROCESSED, XTRUE);
		XERR_OK_AB(stat);
	}
	/* Unboost new live if channel change on same service */
	if (new_live_in_cc_same_service != XRCM_JOB_HANDLE_ILLEGAL)
	{
		stat = UpdateJobBoolProp(new_live_in_cc_same_service, E_LIVE_PROP_IS_FAKE_BOOSTED, XFALSE);
		XERR_OK_AB(stat);
	}

	if (epg_notified)
	{
		XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
		p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_CONFLICT_DETECTED, XNULL);
		XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
		p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_NO_CONFLICT, XNULL);
		XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
		XDEBUG_LOW_REPORT_1(0u, "conf_handle = 0x%x is closed EPG wasn't notified (immediate conflict)", p_this->abstract_conflict.internal_handle);
	}

	/* within real live assign context */
	if (!ff_is_active && IsLiveAssign(p_this) && FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING))
	{
		/* Send notification to check future conflict on the new live.
		   It is possible to have future conflict since the RCM does not check
		   future conflict at assignment time. A future conflict may exist either
		   because the EPG did not check for conflict or when it did check but
		        missed a coming conflict due to race condition. */
		stat = NotifyRCMToCheckFutureConflicts();
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_0(0u, "Sending notification for self checking");
	}

	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG,
						"There is %s conflict with following monitored jobs and external conf_handle = 0x%x internal conf_handle = 0x%x",
						((is_job_conflicted == XTRUE) ? "a" : "NO"),
						p_this->abstract_conflict.external_handle,
						p_this->abstract_conflict.internal_handle);

	for (loop = 0; loop < monitored_job_set.num_jobs; loop++)
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "[0x%lx] ", monitored_job_set.jobs[loop]);
	}

	XDEBUG_EXIT_POINT;

	/* Stop allowing disk assignment regardless of the system state. */
	if (disable_disk_stat == X_OK)
	{
		DISK_DisableBlindAssignment();
	}

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
} /* construct */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CommitExternalResolution(_in_ CONFLICT*             p_conflict,
										 _in_ XRCM_SESSION_HANDLE session_handle,
										 _in_ XBOOL only_if_resolved,
										 _out_ XBOOL                                   *p_is_resolved)
/*!<
   \Description: Commits an asynchronous resolution.
        Implements the virtual function CONFLICT_CommitResolution.
        See details in conflict.h.
   \Parameters:
   \- p_conflict : Pointer to the conflict.
   \- session_handle : The session in which resolution was generated.
   \- only_if_resolved : True value, indicates to commit the resolution only
    if the conflict is resolved due to the resolution. False value indicates
    to commit the resolution anyway.
   \- p_is_resolved : XTRUE if the resolution resolved the conflict, XFALSE
                                          otherwise.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CommitExternalResolution)

	XSTATUS stat = X_OK;

	TUNER_IMM_CONFLICT *p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	/* Asynchronous resolution built by user */
	RESOLUTION *p_resolution;

	/* For shorthand */
	XRCM_JOB_HANDLE canceled_job;

	/* Temporary job object */
	RCM_JOB			*p_job;
	RCM_JOB_TYPE	job_type;

	/* Indicates whether the instruction is valid and has to be commited or
	   not.*/
	XBOOL			is_valid = XFALSE;

	int				num_of_holders = 0;
	/* Array of jobs that hold tuners. */
	XRCM_JOB_HANDLE tuner_holders[RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS];
	/* Loop index. */
	int				i					= 0;
	int				resolution_index	= 0;

	ENTER_NON_ENTRANT;

	/* Currently only is resolved is always false*/
	XDEBUG_ASSERT(!only_if_resolved);

	/* Next 2 lines is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) session_handle;
	rcm_un_used_var = (XULONG) only_if_resolved;

	/* Initialize global resolution buffer */
	RM_ResolutionSet.num_of_jobs = 0;

	/* Get resolution from session */
	stat = SESSION_GetResolution(session_handle, &p_resolution);
	XERR_AB(stat == X_OK);

	/* Cancel jobs in the resolution */
	for (resolution_index = 0; resolution_index < p_resolution->num_items; ++resolution_index)
	{
		canceled_job = p_resolution->jobs_info_arr[resolution_index].job;

		stat = JOBS_GetJobByHandle(canceled_job, &p_job);
		if (stat != X_OK)
		{
			/* Assume job has already been deleted, so resolution is ignored, but conflict is considered resolved */
			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Job 0x%lx no longer exists", canceled_job);

			XERR_RECOVER(stat);
			continue;             /* Advance to next job in resolution */
		}

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Canceled job 0x%lx of type 0x%ld ", canceled_job, job_type);

		switch (job_type)
		{
		case E_RCM_JOB_TYPE_LIVE:
			/* Set is_monitored_job_cancelled flag to true. */
			p_this->conf_info.is_monitored_job_cancelled = XTRUE;
			XDEBUG_LOW_REPORT_0(0u, "Set is_monitored_job_cancelled to XTRUE.");

			/* If user canceled live, then as far as he's concerned the conflict
			   is resolved (but needs to remain Open in order to detect resolution of
			   conflict state). */
			XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
			p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_LIVE_CANCELLED, XNULL);
			XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

			/* If the conflict is not in XRCM_GetConflictHandle context. */
			if (!p_this->conf_info.is_get_conflict_handle)
			{
				XDEBUG_LOW_REPORT_2(0u, "conflict 0x%x live 0x%lx is cancelled", p_conflict->external_handle, canceled_job);

				/*Unboost the live job.*/
				stat = UpdateJobBoolProp(canceled_job, E_LIVE_PROP_IS_BOOSTED, XFALSE);
				XERR_OK_AB(stat);

				/* Now that the live job is not boost it should lose in a tuner
				   conflict. NotifyRCMToCheckFutureConflicts trigger RCM to create a
				   new tuner conflict, in case there is a current recording waiting to start. */
				stat = NotifyRCMToCheckFutureConflicts();
				XERR_OK_AB(stat);
			}
			break;

		case E_RCM_JOB_TYPE_RECORDING:
			/* Get recording jobs that hold a tuner. See definition of RCM_JOB_FAIL_REASON in rcm.h */
			stat = GetDeniedInfoJobs(tuner_holders, &num_of_holders);
			XERR_OK_AB(stat);

			/* assuming no order, remove canceled job of list*/
			for (i = 0; i < num_of_holders; ++i)
			{
				if (tuner_holders[i] == canceled_job)
				{
					--num_of_holders;
					/* Move the last job to the place of the canceled job. If the
					   job is the canceled job, there is no problem because the
					   num_of_holders has decreased by 1.*/
					tuner_holders[i] = tuner_holders[num_of_holders];
					break;
				}
			}

			/* build resolution for recording job. */
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(canceled_job,
																  E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_USER_CANCELLED,
																  tuner_holders,
																  num_of_holders,
																  E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_WITH_USER,
																  &RM_ResolutionSet.jobs_resolutions[RM_ResolutionSet.num_of_jobs],
																  &is_valid);
			XERR_OK_AB(stat);

			/* Keep last resolution only if it is valid (if its not it will be overwritten
			   or will not be committed */
			if (is_valid == XTRUE)
			{
				RM_ResolutionSet.num_of_jobs++;
			}
			break;

		default:
			XDEBUG_ASSERT_ZERO("Illegal job type");
			break;
		}
	}     /* "for" loop over all jobs in resolution */

	stat = SetResolution(&RM_ResolutionSet);
	XERR_OK_AB(stat);

	/* If live was cancelled there is no need for updateInternal
	   p_this->state may changed in UpdateInternal */
	if (p_this->state == E_TUNER_CONF_STATE_REFERENCED_EXISTS)
	{
		stat = UpdateInternal((CONFLICT *) p_this, XNULL, XTRUE);
		XERR_OK_AB(stat);
	}

	XDEBUG_LOW_REPORT_1(0u, "p_this->state == %d", p_this->state);
	if (p_this->state == E_TUNER_CONF_STATE_REFERENCED_EXISTS)
	{
		*p_is_resolved = XFALSE;
	}
	else
	{
		*p_is_resolved = XTRUE;
	}

	/* Reset the resolution. */
	p_resolution->num_items = 0;

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	EXIT_NON_ENTRANT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Destruct(_in_ CONFLICT *p_conflict)
/*!<
   \Description: Destruction of conflict.
   Implementation of CONFLICT_Destruct. See conflict.h for more details.
   \Parameters:
   \- p_conflict : Pointer to the conflict.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Destruct)

	TUNER_IMM_CONFLICT * p_this = (TUNER_IMM_CONFLICT *) p_conflict;
	XSTATUS			stat = X_OK;
	JOB_PROP_INFO	job_prop_info;

	XDEBUG_LOW_REPORT_2(0u, "Destroy external conf_handle 0x%x internal conf_handle 0x%x", p_conflict->external_handle, p_conflict->internal_handle);

	/* Release the use handles */
	job_prop_info.propType	= E_JOB_PROP_TYPE_INTERNAL;
	job_prop_info.prop		= E_REC_PROP_TUNER_CONF_DATA;

	job_prop_info.propItemHandle	= p_this->conf_info.rec_job_prop_handle[0];
	stat							= JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
	XERR_OK_AB(stat);

	job_prop_info.propItemHandle	= p_this->conf_info.rec_job_prop_handle[1];
	stat							= JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
	XERR_OK_AB(stat);

	/* If the conflict created a dummy job - destory it. */
	if (p_this->conf_info.is_get_conflict_handle)
	{
		XUSHORT loop = 0;

		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			RCM_JOB * p_job;
			XBOOL	is_dummy = XFALSE;

			stat = JOBS_GetJobByHandle(p_this->conf_info.conf_info_monitored_job_set.jobs[loop], &p_job);
			XERR_OK_AB(stat);

			/* Check if live is dummy */
			stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
			XERR_OK_AB(stat);

			if (is_dummy == XTRUE)
			{
				/* In order to avoid calling CM_NOTIFY that will create a new conflict. */
				JOBS_DestroyJob(p_this->conf_info.conf_info_monitored_job_set.jobs[loop]);
				XERR_OK_AB(stat);
			}
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetInfo(_in_ CONFLICT*          p_conflict,
						_out_ CONFLICT_INFO   *p_info)
/*!<
   \Description: Returns the information of the conflict.
                         Implementation of CONFLICT_GetInfo. See conflict.h for more details.
   \Parameters:
   \- p_conflict : Pointer to the conflict object.
   \- p_info : The information of the conflict.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	TUNER_IMM_CONFLICT *p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	/* Set external info, in case that RCM detects the conflict*/
	if (!p_this->conf_info.is_get_conflict_handle)
	{
		p_info->conflict_type = E_XRCM_TYPE_TUNER_IMMEDIATE;
	}
	/* In XRCM_GetConflictHandle context the conflict info was given to RCM as
	   input.*/
	else
	{
		*p_info = p_this->external_info;
	}

	return X_OK;
}

PRVFUNC XSTATUS GetStringInfo(_in_ CONFLICT*    p_conflict,
							  _out_ char                            *p_string_info)
{
	XDEBUG_DEFINE_FUNC(GetStringInfo)

	XSTATUS stat = X_OK;
	TUNER_IMM_CONFLICT *p_this = XNULL;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_string_info);

	p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	sprintf(p_string_info, "id: 0x%lx(TIC) | sollicited: %d | %d cycles", p_conflict->external_handle, (p_this->conf_info.is_get_conflict_handle == XTRUE), (p_conflict->num_of_cycles)++);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetResolutionBuffer(_in_ CONFLICT*       p_conflict,
									_out_ RESOLUTION                              *p_resolution)
/*!<
   \Description: Implementation of CONFLICT_GetResolutionBuffer.
                          See conflict.h for more details.
   \Parameters:
   \- p_conflict : Pointer to the conflict object.
   \- p_resolution : Address of a pointer to the returned resolution.
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetResolutionBuffer)

	XSTATUS stat = X_OK;

	/* index used to iterate over resolutions */
	int					i = 0;

	TUNER_IMM_CONFLICT	*p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		if (p_this->resolutions_buffer[i].is_occupied == XFALSE)
		{
			/* Found a free buffer */
			p_this->resolutions_buffer[i].is_occupied	= XTRUE;
			p_resolution->num_items						= 0;
			p_resolution->jobs_info_arr					= p_this->resolutions_buffer[i].buffer;
			p_resolution->size							= MAX_JOBS_IN_TUNER_IMM_RESOLUTION;
			break;
		}
	}

	/* Assert if no resolution buffer was found. */
	XDEBUG_ASSERT(i < MAX_CONF_SESSIONS);

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsResolved(_in_ CONFLICT*    p_conflict,
						   _out_ XBOOL                                   *p_is_resolved)
/*!<
   Description: Implementation of CONFLICT_IsResolved.
                          See conflict.h for more details.

   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsResolved) TUNER_IMM_CONFLICT * p_this = (TUNER_IMM_CONFLICT *) p_conflict;
	if (p_this->state == E_TUNER_CONF_STATE_REFERENCED_EXISTS)
	{
		*p_is_resolved = XFALSE;
	}
	else
	{
		*p_is_resolved = XTRUE;
	}

	XDEBUG_LOW_REPORT_4(0u, "Conflict external 0x%x internal 0x%x Current state = %d,  *p_is_resolved = %d", p_conflict->external_handle, p_conflict->internal_handle, p_this->state, *p_is_resolved);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QueryInit(_in_ CONFLICT*                p_conflict,
						  _in_ XRCM_QUERY_TYPE type,
						  _in_ XRCM_QUERY_PARAMETERS*   query_parameters,
						  _in_ XRCM_SESSION_HANDLE session_handle,
						  _in_ XRCM_QUERY_HANDLE query_handle)
/*!<
   \Description: Enables the view of the affecting and dependent jobs.
                          The QueryTerm function will release them and the iterator.
                          In case of query about the monitored job, there is a special treatment.
   \Parameters:
   \- p_conflict : Pointer to the conflict.
   \- type :	the type of the query.
   \- session_handle : Handle of the session.
   \- query_handle : Handle of the query.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(QueryInit)

	XSTATUS stat = X_OK;
	XSTATUS						itr_stat	= X_ERROR;
	XSTATUS						ref_stat	= X_ERROR;
	/* OBC reference */
	TUNER_IMM_CONFLICT			*p_this = (TUNER_IMM_CONFLICT *) p_conflict;
	QUERY_INIT_DATA				qdata;
	VIEW_REFERENCE				*p_view_ref = XNULL;
	TUNER_IMM_CONF_VIEW_DATA	data;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) session_handle;

	/* Initialize query data fields with default values that are common to most conflict queries.
	   Specific queries may override these values */
	qdata.set.type		= E_QUERY_SET_TYPE_UNDEF;
	qdata.data_size		= 0;
	qdata.filterFunc	= XNULL;
	qdata.p_data		= XNULL;

	switch (type)
	{
	case E_XRCM_QUERY_TYPE_MONITORING_AFFECTING:
	{
		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		data.prop_handle	= p_this->conf_info.rec_job_prop_handle[p_this->conf_info.current_use_handle];
		data.info_flag		= F_REC_TUNER_IMM_CONF_AFFECTING;

		p_this->conf_info.p_affecting_jobs_view_ref = p_view_ref;
		p_this->conf_info.open_views				|= F_OPEN_VIEW_AFFECTING_JOBS;

		stat = OBC_View_Enable(p_view_ref->view, p_this->conf_info.obc, XNULL, &data);
		XERR_OK_AB(stat);

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);
	}
	break;

	case E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT:
	{
		XRCM_JOB_HANDLE monitored_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		data.prop_handle							= p_this->conf_info.rec_job_prop_handle[p_this->conf_info.current_use_handle];
		data.info_flag								= F_REC_TUNER_IMM_CONF_DEPENDENT;
		p_this->conf_info.p_dependent_jobs_view_ref = p_view_ref;
		p_this->conf_info.open_views				|= F_OPEN_VIEW_DEPENDENT_JOBS;

		stat = OBC_View_Enable(p_view_ref->view, p_this->conf_info.obc, XNULL, &data);
		XERR_OK_AB(stat);

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);

		if (query_parameters != XNULL)
		{
			monitored_job_handle = query_parameters->params.tuner_imm_param.job_handle;
		}

		if (monitored_job_handle != XRCM_JOB_HANDLE_ILLEGAL)
		{
			/* Set the query additional filter */
			qdata.filterFunc	= IsDependantWithMonitoredLive;
			qdata.p_data		= &monitored_job_handle;
			qdata.data_size		= sizeof(monitored_job_handle);
		}
	}
	break;

	case E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS:
	{
		p_this->conf_info.tune_option_jobs.handles_arr	= p_this->conf_info.tune_option_buff;
		p_this->conf_info.tune_option_jobs.size			= 0;
		stat											= GetRecommendedTuneOptions(p_this, &p_this->conf_info.tune_option_jobs);

		/* Set query data */
		qdata.set.type			= E_QUERY_SET_TYPE_LIST;
		qdata.set.src.p_list	= &p_this->conf_info.tune_option_jobs;
	}
	break;

	case E_XRCM_QUERY_TYPE_MONITORING_MONITORED:
	{
		p_this->monitored_query_id = query_handle;
	}
	break;

	case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
	{
		/* The initiating jobs query derived from the affecting jobs,
		   and filters out affecting jobs that are logically holding a tuner.
		   Jobs that are releasing a tuner may be considered as the initiating jobs, for example:
		   |----------- L + R1
		   |---- R2
		   30 seconds before R2 enters body user changes the channel to a 3rd channel.
		   In case of E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD the channel change is successful
		   and R2 is stopped. Immediately after the channel change RCM will notify the EPG of
		   a tuner immediate conflict, while R2 might still be in the middle of releasing
		   its tuner.
		 */
		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		data.prop_handle							= p_this->conf_info.rec_job_prop_handle[p_this->conf_info.current_use_handle];
		data.info_flag								= F_REC_TUNER_IMM_CONF_AFFECTING;
		p_this->conf_info.p_affecting_jobs_view_ref = p_view_ref;
		p_this->conf_info.open_views				|= F_OPEN_VIEW_AFFECTING_JOBS;

		stat = OBC_View_Enable(p_view_ref->view, p_this->conf_info.obc, XNULL, &data);
		XERR_OK_AB(stat);

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);

		/* Set the query additional filter */
		qdata.filterFunc = IsNotLogicallyHoldingTuner;
	}
	break;

	case E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE:
	{
		XRCM_JOB_HANDLE monitored_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_RECORDINGS_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		p_this->conf_info.p_active_recordings_view_ref	= p_view_ref;
		p_this->conf_info.open_views					|= F_OPEN_VIEW_ACTIVE_RECORDINGS;

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);

		if (query_parameters != XNULL)
		{
			monitored_job_handle = query_parameters->params.tuner_imm_param.job_handle;
		}
		else
		{
			if (p_this->conf_info.conf_info_monitored_job_set.num_jobs > 0)
			{
				monitored_job_handle = p_this->conf_info.conf_info_monitored_job_set.jobs[0];
			}
		}

		if (monitored_job_handle != XRCM_JOB_HANDLE_ILLEGAL)
		{
			/* Set the query additional filter */
			qdata.filterFunc	= IsActiveRecSharingWithMonitoredLive;
			qdata.p_data		= &monitored_job_handle;
			qdata.data_size		= sizeof(monitored_job_handle);
		}
	}
	break;

	default:
		XDEBUG_ASSERT_ZERO("Illegal query type");
	}

	/* Set the fields of qdata */
	if (type != E_XRCM_QUERY_TYPE_MONITORING_MONITORED)
	{
		/* Assert query data is valid */
		XDEBUG_ASSERT(qdata.set.type != E_QUERY_SET_TYPE_UNDEF);

		/* Set new data */
		stat = QUERY_SetData(query_handle, &qdata);
		XERR_AB(stat == X_OK);
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QueryTerm(_in_ CONFLICT*          p_conflict,
						  _in_ XRCM_QUERY_HANDLE query_handle)
/*!<
   \Description: Terminates a query. Releases the iterator, disables the view
                          and releases the view reference.
   \Parameters:
   \- p_conflict : Pointer to the conflict.
   \- query_handle : Handle of the query.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(QueryTerm)

	XSTATUS stat = X_OK;

	TUNER_IMM_CONFLICT *p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	/* Closed query's data */
	QUERY_INIT_DATA query_data;
	XULONG			invert_flag = 0;
	VIEW_REFERENCE	*p_view_ref = XNULL;
	OBC_VIEW		view		= XNULL;

	/* If the query is about the monitored job, the termination is simple.*/
	if (query_handle == p_this->monitored_query_id)
	{
		p_this->monitored_query_id = XRCM_QUERY_HANDLE_ILLEGAL;
		return X_OK;
	}
	/* Close query iterator */
	stat = QUERY_GetData(query_handle, &query_data);
	XERR_AB(stat == X_OK);

	if (query_data.set.type == E_QUERY_SET_TYPE_ITR)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Iterator 0x%x", query_data.set.src.itr);

		/* Release the iterator that was opened in QueryInit function. */
		stat = OBC_View_ReleaseIterator(query_data.set.src.itr);
		XERR_AB(stat == X_OK);

		/* Find which view and view reference should be released.

		   IMPORTANT: The code is incompatible with opening queries concurrently.
		   There's no indication which views were opened for the query.
		   Closing the query closes the first open view it finds.

		 */
		if (p_this->conf_info.open_views & F_OPEN_VIEW_AFFECTING_JOBS)
		{
			p_view_ref	= p_this->conf_info.p_affecting_jobs_view_ref;
			view		= p_this->conf_info.p_affecting_jobs_view_ref->view;
			invert_flag = (XULONG) ~F_OPEN_VIEW_AFFECTING_JOBS;
		}
		else if (p_this->conf_info.open_views & F_OPEN_VIEW_DEPENDENT_JOBS)
		{
			p_view_ref	= p_this->conf_info.p_dependent_jobs_view_ref;
			view		= p_this->conf_info.p_dependent_jobs_view_ref->view;
			invert_flag = (XULONG) ~F_OPEN_VIEW_DEPENDENT_JOBS;
		}
		else if (p_this->conf_info.open_views & F_OPEN_VIEW_ACTIVE_RECORDINGS)
		{
			p_view_ref	= p_this->conf_info.p_active_recordings_view_ref;
			invert_flag = (XULONG) ~F_OPEN_VIEW_ACTIVE_RECORDINGS;
		}

		/* Disable the view if it is not NULL.
		   The "sharing with live" view is a shared view and should not be disabled,
		   in which case 'view' field will be null */
		if (view != NULL)
		{
			stat = OBC_View_Disable(view);
			XERR_OK_AB(stat);
		}

		/* Turn off the bit that indicates that a view is opened. */
		if (invert_flag != 0)
		{
			p_this->conf_info.open_views &= invert_flag;
		}

		/* Release the view reference. */
		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TICF_QueryGetNextJobs(_in_ CONFLICT*             p_conflict,
									  _in_ XRCM_SESSION_HANDLE session_handle,
									  _in_ XRCM_QUERY_HANDLE query_handle,
									  _in_out_ XRCM_JOB_SET                    *p_jobs)
/*!<
   \Description: Gets the next jobs in the query. If the query is
                   E_XRCM_QUERY_TYPE_MONITORING_MONITORED then the required job is the monitored
                   job that is saved in the conflict data.
                   Otherwise CONF_COMMON_QueryGetNextJobs function is called.
   \Parameters:
   \- p_conflict : Pointer to the conflict.
   \- session_handle : Handle of the session.
   \- query_handle : Handle of the query.
   \- p_jobs : Set of jobs that relevant to the query.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TICF_QueryGetNextJobs)

	XSTATUS stat = X_OK;
	TUNER_IMM_CONFLICT	*p_this = (TUNER_IMM_CONFLICT *) p_conflict;
	XUSHORT				loop;

	XDEBUG_ASSERT(p_conflict);

	if (p_this->monitored_query_id == query_handle)
	{
		XDEBUG_ASSERT(p_jobs);
		XDEBUG_ASSERT(p_jobs->p_jobs);
		XDEBUG_ASSERT(p_jobs->max_jobs > 0);

		p_jobs->is_all			= XTRUE;
		p_jobs->actual_num_jobs = 0;

		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			p_jobs->p_jobs[loop] = p_this->conf_info.conf_info_monitored_job_set.jobs[loop];
			p_jobs->actual_num_jobs++;
		}
	}
	else
	{
		stat = CONF_COMMON_QueryGetNextJobs(p_conflict, session_handle, query_handle, p_jobs);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ReleaseResolutionBuffer(_in_ CONFLICT*    p_conflict,
										_in_ RESOLUTION                              *p_resolution)
/*!<
   \Description: Implementation of CONFLICT_ReleaseResolutionBuffer.
                         See conflict.h for more details.
   \Parameters:
   \- p_conflict : The conflict that supplied the resolution buffer
   \- p_resolution : The resolution buffer to release.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ReleaseResolutionBuffer)

	int i = 0;                                         /* Index for iterating over resolutions buffer */

	TUNER_IMM_CONFLICT *p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		/* This is based on comparing pointers. */
		if (p_this->resolutions_buffer[i].buffer == p_resolution->jobs_info_arr)
		{
			/* Mark the buffer as free. */
			p_this->resolutions_buffer[i].is_occupied = XFALSE;
			break;
		}
	}
	/* Check that a buffer was de-allocated successfully */
	XDEBUG_ASSERT(i < MAX_CONF_SESSIONS);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ReleaseHandle(_in_ CONFLICT*    p_conflict,
							  _in_ XCLIENT_ID client,
							  _out_ XBOOL           *p_unregister)
/*!<
   \Description: Implementation of CONFLICT_Release. See conflict.h for more
   details.
   \Parameters:
   \- p_conflict :
   \- client :
   \- p_unregister :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ReleaseHandle)

	XSTATUS stat = X_OK;
	TUNER_IMM_CONFLICT		*p_this = (TUNER_IMM_CONFLICT *) p_conflict;
	E_TUNER_CONF_ACTION		action;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	live_prop_val;
	XUSHORT					loop = 0;
	XRCM_JOB_HANDLE			job_handle;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) client;

	/* Safe init. */
	*p_unregister = XTRUE;

	XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
	p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_RELEASE_HANDLE, &action);
	XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

	/* Only if we are not in xRCM_GetConflicthandle context, reprotect and unboost is relevant*/
	if ((action == E_TUNER_CONF_ACTION_UNBOOST_REPROTECT_MONITORED) && (XFALSE == p_this->conf_info.is_get_conflict_handle))
	{
		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			job_handle = p_this->conf_info.conf_info_monitored_job_set.jobs[loop];

			/* Check if monitored job still exists */
			stat = JOBS_GetJobByHandle(job_handle, &p_job);

			if (stat == X_OK)
			{
				/* Unboosting the monitored job*/
				XDEBUG_LOW_REPORT_1(0u, "Unboosting and reprotecting monitored job 0x%lx", job_handle);
				stat = UpdateJobBoolProp(job_handle, E_LIVE_PROP_IS_BOOSTED, XFALSE);
				XERR_OK_AB(stat);

				/* Reprotect live job only if it is not terminated */
				stat = JOB_GetProp(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &live_prop_val);
				XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx is terminated == %d", job_handle, live_prop_val.value.boolVal);
				XERR_AB(stat == X_OK);

				/* Only if the live is not terminated reprotect it. */
				if (XFALSE == live_prop_val.value.boolVal)
				{
					XDEBUG_LOW_REPORT_1(0u, "Reprotecting monitored job 0x%lx", job_handle);
					stat = UpdateJobBoolProp(job_handle, E_LIVE_PROP_IS_PROTECTED, XTRUE);
					XERR_OK_AB(stat);
				}
			}
			else if (stat == XSTATUS_OK_NO_SUCH_JOB)
			{
				XDEBUG_LOW_REPORT_1(0u, "Monitored job 0x%lx does not exist any more", job_handle);
				stat = X_OK;
			}
			else
			{
				/* This is unexpexted error */
				XERR_OK_AB(stat);
			}
		}
	}

	/* Keep the conflict registered if the viewer pressed backup in order to resolve
	   the conflict.*/
	if (p_this->state == E_TUNER_CONF_STATE_MONITORED)
	{
		if (XTRUE == p_this->conf_info.is_get_conflict_handle)
		{
			XDEBUG_LOW_REPORT_1(0u, "Release conflict 0x%x created in XRCM_GetConflictHandle context", p_conflict->external_handle);
			XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
			p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED, &action);
			XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
		}
		else
		{
			*p_unregister = XFALSE;
			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "conf_handle = 0x%x is still registered in CM because monitored live was canceled", p_conflict->external_handle);
		}
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "conf_handle 0x%x is released", p_conflict->external_handle);

	XDEBUG_LOW_REPORT_3(0u, "Conflict handle external 0x%x internal 0x%x is released, *p_unregister = %d", p_conflict->external_handle, p_conflict->internal_handle, *p_unregister);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsOpen(_in_ CONFLICT*    p_conflict,
					   _out_ XBOOL           *p_is_open)
/*!<
   \Description: Implementation of CONFLICT_IsOpen. See conflict.h for more
                        details. See also description of is_open in tuner_imm_conf.h
   \Parameters:
   \- p_conflict :
   \- p_is_open :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsOpen)

	TUNER_IMM_CONFLICT * p_this = (TUNER_IMM_CONFLICT *) p_conflict;

	if (p_this->state == E_TUNER_CONF_STATE_TERMINATED)
	{
		*p_is_open = XFALSE;
	}
	else
	{
		*p_is_open = XTRUE;
	}
	XDEBUG_LOW_REPORT_4(0u, "Conflict external 0x%x internal 0x%x Current state = %d, *p_is_open = %d", p_conflict->external_handle, p_conflict->internal_handle, p_this->state, *p_is_open);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Update(_in_ CONFLICT*                p_conflict,
					   _in_ EXTENDED_CONFLICT_INFO  *p_info)
/*!<
   \Description: Implementation of CONFLICT_Update. See conflict.h for more
                          details.
   \Parameters:
   \- p_conflict :
   \- p_info :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	return UpdateInternal(p_conflict, p_info, XFALSE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TestResolution(_in_ CONFLICT*             p_conflict,
							   _in_ XRCM_SESSION_HANDLE session_handle,
							   _out_ XBOOL                                   *p_is_resolved)
/*!<
   \Description: Implementation of CONFLICT_TestResolution. See conflict.h for
                          more details.
   \Parameters:
   \- p_conflict :
   \- session_handle :
   \- p_is_resolved :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TestResolution)
	/* Next 3 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_conflict;
	rcm_un_used_var 	= (XULONG) session_handle;
	
	XDEBUG_LOW_REPORT_0(0u,"TestResolution is not supported in tuner immediate conflict. Blindly returning Success");
	*p_is_resolved = XTRUE;
			
	return X_OK;
}

/*****************************************************************************/
/*							Auxiliaries functions.							*/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UpdateInternal(_in_ CONFLICT*                p_conflict,
							   _in_ EXTENDED_CONFLICT_INFO  *p_info,
							   _in_ XBOOL suppress_msg)
/*!<
   \Description: Checks if there is a change in the affecting/dependent jobs
                          of the conflict.
                          Messages about updated or resolved conflict are sent according to suppress_msg
                          value.
   \Parameters:
   \- p_conflict : Pointer to the conflict.
   \- p_info : In Update context - Information about the conflict.
                          In CommmitExternalResolution context - XNULL.
   \- suppress_msg : If true, then no messages(CONFLICT_UPDATED or RESOLVED)
                                  will be sent to the EPG, otherwise messages will be sent to the EPG if
                                  needed.
   \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateInternal)

	XSTATUS stat = X_OK;

	TUNER_IMM_CONFLICT	*p_this					= (TUNER_IMM_CONFLICT *) p_conflict;
	XBOOL				is_conflicted			= XFALSE;
	XBOOL				affecting_view_changed	= XFALSE;
	XBOOL				dependent_view_changed	= XFALSE;
	XNOTIFY_TYPE		notify_type				= E_XNOTIFY_TYPE_EXTERNAL_FIRST;
	/* True if EPG should be notified.*/
	XBOOL				notification_required = XFALSE;
	/* True if the conflict was created inXRCM_GetConflictHandle context.*/
	XBOOL				dummy_is_needed = XFALSE;

	/* Handles to distributed property E_REC_PROP_TUNER_CONF_DATA.*/
	int current_use_handle	= 0;
	int other_use_handle	= 0;

	/* Used to create view over current state of affecting/dependent jobs.*/
	TUNER_IMM_CONF_VIEW_DATA	data_1;
	/* Used to create view over updated state of affecting/dependent jobs.*/
	TUNER_IMM_CONF_VIEW_DATA	data_2;

	/* Used for compareVIews function. */
	RCM_VIEW_ID			views_list[2];
	void				*p_view_data_1[2];
	void				*p_view_data_2[2];

	XBOOL				is_update_relevant = XTRUE;
	/* If live does not hold a tuner or destroyed live is not relevant */
	XBOOL				is_live_still_relevant	= XTRUE;
	XBOOL				cc_same_service			= XFALSE;

	XSTATUS				disable_disk_stat	= X_ERROR;
	E_TUNER_CONF_ACTION action				= E_TUNER_CONF_ACTION_UNDEF;
	XUSHORT				loop				= 0;

	if ((p_this->state == E_TUNER_CONF_STATE_UNDEF) || (p_this->state == E_TUNER_CONF_STATE_REFERENCED_RESOLVED) || (p_this->state == E_TUNER_CONF_STATE_TERMINATED))
	{
		XDEBUG_LOW_REPORT_3(0u, "UpdateInternal is not relevant for conflict handle external 0x%x internal 0x%x State = %d", p_conflict->external_handle, p_conflict->internal_handle, p_this->state);
		return X_OK;
	}

	if (p_info != XNULL)
	{
		XDEBUG_LOW_REPORT_1(0u, "The cause for the update is 0x%x", p_info->coordinator_info.cause);

		stat = IsUpdateDue2ChannleChangeOnSameService(p_this->conf_info.conf_info_monitored_job_set.jobs[0], p_info, &cc_same_service);
		XERR_OK_AB(stat);
		if ((!p_this->conf_info.is_get_conflict_handle) && (cc_same_service == XTRUE))
		{
			stat = UpdateConflictWithNewLiveOnSameService(p_this->conf_info.conf_info_monitored_job_set.jobs[0], p_info->coordinator_info.job_handle);
			XERR_OK_AB(stat);

			/* Set the new live as the monitor-live-job of this open conflict */
			p_this->conf_info.conf_info_monitored_job_set.jobs[0] = p_info->coordinator_info.job_handle;

			XDEBUG_LOW_REPORT_2(0u,
								"Channel change conflict replace monitored job is replaced by a new live on same service. monitored job =  0x%lx new live = 0x%lx",
								p_this->conf_info.conf_info_monitored_job_set.jobs[0],
								p_info->coordinator_info.job_handle);

			/* There is no need to continue with the update */
			is_update_relevant = XFALSE;
		}           /* is same service. */
		            /* if it is not channel change on same service*/
		else
		{
			stat = IsUpdateRelevant(p_this, p_info, &is_update_relevant);
			XERR_OK_AB(stat);

			stat = IsLiveStillRelevant(p_this, &is_live_still_relevant);
			XERR_OK_AB(stat);
		}
	}    /* p_info != XNULL.*/

	if (is_live_still_relevant == XFALSE)
	{
		XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
		p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_LIVE_TERM, &action);
		XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

		if (action == E_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION)
		{
			XDEBUG_LOW_REPORT_0(0u, "Sending resolve notification");
		
			stat = NotifyEpg(p_this, E_XRCM_NOTIFY_CONFLICT_RESOLVED);
			XERR_OK_AB(stat);
		}
		else
		{
			XDEBUG_ASSERT(action == E_TUNER_CONF_ACTION_UNDEF);
		}
	}

	/* If the update is not relevant for this conflict or live is no relevant any more*/
	if ((!is_update_relevant) || (is_live_still_relevant == XFALSE))
	{
		XDEBUG_LOW_REPORT_3(0u,
							"Conflict external handle 0x%x internal handle 0x%x isn't updated %s",
							p_conflict->external_handle,
							p_conflict->internal_handle,
							((is_live_still_relevant == XTRUE) ? "Update is not relevant" : "monitored job is not relevant"));

		return X_OK;
	}

	current_use_handle	= p_this->conf_info.current_use_handle;
	other_use_handle	= (current_use_handle + 1) % 2;

	/* Set p_this to use the other_handle in the FF algorithm */
	p_this->conf_info.current_use_handle = other_use_handle;

	/* Check if the dummy job is relevant for FF algorithm.*/
	if (p_this->conf_info.is_get_conflict_handle)
	{
		dummy_is_needed = XTRUE;
	}

	disable_disk_stat = DISK_EnableBlindAssignment();

	XDEBUG_ASSERT(FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING));

	/* The FF algorithm will update the affecting/dependent views if needed.*/
	stat = RunFastForwardAlgorithm(p_this, dummy_is_needed, FF_TIME_PERIOD + FF_MARGIN, &is_conflicted);
	XERR_OK_AB(stat);

	if (disable_disk_stat == X_OK)
	{
		DISK_DisableBlindAssignment();
	}

	/* If FF algorithm didn't find a conflict. */
	if (XFALSE == is_conflicted)
	{
		XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
		p_this->state = CalculateNewState(p_this, E_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED, &action);
		XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

		if (action == E_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB)
		{
			for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
			{
				stat = UpdateJobBoolProp(p_this->conf_info.conf_info_monitored_job_set.jobs[loop], E_LIVE_PROP_IS_PROTECTED, XTRUE);
				XDEBUG_LOW_REPORT_1(0u, "Reprotect monitored job 0x%lx", p_this->conf_info.conf_info_monitored_job_set.jobs[loop]);
			}
		}
		else if (action == E_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED)
		{
			XDEBUG_LOW_REPORT_0(0u, "Sending resolve notification");
			notify_type				= E_XRCM_NOTIFY_CONFLICT_RESOLVED;
			notification_required	= XTRUE;

			for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
			{
				/* Unboosting the monitored job*/
				XDEBUG_LOW_REPORT_1(0u, "Unboosting and reprotecting monitored job 0x%lx", p_this->conf_info.conf_info_monitored_job_set.jobs[loop]);
				stat = UpdateJobBoolProp(p_this->conf_info.conf_info_monitored_job_set.jobs[loop], E_LIVE_PROP_IS_BOOSTED, XFALSE);
				XERR_OK_AB(stat);

				stat = UpdateJobBoolProp(p_this->conf_info.conf_info_monitored_job_set.jobs[loop], E_LIVE_PROP_IS_PROTECTED, XTRUE);
				XERR_OK_AB(stat);
			}
		}
		else
		{
			XDEBUG_ASSERT_ZERO("CONFLICT SITUATION ENDED must cause an action");
		}
	}
	else  /* conflict still exists */
	{
		XDEBUG_LOW_REPORT_0(0u, "There is still a conflict with monitored jobs");

		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			XDEBUG_LOW_REPORT_1(0u, "[0x%lx ]", p_this->conf_info.conf_info_monitored_job_set.jobs[loop]);
		}

		/**** initializations for both affecting and dependent views ****/
		views_list[0]	= E_RCM_DEFAULT_VIEW_ID;
		views_list[1]	= E_RCM_VIEW_TIC_JOBS_VIEW_ID;

		p_view_data_1[0]	= XNULL;
		data_1.prop_handle	= p_this->conf_info.rec_job_prop_handle[current_use_handle];
		p_view_data_1[1]	= &data_1;

		p_view_data_2[0]	= XNULL;
		data_2.prop_handle	= p_this->conf_info.rec_job_prop_handle[other_use_handle];
		p_view_data_2[1]	= &data_2;

		/**** Check if affecting view had been changed. ****/
		data_1.info_flag	= F_REC_TUNER_IMM_CONF_AFFECTING;
		data_2.info_flag	= F_REC_TUNER_IMM_CONF_AFFECTING;

		stat = CompareViews(views_list, p_view_data_1, 2, views_list, p_view_data_2, 2, &affecting_view_changed);
		XERR_OK_AB(stat);

		/**** Check if dependent view had been changed. ****/
		data_1.info_flag	= F_REC_TUNER_IMM_CONF_DEPENDENT;
		data_2.info_flag	= F_REC_TUNER_IMM_CONF_DEPENDENT;

		stat = CompareViews(views_list, p_view_data_1, 2, views_list, p_view_data_2, 2, &dependent_view_changed);
		XERR_OK_AB(stat);

		if (affecting_view_changed || dependent_view_changed)
		{
			XDEBUG_LOW_REPORT_2(0u, "affecting - %s dependent - %s", affecting_view_changed ? "changed" : "no change", dependent_view_changed ? "changed" : "no change");

			/* dependent jobs or/and affecting view are updated */
			notify_type				= E_XRCM_NOTIFY_CONFLICT_UPDATED;
			notification_required	= XTRUE;
		}
	}    /* conflict still exists */

	if (notification_required && !suppress_msg)
	{
		stat = NotifyEpg(p_this, notify_type);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsUpdateRelevant(_in_ TUNER_IMM_CONFLICT*      p_this,
								 _in_ EXTENDED_CONFLICT_INFO  *p_info,
								 _out_ XBOOL                                   *p_is_relevant)
/*!<
   \Description: Checks if the conflict should be updated or not.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_info : Information about the conflict.
   \- p_is_relevant : True if the conflict should be updated, false otherwise.
        \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsUpdateRelevant)

	XSTATUS stat = X_OK;

	/* True if FF is active. */
	XBOOL	ff_is_active = XFALSE;

	int		update_idx = 0;

	/* Ensure that the p_info is not null. */
	XDEBUG_ASSERT(p_info != XNULL);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) p_this;

	/* Safe init */
	*p_is_relevant = XTRUE;

	/* Check if FF is active. */
	ff_is_active = FF_IsFastForwardActive();

	if (ff_is_active == XTRUE)
	{
		*p_is_relevant = XFALSE;
	}

	if (p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_JOBS_UPDATE)
	{
		for (update_idx = 0; update_idx < p_info->jobs_info.p_update_session->actual_size; ++update_idx)
		{
			if (p_info->jobs_info.p_update_session->update[update_idx].effect != E_JOB_PRIORTY_EFFECT_UNCHANGED)
			{
				break;
			}
		}
		/* If all update effects are E_JOB_PRIORTY_EFFECT_UNCHANGED then
		   there is no need to continue processing this function.*/
		if (update_idx == p_info->jobs_info.p_update_session->actual_size)
		{
			/* if no interesting update ignore update */
			*p_is_relevant = XFALSE;
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsLiveStillRelevant(_in_ TUNER_IMM_CONFLICT*   p_this,
									_out_ XBOOL                                   *p_is_live_still_relevant)

/*!<
   \Description: Checks if the conflict is resolved, according to the given
   input.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_is_live_still_relevant : XFALSE if live does not hold a tuner
          (only if we are not in XRCM_GetConflictHandle context) or destroyed,
          otherwise XTRUE.
   \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsLiveStillRelevant)

	XSTATUS stat = X_OK;

	/* Indicates whether the monitored job holds a tuner. */
	XBOOL			is_holding = XFALSE;

	RCM_JOB			*p_job;
	XUSHORT			loop = 0;
	XRCM_JOB_HANDLE job_handle;
	MONITORED_JOB_SET	destroyed_monitored_job_set;

	*p_is_live_still_relevant = XTRUE;

    destroyed_monitored_job_set.num_jobs = 0;

	for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
	{
		job_handle = p_this->conf_info.conf_info_monitored_job_set.jobs[loop];

		stat = JOBS_GetJobByHandle(job_handle, &p_job);

     	if (stat == XSTATUS_OK_NO_SUCH_JOB)
		{
			XDEBUG_LOW_REPORT_1(0u, "job 0x%lx does not exists any more", job_handle);
			*p_is_live_still_relevant	= XFALSE;
			stat						= X_OK;
            destroyed_monitored_job_set.jobs[destroyed_monitored_job_set.num_jobs] = job_handle;
            destroyed_monitored_job_set.num_jobs++;
		}
        else
        {
         	XERR_OK_AB(stat);
        }
	}
    /*remove the destroyed monitored jobs from the set so that the destroyed jobs will not
    be accessed in future*/
   	for (loop = 0; loop < destroyed_monitored_job_set.num_jobs; loop++)
    {
        CutJobFromMonitoredJobSet(&p_this->conf_info.conf_info_monitored_job_set, destroyed_monitored_job_set.jobs[loop]);                
  	}


	if (!p_this->conf_info.is_get_conflict_handle && (*p_is_live_still_relevant == XTRUE))
	{
		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			job_handle = p_this->conf_info.conf_info_monitored_job_set.jobs[loop];

			stat = IsTunerLogicallyHolding(job_handle, &is_holding);
			XERR_OK_AB(stat);

			/* If the monitored job doesn't hold a tuner logically - the conflict is resolved. */
			if (!is_holding)
			{
				XDEBUG_LOW_REPORT_1(0u, "monitored job 0x%lx doesn't hold a tuner any more", job_handle);
				*p_is_live_still_relevant = XFALSE;
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CompareViews(_in_ RCM_VIEW_ID view_id_list_1[],
							 _in_ void                           *p_data_list_1[],
							 _in_ int size_1,
							 _in_ RCM_VIEW_ID view_id_list_2[],
							 _in_ void                           *p_data_list_2[],
							 _in_ int size_2,
							 _out_ XBOOL                           *p_is_different)
/*!<
   \Description: Extracts two views and check if both contain the same jobs.
   \Parameters:
   \- view_id_list_1 : Contains ids of the default view and the view to be
                                                compared.
   \- p_data_list_1 : Data for both views in view_id_list_1.
   \- size_1 : The size of the view_id_list_1 list.
   \- view_id_list_2 : Contains ids of the default view and the other view
                                                 to be compared.
   \- p_data_list_2 : Data for both views in view_id_list_2.
   \- size_2 : The size of the view_id_list_2 list.
   \- p_is_different : True if the two given views are different, otherwise
                                                false.
        \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareViews)

	XSTATUS stat = X_OK;
	XRCM_JOB_SET	job_set_1;
	XRCM_JOB_HANDLE job_arr_1[MAX_AFFECTING_JOBS_IN_VIEW];
	XRCM_JOB_SET	job_set_2;
	XRCM_JOB_HANDLE job_arr_2[MAX_AFFECTING_JOBS_IN_VIEW];
	int				i = 0;

	/* Safe init */
	*p_is_different = XFALSE;

	job_set_1.actual_num_jobs	= 0;
	job_set_1.max_jobs			= MAX_AFFECTING_JOBS_IN_VIEW;
	job_set_1.p_jobs			= job_arr_1;

	job_set_2.actual_num_jobs	= 0;
	job_set_2.max_jobs			= MAX_AFFECTING_JOBS_IN_VIEW;
	job_set_2.p_jobs			= job_arr_2;

	stat = ExtractChainToSet(view_id_list_1, p_data_list_1, size_1, &job_set_1);
	XERR_OK_AB(stat);

	stat = ExtractChainToSet(view_id_list_2, p_data_list_2, size_2, &job_set_2);
	XERR_OK_AB(stat);

	/* If the sizes of the lists are different then they are not equal*/
	if (job_set_1.actual_num_jobs != job_set_2.actual_num_jobs)
	{
		*p_is_different = XTRUE;
		return X_OK;
	}
	/* lists have same size, and are sorted with same comparator, thus all jobs
	   have to be in the same place in both lists.*/
	for (i = 0; i < job_set_1.actual_num_jobs; ++i)
	{
		if (job_set_1.p_jobs[i] != job_set_2.p_jobs[i])
		{
			XDEBUG_LOW_REPORT_1(0u, "Job number 0x%lx doesn't appear in its original place in the new view ", job_set_1.p_jobs[i]);
			*p_is_different = XTRUE;
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FindAndResolveImmediateConflicts(_in_ TUNER_IMM_CONFLICT*               p_this,
												 _in_out_ CONFLICT_CONSTRUCTION_INFO         *p_info)
/*!<
   \Description: Checks if there an immediate conflict in the system and
                                resolves it.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_info : Information of the conflict.
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FindAndResolveImmediateConflicts)

	XSTATUS stat = X_OK;

	stat = CheckImmediateConflicts(p_this, XFALSE, p_info, &RM_ResolutionSet);
	XERR_OK_AB(stat);

	/* If the resolution-set is not empty. */
	if (RM_ResolutionSet.num_of_jobs > 0)
	{
		/* Commit the resolution. */
		stat = SetResolution(&RM_ResolutionSet);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetConflictHandle(_in_ TUNER_IMM_CONFLICT*            p_this,
								  _in_ CONFLICT_CONSTRUCTION_INFO          *p_info,
								  _out_ XBOOL                                                   *p_is_conflicted)
/*!<
   \Description: Checks if there is a conflict with a new job that its
                                parameters are defined in p_info.
   \Parameters:
   \= p_this : Pointer to the conflict.
   \- p_info : Information of the conflict.
   \- p_is_conflicted : True if a conflict with the new live job was detected.
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetConflictHandle)

	XSTATUS stat = X_OK;

	/* safe init */
	*p_is_conflicted = XFALSE;

	switch (p_this->external_info.conflict_type)
	{
	case E_XRCM_TYPE_TUNER_IMMEDIATE:
		/* channel change scenario, check conflict on monitored live */
		stat = CheckLiveConflictHandle(p_this, p_info, p_is_conflicted);
		XERR_OK_AB(stat);
		break;
	case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
		/* CQ 92783 - check conflict for child event recording */
		stat = CheckRecordingImmConflict(p_this, p_info, p_is_conflicted);
		XERR_OK_AB(stat);
		break;
	default:
		break;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s %d", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckLiveConflictHandle(_in_ TUNER_IMM_CONFLICT*               p_this,
										_in_out_ CONFLICT_CONSTRUCTION_INFO      *p_info,
										_out_ XBOOL                                                   *p_is_conflicted)
{
	XSTATUS						stat = X_OK;

	static LIVE_CONFLICT_INFO	*p_monitored_params;
	XRCM_JOB_HANDLE				dummy_handle;
	XULONG						strategy;
	XBOOL						is_same_service = XFALSE;

	XDEBUG_DEFINE_FUNC(CheckLiveConflictHandle)
	/* For shorthand */
	p_monitored_params = &p_info->construction_info.external_info.p_info->specific_info.live_info;

	strategy = p_monitored_params->strategy;

	/* Job which is not monitored doesn't create a conflict,
	    also force tune live doesn't return a conflict */
	if ((!(strategy & F_XPVR_LIVE_STRATEGY_MONITOR)) || (strategy & F_XPVR_LIVE_STRATEGY_FORCE_TUNE))
	{
		XDEBUG_HIGH_REPORT_1(0u, "CQ 80932: ignore for force tune? %d", (strategy & F_XPVR_LIVE_STRATEGY_FORCE_TUNE));
		*p_is_conflicted = XFALSE;
		return X_OK;
	}

	stat = GetMonitoredJobsForFF(p_this, &p_monitored_params->dest, &p_this->conf_info.conf_info_monitored_job_set);
	XERR_OK_AB(stat);

	stat = CreateDummyLiveJob(p_monitored_params, &dummy_handle);
	XERR_OK_AB(stat);

	stat = XMW_LOCATOR_Copy(&p_this->conf_info.dummy_job_decoder_id_locator, &p_monitored_params->dest);
	XERR_OK_AB(stat);

	/* Save the handle of the dummy monitored job in the conflict.*/
	/* must be set before CanShareWithCurrentRecording check, so it will be destroyed if also
	 * if there is no conflict (CQ 91295) */
	p_this->conf_info.conf_info_monitored_job_set.jobs[p_this->conf_info.conf_info_monitored_job_set.num_jobs] = dummy_handle;
	p_this->conf_info.conf_info_monitored_job_set.num_jobs++;

	/* Mark the new job as dummy monitored.*/
	stat = UpdateJobBoolProp(dummy_handle, E_LIVE_PROP_DUMMY_MONITORED, XTRUE);
	XERR_OK_AB(stat);

	/* If the STB is recording now the same service as the desired new live,
	   there is no conflict. resolve cq90500*/
#ifndef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
	if (p_info->construction_info.external_info.p_info->conflict_strategy != E_XRCM_STRATEGY_VAL_CHECK_AHEAD_DONT_IGNORE_CONFLICT_WHEN_RECORDING_ON_SAME_SERVICE)
	{
		stat = CanShareWithCurrentRecording(dummy_handle, &p_this->conf_info.conf_info_monitored_job_set, &is_same_service);
		XERR_OK_AB(stat);

		if ( is_same_service == XTRUE )
		{
			return X_OK;
		}
	}
#endif

	XDEBUG_LOW_REPORT_1(0u, "Dummy monitored job 0x%lx should participate in FF algorithm", dummy_handle);

	/* Set NOT_ASSIGNED prop to false so when its clone job (in the child OBC)
	   will be assigned the protected flag won't be set.*/
	stat = UpdateJobBoolProp(dummy_handle, E_LIVE_PROP_NOT_ASSIGNED, XFALSE);
	XERR_OK_AB(stat);

	/* It is not compulsory to set the conflict strategy. The default is to check ahead */
	if (E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD == p_info->construction_info.external_info.p_info->conflict_strategy)
	{
		/* Do not check ahead when performing FF algorithm */
		stat = RunFastForwardAlgorithm(p_this, XTRUE, 0, p_is_conflicted);
		XERR_OK_AB(stat);
	}
	else
	{
		/* Check FF_TIME_PERIOD + FF_MARGIN ahead when performing FF algorithm */
		stat = RunFastForwardAlgorithm(p_this, XTRUE, FF_TIME_PERIOD + FF_MARGIN, p_is_conflicted);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s %d", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}


/*---------------------------------------------------------------------------*\
   Description: This function checks whether a booked recording can receive a
   tuner or whether it creates a conflict with a higher priority jobs.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckRecordingImmConflict(_in_ TUNER_IMM_CONFLICT*            p_this,
										  _in_ CONFLICT_CONSTRUCTION_INFO          *p_info,
										  _out_ XBOOL                                                   *p_is_conflicted)
{
	XDEBUG_DEFINE_FUNC(CheckRecordingImmConflict)

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE					booked_handle;
	XRCM_JOB_HANDLE					cloned_handle;
	EXTENDED_CONFLICT_INFO			extended_info;
	JOB_UPDATE_INFO					updateInfo;
	RCM_ASSIGNMENT_REQUEST_STATUS	assign_result;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) p_this;

	/* find the recording to be checked for tuner */
	stat = RCM_PROJ_FindJobByProgID(p_info->construction_info.external_info.p_info->specific_info.cat_item_info.program_id, &booked_handle);
	XERR_OK_AB(stat);

	if (booked_handle == XRCM_JOB_HANDLE_ILLEGAL)
	{
		/* error, return no conflict */
		XDEBUG_LOW_REPORT_0(0u, "error: booked job not found");
		*p_is_conflicted = XFALSE;
		return X_OK;
	}

	/* set monitored prop */
	XDEBUG_LOW_REPORT_1(0u, "set 0x%lx monitored", booked_handle);
	stat = UpdateJobBoolProp(booked_handle, E_REC_PROP_IS_MONITORED, XTRUE);
	XERR_OK_AB(stat);

	stat = OpenNewContext(E_RCM_VIEW_JOBS_IN_IMM_REC_CONFLICT_ID, (void *) &booked_handle);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobClonedChild(booked_handle, &cloned_handle);
	XERR_OK_AB(stat);

	updateInfo.type										= E_JOB_UPDATE_TYPE_SET_PROPERTY;
	updateInfo.info.prop_info.prop_info.propType		= E_JOB_PROP_TYPE_INTERNAL;
	updateInfo.info.prop_info.prop_info.prop			= E_REC_PROP_RECORD_STATE;
	updateInfo.info.prop_info.prop_info.propItemHandle	= PROP_USE_ILLEGAL;
	updateInfo.info.prop_info.prop_value.dataType		= E_PROP_DATA_TYPE_UCHAR;
	updateInfo.info.prop_info.prop_value.value.ucharVal = E_RECORD_STATE_BODY;

	stat = JOBS_UpdateJob(cloned_handle, &updateInfo, XNULL);
	XERR_OK_GO(stat);

	/* try assigning the cloned job */
	updateInfo.type						= E_JOB_UPDATE_TYPE_EVENT;
	updateInfo.info.event_info.event	= E_JOB_EVENT_ASSIGN_START;
	stat								= JOBS_UpdateJob(cloned_handle, &updateInfo, XNULL);
	XERR_OK_AB(stat);

	stat = RM_AssignJobResources(cloned_handle, &extended_info);
	XERR_OK_AB(stat);
	XDEBUG_LOW_REPORT_1(0u, "result %d", extended_info.rm_info.type);

	updateInfo.info.event_info.event	= E_JOB_EVENT_ASSIGN_END;
	stat								= JOBS_UpdateJob(cloned_handle, &updateInfo, XNULL);
	XERR_OK_AB(stat);

	stat = JOBS_GetAssignmentResult(cloned_handle, &assign_result);
	XERR_OK_AB(stat);
	XDEBUG_LOW_REPORT_1(0u, "assign result %d", assign_result);

	if (extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF)
	{
		/* no conflict */
		*p_is_conflicted = XFALSE;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "requested recording can not win");
		*p_is_conflicted = XTRUE;
	}

	stat = RCM_CONTEXT_Close();
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	/* set monitored prop to false*/
	XDEBUG_LOW_REPORT_1(0u, "set 0x%lx monitored prop XFALSE", booked_handle);
	stat = UpdateJobBoolProp(booked_handle, E_REC_PROP_IS_MONITORED, XFALSE);
	XERR_OK_AB(stat);

	/* init static resolution data */
	RM_ResolutionSet.num_of_jobs = 0;

	XDEBUG_HIGH_REPORT_1(0u, "%s %d", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckImmediateConflicts(_in_ TUNER_IMM_CONFLICT*                  p_this,
										_in_ XBOOL dummy_job_exists,
										_in_out_ CONFLICT_CONSTRUCTION_INFO            *p_info,
										_out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET *p_resolution_set)
/*!<
   \Description: Checks if there is an immediate conflict in the system and
                                defines a resolution for it.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- dummy_job_exists : True if we are in XRCM_GetConflictHandle context.
   \- p_info : Information of the conflict. In case of unsuccessful assign-
                                request, the denied info is updated.
   \- p_is_imm_conf : True if an immediate conflict was found.
   \- p_is_job_conflicted : True if the conflict involves a protected-
                                                        monitored job.
   \- p_resolution_set : Set of resolutions for the conflict that was found..
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckImmediateConflicts)

	XSTATUS stat = X_OK;

	/* Sets that wrap arrays */
	XRCM_JOB_SET	participating_set;
	XRCM_JOB_SET	possible_losers_set;

	void			*p_view_data;

	/* Job accessor and data to use when conflict cause is a live job that
	   fails to assign resources */
	int						i					= 0;
	RCM_JOB					*p_job_in_assign	= XNULL;
	RCM_JOB					*p_temp_job			= XNULL;
	RCM_JOB_TYPE			temp_job_type		= E_RCM_JOB_TYPE_UNDEF;
	XRCM_JOB_HANDLE			job_parent			= XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE			new_live			= XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE			cloned_new_live		= XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE			old_live			= XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_new_live_holding = XFALSE;
	XBOOL					ignore_resolution	= XFALSE;
	RCM_JOB_PROPERTY_VALUE	live_prop_val;
	E_RCM_LIVEJOB_TYPE		live_type = E_RCM_LIVEJOB_TYPE_UNDEF;

	ENTER_NON_ENTRANT;

	/* return value init */
	p_resolution_set->num_of_jobs = 0;

	/* Initialize sets */
	participating_set.p_jobs			= participating_arr;
	participating_set.max_jobs			= MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT;
	participating_set.actual_num_jobs	= 0;

	possible_losers_set.p_jobs			= possible_losers_arr;
	possible_losers_set.max_jobs		= MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;
	possible_losers_set.actual_num_jobs = 0;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_1(0u, "opening immediate context [IMM_%d]", IMMsessionID);
#endif

	/* Set the view data. */
	p_view_data = &dummy_job_exists;
	/* Open a new context for simulation. */
	stat = OpenNewContext(E_RCM_VIEW_PARTICPATING_JOBS_IN_IMM_TUNER_CONFLICT_VIEW_ID, p_view_data);
	XERR_OK_AB(stat);

	stat = GetAlgorithmSets(p_this, &participating_set, &possible_losers_set);
	XERR_OK_AB(stat);

	/* If there is more than one live job in the participating set, mark the
	   old live as degraded. This may happen only if the conflict was created
	   because the new live failed to assign resources. */
	if (IsLiveAssign(p_this))
	{
		for (i = 0; i < participating_set.actual_num_jobs; ++i)
		{
			stat = JOBS_GetClonedJobParent(participating_set.p_jobs[i], &job_parent);
			XERR_OK_AB(stat);

			if (job_parent != p_this->conf_info.job_in_assign)
			{
				stat = JOBS_GetJobByHandle(job_parent, &p_temp_job);
				XERR_OK_AB(stat);

				stat = JOB_GetType(p_temp_job, &temp_job_type);
				XERR_OK_AB(stat);

				if (E_RCM_JOB_TYPE_LIVE == temp_job_type)
				{
					XBOOL is_same_dest = XTRUE;

					JOBS_IsSameAssociatedDisplay(p_this->conf_info.job_in_assign, job_parent, &is_same_dest);

					if (is_same_dest == XTRUE)
					{
						/* This must be the old (cloned) live. Set it as degraded
						   for the algorithm run. */
						stat = JOBS_GetJobByHandle(participating_set.p_jobs[i], &p_temp_job);
						XERR_OK_AB(stat);

						stat = JOB_SetPropBool(p_temp_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, XTRUE);
						XERR_OK_AB(stat);

						new_live	= p_this->conf_info.job_in_assign;
						old_live	= job_parent;
						XDEBUG_LOW_REPORT_1(0u, "Set (cloned) old live 0x%lx as degraded", participating_set.p_jobs[i]);
						break;
					}
					else if (XFALSE == FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_SINGLE_EPG))
					{
						/* Set old live as degraded only if on same display as new live */
						continue;
					}
				}   /* if --> Found old live */
			}       /* if --> Different job than job in failed assign request */
		}           /* for --> over participating set. */
	}               /* if (IsLiveAssign(p_this) ) */

	stat = TunerImmAlgorithm(p_this, &participating_set, &possible_losers_set, p_info, p_resolution_set);
	XERR_OK_AB(stat);

	if (XRCM_JOB_HANDLE_ILLEGAL != new_live)
	{
		/* Failed assignment of new live context. Check if new live won a tuner
		   in the oonflict by checking its clone (the "real" live job's assignment
		        is changed only after committing the resolution */
		stat = JOBS_GetJobClonedChild(new_live, &cloned_new_live);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(XRCM_JOB_HANDLE_ILLEGAL != cloned_new_live);

		stat = IsTunerLogicallyHolding(cloned_new_live, &is_new_live_holding);
		XERR_OK_AB(stat);

		if (XFALSE == is_new_live_holding)
		{
			stat = JOBS_GetJobByHandle(p_this->conf_info.job_in_assign, &p_job_in_assign);
			XERR_OK_AB(stat);

			/* Get the new live job's priority */
			stat = JOB_GetProp(p_job_in_assign, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &live_prop_val);
			XERR_OK_AB(stat);

			if (live_prop_val.value.ulongVal > E_JOB_PRIORITY_EPG_SCREENS)
			{
				/* Live job on live viewing failed - reset the resolution so that
				        old live job is not affected */
				p_resolution_set->num_of_jobs	= 0;
				ignore_resolution				= XTRUE;
			}
			else
			{
				/* CQ100604
				   New live failed and is deferred.
				   Check if old live lost in the conflict and replace instruction
				        which is currently REPLACE_LIVE with END_LIVE */
				for (i = 0; i < p_resolution_set->num_of_jobs; ++i)
				{
					if (p_resolution_set->jobs_resolutions[i].instruction.job == old_live)
					{
						/* Replace instruction for live job to END_LIVE.
						   Ignore F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH so old live
						   is actually stopped (assuming snatching is allowed once
						        a new live is in play. */
						stat = RESOLVE_INSTRUCT_BuildStopLiveInstruction(old_live, E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC, XTRUE /* force_snatch */, &(p_resolution_set->jobs_resolutions[i]));
						XERR_OK_AB(stat);
						XDEBUG_LOW_REPORT_1(0u, "replacing instruction for live 0x%lx", old_live);
						break;
					}
				}   /* for */
			}       /* else */
		}           /* New live failed to assign resources despite the conflict */

		if (XFALSE == ignore_resolution)
		{
			/* Set the "real" old live as degraded */
			stat = JOBS_GetJobByHandle(old_live, &p_temp_job);
			/*in case of only single live in the system there is no old live */
			if (stat == X_OK)
			{
				stat = JOB_SetPropBool(p_temp_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, XTRUE);
				XDEBUG_LOW_REPORT_1(0u, "Set (real) old live 0x%lx as degraded", old_live);
			}
			else if (stat == XSTATUS_OK_NO_SUCH_JOB)
			{
				XDEBUG_WARNING_0(0u, "There is no old live, in assign live context");
			}
			else             /* other values make assert */
			{
				XERR_OK_AB(stat);
			}
		}   /* New live succeeded in assigning resources */
	}       /* new_live is valid --> Conflict reason is failed assignment to live */

	/* Close child context */
	stat = RCM_CONTEXT_Close();
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_1(0u, "closing immediate context [IMM_%d]", IMMsessionID);
#endif
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	++IMMsessionID;
#endif

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	EXIT_NON_ENTRANT;

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerImmAlgorithm(_in_ TUNER_IMM_CONFLICT*                  p_this,
								  _in_ XRCM_JOB_SET                                            *p_participating_set,
								  _in_ XRCM_JOB_SET                                            *p_possible_losers_set,
								  _in_out_ CONFLICT_CONSTRUCTION_INFO                      *p_conf_info,
								  _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set)
/*!<
   \Description: Implements the tuner immediate algorithm. Checks if there is an
   immediate tuner conflict and supplies a resolution for it.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_participating_set : Jobs that are participating in the conflict.
   \- p_possible_losers_set : Jobs that may lose their resources in the conflict.
   \- p_conf_info : Information about the conflict. If the function is called in
   a failure assign-request, the function add relevant information.
   \- p_resolution_set : A list of jobs and their resolutions.
   its resolution.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TunerImmAlgorithm)

	XSTATUS stat = X_OK;

	/* A job that tries to run as part of the algorithm */
	XRCM_JOB_HANDLE requesting_job;
	XRCM_JOB_HANDLE requesting_job_parent;

	XBOOL			is_tuner_holder = XFALSE;

	/* Set of jobs that lose their resources in due to the conflict. */
	XRCM_JOB_SET losers_set;

	/* Loop variables */
	int i	= 0;
	int j	= 0;

	/* Array of jobs that might be preempted to allow requesting job to run */
	XRCM_JOB_HANDLE conflict_losers_arr[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];

    RCM_JOB_TYPE            requesting_job_type = E_RCM_JOB_TYPE_UNDEF;
    RCM_JOB                 *p_temp_job;

	ENTER_NON_ENTRANT;

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
	/* Sort possible losers */
    stat = AP_SortJobs(p_possible_losers_set);
	XERR_AB(stat == X_OK);

	/* Sort participating jobs */
    stat = AP_SortJobs(p_participating_set);
	XERR_AB(stat == X_OK);
#else
	/* Sort possible losers */
	stat = SortJobs(p_possible_losers_set);
	XERR_AB(stat == X_OK);

	/* Sort participating jobs */
	stat = SortJobs(p_participating_set);
	XERR_AB(stat == X_OK);

#endif

	DumpSortedSet(p_participating_set, (XUCHAR *) "participating");
	DumpSortedSet(p_possible_losers_set, (XUCHAR *) "possible losers");

	losers_set.p_jobs	= conflict_losers_arr;
	losers_set.max_jobs = MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;

   	/* Run tuner immediate conflict algorithm */
    for (i = 0; i < p_participating_set->actual_num_jobs; ++i)
	{
		losers_set.actual_num_jobs	= 0;
		requesting_job				= p_participating_set->p_jobs[i];

		/* Remove possible losers with priority > requesting job's priority */
		stat = RefinePossibleLosers(requesting_job, p_possible_losers_set);
		XERR_OK_AB(stat);

        stat = JOBS_GetJobByHandle(requesting_job, &p_temp_job);
        XERR_OK_AB(stat);
        
        stat = JOB_GetType(p_temp_job, &requesting_job_type);
        XERR_OK_AB(stat);

		/* Try to run job */
		stat = RunJob(p_this, p_possible_losers_set, requesting_job, &losers_set, p_resolution_set);
		XERR_OK_AB(stat);

		/* Set denied assignment information. */
		if ((p_this->conf_info.tuner_denied || IsChannelChange(p_this)) && p_conf_info->construction_info.p_internal_info->p_fail_reason)
		{
			stat = JOBS_GetClonedJobParent(requesting_job, &requesting_job_parent);
			XERR_OK_AB(stat);

			if (p_conf_info->construction_info.p_internal_info->coordinator_info.job_handle == requesting_job_parent)
			{
				/* Check if it has a tuner now (either assigned or pending).
				        If not, fill up the reason for the failure to assign */
				stat = IsTunerLogicallyHolding(requesting_job, &is_tuner_holder);
				XERR_OK_AB(stat);
				if (!is_tuner_holder)
				{
					if (IsChannelChange(p_this))
					{
						XDEBUG_WARNING_1(0u, "job 0x%lx failed to replace current live", requesting_job_parent);
					}

					stat = HandleDeniedAssignment(p_conf_info->construction_info.p_internal_info->p_fail_reason);
					XERR_OK_AB(stat);
				}
			}
		}

		/* Remove losers from participating jobs list and possible losers list. */
		for (j = 0; j < losers_set.actual_num_jobs; ++j)
		{
			/* Assumption: Jobs that have lost resources cannot regain them */
			CutJob(p_participating_set, losers_set.p_jobs[j]);

			CutJob(p_possible_losers_set, losers_set.p_jobs[j]);
		}
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	EXIT_NON_ENTRANT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetResolution(_in_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*   p_resolution_set)
/*!<
   \Description: Commits resolution for each job in the resulotion_set and
   completes the resolution.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_resolution_set : Pointer to the resolution set.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SetResolution)

	XSTATUS stat = X_OK;
	XSTATUS			blind_assign_stat	= X_OK;
	int				i					= 0;
	JOB_UPDATE_INFO update_info;
	RCM_JOB_TYPE	job_type	= E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB			*p_job		= XNULL;

	for (i = 0; i < p_resolution_set->num_of_jobs; ++i)
	{
		/* Commit each resolution.*/
		stat = RM_CommitResolution(&p_resolution_set->jobs_resolutions[i]);
		XERR_OK_AB(stat);

		stat = JOBS_GetJobByHandle(p_resolution_set->jobs_resolutions[i].instruction.job, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		/* Loser love job has some special updates. */
		if (job_type == E_RCM_JOB_TYPE_LIVE)
		{
			/* If the live is a conflict loser. */
			if ((p_resolution_set->jobs_resolutions[i].commit_options & F_RM_COMMIT_RESOLUTION_FLAGS_CONFLICT_WINNER) == 0)
			{
				/* set loser flag on job */
				update_info.type									= E_JOB_UPDATE_TYPE_SET_PROPERTY;
				update_info.info.prop_info.prop_info.propType		= E_JOB_PROP_TYPE_INTERNAL;
				update_info.info.prop_info.prop_info.prop			= E_LIVE_PROP_IS_CONF_LOSER;
				update_info.info.prop_info.prop_value.dataType		= E_PROP_DATA_TYPE_BOOL;
				update_info.info.prop_info.prop_value.value.boolVal = XTRUE;

				stat = JOBS_UpdateJob(p_resolution_set->jobs_resolutions[i].instruction.job, &update_info, XNULL);
				XERR_OK_AB(stat);
			}   /* if is it a loser job. */
		}       /* if is it a live job */
	}           /* for loop */
	     /*Complete the resolution. RM_CompleteResolution refers to the job's client
	        that is existed in the resolution buffer.
	        (The client is the client of the original job) */
	     /* Disable blind assignment as RM_CompleteResolution checks
	        assignment feasibility before sending retry notifications */
	blind_assign_stat = DISK_DisableBlindAssignment();

	stat = RM_CompleteResolution();
	XERR_OK_AB(stat);

	if (blind_assign_stat == X_OK)
	{
		/* Reinstate blind assignment if it was previously set */
		blind_assign_stat	= DISK_EnableBlindAssignment();
		stat				= blind_assign_stat;
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SortJobs(_in_out_ XRCM_JOB_SET*  p_job_set)
/*!<
   \Description: Sorts given job set according to Tuner Conflict rules.
   Sort is in an descending order.
   \Parameters:
   \- p_job_set : Job set to sort.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SortJobs)

	XDEBUG_ASSERT(p_job_set->actual_num_jobs >= 0);

	qsort(p_job_set->p_jobs, p_job_set->actual_num_jobs, sizeof(XRCM_JOB_HANDLE), Comparator);
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int Comparator(_in_ const void*  p_lhs_elem,
					   _in_ const void                              *p_rhs_elem)
/*!<
   \Description: Comparator wrapper used by qsort
   \Parameters:
   \- p_lhs_elem : See qsort
   \- p_rhs_elem : See qsort
   \Returns: result > 0 is p_lhs_elem is bigger then p_rhs_elem
   result < 0 if p_rhs_elem is bigger then p_lhs_elem
   result == 0 if p_rhs_elem == p_lhs_elem.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Comparator) XSTATUS stat = X_OK;

	RCM_JOB			*p_lhs_job		= XNULL;
	RCM_JOB			*p_rhs_job		= XNULL;
	XRCM_JOB_HANDLE *p_lhs_handle	= (XRCM_JOB_HANDLE *) p_lhs_elem;
	XRCM_JOB_HANDLE *p_rhs_handle	= (XRCM_JOB_HANDLE *) p_rhs_elem;

	int				result = 0;

	stat = JOBS_GetJobByHandle(*p_lhs_handle, &p_lhs_job);
	XDEBUG_ASSERT(stat == X_OK);
	stat = JOBS_GetJobByHandle(*p_rhs_handle, &p_rhs_job);
	XDEBUG_ASSERT(stat == X_OK);

	stat = CP_CompareJobs(p_lhs_job, p_rhs_job, E_CP_COMPARISON_TYPE_TUNER_IMM, &result);
	XDEBUG_ASSERT(stat == X_OK);

	USE_STAT(stat)     /* avoid warning in non-debug version */

	/* Reverse result sign for Descending order sort */
	return(result * -1);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CutJob(_in_out_ XRCM_JOB_SET*  p_jobs_set,
					_in_ XRCM_JOB_HANDLE job_to_cut)
/*!<
   \Description: Removes a job from an array of jobs. If job is not contained in
   array it is considered an error. If job is found, then array is
   defragmented. Updates the number of actual jobs in the set.
   \Parameters:
   \- jobs_set : The set of jobs from which job is cut. The number of jobs
   in the set is decreased by 1.
   \- job_to_cut : The job handle to remove from the array.
   \Returns: void.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CutJob)
	/* Denote whether job to cut is in set */
	XBOOL is_job_in_set = XFALSE;

	/* Loop variable */
	int i = 0;

	for (i = 0; i < p_jobs_set->actual_num_jobs; ++i)
	{
		if (p_jobs_set->p_jobs[i] == job_to_cut)
		{
			is_job_in_set = XTRUE;

			/* Defragment array */
			while (i < (p_jobs_set->actual_num_jobs - 1))
			{
				p_jobs_set->p_jobs[i] = p_jobs_set->p_jobs[i + 1];
				++i;
			}
			break;
		}
	}

	if (is_job_in_set)
	{
		/* Update set size */
		(p_jobs_set->actual_num_jobs)--;
	}
	else
	{
		XDEBUG_WARNING_1(0u, "Job 0x%lx not found in set", job_to_cut);
	}

	return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void CutJobFromMonitoredJobSet(_in_out_ MONITORED_JOB_SET*  p_jobs_set,
					_in_ XRCM_JOB_HANDLE job_to_cut)
/*!<
   \Description: Removes a job from an array of jobs. If job is not contained in
   array it is considered an error. If job is found, then array is
   defragmented. Updates the number of actual jobs in the set.
   \Parameters:
   \- jobs_set : The set of jobs from which job is cut. The number of jobs
   in the set is decreased by 1.
   \- job_to_cut : The job handle to remove from the array.
   \Returns: void.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CutJobFromMonitoredJobSet)
	/* Denote whether job to cut is in set */
	XBOOL is_job_in_set = XFALSE;

	/* Loop variable */
	int i = 0;

	for (i = 0; i < p_jobs_set->num_jobs; ++i)
	{
		if (p_jobs_set->jobs[i] == job_to_cut)
		{
			is_job_in_set = XTRUE;

			/* Defragment array */
			while (i < (p_jobs_set->num_jobs - 1))
			{
				p_jobs_set->jobs[i] = p_jobs_set->jobs[i + 1];
				++i;
			}
			break;
		}
	}

	if (is_job_in_set)
	{
		/* Update set size */
		(p_jobs_set->num_jobs)--;
	}
	else
	{
		XDEBUG_WARNING_1(0u, "Job 0x%lx not found in set", job_to_cut);
	}

	return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RunJob(_in_ TUNER_IMM_CONFLICT*                  p_this,
					   _in_ XRCM_JOB_SET                                            *p_possible_losers_set,
					   _in_ XRCM_JOB_HANDLE requesting_job,
					   _out_ XRCM_JOB_SET                                            *p_losers_set,
					   _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set)
/*!<
   \Description: Tries to run a given job on expense of other jobs, if needed.
   Uses an algorithm that simulates the release of resources by logically
   holding jobs in favor of the requesting job. Lower priority jobs are
   denoted	as releasing before higher priority ones. The simulation is done
   using a new context.
   \Parameters:
   \- p_this : The Tuner Immediate Conflict object
   \- p_possible_losers_set : The set of jobs that might lose their resources
   in order to allow requesting job to run.
   \- requesting_job : The job that is trying to run.
   \- p_assign_result : True if the requesting_job was assigned, otherwise false.
   \- p_losers_set : list of job-handles that lost their tuners.
   \- p_resolution_set : Jobs that their assignments were changed as a
   result of the conflict.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RunJob) XSTATUS stat = X_OK;

	/* LSB bit matches possible loser with lowest priority.
	   1 denotes job retains its resources in simulation
	   0 denotes job forfeits its resources in simulation */
	int bitmap = 0;

	/* Extended conflict info */
	EXTENDED_CONFLICT_INFO extended_info;

	/* Initialize return value */
	p_losers_set->actual_num_jobs = 0;

	/* Initial bitmap (all 1's) - no jobs are revoked. */
	for (bitmap = (1 << p_possible_losers_set->actual_num_jobs) - 1; bitmap >= 0; --bitmap)
	{
		stat = RevokeResourcesAccordingToBitmap(bitmap, p_possible_losers_set, p_losers_set);
		XERR_OK_AB(stat);

		/* Try to assign requesting job */
		stat = RM_AssignJobResources(requesting_job, &extended_info);
		XERR_AB(stat == X_OK);

		if (extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF)
		{
			XBOOL is_channel_change = IsChannelChange(p_this);

			XDEBUG_HIGH_REPORT_1(0u, "Assignment succeeded on hex bitmap 0x%x", bitmap);

			/* Check if it is a channel change conflict. */
			stat = HandleConflictWinner(p_this, requesting_job, is_channel_change, p_resolution_set);
			XERR_OK_AB(stat);

			stat = HandleConflictLosers(p_this, is_channel_change, p_losers_set, p_resolution_set);
			XERR_OK_AB(stat);

			break;
		}         /* if (extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF) */

		/* Reset simulation environment for next bitmap env */
		stat = ResetSimulationEnv(p_losers_set);
		XERR_OK_AB(stat);

		/* set no losers left */
		p_losers_set->actual_num_jobs = 0;
	}     /* for */

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetPossibleLosersInImmConflict(_out_ XRCM_JOB_SET*  p_job_set)
/*!<
   \Description: Gets jobs that are possible to lose their resources in immediate
   conflict. These jobs are jobs that currently hold tuners.
   \Parameters:
   \- p_job_set : The set of possible loser jobs.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetPossibleLosersInImmConflict) XSTATUS stat = X_OK;

	RCM_ASSOCIATE_WITH_RESOURCE_DATA data;

	/* views chain variables */
	RCM_VIEW_ID ids_list[]		= { E_RCM_DEFAULT_VIEW_ID, E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID };
	void		*p_views_data[] = { XNULL, XNULL };

	/* Set more details to data in order to extract the logically holding jobs
	   of tuners. */
	data.resource_id.host_id		= RCM_HOST_ID_ILLEGAL;
	data.resource_id.instance_id	= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	data.resource_id.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;
	data.num_of_uses				= 2;
	data.use_type					= E_RCM_USE_TYPE_TUNER_TRIVIAL;
	data.use_states[0]				= E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	data.use_states[1]				= E_RCM_USE_ASSIGNMENT_STATE_PENDING;
	data.num_of_types				= 0;

	p_views_data[1] = &data;

	/* Get logically holding jobs */
	stat = ExtractChainToSet(ids_list, p_views_data, 2, p_job_set);
	XERR_AB(stat == X_OK);

	XDEBUG_HIGH_REPORT_1(0u, "Returned %d logically holding jobs", p_job_set->actual_num_jobs);

	XDEBUG_ASSERT(p_job_set->actual_num_jobs >= 0);

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ExtractChainToSet(_in_ RCM_VIEW_ID views_id_list[],
								  _in_ void                            *views_data_list[],
								  _in_ int chain_size,
								  _in_out_ XRCM_JOB_SET            *p_set)
/*!<
   \Description: Extracts the contents of the last view in the chain into
   given jobs set.
   \Parameters:
   \- view_id : Id of the view to extract from.
   \- view_data : Data that required for filtering the view.
   \- chain_size : Size of the chain.
   \- p_set : Set of handles from iterator
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtractViewToSet)

	XSTATUS stat = X_OK;
	int tail_max_jobs = 0;

	XDEBUG_ASSERT(views_id_list);
	XDEBUG_ASSERT(views_data_list);
	XDEBUG_ASSERT(chain_size > 0);

	/* getting the views contents */
	stat = VIEWS_MANAGER_GetViewsChainContents(chain_size, views_id_list, views_data_list, XFALSE, p_set->max_jobs, p_set->p_jobs, &p_set->actual_num_jobs, &tail_max_jobs);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(p_set->actual_num_jobs >= 0);
	XDEBUG_ASSERT(tail_max_jobs <= p_set->max_jobs);

	XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RefinePossibleLosers(_in_ XRCM_JOB_HANDLE job,
									 _in_out_ XRCM_JOB_SET                            *p_set)
/*!<
   \Description: Removes jobs from set with priority >= requesting job's priority.
   Assumes set is sorted according to Immediate-Tuner-Conflict rules.
   Removed jobs are assumed in simulation and are denoted that simulation ended.
   \Parameters:
   \- requesting_job : Reference job
   \- p_set : Set of jobs
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RefinePossibleLosers) XSTATUS stat = X_OK;
	int		comparison_result = 0;

	RCM_JOB *p_reference_job	= XNULL;
	RCM_JOB *p_temp_job			= XNULL;

	XDEBUG_HIGH_REPORT_1(0u, "Reference job handle 0x%lx", job);

	/* Get job object */
	stat = JOBS_GetJobByHandle(job, &p_reference_job);
	XERR_AB(stat == X_OK);

	/* exit loop when no more jobs or by break */
	while (p_set->actual_num_jobs > 0)
	{
		if (job != p_set->p_jobs[0])
		{
			stat = JOBS_GetJobByHandle(p_set->p_jobs[0], &p_temp_job);
			XERR_AB(stat == X_OK);
			XDEBUG_HIGH_REPORT_1(0u, "Next possible loser 0x%lx", p_set->p_jobs[0]);

			stat = CP_CompareJobs(p_reference_job, p_temp_job, E_CP_COMPARISON_TYPE_TUNER_IMM, &comparison_result);
			XERR_OK_AB(stat);
		}
		if (comparison_result > 0)
		{
			/* Left hand side is greater than job in current index. The set is
			   sorted in decreasing order so we break when finding the first
			        matching job. */
			XDEBUG_HIGH_REPORT_0(0u, "break");
			break;
		}

		/* Job is of greater or equal priority to reference job,
		        as a result actual_num_jobs will be reduced by one */
		CutJob(p_set, p_set->p_jobs[0]);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RevokeResources(_in_ XRCM_JOB_HANDLE job)
/*!<
   \Description: Denote job as if all of its resources were freed.
   Resources of holding jobs are denoted as "releasing",
   Resources of pending jobs are denoted as "none".
   \Parameters:
   \- job : Job that resources are set as free.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RevokeResources) XSTATUS stat = X_OK;

	int i = 0;                                                                 /* Loop variable */

	/* Denote whether fixed portion of a resource assignment
	   should be revoked */
	XBOOL			fix_needed = XFALSE;

	RCM_JOB			*p_job = XNULL;                                 /* Job object */

	RCM_JOB_TYPE	job_type;                                       /* Revoked job's type */

	/* Job's resources */
	RCM_RESOURCE_USES_ASSIGNMENT_SET assignment_set;

	/* General variables used to retrieve information on jobs */
	RCM_JOB_PROPERTY_VALUE job_prop_val;

	/* Get job object from handle */
	stat = JOBS_GetJobByHandle(job, &p_job);
	XERR_AB(stat == X_OK);

	/* Get job's type */
	stat = JOB_GetType(p_job, &job_type);
	XERR_AB(stat == X_OK);

	/* if this is a recording job, getting its record state */
	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		/* Get job recording state */
		stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &job_prop_val);
		XDEBUG_HIGH_REPORT_2(0u, "Job 0x%lx Record state %d", job, job_prop_val.value.ucharVal);
		XERR_AB(stat == X_OK);

		if (job_prop_val.value.ucharVal == E_RECORD_STATE_BODY)
		{
			fix_needed = XTRUE;
		}
	}

	/* In order to revoke job's resources we declare an assignment update */
	stat = JOB_BeginAssignmentUpdate(p_job);
	XERR_AB(stat == X_OK);

	/* Get resources currently held by job */
	stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
	XERR_AB(stat == X_OK);
	XDEBUG_HIGH_REPORT_2(0u, "job handle %d num resources in assignment %d", job, assignment_set.num_assignments);

	stat = RESOURCES_SET_ReleaseAllAssignment(&assignment_set);
	XERR_OK_AB(stat);

	if (fix_needed == XTRUE)
	{
		stat = RESOURCES_SET_RestoreResourceUse(F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_SPACE, &assignment_set);
		XERR_OK_AB(stat);
	}

	for (i = 0; i < assignment_set.num_assignments; ++i)
	{
		if (assignment_set.resource_assignments[i].num_uses > 0)
		{
			stat = JOB_SetResourceAssignment(p_job, &(assignment_set.resource_assignments[i]));
		}

		XERR_OK_AB(stat);
	}

	stat = JOB_EndAssignmentUpdate(p_job);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RevokeResourcesAccordingToBitmap(_in_ int bitmap,
												 _in_ XRCM_JOB_SET                            *p_jobs_set,
												 _out_ XRCM_JOB_SET                            *p_losers_set)
/*!<
   \Description: Revoke resources from jobs_set according to bitmap
   LSB bit of bitmap matches possible loser with lowest priority.
   1 denotes job retains its resources in simulation,
   0 denotes job forfeits its resources in simulation.
   Assumes bitmap matches in size to p_jobs_set and that
   p_jobs_set is already sorted according to Tuner Immediate
   rules.
   \Parameters:
   \- bitmap : Bitmap according to which resources are revoked.
   \- p_jobs_set : Jobs' set that contains jobs that are revoked according
   to bitmap.
   \- p_losers_set : Set of jobs that their resources were revoked.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RevokeResourcesAccordingToBitmap)

	XSTATUS stat = X_OK;

	int i = 0;                 /* Loop variable */

	int num_jobs = p_jobs_set->actual_num_jobs;

	/* Reset p_losers_set. */
	p_losers_set->actual_num_jobs = 0;

	/* Assert correct size of bitmap */
	XDEBUG_ASSERT((((1 << num_jobs) - 1) >= bitmap) && (bitmap >= 0));

	for (i = 0; i < num_jobs; ++i)
	{
		/* Revoke resources according to bitmap */
		if ((bitmap & 1) == 0)
		{
			XDEBUG_LOW_REPORT_1(0u, "Revoking resources from job 0x%lx ", p_jobs_set->p_jobs[num_jobs - i - 1]);

			stat = RevokeResources(p_jobs_set->p_jobs[num_jobs - i - 1]);
			XERR_AB(stat == X_OK);

			XDEBUG_ASSERT(p_losers_set->actual_num_jobs < p_losers_set->max_jobs);

			/* Update the set of the losers jobs. */
			p_losers_set->p_jobs[p_losers_set->actual_num_jobs] = p_jobs_set->p_jobs[num_jobs - i - 1];
			/* Increase the actual number of losers. */
			++(p_losers_set->actual_num_jobs);
		}
		/*  Right shift to check next job */
		bitmap = bitmap >> 1;
	}     /* for */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HandleConflictWinner(_in_ TUNER_IMM_CONFLICT*                  p_this,
									 _in_ XRCM_JOB_HANDLE requesting_job,
									 _in_ XBOOL is_channel_change,
									 _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set)
/*!<
   \Description: Builds an instruction denoting requesting_job as conflict
   winner. The assumption is that this function is called only in simulation
   mode - i.e. in a new (child) context. The instruction for the winning job
   is built for the corresponding job in the parent context.

   \Parameters:
   \- p_this : Pointer to the conflict.
   \- requesting_job : The job that is trying to run.
   \- is_channel_change : XTRUE if the function is called in channel change
   context, XFALSE otherwise.
   \- p_resolution_set : The function adds a resolution for the winning job
   into the resolution set.

        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HandleConflictWinner)

	XSTATUS stat = X_OK;

	/* Auxiliary pointer for accessing job objects */
	RCM_JOB *p_winning_job = XNULL;

	/* The corresponding job of the winner job in the parent context.*/
	XRCM_JOB_HANDLE						parent_job = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB								*p_parent;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	parent_assignment;

	/* The resources assigned to the winning job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET winning_job_assignment;

	/* The job's assignment configuration id */
	JR_CONFIG_REQUIREMENT_ID config_id = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;

	/* The information for committing the resolution through RM */
	RM_COMMIT_RESOLUTION_JOB_INFO	*p_resolution_info;

	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource = XNULL;

	RCM_JOB_TYPE					job_type = E_RCM_JOB_TYPE_UNDEF;

	/* Indicates whether the winning job is in assign process.*/
	XBOOL is_in_assign = XFALSE;

	XDEBUG_ASSERT(p_resolution_set->num_of_jobs < MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT);

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) is_channel_change;

	/* For shorthand.  */
	p_resolution_info = &p_resolution_set->jobs_resolutions[p_resolution_set->num_of_jobs];

	/* init of instruction */
	p_resolution_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* Initialize object */
	winning_job_assignment.num_assignments = 0;

	/* Get the job object */
	stat = JOBS_GetJobByHandle(requesting_job, &p_winning_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_winning_job, &job_type);
	XERR_OK_AB(stat);

	/* Get the job's new assignment */
	stat = JOB_GetCurrentAssignment(p_winning_job, &winning_job_assignment);
	XERR_OK_AB(stat);

	/* Get the job's active configuration id that matches the new assignment */
	stat = JOB_GetActiveConfigurationId(p_winning_job, &config_id);
	XERR_OK_AB(stat);

	/* The instruction is built for the corresponding job in the parent context.*/
	stat = JOBS_GetClonedJobParent(requesting_job, &parent_job);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobByHandle(parent_job, &p_parent);
	XERR_OK_AB(stat);

	stat = JOB_GetCurrentAssignment(p_parent, &parent_assignment);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_FindResource(&parent_assignment, &any_tuner_id, &p_resource);
	XERR_OK_AB(stat);

	if ((!p_resource) || (p_resource->use_assignments[0].state == E_INTERNAL_RESOURCE_USE_STATE_REQUIRED))
	{
		/* A resolution is set only for winner without previous relation to
		   a tuner. If job already has tuner in PENDING then retry is to be sent only
		   as result of release, under the responsibility of the RM. If the job
		        holds the tuner in ASSIGN, no resolution is needed. */
		if (parent_job == p_this->conf_info.job_in_assign)
		{
			is_in_assign = XTRUE;
		}

		/* Denote assigned job as conflict winner */
		stat = RESOLVE_INSTRUCT_BuildWinInstruction(parent_job, is_in_assign, &winning_job_assignment, config_id, p_resolution_info);
		XERR_AB(stat == X_OK);

		p_resolution_set->num_of_jobs++;
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Winner resolution for 0x%lx is ignored", parent_job);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HandleConflictLosers(_in_ TUNER_IMM_CONFLICT*                     p_this,
									 _in_ XBOOL is_channel_change,
									 _in_ XRCM_JOB_SET                                            *p_losers_set,
									 _in_out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET       *p_resolution_set)
/*!<
   \Description: Builds an instructions for the jobs that lost their resources
   due to the conflict. The assumption is that this function is called
   only in simulation mode - i.e. in a new (child) context.
   The instruction for the loser job is built for the corresponding job in
   the parent context.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- is_channel_change: True upon calling this function in channel change
   context.
   \- p_losers_set : Set of losers jobs.
   \- p_resolution_set : The function adds resolutions for the loser jobs
   into the resolution set.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HandleConflictLosers)

	XSTATUS stat = X_OK;

	/* The corresponding job of the loser job in the parent context.*/
	XRCM_JOB_HANDLE parent_handle = XRCM_JOB_HANDLE_ILLEGAL;

	int				i = 0;                                                     /* Loop variable */

	/* Auxiliary pointer for retrieving job objects */
	RCM_JOB *p_temp_job = XNULL;

	/* The information for committing the resolution through RM */
	RM_COMMIT_RESOLUTION_JOB_INFO	*p_resolution_info;

	RCM_JOB_TYPE					job_type = E_RCM_JOB_TYPE_UNDEF;

	/* Variables for extracting the jobs that hold tuners.*/
	int				num_of_holders = 0;
	XRCM_JOB_HANDLE tuner_holders[RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS];

	/* Indicates whether the instruction is valid. */
	XBOOL				is_valid	= XFALSE;
	XBOOL				isBeyond	= XFALSE;

	RCM_CONFLICT_TYPE	conf_type = E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL;

	stat = GetDeniedInfoJobs(tuner_holders, &num_of_holders);
	XERR_OK_AB(stat);

	ConvertHandlesToParentHandles(tuner_holders, num_of_holders);

	/* Denote revoked jobs as conflict losers */
	for (i = 0; i < p_losers_set->actual_num_jobs; ++i)
	{
		/* Ensure that size of resolution is legal. */
		XDEBUG_ASSERT(p_resolution_set->num_of_jobs < MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT);

		/* For shorthand. */
		p_resolution_info = &p_resolution_set->jobs_resolutions[p_resolution_set->num_of_jobs];
		++(p_resolution_set->num_of_jobs);

		stat = JOBS_GetClonedJobParent(p_losers_set->p_jobs[i], &parent_handle);
		XERR_OK_AB(stat);

		stat = JOBS_GetJobByHandle(p_losers_set->p_jobs[i], &p_temp_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_temp_job, &job_type);
		XERR_OK_AB(stat);

		switch (job_type)
		{
		case E_RCM_JOB_TYPE_RECORDING:
			{
			RCM_JOB_FAIL_REASON		fail_reason = E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC;

			/* set the correct conflcit type. */
			if (p_this->conf_info.same_service_with_live)
			{
				stat = IsBeyondNominalEndTime(p_temp_job, &isBeyond);
				XERR_OK_AB(stat);
				XDEBUG_LOW_REPORT_0(0u, "reason == E_TUNER_IMM_CONFLICT_REASON_ASSIGN_B2B_SAME_SERVICE_WITH_LIVE");
				if (isBeyond == XFALSE)
				{
					XDEBUG_LOW_REPORT_0(0u, "isBeyond == XFALSE");
					conf_type = E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_B2B_SAME_SERVICE_WITH_LIVE;
				}
			}

#ifdef XTVSER_FEATURE_CSER_ENABLE
			{
				RCM_JOB_PROPERTY_VALUE	prop_val;
				RCM_JOB			*p_job;

				stat = JOBS_GetJobByHandle(parent_handle, &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
				XERR_OK_AB(stat);

				if((prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0)
				{
					//fail_reason = E_RCM_JOB_FAIL_REASON_TIC_CANCELLED_WITH_CSER;
				}
			}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
			/*The Instruction is built for the job in the parent context. */
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(parent_handle,
																		fail_reason,
																		tuner_holders,
																		num_of_holders,
																		conf_type,
																		p_resolution_info,
																		&is_valid);
			XDEBUG_ASSERT(is_valid == XTRUE);
			XERR_OK_AB(stat);
		}
			break;

		case E_RCM_JOB_TYPE_LIVE:
			if (is_channel_change)
			{
				stat = RESOLVE_INSTRUCT_BuildChannelChangeInstruction(parent_handle,
																		E_RCM_JOB_FAIL_REASON_REPLACE_LIVE,
																		p_resolution_info);
				XERR_OK_AB(stat);
			}
			else
			{
				stat = RESOLVE_INSTRUCT_BuildStopLiveInstruction(parent_handle,
																E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
																XFALSE /* force_snatch */,
																p_resolution_info);
				XERR_OK_AB(stat);
			}

			break;

		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			stat = RESOLVE_INSTRUCT_BuildStopRBInstruction(parent_handle,
															E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
															p_resolution_info);
			XERR_OK_AB(stat);
			break;

		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			stat = RESOLVE_INSTRUCT_BuildStopDAInstruction(parent_handle,
																		E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
																		p_resolution_info);
			XERR_OK_AB(stat);
			break;

		default:
			XDEBUG_ASSERT_ZERO("not expected");
		}
	}     /* for */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResetSimulationEnv(_in_ XRCM_JOB_SET *p_jobs_set)
/*!<
   \Description: Rollback simulation for all jobs in p_jobs_set. The rollback
   is done by getting the information from the original job (in the parent context)
   and set it to the corresponding job in the current context.
   \Parameters:
   \- p_jobs_set : Set of jobs to be rolled back.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ResetSimulationEnv)

	XSTATUS stat = X_OK;

	int i = 0;                         /* Loop variable */

	for (i = 0; i < p_jobs_set->actual_num_jobs; ++i)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Reset job number 0x%lx ", p_jobs_set->p_jobs[i]);
		stat = RCM_CONTEXT_ResetJob(p_jobs_set->p_jobs[i]);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HandleDeniedAssignment(_out_ RCM_JOB_FAIL_REASON_INFO*  p_info)
/*!<
   \Description: Updates denied info of a failed assignment due to a tuner
   immediate conflict.
   \Parameters:
   \- p_info : Information about the conflict.
   \Returns: X_OK or ERROR
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HandleDeniedAssignment)

	XSTATUS stat = X_OK;
	XRCM_JOB_SET			jobs_with_tuner;
	int						i;
	RCM_JOB					*p_job;
	RCM_JOB_TYPE			job_type;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	XRCM_JOB_HANDLE			TunerHolders[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];

	jobs_with_tuner.p_jobs			= TunerHolders;
	jobs_with_tuner.max_jobs		= MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;
	jobs_with_tuner.actual_num_jobs = 0;

	p_info->reason		= E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC;
	p_info->num_jobs	= 0;

	/* Get all recording jobs that logically hold tuners and the live job that
	   holds tuner.*/
	stat = GetPossibleLosersInImmConflict(&jobs_with_tuner);
	XERR_OK_AB(stat);

	ConvertHandlesToParentHandles(jobs_with_tuner.p_jobs, jobs_with_tuner.actual_num_jobs);

	for (i = 0; i < jobs_with_tuner.actual_num_jobs; ++i)
	{
		stat = JOBS_GetJobByHandle(jobs_with_tuner.p_jobs[i], &p_job);
		XERR_OK_AB(stat);
		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		if ((job_type == E_RCM_JOB_TYPE_RECORDING) || (job_type == E_RCM_JOB_TYPE_LIVE))
		{
			/* It might happen that there are more than
			   RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS in jobs_with_tuner array
			   because FG recordings in SGT can share the same tuner. The jobs that
			        are relevant for the "failed information" are the events in body. */
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &job_prop_val);
			XERR_OK_AB(stat);

			if (job_prop_val.value.ucharVal == E_RECORD_STATE_BODY)
			{
				/* Ensure that there is enough space in p_info for all relevant jobs.
				   If there is a (very) late EIT on the channel we might get
				   many recordings in body. If this is the case log an error
				        and avoid memory violation by exiting loop */
				if (p_info->num_jobs >= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)
				{
					XDEBUG_ERROR_1(0u, "Too many jobs %d. Suspicion: Late EIT on too many jobs", p_info->num_jobs);
					break;
				}
				p_info->job[p_info->num_jobs] = jobs_with_tuner.p_jobs[i];
				++(p_info->num_jobs);
			}
		}
	}

	XDEBUG_EXIT_POINT;

	if (stat != 0)
	{
		p_info->num_jobs = 0;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS OpenNewContext(_in_ RCM_VIEW_ID view_id,
							   _in_ void                                    *p_view_data)
/*!<
   \Description: Opens a new context.The new context will include all the jobs
   in the given view.
   \Parameters:
   \- view_id : Id of the view that contains the jobs for the new context.
   \- p_view_data : Data for the given view_id.
   \Returns: X_OK when no problems occur, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(OpenNewContext)

	XSTATUS stat = X_OK;
	XSTATUS				ref_stat	= X_ERROR;
	XSTATUS				view_stat	= X_ERROR;
	XSTATUS				itr_stat	= X_ERROR;
	/* OBC reference */
	OBC					obc = XNULL;

	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	temp_itr	= XNULL;
	/* resource (tuner) and use (E_RCM_USE_TYPE_TUNER_TRIVIAL)
	   that relevant for the new context.*/
	RCM_RESOURCE_USES_ASSIGNMENT_SET resources;
	/* Indicates that the new context reference point is the current state of the
	   system.*/
	CONTEXT_REF_POINT	ref_point = E_CTX_REF_POINT_CURRENT;

	int					num_jobs = 0;

	/* Get obc reference */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	/* Get view reference */
	ref_stat = VIEWS_MANAGER_GetViewReference(view_id, &p_view_ref);
	XERR_OK_AB(ref_stat);

	/* Enable the view */
	view_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, p_view_data);
	XERR_OK_AB(view_stat);

	itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &temp_itr);
	XERR_OK_AB(itr_stat);

	stat = OBC_View_GetSize(obc, p_view_ref->view, &num_jobs);
	XERR_OK_AB(stat);

	/* Only the type of the resource and its use is relevant to context*/
	resources.num_assignments													= 1;
	resources.resource_assignments[0].num_uses									= 1;
	resources.resource_assignments[0].resource_identifier.host_id				= RCM_HOST_ID_ILLEGAL;
	resources.resource_assignments[0].resource_identifier.instance_id			= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resources.resource_assignments[0].use_assignments[0].resource_use.use_type	= E_RCM_USE_TYPE_TUNER_TRIVIAL;

	XDEBUG_LOW_REPORT_1(0u, "num of jobs in new context is %d", num_jobs);
	stat = RCM_CONTEXT_Open(num_jobs, temp_itr, &resources, RcmClientHandle, ref_point);
	XERR_OK_AB(stat);

	/* Clean up*/
	if (itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(temp_itr);
	}

	if (view_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

	if (ref_stat == X_OK)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator)
/*!<
   \Description: Implement RCM's client callback. See description in rcm.h.
   This function is degenerated.
   \Parameters:
   \- instruction_iterator :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PerformInstruction) XDEBUG_ASSERT_ZERO("This function shouldn't be called");

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) instruction_iterator;

	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RetryAssignment(_in_ XRCM_JOB_HANDLE job)
/*!<
   \Description: Implement RCM's client callback. See description in rcm.h
   This function is degenerated.
   \Parameters:
   \- job :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RetryAssignment) XDEBUG_ASSERT_ZERO("This function shouldn't be called");

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) job;

	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetReleventMonitoredJobs(_in_ TUNER_IMM_CONFLICT*   p_this,
										 _out_ MONITORED_JOB_SET*   p_protected_job_set,
										 _out_ XRCM_JOB_HANDLE     *p_forceTune_job)
/*!<
   \Description: Finds monitored jobs which are relevent for conflict-checking:
        - a monitored and protected job
        - a monitored force tune job (used whenever svl is re-build)
        If there is no such job in the system returns XRCM_JOB_HANDLE_ILLEGAL.
        If there is more than one such job, returns the first found.
        NOTE: currently there can only be one monitored and protected job.
        Terminated lives and dummy jobs are not considered as relevant protected.
        \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_protected_job_set : The monitored & protected job if it was found.
                        XRCM_JOB_HANDLE_ILLEGAL if no such job in the system.
   \- p_forceTune_job : The force tune strategy job if it was found.
                        XRCM_JOB_HANDLE_ILLEGAL if no such job in the system.
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetReleventMonitoredJobs)

	XSTATUS stat = X_OK;
	XSTATUS					itr_stat	= X_ERROR;
	XSTATUS					ref_stat	= X_ERROR;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	RCM_JOB					*p_job				= XNULL;
	XRCM_JOB_HANDLE			live_job			= XRCM_JOB_HANDLE_ILLEGAL;
	VIEW_REFERENCE			*p_view_ref			= XNULL;
	OBC_READ_ITERATOR		itr					= XNULL;
	int						num_returned		= 0;
	XBOOL					is_dirty			= XFALSE;
	XBOOL					is_protected		= XFALSE;
	XBOOL					is_monitored		= XFALSE;
	XBOOL					is_force_tune		= XFALSE;
	XBOOL					is_forced_processed = XFALSE;
	XBOOL					is_terminated		= XFALSE;
	XBOOL					is_dummy			= XFALSE;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	int k = 0;
#endif

	/* Safe init*/
	p_protected_job_set->num_jobs	= 0;
	*p_forceTune_job				= XRCM_JOB_HANDLE_ILLEGAL;

	ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(ref_stat);

	itr_stat = OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref->view, &itr);
	XERR_OK_AB(itr_stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &live_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);
		if (num_returned == 0)
		{
			continue;
		}

		stat = JOBS_GetJobByHandle(live_job, &p_job);
		XERR_OK_AB(stat);

		/* Get protected information. */
		stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_PROTECTED, PROP_USE_ILLEGAL, &is_protected);
		XERR_OK_AB(stat);

		/* Check if live is terminated */
		stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_terminated);
		XERR_OK_AB(stat);

		/* Check if live is dummy */
		stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
		XERR_OK_AB(stat);

		/* Get strategy information. */
		stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);
		if ((job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) != 0)
		{
			is_monitored = XTRUE;
		}
		if (job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_FORCE_TUNE)
		{
			is_force_tune = XTRUE;
		}

		/* Get force tune processed information. */
		stat = JOB_GetPropBool(p_job, E_LIVE_PROP_FORCE_PROCESSED, PROP_USE_ILLEGAL, &is_forced_processed);
		XERR_OK_AB(stat);

		/* Assume that there is only one protected job */
		if (is_monitored && is_protected && !is_dummy && !is_terminated)
		{
			p_protected_job_set->jobs[p_protected_job_set->num_jobs] = live_job;
			p_protected_job_set->num_jobs++;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			XDEBUG_LOW_REPORT_1(0u, "protected job 0x%lx", live_job);
			k++;
#endif
		}

		/* check for force tune live which was not assigned yet */
		if (is_force_tune && !is_forced_processed)
		{
			*p_forceTune_job = live_job;
		}
	} while (num_returned > 0);

	/* Clean up */
	if (itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (ref_stat == X_OK)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

PRVFUNC XSTATUS GetMonitoredJobsForFF(_in_ TUNER_IMM_CONFLICT*   p_this,
									  _in_ XLOCATOR*             decoder_locator,
									  _out_ MONITORED_JOB_SET*   p_protected_job_set)
/*!<
   \Description: Finds monitored jobs which are relevent for conflict-checking:
        - a monitored and protected job
        - a monitored force tune job (used whenever svl is re-build)
        If there is no such job in the system returns XRCM_JOB_HANDLE_ILLEGAL.
        If there is more than one such job, returns the first found.
        NOTE: currently there can only be one monitored and protected job.
        Terminated lives and dummy jobs are not considered as relevant protected.
        \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_protected_job_set : The monitored & protected job if it was found.
                        XRCM_JOB_HANDLE_ILLEGAL if no such job in the system.
   \- p_forceTune_job : The force tune strategy job if it was found.
                        XRCM_JOB_HANDLE_ILLEGAL if no such job in the system.
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetMonitoredJobsForFF)

	XSTATUS stat = X_OK;
	XSTATUS					itr_stat	= X_ERROR;
	XSTATUS					ref_stat	= X_ERROR;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	RCM_JOB					* p_job				= XNULL;
	XRCM_JOB_HANDLE			live_job			= XRCM_JOB_HANDLE_ILLEGAL;
	VIEW_REFERENCE			* p_view_ref		= XNULL;
	OBC_READ_ITERATOR		itr					= XNULL;
	int						num_returned		= 0;
	XBOOL					is_dirty			= XFALSE;
	XBOOL					is_protected		= XFALSE;
	XBOOL					is_monitored		= XFALSE;
	XBOOL					is_forced_processed = XFALSE;
	XBOOL					is_terminated		= XFALSE;
	XBOOL					is_dummy			= XFALSE;

	/* Safe init*/
	p_protected_job_set->num_jobs = 0;

	ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(ref_stat);

	itr_stat = OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref->view, &itr);
	XERR_OK_AB(itr_stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &live_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if (num_returned == 0)
		{
			continue;
		}

		stat = JOBS_GetJobByHandle(live_job, &p_job);
		XERR_OK_AB(stat);

		/* Get protected information. */
		stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_PROTECTED, PROP_USE_ILLEGAL, &is_protected);
		XERR_OK_AB(stat);

		/* Check if live is terminated */
		stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_terminated);
		XERR_OK_AB(stat);

		/* Check if live is dummy */
		stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
		XERR_OK_AB(stat);

		/* Get strategy information. */
		stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);

		if ((job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) != 0)
		{
			is_monitored = XTRUE;
		}

		/* Get force tune processed information. */
		stat = JOB_GetPropBool(p_job, E_LIVE_PROP_FORCE_PROCESSED, PROP_USE_ILLEGAL, &is_forced_processed);
		XERR_OK_AB(stat);

		/* Assume that there is only one protected job */
		if (is_monitored && is_protected && !is_dummy && !is_terminated)
		{
			XLOCATOR	current_job_locator;
			XBOOL		isSame = XTRUE;

			stat = JOB_GetAssociatedDisplay(p_job, &current_job_locator);
			XERR_GO(stat == X_OK);

			stat = XMW_LOCATOR_IsSame(&current_job_locator, decoder_locator, &isSame);
			XERR_GO(stat == X_OK);

			if (isSame == XFALSE)
			{
				p_protected_job_set->jobs[p_protected_job_set->num_jobs] = live_job;
				p_protected_job_set->num_jobs++;
			}
		}
	} while (num_returned > 0);

	/* Clean up */
	if (itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (ref_stat == X_OK)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsTunerLogicallyHolding(_in_ XRCM_JOB_HANDLE job_handle,
										_out_ XBOOL                           *p_is_logically_holding)
/*!<
   \Description: Checks if the given job logically holds a tuner, i.e. has a
                                tuner in either ASSIGNED or PENDING state.
   \Parameters:
   \- job_handle : Handle to the job to be checked.
   \- p_is_logically_holding : True if the job holds a tuner logically,
                                                                false otherwise.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
        \Assumption: job_handle points to a valid job
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsTunerLogicallyHolding)

	XSTATUS stat = X_OK;

	RCM_JOB							*p_job;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;

	/* data for checking whether job is assigned or pending on a tuner */
	res_association.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;
	res_association.use_type		= E_RCM_USE_TYPE_TUNER_TRIVIAL;
	res_association.use_states[0]	= E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	res_association.use_states[1]	= E_RCM_USE_ASSIGNMENT_STATE_PENDING;
	res_association.num_states		= 2;

	/* see assumptions - it is assumed that the handle is of a valid job */
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_IsAssociatedWithResource(p_job, &res_association, p_is_logically_holding, XNULL, XNULL);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CreateDummyLiveJob(_in_ LIVE_CONFLICT_INFO*   p_info,
								   _out_ XRCM_JOB_HANDLE                 *p_handle)
/*!<
        \Description: Builds JOB_PARAMS struct for live job.
        \Parameters:
   \- p_info : Information about the new live job.
   \- p_handle : Handle og the new dummmy live job.
                \Returns: X_OK when no problems occur, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CreateDummyLiveJob)

	XSTATUS stat = X_OK;
	RCM_JOB_PARAMS_HANDLE pbag_handle = RCM_JOB_PARAMS_HANDLE_ILLEGAL;

	/* create job using pbag */
	stat = RCM_CreateJobParams(&pbag_handle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobType(pbag_handle, E_RCM_JOB_TYPE_LIVE);
	XERR_OK_AB(stat);

	stat = RCM_SetLivePlayType( pbag_handle, E_RCM_LIVE_PLAY_TYPE_NORMAL_LIVE);
	XERR_OK_AB(stat);

	stat = XRCM_SetLiveType(pbag_handle, p_info->live_type);
	XERR_OK_AB(stat);

	stat = RCM_SetJobClientHandle(pbag_handle, RcmClientHandle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobSourceLocator(pbag_handle, &p_info->src);
	XERR_OK_AB(stat);

	stat = RCM_SetJobDestLocator(pbag_handle, &p_info->dest);
	XERR_OK_AB(stat);

	stat = RCM_SetJobPriorityBefore(pbag_handle, p_info->priority);
	XERR_OK_AB(stat);

	stat = RCM_SetJobStrategy(pbag_handle, (p_info->strategy | DUMMY_LIVE_STRATEGY));
	XERR_OK_AB(stat);

	stat = RCM_SetHostId(pbag_handle, RCM_SINGLE_HOST);
	XERR_OK_AB(stat);

	stat = RCM_SetJobSpecificTuner(pbag_handle, p_info->specific_physical_tuner);
	XERR_OK_AB(stat);

	stat = RCM_SetFrontEndType(pbag_handle, p_info->frontend_type);
	XERR_OK_AB(stat);

	/* Call JOBS_CreateJob instead of RCM_CreateJob to avoid creation of a new
	   conflict. */
	stat = JOBS_CreateJob(pbag_handle, RcmClientHandle, p_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if ( pbag_handle != RCM_JOB_PARAMS_HANDLE_ILLEGAL )
	{
		RCM_ReleaseJobParams(pbag_handle);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetEPGInfo(_in_ TUNER_IMM_CONFLICT      *p_this)
/*!<
   \Description: Gets the decoder and id of the EPG and save the data in static
   global variables DestLocator and EpgClientId.

 ** Note that the function assumes a single EPG resolver **

        \Parameters:
 **\- void :
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetEPGInfo) XSTATUS stat = X_OK;
	RCM_JOB *p_monitored_job	= XNULL;
	XULONG	epg_dest_id			= 0;

	/* Check if conflict already got the EPG client ID */
	if (EpgClientId == XCLIENT_ILLEGAL_ID)
	{
		/* Get the destination of the monitored job. That is also the destination
		   of the EPG that will be notified of the conflict.
		   There must be a valid monitored job that is about to lose, otherwise we wouldn't
		        be sending a conflict notification to the EPG. */
		XDEBUG_ASSERT(p_this->conf_info.conf_info_monitored_job_set.num_jobs > 0);

		stat = JOBS_GetJobByHandle(p_this->conf_info.conf_info_monitored_job_set.jobs[0], &p_monitored_job);
		XERR_OK_AB(stat);

		/* Set file global DestLocator */
		stat = JOB_GetAssociatedDisplay(p_monitored_job, &DestLocator);
		XERR_OK_AB(stat);

		/* Get EPG destination */
		stat = RCM_DEST_LOCATOR_ReadDestination(&DestLocator, &epg_dest_id);
		XERR_OK_AB(stat);

		/* Set file globals EpgClientId and Resolver_params */
		stat = RCM_GetResolverByDestination(epg_dest_id, &EpgClientId, &Resolver_params);
		XERR_OK_AB(stat);
	}
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NotifyEpg(_in_ TUNER_IMM_CONFLICT*   p_this,
						  _in_ XNOTIFY_TYPE notify_type)
/*!<
   \Description: Sends the given notification_type to EPG.
                                Assumption: This function is called when there is a protected monitored
                                job in the system.
   \Parameters:
   \- p_this : Pointer to the conflict object.
   \- notify_type : Type of notification.
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(NotifyEpg)

	XSTATUS stat = X_OK;
	XCLIENT_NOTIFY_FILTER_DATA filter_data;

	/* Ensure that only these are only RCM notifications */
	XDEBUG_ASSERT((notify_type == E_XRCM_NOTIFY_CONFLICT_OPENED) || (notify_type == E_XRCM_NOTIFY_CONFLICT_RESOLVED) || (notify_type == E_XRCM_NOTIFY_CONFLICT_UPDATED));

	/* Get EPG locator and ID. Assuming single EPG. If there is more than one
	   EPG the function should be changed */
	stat = GetEPGInfo(p_this);
	XERR_OK_AB(stat);

	/* Build notification data */
	filter_data.type					= XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
	filter_data.filter_data.destination = &DestLocator;

	/* Send notification to EPG*/
	stat = XCLIENT_SendNotification(rcm_xclient_id,                             /* from_client_id */
									EpgClientId,                                /* to_client_id */
									(XUSHORT) notify_type,                      /* event */
									p_this->abstract_conflict.external_handle,  /* identifier */
									0,                                          /* result */
									&filter_data                                /* notify filter data */
									);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Notification %s was sent to EPG", DebugNotifyEpgType2Str(notify_type));
#endif
	XDEBUG_EXIT_POINT;

	MIL_LOG_2(stat, NOTIFY_UI_TUNER_IMM_CONFLICT__CONFLICT_HANDLE_x_NOTIFY_TYPE_d, p_this->abstract_conflict.external_handle, notify_type);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NotifyRCMToCheckFutureConflicts(void)
/*!<
   \Description: Sends message to RCM to check for conflicts.
   \Parameters:
   \- void :
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(NotifyRCMToCheckFutureConflicts)

	XSTATUS stat = X_OK;
	XMSG xmsg;

	xmsg.XCLASS = XTVSER_MSG_CLASS;
	xmsg.XTYPE	= E_RCM_NOTIFY_INTERNAL_SELF_CHECKING;

	/* Send notification to RCM */
	stat = RCM_SendMessage(&xmsg);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TICF_ReceiveMsg(_in_ XMSG *p_msg)
/*!<
   \Description: Receives a RCM_IO message for the tuner conflict module.
   \Parameters:
   \- p_msg : Pointer to the received message.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TICF_ReceiveMsg)

	XSTATUS stat = X_OK;
	EXTENDED_CONFLICT_INFO extended_info;

	switch (p_msg->XTYPE)
	{
	case E_RCM_NOTIFY_INTERNAL_SELF_CHECKING:
		extended_info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_SELF_CHECKING;

		stat = CM_Notify(&extended_info);
		XERR_OK_AB(stat);
		break;
	default:
		/* the coordinator sends RCM_IO messages to all its client so we
		        should ignore irrelevant messages, but we can't assert it.*/
		break;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*---------------------------------------------------------------------------*/
PRVFUNC char* DebugNotifyEpgType2Str(_in_ XNOTIFY_TYPE type)
/*!<
   \Description: Translates notify type to string, according to xtv_037.h
   \Parameters:
   \- type : The conflict type to be translated into string.
   \Returns: The name of the conflict type.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DebugNotifyEpgType2Str)

	char            *p_str_type = XNULL;

	switch (type)
	{
	case E_XRCM_NOTIFY_CONFLICT_OPENED:
		p_str_type = "E_XRCM_NOTIFY_CONFLICT_OPENED";
		break;
	case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
		p_str_type = "E_XRCM_NOTIFY_CONFLICT_RESOLVED";
		break;
	case E_XRCM_NOTIFY_CONFLICT_UPDATED:
		p_str_type = "E_XRCM_NOTIFY_CONFLICT_UPDATED";
		break;
	default:
		XDEBUG_ASSERT_ZERO("illegal conflict type");
	}
	return p_str_type;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DumpSortedSet(XRCM_JOB_SET  *p_set,
						   XUCHAR        *p_setName)
{
	XDEBUG_DEFINE_FUNC(DumpSortedSet)

	XSTATUS stat = X_OK;

	int				i;
	int				num_job_instances = 0;

	XRCM_JOB_HANDLE current_job_handle	= XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE parent_job_handle	= XRCM_JOB_HANDLE_ILLEGAL;

	char			str_to_print[80];
	char			temp_str[25];

	XDEBUG_LOW_REPORT_1(0u, "The order of jobs that %s in Imm algorithm", p_setName);

	for (i = 0; i < p_set->actual_num_jobs; ++i)
	{
		/* Init of string */
		sprintf(str_to_print, "Job 0x%lx ", p_set->p_jobs[i]);

		current_job_handle	= p_set->p_jobs[i];
		num_job_instances	= 1;

		/* Get jobs ancestors and continue filling array */
		while (num_job_instances < RCM_MAX_CONTEXTS)
		{
			stat = JOBS_GetClonedJobParent(current_job_handle, &parent_job_handle);
			if ((parent_job_handle == XRCM_JOB_HANDLE_ILLEGAL) || (stat != X_OK))
			{
				break;
			}
			/* Add job to string */
			sprintf(temp_str, "parent[%d] 0x%lx ", num_job_instances, parent_job_handle);
			strcat(str_to_print, temp_str);

			current_job_handle = parent_job_handle;
			num_job_instances++;
		}         /* while */

		XDEBUG_LOW_REPORT_1(0u, "%s", str_to_print);
	}
}
#endif /* DEBUG*/

/*---------------------------------------------------------------------------*/
PRVFUNC void SetExternalInfo(_in_ CONFLICT_INFO*        p_info,
							 _out_ TUNER_IMM_CONFLICT      *p_this)
/*!<
   \Description: Sets the external info fileds of the conflict.
   \Parameters:
   \- p_info : The external information.
   \- p_this : Pointer to the conflict.
   \Returns: void.
 \*---------------------------------------------------------------------------*/
{
	p_this->external_info.additional_info	= p_info->additional_info;
	p_this->external_info.conflict_type		= p_info->conflict_type;
	p_this->external_info.specific_info		= p_info->specific_info;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RunFastForwardAlgorithm(_in_out_ TUNER_IMM_CONFLICT*  p_this,
										_in_ XBOOL dummy_job_needed,
										_in_ int monitored_period,
										_out_ XBOOL                                   *p_is_job_conflicted)
/*!<
   \Description: Checks if there is a conflict with conflict's monitored job
                                in the next monitored_period seconds.
   \Parameters:
   \- p_this : Pointer to the conflict. If the dummy job is conflicted then
                                p_this->conf_info.conf_info_monitored_job_set will be updated
   \- dummy_job_needed : Monitored job is a dummy live.
   \- monitored_period : Time frame in seconds for checking FastForward.
                                                        FF check will be performed in the time frame
                                                        [current time, current time + monitored_period]
   \- p_is_job_conflicted : True, if a conflict with the conflict's protected
                                                                monitored job was found.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RunFastForwardAlgorithm)

	XSTATUS 				stat = X_OK;
	OBC_READ_ITERATOR		itr			= XNULL;
	VIEW_REFERENCE			*p_view_ref = XNULL;
	int						num_participants;
	OBC						obc;
	int						num_enabled_tuners	= 0;
	XUSHORT				loop				= 0;
#ifdef XTVSER_FEATURE_TBR_WITH_LIVE
	XRCM_JOB_HANDLE		tbr_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_violated = XFALSE;
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */	


	/* return value init */
	*p_is_job_conflicted = XFALSE;

	/* Run FF algorithm only when time is available in the system and current system mode is FULL_PVR.*/
	if ((rcm_current_mode != SYSTEM_MODE_FULL_PVR) || (TimeIsAvailable == XFALSE))
	{
		XDEBUG_LOW_REPORT_2(0u, "Time is not available for conflict (external) 0x%x internal 0x%x protected jobs", p_this->abstract_conflict.external_handle, p_this->abstract_conflict.internal_handle);

		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			XDEBUG_LOW_REPORT_1(0u, "[0x%x] ", p_this->conf_info.conf_info_monitored_job_set.jobs[loop]);
		}

		return stat;
	}

#ifdef XTVSER_FEATURE_TBR_WITH_LIVE

	stat = GetTBRJob(p_this,dummy_job_needed,&tbr_job);
	XERR_OK_AB(stat);

	if(XRCM_JOB_HANDLE_ILLEGAL != tbr_job)
	{
		stat = IsTBRSharingLiveRestriction(tbr_job,&is_violated,NULL);	
		XERR_OK_AB(stat);
		if(XTRUE == is_violated)
		{
			p_this->conf_info.tbr_rb = XTRUE;
			XDEBUG_LOW_REPORT_1(0u,"Setting the LP TBR violation  job 0x%x in RunFastForwardAlgorithm\n",tbr_job);
		}
	}

#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

	stat = GetRelevantJobsInFF(p_this, dummy_job_needed, &p_view_ref, &itr);
	XERR_OK_AB(stat);

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = OBC_View_GetSize(obc, p_view_ref->view, &num_participants);
	XERR_OK_AB(stat);

	/*to get the no of enabled tuners, since there are more than one monitored jobs,
	   we need to get the min number of tuners out of all kinds of monitred jobs,
	   previous code was just considering only one monitored job, after ingrating PIP
	   feature we have more than one monitired jobs*/
	for (; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
	{
		RCM_JOB			* p_job;

		XFRONTEND_TYPE	job_frontendType;

		int				num_tuners = 0;

		stat = JOBS_GetJobByHandle(p_this->conf_info.conf_info_monitored_job_set.jobs[loop], &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetFrontEndType(p_job, &job_frontendType);
		XERR_OK_AB(stat);

		stat = RCM_PROJ_GetNumOfSROnFrontendType(job_frontendType, &num_tuners);
		if ((num_enabled_tuners == 0) || (num_enabled_tuners > num_tuners))
		{
			num_enabled_tuners = num_tuners;
		}
	}

	
	if(XTRUE == p_this->conf_info.tbr_rb)
	{
		num_enabled_tuners = 1; /* We set the num_enabled_tuners to 1 to ensure the FastForward Algorithm runs 
								in case of LP + TBR scenario on same service and user gets a conflict */
	}

	if (num_participants > num_enabled_tuners)
	{
		stat = ClearAffectingDependentFlagsOfRecoringJobs(p_this);
		XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "opening FF context [FF_%d]", FFsessionID);
#endif

		/* p_this->conf_info.conf_info_monitored_job_set got its value in the construct function
		          (if this is not getConflcit context or in the if(dummy_needed) clause above in
		          this function.*/
		stat = FF_RunFastForward(itr,
								 &p_this->conf_info.conf_info_monitored_job_set,
								 monitored_period,
								 p_this->conf_info.rec_job_prop_handle[p_this->conf_info.current_use_handle],
								 dummy_job_needed /* When checking dummy live late EIT is considered */,
								 p_is_job_conflicted);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG, "There is %s conflict in FF, for time period %d seconds - With monitored jobs", ((*p_is_job_conflicted == XTRUE) ? "a" : "NO"), monitored_period);

		for (loop = 0; loop < p_this->conf_info.conf_info_monitored_job_set.num_jobs; loop++)
		{
			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "[0x%x] ", p_this->conf_info.conf_info_monitored_job_set.jobs[loop]);
		}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "closing FF context [FF_%d]", FFsessionID);
#endif
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		++FFsessionID;
#endif
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "FF Skipped only %d participant(s)", num_participants);
	}

	XDEBUG_EXIT_POINT;

	if (itr)
	{
		stat = OBC_View_ReleaseIterator(itr);
	}

	if (p_view_ref)
	{
		OBC_View_Disable(p_view_ref->view);
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetRelevantJobsInFF(_in_ TUNER_IMM_CONFLICT*   p_this,
									_in_ XBOOL dummy_job_relevant,
									_out_ VIEW_REFERENCE          **p_view_ref_addr,
									_out_ OBC_READ_ITERATOR       *p_itr)
/*!<
   \Description: Returns iterator over the relevant jobs for FF algorithm.
   Relevant job is job its start time <= current time + FF_TIME_PERIOD seconds
   and its end time > current_time. Start-time and end-time are according to
   SKEVT time. The protected-monitored job is also relevant for FF.
   \Parameters:
   \- p_itr : Iterator over the relevent jobs.
   \- dummy_job_relevant : Indicates whether the relevant jobs are with
   current protected-monitored job or the dummy-job.
   \- p_view_ref_addr : The address of the view reference for the view that
   includes all the relevant jobs fro FF algorithm.
   \- p_itr : Iterator over the view.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetRelevantJobsInFF)

	XSTATUS stat = X_OK;
	FF_VIEW_DATA	view_data;
	void			*p_data;
	XTIME			current;

	stat = TDATE_GetCurrent(&current);
	XERR_OK_AB(stat);

	view_data.is_dummy_exists					= dummy_job_relevant;
	view_data.time_of_ff						= FF_TIME_PERIOD;
	view_data.ff_view_data_monitored_job_set	= p_this->conf_info.conf_info_monitored_job_set;
	view_data.start_time						= current.time;
	view_data.tbr_rb							= XFALSE;
	/* When checking new live, late EIT is considered */
	view_data.consider_eit = dummy_job_relevant;

#ifdef XTVSER_FEATURE_TBR_WITH_LIVE
	if(XTRUE == p_this->conf_info.tbr_rb)
		view_data.tbr_rb = XTRUE;
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */



	if (dummy_job_relevant == XTRUE)
	{
		stat = XMW_LOCATOR_Copy(&view_data.decoder_id, &p_this->conf_info.dummy_job_decoder_id_locator);
		XERR_OK_AB(stat);
	}

	p_data = &view_data;

	XDEBUG_LOW_REPORT_2(0u, "Checking FF at time %d %s", current.time, ((dummy_job_relevant) ? "EIT" : " "));

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RELEVANT_JOBS_FOR_FF_ALGORITHM_VIEW_ID, p_view_ref_addr);
	XERR_OK_AB(stat);

	/* Enable the view */
	stat = OBC_View_Enable((*p_view_ref_addr)->view, p_this->conf_info.obc, XNULL, p_data);
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(p_this->conf_info.obc, (*p_view_ref_addr)->view, p_itr);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

#ifdef XTVSER_FEATURE_TBR_WITH_LIVE


PRVFUNC XSTATUS GetTBRJob(
						_in_ TUNER_IMM_CONFLICT*   p_this,
						_in_ XBOOL dummy_job_relevant,
						_out_ XRCM_JOB_HANDLE 		*p_tbr_job)
/*!<
   \Description: Returns a TBR job which is relevant for FF algorithm.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- dummy_job_relevant : Indicates whether the relevant jobs are with
   current protected-monitored job or the dummy-job.
   \- p_tbr_job - pointer to the tbr rcm job handle.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/						
{
	XDEBUG_DEFINE_FUNC(GetTBRJob)

	XSTATUS					stat = X_OK;
	OBC_READ_ITERATOR		itr = XNULL;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	XRCM_JOB_HANDLE		current_job = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB					*p_job;
	RCM_JOB_TYPE			job_type;	
	XBOOL 					is_itr_job_tbr = XFALSE; 
	void						*p_data;
	XTIME					current;
	FF_VIEW_DATA			view_data;	
	VIEW_REFERENCE			*p_view_ref_tbr = XNULL;

	stat = TDATE_GetCurrent(&current);
	XERR_OK_AB(stat);

	view_data.is_dummy_exists				= dummy_job_relevant;
	view_data.time_of_ff						= FF_TIME_PERIOD;
	view_data.ff_view_data_monitored_job_set	= p_this->conf_info.conf_info_monitored_job_set;
	view_data.start_time						= current.time;
	view_data.tbr_rb							= XFALSE;
	/* When checking new live, late EIT is considered */
	view_data.consider_eit = dummy_job_relevant;


	p_data = &view_data;

	XDEBUG_LOW_REPORT_0(0u, "GetTBRJob");

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RELEVANT_JOBS_FOR_FF_ALGORITHM_VIEW_ID, &p_view_ref_tbr);
	XERR_OK_AB(stat);

	/* Enable the view */
	stat = OBC_View_Enable(p_view_ref_tbr->view, p_this->conf_info.obc, XNULL, p_data);
	XERR_OK_AB(stat);
	
	stat = OBC_View_GetIterator(p_this->conf_info.obc, p_view_ref_tbr->view, &itr);
	XERR_OK_AB(stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned > 0)
		{
				stat = JOBS_GetJobByHandle(current_job, &p_job);
				XERR_OK_AB(stat);
				stat = JOB_GetType(p_job, &job_type);
				XERR_OK_AB(stat);	
				if(E_RCM_JOB_TYPE_RECORDING == job_type)
				{
					stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_itr_job_tbr);
					XERR_OK_AB(stat);
					if(XTRUE == is_itr_job_tbr)
					{
						*p_tbr_job = current_job;
						break;
					}				
				}
		}
	}while ( (num_returned > 0) && (is_dirty == XFALSE) );

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
	        OBC_View_ReleaseIterator(itr);
	}
	if (p_view_ref_tbr)
	{
		OBC_View_Disable(p_view_ref_tbr->view);
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref_tbr);
	}

	return stat;

}

#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

/* CODE REVIEW: this function covered */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS InitConflict(_in_out_ TUNER_IMM_CONFLICT*        p_this,
							 _in_ CONFLICT_CONSTRUCTION_INFO      *p_info,
							 _out_ XBOOL                                           *p_is_relevant)
/*!<
   \Description: Initializes a tuner conflict.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_info:  information about the reason for triggering a conflict
   \- p_is_relevant: TRUE when information indicates possible conflict
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitConflict)

	XSTATUS stat = X_OK;
	JOB_PROP_INFO			job_prop_info;

	EXTENDED_CONFLICT_INFO	*p_extended_info = p_info->construction_info.p_internal_info;

	int						i = 0;
	RCM_JOB					*p_job;

	*p_is_relevant = XTRUE;
	/* Ensure legal values for construction type. */
	XDEBUG_ASSERT((p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL) || (p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL));

	p_this->state				= E_TUNER_CONF_STATE_UNDEF;
	p_this->monitored_query_id	= XRCM_QUERY_HANDLE_ILLEGAL;

	/* Init private conflict information data fields.*/
	p_this->conf_info.is_monitored_job_cancelled			= XFALSE;
	p_this->conf_info.tuner_denied							= XFALSE;
	p_this->conf_info.same_service_with_live				= XFALSE;
	p_this->conf_info.tbr_rb								= XFALSE;
	p_this->conf_info.is_get_conflict_handle				= XFALSE;
	p_this->conf_info.job_in_assign							= XRCM_JOB_HANDLE_ILLEGAL;
	p_this->conf_info.prev_live_in_channel_change			= XRCM_JOB_HANDLE_ILLEGAL;
	p_this->conf_info.job_in_assign_type					= E_RCM_JOB_TYPE_UNDEF;
	p_this->conf_info.p_affecting_jobs_view_ref				= XNULL;
	p_this->conf_info.p_dependent_jobs_view_ref				= XNULL;
	p_this->conf_info.p_active_recordings_view_ref			= XNULL;
	p_this->conf_info.open_views							= F_OPEN_VIEWS_NONE;
	p_this->conf_info.conf_info_monitored_job_set.num_jobs	= 0;


	/* Set the obc data field.*/
	stat = RCM_CONTEXT_GetCurrentOBC(&p_this->conf_info.obc);
	XERR_OK_AB(stat);

	/* Set the use handles for E_REC_PROP_TUNER_CONF_DATA property.*/
	job_prop_info.propType	= E_JOB_PROP_TYPE_INTERNAL;
	job_prop_info.prop		= E_REC_PROP_TUNER_CONF_DATA;

	stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
	XERR_OK_AB(stat);
	p_this->conf_info.rec_job_prop_handle[0] = job_prop_info.propItemHandle;

	stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
	XERR_OK_AB(stat);
	p_this->conf_info.rec_job_prop_handle[1] = job_prop_info.propItemHandle;

	/* set the selector variable to 0.*/
	p_this->conf_info.current_use_handle = 0;

	/* Check if the conflict was created by the EPG (XRCM_GetConflictHandle). */
	if (p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL)
	{
		switch (p_info->construction_info.external_info.p_info->conflict_type)
		{
		case E_XRCM_TYPE_TUNER_IMMEDIATE:
			/* If job's safety is promised there is no need to process the conflict */
			if (FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_PROMISED_LIVE_SAFETY))
			{
				*p_is_relevant = XFALSE;
			}
			else
			{
				p_this->conf_info.is_get_conflict_handle = XTRUE;
				/* Set the external information in the conflict*/
				SetExternalInfo(p_info->construction_info.external_info.p_info, p_this);
				*p_is_relevant = XTRUE;
			}

			break;

		case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
			p_this->conf_info.is_get_conflict_handle = XTRUE;
			/* Set the external information in the conflict*/
			SetExternalInfo(p_info->construction_info.external_info.p_info, p_this);
			*p_is_relevant = XTRUE;
			break;

		default:
			*p_is_relevant = XFALSE;
			break;
		}
	}
	else     /* Internal conflict.*/
	{
		switch (p_extended_info->coordinator_info.cause)
		{
		case F_RCM_CONFLICT_CAUSE_ASSIGN:

			p_this->conf_info.job_in_assign = p_extended_info->coordinator_info.job_handle;


			XDEBUG_ASSERT(p_this->conf_info.job_in_assign != XRCM_JOB_HANDLE_ILLEGAL);

			stat = JOBS_GetJobByHandle(p_this->conf_info.job_in_assign, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_job, &(p_this->conf_info.job_in_assign_type));
			XERR_OK_AB(stat);

			switch (p_extended_info->rm_info.type)
			{
			case E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES:

				p_this->conf_info.tuner_denied = XTRUE;

				XDEBUG_ASSERT(p_extended_info->rm_info.info.violated_set.num_violated_rules <= MAX_PRE_ASSIGN_HOOKS);

				for (i = 0; i < p_extended_info->rm_info.info.violated_set.num_violated_rules; i++)
				{
					if (p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_CHANNEL_CHANGE)
					{
						p_this->conf_info.prev_live_in_channel_change = p_extended_info->rm_info.info.violated_set.violated_rules[i].jobs[0];
					}
					else if (p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE)
					{
						p_this->conf_info.same_service_with_live = XTRUE;
						XDEBUG_LOW_REPORT_0(0u, "E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE");
					}
					
		#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING 
					/*Conflict checking is not required if the below rule is violated*/
					else if(p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY)
					 {
						 *p_is_relevant = XFALSE;
					 }
		#endif
#ifdef XTVSER_FEATURE_CSER_ENABLE
					/*Conflict checking is not required if the below rule is violated*/
					else if(p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_CSER)
					{
						*p_is_relevant = XFALSE;
					}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
#ifdef XTVSER_FEATURE_FCZ
					else if(p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_SPECIAL_RULE_PIP_FCZ)
					{
						if(p_extended_info->rm_info.info.violated_set.violated_rules[i].num_of_jobs > 0)
						{
							*p_is_relevant = XTRUE;
							//p_this->conf_info.prev_live_in_channel_change = p_extended_info->rm_info.info.violated_set.violated_rules[i].jobs[0];
						}
						else
							*p_is_relevant = XFALSE;
					}
#endif

				}                 /* for */
				break;

			case E_RM_CONF_INFO_TYPE_NO_RESOURCES:
				/* Check if the missing resource is tuner.*/
				if (IsOnlyTunerMissing(&(p_extended_info->rm_info.info.conf_configs)))
				{
					p_this->conf_info.tuner_denied = XTRUE;
				}
				else
				{
					*p_is_relevant = XFALSE;
				}
				break;
			case E_RM_CONF_INFO_TYPE_UNDEF:
				/* CODE REVIEW: this comes to simulate the old code, but I don't understand why should
				   the conflict be interesting if E_RM_CONF_INFO_TYPE_UNDEF is returned from the RM (i.e. no
				   conflict). Should be checked if in the old code we could not have ignored this case instead
				        of defining E_TUNER_IMM_CONFLICT_REASON_ASSIGN_NEW_LIVE*/
				if (p_this->conf_info.job_in_assign_type != E_RCM_JOB_TYPE_LIVE)
				{
					*p_is_relevant = XFALSE;
				}
				break;
			default:
				*p_is_relevant = XFALSE;
				XDEBUG_WARNING_1(0u, "RM info type %d is not unexpected", p_extended_info->rm_info.type);
				XDEBUG_ASSERT_ZERO("Illegal rm info type value");
			}
			break;

		case F_RCM_CONFLICT_CAUSE_RELEASE:
			if (IsInterestingResourcesRelease(p_extended_info->coordinator_info.p_released_resources) == XFALSE)
			{
				*p_is_relevant = XFALSE;
			}
			break;
		case F_RCM_CONFLICT_CAUSE_JOB_DESTROYED:
			if (p_extended_info->coordinator_info.destruction_code != E_DESTROY_JOB_CODE_RECORDING)
			{
				*p_is_relevant = XFALSE;
			}
			break;

		case F_RCM_CONFLICT_CAUSE_JOBS_UPDATE:
		case F_RCM_CONFLICT_CAUSE_JOB_CREATED:
		case F_RCM_CONFLICT_CAUSE_SELF_CHECKING:

		case F_RCM_CONFLICT_CAUSE_WATCHER:
			break;

		case F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE:
		case F_RCM_CONFLICT_CAUSE_SYSTEM_UPDATE:
			*p_is_relevant = XFALSE;
			break;
		case F_RCM_CONFLICT_CAUSE_SET_PRIORITY:
			*p_is_relevant = XTRUE;
			break;
		default:
			*p_is_relevant = XFALSE;
			XDEBUG_WARNING_1(0u, "%d is illegal coordinator creation cause value", p_extended_info->coordinator_info.cause);
			XDEBUG_ASSERT_ZERO("illegal coordinator creation cause value");
		}   /*switch*/
	}       /*else*/

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UpdateJobBoolProp(_in_ XRCM_JOB_HANDLE job_handle,
								  _in_ int prop,
								  _in_ XBOOL prop_value)
/*!<
   \Description: Updates the given boolean property with the given value.
   \Parameters:
   \- job_handle : Handle to the job that should be updated.
   \- prop : The property to be changed.
   \- prop_value : The new value to be set.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateJobBoolProp)

	XSTATUS stat = X_OK;
	JOB_UPDATE_INFO update_info;

	update_info.type									= E_JOB_UPDATE_TYPE_SET_PROPERTY;
	update_info.info.prop_info.prop_info.propType		= E_JOB_PROP_TYPE_INTERNAL;
	update_info.info.prop_info.prop_info.prop			= prop;
	update_info.info.prop_info.prop_value.dataType		= E_PROP_DATA_TYPE_BOOL;
	update_info.info.prop_info.prop_value.value.boolVal = prop_value;

	stat = JOBS_UpdateJob(job_handle, &update_info, XNULL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetAlgorithmSets(_in_ TUNER_IMM_CONFLICT*   p_this,
								 _out_ XRCM_JOB_SET    *p_participating,
								 _out_ XRCM_JOB_SET    *p_possible_losers)
/*!<
   \Description: Gets sets of jobs required by tuner immediate algorithm.
   \Parameters:
   \- p_participating : Pointer to the participating jobs. A participating
   job is a job that requires a tuner.
   \- p_possible_losers : Pointer to the jobs that might lose their tuner
   due to the conflict. A possible lose is a job that currently logically
   holds a tuner.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetAlgorithmSets)

	XSTATUS stat = X_OK;
	XSTATUS							itr_stat = X_ERROR;

	XRCM_JOB_HANDLE					current_job		= XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB							*p_job			= XNULL;
	int								num_returned	= 0;
	XBOOL							is_dirty		= XFALSE;
	XBOOL							is_holding		= XFALSE;

	OBC_READ_ITERATOR				itr = XNULL;
	OBC								obc = XNULL;

	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource = XNULL;

	JOB_REQUIREMENT					job_requirement;

	XDEBUG_ASSERT(p_participating);
	XDEBUG_ASSERT(p_possible_losers);

	p_participating->actual_num_jobs	= 0;
	p_possible_losers->actual_num_jobs	= 0;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	/* When using XNULL instead of view then the iterator is over the default-
	   view, which is all the jobs in the RCM.*/
	itr_stat	= OBC_View_GetIterator(obc, XNULL, &itr);
	stat		= itr_stat;
	XERR_OK_AB(stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if (num_returned > 0)
		{
			RCM_JOB_TYPE job_type;

			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_job, &job_type);
			XERR_OK_AB(stat);

			if (IsLiveAssign(p_this) && (job_type == E_RCM_JOB_TYPE_LIVE) && (p_this->conf_info.job_in_assign != XRCM_JOB_HANDLE_ILLEGAL)
#ifdef XTVSER_FEATURE_FCZ
				&& IsChannelChange(p_this)
#endif
				)
			{
				XBOOL is_same_destination = XFALSE;

				stat = JOBS_IsSameAssociatedDisplay(p_this->conf_info.job_in_assign, current_job, &is_same_destination);
				XERR_OK_AB(stat);

				if (is_same_destination == XFALSE)
				{
					continue;
				}
			}

			/* Handling participating set */
			stat = JOB_GetRequirement(p_job, &job_requirement);
			XERR_OK_AB(stat);

			if (job_requirement.num_configs > 0)
			{
				XDEBUG_ASSERT(job_requirement.num_configs == 1);

				/* Check if tuner is part of the job's requirement */
				p_resource	= XNULL;
				stat		= RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources), &any_tuner_id, &p_resource);
				XERR_OK_AB(stat);

				if (p_resource)
				{
					XDEBUG_ASSERT(p_participating->actual_num_jobs < p_participating->max_jobs);

					p_participating->p_jobs[p_participating->actual_num_jobs] = current_job;

					++(p_participating->actual_num_jobs);
				}
			}

			stat = IsTunerLogicallyHolding(current_job, &is_holding);
			XERR_OK_AB(stat);

			if (is_holding)
			{
				XDEBUG_ASSERT(p_possible_losers->actual_num_jobs < p_possible_losers->max_jobs);

				p_possible_losers->p_jobs[p_possible_losers->actual_num_jobs] = current_job;

				++(p_possible_losers->actual_num_jobs);
			}
		}         /* if(num_returned > 0) */
	} while ((num_returned > 0) && (is_dirty == XFALSE));

	XDEBUG_EXIT_POINT;

	if (itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(itr_stat == X_OK);
	}

	if (stat != X_OK)
	{
		p_possible_losers->actual_num_jobs	= 0;
		p_participating->actual_num_jobs	= 0;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void ConvertHandlesToParentHandles(_in_out_ XRCM_JOB_HANDLE*  p_job_handles,
										   _in_ int num_of_handles)
/*!<
   \Description: Converts a list of handles to their corresponding jobs in the
   parent OBC.
   \Parameters:
   \- p_job_handles : Pointer to jobs in current OBC.
   \- num_of_handles : The actual number of jobs in the given list.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ConvertHandlesToParentHandles)

	XSTATUS stat = X_OK;

	int i = 0;

	for (i = 0; i < num_of_handles; ++i)
	{
		/* Convert the handle that in the i cell into its parent handle. */
		stat = JOBS_GetClonedJobParent(p_job_handles[i], &(p_job_handles[i]));
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ClearAffectingDependentFlagsOfRecoringJobs(_in_ TUNER_IMM_CONFLICT*   p_this)
/*!<
   \Description: Clears the flags that indicates whether the job is dependent
   or affecting.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ClearAffectingDependentFlagsOfRecoringJobs)

	XSTATUS stat = X_OK;
	XSTATUS				itr_stat = X_ERROR;

	int					num_returned = 0;
	XRCM_JOB_HANDLE		current_job;
	XBOOL				is_dirty = XFALSE;
	JOB_UPDATE_INFO		update_info;
	OBC_READ_ITERATOR	itr;
	RCM_JOB				*p_job;
	RCM_JOB_TYPE		job_type;

	/* When using XNULL instead of view then the iterator is over the default-
	   view, which is all the jobs in the RCM.*/
	itr_stat = OBC_View_GetIterator(p_this->conf_info.obc, XNULL, &itr);
	XERR_OK_AB(itr_stat);

	/* Set the update info in order to clear the property that contains the
	   information about affecting and dependent jobs. The use-handle is set by
	   the caller of this function*/
	update_info.type									= E_JOB_UPDATE_TYPE_SET_PROPERTY;
	update_info.info.prop_info.prop_info.propType		= E_JOB_PROP_TYPE_INTERNAL;
	update_info.info.prop_info.prop_info.prop			= E_REC_PROP_TUNER_CONF_DATA;
	update_info.info.prop_info.prop_info.propItemHandle = p_this->conf_info.rec_job_prop_handle[p_this->conf_info.current_use_handle];

	/* set all flags to 0 */
	update_info.info.prop_info.prop_value.value.charVal = F_TUNER_IMM_CONF_QUERY_DATA_UNDEF;

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if (num_returned > 0)
		{
			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_job, &job_type);
			XERR_OK_AB(stat);

			if (job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				stat = JOBS_UpdateJob(current_job, &update_info, XNULL);
				XERR_OK_AB(stat);
			}
		}
	} while ((num_returned > 0) && (is_dirty == XFALSE));

	/* Release the iterator.*/
	if (itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsOnlyTunerMissing(_in_ RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET*  p_config_set)
/*!<
   \Description: Returns TRUE a only a tuner is missing in the configuration.
   If tuner is not missing or configuration doesn't have other resources
   as well, returns FALSE.
   \Parameters:
   \- p_config_set : Pointer to the configuration.
   \Returns: See description.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsOnlyTunerMissing) int i = 0;

	XBOOL	missing_tuner			= XFALSE;
	XBOOL	missing_other_resources = XFALSE;

	/* Assume only one configuration. */
	XDEBUG_ASSERT(p_config_set->num_of_configs <= 1);
	for (i = 0; i < p_config_set->configurations[0].list_size; ++i)
	{
		if (p_config_set->configurations->resources_list[i] == F_RCM_RESOURCE_TYPE_TUNER)
		{
			missing_tuner = XTRUE;
		}
		else
		{
			missing_other_resources = XTRUE;
		}
	}

	return CAST2BOOL((missing_tuner == XTRUE) && (missing_other_resources == XFALSE));
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE jobs_list[],
								  _out_ int                             *p_num_jobs)
/*!<
   \Description: Returns a list of jobs currently holding tuners. This list
   contains:
   1. Live jobs.
   2. Recordings in 'body'.
   3. DA jobs
   \Parameters:
   \- jobs_list : An array of jobs assumed to be at least
   RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS long.
   \- num_jobs:
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetDeniedInfoJobs)

	XSTATUS stat = X_OK;

	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT	tuner_trivial;
	/* Variables for OBC and view access */
	OBC								obc;
	VIEW_REFERENCE					*p_view_ref = XNULL;
	OBC_READ_ITERATOR				itr;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS							enable_stat = X_ERROR;
	XSTATUS							itr_stat	= X_ERROR;
	/* Iteration variables */
	int								num_returned;
	XBOOL							is_dirty;
	XRCM_JOB_HANDLE					job_handle;
	RCM_JOB							*p_job;
	RCM_JOB_TYPE					job_type;
	RCM_JOB_PROPERTY_VALUE			prop_val;
	XBOOL							add_job;

	/* view data setting */
	tuner_trivial.resource_identifier.resource_type			= F_RCM_RESOURCE_TYPE_TUNER;
	tuner_trivial.resource_identifier.host_id				= RCM_HOST_ID_ILLEGAL;
	tuner_trivial.resource_identifier.instance_id			= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	tuner_trivial.num_uses									= 1;
	tuner_trivial.use_assignments[0].resource_use.use_type	= E_RCM_USE_TYPE_TUNER_TRIVIAL;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &tuner_trivial);
	stat		= enable_stat;
	XERR_OK_AB(stat);

	itr_stat	= OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat		= itr_stat;
	XERR_OK_AB(stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if (num_returned > 0)
		{
			/* in default a job is not added to the list */
			add_job = XFALSE;

			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_job, &job_type);
			XERR_OK_AB(stat);

			if (job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_val);
				XERR_OK_AB(stat);

				if (prop_val.value.ucharVal == E_RECORD_STATE_BODY)
				{
					/* only recordings in body added to list */
					add_job = XTRUE;
				}
			}
			else if ((job_type == E_RCM_JOB_TYPE_LIVE) || (job_type == E_RCM_JOB_TYPE_DATA_ACQUISITION))
			{
				/* any live with tuner is added to list */
				add_job = XTRUE;
			}

			if (add_job)
			{
				if ((*p_num_jobs) >= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)
				{
					/* If there are no EITs on a channel with RB we might get many
					   recordings sharing a tuner in body. To avoid crashing the box
					        with an assert or memory violation - log an error and finish loop */
					XDEBUG_ERROR_1(0u, "Too many jobs %d. Suspicion: Late EIT on too many jobs", *p_num_jobs);
					break;
				}
				jobs_list[(*p_num_jobs)] = job_handle;
				++(*p_num_jobs);
			}
		}
	} while (num_returned > 0);

	XDEBUG_EXIT_POINT;

	if (itr_stat == X_OK)
	{
		stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (enable_stat == X_OK)
	{
		stat = OBC_View_Disable(p_view_ref->view);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (p_view_ref)
	{
		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}

PRVFUNC XSTATUS IsBeyondNominalEndTime(_in_ RCM_JOB*  p_job,
									   _out_ XBOOL                                   *p_is_beyon_nominal_end_time)
{
	XTIME					currentTime;
	XULONG					startTime;
	XULONG					endTime;
	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	propValue;

	XDEBUG_DEFINE_FUNC(IsBeyondNominalEndTime)

	stat = TDATE_GetCurrent(&currentTime);
	XERR_OK_AB(stat);

	/* get the time scale of the conflict -
	   the new booked event start and end time */
	stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	startTime = propValue.value.ulongVal;

	stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	endTime = startTime + MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

	if ((currentTime.time + MSEC_DURATION_TO_SEC(currentTime.milli)) > endTime)
	{
		*p_is_beyon_nominal_end_time = XTRUE;
	}
	else
	{
		*p_is_beyon_nominal_end_time = XFALSE;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XBOOL IsInterestingResourcesRelease(_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET*    p_released_set)
{
	XDEBUG_DEFINE_FUNC(IsInterestingResourcesRelease)

	XSTATUS stat = X_OK;
	/* Variables for OBC access */
	OBC								obc;
	OBC_READ_ITERATOR				itr;
	XSTATUS							itr_stat = X_ERROR;
	XBOOL							is_dirty;
	int								num_returned;
	/* Variables for jobs iteration */
	XRCM_JOB_HANDLE					job_handle;
	RCM_JOB							*p_job;
	JOB_REQUIREMENT					job_requirement;
	/* Variables for requirement browsing */
	int								config_idx;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_tuner_resource;
	/* return value */
	XBOOL							result = XFALSE;

	stat = RESOURCES_SET_FindResource(p_released_set, &any_tuner_id, &p_tuner_resource);
	XERR_OK_AB(stat);

	if (!p_tuner_resource)
	{
		return XFALSE;
	}

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	itr_stat	= OBC_View_GetIterator(obc, XNULL, &itr);
	stat		= itr_stat;
	XERR_OK_AB(stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if (num_returned > 0)
		{
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetRequiredResourcesOnly(p_job, &job_requirement);
			XERR_OK_AB(stat);

			for (config_idx = 0; config_idx < job_requirement.num_configs; ++config_idx)
			{
				stat = RESOURCES_SET_FindResource(&(job_requirement.configs[config_idx].resources), &any_tuner_id, &p_tuner_resource);
				XERR_OK_AB(stat);

				if (p_tuner_resource)
				{
					XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Job 0x%lx is waiting for tuner", job_handle);
					result = XTRUE;
				}
			}
		}
	} while (num_returned > 0 && result == XFALSE);

	XDEBUG_EXIT_POINT;

	if (itr_stat == X_OK)
	{
		stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat != X_OK)
	{
		result = XFALSE;
	}

	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsNotLogicallyHoldingTuner(_in_ XRCM_JOB_HANDLE job_handle,
										 _in_ void                            *p_data)
/*!<
   \Description: Returns XTRUE if job is not logically holding a tuner, XFALSE otherwise.
   \Parameters:
   \- job_handle : Job to check.
   \- p_Data : Filter additional data.
   \Returns: See description
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsNotLogicallyHoldingTuner) XBOOL is_logically_holding = XFALSE;

	XSTATUS stat = X_OK;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) p_data;

	stat = IsTunerLogicallyHolding(job_handle, &is_logically_holding);
	XDEBUG_ASSERT(X_OK == stat);

	USE_STAT(stat)     /* avoid warning in non-debug version */

	/* If job is logically holding a tuner we want it filtered out */
	return CAST2BOOL(XFALSE == is_logically_holding);
}

PRVFUNC XBOOL IsDependantWithMonitoredLive(_in_ XRCM_JOB_HANDLE job_handle,
										   _in_ void*           p_data)
{
	XDEBUG_DEFINE_FUNC(IsDependantWithMonitoredLive)

	XSTATUS stat = X_OK;
	XBOOL			canShare				= XFALSE;
	XRCM_JOB_HANDLE monitored_job_handle	= *((XRCM_JOB_HANDLE *) p_data);

	if (XRCM_JOB_HANDLE_ILLEGAL == monitored_job_handle)
	{
		XDEBUG_WARNING_0(0u, "Invalid monitored live handle");
	}
	else
	{
		stat = TUNER_INSTANCE_CanShareInstance(job_handle, monitored_job_handle, &canShare);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return canShare;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsActiveRecSharingWithMonitoredLive(_in_ XRCM_JOB_HANDLE job_handle,
												  _in_ void                            *p_data)
/*!<
        \Description: Returns XTRUE if active recording in BODY is sharing its tuner with
        the monitored live viewing, XFALSE otherwise. RB is not consider as active
        recording in BODY and it is filtered out.If the live is dummy than  it has
        no tuner and the function returns XFALSE.
        \Parameters:
   \- job_handle : Job to check.
   \- p_Data : Filter additional data.
        \Returns: See description
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsActiveRecSharingWithMonitoredLive)

	XSTATUS stat = X_OK;

	RCM_JOB								*p_job = XNULL;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;

	RCM_RESOURCE_INSTANCE_ID			job_tuner_id	= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	RCM_RESOURCE_INSTANCE_ID			live_tuner_id	= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

	XBOOL								result = XFALSE;

	RCM_JOB_PROPERTY_VALUE				propValue;

	RCM_JOB_TYPE						job_type				= E_RCM_JOB_TYPE_UNDEF;
	XRCM_JOB_HANDLE						monitored_job_handle	= *((XRCM_JOB_HANDLE *) p_data);

	if (XRCM_JOB_HANDLE_ILLEGAL == monitored_job_handle)
	{
		XDEBUG_WARNING_0(0u, "Invalid monitored live handle");
	}
	else
	{
		/* Implementation of 15196. If job is not in BODY then it is not relevant.*/
		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		if (job_type == E_RCM_JOB_TYPE_RECORDING)
		{
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &propValue);
			XERR_OK_AB(stat);

			if ((int) (propValue.value.ucharVal) == E_RECORD_STATE_BODY)
			{
				/* Get the tuner id used by the job to check */
				stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
				XERR_OK_AB(stat);

				stat = RESOURCES_SET_FindResource(&job_assignment, &any_tuner_id, &p_resource);
				XERR_OK_AB(stat);

				XDEBUG_ASSERT((XNULL != p_resource) && (1 == p_resource->num_uses) && (E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_resource->use_assignments[0].state));

				job_tuner_id = p_resource->resource_identifier.instance_id;

				/* Get the tuner id used by the monitored live */
				stat = JOBS_GetJobByHandle(monitored_job_handle, &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
				XERR_OK_AB(stat);

				stat = RESOURCES_SET_FindResource(&job_assignment, &any_tuner_id, &p_resource);
				XERR_OK_AB(stat);
				if (p_resource == XNULL)
				{
					XBOOL is_dummy = XFALSE;
					stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
					XERR_OK_AB(stat);
					XDEBUG_LOW_REPORT_1(0u, "Dummy monitored job 0x%lx has no tuner", monitored_job_handle);

					/* Regular monitored job must have a tuner */
					XDEBUG_ASSERT(XTRUE == is_dummy);
				}
				else
				{
					live_tuner_id = p_resource->resource_identifier.instance_id;
				}

				/* Job is an active recording. Let it pass through the filter if it is sharing with live */
				result = (live_tuner_id == job_tuner_id) ? XTRUE : XFALSE;
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u, "Job 0x%lx is not in body", job_handle);
			}
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx is not a recording job job type = %d", job_handle, job_type);
		}
	}

	XDEBUG_EXIT_POINT;
	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CanShareWithCurrentRecording(_in_ XRCM_JOB_HANDLE 	   job_handle,
											 _in_ MONITORED_JOB_SET   *p_monitored_job_set,
											 _out_ XBOOL              *p_can_share)
/*!<
   \Description: Checks if the given job can share tuner with current recordings
   in the system.
   \Parameters:
   \- job_handle : The given job to be checked.
   \- p_can_share : True if the given job can share tuner with current
   recordings in the system, otherwise false.
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CanShareWithCurrentRecording)

	XSTATUS stat = X_OK;
	OBC					obc				= XNULL;
	VIEW_REFERENCE		*p_view_ref		= XNULL;
	OBC_READ_ITERATOR	itr				= XNULL;
	XRCM_JOB_HANDLE		current_job		= XRCM_JOB_HANDLE_ILLEGAL;
	int					num_returned	= 1;
	XBOOL				is_dirty;
	int 				i = 0;
	XBOOL 				is_recording_shared = XTRUE;
			   
	/* safe init*/
	*p_can_share = XFALSE;

	/* Get view reference */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_RECORDINGS_ID, &p_view_ref);
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_AB(stat);
	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if (num_returned > 0)
		{
			stat = TUNER_INSTANCE_CanShareInstance(job_handle, current_job, p_can_share);
			XERR_OK_AB(stat);

			if (*p_can_share == XTRUE)
			{
				for(;i < p_monitored_job_set->num_jobs;i++)
				{
				   if(p_monitored_job_set->jobs[i] != job_handle)
				   {
					  XBOOL is_same_service = XFALSE;
				
					  stat = JOBS_IsSameService (current_job, p_monitored_job_set->jobs[i], &is_same_service);
					  XERR_OK_AB(stat);
				
					  if(is_same_service == XTRUE)
					  {
						 is_recording_shared = XFALSE;
						 break;
					  }
				   }
				}
				
				if(is_recording_shared == XTRUE)
				{
					XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx can share with current recording 0x%lx", job_handle, current_job);
					break;
				}
			}
		}
	} while ((num_returned > 0) && (is_dirty == XFALSE));

	if (itr != XNULL)
	{
		OBC_View_ReleaseIterator(itr);
	}
	if (p_view_ref != XNULL)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   Description: Returns current tuning options taking into considiration events
   one minute ahead (while XRCM_GetTuneOptions is based on current time only)
   Can return NONE or list of jobs (also ones not part of the affecting query)
   Takes into consideration first the current time status, only in case there
   is no tuning limitation in current time then takes into consideration status
   of following minute ahead.
   Will not return channels which will not be viewable in the upcoming minute.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetRecommendedTuneOptions(_in_ TUNER_IMM_CONFLICT*   p_conf,
										  _out_ RCM_JOB_HANDLE_SET      *p_tuneOptionJobs)
{
	XDEBUG_DEFINE_FUNC(GetRecommendedTuneOptions)

	XSTATUS stat = X_OK;
	XSTATUS						enable_stat = X_ERROR;
	XRCM_TUNE_OPTIONS			tune_options;
	XRCM_JOB_HANDLE				job_handle;
	VIEW_REFERENCE				*p_view_ref = XNULL;
	OBC_READ_ITERATOR			itr			= XNULL;
	TUNER_IMM_CONF_VIEW_DATA	data;
	int							num_returned;
	XBOOL						is_dirty;
	XBOOL						is_viewable;
	XLOCATOR					dest;

	p_tuneOptionJobs->size = 0;

	/* get first results of XRCM_GetTuneOptions  */
	/* create default decoder */
	stat = RCM_DEST_LOCATOR_MakeFromDestId(0, &dest);
	XERR_OK_AB(stat);

	stat = RCM_PROJ_GetTuneOptions(&dest, &tune_options, p_tuneOptionJobs->handles_arr);
	XERR_OK_AB(stat);

	/* if no tuning limitation in current time check one minute before: */
	if (tune_options.state == E_XRCM_TUNE_OPTION_STATE_ANY)
	{
		/* get affecting jobs sorted by priority */
		data.info_flag		= F_REC_TUNER_IMM_CONF_AFFECTING;
		data.prop_handle	= p_conf->conf_info.rec_job_prop_handle[p_conf->conf_info.current_use_handle];

		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(stat);

		enable_stat = OBC_View_Enable(p_view_ref->view, p_conf->conf_info.obc, XNULL, &data);
		XERR_OK_AB(enable_stat);

		stat = OBC_View_GetIterator(p_conf->conf_info.obc, p_view_ref->view, &itr);
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		while (num_returned > 0)
		{
			/* remove jobs which are on same service as exclusive recordings */
			is_viewable = IsChannelViewable(job_handle);

			if (is_viewable)
			{
				/* job offered as tune option */
				p_tuneOptionJobs->handles_arr[p_tuneOptionJobs->size] = job_handle;
				XERR_OK_AB(stat);
				p_tuneOptionJobs->size++;
				XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Job 0x%lx offered for tune", job_handle);
			}

			stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
		}
	}
	else
	{
		/* return tune options by current time only */
		p_tuneOptionJobs->size = tune_options.tune_options_num;
	}

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

	if (p_view_ref != XNULL)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*
   Description: returns whether the recording channel is viewable or not.
   Channel is considered not viewable if the recording is exclusive i.e. can't
   share a tuner with other jobs (manual rec, BG in DD)
   or if there is other current recording on that channel which is exclusive.
*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsChannelViewable(_in_ XRCM_JOB_HANDLE tuneOptionJob)
{
	XDEBUG_DEFINE_FUNC(IsChannelViewable)

	XSTATUS stat = X_OK;
	XSTATUS					enable_stat = X_ERROR;
	OBC						obc			= XNULL;
	VIEW_REFERENCE			*p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr			= XNULL;
	int						num_returned;
	XBOOL					is_dirty;
	XBOOL					not_viewable	= XTRUE;
	XBOOL					use_dummy		= XFALSE;
	XBOOL					is_exclusive;
	XBOOL					same_service;
	XRCM_JOB_HANDLE			current_rec;
	RCM_JOB					*p_job	= XNULL;
	RCM_JOB					*p_rec	= XNULL;
	RCM_JOB_TYPE			job_type;
	XTIME					current_time;
	XULONG					currentTime;
	XULONG					startTime;
	XULONG					endTime;
	RCM_JOB_PROPERTY_VALUE	propValue;

	stat = JOBS_GetJobByHandle(tuneOptionJob, &p_job);
	XERR_OK_AB(stat);

	not_viewable = TUNER_IsExclusiveRecording(p_job);
	XERR_OK_AB(stat);

	if (!not_viewable)
	{
		stat = RCM_CONTEXT_GetCurrentOBC(&obc);
		XERR_OK_AB(stat);

		/* Get view reference */
		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_PARTICPATING_JOBS_IN_IMM_TUNER_CONFLICT_VIEW_ID, &p_view_ref);
		XERR_OK_AB(stat);

		/* Enable the view */
		enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &use_dummy);
		XERR_OK_AB(enable_stat);

		stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext(itr, 1, &current_rec, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		while (num_returned > 0)
		{
			stat = JOBS_GetJobByHandle(current_rec, &p_rec);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_rec, &job_type);
			XERR_OK_AB(stat);

			if (job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
				XERR_OK_AB(stat);
				startTime = propValue.value.ulongVal;

				stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
				XERR_OK_AB(stat);
				endTime = startTime + MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

				stat = TDATE_GetCurrent(&current_time);
				XERR_OK_AB(stat);
				currentTime = current_time.time + MSEC_DURATION_TO_SEC(current_time.milli);

				/* current recording */
				if ((startTime <= currentTime) && (endTime > currentTime))
				{
					XDEBUG_LOW_REPORT_1(0u, "0x%lx is current recording", current_rec);

					is_exclusive = TUNER_IsExclusiveRecording(p_rec);
					XERR_OK_AB(stat);

					if (is_exclusive)
					{
						stat = JOBS_IsSameService(tuneOptionJob, current_rec, &same_service);
						XERR_OK_AB(stat);

						if (same_service)
						{
							XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx in same service with exclusive 0x%lx", tuneOptionJob, current_rec);
							not_viewable = XTRUE;
						}
					}
				}
			}

			stat = OBC_Iterator_GetNext(itr, 1, &current_rec, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "job  0x%lx is exclusive", tuneOptionJob);
	}

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

	if (p_view_ref != XNULL)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return CAST2BOOL(XFALSE == not_viewable);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsChannelChange(_in_ TUNER_IMM_CONFLICT*   p_this)
/*!<
   \Description: returns TRUE if the conflict triggering involved channel
   change rule violation, FALSE otherwise
   \Parameters:
   \- p_this : The conflict
   \Returns: XTRUE or XFALSE
 \*---------------------------------------------------------------------------*/
{
	return CAST2BOOL(p_this->conf_info.prev_live_in_channel_change != XRCM_JOB_HANDLE_ILLEGAL);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsLiveAssign(_in_ TUNER_IMM_CONFLICT*   p_this)
/*!<
   \Description: returns TRUE if the conflict was triggered by trying to assign
                                resources to a live job, XFALSE otherwise
   \Parameters:
   \- p_this : The conflict
   \Returns: XTRUE or XFALSE
 \*---------------------------------------------------------------------------*/
{
	return CAST2BOOL(p_this->conf_info.job_in_assign_type == E_RCM_JOB_TYPE_LIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UpdateConflictWithNewLiveOnSameService(_in_ XRCM_JOB_HANDLE old_live_job,
													   _in_ XRCM_JOB_HANDLE new_live_job)
/*!<
   \Description: When there is a channel change on the same service of the
                                monitored-live-job of an open conflict, we replaces the monitored-live-job
                                of the conflict with the handle of the new live job.
                                The replacement is required so the RCM will be able to continue manage the
                                conflict correctly. When returning from this function the data field
                                'p_this->conf_info.conf_info_monitored_job_set.jobs[0]' of p_this is updated.
   \Parameters:
   \- old_live_job : The old live job.
   \- new_live_job : The new live job.
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateConflictWithNewLiveOnSameService)

	XSTATUS stat = X_OK;
	XBOOL	is_protected		= XFALSE;
	XBOOL	is_boosted			= XFALSE;
	XBOOL	is_terminated		= XFALSE;
	XBOOL	is_force_processed	= XFALSE;
	RCM_JOB *p_job				= XNULL;

	/* CQ93810, The PROTECTED property of the new live should be the same
	   as of the old live.
	   Later CQs - New live job on same tuner should copy other attributes of the
	   old live. Copy "Boosted", "Force Processed" and "Term".
	 */
	stat = JOBS_GetJobByHandle(old_live_job, &p_job);
	XERR_OK_AB(stat);

	/* Copy "Terminated" flag from old live */
	stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_terminated);
	XERR_OK_AB(stat);
	stat = UpdateJobBoolProp(new_live_job, E_LIVE_JR_TERM, is_terminated);
	XERR_OK_AB(stat);

	/* Copy "Force processed" flag from old live */
	stat = JOB_GetPropBool(p_job, E_LIVE_PROP_FORCE_PROCESSED, PROP_USE_ILLEGAL, &is_force_processed);
	XERR_OK_AB(stat);
	stat = UpdateJobBoolProp(new_live_job, E_LIVE_PROP_FORCE_PROCESSED, is_force_processed);
	XERR_OK_AB(stat);

	/* Copy "boosted" flag from old live */
	stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_BOOSTED, PROP_USE_ILLEGAL, &is_boosted);
	XERR_OK_AB(stat);
	stat = UpdateJobBoolProp(new_live_job, E_LIVE_PROP_IS_BOOSTED, is_boosted);
	XERR_OK_AB(stat);

	/* Copy "protected" flag from old live */
	stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_PROTECTED, PROP_USE_ILLEGAL, &is_protected);
	XERR_OK_AB(stat);
	stat = UpdateJobBoolProp(new_live_job, E_LIVE_PROP_IS_PROTECTED, is_protected);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_6(0u,
						"old live 0x%lx new live 0x%lx jr_term %d force processed %d boosted %d protected %d",
						old_live_job,
						new_live_job,
						is_terminated,
						is_force_processed,
						is_boosted,
						is_protected);

	if (is_protected == XTRUE)
	{
		/* set old live to not protected */
		stat = UpdateJobBoolProp(old_live_job, E_LIVE_PROP_IS_PROTECTED, XFALSE);
		XERR_OK_AB(stat);
		/* CQ 95595 - ensure that the old live is not boosted anymore,
		   in case that EPG will close the conflict session without commit any
		   resolution.*/
		stat = UpdateJobBoolProp(old_live_job, E_LIVE_PROP_IS_BOOSTED, XFALSE);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "old job 0x%lx is not protected and not boosted any more", old_live_job);
	}

	stat = UpdateJobBoolProp(new_live_job, E_LIVE_PROP_IS_CC_SAME_SERVICE, XTRUE);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC E_TUNER_CONF_STATE CalculateNewState(_in_ TUNER_IMM_CONFLICT*      p_this,
											 _in_ E_TUNER_CONF_INP fsm_inp,
											 _out_ E_TUNER_CONF_ACTION                     *p_action)
/*!<
   \Description: Returns the new state of the conflict according to current
                                state and the given input.
   \Parameters:
   \- p_this : The conflict.
   \- new_job : The new input.
   \- p_action : The action that should be done as a result of the given input
        and the current state. Note: p_action may be XNULL (when no action is needed).
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CalculateNewState)

	E_TUNER_CONF_STATE new_state = E_TUNER_CONF_STATE_UNDEF;
	/* For debug only */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	E_TUNER_CONF_STATE old_state = E_TUNER_CONF_STATE_UNDEF;
	old_state = p_this->state;
#endif

	if (p_action != XNULL)
	{
		*p_action = E_TUNER_CONF_ACTION_UNDEF;
	}

	switch (fsm_inp)
	{
	case E_TUNER_CONF_INP_NO_CONFLICT:
		switch (p_this->state)
		{
		case E_TUNER_CONF_STATE_UNDEF:
			new_state = E_TUNER_CONF_STATE_TERMINATED;
			break;

		default:
			XDEBUG_ERROR_1(0u, "Input E_TUNER_CONF_INP_NO_CONFLICT occured while conflict is in state %d", p_this->state);
			XDEBUG_ASSERT_ZERO("E_TUNER_CONF_INP_NO_CONFLICT is not expected in current state");
			break;
		}
		break;

	case E_TUNER_CONF_INP_CONFLICT_DETECTED:
		switch (p_this->state)
		{
		case E_TUNER_CONF_STATE_UNDEF:
			new_state = E_TUNER_CONF_STATE_REFERENCED_EXISTS;
			break;

		default:
			XDEBUG_ERROR_1(0u, "Input E_TUNER_CONF_INP_CONFLICT_DETECTED occured while conflict is in state %d", p_this->state);
			XDEBUG_ASSERT_ZERO("E_TUNER_CONF_INP_CONFLICT_DETECTED is not expected in current state");
			break;
		}
		break;

	case E_TUNER_CONF_INP_LIVE_TERM:
		switch (p_this->state)
		{
		case E_TUNER_CONF_STATE_REFERENCED_EXISTS:
			new_state = E_TUNER_CONF_STATE_REFERENCED_RESOLVED;
			XDEBUG_ASSERT(p_action != XNULL);
			*p_action = E_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION;
			break;
		case E_TUNER_CONF_STATE_REFERENCED_MONITORED:
			new_state = E_TUNER_CONF_STATE_REFERENCED_RESOLVED;
			break;
		case E_TUNER_CONF_STATE_MONITORED:
			new_state = E_TUNER_CONF_STATE_TERMINATED;
			break;

		default:
			XDEBUG_ERROR_1(0u, "Input E_TUNER_CONF_INP_LIVE_TERM occured while conflict is in state %d", p_this->state);
			XDEBUG_ASSERT_ZERO("E_TUNER_CONF_INP_LIVE_TERM is not expected in current state");
			break;
		}
		break;

	case E_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED:
		switch (p_this->state)
		{
		case E_TUNER_CONF_STATE_REFERENCED_EXISTS:
			new_state = E_TUNER_CONF_STATE_REFERENCED_RESOLVED;
			XDEBUG_ASSERT(p_action != XNULL);
			*p_action = E_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED;
			XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
			break;

		case E_TUNER_CONF_STATE_REFERENCED_MONITORED:
			new_state = E_TUNER_CONF_STATE_REFERENCED_RESOLVED;
			XDEBUG_ASSERT(p_action != XNULL);
			*p_action = E_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB;
			XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
			break;

		case E_TUNER_CONF_STATE_MONITORED:
			new_state = E_TUNER_CONF_STATE_TERMINATED;
			XDEBUG_ASSERT(p_action != XNULL);
			*p_action = E_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB;
			XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
			break;
		default:
			XDEBUG_ERROR_1(0u, "Input E_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED occured while conflict is in state %d", p_this->state);
			XDEBUG_ASSERT_ZERO("E_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED is not expected in current state");
			break;
		}
		break;

	case E_TUNER_CONF_INP_LIVE_CANCELLED:
		switch (p_this->state)
		{
		case E_TUNER_CONF_STATE_REFERENCED_EXISTS:
			new_state = E_TUNER_CONF_STATE_REFERENCED_MONITORED;
			break;

		case E_TUNER_CONF_STATE_REFERENCED_RESOLVED:
			new_state = p_this->state;

			XDEBUG_LOW_REPORT_1(0u, "Input LIVE_CANCELLED, while the confclict is REFERENCED_RESOLVED new state remains as old state %d", new_state);
			break;

		default:
			XDEBUG_ERROR_1(0u, "Input E_TUNER_CONF_INP_LIVE_CANCELLED occured while conflict is in state %d", p_this->state);
			XDEBUG_ASSERT_ZERO("E_TUNER_CONF_INP_LIVE_CANCELLED is not expected in current state");
			break;
		}
		break;

	case E_TUNER_CONF_INP_RELEASE_HANDLE:
		switch (p_this->state)
		{
		case E_TUNER_CONF_STATE_REFERENCED_EXISTS:
		case E_TUNER_CONF_STATE_REFERENCED_RESOLVED:

			new_state	= E_TUNER_CONF_STATE_TERMINATED;
			*p_action	= E_TUNER_CONF_ACTION_UNBOOST_REPROTECT_MONITORED;
			break;

		case E_TUNER_CONF_STATE_REFERENCED_MONITORED:
			new_state = E_TUNER_CONF_STATE_MONITORED;
			break;

		default:
			XDEBUG_ERROR_1(0u, "Input E_TUNER_CONF_INP_RELEASE_HANDLE occured while conflict is in state %d", p_this->state);
			XDEBUG_ASSERT_ZERO("E_TUNER_CONF_INP_RELEASE_HANDLE is not expected in current state");
			break;
		}
		break;
	default:
		XDEBUG_ERROR_2(0u, "fsm input = %d, current state = %d", fsm_inp, p_this->state);
		break;
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_4(0u, "Conflict 0x%lx, old state = %d, input = %d  new state = %d", p_this->abstract_conflict.external_handle, old_state, fsm_inp, new_state);
#endif
	return new_state;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsUpdateDue2ChannleChangeOnSameService(_in_ XRCM_JOB_HANDLE monitored_hndl,
													   _in_ EXTENDED_CONFLICT_INFO          *p_info,
													   _out_ XBOOL                                           *p_cc_same_service)
/*!<
   \Description: Checks if it is channel change context, and if the new live is on
   same service as monitored_hndl.

   \Parameters:
   \- monitored_hndl : Handle of the monitored handle.
   \- p_info : Information about the update context.
   \- p_cc_same_service : XTRUE if we are in channel cahnge context and
   new live is on same service as monitored job.
   Otherwise, XFALSE.
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsUpdateDue2ChannleChangeOnSameService)

	XSTATUS stat = X_OK;
	RCM_JOB_TYPE			job_type;
	RCM_JOB					*p_job;
	int						i = 0;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;

	*p_cc_same_service = XFALSE;

	if ((p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_ASSIGN) && (p_info->rm_info.type == E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES))
	{
		/* Check if this is a live job.*/
		stat = JOBS_GetJobByHandle(p_info->coordinator_info.job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		if (job_type == E_RCM_JOB_TYPE_LIVE)
		{
			for (i = 0; i < p_info->rm_info.info.violated_set.num_violated_rules; i++)
			{
				if (p_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_CHANNEL_CHANGE)
				{
					/* Get monitored information.*/
					stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
					XERR_OK_AB(stat);

					if ((job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) != 0)
					{
						stat = JOBS_IsSameService(monitored_hndl, p_info->coordinator_info.job_handle, p_cc_same_service);
						XERR_OK_AB(stat);

						XDEBUG_LOW_REPORT_2(0u, "current monitored job 0x%lx new live job on same service 0x%lx", monitored_hndl, p_info->coordinator_info.job_handle);
					}
/* to avoid warning of 'empty body in an else-statement' */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
					else
					{
						XDEBUG_LOW_REPORT_1(0u, "live job 0x%lx is has no monitoring strategy", p_info->coordinator_info.job_handle);
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_0(0u, "No channel change");
				}
			}            /* for */
		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u, "New job is not live");
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Update cause is not assign");
	}

#else
				}   /* if p_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_CHANNEL_CHANGE*/
			}       /*for */
		}           /*if ( job_type == E_RCM_JOB_TYPE_LIVE )*/
	}               /*if ( (p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_ASSIGN) &&
	                              (p_info->rm_info.type == E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES) )*/
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}
