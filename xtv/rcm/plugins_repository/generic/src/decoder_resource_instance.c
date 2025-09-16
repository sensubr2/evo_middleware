/*****************************************************************************\
   Copyright (C) 2004  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.

   ===========================================================================
   \Implementation details: Implements the function's virtual table of
   RESOURCE_INSTANCE.

   The Decoder has specific assign algorithm as described below :
        1. Check if the job is enable and doesn't need a specific resource instance
        OR this is the specific instance that the job requires.
        instance.
                if no - return can't assign.
                if no - continue to 2.
        2. Check if all the jobs that are 'logically holding' the instance allow the
        new job to run using this instance.
                if no - return can not assign.
                if yes - go to 3

        4. Check if the jobs that are 'releasing' the instance allow the new job to
        use this instance.
                if yes - return can assign.
                if no - return can assign (Pending).

\*****************************************************************************/
/*****************************************************************************\
   \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rm_common.h"
#include "xt_t048.h"
#include "tuner_resource_instance.h"
#include "job.h"
#include "recording_job.h"
#include "live_job.h"
#include "rcm_proj_defs.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "views_manager.h"
#include "resource_uses.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "decoder_res_inst_prv.h"
#include "decoder_resource_instance.h"

/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("decoder_resource_instance.c", RCM);

#define DISABLE    (0)


/*****************************************************************************\
          \Constants
\*****************************************************************************/
/*****************************************************************************\
          \Variables
\*****************************************************************************/
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		* p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
          \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/* Private static functions
 \*===========================================================================*/
/*****************************************************************************\
          \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DECODER_INSTANCE_Init(_in_ RCM_RESOURCE_USES_ASSIGNMENT*  p_decoder,
									  _out_ DECODER_INSTANCE*             _this)
{
	/* assign the virtual functions to their implementation	*/
	_this->generic_info.canAssign		= DECODER_INSTANCE_INTL_CanAssign;
	_this->generic_info.getResourceInfo = DECODER_INSTANCE_INTL_GetResourceInfo;

	/* Initiate the resource data fields	*/
	_this->generic_info.resource_data.resource_identifier = p_decoder->resource_identifier;

	// The below fields will become proper value within UpdateResource context */
	_this->generic_info.is_enable	= XFALSE;
	_this->decoder_group			= E_RCM_DECDOER_GROUP_INFO_UNDEF;

	return X_OK;
}

PUBFUNC XSTATUS DECODER_INSTANCE_CanShare(_in_ XRCM_JOB_HANDLE requesting_job,
										  _in_ XRCM_JOB_HANDLE holding_job,
										  _out_ XBOOL*         can_share)
{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_CanShare)

	XSTATUS stat = X_OK;
	XBOOL	same_service	= XFALSE;
	XBOOL	is_xsi_share	= XFALSE;
    /*currently this function is not required, added for future*/
	stat = DECODER_INSTANCE_INTL_CanShare(requesting_job, holding_job, can_share, &same_service, &is_xsi_share);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS DECODER_INSTANCE_Print(_in_ DECODER_INSTANCE*  p_decoder)
{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_Print)

	XDEBUG_HIGH_REPORT_0(0u, "Decoder details");
	XDEBUG_HIGH_REPORT_0(0u, "================");

	XDEBUG_HIGH_REPORT_3(0u,
						 "Decoder type = %d, host = %d, ID = %d ",
						 p_decoder->generic_info.resource_data.resource_identifier.resource_type,
						 p_decoder->generic_info.resource_data.resource_identifier.host_id,
						 p_decoder->generic_info.resource_data.resource_identifier.instance_id);

	return X_OK;
}
#endif

/*===========================================================================*/
PRVFUNC XBOOL DECODER_INSTANCE_INTL_CanAssign(_in_ RESOURCE_INSTANCE*             _this,
											  _in_ XRCM_JOB_HANDLE job_handle,
											  _in_ RCM_RESOURCE_USES_ASSIGNMENT*  p_resource_request,
											  _out_ RM_RESOURCE_ASSIGNMENT*       p_resource_assignment)
{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_INTL_CanAssign)

	XSTATUS stat = X_OK;
	XBOOL			allow_running = XFALSE;
	XBOOL			is_holder;
	XBOOL			is_pending = XFALSE;
	DECODER_INSTANCE* p_decoder;

	/* Variables to extract job's current assignment */
	RCM_JOB								* p_job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		* p_resource;
	RCM_DECDOER_GROUP_INFO				decoder_group;
	RCM_JOB_TYPE						job_type;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	static char assignment_string[100];
#endif

	/*Safe init*/
	p_resource_assignment->resource.resource_identifier = _this->resource_data.resource_identifier;
	p_resource_assignment->resource.num_uses			= 0;
	p_resource_assignment->assign_result				= F_ASSIGN_METHOD_UNDEF;

	p_decoder = (DECODER_INSTANCE *) _this;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(p_job);

	XDEBUG_HIGH_REPORT_2(0u,
						 "checking resource type %d, instance %d ",
						 p_resource_assignment->resource.resource_identifier.resource_type,
						 p_resource_assignment->resource.resource_identifier.instance_id);

	/* If instance is disable OR the requirement is for a specific instance
	             and this isn't the specific instance => instance can't be assigned*/
	if (_this->is_enable == DISABLE
		|| (
			(p_resource_request->resource_identifier.instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL)
			&& (_this->resource_data.resource_identifier.instance_id != p_resource_request->resource_identifier.instance_id)
			))
	{
		return XFALSE;
	}
	stat = JOB_GetType(p_job, &job_type);

	stat = DECODER_INSTANCE_INTL_GetDecoderGroupRequirement(job_type, &decoder_group);

	/*Decoders reseved for local live and playback could not be used for transcoding,content/live streaming*/
	if (decoder_group != p_decoder->decoder_group)
	{
		return XFALSE;
	}

	stat = DECODER_INSTANCE_INTL_LogicallyHoldingJobsAllowNewJobToRun(_this, job_handle, &allow_running, &is_holder);
	XERR_OK_AB(stat);
    /*if there are jobs holding the decoder instance then do not allow running */
	if (allow_running == XTRUE)
	{
		/* Resource assignments details that common to PENDING And ASSIGNED state. */
		p_resource_assignment->resource.num_uses									= 1;
		p_resource_assignment->resource.use_assignments[0].resource_use.use_type	= E_RCM_USE_TYPE_DECODER_TRIVIAL;
		p_resource_assignment->resource.use_assignments[0].state					= E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;

		if (is_holder)
		{
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);
			XDEBUG_ASSERT(p_job);

			stat = JOB_GetCurrentAssignment(p_job, &assignment);
			XERR_OK_AB(stat);

			stat = RESOURCES_SET_FindResource(&assignment, &(_this->resource_data.resource_identifier), &p_resource);
			XERR_OK_AB(stat);

			/* assertions on found resource */
			XDEBUG_ASSERT(p_resource);
			XDEBUG_ASSERT(p_resource->num_uses == 1);
			XDEBUG_ASSERT(p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_DECODER_TRIVIAL);

			if (p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				is_pending = XTRUE;
			}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			else
			{
				/* the job supposed to be an holder */
				XDEBUG_ASSERT(p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED);
			}
#endif
		}

		if (is_holder == XFALSE || is_pending == XTRUE)
		{
			stat = DECODER_INSTANCE_INTL_ReleasingJobsAllowNewJobToRun(_this, job_handle, &allow_running);
			XERR_OK_AB(stat);
            /*if there are jobs in releasing state and matches the requesting job types then
            move the requesting job to pending state so that it can be retried once the resources released
            for the releasing jobs*/
			if (allow_running == XFALSE)
			{
				/* releasers do not allow immediate running, return pending
				                            state */
				p_resource_assignment->resource.use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;

				/* restore allow_running value, this is the return value */
				allow_running = XTRUE;
			}
		}

		if (p_resource_assignment->resource.use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
		{
			p_resource_assignment->assign_result |= F_ASSIGN_METHOD_PENDING;
		}
		else
		{
			p_resource_assignment->assign_result |= F_ASSIGN_METHOD_ASSIGNED;
		}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		assignment_string[0] = '\0';

		sprintf(assignment_string, "decoder #%ld is available for job 0x%lx", _this->resource_data.resource_identifier.instance_id, job_handle);

		if (is_holder)
		{
			strcat(assignment_string, " HOLDER");
		}

		if (p_resource_assignment->resource.use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
		{
			strcat(assignment_string, " PENDING");
		}
		else
		{
			strcat(assignment_string, " ASSIGNED");
		}

#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
		printf("0000 ^00000000 !LO	-%-4s <F:%s P:%s L:%d >%s\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, assignment_string);
#else
		XDEBUG_LOW_REPORT_0(0u, assignment_string);
#endif

		
#endif
	} /* endif running is allowed by holders */
	else
	{
		XDEBUG_LOW_REPORT_2(0u, "holders avoid decoder #%d from job 0x%x", _this->resource_data.resource_identifier.instance_id, job_handle);
	}

	return allow_running;
	XDEBUG_EXIT_POINT;

	MIL_LOG_4(stat,
			  TUNER_CAN_BE_ASSIGNED__JOB_x_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_STATE_d_ASSIGN_RESULT_d,
			  job_handle,
			  p_resource_assignment->resource.resource_identifier.instance_id,
			  p_resource_assignment->resource.use_assignments[0].state,
			  p_resource_assignment->assign_result);

	/*If some error occurred => this instance won't be assigned. */
	return XFALSE;
}

PRVFUNC XSTATUS DECODER_INSTANCE_INTL_GetResourceInfo(_in_ RESOURCE_INSTANCE*       _this,
													  _in_out_ RM_RESOURCE_QUERY*   p_resource_query)
{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_INTL_GetResourceInfo)
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) _this;
	p_rcm_un_used_var	= (char *) p_resource_query;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_INSTANCE_INTL_CanShare(_in_ XRCM_JOB_HANDLE requesting_job,
											   _in_ XRCM_JOB_HANDLE holding_job,
											   _out_ XBOOL*         p_can_share,
											   _out_ XBOOL*         p_is_same_service,
											   _out_ XBOOL*         p_is_xsi_share)

{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_INTL_CanShare)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_can_share);

	*p_is_same_service	= XFALSE;
	*p_is_xsi_share		= XFALSE;
	*p_can_share		= XFALSE;

    /*this function is not required now, added for future use*/

	

	return stat;
}

PRVFUNC XSTATUS DECODER_INSTANCE_INTL_LogicallyHoldingJobsAllowNewJobToRun(_in_ RESOURCE_INSTANCE*    _this,
																		   _in_ XRCM_JOB_HANDLE requesting_job,
																		   _out_ XBOOL*               allow_running,
																		   _out_ XBOOL*               p_is_holder)
{
    /*!<
        \Description: Tells whether the currently holders of this instance allow
        the running of the requesting job.
        \Parameters:
            \- _this :
            \- requesting_job :
            \- allow_running : The result.
            \- p_is_holder : Indicates whether the requesting job is one of the
            currently holders. If allow_running == XFALSE this field is
            irrelevant.
           
        \Returns: X_OK when executed without errors, X_ERROR if not.*/

	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_INTL_LogicallyHoldingJobsAllowNewJobToRun)
	
	XSTATUS stat = XSTATUS_ERROR;
	RCM_JOB								* p_requesting_job;
	XRCM_JOB_HANDLE						logic_holding_jobs[MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE];
	int									num_logic_holding = 0;

	int									ids_num = 2;
	void								* views_data[2];
	RCM_VIEW_ID							views_ids[] = { E_RCM_DEFAULT_VIEW_ID, E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID };
	int									tail_size;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	data;
	int									i;
	XBOOL								other_job_in_decoding = XFALSE;
	RCM_JOB_TYPE						job_type;
	/*$on*/
	/* return values init */
	*allow_running	= XTRUE;
	*p_is_holder	= XFALSE;

	/* get requesting job object */
	stat = JOBS_GetJobByHandle(requesting_job, &p_requesting_job);
	XERR_AB(stat == X_OK);

    data.res_data_check_type = RESOURCE_DATA_CHECK_TYPE_PARTICULAR; 
	data.resource_id	= _this->resource_data.resource_identifier;
	data.use_type		= E_RCM_USE_TYPE_DECODER_TRIVIAL;
	data.use_states[0]	= E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	data.use_states[1]	= E_RCM_USE_ASSIGNMENT_STATE_PENDING;
	data.num_of_uses	= 2;
	data.num_of_types	= 0;

	/* set views data array */
	views_data[0]	= XNULL;
	views_data[1]	= &data;

	/* getting the views contents */
	stat = VIEWS_MANAGER_GetViewsChainContents(ids_num /* chain size */,
											   views_ids /* ids list */,
											   views_data /* views' data */,
											   XFALSE /* tail size only */,
											   MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE /* handles list size */,
											   logic_holding_jobs /* handles list */,
											   &num_logic_holding /* actual returned number */,
											   &tail_size /* tail view size */
											   );
	XERR_OK_AB(stat);

	/* ensuring tail wasn't larger than allocated buffer */
	XERR_AB(tail_size <= MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE);

	XDEBUG_HIGH_REPORT_2(0u, "Decoder instance %d Number of logically holding jobs %d", _this->resource_data.resource_identifier.instance_id, num_logic_holding);

	XDEBUG_ASSERT(num_logic_holding <= MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE);

	/* There are some 'logically holding' jobs. */
	if (num_logic_holding > 0)
	{
		for (i = 0; i < num_logic_holding; ++i)
		{
			RCM_JOB_TYPE	holding_job_type;
			RCM_JOB			*p_holder_job;

			stat = JOBS_GetJobByHandle(logic_holding_jobs[i], &p_holder_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_holder_job, &holding_job_type);
			XERR_OK_AB(stat);

			if (logic_holding_jobs[i] == requesting_job)
			{
				(*p_is_holder) = XTRUE;
			}
			else
			{   /*if a decoder holder is of the job types content stream and transcoding, then do not allow running in this instance*/
				if (holding_job_type == E_RCM_JOB_TYPE_CONTENT_STREAM || holding_job_type == E_RCM_JOB_TYPE_TRANSCODE || holding_job_type == E_RCM_JOB_TYPE_STREAMING)
				{
					other_job_in_decoding = XTRUE;
				}
			}
		}

		stat = JOB_GetType(p_requesting_job, &job_type);
		XERR_OK_AB(stat);
        /*if the other job holds decoder and the new job is content stream or transcoding then do not allow running*/
		if ((other_job_in_decoding == XTRUE) && ( job_type == E_RCM_JOB_TYPE_STREAMING || job_type == E_RCM_JOB_TYPE_CONTENT_STREAM || job_type == E_RCM_JOB_TYPE_TRANSCODE))
		{
			*allow_running = XFALSE;
		}
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*allow_running	= XFALSE;
		*p_is_holder	= XFALSE;
	}

	return stat;
}

PRVFUNC XSTATUS DECODER_INSTANCE_INTL_ReleasingJobsAllowNewJobToRun(_in_ RESOURCE_INSTANCE*    _this,
																	_in_ XRCM_JOB_HANDLE requesting_job,
																	_out_ XBOOL*               allow_running)
{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_INTL_ReleasingJobsAllowNewJobToRun)

	XSTATUS stat = XSTATUS_ERROR;
	RCM_JOB								* p_releasing_job;
	RCM_JOB								* p_requesting_job;
	XRCM_JOB_HANDLE						releasing_jobs[MAX_JOBS_RELEASING_RESOURCE];
	int									num_releasing_jobs;
	int									ids_num = 2;
	void								* views_data[2];
	RCM_VIEW_ID							views_ids[] = { E_RCM_DEFAULT_VIEW_ID, E_RCM_VIEW_RELEASING_RESOURCE_ID };
	int									tail_size;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	data;
	RCM_JOB_TYPE						job_type;
	RCM_JOB_TYPE						requesting_type;
	int									idx;

	/* return value init */
	*allow_running = XTRUE;

	/* get requesting job object */
	stat = JOBS_GetJobByHandle(requesting_job, &p_requesting_job);
	XERR_AB(stat == X_OK);

	stat = JOB_GetType(p_requesting_job, &requesting_type);
	XERR_OK_AB(stat);

	data.resource_id	= _this->resource_data.resource_identifier;
	data.use_type		= E_RCM_USE_TYPE_DECODER_TRIVIAL;
	data.use_states[0]	= E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
	data.num_of_uses	= 1;
	data.num_of_types	= 0;

	/* set views data array */
	views_data[0]	= XNULL;
	views_data[1]	= &data;

	/* getting the views contents */
	stat = VIEWS_MANAGER_GetViewsChainContents(ids_num /* chain size */,
											   views_ids /* ids list */,
											   views_data /* views' data */,
											   XFALSE /* tail size only */,
											   MAX_JOBS_RELEASING_SPECIFIC_RESOURCE /* handles list size */,
											   releasing_jobs /* handles list */,
											   &num_releasing_jobs /* actual returned number */,
											   &tail_size /* tail view size */
											   );
	XERR_OK_AB(stat);

	/* ensuring tail wasn't larger than allocated buffer */
	XERR_AB(tail_size <= MAX_JOBS_RELEASING_RESOURCE);

    /*if the requesting job types and the releasing job types matches for the particular decoder instance
    then move the job to pending state in the caller(can assign)*/
	if (requesting_type == E_RCM_JOB_TYPE_TRANSCODE || requesting_type == E_RCM_JOB_TYPE_STREAMING || requesting_type == E_RCM_JOB_TYPE_CONTENT_STREAM)
	{
		idx = 0;
		while (idx < num_releasing_jobs)
		{
			stat = JOBS_GetJobByHandle(releasing_jobs[idx], &p_releasing_job);
			XERR_AB(stat == X_OK);

			stat = JOB_GetType(p_releasing_job, &job_type);
			XERR_AB(stat == X_OK);

			idx++;

			if (job_type == E_RCM_JOB_TYPE_TRANSCODE || job_type == E_RCM_JOB_TYPE_CONTENT_STREAM || job_type == E_RCM_JOB_TYPE_STREAMING )
			{
				XDEBUG_LOW_REPORT_2(0u, "Releasing transcoding/streaming on decoder #%d , job 0x%x should be PENDING", _this->resource_data.resource_identifier.instance_id, requesting_job);
				*allow_running		= XFALSE;
				num_releasing_jobs	= 0;
				break;
			}
		}
	}

	if (num_releasing_jobs > 0)
	{
		*allow_running = XTRUE;
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*allow_running = XFALSE;
	}

	return stat;
}


PRVFUNC XSTATUS DECODER_INSTANCE_INTL_GetDecoderGroupRequirement(RCM_JOB_TYPE job_type, RCM_DECDOER_GROUP_INFO* pDecoder_group)
{
	XDEBUG_DEFINE_FUNC(DECODER_INSTANCE_INTL_GetDecoderGroupRequirement)

	XSTATUS stat = X_OK;

	switch (job_type)
	{
	case E_RCM_JOB_TYPE_RECORDING:
	case E_RCM_JOB_TYPE_LIVE:
	case E_RCM_JOB_TYPE_REVIEW_BUFFER:
        /*currently not used this group, in future it might be required*/
		*pDecoder_group = E_RCM_DECDOER_GROUP_INFO_FOR_LOCAL_STB;
		break;
	case E_RCM_JOB_TYPE_CONTENT_STREAM:
	case E_RCM_JOB_TYPE_STREAMING:
	case E_RCM_JOB_TYPE_TRANSCODE:
        /*decoder used for sideloading and recorded content streaming*/
		*pDecoder_group = E_RCM_DECDOER_GROUP_INFO_FOR_REMOTE_CLIENTS;
		break;
	default:
		*pDecoder_group = E_RCM_DECDOER_GROUP_INFO_UNDEF;
		break;
	}

	return stat;
}

