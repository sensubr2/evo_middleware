/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RESOURCE_FACTORY is a base class for any specific factory in the
  system. 
  The resource factory allows the following:
	1. Adding a resource instance.
	2. Remove a resource instance.
	3. Find a specific instance.
	4. Update a resource instance.
	5. Return all available instances for a specific job.
	6. Return the number of instances in the factory.

\*****************************************************************************/

#ifndef _RESOURCE_FACTORY_H_
#define _RESOURCE_FACTORY_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
/*For declaration of ARRAY_LIST */
#include "array_list.h"
/*For declaration of JOB_RESOURCE_REQUEST & JOB_POSSIBLE_RESOURCE_ASSIGNMENT*/
#include "job_resources.h"
#include "rm_common.h" 


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*===========================================================================*/
typedef XSTATUS (*RF_AddResourceInstance)(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT 		*p_resource);
/*!<
  \Description: Adds a resource instance to factory. Resource factory doesn't
  allowed multiple identical instances. Only instances with same type as the 
  factory can be added to factory. E.g. disk instance can't be added to tuner
  factory.
  \Parameters:
      \- p_resource : Pointer to the resource which has been added.
  \Returns: X_OK when adding executed without errors,
			X_ERROR if not.
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*RF_RemoveResourceInstance)(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT 		*p_resource);
/*!<
  \Description: Removes instance from its factory. Only instances with same type 
  as the factory can be removed from factory. E.g. disk instance can't be removed
  from tuner factory.
  \Parameters: 
      \- p_resource : Pointer to resource to be removed.
  \Returns: X_OK when no problems occurred,
			X_ERROR if not.
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*RF_GetResourceInstance)(
					_in_	RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_	RCM_HOST_ID					host_id,
					_out_	RESOURCE_INSTANCE			**p_resource_instance);
/*!<
  \Description: Returns pointer to a specific instance in the factory.
  \Parameters: 
      \- instance_id : The id of the instnace.
	  \- p_resource_instance : Pointer to the desired instance.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (*RF_UpdateResourceInstance)(
					_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT		*p_conf_info);
/*!<
  \Description: Updates a resource.
  \Parameters: 
      \- p_update_info : Update information. see definition of 
	  RCM_RESOURCE_UPDATE_INFO
	  \- p_conf_info : Information about the conflict.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

struct _RESOURCE_FACTORY
{
	/*	virtual functions	 */
	RF_AddResourceInstance		addInstance;
	RF_RemoveResourceInstance	removeInstance;
	RF_GetResourceInstance		getResourceInstance;
	RF_UpdateResourceInstance   updateResourceInstance;
	
	RCM_RESOURCE_TYPE			type;
	/*Actual amount of instances  in factory. */
	int							num_instances; 
	 /*Maximum amount of instances in factory*/
	int							max_instances;
	/*List of the resource instances*/
	ARRAY_LIST					instances_list;	
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RF_GetNumInstances(
					_in_	RESOURCE_FACTORY	*const p_resource_factory,
					_out_	int					*p_num_of_instances);
/*!<
  \Description: Returns the number of instances in the factory.
  \Parameters:
      \- p_resource_factory : Poiner to the factory.
      \- p_num_of_instances : The number of instances.
  \Returns: X_OK when executed without errors,
			X_ERROR if not.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RF_GetAvailableInstances(
		_in_	RESOURCE_FACTORY			   *const p_resource_factory,
		_in_	XRCM_JOB_HANDLE				   job_handle,		
        _in_    RCM_RESOURCE_USES_ASSIGNMENT   *p_resource_request,
        _out_   RM_RESOURCE_ASSIGNMENT_SET     *available_instances);
/*!<
  \Description: Checks all the instances in the factory and see if they are
  avialable for job.
  \Parameters:
	  \- p_rerource_factory : Pointer to the factory.
	  \- job_handle : Handle to job.
	  \- p_resource_request : Pointer to the job's request.
      \- available_instances : The avialable instances. 
  \Returns: X_OK when no problems occuerred
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL RF_AL_FILTER_FUNC(
						_in_		void		*elem,
						_in_		void		*payload);
/*!<
  \Description: Used for ARRAY_LIST function AL_GetHandleByElem.
	Filters out the elem that has same id an host as given in payload parameter.
	NOTE: All derived factories use this filter function.
  \Parameters: 
      \- elem : Element in ARRAY_LIST
      \- payload : The filtering will be done according to this paylod.
  \Returns: XTRUE when data in elem is equal to payload.
\*===========================================================================*/
#endif/*_RESOURCE_FACTORY_H_*/
