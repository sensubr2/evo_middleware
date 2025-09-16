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
#include "streaming_job.h"
#include "conflict_policy.h"
#include "rcm_proj_defs.h"
#include "rcm.h"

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
#include "psc_rcm.h"
#include "rcm_if.h"
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#include "transcode_job.h"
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

#define LHS_WINS (1)
#define RHS_WINS (-1)
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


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
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
PRVFUNC XSTATUS DecoderImmCompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_out_		int						*p_comparison_result);
#endif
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

PRVFUNC	XSTATUS	IsMonitoredJobBoosted(_out_		XBOOL		*p_is_boosted);

PRVFUNC	XSTATUS	HasAssignedTuner(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_tuner);
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
PRVFUNC	XSTATUS	HasAssignedDecoder(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_decoder);
#endif

PRVFUNC XSTATUS CompareRecordingsByBookingType(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_out_		int						*p_comparison_result);
PRVFUNC XSTATUS GetBookingBitmask(
			_in_		XULONG					booking_type,
			_out_		int						*p_bitmasked_booking_type);
PRVFUNC XBOOL IsBookingTypeUserExplicit(
			_in_		RCM_JOB					*p_job);
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
PRVFUNC int CompareContentStreamingJobs(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job);
#endif
PRVFUNC	int	CompareLiveAndStreamingJobs(
								_in_	RCM_JOB			*p_live_job,
								_in_	RCM_JOB			*p_streaming_job);

PRVFUNC	int	CompareRecordingAndStreamingJobs(
								_in_	RCM_JOB			*p_recording_job,
								_in_	RCM_JOB			*p_streaming_job);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PRVFUNC int DecoderImmCompareTranscodeJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		XTRANSCODE_BOOKING_STATUS			lhs_transcode_state,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		XTRANSCODE_BOOKING_STATUS			rhs_transcode_state);
#endif

#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XBOOL CP_INTL_IsBookingTypeCSER(_in_ RCM_JOB *p_job);

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

PRVFUNC int CompareStreamingJobs(_in_		RCM_JOB		*p_lhs_job,
                        			_in_		RCM_JOB		*p_rhs_job);

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
PRVFUNC int CompareRBJobsByProperty(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC XSTATUS CP_CompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		E_CP_COMPARISON_TYPE	comparison_type,
			_out_		int						*p_comparison_result)
{
	XDEBUG_DEFINE_FUNC (CP_CompareJobs)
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
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
    	case E_CP_COMPARISON_TYPE_DECODER_IMM:
            /*compare the jobs involved in decoder imm algorithm*/
			stat = DecoderImmCompareJobs(p_lhs_job, p_rhs_job,
				p_comparison_result);
			XERR_OK_AB(stat);
			break;
#endif
		default:
			XDEBUG_ASSERT_ZERO("Unknown comparison type");
				XERR_RAISE(stat, X_ERROR); /* for non-debug versions */

		} /* switch */
	} /* if pointers are different */

	XDEBUG_EXIT_POINT;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	//XDEBUG_LOW_REPORT_5(0u, "left job 0x%lx	type = %s right job 0x%lx type = %s compare result = %d", l_handle, type2str(l_type), r_handle, type2str(r_type), *p_comparison_result);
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
    XDEBUG_DEFINE_FUNC (CP_FilterJob)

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
	XDEBUG_DEFINE_FUNC(CP_CompareJobsWithInfo)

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
	XDEBUG_DEFINE_FUNC (DiskImmCompareJobs)
	XSTATUS				stat = X_OK;

	RCM_JOB_TYPE		lhs_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_TYPE		rhs_type = E_RCM_JOB_TYPE_UNDEF;
	XRCM_JOB_HANDLE	rhs_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE	lhs_handle = XRCM_JOB_HANDLE_ILLEGAL;

	/* Result when comparing active recordings of different job types */
	int					comparing_active_result = 0;
	XBOOL 					active_SFRB_exist = XFALSE;
#ifdef ENABLE_LP64_SUPPORT
         int                                   invert_comparison_result = 1;
#else
	XLONG 				invert_comparison_result = 1;
#endif

	XDEBUG_ASSERT(p_lhs_job != XNULL);
	XDEBUG_ASSERT(p_rhs_job != XNULL);
	XDEBUG_ASSERT( (E_CP_COMPARISON_TYPE_UNDEF < comparison_type) &&
				   (comparison_type < E_CP_COMPARISON_TYPE_LAST) );
	XDEBUG_ASSERT(p_comparison_result != XNULL);

	XDEBUG_ASSERT(p_lhs_job != p_rhs_job);

	/* Safe init */
	*p_comparison_result = 0;

	/* Get job Handles  */
	stat = JOB_GetHandle (p_lhs_job, &lhs_handle);
	stat = JOB_GetHandle (p_rhs_job, &rhs_handle);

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
				XDEBUG_ASSERT_ZERO("Illegal job type");
				XERR_RAISE(stat, X_ERROR); /* For non-debug versions */

		} /* switch */
	} /* if */
	else
	{
		/* Comparing jobs of different types. Only thing interesting here
		is if one is RB and the second is a recording, then RB has lower
		priority than any recording */

		/* There is an exception,  when RB and recording is from same service then
		     Recording job is given lower  priority than RB Job.
		     So that RB jobs are not stopped when SFRB is ON which creates problem in recording*/

		if (lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
		{
			stat = PSC_RCM_ActiveSFRBExist(lhs_handle , &active_SFRB_exist);

		}

		else if(rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
		{
			stat = PSC_RCM_ActiveSFRBExist(rhs_handle , &active_SFRB_exist);
		}
#ifndef XTVSER_FEATURE_RBSTREAMING_SUPPORT
		if ( active_SFRB_exist == XTRUE)
#endif
		{
			invert_comparison_result = -1 * invert_comparison_result;
		}

		if (lhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER &&
			rhs_type == E_RCM_JOB_TYPE_RECORDING)
		{
			comparing_active_result = -1 * invert_comparison_result;
		}

		else
		{
			XDEBUG_ASSERT ( (lhs_type == E_RCM_JOB_TYPE_RECORDING) &&
							(rhs_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) );
			comparing_active_result = 1 * invert_comparison_result;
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
	XDEBUG_DEFINE_FUNC (DiskImmCompareRecordingJobs)

	XSTATUS stat;

	int res; /* Comparison result */
#ifdef XTVSER_FEATURE_RCM_OLDEST_NETWORK_EVENT_HAS_LOWER_PRIORITY
      XQUOTA_ID   quota_id = XQUOTA_ID_ILLEGAL;
#endif
    XBOOL lhs_bto = XFALSE;
    XBOOL rhs_bto = XFALSE;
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

	RCM_JOB_PROPERTY_VALUE	prop_val;

	/* Denote whether jobs are viewed
	(combination of xxx_viewed and xxx_ca_viewed) */
	XBOOL lhs_is_viewed = XFALSE;
	XBOOL rhs_is_viewed = XFALSE;

    /* PRIMARY PRIORITIES */

    /* PRIMARY PRIORITY 0 Newly introduced highest priority asset
       never to be automatically deleted*/
    /* Events are "Buy to Own" */
	stat = JOB_GetProp(p_lhs_job, E_REC_PROP_BUY_TO_OWN,
	                PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

	if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == prop_val.value.ucharVal 
        /* Checking whether the asset offerType is BTO or ISU
           so as to set the priority of these assets to 0
           (i.e. avoiding auto delete during conflict scenario)
        */
        || E_XPURCHASED_OFFER_TYPE_ISU == prop_val.value.ucharVal)
	{
	    /*LHS is "BUY_TO_OWN os ISU asset"*/
		lhs_bto= XTRUE;
	}
    prop_val.value.ucharVal = (XUCHAR)0;
    stat = JOB_GetProp(p_rhs_job, E_REC_PROP_BUY_TO_OWN,
                    PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);

    if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == prop_val.value.ucharVal 
        /* Checking whether the asset offerType is BTO or ISU
           so as to set the priority of these assets to 0
           (i.e. avoiding auto delete during conflict scenario)
        */
        || E_XPURCHASED_OFFER_TYPE_ISU == prop_val.value.ucharVal)
    {
        /*RHS is "BUY_TO_OWN or ISU asset"*/
        rhs_bto= XTRUE;
    }

    /* If both events are "BUY_TO_OWN" then return 0 ?*/
	if ((lhs_bto == XTRUE) && (rhs_bto == XTRUE) )
	{
		XDEBUG_LOW_REPORT_0(0u,"both events are \"BUY_TO_OWN\"");
        return 0;
	}
    else if (lhs_bto == XTRUE) {
		XDEBUG_LOW_REPORT_0(0u,"lhs is \"BUY_TO_OWN\" and rhs is not");
		return 1;
	}
    else if(rhs_bto == XTRUE) {
		XDEBUG_LOW_REPORT_0(0u,"rhs is \"BUY_TO_OWN\" and lhs is not");
		return -1;
	}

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


  #ifdef XTVSER_FEATURE_RCM_VIEWED_PPV_IN_LOWER_PRIORITY_GROUP

    /* PRIMARY PRIORITY 3.5*/
    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &lhs_oppv);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &rhs_oppv);
	XERR_OK_AB(stat);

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

	/* If both events are OPPV then non viewd event is higher then viewd event CQ287088*/
	if (  (lhs_oppv == XTRUE && lhs_is_viewed == XFALSE) &&
		  (!(rhs_oppv == XTRUE && rhs_is_viewed == XFALSE))  )
	{
		XDEBUG_LOW_REPORT_0(0u,"lhs is non-viewed oppv and rhs is not");
		return 1;
	}
	if (  (rhs_oppv == XTRUE && rhs_is_viewed == XFALSE) &&
		  (!(lhs_oppv == XTRUE && lhs_is_viewed == XFALSE))  )
	{
		XDEBUG_LOW_REPORT_0(0u,"rhs is non-viewed oppv and lhs is not");
		return -1;
	}

	/* We changed the list of priorities of XT-T314 of MOR to be (CQ 287088:
	3.5) non-viewed OPPV
	4) Viewed IPPV or OPPV
	5) COPY
	6) non-viewed IPPV event
	*/

	/* PRIMARY PRIORITY 4.5 */
	 /*Viewed IPPV & OPPV events */
    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &lhs_ippv);
	XERR_OK_AB(stat);
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &rhs_ippv);
	XERR_OK_AB(stat);

	lhs_ppv = CAST2BOOL(lhs_oppv || lhs_ippv);
	rhs_ppv = CAST2BOOL(rhs_oppv || rhs_ippv);


	if (  (lhs_ppv == XTRUE && lhs_is_viewed == XTRUE) &&
		  (!(rhs_ppv == XTRUE && rhs_is_viewed == XTRUE))  )
	{
		XDEBUG_LOW_REPORT_0(0u,"lhs is viewed ippv/oppv and rhs is not");
		return 1;
	}
	if (  (rhs_ppv == XTRUE && rhs_is_viewed == XTRUE) &&
		  (!(lhs_ppv == XTRUE && lhs_is_viewed == XTRUE))  )
	{
		XDEBUG_LOW_REPORT_0(0u,"rhs is viewed ippv/oppv and lhs is not");
		return -1;
	}

    /* PRIMARY PRIORITY 5 */
    /* Events set to "Copy" */
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_IS_COPY, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_COPY, BIGGER_WINS)


    /* PRIMARY PRIORITY 6 */
    /* Non-viewed IPPV events */
	/* We already checked for non-viewd OPPV in priority 3.5 and viewed IPPVs and OPPV earlier (in priority 4). */
	res = CompareBoolValues(lhs_ippv, rhs_ippv);
	if (res != 0)
	{
		XDEBUG_LOW_REPORT_1(0u,"Comparing non-viewed ippvs returns %d", res);
		return res;
	}

#else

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
		XDEBUG_LOW_REPORT_0(0u,"lhs is viewed ppv and rhs is not");
		return 1;
	}
	if (  (rhs_ppv == XTRUE && rhs_is_viewed == XTRUE) &&
		  (!(lhs_ppv == XTRUE && lhs_is_viewed == XTRUE))  )
	{
		XDEBUG_LOW_REPORT_0(0u,"rhs is viewed ppv and lhs is not");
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
		XDEBUG_LOW_REPORT_1(0u,"Comparing non-viewed ppvs returns %d", res);
		return res;
	}

#endif
#ifdef XTVSER_FEATURE_RCM_OLDEST_NETWORK_EVENT_HAS_LOWER_PRIORITY

			stat = JOB_GetAssociatedStorage(p_lhs_job, &quota_id);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_0(0u,"DOXTV Priority change ");
			XDEBUG_LOW_REPORT_1(0u,"quota_id is %d", quota_id);

#ifdef XTVSER_FEATURE_CSER_ENABLE
            stat = JOB_GetProp(p_lhs_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
            XERR_OK_AB(stat);

            /*check if cser booking set*/
            if((quota_id == XQUOTA_ID_NETWORK) || (prop_val.value.ulongVal == F_XBOOKING_TYPE_CSER))
#else
			if(quota_id == XQUOTA_ID_NETWORK)
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
			{
				XDEBUG_LOW_REPORT_0(0u,"Netwok Quota priority rules being used ");
				/* Only start time needs to be compared as there is only Single Tuner for DOXTV */
				stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME, &res);
				XERR_OK_AB(stat);

				/*return the old event */
			    CHECK_RES(res, E_REC_PROP_START_TIME, BIGGER_WINS)
			    
                /* SECONDARY PRIORITY 2 */
                /* Longer Events */
                stat = CompareJobsByProp(p_lhs_job, p_rhs_job, E_REC_PROP_DURATION_REAL, &res);
                XERR_OK_AB(stat);
                CHECK_RES(res, E_REC_PROP_DURATION_REAL, BIGGER_WINS)
                
                /* logical channel number */
                XDEBUG_LOW_REPORT_0(0u,"Logical Channel number");
                stat = CompareJobsByProp(p_lhs_job, p_rhs_job,
                    E_REC_PROP_LOGICAL_CHAN, &res);
                XERR_OK_AB(stat);
                CHECK_RES(res, E_REC_PROP_LOGICAL_CHAN, BIGGER_WINS)
                
                stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
                XERR_OK_AB(stat);
                XDEBUG_ASSERT(res != 0);
                return res;
			}
			else
			{

				/* PRIMARY PRIORITY 7 */
				   /* Non-viewed events */
				   if (lhs_is_viewed && !rhs_is_viewed)
				   {
					   XDEBUG_LOW_REPORT_0(0u,"lhs is non viewed, rhs is viewed");
					   return -1;
				   }
				   if (rhs_is_viewed && !lhs_is_viewed)
				   {
					   XDEBUG_LOW_REPORT_0(0u,"rhs is non viewed, lhs is viewed");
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
				   XDEBUG_LOW_REPORT_0(0u,"Logical Channel number");
				   stat = CompareJobsByProp(p_lhs_job, p_rhs_job,
					   E_REC_PROP_LOGICAL_CHAN, &res);
				   XERR_OK_AB(stat);
				   CHECK_RES(res, E_REC_PROP_LOGICAL_CHAN, BIGGER_WINS)

				   stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
				   XERR_OK_AB(stat);
				   XDEBUG_ASSERT(res != 0);
				   return res;
			}
#else

    /* PRIMARY PRIORITY 7 */
    /* Non-viewed events */
	if (lhs_is_viewed && !rhs_is_viewed)
	{
		XDEBUG_LOW_REPORT_0(0u,"lhs is non viewed, rhs is viewed");
		return -1;
	}
	if (rhs_is_viewed && !lhs_is_viewed)
	{
		XDEBUG_LOW_REPORT_0(0u,"rhs is non viewed, lhs is viewed");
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
	XDEBUG_LOW_REPORT_0(0u,"Logical Channel number");
	stat = CompareJobsByProp(p_lhs_job, p_rhs_job,
		E_REC_PROP_LOGICAL_CHAN, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_LOGICAL_CHAN, BIGGER_WINS)

	stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);
	return res;
#endif
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_0(0u,"Some error occured\n");
	return 0;
}

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
PRVFUNC int CompareRBJobsByProperty(
			_in_		RCM_JOB				*p_lhs_job,
			_in_		RCM_JOB				*p_rhs_job)
/*!<
  \Description: Compares between two RB jobs based on Property(Forground or Creation Order).
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
  \Returns: See CP_CompareJobs regarding return value
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CompareRBJobsbyProperty)

    XSTATUS     stat = X_OK;
    int res = 0; /* Comparison result */
    XBOOL lhs_is_forground = XFALSE;
    XBOOL rhs_is_forground = XFALSE;
    XULONG lhs_user_priority = 0;
    XULONG rhs_user_priority = 0;
    RCM_JOB_PROPERTY_VALUE prop_val;

    stat = JOB_GetPropBool(p_lhs_job, E_RB_PROP_IS_FOREGROUND, PROP_USE_ILLEGAL, &lhs_is_forground);
    XERR_OK_AB(stat);

    stat = JOB_GetProp(p_lhs_job, E_RB_PROP_USER_PRIORITY, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    lhs_user_priority = prop_val.value.ulongVal;

    stat = JOB_GetPropBool(p_rhs_job, E_RB_PROP_IS_FOREGROUND, PROP_USE_ILLEGAL, &rhs_is_forground);
    XERR_OK_AB(stat);

    stat = JOB_GetProp(p_rhs_job, E_RB_PROP_USER_PRIORITY, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    rhs_user_priority = prop_val.value.ulongVal;

    res = CompareBoolValues (lhs_is_forground, rhs_is_forground);

    if((res == 0) && ((lhs_is_forground == XFALSE) && (rhs_is_forground == XFALSE)))
    {
        res = (lhs_user_priority > rhs_user_priority) ? 1: -1;
    }

    XDEBUG_EXIT_POINT;
    return res;
}
#endif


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
	XDEBUG_DEFINE_FUNC(CompareRbJobs)

    XSTATUS     stat = X_OK;
    int         res = 0; /* Comparison result */
#ifndef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
    XLOCATOR    rb_locator;

	/* Decodes ids */
    XULONG      lhs_decoder_id = 0;
    XULONG      rhs_decoder_id = 0;
#endif

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
    res = CompareRBJobsByProperty(p_lhs_job, p_rhs_job);
#else
 
	stat = JOB_GetAssociatedDisplay(p_lhs_job, &rb_locator);
	XERR_OK_AB(stat);
	stat = RCM_DEST_LOCATOR_ReadDestination(&rb_locator, &lhs_decoder_id);
	XERR_OK_AB(stat);

	stat = JOB_GetAssociatedDisplay(p_rhs_job, &rb_locator);
	XERR_OK_AB(stat);
	stat = RCM_DEST_LOCATOR_ReadDestination(&rb_locator, &rhs_decoder_id);
	XERR_OK_AB(stat);

	res = CompareNumberValues (lhs_decoder_id, rhs_decoder_id);
	CHECK_RES(res, ASSOCIATED_DISPLAY, BIGGER_WINS)

	stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);
#endif

	XDEBUG_EXIT_POINT;
	return res;
}

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
/*---------------------------------------------------------------------------*/
PRVFUNC int CompareContentStreamingJobs(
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
	XDEBUG_DEFINE_FUNC(CompareContentStreamingJobs)
        XSTATUS stat = X_OK;

        int res = 0; /* comparison result */

        XBOOL   lhs_has_assigned_decoder = XFALSE;
        XBOOL   rhs_has_assigned_decoder = XFALSE;

        stat =  HasAssignedDecoder(p_lhs_job,&lhs_has_assigned_decoder);
        XERR_OK_AB(stat);

        stat =  HasAssignedDecoder(p_rhs_job,&rhs_has_assigned_decoder);
        XERR_OK_AB(stat);

        res = CompareBoolValues(
            (lhs_has_assigned_decoder == XTRUE),
            (rhs_has_assigned_decoder == XTRUE) );

        if (res != 0)
           return res;

        XDEBUG_EXIT_POINT;
        return res;
}
#endif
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
	XDEBUG_DEFINE_FUNC(CompareLiveJobs)

	XSTATUS								stat = X_OK;
	RCM_JOB_PROPERTY_VALUE				job_prop_val;
	XULONG								l_creation;
	XULONG								r_creation;
	int									result = 0;
#ifdef XTVSER_FEATURE_FCZ
	E_RCM_LIVEJOB_TYPE					lhs_live_job_subtype = E_RCM_LIVEJOB_TYPE_UNDEF;
	E_RCM_LIVEJOB_TYPE					rhs_live_job_subtype = E_RCM_LIVEJOB_TYPE_UNDEF;
#endif

	/* Check if the jobs have deferred strategy */

	/* get creation time of l_job */
    stat = JOB_GetProp(p_lhs_job, E_LIVE_PROP_CREATION_TIME, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	l_creation = job_prop_val.value.ulongVal;

	/* get creation time of r_job */
    stat = JOB_GetProp(p_rhs_job, E_LIVE_PROP_CREATION_TIME, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	r_creation = job_prop_val.value.ulongVal;

#ifndef XTVSER_FEATURE_FCZ
	result = l_creation - r_creation;
#else

	stat = JOB_GetProp(p_lhs_job, E_LIVE_PROP_LIVE_SUBTYPE, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	lhs_live_job_subtype = job_prop_val.value.ulongVal;

	stat = JOB_GetProp(p_rhs_job, E_LIVE_PROP_LIVE_SUBTYPE, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	rhs_live_job_subtype = job_prop_val.value.ulongVal;

	XDEBUG_LOW_REPORT_2(0u,"LHS Live Job Type = %d RHS Live Job Type = %d",lhs_live_job_subtype, rhs_live_job_subtype);

	switch (lhs_live_job_subtype){
		case E_RCM_LIVEJOB_TYPE_MAIN:
			switch (rhs_live_job_subtype){

				case E_RCM_LIVEJOB_TYPE_MAIN:
					result = l_creation - r_creation;
					break;

				case E_RCM_LIVEJOB_TYPE_PIP:
				case E_RCM_LIVEJOB_TYPE_FCZ:
					result = 1;
					break;

				default:
					XDEBUG_LOW_REPORT_0(0u,"Invalid RHS Live Job Type");
					break;
				}
			break;
		case E_RCM_LIVEJOB_TYPE_PIP:
			switch (rhs_live_job_subtype){

				case E_RCM_LIVEJOB_TYPE_MAIN:
					result = -1;
					break;

				case E_RCM_LIVEJOB_TYPE_PIP:
					result = l_creation - r_creation;
					break;

				case E_RCM_LIVEJOB_TYPE_FCZ:
					result = 1;
					break;

				default:
					XDEBUG_LOW_REPORT_0(0u,"Invalid RHS Live Job Type");
					break;
				}
			break;
		case E_RCM_LIVEJOB_TYPE_FCZ:
			switch (rhs_live_job_subtype){

				case E_RCM_LIVEJOB_TYPE_MAIN:
				case E_RCM_LIVEJOB_TYPE_PIP:
					result = -1;
					break;

				case E_RCM_LIVEJOB_TYPE_FCZ:
					result = l_creation - r_creation;
					break;
				default:
					XDEBUG_LOW_REPORT_0(0u,"Invalid RHS Live Job Type");
					break;
				}
			break;
		default:
			XDEBUG_LOW_REPORT_0(0u,"Invalid LHS Live Job Type");
			break;
		}
#endif

	XDEBUG_EXIT_POINT;

	return result;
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
	/* XDEBUG_DEFINE_FUNC (CompareBoolValues) */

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
	XDEBUG_DEFINE_FUNC (TunerImmCompareJobs)

	XSTATUS 			stat = X_OK;

	RCM_JOB_TYPE		lhs_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_TYPE		rhs_type = E_RCM_JOB_TYPE_UNDEF;


	XDEBUG_ASSERT(p_lhs_job != p_rhs_job);

	/* Get jobs types */
	stat = JOB_GetType(p_lhs_job, &lhs_type);
	XERR_OK_AB(stat);
	stat = JOB_GetType(p_rhs_job, &rhs_type);
	XERR_OK_AB(stat);

   /* Comparing jobs of different types. The rules for comparing
	live job and recording job is defined in XT-T314 document.*/

   switch(lhs_type)
   {
	  case E_RCM_JOB_TYPE_LIVE:
	  {
		 switch(rhs_type)
		 {
			case E_RCM_JOB_TYPE_LIVE:
			{
			   *p_comparison_result = CompareLiveJobs(p_lhs_job, p_rhs_job);
			}
			break;

			case E_RCM_JOB_TYPE_RECORDING:
			{
			   *p_comparison_result = CompareLiveAndRecordingJobs(p_lhs_job, p_rhs_job);
			}
			break;

#if defined (XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_RBSTREAMING_SUPPORT)
			case E_RCM_JOB_TYPE_STREAMING:
			{
			   *p_comparison_result = CompareLiveAndStreamingJobs(p_lhs_job, p_rhs_job);
			}
			break;
#endif

			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			{
			   *p_comparison_result = 1;
			}
			break;

			default:
			   /* Unknown job type */
			   XDEBUG_ASSERT_ZERO("Illegal job type");
			   XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
		 }
	  }
	  break;

	  case E_RCM_JOB_TYPE_RECORDING:
	  {
		 switch(rhs_type)
		 {
			case E_RCM_JOB_TYPE_LIVE:
			{
			   *p_comparison_result = CompareLiveAndRecordingJobs(p_rhs_job, p_lhs_job);
			   /* since we turned around the order of variables, need to turn also the return value */
			   *p_comparison_result *= (-1);
			}
			break;

			case E_RCM_JOB_TYPE_RECORDING:
			{
			   /* The recording state of both jobs */
			   RCM_JOB_PROPERTY_VALUE  lhs_prop_val;
			   RCM_JOB_PROPERTY_VALUE  rhs_prop_val;

			   /* Get job recording states */
			   stat = JOB_GetProp(p_lhs_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &lhs_prop_val);
			   XERR_OK_AB(stat);
			   stat = JOB_GetProp(p_rhs_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rhs_prop_val);
			   XERR_OK_AB(stat);
			   *p_comparison_result = TunerImmCompareRecJobs(p_lhs_job,
				  lhs_prop_val.value.ucharVal,
				  p_rhs_job,
				  rhs_prop_val.value.ucharVal);
			}
			break;

#if defined (XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_RBSTREAMING_SUPPORT)
			case E_RCM_JOB_TYPE_STREAMING:
			{
			   *p_comparison_result = CompareRecordingAndStreamingJobs(p_lhs_job, p_rhs_job);
			}
			break;
#endif
			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			{
			   *p_comparison_result = CompareRBAndRecordingJobs(p_rhs_job, p_lhs_job);
			   /* since we turned around the order of variables, need to turn also the return value */
			   *p_comparison_result *= (-1);
			}
			break;

			default:
			   /* Unknown job type */
			   XDEBUG_ASSERT_ZERO("Illegal job type");
			   XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
		 }
	  }
	  break;

#if defined (XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_RBSTREAMING_SUPPORT)

	  case E_RCM_JOB_TYPE_STREAMING:
	  {
		 switch(rhs_type)
		 {
			case E_RCM_JOB_TYPE_LIVE:
			{
			   *p_comparison_result = CompareLiveAndStreamingJobs(p_rhs_job, p_lhs_job);
			   *p_comparison_result *= (-1);
			}
			break;

			case E_RCM_JOB_TYPE_RECORDING:
			{
			   *p_comparison_result = CompareRecordingAndStreamingJobs(p_rhs_job, p_lhs_job);
			   *p_comparison_result *= (-1);
			}
			break;

			case E_RCM_JOB_TYPE_STREAMING:
			{
			   *p_comparison_result = CompareStreamingJobs (p_lhs_job, p_rhs_job);
			}
			break;

			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			{
			   *p_comparison_result = 1;
			}
			break;

			default:
			   /* Unknown job type */
			   XDEBUG_ASSERT_ZERO("Illegal job type");
			   XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
		 }
	  }
	  break;
#endif

	  case E_RCM_JOB_TYPE_REVIEW_BUFFER:
	  {
		 switch(rhs_type)
		 {
#if defined (XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_RBSTREAMING_SUPPORT)
			case E_RCM_JOB_TYPE_STREAMING:
#endif
			case E_RCM_JOB_TYPE_LIVE:
			{
			   *p_comparison_result = -1;
			}
			break;

			case E_RCM_JOB_TYPE_RECORDING:
			{
			   *p_comparison_result = CompareRBAndRecordingJobs(p_lhs_job, p_rhs_job);
			}
			break;

			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			{
			   /* Comparing two RBs.
			   Lowest Priority is according to RB handle */
			   *p_comparison_result = CompareRbJobs(p_lhs_job, p_rhs_job);
			}
			break;

			default:
			   /* Unknown job type */
			   XDEBUG_ASSERT_ZERO("Illegal job type");
			   XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
		 }
	  }
	  break;

		default:
			/* Unknown job type */
			XDEBUG_ASSERT_ZERO("Illegal job type");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
   }

   XDEBUG_EXIT_POINT;

   return stat;
}


#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DecoderImmCompareJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_out_		int						*p_comparison_result)
/*!<
  \Description: Compare between two jobs according to Decoder Immediate priority
  rules. Assumes different job pointers.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
      \- p_comparison_result : Result of comparison. See CP_CompareJobs.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (DecoderImmCompareJobs)

	XSTATUS				stat = X_OK;

	RCM_JOB_TYPE		lhs_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_TYPE		rhs_type = E_RCM_JOB_TYPE_UNDEF;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	/* The recording state of both jobs */
	RCM_JOB_PROPERTY_VALUE	lhs_prop_val;
	RCM_JOB_PROPERTY_VALUE	rhs_prop_val;
#endif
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
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		case E_RCM_JOB_TYPE_TRANSCODE:
			/* Get job transcode states */
			stat = JOB_GetProp(p_lhs_job, E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS, PROP_USE_ILLEGAL, &lhs_prop_val);
			XERR_OK_AB(stat);
			stat = JOB_GetProp(p_rhs_job, E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS, PROP_USE_ILLEGAL, &rhs_prop_val);
			XERR_OK_AB(stat);
            /*compare transcode jobs*/
			*p_comparison_result = DecoderImmCompareTranscodeJobs(p_lhs_job,
				lhs_prop_val.value.ushortVal,
				p_rhs_job,
				rhs_prop_val.value.ushortVal);
			break;
#endif
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
		case E_RCM_JOB_TYPE_CONTENT_STREAM:
			*p_comparison_result = CompareContentStreamingJobs(p_lhs_job, p_rhs_job);
				break;
        case E_RCM_JOB_TYPE_STREAMING:
			*p_comparison_result = CompareStreamingJobs(p_lhs_job, p_rhs_job);
				break;
#endif

			default:
				/* Unknown job type */
				XDEBUG_ASSERT_ZERO("Illegal job type");
				XERR_RAISE(stat, X_ERROR); /* For non-debug versions */

		} /* switch */
	} /* if */
	else if(((lhs_type == E_RCM_JOB_TYPE_CONTENT_STREAM)||(lhs_type==E_RCM_JOB_TYPE_STREAMING)) &&
            (rhs_type == E_RCM_JOB_TYPE_TRANSCODE))
        	{   /*content streaming is highest priority, there are no other rules as of now to compare
            		except job type*/
            		*p_comparison_result = 1;
		}
        else if (lhs_type == E_RCM_JOB_TYPE_TRANSCODE &&
            ((rhs_type == E_RCM_JOB_TYPE_CONTENT_STREAM)||(rhs_type==E_RCM_JOB_TYPE_STREAMING)))
		{
            /* content streaming job is highest priority, since thery are in the reverse order
            return -1*/
            		*p_comparison_result = -1;
        	}
	XDEBUG_EXIT_POINT;
	return stat;
}
#endif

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
	XDEBUG_DEFINE_FUNC(HasTuner)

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

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	HasAssignedDecoder(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_decoder)
/*!<
  \Description: Checks if the job has decoder in ASSIGNED STATE
  \Parameters:
      \- p_job : The given job.
	  \- p_has_decoder : True if the jog logically holds decoder.
  \Returns: X_OK when no problem occurs, otherwise X_ERROR;
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HasAssignedDecoder)

	XSTATUS								stat = X_OK;
	JOB_ASSOCIATION_WITH_RESOURCE		res_association;

	/* Safe init */
	*p_has_decoder = XFALSE;

	res_association.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
	res_association.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;
	res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	res_association.num_states = 1;


	stat = JOB_IsAssociatedWithResource(p_job, &res_association,
					p_has_decoder, XNULL, XNULL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}
#endif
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

		returns 1 if LHS greater
		returns -1 if RHS greater
		returns 0 if BOTH are equal
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (TunerImmCompareRecJobs)

	XSTATUS stat = X_OK;

	int res = 0; /* comparison result */

    XBOOL   is_boosted = XFALSE;
    XBOOL   lhs_isPvod = XFALSE;
    XBOOL   rhs_isPvod = XFALSE;

    XBOOL   lhs_has_assigned_tuner = XFALSE;
    XBOOL   rhs_has_assigned_tuner = XFALSE;

	XBOOL	lhs_is_user_explicit = XFALSE;
	XBOOL	rhs_is_user_explicit = XFALSE;
	RCM_JOB_PROPERTY_VALUE	prop_val;

	XRCM_JOB_HANDLE	l_job_handle;
	XRCM_JOB_HANDLE	r_job_handle;

/*For fixing SFRB failure in KBW project, if both events are SFRB then the later event has higer priority*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_JOB_INFO	l_job_info;
	RCM_JOB_INFO	r_job_info;
#endif

    JOB_GetHandle(p_lhs_job, &l_job_handle);
    JOB_GetHandle(p_rhs_job, &r_job_handle);

    /*For fixing SFRB failure in KBW project, if both events are SFRB then the later event has higer priority*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	JOBS_GetJobInfo(l_job_handle, &l_job_info);
	JOBS_GetJobInfo(r_job_handle, &r_job_info);
#endif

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
	res = CompareBoolValues((lhs_record_state == E_RECORD_STATE_BODY),
		(rhs_record_state == E_RECORD_STATE_BODY));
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

	res = CompareBoolValues((lhs_record_state == E_RECORD_STATE_EGT), (rhs_record_state == E_RECORD_STATE_EGT ));
	if (res != 0)
		return res;

	res = CompareBoolValues((lhs_record_state == E_RECORD_STATE_SGT), (rhs_record_state == E_RECORD_STATE_SGT ));
	if (res != 0)
		return res;


	/* PRIMARY PRIORITY 4 */
	/* EPG screens.
	Checked elsewhere */

	/* PRIMARY PRIORITY 5 */
	/* Pre-tuning to an event booked for recording */

	res = CompareBoolValues((lhs_record_state == E_RECORD_STATE_PRE_TUNE),
		(rhs_record_state == E_RECORD_STATE_PRE_TUNE));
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
			(lhs_has_assigned_tuner == XTRUE),
			(rhs_has_assigned_tuner == XTRUE) );

		CHECK_RES(res, E_REC_PROP_EVENT_STATUS, BIGGER_WINS)

	}

	/* XPUSH < user explicit recording */
	stat = CompareRecordingsByBookingType(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, REC_PROP_BOOKING_TYPE, BIGGER_WINS /* Keep sign */);

	lhs_is_user_explicit = IsBookingTypeUserExplicit(p_lhs_job);
	rhs_is_user_explicit = IsBookingTypeUserExplicit(p_rhs_job);
	/* XDEBUG_ASSERT(lhs_is_user_explicit == rhs_is_user_explicit);*/

	/* MOR requirement for push events is that RCM should check which event booked
	first before checking other secondary priorities */
	if ( (XTRUE != lhs_is_user_explicit) && (lhs_isPvod == XTRUE) )
	{
        /* If both are BDL recordings on same service, give priority to earlier events
         * since we want earlier one to record first and then the later one */
        if (RECORDING_JOB_IsBDL(p_lhs_job) && RECORDING_JOB_IsBDL(p_rhs_job))
        {
            XBOOL is_same_service = XFALSE;

            stat = JOBS_IsSameService(l_job_handle, r_job_handle, &is_same_service);
            XDEBUG_ASSERT(stat == X_OK);

            if (is_same_service == XTRUE)
            {
                /* Events that started earlier. (earlier ==> higher priority) */
                XDEBUG_HIGH_REPORT_0(0u, "comparing E_REC_PROP_START_TIME for BDLs on same service - SMALLER_WINS");
                stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME, &res);
                XERR_OK_AB(stat);
                CHECK_RES(res, E_REC_PROP_START_TIME, SMALLER_WINS)
                /* This should be a tie breaker since both jobs are on same service */
                XDEBUG_ASSERT(res != 0);
            }
        }

		/* Both lhs and rhs should be push recordings, i.e. not user explicit.
		Compare by program id. Booked last has higher priority */
		stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_PROG_ID, &res);
		XERR_OK_AB(stat);
		/* This should be a tie breaker. We already checked that jobs are different */
		XDEBUG_ASSERT(res != 0);
		CHECK_RES(res, E_REC_PROP_PROG_ID, BIGGER_WINS /* keep sign */)
	}

	/* Push recordings were resolved. From here on we're dealing with user explicit bookings */

	/* PPV Events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_OPPV,
		 &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_OPPV, BIGGER_WINS)
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_IPPV,
		 &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_IPPV, BIGGER_WINS)

	/* Events set to "Keep" */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_KEEP, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_KEEP, BIGGER_WINS)

	/* For fixing SFRB failure in KBW project, if both events are SFRB then the later event has higer priority */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
          XDEBUG_HIGH_REPORT_4(0u,"Both recordings 0x%x prog id % d and 0x%x prog id %d are SFRB",l_job_handle, l_job_info.specific_info.recording_info.prog_id, r_job_handle, r_job_info.specific_info.recording_info.prog_id);
#endif
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_SFRB, &res);
	XERR_OK_AB(stat);
	/* if boh events are SFRB the compare result is 0 */
	if(res==0)
	{
		stat = JOB_GetProp(p_lhs_job, E_REC_PROP_IS_SFRB, PROP_USE_ILLEGAL, &prop_val);
		if(prop_val.value.boolVal ==  XTRUE)
		{
		stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME, &res);
		CHECK_RES(res, E_REC_PROP_START_TIME, BIGGER_WINS)
		}
	}

	/* Events that started earlier. (earlier ==> higher priority) */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_START_TIME, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_START_TIME, SMALLER_WINS)

    /* Longer events. (longer ==> higher priority) */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_DURATION, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_DURATION, BIGGER_WINS)

    /* Events booked earlier have higher priority */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_PROG_ID, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_PROG_ID, SMALLER_WINS)

	/* Tie breaker */
	stat = TieBreaker(p_lhs_job, p_rhs_job, &res);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(res != 0);

	XDEBUG_EXIT_POINT;
	return res;
}


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*---------------------------------------------------------------------------*/
PRVFUNC int DecoderImmCompareTranscodeJobs(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		XTRANSCODE_BOOKING_STATUS			lhs_transcode_state,
			_in_		RCM_JOB					*p_rhs_job,
			_in_		XTRANSCODE_BOOKING_STATUS			rhs_transcode_state)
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
	XDEBUG_DEFINE_FUNC (DecoderImmCompareTranscodeJobs)

	XSTATUS stat = X_OK;

	int res = 0; /* comparison result */

    XBOOL   lhs_has_assigned_decoder = XFALSE;
    XBOOL   rhs_has_assigned_decoder = XFALSE;


    /* transcoding wins the non transcoding */
	res = CompareBoolValues((lhs_transcode_state == E_XTRANSCODE_BOOKING_STATUS_TRANSCODING),
		(rhs_transcode_state == E_XTRANSCODE_BOOKING_STATUS_TRANSCODING));
	if (res != 0)
		return res;

	res = CompareBoolValues((lhs_transcode_state > E_XTRANSCODE_BOOKING_STATUS_TRANSCODING),
		(rhs_transcode_state > E_XTRANSCODE_BOOKING_STATUS_TRANSCODING));
	if (res != 0)
		return (res * -1);/*since the states above E_XTRANSCODE_BOOKING_STATUS_TRANSCODING do not require decoder, reverse the order to deprioritize*/


/*if both are in transcoding state then cross check with decoder assignment*/
    stat =  HasAssignedDecoder(p_lhs_job,&lhs_has_assigned_decoder);
    XERR_OK_AB(stat);

    stat =  HasAssignedDecoder(p_rhs_job,&rhs_has_assigned_decoder);
    XERR_OK_AB(stat);
    /*job with decoder assigned wins*/
    res = CompareBoolValues(
        (lhs_has_assigned_decoder == XTRUE),
        (rhs_has_assigned_decoder == XTRUE) );

        if(res==0)
        {
            stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_TRANSCODE_JOB_PROP_MSP_LIST_POSITION, &res);
	        XERR_OK_AB(stat);
	        CHECK_RES(res, E_TRANSCODE_JOB_PROP_MSP_LIST_POSITION, SMALLER_WINS)
        }

	XDEBUG_EXIT_POINT;
	return res;
}
#endif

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
    XDEBUG_DEFINE_FUNC (TunerBookCompare)

	XDEBUG_ASSERT(p_lhs_job != XNULL);
	XDEBUG_ASSERT(p_rhs_job != XNULL);
	XDEBUG_ASSERT( (E_CP_COMPARISON_TYPE_UNDEF < comparison_type) &&
				   (comparison_type < E_CP_COMPARISON_TYPE_LAST) );
	XDEBUG_ASSERT(p_comparison_result != XNULL);

    XDEBUG_ASSERT (p_lhs_job != p_rhs_job );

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
    XDEBUG_DEFINE_FUNC (SecondaryPriorityComparison)

    XSTATUS     stat = X_OK;
    int                 res = 0;

    /* PRIORITY 1 - Events set to 'Keep' */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job,
		E_REC_PROP_IS_KEEP, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_KEEP, BIGGER_WINS)


    /* PRIORITY 2 - PPV events */
	stat = CompareJobsByProp (p_lhs_job, p_rhs_job, E_REC_PROP_IS_OPPV, &res);
	XERR_OK_AB(stat);
	CHECK_RES(res, E_REC_PROP_IS_OPPV, BIGGER_WINS)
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
    XDEBUG_DEFINE_FUNC (TunerBookCompareByTime)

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
    XDEBUG_DEFINE_FUNC (TunerBookFilter)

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
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE	job_handle;

    stat = JOB_GetHandle(p_job, &job_handle);

#endif

	XDEBUG_ASSERT(p_job != XNULL);

    if ( p_data == XNULL ) {
        return XFALSE;
    }

    p_buildData = (BOOK_CONF_BUILD_DATA*)p_data;

	/* Check that the job is in the conflict time scale */
    stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);

    startTime = prop_val.value.ulongVal;

    stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);

    endTime = startTime + MSEC_DURATION_TO_SEC(prop_val.value.ulongVal);

    XDEBUG_LOW_REPORT_2(0u,"conflict start time %d, end time %d \n", p_buildData->time_scale.startTime, p_buildData->time_scale.endTime);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    XDEBUG_LOW_REPORT_3(0u,"Job 0x%lx start time %d, end time %d\n", job_handle, startTime, endTime);
#endif
    if ( ! (startTime < p_buildData->time_scale.endTime && endTime > p_buildData->time_scale.startTime) ) {
        /* the event does not overlap with the booking initiating job */
        return XFALSE;
    }

    /* Get job type */
	stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    if ( job_type != E_RCM_JOB_TYPE_RECORDING ) {
        return XFALSE;
    }

    /* filter out recordings which are not visible to viewer such as pVOD */
    stat = JOB_GetProp(p_job, E_REC_PROP_PLANNER_FLAGS, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);

    if ( ! (prop_val.value.ulongVal & F_XPLANNER_FLAGS_PLANNER) )
	 {
#ifdef XTVSER_FEATURE_CSER_ENABLE
		if((prop_val.value.ulongVal & F_XPLANNER_FLAGS_CSER) == 0)
		{
        return XFALSE;
    }
#else
		return XFALSE;
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
    }

    /* filter out recordings which were cancelled */
    if ( p_buildData->isCancelled == XTRUE ) {
        return XFALSE;
    }
#ifdef XTVSER_FEATURE_CSER_ENABLE
	stat = JOB_GetProp(p_job, E_REC_PROP_IS_STOP_MANUAL_RECORDING_PT, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

	if(prop_val.value.boolVal == XTRUE)
	{
		return XFALSE;
	}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
    prop_val.value.ulongVal = 0;
	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);
#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
    if((prop_val.value.ulongVal & F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED) == F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED)
    {
       return XFALSE;
    }
#endif
#ifdef XTVSER_FEATURE_CSER_ENABLE

	/*check if cser booking set*/
	if(prop_val.value.ulongVal == F_XBOOKING_TYPE_CSER)
	{
		return XFALSE;
	}
#endif
#endif /*XTVSER_FEATURE_CSER_ENABLE || XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING*/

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

    /* filter out dummmy RBs and reminders */
    if ( (rec_strategy == E_REC_JOB_STRATEGY_RB_DUMMY) ||
         (rec_strategy == E_REC_JOB_STRATEGY_REMINDER) ||
		 (rec_strategy == E_REC_JOB_STRATEGY_INVISIBLE) )
	{
		return XFALSE;
	}

    /* filter out stored recordings */
    stat = JOB_GetProp(p_job, E_REC_PROP_IS_STORED, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    if ( prop_val.value.boolVal == XTRUE ) {
#ifdef XTVSER_FFEATURE_ADD_STORED_EVENT_IN_BOOKING_CONFLICT
        stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_BOOKING_STATUS, PROP_USE_ILLEGAL, &prop_val);
        XERR_OK_AB(stat);
        /*Series events stopped with partial content (i.e. STORED), booked again and waiting for tuner should participate in booking conflict. */
        if( (prop_val.value.ulongVal != E_XRECORD_BOOKING_STATUS_TO_RECORD) &&
	    (prop_val.value.ulongVal != E_XRECORD_BOOKING_STATUS_STARTING_RECORD) )
#endif
        {
            return XFALSE;
        }
    }

    /* filter out failed events */
	/* Eitan - these events are not considered as stored events under current
	implementation, therefore they are filtered separately */
    stat = JOB_GetProp(p_job, E_REC_PROP_EVENT_STATUS, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);
    if ( prop_val.value.ulongVal == E_XEVENT_STAT_FAILED_RECORDING ) {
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
    XDEBUG_DEFINE_FUNC (BookResolveSuggestionFilter)

    BOOK_RESOLVE_DATA       *p_resloveData;
	XBOOL					result = XFALSE;

	XDEBUG_ASSERT(p_job != XNULL);
	XDEBUG_ASSERT(p_data != XNULL);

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
    XDEBUG_DEFINE_FUNC (ReminderBookFilter)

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

		XDEBUG_LOW_REPORT_2(0u,"conflict start time %d, end time %d \n", p_buildData->time_scale.startTime, p_buildData->time_scale.endTime);
		XDEBUG_LOW_REPORT_2(0u,"Job start time %d, end time %d\n", startTime, endTime);

		is_overlapping = (
			(startTime < p_buildData->time_scale.endTime) &&
			(endTime > p_buildData->time_scale.startTime) );

		is_same_start_time = (startTime == p_buildData->time_scale.startTime);

	} /* if ---> filtered job is a recording job */

	return (
			(is_reminder == XTRUE) &&
            (is_temp == XFALSE) &&
			(is_same_event == XFALSE) &&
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
	XDEBUG_DEFINE_FUNC(CompareJobsByProp)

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
		}
		break; /* case DURATION block */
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
	XDEBUG_DEFINE_FUNC(TieBreaker)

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
		XDEBUG_LOW_REPORT_1(0u,"pointer %d is illegal job handle", p_lhs_job);
		XDEBUG_ASSERT_ZERO("Cannot get handle from job");
		XERR_RAISE(stat, X_ERROR); /* For non debug versions */
	}

    stat = JOB_GetHandle(p_rhs_job, &rhs_job_handle);
	if (rhs_job_handle == XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_LOW_REPORT_1(0u," pointer %d is illegal job handle", lhs_job_handle);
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
	XDEBUG_DEFINE_FUNC(IsScehduleInfoAvailable)
	XSTATUS stat = X_OK;



	XBOOL is_conflict_info_available = XFALSE;
	XBOOL is_schedule_info_available = XFALSE;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	RCM_JOB_TYPE			job_type = E_RCM_JOB_TYPE_UNDEF;

	stat = JOB_GetType (p_rec_job, &job_type);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	*p_is_sched_info_available = XFALSE;

	stat = JOB_GetPropBool(p_rec_job, E_REC_PROP_CONFLICT_INFO_AVAILABLE, PROP_USE_ILLEGAL, &is_conflict_info_available);
	XERR_OK_AB(stat);

	stat = JOB_GetPropBool(p_rec_job, E_REC_PROP_SCHEDULE_INFO_AVAILABLE, PROP_USE_ILLEGAL, &is_schedule_info_available);
	XERR_OK_AB(stat);

	*p_is_sched_info_available = is_conflict_info_available || is_schedule_info_available;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XRCM_JOB_HANDLE job_handle;
		if (*p_is_sched_info_available == XFALSE)
		{
			stat = JOB_GetHandle (p_rec_job, &job_handle);
			XERR_OK_AB(stat);
			XDEBUG_WARNING_1(0u,"Schedule info not available for job 0x%lx", job_handle);
		}
	}
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC	int	CompareLiveAndStreamingJobs(
								_in_	RCM_JOB			*p_live_job,
								_in_	RCM_JOB			*p_streaming_job)
{
	XSTATUS  stat = X_OK;
   XULONG   streaming_type;

	XDEBUG_DEFINE_FUNC(CompareLiveAndStreamingJobs)

   stat = RCM_FW_UTIL_GetUI32Property (p_streaming_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &streaming_type);
   XERR_OK_AB(stat);

   if(streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE ||
      streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
   {
      return -1;
   }
   else
   {
      return 1;
   }

	XDEBUG_EXIT_POINT;
	return 0;
}

PRVFUNC	int	CompareRecordingAndStreamingJobs(
								_in_	RCM_JOB			*p_recording_job,
								_in_	RCM_JOB			*p_streaming_job)
{
   XSTATUS  stat = X_OK;
   XULONG   streaming_type;

   XDEBUG_DEFINE_FUNC(CompareRecordingAndStreamingJobs)

   stat = RCM_FW_UTIL_GetUI32Property (p_streaming_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &streaming_type);
   XERR_OK_AB(stat);

   if(streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE ||
      streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
   {
      return -1;
   }
   else
   {
      return 1;
   }

   XDEBUG_EXIT_POINT;
   return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareStreamingJobs(_in_		RCM_JOB		*p_lhs_job,
                        			_in_		RCM_JOB		*p_rhs_job)
{
	XSTATUS						stat = X_OK;
   XULONG                  l_streaming_type;
   XULONG                  r_streaming_type;
	XULONG						l_creation;
	XULONG						r_creation;

	XDEBUG_DEFINE_FUNC(CompareStreamingJobs)

   stat = RCM_FW_UTIL_GetUI32Property (p_lhs_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &l_streaming_type);
   XERR_OK_AB(stat);

   stat = RCM_FW_UTIL_GetUI32Property (p_rhs_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &r_streaming_type);
   XERR_OK_AB(stat);

   stat = RCM_FW_UTIL_GetUI32Property (p_lhs_job, E_STREAMING_JOB_PROP_CREATION_TIME, &l_creation);
   XERR_OK_AB(stat);

   stat = RCM_FW_UTIL_GetUI32Property (p_rhs_job, E_STREAMING_JOB_PROP_CREATION_TIME, &r_creation);
   XERR_OK_AB(stat);

   switch(l_streaming_type)
   {
      case E_RCM_STREAMING_TYPE_RAW_LIVE:
      {
         switch(r_streaming_type)
         {
            case E_RCM_STREAMING_TYPE_RAW_LIVE:
            case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
            {
               return l_creation - r_creation;
            }
            break;

            case E_RCM_STREAMING_TYPE_RAW_CONTENT:
            {
               return 1; /*live streaming greater than content streaming*/
            }
            break;

            default:
            {
               XDEBUG_ASSERT_ZERO("Illegal streaming type");
               XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
            }
            break;
         }
      }
      break;

      case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
      {
         switch(r_streaming_type)
         {
            case E_RCM_STREAMING_TYPE_RAW_LIVE:
            case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
            {
               return l_creation - r_creation;
            }
            break;

            case E_RCM_STREAMING_TYPE_RAW_CONTENT:
            {
               return 1; /*live streaming greater than content streaming*/
            }
            break;

            default:
            {
               XDEBUG_ASSERT_ZERO("Illegal streaming type");
               XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
            }
            break;
         }
      }
      break;

      case E_RCM_STREAMING_TYPE_RAW_CONTENT:
      {
         switch(r_streaming_type)
         {
            case E_RCM_STREAMING_TYPE_RAW_LIVE:
            case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
            {
               return -1; /*live streaming greater than content streaming*/
            }
            break;

            case E_RCM_STREAMING_TYPE_RAW_CONTENT:
            {
               return l_creation - r_creation;
            }
            break;

            default:
            {
               XDEBUG_ASSERT_ZERO("Illegal streaming type");
               XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
            }
            break;
         }
      }
      break;

      default:
      {
         XDEBUG_ASSERT_ZERO("Illegal streaming type");
         XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
      }
      break;
   }

	XDEBUG_EXIT_POINT;

	return 0;
}
/*---------------------------------------------------------------------------*/

PRVFUNC	int	CompareLiveAndRecordingJobs(
								_in_	RCM_JOB			*p_live_job,
								_in_	RCM_JOB			*p_rec_job)
/*!<
  \Description: Compares the priorities of live job and recording job.
	The priorities between live job and recording job are defined in XT_T314.

  \Parameters:
      \- live_job :
      \- rec_job :
  \Returns: 1 if live_job > rec_job
			-1 if live_job < rec_job
			0 if they are equal.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareLiveAndRecordingJobs)

        XSTATUS			stat = X_OK;
        RCM_JOB_PROPERTY_VALUE  live_prop_val;
        RCM_JOB_PROPERTY_VALUE  rec_prop_val;
	E_JOB_PRIORITY		rec_relative;
	XBOOL			is_boost = XFALSE;
	XBOOL			is_fake_boost = XFALSE;
	XBOOL			is_degraded_live;
        XBOOL                   isPvod = XFALSE;
        XBOOL                   isLiveExclusive = XFALSE;
        XBOOL                   isRecTest = XFALSE;
        XBOOL                   is_tuner_reserved_for_live = XFALSE;


        stat = RCM_PROJ_IsTunerReservedForLive(&is_tuner_reserved_for_live);
        if(stat != X_OK) {
            stat = X_OK;
            is_tuner_reserved_for_live = XFALSE;
        }

        if(is_tuner_reserved_for_live){
            return LHS_WINS;
        }

	/* Degraded live always lose */
	stat = JOB_GetPropBool(p_live_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, &is_degraded_live);
	XERR_OK_AB(stat);

	if(is_degraded_live)
	{
		return RHS_WINS;
	}

	/* Boosted live defeats any recording job.*/
    stat = JOB_GetPropBool(p_live_job, E_LIVE_PROP_IS_BOOSTED, PROP_USE_ILLEGAL, &is_boost);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_live_job, E_LIVE_PROP_IS_FAKE_BOOSTED, PROP_USE_ILLEGAL, &is_fake_boost);
	XERR_OK_AB(stat);
	if ( is_boost || is_fake_boost )
	{
		return LHS_WINS;
	}

    /* Check if live has STRATEGY_EXCLUSIVE */
    stat = JOB_GetProp(p_live_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &live_prop_val);
    XERR_OK_AB(stat);
    isLiveExclusive = (live_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_EXCLUSIVE)
                ? XTRUE: XFALSE;

    stat = JOB_GetPropBool(p_rec_job, E_REC_PROP_IS_MONITORED, PROP_USE_ILLEGAL, &isRecTest);
	XERR_OK_AB(stat);

    /* exclusive live should not lose for child event request */
    if ( isLiveExclusive && isRecTest) {
        XDEBUG_LOW_REPORT_0(0u,"exclusive wins monitored rec");
		return LHS_WINS;
    }

	/* Live isn't boosted. */
    stat = JOB_GetProp(p_live_job, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &live_prop_val);
	XERR_OK_AB(stat);

	/* Get the record state of the rec_job*/
    stat = JOB_GetProp(p_rec_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
	XERR_OK_AB(stat);

	switch(rec_prop_val.value.ucharVal)
	{
	case E_RECORD_STATE_BODY:
		rec_relative = E_JOB_PRIORITY_LIVE_HIGH;
		break;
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

    if((XULONG)rec_relative >= live_prop_val.value.ulongVal)
	{
		return RHS_WINS;
	}

	return LHS_WINS;

    XDEBUG_EXIT_POINT;
    return 0;
}


/*---------------------------------------------------------------------------*/
PRVFUNC int CompareRBAndRecordingJobs(
                                _in_    RCM_JOB         *p_rb_job,
                                _in_    RCM_JOB         *p_rec_job)
{
	XDEBUG_DEFINE_FUNC(CompareRBAndRecordingJobs)

    XSTATUS                 stat = X_OK;
    XBOOL                   rec_is_pvod;
	XBOOL                   rec_not_in_BODY;
    RCM_JOB_PROPERTY_VALUE  prop_val;

    rec_is_pvod = RECORDING_JOB_IsPVOD(p_rec_job);

    stat = JOB_GetProp(p_rec_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_val);
    XERR_OK_AB(stat);

	rec_not_in_BODY = (prop_val.value.ucharVal != E_RECORD_STATE_BODY);

    /* non-BODY recording and pVOD recording are lower than RB */
    if ( rec_is_pvod || rec_not_in_BODY ) {
        return 1;
    }

	XDEBUG_EXIT_POINT;
    return -1;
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
	XDEBUG_DEFINE_FUNC(IsMonitoredJobBoosted)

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


PRVFUNC XSTATUS CompareRecordingsByBookingType(
			_in_		RCM_JOB					*p_lhs_job,
			_in_		RCM_JOB					*p_rhs_job,
			_out_		int						*p_comparison_result)
{
	XDEBUG_DEFINE_FUNC(CompareRecordingsByBookingType)
	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	lhs_prop_val;
	RCM_JOB_PROPERTY_VALUE	rhs_prop_val;

	int lhs_booking_bitmask;
	int rhs_booking_bitmask;

	XRCM_JOB_HANDLE lhs_handle;
	XRCM_JOB_HANDLE rhs_handle;

	stat = JOB_GetProp(p_lhs_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &lhs_prop_val);
	XERR_OK_AB(stat);

	stat = JOB_GetProp(p_rhs_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &rhs_prop_val);
	XERR_OK_AB(stat);

	JOB_GetHandle(p_lhs_job, &lhs_handle);
	JOB_GetHandle(p_rhs_job, &rhs_handle);

	stat = GetBookingBitmask(lhs_prop_val.value.ulongVal, &lhs_booking_bitmask);
	XERR_OK_AB(stat);

	stat = GetBookingBitmask(rhs_prop_val.value.ulongVal, &rhs_booking_bitmask);
	XERR_OK_AB(stat);

	//XDEBUG_LOW_REPORT_3(0u,"Left job handle 0x%lx prop value = 0x%lx has booking bit mask 0x%lx", lhs_handle, lhs_prop_val.value.ulongVal, lhs_booking_bitmask);
	//XDEBUG_LOW_REPORT_3(0u,"Right job handle 0x%lx prop value = 0x%lx has booking bit mask 0x%lx", rhs_handle, rhs_prop_val.value.ulongVal, rhs_booking_bitmask);


	XDEBUG_EXIT_POINT;

	*p_comparison_result = (lhs_booking_bitmask - rhs_booking_bitmask);

	return stat;
}


PRVFUNC XSTATUS GetBookingBitmask(
			_in_		XULONG					booking_type,
			_out_		int						*p_bitmasked_booking_type)
{
	/* set bits in booking type according to possible values of booking_type,
	i.e. values from F_XBOOKING_TYPE. MSB are higher priority */

	*p_bitmasked_booking_type = 0;

	/*Remote booked events will be given the priority of user explicit bookings*/
	if (
		((booking_type & F_XBOOKING_TYPE_EXPLICIT) != 0 )
		|| ((booking_type & F_XBOOKING_TYPE_REMBOOK) != 0 )
	   )
	{

		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority. Endian independent */

	if ( (booking_type & F_XBOOKING_TYPE_RECURRING) != 0 )
	{
		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority */

	if ( (booking_type & F_XBOOKING_TYPE_PUSH) != 0 )
	{
		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority */

	if ( (booking_type & F_XBOOKING_TYPE_PULL) != 0 )
	{
		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority */

	if ( (booking_type & F_XBOOKING_TYPE_SERIES) != 0 )
	{
		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority */

	if ( (booking_type & F_XBOOKING_TYPE_FIND) != 0 )
	{
		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority */

	if ( (booking_type & F_XBOOKING_TYPE_OPTIONAL) != 0 )
	{
		*p_bitmasked_booking_type |= 1; /* Add bit */
	}
	*p_bitmasked_booking_type <<= 1; /* Shift all bits left to denote their priority */

	return X_OK; /* TBD: Can I identify here that there are additional values in F_XBOOKING_TYPE? */
}


PRVFUNC XBOOL IsBookingTypeUserExplicit(
			_in_		RCM_JOB					*p_job)
{
	XDEBUG_DEFINE_FUNC(IsBookingTypeUserExplicit)

	XSTATUS stat = X_OK;

	XBOOL is_user_explicit = XFALSE;
	RCM_JOB_PROPERTY_VALUE	prop_val;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

	if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_EXPLICIT) != 0 )
	{
		is_user_explicit = XTRUE;
	}

	XDEBUG_EXIT_POINT;
	return is_user_explicit;
}

#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XBOOL CP_INTL_IsBookingTypeCSER(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(CP_INTL_IsBookingTypeCSER)

	XSTATUS stat = X_OK;

	XBOOL is_cser_book = XFALSE;
	RCM_JOB_PROPERTY_VALUE	prop_val;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

	if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0 )
	{
		is_cser_book = XTRUE;
	}

	XDEBUG_EXIT_POINT;
	return is_cser_book;
}

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

