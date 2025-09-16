/*****************************************************************************\
   Copyright (C) 2004  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.

   ===========================================================================
   \Implementation details: Booking conflict algorithim

   For an explanation of the conflict algorithim see the following example:

\*****************************************************************************/

/*****************************************************************************\
   \Include files
\*****************************************************************************/
/* system include files */
#include <math.h>
#include <string.h> /* for memcpy */
#include <stdlib.h> /* for qsort */
#include <limits.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rcm_proj_funcs.h"
#include "rcm_proj_defs.h"
#include "conflict.h"
#include "conflict_session.h"
#include "conflict_query.h"
#include "conflict_policy.h"
#include "resolve_instructions.h"
#include "tuner_book_conf.h"
#include "rm_api.h"
#include "views_manager.h"
#include "job.h"
#include "recording_job.h"
#include "observed_container.h"
#include "array_list.h"  /* for AL_ILLEGAL_HANDLE */
#include "conflict_private.h"
#include "contexts_manager.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "xinfo.h"
#include "ctlg.h" /* Familiarizing TBC with interesting properties */
#include "rcm_mem_allocator.h"


/*****************************************************************************\
   \Constants
\*****************************************************************************/
#define ILLEGAL_TIME				(0xFFFFFFFF)
#define ILLEGAL_TIME_SECTION		(USHRT_MAX)
#define ILLEGAL_JOB_INDEX			(-1)
#define ILLEGAL_BOOKCONF_LEVEL		(0xF)
#define INIT_BOOKCONF_DATA			(0xF0F)
#define MAXJOBHANDLES				(MAX_JOBS_IN_BOOK_CONFLICT + 1)


/* Usage of a byte in E_REC_PROP_BOOKCONF_DATA job property:
 * 4 lsb are for the level and the rest for flags */
#define LEVEL_SECTION_MASK						(0x0F)
#define LEVEL_INIT_MASK							(0xFF0)
#define FE_LEVEL_INIT_MASK						(0xFF)

#define FRONT_END_TYPE_LEVEL_SECTION_MASK		(0x0F00)
#define FE_LEVEL_SHIFT_BITS						(8U)



/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("tuner_book_conf.c", RCM)
#define _FILE_NAME_    "tuner_book_conf"

#define TBC_DOWNCAST(p_conf)    ((TUNER_BOOK_CONFLICT *) p_conf)

/* booking conflict job data flags */
typedef enum _F_CONF_DATA_FLAGS
{
	F_ADVANCED_NO_CLASH = 0x10,         /* event will be removed from advanced display */
	F_IS_CANCELLED		= 0x20,         /* event selected for cancellation */
	F_IS_WHITELISTED	= 0x40          /* event is allowed for display after commit */
} F_CONF_DATA_FLAGS;


/*** time edge of event (either start or end time) ***/
typedef struct _JOB_TIME_EDGE
{
	XRCM_JOB_HANDLE job;
	XULONG			time;
} JOB_TIME_EDGE;


/*** list of all the events time edges, to be sorted by time ***/
typedef struct _TIME_EDGE_SLOTS
{
	JOB_TIME_EDGE	timeEdges[MAX_JOBS_IN_BOOK_CONFLICT * 2];
	int				timeEdgeNum;
} TIME_EDGE_SLOTS;


/*** filter function data ***/
typedef struct _BOOK_QUERY_FILTER_DATA
{
	PROP_USE_HANDLE data_handle;
	XRCM_QUERY_TYPE filter_type;
	XFRONTEND_TYPE	initiatingjob_frontendtype;
} BOOK_QUERY_FILTER_DATA;


/* blacklist of levels which are already accupied in the relevant time sections */
typedef struct _LEVELS_BLACKLIST
{
	XULONG	tempBitmask;        /* bitmask of all blacklisted levels in the current section,
	                               will be added to main blacklist only if the section is relevant */
	XULONG	mainBitmask;        /* bitmask of levels which are already accupied in all the sections
	                               relevant for a specific job */
}LEVELS_BLACKLIST;

/* single entry in TST pool */
typedef struct _TST_POOL_ENTRY
{
	/* indicator whether entry is used */
	XBOOL				is_used;
	TIME_SECTION_TABLE	table;
} TST_POOL_ENTRY;

/*****************************************************************************\
   \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* sorted array of start and end times of all the conflict overlap jobs */
static TIME_EDGE_SLOTS clashTimes;

/* list of already occupied levels, created when calculating each job level */
static LEVELS_BLACKLIST Levels_Blacklist;

static PROP_USE_HANDLE	currentLevelHandle;         /* temp until design of multiple levels */

/* RCM XCLIENT id */
extern XCLIENT_ID rcm_xclient_id;

/* Indicates the current system mode.
   The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK rcm_current_mode;

static TST_POOL_ENTRY		*tst_pool		= XNULL;
static int					tst_pool_size	= 0;

OBC_OBJECT_HANDLE			jobHandleArr[MAXJOBHANDLES];

/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/

/* Conflict interface virtual functions */

/*===========================================================================*/
PRVFUNC XSTATUS TBC_CONSTRUCT(
	_in_out_ CONFLICT                                        *p_conflict,
	_in_ CONFLICT_CONSTRUCTION_INFO      *p_info);
/*===========================================================================*/
PRVFUNC XSTATUS TBC_IsConflictInfoRelevant(
                            _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
                            _out_   XBOOL                       *p_is_relevant);

/*===========================================================================*/
PRVFUNC XSTATUS TBC_IsRelevant(
	_in_ CONFLICT_CONSTRUCTION_INFO  *p_info,
	_out_ XRCM_JOB_HANDLE            *p_job_handle,
	_out_ XBOOL                       *p_is_relevant);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS TBC_DESTRUCT(_in_out_ CONFLICT *p_conflict);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TBC_UPDATE(
	_in_ CONFLICT                                *p_conflict,
	_in_out_ EXTENDED_CONFLICT_INFO  *p_info);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TBC_IS_OPEN(
	_in_ CONFLICT        *p_conflict,
	_out_ XBOOL           *p_is_open);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TBC_GET_INFO(
	_in_ CONFLICT                        *p_conflict,
	_out_ CONFLICT_INFO   *p_info);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TBC_GET_STRING_INFO(
	_in_ CONFLICT                        *p_conflict,
	_out_ char                            *p_string_info);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TBC_IS_RESOLVED(
	_in_ CONFLICT                                *p_conflict,
	_out_ XBOOL                                   *p_is_resolved);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TBC_RELEASE_HANDLE(
	_in_ CONFLICT        *p_conflict,
	_in_ XCLIENT_ID client,
	_out_ XBOOL           *p_unregister);
/*===========================================================================*/


PRVFUNC XSTATUS TunerBook_InitQuery(
	_in_ CONFLICT             *p_conflict,
	_in_ XRCM_QUERY_TYPE queryType,
	_in_ XRCM_QUERY_PARAMETERS*          query_parameters,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_in_ XRCM_QUERY_HANDLE queryHandle);

PRVFUNC XSTATUS TunerBook_TermQuery(_in_ CONFLICT            *p_conflict,
									_in_ XRCM_QUERY_HANDLE queryHandle);

PRVFUNC XSTATUS TunerBook_CommitResolution(
	_in_ CONFLICT                *p_conflict,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_in_ XBOOL only_if_resolved,
	_out_ XBOOL                   *p_is_resolved);

PRVFUNC XSTATUS TunerBook_TestResolution(
	_in_ CONFLICT                *p_conflict,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_out_ XBOOL                   *p_is_resolved);

PRVFUNC XSTATUS TunerBook_GetResolutionBuffer(
	_in_ CONFLICT           *p_conflict,
	_out_ RESOLUTION         *p_resolution);

PRVFUNC XSTATUS TunerBook_ReleaseResolutionBuffer(
	_in_ CONFLICT       *p_conflict,
	_out_ RESOLUTION     *p_resolution);

PRVFUNC XSTATUS TunerBook_QueryGetNextJobs(
	_in_ CONFLICT              *p_conflict,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_in_ XRCM_QUERY_HANDLE query_handle,
	_in_out_ XRCM_JOB_SET                    *p_jobs);


/*****************************************************************************/
/* Tuner booking algorithim functions */

PRVFUNC XSTATUS InitConflictInfo(_in_ TUNER_BOOK_CONFLICT    *this,
								 _in_ XRCM_JOB_HANDLE jobHandle,
								 _in_ CONFLICT_CONSTRUCTION_INFO  *p_info);

PRVFUNC XSTATUS CleanOpenViews(_in_ TUNER_BOOK_CONFLICT  *this);

PRVFUNC XSTATUS CleanJobPropData(_in_ TUNER_BOOK_CONFLICT  *this,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _in_ XBOOL clean_all_data,
								 _in_ XBOOL base_view_only);

PRVFUNC XSTATUS RebuildConflict(_in_ TUNER_BOOK_CONFLICT  *this);

PRVFUNC XSTATUS GetConflictTimeEdges(_in_ TUNER_BOOK_CONFLICT  *this,
									 _out_ TIME_EDGE_SLOTS    *p_clashTimesArr);

PRVFUNC XSTATUS GetConflictOverlapSections(_in_ TIME_EDGE_SLOTS       *p_clashTimesArr,
										   _out_ TIME_SECTION_TABLE    *p_timeSecTable);

PRVFUNC XSTATUS SetEventsClashLevel(_in_ TUNER_BOOK_CONFLICT   *this,
									_in_ PROP_USE_HANDLE dataHandle,
									_out_ XBOOL                 *p_isConflicted);

PRVFUNC XSTATUS FESetEventsClashLevel(_in_ TUNER_BOOK_CONFLICT   *this,
									  _in_ PROP_USE_HANDLE dataHandle,
									  _in_ XFRONTEND_TYPE frontEndType,
									  _out_ XBOOL                 *p_isConflicted);


PRVFUNC XSTATUS CalculateJobLevel(_in_ TIME_SECTION_TABLE    *p_timeSecTable,
								  _in_ OBC_OBJECT_HANDLE job,
								  _in_ int firstSection,
								  _in_ PROP_USE_HANDLE dataHandle,
								  _out_ XUSHORT               *p_jobLevel,
								  _out_ int                   *p_lastSection);

PRVFUNC XSTATUS FECalculateJobLevel(_in_ TIME_SECTION_TABLE    *p_timeSecTable,
									_in_ OBC_OBJECT_HANDLE job,
									_in_ int firstSection,
									_in_ PROP_USE_HANDLE dataHandle,
									_in_ XFRONTEND_TYPE frontEndType,
									_out_ XUSHORT               *p_jobLevel,
									_out_ int                   *p_lastSection);


PRVFUNC XSTATUS FreezeCurrentDisplay(_in_ TUNER_BOOK_CONFLICT  *this);

PRVFUNC XSTATUS PrepareAdvancedDisplay(_in_ TUNER_BOOK_CONFLICT *this);

PRVFUNC XSTATUS MarkJobDisplayClash(_in_ XRCM_JOB_HANDLE jobHandle,
									_in_ PROP_USE_HANDLE dataHandle,
									_in_ TUNER_BOOK_CONFLICT    *this);
PRVFUNC XSTATUS CheckJobForFeLevelClash(_in_ XRCM_JOB_HANDLE jobHandle,
										_in_ PROP_USE_HANDLE dataHandle,
										_in_ TUNER_BOOK_CONFLICT    *this,
										_out_ XBOOL                *mark_job_for_no_clash,
										_in_ XFRONTEND_TYPE jobFETypeToCheck);

PRVFUNC XSTATUS CheckJobForMaxSrLevelClash(_in_ XRCM_JOB_HANDLE thisJobHandle,
										   _in_ PROP_USE_HANDLE dataHandle,
										   _in_ TUNER_BOOK_CONFLICT    *this,
										   XBOOL                *mark_job_for_no_clash);



#if 0
PRVFUNC XSTATUS MarkJobNotInClash(_in_ XRCM_JOB_HANDLE jobHandle,
								  _in_ PROP_USE_HANDLE dataHandle,
								  _in_ TUNER_BOOK_CONFLICT    *this);
#endif

PRVFUNC XSTATUS TestResolution(
	_in_ TUNER_BOOK_CONFLICT    *this,
	_in_ RESOLUTION             *p_resolution,
	_in_ PROP_USE_HANDLE dataHandle,
	_out_ XBOOL                  *p_is_resolved);


PRVFUNC XSTATUS TryCancelJob(
	_in_ TUNER_BOOK_CONFLICT             *this,
	_in_ PROP_USE_HANDLE dataHandle,
	_in_ SESSION_RESOLUTION_INSTRUCTION  *p_instruction,
	_in_ XBOOL conflictResolved);

PRVFUNC XSTATUS CommitCancelJob(
	_in_ TUNER_BOOK_CONFLICT         *this,
	_in_ RCM_JOB                     *p_job,
	_in_ XRCM_JOB_HANDLE job_handle);


PRVFUNC void JobsObcListener(
	_in_ OBC_LISTENER_MESSAGE   *p_message,
	_in_ void                   *p_data);

PRVFUNC XSTATUS IsBookingClientEPG(_in_ RCM_JOB         *p_job,
								   _out_ XBOOL           *p_is_valid);

PRVFUNC XBOOL IsInitiatingJobRelevant(_in_ XRCM_JOB_HANDLE jobHandle);

PRVFUNC XSTATUS IsUpdateRelevant(
	_in_ TUNER_BOOK_CONFLICT                 *p_conf,
	_in_ EXTENDED_CONFLICT_INFO              *p_info,
	_out_ XBOOL                       *p_is_relevant);

PRVFUNC XSTATUS CheckConflictResolved(
	_in_ TUNER_BOOK_CONFLICT                 *p_tbc);

PRVFUNC XSTATUS NotifyEPG(
	_in_ TUNER_BOOK_CONFLICT             *p_tbc,
	_in_ XCLIENT_ID epg_client_id,
	_in_ XLOCATOR                                *p_client_locator,
	_in_ XNOTIFY_TYPE notification_type);

/* compare and filter functions */
PRVFUNC int CompareTimeFunc(_in_ const void *element1,
							_in_ const void *element2);

PRVFUNC int CompareResolutionPriorityFunc(_in_ const void *element1,
										  _in_ const void *element2);

PRVFUNC XBOOL FilterResolveFunc(_in_ XRCM_JOB_HANDLE jobHandle,
								_in_ void               *p_data);


PRVFUNC XSTATUS RemoveDestroyedJobsFromResolution(_in_out_ RESOLUTION *p_resolution);

/*============================================================================*\
   Booking Conflict Utilities:
   - Time Section Table functions ( TST_X )
   - Job Property data functions  ( JobData_X )
   - Level blacklist functions    ( Blacklist_X )
\*============================================================================*/

/*****************************************************************************/
/* Time Section Table functions */

PRVFUNC XSTATUS TST_sortSectionByLevel(_in_ TIME_SECTION_TABLE *p_timeSecTable,
									   _in_ int section,
									   _in_ PROP_USE_HANDLE dataHandle);

PRVFUNC XSTATUS TST_copySection(_in_ TIME_SECTION_TABLE *p_timeSecTable,
								_in_ int fromSection,
								_in_ int toSection);

PRVFUNC XSTATUS TST_searchInSection(_in_ TIME_SECTION_TABLE *p_timeSecTable,
									_in_ int section,
									_in_ XRCM_JOB_HANDLE searchJob,
									_out_ XSHORT              *p_jobIndex);

PRVFUNC XSTATUS TST_addToSection(_in_ TIME_SECTION_TABLE   *p_timeSecTable,
								 _in_ int section,
								 _in_ XRCM_JOB_HANDLE newJob);

PRVFUNC XSTATUS TST_removeFromSection(_in_ TIME_SECTION_TABLE   *p_timeSecTable,
									  _in_ int section,
									  _in_ int jobIndex);

/*****************************************************************************/
/* Job level functions */

PRVFUNC XSTATUS JobData_InitData(_in_ RCM_JOB             *p_job,
								 _in_ PROP_USE_HANDLE dataHandle);

PRVFUNC XSTATUS JobData_GetLevel(_in_ RCM_JOB                         *p_job,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _out_ XUSHORT   *p_level);

PRVFUNC XSTATUS JobData_GetFeLevel(_in_ RCM_JOB            *p_job,
								   _in_ PROP_USE_HANDLE dataHandle,
								   _out_ XUSHORT   *p_level);


PRVFUNC XSTATUS JobData_SetLevel(_in_ _in_ RCM_JOB   *p_job,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _in_ XUSHORT level);

PRVFUNC XSTATUS JobData_SetFeLevel(_in_ _in_ RCM_JOB     *p_job,
								   _in_ PROP_USE_HANDLE dataHandle,
								   _in_ XUSHORT level);


PRVFUNC XSTATUS JobData_GetFlag(_in_ RCM_JOB   *p_job,
								_in_ PROP_USE_HANDLE dataHandle,
								_in_ int flag,
								_out_ XBOOL     *p_flagValue);

PRVFUNC XSTATUS JobData_SetFlag(_in_ RCM_JOB                         *p_job,
								_in_ PROP_USE_HANDLE dataHandle,
								_in_ int flag,
								_in_ XBOOL flagValue);

/*****************************************************************************/
/* Level blacklist functions */

/* When calculating the level of a job participating in the conflict, keep blacklist
   of levels which are already occupied in the sections relevant for this job. */
PRVFUNC void    Blacklist_Init(void);
PRVFUNC void    Blacklist_InitSection(void);
PRVFUNC XSTATUS Blacklist_AddToSection(_in_ XUSHORT level);
PRVFUNC XSTATUS Blacklist_CommitSection(void);
PRVFUNC XBOOL   Blacklist_IsBlacklisted(_in_ XUSHORT level);
PRVFUNC XSTATUS Blacklist_GetNextAvailable(_in_ XUSHORT level,
										   _out_ XUSHORT *p_nextAvailable);

/*****************************************************************************/
/* debug version functions */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void debugSortedTimeAdges(_in_ TIME_EDGE_SLOTS     *p_clashTimesArr);
PRVFUNC void debugOverlapSections(_in_ TIME_SECTION_TABLE  *p_timeSecTable);
#endif

/*****************************************************************************\
   \Public Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS TUNER_BOOK_CONF_Init(_in_ int max_conf_obj,
									 _out_ CONFLICT_VIRTUAL_TABLE *p_tunerBookVT)
{
	XDEBUG_DEFINE_FUNC(TUNER_BOOK_CONF_Init)

	XSTATUS stat = X_ERROR;
	int i;

	XDEBUG_ASSERT(p_tunerBookVT);

	memset(p_tunerBookVT, 0, sizeof(*p_tunerBookVT));

	p_tunerBookVT->construct		= TBC_CONSTRUCT;
	p_tunerBookVT->destruct			= TBC_DESTRUCT;
	p_tunerBookVT->is_open			= TBC_IS_OPEN;
	p_tunerBookVT->get_info			= TBC_GET_INFO;
	p_tunerBookVT->get_string_info	= TBC_GET_STRING_INFO;
	p_tunerBookVT->release_handle	= TBC_RELEASE_HANDLE;
	p_tunerBookVT->update			= TBC_UPDATE;
	p_tunerBookVT->is_resolved		= TBC_IS_RESOLVED;

	p_tunerBookVT->query_init					= TunerBook_InitQuery;
	p_tunerBookVT->query_term					= TunerBook_TermQuery;
	p_tunerBookVT->commit_resolution			= TunerBook_CommitResolution;
	p_tunerBookVT->test_resolution				= TunerBook_TestResolution;
	p_tunerBookVT->get_resolution_buffer		= TunerBook_GetResolutionBuffer;
	p_tunerBookVT->release_resolution_buffer	= TunerBook_ReleaseResolutionBuffer;

	p_tunerBookVT->open_query			= CONF_COMMON_OpenQuery;
	p_tunerBookVT->close_query			= CONF_COMMON_CloseQuery;
	p_tunerBookVT->query_get_next_jobs	= TunerBook_QueryGetNextJobs;
	p_tunerBookVT->query_get_prev_jobs	= CONF_COMMON_QueryGetPrevJobs;
	p_tunerBookVT->query_get_num_jobs	= CONF_COMMON_QueryGetNumJobs;
	p_tunerBookVT->update_resolution	= CONF_COMMON_UpdateResolution;
	p_tunerBookVT->reset_resolution		= CONF_COMMON_ResetResolution;

	tst_pool = RCM_Malloc(max_conf_obj * sizeof(TST_POOL_ENTRY));
	XERR_AB(XNULL != tst_pool);
	tst_pool_size = max_conf_obj;
	for (i = 0; i < tst_pool_size; ++i)
	{
		tst_pool[i].is_used = XFALSE;
	}

	stat = X_OK;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS TBC_CONSTRUCT(
	_in_out_ CONFLICT                                        *p_conflict,
	_in_ CONFLICT_CONSTRUCTION_INFO      *p_info)
{
	XDEBUG_DEFINE_FUNC(TBC_Construct)

	XSTATUS stat = X_OK;
	XSTATUS					view_ref_stat	= X_ERROR;
	RCM_JOB					*p_job			= XNULL;
	RCM_JOB_PROPERTY_VALUE	propValue;
	TUNER_BOOK_CONFLICT		*p_tbc				= XNULL;
	VIEW_REFERENCE			*p_view_ref_addr	= XNULL;
	XTIME					currentTime;
	int						tst_idx = 0;

	CONFLICT_INFO	*conflict_info = p_info->construction_info.external_info.p_info;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

	XDEBUG_LOW_REPORT_0 (0u, "ENTER");

	p_tbc = TBC_DOWNCAST(p_conflict);

	p_tbc->initiating_job = XRCM_JOB_HANDLE_ILLEGAL;
	p_tbc->is_temp_job_created = XFALSE;

	/* must be initialized here, because this is the indication for non-open conflict */
	p_tbc->initiating_client	= XCLIENT_ILLEGAL_ID;
	p_tbc->isConflictExist		= XFALSE;
	p_tbc->p_timeSectionTable	= XNULL;

	stat = TBC_IsConflictInfoRelevant(p_info, &p_tbc->isConflictRelevant);

	XERR_OK_AB(stat);

	if( !p_tbc->isConflictRelevant )
	{
		XDEBUG_LOW_REPORT_1(0u,"relevant %d",p_tbc->isConflictRelevant);

		XDEBUG_LOW_REPORT_0 (0u, "EXIT");

		return XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u,"prog_id = %d conflict_type = %d",conflict_info->specific_info.cat_item_info.program_id, conflict_info->conflict_type);

	if(conflict_info->specific_info.cat_item_info.program_id == 0xFFFFFFFE)
	{
		XCATHANDLE					db_handle;
		XRCM_JOB_HANDLE				temp_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

		XDATA						blob_data;
		XLOCATOR_EVENT				loc_event;

		RCM_PROJ_GetInternalDBHandle (&db_handle);

		RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_START_TIME, conflict_info->specific_info.cat_item_info.start_time);
		RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_DURATION, conflict_info->specific_info.cat_item_info.duration);
		RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE);
		RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE);
		RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_PLANNER_FLAGS, F_XPLANNER_FLAGS_PLANNER);
		RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_UNDEF);
		RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_TEMP, XTRUE);
		
		XMW_LOCATOR_EVENT_MakeFromLocator(conflict_info->specific_info.cat_item_info.locator, &loc_event);
		blob_data.data = (XUCHAR *)&loc_event;
		blob_data.length = sizeof(XLOCATOR_EVENT);
		RCM_INTERNAL_DB_SetBlob (db_handle, 0, E_XCATALOG_PROP_LOCATOR_EVENT, &blob_data);

		stat = RCM_PROJ_CreateDummyJob(	E_RCM_JOB_TYPE_RECORDING,
										conflict_info->specific_info.cat_item_info.program_id,
										p_info->construction_info.external_info.client,
										&temp_job_handle);
		XERR_OK_AB(stat);
		
		/* set initiating job */
		p_tbc->initiating_job = temp_job_handle;
		
		p_tbc->is_temp_job_created = XTRUE;


	}

	/* first check if current data is relevant for booking conflict */
	stat = TBC_IsRelevant(p_info, &p_tbc->initiating_job, &p_tbc->isConflictRelevant);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "is_relevant = %d", p_tbc->isConflictRelevant);

	if (!p_tbc->isConflictRelevant)
	{
		XDEBUG_LOW_REPORT_0 (0u, "EXIT");
		return X_OK;
	}

	stat = TDATE_GetCurrent(&currentTime);
	/* if system time is unavailable we cannot say that an event is relevant for conflict*/
	if (stat != X_OK)
	{
		XDEBUG_LOW_REPORT_0(0u, "\nsystem time unavailable");
		XERR_OK_AB(stat);
	}

	XERR_AB(XNULL != tst_pool);

	for (tst_idx = 0; tst_idx < tst_pool_size; ++tst_idx)
	{
		if (XFALSE == tst_pool[tst_idx].is_used)
		{
			p_tbc->p_timeSectionTable	= &(tst_pool[tst_idx].table);
			tst_pool[tst_idx].is_used	= XTRUE;
			break;
		}
	}

	XERR_AB(NULL != p_tbc->p_timeSectionTable);

	/* init object and static arrays */
	stat = InitConflictInfo(p_tbc, p_tbc->initiating_job, p_info);
	XERR_OK_AB(stat);

	/* get the new booked job object */
	stat = JOBS_GetJobByHandle(p_tbc->initiating_job, &p_job);
	XERR_OK_GO(stat);

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
						"Initiating job 0x%x", p_tbc->initiating_job);

	/* get the time scale of the conflict -
	   the new booked event start and end time */
	stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	p_tbc->time_scale.startTime = propValue.value.ulongVal;

	stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	p_tbc->time_scale.endTime = p_tbc->time_scale.startTime +
								MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

	if (p_tbc->time_scale.startTime < (currentTime.time + MSEC_DURATION_TO_SEC(currentTime.milli)))
	{
		p_tbc->time_scale.startTime = currentTime.time + MSEC_DURATION_TO_SEC(currentTime.milli);
	}


	/* check if there is a conflict - get the list of jobs involved in the
	 * conflict and check their clash-resolution level */
	stat = RebuildConflict(p_tbc);
	XERR_OK_AB(stat);

	/* if conflict found start tracking jobs changes */
	if (p_tbc->isConflictExist)
	{
		view_ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TEMP_RECORDINGS_ID,
													   &p_view_ref_addr);
		stat = view_ref_stat;
		XERR_OK_AB(stat);

		/* for tracking booking from other EPG set a listener for new created jobs */
		stat = OBC_View_AddListener(p_tbc->obc_ref, p_view_ref_addr->view,
									JobsObcListener, &p_tbc->jobDataHandle,
									&p_tbc->obcListenerId);
		XERR_OK_AB(stat);
	}
	else
	{
		/* init the client id which is the indication whether the conflict is open and live */
		p_tbc->initiating_client = XCLIENT_ILLEGAL_ID;
	}

	XDEBUG_EXIT_POINT;

	if (view_ref_stat == X_OK)
	{
		view_ref_stat	= VIEWS_MANAGER_ReleaseViewReference(p_view_ref_addr);
		stat			= (view_ref_stat != X_OK) ? view_ref_stat : stat;
	}

	if ((X_OK != stat) && (NULL != p_tbc->p_timeSectionTable))
	{
		/* assuming tst_idx holds the index of allocated TST for this conflict */
		tst_pool[tst_idx].is_used	= XFALSE;
		p_tbc->p_timeSectionTable	= XNULL;
	}

	XDEBUG_LOW_REPORT_0 (0u, "EXIT");

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS TBC_DESTRUCT(_in_out_ CONFLICT *p_conflict)
{
	XDEBUG_DEFINE_FUNC(TBC_Destruct)

	XSTATUS stat = X_OK;
	XSTATUS				itr_stat		= X_ERROR;
	XSTATUS				exit_point_stat = X_ERROR;
	RCM_JOB				*p_job			= XNULL;
	OBC_READ_ITERATOR	viewItr			= XNULL;
	OBC_OBJECT_HANDLE	jobHandle;
	JOB_PROP_INFO		propInfo;
	int					numReturned;
	XBOOL				isDirty;
	TUNER_BOOK_CONFLICT *p_tbc;

	XDEBUG_ASSERT(p_conflict);

	p_tbc = TBC_DOWNCAST(p_conflict);

	if (XNULL != p_tbc->p_timeSectionTable)
	{
		int i;

		for (i = 0; i < tst_pool_size; ++i)
		{
			if (&(tst_pool[i].table) == p_tbc->p_timeSectionTable)
			{
				p_tbc->p_timeSectionTable = XNULL;
				XDEBUG_ASSERT(XTRUE == tst_pool[i].is_used);
				tst_pool[i].is_used = XFALSE;
			}
		}

		XDEBUG_ASSERT(XNULL == p_tbc->p_timeSectionTable);
	}

	if (p_tbc->isConflictRelevant == XFALSE)
	{
	
		if(p_tbc->is_temp_job_created)
		{
			XDEBUG_LOW_REPORT_1(0u, "Initiation job to destruct [0x%x]", p_tbc->initiating_job);
			stat = JOBS_DestroyJob (p_tbc->initiating_job);
			XERR_OK_AB(stat);
			p_tbc->is_temp_job_created = XFALSE;
		}
		/* nothing to be freed since no real conflict object */
		return X_OK;
	}

	/* init the relevent data section in the job property */
	if (p_tbc->p_base_view)
	{
		/* get an iterator to run over the view */
		itr_stat = OBC_View_GetIterator(p_tbc->obc_ref, p_tbc->p_base_view->view,
										&viewItr);
		stat = itr_stat;
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle,
									&numReturned, &isDirty);
		XERR_OK_AB(stat);

		while (numReturned == 1)
		{
			/* get the job object */
			stat = JOBS_GetJobByHandle(jobHandle, &p_job);
			XERR_OK_GO(stat);

			/* init temporary cancel property in the entries which are relevant for this conflict */
			stat = JobData_InitData(p_job, p_tbc->jobDataHandle);
			XERR_OK_AB(stat);

			stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
			XERR_OK_AB(stat);
		}
	}

	if(p_tbc->is_temp_job_created)
	{
		XDEBUG_LOW_REPORT_1(0u, "Initiation job to destruct [0x%x]", p_tbc->initiating_job);
		stat = JOBS_DestroyJob (p_tbc->initiating_job);
		XERR_OK_AB(stat);
		p_tbc->is_temp_job_created = XFALSE;
	}

	XDEBUG_EXIT_POINT;

	if (itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(viewItr);
		if (itr_stat != X_OK)
		{
			/* Return error in case cleanup failed */
			stat = itr_stat;
		}
	}

	/* close any open views */
	CleanOpenViews(p_tbc);

	if (p_tbc->obcListenerId != OBC_LISTENER_ILLEGAL_HANDLE)
	{
		/* unregister listener for jobs updates */
		stat = OBC_View_RemoveListener(p_tbc->obc_ref, p_tbc->obcListenerId);
		XERR_OK_AB(stat);
	}

	/* release the reserved data section in the booking conflict job property  */
	propInfo.propType		= E_JOB_PROP_TYPE_INTERNAL;
	propInfo.prop			= E_REC_PROP_BOOKCONF_DATA;
	propInfo.propItemHandle = p_tbc->jobDataHandle;
	exit_point_stat			= JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &propInfo);
	if (exit_point_stat != X_OK)
	{
		/* Return error in case cleanup failed */
		stat = exit_point_stat;
	}
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS TBC_UPDATE(
	_in_ CONFLICT                                *p_conflict,
	_in_out_ EXTENDED_CONFLICT_INFO  *p_info)
{
	XDEBUG_DEFINE_FUNC(TBC_UPDATE)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc = TBC_DOWNCAST(p_conflict);

	XBOOL				is_relevant = XFALSE;

	XDEBUG_ASSERT(p_conflict);

	stat = IsUpdateRelevant(p_tbc, p_info, &is_relevant);
	XERR_OK_AB(stat);

	if (XTRUE == is_relevant)
	{
		stat = CheckConflictResolved(p_tbc);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return X_OK;
}


/*===========================================================================*/
/* Asks the conflict whether it is open. Negative answer means that conflict
   can be destroyed */
/*===========================================================================*/
PRVFUNC XSTATUS TBC_IS_OPEN(
	_in_ CONFLICT        *p_conflict,
	_out_ XBOOL           *p_is_open)
{
	XDEBUG_DEFINE_FUNC(TBC_IS_OPEN)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_is_open);

	p_tbc = TBC_DOWNCAST(p_conflict);

	*p_is_open = XFALSE;
	if (p_tbc->isConflictRelevant && p_tbc->initiating_client != XCLIENT_ILLEGAL_ID)
	{
		*p_is_open = XTRUE;
	}

	return stat;
}

/*===========================================================================*/
/* implements 37 GetConflictInfo */
PRVFUNC XSTATUS TBC_GET_INFO(
	_in_ CONFLICT                        *p_conflict,
	_out_ CONFLICT_INFO   *p_info)
{
	XDEBUG_DEFINE_FUNC(TBC_GET_INFO)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

	p_tbc = TBC_DOWNCAST(p_conflict);

	p_info->conflict_type = E_XRCM_TYPE_TUNER_BOOKING;

	stat = XRCM_GetCatalogItemProgId(p_tbc->initiating_job,
									 &p_info->specific_info.cat_item_info.program_id);
	XERR_OK_AB(stat);

	if (0xFFFFFFFE == p_info->specific_info.cat_item_info.program_id)
		p_info->conflict_subType = E_XRCM_REC_JOB_STRATEGY_RECORD;

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS TBC_GET_STRING_INFO(
	_in_ CONFLICT                        *p_conflict,
	_out_ char                            *p_string_info)
{
	XDEBUG_DEFINE_FUNC(TBC_GET_STRING_INFO)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc = XNULL;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_string_info);

	p_tbc = (TUNER_BOOK_CONFLICT *) p_conflict;

	sprintf(p_string_info, "id: 0x%lx(TBC) | client: %ld | initiating: 0x%lx | %d cycles", p_conflict->external_handle,
			p_tbc->initiating_client, p_tbc->initiating_job, (p_conflict->num_of_cycles)++);

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS TBC_IS_RESOLVED(
	_in_ CONFLICT                                *p_conflict,
	_out_ XBOOL                           *p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(TBC_IS_RESOLVED)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc = (TUNER_BOOK_CONFLICT *) p_conflict;

	XDEBUG_ASSERT(p_is_resolved);

	/* safe init. */
	*p_is_resolved = XFALSE;

	/* check if there is a conflict - get the list of jobs involved in the
	   conflict and check their clash-resolution level */
	stat = RebuildConflict(p_tbc);
	XERR_OK_AB(stat);

	/* if conflict found start tracking jobs changes */
	*p_is_resolved = CAST2BOOL(p_tbc->isConflictExist == XFALSE);

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_2(0u, "Conflict 0x%x is %s", p_conflict->external_handle,
						((*p_is_resolved == XTRUE) ? "resolved" : "not resolved"));

	return stat;
}

/*===========================================================================*/
/* Notifies the conflict that a handle of this conflict was released. The
   conflict needs to tell whether it can be unregistered from the CM as result
   of this releasing */
/*===========================================================================*/
PRVFUNC XSTATUS TBC_RELEASE_HANDLE(
	_in_ CONFLICT        *p_conflict,
	_in_ XCLIENT_ID client,
	_out_ XBOOL           *p_unregister)
{
	XDEBUG_DEFINE_FUNC(TBC_RELEASE_HANDLE)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_unregister);

	p_tbc = TBC_DOWNCAST(p_conflict);

	*p_unregister = XFALSE;
	if (p_tbc->initiating_client == client)
	{
		p_tbc->initiating_client	= XCLIENT_ILLEGAL_ID;
		*p_unregister				= XTRUE;
	}

	return stat;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*\
   \Description: Refresh jobs participating in the conflict and init query data.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_InitQuery(
	_in_ CONFLICT             *p_conflict,
	_in_ XRCM_QUERY_TYPE queryType,
	_in_ XRCM_QUERY_PARAMETERS*          query_parameters,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_in_ XRCM_QUERY_HANDLE queryHandle)
{
	XDEBUG_DEFINE_FUNC(InitQuery)

	XSTATUS stat = X_OK;
	XSTATUS					view_ref_stat		= X_ERROR;
	XSTATUS					view_enable_stat	= X_ERROR;
	XSTATUS					itr_stat			= X_ERROR;
	TUNER_BOOK_CONFLICT		*p_tbc				= XNULL;
	OBC_READ_ITERATOR		queryItr			= XNULL;
	QUERY_INIT_DATA			queryData;
	BOOK_QUERY_FILTER_DATA	filterData;
	XBOOL					is_OBC_query = XTRUE;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = session_handle;

	p_tbc = (TUNER_BOOK_CONFLICT *) p_conflict;

	/* rebuild conflict data except for initiating job query */
	if (queryType != E_XRCM_QUERY_TYPE_INITIATING_JOBS)
	{
		stat = RebuildConflict(p_tbc);
		XERR_OK_AB(stat);

		if (p_tbc->isConflictExist == XFALSE)
		{
			/* if conflict no longer relevant init the query data */
			queryData.set.type	= E_QUERY_SET_TYPE_UNDEF;
			queryData.p_data	= XNULL;
			queryData.data_size = 0;
			stat				= QUERY_SetData(queryHandle, &queryData);
			XERR_OK_AB(stat);
			return X_OK;
		}
	}


	/* query specific */
	switch (queryType)
	{
	case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING:
		/* mark events that has no clash with the levels that are displayed in the advanced screen */
		PrepareAdvancedDisplay(p_tbc);
		/* jobs should be sorted by priority, open a new iterator over the conflict view */
		itr_stat = OBC_View_GetIterator(p_tbc->obc_ref, p_tbc->p_base_view->view,
										&queryItr);
		stat = itr_stat;
		XERR_OK_AB(itr_stat);
		break;

	case E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED:
		/* jobs should be sorted by priority, open a new iterator over the conflict view */
		itr_stat = OBC_View_GetIterator(p_tbc->obc_ref, p_tbc->p_base_view->view,
										&queryItr);
		stat = itr_stat;
		XERR_OK_AB(itr_stat);
		break;

	case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED:

		/* mark events that has no clash with the levels that are displayed in the advanced screen */
		PrepareAdvancedDisplay(p_tbc);

		/* jobs should be sorted by time, rebuild new child view and open iterator */
		view_ref_stat = VIEWS_MANAGER_GetViewReference(
			E_RCM_VIEW_TUNER_BOOK_CONF_BY_TIME_ID,
			&p_tbc->p_time_view);
		stat = view_ref_stat;
		XERR_OK_AB(stat);

		/* enable the view */
		view_enable_stat = OBC_View_Enable(
			p_tbc->p_time_view->view, p_tbc->obc_ref,
			p_tbc->p_base_view->view, XNULL);
		stat = view_enable_stat;
		XERR_OK_AB(stat);

		/* open iterator */
		itr_stat = OBC_View_GetIterator(p_tbc->obc_ref,
										p_tbc->p_time_view->view, &queryItr);
		stat = itr_stat;
		XERR_OK_AB(stat);
		break;

	case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
		is_OBC_query = XFALSE;

		XDEBUG_ASSERT(p_tbc->initiating_query_id == XRCM_QUERY_HANDLE_ILLEGAL);

		p_tbc->initiating_query_id = queryHandle;
		break;

	default:
    {
        is_OBC_query = XFALSE;
		XDEBUG_WARNING_1(0u, "Unknown query type 0x%x", queryType);
		//XDEBUG_ASSERT_ZERO("Unknown query type");
	}
		break;
	}

	if (is_OBC_query)
	{
		/* set the query data - iterator and filter function */
		filterData.data_handle					= p_tbc->jobDataHandle;
		filterData.filter_type					= queryType;
		filterData.initiatingjob_frontendtype	= p_tbc->initiatingJob_frontendType;

		queryData.p_data		= &filterData;
		queryData.data_size		= sizeof(filterData);
		queryData.filterFunc	= FilterResolveFunc;
		queryData.set.type		= E_QUERY_SET_TYPE_ITR;
		queryData.set.src.itr	= queryItr;

		stat = QUERY_SetData(queryHandle, &queryData);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		if (itr_stat == X_OK)
		{
			OBC_View_ReleaseIterator(queryItr);
		}

		if (view_enable_stat == X_OK)
		{
			OBC_View_Disable(p_tbc->p_time_view->view);
		}

		if (view_ref_stat == X_OK)
		{
			VIEWS_MANAGER_ReleaseViewReference(p_tbc->p_time_view);

			p_tbc->p_time_view = XNULL;
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Close conflict views and query data.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_TermQuery(
	_in_ CONFLICT            *p_conflict,
	_in_ XRCM_QUERY_HANDLE queryHandle)
{
	XDEBUG_DEFINE_FUNC(TermQuery)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *this;
	QUERY_INIT_DATA		queryData;

	this = (TUNER_BOOK_CONFLICT *) p_conflict;

	XDEBUG_HIGH_REPORT_0(0u, "\n");

	/* closing initiating job query */
	if (queryHandle == this->initiating_query_id)
	{
		this->initiating_query_id = XRCM_QUERY_HANDLE_ILLEGAL;
	}
	else
	{
		stat = QUERY_GetData(queryHandle, &queryData);
		XERR_OK_AB(stat);

		/* close the iterator */
		if (queryData.set.type == E_QUERY_SET_TYPE_ITR &&
			queryData.set.src.itr != XNULL)
		{
			stat = OBC_View_ReleaseIterator(queryData.set.src.itr);
			XERR_OK_AB(stat);
		}

		/* in case of advanced query close also the 'by time' child view */

		if (this->p_time_view)
		{
			/* disable view */
			stat = OBC_View_Disable(this->p_time_view->view);
			XERR_OK_AB(stat);

			/* release view's reference */
			stat = VIEWS_MANAGER_ReleaseViewReference(this->p_time_view);
			XERR_OK_AB(stat);

			this->p_time_view = XNULL;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Commit resolution via RM. And for currently recorded programs
                sets the new status of resources in job simulation mode.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_CommitResolution(
	_in_ CONFLICT                *p_conflict,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_in_ XBOOL only_if_resolved,
	_out_ XBOOL                   *p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(CommitResolution)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *this;
	int					i;
	RESOLUTION			*p_resolution;

	/* Temporary data section handle, for calculating the test level */
	PROP_USE_HANDLE testHandle	= PROP_USE_ILLEGAL;
	JOB_PROP_INFO	testProp	= { E_JOB_PROP_TYPE_INTERNAL,
									E_REC_PROP_BOOKCONF_DATA,
									PROP_USE_ILLEGAL };

	/* A flag denoting whether the function is required to continue processing
	   the resolution to commit. The variable allows for a single exit point, and for
	   updating this->isConflictExist if the function ends without errors. */
	XBOOL continue_processing = XTRUE;

	XDEBUG_HIGH_REPORT_0(0u, "\n");
	this = (TUNER_BOOK_CONFLICT *) p_conflict;

	*p_is_resolved = XFALSE;

	/* filter out events that were added since last refresh except for events booked by other EPG
	   (ignore events added to conflict by series links, shcedual change etc.) */
	this->refreshMode = E_REFRESH_MODE_RETEST;

	/* refresh the conflict data */
	stat = RebuildConflict(this);
	XERR_OK_AB(stat);

	if (this->isConflictExist == XFALSE)
	{
		/* upon commit conflict does not exist any more, ignore the resolution */
		*p_is_resolved		= XTRUE;
		continue_processing = XFALSE;
	}
	else
	{
		/* Get resolution from session */
		stat = SESSION_GetResolution(session_handle, &p_resolution);
		XERR_OK_GO(stat);

		stat = RemoveDestroyedJobsFromResolution(p_resolution);
		XERR_OK_GO(stat);

		if (0 == p_resolution->num_items)
		{
			continue_processing = XFALSE;
		}
	}

	/* Continue processing only if conflict is not resolved yet */
	if (XTRUE == continue_processing)
	{
		/*  get a temporary data section handle, for calculating the test level */
		stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &testProp);
		XERR_OK_AB(stat);
		testHandle = testProp.propItemHandle;         /* Temporary data should be cleaned by this function */

		/* When EPG cancels the initiating the job the conflict is considered
		   to be resolved  */
		if (p_resolution->num_items == 1 && p_resolution->jobs_info_arr[0].job == this->initiating_job)
		{
			*p_is_resolved = XTRUE;
		}
		else
		{
			/* check whether the resolution resolves the conflict */
			stat = TestResolution(this, p_resolution, testHandle, p_is_resolved);
			XERR_OK_GO(stat);
		}

		if (only_if_resolved && (*p_is_resolved == XFALSE))
		{
			/* nothing to be done, conflict not resolved by resolution updates */
			this->refreshMode = E_REFRESH_MODE_FULL;             /* restore full refresh of the conflict */
		}
		else
		{
			/* sort the resolution jobs by priority */
			qsort(p_resolution->jobs_info_arr,
				  p_resolution->num_items,
				  sizeof(SESSION_RESOLUTION_INSTRUCTION),
				  CompareResolutionPriorityFunc);

			/* go over all jobs requested to be canceled, from the highest priority to
			   lowest and cancel only if required */
			for (i = 0; i < p_resolution->num_items; i++)
			{
				/* Job will be actually canceled only if required. Commit is called only
				   for jobs that are proved to resolve the conflict. */
				TryCancelJob(this, testHandle, &p_resolution->jobs_info_arr[i], *p_is_resolved);
			}

			/* Complete the resolution.*/
			stat = RM_CompleteResolution();
			XERR_OK_AB(stat);
		}
	}

	if (PROP_USE_ILLEGAL != testHandle)
	{
		/* Clear the temporary data in the jobs */
		stat = CleanJobPropData(this, testHandle, XTRUE, XTRUE);
		XERR_OK_AB(stat);

		/* Release the temporary data handle */
		stat = JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &testProp);
		XERR_OK_AB(stat);
	}

	/* Update whether conflict still exists after commit is performed */
	this->isConflictExist = CAST2BOOL(XFALSE == *p_is_resolved);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_TestResolution(
	_in_ CONFLICT                *p_conflict,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_out_ XBOOL                   *p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(TunerBook_TestResolution)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *this;
	RESOLUTION			*p_resolution;
	JOB_PROP_INFO		testProp = { E_JOB_PROP_TYPE_INTERNAL,
									 E_REC_PROP_BOOKCONF_DATA,
									 PROP_USE_ILLEGAL };

	this = (TUNER_BOOK_CONFLICT *) p_conflict;

	/* refresh the conflict data */
	stat = RebuildConflict(this);
	XERR_OK_AB(stat);

	if (this->isConflictExist == XFALSE)
	{
		/* conflict does not exist any more */
		*p_is_resolved = XTRUE;
		return X_OK;
	}

	/* Get resolution from session */
	stat = SESSION_GetResolution(session_handle, &p_resolution);
	XERR_OK_GO(stat);

	stat = RemoveDestroyedJobsFromResolution(p_resolution);
	XERR_OK_AB(stat);

	/*  get a temporary data section handle, for calculating the test level */
	stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &testProp);
	XERR_OK_AB(stat);

	stat = TestResolution(this, p_resolution, testProp.propItemHandle, p_is_resolved);
	XERR_OK_GO(stat);

	/* now clear the temporary data in the jobs */
	stat = CleanJobPropData(this, testProp.propItemHandle, XTRUE, XTRUE);
	XERR_OK_AB(stat);

	/* release the temporary data handle */
	stat = JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &testProp);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_GetResolutionBuffer(
	_in_ CONFLICT                    *p_conflict,
	_out_ RESOLUTION                  *p_resolution)
{
	XDEBUG_DEFINE_FUNC(GetResolutionBuffer)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *this;
	int					slot = 0;

	this = (TUNER_BOOK_CONFLICT *) p_conflict;

	/* search a free resolution buffer */
	while (this->resolutions_buffer[slot].is_occupied && slot < MAX_CONF_SESSIONS)
	{
		slot++;
	}

	/* found a free buffer */
	if (slot < MAX_CONF_SESSIONS)
	{
		this->resolutions_buffer[slot].is_occupied	= XTRUE;
		p_resolution->index							= slot;
		p_resolution->jobs_info_arr					= this->resolutions_buffer[slot].buffer;
		p_resolution->size							= MAX_JOBS_IN_BOOK_CONFLICT;
		p_resolution->num_items						= 0;
	}
	else
	{
		/* no free buffer */
		XDEBUG_ASSERT_ZERO("no free resolution");
	}

	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_ReleaseResolutionBuffer(
	_in_ CONFLICT                *p_conflict,
	_out_ RESOLUTION              *p_resolution)
{
	XDEBUG_DEFINE_FUNC(ReleaseResolutionBuffer)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *this;

	this = (TUNER_BOOK_CONFLICT *) p_conflict;

	if (p_resolution->index < 0 || p_resolution->index >= MAX_CONF_SESSIONS)
	{
		XDEBUG_ASSERT_ZERO("illegal resolution index");
	}

	this->resolutions_buffer[p_resolution->index].is_occupied = XFALSE;

	XDEBUG_HIGH_REPORT_0(0u, "\n");
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBook_QueryGetNextJobs(
	_in_ CONFLICT                *p_conflict,
	_in_ XRCM_SESSION_HANDLE session_handle,
	_in_ XRCM_QUERY_HANDLE query_handle,
	_in_out_ XRCM_JOB_SET                    *p_jobs)
{
	XDEBUG_DEFINE_FUNC(TunerBook_QueryGetNextJobs)

	XSTATUS stat = X_OK;
	TUNER_BOOK_CONFLICT *p_tbc;

	XDEBUG_ASSERT(p_conflict);

	p_tbc = (TUNER_BOOK_CONFLICT *) p_conflict;

	XDEBUG_ASSERT(p_jobs);
	XDEBUG_ASSERT(p_jobs->p_jobs);
	XDEBUG_ASSERT(p_jobs->max_jobs > 0);

	/* if conflict is no longer relevant (resolved or ended in the meantime)*/
	if (p_tbc->isConflictExist == XFALSE)
	{
		p_jobs->is_all			= XTRUE;
		p_jobs->actual_num_jobs = 0;
		return X_OK;
	}

	if (p_tbc->initiating_query_id == query_handle)
	{
		p_jobs->p_jobs[0]		= p_tbc->initiating_job;
		p_jobs->is_all			= XTRUE;
		p_jobs->actual_num_jobs = 1;
	}
	else
	{
		return CONF_COMMON_QueryGetNextJobs(
				   p_conflict, session_handle, query_handle, p_jobs);
	}

	return stat;
}



/*---------------------------------------------------------------------------*\
   \Description: Initializes data structures relevent for acquiring new conflict data
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS InitConflictInfo(_in_ TUNER_BOOK_CONFLICT         *p_tbc,
								 _in_ XRCM_JOB_HANDLE job_handle,
								 _in_ CONFLICT_CONSTRUCTION_INFO  *p_info)

{
	XDEBUG_DEFINE_FUNC(InitConflictInfo)

	XSTATUS stat = X_OK;
	int				i;
	JOB_PROP_INFO	propInfo;
	RCM_JOB			*p_job;

	/* get current obc */
	stat = RCM_CONTEXT_GetCurrentOBC(&(p_tbc->obc_ref));
	XERR_OK_AB(stat);

	p_tbc->refreshMode						= E_REFRESH_MODE_FULL;
	p_tbc->p_base_view						= XNULL;
	p_tbc->p_time_view						= XNULL;
	p_tbc->p_timeSectionTable->sectionNum	= 0;
	clashTimes.timeEdgeNum					= 0;
	p_tbc->initiating_query_id				= XRCM_QUERY_HANDLE_ILLEGAL;
	p_tbc->obcListenerId					= OBC_LISTENER_ILLEGAL_HANDLE;

	p_tbc->initiatingJob_frontendType = XINVALID_FRONTEND;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetFrontEndType(p_job, &p_tbc->initiatingJob_frontendType);
	XERR_OK_AB(stat);

	/* Initialize conflict sessions and buffers used by session resolution */
	for (i = 0; i < MAX_CONF_SESSIONS; i++)
	{
		p_tbc->resolutions_buffer[i].is_occupied	= XFALSE;
		p_tbc->abstract_conflict.sessions[i]		= AL_ILLEGAL_HANDLE;
	}

	/* set initiating job */
//	p_tbc->initiating_job = job_handle;

	/* set initiating client */
	p_tbc->initiating_client = p_info->construction_info.external_info.client;
	XDEBUG_ASSERT(p_tbc->initiating_client != XCLIENT_ILLEGAL_ID);

	/* get a handle for a data section in E_REC_PROP_BOOKCONF_DATA job property */
	propInfo.propType	= E_JOB_PROP_TYPE_INTERNAL;
	propInfo.prop		= E_REC_PROP_BOOKCONF_DATA;

	stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &propInfo);
	XERR_OK_AB(stat);
	p_tbc->jobDataHandle = propInfo.propItemHandle;

	/* init the retrieved data section in all relevant jobs */
	//   CleanJobPropData(p_tbc, p_tbc->jobDataHandle, XTRUE, XFALSE);

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Close current open views of the given conflict objects.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CleanOpenViews(_in_ TUNER_BOOK_CONFLICT  *this)
{
	XDEBUG_DEFINE_FUNC(CleanOpenViews)

	XSTATUS stat = X_OK;

	/* Close the child view sorted by time is opened */

	if (this->p_time_view)
	{
		stat = OBC_View_Disable(this->p_time_view->view);
		XERR_OK_AB(stat);

		stat = VIEWS_MANAGER_ReleaseViewReference(this->p_time_view);
		XERR_OK_AB(stat);

		this->p_time_view = XNULL;
	}

	/* close the view of the conflict events */
	if (this->p_base_view)
	{
		stat = OBC_View_Disable(this->p_base_view->view);
		XERR_OK_AB(stat);

		stat = VIEWS_MANAGER_ReleaseViewReference(this->p_base_view);
		XERR_OK_AB(stat);

		this->p_base_view = XNULL;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Inits in the E_REC_PROP_BOOKCONF_DATA job prop the relevant
                data section.
   \Parameters:
* dataHandle - the handle to the relevant data section in the property
* clean_all_data - if true clean all data section, else clean only data
                    which is not relevant for the next cycle after commit.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CleanJobPropData(_in_ TUNER_BOOK_CONFLICT     *this,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _in_ XBOOL clean_all_data,
								 _in_ XBOOL base_view_only)
{
	XDEBUG_DEFINE_FUNC(CleanJobPropData)

	XSTATUS stat = X_OK;
	OBC_READ_ITERATOR	jobsItr = XNULL;
	OBC_OBJECT_HANDLE	jobHandle;
	int					numReturned;
	XBOOL				isDirty;
	RCM_JOB				*p_job;
	RCM_JOB_TYPE		jobType;
	OBC_VIEW			view;                                   /* the requested view */
	int					getJobHandle		= 0;
	int					clearJobHandleArray = 0;


	if (base_view_only && this->p_base_view == XNULL)
	{
		/* if requested to init the view jobs and view doesn't exist */
		XDEBUG_ASSERT_ZERO("unexpected call: no jobs available");
		return X_OK;                    /* for nondebug version */
	}

	if (!base_view_only)
	{
		/* initialize the requested job prop data section in the relevant booked recording jobs */

		while (jobHandleArr[getJobHandle] != 0)
		{
			XDEBUG_HIGH_REPORT_1(0u, " Tuner booking Trying to get job:%x \n", jobHandleArr[getJobHandle]);
			/* get the job object */
			stat = JOBS_GetJobByHandle(jobHandleArr[getJobHandle], &p_job);
			XERR_OK_AB(stat);

			if (!base_view_only)
			{
				/* get the job type */
				stat = JOB_GetType(p_job, &jobType);
				XERR_OK_AB(stat);
			}

			/* only if in default view check the job type */
			if (base_view_only || (!base_view_only && jobType == E_RCM_JOB_TYPE_RECORDING))
			{
				if (clean_all_data)
				{
					/* reset all the data section */
					stat = JobData_InitData(p_job, dataHandle);
					XERR_OK_AB(stat);
				}
				else
				{
					/* init only the level and flags which are not required between commit cycles */
					stat = JobData_SetFlag(p_job, dataHandle, F_ADVANCED_NO_CLASH, XFALSE);
					XERR_OK_AB(stat);
					stat = JobData_SetFlag(p_job, dataHandle, F_IS_WHITELISTED, XFALSE);
					XERR_OK_AB(stat);
					stat = JobData_SetLevel(p_job, dataHandle, ILLEGAL_BOOKCONF_LEVEL);
					XERR_OK_AB(stat);
					stat = JobData_SetFeLevel(p_job, dataHandle, ILLEGAL_BOOKCONF_LEVEL);
					XERR_OK_AB(stat);
				}
			}
			getJobHandle++;
		}
	}
	else
	{
		/* initialize prop data only in the jobs included in the conflict view */
		view = this->p_base_view->view;


		stat = OBC_View_GetIterator(this->obc_ref, view, &jobsItr);
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext(jobsItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);

		while (numReturned == 1 && !isDirty)
		{
			/* get the job object */
			stat = JOBS_GetJobByHandle(jobHandle, &p_job);
			XERR_OK_AB(stat);

			if (!base_view_only)
			{
				/* get the job type */
				stat = JOB_GetType(p_job, &jobType);
				XERR_OK_AB(stat);
			}

			/* only if in default view check the job type */
			if (base_view_only || (!base_view_only && jobType == E_RCM_JOB_TYPE_RECORDING))
			{
				if (clean_all_data)
				{
					/* reset all the data section */
					stat = JobData_InitData(p_job, dataHandle);
					XERR_OK_AB(stat);
				}
				else
				{
					/* init only the level and flags which are not required between commit cycles */
					stat = JobData_SetFlag(p_job, dataHandle, F_ADVANCED_NO_CLASH, XFALSE);
					XERR_OK_AB(stat);
					stat = JobData_SetFlag(p_job, dataHandle, F_IS_WHITELISTED, XFALSE);
					XERR_OK_AB(stat);
					stat = JobData_SetLevel(p_job, dataHandle, ILLEGAL_BOOKCONF_LEVEL);
					XERR_OK_AB(stat);
				}
			}

			stat = OBC_Iterator_GetNext(jobsItr, 1, &jobHandle, &numReturned, &isDirty);
			XERR_OK_AB(stat);
		}
	}



	XDEBUG_EXIT_POINT;
	for (clearJobHandleArray = 0; clearJobHandleArray < MAXJOBHANDLES; clearJobHandleArray++)
	{
		jobHandleArr[clearJobHandleArray] = 0;
	}

	if (jobsItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(jobsItr);
	}

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Refresh the list of events in the conflict and rebuild the time
                sections and jobs levels.
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RebuildConflict(_in_ TUNER_BOOK_CONFLICT  *this)
{
	XDEBUG_DEFINE_FUNC(RebuildConflict)

	XSTATUS stat = X_OK;
	XSTATUS					view_ref_stat		= X_ERROR;
	XSTATUS					view_enable_stat	= X_ERROR;
	BOOK_CONF_BUILD_DATA	buildData;
	XBOOL					is_relevant;
	OBC_READ_ITERATOR		jobsItr = XNULL;
	OBC_OBJECT_HANDLE		jobHandle;
	int						numReturned;
	int						conflictingJob		= 0;
	int						initJobHandleArray	= 0;
	XBOOL					isDirty;
	XFRONTEND_TYPE			frontEndType;
	XBOOL					conflictExist;

	stat = CleanOpenViews(this);
	XERR_OK_AB(stat);

	for (initJobHandleArray = 0; initJobHandleArray < MAXJOBHANDLES; initJobHandleArray++)
	{
		jobHandleArr[initJobHandleArray] = 0;
	}


	/* if while clash screen is displayed the initiating job got out of body
	   state, conflict is set resolved */
	is_relevant = IsInitiatingJobRelevant(this->initiating_job);

	if (!is_relevant)
	{
		this->isConflictExist = XFALSE;
		return X_OK;
	}

	/* build view of the conflict events sorted by descending priority */
	buildData.time_scale		= this->time_scale;
	buildData.mode				= this->refreshMode;
	buildData.dataHandle		= this->jobDataHandle;
	buildData.initiating_job	= this->initiating_job;
	buildData.booking_client_id = this->initiating_client;

	/* get reference to the view */
	view_ref_stat = VIEWS_MANAGER_GetViewReference(
		E_RCM_VIEW_TUNER_BOOK_CONF_ID, &this->p_base_view);
	stat = view_ref_stat;
	XERR_OK_AB(stat);

	/* enable the view */
	view_enable_stat = OBC_View_Enable(this->p_base_view->view, this->obc_ref,
									   XNULL, &buildData);
	stat = view_enable_stat;
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(this->obc_ref, this->p_base_view->view, &jobsItr);
	XERR_OK_AB(stat);

	stat = OBC_Iterator_GetNext(jobsItr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_OK_AB(stat);

	for (conflictingJob = 0; numReturned >= 1; conflictingJob++)
	{
		jobHandleArr[conflictingJob] = jobHandle;
		XDEBUG_HIGH_REPORT_1(0u, "Booking JOBARRAY HAS job:%x \n", jobHandleArr[conflictingJob]);
		stat = OBC_Iterator_GetNext(jobsItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);
	}

	/* Init the previous white list of events allowed for displayed - events marked with F_IS_WHITELISTED */
	stat = CleanJobPropData(this, this->jobDataHandle, XFALSE, XFALSE);
	XERR_OK_AB(stat);

	/* get the start and end time of all events sorted by time */
	stat = GetConflictTimeEdges(this, &clashTimes);
	XERR_OK_AB(stat);

	/* from the sorted time array build a table of the overlap time sections */
	stat = GetConflictOverlapSections(&clashTimes, this->p_timeSectionTable);
	XERR_OK_AB(stat);

	/* derive from the time section table the level of each event, get whether there is a conflict */
	stat = SetEventsClashLevel(this, this->jobDataHandle, &this->isConflictExist);
	XERR_OK_AB(stat);

	for (frontEndType = XCABLE_FRONTEND; frontEndType < XLAST_FRONTEND; frontEndType++)
	{
		if (this->initiatingJob_frontendType == frontEndType)
		{
			conflictExist	= XFALSE;
			stat			= FESetEventsClashLevel(this, this->jobDataHandle, frontEndType, &conflictExist);
			XERR_OK_AB(stat);
			if (this->isConflictExist == XFALSE && conflictExist == XTRUE)
			{
				this->isConflictExist = XTRUE;
			}
		}
	}

	/* Refresh the list of events allowed to be displayed after commit */
	stat = FreezeCurrentDisplay(this);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (jobsItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(jobsItr);
	}

	if (stat != X_OK)
	{
		if (view_enable_stat == X_OK)
		{
			OBC_View_Disable(this->p_base_view->view);
		}

		if (view_ref_stat == X_OK)
		{
			VIEWS_MANAGER_ReleaseViewReference(this->p_base_view);

			this->p_base_view = XNULL;
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
  \- void :
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetConflictTimeEdges(_in_ TUNER_BOOK_CONFLICT  *this,
									 _out_ TIME_EDGE_SLOTS        *p_clashTimesArr)
{
	XDEBUG_DEFINE_FUNC(ConflictTimeEdges)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job	= XNULL;
	OBC_READ_ITERATOR		viewItr = XNULL;
	OBC_OBJECT_HANDLE		jobHandle;
	int						numReturned;
	XBOOL					isDirty;
	XULONG					startTime, endTime;
	RCM_JOB_PROPERTY_VALUE	propValue;

	p_clashTimesArr->timeEdgeNum = 0;               /* initialize elements in the time edges array */

	/* get an iterator to run over the view */
	stat = OBC_View_GetIterator(this->obc_ref, this->p_base_view->view, &viewItr);
	XERR_OK_AB(stat);

	stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_OK_AB(stat);

	/* init data of every job and get start time and end time (format is UTC seconds) */
	while (numReturned == 1 && !isDirty)
	{
		XDEBUG_HIGH_REPORT_1(0u, "get edge time of job 0x%x \n", jobHandle);

		/* get the job object */
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_AB(stat);

		/* initialize the job start section property */
		stat = JOB_SetPropNumber(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC, PROP_USE_ILLEGAL, ILLEGAL_TIME_SECTION);
		XERR_OK_AB(stat);

		/* initialize the job properties: clash-resolution level, is_advanced_filtered_out, is_canceled */
		stat = JobData_SetLevel(p_job, this->jobDataHandle, ILLEGAL_BOOKCONF_LEVEL);
		XERR_OK_AB(stat);

		stat = JobData_SetFlag(p_job, this->jobDataHandle, F_ADVANCED_NO_CLASH, XFALSE);
		XERR_OK_AB(stat);

		/* get start time and end time and insert them into the time edges array */
		stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
		XERR_OK_AB(stat);
		startTime = propValue.value.ulongVal;
		XDEBUG_HIGH_REPORT_1(0u, "start time %d \n", startTime);

		stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
		XERR_OK_AB(stat);
		endTime = startTime + MSEC_DURATION_TO_SEC(propValue.value.ulongVal);
		XDEBUG_HIGH_REPORT_2(0u, "duration %d, end time %d \n", propValue.value.ulongVal, endTime);

		/* The time scale of the conflict should be limited to the time of the new booked event so: */

		/* - replace the start time with the new booked event start time, if its earlier */
		if (startTime < this->time_scale.startTime)
		{
			XDEBUG_HIGH_REPORT_1(0u, "earlier start time, replace %d \n", this->time_scale.startTime);
			startTime = this->time_scale.startTime;
		}

		/* - replace the end time with the new booked event end time, if it is later time */
		if (endTime > this->time_scale.endTime)
		{
			XDEBUG_HIGH_REPORT_1(0u, "later end time, replace %d \n", this->time_scale.endTime);
			endTime = this->time_scale.endTime;
		}

		/* keep the event start time in the time edges array */
		p_clashTimesArr->timeEdges[p_clashTimesArr->timeEdgeNum].job	= jobHandle;
		p_clashTimesArr->timeEdges[p_clashTimesArr->timeEdgeNum].time	= startTime;
		p_clashTimesArr->timeEdgeNum++;

		/* keep the event end time in the time edges array */
		p_clashTimesArr->timeEdges[p_clashTimesArr->timeEdgeNum].job	= jobHandle;
		p_clashTimesArr->timeEdges[p_clashTimesArr->timeEdgeNum].time	= endTime;
		p_clashTimesArr->timeEdgeNum++;

		/* check if there are more clashing events */
		stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);
	}

	XDEBUG_HIGH_REPORT_1(0u, "total edges count %d \n", p_clashTimesArr->timeEdgeNum);

	/* quick sort the array by time */
	if (p_clashTimesArr->timeEdgeNum > 0)
	{
		qsort(p_clashTimesArr->timeEdges, p_clashTimesArr->timeEdgeNum, sizeof(JOB_TIME_EDGE), CompareTimeFunc);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		debugSortedTimeAdges(p_clashTimesArr);
#endif
	}

	XDEBUG_EXIT_POINT;
	if (viewItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(viewItr);
	}
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetConflictOverlapSections(_in_ TIME_EDGE_SLOTS       *p_clashTimesArr,
										   _out_ TIME_SECTION_TABLE    *p_timeSecTable)
{
	XDEBUG_DEFINE_FUNC(ConflictSections)

	XSTATUS stat = X_OK;
	RCM_JOB			*p_job = XNULL;
	int				entry;
	int				section;
	XSHORT			jobIndex;
	XULONG			prevTime, currentTime;
	XRCM_JOB_HANDLE currentJob;

	/* start creating sections in the time section table */
	entry						= 0; /* entry to the time edge array, start from first */
	section						= -1;
	p_timeSecTable->sectionNum	= 0;
	prevTime					= ILLEGAL_TIME;

	/* initialize job num of the first section in the table */
	p_timeSecTable->clashSections[0].jobsNum = 0;

	/* while there are still more time edges slots in the array */
	while ((entry < p_clashTimesArr->timeEdgeNum) && (section < (MAX_JOBS_IN_BOOK_CONFLICT - 1)))
	{
		XDEBUG_HIGH_REPORT_1(0u, "time edge entry %d \n", entry);

		currentTime = p_clashTimesArr->timeEdges[entry].time;
		currentJob	= p_clashTimesArr->timeEdges[entry].job;

		if (currentTime == prevTime)
		{
			/* current time equalls to the previous, still in the same time section */
			XDEBUG_HIGH_REPORT_0(0u, "update last section \n");
		}
		else
		{
			/* start a new time section in the time section table */
			if (entry > 0)
			{
				/* if not the first section copy the previous section to the new one */
				stat = TST_copySection(p_timeSecTable, section, section + 1);
				XERR_OK_AB(stat);
			}

			section++;                      /* new section */
			p_timeSecTable->sectionNum++;   /* increase sections count */
			XDEBUG_HIGH_REPORT_1(0u, "new section %d \n", section);
		}

		/* search if the current event already exist in the current time section */
		jobIndex	= ILLEGAL_JOB_INDEX;
		stat		= TST_searchInSection(p_timeSecTable, section, currentJob, &jobIndex);
		XERR_OK_AB(stat);

		/* If the current event is not included yet in the section then this time slot is
		     the start time of the event - add it to current slot */
		if (jobIndex == ILLEGAL_JOB_INDEX)
		{
			XDEBUG_HIGH_REPORT_0(0u, "reached start time \n");

			stat = TST_addToSection(p_timeSecTable, section, currentJob);
			XERR_OK_AB(stat);

			/* get the job object */
			stat = JOBS_GetJobByHandle(currentJob, &p_job);
			XERR_OK_AB(stat);

			/*set the current section as the first section of this event */
			stat = JOB_SetPropNumber(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC,
									 PROP_USE_ILLEGAL,
									 (section == -1) ? ILLEGAL_TIME_SECTION : (XULONG) section);
			XERR_OK_AB(stat);
		}
		else
		{
			XDEBUG_HIGH_REPORT_0(0u, "reached end time \n");

			/* The current event already included in the section then this time slot is
			   the end time of the event - remove it from the current slot */
			stat = TST_removeFromSection(p_timeSecTable, section, jobIndex);
			XERR_OK_AB(stat);
		}

		/* check if there is another entry in the time edge list */
		prevTime = currentTime;
		entry++;
	}

	if (p_timeSecTable->sectionNum > 0)
	{
		/* remove the last section if it is empty */
		if (p_timeSecTable->clashSections[p_timeSecTable->sectionNum - 1].jobsNum == 0)
		{
			p_timeSecTable->sectionNum--;
		}
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	debugOverlapSections(p_timeSecTable);
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetEventsClashLevel(_in_ TUNER_BOOK_CONFLICT   *this,
									_in_ PROP_USE_HANDLE dataHandle,
									_out_ XBOOL               *p_isConflicted)
{
	XDEBUG_DEFINE_FUNC(SetEventsClashLevel)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job			= XNULL;
	TIME_SECTION_TABLE		*p_timeSecTable = this->p_timeSectionTable;
	OBC_READ_ITERATOR		viewItr			= XNULL;
	OBC_OBJECT_HANDLE		jobHandle;
	XUSHORT					jobLevel;
	int						numReturned;
	XBOOL					isDirty, isCancelled;
	RCM_JOB_PROPERTY_VALUE	propValue;
	int						section;
	int						firstSection, lastSection;
	int						num_of_enabled_sr = 0;
	XFRONTEND_TYPE			currentJobFrontEndType;
	int						num_of_frontend_enabled_sr	= 0;
	int						sum_of_fe_sr				= 0;
	XFRONTEND_TYPE			front_end_index;


	*p_isConflicted = XFALSE;

	/* Check how many SR's are to be allowed */
	stat = RCM_PROJ_GetNumOfSR(&num_of_enabled_sr);
	XERR_OK_AB(stat);

	/* get an iterator to run over the view */
	stat = OBC_View_GetIterator(this->obc_ref, this->p_base_view->view, &viewItr);
	XERR_OK_AB(stat);

	/* go over all conflict events by descending priority and calculate the level of each */
	stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_OK_AB(stat);

	for (front_end_index = XCABLE_FRONTEND; front_end_index < XLAST_FRONTEND; front_end_index++)
	{
		num_of_frontend_enabled_sr = 0;
		/*need to recheck xsetup to call this api whther to asser on param error*/
		stat = RCM_PROJ_GetNumOfSROnFrontendType(front_end_index, &num_of_frontend_enabled_sr);
		XERR_OK_AB(stat);
		sum_of_fe_sr += num_of_frontend_enabled_sr;
	}

	while (numReturned == 1 && !isDirty)
	{
		/* get the job object */
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_AB(stat);

		/* check if the job is marked as cancelled */
		stat = JobData_GetFlag(p_job, dataHandle, F_IS_CANCELLED, &isCancelled);
		XERR_OK_AB(stat);

		/* calculate the level only for the relevant jobs */
		if (!isCancelled)
		{
			/* get the first section in the Time sections table in which this event appears in */
			stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC, PROP_USE_ILLEGAL, &propValue);
			XERR_OK_AB(stat);
			firstSection = (propValue.value.ushortVal == ILLEGAL_TIME_SECTION) ? -1 : propValue.value.ushortVal;

			XDEBUG_HIGH_REPORT_2(0u, "check level of 0x%x, first section %d  \n", jobHandle, firstSection);
			stat = CalculateJobLevel(p_timeSecTable, jobHandle, firstSection, dataHandle, &jobLevel, &lastSection);
			XERR_OK_AB(stat);

			/* set the result level as job property */
			JobData_SetLevel(p_job, dataHandle, jobLevel);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,
								"Job 0x%x is in level %d ", jobHandle, jobLevel);
			/* now sort by level the jobs in the sections this job appears in */
			for (section = firstSection; section <= lastSection; section++)
			{
				stat = TST_sortSectionByLevel(p_timeSecTable, section, dataHandle);
				XERR_OK_AB(stat);
			}

			stat = JOB_GetFrontEndType(p_job, &currentJobFrontEndType);
			XERR_OK_AB(stat);
			/*this is to ensure the conflict to be checked here only for viasat project
			in which the below condition is true, for the rest of the projects it is
			checked through FESetEventsClashLevel*/
			if(sum_of_fe_sr != num_of_enabled_sr)
			{

				/* if the maximum tuners allowed for recording are already booked, there is a conflict */
				if (jobLevel == num_of_enabled_sr)
				{
					*p_isConflicted = XTRUE;
				}
			}
		}

		/* check if there are more events */
		stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);
	}


	XDEBUG_EXIT_POINT;
	if (viewItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(viewItr);
	}
	return stat;
}

/*SBB: change*/
PRVFUNC XSTATUS FESetEventsClashLevel(_in_ TUNER_BOOK_CONFLICT   *this,
									  _in_ PROP_USE_HANDLE dataHandle,
									  _in_ XFRONTEND_TYPE frontEndType,
									  _out_ XBOOL                 *p_isConflicted)
{
	XDEBUG_DEFINE_FUNC(FESetEventsClashLevel)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job			= XNULL;
	TIME_SECTION_TABLE		*p_timeSecTable = this->p_timeSectionTable;
	OBC_READ_ITERATOR		viewItr			= XNULL;
	OBC_OBJECT_HANDLE		jobHandle;
	XUSHORT					jobLevel;
	int						numReturned;
	XBOOL					isDirty, isCancelled;
	RCM_JOB_PROPERTY_VALUE	propValue;
	int						section;
	int						firstSection, lastSection;
	int						num_of_enabled_sr			= 0;
	int						num_of_frontend_enabled_sr	= 0;
	XFRONTEND_TYPE			currentJobFrontEndType;


	*p_isConflicted = XFALSE;

	/* Check how many SR's are to be allowed */
	stat = RCM_PROJ_GetNumOfSR(&num_of_enabled_sr);
	XERR_OK_AB(stat);

	/* get an iterator to run over the view */
	stat = OBC_View_GetIterator(this->obc_ref, this->p_base_view->view, &viewItr);
	XERR_OK_AB(stat);

	/* go over all conflict events by descending priority and calculate the level of each */
	stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_OK_AB(stat);

	while (numReturned == 1 && !isDirty)
	{
		/* get the job object */
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetFrontEndType(p_job, &currentJobFrontEndType);
		XERR_OK_AB(stat);

		/* check if the job is marked as cancelled */
		stat = JobData_GetFlag(p_job, dataHandle, F_IS_CANCELLED, &isCancelled);
		XERR_OK_AB(stat);

		/* calculate the level only for the relevant jobs */
		if ((!isCancelled))
		{
			/* get the first section in the Time sections table in which this event appears in */
			stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC, PROP_USE_ILLEGAL, &propValue);
			XERR_OK_AB(stat);
			firstSection = (propValue.value.ushortVal == ILLEGAL_TIME_SECTION) ? -1 : propValue.value.ushortVal;

			XDEBUG_HIGH_REPORT_2(0u, "check level of 0x%x, first section %d  \n", jobHandle, firstSection);
			stat = FECalculateJobLevel(p_timeSecTable, jobHandle, firstSection, dataHandle, currentJobFrontEndType, &jobLevel, &lastSection);
			XERR_OK_AB(stat);

			/* set the result level as job property */
			JobData_SetFeLevel(p_job, dataHandle, jobLevel);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,
								"Job 0x%x is in level %d ", jobHandle, jobLevel);
			/* now sort by level the jobs in the sections this job appears in */
			for (section = firstSection; section <= lastSection; section++)
			{
				stat = TST_sortSectionByLevel(p_timeSecTable, section, dataHandle);
				XERR_OK_AB(stat);
			}
			stat = RCM_PROJ_GetNumOfSROnFrontendType(currentJobFrontEndType, &num_of_frontend_enabled_sr);
			XERR_OK_AB(stat);

			if ((jobLevel == num_of_frontend_enabled_sr) && (frontEndType == currentJobFrontEndType))
			{
				*p_isConflicted = XTRUE;
			}
		}

		/* check if there are more events */
		stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);
	}


	XDEBUG_EXIT_POINT;
	if (viewItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(viewItr);
	}
	return stat;
}




/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CalculateJobLevel(_in_ TIME_SECTION_TABLE    *p_timeSecTable,
								  _in_ OBC_OBJECT_HANDLE job,
								  _in_ int firstSection,
								  _in_ PROP_USE_HANDLE dataHandle,
								  _out_ XUSHORT               *p_jobLevel,
								  _out_ int                   *p_lastSection)
{
	XDEBUG_DEFINE_FUNC(CalculateJobLevel)

	XSTATUS stat = X_OK;
	RCM_JOB *p_job = XNULL;
	int		section, jobIndex;
	XUSHORT higherEventLevel;
	XUSHORT previousLevelResult;
	XUSHORT availableLevel;
	XBOOL	sameEvent;
	XBOOL	isReleventSection, isOccupied;
	XBOOL	isCancelled;

	XDEBUG_HIGH_REPORT_1(0u, "job 0x%x \n", job);

	if (firstSection < 0 || firstSection > p_timeSecTable->sectionNum)
	{
		/* illegal section */
		XERR_RAISE(stat, X_ERROR);
	}

	/** initializations **/
	previousLevelResult = ILLEGAL_BOOKCONF_LEVEL;   /* init temp result to the maximum level */
	section				= firstSection;             /* start scaning from the first section this event appears in */
	isReleventSection	= XTRUE;                    /* scan all sections until the first section without this event */

	*p_jobLevel = 1;                                /* level is set to 1 and may be increased if the event overlaps with higher events */
	Blacklist_Init();                               /* init blacklist of levels already accupied in the sections of this event */


	/* go over all sections which are relevant for this event */
	while (section < p_timeSecTable->sectionNum && isReleventSection)
	{
		XDEBUG_HIGH_REPORT_1(0u, "section %d \n", section);

		sameEvent	= XFALSE;
		jobIndex	= 0;
		Blacklist_InitSection(); /* start a new temp levels blacklist for the current section */

		/* scan all events in the section until reaching the current event itself */
		while (!sameEvent && (jobIndex < p_timeSecTable->clashSections[section].jobsNum))
		{
			XDEBUG_HIGH_REPORT_1(0u, "job index %d \n", jobIndex);

			/* if reached self event, stop checking current section and continue in the next section */
			if (p_timeSecTable->clashSections[section].jobs[jobIndex] == job)
			{
				sameEvent = XTRUE;
				XDEBUG_HIGH_REPORT_0(0u, "reached self event \n");
			}
			else
			{
				/* compare the level of the current event to the calculated event */
				XDEBUG_HIGH_REPORT_1(0u, "compare job with 0x%x \n", p_timeSecTable->clashSections[section].jobs[jobIndex]);

				stat = JOBS_GetJobByHandle(p_timeSecTable->clashSections[section].jobs[jobIndex], &p_job);
				XERR_OK_AB(stat);

				/* check that the job is not marked as canceled (relevant at resolution check) */
				stat = JobData_GetFlag(p_job, dataHandle, F_IS_CANCELLED, &isCancelled);
				XERR_OK_AB(stat);

				if (isCancelled)
				{
					/* ignore current job since it was cancelled, check next job in section */
					XDEBUG_HIGH_REPORT_1(0u, "job 0x%x was cancelled  \n", p_timeSecTable->clashSections[section].jobs[jobIndex]);
					jobIndex++;
					continue;
				}

				/* get the event level */
				JobData_GetLevel(p_job, dataHandle, &higherEventLevel);
				XDEBUG_HIGH_REPORT_2(0u, "%d - %d \n", *p_jobLevel, higherEventLevel);

				if (higherEventLevel == *p_jobLevel)
				{
					/* current level is already taken by a higher priority event, increase level */
					(*p_jobLevel)++;
					XDEBUG_HIGH_REPORT_1(0u, "increased clash level %d\n", *p_jobLevel);
				}

				/* keep the higher level in a temp 'blacklist' to make sure it will no be re-used */
				if (higherEventLevel != ILLEGAL_BOOKCONF_LEVEL)
				{
					Blacklist_AddToSection(higherEventLevel);
				}
			}

			/* check for next event in current section */
			jobIndex++;
		} /* end of one section scanning  */

		/* check if need to continue check on the next section */
		if (sameEvent == XFALSE)
		{
			/* the event was not found in this section, stop scanning, other sections are not relevant. */
			isReleventSection = XFALSE;

			/* This section is not relevent! take the level from previous section result */
			*p_jobLevel = previousLevelResult;
			XDEBUG_HIGH_REPORT_1(0u, "event not found! prev level %d \n", previousLevelResult);
		}
		else
		{
			/* current section is relevant for the event, commit the section occupied levels */
			Blacklist_CommitSection();

			/* continue to next section */
			section++;

			/* The next section mey not include this event so keep the result of the last section */
			previousLevelResult = *p_jobLevel;
			XDEBUG_HIGH_REPORT_0(0u, "scan next section \n");
		}
	}

	/* check that the level calculated is not already occupied */
	isOccupied = Blacklist_IsBlacklisted(*p_jobLevel);
	if (isOccupied)
	{
		/* level is already accupied, find the first next available one */
		Blacklist_GetNextAvailable(*p_jobLevel, &availableLevel);
		*p_jobLevel = availableLevel;
	}

	/* return the last section which is relevant for this job */
	*p_lastSection = section - 1;

	XDEBUG_EXIT_POINT;
	if (stat != X_OK)
	{
		*p_jobLevel = ILLEGAL_BOOKCONF_LEVEL;
	}

	XDEBUG_HIGH_REPORT_0(0u, " \n");
	XDEBUG_HIGH_REPORT_1(0u, "calculated level %d \n", *p_jobLevel);
	return stat;
}

PRVFUNC XSTATUS FECalculateJobLevel(_in_ TIME_SECTION_TABLE    *p_timeSecTable,
									_in_ OBC_OBJECT_HANDLE job,
									_in_ int firstSection,
									_in_ PROP_USE_HANDLE dataHandle,
									_in_ XFRONTEND_TYPE frontEndType,
									_out_ XUSHORT               *p_jobLevel,
									_out_ int                   *p_lastSection)
{
	XDEBUG_DEFINE_FUNC(FECalculateJobLevel)

	XSTATUS stat = X_OK;
	RCM_JOB			*p_job = XNULL;
	int				section, jobIndex;
	XUSHORT			higherEventLevel;
	XUSHORT			previousLevelResult;
	XUSHORT			availableLevel;
	XBOOL			sameEvent;
	XBOOL			isReleventSection, isOccupied;
	XBOOL			isCancelled;
	XFRONTEND_TYPE	currentJobFrontEndType;

	XDEBUG_HIGH_REPORT_1(0u, "job 0x%x \n", job);

	if (firstSection < 0 || firstSection > p_timeSecTable->sectionNum)
	{
		/* illegal section */
		XERR_RAISE(stat, X_ERROR);
	}

	/** initializations **/
	previousLevelResult = ILLEGAL_BOOKCONF_LEVEL;   /* init temp result to the maximum level */
	section				= firstSection;             /* start scaning from the first section this event appears in */
	isReleventSection	= XTRUE;                    /* scan all sections until the first section without this event */

	*p_jobLevel = 1;                                /* level is set to 1 and may be increased if the event overlaps with higher events */
	Blacklist_Init();                               /* init blacklist of levels already accupied in the sections of this event */


	/* go over all sections which are relevant for this event */
	while (section < p_timeSecTable->sectionNum && isReleventSection)
	{
		XDEBUG_HIGH_REPORT_1(0u, "section %d \n", section);

		sameEvent	= XFALSE;
		jobIndex	= 0;
		Blacklist_InitSection(); /* start a new temp levels blacklist for the current section */

		/* scan all events in the section until reaching the current event itself */
		while (!sameEvent && (jobIndex < p_timeSecTable->clashSections[section].jobsNum))
		{
			XDEBUG_HIGH_REPORT_1(0u, "job index %d \n", jobIndex);

			/* if reached self event, stop checking current section and continue in the next section */
			if (p_timeSecTable->clashSections[section].jobs[jobIndex] == job)
			{
				sameEvent = XTRUE;
				XDEBUG_HIGH_REPORT_0(0u, "reached self event \n");
			}
			else
			{
				/* compare the level of the current event to the calculated event */
				XDEBUG_HIGH_REPORT_1(0u, "compare job with 0x%x \n", p_timeSecTable->clashSections[section].jobs[jobIndex]);

				stat = JOBS_GetJobByHandle(p_timeSecTable->clashSections[section].jobs[jobIndex], &p_job);
				XERR_OK_AB(stat);

				/*SBB: change*/
				stat = JOB_GetFrontEndType(p_job, &currentJobFrontEndType);
				XERR_OK_AB(stat);
				if (currentJobFrontEndType != frontEndType)
				{
					jobIndex++;
					continue;
				}

				/* check that the job is not marked as canceled (relevant at resolution check) */
				stat = JobData_GetFlag(p_job, dataHandle, F_IS_CANCELLED, &isCancelled);
				XERR_OK_AB(stat);

				if (isCancelled)
				{
					/* ignore current job since it was cancelled, check next job in section */
					XDEBUG_HIGH_REPORT_1(0u, "job 0x%x was cancelled  \n", p_timeSecTable->clashSections[section].jobs[jobIndex]);
					jobIndex++;
					continue;
				}

				/* get the event level */
				JobData_GetFeLevel(p_job, dataHandle, &higherEventLevel);
				XDEBUG_HIGH_REPORT_2(0u, "%d - %d \n", *p_jobLevel, higherEventLevel);

				if (higherEventLevel == *p_jobLevel)
				{
					/* current level is already taken by a higher priority event, increase level */
					(*p_jobLevel)++;
					XDEBUG_HIGH_REPORT_1(0u, "increased clash level %d\n", *p_jobLevel);
				}

				/* keep the higher level in a temp 'blacklist' to make sure it will no be re-used */
				if (higherEventLevel != ILLEGAL_BOOKCONF_LEVEL)
				{
					Blacklist_AddToSection(higherEventLevel);
				}
			}

			/* check for next event in current section */
			jobIndex++;
		} /* end of one section scanning  */

		/* check if need to continue check on the next section */
		if (sameEvent == XFALSE)
		{
			/* the event was not found in this section, stop scanning, other sections are not relevant. */
			isReleventSection = XFALSE;

			/* This section is not relevent! take the level from previous section result */
			*p_jobLevel = previousLevelResult;
			XDEBUG_HIGH_REPORT_1(0u, "event not found! prev level %d \n", previousLevelResult);
		}
		else
		{
			/* current section is relevant for the event, commit the section occupied levels */
			Blacklist_CommitSection();

			/* continue to next section */
			section++;

			/* The next section mey not include this event so keep the result of the last section */
			previousLevelResult = *p_jobLevel;
			XDEBUG_HIGH_REPORT_0(0u, "scan next section \n");
		}
	}

	/* check that the level calculated is not already occupied */
	isOccupied = Blacklist_IsBlacklisted(*p_jobLevel);
	if (isOccupied)
	{
		/* level is already accupied, find the first next available one */
		Blacklist_GetNextAvailable(*p_jobLevel, &availableLevel);
		*p_jobLevel = availableLevel;
	}

	/* return the last section which is relevant for this job */
	*p_lastSection = section - 1;

	XDEBUG_EXIT_POINT;
	if (stat != X_OK)
	{
		*p_jobLevel = ILLEGAL_BOOKCONF_LEVEL;
	}

	XDEBUG_HIGH_REPORT_0(0u, " \n");
	XDEBUG_HIGH_REPORT_1(0u, "calculated level %d \n", *p_jobLevel);
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FreezeCurrentDisplay(_in_ TUNER_BOOK_CONFLICT  *this)
{
	XDEBUG_DEFINE_FUNC(FreezeCurrentDisplay)

	XSTATUS stat = X_OK;
	RCM_JOB				*p_job	= XNULL;
	OBC_READ_ITERATOR	viewItr = XNULL;
	OBC_OBJECT_HANDLE	jobHandle;
	int					numReturned;
	XBOOL				isDirty;
	XUSHORT				jobLevel;
	int					num_of_enabled_sr = 0;
	/* go over the current view and mark current events in the advanced resolution display levels */
	stat = OBC_View_GetIterator(this->obc_ref, this->p_base_view->view, &viewItr);
	XERR_OK_AB(stat);

	stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_OK_AB(stat);

	while (numReturned == 1 && !isDirty)
	{
		/* get the job object */
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_AB(stat);

		stat = JobData_GetLevel(p_job, this->jobDataHandle, &jobLevel);
		XERR_OK_AB(stat);

		/* Check how many SR's are to be allowed */
		stat = RCM_PROJ_GetNumOfSR(&num_of_enabled_sr);
		XERR_GO(stat == 0);

		if ((jobLevel <= num_of_enabled_sr) || (FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_UNIFIED_RCM)))
		{
			stat = JobData_SetFlag(p_job, this->jobDataHandle, F_IS_WHITELISTED, XTRUE);
			XERR_OK_AB(stat);
		}

		/* check for next event */
		stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	if (viewItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(viewItr);
	}
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PrepareAdvancedDisplay(_in_ TUNER_BOOK_CONFLICT *this)
{
	XDEBUG_DEFINE_FUNC(PrepareAdvancedDisplay)

	XSTATUS stat = X_OK;
	OBC_READ_ITERATOR	viewItr = XNULL;
	int					numReturned;
	XBOOL				isDirty;
	OBC_OBJECT_HANDLE	jobHandle;

	/* get an iterator to run over the view */
	stat = OBC_View_GetIterator(this->obc_ref, this->p_base_view->view, &viewItr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_GO(stat == X_OK);

	/* go over all conflict events and check for events that are in the conflict scope but should not be
	 * displayed in the advanced display because:
	   - No events clash with it
	   - The events which clash with it are of level worse than 2, i.e they are not displayed */

	while (numReturned == 1 && !isDirty)
	{
		stat = MarkJobDisplayClash(
			jobHandle, this->jobDataHandle, this);
		XERR_OK_GO(stat);


		/* check if there are more events */
		stat = OBC_Iterator_GetNext(viewItr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	if (viewItr != XNULL)
	{
		stat = OBC_View_ReleaseIterator(viewItr);
	}
	return stat;
}
#if 0
/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MarkJobNotInClash(_in_ XRCM_JOB_HANDLE jobHandle,
								  _in_ PROP_USE_HANDLE dataHandle,
								  _in_ TUNER_BOOK_CONFLICT    *this)
{
	XDEBUG_DEFINE_FUNC(MarkJobNotInClash)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job		= XNULL;
	RCM_JOB					*p_otherJob = XNULL;
	XFRONTEND_TYPE			other_frontend_type;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XSHORT					jobIndex;
	int						section;
	XBOOL					isSectionRelevant;
	TIME_SECTION_TABLE		*p_timeSecTable		= this->p_timeSectionTable;
	XBOOL					noDisplayedClash	= XFALSE;
	XFRONTEND_TYPE			job_fe_type;
	int						num_of_sr_in_fe[XLAST_FRONTEND];
	int						num_of_sr;
	int						i = 0;
	XULONG					num_of_booked_sr_in_fe[XLAST_FRONTEND];
	XULONG					num_of_booked_event;

	stat = RCM_PROJ_GetNumOfSR(&num_of_sr);
	XERR_OK_AB(stat);

	for (; i < XLAST_FRONTEND; i++)
		stat = RCM_PROJ_GetNumOfSROnFrontendType((XFRONTEND_TYPE) i, &num_of_sr_in_fe[i]);

	/* get the job object */
	stat = JOBS_GetJobByHandle(jobHandle, &p_job);
	XERR_OK_AB(stat);

	stat = JobData_GetFlag(p_job, dataHandle, F_ADVANCED_NO_CLASH,
						   &noDisplayedClash);
	XERR_OK_AB(stat);

	stat = JOB_GetFrontEndType(p_job, &job_fe_type);
	XERR_OK_AB(stat);

	/* If this job's fe type is same as initiating job's fe or there is no display clash then return */
	if (noDisplayedClash || (job_fe_type == this->initiatingJob_frontendType))
		return X_OK;

	/* get the first section in the Time sections table in which this event appears in */
	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	section = (propValue.value.ushortVal == ILLEGAL_TIME_SECTION) ? -1 : propValue.value.ushortVal;

	isSectionRelevant = XTRUE;

	while (section < p_timeSecTable->sectionNum && isSectionRelevant)
	{
		/* initialise to default values */
		memset(num_of_booked_sr_in_fe, 0, sizeof(num_of_booked_sr_in_fe));
		num_of_booked_event = 0;

		/* find whether the event is present in the current section */
		stat = TST_searchInSection(p_timeSecTable, section, jobHandle, &jobIndex);

		if (jobIndex == ILLEGAL_JOB_INDEX)
		{
			isSectionRelevant = XFALSE;
		}
		else
		{
			jobIndex = 0;
			while ((jobIndex) < p_timeSecTable->clashSections[section].jobsNum)
			{
				stat = JOBS_GetJobByHandle(p_timeSecTable->clashSections[section].jobs[jobIndex], &p_otherJob);
				XERR_OK_AB(stat);
				/* get the fe type of the job */
				stat = JOB_GetFrontEndType(p_otherJob, &other_frontend_type);
				XERR_OK_AB(stat);
				/* increment the count to indicate the booked job count */
				++num_of_booked_sr_in_fe[other_frontend_type];
				++num_of_booked_event;

				/* get the next job object */
				jobIndex++;
			}

			/* Check if the booked event fails sr rule in it's fe type */
			if (num_of_booked_sr_in_fe[this->initiatingJob_frontendType] + 1 > \
				num_of_sr_in_fe[this->initiatingJob_frontendType])
			{
				/* then it is mandatory to add all the booking of the fe type to resolution list */
				/* decrease the number of booked events so that booked event will be used to check the total sr booked */
				num_of_booked_event -= num_of_booked_sr_in_fe[this->initiatingJob_frontendType];
			}

			/* if total sr rule is failing then this event can't be filtered out */
			if (num_of_booked_event + 1 > num_of_sr)
				return X_OK;

			section++;
		}
	}

	/* If reached here the event has no clashes with other displayed events,
	 * mark it as 'advanced display filtered out' */
	stat = JobData_SetFlag(p_job, dataHandle, F_ADVANCED_NO_CLASH, XTRUE);
	XERR_OK_AB(stat);


	XDEBUG_EXIT_POINT;
	return stat;
}
#endif

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MarkJobDisplayClash(_in_ XRCM_JOB_HANDLE jobHandle,
									_in_ PROP_USE_HANDLE dataHandle,
									_in_ TUNER_BOOK_CONFLICT    *this)
{
	XDEBUG_DEFINE_FUNC(MarkJobDisplayClash)

	XSTATUS stat = X_OK;
	RCM_JOB			*p_job = XNULL;
	int				max_sr						= 0;
	int				init_job_max_fe_sr			= 0;
	int				num_of_frontend_enabled_sr	= 0;
	int				sum_of_fe_sr				= 0;
	XFRONTEND_TYPE	currentJobFEType;
	XBOOL			mark_job_for_no_clash = XTRUE;
	XFRONTEND_TYPE	front_end_index;

	/* get the job object */
	stat = JOBS_GetJobByHandle(jobHandle, &p_job);
	XERR_OK_AB(stat);


	stat = RCM_PROJ_GetNumOfSR(&max_sr);
	XERR_GO(stat == 0);

	stat = JOB_GetFrontEndType(p_job, &currentJobFEType);
	XERR_OK_AB(stat);

	stat = RCM_PROJ_GetNumOfSROnFrontendType(this->initiatingJob_frontendType, &init_job_max_fe_sr);
	XERR_OK_AB(stat);

	XERR_OK_AB(stat);

	for (front_end_index = XCABLE_FRONTEND; front_end_index < XLAST_FRONTEND; front_end_index++)
	{
		num_of_frontend_enabled_sr = 0;
		/*need to recheck xsetup to call this api whther to asser on param error*/
		stat = RCM_PROJ_GetNumOfSROnFrontendType(front_end_index, &num_of_frontend_enabled_sr);
		XERR_OK_AB(stat);
		sum_of_fe_sr += num_of_frontend_enabled_sr;
	}

	if (sum_of_fe_sr == max_sr)
	{
		if (this->initiatingJob_frontendType == currentJobFEType)
		{
			stat = CheckJobForFeLevelClash(jobHandle, dataHandle, this, &mark_job_for_no_clash, currentJobFEType);
			XERR_OK_AB(stat);
		}
	}
	else if (init_job_max_fe_sr < max_sr)
	{
		stat = CheckJobForFeLevelClash(jobHandle, dataHandle, this, &mark_job_for_no_clash, currentJobFEType);
		XERR_OK_AB(stat);
		/*jobs of type init job fe type, check fe level clash for the same fe type of jobs*/
		/*for other jobs check for max sr level clash of hte same fe type*/
	}
	else
	{
		stat = CheckJobForMaxSrLevelClash(jobHandle, dataHandle, this, &mark_job_for_no_clash);
		XERR_OK_AB(stat);
		/*check for max sr level clash for all the jobs*/
	}

	if (mark_job_for_no_clash)
	{
		stat = JobData_SetFlag(p_job, dataHandle, F_ADVANCED_NO_CLASH, XTRUE);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS CheckJobForFeLevelClash(_in_ XRCM_JOB_HANDLE jobHandle,
										_in_ PROP_USE_HANDLE dataHandle,
										_in_ TUNER_BOOK_CONFLICT    *this,
										_out_ XBOOL                *mark_job_for_no_clash,
										_in_ XFRONTEND_TYPE jobFETypeToCheck)
{
	XDEBUG_DEFINE_FUNC(CheckJobForFeLevelClash)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job		= XNULL;
	RCM_JOB					*p_otherJob = XNULL;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XUSHORT					FEjobLevel;
	XSHORT					jobIndex;
	int						section;
	XBOOL					isSectionRelevant;
	int						max_fe_sr			= 0;
	TIME_SECTION_TABLE		*p_timeSecTable		= this->p_timeSectionTable;
	XFRONTEND_TYPE			thisJobFEType;
	XFRONTEND_TYPE			currentJobFEType;


	/* get the job object */
	stat = JOBS_GetJobByHandle(jobHandle, &p_job);
	XERR_OK_AB(stat);

	/* get the FE job level */
	stat = JobData_GetFeLevel(p_job, dataHandle, &FEjobLevel);
	XERR_OK_AB(stat);


	stat = JOB_GetFrontEndType(p_job, &thisJobFEType);
	XERR_OK_AB(stat);

	stat = RCM_PROJ_GetNumOfSROnFrontendType(thisJobFEType, &max_fe_sr);
	XERR_OK_AB(stat);

	if (FEjobLevel >= max_fe_sr)
	{
		*mark_job_for_no_clash = XFALSE;
		return X_OK;
	}

	/* get the first section in the Time sections table in which this event appears in */
	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	section = (propValue.value.ushortVal == ILLEGAL_TIME_SECTION) ? -1 : propValue.value.ushortVal;

	isSectionRelevant = XTRUE;

	while (section < p_timeSecTable->sectionNum && isSectionRelevant)
	{
		/* get the event position in the current section */
		stat = TST_searchInSection(p_timeSecTable, section, jobHandle, &jobIndex);

		if (jobIndex == ILLEGAL_JOB_INDEX)
		{
			isSectionRelevant = XFALSE;
		}
		else
		{
			/* check for lower level events that will be displayed in the advanced screen */
			XDEBUG_HIGH_REPORT_3(0u, "found event 0x%x in section %d, index %d\n", jobHandle, section, jobIndex);

			while ((jobIndex + 1) < p_timeSecTable->clashSections[section].jobsNum)
			{
				/* get the next job object */
				jobIndex++;

				stat = JOBS_GetJobByHandle(p_timeSecTable->clashSections[section].jobs[jobIndex], &p_otherJob);
				XERR_OK_AB(stat);

				stat = JOB_GetFrontEndType(p_otherJob, &currentJobFEType);
				XERR_OK_AB(stat);
				if (currentJobFEType != jobFETypeToCheck)
				{
					continue;
				}

				/* get the FE job level */
				stat = JobData_GetFeLevel(p_otherJob, dataHandle, &FEjobLevel);
				XERR_GO(stat == 0);
				/*return if it violates the below condition, so that the passed
				   job should be job for the display clash*/
				if (FEjobLevel >= max_fe_sr)
				{
					XDEBUG_LOW_REPORT_1(0u, "found display clash with event 0x%x \n", p_timeSecTable->clashSections[section].jobs[jobIndex]);
					*mark_job_for_no_clash = XFALSE;
					return X_OK;
				}
			}
		}
		section++;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}
PRVFUNC XSTATUS CheckJobForMaxSrLevelClash(_in_ XRCM_JOB_HANDLE thisJobHandle,
										   _in_ PROP_USE_HANDLE dataHandle,
										   _in_ TUNER_BOOK_CONFLICT    *this,
										   XBOOL                *mark_job_for_no_clash)
{
	XDEBUG_DEFINE_FUNC(CheckJobForMaxSrLevelClash)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job		= XNULL;
	RCM_JOB					*p_otherJob = XNULL;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XUSHORT					jobLevel;
	XSHORT					jobIndex;
	int						section;
	XBOOL					isSectionRelevant;
	int						max_sr			= 0;
	TIME_SECTION_TABLE		*p_timeSecTable = this->p_timeSectionTable;
	
	/* get the job object */
	stat = JOBS_GetJobByHandle(thisJobHandle, &p_job);
	XERR_OK_AB(stat);

	/* get the job level */
	stat = JobData_GetLevel(p_job, dataHandle, &jobLevel);
	XERR_GO(stat == 0);

	stat = RCM_PROJ_GetNumOfSR(&max_sr);
	XERR_GO(stat == 0);

	if (jobLevel >= max_sr)
	{
		*mark_job_for_no_clash = XFALSE;
		return X_OK;
	}


	/* get the first section in the Time sections table in which this event appears in */
	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_FIRST_SEC, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	section = (propValue.value.ushortVal == ILLEGAL_TIME_SECTION) ? -1 : propValue.value.ushortVal;

	isSectionRelevant = XTRUE;
	/*the aim is to check if the job violates the maxsr rule and the job should be present in the
	   section where all jobs are of same front end type*/
	while (section < p_timeSecTable->sectionNum && isSectionRelevant)
	{
		/* get the event position in the current section */
		stat = TST_searchInSection(p_timeSecTable, section, thisJobHandle, &jobIndex);

		if (jobIndex == ILLEGAL_JOB_INDEX)
		{
			isSectionRelevant = XFALSE;
		}
		else
		{
			/* check for lower level events that will be displayed in the advanced screen */
			XDEBUG_HIGH_REPORT_3(0u, "found event 0x%x in section %d, index %d\n", thisJobHandle, section, jobIndex);

			while (jobIndex < p_timeSecTable->clashSections[section].jobsNum)
			{
				jobIndex++;

				stat = JOBS_GetJobByHandle(p_timeSecTable->clashSections[section].jobs[jobIndex], &p_otherJob);
				XERR_OK_AB(stat);

				/* get the job level */
				stat = JobData_GetLevel(p_otherJob, dataHandle, &jobLevel);
				XERR_OK_AB(stat);

				/*return , it violates the maxsr rule*/
				if (jobLevel >= max_sr)
				{
					*mark_job_for_no_clash = XFALSE;
					return X_OK;
				}
			}
		}
		section++;
	}
	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Mark cancelled events and check if the conflict will be resolved.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TestResolution(_in_ TUNER_BOOK_CONFLICT    *this,
							   _in_ RESOLUTION             *p_resolution,
							   _in_ PROP_USE_HANDLE dataHandle,
							   _out_ XBOOL                  *p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(TestResolution)

	XSTATUS stat = X_OK;
	RCM_JOB			*p_job = XNULL;
	XBOOL			conflictExist;
	int				i;
	XFRONTEND_TYPE	frontEndType;

	/* initialize the temp section in all the job view, required for calculating the levels */
	stat = CleanJobPropData(this, dataHandle, XTRUE, XTRUE);
	XERR_OK_AB(stat);

	/* for each job in the update resolution list mark the suggested job as cancelled
	 * in a temporary sketch data section */
	for (i = 0; i < p_resolution->num_items; i++)
	{
		/* Get job object */
		stat = JOBS_GetJobByHandle(p_resolution->jobs_info_arr[i].job, &p_job);
		XERR_OK_AB(stat);

		stat = JobData_SetFlag(p_job, dataHandle, F_IS_CANCELLED, XTRUE);
		XERR_OK_AB(stat);
	}

	/* check there is no conflict with the resolution */
	stat = SetEventsClashLevel(this, dataHandle, &conflictExist);
	XERR_OK_AB(stat);

	*p_is_resolved = CAST2BOOL(XFALSE == conflictExist);
	/*SBB: change*/
	for (frontEndType = XCABLE_FRONTEND; frontEndType < XLAST_FRONTEND; frontEndType++)
	{
		if (this->initiatingJob_frontendType == frontEndType)
		{
			stat = FESetEventsClashLevel(this, dataHandle, frontEndType, &conflictExist);
			XERR_OK_AB(stat);
			if (*p_is_resolved == XTRUE && conflictExist == XTRUE)
			{
				*p_is_resolved = CAST2BOOL(XFALSE == conflictExist);
			}
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
        \Description: Updates F_IS_CANCELLED flag of given job in case the
                cancellation of given job is required in order to resolve the conflict.
        \Parameters:
                - [in, out] this - conflict reference
                - [in] dataHandle - handle of private data for testing the deletion
                        necessity
                - [in] p_instruction - reference to the instruction dictates the job's
                        cancellation
                - [in] conflictResolved - Indicator whether the conflict is resolved or
                        not. If it is resolved it may be either by external reasons or as
                        result of current resolution. The implications of this field are
                        described below. This parameter may be XFALSE only if the EPG
                        committing this
        \Returns: X_OK if successful or other value if error

        In general, the state of the conflict is frozen upon construction and
        should not be changed as result of time changes, remote bookings etc.
        However if there is more than one EPG involved, changes deriving from users
        should be handled. In this case a double check is made to ensure the
        deletion is really necessary.

        If the necessity of cancellation is checked it is affected by conflict's
        state. If the conflict is resolved (by this resolution or external reasons)
        then only jobs that are needed to be canceled are canceled. However, if
        conflict is not resolved then only completely unneeded cancellations are
        reversed.

\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TryCancelJob(
	_in_ TUNER_BOOK_CONFLICT                             *this,
	_in_ PROP_USE_HANDLE dataHandle,
	_in_ SESSION_RESOLUTION_INSTRUCTION  *p_instruction,
	_in_ XBOOL conflictResolved)
{
	XDEBUG_DEFINE_FUNC(TryCancelJob)

	XSTATUS stat = X_OK;
	RCM_JOB			*p_job				= XNULL;
	XBOOL			conflictRaised		= XFALSE;
	XBOOL			noDisplayedClash	= XFALSE;
	XBOOL			isCancelRequired	= XFALSE;
	XBOOL			conflictExist;
	XFRONTEND_TYPE	frontEndType;

	/* Get the job object */
	stat = JOBS_GetJobByHandle(p_instruction->job, &p_job);
	XERR_OK_GO(stat);

	if (XTRUE == FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_SINGLE_EPG))
	{
		/* in single EPG systems no updates are expected, therefore cancel is
		   always required */
		isCancelRequired = XTRUE;
	}
	else
	{
		if (conflictResolved)
		{
			/* if the full resolution resolves the conflict, set the job as not
			   canceled and check if the conflict is re-raised or not */

			stat = JobData_SetFlag(p_job, dataHandle, F_IS_CANCELLED, XFALSE);
			XERR_OK_AB(stat);

			stat = SetEventsClashLevel(this, dataHandle, &conflictRaised);
			XERR_OK_AB(stat);

			for (frontEndType = XCABLE_FRONTEND; frontEndType < XLAST_FRONTEND; frontEndType++)
			{
				if (this->initiatingJob_frontendType == frontEndType)
				{
					conflictExist	= XFALSE;
					stat			= FESetEventsClashLevel(this, dataHandle, frontEndType, &conflictExist);
					XERR_OK_AB(stat);
					if (conflictRaised == XFALSE && conflictExist == XTRUE)
					{
						conflictRaised = XTRUE;
					}
				}
			}

			if (conflictRaised)
			{
				isCancelRequired = XTRUE;
			}
		}
		else
		{
			/* If the resolution does not resolve the conflict but committed
			   anyway, ignore the job's cancellation if job is not really
			   clashed. Such a job should not be returned in any query, but
			   it may happen if it was clashed in the beginning of the conflict
			   but an action derived from the other EPG caused it to be
			   completely irrelevant for the conflict. */

			stat = MarkJobDisplayClash(
				p_instruction->job, dataHandle, this);
			XERR_OK_AB(stat);

			stat = JobData_GetFlag(p_job, dataHandle, F_ADVANCED_NO_CLASH,
								   &noDisplayedClash);
			XERR_OK_AB(stat);

			if (noDisplayedClash)
			{
				isCancelRequired = XFALSE;
			}
		}
	}

	/* cancel job only if required */
	if (isCancelRequired)
	{
		/* for checking other jobs, restore the job status as canceled */
		stat = JobData_SetFlag(p_job, dataHandle, F_IS_CANCELLED, XTRUE);
		XERR_OK_AB(stat);

		/* set the job as canceled since actual cancel is asynchronous */
		stat = JobData_SetFlag(p_job, this->jobDataHandle, F_IS_CANCELLED, XTRUE);
		XERR_OK_AB(stat);

		/* set RM resolution */
		stat = CommitCancelJob(this, p_job, p_instruction->job);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Prepare RM cancel instruction and mark the job as canceled.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CommitCancelJob(
	_in_ TUNER_BOOK_CONFLICT         *this,
	_in_ RCM_JOB                     *p_job,
	_in_ XRCM_JOB_HANDLE job_handle)
{
	XDEBUG_DEFINE_FUNC(CommitCancelJob)

	XSTATUS stat = X_OK;
	XBOOL							isRecording;
	XBOOL							isStored;
	RM_COMMIT_RESOLUTION_JOB_INFO	commitInfo;
	E_INTERNAL_REC                  internal_rec_state;
	RCM_JOB_PROPERTY_VALUE          prop_value;

	RCM_JOB_FAIL_REASON		fail_reason = E_RCM_JOB_FAIL_REASON_TUNER_BOOK_CONFLICT_USER_CANCELLED;


	/* Indicates whether the instruction is valid. */
	XBOOL is_valid = XFALSE;

	/* Check if recording already started */
	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_ACTIVE, PROP_USE_ILLEGAL, &isRecording);
	XERR_OK_AB(stat);

#ifdef XTVSER_FEATURE_CSER_ENABLE
	{
		RCM_JOB_PROPERTY_VALUE	prop_val;

		stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0 )
		{
			fail_reason = E_RCM_JOB_FAIL_REASON_TBC_USER_CANCELLED_WITH_CSER;
		}
	}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

	/* if future program delete the program */
	if (!isRecording)
	{
		/* ensuring that the initianting job is not in the resoution for newly added jobs */
		XERR_AB(job_handle != this->initiating_job);

		/* If job has already stored then it should not be deleted,
		   because its deletion is not required.
		   Example of this situation:
		   Rec1 and Rec2 are active BG recordings.
		   User1 books Rec3 (Gets conflict OSD suggesting to stop Rec1)
		   User2 books Rec4 (Gets conflict OSD suggesting to stop Rec1)
		   User1 presses "Select" - Rec3 begins. Rec1 changes to partrec.
		   User2 presses "Select" - Rec1 is deleted (!!).
		   Retest pops up another OSD suggesting to stop Rec3. */

		stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_STORED, PROP_USE_ILLEGAL, &isStored);
		XERR_OK_AB(stat);

		/* If the job is STORED, ignore only if internal record status is NOT TO_RECORD.
		   This is to avoid problem when a STORED event is booked by user again for recording
		   and genuinely participating in Booking conflict. This needs to be set to RECORDED state
		   so that wont continue to cause conflict.*/
		stat = JOB_GetProp(p_job, E_REC_PROP_INTERNAL_RECORD_STATUS, PROP_USE_ILLEGAL, &prop_value);
		XERR_OK_AB(stat);
		internal_rec_state = (E_INTERNAL_REC)prop_value.value.ulongVal;

		if (isStored == XTRUE && internal_rec_state != E_INTERNAL_REC_TO_RECORD)
		{
			/* Nothing to commit */
			is_valid = XFALSE;
			XDEBUG_LOW_REPORT_1(0U, "Ignoring cancellation of job handle %d", job_handle);
		}         /* Job is stored */
		else
		{
			XDEBUG_LOW_REPORT_2(0U, "Send stop instruction job[0x%lx], reason[%d]", job_handle, fail_reason);
			/* delete the program from catalog */
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
				job_handle,
				fail_reason,
				&this->initiating_job,
				1,
				E_RCM_CONFLICT_TYPE_TUNER_BOOKING, &commitInfo,
				&is_valid);
			XDEBUG_ASSERT(is_valid == XTRUE);
			XERR_OK_AB(stat);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0U, "Send stop instruction job[0x%lx], reason[%d]", job_handle, fail_reason);

		/* if currently recording program - stop recording but don't delete, to allow future resume */
		stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
			job_handle,
			fail_reason,
			&this->initiating_job, 1,
			E_RCM_CONFLICT_TYPE_TUNER_BOOKING, &commitInfo,
			&is_valid);
		XDEBUG_ASSERT(is_valid == XTRUE);
		XERR_OK_AB(stat);
	}

	if (is_valid == XTRUE)
	{
		stat = RM_CommitResolution(&commitInfo);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC int CompareTimeFunc(_in_ const void *element1,
							_in_ const void *element2)
{
	const JOB_TIME_EDGE *p_timeEdge1	= (JOB_TIME_EDGE *) element1;
	const JOB_TIME_EDGE *p_timeEdge2	= (JOB_TIME_EDGE *) element2;

	/* return positive number if the left time is bigger than the right */
	if (p_timeEdge1->time > p_timeEdge2->time)
	{
		return 1;
	}

	/* return negetive number if the right time is bigger than the left */
	if (p_timeEdge1->time < p_timeEdge2->time)
	{
		return -1;
	}

	/* if the two time values are equal return 0 */
	return 0;
}

/*---------------------------------------------------------------------------*\
\*---------------------------------------------------------------------------*/
PRVFUNC int CompareResolutionPriorityFunc(_in_ const void *element1,
										  _in_ const void *element2)
{
	XDEBUG_DEFINE_FUNC(CompareResolutionPriorityFunc)

	XSTATUS stat = X_OK;
	int								result	= 0;
	RCM_JOB							*p_job1 = XNULL;
	RCM_JOB							*p_job2 = XNULL;
	XRCM_JOB_HANDLE					jobHandle1;
	XRCM_JOB_HANDLE					jobHandle2;

	SESSION_RESOLUTION_INSTRUCTION	*p_instruct1	= (SESSION_RESOLUTION_INSTRUCTION *) element1;
	SESSION_RESOLUTION_INSTRUCTION	*p_instruct2	= (SESSION_RESOLUTION_INSTRUCTION *) element2;

	jobHandle1	= p_instruct1->job;
	jobHandle2	= p_instruct2->job;

	/* get the two job objects */
	stat = JOBS_GetJobByHandle(jobHandle1, &p_job1);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobByHandle(jobHandle2, &p_job2);
	XERR_OK_AB(stat);

	/* Project depended policy */
	stat = CP_CompareJobs(p_job1, p_job2, E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_PRIORITY, &result);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return result;
}


/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC int CompareLevelFunc(_in_ const void *element1,
							 _in_ const void *element2)
{
	XDEBUG_DEFINE_FUNC(CompareLevelFunc)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job1 = XNULL;
	RCM_JOB					*p_job2 = XNULL;
	XUSHORT					level_1 = 0, level_2 = 0;

	const XRCM_JOB_HANDLE	*p_jobHandle1	= (XRCM_JOB_HANDLE *) element1;
	const XRCM_JOB_HANDLE	*p_jobHandle2	= (XRCM_JOB_HANDLE *) element2;

	/* get the two job objects */
	stat = JOBS_GetJobByHandle(*p_jobHandle1, &p_job1);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobByHandle(*p_jobHandle2, &p_job2);
	XERR_OK_AB(stat);

	/* Get the level of each job. */
	/* TBD: get the current relevant level in a normal way instead of by a static var */
	stat = JobData_GetLevel(p_job1, currentLevelHandle, &level_1);
	XERR_OK_AB(stat);

	stat = JobData_GetLevel(p_job2, currentLevelHandle, &level_2);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return(level_1 - level_2);
}

/*---------------------------------------------------------------------------*\
   \Description: The conflict view filter. Used from obc_specific_views
\*---------------------------------------------------------------------------*/
PUBFUNC XBOOL TUNER_BOOK_Filter(_in_ OBC_OBJECT obj,
								_in_ void                *p_data)
{
	XDEBUG_DEFINE_FUNC(TUNER_BOOK_Filter)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job = (RCM_JOB *) obj;
	RCM_JOB					*p_initiating_job;
	XBOOL					result		= XFALSE;
	RCM_JOB_TYPE			job_type	= E_RCM_JOB_TYPE_UNDEF;
	BOOK_CONF_BUILD_DATA	*p_buildData;

	if (p_data == XNULL)
	{
		return XFALSE;
	}

	p_buildData = (BOOK_CONF_BUILD_DATA *) p_data;

	/* check that the initiating job is still valid, otherwise no use to filter the view */
	if (p_buildData->initiating_job != XRCM_JOB_HANDLE_ILLEGAL)
	{
		stat = JOBS_GetJobByHandle(p_buildData->initiating_job, &p_initiating_job);
		if (stat != X_OK)
		{
			return XFALSE;
		}
	}

	/* Filter out non- recording events (used to be done inside conflict policy
	   filter, now is filtered before due to FW2 property access changes) */
	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type != E_RCM_JOB_TYPE_RECORDING)
	{
		return XFALSE;
	}

	p_buildData->whitelisted	= XTRUE;
	p_buildData->isCancelled	= XFALSE;

	if (p_buildData->mode == E_REFRESH_MODE_RETEST)
	{
		stat = JobData_GetFlag(p_job, p_buildData->dataHandle, F_IS_WHITELISTED, &p_buildData->whitelisted);
		XERR_OK_AB(stat);

		stat = JobData_GetFlag(p_job, p_buildData->dataHandle, F_IS_CANCELLED, &p_buildData->isCancelled);
		XERR_OK_AB(stat);
	}


	stat = CP_FilterJob(p_job, p_data, E_CP_FILTERING_TYPE_TUNER_BOOK, &result);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return result;
}

/*---------------------------------------------------------------------------*\
   \Description: Filters jobs which should not be included in the basic/advanced
                resolve suggestion queries.
   This function is called by the conflict query when iterting over the jobs
   in the conflict view (QUERY_GetNextJobs, QUERY_GetPrevJobs)
\*---------------------------------------------------------------------------*/
PRVFUNC XBOOL FilterResolveFunc(_in_ XRCM_JOB_HANDLE jobHandle,
								_in_ void               *p_data)
{
	XDEBUG_DEFINE_FUNC(FilterResolveSuggestion)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job			= XNULL;
	BOOK_QUERY_FILTER_DATA	*p_filterData	= (BOOK_QUERY_FILTER_DATA *) p_data;
	BOOK_RESOLVE_DATA		resolveData;
	XUSHORT					jobLevel		= 0;
	XBOOL					isOutOfClash	= XFALSE;
	XBOOL					result			= XFALSE;

	stat = JOBS_GetJobByHandle(jobHandle, &p_job);
	XERR_OK_AB(stat);

	stat = JobData_GetLevel(p_job, (XUSHORT) p_filterData->data_handle, &jobLevel);
	XERR_OK_AB(stat);

	stat = JobData_GetFlag(p_job, p_filterData->data_handle, F_ADVANCED_NO_CLASH, &isOutOfClash);
	XERR_OK_AB(stat);

	if (E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING == p_filterData->filter_type)
	{
		/* If job does not overlap any other job in the time frame of the initiating
		   then filter it out, otherwise accept it.
		   If isOutOfClash is XTRUE then it means that the job does not overlap other
		   jobs in the conflict and as such should not be presented to the user then filter it out. */
		result = CAST2BOOL(XFALSE == isOutOfClash);
	}
	else
	{
		/* Apply additional filtration according to project specific policy */
		resolveData.type						= p_filterData->filter_type;
		resolveData.level						= jobLevel;
		resolveData.isInClash					= CAST2BOOL(XFALSE == isOutOfClash);
		resolveData.initiatingjob_frontendtype	= p_filterData->initiatingjob_frontendtype;

		stat = CP_FilterJob(p_job, &resolveData, E_CP_FILTERING_TYPE_TUNER_BOOK_RESOLVE_SUGGEST, &result);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return result;
}

/*---------------------------------------------------------------------------*\
   \Description: removes from given resolution all job handles that their job is
        not reachable, i.e. destroyed.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RemoveDestroyedJobsFromResolution(_in_out_ RESOLUTION *p_resolution)
{
	XDEBUG_DEFINE_FUNC(RemoveDestroyedJobsFromResolution)
	XSTATUS stat;
	int		i		= 0;
	RCM_JOB *p_job	= XNULL;

	while (i < p_resolution->num_items)
	{
		/* Get job object */
		stat = JOBS_GetJobByHandle(p_resolution->jobs_info_arr[i].job, &p_job);

		/* if the job not found, ignore and continue to the next job */
		if (stat == X_OK)
		{
			i++;
		}
		else
		{
			XERR_AB(XSTATUS_OK_NO_SUCH_JOB == stat);
			(p_resolution->num_items)--;
			p_resolution->jobs_info_arr[i] = p_resolution->jobs_info_arr[p_resolution->num_items];
		}
	}

	stat = X_OK;

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Listener for new created jobs to track jobs booked
                from another EPG.
\*---------------------------------------------------------------------------*/
PRVFUNC void JobsObcListener(
	_in_ OBC_LISTENER_MESSAGE   *p_message,
	_in_ void                   *p_data)
{
	XDEBUG_DEFINE_FUNC(JobsObcListener)

	XSTATUS stat = X_OK;
	RCM_JOB			*p_job					= XNULL;
	PROP_USE_HANDLE *prop_us_handle			= (PROP_USE_HANDLE *) p_data;
	XBOOL			is_booking_client_epg	= XFALSE;

	/* if new job added to the default view */
	if (p_message->event == E_OBC_LISTENER_EVENT_ITEM_REMOVED)
	{
		stat = JOBS_GetJobByHandle(p_message->payload.handle, &p_job);

		/* If stat != X_OK it means that XCATALOG_FinishProcess was called
		   with do_commit = XFALSE */
		if (stat == X_OK)
		{
			stat = IsBookingClientEPG(p_job, &is_booking_client_epg);
			XERR_OK_AB(stat);

			if (is_booking_client_epg == XTRUE)
			{
				stat = JobData_SetFlag(p_job, *prop_us_handle, F_IS_WHITELISTED, XTRUE);
				XERR_OK_AB(stat);
			}       /* if ---> EPG booked job */
		}           /* if ---> stat == X_OK */
	} /* if ---> Item Removed */

	XDEBUG_EXIT_POINT;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsBookingClientEPG(_in_ RCM_JOB         *p_job,
								   _out_ XBOOL           *p_is_valid)
/*!<
   \Description: Returns XTRUE if the booking client of the job is an EPG,
                                XFALSE otherwise.
                                Assumes checked job is a recording job.
   \Parameters:
   \- p_job : Job to check
   \- p_is_valid : See description
   \Returns: X_OK or X_ERROR
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsBookingClientEPG)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE propValue;

	/* Client that booked the job */
	XCLIENT_ID		job_client_id = XCLIENT_ILLEGAL_ID;

	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;

	/* EPG XCLIENT ids */
	XCLIENT_ID					epg_ids[MAX_CLIENT_INSTANCES];
	XRCM_RESOLVER_PARAMS_HANDLE epg_params[MAX_CLIENT_INSTANCES];
	int							num_resolvers = 0;

	int							i = 0; /* Loop variable */

	/* Init return value */
	*p_is_valid = XFALSE;

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);

	/* check if the job is booked by another EPG */
	stat = JOB_GetProp(p_job, E_REC_PROP_BOOK_CLIENT_ID, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	job_client_id = propValue.value.ulongVal;

	/* Get EPGs client ids */
	stat = RCM_GetAllResolvers(epg_ids, epg_params, &num_resolvers);
	XERR_OK_AB(stat);

	for (i = 0; i < num_resolvers; ++i)
	{
		if (epg_ids[i] == job_client_id)
		{
			/* One of the EPGs booked the job */
			*p_is_valid = XTRUE;
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TST_sortSectionByLevel(_in_ TIME_SECTION_TABLE *p_timeSecTable,
									   _in_ int section,
									   _in_ PROP_USE_HANDLE levelHandle)
{
	XDEBUG_DEFINE_FUNC(TST_sortSectionByLevel)

	CONF_TIME_SECTION * jobsSection;

	jobsSection = &p_timeSecTable->clashSections[section];
	XDEBUG_HIGH_REPORT_1(0u, "sort sec, count % \n", jobsSection->jobsNum);

	/* set the current active level handle */
	currentLevelHandle = levelHandle;

	qsort(jobsSection->jobs, jobsSection->jobsNum, sizeof(XRCM_JOB_HANDLE), CompareLevelFunc);

	return X_OK;
}

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TST_copySection(_in_ TIME_SECTION_TABLE *p_timeSecTable,
								_in_ int fromSection,
								_in_ int toSection)
{
	XDEBUG_DEFINE_FUNC(TST_copySection)

	int jobCopyNum, entrySize;

	jobCopyNum	= p_timeSecTable->clashSections[fromSection].jobsNum;
	entrySize	= sizeof(p_timeSecTable->clashSections[fromSection].jobs[0]);

	XDEBUG_HIGH_REPORT_3(0u, "copy sec %d to %d, count %d \n", fromSection, toSection, jobCopyNum);
	p_timeSecTable->clashSections[toSection].jobsNum = p_timeSecTable->clashSections[fromSection].jobsNum;

	memcpy(p_timeSecTable->clashSections[toSection].jobs,
		   p_timeSecTable->clashSections[fromSection].jobs,
		   jobCopyNum * entrySize);

	return X_OK;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TST_searchInSection(_in_ TIME_SECTION_TABLE *p_timeSecTable,
									_in_ int section,
									_in_ XRCM_JOB_HANDLE searchJob,
									_out_ XSHORT             *p_jobIndex)
{
	XDEBUG_DEFINE_FUNC(TST_searchInSection)

	XSHORT i;
	CONF_TIME_SECTION *jobsSection;

	jobsSection = &p_timeSecTable->clashSections[section];

	/* if job will not be found return -1 */
	*p_jobIndex = ILLEGAL_JOB_INDEX;

	for (i = 0; i < jobsSection->jobsNum; i++)
	{
		if (jobsSection->jobs[i] == searchJob)
		{
			/* found job */
			*p_jobIndex = i;
			XDEBUG_HIGH_REPORT_2(0u, "job 0x%x found in entry %d \n", searchJob, i);
			return X_OK;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "job 0x%x not found in section %d \n", searchJob, section);
	return X_OK;
}

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TST_addToSection(_in_ TIME_SECTION_TABLE   *p_timeSecTable,
								 _in_ int section,
								 _in_ XRCM_JOB_HANDLE newJob)
{
	XDEBUG_DEFINE_FUNC(TST_addToSection)

	XSTATUS stat = X_OK;
	int jobsNum;

	jobsNum = p_timeSecTable->clashSections[section].jobsNum;

	if (jobsNum == MAX_JOBS_OVERLAP_LEVELS)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	p_timeSecTable->clashSections[section].jobs[jobsNum] = newJob;
	XDEBUG_HIGH_REPORT_2(0u, "job 0x%x added at entry %d \n", newJob, jobsNum);

	p_timeSecTable->clashSections[section].jobsNum++;

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TST_removeFromSection(_in_ TIME_SECTION_TABLE   *p_timeSecTable,
									  _in_ int section,
									  _in_ int jobIndex)
{
	XDEBUG_DEFINE_FUNC(TST_removeFromSection)

	XSTATUS stat = X_OK;
	int					i;
	CONF_TIME_SECTION	*p_jobsSection;

	XDEBUG_HIGH_REPORT_3(0u, "remove job 0x%x from index %d section %d \n",
						 p_timeSecTable->clashSections[section].jobs[jobIndex], jobIndex, section);

	if (jobIndex < 0 || jobIndex > MAX_JOBS_OVERLAP_LEVELS)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	p_jobsSection = &p_timeSecTable->clashSections[section];

	/* move up all entries after the removed job  */
	for (i = (jobIndex + 1); i < p_jobsSection->jobsNum; i++)
	{
		p_jobsSection->jobs[i - 1] = p_jobsSection->jobs[i];
	}
	p_jobsSection->jobsNum--;

	XDEBUG_EXIT_POINT;
	return stat;
}



/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_InitData(_in_ RCM_JOB             *p_job,
								 _in_ PROP_USE_HANDLE dataHandle)
{
	XDEBUG_DEFINE_FUNC(JobData_InitData)

	XSTATUS stat = X_OK;
	XDATA	prop_data;
	XUSHORT init = INIT_BOOKCONF_DATA;

	prop_data.length	= 2;
	prop_data.data		= (XUCHAR *) &init;
	stat				= JOB_SetPropData(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_data);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_GetLevel(_in_ RCM_JOB            *p_job,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _out_ XUSHORT   *p_level)
{
	XDEBUG_DEFINE_FUNC(JobData_GetLevel)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE propValue;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);

	*p_level = (XUSHORT) (propValue.value.ushortVal & LEVEL_SECTION_MASK);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_GetFeLevel(_in_ RCM_JOB            *p_job,
								   _in_ PROP_USE_HANDLE dataHandle,
								   _out_ XUSHORT   *p_level)
{
	XDEBUG_DEFINE_FUNC(JobData_GetLevel)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE propValue;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);

	*p_level	= (XUSHORT) (propValue.value.ushortVal & FRONT_END_TYPE_LEVEL_SECTION_MASK);
	*p_level	= *p_level >> FE_LEVEL_SHIFT_BITS;

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_SetLevel(_in_ _in_ RCM_JOB     *p_job,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _in_ XUSHORT level)
{
	XDEBUG_DEFINE_FUNC(JobData_SetLevel)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XDATA					prop_data;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_value);
	XERR_OK_AB(stat);

	/* init previous level value */
	prop_value.value.ushortVal &= LEVEL_INIT_MASK;

	/* set the new level value */
	prop_value.value.ushortVal |= (level & LEVEL_SECTION_MASK);

	prop_data.data		= (XUCHAR *) &prop_value.value.ushortVal;
	prop_data.length	= 2;

	stat = JOB_SetPropData(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_data);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_SetFeLevel(_in_ _in_ RCM_JOB     *p_job,
								   _in_ PROP_USE_HANDLE dataHandle,
								   _in_ XUSHORT level)
{
	XDEBUG_DEFINE_FUNC(JobData_SetLevel)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XDATA					prop_data;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_value);
	XERR_OK_AB(stat);

	/* init previous level value */
	prop_value.value.ushortVal &= FE_LEVEL_INIT_MASK;

	/* set the new level value */
	level						= level << FE_LEVEL_SHIFT_BITS;
	prop_value.value.ushortVal	|= (level & FRONT_END_TYPE_LEVEL_SECTION_MASK);

	prop_data.data		= (XUCHAR *) &prop_value.value.ushortVal;
	prop_data.length	= 2;

	stat = JOB_SetPropData(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_data);
	XERR_OK_AB(stat);



	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_GetFlag(
	_in_ RCM_JOB                   *p_job,
	_in_ PROP_USE_HANDLE dataHandle,
	_in_ int flag,
	_out_ XBOOL                             *p_flagValue)
{
	XDEBUG_DEFINE_FUNC(JobData_GetFlag)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE propValue;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);

	*p_flagValue = (XBOOL) (propValue.value.ushortVal & flag);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description:
   \Parameters:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS JobData_SetFlag(
	_in_ RCM_JOB                   *p_job,
	_in_ PROP_USE_HANDLE dataHandle,
	_in_ int flag,
	_in_ XBOOL flagValue)
{
	XDEBUG_DEFINE_FUNC(JobData_SetFlag)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XDATA					prop_data;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_value);
	XERR_OK_AB(stat);

	/* set flag value to false */
	prop_value.value.ushortVal &= ~flag;

	/* set new flag value */
	if (flagValue == XTRUE)
	{
		prop_value.value.ushortVal |= flag;
	}

	prop_data.data		= (XUCHAR *) &prop_value.value.ushortVal;
	prop_data.length	= 2;
	stat				= JOB_SetPropData(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_data);
	XERR_OK_AB(stat);

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKCONF_DATA, dataHandle, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:  Inits the temporary levels blacklist.
    We keep a temporary list of levels that are already occupied by a higher job
    in the sections the current job appears in.
    This function should be called whenever starting to calculate specific job level.
\*---------------------------------------------------------------------------*/
PRVFUNC void Blacklist_Init(void)
{
	Levels_Blacklist.tempBitmask	= 0;
	Levels_Blacklist.mainBitmask	= 0;
}

/*---------------------------------------------------------------------------*\
   \Description: Init the sketch list of one section. This list will be added to
                the main blacklist only if the section found to be relevent for
                the current event.
\*---------------------------------------------------------------------------*/
PRVFUNC void Blacklist_InitSection(void)
{
	Levels_Blacklist.tempBitmask = 0;
}

/*---------------------------------------------------------------------------*\
   \Description:  Add a level to the list of already in-use levels.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Blacklist_AddToSection(_in_ XUSHORT level)
{
	XDEBUG_DEFINE_FUNC(Blacklist_AddToSection)

	XSTATUS stat = X_OK;
	XULONG mask;

	if (level > sizeof(Levels_Blacklist.mainBitmask) * 8)
	{
		XDEBUG_ASSERT_ZERO("too many levels required");
		XERR_RAISE(stat, X_ERROR);
	}

	/* mark level 1 in bit 0, level 2 in bit 1, etc.*/
	mask							= (XULONG) (1 << (level - 1));
	Levels_Blacklist.tempBitmask	|= mask;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: Adds the levels of one section to the main blacklist.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Blacklist_CommitSection(void)
{
	Levels_Blacklist.mainBitmask |= Levels_Blacklist.tempBitmask;
	return X_OK;
}

/*---------------------------------------------------------------------------*\
   \Description:  Check if the given level is in the blacklist of already accopied levels.
\*---------------------------------------------------------------------------*/
PRVFUNC XBOOL Blacklist_IsBlacklisted(_in_ XUSHORT level)
{
	XDEBUG_DEFINE_FUNC(Blacklist_IsBlacklisted)

	XULONG mask;

	if (level > sizeof(Levels_Blacklist.mainBitmask) * 8)
	{
		XDEBUG_ASSERT_ZERO("too many levels required");
		return XFALSE;
	}

	/* search level 1 in bit 0, level 2 in bit 1, etc.*/
	mask = (XULONG) (1 << (level - 1));

	if (Levels_Blacklist.mainBitmask & mask)
	{
		return XTRUE;
	}

	return XFALSE;
}

/*---------------------------------------------------------------------------*\
   \Description: Search for the first available level from the given level onwards.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Blacklist_GetNextAvailable(_in_ XUSHORT level,
										   _out_ XUSHORT *p_nextAvailable)
{
	XDEBUG_DEFINE_FUNC(Blacklist_GetNextAvailable)

	XSTATUS stat = X_OK;
	XULONG	mask;
	XUSHORT nextLevel;
	XBOOL	isOccupied;

	if (level > sizeof(Levels_Blacklist.mainBitmask) * 8)
	{
		XDEBUG_ASSERT_ZERO("too many levels required");
		XERR_RAISE(stat, X_ERROR);
	}

	*p_nextAvailable	= ILLEGAL_BOOKCONF_LEVEL;
	mask				= (XULONG) (1 << (level - 1));
	isOccupied			= CAST2BOOL(Levels_Blacklist.mainBitmask & mask);
	nextLevel			= level;

	while (isOccupied && (nextLevel < (sizeof(Levels_Blacklist.mainBitmask) * 8)))
	{
		mask		<<= 1;
		isOccupied	= CAST2BOOL(Levels_Blacklist.mainBitmask & mask);
		nextLevel++;
	}

	if (!isOccupied)
	{
		/* found level that is not in use */
		*p_nextAvailable = nextLevel;
	}
	XDEBUG_EXIT_POINT;
	return stat;
}


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*---------------------------------------------------------------------------*\
   \Description: Debug output for the sorted time array. In debug version only!
\*---------------------------------------------------------------------------*/
PRVFUNC void debugSortedTimeAdges(_in_ TIME_EDGE_SLOTS *p_clashTimesArr)
{
	XDEBUG_DEFINE_FUNC(debugSortedTime)

	int i;
	for (i = 0; i < p_clashTimesArr->timeEdgeNum; i++)
	{
		XDEBUG_HIGH_REPORT_2(0u, "job 0x%x, time %d \n",
							 p_clashTimesArr->timeEdges[i].job, p_clashTimesArr->timeEdges[i].time);
	}
}

#endif

PRVFUNC XSTATUS TBC_IsConflictInfoRelevant(
                            _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
                            _out_   XBOOL                       *p_is_relevant)
{
	XDEBUG_DEFINE_FUNC(TBC_IsConflictInfoRelevant)

	CONFLICT_INFO			*p_xrcm_conf_info = XNULL; /* Shorthand */

	*p_is_relevant = XFALSE;

	XDEBUG_ASSERT(p_info);

	p_xrcm_conf_info = p_info->construction_info.external_info.p_info;

	/* Conflict is relevant only as external conflict */
	if ( rcm_current_mode == SYSTEM_MODE_FULL_PVR &&
		p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL &&
		p_xrcm_conf_info->conflict_type == E_XRCM_TYPE_TUNER_BOOKING)
	{
		if(0xFFFFFFFE == p_xrcm_conf_info->specific_info.cat_item_info.program_id)
		{
			if (E_XRCM_REC_JOB_STRATEGY_RECORD == p_xrcm_conf_info->conflict_subType)
				*p_is_relevant		= XTRUE;
		}
		else
			*p_is_relevant		= XTRUE;
	}

	XDEBUG_LOW_REPORT_1(0u,"relevant %d",*p_is_relevant);

	return XSTATUS_OK;
}

PRVFUNC XSTATUS TBC_IsRelevant(
	_in_ CONFLICT_CONSTRUCTION_INFO  *p_info,
	_out_ XRCM_JOB_HANDLE            *p_job_handle,
	_out_ XBOOL                       *p_is_relevant)
{
	XDEBUG_DEFINE_FUNC(TBC_IsRelevant)

	XSTATUS stat = XSTATUS_OK;
	RCM_JOB			*p_job;
	RCM_JOB_TYPE	job_type;
	CONFLICT_INFO	*p_xrcm_conf_info = p_info->construction_info.external_info.p_info;

	*p_is_relevant = XTRUE;

	if(p_xrcm_conf_info->specific_info.cat_item_info.program_id != 0xFFFFFFFE)
	{
		stat = RCM_PROJ_FindJobByProgID(
				p_xrcm_conf_info->specific_info.cat_item_info.program_id,
				p_job_handle);
		XERR_OK_AB(stat);
	}

	stat = JOBS_GetJobByHandle(*p_job_handle, &p_job);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(p_job);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type != E_RCM_JOB_TYPE_RECORDING)
	{
		*p_is_relevant = XFALSE;
		return X_OK;
	}

	*p_is_relevant = IsInitiatingJobRelevant(*p_job_handle);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description: Checks if the conflict initiating job is still relevant
\*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsInitiatingJobRelevant(_in_ XRCM_JOB_HANDLE jobHandle)
{
	XDEBUG_DEFINE_FUNC(IsInitiatingJobRelevant)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job = XNULL;
	RCM_JOB_PROPERTY_VALUE	propValue;
	REC_JOB_STRATEGY		rec_job_strategy = E_REC_JOB_STRATEGY_UNDEF;
	BOOK_CONF_TIME_SCALE	timeScale;
	XTIME					currentTime;
	XBOOL					is_in_egt_or_after	= XFALSE;
	XBOOL					is_reminder			= XFALSE;
	XBOOL					is_fg				= XFALSE;
	XBOOL					is_temp_bg			= XFALSE;
	XBOOL					is_toggled_off		= XFALSE;
	/* result */
	XBOOL					is_relevant = XFALSE;


	stat = JOBS_GetJobByHandle(jobHandle, &p_job);
	if (stat == XSTATUS_OK_NO_SUCH_JOB)
	{
		XDEBUG_LOW_REPORT_1(0u, "job 0x%x does not exists any more. Tuner booking conflict is not relevant anymore", jobHandle);
		return XFALSE;
	}
	/* other returned value rather thatn X_OK are not accepted */
	XERR_OK_AB(stat);

	/* get the new booked event end time */
	stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	timeScale.startTime = propValue.value.ulongVal;

	stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);
	timeScale.endTime = timeScale.startTime +
						MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

	stat = TDATE_GetCurrent(&currentTime);
	/* if system time is unavailable we cannot say that an event is relevant for conflict*/
	if (stat != X_OK)
	{
		XDEBUG_LOW_REPORT_0(0u, "\nsystem time unavailable");
		is_relevant = XFALSE;
		XERR_OK_AB(stat);
	}

	/* check whether we have passed event end time already in *\
	\* which case we decide this event is not relevant anymore  */
	if ((currentTime.time + MSEC_DURATION_TO_SEC(currentTime.milli)) >= timeScale.endTime)
	{
		XDEBUG_LOW_REPORT_0(0u, "\nout of relevant scope");
		is_in_egt_or_after = XTRUE;
	}

	stat = RECORDING_JOB_GetStrategy(p_job, &rec_job_strategy);
	XERR_OK_AB(stat);
	is_reminder = CAST2BOOL(rec_job_strategy == E_REC_JOB_STRATEGY_REMINDER);

	if (FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
	{
		/* If the initiating job is a FG recording then it should not cause
		   a conflict, unless it is a FG to BG scenario (then it is an
		   active recording).

		   See also CQ74034.
		 */
		is_fg = CAST2BOOL(rec_job_strategy == E_REC_JOB_STRATEGY_RECORD &&
						  XTRUE == REC_IsFg(p_job));
		is_toggled_off = CAST2BOOL(rec_job_strategy == E_REC_JOB_STRATEGY_TOGGLED_OFF);

		stat = JOB_GetProp(p_job, E_REC_PROP_IS_TEMP_BG, PROP_USE_ILLEGAL, &propValue);
		XERR_OK_AB(stat);
		is_temp_bg = CAST2BOOL(propValue.value.boolVal == XTRUE);

		XDEBUG_LOW_REPORT_6(0u, "is_in_egt_or_after = %d is_toggled_off = %d is_fg = %d is_temp_bg = %d is_reminder = %d. is relevant = %d ",
							is_in_egt_or_after, is_toggled_off, is_fg, is_temp_bg, is_reminder, is_relevant);

		is_relevant = CAST2BOOL((is_in_egt_or_after == XFALSE) && (is_reminder == XFALSE) && (is_toggled_off == XFALSE) &&
								((is_fg == XFALSE) || (is_temp_bg == XTRUE)));
	}
	else
	{
		is_relevant = CAST2BOOL((is_in_egt_or_after == XFALSE) && (is_reminder == XFALSE));
	}

	XDEBUG_EXIT_POINT;
	return is_relevant;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsUpdateRelevant(
	_in_ TUNER_BOOK_CONFLICT                 *p_conf,
	_in_ EXTENDED_CONFLICT_INFO              *p_info,
	_out_ XBOOL                       *p_is_relevant)
/*!<
   \Description: Check if an update is relevant to given conflict. An update is
   considered relevant if it can resolve the conflict without user intervention.

   Events that can resolve a tuner booking conflict without user intervention:
        1. Start time change for any job in the system
        2. Duration change for any job in the system
        3. End of a recording (usually as a result of an automatic resolution).
        4. Initiating job becomes irrelevant (e.g. it enters EGT).
        5. NOT IMPLEMENTED - FUTURE
           Cancellation of a recording, which is not the same as end of recording.
           This is not possible in current projects (mid-2007), but in the future it
           may be possible to cancel a booking remotely.

   \Parameters:
   \- p_conf : Conflict to check
   \- p_info : Update information
   \- p_is_relevant : XTRUE if update is relevant for this conflict
                                           XFALSE otherwise
   \Returns: X_OK or X_ERROR
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsUpdateRelevant)

	int i = 0;

	*p_is_relevant = XFALSE;

	/* Process updates only if conflict is still valid */
	if (XTRUE == p_conf->isConflictExist)
	{
		switch (p_info->coordinator_info.cause)
		{
		case (F_RCM_CONFLICT_CAUSE_JOBS_UPDATE):

			for (i = 0; i < p_info->jobs_info.p_update_session->actual_size; ++i)
			{
				if (p_info->jobs_info.p_update_session->update[i].update_info.type ==
					E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED)
				{
					switch (p_info->jobs_info.p_update_session->update[i].update_info.specific_info.xcatalog_prop)
					{
					case (E_XCATALOG_PROP_START_TIME):
					case (E_XCATALOG_PROP_DURATION):
					case (E_XCATALOG_PROP_RECORD_STATE):

						*p_is_relevant = XTRUE;
						break;

					default:
						break;
					}       /* switch (updated xcatalog prop) */
				}           /* if (updated catalog property) */
			}               /* for loop over updated jobs */

			break;          /* case F_RCM_CONFLICT_CAUSE_JOBS_UPDATE */

		case (F_RCM_CONFLICT_CAUSE_RELEASE):

			*p_is_relevant = XTRUE;

			break;             /* case F_RCM_CONFLICT_CAUSE_RELEASE */

		default:
			break;
		}   /* switch (update cause) */
	}       /* if (conflict exists) */


	return X_OK;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckConflictResolved(
	_in_ TUNER_BOOK_CONFLICT                 *p_tbc)
/*!<
   \Description: Check if the conflict is resolved, without changing any of the
                                conflict data.
   \Parameters:
   \- p_conf : conflict to check
   \Returns: X_OK or X_ERROR
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckConflictResolved)

	XSTATUS stat = X_OK;
	XSTATUS					overlapping_view_enable_stat	= X_ERROR;
	XSTATUS					time_view_enable_stat			= X_ERROR;
	XBOOL					is_initiating_relevant			= XFALSE;
	XBOOL					notify_resolved					= XFALSE;

	BOOK_CONF_BUILD_DATA	buildData;
	VIEW_REFERENCE			*p_overlapping_view_ref = XNULL;
	VIEW_REFERENCE			*p_time_view_ref		= XNULL;
	OBC_READ_ITERATOR		itr						= XNULL;

	XULONG					end_time_for_overlapping_arr[MAX_RECORDING_ALLOWED_TUNERS];
	int						overlapping_entry	= 0;
	int						size_overlapping	= 0;

	XRCM_JOB_HANDLE			job_handle		= XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB					*p_job			= XNULL;
	XULONG					job_start_time	= 0;
	XULONG					job_end_time	= 0;

	int						num_returned = 0;
	XBOOL					is_dirty;

	RCM_JOB_PROPERTY_VALUE	prop_val;

	static XLOCATOR			client_locators[XPVR_MAX_XCLIENT_DESTINATIONS]; /* Static for memory considerations */
	int						num_destinations	= 0;
	int						num_of_enabled_sr	= 0;

	/* build view of the conflict events sorted by descending priority */
	buildData.time_scale		= p_tbc->time_scale;
	buildData.mode				= E_REFRESH_MODE_FULL;
	buildData.dataHandle		= p_tbc->jobDataHandle;
	buildData.initiating_job	= p_tbc->initiating_job;
	buildData.booking_client_id = p_tbc->initiating_client;

	is_initiating_relevant = IsInitiatingJobRelevant(p_tbc->initiating_job);
	if (XFALSE == is_initiating_relevant)
	{
		XDEBUG_LOW_REPORT_1(0u, "Initiating job 0x%x became irrelevant", p_tbc->initiating_job);
		notify_resolved = XTRUE;
	}

	/* Continue only if RCM still hasn't decided that conflict became resolved */
	if (XFALSE == notify_resolved)
	{
		/* get reference to the view */
		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TUNER_BOOK_CONF_ID, &p_overlapping_view_ref);
		XERR_OK_AB(stat);

		/* enable the overlapping view */
		overlapping_view_enable_stat = OBC_View_Enable(p_overlapping_view_ref->view, p_tbc->obc_ref,
													   XNULL, /* parent view */
													   &buildData /* view data */);
		stat = overlapping_view_enable_stat;
		XERR_OK_AB(stat);

		/* get reference to the view */
		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TUNER_BOOK_CONF_BY_TIME_ID, &p_time_view_ref);
		XERR_OK_AB(stat);

		/* enable the time view  (sorted by start time) */
		time_view_enable_stat = OBC_View_Enable(p_time_view_ref->view, p_tbc->obc_ref,
												p_overlapping_view_ref->view, /* parent view */
												XNULL /* view data */);
		stat = time_view_enable_stat;
		XERR_OK_AB(stat);


		/* Get an iterator over the time view (overlapping jobs are ordered by start time) */
		stat = OBC_View_GetIterator(p_tbc->obc_ref, p_time_view_ref->view, &itr);
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext(itr, 1 /* num_next*/, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		while (num_returned == 1)
		{
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_val);
			XERR_OK_AB(stat);
			job_start_time = prop_val.value.ulongVal;

			stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_val);
			XERR_OK_AB(stat);
			job_end_time = job_start_time + MSEC_DURATION_TO_SEC(prop_val.value.ulongVal);


			/* If there are jobs with end time < start time of job_handle
			   remove them from the array because they do not overlap. This loop keeps
			   only jobs that overlap with job_handle, and assumes iterator is over
			   jobs that are sorted by ascending by start time */
			overlapping_entry = 0;
			while (overlapping_entry < size_overlapping)
			{
				if (end_time_for_overlapping_arr[overlapping_entry] <= job_start_time)
				{
					/* Job in overlapping array does not overlap with job_handle
					   so it is removed - the next job in the array is copied into
					   overlapping_entry cell in the array. This copy is safe because
					   we exit the main while loop when the array fills up and declare
					   that a conflict exists */
					XDEBUG_ASSERT(overlapping_entry < MAX_RECORDING_ALLOWED_TUNERS);
					end_time_for_overlapping_arr[overlapping_entry] =
						end_time_for_overlapping_arr[overlapping_entry + 1];

					size_overlapping--;                     /* Decrease array size */
				}
				else
				{
					/* Keep job in array and advance to next */
					overlapping_entry++;
				}
			}             /* while (overlapping_entry < size_overlapping) */

			/* Add end time of job_handle to overlapping_jobs_arr. The array now holds
			   the end time of all the jobs that overlap with job_handle and have
			   smaller start time, and only those jobs */
			XDEBUG_ASSERT(size_overlapping < MAX_RECORDING_ALLOWED_TUNERS);
			end_time_for_overlapping_arr[size_overlapping] = job_end_time;
			size_overlapping++;

			/* Check how many SR's are to be allowed */
			stat = RCM_PROJ_GetNumOfSR(&num_of_enabled_sr);
			XERR_GO(stat == 0);

			if (num_of_enabled_sr == size_overlapping)
			{
				/* Found conflict - the number of overlapping jobs has maxed out,
				   which causes a conflict for the initiating job */
				XDEBUG_LOW_REPORT_1(0u, "Found a conflict for initiating job 0x%x", p_tbc->initiating_job);
				notify_resolved = XFALSE;   /* Conflict still exists */
				break;                      /* Out of iteration over jobs in view */
			}

			/* Advance to next job in view */
			stat = OBC_Iterator_GetNext(itr, 1 /* num_next*/, &job_handle, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
		}         /* while (num_returned == 1) -- iteration over jobs in view */

		/* Check if loop over jobs in view ended successfully, which indicates
		   that a conflict was NOT found, and a "resolved" notification should be sent */
		if (num_returned == 0)
		{
			notify_resolved = XTRUE;
		}
	}     /* (XFALSE == notify_resolved) */

	if (XTRUE == notify_resolved)
	{
		stat = XPVR_GetClientDestinations(p_tbc->initiating_client, &num_destinations,
										  client_locators);
		XERR_OK_AB(stat);

		/* Notify EPG that conflict is now resolved */
		stat = NotifyEPG(p_tbc, p_tbc->initiating_client, &(client_locators[0]),
						 E_XRCM_NOTIFY_CONFLICT_RESOLVED);
		XERR_OK_AB(stat);	
		
		p_tbc->isConflictExist = XFALSE;         /* Mark conflict as resolved */
	}

	XDEBUG_EXIT_POINT;
	if (itr != XNULL)
	{
		OBC_View_ReleaseIterator(itr);
	}
	if (time_view_enable_stat == X_OK)
	{
		OBC_View_Disable(p_time_view_ref->view);
	}
	if (p_time_view_ref != XNULL)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_time_view_ref);
	}
	if (overlapping_view_enable_stat == X_OK)
	{
		OBC_View_Disable(p_overlapping_view_ref->view);
	}
	if (p_overlapping_view_ref != XNULL)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_overlapping_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NotifyEPG(
	_in_ TUNER_BOOK_CONFLICT             *p_tbc,
	_in_ XCLIENT_ID epg_client_id,
	_in_ XLOCATOR                                *p_client_locator,
	_in_ XNOTIFY_TYPE notification_type)
/*!<
   \Description: Send a notification from RCM to EPG
   \Parameters:
   \- p_tbc : Conflict that is responsible for the message
   \- epg_client_id : XCLIENT_ID of recipient EPG
   \- p_client_locator : The XLCOATOR destination of the recipient EPG.
   \- notification_type : Notification to send
   \Returns: X_OK or X_ERROR
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(NotifyEPG)

	XSTATUS stat = X_OK;

	XCLIENT_NOTIFY_FILTER_DATA filter_data;

	/* Build notification data */
	filter_data.type					= XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
	filter_data.filter_data.destination = p_client_locator;

	XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG,
						"rcm_client_id = %d epg_client_id = %d event = %d identifer = %d",
						rcm_xclient_id, epg_client_id, (XUSHORT) notification_type,
						p_tbc->abstract_conflict.external_handle);

	/* Send notification to EPG */
	stat = XCLIENT_SendNotification(
		rcm_xclient_id,                                                                 /* from_client_id */
		epg_client_id,                                                                  /* to_client_id */
		(XUSHORT) notification_type,                                                    /* event */
		p_tbc->abstract_conflict.external_handle,                                       /* identifier */
		0,                                                                              /* result */
		&filter_data                                                                    /* notify filter data */
		);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*---------------------------------------------------------------------------*\
   \Description: Debug output of the conflict clash sections. In debug version only!
\*---------------------------------------------------------------------------*/
PRVFUNC void debugOverlapSections(_in_ TIME_SECTION_TABLE  *p_timeSecTable)
{
	XDEBUG_DEFINE_FUNC(debugOverlapSections)

	int i, j;

	XDEBUG_HIGH_REPORT_0(0u, "\n");

	for (i = 0; i < p_timeSecTable->sectionNum; i++)
	{
		XDEBUG_HIGH_REPORT_1(0u, "section %d: ", i);

		for (j = 0; j < p_timeSecTable->clashSections[i].jobsNum; j++)
		{
			XDEBUG_HIGH_REPORT_2(0u, "job %d: 0x%x \n", j, p_timeSecTable->clashSections[i].jobs[j]);
		}
	}

	XDEBUG_HIGH_REPORT_0(0u, "\n\n");
}

#endif

