/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of a Disk
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "conflict.h"
#include "conflict_session.h"
#include "conflict_query.h"
#include "conflict_private.h"
#include "rcm_proj_defs.h"
#include "disk_save_conf.h"
#include "rm_api.h"
#include "resolve_instructions.h"
#include "recording_job.h"
#include "resource_uses.h"
#include "disk_resource_instance.h"
#include "disk_resource_factory.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Debug information */
XDEBUG_DEFINE_FILE("disk_save_conf.c", RCM)

#define DSC_DOWNCAST(p_conf)    ((DISK_SAVE_CONFLICT *)p_conf)

/* buffer for jobs set offered for deletion when saving pVOD to user quota */
typedef struct _JOB_HANDLES_BUFF {
    XRCM_JOB_HANDLE  buff[MAX_QUOTA_LP_VIEW_SIZE];
    XBOOL            is_free;
} JOB_HANDLES_BUFF;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* allocate a buffer for deleted jobs set for each possible UI */
static JOB_HANDLES_BUFF SaveOfferBuff[MAX_CLIENT_INSTANCES];

/* Indicates the current system mode.
The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK rcm_current_mode;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* Disk Save Conflict virtual functions implementation */
PRVFUNC XSTATUS DSC_CONSTRUCT(_in_out_  CONFLICT                    *p_conflict,
                              _in_      CONFLICT_CONSTRUCTION_INFO  *p_info);

PRVFUNC XSTATUS DSC_DESTRUCT(_in_out_ CONFLICT *p_conflict);

PRVFUNC XSTATUS DSC_UPDATE(_in_     CONFLICT                *p_conflict,
						   _in_out_	EXTENDED_CONFLICT_INFO	*p_info);

PRVFUNC XSTATUS DSC_IS_OPEN(_in_    CONFLICT    *p_conflict,
							_out_	XBOOL		*p_is_open);

PRVFUNC XSTATUS DSC_GET_INFO(_in_   CONFLICT            *p_conflict,
							 _out_	CONFLICT_INFO	*p_info);

PRVFUNC XSTATUS DSC_GET_STRING_INFO(_in_   CONFLICT    *p_conflict,
									_out_	char	*p_string_info);

PRVFUNC XSTATUS DSC_IS_RESOLVED(_in_   CONFLICT         *p_conflict,
                                _out_  XBOOL            *p_is_valid);

PRVFUNC XSTATUS DSC_RELEASE_HANDLE( _in_ CONFLICT    *p_conflict,
								   _in_	XCLIENT_ID	client,
								   _out_	XBOOL		*p_unregister);

PRVFUNC XSTATUS DSC_QueryInit (_in_    CONFLICT             *p_conflict,
                               _in_    XRCM_QUERY_TYPE       query_type,
                               _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
                               _in_    XRCM_SESSION_HANDLE   session_handle,
                               _in_    XRCM_QUERY_HANDLE     query_handle);

PRVFUNC XSTATUS DSC_QueryTerm (_in_    CONFLICT           *p_conflict,
                               _in_    XRCM_QUERY_HANDLE  query_handle);

PRVFUNC XSTATUS DSC_QueryGetNextJobs(
                            _in_       CONFLICT                *p_conflict,
                            _in_       XRCM_SESSION_HANDLE     session_handle,
                            _in_       XRCM_QUERY_HANDLE       query_handle,
                            _in_out_   XRCM_JOB_SET            *p_jobs);

PRVFUNC XSTATUS DSC_GetResolutionBuffer(_in_    CONFLICT     *p_conflict,
                                        _out_   RESOLUTION   *p_resolution);

PRVFUNC XSTATUS DSC_ReleaseResolutionBuffer(_in_    CONFLICT    *p_conflict,
                                            _out_   RESOLUTION  *p_resolution);

PRVFUNC XSTATUS DSC_CommitResolution (
                    _in_        CONFLICT                    *p_conflict,
                    _in_        XRCM_SESSION_HANDLE         session_handle,
                    _in_        XBOOL                       only_if_resolved,
                    _out_       XBOOL                       *p_is_resolved);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS InitConflict(_in_out_   DISK_SAVE_CONFLICT          *p_conf,
                              _in_      CONFLICT_CONSTRUCTION_INFO  *p_info);

PRVFUNC XSTATUS IsRelevant(_in_  DISK_SAVE_CONFLICT          *p_conf,
                           _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
                           _out_   XBOOL                       *p_relevant);

PRVFUNC XSTATUS IsConflictExist (_in_    DISK_SAVE_CONFLICT    *p_conf,
                                 _in_    QUERY_RELEASE_OFFER   *p_release_offer,
                                 _out_   XBOOL                 *is_conflicted);
PRVFUNC XSTATUS PrepareSaveQueryOffer (_in_ DISK_SAVE_CONFLICT   *p_conf);

PRVFUNC XBOOL FilterIsAllowedForDelete(_in_    OBC_OBJECT  obj,
                                       _in_    void        *p_view_data,
                                       _in_    void        *p_specific_data);
PRVFUNC XSTATUS CommitJob(
                    _in_   DISK_SAVE_CONFLICT    *p_conf,
                    _in_   XRCM_JOB_HANDLE      job);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DISK_SAVE_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt)
{
    XDEBUG_DEFINE_FUNC(DISK_SAVE_InitVT)

	memset(p_vt, 0, sizeof(*p_vt));

    p_vt->construct = DSC_CONSTRUCT;
    p_vt->destruct = DSC_DESTRUCT;
    p_vt->update = DSC_UPDATE;
    p_vt->is_open = DSC_IS_OPEN;
    p_vt->is_resolved = DSC_IS_RESOLVED;
    p_vt->get_info = DSC_GET_INFO;
	p_vt->get_string_info = DSC_GET_STRING_INFO;
    p_vt->release_handle = DSC_RELEASE_HANDLE;

    p_vt->query_init = DSC_QueryInit;
    p_vt->query_term = DSC_QueryTerm;
	p_vt->open_query = CONF_COMMON_OpenQuery;
	p_vt->close_query = CONF_COMMON_CloseQuery;
    p_vt->query_get_next_jobs = DSC_QueryGetNextJobs;
	p_vt->query_get_prev_jobs = CONF_COMMON_QueryGetPrevJobs;
	p_vt->query_get_num_jobs = CONF_COMMON_QueryGetNumJobs;

	p_vt->update_resolution = CONF_COMMON_UpdateResolution;
	p_vt->reset_resolution = CONF_COMMON_ResetResolution;
    p_vt->commit_resolution = DSC_CommitResolution;

    p_vt->get_resolution_buffer = DSC_GetResolutionBuffer;
    p_vt->release_resolution_buffer = DSC_ReleaseResolutionBuffer;

	return;
}

/*===========================================================================*/
PUBFUNC void DISK_SAVE_Init(void)
{
    int  i;

    /* Class level initializations */

    for ( i = 0; i < MAX_CLIENT_INSTANCES; i++) {
        SaveOfferBuff[i].is_free = XTRUE;
    }
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_CONSTRUCT(_in_out_   CONFLICT     *p_conflict,
                              _in_       CONFLICT_CONSTRUCTION_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC(DSC_CONSTRUCT)

    XSTATUS              stat = X_OK;
    DISK_SAVE_CONFLICT   *p_conf = DSC_DOWNCAST(p_conflict);
    XBOOL                is_relevant;
    XBOOL                is_conflicted;

    p_conf->initiating_client = XCLIENT_ILLEGAL_ID;

    stat = IsRelevant(p_conf, p_info, &is_relevant);

    if ( ! is_relevant ) {
        /* info not relevant for this conf type, instance will be destroyed */
        return X_OK;
    }

    /* init conflict */
    stat = InitConflict(p_conf, p_info);

    /* Check if conflict situation exists */
    stat = IsConflictExist(p_conf, XNULL, &is_conflicted);
    XERR_OK_AB(stat);

    if ( !is_conflicted) {
        p_conf->initiating_client = XCLIENT_ILLEGAL_ID;
    }
    XDEBUG_LOW_REPORT_1(0u, "is exist %d", is_conflicted);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_DESTRUCT(_in_out_    CONFLICT        *p_conflict)
{
	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

    return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_UPDATE(_in_ CONFLICT                *p_conflict,
						   _in_out_	EXTENDED_CONFLICT_INFO	*p_info)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;
	p_rcm_un_used_var = (char*)p_info;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_IS_OPEN(_in_    CONFLICT    *p_conflict,
							_out_	XBOOL		*p_is_open)
{
    XDEBUG_DEFINE_FUNC(DSC_IS_OPEN)

    DISK_SAVE_CONFLICT   *p_conf = DSC_DOWNCAST(p_conflict);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

    *p_is_open = XFALSE;

    if ( p_conf->initiating_client != XCLIENT_ILLEGAL_ID ) {
        *p_is_open = XTRUE;
    }

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_GET_INFO(_in_   CONFLICT            *p_conflict,
							 _out_	CONFLICT_INFO	*p_info)
{
    XDEBUG_DEFINE_FUNC(DSC_GET_INFO)

    DISK_SAVE_CONFLICT   *p_conf = DSC_DOWNCAST(p_conflict);

    p_info->conflict_type = E_XRCM_TYPE_DISK_SAVE;
    p_info->specific_info.cat_item_info.program_id = p_conf->job_to_save;
    p_info->additional_info.disk_info.quota_id = p_conf->target_quota;
	return X_OK;
}

PRVFUNC XSTATUS DSC_GET_STRING_INFO(_in_   CONFLICT		*p_conflict,
									_out_	char		*p_string_info)
{
	XDEBUG_DEFINE_FUNC(DSC_GET_STRING_INFO)

	XSTATUS				stat = X_OK;
	DISK_SAVE_CONFLICT  *p_conf = DSC_DOWNCAST(p_conflict);

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_string_info);

	sprintf(p_string_info, "id: 0x%lx(DSC) | client: %ld | initiating: 0x%lx | %d cycles", p_conflict->external_handle, 
		p_conf->initiating_client,p_conf->initiating_job, (p_conflict->num_of_cycles)++);

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_IS_RESOLVED(_in_    CONFLICT    *p_conflict,
                                _out_   XBOOL       *p_is_resolved)
{
    XDEBUG_DEFINE_FUNC(DSC_IS_RESOLVED)

    XSTATUS              stat = X_OK;
    DISK_SAVE_CONFLICT   *p_conf = DSC_DOWNCAST(p_conflict);
    XBOOL                isConflicted;

    stat = IsConflictExist(p_conf, XNULL, &isConflicted);
    XERR_OK_AB(stat);
    *p_is_resolved = CAST2BOOL(isConflicted == XFALSE);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_RELEASE_HANDLE(_in_    CONFLICT    *p_conflict,
                                   _in_    XCLIENT_ID  client,
                                   _out_   XBOOL       *p_unregister)
{
    XDEBUG_DEFINE_FUNC(DSC_RELEASE_HANDLE)

    DISK_SAVE_CONFLICT      *p_conf = DSC_DOWNCAST(p_conflict);

    if ( p_conf->initiating_client == client ) {
        p_conf->initiating_client = XCLIENT_ILLEGAL_ID;
        *p_unregister = XTRUE;
    }
    return X_OK;
}


/*===========================================================================*/
PRVFUNC XSTATUS DSC_QueryInit (_in_    CONFLICT             *p_conflict,
                               _in_    XRCM_QUERY_TYPE       query_type,
                               _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
                               _in_    XRCM_SESSION_HANDLE   session_handle,
                               _in_    XRCM_QUERY_HANDLE     query_handle)
{
    XDEBUG_DEFINE_FUNC(DSC_QueryInit)

    XSTATUS                 stat = X_OK;
    QUERY_INIT_DATA         qdata;
    DISK_SAVE_CONFLICT      *p_conf = DSC_DOWNCAST(p_conflict);
    XBOOL                   isConflicted;

    XDEBUG_ASSERT(query_type == E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER ||
                  query_type == E_XRCM_QUERY_TYPE_INITIATING_JOBS);

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = session_handle;
    
	if ( query_type == E_XRCM_QUERY_TYPE_INITIATING_JOBS ) {
        p_conf->initiating_query = query_handle;
        return X_OK;
    }

    /* check that conflict still exist, if not return no jobs */
    stat = IsConflictExist(p_conf, XNULL, &isConflicted);
    XERR_OK_AB(stat);

    if ( ! isConflicted ) {
        /* if conflict no longer relevant init the query data */
        qdata.set.type  = E_QUERY_SET_TYPE_UNDEF;
        qdata.p_data    = XNULL;
        qdata.data_size = 0;
    }
    else {
        /* open view over the stored recordings in the user quota */
        PrepareSaveQueryOffer(p_conf);
        XERR_OK_AB(stat);

        qdata.set.type = E_QUERY_SET_TYPE_LIST;
        qdata.set.src.p_list = &p_conf->delete_offer_set.releasing_jobs;
        qdata.data_size     = 0;
        qdata.filterFunc    = XNULL;
        qdata.p_data        = XNULL;
    }

	stat = QUERY_SetData(query_handle, &qdata);
    XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DSC_QueryTerm (_in_     CONFLICT             *p_conflict,
                               _in_     XRCM_QUERY_HANDLE    query_handle)
{
    XDEBUG_DEFINE_FUNC(DSC_QueryTerm)

    XSTATUS                 stat = X_OK;
    DISK_SAVE_CONFLICT      *p_conf = DSC_DOWNCAST(p_conflict);
    QUERY_INIT_DATA         query_data;

    if ( query_handle == p_conf->initiating_query ) {
        p_conf->initiating_query = XRCM_QUERY_HANDLE_ILLEGAL;
        return X_OK;
    }

	/* Close query iterator */
	stat = QUERY_GetData(query_handle, &query_data);
	XERR_AB(stat == X_OK);

    if ( query_data.set.type == E_QUERY_SET_TYPE_LIST ) {
        /* mark the jobs set buffer as free again */
        SaveOfferBuff[p_conf->buff_entry].is_free = XTRUE;
    }

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DSC_QueryGetNextJobs(
									 _in_		CONFLICT				*p_conflict,
									 _in_		XRCM_SESSION_HANDLE		session_handle,
									 _in_		XRCM_QUERY_HANDLE		query_handle,
									 _in_out_	XRCM_JOB_SET			*p_jobs)
{
	XDEBUG_DEFINE_FUNC(DSC_QueryGetNextJobs)

	XSTATUS                 stat = X_OK;
	DISK_SAVE_CONFLICT      *p_conf = DSC_DOWNCAST(p_conflict);

	if ( query_handle == p_conf->initiating_query ) {
		XDEBUG_ASSERT(p_jobs);
		XDEBUG_ASSERT(p_jobs->p_jobs);
		XDEBUG_ASSERT(p_jobs->max_jobs > 0);

		p_jobs->p_jobs[0] = p_conf->initiating_job;
		p_jobs->is_all = XTRUE;
		p_jobs->actual_num_jobs = 1;
    }
	else{
        stat = CONF_COMMON_QueryGetNextJobs (p_conflict, session_handle,
                                             query_handle, p_jobs);
        XERR_OK_AB(stat);
    }

	XDEBUG_EXIT_POINT;
	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS DSC_GetResolutionBuffer(_in_    CONFLICT     *p_conflict,
                                        _out_   RESOLUTION   *p_resolution)
{
    XDEBUG_DEFINE_FUNC(DSC_GetResolutionBuffer)

    XSTATUS              stat = X_OK;
    DISK_SAVE_CONFLICT   *p_conf = DSC_DOWNCAST(p_conflict);
    int                  slot = 0;

    /* search a free resolution buffer */
    while (p_conf->resolutions_buffer[slot].is_occupied &&
           slot < MAX_CONF_SESSIONS) {
        slot++;
    }

    if ( slot < MAX_CONF_SESSIONS) {
        /* found a free buffer */
        p_conf->resolutions_buffer[slot].is_occupied = XTRUE;
        p_resolution->index = slot;
        p_resolution->jobs_info_arr = p_conf->resolutions_buffer[slot].buffer;
        p_resolution->size = MAX_DISK_SAVE_QUERY_SIZE;
        p_resolution->num_items = 0;
	}
    else {
        /* no free buffer */
        XDEBUG_ASSERT_ZERO("no free resolution");
	}

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_ReleaseResolutionBuffer(_in_    CONFLICT    *p_conflict,
                                            _out_   RESOLUTION  *p_resolution)
{
    XDEBUG_DEFINE_FUNC(DSC_ReleaseResolutionBuffer)

    XSTATUS              stat = X_OK;
    DISK_SAVE_CONFLICT   *p_conf = DSC_DOWNCAST(p_conflict);

    if ( p_resolution->index < 0 || p_resolution->index >= MAX_CONF_SESSIONS ) {
        XDEBUG_ASSERT_ZERO("illegal resolution index");
    }

    p_conf->resolutions_buffer[p_resolution->index].is_occupied = XFALSE;

    XDEBUG_HIGH_REPORT_0(0u, "\n");
    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DSC_CommitResolution (
                    _in_        CONFLICT                    *p_conflict,
                    _in_        XRCM_SESSION_HANDLE         session_handle,
                    _in_        XBOOL                       only_if_resolved,
                    _out_       XBOOL                       *p_is_resolved)
{
    XDEBUG_DEFINE_FUNC(DSC_CommitResolution)

    XSTATUS                 stat = X_OK;
    DISK_SAVE_CONFLICT      *p_conf = DSC_DOWNCAST(p_conflict);
    RESOLUTION              *p_resolution = XNULL;
    QUERY_RELEASE_OFFER     release_offer;
    static XRCM_JOB_HANDLE  jobs_buff[MAX_DISK_SAVE_QUERY_SIZE];
    static XBOOL            release_type_buff[MAX_DISK_SAVE_QUERY_SIZE];
    XBOOL                   isConflicted;
    XBOOL                   delete_allowed;
    RCM_JOB                 *p_job;
    int                     i;

	/* Get resolution from session */
	stat = SESSION_GetResolution(session_handle, &p_resolution);
	XERR_AB(stat == X_OK);


    /* check if conflict not already resolved
      (in DD, another user may have deleted some recording in the meantime) */
    stat = IsConflictExist(p_conf, XNULL, &isConflicted);
    XERR_OK_AB(stat);

    if ( isConflicted == XFALSE ) {
        /* no need to cancel any jobs */
        *p_is_resolved = XTRUE;
        return X_OK;
    }

    XDEBUG_ASSERT( p_resolution->num_items <= MAX_DISK_SAVE_QUERY_SIZE);

    release_offer.releasing_jobs.size = 0;
    release_offer.releasing_jobs.handles_arr = jobs_buff;
    release_offer.release_type_arr = release_type_buff;

    /* copy the list of jobs to be cancelled */
    for ( i = 0; i < p_resolution->num_items; i++) {

        stat = JOBS_GetJobByHandle (p_resolution->jobs_info_arr[i].job, &p_job);
        if (stat != X_OK) {
            /* between update resolution and commit the job may have been deleted
            for some reason */
            XDEBUG_LOW_REPORT_0(0u, "Job no longer exists");
            continue;
        }

        /* if in the meantime a recording property changed so it is not allowed
         * for deletion (played back etc.) remove it from resolution list */
        delete_allowed = FilterIsAllowedForDelete((OBC_OBJECT)p_job, XNULL, XNULL);
        XERR_OK_AB(stat);

        if ( delete_allowed ) {
            /* add the job to be deleted */
            release_offer.releasing_jobs.handles_arr[i] =
                                            p_resolution->jobs_info_arr[i].job;
            release_type_buff[release_offer.releasing_jobs.size] = XTRUE;
            release_offer.releasing_jobs.size++;
        }
    }

    /* check if the resolution resolves the conflict */
    stat = IsConflictExist(p_conf, &release_offer, &isConflicted);
    XERR_OK_AB(stat);

    *p_is_resolved = CAST2BOOL(isConflicted == XFALSE);

    XDEBUG_LOW_REPORT_2(0u, "only_if_resolved %d, is_resolved %d ",
                     only_if_resolved, *p_is_resolved);

    if ( !only_if_resolved || (only_if_resolved && !isConflicted)) {

        for ( i = 0; i < release_offer.releasing_jobs.size; i++) {
            stat = CommitJob(p_conf, release_offer.releasing_jobs.handles_arr[i]);
            XERR_OK_AB(stat);
        }

        stat = RM_CompleteResolution();
        XERR_OK_AB(stat);
    }
    else {
        /* ignore commit action */
        XDEBUG_LOW_REPORT_0(0u, "nothing to be done");
    }

    XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsRelevant(_in_     DISK_SAVE_CONFLICT          *p_conf,
                           _in_     CONFLICT_CONSTRUCTION_INFO  *p_info,
                           _out_    XBOOL                       *p_relevant)
{
    XDEBUG_DEFINE_FUNC(IsRelevant)

    *p_relevant = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf;

	/* DSC is not relevant in live mode */
	if ( (rcm_current_mode == SYSTEM_MODE_FULL_PVR) && (p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL) ) {
        if ( p_info->construction_info.external_info.p_info->conflict_type
                == E_XRCM_TYPE_DISK_SAVE) {
            *p_relevant = XTRUE;
        }
    }

    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS InitConflict(_in_out_   DISK_SAVE_CONFLICT          *p_conf,
                              _in_      CONFLICT_CONSTRUCTION_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC(InitConflict)

    XSTATUS             stat = X_OK;
    CONFLICT_INFO  *p_external;
	RCM_JOB				*p_job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment_set;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;

    p_conf->initiating_query = XRCM_QUERY_HANDLE_ILLEGAL;
    p_conf->initiating_client = p_info->construction_info.external_info.client;

    p_external = p_info->construction_info.external_info.p_info;

    p_conf->target_quota = p_external->additional_info.disk_info.quota_id;

    p_conf->target_quota_part_handle = p_external->additional_info.disk_info.quota_part_handle;
    stat = RCM_PROJ_FindJobByProgID(
                    p_external->specific_info.cat_item_info.program_id,
                    &p_conf->job_to_save);
    XERR_OK_AB(stat);

	p_conf->initiating_job = p_conf->job_to_save;

    /*in case of DSC opened for internal disk the quota part handle will be ILLEGAL
    which means that we need to find the disk resource instance id for the same disk(internal disk)*/
    if(p_conf->target_quota_part_handle == XQUOTA_PART_ILLEGAL)
    {
	/* Find the disk-instance assigned to the job */
	stat = JOBS_GetJobByHandle(p_conf->job_to_save, &p_job);
	XERR_AB( stat==X_OK );
	stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
	XERR_AB( stat==X_OK );

	resource_id.host_id = RCM_SINGLE_HOST;
	resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	stat = RESOURCES_SET_FindResource(&assignment_set, &resource_id, &p_resource );
	XERR_AB( (stat==X_OK) && (p_resource != XNULL) );

	/* Find the disk-instance of the user-quota on the job's physical disk */
	stat = DF_GetInstanceOnSameDisk(p_resource->resource_identifier.instance_id, XQUOTA_ID_USER, &p_conf->target_instance_id);
	XERR_OK_AB(stat);
    }
    /*in case of ehdd content transfer, DSC will be opened for external disk, quota part handle 
    will be set by the clients, based on which we need to find the external disk's resource instnace id*/
    else
    {
        stat = DF_GetInstanceOnDifferntDisk(p_conf->target_quota_part_handle, p_conf->target_quota, &p_conf->target_instance_id);
       	XERR_OK_AB(stat);
    }
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsConflictExist (_in_    DISK_SAVE_CONFLICT    *p_conf,
                                 _in_    QUERY_RELEASE_OFFER   *p_release_offer,
                                 _out_   XBOOL                 *is_conflicted)
{
    XDEBUG_DEFINE_FUNC(IsConflictExist)

    XSTATUS             stat = X_OK;
    RM_RESOURCE_QUERY   resource_query;

    resource_query.query_info.p_offer = p_release_offer;
    resource_query.quota_id = p_conf->target_quota;
    resource_query.job_to_check = p_conf->job_to_save;
    resource_query.query_type = E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_SAVE;

	*is_conflicted = XTRUE;
    /* Check if there is enough space for requested job on user-quota*/
	/* The relevant disk-instance is the current job's disk, so querying only this specific disk-instances */
	XDEBUG_ASSERT(p_conf->target_instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL);
	stat = RM_GetResourceInstanceInfo(F_RCM_RESOURCE_TYPE_DISK,
		p_conf->target_instance_id,
		RCM_SINGLE_HOST,
		&resource_query);
	XERR_OK_AB(stat);

	*is_conflicted = resource_query.result.is_conflicted;

    XDEBUG_LOW_REPORT_1(0u, "conflict test %d", *is_conflicted);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CommitJob(
                    _in_   DISK_SAVE_CONFLICT    *p_conf,
                    _in_   XRCM_JOB_HANDLE      job)
{
    XDEBUG_DEFINE_FUNC(CommitJob)

    XSTATUS                       stat = X_OK;
	RM_COMMIT_RESOLUTION_JOB_INFO info;
    XBOOL                         is_valid;

	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf;

    stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
            job,
            E_RCM_JOB_FAIL_REASON_DISK_DELETE,
            XNULL,
            0,
            E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
            &info,
            &is_valid);
    XERR_OK_AB(stat);

    stat = RM_CommitResolution(&info);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PrepareSaveQueryOffer (_in_ DISK_SAVE_CONFLICT   *p_conf)
{
    XDEBUG_DEFINE_FUNC(PrepareSaveQueryOffer)
    XSTATUS             stat = X_OK;
    XSTATUS             enable_stat = X_ERROR;
	OBC					obc = XNULL;
    VIEW_REFERENCE      *p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
    QUOTA_FILTER_DATA   filter_data;
    XBOOL               delete_type_buff[MAX_QUOTA_LP_VIEW_SIZE];
    XBOOL               is_conflicted = XTRUE;
    XBOOL               is_dirty;
    int                 num_returned, i;

    p_conf->buff_entry = -1;

    /* get a free jobs set buffer */
    for ( i = 0; i < MAX_CLIENT_INSTANCES; i++) {
        if ( SaveOfferBuff[i].is_free ) {
            p_conf->buff_entry = i;
            SaveOfferBuff[i].is_free = XFALSE;
            break;
        }
    }

    /* it is not possible free buffer not found since we allocate a buffer for
       each concurrent conflict */
    XDEBUG_ASSERT(p_conf->buff_entry != -1);

    /* init the query result set */
    p_conf->delete_offer_set.releasing_jobs.handles_arr =
                                        SaveOfferBuff[p_conf->buff_entry].buff;
    p_conf->delete_offer_set.releasing_jobs.size = 0;
    p_conf->delete_offer_set.release_type_arr = delete_type_buff;

    stat = RCM_CONTEXT_GetCurrentOBC(&obc);
    XERR_OK_AB(stat);

    /* get reference to the least priority stored jobs on the user quota */
    stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LP_QUOTA_STORED_ID,
                                          &p_view_ref);
	XERR_OK_AB(stat);

    filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    filter_data.quota_id = p_conf->target_quota;
	filter_data.disk_instance_id = p_conf->target_instance_id;

    enable_stat = OBC_View_Enable(p_view_ref->view, obc,
                                  XNULL, (void*)&filter_data);
    stat = enable_stat;
	XERR_OK_AB(stat);

    /* filter out jobs that must not be deleted (ppv, currently playing etc.)*/
    stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL,
                                        FilterIsAllowedForDelete, &itr);
	XERR_OK_AB(stat);

    stat = OBC_Iterator_GetNext(itr,
                   MAX_QUOTA_LP_VIEW_SIZE,
                   p_conf->delete_offer_set.releasing_jobs.handles_arr,
                   &num_returned,
                   &is_dirty);
	XERR_OK_AB(stat);

    while ( is_conflicted &&
            p_conf->delete_offer_set.releasing_jobs.size < num_returned) {

        /* released job is for deletion */
        delete_type_buff[p_conf->delete_offer_set.releasing_jobs.size] = XTRUE;

        p_conf->delete_offer_set.releasing_jobs.size++;

        stat = IsConflictExist(p_conf, &p_conf->delete_offer_set, &is_conflicted);
        XERR_OK_AB(stat);
    }

    if ( is_conflicted ) {
        /* there is no relevant offer for resolving the conflict,
         * XRCM_QueryGetNextJobs will return no jobs */
        p_conf->delete_offer_set.releasing_jobs.size = 0;
    }
    else {
        XDEBUG_LOW_REPORT_1(0u, "%d jobs offered for cancel",
                         p_conf->delete_offer_set.releasing_jobs.size);
        /* TBD - possible optimization over the list */
    }

    XDEBUG_EXIT_POINT;
    if ( itr != XNULL ) {
        OBC_View_ReleaseIterator(itr);
    }
    if ( enable_stat == X_OK ) {
        OBC_View_Disable(p_view_ref->view);
    }
    if ( p_view_ref != XNULL ) {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL FilterIsAllowedForDelete(_in_    OBC_OBJECT  obj,
                                       _in_    void        *p_view_data,
                                       _in_    void        *p_specific_data)
{
    XDEBUG_DEFINE_FUNC(FilterIsAllowedForDelete)
    XSTATUS        stat = X_OK;
    RCM_JOB        *p_job = (RCM_JOB *)obj;
    RCM_JOB_TYPE   jobType;
    XBOOL          is_filtered = XFALSE;
    XBOOL          is_ppv, is_viewed, is_ca_viewed;
	XBOOL		   is_oppv;

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_specific_data;
	p_rcm_un_used_var = (char*)p_view_data;

    /* do not delete RB jobs */
    stat = JOB_GetType (p_job, &jobType);
    XERR_OK_AB(stat);

    if ( jobType == E_RCM_JOB_TYPE_REVIEW_BUFFER) {
        is_filtered = XTRUE;
    }
    else {
        /* do not delete currently playing recordings */
        stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &is_filtered);
        XERR_OK_AB(stat);

        if ( ! is_filtered ) {
            /* do not delete Keep recordings */
            stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_KEEP, PROP_USE_ILLEGAL, &is_filtered);
            XERR_OK_AB(stat);
        }
        if ( ! is_filtered ) {
            /* do not delete Copy recordings */
            stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_COPY, PROP_USE_ILLEGAL, &is_filtered);
            XERR_OK_AB(stat);
        }
        /* do not delete viewed PPV recordings */
        if ( ! is_filtered ) {
            stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_VIEWED, PROP_USE_ILLEGAL, &is_viewed);
            XERR_OK_AB(stat);

            stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_CA_VIEWED, PROP_USE_ILLEGAL, &is_ca_viewed);
            XERR_OK_AB(stat);

            stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &is_ppv);
            XERR_OK_AB(stat);

			/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
			stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &is_oppv);
			XERR_OK_AB(stat);

            if ( (is_oppv || is_ppv) && (is_viewed || is_ca_viewed) ) {
                is_filtered = XTRUE;
            }
        }
    }

    return CAST2BOOL(is_filtered == XFALSE);

	XDEBUG_EXIT_POINT;
    return XFALSE;
}

