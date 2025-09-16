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
#include <stdlib.h> /* for qsort */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "rcm_common.h"
#include "observed_container.h"
#include "contexts_manager.h"
#include "views_manager.h"
#include "recording_job.h"
#include "live_job.h"
#include "conflict_policy.h"
#include "rcm_proj_funcs.h"
#include "rcm_proj_defs.h"
#include "tdate.h"
#include "tuner_imm_conf.h"
#include "ric.h"
#include "tuner_resource_instance.h"
#include "job_private.h"
#include "job.h"
#include "resource_uses.h"


/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("fast_forward.c", RCM)

#define NO_PTT_IN_FF

/* max number of client information (instruction/reytry/denied info)*/
#define MAX_INFO_BUFFER_NUM		(40)//(20) increased to 40 for 4SR

#define ILLEGAL_INFO_INDEX		(-1)


/* point of interest definition */
typedef struct _POI_TYPE_DEF
{
	RCM_JOB_TYPE	job_type;
	POI_TYPE		poi_type;
} POI_TYPE_DEF;


/* point of interest filter data */
typedef struct _POI_FILTER
{
	int				startTime;
	int				timePeriod;
	int				poi_type_num;
	POI_TYPE_DEF	*p_poi_types;
} POI_FILTER;


/* point of interest element */
/*typedef struct _POI
   {
        XRCM_JOB_HANDLE		job;
        POI_TYPE			type;
        XULONG				time;
   } POI;*/


/* list of callback information types */
typedef enum _FF_INFORMATION_TYPE
{
	E_FF_INFORMATION_TYPE_UNDEF = 0,
	E_FF_INFORMATION_TYPE_ITERATOR,
	E_FF_INFORMATION_TYPE_RETRY,
	E_FF_INFORMATION_TYPE_DENIED,
	E_FF_INFORMATION_TYPE_LAST
} FF_INFORMATION_TYPE;


/* buffer to include the required instruction (retry, denied or iterator */
typedef struct _INFORMATION_BUFFER
{
	FF_INFORMATION_TYPE type;
	union
	{
		XRCM_JOB_HANDLE				job_handle;                 /* used on RETRY or DENIED */
		RCM_INSTRUCTION_ITERATOR	instruction;                /* used when type is ITERATOR */
	} specific;
} INFORMATION_BUFFER;



/*****************************************************************************\
   \Variables
\*****************************************************************************/
const XUCHAR	FF_client_name[] = "RCM_FastForward";

static XBOOL	FastForwardActive = XFALSE;     /* whether during FF algorithm */

static POI		POIs_list[MAX_POIS_IN_LIST];    /* list of points of interest */

/* side effected information - retry, denied or actions instructions */
static INFORMATION_BUFFER	informationBuffer[MAX_INFO_BUFFER_NUM];
static int					infoIndex = ILLEGAL_INFO_INDEX;

static RCM_CLIENT_HANDLE	ff_rcm_client_handle;
static RCM_CLIENT			ff_rcm_client;

/* For debug */
XRCM_JOB_HANDLE live;
RCM_JOB			*p_live_job;
/*****************************************************************************\
   \Private Functions declarations
\*****************************************************************************/
PRVFUNC XSTATUS            SetDeferredMonitoredJob(_in_ XRCM_JOB_HANDLE monitoredJob, _in_ XBOOL deferred);

PRVFUNC XSTATUS            FFCheckConflict(_in_ MONITORED_JOB_SET*    monitored_clone_set,
										   _in_ POI                             **p_poi_list,
										   _in_ int list_len,
										   _in_ PROP_USE_HANDLE dataHandle,
										   _in_ XRCM_JOB_HANDLE dummy_monitored_cloned_handle,
										   _out_ XBOOL                   *p_is_conflict_exists);

PRVFUNC XSTATUS CollectPOIs(_in_ XULONG startTime,
							_in_ int timePeriod,
							_in_ XBOOL consider_eit,
							_out_ POI               **p_poi_list,
							_out_ int               *p_list_len);

PRVFUNC XSTATUS SortPOIs(_in_out_ POI          **p_poi_list,
						 _in_ int list_len);




PRVFUNC int                ComparePOI(_in_ const void* element1, _in_ const void* element2);

PRVFUNC XSTATUS UpdateJobByPOI(_in_ POI *p_poi);

PRVFUNC XSTATUS DoRelevantActionOfPOI(_in_ POI *p_poi);

PRVFUNC XSTATUS            ProcessInformationBuffer(_in_ MONITORED_JOB_SET* monitored_clone_set, _out_ XBOOL* p_isConflictExist, MONITORED_JOB_SET* monitored_lost_set);

PRVFUNC XSTATUS SetDependantJobs(
	_in_ XRCM_JOB_HANDLE monitoredHandle,
	_in_ POI                                **p_poi_list,
	_in_ int end_pos,
	_in_ PROP_USE_HANDLE dataHandle);

PRVFUNC XSTATUS SetAffectingJobs(_in_ POI **           p_poi_list,
								 _in_ int end_pos,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _in_ MONITORED_JOB_SET*    other_monitored_job_set,
								 _in_ MONITORED_JOB_SET*    monitored_lost_set);


PRVFUNC void FF_ClientRetry(_in_ XRCM_JOB_HANDLE job);

PRVFUNC void               FF_ClientPerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator);

PRVFUNC XSTATUS CopyConflictData(_in_ PROP_USE_HANDLE dataHandle);

PRVFUNC XSTATUS            SetFlag(_in_ RCM_JOB* p_job, _in_ PROP_USE_HANDLE dataHandle, _in_ int flag);





PRVFUNC XSTATUS	HandleLiveInStart(_in_ MONITORED_JOB_SET* job_handle);

PRVFUNC XSTATUS            HasTuner(_in_ RCM_JOB* p_job, _out_ XBOOL* p_has_tuner);

PRVFUNC XSTATUS FF_MarkAffectingJob(_in_ OBC_READ_ITERATOR itr,
									_in_ XBOOL protected_job_exists,
									_in_ PROP_USE_HANDLE dataHandle,
									XRCM_JOB_HANDLE current_job_handle,
									_in_ MONITORED_JOB_SET*    monitored_lost_set);


PRVFUNC XBOOL FAST_FORWARD_INTL_DepenedantJobFilter(_in_ OBC_OBJECT obj,
													_in_ void*        p_view_data,
													_in_ void*        p_specific_data);

PRVFUNC XSTATUS FilterAffectingjobs(PROP_USE_HANDLE data_handle,
						MONITORED_JOB_SET* monitor_lost_job_set);


PRVFUNC XSTATUS ResetAffectingJobsOfOtherFrontEndType(OBC obc, OBC_VIEW view, XFRONTEND_TYPE monitored_job_fe_type,
													  int max_sr, PROP_USE_HANDLE dataHandle);

PRVFUNC XSTATUS GetNoOfJobsOfTypeMonitoredFeTypeItrUptoMaxsrCount(OBC obc, OBC_VIEW view, PROP_USE_HANDLE data_handle,
												 XFRONTEND_TYPE monitor_lost_job_fe_type, int max_sr, XULONG *no_of_jobs);

PRVFUNC XSTATUS ResetFlag(_in_ RCM_JOB                 *p_job,
						  _in_ PROP_USE_HANDLE dataHandle,
						  _in_ int flag);

PRVFUNC XSTATUS FF_IsRealDependentJobExists(_in_ MONITORED_JOB_SET*    monitored_lost_set,
										 _in_ XRCM_JOB_HANDLE dependent_job_handle,
										  _out_ XBOOL*               p_isDependentJobExists);



/*****************************************************************************\
   \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void FF_Init(void)
{
	XDEBUG_DEFINE_FUNC(FF_Init)

	XSTATUS stat = X_OK;
	/* register as an RCM client */
	ff_rcm_client.retry_assignment		= FF_ClientRetry;
	ff_rcm_client.perform_instructions	= FF_ClientPerformInstruction;

	strcpy(ff_rcm_client.name, "ff_client_name");

	stat = RCM_AddClient(&ff_rcm_client, &ff_rcm_client_handle);
	XERR_OK_GO(stat);
	XDEBUG_EXIT_POINT;
	return;
}

PUBFUNC XBOOL FF_IsFastForwardActive(void)
{
	return FastForwardActive;
}


/*===========================================================================*/
PUBFUNC XSTATUS FF_RunFastForward(_in_ OBC_READ_ITERATOR itr,
								  _in_ MONITORED_JOB_SET*    monitored_job_set,
								  _in_ int monitoredPeriod,
								  _in_ PROP_USE_HANDLE use_handle,
								  _in_ XBOOL consider_eit,
								  _out_ XBOOL                           *p_isConflictExist)
{
	XSTATUS				stat = X_OK;
	int					list_len;
	POI					*p_poi_list;
	XTIME				currentTime;
	MONITORED_JOB_SET	monitored_clone_set;
	int					size;
	XUSHORT				loop							= 0;
	XRCM_JOB_HANDLE		dummy_monitored_cloned_handle	= XRCM_JOB_HANDLE_ILLEGAL;

	XDEBUG_DEFINE_FUNC(FastForward)

	ENTER_NON_ENTRANT;

	//   live = monitoredJob;
	monitored_clone_set.num_jobs = 0;

	/* The av section is comment because the itr over the new context is given
	   to this function.*/
	stat = TDATE_GetCurrent(&currentTime);
	/* if error in last function, it is because time is not available in system.
	   In such a case FF returns no conflict */
	if (stat != X_OK)
	{
		*p_isConflictExist = XFALSE;
		XERR_RECOVER(stat);
		EXIT_NON_ENTRANT;
		return stat;
	}

	FastForwardActive = XTRUE;

	p_poi_list = &POIs_list[0];

	stat = OBC_Iterator_GetSize(itr, &size);
	XERR_OK_AB(stat);

	stat = RCM_CONTEXT_Open(size, itr, XNULL, ff_rcm_client_handle, E_CTX_REF_POINT_CLEAN);
	XERR_OK_AB(stat);

	stat = CollectPOIs(currentTime.time, monitoredPeriod, consider_eit, &p_poi_list, &list_len);
	XERR_OK_AB(stat);

	stat = SortPOIs(&p_poi_list, list_len);
	XERR_OK_AB(stat);

	for (; loop < monitored_job_set->num_jobs; loop++)
	{
        RCM_JOB * p_job;
        XBOOL   is_dummy = XFALSE;
#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
        RCM_JOB_TYPE job_type;
#endif
        stat = JOBS_GetJobByHandle(monitored_job_set->jobs[loop], &p_job);
        XERR_OK_AB(stat);
#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
        stat = JOB_GetType (p_job, &job_type);
        XERR_OK_AB(stat);

        if(job_type == E_RCM_JOB_TYPE_LIVE)
        {
#endif
            stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
            XERR_OK_AB(stat);

            stat = JOBS_GetJobClonedChild(monitored_job_set->jobs[loop], &monitored_clone_set.jobs[monitored_clone_set.num_jobs]);
            XERR_OK_AB(stat);

            if (is_dummy == XTRUE)
            {
                dummy_monitored_cloned_handle = monitored_clone_set.jobs[monitored_clone_set.num_jobs];
            }
#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
        }
        else
        {
            stat = JOBS_GetJobClonedChild(monitored_job_set->jobs[loop], &monitored_clone_set.jobs[monitored_clone_set.num_jobs]);
            XERR_OK_AB(stat);
        }
#endif
        monitored_clone_set.num_jobs++;
	}

	stat = HandleLiveInStart(&monitored_clone_set);
	XERR_OK_AB(stat);

	stat = FFCheckConflict(&monitored_clone_set, &p_poi_list,
						   list_len, use_handle, dummy_monitored_cloned_handle,
						   p_isConflictExist);
	XERR_OK_AB(stat);

	loop = 0;

	for (; loop < monitored_job_set->num_jobs; loop++)
	{
		/* cancel deferred status of monitored job , required ??? TBD */
		stat = SetDeferredMonitoredJob(monitored_clone_set.jobs[loop], XFALSE);
		XERR_OK_AB(stat);
	}

	/* If there is a conflict copy the data to the "real" context*/
	if (*p_isConflictExist)
	{
		stat = CopyConflictData(use_handle);
		XERR_OK_AB(stat);
	}
	stat = RCM_CONTEXT_Close();
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	FastForwardActive = XFALSE;

	EXIT_NON_ENTRANT;

	return stat;
}



/*****************************************************************************\
   \Private Functions bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------/
   \Description: Sets deferred status ON/OFF
   \Parameters:
        monitoredJob: The job to be set deferred/not deferred
        deferred: if XTRUE deferred will be set ON, and OFF for FALSE
 \*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetDeferredMonitoredJob(_in_ XRCM_JOB_HANDLE monitoredJob,
										_in_ XBOOL deferred)
{
	XSTATUS					stat = X_OK;
	RCM_JOB					*p_job;
	XULONG					strategy;
	RCM_JOB_PROPERTY_VALUE	propVal;

	XDEBUG_DEFINE_FUNC(SetDeferredMonitoredJob)

	stat = JOBS_GetJobByHandle(monitoredJob, &p_job);
	XERR_OK_GO(stat);

	stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &propVal);
	XERR_OK_GO(stat);

	strategy = propVal.value.ulongVal;
	if (deferred)
	{
		strategy |= F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE;         /* set deferred ON */
	}
	else
	{
		strategy &= ~F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE;         /* set deferred OFF */
	}

	stat = JOB_SetPropNumber(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, strategy);
	XERR_OK_GO(stat);

	stat = JOB_GetProp(p_job, E_LIVE_PROP_IS_BOOSTED, PROP_USE_ILLEGAL, &propVal);
	XERR_OK_AB(stat);

	if (propVal.value.boolVal)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Live job  0x%x is boosted", monitoredJob);
	}
	else
	{
		XDEBUG_HIGH_REPORT_1(0u, "Live job  0x%x is NOT boosted", monitoredJob);
	}
	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------/
   \Description: Checks whether there is an expected conflict in the requested
                                period of time.
   \Parameters:
        p_poi_list: list of POI in the checked time scope
        list_len:   number of actual POIs in the list
 \*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FFCheckConflict(_in_ MONITORED_JOB_SET*    monitored_clone_set,
								_in_ POI                             **p_poi_list,
								_in_ int list_len,
								_in_ PROP_USE_HANDLE dataHandle,
								_in_ XRCM_JOB_HANDLE dummy_monitored_cloned_handle,
								_out_ XBOOL                   *p_is_conflict_exist)
{
	XSTATUS				stat = X_OK;
	int					poi_pos;
	XBOOL				monitored_lost	= XFALSE;
	int					next_time		= 0;
	int					current_time	= 0;
	int					array_index		= 0;
	MONITORED_JOB_SET	monitored_lost_set;
	XUSHORT				loop = 0;
	MONITORED_JOB_SET	other_monitored_job_set;

	XDEBUG_DEFINE_FUNC(FFCheckConflict)

	/* Safe init */
	* p_is_conflict_exist				= XFALSE;
	other_monitored_job_set.num_jobs	= 0;

	/* clean information buffer list */
	infoIndex = ILLEGAL_INFO_INDEX;

	if (dummy_monitored_cloned_handle != XRCM_JOB_HANDLE_ILLEGAL)
	{
		for (loop = 0; loop < monitored_clone_set->num_jobs; loop++)
		{
			if (monitored_clone_set->jobs[loop] != dummy_monitored_cloned_handle)
			{
				other_monitored_job_set.jobs[other_monitored_job_set.num_jobs++] = monitored_clone_set->jobs[loop];
			}
		}
	}

	/* go over all relevant POIs */
	for (poi_pos = 0; poi_pos < list_len; ++poi_pos)
	{
		/* save the current time of POI, and the time of the next POI */
		current_time = (int) (*p_poi_list)[poi_pos].time;
		if (poi_pos < (list_len - 1))
		{
			next_time = (int) (*p_poi_list)[poi_pos + 1].time;
		}
		/* update the job directly without batch update */
		UpdateJobByPOI(&(*p_poi_list)[poi_pos]);
		XERR_OK_GO(stat);

		/* Process the info buffer only after all actions of POIs with same time
		   are done or if it the last poi.*/
		if ((current_time != next_time) || (poi_pos == (list_len - 1)))
		{
			/* Iterate over all the poi_pos that were updated at the same time. */
			while (array_index <= poi_pos)
			{
				stat = DoRelevantActionOfPOI(&(*p_poi_list)[array_index]);
				XERR_OK_GO(stat);

				++array_index;
			}
			/* now process the created information buffer */
			stat = ProcessInformationBuffer(monitored_clone_set, &monitored_lost, &monitored_lost_set);
			XERR_OK_GO(stat);

			/* conflict was found, find conflict query jobs */
			if (monitored_lost)
			{
				for (loop = 0; loop < monitored_clone_set->num_jobs; loop++)
				{
					stat = SetDependantJobs(monitored_clone_set->jobs[loop], p_poi_list, poi_pos, dataHandle);
					XERR_OK_GO(stat);
				}

				stat = SetAffectingJobs(p_poi_list, poi_pos, dataHandle, &other_monitored_job_set,&monitored_lost_set);
				XERR_OK_GO(stat);
				/*filter out the unwanted jobs from the affecting list*/
				stat = FilterAffectingjobs(dataHandle, &monitored_lost_set);
				XERR_OK_GO(stat);
				*p_is_conflict_exist = XTRUE;
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS FilterAffectingjobs(PROP_USE_HANDLE data_handle, MONITORED_JOB_SET* monitor_lost_job_set)
{
	XSTATUS						stat = X_OK;
	RCM_JOB						* p_monitor_lost_job;
	OBC							obc;
	VIEW_REFERENCE				* p_view_ref = XNULL;
	TUNER_IMM_CONF_VIEW_DATA	data;
	void						* p_data;
	XFRONTEND_TYPE				front_end_index;
	XFRONTEND_TYPE				monitor_lost_job_fe_type;
	int							num_of_frontend_enabled_sr;
	int							sum_of_fe_sr					= 0;
	int							max_sr							= 0;
	int							monitor_lost_job_fe_sr			= 0;
	XULONG						no_of_jobs_of_type_monitored_fe = 0;

	XDEBUG_DEFINE_FUNC(FilterAffectingjobs)

	/*find the sum of fe sr of all the fe types, we need the sum of fe sr to comapre
	with max sr if both are same then we can filter out the other jobs having different fe type 
	other than monitored job fe type.*/
	for (front_end_index = XCABLE_FRONTEND; front_end_index < XLAST_FRONTEND; front_end_index++)
	{
		num_of_frontend_enabled_sr	= 0;
		stat = RCM_PROJ_GetNumOfSROnFrontendType(front_end_index, &num_of_frontend_enabled_sr);
		XERR_OK_AB(stat);
		sum_of_fe_sr += num_of_frontend_enabled_sr;
	}
	/*get the max sr*/
	stat = RCM_PROJ_GetNumOfSR(&max_sr);
	XERR_OK_AB(stat);

	/*for now will consider 0th index in monitor_lost_job_set later we could decide 
	which index to consider*/
	stat = JOBS_GetJobByHandle(monitor_lost_job_set->jobs[0], &p_monitor_lost_job);
	XERR_OK_GO(stat);

	stat = JOB_GetFrontEndType(p_monitor_lost_job, &monitor_lost_job_fe_type);
	XERR_OK_AB(stat);

	/*get the no of fe sr of  monitored job fe type*/
	stat = RCM_PROJ_GetNumOfSROnFrontendType(monitor_lost_job_fe_type, &monitor_lost_job_fe_sr);
	XERR_OK_AB(stat);


	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_GO(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_GO(stat);

	/*find out all the jobs which are set as affecting to filter out the unwanted jobs*/
	data.prop_handle	= data_handle;
	data.info_flag		= F_REC_TUNER_IMM_CONF_AFFECTING;

	p_data	= &data;
	stat	= OBC_View_Enable(p_view_ref->view, obc, XNULL, p_data);
	XERR_OK_AB(stat);
	/*if sum of fe sr and max sr are same then filter out the other jobs having different fe type
	other than monitored job fe type*/
	/*in case of homogeneous tuners and SBB cases will succed here*/
	if (sum_of_fe_sr == max_sr)
	{
		/*filter out the jobs having differnt front end type other than monitored job*/
		stat = ResetAffectingJobsOfOtherFrontEndType(obc, p_view_ref->view, monitor_lost_job_fe_type, max_sr, data_handle);
		XERR_OK_GO(stat);
	}
	/*if the max sr and sum of fe sr are not same then need to fileter out the unwanted jobs only
	if the below condition succeds,otherwise filter is not required because different jobs having
	different fe type other than monitored job fe type will also be the affecting jobs*/
	/*Specifc for VIASAT DTT case*/
	else if (monitor_lost_job_fe_sr < max_sr)
	{
		/*iterate and get the no of jobs of type monitored job fe type*/
		stat = GetNoOfJobsOfTypeMonitoredFeTypeItrUptoMaxsrCount(obc, p_view_ref->view, data_handle,
												monitor_lost_job_fe_type, max_sr, &no_of_jobs_of_type_monitored_fe);
		XERR_OK_GO(stat);
		if (no_of_jobs_of_type_monitored_fe >= monitor_lost_job_fe_sr)
		{
			/*filter out the jobs having differnt front end type other than monitored job*/
			stat = ResetAffectingJobsOfOtherFrontEndType(obc, p_view_ref->view, monitor_lost_job_fe_type, max_sr, data_handle);
			XERR_OK_GO(stat);
		}
	}

	XDEBUG_EXIT_POINT;
	if (p_view_ref != XNULL)
	{
		stat = OBC_View_Disable(p_view_ref->view);
		XDEBUG_ASSERT(stat == X_OK);

		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}


PRVFUNC XSTATUS ResetAffectingJobsOfOtherFrontEndType(OBC obc, OBC_VIEW view, XFRONTEND_TYPE monitored_job_fe_type,
													  int max_sr, PROP_USE_HANDLE dataHandle)
{
	XSTATUS					stat = X_OK;
	OBC_READ_ITERATOR		itr;
	XRCM_JOB_HANDLE			jobHandle;
	int						numReturned;
	RCM_JOB					* p_job;
	XBOOL					is_dirty;
	XFRONTEND_TYPE			front_end_type;

	XDEBUG_DEFINE_FUNC(ResetAffectingJobsOfOtherFrontEndType)

	stat = OBC_View_GetIterator(obc, view, &itr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
	XERR_OK_GO(stat);
	while (numReturned > 0)
	{
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_GO(stat);
		stat = JOB_GetFrontEndType(p_job, &front_end_type);
		XERR_OK_AB(stat);

		if (monitored_job_fe_type != front_end_type)
		{
			/*reset the affecting flag for the job*/
			stat = ResetFlag(p_job, dataHandle, F_REC_TUNER_IMM_CONF_AFFECTING);
			XERR_OK_AB(stat);
		}
		/*loop untill it reaches the count same as maxsr*/
		stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
		XERR_OK_GO(stat);
	}

	stat = OBC_View_ReleaseIterator(itr);
	XERR_OK_GO(stat);


	XDEBUG_EXIT_POINT;
	return stat;
}
PRVFUNC XSTATUS GetNoOfJobsOfTypeMonitoredFeTypeItrUptoMaxsrCount(OBC obc, OBC_VIEW view, PROP_USE_HANDLE data_handle,
												 XFRONTEND_TYPE monitor_lost_job_fe_type, int max_sr, XULONG *no_of_jobs)
{
	XSTATUS					stat = X_OK;
	OBC_READ_ITERATOR		itr;
	XRCM_JOB_HANDLE			jobHandle;
	int						numReturned;
	RCM_JOB					* p_job;
	XBOOL					is_dirty;
	XFRONTEND_TYPE			front_end_type;
	XULONG					count_of_jobs = 0;

	XDEBUG_DEFINE_FUNC(GetNoOfJobsOfTypeMonitoredFeTypeItrUptoMaxsrCount)

	stat = OBC_View_GetIterator(obc, view, &itr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
	XERR_OK_GO(stat);
	/*initialize it to zero*/
	*no_of_jobs = 0;
	while (numReturned > 0)
	{
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_GO(stat);
		stat = JOB_GetFrontEndType(p_job, &front_end_type);
		XERR_OK_AB(stat);
		count_of_jobs++;

		if (monitor_lost_job_fe_type == front_end_type)
		{
			/*increment the no of jobs*/
			(*no_of_jobs)++;
		}
		/*loop untill it reaches the count same as maxsr,  we need not
		consider all the jobs as there will be more jobs starting at the same time
		due to schedule change or remote booking , since the list is sorted in the
		descending priority order,so we can consider the no of jobs same as max sr*/
		if (count_of_jobs >= max_sr)
		{
			break;
		}
		stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
		XERR_OK_GO(stat);
	}

	stat = OBC_View_ReleaseIterator(itr);
	XERR_OK_GO(stat);


	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------/
   \Description: Collects list of start body and end body POIs.
   \Parameters:
        monitoredTime:	 time to start monitor from
        monitoredPeriod: how much seconds to monitor
        p_poi_list:		 the returned POIs list
        p_list_len:		 number of returned POIs in list
 \*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CollectPOIs(_in_ XULONG monitoredTime,
							_in_ int monitoredPeriod,
							_in_ XBOOL consider_eit,
							_out_ POI               **p_poi_list,
							_out_ int               *p_list_len)
{
	XSTATUS					stat = X_OK;
	OBC						obc;
	OBC_READ_ITERATOR		itr;
	XRCM_JOB_HANDLE			jobHandle;
	XRCM_JOB_HANDLE			parentHandle;
	RCM_JOB					*p_job;
	RCM_JOB					*p_parent_job;
	RCM_JOB_TYPE			jobType;
	static POI				job_pois[MAX_POIS_IN_LIST];
	XULONG					startTime;
	XLONG					duration;
	RCM_JOB_PROPERTY_VALUE	propValue;
	int						numReturned;
	int						i;
	XBOOL					isDirty;
	XBOOL					ignoreJob = XFALSE;
	POI_SET					poi_set;
	POI_SET_TYPE			poi_set_type = E_POI_SET_TYPE_STANDARD;

	XDEBUG_DEFINE_FUNC(CollectPOIs)

	ENTER_NON_ENTRANT;

	poi_set.pois_list_size	= MAX_POIS_IN_LIST;
	poi_set.pois_list		= job_pois;
	*p_list_len				= 0;

	if (consider_eit)
	{
		poi_set_type = E_POI_SET_TYPE_LATE_EIT_EXTENSION;
	}

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_GO(stat);

	stat = OBC_View_GetIterator(obc, OBC_DEFAULT_VIEW, &itr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &isDirty);
	XERR_OK_GO(stat);

	while (numReturned == 1)
	{
		stat = JOBS_GetJobByHandle(jobHandle, &p_job);
		XERR_OK_AB(stat);
		stat = JOB_GetType(p_job, &jobType);
		XERR_OK_AB(stat);

		/* ignore non-recording jobs */
		if (jobType != E_RCM_JOB_TYPE_RECORDING)
		{
			ignoreJob = XTRUE;
		}

		if (!ignoreJob)
		{
			stat = JOB_GetProp(p_job, E_REC_PROP_IS_STORED, PROP_USE_ILLEGAL, &propValue);
			XERR_OK_AB(stat);
			/* ignored stored recordings */
			if (propValue.value.boolVal == XTRUE)
			{
				ignoreJob = XTRUE;
				XDEBUG_ASSERT_ZERO("Filtering is not expected");
			}
		}

		/* continue to next job if current is not relevant */
		if (ignoreJob)
		{
			/* set flag to false*/
			ignoreJob	= XFALSE;
			stat		= OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &isDirty);
			XERR_OK_GO(stat);
			continue;
		}

		/* The POIs are collected from the parent for EIT info */
		stat = RCM_CONTEXT_SwitchToParent();
		XERR_OK_AB(stat);

		stat = JOBS_GetClonedJobParent(jobHandle, &parentHandle);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(parentHandle != XRCM_JOB_HANDLE_ILLEGAL);

		stat = JOBS_GetJobByHandle(parentHandle, &p_parent_job);
		XERR_OK_AB(stat);

		/* get all the POIs of the job and filter the required */
		stat = JOB_GetPOI(p_parent_job, poi_set_type, &poi_set);
		XERR_OK_AB(stat);

		stat = RCM_CONTEXT_SwitchToChild();
		XERR_OK_AB(stat);

		for (i = 0; i < poi_set.actual_pois_num; i++)
		{
			switch (poi_set.pois_list[i].type)
			{
			case E_POI_TYPE_START_BODY:

				/* get the recording duration */
				stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
				XERR_OK_AB(stat);
				duration = propValue.value.longVal / 1000;                      /*duration is in milli seconds*/

				/* check the POI is in the monitored time scope */
				if ((poi_set.pois_list[i].time <= (monitoredTime + monitoredPeriod))
#ifdef RCM_PATCHES
				    /* If considering EIT, end should not be considered */ && ((poi_set.pois_list[i].time + duration) > monitoredTime || consider_eit)
#endif
					)
				{
					/* Set start time to the lateset between current time
					   and the start time of the event. */
					startTime = ((monitoredTime > poi_set.pois_list[i].time) ? monitoredTime : poi_set.pois_list[i].time);
#ifndef NO_PTT_IN_FF
					/* create dummy PTT POI to make sure body segment starts with requirements */
					/* The ptt poi will always be the first poi.*/
					(*p_poi_list)[*p_list_len].type = E_POI_TYPE_PTT;
					(*p_poi_list)[*p_list_len].job	= jobHandle;
					/* PTT start one second before the start time */
					(*p_poi_list)[*p_list_len].time = startTime - 1;                             /* time is in seconds!*/
					(*p_list_len)++;
#endif

					/* add start body POI */
					(*p_poi_list)[*p_list_len].type = E_POI_TYPE_START_BODY;
					(*p_poi_list)[*p_list_len].job	= jobHandle;
					(*p_poi_list)[*p_list_len].time = startTime;
					(*p_list_len)++;
				}
				break;


			case E_POI_TYPE_END_BODY:

				if ((poi_set.pois_list[i].time > monitoredTime) && (poi_set.pois_list[i].time <= monitoredTime + monitoredPeriod))
				{
					(*p_poi_list)[*p_list_len].type = E_POI_TYPE_END_BODY;
					(*p_poi_list)[*p_list_len].job	= jobHandle;
					(*p_poi_list)[*p_list_len].time = poi_set.pois_list[i].time;
					(*p_list_len)++;
				}

				break;

			default:
				/* any other POI is ignored by the FF algorithm */
				break;
			}       /* switch */
		}           /* for */

		stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_GO(stat);
	}     /* while */

	XDEBUG_HIGH_REPORT_1(0u, "number of POIs in list %d", *p_list_len);
	/* Clean up */
	stat = OBC_View_ReleaseIterator(itr);

	XDEBUG_EXIT_POINT;

	EXIT_NON_ENTRANT;

	return stat;
}

/*---------------------------------------------------------------------------/
   \Description:
   \Parameters:
 \*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SortPOIs(_in_out_ POI          **p_poi_list,
						 _in_ int list_len)
{
	XSTATUS stat = X_OK;

	/* XDEBUG_DEFINE_FUNC(SortPOIs) */

	/* sort first by time than by POI type */
	qsort(*p_poi_list, list_len, sizeof(POI), ComparePOI);

	return stat;
}


/*---------------------------------------------------------------------------/
   \Description:
   \Parameters:
 \*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DoRelevantActionOfPOI(_in_ POI *p_poi)
{
	XSTATUS								stat = X_OK;
	RCM_JOB								*p_job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XDEBUG_DEFINE_FUNC(DoRelevantActionOfPOI)

	switch (p_poi->type)
	{
	case E_POI_TYPE_END_BODY:

		stat = JOBS_GetJobByHandle(p_poi->job, &p_job);
		XERR_OK_GO(stat);

		stat = JOB_GetCurrentAssignment(p_job, &assignment);
		XERR_OK_GO(stat);

        XDEBUG_HIGH_REPORT_1(0u, "Release Resources for POI job 0x%lx at END_BODY", p_poi->job);

		stat = RCM_BeginReleasing(p_poi->job, &assignment);
		XERR_OK_GO(stat);

		stat = RCM_ResourcesReleased(p_poi->job, &assignment);
		XERR_OK_GO(stat);
		break;

   #ifndef NO_PTT_IN_FF
	case E_POI_TYPE_PTT:
#endif
	case E_POI_TYPE_START_BODY:

        XDEBUG_HIGH_REPORT_2(0u, "AssignResources for POI job 0x%lx at poi_type %d",
                             p_poi->job, p_poi->type);

		stat = RCM_AssignJobResources(p_poi->job, &assignment, &result, XNULL);
		XERR_OK_GO(stat);
		break;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------/
   \Description:
   \Parameters:
 \*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UpdateJobByPOI(_in_ POI *p_poi)
{
	XSTATUS			stat = X_OK;
	JOB_UPDATE_INFO updateInfo;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	char			poi_string[15];
#endif

	XDEBUG_DEFINE_FUNC(UpdateJobByPOI)

	updateInfo.type										= E_JOB_UPDATE_TYPE_SET_PROPERTY;
	updateInfo.info.prop_info.prop_info.propType		= E_JOB_PROP_TYPE_INTERNAL;
	updateInfo.info.prop_info.prop_info.prop			= E_REC_PROP_RECORD_STATE;
	updateInfo.info.prop_info.prop_info.propItemHandle	= PROP_USE_ILLEGAL;
	updateInfo.info.prop_info.prop_value.dataType		= E_PROP_DATA_TYPE_UCHAR;

	switch (p_poi->type)
	{
#ifndef NO_PTT_IN_FF
	case E_POI_TYPE_PTT:
		updateInfo.info.prop_info.prop_value.value.ucharVal = E_RECORD_STATE_PRE_TUNE;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		strcpy(poi_string, "PTT");
#endif
		break;
#endif
	case E_POI_TYPE_START_BODY:
		updateInfo.info.prop_info.prop_value.value.ucharVal = E_RECORD_STATE_BODY;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		strcpy(poi_string, "BODY");
#endif
		break;

	case E_POI_TYPE_END_BODY:
		updateInfo.info.prop_info.prop_value.value.ucharVal = E_RECORD_STATE_EGT;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		strcpy(poi_string, "EGT");
#endif
		break;

	default:
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		strcpy(poi_string, "UNDEF");
#endif
		break;
	}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_2(0u, "Updating job 0x%x to %s", p_poi->job, poi_string);
#endif

	stat = JOBS_UpdateJob(p_poi->job, &updateInfo, XNULL);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC int ComparePOI(_in_ const void *element1,
					   _in_ const void *element2)
{
	XDEBUG_DEFINE_FUNC(ComparePOI)

	const POI * p_poi1 = (POI *) element1;
	const POI *p_poi2 = (POI *) element2;

	/* Variables for sorting by job priorities */
	XSTATUS					stat = X_OK;
	RCM_JOB_COMPARE_INFO	compare_info;
	int						compare_result;

	if (p_poi1->time != p_poi2->time)
	{
		return (int) (p_poi1->time - p_poi2->time);
	}

	/* if time is equal sort by POI type. Note the order of the enum that represents
	   the poi type is VERY IMPORTANT, we want the PTT poi to be sorted first then
	   End body and after that start body. See definition of POI_TYPE in rcm_proj_defs.h*/
	if (p_poi1->type != p_poi2->type)
	{
		return (int) (p_poi1->type - p_poi2->type);
	}

	if (p_poi1->type == E_POI_TYPE_START_BODY)
	{
		compare_info.type					= E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE;
		compare_info.specific_info.state	= E_RECORD_STATE_BODY;

		stat = RCM_PROJ_CompareJobs(E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE, p_poi1->job, &compare_info, p_poi2->job, &compare_info, &compare_result);
		XERR_OK_AB(stat);

		/* The sorting of POI is from least to most. Therefore the prioirty is inverted */
		return (-1) * compare_result;
	}

	XDEBUG_EXIT_POINT;

	/* Arbitraty order by job handle */
	return (int) (p_poi2->job - p_poi1->job);
}



/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC void FF_ClientRetry(_in_ XRCM_JOB_HANDLE job)
{
	XDEBUG_DEFINE_FUNC(FF_ClientRetry)

	ENTER_NON_ENTRANT;

	if (infoIndex + 1 == MAX_INFO_BUFFER_NUM)
	{
		XDEBUG_ASSERT_ZERO("info buffer overflow  \n");
		return;         /* for nondebug */
	}

	infoIndex++;
	informationBuffer[infoIndex].type					= E_FF_INFORMATION_TYPE_RETRY;
	informationBuffer[infoIndex].specific.job_handle	= job;

	EXIT_NON_ENTRANT;
}


/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC void FF_ClientPerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator)
{
	XDEBUG_DEFINE_FUNC(FF_ClientPerformInstruction)

	ENTER_NON_ENTRANT;

	if (infoIndex + 1 == MAX_INFO_BUFFER_NUM)
	{
		XDEBUG_ASSERT_ZERO("info buffer overflow  \n");
		EXIT_NON_ENTRANT;
		return;         /* for nondebug */
	}

	infoIndex++;
	informationBuffer[infoIndex].type					= E_FF_INFORMATION_TYPE_ITERATOR;
	informationBuffer[infoIndex].specific.instruction	= instruction_iterator;
	XDEBUG_HIGH_REPORT_1(0u, "infoIndex %d is an iterator in FF", infoIndex);

	EXIT_NON_ENTRANT;
}


/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ProcessInformationBuffer(_in_ MONITORED_JOB_SET*    monitored_clone_set,
										 _out_ XBOOL*               p_isConflictExist,
										 MONITORED_JOB_SET*         monitored_lost_set)
{
	XSTATUS								stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO			info;
	RCM_CLIENT_INSTRUCTION				clientInstruct;
	XBOOL								isValid;
	int									i;
	XBOOL								has_tuner	= XFALSE;
	XUSHORT								loop		= 0;
	RCM_JOB								* p_monitoredJob;

	XDEBUG_DEFINE_FUNC(ProcessInformationBuffer)

	ENTER_NON_ENTRANT;

	monitored_lost_set->num_jobs = 0;

	*p_isConflictExist = XFALSE;

	XDEBUG_HIGH_REPORT_1(0u, "Before loop infoIndex = %d", infoIndex);
	/* Note: infoIndex might be increased during the for-loop. this is O.K. and the
	   for-loop will make more iterations. */
	for (i = 0; i <= infoIndex; ++i)
	{
		switch (informationBuffer[i].type)
		{
		case E_FF_INFORMATION_TYPE_RETRY:

			stat = RCM_AssignJobResources(informationBuffer[i].specific.job_handle, &assignment, &result, &info);
			XERR_OK_GO(stat);
			break;


		case E_FF_INFORMATION_TYPE_ITERATOR:

			for (loop = 0; loop < monitored_clone_set->num_jobs; loop++)
			{
				XDEBUG_LOW_REPORT_1(0u, "Starting instructions iterator. Monitored handle 0x%x", monitored_clone_set->jobs[loop]);
			}

			do
			{
				stat = RCM_GetNextInstruction(informationBuffer[i].specific.instruction, &clientInstruct, &isValid);
				XERR_OK_AB(stat);
				if (isValid)
				{
					XDEBUG_LOW_REPORT_1(0u, "Instructions for 0x%x", clientInstruct.job);

					stat = RCM_ResourcesReleased(clientInstruct.job, &clientInstruct.resources_to_release);
					XERR_OK_AB(stat);
				}
			} while (isValid);

			XDEBUG_LOW_REPORT_0(0u, "End of instructions iterator.");

			/* Release the instruction iterator. */
			stat = RCM_ReleaseInstructionIterator(informationBuffer[i].specific.instruction);
			XERR_OK_AB(stat);

		default:
			break;
		}
	}     /* for */

	loop = 0;

	for (; loop < monitored_clone_set->num_jobs; loop++)
	{
		stat = JOBS_GetJobByHandle(monitored_clone_set->jobs[loop], &p_monitoredJob);
		XERR_OK_GO(stat);

		/* If monitord hs no tuner after process the buffer than there is a confclit*/
		stat = HasTuner(p_monitoredJob, &has_tuner);
		XERR_OK_AB(stat);

		if (XFALSE == has_tuner)
		{
			XDEBUG_LOW_REPORT_1(0u, "monitored job 0x%x has no tuner after processing info buffer", monitored_clone_set->jobs[loop]);
			monitored_lost_set->jobs[monitored_lost_set->num_jobs++]	= monitored_clone_set->jobs[loop];
			*p_isConflictExist											= XTRUE;
		}
	}

	XDEBUG_HIGH_REPORT_1(0u, "After loop infoIndex = %d", infoIndex);
	/* Clean up*/
	XDEBUG_EXIT_POINT;
	/* Reset the index of the information buffer.*/
	infoIndex = ILLEGAL_INFO_INDEX;

	EXIT_NON_ENTRANT;

	return stat;
}


/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetDependantJobs(_in_ XRCM_JOB_HANDLE monitoredHandle,
								 _in_ POI                                **p_poi_list,
								 _in_ int end_pos,
								 _in_ PROP_USE_HANDLE dataHandle)
{
	XSTATUS					stat = X_OK;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XBOOL					canShare;
	int						i;

	XDEBUG_DEFINE_FUNC(SetDependantJobs)

	for (i = 0; i <= end_pos; i++)
	{
		stat = JOBS_GetJobByHandle((*p_poi_list)[i].job, &p_job);
		XERR_OK_GO(stat);

		stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &propValue);
		XERR_OK_AB(stat);

		if ((int) (propValue.value.ucharVal) == E_RECORD_STATE_BODY)
		{
			stat = TUNER_INSTANCE_CanShareInstance((*p_poi_list)[i].job, monitoredHandle, &canShare);
			XERR_OK_AB(stat);

			if (canShare)
			{
				/* mark the job as dependent */
				stat = SetFlag(p_job, dataHandle, F_REC_TUNER_IMM_CONF_DEPENDENT);
				XERR_OK_GO(stat);
				XDEBUG_LOW_REPORT_1(0u, "Dependent job 0x%x ", (*p_poi_list)[i].job);
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XBOOL FAST_FORWARD_INTL_DepenedantJobFilter(_in_ OBC_OBJECT obj,
													_in_ void*        p_view_data,
													_in_ void*        p_specific_data)
{
	XDEBUG_DEFINE_FUNC(FAST_FORWARD_INTL_DepenedantJobFilter)

	MONITORED_JOB_SET * other_monitored_job_set = (MONITORED_JOB_SET *) p_specific_data;
	XUSHORT loop	= 0;
	XSTATUS stat	= X_OK;
	XBOOL	canShare;
	RCM_JOB * p_job		= (RCM_JOB *) obj;
	XBOOL	returnValue = XTRUE;

	if (other_monitored_job_set->num_jobs > 0)
	{
		for (loop = 0; loop < other_monitored_job_set->num_jobs; loop++)
		{
			XRCM_JOB_HANDLE recording_job_handle;

			stat = JOB_GetHandle(p_job, &recording_job_handle);
			XERR_OK_AB(stat);

			stat = TUNER_INSTANCE_CanShareInstance(recording_job_handle, other_monitored_job_set->jobs[loop], &canShare);
			XERR_OK_AB(stat);

			if (canShare == XTRUE)
			{
				returnValue = XFALSE;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	return returnValue;
}



PRVFUNC XSTATUS FF_MarkAffectingJob(_in_ OBC_READ_ITERATOR itr,
									_in_ XBOOL protected_job_exists,
									_in_ PROP_USE_HANDLE dataHandle,
									XRCM_JOB_HANDLE current_job_handle,
									_in_ MONITORED_JOB_SET*    monitored_lost_set)
{
	XDEBUG_DEFINE_FUNC(FF_MarkAffectingJob)

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE jobHandle;
	int				numReturned;
	XBOOL			is_dirty;
	RCM_JOB			* p_dependantJob;
	RCM_JOB			* p_job;
	int				result;
	XBOOL			higher_priority_than_dependent_jobs = XFALSE;
    
    XBOOL           real_dependent_job_exists = XFALSE;


	/* get iterator over dependant jobs */

	stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
	XERR_OK_GO(stat);

	/* If there is no protected job then all recordings in body are considered
	   affecting jobs */
	if (numReturned == 0)
	{
		protected_job_exists = XFALSE;
	}
	stat = JOBS_GetJobByHandle(current_job_handle, &p_job);
	XERR_OK_GO(stat);

	while (numReturned > 0)
	{
		stat = JOBS_GetJobByHandle(jobHandle, &p_dependantJob);
		XERR_OK_GO(stat);

        /*in case of PIP the dependent job will be the job which can share the tuner with the monitor lost
        live job, so need to check if that exists to mark the jobs as affecting*/
        stat = FF_IsRealDependentJobExists(monitored_lost_set,jobHandle,&real_dependent_job_exists);
        XERR_OK_GO(stat);

		/* job is considered as affecting only if its priority is higher than the
		   dependent job(s), otherwise it cannot be part of the conflict resolution */
		stat = CP_CompareJobs(p_dependantJob, p_job, E_CP_COMPARISON_TYPE_TUNER_IMM, &result);
		XERR_OK_GO(stat);

		/* if the recording job p_job has higher or equal priority to the dependent job,
		   (and this is not the dependent job itself. */
		if ((result <= 0) && (jobHandle != current_job_handle))
		{
			higher_priority_than_dependent_jobs = XTRUE;
		}

		stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
		XERR_OK_GO(stat);
	}

	stat = OBC_View_ReleaseIterator(itr);
	XERR_OK_GO(stat);

	/* Affecting job is a recording job in body segment. If there is a monitored job
	   the affecting job should have higher priority.*/
	   /*also of there is no dependent job exists then affecting job should be set for PIP RTC case*/
	if (higher_priority_than_dependent_jobs || !protected_job_exists || !real_dependent_job_exists)
	{
		/* mark the job as affecting */
		stat = SetFlag(p_job, dataHandle, F_REC_TUNER_IMM_CONF_AFFECTING);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "Affecting job 0x%x ", current_job_handle);
		higher_priority_than_dependent_jobs = XFALSE;
	}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	else
	{
		XDEBUG_LOW_REPORT_3(0u, "job 0x%x not affecting, HigherPriority: %d ProtectedExists %d", current_job_handle, higher_priority_than_dependent_jobs, protected_job_exists);
	}
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS FF_IsRealDependentJobExists(_in_ MONITORED_JOB_SET*    monitored_lost_set,
										 _in_ XRCM_JOB_HANDLE dependent_job_handle,
										  _out_ XBOOL*               p_isDependentJobExists)
{
    XDEBUG_DEFINE_FUNC(FF_IsRealDependentJobExists)
    
    XSTATUS stat = X_OK;
    
	XUSHORT loop = 0;
    
    XBOOL can_share = XFALSE;

    /*loops throuhg the monitored lost set and check if it can share tuner with the
    dependant job*/
    for (loop = 0; loop < monitored_lost_set->num_jobs; loop++)
    {
        stat = TUNER_INSTANCE_CanShareInstance(dependent_job_handle, monitored_lost_set->jobs[loop], &can_share);
		XERR_OK_GO(stat);

        if (can_share == XTRUE)
        {
            *p_isDependentJobExists = XTRUE;
            break;
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;

}



/*---------------------------------------------------------------------------*\
   \Description:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetAffectingJobs(_in_ POI **           p_poi_list,
								 _in_ int end_pos,
								 _in_ PROP_USE_HANDLE dataHandle,
								 _in_ MONITORED_JOB_SET*    other_monitored_job_set,
								 _in_ MONITORED_JOB_SET*    monitored_lost_set)
{
	XSTATUS						stat = X_OK;
	RCM_JOB						* p_job;
	OBC							obc;
	OBC_READ_ITERATOR			itr;
	VIEW_REFERENCE				* p_view_ref = XNULL;
	int							i;
	RCM_JOB_PROPERTY_VALUE		propValue;
	TUNER_IMM_CONF_VIEW_DATA	data;
	void						* p_data;
	XBOOL						protected_job_exists				= XTRUE;
	XFRONTEND_TYPE				front_end_type;

	XDEBUG_DEFINE_FUNC(SetAffectingJobs)

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_GO(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_GO(stat);

	data.prop_handle	= dataHandle;
	data.info_flag		= F_REC_TUNER_IMM_CONF_DEPENDENT;

	p_data	= &data;
	stat	= OBC_View_Enable(p_view_ref->view, obc, XNULL, p_data);
	XERR_OK_AB(stat);


	/* go over all relevant jobs (all are in the same time) */
	for (i = 0; i <= end_pos; i++)
	{
		stat = JOBS_GetJobByHandle((*p_poi_list)[i].job, &p_job);
		XERR_OK_GO(stat);
		stat = JOB_GetFrontEndType(p_job, &front_end_type);
		XERR_OK_AB(stat);
		stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propValue);
		XERR_OK_GO(stat);

		if (propValue.value.ucharVal & F_REC_TUNER_IMM_CONF_DEPENDENT)
		{
			continue;
		}

		/* get job record state */
		stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &propValue);

		if ((int) (propValue.value.ucharVal) == E_RECORD_STATE_BODY)
		{
			/* get iterator over dependant jobs */
			stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, (void *) other_monitored_job_set, FAST_FORWARD_INTL_DepenedantJobFilter, &itr);
			XERR_OK_GO(stat);

			stat = FF_MarkAffectingJob(itr, protected_job_exists, dataHandle, (*p_poi_list)[i].job,monitored_lost_set);
			XERR_OK_GO(stat);
		}   /* if in body */
	}       /* for */


	XDEBUG_EXIT_POINT;

	if (p_view_ref != XNULL)
	{
		stat = OBC_View_Disable(p_view_ref->view);
		XDEBUG_ASSERT(stat == X_OK);

		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: Copy dependant and affecting marks from simulation context
                                to real context.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CopyConflictData(_in_ PROP_USE_HANDLE dataHandle)
{
	XSTATUS						stat = X_OK;
	XRCM_JOB_HANDLE				jobHandle;
	XRCM_JOB_HANDLE				parent;
	RCM_JOB						*p_parentJob;
	OBC							obc;
	OBC_READ_ITERATOR			itr;
	VIEW_REFERENCE				*p_view_ref = XNULL;
	int							numReturned;
	XBOOL						is_dirty;
	TUNER_IMM_CONF_VIEW_DATA	data;
	void						*p_view_data;

	XDEBUG_DEFINE_FUNC(CopyConflictData)

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_GO(stat);

	/* get iterator over the dependant jobs */

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_GO(stat);

	/* Set data for view */
	data.info_flag		= F_REC_TUNER_IMM_CONF_DEPENDENT;
	data.prop_handle	= dataHandle;
	p_view_data			= &data;

	stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, p_view_data);
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
	XERR_OK_GO(stat);

	/* for each job find its parent job in the original context
	   and set it as dependant */
	while (numReturned > 0)
	{
		stat = JOBS_GetClonedJobParent(jobHandle, &parent);

        XDEBUG_HIGH_REPORT_2(0u, "Setting DEPENDENT flag for parent job 0x%lx of job 0x%lx",
                             parent, jobHandle);

		stat = JOBS_GetJobByHandle(parent, &p_parentJob);
		XERR_OK_GO(stat);

		stat = SetFlag(p_parentJob, dataHandle, F_REC_TUNER_IMM_CONF_DEPENDENT);
		XERR_OK_GO(stat);

		stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
		XERR_OK_GO(stat);
	}

	stat = OBC_View_ReleaseIterator(itr);
	XERR_OK_GO(stat);

	stat = OBC_View_Disable(p_view_ref->view);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	XERR_OK_GO(stat);

	/* get iterator over the affecting jobs */

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_TIC_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_GO(stat);

	/* Set data for view */
	data.info_flag		= F_REC_TUNER_IMM_CONF_AFFECTING;
	data.prop_handle	= dataHandle;
	p_view_data			= &data;

	stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, p_view_data);
	XERR_OK_AB(stat);
	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
	XERR_OK_GO(stat);

	/* for each job find its parent job in the original context
	   and set it as affecting */
	while (numReturned > 0)
	{
		stat = JOBS_GetClonedJobParent(jobHandle, &parent);

        XDEBUG_HIGH_REPORT_2(0u, "Setting AFFECTING flag for parent job 0x%lx of job 0x%lx",
                             parent, jobHandle);

		stat = JOBS_GetJobByHandle(parent, &p_parentJob);
		XERR_OK_GO(stat);

		stat = SetFlag(p_parentJob, dataHandle, F_REC_TUNER_IMM_CONF_AFFECTING);
		XERR_OK_GO(stat);

		stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &is_dirty);
		XERR_OK_GO(stat);
	}

	stat = OBC_View_ReleaseIterator(itr);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (p_view_ref != XNULL)
	{
		stat = OBC_View_Disable(p_view_ref->view);
		XDEBUG_ASSERT(stat == X_OK);

		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}



/*---------------------------------------------------------------------------*\
   \Description: Receives flag position and sets it TRUE
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetFlag(_in_ RCM_JOB                   *p_job,
						_in_ PROP_USE_HANDLE dataHandle,
						_in_ int flag)
{
	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XDATA					propData;

	XDEBUG_DEFINE_FUNC(SetFlag)

	stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);

	/* set flag value to false */
	propValue.value.ucharVal |= flag;

	propData.data = &propValue.value.ucharVal;
	propData.length = 1;
	stat = JOB_SetPropData(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propData);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	propValue.value.ucharVal	= 0;
	stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(propValue.value.ucharVal & flag);
#endif

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*\
   \Description: Receives flag position and sets it FALSE
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResetFlag(_in_ RCM_JOB                 *p_job,
						  _in_ PROP_USE_HANDLE dataHandle,
						  _in_ int flag)
{
	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XDATA					propData;

	XDEBUG_DEFINE_FUNC(ResetFlag)

	stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);

	/* Reset the flag bit which was set already */
	propValue.value.ucharVal &= ~(flag);

	propData.data	= &propValue.value.ucharVal;
	propData.length = 1;
	stat = JOB_SetPropData(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propData);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	propValue.value.ucharVal	= 0;
	stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA, dataHandle, &propValue);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(!(propValue.value.ucharVal & flag));
#endif

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS HandleLiveInStart(_in_ MONITORED_JOB_SET*    monitored_clone_set)
{
	XDEBUG_DEFINE_FUNC(HandleLiveInStart)

	XSTATUS stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		request_stat;
	RCM_JOB								*p_job	= XNULL;
	XUSHORT								loop	= 0;
	XBOOL								boosted = XTRUE;

	for (; loop < monitored_clone_set->num_jobs; loop++)
	{
		boosted = XFALSE;

        XDEBUG_HIGH_REPORT_1(0u, "AssignResources for monitored clone job 0x%lx",
                             monitored_clone_set->jobs[loop]);

		stat = JOBS_GetJobByHandle(monitored_clone_set->jobs[loop], &p_job);
		XERR_OK_AB(stat);

		/* Unboost the monitored job in the new context. */
		stat = JOB_SetPropBool(p_job, E_LIVE_PROP_IS_BOOSTED, PROP_USE_ILLEGAL, boosted);
		XERR_OK_AB(stat);

		/* enter cloned monitored job to deferred status */
		stat = SetDeferredMonitoredJob(monitored_clone_set->jobs[loop], XTRUE);
		XERR_OK_AB(stat);

		/* set moniotored job as NOT dummy. */
		stat = JOB_SetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, XFALSE);
		XERR_OK_AB(stat);

		stat = RCM_AssignJobResources(monitored_clone_set->jobs[loop], &assignment, &request_stat, XNULL);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(request_stat == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HasTuner(_in_ RCM_JOB*  p_job,
						 _out_ XBOOL                           *p_has_tuner)
/*!<
   \Description: Checks if the job has tuner in ASSIGNED or PENDING STATE
   \Parameters:
   \- p_job : The given job.
   \- p_has_tuner : True if the job logically holds tuner.
   \Returns: X_OK when no problem occurs, otherwise X_ERROR;
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HasTuner)

	XSTATUS stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_USE_ASSIGNMENT					*p_use;

	/* Safe init */
	*p_has_tuner = XFALSE;

	stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
	XERR_OK_AB(stat);

	resource_id.host_id			= RCM_SINGLE_HOST;
	resource_id.instance_id		= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type	= F_RCM_RESOURCE_TYPE_TUNER;

	stat = RESOURCES_SET_FindResource(&assignment_set, &resource_id, &p_resource);
	XERR_OK_AB(stat);

	if (p_resource)
	{
		stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_TUNER_TRIVIAL, &p_use);
		XERR_OK_AB(stat);

		if (p_use)
		{
			if ((p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) || (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING))
			{
				*p_has_tuner = XTRUE;
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}
