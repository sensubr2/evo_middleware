/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of resource_factory.h.
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "resource_factory.h"
#include "resource_instance.h"
#include "array_list.h"
#include "resource_uses.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("resource_factory.c", RCM)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RF_GetNumInstances(
					_in_	RESOURCE_FACTORY	*const p_resource_factory,
					_out_	int					*p_num_of_instances)
{
	/* XDEBUG_DEFINE_FUNC(RF_GetNumInstances) */

	*p_num_of_instances = p_resource_factory->num_instances;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RF_GetAvailableInstances(
		_in_	RESOURCE_FACTORY				*const p_resource_factory,
		_in_	XRCM_JOB_HANDLE					job_handle,		
        _in_    RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_request,
        _out_   RM_RESOURCE_ASSIGNMENT_SET		*available_instances)
{
	XDEBUG_DEFINE_FUNC(RF_GetAvailableInstances)

	XSTATUS							stat = X_OK;
	XSTATUS							iter_stat = X_ERROR;

	/*Indicates whether instance can be assigned or not.*/
	XBOOL							can_be_assigned = XFALSE;
	/*Iterator over the array list that contains the instances.*/
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	RESOURCE_INSTANCE				*p_instance;
	/*Used as _out_ parameter for canAssign function. */
    RM_RESOURCE_ASSIGNMENT			resource_assignment;
	int								num_of_instances = 0;
	int								num_of_assigned = 0;
	int								i = 0;

	/* Safe init. */
	available_instances->num_resources = 0;

	/* Check if the list is empty, which means that the factory has no 
	resources*/
	XDEBUG_ASSERT( p_resource_factory->instances_list.size > 0 );
	
	/*Gets the number of instances in the factory to know how many iterations
	to do */
	stat = RF_GetNumInstances(p_resource_factory, &num_of_instances);
	XERR_AB(stat==X_OK);

	/*The instances of factory are in ArrayList. Iterator is nedded in order
	to search the list. */
	iter_stat = AL_GetIterator(&(p_resource_factory->instances_list),
		&p_iterator);    
	XERR_AB(iter_stat==X_OK);

	num_of_assigned = 0;

	for ( i = 0; i < num_of_instances; ++i)
	{
		resource_assignment.resource.num_uses = 0;

		stat = AL_Iterator_GetNext(p_iterator, &element_handle);
		XERR_AB(stat==X_OK);
		stat = AL_GET_ELEM(&(p_resource_factory->instances_list),element_handle,
			&p_element);
		XERR_AB(stat==X_OK);

		/*casting the element from the list into RESOURCE_INSTANCE*/
		p_instance = (RESOURCE_INSTANCE*)(p_element);
		/*Check if the instance can be assigned to job. */
		can_be_assigned = p_instance->canAssign(p_instance, job_handle,
			p_resource_request,	&resource_assignment);
		XERR_AB(stat==X_OK);
		
		/* If the instance can be assigned to the job. */
		if( can_be_assigned == XTRUE )
		{
			/* Operator '=' copy each field between equal structs*/
			available_instances->resource_assignment[num_of_assigned] =
				resource_assignment;
			/* Increase the amount of available resource instances by 1*/
			XDEBUG_ASSERT(num_of_assigned < MAX_POSSIBLE_RESOURCE_ASSIGNMENTS);
			++(available_instances->num_resources);
			++num_of_assigned;
		}
	}
	
	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL RF_AL_FILTER_FUNC(
						_in_		void		*elem,
						_in_		void		*payload)
/*!<
  \Description: Used for ARRAY_LIST function AL_GetHandleByElem.
	Filters out the elem that has same id an host as given in payload parameter.
	NOTE: All derived factories use this filter function.
  \Parameters: 
      \- elem : Element in ARRAY_LIST
      \- payload : The filtering will be done according to this paylod.
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XBOOL result;
	XSTATUS stat = X_OK;

	RCM_RESOURCE_IDENTIFIER *p_ext_id = (RCM_RESOURCE_IDENTIFIER*)payload;
	RESOURCE_INSTANCE	 *p_resource	= (RESOURCE_INSTANCE*)elem;

	XDEBUG_DEFINE_FUNC(RF_AL_FILTER_FUNC)

	stat = RESOURCE_IDENTIFIER_AreSame(
		p_ext_id, &(p_resource->resource_data.resource_identifier), &result);
	XDEBUG_ASSERT(stat == X_OK);

	USE_STAT(stat) /* avoid warning in non-debug version */

	return result;
}

/*===========================  E  O  F  =====================================*/

