/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of assigner.h
  Each resource-type has a factory that creates and holds all the resource's 
  instances. The Assigner has pointers to all of the factories and use them to 
  manage the resources.
  delete this later
  Assign Algorithm: After assign request has been made the rm does the 
  following steps:

	1.If not : Pre-Assign-Hook : Ask the AP (assignment_policy) if execution of
	this job will not violate any policy rule.
	if it is violate some rule - the AP fills the conflict_info and returns
	conflict. Otherwise continue to 2.

	2.Get resources-requirement from JOB. 
	If the requirement includes at least one resource - continue to 3,
	else return.

	3.For each configuration in resources-requirement 
		For each resource-type in configuration
			Get all avialable instances.
			If all instances of current resource can't be assigned
				conf_info is updated.
				check next resource-type.

	4.HOOK 1 : After all possible instances were gathered, The AP filters and
	sorts all the available instances and passes on a filtered set of
	instances. E.g LIVE job that need tuner, and there are 2 tuners in the 
	system (T1,T2).The algorithm found that T1 is free and T2 can share with
	the job. After the filtering only the sharing tuner will be considered 
	as possible. This filtering may be change per project.

	5.After filtering the instances of all resources-types, the num_conflicted_resourceser
	calculates all possible implementation of the configuration. 
	E.g. A configuration for Tuner and Disk, the system has 2 tuners (T1,T2) and
	1 disk (D1), all resources are free. All possible implementations are T1+D1
	and T2+D1.

	6.HOOK 2 : All possible configuration's implementations are sent to JOB.
	JOB can filter out some of the possible implementations.

	7.HOOK 3 : Job can decide whether the current configuration satisfy and the
	num_conflicted_resourcesment search can be stopped.

	8.HOOK 4 : The final resolution of which configuration's implementation 
	will be assigned is made by calling AP.

	9.If an assignment was found, the assigner notify JOB about the new assign,
	Otherwise the Assigner notify its caller that a conflict exist(the 
	resource-requirement can not be satisfied) and it return information about
	the conflict.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "rcm_common.h"
#include "rcm_proj_defs.h"
#include "rm_common.h"
#include "assigner.h"
#include "resource_factory.h"
#include "resource_instance.h"
#include "assignment_policy.h"
#include "jobs_api.h"
#include "job.h"
#include "job_resources.h"
#include "contexts_manager.h"
#include "views_manager.h"
#include "observed_container.h"
#include "resource_uses.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "disk_resource_instance.h"
#include "disk_resource_factory.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("assigner.c", RCM)

/*This struct make the link between factory type and the factory itself.
for each factory which was added to the ASSIGNER using the
ASSIGNER_AddResourceFactory function a new FACTORY_POINTER is created with the
appropriate data*/
typedef struct _FACTORY_POINTER
{
	RCM_RESOURCE_TYPE		type;
	RESOURCE_FACTORY		*factory;
}FACTORY_POINTER;
/* Holds an array of pointers to pre assign hooks, and the actual number of
pre assign hooks. */
typedef struct _ASSIGNER_PRE_ASSIGN_HOOKS
{
	AP_PRE_ASSIGN_HOOK			*p_hooks;
	int							num_hooks;
}ASSIGNER_PRE_ASSIGN_HOOKS;

/* Holds an array of pointers to post assign hooks, and the actual number of
post assign hooks. */
typedef struct _ASSIGNER_POST_ASSIGN_HOOKS
{
	AP_POST_ASSIGN_HOOK			*p_hooks;
	int							num_hooks;
}ASSIGNER_POST_ASSIGN_HOOKS;
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* This array is the factory table. Whenever the ASSIGNER needs to call one of
its factories E.g. Tuner factory, the ASSIGNER will go over this array, finds
the cell that has type == TUNER and the *factory in this cell points to the
desired Tuner factory.
The assumption is that for each resource type there is a factory,
so maximum-resources_type == maximum_factories  */
static FACTORY_POINTER	ASSIGNER_FactoryTable[MAX_RESOURCE_TYPES];

/* This index tells the assigner how much factories it has. */
static int					ASSIGNER_FactoryIndex = 0;
/*Pointer to pre assign hooks functions. */
static		ASSIGNER_PRE_ASSIGN_HOOKS	ASSIGNER_PreAssignHook;

/* Stores the post assign hooks functions. */
static		ASSIGNER_POST_ASSIGN_HOOKS	ASSIGNER_PostAssignHook;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS	GetSpecificFactory(
				_in_	RCM_RESOURCE_TYPE					type,
				_out_	RESOURCE_FACTORY					**factory);

PRVFUNC XSTATUS GetNextCombination(
		_in_		int									series_size,
		_in_		int									series[],
		_in_out_	int									combination[],
		_out_		int									*is_last);

PRVFUNC XSTATUS CalculateAllPossibleAssignmentsToConfiguration(
_in_    RM_RESOURCE_ASSIGNMENT_SET               *possible_res_assignment,
_in_	int									     num_resource_types,
_in_	JR_CONFIG_REQUIREMENT_ID					     config_id,
_out_   RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT *p_assignments_to_inspect,
_out_	int										 *p_assignment_added);

PRVFUNC XSTATUS AssignConfiguration(
				_in_	RCM_JOB							*p_job,
				_in_	JR_CONFIG_REQUIREMENT_ID				config_id,
                _in_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment);

/*===========================================================================*/
PRVFUNC XSTATUS HandlePendingOnResourcesUses(void);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XBOOL PendingJobsFilter(
    _in_    OBC_OBJECT              obj,
	_in_	void								*p_data,
    _in_    void                    *p_resources);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CheckIfAllResourcesAreAssigned(
                _in_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment,
				_out_	XBOOL							*p_are_all_met);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS DegradeFromAssignedToPending (	_in_	RCM_JOB *p_job,
												_in_out_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment);
/*===========================================================================*/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC	XSTATUS ASSIGNER_Init(void)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_Init)
	
	XSTATUS			stat;
	ASSIGNER_FactoryIndex = 0;
	stat = AP_GetPreAssignHooks( 
					&(ASSIGNER_PreAssignHook.p_hooks), 
					&(ASSIGNER_PreAssignHook.num_hooks) );
	XERR_AB(stat==X_OK);
	
	stat = AP_GetPostAssignHooks( 
					&(ASSIGNER_PostAssignHook.p_hooks), 
					&(ASSIGNER_PostAssignHook.num_hooks) );
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}
	

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_AssignResources(
			_in_	XRCM_JOB_HANDLE		job_handle,
			_in_	XBOOL				query_only,
			_out_	XBOOL				*p_are_all_assigned,
			_out_	RM_CONFLICT_INFO	*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_AssignResources)
	
	XSTATUS				stat = X_OK;

    XBOOL   want_to_stop = XFALSE;   /* no need to check more configuration */
    XBOOL   is_violated = XFALSE;  /* job excucation violates a policy rule */
    XBOOL   configuration_failed = XFALSE; /* configuration can't be assign */

	JR_CONFIG_REQUIREMENT_ID	chosen_config_id;
	JR_CONFIG_REQUIREMENT_ID	current_config_id;
    int     rule_index;
    int     conf_index = 0;
    int     current_config;           /* loop index over the configurations */
    int     current_resource;         /* index in loop over the resources.*/
    int     assignments_added;        /* how many assignment options were added
                                       * to current configuration */
    int     num_assignemtns_after_filtering; /* how many assignments remained */

    RCM_JOB                         *p_job;
	RCM_RESOURCE_USES_ASSIGNMENT               *p_resource_request;
	RESOURCE_FACTORY						*p_factory = 0;
	RM_RESOURCE_CONFIGURATION_CONFLICT_INFO *p_conf_config;
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
    XBOOL   IsOnDefault = XFALSE;
#endif
    /*-------------------------------------------------------------------------------*/
    /* section of local variables which are defined as static to reduce stack usage  */
    /*-------------------------------------------------------------------------------*/
    /*  whether each configuration is  satisfed by the assigner or not.*/
    static RM_CONFIG_STAT     configuration_satisfied[MAX_CONFIGS_IN_JOB_REQUEST];

    /* The requirement for resources that job has.*/
    static JOB_REQUIREMENT    job_resources_requirement;

    /* Holds all the avialable resource instances for one configuration.*/
    static RM_RESOURCE_ASSIGNMENT_SET possible_resource_assignment[MAX_RESOURCE_TYPES];

    /* Holds all the required configurations for job.
	For each configuration, holds the possible assignment of resources.
	Because the size of this variable may large, it is declared as static
	to avoid stack overflow. */
    static RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT  config_assignment_to_inspect;

	/*The configuration-assignment that will be assign	*/
    static RM_CONFIGURATION_ASSIGNMENT             final_assignment;
    /*-------------------------------------------------------------------------------*/

	ENTER_NON_ENTRANT;

    XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : job_handle = 0x%x", job_handle);

	XDEBUG_LOW_REPORT_1(0u,"[ENTER], job_handle = 0x%x\n", job_handle);

	XDEBUG_ASSERT(p_conf_info);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
    if(RCM_CONTEXT_IsRCMOnDefaultContext()==XTRUE)
    {
        XDEBUG_LOW_REPORT_0 (0u, "Called for default context");
        IsOnDefault = XTRUE;
    }
#endif    
	/* return value init */
	p_conf_info->type = E_RM_CONF_INFO_TYPE_UNDEF;
	*p_are_all_assigned = XFALSE;

	/*Get the Job object by its job_handle	*/
	stat = JOBS_GetJobByHandle(job_handle , &p_job);
	XERR_AB(stat==X_OK);
	
	for ( rule_index = 0; rule_index < ASSIGNER_PreAssignHook.num_hooks; 
		++ rule_index )
	{
		XDEBUG_ASSERT(conf_index < MAX_PRE_ASSIGN_HOOKS);

		stat = ASSIGNER_PreAssignHook.p_hooks[rule_index](
			job_handle, &is_violated, 
			&(p_conf_info->info.violated_set.violated_rules[conf_index]));
		XERR_AB(stat==X_OK);

		if ( is_violated == XTRUE ) 
		{
			XDEBUG_LOW_REPORT_2(0u,"Assign for job 0x%x Violated rule ID %d\n",
				job_handle, p_conf_info->info.violated_set.
				violated_rules[conf_index].rule_id);
			++conf_index;
		}
	}

	/* Policy rule has been violated */
	if ( conf_index > 0 )
	{
		p_conf_info->type = E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES;
		p_conf_info->info.violated_set.num_violated_rules = conf_index;

		EXIT_NON_ENTRANT;

		XDEBUG_LOW_REPORT_1(0u,"[EXIT], status %d\n", stat);

		return X_OK;
	}

	/* init of conflict info */
	p_conf_info->type = E_RM_CONF_INFO_TYPE_UNDEF;
	p_conf_info->info.conf_configs.num_of_configs = 0;

	/*Get the requirement of the job.*/
	stat = JOB_GetRequirement(p_job, &job_resources_requirement);
	XERR_AB(stat==X_OK);

	MIL_LOG_1(stat,RESOURCES_REQUIREMENT_ID__REQUIREMENT_ID_d,
		job_resources_requirement.configs[0].config_id);


	if ( job_resources_requirement.num_configs == 0 )
	{	
		XDEBUG_LOW_REPORT_1(0u,"job [0x%x] without requirement\n", job_handle);

		EXIT_NON_ENTRANT;

		/* Empty requirement - considered as true */
		*p_are_all_assigned = XTRUE;

		return X_OK;
	}	
	
	config_assignment_to_inspect.num_of_configs = 0;
	
	/* loop over all the configurations */
	for ( current_config = 0; 
		current_config < job_resources_requirement.num_configs;
		++current_config)
	{
		/* Make sure that loop will not exceed its expected num of iterations. */
		XDEBUG_ASSERT( job_resources_requirement.num_configs <= MAX_CONFIGS_IN_JOB_REQUEST );

		XDEBUG_LOW_REPORT_2(0u,"job [0x%x] trying config id [%d]\n",
				job_handle, 
				job_resources_requirement.configs[current_config].config_id);


		/* Initialize variables related to this scope. */
		configuration_failed = XFALSE;
		current_config_id = 
			job_resources_requirement.configs[current_config].config_id;

		/* init of p_conf_config to XNULL, it becomes valuable within the
		resources iteration, when a unavailable resource is found */
		p_conf_config = XNULL;

		/* loop over the resources types in the current configuration */
		for ( current_resource = 0 ;
					current_resource <
			job_resources_requirement.configs[current_config].
				resources.num_assignments ;
					++current_resource)
		{
			/* Make sure that loop will not exceed its expected num of iterations. */
			XDEBUG_ASSERT(current_resource < RCM_MAX_RESOURCES_IN_SET);
				
			/* for convenience */
			p_resource_request = &(job_resources_requirement.
				configs[current_config].resources.
				resource_assignments[current_resource]);

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT   
            /* Ignode preassigned specific instance value if it is direct request from PVR use cases */
            if(IsOnDefault==XTRUE)
            {
                p_resource_request->resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
            }
#endif
			/*Get the specific factory using the type of current resource*/
			stat = GetSpecificFactory(
				p_resource_request->resource_identifier.resource_type,
						&p_factory);
			XERR_AB(stat==X_OK);
			
			/*Get the available instances of the current resource type */
			stat = RF_GetAvailableInstances(p_factory, job_handle,
				p_resource_request, &possible_resource_assignment[current_resource]);
			XERR_AB(stat==X_OK);

			if ( possible_resource_assignment[current_resource].num_resources > 0 )
			{
				/*HOOK 1 : Sort and filter the available instances according to
				policy priority. */
				stat = AP_FilterAndSortInstances( 
					job_handle, p_resource_request, &possible_resource_assignment[current_resource]);
				XERR_AB(stat==X_OK);
			}

			/*if no instance can be assigned then the whole configuration is
			failed and conf_info is updated.*/
			if ( possible_resource_assignment[current_resource].num_resources == 0 )
			{
				configuration_failed = XTRUE;
				p_conf_info->type = E_RM_CONF_INFO_TYPE_NO_RESOURCES;

				/* if p_conf_config is not defined yet, set a new place
				in the return value */
				if(!p_conf_config)
				{
					XDEBUG_ASSERT(
						p_conf_info->info.conf_configs.num_of_configs <
						MAX_CONFIGS_IN_JOB_REQUEST);
					
					p_conf_config = &p_conf_info->info.conf_configs.
						configurations[p_conf_info->info.conf_configs.
						num_of_configs];

					p_conf_config->list_size = 0;
					p_conf_config->config_id = job_resources_requirement.
						configs[current_config].config_id;

					++(p_conf_info->info.conf_configs.num_of_configs);
				}

				/* add the current resource to the list */
				XDEBUG_ASSERT(
					p_conf_config->list_size < MAX_RESOURCE_TYPES);

				p_conf_config->resources_list[p_conf_config->list_size] =
					p_resource_request->resource_identifier.resource_type;

				++(p_conf_config->list_size) ;
			}
		}/* end of loop over each resource in current configuration.*/

		XDEBUG_LOW_REPORT_2(0u,"job [0x%x] config allocation result [%s]\n",
				job_handle, 
				(configuration_failed) ? "FAIL" : "SUCCESS" );

		/* If there is a conflict go to the next configuration. */
		if ( configuration_failed == XTRUE )
		{
			continue;
		}

		/* Calculates cartesian product of all possible assignments (with
		the avialable instnaces) to implement the configuration request.*/
			stat = CalculateAllPossibleAssignmentsToConfiguration(
				possible_resource_assignment,
			job_resources_requirement.configs[current_config].resources.num_assignments,
					current_config_id,
				&config_assignment_to_inspect,
				&assignments_added);
				XERR_AB(stat==X_OK);

			/*HOOK 2:The Job can filters out some of the possible 
			assignments from its reasons. The job can also sort the instances 
			upon some priority it has. */
			stat = JOB_FilterSortConfigAssignment(p_job,
				&(job_resources_requirement.configs[current_config]),
				assignments_added,
				&(config_assignment_to_inspect.configuration[config_assignment_to_inspect.num_of_configs - assignments_added]),
				&num_assignemtns_after_filtering);
		XERR_AB(stat==X_OK);

			/*Update the total number of assignments over all the configurations
		After the JOB filtering some of the assignment may be filterd out, so 
			the total assignments decreased*/
			config_assignment_to_inspect.num_of_configs -=
				(assignments_added - num_assignemtns_after_filtering);

		configuration_satisfied[current_config].config_id = current_config_id;
			configuration_satisfied[current_config].is_satisfy = 
				CAST2BOOL(num_assignemtns_after_filtering != 0);

			/* HOOK 3 */
			/*Job gets list of the configuration which were checked until now.
			Job can decide whether to stop checking for other configurations or
			not. Stopping the search means the job wants to use one of the
			configuration that has been satisfied till now.	*/
		stat = JOB_StopCheckingConfiguration(p_job, configuration_satisfied,
				&want_to_stop);
		XERR_AB(stat==X_OK);
			if ( want_to_stop == XTRUE )
			{
				break;
			}
	}/*end of loop all configurations */
	
	/*HOOK 4 : After all the configuration has been checked (some of them may
	satisfied and some may not), the AP has to decides which assignment will be
	given to the job.*/
	stat= AP_FindBestSolution(&config_assignment_to_inspect, 
		&chosen_config_id, &final_assignment);
	XERR_OK_AB(stat);

	/* If there is assignment to give for the job */
	if ( final_assignment.num_resources > 0 ) 
	{
		/* check post assignment hooks */
		for ( rule_index = 0; rule_index < ASSIGNER_PostAssignHook.num_hooks; 
			++ rule_index )
		{
			XDEBUG_ASSERT(conf_index < MAX_POST_ASSIGN_HOOKS);

			stat = ASSIGNER_PostAssignHook.p_hooks[rule_index](
				job_handle, &final_assignment, &is_violated);
			XERR_AB(stat == X_OK);

			/* If a post assign hook has been violated, so no need to continue with the 
			next ones, since the action will be in all cases to degrade the job */
			if ( is_violated == XTRUE ) 
			{
				XDEBUG_LOW_REPORT_2(0u,"Assign for job 0x%x Violated post rule ID %d\n",
					job_handle, rule_index);

				/* degrade the assignement of the new job */
				stat = DegradeFromAssignedToPending(p_job, &final_assignment);
				XERR_AB(stat == X_OK);

				break;
			}
		}

		stat = CheckIfAllResourcesAreAssigned(&final_assignment,
			p_are_all_assigned);
		XERR_OK_AB(stat);

		if (query_only == XFALSE)
		{
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
            /* Clear the previously assigned resource config if any in case of request from XPVR use case directly */
            if(IsOnDefault)
            {
                JR_CleanAssignment(p_job);
            }
#endif            
			stat = AssignConfiguration(p_job, chosen_config_id,	&final_assignment);
			XERR_OK_AB(stat);
		}

		/* Zero conflict info */
		p_conf_info->type = E_RM_CONF_INFO_TYPE_UNDEF;
	}/*final_assignment.num_resources  > 0 .*/
	
	/*No configuration was satisfied */
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"No configuration was satisfied for job 0x%x out of %d configurations\n",
			job_handle, job_resources_requirement.num_configs);
		XDEBUG_ASSERT(p_conf_info->type == E_RM_CONF_INFO_TYPE_NO_RESOURCES);
	}

	XDEBUG_EXIT_POINT;

	EXIT_NON_ENTRANT;

	XDEBUG_LOW_REPORT_1(0u,"[EXIT], status %d\n", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_ReleaseResources(
		_in_	XRCM_JOB_HANDLE						 job_handle,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_to_release)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_ReleaseResources)

	XSTATUS						stat = X_OK;
	int			res_idx;
	int			use_idx;
	RCM_JOB					*p_job;
	/* Variables to iterate the released resources */
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	
	XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : job_handle = %d,\n",	job_handle);

	XDEBUG_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_resources_to_release);

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_AB(stat==X_OK);

	/* Start releasing session with job. */
	stat = JOB_BeginAssignmentUpdate(p_job);
	XERR_AB(stat==X_OK);

    /* In the new assignment the status of the open-credit and fixed of the
       instance is NONE.
	In each iteration one JOB_RESOURCE_ASSIGNMENT is built and JOB
	is notified that this instance is now in status NONE,
	which means that it is no longer assign to the job*/
	for ( res_idx= 0 ; res_idx < p_resources_to_release->num_assignments ; 
		++res_idx)
	{
		/* p_resource points to the next resource assignment */
        p_resource = &(p_resources_to_release->resource_assignments[res_idx]);

		/* set the status of uses to NONE for all given uses for this 
		resource */
		for(use_idx = 0 ; use_idx < p_resource->num_uses ; ++use_idx)
		{
			p_resource->use_assignments[use_idx].state = 
				E_INTERNAL_RESOURCE_USE_STATE_NONE;
	
			MIL_LOG_4(stat,RESOURCE_IS_RELEASED__JOB_x_RESOURCE_TYPE_d_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_d,
				job_handle, 
				p_resource->resource_identifier.resource_type,
				p_resource->resource_identifier.instance_id,
				p_resource->use_assignments[use_idx].resource_use.use_type);

		}

		stat = JOB_SetResourceAssignment(p_job, p_resource);
		XERR_AB(stat==X_OK);
		
	}/*loop over all released resources. */

	/*End the release session with job*/
	stat = JOB_EndAssignmentUpdate(p_job);
	XERR_AB(stat==X_OK);

	/* Get pending and waiting jobs for released resources.
	Should be called only after JOB_EndAssignmentUpdate in order to 
	refer to a consistent system resource assignment state */

	/* handle all jobs pending on released resources */
	stat = HandlePendingOnResourcesUses();
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_UpdateResource(
			_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
	_out_	RM_CONFLICT_INFO			*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_UpdateResource)

	XSTATUS				stat = X_OK;
	RESOURCE_FACTORY	*p_factory;

	XDEBUG_ASSERT(p_update_info);
	XDEBUG_ASSERT(p_conf_info);

	XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : resource-type = %d,\n",
		p_update_info->resource_identifier.resource_type);

	/* return value init */
	p_conf_info->type = E_RM_CONF_INFO_TYPE_RESOURCE_UPDATE;
	p_conf_info->info.conflicted_uses.num_uses = 0;

	/* Gets the specific factory inorder to update one of its resources. */
	stat = GetSpecificFactory(
		p_update_info->resource_identifier.resource_type, &p_factory);
	XERR_AB(stat==X_OK);
	/* Call the update function of the appropriate factory. */
	stat = p_factory->updateResourceInstance(
		p_update_info, &p_conf_info->info.conflicted_uses);
	XERR_AB(stat==X_OK);
	
	if(p_conf_info->info.conflicted_uses.num_uses == 0)
	{
		p_conf_info->type = E_RM_CONF_INFO_TYPE_UNDEF;
	}
	
	XDEBUG_HIGH_REPORT_1(0u, "update result %s conflict", 
		((p_conf_info->type == E_RM_CONF_INFO_TYPE_UNDEF)?"NO" : ""));

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_AddResourceFactory(
					_in_	RESOURCE_FACTORY				*p_factory)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_AddResourceFactory)
	
	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : factory-type = %d,\n", p_factory->type);
	/* There is no more place in the factories array	*/
	if ( ASSIGNER_FactoryIndex == MAX_RESOURCE_TYPES )
	{
		XDEBUG_ASSERT_ZERO("Can't add another factory\n");
		XERR_RAISE(stat, X_ERROR);
	}
	else
	{
		ASSIGNER_FactoryTable[ASSIGNER_FactoryIndex].factory = p_factory;
		ASSIGNER_FactoryTable[ASSIGNER_FactoryIndex].type = p_factory->type;
		++ASSIGNER_FactoryIndex;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_AddResourceInstance (
							  _in_ RCM_RESOURCE_USES_ASSIGNMENT *p_resource)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_AddResourceInstance)

	XSTATUS				stat = X_OK;
	RESOURCE_FACTORY	*factory;

	XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : resource-type = %d,\n",
		p_resource->resource_identifier.resource_type);

	stat = GetSpecificFactory(
		p_resource->resource_identifier.resource_type, &factory);
	XERR_AB(stat==X_OK);
	/*if there is no place to add another instance, the returned stat != X_OK*/
	stat = factory->addInstance(p_resource);
	XERR_AB(stat==X_OK);
	
	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_GetResourceInfo (
					_in_		RCM_RESOURCE_TYPE			resource_type,
					_in_		RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_		RCM_HOST_ID					host_id,
					_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_GetResourceInfo)

	XSTATUS				stat = X_OK;
	RESOURCE_FACTORY	*p_factory;
	RESOURCE_INSTANCE	*p_resource;

	XDEBUG_HIGH_REPORT_2(0u, "_in_ parameters : resource-type = %d, instance-id = %d\n",
		resource_type, instance_id);
	/*Get the factory which is related to the required instance. */
	stat = GetSpecificFactory(resource_type, &p_factory);XERR_AB(stat==X_OK);
	/*get the instnace from its factory */
	stat = p_factory->getResourceInstance(instance_id, host_id, &p_resource);
	XERR_AB(stat==X_OK);
	/*Get the required information from the instance */
	stat = p_resource->getResourceInfo(p_resource, p_resource_query);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS ASSIGNER_GetDiskQuotaPartId(
	_in_		RCM_RESOURCE_INSTANCE_ID		diskInstanceId,
	_out_		XQUOTA_PART_HANDLE				*p_xquotaPartId)
{
	XDEBUG_DEFINE_FUNC(ASSIGNER_GetDiskQuotaPartId)

	XSTATUS				stat = X_OK;

	XDEBUG_HIGH_REPORT_1(0u, "_in_ parameters : disk-instance-id = 0x%x\n", diskInstanceId);

	stat = DF_GetInstanceQuotaPartHandle(diskInstanceId, p_xquotaPartId);
	XERR_AB(stat==X_OK);

	XDEBUG_HIGH_REPORT_1(0u, "_out_ parameters : xquota-Part-Id = 0x%x\n", *p_xquotaPartId);

	XDEBUG_EXIT_POINT;
	return stat;

}

/*===========================================================================*/
/*		Static Functions.
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	GetSpecificFactory(
							_in_	RCM_RESOURCE_TYPE			type,
							_out_	RESOURCE_FACTORY			**p_factory)
/*!<
  \Description: Returns pointer to a specific factory according to given type.
  \Parameters:
      \- type : Type of the required factory.
      \- p_factory : Pointer to the specific factory.
  \Returns: X_OK when no problems occurred
			X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetSpecificFactory)

	int					i;
	XSTATUS				stat = X_OK;

	*p_factory = XNULL;
	for ( i = 0; i < ASSIGNER_FactoryIndex; ++i )
	{
		if ( ASSIGNER_FactoryTable[i].type == type )
		{
			*p_factory = ASSIGNER_FactoryTable[i].factory;
			break;
		}
	}
	XDEBUG_ASSERT(p_factory != XNULL);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetNextCombination(
									_in_		int		series_size,
									_in_		int		series[],
									_in_out_	int		combination[],
									_out_		int		*is_last)
/*!<
  \Description: Calculates combinations of configuration-assignment
  implementation. E.g. configuration of tuner + disk when there are 2 tuners
  {T1,T2} and 2 disks {D1,D2}. When all resources are free, there are 4 
  different options to implement the configuration{T1+D1,T1+D2,T2+D1,T2+D2}.
  In the example, each call to this function return one combination among the
  mentioned options.

  \Parameters:
      \- series_size : Amount of objects participating in a combination.
	  NOTE: series[] and combination[] has same size.
      \- series[] : Array which contains the number of instances of each object
      \- combination[] : Represents one combination of configuration. The size
	  of the array is the number of resources-types in the configuration.
	  Each cell represents a resource type, the value of each cell is the
	  instance's index.
	  In the above example terms: combination[0] == 1 and combination[1] == 2 
	  means combination of T1+D2 (assume first cell represents tuners and the
	  second is for disks).
      \- is_last : Flag for last combination.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetNextCombination)

	XSTATUS		stat = X_OK;
	int i = series_size-1;
	for (; i >= 0;--i)
	{
		combination[i]++;
		if ( combination[i] < series[i] )
		{
			break;
		}
		else
		{
			combination[i] = 0;
			if ( i == 0 )
			{
				*is_last = 1;
			}
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CalculateAllPossibleAssignmentsToConfiguration(
_in_    RM_RESOURCE_ASSIGNMENT_SET              possible_res_assignment[],
_in_	int										num_resource_types,
_in_		JR_CONFIG_REQUIREMENT_ID				config_id,
_out_   RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT *p_assignments_to_inspect,
_out_	int										*p_assignment_added)
/*!<
  \Description: Calculates all the possible matching between the different 
  instances. Each matching is a possible implementation for the current
  configuration.
  \Parameters:
      \- possible_res_assignment : Array of RCM_RESOURCE_ASSIGNMENT_SET
	  Each resource_set is a set of available resource-instances for a specific
	  configuration (defined by its config_id).
      \- num_resource_types : Amount of resource types participating in a
	  configuration.
	  \- config_id : The id of the configuration that the possible assignments
	  referred to.
      \- p_assignments_to_inspect : Pointer to all the possible implementations
	  of configuration that were culculated in this function.
      \- p_assignment_added : Amount of possible implementation for
	  configuration.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CalculateAllPossibleAssignmentsToConfiguration)

	XSTATUS		stat = X_OK;
	int	indexes[MAX_RESOURCES_IN_CONFIGURATION];
	int	combination[MAX_RESOURCES_IN_CONFIGURATION];
	int i;
	int is_last = XFALSE;
	/*The assignment counter take in consideration the amount of 
	configuration's implementations which are already exist in  
	p_assignments_to_inspect. */
	int assignment_index = p_assignments_to_inspect->num_of_configs;

	/* Initialize the indexes-array and the combination-array.*/
	for (i=0;i<num_resource_types;++i)
	{
        if ( possible_res_assignment[i].num_resources == 0 )
		{
			/* if there cannot be assignment to at least one needed resource
			the whole configuration cannot be satisfied */
			*p_assignment_added = 0;
			return X_OK;

		}
        indexes[i] = possible_res_assignment[i].num_resources;
		combination[i] = 0;
	}

	while (!is_last)
	{
		XDEBUG_ASSERT(assignment_index < MAX_CONFIGURATION_ASSIGNMENTS_TO_INSPECT );
		p_assignments_to_inspect->configuration[assignment_index].config_id =
            config_id;
		p_assignments_to_inspect->configuration[assignment_index].num_resources 
			= num_resource_types;
		/* Insert each resource-instance from the current combination into
		p_assignments_to_inspect. */
		for (i=0;i<num_resource_types;i++)
		{
			p_assignments_to_inspect->configuration[assignment_index].resource_assignment[i]
        = possible_res_assignment[i].resource_assignment[combination[i]];
		}
		
		/* Get next combination of the cartesian-product.*/
		stat = GetNextCombination(num_resource_types, indexes, combination,
			&is_last);
		XERR_AB(stat==X_OK);
		assignment_index++;
	}
	/* Culculate the number of implementaion options that were added after
	as a result of the cartesian-product. */
	*p_assignment_added = 
		(assignment_index - p_assignments_to_inspect->num_of_configs);

	p_assignments_to_inspect->num_of_configs = assignment_index;
	
	XDEBUG_EXIT_POINT;
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AssignConfiguration(
				_in_	RCM_JOB							*p_job,
	_in_	JR_CONFIG_REQUIREMENT_ID				config_id,
                _in_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment)
/*!<
  \Description: Assigns a configuration to job. The function is called after the
  ASSIGNER found an implementation of configuration that satisfy the job.
  \Parameters:
      \- job_handle : Handle to the job that get the assignment.
      \- config_id : Id of the chosen configuration.
      \- p_config_assignment : The configuration assignment for the job.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AssignConfiguration)
	
	XSTATUS								stat = X_OK;
	int									res_idx;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_new_resource;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_curr_resource;
	RCM_USE_ASSIGNMENT					*p_new_use;
	RCM_USE_ASSIGNMENT					*p_curr_use;
	USES_ITERATOR						use_itr = XNULL;
	XBOOL								pending_use = XFALSE;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE	job_handle = XRCM_JOB_HANDLE_ILLEGAL;
#endif

	for ( res_idx = 0; res_idx < p_config_assignment->num_resources; ++res_idx)
	{
		/* For convenience */
		p_new_resource = &(p_config_assignment->resource_assignment[res_idx].resource);

		stat = RESOURCE_GetUsesIterator(p_new_resource, &use_itr);
		XERR_OK_AB(stat);

		while( (p_new_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			if(p_new_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				pending_use = XTRUE;
				break;
			}
		}

		stat = USES_ITERATOR_Close(use_itr);
		XERR_OK_AB(stat);
	}

	stat = JOB_GetCurrentAssignment(p_job, &current_set);
	XERR_OK_AB(stat);

	/*Begin assign session with job */	
	stat = JOB_BeginAssignmentUpdate(p_job);
	XERR_AB(stat==X_OK);

	/*set the active configuration */
	stat = JOB_SetActiveConfigurationId(p_job, config_id);
	XERR_AB(stat==X_OK);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	stat = JOB_GetHandle (p_job, &job_handle);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_2(0u, "Assigned resources for job 0x%x from config [%d]", 
		job_handle, config_id);
#endif

	/* If in the new assignment there is a use with state pending then: 
	    for each resource in the  new assignment we iterate over the uses and for each use we check whether 
	    the use state for was assigned. If it was not we set the new state for this use to pending. This
	    causes a situation where if on use is pending then every use is pending (unless it already assigned).
	    Otherwise we would have had a problem because the client might think that when a job is pending it does 
	    not need to free resources (NDSqc00084814) */
	for ( res_idx = 0; res_idx < p_config_assignment->num_resources; ++res_idx)
	{
		/* For convenience */
		p_new_resource = &(p_config_assignment->resource_assignment[res_idx].resource);

		stat = RESOURCES_SET_FindResource(&current_set,&(p_new_resource->resource_identifier),&p_curr_resource);
		XERR_OK_AB(stat);

		if (pending_use == XTRUE)
		{
			stat = RESOURCE_GetUsesIterator(p_new_resource, &use_itr);
			XERR_OK_AB(stat);

			while( (p_new_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
			{
				if(p_new_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
				{
					if (p_curr_resource != XNULL)
					{
						stat = RESOURCE_FindUse(p_curr_resource,p_new_use->resource_use.use_type,&p_curr_use);
						XERR_OK_AB(stat);
					}
					if ( (p_curr_resource != XNULL) && (p_curr_use != XNULL) && 
						(p_curr_use->state != E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) )
					{
						p_new_use->state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
					}
					else if ( (p_curr_resource == XNULL) || (p_curr_use == XNULL) )
					{
						p_new_use->state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
					}
				}
			}

			stat = USES_ITERATOR_Close(use_itr);
			XERR_OK_AB(stat);
		}

		/*assign the resource to the job */
		stat = JOB_SetResourceAssignment(p_job, p_new_resource);
		XERR_AB(stat==X_OK);
	}
	
	/*End assign session with job */	
	stat = JOB_EndAssignmentUpdate(p_job);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}
/*---------------------------------------------------------------------------*/

/*===========================================================================*/
PRVFUNC XSTATUS HandlePendingOnResourcesUses(void)
{
	XDEBUG_DEFINE_FUNC(HandlePendingOnResourcesUses)

	XSTATUS				stat = X_OK;
	XSTATUS				itr_stat = X_ERROR;
	/* OBC reference variables */
	OBC					obc;
	VIEW_REFERENCE		*p_view_ref;
	OBC_READ_ITERATOR	itr = XNULL;
	XBOOL				is_dirty;
	int					num_returned;
	OBC_OBJECT_HANDLE	handle = OBC_ILLEGAL_HANDLE;
	RCM_JOB				*p_job;
	
	/* opening OBC references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_DEFAULT_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetFilteredIterator(
		obc, p_view_ref->view, XNULL, PendingJobsFilter, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	do {
		stat = OBC_Iterator_GetNext(
			itr, 1 /* read one item */, &handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(!is_dirty);

		if(num_returned > 0)
		{
			/* get the job object */
			stat = JOBS_GetJobByHandle(handle, &p_job);
			XERR_OK_AB(stat);

			/* send retry to the job's client */
			stat = JOB_NotifyClientRetry(p_job);
			XERR_OK_AB(stat);
		}
	} while(num_returned > 0);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XBOOL PendingJobsFilter(
    _in_    OBC_OBJECT              obj,
	_in_	void					*p_data,
    _in_    void                    *p_resources)

/*!<
  \Description: For the given job, return XTRUE if there is at least one use of
				one resource in the job's assignment that is in PENDING state.
  \Parameters:
      \- obj : the object of the filter (job in this case).
      \- p_data : 
      \- p_resources : 
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PendingJobsFilter)

	XSTATUS stat = X_OK;
	/* the current job's assignment */
	/* refernce pointers */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_res;
    RCM_JOB                         *p_job = (RCM_JOB*)obj;


	static RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	/* indices */
	int	res_idx;
	int	use_idx;
	/* the filter result */
	XBOOL result = XFALSE;

	/* remove 'unused variable warning' */
	p_rcm_un_used_var = (char*)p_data;
	p_rcm_un_used_var = (char*)p_resources;

	/* get the job's assignment*/
	stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
	XERR_OK_AB(stat);

	/* iterate over all resource uses in assignment and check pending ones */
	/* loop for each resource in assignment */
	for(res_idx = 0 ; res_idx < job_assignment.num_assignments ; ++res_idx)
	{
		p_res = &(job_assignment.resource_assignments[res_idx]);

		/* loop for each use in resource */
		for(use_idx = 0 ; use_idx < p_res->num_uses ; ++use_idx)
		{
			/* check only uses in pending state */
			if(p_res->use_assignments[use_idx].state ==
				E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				result = XTRUE;
				break;
			}/* endif use is pending */
		}/* end loop for each use in resource */

		if(result)
		{
			break;
		}
	}/* end loop for each resource in assignment */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		result = XFALSE;
	}

	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckIfAllResourcesAreAssigned(
                _in_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment,
				_out_	XBOOL							*p_are_all_met)
/*!<
  \Description: Check if all resources in configuration are with status 
				"Assigned". Assumes configuration is not empty.
  \Parameters: 
      \- p_config_assignment : Configuration to check
      \- p_are_all_met : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckIfAllResourcesAreAssigned)

	XSTATUS								stat = X_OK;
	int									i;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_USE_ASSIGNMENT					*p_use;
	USES_ITERATOR						use_itr = XNULL;

	XDEBUG_ASSERT(p_config_assignment->num_resources > 0);

	*p_are_all_met = XTRUE;

	for ( i = 0; i < p_config_assignment->num_resources; ++i)
	{
		/* For convenience */
		p_resource = &(p_config_assignment->resource_assignment[i].resource);

		stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
		XERR_OK_AB(stat);

		while( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			if(p_use->state != E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
			{
				*p_are_all_met = XFALSE;
				break;
			}
		}

		stat = USES_ITERATOR_Close(use_itr);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Degrade the given job from assigned to pending in case that 
			the job's resource was not assigned previously. 
  \Parameters: 
      \- p_config_assignment : Configuration to check
      \- p_are_all_met : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DegradeFromAssignedToPending (	_in_	RCM_JOB *p_job,
												_in_out_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment)
{
	XDEBUG_DEFINE_FUNC(DegradeFromAssignedToPending)

	XSTATUS								stat = X_OK;
	int									res_idx;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_new_resource;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_curr_resource;
	RCM_USE_ASSIGNMENT					*p_new_use;
	RCM_USE_ASSIGNMENT					*p_curr_use;
	USES_ITERATOR						use_itr = XNULL;

	XDEBUG_LOW_REPORT_0(0u, "Entering DegradeFromAssignedToPending");

	/* get the job's assignment */
	stat = JOB_GetCurrentAssignment(p_job, &current_set);
	XERR_OK_AB(stat);

	for ( res_idx = 0; res_idx < p_config_assignment->num_resources; ++res_idx)
	{
		/* For convenience */
		p_new_resource = &(p_config_assignment->resource_assignment[res_idx].resource);

		/* get the current assignment for the resource */
		stat = RESOURCES_SET_FindResource(&current_set,&(p_new_resource->resource_identifier),&p_curr_resource);
		XERR_OK_AB(stat);

		stat = RESOURCE_GetUsesIterator(p_new_resource, &use_itr);
		XERR_OK_AB(stat);

		while( (p_new_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			if(p_new_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
			{
				if (p_curr_resource != XNULL)
				{
					stat = RESOURCE_FindUse(p_curr_resource,p_new_use->resource_use.use_type,&p_curr_use);
					XERR_OK_AB(stat);
				}
				if ( (p_curr_resource != XNULL) && (p_curr_use != XNULL) && 
					(p_curr_use->state != E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) )
				{
					p_new_use->state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
				}
				else if ( (p_curr_resource == XNULL) || (p_curr_use == XNULL) )
				{
					p_new_use->state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
				}
			}
		}

		stat = USES_ITERATOR_Close(use_itr);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

