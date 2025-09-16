/*****************************************************************************\
	Copyright (C) 2004  : NDS Ltd.

	P R O P R I E T A R Y        C O N F I D E N T I A L

	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

===========================================================================

	\Implementation details: Implementation of resource_uses.h.

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "resource_uses.h"

/*****************************************************************************\
	\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("resource_uses.c", RCM)

#define RESOURCE_WORD_LENGTH	(100)
#define USE_WORD_LENGTH			(10)

typedef struct _RES_ITR_INTERNAL {
	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set;
	int									current;
	RCM_RESOURCE_TYPE					current_type;
}RES_ITR_INTERNAL;

typedef struct _USE_ITR_INTERNAL {
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	int								current;
	RCM_USE_TYPE					current_type;
}USE_ITR_INTERNAL;

/*****************************************************************************\
	\Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE	
static XCHAR ResourceWord[RESOURCE_WORD_LENGTH];
static XCHAR UseWord[USE_WORD_LENGTH];
#endif

static RES_ITR_INTERNAL ResItr;
static XBOOL			ResItrInUse = XFALSE;
static USE_ITR_INTERNAL UseItr;
static XBOOL			UseItrInUse = XFALSE;

/*****************************************************************************\
	\Private Functions Prototypes
\*****************************************************************************/

PRVFUNC void RES_ITR_SetNextType(_in_ RES_ITR_INTERNAL *p_itr);
PRVFUNC void USE_ITR_SetNextType(_in_ USE_ITR_INTERNAL *p_itr);

PRVFUNC int FindStateInList(
	_in_ RCM_USE_ASSIGNMENT_STATE	state,
	_in_ RCM_USE_ASSIGNMENT_STATE	states_list[],
	_in_ int						states_list_size);

/*****************************************************************************\
	\Public Function Bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_AddResource(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set,
	_in_		RCM_RESOURCE_IDENTIFIER				*p_res_identifier,
	_out_		RCM_RESOURCE_USES_ASSIGNMENT		**p_inserted_addr)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_AddResource)

	XSTATUS stat = X_OK;

	RCM_RESOURCE_IDENTIFIER			test_id;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_test_res;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resources_set && p_res_identifier && p_inserted_addr);

	test_id.resource_type	= p_res_identifier->resource_type;
	test_id.host_id			= RCM_HOST_ID_ILLEGAL;
	test_id.instance_id		= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	stat = RESOURCES_SET_FindResource(p_resources_set, &test_id, &p_test_res);
	XDEBUG_ASSERT(stat == X_OK);

	if (p_test_res) {
		/* There is already different instance of this resource-type, which is assigned to this job.
		This is legal if the resource-type is DISK, and the already assigned instance is not available (either disconnected or became full).
			In such a case - replace the disk-instance in the assignment. */
		if (p_res_identifier->resource_type == F_RCM_RESOURCE_TYPE_DISK) {
			/* remove the current resource-instance. the new instance will be added below */
			XDEBUG_LOW_REPORT_2(0u, "Removing old disk instance 0x%x from job's assignment. new instance id is 0x%x\n", 
				p_test_res->resource_identifier.instance_id, p_res_identifier->instance_id);
			stat = RESOURCES_SET_RemoveResource(p_resources_set, p_test_res);
			XERR_OK_AB(stat);
		}
		else {
			XDEBUG_ASSERT_ZERO("Resource already assigned to job");
		}
	}

	/* ensure the set is not already full */
	if(p_resources_set->num_assignments == RCM_MAX_RESOURCES_IN_SET)
	{
		XDEBUG_ASSERT_ZERO("set is already full");
		XERR_RAISE(stat, X_ERROR);
	}
	/* if we got here the resource can be added peacefully */
	p_resources_set->resource_assignments
		[p_resources_set->num_assignments].resource_identifier = *p_res_identifier;
	/* init of inserted resource */
	p_resources_set->resource_assignments[p_resources_set->num_assignments].
		num_uses = 0;
	/* if the given address is not null */
	if(p_inserted_addr)
	{
		*p_inserted_addr = &(p_resources_set->resource_assignments
			[p_resources_set->num_assignments]);
	}
	/* increment the number of assignments in set */
	++(p_resources_set->num_assignments);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_RemoveResource(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT		*p_resource)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_RemoveResource)

	XSTATUS stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_last_resource;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resources_set && p_resource);

	/* a simple validity check that the given resource is in the given
	assignment */
	XDEBUG_ASSERT((void *)p_resource >= (void *)p_resources_set &&
		(void *)p_resource < (void *)(p_resources_set + sizeof(*p_resources_set)));

	--(p_resources_set->num_assignments);

	p_last_resource = &(p_resources_set->resource_assignments[
		p_resources_set->num_assignments]);

	//while(p_resource != p_last_resource)
	while(p_resource < p_last_resource)
	{
		*p_resource = *(p_resource + 1);
		++p_resource;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_FindResource(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set,
	_in_		RCM_RESOURCE_IDENTIFIER				*p_res_identifier,
	_out_		RCM_RESOURCE_USES_ASSIGNMENT		**p_resource_addr)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_FindResource)

	int	res_idx = 0;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resources_set);
	XDEBUG_ASSERT(p_resource_addr);
	XDEBUG_ASSERT(p_res_identifier);

	/* safe init */
	*p_resource_addr = XNULL;

	/* loop for each resource in the set */
	for(res_idx = 0 ; res_idx < p_resources_set->num_assignments ; ++res_idx)
	{
		*p_resource_addr = &p_resources_set->resource_assignments[res_idx];
		/* compare the resource type */
		if((*p_resource_addr)->resource_identifier.resource_type ==
			p_res_identifier->resource_type)
		{
			/* compare host and instance only if have legal values in p_res_identifier */
			if(p_res_identifier->host_id != RCM_HOST_ID_ILLEGAL &&
				(*p_resource_addr)->resource_identifier.host_id !=
				p_res_identifier->host_id)
			{
				*p_resource_addr = XNULL;
			}
			else if(p_res_identifier->instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL &&
				(*p_resource_addr)->resource_identifier.instance_id !=
				p_res_identifier->instance_id)
			{
				*p_resource_addr = XNULL;
			}
			/* if host and instance are fine, the resource was found */
			else
			{
				break;
			}
		}/* end if resource is of searched type */
		/* init of return value in the end of each iteration */
		*p_resource_addr = XNULL;
	}/* end loop for each resource in the set */

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_AddUse(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_in_		RCM_USE_ASSIGNMENT				*p_use_assignment,
	_out_		RCM_USE_ASSIGNMENT				**p_inserted_addr)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_AddUse)

	XSTATUS stat = X_OK;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	/* in debug ensure the set does not already contain a resource of same
	type */
	RCM_USE_ASSIGNMENT	*p_test_use;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resource && p_use_assignment);

	stat = RESOURCE_FindUse(
		p_resource, p_use_assignment->resource_use.use_type, &p_test_use);
	XDEBUG_ASSERT(stat == X_OK && !p_test_use);
#endif

	/* ensure the set is not already full */
	if(p_resource->num_uses == RCM_MAX_USES_IN_RESOURCE)
	{
		XDEBUG_ASSERT_ZERO("resource is already full");
		XERR_RAISE(stat, X_ERROR);
	}
	/* if we got here the resource can be added peacefully */
	p_resource->use_assignments[p_resource->num_uses] =
		*p_use_assignment;
	/* if the given address is not null */
	if(p_inserted_addr)
	{
		*p_inserted_addr = &(p_resource->use_assignments[p_resource->num_uses]);
	}
	/* increment the number of assignments in set */
	++(p_resource->num_uses);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_RemoveUse(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_in_		RCM_USE_ASSIGNMENT				*p_use_assignment)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_RemoveUse)

	XSTATUS stat = X_OK;
	RCM_USE_ASSIGNMENT	*p_last_use;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resource && p_use_assignment);

	/* a simple validity check that the given resource is in the given
	assignment */
	XDEBUG_ASSERT((void *)p_use_assignment >= (void *)p_resource &&
		(void *)p_use_assignment < (void *)(p_resource + sizeof(*p_resource)));

	--(p_resource->num_uses);

	p_last_use = &(p_resource->use_assignments[p_resource->num_uses]);

	//while(p_use_assignment != p_last_use)
	while(p_use_assignment < p_last_use)
	{
		*p_use_assignment = *(p_use_assignment + 1);
		++p_use_assignment;
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_FindUse(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_in_		RCM_USE_TYPE					use_type,
	_out_		RCM_USE_ASSIGNMENT				**p_use_assignment_addr)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_FindUse)

	int	use_idx = 0;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resource && p_use_assignment_addr);

	/* return value init */
	*p_use_assignment_addr = XNULL;

	/* loop over all uses in assignment */
	for(use_idx = 0 ; use_idx < p_resource->num_uses ; ++use_idx)
	{
		*p_use_assignment_addr = &(p_resource->use_assignments[use_idx]);
		if((*p_use_assignment_addr)->resource_use.use_type == use_type)
		{
			break;
		}
		*p_use_assignment_addr = XNULL;
	}

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_GetIntersection(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_2,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_result)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SETS_GetIntersection)

	XSTATUS stat = X_OK;
	/* references */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_set1_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_set2_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_result_resource;
	RCM_USE_ASSIGNMENT				*p_set1_use_assignment;
	RCM_USE_ASSIGNMENT				*p_set2_use_assignment;
	/* indices */
	int	res_idx;
	int use_idx;

	/* ensuring null values */
	XDEBUG_ASSERT(p_set_1 && p_set_2 && p_result);
	/* ensuring not writing to in parameters */
	XDEBUG_ASSERT(p_set_1 != p_result && p_set_2 != p_result);

	/* return value init */
    p_result->num_assignments = 0;

	/* pointing p_set1_resource to the beginning of the resource assignments
	buffer in set1 */
	p_set1_resource = p_set_1->resource_assignments;
	/* loop for each resource in set1 */
	for(res_idx = 0 ; res_idx < p_set_1->num_assignments ; ++res_idx)
	{
		/* init of result writing point at beginning of each iteration */
		p_result_resource = XNULL;
		/* find the corresponding resource in set2 */
		stat = RESOURCES_SET_FindResource(
			p_set_2, &p_set1_resource->resource_identifier, &p_set2_resource);
		XERR_OK_AB(stat);
		/* process only if resource found in set2 */
		if(p_set2_resource)
		{
			/* pointing p_set1_use_assignment to the uses buffer of current
			resource */
			p_set1_use_assignment = p_set1_resource->use_assignments;
			/* loop for each use in p_set1_resource */
			for(use_idx = 0 ; use_idx < p_set1_resource->num_uses ; ++use_idx)
			{
				/* find corresponding use in set2 resource */
				stat = RESOURCE_FindUse(p_set2_resource,
					p_set1_use_assignment->resource_use.use_type,
					&p_set2_use_assignment);
				XERR_OK_AB(stat);

				/* if use found in set2 */
				if(p_set2_use_assignment)
				{
					/* if the resource was not added yet to result, add it */
					if(!p_result_resource)
					{
						stat = RESOURCES_SET_AddResource(p_result,
							&p_set1_resource->resource_identifier,
							&p_result_resource);
						XERR_OK_AB(stat);
					}

					/* asserting the writing point */
					XDEBUG_ASSERT(p_result_resource);

					stat = RESOURCE_AddUse(
						p_result_resource, p_set1_use_assignment, XNULL);
					XERR_OK_AB(stat);
				}/* endif use found in set2 */
				/* incrementing p_set1_use_assignment to next use */
				++p_set1_use_assignment;
			}/* end loop for each use in p_set1_resource */
		}/* endif matching resource found in set2 */
		/* incrementing p_set1_resource to point to next resource */
		++p_set1_resource;
	}/* end loop for each resource in set1 */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_result->num_assignments = 0;
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_GetUnion(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_2,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_result)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SETS_GetUnion)

	XSTATUS stat = X_OK;
	/* reference pointers */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_set2_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_result_res;
	RCM_USE_ASSIGNMENT				*p_set2_use;
	RCM_USE_ASSIGNMENT				*p_result_use;
	/* indices */
	int	res_idx;
	int use_idx;
	/* flag denoting the current resource is in set2 but not in set1 */
	XBOOL only_set2_res;

	/* ensuring null values */
	XDEBUG_ASSERT(p_set_1 && p_set_2 && p_result);
	/* ensuring not writing to in parameters */
	XDEBUG_ASSERT(p_set_1 != p_result && p_set_2 != p_result);

	/* init for result from set1 */
	*p_result = *p_set_1;

	/* pointing p_set2_resource to beginning of set2 resources */
	p_set2_resource = p_set_2->resource_assignments;
	/* loop for each resource in set2 */
	for(res_idx = 0 ; res_idx < p_set_2->num_assignments ; ++res_idx)
	{
		/* find the resource in the result */
		stat = RESOURCES_SET_FindResource(p_result,
			&p_set2_resource->resource_identifier, &p_result_res);
		XERR_OK_AB(stat);

		only_set2_res = XFALSE;
		if(!p_result_res)
		{
			only_set2_res = XTRUE;
			/* add resource to result */
			stat = RESOURCES_SET_AddResource(p_result,
				&p_set2_resource->resource_identifier, &p_result_res);
			XERR_OK_AB(stat);

			/* ensuring null value */
			XDEBUG_ASSERT(p_result_res);
		}

		/* point p_set2_use to the beginning of the uses of current
		resource */
		p_set2_use = p_set2_resource->use_assignments;
		/* loop for each use in the resource */
		for(use_idx = 0 ; use_idx < p_set2_resource->num_uses ; ++use_idx)
		{
			/* init of result use */
			p_result_use = XNULL;
			if(!only_set2_res)
			{
				stat = RESOURCE_FindUse(p_result_res,
					p_set2_use->resource_use.use_type, &p_result_use);
				XERR_OK_AB(stat);
			}

			/* add use to result only if not already there */
			if(!p_result_use)
			{
				stat = RESOURCE_AddUse(p_result_res, p_set2_use, XNULL);
				XERR_OK_AB(stat);
			}
			/* increment p_set2_use to next use */
			++p_set2_use;
		}/* end loop for each use in the resource */
		/* increment p_set2_resource to next resource */
		++p_set2_resource;
	}/* end loop for each resource in set2 */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_result->num_assignments = 0;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_GetSubstruction(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_set_2,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_result)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SETS_GetSubstruction)

	XSTATUS stat = X_OK;
	XSTATUS							res_itr_stat = X_ERROR;
	XSTATUS							use_itr_stat = X_ERROR;

	/* reference pointers */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_set2_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_result_res;
	RCM_USE_ASSIGNMENT				*p_set2_use;
	RCM_USE_ASSIGNMENT				*p_result_use;

	RESOURCES_ITERATOR				res_itr = XNULL;
	USES_ITERATOR					use_itr = XNULL;

	/* ensuring null values */
	XDEBUG_ASSERT(p_set_1 && p_set_2 && p_result);
	/* ensuring not writing to in parameters */
	XDEBUG_ASSERT(p_set_1 != p_result && p_set_2 != p_result);

	/* init for result from set1 */
	*p_result = *p_set_1;

	res_itr_stat = RESOURCES_SET_GetResourcesIterator(p_set_2, &res_itr);
	XERR_OK_AB(res_itr_stat);

	/* loop for each resource in set2 */
	while ( (p_set2_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		/* find the resource in the result */
		stat = RESOURCES_SET_FindResource(p_result,
			&p_set2_resource->resource_identifier, &p_result_res);
		XERR_OK_AB(stat);

		/* process different uses only if resource found */
		if(p_result_res)
		{
			/* point p_set2_use to the beginning of the uses of current
			resource */
			use_itr_stat = RESOURCE_GetUsesIterator(p_set2_resource, &use_itr);
			XERR_OK_AB(use_itr_stat);

			while ( (p_set2_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
			{
				/* find current use in result */
				stat = RESOURCE_FindUse(p_result_res,
						p_set2_use->resource_use.use_type, &p_result_use);
				XERR_OK_AB(stat);

				/* remove from result if found */
				if(p_result_use)
				{
					stat = RESOURCE_RemoveUse(p_result_res, p_result_use);
					XERR_OK_AB(stat);
				}
			}/* end loop for each use in the resource */
			/* if no more uses for current resource in result, remove it */
			if(p_result_res->num_uses == 0)
			{
				stat = RESOURCES_SET_RemoveResource(p_result, p_result_res);
				XERR_OK_AB(stat);
			}
		}/* endif resource found in result */

		if( use_itr_stat == X_OK )
		{
			USES_ITERATOR_Close(use_itr);
		}

	}/* end loop for each resource in set2 */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_result->num_assignments = 0;
	}

	if( res_itr_stat == X_OK )
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_IDENTIFIER_AreSame(
	_in_	RCM_RESOURCE_IDENTIFIER *p_res_1,
	_in_	RCM_RESOURCE_IDENTIFIER *p_res_2,
	_out_	XBOOL					*p_result)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_IDENTIFIER_AreSame)

	/* ensuring null values */
	XDEBUG_ASSERT(p_res_1 && p_res_2 && p_result);

	/* return value init */
	*p_result = XFALSE;

	if(p_res_1->host_id == p_res_2->host_id &&
		p_res_1->instance_id == p_res_2->instance_id &&
		p_res_1->resource_type == p_res_2->resource_type)
	{
		*p_result = XTRUE;
	}

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SETS_AreSame(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set_1,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set_2,
	_out_	XBOOL								*p_result)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SETS_AreSame)

	XSTATUS stat = X_OK;

	RCM_RESOURCE_USES_ASSIGNMENT_SET sets_union;

	RCM_RESOURCE_USES_ASSIGNMENT	*p_current_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_1;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_2;

	RCM_USE_ASSIGNMENT	*p_current_use;
	RCM_USE_ASSIGNMENT	*p_use_1;
	RCM_USE_ASSIGNMENT	*p_use_2;

	RESOURCES_ITERATOR	res_itr = XNULL;
	USES_ITERATOR		use_itr = XNULL;

	int					i = 0;

	/* ensuring null values */
	XDEBUG_ASSERT(p_set_1);
	XDEBUG_ASSERT(p_set_2);
	XDEBUG_ASSERT(p_result);

	/* init return value */
	*p_result = XTRUE;

	stat = RESOURCES_SETS_GetUnion(
		p_set_1, p_set_2, &sets_union);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_GetResourcesIterator(&sets_union, &res_itr);
	XERR_OK_AB(stat);

	while( (p_current_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		stat = RESOURCES_SET_FindResource(p_set_1,
			&(p_current_resource->resource_identifier), &p_resource_1);
		XERR_OK_AB(stat);

		stat = RESOURCES_SET_FindResource(p_set_2,
			&(p_current_resource->resource_identifier), &p_resource_2);
		XERR_OK_AB(stat);

		if(p_resource_1 == XNULL || p_resource_2 == XNULL)
		{
			*p_result = XFALSE;
			break;
		}

		stat = RESOURCE_GetUsesIterator(p_current_resource, &use_itr);
		XERR_OK_AB(stat);

		while( (p_current_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			stat = RESOURCE_FindUse(p_resource_1,
				p_current_use->resource_use.use_type, &p_use_1);
			XERR_OK_AB(stat);

			stat = RESOURCE_FindUse(p_resource_2,
				p_current_use->resource_use.use_type, &p_use_2);
			XERR_OK_AB(stat);

			if(p_use_1 == XNULL || p_use_2 == XNULL)
			{
				*p_result = XFALSE;
				break;
			}
			/* Check eth state of the use */
			else if( (p_use_1 != XNULL) && (p_use_2 != XNULL) )
			{	
				/* We have the union of teh two sets so num of assignments. */
				for ( i = 0; i < p_resource_1->num_uses; ++i )
				{
					if (p_resource_1->use_assignments[i].state != 
							p_resource_2->use_assignments[i].state)
					{
						XDEBUG_LOW_REPORT_0(0u, "States of the compared resources are not the same");
						*p_result = XFALSE;
						break;
					}
				} /* for */
			}/* else */

		}/* iterate all uses in resource */

		stat = USES_ITERATOR_Close(use_itr);
		XERR_OK_AB(stat);

		if(*p_result == XFALSE)
		{
			break;
		}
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

	/* return value on error is not defined */

	return stat;
}

/* The 2 foloowing functions are for printing the resources, used in DEBUG */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE	
/*===========================================================================*/
PUBFUNC void RESOURCE_Print(
	_in_		RCM_RESOURCE_USES_ASSIGNMENT	*p_resource)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_Print)

	RCM_USE_ASSIGNMENT	*p_use_assignment = XNULL;
	int					use_idx = 0;

	/* ensuring null values */
	XDEBUG_ASSERT(p_resource);

    sprintf((char*)ResourceWord, "id:[%ld, %ld, %ld] ",
		p_resource->resource_identifier.host_id,
		p_resource->resource_identifier.instance_id,
		p_resource->resource_identifier.resource_type);

	/* loop over all uses in assignment */
	for(use_idx = 0 ; use_idx < p_resource->num_uses ; ++use_idx)
	{
        XDEBUG_ASSERT(strlen((char*)ResourceWord) <
			(RESOURCE_WORD_LENGTH - USE_WORD_LENGTH));
		p_use_assignment = &(p_resource->use_assignments[use_idx]);

		if(use_idx == 0)
		{
            strcat((char*)ResourceWord, "uses: ");
		}
		else
		{
            strcat((char*)ResourceWord, ", ");
		}

        sprintf((char*)UseWord, "[%d, %d]",
			p_use_assignment->resource_use.use_type,
			p_use_assignment->state);

        strcat((char*)ResourceWord, (char*)UseWord);
	}

	XDEBUG_LOW_REPORT_1(0u, "%s", ResourceWord);

	return;
}

/*===========================================================================*/
PUBFUNC void RESOURCES_SET_Print(
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_Print)

	int i;

	XDEBUG_ASSERT(p_set);

	XDEBUG_LOW_REPORT_0(0u, "printing resources set");

	for(i = 0 ; i < p_set->num_assignments ; ++i)
	{
		RESOURCE_Print(&p_set->resource_assignments[i]);
	}

	return;
}
#endif


/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_ReleaseAllAssignment(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_ReleaseAllAssignment)

	XSTATUS							stat = X_OK;
	XSTATUS							res_itr_stat = X_ERROR;
	XSTATUS							use_itr_stat = X_ERROR;

	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
    RESOURCES_ITERATOR				res_itr;
	USES_ITERATOR					use_itr;

	res_itr_stat = RESOURCES_SET_GetResourcesIterator(p_assignment, &res_itr);
	XERR_OK_AB(res_itr_stat);

	while ( (p_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		use_itr_stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
		XERR_OK_AB(use_itr_stat);

		while ( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{

			if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				p_use->state = E_INTERNAL_RESOURCE_USE_STATE_NONE;
			}
			else if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
			{
				/* Setting releasing for uses in assigned mode.*/
				p_use->state = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
			}
			else
			{
				stat = RESOURCE_RemoveUse(p_resource, p_use);
				XERR_OK_AB(stat);
			}
		}

		if( use_itr_stat == X_OK )
		{
			USES_ITERATOR_Close(use_itr);
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_assignment->num_assignments = 0;
	}

	if( res_itr_stat == X_OK )
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_RestoreResourceUse(
	_in_	 RCM_RESOURCE_TYPE				  resource_type,
	_in_	 RCM_USE_TYPE					  use_type,
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_RestoreResourceUse)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	RCM_RESOURCE_IDENTIFIER			res_id;

	res_id.host_id = RCM_HOST_ID_ILLEGAL;
	res_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	res_id.resource_type = resource_type;

	stat = RESOURCES_SET_FindResource(p_assignment, &res_id, &p_resource);
	XERR_OK_AB(stat);

	if(p_resource)
	{
		stat = RESOURCE_FindUse(p_resource, use_type, &p_use);
		XERR_OK_AB(stat);

		if(p_use)
		{
			p_use->state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_GetResourcesIterator(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set,
	_out_	RESOURCES_ITERATOR					*p_res_itr)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_GetResourcesIterator)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_set);
	XDEBUG_ASSERT(p_res_itr);

	/* return value init */
	*p_res_itr = XNULL;

	if(ResItrInUse == XTRUE)
	{
		XDEBUG_ASSERT_ZERO("resources iterator already assigned");
		XERR_RAISE(stat, X_ERROR);
	}

	ResItrInUse = XTRUE;

	ResItr.p_set = p_set;
	ResItr.current = 0;

	RES_ITR_SetNextType(&ResItr);

	*p_res_itr = (RESOURCES_ITERATOR *)&ResItr;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC RCM_RESOURCE_USES_ASSIGNMENT* RESOURCES_ITERATOR_GetNext(
	_in_ RESOURCES_ITERATOR	res_itr)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_ITERATOR_GetNext)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource = XNULL;
	RES_ITR_INTERNAL				*p_itr;

	XDEBUG_ASSERT(res_itr);
	XDEBUG_ASSERT(res_itr == &ResItr);

	p_itr = (RES_ITR_INTERNAL *)res_itr;

	if(p_itr->current_type != F_RCM_RESOURCE_TYPE_NONE)
	{
		if(p_itr->p_set->resource_assignments[p_itr->current].
			resource_identifier.resource_type != p_itr->current_type)
		{
			int i;

			for(i = 0 ; i < p_itr->p_set->num_assignments ; ++i)
			{
				if(p_itr->p_set->resource_assignments[i].resource_identifier.
					resource_type == p_itr->current_type)
				{
					break;
				}
			}

			if(i == p_itr->p_set->num_assignments)
			{
				XDEBUG_ASSERT_ZERO("a resource was removed before read");
				XERR_RAISE(stat, X_ERROR);
			}

			p_itr->current = i;
		}

		p_resource = &(p_itr->p_set->resource_assignments[p_itr->current]);
		++(p_itr->current);
		RES_ITR_SetNextType(p_itr);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_itr->current = p_itr->p_set->num_assignments;
		p_itr->current_type = F_RCM_RESOURCE_TYPE_NONE;
	}

	return p_resource;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_ITERATOR_Close(_in_ RESOURCES_ITERATOR res_itr)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_ITERATOR_Close)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(res_itr == &ResItr);

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)res_itr;

	ResItrInUse = XFALSE;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCE_GetUsesIterator(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource,
	_out_	USES_ITERATOR					*p_use_itr)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_GetUsesIterator)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_resource);
	XDEBUG_ASSERT(p_use_itr);

	/* return value init */
	*p_use_itr = XNULL;

	if(UseItrInUse == XTRUE)
	{
		XDEBUG_ASSERT_ZERO("uses iterator already assigned");
		XERR_RAISE(stat, X_ERROR);
	}

	UseItrInUse = XTRUE;

	UseItr.p_resource = p_resource;
	UseItr.current = 0;

	USE_ITR_SetNextType(&UseItr);

	*p_use_itr = (USES_ITERATOR *)&UseItr;

	XDEBUG_EXIT_POINT;

	return stat;
}
/*===========================================================================*/
PUBFUNC RCM_USE_ASSIGNMENT* USES_ITERATOR_GetNext(
	_in_ USES_ITERATOR	use_itr)
{
	XDEBUG_DEFINE_FUNC(USES_ITERATOR_GetNext)

	XSTATUS				stat = X_OK;
	RCM_USE_ASSIGNMENT	*p_use= XNULL;
	USE_ITR_INTERNAL	*p_itr;

	XDEBUG_ASSERT(use_itr);
	XDEBUG_ASSERT(use_itr == &UseItr);

	p_itr = (USE_ITR_INTERNAL *)use_itr;

	if(p_itr->current_type != E_RCM_USE_TYPE_UNDEF)
	{
		if(p_itr->p_resource->use_assignments[p_itr->current].
			resource_use.use_type != p_itr->current_type)
		{
			int i;

			for(i = 0 ; i < p_itr->p_resource->num_uses ; ++i)
			{
				if(p_itr->p_resource->use_assignments[i].resource_use.
					use_type == p_itr->current_type)
				{
					break;
				}
			}

			if(i == p_itr->p_resource->num_uses)
			{
				XDEBUG_ASSERT_ZERO("a use was removed before read");
				XERR_RAISE(stat, X_ERROR);
			}

			p_itr->current = i;
		}

		p_use = &(p_itr->p_resource->use_assignments[p_itr->current]);
		++(p_itr->current);
		USE_ITR_SetNextType(p_itr);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_itr->current = p_itr->p_resource->num_uses;
		p_itr->current_type = E_RCM_USE_TYPE_UNDEF;
	}

	return p_use;
}

/*===========================================================================*/
PUBFUNC XSTATUS USES_ITERATOR_Close(_in_ USES_ITERATOR	use_itr)
{
	XDEBUG_DEFINE_FUNC(USES_ITERATOR_Close)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(use_itr == &UseItr);

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)use_itr;

	UseItrInUse = XFALSE;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOURCES_SET_LeaveUsesInStates(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_set,
	_in_		RCM_USE_ASSIGNMENT_STATE			states_list[],
	_in_		int									states_list_size)
{
	XDEBUG_DEFINE_FUNC(RESOURCES_SET_LeaveUsesInStates)

	int res_idx = 0;
	int use_idx;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;

	XDEBUG_ASSERT(p_set);
	XDEBUG_ASSERT(states_list);
	XDEBUG_ASSERT(states_list_size >= 0);

	if(states_list_size == 0)
	{
		p_set->num_assignments = 0;
		return X_OK;
	}

	while(res_idx < p_set->num_assignments)
	{
		p_resource = &(p_set->resource_assignments[res_idx]);

		use_idx = 0;

		while(use_idx < p_resource->num_uses)
		{
			p_use = &(p_resource->use_assignments[use_idx]);

			if(FindStateInList(p_use->state, states_list, states_list_size) < 0)
			{
				/* If the use is not in one of the states defined in the list
				remove it from the resoure's list */
				--(p_resource->num_uses);
				/* Move the last use in the resource's list to
				this use's position. */
				*p_use = p_resource->use_assignments[p_resource->num_uses];

				/* The index of the use is not moved, so the next step will
				refer to the use in same index */
			}
			else
			{
				/* If the use in a proper state, proceed to next use */
				++use_idx;
			}
		}

		if(p_resource->num_uses == 0)
		{
			/* If all uses have been removed from this resource,
			remove it from set by moving the last resource to this
			resource's position. */
			--(p_set->num_assignments);
			*p_resource = p_set->resource_assignments[p_set->num_assignments];

			/* The index of the resource is not moved, so the next step will
			refer to the resource in same index */
		}
		else
		{
			/* If resources still valid, proceed to next */
			++res_idx;
		}
	}

	return X_OK;
}

/*****************************************************************************\
	\Private Functions Bodies
\*****************************************************************************/

PRVFUNC void RES_ITR_SetNextType(_in_ RES_ITR_INTERNAL *p_itr)
{
	/* XDEBUG_DEFINE_FUNC(RES_ITR_SetNextType) */

	p_itr->current_type = F_RCM_RESOURCE_TYPE_NONE;

	if(p_itr->current < p_itr->p_set->num_assignments)
	{
		p_itr->current_type = p_itr->p_set->
			resource_assignments[p_itr->current].
			resource_identifier.resource_type;
	}
}

PRVFUNC void USE_ITR_SetNextType(_in_ USE_ITR_INTERNAL *p_itr)
{
	/* XDEBUG_DEFINE_FUNC(USE_ITR_SetNextType) */

	p_itr->current_type = E_RCM_USE_TYPE_UNDEF;

	if(p_itr->current < p_itr->p_resource->num_uses)
	{
		p_itr->current_type = p_itr->p_resource->
			use_assignments[p_itr->current].resource_use.use_type;
	}
}

PRVFUNC int FindStateInList(
	_in_ RCM_USE_ASSIGNMENT_STATE	state,
	_in_ RCM_USE_ASSIGNMENT_STATE	states_list[],
	_in_ int						states_list_size)
{
	for(--states_list_size ; states_list_size >= 0 ; --states_list_size)
	{
		if(state == states_list[states_list_size])
		{
			break;
		}
	}

	return states_list_size;
}

