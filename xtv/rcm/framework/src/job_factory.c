/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "xtvtypes.h"
#include "job_factory.h"
#include "rcm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("job_factory.c", RCM)

#define JOB_FACTORY_ILLEGAL_DP ((XUSHORT)(0xffff))

/*****************************************************************************\
	\Private Functions Prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS JOB_FACTORY_InitPropsTable(
	_in_out_ RCM_JOB_FACTORY *p_factory);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC RCM_JOB* JOB_FACTORY_AllocateJob(_in_ RCM_JOB_FACTORY *p_factory);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS JOB_FACTORY_InitDistributedProps(
	_in_out_ RCM_JOB_FACTORY *p_factory);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC PROP_USES_REGISTRY* JOB_FACTORY_GetPropRegistry(
	_in_ RCM_JOB_FACTORY	*p_factory,
	_in_ XUSHORT			prop);
/*===========================================================================*/

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_Init(_in_ RCM_JOB_FACTORY *p_factory)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_Init)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(p_factory->p_jobs_al);

	/* Init of props table and distributed props tables.
	The order matters and the props table init must come first! */

	stat = JOB_FACTORY_InitPropsTable(p_factory);
	XERR_OK_AB(stat);

	stat = JOB_FACTORY_InitDistributedProps(p_factory);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_CreateJob(
	_in_	RCM_JOB_FACTORY		*p_factory,
	_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
	_in_	RCM_CLIENT_HANDLE	client_handle,
	_out_	RCM_JOB				**p_job_addr)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_CreateJob)

	XSTATUS	stat = X_OK;
	RCM_JOB	*p_job = XNULL;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(client_handle != RCM_CLIENT_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_job_addr);

	/* return value init */
	*p_job_addr = XNULL;

	p_job = JOB_FACTORY_AllocateJob(p_factory);

	if(!p_job)
	{
		XERR_RAISE(stat, XRCM_ERR_CANT_ALLOCATE);
	}

	/* set the client handle for new job */
	p_job->client_handle = client_handle;

	/* call the job's constructor */
	stat = JOB_Construct(p_job, param_bag);
	XERR_OK_AB(stat);

	*p_job_addr = p_job;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_job_addr = XNULL;

		if(p_job)
		{
			JOB_FACTORY_DestroyJob(p_factory, p_job);
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_DestroyJob(
	_in_ RCM_JOB_FACTORY	*p_factory,
	_in_ RCM_JOB			*p_job)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_DestroyJob)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_factory == p_job->p_factory);

	stat = JOB_Destruct(p_job);
	XERR_OK_AB(stat);
	
	stat = AL_RemoveElem(p_factory->p_jobs_al, p_job->internal_id);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_CloneJob(
	_in_	RCM_JOB_FACTORY		*p_factory,
	_in_	RCM_JOB				*p_original,
	_in_	RCM_CLIENT_HANDLE	client_handle,
	_out_	RCM_JOB				**p_clone_addr)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_CloneJob)

	XSTATUS stat = X_OK;
	RCM_JOB	*p_job = XNULL;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(client_handle != RCM_CLIENT_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_original);
	XDEBUG_ASSERT(p_clone_addr);
	XDEBUG_ASSERT(p_original->p_factory == p_factory);

	/* return value init */
	*p_clone_addr = XNULL;

	p_job = JOB_FACTORY_AllocateJob(p_factory);

	if(!p_job)
	{
		XDEBUG_ASSERT_ZERO("could not allocate new job");
		XERR_RAISE(stat, X_ERROR);
	}

	/* set the new job's client */
	p_job->client_handle = client_handle;

	stat = JOB_Clone(p_original, p_job);
	XERR_OK_AB(stat);

	*p_clone_addr = p_job;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_clone_addr = XNULL;
		if(p_job)
		{
			JOB_FACTORY_DestroyJob(p_factory, p_job);
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_GetPropItemHandle (
	_in_     RCM_JOB_FACTORY	*p_factory,
	_in_out_ JOB_PROP_INFO		*p_prop_info)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_GetPropItemHandle)

	XSTATUS				stat = X_OK;
	PROP_USES_REGISTRY	*p_dp_registry;
	XUSHORT				bit_mask = 1;
	XUSHORT				handle;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(p_prop_info);

	/* return value init */
    p_prop_info->propItemHandle = PROP_USE_ILLEGAL;

	if(p_prop_info->prop < 0 ||
		p_prop_info->prop >= p_factory->props_table.table_size)
	{
		XDEBUG_ASSERT_ZERO("illegal property");
		XERR_RAISE(stat, X_ERROR);
	}

	p_dp_registry = JOB_FACTORY_GetPropRegistry(
		p_factory, (XUSHORT)p_prop_info->prop);

	if(!p_dp_registry)
	{
		XDEBUG_ASSERT_ZERO("property not supported");
		XERR_RAISE(stat, X_ERROR);
	}

	for(handle = 0 ;
		handle < p_factory->props_table.table[p_prop_info->prop].num_uses ;
		++handle)
	{
		bit_mask = 1 << handle;

		if(!(bit_mask & (p_dp_registry->registry_bitmap)))
		{
			p_prop_info->propItemHandle = handle;
			p_dp_registry->registry_bitmap |= bit_mask;
			break;
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
        p_prop_info->propItemHandle = PROP_USE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_ReleasePropItemHandle (
	_in_	RCM_JOB_FACTORY	*p_factory,
	_in_	JOB_PROP_INFO	*p_prop_info)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_ReleasePropItemHandle)

	XSTATUS				stat = X_OK;
	PROP_USES_REGISTRY	*p_dp_registry = XNULL;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(p_prop_info);
    XDEBUG_ASSERT(p_prop_info->propItemHandle != PROP_USE_ILLEGAL);
	XDEBUG_ASSERT(p_prop_info->propItemHandle <
		p_factory->props_table.table[p_prop_info->prop].num_uses);

	if(p_prop_info->prop < 0 ||
		p_prop_info->prop >= p_factory->props_table.table_size)
	{
		XDEBUG_ASSERT_ZERO("illegal property");
		XERR_RAISE(stat, X_ERROR);
	}

	p_dp_registry = JOB_FACTORY_GetPropRegistry(p_factory, (XUSHORT)p_prop_info->prop);

	XDEBUG_ASSERT(p_dp_registry);

	/* toggle off the use flag in registry */
	p_dp_registry->registry_bitmap &=
		(XUSHORT)(~(1<<p_prop_info->propItemHandle));

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_ConvertToInternalProp(
        _in_    RCM_JOB_FACTORY  *p_factory,
        _in_    int              external_prop,
        _out_   int              *p_internal_prop)
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_ConvertToInternalProp)

	XSTATUS				stat = X_OK;
	int					i;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(p_internal_prop);

	/* return value init */
	*p_internal_prop = PROP_ID_ILLEGAL;

	for(i = 0 ; i < p_factory->props_table.table_size ; ++i)
	{
        if(p_factory->props_table.table[i].external_prop == external_prop)
		{
			*p_internal_prop = i;
			break;
		}
	}

	return stat;
}

/*****************************************************************************\
	\Private Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS JOB_FACTORY_InitPropsTable(
	_in_out_ RCM_JOB_FACTORY *p_factory)
/*!<
	\Description: Inits the props table offsets
	\Parameters:
		\- p_factory:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC(JOB_FACTORY_InitPropsTable)

	XSTATUS			stat = X_OK;
	int				prop_idx;
	int				mem_offset = 0;
	int				bit_offset = 0;
	int				prop_size;
	JOB_PROP_DESC	*p_prop_desc;

	XDEBUG_ASSERT(p_factory);

	for(prop_idx = 0 ; prop_idx < p_factory->props_table.table_size ;
		++prop_idx)
	{
		/* pointing current prop */
		p_prop_desc = &p_factory->props_table.table[prop_idx];

		if(p_prop_desc->cache_offset == REQUIRED_CACHE_OFFSET)
		{
			XDEBUG_ASSERT(p_prop_desc->num_uses > 0);

			if(p_prop_desc->prop_type == E_PROP_DATA_TYPE_BOOL)
			{
				if( (unsigned)(bit_offset + p_prop_desc->num_uses) > (8 * sizeof(XULONG)))
				{
					XDEBUG_ASSERT_ZERO("not enough bool slots");
					XERR_RAISE(stat, X_ERROR);
				}

				p_prop_desc->cache_offset = bit_offset;
				bit_offset += p_prop_desc->num_uses;
			}/* endif bool prop */
			else
			{
				stat = JOB_COMMON_SizeOfType(
					p_prop_desc->prop_type, &prop_size);
				XERR_OK_AB(stat);

				XDEBUG_ASSERT(prop_size > 0);

				if((mem_offset + (p_prop_desc->num_uses * prop_size)) >
					p_factory->instances_cache_size)
				{
					XDEBUG_ASSERT_ZERO("not enough memory in instances");
					XERR_RAISE(stat, X_ERROR);
				}

				p_prop_desc->cache_offset = mem_offset;
				mem_offset += (p_prop_desc->num_uses * prop_size);
			}/* end for non-bool props */
		}/* end for cached props */
	}/* end for all props */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS JOB_FACTORY_InitDistributedProps(
	_in_out_ RCM_JOB_FACTORY *p_factory)
/*!<
	\Description: Inits the distributed properties data structures for given
	factory.
	\Parameters:
		\- p_factory:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_InitDistributedProps)

	XSTATUS stat = X_OK;
	int					prop_idx;
	int					dp_registry_idx = 0;
	JOB_PROP_DESC		*p_prop_desc;

	XDEBUG_ASSERT(p_factory);

	for(prop_idx = 0 ; prop_idx < p_factory->props_table.table_size ;
		++prop_idx)
	{
		/* pointing current prop */
		p_prop_desc = &p_factory->props_table.table[prop_idx];

		/* if this is a cached property with multiple uses */
		if(p_prop_desc->cache_offset != ILLEGAL_CACHE_OFFSET &&
			p_prop_desc->num_uses > 1)
		{
			if(dp_registry_idx == JOB_FACTORY_MAX_DP)
			{
				XDEBUG_ASSERT_ZERO("not enough registries in factory");
				XERR_RAISE(stat, X_ERROR);
			}

			p_factory->dp_registry_list[dp_registry_idx].internal_prop =
				(XUSHORT)prop_idx;
			p_factory->dp_registry_list[dp_registry_idx].registry_bitmap = 0;

			++dp_registry_idx;
		}
	}

	/* init all other not used registries */
	for( ; dp_registry_idx < JOB_FACTORY_MAX_DP ; ++dp_registry_idx)
	{
		p_factory->dp_registry_list[dp_registry_idx].internal_prop =
			JOB_FACTORY_ILLEGAL_DP;
		p_factory->dp_registry_list[dp_registry_idx].registry_bitmap = 0;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC PROP_USES_REGISTRY* JOB_FACTORY_GetPropRegistry(
	_in_ RCM_JOB_FACTORY	*p_factory,
	_in_ XUSHORT			prop)
/*!<
	\Description: Returns the DP registry in this factory managing given prop.
	XNULL if no registry found.
	\Parameters:
		\- p_factory:
		\- prop:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_GetPropRegistry)

	int i;

	XDEBUG_ASSERT(p_factory);
	XDEBUG_ASSERT(prop != JOB_FACTORY_ILLEGAL_DP);

	for(i = 0 ; i < JOB_FACTORY_MAX_DP ; ++i)
	{
		if(p_factory->dp_registry_list[i].internal_prop == prop)
		{
			return &p_factory->dp_registry_list[i];
		}
		else if(p_factory->dp_registry_list[i].internal_prop ==
			JOB_FACTORY_ILLEGAL_DP)
		{
			break;
		}
	}

	return XNULL;
}

/*===========================================================================*/
PRVFUNC RCM_JOB* JOB_FACTORY_AllocateJob(_in_ RCM_JOB_FACTORY *p_factory)
/*!<
	\Description: Allocates memory for a job in the factory's AL and init
	some inner fields.
	\Parameters:
		\- p_factory:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOB_FACTORY_AllocateJob)

	XSTATUS				stat = X_OK;
	RCM_JOB				*p_job = XNULL;
	ARRAY_LIST_HANDLE	handle;

	XDEBUG_ASSERT(p_factory);

	stat = AL_AddElem(p_factory->p_jobs_al, XNULL, &handle);

	if((handle == AL_ILLEGAL_HANDLE) || (stat == XRCM_ERR_CANT_ALLOCATE) )
	{
		XERR_RAISE(stat, XRCM_ERR_CANT_ALLOCATE);
	}
	XERR_OK_AB(stat);

	stat = AL_GET_ELEM(p_factory->p_jobs_al, handle, &p_job);
	XERR_OK_AB(stat);

	p_job->internal_id = handle;
	p_job->p_factory = p_factory;

	XDEBUG_EXIT_POINT;

	return p_job;
}
