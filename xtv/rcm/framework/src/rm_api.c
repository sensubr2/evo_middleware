/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements the facade of RM.

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rm_api.h"
#include "assigner.h"
#include "job.h"
#include "resource_uses.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "job_private.h"
#include "rcm_proj_defs.h"
#include "rcm_proj_funcs.h"
#include "xmalloc.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("rm_api.c", RCM)

typedef struct _RM_CACHED_INSTRUCTION{
	/*! Job on which to perform the instruction */
	XRCM_JOB_HANDLE						job;

	/*! The instruction to perform (see definition in project specific part) */
	RCM_CLIENT_INSTRUCTION_TYPE			instruction;

	/*! Information regarding the reason for the instructions */
	RCM_JOB_FAIL_REASON_INFO			info;
}RM_CACHED_INSTRUCTION;

/* A structure used to map iterator into clients, when a new instruction is
accepted if there is no current iterator mapped to the instruction job's client
a new iterator is created, else the existing iterator is used. */
typedef struct _ITERATOR_BUFFER{
	RCM_INSTRUCTION_ITERATOR	iterator;
	RCM_CLIENT_HANDLE			client_handle;
	/* fields of buffer */
	RM_CACHED_INSTRUCTION		instructions_buffer[RM_INSTRUCTIONS_BUFFER_SIZE];
    /* the postion of the iterator in instructions buffer */
	int							position;
	/* the actual size of the buffer */
	int							buffer_size;
	/* flag denoting this buffer is processed and no more instructions can
	be added */
	XBOOL						processed;
}ITERATOR_BUFFER;

/* Struct that holds jobs that were committed with a changed new assignment
in which they are pending for a resource. RM still needs to check
if the job can logically assign its new configuration */
typedef struct _RM_PENDING_JOB_TO_CHECK
{
	XRCM_JOB_HANDLE	job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET old_assignment;
	JR_CONFIG_REQUIREMENT_ID old_active_config_id;
} RM_PENDING_JOB_TO_CHECK;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* The order of this enum is important. If a scenrio dictates more than one
interaction modes the higher value mode is chosen. */
typedef enum _E_RESOLUTION_INTERACTION_MODE
{
	E_RESOLUTION_INTERACTION_MODE_UNDEF = 0,

	E_RESOLUTION_INTERACTION_MODE_NONE,
	E_RESOLUTION_INTERACTION_MODE_NONE_PENDING_FOR_RESOURCE,
	E_RESOLUTION_INTERACTION_MODE_RETRY,
	E_RESOLUTION_INTERACTION_MODE_PERFORM_INSTRUCTION,

	E_RESOLUTION_INTERACTION_MODE_LAST

} E_RESOLUTION_INTERACTION_MODE;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* array of client's instructions iterators */
#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
static ITERATOR_BUFFER iterators[RM_MAX_INSTRUCTIONS_ITERATORS];

/* Retry notifications buffer and its size. All retry notifications
   are sent upon calling RM_CompleteResolution() */
static XRCM_JOB_HANDLE retry_buffer[RM_MAX_RETRIES_BUFFER_SIZE];
/* Buffer for jobs that a resolution was committed for them and are pending
for a resource without interacting with the job's client. Upon calling
RM_CompleteResolution() RM checks whether jobs in this array can
receive their configuration (i.e. there are no resources in the configuration
that cannot be logically assigned to job). If a job in the array cannot
receive its configuration, its assignment is reset */
static RM_PENDING_JOB_TO_CHECK pending_buffer[RM_MAX_PENDING_JOBS_BUFFER_SIZE];
#else
static ITERATOR_BUFFER* iterators = NULL;
/* Retry notifications buffer and its size. All retry notifications
   are sent upon calling RM_CompleteResolution() */
static XRCM_JOB_HANDLE* retry_buffer=NULL;
/* Buffer for jobs that a resolution was committed for them and are pending
for a resource without interacting with the job's client. Upon calling
RM_CompleteResolution() RM checks whether jobs in this array can
receive their configuration (i.e. there are no resources in the configuration
that cannot be logically assigned to job). If a job in the array cannot
receive its configuration, its assignment is reset */
static RM_PENDING_JOB_TO_CHECK *pending_buffer = NULL;

#endif



static RCM_INSTRUCTION_ITERATOR iterator_handle = RCM_INSTRUCTION_ITERATOR_ILLEGAL + 1;

/* Retry notifications buffer and its size. All retry notifications
   are sent upon calling RM_CompleteResolution() */

static int num_retries;

static int num_pending;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS CacheInstruction(
	_in_	RCM_CLIENT_HANDLE		client,
	_out_	RCM_CLIENT_INSTRUCTION	*p_instruction);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC void InitIterator(
		_in_out_		ITERATOR_BUFFER					*p_iterator_buffer);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS ProcessInstructionsIterator(
	_in_out_ ITERATOR_BUFFER *p_iterator_buffer);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RM_SetNewAssignment(
	_in_out_	RCM_JOB								*p_job,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CheckForPendingResourceUses(
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment,
	_out_		XBOOL								*p_is_pending_for_resource);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RM_HandleNewAssignment(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_old_assignment,
	_out_		E_RESOLUTION_INTERACTION_MODE		*p_interaction_mode,
	_out_		XBOOL								*p_assignment_changed);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RM_GetNewUseAssignment(
	_in_	RCM_USE_ASSIGNMENT				*p_new_use,
	_in_	RCM_USE_ASSIGNMENT				*p_old_use,
	_out_	E_RESOLUTION_INTERACTION_MODE	*p_interaction_mode,
	_out_	RCM_USE_ASSIGNMENT_STATE		*p_new_state);
/*===========================================================================*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RM_Init(void)
{
	XDEBUG_DEFINE_FUNC(RM_Init)

	XSTATUS stat = X_OK;

	int itr_idx = 0;
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if ( iterators == NULL)
	{
		iterators = (ITERATOR_BUFFER *)xcalloc(sizeof(ITERATOR_BUFFER) ,RM_MAX_INSTRUCTIONS_ITERATORS);
		retry_buffer=( XRCM_JOB_HANDLE *)xcalloc(sizeof(XRCM_JOB_HANDLE) ,RM_MAX_RETRIES_BUFFER_SIZE);
		pending_buffer = ( RM_PENDING_JOB_TO_CHECK *)xcalloc(sizeof(RM_PENDING_JOB_TO_CHECK),RM_MAX_PENDING_JOBS_BUFFER_SIZE);

	}


#endif


	iterator_handle = RCM_INSTRUCTION_ITERATOR_ILLEGAL + 1;

	/* init of all instruction iterators */
	for(itr_idx = 0 ; itr_idx < RM_MAX_INSTRUCTIONS_ITERATORS ; ++itr_idx)
	{
		InitIterator(&iterators[itr_idx]);
	}

	XDEBUG_LOW_REPORT_1(0u, "Used memory for instructions iterators: %u bytes",
		sizeof(iterators));

	/* init of assigner */
	stat = ASSIGNER_Init();
	XERR_OK_AB(stat);

	/* Size of retry buffer */
	num_retries = 0;

	/* Size of conflict-related pending buffer */
	num_pending = 0;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_AssignJobResources(
			_in_	XRCM_JOB_HANDLE							job_handle,
	_in_out_	EXTENDED_CONFLICT_INFO	*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(RM_AssignJobResources)

	XSTATUS stat = X_OK;
	XBOOL	is_all_assigned = XFALSE;

	XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : job_handle = 0x%x", job_handle);

	/* conf info init */
	XDEBUG_ASSERT(p_conf_info);
	p_conf_info->rm_info.type = E_RM_CONF_INFO_TYPE_UNDEF;
	p_conf_info->rm_info.p_resource_update_info = XNULL;

	stat = ASSIGNER_AssignResources(job_handle, XFALSE /* query_only */,
		&is_all_assigned, &p_conf_info->rm_info);
	XERR_AB(stat==X_OK);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_ResourcesReleased(
	_in_	XRCM_JOB_HANDLE						job_handle,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_released_resources,
	_in_out_	EXTENDED_CONFLICT_INFO				*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(RM_ResourcesReleased)

	XSTATUS stat = X_OK;

	XDEBUG_LOW_REPORT_1(0u, "_in_ parameters : job_handle = 0x%x",	job_handle);

	/* init of conf_info */
	XDEBUG_ASSERT(p_conf_info);
	p_conf_info->rm_info.type = E_RM_CONF_INFO_TYPE_UNDEF;
	p_conf_info->rm_info.p_resource_update_info = XNULL;

	stat = ASSIGNER_ReleaseResources(job_handle, p_released_resources);
	XERR_GO(stat== X_OK);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_BeginReleasing(
	_in_	XRCM_JOB_HANDLE							job_handle,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	    *p_released_resources)
{
	XDEBUG_DEFINE_FUNC(RM_BeginReleasing)

	XSTATUS					stat = X_OK;
	RCM_JOB					*p_job;
	/* reference pointers */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	/* indices */
	int	res_idx;
	int use_idx;

	XDEBUG_LOW_REPORT_1(0u, "_in_ parameters : job_handle = 0x%x",	job_handle);

	/* get the job object */
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat== X_OK);

	/* open assignment update */
	stat = JOB_BeginAssignmentUpdate(p_job);
	XERR_OK_AB(stat);

	/* iterate through all uses in assignment, set the stat to releasing and
	update the job's assignment */

	/* pointing p_resource to first resource in set */
	p_resource = p_released_resources->resource_assignments;
	/* loop for each resource in released */
	for(res_idx = 0 ; res_idx < p_released_resources->num_assignments ; ++res_idx)
	{
		/* pointing p_use to first use in resource */
		p_use = p_resource->use_assignments;
		/* loop for each use in resource */
		for(use_idx = 0 ; use_idx < p_resource->num_uses ; ++use_idx)
		{
			/* set the state to releasing only the assignment is not PENDING*/
			if ( p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED )
			{
				p_use->state = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
			}

			/* If the state is PENDING or RELEASING do nothing. */
			if ( p_use->state == E_RCM_USE_ASSIGNMENT_STATE_UNDEF )
			{
				XDEBUG_WARNING_1(0u, "job 0x%x has resource in E_RCM_USE_ASSIGNMENT_STATE_UNDEF state", job_handle);
			}
			/* move p_current_use to next use */
			++p_use;
		}/* end loop for each use in resource */
		/* set the resource assignment */
		stat = JOB_SetResourceAssignment(p_job, p_resource);
		XERR_OK_AB(stat);
		/* move p_resource to next resource */
		++p_resource;

   	}/* end loop for each resource in current assignment */

	/* close the assignment update */
	stat = JOB_EndAssignmentUpdate(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_UpdateResource (
	_in_	RCM_RESOURCE_UPDATE_INFO			*p_info,
	_in_out_	EXTENDED_CONFLICT_INFO	*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(RM_UpdateResource)

	XSTATUS			stat = X_OK;

	/* conf info init */
	XDEBUG_ASSERT(p_conf_info);
	p_conf_info->rm_info.type = E_RM_CONF_INFO_TYPE_UNDEF;
	p_conf_info->rm_info.p_resource_update_info = p_info;

	stat = ASSIGNER_UpdateResource(p_info, &p_conf_info->rm_info);
	XERR_GO(stat==X_OK);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	RM_CommitResolution(
				_in_		RM_COMMIT_RESOLUTION_JOB_INFO		*p_resolution)
{
	XDEBUG_DEFINE_FUNC(RM_CommitResolution)

	XSTATUS		stat = X_OK;
	RCM_JOB								*p_job;
	XBOOL								assignment_changed = XFALSE;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	old_assignment;
	JR_CONFIG_REQUIREMENT_ID			old_active_config_id = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;
	/* Mode of interaction with job's client */
	E_RESOLUTION_INTERACTION_MODE interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
	XBOOL								is_pending_for_resource = XFALSE;

	XDEBUG_ASSERT(p_resolution);

		stat = JOBS_GetJobByHandle(p_resolution->instruction.job, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetCurrentAssignment(p_job, &old_assignment);
	XERR_OK_AB(stat);

	stat = JOB_GetActiveConfigurationId (p_job, &old_active_config_id);
	XERR_OK_AB(stat);

	if((p_resolution->commit_options) & F_RM_COMMIT_RESOLUTION_FLAGS_ASSIGN_CONTEXT)
	{
		stat = RESOURCES_SETS_AreSame(&old_assignment,
			&(p_resolution->new_assignment), &assignment_changed);
		XERR_OK_AB(stat);

		/* Invert the value of assignment_changed, because if the sets are
		equal it means the assignment is not changed */
		assignment_changed = (assignment_changed ? XFALSE : XTRUE);
	}/* endif job in assign context */
	else
	{
#ifdef XTVSER_FEATURE_CSER_ENABLE
		/*If "dont handle new assignment: is set in "build instruction" function. This is set based on two scenarios - deletion 
		 of event which is both prime time and manual, from user quota deletion and network quota deletion code flow. */
		if (p_resolution->dont_handle_new_assignement == XTRUE) {
			//Do Nothing
		}
		else{
			stat = RM_HandleNewAssignment(&(p_resolution->new_assignment), &old_assignment, &interaction_mode, &assignment_changed);
		}
#else
		stat = RM_HandleNewAssignment(&(p_resolution->new_assignment), &old_assignment, &interaction_mode, &assignment_changed);
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
		XERR_OK_AB(stat);
	}

	if(assignment_changed)
	{
		/* Set new resources assignment */
		stat = JOB_BeginAssignmentUpdate(p_job);
		XERR_AB(stat == X_OK);

		if((p_resolution->commit_options) & F_RM_COMMIT_RESOLUTION_FLAGS_CONFLICT_WINNER)
		{
			/* Set active configuration id for winning jobs */
			stat = JOB_SetActiveConfigurationId(p_job,
				p_resolution->specific.winning_job_active_config_id);
			XERR_OK_AB(stat);
		}

		stat = RM_SetNewAssignment(p_job, &(p_resolution->new_assignment));
		XERR_OK_AB(stat);

		stat = JOB_EndAssignmentUpdate(p_job);
		XERR_AB(stat == X_OK);

		if (interaction_mode == E_RESOLUTION_INTERACTION_MODE_NONE)
		{
			/* Check if there are any pending resource uses */
			stat = CheckForPendingResourceUses(&p_resolution->new_assignment,
				&is_pending_for_resource);
			XERR_OK_AB(stat);

			if (is_pending_for_resource == XTRUE)
			{
				interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE_PENDING_FOR_RESOURCE;
			}
		} /* If (interaction mode == NONE) */

	}

	if(((p_resolution->commit_options) &
		F_RM_COMMIT_RESOLUTION_FLAGS_CONFLICT_WINNER) == 0 &&
		interaction_mode == E_RESOLUTION_INTERACTION_MODE_NONE)
	{
		interaction_mode = E_RESOLUTION_INTERACTION_MODE_PERFORM_INSTRUCTION;
	}

	switch (interaction_mode)
	{
		case (E_RESOLUTION_INTERACTION_MODE_RETRY):
			XDEBUG_LOW_REPORT_1(0u, "Caching retry for job 0x%x", p_resolution->instruction.job);
			if (num_retries >= RM_MAX_RETRIES_BUFFER_SIZE)
			{
				XDEBUG_ASSERT_ZERO("Retry buffer is full");
			}
			else
			{
				retry_buffer[num_retries] = p_resolution->instruction.job;
				num_retries++;
			}
		break;

		case (E_RESOLUTION_INTERACTION_MODE_PERFORM_INSTRUCTION):
			XDEBUG_LOW_REPORT_1(0u, "Caching instruction for job 0x%x", p_resolution->instruction.job);
            stat = CacheInstruction(p_job->client_handle, &p_resolution->instruction);
			XERR_AB(stat == X_OK);

            stat = RCM_PROJ_CommitInstruction(&p_resolution->instruction);
			XERR_AB(stat == X_OK);
			break;

		case (E_RESOLUTION_INTERACTION_MODE_NONE_PENDING_FOR_RESOURCE):
			XDEBUG_LOW_REPORT_1(0u, "Caching job 0x%x as pending for resource", p_resolution->instruction.job);
			if (num_pending >= RM_MAX_PENDING_JOBS_BUFFER_SIZE)
			{
				XDEBUG_ASSERT_ZERO("Pending buffer is full");
			}
			else
			{
				pending_buffer[num_pending].job = p_resolution->instruction.job;
				pending_buffer[num_pending].old_assignment = old_assignment;
				pending_buffer[num_pending].old_active_config_id = old_active_config_id;
				num_pending++;
			}
		break;

		default:
			break;
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_CompleteResolution(void)
{
	XDEBUG_DEFINE_FUNC(RM_CompleteResolution)

	XSTATUS		stat = X_OK;
	int			i;
	RCM_JOB		*p_job = XNULL;
	XBOOL		dummy_are_all_assigned;
	RM_CONFLICT_INFO rm_conflict_info;

	/* process all non processed iterators */
	for(i = 0 ; i < RM_MAX_INSTRUCTIONS_ITERATORS ; ++i)
	{
		if(iterators[i].client_handle != RCM_CLIENT_HANDLE_ILLEGAL &&
			iterators[i].processed == XFALSE)
		{
			stat = ProcessInstructionsIterator(&(iterators[i]));
			XERR_OK_AB(stat);
		}
	}

	/* Process pending jobs buffer */
	for (i = 0; i < num_pending; ++i)
	{
		stat = ASSIGNER_AssignResources (pending_buffer[i].job, XTRUE /* query_only */,
			&dummy_are_all_assigned, &rm_conflict_info);
		XERR_OK_AB(stat);

		if (rm_conflict_info.type != E_RM_CONF_INFO_TYPE_UNDEF)
		{
			/* Job cannot logically assign its new configuration */
			XDEBUG_LOW_REPORT_1(0u, "Job 0x%x is pending and fails to assign resources",
				pending_buffer[i].job);

			stat = JOBS_GetJobByHandle (pending_buffer[i].job, &p_job);
			if (stat != X_OK)
			{
				XDEBUG_WARNING_1(0u, "Job handle 0x%x is invalid", pending_buffer[i].job);
				XERR_RECOVER(stat);
				continue; /* Advance to next job */
			}

			/* Set old resources assignment */
			stat = JOB_BeginAssignmentUpdate(p_job);
			XERR_AB(stat == X_OK);

			/* Set previous configuration id */
			stat = JOB_SetActiveConfigurationId(p_job,
				pending_buffer[i].old_active_config_id);
			XERR_OK_AB(stat);

			/* Set previous assignment */
			stat = RM_SetNewAssignment(p_job, &pending_buffer[i].old_assignment);
			XERR_OK_AB(stat);

			stat = JOB_EndAssignmentUpdate(p_job);
			XERR_AB(stat == X_OK);
		}
	}

	num_pending = 0;

	/* Process all retry notifications */
	for (i = 0; i < num_retries; ++i)
	{
		stat = JOBS_GetJobByHandle (retry_buffer[i], &p_job);
		if (stat != X_OK)
		{
			XDEBUG_WARNING_1(0u, "Job handle 0x%x is invalid", retry_buffer[i]);
			XERR_RECOVER(stat);
		}
		else
		{
			stat = JOB_NotifyClientRetry(p_job);
			XERR_AB(stat==X_OK);

#ifndef NO_MIL_DEBUG
	{
		XRCM_JOB_HANDLE	job_handle;

		stat = JOB_GetHandle(p_job, &job_handle);
		XERR_OK_AB(stat);

		MIL_LOG_1(stat,RETRY_INSTRUCTION__JOB_x,job_handle);
	}
#endif

		}
	}

	num_retries = 0;

 	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_GetNextInstruction (
	_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator,
	_out_		RCM_CLIENT_INSTRUCTION			*p_instruction,
	_out_		XBOOL							*p_is_valid)
{
	XDEBUG_DEFINE_FUNC(RM_GetNextInstruction)

	XSTATUS stat = X_OK;
	int		itr_idx;
	RCM_JOB	*p_job;
	RM_CACHED_INSTRUCTION		*p_cached_instruction = XNULL;
	RCM_USE_ASSIGNMENT_STATE	use_state = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;

	/* ensuring in parameters */
	XDEBUG_ASSERT(instruction_iterator != RCM_INSTRUCTION_ITERATOR_ILLEGAL);
	XDEBUG_ASSERT(p_instruction && p_is_valid);

	/* return value init */
	*p_is_valid = XFALSE;

	/* find the iterator in the array */
	for(itr_idx = 0 ; itr_idx < RM_MAX_INSTRUCTIONS_ITERATORS ; ++itr_idx)
	{
		if(iterators[itr_idx].iterator == instruction_iterator)
		{
			break;
		}
	}

	/* if iterator was not found */
	if(itr_idx == RM_MAX_INSTRUCTIONS_ITERATORS)
	{
		XDEBUG_ASSERT_ZERO("Invalid iterator");
		XERR_RAISE(stat, X_ERROR);
	}

	/* ensure validity */
	XDEBUG_ASSERT(iterators[itr_idx].processed == XTRUE);

	while(iterators[itr_idx].position < iterators[itr_idx].buffer_size
		&& p_cached_instruction == XNULL)
	{
		/* Point to next instruction */
		p_cached_instruction = &(iterators[itr_idx].
			instructions_buffer[iterators[itr_idx].position]);

		/* Increment the internal index of the iterator */
		++(iterators[itr_idx].position);

		/* Validate the job in the instruction */
		stat = JOBS_GetJobByHandle(p_cached_instruction->job, &p_job);
		if(stat != X_OK)
		{
			/* If job is not valid */
			XDEBUG_LOW_REPORT_2(0u, "Job 0x%x is invalid instruction ignored in iterator %u",
				p_cached_instruction->job, instruction_iterator);
			stat = X_OK;
			p_cached_instruction = XNULL;
			p_job = XNULL;
		}
	}

	if(p_cached_instruction)
	{
		/* If a valid job in instruction */
		p_instruction->info = p_cached_instruction->info;
		p_instruction->instruction = p_cached_instruction->instruction;
		p_instruction->job = p_cached_instruction->job;

		stat = JOB_GetCurrentAssignment(p_job, &(p_instruction->resources_to_release));
		XERR_OK_AB(stat);

		stat = RESOURCES_SET_LeaveUsesInStates(&(p_instruction->resources_to_release),
			&use_state, 1/* num of uses */);
		XERR_OK_AB(stat);

		*p_is_valid = XTRUE;
	}

    XDEBUG_EXIT_POINT;

	/* in case of error p_is_valid will be false since it is initiated so */

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_ReleaseInstructionIterator (
	_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator)
{
	XDEBUG_DEFINE_FUNC(RM_ReleaseInstructionIterator)

	XSTATUS stat = X_OK;
	int itr_idx;

	/* ensuring in parameters */
	XDEBUG_ASSERT(instruction_iterator != RCM_INSTRUCTION_ITERATOR_ILLEGAL);

	/* find the iterator in the array */
	for(itr_idx = 0 ; itr_idx < RM_MAX_INSTRUCTIONS_ITERATORS ; ++itr_idx)
	{
		if(iterators[itr_idx].iterator == instruction_iterator)
		{
			XDEBUG_LOW_REPORT_1(0u, "instruction itr %d RELEASED",
				instruction_iterator);
			break;
		}
	}

	/* if iterator was not found */
	if(itr_idx == RM_MAX_INSTRUCTIONS_ITERATORS)
	{
		XDEBUG_ASSERT_ZERO("Invalid iterator");
		XERR_RAISE(stat, X_ERROR);
	}

	/* ensure validity */
	XDEBUG_ASSERT(iterators[itr_idx].processed == XTRUE);

	/* Initialize iterator */
	InitIterator(&iterators[itr_idx]);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_GetResourceInstanceInfo(
		_in_		RCM_RESOURCE_TYPE			resource_type,
		_in_		RCM_RESOURCE_INSTANCE_ID	resource_instance_id,
		_in_		RCM_HOST_ID					host_id,
		_in_out_	RM_RESOURCE_QUERY			*p_resource_query)

{
	XDEBUG_DEFINE_FUNC(RM_GetResourceInstanceInfo)

	XSTATUS		stat = X_OK;

	stat = ASSIGNER_GetResourceInfo(resource_type, resource_instance_id,
		host_id, p_resource_query);
	XERR_GO(stat == X_OK);


	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_AddResourceFactory(
					_in_	RESOURCE_FACTORY			*p_factory)
{
	XDEBUG_DEFINE_FUNC(RM_AddResourceFactory)

	XSTATUS		stat = X_OK;

	stat = ASSIGNER_AddResourceFactory(p_factory);
	XERR_GO(stat==X_OK);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_AddResourceInstance (
					_in_ RCM_RESOURCE_USES_ASSIGNMENT *p_resource)
{
	XDEBUG_DEFINE_FUNC(RM_AddResourceInstance)

	XSTATUS		stat = X_OK;

	XDEBUG_LOW_REPORT_1(0u, "_in_ parameters : type = %d\n",
		p_resource->resource_identifier.resource_type);

	stat = ASSIGNER_AddResourceInstance(p_resource);
	XERR_GO(stat==X_OK);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RM_GetDiskQuotaPartId(
									  _in_		RCM_RESOURCE_INSTANCE_ID		diskInstanceId,
									  _out_		XQUOTA_PART_HANDLE				*p_xquotaPartId)
{
	XDEBUG_DEFINE_FUNC(RM_GetDiskQuotaPartId)

	XSTATUS		stat = X_OK;

	XDEBUG_LOW_REPORT_1(0u, "_in_ parameters : diskInstanceId = 0x%x\n",
		diskInstanceId);

	stat = ASSIGNER_GetDiskQuotaPartId(diskInstanceId, p_xquotaPartId);
	XERR_GO(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
/* Private functions implementation */
/*===========================================================================*/

/*****************************************************************************/
PRVFUNC XSTATUS CacheInstruction(
	_in_	RCM_CLIENT_HANDLE		client_handle,
	_out_	RCM_CLIENT_INSTRUCTION	*p_instruction)
/*!<
	\Description: inserts the given instruction into the cache
	\Parameters:
		\- client_handle :
		\- p_instruction :
	\Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CacheInstruction)

	XSTATUS stat = X_OK;
	int		itr_idx;
	int		free_itr_idx = -1;
	RM_CACHED_INSTRUCTION	*p_cached_instruction;

	/* find an iterator to write the instruction to */
	/* loop for each iterator */
	for(itr_idx = 0 ; itr_idx < RM_MAX_INSTRUCTIONS_ITERATORS ; ++itr_idx)
	{
		/* current iterator is optional only if it is not processed */
		if(iterators[itr_idx].processed == XFALSE)
		{
			if(iterators[itr_idx].client_handle == RCM_CLIENT_HANDLE_ILLEGAL)
			{
				if(free_itr_idx < 0)
				{
					free_itr_idx = itr_idx;
				}
			}
			else if(iterators[itr_idx].client_handle == client_handle)
			{
				break;
			}
		}
	}

	/* if didn't find an iterator for same client */
	if(itr_idx == RM_MAX_INSTRUCTIONS_ITERATORS)
	{
		/* allocate a new iterator */
		itr_idx = free_itr_idx;
		if(itr_idx < 0)
		{
			XDEBUG_ASSERT_ZERO("no free iterators");
			XERR_RAISE(stat, X_ERROR);
		}
		/* init new iterator */
		iterators[itr_idx].iterator = iterator_handle;
		iterators[itr_idx].client_handle = client_handle;
		/* increment the iterators handle */
		++iterator_handle;
		/* Roll-over if all handles are already used */
		if(iterator_handle == RCM_INSTRUCTION_ITERATOR_ILLEGAL)
		{
			++iterator_handle;
		}
	}

	/* insert the instruction into the buffer */
	if(iterators[itr_idx].buffer_size == RM_INSTRUCTIONS_BUFFER_SIZE)
	{
		XDEBUG_ASSERT_ZERO("buffer is full");
		XERR_RAISE(stat, X_ERROR);
	}

	p_cached_instruction =
		&(iterators[itr_idx].instructions_buffer[iterators[itr_idx].buffer_size]);

	p_cached_instruction->info = p_instruction->info;
	p_cached_instruction->instruction = p_instruction->instruction;
	p_cached_instruction->job = p_instruction->job;

	++(iterators[itr_idx].buffer_size);

	if(iterators[itr_idx].buffer_size == RM_INSTRUCTIONS_BUFFER_SIZE)
	{
		XDEBUG_LOW_REPORT_1(0u, "Iterator %u is full and processed",
			iterators[itr_idx].iterator);
		stat = ProcessInstructionsIterator(&(iterators[itr_idx]));
		XERR_OK_AB(stat);
	}

    XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC void InitIterator(
		_in_out_		ITERATOR_BUFFER					*p_iterator_buffer)
/*!<
  \Description: Initialize an iterator buffer fields
  \Parameters:
      \- p_iterator_buffer : Iterator buffer to initialize
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitIterator)

	/* init fields */
	p_iterator_buffer->buffer_size = 0;
	p_iterator_buffer->position = 0;
	p_iterator_buffer->processed = XFALSE;
	p_iterator_buffer->client_handle = RCM_CLIENT_HANDLE_ILLEGAL;
	p_iterator_buffer->iterator = RCM_INSTRUCTION_ITERATOR_ILLEGAL;
}


/*===========================================================================*/
PRVFUNC XSTATUS RM_SetNewAssignment(
	_in_out_	RCM_JOB								*p_job,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment)
{
	XDEBUG_DEFINE_FUNC(RM_SetNewAssignment)

	XSTATUS								stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	freed_set;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	temp_set;
	int res_idx;
	int	use_idx;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_new_assignment);

	stat = JOB_GetCurrentAssignment(p_job, &temp_set);
	XERR_OK_AB(stat);

	stat = RESOURCES_SETS_GetSubstruction(
		&temp_set, p_new_assignment, &freed_set);
	XERR_OK_AB(stat);

	for(res_idx = 0 ; res_idx < temp_set.num_assignments ; ++res_idx)
	{
		p_resource = &(freed_set.resource_assignments[res_idx]);

		for(use_idx = 0 ; use_idx < p_resource->num_uses ; ++use_idx)
		{
			p_resource->use_assignments[use_idx].state =
				E_INTERNAL_RESOURCE_USE_STATE_NONE;
		}

		stat = JOB_SetResourceAssignment(p_job, p_resource);
		XERR_OK_AB(stat);
	}

	for(res_idx = 0 ; res_idx < p_new_assignment->num_assignments ; ++res_idx)
	{
		stat = JOB_SetResourceAssignment(
			p_job, &p_new_assignment->resource_assignments[res_idx]);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CheckForPendingResourceUses(
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment,
	_out_		XBOOL								*p_is_pending_for_resource)
/*!<
  \Description: Returns true if there are resources with pending uses
  in given RCM_RESOURCE_USES_ASSIGNMENT_SET, false otherwise
  \Parameters:
      \- p_new_assignment : Uses assignment set to check
      \- p_is_pending_for_resource : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckForPendingResourceUses)
	XSTATUS stat = X_OK;
	XSTATUS res_itr_stat = X_ERROR;

	RESOURCES_ITERATOR res_itr = XNULL;
	USES_ITERATOR use_itr = XNULL;

	RCM_RESOURCE_USES_ASSIGNMENT *p_resource;
	RCM_USE_ASSIGNMENT *p_use;

	/* Set return value */
	*p_is_pending_for_resource = XFALSE;
	res_itr_stat = RESOURCES_SET_GetResourcesIterator(p_new_assignment, &res_itr);
	stat = res_itr_stat;
	XERR_OK_AB(stat);

	while( (p_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL)
	{
		stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
		XERR_OK_AB(stat);

		while ( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				*p_is_pending_for_resource = XTRUE;
				break; /* Found pending resource use */
			}
		} /* Loop over resource uses */

		stat = USES_ITERATOR_Close (use_itr);
		XERR_OK_AB(stat);

		if (*p_is_pending_for_resource == XTRUE)
		{
			break; /* Found pending resource use */
		}
	} /* Loop over assigned resources */

	XDEBUG_EXIT_POINT;
	if (res_itr_stat == X_OK)
	{
		res_itr_stat = RESOURCES_ITERATOR_Close(res_itr);
		stat = (stat != X_OK) ? stat : res_itr_stat;
	}
	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS RM_HandleNewAssignment(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_old_assignment,
	_out_		E_RESOLUTION_INTERACTION_MODE		*p_interaction_mode,
	_out_		XBOOL								*p_assignment_changed)
{
	XDEBUG_DEFINE_FUNC(RM_HandleNewAssignment)

	XSTATUS stat = X_OK;

	RCM_RESOURCE_USES_ASSIGNMENT_SET sets_union;

	RCM_RESOURCE_USES_ASSIGNMENT	*p_current_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_old_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_new_resource;

	RCM_USE_ASSIGNMENT				*p_current_use;
	RCM_USE_ASSIGNMENT	*p_old_use;
	RCM_USE_ASSIGNMENT				*p_new_use;

	RCM_USE_ASSIGNMENT_STATE new_state;

	RESOURCES_ITERATOR	res_itr = XNULL;
	USES_ITERATOR		use_itr = XNULL;

	E_RESOLUTION_INTERACTION_MODE use_result;

	/* return values init */
	*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
	*p_assignment_changed = XFALSE;

	stat = RESOURCES_SETS_GetUnion(
		p_new_assignment, p_old_assignment, &sets_union);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_GetResourcesIterator(&sets_union, &res_itr);
	XERR_OK_AB(stat);

	while( (p_current_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		stat = RESOURCES_SET_FindResource(p_new_assignment,
			&(p_current_resource->resource_identifier), &p_new_resource);
		XERR_OK_AB(stat);

		stat = RESOURCES_SET_FindResource(p_old_assignment,
			&(p_current_resource->resource_identifier), &p_old_resource);
		XERR_OK_AB(stat);

		stat = RESOURCE_GetUsesIterator(p_current_resource, &use_itr);
		XERR_OK_AB(stat);

		while( (p_current_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			p_new_use = XNULL;
			p_old_use = XNULL;

			if(p_new_resource)
			{
				stat = RESOURCE_FindUse(p_new_resource,
					p_current_use->resource_use.use_type, &p_new_use);
				XERR_OK_AB(stat);
			}

			if(p_old_resource)
			{
				stat = RESOURCE_FindUse(p_old_resource,
					p_current_use->resource_use.use_type, &p_old_use);
				XERR_OK_AB(stat);
			}

			stat = RM_GetNewUseAssignment(
				p_new_use, p_old_use, &use_result, &new_state);
			XERR_OK_AB(stat);

			/* check if assignment is different */
			if(p_old_use == XNULL || p_new_use == XNULL ||
				p_old_use->state != new_state)
			{
				*p_assignment_changed = XTRUE;
			}

			/* set the value for new only if new is found */
			if(p_new_use)
			{
				p_new_use->state = new_state;
			}
			else
			{
				XDEBUG_ASSERT(new_state == E_INTERNAL_RESOURCE_USE_STATE_NONE);
			}

			if((*p_interaction_mode) < use_result)
			{
				*p_interaction_mode = use_result;
			}
		}/* iterate all uses in resource */

		stat = USES_ITERATOR_Close(use_itr);
		XERR_OK_AB(stat);

	}/* iterate all resources in set */

	XDEBUG_EXIT_POINT;

	/* iterators closing for cleanup on errors */
	if(use_itr)
	{
		USES_ITERATOR_Close(use_itr);
	}
	if(res_itr)
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	if(stat != X_OK)
	{
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_UNDEF;
		*p_assignment_changed = XFALSE;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RM_GetNewUseAssignment(
	_in_	RCM_USE_ASSIGNMENT				*p_new_use,
	_in_	RCM_USE_ASSIGNMENT				*p_old_use,
	_out_	E_RESOLUTION_INTERACTION_MODE	*p_interaction_mode,
	_out_	RCM_USE_ASSIGNMENT_STATE		*p_new_state)
/*!<
	\Description: Sets the new assignment status for a given use and returns
	the interaction mode this update requires.

	Next table describes for each combination of new and old uses the resulted
	new state and the required interaction mode. Each cell in the matrix is
	of the form: [new state]\[interaction mode] or "N/A" if the transition
	is not expected and asserted:

	=========================================================================================
	new state:		none		pending			assigned		releasing		required
	old state
	---------
	none			none\none	pending\none	pending\retry	N/A				required\none

	pending			none\retry	pending\none	pending\none	N/A				N/A

	assigned		N/A			N/A				assigned\none	releasing\instr.N/A

	releasing		none\none	N/A				N/A				releasing\none	N/A

	required		N/A			pending\none	pending\retry	N/A				required\none
	=========================================================================================

	(1) "none" state is when the appropriate pointer is null. If the new state
	is "none" a new use may be added to the new assignment with none state.

	\Parameters:
		\- p_new_use:
		\- p_old_use:
		\- p_interaction_mode:
		\- p_new_state:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(RM_GetNewUseAssignment)

	XSTATUS stat = X_OK;

	RCM_USE_ASSIGNMENT_STATE old_state = E_INTERNAL_RESOURCE_USE_STATE_NONE;
	RCM_USE_ASSIGNMENT_STATE new_state = E_INTERNAL_RESOURCE_USE_STATE_NONE;

	if(p_old_use)
	{
		old_state = p_old_use->state;
	}

	if(p_new_use)
	{
		new_state = p_new_use->state;
	}

	switch(new_state)
	{
	case E_INTERNAL_RESOURCE_USE_STATE_NONE:
		/* default interaction for none */
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
		switch(old_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
			*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_PERFORM_INSTRUCTION;
			break;
		case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
		case E_INTERNAL_RESOURCE_USE_STATE_REQUIRED:
                XDEBUG_LOW_REPORT_1(0u, "from %d to none", old_state);
				XDEBUG_ASSERT_ZERO("unexpected");
				XERR_RAISE(stat, X_ERROR);

            default:
                break;
		}
		break;
	case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
		/* default interaction for pending */
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
		switch(old_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
		case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
                XDEBUG_LOW_REPORT_1(0u, "from %d to pending", old_state);
				XDEBUG_ASSERT_ZERO("unexpected");
				XERR_RAISE(stat, X_ERROR);

            default:
                break;
		}
		break;
	case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
		/* default interaction for assigned */
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_RETRY;
		/* default state in this case is 'pending' */
		new_state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
		XDEBUG_HIGH_REPORT_0(0u, "Job was assigned and changed to pending by RM because it should retry.");
		switch(old_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
			new_state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
			*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
			break;
		case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
			*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
			break;
		case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
                XDEBUG_LOW_REPORT_1(0u, "from %d to assigned", old_state);
				XDEBUG_ASSERT_ZERO("unexpected");
				XERR_RAISE(stat, X_ERROR);

            default:
                break;
		}
		break;
	case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
		/* default interaction for releasing */
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
		switch(old_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
			*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_PERFORM_INSTRUCTION;
			break;
		case E_INTERNAL_RESOURCE_USE_STATE_NONE:
		case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
		case E_INTERNAL_RESOURCE_USE_STATE_REQUIRED:
                XDEBUG_LOW_REPORT_1(0u, "from %d to releasing", old_state);
				XDEBUG_ASSERT_ZERO("unexpected");
				XERR_RAISE(stat, X_ERROR);

            default:
                break;
		}
		break;
	case E_INTERNAL_RESOURCE_USE_STATE_REQUIRED:
		/* default interaction for releasing */
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_NONE;
		switch(old_state)
		{
		case E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED:
		case E_RCM_USE_ASSIGNMENT_STATE_PENDING:
		case E_RCM_USE_ASSIGNMENT_STATE_RELEASING:
                XDEBUG_LOW_REPORT_1(0u, "from %d to required", old_state);
				XDEBUG_ASSERT_ZERO("unexpected");
				XERR_RAISE(stat, X_ERROR);

            default:
                break;
		}
		break;
	default:
		XDEBUG_ASSERT_ZERO("unexpected state for new");
		XERR_RAISE(stat, X_ERROR);

	}

	*p_new_state = new_state;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_new_state = E_RCM_USE_ASSIGNMENT_STATE_UNDEF;
		*p_interaction_mode = E_RESOLUTION_INTERACTION_MODE_UNDEF;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS ProcessInstructionsIterator(
	_in_out_ ITERATOR_BUFFER *p_iterator_buffer)
{
	XDEBUG_DEFINE_FUNC(ProcessInstructionsIterator)

	XSTATUS		stat = X_OK;
	RCM_CLIENT_EX	client;

	/* mark that this iterator is processed */
	p_iterator_buffer->processed = XTRUE;

	/* get the client from jobs API */
	stat = JOBS_GetClientByHandle(p_iterator_buffer->client_handle, &client);
	XERR_OK_AB(stat);

	/* send client the iterator handle */
	client.perform_instructions(p_iterator_buffer->iterator);
	XDEBUG_LOW_REPORT_1(0u, "instruction itr %d ISSUED",
		p_iterator_buffer->iterator);

	XDEBUG_EXIT_POINT;

	return stat;
}



#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
PUBFUNC XSTATUS FreeRMGlobalMemory(void)
{


	XDEBUG_DEFINE_FUNC(FreeRMGlobalMemory)
	XSTATUS			stat = X_OK;

	if ( iterators != NULL)
	{
	      xfree(iterators);
		iterators = NULL;
   	      xfree(retry_buffer);
		retry_buffer = NULL;
	      xfree(pending_buffer);
		pending_buffer = NULL;
	}

	return stat;
}

#endif


/*============================== E  O  F ========================================*/
