/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

  \Implementation details: Implementation of job_resources.h.
  The implementation is composed of two aspects, the first is to redirect calls
  to the appropriate auxilliary component (by the job_resources_private API).
  The other group of actions is a set of generic algorithms this unit
  performs.

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "rcm_common.h"
#include "job_private.h"
#include "job_factory.h"
#include "job_resources.h"
#include "job_resources_private.h"
#include "resource_uses.h"

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
#include "rcm_proj_funcs.h" /* for periodical printing */
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("job_resources", RCM)

typedef enum _JR_FLAGS
{
	F_JR_FLAG_NONE = 0,

	F_JR_FLAG_IN_RELESAE = 0x1

}JR_FLAGS;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define JR_MAX_CONCURRENT_ASSIGN_PROCESSES	(2)

typedef struct _JR_ASSIGN_PROCESS_DATA{
	JOB_REQUIREMENT_TEMPLATE	*p_assignment_req;
	RCM_JOB						*p_assigned_job;
}JR_ASSIGN_PROCESS_DATA;

#define JR_MAX_JOBS_WITH_UNNEEDED_RESOURCES	(10)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Globals used for caching changes in allocation update sessions */
/* cache of assignment: */
static RCM_RESOURCE_USES_ASSIGNMENT_SET assignment_cache;
/* pointer to active job in assignment session: */
static RCM_JOB *p_current_job = XNULL;

static JR_ASSIGN_PROCESS_DATA AssignDataList[
	JR_MAX_CONCURRENT_ASSIGN_PROCESSES];

static int Initializer = 0;

static XRCM_JOB_HANDLE JobsWithUnneededResources[JR_MAX_JOBS_WITH_UNNEEDED_RESOURCES];
static int JobsWithUnneededResourcesSize = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	XSTATUS JR_CleanConfigAssignment(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_config_assgn);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS JR_CleanRequirement(
	_in_out_	JOB_REQUIREMENT	*p_requirement);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS JR_IsConfigRequirementMet(
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_conf_assn,
	_in_		JOB_CONFIGURATION_REQUIREMENT		*p_conf_req,
	_out_	XBOOL								*p_result);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS JR_IsDedicatedStatus(
	_in_		int		status,
	_out_	XBOOL	*p_result);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS JR_SelectActiveConfig(
	_in_out_	RCM_JOB								*p_job,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
	_in_		JR_REQUIREMENT_ID					req_id);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS TemplateToRequirement(
	_in_	JOB_REQUIREMENT_TEMPLATE			*p_template,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
	_out_	JOB_REQUIREMENT						*p_requiremnt);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS GetCurrentAssignedRequirement(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
	_out_	JOB_REQUIREMENT						*p_requiremnt);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XBOOL JR_IsInReleasingSession(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC JR_REQUIREMENT_ID JR_GetJobRequirementID(_in_ RCM_JOB *p_job);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS JR_HandleUnneededResources(_in_ XMSG *p_msg);
/*===========================================================================*/

/*****************************************************************************\
  \Job Resources API - Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Init(_in_ JOB_RESOURCES *jr)
{
	XDEBUG_DEFINE_FUNC(JR_Init)

	int i;

	if(Initializer == 0)
	{
		for(i = 0 ; i < JR_MAX_CONCURRENT_ASSIGN_PROCESSES ; ++i)
		{
			AssignDataList[i].p_assigned_job = XNULL;
		}

		RCM_RegisterIoClient(JR_HandleUnneededResources);

		Initializer = 1;
	}

	/* ensuring null values */
	XDEBUG_ASSERT(jr);

	/* Init of current assignment handle */
	jr->assgn_handle = ASSGN_REPOS_ILLEGAL_HANDLE;

	/* init of flags */
	jr->flags = F_JR_FLAG_NONE;

	jr->requirement_id = E_JR_REQUIREMENT_ID_EMPTY;

	jr->active_config = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_Clone(
	_in_	JOB_RESOURCES *p_jr_source,
	_out_	JOB_RESOURCES *p_jr_dest)
{
	XDEBUG_DEFINE_FUNC(JR_Copy)

	XSTATUS			stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;

	/* ensuring null values */
	XDEBUG_ASSERT(p_jr_dest);
	XDEBUG_ASSERT(p_jr_source);

	/* copying all fields 'as is' */
	*p_jr_dest = *p_jr_source;

	/* Set the assignemnt handle to illgal before storing the new one */
	p_jr_dest->assgn_handle = ASSGN_REPOS_ILLEGAL_HANDLE; 

	/* Retrieveing the source's assignment */
	stat = JR_Private_RetrieveAssignment(
		p_jr_source->assgn_handle, &assignment);
	XERR_OK_AB(stat);

	/* Storing the assignment with a new handle */
	stat = JR_Private_StoreAssignment(&assignment, &p_jr_dest->assgn_handle);
	XERR_OK_AB(stat);

	if(p_jr_dest->flags & F_JR_FLAG_IN_RELESAE)
	{
		XDEBUG_HIGH_REPORT_0(0u, "JR copied in releasing session");
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_Destruct(_in_ JOB_RESOURCES *jr)
{
	XDEBUG_DEFINE_FUNC(JR_Destruct)

	XSTATUS	stat = X_OK;

	/* ensuring null values */
	XDEBUG_ASSERT(jr);

	/* Free ASSGN_REPOS handle if valid */
	if(jr->assgn_handle != ASSGN_REPOS_ILLEGAL_HANDLE)
	{
		stat = JR_Private_ReleaseAssignmentHandle(jr->assgn_handle);
		/* If stat!=0 we want to set the assignment handle to illegal.*/
		jr->assgn_handle = ASSGN_REPOS_ILLEGAL_HANDLE;
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_CleanAssignment(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JR_CleanAssignment)

	XSTATUS stat = X_OK;
	XSTATUS								res_itr_stat = X_ERROR;
	XSTATUS								use_itr_stat = X_ERROR;

	/* variables to handle job's assignment */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_USE_ASSIGNMENT					*p_use;
	XBOOL								replace_assignment = XFALSE;

	RESOURCES_ITERATOR					res_itr = XNULL;
	USES_ITERATOR						use_itr = XNULL;

	XDEBUG_ASSERT(p_job);

	/* get current assignment of job */
	stat = JR_GetCurrentAssignment(p_job, &assignment);
	XERR_OK_AB(stat);

	res_itr_stat = RESOURCES_SET_GetResourcesIterator(&assignment, &res_itr);
	XERR_OK_AB(res_itr_stat);

	while ( (p_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{

		use_itr_stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
		XERR_OK_AB(use_itr_stat);

		while ( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			if(p_use->state != E_INTERNAL_RESOURCE_USE_STATE_REQUIRED)
			{
				stat = RESOURCE_RemoveUse(p_resource, p_use);
				XERR_OK_AB(stat);
				replace_assignment = XTRUE;
			}
		}

		if(p_resource->num_uses == 0)
		{
			RESOURCES_SET_RemoveResource(&assignment, p_resource);
			XERR_OK_AB(stat);
		}

		if( use_itr_stat == X_OK )
		{
			USES_ITERATOR_Close(use_itr);
		}
	}

	if(replace_assignment)
	{
		stat = JR_Private_ReleaseAssignmentHandle(
			p_job->job_resources.assgn_handle);

		/* assignment-handle must be illegal before storing an assignemnt
		If stat!=0 we want to set the assignment handle to illegal.*/
		p_job->job_resources.assgn_handle = ASSGN_REPOS_ILLEGAL_HANDLE;
		XERR_OK_AB(stat);

		stat = JR_Private_StoreAssignment(
			&assignment, &p_job->job_resources.assgn_handle);
		XERR_OK_AB(stat);

		/* first turn off the release bit */
		p_job->job_resources.flags &= (~F_JR_FLAG_IN_RELESAE);
		
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		if(JR_IsInReleasingSession(&assignment))
		{
			RESOURCES_SET_Print(&assignment);
			XDEBUG_ASSERT_ZERO("assignment is not expected to be in releasing mode");
			XERR_RAISE(stat, X_ERROR);
		}
#endif
	}

	/* Set the requirement to empty. */
	p_job->job_resources.requirement_id = E_JR_REQUIREMENT_ID_EMPTY;

	XDEBUG_EXIT_POINT;

	if( res_itr_stat == X_OK )
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetJobRequirement(
	_in_	RCM_JOB			*p_job,
    _out_	JOB_REQUIREMENT	*p_requirement)
{
	XDEBUG_DEFINE_FUNC(JR_GetJobRequirement)

	XSTATUS							stat = X_OK;
	/* current assignmnet is needed to calculate the requirement */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	JOB_REQUIREMENT_TEMPLATE		*p_req_template;
	JR_REQUIREMENT_ID					req_id;

	/* ensuring null values */
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_requirement);

	/* Get current assignment */
	stat = JR_GetCurrentAssignment(p_job, &assignment);
	XERR_OK_AB(stat);

	/* clean the requirement */
	stat = JR_CleanRequirement(p_requirement);
	XERR_OK_AB(stat);

	if((p_job->job_resources.flags) & F_JR_FLAG_IN_RELESAE)
	{
		req_id = E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT;
	}
	else
	{
		/* Get the ID of current requirement */
		req_id = p_job->job_resources.requirement_id;
        if(req_id == E_JR_REQUIREMENT_ID_UNDEF)
		{
			XDEBUG_ASSERT_ZERO("illegal requirement ID");
			XERR_RAISE(stat, X_ERROR);
		}
	}

	switch(req_id)
	{
	case E_JR_REQUIREMENT_ID_EMPTY:
		p_requirement->num_configs = 0;
		break;
	case E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT:
		/* get current assignment requirement */
		stat = GetCurrentAssignedRequirement(&assignment, p_requirement);
		XERR_OK_AB(stat);
		break;
	default:
		stat = JR_Private_GetRequirementTemplate(req_id, &p_req_template);
		XERR_AB(stat == X_OK && p_req_template);

		stat = TemplateToRequirement(
			p_req_template, &assignment, p_requirement);
		XERR_OK_AB(stat);
		break;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JR_SetJobRequirementId(
	_in_	RCM_JOB				*p_job,
    _in_	JR_REQUIREMENT_ID	requirement_id)
{
	XDEBUG_DEFINE_FUNC(JR_SetJobRequirementId)

	XSTATUS							stat = X_OK;
	XRCM_JOB_HANDLE			job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XMSG			xmsg;
	/* Variables to deal with unneeded resources */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	unneeded_resources;
	RCM_USE_ASSIGNMENT_STATE			use_state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;

	stat = JOB_GetHandle (p_job, &job_handle);
	XERR_OK_GO(stat);

	/* ensuring null values */
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(requirement_id > E_JR_REQUIREMENT_ID_UNDEF);

	if(p_job->job_resources.requirement_id != requirement_id)
	{
		XDEBUG_LOW_REPORT_3(0u, "Setting requirement for job 0x%x old=%d new=%d", 
			job_handle, p_job->job_resources.requirement_id, requirement_id);

	p_job->job_resources.requirement_id = requirement_id;

		stat = JR_GetUnnecessaryResources(p_job, &unneeded_resources);
		XERR_OK_AB(stat);

		stat = RESOURCES_SET_LeaveUsesInStates(&unneeded_resources,
			&use_state, 1/* num of uses */);
		XERR_OK_AB(stat);

		if(unneeded_resources.num_assignments > 0)
		{
			XDEBUG_LOW_REPORT_0(0u, "Printing unneeded resources in PENDING");
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE			
			RESOURCES_SET_Print(&unneeded_resources);
#endif	
		
			XDEBUG_ASSERT(JobsWithUnneededResourcesSize < 
				JR_MAX_JOBS_WITH_UNNEEDED_RESOURCES);

			JobsWithUnneededResources[JobsWithUnneededResourcesSize] = job_handle;
			++JobsWithUnneededResourcesSize;

			/* Send message only if this is the first job */
			if(JobsWithUnneededResourcesSize == 1)
			{
				XDEBUG_LOW_REPORT_1(0u, "Sending message to check job 0x%x unneeded resources", 
					job_handle);
				
				xmsg.XCLASS = XTVSER_MSG_CLASS;
				xmsg.XTYPE = E_RCM_NOTIFY_INTERNAL_HANDLE_UNNEEDED_RESOURCES;

				/* Send notification to RCM */
				stat = RCM_SendMessage(&xmsg);
				XERR_OK_AB(stat);
			}
			else
			{
				XDEBUG_LOW_REPORT_2(0u, "Message is skipped for job 0x%x queue size is %d", 
					job_handle, JobsWithUnneededResourcesSize - 1);
			}
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "No unneeded pending uses for 0x%x", job_handle);
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_SetInstanceRequirement(
	_in_	RCM_JOB							*p_job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_requirement,
	_in_	XBOOL							bOverride)
{
	XDEBUG_DEFINE_FUNC(JR_SetInstanceRequirement)

	XSTATUS								stat = X_OK;
	/* config assignmnet is needed to calculate the requirement */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	/* index of specific resource in the current assignment */
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	RCM_RESOURCE_IDENTIFIER				res_id;
	RCM_USE_ASSIGNMENT					*p_use;
	int									use_idx;
	XBOOL								bAddToCurrent = XFALSE;
	RCM_USE_ASSIGNMENT					*p_current_use = XNULL;


	/* ensuring null values */
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_requirement);
	if(p_current_job == p_job)
	{
		XDEBUG_LOW_REPORT_0(0u, "cannot set requirement inside assign update session. ignore.");
		return stat;
		/*
		XDEBUG_ASSERT_ZERO(
			"cannot set requirement inside assign update session");
		XERR_RAISE(stat, X_ERROR);
		*/
	}

	/* Get current assignment */
	stat = JR_GetCurrentAssignment(p_job, &assignment);
	XERR_OK_AB(stat);

	res_id.host_id = RCM_HOST_ID_ILLEGAL;
	res_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	res_id.resource_type = p_requirement->resource_identifier.resource_type;

	/* ensuring the resource type is 'pure' (one resource type and not
	a combination */
	XDEBUG_ASSERT(res_id.resource_type);
	XDEBUG_ASSERT(res_id.resource_type == 1 ||
		(!(res_id.resource_type & (res_id.resource_type-1))));

	stat = RESOURCES_SET_FindResource(&assignment, &res_id, &p_resource);
	XERR_OK_AB(stat);

	if(p_resource)
	{
		if (bOverride) {
			XDEBUG_LOW_REPORT_0(0u, "assignment already contains a resource of type. replace current resource with new one");
			stat = RESOURCES_SET_RemoveResource(&assignment, p_resource);
			XERR_OK_AB(stat);
		}
		else {
			if (p_resource->resource_identifier.instance_id != p_requirement->resource_identifier.instance_id) {
				XDEBUG_LOW_REPORT_0(0u, "assignment already contains a resource of required type and different instance. ignoring request");
				return stat;
			}
			else {
				/* A resource with same required type and instance already exists in the current assignment - so just add 
				the missing uses */
				bAddToCurrent = XTRUE;
			}
		}
		/*
		XDEBUG_ASSERT_ZERO("assignment already contains a resource of type");
		XERR_RAISE(stat, X_ERROR); */
	}

	/* release this job's assignment handle, since it is going to be changed */
	stat = JR_Private_ReleaseAssignmentHandle(p_job->job_resources.assgn_handle);

	/* assignment-handle must be illegal before storing an assignemnt
	If stat!=0 we want to set the assignment handle to illegal.*/
	p_job->job_resources.assgn_handle = ASSGN_REPOS_ILLEGAL_HANDLE;
	XERR_OK_AB(stat);

	if (!bAddToCurrent) {
		stat = RESOURCES_SET_AddResource(&assignment,
			&p_requirement->resource_identifier, &p_resource);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(p_resource);

		/* add all uses to resource */
		for(use_idx = 0 ; use_idx < p_requirement->num_uses ; ++use_idx)
		{
			stat = RESOURCE_AddUse(p_resource,
				&p_requirement->use_assignments[use_idx], &p_use);
			XERR_OK_AB(stat);

			p_use->state = E_INTERNAL_RESOURCE_USE_STATE_REQUIRED;
		}
	}
	else {
		/* add all uses to resource - if they are not already exist */
		for(use_idx = 0 ; use_idx < p_requirement->num_uses ; ++use_idx)
		{
			stat = RESOURCE_FindUse(p_resource, p_requirement->use_assignments[use_idx].resource_use.use_type, &p_current_use);
			/* if no such use in current assignment - add it in REQUIRED state */
			if (p_current_use == XNULL) {
				stat = RESOURCE_AddUse(p_resource, 
					&p_requirement->use_assignments[use_idx], &p_use);
				XERR_OK_AB(stat);

				p_use->state = E_INTERNAL_RESOURCE_USE_STATE_REQUIRED;
				XDEBUG_LOW_REPORT_1(0u, "Added REQUIRED use type %d to current assignment", p_requirement->use_assignments[use_idx].resource_use.use_type);
			}
		}
	}

	/* store the assignment as this job's assignment */
	stat = JR_Private_StoreAssignment(&assignment,
		&p_job->job_resources.assgn_handle);
	
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_BeginAssignmentUpdate(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JR_BeginAssignmentUpdate)

	XSTATUS							stat = X_OK;

	XDEBUG_ASSERT(p_job);

	if(p_current_job)
	{
		XDEBUG_ASSERT_ZERO("already in session");
		XERR_RAISE(stat, X_ERROR);
	}

	/* loading current assignmnet into the assignment_cache.
	This call MUST precede the next call which sets p_current_jr to
	jr, because after that all calls to JR_GetCurrentAssignment will
	return the assignment_cache */
	stat = JR_GetCurrentAssignment(p_job, &assignment_cache);
	XERR_OK_AB(stat);

	/* Closing the assgn_repos handle of this JR, because the assignment
	is going to be changed */
	stat = JR_Private_ReleaseAssignmentHandle(
		p_job->job_resources.assgn_handle);

	/* assignment-handle must be illegal before storing an assignemnt
	If stat!=0 we want to set the assignment handle to illegal.*/
	p_job->job_resources.assgn_handle = ASSGN_REPOS_ILLEGAL_HANDLE;
	XERR_OK_AB(stat);

	/* marking active update session for this JR */
	p_current_job = p_job;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		/* cleaning if session was opened */
		p_current_job = XNULL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_EndAssignmentUpdate(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JR_EndAssignmentUpdate)

	XSTATUS							stat = X_OK;
	JOB_CONFIGURATION_REQUIREMENT	*p_conf_req;
	/* flag for checking for requirements satisfaction */
	XBOOL							is_req_met;
	/* id of new config if changed */
	JR_REQUIREMENT_ID				req_id;
	/* new configuration if needed */
	JR_CONFIG_REQUIREMENT_ID		config_id;
	XRCM_JOB_HANDLE					job_handle;
	int								is_in_release;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	static OBC						default_obc = XNULL;
	OBC								current_obc;
#endif

	/* ensuring params validity and current JR is the active one */
	XDEBUG_ASSERT(p_job);

	if(p_current_job != p_job)
	{
		XDEBUG_ASSERT_ZERO("not active job");
		XERR_RAISE(stat, X_ERROR);
	}

	/* Here the JR needs to check if the promised active config is satisfied,
	if not it needs to find the new active config. It also needs to mark
	unneeded resources. The next call finds if the current assignment
	satisfies active config, if not a new active is chosen. */

	stat = JR_GetActiveConfigurationId(p_job, &config_id);
	XERR_OK_AB(stat);

	switch(config_id)
	{
	case E_JR_CONFIG_REQUIREMENT_ID_CURRENT_ASSIGNMENT:
	case E_JR_CONFIG_REQUIREMENT_ID_UNDEF:
		is_req_met = XTRUE;
		break;
	default:
		stat = JR_Private_GetConfigTemplate(config_id, &p_conf_req);
		XERR_OK_AB(stat);

		stat = JR_IsConfigRequirementMet(
			&assignment_cache, p_conf_req, &is_req_met);
		XERR_OK_AB(stat);
		break;
	}

	/* if result is true, it means everything's cool, the session ended well */
	if (is_req_met == XTRUE)
	{
        stat = JOB_SetEvent(p_job, E_JOB_EVENT_JR_ACTIVE_CONFIG_SATISFIED, 0, XNULL);
		XERR_OK_AB(stat);
	}
	/* if result is false, it means the session ended with failure */
	else
	{
        stat = JOB_SetEvent(p_job, E_JOB_EVENT_JR_ACTIVE_CONFIG_VIOLATED, 0, XNULL);
		XERR_OK_AB(stat);

		/* Get the ID of current requirement */
		req_id = JR_GetJobRequirementID(p_job);

		/* call to find the new active config */
		stat = JR_SelectActiveConfig(p_job, &assignment_cache, req_id);
		XERR_OK_AB(stat);
	}	/* end: the original active was not satisfied after this session */

	/* Storing the cached assignment into the repository */
	stat = JR_Private_StoreAssignment(&assignment_cache,
		&(p_job->job_resources.assgn_handle));

	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	/* in debug versions for periodical printing */
	if(default_obc == XNULL)
	{
		stat = RCM_CONTEXT_GetOBCbyIndex(0, &default_obc);
		XERR_OK_AB(stat);
	}

	stat = RCM_CONTEXT_GetCurrentOBC(&current_obc);
	XERR_OK_AB(stat);

	/* only 'real' assignments are taken into consideration */
	if(current_obc == default_obc)
	{
		RCM_DEBUG_JobAssignmentChanged(p_job, &assignment_cache);
	}
#endif

	is_in_release = ((p_job->job_resources.flags) & F_JR_FLAG_IN_RELESAE);
	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	/* first turn off the release bit */
	p_job->job_resources.flags &= (~F_JR_FLAG_IN_RELESAE);
	if(JR_IsInReleasingSession(&assignment_cache))
	{
		/* if in release toggle on the flag */
		p_job->job_resources.flags |= F_JR_FLAG_IN_RELESAE;

		if(!is_in_release)
		{
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x entered release session", job_handle);
		}
	}
	else if(is_in_release)
	{
		XDEBUG_LOW_REPORT_1(0u, "job 0x%x exited release session", job_handle);
	}

	/* marking the assignment cache as free */
	p_current_job = XNULL;

	XDEBUG_EXIT_POINT;

	/* Cleanup in case of error: close the update session, mark no active
	config for this JR */
	if(stat != X_OK)
	{
		p_current_job = XNULL;
		p_job->job_resources.active_config = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_SetResourceAssignment(
	_in_	RCM_JOB							*p_job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_res_assn)
{
	XDEBUG_DEFINE_FUNC(JR_SetResourceAssignment)

	XSTATUS							stat = X_OK;
	XSTATUS							use_itr_stat = X_ERROR;

	/* references */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_trg_res = XNULL;
	RCM_USE_ASSIGNMENT				*p_src_use;
	RCM_USE_ASSIGNMENT				*p_trg_use;
	XRCM_JOB_HANDLE					job_handle;
	USES_ITERATOR					use_itr = XNULL;

	/* params and session validation */
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_res_assn);

	/* ensuring that opened session is for this JR */
	if(p_current_job != p_job)
	{
		XDEBUG_ASSERT_ZERO("illegal session");
		XERR_RAISE(stat, X_ERROR);
	}

	/* find if this resource type exists */
	stat = RESOURCES_SET_FindResource(&assignment_cache,
		&p_res_assn->resource_identifier, &p_trg_res);
	XERR_OK_AB(stat);

	if (!p_trg_res)
	{
		/* In case there is no entry for this resource type allocate it in
		new slot */
		stat = RESOURCES_SET_AddResource(&assignment_cache,
			&p_res_assn->resource_identifier, &p_trg_res);
		XERR_OK_AB(stat);
	}

	use_itr_stat = RESOURCE_GetUsesIterator(p_res_assn, &use_itr);
	XERR_OK_AB(use_itr_stat);

	/* handling different uses */
	while ( (p_src_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
	{
		stat = RESOURCE_FindUse(p_trg_res, p_src_use->resource_use.use_type,
			&p_trg_use);
		XERR_OK_AB(stat);

		if(p_trg_use)
		{
			/* if there is such a use in target */
			if(p_src_use->state == E_INTERNAL_RESOURCE_USE_STATE_NONE)
			{
				/* remove from resource when state is none */
				stat = RESOURCE_RemoveUse(p_trg_res, p_trg_use);
				XERR_OK_AB(stat);
			}
			else
			{
				/* update the state */
				p_trg_use->state = p_src_use->state;
			}
		}
		else
		{
			/* if use is not in resource add it */
			if(p_src_use->state == E_INTERNAL_RESOURCE_USE_STATE_NONE)
			{
				stat = JOB_GetHandle(p_job, &job_handle);
				XERR_OK_AB(stat);

				XDEBUG_WARNING_2(0u, "Setting use %d as empty to job 0x%x",
					p_src_use->resource_use.use_type, job_handle);
			}
			else
			{
				/* add the new use */
				stat = RESOURCE_AddUse(p_trg_res, p_src_use, XNULL);
				XERR_OK_AB(stat);
			}
		}
	}/* end loop for each use in resource */

	/* if resource in assignment lost all its uses remove it */
	if(p_trg_res->num_uses == 0)
	{
		stat = RESOURCES_SET_RemoveResource(&assignment_cache, p_trg_res);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if( use_itr_stat == X_OK )
	{
		USES_ITERATOR_Close(use_itr);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetCurrentAssignment(
	_in_	RCM_JOB								*p_job,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment)
{
	XDEBUG_DEFINE_FUNC(JR_GetCurrentAssignment)

	XSTATUS	stat = X_OK;

	/* ensuring null values stat is error so if error occures error will be
	returned */
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_assignment);

	/* If this JR is in update session, the assignment is in the cache */
	if (p_current_job == p_job)
	{
		*p_assignment = assignment_cache;
	}
	else {
		/* clean the assignmnet */
		stat = JR_CleanConfigAssignment(p_assignment);
		XERR_OK_AB(stat);
		if (p_job->job_resources.assgn_handle != ASSGN_REPOS_ILLEGAL_HANDLE)
		{
			/* Fill the assignment from the assignment repository */
			stat = JR_Private_RetrieveAssignment(
				p_job->job_resources.assgn_handle, p_assignment);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetUnnecessaryResources(
	_in_	RCM_JOB								*p_job,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources)
{
	XDEBUG_DEFINE_FUNC(JR_GetUnnecessaryResources)

	XSTATUS								stat = X_ERROR;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_config;
	JOB_CONFIGURATION_REQUIREMENT		*p_req_config;
	JOB_REQUIREMENT_TEMPLATE			*p_req_template;
	/* Variables for removing non-dedicated uses from the set */
	RESOURCES_ITERATOR	res_itr = XNULL;
	USES_ITERATOR		use_itr = XNULL;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_res;
	RCM_USE_ASSIGNMENT				*p_use;
	XBOOL isDedicated;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_resources);

	/* Return value init */
	p_resources->num_assignments = 0;

	stat = JR_GetCurrentAssignment(p_job, &current_config);
	XERR_OK_AB(stat);

	switch(p_job->job_resources.requirement_id) 
	{
	case E_JR_REQUIREMENT_ID_EMPTY:
		XDEBUG_LOW_REPORT_0(0u, "Job with empty requirement all assignment is unneeded");
		*p_resources = current_config;
		break;
	case E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT:
		XDEBUG_LOW_REPORT_0(0u, "Job requires current assignment all resources are needed");
		/* Do nothing return value is init to empty set */
		break;
	default:
		stat = JR_Private_GetRequirementTemplate(
			p_job->job_resources.requirement_id, &p_req_template);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(p_req_template);

		/* ASSUMPTION: we support only requirements with one configuration */
		if(p_req_template->num_configs != 1)
		{
			XDEBUG_ERROR_2(0u, "Requirement id=%d num_configs=%d", 
				p_req_template->id, p_req_template->num_configs);
			XDEBUG_ASSERT_ZERO("Multiple configuration requirement not supported");
			XERR_RAISE(stat, X_ERROR);
		}

		/* getting the first (and only) configuration in the requirement */
		stat = JR_Private_GetConfigTemplate(
			p_req_template->config_ids[0], &p_req_config);
		XERR_OK_AB(stat);

	/* return all resources in current assignment which are not in current
	active configuration requirement */
	stat = RESOURCES_SETS_GetSubstruction(
		&current_config, &p_req_config->resources, p_resources);
	XERR_OK_AB(stat);
	}

	/* If there are resources in assignment which are not in the requirement,
	leave only those in dedicated state. */
	if(p_resources->num_assignments > 0)
	{
		stat = RESOURCES_SET_GetResourcesIterator(p_resources, &res_itr);
		XERR_OK_AB(stat);

		/* Loop for each resource in set */
		while( (p_res = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
		{
			stat = RESOURCE_GetUsesIterator(p_res, &use_itr);
			XERR_OK_AB(stat);

			/* Loop for each use in resource */
			while( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
			{
				stat = JR_IsDedicatedStatus(p_use->state, &isDedicated);
				XERR_OK_AB(stat);

				if(!isDedicated)
				{
					/* If the use is not dedicted, remove it from the
					resource. */
					stat = RESOURCE_RemoveUse(p_res, p_use);
					XERR_OK_AB(stat);
				}
			}

			stat = USES_ITERATOR_Close(use_itr);
			XERR_OK_AB(stat);

			use_itr = XNULL;

			if(p_res->num_uses == 0)
			{
				/* If all uses are removed from the resource, remove the
				resource from the set */
				stat = RESOURCES_SET_RemoveResource(p_resources, p_res);
				XERR_OK_AB(stat);
			}
		}
	}

	XDEBUG_EXIT_POINT;

	if(use_itr)
	{
		stat = USES_ITERATOR_Close(use_itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if(res_itr)
	{
		stat = RESOURCES_ITERATOR_Close(res_itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_SetActiveConfigurationId(
	_in_	RCM_JOB						*p_job,
	_in_	JR_CONFIG_REQUIREMENT_ID	config_id)
{
	XDEBUG_DEFINE_FUNC(JR_SetActiveConfigurationId)

	XSTATUS stat = X_OK;

	/* params and session validation */
	XDEBUG_ASSERT(p_job);

	/* ensuring that opened session is for this JR */
	if(p_current_job != p_job)
	{
		XDEBUG_ASSERT_ZERO("illegal session");
		XERR_RAISE(stat, X_ERROR);
	}

	/* setting the JR's field */
	p_job->job_resources.active_config = config_id;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetActiveConfigurationId(
	_in_	RCM_JOB						*p_job,
	_in_	JR_CONFIG_REQUIREMENT_ID	*p_config_id)
{
	XDEBUG_DEFINE_FUNC(JR_GetActiveConfigurationId)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_config_id);

	/* setting the JR's field */
    *p_config_id = p_job->job_resources.active_config;
	if((p_job->job_resources.flags) & F_JR_FLAG_IN_RELESAE)
	{
		*p_config_id = E_JR_CONFIG_REQUIREMENT_ID_CURRENT_ASSIGNMENT;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_BeginAssignmentProcess(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JR_BeginAssignmentProcess)

	XSTATUS				stat = X_OK;
	JR_REQUIREMENT_ID	req_id;
	int					i;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(Initializer > 0);

	/* Get the ID of current requirement */
	req_id = p_job->job_resources.requirement_id;
	if(req_id == E_JR_REQUIREMENT_ID_UNDEF)
	{
		XDEBUG_ASSERT_ZERO("illegal requirement ID");
		XERR_RAISE(stat, X_ERROR);
	}

	for(i = 0 ; i < JR_MAX_CONCURRENT_ASSIGN_PROCESSES ; ++i)
	{
		if(AssignDataList[i].p_assigned_job == XNULL)
		{
			AssignDataList[i].p_assigned_job = p_job;
			AssignDataList[i].p_assignment_req = XNULL;

			if (req_id != E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT)
			{	
				stat = JR_Private_GetRequirementTemplate(
					req_id, &(AssignDataList[i].p_assignment_req));
				XERR_OK_AB(stat);
			}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			else
			{
				XRCM_JOB_HANDLE		job_handle;

				stat = JOB_GetHandle(p_job, &job_handle);
				XERR_OK_AB(stat);

				XDEBUG_LOW_REPORT_1(0u, "Job 0x%x Requires current assignment", job_handle);
			} /* req_id != E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT */
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
			break;
		}
	}

	if(i == JR_MAX_CONCURRENT_ASSIGN_PROCESSES)
	{
		XDEBUG_ASSERT_ZERO("too many assign processes");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_EndAssignmentProcess(
	_in_	RCM_JOB							*p_job,
	_out_	RCM_ASSIGNMENT_REQUEST_STATUS	*p_result)
{
	XDEBUG_DEFINE_FUNC(JR_EndAssignmentProcess)

	XSTATUS						stat = X_OK;
	int							i;
	JOB_REQUIREMENT_TEMPLATE	*p_assignment_req = XNULL;
	/* the job's assignment */
	RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;
	/* references to iterate the assignment */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	/* indices */
	int res_idx;
	int use_idx;
	int config_idx;

	/* ensuring null values */
	XDEBUG_ASSERT(p_result);

	for(i = 0 ;
		i < JR_MAX_CONCURRENT_ASSIGN_PROCESSES ;
		++i)
	{
		if(AssignDataList[i].p_assigned_job == p_job)
		{
			p_assignment_req = AssignDataList[i].p_assignment_req;
			break;
		}
	}

	if(i == JR_MAX_CONCURRENT_ASSIGN_PROCESSES)
	{
		XDEBUG_ASSERT_ZERO("job not found in current assignments");
		XERR_RAISE(stat, X_ERROR);
	}

	AssignDataList[i].p_assigned_job = XNULL;

	/* return value init */
	*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL;

	if(p_assignment_req)
	{
		/* find if active configuration is in the original requirement */
		for(config_idx = 0 ;
			config_idx < p_assignment_req->num_configs ; ++config_idx)
		{
			if(p_assignment_req->config_ids[config_idx] ==
				p_job->job_resources.active_config)
			{
				/* set return value */
				*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS;
				/* get current assignment and search for pending states */
				stat = JR_GetCurrentAssignment(p_job, &assignment);
				XERR_OK_AB(stat);
				/* loop for each resource in assignment,
				but stop if pending status was found*/
				for(res_idx = 0 ; res_idx < assignment.num_assignments &&
					*p_result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS ;	++res_idx)
				{
					p_resource = &(assignment.resource_assignments[res_idx]);
					/* loop for each use in resource,
					but stop if pending status was found*/
					for(use_idx = 0 ; use_idx < p_resource->num_uses &&
						*p_result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS ;	++use_idx)
					{
						p_use = &(p_resource->use_assignments[use_idx]);
						if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
						{
							*p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING;
						}
					}/* end loop for each use */
				}/* end loop for each resource */

				/* stop iterating result found */
				break;
			}
			else
			{
				XDEBUG_LOW_REPORT_2(0u, "config id = %d active config = %d", 
					p_assignment_req->config_ids[config_idx], 	p_job->job_resources.active_config);
			}
		}
	}/* endif valid requirement */
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "p_assignment_req is null");
	}

#if 0
	/* WORKAROUND - setting requirement of pending recording jobs to be empty */
	if(*p_result == E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING)
	{
		RCM_JOB_TYPE	type;
		XRCM_JOB_HANDLE	job_handle;

		stat = JOB_GetType(p_job, &type);
		XERR_OK_AB(stat);

		if(type = E_RCM_JOB_TYPE_RECORDING)
		{
			stat = JOB_GetHandle(p_job, &job_handle);
			XERR_OK_AB(stat);

			XDEBUG_LOW_REPORT_1(0u, "WORKAROUND setting empty req for pending 0x%x", job_handle);

			stat = JR_SetJobRequirementId(p_job, E_JR_REQUIREMENT_ID_EMPTY);
			XERR_OK_AB(stat);
		}
	}
#endif

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_1(0u, "result = %d", *p_result);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_RequirementChangeTakeEffect(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JR_RequirementChangeTakeEffect)

	XSTATUS	stat = X_OK;
	JR_REQUIREMENT_ID	new_id;

	XDEBUG_ASSERT(p_job);

	new_id = JR_GetJobRequirementID(p_job);

	XDEBUG_ASSERT(new_id != E_JR_REQUIREMENT_ID_UNDEF);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	if(p_job->job_resources.requirement_id != new_id)
	{
		XRCM_JOB_HANDLE		job_handle;

		stat = JOB_GetHandle(p_job, &job_handle);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_3(0u, "job 0x%x requirement change from %d to %d",
			job_handle, p_job->job_resources.requirement_id, new_id);
	}
#endif /* DEBUG */

	stat = JR_SetJobRequirementId(p_job, new_id);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetRequirementStatus(
	_in_	RCM_JOB					*p_job,
	_out_	JOB_REQUIREMENT_STATUS	*p_status)
{
	XDEBUG_DEFINE_FUNC(JR_GetRequirementStatus)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_status);

	/* default value */
	*p_status = E_JOB_REQUIREMENT_STATUS_VALID;

	if((p_job->job_resources.flags)& F_JR_FLAG_IN_RELESAE)
	{
		*p_status = E_JOB_REQUIREMENT_STATUS_RELEASING;
	}
	else if(p_job->job_resources.requirement_id == E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT)
	{
		*p_status = E_JOB_REQUIREMENT_STATUS_CURRENT;
	}
	else if(p_job->job_resources.requirement_id == E_JR_REQUIREMENT_ID_EMPTY)
	{
		*p_status = E_JOB_REQUIREMENT_STATUS_EMPTY;
	}

	return stat;
}

/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	XSTATUS JR_CleanConfigAssignment(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_config_assgn)
/*!<
  \Description: Cleans the given assignment, by putting init values
  where needed.
  \Parameters:
      \- p_config_assgn : the configuration assignment to clean.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(JR_CleanConfigAssignment)*/

	/* init of general fields */
	p_config_assgn->num_assignments = 0;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC	XSTATUS JR_CleanRequirement(
	_in_out_	JOB_REQUIREMENT	*p_requirement)
/*!<
  \Description: Cleans the given requirement, by putting init values
  where needed.
  \Parameters:
      \- p_requirement : the requirement to clean.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(JR_CleanRequirement) */

	/* Init requirement fields */
	p_requirement->num_configs = 0;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS JR_IsConfigRequirementMet(
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_asn_resources,
	_in_		JOB_CONFIGURATION_REQUIREMENT		*p_req_resources,
	_out_	XBOOL								*p_result)
/*!<
  \Description: finds if the given requirement is met by this assignment.
  Positive answer does not mean that all the resources are needed.
  \Parameters:
	  \- p_asn_resources	: the assignment.
	  \- p_req_resources		: the requirement.
	  \- p_result		: result.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JR_IsConfigRequirementMet)

	XSTATUS stat = X_OK;
	/* predicate for holding state checking */
	XBOOL	isDedicated;
	/* index of resource in requirement */
	int		req_res_idx;
	/* index of use in requirement */
	int		req_use_idx;
	/* convenient pointers */
	RCM_RESOURCE_USES_ASSIGNMENT *p_req_res;
	RCM_RESOURCE_USES_ASSIGNMENT *p_asn_res;
	RCM_USE_ASSIGNMENT			 *p_use;

	/* result positive init */
	*p_result = XTRUE;

	/* loop over all resourecs in requirement */
	for (req_res_idx = 0 ; req_res_idx <
		p_req_resources->resources.num_assignments ; req_res_idx++)
	{
		p_req_res = &p_req_resources->resources.resource_assignments[req_res_idx];
		/* find the resource in the assignment by its type, asn_res_idx
		is the index in the assignment */
		stat = RESOURCES_SET_FindResource(
			p_asn_resources,
			&(p_req_resources->resources.resource_assignments[req_res_idx].
				resource_identifier),
			&p_asn_res);
		XERR_OK_AB(stat);

		/* asn_res_idx will be negative if resource was not found */
		if (p_asn_res == XNULL )
		{
			*p_result = XFALSE;
			break;
		}
		/* if resource is found its uses are checked */
		else
		{
			/* inner loop over all uses in requirement */
			for (req_use_idx = 0 ; req_use_idx < p_req_res->num_uses ;
				++req_use_idx)
			{
				/* find current use in the resource assignment */
				stat = RESOURCE_FindUse(p_asn_res,
					p_req_res->use_assignments[req_use_idx].resource_use.use_type,
					&p_use);
				XERR_OK_AB(stat);

				if( p_use == XNULL )
				{
					*p_result = XFALSE;
					break;
				}
				/* check if the use in the assignment has proper value */
				else
				{
					stat = JR_IsDedicatedStatus(p_use->state, &isDedicated);
					XERR_OK_AB(stat);

					if(!isDedicated)
					{
						*p_result = XFALSE;
					}
				}
			}/* end loop for each use in resource */

			/* if last resource violated the requirement stop here */
			if(*p_result == XFALSE)
			{
				break;
			}
		}/* end if resource was found in assignment */
	}/* loop end for each resource in requirement */

	/* Debug output for the function results */
	XDEBUG_HIGH_REPORT_2(0u, "Config requirement id: %d was %s met\n",
		p_req_resources->config_id, ( (*p_result == XFALSE) ? "NOT" : "") );

	XDEBUG_EXIT_POINT;

	/* cleanup behavior is not defined */

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS JR_IsDedicatedStatus(
	_in_		int		status,
	_out_	XBOOL	*p_result)
/*!<
  \Description: tells whether this status is dedicated to this JR: pending or
  assigned.
  \Parameters:
	  \- status : the status to check.
	  \- p_result		: result.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(JR_IsDedicatedStatus) */

	*p_result = XFALSE;

	if ((status == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) ||
		(status == E_RCM_USE_ASSIGNMENT_STATE_PENDING) )
	{
		*p_result = XTRUE;
	}

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS JR_SelectActiveConfig(
	_in_out_	RCM_JOB								*p_job,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
	_in_		JR_REQUIREMENT_ID					req_id)
/*!<
	\Description: Sets the active configuration of the job. The chosen 
	configuration is the first which is satisfied by the assignment. If non of
	the configurations is satisfied or requirement is empty the active 
	configuration is set to UNDEF.
	\Parameters:
		\- p_job :
		\- p_assignment	: overrides the job's assignment if not XNULL.
		\- req_id: overrides the job's requirement id if not UNDEF.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JR_SelectActiveConfig)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_assignment;
	
	/* Variables for iterating configs in requirement */
	JOB_CONFIGURATION_REQUIREMENT	*p_conf_req;
	JOB_REQUIREMENT_TEMPLATE		*p_req_template;
	int								config_idx;
	
	/* Indicator if configuration is met by assignment */
	XBOOL							is_config_met;

	/* Init for no active configuration */
	p_job->job_resources.active_config = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;

	if(req_id == E_JR_REQUIREMENT_ID_UNDEF)
	{
		req_id = p_job->job_resources.requirement_id;
	}

	XDEBUG_ASSERT(req_id > E_JR_REQUIREMENT_ID_UNDEF);

	if(p_assignment == XNULL)
	{
		stat = JOB_GetCurrentAssignment(p_job, &current_assignment);
		XERR_OK_AB(stat);

		p_assignment = &current_assignment;
	}

	switch(req_id)
	{
	case E_JR_REQUIREMENT_ID_EMPTY:
		p_job->job_resources.active_config = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;
		break;

	case E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT:
		p_job->job_resources.active_config = E_JR_CONFIG_REQUIREMENT_ID_CURRENT_ASSIGNMENT;
		break;

	default:
		/* Get current requirement */
		stat = JR_Private_GetRequirementTemplate(req_id, &p_req_template);
		XERR_OK_AB(stat);

	for(config_idx = 0 ; config_idx < p_req_template->num_configs ;
		config_idx++)
	{
		/* point p_conf_req to the current config */
		stat = JR_Private_GetConfigTemplate(
			p_req_template->config_ids[config_idx], &p_conf_req);
			XERR_OK_AB(stat);

		/* check if this configuration requirement is met */
		stat = JR_IsConfigRequirementMet(p_assignment, p_conf_req,
			&is_config_met);
			XERR_OK_AB(stat);

		/* If result is true then this will be active config */
		if (is_config_met == XTRUE)
		{
				p_job->job_resources.active_config = 
					p_req_template->config_ids[config_idx];
			break;
		}
	} /* end for each config in requirement */

		break;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_job->job_resources.active_config = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;
	}

	XDEBUG_LOW_REPORT_2(0u, "Configuration %d was selected for req_id %d", 
		p_job->job_resources.active_config, req_id);

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS TemplateToRequirement(
	_in_	JOB_REQUIREMENT_TEMPLATE			*p_template,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
	_out_	JOB_REQUIREMENT						*p_requirement)
/*!<
	\Description: generate from the given template and assignment the
	requirement of the job. For each use in the template if the assignment
	includes it in dedicated or required mode the requirement will conrtain
	the specific instance.

	ASSUMPTION: p_requirement already clean.

	\Parameters:
		\- p_template		:
		\- p_assignment		:
		\- p_requirement	:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(TemplateToRequirement)

	XSTATUS stat = X_OK;
	/* resources references */
	JOB_CONFIGURATION_REQUIREMENT		*p_config_template;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_requirement_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_assignment_res;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_requirement_res;
	/* uses references */
	RCM_USE_ASSIGNMENT	*p_assignment_use;
	RCM_USE_ASSIGNMENT	*p_requirement_use;
	/* indices */
	int config_idx;
	int res_idx;
	int use_idx;
	/* dedicated status flag */
	XBOOL is_dedicated;

	/* loop for each config in template */
	for(config_idx = 0 ; config_idx < p_template->num_configs ; ++config_idx)
	{
		stat = JR_Private_GetConfigTemplate(
			p_template->config_ids[config_idx], &p_config_template);
		XERR_OK_AB(stat);

		++(p_requirement->num_configs);
		p_requirement->configs[config_idx] = *p_config_template;

		p_requirement_set = &p_requirement->configs[config_idx].resources;

		/* loop for each resource in configuration */
		for(res_idx = 0 ; res_idx < p_requirement_set->num_assignments ; ++res_idx)
		{
			p_requirement_res = &p_requirement_set->resource_assignments[res_idx];

			/* find resource in assignment */
			stat = RESOURCES_SET_FindResource(p_assignment,
				&p_requirement_res->resource_identifier, &p_assignment_res);
			XERR_OK_AB(stat);

			if(!p_assignment_res)
			{
				/* if no such resource in assignment skip to next */
				continue;
			}

			/* loop for each use in resource */
			for(use_idx = 0 ; use_idx < p_requirement_res->num_uses ; ++use_idx)
			{
				p_requirement_use = &p_requirement_res->use_assignments[use_idx];

				/* find use in assignment */
				stat = RESOURCE_FindUse(p_assignment_res,
					p_requirement_use->resource_use.use_type, &p_assignment_use);
				XERR_OK_AB(stat);

				if(p_assignment_use)
				{
					/* if use was found in assignment */
					stat = JR_IsDedicatedStatus(
						p_assignment_use->state, &is_dedicated);
					XERR_OK_AB(stat);

					/* set specific instnace if dedicated or required */
					if(is_dedicated == XTRUE ||
						p_assignment_use->state == E_INTERNAL_RESOURCE_USE_STATE_REQUIRED)
					{
						p_requirement_use->resource_use = p_assignment_use->resource_use;
						p_requirement_res->resource_identifier = p_assignment_res->resource_identifier;
					}
				}/* endif use found in assigned resource */
			}/* end loop for each use in required resource */
		}/* end loop for each resource in configuration */
	}/* end loop for each configuration in template */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_requirement->num_configs = 0;
	}

	return stat;
}

/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS GetCurrentAssignedRequirement(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
	_out_	JOB_REQUIREMENT						*p_requiremnt)
/*!<
	\Description: Generate the requirement of a job which requires the
	current assigned resources standard requirement.

	ASSUMPTION: p_requirement already clean.

	\Parameters:
	\- p_assignment		:
	\- p_requirement	:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(GetCurrentAssignedRequirement)

	XSTATUS stat = X_OK;
	XSTATUS								res_itr_stat = X_ERROR;
	XSTATUS								use_itr_stat = X_ERROR;

	/* references */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_res;
	/* uses references */
	RCM_USE_ASSIGNMENT	*p_use;

	/* dedicated status flag */
	XBOOL is_dedicated;

	RESOURCES_ITERATOR				res_itr;
	USES_ITERATOR					use_itr;

	/* fields init */
	p_requiremnt->num_configs = 0;

	/* copy the assignment to the requirement */
	p_requiremnt->configs[0].resources = *p_assignment;

	/* remove from requirement resources not in dedicated modes */
	p_set = &p_requiremnt->configs[0].resources;

	/* loop for each resource in set. since the resource may be removed
	the pointing of p_res is set on each iteration */
	res_itr_stat = RESOURCES_SET_GetResourcesIterator(p_set, &res_itr);
	XERR_OK_AB(res_itr_stat);

	while ( (p_res = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		/* loop for each use in resource since the use may be removed
		the pointing of p_use is set on each iteration */
		use_itr_stat = RESOURCE_GetUsesIterator(p_res, &use_itr);
		XERR_OK_AB(use_itr_stat);

		while ( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			use_itr_stat = JR_IsDedicatedStatus(p_use->state, &is_dedicated);
			XERR_OK_AB(use_itr_stat);

			if(is_dedicated == XFALSE)
			{
				stat = RESOURCE_RemoveUse(p_res, p_use);
				XERR_OK_AB(stat);
			}
		}

		/* check if resource still has any uses */
		if(p_res->num_uses == 0)
		{
			/* remove use from set */
			stat = RESOURCES_SET_RemoveResource(p_set, p_res);
			XERR_OK_AB(stat);
		}

		if( use_itr_stat == X_OK )
		{
			USES_ITERATOR_Close(use_itr);
		}
	}

	if(p_set->num_assignments > 0)
	{
		p_requiremnt->num_configs = 1;
		p_requiremnt->configs[0].config_id =
			E_JR_CONFIG_REQUIREMENT_ID_CURRENT_ASSIGNMENT;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_requiremnt->num_configs = 0;
	}

	if( res_itr_stat == X_OK )
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XBOOL JR_IsInReleasingSession(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment)
/*!<
	\Description: Tells whether the given represents a job in releasing
	session.
		\- p_assignment:
	\Returns: XTRUE or X_ERROR.
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(JR_IsInReleasingSession) */

	/* browsing variables */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	int	res_idx;
	int use_idx;

	for(res_idx = 0 ; res_idx < p_assignment->num_assignments ; ++res_idx)
	{
		p_resource = &p_assignment->resource_assignments[res_idx];

		for(use_idx = 0 ; use_idx < p_resource->num_uses ; ++use_idx)
		{
			if(p_resource->use_assignments[use_idx].state ==
				E_RCM_USE_ASSIGNMENT_STATE_RELEASING)
			{
				return XTRUE;
			}
		}
	}

	return XFALSE;
}

/*===========================================================================*/
PRVFUNC JR_REQUIREMENT_ID JR_GetJobRequirementID(_in_ RCM_JOB *p_job)
/*!<
	\Description: Extracts the job's requirement ID from job's virtual
	function.
	\- p_assignment:
	\Returns: Requirement ID or E_JR_REQUIREMENT_ID_UNDEF on error.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JR_GetJobRequirementID)

	XSTATUS				stat = X_OK;
	JR_REQUIREMENT_ID	req_id = E_JR_REQUIREMENT_ID_UNDEF;

	XDEBUG_ASSERT(p_job);

	/* Get the ID of current requirement */
	if(!p_job->p_factory->jobInterfaceVT.getRequirementID)
	{
		XDEBUG_ASSERT_ZERO("getRequirementID method not defined");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = p_job->p_factory->jobInterfaceVT.getRequirementID(p_job, &req_id);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		req_id = E_JR_REQUIREMENT_ID_UNDEF;
	}

	return req_id;
}

/*===========================================================================*/
PRVFUNC XSTATUS JR_HandleUnneededResources(_in_ XMSG *p_msg)
{
	XDEBUG_DEFINE_FUNC(JR_HandleUnneededResources)

	XSTATUS	stat = X_OK;
	int		i;
	RCM_JOB	*p_job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	unneeded_resources;
	RCM_USE_ASSIGNMENT_STATE	use_state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;

	if(p_msg->type != E_RCM_NOTIFY_INTERNAL_HANDLE_UNNEEDED_RESOURCES)
	{
		return X_OK;
	}

	for(i = 0 ; i < JobsWithUnneededResourcesSize ; ++i)
	{
		stat = JOBS_GetJobByHandle(JobsWithUnneededResources[i], &p_job);
		if(stat != X_OK)
		{
			stat = X_OK;

			XDEBUG_LOW_REPORT_1(0u, "Releasing of resources for 0x%x is skipped, job is dead", 
				JobsWithUnneededResources[i]);

			continue;
		}
		else
		{
			stat = JOB_GetUnnecessaryResources(p_job, &unneeded_resources);
			XERR_OK_AB(stat);

			stat = RESOURCES_SET_LeaveUsesInStates(&unneeded_resources,
				&use_state, 1/* num of uses */);
			XERR_OK_AB(stat);

			if(unneeded_resources.num_assignments > 0)
			{
				XDEBUG_LOW_REPORT_1(0u, "releasing unneeded resources for 0x%x", 
					JobsWithUnneededResources[i]);

				stat = RCM_ResourcesReleased(JobsWithUnneededResources[i], &unneeded_resources);
				XERR_OK_AB(stat);
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u, "Job 0x%x without pending uses", JobsWithUnneededResources[i]);
			}
		}
	}

	XDEBUG_EXIT_POINT;

	JobsWithUnneededResourcesSize = 0;

	return stat;
}
