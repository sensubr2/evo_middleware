/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of project specific comparators and
						   job filters.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "job.h"
#include "recording_job.h"
#include "rb_job.h"
#include "live_job.h"
#include "da_job.h"
#include "conflict_policy.h"
#include "rcm_proj_defs.h"
#include "rcm.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "live_job.h"
/*for IsMonitoredJobBoosted function */
#include "obc_views.h"
#include "contexts_manager.h"
#include "views_manager.h"

/* for prop values comparator */
#include "job_private.h"
/* for query types */
#include "xtv1_037.h"
/* for reminder status */
#include "xinfo.h"
#include "ctlg.h"

#ifdef RCM_TESTING
	extern int testing_counter;
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("conflict_policy.c", RCM)

#define BIGGER_WINS		(1)
#define SMALLER_WINS	(-1)

#define CHECK_RES(res, msg, direction) \
		if (res != 0) \
		{ \
			return (res * direction); \
		}
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC int DiskImmCompareRecordingJobs(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job);
PRVFUNC int CompareRbJobs(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job);
PRVFUNC int CompareLiveJobs(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job);
PRVFUNC int CompareBoolValues (
			_in_		XBOOL		lhs_bool_val,
			_in_		XBOOL		rhs_bool_val);
PRVFUNC int CompareNumberValues (
			_in_		XULONG		lhs_ulong_val,
			_in_		XULONG		rhs_ulong_val);
PRVFUNC XSTATUS DiskImmCompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		E_CP_COMPARISON_TYPE	comparison_type,
			_out_		int						*p_comparison_result);
PRVFUNC XSTATUS TunerImmCompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_out_		int						*p_comparison_result);
PRVFUNC int TunerImmCompareRecJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RECORD_STATE			lhs_record_state,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		RECORD_STATE			rhs_record_state);
PRVFUNC XSTATUS TunerBookCompare(
			_in_		RCM_JOB				*p_lhs_job,
            _in_        RCM_JOB             *p_rhs_job,
            _in_        E_CP_COMPARISON_TYPE    comparison_type,
            _out_       int                     *p_comparison_result);
PRVFUNC int SecondaryPriorityComparison(
                                    _in_  RCM_JOB   *p_lhs_job,
                                    _in_  RCM_JOB   *p_rhs_job);
PRVFUNC int TunerBookCompareByTime(
                                    _in_  RCM_JOB   *p_lhs_job,
                                    _in_  RCM_JOB   *p_rhs_job);
PRVFUNC XBOOL TunerBookFilter(
                              _in_        RCM_JOB     *p_job,
                              _in_        void        *p_data);
PRVFUNC XBOOL ReminderBookFilter(
                              _in_        RCM_JOB     *p_job,
                              _in_        void        *p_data);
PRVFUNC XBOOL BookResolveSuggestionFilter(
			_in_        RCM_JOB     *p_job,
			_in_        void        *p_data);
PRVFUNC XSTATUS CompareJobsByProp(
			_in_		RCM_JOB		*p_lhs_job,
			_in_		RCM_JOB		*p_rhs_job,
			_in_		int			job_prop,
			_out_		int			*p_comparison_result);

PRVFUNC XSTATUS TieBreaker(
			_in_		RCM_JOB		*p_lhs_job,
		    _in_		RCM_JOB		*p_rhs_job,
		    _out_		int			*p_res);

PRVFUNC XSTATUS IsScehduleInfoAvailable(
								_in_	RCM_JOB			*p_rec_job,
								_out_	XBOOL			*p_is_sched_info_available);

PRVFUNC	int	CompareLiveAndRecordingJobs(
								_in_	RCM_JOB			*p_live_job,
                                _in_    RCM_JOB         *p_rec_job);

PRVFUNC int CompareRBAndRecordingJobs(
                                _in_    RCM_JOB         *p_rb_job,
                                _in_    RCM_JOB         *p_rec_job);


PRVFUNC int CompareRBAndLiveJobs(
                                _in_    RCM_JOB         *p_rb_job,
                                _in_    RCM_JOB         *p_live_job);

PRVFUNC int CompareDAAndRecordingJobs(
                                _in_    RCM_JOB         *p_da_job,
                                _in_    RCM_JOB         *p_rec_job);

PRVFUNC int CompareDAAndLiveJobs(
                                _in_    RCM_JOB         *p_da_job,
                                _in_    RCM_JOB         *p_live_job);

PRVFUNC	XSTATUS	IsMonitoredJobBoosted(_out_		XBOOL		*p_is_boosted);

PRVFUNC	XSTATUS	HasAssignedTuner(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_tuner);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC XSTATUS CP_CompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
		_in_		E_CP_COMPARISON_TYPE	comparison_type,
			_out_		int						*p_comparison_result)
{
	XDEBUG_DEFINE_FUNC(CP_CompareJobs);
	XSTATUS stat = X_OK;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE	l_handle;
	XRCM_JOB_HANDLE	r_handle;
	RCM_JOB_TYPE    l_type;
    RCM_JOB_TYPE    r_type;
	
	stat = JOB_GetHandle(p_lhs_job, &l_handle);
    stat = JOB_GetHandle(p_rhs_job, &r_handle);

	stat = JOB_GetType(p_lhs_job, &l_type);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_rhs_job, &r_type);
	XERR_OK_AB(stat);
#endif

	XDEBUG_ASSERT(p_lhs_job != XNULL);
	XDEBUG_ASSERT(p_rhs_job != XNULL);
	XDEBUG_ASSERT( (E_CP_COMPARISON_TYPE_UNDEF < comparison_type) &&
				   (comparison_type < E_CP_COMPARISON_TYPE_LAST) );
	XDEBUG_ASSERT(p_comparison_result != XNULL);

	/* Safe init */
	*p_comparison_result = 0;

	/* Continue with comparison only if different jobs */
	if (p_lhs_job != p_rhs_job)
	{

	switch(comparison_type)
	{
		case E_CP_COMPARISON_TYPE_DISK_IMM_ACTIVE:
		case E_CP_COMPARISON_TYPE_DISK_IMM_STORED:
				stat = DiskImmCompareJobs(p_lhs_job, p_rhs_job,
					comparison_type, p_comparison_result);
				XERR_OK_AB(stat);
			break;
		case E_CP_COMPARISON_TYPE_TUNER_IMM:
				stat = TunerImmCompareJobs(p_lhs_job, p_rhs_job,
					p_comparison_result);
				XERR_OK_AB(stat);
			break;
        case E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_PRIORITY:
        case E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_TIME:
				stat = TunerBookCompare(p_lhs_job, p_rhs_job,
					comparison_type, p_comparison_result);
				XERR_OK_AB(stat);
			break;
		case E_CP_COMPARISON_TYPE_FG_RECORDINGS:
			XDEBUG_ASSERT_ZERO("Comparison type not supported yet");
			break;
		default:
			XDEBUG_ASSERT_ZERO("Unknown comparison type");
				XERR_RAISE(stat, X_ERROR); /* for non-debug versions */
				break;
		} /* switch */
	} /* if pointers are different */

	XDEBUG_EXIT_POINT;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_5(0u, "left job 0x%lx	type = %s right job 0x%lx type = %s compare result = %d", l_handle, type2str(l_type), r_handle, type2str(r_type), *p_comparison_result);
#endif

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS CP_FilterJob(
            _in_        RCM_JOB                 *p_job,
            _in_        void                    *p_data,
        _in_        E_CP_FILTERING_TYPE     filtering_type,
            _out_       XBOOL                   *p_filter_result)
{
    XDEBUG_DEFINE_FUNC(CP_FilterJob);

    XSTATUS stat = X_OK;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE	job_handle;

    stat = JOB_GetHandle(p_job, &job_handle);

#endif

	XDEBUG_ASSERT(p_job != XNULL);
	XDEBUG_ASSERT( (E_CP_FILTERING_TYPE_UNDEF < filtering_type) &&
				   (filtering_type < E_CP_FILTERING_TYPE_LAST) );
	XDEBUG_ASSERT(p_filter_result != XNULL);

	/* Safe init */
	*p_filter_result = XFALSE;

    switch(filtering_type)
	{
        case E_CP_FILTERING_TYPE_TUNER_BOOK:
            *p_filter_result = TunerBookFilter(p_job, p_data);
			break;
        case E_CP_FILTERING_TYPE_TUNER_BOOK_RESOLVE_SUGGEST :
            *p_filter_result = BookResolveSuggestionFilter(p_job, p_data);
            break;
        case E_CP_FILTERING_TYPE_REMINDER_BOOK:
            *p_filter_result = ReminderBookFilter(p_job, p_data);
			break;
		default:
            XDEBUG_ASSERT_ZERO("Unknown filtering type");
			XERR_RAISE(stat, X_ERROR); /* for non-debug versions */
	}

    XDEBUG_EXIT_POINT;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	if ( *p_filter_result == XTRUE)
	{
		XDEBUG_LOW_REPORT_1(0u, "job 0x%lx is filtered in", job_handle);
	}
#endif

	return stat;

}


/*===========================================================================*/
PUBFUNC XSTATUS	CP_CompareJobsWithInfo(
					_in_	RCM_JOB_COMPARE_TYPE	compare_type,
					_in_	XRCM_JOB_HANDLE			lhs_job,
					_in_	RCM_JOB_COMPARE_INFO	*p_lhs_info,
					_in_	XRCM_JOB_HANDLE			rhs_job,
					_in_	RCM_JOB_COMPARE_INFO	*p_rhs_info,
                    _out_   int                     *p_result)
{
	XDEBUG_DEFINE_FUNC(CP_CompareJobsWithInfo);

	XSTATUS stat = X_OK;

	RCM_JOB *p_lhs_job = XNULL;
	RCM_JOB *p_rhs_job = XNULL;

	*p_result = 0;

	stat = JOBS_GetJobByHandle (lhs_job, &p_lhs_job);
	XERR_OK_GO(stat);
	stat = JOBS_GetJobByHandle (rhs_job, &p_rhs_job);
	XERR_OK_GO(stat);

	switch(compare_type)
	{
	case E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE:

		if ( (lhs_job != rhs_job) ||
			 (p_lhs_info->specific_info.state != p_rhs_info->specific_info.state))
		{
			/* Continue with comparison only if not same handle AND record state */
			*p_result = TunerImmCompareRecJobs (
				p_lhs_job,
			p_lhs_info->specific_info.state,
			p_rhs_job,
			p_rhs_info->specific_info.state);
		XERR_OK_GO(stat);
		}
		break;

	default:
		XDEBUG_ASSERT_ZERO("Unknown comparison type");
		XERR_RAISE(stat, X_ERROR);
		
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}


/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DiskImmCompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		E_CP_COMPARISON_TYPE comparison_type,
			_out_		int						*p_comparison_result)
/*!<
  \Description: Compare between two jobs according to Disk Immediate
  Conflict scheme. Assumes job pointers are different.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
      \- p_comparison_result : Result of comparison. See CP_CompareJobs.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (DiskImmCompareJobs);
	XSTATUS				stat = X_OK;

	RCM_JOB_TYPE		lhs_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_TYPE		rhs_type = E_RCM_JOB_TYPE_UNDEF;

	/* Result when comparing active recordings of different job types */
	int					comparing_active_result = 0;

	XDEBUG_ASSERT(p_lhs_job != XNULL);
	XDEBUG_ASSERT(p_rhs_job != XNULL);
	XDEBUG_ASSERT( (E_CP_COMPARISON_TYPE_UNDEF < comparison_type) &&
				   (comparison_type < E_CP_COMPARISON_TYPE_LAST) );
	XDEBUG_ASSERT(p_comparison_result != XNULL);

	XDEBUG_ASSERT(p_lhs_job != p_rhs_job);

	/* Safe init */
	*p_comparison_result = 0;

	/* Get jobs types */
	stat = JOB_GetType(p_lhs_job, &lhs_type);
	XERR_OK_AB(stat);
	stat = JOB_GetType(p_rhs_job, &rhs_type);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT((lhs_type == E_RCM_JOB_TYPE_RECORDING ||
		lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) &&
		(rhs_type == E_RCM_JOB_TYPE_RECORDING ||
		rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER));

	if (lhs_type == rhs_type)
	{
		switch (lhs_type)
		{
			case E_RCM_JOB_TYPE_RECORDING:
				*p_comparison_result = DiskImmCompareRecordingJobs(p_lhs_job, p_rhs_job);
				break;
			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
				*p_comparison_result = CompareRbJobs(p_lhs_job, p_rhs_job);
				break;
			default:
				/* Unknown job type */
                                XDEBUG_ERROR_1(0u, "job type %d is illegal in disk immediate conflict",lhs_type);
				XDEBUG_ASSERT_ZERO("Illegal job type");
				XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
				
		} /* switch */
	} /* if */
	else
	{
		/* Comparing jobs of different types. Only thing interesting here
		is if one is RB and the second is a recording, then RB has lower
		priority than any recording */
		if (lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER &&
			rhs_type == E_RCM_JOB_TYPE_RECORDING)
		{
			comparing_active_result = -1;
		}
		else
		{
			XDEBUG_ASSERT ( (lhs_type == E_RCM_JOB_TYPE_RECORDING) &&
							(rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) );
			comparing_active_result = 1;
		}

		switch (comparison_type)
		{
		case E_CP_COMPARISON_TYPE_DISK_IMM_ACTIVE:
			/* Active RB recordings have lower priority than FG/BG recordings */
			*p_comparison_result = comparing_active_result;
			break;
		case E_CP_COMPARISON_TYPE_DISK_IMM_STORED:
			/* Comparison result is negated - stored RB files should
			be processed last because they have higher priority */
			*p_comparison_result = -1 * comparing_active_result;
			break;
		default:
			XDEBUG_ASSERT_ZERO("Illegal comparison type");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
			
		} /* switch */
	} /* else */

	XDEBUG_EXIT_POINT;
	return stat;
}


/*****************************************************************************/
/* Private functions implementation */

/*---------------------------------------------------------------------------*/
PRVFUNC int DiskImmCompareRecordingJobs(
			_in_		RCM_JOB		*p_lhs_job,
			_in_		RCM_JOB		*p_rhs_job)
/*!<
  \Description: Compare between two recording jobs.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
  \Returns: See CP_CompareJobs regarding return value
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (DiskImmCompareRecordingJobs);

	XSTATUS stat;

	int res; /* Comparison result */

	XBOOL lhs_ppv = XFALSE;
	XBOOL rhs_ppv = XFALSE;

	XBOOL lhs_ippv = XFALSE;
	XBOOL rhs_ippv = XFALSE;
	XBOOL lhs_oppv = XFALSE;
	XBOOL rhs_oppv = XFALSE;

	XBOOL lhs_viewed = XFALSE;
	XBOOL rhs_viewed = XFALSE;
	XBOOL lhs_ca_viewed = XFALSE;
	XBOOL rhs_ca_viewed = XFALSE;

	/* Denote whether jobs are viewed
	(combination of xxx_viewed and xxx_ca_viewed) */
	XBOOL lhs_is_viewed = XFALSE;
	XBOOL rhs_is_viewed = XFALSE;

    /* PRIMARY PRIORITIES */
    /* PRIMARY PRIORITY 1 */
    /* Events being played */
	stat = CompareJobsByProp(
		p_lhs_job, p_rhs_job, E_REC_PROP_IS_PLAYING, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_PLAYING, BIGGER_WINS)


    /* PRIMARY PRIORITY 2 */
    /* Review Buffer file */
	/* CQ97124 - (From Dan Toubiana) Recording jobs that maintain the RB 
	property are always part of a RB file. */
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_IS_RB, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_RB, BIGGER_WINS)

    /* PRIMARY PRIORITY 3 */
    /* Events set to "Keep" */
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_IS_KEEP, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_KEEP, BIGGER_WINS)


    /* PRIMARY PRIORITY 4a */
	/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
    /* OPPV events */
    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &lhs_oppv);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &rhs_oppv);
	XERR_OK_AB(stat);

    /* PRIMARY PRIORITY 4b */
    /* Viewed PPV events */
    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &lhs_ippv);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &rhs_ippv);
	XERR_OK_AB(stat);

	lhs_ppv = CAST2BOOL(lhs_oppv || lhs_ippv);
	rhs_ppv = CAST2BOOL(rhs_oppv || rhs_ippv);

    /* From PSC: SKY specified that VIEWED is either CA_VIEWED or VIEWED from live */
    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_VIEWED, PROP_USE_ILLEGAL, &lhs_viewed);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_VIEWED, PROP_USE_ILLEGAL, &rhs_viewed);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_CA_VIEWED, PROP_USE_ILLEGAL, &lhs_ca_viewed);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_CA_VIEWED, PROP_USE_ILLEGAL, &rhs_ca_viewed);
	XERR_OK_AB(stat);

	lhs_is_viewed =  CAST2BOOL(lhs_viewed == XTRUE || lhs_ca_viewed == XTRUE);
	rhs_is_viewed =  CAST2BOOL(rhs_viewed == XTRUE || rhs_ca_viewed == XTRUE);

	if (  (lhs_ppv == XTRUE && lhs_is_viewed == XTRUE) &&
		  (!(rhs_ppv == XTRUE && rhs_is_viewed == XTRUE))  )
	{
		XDEBUG_HIGH_REPORT_0(0u, "lhs is viewed ppv and rhs is not");
		return 1;
	}
	if (  (rhs_ppv == XTRUE && rhs_is_viewed == XTRUE) &&
		  (!(lhs_ppv == XTRUE && lhs_is_viewed == XTRUE))  )
	{
		XDEBUG_HIGH_REPORT_0(0u, "rhs is viewed ppv and lhs is not");
		return -1;
	}

    /* PRIMARY PRIORITY 5 */
    /* Events set to "Copy" */
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_IS_COPY, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_COPY, BIGGER_WINS)


    /* PRIMARY PRIORITY 6 */
    /* Non-viewed PPV events */
	/* We already checked for viewed PPVs earlier. */
	res = CompareBoolValues(lhs_ppv, rhs_ppv);
	if (res != 0)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Comparing non-viewed ppvs returns %d", res);
		return res;
	}


    /* PRIMARY PRIORITY 7 */
    /* Non-viewed events */
	if (lhs_is_viewed && !rhs_is_viewed)
	{
		XDEBUG_HIGH_REPORT_0(0u, "lhs is non viewed, rhs is viewed");
		return -1;
	}
	if (rhs_is_viewed && !lhs_is_viewed)
	{
		XDEBUG_HIGH_REPORT_0(0u, "rhs is non viewed, lhs is viewed");
		return 1;
	}

    /* PRIMARY PRIORITY 8 */
    /* Viewed events  */
    /* Already done in Priority 7 */

    /* SECONDARY PRIORITIES */
    /* SECONDARY PRIORITY 1 */
    /* Events that started recording earlier (TBD should be by record time) */
    stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME, &res);
	XERR_OK_AB(stat);
    CHECK_RES(res, E_REC_PROP_START_TIME, BIGGER_WINS)


    /* SECONDARY PRIORITY 2 */
    /* Longer Events */
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_DURATION_REAL, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_DURATION_REAL, BIGGER_WINS)

    /* logical channel number */
	XDEBUG_HIGH_REPORT_0(0u, "Logical Channel number");
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job,
		E_REC_PROP_LOGICAL_CHAN, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_LOGICAL_CHAN, BIGGER_WINS)

	stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);
	return res;

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_0(0u, "Some error occured\n");
	return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareRbJobs(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job)
/*!<
  \Description: Compares between two RB jobs.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
  \Returns: See CP_CompareJobs regarding return value
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareRbJobs);

    XSTATUS     stat = X_OK;
    XLOCATOR    rb_locator;

	/* Decodes ids */
    XULONG      lhs_decoder_id = 0;
    XULONG      rhs_decoder_id = 0;

    int         res = 0; /* Comparison result */

	stat = JOB_GetAssociatedDisplay(p_lhs_job, &rb_locator);
	XERR_OK_AB(stat);
	stat = XMW_LOCATOR_ReadDecoder(&rb_locator, &lhs_decoder_id);
	XERR_OK_AB(stat);

	stat = JOB_GetAssociatedDisplay(p_rhs_job, &rb_locator);
	XERR_OK_AB(stat);
	stat = XMW_LOCATOR_ReadDecoder(&rb_locator, &rhs_decoder_id);
	XERR_OK_AB(stat);

	res = CompareNumberValues (lhs_decoder_id, rhs_decoder_id);
	CHECK_RES(res, ASSOCIATED_DISPLAY, BIGGER_WINS)

	stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);

	XDEBUG_EXIT_POINT;
	return res;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareLiveJobs(
			_in_		RCM_JOB		*p_lhs_job,
			_in_		RCM_JOB		*p_rhs_job)
/*!<
  \Description: Compares between two Live jobs. Live1 > Live2 if it has no tuner
  and it has no deferred strategy. If both jobs are deferred then the newest
  job is the winner.
  In other words new live job is 'bigger' then the old live (unless it is a
  deferred live).
  Assumptions: 1. Always one live has tuner and the other doesn't.
			   2. Only one live can have DEFFERED_TUNE strategy at a time.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
  \Returns: See CP_CompareJobs regarding return value
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareLiveJobs);

	XSTATUS								stat = X_OK;
	RCM_JOB_PROPERTY_VALUE				job_prop_val;
	XULONG								l_creation;
	XULONG								r_creation;

	/* Check if the jobs have deferred strategy */

	/* get creation time of l_job */
    stat = JOB_GetProp(p_lhs_job, E_LIVE_PROP_CREATION_TIME, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	l_creation = job_prop_val.value.ulongVal;

	/* get creation time of r_job */
    stat = JOB_GetProp(p_rhs_job, E_LIVE_PROP_CREATION_TIME, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	r_creation = job_prop_val.value.ulongVal;

	return l_creation - r_creation;

	XDEBUG_EXIT_POINT;

	return 0;
}


/*****************************************************************************/
/* Private functions implementation */

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareBoolValues (
			_in_		XBOOL		lhs_bool_val,
			_in_		XBOOL		rhs_bool_val)
/*!<
  \Description: Compares between two boolean values.
  \Parameters:
      \- lhs_bool_val : Left hand side value
      \- rhs_bool_val : Right hand side value
  \Returns: A positive number if lhs==true && rhs==false, a negative number
  if lhs==false && rhs==true otherwise returns 0
\*---------------------------------------------------------------------------*/
{
	/* XDEBUG_DEFINE_FUNC (CompareBoolValues); */

	if (lhs_bool_val == XTRUE && rhs_bool_val == XFALSE)
				return 1;
	if (lhs_bool_val == XFALSE && rhs_bool_val == XTRUE)
				return -1;
	return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareNumberValues (
			_in_		XULONG		lhs_ulong_val,
			_in_		XULONG		rhs_ulong_val)
/*!<
  \Description: Compare between the numerical values.
  \Parameters:
      \- lhs_ulong_val : Left hand side value
      \- rhs_ulong_val : Right hand side value
  \Returns: A positive number if left side is of higher priority than right side,
   Returns a negative number if right side is of higher priority than left side
   otherwise returns 0.
\*---------------------------------------------------------------------------*/
{
	return (int)(rhs_ulong_val - lhs_ulong_val);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerImmCompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_out_		int						*p_comparison_result)
/*!<
  \Description: Compare between two jobs according to Tuner Immediate priority
  rules. Assumes different job pointers.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
      \- p_comparison_result : Result of comparison. See CP_CompareJobs.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (TunerImmCompareJobs);

	XSTATUS				stat = X_OK;

	RCM_JOB_TYPE		lhs_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_TYPE		rhs_type = E_RCM_JOB_TYPE_UNDEF;

	/* The recording state of both jobs */
	RCM_JOB_PROPERTY_VALUE	lhs_prop_val;
	RCM_JOB_PROPERTY_VALUE	rhs_prop_val;

	XDEBUG_ASSERT(p_lhs_job != p_rhs_job);

	/* Get jobs types */
	stat = JOB_GetType(p_lhs_job, &lhs_type);
	XERR_OK_AB(stat);
	stat = JOB_GetType(p_rhs_job, &rhs_type);
	XERR_OK_AB(stat);

	if (lhs_type == rhs_type)
	{
		switch (lhs_type)
		{
		case E_RCM_JOB_TYPE_RECORDING:
			/* Get job recording states */
			stat = JOB_GetProp(p_lhs_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &lhs_prop_val);
			XERR_OK_AB(stat);
			stat = JOB_GetProp(p_rhs_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rhs_prop_val);
			XERR_OK_AB(stat);
			*p_comparison_result = TunerImmCompareRecJobs(p_lhs_job,
				(RECORD_STATE)lhs_prop_val.value.ucharVal,
				p_rhs_job,
				(RECORD_STATE)rhs_prop_val.value.ucharVal);
			break;
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			/* Comparing two RBs.
			Lowest Priority is according to RB handle */
			*p_comparison_result = CompareRbJobs(p_lhs_job, p_rhs_job);
			break;
		case E_RCM_JOB_TYPE_LIVE:
			/* Comparing two RBs.
			Lowest Priority is according to RB handle */
			*p_comparison_result = CompareLiveJobs(p_lhs_job, p_rhs_job);
			break;

		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			/* Comparing two DAs: impossible */
			XDEBUG_ASSERT_ZERO("Illegal job type");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
			

		default:
			/* Unknown job type */
			XDEBUG_ASSERT_ZERO("Illegal job type");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */

		} /* switch */
	} /* if */
	else
	{
        /* Comparing jobs of different types. The rules for comparing
		live job and recording job is defined in FOXTEL-REQ-13147.01 document.*/
        if (lhs_type == E_RCM_JOB_TYPE_LIVE &&
            rhs_type == E_RCM_JOB_TYPE_RECORDING)
		{
            *p_comparison_result = CompareLiveAndRecordingJobs(p_lhs_job, p_rhs_job);
		}
        else
        if (lhs_type == E_RCM_JOB_TYPE_RECORDING &&
            rhs_type == E_RCM_JOB_TYPE_LIVE)
		{
            *p_comparison_result = CompareLiveAndRecordingJobs(p_rhs_job, p_lhs_job);
            /* since we turned around the order of variables, need to turn also the return value */
            *p_comparison_result *= (-1);
        }
        else
        if (lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER &&
			rhs_type == E_RCM_JOB_TYPE_RECORDING)
		{
            *p_comparison_result = CompareRBAndRecordingJobs(p_lhs_job, p_rhs_job);
		}
        else
		if (lhs_type == E_RCM_JOB_TYPE_RECORDING &&
			rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
		{
            *p_comparison_result = CompareRBAndRecordingJobs(p_rhs_job, p_lhs_job);
            /* since we turned around the order of variables, need to turn also the return value */
            *p_comparison_result *= -1;
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_LIVE &&
			rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
		{
			/* Comparing RB and live jobs. */
			*p_comparison_result = CompareRBAndLiveJobs(p_rhs_job, p_lhs_job);
            /* since we turned around the order of variables, need to turn also the return value */
            *p_comparison_result *= -1;
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER &&
			rhs_type == E_RCM_JOB_TYPE_LIVE)
		{
			*p_comparison_result = CompareRBAndLiveJobs(p_lhs_job, p_rhs_job);
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_DATA_ACQUISITION &&
			rhs_type == E_RCM_JOB_TYPE_RECORDING)
		{
            *p_comparison_result = CompareDAAndRecordingJobs(p_lhs_job, p_rhs_job);
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_RECORDING &&
			rhs_type == E_RCM_JOB_TYPE_DATA_ACQUISITION)
		{
            *p_comparison_result = CompareDAAndRecordingJobs(p_rhs_job, p_lhs_job);
			/* since we turned around the order of variables, need to turn also the return value */
            *p_comparison_result *= (-1);
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_DATA_ACQUISITION &&
			rhs_type == E_RCM_JOB_TYPE_LIVE)
		{
			*p_comparison_result = CompareDAAndLiveJobs(p_lhs_job, p_rhs_job);
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_LIVE &&
			rhs_type == E_RCM_JOB_TYPE_DATA_ACQUISITION)
		{
			*p_comparison_result = CompareDAAndLiveJobs(p_rhs_job, p_lhs_job);
			/* since we turned around the order of variables, need to turn also the return value */
            *p_comparison_result *= (-1);
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_DATA_ACQUISITION &&
			rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
		{
			/* RB always win a DA job */
            *p_comparison_result = -1;
		}
		else
		if (lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER &&
			rhs_type == E_RCM_JOB_TYPE_DATA_ACQUISITION)
		{
			/* RB always win a DA job */
            *p_comparison_result = 1;
		}
		else
		{
			/* Unknown job type */
			XDEBUG_ASSERT_ZERO("Illegal job type");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
		}
	} /* else */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	HasAssignedTuner(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_tuner)
/*!<
  \Description: Checks if the job has tuner in ASSIGNED STATE
  \Parameters:
      \- p_job : The given job.
	  \- p_has_tuner : True if the jog logically holds tuner.
  \Returns: X_OK when no problem occurs, otherwise X_ERROR;
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HasTuner);

	XSTATUS								stat = X_OK;
	JOB_ASSOCIATION_WITH_RESOURCE		res_association;

	/* Safe init */
	*p_has_tuner = XFALSE;

	res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
	res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
	res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	res_association.num_states = 1;


	stat = JOB_IsAssociatedWithResource(p_job, &res_association,
					p_has_tuner, XNULL, XNULL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int TunerImmCompareRecJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RECORD_STATE			lhs_record_state,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		RECORD_STATE			rhs_record_state)
/*!<
  \Description: Compares between two recordings and returns the result.
  \Parameters:
      \- p_lhs_job : Left hand side job
	  \- lhs_record_state : Record state of left hand side job
      \- p_rhs_job : Right hand side job
	  \- rhs_record_state : Record state of right hand side job
  \Returns: Comparison result. See CP_CompareJobs.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (TunerImmCompareRecJobs);

	XSTATUS stat = X_OK;

	int res = 0; /* comparison result */

    XBOOL   is_boosted = XFALSE;
    XBOOL   lhs_isPvod = XFALSE;
    XBOOL   rhs_isPvod = XFALSE;

    XBOOL   lhs_has_assigned_tuner = XFALSE;
    XBOOL   rhs_has_assigned_tuner = XFALSE;

	/* PRIMARY PRIORITIES */

	/* PRIMARY PRIORITY 1 */

    /* pVOD recording loses for any non-PTT user recording which didn't end yet */
    lhs_isPvod = RECORDING_JOB_IsPVOD(p_lhs_job);
    rhs_isPvod = RECORDING_JOB_IsPVOD(p_rhs_job);

    res = CompareBoolValues(lhs_isPvod, rhs_isPvod);
    if ( res != 0 ) {
        if ( ((res > 0) &&
                (lhs_record_state > E_RECORD_STATE_PRE_TUNE &&
                 lhs_record_state < E_RECORD_STATE_PAST_EGT) &&
                (rhs_record_state == E_RECORD_STATE_PRE_TUNE ||
                 rhs_record_state >= E_RECORD_STATE_PAST_EGT) )
             ||
             ((res < 0) &&
                (rhs_record_state > E_RECORD_STATE_PRE_TUNE &&
                 rhs_record_state < E_RECORD_STATE_PAST_EGT) &&
                (lhs_record_state == E_RECORD_STATE_PRE_TUNE ||
                 lhs_record_state >= E_RECORD_STATE_PAST_EGT) ))
        {
            /* one is pVOD and other is PTT, pVOD wins  */
            return res;
        }
        else {
            /* non pVOD wins  */
            return res * -1;
        }
    }

    /* Body wins non-Body */
	res = CompareBoolValues(CAST2BOOL(lhs_record_state == E_RECORD_STATE_BODY),
		CAST2BOOL(rhs_record_state == E_RECORD_STATE_BODY));
	if (res != 0)
		return res;

	/* CQ88525 - There is no special treatment for manual recordings -
	a manual recording in PTT does not have higher priority than the SGT
	of an event booked for recording */

	/* PRIMARY PRIORITY 2 */
	/* - Live television viewing, including live pause and review buffer
	   - Interactive applications (Note: does not coexist with the above).
	Checked elsewhere */

	/* PRIMARY PRIORITY 3 */
	/* Recording Start/End Guard Time of an event booked for recording */
	XDEBUG_HIGH_REPORT_0(0u, "Recording Start/End Guard Time of an event booked for recording");

	res = CompareBoolValues(
			CAST2BOOL(lhs_record_state == E_RECORD_STATE_SGT ||
			 lhs_record_state == E_RECORD_STATE_EGT
			),
			CAST2BOOL(rhs_record_state == E_RECORD_STATE_SGT ||
			 rhs_record_state == E_RECORD_STATE_EGT
			)
		);
	if (res != 0)
		return res;


	/* PRIMARY PRIORITY 4 */
	/* EPG screens.
	Checked elsewhere */

	/* PRIMARY PRIORITY 5 */
	/* Pre-tuning to an event booked for recording */
	XDEBUG_HIGH_REPORT_0(0u, "Pre-tuning to an event booked for recording");

	res = CompareBoolValues(CAST2BOOL(lhs_record_state == E_RECORD_STATE_PRE_TUNE),
		CAST2BOOL(rhs_record_state == E_RECORD_STATE_PRE_TUNE));
	if (res != 0)
		return res;


    /* if both are pVOD recordings */
    if ( lhs_isPvod == XTRUE && rhs_isPvod == XTRUE ) {

        /* higher xpush priority wins, otherwise check regular priorities */
        stat = CompareJobsByProp (p_lhs_job, p_rhs_job,
                                  E_REC_PROP_XPUSH_PRIORITY, &res);
        XERR_OK_AB(stat);
        CHECK_RES(res, E_REC_PROP_XPUSH_PRIORITY, BIGGER_WINS)
    }


    /* CQ 92783 - child event booked from iAPP should lose for any non-pVOD body recording */
    stat = CompareJobsByProp (p_lhs_job, p_rhs_job,
                              E_REC_PROP_IS_MONITORED, &res);
    XERR_OK_AB(stat);
    CHECK_RES(res, E_REC_PROP_IS_MONITORED, SMALLER_WINS)


	/* PRIMARY PRIORITY 6 */
	/* Idle state (tuned to EPG transponder)
	Checked elsewhere */

	/* SECONDARY PRIORITIES */
	
	/* Check if the monitored job that holds a tuner now is boosted. */
	stat = IsMonitoredJobBoosted(&is_boosted);
	XERR_OK_AB(stat);

	/* If the monitored job is boosted then ongoing recording have higher priority than
	all other jobs*/
	if ( is_boosted == XTRUE )
	{
		stat =  HasAssignedTuner(p_lhs_job,&lhs_has_assigned_tuner);
		XERR_OK_AB(stat);

		stat =  HasAssignedTuner(p_rhs_job,&rhs_has_assigned_tuner);
		XERR_OK_AB(stat);

		res = CompareBoolValues(
			CAST2BOOL(lhs_has_assigned_tuner == XTRUE),
			CAST2BOOL(rhs_has_assigned_tuner == XTRUE) );

		CHECK_RES(res, E_REC_PROP_EVENT_STATUS, BIGGER_WINS)
	}

	/* SECONDARY PRIORITY 1 */

	/* Relevant only in DD according to XT-T314 release E:
	Recording being played back or copied */
	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
	{
		stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_PLAYING,
			&res);
		XERR_OK_AB(stat);
		CHECK_RES(res, E_REC_PROP_IS_PLAYING, BIGGER_WINS)
	}
	
	/* SECONDARY PRIORITY 2 */
	/* Events set to "Keep" */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_KEEP,
		 &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_KEEP, BIGGER_WINS)

	/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	/* SECONDARY PRIORITY 3a */
	/* OPPV Events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_OPPV,
		 &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_OPPV, BIGGER_WINS)

	/* SECONDARY PRIORITY 3b */
	/* PPV Events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_IPPV,
		 &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_IPPV, BIGGER_WINS)

	/* SECONDARY PRIORITY 4 */
	/* Events that started earlier */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME,
		  &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_START_TIME, SMALLER_WINS)

	/* SECONDARY PRIORITY 5 */
    /* Longer events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_DURATION,
		  &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_DURATION, BIGGER_WINS)

	/* SECONDARY PRIORITY 6 */
    /* Events booked earlier */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_PROG_ID,
		  &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_PROG_ID, SMALLER_WINS)

	stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);

	XDEBUG_EXIT_POINT;
	return res;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TunerBookCompare(
			_in_		RCM_JOB		*p_lhs_job,
            _in_        RCM_JOB		*p_rhs_job,
            _in_        E_CP_COMPARISON_TYPE comparison_type,
            _out_       int         *p_comparison_result)
/*!<
  \Description: Compare between two jobs according to Tuner booking
  priority rules. Assumes different job pointers.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
      \- p_comparison_result : Result of comparison. See CP_CompareJobs.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC (TunerBookCompare);

	XDEBUG_ASSERT(p_lhs_job != XNULL);
	XDEBUG_ASSERT(p_rhs_job != XNULL);
	XDEBUG_ASSERT( (E_CP_COMPARISON_TYPE_UNDEF < comparison_type) &&
				   (comparison_type < E_CP_COMPARISON_TYPE_LAST) );
	XDEBUG_ASSERT(p_comparison_result != XNULL);

    XDEBUG_ASSERT (p_lhs_job != p_rhs_job );

	XDEBUG_HIGH_REPORT_2(0u, "p_lhs_job 0x%x p_rhs_job 0x%x", p_lhs_job, p_rhs_job);

    switch ( comparison_type )
    {
        case E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_PRIORITY:
            *p_comparison_result = SecondaryPriorityComparison(p_lhs_job, p_rhs_job);
            /* turn the result so the list will be sorted in descending order */
            *p_comparison_result *= -1;
            break;
        case  E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_TIME:
            /* secondary sort - priority from low to high */
            *p_comparison_result = TunerBookCompareByTime(p_lhs_job, p_rhs_job);
            break;
        default:
            break;
    }

	return X_OK;
}


/*---------------------------------------------------------------------------*\
  \Description: Compare between two recording jobs by priority according to
                the secondary priority rules (see XT-T314, Sky CR388) */
/*---------------------------------------------------------------------------*/
PRVFUNC int SecondaryPriorityComparison(
                                    _in_  RCM_JOB   *p_lhs_job,
                                    _in_  RCM_JOB   *p_rhs_job)
{
    XDEBUG_DEFINE_FUNC (SecondaryPriorityComparison);

    XSTATUS     stat = X_OK;
    int                 res = 0;

	/* CQ78025 combined with Sky+ DD requirement FRS 1.8.3
	Internal prioritization: Playback > Copy > XT-T314 rules */
	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
	{
		stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_PLAYING,
			&res);
		XERR_OK_AB(stat);
		CHECK_RES(res, E_REC_PROP_IS_PLAYING, BIGGER_WINS)
			stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_COPY,
			&res);
		XERR_OK_AB(stat);
		CHECK_RES(res, E_REC_PROP_IS_COPY, BIGGER_WINS)
	}

    /* PRIORITY 1 - Events set to 'Keep' */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job,
		E_REC_PROP_IS_KEEP, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_KEEP, BIGGER_WINS)


	/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	/* PRIORITY 2a */
	/* OPPV Events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_OPPV, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_OPPV, BIGGER_WINS)

    /* PRIORITY 2b - PPV events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_IPPV, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_IPPV, BIGGER_WINS)


	/* PRIORITY 3 - Events that started earlier */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_START_TIME, SMALLER_WINS)


    /* PRIORITY 4 - Longer Events */
    /* Note: For DirectTV project use here E_REC_PROP_DURATION_EXTENDED */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_DURATION, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_DURATION, BIGGER_WINS)

    /* PRIORITY 5 - earlier booked event, found by lowest program id */
    stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);

	XDEBUG_EXIT_POINT;
	return res;
}


/*---------------------------------------------------------------------------*/
PRVFUNC int TunerBookCompareByTime(
			_in_		RCM_JOB		*p_lhs_job,
			_in_		RCM_JOB		*p_rhs_job)
/*!<
  \Description: Compare between two recording jobs by time.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
  \Returns: See CP_CompareJobs regarding return value
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC (TunerBookCompareByTime);

    XSTATUS             stat = X_OK;
    int                 res = 0;

    /* first sort parameter - by time */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME,
		  &res);
	XERR_OK_AB(stat);
    CHECK_RES(res, E_REC_PROP_START_TIME, BIGGER_WINS)

    /* secondary sorting parameter by priority */
    res = SecondaryPriorityComparison(p_lhs_job, p_rhs_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
    return res;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL TunerBookFilter(
			_in_        RCM_JOB     *p_job,
			_in_        void        *p_data)
/*!<
  \Description: Decide whether p_job passes the filter or not.
  \Parameters:
      \- p_job : Examined job.
      \- p_data : XTRUE if job passes the filter, XFALSE otherwise.
  \Returns: XTRUE if job passes filter, XFASLE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC (TunerBookFilter);

    XSTATUS                 stat = X_OK;
    RCM_JOB_TYPE            job_type = E_RCM_JOB_TYPE_UNDEF;
    BOOK_CONF_BUILD_DATA    *p_buildData;
    XULONG                  startTime = 0;
	XULONG					endTime = 0;
    RCM_JOB_PROPERTY_VALUE  prop_val;
	REC_JOB_STRATEGY        rec_strategy;
    XBOOL                   is_same_locator_event = XFALSE;
	XBOOL					is_filtered_manual = XFALSE;
	XBOOL					is_initiating_manual = XFALSE;
	XBOOL					is_disappeared = XFALSE;
	RCM_JOB					*p_initiating_job = XNULL;

	XDEBUG_ASSERT(p_job != XNULL);

    if ( p_data == XNULL ) {
        return XFALSE;
    }

    p_buildData = (BOOK_CONF_BUILD_DATA*)p_data;

    /* Get job type */
	stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    if ( job_type != E_RCM_JOB_TYPE_RECORDING ) {
        return XFALSE;
    }

    /* filter out recordings which are not visible to viewer such as pVOD */
    stat = JOB_GetProp(p_job, E_REC_PROP_PLANNER_FLAGS, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    if ( ! (prop_val.value.ulongVal & F_XPLANNER_FLAGS_PLANNER) ) {
        return XFALSE;
    }

    /* filter out recordings which were cancelled */
    if ( p_buildData->isCancelled == XTRUE ) {
        return XFALSE;
    }

    /* filter out temp recordings (including the booking initiating job) */
    stat = JOB_GetProp(p_job, E_REC_PROP_IS_TEMP, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    if ( prop_val.value.boolVal == XTRUE ) {
        return XFALSE;
    }


	 /* if the booking conflict initiating event was booked successfully in
	 the meantime by another EPG then it will not be marked as temp, so filter
	it explicitly, so the event won't clash with itself. */
    stat = JOB_GetProp(p_job, E_COMMON_PROP_JOB_HANDLE, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);

    stat = JOBS_IsSameEvent(p_buildData->initiating_job, prop_val.value.ulongVal, &is_same_locator_event);
    XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_filtered_manual);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobByHandle (p_buildData->initiating_job, &p_initiating_job);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_initiating_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_initiating_manual);
	XERR_OK_AB(stat);

	/* Eitan: Checking for manual recordings separately because manual recordings
	on the same channel have the same locator event, regardless of their start
	and end time */
	if ( (is_same_locator_event == XTRUE) &&
		 (is_filtered_manual == XFALSE) &&
		 (is_initiating_manual == XFALSE) )	{
		return XFALSE;
	}

    stat = RECORDING_JOB_GetStrategy(p_job, &rec_strategy);
	XERR_OK_AB(stat);

	if(E_REC_JOB_STRATEGY_RECORD != rec_strategy)
	{
		return XFALSE;
	}
	
	/* if supported, FG records need to be filtered out */
	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT) 
		&& REC_IsFg(p_job))
	{
		return XFALSE;
	}
		
    /* filter out stored recordings */
    stat = JOB_GetProp(p_job, E_REC_PROP_IS_STORED, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    if ( prop_val.value.boolVal == XTRUE ) {
        return XFALSE;
    }

    /* filter out failed events */
	/* Eitan - these events are not considered as stored events under current
	implementation, therefore they are filtered separately */
    stat = JOB_GetProp(p_job, E_REC_PROP_EVENT_STATUS, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    if ( prop_val.value.ulongVal == E_XEVENT_STAT_FAILED_RECORDING ) {
        return XFALSE;
    }

	/* CQ 491664
	 * It is a temp fix. will be updated once the investigation is completed.
     * Added to filter out Recorded Events example a CDL Job (PDL) job transferred to REC Job after download completion
     */
	if ( prop_val.value.ulongVal == E_XEVENT_STAT_RECORDED )
	{
		return XFALSE;                             
	}

	/* Filter out events that are after their Body segment */
    stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);
	if (prop_val.value.ucharVal > E_RECORD_STATE_BODY)
	{
		XDEBUG_ASSERT(prop_val.value.ucharVal < E_RECORD_STATE_LAST);
		return XFALSE;
	}

    /* Check that the job is in the conflict time scale */
    stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    startTime = prop_val.value.ulongVal;

    stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    endTime = startTime + MSEC_DURATION_TO_SEC(prop_val.value.ulongVal);

    XDEBUG_HIGH_REPORT_2(0u, "conflict start time %d, end time %d \n", p_buildData->time_scale.startTime, p_buildData->time_scale.endTime);
    XDEBUG_HIGH_REPORT_2(0u, "Job start time %d, end time %d\n", startTime, endTime);

    if ( ! (startTime < p_buildData->time_scale.endTime && endTime > p_buildData->time_scale.startTime) ) {
        /* the event does not overlap with the booking initiating job */
        return XFALSE;
    }

	/* CQ 101109 filtering out event which is disappeared from schedule. */
	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_DISAPPEARED, PROP_USE_ILLEGAL, &is_disappeared);
	XERR_OK_AB(stat);

	if ( is_disappeared == XTRUE )
	{
		XDEBUG_LOW_REPORT_0(0u, "job is disappeared from schedule");
		return XFALSE;
	}


    if ( p_buildData->mode == E_REFRESH_MODE_FULL ) {
        /* full refresh mode, all events that overlap with the initiating job are included */
        return XTRUE;
    }

    /* after commit filter out events that were added after the last refresh, except for events booked by other EPG */
    if ( p_buildData->mode == E_REFRESH_MODE_RETEST && p_buildData->whitelisted ) {
        /* check if this event is included in the whitelist of events permitted for display */
        return XTRUE;
    }
    else {
        return XFALSE;
    }

    XDEBUG_EXIT_POINT;
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL BookResolveSuggestionFilter(
			_in_        RCM_JOB     *p_job,
			_in_        void        *p_data)
/*!<
  \Description: Filter events according to a certain booking resolution
  suggestion.
  \Parameters:
      \- p_job : Job to check
      \- p_data : Additional data used by the filter, previously set in
	  the matching OBC view.
  \Returns: XTRUE if job passes filter, XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC (BookResolveSuggestionFilter);

    BOOK_RESOLVE_DATA       *p_resloveData;
	XBOOL					result = XFALSE;

	XDEBUG_ASSERT(p_job != XNULL);
	XDEBUG_ASSERT(p_data != XNULL);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;	

    p_resloveData = (BOOK_RESOLVE_DATA *)p_data;

    switch ( p_resloveData->type ) {

        case  E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED:

            if (p_resloveData->level == RESOLVE_SUGGESTION_MAX_LEVEL) {
                result = XTRUE;
			}
            else {
                result = XFALSE;
			}
			break;


        case  E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED:

            /* display event if two conditions are met:
             * 1. The job level is in the advanced display levels (1 or 2)
             * 2. The job clashes with an at least one job that is displayed
			in the advanced screen */
            if ( (p_resloveData->level <= RESOLVE_SUGGESTION_MAX_LEVEL) &&
				 (p_resloveData->isInClash == XTRUE) ) {
                result = XTRUE;
            }
            else {
                result = XFALSE;
            }
			break;
        default:
            XDEBUG_ASSERT_ZERO("Unknown resolution type");
			XERR_RAISE(result, XFALSE);
    }

    XDEBUG_EXIT_POINT;
	/* In case some error occured */
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL ReminderBookFilter(
				_in_        RCM_JOB     *p_job,
                _in_        void        *p_data)
/*!<
  \Description: Filter in only recording jobs that maintain the reminder
				property, and overlap the time given in payload data.
  \Parameters:
      \- p_job : Job to check
      \- p_data : Overlapped time.
  \Returns: XTRUE if job is filtered in (is inserted to corresponding view),
			XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC (ReminderBookFilter);

    XSTATUS						stat = X_OK;
    RCM_JOB_TYPE				job_type = E_RCM_JOB_TYPE_UNDEF;
    REMINDER_CONF_BUILD_DATA	*p_buildData;
    XULONG						startTime = 0;
	XULONG						endTime = 0;
    RCM_JOB_PROPERTY_VALUE      prop_val;

	XBOOL						is_reminder = XFALSE;
	XBOOL						is_overlapping = XFALSE;
	XBOOL						is_same_start_time = XFALSE;
	XBOOL						is_temp = XFALSE;
	XBOOL						is_same_event  = XFALSE;
    XBOOL                       is_reminded = XFALSE;
	RCM_JOB_INFO				job_info;

	XDEBUG_ASSERT (p_job != XNULL);
	XDEBUG_ASSERT (p_data != XNULL);

    p_buildData = (REMINDER_CONF_BUILD_DATA*)p_data;

    /* Get job type */
	stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    if ( job_type == E_RCM_JOB_TYPE_RECORDING )
	{
		/* filter out temp recordings (including the booking initiating job) */
        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_TEMP, PROP_USE_ILLEGAL, &is_temp);
		XERR_OK_AB(stat);

		/* if the booking initiating job was booked in the meantime by another EPG
		then it will not be marked as temp, so filter it explicitly */
        stat = JOB_GetProp(p_job, E_COMMON_PROP_JOB_HANDLE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		/* Check if the initiating_job still exists */
		stat = JOBS_GetJobInfo(p_buildData->initiating_job, &job_info);
		/* If the job doesn't exist the returned value is X_ERROR.*/
		if ( stat == X_OK )
		{
			stat = JOBS_IsSameEvent(
				p_buildData->initiating_job,
				prop_val.value.ulongVal,
				&is_same_event);
			XERR_OK_AB(stat);
		}

		/* Check if job is a reminder */
        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_REMINDER, PROP_USE_ILLEGAL, &is_reminder);
		XERR_OK_AB(stat);

        /* Check it is not an already shown reminder */
        stat = JOB_GetProp(p_job, E_REC_PROP_REMINDER_STATUS, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

        if ( prop_val.value.ulongVal == E_INTERNAL_REM_REMINDED ) {
            is_reminded = XTRUE;
        }

		/* Check that the job is in the conflict time scale */
        stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);
		startTime = prop_val.value.ulongVal;

        stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);
		endTime = startTime + MSEC_DURATION_TO_SEC(prop_val.value.ulongVal);

		XDEBUG_HIGH_REPORT_2(0u, "conflict start time %d, end time %d \n", p_buildData->time_scale.startTime, p_buildData->time_scale.endTime);
		XDEBUG_HIGH_REPORT_2(0u, "Job start time %d, end time %d\n", startTime, endTime);

		is_overlapping = CAST2BOOL(
			(startTime < p_buildData->time_scale.endTime) &&
			(endTime > p_buildData->time_scale.startTime) );

		is_same_start_time = CAST2BOOL(startTime == p_buildData->time_scale.startTime);

	} /* if ---> filtered job is a recording job */

	return CAST2BOOL(
			(is_reminder == XTRUE) &&
            (is_temp == XFALSE) && 
			(is_same_event == XFALSE) &&
            (is_reminded == XFALSE) &&
			( ( (E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS == p_buildData->strategy) && (is_overlapping == XTRUE) )  ||
			  ( (E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS == p_buildData->strategy) && (is_same_start_time == XTRUE) ) 
			) 
		   );

    XDEBUG_EXIT_POINT;
    return XFALSE;
}


PRVFUNC XSTATUS CompareJobsByProp(
			_in_		RCM_JOB		*p_lhs_job,
			_in_		RCM_JOB		*p_rhs_job,
			_in_		int			job_prop,
			_out_		int			*p_comparison_result)
{
	XDEBUG_DEFINE_FUNC(CompareJobsByProp);

	XSTATUS stat = X_OK;

	RCM_JOB_PROPERTY_VALUE	lhs_prop_val;
	RCM_JOB_PROPERTY_VALUE	rhs_prop_val;

	XDEBUG_ASSERT(p_lhs_job != XNULL);
	XDEBUG_ASSERT(p_rhs_job != XNULL);
	XDEBUG_ASSERT(p_comparison_result != XNULL);

	switch (job_prop)
	{
	case E_REC_PROP_DURATION:
		{
			XBOOL lhs_is_sched_info_available;
			XBOOL rhs_is_sched_info_available;

			stat = IsScehduleInfoAvailable (p_lhs_job, &lhs_is_sched_info_available);
			XERR_OK_GO(stat);
			stat = IsScehduleInfoAvailable (p_rhs_job, &rhs_is_sched_info_available);
			XERR_OK_GO(stat);

			if ( (lhs_is_sched_info_available == XFALSE) ||
				 (rhs_is_sched_info_available == XFALSE) )
			{
				/* Jobs cannot be compared according to this criterion - at least
				one of them does not have all relevant information ready */
				*p_comparison_result = 0;
				return X_OK;
			} /* if schedule info is not ready for one of the jobs */
		} /* case DURATION block */
		break;
	default:
		break;
	}

    stat = JOB_GetProp(p_lhs_job, job_prop, PROP_USE_ILLEGAL, &lhs_prop_val);
	XERR_OK_AB(stat);
    stat = JOB_GetProp(p_rhs_job, job_prop, PROP_USE_ILLEGAL, &rhs_prop_val);
	XERR_OK_AB(stat);

	*p_comparison_result = JOB_COMMON_PropertyValuesComparator(
		 &lhs_prop_val, &rhs_prop_val);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TieBreaker(
			_in_		RCM_JOB		*p_lhs_job,
		    _in_		RCM_JOB		*p_rhs_job,
		    _out_		int			*p_res)
/*!<
  \Description: Tie breaker for comparators. Assumes both jobs are of
				the same type.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
      \- p_res : 1 or -1 see CP_CompareJobs()
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TieBreaker);

	XSTATUS stat = X_OK;

	RCM_JOB_INFO lhs_job_info;
	XRCM_JOB_HANDLE lhs_job_handle;

	RCM_JOB_INFO rhs_job_info;
	XRCM_JOB_HANDLE rhs_job_handle;

	XBOOL is_left_smaller = XFALSE;

	/* Safe init */
	*p_res = 0;

    stat = JOB_GetHandle(p_lhs_job, &lhs_job_handle);
	if (lhs_job_handle == XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_LOW_REPORT_1(0u, "lhs job ptr 0x%x", p_lhs_job);
		XDEBUG_ASSERT_ZERO("Cannot get handle from job");
		XERR_RAISE(stat, X_ERROR); /* For non debug versions */
	}

    stat = JOB_GetHandle(p_rhs_job, &rhs_job_handle);
	if (rhs_job_handle == XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_LOW_REPORT_1(0u, "lhs job ptr 0x%x", p_lhs_job);
		XDEBUG_ASSERT_ZERO("Cannot get handle from job");
		XERR_RAISE(stat, X_ERROR); /* For non debug versions */
	}

	stat = JOBS_GetJobInfo(lhs_job_handle, &lhs_job_info);
	XERR_OK_GO(stat);

	stat = JOBS_GetJobInfo(rhs_job_handle, &rhs_job_info);
	XERR_OK_GO(stat);

	XDEBUG_ASSERT(lhs_job_info.job_type == rhs_job_info.job_type);

	switch (lhs_job_info.job_type)
	{
	case E_RCM_JOB_TYPE_RECORDING:
		if (lhs_job_info.specific_info.recording_info.prog_id <
			rhs_job_info.specific_info.recording_info.prog_id)
		{
			is_left_smaller = XTRUE;
		}
		break; /* Recording jobs */
	case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		if (lhs_job_info.specific_info.rb_info.rb < rhs_job_info.specific_info.rb_info.rb)
		{
			is_left_smaller = XTRUE;
		}
		break; /* RB jobs */
	case E_RCM_JOB_TYPE_LIVE:
		if (lhs_job_handle < rhs_job_handle)
		{
			is_left_smaller = XTRUE;
		}
		break; /* Live jobs */
	default:
		XDEBUG_ASSERT_ZERO("Illegal job type");
		XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
	} /* switch */

	XDEBUG_EXIT_POINT;
	if(is_left_smaller == XTRUE)
	{
		*p_res = 1;
	}
	else
	{
		*p_res = -1;
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsScehduleInfoAvailable(
								_in_	RCM_JOB			*p_rec_job,
								_out_	XBOOL			*p_is_sched_info_available)
/*!<
  \Description: Check whether schedule information (e.g. duration) is available
				for a recording job.
				An example where schedule information might not be available
				is recordings that added through the Remote Booking mechanism.
  \Parameters:
      \- p_rec_job : Job to check
      \- p_is_sched_info_available : XTRUE if schedule information is avilable for job,
									 XFALSE otherwise.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsScehduleInfoAvailable);
	XSTATUS stat = X_OK;

	XBOOL is_conflict_info_available = XFALSE;
	XBOOL is_schedule_info_available = XFALSE;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	
	RCM_JOB_TYPE			job_type;

	stat = JOB_GetType (p_rec_job, &job_type);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	*p_is_sched_info_available = XFALSE;

	stat = JOB_GetPropBool(p_rec_job, E_REC_PROP_CONFLICT_INFO_AVAILABLE, PROP_USE_ILLEGAL, &is_conflict_info_available);
	XERR_OK_AB(stat);

	stat = JOB_GetPropBool(p_rec_job, E_REC_PROP_SCHEDULE_INFO_AVAILABLE, PROP_USE_ILLEGAL, &is_schedule_info_available);
	XERR_OK_AB(stat);

	*p_is_sched_info_available = CAST2BOOL(is_conflict_info_available || is_schedule_info_available);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XRCM_JOB_HANDLE job_handle;
		if (*p_is_sched_info_available == XFALSE)
		{
			stat = JOB_GetHandle (p_rec_job, &job_handle);
			XERR_OK_AB(stat);
			XDEBUG_WARNING_1(0u, "Schedule info not available for job 0x%x", job_handle);
		}
	}
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/

PRVFUNC	int	CompareLiveAndRecordingJobs(
								_in_	RCM_JOB			*p_live_job,
								_in_	RCM_JOB			*p_rec_job)
/*!<
  \Description: Compares the priorities of live job and recording job.
	The priorities between live job and recording job are defined in FOXTEL-REQ-13147.01.
	In iq2 flavor live viewing is higher than recording.

  \Parameters:
      \- live_job :
      \- rec_job :
  \Returns: 1 if live_job > rec_job
			-1 if live_job < rec_job
			0 if they are equal.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareLiveAndRecordingJobs);

	XSTATUS					stat = X_OK;
    RCM_JOB_PROPERTY_VALUE  live_prop_val;
    RCM_JOB_PROPERTY_VALUE  rec_prop_val;
	E_JOB_PRIORITY			rec_relative;
	XBOOL					is_degraded_live;
    XBOOL                   isPvod = XFALSE;

	/* Degraded live always lose */
	stat = JOB_GetPropBool(p_live_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, &is_degraded_live);
	XERR_OK_AB(stat);

	if(is_degraded_live)
	{
		XDEBUG_LOW_REPORT_0(0u, "live is degraded");
		return -1;
	}

    stat = JOB_GetProp(p_live_job, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &live_prop_val);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "live job priority = %d",live_prop_val.value.ulongVal);
	/* Get the record state of the rec_job*/
    stat = JOB_GetProp(p_rec_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
	XERR_OK_AB(stat);

	switch(rec_prop_val.value.ucharVal)
	{
	case E_RECORD_STATE_BODY:
	case E_RECORD_STATE_SGT:
	case E_RECORD_STATE_EGT:
		rec_relative = E_JOB_PRIORITY_EPG_SCREENS;
		break;
	case E_RECORD_STATE_PRE_TUNE:
		rec_relative = E_JOB_PRIORITY_IDLE;
		break;
	default:
		rec_relative = E_JOB_PRIORITY_INVALID;
		break;
	}

    /* pVOD recording should lose for any live except standby */
    isPvod = RECORDING_JOB_IsPVOD(p_rec_job);

    if ( isPvod ) {
        rec_relative = E_JOB_PRIORITY_IDLE;
    }

	XDEBUG_LOW_REPORT_1(0u, "Recording job record state = %d",rec_prop_val.value.ucharVal);
	XDEBUG_LOW_REPORT_1(0u, "Recording job releative priority = %d",rec_relative);

    if((XULONG)rec_relative >= live_prop_val.value.ulongVal)
	{
		return -1;
	}

	return 1;

    XDEBUG_EXIT_POINT;
    return 0;
}


/*---------------------------------------------------------------------------*/
PRVFUNC int CompareRBAndRecordingJobs(
                                _in_    RCM_JOB         *p_rb_job,
                                _in_    RCM_JOB         *p_rec_job)
/*!<
  \Description: Compares the priorities of RB job and recording job.
	The priorities between live job and recording job are defined in FOXTEL-REQ-13147.01.
	In iq2 flavor RB is higher than recording.

  \Parameters:
      \- live_job :
      \- rec_job :
  \Returns: 1. rb is always higher than recording job.
\*---------------------------------------------------------------------------*/
{

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_rb_job;
	p_rcm_un_used_var = (char*)p_rec_job;

    return 1;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareRBAndLiveJobs(
                                _in_    RCM_JOB         *p_rb_job,
                                _in_    RCM_JOB         *p_live_job)
/*!<
  \Description: Compares the priorities of RB job and live job.
	The priorities between live job and recording job are defined in FOXTEL-REQ-13147.01.
	Live viewing is higher than RB.

  \Parameters:
      \- live_job :
      \- rec_job :
  \Returns: 1 if rb > live
			-1 live > rb
			0 rb == live
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(CompareRBAndLiveJobs);

	XSTATUS                 stat = X_OK;
	RCM_JOB_PROPERTY_VALUE  live_prop_val;
	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_rb_job;

	stat = JOB_GetProp(p_live_job, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &live_prop_val);
	XERR_OK_AB(stat);

	if ( (live_prop_val.value.ulongVal == E_JOB_PRIORITY_LIVE_VIEWING) ||
		 (live_prop_val.value.ulongVal == E_JOB_PRIORITY_LIVE_HIGH) )
	{
		XDEBUG_LOW_REPORT_1(0u, "Live priority == %d higher than RB", live_prop_val.value.ulongVal);
		return -1;
	}
	else
	{
		/* ensure that the priority is one of the expected*/
		XDEBUG_LOW_REPORT_1(0u, "live priority is %d", live_prop_val.value.ulongVal);

		XDEBUG_ASSERT( (live_prop_val.value.ulongVal == E_JOB_PRIORITY_INVALID) ||
						(live_prop_val.value.ulongVal == E_JOB_PRIORITY_IDLE) ||
						(live_prop_val.value.ulongVal == E_JOB_PRIORITY_EPG_SCREENS) );
		return 1;
	}

	/* in default let the live be with high priority */    
	XDEBUG_EXIT_POINT;
    return -1;
}
/*---------------------------------------------------------------------------*/
PRVFUNC int CompareDAAndRecordingJobs(
                                _in_    RCM_JOB         *p_da_job,
                                _in_    RCM_JOB         *p_rec_job)
{
	XDEBUG_DEFINE_FUNC(CompareDAAndRecordingJobs);

	XSTATUS                 stat = X_OK;
    XBOOL                   rec_is_pvod;
    XBOOL                   rec_is_pretune;
	XBOOL					da_is_priority_high;
    RCM_JOB_PROPERTY_VALUE  rec_val;
    RCM_JOB_PROPERTY_VALUE  da_val;
	int						result;

	/* safe init */
	result = -1;

    rec_is_pvod = RECORDING_JOB_IsPVOD(p_rec_job);

	/* get the recording job state */
    stat = JOB_GetProp(p_rec_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_val);
    XERR_OK_AB(stat);
	
	rec_is_pretune = CAST2BOOL(rec_val.value.ucharVal == E_RECORD_STATE_PRE_TUNE);

	/* get the DA job priority */
	stat = JOB_GetProp(p_da_job, E_DA_PROP_PRIORITY, PROP_USE_ILLEGAL, &da_val);
    XERR_OK_AB(stat);

	da_is_priority_high = CAST2BOOL(da_val.value.ulongVal == E_JOB_PRIORITY_DATA_ACQUISITION_HIGH);
	
	if (da_is_priority_high == XTRUE)
	{
		if ( (rec_is_pretune == XTRUE) || (rec_is_pvod == XTRUE) )
		{
			/* High DA > pVod/PTT */
			result = 1;
		}
		else
		{
			/* In this case High DA is lower than any other recording. Not that only recording who
			require tuner take part of TIC so we don't care about other states like STOP...*/
			result = -1;
		}
	}
	else	/* low DA priority */
	{
		/* any recording is higher than low DA */
		result = -1;
	}

	XDEBUG_EXIT_POINT;
    return result;
}

PRVFUNC int CompareDAAndLiveJobs(
                                _in_    RCM_JOB         *p_da_job,
                                _in_    RCM_JOB         *p_live_job)
{
	XDEBUG_DEFINE_FUNC(CompareDAAndLiveJobs);

    RCM_JOB_PROPERTY_VALUE  live_prop_val;
	RCM_JOB_PROPERTY_VALUE  da_prop_val;
	XSTATUS					stat = X_OK;
	XBOOL					is_degraded_live;
	int						result;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_da_job;

	result = -1;

	/* Degraded live always loses */
	stat = JOB_GetPropBool(p_live_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, &is_degraded_live);
	XERR_OK_AB(stat);

	if(is_degraded_live)
	{
		return 1;
	}

	stat = JOB_GetProp(p_live_job, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &live_prop_val);
	XERR_OK_AB(stat);

	if (live_prop_val.value.ulongVal == E_JOB_PRIORITY_IDLE)
	{
		/* DA job wins live on idle state */
		result = 1;
	}
	/* Live viewing has higher priority than DA job. */
	else if (live_prop_val.value.ulongVal == E_JOB_PRIORITY_LIVE_VIEWING)
	{
		/* any other live wins DA */
		result = -1;
	}
	else if (live_prop_val.value.ulongVal == E_JOB_PRIORITY_EPG_SCREENS)
	{
		stat = JOB_GetProp(p_da_job, E_DA_PROP_PRIORITY, PROP_USE_ILLEGAL, &da_prop_val);
		XERR_OK_AB(stat);

		if (da_prop_val.value.ulongVal == E_JOB_PRIORITY_DATA_ACQUISITION_HIGH_ABOVE_EPG_SCREEN)
		{
			XDEBUG_LOW_REPORT_1(0u, "Da job priority is above EPG screen %d, and live priority is EPG screen", da_prop_val.value.ulongVal);
			result = 1;
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "Da job priority is  %d, and live priority is EPG screen", da_prop_val.value.ulongVal);
			result = -1;
		}
	}


	XDEBUG_EXIT_POINT;

	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	IsMonitoredJobBoosted(_out_		XBOOL		*p_is_boosted)
/*!<
  \Description: Checks if the monitored job that holds a tuner is boosted.
  \Parameters:
      \- p_is_boosted : Indicates whether it is boosted or not.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsMonitoredJobBoosted);

    XSTATUS                 stat = X_OK;
    XSTATUS                 itr_stat = X_OK;
    XSTATUS                 view_ref_stat = X_OK;

    VIEW_REFERENCE          *p_view_ref;
    OBC                     obc;
    OBC_READ_ITERATOR       itr;

    XRCM_JOB_HANDLE         live_job;
    int                     num_returned = 0;
    XBOOL                   is_dirty = XFALSE;
    XBOOL                   is_holding = XFALSE;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
    RCM_JOB                 *p_job;

	JOB_ASSOCIATION_WITH_RESOURCE		res_association;

	/* Safe init */
	*p_is_boosted = XFALSE;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	view_ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(view_ref_stat);

	itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_AB(itr_stat);

	do {
			stat = OBC_Iterator_GetNext(itr, 1, &live_job, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
			if (num_returned == 0)
			{
				continue;
			}

			stat = JOBS_GetJobByHandle(live_job, &p_job);
			XERR_OK_AB(stat);

			/* Get monitored information. */
            stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
			XERR_OK_AB(stat);
			/* If it is a monitored job.*/
			if( (job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) != 0)
			{
				/* Check if it holds a tuner */
				/* Set data to check is the monitored job still holds a tuner. */
				res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
				res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
				res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
				res_association.num_states = 1;

				stat = JOB_IsAssociatedWithResource(p_job, &res_association,
					&is_holding, XNULL, XNULL);
				XERR_OK_AB(stat);

				/* If it holds a tuner check if it is boosted.*/
				if ( is_holding == XTRUE )
				{
                    stat = JOB_GetProp(p_job, E_LIVE_PROP_IS_BOOSTED, PROP_USE_ILLEGAL, &job_prop_val);
					XERR_OK_AB(stat);

					if ( job_prop_val.value.boolVal == XTRUE )
					{
						*p_is_boosted = XTRUE;
#ifdef RCM_TESTING
	testing_counter++;
#endif
					}
				}/* if is holding */
			}/* if is monitored. */

		}while(num_returned > 0);


		/* Clean up */
	if(itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}
	if (view_ref_stat == X_OK)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	XDEBUG_EXIT_POINT;
    return stat;

}


