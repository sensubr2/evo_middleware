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

/* project include files */
#include "xdebug_ng.h"
#include "conflict_query.h"
#include "rm_api.h"
#include "disk_book_conf.h"
#include "observed_container.h"
#include "jobs_api.h"
#include "job.h"
#include "recording_job.h"
#include "array_list.h" /* For AL_ILLEGAL_HANDLE */
#include "rcm_common.h"
#include "rcm_proj_funcs.h"
#include "contexts_manager.h"
#include "disk_resource_instance.h"
#include "disk_resource_factory.h"
#include "xinfo.h"
#include "ctlg.h"
#ifdef XTVSER_FEATURE_RESOLVE_PDL_DISKBOOKCONFLICT
#include "resolve_instructions.h"
#endif
#ifdef XTVSER_FEATURE_PDL
	#ifdef LABRAT_COMPILATION
		#include "xtvser_used_by_rcm.h"
	#endif
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("disk_book_conf.c", RCM)
#define _FILE_NAME_		"disk_book_conf"

#define DBC_DOWNCAST(p_conf)	((DISK_BOOK_CONFLICT *)p_conf)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* To avoid possible memory corruption - this is the resolution
object passed on to all sessions. They are not supposed to use it
for asynchronous resolutions (asserted) */
static RESOLUTION	DummyResolution;
static XBOOL		ResolutionInUse = XFALSE;
/* rcm job client and client handle used in simulations */
static	RCM_CLIENT_HANDLE	RcmDbcClientHandle;
static	RCM_CLIENT			DiskBookConfRcmClient;

/* RCM xclient id */
extern XCLIENT_ID			rcm_xclient_id;

/* Indicates the current system mode.
The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK rcm_current_mode;

/*****************************************************************************\
	\Virtual Methods Bodies
\*****************************************************************************/

/* The conflict's constructor */
PRVFUNC XSTATUS DBC_CONSTRUCT(
							  _in_out_	CONFLICT					*p_conflict,
							  _in_		CONFLICT_CONSTRUCTION_INFO	*p_info);

/* The conflict's destructor */
PRVFUNC XSTATUS DBC_DESTRUCT(_in_ CONFLICT *p_conflict);

/* Notifies the conflict about an update */
PRVFUNC XSTATUS DBC_UPDATE(
						  _in_	CONFLICT				*p_conflict,
						  _in_out_	EXTENDED_CONFLICT_INFO	*p_info);

/* Asks the conflict whether it is open. Negative answer means that conflict
can be destroyed */
PRVFUNC XSTATUS DBC_IS_OPEN(
						   _in_	CONFLICT	*p_conflict,
						   _out_	XBOOL		*p_is_open);

/* implements 37 GetConflictInfo */
PRVFUNC XSTATUS DBC_GET_INFO(
							_in_	CONFLICT			*p_conflict,
							_out_	CONFLICT_INFO	*p_info);

/* implements the debug string info function */
PRVFUNC XSTATUS DBC_GET_STRING_INFO(
									_in_	CONFLICT			*p_conflict,
									_out_	char				*p_string_info);

/* Since resolution buffer size is conflict specific, the conflict provides
its sessions with their buffers, so the sessions can remain generic.
This is called by the conflict's session object and returns the session's
resolution buffer */
PRVFUNC XSTATUS DBC_GET_RESOLUTION_BUFFER(
	_in_		CONFLICT				*p_conflict,
	_out_		RESOLUTION				*p_resolution);

/* Release a session's resolution buffer. Called by the session when it is
done with the buffer */
PRVFUNC XSTATUS DBC_RELEASE_RESOLUTION_BUFFER(
	_in_		CONFLICT				*p_conflict,
	_out_		RESOLUTION				*p_resolution);

/* Indicates whether conflict really represent a conflict situation or not
Returns X_OK or X_ERROR if some error occured */
PRVFUNC XSTATUS DBC_IS_RESOLVED(
								_in_		CONFLICT				*p_conflict,
								_out_		XBOOL					*p_is_valid);

/* Notifies the conflict that a handle of this conflict was released. The
conflict needs to tell whether it can be unregistered from the CM as result
of this releasing */
PRVFUNC XSTATUS DBC_RELEASE_HANDLE(
								  _in_	CONFLICT	*p_conflict,
								  _in_	XCLIENT_ID	client,
								  _out_	XBOOL		*p_unregister);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* Disk Booking Conflict callbacks */

PRVFUNC XSTATUS DBC_IsValid (
		_in_		CONFLICT				*p_conflict, 
		_out_		XBOOL					*is_valid);

PRVFUNC XSTATUS DBC_QueryInit (
                        _in_        CONFLICT                *p_conflict,
	_in_			XRCM_QUERY_TYPE			type,
	_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
	_in_			XRCM_SESSION_HANDLE		session_handle,
                        _in_        XRCM_QUERY_HANDLE       query_handle);

PRVFUNC XSTATUS DBC_QueryTerm (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_HANDLE       query_handle);

PRVFUNC XSTATUS DBC_QueryGetNextJobs (
                        _in_        CONFLICT                *p_conflict,
                        _in_        XRCM_SESSION_HANDLE     session_handle,
                        _in_        XRCM_QUERY_HANDLE       query_handle,
                        _in_out_    XRCM_JOB_SET            *p_jobs);

/* Auxiliary functions */

PRVFUNC	XSTATUS IsBookingAllowed(
				_in_		DISK_BOOK_CONFLICT			*p_conf,
                _in_        XQUOTA_ID                   quota_id,
				_in_		XBOOL						is_enough_space, 
				_out_		XBOOL						*is_booking_allowed);

PRVFUNC XSTATUS IsStoredRec(
				_in_		RCM_JOB						*p_job, 
				_out_		XBOOL						*p_is_stored_rec_job);

PRVFUNC XSTATUS IsDeletable(
				_in_		RCM_JOB						*p_job, 
				_out_		XBOOL						*p_is_deletable);

PRVFUNC XSTATUS IsInitiatingJobRelevant(
				_in_		DISK_BOOK_CONFLICT			*p_conf, 
				_out_		XBOOL						*p_is_relevant);

/*===========================================================================*/
PUBFUNC void DISK_BOOK_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt)
{
	XDEBUG_DEFINE_FUNC(DISK_BOOK_InitVT)

	XSTATUS				stat = X_OK;

	XDEBUG_ASSERT(p_vt);

	/* Safe init */
	memset(p_vt, 0, sizeof(*p_vt));

	/* constructor */
	p_vt->construct = DBC_CONSTRUCT;
	p_vt->destruct = DBC_DESTRUCT;
	/* update notification */
	p_vt->update = DBC_UPDATE;
	/* 37 implementation */
	p_vt->is_resolved = DBC_IS_RESOLVED;
	p_vt->get_info = DBC_GET_INFO;
	p_vt->get_string_info = DBC_GET_STRING_INFO;
	/* release conflict handle */
	p_vt->release_handle = DBC_RELEASE_HANDLE;

	/* query related methods */
	p_vt->query_init = DBC_QueryInit;
	p_vt->query_term = DBC_QueryTerm;
    p_vt->open_query = CONF_COMMON_OpenQuery;
    p_vt->close_query = CONF_COMMON_CloseQuery;
	p_vt->query_get_next_jobs = DBC_QueryGetNextJobs;

	/* auxilliary methods for conflict-related modules */
	p_vt->get_resolution_buffer = DBC_GET_RESOLUTION_BUFFER;
	p_vt->release_resolution_buffer = DBC_RELEASE_RESOLUTION_BUFFER;
	p_vt->is_open = DBC_IS_OPEN;

	/* Register the disk_booking_conflict as RCM's client in order to create dummy cdl job. */
	stat = RCM_AddClient(&DiskBookConfRcmClient, &RcmDbcClientHandle);
	if ( stat != X_OK)
	{
		XDEBUG_ERROR_0(0u, "problems in registering DiskBookConfRcmClient as RCM client");
	}

	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	
	return;
}

/*****************************************************************************\
  \Virtual Methods Bodies
\*****************************************************************************/

PRVFUNC XSTATUS DBC_CONSTRUCT (
	_in_out_	CONFLICT					*p_conflict,
	_in_		CONFLICT_CONSTRUCTION_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(DBC_CONSTRUCT)

	XSTATUS				stat = X_OK;
	DISK_BOOK_CONFLICT	*p_dbc;
	XBOOL				is_valid;
	XBOOL				is_cimp = XFALSE;
	
	CONFLICT_INFO	*conflict_info = p_info->construction_info.external_info.p_info;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

	p_dbc = DBC_DOWNCAST(p_conflict);

	p_dbc->is_temp_job_created = XFALSE;

	if ((rcm_current_mode != SYSTEM_MODE_FULL_PVR) ||
		(p_info->construction_type !=
		E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL) ||
		(p_info->construction_info.external_info.p_info->conflict_type !=
        E_XRCM_TYPE_DISK_BOOKING))
	{
		/* if info does not relevant for DBC */
		p_dbc->initiating = XRCM_JOB_HANDLE_ILLEGAL;
		p_dbc->resolver = XCLIENT_ILLEGAL_ID;
	}
	else
	{
		if(conflict_info->specific_info.cat_item_info.program_id == 0xFFFFFFFE &&
			conflict_info->conflict_type == E_XRCM_TYPE_DISK_BOOKING)
		{
			
			XRCM_JOB_HANDLE 		temp_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
			XCATHANDLE				db_handle;	
			XDATA					blob_data;

			RCM_PROJ_GetInternalDBHandle (&db_handle);

			
#ifdef XTVSER_FEATURE_PDL
			XPROGHANDLE				prog_handle;

			RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_CIMP, conflict_info->specific_info.cat_item_info.is_cimp);
			RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, conflict_info->specific_info.cat_item_info.prog_size_kb);

			stat = RCM_DB_PROVIDER_GetEventHndlForEventId(db_handle, conflict_info->specific_info.cat_item_info.program_id, &prog_handle);
			XERR_OK_AB(stat);

			stat = RCM_DB_PROVIDER_GetBool(db_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &is_cimp);
			XERR_OK_AB(stat);

			if ( XTRUE == is_cimp)
			{
				XLOCATOR_IP_PROGRAM ip_loc_ref;

				XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(conflict_info->specific_info.cat_item_info.locator, &ip_loc_ref);

				blob_data.data = (XUCHAR *)&ip_loc_ref;
				blob_data.length = sizeof(XLOCATOR_IP_PROGRAM);
				RCM_INTERNAL_DB_SetBlob (db_handle, 0, E_XCATALOG_PROP_LOCATOR_IP_PROGRAM, &blob_data);

				stat = RCM_PROJ_CreateDummyJob( E_RCM_JOB_TYPE_CDL,
												conflict_info->specific_info.cat_item_info.program_id,
												rcm_xclient_id,
												&p_dbc->initiating);
				XERR_OK_AB(stat);

			}

#endif
			
			if ( XFALSE == is_cimp)
			{
				RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_DURATION, conflict_info->specific_info.cat_item_info.duration);
				RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE);
				RCM_INTERNAL_DB_SetBool(db_handle, 0, E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE);
				RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_UNDEF);
				RCM_INTERNAL_DB_SetNumber (db_handle, 0, E_XCATALOG_PROP_DISK_QUOTA_ID, conflict_info->additional_info.disk_info.quota_id);

				blob_data.data = (XUCHAR *)(conflict_info->specific_info.cat_item_info.locator);
				blob_data.length = sizeof(XLOCATOR);
				RCM_INTERNAL_DB_SetBlob (db_handle, 0, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &blob_data);

				stat = RCM_PROJ_CreateDummyJob( E_RCM_JOB_TYPE_RECORDING,
												conflict_info->specific_info.cat_item_info.program_id,
												p_info->construction_info.external_info.client,
												&temp_job_handle);
				XERR_OK_AB(stat);

				p_dbc->initiating = temp_job_handle;
				
				p_dbc->is_temp_job_created = XTRUE;

			}
		}
		else
		{
#ifdef XTVSER_FEATURE_PDL
			{
				XCATHANDLE		db_handle;
				XPROGHANDLE		prog_handle;
				XPROGRAM_ID		id = conflict_info->specific_info.cat_item_info.program_id;

				stat = RCM_PROJ_GetCatalogHandle(&db_handle);
				XERR_OK_AB(stat);

				stat = RCM_DB_PROVIDER_GetEventHndlForEventId(db_handle, conflict_info->specific_info.cat_item_info.program_id, &prog_handle);
				XERR_OK_AB(stat);
				
				stat = RCM_DB_PROVIDER_GetBool(db_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &is_cimp);
				XERR_OK_AB(stat);

				if ( XTRUE == is_cimp)
				{
					stat = RCM_PROJ_CreateDummyJob( E_RCM_JOB_TYPE_CDL,
													id,
													rcm_xclient_id,
													&p_dbc->initiating);
					XERR_OK_AB(stat);
				}
			}
#endif /* XTVSER_FEATURE_PDL */		
		
			if (XFALSE == is_cimp)
			{
				stat = RCM_PROJ_FindJobByProgID(
					conflict_info->specific_info.cat_item_info.program_id,
					&p_dbc->initiating);
				XERR_OK_AB(stat);
			}
		}
		
		XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG , 
			"Job handle 0x%x prog_id %d", p_dbc->initiating,
			conflict_info->specific_info.cat_item_info.program_id);

		/* Initialize initiating job's query handle and resolver */
		p_dbc->initiating_query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
		p_dbc->resolver = p_info->construction_info.external_info.client;

		XDEBUG_ASSERT(p_dbc->initiating != XRCM_JOB_HANDLE_ILLEGAL);
		XDEBUG_ASSERT(p_dbc->resolver != XCLIENT_ILLEGAL_ID);

		stat = DBC_IsValid(p_conflict, &is_valid);
		XERR_OK_AB(stat);

		if(!is_valid)
		{
			p_dbc->resolver = XCLIENT_ILLEGAL_ID;
			if(!is_cimp&& 
				0xFFFFFFFE != conflict_info->specific_info.cat_item_info.program_id)
			{
				p_dbc->initiating = XRCM_JOB_HANDLE_ILLEGAL;
			}
		}
	}
	
	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_dbc->initiating = XRCM_JOB_HANDLE_ILLEGAL;
		p_dbc->resolver = XCLIENT_ILLEGAL_ID;
	}

#ifdef XTVSER_FEATURE_RCM_DBC_DISABLE
	/* Disabling disk booking conflict for full disk testing */
	p_dbc->initiating = XRCM_JOB_HANDLE_ILLEGAL;
	p_dbc->resolver = XCLIENT_ILLEGAL_ID;

	XDEBUG_ERROR_0(0u, "Disk booking conflict is disabled in this version for full disk testing");
	stat = X_OK;
#endif /* XTVSER_FEATURE_RCM_DBC_DISABLE*/

	return stat;


}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_DESTRUCT(_in_ CONFLICT *p_conflict)
/*!<
  \Description: The conflict's destructor.
  \Parameters: 
      \- p_conflict : Pointer to the conflict.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_DESTRUCT)

	XSTATUS				stat = X_OK;
	DISK_BOOK_CONFLICT	*p_dbc = DBC_DOWNCAST(p_conflict);
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB				*p_job;
	
	if (p_dbc->initiating != XRCM_JOB_HANDLE_ILLEGAL)
	{
		stat = JOBS_GetJobByHandle(p_dbc->initiating, &p_job);
		/* It might be that the conflict is released after the intiator job is alerady destroyed*/
		if( stat != XSTATUS_OK_NO_SUCH_JOB )
		{
			stat = JOB_GetType(p_job, &job_type);
			XERR_OK_AB(stat);

			if(job_type == E_RCM_JOB_TYPE_CDL)
			{
				/* Destroy the dummy cdl job that was cerated in the conflict*/
				XDEBUG_LOW_REPORT_1(0u, "Dummy CDL job 0x%x is destroyed", p_dbc->initiating);
				JOBS_DestroyJob(p_dbc->initiating);
			}
			else if (job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				if(p_dbc->is_temp_job_created)
				{
					XDEBUG_LOW_REPORT_1(0u, "Initiation job to destruct [0x%x]", p_dbc->initiating);
					stat = JOBS_DestroyJob (p_dbc->initiating);
					XERR_OK_AB(stat);
					p_dbc->is_temp_job_created = XFALSE;
					p_dbc->initiating = XRCM_JOB_HANDLE_ILLEGAL;
				}
			}
		}
		else {
			/* initiating job was already destroyed. still should return X_OK */
			XDEBUG_LOW_REPORT_1(0u, "Initiating job 0x%x was already destroyed. ignoring it.", p_dbc->initiating);
			stat = X_OK;
		}
	}
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_UPDATE(
						   _in_	CONFLICT				*p_conflict,
						   _in_out_	EXTENDED_CONFLICT_INFO	*p_info)
/*!<
  \Description: Notifies the conflict about an update
  \Parameters: 
      \- p_conflict : Pointer to the conflict.
      \- p_info : Information about the update.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;
	p_rcm_un_used_var = (char*)p_info;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_IS_OPEN(
							_in_	CONFLICT	*p_conflict,
							_out_	XBOOL		*p_is_open)
/*!<
  \Description: Asks the conflict whether it is open. Negative answer means
  that conflict can be destroyed.
  \Parameters: 
      \- p_conflict : Pointer to the conflict.
      \- p_is_open : True if the conflict is open.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_IS_OPEN)

	XSTATUS				stat = X_OK;
	DISK_BOOK_CONFLICT	*p_dbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_is_open);

	p_dbc = DBC_DOWNCAST(p_conflict);

	*p_is_open = XFALSE;
	if(p_dbc->resolver != XCLIENT_ILLEGAL_ID)
	{
		*p_is_open = XTRUE;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_GET_INFO(
							 _in_	CONFLICT			*p_conflict,
							 _out_	CONFLICT_INFO	*p_info)
/*!<
  \Description: Implements 37 GetConflictInfo. 
  
  See XRCM_GetConflictInfo in xtv1_037.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_GET_INFO)

	XSTATUS				stat = X_OK;
	DISK_BOOK_CONFLICT	*p_dbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

	p_dbc = DBC_DOWNCAST(p_conflict);

    p_info->conflict_type = E_XRCM_TYPE_DISK_BOOKING;

	stat = XRCM_GetCatalogItemProgId(p_dbc->initiating,
		&p_info->specific_info.cat_item_info.program_id);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_GET_STRING_INFO(
									_in_	CONFLICT			*p_conflict,
									_out_	char				*p_string_info)
/*!<
\Description: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_GET_STRING_INFO)

	XSTATUS				stat = X_OK;
	DISK_BOOK_CONFLICT	*p_dbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_string_info);

	p_dbc = DBC_DOWNCAST(p_conflict);

	sprintf(p_string_info, "id: 0x%lx(DBC) | client: %ld | initiating: %ld | %d cycles", p_conflict->external_handle, 
		p_dbc->resolver, p_dbc->initiating, (p_conflict->num_of_cycles)++);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_GET_RESOLUTION_BUFFER(
	_in_		CONFLICT				*p_conflict,
	_out_		RESOLUTION				*p_resolution)
/*!<
	\Description: See conflict.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_GET_RESOLUTION_BUFFER)

	XSTATUS stat = X_OK;

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;
	p_rcm_un_used_var = (char*)p_resolution;

	/* To avoid memory corruption */
	*p_resolution = DummyResolution;

	if (ResolutionInUse == XTRUE)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	ResolutionInUse = XTRUE;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_RELEASE_RESOLUTION_BUFFER(
	_in_		CONFLICT				*p_conflict,
	_out_		RESOLUTION				*p_resolution)
/*!<
	\Description: See conflict.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_RELEASE_RESOLUTION_BUFFER)

	XSTATUS stat = X_OK;

	
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;
	p_rcm_un_used_var = (char*)p_resolution;

	if (ResolutionInUse == XFALSE)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	ResolutionInUse = XFALSE;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_IS_RESOLVED(
	_in_		CONFLICT				*p_conflict,
	_out_		XBOOL					*p_is_valid)
/*!<
  \Description: See conflict.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_IS_RESOLVED)

	XSTATUS stat = X_OK;
	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;
	
	XDEBUG_ASSERT(p_is_valid);

	*p_is_valid = XFALSE;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_RELEASE_HANDLE(
								   _in_	CONFLICT	*p_conflict,
								   _in_	XCLIENT_ID	client,
								   _out_	XBOOL		*p_unregister)
/*!<
  \Description: Notifies the conflict that a handle of this conflict was released.
  The conflict needs to tell whether it can be unregistered from the CM as result
  of this releasing. 

  See conflict.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_RELEASE_HANDLE)

	XSTATUS				stat = X_OK;
	DISK_BOOK_CONFLICT	*p_dbc;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_unregister);

	p_dbc = DBC_DOWNCAST(p_conflict);

	*p_unregister = XFALSE;
	if(p_dbc->resolver == client)
	{
		p_dbc->resolver = XCLIENT_ILLEGAL_ID;
		*p_unregister = XTRUE;
	}

	return stat;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_IsValid (
		_in_		CONFLICT				*p_conflict,
		_out_		XBOOL					*is_valid)
/*!<
  \Description:   Check whether a Disk Booking Conflict is valid.

  See conflict.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DBC_IsValid)

	XSTATUS stat = X_OK;
    RCM_JOB     *p_job;
	RCM_JOB_TYPE		job_type;
    XQUOTA_ID   quota_id;
	int	i;
	RCM_RESOURCE_INSTANCE_ID quotaInstanceIds[MAX_CONCURRENT_DISKS];
	int			numInstances;

	/* Resource Query to check if booking is allowed */
	RM_RESOURCE_QUERY resource_query;

	DISK_BOOK_CONFLICT *p_conf = (DISK_BOOK_CONFLICT*)p_conflict;

	XBOOL is_enough_space_for_booking = XFALSE;
	XBOOL is_booking_allowed = XTRUE;

	/* Denote whether initiating job is relevant for Disk Booking Conflict */
	XBOOL is_initiating_relevant = XFALSE;

	/* Init return value */
	*is_valid = XFALSE;

	/* Sift irrelevant jobs */
	stat = IsInitiatingJobRelevant(p_conf, &is_initiating_relevant);
	XERR_OK_AB(stat);

	if (is_initiating_relevant == XTRUE)
	{

        stat = JOBS_GetJobByHandle(p_conf->initiating, &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetAssociatedStorage(p_job, &quota_id);
        XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		/* Init resource query */
		
		if ( job_type == E_RCM_JOB_TYPE_CDL )
		{
			resource_query.query_type =	E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_RESERVATION;
		}
		else
		{
			resource_query.query_type =	E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_BOOKING;
		}
		resource_query.quota_id = quota_id;
		resource_query.query_info.booking_job = p_conf->initiating;

		/* Query only disk-instances which belong to the specific quota-id */  
		XDEBUG_HIGH_REPORT_0(0u, "Checking for enough space for booking on the relevant quota parts");
		stat = DF_GetActiveInstancesForQuota(quota_id, quotaInstanceIds, &numInstances);
		XERR_AB((stat == X_OK) && (numInstances > 0) && (numInstances <= MAX_CONCURRENT_DISKS));

		for (i = 0; i < numInstances; i++) 
		{
			/* Check for conflict situation */
			stat = RM_GetResourceInstanceInfo
				(F_RCM_RESOURCE_TYPE_DISK, quotaInstanceIds[i],
				RCM_SINGLE_HOST, &resource_query);
			XERR_AB (stat == X_OK);

			is_enough_space_for_booking = resource_query.result.is_enough_space_for_booking;
			if (resource_query.result.is_enough_space_for_booking) {
				/* if at least one disk instance returned true - it's enough */
				break;
			}
		}

        stat = IsBookingAllowed(p_conf,
                                quota_id,
                                is_enough_space_for_booking,
                                &is_booking_allowed);
		XERR_OK_AB(stat);

		*is_valid = CAST2BOOL(is_booking_allowed == XFALSE);
	} /* If -----> is_initiating_relevant == XTRUE */

	XDEBUG_HIGH_REPORT_1(0u, "*is_valid = %d ", *is_valid);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_QueryInit (
	_in_ CONFLICT			*p_conflict,
	_in_ XRCM_QUERY_TYPE    type,
	_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
	_in_			XRCM_SESSION_HANDLE		session_handle,
	_in_ XRCM_QUERY_HANDLE  query_handle)
{
    XSTATUS stat = X_OK;
	DISK_BOOK_CONFLICT *p_conf = (DISK_BOOK_CONFLICT*)p_conflict;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = session_handle;

	if (type == E_XRCM_QUERY_TYPE_INITIATING_JOBS)
	{
        p_conf->initiating_query_handle = query_handle;
	}
    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_QueryTerm (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle)
{
	DISK_BOOK_CONFLICT *p_dbc = DBC_DOWNCAST(p_conflict);

    if (p_dbc->initiating_query_handle == query_handle)
	{
		/* Initialize initiating job's query handle */
		p_dbc->initiating_query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
		return X_OK;
	}

    return X_ERROR;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DBC_QueryGetNextJobs (
                        _in_        CONFLICT                *p_conflict,
                        _in_        XRCM_SESSION_HANDLE     session_handle,
                        _in_        XRCM_QUERY_HANDLE       query_handle,
                        _in_out_    XRCM_JOB_SET            *p_jobs)
{
    XDEBUG_DEFINE_FUNC(DBC_QueryGetNextJobs)

	DISK_BOOK_CONFLICT *p_conf = (DISK_BOOK_CONFLICT*)p_conflict;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = session_handle;

	XDEBUG_ASSERT(p_conflict);

    p_jobs->is_all = XTRUE;
    p_jobs->actual_num_jobs = 0;

    if(p_conf->initiating_query_handle == query_handle)
	{
		XDEBUG_ASSERT(p_jobs);
		XDEBUG_ASSERT(p_jobs->p_jobs);
		XDEBUG_ASSERT(p_jobs->max_jobs > 0);

        p_jobs->p_jobs[0] = p_conf->initiating;
		p_jobs->is_all = XTRUE;
		p_jobs->actual_num_jobs = 1;
	}

    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS IsBookingAllowed(
				_in_		DISK_BOOK_CONFLICT			*p_conf,
                _in_        XQUOTA_ID                   quota_id,
				_in_		XBOOL						is_enough_space, 
				_out_		XBOOL						*p_is_booking_allowed)
/*!<
  \Description: Check if according to system state and free disk 
				space booking is allowed.
  \Parameters: 
      \- p_conf : The Disk Booking Conflict
      \- is_enough_space : True if there is enough disk space to allow booking.
						   False otherwise.
      \- p_is_booking_allowed : True whether system state allows booking, 
								False otherwise.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsBookingAllowed)

	XSTATUS				stat = X_OK;

	XSTATUS				itr_stat = X_ERROR;

	XDEL_MODE			disk_mode = E_XDEL_MODE_LAST;

	XBOOL				is_manual = XFALSE;

    OBC_READ_ITERATOR	jobs_itr = XNULL;

    XRCM_JOB_HANDLE		job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB				*p_job = XNULL;
    int					num_returned = 0;
    XBOOL				is_dirty = XTRUE;

	XBOOL				is_stored_rec_job = XFALSE;
	XBOOL				is_deletable = XFALSE;

	XBOOL				is_stored_rec_existing = XFALSE;
	XBOOL				is_rec_on_quota_existing = XFALSE;

	OBC					obc = XNULL;
	RCM_JOB_TYPE		job_type;

#ifdef XTVSER_FEATURE_RESOLVE_PDL_DISKBOOKCONFLICT
	XULONG					p_job_size;
	RCM_RESOURCE_INSTANCE_ID	p_disk_ids_array[MAX_DISK_IDS]={0};
	int num_instances=0;
#endif
	/* Init return value */
	*p_is_booking_allowed = XTRUE;

	stat = JOBS_GetJobByHandle(p_conf->initiating, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType (p_job, &job_type);
	XERR_OK_AB(stat);

	if( (E_RCM_JOB_TYPE_CDL == job_type) && (XFALSE == is_enough_space))
	{
		*p_is_booking_allowed = XFALSE;
		
#ifdef XTVSER_FEATURE_RESOLVE_PDL_DISKBOOKCONFLICT
		stat = GetJobSize(p_conf->initiating,&p_job_size);
		XERR_OK_AB(stat);

		stat = DF_GetActiveInstancesForQuota(quota_id,p_disk_ids_array,&num_instances);
		XERR_OK_AB(stat);

		stat = ResolveConflictForPDL(quota_id, *p_disk_ids_array,p_job_size);
		if(stat == X_OK)
		{
			*p_is_booking_allowed = XTRUE;
		}
		stat = X_OK;
#endif
	}
	else
	{
		/* Get disk mode */
		stat = XSETUP_GetDeletionMode(&disk_mode);
		XERR_OK_AB(stat);

		is_manual = CAST2BOOL(disk_mode == E_XDEL_MODE_MANUAL);

		if (is_enough_space == XFALSE)
		{
			if (is_manual == XTRUE)
			{
				*p_is_booking_allowed = XFALSE;
			}
			else
			{
				/* Check if all stored jobs have the "Keep" property set */

				stat = RCM_CONTEXT_GetCurrentOBC(&obc);
				XERR_OK_AB(stat);

				itr_stat = OBC_View_GetFilteredIterator(obc, OBC_DEFAULT_VIEW,
														(void*)&quota_id,
														DISK_FilterByQuota,
														&jobs_itr);
				stat = itr_stat;
				XERR_OK_AB(stat);

				stat = OBC_Iterator_GetNext (jobs_itr, 1 /* num_next */, 
					(OBC_OBJECT_HANDLE*)&job_handle, &num_returned, &is_dirty);
				XERR_OK_AB(stat);
				
				while (num_returned > 0)  
				{
					is_rec_on_quota_existing = XTRUE;

					/* Sanity check */
					XDEBUG_ASSERT( (num_returned == 1) && (is_dirty == XFALSE) );

					stat = JOBS_GetJobByHandle (job_handle, &p_job);
					XERR_OK_AB(stat);

					stat = IsStoredRec(p_job, &is_stored_rec_job);
					XERR_OK_AB(stat);

					if (is_stored_rec_job == XTRUE)
					{
						is_stored_rec_existing = XTRUE;

						stat = IsDeletable(p_job, &is_deletable);
						XERR_OK_AB(stat);

						if (is_deletable == XTRUE)
						{
							/* Found a stored recording which may be deleted
							under this conflict - booking is allowed */
							XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , 
								"Found deletable stored recording 0x%x", job_handle);
							break;
						}
					}

					stat = OBC_Iterator_GetNext (jobs_itr, 1 /* num_next */,
						(OBC_OBJECT_HANDLE*)&job_handle, &num_returned, &is_dirty);
					XERR_OK_AB(stat);

				} /* while ---> (num_returned > 0) */

				if ( (is_rec_on_quota_existing == XTRUE) &&
					 (is_stored_rec_existing == XTRUE) &&
					 (is_deletable == XFALSE) )
				{
					/* Stored recordings exist, but there is no stored event that
					may be deleted under this conflict */
					*p_is_booking_allowed = XFALSE;
				}

			} /* else  ---> (is_manual == XFALSE) */

		} /* if ---> (is_enough_space == XFALSE) */
	} /* else */

	XDEBUG_EXIT_POINT;
	if (itr_stat == X_OK)
	{
		/* Cleanup */
		itr_stat = OBC_View_ReleaseIterator (jobs_itr);
		stat = (itr_stat != X_OK) ? itr_stat : stat;
	}
	return stat;
}


#ifdef XTVSER_FEATURE_RESOLVE_PDL_DISKBOOKCONFLICT // CR - Resolve the PDL Booking disk conflict in auto mode

PRVFUNC XSTATUS DBC_IsDeletable(	RCM_JOB	*p_job ,XBOOL *isDeletable)
{
	XDEBUG_DEFINE_FUNC(DBC_IsDeletable)

	XSTATUS stat = X_OK;
	XBOOL is_playout;
	XBOOL is_keep = XFALSE;

	stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &is_playout);
	XERR_OK_AB(stat);

	/* Events set to "Keep" */
	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_KEEP, PROP_USE_ILLEGAL, &is_keep);
	XDEBUG_HIGH_REPORT_1(0u, "Job %s keep", (is_keep == XTRUE) ? "is" : "is not");
	XERR_AB (stat == X_OK);

	/* Set ignore flag if job is currently playing	or Keep or ppv or OPPV*/
	*isDeletable = !(is_playout|is_keep );
	XDEBUG_EXIT_POINT;
}

PRVFUNC XSTATUS ResolveConflictForPDL(	_in_	XQUOTA_ID quota_id,
												_in_	RCM_RESOURCE_INSTANCE_ID disk_instance_id,
												XULONG job_size)
{
	XDEBUG_DEFINE_FUNC(ResolveConflictForCSER)
	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE job_handle;
	XRCM_JOB_HANDLE jobs_to_delete[MAX_JOBS_TO_DELETE]={0};	
	int num_returned = 1;
	XBOOL is_dirty = XFALSE;
	XBOOL isDeletable = XFALSE;
	RCM_JOB	*p_job = XNULL;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	long free_space_required = 0;
	int num_jobs_to_del = 0,i=0;
	XULONG free_space_in_kb = 0;
	XQUOTA_PART_HANDLE	quota_part_id = XQUOTA_PART_ILLEGAL;
	/* The cancellation info sent to RM to commit resolution */
	RM_COMMIT_RESOLUTION_JOB_INFO	info;
	/* Indicates whether the instruction is valid. */
	XBOOL					is_valid = XFALSE;
	OBC					obc = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	VIEW_REFERENCE		*p_ref_addr = XNULL;
	QUOTA_FILTER_DATA   filter_data;
	XSTATUS             view_enable_stat = X_OK;
	XSTATUS				exit_point_stat = X_OK;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	/* get reference to the desired view into the correct holder */
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LP_RECORDING_TO_DELETE_ID, &p_ref_addr);
	XERR_OK_AB(stat);

	filter_data.quota_id = quota_id;
	filter_data.disk_instance_id = disk_instance_id;
	filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	/* Enable view */
	view_enable_stat = OBC_View_Enable((p_ref_addr)->view, obc,NULL, (void*)&filter_data);
	XERR_AB(stat == X_OK);

	stat = OBC_View_GetIterator(obc, (p_ref_addr)->view, &itr);
	XERR_OK_AB(stat);

	stat = RM_GetDiskQuotaPartId(disk_instance_id, &quota_part_id);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetFreeSizeInKB(quota_part_id, &free_space_in_kb);
	XERR_OK_AB(stat);

	free_space_required =  (free_space_in_kb < job_size) ? (job_size - free_space_in_kb):0 ;//job_size
	

	XDEBUG_LOW_REPORT_3(0u, "Quota Part Id[%d], FreeSpace[%d] expected size in KB[%lu]\n", quota_part_id, free_space_in_kb, free_space_required);

	stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
	XERR_OK_AB(stat);

	while ( (free_space_required > 0) && (num_returned > 0) )
	{

		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(E_RCM_JOB_TYPE_RECORDING == job_type);

		stat = DBC_IsDeletable(p_job, &isDeletable);
		XERR_OK_AB(stat);

		stat = JOB_GetProp(p_job, E_REC_PROP_PROG_SIZE, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);

		if(free_space_required > 0)
		{
			if(isDeletable == XTRUE)
			{
				free_space_required -= (int)job_prop_val.value.ulongVal;
				jobs_to_delete[num_jobs_to_del++] = job_handle;
				XDEBUG_LOW_REPORT_2(0u, "\n job_handle = %x size of job included for deletion KB %d\n",job_handle,job_prop_val.value.ulongVal);

			}
		}
		else
		{
			break;
		}
		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);
	} /* while */

	if((free_space_required <= 0)&&(jobs_to_delete[0]))
	{
		for(i=0;i<num_jobs_to_del;i++)
		{
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(jobs_to_delete[i],E_RCM_JOB_FAIL_REASON_DISK_DELETE,XNULL,0,E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,&info,&is_valid);
			XERR_AB (stat == X_OK);
	
			/* Commit resolution via RM */
			stat = RM_CommitResolution(&info);
			XERR_AB (stat == X_OK);
			stat = RM_CompleteResolution();	
			XERR_AB (stat == X_OK);
		}
	}
	stat = XQUOTA_GetFreeSizeInKB(quota_part_id, &free_space_in_kb);
	XDEBUG_LOW_REPORT_2(0u, "After resolving :  FreeSpace[%l] additional space required in KB[%l]\n", free_space_in_kb, free_space_required);

	XDEBUG_EXIT_POINT;
	if (itr != XNULL)
	{
		/* Need to release the iterator */
		exit_point_stat = OBC_View_ReleaseIterator(itr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
	}

	if(p_ref_addr != NULL)
	{
		/* disable view */
		exit_point_stat = OBC_View_Disable((p_ref_addr)->view);
	}

	stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;

	/* release of the parent is not required since it must be shared */
	if(p_ref_addr != XNULL)
	{
		/* release reference */
		exit_point_stat = VIEWS_MANAGER_ReleaseViewReference(p_ref_addr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
	}
	p_ref_addr = XNULL;
	if(free_space_required > 0)
		stat = X_ERROR;

	XDEBUG_LOW_REPORT_1(0u, "ResolveConflictForPDL: EXIT stat=%d\n", stat);

	return stat;
}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsStoredRec(
				_in_		RCM_JOB						*p_job,
				_out_		XBOOL						*p_is_stored_rec_job)
/*!<
  \Description: Returns XTRUE if job is a stored reocrding job, XFALSE otherwise.
  \Parameters:
      \- p_job : Job to check
      \- p_is_stored_rec_job : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsStoredRec)

	XSTATUS stat = X_OK;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;

	*p_is_stored_rec_job = XFALSE;

	stat = JOB_GetType (p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_STORED, PROP_USE_ILLEGAL, p_is_stored_rec_job);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsDeletable(
				_in_		RCM_JOB						*p_job,
				_out_		XBOOL						*p_is_deletable)
/*!<
  \Description: Assumes given job is a recording job and checks whether it 
				is currently playing or maintains the "Keep" or "Copy" properties 
				or if it is a CA viewed PPV event.
				If it is one of the above then program is not deletable (In 
				this particular conflict type) and XFALSE will be returned,
				otherwise XTRUE is returned.
  \Parameters: 
      \- p_job : Job to check 
      \- p_is_deletable : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsDeletable)

	/* Eitan: implementation corrected. See CQ 65989. */
	
	XSTATUS stat = X_OK;
	RCM_JOB_TYPE job_type;

	XBOOL is_playing = XFALSE;
	XBOOL is_keep = XFALSE;
	XBOOL is_copy = XFALSE;
	XBOOL ca_viewed = XFALSE;
	XBOOL viewed = XFALSE;
	XBOOL is_viewed = XFALSE;
	XBOOL is_ppv = XFALSE;
	/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	XBOOL is_oppv = XFALSE;

	*p_is_deletable = XFALSE;

	stat = JOB_GetType (p_job, &job_type);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT (job_type == E_RCM_JOB_TYPE_RECORDING);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &is_playing);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_KEEP, PROP_USE_ILLEGAL, &is_keep);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_COPY, PROP_USE_ILLEGAL, &is_copy);
	XERR_OK_AB(stat);

    /* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &is_oppv);
	XERR_OK_AB(stat);
	
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &is_ppv);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_VIEWED, PROP_USE_ILLEGAL, &viewed);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_CA_VIEWED, PROP_USE_ILLEGAL, &ca_viewed);
	XERR_OK_AB(stat);

	is_viewed = CAST2BOOL(viewed || ca_viewed);

#ifdef XTVSER_FEATURE_RCM_VIEWED_PPV_IN_LOWER_PRIORITY_GROUP 
	*p_is_deletable = CAST2BOOL( ! ( is_playing || is_keep || is_copy || ((is_oppv)&&(!is_viewed)) || (is_ppv && is_viewed) ));
#else
	*p_is_deletable = CAST2BOOL( ! ( is_playing || is_keep || is_copy || is_oppv || (is_ppv && is_viewed) ));
#endif
	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsInitiatingJobRelevant(
				_in_		DISK_BOOK_CONFLICT			*p_conf,
				_out_		XBOOL						*p_is_relevant)
/*!<
  \Description: Returns XTRUE if conflict's initiating job is relevant
				for checking disk booking conflicts, XFALSE otherwise.
  \Parameters:
      \- p_conf : Conflict to check
      \- p_is_relevant : See description
  \Returns: X_OK or X_ERROR if some error occured.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsInitiatingJobRelevant)
	XSTATUS				stat = X_OK;

	RCM_JOB				*p_job = XNULL;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	REC_JOB_STRATEGY	strategy = E_REC_JOB_STRATEGY_UNDEF;
	/* Job property accessor */
	RCM_JOB_PROPERTY_VALUE	prop_val;
	XBOOL				is_reminder = XFALSE;
	XBOOL				is_past_event = XFALSE;
	XBOOL				is_oc_disk_assigned = XFALSE;

	/* Resource association data */
	JOB_ASSOCIATION_WITH_RESOURCE	association_info; 

	/* Initialize return value */
	*p_is_relevant = XFALSE;

	stat = JOBS_GetJobByHandle(p_conf->initiating, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		/* CQ 65674 */
		stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
		XERR_OK_AB(stat);
		is_reminder = CAST2BOOL(strategy == E_REC_JOB_STRATEGY_REMINDER);

		/* CQ 66831 */
		/* If the initiating job is a past event then a disk booking conflict 
		should not be raised */
	    stat = JOB_GetProp (p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);
        is_past_event = CAST2BOOL(prop_val.value.ucharVal > E_RECORD_STATE_BODY);

		/* If the initiating job already has OC disk it should not cause
		a disk booking conflict (E.g. in a FG to BG scenario in DD) .*/
		association_info.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		association_info.use_type = E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
		association_info.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		association_info.num_states = 1;
		stat = JOB_IsAssociatedWithResource(p_job, &association_info, 
			&is_oc_disk_assigned, XNULL, XNULL);
		XERR_OK_AB(stat);

		*p_is_relevant = CAST2BOOL( (is_reminder == XFALSE) && 
						   (is_past_event == XFALSE) &&
						   (is_oc_disk_assigned == XFALSE) );
		
	}
	else if ( job_type == E_RCM_JOB_TYPE_CDL )
	{
		*p_is_relevant = XTRUE;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


