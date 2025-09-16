/*****************************************************************************\
	Copyright (C) 2004  : NDS Ltd.

	P R O P R I E T A R Y        C O N F I D E N T I A L

	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

===========================================================================
	\Purpose:
	This file contains a set of auxilliry fuctions to handle the structs:
	RCM_RESOUSRE_USES_ASSIGNMENT and RESOURCE_USES_ASSIGNMENT_SET.
	The need to handle this structs crosses more than few FW files, therefore
	it is concentrated in this file.
\*****************************************************************************/

#ifndef _RESOURCE_USES_H_
#define _RESOURCE_USES_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "rcm.h"

/*****************************************************************************\
	\Definitions
\*****************************************************************************/
typedef void* RESOURCES_ITERATOR;
typedef void* USES_ITERATOR;

/*===========================================================================*\
	\Function Prototypes
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_AddResource(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set,
	_in_		RCM_RESOURCE_IDENTIFIER				*p_res_identifier,
	_out_		RCM_RESOURCE_USES_ASSIGNMENT		**p_inserted_addr);
/*!<
	\Description: Adds a resource to the set. If the set already contains a 
	resource from the given type it is considered an error.
	\Parameters: 
		\- p_resources_set	:
		\- p_resource		:
		\- p_inserted_addr	: this pointer is set to point to the newly 
		inserted resource. May be XNULL and no value is returned.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_RemoveResource(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT		*p_resource);
/*!<
	\Description: Removes the given resource from the set. p_resource must 
	point to the real resource need to be removed, else it considered an error.
	\Parameters: 
		\- p_resources_set:
		\- p_resource:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_FindResource(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set,
	_in_		RCM_RESOURCE_IDENTIFIER				*p_res_identifier,
	_out_		RCM_RESOURCE_USES_ASSIGNMENT		**p_resource_addr);

/*!<
	\Description: returns reference to the designated resource. 
	If the identifier holds valid values only resource matching the exact 
	values will be returned. If a field (not resource) type contains illegal
	value, any resource of the same type will be returned.
	\Parameters: 
		\- p_resources_set:
		\- p_res_identifier:
		\- p_resource_addr:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_AddUse(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_in_		RCM_USE_ASSIGNMENT				*p_use_assignment,
	_out_		RCM_USE_ASSIGNMENT				**p_inserted_addr);
/*!<
	\Description: adds the given use to the resource. Trying to add a second
	use of same type is considered an error.
	\Parameters: 
		\- p_resource:
		\- p_use_info:
		\- p_use_assignment_addr: set to point to the newly added use. May be 
		XNULL.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_RemoveUse(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_in_		RCM_USE_ASSIGNMENT				*p_use_assignment);
/*!<
	\Description: removes the given use from the resource. The given use must 
	be the use to remove from the resource.
	\Parameters: 
		\- p_resource:
		\- p_use_assignment: 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_FindUse(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_in_		RCM_USE_TYPE					use_type,
	_out_		RCM_USE_ASSIGNMENT				**p_use_assignment_addr);
/*!<
	\Description: finds the given use in the resource.
	\Parameters: 
		\- p_resource:
		\- p_use_info:
		\- p_use_assignment: 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_GetIntersection(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_2,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_result);
/*!<
	\Description: returns the intersection of the two resources sets. The uses
	info in the result is the uses info from set_1.
	\Parameters: 
		\- p_set_1:
		\- p_set_2:
		\- p_result: 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_GetUnion(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_2,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_result);
/*!<
	\Description: returns the union of the two resources sets. The uses
	info in the result is the uses info from set_1.
	\Parameters: 
		\- p_set_1:
		\- p_set_2:
		\- p_result: 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_GetSubstruction(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_2,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_result);
/*!<
	\Description: substructs uses from set_1 that appear in set_2 (by type and
	ignoring info) and return the result. Resources without uses are removed 
	as well.
	\Parameters: 
	\- p_set_1:
	\- p_set_2:
	\- p_result: 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_AreSame(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set_2,
	_out_	XBOOL								*p_result);
/*!<
	\Description: Tells whether the two sets contain the same resource uses.
	\Parameters: 
		\- p_set_1:
		\- p_set_2:
		\- p_result: Whether the sets are equal. Undefined on error.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_IDENTIFIER_AreSame(
	_in_	RCM_RESOURCE_IDENTIFIER *p_res_1,
	_in_	RCM_RESOURCE_IDENTIFIER *p_res_2,
	_out_	XBOOL					*p_result);
/*!<
	\Description: tells whether the two given identifiers represent the same
	resource instance.
	\Parameters: 
		\- p_res_1:
		\- p_res_2:
		\- p_result: 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/* The 2 foloowing functions are for printing the resources, used in DEBUG */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE	
/*===========================================================================*/
PUBFUNC void RESOURCE_Print(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT *p_resource);
/*!<
	\Description: Prints the given resource use.
	\Parameters: 
		\- p_resource : Resource to print
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void RESOURCES_SET_Print(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set);
/*!<
	\Description: Prints the given resources set.
	\Parameters: 
		\- p_set : Resources set to print
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_GetResourcesIterator(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set,
	_out_	RESOURCES_ITERATOR					*p_res_itr);
/*!<
\Description:
\Parameters: 
\- p_set : 
\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC RCM_RESOURCE_USES_ASSIGNMENT* RESOURCES_ITERATOR_GetNext(
	_in_ RESOURCES_ITERATOR	res_itr);
/*!<
\Description: 
\Parameters: 
\- p_set : 
\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_ITERATOR_Close(_in_ RESOURCES_ITERATOR res_itr);
/*!<
\Description: 
\Parameters: 
\- p_set :
\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_GetUsesIterator(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_out_	USES_ITERATOR					*p_use_itr);
/*!<
\Description: 
\Parameters: 
\- p_set : 
\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC RCM_USE_ASSIGNMENT* USES_ITERATOR_GetNext(
	_in_ USES_ITERATOR	use_itr);
/*!<
\Description: 
\Parameters: 
\- p_set : 
\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS USES_ITERATOR_Close(_in_ USES_ITERATOR	use_itr);
/*!<
\Description: 
\Parameters: 
\- p_set : 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_ReleaseAllAssignment(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_RestoreResourceUse(
	_in_	 RCM_RESOURCE_TYPE				  resource_type,
	_in_	 RCM_USE_TYPE					  use_type,
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_LeaveUsesInStates(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set,
	_in_		RCM_USE_ASSIGNMENT_STATE			states_list[],
	_in_		int									states_list_size);
/*!<
	\Description: Removes from the set all uses not in the given states. 
	Resources which are left without uses are removed as well.
	\Parameters: 
		\- p_set : 
		\- states_list :
		\- states_list_size :
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif
