/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
	Internal definitions and functions of the base job.

  \IMPLEMENTATION DETAILS:

\*****************************************************************************/
#ifndef _JOB_H_
#define _JOB_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "rcm.h"
#include "jobs_api.h"
#include "job_resources.h"
#include "rm_common.h"
#include "contexts_manager.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* a structure representing a POI */
typedef struct _POI{

	XRCM_JOB_HANDLE	job;

	/* The type of the POI. Should be defined in a project-specific enum */
	int				type;

	/* The time this POI occurs in */
	XULONG			time;
} POI;

/* a set of POIs */
typedef struct _POI_SET{
	/* an array of POIs */
	POI	*pois_list;

	/* list size */
	int	pois_list_size;

	/* actual number of POIs in list */
	int	actual_pois_num;
}POI_SET;

#define RESOURCE_ASSOCIATION_MAX_USE_STATES	(4)

typedef struct _JOB_ASSOCIATION_WITH_RESOURCE{
	RCM_RESOURCE_TYPE			resource_type;
	RCM_USE_TYPE				use_type;
	RCM_USE_ASSIGNMENT_STATE	use_states[RESOURCE_ASSOCIATION_MAX_USE_STATES];
	int							num_states;
}JOB_ASSOCIATION_WITH_RESOURCE;

/*===========================================================================*/
/* Job properties enum */
/*===========================================================================*/
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)		E_##a,
#define RCM_BCACHED_PROP(a, b, c, d)	E_##a,
#define RCM_NON_CACHED_PROP(a, b, c, d)	E_##a,

typedef enum _JOB_PROPERTIES {

	E_COMMON_PROP_UNDEF = -1,

	#include "job_prop_def.h"

	E_COMMON_PROP_LAST

} JOB_PROPERTIES;

/*===========================================================================*/
/* Job Common Interface */
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Construct(
	_in_	RCM_JOB		*p_job,
	_in_	RCM_JOB_PARAMS_HANDLE	param_bag);
/*!<
	\Description:  Constructor for the job.
	\Parameters:
		\- p_job :
		\- p_params :
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Destruct(
	_in_	RCM_JOB		*p_job	);
/*!<
	\Description:  Destructor for the job.
	\Parameters:
		\- p_job : Job to be destrcut.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Clone(
	_in_	RCM_JOB	*p_original,
	_out_	RCM_JOB *p_clone);
/*!<
	\Description: Copy constructor.
	\Parameters:
		\- p_original:
		\- p_clone:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetToReferencePoint(
	_in_	RCM_JOB				*p_job,
	_in_	CONTEXT_REF_POINT	ref_point);
/*!<
	\Description: Instructs the job to relate to given reference point. The
	operation is done by cloning the job again from its parent and calling the
	job's virtual SetToRefPoint. If the given ref_point is clean, the job
	cleans its assignment.
	\Parameters:
		\- p_job:
		\- ref_point: See contexts manager for definition.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetType(
	_in_    RCM_JOB			*p_job,
                            _out_   RCM_JOB_TYPE *p_type);
/*!<
  \Description: Returns the type pf the job.
\*===========================================================================*/

PUBFUNC	XSTATUS	JOB_GetTypeByHandle(
	_in_	XRCM_JOB_HANDLE			job_handle,
	_out_	RCM_JOB_TYPE *			p_type);

/*===========================================================================*/
PUBFUNC	XSTATUS JOB_GetHandle(
	_in_	RCM_JOB			*p_job,
	_out_	XRCM_JOB_HANDLE *p_handle);
/*!<
	\Description: Returns the job handle of given job object.
	If some error occured returns XRCM_JOB_HANDLE_ILLEGAL.
	\Parameters:
		\- p_job : Job object which handle is retrieved.
	\- p_handle	: The job's handle
	\Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetInfo(
	_in_    RCM_JOB			*p_job,
	_out_   RCM_JOB_INFO	*p_job_info);
/*!<
  \Description: Returns information of the job such the resources allocated for
                the job and type specific data (program id for recording job etc.)
	\Parameters:
		\- p_job :
		\- p_job_info :
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPriority(
	_in_    RCM_JOB			*p_job,
	_in_    E_JOB_PRIORITY	priority);
/*!<
  \Description: Set the job priority)
	\Parameters:
		\- p_job : job to set the priority
		\- priority : the priority to set
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_UpdateJobStrategy(
	_in_    RCM_JOB			*p_job,
	_in_    XULONG			strategy);
/*!<
  \Description: Update the strategy
	\Parameters:
		\- p_job : job to set the strategy
		\- priority : the strategy to set
	\Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetProp(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
	_out_  RCM_JOB_PROPERTY_VALUE   *p_propValue);
/*!<
  \Description: Returns the value of the requested internal property.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetPropBool(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _out_  XBOOL                   *p_value);
/*!<
  \Description: Returns the value of the requested internal boolean property.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPropBool(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _in_   XBOOL                    value);
/*!<
  \Description: Sets the value of an internal boolean property.
        (External properties during simulation should be set by RCM_Update)
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPropNumber(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _in_   XULONG                   value);
/*!<
  \Description: Sets the value of an internal number value property.
        (External properties during simulation should be set by RCM_Update)
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPropData(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _in_   XDATA                    *p_value);
/*!<
  \Description: Sets the value of an internal xdata property.
                char values will be set by using length 1.
   (External properties during simulation should be set by RCM_Update)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetEvent(
    _in_   RCM_JOB                  *p_job,
    _in_   JOB_EVENT                event,
    _in_   int                      payload,
    _out_  JOB_PRIORITY_CHANGE      *p_priority_change);
/*!<
  \Description: Sends an event for a job (configuration satisfied, violated etc. )
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_Update(
	_in_	RCM_JOB				*p_job,
	_in_	JOB_UPDATE_INFO		*p_update_info,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*!<
    \Description: External update to the job (property or event)
                  This function will be called from jobs_api only!
	The update may cause a change in the job's properties and update the OBC
	accordingly. It will NOT affect the job's assignment.
	\Parameteres:
		\- p_job:
		\- p_update_info :
		\- p_priority_change : returns how the job's priority was affected by
		the update. It is legal to pass XNULL value so no return value will be
		set.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetAssociatedDisplay(
	_in_    RCM_JOB		*p_job,
                                         _out_   XLOCATOR          *p_dest);

/*!<
  \Description: Returns the destination display associated with this job.
				For jobs that are not associated with a display, e.g.
				BG recordings, returns a null locator (see xt_t048.h).
  \Parameters:
      \- p_job :  the job object.
      \- p_dest : the associated destination. The user must allocate the memory.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetAssociatedStorage(
                        _in_    RCM_JOB     *p_job,
                        _out_   void        *p_dest);
/*!<
  \Description: Returns the quota id associated with the job.
                Returns XQUOTA_ID_ILLEGAL for live jobs and currently
                always XQUOTA_ID_USER for RB jobs.
  \Parameters:
      \- p_job :  the job object.
      \- p_dest : the associated storage destination (allocated by user)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetContentMoveState(
                        _in_    RCM_JOB     *p_job,
                        _out_   void        *p_dest);
/*!<
  \Description: Returns the Content move state for the job.
                Returns  XCATALOG_CONTENT_MOVE_STATE value for the job.

  \Parameters:
      \- p_job :  the job object.
      \- p_dest : the job's content move state.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetEvent (
	_in_    RCM_JOB			*p_job,
                              _out_   XLOCATOR_EVENT      *p_event,
							  _out_	  XBOOL				  *p_is_null);
/*!<
  \Description: Returns the destination display associated with this job.
  \Parameters:
      \- p_job :  the job object.
      \- p_eventRef : the returned event reference. The user must allocate the
                     memory.
	  \- p_is_null : true if the event is a NULL locator; false else. 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_NotifyClientRetry (_in_ RCM_JOB *p_job);

/*!<
  \Description: Notifies the job client about
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetRequirement(
	_in_	RCM_JOB			*p_job,
	_out_	JOB_REQUIREMENT	*p_requirement);
/*!<
  \Description: Returns the current resource-requirement for job.
  \Parameters:
      \- p_job : the job object.
      \- requirement : The job resources-requirement, all possible resource
                       set configurations.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetRequirementId(
	_in_	RCM_JOB				*p_job,
    _in_	JR_REQUIREMENT_ID	requirement_id);
/*!<
  \Description: Set the requirement ID of this job, which directly affects 
				The resources required by the job
  \Parameters: 
      \- p_job : The job for which requirement id is set
      \- requirement_id : Requirement id to set.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetRequiredResourcesOnly(
	_in_    RCM_JOB			*p_job,
	_out_	JOB_REQUIREMENT	*p_requirement);
/*!<
	\Description: Returns the current resource-requirement for job. Excluding
	resources currently held by the job. For example, if job J has resource1
	with use 1 and its requirement is resource1 uses 1 and 2 and resource2
	use 3. The result of p_job function will be resource1 use 2 and resource2
	use 3.
	Practically it reomves from the requirement resource uses that their
	assignment state is ASSIGNED or PENDING.
	\Parameters:
		\- p_job : the job object.
		\- requirement : The job resources-required only resources.
	set configurations.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetInstanceRequirement(
	_in_	RCM_JOB							*p_job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_requirement,
	_in_	XBOOL							bOverride);
/*!<
	\Description: sets instance requirement for this job. The job must not be
	in assignment update session and there must not be a resource with same
	type already assigned to this job.
	\Parameters:
		\- p_job : the job object.
		\- p_requirement : The job resource-instance details.
	\Return: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetResourceAssignment(
	_in_ RCM_JOB						*p_job,
    _in_ RCM_RESOURCE_USES_ASSIGNMENT	*p_res_assign);
/*!<
  \Description: Sets a configuration assignment for job.
  \Parameters:
      \- p_job : the job object.
      \- p_res_assn : Details of the chaged resource.
					If the identifier <type, id, host> does not exist in the
					currently held resources, it is added as is.
					Else, the open credit and fixed fields are changed to the
					given value, unless it is UNDEF.
					OPEN: amount issues.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetCurrentAssignment(
	_in_    RCM_JOB								*p_job,
    _out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment);
/*!<
  \Description: Returns the currently held resources in a
  JOB_CONFIGURATION_ASSIGNMENT form.
  \Parameters:
      \- p_job : the job object.
      \- config : The configuration to be set.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_BeginAssignmentUpdate(_in_ RCM_JOB *p_job);
/*!<
  \Description: Opens assignment update session.
  A session consists calls for the current request, changing the active
  configuration, setting the current assignmnet of resources.
  \Parameters:
      \- p_job : the job object.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_EndAssignmentUpdate(_in_ RCM_JOB *p_job);
/*!<
  \Description: Closes assignment update session, this call cause the JR to
  reevaluate the job's requirement and the active configuration.
  \Parameters:
      \- p_job : the job object.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetUnnecessaryResources(
	_in_	RCM_JOB								*p_job,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment);
/*!<
  \Description: Returns the currently held resources that are not needed by
  the active configuration. If there isn't any active configuration all held
  resources are redundant.
  \Parameters:
      \- p_job : the job object.
      \- config : The configuration to be set.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetActiveConfigurationId(
	_in_	RCM_JOB						*p_job,
	_in_    JR_CONFIG_REQUIREMENT_ID	config_id);
/*!<
  \Description: sets the active configuration of the job.
   See definition of active configuration in the purpose section in the head of
   this file.
  \Parameters:
      \- p_job : the job object.
      \- config_id : Id of the active configuration.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetActiveConfigurationId(
	_in_ RCM_JOB					*p_job,
	_in_ JR_CONFIG_REQUIREMENT_ID	*p_config_id);
/*!<
  \Description: Retrieves the active configuration of the job.
   See definition of active configuration in the purpose section in the head of
   p_job file.
  \Parameters:
      \- p_job : the job object.
      \- p_config_id : Job's active configuration.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FilterSortConfigAssignment(
	_in_        RCM_JOB							*p_job,
                    _in_        JOB_CONFIGURATION_REQUIREMENT	*config,
					_in_        int								num_of_assignmnets,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT    	*p_assign_options,
	_out_       int                             *p_options_num);
/*!<
  \Description: Gets a list of assignment options for a configuration and returns
                the list filtered and sorted by priority (in descending order).
  \Parameters:
      \- p_job : the job object.
      \- config : The configuration to be fulfilled.
      \- assign_options : array of configuration assignment options.
      \- options_num : number of assignment options after filter.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOB_StopCheckingConfiguration(
	_in_    RCM_JOB			*p_job,
	_in_    RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check);
/*!<
  \Description: Receives configuration id with its status and returns whether all other
               configurations in the job requirment could be ignored.
 * \Parameters:
      \- p_job : the job object.
      \- p_config_status : Configuration id and whether could be fulfilled or not.
      \- p_stop_check : TRUE if current configuration is enough and search of other
                       configurations should be stopped.
                      FALSE if should continue to check other configurations.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetAssignmentResult(
	_in_	RCM_JOB							*p_job,
	_out_	RCM_ASSIGNMENT_REQUEST_STATUS	*p_result);
/*!<
	\Description:
	\Parameters:
		\- p_job:
		\- p_result :
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetRequirementStatus(
	_in_	RCM_JOB					*p_job,
	_out_	JOB_REQUIREMENT_STATUS	*p_status);
/*!<
	\Description: See jobs_api.
	\Parameters: 
		\- p_job : 
		\- p_status :
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetPOI(
	_in_	RCM_JOB			*p_job,
	_in_	POI_SET_TYPE	type,
	_out_	POI_SET			*p_poi_set);
/*!<
	\Description: Returns the relevant POIs for this job.
	\Parameters:
		\- p_job:
		\- type: The type of required POIs.
		\- p_poi_set :
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_IsAssociatedWithResource(
	_in_	RCM_JOB							*p_job,
	_in_	JOB_ASSOCIATION_WITH_RESOURCE	*p_association,
	_out_	XBOOL							*p_is_associated,
	_out_	RCM_RESOURCE_IDENTIFIER			*p_resource_id,
	_out_	RCM_USE_ASSIGNMENT				*p_use);
/*!<
	\Description: Tells if the given job is associated with given resource
	by the given association.
	\Parameters:
		\- p_job:
		\- p_association : defines the association to check:
			* resource_type - must define a valid resource type.
			* use_type - defines a use type. If E_RCM_USE_TYPE_UNDEF all uses
				of resource are checked and positive answer is returned if
				there is at least one use that match the states criteria.
			* use_states - a list of assignment states. A use matches the
				criteria if the list is empty or if the use's state is one of
				the states in the list.
			* num_states - the actual size of the list. Zero if list is empty.
		\- p_is_associated: Boolean result. (Mandatory).
		\- p_resource_id: If not XNULL this field is set to the resource id
			that match the criteria.
		\- p_use: If not XNULL this field is set to the use assignment that
			match the criteria.
	\Returns: X_OK or X_ERROR.

\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS JOB_GetRequirementId( _in_ XRCM_JOB_HANDLE job_handle, _out_ JR_REQUIREMENT_ID* p_requirement_id);
/*!<
	\Description: See jobs_api.
	\Parameters: 
		\- job_handle : 
		\- p_requirement_id :
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetFrontEndType ( _in_ RCM_JOB *p_job, _out_ XFRONTEND_TYPE *p_service_type );

/*!<
  \Description: Returns the service type of the passed job. The job type is one of the following
   satellite, terrestrial or http.
  \Parameters:
  	\- p_job: The job parameter whose service type is to get
  	\- p_service_type: Contains the service type for the passed job

  \Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Printjob (_in_ RCM_JOB *p_job);

/*!<
  \Description: Prints the job information. Implemented for Debug version only!
\*===========================================================================*/

#endif
