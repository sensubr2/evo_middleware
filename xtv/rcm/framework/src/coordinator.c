/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* project include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "rcm.h"
#include "rcm_if.h"
#include "rcm_common.h"
#include "rcm_proj_funcs.h"
#include "cm_api.h"
#include "configurator.h"
#include "fw_configurator_funcs.h"
#include "job.h"
#include "jobs_api.h"
#include "rm_api.h"
#include "array_list.h"
#include "xporting.h"
#include "xtvtypes.h" /*for RCM_JobGetConId function */
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "observed_container.h"
#include "contexts_manager.h"
#include "xmwinit.h" /* For sending asynchronous messages */
#include "obc_views.h"
#include "watcher.h"
#include "resource_uses.h"
#include "rcm_mem_allocator.h"
#include "rcm_version.h"
#include "type2str.h"	
#include "pvr_type2str.h"
#include "x37_psched.h"
#include "xdevman_xtv.h"
#include "live_job.h"

#ifdef TEST_TIME
#include "async_queue.h"
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(RCM)
XDEBUG_DEFINE_FILE ("coordinator.c", RCM)
#define _FILE_NAME_		"coordinator"

/* version string definitions */
#define RCM_COMPONENT_STR   "RCM"

#define RCM_FATAL_ERROR     (999)

/* Update cache definitions */
#define RCM_MAX_BATCH_SESSIONS       (3)
#define PRINTED_CACHE_SIZE			 (40)

/* Macro that return XSTATUS_NOT_INITIALIZED if RCM_INIT_STAGE is smaller then
given stage */
#define CHECK_RCM_INIT_STAGE(stage) if( stage > InitStage ) return XSTATUS_NOT_INITIALIZED

/* Macro for that returns a string representation for XSTATUS values */
#define STAT_TO_STRING	((stat == X_OK) ? "OK" : "ERROR")

#define DEBUG_ERR_STAT(stat) if (stat != X_OK) { \
	XDEBUG_ERROR_2(0u, "stat 0x%x %s", stat, ErrToString (stat)); }

#define RCM_MAX_CREATE_PARAMS		(10)
#define RCM_JOB_PARAMS_CLONE_INDEX	RCM_JOB_PARAMS_CLONE_HANDLE - 1

/* Maximum size of a XDEBUG_TRACE message. It's project dependent 253 or 197
Assuming header of 30-40 char we'll define it as 210  */
#define MAX_XDEBUG_TRACE_MSGSIZE			(210)

#define HANDLE_STRLENGTH			(16)

/* Tuner insertion\removal message notifications Immediate messages definitions */
#define MSG_INFO_FE_TYPE			info.l[0]
#define MSG_INFO_NOTIFY_EVENT		info.l[1]

#ifdef USE_OSAL_INTERFACE_API
#define RCM_AcquireSemaphore()   RCM_LockMutex();
#define RCM_ReleaseSemaphore()   RCM_UnlockMutex();
#endif

PUBFUNC XSTATUS RCM_SetJobCreationParam(
                    _in_ RCM_JOB_PARAMS_HANDLE           param_bag,
                    _in_ RCM_JOB_CREATION_PARAM_TYPE     param_type,
                    _in_ XDATA                           *param_value);

#ifndef USE_OSAL_INTERFACE_API
typedef struct _RCM_SYNC_DATA
{
	/* Semaphore variables */
	void	*sem_handle;

	/* when this is true, a task that tries to reenter the RCM will succeed */
	XBOOL	allow_task_reentrance;

	/* it is set to 0, because currently xporting.h defines that task id cannot be 0. */
	XULONG	current_task_id;

	/* number of times that the RCM was entered (it can enter more than one time if
	it is the same task and allow_task_reentrance is set to true) */
	int		num_entrees;
} RCM_SYNC_DATA;
#endif

/* old-style conflict information to be used in arrays */
typedef struct _CONFLICT_INFO_ENTRY
{
	/* Conflict info */
	CONFLICT_INFO conflict_info;
	/* Boolean denoting whether the entry is free for use or not. If the value is
	XTRUE then the entry is free for use, otherwise it is already occupied */
	XBOOL is_free;
} CONFLICT_INFO_ENTRY;

/*! @brief  Information used for creating a job */
typedef struct _JOB_PBAG_PARAMS
{
	RCM_JOB_TYPE			type; /*!< @brief Job type */
	RCM_CLIENT_HANDLE		client; /*!< @brief client handle */
	/*! @brief Program id of matching entry in catalog.
	Relevant only for E_RCM_JOB_TYPE_RECORDING and E_RCM_JOB_TYPE_CDL*/
	XPROGRAM_ID				prog_id;

	/* Relevant only for E_RCM_JOB_TYPE_CDL*/
    XPROGHANDLE				prog_handle; 	/*!< @brief program handle */

	/*! @brief RB handle of the Review Buffer.
	Relevant only for E_RCM_JOB_TYPE_REVIEW_BUFFER*/
	XPVR_RB_HANDLE		rb_handle;

	/* Relevant only for E_RCM_JOB_TYPE_LIVE and E_RCM_JOB_TYPE_DA*/
	XLOCATOR			*p_source; /*!< @brief Pointer to source locator {SIZECONST(1)} */
	XLOCATOR			*p_dest; /*!< @brief Pointer to destination locator {SIZECONST(1)} */
	E_JOB_PRIORITY		pre_request_priority; /*!< @brief The job's priority before tuner assignment*/
	RCM_STREAMING_TYPE	streaming_type;

	/* Relevant only for E_RCM_JOB_TYPE_LIVE */
	XULONG				strategy; /*!< @brief Bit mask of XPVR_LIVE_STRATEGY */
	E_JOB_PRIORITY		post_request_priority; /*!< @brief The live job's priority after tuner assignment */
	/*! @brief  Tuner host id. Used when the strategy indicates a specific tuner */
	RCM_HOST_ID					host_id;
	/*! @brief  Tuner instance id. Used when the strategy indicates a specific tuner */
	RCM_RESOURCE_INSTANCE_ID	specific_tuner_physical_id;

	XFRONTEND_TYPE		        frontend_type;
    E_RCM_LIVE_PLAY_TYPE        live_play_type;
	XCATHANDLE 			db_handle;
	/*! @brief LIVE job subtype to differentiate between main, pip and fcz live */
	E_RCM_LIVEJOB_TYPE			live_job_subtype;

} JOB_PBAG_PARAMS;

/* old-style job params information to be used in arrays */
typedef struct _JOB_PARAMS_ENTRY
{
	/* job params pbag info */
	JOB_PBAG_PARAMS job_params;
	/* Boolean denoting whether the entry is free for use or not. If the value is
	XTRUE then the entry is free for use, otherwise it is already occupied */
	XBOOL is_free;
} JOB_PARAMS_ENTRY;

/* RCM conflict resolver */
typedef struct _CONFLICT_RESOLVER
{
	XCLIENT_ID client_id; /* XCLIENT_ID of resolver for communicating with it */
	XRCM_RESOLVER_PARAMS_HANDLE	params; /* Additional resovler parameters */
} CONFLICT_RESOLVER;

/*! Types of RCM init stages. */
typedef enum _RCM_INIT_STAGE
{
	E_RCM_INIT_STAGE_NONE	= 0,
	E_RCM_INIT_STAGE_0, /*!< RCM_Init is in process */
	E_RCM_INIT_STAGE_1, /*!< RCM_Init was finished */
	E_RCM_INIT_STAGE_2, /*!< RCM_EnterMode(LIVE) was finished */
	E_RCM_INIT_STAGE_3 /*!< RCM_EnterMode(PVR) was finished */
} RCM_INIT_STAGE;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string for WHAT.COM */
const char *RCM_VersionString =
                XTVSER_VERSION_STRING(RCM_COMPONENT_STR, RCM_VERSION);

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* ArrayList for holding update caches */
static ARRAY_LIST		 UpdateSessionPool;

AL_PRE_INIT_MACRO(RCM_UPDATE_SESSION, RCM_MAX_BATCH_SESSIONS, updateCacheBuffer)

#ifdef USE_OSAL_INTERFACE_API
static OSAL_MUTEX rcm_live_mode_access_mutex;
#else
static RCM_SYNC_DATA	SyncData;
#endif

/* Clients that receive asynchronous messages */
static RCM_IO_CLIENT IoClients[MAX_MESSAGES_CLIENTS];
static int NumIoClients = 0;
static XBOOL UseCatSem = XTRUE; /* by default we're using the catalog handle.
									 But if the disk is not working, we use our own. */
static XBOOL ReplaceToCatSem = XFALSE;

/* RCM xclient id */
XCLIENT_ID rcm_xclient_id = XCLIENT_ILLEGAL_ID;

/* Defines the current mode of the system */
XSYSTEM_MODE_BITMASK rcm_current_mode = SYSTEM_MODE_LIVE_ONLY;

int RcmSessionId = 0;

/* The init stage of the RCM. */
static	RCM_INIT_STAGE	InitStage = E_RCM_INIT_STAGE_NONE;


/* Array for concurrent conflict checks. The entry array_index is the parameter bag handle */
static CONFLICT_INFO_ENTRY ConflictInfoArr[XRCM_MAX_CONFLICT_PARAMS];
static JOB_PARAMS_ENTRY JobParamsArr[RCM_MAX_CREATE_PARAMS];

XRCM_NOTIFY_CALLBACK ImmeConflictCBNotify;

/* Array of conflict resolvers */
static CONFLICT_RESOLVER ResolversArr[MAX_CLIENT_INSTANCES];
static int NumResolvers = 0; /* Number of resolvers in array */


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	typedef enum _IN_OUT_PRINT
	{
		OUT_PRINT =	0,
		IN_PRINT =	1
	} IN_OUT_PRINT;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT	
	/* variable to control accessing the device after calling RCM_StopDeviceActivity() */
	XBOOL stopDeviceActivity = XFALSE;
#endif

#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS UpdateSession_AddToCache(
									   _in_		RCM_UPDATE_SESSION		*p_cache,
									   _in_		XRCM_JOB_HANDLE			job,
									   _in_		RCM_JOB_UPDATE_INFO		*p_info);
#ifdef USE_OSAL_INTERFACE_API
PRVFUNC void RCM_InitMutex(void);
PRVFUNC XSTATUS RCM_LockMutex(void);
PRVFUNC XSTATUS RCM_UnlockMutex(void);
#else
PRVFUNC void RCM_InitSemaphore(void);
PRVFUNC XSTATUS RCM_AcquireSemaphore(void);
PRVFUNC XSTATUS RCM_ReleaseSemaphore(void);
#endif
PRVFUNC XSTATUS FindJobs(
                    _in_    JOB_SEARCH_DATA        *p_search_data,
                    _out_   XRCM_JOB_SET                *p_job_set);
PRVFUNC XSTATUS GetConflictInfo(
	_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
	_out_	CONFLICT_INFO			*p_info);
PRVFUNC void InternalConflictPbagInit(void);
PRVFUNC void InitConflictInfoEntry(CONFLICT_INFO_ENTRY *p_conf_info_entry);
PRVFUNC XSTATUS IsValidConflictParamBagIndex(int array_index);
PRVFUNC XULONG IndexToPbagHandle(int array_index);
PRVFUNC int PbagHandleIndex(XULONG bag_handle);

PRVFUNC void InternalJobParamsPbagInit(void);
PRVFUNC void InitJobParamasInfoEntry(JOB_PARAMS_ENTRY *p_conf_info_entry);
PRVFUNC XSTATUS IsValidJobParamsParamBagIndex(int array_index);
PRVFUNC RCM_JOB_TYPE GetJobTypeFromParamBag(_in_ int array_index);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void PrintUpdateSession(
	_in_ RCM_BATCH_UPDATE_HANDLE	handle,
	_in_ RCM_UPDATE_SESSION			*p_cache);
PRVFUNC char* ErrToString(XULONG err);
	PRVFUNC void RCM_JOB_INFO_Print(_in_ RCM_JOB_INFO	*p_info);
	PRVFUNC void RCM_JOB_UPDATE_INFO_Print(_in_ RCM_JOB_UPDATE_INFO	*p_info);
	PRVFUNC void RCM_JOB_FAIL_REASON_INFO_Print(_in_ RCM_JOB_FAIL_REASON_INFO	*p_info);
	PRVFUNC void RCM_RESOURCE_UPDATE_INFO_Print(_in_ RCM_RESOURCE_UPDATE_INFO	*p_info);

	PRVFUNC void XRCM_JOB_SET_Print(
		_in_ XRCM_JOB_SET *p_jobSet,
		_in_ IN_OUT_PRINT e_in_out);

	PRVFUNC void XRCM_TUNE_OPTIONS_Print(_in_ XRCM_TUNE_OPTIONS *p_tuneOption);
#else
PRVFUNC char* ErrToString(XULONG err);
#endif

#if !(XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/* define external variable to store status into, in order to avoid warnings
of unreferenced variables where status is not checked in non-debug versions */
XSTATUS nondebug_status = X_OK;
#endif

#if !(XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/* define external variable to store status into, in order to avoid warnings
of unreferenced variables where status is not checked in non-debug versions */
void* nondebug_ptr = XNULL;
#endif

/*****************************************************************************\
  \Functions bodies
\*===========================================================================*/

/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_Init(void)
{
    XDEBUG_DEFINE_FUNC(RCM_Init)

    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "Initializing RCM - step1 RCM Version %s", RCM_VERSION);

	#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
		XDEBUG_REGISTER(RCM,XFALSE,NORMAL_DEBUG,RCM_VERSION,XDEBUG_UNIT_TEST_NONE);
	#else
		XDEBUG_REGISTER(RCM,XTRUE,NORMAL_DEBUG,RCM_VERSION,XDEBUG_UNIT_TEST_NONE);
	#endif

	InitStage = E_RCM_INIT_STAGE_0;

#ifdef USE_OSAL_INTERFACE_API
    /* Create sync data mutex only once. */
    RCM_InitMutex();
#endif

    AL_INIT_MACRO( UpdateSessionPool, RCM_UPDATE_SESSION, RCM_MAX_BATCH_SESSIONS, updateCacheBuffer);

	stat = RCM_MEM_ALLOCATOR_Init();
	XERR_OK_AB(stat);

	/* initializing RCM utils, must precede init of other components */
	/* init of OBC */
	stat = OBC_Init();
	XERR_OK_AB(stat);

	stat = OBC_VIEWS_Init();
	XERR_OK_AB(stat);

	/* init of specific project config (obcs, views)
	must be called before CONTEXT init */
	RCM_PROJ_Init();

	/* create contexts obcs and views, must be called before JOBS Init */
	stat = RCM_CONTEXT_Init();
	XERR_OK_AB(stat);

	/* init of different sub-components. No constraints on order */
	stat = CM_Init();
	XERR_OK_AB(stat);
    stat = JOBS_Init();
	XERR_OK_AB(stat);
	stat = RM_Init();
	XERR_OK_AB(stat);

	/* Init data structures that are internal to the coordinator */
	InternalConflictPbagInit();
	InternalJobParamsPbagInit();

	XDEBUG_LOW_REPORT_1(0u, "XRCM_ERR_CANT_ALLOCATE code 0x%x", XRCM_ERR_CANT_ALLOCATE);
	XDEBUG_LOW_REPORT_1(0u, "XRCM_ERR_INVALID_PARAMS code 0x%x", XRCM_ERR_INVALID_PARAMS);
	XDEBUG_LOW_REPORT_1(0u, "XRCM_ERR_INVALID_HANDLE code 0x%x", XRCM_ERR_INVALID_HANDLE);

	InitStage = E_RCM_INIT_STAGE_1;
	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_1(0u, "stat: %s", STAT_TO_STRING );

    if ( stat != X_OK ) {
        InitStage = E_RCM_INIT_STAGE_0;
    }
	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_Run(void)
{
    XDEBUG_DEFINE_FUNC(RCM_Run)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_1);

	XDEBUG_EAPIENTER_0(0u, "Initializing RCM - step2");

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
    XERR_OK_GO (lock_stat);

	
    if (UseCatSem)   /* If PSC in fatal error there is no point to be registered as its client */
    {
	/* Register RCM as an XCLIENT with the PSC */
	stat = XCLIENT_Add((XUCHAR*)RCM_CLIENT_NAME, &rcm_xclient_id);
	XDEBUG_LOW_REPORT_2(0u, "Registered %s as xclient id %d", RCM_CLIENT_NAME, rcm_xclient_id);
    XERR_OK_GO(stat);
	}

	/* CONFIGURATOR_Init was changed to different initializations per modes - to support DVR-Lite.
	RCM_Run is called only in projects that do not support DVR-Lite, so here we initialize both modes at once. */
    stat = CONFIGURATOR_Init (SYSTEM_MODE_LIVE_ONLY);
    XERR_OK_GO(stat);
    stat = CONFIGURATOR_Init (SYSTEM_MODE_FULL_PVR);
    XERR_OK_GO(stat);

	RCM_PROJ_Run();

	/* dumping memory allocator statistics, assuming no more allocations are
	expected */
	RCM_MEM_ALLOCATOR_Dump();

	InitStage = E_RCM_INIT_STAGE_2;

	XDEBUG_EXIT_POINT;
    if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_EnterMode(
	_in_ XSYSTEM_MODE_BITMASK		mode,
	_in_ XSYSTEM_MODE_ACTION 		action,
	_in_ XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_ XULONG tag)
{
    XDEBUG_DEFINE_FUNC(RCM_EnterMode)
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_1);

	XDEBUG_LOW_REPORT_1(0u, "Initializing RCM - mode %d",mode);

	if (action == E_XMODE_ACTION_PREPARE) {
		stat = CONFIGURATOR_Init (mode);
		XERR_OK_GO(stat);
	}

	switch (mode) {
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_PREPARE) {
				if (InitStage < E_RCM_INIT_STAGE_2) {
				/* first initialization of live mode */
				stat = CONFIGURATOR_Init (mode);
				XERR_OK_GO(stat);
				}

				/* Don't use catalog-semaphore in live-mode */
				lock_stat = RCM_AcquireSemaphore();
				XERR_OK_GO (lock_stat);

				ReplaceToCatSem = XFALSE;

				if (lock_stat == X_OK)
				{
					/* Unlock the RCM module */
					RCM_ReleaseSemaphore();
				}
			}
			else if (action == E_XMODE_ACTION_RUN) {
				if (InitStage > E_RCM_INIT_STAGE_2) {
					/*revert from PVR to Live */

					/* Close catalog handle */
					RCM_PROJ_Close();

					/* Stop the watcher (internal RCM timer) */
					stat = CM_Term();
					XERR_OK_AB(stat);
				}

				/* From now on - most conflicts are not relevant (except of TIC, which is internally raised on a simple channel-change) 
				   Each conflict's object will use this rcm_current_mode var in order to set its relevancy. */
				rcm_current_mode = SYSTEM_MODE_LIVE_ONLY;

				InitStage = E_RCM_INIT_STAGE_2;
			}
			break;
		case SYSTEM_MODE_FULL_PVR:
			if ((action == E_XMODE_ACTION_PREPARE) && (InitStage < E_RCM_INIT_STAGE_3)) {
                              #ifdef XTVSER_FEATURE_SAFE_REMOVAL			     
                                JOBS_ResetFlags();
                              #endif
				/* first initialization of pvr mode */
				stat = CONFIGURATOR_Init (mode);
				XERR_OK_GO(stat);
			}
			else if (action == E_XMODE_ACTION_RUN) {
				CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);
				/* first change the semaphore to XCATALOG's semaphore */
				lock_stat = RCM_AcquireSemaphore();
				XERR_OK_GO (lock_stat);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
				CM_Register();
#endif 
				ReplaceToCatSem = XTRUE;

				if (lock_stat == X_OK)
				{
					/* Unlock the RCM module */
					RCM_ReleaseSemaphore();
				}

				/* Lock the RCM module */
				lock_stat = RCM_AcquireSemaphore();
			   XERR_OK_GO (lock_stat);

				if (UseCatSem)   /* If PSC in fatal error there is no point to be registered as its client */
				{
					/* Register RCM as a XCLIENT with the PSC */
					stat = XCLIENT_Add((XUCHAR*)RCM_CLIENT_NAME, &rcm_xclient_id);
					XDEBUG_LOW_REPORT_2(0u, "Registered %s as xclient id %d", RCM_CLIENT_NAME, rcm_xclient_id);
					XERR_OK_GO(stat);
				}

				RCM_PROJ_Run();

				/* dumping memory allocator statistics, assuming no more allocations are
				expected */
				RCM_MEM_ALLOCATOR_Dump();

				/* From now on - all conflicts are relevant
				   Each conflict's object will use this rcm_current_mode var in order to set its relevancy. */
				rcm_current_mode = SYSTEM_MODE_FULL_PVR;

				InitStage = E_RCM_INIT_STAGE_3;
                if (lock_stat == X_OK)
	            {
                  /* Unlock the RCM module */
                   RCM_ReleaseSemaphore();
                }
			}
			break;
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_1(0u, "stat: %s", STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag)
{
    XDEBUG_DEFINE_FUNC(RCM_StopDeviceActivity)
	XSTATUS stat = X_OK;
	XQUOTA_PART_HANDLE	networkPart, userPart;
	RCM_RESOURCE_UPDATE_INFO updateInfo;
	XUSHORT numParts;

	/* First, check if this is the last PVR device, by counting the number of user-quotas.
	If there is only one user-quota (the one that is now being disabled), then some PVR functionality should be stopped right now 
	(even before RCM_EnterMode(LIVE), in order to prevent race condition with conflicts that might be raised before RCM_EnterMode(LIVE) is called). */
	stat = XQUOTA_GetNumOfParts(XQUOTA_ID_USER, &numParts);
	XERR_OK_GO(stat);

	if (numParts <= 1) {
		/* From now on - most conflicts are not relevant (except of TIC, which is internally raised on a simple channel-change) 
		   Each conflict's object will use this rcm_current_mode var in order to set its relevancy. */
		rcm_current_mode = SYSTEM_MODE_LIVE_ONLY;
	}

	updateInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	updateInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
	updateInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	updateInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_DISABLED;

	/* Disable network quota-part on the stopped device */
	stat = XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_NETWORK, &networkPart);
	XERR_OK_GO(stat);

	if (networkPart != XQUOTA_PART_ILLEGAL) {
		updateInfo.specific_info.disk_info.quota_part_handle = networkPart;
		stat = RCM_UpdateResource(&updateInfo);
		XERR_OK_GO(stat);
	}

	/* Disable user quota-part on the stopped device */
	stat = XQUOTA_GetPartHandle(hDevice, XQUOTA_ID_USER, &userPart);
	XERR_OK_GO(stat);

	if (userPart != XQUOTA_PART_ILLEGAL) {
		updateInfo.specific_info.disk_info.quota_part_handle = userPart;
		stat = RCM_UpdateResource(&updateInfo);
		XERR_OK_GO(stat);
	}

	#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			stopDeviceActivity = XTRUE;
		#endif
	#endif
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, "stat: %s", STAT_TO_STRING);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_Term(void)
{
    XDEBUG_DEFINE_FUNC(RCM_Term)

    XSTATUS stat = X_OK;

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_1);

	XDEBUG_EAPIENTER_0(0u, "RCM is now terminated");

    stat = CM_Term();
	XERR_OK_AB(stat);
	AL_Term();
	OBC_Term();

    InitStage = E_RCM_INIT_STAGE_NONE;
	NumIoClients = 0;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
    return stat;
}


/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_AddClient(
	_in_    RCM_CLIENT			*p_client,
					_out_		RCM_CLIENT_HANDLE	*p_handle)
{
    XDEBUG_DEFINE_FUNC(RCM_AddClient)

    XSTATUS stat = X_OK;
	RCM_CLIENT_EX client_ex;

	client_ex.perform_instructions = p_client->perform_instructions;
	client_ex.retry_assignment = p_client->retry_assignment;
	client_ex.set_fail_reason = NULL;
	strcpy ( client_ex.name, p_client->name );

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_1);

	XDEBUG_EAPIENTER_2(0u, "client name = %s ptr 0x%x", p_client->name, p_client);
	
    stat = JOBS_AddJobsClient (&client_ex, p_handle);
    XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "client handle = %d stat: %s", *p_handle, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
	
PUBFUNC XSTATUS RCM_AddClient_Ex(
	_in_    RCM_CLIENT_EX		*p_client,
					_out_		RCM_CLIENT_HANDLE	*p_handle)
{
    XDEBUG_DEFINE_FUNC(RCM_AddClient_Ex)

    XSTATUS stat = X_OK;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_1);

	XDEBUG_EAPIENTER_2(0u, "client name = %s ptr 0x%x", p_client->name, p_client);
	
    stat = JOBS_AddJobsClient (p_client, p_handle);
    XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "client handle = %d stat: %s", *p_handle, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetNextInstruction (
				_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator,
				_out_		RCM_CLIENT_INSTRUCTION			*p_instruction,
				_out_		XBOOL							*p_is_valid)
{
	XDEBUG_DEFINE_FUNC(RCM_GetNextInstruction)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u, "instruction iterator %d", instruction_iterator);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_OK_GO (lock_stat);

	stat = RM_GetNextInstruction(instruction_iterator,
		p_instruction, p_is_valid);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
    }

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	if(*p_is_valid)
	{
		XDEBUG_APIEXIT_3(0u, "Valid instruction = %d job handle = 0x%x stat: %s",
			p_instruction->instruction, p_instruction->job, STAT_TO_STRING);
	}
	else
	{
		XDEBUG_APIEXIT_1(0u, "Instruction not valid stat: %s", STAT_TO_STRING);
	}
#endif

	DEBUG_ERR_STAT(stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_ReleaseInstructionIterator (
	_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator)
{
    XDEBUG_DEFINE_FUNC(RCM_ReleaseInstructionIterator)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "instruction iterator %d", instruction_iterator);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_OK_GO (lock_stat);



	stat = RM_ReleaseInstructionIterator(instruction_iterator);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
	return stat;
}

/* The old way if job creation remains only for backward compatiblity */
/*===========================================================================*/
PUBFUNC XSTATUS RCM_CreateJob(
					_in_		JOB_PARAMS			*p_params,
					_in_		RCM_CLIENT_HANDLE	client_handle,
					_out_		XRCM_JOB_HANDLE		*p_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_CreateJob)

	XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
	RCM_JOB_PARAMS_HANDLE	pbag_handle = RCM_JOB_PARAMS_HANDLE_ILLEGAL;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	static	char	params_string[JOB_PARAMS_STRLEN];
	RCM_CLIENT_EX		client;
#endif
	XDATA				data_val;
	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	stat = JOBS_GetClientByHandle(client_handle, &client);
	XERR_OK_AB(stat);
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	XDEBUG_APIENTER_2(0u, "Creating job for client: %s job params: %s", client.name, RCM_DEBUG_JobParamsToString(p_params, params_string));

	/* safe init */
	*p_handle = XRCM_JOB_HANDLE_ILLEGAL;

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO(lock_stat);

	/* create job using pbag */
	stat = RCM_CreateJobParams(&pbag_handle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobType(pbag_handle, p_params->type);
	XERR_OK_AB(stat);

	stat = RCM_SetJobClientHandle(pbag_handle, client_handle);
	XERR_OK_AB(stat);

	switch(p_params->type)
	{
		case E_RCM_JOB_TYPE_RECORDING:
			stat = RCM_SetJobProgId(pbag_handle, p_params->specific.recording.prog_id);
			XERR_OK_AB(stat);

			stat = RCM_SetFrontEndType(pbag_handle, p_params->specific.recording.frontend_type);
			XERR_OK_AB(stat);
			break;
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			stat = RCM_SetJobRbHandle(pbag_handle, p_params->specific.rb.rb);
			XERR_OK_AB(stat);

			stat = RCM_SetFrontEndType(pbag_handle, p_params->specific.rb.frontend_type);
			XERR_OK_AB(stat);
			break;
		case E_RCM_JOB_TYPE_LIVE:
			stat = RCM_SetJobSourceLocator(pbag_handle, p_params->specific.live.p_source);
			XERR_OK_AB(stat);

			stat = RCM_SetJobDestLocator(pbag_handle, p_params->specific.live.p_dest);
			XERR_OK_AB(stat);

			stat = RCM_SetJobPriorityBefore(pbag_handle, (E_JOB_PRIORITY)p_params->specific.live.priority);
			XERR_OK_AB(stat);

			stat = RCM_SetJobStrategy(pbag_handle, p_params->specific.live.strategy);
			XERR_OK_AB(stat);

			stat = RCM_SetHostId(pbag_handle, p_params->specific.live.host_id);
			XERR_OK_AB(stat);

			stat = RCM_SetJobSpecificTuner(pbag_handle,
				p_params->specific.live.specific_tuner_physical_id);
			XERR_OK_AB(stat);

			stat = RCM_SetFrontEndType(pbag_handle, p_params->specific.live.frontend_type);
			XERR_OK_AB(stat);
            
			stat = RCM_SetLivePlayType(pbag_handle, p_params->specific.live.live_play_type);
			XERR_OK_AB(stat);
            
			data_val.data = (XUCHAR *)&p_params->specific.live.live_job_subtype;
			data_val.length = sizeof(E_RCM_LIVEJOB_TYPE);

			stat = RCM_SetJobCreationParam(pbag_handle, E_RCM_JOB_CREATION_PARAM_LIVEJOB_TYPE, &data_val);
			XERR_OK_AB(stat);


			break;
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			stat = RCM_SetJobSourceLocator(pbag_handle, p_params->specific.da.p_source);
			XERR_OK_AB(stat);

			stat = RCM_SetJobDestLocator(pbag_handle, p_params->specific.da.p_dest);
			XERR_OK_AB(stat);

			stat = RCM_SetJobPriorityBefore(pbag_handle, (E_JOB_PRIORITY)p_params->specific.da.priority);
			XERR_OK_AB(stat);
			break;
		case E_RCM_JOB_TYPE_CDL:
			stat = RCM_SetJobProgId(pbag_handle, p_params->specific.cdl.prog_id);
			XERR_OK_AB(stat);
			break;
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
		case E_RCM_JOB_TYPE_CONTENT_STREAM:
		    /*do nothing, because no params required for the job*/
			break;
#endif		
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
			case E_RCM_JOB_TYPE_TRANSCODE:
			stat = RCM_SetJobProgId(pbag_handle, p_params->specific.tr.prog_id);
			XERR_OK_AB(stat);
			break;
#endif			

		case E_RCM_JOB_TYPE_STREAMING:
		
			data_val.data = (XUCHAR *)p_params->specific.stream.source_loc;
			data_val.length = sizeof(XLOCATOR);
		
			stat = RCM_SetJobCreationParam(pbag_handle, E_RCM_JOB_CREATION_PARAM_SRC_LOCATOR, &data_val);
			XERR_OK_AB(stat);
		
			data_val.data = (XUCHAR *)p_params->specific.stream.dest_loc;
			data_val.length = sizeof(XLOCATOR);
		
			stat = RCM_SetJobCreationParam(pbag_handle, E_RCM_JOB_CREATION_PARAM_DEST_LOCATOR, &data_val);
			XERR_OK_AB(stat);
		
			data_val.data = (XUCHAR *)&p_params->specific.stream.streaming_type;
			data_val.length = sizeof(RCM_STREAMING_TYPE);
		
			stat = RCM_SetJobCreationParam(pbag_handle, E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE, &data_val);
			XERR_OK_AB(stat);
		
			data_val.data = (XUCHAR *)&p_params->specific.stream.frontend_type;
			data_val.length = sizeof(XFRONTEND_TYPE);
		
			stat = RCM_SetJobCreationParam(pbag_handle, E_RCM_JOB_CREATION_PARAM_FE_TYPE, &data_val);
			XERR_OK_AB(stat);
		
		break;
		default:
			XDEBUG_ERROR_1(0u, "JOB type %d is not supported", p_params->type);
			XDEBUG_ASSERT_ZERO("JOB type is not supported");
	}

	stat = RCM_CreateJobWithParams(pbag_handle,p_handle);
	if(stat == XRCM_ERR_CANT_ALLOCATE)
	{
		XERR_OK_GO(stat);
	}
	/* for oter error statuses */
	XERR_OK_AB(stat);

	XDEBUG_HIGH_REPORT_1(0u, "Created job handle 0x%x", *p_handle);

	XDEBUG_EXIT_POINT;
	if ( pbag_handle != RCM_JOB_PARAMS_HANDLE_ILLEGAL )
	{
		RCM_ReleaseJobParams(pbag_handle);
	}
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u,"returned handle = 0x%x stat: %s:",*p_handle, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_DestroyJob(_in_ XRCM_JOB_HANDLE job)
{

    XDEBUG_DEFINE_FUNC(RCM_DestroyJob)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	EXTENDED_CONFLICT_INFO	conf_info;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "job handle 0x%x", job);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);
	

#ifndef NO_MIL_DEBUG
	{
		RCM_JOB			*p_job;
		RCM_JOB_TYPE	job_type;

		stat = JOBS_GetJobByHandle(job, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		MIL_LOG_2(stat,DESTROY_JOB__JOB_x_JOB_TYPE_d, job, job_type);
	}
#endif

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_DEBUG_JobDestroyed(job);
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	/* preparing conflict info */
	conf_info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_JOB_DESTROYED;
	conf_info.coordinator_info.job_handle = job;
	conf_info.coordinator_info.destruction_code =
		RCM_PROJ_GetJobDestructionCode(job);
	conf_info.p_fail_reason = XNULL;

	stat = JOBS_DestroyJob (job);
    XERR_OK_AB(stat);

	stat = CM_Notify(&conf_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobInfo(
					_in_		XRCM_JOB_HANDLE	job,
					_out_		RCM_JOB_INFO	*p_info)
{
    XDEBUG_DEFINE_FUNC(RCM_GetJobInfo)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "job handle 0x%x", job);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);

	stat = JOBS_GetJobInfo (job, p_info);
	/* If the job does not exist */
	if ( stat == XSTATUS_OK_NO_SUCH_JOB )
	{
		XDEBUG_WARNING_1(0u, "job 0x%x does not exist any more", job);
	}
	XERR_OK_GO(stat);
	/* This should be print only if the return value from JOBS_GetJobInfo == X_OK. therefore
	DO NOT remove the XERR_OK_GO from previous line*/
	#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		RCM_JOB_INFO_Print(p_info);
	#endif

    XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	/* TBD print p_info */
	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobInfoByProgId(
					_in_		XPROGRAM_ID						prog_id,
					_out_		RCM_JOB_INFO					*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobInfoByProgId)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XRCM_JOB_HANDLE		job_handle= XRCM_JOB_HANDLE_ILLEGAL;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "prog id = %d", prog_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	
	stat = lock_stat;
    XERR_OK_GO (lock_stat);
	
	stat = XRCM_GetRecordJobByProgId(prog_id, &job_handle);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobInfo (job_handle, p_info);
    XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_3(0u, "prog id = %d num assignments = %d stat: %s", prog_id, p_info->assignment.num_assignments, STAT_TO_STRING );
	return stat;
}
					
/*****************************************************************************/
PUBFUNC XSTATUS RCM_AssignJobResources(
                    _in_    XRCM_JOB_HANDLE                     job,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
					_out_	RCM_ASSIGNMENT_REQUEST_STATUS		*p_result,
					_out_	RCM_JOB_FAIL_REASON_INFO			*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_AssignJobResources)

	XSTATUS					stat = X_OK;
    XSTATUS					lock_stat = X_ERROR;
	RCM_JOB_INFO			job_info;
	JOB_UPDATE_INFO			update_info;
	EXTENDED_CONFLICT_INFO	extended_conf_info;
	JOB_REQUIREMENT_STATUS	req_status;
	RCM_ASSIGNMENT_REQUEST_STATUS	local_result;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "Begin assign job 0x%x", job);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_OK_AB(lock_stat);

	/* return value init */
	*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;
	p_assignment->num_assignments = 0;

	/* sending an event to the job about the start of assignment process */
	update_info.type = E_JOB_UPDATE_TYPE_EVENT;
	update_info.info.event_info.event = E_JOB_EVENT_ASSIGN_START;
	stat = JOBS_UpdateJob(job, &update_info, XNULL);
	XERR_OK_AB(stat);

	stat = JOBS_GetRequirementStatus(job, &req_status);
	XDEBUG_LOW_REPORT_2 (0u, "req_status:%d stat:%d", req_status, stat );
	XERR_OK_AB(stat);

	switch(req_status)
	{
	case E_JOB_REQUIREMENT_STATUS_VALID:
		/* setting the coordinator's info in the extended info */
		extended_conf_info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_ASSIGN;
		extended_conf_info.coordinator_info.job_handle = job;
		extended_conf_info.p_fail_reason = p_info;

		stat = RM_AssignJobResources(job, &extended_conf_info);
		XERR_OK_AB(stat);

		stat = CM_Notify(&extended_conf_info);
		XERR_OK_AB(stat);

		/* Receiving resources allocation information from the job, in order to
		fill p_resources*/

		stat = JOBS_GetJobInfo(job, &job_info);
		XERR_OK_AB(stat);
		*p_assignment = job_info.assignment;

		/*RCM PATCH: These values were not initialized and the PSC will crash */
		if (extended_conf_info.rm_info.type == E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES)
		{
			if (p_info)
			{
				if (! ((p_info->reason > E_RCM_JOB_FAIL_REASON_UNDEF) && (p_info->reason < E_RCM_JOB_FAIL_REASON_LAST)) )
				{
					XDEBUG_LOW_REPORT_2(0u, "p_info->reason = %d (in hex 0x%x ) ",p_info->reason , p_info->reason);
					p_info->num_jobs = 0;
					p_info->reason = E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC;
				}
				if (p_assignment->num_assignments != 0) {
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
					XDEBUG_LOW_REPORT_1(0u, "num_assignments = %d", p_assignment->num_assignments);
					RESOURCES_SET_Print(p_assignment);
#endif
				}
			}								
		}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		if ((extended_conf_info.rm_info.type != E_RM_CONF_INFO_TYPE_UNDEF) &&
			(extended_conf_info.rm_info.type != E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES))
		{
			if (p_assignment->num_assignments == 0 && p_info)
			{
				/* If resource assignment was denied then it must have a valid reason */
				XDEBUG_ASSERT(0 <= p_info->num_jobs);
				XDEBUG_ASSERT(p_info->num_jobs <=
					RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS);
				XDEBUG_ASSERT(p_info->reason > E_RCM_JOB_FAIL_REASON_UNDEF);
				XDEBUG_ASSERT(p_info->reason < E_RCM_JOB_FAIL_REASON_LAST);
			}
		}
#endif
		break;

	case E_JOB_REQUIREMENT_STATUS_EMPTY:
		*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_NO_REQUIREMENT;
		XDEBUG_LOW_REPORT_0(0u, "result = E_RCM_ASSIGNMENT_REQUEST_STATUS_NO_REQUIREMENT");
		break;

	case E_JOB_REQUIREMENT_STATUS_RELEASING:
		*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_RELEASING_JOB;
		XDEBUG_LOW_REPORT_0(0u, "result = E_RCM_ASSIGNMENT_REQUEST_STATUS_RELEASING_JOB");
		break;
	case E_JOB_REQUIREMENT_STATUS_CURRENT:
		XDEBUG_LOW_REPORT_1(0u, "Job 0x%x requires its current assignment", job);
		*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS;
		break;
	default:
		XDEBUG_ERROR_2(0u, "requirement status #%d for job 0x%x", req_status, job);
		XDEBUG_ASSERT_ZERO("unexpected requirement status");
		XERR_RAISE(stat, X_ERROR);
	}/* switch req_status */


	/* Sending an event to the job about the ending of assignment process.
	This notification is needed also for jobs that did not processed (no
	requirement etc.), because the assignment process was opened also for
	them when begin assign was sent. */
	update_info.type = E_JOB_UPDATE_TYPE_EVENT;
	update_info.info.event_info.event = E_JOB_EVENT_ASSIGN_END;
	stat = JOBS_UpdateJob(job, &update_info, XNULL);
	XERR_OK_AB(stat);

	stat = JOBS_GetAssignmentResult(job, &local_result);
    XERR_OK_AB(stat);

	/* The value is set only if the result was not determined yet.
	The result is already set if job is releasing or no requirement */
	if((*p_result) == E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF)
	{
		*p_result = local_result;
	}

	XDEBUG_EXIT_POINT;

	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RESOURCES_SET_Print(p_assignment);
	XDEBUG_LOW_REPORT_1(0u, "RCM_ASSIGNMENT_REQUEST_STATUS: %d",*p_result);

	if( (*p_result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL)
		&& (p_info != XNULL) )
		RCM_JOB_FAIL_REASON_INFO_Print(p_info);
#endif

	XDEBUG_APIEXIT_3(0u, "Assign request finished job = 0x%x, result = %d stat: %s",job, (*p_result), STAT_TO_STRING);

	MIL_LOG_2(stat,ASSIGN_REQUEST__JOB_x_ASSIGNMENT_RESULT_d, job, *p_result);

	DEBUG_ERR_STAT(stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_ResourcesReleased(
	_in_	XRCM_JOB_HANDLE					job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses)
{
	XDEBUG_DEFINE_FUNC(RCM_ResourcesReleased)

	XSTATUS					stat = X_OK;
	XSTATUS					lock_stat = X_ERROR;
	JOB_UPDATE_INFO			update_info;
	EXTENDED_CONFLICT_INFO	extended_conf_info;

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u,"job handle = 0x%x number of resources = %d", job, p_resource_uses->num_assignments);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RESOURCES_SET_Print(p_resource_uses);
#endif

	/*
	 A job may change its requirement in only two defined points. By calling
	 AssignJobResources or by calling ResourcesReleased. In these two calls
	 a message is sent to the job and the JR is instructed to update the job's
	 requirement. The following call to JOBS_UpdateJob is the trigger for
	 requiremnt change in the releasing point.
	 Yet, a problem exists since the job needs to 'know' it is in a releasing
	 period and declare it requires something else. Therefore, a begin
	 releasing is called before the update, so all resources that about to be
	 released are already set to releasing state. As result	 of this step,
	 when the job will be called to provide its new requirement it will
	 calculate it based on the fact resources are already set to releasing.
	 */
	stat = RM_BeginReleasing(job, p_resource_uses);
	XERR_OK_AB(stat);

	/* setting the coordinator's info in the extended info */
	extended_conf_info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_RELEASE;
	extended_conf_info.coordinator_info.job_handle = job;
	extended_conf_info.coordinator_info.p_released_resources = p_resource_uses;
	extended_conf_info.p_fail_reason = XNULL;

	/* sending event to the job*/
	update_info.type = E_JOB_UPDATE_TYPE_EVENT;
	update_info.info.event_info.event = E_JOB_EVENT_RESOURCES_RELEASED_START;
	stat = JOBS_UpdateJob(job, &update_info, XNULL);
	XERR_OK_AB(stat);

	stat = RM_ResourcesReleased(job, p_resource_uses, &extended_conf_info);
	XERR_OK_AB(stat);

	stat = CM_Notify(&extended_conf_info);
	XERR_OK_AB(stat);

	/* sending event to the job*/
	update_info.type = E_JOB_UPDATE_TYPE_EVENT;
	update_info.info.event_info.event = E_JOB_EVENT_RESOURCES_RELEASED_END;
	stat = JOBS_UpdateJob(job, &update_info, XNULL);
	XERR_OK_AB(stat);
	XDEBUG_LOW_REPORT_1(0u, "job handle 0x%x ", job);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_RESOURCE_USES_ASSIGNMENT_SET resources;
		RCM_JOB							  *p_job;

		stat = JOBS_GetJobByHandle(job, &p_job);
		XERR_OK_GO(stat);
		stat = JOB_GetCurrentAssignment(p_job, &resources);
		XERR_OK_GO(stat);

		XDEBUG_LOW_REPORT_1(0u, "End of resources released job 0x%x", job);
		RESOURCES_SET_Print(&resources);
	}
#endif
	
	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_BeginReleasing(
	_in_	XRCM_JOB_HANDLE						job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses)
{
	XDEBUG_DEFINE_FUNC(RCM_BeginReleasing)

	XSTATUS				stat = X_OK;
	XSTATUS				lock_stat = X_ERROR;
    JOB_UPDATE_INFO     update_info;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "job handle = 0x%x number of resources = %d", job, p_resource_uses->num_assignments);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RESOURCES_SET_Print(p_resource_uses);
#endif

	/* sending event to the job*/
	update_info.type = E_JOB_UPDATE_TYPE_EVENT;
	update_info.info.event_info.event = E_JOB_EVENT_BEGIN_RELEASE_START;
	stat = JOBS_UpdateJob(job, &update_info, XNULL);
	XERR_OK_AB(stat);

	stat = RM_BeginReleasing(job, p_resource_uses);
	XERR_OK_AB(stat);

	/* sending event to the job*/
	update_info.type = E_JOB_UPDATE_TYPE_EVENT;
	update_info.info.event_info.event = E_JOB_EVENT_BEGIN_RELEASE_END;
	stat = JOBS_UpdateJob(job, &update_info, XNULL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_BeginBatchUpdate (_out_  RCM_BATCH_UPDATE_HANDLE *p_handle)
{
    XDEBUG_DEFINE_FUNC(RCM_BeginBatchUpdate)

	XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
	RCM_UPDATE_SESSION	updateSession;
	RCM_UPDATE_SESSION  *p_newBatch;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Allocating new cache slot in the caches pool, error if there's no more
	empty slot */
	stat = AL_AddElem(&UpdateSessionPool, &updateSession, p_handle);
	XERR_GO(stat == X_OK);

	/* Getting the new allocated slot for initialization */
	stat = AL_GET_ELEM(&UpdateSessionPool, *p_handle, &p_newBatch);
	XERR_GO(stat == X_OK);

	/* Initializing the new cache */
	p_newBatch->actual_size = 0;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
    if ( stat != X_OK ) {
        *p_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;
    }

	XDEBUG_APIEXIT_2(0u, "batch handle = %d stat: %s", *p_handle, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

#ifdef XTVSER_FEATURE_FCZ

PUBFUNC XSTATUS RCM_ChangeLiveDestination(_in_ XRCM_JOB_HANDLE jobHndl, _in_ XLOCATOR * p_destLocator)
{
    XDEBUG_DEFINE_FUNC(RCM_ChangeLiveDestination)

    XSTATUS              stat = X_OK;
    XSTATUS              lock_stat = X_OK;
    JOB_UPDATE_INFO        updateInfo;
    RCM_JOB * p_job;
    XDATA                                                                  xdata;
    RCM_DEST_LOCATOR destination;

    XDEBUG_APIENTER_1(0u, "jobHndl[0x%x]", jobHndl);

    /* Lock the RCM module */
    lock_stat = RCM_AcquireSemaphore();

    stat = lock_stat;
    XERR_OK_GO (lock_stat);

    stat = JOBS_GetJobByHandle(jobHndl,&p_job);
    XERR_OK_GO(stat);

    stat = RCM_DEST_LOCATOR_MakeFromXLoc(p_destLocator, &destination);
    XERR_OK_AB(stat);

    xdata.length = sizeof(destination);
    xdata.data = (XUCHAR *)&(destination);

    stat = JOB_SetPropData(p_job, E_LIVE_PROP_DEST_ID, PROP_USE_ILLEGAL, &xdata);
    XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;

    if (lock_stat == X_OK)
    {
        /* Unlock the RCM module */
        RCM_ReleaseSemaphore();
    }
    
    return stat;
}

PUBFUNC XSTATUS RCM_ChangeLiveJobType(_in_ XRCM_JOB_HANDLE jobHndl, _in_ E_RCM_LIVEJOB_TYPE liveJobType)
{
    XDEBUG_DEFINE_FUNC(RCM_ChangeLiveJobType)

    XSTATUS              stat = X_OK;
    XSTATUS              lock_stat = X_OK;
    RCM_JOB * p_job;

    XDEBUG_APIENTER_2(0u, "jobHndl[0x%x] LiveJobType[%d]", jobHndl, liveJobType);

    /* Lock the RCM module */
    lock_stat = RCM_AcquireSemaphore();

    stat = lock_stat;
    XERR_OK_GO (lock_stat);

    stat = JOBS_GetJobByHandle(jobHndl,&p_job);
    XERR_OK_GO(stat);

    stat = JOB_SetPropNumber(p_job,E_LIVE_PROP_LIVE_SUBTYPE,PROP_USE_ILLEGAL,liveJobType);
    XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;

    if (lock_stat == X_OK)
    {
        /* Unlock the RCM module */
        RCM_ReleaseSemaphore();
    }
    
    return stat;
}

#endif /*XTVSER_FEATURE_FCZ*/
/*===========================================================================*/
PUBFUNC XSTATUS RCM_EndBatchUpdate(_in_ RCM_BATCH_UPDATE_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(RCM_EndBatchUpdate)

	XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    RCM_UPDATE_SESSION  *p_session;
    int                 i;
	/* Conflict related variables */
	JOB_UPDATE_INFO		update_info;
	EXTENDED_CONFLICT_INFO	extended_conf_info;
	XBOOL	interesting_batch = XFALSE;

	XDEBUG_APIENTER_1(0u, "batch handle:%d [start]",handle);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);

	extended_conf_info.coordinator_info.cause =
		F_RCM_CONFLICT_CAUSE_JOBS_UPDATE;
	extended_conf_info.p_fail_reason = XNULL;
 extended_conf_info.coordinator_info.job_handle = XRCM_JOB_HANDLE_ILLEGAL;

    /* Getting the desired cached update batch. Error can happen if handle is illegal */
	stat = AL_GET_ELEM(&UpdateSessionPool, handle, &p_session);
    XERR_OK_GO(stat);


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	PrintUpdateSession(handle, p_session);
#endif

	/*** notify JOBS ****/
	update_info.type = E_JOB_UPDATE_TYPE_JOB_UPDATE;

	/* Transferring the updates one by one to JOBS API.
	   It is important to send the updates in the arriving order.*/
	for (i = 0 ; i < p_session->actual_size ; i++)
	{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		if(p_session->update[i].update_info.type ==
			E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED)
		{
			RCM_DEBUG_JobUpdated(p_session->update[i].job,
				p_session->update[i].update_info.specific_info.xcatalog_prop);
		}
#endif
		update_info.info.p_job_update = &p_session->update[i].update_info;

		stat = JOBS_UpdateJob(p_session->update[i].job, &update_info,
			&p_session->update[i].effect);
		XERR_AB(stat == X_OK);

		if(p_session->update[i].effect != E_JOB_PRIORTY_EFFECT_UNCHANGED)
		{
			interesting_batch = XTRUE;
		}
	}

	if(interesting_batch)
	{
	extended_conf_info.jobs_info.p_update_session = p_session;

	stat = CM_Notify(&extended_conf_info);
	XERR_OK_AB(stat);

	}

	/* closing the update session */
	stat = AL_RemoveElem(&UpdateSessionPool, handle);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;

	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
/*!<
  \Description: notify RCM that the status of the job has changed. If illegal
  handle is given, the update is taken atomically.
  \Parameters:
      \- job : job that was updated
	 \- p_info : see definition of RCM_JOB_UPDATE_INFO above
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS	RCM_UpdateJob(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle,
					_in_		XRCM_JOB_HANDLE				job,
					_in_		RCM_JOB_UPDATE_INFO			*p_info)
{
    XDEBUG_DEFINE_FUNC(RCM_UpdateJob)

	XSTATUS              stat = X_OK;
    XSTATUS              lock_stat = X_ERROR;
	RCM_UPDATE_SESSION	*p_session = XNULL;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_3(0u, "batch handle = 0x%x job handle = 0x%x update type = %d",handle,job,p_info->type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_JOB_UPDATE_INFO_Print(p_info);
#endif

	/* Checking for illegal parameters */
    XERR_GO (job != XRCM_JOB_HANDLE_ILLEGAL && p_info != XNULL);

	/* Find the cache to hold the updates */
	stat = AL_GET_ELEM(&UpdateSessionPool, handle, &p_session);
	XERR_AB(stat == X_OK);

	/* Handle the update in the context of the update cache session */
    stat = UpdateSession_AddToCache(p_session, job, p_info);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
	}

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_UpdateJobByProgID(
	_in_		RCM_BATCH_UPDATE_HANDLE		handle,
	_in_		XPROGRAM_ID					prog_id,
	_in_		RCM_JOB_UPDATE_INFO			*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdateJobByProgID)

	XSTATUS              stat = X_OK;
	XSTATUS              lock_stat = X_ERROR;
	RCM_UPDATE_SESSION	*p_session = XNULL;
	XRCM_JOB_HANDLE		job;

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_3(0u, "batch handle = 0x%x prog id =  %d update type = %d",handle,prog_id,p_info->type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Checking for illegal parameters */
	XDEBUG_ASSERT(p_info != XNULL);
	XDEBUG_ASSERT(p_info->type == E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_JOB_UPDATE_INFO_Print(p_info);
#endif

	job = PROJ_UpdateFilter(prog_id, p_info->specific_info.xcatalog_prop);
	if(job != XRCM_JOB_HANDLE_ILLEGAL)
	{
	/* Find the cache to hold the updates */
	stat = AL_GET_ELEM(&UpdateSessionPool, handle, &p_session);
	XERR_AB(stat == X_OK);

	/* Handle the update in the context of the update cache session */
    stat = UpdateSession_AddToCache(p_session, job, p_info);
	XERR_GO(stat == X_OK);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*\
  \Description:
  \Parameters:
      \- job :
     \- p_conid :
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_JobGetConId(
                    _in_        XRCM_JOB_HANDLE      job,
                    _out_       XCONNID             *p_conid)
{
    XDEBUG_DEFINE_FUNC(RCM_JobGetConId)

	XSTATUS         stat = X_OK;
    XSTATUS         lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "Job 0x%x", job);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = RCM_PROJ_GetConId(job, p_conid);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u, "con id %d stat: %s", *p_conid, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*\
\Description:
\Parameters:
\- job :
\- p_conid :
\Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS RCM_GetDiskQuotaPartId(
						_in_        RCM_RESOURCE_INSTANCE_ID	diskInstanceId,
						_out_       XQUOTA_PART_HANDLE			*p_xquotaPartId)
{
	XDEBUG_DEFINE_FUNC(RCM_GetDiskQuotaPartId)

	XSTATUS         stat = X_OK;
	XSTATUS         lock_stat = X_ERROR;

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "disk instance id = %d", diskInstanceId);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);


	stat = RM_GetDiskQuotaPartId(diskInstanceId, p_xquotaPartId);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
	XDEBUG_APIEXIT_3(0u, "disk instance id = %d quota part id = %d, stat %s",diskInstanceId, *p_xquotaPartId, STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*\
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XSTATUS	RCM_CompareJobs(
					_in_	RCM_JOB_COMPARE_TYPE	compare_type,
					_in_	XRCM_JOB_HANDLE			job1,
					_in_	RCM_JOB_COMPARE_INFO	*p_info1,
					_in_	XRCM_JOB_HANDLE			job2,
					_in_	RCM_JOB_COMPARE_INFO	*p_info2,
                    _out_   int                     *p_result)
{
    XDEBUG_DEFINE_FUNC(RCM_CompareJobs)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_APIENTER_3(0u,"compare type = %d, job1 = 0x%x job2 = 0x%x", compare_type, job1, job2);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	if(compare_type == E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE)
	{
 		XDEBUG_LOW_REPORT_5(0u, "compare_type: %d job1: 0x%x  job1 state: %d job2: 0x%x job2 state: %d",
 								compare_type,
 								job1, p_info1->specific_info.state,
 								job2, p_info2->specific_info.state);
	}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	else
 		XDEBUG_LOW_REPORT_1(0u, "Invalid compare type %d",compare_type);
#endif

	stat = RCM_PROJ_CompareJobs(compare_type, job1, p_info1, job2, p_info2, p_result);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u, "result = %d stat: %s", *p_result, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_UpdateResource(_in_ RCM_RESOURCE_UPDATE_INFO *p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdateResource)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	EXTENDED_CONFLICT_INFO	extended_conf_info;

	XDEBUG_APIENTER_2(0u, "Resource type = %d Event = %d", p_info->resource_identifier.resource_type, p_info->event);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_RESOURCE_UPDATE_INFO_Print(p_info);
#endif

	extended_conf_info.coordinator_info.cause =
		F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE;
	extended_conf_info.p_fail_reason = XNULL;

	/* Information passed is GIGO in coordinator. RM checks if this resource
	update creates a conflict. */

	stat = RM_UpdateResource(p_info, &extended_conf_info);
	XERR_AB(stat == X_OK);

	if ( p_info->event != E_RCM_RESOURCE_UPDATE_EVENT_DISABLED )
	{	
		stat = CM_Notify(&extended_conf_info);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_RegisterResolverEx(
					_in_ XRCM_NOTIFY_CALLBACK		notify_cb,
					_out_ XCLIENT_ID				*client)
{
	XDEBUG_DEFINE_FUNC(XRCM_RegisterResolverEx)

    XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = X_ERROR;
    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_0(0u, "Registering URCM client..");

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	ImmeConflictCBNotify = notify_cb;
	*client = 0xFFFE;
	
	stat = XRCM_RegisterResolver(*client, XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL);
	XERR_GO (stat == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u, "Client id = 0x%x stat: %s", *client, STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_RegisterResolver(
					XCLIENT_ID					client,
					XRCM_RESOLVER_PARAMS_HANDLE	params)
{
	XDEBUG_DEFINE_FUNC(XRCM_RegisterResolver)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int i = 0;
	XBOOL existing_client = XFALSE;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u, "client id = 0x%x params = 0x%x", client, params);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Find client in registered resolvers */
	for (i = 0; i < NumResolvers; ++i)
	{
		if (ResolversArr[i].client_id == client)
		{
			existing_client = XTRUE;
		}
	}

	if (XFALSE == existing_client)
	{
		/* Register new client, if possible */
		if (NumResolvers == MAX_CLIENT_INSTANCES)
		{
			XDEBUG_ASSERT_ZERO("Too many resolvers");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
		}

		ResolversArr[NumResolvers].client_id = client;
		ResolversArr[NumResolvers].params = params;

		NumResolvers++;
	}


	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_DeRegisterResolver(
					XCLIENT_ID					client)
{
	XDEBUG_DEFINE_FUNC(XRCM_DeRegisterResolver)

    	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int 		i = 0;

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u, "client id = 0x%x", client);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);	

	/* Find client in registered resolvers */
	for (i = 0; i < NumResolvers; ++i)
	{
		if (ResolversArr[i].client_id == client)
		{
			ResolversArr[i].client_id = 0;
			ResolversArr[i].params = 0;
			NumResolvers--;
			break;
		}
	}
	
	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetResolverByDestination(
			_in_	XULONG						dest,
			_out_	XCLIENT_ID					*p_client,
			_out_	XRCM_RESOLVER_PARAMS_HANDLE	*p_params)
{
	XDEBUG_DEFINE_FUNC(RCM_GetResolverByDestination)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int i; /* Loop variable */
	static XLOCATOR	client_locators[XPVR_MAX_XCLIENT_DESTINATIONS]; /* Static for memory considerations */
	int				num_destinations = 0;
	XULONG			resolver_dest_id = 0; /* resolver destiation */

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "dest = %lu", dest);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Iterate over resolvers and return the first one on the given destination */
	for (i = 0; i < NumResolvers; ++i)
	{
		/* Get resolver destination. Resolvers are assumed to have a single destination */
		stat = XPVR_GetClientDestinations(ResolversArr[i].client_id, &num_destinations,
			client_locators);
		XERR_AB(X_OK == stat);

		if (num_destinations == 0)
		{
			/* This happens if the EPG didn't register its xclient with a specific
			destination with XPVR_AddDestinationClient.
			In this case we assume a single resolver. IF we have multiple resolvers and
			we can't distinct them by destination then we're in trouble... */
			XDEBUG_ASSERT(NumResolvers <= 1);
			
			*p_client = ResolversArr[0].client_id;
			*p_params = ResolversArr[0].params;
			break; /* Finish loop - single resolver */
		} /* if (no destination connected to resolver) */
		else
		{
			/* Found the client's destination. Make sure client is connected to a single destination.
			If a client is connected to multiple destinations we will have to change this code. */
			XDEBUG_ASSERT(num_destinations == 1);

			/* Get resolver's destination id */
			stat = RCM_DEST_LOCATOR_ReadDestination(&client_locators[0], &resolver_dest_id);
			XERR_OK_AB(stat);

			if (resolver_dest_id == dest)
			{
				/* Found resolver */
				*p_client = ResolversArr[i].client_id;
				*p_params = ResolversArr[i].params;
				break;
			}
		} /* else (found destination connected to resolver) */
	}

	if (i == NumResolvers)
	{
		XDEBUG_ASSERT_ZERO("No resolver found for dest");
		XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_4(0u, "dest = %d client id = %d params = 0x%x stat: %s", dest, *p_client, *p_params,STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetAllResolvers(
			_out_	XCLIENT_ID					p_client[],
			_out_	XRCM_RESOLVER_PARAMS_HANDLE	p_params[],
			_out_	int							*p_num_resolvers)
{
	XDEBUG_DEFINE_FUNC(RCM_GetAllResolvers)

	int i;

	*p_num_resolvers = 0;
	memset((void *)p_client, XCLIENT_ILLEGAL_ID, sizeof(XCLIENT_ID)*MAX_CLIENT_INSTANCES);
	memset((void *)p_params, 0, sizeof(XRCM_RESOLVER_PARAMS_HANDLE)*MAX_CLIENT_INSTANCES);

	for (i = 0; i < NumResolvers; ++i)
	{
		p_client[i] = ResolversArr[i].client_id;
		p_params[i] = ResolversArr[i].params;
	}
	*p_num_resolvers = NumResolvers;

	for (i = 0; i < NumResolvers; ++i)
 		XDEBUG_LOW_REPORT_2(0u, "client id: 0x%x params handle: 0x%x",p_client[i],p_params[i]);

	XDEBUG_APIEXIT_1(0u, "Num of resolver %d",*p_num_resolvers);

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetJobSpecificInfo(
					_in_		XRCM_JOB_HANDLE	job,
					_out_		XRCM_JOB_SPECIFIC_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(XRCM_GetJobSpecificInfo)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	RCM_JOB_INFO job_info;		
	XLOCATOR live_loc;
		
	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == XSTATUS_OK);

	XDEBUG_ASSERT((XRCM_JOB_HANDLE_ILLEGAL != job));

	stat = RCM_GetJobInfo(job, &job_info);
	XERR_GO (stat == XSTATUS_OK);

	switch (job_info.job_type)
	{
		case E_RCM_JOB_TYPE_RECORDING:
			
			p_info->job_type	= E_RCM_JOB_TYPE_RECORDING;
			p_info->prog_id 	= job_info.specific_info.recording_info.prog_id;
			p_info->rec_job_strategy = job_info.specific_info.recording_info.rec_job_strategy;
			XMW_LOCATOR_Copy(&(p_info->locator), &(job_info.specific_info.recording_info.locator));
			XDEBUG_LOW_REPORT_4(0u,"Job_type = %d Prog_id = %d Rec_job_strategy = %d loc_tag = %d",p_info->job_type,p_info->prog_id,p_info->rec_job_strategy,p_info->locator.type.event.tag);
			break;

		case E_RCM_JOB_TYPE_LIVE:

			p_info->job_type	= E_RCM_JOB_TYPE_LIVE;
			p_info->prog_id 	= XPROGRAM_ID_ILLEGAL;
			p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_UNDEF;
			XMW_LOCATOR_MakeFromLocatorEvent(&(job_info.specific_info.live_info.event), &live_loc);
			memcpy((void *)&(p_info->locator), (void *)&live_loc, sizeof(XLOCATOR));
			XDEBUG_LOW_REPORT_4(0u,"Job_type = %d Prog_id = %d Rec_job_strategy = %d loc_tag = %d",p_info->job_type,p_info->prog_id,p_info->rec_job_strategy,p_info->locator.type.event.tag);			
			break;

		case E_RCM_JOB_TYPE_CDL:
			
			p_info->job_type	= E_RCM_JOB_TYPE_CDL;
			p_info->prog_id 	= job_info.specific_info.cdl_info.prog_id;
			p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_UNDEF;
			XMW_LOCATOR_Copy(&(p_info->locator), (const XLOCATOR *)&(job_info.specific_info.cdl_info.ip_locator));
			XDEBUG_LOW_REPORT_4(0u,"Job_type = %d Prog_id = %d Rec_job_strategy = %d loc_tag = %d",p_info->job_type,p_info->prog_id,p_info->rec_job_strategy,p_info->locator.type.event.tag);
			break;
			
		default:
			break;
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u,  " For job handle 0x%x stat: %s", job, STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetJobByLocator(
					_in_	XLOCATOR				*locator,
					_in_	RCM_JOB_TYPE			job_type,
					_out_	XRCM_JOB_HANDLE			*p_job_handle )
{
	XDEBUG_DEFINE_FUNC(XRCM_GetJobByLocator)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	XUSHORT	job_cnt;

	RCM_JOB *			p_job;
	RCM_JOB_TYPE		current_job_type;
	JOB_SEARCH_DATA search_data;
	XRCM_JOB_SET job_set;

	 CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_0(0u,"");

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == XSTATUS_OK);

	XDEBUG_ASSERT((XNULL != p_job_handle));

	/* Initialize return value */
	*p_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	/* Initialize structs for internal call */
	search_data.type = E_SEARCH_TYPE_JOB_BY_LOCATOR;
	search_data.info.locator = *locator;

	job_set.p_jobs = p_job_handle;
	job_set.max_jobs = 2; /* Live and Recording job can have same Event_locator */

	stat = FindJobs(&search_data, &job_set);
	XERR_GO(stat == XSTATUS_OK);

	for(job_cnt = 0; job_cnt < job_set.max_jobs; job_cnt++)
	{
		if (job_set.p_jobs[job_cnt] != XRCM_JOB_HANDLE_ILLEGAL)
		{
			stat = JOBS_GetJobByHandle (job_set.p_jobs[job_cnt], &p_job);
			XERR_OK_AB(stat);
			
			stat = JOB_GetType (p_job, &current_job_type);
			XERR_OK_AB(stat);

			if(job_type == current_job_type)
			{
				*p_job_handle = job_set.p_jobs[job_cnt];
				break;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u,  "job handle 0x%x stat: %s", *p_job_handle,STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetRecordJobByProgId(
				_in_	XPROGRAM_ID				prog_id,
				_out_	XRCM_JOB_HANDLE			*p_job_handle)
{
    XDEBUG_DEFINE_FUNC(XRCM_GetRecordJobByProgId)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	JOB_SEARCH_DATA search_data;
	XRCM_JOB_SET job_set;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u,"prog id = %d", prog_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_ASSERT( (XNULL != p_job_handle) && (XPROGRAM_ID_ILLEGAL != prog_id) );
	

	/* Initialize return value */
	*p_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	/* Initialize structs for internal call */
	search_data.type = E_SEARCH_TYPE_RECORDING_BY_PROG_ID;
	search_data.info.program_id = prog_id;

	job_set.p_jobs = p_job_handle;
	job_set.max_jobs = 1;

	stat = FindJobs(&search_data, &job_set);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_3(0u,  "prog_id 0x%x job handle 0x%x stat: %s", prog_id, *p_job_handle,STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XRCM_CreateConflictParams(
				_out_	XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag)
{
    XDEBUG_DEFINE_FUNC(XRCM_CreateConflictParams)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int i;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_ASSERT(p_param_bag != XNULL);
	

	/* Find free conflict info entry */
	for (i = 0; i < XRCM_MAX_CONFLICT_PARAMS; ++i)
	{
		if (XTRUE == ConflictInfoArr[i].is_free)
		{
			ConflictInfoArr[i].is_free = XFALSE;
			/* The entry index is the parameter bag handle */
			*p_param_bag = IndexToPbagHandle(i);
			break;
		}
	}

	if (XRCM_MAX_CONFLICT_PARAMS == i)
	{
		/* There aren't any free slots */
		XERR_RAISE(stat, XRCM_ERR_CANT_ALLOCATE);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u, "param bag %d stat: %s", *p_param_bag, STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ReleaseConflictParams(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE			param_bag)
{
    XDEBUG_DEFINE_FUNC(XRCM_ReleaseConflictParams)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u,"param bag handle = %d", param_bag);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Mark entry as free */
	InitConflictInfoEntry(&(ConflictInfoArr[array_index]));

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetConflictInfo(
					_in_ XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					_in_ XRCM_CONFLICT_INFO_TYPE		conflict_info_type,
					_in_ XDATA							*conflict_data)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetConflictInfo)

    XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d conflict info type = %d", param_bag, conflict_info_type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == XSTATUS_OK);

	XDEBUG_ASSERT(conflict_data != XNULL);
	
	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(XSTATUS_OK == stat);

	switch(conflict_info_type)
	{
		case E_XRCM_CONFLICT_TYPE:
			/* Check if conflict type is supported by XRCM_GetConflictHandle()
			in this project */
			stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
			XERR_AB(XSTATUS_OK == stat);
			stat = p_cfg_funcs->is_conf_type_valid(*((XRCM_CONFLICT_TYPE *)conflict_data->data), &(ConflictInfoArr[array_index].conflict_info));
			XERR_GO(XSTATUS_OK == stat);
			
			ConflictInfoArr[array_index].conflict_info.conflict_type = *((XRCM_CONFLICT_TYPE *)conflict_data->data);
#ifdef XTVSER_FEATURE_URCM_SUPPORT
			if(ConflictInfoArr[array_index].conflict_info.conflict_type == E_XRCM_TYPE_TUNER_BOOKING 
				|| ConflictInfoArr[array_index].conflict_info.conflict_type == E_XRCM_TYPE_DISK_BOOKING)
			{
				ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.program_id = 0xFFFFFFFE;
			}
#endif
			break;	
			
		case E_XRCM_CONFLICT_SUBTYPE:
			ConflictInfoArr[array_index].conflict_info.conflict_subType = *((XRCM_CONFLICT_TYPE*)conflict_data->data);
			break;

		case E_XRCM_CONFLICT_START_TIME:
			ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.start_time = *((XULONG *)conflict_data->data);
			break;

		case E_XRCM_CONFLICT_DURATION:
			ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.duration = *((XLONG*)conflict_data->data);
			break;

		case E_XRCM_CONFLICT_LOCATOR:
			ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.locator = (XLOCATOR *)conflict_data->data;
			break;
			
		case E_XRCM_CONFLICT_IS_CIMP:
			ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.is_cimp = *((XBOOL*)conflict_data->data);
			break;

		case E_XRCM_CONFLICT_EXPECTED_PROG_SIZE_KB:
			ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.prog_size_kb = *((XULONG*)conflict_data->data);
			break;
			
		default :
			XDEBUG_LOW_REPORT_1(0u,"Invalid Conflict Info type [%d]", conflict_info_type);
			break;
	}
	
	XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetConflictType(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XRCM_CONFLICT_TYPE			conflict_type)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetConflictType)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d conflict type = %d", param_bag, conflict_type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if conflict type is supported by XRCM_GetConflictHandle()
	in this project */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_type_valid(conflict_type, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.conflict_type = conflict_type;

#ifdef XTVSER_FEATURE_URCM_SUPPORT
    if(conflict_type == E_XRCM_TYPE_TUNER_BOOKING || conflict_type == E_XRCM_TYPE_DISK_BOOKING)
    {
        ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.program_id = 0xFFFFFFFE;
    }
#endif

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetConflictStrategy(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
                _in_    XRCM_STRATEGY_VAL			strategy)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetConflictStrategy)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d strategy = %d", param_bag, strategy);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if conflict strategy is valid */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_strategy_valid(strategy, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.conflict_strategy = strategy;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetProgramId(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XPROGRAM_ID					program_id)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetProgramId)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d prog id = %d", param_bag, program_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a program_id is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_program_id_valid(program_id, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.specific_info.cat_item_info.program_id = program_id;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveSource(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XLOCATOR					*p_source)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetLiveSource)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);
	XUCHAR locator_type;
	XFRONTEND_TYPE frontend_type = XINVALID_FRONTEND;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

	TYPE2STR_Xlocator(p_source, xloc_str);
	XDEBUG_EAPIENTER_2(0u,"param bag = %d source = %s", p_source, xloc_str);
#endif /* XDEBUG_FLD_COMPILE_LEVEL */

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);


	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a live source is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_live_source_valid(p_source, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	stat = XMW_LOCATOR_GetType(p_source, &locator_type);
	XERR_GO(X_OK == stat);

	if (XLOCATOR_TYPE_NULL == locator_type)
	{
		stat = XMW_LOCATOR_MakeNull(&(ConflictInfoArr[array_index].conflict_info.specific_info.live_info.src));
		XERR_OK_AB(stat);
	}
	else
	{
		#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		{
			XUCHAR event_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

			TYPE2STR_Xlocator(&(ConflictInfoArr[array_index].conflict_info.specific_info.live_info.src), event_str);

			XDEBUG_EXTBEFORE_2(0u, "Source locator. param_bag 0x%x locator event:\n%s",
							param_bag, event_str);
	}
#endif
		stat = XMW_LOCATOR_Copy (&(ConflictInfoArr[array_index].conflict_info.specific_info.live_info.src), p_source);
		XERR_GO(X_OK == stat);

		/* Get the FE type and store it in the conflict param */
		stat = XMW_LOCATOR_GetFrontEndType ( p_source,  &frontend_type );
		XERR_GO(X_OK == stat);
		XERR_GO(XINVALID_FRONTEND != frontend_type);
		ConflictInfoArr[array_index].conflict_info.specific_info.live_info.frontend_type = frontend_type;
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveDestination(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XLOCATOR					*p_dest)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetLiveDestination)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];
	
	TYPE2STR_Xlocator(p_dest, xloc_str);
	XDEBUG_EAPIENTER_2(0u,"param bag = %d destination = %s", param_bag, xloc_str);
#endif /* XDEBUG_FLD_COMPILE_LEVEL */

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a live source is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_live_dest_valid(p_dest, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	XDEBUG_EXTBEFORE_2(0u,"XMW_LOCATOR_Copy. dest id = %d dest tag = %d",ConflictInfoArr[array_index].conflict_info.specific_info.live_info.dest.type.decoder.decoder_id,ConflictInfoArr[array_index].conflict_info.specific_info.live_info.dest.type.decoder.tag);

	stat = XMW_LOCATOR_Copy (&(ConflictInfoArr[array_index].conflict_info.specific_info.live_info.dest), p_dest);
	
	XDEBUG_EXTAFTER_2(0u,"XMW_LOCATOR_Copy. dest id = %d dest tag = %d",p_dest->type.decoder.decoder_id,p_dest->type.decoder.tag);
	XERR_GO(X_OK == stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveStrategy(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XULONG          			strategy)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetLiveStrategy)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d live strategy = %d", param_bag, strategy);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a program_id is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_live_strategy_valid(strategy, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.specific_info.live_info.strategy = strategy;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveType(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XULONG          			live_type)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetLiveType)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d live type = %d", param_bag, live_type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.specific_info.live_info.live_type = live_type;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLivePriority(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
		/* TBD !!!! E_JOB_PRIORITY */ 
				_in_	XULONG						priority)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetLivePriority)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d live priority = %d", param_bag, priority);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a program_id is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_live_priority_valid((E_JOB_PRIORITY)priority, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.specific_info.live_info.priority = (E_JOB_PRIORITY)priority;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetSpecificTuner(
					_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					_in_	int       					specific_physical_tuner)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetSpecificTuner)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d specific tuner = %d", param_bag, specific_physical_tuner);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a program_id is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_live_tuner_valid(specific_physical_tuner, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.specific_info.live_info.specific_physical_tuner = specific_physical_tuner;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetTargetQuota(
					_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					_in_	XQUOTA_ID					quota_id)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetTargetQuota)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d quota id = %d", param_bag, quota_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a program_id is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_quota_id_valid(quota_id, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry */
	ConflictInfoArr[array_index].conflict_info.additional_info.disk_info.quota_id = quota_id;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetPartHandle(
					_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					_in_	XQUOTA_PART_HANDLE			quota_part_handle)
{
    XDEBUG_DEFINE_FUNC(XRCM_SetPartHandle)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"param bag = %d quota part handle = %d", param_bag, quota_part_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Verify handle validity */
	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if setting a quota part handle is valid for this bag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(X_OK == stat);
	stat = p_cfg_funcs->is_conf_quota_part_handle_valid(quota_part_handle, &(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	/* Add data to entry , this is added for ehdd support, need quota part handle to open dsc for external disk*/
	ConflictInfoArr[array_index].conflict_info.additional_info.disk_info.quota_part_handle = quota_part_handle;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetConflictType(
				_in_	XRCM_CONFLICT_HANDLE	conflict_handle,
				_in_	XRCM_CONFLICT_TYPE		*p_conflict_type)
{
    XDEBUG_DEFINE_FUNC(XRCM_GetConflictType)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	CONFLICT_INFO conf_info;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u,"conflict handle = 0x%x", conflict_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Initialize conflict info */
	conf_info.conflict_type = E_XRCM_TYPE_UNDEF;

	/* Get conflict info */
	stat = GetConflictInfo(conflict_handle, &conf_info);
	XERR_GO(X_OK == stat);

	if (E_XRCM_TYPE_UNDEF == conf_info.conflict_type)
	{
		/* Feature not supported by conflict */
		XERR_RAISE(stat, XRCM_ERR_INVALID_HANDLE);
	}

	/* Set return value */
	*p_conflict_type = conf_info.conflict_type;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_3(0u, "conflict_handle 0x%x conflict type 0x%x stat: %s", conflict_handle, *p_conflict_type, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetDiskConflictMode(
				_in_	XRCM_CONFLICT_HANDLE	conflict_handle,
				_in_	XCLIENT_ID				client,
				_out_	E_XRCM_DISK_CONF_MODE	*p_disk_conf_mode)
{
    XDEBUG_DEFINE_FUNC(XRCM_GetDiskConflictMode)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	CONFLICT_INFO conf_info;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)client;

	XDEBUG_EAPIENTER_2(0u,"conflict handle = 0x%x client id = %d", conflict_handle, client);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	
	/* Initialize conflict info */
	conf_info.additional_info.disk_info.mode = E_XRCM_DISK_CONF_MODE_UNDEF;

	/* Get conflict info */
	stat = GetConflictInfo(conflict_handle, &conf_info);
	XERR_GO(X_OK == stat);

	if (E_XRCM_DISK_CONF_MODE_UNDEF == conf_info.additional_info.disk_info.mode)
	{
		/* If disk mode was not set it indicates that the parameters were wrong */
		XERR_RAISE(stat, XRCM_ERR_INVALID_PARAMS);
	}

	/* Set return value */
	*p_disk_conf_mode = conf_info.additional_info.disk_info.mode;

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_4(0u, "conflict_handle = 0x%x client id = %d disk_mode = %d stat: %s",
						conflict_handle, client, *p_disk_conf_mode, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ReleaseConflictHandle(
					_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_	XCLIENT_ID					client)
{
    XDEBUG_DEFINE_FUNC(XRCM_ReleaseConflictHandle)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"conflict handle = 0x%x client id = %d", conflict_handle, client);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_ReleaseConflictHandle(client, conflict_handle);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	MIL_LOG_1(stat,RELEASING_CONFLICT__CONFLICT_HANDLE_x, conflict_handle);

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CloseAllOpenConflicts(_in_	XCLIENT_ID		client_id)
{
	XDEBUG_DEFINE_FUNC(XRCM_CloseAllOpenConflicts)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "client id = %d", client_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_CloseAllOpenConflicts(client_id);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_LOW_REPORT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_ReleaseAllConflictsParams(void)
{
	XDEBUG_DEFINE_FUNC(RCM_ReleaseAllConflictsParams)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int i; /* Loop variable */

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Mark conflict info entries as free */
	for (i = 0; i < XRCM_MAX_CONFLICT_PARAMS; ++i)
	{
		InitConflictInfoEntry(&(ConflictInfoArr[i]));
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_LOW_REPORT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_BeginConflictSession(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XCLIENT_ID					client,
					_out_		XRCM_SESSION_HANDLE			*p_session)
{
    XDEBUG_DEFINE_FUNC(XRCM_BeginConflictSession)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u ,"conflict handle = 0x%x client id = %d", conflict_handle, client);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_BeginConflictSession(conflict_handle, client, p_session);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(XDEBUG_LABU_MSG_FLAG ,"session handle = %d stat: %s", *p_session, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_EndConflictSession(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XCLIENT_ID					client,
					_in_		XRCM_SESSION_HANDLE			session)
{
    XDEBUG_DEFINE_FUNC(XRCM_EndConflictSession)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_3(0u ,	"conflict handle = 0x%x client id = %d session handle = %d",
		conflict_handle, client, session);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_EndConflictSession(conflict_handle, client, session);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_OpenQuery(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_TYPE				query_type,
					_in_		XBOOL						consider_resolution,
					_out_		XRCM_QUERY_HANDLE			*p_query_handle)
{
    XDEBUG_DEFINE_FUNC(XRCM_OpenQuery)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u ,"conflict handle = 0x%x session handle = %d query type = %d consider_resolution = %d",
    		conflict_handle, session_handle, query_type, consider_resolution);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_OpenQuery(conflict_handle, session_handle, query_type,
		consider_resolution, XNULL, p_query_handle);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u ,"query handle = %d stat: %s", *p_query_handle, STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_OpenQueryWithParams(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE		session_handle,
					_in_		XRCM_QUERY_TYPE			query_type,
					_in_		XBOOL							consider_resolution,
					_in_		XRCM_QUERY_PARAMETERS*  query_parameters,
					_out_		XRCM_QUERY_HANDLE			*p_query_handle)
{
    XDEBUG_DEFINE_FUNC(XRCM_OpenQuery)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u ,"conflict handle = 0x%x session handle = %d query type = %d consider_resolution = %d",
    		conflict_handle, session_handle, query_type, consider_resolution);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_OpenQuery(conflict_handle, session_handle, query_type,
		consider_resolution, query_parameters,p_query_handle);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u ,"query handle = %d stat: %s", *p_query_handle, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_CloseQuery(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle)
{
    XDEBUG_DEFINE_FUNC(XRCM_CloseQuery)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_3(0u ,"conflict handle = 0x%x session handle = %d query handle = %d",
    		conflict_handle, session_handle, query_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);



	stat = CM_CloseQuery(conflict_handle, session_handle, query_handle);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetNextJobs(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_out_	XRCM_JOB_SET				*p_jobs)
{
    XDEBUG_DEFINE_FUNC(XRCM_QueryGetNextJobs)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u, "conflict handle = 0x%x session handle = %d query handle = %d set size = %d",
    	conflict_handle, session_handle, query_handle, p_jobs->max_jobs);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);


    stat = CM_QueryGetNextJobs(conflict_handle, session_handle, query_handle, p_jobs);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
	

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_SET_Print(p_jobs, OUT_PRINT);
#endif

	XDEBUG_EAPIEXIT_3(0u, "Number of returned jobs %d is all %d stat: %s", p_jobs->actual_num_jobs, p_jobs->is_all, STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetNextSets(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_		int							max_sets,
					_in_out_	XRCM_JOB_SET				p_jobs[],
					_out_		int							*p_num_sets)
{
    XDEBUG_DEFINE_FUNC(XRCM_QueryGetNextSets)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u, "conflict handle = 0x%x session handle = %d query handle = %d max sets = %d",
    	conflict_handle, session_handle,	query_handle, max_sets);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_QueryGetNextSets(conflict_handle, session_handle, query_handle,
		max_sets, p_jobs, p_num_sets);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_SET_Print(p_jobs, OUT_PRINT);
#endif

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetPrevJobs(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_out_	XRCM_JOB_SET				p_jobs[])
{
    XDEBUG_DEFINE_FUNC(XRCM_QueryGetPrevJobs)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u, "conflict handle = 0x%x session handle = %d query handle = %d set size %d",
    	conflict_handle, session_handle,	query_handle, p_jobs->max_jobs);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

    stat = CM_QueryGetPrevJobs(conflict_handle, session_handle, query_handle, p_jobs);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
	XDEBUG_LOW_REPORT_2(0u, "Number of returned jobs %d is all %d",
						p_jobs->actual_num_jobs,
						p_jobs->is_all);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_SET_Print(p_jobs, OUT_PRINT);
#endif

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetPrevSets(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_		int							max_sets,
					_in_out_	XRCM_JOB_SET				p_jobs[],
					_out_		int							*p_num_sets)
{
    XDEBUG_DEFINE_FUNC(XRCM_QueryGetPrevSets)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u, "conflict handle = 0x%x session handle = %d query handle = %d max sets %d",
    	conflict_handle, session_handle, query_handle, max_sets);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_QueryGetPrevSets(conflict_handle, session_handle, query_handle,
                                max_sets, p_jobs, p_num_sets);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_SET_Print(p_jobs, OUT_PRINT);
#endif

	XDEBUG_EAPIEXIT_4(0u, "Number of returned jobs %d is all %d num sets: %d stat: %s",
 				p_jobs->actual_num_jobs, p_jobs->is_all, *p_num_sets, STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	XRCM_QueryGetNumSets(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_out_		int							*p_num_sets)
{
    XDEBUG_DEFINE_FUNC(XRCM_QueryGetNumSets)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);
	
	XDEBUG_EAPIENTER_3(0u, "conflict handle - 0x%x session handle = %d query handle = %d",
    	conflict_handle, session_handle,	query_handle);

    /* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_QueryGetNumSets(conflict_handle, session_handle, query_handle,
		p_num_sets);
	XERR_GO(stat == X_OK);

        XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u, "num sets %d stat %d stat: %s", *p_num_sets, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	XRCM_QueryGetNumJobs(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_		int							set_index,
					_out_		int							*p_num_jobs)
{
    XDEBUG_DEFINE_FUNC(XRCM_QueryGetNumJobs)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_4(0u, "conflict handle = 0x%x session handle = %d query handle = %d set index %d",
    	conflict_handle, session_handle,	query_handle, set_index);

    /* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_QueryGetNumJobs(conflict_handle, session_handle, query_handle,
		set_index, p_num_jobs);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u, "num jobs %d stat: %s", *p_num_jobs,STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_AddJobToResolution(
					_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_	XRCM_SESSION_HANDLE			session_handle,
					_in_	XRCM_JOB_HANDLE				job,
					_in_	XRCM_CANCEL_PARAMS_HANDLE	cancel_params)
{
    XDEBUG_DEFINE_FUNC(XRCM_AddJobToResolution)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	CONFLICT_CANCEL_INFO cancel_info;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)cancel_params;

	XDEBUG_EAPIENTER_4(0u , "conflict handle = 0x%x session handle = %d job 0x%x cancel params 0x%x",
    		conflict_handle, session_handle,	job, cancel_params);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	cancel_info.info_type = E_CONFLICT_CANCEL_INFO_TYPE_DEFAULT;
	cancel_info.cancel_options = E_CONFLICT_CANCEL_OPTIONS_USER;

	stat = CM_UpdateResolution(conflict_handle, session_handle, job,
		E_RESOLUTION_ACTION_CANCEL, &cancel_info);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_RemoveJobFromResolution(
					_in_	 XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_	 XRCM_SESSION_HANDLE		session_handle,
					_in_	 XRCM_JOB_HANDLE			job)
{
	XDEBUG_DEFINE_FUNC(XRCM_RemoveJobFromResolution)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	CONFLICT_CANCEL_INFO cancel_info;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_3(0u ,"conflict handle = 0x%x session handle = %d job = 0x%x",
				conflict_handle, session_handle, job);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_UpdateResolution(conflict_handle, session_handle, job,
		E_RESOLUTION_ACTION_RESTORE, &cancel_info);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ResetResolution(
					_in_		XRCM_CONFLICT_HANDLE	conflict_handle,
					_in_		XRCM_SESSION_HANDLE		session_handle)
{
    XDEBUG_DEFINE_FUNC(XRCM_ResetResolution)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u,"conflict handle = 0x%x session handle = %d",	conflict_handle, session_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_ResetResolution(conflict_handle, session_handle);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_CommitResolution(
					_in_		XRCM_CONFLICT_HANDLE	conflict_handle,
					_in_		XRCM_SESSION_HANDLE		session_handle,
					_in_		XBOOL					only_if_resolved,
					_out_		XBOOL					*is_resolved)
{
    XDEBUG_DEFINE_FUNC(XRCM_CommitResolution)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_3(0u,"conflict handle = 0x%x session handle = %d only if resolved = %d",
    		conflict_handle,session_handle,	only_if_resolved);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);


	stat = CM_CommitResolution(conflict_handle, session_handle,
		only_if_resolved, is_resolved);
        XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	MIL_LOG_2(stat,COMMIT_RESOLUTION__CONFLICT_HANDLE_x_IS_RESOLVED_x,
    	conflict_handle,
		*is_resolved);

	XDEBUG_EAPIEXIT_2(0u, "is_resolved %d stat: %s", *is_resolved,STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_TestResolution(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_out_		XBOOL						*is_resolved)
{
    XDEBUG_DEFINE_FUNC(XRCM_TestResolution)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);
	
	XDEBUG_EAPIENTER_2(0u, "conflict handle = 0x%x session handle = %d",
    	conflict_handle,session_handle);

    /* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_TestResolution(conflict_handle, session_handle, is_resolved);
	XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u, "is_resolved %d stat: %s", *is_resolved,STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_IsResolved(
	_in_	XRCM_CONFLICT_HANDLE	conflict_handle,
	_out_	XBOOL					*p_resolved)
{
	XDEBUG_DEFINE_FUNC(XRCM_IsResolved)

	XSTATUS stat;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u, "conflict handle = 0x%x", conflict_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	stat = CM_IsResolved(conflict_handle, p_resolved);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_3(0u,"conflict handle = 0x%x is %s resolved stat: %s",
    		conflict_handle, ((*p_resolved)? "" : "NOT "),STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetConflictHandle(
				_in_	XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
				_in_	XCLIENT_ID					client,
				_out_	XRCM_CONFLICT_HANDLE		*p_conflict_handle,
				_out_	XBOOL						*p_exists)
{
    XDEBUG_DEFINE_FUNC(XRCM_GetConflictHandle)

    XSTATUS stat;
	XSTATUS lock_stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs = XNULL;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u, "param_bag = %d client_id = %d",	param_bag, client);

    /* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_ASSERT(p_exists);
	XDEBUG_ASSERT(p_conflict_handle);
	*p_exists = XFALSE;

	stat = IsValidConflictParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check that all necessary parameters have been set in the pBag */
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_OK_AB(stat);
	stat = p_cfg_funcs->is_conf_info_complete(&(ConflictInfoArr[array_index].conflict_info));
	XERR_GO(X_OK == stat);

	stat = CM_GetConflict(&(ConflictInfoArr[array_index].conflict_info), client, p_conflict_handle);
	XERR_OK_GO(stat);

	if(*p_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		*p_exists = XTRUE;
	}

	XDEBUG_EXIT_POINT;

	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	if(stat != X_OK)
	{
		*p_exists = XFALSE;
	}

	
	MIL_LOG_4(stat,CHECK_FOR_CONFLICT__CONFLICT_TYPE_d_RCM_CLIENT_x_CONFLICT_HANDLE_x_CONFLICT_EXISTS_d,
				ConflictInfoArr[array_index].conflict_info.conflict_type,
				client,
				*p_conflict_handle,
				*p_exists);

	
	XDEBUG_EAPIEXIT_5(0u, "client id = %d confclit type = %d conflict handle = 0x%x is exist = %d stat: %s",
		client, ConflictInfoArr[array_index].conflict_info.conflict_type, *p_conflict_handle, *p_exists, STAT_TO_STRING);

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS GetConflictInfo(
	_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
	_out_	CONFLICT_INFO			*p_info)
{
	XDEBUG_DEFINE_FUNC(GetConflictInfo)

	XSTATUS stat;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	static char info_string[CONFLICT_INFO_STRLEN];
#endif

	XDEBUG_LOW_REPORT_1(0u, "called with handle 0x%x", conflict_handle);

	stat = CM_GetConflictInfo(conflict_handle, p_info);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_1(0u, "returning info for conflict 0x%x",	conflict_handle);
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
	printf("0000 ^00000000 !LO	-%-4s <F:%s P:%s L:%d >%s\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, RCM_DEBUG_ConflictInfoToString(p_info, info_string));
#else
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_0(0u, RCM_DEBUG_ConflictInfoToString(p_info, info_string));
#endif
#endif

	XDEBUG_LOW_REPORT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetCatalogItemProgId(
					_in_		XRCM_JOB_HANDLE			job_handle,
					_out_		XPROGRAM_ID				*p_prog_id)
{
    XDEBUG_DEFINE_FUNC(XRCM_GetCatalogItemProgId)

    XSTATUS stat;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u, "job handle = 0x%x", job_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);


	stat = RCM_PROJ_JobGetProgId(job_handle, p_prog_id);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_2(0u, "prog id = %d stat: %s", *p_prog_id, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetTuneOptions(
			_in_	XLOCATOR 					*p_dest,
			_out_	XRCM_TUNE_OPTIONS			*p_tune_options)
{
	XDEBUG_DEFINE_FUNC(XRCM_GetTuneOptions)

	XSTATUS stat;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_1(0u, "dest  = %d", *p_dest);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

    stat = RCM_PROJ_GetTuneOptions(p_dest, p_tune_options, XNULL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_TUNE_OPTIONS_Print(p_tune_options);
#endif

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ResolutionIsJobCancelled(
			_in_	XRCM_CONFLICT_HANDLE	conflict_handle,
			_in_	XRCM_SESSION_HANDLE		session_handle,
			_in_	XRCM_JOB_HANDLE			job,
			_out_	XBOOL					*p_is_cancelled)
{
	XDEBUG_DEFINE_FUNC(XRCM_ResolutionIsJobCancelled)

    XSTATUS stat;
	XSTATUS lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_ASSERT(p_is_cancelled);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_EAPIENTER_3(0u, "conflict handle = 0x%x session handle = %d Job = 0x%x",
						conflict_handle, session_handle, job);

	stat = CM_ResolutionIsJobCancelled(
		conflict_handle, session_handle, job, p_is_cancelled);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}


	XDEBUG_EAPIEXIT_2(0u, "is cancelled: %d stat: %s", *p_is_cancelled ,STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

#ifndef USE_OSAL_INTERFACE_API
/*===========================================================================*/
PUBFUNC void RCM_AllowTaskReentrance(void)
{
	SyncData.allow_task_reentrance = XTRUE;
}


/*===========================================================================*/
PUBFUNC void RCM_ForbidTaskReentrance(void)
{
	SyncData.allow_task_reentrance = XFALSE;
}
#endif


/*===========================================================================*/
PUBFUNC XSTATUS RCM_SendMessage(_in_ XMSG *p_msg)
{
	XDEBUG_DEFINE_FUNC(RCM_SendMessage)

	XSTATUS stat = X_OK;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u, "Msg class %d type %s", p_msg->XCLASS, TYPE2STR_Xmsg(p_msg));

	XDEBUG_ASSERT(p_msg != XNULL);

#ifdef TEST_TIME
    stat = ASYNC_QUEUE_AddMessage(p_msg);
#else
    stat = XTVServicesMWSendMsg(p_msg);
#endif

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_ReceiveMessage (_in_ XMSG *p_msg)
{
	XDEBUG_DEFINE_FUNC(RCM_ReceiveMessage)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	int i = 0; /* loop variable */

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_EAPIENTER_2(0u, "Msg class %d type %s", p_msg->XCLASS, TYPE2STR_Xmsg(p_msg));

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_ASSERT(p_msg != XNULL);

	/* Dispatch message to registered IO clients */
	for (i = 0; i < NumIoClients; ++i)
	{
		stat = IoClients[i](p_msg);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_RegisterIoClient (_in_ RCM_IO_CLIENT client)
{
	XDEBUG_DEFINE_FUNC(RCM_RegisterIoClient)

	XSTATUS stat = X_OK;

    /* This function is called in RCM_Init context. */
    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_0);

	XDEBUG_APIENTER_0(0u, "Registering RCM message client");

	XDEBUG_ASSERT(NumIoClients < MAX_MESSAGES_CLIENTS);

	IoClients[NumIoClients] = client;
	NumIoClients++;

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_MW_Tuned(void)
{
	XDEBUG_DEFINE_FUNC(RCM_MW_Tuned)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XMSG	xmsg;

    /* Ensure this function is called after RCM_EnterMode(E_PVR_MODE) is finished. */
	XDEBUG_ASSERT( InitStage == E_RCM_INIT_STAGE_3 );

	XDEBUG_APIENTER_0(0u, "Time is available in the system.");

    /* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	WATCHER_MW_Tuned();
	TimeIsAvailable = XTRUE;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_DEBUG_BeginPrinting();
#endif

	xmsg.XCLASS = XTVSER_MSG_CLASS;
	xmsg.XTYPE = E_RCM_NOTIFY_INTERNAL_SELF_CHECKING;

	/* Send notification to RCM to check possible conflict based on time */
	stat = RCM_SendMessage(&xmsg);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL RCM_IsInPvrMode(void)
{
	XDEBUG_DEFINE_FUNC(RCM_IsInPvrMode)
	return (InitStage >  E_RCM_INIT_STAGE_2) ? XTRUE : XFALSE;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobPriority(XRCM_JOB_HANDLE	job,
								   E_JOB_PRIORITY	priority)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobPriority)

	XSTATUS stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	EXTENDED_CONFLICT_INFO	extended_conf_info;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "job handle = 0x%x job priority = %d", job,	priority);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);

	stat = JOBS_SetJobPriority (job, priority);
    XERR_OK_GO(stat);

	extended_conf_info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_SET_PRIORITY;
	extended_conf_info.coordinator_info.job_handle = job;

	stat = CM_Notify(&extended_conf_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_UpdateJobStrategy(_in_		XRCM_JOB_HANDLE		job,
									   _in_		XULONG				strategy)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdatetJobStrategy)

	XSTATUS stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	
    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "job handle = 0x%x job strategy = %d", job, strategy);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
    XERR_OK_GO (lock_stat);

	stat = JOBS_UpdateJobStrategy(job, strategy);
    XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
	
	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_TransferOwnership (
				  _in_		XRCM_JOB_HANDLE		orig_job_handle,
				  _in_		RCM_CLIENT_HANDLE	client_handle,
				  _out_ 	XRCM_JOB_HANDLE		*p_new_job_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_TransferOwnership)

	XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_OK;
	RCM_JOB_PARAMS_HANDLE	pbag_handle = RCM_JOB_PARAMS_HANDLE_ILLEGAL;
	XPROGRAM_ID	prog_id;

	XDEBUG_APIENTER_2(0u, "original job handle = 0x%x rcm client handle = %d ", orig_job_handle, client_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
        XERR_OK_GO (lock_stat);

	/* Gets the prog id of the original job. */
	stat = RCM_PROJ_JobGetProgId(orig_job_handle, &prog_id);
	XERR_OK_AB(stat);

	/* set parameters for creating RECORDING_JOB */
	stat = RCM_CreateJobParams(&pbag_handle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobType(pbag_handle, E_RCM_JOB_TYPE_RECORDING);
	XERR_OK_AB(stat);

	stat = RCM_SetJobClientHandle(pbag_handle, client_handle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobProgId(pbag_handle, prog_id);
	XERR_OK_AB(stat);

	stat = JOBS_ReplaceJob(orig_job_handle, pbag_handle,
							client_handle,	p_new_job_handle);
	XERR_OK_AB(stat);

	XDEBUG_APIEXIT_2(0u, "Job 0x%x was replaced by a recording job 0x%x ",	orig_job_handle,*p_new_job_handle);

	XDEBUG_EXIT_POINT;

	if ( pbag_handle != RCM_JOB_PARAMS_HANDLE_ILLEGAL )
	{
		RCM_ReleaseJobParams(pbag_handle);
	}
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CreateJobParams(
					_out_	RCM_JOB_PARAMS_HANDLE		*p_param_bag)
{
	XDEBUG_DEFINE_FUNC(RCM_CreateJobParams)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int i;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_ASSERT(p_param_bag != XNULL);

	/* Find free job info entry */
	for (i = 0; i < RCM_MAX_CREATE_PARAMS; ++i)
	{
		if (XTRUE == JobParamsArr[i].is_free)
		{
			JobParamsArr[i].is_free = XFALSE;
			/* The entry index is the parameter bag handle */
			*p_param_bag = IndexToPbagHandle(i);
			break;
		}
	}

	if (RCM_MAX_CREATE_PARAMS == i)
	{
		/* There aren't any free slots */
		XERR_RAISE(stat, XRCM_ERR_CANT_ALLOCATE);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

    XDEBUG_APIEXIT_2(0u, "Creating job params param_bag_handle 0x%x stat: %s", *p_param_bag, STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_ReleaseJobParams(	RCM_JOB_PARAMS_HANDLE	param_bag)
{
    XDEBUG_DEFINE_FUNC(RCM_ReleaseJobParams)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Mark entry as free */
	InitJobParamasInfoEntry(&(JobParamsArr[array_index]));

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u, "Releasing job params param bag handle %d stat: %s",param_bag, STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}
PUBFUNC XSTATUS RCM_SetJobCreationParam(
                    _in_ RCM_JOB_PARAMS_HANDLE           param_bag,
                    _in_ RCM_JOB_CREATION_PARAM_TYPE     param_type,
                    _in_ XDATA                           *param_value)
{
    XDEBUG_DEFINE_FUNC(RCM_SetJobCreationParam)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	switch(param_type)
	{
    	case E_RCM_JOB_CREATION_PARAM_JOB_TYPE:
			JobParamsArr[array_index].job_params.type = *((RCM_JOB_TYPE *)param_value->data);
			break;
			
	    case E_RCM_JOB_CREATION_PARAM_PROG_ID:
			JobParamsArr[array_index].job_params.prog_id = *((XPROGRAM_ID *)param_value->data);
			break;
			
	    case E_RCM_JOB_CREATION_PARAM_CLIENT_HDL:
			JobParamsArr[array_index].job_params.client = *((RCM_CLIENT_HANDLE *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_FE_TYPE:
			JobParamsArr[array_index].job_params.frontend_type = *((XFRONTEND_TYPE *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_RB_HDL:
			JobParamsArr[array_index].job_params.rb_handle = *((XPVR_RB_HANDLE *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_JOB_STRATEGY:
			JobParamsArr[array_index].job_params.strategy = *((XULONG *)param_value->data);
			break;

		case E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE:
			JobParamsArr[array_index].job_params.streaming_type = *((RCM_STREAMING_TYPE *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_SRC_LOCATOR:
			JobParamsArr[array_index].job_params.p_source =  (XLOCATOR *) param_value->data;
			break;
			
		case E_RCM_JOB_CREATION_PARAM_DEST_LOCATOR:
			JobParamsArr[array_index].job_params.p_dest = (XLOCATOR *) param_value->data;
			break;
			
		case E_RCM_JOB_CREATION_PARAM_PRE_REQ_PRIORITY:
			JobParamsArr[array_index].job_params.pre_request_priority = *((E_JOB_PRIORITY *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_POST_REQ_PRIORITY:
			JobParamsArr[array_index].job_params.post_request_priority = *((E_JOB_PRIORITY *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_HOST_ID:
			JobParamsArr[array_index].job_params.host_id = *((RCM_HOST_ID *)param_value->data);
			break;
			
		case E_RCM_JOB_CREATION_PARAM_SPECIFIC_TUNER_ID:
			JobParamsArr[array_index].job_params.specific_tuner_physical_id = *((RCM_RESOURCE_INSTANCE_ID *)param_value->data);
			break;

		case E_RCM_JOB_CREATION_PARAM_LIVEJOB_TYPE:
			JobParamsArr[array_index].job_params.live_job_subtype = *((E_RCM_LIVEJOB_TYPE *)param_value->data);
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown Job creation param type");
			break;
			
	}
	
	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u, "Setting job params param bag handle %d stat: %s",param_bag, STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

PUBFUNC XSTATUS RCM_GetJobCreationParam(
                    _in_ RCM_JOB_PARAMS_HANDLE           param_bag,
                    _in_ RCM_JOB_CREATION_PARAM_TYPE     param_type,
                    _out_ XDATA                          *param_value)
{
    XDEBUG_DEFINE_FUNC(RCM_GetJobCreationParam)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	switch(param_type)
	{
    	case E_RCM_JOB_CREATION_PARAM_JOB_TYPE:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.type, sizeof(RCM_JOB_TYPE));
			break;
			
	    case E_RCM_JOB_CREATION_PARAM_PROG_ID:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.prog_id, sizeof(XPROGRAM_ID));
			break;
			
	    case E_RCM_JOB_CREATION_PARAM_CLIENT_HDL:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.client, sizeof(RCM_CLIENT_HANDLE));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_FE_TYPE:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.frontend_type, sizeof(XFRONTEND_TYPE));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_RB_HDL:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.rb_handle, sizeof(XPVR_RB_HANDLE));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_JOB_STRATEGY:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.strategy, sizeof(XULONG));
			break;

		case E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.streaming_type, sizeof(RCM_STREAMING_TYPE));
			break;

		case E_RCM_JOB_CREATION_PARAM_SRC_LOCATOR:
			memcpy(param_value->data, JobParamsArr[array_index].job_params.p_source, sizeof(XLOCATOR));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_DEST_LOCATOR:
			memcpy(param_value->data, JobParamsArr[array_index].job_params.p_dest, sizeof(XLOCATOR));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_PRE_REQ_PRIORITY:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.pre_request_priority, sizeof(E_JOB_PRIORITY));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_POST_REQ_PRIORITY:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.post_request_priority, sizeof(E_JOB_PRIORITY));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_HOST_ID:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.host_id, sizeof(RCM_HOST_ID));
			break;
			
		case E_RCM_JOB_CREATION_PARAM_SPECIFIC_TUNER_ID:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.specific_tuner_physical_id, sizeof(RCM_RESOURCE_INSTANCE_ID));
			break;

		case E_RCM_JOB_CREATION_PARAM_LIVEJOB_TYPE:
			memcpy(param_value->data, &JobParamsArr[array_index].job_params.live_job_subtype, sizeof(E_RCM_LIVEJOB_TYPE));
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown Job creation param type");
			break;
			
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u, "Getting job params param bag handle %d stat: %s",param_bag, STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

PUBFUNC XSTATUS RCM_SetFrontEndType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XFRONTEND_TYPE			frontend_type)
{
	XDEBUG_DEFINE_FUNC(RCM_SetFrontEndType)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE			job_type;

	int array_index = PbagHandleIndex(param_bag);

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "Setting frontend type. param_bag = %d front_end = %d", param_bag,frontend_type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_RECORDING:
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		case E_RCM_JOB_TYPE_LIVE:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
#if defined (XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_RBSTREAMING_SUPPORT)
      case E_RCM_JOB_TYPE_STREAMING:
#endif
			/* Add data to entry */
			JobParamsArr[array_index].job_params.frontend_type = frontend_type;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Job type %d is not supported for setting frontend", job_type);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;

}


PUBFUNC XSTATUS RCM_GetFrontEndType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XFRONTEND_TYPE			*p_frontend_type)
{
	XDEBUG_DEFINE_FUNC(RCM_GetFrontEndType)

	XSTATUS stat = X_OK;
	int array_index = PbagHandleIndex(param_bag);

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d ", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_frontend_type = JobParamsArr[array_index].job_params.frontend_type;

	XDEBUG_EXIT_POINT;
	/* If the error status is due to clone context skip teh error printing */
	if ( param_bag == RCM_JOB_PARAMS_CLONE_HANDLE )
	{
		XDEBUG_APIEXIT_0(0u, " Get type is irrelavnt in clone context");
	}
	else
	{
		XDEBUG_APIEXIT_2(0u, "frontend_type = %d stat: %s", *p_frontend_type, STAT_TO_STRING);

		DEBUG_ERR_STAT(stat);
	}
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetLivePlayType(_in_    RCM_JOB_PARAMS_HANDLE    param_bag,
                                    _in_    E_RCM_LIVE_PLAY_TYPE      live_play_type)
{
	XDEBUG_DEFINE_FUNC(RCM_SetLivePlayType)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE			job_type;

	int array_index = PbagHandleIndex(param_bag);

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "Setting live_play_type. param_bag = %d live_play_type = %d", param_bag,live_play_type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
			/* Add data to entry */
			JobParamsArr[array_index].job_params.live_play_type = live_play_type;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Job type %d is not supported for setting live_play_type", job_type);
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;

}

PUBFUNC XSTATUS RCM_GetLivePlayType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	E_RCM_LIVE_PLAY_TYPE	*p_live_play_type)
{
	XDEBUG_DEFINE_FUNC(RCM_GetFrontEndType)

	XSTATUS stat = X_OK;
	int array_index = PbagHandleIndex(param_bag);

	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d ", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_live_play_type = JobParamsArr[array_index].job_params.live_play_type;

	XDEBUG_EXIT_POINT;
	/* If the error status is due to clone context skip teh error printing */
	if ( param_bag == RCM_JOB_PARAMS_CLONE_HANDLE )
	{
		XDEBUG_APIEXIT_0(0u, " Get type is irrelavnt in clone context");
	}
	else
	{
		XDEBUG_APIEXIT_2(0u, "live_play_type = %d stat: %s", *p_live_play_type, STAT_TO_STRING);

		DEBUG_ERR_STAT(stat);
	}
	return stat;

}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	RCM_JOB_TYPE			job_type)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobType)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "Setting job type. param_bag = %d job_type = %d",	param_bag,job_type);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_RECORDING:
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		case E_RCM_JOB_TYPE_LIVE:
		case E_RCM_JOB_TYPE_CDL:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
		case E_RCM_JOB_TYPE_CONTENT_STREAM:			
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		case E_RCM_JOB_TYPE_TRANSCODE:			
#endif			
      case E_RCM_JOB_TYPE_STREAMING:
			/* Add data to entry */
			JobParamsArr[array_index].job_params.type= job_type;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Job type %d is not supported", job_type);
			XDEBUG_ASSERT_ZERO("Job type is not supported");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	RCM_JOB_TYPE			*p_job_type)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobType)

    XSTATUS stat = X_OK;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d ", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_job_type = JobParamsArr[array_index].job_params.type;

	XDEBUG_EXIT_POINT;
	/* If the error status is due to clone context skip teh error printing */
	if ( param_bag == RCM_JOB_PARAMS_CLONE_HANDLE )
	{
		XDEBUG_APIEXIT_0(0u, " Get type is irrelavnt in clone context");
	}
	else
	{
		XDEBUG_APIEXIT_2(0u, "job_type = %d stat: %s", *p_job_type, STAT_TO_STRING);
		
		DEBUG_ERR_STAT(stat);
	}
	return stat;

}
/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobSourceLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_source)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobSourceLocator)

    XSTATUS				stat = X_OK;
	XSTATUS				lock_stat = X_ERROR;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XUCHAR event_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

		TYPE2STR_Xlocator(p_source, event_str);

		XDEBUG_APIENTER_2(0u, "Setting source locator. param_bag 0x%x locator event:\n%s",
						param_bag,event_str);
	}
#endif

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
		case E_RCM_JOB_TYPE_STREAMING:
			/* Add data to entry */
			JobParamsArr[array_index].job_params.p_source = p_source;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting source locator is not relevant for job type %d is not supported", job_type);
			XDEBUG_ASSERT_ZERO("Setting source locator is not relevant for the job type of the param bag");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobSourceLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XLOCATOR				**p_source)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobSourceLocator)

	XSTATUS				stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_source = JobParamsArr[array_index].job_params.p_source;

	XDEBUG_EXIT_POINT;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XUCHAR event_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

		TYPE2STR_Xlocator(JobParamsArr[array_index].job_params.p_source, event_str);

		XDEBUG_APIEXIT_2(0u, "Source locator. param_bag 0x%x locator event:\n%s",
						param_bag, event_str);
	}
#endif

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobDestLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_dest)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobDestLocator)

    XSTATUS			stat = X_OK;
	XSTATUS			lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_3(0u, "Setting DestLocator param bag = %d devoder id = %d tag = %d",
 						param_bag,p_dest->type.decoder.decoder_id,p_dest->type.decoder.tag);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
 case E_RCM_JOB_TYPE_STREAMING:
			JobParamsArr[array_index].job_params.p_dest= p_dest;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting destination locator is not relevant for job type %d is not supported", job_type);
			XDEBUG_ASSERT_ZERO("Setting destination locator is not relevant for the job type of the param bag");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobDestLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XLOCATOR				**p_dest)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobDestLocator)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "param bag = %d ", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_dest = JobParamsArr[array_index].job_params.p_dest;

	XDEBUG_EXIT_POINT;

	
	XDEBUG_APIEXIT_3(0u, "param bag = %d devoder id = %d tag = %d",
 						param_bag,(*p_dest)->type.decoder.decoder_id,(*p_dest)->type.decoder.tag);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobStrategy(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XULONG					strategy)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobStrategy)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int				array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_APIENTER_2(0u, "Setting Live strategy param bag %d strategy = %d",
 						param_bag, strategy);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
case E_RCM_JOB_TYPE_STREAMING:
			JobParamsArr[array_index].job_params.strategy = strategy;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting strategy is relevant only for LIVE job. job type %d is not supported", job_type);
			XDEBUG_ASSERT_ZERO("Setting strategy is relevant only for LIVE job");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobStrategy(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XULONG					*p_strategy)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobStrategy)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "strategy param_bag 0x%x", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_strategy = JobParamsArr[array_index].job_params.strategy;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "strategy = %d stat: %s", *p_strategy,STAT_TO_STRING);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetHostId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_HOST_ID					host_id)
{
	XDEBUG_DEFINE_FUNC(RCM_SetHostId)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);
    
	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "host id param_bag 0x%x host_id = %d", param_bag, host_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
			JobParamsArr[array_index].job_params.host_id = host_id;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting host id is relevant only for LIVE job. job type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting host id is relevant only for LIVE job");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetHostId(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	RCM_HOST_ID				*p_host_id)
{
	XDEBUG_DEFINE_FUNC(RCM_GetHostId)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

    XDEBUG_APIENTER_1(0u, "host id param bag %d", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_host_id = JobParamsArr[array_index].job_params.host_id;

	XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_2(0u, "host id = %d stat: %s", *p_host_id,STAT_TO_STRING);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobSpecificTuner(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_RESOURCE_INSTANCE_ID	specific_tuner_physical_id)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobSpecificTuner)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);
    
	CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "job specific tuner param_bag 0x%x specific_tuner_physical_id = %d",
 						param_bag,specific_tuner_physical_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	/* specify a tuner is valid only if host id is defined. */
	XDEBUG_ASSERT(JobParamsArr[array_index].job_params.host_id != RCM_HOST_ID_ILLEGAL);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
			JobParamsArr[array_index].job_params.specific_tuner_physical_id = specific_tuner_physical_id;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting specific_tuner_physical_id is relevant only for LIVE job. job type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting specific_tuner_physical_id is relevant only for LIVE job");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobSpecificTuner(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	RCM_RESOURCE_INSTANCE_ID	*p_spec_tuner_id)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobSpecificTuner)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "job specific tuner param_bag 0x%x", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_spec_tuner_id = JobParamsArr[array_index].job_params.specific_tuner_physical_id;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "specific_tuner_physical_id = %d stat: %s", *p_spec_tuner_id, STAT_TO_STRING);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobProgHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGHANDLE					prog_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobProgHandle)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "CDL prog handle param_bag 0x%x prog_handle = 0x%x",
						param_bag,prog_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_CDL:
			JobParamsArr[array_index].job_params.prog_handle = prog_handle;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting prog_handle is relevant only for CDL job. job type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting prog_handle is relevant only for CDL job");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobProgHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XPROGHANDLE					*p_prog_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobProgHandle)

	XSTATUS		stat = X_OK;


	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "CDL prog handle param_bag 0x%x", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_prog_handle = JobParamsArr[array_index].job_params.prog_handle;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "prog_handle = 0x%x stat: %s", *p_prog_handle, STAT_TO_STRING);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobProgId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGRAM_ID					prog_id)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobProgHandle)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "Setting prog id param bag = %d prog id = %d", param_bag,	prog_id);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_CDL:
		case E_RCM_JOB_TYPE_RECORDING:
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		case E_RCM_JOB_TYPE_TRANSCODE:
#endif
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
		case E_RCM_JOB_TYPE_CONTENT_STREAM:
#endif
			JobParamsArr[array_index].job_params.prog_id = prog_id;
			break;
		
		default:
			XDEBUG_ERROR_1(0u, "Setting prog_id is relevant only for CDL and RECORDING jobs. job type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting prog_id is relevant only for CDL and RECORIDING jobs");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobProgId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XPROGRAM_ID					*p_prog_id)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobProgId)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

    XDEBUG_APIENTER_1(0u, "prog id param bag = %d", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_prog_id = JobParamsArr[array_index].job_params.prog_id;

	XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_2(0u, "prog_id = 0x%x stat: %s", *p_prog_id,STAT_TO_STRING);
	
	return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS RCM_GetJobDbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XCATHANDLE	 *p_db_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobDbHandle)

	XSTATUS		stat = XSTATUS_OK;

	int array_index = PbagHandleIndex(param_bag);

	 XDEBUG_APIENTER_1(0u, "db_handle param bag = %d", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(XSTATUS_OK == stat);

	*p_db_handle = JobParamsArr[array_index].job_params.db_handle;

	XDEBUG_EXIT_POINT;

	 XDEBUG_APIEXIT_2(0u, "db_handle = 0x%x stat: %s", *p_db_handle,STAT_TO_STRING);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobRbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPVR_RB_HANDLE				rb_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobRbHandle)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

    XDEBUG_APIENTER_2(0u, "Setting rb handle param bag = %d rb_handle = %d",param_bag, rb_handle);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			JobParamsArr[array_index].job_params.rb_handle = rb_handle;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting rb handle is relevant only for RB job. job type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting rb handle is relevant only for RB job");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

    XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobRbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XPVR_RB_HANDLE				*p_rb_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobRbHandle)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

    XDEBUG_APIENTER_1(0u, "Rb_handle param bag = %d",param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_rb_handle = JobParamsArr[array_index].job_params.rb_handle;

	XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_2(0u, "Setting rb_handle = 0x%x stat: %s", *p_rb_handle,STAT_TO_STRING);
    
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobClientHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_CLIENT_HANDLE			client_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobClientHandle)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "Setting client handle param_bag 0x%x client_handle = 0x%x",
  					param_bag,client_handle);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_RECORDING:
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		case E_RCM_JOB_TYPE_LIVE:
		case E_RCM_JOB_TYPE_CDL:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
		case E_RCM_JOB_TYPE_CONTENT_STREAM:
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
		case E_RCM_JOB_TYPE_TRANSCODE:
#endif			
case E_RCM_JOB_TYPE_STREAMING:
			JobParamsArr[array_index].job_params.client = client_handle;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Job type %d is not supported", job_type);
			XDEBUG_ASSERT_ZERO("Job type is not supported");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobClientHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	RCM_CLIENT_HANDLE			*p_client_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobClientHandle)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "param_bag 0x%x", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_client_handle = JobParamsArr[array_index].job_params.client;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "client handle = %d stat: %s",*p_client_handle,STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobPriorityBefore(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			pre_request_priority)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobPriorityBefore)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	
	XDEBUG_APIENTER_2(0u, "param bag = %d pre request priority = %d",
  						param_bag, pre_request_priority);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			JobParamsArr[array_index].job_params.pre_request_priority = pre_request_priority;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting priority is relevant only for LIVE type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting priority is relevant only for LIVE type");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobPriorityBefore(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	E_JOB_PRIORITY			*p_pre_request_priority)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobPriorityBefore)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_pre_request_priority = JobParamsArr[array_index].job_params.pre_request_priority;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "pre request priority = %d stat: %s", *p_pre_request_priority,STAT_TO_STRING);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_SetJobPriorityAfter(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			post_request_priority)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobPriorityAfter)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;
	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_2(0u, "param bag = %d post request priority = %d",
  						param_bag,	post_request_priority);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	job_type = GetJobTypeFromParamBag(array_index);

	/* Check if job type is supported */
	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
			JobParamsArr[array_index].job_params.post_request_priority= post_request_priority;
			break;
		default:
			XDEBUG_ERROR_1(0u, "Setting priority is relevant only for LIVE type %d ", job_type);
			XDEBUG_ASSERT_ZERO("Setting priority is relevant only for LIVE type");
	}

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetJobPriorityAfter(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	E_JOB_PRIORITY			*p_post_request_priority)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobPriorityAfter)

	XSTATUS		stat = X_OK;

	int array_index = PbagHandleIndex(param_bag);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);

	*p_post_request_priority = JobParamsArr[array_index].job_params.post_request_priority;

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_2(0u, "post request priority = %d stat: %s", *p_post_request_priority,STAT_TO_STRING);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CreateJobWithParams(
					_in_		RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_		XRCM_JOB_HANDLE			*p_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_CreateJobWithParams)

    XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;

	int array_index = PbagHandleIndex(param_bag);

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	XDEBUG_APIENTER_1(0u, "param bag = %d", param_bag);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	/* Verify handle validity */
	stat = IsValidJobParamsParamBagIndex(array_index);
	XERR_GO(X_OK == stat);
	
	if (rcm_current_mode == SYSTEM_MODE_FULL_PVR)
	{
		if(JobParamsArr[array_index].job_params.prog_id == 0xFFFFFFFE)
		{
			RCM_PROJ_GetInternalDBHandle (&JobParamsArr[array_index].job_params.db_handle);
		}
		else
		{
			RCM_PROJ_GetCatalogHandle (&JobParamsArr[array_index].job_params.db_handle);
		}
	}

	stat = JOBS_CreateJob (param_bag, JobParamsArr[array_index].job_params.client , p_handle);
    if(stat == XRCM_ERR_CANT_ALLOCATE)
	{
		/* Get teh type for debug info */
		#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		{
			RCM_JOB_TYPE	type;

			stat = RCM_GetJobType(param_bag, &type);
			XDEBUG_ERROR_1(0u, "Can not allocate memory for creating a new type %d", type);
		}
		#endif
			XERR_OK_GO(stat);
	}
	/* Assert if stat is not X_OK and not XRCM_ERR_CANT_ALLOCATE */
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_2(0u, "Created job handle = 0x%x stat: %s", *p_handle,STAT_TO_STRING);
	
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_NotifyLiveRunning(
					_in_		XRCM_JOB_HANDLE		job)
{
	XDEBUG_DEFINE_FUNC(RCM_NotifyLiveRunning)

    XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_APIENTER_1(0u, "RCM is Notified that job 0x%x is running", job);

	stat = RCM_PROJ_NotifyLiveRunning (job);
    XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u, "stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetNumEnabledTuners (
					XULONG			num_enabled_tuners)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetNumEnabledTuners)

    XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;

    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);

	XDEBUG_APIENTER_1(0u, "RCM is Notified %d amount of tuners should be enabled", num_enabled_tuners);
	XDEBUG_ASSERT(num_enabled_tuners <= MAX_TUNERS);
	
	stat = RCM_PROJ_SetNumEnabledTuners (num_enabled_tuners);
    XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u,"stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
	return stat;

}

/*===========================================================================*/
XSTATUS XRCM_GetJobPropValue(_in_ XRCM_JOB_HANDLE  jobHndl,
                             _in_ XRCM_JOB_PROP    prop,
                            _in_out_ XDATA         *pData)
{
	XDEBUG_DEFINE_FUNC(XRCM_GetJobPropValue)

    XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;
    
    CHECK_RCM_INIT_STAGE(E_RCM_INIT_STAGE_2);

	/* Lock the RCM module */
	lock_stat = RCM_AcquireSemaphore();
	stat = lock_stat;
	XERR_GO (lock_stat == X_OK);
	XDEBUG_APIENTER_2(0u, "Get property for %d, property %d", jobHndl, prop);

    switch(prop)
    {
        case XRCM_JOB_PROP_PROG_ID:
        {
            XPROGRAM_ID prog_id;
            
            stat = RCM_PROJ_JobGetProgId(jobHndl, &prog_id);
            XERR_GO(stat == X_OK);

            pData->length = sizeof(XPROGRAM_ID);
            memcpy(pData->data, &prog_id, pData->length);
        }
        break;
        case XRCM_JOB_PROP_DEST_LOCATOR:
        {
            RCM_JOB* p_job = NULL;
            RCM_JOB_TYPE jobType;
            XLOCATOR dest;

            stat = JOBS_GetJobByHandle(jobHndl, &p_job);
        	XERR_OK_GO(stat);

            stat = JOB_GetType(p_job, &jobType);
        	XERR_OK_GO(stat);
            
            switch(jobType)
            {
                case E_RCM_JOB_TYPE_LIVE:
                {
                    stat = JOB_GetAssociatedDisplay(p_job,&dest);
                    XERR_OK_GO(stat);
                    
                    pData->length = sizeof(XLOCATOR);
                    memcpy((void*)pData->data,(void*)&dest,sizeof(XLOCATOR));     	
                }
                break;
                default:
                    stat = XSTATUS_PARAM_ERROR;
                    break;
            }
        }
        break;
        default:
             stat = XSTATUS_PARAM_ERROR;
            break;
    }

	XDEBUG_EXIT_POINT;
	if (lock_stat == X_OK)
	{
		/* Unlock the RCM module */
		RCM_ReleaseSemaphore();
	}

	XDEBUG_APIEXIT_1(0u,"stat: %s", STAT_TO_STRING );

	DEBUG_ERR_STAT(stat);
    return stat;
}

/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*\
 * Description: Adds update job info to the cached updates of a batch session.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UpdateSession_AddToCache(
									   _in_		RCM_UPDATE_SESSION		*p_cache,
									   _in_		XRCM_JOB_HANDLE			job,
									   _in_		RCM_JOB_UPDATE_INFO		*p_info)
{
    XDEBUG_DEFINE_FUNC(UpdateSession_AddToCache)

    XSTATUS stat = X_OK;

	/* Check if the update cache is full */
    XERR_AB(p_cache->actual_size < RCM_MAX_UPDATES_PER_SESSION);

	/* Copy the update data into the buffer */
	p_cache->update[p_cache->actual_size].job = job;
	memcpy (&(p_cache->update[p_cache->actual_size].update_info), p_info,
		sizeof(RCM_JOB_UPDATE_INFO) );

	/* Increment actual_size */
	(p_cache->actual_size)++;

    XDEBUG_EXIT_POINT;
	DEBUG_ERR_STAT(stat);
	return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void PrintUpdateSession(
	_in_ RCM_BATCH_UPDATE_HANDLE	handle,
	_in_ RCM_UPDATE_SESSION			*p_cache)
{
	XDEBUG_DEFINE_FUNC(BatchPrint)

	static char info_string[JOB_UPDATE_INFO_STRLEN];
	int	i;

	if(p_cache->actual_size < PRINTED_CACHE_SIZE)
	{
		return;
	}

	XDEBUG_LOW_REPORT_2(0u, "--- Printing batch handle 0x%x of size %d --- Start ---",
		handle, p_cache->actual_size);

	for(i = 0 ; i < p_cache->actual_size ; ++i)
	{
		XDEBUG_LOW_REPORT_2(0u, "#%d: %s", i+1,
			RCM_DEBUG_JobUpdateInfoToString(p_cache->update[i].job,
			&(p_cache->update[i].update_info), info_string));
	}

	XDEBUG_LOW_REPORT_2(0u, "--- Printing batch handle 0x%x of size %d --- End ---",
		handle, p_cache->actual_size);
}

/*---------------------------------------------------------------------------*/
PRVFUNC char* ErrToString(XULONG err)
/*!<
  \Description: Returns a string representation for XRCM error statuses.
				Returns "UNKNOWN" for unsupported error codes (Seems like returning
				"UNSUPPORTED" by this function could be confusing when reading logs).
  \Parameters:
	\- err : Error code to print
  \Returns: See Description.
\*---------------------------------------------------------------------------*/
{
	char *ret = "UNKNOWN";
	switch (err)
	{
	case X_ERROR:
		ret = "X_ERROR";
		break;
	case XRCM_ERR_CANT_ALLOCATE:
		ret = "XRCM_ERR_CANT_ALLOCATE";
		break;
	case XRCM_ERR_INVALID_PARAMS:
		ret = "XRCM_ERR_INVALID_PARAMS";
		break;
	case XRCM_ERR_INVALID_HANDLE:
		ret = "XRCM_ERR_INVALID_HANDLE";
		break;
	default:
		break;
	} /* switch */
	return ret;
}
#else
PRVFUNC char* ErrToString(XULONG err)
{
    return "";
}
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */


/*---------------------------------------------------------------------------*/
PRVFUNC void InternalConflictPbagInit(void)
/*!<
  \Description: Initialization of coordinator internal structures
  \Parameters:
      \- void :
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	int i; /* Loop variable */

	/* Mark conflict info entries as free */
	for (i = 0; i < XRCM_MAX_CONFLICT_PARAMS; ++i)
	{
		InitConflictInfoEntry(&(ConflictInfoArr[i]));
	}

	NumResolvers = 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void InitConflictInfoEntry(CONFLICT_INFO_ENTRY *p_conf_info_entry)
/*!<
  \Description: Initialization of a conflict info entry
  \Parameters:
      \- p_conf_info_entry : Entry to initialize
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	p_conf_info_entry->is_free = XTRUE;
	p_conf_info_entry->conflict_info.conflict_type = E_XRCM_TYPE_UNDEF;
	p_conf_info_entry->conflict_info.conflict_strategy = E_XRCM_STRATEGY_VAL_UNDEF;
	
	XMW_LOCATOR_MakeNull(&(p_conf_info_entry->conflict_info.specific_info.live_info.src));
	
	XMW_LOCATOR_MakeNull(&(p_conf_info_entry->conflict_info.specific_info.live_info.dest));

	p_conf_info_entry->conflict_info.specific_info.cat_item_info.program_id = XPROGRAM_ID_ILLEGAL;
	p_conf_info_entry->conflict_info.specific_info.live_info.live_type = E_RCM_LIVEJOB_TYPE_UNDEF;
	p_conf_info_entry->conflict_info.specific_info.live_info.strategy = F_XPVR_LIVE_STRATEGY_NONE;
	p_conf_info_entry->conflict_info.specific_info.live_info.priority = E_JOB_PRIORITY_INVALID;
	p_conf_info_entry->conflict_info.specific_info.live_info.specific_physical_tuner = RCM_RESOURCE_INSTANCE_ID_ILLEGAL; /* Illegal value for int */
	p_conf_info_entry->conflict_info.additional_info.disk_info.quota_id = XQUOTA_ID_ILLEGAL;

    /*initializing the quota_part_handle to XQUOTA_PART_ILLEGAL by default , for internal disk's DSC
    it should be XQUOTA_PART_ILLEGAL, for ehdd'S DSC clients will set the XQUOTA_PART_ILLEGAL*/
    p_conf_info_entry->conflict_info.additional_info.disk_info.quota_part_handle = XQUOTA_PART_ILLEGAL;

	/* Note that because p_conf_info_entry->conflict_info.specific_info is a union
	so we can't set the recording prog_id without affecting the src locator */
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsValidConflictParamBagIndex(int array_index)
/*!<
  \Description: Checks the validity of the given param_bag. A param_bag is considered valid
				if it in use. If array_index is out of range it is also considered invalid.
				If bag is valid returns X_OK, otherwise returns XRCM_ERR_INVALID_HANDLE
  \Parameters:
      \- param_bag : bag to check
  \Returns: See description
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsValidConflictParamBagIndex)

	XSTATUS stat = X_OK;

	/* Verify handle validity */
	if ( (array_index < 0) || (array_index >= XRCM_MAX_CONFLICT_PARAMS) )
	{
		XERR_RAISE(stat, XRCM_ERR_INVALID_HANDLE);
	}

	/* Check if handle is of a valid entry */
	if (XTRUE == ConflictInfoArr[array_index].is_free)
	{
		/* Raise an error instead of setting new value to stat so it will jump up in log files */
		XERR_RAISE (stat, XRCM_ERR_INVALID_HANDLE);
	}

	XDEBUG_EXIT_POINT;
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void InternalJobParamsPbagInit(void)
/*!<
  \Description: Initialization of coordinator internal structures
  \Parameters:
      \- void :
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	int i; /* Loop variable */

	/* Mark conflict info entries as free */
	for (i = 0; i < RCM_MAX_CREATE_PARAMS; ++i)
	{
		InitJobParamasInfoEntry(&(JobParamsArr[i]));
	}

	NumResolvers = 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void InitJobParamasInfoEntry(JOB_PARAMS_ENTRY *p_job_params_entry)
/*!<
  \Description: Initialization of a jbo params entry
  \Parameters:
      \- p_job_params_entry : Entry to initialize
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	p_job_params_entry->is_free = XTRUE;
	/* Setting the post request priority is not mandataory, it is being et to
		E_JOB_PRIORITY_INVALID */
	p_job_params_entry->job_params.post_request_priority =
		E_JOB_PRIORITY_INVALID;
    p_job_params_entry->job_params.prog_id = XPROGRAM_ID_ILLEGAL;

	p_job_params_entry->job_params.host_id = RCM_HOST_ID_ILLEGAL;
	p_job_params_entry->job_params.specific_tuner_physical_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	p_job_params_entry->job_params.live_job_subtype = E_RCM_LIVEJOB_TYPE_UNDEF;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsValidJobParamsParamBagIndex(int array_index)
/*!<
  \Description: Checks the validity of the given param_bag. A param_bag is considered valid
				if it in use. If array_index is out of range it is also considered invalid.
				If bag is valid returns X_OK, otherwise returns XRCM_ERR_INVALID_HANDLE
  \Parameters:
      \- param_bag : bag to check
  \Returns: See description
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsValidJobParamsParamBagIndex)

	XSTATUS stat = X_OK;

	/* If we are in clone context dont pring error */
	if (array_index == RCM_JOB_PARAMS_CLONE_INDEX)
	{
		/* Return error and not using XERR_RAISE to avoid XERR printing
		in the log. Since this is a leggal call in clone context */
		return XRCM_ERR_INVALID_HANDLE;
	}

	/* Verify handle validity */
	if ( (array_index < 0) || (array_index >= RCM_MAX_CREATE_PARAMS) )
	{
		XERR_RAISE(stat, XRCM_ERR_INVALID_HANDLE);
	}

	/* Check if handle is of a valid entry */
	if (XTRUE == JobParamsArr[array_index].is_free)
	{
		/* Raise an error instead of setting new value to stat so it will jump up in log files */
		XERR_RAISE (stat, XRCM_ERR_INVALID_HANDLE);
	}

	XDEBUG_EXIT_POINT;
	DEBUG_ERR_STAT(stat);
	return stat;
}

#ifdef USE_OSAL_INTERFACE_API

/*---------------------------------------------------------------------------*/
PRVFUNC void RCM_InitMutex(void)
/*!<
  \Description: Creates the ccordinator mutex
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RCM_InitMutex)

	int stat = X_ERROR;

    if (OSAL_CreateMutex(&rcm_live_mode_access_mutex,NULL) == OSAL_STATUS_OK )
    {
	    XDEBUG_HIGH_REPORT_1(0u, "RCM_InitMutex succeeded. Created Mutex 0x%x", rcm_live_mode_access_mutex);
        stat = X_OK;
    }
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	DEBUG_ERR_STAT(stat);
	return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_LockMutex(void)
/*!<
  \Description: Lock the coordinator mutex
  \Parameters:
      \- void :
  \Returns: X_OK    - if mutex was successfully locked
  X_ERROR           - if mutex was not locked for any reason.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RCM_LockMutex)

	int stat = X_ERROR;

	if (UseCatSem)
	{
	    stat = XCATALOG_Lock (0);
		if (stat != X_OK) { /* assume PSC fatal error and use our own mutex */
			XDEBUG_LOW_REPORT_0(0u, "assume we are running with no disk");
			UseCatSem = XFALSE;
		}
	}

	/* NOTE: do not replace with else, because we might have changed the
	UseCatSem in the previous 'if' clause */
	if (UseCatSem == XFALSE)
	{
        if ( OSAL_LOCK_MUTEX(rcm_live_mode_access_mutex) == OSAL_STATUS_OK )
        {
            stat = X_OK;
        }
        XERR_AB(stat == X_OK);
	}
    ++RcmSessionId;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_UnlockMutex(void)
/*!<
  \Description: Unlock the coordinator mutex
  \Parameters:
      \- void :
  \Returns: X_OK    - if mutex was successfully unlocked
  X_ERROR           - if mutex was not unlocked for any reason.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RCM_UnlockMutex)

	XSTATUS stat = X_ERROR;

	if (UseCatSem)
	{
		stat = XCATALOG_Unlock (0);
		XERR_OK_AB(stat);
	}
	else
	{
        if ( OSAL_UNLOCK_MUTEX(rcm_live_mode_access_mutex) == OSAL_STATUS_OK )
        {
            stat = X_OK;
        }

		if (ReplaceToCatSem) {
			UseCatSem = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

#else

/*---------------------------------------------------------------------------*/
PRVFUNC void RCM_InitSemaphore(void)
/*!<
  \Description: Creates the ccordinator semaphore
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(RCM_InitSemaphore)

	int stat = X_OK;

	SyncData.sem_handle = XNULL;
	SyncData.allow_task_reentrance = XFALSE;
	SyncData.current_task_id = 0xFFFF;
	SyncData.num_entrees = 0;

	/*
	Create a Semaphore. The '1' means that the semaphore is created as free,
	and admits a single process to enter critical sections */
#ifndef SEM_DEBUG
	stat = X_NDS_OS_CreateSemaphore (&SyncData.sem_handle, 1);
	XERR_AB(stat == X_NDS_OS_STATUS_OK);
#else
	stat = X_NDS_OS_CreateSemaphore (&SyncData.sem_handle, 1, "RCM::digimode_sem");
	XERR_AB(stat == X_NDS_OS_STATUS_OK);
#endif
	XDEBUG_HIGH_REPORT_1(0u, "RCM_InitSemaphore succeeded. Created sempahorte 0x%x", SyncData.sem_handle);

	XDEBUG_EXIT_POINT;
	DEBUG_ERR_STAT(stat);
	return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_AcquireSemaphore(void)
/*!<
  \Description: Acquires the coordinator semaphore
  \Parameters:
      \- void :
  \Returns: X_NDS_OS_STATUS_OK    - if semaphore was successfully created
  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RCM_AcquireSemaphore)

	int stat = X_NDS_OS_STATUS_OK;

	if (UseCatSem)
	{
	    stat = XCATALOG_Lock (0);
		if (stat != X_OK) { /* assume PSC fatal error and use our own semaphore*/
			XDEBUG_LOW_REPORT_0(0u, "assume we are running with no disk");
			RCM_InitSemaphore();
			UseCatSem = XFALSE;
			RCM_AllowTaskReentrance();
		}
	}

	/* NOTE: do not replace with else, because we might have changed the
	UseCatSem in the previous 'if' clause */
	if (!UseCatSem)
	{
		if (SyncData.current_task_id == X_NDS_OS_Get_Task_Handle())
		{
			XDEBUG_ASSERT(SyncData.allow_task_reentrance);
			XDEBUG_ASSERT(SyncData.num_entrees > 0);
		}
		else
		{
			stat = X_NDS_OS_RequestSemaphore(SyncData.sem_handle);
			XERR_AB(stat == X_NDS_OS_STATUS_OK);

			SyncData.current_task_id = X_NDS_OS_Get_Task_Handle();
		}
	}

	if(!SyncData.num_entrees)
	{
		++RcmSessionId;
	}

	SyncData.num_entrees++;

	XDEBUG_EXIT_POINT;
	return ((stat == X_NDS_OS_STATUS_OK) ? X_OK : X_ERROR);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_ReleaseSemaphore(void)
/*!<
  \Description: Releases the coordinator semaphore
  \Parameters:
      \- void :
  \Returns: X_NDS_OS_STATUS_OK    - if semaphore was successfully created
  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RCM_ReleaseSemaphore)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(SyncData.num_entrees >0);

	SyncData.num_entrees--;

	if (UseCatSem)
	{
		stat = XCATALOG_Unlock (0);
		XERR_OK_AB(stat);
	}
	else
	{
		if(SyncData.num_entrees == 0)
		{
			/* that is currently the definition of illegal task in xporting.h */
			SyncData.current_task_id = 0;

			stat = X_NDS_OS_ReleaseSemaphore(SyncData.sem_handle);
			XERR_AB(stat == X_NDS_OS_STATUS_OK);

			if (ReplaceToCatSem) {
				UseCatSem = XTRUE;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	return ((stat == X_NDS_OS_STATUS_OK) ? X_OK : X_ERROR);
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FindJobs(
                    _in_    JOB_SEARCH_DATA        *p_search_data,
                    _out_   XRCM_JOB_SET                *p_job_set)
/*!<
  \Description: Find jobs by prog id (Uses deprecated structures internally
				to support new API in 037.
  \Parameters:
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(FindJobs)

    XSTATUS  stat = X_OK;

    XDEBUG_HIGH_REPORT_1(0u, "query type %d \n", p_search_data->type );

	stat = RCM_PROJ_FindJobs(p_search_data, p_job_set);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	DEBUG_ERR_STAT(stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XULONG IndexToPbagHandle(int array_index)
/*!<
  \Description: Translate array_index to a conflict pBag handle.
  \Parameters:
      \- array_index : array_index for translation
  \Returns: conflict pBag handle
\*---------------------------------------------------------------------------*/
{
	return (XULONG)(array_index)+1; /* Casting is safe because it is into a larger quantitiy */
}

/*---------------------------------------------------------------------------*/
PRVFUNC int PbagHandleIndex(XULONG bag_handle)
/*!<
  \Description: Translate a pBag handle to a index.
  \Parameters:
      \- bag_handle : index for translation
  \Returns: index to conflict params pBag array
\*---------------------------------------------------------------------------*/
{
	return (int)(bag_handle-1); /* Casting is safe because bag_handle is less
	than XRCM_MAX_CONFLICT_PARAMS or RCM_MAX_CREATE_PARAMS (10) */
}

/*---------------------------------------------------------------------------*/
PRVFUNC RCM_JOB_TYPE GetJobTypeFromParamBag(_in_ int array_index)
/*!<
  \Description: Returns the job type in the param bag which related to teh
  given array_index. The assumption is that the array_index is valid
  IsValidJobParamsParamBagIndex was called before calling to this function.
  \Parameters:
      \- array_index : array_index for translation
  \Returns: The job type in the given paramter bag.
\*---------------------------------------------------------------------------*/
{
	return JobParamsArr[array_index].job_params.type;
}


/*===========================================================================*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	PRVFUNC void RCM_JOB_INFO_Print(_in_ RCM_JOB_INFO	*p_info)
	{
 		XDEBUG_DEFINE_FUNC(RCM_JOB_INFO_Print)

		XUCHAR event_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

 		/* ensuring null values */
 		XDEBUG_ASSERT(p_info);

 		RESOURCES_SET_Print(&(p_info->assignment));

 		switch (p_info->job_type)
 		{
  			case E_RCM_JOB_TYPE_RECORDING:
 				XDEBUG_LOW_REPORT_1(0u, "Job type: RECORDING %lu",p_info->specific_info.recording_info.prog_id);
 				break;

  			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
 				XDEBUG_LOW_REPORT_1(0u, "Job type: REVIEW BUFFER %lu",p_info->specific_info.rb_info.rb);
 				break;

  			case E_RCM_JOB_TYPE_LIVE:
				TYPE2STR_XlocatorEvent(&p_info->specific_info.live_info.event, event_str);
 				XDEBUG_LOW_REPORT_1(0u, "Job type: LIVE \n %s", event_str);

 				break;

  			case E_RCM_JOB_TYPE_CDL:
 				XDEBUG_LOW_REPORT_2(0u, "Job type: CDL prog handle: 0x%x prog id: 0x%x",
 										p_info->specific_info.cdl_info.prog_handle,
 										p_info->specific_info.cdl_info.prog_id);
  				break;

  			default:
 				XDEBUG_LOW_REPORT_1(0u, "INVALID JOB TYPE %d", p_info->job_type);
 				break;
 		}
	}

#endif

/*===========================================================================*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	PRVFUNC void RCM_JOB_FAIL_REASON_INFO_Print(_in_ RCM_JOB_FAIL_REASON_INFO	*p_info)
	{
 		int		use_idx = 0;
 		XCHAR JobFailReasonStr[MAX_XDEBUG_TRACE_MSGSIZE];
 		XCHAR JobFailHandleStr[HANDLE_STRLENGTH];

 		XDEBUG_DEFINE_FUNC(RCM_JOB_FAIL_REASON_INFO_Print)

 		/* ensuring null values */
 		XDEBUG_ASSERT(p_info);

		/* ensuring that reason is in valid range */
		if((p_info->reason < E_RCM_JOB_FAIL_REASON_LAST) && (p_info->reason  > E_RCM_JOB_FAIL_REASON_UNDEF) )
		{

 			/* ensuring num of jobs in range */
 			XDEBUG_ASSERT(p_info->num_jobs <= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS);

 			sprintf((char*)JobFailReasonStr,"Job Fail Reason: %d job handles[",p_info->reason);

 			for(use_idx = 0; use_idx < p_info->num_jobs; use_idx++)
 			{
 				sprintf((char*)JobFailHandleStr," 0x%lx", (p_info->job[use_idx]));

 				if(use_idx + 1 == p_info->num_jobs)
 					strcat((char*)JobFailHandleStr, "]");

 				/* ensuring JobFailReasonStr can contain the concatenated string */
 				XDEBUG_ASSERT(strlen((char*)JobFailReasonStr) + strlen((char*)JobFailHandleStr) < MAX_XDEBUG_TRACE_MSGSIZE );
 				strcat((char*)JobFailReasonStr, (char*)JobFailHandleStr);
 			}

 			XDEBUG_LOW_REPORT_1(0u, "%s", JobFailReasonStr);
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "Reason == %d", p_info->reason);
		}

	}

#endif

/*===========================================================================*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	PRVFUNC void RCM_RESOURCE_UPDATE_INFO_Print(_in_ RCM_RESOURCE_UPDATE_INFO	*p_info)
	{
 		XDEBUG_DEFINE_FUNC(RCM_RESOURCE_UPDATE_INFO_Print)

 		/* ensuring null values */
 		XDEBUG_ASSERT(p_info);

 		XDEBUG_LOW_REPORT_3(0u, "Resource Type (bitmask): 0x%x host id 0x%x instance id: 0x%x",
 							p_info->resource_identifier.resource_type,
 							p_info->resource_identifier.host_id,
 							p_info->resource_identifier.instance_id);

 		if(p_info->event == E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD)
 		{
 			XDEBUG_LOW_REPORT_2(0u, "Event: PASSED THRESHOLD Total Kb left: %d Quota part: 0x%x",
 								p_info->specific_info.disk_info.event_info.total_kb_left,
 								p_info->specific_info.disk_info.quota_part_handle);
 		}
 		else
 			XDEBUG_LOW_REPORT_1(0u, "Update Event: %d", p_info->event);

	}

#endif

/*===========================================================================*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	PRVFUNC void RCM_JOB_UPDATE_INFO_Print(_in_ RCM_JOB_UPDATE_INFO	*p_info)
	{
 		int		use_idx = 0;
 		XCHAR JobUpdateTypeStr[MAX_XDEBUG_TRACE_MSGSIZE];
 		XCHAR JobUpdateTypeBufStr[MAX_XDEBUG_TRACE_MSGSIZE];
 		XCHAR JobUpdateTypeValStr[MAX_XDEBUG_TRACE_MSGSIZE];

 		XDEBUG_DEFINE_FUNC(RCM_JOB_UPDATE_INFO_Print)

 		/* ensuring null values */
 		XDEBUG_ASSERT(p_info);

 		/* Tracing input parameters, large block required for handling unions parsing */
 		switch(p_info->type)
 		{
 			case E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED:
/* 				XDEBUG_LOW_REPORT_1(0u, "TYPE_CATALOG_PROPERTY_CHANGED catalog property: %s", TYPE2STR_Xprop(p_info->specific_info.xcatalog_prop)); */
 				XDEBUG_LOW_REPORT_1(0u, "TYPE_CATALOG_PROPERTY_CHANGED catalog property: %d", p_info->specific_info.xcatalog_prop);
 				break;

 			case E_RCM_JOB_UPDATE_TYPE_INTERNAL:
 				sprintf((char*)JobUpdateTypeStr,"TYPE_INTERNAL internal property: %d internal update type: %d internal update value: ",
 									p_info->specific_info.internal_update.internal_prop,
 									p_info->specific_info.internal_update.value.dataType);

 				switch(p_info->specific_info.internal_update.value.dataType)
 				{
 					case E_PROP_DATA_TYPE_ULONG:
 						sprintf((char*)JobUpdateTypeBufStr,"%lu",p_info->specific_info.internal_update.value.value.ulongVal);
 						break;

 					case E_PROP_DATA_TYPE_LONG:
 						sprintf((char*)JobUpdateTypeBufStr,"%ld",p_info->specific_info.internal_update.value.value.longVal);
 						break;

 					case E_PROP_DATA_TYPE_USHORT:
 						sprintf((char*)JobUpdateTypeBufStr,"%u",p_info->specific_info.internal_update.value.value.ushortVal);
 						break;

 					case E_PROP_DATA_TYPE_SHORT:
						sprintf((char*)JobUpdateTypeBufStr,"%d",p_info->specific_info.internal_update.value.value.shortVal);
						break;

 					case E_PROP_DATA_TYPE_CHAR:
						sprintf((char*)JobUpdateTypeBufStr,"%d",p_info->specific_info.internal_update.value.value.charVal);
						break;
 					
					case E_PROP_DATA_TYPE_BOOL:
 						sprintf((char*)JobUpdateTypeBufStr,"%d",p_info->specific_info.internal_update.value.value.boolVal);
 						break;

 					case E_PROP_DATA_TYPE_XDATA: /* expected size of buffer ??!! */
 						sprintf((char*)JobUpdateTypeBufStr,"buffer size %d [", p_info->specific_info.internal_update.value.value.dataVal.length);
 						for(use_idx = 0 ; use_idx < p_info->specific_info.internal_update.value.value.dataVal.length ; use_idx++)
 						{
 							sprintf((char*)JobUpdateTypeValStr," %d",p_info->specific_info.internal_update.value.value.dataVal.data[use_idx]);

 							if(strlen((char*)JobUpdateTypeBufStr) + strlen((char*)JobUpdateTypeValStr) < MAX_XDEBUG_TRACE_MSGSIZE - 3)
 								strcat((char*)JobUpdateTypeBufStr,(char*)JobUpdateTypeValStr);
 							else
 								break;
 						}
 						if(use_idx == p_info->specific_info.internal_update.value.value.dataVal.length)
 							strcat((char*)JobUpdateTypeBufStr,"]");
 						else
 							strcat((char*)JobUpdateTypeBufStr,"...");
  						break;

  					default:
 						break;
 				}

 				if(strlen((char*)JobUpdateTypeStr) + strlen((char*)JobUpdateTypeBufStr) < MAX_XDEBUG_TRACE_MSGSIZE)
 					strcat((char*)JobUpdateTypeStr, (char*)JobUpdateTypeBufStr);
 				else
 					strncat((char*)JobUpdateTypeStr, (char*)JobUpdateTypeBufStr, MAX_XDEBUG_TRACE_MSGSIZE - strlen((char*)JobUpdateTypeStr) - 1);

 				XDEBUG_LOW_REPORT_1(0u, "%s", JobUpdateTypeStr);

 				break;	/* case E_RCM_JOB_UPDATE_TYPE_INTERNAL */

 			case E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE:
 				XDEBUG_LOW_REPORT_2(0u, "job type: %d assign purpose: %lu",(XULONG)p_info->type,p_info->specific_info.assign_purpose);
  				break;

  			default:
 				XDEBUG_LOW_REPORT_1(0u, "INVALID JOB TYPE: %d",p_info->type);
 				break;
 		}

	}

#endif

/*===========================================================================*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	PRVFUNC void XRCM_JOB_SET_Print(_in_ XRCM_JOB_SET *p_jobSet, _in_ IN_OUT_PRINT e_in_out)
	{
 		int	use_idx = 0;
 		XCHAR JobsSetStr[MAX_XDEBUG_TRACE_MSGSIZE];
 		XCHAR JobHandleStr[HANDLE_STRLENGTH];

 		XDEBUG_DEFINE_FUNC(XRCM_JOB_SET_Print)

 		/* ensuring null values */
 		XDEBUG_ASSERT(p_jobSet);

 		/* ensuring num of jobs in range */
 		XDEBUG_ASSERT(p_jobSet->actual_num_jobs <= p_jobSet->max_jobs);

 		if(e_in_out == IN_PRINT)
 			sprintf((char*)JobsSetStr,"[IN] Jobs in set: %d All Job: %d job handles[",p_jobSet->actual_num_jobs, p_jobSet->is_all);
 		else
 			sprintf((char*)JobsSetStr,"[OUT] Jobs in set: %d All Job: %d job handles[",p_jobSet->actual_num_jobs, p_jobSet->is_all);

 		for(use_idx = 0; use_idx < p_jobSet->actual_num_jobs; use_idx++)
 		{
 			sprintf((char*)JobHandleStr," 0x%lx", p_jobSet->p_jobs[use_idx]);

 			if(use_idx + 1 == p_jobSet->actual_num_jobs)
 			{
				if(strlen((char*)JobsSetStr) + strlen((char*)JobHandleStr) + 1 >= MAX_XDEBUG_TRACE_MSGSIZE )
					{
						XDEBUG_LOW_REPORT_1(0u, "%s", JobsSetStr);
						JobsSetStr[0]='\0';
					}
 				strcat((char*)JobHandleStr, "]");
 			}

 			/* ensuring JobsSetStr can contain the concatenated string */
			if(strlen((char*)JobsSetStr) + strlen((char*)JobHandleStr) >= MAX_XDEBUG_TRACE_MSGSIZE )
				{
						XDEBUG_LOW_REPORT_1(0u, "%s", JobsSetStr);
						JobsSetStr[0]='\0';
				}
 			strcat((char*)JobsSetStr, (char*)JobHandleStr);
 		}

 		XDEBUG_LOW_REPORT_1(0u, "%s", JobsSetStr);

	}

#endif

/*===========================================================================*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	PRVFUNC void XRCM_TUNE_OPTIONS_Print(_in_ XRCM_TUNE_OPTIONS *p_tuneOption)
	{
 		int		use_idx = 0;
 		int		result	= 0;
 		XUCHAR TuneOptionsStr[MAX_XDEBUG_TRACE_MSGSIZE];
 		XUCHAR TuneOptionElementStr[MAX_XDEBUG_TRACE_MSGSIZE];

 		XDEBUG_DEFINE_FUNC(XRCM_TUNE_OPTIONS_Print)

 		/* ensuring null values */
 		XDEBUG_ASSERT(p_tuneOption);

 		/* ensuring num of tune option in range */
 		XDEBUG_ASSERT(p_tuneOption->tune_options_num <= XRCM_MAX_TUNE_OPTIONS);

 		sprintf((char*)TuneOptionsStr,"Options in set: %d Tune option state: %d Tune options: ",
 						p_tuneOption->tune_options_num, p_tuneOption->state);

 		for(use_idx = 0; use_idx < p_tuneOption->tune_options_num ; use_idx++)
 		{
 			TuneOptionElementStr[0] = '[';
 			result = TYPE2STR_Xlocator(&(p_tuneOption->tune_options_list[use_idx]), TuneOptionElementStr);
 			if (result == X_OK)
 			{
 				XDEBUG_ASSERT(strlen((char*)TuneOptionElementStr) + 1 < MAX_XDEBUG_TRACE_MSGSIZE );
 				strcat((char*)TuneOptionElementStr,"]");
 			}
 			else
 				sprintf((char*)TuneOptionElementStr, "[Convert ERROR Element %d]",use_idx);

 			/* ensuring TuneOptionsStr can contain the concatenated string */
 			XDEBUG_ASSERT(strlen((char*)TuneOptionsStr) + strlen((char*)TuneOptionElementStr) < MAX_XDEBUG_TRACE_MSGSIZE );
 			strcat((char*)TuneOptionsStr, (char*)TuneOptionElementStr);
 		}

 		XDEBUG_LOW_REPORT_1(0u, "%s", TuneOptionsStr);

	}

#endif
