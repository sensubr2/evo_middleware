/*****************************************************************************\
   Copyright (C) 2005  : NDS Ltd.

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
#include <string.h>
#include <stdio.h>

/* project include files */
#include "xdebug_ng.h"
#include "conflict_query.h"
#include "rcm_common.h"
#include "cm_api.h"
#include "jobs_api.h"
#include "job.h"
#include "xtv1_037.h"
#include "resource_instance.h"
#include "rcm_proj_defs.h"
#include "rcm_proj_funcs.h"
#include "resource_uses.h"
#include "recording_job.h"
#include "tuner_resource_factory.h"
#include "contexts_manager.h"
#include "conflict_policy.h"
#include "tuner_resource_instance.h"
#include "plg_configurator_funcs.h"
#include "live_job.h"
#include "streaming_job.h"
#include "cdl_job.h"
#include "rcm_if.h"
#include "x37_setup.h"
#include "live_private.h"
#include "xinfo.h"
#include "ctlg.h"

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/* alarm.h for peridocal tuners printing */
#include "alarm.h"
/* includes for property printing */
#include "type2str.h"
/* for TYPE2STR_Xprop */
/* #include "ctlg.h" */

#endif

/* For update by prog_id optimization */
#include "xinfo.h"
#include "ctlg.h"

/* we don't have 37 seperation in labrat so I am taking this new enum from xtvser_used_by_rcm.h*/
#ifdef LABRAT_COMPILATION
		#include "xtvser_used_by_rcm.h"
#else
		#include "x37_rcm.h"
#endif
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
#include "xsetup.h"
#endif

/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("rcm_proj_funcs.c", RCM)

typedef struct _JOB_PROGRAM_PAIR
{
	XRCM_JOB_HANDLE job_handle;
	XPROGRAM_ID		program_id;
} JOB_PROGRAM_PAIR;

typedef struct _LOCATOR_SET
{
	XLOCATOR	*p_loc;
	int			num;
} LOCATOR_SET;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

#define MAX_TUNER_USERS_GROUPS		(4)

#define PENDING_SET_INDEX			(0)
#define ASSIGNED_SET_INDEX			(1)
#define RELEASING_SET_INDEX			(2)
#define REQUIRED_SET_INDEX			(3)

#define MAX_NEEDED_TUNER_USERS									\
	(2 * MAX_TUNERS * (MAX_JOBS_HOLDING_SPECIFIC_RESOURCE +		\
					   MAX_JOBS_RELEASING_SPECIFIC_RESOURCE +	\
					   MAX_JOBS_PENDING_FOR_SPECIFIC_RESOURCE +	\
					   1 /* for required*/))

typedef struct _TUNER_USERS
{
	XRCM_JOB_SET sets[MAX_TUNER_USERS_GROUPS];
}TUNER_USERS;

#define SINGLE_JOB_STRLEN			(40)
#define JOBS_SET_STRLEN				(230)
#define SINGLE_LINE_STRLEN			(250)
#define JOB_PROP_VALUE_STRLEN		(50)

#define TUNER_PRINTING_PERIOD		(10)

typedef struct _PROPS_STRING_BUFFER
{
	char	**buffer;
	int		size;
}PROPS_STRING_BUFFER;

#define RELEASING_JOBS_REF_COUNT_ARRAY_SIZE    (2 * MAX_TUNERS * MAX_JOBS_RELEASING_SPECIFIC_RESOURCE)

typedef struct _RELEASING_JOB_REFERENCE_COUNT
{
	XRCM_JOB_HANDLE releasing_job;
	int				reference_count;
	int				tuner_id;
} RELEASING_JOB_REFERENCE_COUNT;


#endif

/*****************************************************************************\
   \Constants
\*****************************************************************************/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

static char						* TunerUsersSetNames[] = { "PENDING", "ASSIGNED", "RELEASING", "REQUIRED" };

static RCM_USE_ASSIGNMENT_STATE TunerUsersSetStates[] = {
	E_RCM_USE_ASSIGNMENT_STATE_PENDING,
	E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED,
	E_RCM_USE_ASSIGNMENT_STATE_RELEASING,
	E_INTERNAL_RESOURCE_USE_STATE_REQUIRED
};

static int						TunerUsersSetSizes[] = {
	2 * MAX_JOBS_PENDING_FOR_SPECIFIC_RESOURCE,
	2 * MAX_JOBS_HOLDING_SPECIFIC_RESOURCE,
	2 * MAX_JOBS_RELEASING_SPECIFIC_RESOURCE,
	2     /* for REQUIRED */
};

/* Building arrays of strings for properties */

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)			# a,
#define RCM_BCACHED_PROP(a, b, c, d)		# a,
#define RCM_NON_CACHED_PROP(a, b, c, d)		# a,

static char *SharedPropsStrings[] = {
#include "job_prop_def.h"
};

static char *RecordingPropsStrings[] = {
#include "recording_prop_def.h"
};

static char *RBPropsStrings[] = {
#include "rb_prop_def.h"
};

static char *LivePropsStrings[] = {
#include "live_prop_def.h"
};

#endif

#define E_XCATALOG_PROP_UNDEF    -1

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)			(XULONG) c,
#define RCM_BCACHED_PROP(a, b, c, d)		(XULONG) c,
#define RCM_NON_CACHED_PROP(a, b, c, d)		(XULONG) c,

XULONG	RecCatalogProps[] = {
	#include "recording_prop_def.h"
};

XULONG	TranscodeCatalogProps[] = {
    #include "transcode_job_prop_def.h"
};


static XUCHAR	InterestingCatalogProps[E_XCATALOG_PROP_INTERNAL_LAST];

#define MAX_RELEASE_ITERATIONS_4_LIVE		(1)
#define MAX_RELEASE_ITERATIONS_4_REC		(1)
#define MAX_RELEASE_ITERATIONS_4_RB			(3)
#define MAX_RELEASE_ITERATIONS_4_DA			(1)


#define LIVE_IDX							(0)
#define REC_IDX								(1)
#define RB_IDX								(2)
#define DA_IDX								(3)


#define MAX_JOB_TYPES						(4)
int max_release_iterations[MAX_JOB_TYPES];

/*****************************************************************************\
   \Variables
\*****************************************************************************/
JOB_PROGRAM_PAIR	job_prog_cache_pair;

static XCATHANDLE	rcm_cat_handle = XCATHANDLE_ILLEGAL;
static XCATHANDLE 	rcm_int_db_handle = RCM_INTERNAL_DB_HANDLE_ILLEGAL;


#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
static RCM_RESERVED_JOB_CONFIG gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_END];
static XUSHORT gs_total_no_reseved_jobs = 0;
#endif

/* RCM xclient id */
extern XCLIENT_ID rcm_xclient_id;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

static TUNER_USERS						TunerUsers[MAX_TUNERS];

static PROPS_STRING_BUFFER				PropsStringsBuffers[E_RCM_JOB_TYPE_LAST];

static RELEASING_JOB_REFERENCE_COUNT	releasing_jobs[RELEASING_JOBS_REF_COUNT_ARRAY_SIZE];
static int								num_releasing_jobs = 0;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
extern XBOOL stopDeviceActivity;
#endif

#endif

/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS RCM_FindJobByProgId(
	_in_ JOB_SEARCH_DATA *p_search_data,
	_out_ XRCM_JOB_SET            *p_job_set);

PRVFUNC XSTATUS RCM_FindJobByLocator(
	_in_ JOB_SEARCH_DATA*	p_search_data,
	_out_ XRCM_JOB_SET*		p_job_set);

PRVFUNC XSTATUS RCM_PROJ_AddServiceToTuneOptionsList(
	_in_ XRCM_JOB_HANDLE job_handle,
	_in_ XRCM_TUNE_OPTIONS       *p_tune_options,
	_in_ XRCM_JOB_HANDLE     *p_options_jobs);

PRVFUNC XSTATUS PROJ_FUNC_IsJobAllowImmTuning(
	_in_ XRCM_JOB_HANDLE job_handle,
	_out_ XBOOL                           *to_add);

PRVFUNC XSTATUS RCM_PROJ_CheckConflict(_in_ XBOOL is_check_ahead,
									   _in_ XBOOL is_exclusive,
									   _in_ XLOCATOR                                *p_source,
									   _in_ XLOCATOR                                *p_dest,
									   _out_ XRCM_CONFLICT_HANDLE    *p_conflict_handle);

PRVFUNC XSTATUS RCM_PROJ_GetAffectingJobs(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
										  _out_ XRCM_JOB_SET                    *p_job_set);

PRVFUNC XSTATUS RCM_PROJ_GetAffectingLocators(_in_ XRCM_JOB_SET    *p_job_set,
											  _out_ LOCATOR_SET             *p_loc_set);

#ifdef DEBUG_RESOURCES_STATE
PRVFUNC XBOOL CheckForChangeInResource(RESOURCE_INSTANCE *p_instance);
PRVFUNC XSTATUS TranslateToResourceState(RESOURCE_INSTANCE *p_resource,
										 RCM_RESOURCE_USES_ASSIGNMENT *p_res,
										 RCM_JOB * const job);
PRVFUNC XSTATUS CopyNewToOld(_in_ RESOURCE_INSTANCE *p_resource);
#endif

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

PRVFUNC int JOBS_SET_FindJob(
	_in_ XRCM_JOB_SET               *p_set,
	_in_ XRCM_JOB_HANDLE job);

PRVFUNC void JOBS_SET_AddJob(
	_in_ XRCM_JOB_SET               *p_set,
	_in_ XRCM_JOB_HANDLE job);

PRVFUNC void JOBS_SET_RemoveJobAt(
	_in_ XRCM_JOB_SET       *p_set,
	_in_ int position);

PRVFUNC char* JOBS_SET_ToString(_in_ XRCM_JOB_SET *p_set);

PRVFUNC void CheckReleasingJobsConsistency(_in_ XRCM_JOB_SET *p_set, _in_ int tuner_id);

PRVFUNC XBOOL TUNER_USERS_FindJob(
	_in_ TUNER_USERS             *p_tuner_users,
	_in_ XRCM_JOB_HANDLE job_handle,
	_out_ int                             *p_set,
	_out_ int                             *p_position);

PRVFUNC XBOOL TUNER_USERS_IsValidTransition(
	_in_ RCM_USE_ASSIGNMENT_STATE old_state,
	_in_ RCM_USE_ASSIGNMENT_STATE new_state);

PRVFUNC XSTATUS PrinterTimer(ALARM_ABS *p_timer);

PRVFUNC XSTATUS PeriodicalStatusPrinter(XMSG *p_msg);

#endif

/*****************************************************************************\
   \Functions bodies
\*****************************************************************************/

PUBFUNC void RCM_PROJ_Init(void)
{
	XSTATUS stat = X_OK;
	int i,j;
#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
	int num_of_enabled_sr;
#endif

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_DEFINE_FUNC(RCM_PROJ_Init)

	static XRCM_JOB_HANDLE handles_buffer[MAX_NEEDED_TUNER_USERS];
	int handles_offset = 0;
	int set_index;
	int tuner_index;

	for (tuner_index = 0; tuner_index < MAX_TUNERS; ++tuner_index)
	{
		for (set_index = 0; set_index < MAX_TUNER_USERS_GROUPS; ++set_index)
		{
			TunerUsers[tuner_index].sets[set_index].max_jobs		= TunerUsersSetSizes[set_index];
			TunerUsers[tuner_index].sets[set_index].actual_num_jobs = 0;
			TunerUsers[tuner_index].sets[set_index].p_jobs			=
				&(handles_buffer[handles_offset]);
			handles_offset += TunerUsersSetSizes[set_index];
			XDEBUG_ASSERT(handles_offset <= MAX_NEEDED_TUNER_USERS);
		}
	}

	RCM_RegisterIoClient(PeriodicalStatusPrinter);

	PropsStringsBuffers[0].buffer	= SharedPropsStrings;
	PropsStringsBuffers[0].size		= sizeof(SharedPropsStrings) / sizeof(SharedPropsStrings[0]);

	PropsStringsBuffers[E_RCM_JOB_TYPE_RECORDING].buffer	= RecordingPropsStrings;
	PropsStringsBuffers[E_RCM_JOB_TYPE_RECORDING].size		= sizeof(RecordingPropsStrings) / sizeof(RecordingPropsStrings[0]);

	PropsStringsBuffers[E_RCM_JOB_TYPE_REVIEW_BUFFER].buffer	= RBPropsStrings;
	PropsStringsBuffers[E_RCM_JOB_TYPE_REVIEW_BUFFER].size		= sizeof(RBPropsStrings) / sizeof(RBPropsStrings[0]);

	PropsStringsBuffers[E_RCM_JOB_TYPE_LIVE].buffer = LivePropsStrings;
	PropsStringsBuffers[E_RCM_JOB_TYPE_LIVE].size	= sizeof(LivePropsStrings) / sizeof(LivePropsStrings[0]);

	for (i = 0; i < MAX_JOBS_RELEASING_SPECIFIC_RESOURCE; ++i)
	{
		releasing_jobs[i].releasing_job		= XRCM_JOB_HANDLE_ILLEGAL;
		releasing_jobs[i].reference_count	= 0;
		releasing_jobs[i].tuner_id			= -1;
	}

	max_release_iterations[LIVE_IDX]	= MAX_RELEASE_ITERATIONS_4_LIVE;
	max_release_iterations[REC_IDX]		= MAX_RELEASE_ITERATIONS_4_REC;
	max_release_iterations[RB_IDX]		= MAX_RELEASE_ITERATIONS_4_RB;
	max_release_iterations[DA_IDX]		= MAX_RELEASE_ITERATIONS_4_DA;

	num_releasing_jobs = 0;
#endif

	memset(InterestingCatalogProps, 0, sizeof(InterestingCatalogProps));

	for (i = 0; (unsigned) i < (sizeof(RecCatalogProps) / sizeof(RecCatalogProps[0])); ++i)
	{
		if (RecCatalogProps[i] < E_XCATALOG_PROP_INTERNAL_LAST)
		{
			XDEBUG_LOW_REPORT_2(0u, "Setting rec prop %s(#%d) as interesting",
								TYPE2STR_Xprop(RecCatalogProps[i]), RecCatalogProps[i]);
			InterestingCatalogProps[RecCatalogProps[i]] = 1;
		}
	}
	for (j = 0; (unsigned) j < (sizeof(TranscodeCatalogProps) / sizeof(TranscodeCatalogProps[0])); ++j)
	{
		if (TranscodeCatalogProps[j] < E_XCATALOG_PROP_INTERNAL_LAST)
		{
			XDEBUG_LOW_REPORT_2(0u, "Setting trans prop %s(#%d) as interesting",
								TYPE2STR_Xprop(TranscodeCatalogProps[j]), TranscodeCatalogProps[j]);
			InterestingCatalogProps[TranscodeCatalogProps[j]] = 1;
		}
	}

	XDEBUG_LOW_REPORT_3(0u, "All props size: %d rec size: %d trans size: %d ",
						E_XCATALOG_PROP_INTERNAL_LAST, i,j);

	job_prog_cache_pair.job_handle	= XRCM_JOB_HANDLE_ILLEGAL;
	job_prog_cache_pair.program_id	= XPROGRAM_ID_ILLEGAL;

	PROJ_ObcViewsConfig();

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
	stat = RCM_PROJ_GetNumOfSR(&num_of_enabled_sr);

	for(i = 0; i < E_RCM_RESERVED_JOB_TYPE_END; i++)
	{
		gs_reserved_job_config[i].no_of_jobs = 0;
	}
#if (defined XTVSER_FEATURE_CSER_ENABLE)
	gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_LIVE].no_of_jobs = 3;
	gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_FCZ].no_of_jobs = 0;
	gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_CSER].no_of_jobs = 2;
	gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_REC].no_of_jobs = num_of_enabled_sr;

    for(i = 0; i < E_RCM_RESERVED_JOB_TYPE_END; i++)
    {
        gs_total_no_reseved_jobs += gs_reserved_job_config[i].no_of_jobs;
    }
#else
    gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_LIVE].no_of_jobs = 1;
    gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_PIP].no_of_jobs  = 1;
    gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_IPC].no_of_jobs  = 3;
    gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_CD].no_of_jobs   = 2;
    gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_OIRB].no_of_jobs = 2;
    gs_reserved_job_config[E_RCM_RESERVED_JOB_TYPE_REC].no_of_jobs =  num_of_enabled_sr;

	for(i = 0; i < E_RCM_RESERVED_JOB_TYPE_END; i++)
	{
		gs_total_no_reseved_jobs += gs_reserved_job_config[i].no_of_jobs;
	}
#endif /* XTVSER_FEATURE_CSER_ENABLE */
#endif /* XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING | XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING */

}

PUBFUNC void RCM_PROJ_Run(void)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_Run)

	XSTATUS stat = X_OK;
	XUCHAR catalogName[] = "RCM_catalog";
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	int i=0;
#endif

	stat = XCATALOG_Open(&rcm_cat_handle, catalogName);

	if (stat != X_OK)
	{
		XDEBUG_ERROR_0(0u, "XCATALOG_Open status != X_OK, assuming no disk is avialable");
	}

	RCM_INTERNAL_DB_Open(&rcm_int_db_handle);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	//Moved it here
	memset(InterestingCatalogProps, 0, sizeof(InterestingCatalogProps));


	for(i = 0 ; (unsigned)i < (sizeof(RecCatalogProps)/sizeof(RecCatalogProps[0])) ; ++i)
	{
		if(RecCatalogProps[i] < E_XCATALOG_PROP_INTERNAL_LAST)
		{
			XDEBUG_LOW_REPORT_2(0u, "Setting rec prop %s(#%d) as interesting",
				TYPE2STR_Xprop(RecCatalogProps[i]), RecCatalogProps[i]);
			InterestingCatalogProps[RecCatalogProps[i]] = 1;
		}
	}
	for(i = 0 ; (unsigned)i < (sizeof(TranscodeCatalogProps)/sizeof(TranscodeCatalogProps[0])) ; ++i)
	{
		if(TranscodeCatalogProps[i] < E_XCATALOG_PROP_INTERNAL_LAST)
		{
			XDEBUG_LOW_REPORT_2(0u, "Setting trans prop %s(#%d) as interesting",
				TYPE2STR_Xprop(TranscodeCatalogProps[i]), TranscodeCatalogProps[i]);
			InterestingCatalogProps[TranscodeCatalogProps[i]] = 1;
		}
	}

#endif
}


/* Used to keep the compiler happy*/
PUBFUNC void RCM_ARGSUSED_PVOID(void *p)  /*__fn__*/
{
	p = p;
}

/* Used to keep the compiler happy*/
PUBFUNC void RCM_ARGSUSED_INT(XULONG i)       /*__fn__*/
{
	i = i;
}


PUBFUNC void RCM_PROJ_Close(void)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_Close)

	XSTATUS stat = X_OK;

	if (rcm_cat_handle != XCATHANDLE_ILLEGAL) {
		stat = XCATALOG_Close(rcm_cat_handle);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
                rcm_cat_handle = XCATHANDLE_ILLEGAL;
#endif

	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	memset(InterestingCatalogProps, 0, sizeof(InterestingCatalogProps));//SABITHA added here
#endif
	if (stat != X_OK)
	{
		XDEBUG_ERROR_0(0u, "XCATALOG_Close status != X_OK");
	}
}

PUBFUNC XSTATUS RCM_PROJ_JobGetProgId(
	_in_ XRCM_JOB_HANDLE job_handle,
	_out_ XPROGRAM_ID                             *p_prog_id)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_JobGetProgId)
	XSTATUS stat;

	/* Job info that matches given job handle */
	RCM_JOB_INFO job_info;

	/* safe init */
	*p_prog_id = XPROGRAM_ID_ILLEGAL;

	/* safe init */
	*p_prog_id = XPROGRAM_ID_ILLEGAL;

	stat = JOBS_GetJobInfo(job_handle, &job_info);
	XERR_OK_GO(stat);
	XDEBUG_HIGH_REPORT_0(0u, "get job info succeeded \n");

	if (job_info.job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		*p_prog_id = job_info.specific_info.recording_info.prog_id;
	}
	else if (job_info.job_type == E_RCM_JOB_TYPE_CDL)
	{
		*p_prog_id = job_info.specific_info.cdl_info.prog_id;
	}
	else
	{
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	if (stat != X_OK)
	{
		*p_prog_id = XPROGRAM_ID_ILLEGAL;
	}

	return stat;
}

PUBFUNC char const* type2str(_in_ RCM_JOB_TYPE type)
{
	switch (type)
	{
	case E_RCM_JOB_TYPE_RECORDING:
		return "recording";
	case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		return "review buffer";
	case E_RCM_JOB_TYPE_LIVE:
		return "live";
	case E_RCM_JOB_TYPE_DATA_ACQUISITION:
		return "DA";
	default:;
	}     /* switch */

	/* for compilation */
	return "unknown type";
}
/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetConId(
	_in_ XRCM_JOB_HANDLE job,
	_out_ XCONNID                                 *p_conid)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetConId)

	XSTATUS stat = X_OK;
	RCM_JOB								*p_job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	resource_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_JOB_TYPE						job_type;
	RCM_RESOURCE_INSTANCE_ID			instance_id;
	XULONG								epg_id;
	XLOCATOR							live_locator;
	XFRONTEND_TYPE						frontend_type;

	*p_conid = E_XCONNID_UNDEF;

	stat = JOBS_GetJobByHandle(job, &p_job);
	XERR_GO(stat == X_OK);

	stat = JOB_GetType(p_job, &job_type);
	XERR_GO(stat == X_OK);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    if(job_type == E_RCM_JOB_TYPE_TRANSCODE)
    {
        stat = JOB_GetCurrentAssignment(p_job, &resource_set);
        XERR_GO(stat == X_OK);

        resource_id.host_id         = RCM_HOST_ID_ILLEGAL;
        resource_id.instance_id     = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
        resource_id.resource_type   = F_RCM_RESOURCE_TYPE_DECODER;

        /* Extract the tuner assignment of the job. */
        stat = RESOURCES_SET_FindResource(&resource_set, &resource_id, &p_resource);
        XERR_OK_AB(stat);

        /* Ensure that the job has decoder assingment. */
        XDEBUG_ASSERT(p_resource != XNULL);
        XDEBUG_ASSERT(p_resource->num_uses == 1);
        XDEBUG_ASSERT(p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_DECODER_TRIVIAL);
            /*con id for the job type E_RCM_JOB_TYPE_TRANSCODE*/
            *p_conid = E_XCONNID_TRANSCODING;
        return stat;
    }
#endif
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
#ifdef  XTVSER_FEATURE_RBSTREAMING_SUPPORT
        if(job_type == E_RCM_JOB_TYPE_STREAMING)
        {
            XULONG  streaming_type;
            XULONG  tuner_instance=0;
            XULONG  decoder_instance=0;

            stat = RCM_FW_UTIL_GetUI32Property (p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &streaming_type);
            XERR_OK_AB(stat);

            if( streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
            {
                stat = JOB_GetCurrentAssignment(p_job, &resource_set);
                if(resource_set.num_assignments==2)
                {
                    if(resource_set.resource_assignments[0].resource_identifier.resource_type==F_RCM_RESOURCE_TYPE_TUNER)
                    {
                        tuner_instance = resource_set.resource_assignments[0].resource_identifier.instance_id;
                    }
                    else if(resource_set.resource_assignments[0].resource_identifier.resource_type==F_RCM_RESOURCE_TYPE_DECODER)
                    {
                        decoder_instance = resource_set.resource_assignments[0].resource_identifier.instance_id;
                    }

                    if(resource_set.resource_assignments[1].resource_identifier.resource_type==F_RCM_RESOURCE_TYPE_TUNER)
                    {
                        tuner_instance = resource_set.resource_assignments[1].resource_identifier.instance_id;
                    }
                    else if(resource_set.resource_assignments[1].resource_identifier.resource_type==F_RCM_RESOURCE_TYPE_DECODER)
                    {
                        decoder_instance = resource_set.resource_assignments[1].resource_identifier.instance_id;
                    }   
                }

                if((tuner_instance==1)&&(decoder_instance==2))
                {
                    *p_conid = E_XCONNID_T1_LIVE2_STREAMING;
                }
                else if((tuner_instance==1)&&(decoder_instance==3))
                {
                    *p_conid = E_XCONNID_T1_LIVE3_STREAMING;
                }
                else if((tuner_instance==2)&&(decoder_instance==2))
                {
                    *p_conid = E_XCONNID_T2_LIVE2_STREAMING;
                }
                else if((tuner_instance==2)&&(decoder_instance==3))
                {
                    *p_conid = E_XCONNID_T2_LIVE3_STREAMING;                
                }
                else if((tuner_instance==3)&&(decoder_instance==2))
                {
                    *p_conid = E_XCONNID_T3_LIVE2_STREAMING;                
                }
                else if((tuner_instance==3)&&(decoder_instance==3))
                {
                    *p_conid = E_XCONNID_T3_LIVE3_STREAMING;                
                }
                else if((tuner_instance==4)&&(decoder_instance==2))
                {
                    *p_conid = E_XCONNID_T4_LIVE2_STREAMING;                
                }
                else if((tuner_instance==4)&&(decoder_instance==3))
                {
                    *p_conid = E_XCONNID_T4_LIVE3_STREAMING;                
                }
                else if((tuner_instance==5)&&(decoder_instance==2))
                {
                    *p_conid = E_XCONNID_T5_LIVE2_STREAMING;                
                }
                else if((tuner_instance==5)&&(decoder_instance==3))
                {
                    *p_conid = E_XCONNID_T5_LIVE3_STREAMING;                
                }
                else if((tuner_instance==6)&&(decoder_instance==2))
                {
                    *p_conid = E_XCONNID_T6_LIVE2_STREAMING;                
                }
                else if((tuner_instance==6)&&(decoder_instance==3))
                {
                    *p_conid = E_XCONNID_T6_LIVE3_STREAMING;                
                }
                return stat;
            }
            else if (streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE)
            {
                stat = JOB_GetCurrentAssignment(p_job, &resource_set);
                if(resource_set.num_assignments==1)
                {
                    if(resource_set.resource_assignments[0].resource_identifier.resource_type==F_RCM_RESOURCE_TYPE_TUNER)
                    {
                        tuner_instance = resource_set.resource_assignments[0].resource_identifier.instance_id;
                    }
                }

                if(tuner_instance==1)
                {
                    *p_conid = E_XCONNID_T1_LIVEHTTP;
                }
                else if(tuner_instance==2)
                {
                    *p_conid = E_XCONNID_T2_LIVEHTTP;
                }
                else if(tuner_instance==3)
                {
                    *p_conid = E_XCONNID_T3_LIVEHTTP;
                }
                else if(tuner_instance==4)
                {
                    *p_conid = E_XCONNID_T4_LIVEHTTP;
                }
                else if(tuner_instance==5)
                {
                    *p_conid = E_XCONNID_T5_LIVEHTTP;
                }
                else if(tuner_instance==6)
                {
                    *p_conid = E_XCONNID_T6_LIVEHTTP;
                }
                else if(tuner_instance==7)
                {
                    *p_conid = E_XCONNID_T7_LIVEHTTP;
                }
                else if(tuner_instance==8)
                {
                    *p_conid = E_XCONNID_T8_LIVEHTTP;
                }
                else if(tuner_instance==9)
                {
                    *p_conid = E_XCONNID_T9_LIVEHTTP;
                }
                else if(tuner_instance==10)
                {
                    *p_conid = E_XCONNID_T10_LIVEHTTP;
                }
                else if(tuner_instance==11)
                {
                    *p_conid = E_XCONNID_T11_LIVEHTTP;
                }
                else if(tuner_instance==12)
                {
                    *p_conid = E_XCONNID_T12_LIVEHTTP;
                }
                else if(tuner_instance==13)
                {
                    *p_conid = E_XCONNID_T13_LIVEHTTP;
                }
                else if(tuner_instance==14)
                {
                    *p_conid = E_XCONNID_T14_LIVEHTTP;
                }
                else if(tuner_instance==15)
                {
                    *p_conid = E_XCONNID_T15_LIVEHTTP;
                }
                else if(tuner_instance==16)
                {
                    *p_conid = E_XCONNID_T16_LIVEHTTP;
                }

                return stat;
            }
        }
#endif
		if(job_type == E_RCM_JOB_TYPE_CONTENT_STREAM)
		{
			stat = JOB_GetCurrentAssignment(p_job, &resource_set);
            XERR_GO(stat == X_OK);

            resource_id.host_id         = RCM_HOST_ID_ILLEGAL;
            resource_id.instance_id     = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
            resource_id.resource_type   = F_RCM_RESOURCE_TYPE_DECODER;

            /* Extract the tuner assignment of the job. */
            stat = RESOURCES_SET_FindResource(&resource_set, &resource_id, &p_resource);
            XERR_OK_AB(stat);

            /* Ensure that the job has decoder assingment. */
            XDEBUG_ASSERT(p_resource != XNULL);
            XDEBUG_ASSERT(p_resource->num_uses == 1);
            XDEBUG_ASSERT(p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_DECODER_TRIVIAL);
                /*con id is not specific to the resource instances, basically it is particuar to
                the type of jobs*/
                /*con id for the job type E_RCM_JOB_TYPE_CONTENT_STREAM*/
                *p_conid = E_XCONNID_CONTENT_STREAMING;
            return stat;
        }
#endif

	stat = JOB_GetCurrentAssignment(p_job, &resource_set);
	XERR_GO(stat == X_OK);

	resource_id.host_id			= RCM_HOST_ID_ILLEGAL;
	resource_id.instance_id		= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;

	/* Extract the tuner assignment of the job. */
	stat = RESOURCES_SET_FindResource(&resource_set, &resource_id, &p_resource);
	XERR_OK_AB(stat);

	/* Ensure that the job has tuenr assingment. */
	XDEBUG_ASSERT(p_resource != XNULL);
	XDEBUG_ASSERT(p_resource->num_uses == 1);
	XDEBUG_ASSERT(p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL);

	instance_id = (p_resource->resource_identifier.instance_id)%4;
	instance_id = (instance_id==0)?4:instance_id;

	stat = JOB_GetFrontEndType(p_job, &frontend_type);
	XERR_OK_AB(stat);

	if (frontend_type == XHTTP_FRONTEND)
	{
		switch (job_type)
		{
		case E_RCM_JOB_TYPE_RECORDING:
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			*p_conid = E_XCONNID_OTT_ABR1_RECORD;
			break;

		case E_RCM_JOB_TYPE_LIVE:
			*p_conid = E_XCONNID_OTT_ABR1_LIVE1;
			break;

		default:
			XDEBUG_ASSERT_ZERO("Illegal job type\n");
			break;
		}
	}
	else
	{
		switch (job_type)
		{
		case E_RCM_JOB_TYPE_RECORDING:
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			switch (instance_id)
			{
			case 1:
				*p_conid = E_XCONNID_T1_RECORD;
				break;
			case 2:
				*p_conid = E_XCONNID_T2_RECORD;
				break;
			case 3:
				*p_conid = E_XCONNID_T3_RECORD;
				break;
			case 4:
				*p_conid = E_XCONNID_T4_RECORD;
				break;
			default:
				XDEBUG_ASSERT_ZERO("Illegal instance id when job type is RECORDING || RB\n");
			}
			break;
		case E_RCM_JOB_TYPE_LIVE:
			stat = JOB_GetAssociatedDisplay(p_job, &live_locator);
			XERR_AB(stat == X_OK);
			epg_id = live_locator.type.decoder.decoder_id;
			switch (epg_id)
			{
			case 0:
				switch (instance_id)
				{
				case 1:
					*p_conid = E_XCONNID_T1_LIVE1;
					break;
				case 2:
					*p_conid = E_XCONNID_T2_LIVE1;
					break;
				case 3:
					*p_conid = E_XCONNID_T3_LIVE1;
					break;
				case 4:
					*p_conid = E_XCONNID_T4_LIVE1;
					break;
				default:
					/* for query only purposes UNDEF is returned in
					   such a case */
					*p_conid = E_XCONNID_UNDEF;
				}
				break;
			case 1:
				switch (instance_id)
				{
				case 1:
					*p_conid = E_XCONNID_T1_LIVE2;
					break;
				case 2:
					*p_conid = E_XCONNID_T2_LIVE2;
					break;
				case 3:
					*p_conid = E_XCONNID_T3_LIVE2;
					break;
				case 4:
					*p_conid = E_XCONNID_T4_LIVE2;
					break;
				default:
					/* for query only purposes UNDEF is returned in
					   such a case */
					*p_conid = E_XCONNID_UNDEF;
				}
				break;
			  case 2:
				switch (instance_id)
				{
				case 1:
					*p_conid = E_XCONNID_T1_LIVE2;
					break;
				case 2:
					*p_conid = E_XCONNID_T2_LIVE2;
					break;
				case 3:
					*p_conid = E_XCONNID_T3_LIVE2;
					break;
				case 4:
					*p_conid = E_XCONNID_T4_LIVE2;
					break;
				default:
					/* for query only purposes UNDEF is returned in
					   such a case */
					*p_conid = E_XCONNID_UNDEF;
				}
				break;
			default:
				XDEBUG_ASSERT_ZERO("Illegal EPG id when job type is LIVE\n");
			}
			break;

		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			switch (instance_id)
			{
			case 1:
				*p_conid = E_XCONNID_T1_DTUNE;
				break;
			case 2:
				*p_conid = E_XCONNID_T2_DTUNE;
				break;
			case 3:
				*p_conid = E_XCONNID_T3_DTUNE;
				break;
			case 4:
				*p_conid = E_XCONNID_T4_DTUNE;
				break;
			default:
				/* for query only purposes UNDEF is returned in
				   such a case */
				*p_conid = E_XCONNID_UNDEF;
			}
			break;
		default:
			XDEBUG_ASSERT_ZERO("Illegal job type\n");
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_SetCached(_in_ JOB_SEARCH_DATA        *p_search_data,
								   _in_ XRCM_JOB_SET                *p_job_set)
{
	/*XDEBUG_DEFINE_FUNC(RCM_PROJ_SetCached)*/
	/* currently caching is only used for finding a job by program id */
	if (p_search_data->type == E_SEARCH_TYPE_RECORDING_BY_PROG_ID &&
		p_job_set->actual_num_jobs == 1)
	{
		job_prog_cache_pair.program_id	= p_search_data->info.program_id;
		job_prog_cache_pair.job_handle	= *(p_job_set->p_jobs);
	}

	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetCached(
	_in_ JOB_SEARCH_DATA        *p_search_data,
	_out_ XRCM_JOB_SET                *p_job_set,
	_out_ XBOOL                                           *p_is_cached)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetCached)

	RCM_JOB * p_current_job;
	XSTATUS stat = X_OK;
	*p_is_cached = XFALSE;

	/* currently caching is only used for finding a job by program id */
	if (p_search_data->type != E_SEARCH_TYPE_RECORDING_BY_PROG_ID)
		return X_OK;

	if (job_prog_cache_pair.program_id == p_search_data->info.program_id)
	{
		/* Check if the cached handle is still valid
		   (might be invalid - after TransferOwnership - where a new rec job is created for the same prog-id) */
		stat = JOBS_GetJobByHandle(job_prog_cache_pair.job_handle, &p_current_job);
		if (stat == X_OK)
		{
			*(p_job_set->p_jobs)		= job_prog_cache_pair.job_handle;
			p_job_set->actual_num_jobs	= 1;
			p_job_set->is_all			= XTRUE;
			*p_is_cached				= XTRUE;
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u,
								"A cached job 0x%x for prog_id %d is not valid anymore. Ignore it, and search for a valid one.", job_prog_cache_pair.job_handle, job_prog_cache_pair.program_id);
			/* No need to clean cache. it will be overridden anyway soon, by other prog-id's job */
		}
	}
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_CreateDummyJob(
	_in_	RCM_JOB_TYPE			job_type,
	_in_	XPROGRAM_ID				prog_id,
	_in_	XCLIENT_ID				client_handle,
	_out_	XRCM_JOB_HANDLE 		*p_job_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_CreateDummyJob)

	XSTATUS stat = XSTATUS_OK;

	RCM_JOB_PARAMS_HANDLE	pbag_handle = RCM_JOB_PARAMS_HANDLE_ILLEGAL;

	stat = RCM_CreateJobParams(&pbag_handle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobType(pbag_handle, job_type);
	XERR_OK_AB(stat);

	stat = RCM_SetJobClientHandle(pbag_handle, client_handle);
	XERR_OK_AB(stat);

	stat = RCM_SetJobProgId(pbag_handle, prog_id);
	XERR_OK_AB(stat);

	stat = RCM_CreateJobWithParams(pbag_handle, p_job_handle);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(*p_job_handle != XRCM_JOB_HANDLE_ILLEGAL);

	XDEBUG_EXIT_POINT;

	if ( pbag_handle != RCM_JOB_PARAMS_HANDLE_ILLEGAL )
	{
		RCM_ReleaseJobParams(pbag_handle);
	}

	XDEBUG_LOW_REPORT_3(0u, "Dummy job [0x%x] of Job_type [%d] is created STAT: %s",
								*p_job_handle, job_type, (stat == X_OK)?"OK":"ERROR");

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_FindJobs(
	_in_ JOB_SEARCH_DATA        *p_search_data,
	_out_ XRCM_JOB_SET                *p_job_set)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_FindJobs)

	XSTATUS stat;
	XBOOL is_cached;
	stat = RCM_PROJ_GetCached(p_search_data, p_job_set, &is_cached);
	XERR_GO(stat == X_OK);

	if (!is_cached)
	{
		switch (p_search_data->type)
		{
		case E_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION:
			XDEBUG_LOW_REPORT_0(0u, "Not implemented yet");
			break;
		case E_SEARCH_TYPE_RECORDING_BY_PROG_ID:
			XDEBUG_HIGH_REPORT_1(0u,
								 "Searching prog_id %d", p_search_data->info.program_id);
			stat = RCM_FindJobByProgId(p_search_data, p_job_set);
			XERR_AB(stat == X_OK);
			break;

		case E_SEARCH_TYPE_JOB_BY_LOCATOR:
			   XDEBUG_HIGH_REPORT_0(0u, "Searching job by locator");
			   stat = RCM_FindJobByLocator(p_search_data, p_job_set);
			   XERR_AB(stat == XSTATUS_OK);
			   break;

		default:
			XDEBUG_ASSERT_ZERO("Illegal query type");
			break;
		}         /* switch */

		/* new data found - refresh cache*/
		stat = RCM_PROJ_SetCached(p_search_data, p_job_set);
		XERR_GO(stat == X_OK);
	}
	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_FindJobByProgID(
	_in_ XPROGRAM_ID id,
	_out_ XRCM_JOB_HANDLE *p_job_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_FindJobByProgID)

	XSTATUS stat = X_OK;
	JOB_SEARCH_DATA job_search;
	XRCM_JOB_SET	job_set;

	/* init */
	*p_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	job_set.p_jobs		= p_job_handle;
	job_set.max_jobs	= 1;

	/* finding the initiating job */
	job_search.type				= E_SEARCH_TYPE_RECORDING_BY_PROG_ID;
	job_search.info.program_id	= id;
	stat						= RCM_FindJobByProgId(&job_search, &job_set);
	XERR_AB(stat == X_OK && job_set.actual_num_jobs <= 1);

	if (job_set.actual_num_jobs == 1)
	{
		*p_job_handle = job_set.p_jobs[0];
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_CompareJobs(
	_in_ RCM_JOB_COMPARE_TYPE compare_type,
	_in_ XRCM_JOB_HANDLE job1,
	_in_ RCM_JOB_COMPARE_INFO    *p_info1,
	_in_ XRCM_JOB_HANDLE job2,
	_in_ RCM_JOB_COMPARE_INFO    *p_info2,
	_out_ int                     *p_result)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_CompareJobs)

	XSTATUS stat = X_OK;

	stat = CP_CompareJobsWithInfo(compare_type, job1, p_info1, job2, p_info2, p_result);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
extern XTUNER_CFG_INFO	tuner_cfg_info[MAX_TUNERS];
XULONG                  ui32NumOfEnabledTuners    = 0;
XBOOL                   gs_is_live_tuner_reserved = XFALSE;

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetNumEnabledTuners(
	_out_ int                                              *p_num_avialable_tuners)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetNumEnabledTuners)

	* p_num_avialable_tuners = ui32NumOfEnabledTuners;

	XDEBUG_LOW_REPORT_1(0u, "Num enabled tuners is %d", *p_num_avialable_tuners);

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_SetNumEnabledTuners(
	XULONG num_enabled_tuners)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_SetNumEnabledTuners)

	XSTATUS stat = X_OK;
	XULONG						current_enabled_tuners = 0;
	RCM_RESOURCE_UPDATE_INFO	update_info;
	XULONG						i = 0;

	stat = RCM_PROJ_GetNumEnabledTuners((int *) &current_enabled_tuners);
	XERR_OK_AB(stat);

	update_info.resource_identifier.host_id			= RCM_SINGLE_HOST;
	update_info.resource_identifier.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;

	/* If RCM needs to enable some more tuners */
	if (num_enabled_tuners > current_enabled_tuners)
	{
		for (i = current_enabled_tuners; i < num_enabled_tuners; ++i)
		{
			update_info.event							= E_RCM_RESOURCE_UPDATE_EVENT_ENABLED;
			update_info.resource_identifier.instance_id = i + 1;
			stat										= RCM_UpdateResource(&update_info);
			XDEBUG_LOW_REPORT_1(0u, "RCM_UpdateResource [%d]\n", stat);
			XERR_OK_AB(stat);

			XDEBUG_LOW_REPORT_1(0u, "Tuner instance %d is now enable", i + 1);
		}
		ui32NumOfEnabledTuners = num_enabled_tuners;
	}
	/* If RCM needs to disable some tuners */
	else if (num_enabled_tuners < current_enabled_tuners)
	{
		for (i = current_enabled_tuners; i > num_enabled_tuners; --i)
		{
			update_info.event = E_RCM_RESOURCE_UPDATE_EVENT_DISABLED;
			/* disable first the tuner with highest instance id (which was the last to be enabled) */
			update_info.resource_identifier.instance_id = i;
			stat										= RCM_UpdateResource(&update_info);
			XDEBUG_LOW_REPORT_1(0u, "Tuner instance %d is now disable", i);
			XERR_OK_AB(stat);
		}
		ui32NumOfEnabledTuners = num_enabled_tuners;
	}
	/* num_enabled_tuners == current_enabled_tuners */
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Number of requested enabled tuenr is equal to current enable tuenrs which is %d", current_enabled_tuners);
	}


	XDEBUG_EXIT_POINT;

	return stat;
}

PUBFUNC XSTATUS RCM_PROJ_GetNumOfSR(_out_ int *p_num_of_enabled_sr)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetNumOfSR)
	XSTATUS stat = X_OK;
	XULONG  num_of_enabled_sr;

	/* Get the default value of SR from XSETUP */
	stat = XSETUP_GetMaxSR(&num_of_enabled_sr);
	*p_num_of_enabled_sr = (int)num_of_enabled_sr;

	XDEBUG_LOW_REPORT_2(0u, "RCM_PROJ_GetNumOfSR, max sr = %d and stat = %d ", *p_num_of_enabled_sr, stat);

	if ((stat == X_OK) && (*p_num_of_enabled_sr == 0))
	{
#ifdef MW_MAX_SR
		*p_num_of_enabled_sr = MW_MAX_SR;

#else
		*p_num_of_enabled_sr = MAX_TUNERS;
#endif  /*MW_MAX_SR*/
	}

	/* if the value is not initalized then set max tuner as max sr */
	if (stat == XSTATUS_NOT_INITIALIZED)
	{
		/* In case of Viasat DTT inspite of MAX_TUNERS hardcode the value */
#ifdef MW_MAX_SR
		*p_num_of_enabled_sr = MW_MAX_SR;
#else
		*p_num_of_enabled_sr = MAX_TUNERS;
#endif  /*MW_MAX_SR*/
		stat = X_OK;
	}
	/* If the box is yet to enter into PVR mode then return as 1 tuner is enabled */
	else if (stat == XSTATUS_PVR_NOT_ENABLED)
	{
		*p_num_of_enabled_sr	= 1;
		stat					= X_OK;
	}
	else if (stat != X_OK)
	{
		XDEBUG_LOW_REPORT_1(0u, "Error returned from xsetup stat[%d]", stat);
	}

	return stat;
}

XSTATUS RCM_PROJ_GetNumOfSROnFrontendType(XFRONTEND_TYPE currentJobFrontEndType, _out_ int *p_num_of_enabled_sr)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetNumOfSROnFrontendType)
	XSTATUS stat = X_OK;
	XSTATUS prev_stat = X_OK;
	XULONG num_of_enabled_sr =0;

	int		i;

	stat = XSETUP_GetMaxSRforFrontEnd(currentJobFrontEndType, &num_of_enabled_sr);
	*p_num_of_enabled_sr = (int)num_of_enabled_sr;

	if ((stat == XSTATUS_NOT_INITIALIZED) || (stat == XSTATUS_PVR_NOT_ENABLED) || ((stat == X_OK) && (*p_num_of_enabled_sr == 0)))
	{
		prev_stat = stat;
		for (i = 0; i < MAX_TUNERS; i++)
		{
			if (tuner_cfg_info[i].frontend_type == currentJobFrontEndType &&
				tuner_cfg_info[i].tuner_enabled == XTRUE)
			{
				++(*p_num_of_enabled_sr);
			}
		}

		if ((prev_stat == XSTATUS_PVR_NOT_ENABLED) && (*p_num_of_enabled_sr != 0))
		{
			*p_num_of_enabled_sr = 1;
		}
		/*if the stat is XSTATUS_NOT_INITIALIZED or XSTATUS_PVR_NOT_ENABLED
		   initializt the stat to X_OK, and the p_num_of_enabled_sr is already
		   initialized to zero*/
		stat = X_OK;
	}
	else if (stat != X_OK)
	{
		XDEBUG_LOW_REPORT_1(0u, "Error returned from xsetup stat[%d]", stat);
	}

	return stat;
}

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)

PUBFUNC XSTATUS RCM_PROJ_GetMaxNumOfDecoders(_out_ XULONG *p_max_num_of_decoders)
{
    XDEBUG_DEFINE_FUNC(RCM_PROJ_GetMaxNumOfDecoders)
	XSTATUS stat = X_OK;
    /*call Xsetup API and get the value*/
    stat = XSETUP_GetMaxNumOfDecoders(p_max_num_of_decoders);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}
PUBFUNC XSTATUS RCM_PROJ_GetNumOfDecodersReservedForLocalLive(_out_ XULONG *p_num_of_reserved_decoders)
{
    XDEBUG_DEFINE_FUNC(RCM_PROJ_GetNumOfDecodersReservedForLocalLive)
	XSTATUS stat = X_OK;

    /*call Xsetup API and get the value*/
    stat = XSETUP_GetNumOfDecodersReservedForLocalLive(p_num_of_reserved_decoders);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS RCM_PROJ_GetNumOfDecodersForRemoteClients(_out_ XULONG *p_num_of_decoders)
{
    XDEBUG_DEFINE_FUNC(RCM_PROJ_GetNumOfDecodersForRemoteClients)
	XSTATUS stat = X_OK;

    /*call Xsetup API and get the value*/
    stat = XSETUP_GetNumOfDecodersForTranscodingActivity(p_num_of_decoders);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_PROJ_AddServiceToTuneOptionsList(
	_in_ XRCM_JOB_HANDLE job_handle,
	_in_ XRCM_TUNE_OPTIONS       *p_tune_options,
	_in_ XRCM_JOB_HANDLE     *p_options_jobs)
/*!<
   \Description: Adds the service corresponding to the given job in the tune option
   list only if the service is not already in the list.
   \Parameters:
   \- job_handle : Handle to the job to add the service of.
   \- p_tune_options : The tune option list to be filled
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
   \Assumption: job_handle points to a valid job
 \*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_AddJobToTuneOptionsList)

	XSTATUS stat = X_OK;
	int				i = 0;
	RCM_JOB			*p_current_job;
	XLOCATOR_EVENT	loc_event;
	XLOCATOR		source_locator;
	XBOOL			is_same		= XFALSE;
	XBOOL			to_be_added = XTRUE;
	XBOOL			is_null		= XFALSE;

	/* TBD - unecessary? */
	XDEBUG_ASSERT(p_tune_options);

	/* Check and maybe add only if the array is not already full */
	if (p_tune_options->tune_options_num < XRCM_MAX_TUNE_OPTIONS)
	{
		p_tune_options->state = E_XRCM_TUNE_OPTION_STATE_SPECIFIC_OPTIONS;

		/* Get the locator of the given job */
		stat = JOBS_GetJobByHandle(job_handle, &p_current_job);
		XERR_AB(stat == X_OK);

		/* get the job source */
		stat = JOB_GetEvent(p_current_job, &loc_event, &is_null);
		XERR_AB(stat == X_OK);
		XDEBUG_ASSERT(is_null == XFALSE);

		stat = XMW_LOCATOR_MakeFromLocatorEvent_External(&loc_event, &source_locator);
		XERR_AB(stat == X_OK);

		/* Check over all existing options if the current locator should be entered or not */
		for (i = 0; i < p_tune_options->tune_options_num; ++i)
		{
			stat = XMW_LOCATOR_IsSame(&p_tune_options->tune_options_list[i], &source_locator, &is_same);
			XERR_AB(stat == X_OK);

			if (is_same == XTRUE)
			{
				/* This locator is already in */
				to_be_added = XFALSE;
				break;
			}
		}         /* End of loop over the existing options */

		if (to_be_added == XTRUE)
		{
			stat = XMW_LOCATOR_Copy(&p_tune_options->tune_options_list[i],
									&source_locator);
			XERR_AB(stat == X_OK);

			if (p_options_jobs != XNULL)
			{
				p_options_jobs[p_tune_options->tune_options_num] = job_handle;
			}

			(p_tune_options->tune_options_num)++;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PROJ_FUNC_IsJobAllowImmTuning(
	_in_ XRCM_JOB_HANDLE job_handle,
	_out_ XBOOL                           *p_is_logically_holding)
/*!<
   \Description: The function tells if the job_handle allows immediate tuning
   on its service. This function returns XTRUE if both conditions apply:
        1. job_handle is a logical holder
        2. job_handle is not exclusive
   \Parameters:
   \- job_handle : Handle to the job to be checked.
   \- is_logically_holding : True if the job allows an immediate tuning,
                 false otherwise.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
   \Assumption: job_handle points to a recording job
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PROJ_FUNC_IsJobAllowImmTuning)

	XSTATUS stat = X_OK;
	RCM_JOB							*p_job;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;
	XBOOL							is_logically_holding = XFALSE;
	RCM_JOB_TYPE					job_type;

	/* init */
	*p_is_logically_holding = XFALSE;

	/* data for checking whether job is assigned or pending on a tuner */
	res_association.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;
	res_association.use_type		= E_RCM_USE_TYPE_TUNER_TRIVIAL;
	res_association.use_states[0]	= E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	res_association.use_states[1]	= E_RCM_USE_ASSIGNMENT_STATE_PENDING;
	res_association.num_states		= 2;

	/* see assumptions - it is assumed that the handle is of a valid job */
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	stat = JOB_IsAssociatedWithResource(p_job, &res_association,
										&is_logically_holding, XNULL, XNULL);

	if (is_logically_holding == XTRUE)
	{
		XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);
		*p_is_logically_holding = CAST2BOOL(!TUNER_IsExclusiveRecording(p_job));
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


PRVFUNC XSTATUS RCM_PROJ_CheckConflict(_in_ XBOOL is_check_ahead,
									   _in_ XBOOL is_exclusive,
									   _in_ XLOCATOR                                *p_source,
									   _in_ XLOCATOR                                *p_dest,
									   _out_ XRCM_CONFLICT_HANDLE    *p_conflict_handle)
/*!<
   \Description: Check if there is a conflict according to the given parameters:
   \Parameters:
   \- is_check_ahead : XTRUE if the check should be done with check ahead (1 min)
   \- is_exclusive: XTRUE if the check should be done with exclusive strategy (on the live to check)
   \- p_source: the source locator to check the conflict on
   \- p_dest: the destination locator
   \- p_conflict_handle : The returned conflict handle
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckConflict)

	XSTATUS stat = X_OK;
	XRCM_CONFLICT_PARAMS_HANDLE conflict_pbag_handle;
	XRCM_STRATEGY_VAL			conflict_strategy	= E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD;
	XPVR_LIVE_STRATEGY			live_strategy		= F_XPVR_LIVE_STRATEGY_MONITOR;
	XBOOL						is_conflict			= XFALSE;

	*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	if (is_check_ahead == XTRUE)
	{
		conflict_strategy = E_XRCM_STRATEGY_VAL_CHECK_AHEAD_DONT_IGNORE_CONFLICT_WHEN_RECORDING_ON_SAME_SERVICE;
	}

	if (is_exclusive == XTRUE)
	{
		live_strategy |= F_XPVR_LIVE_STRATEGY_EXCLUSIVE;
	}

	/* Full the conflict pbag */
	stat = XRCM_CreateConflictParams(&conflict_pbag_handle);
	XERR_OK_AB(stat);

	stat = XRCM_SetConflictType(conflict_pbag_handle, E_XRCM_TYPE_TUNER_IMMEDIATE);
	XERR_OK_AB(stat);

	stat = XRCM_SetConflictStrategy(conflict_pbag_handle, conflict_strategy);
	XERR_OK_AB(stat);

	stat = XRCM_SetLiveSource(conflict_pbag_handle, p_source);
	XERR_OK_AB(stat);

	stat = XRCM_SetLiveDestination(conflict_pbag_handle, p_dest);
	XERR_OK_AB(stat);

	stat = XRCM_SetLiveStrategy(conflict_pbag_handle, live_strategy);
	XERR_OK_AB(stat);

	stat = XRCM_SetLivePriority(conflict_pbag_handle, E_JOB_PRIORITY_LIVE_VIEWING);
	XERR_OK_AB(stat);

	/* check conflict */
	stat = XRCM_GetConflictHandle(conflict_pbag_handle, rcm_xclient_id, p_conflict_handle, &is_conflict);
	XERR_OK_AB(stat);

	stat = XRCM_ReleaseConflictParams(conflict_pbag_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS RCM_PROJ_GetAffectingJobs(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
										  _out_ XRCM_JOB_SET                    *p_job_set)
/*!<
   \Description: Given a conflict handle that is not XRCM_CONFLICT_HANDLE_ILLEGAL, the function
   returns in the job set all the affecting jobs of the conflict, such that all the returned jobs
   have different services (for optimizations in conflict checks later).
   \Parameters:
   \- conflict_handle : Handle to the conflict.
   \- p_job_set : The set of job to return
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
   \Assumption: conflict_handle is not XRCM_CONFLICT_HANDLE_ILLEGAL
 \*---------------------------------------------------------------------------*/


{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetAffectingJobs)

	XSTATUS stat = X_OK;
	XRCM_SESSION_HANDLE session_handle	= XRCM_SESSION_HANDLE_ILLEGAL;
	XRCM_QUERY_HANDLE	query_handle	= XRCM_QUERY_HANDLE_ILLEGAL;
	int					num_of_jobs		= 0;

	stat = XRCM_BeginConflictSession(conflict_handle, rcm_xclient_id, &session_handle);
	XERR_AB(stat == X_OK);

	stat = XRCM_OpenQuery(conflict_handle, session_handle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XFALSE /* consider resolution */, &query_handle);
	XERR_AB(stat == X_OK);

	stat = XRCM_QueryGetNumJobs(conflict_handle, session_handle, query_handle, 0, &num_of_jobs);
	XERR_AB(stat == X_OK);

	XERR_AB(num_of_jobs > 0);

	p_job_set->max_jobs = num_of_jobs;

	stat = XRCM_QueryGetNextJobs(conflict_handle, session_handle, query_handle, p_job_set);
	XERR_AB(stat == X_OK);

	stat = XRCM_CloseQuery(conflict_handle, session_handle, query_handle);
	XERR_AB(stat == X_OK);

	stat = XRCM_EndConflictSession(conflict_handle, rcm_xclient_id, session_handle);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS RCM_PROJ_GetAffectingLocators(_in_ XRCM_JOB_SET    *p_job_set,
											  _out_ LOCATOR_SET             *p_loc_set)
/*!<
   \Description: Given a job set, the function returns a Locator set, which contains
   no more than once each relevant locator.
   \Parameters:
   \- p_job_set : The job set.
   \- p_loc_set : The locator set optimized to return
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetAffectingLocators)

	XSTATUS stat = X_OK;
	XBOOL			is_same = XFALSE;
	int				i		= 0;
	int				j		= 0;
	RCM_JOB			*p_job;
	XLOCATOR_EVENT	loc_event;
	XLOCATOR		source_locator;
	XBOOL			is_null = XFALSE;

	/* Init number of locator events */
	p_loc_set->num = 0;

	for (i = 0; i < p_job_set->actual_num_jobs; ++i)
	{
		stat = JOBS_GetJobByHandle(p_job_set->p_jobs[i], &p_job);
		XERR_AB(stat == X_OK);

		/* get the job source */
		stat = JOB_GetEvent(p_job, &loc_event, &is_null);
		XERR_AB(stat == X_OK);
		XDEBUG_ASSERT(is_null == XFALSE);

		stat = XMW_LOCATOR_MakeFromLocatorEvent_External(&loc_event, &source_locator);
		XERR_AB(stat == X_OK);

		/* check this locator has not been added yet */
		for (j = 0; j < p_loc_set->num; ++j)
		{
			stat = XMW_LOCATOR_IsSame(&p_loc_set->p_loc[j], &source_locator, &is_same);
			XERR_AB(stat == X_OK);

			if (is_same == XTRUE)
			{
				break;
			}
		}

		if (is_same != XTRUE)         /* this locator has not been found ==> add it */
		{
			stat = XMW_LOCATOR_Copy(&p_loc_set->p_loc[p_loc_set->num],
									&source_locator);
			XERR_AB(stat == X_OK);

			(p_loc_set->num)++;
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "after optimization. It returns %d different locators in the set", p_loc_set->num);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetTuneOptions(
	_in_ XLOCATOR                                *p_dest,
	_out_ XRCM_TUNE_OPTIONS       *p_tune_options,
	_out_ XRCM_JOB_HANDLE         *p_options_jobs)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetTuneOptions)

	XSTATUS stat = X_OK;
	XRCM_CONFLICT_HANDLE	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	XRCM_JOB_SET			jobs_set;
	LOCATOR_SET				locs_set;
	int						i = 0;
	XLOCATOR				source_locator;
	XBOOL					to_be_added = XFALSE;
	XRCM_JOB_HANDLE			p_jobs_list[MAX_JOBS_HOLDING_RESOURCE];
	static XLOCATOR			p_loc_list[MAX_JOBS_HOLDING_RESOURCE];

	XDEBUG_ASSERT(p_tune_options != XNULL);

	/* If tuenr is guaranteed for live as in DualTv or Foxtel Iq2 then
	   there is on problem of tuning */
	if (FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_PROMISED_LIVE_SAFETY))
	{
		p_tune_options->state				= E_XRCM_TUNE_OPTION_STATE_ANY;
		p_tune_options->tune_options_num	= 0;
		XDEBUG_WARNING_2(0u, "Patched for IQ2. state = %d, num of options = %d, stat = %s",
						 p_tune_options->state,
						 p_tune_options->tune_options_num);
	}
	else
	{
		/* init */
		p_tune_options->tune_options_num	= 0;
		p_tune_options->state				= E_XRCM_TUNE_OPTION_STATE_NO_OPTION;

		/* 1. Check conflict look ahead on exclusive live
		   2. Check conflict look ahead on each affecting
		   3. Check conflict don't look ahead on each physically holding */

		/* 1- */
		stat = XMW_LOCATOR_MakeNull(&source_locator);
		XERR_OK_AB(stat);

		stat = RCM_PROJ_CheckConflict(XTRUE /* is_check_ahead */, XTRUE /* is_exclusive */, &source_locator, p_dest, &conflict_handle);
		XERR_AB(stat == X_OK);

		if (conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL)            /* no conflict -- > there is a free tuner for the next minute */
		{
			p_tune_options->state				= E_XRCM_TUNE_OPTION_STATE_ANY;
			p_tune_options->tune_options_num	= 0;
		}
		else
		{
			/* Get the affecting jobs */
			jobs_set.p_jobs = p_jobs_list;
			stat			= RCM_PROJ_GetAffectingJobs(conflict_handle, &jobs_set);
			XERR_AB(stat == X_OK);

			/* We don't need the conflict anymore, so release it */
			stat = XRCM_ReleaseConflictHandle(conflict_handle, rcm_xclient_id);
			XERR_AB(stat == X_OK);

			/* optimize */
			locs_set.p_loc	= p_loc_list;
			stat			= RCM_PROJ_GetAffectingLocators(&jobs_set, &locs_set);
			XERR_AB(stat == X_OK);

			/* For each of the optimized affecting event, check conflict */
			for (i = 0; i < locs_set.num; ++i)
			{
				stat = RCM_PROJ_CheckConflict(XTRUE /* look ahead */, XFALSE /* not exclusive */, &locs_set.p_loc[i], p_dest, &conflict_handle);
				XERR_AB(stat == X_OK);

				if (conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL)
				{
					p_tune_options->state = E_XRCM_TUNE_OPTION_STATE_SPECIFIC_OPTIONS;
					/* We can assume that all the affecting jobs are only recordings */
					stat = RCM_PROJ_AddServiceToTuneOptionsList(jobs_set.p_jobs[i], p_tune_options, p_options_jobs);
					XERR_AB(stat == X_OK);
				}
				else
				{
					/* close conflict */
					stat = XRCM_ReleaseConflictHandle(conflict_handle, rcm_xclient_id);
					XERR_AB(stat == X_OK);
				}
			}             /* end of loop on all affecting jobs*/

			/* check for each job if he is logically holding a tuner, and
			   if he is, check if he allows additional tuning */
			for (i = 0; i < jobs_set.actual_num_jobs; ++i)
			{
				stat = PROJ_FUNC_IsJobAllowImmTuning(jobs_set.p_jobs[i], &to_be_added);
				XERR_AB(stat == X_OK);

				if (to_be_added == XTRUE)
				{
					/* it is assumed that there are no 2 affecting which are currently logically holders
					   on the same service */
					p_tune_options->state	= E_XRCM_TUNE_OPTION_STATE_SPECIFIC_OPTIONS;
					stat					= RCM_PROJ_AddServiceToTuneOptionsList(jobs_set.p_jobs[i], p_tune_options, p_options_jobs);
					XERR_AB(stat == X_OK);
				}
			}
		}   /* else */
	}       /*else not gauranteed live projects*/
	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		p_tune_options->tune_options_num	= 0;
		p_tune_options->state				= E_XRCM_TUNE_OPTION_STATE_NO_OPTION;
	}

	XDEBUG_LOW_REPORT_3(0u, "Finished. state = %d, num of options = %d, stat = %s",
						p_tune_options->state,
						p_tune_options->tune_options_num,
						((stat == X_OK) ? "OK" : "ERROR"));

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetCatalogHandle(_out_ XCATHANDLE *p_cat_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetCatalogHandle)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_cat_handle);
	XDEBUG_ASSERT(rcm_cat_handle != XCATHANDLE_ILLEGAL);

	*p_cat_handle = rcm_cat_handle;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetInternalDBHandle(_out_ XCATHANDLE* p_internal_db_handle)

{
    XDEBUG_DEFINE_FUNC(RCM_PROJ_GetInternalDBHandle)

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_ASSERT(p_internal_db_handle);
    XDEBUG_ASSERT(rcm_int_db_handle != RCM_INTERNAL_DB_HANDLE_ILLEGAL);

    *p_internal_db_handle = rcm_int_db_handle;

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_CommitInstruction(
	_in_ RCM_CLIENT_INSTRUCTION  *p_instruction)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_CommitInstruction)

	XSTATUS stat = X_OK;
	XPROGHANDLE prog_handle;
	RCM_JOB		*p_job;

	/* TBD - move here also all other property and req. value changes from
	   resolve_instructions.c */
	if (p_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG)
	{
		stat = JOBS_GetJobByHandle(p_instruction->job, &p_job);
		XERR_OK_AB(stat);

#ifdef XTVSER_FEATURE_CSER_ENABLE
		if((p_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING) == 0)
		{
#endif
		prog_handle = REC_GetProgHandle(p_job);

		XDEBUG_LOW_REPORT_1(0u, "setting job 0x%x marked to be deleted", p_instruction->job);

		/* set the job as marked to be deleted */
		stat = RCM_DB_PROVIDER_SetBool(
									p_job->db_handle,
									prog_handle,
									E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,
									XTRUE);
		XERR_OK_AB(stat);
#ifdef XTVSER_FEATURE_CSER_ENABLE
		}
#endif
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XRCM_JOB_HANDLE PROJ_UpdateFilter(
	_in_ XPROGRAM_ID prog_id,
	_in_ XCATALOG_PROP prop)
{
	XDEBUG_DEFINE_FUNC(PROJ_UpdateFilter)

	XRCM_JOB_HANDLE job;
	if (!InterestingCatalogProps[prop])
	{
		return XRCM_JOB_HANDLE_ILLEGAL;
	}
	RCM_PROJ_FindJobByProgID(prog_id, &job);

	return job;
}

/*===========================================================================*/
PUBFUNC int RCM_PROJ_GetJobDestructionCode(_in_ XRCM_JOB_HANDLE job_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetJobDestructionCode)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job;
	RCM_JOB_TYPE			job_type;
	REC_JOB_STRATEGY		rec_strategy;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	XTIME					current_time;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_GO(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_LIVE)
	{
		XDEBUG_LOW_REPORT_1(0u, "Setting destruction code for live job (%d)",
							E_DESTROY_JOB_CODE_LIVE);
		return E_DESTROY_JOB_CODE_LIVE;
	}

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		JOB_GetProp(p_job, E_REC_PROP_INTERNAL_RECORD_STATUS,
					PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		if (prop_val.value.ulongVal == E_INTERNAL_REC_RECORDED)
		{
			XDEBUG_LOW_REPORT_1(0u, "Job is recorded setting destruction code for none(%d)",
								E_DESTROY_JOB_CODE_NONE);
			return E_DESTROY_JOB_CODE_NONE;
		}

		stat = TDATE_GetCurrent(&current_time);
		if (stat != X_OK)
		{
			XDEBUG_WARNING_0(0u, "Time is not ready yet, skipping start time filter");
			stat = X_OK;
		}
		else
		{
			stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME,
							   PROP_USE_ILLEGAL, &prop_val);
			XERR_OK_AB(stat);

			if (prop_val.value.ulongVal > (current_time.time + FF_TIME_PERIOD + FF_MARGIN))
			{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
				XULONG time_diff = prop_val.value.ulongVal - current_time.time;
				XDEBUG_LOW_REPORT_2(0u, "Job will start in %d sec. setting destruction code for none(%d)",
									time_diff, E_DESTROY_JOB_CODE_NONE);
#endif
				return E_DESTROY_JOB_CODE_NONE;
			}
		}        /* endif time is ready */

		stat = RECORDING_JOB_GetStrategy(p_job, &rec_strategy);
		XERR_OK_AB(stat);

		if (rec_strategy == E_REC_JOB_STRATEGY_RECORD)
		{
			XDEBUG_LOW_REPORT_2(0u, "Job strategy %d. setting destruction code for recording job(%d)",
								rec_strategy, E_DESTROY_JOB_CODE_RECORDING);
			return E_DESTROY_JOB_CODE_RECORDING;
		}

		XDEBUG_LOW_REPORT_2(0u, "Job strategy %d. setting destruction code for none(%d)",
							rec_strategy, E_DESTROY_JOB_CODE_NONE);
		return E_DESTROY_JOB_CODE_NONE;
	}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
  	if (job_type == E_RCM_JOB_TYPE_TRANSCODE)
	{
		XDEBUG_LOW_REPORT_1(0u, "Setting destruction code for TRANSCODE job (%d)",
							E_DESTROY_JOB_CODE_TRANSCODE);
		return E_DESTROY_JOB_CODE_TRANSCODE;
	}
#endif
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
    if (job_type == E_RCM_JOB_TYPE_CONTENT_STREAM)
	{
		XDEBUG_LOW_REPORT_1(0u, "Setting destruction code for CONT STR job (%d)",
							E_DESTROY_JOB_CODE_CONT_STR);
		return E_DESTROY_JOB_CODE_CONT_STR;
	}
#endif
	XDEBUG_LOW_REPORT_2(0u, "Job type %d. setting destruction code for none(%d)",
						job_type, E_DESTROY_JOB_CODE_NONE);
	return E_DESTROY_JOB_CODE_NONE;

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Error. setting destruction code for none(%d)",
					   E_DESTROY_JOB_CODE_NONE);
		return E_DESTROY_JOB_CODE_NONE;
	}

	/* Not supposed to get here if stat is X_OK */
	XDEBUG_WARNING_1(0u, "End. setting destruction code for none(%d)",
					 E_DESTROY_JOB_CODE_NONE);
	return E_DESTROY_JOB_CODE_NONE;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_NotifyLiveRunning(
	_in_ XRCM_JOB_HANDLE job)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_NotifyLiveRunning)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	propVal;
	JOB_PROP_INFO			internal_prop_info;
	/* set the priority after of the live job. */
	stat = JOBS_GetJobByHandle(job, &p_job);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE job_type;

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_LIVE);
	}
#endif


	propVal.dataType		= E_PROP_DATA_TYPE_ULONG;
	propVal.value.ulongVal	= ((LIVE_JOB *) p_job)->post_request_priority;
	internal_prop_info.prop = E_LIVE_PROP_PRIORITY;
	stat					= JOB_COMMON_SetCachedProperty(p_job, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "The priority of job 0x%x was set to %d", job, ((LIVE_JOB *) p_job)->post_request_priority);

	return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_BeginPrinting(void)
{
	PrinterTimer(XNULL);
}

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_JobAssignmentChanged(
	_in_ RCM_JOB                                                         *p_job,
	_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET        *p_assignment)
{
	XDEBUG_DEFINE_FUNC(RCM_DEBUG_JobAssignmentChanged)

	XSTATUS stat;
	int								set_idx;
	int								old_pos;
	int								tuner_idx;
	XRCM_JOB_HANDLE					job_handle;
	RCM_RESOURCE_IDENTIFIER			res_id;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT_STATE		old_state	= E_RCM_USE_ASSIGNMENT_STATE_UNDEF;
	RCM_USE_ASSIGNMENT_STATE		new_state	= E_RCM_USE_ASSIGNMENT_STATE_UNDEF;

	res_id.host_id			= RCM_HOST_ID_ILLEGAL;
	res_id.instance_id		= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	res_id.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_FindResource(p_assignment, &res_id, &p_resource);
	XERR_OK_AB(stat);
	if (p_resource)
	{
		XDEBUG_LOW_REPORT_1(0u, "The resource of job 0x%x :", job_handle);
		RESOURCE_Print(p_resource);
		new_state = p_resource->use_assignments[0].state;
	}

	/* search if the job already appears in one of the tuners' lists. The
	   search is through all the tuners to ensure a job does not replace tuners
	   without moving through no-tuner state */
	for (tuner_idx = 0; tuner_idx < MAX_TUNERS; ++tuner_idx)
	{
		if (TUNER_USERS_FindJob(&(TunerUsers[tuner_idx]),
								job_handle, &set_idx, &old_pos) == XTRUE)
		{
			break;
		}
	}

	if (tuner_idx == MAX_TUNERS)
	{
		tuner_idx = -1;
		XDEBUG_HIGH_REPORT_1(0u, "job 0x%x was not found in tuners", job_handle);
	}

	XDEBUG_ASSERT(p_resource == XNULL ||
				  tuner_idx == -1 ||
				  (p_resource->resource_identifier.instance_id - 1 == (XULONG) tuner_idx));

	if (tuner_idx >= 0)
	{
		old_state = TunerUsersSetStates[set_idx];
	}

	if (TUNER_USERS_IsValidTransition(old_state, new_state) == XFALSE)
	{
		XDEBUG_WARNING_3(0u, "job 0x%x in illegal transition from %d to %d",
						 job_handle, old_state, new_state);
	}

	if (old_state != new_state)
	{
		/* if the job was already in one of the tuners' lists */
		if (tuner_idx >= 0)
		{
			JOBS_SET_RemoveJobAt(
				&(TunerUsers[tuner_idx].sets[set_idx]), old_pos);

			XDEBUG_LOW_REPORT_3(0u, "Removing job 0x%x from tuner #%d %s list",
								job_handle, tuner_idx + 1, TunerUsersSetNames[set_idx]);
		}

		/* if the new assignment contains a tuner, it should be updated in
		   the corresponding TunerUsers entry. */
		if (p_resource)
		{
			/* find the set matching to the new state */
			for (set_idx = 0; set_idx < MAX_TUNER_USERS_GROUPS; ++set_idx)
			{
				if (TunerUsersSetStates[set_idx] == new_state)
				{
					break;
				}
			}

			XDEBUG_ASSERT(set_idx < MAX_TUNER_USERS_GROUPS);

			JOBS_SET_AddJob(
				&(TunerUsers[(p_resource->resource_identifier.instance_id) - 1].sets[set_idx]),
				job_handle);

			XDEBUG_LOW_REPORT_3(0u, "Adding job 0x%x to tuner #%d %s list",
								job_handle, p_resource->resource_identifier.instance_id,
								TunerUsersSetNames[set_idx]);
		}
	}

	XDEBUG_EXIT_POINT;
}

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_JobDestroyed(_in_ XRCM_JOB_HANDLE job_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_DEBUG_JobDestroyed)

	int tuner_idx;
	int set_idx;
	int old_pos;

	for (tuner_idx = 0; tuner_idx < MAX_TUNERS; ++tuner_idx)
	{
		if (TUNER_USERS_FindJob(&(TunerUsers[tuner_idx]),
								job_handle, &set_idx, &old_pos) == XTRUE)
		{
			JOBS_SET_RemoveJobAt(
				&(TunerUsers[tuner_idx].sets[set_idx]), old_pos);

			XDEBUG_LOW_REPORT_3(0u, "Removing DESTROYED job 0x%x from tuner #%d %s list",
								job_handle, tuner_idx + 1, TunerUsersSetNames[set_idx]);

			return;
		}
	}
}

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_JobUpdated(
	_in_ XRCM_JOB_HANDLE job,
	_in_ E_XCATALOG_PROP prop)
{
	XDEBUG_DEFINE_FUNC(RCM_DEBUG_JobUpdated)

	XSTATUS stat = X_OK;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	RCM_JOB_TYPE			type;
	char					prop_val_string[PROP_VAL_STRLEN];

	stat = JOBS_GetJobByHandle(job, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &type);
	XERR_OK_AB(stat);

	if (type != E_RCM_JOB_TYPE_RECORDING)
	{
		return;
	}

	switch (prop)
	{
	case E_XCATALOG_PROP_RECORD_STATE:
	case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
	case E_XCATALOG_PROP_TEMP:
	case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
	case E_XCATALOG_PROP_STRATEGY_RECORD:
	case E_XCATALOG_PROP_REVIEW_BUFFER:
	case E_XCATALOG_PROP_SAVE_FROM_RB:
	case E_XCATALOG_PROP_DURATION:
		stat = REC_GetCatalogProperty(
			p_job->db_handle, REC_GetProgHandle(p_job), prop, &prop_val);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_3(0u, "job=0x%x prop=%s value=%s",
							job, TYPE2STR_Xprop(prop),
							RCM_DEBUG_PropValToString(&prop_val, prop_val_string));
	}

	XDEBUG_EXIT_POINT;
}

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_InternalPropToString(
	_in_ RCM_JOB_TYPE type,
	_in_ int prop)
{
	XDEBUG_DEFINE_FUNC(RCM_DEBUG_InternalPropToString)

	XDEBUG_ASSERT(type > E_RCM_JOB_TYPE_UNDEF && type < E_RCM_JOB_TYPE_LAST);
	XDEBUG_ASSERT(prop >= 0);

	if (prop < PropsStringsBuffers[0].size)
	{
		return PropsStringsBuffers[0].buffer[prop];
	}

	/* In the jobs' tables the indices are from the shared table and on */
	prop -= PropsStringsBuffers[0].size;

	XDEBUG_ASSERT(PropsStringsBuffers[type].size > prop);

	return PropsStringsBuffers[type].buffer[prop];
}

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_PropValToString(
	_in_ RCM_JOB_PROPERTY_VALUE  *p_prop_val,
	_out_ char                                    *string)
{
	int printed_val = 0;

	string[0] = '\0';

	switch (p_prop_val->dataType)
	{
	case E_PROP_DATA_TYPE_ULONG:
		printed_val = (int) (p_prop_val->value.ulongVal);
		break;

	case E_PROP_DATA_TYPE_LONG:
		printed_val = (int) (p_prop_val->value.longVal);
		break;

	case E_PROP_DATA_TYPE_USHORT:
		printed_val = (int) (p_prop_val->value.ushortVal);
		break;

	case E_PROP_DATA_TYPE_SHORT:
		printed_val = (int) (p_prop_val->value.shortVal);
		break;

	case E_PROP_DATA_TYPE_UCHAR:
		printed_val = (int) (p_prop_val->value.ucharVal);
		break;
	case E_PROP_DATA_TYPE_CHAR:
		printed_val = (int) (p_prop_val->value.charVal);
		break;

	case E_PROP_DATA_TYPE_BOOL:
		strcpy(string, (p_prop_val->value.boolVal == XTRUE ? "TRUE" : "FALSE"));
		break;

	case E_PROP_DATA_TYPE_XDATA:
		sprintf(string, "address %s length %d",
				p_prop_val->value.dataVal.data, p_prop_val->value.dataVal.length);
		break;

	default:
		strcpy(string, "unknown type");
		break;
	}

	switch (p_prop_val->dataType)
	{
	case E_PROP_DATA_TYPE_ULONG:
	case E_PROP_DATA_TYPE_USHORT:
	case E_PROP_DATA_TYPE_UCHAR:
		sprintf(string, "%u", printed_val);
		break;

	case E_PROP_DATA_TYPE_LONG:
	case E_PROP_DATA_TYPE_SHORT:
	case E_PROP_DATA_TYPE_CHAR:
	case E_PROP_DATA_TYPE_BOOL:
		sprintf(string, "%d", printed_val);
		break;

	default:
		sprintf(string, "Unknown data type");
	}
	return string;
}


/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_JobParamsToString(
	_in_ JOB_PARAMS      *p_params,
	_out_ char            *string)
{
	/* Init of string */
	strcpy(string, "Unknown");

	if (p_params)
	{
		switch (p_params->type)
		{
		case E_RCM_JOB_TYPE_RECORDING:
			sprintf(string, "Type: RECORDING program_id: %ld",
					p_params->specific.recording.prog_id);
			break;
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			sprintf(string, "Type: RB rb_handle: %ld",
					p_params->specific.rb.rb);
			break;
		case E_RCM_JOB_TYPE_LIVE:
			sprintf(string, "Type: LIVE strategy: 0x%lx priority: %ld",
					p_params->specific.live.strategy, p_params->specific.live.priority);
			break;
		case E_RCM_JOB_TYPE_CDL:
			sprintf(string, "Type: CDL prog_id: %ld ",
					p_params->specific.cdl.prog_id);
			break;
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			sprintf(string, "Type: DA priority: %d",
					p_params->specific.da.priority);
			break;

		default:
			sprintf(string, "Unkown params type");
		}
	}

	return string;
}

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_ConflictInfoToString(
	_in_ CONFLICT_INFO   *p_info,
	_out_ char                            *string)
{
	XDEBUG_DEFINE_FUNC(RCM_DEBUG_ConflictInfoToString)

	/* Init of string */
	strcpy(string, "Unknown");

	if (p_info)
	{
		switch (p_info->conflict_type)
		{
		case E_XRCM_TYPE_TUNER_IMMEDIATE:
			sprintf(string, "TUNER IMMEDIATE strategy: 0x%lx priority: %d",
					p_info->specific_info.live_info.strategy,
					p_info->specific_info.live_info.priority);
			break;
		case E_XRCM_TYPE_TUNER_BOOKING:
			sprintf(string, "TUNER BOOKING prog_id: %ld",
					p_info->specific_info.cat_item_info.program_id);
			break;
		case E_XRCM_TYPE_DISK_BOOKING:
			sprintf(string, "DISK BOOKING prog_id: %ld",
					p_info->specific_info.cat_item_info.program_id);
			break;
		case E_XRCM_TYPE_DISK_IMMEDIATE:
			sprintf(string, "DISK IMMEDIATE quota: %ld mode: %d",
					p_info->additional_info.disk_info.quota_id,
					p_info->additional_info.disk_info.mode);
			break;
		case E_XRCM_TYPE_DISK_SAVE:
			strcpy(string, "DISK SAVE");
			break;
		case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
			sprintf(string, "TUNER REC IMMEDIATE prog_id: %ld",
					p_info->specific_info.cat_item_info.program_id);
			break;
		default:
			sprintf(string, "Unkown conflict type");
		}
	}

	return string;
}

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_JobUpdateInfoToString(
	_in_ XRCM_JOB_HANDLE job_handle,
	_in_ RCM_JOB_UPDATE_INFO     *p_info,
	_out_ char                            *string)
{
	XSTATUS			stat;
	RCM_JOB			*p_job;
	RCM_JOB_TYPE	job_type;
	char			temp[40];
	/* Init of string */
	strcpy(string, "Unknown");

	if (p_info)
	{
		sprintf(string, "job 0x%lx update type: ", job_handle);

		switch (p_info->type)
		{
		case E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED:
			strcat(string, "CATALOG prop: ");
			strcat(string, TYPE2STR_Xprop(p_info->specific_info.xcatalog_prop));
			break;
		case E_RCM_JOB_UPDATE_TYPE_INTERNAL:
			strcat(string, "INTERNAL prop: ");
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			if (stat != X_OK)
			{
				sprintf(temp, "UNKNOWN(%d)", p_info->specific_info.internal_update.internal_prop);
			}
			else
			{
				JOB_GetType(p_job, &job_type);

				strcpy(temp, RCM_DEBUG_InternalPropToString(job_type,
															p_info->specific_info.internal_update.internal_prop));
			}

			strcat(string, temp);
			break;
		default:
			strcat(string, "UNKNOWN");
		}
	}

	return string;
}

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */


/*===========================================================================*/
#ifdef DEBUG_RESOURCES_STATE
/* TBD move to rcm_proj_func */

PUBFUNC XSTATUS RCM_PROJ_DumpResourceState(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT *p_res,
	_in_ RCM_JOB                       *p_job)
{
	XSTATUS				stat = X_OK;
	RESOURCE_INSTANCE	*p_instance;
	XBOOL				is_changed;
	int					i;

	XDEBUG_DEFINE_FUNC(Dump)

	/* currently dump only tuner resources */
	if (p_res->resource_identifier.resource_type != F_RCM_RESOURCE_TYPE_TUNER)
	{
		return X_OK;
	}

	stat = TF_GetResourceInstance(p_res->resource_identifier.instance_id,
								  p_res->resource_identifier.host_id,
								  &p_instance);
	XERR_OK_AB(stat);

	TranslateToResourceState(p_instance, p_res, p_job);

	/* if assignment was changed somehow dump the current state */
	is_changed = CheckForChangeInResource(p_instance);

	if (is_changed)
	{
		XDEBUG_LOW_REPORT_1(0u, ">>>>> Tuner instance %d state: ", p_res->resource_identifier.instance_id);

		/* print assigned state*/
		if (p_instance->state[DEBUG_NEW_STATE].assignedJob == XRCM_JOB_HANDLE_ILLEGAL)
		{
			XDEBUG_LOW_REPORT_0(0u, "> not assigned ");
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "> assigned to job %d", p_instance->state[DEBUG_NEW_STATE].assignedJob);
		}

		/* print pending state*/
		if (p_instance->state[DEBUG_NEW_STATE].pendingJob == XRCM_JOB_HANDLE_ILLEGAL)
		{
			XDEBUG_LOW_REPORT_0(0u, "> no job is pending for this resource");
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "> job %d is pending for this resource",
								p_instance->state[DEBUG_NEW_STATE].pendingJob);
		}

		/* print releasing state*/
		if (p_instance->state[DEBUG_NEW_STATE].max_releasing == 0)
		{
			XDEBUG_LOW_REPORT_0(0u, "> no job is waiting to be released from this resource");
		}
		else
		{
			for (i = 0; i < p_instance->state[DEBUG_NEW_STATE].max_releasing; i++)
			{
				XDEBUG_LOW_REPORT_1(0u, "> job %d is waitning to be released from this instance",
									p_instance->state[DEBUG_NEW_STATE].releasingJobs[i]);
			}
		}
	}

	CopyNewToOld(p_instance);

	XDEBUG_EXIT_POINT;
	return stat;
}

#endif

/* ============================= PRIVATE   FUNCTION  ====================== */

PRVFUNC XSTATUS RCM_FindJobByLocator(	_in_ JOB_SEARCH_DATA*	p_search_data,
												_out_ XRCM_JOB_SET*		p_job_set)

{
	XDEBUG_DEFINE_FUNC(RCM_FindJobByLocator)

	/* status controllers */
	XSTATUS stat = XSTATUS_OK;
	XSTATUS ref_stat	= XSTATUS_ERROR;
	XSTATUS enable_stat = XSTATUS_ERROR;
	XSTATUS itr_stat	= XSTATUS_ERROR;

	/* references */
	OBC				obc;
	VIEW_REFERENCE	*p_view_ref;

	/* iterator variables */
	OBC_READ_ITERATOR	itr;
	XRCM_JOB_HANDLE	current_job;
	XBOOL			is_dirty = XFALSE;
	int				num_returned = 0;

	/* return values init */
	p_job_set->actual_num_jobs	= 0;
	p_job_set->is_all			= XTRUE;

	/* aqcuire references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_DEFAULT_VIEW_ID, &p_view_ref);
	stat = ref_stat;
	XERR_OK_AB(stat);

	/* open iterator */
	itr_stat	= OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat		= itr_stat;
	XERR_OK_AB(stat);

	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_AB(stat==XSTATUS_OK);

		if(num_returned > 0)
		{
			RCM_JOB *			p_job;
			RCM_JOB_TYPE		type;
			XLOCATOR_EVENT		event_locator;
			XBOOL					is_null;
			XBOOL             is_same;

			stat = JOBS_GetJobByHandle (current_job, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType (p_job, &type);
			XERR_OK_AB(stat);

			if(type == E_RCM_JOB_TYPE_LIVE ||
				type == E_RCM_JOB_TYPE_RECORDING)
			{
				XLOCATOR_EVENT event_ref;

				stat = JOB_GetEvent(p_job, &event_locator, &is_null);
				XERR_OK_AB(stat);

				if(is_null == XTRUE)
				{
					continue;
				}

				stat = XMW_LOCATOR_EVENT_MakeFromLocator(&p_search_data->info.locator, &event_ref);
				XERR_OK_AB(stat);
				stat = XMW_LOCATOR_EVENT_IsSame (&event_locator, &event_ref, &is_same);
				XERR_OK_AB(stat);

				if(is_same == XTRUE)
				{
					p_job_set->p_jobs[p_job_set->actual_num_jobs] = current_job;
					p_job_set->actual_num_jobs++;

					break;
				}
			}

			if (type == E_RCM_JOB_TYPE_CDL)
			{
				RCM_JOB_PROPERTY_VALUE	 propValue;
				XLOCATOR loc_ref;

				propValue.value.dataVal.data = (XUCHAR *)&loc_ref;
				propValue.value.dataVal.length = sizeof(XLOCATOR);

				stat = JOB_GetProp(p_job, E_CDL_PROP_IP_LOCATOR, PROP_USE_ILLEGAL, &propValue);
				XERR_OK_AB(stat);

				stat = XMW_LOCATOR_IsSame(&loc_ref, &p_search_data->info.locator, &is_same);
				XERR_OK_AB(stat);


				if(is_same == XTRUE)
				{
					p_job_set->p_jobs[p_job_set->actual_num_jobs] = current_job;
					p_job_set->actual_num_jobs++;

					break;
				}
			}

		}
	} while(num_returned > 0);

	XDEBUG_EXIT_POINT;

	if (itr_stat == XSTATUS_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (enable_stat == XSTATUS_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

	if (ref_stat == XSTATUS_OK)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	if (stat != XSTATUS_OK)
	{
		p_job_set->actual_num_jobs = 0;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_FindJobByProgId(
	_in_ JOB_SEARCH_DATA *p_search_data,
	_out_ XRCM_JOB_SET            *p_job_set)
/*!<
        \Description: Returns the job with the given progId by reading the
        appropriate view.
        \Parameters:
   \- p_search_data : Data that contains required prog id.
   \- p_job_set : Placeholder for Job that matches prog id.
        \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RCM_FindJobByProgId)

	/* status controllers */
	XSTATUS stat = X_OK;
	XSTATUS ref_stat	= X_ERROR;
	XSTATUS enable_stat = X_ERROR;
	XSTATUS itr_stat	= X_ERROR;

	/* references */
	OBC				obc;
	VIEW_REFERENCE	*p_view_ref;

	/* iterator variables */
	OBC_READ_ITERATOR	itr;
	XBOOL				itr_dirty;

	/* return values init */
	p_job_set->actual_num_jobs	= 0;
	p_job_set->is_all			= XTRUE;

	/* aqcuire references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	ref_stat = VIEWS_MANAGER_GetViewReference(
		E_RCM_VIEW_REC_BY_PROG_ID, &p_view_ref);
	stat = ref_stat;
	XERR_OK_AB(stat);

	/* enable the view */
	enable_stat = OBC_View_Enable(
		p_view_ref->view, obc, XNULL, p_search_data);
	stat = enable_stat;
	XERR_OK_AB(stat);

	/* open iterator */
	itr_stat	= OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat		= itr_stat;
	XERR_OK_AB(stat);

	/* read iterator contents */
	stat = OBC_Iterator_GetNext(itr, p_job_set->max_jobs, p_job_set->p_jobs,
								&p_job_set->actual_num_jobs, &itr_dirty);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

	if (ref_stat == X_OK)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	if (stat != X_OK)
	{
		p_job_set->actual_num_jobs = 0;
	}

	return stat;
}

#ifdef DEBUG_RESOURCES_STATE
/* TBD move to rcm_proj_func */

/*---------------------------------------------------------------------------
   check if any change was done to the resource allocation
   ---------------------------------------------------------------------------*/
PRVFUNC XBOOL CheckForChangeInResource(RESOURCE_INSTANCE *p_instance)
{
	int i;

	if (p_instance->state[DEBUG_OLD_STATE].assignedJob !=
		p_instance->state[DEBUG_NEW_STATE].assignedJob)
	{
		return XTRUE;
	}

	if (p_instance->state[DEBUG_OLD_STATE].pendingJob !=
		p_instance->state[DEBUG_NEW_STATE].pendingJob)
	{
		return XTRUE;
	}

	if (p_instance->state[DEBUG_OLD_STATE].max_releasing !=
		p_instance->state[DEBUG_NEW_STATE].max_releasing)
	{
		return XTRUE;
	}

	for (i = 0; i < p_instance->state[DEBUG_NEW_STATE].max_releasing; i++)
	{
		if (p_instance->state[DEBUG_OLD_STATE].releasingJobs[i] !=
			p_instance->state[DEBUG_NEW_STATE].releasingJobs[i])
		{
			return XTRUE;
		}
	}

	return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranslateToResourceState(RESOURCE_INSTANCE *p_resource,
										 RCM_RESOURCE_USES_ASSIGNMENT *p_res,
										 RCM_JOB * const job)
{
	XSTATUS			stat = X_OK;
	XRCM_JOB_HANDLE jobHandle;
	int				num, i;
	int				move_pos = -1;

	XDEBUG_DEFINE_FUNC(TranslateToResourceState)

	stat = JOB_GetHandle(job, &jobHandle);
	XERR_OK_GO(stat);

	if (p_res->num_uses == 0)
	{
		XDEBUG_ASSERT_ZERO("assignment update with no data ");
	}

	switch (p_res->use_assignments[0].state)
	{
	case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
		p_resource->state[DEBUG_NEW_STATE].assignedJob = jobHandle;

		/* delete from pending */
		if (p_resource->state[DEBUG_NEW_STATE].pendingJob == jobHandle)
		{
			p_resource->state[DEBUG_NEW_STATE].pendingJob = XRCM_JOB_HANDLE_ILLEGAL;
		}

		/* delete from releasing */
		move_pos = -1;
		if (p_resource->state[DEBUG_NEW_STATE].max_releasing > 0)
		{
			for (i = 0; i < p_resource->state[DEBUG_NEW_STATE].max_releasing; i++)
			{
				if (p_resource->state[DEBUG_NEW_STATE].releasingJobs[i] == jobHandle)
				{
					move_pos = i;
					break;
				}
			}
			if (move_pos >= 0)
			{
				for (i = move_pos; i < p_resource->state[DEBUG_NEW_STATE].max_releasing - 1; i++)
				{
					p_resource->state[DEBUG_NEW_STATE].releasingJobs[i] =
						p_resource->state[DEBUG_NEW_STATE].releasingJobs[i + 1];
				}
				(p_resource->state[DEBUG_NEW_STATE].max_releasing)--;
			}
		}
		break;

	case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
		p_resource->state[DEBUG_NEW_STATE].pendingJob = jobHandle;
		break;

	case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
		XDEBUG_ASSERT(p_resource->state[DEBUG_NEW_STATE].max_releasing == DEBUG_MAX_RELEASEING);

		if (p_resource->state[DEBUG_NEW_STATE].assignedJob == jobHandle)
		{
			p_resource->state[DEBUG_NEW_STATE].assignedJob = XRCM_JOB_HANDLE_ILLEGAL;
		}
		num														= p_resource->state[DEBUG_NEW_STATE].max_releasing;
		p_resource->state[DEBUG_NEW_STATE].releasingJobs[num]	= jobHandle;
		(p_resource->state[DEBUG_NEW_STATE].max_releasing)++;
		XDEBUG_LOW_REPORT_1(0u, "max_releasing %d \n", p_resource->state[DEBUG_NEW_STATE].max_releasing);
		break;

	case E_INTERNAL_RESOURCE_USE_STATE_NONE:
		if (p_resource->state[DEBUG_NEW_STATE].assignedJob == jobHandle)
		{
			p_resource->state[DEBUG_NEW_STATE].assignedJob = XRCM_JOB_HANDLE_ILLEGAL;
		}
		if (p_resource->state[DEBUG_NEW_STATE].pendingJob == jobHandle)
		{
			p_resource->state[DEBUG_NEW_STATE].pendingJob = XRCM_JOB_HANDLE_ILLEGAL;
		}

		if (p_resource->state[DEBUG_NEW_STATE].max_releasing > 0)
		{
			move_pos = -1;
			for (i = 0; i < p_resource->state[DEBUG_NEW_STATE].max_releasing; i++)
			{
				if (p_resource->state[DEBUG_NEW_STATE].releasingJobs[i] == jobHandle)
				{
					move_pos = i;
					break;
				}
			}
			if (move_pos >= 0)
			{
				for (i = move_pos; i < p_resource->state[DEBUG_NEW_STATE].max_releasing - 1; i++)
				{
					p_resource->state[DEBUG_NEW_STATE].releasingJobs[i] =
						p_resource->state[DEBUG_NEW_STATE].releasingJobs[i + 1];
				}
				(p_resource->state[DEBUG_NEW_STATE].max_releasing)--;
			}
		}
		break;

	default:
		break;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}
/*---------------------------------------------------------------------------
   backup new state as old
   ---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CopyNewToOld(_in_ RESOURCE_INSTANCE *p_resource)
{
	int i;

	p_resource->state[DEBUG_OLD_STATE].assignedJob =
		p_resource->state[DEBUG_NEW_STATE].assignedJob;

	p_resource->state[DEBUG_OLD_STATE].pendingJob =
		p_resource->state[DEBUG_NEW_STATE].pendingJob;

	p_resource->state[DEBUG_OLD_STATE].max_releasing =
		p_resource->state[DEBUG_NEW_STATE].max_releasing;

	for (i = 0; i < p_resource->state[DEBUG_NEW_STATE].max_releasing; i++)
	{
		p_resource->state[DEBUG_OLD_STATE].releasingJobs[i] =
			p_resource->state[DEBUG_NEW_STATE].releasingJobs[i];
	}
	return X_OK;
}

#endif

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

PRVFUNC int JOBS_SET_FindJob(
	_in_ XRCM_JOB_SET               *p_set,
	_in_ XRCM_JOB_HANDLE job)
{
	int i;

	for (i = 0; i < p_set->actual_num_jobs; ++i)
	{
		if (p_set->p_jobs[i] == job)
		{
			return i;
		}
	}

	return -1;
}

PRVFUNC void JOBS_SET_AddJob(
	_in_ XRCM_JOB_SET              *p_set,
	_in_ XRCM_JOB_HANDLE job)
{
	XDEBUG_DEFINE_FUNC(JOBS_SET_AddJob)

	XDEBUG_ASSERT(p_set->actual_num_jobs < p_set->max_jobs);

	p_set->p_jobs[p_set->actual_num_jobs] = job;

	++(p_set->actual_num_jobs);
}

PRVFUNC void JOBS_SET_RemoveJobAt(
	_in_ XRCM_JOB_SET     *p_set,
	_in_ int position)
{
	XDEBUG_DEFINE_FUNC(JOBS_SET_RemoveJobAt)

	XDEBUG_ASSERT(position < p_set->actual_num_jobs && position >= 0);

	--(p_set->actual_num_jobs);
	p_set->p_jobs[position] = p_set->p_jobs[p_set->actual_num_jobs];
}

PRVFUNC char* JOBS_SET_ToString(_in_ XRCM_JOB_SET *p_set)
{
	XDEBUG_DEFINE_FUNC(JOBS_SET_ToString)

	XSTATUS stat = X_OK;
	static char		set_string[JOBS_SET_STRLEN];
	static char		job_string[SINGLE_JOB_STRLEN];
	char			*type_string;
	static char		job_type_string[20];
	RCM_JOB_TYPE	type;
	RCM_JOB			*p_job;
	int				i;

	set_string[0] = '\0';

	for (i = 0; i < p_set->actual_num_jobs; ++i)
	{
		job_type_string[0] = '\0';

		stat = JOBS_GetJobByHandle(p_set->p_jobs[i], &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &type);
		XERR_OK_AB(stat);

		switch (type)
		{
		case E_RCM_JOB_TYPE_LIVE:
			type_string = "L";
			break;
		case E_RCM_JOB_TYPE_RECORDING:
			if (RECORDING_JOB_IsPVOD(p_job))
			{
				type_string = "pREC";
			}
			else
			{
				type_string = "REC";
			}

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
			{
				RCM_JOB_PROPERTY_VALUE	prop_val;

				stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
				XERR_OK_AB(stat);
#if (defined XTVSER_FEATURE_CSER_ENABLE)
				if ( ((prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0) &&
					((prop_val.value.ulongVal & (~F_XBOOKING_TYPE_CSER)) != 0) )
				{
					strcat(job_type_string, "cREC/REC");
				}
				else if(((prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0))
				{
					strcat(job_type_string, "cREC");
				}
#else
                if((prop_val.value.ulongVal & F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED) == F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED)
                {
                    strcat(job_type_string, "OIRB/REC");
                }
                else
                {
                    strcat(job_type_string, "REC");
                }
#endif
				stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_val);
				XERR_OK_AB(stat);
				switch(prop_val.value.ucharVal)
				{
					case E_RECORD_STATE_PRE_TUNE: strcat(job_type_string, "[PTT]"); break;
					case E_RECORD_STATE_SGT: strcat(job_type_string, "[SGT]"); break;
					case E_RECORD_STATE_BODY: strcat(job_type_string, "[BODY]"); break;
					case E_RECORD_STATE_EGT: strcat(job_type_string, "[EGT]"); break;
					default: strcat(job_type_string, "[other]"); break;
				}
			}
			type_string = &job_type_string[0];
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
			break;
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			type_string = "RB";
			break;
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			type_string = "DA";
			break;
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
        case E_RCM_JOB_TYPE_CONTENT_STREAM:
            type_string = "CS";
            break;

        case E_RCM_JOB_TYPE_TRANSCODE:
            type_string = "TR";
            break;
#endif
        case E_RCM_JOB_TYPE_STREAMING:
            type_string = "LS";
            break;

		default:
			type_string = "?";
		}

		if (i > 0)
		{
			strcat(set_string, ", ");
		}

		sprintf(job_string, "0x%lx(%s)", p_set->p_jobs[i], type_string);

		/* add a null to the end of job string here */

		job_string[SINGLE_JOB_STRLEN - 1] = '\0';

		XDEBUG_ASSERT(strlen(job_string) + strlen(set_string) <= JOBS_SET_STRLEN);
		strcat(set_string, job_string);
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		set_string[0] = '\0';
	}

	return set_string;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CheckReleasingJobsConsistency(_in_ XRCM_JOB_SET    *p_set,
										   _in_ int tuner_id)
/*!<
   \Description: "Releasing" jobs are usually jobs that were instructed to
   release their resources by the RCM. They might also be jobs for which
   RCM_BeginReleasing() was called. These jobs are expected to release their
   resources in a reasonable time, and not get stuck in "Releasing" state.
   This function is an auxiliary function of the periodical tuner printing
   and checks that releasing jobs are eventually deleted from the releasing jobs
   set.
   \Parameters:
   \- p_set : Set of releasing jobs
   \- tuner_id : id of tuner for which set of releasing jobs is given
   \Returns: void
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckReleasingJobsConsistency)
	XSTATUS stat = X_OK;

	int				set_idx		= 0;
	int				array_idx	= 0;

	RCM_JOB_TYPE	job_type				= E_RCM_JOB_TYPE_UNDEF;
	int				release_idx				= -1;
	XBOOL			found_job				= XFALSE;
	int				num_new_releasing_jobs	= 0;

	RCM_JOB			*p_job = XNULL;

	/* Remove jobs that are no longer releasing from ref_count array */
	while (array_idx < num_releasing_jobs)
	{
		/* Loop over ref_count array.

		   Loop step - Either index is incremented if job is still releasing,
		   otherwise ref_count array is cropped and its size is decremented. */

		found_job = XFALSE;

		if (releasing_jobs[array_idx].tuner_id != tuner_id)
		{
			/* Relevant only for jobs on the same tuner as the parameter */
			++array_idx;             /* Advance to next job */
			continue;
		}

		for (set_idx = 0; set_idx < p_set->actual_num_jobs; ++set_idx)
		{
			if (releasing_jobs[array_idx].releasing_job == p_set->p_jobs[set_idx])
			{
				/* Advance to next job */
				++array_idx;
				found_job = XTRUE;
				break;
			}
		}
		if (found_job == XFALSE)
		{
			/* Remove this job from ref count array - no longer releasing
			   Swap between last job in the array and the job to remove,
			   then decrease the array size by 1. */
			releasing_jobs[array_idx] = releasing_jobs[num_releasing_jobs - 1];
			--num_releasing_jobs;
		}
	}     /* while */

	/* Add newly releasing jobs to ref_count array.
	   Increment ref count for all jobs in ref_count array. */
	for (set_idx = 0; set_idx < p_set->actual_num_jobs; ++set_idx)
	{
		found_job = XFALSE;
		for (array_idx = 0; array_idx < num_releasing_jobs; ++array_idx)
		{
			if ((p_set->p_jobs[set_idx] == releasing_jobs[array_idx].releasing_job) &&
				(releasing_jobs[array_idx].tuner_id == tuner_id))
			{
				found_job = XTRUE;

				/* Assert if releasing for too long */
				stat = JOBS_GetJobByHandle(p_set->p_jobs[set_idx], &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetType(p_job, &job_type);
				XERR_OK_AB(stat);

				switch (job_type)
				{
				case E_RCM_JOB_TYPE_LIVE:
					release_idx = LIVE_IDX;
					break;
				case E_RCM_JOB_TYPE_RECORDING:
					release_idx = REC_IDX;
					break;
				case E_RCM_JOB_TYPE_REVIEW_BUFFER:
					release_idx = RB_IDX;
					break;
				case E_RCM_JOB_TYPE_DATA_ACQUISITION:
					release_idx = DA_IDX;
					break;
				default:
					break;
				}                 /* switch */
				XDEBUG_ASSERT((0 <= release_idx) && (release_idx < MAX_JOB_TYPES));

				if (releasing_jobs[array_idx].reference_count >= max_release_iterations[release_idx])
				{
					XDEBUG_WARNING_4(0u, "Job 0x%x Type %d releasing tuner %d for more than %d cycles",
									 releasing_jobs[array_idx].releasing_job,
									 job_type, tuner_id,
									 releasing_jobs[array_idx].reference_count);
#ifdef RCM_PATCHES
					/* Reinstate this assert when we've got the number of
					   releasing cycles tuned */
					/* XDEBUG_ASSERT_ZERO("Illegal state - job not releasing resources"); */
#endif              /* RCM_PATCHES */
				}
				releasing_jobs[array_idx].reference_count++;
				/* break the loop over entries in the releasing list */
				break;
			}
		}         /* Loop over ref_count array */
		if (found_job == XFALSE)
		{
			/* Add job to ref_count array */
			XDEBUG_ASSERT((num_releasing_jobs + num_new_releasing_jobs)
						  < RELEASING_JOBS_REF_COUNT_ARRAY_SIZE);
			releasing_jobs[num_releasing_jobs + num_new_releasing_jobs].releasing_job
																						= p_set->p_jobs[set_idx];
			releasing_jobs[num_releasing_jobs + num_new_releasing_jobs].reference_count = 1;
			releasing_jobs[num_releasing_jobs + num_new_releasing_jobs].tuner_id		= tuner_id;

			/* Update num_releasing_jobs only at the end to avoid unnecessary
			   checks when checking if current releasing job is already in
			   ref_count array */
			num_new_releasing_jobs++;
		}
	}     /* Loop over currently releasing */

	num_releasing_jobs += num_new_releasing_jobs;

	XDEBUG_EXIT_POINT;
	return;
}


PRVFUNC XBOOL TUNER_USERS_FindJob(
	_in_ TUNER_USERS             *p_tuner_users,
	_in_ XRCM_JOB_HANDLE job_handle,
	_out_ int                             *p_set,
	_out_ int                             *p_position)
{
	for ((*p_set) = 0; (*p_set) < MAX_TUNER_USERS_GROUPS; ++(*p_set))
	{
		(*p_position) = JOBS_SET_FindJob(
			&(p_tuner_users->sets[*p_set]), job_handle);

		if ((*p_position) >= 0)
		{
			return XTRUE;
		}
	}

	(*p_set)		= -1;
	(*p_position)	= -1;

	return XFALSE;
}

PRVFUNC XBOOL TUNER_USERS_IsValidTransition(
	_in_ RCM_USE_ASSIGNMENT_STATE old_state,
	_in_ RCM_USE_ASSIGNMENT_STATE new_state)
{
	XDEBUG_DEFINE_FUNC(TUNER_USERS_IsValidTransition)
	switch (old_state)
	{
	case E_RCM_USE_ASSIGNMENT_STATE_UNDEF:
		switch (new_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
			return XFALSE;
		default:
			break;
		}
		break;

	case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
		switch (new_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
		case E_RCM_USE_ASSIGNMENT_STATE_UNDEF:
			return XFALSE;
		default:
			break;
		}
		break;

	case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
		switch (new_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
		case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
			return XFALSE;
		default:
			break;
		}
		break;

	default:
		XDEBUG_WARNING_1(0u, "Unexpected old state %d", old_state);
		return XFALSE;
	}

	return XTRUE;
}

PRVFUNC XSTATUS PrinterTimer(ALARM_ABS *p_timer)
{
	XDEBUG_DEFINE_FUNC(PrinterTimer)

	XSTATUS stat = X_OK;
	static ALARM_ABS	timer;
	XMSG				xmsg;

	xmsg.XCLASS = XTVSER_MSG_CLASS;
	xmsg.XTYPE	= E_RCM_NOTIFY_INTERNAL_PERIODICAL_PRINTING;

	/* Fix is done for w.r.t MSCQ990617 for Bharti DVR Lite, check the XINIT state
	   before send the INTERNAL_PERIODICAL_PRINTING message to itself  */

	if (RCM_IsInPvrMode() == XFALSE)
	{
		stat = XSTATUS_NOT_INITIALIZED;
		ALARM_ClearABS(&timer);
		XERR_OK_GO(stat);
	}

	/* Send notification to RCM */
	stat = RCM_SendMessage(&xmsg);
	XERR_OK_GO(stat); /* don't abort, func can fail upon system shutdown */

	XDEBUG_ASSERT(p_timer == XNULL || p_timer == &timer);

	/* this should be called only after system is up */
	stat = TDATE_GetCurrent(&(timer.time));
	XERR_OK_AB(stat);

	timer.time			= TDATE_Add(timer.time, (TUNER_PRINTING_PERIOD * 1000));
	timer.timer_proc	= PrinterTimer;

	ALARM_ClearABS(&timer);
	ALARM_SetABS(&timer);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS PeriodicalStatusPrinter(XMSG *p_msg)
{
	int			i;
	int			j;
	XULONG		user_free_size;
	XULONG		user_max_size;
	XULONG		network_free_size;
	XULONG		network_max_size;
	XULONG		total_free_size;
	XULONG		total_max_size;
	XSTATUS		stat = X_OK;

	static char line[SINGLE_LINE_STRLEN];

	XDEBUG_DEFINE_FUNC(TP)


	if ((p_msg->XTYPE != E_RCM_NOTIFY_INTERNAL_PERIODICAL_PRINTING) || (RCM_IsInPvrMode() == XFALSE))
	{
		return X_OK;
	}

	XDEBUG_LOW_REPORT_0(0u, "------------ RCM Tuner Printing : Begin -----------------");

	for (i = 0; i < MW_MAX_TUNERS; ++i)
	{
		XDEBUG_LOW_REPORT_1(0u, "Tuner #%d", i + 1);
		for (j = 0; j < MAX_TUNER_USERS_GROUPS; ++j)
		{
			if (j != REQUIRED_SET_INDEX)
			{
				sprintf(line, "\t%s: %s", TunerUsersSetNames[j],
						JOBS_SET_ToString(&(TunerUsers[i].sets[j])));
				XDEBUG_LOW_REPORT_1(0u, "%s", line);
			}
			if (j == RELEASING_SET_INDEX)
			{
				/* Job set of jobs that RELEASING their tuner */
				CheckReleasingJobsConsistency(&(TunerUsers[i].sets[j]), i + 1);
			}
		}
	}

	XDEBUG_LOW_REPORT_0(0u, "------------ RCM Tuner Printing : End   -----------------");

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	if( XFALSE == stopDeviceActivity )
	{
#endif
		/* disk status print */

	XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &user_free_size);
	XQUOTA_GetMaxSizeInKB(XQUOTA_ID_USER, &user_max_size);

	XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &network_free_size);
	XQUOTA_GetMaxSizeInKB(XQUOTA_ID_NETWORK, &network_max_size);


	XUTIL_DiskFreeSizeInKB(&total_free_size);
	XUTIL_DiskSizeInKB(&total_max_size);

	XDEBUG_LOW_REPORT_3(0u, "%-15s\t%-10s\t%-10s", "Quota", "Max", "Free");
	XDEBUG_LOW_REPORT_3(0u, "%-15s\t%-10u\t%-10u", "User", user_max_size, user_free_size);
	XDEBUG_LOW_REPORT_3(0u, "%-15s\t%-10u\t%-10u", "Network", network_max_size, network_free_size);
	XDEBUG_LOW_REPORT_3(0u, "%-15s\t%-10u\t%-10u", "Total", total_max_size, total_free_size);

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	}
	else
	{
		stopDeviceActivity = XFALSE;
	}
#endif

	XDEBUG_LOW_REPORT_0(0u, "------------ RCM Conflict Handles Printing : Begin   -----------------");

	stat = CM_PrintAllOpenConflicts();
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_0(0u, "------------ RCM Conflict Handles Printing : End   -----------------");

	XDEBUG_LOW_REPORT_0(0u, "------------ RCM Status Printing : End -----------------");

	XDEBUG_EXIT_POINT;
	return X_OK;
}

#endif

PUBFUNC XSTATUS RCM_PROJ_GetConflictResponseTime(_out_ XULONG *notify_response_time,
															_out_ XULONG *close_response_time)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetConflictResponseTime)

	XSTATUS stat = X_OK;

#ifdef XTVSER_FEATURE_URCM_SUPPORT /* Response Timer is not set for URCM */
	*notify_response_time = 0;
	*close_response_time  = 0;
#else
	*notify_response_time = CONFLICT_NOTIFICATION_RESPONSE_TIME;
	*close_response_time  = CONFLICT_CLOSE_RESPONSE_TIME;;
#endif

	return stat;

}

PUBFUNC XSTATUS RCM_PROJ_GetDiskLabel(_in_ XCATHANDLE catalogHandle, _in_ XPROGHANDLE prog_handle,
									  _in_out_ XUCHAR *diskLabel)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_GetDiskLabel)

	XSTATUS stat = X_OK;
	/*for ehdd feature is enabled*/
#ifdef  XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	stat = XCATALOG_GetPropString(catalogHandle, prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID, diskLabel);
	XERR_OK_AB(stat);
/*mainly applicable for DVR LITE*/
#else
	stat = XCATALOG_GetPropString(catalogHandle, prog_handle, E_XCATALOG_PROP_DISK_LABEL, diskLabel);
	XERR_OK_AB(stat);
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS RCM_PROJ_IsTunerReservedForLive(_out_ XBOOL *p_is_tuner_reserved) {
   XDEBUG_DEFINE_FUNC(RCM_PROJ_IsTunerReservedForLive)
   XSTATUS stat              = X_OK;
   XBOOL   is_tuner_reserved = XFALSE;

   if(p_is_tuner_reserved != XNULL)
   {
       *p_is_tuner_reserved = XFALSE;
   }

   stat = XSETUP_GetTunerReservedForLive(&is_tuner_reserved);

   if (stat == X_OK)
   {
      *p_is_tuner_reserved = is_tuner_reserved;
   }
   else if (stat == XSTATUS_PVR_NOT_ENABLED)
   {
      stat = X_OK;
   }
   else if (stat != X_OK)
   {
      XDEBUG_LOW_REPORT_1(0u, "Error returned from xsetup stat[%d]", stat);
   }

   XDEBUG_LOW_REPORT_2(0u, "RCM_PROJ_IsTunerReservedForLive=>  %d and stat = %d ", *p_is_tuner_reserved, stat);

   return stat;
}

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)

PUBFUNC XSTATUS RCM_PROJ_Get_Total_Reserved_Jobs(XSHORT *p_total_no_reserved_jobs)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_Get_Reserved_Job_Count)
	XSTATUS stat = X_OK;

	*p_total_no_reserved_jobs = gs_total_no_reseved_jobs;

	return stat;
}

PUBFUNC XSTATUS RCM_PROJ_Get_Reserved_Job_Count(RCM_RESERVED_JOB_TYPE job_type, XUSHORT *p_no_of_jobs)
{
	XDEBUG_DEFINE_FUNC(RCM_PROJ_Get_Reserved_Job_Count)
    XSTATUS stat = X_ERROR;
	*p_no_of_jobs = 0;
	
    if(job_type >= E_RCM_RESERVED_JOB_TYPE_LIVE && job_type < E_RCM_RESERVED_JOB_TYPE_END)
	{
        *p_no_of_jobs = gs_reserved_job_config[job_type].no_of_jobs;
		  stat = X_OK;
	}
	XDEBUG_EXIT_POINT;

	return stat;
}
#endif
