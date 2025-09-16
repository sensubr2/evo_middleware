/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The Assigner component has the following functionality:
	1. Adding resources factories.
	2. Adding resource instances to each factory.
	3. Getting information about a specific instance.
	4. Assign resources for jobs. (See definition of assignment in rcm.h)
	5. Indicates resources as released.
	6. Update resources.

  Resources:
  Each resource-type has a factory that creates and holds all the resource's 
  instances. The management of an instance is done through its factory.
  
\*****************************************************************************/
#ifndef _ASSIGNER_H_
#define _ASSIGNER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rm_api.h"
#include "job_resources.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC	XSTATUS ASSIGNER_Init(void);
						
/*!<			
  \Description: Initialize the ASSIGNER with the pre assign hooks.
  \Parameters:
  \Returns: X_OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_AddResourceFactory(
							_in_	RESOURCE_FACTORY			*p_factory);					
/*!<			
  \Description: A relay of RM_AddResourceFactory() in rm_api.h.
  \Parameters: see definition of RM_AddResourceFactory() in rm_api.h.
  \Returns: see definition of RM_AddResourceFactory() in rm_api.h.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_AddResourceInstance(
							_in_	RCM_RESOURCE_USES_ASSIGNMENT 		*p_resource);
/*!<
  \Description: Adds a resource instance. The function adds an instance to the 
  appropriate Resource Factory. Finding the appropriate factroy is done using
  the identifier of the resource.
  \Parameters: 
      \- p_resource : resource to create;
  \Returns: X_OK when adding executed without problems.
			X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_GetResourceInfo (
					_in_		RCM_RESOURCE_TYPE			resource_type,
					_in_		RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_		RCM_HOST_ID					host_id,
					_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
/*!<
  \Description: Gets information about specific instance. The required 
  iformation is given in the p_resource_query parameter.
  \Parameters: 
      \- resource_type : Type of the instnace.
	  \- instance_id : Id of the instance.
	  \- host_id : Id of the host which the instance is locataed on.
	  \- p_resource_query : Pointer to the resource_query
  \Returns: X_OK when no problems occurred, X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_AssignResources(
			_in_	XRCM_JOB_HANDLE		job_handle,
			_in_	XBOOL				query_only,
			_out_	XBOOL				*p_are_all_assigned,
			_out_	RM_CONFLICT_INFO	*p_conf_info);
/*!<
  \Description: A relay of RM_AssignResources(). 
  Implements the assign-algorithm.
    
  \Parameters: 
      \- p_job : see definition of RM_AssignResources() in rm_api.h.
	  \- query_only : Only check assignment feasibility, without changing
					  the job's actual assignment.
	  \- p_are_all_assigned : XTRUE if the job's requirement was fully met and 
							  all of the resources are assigned to it,
							  XFALSE otherwise.
							  Empty requirements are always considered as met.
      \- result : Indicates whether resources can be assigned or not.
	  see definition of RM_ASSIGN_RESULT in rm_common.h.
      \- p_conf_info : see definition of RM_AssignResources() in rm_api.h.
  \Returns: X_OK when no problems occurred
			X_ERROR otherwise.
\*===========================================================================*/
					
/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_ReleaseResources(
	_in_	XRCM_JOB_HANDLE						job_handle,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_to_release);
/*!<
  \Description: Releases resources relating to the given job.
  After releaseing the giving resources it checks if there are jobs which are
  PENDING to one of the resources that were released. If so, a retry will be
  sent to those jobs.
  \Parameters: 
      \- job_handle : Handle to job that that its resources should be released.
      \- p_resources_to_release : Pointer to resources to release.
  \Returns: X_OK when no problems occurred
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_UpdateResource(
	_in_	RCM_RESOURCE_UPDATE_INFO	*p_update_info,
	_out_	RM_CONFLICT_INFO			*p_conf_info);
/*!<
  \Description: Updates a resource with the given information.
  After update the reource it checks if a conflict occurred as a result of
  the update. If so , Returns relevant information in p_conf_info.
      \- p_update_info : see definition of RCM_RESOURCE_UPDATE_INFO
	  \- is_conflicted : Indicates whether a conflict exist as a relult of this
	  release.
      \- p_conf_info : see definition of RM_CONFLICT_INFO
  \Returns: X_OK when update excecuted successfully
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS ASSIGNER_GetDiskQuotaPartId(
				_in_		RCM_RESOURCE_INSTANCE_ID		diskInstanceId,
				_out_		XQUOTA_PART_HANDLE				*p_xquotaPartId);
/*!<
\Description: queries the XQUOTA_PART_HANDLE that is mapped to the diskInstanceId.
\Parameters: 
\-	diskInstanceId : The disk's instance-id for which query is performed.
\-	p_xquotaPartId : The XQUOTA_PART_HANDLE that is associated with the disk instance.

\Returns:	XSTATUS_OK  when valid XQUOTA_PART_HANDLE returned
X_ERROR	otherwise.
\*===========================================================================*/

#endif /* _ASSIGNER_H_ */
