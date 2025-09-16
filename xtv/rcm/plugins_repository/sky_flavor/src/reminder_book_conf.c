/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implementation of a Reminder Booking Conflict.

  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <math.h>
#include <string.h> /* for memcpy */
#include <stdlib.h> /* for qsort */

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rm_api.h"
#include "reminder_book_conf.h"
#include "conflict_session.h"
#include "conflict_query.h"
#include "conflict_policy.h"
#include "jobs_api.h"
#include "job.h"
#include "rcm_proj_funcs.h"
#include "recording_job.h"
#include "observed_container.h"
#include "array_list.h"  /* for AL_ILLEGAL_HANDLE */
#include "conflict_private.h"
#include "contexts_manager.h"
#include "resolve_instructions.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE ("reminder_book_conf.c", RCM)

#define RBC_DOWNCAST(p_conf)	((REMINDER_BOOK_CONFLICT *)p_conf)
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

/* Conflict interface virtual functions */
PRVFUNC XSTATUS RBC_Construct(
	_in_out_	CONFLICT					*p_conflict,
	_in_		CONFLICT_CONSTRUCTION_INFO	*p_info);

/* The conflict's destructor */
PRVFUNC XSTATUS RBC_Destruct(_in_out_ CONFLICT *p_conflict);

/* Notifies the conflict about an update */
PRVFUNC XSTATUS RBC_UPDATE(
						  _in_	CONFLICT				*p_conflict,
						  _in_	EXTENDED_CONFLICT_INFO	*p_info);

/* Asks the conflict whether it is open. Negative answer means that conflict
can be destroyed */
PRVFUNC XSTATUS RBC_IS_OPEN(
						   _in_	CONFLICT	*p_conflict,
						   _out_	XBOOL		*p_is_open);

PRVFUNC XSTATUS RBC_RELEASE_HANDLE(
	_in_	CONFLICT	*p_conflict,
	_in_	XCLIENT_ID	client,
	_out_	XBOOL		*p_unregister);

PRVFUNC XSTATUS RBC_IsResolved(
	_in_		CONFLICT				*p_conflict,
	_out_		XBOOL					*p_is_resolved);


/* implements 37 GetConflictInfo */
PRVFUNC XSTATUS RBC_GET_INFO(
							_in_	CONFLICT			*p_conflict,
							_out_	CONFLICT_INFO	*p_info);

PRVFUNC XSTATUS RBC_GET_STRING_INFO(
							 _in_	CONFLICT		*p_conflict,
							 _out_	char			*p_string_info);

PRVFUNC XSTATUS RBC_InitQuery(
						_in_		CONFLICT			*p_conflict,
						_in_		XRCM_QUERY_TYPE		xrcm_query_type,
						_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
						_in_		XRCM_SESSION_HANDLE session_handle,
						_in_		XRCM_QUERY_HANDLE	query_handle);

PRVFUNC XSTATUS RBC_TermQuery(_in_  CONFLICT			*p_conflict,
						_out_		XRCM_QUERY_HANDLE	query_handle);

PRVFUNC XSTATUS RBC_QueryGetNextJobs(
						_in_		CONFLICT			*p_conflict,
                        _in_        XRCM_SESSION_HANDLE session_handle,
                        _in_        XRCM_QUERY_HANDLE   query_handle,
                        _in_out_    XRCM_JOB_SET        *p_jobs);

PRVFUNC XSTATUS RBC_IsValid (
                         _in_        CONFLICT			*p_conflict,
                         _out_       XBOOL				*p_is_valid);

PRVFUNC XSTATUS RBC_GetResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution);

PRVFUNC XSTATUS RBC_ReleaseResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution);

PRVFUNC XSTATUS RBC_IsRelevant(
        _in_		CONFLICT_CONSTRUCTION_INFO  *p_info,
        _out_		XRCM_JOB_HANDLE				*p_job_handle,
        _out_		XBOOL                       *p_is_relevant);

PRVFUNC XSTATUS RBC_CommitResolution(
		_in_		CONFLICT                *p_conflict,
		_in_		XRCM_SESSION_HANDLE     session_handle,
		_in_		XBOOL                   only_if_resolved,
		_out_		XBOOL                   *p_is_resolved);
PRVFUNC XSTATUS RBC_TestResolution (
		_in_		CONFLICT                *p_conflict,
		_in_		XRCM_SESSION_HANDLE     session_handle,
		_out_		XBOOL                   *p_is_resolved);

PRVFUNC XSTATUS RBC_IsConflictInfoRelevant(
                    _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
                    _out_   XBOOL                       *p_is_relevant);



/*****************************************************************************/
/* Reminder booking algorithm functions */

PRVFUNC XSTATUS BuildConflict (_in_ REMINDER_BOOK_CONFLICT  *this);

/*****************************************************************************\
\Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void REMINDER_BOOK_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt)
{
	XDEBUG_DEFINE_FUNC(REMINDER_BOOK_InitVT)
	
	XDEBUG_ASSERT(p_vt);

	/* Safe init */
	memset(p_vt, 0, sizeof(*p_vt));

	p_vt->construct = RBC_Construct;
	p_vt->destruct = RBC_Destruct;
	p_vt->is_open = RBC_IS_OPEN;
	p_vt->get_info = RBC_GET_INFO;
	p_vt->get_string_info = RBC_GET_STRING_INFO;
	p_vt->release_handle = RBC_RELEASE_HANDLE;
	p_vt->update = RBC_UPDATE;
	p_vt->is_resolved = RBC_IsResolved;

	p_vt->query_init = RBC_InitQuery;
	p_vt->query_term = RBC_TermQuery;
	p_vt->open_query = CONF_COMMON_OpenQuery;
	p_vt->close_query = CONF_COMMON_CloseQuery;
	p_vt->query_get_next_jobs = RBC_QueryGetNextJobs;
	p_vt->query_get_prev_jobs = CONF_COMMON_QueryGetPrevJobs;
	p_vt->query_get_num_jobs = CONF_COMMON_QueryGetNumJobs;
	p_vt->update_resolution = CONF_COMMON_UpdateResolution;
	p_vt->reset_resolution = CONF_COMMON_ResetResolution;

	p_vt->get_resolution_buffer = RBC_GetResolutionBuffer;
	p_vt->release_resolution_buffer = RBC_ReleaseResolutionBuffer;

    p_vt->commit_resolution = RBC_CommitResolution;
    p_vt->test_resolution = RBC_TestResolution;

	return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS RBC_Construct(
	_in_out_	CONFLICT					*p_conflict,
	_in_		CONFLICT_CONSTRUCTION_INFO	*p_info)
{
    XDEBUG_DEFINE_FUNC(RBC_Construct)

    XSTATUS                 stat = X_OK;
    RCM_JOB                 *p_job = XNULL;
    RCM_JOB_PROPERTY_VALUE  propValue;
	REMINDER_BOOK_CONFLICT	*p_rbc = XNULL;
	XBOOL					is_valid = XFALSE;
    XBOOL                   isRelevant = XFALSE;
	int						i = 0;

	CONFLICT_INFO	* conflict_info = p_info->construction_info.external_info.p_info;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);
	
	p_rbc = RBC_DOWNCAST(p_conflict);

	p_rbc->is_temp_job_created = XFALSE;

	p_rbc->initiating_job = XRCM_JOB_HANDLE_ILLEGAL;
    p_rbc->p_rbc_view_ref = XNULL;
	/* The xclient id is used to denote whether the conflict is valid
	or not. See more details in RBC_IS_OPEN. */
	p_rbc->resolver = XCLIENT_ILLEGAL_ID;

	stat = RBC_IsConflictInfoRelevant(p_info, &isRelevant);

	XERR_OK_AB(stat);

	if( !isRelevant )
	{
		XDEBUG_LOW_REPORT_1(0u,"relevant %d",isRelevant);
	
		return XSTATUS_OK;
	}

	if(conflict_info->specific_info.cat_item_info.program_id == 0xFFFFFFFE)
	{
		XCATHANDLE				db_handle;
		XRCM_JOB_HANDLE 		temp_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

		XDATA							blob_data;
		XLOCATOR_EVENT			loc_event;

		RCM_PROJ_GetInternalDBHandle (&db_handle);

		RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_START_TIME, conflict_info->specific_info.cat_item_info.start_time);
		RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_DURATION, conflict_info->specific_info.cat_item_info.duration);
		RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE);
		RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_REMIND, XTRUE);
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
		p_rbc->initiating_job = temp_job_handle;

		p_rbc->is_temp_job_created = XTRUE;
		
	}

    stat = RBC_IsRelevant(p_info, &p_rbc->initiating_job, &isRelevant);
    XERR_OK_AB(stat);

    if( !isRelevant )
    {
        return X_OK;
    }

	/* Copy construction information given to RCM */
	p_rbc->conflict_strategy = p_info->construction_info.external_info.p_info->conflict_strategy;
	
	if (E_XRCM_STRATEGY_VAL_UNDEF == p_rbc->conflict_strategy)
	{
		/* Set default strategy */
		p_rbc->conflict_strategy = E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS;
	}

	XDEBUG_ASSERT((E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS == p_rbc->conflict_strategy) ||
		(E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS == p_rbc->conflict_strategy));

	p_rbc->resolver = p_info->construction_info.external_info.client;

	XDEBUG_ASSERT(p_rbc->resolver != XCLIENT_ILLEGAL_ID);

    /* get the new booked job object */
    stat = JOBS_GetJobByHandle (p_rbc->initiating_job, &p_job);
    XERR_OK_AB(stat);

    /* get the time scale of the conflict - 
	the new booked event start and end time */
    stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
    XERR_OK_AB(stat);
    p_rbc->time_scale.startTime = propValue.value.ulongVal;

    stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
    XERR_OK_AB(stat);
    p_rbc->time_scale.endTime = p_rbc->time_scale.startTime +
		MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

	/* register obc reference */
        stat = RCM_CONTEXT_GetCurrentOBC(&(p_rbc->obc_ref));
	XERR_OK_AB(stat);

	/* init values for views' references */
	p_rbc->p_rbc_view_ref = XNULL;

    /* Initialize conflict sessions and buffers used by session resolution */
    for (i = 0; i < MAX_CONF_SESSIONS; i++) {
        p_rbc->resolutions_buffer[i].is_occupied = XFALSE;
        p_rbc->abstract_conflict.sessions[i] = AL_ILLEGAL_HANDLE;
	}

    /* Build conflict's view */
    stat = BuildConflict (p_rbc);
    XERR_OK_AB(stat);

    stat = RBC_IsValid(p_conflict, &is_valid);
    XERR_OK_AB(stat);

    if(!is_valid)
    {
    	if (conflict_info->specific_info.cat_item_info.program_id != 0xFFFFFFFE)
    	{
	    	p_rbc->initiating_job = XRCM_JOB_HANDLE_ILLEGAL;
    	}
		p_rbc->resolver = XCLIENT_ILLEGAL_ID;
    }

    XDEBUG_EXIT_POINT;
	return stat;
}




/*===========================================================================*/
/* Destroy the conflict and release its resources - disable the conflict view
and release its reference */
PRVFUNC XSTATUS RBC_Destruct(_in_out_ CONFLICT *p_conflict)
{
    XDEBUG_DEFINE_FUNC(REMINDER_BOOK_CONF_Destruct)

    XSTATUS stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc = XNULL;

	XDEBUG_ASSERT(p_conflict);

	p_rbc = RBC_DOWNCAST(p_conflict);

	if(p_rbc->is_temp_job_created)
	{
		XDEBUG_LOW_REPORT_1(0u, "Initiation job to destruct [0x%x]", p_rbc->initiating_job);
		stat = JOBS_DestroyJob (p_rbc->initiating_job);
		XERR_OK_AB(stat);
		p_rbc->is_temp_job_created = XFALSE;
	}

	/* Disable view of Reminder Booking Conflict if the view was enabled */
	if (p_rbc->p_rbc_view_ref)
	{
		/* disable the view */
		stat = OBC_View_Disable(p_rbc->p_rbc_view_ref->view);
		XERR_OK_AB(stat);

		/* release the reference */
		stat = VIEWS_MANAGER_ReleaseViewReference(p_rbc->p_rbc_view_ref);		
		XERR_OK_AB(stat);

		p_rbc->p_rbc_view_ref = XNULL;
	}

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RBC_UPDATE(
						   _in_	CONFLICT				*p_conflict,
						   _in_	EXTENDED_CONFLICT_INFO	*p_info)
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;
	p_rcm_un_used_var = (char*)p_info;
	
	/* Nothing to do */
	return X_OK;
}

/* Asks the conflict whether it is open. Negative answer means that conflict
can be destroyed */
PRVFUNC XSTATUS RBC_IS_OPEN(
							_in_	CONFLICT	*p_conflict,
							_out_	XBOOL		*p_is_open)
{
	XDEBUG_DEFINE_FUNC(RBC_IS_OPEN)

	XSTATUS				stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_is_open);

	p_rbc = RBC_DOWNCAST(p_conflict);

	*p_is_open = XFALSE;
	if(p_rbc->resolver != XCLIENT_ILLEGAL_ID)
	{
		*p_is_open = XTRUE;
	}

	return stat;
}

/* implements 37 GetConflictInfo */
PRVFUNC XSTATUS RBC_GET_INFO(
							 _in_	CONFLICT			*p_conflict,
							 _out_	CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(RBC_GET_INFO)

	XSTATUS				stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

	p_rbc = RBC_DOWNCAST(p_conflict);

    p_info->conflict_type = E_XRCM_TYPE_TUNER_BOOKING;

	stat = XRCM_GetCatalogItemProgId(p_rbc->initiating_job,
		&p_info->specific_info.cat_item_info.program_id);
	XERR_OK_AB(stat);

	if (0xFFFFFFFE == p_info->specific_info.cat_item_info.program_id)
		p_info->conflict_subType = E_XRCM_REC_JOB_STRATEGY_REMINDER;

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS RBC_GET_STRING_INFO(
									_in_	CONFLICT		*p_conflict,
									_out_	char			*p_string_info)
{
	XDEBUG_DEFINE_FUNC(RBC_GET_STRING_INFO)

	XSTATUS						stat = X_OK;
	REMINDER_BOOK_CONFLICT		*p_rbc = XNULL;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_string_info);

	p_rbc = RBC_DOWNCAST(p_conflict);

	sprintf(p_string_info, "id: 0x%lx(RBC) | client: %ld | initiating: 0x%lx | %d cycles", p_conflict->external_handle, 
		p_rbc->resolver, p_rbc->initiating_job, (p_conflict->num_of_cycles)++);

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_IsResolved(
								_in_		CONFLICT				*p_conflict,
								_out_		XBOOL					*p_is_resolved)
/*!<
  \Description: p_is_resolved is XTRUE if conflict is already resolved, XFALSE otherwise.
				An "all overlapping" conflict is considered resolved if there are 
				no overlapping reminders in the system.
				A "same start time" conflict is considered resolved if there are 
				no other reminders with the same start time in the system.
  \Parameters: 
	\- p_conflict : Conflict to check
	\- p_is_resolved : See description
  \Returns: X_OK or other XSTATUS values if an error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RBC_IS_RESOLVED)

	XSTATUS stat = X_OK;
	XSTATUS						view_enable_stat = X_ERROR;
	REMINDER_CONF_BUILD_DATA    buildData;
	REMINDER_BOOK_CONFLICT		*p_rbc = XNULL;
	VIEW_REFERENCE				*p_view_ref = XNULL;
	int							view_size = 0;

	XDEBUG_ASSERT(p_is_resolved);

	*p_is_resolved = XTRUE;

	p_rbc = RBC_DOWNCAST(p_conflict);

    /* build view of the conflict events sorted by priority */
    buildData.time_scale = p_rbc->time_scale;
    buildData.initiating_job = p_rbc->initiating_job;
	buildData.strategy = p_rbc->conflict_strategy;

	/* get reference to the view */
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_REMINDER_BOOK_CONF_ID, &p_view_ref);
	XERR_OK_AB(stat);

	/* enable the view */
	view_enable_stat = OBC_View_Enable(p_view_ref->view, p_rbc->obc_ref, XNULL, &buildData);
	stat = view_enable_stat;
	XERR_OK_AB(stat);

	/* Check view size. If view is non-empty then the conflict is not resolved - 
	there are still reminders that [overlap | same start time] with the initiating. */
	stat = OBC_View_GetSize(p_rbc->obc_ref, p_view_ref->view, &view_size);
	XERR_OK_AB(stat);
	
	*p_is_resolved = (view_size == 0) ? XTRUE : XFALSE;

    XDEBUG_EXIT_POINT;

	if(view_enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}
	if (XNULL != p_view_ref)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_RELEASE_HANDLE(
								   _in_	CONFLICT	*p_conflict,
								   _in_	XCLIENT_ID	client,
								   _out_	XBOOL		*p_unregister)
/*!<
  \Description: Notifies the conflict that a handle of this conflict was released. 
				The conflict needs to tell whether it can be unregistered from 
				the CM as result of this releasing 
  \Parameters: 
	\- p_conflict : Conflict which handle is released
	\- client : The client that is releasing the conflict handle
	\- p_unregister : XTRUE if conflict can be removed from the Conflict Manager.
					  XFALSE otherwise.
  \Returns: X_OK or other XSTATUS values if an error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RBC_RELEASE_HANDLE)

	XSTATUS				stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_unregister);

	p_rbc = RBC_DOWNCAST(p_conflict);

	*p_unregister = XFALSE;
	if(p_rbc->resolver == client)
	{
		p_rbc->resolver = XCLIENT_ILLEGAL_ID;
		*p_unregister = XTRUE;
	}

	return stat;
}


/*---------------------------------------------------------------------------*\
  \Description: Refresh jobs participating in the conflict and init query data.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_InitQuery(
                                _in_  CONFLICT             *p_conflict,
                                _in_  XRCM_QUERY_TYPE      xrcm_query_type,
                                _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
								_in_  XRCM_SESSION_HANDLE  session_handle,
                                _in_  XRCM_QUERY_HANDLE    query_handle)
{
	XDEBUG_DEFINE_FUNC(RBC_InitQuery)
	
	XSTATUS				stat = X_OK;
	XSTATUS				itr_stat = X_ERROR;

	/* OBC reference */
	REMINDER_BOOK_CONFLICT	*p_rbc = (REMINDER_BOOK_CONFLICT*)p_conflict; /* upcast */
	QUERY_INIT_DATA			qdata;

	/* Next line is only for warning removal 'unused variable'*/

	rcm_un_used_var = session_handle;
    if ( E_XRCM_QUERY_TYPE_INITIATING_JOBS  == xrcm_query_type )
	{
        p_rbc->initiating_query_id = query_handle;
    }
	else if (E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER == xrcm_query_type)
	{

	/* Ensuring this conflict already has a reference to the Reminder Booking Conflict view */
		XDEBUG_ASSERT(p_rbc->p_rbc_view_ref != XNULL);

	/* open iterator over the view */
		itr_stat = OBC_View_GetIterator(p_rbc->obc_ref, p_rbc->p_rbc_view_ref->view, &qdata.set.src.itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

		qdata.p_data		= XNULL;
		qdata.data_size		= 0;
		qdata.filterFunc	= XNULL;
		qdata.set.type      = E_QUERY_SET_TYPE_ITR;

	/* Set new data */
	stat = QUERY_SetData(query_handle, &qdata);
	XERR_AB(stat == X_OK);
	}
	else
	{
		XERR_RAISE(stat, XRCM_ERR_INVALID_PARAMS);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK && itr_stat == X_OK)
	{
        OBC_View_ReleaseIterator(qdata.set.src.itr);
	}

    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	
	return stat;
}


/*---------------------------------------------------------------------------*\
  \Description: Close conflict views and query data.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_TermQuery(
                                    _in_  CONFLICT            *p_conflict,
	_in_  XRCM_QUERY_HANDLE   query_handle)
{
    XDEBUG_DEFINE_FUNC(RBC_TermQuery)

	XSTATUS stat = X_OK;
    QUERY_INIT_DATA         query_data;  /* Closed query's data */
	REMINDER_BOOK_CONFLICT	*p_rbc = (REMINDER_BOOK_CONFLICT*)p_conflict;

 	if( query_handle == p_rbc->initiating_query_id)
	{
  		p_rbc->initiating_query_id = XRCM_QUERY_HANDLE_ILLEGAL;
  		return X_OK;
	}
	/* Close query iterator */
	stat = QUERY_GetData(query_handle, &query_data);
	XERR_AB(stat == X_OK);

    if ( query_data.set.type == E_QUERY_SET_TYPE_ITR ) 
	{
        stat = OBC_View_ReleaseIterator(query_data.set.src.itr);
	XERR_AB(stat == X_OK);
    }

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*\
  \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_QueryGetNextJobs(
                            _in_        CONFLICT                *p_conflict,
                            _in_        XRCM_SESSION_HANDLE     session_handle,
                            _in_        XRCM_QUERY_HANDLE       query_handle,
                            _in_out_    XRCM_JOB_SET            *p_jobs)
{
    XDEBUG_DEFINE_FUNC(RBC_QueryGetNextJobs)

    XSTATUS                 stat = X_OK;
    REMINDER_BOOK_CONFLICT  *this = (REMINDER_BOOK_CONFLICT*)p_conflict;

    if (this->initiating_query_id == query_handle)
	{
		XDEBUG_ASSERT(p_jobs);
		XDEBUG_ASSERT(p_jobs->p_jobs);
		XDEBUG_ASSERT(p_jobs->max_jobs > 0);

        p_jobs->p_jobs[0] = this->initiating_job;
		p_jobs->is_all = XTRUE;
		p_jobs->actual_num_jobs = 1;
	}
	else
	{
        stat = CONF_COMMON_QueryGetNextJobs (
                            p_conflict, session_handle, query_handle, p_jobs);
	}

	return stat;
}

/*---------------------------------------------------------------------------*\
  \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_IsValid (
                         _in_        CONFLICT                *p_conflict,
                         _out_       XBOOL                   *p_is_valid)
{
    XDEBUG_DEFINE_FUNC(RBC_IsValid)

    XSTATUS						stat = X_OK;
    REMINDER_BOOK_CONFLICT		*p_rbc = (REMINDER_BOOK_CONFLICT*)p_conflict;

	int							rbc_view_size = 0;

	*p_is_valid = XFALSE;

	/* Check if view is enabled */
	XDEBUG_ASSERT (p_rbc->p_rbc_view_ref != XNULL);

	stat = OBC_View_GetSize(
		p_rbc->obc_ref, p_rbc->p_rbc_view_ref->view, &rbc_view_size);
	XERR_OK_AB(stat);

	/* Conflict exists if there is at least one conflicting job */
	*p_is_valid = CAST2BOOL(rbc_view_size > 0);

    XDEBUG_EXIT_POINT;
    return stat;
}


/*---------------------------------------------------------------------------*\
  \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_GetResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution)
{
	XDEBUG_DEFINE_FUNC(RBC_GetResolutionBuffer)

    XSTATUS					stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc = XNULL;
    int						slot = 0;

	p_rbc = RBC_DOWNCAST(p_conflict);

    /* search a free resolution buffer */
    while (p_rbc->resolutions_buffer[slot].is_occupied && slot < MAX_CONF_SESSIONS) {
        slot++;
    }

    /* found a free buffer */
    if ( slot < MAX_CONF_SESSIONS) 
	{
        p_rbc->resolutions_buffer[slot].is_occupied = XTRUE;
        p_resolution->index = slot;
        p_resolution->jobs_info_arr = p_rbc->resolutions_buffer[slot].buffer;
        p_resolution->size = MAX_JOBS_IN_REMINDER_CONFLICT;
        p_resolution->num_items = 0;
	}
    else 
	{
        /* no free buffer */
        XDEBUG_ASSERT_ZERO("No free resolution buffer");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
    return stat;
}


/*---------------------------------------------------------------------------*\
  \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_ReleaseResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution)
{
	XDEBUG_DEFINE_FUNC(RBC_ReleaseResolutionBuffer)

    XSTATUS					stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc = XNULL;

	p_rbc = RBC_DOWNCAST(p_conflict);

    if ( p_resolution->index < 0 || p_resolution->index >= MAX_CONF_SESSIONS ) 
	{
        XDEBUG_ASSERT_ZERO("illegal resolution index");
		XERR_RAISE(stat, X_ERROR);
    }

    p_rbc->resolutions_buffer[p_resolution->index].is_occupied = XFALSE;

	XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*\
  \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_CommitResolution(
                              _in_    CONFLICT                *p_conflict,
                              _in_    XRCM_SESSION_HANDLE     session_handle,
                              _in_    XBOOL                   only_if_resolved,
                              _out_   XBOOL                   *p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(RBC_CommitResolution)

	XSTATUS stat = X_OK;
	REMINDER_BOOK_CONFLICT	*p_rbc = XNULL;
	RESOLUTION				*p_resolution = XNULL;
	int						i = 0;
    RM_COMMIT_RESOLUTION_JOB_INFO   commitInfo;
	XBOOL					is_valid = XFALSE;

	p_rbc = RBC_DOWNCAST(p_conflict);

	/* If resolution resolves the conflict */
	stat = RBC_TestResolution(p_conflict, session_handle, p_is_resolved);
	XERR_OK_AB(stat);

	/* Check conditional commit */
	if ((XFALSE == only_if_resolved) || (XTRUE == *p_is_resolved))
	{
		stat = SESSION_GetResolution(session_handle, &p_resolution);
		XERR_OK_AB(stat);

		for (i = 0; i < p_resolution->num_items; ++i)
		{
	        /* Delete the program from catalog */
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(p_resolution->jobs_info_arr[i].job,
				E_RCM_JOB_FAIL_REASON_TUNER_BOOK_CONFLICT_USER_CANCELLED,
				&p_rbc->initiating_job, 1, E_RCM_CONFLICT_TYPE_REMINDER, &commitInfo, &is_valid);
			XERR_OK_AB(stat);
			XDEBUG_ASSERT(XTRUE == is_valid); /* When is an instruction invalid? */

			/* Add job-resolution to RM */
			stat = RM_CommitResolution(&commitInfo);
			XERR_OK_AB(stat);
		} /* for */

		/* Finalize resolution */
		stat = RM_CompleteResolution();
		XERR_OK_AB(stat);

	} /* if ((XFALSE == only_if_resolved) || (XTRUE == *p_is_resolved)) */

    XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
  \Description: See conflict. virtual functions
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_TestResolution (
		_in_		CONFLICT                *p_conflict,
		_in_		XRCM_SESSION_HANDLE     session_handle,
		_out_		XBOOL                   *p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(RBC_TestResolution)

	XSTATUS stat = X_OK;
	XSTATUS						view_enable_stat = X_ERROR;
	REMINDER_CONF_BUILD_DATA    buildData;
	REMINDER_BOOK_CONFLICT		*p_rbc = XNULL;
	VIEW_REFERENCE				*p_view_ref = XNULL;

	RESOLUTION				*p_resolution = XNULL;
	OBC_READ_ITERATOR		itr = XNULL;
	int						i = 0;
	int						num_returned = 0;
	XRCM_JOB_HANDLE			next_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_dirty = XFALSE;

	p_rbc = RBC_DOWNCAST(p_conflict);

	*p_is_resolved = XTRUE; /* Changed to false only if there is a conflicting job that is not part of the resolution */

    /* build view of the conflict events sorted by priority */
    buildData.time_scale = p_rbc->time_scale;
    buildData.initiating_job = p_rbc->initiating_job;
	buildData.strategy = p_rbc->conflict_strategy;

	/* Get reference to the view */
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_REMINDER_BOOK_CONF_ID, &p_view_ref);
	XERR_OK_AB(stat);

	/* Enable the view */
	view_enable_stat = OBC_View_Enable(p_view_ref->view, p_rbc->obc_ref, XNULL, &buildData);
	stat = view_enable_stat;
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(p_rbc->obc_ref, p_view_ref->view, &itr);
	XERR_OK_AB(stat);

	stat = SESSION_GetResolution(session_handle, &p_resolution);
	XERR_OK_AB(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &next_job, &num_returned, &is_dirty);
	XERR_OK_AB(stat);
	while (1 == num_returned)
	{	
		/* Check if conflicting job is part of the conflict resolution */
		for (i = 0; i < p_resolution->num_items; ++i)
		{
			if (p_resolution->jobs_info_arr[i].job == next_job)
			{
				break; /* Found conflicting job in resolution. Break out of 'for' loop */
			}
		} 
		if (i == p_resolution->num_items)
		{
			/* Conflicting job was not found in resolution */
			*p_is_resolved = XFALSE;
			break; /* Out of 'while' loop */
		}

		/* Advance to next conflicting job */
		stat = OBC_Iterator_GetNext(itr, 1, &next_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);
	} /* while */

	XDEBUG_EXIT_POINT;
	if(XNULL != itr)
	{
		OBC_View_ReleaseIterator(itr);
	}
	if(view_enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}
	if (XNULL != p_view_ref)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_IsConflictInfoRelevant(
                            _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
                            _out_   XBOOL                       *p_is_relevant)
{
	XDEBUG_DEFINE_FUNC(RBC_IsConflictInfoRelevant)

	CONFLICT_INFO			*p_xrcm_conf_info = XNULL; /* Shorthand */

	*p_is_relevant = XFALSE;

	XDEBUG_ASSERT(p_info);

	p_xrcm_conf_info = p_info->construction_info.external_info.p_info;

	/* Conflict is relevant only as external conflict */
	if ( p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL &&
		p_xrcm_conf_info->conflict_type == E_XRCM_TYPE_TUNER_BOOKING)
	{
		if(0xFFFFFFFE == p_xrcm_conf_info->specific_info.cat_item_info.program_id)
		{
			if (E_XRCM_REC_JOB_STRATEGY_REMINDER == p_xrcm_conf_info->conflict_subType)
				*p_is_relevant		= XTRUE;
		}
		else
			*p_is_relevant		= XTRUE;
	}

	XDEBUG_LOW_REPORT_1(0u,"relevant %d",*p_is_relevant);

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBC_IsRelevant(
                            _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
                            _out_   XRCM_JOB_HANDLE             *p_job_handle,
                            _out_   XBOOL                       *p_is_relevant)
/*!<
  \Description: Conflict is relevant only when performing an external check whether a 
				a reminder causes a tuner booking conflict 
  \Parameters: 
      \- p_info : Conflict construction info
      \- p_job_handle : Job handle that matches prog_id given in conflict info.
						Irrelevant when conflict information is not relevant 
						for this type of conflict.
      \- p_is_relevant : XTRUE if conflict info is relevant for this type of 
						 conflict, XFALSE otherwise.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RBC_IsRelevant)

    XSTATUS                 stat = X_OK;
    RCM_JOB                 *p_job = XNULL;
    RCM_JOB_TYPE            job_type = E_RCM_JOB_TYPE_UNDEF;
    REC_JOB_STRATEGY        strategy = E_REC_JOB_STRATEGY_UNDEF;
    CONFLICT_INFO			*p_xrcm_conf_info = p_info->construction_info.external_info.p_info;

    *p_is_relevant = XTRUE;

	if(p_xrcm_conf_info->specific_info.cat_item_info.program_id != 0xFFFFFFFE)
	{
		/* Get job handle from prog_id given in conflict information */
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

	/* Check if job is a recording with strategy reminder */
	if(job_type != E_RCM_JOB_TYPE_RECORDING)
	{
        *p_is_relevant = XFALSE;
        return X_OK;
	}

	stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
	XERR_OK_AB(stat);

    if(strategy != E_REC_JOB_STRATEGY_REMINDER)
	{
        *p_is_relevant = XFALSE;
        return X_OK;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
  \Description: Refresh the list of events in the conflict and rebuild the time
                sections and jobs levels.
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS BuildConflict (_in_ REMINDER_BOOK_CONFLICT  *p_rbc)
{
    XDEBUG_DEFINE_FUNC(BuildConflict)

    XSTATUS						stat = X_OK;
    XSTATUS						view_ref_stat = X_ERROR;
	XSTATUS						view_enable_stat = X_ERROR;
	REMINDER_CONF_BUILD_DATA    buildData;

    /* build view of the conflict events sorted by descending priority */
    buildData.time_scale = p_rbc->time_scale;
    buildData.initiating_job = p_rbc->initiating_job;
	buildData.strategy = p_rbc->conflict_strategy;

	/* get reference to the view */
	view_ref_stat = VIEWS_MANAGER_GetViewReference(
		E_RCM_VIEW_REMINDER_BOOK_CONF_ID, &(p_rbc->p_rbc_view_ref));
	stat = view_ref_stat;
	XERR_OK_AB(stat);

	/* enable the view */
	view_enable_stat = OBC_View_Enable(
		p_rbc->p_rbc_view_ref->view, p_rbc->obc_ref, XNULL, &buildData);
	stat = view_enable_stat;
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		if(view_enable_stat == X_OK)
		{
			OBC_View_Disable(p_rbc->p_rbc_view_ref->view);
		}

		if(view_ref_stat == X_OK)
		{
			VIEWS_MANAGER_ReleaseViewReference(p_rbc->p_rbc_view_ref);

			p_rbc->p_rbc_view_ref = XNULL;
		}
	}

	return stat;
}

